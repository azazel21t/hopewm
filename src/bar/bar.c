#include "hopewm/bar/bar.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "hopewm/common/log.h"
#include "hopewm/common/server.h"
#include "hopewm/common/util.h"
#include "hopewm/config/parse.h"
#include "hopewm/config/preset.h"
#include "hopewm/draw/text-node.h"
#include "hopewm/layout/layout.h"
#include "hopewm/manage/client.h"
#include "hopewm/manage/monitor.h"

typedef struct HopewmBar {
	Monitor *mon;
	struct wlr_scene_tree *tree;
	struct wlr_scene_rect *bg;
	struct wlr_scene_rect *border;
	MangoBarDecoration *tags[BAR_TAG_MAX];
	MangoBarDecoration *title;
	MangoBarDecoration *layout;
	MangoBarDecoration *clock;
	char clock_cache[32];
	int32_t cached_x, cached_y, cached_w, cached_h;
} HopewmBar;

BarConfig bar_config;
static bool bar_visible = true;
static struct wl_event_source *bar_timer;

/* ---- config parsing ---- */

static bool bar_parse_module_list(const char *value, BarModule *out) {
	memset(out, 0, BAR_MODULE_MAX * sizeof(BarModule));
	int count = 0;
	char buffer[128];
	snprintf(buffer, sizeof(buffer), "%s", value);
	for (char *token = strtok(buffer, " ,"); token && count < BAR_MODULE_MAX;
		 token = strtok(NULL, " ,")) {
		if (strcmp(token, "tags") == 0)
			out[count++] = BAR_MOD_TAGS;
		else if (strcmp(token, "title") == 0)
			out[count++] = BAR_MOD_TITLE;
		else if (strcmp(token, "layout") == 0)
			out[count++] = BAR_MOD_LAYOUT;
		else if (strcmp(token, "clock") == 0)
			out[count++] = BAR_MOD_CLOCK;
		else
			mango_error(false, WLR_ERROR, "bar.conf: unknown module '%s'\n",
						token);
	}
	return count > 0;
}

/* Accepts 0xRRGGBB, RRGGBB, 0xRRGGBBAA and RRGGBBAA. */
static void bar_parse_color(const char *value, float out[4]) {
	const char *hex = value;
	if (hex[0] == '0' && (hex[1] == 'x' || hex[1] == 'X'))
		hex += 2;
	size_t len = strlen(hex);
	if (len != 6 && len != 8) {
		mango_error(false, WLR_ERROR, "bar.conf: bad color '%s'\n", value);
		return;
	}
	char channel[3] = {0};
	uint32_t rgba = 0;
	for (size_t i = 0; i < len; i += 2) {
		channel[0] = hex[i];
		channel[1] = hex[i + 1];
		rgba = (rgba << 8) | (uint32_t)strtoul(channel, NULL, 16);
	}
	out[0] = ((rgba >> 24) & 0xFF) / 255.0f;
	out[1] = ((rgba >> 16) & 0xFF) / 255.0f;
	out[2] = ((rgba >> 8) & 0xFF) / 255.0f;
	out[3] = (len == 8 ? (rgba & 0xFF) : 0xFF) / 255.0f;
}

static void bar_trim(char *str) {
	char *start = str;
	while (isspace((unsigned char)*start))
		start++;
	if (start != str)
		memmove(str, start, strlen(start) + 1);
	char *end = str + strlen(str);
	while (end > str && isspace((unsigned char)end[-1]))
		end--;
	*end = '\0';
	size_t len = strlen(str);
	if (len > 1 && str[0] == '"' && str[len - 1] == '"') {
		str[len - 1] = '\0';
		memmove(str, str + 1, len - 1);
	}
}

void bar_load_config(void) {
	/* Defaults; a missing bar.conf keeps them. */
	bar_config.position = BAR_POS_TOP;
	bar_config.height = BAR_DEFAULT_HEIGHT;
	snprintf(bar_config.font_desc, sizeof(bar_config.font_desc), "%s",
			 "sans-serif 11");
	bar_parse_color("0x1a1b26", bar_config.bg);
	bar_parse_color("0x7aa2f7", bar_config.border);
	bar_parse_color("0xc0caf5", bar_config.fg);
	bar_parse_color("0x1a1b26", bar_config.focus_fg);
	bar_parse_color("0x7aa2f7", bar_config.focus_bg);
	bar_parse_color("0x565f89", bar_config.empty_fg);
	bar_config.border_width = 2;
	snprintf(bar_config.clock_format, sizeof(bar_config.clock_format), "%s",
			 "%H:%M");
	bar_config.padding_x = 8;
	bar_parse_module_list("tags", bar_config.modules_left);
	bar_parse_module_list("title", bar_config.modules_center);
	bar_parse_module_list("layout clock", bar_config.modules_right);

	char path[512];
	if (server.cli_config_path[0]) {
		char dir[512];
		snprintf(dir, sizeof(dir), "%s", server.cli_config_path);
		char *slash = strrchr(dir, '/');
		if (slash)
			*slash = '\0';
		snprintf(path, sizeof(path), "%s/bar.conf", dir);
	} else {
		const char *home = getenv("HOME");
		if (!home)
			return;
		snprintf(path, sizeof(path), "%s/.config/hopewm/bar.conf", home);
	}

	FILE *file = fopen(path, "r");
	if (!file)
		return;

	char line[512];
	while (fgets(line, sizeof(line), file)) {
		char *hash = strchr(line, '#');
		if (hash)
			*hash = '\0';
		char *eq = strchr(line, '=');
		if (!eq)
			continue;
		*eq = '\0';
		char *key = line;
		char *value = eq + 1;
		bar_trim(key);
		bar_trim(value);
		if (!key[0])
			continue;

		if (strcmp(key, "position") == 0) {
			bar_config.position =
				strcmp(value, "bottom") == 0 ? BAR_POS_BOTTOM : BAR_POS_TOP;
		} else if (strcmp(key, "height") == 0) {
			bar_config.height = atoi(value);
		} else if (strcmp(key, "font") == 0) {
			snprintf(bar_config.font_desc, sizeof(bar_config.font_desc), "%s",
					 value);
		} else if (strcmp(key, "bg_color") == 0) {
			bar_parse_color(value, bar_config.bg);
		} else if (strcmp(key, "border_color") == 0) {
			bar_parse_color(value, bar_config.border);
		} else if (strcmp(key, "border_width") == 0) {
			bar_config.border_width = atoi(value);
		} else if (strcmp(key, "fg_color") == 0) {
			bar_parse_color(value, bar_config.fg);
		} else if (strcmp(key, "focus_fg_color") == 0) {
			bar_parse_color(value, bar_config.focus_fg);
		} else if (strcmp(key, "focus_bg_color") == 0) {
			bar_parse_color(value, bar_config.focus_bg);
		} else if (strcmp(key, "empty_fg_color") == 0) {
			bar_parse_color(value, bar_config.empty_fg);
		} else if (strcmp(key, "modules_left") == 0) {
			bar_parse_module_list(value, bar_config.modules_left);
		} else if (strcmp(key, "modules_center") == 0) {
			bar_parse_module_list(value, bar_config.modules_center);
		} else if (strcmp(key, "modules_right") == 0) {
			bar_parse_module_list(value, bar_config.modules_right);
		} else if (strcmp(key, "clock_format") == 0) {
			snprintf(bar_config.clock_format, sizeof(bar_config.clock_format),
					 "%s", value);
		} else if (strcmp(key, "padding_x") == 0) {
			bar_config.padding_x = atoi(value);
		} else {
			mango_error(false, WLR_ERROR, "bar.conf: unknown key '%s'\n",
						key);
		}
	}
	fclose(file);

	bar_config.height = CLAMP_INT(bar_config.height, 0, 200);
	bar_config.border_width = CLAMP_INT(bar_config.border_width, 0, 16);
	bar_config.padding_x = CLAMP_INT(bar_config.padding_x, 0, 64);
}

bool bar_is_enabled(void) { return config.bar != 0; }
bool bar_is_visible(void) { return bar_visible; }

static bool bar_is_active(Monitor *m) {
	return bar_is_enabled() && bar_visible && m->wlr_output->enabled;
}

static int32_t bar_height(void) {
	return bar_is_enabled() && bar_visible ? bar_config.height : 0;
}

void bar_adjust_window_area(struct Monitor *m, struct wlr_box *w) {
	int32_t h = bar_height();
	if (h <= 0 || m->m.height <= h)
		return;
	if (bar_config.position == BAR_POS_TOP) {
		w->y += h;
		w->height -= h;
	} else {
		w->height -= h;
	}
}

/* ---- rendering ---- */

void bar_create_for_monitor(Monitor *m) {
	if (m->bar || !bar_is_enabled())
		return;

	HopewmBar *bar = ecalloc(1, sizeof(*bar));
	bar->mon = m;
	bar->tree = wlr_scene_tree_create(server.layers[LyrBar]);
	wlr_scene_node_set_enabled(&bar->tree->node, false);
	bar->bg = wlr_scene_rect_create(bar->tree, 0, 0, bar_config.bg);
	if (bar_config.border_width > 0)
		bar->border =
			wlr_scene_rect_create(bar->tree, 0, 0, bar_config.border);

	DecorateDrawData data;
	memset(&data, 0, sizeof(data));
	memcpy(data.fg_color, bar_config.fg, sizeof(data.fg_color));
	memcpy(data.bg_color, bar_config.bg, sizeof(data.bg_color));
	memcpy(data.focus_fg_color, bar_config.focus_fg,
		   sizeof(data.focus_fg_color));
	memcpy(data.focus_bg_color, bar_config.focus_bg,
		   sizeof(data.focus_bg_color));
	data.padding_x = bar_config.padding_x;
	data.font_desc = bar_config.font_desc;

	for (int32_t i = 0; i < config.tag_num && i < BAR_TAG_MAX; i++)
		bar->tags[i] = mango_bar_decoration_create(NULL, GroupBar, false,
												   bar->tree, data, 0, 0);
	bar->title = mango_bar_decoration_create(NULL, GroupBar, false, bar->tree,
											 data, 0, 0);
	bar->layout = mango_bar_decoration_create(NULL, GroupBar, false, bar->tree,
											  data, 0, 0);
	bar->clock = mango_bar_decoration_create(NULL, GroupBar, false, bar->tree,
											 data, 0, 0);
	mango_bar_decoration_set_focus(bar->title, true);
	m->bar = bar;
}

void bar_destroy_for_monitor(Monitor *m) {
	HopewmBar *bar = m->bar;
	if (!bar)
		return;
	for (int32_t i = 0; i < BAR_TAG_MAX; i++) {
		if (bar->tags[i])
			mango_bar_decoration_destroy(bar->tags[i]);
	}
	mango_bar_decoration_destroy(bar->title);
	mango_bar_decoration_destroy(bar->layout);
	mango_bar_decoration_destroy(bar->clock);
	wlr_scene_node_destroy(&bar->tree->node);
	free(bar);
	m->bar = NULL;
}

/* Positions one module at `x`; returns the next x. */
static int32_t bar_place_module(MangoBarDecoration *node, int32_t x,
								int32_t height) {
	int32_t width = node->text_logical_w + 2 * bar_config.padding_x;
	mango_bar_decoration_set_size(node, width, height);
	wlr_scene_node_set_position(&node->scene->node, x, 0);
	return x + width;
}

#define BAR_MEASURE_BUDGET 120

static void bar_render_tags(HopewmBar *bar, int32_t *x, int32_t height,
							float scale) {
	Monitor *m = bar->mon;
	uint32_t occupied = 0;
	Client *c;
	wl_list_for_each(c, &server.clients, link) {
		if (c->mon == m && !c->iskilling)
			occupied |= c->tags;
	}
	for (int32_t i = 0; i < config.tag_num && i < BAR_TAG_MAX; i++) {
		MangoBarDecoration *node = bar->tags[i];
		if (!node)
			continue;
		uint32_t bit = 1u << i;
		mango_bar_decoration_set_focus(node, (m->seltags & bit) != 0);
		float fg[4], bg[4];
		if (m->seltags & bit) {
			memcpy(fg, bar_config.focus_fg, sizeof(fg));
			memcpy(bg, bar_config.focus_bg, sizeof(bg));
		} else if (occupied & bit) {
			memcpy(fg, bar_config.fg, sizeof(fg));
			memcpy(bg, bar_config.bg, sizeof(bg));
		} else {
			memcpy(fg, bar_config.empty_fg, sizeof(fg));
			memcpy(bg, bar_config.bg, sizeof(bg));
		}
		mango_bar_decoration_set_colors(node, fg, bg);
		/* give the measure pass room, then shrink to the text width */
		mango_bar_decoration_set_size(node, BAR_MEASURE_BUDGET, height);
		mango_bar_decoration_update(node, tags[i], scale);
		*x = bar_place_module(node, *x, height);
	}
}

static void bar_render_title(HopewmBar *bar, int32_t left_edge,
							 int32_t available, int32_t height, float scale) {
	if (!bar->title)
		return;
	const char *title =
		bar->mon->sel ? client_get_title(bar->mon->sel) : "hopewm";
	int32_t max_width = available / 2;
	if (max_width <= 0)
		return;

	/* measure with the full allowance, then shrink to fit the text */
	mango_bar_decoration_set_size(bar->title, max_width, height);
	mango_bar_decoration_update(bar->title, title, scale);
	int32_t width = bar->title->text_logical_w + 2 * bar_config.padding_x;
	if (width > max_width)
		width = max_width;
	mango_bar_decoration_set_size(bar->title, width, height);
	wlr_scene_node_set_position(&bar->title->scene->node,
								left_edge + (available - width) / 2, 0);
}

bool bar_update_monitor(Monitor *m) {
	HopewmBar *bar = m->bar;
	if (!bar)
		return false;

	bool active = bar_is_active(m);
	wlr_scene_node_set_enabled(&bar->tree->node, active);
	if (!active) {
		bar->cached_x = 0;
		return false;
	}

	int32_t height = bar_config.height;
	float scale = m->wlr_output->scale;

	if (bar->cached_x != m->m.x || bar->cached_y != m->m.y ||
		bar->cached_w != m->m.width || bar->cached_h != m->m.height) {
		bar->cached_x = m->m.x;
		bar->cached_w = m->m.width;
		bar->cached_h = m->m.height;
		bar->cached_y = bar_config.position == BAR_POS_TOP
							? m->m.y
							: m->m.y + m->m.height - height;
		wlr_scene_node_set_position(&bar->tree->node, m->m.x, bar->cached_y);
		wlr_scene_rect_set_size(bar->bg, m->m.width, height);
		if (bar->border) {
			int32_t border_y = bar_config.position == BAR_POS_TOP
								   ? height - bar_config.border_width
								   : 0;
			wlr_scene_rect_set_size(bar->border, m->m.width,
									bar_config.border_width);
			wlr_scene_node_set_position(&bar->border->node, 0, border_y);
		}
	}

	bool changed = false;
	int32_t left_x = m->m.x + bar_config.padding_x;

	for (int i = 0; i < BAR_MODULE_MAX; i++) {
		switch (bar_config.modules_left[i]) {
		case BAR_MOD_TAGS:
			bar_render_tags(bar, &left_x, height, scale);
			break;
		default:
			i = BAR_MODULE_MAX;
			break;
		}
	}

	const char *layout_symbol =
		m->pertag && m->pertag->ltidxs[m->pertag->curtag]
			? m->pertag->ltidxs[m->pertag->curtag]->symbol
			: "";
	char clock_buffer[32];
	time_t now = time(NULL);
	struct tm tm_now;
	localtime_r(&now, &tm_now);
	strftime(clock_buffer, sizeof(clock_buffer), bar_config.clock_format,
			 &tm_now);

	if (bar->layout) {
		mango_bar_decoration_set_size(bar->layout, BAR_MEASURE_BUDGET, height);
		mango_bar_decoration_update(bar->layout, layout_symbol, scale);
	}
	if (bar->clock) {
		mango_bar_decoration_set_size(bar->clock, BAR_MEASURE_BUDGET, height);
		mango_bar_decoration_update(bar->clock, clock_buffer, scale);
		if (strncmp(bar->clock_cache, clock_buffer,
					sizeof(bar->clock_cache)) != 0) {
			snprintf(bar->clock_cache, sizeof(bar->clock_cache), "%s",
					 clock_buffer);
			changed = true;
		}
	}

	int32_t right_width = 0;
	if (bar->layout)
		right_width +=
			bar->layout->text_logical_w + 2 * bar_config.padding_x;
	if (bar->clock)
		right_width += bar->clock->text_logical_w + 2 * bar_config.padding_x;

	int32_t right_x = m->m.x + m->m.width - right_width - bar_config.padding_x;
	if (bar->layout)
		right_x = bar_place_module(bar->layout, right_x, height);
	if (bar->clock)
		right_x = bar_place_module(bar->clock, right_x, height);

	for (int i = 0; i < BAR_MODULE_MAX; i++) {
		switch (bar_config.modules_center[i]) {
		case BAR_MOD_TITLE:
			bar_render_title(bar, left_x,
							 m->m.width - (left_x - m->m.x) - right_width -
								 bar_config.padding_x,
							 height, scale);
			break;
		default:
			i = BAR_MODULE_MAX;
			break;
		}
	}
	return changed;
}

void bar_toggle_visible(void) {
	bar_visible = !bar_visible;
	monitor_recompute_window_areas();
}

/* ---- 1s refresh timer ---- */

static int bar_tick(void *data) {
	Monitor *m;
	wl_list_for_each(m, &server.monitors, link) {
		if (bar_update_monitor(m))
			wlr_output_schedule_frame(m->wlr_output);
	}
	if (bar_timer)
		wl_event_source_timer_update(bar_timer, 1000);
	return 0;
}

void bar_init(void) {
	struct wl_event_loop *loop = wl_display_get_event_loop(server.display);
	bar_timer = wl_event_loop_add_timer(loop, bar_tick, NULL);
	if (bar_timer)
		wl_event_source_timer_update(bar_timer, 1000);
}
