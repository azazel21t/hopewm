/*
 * hopewm status bar: compositor-drawn bar with its own config file
 * (~/.config/hopewm/bar.conf) and per-module customization.
 */
#ifndef HOPEWM_BAR_H
#define HOPEWM_BAR_H

#include <stdbool.h>
#include <stdint.h>
#include <wlr/util/box.h>

#define BAR_MODULE_MAX 8
#define BAR_TAG_MAX 31
#define BAR_DEFAULT_HEIGHT 30

typedef enum BarModule {
	BAR_MOD_NONE = 0,
	BAR_MOD_TAGS,
	BAR_MOD_TITLE,
	BAR_MOD_LAYOUT,
	BAR_MOD_CLOCK,
} BarModule;

typedef enum BarPosition {
	BAR_POS_TOP = 0,
	BAR_POS_BOTTOM = 1,
} BarPosition;

typedef struct BarConfig {
	int32_t position; /* BarPosition */
	int32_t height;
	char font_desc[128];
	float bg[4];
	float border[4];
	int32_t border_width;
	float fg[4];
	float focus_fg[4];
	float focus_bg[4];
	float empty_fg[4];
	BarModule modules_left[BAR_MODULE_MAX];
	BarModule modules_center[BAR_MODULE_MAX];
	BarModule modules_right[BAR_MODULE_MAX];
	char clock_format[64];
	int32_t padding_x;
} BarConfig;

extern BarConfig bar_config;

struct Monitor;

/* Loads ~/.config/hopewm/bar.conf (or bar.conf next to -c config). */
void bar_load_config(void);
/* Installs the 1s refresh timer. Call once after config parsing. */
void bar_init(void);

bool bar_is_enabled(void);
bool bar_is_visible(void);
void bar_toggle_visible(void);

void bar_create_for_monitor(struct Monitor *m);
void bar_destroy_for_monitor(struct Monitor *m);
/* Shrinks the window area by the bar height. Call with m->w freshly set. */
void bar_adjust_window_area(struct Monitor *m, struct wlr_box *w);
/* Refreshes geometry + module text; returns true if anything changed. */
bool bar_update_monitor(struct Monitor *m);

#endif /* HOPEWM_BAR_H */
