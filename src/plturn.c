/* What a motion does to its player as it starts and as it plays: the marks of its script put in PL_INFO, the way
   the player is turned by the pose it starts from, and the push a player's body gets from the walls. */

#include "types.h"
#include "chr_id.h"
#include "gamenow.h"
#include "player.h"
#include "movedata.h"
#include "matrix.h"
#include "model.h"
#include "winpose.h"
#include "hitmap.h"
#include "plmain.h"
#include "chrtbl.h"
#include "ground.h"
#include "partner.h"
#include "plfly.h"
#include "plwork.h"
#include "reacttbl.h"
#include "motion.h"
#include "angle.h"

/* ground.c's, whose own clash_ck gives a Sint32, and whose wall_touch takes a Uint8 */
extern Uint8 clash_ck( void ) ;
extern Uint8 wall_touch( Sint32 pl, Sint32 kind ) ;

#pragma inline( face_down_set )

void mot_turn( Sint32 pl ) ;
Sint32 pose_kind_get( Sint32 pl, Sint32 no ) ;

/* the points of a body the walls stop: the bone, and where from it */
#define WALL_BONE_MAX	8

static Sint8 wall_bone[] = {
	BONE_WAIST, BONE_HEAD, BONE_FOOT2, BONE_FOOT, BONE_SHIN2, BONE_SHIN, BONE_ARM2, BONE_ARM
} ;

static VECTOR wall_bone_pos[] = {
	{ 0.0F, -0.1F, -0.1F },
	{ 0.0F, 0.3F, 0.1F },
	{ -0.05F, -0.1F, -0.05F },
	{ 0.05F, -0.1F, -0.05F },
	{ 0.0F, 0.0F, 0.0F },
	{ 0.0F, 0.0F, 0.0F },
	{ 0.0F, 0.0F, 0.0F },
	{ 0.0F, 0.0F, 0.0F }
} ;

/* the bit each is in PL_INFO.wall_part, and the foot it is: 1, 2 for the other, 0 none */
static Sint8 wall_bone_part[] = {
	4, 2, 1, 1, 4, 4, 2, 2
} ;

static Sint8 wall_bone_side[] = {
	0, 0, 2, 1, 0, 0, 0, 0
} ;

/* what the script has marked goes to PL_INFO */
void script_mark_set( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;

	if( att_on[pl] ) p->part = PT_HIT ;
	if( free_set[pl] ) {
		p->free = 1 ;
		free_set[pl] = 0 ;
	}
	if( hold_ok_on[pl] ) {
		p->hold_ok = 1 ;
		hold_ok_on[pl] = 0 ;
	}
	if( throw_ok_on[pl] ) {
		p->throw_ok = 1 ;
		throw_ok_on[pl] = 0 ;
	}
	if( crouch_swap[pl] ) {
		p->crouch = p->crouch ^ 1 ;
		crouch_swap[pl] = 0 ;
	}
	if( turn_set[pl] ) {
		p->turn_on = turn_set[pl] ;
		turn_set[pl] = 0 ;
	}
	if( foot_keep_on[pl] == FK_ASK ) {
		foot_keep[pl] = p->foot ;
		foot_keep_on[pl] = FK_KEPT ;
	}
}

/* which side a player lies on */
static void face_down_set( Sint32 pl )
{
	if( body_front[pl].y - bone_pos[pl][BONE_WAIST][VEC_Y] > 0.0F ) pl_info[pl].face_down = 0 ;
	else pl_info[pl].face_down = 1 ;
}

/* a frame of the bodies is over: a motion that starts turns its player, and what it did is kept */
void mot_frame_end( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;

	turn_back_on[pl] = 0 ;
	pose_kind[pl] = POSE_OWN ;
	att_on[pl] = 0 ;
	if( ( ( fight_stat == FS_PLAY || fight_stat == FS_START || fight_stat == FS_END ) && play_stat != PLAY_CONTINUE && play_stat != PLAY_OVER )
		|| ( fight_stat == FS_RESULT && win_pose_ck( pl ) == 0 ) ) mot_turn( pl ) ;
	face_down_set( pl ) ;
	mot_ended[pl] = 1 ;
	mot_move_old[pl] = p->move ;
	mot_act_old[pl] = p->act ;
}

/* as a motion starts, turns its player: by the angle the motion gives, or to the way its feet stand.
   turn_pose is 0 for one who is up, 1 for one who lies, 2 for a pose mixed in */
void mot_turn( Sint32 pl )
{
	Sint32 no = SA_STAND ;
	PL_INFO *p = &pl_info[pl] ;
	Sint32 ang ;

	if( turn_pose[pl] > 2 || mot_turn_off[pl] || p->act == ACT_GUARD ) return ;
	if( conte_on && !conte_fight ) return ;
	if( game_state == GS_SELECT || game_state == GS_ENTRY ) return ;
	if( mot_frame[pl] != 0 || mot_turned[pl] != 0 ) return ;

	do {
		if( p->chr == HELENA && p->act == ACT_STAND ) {
			if( p->move >= HELENA_STANCE && p->move <= HELENA_STANCE_WALK2_IN && p->move != HELENA_WALK_IN ) {
				no = SA_HELENA ;
				break ;
			}
		}
		if( turn_pose[pl] == 2 || pose_on[pl] ) {
			no = ( p->face_down == 0 ) ? SA_TURN2 : SA_TURN2_FACE ;
			break ;
		}
		if( p->act == ACT_STAND ) {
			if( p->move == MOVE_BACK_GUARD ) {
				no = SA_BACK ;
				break ;
			}
			if( p->move == MOVE_BACK_GUARD_LOW ) {
				no = SA_BACK_CROUCH ;
				break ;
			}
			if( p->chr == HELENA && p->move == HELENA_EVADE_IN ) {
				no = SA_BACK_CROUCH ;
				break ;
			}
		}
		if( turn_pose[pl] == 0 ) {
			no = ( p->crouch == 0 ) ? SA_STAND : SA_CROUCH ;
		}
		else if( turn_pose[pl] == 1 ) {
			if( limb_fit[pl] ) {
				no = ( p->face_down == 0 ) ? SA_FIT : SA_FIT_FACE ;
			}
			else {
				no = ( p->face_down == 0 ) ? SA_LIE : SA_LIE_FACE ;
			}
		}
	} while( 0 ) ;

	if( mot_turn_deg[pl] != -1 ) {
		if( +1 == move_foot[pl] ) ang = p->ang + (Sint32)( DEG_F( mot_turn_deg[pl] ) ) ;
		else ang = p->ang - (Sint32)( DEG_F( mot_turn_deg[pl] ) ) ;
		p->ang = ang ;
		p->move_ang = ang ;
		p->dir = ang ;
		mot_turned[pl] = 1 ;
		ang = ( ang - ang_old[pl] ) & 0xFFFF ;
		if( ang > DEG( 70 ) && ang < DEG( 290 ) ) {
			if( mot_turn_deg[pl] == 180 ) turn_back_on[pl] = 1 ;
		}
		if( mix_time_new[pl] == 0 ) pose_kind_get( pl, no ) ;
		if( mix_time_new[pl] != 0 && mot_turn_deg[pl] != 0 && mot_turn_deg[pl] != 180 ) {
			if( +1 == move_foot[pl] ) ang = DEG_F( mot_turn_deg[pl] ) ;
			else {
				ang = ( 0 - (Sint32)( DEG_F( mot_turn_deg[pl] ) ) ) & 0xFFFF ;
			}
			skel_ang_keep[pl] += ang ;
			joint_turn( pl, ang ) ;
			limb_turn( pl, -ang ) ;
		}
	}
	else {
		Sint32 stance ;

		if( pose_kind_get( pl, no ) ) stance = pose_stance_ang[no] ;
		else stance = ( Uint16 )chr_stance_ang[p->chr][no] ;
		/* the way from one foot to the other */
		if( p->foot == 0 ) {
			Float x = BONE_POS( pl, BONE_FOOT )->x - BONE_POS( pl, BONE_FOOT2 )->x ;
			Float z = BONE_POS( pl, BONE_FOOT )->z - BONE_POS( pl, BONE_FOOT2 )->z ;

			ang = ( fatan2( -z, x ) & 0xFFFF ) - stance ;
		}
		else {
			Float x = BONE_POS( pl, BONE_FOOT2 )->x - BONE_POS( pl, BONE_FOOT )->x ;
			Float z = BONE_POS( pl, BONE_FOOT2 )->z - BONE_POS( pl, BONE_FOOT )->z ;

			ang = ( fatan2( -z, x ) & 0xFFFF ) + stance ;
		}
		p->ang = ang ;
		p->move_ang = ang ;
		p->dir = ang ;
		mot_turned[pl] = 1 ;
		ang = ( ang - ang_old[pl] ) & 0xFFFF ;
		if( ang > DEG( 70 ) && ang < DEG( 290 ) ) turn_back_on[pl] = 1 ;
	}
}

/* whose pose the motion starts from, in stance no (SA_) */
Sint32 pose_kind_get( Sint32 pl, Sint32 no )
{
	PL_INFO *p = &pl_info[pl] ;
	Sint32 kind = POSE_OWN ;
	Sint16 move = p->move ;

	switch( p->act ) {
	case ACT_OTHER:
		if( move == MOVE_AWAY_TOP ) kind = POSE_SHARED ;
		else if( move >= MOVE_GETUP_TOP && move <= MOVE_GETUP_END ) kind = POSE_HOLD ;
		break ;
	case ACT_ATT:
		if( move == MOVE_GETUP_ATT || move == MOVE_GETUP_ATT_LOW ) kind = POSE_SHARED ;
		break ;
	case ACT_STUN:
		if( no < SA_LIE ) kind = POSE_SHARED ;
		break ;
	case ACT_HOLD:
		break ;
	case ACT_THROW:
	case ACT_HOLD_HIT:
	case ACT_THROWN:
	case ACT_HELD:
		if( p->move_from == 1 && no < SA_LIE ) kind = POSE_SHARED ;
		break ;
	case ACT_GUARD:
	case ACT_HIT:
	case ACT_DOWN_HIT:
		if( move == MOVE_OTHER_TOP && no < SA_LIE && p->move_from == 1 ) kind = POSE_SHARED ;
		break ;
	}
	pose_kind[pl] = kind ;
	return kind ;
}

#define WALL_GET( kind, ang, dist, pos, no, pl ) { \
	*( kind ) = stage_hit_get( ang, dist, pos, pl ) ; \
	if( STG_OPEN_CK( *( kind ) ) == 1 && ( no ) >= 0 ) { \
		*( kind ) = wall_hit_get( ang, dist, pos, no, pl ) ; \
		if( *( kind ) >= HIT_WALL ) touch_wall_no[pl] = no ; \
	} \
}

/* how far the walls push the players' bodies. both is 1 while one holds the other in a throw, and 2 while
   they touch: then what pushes one pushes the other */
void wall_push_main( void )
{
	PL_INFO *p ;
	Sint32 i, j ;
	Sint32 both ;
	Sint32 ang[PL_MAX] ;
	Float dist[PL_MAX] ;
	VECTOR pos ;
	Float d ;
	Sint32 wall_ang ;

	if( game_hold ) return ;
	if( conte_on && !conte_fight ) {
		for( i = 0, p = pl_info ; i < PL_MAX ; i++, p++ ) p->wall_touch = WT_NONE ;
		return ;
	}
	body_shift_on[0] = 0 ;
	body_shift_on[1] = 0 ;
	body_shift_on[2] = 0 ;
	touch_kind[0] = 0 ;
	touch_kind[1] = 0 ;
	edge_ang[0] = 0 ;
	edge_ang[1] = 0 ;
	edge_touch[0] = 0 ;
	edge_touch[1] = 0 ;
	both = 0 ;
	for( i = 0, p = pl_info ; i < PL_MAX ; i++, p++ ) {
		PL_INFO *opp = &pl_info[i ^ 1] ;

		p->wall_touch = WT_NONE ;
		if( p->act == ACT_THROWN && opp->act == ACT_THROW && thrown_free[i] == 0 ) both = 1 ;
		if( p->act == ACT_HELD && opp->act == ACT_HOLD_HIT && thrown_free[i] == 0 ) both = 1 ;
	}
	if( both == 0 && ( pl_info[0].touch == 1 || pl_info[1].touch == 1 ) && clash_ck() == 0 ) both = 2 ;
	for( i = 0, p = pl_info ; i < PL_MAX ; i++, p++ ) {
		Sint32 part, side ;
		Sint32 no, edge ;
		Sint8 *pw ;
		Sint8 *sw ;
		VECTOR *vw ;

		dist[i] = 0.0F ;
		ang[i] = 0 ;
		part = 0 ;
		side = 0 ;
		touch_wall_no[i] = -1 ;
		if( wall_free_ck( i ) == 1 ) continue ;
		no = stg_wall_near( p->x, p->z ) ;
		edge = edge_find( &dist[i], &ang[i], i ) ;
		if( edge >= HIT_WALL ) {
			edge_touch[i] = 1 ;
			edge_ang[i] = ang[i] - 0x4000 ;
			touch_kind[i] = edge ;
			body_shift_on[i] = wall_touch( i, edge ) ;
			part |= wall_bone_part[0] ;
			side |= wall_bone_side[0] ;
			if( STG_RIM_KIND_CK( edge ) == 1 ) continue ;
		}
		if( 0 ) ang[i] = *sw ;	/* forced */
		for( j = 0, sw = &wall_bone_side[0], pw = &wall_bone_part[0], vw = &wall_bone_pos[0] ; j < WALL_BONE_MAX ; j++, sw = sw + 1, pw = pw + 1, vw = vw + 1 ) {	/* forced */
			Sint32 kind ;

			mtx_load_d( &bone_mtx[i][wall_bone[j]] ) ;
			vec_calc( vw, &pos ) ;
			WALL_GET( &kind, &wall_ang, &d, &pos, no, i ) ;
			if( kind >= HIT_WALL ) {
				if( part == 0 ) {
					edge_ang[i] = wall_ang - 0x4000 ;
					touch_kind[i] = kind ;
					body_shift_on[i] = wall_touch( i, kind ) ;
				}
				part |= *pw ;
				side |= *sw ;
				if( dist[i] < d ) {
					dist[i] = d ;
					ang[i] = wall_ang ;
				}
			}
		}
		if( p->fall == FALL_NONE ) {
			/* no bits here: 3 for the one foot alone, 4 for the other */
			j = side & 3 ;
			if( j == 1 ) part = 3 ;
			else if( j == 2 ) part = 4 ;
			else part = side ? WALL_PART_SIDES : 0 ;
		}
		p->wall_part = part ;
		if( p->wall_touch == WT_HIT || p->wall_touch == WT_BREAK ) {
			if( p->act == ACT_THROWN || p->act == ACT_HELD ) {
				throw_hit_no[i]++ ;
				p->hit_no = throw_hit_no[i] ;
			}
		}
	}
	if( both == 1 || ( both == 2 && ( ( body_shift_on[0] == 1 ) ^ ( body_shift_on[1] == 1 ) ) ) ) {
		body_shift_on[0] = body_shift_on[1] = body_shift_on[2] = body_shift_on[1] | body_shift_on[0] ;
		if( dist[0] < dist[1] ) {
			d = dist[0] = dist[1] ;
			wall_ang = ang[0] = ang[1] ;
		}
		else {
			d = dist[1] = dist[0] ;
			wall_ang = ang[1] = ang[0] ;
		}
	}
	for( i = 0 ; i < PL_MAX ; i ++ ) near_push_get( &body_shift_on[i], &dist[i], &ang[i], i ) ;
	for( i = 0 ; i < PL_MAX ; i ++ ) push_vec_get( &body_shift[i], i, ang[i], dist[i] ) ;
	if( tag_work.state != 0 && body_shift_on[2] ) {
		push_vec_get( &body_shift[2], 0, wall_ang, d ) ;
		tag_work.pos.x += body_shift[2].x ;
		tag_work.pos.y += body_shift[2].y ;
		tag_work.pos.z += body_shift[2].z ;
	}
	push_end_ck() ;
}
