/* Where the players are (plpos.c, plfly.c): what moves them off their motions' own way. */
#ifndef PLPOS_H
#define PLPOS_H

#include "types.h"
#include "matrix.h"
#include "player.h"
#include "hitmap.h"

/* air_mode: what has a player off the ground */
#define AIR_NONE		0
#define AIR_JUMP		1
#define AIR_DOWN_ATT	2
#define AIR_EDGE		3		/* over an edge */

/* of the shared work (work.c) */
extern Float body_rate;
extern STG_SIDE stg_side;

/* where the bodies are and how they move */
extern Float air_spd_x[PL_MAX];			/* a player's speed off the ground */
extern Float air_spd_y[PL_MAX];
extern Float air_spd_z[PL_MAX];
extern Float throw_vec_x, throw_vec_y, throw_vec_z;
extern Sint32 air_mode[PL_MAX];			/* AIR_ */
extern VECTOR body_pos[PL_MAX][2];
extern VECTOR tag_pos[PL_MAX];			/* where its partner comes in */
extern Float ground_kept[PL_MAX];
extern Uint8 stat_old;					/* fight_stat last frame */
extern Float fall_add[PL_MAX];			/* how much faster a player falls each frame */
extern Float fall_add2[PL_MAX];			/* and once it comes down */
extern Float air_rate_xz[PL_MAX];		/* FLY_FALL.rate, and .brake along its way */
extern Float air_brake_x[PL_MAX], air_brake_z[PL_MAX];
extern Float body_push[PL_MAX][2];		/* how far the other's body has pushed it */
extern PL_POS pos_kept[PL_MAX];
extern PL_POS fly_moved[PL_MAX];
extern Uint8 round_far[PL_MAX];			/* which of round_tbl's rows: 1 once the other is far */

/* how far apart two places are along the ground */
#define DIST_SET( dist, pos, p ) { \
	Float x, z ; \
 \
	x = ( pos )->x - ( p )->x ; \
	z = ( pos )->z - ( p )->z ; \
 \
	*( dist ) = nlAbsSqrt( x * x + z * z ) ; \
}

typedef struct PUSH_XZ {
	Float	x, z;
} PUSH_XZ;

#define PUSH_X	0
#define PUSH_Z	1

/* plpos.c */
extern void pl_pos_task( void ) ;
extern void pl_pos_init( Sint32 pl ) ;
extern void pos_init( void ) ;
extern Sint32 body_push_off_ck( void ) ;
extern void hit_push( void ) ;
extern void pos_nop( void ) ;
extern void off_ground_main( void ) ;
extern void edge_drop_start( Sint32 pl ) ;
extern void round_step_all( void ) ;
extern void body_push_set( Uint8 pl, Uint8 to, Float dist ) ;
extern void body_push_back( Uint8 pl, Uint8 to, Float dist ) ;
extern void throw_vec_set( Sint32 ang, Sint32 rise, Float len ) ;

/* plfly.c, whose others are in plfly.h: plmove.c uses these, and calls one of those with other types */
extern Uint8 edge_fly_ck( Sint32 pl, PL_INFO *p ) ;
extern Float ground_y_get( Sint32 pl ) ;
extern Float ground_y_pos( Sint32 pl, Float x, Float z ) ;
extern Uint8 fly_get( Sint32 *ang, Float *speed, Sint32 pl, Uint16 move ) ;
extern Sint32 jump_time_get( Sint32 pl ) ;

#endif
