/* Stage 2's square room: its panes, its lamps and what a burst throws. */
#ifndef STG02_H
#define STG02_H

#include "types.h"
#include "matrix.h"
#include "replay.h"

#define ROOM_MAX		4			/* the rooms round the middle, */
#define ROOM_PANE		5			/* and the panes of each */
#define PANE_MID		2			/* the middle one of them */
#define WINDOW_MAX		( ROOM_MAX * ROOM_PANE )
#define LAMP_MAX		4
#define LAMP2_MAX		8			/* those near the ceiling */
#define CHIP_MAX		7
#define SPARK_MAX		80
#define SHARD_MAX		25
#define TRAIL_MAX		45			/* the sparks that leave a trail */
#define TRAIL_LEN		5

/* a room, by the way it lies from the middle */
#define ROOM_NZ			0
#define ROOM_NX			1
#define ROOM_PZ			2
#define ROOM_PX			3
#define ROOM_NONE		( -1 )

/* pane.state */
#define PANE_NONE		0
#define PANE_NEW		1			/* it breaks this frame */
#define PANE_WAIT		2
#define PANE_ON			3
#define PANE_END		4

typedef struct PANE {
	VECTOR	pos;			/* 0x00 */
	Float	unk_0C, unk_10;	/* 0xC: set, not read */
	Uint16	smoke;			/* 0x14: frames of the smoke left */
	Uint16	unk_16;			/* not used */
	Float	light;			/* 0x18: how lit it is */
	Uint16	time;			/* 0x1C */
	Uint8	off;			/* 0x1E: 1, broken */
	Uint8	room;			/* 0x1F */
	Uint8	state;			/* 0x20 */
} PANE;

/* a spark that falls */
typedef struct SPARK {
	VECTOR	pos;			/* 0x00 */
	VECTOR	v;				/* 0x0C */
	Float	scale;			/* 0x18 */
	Float	alpha;			/* 0x1C */
	Uint16	max;			/* 0x20: how long it is seen */
	Uint16	time;			/* 0x22: frames left; not seen until max */
	Uint8	no;				/* 0x24: its model, of spark_no: 9 bright, down to 0 */
} SPARK;

/* a piece of the pane */
typedef struct SHARD {
	VECTOR	pos;			/* 0x00 */
	VECTOR	v;				/* 0x0C */
	Uint16	ry, rz;			/* 0x18 */
	Sint16	ry_add, rz_add;	/* 0x1C */
	Float	scale;			/* 0x20 */
	Uint16	max;			/* 0x24: as a spark's */
	Uint16	time;			/* 0x26 */
	Uint8	no;				/* 0x28 */
} SHARD;

/* where a spark was */
typedef struct TRAIL {
	VECTOR	pos;			/* 0x00 */
	Float	scale;			/* 0x0C */
	Float	alpha;			/* 0x10 */
	Uint8	no;				/* 0x14 */
} TRAIL;

/* a streak, from pos towards end */
typedef struct CHIP {
	VECTOR	pos;			/* 0x00 */
	VECTOR	end;			/* 0x0C */
	VECTOR	v;				/* 0x18: the end's */
	Float	len;			/* 0x24 */
	Float	alpha;			/* 0x28 */
	Float	fade;			/* 0x2C */
	Uint16	time;			/* 0x30 */
} CHIP;

typedef struct LAMP {
	VECTOR	pos;			/* 0x00 */
	Float	scale;			/* 0x0C: of its light */
	Sint32	rx, ry, rz;		/* 0x10 */
} LAMP;

/* the panes in a frame, for the replay */
typedef struct REC {
	Uint16	wait;			/* 0x00: burst_wait */
	Uint8	off[WINDOW_MAX];	/* 0x02: 1, broken */
	Sint8	room;			/* 0x16: burst_room */
	Uint8	no;				/* 0x17: the pane a player is thrown at, */
	Uint8	who;			/* 0x18: and the player, 1 or 2 */
} REC;

/* a room's sides */
typedef struct ROOM_BOX {
	Float	x0, x1, z0, z1;
} ROOM_BOX;

#endif
