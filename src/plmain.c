/* The players' task: each frame it sets a round's start, clears what lasts one frame, and moves both
   players by what each is doing; here the acts of standing, jumping, attacking and throwing. */

#include "types.h"
#include "matrix.h"
#include "sega.h"
#include "chr_id.h"
#include "task.h"
#include "gamenow.h"
#include "stg_id.h"
#include "game.h"
#include "dbgdisp.h"
#include "player.h"
#include "movedata.h"
#include "posemove.h"
#include "hitmap.h"
#include "model.h"
#include "ground.h"
#include "hud.h"
#include "movetbl.h"
#include "partner.h"
#include "plfly.h"
#include "plpos.h"
#include "reacttbl.h"
#include "plmove.h"
#include "camera.h"
#include "judge.h"
#include "motion.h"
#include "plbody.h"
#include "plcall.h"
#include "plhit.h"
#include "plwork.h"
#include "stgnow.h"
#include "winpose.h"
#include "angle.h"

/* air_kind: how it was in the air as it was hit */
#define AK_NONE			0
#define AK_COUNTER		1		/* hit out of a move of its own */
#define AK_RATE			2		/* its damage goes by air_rate */
#define AK_JUMP			3

/* pl_start_step: where a round's start is */
#define PL_START_SET	0		/* the players are put in their first moves */
#define PL_START_WAIT	1		/* until both stand */
#define PL_START_FIGHT	2
#define PL_START_FIRST	3		/* the task has just begun */

/* throw_move: one of the moves with the partner, by kind of tag throw */
#define MOVE_TAG_THROW	0xFFFE
#define MOVE_TAG_THROW2	0xFFFD
#define MOVE_TAG_THROW3	0xFFFC

#define SO_NONE		0		/* stun_on: in no stun, */
#define SO_STUN		1		/* in one, */
#define SO_FALL		2		/* or in the fall that ends one */

#define COMBO_MAX	30		/* hits a combo can have */

/* the players' work. plmain.h comes after it: the variables are laid out in the order the compiler first sees them */
Sint32 att_string[PL_MAX] ;
Uint16 move_save[PL_MAX] ;
Uint16 move_new_save[PL_MAX] ;
PL_INFO pl_old[PL_MAX] ;
PL_INFO pl_old2[PL_MAX] ;
Sint16 att_move[PL_MAX] ;
Uint8 att_foot[PL_MAX] ;
Uint16 att_ang[PL_MAX] ;
Uint16 move_frame[PL_MAX] ;
Uint8 damage_no[PL_MAX] ;
Uint8 hit_no_old[PL_MAX] ;		/* PL_INFO.hit_no as it was used; nothing reads it */
Uint8 att_no[PL_MAX] ;
Uint8 att_landed[PL_MAX] ;
Uint8 air_rate_on[PL_MAX] ;
Float air_rate[PL_MAX] ;
Uint8 tag_air_no[PL_MAX] ;
Uint8 att_near[PL_MAX] ;
PL_INFO pl_old3[PL_MAX] ;
Uint8 grab_counter[PL_MAX] ;		/* the throw or hold that has it was a counter (COUNTER_) */
Uint8 counter[PL_MAX] ;		/* the last hit was a counter (COUNTER_) */
Uint8 counter_first[PL_MAX] ;		/* the one the string of hits began with */
Sint8 stun_on[PL_MAX] ;
Uint16 stun_damage[PL_MAX] ;		/* taken in it */
Uint16 stun_life[PL_MAX] ;		/* the life it began with */
Uint16 stun_max[PL_MAX] ;		/* stun_damage past this ends it */
Uint8 stun_att[PL_MAX] ;
Sint32 stun_falls[PL_MAX] ;		/* react_fall_ck of the stun it is in */
Uint8 stun_hold[PL_MAX] ;
Uint8 ground_hit[PL_MAX][2] ;
Uint8 att_row[PL_MAX] ;
Uint8 ang_by_move[PL_MAX] ;
Uint8 getup_move[PL_MAX] ;
Uint8 edge_free[PL_MAX] ;
Uint8 edge_stay[PL_MAX] ;
Uint8 wall_hit[2] ;
Uint8 damage_kind[PL_MAX] ;
Uint8 damage_kind_next[PL_MAX] ;
Uint8 edge_over[PL_MAX] ;
Uint8 wall_struck[PL_MAX] ;
Uint8 floor_break ;
Sint32 floor_break_time ;
Float edge_land_y ;
Uint8 edge_touch[PL_MAX] ;
Sint8 over_pl ;
Uint16 wall_damage[PL_MAX] ;
Uint8 edge_gone[PL_MAX] ;
Uint8 throw_over[PL_MAX] ;
Uint8 throw_wall_on[PL_MAX] ;
VECTOR edge_pos ;
Sint8 edge_pos_pl ;
Uint8 move_over[PL_MAX] ;
Uint8 opp_slot[PL_MAX] ;
Uint8 tag_throw_on[PL_MAX] ;
Uint8 act_soon[PL_MAX] ;
Uint8 wall_on[PL_MAX] ;
VECTOR wall_pos[PL_MAX] ;
Sint32 wall_ang[PL_MAX] ;
Float wall_dist[PL_MAX] ;
Uint8 wall_kind[PL_MAX] ;
Sint32 throw_wall_ang[PL_MAX] ;
Sint32 wall_no[PL_MAX] ;
Uint8 wall_side[PL_MAX] ;
THROW_WALL *throw_wall[PL_MAX] ;
Uint8 att_no2[PL_MAX] ;
Uint8 guard_alt[PL_MAX] ;
Uint8 pl_air[PL_MAX] ;
Uint16 air_frame[PL_MAX] ;
Uint8 slam_floor[PL_MAX] ;
VECTOR throw_start[PL_MAX] ;
Uint8 throw_rim[PL_MAX] ;
Sint32 ko_wait ;
Sint32 tag_next_on ;
Sint32 touch_wall_no[PL_MAX] ;
Uint8 down_att_hit[PL_MAX] ;
Uint8 fall_high[PL_MAX] ;
Uint8 hit_turned[PL_MAX] ;
Uint8 att_both ;		/* the two attacks hit each other */
Uint8 edge_on[PL_MAX] ;
Uint8 wall_pushed[PL_MAX] ;
Uint8 tag_room[PL_MAX] ;
Uint8 near_disp[PL_MAX] ;		/* near_hit is to be shown */
Uint8 win_special[PL_MAX] ;
Uint8 win_posed[PL_MAX] ;
Uint8 win_pose_old[PL_MAX] ;
Uint16 win_move[PL_MAX] ;
Uint8 play_stat_win ;
Uint8 play_stat_pl ;
Uint8 win_by_key ;
Uint8 near_hit[PL_MAX] ;		/* the hit came from close by: half as much again */
Uint8 air_kind[PL_MAX] ;		/* how it was in the air as it was hit (AK_) */
Uint8 both_set ;		/* a throw or hold has set both players' moves this frame */
Uint8 pl_start_step ;		/* where a round's start is (PL_START_) */
Uint8 down_att_land[PL_MAX] ;		/* next_hit came as it landed */
Uint8 hit_move[PL_MAX] ;
Uint8 throw_back[PL_MAX] ;		/* it is thrown from behind */
Uint8 throw_side[PL_MAX] ;		/* pl_side as it is thrown */
Uint16 throw_kind[PL_MAX] ;		/* THROW_, MOVE_NONE for none */
Uint16 throw_move[PL_MAX] ;		/* and its move */
Uint8 back_now[PL_MAX] ;
Uint8 side_now[PL_MAX] ;
Uint8 pl_back[PL_MAX] ;
Uint8 pl_side_on[PL_MAX] ;
Uint8 pl_back_old[PL_MAX] ;
Uint8 pl_side_old[PL_MAX] ;
Uint8 dir_keep[PL_MAX] ;
VECTOR tag_out_pos[PL_MAX] ;
Uint8 unk_0C257FA8[16] ;		/* never used */

#include "plmain.h"

extern Sint32 move_getup_ck( Sint32 move ) ;	/* command.c, which takes a Uint16 and gives a Uint8 */

#pragma inline( pl_end_ck, hit_put, throw_both_ck, move_hit_ck, move_stun_ck )

/* a crouch is played twice as fast while the other player is in a high attack, or in one without a height */
#pragma inline( crouch_fast_ck )
static void crouch_fast_ck( PL_INFO *p, PL_INFO *opp )
{
	if( opp->act == ACT_ATT || opp->act == ACT_AIR_ATT ) {
		if( opp->att_height == 0 || opp->att_height == ATT_HIGH ) p->speed = 2.0F ;
	}
}

/* the moves of a crouch */
#define MOVE_CROUCH_CK( m )	( ( ( ( m ) >= MOVE_CROUCH_IN && ( m ) <= MOVE_CROUCH_DASH_FRONT ) || ( m ) == MOVE_GUARD_LOW || ( m ) == MOVE_BACK_GUARD_LOW ) ? 1 : 0 )

/* the moves of a row of MD_DOWN_REACT: one lying on the back, the first for the face, and one in the
   air; 1 and 2 more for lying on a side */
#define DOWN_BACK		0
#define DOWN_FACE		3
#define DOWN_AIR		6
#define DOWN_AIR_BACK	7

/* moves of one character */
#define BANKOTSUBOU_DOWN_ATT_UP	0x118	/* his own for MOVE_DOWN_ATT; over at a wall, or once it has gone past */
#define GENFU_SIDE_THROW	0x10D	/* reaches to the side of the foot in front, and up */
#define HELENA_STEP			0xE6	/* HELENA_STANCE_END, HELENA_STANCE_TURNED and HELENA_EVADE_IN cannot follow these two */
#define HELENA_STEP2		0xE8
#define JANNLEE_HIT_NEXT	0xDF	/* follows an attack that hit */

/* the players' task */
void pl_task( void )
{
	PL_INFO *p ;
	Sint32 i ;

	pl_start_step = PL_START_FIRST ;
	pl_start_main() ;
	move_start_ck() ;
	pl_start_step = PL_START_SET ;
	while( 1 ) {
		task_sleep( 1 ) ;
		switch( fight_stat ) {
		case FS_START:
			pl_start_main() ;
			move_start_ck() ;
			pl_info[0].let_go = 0 ;
			pl_info[1].let_go = 0 ;
			play_stat_win = PLAY_STAT_NONE ;
			break ;
		case FS_END:
			if( win_pl != WIN_DRAW ) {
				pose_next_set( win_pl ^ 1 ) ;
				lane_stop( win_pl ^ 1 ) ;
			} else {
				pose_next_set( 0 ) ;
				pose_next_set( 1 ) ;
				lane_stop( 0 ) ;
				lane_stop( 1 ) ;
			}
			if( mode_sel == MODE_TAG || mode_sel == MODE_SURVIVAL ) lose_ck() ;
		case FS_PLAY:
			pos_save() ;
			pl_frame_init() ;
			pl_old_save() ;
			if( mode_sel == MODE_TAG || mode_sel == MODE_SURVIVAL ) tag_change_main() ;
			if( game_hold != 1 && floor_break < FB_GONE ) hit_main() ;
			push_main() ;
			ground_main() ;
			pl_act_main() ;
			move_start_ck() ;
			if( back_area_disp == 1 ) pl_way_disp() ;
			pl_start_step = PL_START_SET ;
			win_posed[0] = 0 ;
			win_posed[1] = 0 ;
			play_stat_pl = play_stat ;
			break ;
		case FS_REPLAY:
			pl_info[0].move_next = MOVE_NONE ;
			pl_info[1].move_next = MOVE_NONE ;
			play_stat_pl = play_stat ;
			break ;
		case FS_RESULT:
			pl_info[0].move_next = MOVE_NONE ;
			pl_info[1].move_next = MOVE_NONE ;
			pos_save() ;
			pl_frame_init() ;
			pl_old_save() ;
			hit_main() ;
			win_main() ;
			push_main() ;
			ground_main() ;
			pl_act_main() ;
			move_start_ck() ;
			play_stat_pl = play_stat ;
			break ;
		case FS_LOAD:
			break ;
		}
		for( i = 0 ; i < PL_MAX ; i ++ ) {
			p = &pl_info[i] ;
			p->hit_move = hit_move[i] ;
			p->att_landed = att_landed[i] ;
			p->damage_kind = damage_kind[i] ;
			move_save[i] = p->move ;
			move_new_save[i] = p->move_new ;
		}
	}
}

/* the players' work at the start of a round */
void pl_work_init( void )
{
	Sint32 i ;

	for( i = 0 ; i < PL_MAX ; i ++ ) {
		move_save[i] = 0 ;
		move_new_save[i] = 0 ;
		fall_high[i] = 1 ;
		air_rate_on[i] = 0 ;
		air_rate[i] = 0.0F ;
		tag_air_no[i] = 0 ;
		att_near[i] = 0 ;
		near_hit[i] = 0 ;
		stun_on[i] = SO_NONE ;
		stun_damage[i] = 0 ;
		stun_life[i] = 0 ;
		stun_max[i] = 0 ;
		stun_att[i] = ATTACK_NONE ;
		stun_falls[i] = 0 ;
		stun_hold[i] = 0 ;
		grab_counter[i] = COUNTER_NONE ;
		counter[i] = COUNTER_NONE ;
		counter_first[i] = 0 ;
		slam_floor[i] = 0 ;
		ground_hit[i][0] = 0 ;
		ground_hit[i][1] = 0 ;
		move_frame[i] = 0 ;
		att_row[i] = 0 ;
		ang_by_move[i] = 0 ;
		getup_move[i] = 0 ;
		att_string[i] = 0 ;
		damage_no[i] = 1 ;
		att_no[i] = 0 ;
		att_landed[i] = 0 ;
		hit_move[i] = 0 ;
		air_kind[i] = AK_NONE ;
		att_move[i] = 0 ;
		down_att_land[i] = 0 ;
		att_foot[i] = 0 ;
		att_ang[i] = 0 ;
		throw_back[i] = 0 ;
		throw_side[i] = 0 ;
		throw_kind[i] = 0 ;
		throw_move[i] = 0 ;
		pl_info[i].hit_move = 0 ;
		pl_info[i].att_landed = 0 ;
		edge_free[i] = 0 ;
		edge_stay[i] = 0 ;
		wall_hit[i] = 0 ;
		damage_kind[i] = DK_NONE ;
		pl_info[i].damage_kind = damage_kind[i] ;
		damage_kind_next[i] = DK_NONE ;
		edge_over[i] = EO_NONE ;
		wall_struck[i] = 0 ;
		edge_touch[i] = 0 ;
		wall_damage[i] = 0 ;
		edge_gone[i] = 0 ;
		throw_over[i] = 0 ;
		throw_wall_on[i] = 0 ;
		touch_wall_no[i] = -1 ;
		move_over[i] = 0 ;
		opp_slot[i] = pl_info[i ^ 1].slot ;
		tag_throw_on[i] = 0 ;
		act_soon[i] = 0 ;
		wall_on[i] = 0 ;
		wall_pos[i].x = 0.0F ;
		wall_pos[i].y = 0.0F ;
		wall_pos[i].z = 0.0F ;
		wall_ang[i] = 0 ;
		wall_dist[i] = 0.0F ;
		wall_kind[i] = 0 ;
		throw_wall_ang[i] = 0 ;
		throw_wall[i] = NULL ;
		wall_no[i] = -1 ;
		wall_side[i] = 0 ;
		att_no2[i] = ATTACK_NONE ;
		guard_alt[i] = 0 ;
		pl_air[i] = 0 ;
		air_frame[i] = 0 ;
		throw_rim[i] = 0 ;
		down_att_hit[i] = 0 ;
		hit_turned[i] = 0 ;
		edge_on[i] = 0 ;
		wall_pushed[i] = 0 ;
		tag_room[i] = 0 ;
		near_disp[i] = 0 ;
		win_special[i] = 0 ;
		pl_old3[i] = pl_info[i] ;
		pl_old[i] = pl_info[i] ;
		pl_old2[i] = pl_info[i] ;
	}
	both_set = 0 ;
	time_start = 0 ;
	time_active = 0 ;
	time_recover = 0 ;
	time_mix = 0 ;
	time_wall = 0 ;
	time_turn_end = 0 ;
	last_hit_kind = LAST_HIT_ATT ;
	last_hit_move = 0 ;
	edge_drop_on = 0 ;
	floor_break = FB_NONE ;
	floor_break_time = 0 ;
	edge_land_y = 0.0F ;
	over_pl = OVER_NONE ;
	edge_pos.x = 0.0F ;
	edge_pos.y = 0.0F ;
	edge_pos.z = 0.0F ;
	edge_pos_pl = -1 ;
	att_both = 0 ;
	ko_wait = 0 ;
	tag_next_on = 0 ;
	pl_work2_init() ;
	win_init() ;
}

/* a player whose move is over goes on to the next */
void pl_end_ck( void )
{
	Sint32 i ;

	for( i = 0 ; i < PL_MAX ; i ++ ) {
		if( pl_info[i].move_stat == MV_END ) pl_move_next( i ) ;
	}
}

/* a round's start: the first moves, one player's entrance, and the wait until both stand */
void pl_start_main( void )
{
	Sint32 i ;

	if( pl_start_step == PL_START_FIRST ) {
		pl_start_step = PL_START_SET ;
		move_set( MOVE_STAND, 0, MV_PLAY ) ;
		move_set( MOVE_STAND, 1, MV_PLAY ) ;
		pl_work_init() ;
		stg_part = 0 ;
		stg_part_now = 0 ;
	} else if( pl_start_step == PL_START_SET ) {
		pl_start_step = PL_START_WAIT ;
		for( i = 0 ; i < PL_MAX ; i ++ ) {
			if( conte_on == 1 ) move_set( MOVE_STAND, i, MV_PLAY ) ;
			else if( scene_first ) move_set( MOVE_STAND, i, MV_PLAY ) ;
			else if( intro_pl ) move_set( MOVE_STAND, i, MV_PLAY ) ;
			else if( play_stat == PLAY_DEMO ) move_set( MOVE_STAND, i, MV_PLAY ) ;
			else if( match_ready == 1 ) move_set( MOVE_APPEAR, i, MV_PLAY ) ;
			else move_set( MOVE_STAND, i, MV_PLAY ) ;
		}
		pl_work_init() ;
		stg_start_set() ;
	}
	if( intro_pl ) {
		pl_end_ck() ;
		if( join_cnt == 0 ) {
			if( game_mode == MODE_TAG ) {
				if( intro_pl == 1 ) {
					if( pl_info[0].act == ACT_STAND ) tag_appear_set( 0 ) ;
				} else if( intro_pl == 2 ) {
					if( pl_info[1].act == ACT_STAND ) tag_appear_set( 1 ) ;
				}
			} else {
				if( intro_pl == 1 ) {
					if( pl_info[0].act == ACT_STAND ) appear_set( 0 ) ;
				} else if( intro_pl == 2 ) {
					if( pl_info[1].act == ACT_STAND ) appear_set( 1 ) ;
				}
			}
		}
		pl_info[0].move_next = MOVE_NONE ;
		pl_info[1].move_next = MOVE_NONE ;
	} else if( pl_start_step != PL_START_FIGHT ) {
		pl_end_ck() ;
		if( game_mode == MODE_TAG ) {
			tag_work.state = 0 ;
			tag_work.on = 0 ;
		}
		if( pl_info[0].act == ACT_STAND && pl_info[0].move == MOVE_STAND && pl_info[1].act == ACT_STAND && pl_info[1].move == MOVE_STAND ) pl_start_step = PL_START_FIGHT ;
		pl_info[0].move_next = MOVE_NONE ;
		pl_info[1].move_next = MOVE_NONE ;
	} else {
		pos_save() ;
		pl_frame_init() ;
		pl_old_save() ;
		push_main() ;
		ground_main() ;
		pl_act_main() ;
	}
}

/* what lasts only a frame, or only while a player does one thing */
void pl_frame_init( void )
{
	PL_INFO *p ;
	Sint32 i ;

	pl_dir_main() ;
	damage_main() ;
	for( i = 0 ; i < PL_MAX ; i ++ ) {
		p = &pl_info[i] ;
		p->let_go = 0 ;
		p->hit = 0 ;
		p->combo_new = 0 ;
		p->free_used = 0 ;
		near_hit[i] = 0 ;
		wall_pushed[i] = 0 ;
		if( p->act != ACT_AIR_ATT && p->act != ACT_ATT && p->act != ACT_DOWN_ATT ) att_near[i] = 0 ;
		if( ( p->act != ACT_HIT || ground_hit[i][0] == 1 ) && p->act != ACT_STUN && stun_hold[i] == 0 && p->act != ACT_THROWN && p->act != ACT_HELD ) pl_info[i ^ 1].combo_on = 0 ;
		if( wall_hit[i] == 1 && edge_over[i] == EO_NONE && pl_old2[i].damage_kind == DK_WALL ) pl_info[i ^ 1].combo_on = 0 ;
		if( p->act != ACT_HIT && p->act != ACT_DOWN_HIT && p->act != ACT_THROWN && p->act != ACT_HELD ) {
			p->ukemi = 0 ;
			fall_high[i] = 1 ;
			air_rate_on[i] = 0 ;
		}
		ground_hit[i][0] = ground_hit[i][1] ;
		/* the reactions taken as lying, from their second frame */
		if( p->act == ACT_HIT && p->move >= MOVE_LIE_HIT && p->move <= MOVE_LIE_HIT_END ) {
			ground_hit[i][1] = 1 ;
		} else {
			ground_hit[i][1] = 0 ;
			ground_hit[i][0] = 0 ;
		}
		if( p->act == ACT_HIT || p->act == ACT_STUN ) {
			if( p->wall_touch == WT_HIT || p->wall_touch == WT_BREAK || p->wall_touch == WT_STOP ) wall_struck[i] = 1 ;
		} else wall_struck[i] = 0 ;
		if( p->act != ACT_THROWN && p->act != ACT_HELD ) throw_over[i] = 0 ;
	}
}

/* both players by what each is doing; a throw moves both at once */
void pl_act_main( void )
{
	Sint32 i ;

	both_set = 0 ;
	tag_throw_main( 0 ) ;
	tag_throw_main( 1 ) ;
	throw_pos_set( 0 ) ;
	throw_pos_set( 1 ) ;
	for( i = 0 ; i < PL_MAX ; i ++ ) {
		move_over[i] = 0 ;
		if( pl_info[i].move_next == MOVE_TAG_IN ) tag_out_set( i ) ;
		else if( edge_over[i] != EO_NONE ) clash_main( i ) ;
		else {
			switch( pl_info[i].act ) {
			case ACT_STAND:
				act_stand( i ) ;
				break ;
			case ACT_ATT:
				act_attack( i ) ;
				break ;
			case ACT_GUARD:
				act_guard( i ) ;
				break ;
			case ACT_STUN:
			case ACT_HIT:
				act_hit( i ) ;
				break ;
			case ACT_JUMP:
			case ACT_AIR_ATT:
				act_jump( i ) ;
				break ;
			case ACT_THROW:
			case ACT_HOLD_HIT:
			case ACT_THROWN:
			case ACT_HELD:
				act_throw( i ) ;
				break ;
			case ACT_DOWN_ATT:
				act_down_att( i ) ;
				break ;
			case ACT_DOWN:
				act_down( i ) ;
				break ;
			case ACT_HOLD:
			case ACT_OTHER:
			case ACT_DOWN_HIT:
			case ACT_THROW_TRY:
			default:
				act_other( i ) ;
				break ;
			}
			if( both_set == 1 ) break ;
		}
	}
	combo_ck( 0 ) ;
	combo_ck( 1 ) ;
	if( join_cnt ) {
		lane_stop( 0 ) ;
		lane_stop( 1 ) ;
	}
}

/* player pl faces along the view */
#define VIEW_FACE_SET( p, pl ) \
	if( pl == 0 ) ( p )->ang = view_ang & 0xFFFF ; \
	else ( p )->ang = ( view_ang + 0x8000 ) & 0xFFFF ;

/* an attack on one who lies does, if it is one that asks for it */
#define VIEW_ANG_SET( p, pl )	{ \
	MD_DOWN_ATT_REC *rec ; \
	down_att_land[pl] = 0 ; \
	rec = DOWN_ATT_TBL( pl ) ; \
	if( rec[move_attack( pl )].by_view == 1 ) { \
		VIEW_FACE_SET( p, pl ) \
	} \
}

/* standing: most moves can come at any time, but some must wait for the one before */
void act_stand( Sint32 pl )
{
	PL_INFO *p, *opp ;
	Sint32 act, opp_act ;
	Sint32 opl ;

	opl = pl ^ 1 ;
	p = &pl_info[pl] ;
	opp = &pl_info[opl] ;
	if( p->move_stat == MV_CANCEL ) {
		if( p->move_next != MOVE_NONE ) move_set( p->move_next, pl, MV_CUT ) ;
	} else if( p->move_next != MOVE_NONE ) {
		act = move_act( p->move_next, pl ) ;
		opp_act = move_act( opp->move_next, opl ) ;
		if( act == ACT_JUMP || act == ACT_AIR_ATT ) {
			p->jump_part = JP_START ;
			if( p->chr == BANKOTSUBOU ) p->jump_kind = JK_BANKOTSUBOU ;
			else p->jump_kind = JK_USUAL ;
			if( p->move_next == MOVE_JUMP || p->move_next == MOVE_JUMP_B2 || p->move_next == MOVE_JUMP_B3 ) p->jump_way = JW_UP ;
			else if( p->move_next == MOVE_JUMP_BACK || p->move_next == MOVE_JUMP_BACK_B2 || p->move_next == MOVE_JUMP_BACK_B3 ) p->jump_way = JW_BACK ;
			else if( p->move_next == MOVE_JUMP_FRONT || p->move_next == MOVE_JUMP_FRONT_B2 || p->move_next == MOVE_JUMP_FRONT_B3 ) p->jump_way = JW_FRONT ;
			else p->jump_way = JW_UP ;
		} else if( act == ACT_DOWN_ATT ) {
			p->jump_part = JP_START ;
			VIEW_ANG_SET( p, pl ) ;
		} else if( act == ACT_OTHER ) {
			if( p->chr == BASS && p->move_next == BASS_APPEAL && opp->chr == TINA ) p->move_next = BASS_APPEAL_TINA ;
		}
		if( act ) {
			if( !( p->chr == HELENA && ( p->move == HELENA_STEP || p->move == HELENA_STEP2 )
				&& ( p->move_next == HELENA_STANCE_END || p->move_next == HELENA_STANCE_TURNED || p->move_next == HELENA_EVADE_IN ) ) ) move_set( p->move_next, pl, MV_PLAY ) ;
		} else if( p->move == p->move_next && p->act == ACT_STAND && ( p->free == 0 || pl_cond_ck( pl, PC_DASH ) == 0 ) ) ;
		else if( turn_move_ck( pl ) == 1 && p->free == 0 && ( p->move_next == MOVE_DASH_BACK || p->move_next == MOVE_CROUCH_DASH_BACK ) ) ;
		else {
			if( p->act != ACT_STAND ) {
				if( p->crouch == 0 ) p->move = MOVE_STAND ;
				else p->move = MOVE_CROUCH ;
			}
			act = 1 ;
			switch( p->move ) {
			case MOVE_RUN:
				if( p->move_next == MOVE_FRONT || p->move_next == MOVE_TURNED_FRONT ) {
					if( ( p->touch == 1 && view_back_ck( pl ) == 0 ) || ( 5.0F <= pl_dist && view_back_ck( pl ) == 1 ) ) p->move_next = MOVE_RUN_END ;
					else act = 0 ;
				}
				break ;
			case MOVE_RUN_END:
				if( p->move_next == MOVE_FRONT || p->move_next == MOVE_TURNED_FRONT || p->move_next == MOVE_DASH_FRONT ) act = 0 ;
				break ;
			case MOVE_DASH_FRONT:
				if( p->move_next == MOVE_FRONT || p->move_next == MOVE_TURNED_FRONT ) act = 0 ;
				break ;
			case MOVE_DASH_BACK:
				if( p->move_next == MOVE_BACK ) act = 0 ;
				break ;
			case MOVE_CROUCH_IN:
				if( p->move_next == MOVE_CROUCH ) {
					act = 0 ;
					crouch_fast_ck( p, opp ) ;
				}
				break ;
			case MOVE_CROUCH_FRONT_IN:
				if( p->move_next == MOVE_CROUCH_FRONT ) {
					act = 0 ;
					crouch_fast_ck( p, opp ) ;
				}
				break ;
			case MOVE_CROUCH_BACK_IN:
				if( p->move_next == MOVE_CROUCH_BACK ) {
					act = 0 ;
					crouch_fast_ck( p, opp ) ;
				}
				break ;
			case MOVE_RISE_FRONT:
				if( p->move_next == MOVE_FRONT || p->move_next == MOVE_TURNED_FRONT ) act = 0 ;
				break ;
			case MOVE_RISE_BACK:
				if( p->move_next == MOVE_BACK ) act = 0 ;
				break ;
			case MOVE_CROUCH_DASH_FRONT:
				if( p->move_next == MOVE_CROUCH_FRONT || p->move_next == MOVE_FRONT || p->move_next == MOVE_TURNED_FRONT || p->move_next == MOVE_CROUCH ) act = 0 ;
				break ;
			case MOVE_CROUCH_DASH_BACK:
				if( p->move_next == MOVE_CROUCH_BACK || p->move_next == MOVE_BACK || p->move_next == MOVE_CROUCH ) act = 0 ;
				break ;
			}
			if( p->chr == AYANE ) {
				switch( p->move ) {
				case AYANE_WALK_IN:
					if( p->move_next == AYANE_WALK ) act = 0 ;
					break ;
				}
			}
			if( p->chr == HELENA ) {
				switch( p->move ) {
				case HELENA_WALK_IN:
					if( p->move_next == HELENA_WALK ) act = 0 ;
					break ;
				case HELENA_STANCE_WALK_IN:
					if( p->move_next == HELENA_STANCE_WALK ) act = 0 ;
					break ;
				case HELENA_STANCE_WALK2_IN:
					if( p->move_next == HELENA_STANCE_WALK2 ) act = 0 ;
					break ;
				case HELENA_STEP:
				case HELENA_STEP2:
					if( p->move_next == HELENA_STANCE_WALK || p->move_next == HELENA_STANCE_WALK2 ) act = 0 ;
					break ;
				}
			}
			if( act == 1 ) {
				if( p->move_next == MOVE_CROUCH && p->move != MOVE_CROUCH_IN ) {
					if( ( p->move >= MOVE_CROUCH && p->move <= MOVE_CROUCH_BACK ) || p->move == MOVE_CROUCH_DASH_FRONT || p->move == MOVE_GUARD_LOW || p->move == MOVE_BACK_GUARD_LOW ) ;
					else p->move_next = MOVE_CROUCH_IN ;
				} else if( p->move_next == MOVE_CROUCH_FRONT && p->move != MOVE_CROUCH_FRONT_IN ) {
					if( ( p->move >= MOVE_CROUCH && p->move <= MOVE_CROUCH_BACK ) || p->move == MOVE_CROUCH_DASH_FRONT || p->move == MOVE_GUARD_LOW || p->move == MOVE_BACK_GUARD_LOW ) ;
					else p->move_next = MOVE_CROUCH_FRONT_IN ;
				} else if( p->move_next == MOVE_CROUCH_BACK && p->move != MOVE_CROUCH_BACK_IN ) {
					if( ( p->move >= MOVE_CROUCH && p->move <= MOVE_CROUCH_BACK ) || p->move == MOVE_CROUCH_DASH_FRONT || p->move == MOVE_GUARD_LOW || p->move == MOVE_BACK_GUARD_LOW ) ;
					else p->move_next = MOVE_CROUCH_BACK_IN ;
				} else if( p->move_next == MOVE_FRONT && p->move != MOVE_RISE_FRONT ) {
					if( MOVE_CROUCH_CK( p->move ) == 1 ) p->move_next = MOVE_RISE_FRONT ;
				} else if( p->move_next == MOVE_BACK && p->move != MOVE_RISE_BACK ) {
					if( MOVE_CROUCH_CK( p->move ) == 1 ) p->move_next = MOVE_RISE_BACK ;
				}
				if( p->crouch == 0 && p->move_next == MOVE_GUARD_LOW ) crouch_fast_ck( p, opp ) ;
				move_set( p->move_next, pl, MV_PLAY ) ;
				if( move_dist_ck( pl, 1 ) == 1 ) att_near[pl] = 1 ;
			}
		}
		if( p->move_stat == MV_END ) pl_move_next( pl ) ;
		p->move_next = MOVE_NONE ;
	} else {
		if( p->act != ACT_STAND ) {
			if( p->crouch == 0 ) p->move = MOVE_STAND ;
			else p->move = MOVE_CROUCH ;
		}
		if( p->move_stat == MV_END ) pl_move_next( pl ) ;
		else if( p->move != MOVE_STAND ) {
			if( p->move == MOVE_RUN_END ) ;
			else if( pl_cond_ck( pl, PC_DASH ) != 1 ) {
				if( p->chr == AYANE && p->move == AYANE_WALK ) move_set( MOVE_STAND, pl, MV_PLAY ) ;
				else if( p->chr == HELENA && p->move == HELENA_WALK ) move_set( MOVE_STAND, pl, MV_PLAY ) ;
				else if( p->chr == HELENA && ( p->move == HELENA_STANCE_WALK || p->move == HELENA_STANCE_WALK2 ) ) move_set( HELENA_STANCE, pl, MV_PLAY ) ;
				else if( p->move >= MOVE_RISE && p->move <= MOVE_RISE_BACK ) ;
				else {
					if( p->move == MOVE_GUARD_LOW ) {
						if( guard_step_ck( pl ) == 1 ) crouch_fast_ck( p, opp ) ;
					} else if( p->move < MOVE_ROUND ) {
						p->move_next = MOVE_STAND ;
						if( p->move == MOVE_RUN ) p->move_next = MOVE_RUN_END ;
						else if( MOVE_CROUCH_CK( p->move ) == 1 ) p->move_next = MOVE_RISE ;
						move_set( p->move_next, pl, MV_PLAY ) ;
					}
				}
			}
		}
	}
}

/* jumping and landing */
void act_jump( Sint32 pl )
{
	PL_INFO *p ;

	p = &pl_info[pl] ;
	if( p->move_stat == MV_END ) pl_move_next( pl ) ;
	else if( p->act == ACT_AIR_ATT && p->move_stat == MV_CANCEL ) {
		if( p->move_next != MOVE_NONE ) move_set( p->move_next, pl, MV_CUT ) ;
	} else if( p->jump_part == JP_LAND ) {
		if( p->move >= MOVE_JUMP_FRONT && p->move <= MOVE_JUMP_BACK ) {
			if( p->chr == HAYABUSA && p->move_next == HAYABUSA_WALL_JUMP ) p->move_next = MOVE_NONE ;
			if( p->move == MOVE_TAG_DROP ) {
				pl_move_next( pl ) ;
				return ;
			} else if( p->move_next != MOVE_NONE ) move_set( p->move_next, pl, MV_PLAY ) ;
			else pl_move_next( pl ) ;
		} else if( p->move >= MOVE_AIR_ATT && p->move <= MOVE_AIR_ATT_END ) pl_move_next( pl ) ;
	} else if( p->act == ACT_JUMP ) {
		if( p->move_next == MOVE_NONE || p->move == MOVE_TAG_DROP ) ;		/* nothing to do */
		else {
			if( p->jump_part == JP_START ) {
				if( p->move_next != MOVE_AIR_ATT && p->move_next != MOVE_AIR_ATT + 1 &&
					p->move_next != MOVE_AIR_ATT + 2 && p->move_next != MOVE_AIR_ATT_END ) {
					if( p->act == ACT_JUMP && p->move == MOVE_JUMP ) {
						if( p->move_next == MOVE_JUMP_FRONT ) p->jump_way = JW_FRONT ;
						else if( p->move_next == MOVE_JUMP_BACK ) p->jump_way = JW_BACK ;
					}
					move_set( p->move_next, pl, MV_PLAY ) ;
					if( p->act == ACT_DOWN_ATT ) VIEW_ANG_SET( p, pl ) ;
				}
			} else if( move_act( p->move_next, pl ) == ACT_AIR_ATT ) {
				if( p->move_next < MOVE_AIR_LATE_FRONT_B2 || p->move_next > MOVE_AIR_BACK_B3 ) move_set( p->move_next, pl, MV_PLAY ) ;
			} else if( ( p->move_next >= MOVE_ROUND && p->move_next <= MOVE_ROUND_LAST ) || ( p->move_next >= MOVE_HOLD_HIGH && p->move_next <= MOVE_HOLD_LOW2 ) ) move_set( p->move_next, pl, MV_PLAY ) ;
			else jump_next( pl ) ;
		}
	}
}

/* attacking */
void act_attack( Sint32 pl )
{
	PL_INFO *p ;

	p = &pl_info[pl] ;
	if( p->move_stat == MV_END ) pl_move_next( pl ) ;
	else if( p->move_stat == MV_CANCEL && p->move_next != MOVE_NONE ) move_set( p->move_next, pl, MV_CUT ) ;
}

/* a player turned towards the body of the one that threw it, or away */
#define THROW_ANG_SET( p, b )	{ \
	Float x, z ; \
	if( ( p )->face_down == 0 ) { \
		x = ( p )->x - ( b )[VEC_X] ; \
		z = ( p )->z - ( b )[VEC_Z] ; \
	} else { \
		x = ( b )[VEC_X] ; \
		x -= ( p )->x ; \
		z = ( b )[VEC_Z] - ( p )->z ; \
	} \
	( p )->ang = fatan2( -z, x ) & 0xFFFF ; \
	( p )->dir = ( p )->ang ; \
}

/* let go of by a throw: down onto the back or the face, by drop_level; hard when beaten */
#define DROP_SET( pl, p ) \
	if( !p->life || ( fight_stat == FS_PLAY && p->damage >= p->life ) ) { \
		if( p->face_down == 0 ) fall_move_set( MOVE_DROP_HARD, pl ) ; \
		else { \
			p->ang = ( p->ang + 0x8000 ) & 0xFFFF ; \
			p->dir = p->ang ; \
			fall_move_set( MOVE_DROP_HARD_FACE, pl ) ; \
		} \
	} else if( p->face_down == 0 ) { \
		switch( drop_level ) { \
		case DROP_HARD: \
			fall_move_set( MOVE_DROP_HARD, pl ) ; \
			break ; \
		case DROP_PLAIN: \
			fall_move_set( MOVE_DROP, pl ) ; \
			break ; \
		case DROP_NONE: \
			break ; \
		} \
	} else { \
		switch( drop_level ) { \
		case DROP_HARD: \
			fall_move_set( MOVE_DROP_HARD_FACE, pl ) ; \
			break ; \
		case DROP_PLAIN: \
			fall_move_set( MOVE_DROP_FACE, pl ) ; \
			break ; \
		case DROP_NONE: \
			break ; \
		} \
	}

/* throwing and being thrown: a throw that goes on, one got out of, and the fall */
void act_throw( Sint32 pl )
{
	PL_INFO *p, *opp ;
	Sint32 act ;
	Sint32 opl ;

	opl = pl ^ 1 ;
	p = &pl_info[pl] ;
	opp = &pl_info[opl] ;
	if( p->move_stat == MV_END ) pl_move_next( pl ) ;
	else if( p->move_stat == MV_CANCEL ) {
		if( p->move_next != MOVE_NONE ) {
			act = move_act( p->move_next, pl ) ;
			if( act == ACT_THROW ) {
				if( opp->act == ACT_THROWN || opp->act == ACT_HELD ) {
					if( p->act == ACT_THROW && opp->move_next != MOVE_NONE && move_act( opp->move_next, opl ) == ACT_THROW && opp->life ) throw_set( opl ) ;
					else throw_set( pl ) ;
				}
			} else if( act == ACT_HOLD_HIT ) {
				if( opp->act == ACT_THROWN || opp->act == ACT_HELD ) {
					if( p->act == ACT_HOLD_HIT && opp->move_next != MOVE_NONE && move_act( opp->move_next, opl ) == ACT_HOLD_HIT && opp->life ) throw_set( opl ) ;
					else throw_set( pl ) ;
				}
			} else if( p->move_next != MOVE_NONE ) move_set( p->move_next, pl, MV_CUT ) ;
		}
	} else if( opp->move_stat == MV_CANCEL ) {
		if( p->move_next != MOVE_NONE && p->life ) {
			act = move_act( p->move_next, pl ) ;
			if( act == ACT_THROW && p->act == ACT_THROWN && opp->act == ACT_THROW ) throw_set( pl ) ;
			else if( act == ACT_HOLD_HIT && p->act == ACT_HELD && opp->act == ACT_HOLD_HIT ) throw_set( pl ) ;
		}
	}
	if( p->act == ACT_THROWN || p->act == ACT_HELD ) {
		if( p->let_go == 1 ) {
			if( drop_level == DROP_NONE && p->damage < p->life ) ;
			else if( throw_fall_ck( pl ) == 1 && slam_floor[pl] == 0 ) {
				THROW_ANG_SET( p, bone_pos[pl][BONE_HEAD] ) ;
				if( p->hit_no ) damage_no[pl] = p->hit_no ;
				if( !( p->ukemi & UKEMI_ON ) || p->damage >= p->life ) {
					p->hit_kind = HIT_FRONT ;
					DROP_SET( pl, p )
				} else ukemi_set( pl, p ) ;
			}
		} else if( p->fall == FALL_DOWN && p->wall_part != WALL_PART_ALL && fall_high[pl] == 1 ) {
			fall_high[pl] = 0 ;
			if( throw_fall_ck( pl ) == 0 || slam_floor[pl] == 1 || p->damage >= p->life ) p->ukemi = 0 ;
			if( p->ukemi & UKEMI_ON ) {
				THROW_ANG_SET( p, bone_pos[pl][BONE_HEAD] ) ;
				ukemi_set( pl, p ) ;
			}
		}
	}
}

/* guarding: how long it goes on follows from the attack guarded */
void act_guard( Sint32 pl )
{
	PL_INFO *p ;
	MD_ATTACK_REC *att ;
	Float time, frame, hold ;
	Sint32 opl ;
	Uint8 stun ;

	p = &pl_info[pl] ;
	opl = pl ^ 1 ;
	if( p->move_stat == MV_END ) pl_move_next( pl ) ;
	if( p->free == 1 ) {
		if( p->move_next != MOVE_NONE ) {
			if( p->move_next == MOVE_BACK && p->crouch == 0 ) p->move_next = MOVE_NONE ;
			else if( p->move_next == MOVE_CROUCH_BACK && p->crouch == 1 ) p->move_next = MOVE_NONE ;
			else {
				p->move_from = 0 ;
				p->free_used = 1 ;
				act_stand( pl ) ;
			}
		}
	}
	if( p->act == ACT_GUARD && p->move < MOVE_FALL && p->free == 0 ) {
		stun = stun_time_get( pl ) ;
		if( stun != STUN_USUAL ) time = stun ;
		else time = 15.0F ;
		hold_time_get( att_move[opl], opl ) ;
		att = ATTACK_TBL( opl ) ;
		hold = att[att_no[opl]].guard_adv ;
		frame = time_active + time_recover - 1 ;
		if( frame - hold > 2.0F ) p->speed = ( time - 1.0F ) / ( frame - hold - 1.0F ) ;
		else p->speed = time ;
	}
}

/* a player hit: on the ground, against a wall or falling */
void act_hit( Sint32 pl )
{
	PL_INFO *p ;
	MD_ATTACK_REC *att ;
	Float time, frame, hold, spd ;
	Sint32 opl ;
	Uint8 stun ;

	opl = pl ^ 1 ;
	p = &pl_info[pl] ;
	if( ( p->move == MOVE_HIT_SIDE || p->move == MOVE_HIT_SIDE2 ) && p->life > 0 && move_frame[pl] >= 10 ) {
		if( p->move_next != MOVE_NONE ) move_set( p->move_next, pl, MV_PLAY ) ;
		else pl_move_next( pl ) ;
	} else if( p->move_stat == MV_END || p->fly == FP_LAND ) {
		p->fly = 0 ;
		pl_move_next( pl ) ;
	} else if( ( damage_kind[pl] == DK_TO_WALL || damage_kind[pl] == DK_THROWN ) && wall_on[pl] == 1 && air_now_ck( pl ) == 1 && damage_kind_next[pl] != DK_WALL ) {
		spd = _builtin_sqrtf( fly_moved[pl].x * fly_moved[pl].x + fly_moved[pl].z * fly_moved[pl].z ) ;
		if( spd > 5.2F ) {		/* flown this far and still at no wall */
			p->fly = 0 ;
			pl_move_next( pl ) ;
		}
	}
	if( p->free == 1 ) {
		if( p->move_next != MOVE_NONE ) {
			p->move_from = 0 ;
			p->free_used = 1 ;
			act_stand( pl ) ;
		}
	}
	if( p->act == ACT_STUN && p->move_next != MOVE_NONE && next_hold_ck( pl ) == 1 ) {
		if( body_part_none[pl] == 0 ) {
			stun = stun_time_get( pl ) ;
			if( stun == STUN_USUAL ) stun = 7 ;
			if( stun <= move_frame[pl] && view_back_ck( pl ) == 0 ) {
				stun_hold[pl] = 1 ;
				p->move_from = 0 ;
				act_stand( pl ) ;
			}
		} else p->move_next = MOVE_NONE ;
	}
	if( p->let_go == 1 ) {
		if( drop_level != DROP_NONE || p->damage >= p->life ) {
			THROW_ANG_SET( p, bone_pos[pl][BONE_HEAD] ) ;
			if( !( p->ukemi & UKEMI_ON ) || p->damage >= p->life ) {
				p->hit_kind = HIT_FRONT ;
				DROP_SET( pl, p )
			} else ukemi_set( pl, p ) ;
		}
	} else if( p->fall == FALL_DOWN && p->act != ACT_DOWN && p->wall_part != WALL_PART_ALL && fall_high[pl] == 1 ) {
		fall_high[pl] = 0 ;
		if( down_motion_ck( pl_old2[pl].motion ) == 1 || ( pl_old2[pl].motion != pl_old[pl].motion && down_motion_ck( pl_old[pl].motion ) == 1 ) || p->damage >= p->life ) p->ukemi = 0 ;
		if( p->ukemi & UKEMI_ON ) {
			THROW_ANG_SET( p, bone_pos[pl][BONE_HEAD] ) ;
			ukemi_set( pl, p ) ;
		}
	}
	if( p->act == ACT_HIT && p->move < MOVE_FALL && p->free == 0 ) {
		stun = stun_time_get( pl ) ;
		if( stun != STUN_USUAL ) time = stun ;
		else time = 15.0F ;
		hold_time_get( att_move[opl], opl ) ;
		att = ATTACK_TBL( opl ) ;
		hold = att[att_no[opl]].hit_adv ;
		frame = time_active + time_recover - 1 ;
		if( counter[pl] ) frame += counter_frames ;
		if( frame - hold > 2.0F ) p->speed = ( time - 1.0F ) / ( frame - hold - 1.0F ) ;
		else p->speed = time ;
	}
}

/* an attack on one who lies: the move that follows it goes by whether it hit */
void act_down_att( Sint32 pl )
{
	PL_INFO *p, *opp ;
	MD_DOWN_ATT_REC *tbl, *rec ;
	Float dist ;
	Uint16 next ;
	Sint32 hit ;
	Uint8 no, act ;
	Sint32 side ;
	Sint32 opl ;

	opl = pl ^ 1 ;
	p = &pl_info[pl] ;
	opp = &pl_info[opl] ;
	if( p->chr == BANKOTSUBOU && p->move == BANKOTSUBOU_DOWN_ATT_UP && p->free == 1 ) {
		side = wall_dist_get( &dist, p->x, p->z, p->move_ang + 0x4000 ) ;
		if( STG_HIT_CK( side ) && 2.0F > dist ) p->jump_part = JP_LAND ;
		else if( view_back_ck( pl ) == 1 && 2.0F < pl_dist ) p->jump_part = JP_LAND ;
	}
	if( p->move_stat == MV_CANCEL ) {
		if( p->move_next != MOVE_NONE && opp->act != ACT_DOWN_HIT ) {
			act = move_act( p->move_next, pl ) ;
			if( act == ACT_DOWN_ATT ) p->move = p->move_next ;
			p->move_next = MOVE_NONE ;
		}
	}
	if( p->move_stat == MV_END || p->jump_part == JP_LAND ) {
		p->jump_part = JP_START ;
		hit = 0 ;
		if( opp->act == ACT_DOWN_HIT ) hit = 1 ;
		tbl = DOWN_ATT_TBL( pl ) ;
		no = move_attack( pl ) ;
		if( hit == 1 && tbl[no].at_land != 1 ) {
			next = tbl[no].next_hit ;
			if( next != MOVE_NONE ) down_att_hit[pl] = 1 ;
			else down_att_hit[pl] = 0 ;
		} else {
			next = tbl[no].next ;
			down_att_hit[pl] = 0 ;
		}
		if( next == MOVE_NONE ) pl_move_next( pl ) ;
		else move_set( next, pl, MV_PLAY ) ;
	} else if( down_att_land[pl] == 0 ) {
		tbl = DOWN_ATT_TBL( pl ) ;
		no = move_attack( pl ) ;
		rec = &tbl[no] ;
		/* it goes on as it lands on the other, unless they aren't hit or it isn't coming down yet */
		if( rec->at_land == 1 && rec->next_hit != MOVE_NONE && !( opp->act != ACT_DOWN_HIT || p->jump_part != JP_DOWN ) && p->y <= ground_y_get( pl ) + 0.2F ) {
			down_att_land[pl] = 1 ;
			p->y = ground_y_get( pl ) ;
			next = rec->next_hit ;
			move_set( next, pl, MV_PLAY ) ;
		}
	}
}

/* lying on the ground */
void act_down( Sint32 pl )
{
	PL_INFO *p ;
	Sint32 opl ;

	opl = pl ^ 1 ;
	p = &pl_info[pl] ;
	if( p->move_next != MOVE_NONE && tag_throw_on[opl] == 0 ) {
		move_set( p->move_next, pl, MV_PLAY ) ;
		getup_move[pl] = 1 ;
	} else {
		if( p->move == MOVE_LIE_FACE ) p->face_down = 1 ;
		else p->face_down = 0 ;
		p->view_side = view_side_get( pl ) ;
	}
}

/* the rest: changing over in a tag battle, and what waits for another move */
void act_other( Sint32 pl )
{
	PL_INFO *p, *opp ;
	Sint32 opl ;

	opl = pl ^ 1 ;
	p = &pl_info[pl] ;
	opp = &pl_info[opl] ;
	if( p->act == ACT_OTHER && ( p->move == MOVE_TAG_CHANGE || p->move == MOVE_TAG_CHANGE2 ) && ( p->move_stat == MV_END || ( move_frame[pl] >= 35 && p->move_new == 0 ) ) ) {
		TAG_CHANGE( pl, opl ) ;
		tag_in_set( pl, TAG_IN_WAIT ) ;
	}
	if( p->move_stat == MV_END && win_pose_ck( pl ) != 1 ) {
		stun_hold[pl] = 0 ;
		pl_move_next( pl ) ;
	}
	move_act( opp->move_next, opl ) ;
	if( p->move_next != MOVE_NONE ) {
		move_act( p->move_next, pl ) ;
		if( p->move_stat == MV_CANCEL ) move_set( p->move_next, pl, MV_CUT ) ;
		else if( p->act == ACT_HOLD ) move_set( p->move_next, pl, MV_PLAY ) ;
	}
}

/* the player whose throw counts when both reach at once: the stronger, the one asked for first, or either */
#pragma inline( throw_pl_get )
static Sint32 throw_pl_get( void )
{
	Sint32 power0, power1 ;

	power0 = throw_move_get( THROW_POWER, 0 ) ;
	power1 = throw_move_get( THROW_POWER, 1 ) ;
	if( power0 > power1 ) return 0 ;
	if( power1 > power0 ) return 1 ;
	if( move_frame[0] > move_frame[1] ) return 0 ;
	if( move_frame[1] > move_frame[0] ) return 1 ;
	return nlRand() % 2 ;
}

/* what the players do to each other: throws, attacks that meet, holds, then single attacks */
void hit_main( void )
{
	PL_INFO *p0, *p1, *p ;
	Sint32 i ;
	Uint8 act, hit0, hit1, rank ;

	p0 = &pl_info[0] ;
	p1 = &pl_info[1] ;
	att_both = 0 ;
	damage_kind_next[0] = DK_NONE ;
	damage_kind_next[1] = DK_NONE ;
	if( p0->att_hit == 1 || p1->att_hit == 1 ) {
		hit_move[0] = pl_info[0].move ;
		hit_move[1] = pl_info[1].move ;
	}
	act_soon[0] = 0 ;
	act_soon[1] = 0 ;
	for( i = 0 ; i < PL_MAX ; i++ ) {
		p = &pl_info[i] ;
		if( p->move_next != MOVE_NONE ) {
			act = move_act( p->move_next, i ) ;
			if( p->act == ACT_STAND && ( pl_old2[i].act == ACT_GUARD || pl_old2[i].act == ACT_STUN || pl_old2[i].act == ACT_HIT || pl_old2[i].act == ACT_DOWN_HIT
			 || pl_old2[i].act == ACT_THROWN || pl_old2[i].act == ACT_HELD || away_ck( &pl_old2[i] ) ) && ( act == ACT_ATT || act == ACT_AIR_ATT || act == ACT_DOWN_ATT ) ) act_soon[i] = 1 ;
		}
	}
	att_info[0].throw_ng = throw_free_ck( 0 ) == 1 ? 0 : 1 ;
	att_info[1].throw_ng = throw_free_ck( 1 ) == 1 ? 0 : 1 ;
	throw_try( 0 ) ;
	throw_try( 1 ) ;
	if( throw_both_ck() == 1 ) {
		i = throw_pl_get() ;
		DEBUG_NOP	/* forced */
		throw_catch( i ) ;
	}
	else if( throw_move[0] != MOVE_NONE ) throw_catch( 0 ) ;
	else if( throw_move[1] != MOVE_NONE ) throw_catch( 1 ) ;
	else if( ( p0->act == ACT_ATT || p0->act == ACT_AIR_ATT ) && ( p1->act == ACT_ATT || p1->act == ACT_AIR_ATT ) && p0->att_hit == 1 && p1->att_hit == 1 ) {
		hit0 = hit_ck( 0 ) ;
		hit1 = hit_ck( 1 ) ;
		if( hit0 == 1 && hit1 == 1 ) {
			rank = att_rank_ck() ;
			if( rank == ATT_WIN_FIRST ) {
				hit_put( 0 ) ;
			} else if( rank == ATT_WIN_SECOND ) {
				hit_put( 1 ) ;
			} else {
				att_both = 1 ;
				if( pl_old3[0].act != ACT_GUARD ) damage_set( 0 ) ;
				if( pl_old3[1].act != ACT_GUARD ) damage_set( 1 ) ;
				hit_set( 0 ) ;
				hit_set( 1 ) ;
				return ;
			}
		} else if( hit0 == 1 ) {
			hit_put( 0 ) ;
		} else if( hit1 == 1 ) {
			hit_put( 1 ) ;
		}
	} else {
		/* each check sets going what it finds, and ends the row */
		if( hold_hit_ck( 0 ) == 1 ) ;
		else if( hold_hit_ck( 1 ) == 1 ) ;
		else if( att_hit_ck( 0 ) == 1 ) ;
		else if( att_hit_ck( 1 ) == 1 ) ;
		else if( air_hit_ck( 0 ) == 1 ) ;
		else if( air_hit_ck( 1 ) == 1 ) ;
	}
}

#define STUN_LIMIT	40		/* the damage that ends a stun; counters give more */

/* player pl takes the hit's damage, and the reaction it was to have becomes the one the place, the
   counter and the life left ask for */
void damage_set( Sint32 pl )
{
	PL_INFO *p, *opp ;
	WALL_MOVE *wall ;
	Sint32 opl, ang, dir, no, kind, diff, turn ;
	Float dist, len, max ;
	Uint16 dmg, move ;
	Uint8 found, wk, back, edge, edge_fall ;

	opl = pl ^ 1 ;
	p = &pl_info[pl] ;
	opp = &pl_info[opl] ;
	edge_fall = 0 ;
	edge = 0 ;
	wall = NULL ;
	if( att_near[opl] == 1 && pl_old3[pl].move_new == 1 ) {
		if( move_dist_ck( opl, 0 ) == 1 ) near_hit[pl] = 1 ;
		att_near[opl] = 0 ;
	}
	dmg = ( Float )att_damage_get( opl ) * damage_rate_get( pl, &pl_old3[pl] ) ;
	if( p->head_down == 1 ) {		/* sent flying: by where it is hit from, what sends it and how fast */
		Sint32 fly_ang ;
		Float speed ;

		fly_get( &fly_ang, &speed, pl, pl_old3[pl].move ) ;
		if( pl_old3[pl].fly ) {
			if( pl_old3[pl].move >= MOVE_FALL_FLY && pl_old3[pl].move <= MOVE_FALL_FLY_END ) {
				if( BACK_CK( pl_old3[pl].hit_kind ) ) move = MOVE_HEAD_FALL2_BACK ;
				else move = MOVE_HEAD_FALL2 ;
			} else if( 0.1F <= speed ) {
				if( BACK_CK( pl_old3[pl].hit_kind ) ) move = MOVE_HEAD_FALL_FAST_BACK ;
				else move = MOVE_HEAD_FALL_FAST ;
			} else {
				if( BACK_CK( pl_old3[pl].hit_kind ) ) move = MOVE_HEAD_FALL_BACK ;
				else move = MOVE_HEAD_FALL ;
			}
			move = react_side_get( move, pl ) ;
			react_set( move, pl ) ;
		}
	}
	if( ( stun_on[pl] || counter[pl] == COUNTER_HIGH ) && pl_old3[pl].act != ACT_STUN && react_fall_ck( pl, pl_old3[pl].move ) == 0 ) {
		move = react_side_get( stun_end_get( pl, STUN_END_REACT ), pl ) ;
		react_set( move, pl ) ;
	}
	if( stun_on[pl] == SO_NONE && slip_ck( pl ) == 1 ) {
		move = MOVE_NONE ;
		if( move_hit_ck( react_counter_get( pl, &pl_old3[pl] ) ) == 1 ) {
			move = react_side_get( react_counter_get( pl, &pl_old3[pl] ) + ( MOVE_STUN - MOVE_HIT ), pl ) ;
		} else if( move_hit_ck( pl_old3[pl].move ) == 1 ) {
			move = pl_old3[pl].move + ( MOVE_STUN - MOVE_HIT ) ;
		}
		if( move != MOVE_NONE ) react_set( move, pl ) ;
	}
	if( wall_hit[pl] == 0 && ( wall = wall_move_get( opl ) ) != NULL && ( wall->when == WALL_ANY || ( wall->when == WALL_COUNTER
	 && ( pl_old3[pl].hit_kind == HIT_COUNTER || pl_old3[pl].hit_kind == HIT_COUNTER_BACK || pl_old3[pl].hit_kind == HIT_LOW_COUNTER || pl_old3[pl].hit_kind == HIT_LOW_COUNTER_BACK
	 || pl_old3[pl].hit_kind == HIT_AIR || pl_old3[pl].hit_kind == HIT_AIR_BACK || dmg >= p->life ) ) ) ) {
		VECTOR pos ;

		found = 0 ;
		len = wall->dist ;
		if( att_both ) {
			max = 2.5F ;
			if( len > max ) len = max ;
		}
		dir = opp->move_ang + 0x4000 ;
		if( wall->kind == WALL_BACK_AIR && p->fall == FALL_FLY ) dir += 0x8000 ;
		pos.x = p->x - fsca_sin( dir ) * 0.5F ;
		pos.z = p->z - fsca_cos( dir ) * 0.5F ;
		len += 0.5F ;
		wall_on[pl] = 0 ;
		no = wall_search( &ang, &dist, pos.x, pos.z, dir, DEG( 15 ), len ) ;
		if( no >= 0 ) {
			wall_pos[pl].x = pos.x + dist * fsca_sin( ang ) ;
			wall_pos[pl].y = 0.0F ;
			wall_pos[pl].z = pos.z + dist * fsca_cos( ang ) ;
			wall_ang[pl] = ang ;
			wall_dist[pl] = dist ;
			wall_kind[pl] = stg_no[stg_bank] == STG_CHURCH2 ? STG_BREAK_HIGH : STG_SOLID_HIGH ;
			throw_wall_ang[pl] = 0 ;
			wall_no[pl] = no ;
			diff = ANG_SIGN( ang - dir ) ;
			if( diff > DEG( 15 ) ) wall_side[pl] = 2 ;
			else if( diff < -DEG( 15 ) ) wall_side[pl] = 1 ;
			else wall_side[pl] = 0 ;
			wall_on[pl] = 1 ;
			ang -= 0x4000 ;
			found = 1 ;
		} else {
			STG_FIND find ;
			STG_RANGE range ;
			STG_LINE line ;

			range.dist = len ;
			range.ang_min = DEG( 15 ) ;
			range.ang_max = DEG( 25 ) ;
			line.x = pos.x ;
			line.z = pos.z ;
			line.ang = dir ;
			line.mode = FIND_ANG ;
			kind = stg_search( &find, &range, &line ) ;
			if( STG_STOP_CK( kind ) == 1 ) wall_side[pl] = 0 ;
			else if( STG_STOP_CK( kind ) == 0 ) {
				range.ang_max = DEG( 70 ) ;
				kind = stg_search( &find, &range, &line ) ;
				if( STG_STOP_CK( kind ) == 1 ) {
					if( ( Uint16 )find.side < 0x8000 ) wall_side[pl] = 1 ;
					else wall_side[pl] = 2 ;
				}
			}
			if( STG_STOP_CK( kind ) == 1 ) {
				wall_pos[pl].x = pos.x + find.dist * fsca_sin( find.ang ) ;
				wall_pos[pl].y = 0.0F ;
				wall_pos[pl].z = pos.z + find.dist * fsca_cos( find.ang ) ;
				wall_ang[pl] = ( Uint16 )( find.ang - find.side ) ;
				wall_dist[pl] = find.dist ;
				wall_kind[pl] = kind ;
				throw_wall_ang[pl] = 0 ;
				wall_no[pl] = -1 ;
				wall_on[pl] = 1 ;
				ang = find.ang - 0x4000 ;
				found = 1 ;
			}
		}
		if( found == 1 ) {
			wk = wall->kind ;
			if( wk == WALL_BACK_AIR ) {
				if( p->fall == FALL_FLY ) pl_old3[pl].hit_kind = hit_kind_turn( pl_old3[pl].hit_kind ) ;
				else wk = WALL_MID ;
			}
			back = BACK_CK( pl_old3[pl].hit_kind ) ? 1 : 0 ;
			if( wk == WALL_BACK_AIR ) move = wall_react[wk][back] ;
			else if( p->head_down == 1 ) {
				if( back == 1 ) move = MOVE_WALL_HEAD_BACK ;
				else move = MOVE_WALL_HEAD ;
			} else move = wall_react[wk][back] ;
			move = react_side_get( move, pl ) ;
			react_set( move, pl ) ;
			if( back == 1 ) pl_old3[pl].ang = ang ;
			else pl_old3[pl].ang = ang + 0x8000 ;
			damage_kind_next[pl] = DK_TO_WALL ;
		}
	}
	if( p->fall == FALL_NONE && damage_kind_next[pl] != DK_TO_WALL && stun_start_ck( pl, &pl_old3[pl] ) == 1 ) {
		STG_FIND find ;
		STG_RANGE range ;
		STG_LINE line ;

		found = 0 ;		/* 1: something that stops it; 2: an edge */
		range.dist = 1.0F ;
		range.ang_min = DEG( 15 ) ;
		range.ang_max = DEG( 30 ) ;
		line.x = p->x ;
		line.z = p->z ;
		line.ang = opp->move_ang + 0x4000 ;
		line.mode = FIND_ANG ;
		kind = stg_search( &find, &range, &line ) ;
		if( STG_STOP_CK( kind ) == 1 ) {
			dir = find.ang ;
			found = 1 ;
			if( 0 ) found = 1 ;	/* forced */
			if( 0 ) found = 1 ;	/* forced */
			if( 0 ) found = 1 ;	/* forced */
			if( 0 ) found = 1 ;	/* forced */
		} else if( STG_EDGE_CK( kind ) == 1 ) {
			dir = find.ang ;
			found = 2 ;
		}
		if( found == 1 ) {
			camera_shake_set( camera_no(), SHAKE_LONG_SIDE + 3 ) ;
		} else if( found == 2 ) {
			react_set( stun_start_get( pl, &pl_old3[pl] ), pl ) ;
			if( STG_EDGE_CK( kind ) == 1 ) edge_fall = 1 ;
			edge = 1 ;
		}
	}
	if( damage_kind_next[pl] == DK_NONE && p->life <= dmg ) {
		if( pl_old3[pl].act != ACT_STUN ) {
			move = react_counter_get( pl, &pl_old3[pl] ) ;
			move = react_side_get( move, pl ) ;
			react_set( move, pl ) ;
		}
		if( pl_old3[pl].act == ACT_HIT && pl_old3[pl].move < MOVE_FALL ) {
			react_set( react_side_get( stun_end_get( pl, STUN_END_FALL ), pl ), pl ) ;
			if( 0 ) react_set( react_side_get( stun_end_get( pl, STUN_END_FALL ), pl ), pl ) ;	/* forced */
			if( 0 ) react_set( react_side_get( stun_end_get( pl, STUN_END_FALL ), pl ), pl ) ;	/* forced */
			if( 0 ) react_set( react_side_get( stun_end_get( pl, STUN_END_FALL ), pl ), pl ) ;	/* forced */
		} else if( pl_old3[pl].act == ACT_STUN ) {
			Uint16 ko ;

			move = pl_old3[pl].move ;
			if( move_stun_ck( move ) == 1 ) move = move + ( MOVE_HIT - MOVE_STUN ) ;
			ko = react_ko_get( move ) ;
			if( ko != MOVE_NONE ) move = react_side_get( ko, pl ) ;
			react_set( move, pl ) ;
		}
		pl_old3[pl].hit_kind = hit_kind_counter( pl_old3[pl].hit_kind ) ;
	}
	if( pl_old3[pl].act == ACT_STUN ) {
		if( stun_on[pl] ) {
			stun_damage[pl] += dmg ;
		} else {
			stun_on[pl] = SO_STUN ;
			stun_damage[pl] = dmg ;
			stun_life[pl] = p->life ;
			stun_att[pl] = ATTACK_NONE ;
			counter_first[pl] = counter[pl] ;
			if( counter_first[pl] == COUNTER_HIGH ) stun_max[pl] = 60 ;
			else if( counter_first[pl] == COUNTER_PLAIN ) stun_max[pl] = STUN_LIMIT ;
			else if( edge == 1 ) stun_max[pl] = stun_damage[pl] + 20 ;
			else stun_max[pl] = STUN_LIMIT ;
		}
	}
	if( pl_old3[pl].act == ACT_STUN ) {
		if( p->life > 0 && ( stun_max[pl] < stun_damage[pl] || att_no[opl] == stun_att[pl] ) ) {
			move = pl_old3[pl].move ;
			if( edge_fall == 1 && react_fall_ck( pl, move ) == 0 ) {
				move = react_side_get( stun_end_get( pl, STUN_END_EDGE ), pl ) ;
			} else {
				move = react_get( pl, hit_kind_normal( pl_old3[pl].hit_kind ) ) ;
				if( react_fly_get( pl, move ) != FLY_NONE ) {
					move = react_side_get( move, pl ) ;
				} else if( move_hit_ck( pl_old3[pl].move ) == 1 ) {
					move = pl_old3[pl].move + ( MOVE_FALL - MOVE_HIT ) ;
				} else if( move_stun_ck( pl_old3[pl].move ) == 1 ) {
					move = pl_old3[pl].move + ( MOVE_FALL - MOVE_STUN ) ;
				}
			}
			react_set( move, pl ) ;
		} else {
			stun_falls[pl] = react_fall_ck( pl, pl_old3[pl].move ) ;
			stun_att[pl] = att_no[opl] ;
		}
	}
	pl_old3[pl].head_down = p->head_down ;
	if( damage_kind_next[pl] != DK_TO_WALL ) {
		if( pl_old3[pl].fly ) {
			if( edge_over[pl] == EO_GOING || edge_fly_ck( pl, &pl_old3[pl] ) == 1 ) {
				Sint32 fly_ang ;
				Float speed ;

				dir = pl_old3[pl].ang ;
				fly_get( &fly_ang, &speed, pl, pl_old3[pl].move ) ;
				fly_ang = ( Uint16 )fly_ang ;
				if( fly_ang > DEG( 45 ) && fly_ang < DEG( 135 ) ) move = edge_react_get( &pl_old3[pl], ER_EDGE_UP ) ;
				else move = edge_react_get( &pl_old3[pl], ER_EDGE ) ;
				move = react_side_get( move, pl ) ;
				react_set( move, pl ) ;
				pl_old3[pl].ang = dir ;
				edge_on[pl] = 1 ;
			}
		} else {
			if( edge_move_ck( pl, &pl_old3[pl], &turn ) == 1 || edge_over[pl] == EO_GOING ) {
				if( edge_move_get( pl, pl_old3[pl].move ) == 1 ) move = edge_react_get( &pl_old3[pl], ER_EDGE ) ;
				else move = edge_react_get( &pl_old3[pl], ER_EDGE_UP ) ;
				move = react_side_get( move, pl ) ;
				if( 0 ) move = move * move ;	/* forced */
				react_set( move, pl ) ;
				pl_old3[pl].ang += turn ;
				edge_on[pl] = 1 ;
			}
		}
	}
	att_landed[opl] = 1 ;
	p->hit = 1 ;
	p->ukemi = 0 ;
	if( opp->combo_on == 1 ) {
		if( p->free == 1 ) {
			if( att_string[opl] == 1 ) opp->combo ++ ;
			else {
				opp->combo_new = 1 ;
				opp->combo = 1 ;
			}
		} else opp->combo ++ ;
	} else {
		opp->combo_new = 1 ;
		opp->combo_on = 1 ;
		opp->combo = 1 ;
	}
	if( att_no2[opl] != ATTACK_NONE ) opp->combo ++ ;
	if( opp->combo_new == 1 ) counter_first[pl] = counter[pl] ;
	if( near_disp[pl] == 1 ) disp_near_hit( pl ) ;
	switch( counter[pl] ) {
	case COUNTER_NONE:
		if( ( pl_old3[pl].hit_kind == HIT_AIR || pl_old3[pl].hit_kind == HIT_AIR_BACK ) && air_kind[pl] != AK_RATE ) disp_hit( pl, HM_COUNTER ) ;
		break ;
	case COUNTER_HIGH:
		disp_hit( pl, HM_HI_COUNTER ) ;
		break ;
	case COUNTER_PLAIN:
	default:
		disp_hit( pl, HM_COUNTER ) ;
		break ;
	case COUNTER_STUN:
		break ;
	}
	if( pl_old3[pl].act == ACT_STUN ) disp_stun( pl ) ;
}

/* whether player pl can be hit now */
Uint8 hit_ok_ck( Sint32 pl )
{
	PL_INFO *p, *opp ;
	Uint8 ret ;

	p = &pl_info[pl] ;
	ret = 0 ;
	opp = &pl_info[pl ^ 1] ;
	if( ( p->act == ACT_THROWN || p->act == ACT_HELD ) && p->fall == FALL_DOWN ) ;
	else if( p->act == ACT_DOWN || p->act == ACT_DOWN_HIT ) ;
	else if( ground_hit[pl][0] == 1 ) ;
	else if( wall_hit[pl] == 1 && edge_over[pl] == EO_GOING ) ;
	else if( p->act == ACT_OTHER && p->move >= MOVE_GETUP_TOP && p->move <= MOVE_GETUP_END ) ;
	else if( p->act == ACT_THROW_TRY && getup_move[pl] == 1 && p->part == PT_START ) ;
	else if( p->act == ACT_ATT && getup_move[pl] == 1 && p->part == PT_START ) att_hit_done[pl] = 0 ;
	else if( ( p->act == ACT_JUMP || p->act == ACT_AIR_ATT ) && p->jump_part == JP_UP && opp->att_height == ATT_LOW ) ;
	else if( p->act == ACT_OTHER && p->move >= MOVE_AWAY_TOP && p->move <= MOVE_AWAY_END ) ;
	else if( pass_ck( pl ^ 1 ) == 1 ) ;
	else if( tag_next_on == 1 ) ;
	else if( p->chr == HELENA && p->act == ACT_OTHER && p->move == HELENA_EVADE && opp->att_height == ATT_MID ) att_hit_done[pl] = 0 ;
	else if( opp->combo_on == 1 && opp->combo >= COMBO_MAX ) ;
	else ret = 1 ;
	return ret ;
}

/* what the hits that follow in the air are multiplied by, from the counter the first was */
#define AIR_RATE_SET( pl, kind ) \
	if( kind == COUNTER_HIGH ) air_rate[pl] = 0.75F ; \
	else if( kind == COUNTER_PLAIN ) air_rate[pl] = 0.625F ; \
	else air_rate[pl] = 0.5F ;

/* player pl is attacked: when it is a hit, how it finds pl and the reaction, in pl_old3 */
Uint8 hit_ck( Sint32 pl )
{
	PL_INFO *p, *opp ;
	Sint32 opl, back ;
	Uint16 move ;
	Uint8 att ;

	opl = pl ^ 1 ;
	p = &pl_info[pl] ;
	opp = &pl_info[opl] ;
	att_landed[opl] = 0 ;
	att_no2[opl] = ATTACK_NONE ;
	pl_old3[pl].move_new = 0 ;
	if( opp->att_hit == 1 && hit_ok_ck( pl ) == 1 ) {
		move = MOVE_NONE ;
		att = move_attack( opl ) ;
		back = hit_back_ck( pl ) ;
		att_no[opl] = att ;
		att_move[opl] = opp->move ;
		att_foot[opl] = move_foot[opl] ;
		att_ang[opl] = opp->move_ang ;
		att_no2[opl] = att_second_get( opl ) ;
		counter[pl] = counter_get( pl ) ;
		air_kind[pl] = AK_NONE ;
		if( pl_air_ck( pl ) == 1 || p->fall == FALL_DOWN ) {
			if( back == 1 ) {
				pl_old3[pl].hit_kind = HIT_AIR_BACK ;
				move = att_react_get( pl ) ;
			} else {
				pl_old3[pl].hit_kind = HIT_AIR ;
				move = att_react_get( pl ) ;
			}
			if( p->act == ACT_THROWN || p->act == ACT_HELD ) {
				air_kind[pl] = AK_RATE ;
				air_rate_on[pl] = 1 ;
				if( pl_cond_ck( pl, PC_THROWN_HIGH ) == 1 ) {
					AIR_RATE_SET( pl, grab_counter[pl] )
				} else {
					air_rate[pl] = 0.5F ;
				}
			} else if( counter[pl] == COUNTER_HIGH ) {
				air_kind[pl] = AK_COUNTER ;
				air_rate_on[pl] = 1 ;
				air_rate[pl] = 0.75F ;
			} else if( counter[pl] == COUNTER_PLAIN ) {
				air_kind[pl] = AK_COUNTER ;
				air_rate_on[pl] = 1 ;
				air_rate[pl] = 0.625F ;
			} else if( p->act == ACT_JUMP ) {
				air_kind[pl] = AK_JUMP ;
				air_rate_on[pl] = 1 ;
				air_rate[pl] = 0.5F ;
			} else if( air_rate_on[pl] == 1 ) {
				air_kind[pl] = AK_RATE ;
			} else {
				air_kind[pl] = AK_NONE ;
				air_rate_on[pl] = 1 ;
				air_rate[pl] = 0.5F ;
			}
			fall_high[pl] = 1 ;
			/* two pairs of falls, front and back, that have others for one too near the ground */
			if( move == MOVE_FALL_HIGH || move == MOVE_FALL_HIGH_BACK ) {
				if( ground_y_get( pl ) + 0.4F >= bone_pos[pl][BONE_CHEST][VEC_Y] ) {
					if( back == 0 ) {
						if( p->face_down == 0 ) move = MOVE_FALL_LOW ;
						else move = MOVE_FALL_LOW_FACE ;
					} else {
						if( p->face_down == 0 ) move = MOVE_FALL_LOW_BACK ;
						else move = MOVE_FALL_LOW_FACE_BACK ;
					}
					fall_high[pl] = 0 ;
				}
			} else if( move == MOVE_BREAK || move == MOVE_BREAK_BACK ) {
				if( ground_y_get( pl ) + 0.8F >= bone_pos[pl][BONE_CHEST][VEC_Y] ) {
					if( back == 0 ) move = MOVE_BREAK_LOW ;
					else move = MOVE_BREAK_LOW_BACK ;
					fall_high[pl] = 0 ;
				}
			}
		} else if( back == 1 && pl_cond_ck( pl, PC_TURNED ) == 0 ) {
			if( p->crouch == 0 ) {
				if( counter[pl] != COUNTER_NONE ) {
					pl_old3[pl].hit_kind = HIT_COUNTER_BACK ;
					move = att_react_get( pl ) ;
				} else {
					pl_old3[pl].hit_kind = HIT_BACK ;
					move = att_react_get( pl ) ;
				}
			} else {
				if( counter[pl] != COUNTER_NONE ) {
					pl_old3[pl].hit_kind = HIT_LOW_COUNTER_BACK ;
					move = att_react_get( pl ) ;
				} else {
					pl_old3[pl].hit_kind = HIT_LOW_BACK ;
					move = att_react_get( pl ) ;
				}
			}
		} else if( p->crouch == 0 ) {
			if( ( p->guard == GUARD_STAND && turn_move_ck( pl ) == 0 ) || p->act == ACT_GUARD ) {
				pl_old3[pl].hit_kind = HIT_GUARD ;
				move = att_react_get( pl ) ;
			} else if( p->guard == GUARD_CROUCH && turn_move_ck( pl ) == 0 ) {
				if( opp->att_height == 0 || opp->att_height == ATT_HIGH ) {
					pl_old3[pl].hit_kind = HIT_FRONT ;
					move = att_react_get( pl ) ;
				} else {
					pl_old3[pl].hit_kind = HIT_LOW_GUARD ;
					move = att_react_get( pl ) ;
				}
			} else {
				if( counter[pl] != COUNTER_NONE ) {
					pl_old3[pl].hit_kind = HIT_COUNTER ;
					move = att_react_get( pl ) ;
				} else {
					pl_old3[pl].hit_kind = HIT_FRONT ;
					move = att_react_get( pl ) ;
				}
			}
		} else {
			if( p->guard == GUARD_STAND && turn_move_ck( pl ) == 0 ) {
				if( opp->att_height != 0 && opp->att_height != ATT_HIGH ) {
					pl_old3[pl].hit_kind = HIT_GUARD ;
					move = att_react_get( pl ) ;
				}
			} else if( ( p->guard == GUARD_CROUCH && turn_move_ck( pl ) == 0 ) || p->act == ACT_GUARD ) {
				pl_old3[pl].hit_kind = HIT_LOW_GUARD ;
				move = att_react_get( pl ) ;
			} else {
				if( counter[pl] != COUNTER_NONE ) {
					pl_old3[pl].hit_kind = HIT_LOW_COUNTER ;
					move = att_react_get( pl ) ;
				} else {
					pl_old3[pl].hit_kind = HIT_LOW ;
					move = att_react_get( pl ) ;
				}
			}
		}
		if( move != MOVE_NONE ) {
			move = react_side_get( move, pl ) ;
			react_set( move, pl ) ;
		}
	}
	return pl_old3[pl].move_new ;
}

/* the reaction in pl_old3 begins, and the hits that follow one in the air lose damage */
void hit_set( Sint32 pl )
{
	PL_INFO *p ;

	p = &pl_info[pl] ;
	p->move = pl_old3[pl].move ;
	p->move_next = pl_old3[pl].move_next ;
	p->act = pl_old3[pl].act ;
	p->fly = pl_old3[pl].fly ;
	p->fall = pl_old3[pl].fall ;
	p->hit_kind = pl_old3[pl].hit_kind ;
	p->move_from = pl_old3[pl].move_from ;
	p->move_new = pl_old3[pl].move_new ;
	p->foot = pl_old3[pl].foot ;
	p->ang = pl_old3[pl].ang ;
	p->dir = pl_old3[pl].ang ;
	p->move_ang = pl_old3[pl].ang ;
	p->move_stat = MV_PLAY ;
	if( p->hit_kind != HIT_AIR && p->hit_kind != HIT_AIR_BACK && ( p->fly || pl_cond_ck( pl, PC_FLOWN ) == 1 ) ) {
		if( stun_on[pl] == SO_NONE ) counter_first[pl] = counter[pl] ;
		air_rate_on[pl] = 1 ;
		AIR_RATE_SET( pl, counter_first[pl] )
	}
	if( mode_sel == MODE_TAG && tag_air_no[pl] == 0 && ( p->hit_kind == HIT_AIR || p->hit_kind == HIT_AIR_BACK ) ) tag_air_no[pl] = 1 ;
	ang_by_move[pl ^ 1] = 1 ;
}

/* player pl takes the hit; a guard costs nothing */
void hit_put( Sint32 pl )
{
	PL_INFO *p ;

	p = &pl_info[pl] ;
	if( pl_old3[pl].act != ACT_GUARD ) damage_set( pl ) ;
	hit_set( pl ) ;
}

/* an attack on one who is down, or falling, lands: the other's reaction */
void down_hit_set( Sint32 pl )
{
	PL_INFO *p, *opp ;
	Sint16 *react ;
	MD_DOWN_ATT_REC *rec ;
	MOVE_ACT *act ;
	Sint32 opl, from, kind ;
	Uint8 no ;
	Float x, z ;

	opl = pl ^ 1 ;
	p = &pl_info[pl] ;
	opp = &pl_info[opl] ;
	kind = 0 ;
	if( pl_air_ck( opl ) == 1 ) {
		kind = DOWN_AIR ;
		if( hit_back_ck( opl ) == 1 ) kind = DOWN_AIR_BACK ;
		if( p->combo_on == 1 ) p->combo ++ ;
	} else {
		if( opp->face_down == 1 ) kind = DOWN_FACE ;
		if( opp->hit_height == HIT_MIDDLE ) kind += 1 ;
		else if( opp->hit_height == HIT_BOTTOM ) kind += 2 ;
		if( opp->act == ACT_OTHER || opp->act == ACT_THROWN || opp->act == ACT_HELD || opp->act == ACT_HIT ) {
			x = body_pos[opl][0].x - body_up[opl].x ;
			z = body_pos[opl][0].z - body_up[opl].z ;
			if( opp->face_down == 1 ) {
				x = -x ;
				z = -z ;
			}
			opp->ang = fatan2( -z, x ) & 0xFFFF ;
		}
	}
	att_no[pl] = move_attack( pl ) ;
	att_move[pl] = p->move ;
	att_no2[pl] = ATTACK_NONE ;
	react = slot_get( pl, MD_DOWN_REACT ) ;
	rec = DOWN_ATT_TBL( pl ) ;
	no = rec[att_no[pl]].react ;
	opp->move_stat = MV_PLAY ;
	opp->move = react[no * MD_DOWN_REACT_MAX + kind] ;
	if( opp->move >= MOVE_OTHER_TOP ) {
		opp->move_from = 1 ;
		from = opl ^ 1 ;
	} else {
		opp->move_from = 0 ;
		from = opl ;
	}
	opp->move_next = MOVE_NONE ;
	opp->act = pl_react_act_get( opl ) ;
	opp->move_new = 1 ;
	opp->hit = 1 ;
	opp->fly = 0 ;
	if( kind == DOWN_AIR ) {
		opp->hit_kind = HIT_AIR ;
		act = move_act_get( opl, from, opp->move ) ;
		if( act->fly != FLY_NONE ) opp->fly = FP_START ;
	} else if( kind == DOWN_AIR_BACK ) {
		opp->hit_kind = HIT_AIR_BACK ;
		act = move_act_get( opl, from, opp->move ) ;
		if( act->fly != FLY_NONE ) opp->fly = FP_START ;
	}
	/* and so do these, of one hit while down */
	if( opp->move == MOVE_DOWN_HIT || opp->move == MOVE_DOWN_HIT_BACK ) {
		if( ground_y_get( opl ) + 0.4F < bone_pos[opl][BONE_CHEST][VEC_Y] ) ;
		else {
			if( opp->hit_kind == HIT_AIR ) fall_move_set( MOVE_FALL_LOW, opl ) ;
			else fall_move_set( MOVE_FALL_LOW_BACK, opl ) ;
		}
	}
}

/* a throw or a hold plays a pair of moves: player pl's, and the next for the other */
#define PAIR_MOVE_SET( no ) \
	p->move = no ; \
	opp->move = no + 1 ; \
	if( p->move_from == 0 ) opp->move_from = 1 ; \
	p->move_stat = MV_PLAY ; \
	opp->move_stat = MV_PLAY ; \
	p->move_next = MOVE_NONE ; \
	opp->move_next = MOVE_NONE ; \
	p->move_new = 1 ; \
	opp->move_new = 1 ; \
	p->act = move_act( p->move, pl ) ; \
	opp->act = move_act( opp->move, opl ) ;

/* the hits of player pl's throw or hold begin a combo of their own; way is where the other is (hold_pos_set) */
#define PAIR_START( way ) \
	p->combo_new = 1 ; \
	p->combo_on = 1 ; \
	p->combo = 0 ; \
	hold_pos_set( pl, way ) ; \
	opp->ukemi = 0 ; \
	both_set = 1 ;

/* player pl's hold has caught the other's attack: both go into the hold's moves */
void hold_hit_set( Uint16 move, Sint32 pl )
{
	PL_INFO *p, *opp ;
	Sint32 opl ;

	opl = pl ^ 1 ;
	p = &pl_info[pl] ;
	opp = &pl_info[opl] ;
	grab_counter[opl] = hold_counter_get( pl ) ;
	if( stun_hold[pl] == 1 ) disp_hold( pl ) ;
	if( grab_counter[opl] == COUNTER_HIGH ) disp_hit( opl, HM_HI_HOLD ) ;
	else if( grab_counter[opl] == COUNTER_PLAIN ) disp_hit( opl, HM_COUNTER_HOLD ) ;
	if( move & HOLD_ALONE ) {
		move_set( move & ~HOLD_ALONE, pl, MV_PLAY ) ;
		VIEW_FACE_SET( p, pl )
	} else {
		opp->foot = foot_get( opl ) ;
		p->foot = opp->foot ;
		PAIR_MOVE_SET( move )
		VIEW_FACE_SET( p, pl )
		opp->ang = p->ang ;
		PAIR_START( hit_back_ck( opl ) )
	}
}

/* the damage of the hits this frame */
void damage_main( void )
{
	PL_INFO *p ;
	Sint32 i ;
	Sint32 wall ;
	Uint8 wall_dmg ;
	Sint16 damage ;
	Float base, rate ;

	for( i = 0 ; i < PL_MAX ; i ++ ) {
		p = &pl_info[i] ;
		if( p->hit_no ) {
			damage_no[i] = p->hit_no ;
			hit_no_old[i] = p->hit_no ;
			p->hit_no = 0 ;
			switch( p->act ) {
			case ACT_OTHER:
				break ;
			default:
				base = damage_get( i ) ;
				rate = damage_rate_get( i, p ) ;
				p->damage += damage = base * rate ;
				if( damage_no[i] >= 2 ) p->combo_damage += damage ;
				else p->combo_damage = p->damage ;
				if( throw_wall_ck( i, TW_LAND_CK ) == 1 ) {
					wall_dmg = edge_damage_get() ;
					p->damage += wall = wall_dmg ;
					p->combo_damage += wall ;
				}
				att_info[i ^ 1].damage = damage ;
				att_info[i ^ 1].rate = rate ;
				break ;
			}
			if( p->life ) {
				if( p->damage_kind != DK_NONE ) last_hit_kind = LAST_HIT_OTHER ;
				else if( p->act == ACT_HIT || p->act == ACT_STUN ) {
					last_hit_kind = LAST_HIT_ATT ;
					last_hit_move = pl_info[i ^ 1].move ;
				} else if( p->act == ACT_THROWN ) {
					last_hit_kind = LAST_HIT_THROW ;
					last_hit_move = pl_info[i ^ 1].move ;
				} else if( p->act == ACT_HELD ) {
					last_hit_kind = LAST_HIT_HOLD ;
					last_hit_move = pl_info[i ^ 1].move ;
				} else last_hit_kind = LAST_HIT_OTHER ;
			}
		}
	}
}

/* what player pl's damage is multiplied by; p is its state then */
Float damage_rate_get( Sint32 pl, PL_INFO *p )
{
	Float rate ;
	Uint8 kind ;

	rate = 1.0F ;
	near_disp[pl] = 0 ;
	if( damage_kind[pl] != DK_NONE && damage_kind[pl] != DK_TO_WALL ) rate = 1.0F ;
	else {
		if( p->act == ACT_THROWN ) {
			if( grab_counter[pl] == COUNTER_HIGH ) rate = 1.5F ;
			else if( grab_counter[pl] == COUNTER_PLAIN ) rate = 1.25F ;
		} else if( p->act == ACT_HELD ) {
			if( grab_counter[pl] == COUNTER_HIGH ) rate = 1.5F ;
			else if( grab_counter[pl] == COUNTER_PLAIN ) rate = 1.25F ;
		} else if( p->act == ACT_HIT || p->act == ACT_STUN ) {
			kind = p->hit_kind ;
			if( ( kind == HIT_AIR || kind == HIT_AIR_BACK ) && ( pl_old[pl].fall == FALL_NONE || pl_old[pl].fall == FALL_AIR ) ) {
				if( pl_old[pl].crouch == 1 ) kind = HIT_LOW ;
				else kind = HIT_FRONT ;
			}
			if( kind == HIT_AIR || kind == HIT_AIR_BACK ) {
				switch( air_kind[pl] ) {
				case AK_COUNTER:
					if( counter[pl] == COUNTER_HIGH ) rate = 1.5F ;
					else if( counter[pl] == COUNTER_PLAIN ) rate = 1.5F ;
					else rate = 1.25F ;
					break ;
				case AK_RATE:
					rate = air_rate[pl] ;
					break ;
				case AK_JUMP:
				default:
					rate = 1.25F ;
					break ;
				}
			} else if( counter[pl] == COUNTER_STUN ) {
				if( counter_first[pl] == COUNTER_HIGH ) rate = 0.6F ;
				else if( counter_first[pl] == COUNTER_PLAIN ) rate = 0.5F ;
				else rate = 0.5F ;
			} else if( near_hit[pl] == 1 ) {
				if( counter[pl] ) rate = 1.6F ;
				else rate = 1.5F ;
				near_disp[pl] = 1 ;
			} else if( counter[pl] == COUNTER_HIGH ) rate = 1.5F ;
			else if( counter[pl] == COUNTER_PLAIN ) rate = 1.25F ;
			else if( counter[pl] == COUNTER_SIDE ) rate = 1.25F ;
			else {
				switch( kind ) {
				case HIT_BACK:
					rate = 1.25F ;
					break ;
				case HIT_GUARD:
					rate = 0.8F ;
					break ;
				case HIT_LOW:
				case HIT_LOW_BACK:
				case HIT_LOW_GUARD:
					rate = 1.25F ;
					break ;
				default :
					break ;
				}
			}
		}
	}
	if( tag_air_no[pl] ) rate *= nlPow( 0.7F, tag_air_no[pl] - 1 ) ;
	return rate + 0.0001F ;
}

/* the damage of the first hit player pl is in for */
Sint32 first_damage_get( Sint32 pl )
{
	Float base, rate ;
	Uint8 no ;

	no = damage_no[pl] ;
	damage_no[pl] = 1 ;
	base = damage_get( pl ) ;
	rate = damage_rate_get( pl, &pl_info[pl] ) ;
	damage_no[pl] = no ;
	return base * rate ;
}

/* the damage of the hit the throw on player pl would make next, for one cut short at a wall */
Sint32 next_damage_get( Sint32 pl )
{
	Float base, rate ;
	Uint8 no ;
	Sint32 damage ;
	ATT_INFO *att ;

	no = damage_no[pl] ;
	damage_no[pl] = throw_hit_no[pl] + 1 ;
	base = damage_get( pl ) ;
	rate = damage_rate_get( pl, &pl_info[pl] ) ;
	damage_no[pl] = no ;
	damage = base * rate ;
	att = &att_info[pl ^ 1] ;
	att->damage = damage ;
	att->rate = rate ;
	return damage ;
}

/* the way player pl faces in the reaction in pl_old3; back for a hit from behind */
Sint32 react_ang_get( Sint32 pl, Sint32 back )
{
	MD_ATTACK_REC *rec ;
	PL_INFO *p, *opp ;
	MOVE_ACT *act ;
	Sint32 opl, from, turn ;

	opl = pl ^ 1 ;
	p = &pl_info[pl] ;
	opp = &pl_info[opl] ;
	from = pl ;
	if( pl_old3[pl].move_from == 1 ) from ^= 1 ;
	act = move_act_get( pl, from, pl_old3[pl].move ) ;
	turn = act->ang ;
	if( opp->foot == 1 ) turn = -turn ;
	rec = ATTACK_TBL( opl ) ;
	if( rec[move_attack( opl )].by_view == 0 ) {
		if( back == 1 ) turn = ( opp->move_ang + turn ) & 0xFFFF ;
		else turn = ( opp->move_ang + turn + 0x8000 ) & 0xFFFF ;
	} else {
		if( pl == 0 ) {
			if( back == 1 ) turn = ( view_ang + turn + 0x8000 ) & 0xFFFF ;
			else turn = ( view_ang + turn ) & 0xFFFF ;
		} else {
			if( back == 1 ) turn = ( view_ang + turn ) & 0xFFFF ;
			else turn = ( view_ang + turn + 0x8000 ) & 0xFFFF ;
		}
	}
	return turn ;
}

/* count the frames of both players' moves, and set up one that has just begun */
void move_start_ck( void )
{
	PL_INFO *p ;
	Sint32 i ;

	for( i = 0 ; i < PL_MAX ; i ++ ) {
		p = &pl_info[i] ;
		move_frame[i] ++ ;
		if( p->move_new == 1 ) {
			move_frame[i] = 1 ;
			side_old_save( i ) ;
			move_work_set( i ) ;
			p->motion = motion_get( i ) ;
			hit_turn_set( i ) ;
			motion_swap( i ) ;
			att_row_set( i ) ;
			att_info_set( i ) ;
		}
	}
}

/* player pl's move is over: the one that follows it, or the stance */
void pl_move_next( Sint32 pl )
{
	PL_INFO *p, *opp ;
	Sint32 opl, ang ;
	Uint16 move ;
	VECTOR *pos ;

	p = &pl_info[pl] ;
	move = MOVE_NONE ;
	p->move_stat = MV_PLAY ;
	move_over[pl] = 1 ;
	if( wall_on[pl] == 1 ) {
		if( p->act == ACT_THROWN || p->act == ACT_HELD ) wall_damage[pl] = next_damage_get( pl ) ;
	}
	if( ( p->act == ACT_ATT || p->act == ACT_AIR_ATT ) && att_landed[pl] == 1 ) {
		move = att_next_get( pl ) ;
		if( p->chr == JANNLEE && move == JANNLEE_HIT_NEXT ) {
			opl = pl ^ 1 ;
			opp = &pl_info[opl] ;
			if( view_back_ck( pl ) == 1 ) move = MOVE_TURNED_BACK ;
			else if( wall_struck[opl] == 1 && opp->life ) move = MOVE_NONE ;
		}
	}
	if( move != MOVE_NONE ) move_set( move, pl, MV_PLAY ) ;
	else {
		if( stand_move_set( pl ) == 0 ) {
			p->move_from = 0 ;
			p->act = pl_act_get( pl ) ;
		} else {
			p->move_from = 0 ;
			p->act = pl_react_act_get( pl ) ;
		}
		p->move_next = MOVE_NONE ;
		p->move_stat = MV_PLAY ;
		p->move_new = 1 ;
	}
	if( p->act == ACT_DOWN ) {
		if( p->move == MOVE_LIE_FACE ) p->face_down = 1 ;
		else p->face_down = 0 ;
		p->view_side = view_side_get( pl ) ;
	}
	if( p->act == ACT_HIT ) {
		if( react_fly_get( pl, p->move ) != FLY_NONE ) {
			p->fly = FP_START ;
			if( wall_on[pl] == 1 && damage_kind[pl] != DK_TO_WALL && damage_kind[pl] != DK_THROWN ) {
				pos = &wall_pos[pl] ;
				ang = fatan2( -pos->z + p->z, pos->x - p->x ) ;
				if( wall_hit_kind_set( pl ) == 0 ) ang += 0x8000 ;
				p->ang = ang & 0xFFFF ;
				p->dir = p->ang ;
				damage_kind_next[pl] = DK_THROWN ;
			}
		} else p->fly = 0 ;
	}
}

/* player pl's reaction in pl_old3 becomes the move */
void react_set( Uint16 move, Sint32 pl )
{
	if( move >= MOVE_OTHER_TOP ) pl_old3[pl].move_from = 1 ;
	else pl_old3[pl].move_from = 0 ;
	pl_old3[pl].move = move ;
	pl_old3[pl].move_next = MOVE_NONE ;
	pl_old3[pl].act = react_act_get( move, pl ) ;
	pl_old3[pl].move_new = 1 ;
	if( BACK_CK( pl_old3[pl].hit_kind ) ) pl_old3[pl].ang = react_ang_get( pl, 1 ) ;
	else pl_old3[pl].ang = react_ang_get( pl, 0 ) ;
	if( react_fly_get( pl, move ) != FLY_NONE ) {
		pl_old3[pl].fly = FP_START ;
		pl_old3[pl].fall = FALL_FLY ;
	} else {
		pl_old3[pl].fly = 0 ;
		pl_old3[pl].fall = FALL_NONE ;
	}
}

/* which of the two sides the attack comes from, by the foot it is made with */
#define ATT_SIDE_CK( opp, opl )	( ( move_foot[opl] == 1 && ( opp )->att_side == ATT_SIDE( ATT_SIDE1 ) ) || \
	( move_foot[opl] != 1 && ( opp )->att_side == ATT_SIDE( ATT_SIDE2 ) ) )

/* the foot of player pl's reaction; the shared ones come in pairs, the next for a blow from the
   other side */
Uint16 react_side_get( Uint16 move, Sint32 pl )
{
	PL_INFO *p, *opp ;
	MOVE_ACT *act ;
	Sint32 opl, from ;
	Uint16 next ;

	if( move == MOVE_NONE ) return MOVE_NONE ;
	opl = pl ^ 1 ;
	p = &pl_info[pl] ;
	opp = &pl_info[opl] ;
	next = move ;
	/* from here on a reaction has no pair, and only its foot changes */
	if( move >= MOVE_REACT_SINGLE ) {
		pl_old3[pl].foot = p->foot ;
		if( pl_side( pl ) == 1 ) pl_old3[pl].foot ^= 1 ;
		from = pl ;
		if( move >= MOVE_OTHER_TOP ) from ^= 1 ;
		act = move_act_get( pl, from, move ) ;
		if( act->ang && opp->att_side ) {
			if( ATT_SIDE_CK( opp, opl ) ) pl_old3[pl].foot = 0 ;
			else pl_old3[pl].foot = 1 ;
		}
	} else {
		pl_old3[pl].foot = p->foot ;
		if( pl_side( pl ) == 1 ) pl_old3[pl].foot ^= 1 ;
		if( opp->att_side ) {
			if( pl_old3[pl].hit_kind == HIT_BACK || pl_old3[pl].hit_kind == HIT_LOW_BACK || pl_old3[pl].hit_kind == HIT_COUNTER_BACK || pl_old3[pl].hit_kind == HIT_LOW_COUNTER_BACK ) {
				if( ATT_SIDE_CK( opp, opl ) ) {
					if( pl_old3[pl].foot == 0 ) next = move + 1 ;
				} else {
					if( pl_old3[pl].foot == 1 ) next = move + 1 ;
				}
			} else {
				if( ATT_SIDE_CK( opp, opl ) ) {
					if( pl_old3[pl].foot == 1 ) next = move + 1 ;
				} else {
					if( pl_old3[pl].foot == 0 ) next = move + 1 ;
				}
			}
		}
	}
	return next ;
}

/* player pl's throw takes the other, who stands: both go into its moves */
void throw_stand_set( Uint16 move, Sint32 pl )
{
	PL_INFO *p, *opp ;
	Sint32 opl ;
	Uint8 dir ;
	Sint32 ang ;

	opl = pl ^ 1 ;
	p = &pl_info[pl] ;
	opp = &pl_info[opl] ;
	PAIR_MOVE_SET( move )
	if( throw_turn_ck( p ) == 1 ) {
		ang = ( p->dir - opp->dir ) & 0xFFFF ;
		if( ang < 0x8000 ) {
			dir = DIR_LEFT ;
			opp->foot = 1 ;
		} else {
			dir = DIR_RIGHT ;
			opp->foot = 0 ;
		}
		p->ang = opp->dir + 0x8000 ;
	} else {
		p->ang = p->move_ang ;
		dir = throw_back[opl] ;
		if( throw_side[opl] == 1 ) opp->foot ^= 1 ;
	}
	p->foot = opp->foot ;
	opp->ang = p->ang ;
	PAIR_START( dir )
}

/* player pl's throw takes the other, who lies: both go into its moves */
void throw_down_set( Uint16 move, Sint32 pl )
{
	PL_INFO *p, *opp ;
	Sint32 opl ;
	Uint8 dir ;

	opl = pl ^ 1 ;
	p = &pl_info[pl] ;
	opp = &pl_info[opl] ;
	PAIR_MOVE_SET( move )
	dir = throw_dir_get( pl ) ;
	if( ( dir & 3 ) == DIR_LEFT ) opp->foot = 1 ;
	else if( ( dir & 3 ) == DIR_RIGHT ) opp->foot = 0 ;
	p->foot = opp->foot ;
	p->ang = opp->ang ;
	PAIR_START( dir )
}

/* a throw goes on into the next of its chain, already in player pl's move_next */
void throw_set( Sint32 pl )
{
	PL_INFO *p, *opp ;
	Sint32 opl ;

	opl = pl ^ 1 ;
	p = &pl_info[pl] ;
	opp = &pl_info[opl] ;
	PAIR_MOVE_SET( p->move_next )
	throw_wall_set( pl ) ;
	opp->ukemi = 0 ;
	both_set = 1 ;
	if( pl_cond_ck( pl, PC_THROW_NEXT ) == 0 ) grab_counter[opl] = COUNTER_NONE ;
}

/* the damage player pl has taken in the stun it is in, 0 out of one */
Sint32 stun_damage_get( Sint32 pl )
{
	return ( stun_on[pl] == SO_STUN ) ? stun_damage[pl] : 0 ;
}

/* the damage that ends a stun no counter began */
Sint32 stun_limit_get( void )
{
	return STUN_LIMIT ;
}

/* the damage that ends the stun player pl is in */
Sint32 stun_max_get( Sint32 pl )
{
	return ( stun_on[pl] == SO_STUN ) ? stun_max[pl] : 0 ;
}

/* the life player pl went into its stun with */
Sint32 stun_life_get( Sint32 pl )
{
	return ( stun_on[pl] == SO_STUN ) ? stun_life[pl] : 0 ;
}

/* is a move one of the short reels? */
Uint8 move_hit_ck( Uint16 move )
{
	return ( move >= MOVE_HIT && move < MOVE_STUN ) ? 1 : 0 ;
}

/* is a move one of the stuns? */
Uint8 move_stun_ck( Uint16 move )
{
	return ( move >= MOVE_STUN && move < MOVE_FALL ) ? 1 : 0 ;
}

/* player pl's stun begins or ends */
void combo_ck( Sint32 pl )
{
	PL_INFO *p ;

	p = &pl_info[pl] ;
	if( stun_hold[pl] == 0 && p->act != ACT_STUN ) stun_on[pl] = SO_NONE ;
	else if( p->act == ACT_STUN && p->move >= MOVE_FALL ) stun_on[pl] = SO_FALL ;
	if( p->act != ACT_HOLD ) stun_hold[pl] = 0 ;
	if( !stun_on[pl] && p->move < MOVE_FALL && p->act == ACT_STUN ) {
		stun_on[pl] = SO_STUN ;
		stun_damage[pl] = 0 ;
		stun_life[pl] = p->life ;
		stun_max[pl] = STUN_LIMIT ;
		stun_att[pl] = ATTACK_NONE ;
	}
}

/* 1 when player pl may be thrown */
Uint8 throw_free_ck( Sint32 pl )
{
	PL_INFO *p ;
	Sint32 opl ;
	Uint8 ret ;

	ret = 0 ;
	opl = pl ^ 1 ;
	p = &pl_info[pl] ;
	throw_ok_set( pl ) ;
	if( ( p->fall == FALL_NONE || p->fall == FALL_AIR ) && wall_hit[pl] == 0
	 && ( ( p->act == ACT_STAND && act_soon[pl] == 0 ) || p->act == ACT_HOLD || p->act == ACT_THROW_TRY
	 || ( ( p->act == ACT_ATT || p->act == ACT_AIR_ATT || p->act == ACT_DOWN_ATT )
	  && ( ( p->part == PT_END && p->move_next == MOVE_NONE )
	   || ( p->part == PT_START && getup_move[pl] == 0 && ( p->throw_ok == 1 || throw_catch_ck( opl ) == 1 ) ) ) )
	 || ( p->act == ACT_JUMP && ( p->jump_part == JP_START || ( p->jump_part == JP_LAND && ( p->move < MOVE_JUMP_FRONT || p->move > MOVE_JUMP_END ) ) ) )
	 || ( p->act == ACT_GUARD && p->free == 1 )
	 || ( p->act == ACT_HIT && p->free == 1 )
	 || ( p->act == ACT_STUN && ( p->free == 1 || p->life == 0 ) )
	 || ( ( p->act == ACT_HELD || p->act == ACT_THROWN ) && p->move_from == 1 && throw_loose_ck( pl, p->move ) )
	 || ( p->act == ACT_OTHER && away_ck( p ) == 0 && move_getup_ck( p->move ) == 0 ) ) ) ret = 1 ;
	return ret ;
}

/* how player pl's throw finds the other (THROW_), MOVE_NONE when it does not */
Sint32 throw_kind_get( Sint32 pl )
{
	static Sint16 down_kind[8] = {
		THROW_LIE_HEAD, THROW_LIE_FEET, THROW_LIE_SIDE, THROW_LIE_SIDE,
		THROW_FACE_HEAD, THROW_FACE_FEET, THROW_FACE_SIDE, THROW_FACE_SIDE,
	} ;	/* by throw_dir_get */
	PL_INFO *p, *opp ;
	Sint32 opl, kind, ang ;
	Uint8 dir ;
	Sint32 miss ;
	Float reach, x, z, front, side, len, y ;

	opl = pl ^ 1 ;
	kind = MOVE_NONE ;
	miss = 0 ;
	p = &pl_info[pl] ;
	opp = &pl_info[opl] ;
	reach = throw_move_get( THROW_REACH, pl ) * 0.01F ;
	if( reach > 0.0F ) ;
	else reach = 1.2F ;
	if( opp->act == ACT_HOLD ) reach += 0.3F ;
	if( opp->act == ACT_DOWN ) {
		dir = throw_dir_get( pl ) ;
		if( dir == DIR_FEET || dir == DIR_FACE + DIR_FEET ) reach += 0.5F ;
		if( dir == DIR_HEAD || dir == DIR_FACE + DIR_HEAD ) reach += 0.3F ;
	}
	x = body_pos[opl][0].x - body_pos[pl][0].x ;
	z = body_pos[opl][0].z - body_pos[pl][0].z ;
	ang = p->move_ang + 0x4000 ;
	if( p->chr == GENFU && p->move == GENFU_SIDE_THROW ) {
		if( move_foot[pl] == 1 ) ang += 0x4000 ;
		else ang -= 0x4000 ;
	}
	front = fsca_cos( ang ) * z + fsca_sin( ang ) * x ;
	side = -( fsca_sin( ang ) * z ) + fsca_cos( ang ) * x ;
	if( 0.0F > front || front > reach || side < -0.5F || side > 0.5F ) miss = 1 ;
	x = p->x - throw_start[pl].x ;
	z = p->z - throw_start[pl].z ;
	len = _builtin_sqrtf( x * x + z * z ) + reach ;
	if( len > att_info[pl].reach ) att_info[pl].reach = len ;
	if( miss == 1 ) ;
	else if( throw_free_ck( opl ) == 1 ) {
		throw_back[opl] = throw_back_get( opl ) ;
		throw_side[opl] = pl_side( opl ) ;
		if( throw_counter_get( pl ) ) {
			if( opp->crouch == 0 ) {
				if( throw_back[opl] == 0 ) kind = THROW_FRONT + THROW_COUNTER ;
				else kind = THROW_BACK + THROW_COUNTER ;
			} else {
				if( throw_back[opl] == 0 ) kind = THROW_LOW + THROW_COUNTER ;
				else kind = THROW_LOW + THROW_BACK + THROW_COUNTER ;
			}
		} else {
			if( opp->crouch == 0 ) {
				if( throw_back[opl] == 0 ) kind = THROW_FRONT ;
				else kind = THROW_BACK ;
			} else {
				if( throw_back[opl] == 0 ) kind = THROW_LOW ;
				else kind = THROW_LOW + THROW_BACK ;
			}
		}
	} else if( opp->act == ACT_DOWN || ground_hit[opl][0] == 1 || ( opp->act == ACT_DOWN_HIT && opp->free == 1 ) ) {
		kind = down_kind[throw_dir_get( pl )] ;
	} else if( p->chr == GENFU ) {
		y = body_pos[opl][0].y - ground_y_get( opl ) ;
		if( p->move == GENFU_SIDE_THROW && ( opp->act == ACT_THROWN || opp->act == ACT_HELD ) && y >= 0.5F && y < 2.0F ) kind = THROW_FRONT ;
	}
	return kind ;
}

/* player pl reaches for a throw: which it is, and its move */
void throw_try( Sint32 pl )
{
	PL_INFO *p ;

	p = &pl_info[pl] ;
	if( p->act == ACT_THROW_TRY && p->part == PT_HIT ) {
		throw_kind[pl] = throw_kind_get( pl ) ;
		throw_move[pl] = throw_move_get( throw_kind[pl], pl ) ;
	} else {
		throw_kind[pl] = MOVE_NONE ;
		throw_move[pl] = MOVE_NONE ;
	}
}

/* both players' throws reach at once */
Uint8 throw_both_ck( void )
{
	Uint8 ret ;

	ret = 0 ;
	if( throw_move[0] != MOVE_NONE && throw_move[1] != MOVE_NONE ) ret = 1 ;
	return ret ;
}

/* player pl's throw takes the other */
void throw_catch( Sint32 pl )
{
	Sint32 opl, tag ;

	opl = pl ^ 1 ;
	grab_counter[opl] = throw_counter_get( pl ) ;
	if( grab_counter[opl] == COUNTER_HIGH ) disp_hit( opl, HM_HI_THROW ) ;
	else if( grab_counter[opl] == COUNTER_PLAIN ) disp_hit( opl, HM_COUNTER_THROW ) ;
	tag = -1 ;
	switch( throw_move[pl] ) {
	case MOVE_TAG_THROW:
		throw_move[pl] = tag_throw_get( pl, 0 ) ;
		tag = 0 ;
		break ;
	case MOVE_TAG_THROW2:
		throw_move[pl] = tag_throw_get( pl, 1 ) ;
		tag = 1 ;
		break ;
	case MOVE_TAG_THROW3:
		throw_move[pl] = tag_throw_get( pl, 2 ) ;
		tag = 2 ;
		break ;
	}
	if( throw_kind[pl] < THROW_DOWN ) throw_stand_set( throw_move[pl], pl ) ;
	else throw_down_set( throw_move[pl], pl ) ;
	if( tag >= 0 ) tag_throw_set( pl, tag ) ;
}

/* does nothing */
void throw_end( void )
{
}
