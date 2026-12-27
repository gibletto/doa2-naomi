/* The partner of a tag battle (partner.c): its work, and what the game asks of it. */
#ifndef PARTNER_H
#define PARTNER_H

#include "types.h"
#include "matrix.h"
#include "joint.h"

/* one of the partner's curves: CURVE (motion.h) and the key it is at */
typedef struct TAG_CURVE {
	CURVE_KEY	*key;		/* 00 */
	Float	from;			/* 04: ( ( a * time + b ) * time + slope ) * time + from */
	Float	slope;			/* 08 */
	Float	to;				/* 0c */
	Float	slope_to;		/* 10 */
	Float	b, a;			/* 14 */
	Uint16	time;			/* 1c: the frame the key is of */
	Uint16	len;			/* 1e: and how many there are to the next */
} TAG_CURVE;

/* a motion's turns, at the frame shown */
typedef struct TAG_KEY {
	Uint16	*now;
	Sint32	unk_4;			/* not used */
} TAG_KEY;

typedef struct TAG_LIMB {
	VECTOR	pos;			/* 00: from the waist */
	VECTOR	to;				/* 0c: in the world */
	VECTOR	dir;			/* 18 */
	Sint32	ang_x;			/* 24 */
	Sint32	ang_y;			/* 28 */
	Sint32	unk_2C;			/* not used */
	JOINT	turn;			/* 30: its end's */
	Float	len;			/* 3c: both bones, */
	Float	len_upper;		/* 40 */
	Float	len_lower;		/* 44 */
	Float	len_sq_diff;	/* 48: the upper one's squared less the lower one's */
	TAG_CURVE	curve[3];	/* 4c */
	TAG_KEY	turn_key;		/* ac */
	TAG_KEY	ang_key;		/* b4 */
} TAG_LIMB;

typedef struct TAG_WAIST {
	VECTOR	pos;			/* 00 */
	VECTOR	old;			/* 0c: where it was a frame ago, */
	VECTOR	move;			/* 18: and its move from there */
	TAG_CURVE	curve[3];	/* 24 */
} TAG_WAIST;

typedef struct TAG_BODY {
	JOINT	turn;			/* 00 */
	TAG_KEY	key;			/* 0c */
} TAG_BODY;

/* the partner's work, in a tag battle */
typedef struct TAG_WORK {
	Sint32	state;			/* 00: TAG_, 0 once the partner is there, or gone */
	Uint8	on;				/* 04 */
	Uint8	pl;				/* 05: the side it is of */
	Uint8	chr;			/* 06 */
	Uint8	costume;		/* 07: its costume, as PL_INFO.costume */
	Uint8	slot;			/* 08: the data slot its file is in, */
	Uint8	mot_slot;		/* 09: and the one its motion is from */
	Uint8	flip;			/* 0a: its motion is played with left and right the other way round */
	Sint8	flip_next;		/* 0b: and so will the next be */
	VECTOR	pos;			/* 0c */
	Float	rate;			/* 18: how much of it shows, */
	Float	rate_add;		/* 1c: and what that grows by a frame */
	VECTOR	move;			/* 20: how far it moved this frame */
	VECTOR	*bone;			/* 2c: its skeleton */
	Uint16	ang;			/* 30 */
	Uint16	ang_shown;		/* 32: ang, as the motion was last played */
	Uint16	turn;			/* 34: what the motion turns it by at the end */
	Uint16	motion;			/* 36 */
	Uint16	mix_time;		/* 38 */
	Uint8	other_mot;		/* 3a: its motion is the other's; not read */
	Uint8	unk_3B;			/* not used */
	Uint16	no;				/* 3c: the motion shown, */
	Uint16	frame;			/* 3e: and its frame */
	Uint16	wait;			/* 40: the frame the script waits for */
	Uint16	hold;			/* 42: the frames the motion is still held */
	Float	speed;			/* 44 */
	Uint8	unk_48[0x4C - 0x48];	/* not used */
	Sint16	*script;		/* 4c: the script's next word */
	Sint16	**scripts;		/* 50 */
	MOT_DATA	**mot;		/* 54 */
	Float	push;			/* 58: how much of its step it makes, near the players */
	TAG_WAIST	waist;		/* 5c */
	TAG_LIMB	limb[LIMB_MAX];			/* e0 */
	TAG_BODY	body[BODY_JOINT_MAX];	/* 3d0 */
} TAG_WORK;

extern TAG_WORK tag_work;

#define TAG_MODEL		2			/* the model that is the partner's, after the players' */

/* what tag_work.motion is as the partner leaves, and as it leaves with its back turned */
#define MOTION_LEAVE		0x20A3
#define MOTION_LEAVE_TURNED	0x20C8

/* what the partner does once its move is over */
#define PARTNER_HOLD	1	/* it stays as it is */
#define PARTNER_LEAVE	2	/* turns and goes */
#define PARTNER_NEXT	4	/* goes on with TAG_WORK.motion */

extern void partner_in_set( Sint32 pl, Sint32 motion, VECTOR *pos ) ;
extern void partner_leave_set( Sint32 pl, Sint32 motion ) ;
extern void partner_stay_set( Sint32 pl ) ;
extern void partner_throw_set( Sint32 pl, Sint32 motion, VECTOR *pos ) ;
extern void partner_end_set( Uint32 kind ) ;
extern void partner_end( void ) ;
extern void partner_init( void ) ;
extern void partner_main( void ) ;

extern void partner_draw( void ) ;

#endif
