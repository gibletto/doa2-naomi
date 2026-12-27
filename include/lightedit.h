/* What the two editors of a light share (the stage's in stg.c, the scenes' in light.c): the steps of the
   lever and the buttons, and the lines that show which way the light comes. */
#ifndef LIGHTEDIT_H
#define LIGHTEDIT_H

#include "types.h"

#define EDIT_STEP	0.01f
#define ANG_STEP	0x200

#define EDIT_UP( x )	{ x += EDIT_STEP ; if( x > 1.0f ) x = 1.0f ; }
#define EDIT_DOWN( x )	{ x -= EDIT_STEP ; if( x < 0.0f ) x = 0.0f ; }

#define COL_LIGHT	0x8000FF00
#define COL_LINE	0xFFC0C080

#define PI			3.14159265f
#define RAD( a )	( ( a ) * ( 32768.0f / PI ) )	/* an angle in radians, as the library's */

#define CIRCLE		36		/* its lines */

/* a word of a list of lines for nlMultiLine: how many, their colour, a point more than there are lines,
   and a zero */
typedef union LINE_WORD {
	Sint32	i;
	Uint32	c;
	Float	f;
} LINE_WORD;

#endif
