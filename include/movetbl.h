/* The lists of moves the move engine looks things up in (movetbl.c): by character, by the way a player lies, by what
   a move does to the other. */
#ifndef MOVETBL_H
#define MOVETBL_H

#include "types.h"

/* an attack that throws its victim at a wall (a list per character, by move) */
typedef struct WALL_MOVE {
	Uint16	move;			/* 00: MOVE_NONE ends the list */
	Float	dist;			/* 04: how near the wall must be */
	Float	unk_08;			/* 08: 0.3 in all; nothing reads it */
	Uint8	kind;			/* 0c: WALL_MID, WALL_HIGH or WALL_BACK_AIR: the row of wall_react */
	Uint8	when;			/* 0d: WALL_ANY or WALL_COUNTER */
} WALL_MOVE;

#define WALL_MID		0		/* WALL_MOVE.kind: nearly all of the middle attacks, */
#define WALL_HIGH		1		/* and of the high ones */
#define WALL_BACK_AIR	2		/* turns one who is in the air */

#define WALL_ANY		0		/* WALL_MOVE.when: at any hit */
#define WALL_COUNTER	1		/* only at a counter, in the air or at the last */

extern WALL_MOVE *wall_move[];			/* by character */
extern Sint16 wall_react[3][2];			/* reactions at a wall, by WALL_MOVE.kind, front and back */

/* a throw that ends in another move at a wall */
typedef struct THROW_WALL {
	Uint8	chr;
	Uint16	move;			/* 02: MOVE_NONE ends the list */
	Uint16	move_wall;		/* 04: and the next is the other's */
	Float	near;			/* 08: how near the wall must be, 0 for any */
	Float	dist;			/* 0c: how far from it the other is put, 0 for not */
	Uint8	back;			/* 10: 1 when its back hits the wall */
} THROW_WALL;

extern THROW_WALL throw_wall_tbl[];

/* an attack made from close by (a list per character) */
typedef struct NEAR_MOVE {
	Uint16	move;			/* 00: MOVE_NONE ends it */
	Float	start;			/* 04: how close as it begins */
	Float	hit;			/* 08: and as it hits */
} NEAR_MOVE;

extern NEAR_MOVE *near_move[];

extern Sint32 hold_ang[8];				/* the way a throw takes one who lies (DIR_) */
extern Uint16 hold_away_move[20];		/* the move of each hold from HOLD_ALL_1 on */

/* the ends of a stun, by from behind, hold and side */
extern Uint16 stun_fall_move[2][6][2];
extern Uint16 stun_react_move[2][6][2];
extern Uint16 stun_edge_move[2][6][2];

/* an act and move of a character, in the lists of pl_cond_ck; MOVE_NONE ends one */
typedef struct MOVE_COND {
	Uint8	chr;			/* 00: or CHR_ANY */
	Uint8	act;
	Uint16	move;
} MOVE_COND;

#define CHR_ANY		0xFF
#define ACT_ANY		0xFF		/* in the last, beside MOVE_NONE */

extern MOVE_COND turn_list[];
extern MOVE_COND keep_list[];
extern MOVE_COND dash_list[];
extern MOVE_COND away_list[];
extern MOVE_COND opp_taken_list[];
extern MOVE_COND turned_list[];
extern MOVE_COND throw_next_list[];
extern MOVE_COND thrown_high_list[];
extern MOVE_COND guard_list[];
extern Sint32 chr_back_ang[][2];		/* how far round each character still faces the other, to each side */
extern MOVE_COND thrown_edge_list[];
extern MOVE_COND att_two_list[];
extern MOVE_COND foot_list[];
extern MOVE_COND flown_list[];
extern MOVE_COND izuna_list[];
extern MOVE_COND thrown_air_list[];
extern MOVE_COND att_grab_list[];

/* a move some characters change for another as they lie: the women, hit there */
typedef struct WOMAN_MOVE {
	Uint8	chr;			/* 00: the other's, or CHR_ANY */
	Uint16	move;			/* 02: MOVE_NONE ends the list */
	Uint16	to;				/* 04 */
} WOMAN_MOVE;

extern Uint8 chr_woman[];				/* by character */
extern WOMAN_MOVE woman_move[];
extern Sint32 getup_ang[8];				/* the way each move of getting up goes */
extern MOVE_COND ein_jump_list[];
extern MOVE_COND thrown_wall_list[];

/* a throw with the partner (lists by kind and character) */
typedef struct TAG_THROW {
	Uint8	chr;			/* 00: the partner's, or CHR_ANY */
	Uint16	move;			/* 02: MOVE_NONE ends the list */
	Uint16	with;			/* 04: the partner's own part in it, MOVE_NONE when it only takes the throw over */
	Float	dist;			/* 08: how far from the other the partner comes in */
} TAG_THROW;

extern TAG_THROW *tag_throw[], *tag_throw2[], *tag_throw3[];

#define TAG_THROW_LIST( rec, kind, p ) \
	switch( kind ) { \
	case 0: rec = tag_throw[p->chr] ; break ; \
	case 1: rec = tag_throw2[p->chr] ; break ; \
	case 2: \
	default: rec = tag_throw3[p->chr] ; break ; \
	}

/* the throw a character takes over from its partner (by character) */
typedef struct TAG_THROW_OVER {
	Uint16	move;			/* 00: the one it comes in with */
	Uint16	next;			/* 02: and the one it makes */
	Float	dist;			/* 04: added to TAG_THROW.dist */
} TAG_THROW_OVER;

extern TAG_THROW_OVER tag_throw_over[];

/* a throw of a pair that needs room behind the other */
typedef struct THROW_ROOM {
	Uint8	chr;
	Uint16	move;			/* 02: MOVE_NONE ends the list */
	Float	side;			/* 04: where it reaches, from the other */
	Float	front;			/* 08 */
} THROW_ROOM;

extern THROW_ROOM throw_room[], throw_room2[];

/* where a move that takes a player over an edge has to be made (by motion) */
typedef struct EDGE_MOVE {
	Uint16	motion;			/* 00: MOVE_NONE ends the list */
	Float	dist;			/* 04: how near the edge must be */
	Sint32	ang;			/* 08: the way it goes, from the player's */
	Uint8	kind;			/* 0c: 1 when it turns as it falls */
} EDGE_MOVE;

extern EDGE_MOVE edge_moves[];

/* what a reaction becomes when it ends the round: this one, or its pair after it */
typedef struct REACT_KO {
	Uint16	move;			/* 00: MOVE_NONE ends the list */
	Uint16	ko;
} REACT_KO;

extern REACT_KO react_ko[];

/* a pose for one a hit has turned round */
typedef struct POSE_SWAP {
	Uint8	pose;			/* 00: 0xFF ends the list */
	Uint8	to;
} POSE_SWAP;

#define POSE_NONE		0xFF	/* ends pose_swap_tbl */
extern POSE_SWAP pose_swap_tbl[];
extern Uint16 down_motion[];			/* the motions down_motion_ck looks for */
extern Uint16 turn_motion[];			/* and those a hit from behind turns the player round for */

extern Uint16 *throw_loose[];			/* by character, moves throw_loose_ck looks for */

/* a throw reached for that throw_catch_ck looks for */
typedef struct THROW_CATCH {
	Uint8	chr;
	Uint16	move;			/* 02: MOVE_NONE ends the list */
} THROW_CATCH;

extern THROW_CATCH throw_catch_tbl[];

/* an attack a throw still takes a player out of as it begins */
typedef struct THROW_OK {
	Uint8	chr;
	Uint16	move;			/* 02: MOVE_NONE ends the list */
	Uint8	frame;			/* 04: up to this one */
} THROW_OK;

extern THROW_OK throw_ok_tbl[];

#endif
