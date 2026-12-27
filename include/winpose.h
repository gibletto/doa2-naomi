/* The poses of a round's end and the entrances (winpose.c). */
#ifndef WINPOSE_H
#define WINPOSE_H

#include "types.h"

/* a character's own poses: the winner's button picks one of the first three */
#define WP_WIN		0		/* and two more */
#define WP_WIN_MAX	3
#define WP_PERFECT	3		/* it was not hit */
#define WP_PERFECT_ALL	4		/* nor in any round of the match */
#define WP_LOSE		5
#define WP_APPEAR	6
#define WP_MAX		7

#define WP_SPECIAL	7		/* no place in the list: the character's one move for it */

/* a pose for a certain other (win_cond_ck) */
typedef struct WIN_POSE {
	Uint8	cond;			/* 00: the other's character, or WIN_; a number of wins in the lists by those */
	Uint16	move;			/* 02: MOVE_NONE ends the list */
} WIN_POSE;

#define WIN_STAGE( n )	( 0xE0 | ( n ) )	/* the story's nth stage, from 1 */
#define WIN_COM		0xFC		/* this one is the computer's Kasumi (PL_INFO.costume 2 or 3), who has no others */
#define WIN_MAN		0xFD		/* the other is a man */
#define WIN_WOMAN	0xFE
#define WIN_ANY		0xFF

/* and a whole set of poses for one */
typedef struct WIN_CHR {
	Uint8	chr;			/* 00: CHR_ANY ends the list */
	Uint8	cond;
	Uint16	*pose;			/* 04: WP_MAX moves */
} WIN_CHR;

/* a pose of a pair, by the partner */
typedef struct TAG_POSE {
	Uint8	chr;			/* 00: the partner's, or CHR_ANY */
	Uint16	with;			/* 02: the partner's move */
	Uint16	move;			/* 04: its own, MOVE_NONE ends the list */
	Float	side;			/* 08: how far beside it the partner stands */
	Float	front;			/* 0c: and before it */
} TAG_POSE;

/* a character's move */
typedef struct CHR_POSE {
	Uint8	chr;
	Uint16	move;			/* 02: MOVE_NONE ends the list */
} CHR_POSE;

/* of the shared work (work.c) */
extern Uint8 win_pose;

extern void win_init( void ) ;
extern Uint8 win_cond_ck( Sint32 pl, Uint8 cond ) ;
extern Uint16 *chr_pose_get( Sint32 pl ) ;
extern void win_pose_get( void ) ;
extern void win_main( void ) ;
extern void lane_stop( Sint32 pl ) ;
extern void tag_win_set( Sint32 pl ) ;
extern void appear_set( Sint32 pl ) ;
extern void tag_appear_set( Sint32 pl ) ;
/* partner_pose_set's kinds: what the partner does after its part */
#define TP_APPEAR	0		/* stands by */
#define TP_WIN		1		/* holds the pose */

extern void partner_pose_set( Sint32 pl, TAG_POSE *rec, Sint32 kind ) ;
extern void win_pos_set( Sint32 pl ) ;
extern Sint32 win_turn( Sint32 pl ) ;
extern Uint8 win_pose_ck( Sint32 pl ) ;

#endif
