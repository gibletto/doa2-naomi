/* What becomes of a player in the moves all characters share, and the poses it is left in (reacttbl.c). */
#ifndef REACTTBL_H
#define REACTTBL_H

#include "types.h"

/* what becomes of a player in a move (section 8, and a table of the shared ones) */
typedef struct MOVE_ACT {
	Uint16	motion;			/* 00 */
	Uint8	pose;			/* 02: what it leaves the player in (pose_tbl) */
	Sint8	act;			/* 03: ACT_ */
	Uint8	stun;			/* 04: how long it reels, 0xFF for the usual */
	Uint8	unk_05[3];		/* not used */
	Sint32	ang;			/* 08: the way it is thrown, from the attack's */
	Uint8	fly;			/* 0c: how it is thrown up, 0xFF for not */
	Uint8	unk_0D[0x10 - 0x0D];	/* not used */
} MOVE_ACT;

#define STUN_USUAL	0xFF		/* MOVE_ACT.stun */
#define FLY_NONE	0xFF		/* and .fly */

/* moves from here on are the other player's: what its throws and attacks put this one in */
#define MOVE_OTHER_TOP	0x229
#define MOVE_REACT_TOP	30		/* and from here to there reactions all characters share */
#define MOVE_REACT_SINGLE	0x136	/* from here on they aren't in pairs, one for each foot */

extern MOVE_ACT move_act_tbl[];			/* the shared ones */

/* the pose a move leaves its player in (byte 2 of its record), and where that goes on */
typedef struct POSE_NEXT {
	Uint16	kind;			/* 00: 1 when the move is one of the reactions: it is on its way down, or lies */
	Uint16	move;			/* 02 */
} POSE_NEXT;

/* the poses, places in pose_tbl. The others have no names: most are ways to lie, or stances of one character */
#define POSE_STAND		0
#define POSE_FRONT		1
#define POSE_BACK		2
#define POSE_CROUCH		3
#define POSE_CROUCH_FRONT	4
#define POSE_CROUCH_BACK	5
#define POSE_LIE		6		/* on the back */
#define POSE_LIE_FACE	7		/* on the face */
#define POSE_LEVER		73		/* stands, or crouches when the lever is down */

extern POSE_NEXT pose_tbl[];

extern Float counter_frames;
extern Float down_att_fall;
extern Uint8 ukemi_time[2];		/* frames to press a button in when falling */

#endif
