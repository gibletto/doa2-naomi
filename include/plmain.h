/* The players' moves (plmain.c): the task that runs both players each frame, what each does by
   its act, and the players' work the move engine's modules share. */
#ifndef PLMAIN_H
#define PLMAIN_H

#include "types.h"
#include "matrix.h"
#include "player.h"
#include "movetbl.h"

/* what a hit, a throw or a hold was to the one it takes: counter, grab_counter */
#define COUNTER_NONE	0
#define COUNTER_HIGH	1
#define COUNTER_PLAIN	2
#define COUNTER_STUN	3		/* in a stun */
#define COUNTER_SIDE	4		/* from the side or behind */

/* damage_kind: what does the damage besides the other player's move */
#define DK_NONE			0
#define DK_WALL			1		/* it has hit a wall */
#define DK_TO_WALL		2		/* a hit sends it at a wall */
#define DK_EDGE			3		/* it falls over an edge */
#define DK_THROWN		4		/* a throw sends it at a wall */
#define DK_HANG			5		/* it hangs over an edge */

/* stun_end_get: what the stun ends in */
#define STUN_END_FALL	0
#define STUN_END_REACT	1
#define STUN_END_EDGE	4		/* a fall over an edge */

/* last_hit_kind: what did the last damage; nothing reads it */
#define LAST_HIT_ATT	0
#define LAST_HIT_THROW	1
#define LAST_HIT_HOLD	2
#define LAST_HIT_OTHER	3		/* a wall or a fall */

/* of the shared work (work.c) */
extern Uint16 time_start;		/* frames of the move given last to hold_time_get */
extern Uint16 time_active;		/* or move_time_get: until it hits, while it does, */
extern Uint16 time_recover;		/* after that, */
extern Uint16 time_mix;			/* the frame an attack out of the stand is mixed in at, */
extern Uint16 time_wall;		/* the frame a thrown one is at the wall by, */
extern Uint16 time_turn_end;		/* and until it stops turning */
extern Uint8 last_hit_kind;		/* LAST_HIT_ */
extern Uint16 last_hit_move;

/* throw_kind, a throw by how it finds the other, and the first of the words of a move's throw
   record (section 32), where its move for each is */
#define THROW_FRONT		0
#define THROW_COUNTER	1		/* added: out of an attack or a hold */
#define THROW_BACK		2		/* added: from behind */
#define THROW_LOW		4		/* added: in a crouch */
#define THROW_DOWN		8		/* from here on, one who lies: on its back, by where its thrower is, */
#define THROW_LIE_HEAD	8
#define THROW_LIE_SIDE	9
#define THROW_LIE_FEET	10
#define THROW_FACE_HEAD	11		/* and on its face */
#define THROW_FACE_SIDE	12
#define THROW_FACE_FEET	13
#define THROW_POWER		14		/* not a move: which of two throws at once wins */
#define THROW_HEIGHT	15		/* its attack height */
#define THROW_REACH		16		/* how far it reaches, in hundredths */

/* hold_hit_set: added to a move the holder makes alone, with nothing for the other to do */
#define HOLD_ALONE		0x8000

/* hit from behind */
#define BACK_CK( k )	( ( k ) == HIT_BACK || ( k ) == HIT_COUNTER_BACK || ( k ) == HIT_LOW_BACK || ( k ) == HIT_LOW_COUNTER_BACK || ( k ) == HIT_AIR_BACK )

/* the players' work */
extern Sint32 att_string[PL_MAX];		/* its attack came straight out of another */
extern Uint16 move_save[PL_MAX];		/* pl_info's move and move_new, kept each frame */
extern Uint16 move_new_save[PL_MAX];
extern PL_INFO pl_old[PL_MAX];			/* pl_info last frame */
extern PL_INFO pl_old2[PL_MAX];
extern Sint16 att_move[PL_MAX];		/* the move of its last attack */
extern Uint8 att_foot[PL_MAX];		/* move_foot then */
extern Uint16 att_ang[PL_MAX];		/* and its move_ang */
extern Uint16 move_frame[PL_MAX];		/* frames into the move */
extern Uint8 damage_no[PL_MAX];		/* which hit of a throw did the damage */
extern Uint8 att_no[PL_MAX];		/* the attack record of its last attack */
extern Uint8 att_landed[PL_MAX];		/* its attack has hit */
extern Uint8 air_rate_on[PL_MAX];		/* air_rate holds until it is down */
extern Float air_rate[PL_MAX];		/* what further hits in the air are multiplied by */
extern Uint8 tag_air_no[PL_MAX];		/* the hit in the air in a tag battle, from 1 */
extern Uint8 att_near[PL_MAX];		/* it attacked from close by (move_dist_ck) */
extern PL_INFO pl_old3[PL_MAX];
extern Uint8 stun_att[PL_MAX];		/* the attack record that hit it last; the same again ends it */
extern Uint8 stun_hold[PL_MAX];		/* its hold came out of a stun */
extern Uint8 ground_hit[PL_MAX][2];		/* in moves 0x1BB to 0x1D2 last frame, and this: taken as lying */
extern Uint8 att_row[PL_MAX];		/* 0 free, 1 in the first of a string of attacks, 2 in those after it; 3 set by hand: move_set leaves ang as it is */
extern Uint8 ang_by_move[PL_MAX];		/* its front is where the move goes, not where it faces */
extern Uint8 getup_move[PL_MAX];		/* the move it plays came as it lay */
extern Uint8 edge_free[PL_MAX];
extern Uint8 edge_stay[PL_MAX];
extern Uint8 wall_hit[2];
extern Uint8 damage_kind[PL_MAX];		/* DK_: DK_NONE and DK_TO_WALL are multiplied by damage_rate_get */
extern Uint8 damage_kind_next[PL_MAX];	/* what damage_kind is as the move begins, 0 to leave it */
#define EO_NONE		0		/* edge_over: at no edge, */
#define EO_GOING	1		/* going over one, */
#define EO_DOWN		2		/* down from it, or left up there */
extern Uint8 edge_over[PL_MAX];
#define FB_NONE		0		/* floor_break, STG_WHITE_STORM's floor: whole, */
#define FB_BREAK	1		/* giving way, */
#define FB_GONE		2
extern Uint8 floor_break;
extern Sint32 floor_break_time;
extern Float edge_land_y;		/* how far the ground has moved with the change of part */
extern Uint8 edge_touch[PL_MAX];
#define OVER_NONE	( -1 )	/* over_pl: no one goes over the edge, */
#define OVER_CHANGE	2		/* the stage has just changed part, */
#define OVER_CHANGED	3	/* and from the next frame on */
extern Sint8 over_pl;		/* or who does */
extern Uint16 wall_damage[PL_MAX];		/* what the wall adds */
extern Uint8 edge_gone[PL_MAX];
extern Uint8 throw_over[PL_MAX];		/* thrown over what stands at the edge (throw_over_ck) */
extern Uint8 throw_wall_on[PL_MAX];
extern VECTOR edge_pos;		/* where one went over */
extern Sint8 edge_pos_pl;		/* and which one, -1 for none */
extern Uint8 move_over[PL_MAX];		/* pl_move_next has been called this frame */
extern Uint8 opp_slot[2];
extern Uint8 tag_throw_on[PL_MAX];
extern Uint8 act_soon[PL_MAX];		/* it is about to act */
extern Uint8 wall_on[PL_MAX];		/* the hit sends it at a wall */
extern VECTOR wall_pos[PL_MAX];		/* where that is */
extern Sint32 wall_ang[PL_MAX];
extern Float wall_dist[PL_MAX];
extern Uint8 wall_kind[PL_MAX];		/* what is there */
extern Sint32 throw_wall_ang[PL_MAX];	/* the way of the wall from its thrower */
extern Sint32 wall_no[PL_MAX];
extern Uint8 wall_side[PL_MAX];		/* 0 it goes straight at the wall; 1 or 2 slantwise, by which side meets it (PL_INFO.foot 0 or 1) */
extern THROW_WALL *throw_wall[PL_MAX];	/* the move its thrower put it at a wall with */
extern Uint8 att_no2[PL_MAX];		/* the second attack record of its attack */
extern Uint8 guard_alt[PL_MAX];		/* the second of two guards that take turns under a string of attacks */
extern Uint8 pl_air[PL_MAX];			/* in the air (pl_air_ck) */
extern Uint16 air_frame[PL_MAX];		/* frames in the air of its own */
extern Uint8 slam_floor[PL_MAX];		/* its throw has slammed it on the floor */
extern VECTOR throw_start[PL_MAX];		/* where it was when it reached for a throw */
extern Uint8 throw_rim[PL_MAX];
extern Sint32 ko_wait;				/* frames the next of a beaten pair still waits (ko_wait_ck) */
extern Sint32 tag_next_on;			/* and it is on its way in (tag_change_main) */
extern Sint32 touch_wall_no[PL_MAX];
extern Uint8 down_att_hit[PL_MAX];		/* next_hit was the move that followed */
extern Uint8 fall_high[PL_MAX];		/* it has not come near the ground yet */
extern Uint8 hit_turned[PL_MAX];
extern Uint8 edge_on[PL_MAX];		/* the reaction is one over an edge */
extern Uint8 wall_pushed[PL_MAX];
extern Uint8 tag_room[PL_MAX];		/* room behind it for its partner (tag_room_set) */
extern Uint8 win_special[PL_MAX];
extern Uint8 win_posed[PL_MAX];		/* it has been put in its pose (win_main) */
extern Uint8 win_pose_old[PL_MAX];		/* the last pose it won with */
extern Uint16 win_move[PL_MAX];		/* the pose it wins with */
#define PLAY_STAT_NONE	0xFF	/* play_stat_win, until the winner is looked at */
extern Uint8 play_stat_win;
extern Uint8 play_stat_pl;
extern Uint8 win_by_key;			/* the winner held a button to pick it */
extern Uint8 hit_move[PL_MAX];
extern Uint8 back_now[PL_MAX];			/* what side_ck found last: its back is to the other */
extern Uint8 side_now[PL_MAX];			/* and the other is across the foot in front */
extern Uint8 pl_back[PL_MAX];			/* the same, of this frame (pl_back_ck) */
extern Uint8 pl_side_on[PL_MAX];
extern Uint8 pl_back_old[PL_MAX];		/* and as the move began (side_old_save) */
extern Uint8 pl_side_old[PL_MAX];
extern Uint8 dir_keep[PL_MAX];			/* a move of ACT_OTHER in which it keeps its way */
extern VECTOR tag_out_pos[PL_MAX];

extern void pl_task( void ) ;
extern void pl_work_init( void ) ;
extern void pl_end_ck( void ) ;
extern void pl_start_main( void ) ;
extern void pl_frame_init( void ) ;
extern void pl_act_main( void ) ;
extern void act_stand( Sint32 pl ) ;
extern void act_jump( Sint32 pl ) ;
extern void act_attack( Sint32 pl ) ;
extern void act_throw( Sint32 pl ) ;
extern void act_guard( Sint32 pl ) ;
extern void act_hit( Sint32 pl ) ;
extern void act_down_att( Sint32 pl ) ;
extern void act_down( Sint32 pl ) ;
extern void act_other( Sint32 pl ) ;
extern void hit_main( void ) ;
extern void damage_set( Sint32 pl ) ;
extern Float damage_rate_get( Sint32 pl, PL_INFO *p ) ;
extern Sint32 first_damage_get( Sint32 pl ) ;
extern Sint32 next_damage_get( Sint32 pl ) ;
extern Sint32 react_ang_get( Sint32 pl, Sint32 back ) ;
extern void react_set( Uint16 move, Sint32 pl ) ;
extern Uint8 hit_ok_ck( Sint32 pl ) ;
extern Uint8 hit_ck( Sint32 pl ) ;
extern void hit_set( Sint32 pl ) ;
extern void hit_put( Sint32 pl ) ;
extern void down_hit_set( Sint32 pl ) ;
extern void damage_main( void ) ;
extern void move_start_ck( void ) ;
extern void pl_move_next( Sint32 pl ) ;
extern void throw_stand_set( Uint16 move, Sint32 pl ) ;
extern void throw_down_set( Uint16 move, Sint32 pl ) ;
extern void throw_set( Sint32 pl ) ;
extern Sint32 stun_damage_get( Sint32 pl ) ;		/* the damage taken in the stun it is in */
extern Sint32 stun_limit_get( void ) ;				/* STUN_LIMIT */
extern Sint32 stun_max_get( Sint32 pl ) ;		/* how much ends it */
extern Sint32 stun_life_get( Sint32 pl ) ;
extern Uint8 move_hit_ck( Uint16 move ) ;
extern Uint8 move_stun_ck( Uint16 move ) ;
extern void combo_ck( Sint32 pl ) ;
extern Uint8 throw_free_ck( Sint32 pl ) ;
extern Sint32 throw_kind_get( Sint32 pl ) ;
extern void throw_try( Sint32 pl ) ;
extern Uint8 throw_both_ck( void ) ;
extern void throw_catch( Sint32 pl ) ;
extern void throw_end( void ) ;

/* player pl becomes its partner */
#define TAG_CHANGE( pl, opl )	{ \
	tag_change( pl ) ; \
	pl_new += pl + 1 ; \
	pl_new_cmd = pl_new ; \
	stun_att[opl] = ATTACK_NONE ; \
	if( fight_stat == FS_RESULT ) win_pose_get() ; \
}

/* tag_throw_on: the partner is on its way in for a throw */
#define TAG_THROW_WITH	1
#define TAG_THROW_TAKE	2

#endif
