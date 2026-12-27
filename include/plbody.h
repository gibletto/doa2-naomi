/* The shapes on the players' bones: which parts can be hit, hit the other or push it, and where they are. */
#ifndef PLBODY_H
#define PLBODY_H

#include "types.h"
#include "player.h"
#include "matrix.h"
#include "model.h"

/* of the shared work (work.c) */
extern Uint8 body_part_none[2];	/* no part of it can be hit (body_part_set's class 0) */
extern VECTOR body_ball[PL_MAX][BODY_PART_MAX] ;
extern Float body_ball_r[PL_MAX][BODY_PART_MAX] ;
extern PART touch_part[PL_MAX][TOUCH_PART_MAX];
extern CAPSULE touch_capsule[PL_MAX][TOUCH_PART_MAX] ;
extern Float touch_capsule_r[PL_MAX][TOUCH_PART_MAX] ;
extern VECTOR touch_ball[PL_MAX][TOUCH_PART_MAX] ;
extern Float touch_ball_r[PL_MAX][TOUCH_PART_MAX] ;
extern CAPSULE body_capsule[PL_MAX][BODY_PART_MAX] ;
extern Float body_capsule_r[PL_MAX][BODY_PART_MAX] ;
extern VECTOR att_ball[PL_MAX][ATT_PART_MAX] ;
extern Float att_ball_r[PL_MAX][ATT_PART_MAX] ;
extern PART att_part[PL_MAX][ATT_PART_MAX];
extern PART body_part[PL_MAX][BODY_PART_MAX];

extern Sint32 ball_ball_ck( VECTOR *a, Float ar, VECTOR *b, Float br ) ;
extern Sint32 capsule_ball_ck( CAPSULE *a, Float ar, VECTOR *b, Float br ) ;

/* touch_part_set: which shapes push the other. 6, 7, 9 and 10 are only for scripts (MC_TOUCH_PART) */
#define TOUCH_STAND		0
#define TOUCH_ATT		1		/* attacking */
#define TOUCH_AIR		2
#define TOUCH_LIE		3
#define TOUCH_OTHER		4		/* falling, getting up and the like */
#define TOUCH_MOVE		5		/* on its feet, but not still */
#define TOUCH_REEL		8		/* hit, and still on its feet */

/* plbody.c */
extern void bone_pos_set( Sint32 pl ) ;
extern void pl_pos_calc( Sint32 pl ) ;
extern Sint32 bone_shape_set( Sint32 pl, Sint32 bone ) ;
extern void att_shape_set( Sint32 pl, Sint32 bone, Sint32 no ) ;
extern void body_shape_set( Sint32 pl, Sint32 bone, Sint32 no ) ;
extern void body_ball_set( Sint32 pl, Sint32 bone, Uint8 shape ) ;
extern void body_capsule_set( Sint32 pl, Sint32 bone, Uint8 shape ) ;
extern void touch_pos_set( Sint32 pl ) ;
extern void touch_shape_set( Sint32 pl, Sint32 no ) ;
extern void touch_ball_set( Sint32 pl, Sint32 no, Uint8 shape ) ;
extern void touch_capsule_set( Sint32 pl, Sint32 no, Uint8 shape ) ;
extern Sint32 touch_capsule_ck( Sint32 no, Sint32 no2 ) ;
extern void touch_part_main( void ) ;

extern void body_part_init( Sint32 pl ) ;
extern void att_part_set( Sint32 pl, Uint16 no ) ;
extern void body_part_set( Sint32 pl, Uint16 no ) ;

extern Sint32 body_touch_ck( void ) ;

#endif
