/* The wooden fences around the floors of stages 15 and 16. */
#ifndef FENCE_H
#define FENCE_H

#include "types.h"
#include "matrix.h"

#define FENCE_MAX		7
#define PIECE_MAX		16

/* a length of fence, between two places on the floor */
typedef struct FENCE {
	VECTOR	a, b;			/* 0x00 */
	VECTOR	mid;			/* 0x18 */
	VECTOR	n;				/* 0x24: the way it faces */
	Sint32	no;				/* 0x30: its model, */
	Sint32	cl_no;			/* 0x34: and the one to see through */
} FENCE;

#define FENCE_AT( ax, az, bx, bz, no, cl_no ) \
	{ { ax, 0.0f, az }, { bx, 0.0f, bz }, { ( ( ax ) + ( bx ) ) * 0.5f, 0.0f, ( ( az ) + ( bz ) ) * 0.5f }, \
		{ ( ( az ) + ( bz ) ) * 0.5f - ( az ), 0.0f, ( ax ) - ( ( ax ) + ( bx ) ) * 0.5f }, no, cl_no }

/* a piece of a broken fence */
typedef struct PIECE {
	VECTOR	pos;			/* 0x00 */
	VECTOR	v;				/* 0x0C */
	Sint32	rx, ry;			/* 0x18 */
	Sint32	vrx, vry;		/* 0x20 */
	Sint32	*obj;			/* 0x28 */
} PIECE;

typedef struct PIECE_WORK {
	PIECE	p[PIECE_MAX];
	Sint32	on;				/* a fence is broken: they fly */
} PIECE_WORK;

#endif
