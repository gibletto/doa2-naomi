/* The colours the whole screen is drawn in, which a scene can fade to others. */
#ifndef VIEWCOL_H
#define VIEWCOL_H

#include "types.h"

typedef struct VIEW_COLOR {
	Float	r, g, b;		/* 00: the light on everything */
	Uint32	high, low;		/* 0c: what no colour drawn goes over, or under */
	Uint32	fog;			/* 14 */
	Uint32	back;			/* 18: what is behind it */
} VIEW_COLOR;

#endif
