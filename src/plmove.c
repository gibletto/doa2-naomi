/* The players' moves: what the records of a move say, which way a player faces and turns, the moves,
   throws and holds that begin, the tests of one player's move against the other's, the pairs of the
   tag battle and their changes, and the walls and edges a throw or a turn runs into. */

#include "types.h"
#include "matrix.h"
#include "sega.h"
#include "chr_id.h"
#include "gamenow.h"
#include "stg_id.h"
#include "game.h"
#include "dbgdisp.h"
#include "player.h"
#include "movedata.h"
#include "model.h"
#include "judge.h"
#include "hitmap.h"
#include "chrtbl.h"
#include "ground.h"
#include "movetbl.h"
#include "tagmove.h"
#include "partner.h"
#include "plpos.h"
#include "plwork.h"
#include "reacttbl.h"
#include "plmain.h"
#include "plmove.h"
#include "motion.h"
#include "plsway.h"
#include "camera.h"
#include "fight.h"
#include "plbody.h"
#include "plcall.h"
#include "plhit.h"
#include "stgnow.h"
#include "team.h"
#include "winpose.h"
#include "angle.h"

/* called here with no prototype in scope: of another file, and never declared to this one */
extern Sint32 clash_ck( void ) ;			/* ground.c's, as this file has it */
extern void hold_hit_set() ;		/* plmain.c */
extern Sint32 air_now_ck() ;
extern Sint32 getup_move_get() ;		/* command.c */

/* command.c's too. command.h can't be included for them, as it has a prototype for getup_move_get */
extern Uint8 ryu_move_ck( Uint8 pl ) ;
extern Sint32 cmd_down_ck( Sint32 pl ) ;
extern Sint32 cmd_b1_ck( Sint32 pl ) ;

#pragma inline( att_hold_get, move_attack, move_att_kind, pl_act_get, pl_react_act_get, move_act )
#pragma inline( pl_back_opp_ck, back_now_get, pl_side, react_fly_get, view_back_ck, hit_back_ck )
#pragma inline( att_damage_get, hold_move_get, throw_move_get, part_side_get )
#pragma inline( slot_act_get )
#pragma inline( slot_fly_get )
#pragma inline( react_now_ck )
#pragma inline( hold_odd_ck )
#pragma inline( info_lever_set )
#pragma inline( back_opp_ck )
#pragma inline( opp_ang_get, turn_move_ck, move_motion_get )
#pragma inline( act_motion_get, turn_motion_ck )
#pragma inline( pos_turn )
#pragma inline( att_kind_get )

/* the player whose move data the move of pl comes from */
#define MOVE_FROM_SET( from, pl ) \
	from = pl ; \
	if( pl_info[pl].move_from == 1 ) from ^= 1

/* what a reaction is, in two bits: none, the character's own, or one all share */
#define REACT_BITS( move ) \
	( ( move ) >= 0 && ( move ) < MOVE_REACT_TOP ? 2 : ( move ) != MOVE_NONE ? 1 : 0 )

void pl_work2_init( void )
{
	Sint32 i ;

	for( i = 0 ; i < PL_MAX ; i++ ) {
		back_now[i] = 0 ;
		side_now[i] = 0 ;
		pl_back[i] = 0 ;
		pl_side_on[i] = 0 ;
		pl_back_old[i] = 0 ;
		pl_side_old[i] = 0 ;
		dir_keep[i] = 0 ;
		tag_out_pos[i].x = 0.0F ;
		tag_out_pos[i].y = 0.0F ;
		tag_out_pos[i].z = 0.0F ;
	}
}

/* the height and kind of an attack record */
Uint8 att_kind_get( Uint8 no, Sint32 pl )
{
	MD_ATTACK_REC *att ;

	att = ATTACK_TBL( pl ) ;
	return att[no].kind ;
}

/* the height and kind of the attack record of the move being played */
Uint8 move_att_kind( Sint32 pl )
{
	MD_ATTACK_REC *att ;
	Uint8 no ;

	att = ATTACK_TBL( pl ) ;
	no = move_attack( pl ) ;
	return att[no].kind ;
}

Uint16 att_hold_get( Uint8 no, Sint32 pl )
{
	MD_ATTACK_REC *att ;

	att = ATTACK_TBL( pl ) ;
	return att[no].hold ;
}

/* the attack record of the move being played, ATTACK_NONE for none */
Uint8 move_attack( Sint32 pl )
{
	MD_MOVE_REC *rec ;
	Sint32 from ;

	MOVE_FROM_SET( from, pl ) ;
	rec = MOVE_TBL( from ) ;
	return rec[pl_info[pl].move].attack ;
}

/* how long the stun of a player's reaction lasts */
Uint8 stun_time_get( Sint32 pl )
{
	MOVE_ACT *rec ;
	Sint32 from ;

	MOVE_FROM_SET( from, pl ) ;
	rec = move_act_get( pl, from, pl_info[pl].move ) ;
	return rec->stun ;
}

/* what a player does (ACT_) in the move being played */
Sint32 pl_act_get( Sint32 pl )
{
	MD_MOVE_REC *rec ;
	Sint32 from ;

	MOVE_FROM_SET( from, pl ) ;
	rec = MOVE_TBL( from ) ;
	return rec[pl_info[pl].move].act ;
}

/* what a player does (ACT_) in the reaction being played */
Uint8 pl_react_act_get( Sint32 pl )
{
	MOVE_ACT *rec ;
	Sint32 from ;
	Uint8 act ;

	MOVE_FROM_SET( from, pl ) ;
	rec = move_act_get( pl, from, pl_info[pl].move ) ;
	act = rec->act ;
	return act ;
}

/* what a player does (ACT_) in a move, by number */
Uint8 move_act( Uint16 move, Sint32 pl )
{
	MD_MOVE_REC *rec ;

	if( pl_info[pl].move_from == 1 ) pl ^= 1 ;
	rec = MOVE_TBL( pl ) ;
	return rec[move].act ;
}

/* what a player does (ACT_) in a reaction, by number */
Sint32 react_act_get( Uint16 move, Sint32 pl )
{
	MOVE_ACT *rec ;
	Sint32 from ;

	from = pl ;
	if( move >= MOVE_OTHER_TOP ) from ^= 1 ;
	rec = move_act_get( pl, from, move ) ;
	return rec->act ;
}

/* the move a player goes to as its own is over, by the pose that leaves it in: up or down, and in
   guard when the button is held. The pose's kind is the result */
Uint16 stand_move_set( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Uint8 pose ;

	pose = move_pose_get( pl ) ;
	pose_swap( pl, &pose ) ;
	p->move = pose_tbl[pose].move ;
	if( pose == POSE_LEVER && cmd_down_ck( pl ) == 1 ) p->move = MOVE_CROUCH ;
	if( p->move == MOVE_STAND && cmd_b1_ck( pl ) == 1 && pl_back[pl] == 0 ) p->move = MOVE_GUARD ;
	else if( p->move == MOVE_CROUCH && cmd_b1_ck( pl ) == 1 && pl_back[pl] == 0 ) p->move = MOVE_GUARD_LOW ;
	return pose_tbl[pose].kind ;
}

/* the whole player turned */
#define PL_TURN( p, a ) \
	( p )->ang += ( a ) ; \
	( p )->ang &= 0xFFFF ; \
	( p )->dir += ( a ) ; \
	( p )->dir &= 0xFFFF ; \
	( p )->move_ang += ( a ) ; \
	( p )->move_ang &= 0xFFFF

/* what turn_limit lets a player turn by in a frame */
#define TURN_SLOW		0
#define TURN_FAST		1
#define TURN_HALF		2		/* half a degree more each frame of the move, from the ninth */
#define TURN_MORE		3		/* a whole one, to 15 */

/* the angle a player turns by to face the other: from where both stand in the view, or from the foot */
#define FACE_VIEW		0
#define FACE_FOOT		1

#define TURN_RANGE		DEG( 150 )	/* past this the other is behind, and it does not turn */
#define TURN_NEAR		0.25F	/* nor when they are this close */

/* the players turned for this frame */
void pl_dir_main( void )
{
	PL_INFO *p, *opp ;
	Sint32 i, opl ;

	for( i = 0 ; i < PL_MAX ; i++ ) {
		opl = i ^ 1 ;
		p = &pl_info[i] ;
		opp = &pl_info[opl] ;
		if( move_frame[i] == 1 ) {
			if( getup_move[i] == 1 && p->act == ACT_ATT && p->move != MOVE_GETUP_ATT && p->move != MOVE_GETUP_ATT_LOW ) ang_by_move[i] = 1 ;
			else if( p->ang != p->move_ang ) ang_by_move[i] = 1 ;
			else ang_by_move[i] = 0 ;
		}
		if( pl_cond_ck( i, PC_OPP_AWAY ) == 1 ) ;
		else if( pl_cond_ck( i, PC_OPP_TAKEN ) == 1 ) ;
		else if( pl_cond_ck( i, PC_TURN ) == 1 ) pl_turn( i, TURN_FAST ) ;
		else if( pl_cond_ck( i, PC_KEEP ) == 1 ) ;
		else if( pl_cond_ck( i, PC_GUARD ) == 1 ) ;
		else if( att_turn( i ) == 1 ) ;
		else if( p->act == ACT_ATT || p->act == ACT_AIR_ATT || p->act == ACT_DOWN_ATT ) {
			/* the attack of BASS is one of att_grab_list's */
			/* BASS's 0x111 is left out; the code doesn't show what it is */
			if( att_hit_done[i] == 1 && ACT_HIT_CK( opp->act ) && pl_air_ck( i ) == 0 && !( p->chr == BASS && p->move == 0x111 ) ) pl_turn( i, TURN_FAST ) ;
		} else if( p->act == ACT_THROW_TRY || p->act == ACT_HOLD ) ;
		else if( p->act == ACT_STAND ) pl_turn( i, TURN_SLOW ) ;
		else if( p->turn_on == 1 ) pl_turn( i, TURN_HALF ) ;
	}
}

/* is player pl, or what the other does, one of the kinds of PC_? */
Uint8 pl_cond_ck( Sint32 pl, Sint32 no )
{
	PL_INFO *p, *opp ;
	Uint8 ret ;

	ret = 0 ;
	p = &pl_info[pl] ;
	opp = &pl_info[pl ^ 1] ;
	switch( no ) {
	case PC_OPP_AWAY:
		if( cond_list_ck( away_list, opp, opp ) == 1 ) ret = 1 ;
		else if( opp_away_ck( pl ) == 1 ) ret = 1 ;
		break ;
	case PC_OPP_TAKEN:
		if( cond_list_ck( opp_taken_list, p, opp ) == 1 ) ret = 1 ;
		break ;
	case PC_TURN:
		if( cond_list_ck( turn_list, p, p ) == 1 ) ret = 1 ;
		else if( p->act == ACT_STAND && p->move >= MOVE_ROUND && p->move <= MOVE_ROUND_STOP_END ) ret = 1 ;
		else if( p->act == ACT_GUARD ) ret = 1 ;
		break ;
	case PC_KEEP:
		if( cond_list_ck( keep_list, p, p ) == 1 ) ret = 1 ;
		else if( dir_keep[pl] == 1 ) ret = 1 ;
		break ;
	case PC_DASH:
		if( cond_list_ck( dash_list, p, p ) == 1 ) ret = 1 ;
		break ;
	case PC_TURNED:
		if( cond_list_ck( turned_list, p, p ) == 1 ) ret = 1 ;
		else if( p->act == ACT_ATT && p->move >= MOVE_TURNED_B2_HIGH && p->move <= MOVE_TURNED_B3_LOW ) ret = 1 ;
		else if( p->act == ACT_OTHER && ( p->move == MOVE_TURNED_BACK || p->move == MOVE_TURNED_CROUCH_BACK ) ) ret = 1 ;
		else if( p->act == ACT_HOLD && ( p->move == MOVE_HOLD_TURNED || p->move == MOVE_HOLD_TURNED2 ) ) ret = 1 ;
		break ;
	case PC_THROW_NEXT:
		if( cond_list_ck( throw_next_list, p, p ) == 1 ) ret = 1 ;
		break ;
	case PC_THROWN_HIGH:
		if( cond_list_ck( thrown_high_list, opp, p ) == 1 ) ret = 1 ;
		break ;
	case PC_GUARD:
		if( cond_list_ck( guard_list, p, p ) == 1 ) ret = 1 ;
		break ;
	case PC_ATT_TWO:
		if( cond_list_ck( att_two_list, p, p ) == 1 ) ret = 1 ;
		break ;
	case PC_FOOT:
		if( cond_list_ck( foot_list, p, p ) == 1 ) ret = 1 ;
		break ;
	case PC_FLOWN:
		if( cond_list_ck( flown_list, opp, p ) == 1 ) ret = 1 ;
		break ;
	case PC_AWAY:
		if( cond_list_ck( away_list, p, p ) == 1 ) ret = 1 ;
		break ;
	case PC_THROWN_WALL:
		if( cond_list_ck( thrown_wall_list, opp, p ) == 1 ) ret = 1 ;
		break ;
	case PC_IZUNA:
		if( cond_list_ck( izuna_list, opp, p ) == 1 ) ret = 1 ;
		break ;
	case PC_THROWN_AIR:
		if( cond_list_ck( thrown_air_list, opp, p ) == 1 ) ret = 1 ;
		break ;
	case PC_ATT_GRAB:
		if( cond_list_ck( att_grab_list, p, p ) == 1 ) ret = 1 ;
		break ;
	case PC_THROWN_EDGE:
		if( cond_list_ck( thrown_edge_list, opp, p ) == 1 ) ret = 1 ;
		break ;
	case PC_EIN_JUMP:
		if( cond_list_ck( ein_jump_list, p, p ) == 1 ) ret = 1 ;
		break ;
	}
	return ret ;
}

/* is a player's act and move in the list, for the character of who_chr? */
Uint8 cond_list_ck( MOVE_COND *list, PL_INFO *who_chr, PL_INFO *p )
{
	Uint8 ret ;

	ret = 0 ;
	while( list->move != MOVE_NONE ) {
		if( list->chr == CHR_ANY || who_chr->chr == list->chr ) {
			if( p->act == list->act && p->move == list->move ) {
				ret = 1 ;
				break ;
			}
		}
		list++ ;
	}
	return ret ;
}

/* the turn back to 0, or on to 0x8000 from within 30 degrees of it; 15 degrees at most (not used) */
Sint32 axis_turn_get( Sint32 way )
{
	Sint32 ang, a, d ;

	ang = way & 0xFFFF ;
	d = 0 ;
	if( ( way & 0xFFFF ) >= DEG( 210 ) && ang <= 0x10000 ) {
		d = 0x10000 - ang ;
		d &= 0xFFFF ;
		if( d > DEG( 15 ) ) d = DEG( 15 ) ;
	} else if( ang >= DEG( 150 ) && ang <= 0x8000 ) {
		d = 0x8000 - ang ;
		d &= 0xFFFF ;
		if( d > DEG( 15 ) ) d = DEG( 15 ) ;
	} else if( ang >= 0 && ang < DEG( 150 ) ) {
		a = ang & 0xFFFF ;
		if( a > DEG( 15 ) ) a = DEG( 15 ) ;
		d = -a ;
	} else if( ang >= 0x8000 && ang < DEG( 210 ) ) {
		d = ang - 0x8000 ;
		a = d & 0xFFFF ;
		if( a > DEG( 15 ) ) a = DEG( 15 ) ;
		d = -a ;
	}
	return d ;
}

/* a player turned toward the other by TURN_. TURN_HALF is for the moves named here alone, while they
   are under way; one that gets up turns by the view, for the way its move goes */
void pl_turn( Sint32 pl, Sint32 kind )
{
	PL_INFO *p = &pl_info[pl] ;
	Sint32 ang, d ;

	switch( kind ) {
	case TURN_HALF:
		if( p->act == ACT_OTHER && p->move >= MOVE_GETUP_TOP && p->move <= MOVE_GETUP_END && p->move_stat != MV_END ) {
			if( pl == 0 ) ang = p->ang - view_ang ;
			else ang = p->ang - view_ang - 0x8000 ;
			d = getup_ang[( p->move - MOVE_GETUP_TOP ) % MOVE_GETUP_WAYS] ;
			if( move_foot[pl] == -1 ) d = -d ;
			d += ang ;
			ang = ( ( 0x8000 - d ) & 0xFFFF ) - 0x8000 ;
			d = turn_limit( pl, TURN_MORE, ang ) ;
			PL_TURN( p, d ) ;
		} else if( p->act == ACT_OTHER && p->move >= MOVE_SIDE_STEP && p->move <= MOVE_SIDE_STEP_END && p->move_stat != MV_END ) {
			p->move_ang = p->dir ;
			ang_by_move[pl] = 1 ;
			pl_turn_add( pl, TURN_HALF ) ;
		} else if( p->act == ACT_JUMP && p->move == 0x3E && p->move_stat != MV_END ) {	/* what jump it is isn't known */
			p->move_ang = p->dir ;
			ang_by_move[pl] = 1 ;
			pl_turn_add( pl, TURN_SLOW ) ;
		}
		break ;
	default:
		pl_turn_add( pl, kind ) ;
		break ;
	}
}

/* ang, held to what the kind lets a player turn by; 0 when the other is behind */
Sint32 turn_limit( Sint32 pl, Sint32 kind, Sint32 ang )
{
	Sint32 ret, max ;

	ret = 0 ;
	if( ang >= -TURN_RANGE && ang <= TURN_RANGE ) {
		max = DEG( 6 ) ;
		switch( kind ) {
		case TURN_SLOW:
			max = DEG( 6 ) ;
			break ;
		case TURN_FAST:
			max = DEG( 12 ) ;
			break ;
		case TURN_HALF:
			max = ( move_frame[pl] - 8 ) * DEG_F( 0.5F ) ;
			if( max < 0 ) max = 0 ;
			break ;
		case TURN_MORE:
			max = ( move_frame[pl] - 8 ) * DEG_F( 1.0F ) ;
			if( max < 0 ) max = 0 ;
			else if( max > DEG( 15 ) ) max = DEG( 15 ) ;
			break ;
		}
		if( max < ang ) ret = max ;
		else if( -max > ang ) ret = -max ;
		else ret = ang ;
	}
	return ret ;
}

void pl_turn_add( Sint32 pl, Sint32 kind )
{
	PL_INFO *p = &pl_info[pl] ;
	Sint32 ang ;

	if( TURN_NEAR > pl_dist ) return ;
	ang = face_ang_get( pl, FACE_VIEW ) ;
	ang = turn_limit( pl, kind, ang ) ;
	PL_TURN( p, ang ) ;
}

/* an attack turned so that its foot points at the other as it hits: each frame until then takes its
   share of what is left, twice over, up to a quarter of the way round to the back. 1 when it does */
Uint8 att_turn( Sint32 pl )
{
	PL_INFO *p ;
	Sint32 ang, d ;
	Float turn, max ;
	Uint8 ret ;

	ret = 0 ;
	p = &pl_info[pl] ;
	if( pl_dist >= TURN_NEAR && ( p->act == ACT_ATT || p->act == ACT_AIR_ATT || p->act == ACT_THROW_TRY ) && opp_away_ck( pl ) == 0 ) {
		ang = face_ang_get( pl, FACE_FOOT ) ;
		if( ang >= -TURN_RANGE && ang <= TURN_RANGE ) {
			move_time_get( p->move, pl ) ;
			if( time_start >= move_frame[pl] && ( time_turn_end == 0 || time_turn_end > move_frame[pl] ) ) {
				if( time_turn_end == 0 || time_start < time_turn_end ) d = ang / ( time_start - move_frame[pl] + 1 ) ;
				else d = ang / ( time_turn_end - move_frame[pl] ) ;
				d *= 2.0F ;
				if( d / ang > 1 ) d = ang ;
				turn = d ;
				if( ang >= 0 ) {
					max = ( 0x8000 - ang ) * 0.25F ;
					if( turn > max ) d = max ;
				} else {
					max = ( -0x8000 - ang ) * 0.25F ;
					if( turn < max ) d = max ;
				}
				PL_TURN( p, d ) ;
				ret = 1 ;
			}
		}
	}
	return ret ;
}

/* the way a player's front is */
Sint32 pl_way_get( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Sint32 ang ;

	if( ang_by_move[pl] == 1 ) ang = p->move_ang ;
	else if( att_row[pl] < 2 ) {
		ang = p->ang ;
		if( pl_back_old[pl] == 1 ) ang += 0x8000 ;
	} else ang = p->ang ;
	return ang & 0xFFFF ;
}

/* the turn that would face the other (FACE_) */
Sint32 face_ang_get( Sint32 pl, Sint32 kind )
{
	PL_INFO *p = &pl_info[pl] ;
	PL_INFO *opp = &pl_info[pl ^ 1] ;
	Sint32 ang, turn ;
	Float r, x, z ;

	switch( kind ) {
	case FACE_VIEW: {
		ang = view_ang ;
		if( pl == 1 ) ang += 0x8000 ;
		break ;
	}
	case FACE_FOOT:
		r = foot_pos[pl].x ;
		if( move_foot[pl] == -1 ) r = -r ;
		x = p->x + r * fsca_sin( p->ang ) ;
		z = p->z + r * fsca_cos( p->ang ) ;
		ang = fatan2( -opp->z + z, opp->x - x ) ;
		break ;
	default:
		ang = view_ang ;
		if( pl == 1 ) ang += 0x8000 ;
	}
	turn = ang - pl_way_get( pl ) ;
	turn = ANG_SIGN( turn ) ;
	return turn ;
}

/* the other foot put in front as a move begins, the body turned round it */
void foot_swap( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Sint32 ang, low ;

	if( pl_back_old[pl] == 1 ) pl_side_old[pl] = 0 ;
	if( pl_side_old[pl] == 1 ) {
		low = p->crouch == 1 ;
		ang = chr_stance_ang[p->chr][low] * 2 - 0x8000 ;
		if( p->foot == 1 ) ang = -ang ;
		ang = ANG_SIGN( ang ) ;
		p->foot ^= 1 ;
		PL_TURN( p, ang ) ;
		joint_turn( pl, ang ) ;
		limb_turn( pl, -ang ) ;
	}
}

/* a player set to face the other at once */
void pl_face_set( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Sint32 ang ;

	if( pl_side_old[pl] == 1 ) p->foot ^= 1 ;
	ang = face_ang_get( pl, FACE_VIEW ) ;
	PL_TURN( p, ang ) ;
	joint_turn( pl, ang ) ;
	limb_turn( pl, -ang ) ;
}

/* what pl_back_ck found kept for the move that begins */
void side_old_save( Sint32 pl )
{
	pl_back_old[pl] = pl_back[pl] ;
	pl_side_old[pl] = pl_side_on[pl] ;
}

/* is player pl's back turned to the other, from the view? */
Uint8 pl_back_ck( Sint32 pl )
{
	PL_INFO *p ;
	Sint32 ang, kind ;
	Uint8 ret ;

	view_ang_set() ;
	p = &pl_info[pl] ;
	if( pl == 0 ) ang = p->dir - view_ang ;
	else ang = p->dir - view_ang + 0x8000 ;
	if( ryu_move_ck( pl ) == 1 || hurt_ck( pl ) == 1 ) kind = SIDE_WIDE ;
	else kind = SIDE_STANCE ;
	ret = side_ck( pl, ang, kind ) ;
	pl_back[pl] = back_now_get( pl ) ;
	pl_side_on[pl] = pl_side( pl ) ;
	att_info[pl ^ 1].opp_back = back_now_get( pl ) ;
	return ret ;
}

/* is player pl's back turned against the way the other's move goes? */
Uint8 pl_back_opp_ck( Sint32 pl, Sint32 kind )
{
	Sint32 opl = pl ^ 1 ;
	Sint32 ang ;

	ang = pl_info[pl].dir - pl_info[opl].move_ang + 0x8000 ;
	return side_ck( pl, ang, kind ) ;
}

/* the back, and the side, a player turned by ang from facing something shows it */
Uint8 side_ck( Sint32 pl, Sint32 ang, Sint32 kind )
{
	PL_INFO *p = &pl_info[pl] ;
	Uint8 back, side ;
	Sint32 stance, low ;

	back = 0 ;
	side = 0 ;
	switch( kind ) {
	case SIDE_STANCE: {
		if( p->foot == 1 ) ang = -ang ;
		ang &= 0xFFFF ;
		low = p->crouch == 1 ;
		stance = 0x4000 - chr_stance_ang[p->chr][low] ;
		stance &= 0xFFFF ;
		if( chr_back_ang[p->chr][0] >= ang ) {
			if( stance < ang ) side = 1 ;
		} else if( 0x10000 - chr_back_ang[p->chr][1] <= ang ) ;
		else {
			back = 1 ;
			if( stance + 0x8000 < ang ) side = 1 ;
		}
		break ;
	}
	case SIDE_NARROW:
		if( ( ( ang + DEG( 40 ) ) & 0xFFFF ) <= DEG( 40 ) * 2 ) ;
		else back = 1 ;
		break ;
	case SIDE_WIDE:
	default:
		if( ( ( ang + 0x4000 ) & 0xFFFF ) > 0x8000 ) back = 1 ;
		break ;
	}
	back_now[pl] = back ;
	side_now[pl] = side ;
	return back ;
}

/* what side_ck found last */
Uint8 back_now_get( Sint32 pl )
{
	return back_now[pl] ;
}

Uint8 pl_side( Sint32 pl )
{
	return side_now[pl] ;
}

/* turn player p's place round the other's */
static void pos_turn( PL_INFO *p, PL_INFO *opp, Sint32 ang )
{
	VECTOR pos, at ;
	Float x, z, s, c ;

	pos.x = p->x ;
	pos.y = p->y ;
	pos.z = p->z ;
	at.x = opp->x ;
	at.y = opp->y ;
	at.z = opp->z ;
	pos.x -= at.x ;
	pos.y -= at.y ;
	pos.z -= at.z ;
	x = pos.x ;
	z = pos.z ;
	s = fsca_sin( ang ) ;
	c = fsca_cos( ang ) ;
	pos.x = c * x + s * z ;
	pos.z = c * z - s * x ;
	pos.x += at.x ;
	pos.y += at.y ;
	pos.z += at.z ;
	p->x = pos.x ;
	p->y = pos.y ;
	p->z = pos.z ;
}

/* the one who is thrown put at the wall behind it, and the throw changed for the one that hits a
   wall, when the thrower has such a throw and the wall is near enough. Both turn with it */
void throw_wall_start( Sint32 pl, Float dist )
{
	PL_INFO *p, *opp ;
	THROW_WALL *wall ;
	Sint32 opl, ang ;
	Float x, z, r ;

	opl = pl ^ 1 ;
	p = &pl_info[pl] ;
	opp = &pl_info[opl] ;
	throw_over[opl] = 0 ;
	wall = throw_wall_tbl ;
	while( wall->move != MOVE_NONE ) {
		if( wall->chr == p->chr && wall->move == p->move ) {
			if( 0.0F == wall->near || !( dist > wall->near ) ) {
				if( 0.0F == wall->dist || wall_side[opl] == 0 ) break ;
			}
		}
		wall ++ ;
	}
	if( wall->move != MOVE_NONE ) {
		p->move = wall->move_wall ;
		opp->move = MOVE_THROWN( wall->move_wall ) ;
		if( 0.0F != wall->dist ) {
			x = opp->x - wall_pos[opl].x ;
			z = opp->z - wall_pos[opl].z ;
			r = _builtin_sqrtf( x * x + z * z ) ;
			x = x * wall->dist / r ;
			z = z * wall->dist / r ;
			if( throw_over_ck( opl ) == 1 ) throw_over[opl] = 1 ;
			else wall_pos_fit( opl, &wall_pos[opl].x, &wall_pos[opl].z ) ;
			x += wall_pos[opl].x - opp->x ;
			z += wall_pos[opl].z - opp->z ;
			p->x += x ;
			p->z += z ;
			opp->x += x ;
			opp->z += z ;
			ang = ( ( throw_wall_ang[opl] - opp->ang + 0x4000 ) & 0xFFFF ) - 0x8000 ;
			pos_turn( p, opp, ang ) ;
			PL_TURN( p, ang ) ;
			PL_TURN( opp, ang ) ;
			wall_on[opl] = 0 ;
			throw_wall_on[opl] = 1 ;
			wall_pushed[pl] = 1 ;
			wall_pushed[opl] = 1 ;
		}
		throw_wall[opl] = wall ;
	} else wall_on[opl] = 0 ;
}

/* how a player that a throw put at a wall is hit by it: 1 from behind */
Uint8 wall_hit_kind_set( Sint32 pl )
{
	PL_INFO *p ;
	Uint8 back ;

	back = 0 ;
	p = &pl_info[pl] ;
	if( throw_wall[pl] != NULL ) back = throw_wall[pl]->back ;
	if( back == 1 ) p->hit_kind = HIT_BACK ;
	else p->hit_kind = HIT_FRONT ;
	return back ;
}

/* player pl's throw, when it sends the other at a wall */
void throw_wall_set( Sint32 pl )
{
	Sint32 opl = pl ^ 1 ;
	Float dist ;

	wall_on[pl] = 0 ;
	wall_on[opl] = 0 ;
	throw_rim[pl] = 0 ;
	throw_rim[opl] = 0 ;
	if( throw_wall_ck( pl, TW_START ) == 1 ) ;
	else {
		dist = throw_wall_search( opl ) ;
		if( wall_on[opl] == 1 ) {
			if( throw_rim[opl] == 1 && pl_cond_ck( opl, PC_THROWN_WALL ) == 1 ) edge_over[opl] = EO_GOING ;
			else throw_wall_start( pl, dist ) ;
		}
	}
}

/* player pl put where its throw or hold takes the other */
void hold_pos_set( Sint32 pl, Uint8 dir )
{
	PL_INFO *p, *opp ;
	MD_THROW_REC *rec ;
	Sint32 opl, from, ang ;
	Float dist, x, z ;
	Uint8 no ;

	opl = pl ^ 1 ;
	p = &pl_info[pl] ;
	opp = &pl_info[opl] ;
	if( p->chr == GENFU && p->move == GENFU_TURN_THROW ) {
		opp->wall_touch = WT_NONE ;
		edge_over[opl] = EO_NONE ;
		over_pl = OVER_NONE ;
		edge_pos_pl = -1 ;
	}
	throw_over[opl] = 0 ;
	throw_over[pl] = 0 ;
	throw_wall_on[opl] = 0 ;
	throw_wall_on[pl] = 0 ;
	throw_wall_set( pl ) ;
	if( p->move_from == 0 ) from = pl ;
	else from = opl ;
	if( p->act == ACT_THROW ) rec = slot_get( from, MD_THROW ) ;
	else rec = slot_get( from, MD_HOLD ) ;
	no = move_attack( from ) ;
	dist = rec[no].dist ;
	ang = ( -opp->ang - hold_ang[dir] ) & 0xFFFF ;
	x = fsca_cos( ang ) * dist ;
	z = fsca_sin( ang ) * dist ;
	p->x = opp->x - x ;
	p->z = opp->z - z ;
}

/* what the attack of a move that begins is, for the other to guard or hold */
void move_att_set( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	MD_ATTACK_REC *att ;
	Uint8 no, kind ;

	if( p->act == ACT_THROW_TRY ) {
		p->att_height = throw_move_get( THROW_HEIGHT, pl ) ;
		p->att_side = 0 ;
	} else if( p->act == ACT_ATT || p->act == ACT_AIR_ATT ) {
		att = ATTACK_TBL( pl ) ;
		no = move_attack( pl ) ;
		kind = att[no].kind ;
		p->att_side = ATT_SIDE( kind ) ;
		p->att_height = kind % 4 ;
		p->hold_no = hold_no_get( pl ) ;
		att_landed[pl] = 0 ;
		if( pl_old[pl].act == ACT_ATT ) att_string[pl] = 1 ;
		else att_string[pl] = 0 ;
	}
	ang_by_move[pl] = 0 ;
}

/* a move of its own set for a player. One that begins with the back turned turns it round first */
void move_set( Uint16 move, Sint32 pl, Uint8 stat )
{
	PL_INFO *p = &pl_info[pl] ;

	if( pl_old[pl].move_stat != MV_END && att_row[pl] < 3 && pl_cond_ck( pl, PC_TURNED ) == 1 ) {
		if( pl_old[pl].act == ACT_JUMP && pl_old[pl].move == MOVE_TURNED_JUMP ) p->ang = pl_old[pl].dir & 0xFFFF ;
		else p->ang = ( pl_old[pl].ang + 0x8000 ) & 0xFFFF ;
	}
	p->move_stat = stat ;
	p->move = move ;
	p->move_next = MOVE_NONE ;
	p->move_from = 0 ;
	p->act = pl_act_get( pl ) ;
	p->move_new = 1 ;
	if( move_dist_ck( pl, 1 ) == 1 ) att_near[pl] = 1 ;
}

/* a reaction set, its own or one of the other's */
void fall_move_set( Uint16 move, Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;

	p->move = move ;
	p->move_next = MOVE_NONE ;
	if( move >= MOVE_OTHER_TOP ) p->move_from = 1 ;
	else p->move_from = 0 ;
	p->act = pl_react_act_get( pl ) ;
	if( react_fly_get( pl, move ) != FLY_NONE ) p->fly = FP_START ;
	else p->fly = 0 ;
	p->move_stat = MV_PLAY ;
	p->move_new = 1 ;
}

/* one of a player's own reactions set (not used) */
void react_move_set( Uint16 move, Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;

	p->move = move ;
	p->move_next = MOVE_NONE ;
	p->move_from = 0 ;
	p->act = pl_react_act_get( pl ) ;
	p->move_new = 1 ;
}

/* the end of a frame: what a move that has just begun needs, and both players kept for the next */
void pl_old_save( void )
{
	PL_INFO *p ;
	Sint32 i ;

	for( i = 0 ; i < PL_MAX ; i ++ ) {
		p = &pl_info[i] ;
		if( move_save[i] != p->move ) {
			move_att_set( i ) ;
			att_info_set( i ) ;
		}
		pl_old2[i] = pl_old[i] ;
		pl_old[i] = *p ;
		pl_air_set( i ) ;
		if( p->chr == GENFU && p->act == ACT_OTHER && p->move == GENFU_TAKE_OFF && hang_off[i] == 1 ) win_special[i] = 1 ;
	}
}

/* the record of the throw or hold a player is taken by. Its move is the one after the thrower's */
MD_THROW_REC *throw_rec_get( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	MD_THROW_REC *rec ;
	MD_MOVE_REC *move ;
	Sint32 from ;
	Uint8 slot, no ;

	if( p->move_new == 1 ) {
		if( p->move_from == 1 ) from = pl ^ 1 ;
		else from = pl ;
		if( p->act == ACT_THROWN ) rec = slot_get( from, MD_THROW ) ;
		else rec = slot_get( from, MD_HOLD ) ;
		move = MOVE_TBL( from ) ;
	} else {
		if( p->move_from == 1 ) slot = opp_slot[pl] ;
		else slot = p->slot ;
		if( p->act == ACT_THROWN ) rec = slot_data( slot, MD_THROW ) ;
		else rec = slot_data( slot, MD_HOLD ) ;
		move = slot_data( slot, MD_MOVE ) ;
	}
	no = move[p->move - 1].attack ;
	return &rec[no] ;
}

Uint8 throw_fall_hit_get( Sint32 pl )
{
	MD_THROW_REC *rec = throw_rec_get( pl ) ;

	return rec->fall_hit ;
}

/* can the fall that ends the throw a player is in be broken? */
Uint8 throw_fall_ck( Sint32 pl )
{
	MD_THROW_REC *rec = throw_rec_get( pl ) ;

	return rec->fall ;
}

Uint8 throw_edge_stay_get( Sint32 pl )
{
	MD_THROW_REC *rec = throw_rec_get( pl ) ;

	return rec->edge_stay ;
}

/* can the throw a player is in end at a wall? */
Uint8 throw_wall_get( Sint32 pl )
{
	MD_THROW_REC *rec = throw_rec_get( pl ) ;

	return rec->wall ;
}

/* the number of hits in a list of each hit's damage */
#define DAMAGE_LIST_COUNT( n, list ) \
	n = 0 ; \
	while( ( list )[n] != DAMAGE_END ) { \
		if( n > DAMAGE_LIST_MAX ) break ; \
		n ++ ; \
	}

/* the damage player pl is in for, before what multiplies it */
Uint8 damage_get( Sint32 pl )
{
	PL_INFO *p, *opp ;
	MD_ATTACK_REC *att ;
	MD_DOWN_ATT_REC *down ;
	MD_THROW_REC *rec ;
	Uint8 *list ;
	Sint32 opl ;
	Uint8 ret, no, n ;

	ret = 0 ;
	opl = pl ^ 1 ;
	p = &pl_info[pl] ;
	opp = &pl_info[opl] ;
	if( p->act == ACT_HIT || p->act == ACT_STUN || p->act == ACT_GUARD ) {
		if( damage_kind[pl] == DK_WALL ) {
			if( pl_old[pl].damage_kind == DK_THROWN && throw_over[pl] ) ;
			else if( wall_on[pl] == 1 && wall_side[pl] ) ret = wall_damage[pl] + 5 ;
			else ret = wall_damage[pl] + 10 ;
		} else if( damage_kind[pl] == DK_THROWN ) ret = 0 ;
		else if( damage_kind[pl] == DK_EDGE ) {
			Uint8 wall ;

			ret = wall_damage[pl] ;
			wall = edge_damage_get() ;
			if( ret >= p->life || ret + wall < p->life ) ret += wall ;
			else ret = p->life - 1 ;
		} else if( damage_kind[pl] == DK_HANG ) ret = wall_damage[pl] ;
		else if( opp->act != ACT_DOWN_ATT ) {
			no = att_no[opl] ;
			att = ATTACK_TBL( opl ) ;
			ret = att[no].damage ;
			if( att_no2[opl] != ATTACK_NONE ) {
				no = att_no2[opl] ;
				ret += att[no].damage ;
			}
		} else {
			no = att_no[opl] ;
			down = DOWN_ATT_TBL( opl ) ;
			list = down[no].damage ;
			DAMAGE_LIST_COUNT( n, list ) ;
			if( n > DAMAGE_LIST_MAX ) ;
			else {
				if( n > damage_no[pl] - 1 ) ret = list[damage_no[pl] - 1] ;
			}
		}
	} else if( p->act == ACT_DOWN_HIT ) {
		no = att_no[opl] ;
		down = DOWN_ATT_TBL( opl ) ;
		list = down[no].damage ;
		DAMAGE_LIST_COUNT( n, list ) ;
		if( n > DAMAGE_LIST_MAX ) ;
		else {
			if( n > damage_no[pl] - 1 ) ret = list[damage_no[pl] - 1] ;
		}
	} else if( p->act == ACT_THROWN || p->act == ACT_HELD ) {
		rec = throw_rec_get( pl ) ;
		list = rec->damage ;
		DAMAGE_LIST_COUNT( n, list ) ;
		if( n <= DAMAGE_LIST_MAX ) {
			if( n > damage_no[pl] - 1 ) ret = list[damage_no[pl] - 1] ;
		}
	}
	return ret ;
}

/* the damage of a move of ACT_OTHER (not used) */
Uint8 other_damage_get( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	MD_MOVE_REC *move ;
	MD_DAMAGE_REC *tbl ;
	Uint8 *list ;
	Uint8 ret, no, n ;

	ret = 0 ;
	if( p->act == ACT_OTHER ) {
		tbl = slot_get( pl, MD_DAMAGE ) ;
		move = MOVE_TBL( pl ) ;
		no = move[p->move].attack ;
		list = tbl[no].list ;
		DAMAGE_LIST_COUNT( n, list ) ;
		if( n <= DAMAGE_LIST_MAX ) {
			if( n > damage_no[pl] - 1 ) ret = list[damage_no[pl] - 1] ;
		}
	}
	return ret ;
}

/* the damage of player pl's last attack */
Uint16 att_damage_get( Sint32 pl )
{
	MD_ATTACK_REC *att ;
	Uint16 damage ;
	Uint8 no ;

	no = att_no[pl] ;
	att = ATTACK_TBL( pl ) ;
	damage = att[no].damage ;
	if( att_no2[pl] != ATTACK_NONE ) {
		no = att_no2[pl] ;
		damage = damage + att[no].damage ;
	}
	return damage ;
}

/* the move that follows the attack being played once it has hit */
Uint16 att_next_get( Sint32 pl )
{
	MD_ATTACK_REC *att ;
	Uint8 no ;

	att = ATTACK_TBL( pl ) ;
	no = move_attack( pl ) ;
	return att[no].next ;
}

/* which of two attacks that meet wins (ATT_WIN_) */
Uint8 att_rank_ck( void )
{
	MD_ATTACK_REC *att ;
	Uint8 no, rank0, rank1, ret ;

	att = ATTACK_TBL( 0 ) ;
	no = move_attack( 0 ) ;
	rank0 = att[no].rank ;
	att = ATTACK_TBL( 1 ) ;
	no = move_attack( 1 ) ;
	rank1 = att[no].rank ;
	ret = ATT_WIN_SECOND ;
	if( rank0 == rank1 ) ret = ATT_WIN_SAME ;
	else if( rank0 > rank1 ) ret = ATT_WIN_FIRST ;
	return ret ;
}

/* the frames of an attack put where the rest reads them: the first four of its times */
void hold_time_get( Uint16 move, Uint8 pl )
{
	MD_TIME_REC *rec ;

	rec = slot_get( pl, MD_TIME ) ;
	time_start = rec[move].start ;
	time_active = rec[move].active ;
	time_recover = rec[move].recover ;
	time_mix = rec[move].mix ;
}

/* the record of a reaction, or of one of the other's moves; the shared ones have a table */
MOVE_ACT *move_act_get( Sint32 pl, Sint32 from, Uint16 move )
{
	MOVE_ACT *rec ;
	Uint16 no ;

	if( move >= MOVE_REACT_TOP && move < MOVE_OTHER_TOP ) {
		no = move - MOVE_REACT_TOP ;
		rec = &move_act_tbl[no] ;
	} else {
		no = move ;
		if( move >= MOVE_OTHER_TOP ) no -= MOVE_OTHER_TOP - MOVE_REACT_TOP ;
		rec = slot_get( from, MD_REACT ) ;
		rec += no ;
	}
	return rec ;
}

/* how a player is thrown up by the reaction it plays, FLY_NONE for not (not used) */
Uint8 pl_fly_get( Sint32 pl )
{
	MOVE_ACT *rec ;
	Sint32 from ;

	from = pl ;
	if( pl_info[from].move_from == 1 ) from ^= 1 ;
	rec = move_act_get( pl, from, pl_info[pl].move ) ;
	return rec->fly ;
}

/* how a player is thrown up by a reaction, by number */
Uint8 react_fly_get( Sint32 pl, Uint16 move )
{
	MOVE_ACT *rec ;
	Sint32 from ;

	from = pl ;
	if( move >= MOVE_OTHER_TOP ) from ^= 1 ;
	rec = move_act_get( pl, from, move ) ;
	return rec->fly ;
}

/* does what the other does find player pl's back? */
Sint32 hit_back_ck( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;

	if( p->act == ACT_STAND && pl_air_ck( pl ) == 0 ) return pl_back_opp_ck( pl, SIDE_STANCE ) ;
	else return pl_back_opp_ck( pl, SIDE_WIDE ) ;
}

/* is player pl's back turned to where the other stands? */
Sint32 view_back_ck( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Sint32 ang ;

	if( pl == 0 ) ang = p->dir - view_ang ;
	else ang = p->dir - view_ang - 0x8000 ;
	return side_ck( pl, ang, SIDE_WIDE ) ;
}

/* the player shows the view its other side */
#define MOTION_SIDE( p, pl )	( ( ( pl ) == 0 ) ^ ( cam_side_now == 0 ) ^ ( ( p )->foot == 0 ) ^ ( pl_side_old[pl] == 0 ) )

/* the motion of the move being played */
Uint16 motion_get( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	MD_MOVE_REC *rec ;
	MOVE_ACT *act ;
	Sint32 from ;
	Uint16 motion ;

	from = pl ;
	if( p->move_from == 1 ) from = from ^ 1 ;
	if( react_now_ck( pl ) == 1 ) {
		act = move_act_get( pl, from, p->move ) ;
		motion = act->motion ;
	} else {
		if( p->act == ACT_ATT && ( p->move == MOVE_GETUP_ATT || p->move == MOVE_GETUP_ATT_LOW ) ) {
			if( pl_old[pl].act == ACT_OTHER && pl_old[pl].move <= MOVE_GETUP_TOP && pl_old[pl].move >= MOVE_GETUP_END ) {
				/* never so: the two ends are the wrong way round. The move's own motion is set over it below */
				if( p->move == MOVE_GETUP_ATT ) motion = pl_old[pl].motion ;
				else motion = pl_old[pl].motion + p->foot ;
			}
		}
		rec = MOVE_TBL( from ) ;
		motion = rec[p->move].motion ;
		if( p->act == ACT_HOLD && p->move == MOVE_HOLD_PAIR ) {
			if( MOTION_SIDE( p, pl ) ) motion ++ ;
		} else if( p->act == ACT_HOLD && p->move == MOVE_HOLD_PAIR2 ) {
			if( MOTION_SIDE( p, pl ) ) motion -- ;
		}
	}
	return motion ;
}

/* all six of a move's times: hold_time_get's, the wall's and the end of its turning */
void move_time_get( Uint16 move, Uint8 pl )
{
	MD_TIME_REC *rec ;

	rec = slot_get( pl, MD_TIME ) ;
	time_start = rec[move].start ;
	time_active = rec[move].active ;
	time_recover = rec[move].recover ;
	time_mix = rec[move].mix ;
	time_wall = rec[move].wall ;
	time_turn_end = rec[move].turn_end ;
}

/* does the move leave a player standing or crouching? */
Uint8 pose_stand_ck( Sint32 pl )
{
	Uint8 pose, ret ;

	ret = 0 ;
	pose = move_pose_get( pl ) ;
	if( pose_tbl[pose].kind == 0 ) {
		if( pose_tbl[pose].move == MOVE_STAND || pose_tbl[pose].move == MOVE_CROUCH ) ret = 1 ;
	}
	return ret ;
}

/* does a reaction leave it lying? */
Sint32 react_fall_ck( Sint32 pl, Uint16 move )
{
	MOVE_ACT *rec ;
	Sint32 from, ret ;

	ret = 0 ;
	from = pl ;
	if( move >= MOVE_OTHER_TOP ) from ^= 1 ;
	rec = move_act_get( pl, from, move ) ;
	if( rec->pose == POSE_LIE || rec->pose == POSE_LIE_FACE ) ret = 1 ;
	else if( pose_tbl[rec->pose].kind == 1 ) ret = 1 ;
	return ret ;
}

/* the roll that breaks a fall, to the side the lever was held to */
void ukemi_set( Uint8 pl, PL_INFO *p )
{
	Uint16 move ;

	p->view_side = view_side_get( pl ) ;
	move = getup_move_get( pl, p->ukemi & 0x7F ) ;
	move_set( move, pl, MV_PLAY ) ;
}

/* is a throw GENFU's that turns the other round? */
Uint8 throw_turn_ck( PL_INFO *p )
{
	Uint8 ret ;

	ret = 0 ;
	switch( p->chr ) {
	case GENFU:
		if( p->move == GENFU_TURN_THROW ) ret = 1 ;
		break ;
	}
	return ret ;
}

/* how good a counter a hold was, by how long the player waited in it (COUNTER_): 0 for none,
   3 when it had waited too long for one */
Uint8 hold_counter_get( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Sint32 frame ;
	Uint8 ret ;

	frame = move_frame[pl] ;
	if( p->act == ACT_HOLD ) {
		move_time_get( p->move, pl ) ;
		frame -= time_start ;
	}
	if( pl_old[pl].act != ACT_HOLD || pl_old[pl].move < MOVE_HOLD_HIGH || pl_old[pl].move > MOVE_HOLD_LOW2 ) ret = 0 ;
	else if( frame <= 3 ) ret = COUNTER_HIGH ;
	else if( frame <= 10 ) ret = COUNTER_PLAIN ;
	else ret = 3 ;	/* too late to be either */
	return ret ;
}

/* is player pl's throw a counter: COUNTER_HIGH if the other holds or changes over, COUNTER_PLAIN if it reaches for one as well */
Uint8 throw_counter_get( Sint32 pl )
{
	PL_INFO *opp ;
	Uint8 ret ;

	ret = 0 ;
	opp = &pl_info[pl ^ 1] ;
	if( opp->act == ACT_HOLD && ( opp->part == PT_START || opp->part == PT_HIT ) ) ret = COUNTER_HIGH ;
	else if( opp->act == ACT_THROW_TRY && ( opp->part == PT_START || opp->part == PT_HIT ) ) ret = COUNTER_PLAIN ;
	else if( opp->act == ACT_OTHER && ( opp->move == MOVE_TAG_CHANGE || opp->move == MOVE_TAG_CHANGE2 ) ) ret = COUNTER_HIGH ;
	else if( opp->act == ACT_OTHER && opp->move == MOVE_TAG_IN ) ret = COUNTER_HIGH ;
	return ret ;
}

/* is the other close enough for more from the attack being played (kind 0: as it hits, 1: as it
   begins)? */
Uint8 move_dist_ck( Sint32 pl, Uint8 kind )
{
	PL_INFO *p ;
	NEAR_MOVE *list, *m ;
	Sint32 opl ;
	Uint8 i, ret ;
	Float dist ;

	opl = pl ^ 1 ;
	ret = 0 ;
	p = &pl_info[pl] ;
	list = near_move[p->chr] ;
	i = 0 ;
	if( p->act == ACT_AIR_ATT || p->act == ACT_ATT || p->act == ACT_DOWN_ATT ) {
		for( m = list ; m[i].move != MOVE_NONE ; i ++ ) {
			if( i > 20 ) break ;
			if( p->move == m[i].move ) {
				view_back_ck( opl ) ;
				if( kind ) dist = m[i].start ;
				else dist = m[i].hit ;
				if( !( pl_dist > dist ) ) ret = 1 ;
			}
		}
	}
	return ret ;
}

/* the attack's height in the columns of a hold's row, two for each */
#define CLASS_HIGH		0
#define CLASS_MID		1
#define CLASS_LOW		2

/* does the hold player pl is in take attacks of the class (HOLD_)? */
Uint8 hold_class_ck( Uint16 hold, Sint32 pl )
{
	Sint32 opl ;
	Uint8 kind, height, ret ;

	ret = 0 ;
	opl = pl ^ 1 ;
	kind = move_att_kind( opl ) ;
	switch( kind ) {
	case ATT_MID:
	case ATT_MID + ATT_SIDE1:
	case ATT_MID + ATT_SIDE2:
		height = CLASS_MID ;
		break ;
	case ATT_LOW:
	case ATT_LOW + ATT_SIDE1:
	case ATT_LOW + ATT_SIDE2:
		height = CLASS_LOW ;
		break ;
	default:
		height = CLASS_HIGH ;
		break ;
	}
	if( hold >= HOLD_ALL_0 ) {
		switch( height ) {
		case CLASS_HIGH:
			if( hold_move_get( HOLD_HIGH, pl ) != MOVE_NONE ) ret = 1 ;
			break ;
		case CLASS_MID:
			if( hold_move_get( HOLD_MID, pl ) != MOVE_NONE ) ret = 1 ;
			break ;
		case CLASS_LOW:
			if( hold_move_get( HOLD_LOW, pl ) != MOVE_NONE ) ret = 1 ;
			break ;
		}
	} else if( hold < HOLD_ALL_0 ) {
		switch( height ) {
		case CLASS_HIGH:
			if( hold_move_get( HOLD_HIGH2, pl ) != MOVE_NONE ) ret = 1 ;
			break ;
		case CLASS_MID:
			if( hold_move_get( HOLD_MID2, pl ) != MOVE_NONE ) ret = 1 ;
			break ;
		case CLASS_LOW:
			if( hold_move_get( HOLD_LOW2, pl ) != MOVE_NONE ) ret = 1 ;
			break ;
		}
	}
	return ret ;
}

/* does the other throw player pl from behind? In the moves of ryu_move_ck it faces the other way */
Uint8 throw_back_get( Sint32 pl )
{
	Uint8 ret ;

	ret = 0 ;
	if( hurt_ck( pl ) == 1 ) ret = pl_back_opp_ck( pl, SIDE_WIDE ) ;
	else if( ryu_move_ck( pl ) == 0 ) ret = pl_back_opp_ck( pl, SIDE_STANCE ) ;
	else if( pl_back_opp_ck( pl, SIDE_WIDE ) == 0 ) ret = 1 ;
	return ret ;
}

/* is the move asked for a hold? */
Uint8 next_hold_ck( Sint32 pl )
{
	return move_act( pl_info[pl].move_next, pl ) == ACT_HOLD ;
}

#define JUMP_EDGE_TIME		9		/* a jump's first and last frames, which don't count as in the air */

/* whether a player is in the air, for pl_air_ck */
void pl_air_set( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Sint32 air, count ;

	air = 0 ;
	count = 0 ;
	if( p->fall == FALL_AIR ) air = 1 ;
	else if( p->head_down == 1 ) air = 1 ;
	else if( p->act == ACT_HIT ) {
		if( ground_hit[pl][0] == 1 ) ;
		else if( p->fall == FALL_FLY ) air = 1 ;
		else if( slot_fly_get( pl ) != FLY_NONE ) air = 1 ;
	} else {
		if( p->fall == FALL_FLY ) air = 1 ;
		else if( p->act == ACT_JUMP || p->act == ACT_AIR_ATT ) {
			if( p->jump_part == JP_UP || p->jump_part == JP_DOWN ) air = 1 ;
		} else if( p->act == ACT_DOWN_ATT ) {
			if( p->jump_part == JP_UP || p->jump_part == JP_DOWN ) air = 1 ;
		}
		if( air == 1 ) count = 1 ;
	}
	if( count == 1 ) {
		air_frame[pl] ++ ;
		if( air_frame[pl] <= JUMP_EDGE_TIME ) air = 0 ;
		else if( p->act == ACT_JUMP && ( p->move == MOVE_JUMP_FRONT || p->move == MOVE_JUMP || p->move == MOVE_TURNED_JUMP || p->move == MOVE_JUMP_BACK )
		 && jump_time_get( pl ) - JUMP_EDGE_TIME < air_frame[pl] ) air = 0 ;
	} else air_frame[pl] = 0 ;
	pl_air[pl] = air ;
}

Sint32 pl_air_ck( Sint32 pl )
{
	return pl_air[pl] ;
}

/* the move of the hold player pl is in once it takes an attack of the class, MOVE_NONE for none */
Uint16 hold_move_get( Uint16 hold, Sint32 pl )
{
	Uint16 *tbl ;
	Sint32 no ;

	if( hold == HOLD_NONE ) return MOVE_NONE ;
	no = move_attack( pl ) ;
	tbl = slot_get( pl, MD_HOLD_MOVE ) ;
	tbl += no * HOLD_ROW + hold ;
	return *tbl ;
}

/* a word of the record of the throw player pl reaches with: its move for a THROW_ kind */
Uint16 throw_move_get( Uint16 kind, Sint32 pl )
{
	Uint16 *tbl ;
	Sint32 no ;

	if( kind == MOVE_NONE ) return MOVE_NONE ;
	no = move_attack( pl ) ;
	tbl = slot_get( pl, MD_THROW_MOVE ) ;
	tbl += no * THROW_ROW + kind ;
	return *tbl ;
}

/* how the other lies, from player pl (DIR_) */
Uint8 throw_dir_get( Sint32 pl )
{
	Sint32 opl = pl ^ 1 ;
	PL_INFO *p = &pl_info[pl] ;
	PL_INFO *opp = &pl_info[opl] ;
	Sint32 ang ;
	Uint8 dir ;

	ang = ( p->dir - opp->dir ) & 0xFFFF ;
	if( ang > DEG( 45 ) && ang < DEG( 135 ) ) dir = DIR_LEFT ;
	else if( ang >= DEG( 135 ) && ang <= DEG( 225 ) ) dir = DIR_FEET ;
	else if( ang > DEG( 225 ) && ang < DEG( 315 ) ) dir = DIR_RIGHT ;
	else dir = DIR_HEAD ;
	if( opp->face_down == 1 ) {
		if( dir < DIR_LEFT ) dir ^= 1 ;
		dir += DIR_FACE ;
	}
	return dir ;
}

/* how player pl itself lies, against the view's line (DIR_, never with DIR_FACE) */
Uint8 view_side_get( Sint32 pl )
{
	Sint32 opl = pl ^ 1 ;
	PL_INFO *p = &pl_info[pl] ;
	Sint32 ang ;
	Uint8 dir ;

	if( opl == 0 ) ang = view_ang ;
	else ang = ( view_ang + 0x8000 ) & 0xFFFF ;
	ang = ( ang - p->ang ) & 0xFFFF ;
	if( ang > DEG( 50 ) && ang < DEG( 130 ) ) dir = DIR_LEFT ;
	else if( ang >= DEG( 130 ) && ang <= DEG( 230 ) ) dir = DIR_FEET ;
	else if( ang > DEG( 230 ) && ang < DEG( 310 ) ) dir = DIR_RIGHT ;
	else dir = DIR_HEAD ;
	if( p->face_down == 1 ) {
		if( dir < DIR_LEFT ) dir ^= 1 ;
	}
	return dir ;
}

/* a player with no life left goes down as it stands */
void pose_next_set( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;

	if( p->act == ACT_STAND && ( p->move == MOVE_STAND || p->move == MOVE_GUARD ) && !p->life ) p->move_next = MOVE_COLLAPSE ;
	else p->move_next = MOVE_NONE ;
	p->guard = 0 ;
	p->unk_59 = 0 ;
}

/* the foot in front once a player's attack is caught */
Sint8 foot_get( Sint32 pl )
{
	Sint8 foot ;

	foot = att_limb_get( pl ) ;
	if( foot == LIMB_BOTH ) {
		foot = pl_info[pl].foot ;
		if( view_back_ck( pl ) == 1 ) foot ^= 1 ;
	} else if( move_foot[pl] != 1 ) foot ^= 1 ;
	switch( att_hold_get( move_attack( pl ), pl ) ) {
	case HOLD_HIGH2:
	case HOLD_MID2:
	case HOLD_LOW2:
		foot ^= 1 ;
		break ;
	default:
		break ;
	}
	if( pl_cond_ck( pl, PC_FOOT ) == 1 ) foot ^= 1 ;
	return foot ;
}

/* the side of the body the attack is made with (LIMB_), from its parts, the outermost first */
Uint8 att_limb_get( Sint32 pl )
{
	Uint8 ret ;

	switch( att_hold_get( move_attack( pl ), pl ) ) {
	case HOLD_HIGH:
	case HOLD_MID:
	case HOLD_LOW:
		ret = part_side_get( pl, BONE_HAND, BONE_HAND2 ) ;
		if( ret == LIMB_BOTH ) ret = part_side_get( pl, BONE_FOREARM, BONE_FOREARM2 ) ;
		if( ret == LIMB_BOTH ) ret = part_side_get( pl, BONE_ARM, BONE_ARM2 ) ;
		break ;
	case HOLD_HIGH2:
	case HOLD_MID2:
	case HOLD_LOW2:
		ret = part_side_get( pl, BONE_FOOT, BONE_FOOT2 ) ;
		if( ret == LIMB_BOTH ) ret = part_side_get( pl, BONE_SHIN, BONE_SHIN2 ) ;
		if( ret == LIMB_BOTH ) ret = part_side_get( pl, BONE_THIGH, BONE_THIGH2 ) ;
		break ;
	default:
		ret = LIMB_BOTH ;
		break ;
	}
	return ret ;
}

/* which of two bones the attack has a shape on: LIMB_0 the first, LIMB_1 the second */
Uint8 part_side_get( Sint32 pl, Sint32 left, Sint32 right )
{
	Uint8 type0, type1 ;
	Sint32 ret ;

	type0 = att_part[pl][left].type ;
	type1 = att_part[pl][right].type ;
	ret = type0 != 0 && type1 == 0 ? LIMB_0 : type0 == 0 && type1 != 0 ? LIMB_1 : LIMB_BOTH ;
	return ret ;
}

/* the moves that go round or over an attack, and KASUMI's own two */
#define AWAY_MOVE_CK( p )	( ( p )->act == ACT_OTHER \
	&& ( ( ( p )->move >= MOVE_AWAY_TOP && ( p )->move <= MOVE_AWAY_END ) \
	 || ( ( p )->chr == KASUMI && ( ( p )->move == KASUMI_AWAY || ( p )->move == KASUMI_AWAY2 ) ) ) )

/* is the other of player pl in a move that goes round or over it (AWAY_MOVE_CK)? */
Uint8 opp_away_ck( Sint32 pl )
{
	PL_INFO *opp = &pl_info[pl ^ 1] ;
	Uint8 ret ;

	ret = 0 ;
	if( AWAY_MOVE_CK( opp ) ) ret = 1 ;
	return ret ;
}

/* is player p in such a move? */
Uint8 away_ck( PL_INFO *p )
{
	Uint8 ret ;

	ret = 0 ;
	if( AWAY_MOVE_CK( p ) ) ret = 1 ;
	return ret ;
}

/* hold_take_kind_get: how the attack finds one who holds */
#define TAKE_NONE		0		/* it doesn't hold */
#define TAKE_FRONT		1
#define TAKE_BACK		2		/* from behind: the hold takes nothing */

/* the move of the hold player pl is in against the attack that comes, MOVE_NONE when it takes none */
Uint16 hold_take_get( Sint32 pl )
{
	PL_INFO *p, *opp ;
	Sint32 opl, back, kind ;

	opl = pl ^ 1 ;
	p = &pl_info[pl] ;
	opp = &pl_info[opl] ;
	if( p->act != ACT_HOLD ) kind = TAKE_NONE ;
	else {
		if( ( opp->act == ACT_ATT || opp->act == ACT_AIR_ATT ) && opp->hold_ok == 1 ) {
			back = hit_back_ck( pl ) ;
			if( back == 1 && pl_cond_ck( opl, PC_TURN ) == 0 ) kind = TAKE_BACK ;
			else kind = TAKE_FRONT ;
		}
	}
	return hold_take_kind_get( pl, kind ) ;
}

/* the move of the hold player pl is in against the attack that comes, by how that finds it (TAKE_) */
Uint16 hold_take_kind_get( Sint32 pl, Sint32 kind )
{
	Sint32 opl ;
	PL_INFO *opp ;
	MD_ATTACK_REC *att ;
	Uint16 ret, hold ;
	Uint8 no ;

	ret = MOVE_NONE ;
	opl = pl ^ 1 ;
	opp = &pl_info[opl] ;
	att = ATTACK_TBL( opl ) ;
	if( kind == TAKE_FRONT ) {
		if( ( opp->act == ACT_ATT || opp->act == ACT_AIR_ATT ) && opp->hold_ok == 1 ) {
			no = move_attack( opl ) ;
			hold = att[no].hold ;
			if( hold < HOLD_ALL_1 ) ret = hold_move_get( hold, pl ) ;
			else if( hold != MOVE_NONE ) {
				if( hold_class_ck( hold, pl ) == 1 ) ret = hold ;
			}
			if( ret == MOVE_NONE && att_second_get( opl ) != ATTACK_NONE ) {
				no = att_second_get( opl ) ;
				hold = att[no].hold ;
				if( hold < HOLD_ALL_1 ) {
					ret = hold_move_get( hold, pl ) ;
					opp->move ++ ;
				} else if( hold != MOVE_NONE ) ret = hold ;
			}
		}
	} else if( kind == TAKE_BACK ) ;
	return ret ;
}

/* the reaction that ends a stun: by whether it was hit from behind, the hold for the attack and
   whether that came from the side */
Uint16 stun_end_get( Sint32 pl, Sint32 kind )
{
	Sint32 opl = pl ^ 1 ;
	PL_INFO *opp = &pl_info[opl] ;
	Sint32 back, side, hold ;
	Uint16 move ;

	if( BACK_CK( pl_old3[pl].hit_kind ) ) back = 1 ;
	else back = 0 ;
	hold = opp->hold_no ;
	if( opp->att_side == 0 ) side = 0 ;
	else side = 1 ;
	if( pl_old3[pl].hit_kind == HIT_AIR || pl_old3[pl].hit_kind == HIT_AIR_BACK ) move = pl_old3[pl].move ;
	else if( hold < HOLD_ROW ) {
		switch( kind ) {
		case STUN_END_FALL:
			move = stun_fall_move[back][hold][side] ;
			break ;
		case STUN_END_REACT:
			move = stun_react_move[back][hold][side] ;
			break ;
		case STUN_END_EDGE:
			move = stun_edge_move[back][hold][side] ;
			break ;
		default:
			/* the same for every attack */
			if( back == 0 ) move = MOVE_STUN_END ;
			else move = MOVE_STUN_END_BACK ;
			break ;
		}
	} else move = pl_old3[pl].move ;
	return move ;
}

/* a hold against the attack that has come: 1 when it takes it */
Uint8 hold_hit_ck( Sint32 pl )
{
	Sint32 opl ;
	PL_INFO *p, *opp ;
	Uint16 hold ;
	Uint8 ret ;

	ret = 0 ;
	opl = pl ^ 1 ;
	p = &pl_info[pl] ;
	opp = &pl_info[opl] ;
	if( p->act == ACT_HOLD && ( opp->act == ACT_ATT || opp->act == ACT_AIR_ATT ) && opp->hold_ok == 1
	 && ( p->att_hit == 1 || ( p->part == PT_HIT && opp->att_hit == 1 ) ) ) {
		hold = hold_take_get( pl ) ;
		if( hold < HOLD_ALL_1 && pl_cond_ck( opl, PC_ATT_GRAB ) == 1 && !( p->move >= MOVE_HOLD_HIGH && p->move <= MOVE_HOLD_LOW2 ) ) {
			if( hold_odd_ck( hold ) == 1 ) hold = HOLD_ALL_1 ;
			else hold = HOLD_ALL_0 ;
		}
		/* KASUMI goes round it by a move of her own; 0x6B, next to MOVE_HOLD_TOP, isn't known better */
		if( hold >= HOLD_ALL_1 && hold != MOVE_NONE && p->chr == KASUMI && ( p->move == MOVE_HOLD_TOP || p->move == 0x6B ) ) hold = HOLD_ALONE | KASUMI_AWAY ;
		if( hold < HOLD_ALL_1 ) {
			hold_hit_set( hold, pl ) ;
			ret = 1 ;
		} else if( hold != MOVE_NONE ) {
			if( hold_class_ck( hold, pl ) == 1 ) {
				move_set( hold_away_move[hold - HOLD_ALL_1], pl, MV_PLAY ) ;
				p->ang = ( opp->move_ang + 0x8000 ) & 0xFFFF ;
				ret = 1 ;
			}
		}
	}
	return ret ;
}

/* an attack that has reached the other: 1 when it had */
Uint8 att_hit_ck( Sint32 pl )
{
	Sint32 opl = pl ^ 1 ;
	PL_INFO *p = &pl_info[pl] ;
	Uint8 ret ;

	ret = 0 ;
	if( ( p->act == ACT_ATT || p->act == ACT_AIR_ATT ) && p->att_hit == 1 ) {
		if( hit_ck( opl ) == 1 ) hit_put( opl ) ;
		ret = 1 ;
	}
	return ret ;
}

/* an attack on one who is down that has reached it: 1 when it had */
Uint8 air_hit_ck( Sint32 pl )
{
	Sint32 opl = pl ^ 1 ;
	PL_INFO *p = &pl_info[pl] ;
	PL_INFO *opp = &pl_info[opl] ;
	Uint8 ret ;

	ret = 0 ;
	if( p->act == ACT_DOWN_ATT && p->att_hit == 1 ) {
		if( opp->act == ACT_HIT || opp->act == ACT_THROWN || opp->act == ACT_HELD || opp->act == ACT_DOWN
		 || ( opp->act == ACT_OTHER && opp->move >= MOVE_GETUP_TOP && opp->move <= MOVE_GETUP_END && ( opp->move < MOVE_GETUP_BACK || opp->move > MOVE_GETUP_DOWN - 1 ) )
		 || ( opp->act == ACT_ATT && getup_move[opl] == 1 ) ) {
			down_hit_set( pl ) ;
			ret = 1 ;
		}
	}
	return ret ;
}

/* the hold class of the attack being played; one of a whole side is of its height's */
Uint8 hold_no_get( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Uint16 hold ;

	hold = att_hold_get( move_attack( pl ), pl ) ;
	if( hold == MOVE_NONE ) ;
	else if( hold >= HOLD_ALL_0 ) {
		switch( p->att_height ) {
		case ATT_MID:
			hold = HOLD_MID ;
			break ;
		case ATT_LOW:
			hold = HOLD_LOW ;
			break ;
		default:
			hold = HOLD_HIGH ;
			break ;
		}
	} else if( hold >= HOLD_ALL_1 ) {
		switch( p->att_height ) {
		case ATT_MID:
			hold = HOLD_MID2 ;
			break ;
		case ATT_LOW:
			hold = HOLD_LOW2 ;
			break ;
		default:
			hold = HOLD_HIGH2 ;
			break ;
		}
	}
	return hold ;
}

/* what the attack of pl does to one it puts in act: damage_get as if it had landed */
void info_damage_set( Sint32 pl, Uint8 act )
{
	Sint32 opl = pl ^ 1 ;
	PL_INFO *opp = &pl_info[opl] ;
	Uint8 act_keep, damage_no_keep, att_no_keep, att_no2_keep ;

	act_keep = opp->act ;
	damage_no_keep = damage_no[opl] ;
	att_no_keep = att_no[pl] ;
	att_no2_keep = att_no2[pl] ;
	opp->act = act ;
	damage_no[opl] = 1 ;
	att_no[pl] = move_attack( pl ) ;
	att_no2[pl] = ATTACK_NONE ;
	att_info[pl].damage = damage_get( opl ) ;
	opp->act = act_keep ;
	damage_no[opl] = damage_no_keep ;
	att_no[pl] = att_no_keep ;
	att_no2[pl] = att_no2_keep ;
}

/* does the move leave the player in a pose the lever picks? */
void info_lever_set( Sint32 pl )
{
	Uint8 pose ;

	pose = move_pose_get( pl ) ;
	if( pose == POSE_LEVER ) att_info[pl].lever_end = 1 ;
	else att_info[pl].lever_end = 0 ;
}

/* is a hold one for the odd classes of attack? */
Uint8 hold_odd_ck( Uint16 hold )
{
	Uint8 ret ;

	ret = 0 ;
	if( hold == MOVE_NONE ) ;
	else if( hold >= HOLD_ALL_0 ) ;
	else if( hold >= HOLD_ALL_1 ) ret = 1 ;
	else {
		switch( hold ) {
		case HOLD_HIGH2:
		case HOLD_MID2:
		case HOLD_LOW2:
			ret = 1 ;
			break ;
		}
	}
	return ret ;
}

/* info_att_set's bits: REACT_BITS of each reaction, from HIT_FRONT in the top two to HIT_AIR_BACK. The character's own
   is a guard, so its place shows how the attack can be guarded */
#define REACTS_NO_GUARD	0x554005	/* misses one in a crouch, and can't be guarded */
#define REACTS_HIGH		0x594005	/* misses one in a crouch */
#define REACTS_MID		0x595555	/* guarded standing */
#define REACTS_LOW		0x555655	/* guarded in a crouch */

/* the training mode's info of an attack, by the reactions it has */
void info_att_set( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	MD_ATTACK_REC *att, *rec ;
	Uint16 *react ;
	Sint32 i ;
	Uint32 bits ;
	Uint8 no ;

	att = ATTACK_TBL( pl ) ;
	no = move_attack( pl ) ;
	react = ( Uint16 * )( rec = &att[no] ) ;	/* MD_ATTACK_REC.reaction; through its name the code differs */
	bits = 0 ;
	for( i = 0 ; i < HIT_KIND_MAX ; i++ ) {
		bits <<= 2 ;
		bits |= REACT_BITS( react[i] ) & 3 ;
	}
	if( p->att_height == 0 && bits == REACTS_NO_GUARD ) att_info[pl].kind = INFO_HIGH_MID ;
	else if( p->att_height == ATT_HIGH && bits == REACTS_HIGH ) att_info[pl].kind = INFO_HIGH ;
	else if( p->att_height == ATT_MID && bits == REACTS_MID ) att_info[pl].kind = INFO_MID ;
	else if( p->att_height == ATT_LOW && bits == REACTS_LOW ) att_info[pl].kind = INFO_LOW ;
	else att_info[pl].kind = INFO_OTHER ;
	att_info[pl].rank = rec->rank ;
	att_info[pl].hold_no = p->hold_no ;
}

/* a throw's bits: one for each THROW_ it has a move for, from THROW_FRONT in the top one */
#define THROW_BIT( kind )	( 1 << ( THROW_POWER - 1 - ( kind ) ) )
#define THROWS_STAND	( THROW_BIT( THROW_FRONT ) | THROW_BIT( THROW_COUNTER ) | THROW_BIT( THROW_BACK ) | THROW_BIT( THROW_BACK + THROW_COUNTER ) )
#define THROWS_LOW		( THROWS_STAND >> THROW_LOW )
#define THROWS_DOWN		( THROW_BIT( THROW_DOWN - 1 ) - 1 )

/* the training mode's info of a throw, by the kinds it has a move for */
void info_throw_set( Sint32 pl )
{
	Sint32 i ;
	Sint32 bits ;

	bits = 0 ;
	for( i = 0 ; i < THROW_POWER ; i++ ) {
		bits <<= 1 ;
		bits |= throw_move_get( i, pl ) != MOVE_NONE ? 1 : 0 ;
	}
	if( bits == THROWS_STAND ) att_info[pl].kind = INFO_HIGH ;
	else if( bits == THROWS_LOW ) att_info[pl].kind = INFO_LOW ;
	else if( bits == THROWS_DOWN ) att_info[pl].kind = INFO_DOWN ;
	else att_info[pl].kind = INFO_OTHER ;
}

/* a hold's bits: one for each class of attack, from HOLD_HIGH in the top one */
#define HOLD_BIT( no )	( 1 << ( HOLD_ROW - 1 - ( no ) ) )
#define HOLDS_HIGH		( HOLD_BIT( HOLD_HIGH ) | HOLD_BIT( HOLD_HIGH2 ) )
#define HOLDS_MID		( HOLD_BIT( HOLD_MID ) | HOLD_BIT( HOLD_MID2 ) )
#define HOLDS_LOW		( HOLD_BIT( HOLD_LOW ) | HOLD_BIT( HOLD_LOW2 ) )

/* the training mode's info of a hold, by the classes of attack it takes */
void info_hold_set( Sint32 pl )
{
	Sint32 i ;
	Sint32 bits ;

	bits = 0 ;
	for( i = 0 ; i < HOLD_ROW ; i++ ) {
		bits <<= 1 ;
		bits |= hold_move_get( i, pl ) != MOVE_NONE ? 1 : 0 ;
	}
	if( bits == ( HOLDS_HIGH | HOLDS_MID ) ) att_info[pl].kind = INFO_HIGH_MID ;
	else if( bits == HOLDS_HIGH ) att_info[pl].kind = INFO_HIGH ;
	else if( bits == HOLDS_LOW ) att_info[pl].kind = INFO_LOW ;
	else if( bits == HOLD_BIT( HOLD_MID ) ) att_info[pl].kind = INFO_MID_0 ;
	else if( bits == HOLD_BIT( HOLD_MID2 ) ) att_info[pl].kind = INFO_MID_1 ;
	else if( bits == HOLDS_MID ) att_info[pl].kind = INFO_MID ;
	else att_info[pl].kind = INFO_OTHER ;
}

/* what the training mode shows of the move that begins */
void att_info_set( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;

	if( p->act == ACT_ATT || p->act == ACT_AIR_ATT ) {
		info_att_set( pl ) ;
		info_damage_set( pl, ACT_HIT ) ;
	} else if( p->act == ACT_DOWN_ATT ) {
		att_info[pl].kind = INFO_DOWN ;
		info_damage_set( pl, ACT_DOWN_HIT ) ;
		att_info[pl].hold_no = HOLD_NONE ;
	} else if( p->act == ACT_THROW_TRY ) {
		info_throw_set( pl ) ;
		att_info[pl].damage = 0 ;
		att_info[pl].hold_no = HOLD_NONE ;
	} else {
		switch( p->act ) {
		case ACT_HOLD:
			info_hold_set( pl ) ;
			att_info[pl].damage = 0 ;
			att_info[pl].hold_no = HOLD_NONE ;
			break ;
		}
	}
	info_lever_set( pl ) ;
}

/* the other's attack's reaction for how it hits this player, as a counter whatever it was */
Uint16 react_counter_get( Sint32 pl, PL_INFO *p )
{
	MD_ATTACK_REC *att, *rec ;
	Uint8 no ;
	Uint16 move ;

	no = move_attack( pl ^ 1 ) ;
	att = ATTACK_TBL( ( Uint8 )pl ^ 1 ) ;
	rec = &att[no] ;
	switch( p->hit_kind ) {
	case HIT_FRONT:
	case HIT_GUARD:
	case HIT_COUNTER:
		move = rec->reaction[HIT_COUNTER] ;
		break ;
	case HIT_BACK:
	case HIT_COUNTER_BACK:
		move = rec->reaction[HIT_COUNTER_BACK] ;
		break ;
	case HIT_LOW:
	case HIT_LOW_GUARD:
	case HIT_LOW_COUNTER:
		move = rec->reaction[HIT_LOW_COUNTER] ;
		break ;
	case HIT_LOW_BACK:
	case HIT_LOW_COUNTER_BACK:
		move = rec->reaction[HIT_LOW_COUNTER_BACK] ;
		break ;
	default:
		move = p->move ;
		break ;
	}
	return move ;
}

/* the way each player faces, and the two ends of what it takes for its front, drawn as lines */
void pl_way_disp( void )
{
	Sint32 i, j, ang ;
	PL_INFO *p ;
	VECTOR from, to ;

	for( i = 0 ; i < PL_MAX ; i++ ) {
		p = &pl_info[i] ;
		nlPushMatrix( 0 ) ;
		mtx_load( &view_mtx ) ;
		nlLineSetThickness( 3.0F ) ;
		nlLineSetDiv( 48.0F ) ;
		for( j = 0 ; j < 3 ; j++ ) {
			from.x = bone_pos[i][BONE_WAIST][VEC_X] ;
			from.y = bone_pos[i][BONE_WAIST][VEC_Y] ;
			from.z = bone_pos[i][BONE_WAIST][VEC_Z] ;
			to = from ;
			ang = p->dir + 0x4000 ;
			if( j == 2 ) {
				if( !ryu_move_ck( i ) ) ang += 0x8000 ;
				to.x += fsca_sin( ang ) * 0.5F ;
				to.z += fsca_cos( ang ) * 0.5F ;
				nlSingleLine( &from, &to, 0xFFFF7F7F ) ;
				from.y = ground_y_get( i ) ;
				to.y = from.y ;
				nlSingleLine( &from, &to, 0xFFFF7F7F ) ;
			} else {
				if( p->act == ACT_STAND && !pl_air_ck( i ) ) {
					if( ( j == 1 ) ^ ( p->foot == 1 ) ) ang += chr_back_ang[p->chr][j] ;
					else ang -= chr_back_ang[p->chr][j] ;
				} else {
					if( j == 1 ) ang += 0x4000 ;
					else ang -= 0x4000 ;
				}
				to.x += fsca_sin( ang ) * 2.0F ;
				to.z += fsca_cos( ang ) * 2.0F ;
				nlSingleLine( &from, &to, 0xFF7F7FFF ) ;
				from.y = ground_y_get( i ) ;
				to.y = from.y ;
				nlSingleLine( &from, &to, 0xFF7F7FFF ) ;
			}
		}
		nlPopMatrix( 1 ) ;
	}
}

/* a woman hit as she lies plays some moves of her own */
void woman_move_set( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	PL_INFO *opp = &pl_info[pl ^ 1] ;
	WOMAN_MOVE *list ;

	if( chr_woman[p->chr] && p->act == ACT_DOWN_HIT ) {
		for( list = woman_move ; list->move != MOVE_NONE ; list++ ) {
			if( ( list->chr == CHR_ANY || opp->chr == list->chr ) && p->move == list->move ) {
				p->move = list->to ;
				break ;
			}
		}
	}
}

/* is a player guarding, stunned or hit? Then its move is one of the reactions */
Uint8 react_now_ck( Sint32 pl )
{
	PL_INFO *p ;
	Uint8 ret ;

	p = &pl_info[pl] ;
	ret = 0 ;
	if( p->act == ACT_GUARD || p->act == ACT_STUN || p->act == ACT_HIT || p->act == ACT_DOWN_HIT ) ret = 1 ;
	return ret ;
}

/* is a player guarding, stunned, hit, thrown or held? */
Uint8 hurt_ck( Sint32 pl )
{
	PL_INFO *p ;
	Uint8 ret ;

	ret = 0 ;
	p = &pl_info[pl] ;
	if( p->act == ACT_GUARD || p->act == ACT_STUN || p->act == ACT_HIT || p->act == ACT_DOWN_HIT || p->act == ACT_THROWN || p->act == ACT_HELD ) ret = 1 ;
	return ret ;
}

/* is a kind (HIT_) a hit from behind? */
Uint8 hit_kind_back_ck( Uint8 kind )
{
	if( BACK_CK( kind ) ) return 1 ;
	return 0 ;
}

/* the kind (HIT_) of a hit, made a counter's */
Uint8 hit_kind_counter( Uint8 kind )
{
	Uint8 ret ;

	ret = kind ;
	switch( kind ) {
	case HIT_FRONT:
	case HIT_GUARD:
	case HIT_COUNTER:
		ret = HIT_COUNTER ;
		break ;
	case HIT_BACK:
	case HIT_COUNTER_BACK:
		ret = HIT_COUNTER_BACK ;
		break ;
	case HIT_LOW:
	case HIT_LOW_GUARD:
	case HIT_LOW_COUNTER:
		ret = HIT_LOW_COUNTER ;
		break ;
	case HIT_LOW_BACK:
	case HIT_LOW_COUNTER_BACK:
		ret = HIT_LOW_COUNTER_BACK ;
		break ;
	}
	return ret ;
}

/* the kind of a hit, made a plain one's */
Uint8 hit_kind_normal( Uint8 kind )
{
	Uint8 ret ;

	ret = kind ;
	switch( kind ) {
	case HIT_FRONT:
	case HIT_GUARD:
	case HIT_COUNTER:
		ret = HIT_FRONT ;
		break ;
	case HIT_BACK:
	case HIT_COUNTER_BACK:
		ret = HIT_BACK ;
		break ;
	case HIT_LOW:
	case HIT_LOW_GUARD:
	case HIT_LOW_COUNTER:
		ret = HIT_LOW ;
		break ;
	case HIT_LOW_BACK:
	case HIT_LOW_COUNTER_BACK:
		ret = HIT_LOW_BACK ;
		break ;
	}
	return ret ;
}

/* the kind of a hit, made one's from the other side */
Uint8 hit_kind_turn( Uint8 kind )
{
	Uint8 ret ;

	ret = kind ;
	switch( kind ) {
	case HIT_FRONT:
		ret = HIT_BACK ;
		break ;
	case HIT_COUNTER:
		ret = HIT_COUNTER_BACK ;
		break ;
	case HIT_LOW:
		ret = HIT_LOW_BACK ;
		break ;
	case HIT_LOW_COUNTER:
		ret = HIT_LOW_COUNTER_BACK ;
		break ;
	case HIT_AIR:
		ret = HIT_AIR_BACK ;
		break ;
	case HIT_BACK:
		ret = HIT_FRONT ;
		break ;
	case HIT_COUNTER_BACK:
		ret = HIT_COUNTER ;
		break ;
	case HIT_LOW_BACK:
		ret = HIT_LOW ;
		break ;
	case HIT_LOW_COUNTER_BACK:
		ret = HIT_LOW_COUNTER ;
		break ;
	case HIT_AIR_BACK:
		ret = HIT_AIR ;
		break ;
	}
	return ret ;
}

/* what the attack number of a move of ACT_OTHER says: it is no attack record */
#define OTHER_KEEP		1		/* the player keeps its way (dir_keep) */
#define OTHER_COUNTER	2		/* a hit on it is a counter */

/* a player's work as a move begins */
void move_work_set( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;

	woman_move_set( pl ) ;
	if( p->act == ACT_GUARD ) {
		if( att_row[pl ^ 1] < 2 ) guard_alt[pl] = 0 ;
		else if( guard_alt[pl] ) p->move += 15 ;	/* its pair */
		guard_alt[pl] ^= 1 ;
	}
	move_att_set( pl ) ;
	dir_keep[pl] = 0 ;
	if( p->act == ACT_OTHER && move_attack( pl ) == OTHER_KEEP ) dir_keep[pl] = 1 ;
	if( p->act == ACT_STAND ) p->stance = move_attack( pl ) ;
	else p->stance = STANCE_NONE ;
	if( !move_over[pl] || damage_kind[pl] == DK_TO_WALL || damage_kind[pl] == DK_THROWN ) damage_kind[pl] = DK_NONE ;
	if( damage_kind_next[pl] ) damage_kind[pl] = damage_kind_next[pl] ;
	if( p->act == ACT_THROW_TRY ) {
		throw_start[pl].x = p->x ;
		throw_start[pl].y = p->y ;
		throw_start[pl].z = p->z ;
		att_info[pl].reach = 0.0F ;
	}
	if( pl_old[pl].act != ACT_DOWN_ATT ) down_att_hit[pl] = 0 ;
	if( !move_over[pl] ) opp_slot[pl] = pl_info[pl ^ 1].slot ;
}

/* the reaction of the other's attack for one it finds so (HIT_) */
Uint16 react_get( Sint32 pl, Sint32 kind )
{
	MD_ATTACK_REC *att ;
	Uint16 move ;
	Uint8 no ;

	no = move_attack( pl ^ 1 ) ;
	att = ATTACK_TBL( pl ^ 1 ) ;
	move = ( ( Uint16 * )&att[no] )[kind] ;	/* MD_ATTACK_REC.reaction; through its name the code differs */
	return move ;
}

/* is a player's back to the other? In the air or a move of its own, only past a right angle */
static Sint32 back_opp_ck( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Sint32 ret ;

	if( p->act == ACT_STAND && !pl_air_ck( pl ) ) ret = pl_back_opp_ck( pl, SIDE_STANCE ) ;
	else ret = pl_back_opp_ck( pl, SIDE_WIDE ) ;
	return ret ;
}

/* what a hit now is to player pl (COUNTER_), 0 for none of them */
Uint8 counter_get( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Uint8 ret ;

	ret = 0 ;
	if( p->act == ACT_THROW_TRY || ( p->fall == FALL_FLY && !pl_air_ck( pl ) ) ) ret = COUNTER_HIGH ;
	else if( ( p->act == ACT_ATT || p->act == ACT_AIR_ATT ) && ( p->part == PT_START || p->part == PT_HIT ) ) ret = COUNTER_PLAIN ;
	else if( p->act == ACT_STUN || stun_hold[pl] == 1 ) ret = COUNTER_STUN ;
	else if( p->act == ACT_OTHER && move_attack( pl ) == OTHER_COUNTER ) ret = COUNTER_PLAIN ;
	else if( act_soon[pl] == 1 ) ret = COUNTER_PLAIN ;
	else if( p->act == ACT_OTHER && ( p->move == MOVE_TAG_CHANGE || p->move == MOVE_TAG_CHANGE2 ) ) ret = COUNTER_HIGH ;
	else if( p->act == ACT_OTHER && p->move == MOVE_TAG_IN ) ret = COUNTER_HIGH ;
	else {
		if( turn_move_ck( pl ) == 1 ) ret = COUNTER_HIGH ;
		else {
			if( back_opp_ck( pl ) == 1 ) ret = COUNTER_SIDE ;
			else if( p->act == ACT_JUMP && MOVE_LAND_CK( p->move ) ) ret = COUNTER_HIGH ;
		}
	}
	return ret ;
}

/* is the other of player pl so taken up that pl may change with its partner? */
Uint8 opp_busy_ck( Sint32 pl )
{
	Uint8 ret = 0 ;
	Sint32 opl = pl ^ 1 ;
	PL_INFO *p = &pl_info[pl] ;
	PL_INFO *opp = &pl_info[opl] ;

	if( opp->act == ACT_STUN || ( opp->act == ACT_HIT && react_fall_ck( opl, opp->move ) == 1 ) ) ret = 1 ;
	else if( ( opp->act == ACT_THROWN || opp->act == ACT_HELD )
	 && ( thrown_free[opl] == 1 || ( p->act != ACT_THROW && p->act != ACT_HOLD_HIT ) ) ) ret = 1 ;
	return ret ;
}

/* is there room behind a player for its partner? */
void tag_room_set( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Sint32 ang, kind ;
	Float dist ;
	Uint8 ret ;

	ret = 0 ;
	ang = opp_ang_get( pl ) + 0xC000 ;
	kind = wall_dist_get( &dist, p->x, p->z, ang ) ;
	if( STG_HIT_CK( kind ) && 2.0F <= dist ) ret = 1 ;
	tag_room[pl] = ret ;
}

/* may the other player change with its partner now? When player pl is taken up, or it stands with room
   behind it; not in the air or an attack on one who lies, nor while pl goes over an edge */
Uint8 tag_out_ck( Sint32 pl )
{
	Uint8 ret = 0 ;
	Sint32 opl = pl ^ 1 ;
	PL_INFO *opp = &pl_info[opl] ;

	tag_room_set( opl ) ;
	if( opp->act == ACT_DOWN_ATT ) ;
	else if( air_now_ck( opl ) == 1 ) ;
	else if( edge_over[pl] ) ;
	else if( opp_busy_ck( opl ) == 1 ) ret = 1 ;
	else if( opp->act == ACT_STAND && tag_room[opl] == 1 ) ret = 1 ;
	return ret ;
}

#define KO_WAIT		120		/* frames */

/* once a player is beaten in a tag battle: how long the winner may take before the next comes in */
void ko_wait_set( void )
{
	ko_wait = KO_WAIT ;
}

/* is the wait of ko_wait_set over? At once when one hits a wall or lies, but not while either is sent at a wall
   or throws */
Uint8 ko_wait_ck( void )
{
	Uint8 ret = 0 ;
	PL_INFO *p = &pl_info[0] ;
	PL_INFO *opp = &pl_info[1] ;
	Sint32 wait = ko_wait ;

	if( tag_throw_on[0] || tag_throw_on[1] ) ;
	else if( damage_kind[0] == DK_TO_WALL || damage_kind[1] == DK_TO_WALL || damage_kind[0] == DK_THROWN || damage_kind[1] == DK_THROWN ) ;
	else if( wall_hit[0] == 1 || wall_hit[1] == 1 ) ret = 1 ;
	else if( p->act == ACT_DOWN || opp->act == ACT_DOWN ) ret = 1 ;
	else if( p->act == ACT_THROW || opp->act == ACT_THROW || p->act == ACT_HOLD_HIT || opp->act == ACT_HOLD_HIT ) ;
	else if( wait <= 0 ) ret = 1 ;
	if( wait > 0 ) ko_wait -- ;
	return ret ;
}

/* has the next one of a beaten pair come in? */
Uint8 tag_next_ck( void )
{
	Uint8 ret ;

	ret = 0 ;
	if( !tag_next && !tag_next_on ) ret = 1 ;
	return ret ;
}

/* player pl changes with its partner: at once when the other is taken up, or it walks off first. When
   the other is at a wall, or there is no room, the partner drops in instead */
void tag_out_set( Sint32 pl )
{
	Sint32 opl = pl ^ 1 ;
	PL_INFO *p = &pl_info[pl] ;
	Uint8 room, busy ;

	room = tag_room[pl] ;
	busy = opp_busy_ck( pl ) ;
	if( damage_kind[opl] == DK_TO_WALL || damage_kind[opl] == DK_THROWN || wall_hit[opl] == 1 || ( busy == 0 && room == 0 ) ) {
		TAG_CHANGE( pl, opl ) ;
		tag_far_set( pl ) ;
	} else if( busy == 1 ) {
		Uint16 motion ;

		/* out of this attack KASUMI leaves by the motion of another move */
		if( p->chr == KASUMI && p->act == ACT_AIR_ATT && p->move == KASUMI_OVER_ATT ) {
			motion = move_motion_get( pl, 0xE0, 0 ) ;
			partner_leave_set( pl, motion ) ;
		} else if( p->act == ACT_STAND || p->move_stat == MV_END ) {
			VECTOR pos ;

			pos.x = p->x ;
			pos.y = p->y ;
			pos.z = p->z ;
			motion = leave_motion_get( pl, &pos, p->dir ) ;
			partner_leave_set( pl, motion ) ;
		} else partner_stay_set( pl ) ;
		TAG_CHANGE( pl, opl ) ;
		tag_in_set( pl, TAG_IN_BEHIND ) ;
	} else tag_change_set( pl ) ;
	body_pos_set() ;
}

/* how long a line is on the ground; and a place copied, added and taken away */
#define LEN_GET( len, x, z ) ( *( len ) = nlAbsSqrt( ( x ) * ( x ) + ( z ) * ( z ) ) )
#define POS_COPY( to, from ) ( *( to ) = *( from ) )
#define POS_ADD( to, from ) { ( to )->x += ( from )->x ; ( to )->y += ( from )->y ; ( to )->z += ( from )->z ; }
#define POS_SUB( to, from ) { ( to )->x -= ( from )->x ; ( to )->y -= ( from )->y ; ( to )->z -= ( from )->z ; }

/* the partner comes in: from behind the player, seen from the other, and a little to the side; or
   from where it waits, moved back when that is within 2.0 of the other */
void tag_in_set( Sint32 pl, Sint32 kind )
{
	Sint32 opl = pl ^ 1 ;
	PL_INFO *p = &pl_info[pl] ;
	PL_INFO *opp = &pl_info[opl] ;

	switch( kind ) {
	case TAG_IN_BEHIND: {
		Float x, z, len ;
		Sint32 ang ;

		tag_out_pos[pl].x = p->x ;
		tag_out_pos[pl].y = p->y ;
		tag_out_pos[pl].z = p->z ;
		x = p->x - opp->x ;
		z = p->z - opp->z ;
		len = _builtin_sqrtf( x * x + z * z ) ;
		ang = fatan2( x, z ) ;
		len += 0.9F ;
		if( !( ( cam_side_now == 0 ) ^ ( pl == 0 ) ) ) ang += DEG( 20 ) ;
		else ang -= DEG( 20 ) ;
		p->x = opp->x + fsca_sin( ang ) * len ;
		p->z = opp->z + fsca_cos( ang ) * len ;
		break ;
	}
	case TAG_IN_WAIT: {
		VECTOR v, pos ;
		Float x, z, len, len2 ;
		Sint32 a, b, ang, hit ;

		v.x = opp->x - p->x ;
		v.z = opp->z - p->z ;
		len = _builtin_sqrtf( v.x * v.x + v.z * v.z ) ;
		x = tag_pos[pl].x - p->x ;
		z = tag_pos[pl].z - p->z ;
		LEN_GET( &len2, x, z ) ;
		if( len2 + 2.0F > len ) {
			ang = fatan2( v.x, v.z ) ;
			len = len2 - len + 2.0F ;
			POS_COPY( &pos, &tag_pos[pl] ) ;
			pos.x -= fsca_sin( ang ) * len ;
			pos.z -= fsca_cos( ang ) * len ;
			hit = stage_hit( &a, &b, pos.x, pos.z ) ;
			if( STG_HIT_CK( hit ) ) {
				tag_far_set( pl ) ;
				return ;
			}
			p->x = pos.x ;
			p->y = pos.y ;
			p->z = pos.z ;
		} else {
			p->x = tag_pos[pl].x ;
			p->y = tag_pos[pl].y ;
			p->z = tag_pos[pl].z ;
		}
		break ;
	}
	}
	p->y = ground_y_get( pl ) ;
	att_row[pl] = 3 ;
	move_set( MOVE_TAG_IN, pl, MV_PLAY ) ;
	p->ang = fatan2( -opp->z + p->z, opp->x - p->x ) ;
	p->dir = p->ang ;
	if( tag_air_no[opl] ) tag_air_no[opl] ++ ;
}

/* is a bone of a player in front of its body? (not used) */
Uint8 bone_front_ck( Sint32 pl, Sint32 no )
{
	Uint8 ret = 0 ;
	PL_INFO *p = &pl_info[pl] ;
	Sint32 ang ;
	Float x, z, len ;

	ang = p->dir + 0x4000 ;
	x = bone_pos[pl][no][VEC_X] - bone_pos[pl][BONE_WAIST][VEC_X] ;
	z = bone_pos[pl][no][VEC_Z] - bone_pos[pl][BONE_WAIST][VEC_Z] ;
	len = z * fsca_cos( ang ) + x * fsca_sin( ang ) ;
	if( len >= 0.0F ) ret = 1 ;
	return ret ;
}

/* is a bone of a player on the ground? (not used) */
Uint8 bone_ground_ck( Sint32 pl, Sint32 no )
{
	Uint8 ret = 0 ;
	Float y ;

	y = ground_y_pos( pl, bone_pos[pl][no][VEC_X], bone_pos[pl][no][VEC_Z] ) ;
	if( bone_pos[pl][no][VEC_Y] - y < 0.3F ) ret = 1 ;
	return ret ;
}

/* the pose the move a player is in leaves it in */
Uint8 move_pose_get( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Uint8 slot ;
	Uint8 pose ;

	if( p->move_from == 1 ) slot = opp_slot[pl] ;
	else slot = p->slot ;
	if( react_now_ck( pl ) == 1 ) {
		MOVE_ACT *act ;

		act = move_act_data( slot, p->move ) ;
		pose = act->pose ;
	} else {
		MD_MOVE_REC *rec ;

		rec = slot_data( slot, MD_MOVE ) ;
		pose = rec[p->move].pose ;
	}
	return pose ;
}

/* the record of a reaction, in the data loaded in a slot */
MOVE_ACT *move_act_data( Uint8 slot, Uint16 move )
{
	MOVE_ACT *rec ;
	Uint16 no ;

	if( move >= MOVE_REACT_TOP && move < MOVE_OTHER_TOP ) {
		no = move - MOVE_REACT_TOP ;
		rec = &move_act_tbl[no] ;
	} else {
		no = move ;
		if( move >= MOVE_OTHER_TOP ) no -= MOVE_OTHER_TOP - MOVE_REACT_TOP ;
		rec = slot_data( slot, MD_REACT ) ;
		rec += no ;
	}
	return rec ;
}

/* the record of a reaction, in the data slot player pl's moves come from */
MOVE_ACT *slot_act_get( Sint32 pl, Sint32 from, Uint16 move )
{
	PL_INFO *p = &pl_info[pl] ;
	MOVE_ACT *rec ;
	Uint8 slot ;

	if( pl != from ) slot = opp_slot[pl] ;
	else slot = p->slot ;
	rec = move_act_data( slot, move ) ;
	return rec ;
}

/* how a player is thrown up (MOVE_ACT.fly) by the reaction it is in */
Uint8 slot_fly_get( Sint32 pl )
{
	MOVE_ACT *rec ;
	Sint32 from ;

	from = pl ;
	if( pl_info[from].move_from == 1 ) from ^= 1 ;
	rec = slot_act_get( pl, from, pl_info[pl].move ) ;
	return rec->fly ;
}

/* can a player make a throw with its partner? By the partner, who must have life left */
static Sint32 tag_throw_list_ck( Sint32 pl, Sint32 kind )
{
	Sint32 ret = 0 ;
	PL_INFO *p = &pl_info[pl] ;
	Uint8 chr ;
	TAG_THROW *rec ;

	if( mode_sel == MODE_TAG && tag_life[pl][PARTNER_NO( pl_info[pl].slot )] > 0 ) {
		chr = team_chr[pl][PARTNER_NO( pl_info[pl].slot )] ;
		TAG_THROW_LIST( rec, kind, p ) ;
		for( ; rec->move != MOVE_NONE ; rec ++ ) {
			if( rec->chr == CHR_ANY || chr == rec->chr ) {
				ret = 1 ;
				break ;
			}
		}
	}
	return ret ;
}

Sint32 tag_throw_ck( Sint32 pl )
{
	return tag_throw_list_ck( pl, 0 ) ;
}

Sint32 tag_throw_ck2( Sint32 pl )
{
	return tag_throw_list_ck( pl, 1 ) ;
}

Sint32 tag_throw_ck3( Sint32 pl )
{
	return tag_throw_list_ck( pl, 2 ) ;
}

/* the throw a player can make with its partner, MOVE_THROW_PLAIN for none */
Uint16 tag_throw_get( Sint32 pl, Sint32 kind )
{
	Uint16 move = MOVE_THROW_PLAIN ;
	PL_INFO *p = &pl_info[pl] ;
	Uint8 chr ;
	TAG_THROW *rec ;

	if( mode_sel == MODE_TAG && tag_life[pl][PARTNER_NO( pl_info[pl].slot )] > 0 ) {
		chr = team_chr[pl][PARTNER_NO( pl_info[pl].slot )] ;
		TAG_THROW_LIST( rec, kind, p ) ;
		for( ; rec->move != MOVE_NONE ; rec ++ ) {
			if( rec->chr == CHR_ANY || chr == rec->chr ) {
				move = rec->move ;
				break ;
			}
		}
	}
	return move ;
}

/* how much room a throw of the pair takes: the place it reaches, from the other, by one of two lists */
Uint8 throw_room_get( VECTOR *pos, Sint32 pl, Sint32 no )
{
	Uint8 ret = 0 ;
	Sint32 opl = pl ^ 1 ;
	PL_INFO *p = &pl_info[pl] ;
	PL_INFO *opp = &pl_info[opl] ;
	THROW_ROOM *rec ;

	if( no == 0 ) rec = throw_room ;
	else rec = throw_room2 ;
	for( ; rec->move != MOVE_NONE ; rec ++ ) {
		if( rec->chr == p->chr && rec->move == p->move ) {
			ret = 1 ;
			break ;
		}
	}
	if( ret == 1 ) {
		Sint32 ang, side ;

		ang = opp->ang + 0x4000 ;
		if( opp->foot == 0 ) side = ang + 0x4000 ;
		else side = ang - 0x4000 ;
		pos->x = opp->x + fsca_sin( ang ) * rec->front + fsca_sin( side ) * rec->side ;
		pos->z = opp->z + fsca_cos( ang ) * rec->front + fsca_cos( side ) * rec->side ;
	}
	return ret ;
}

/* a place too near a wall moves off it, and both players with it */
void wall_push( VECTOR *pos )
{
	Sint32 i, ang ;
	Float dist ;
	PL_INFO *p ;
	VECTOR v ;

	wall_near_get( &ang, &dist, pos->x, pos->z ) ;
	dist = 0.5F - dist ;
	if( dist > 0.0F ) {
		v.x = dist * fsca_sin( ang ) ;
		v.z = dist * fsca_cos( ang ) ;
		for( i = 0 ; i < PL_MAX ; i++ ) {
			p = &pl_info[i] ;
			p->x += v.x ;
			p->z += v.z ;
			wall_pushed[i] = 1 ;
		}
		pos->x += v.x ;
		pos->z += v.z ;
	}
}

/* the partner of the throw a player is in: it comes in to make its part of it, or to take it over */
void tag_throw_set( Sint32 pl, Sint32 kind )
{
	PL_INFO *p = &pl_info[pl] ;
	PL_INFO *opp = &pl_info[pl ^ 1] ;
	Uint8 chr ;
	TAG_THROW *rec ;
	VECTOR pos ;

	if( mode_sel == MODE_TAG && tag_life[pl][PARTNER_NO( pl_info[pl].slot )] > 0 ) {
		chr = team_chr[pl][PARTNER_NO( pl_info[pl].slot )] ;
		TAG_THROW_LIST( rec, kind, p ) ;
		for( ; rec->move != MOVE_NONE ; rec ++ ) {
			if( rec->chr == CHR_ANY || chr == rec->chr ) break ;
		}
		if( rec->move != MOVE_NONE ) {
			MD_MOVE_REC *move ;
			Uint16 motion ;
			Sint32 ang ;
			Float dist ;

			if( rec->with != MOVE_NONE ) {
				VECTOR v, old ;

				move = MOVE_TBL( pl ) ;
				if( p->move != rec->move ) motion = move[p->move + 2].motion ;
				else motion = move[rec->with].motion ;
				ang = opp->ang + 0x4000 ;
				dist = rec->dist ;
				pos.x = opp->x - fsca_sin( ang ) * dist ;
				pos.z = opp->z - fsca_cos( ang ) * dist ;
				pos.y = ground_y_get( pl ) ;
				if( throw_room_get( &v, pl, 0 ) == 1 ) {
					old = v ;
					wall_push( &v ) ;
					if( wall_pushed[pl] == 0 ) {
						if( throw_room_get( &v, pl, 1 ) == 1 ) {
							old = v ;
							wall_push( &v ) ;
						} else v = old ;
					}
					pos.x += v.x - old.x ;
					pos.z += v.z - old.z ;
				} else wall_push( &pos ) ;
				partner_with_set( pl, motion, &pos ) ;
				tag_throw_on[pl] = TAG_THROW_WITH ;
			} else {
				Sint8 foot ;
				Uint8 slot ;
				Uint16 no ;

				slot = p->slot ^ 2 ;
				move = slot_data( slot, MD_MOVE ) ;
				no = tag_throw_over[chr].move ;
				dist = tag_throw_over[chr].dist + rec->dist ;
				motion = move[no].motion ;
				ang = opp->ang + 0x4000 ;
				pos.x = opp->x - fsca_sin( ang ) * dist ;
				pos.z = opp->z - fsca_cos( ang ) * dist ;
				pos.y = ground_y_get( pl ) ;
				wall_push( &pos ) ;
				foot = p->foot ;
				p->foot ^= 1 ;
				partner_throw_set( pl, motion, &pos ) ;
				p->foot = foot ;
				tag_throw_on[pl] = TAG_THROW_TAKE ;
			}
		}
	}
}

/* a throw with the partner, frame by frame: once the partner is there the two change over */
void tag_throw_main( Sint32 pl )
{
	Sint32 opl = pl ^ 1 ;
	PL_INFO *p = &pl_info[pl] ;
	PL_INFO *opp = &pl_info[opl] ;

	if( tag_throw_on[pl] == TAG_THROW_WITH && tag_work.state == 0 ) {
		Uint8 last = 0 ;

		if( tag_work.chr == JANNLEE ) {
			switch( p->chr ) {
			case LEIFANG:
				if( p->act == ACT_THROW && p->move == LEIFANG_TAG_THROW_JANNLEE_WALL && opp->life == 0 ) {
					last = 1 ;
				}
				break ;
			}
		}
		partner_end() ;
		TAG_CHANGE( pl, opl ) ;
		body_pos_set() ;
		if( last == 1 ) move_set( JANNLEE_TAG_WIN_THROW, pl, MV_PLAY ) ;
		else move_set( MOVE_STAND, pl, MV_PLAY ) ;
		tag_throw_on[pl] = 0 ;
	} else if( tag_throw_on[pl] == TAG_THROW_TAKE && tag_work.state == 0 ) {
		partner_end() ;
		TAG_CHANGE( pl, opl ) ;
		body_pos_set() ;
		p->move_next = tag_throw_over[p->chr].next ;
		throw_set( pl ) ;
		opp_slot[opl] = p->slot ;
		tag_throw_on[pl] = 0 ;
	}
	if( tag_throw_on[pl] != 0 ) p->move_next = MOVE_NONE ;
}

/* a move that begins: where it is in a string of attacks, and which way the first one faces */
void att_row_set( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;

	if( dir_keep[pl] == 1 ) att_row[pl] = 2 ;
	else if( p->act == ACT_ATT || p->act == ACT_AIR_ATT || p->act == ACT_THROW_TRY ) {
		if( att_row[pl] == 0 ) {
			move_time_get( p->move, pl ) ;
			if( time_start == 0 ) pl_face_set( pl ) ;
			else foot_swap( pl ) ;
			att_row[pl] = 1 ;
		} else att_row[pl] = 2 ;
	} else if( p->act == ACT_JUMP || p->act == ACT_DOWN_ATT || p->act == ACT_HOLD || p->act == ACT_OTHER ) {
		if( att_row[pl] == 0 ) {
			pl_face_set( pl ) ;
			att_row[pl] = 1 ;
		} else if( stun_hold[pl] == 1 ) {
			pl_face_set( pl ) ;
			att_row[pl] = 1 ;
		} else att_row[pl] = 2 ;
	} else if( p->act == ACT_STAND ) {
		if( pl_cond_ck( pl, PC_DASH ) == 1 || pl_cond_ck( pl, PC_GUARD ) == 1 ) pl_face_set( pl ) ;
		else if( pl_cond_ck( pl, PC_KEEP ) == 0 ) foot_swap( pl ) ;
		att_row[pl] = 0 ;
		getup_move[pl] = 0 ;
	} else {
		getup_move[pl] = 0 ;
		att_row[pl] = 2 ;
	}
}

/* what a reaction becomes when it ends the round, MOVE_NONE for itself */
Uint16 react_ko_get( Uint16 move )
{
	Uint16 ko = MOVE_NONE ;
	REACT_KO *rec ;

	for( rec = react_ko ; rec->move != MOVE_NONE ; rec ++ ) {
		if( move == rec->move ) {
			ko = rec->ko ;
			break ;
		}
		if( move == rec->move + 1 ) {
			ko = rec->ko ;
			break ;
		}
	}
	return ko ;
}

/* is a motion one of those that turn a player hit from behind round? */
Uint8 turn_motion_ck( Uint16 motion )
{
	Uint8 ret = 0 ;
	Uint16 *list ;

	for( list = turn_motion ; *list != MOVE_NONE ; list ++ ) {
		if( motion == *list ) {
			ret = 1 ;
			break ;
		}
	}
	return ret ;
}

/* a player hit from behind, turned round for a motion made for a hit from the front */
Uint8 hit_turn_set( Sint32 pl )
{
	Uint8 ret = 0 ;
	PL_INFO *p = &pl_info[pl] ;

	hit_turned[pl] = 0 ;
	if( p->act == ACT_HIT && BACK_CK( p->hit_kind ) ) ret = turn_motion_ck( p->motion ) ;
	if( ret == 1 ) {
		switch( p->hit_kind ) {
		case HIT_BACK: p->hit_kind = HIT_FRONT ; break ;
		case HIT_COUNTER_BACK: p->hit_kind = HIT_COUNTER ; break ;
		case HIT_LOW_BACK: p->hit_kind = HIT_LOW ; break ;
		case HIT_LOW_COUNTER_BACK: p->hit_kind = HIT_LOW_COUNTER ; break ;
		case HIT_AIR_BACK: p->hit_kind = HIT_AIR ; break ;
		}
		p->ang += 0x8000 ;
		p->ang &= 0xFFFF ;
		p->dir += 0x8000 ;
		p->dir &= 0xFFFF ;
		p->move_ang += 0x8000 ;
		p->move_ang &= 0xFFFF ;
		hit_turned[pl] = 1 ;
	}
	return ret ;
}

/* the pose a reaction ends in, changed for a player that hit_turn_set has turned */
void pose_swap( Sint32 pl, Uint8 *pose )
{
	POSE_SWAP *rec ;

	if( hit_turned[pl] == 1 ) {
		for( rec = pose_swap_tbl ; rec->pose != POSE_NONE ; rec ++ ) {
			if( *pose == rec->pose ) {
				*pose = rec->to ;
				break ;
			}
		}
	}
}

/* is a motion one of those in down_motion? */
Uint8 down_motion_ck( Uint16 motion )
{
	Uint8 ret = 0 ;
	Uint16 *list ;

	for( list = down_motion ; *list != MOVE_NONE ; list ++ ) {
		if( motion == *list ) {
			ret = 1 ;
			break ;
		}
	}
	return ret ;
}

/* does the other stand up, not in a crouch or falling? */
Uint8 opp_stand_ck( Sint32 pl )
{
	Uint8 ret = 0 ;
	PL_INFO *opp = &pl_info[pl ^ 1] ;

	if( opp->fall == FALL_NONE && opp->crouch == 0 ) ret = 1 ;
	return ret ;
}

/* the second attack of a player's move, that of the move after it; ATTACK_NONE when it has none, or
   when that is not a middle one and the other does not stand */
Uint8 att_second_get( Sint32 pl )
{
	Uint8 ret = ATTACK_NONE ;
	PL_INFO *p = &pl_info[pl] ;

	if( pl_cond_ck( pl, PC_ATT_TWO ) == 1 ) {
		Uint8 no ;
		Uint8 height ;
		Sint32 from ;
		MD_MOVE_REC *rec ;

		from = pl ;
		if( p->move_from == 1 ) from ^= 1 ;
		rec = MOVE_TBL( from ) ;
		no = rec[p->move + 1].attack ;
		height = att_kind_get( no, pl ) ;
		height &= 3 ;
		if( height == ATT_MID || opp_stand_ck( pl ) == 1 ) ret = no ;
	}
	return ret ;
}

/* the reaction the other's attack puts a player in */
Sint16 att_react_get( Sint32 pl )
{
	MD_ATTACK_REC *att, *rec ;
	Uint8 no ;

	att = ATTACK_TBL( ( Uint8 )pl ^ 1 ) ;
	no = move_attack( pl ^ 1 ) ;
	rec = &att[no] ;
	return rec->reaction[pl_old3[pl].hit_kind] ;
}

/* is a player in a move that turns it back to the other? */
Uint8 turn_move_ck( Sint32 pl )
{
	Uint8 ret = 0 ;
	PL_INFO *p = &pl_info[pl] ;

	if( p->act == ACT_STAND && ( p->move == MOVE_DASH_BACK || p->move == MOVE_CROUCH_DASH_BACK ) ) ret = 1 ;
	return ret ;
}

/* has a player gone past the other? */
Uint8 pass_ck( Sint32 pl )
{
	Uint8 ret = 0 ;
	Sint32 opl = pl ^ 1 ;
	Sint32 ang, way ;
	Float x, z ;

	x = body_pos[opl][0].x - body_pos[pl][0].x ;
	z = body_pos[opl][0].z - body_pos[pl][0].z ;
	ang = fatan2( x, z ) ;
	way = pl_way_get( pl ) + 0x4000 ;
	if( ( Uint16 )( way - ang + 0x4000 ) > 0x8000 ) ret = 1 ;
	return ret ;
}

/* what a player's attack does at a wall, NULL for nothing */
WALL_MOVE *wall_move_get( Sint32 pl )
{
	WALL_MOVE *ret = NULL ;
	PL_INFO *p = &pl_info[pl] ;
	WALL_MOVE *rec ;

	if( p->act == ACT_ATT || p->act == ACT_AIR_ATT || p->act == ACT_DOWN_ATT ) {
		for( rec = wall_move[p->chr] ; rec->move != MOVE_NONE ; rec ++ ) {
			if( rec->move == p->move ) {
				ret = rec ;
				break ;
			}
		}
	}
	return ret ;
}

/* how a reaction goes over an edge (EDGE_MOVE.kind), 0xFF when it does not */
Sint8 edge_move_get( Sint32 pl, Uint16 move )
{
	Uint8 kind = 0xFF ;
	Uint16 motion ;
	EDGE_MOVE *rec ;

	motion = act_motion_get( pl, move ) ;
	for( rec = edge_moves ; rec->motion != MOVE_NONE ; rec ++ ) {
		if( motion == rec->motion ) kind = rec->kind ;
	}
	return kind ;
}

/* is there an edge as near as the reaction of a player needs, the way it goes? That way goes to ang */
Uint8 edge_move_ck( Sint32 pl, PL_INFO *p, Sint32 *ang )
{
	Uint8 ret = 0 ;
	Uint16 motion ;
	EDGE_MOVE *rec ;
	Sint32 turn, kind ;
	Float dist ;
	VECTOR v, pos ;

	motion = act_motion_get( pl, p->move ) ;
	for( rec = edge_moves ; rec->motion != MOVE_NONE ; rec ++ ) {
		if( motion == rec->motion ) {
			VECTOR *body = &body_pos[pl][0] ;

			turn = rec->ang ;
			if( p->foot == 1 ) turn = -turn ;
			*ang = turn ;
			if( BACK_CK( p->hit_kind ) ) turn += p->ang + 0x4000 ;
			else turn += p->ang + 0xC000 ;
			pos.x = body->x - fsca_sin( turn ) * 0.5F ;
			pos.z = body->z - fsca_cos( turn ) * 0.5F ;
			kind = wall_dist_get( &dist, pos.x, pos.z, turn ) ;
			if( STG_EDGE_CK( kind ) == 1 && dist - 0.5F <= rec->dist ) ret = 1 ;
			break ;
		}
	}
	return ret ;
}

/* the motion of a reaction, by its move */
Uint16 act_motion_get( Sint32 pl, Sint32 move )
{
	MOVE_ACT *act ;
	Sint32 from ;

	from = pl ;
	if( move >= MOVE_OTHER_TOP ) from ^= 1 ;
	act = move_act_get( pl, from, move ) ;
	return act->motion ;
}

/* the motion of a move of player pl, or with other of the other's */
Uint16 move_motion_get( Sint32 pl, Uint16 move, Uint8 other )
{
	MD_MOVE_REC *rec ;
	Sint32 from ;

	from = pl ;
	if( other == 1 ) from ^= 1 ;
	rec = MOVE_TBL( from ) ;
	return rec[move].motion ;
}

/* the motion of the move in which player pl leaves from pos, by whether the other is behind it facing dir */
Uint16 leave_motion_get( Sint32 pl, VECTOR *pos, Sint32 dir )
{
	Sint32 opl = pl ^ 1 ;
	PL_INFO *opp = &pl_info[opl] ;
	VECTOR v ;
	Uint16 motion ;
	Sint32 ang ;

	v.x = opp->x - pos->x ;
	v.z = opp->z - pos->z ;
	ang = dir - fatan2( -v.z, v.x ) ;
	side_ck( pl, ang, SIDE_WIDE ) ;
	if( back_now_get( pl ) == 1 ) motion = MOTION_LEAVE_TURNED ;
	else motion = MOTION_LEAVE ;
	return motion ;
}

/* a player changes places with its partner, which comes in from behind it */
void tag_change_set( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Uint16 move ;
	Sint32 ang ;

	tag_out_pos[pl].x = p->x ;
	tag_out_pos[pl].y = p->y ;
	tag_out_pos[pl].z = p->z ;
	ang = opp_ang_get( pl ) ;
	if( pl_back[pl] == 1 ) {
		move = MOVE_TAG_CHANGE2 ;
		p->ang = ang + 0x8000 ;
	} else {
		move = MOVE_TAG_CHANGE ;
		p->ang = ang ;
	}
	tag_pos[pl].x = p->x ;
	tag_pos[pl].y = p->y ;
	tag_pos[pl].z = p->z ;
	tag_pos[pl].x -= fsca_cos( ang ) * 0.9F ;
	tag_pos[pl].z -= -fsca_sin( ang ) * 0.9F ;
	att_row[pl] = 3 ;
	move_set( move, pl, MV_PLAY ) ;
}

/* the next of a beaten pair: it drops in from the wall behind the other, or stands there when no
   wall is near */
void tag_far_set( Sint32 pl )
{
	Sint32 opl = pl ^ 1 ;
	PL_INFO *p = &pl_info[pl] ;
	PL_INFO *opp = &pl_info[opl] ;
	VECTOR pos ;
	Float dist, dist2, len ;
	Sint32 ang, ang2, side, kind ;

	if( ( damage_kind[opl] == DK_TO_WALL || damage_kind[opl] == DK_THROWN ) && wall_on[opl] == 1 ) POS_COPY( &pos, &wall_pos[opl] ) ;
	else if( opp->act == ACT_JUMP && opp->move == MOVE_TAG_DROP ) POS_COPY( &pos, &tag_pos[opl] ) ;
	else if( TAG_MOVE_CK( opp ) ) POS_COPY( &pos, &tag_out_pos[opl] ) ;
	else {
		pos.x = opp->x ;
		pos.y = opp->y ;
		pos.z = opp->z ;
	}
	pos.y = ground_y_pos( opl, pos.x, pos.z ) ;
	kind = wall_near_get( &ang, &dist, pos.x, pos.z ) ;
	if( STG_HIT_CK( kind ) ) {
		VECTOR v ;

		v.x = pos.x - dist * fsca_sin( ang ) ;
		v.z = pos.z - dist * fsca_cos( ang ) ;
		if( pl == 1 ) side = ang + 0x4000 ;
		else side = ang - 0x4000 ;
		v.x += fsca_sin( side ) * 2.0F ;
		v.z += fsca_cos( side ) * 2.0F ;
		kind = wall_near_get( &ang2, &dist2, v.x, v.z ) ;
		if( ang2 != ang ) {
			v.x -= dist2 * fsca_sin( ang2 ) ;
			v.z -= dist2 * fsca_cos( ang2 ) ;
			v.x = pos.x - v.x ;
			v.z = pos.z - v.z ;
			ang = ang2 ;
			dist = fsca_cos( ang ) * v.z + fsca_sin( ang ) * v.x ;
		}
	}
	if( STG_HIT_CK( kind ) ) {
		VECTOR v, add, d ;
		VECTOR *to = &tag_pos[pl] ;

		v.x = pos.x - dist * fsca_sin( ang ) ;
		v.z = pos.z - dist * fsca_cos( ang ) ;
		if( STG_WALL_CK( kind ) == 1 ) v.y = ground_y_get( pl ) + 3.1F ;
		else v.y = ground_y_get( pl ) + 2.7F ;
		if( pl == 1 ) {
			side = ang + 0x4000 ;
			p->foot = 0 ;
		} else {
			side = ang - 0x4000 ;
			p->foot = 1 ;
		}
		len = dist * ( 1.0F - 0.2F * ( 2.0F / _builtin_sqrtf( 2.0F ) ) ) + 2.0F / _builtin_sqrtf( 2.0F ) ;
		to->x = v.x + fsca_sin( ang ) * len ;
		to->z = v.z + fsca_cos( ang ) * len ;
		POS_COPY( &d, to ) ;
		POS_SUB( &d, &pos ) ;
		len = d.x * d.x + d.z * d.z ;
		len = nlAbsSqrt( 4.0F - len ) ;
		add.x = len * fsca_sin( side ) ;
		add.y = 0.0F ;
		add.z = len * fsca_cos( side ) ;
		POS_ADD( to, &add ) ;
		POS_ADD( &v, &add ) ;
		v.x -= fsca_sin( ang ) * 0.6F ;
		v.z -= fsca_cos( ang ) * 0.6F ;
		p->x = v.x ;
		p->y = v.y ;
		p->z = v.z ;
		p->jump_part = JP_START ;
		att_row[pl] = 3 ;
		move_set( MOVE_TAG_DROP, pl, MV_PLAY ) ;
		p->ang = ang - 0x4000 ;
		p->dir = p->ang ;
		tag_next_on = 1 ;
	} else {
		move_set( MOVE_STAND, pl, MV_PLAY ) ;
	}
}

/* a beaten player gives way to its partner */
void lose_ck( void )
{
	Sint32 i ;
	Uint8 bit ;

	for( i = 0 ; i < PL_MAX ; i++ ) {
		bit = 1 << i ;
		if( tag_next & bit ) {
			PL_INFO *p = &pl_info[i] ;

			TAG_CHANGE( i, i ^ 1 ) ;
			tag_far_set( i ) ;
			body_pos_set() ;
			tag_life[i][PARTNER_NO( pl_info[i].slot )] = 0 ;
			p->damage = 0 ;
			p->combo_damage = 0 ;
			p->loss = 0 ;
			loss_combo[i] = 0 ;
			loss_left[i] = 0 ;
			tag_next ^= bit ;
		}
	}
}

/* the change to the next of a beaten pair: as it begins to drop in, the other stops what it was doing and turns
   to it, unless it is struck or lies; and neither has a move asked for until it is down */
void tag_change_main( void )
{
	PL_INFO *p ;
	Sint32 i, opl, way ;
	Uint8 on ;

	if( tag_next_on != 1 ) return ;
	on = 0 ;
	if( ( pl_info[0].act != ACT_JUMP || pl_info[0].move != MOVE_TAG_DROP ) && ( pl_info[1].act != ACT_JUMP || pl_info[1].move != MOVE_TAG_DROP ) ) {
		tag_next_on = 0 ;
		return ;
	}
	for( i = 0 ; i < PL_MAX ; i++ ) {
		p = &pl_info[i] ;
		if( p->act == ACT_JUMP && p->move == MOVE_TAG_DROP && p->move_new == 1 ) {
			on = 1 ;
			break ;
		}
	}
	if( on == 1 ) {
		tag_work.state = 0 ;
		tag_work.on = 0 ;
		for( i = 0 ; i < PL_MAX ; i++ ) {
			p = &pl_info[i] ;
			if( p->act != ACT_JUMP || p->move != MOVE_TAG_DROP ) {
				opl = i ^ 1 ;
				if( p->life != 0 && p->act != ACT_DOWN && p->act != ACT_GUARD && p->act != ACT_STUN && p->act != ACT_HIT && p->act != ACT_DOWN_HIT && p->act != ACT_THROWN && p->act != ACT_HELD ) {
					if( TAG_MOVE_CK( p ) ) {
						p->x = tag_out_pos[i].x ;
						p->y = tag_out_pos[i].y ;
						p->z = tag_out_pos[i].z ;
					}
					way = fatan2( -tag_pos[opl].z + p->z, tag_pos[opl].x - p->x ) ;
					p->ang = way ;
					att_row[i] = 3 ;
					move_set( MOVE_STAND, i, MV_PLAY ) ;
				}
			}
		}
	}
	pl_info[0].move_next = MOVE_NONE ;
	pl_info[1].move_next = MOVE_NONE ;
}

/* is a move in the list of the other's character? */
Uint8 throw_loose_ck( Sint32 pl, Uint16 move )
{
	Uint8 ret = 0 ;
	Uint16 *list ;

	for( list = throw_loose[pl_info[pl ^ 1].chr] ; *list != MOVE_NONE ; list ++ ) {
		if( *list == move ) {
			ret = 1 ;
			break ;
		}
	}
	return ret ;
}

/* the way a player lies, by where its body and head are */
Sint32 lie_ang_get( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	VECTOR v ;
	Sint32 ang ;

	POS_COPY( &v, &body_up[pl] ) ;
	v.x -= body_pos[pl][0].x ;
	v.y -= body_pos[pl][0].y ;
	v.z -= body_pos[pl][0].z ;
	if( _builtin_fabsf( v.y ) > _builtin_sqrtf( v.x * v.x + v.z * v.z ) ) {
		if( hurt_ck( pl ) == 1 ) {
			Float y ;

			y = v.y ;
			POS_COPY( &v, &body_front[pl] ) ;
			v.x -= body_pos[pl][0].x ;
			v.y -= body_pos[pl][0].y ;
			v.z -= body_pos[pl][0].z ;
			if( y < 0.0F ) {
				v.x *= -1.0F ;
				v.z *= -1.0F ;
			}
			ang = fatan2( -v.z, v.x ) & 0xFFFF ;
		} else ang = p->dir & 0xFFFF ;
	} else {
		if( p->face_down == 0 ) {
			v.x *= -1.0F ;
			v.z *= -1.0F ;
		}
		ang = fatan2( -v.z, v.x ) & 0xFFFF ;
	}
	return ang ;
}

/* a motion of a player's move that depends on where it is */
void motion_swap( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;

	if( p->act == ACT_JUMP && p->move == MOVE_TAG_DROP && tag_life[pl][PARTNER_NO( pl_info[pl].slot )] != 0 ) p->motion = move_motion_get( pl, MOVE_TAG_DROP2, p->move_from ) ;
	if( p->act == ACT_JUMP && p->move == MOVE_EDGE_FOLLOW && stg_no[stg_bank] == STG_BLUE_CAVE ) p->motion = move_motion_get( pl, MOVE_EDGE_FOLLOW2, p->move_from ) ;
	if( p->act == ACT_OTHER && p->move == MOVE_TAG_CHANGE2 ) p->motion = move_motion_get( pl, MOVE_TURNED_DASH_FRONT, p->move_from ) ;
}

/* the players' bodies put where they stand */
void body_pos_set( void )
{
	Sint32 i ;
	PL_INFO *p ;

	view_ang_set() ;
	for( i = 0 ; i < PL_MAX ; i++ ) {
		p = &pl_info[i] ;
		if( p->act == ACT_DOWN ) {
			p->view_side = view_side_get( i ) ;
			p->move_next = MOVE_NONE ;
		}
		body_pos[i][0].x = p->x ;
		body_pos[i][0].z = p->z ;
		body_pos[i][1] = body_pos[i][0] ;
	}
}

/* is the partner on its way out? (not used) */
Uint8 partner_leave_ck( void )
{
	Uint8 ret = 0 ;

	if( tag_work.state != 0 && ( tag_work.motion == MOTION_LEAVE || tag_work.motion == MOTION_LEAVE_TURNED ) ) ret = 1 ;
	return ret ;
}

/* is something staged going on, in which the players are not free? */
Uint8 scene_ck( void )
{
	Uint8 ret = 0 ;
	PL_INFO *p = &pl_info[0] ;
	PL_INFO *opp = &pl_info[1] ;

	if( edge_drop_on == 1 ) ret = 1 ;
	else if( clash_ck() == 1 ) ret = 1 ;
	else if( tag_next_on == 1 ) ret = 1 ;
	else if( tag_throw_on[0] != 0 || tag_throw_on[1] != 0 ) ret = 1 ;
	else if( edge_gone[0] == 1 || edge_gone[1] == 1 ) ret = 1 ;
	else if( TAG_MOVE_CK( p ) || TAG_MOVE_CK( opp ) ) ret = 1 ;
	else if( fight_stat == FS_REPLAY || fight_stat == FS_RESULT || fight_stat == FS_LOAD ) ret = 1 ;
	return ret ;
}

/* is a player reaching for one of the throws in throw_catch? */
Uint8 throw_catch_ck( Sint32 pl )
{
	Uint8 ret = 0 ;
	PL_INFO *p = &pl_info[pl] ;
	THROW_CATCH *rec ;

	if( p->act == ACT_THROW_TRY ) {
		for( rec = throw_catch_tbl ; rec->move != MOVE_NONE ; rec ++ ) {
			if( p->chr == rec->chr && p->move == rec->move ) {
				ret = 1 ;
				break ;
			}
		}
	}
	return ret ;
}

/* can a throw still take a player out of the attack it makes? */
void throw_ok_set( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	THROW_OK *rec ;

	if( p->act == ACT_ATT || p->act == ACT_AIR_ATT || p->act == ACT_DOWN_ATT ) {
		for( rec = throw_ok_tbl ; rec->move != MOVE_NONE ; rec ++ ) {
			if( p->chr == rec->chr && p->move == rec->move ) {
				if( move_frame[pl] <= rec->frame ) p->throw_ok = 1 ;
				else p->throw_ok = 0 ;
				break ;
			}
		}
	}
}

/* the way from player pl to the other */
Sint32 opp_ang_get( Sint32 pl )
{
	Sint32 opl = pl ^ 1 ;
	PL_INFO *p = &pl_info[pl] ;
	PL_INFO *opp = &pl_info[opl] ;
	Float x, z ;

	x = opp->x - p->x ;
	z = opp->z - p->z ;
	return fatan2( -z, x ) ;
}

/* does a player go over an edge in a throw or hold: its own, or the other's that sent it at a wall or
   goes over with it? */
Uint8 clash_grab_ck( Sint32 pl )
{
	Uint8 ret = 0 ;
	Sint32 opl = pl ^ 1 ;
	PL_INFO *p = &pl_info[pl] ;

	if( edge_over[pl] == EO_GOING ) {
		if( p->act == ACT_THROW || p->act == ACT_HOLD_HIT ) ret = 1 ;
		else if( p->act == ACT_THROWN || p->act == ACT_HELD ) {
			if( wall_on[pl] == 1 || edge_over[opl] == EO_GOING ) ret = 1 ;
		}
	}
	return ret ;
}
