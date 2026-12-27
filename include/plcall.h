/* plmove.c's routines that every caller takes as they are. The rest are in plmove.h: ground.c and others were
   compiled with other types for some of those, and so can't include it. */
#ifndef PLCALL_H
#define PLCALL_H

#include "types.h"
#include "player.h"
#include "movedata.h"

/* what pl_cond_ck asks of a player. THROWN and FLOWN are what the other character's moves do to it */
enum {
	PC_OPP_AWAY,			/* 0: the other is in a move that goes round or over it */
	PC_OPP_TAKEN,			/* 1: the other is thrown or hit by one of its own that turns it */
	PC_TURN,				/* 2: turns fast */
	PC_KEEP,				/* 3: keeps its way: standing, crouching */
	PC_DASH,				/* 4 */
	PC_TURNED,				/* 5: begins with the back turned */
	PC_THROW_NEXT,			/* 6: a throw or hold that goes on from another */
	PC_THROWN_HIGH,			/* 7: an attack takes it out of the air with more of its strength */
	PC_GUARD,				/* 8 */
	PC_ATT_TWO,				/* 9: an attack with a second record */
	PC_FOOT,				/* 10: the other foot is in front */
	PC_FLOWN,				/* 11: thrown up by a hit */
	PC_AWAY,				/* 12: PC_OPP_AWAY, of itself */
	PC_13,					/* 13: nothing */
	PC_THROWN_WALL,			/* 14 */
	PC_IZUNA,				/* 15: in HAYABUSA's throws in the air */
	PC_THROWN_AIR,			/* 16: and those of others */
	PC_ATT_GRAB,			/* 17: an attack that takes hold */
	PC_THROWN_EDGE,			/* 18: in a throw that can go over an edge */
	PC_EIN_JUMP				/* 19: in EIN's MOVE_JUMP_FRONT_B2; never asked */
};

/* throw_dir_get: where the other is as it lies; 4 more when it lies on its face */
#define DIR_HEAD		0
#define DIR_FEET		1
#define DIR_LEFT		2
#define DIR_RIGHT		3
#define DIR_FACE		4

/* side_ck: how far round a back is */
#define SIDE_STANCE		0		/* by the character's stance */
#define SIDE_WIDE		1		/* past a right angle */
#define SIDE_NARROW		2		/* past 40 degrees */

/* the way a player faces, and where the other is */
extern Sint32 view_back_ck( Sint32 pl ) ;
extern Uint8 pl_back_ck( Sint32 pl ) ;
extern Uint8 view_side_get( Sint32 pl ) ;
extern Uint8 back_now_get( Sint32 pl ) ;
extern Uint8 side_ck( Sint32 pl, Sint32 ang, Sint32 kind ) ;
extern Sint32 pl_way_get( Sint32 pl ) ;
extern Sint32 lie_ang_get( Sint32 pl ) ;
extern Sint32 opp_ang_get( Sint32 pl ) ;

/* what it is doing */
extern Sint32 pl_air_ck( Sint32 pl ) ;
extern Uint8 slot_fly_get( Sint32 pl ) ;
extern Uint8 clash_grab_ck( Sint32 pl ) ;
extern Uint8 scene_ck( void ) ;
extern Uint8 hold_odd_ck( Uint16 hold ) ;
extern Sint32 tag_throw_ck( Sint32 pl ) ;			/* a throw with the partner can be made, */
extern Sint32 tag_throw_ck2( Sint32 pl ) ;			/* by three lists */
extern Sint32 tag_throw_ck3( Sint32 pl ) ;

/* the move it begins, and what a hit or a throw makes of it */
extern void move_set( Uint16 move, Sint32 pl, Uint8 stat ) ;
extern Uint16 react_counter_get( Sint32 pl, PL_INFO *p ) ;
extern Uint8 wall_hit_kind_set( Sint32 pl ) ;
extern MD_THROW_REC *throw_rec_get( Sint32 pl ) ;

#endif
