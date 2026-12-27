/* A skeleton's joints and limbs, and the data of a motion that moves them. */
#ifndef JOINT_H
#define JOINT_H

#include "types.h"

#define LIMB_MAX	4

/* a joint's turn */
typedef struct JOINT {
	Sint32	x, y, z;
} JOINT;

#define BODY_JOINT_MAX	3		/* the first ones are the body's, the next LIMB_MAX the limbs' */

/* a motion's places are curves from key to key. A key has the value in ten-thousandths in the upper bits and
   the frames to the next in KEY_LEN, 0 in the last, then the slopes of the curve that starts there */
typedef struct CURVE_KEY {
	Uint32	value;
	Float	slope;
	Float	slope_to;
} CURVE_KEY;

#define KEY_VALUE( v )	( ( Sint32 )( ( v ) & 0xFFFFF000 ) * ( 0.0001F / 0x1000 ) )
#define KEY_LEN			0xFFC
#define KEY_LEN_SHIFT	2

/* one of a motion's list of data: the turns of a joint or a limb, frame by frame (Sint16), or a curve's keys (CURVE_KEY) */
typedef void *MOT_DATA;

#endif
