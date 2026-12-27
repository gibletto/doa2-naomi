/* The camera's clips, tracks and scenes as they are written in the data (camera_data.c, which
   tools/camgen.py makes from the program): each instruction in its own size. The camera's code reads
   them by the types in camclip.h. An instruction starts with its number and its length in words. */
#ifndef CAMERA_DATA_H
#define CAMERA_DATA_H

#include "types.h"
#include "matrix.h"
#include "model.h"
#include "camclip.h"

/* the ends of the lists: the first number that is no instruction */
#define CO_END			CO_MAX
#define TO_END			TO_MAX

/* CO_PL, CO_FLIP, CO_WHO, CO_CUT, CO_JUMP, CO_WAIT and TO_WAIT */
typedef struct CLIP_ARG1 {
	Sint16	op;
	Sint16	len;
	Sint32	arg;			/* 04 */
} CLIP_ARG1;

/* CO_KEEP and CO_JUMP_IF */
typedef struct CLIP_ARG2 {
	Sint16	op;
	Sint16	len;
	Sint32	arg[2];			/* 04 */
} CLIP_ARG2;

/* CO_PLACE: CLIP_PLACE without the shift */
typedef struct CLIP_AT {
	Sint16	op;
	Sint16	len;
	VECTOR	pos;			/* 04 */
	Sint32	ang;			/* 10 */
} CLIP_AT;

/* TO_BONE */
typedef struct TRACK_BONE {
	Sint16	op;
	Sint16	len;
	Sint32	time;			/* 04 */
	Sint32	pl;				/* 08 */
	Sint32	bone;			/* 0C */
} TRACK_BONE;

/* TRACK_MOVE_VAL by the values each has: TO_LINE, */
typedef struct TRACK_LINE_VAL {
	Sint16	op;
	Sint16	len;
	Sint32	time;			/* 04 */
	Sint32	ease;			/* 08: TE_ */
	Float	from;			/* 0C */
	Float	to;				/* 10 */
} TRACK_LINE_VAL;

/* TO_CURVE */
typedef struct TRACK_CURVE_VAL {
	Sint16	op;
	Sint16	len;
	Sint32	time;			/* 04 */
	Sint32	ease;			/* 08 */
	Float	from;			/* 0C */
	Float	a;				/* 10: the two on the way */
	Float	b;				/* 14 */
	Float	to;				/* 18 */
} TRACK_CURVE_VAL;

/* and TO_LINE_ON */
typedef struct TRACK_LINE_ON_VAL {
	Sint16	op;
	Sint16	len;
	Sint32	time;			/* 04 */
	Sint32	ease;			/* 08 */
	Float	to;				/* 0C */
} TRACK_LINE_ON_VAL;

/* a list for its table, which knows it by its first instruction */
#define CLIP_LIST( list )	( ( const CLIP_OP * )&( list ) )

#endif
