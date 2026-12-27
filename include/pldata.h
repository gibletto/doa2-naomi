/* What pushes a player and throws it up, by attack, reaction and character (pldata.c). */
#ifndef PLDATA_H
#define PLDATA_H

#include "types.h"
#include "matrix.h"
#include "player.h"

#define PUSH_ROW		7
#define PUSH_ATT_MAX	12

/* how a hit pushes back: by the attack's height, side and hold class, and MD_MOVE_REC.push */
typedef struct PUSH_REC {
	Float	spd;			/* 00: a frame, less by how far apart the two are */
	Float	brake;			/* 04: taken from it each frame */
	Float	dist;			/* 08: no push from here on */
	Sint32	ang;			/* 0c: how far aside, by the foot it hits with */
} PUSH_REC;

extern PUSH_REC push_data[PUSH_ATT_MAX][PUSH_ROW];
extern PUSH_REC push_data2[];			/* classes from 8 on, the same for every attack */
extern Float push_first;				/* how much of it the first frame makes */

/* how a hit throws the player up, by MOVE_ACT.fly */
typedef struct FLY_DATA {
	Sint32	ang;			/* 00: how steeply */
	Float	spd;			/* 04 */
	Uint8	fall;			/* 08: its FLY_FALL */
} FLY_DATA;

#define FLY_DATA_MAX	137

/* and what slows it down */
typedef struct FLY_FALL {
	Float	add;			/* 00: how much faster it falls each frame, as it goes up */
	Float	add2;			/* 04: and as it comes down */
	Float	rate;			/* 08: of the speed along the ground kept each frame */
	Float	brake;			/* 0c: taken from that as well */
} FLY_FALL;

/* what an attack's knockback class makes of it, by PL_INFO.hit_kind */
typedef struct KNOCK {
	Sint32	ang;			/* 00: added */
	Float	rate;
} KNOCK;

/* a jump, by the kind and the way it goes */
typedef struct JUMP_DATA {
	Sint32	time;
	Float	dist;
} JUMP_DATA;

typedef struct JUMP_FALL {
	Float	add;
	Float	rate_x, rate_z;
} JUMP_FALL;

#define JUMP_FALL_NOW	1				/* the one all jumps use */

/* a step of going round the other */
typedef struct ROUND_STEP {
	Sint32	ang;			/* 00: from the line to the other */
	Float	spd;
} ROUND_STEP;

#define ROUND_STEP_MAX	5

#define BODY_RATE		( 1.0F - 0.2F )	/* what body_rate is while two are apart */
#define BUILD_MAX		3		/* chr_build's */

typedef ROUND_STEP ROUND_ROW[ROUND_STEP_MAX];

extern ROUND_ROW *round_tbl[];				/* by character, near and far */
extern VECTOR drop_center, drop_center2;	/* the round places below two stages */
extern Float drop_center_r, drop_center2_r;
extern Float apart_spd[PL_MAX];			/* how fast two that touch go apart */
extern Float body_rate_old;
extern Float apart_add;
extern Float chr_light[];				/* how light each character is, 1.0 for most: a hit throws it that much faster */
extern FLY_DATA fly_data[];
extern FLY_FALL fly_fall[];
extern KNOCK *knock_tbl[];				/* by MD_ATTACK_REC.knockback */
extern JUMP_DATA jump_data[3][3];
extern JUMP_FALL jump_fall[];
extern Float fly_height[];				/* by character, a flight starts at this from the ground */
extern Uint8 chr_build[];				/* by character, how heavy: 0 to 2 */
extern Float build_push[BUILD_MAX][BUILD_MAX];	/* how far one takes the other along */

#endif
