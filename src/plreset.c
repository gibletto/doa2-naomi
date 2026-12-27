/* The work that the players' motions run on, put back for a new fight or a new fighter, and the lengths of a
   fighter's arms and legs. */

#include "types.h"
#include "player.h"
#include "matrix.h"
#include "model.h"
#include "plwork.h"
#include "plpos.h"
#include "motion.h"
#include "pllook.h"
#include "replay.h"
#include "sound.h"
#include "stgnow.h"

#define ABS_F( x )	( ( x ) > 0.0F ? ( x ) : -( x ) )

#pragma inline( foot_set )

/* the players' feet, two at a time */
static void foot_set( Sint16 no, Sint16 *end, Sint16 *p )
{
	while( p < end ) {
		*p++ = no ;
		*p++ = no ;
	}
}

/* all of the motions' work reset, for a new fight */
void mot_init( void )
{
	Sint32 pl ;

	replay_init() ;
	mot_skip = 0 ;
	foot_set( 1, &move_foot[PL_MAX], move_foot ) ;
	for( pl = 0 ; pl < PL_MAX ; pl ++ ) {
		mix_time_new[pl] = 0 ;
		body_shift_on[pl] = 0 ;
		edge_ang[pl] = 0 ;
		touch_kind[pl] = 0 ;
		shape_flip[pl] = 0 ;
		thrown_free[pl] = 0 ;
		thrown_land[pl] = 0 ;
		mix_from[pl] = 0 ;
		turn_back_next[pl] = 0 ;
		unk_0C258954[pl] = 0.0F ;
		foot_keep_on[pl] = FK_NONE ;
		foot_keep[pl] = +1 ;
		mix_kind[pl] = 0 ;
		mix_speed[pl] = 1.0F ;
		mix_to[pl] = 0 ;
		mix_time_max[pl] = 0 ;
		mix_len[pl] = 0 ;
		face_no[pl] = 0 ;
		mot_restart[pl] = 0 ;
		mix_on[pl] = 0 ;
		waist_ang[pl] = 0 ;
		skel_ang[pl] = 0 ;
		waist_ang_hold[pl] = 0 ;
		skel_ang_hold[pl] = 0 ;
		hit_se[pl] = 0 ;
		counter_se[pl] = 5 ;
		mot_waited[pl] = 0 ;
		fade_on[pl] = 0 ;
		fade_rate[pl] = 1.0F ;
		fade_add[pl] = 0.0F ;
		mot_turn_off[pl] = 0 ;
		turn_set[pl] = 0 ;
		mot_ended[pl] = 0 ;
		att_on[pl] = 0 ;
		free_set[pl] = 0 ;
		hold_ok_on[pl] = 0 ;
		throw_ok_on[pl] = 0 ;
		mot_hold[pl] = 0 ;
		turn_pose[pl] = 0 ;
		mot_turned[pl] = 0 ;
		mot_count[pl] = 0 ;
		mot_time[pl] = 0.0F ;
		crouch_swap[pl] = 0 ;
		throw_hit_no[pl] = 0 ;
		step_kind[pl] = 0 ;
		mix_time[pl] = 0 ;
		mot_frame[pl] = 0 ;
		mot_speed[pl] = 1.0F ;
		mot_wait[pl] = -1 ;
		mot_no[pl] = MOT_NONE ;
		mot_stop[pl] = 0 ;
		mot_top[pl] = 1 ;
	}
	for( pl = 0 ; pl < PL_MAX ; pl ++ ) {
		ang_old[pl] = 0 ;
		skel_ang_keep[pl] = 0 ;
		turn_back_on[pl] = 0 ;
		body_front[pl].x = 0.0F ;
		body_front[pl].y = 0.0F ;
		body_front[pl].z = 0.0F ;
		body_up[pl].x = 0.0F ;
		body_up[pl].y = 0.0F ;
		body_up[pl].z = 0.0F ;
		hand_shape[pl][0] = 0 ;
		hand_shape[pl][1] = 0 ;
		look_init( pl ) ;
	}
	stg_side.right = stg_box_w * 0.5F ;
	stg_side.left = -stg_side.right ;
	stg_side.front = stg_box_d * 0.5F ;
	stg_side.back = -stg_side.front ;
	mot_old_clear( 0 ) ;
	mot_old_clear( 1 ) ;
}

/* a player's motion work reset, for a new fighter */
void mot_pl_init( Sint32 pl )
{
	look_init( pl ) ;
	limb_init( pl, pl_info[pl].chr ) ;
	mot_old_clear( pl ) ;
}

#define LIMB_SET( l, a, b, c, d, len1, len2 ) { \
	( l )->no = a ; \
	( l )->upper = b ; \
	( l )->lower = c ; \
	( l )->joint = d ; \
	( l )->len_upper = ABS_F( len1 ) ; \
	( l )->len_lower = ABS_F( len2 ) ; \
	( l )->len = ( l )->len_upper + ( l )->len_lower ; \
	( l )->len_sq = ( l )->len * ( l )->len ; \
	( l )->len_upper_sq = ( l )->len_upper * ( l )->len_upper ; \
	( l )->len_lower_sq = ( l )->len_lower * ( l )->len_lower ; \
	( l )->end.x = 0.0F ; \
	( l )->end.y = 0.0F ; \
	( l )->end.z = ( l )->len_lower ; \
}

/* how long a character's arms and legs are */
void limb_init( Sint32 pl, Sint32 chr )
{
	VECTOR *bone = skeleton_tbl[chr] ;

	LIMB_SET( &limb[pl][LIMB_ARM2], LIMB_ARM2, BONE_ARM2, BONE_FOREARM2, 6, bone[BONE_FOREARM2].x, bone[BONE_HAND2].x ) ;
	LIMB_SET( &limb[pl][LIMB_ARM], LIMB_ARM, BONE_ARM, BONE_FOREARM, 4, bone[BONE_FOREARM].x, bone[BONE_HAND].x ) ;
	LIMB_SET( &limb[pl][LIMB_LEG2], LIMB_LEG2, BONE_THIGH2, BONE_SHIN2, 5, bone[BONE_SHIN2].y, bone[BONE_FOOT2].y ) ;
	LIMB_SET( &limb[pl][LIMB_LEG], LIMB_LEG, BONE_THIGH, BONE_SHIN, 3, bone[BONE_SHIN].y, bone[BONE_FOOT].y ) ;
}

/* what a player did before this motion, forgotten */
void mot_old_clear( Sint32 pl )
{
	mot_move_old[pl] = 0xFF ;
	mot_act_old[pl] = 0xFF ;
	pose_on[pl] = PO_NONE ;
	voice_off[pl] = 0 ;
	face_lock[pl] = 0 ;
	limb_fit[pl] = LF_NONE ;
	tilt_on[pl] = 0 ;
	pose_kind[pl] = POSE_OWN ;
}
