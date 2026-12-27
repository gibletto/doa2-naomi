/* A woman's bust, which springs after her body's moves (bounce.c). */
#ifndef BOUNCE_H
#define BOUNCE_H

#include "types.h"
#include "matrix.h"

/* how it springs */
typedef struct BOUNCE_PRM {
	Float	spring;			/* 0: what pulls it back, */
	Float	keep;			/* 4: the part of its speed it keeps, */
	Float	push;			/* 8: what a change of the body's speed gives it, */
	Float	lean;			/* c: and how far it hangs as the body leans */
} BOUNCE_PRM;

typedef struct BOUNCE {
	BOUNCE_PRM	prm;		/* 00 */
	VECTOR	pos;			/* 10: a point of the body, */
	VECTOR	pos_old;		/* 1c: and a frame before */
	VECTOR	move;			/* 28: how far it has moved, by the body's own axes, */
	VECTOR	move_old;		/* 34: and a frame before */
	VECTOR	acc;			/* 40: the difference */
	Sint32	pl;				/* 4c */
	Float	tilt;			/* 50: how upright the body is: -1 upright, 1 upside down */
	Float	speed;			/* 54 */
	Float	y;				/* 58: where it is, -1 to 1 */
	Sint8	wait;			/* 5c: frames it is still held for */
} BOUNCE;

/* of the shared work (work.c) */
extern Uint8 bounce_ok[2];

extern BOUNCE bounce[3] ;		/* the players', and the tag partner's */

extern void bounce_init( Sint32 pl ) ;
extern void bounce_main( Sint32 pl, Float *out ) ;

#endif
