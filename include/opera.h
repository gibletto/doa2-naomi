/* What the stages of the opera house share: the doorways and balconies of its gallery (stages 4 and 10),
   and the balustrade that breaks (stages 10 and 11). */
#ifndef OPERA_H
#define OPERA_H

#include "types.h"
#include "matrix.h"
#include "stg.h"

/* what stands on the floor, and its turn: the doorways of stages 4 and 10 */
typedef struct POST {
	VECTOR	pos;			/* 0x0 */
	Sint16	ang;			/* 0xC */
} POST;

/* the balustrade of stages 10 and 11 in a frame, for the replay: which of its lengths are whole */
#define RAIL_MAX	9
#define RAIL_W		3.75f		/* how long each is */

typedef struct RAIL_REC {
	Uint16	time;			/* 0x0 */
	Uint8	rail[RAIL_MAX];	/* 0x2: 1, whole */
	Uint8	lamp;			/* 0xB: stage 11's lamps are on */
	Uint8	who;			/* 0xC: the player thrown at one, 1 or 2 */
} RAIL_REC;

extern POST stg04_door[9] ;				/* three ahead, three to the left and to the right */
extern POST stg04_balcony[9] ;			/* and the balconies behind them */

extern RAIL_REC rail_rec[REC_MAX] ;
extern RAIL_REC *rail_now ;				/* the frame a replay shows */
extern Uint16 rail_rec_no ;				/* the next to write */
extern Uint16 rail_rec_last ;			/* where the replay was a frame before */

/* a break of the balustrade, which each of the two stages has routines of its own for */

/* burst_state */
#define BURST_NONE	0
#define BURST_NEW	1			/* a length of the balustrade breaks this frame */
#define BURST_ON	2

/* a piece of a broken rail, one model each */
typedef struct PIECE {
	VECTOR	pos;			/* 0x00 */
	VECTOR	v;				/* 0x0C */
	Sint32	rx, ry;			/* 0x18 */
	Sint32	rx_add, ry_add;	/* 0x20 */
	Uint16	time;			/* 0x28: frames it still moves */
} PIECE;

typedef struct CHIP {
	VECTOR	pos;			/* 0x00 */
	VECTOR	v;				/* 0x0C */
	Float	scale;			/* 0x18 */
	Sint32	rx, ry;			/* 0x1C */
	Sint32	rx_add, ry_add;	/* 0x24 */
	Uint16	time;			/* 0x2C: frames it still moves */
	Uint16	no;				/* 0x2E */
} CHIP;

typedef struct SMOKE {
	VECTOR	pos;			/* 0x00 */
	VECTOR	v;				/* 0x0C */
	Float	scale;			/* 0x18 */
	Uint16	time;			/* 0x1C: frames left; not shown until SMOKE_TIME */
} SMOKE;

/* find the rail nearest a player: its number in n. min starts out large; uses i, v and d. */
#define RAIL_NEAR( pl, max ) \
	for( i = 0 ; i < ( max ) ; i ++ ) { \
		v.x = rail_x[i] - pl_info[pl].x ; \
		v.y = 0.0f ; \
		v.z = RAIL_Z - pl_info[pl].z ; \
		d = nlScalor( &v ) ; \
		if( min > d ) { \
			n = i ; \
			min = d ; \
		} \
	}

#endif
