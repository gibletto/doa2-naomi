/* Players off the ground, and what keeps two of them apart (plfly.c). plpos.h has the routines plmove.c calls too:
   it takes air_now_ck otherwise, and so can't include this. */
#ifndef PLFLY_H
#define PLFLY_H

#include "types.h"
#include "matrix.h"

extern void fly_start( Sint32 pl ) ;
extern void fly_main( Sint32 pl ) ;
extern void jump_start( Sint32 pl ) ;
extern Float box_room_get( Sint32 pl, Float len ) ;
extern void jump_main( Sint32 pl ) ;
extern void down_att_start( Sint32 pl ) ;
extern void down_att_main( Sint32 pl ) ;
extern void edge_drop_set( Sint32 pl ) ;
extern Sint32 edge_wall_get( Sint32 *ang, Float *dist, Float x, Float z ) ;
extern void edge_drop_calc( Sint32 pl ) ;
extern void drop_main( Sint32 pl ) ;
extern void pair_shift( Sint32 pl ) ;
extern Uint8 air_now_ck( Sint32 pl ) ;
extern void ground_keep( void ) ;
extern void pl_land( Sint32 pl ) ;
extern void drop_start( Sint32 pl ) ;
extern Sint32 drop_time_get( Sint32 pl ) ;
extern void round_step( Sint32 pl ) ;
extern void near_push_get( Sint8 *on, Float *len, Sint32 *ang, Sint32 pl ) ;
extern void body_near_fit( void ) ;
extern void body_push_main( void ) ;
extern void ground_fit( void ) ;
extern void bankotsu_down_move( Sint32 pl ) ;
extern void push_vec_get( VECTOR *v, Sint32 pl, Sint32 ang, Float len ) ;
extern Sint32 body_ang_get( Sint32 pl ) ;
extern void screen_pos_get( VECTOR *scr, VECTOR *pos ) ;
extern void tag_move_fit( Sint32 pl ) ;
extern void tag_move_main( void ) ;

#endif
