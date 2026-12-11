#ifndef __LAYOUT_LAYOUT_H__
#define __LAYOUT_LAYOUT_H__ 1

#include "hopewm/common/types.h"
#include "hopewm/layout/dwindle.h"
#include "hopewm/layout/horizontal.h"
#include "hopewm/layout/overview.h"
#include "hopewm/layout/scroll.h"
#include "hopewm/layout/tag_ratio.h"
#include "hopewm/layout/vertical.h"
#include <stdbool.h>
#include <stdint.h>

/* layout(s) */
typedef struct Layout {
	const char *symbol;
	void (*arrange)(Monitor *);
	const char *name;
	uint32_t id;
} Layout;

extern Layout overviewlayout;

enum {
	TILE,
	SCROLLER,
	GRID,
	MONOCLE,
	DECK,
	CENTER_TILE,
	VERTICAL_SCROLLER,
	VERTICAL_TILE,
	VERTICAL_GRID,
	VERTICAL_DECK,
	RIGHT_TILE,
	DWINDLE,
	FAIR,
	VERTICAL_FAIR,
};

extern Layout layouts[14];

#endif
