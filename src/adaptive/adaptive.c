#include "hopewm/adaptive/adaptive.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#if defined(__GLIBC__)
#include <malloc.h>
#define HAVE_MALLOC_TRIM 1
#endif

#include "hopewm/animation/common.h"
#include "hopewm/common/log.h"
#include "hopewm/common/server.h"
#include "hopewm/config/parse.h"
#include <stdbool.h>
#include <wayland-server-core.h>

static bool economy_mode = false;
static struct wl_event_source *adaptive_timer;

/* saved values, restored when pressure ends */
static int32_t saved_blur = -1;
static int32_t saved_shadows = -1;

bool adaptive_is_economy(void) { return economy_mode; }

static bool adaptive_on_battery(void) {
	DIR *dir;
	struct dirent *entry;
	char path[512];
	char status[64];
	bool found_battery = false;
	bool discharging = false;

	dir = opendir("/sys/class/power_supply");
	if (!dir)
		return false;
	while ((entry = readdir(dir))) {
		if (strncmp(entry->d_name, "BAT", 3) != 0)
			continue;
		found_battery = true;
		snprintf(path, sizeof(path), "/sys/class/power_supply/%s/status",
				 entry->d_name);
		FILE *file = fopen(path, "r");
		if (!file)
			continue;
		if (fgets(status, sizeof(status), file) &&
			strncmp(status, "Discharging", 11) == 0)
			discharging = true;
		fclose(file);
	}
	closedir(dir);
	/* no battery (desktop) -> never battery-driven */
	return found_battery && discharging;
}

static double adaptive_load_per_core(void) {
	FILE *file = fopen("/proc/loadavg", "r");
	if (!file)
		return 0.0;
	double load1 = 0.0;
	int scanned = fscanf(file, "%lf", &load1);
	fclose(file);
	if (scanned != 1)
		return 0.0;
	long cores = sysconf(_SC_NPROCESSORS_ONLN);
	return cores > 0 ? load1 / (double)cores : load1;
}

/* Economy engages at the threshold and releases below 60% of it, so a
 * load hovering around the threshold does not flap the mode. */
static void adaptive_apply(bool economy) {
	if (economy == economy_mode)
		return;
	economy_mode = economy;

	if (economy) {
		saved_blur = config.blur;
		saved_shadows = config.shadows;
		config.blur = 0;
		config.shadows = 0;
		mango_error(false, WLR_INFO,
					"adaptive: entering economy mode (blur, shadows off)\n");
	} else {
		if (saved_blur >= 0)
			config.blur = saved_blur;
		if (saved_shadows >= 0)
			config.shadows = saved_shadows;
		mango_error(false, WLR_INFO, "adaptive: restoring effects\n");
	}
	reset_blur_params();
	request_fresh_all_monitors();
}

static int adaptive_tick(void *data) {
	if (config.adaptive_effects) {
		bool pressure = false;
		if (config.adaptive_battery && adaptive_on_battery())
			pressure = true;
		if (config.adaptive_load > 0.0f) {
			double load = adaptive_load_per_core();
			double limit = economy_mode ? (double)config.adaptive_load * 0.6
										: (double)config.adaptive_load;
			if (load >= limit)
				pressure = true;
		}
		adaptive_apply(pressure);
	}
#if defined(HAVE_MALLOC_TRIM)
	/* Give freed heap (close-animation snapshots, scene buffer churn)
	 * back to the OS instead of letting glibc hold it. */
	malloc_trim(0);
#endif
	if (adaptive_timer)
		wl_event_source_timer_update(adaptive_timer, 5000);
	return 0;
}

void adaptive_init(void) {
	struct wl_event_loop *loop = wl_display_get_event_loop(server.display);
	adaptive_timer = wl_event_loop_add_timer(loop, adaptive_tick, NULL);
	if (adaptive_timer)
		wl_event_source_timer_update(adaptive_timer, 5000);
}

void adaptive_finish(void) {
	adaptive_apply(false);
}
