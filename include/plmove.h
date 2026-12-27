#ifndef PLMOVE_H
#define PLMOVE_H

/* plmove.c's routines, as it and the modules that include this know them. Others declare their own:
   they take the results as int. */

#include "types.h"
#include "player.h"
#include "matrix.h"
#include "movetbl.h"
#include "reacttbl.h"

#define GENFU_TURN_THROW	0x12D	/* turns the other round, and goes on */

/* in a move of the change between partners */
#define TAG_MOVE_CK( p )	( p->act == ACT_OTHER && ( p->move == MOVE_TAG_IN || p->move == MOVE_TAG_CHANGE || p->move == MOVE_TAG_CHANGE2 ) )

/* part_side_get: the side of the body an attack is made with */
#define LIMB_0			0
#define LIMB_1			1
#define LIMB_BOTH		2		/* or neither */

/* the moves' records (plmove.c) */
extern void pl_work2_init( void ) ;
extern Uint8 att_kind_get( Uint8 no, Sint32 pl ) ;
extern Uint8 move_att_kind( Sint32 pl ) ;
extern Uint16 att_hold_get( Uint8 no, Sint32 pl ) ;
extern Uint8 move_attack( Sint32 pl ) ;
extern Uint8 stun_time_get( Sint32 pl ) ;
extern Sint32 pl_act_get( Sint32 pl ) ;
extern Uint8 pl_react_act_get( Sint32 pl ) ;
extern Uint8 move_act( Uint16 move, Sint32 pl ) ;
extern Sint32 react_act_get( Uint16 move, Sint32 pl ) ;
extern Uint16 stand_move_set( Sint32 pl ) ;

/* the way a player faces (plmove.c) */
extern void pl_dir_main( void ) ;
extern Uint8 pl_cond_ck( Sint32 pl, Sint32 no ) ;
extern Uint8 cond_list_ck( MOVE_COND *list, PL_INFO *who_chr, PL_INFO *p ) ;
extern Sint32 axis_turn_get( Sint32 way ) ;
extern void pl_turn( Sint32 pl, Sint32 kind ) ;
extern Sint32 turn_limit( Sint32 pl, Sint32 kind, Sint32 ang ) ;
extern void pl_turn_add( Sint32 pl, Sint32 kind ) ;
extern Uint8 att_turn( Sint32 pl ) ;
extern Sint32 face_ang_get( Sint32 pl, Sint32 kind ) ;
extern void foot_swap( Sint32 pl ) ;
extern void pl_face_set( Sint32 pl ) ;
extern void side_old_save( Sint32 pl ) ;
extern Uint8 pl_back_opp_ck( Sint32 pl, Sint32 kind ) ;
extern Uint8 pl_side( Sint32 pl ) ;

/* the moves that begin, the throws and holds, and what the moves' records say (plmove.c) */
extern void throw_wall_start( Sint32 pl, Float dist ) ;
extern void throw_wall_set( Sint32 pl ) ;
extern void hold_pos_set( Sint32 pl, Uint8 dir ) ;
extern void move_att_set( Sint32 pl ) ;
extern void fall_move_set( Uint16 move, Sint32 pl ) ;
extern void react_move_set( Uint16 move, Sint32 pl ) ;
extern void pl_old_save( void ) ;
extern Uint8 throw_fall_hit_get( Sint32 pl ) ;
extern Uint8 throw_fall_ck( Sint32 pl ) ;
extern Uint8 throw_edge_stay_get( Sint32 pl ) ;
extern Uint8 throw_wall_get( Sint32 pl ) ;
extern Uint8 damage_get( Sint32 pl ) ;
extern Uint8 other_damage_get( Sint32 pl ) ;
extern Uint16 att_damage_get( Sint32 pl ) ;
extern Uint16 att_next_get( Sint32 pl ) ;
/* whose attack wins when two meet: the second player's, neither, or the first's */
#define ATT_WIN_SECOND		0
#define ATT_WIN_SAME		1
#define ATT_WIN_FIRST		2
extern Uint8 att_rank_ck( void ) ;
extern void hold_time_get( Uint16 move, Uint8 pl ) ;
extern MOVE_ACT *move_act_get( Sint32 pl, Sint32 from, Uint16 move ) ;
extern Uint8 pl_fly_get( Sint32 pl ) ;
extern Uint8 react_fly_get( Sint32 pl, Uint16 move ) ;
extern Sint32 hit_back_ck( Sint32 pl ) ;
extern Uint16 motion_get( Sint32 pl ) ;
extern void move_time_get( Uint16 move, Uint8 pl ) ;
extern Uint8 pose_stand_ck( Sint32 pl ) ;
extern Sint32 react_fall_ck( Sint32 pl, Uint16 move ) ;
extern void ukemi_set( Uint8 pl, PL_INFO *p ) ;
extern Uint8 throw_turn_ck( PL_INFO *p ) ;
extern Uint8 hold_counter_get( Sint32 pl ) ;
extern Uint8 throw_counter_get( Sint32 pl ) ;
extern Uint8 move_dist_ck( Sint32 pl, Uint8 kind ) ;
extern Uint8 hold_class_ck( Uint16 hold, Sint32 pl ) ;
extern Uint8 throw_back_get( Sint32 pl ) ;
extern Uint8 next_hold_ck( Sint32 pl ) ;
extern void pl_air_set( Sint32 pl ) ;
extern Uint16 hold_move_get( Uint16 hold, Sint32 pl ) ;
extern Uint16 throw_move_get( Uint16 kind, Sint32 pl ) ;
extern Uint8 throw_dir_get( Sint32 pl ) ;
extern void pose_next_set( Sint32 pl ) ;
extern Sint8 foot_get( Sint32 pl ) ;
extern Uint8 att_limb_get( Sint32 pl ) ;
extern Uint8 part_side_get( Sint32 pl, Sint32 left, Sint32 right ) ;
extern Uint8 opp_away_ck( Sint32 pl ) ;
extern Uint8 away_ck( PL_INFO *p ) ;
extern Uint16 hold_take_get( Sint32 pl ) ;
extern Uint16 hold_take_kind_get( Sint32 pl, Sint32 kind ) ;
extern Uint16 stun_end_get( Sint32 pl, Sint32 kind ) ;
extern Uint8 hold_hit_ck( Sint32 pl ) ;
extern Uint8 att_hit_ck( Sint32 pl ) ;
extern Uint8 air_hit_ck( Sint32 pl ) ;
extern Uint8 hold_no_get( Sint32 pl ) ;
extern void info_damage_set( Sint32 pl, Uint8 act ) ;
extern void info_lever_set( Sint32 pl ) ;
extern void info_att_set( Sint32 pl ) ;
extern void info_throw_set( Sint32 pl ) ;
extern void info_hold_set( Sint32 pl ) ;
extern void att_info_set( Sint32 pl ) ;
extern void pl_way_disp( void ) ;
extern void woman_move_set( Sint32 pl ) ;
extern Uint8 react_now_ck( Sint32 pl ) ;
extern Uint8 hurt_ck( Sint32 pl ) ;
extern Uint8 hit_kind_back_ck( Uint8 kind ) ;
extern Uint8 hit_kind_counter( Uint8 kind ) ;
extern Uint8 hit_kind_normal( Uint8 kind ) ;
extern Uint8 hit_kind_turn( Uint8 kind ) ;
extern void move_work_set( Sint32 pl ) ;
extern Uint16 react_get( Sint32 pl, Sint32 kind ) ;
extern Uint8 counter_get( Sint32 pl ) ;
extern Uint8 opp_busy_ck( Sint32 pl ) ;
extern void tag_room_set( Sint32 pl ) ;
extern Uint8 tag_out_ck( Sint32 pl ) ;
extern void ko_wait_set( void ) ;
extern Uint8 ko_wait_ck( void ) ;
extern Uint8 tag_next_ck( void ) ;
extern void tag_out_set( Sint32 pl ) ;
/* tag_in_set: where the partner comes in from */
#define TAG_IN_BEHIND	0		/* behind the player */
#define TAG_IN_WAIT		1		/* where it waits */
extern void tag_in_set( Sint32 pl, Sint32 kind ) ;
extern Uint8 bone_front_ck( Sint32 pl, Sint32 no ) ;
extern Uint8 bone_ground_ck( Sint32 pl, Sint32 no ) ;
extern Uint8 move_pose_get( Sint32 pl ) ;
extern MOVE_ACT *move_act_data( Uint8 slot, Uint16 move ) ;
extern MOVE_ACT *slot_act_get( Sint32 pl, Sint32 from, Uint16 move ) ;
extern Uint16 tag_throw_get( Sint32 pl, Sint32 kind ) ;
extern Uint8 throw_room_get( VECTOR *pos, Sint32 pl, Sint32 no ) ;
extern void wall_push( VECTOR *pos ) ;
extern void tag_throw_set( Sint32 pl, Sint32 kind ) ;
extern void tag_throw_main( Sint32 pl ) ;
extern void att_row_set( Sint32 pl ) ;
extern Uint16 react_ko_get( Uint16 move ) ;
extern Uint8 turn_motion_ck( Uint16 motion ) ;
extern Uint8 hit_turn_set( Sint32 pl ) ;
extern void pose_swap( Sint32 pl, Uint8 *pose ) ;
extern Uint8 down_motion_ck( Uint16 motion ) ;
extern Uint8 opp_stand_ck( Sint32 pl ) ;
extern Uint8 att_second_get( Sint32 pl ) ;
extern Sint16 att_react_get( Sint32 pl ) ;
extern Uint8 turn_move_ck( Sint32 pl ) ;
extern Uint8 pass_ck( Sint32 pl ) ;
extern WALL_MOVE *wall_move_get( Sint32 pl ) ;
extern Sint8 edge_move_get( Sint32 pl, Uint16 move ) ;
extern Uint8 edge_move_ck( Sint32 pl, PL_INFO *p, Sint32 *ang ) ;
extern Uint16 act_motion_get( Sint32 pl, Sint32 move ) ;
extern Uint16 move_motion_get( Sint32 pl, Uint16 move, Uint8 other ) ;
extern Uint16 leave_motion_get( Sint32 pl, VECTOR *pos, Sint32 dir ) ;
extern void tag_change_set( Sint32 pl ) ;
extern void tag_far_set( Sint32 pl ) ;
extern void lose_ck( void ) ;
extern void tag_change_main( void ) ;
extern Uint8 throw_loose_ck( Sint32 pl, Uint16 move ) ;
extern void motion_swap( Sint32 pl ) ;
extern void body_pos_set( void ) ;
extern Uint8 partner_leave_ck( void ) ;
extern Uint8 throw_catch_ck( Sint32 pl ) ;
extern void throw_ok_set( Sint32 pl ) ;

/* plmain.c and ground.c, whose own results are Uint16 */
extern Uint16 react_side_get( Uint16 move, Sint32 pl ) ;
extern Sint32 stun_start_get( Sint32 pl, PL_INFO *p ) ;
extern Sint32 edge_react_get( PL_INFO *p, Sint32 kind ) ;

#endif
