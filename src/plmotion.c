/* The players' motions: starts a motion and the mix into it from the pose before, and runs the script that
   comes with it, frame by frame. */

#include "types.h"
#include "sega.h"
#include "chr_id.h"
#include "gamenow.h"
#include "game.h"
#include "continue.h"
#include "player.h"
#include "movedata.h"
#include "tagmove.h"
#include "matrix.h"
#include "sound.h"
#include "camera.h"
#include "chrtbl.h"
#include "ground.h"
#include "joint.h"
#include "plbody.h"
#include "plmorph.h"
#include "plsway.h"
#include "plwork.h"
#include "plmain.h"
#include "motion.h"
#include "pllook.h"
#include "replay.h"
#include "poseeff.h"
#include "judge.h"
#include "plhit.h"
#include "angle.h"

/* the motions' work, which motion.h has in its order */
Float touch_depth ;
Sint8 bone_reset ;
Sint8 bone_time ;
Sint8 mot_ended[PL_MAX] ;
Sint8 body_shift_on[PL_MAX + 1] ;
VECTOR body_shift[PL_MAX + 1] ;
Sint32 touch_kind[PL_MAX] ;
Sint32 edge_ang[PL_MAX] ;
Uint16 face_lock[PL_MAX] ;
Sint8 scene_keep ;
Sint8 thrown_free[PL_MAX] ;
Sint8 thrown_land[PL_MAX] ;
Sint8 limb_fit[PL_MAX] ;
Sint8 tilt_on[PL_MAX] ;
POS_EASE pos_ease[PL_MAX] ;
Sint16 mot_held[PL_MAX] ;
Uint8 turn_back_next[PL_MAX] ;
WAIST_CARRY waist_carry[PL_MAX] ;
Sint16 foot_keep[PL_MAX] ;
Uint8 foot_keep_on[PL_MAX] ;
Uint8 kasumi_put[PL_MAX] ;
Sint16 kasumi_put_ang[PL_MAX] ;
Sint16 *joint_key[PL_MAX][MIX_JOINT_MAX] ;
Sint16 *limb_key[PL_MAX][LIMB_MAX] ;
CURVE_KEY *curve_key[PL_MAX][CURVE_MAX][3] ;
Sint16 *mot_script[PL_MAX] ;
Sint16 body_tilt[PL_MAX][2] ;
JOINT joint[PL_MAX][JOINT_MAX] ;
VECTOR waist_pos[PL_MAX] ;
VECTOR waist_to[PL_MAX] ;
VECTOR waist_ofs[PL_MAX] ;
VECTOR foot_pos[PL_MAX] ;
JOINT joint_add[PL_MAX][JOINT_MAX] ;
VECTOR waist_add[PL_MAX] ;
Uint8 mix_on[PL_MAX] ;
VECTOR limb_add[PL_MAX][LIMB_MAX] ;
Sint16 limb_add_x[PL_MAX][LIMB_MAX] ;
Sint16 limb_add_y[PL_MAX][LIMB_MAX] ;
Sint16 pose_no[PL_MAX] ;
Uint16 pose_ang[PL_MAX] ;
Sint8 pose_on[PL_MAX] ;
Float pose_rate[PL_MAX] ;
Float pose_rate_add[PL_MAX] ;
JOINT pose_joint_to[PL_MAX][JOINT_MAX] ;
VECTOR pose_limb_pos[PL_MAX][LIMB_MAX] ;
Sint32 pose_limb_ang[PL_MAX][LIMB_MAX][2] ;
Float pose_waist_y[PL_MAX] ;
Sint16 mix_time[PL_MAX] ;
Sint32 waist_ang[PL_MAX] ;
Sint32 skel_ang[PL_MAX] ;
Sint32 skel_ang_keep[PL_MAX] ;
Sint16 ang_old[PL_MAX] ;
Uint8 turn_back_on[PL_MAX] ;
Float mot_speed[PL_MAX] ;
Float mot_time[PL_MAX] ;
Sint32 mot_count[PL_MAX] ;
Sint16 mot_frame[PL_MAX] ;
Sint16 mot_shown[PL_MAX] ;
Uint16 mot_no[PL_MAX] ;
Sint16 mot_wait[PL_MAX] ;
Sint16 mot_top[PL_MAX] ;
Sint16 mot_stop[PL_MAX] ;
Uint8 step_kind[PL_MAX] ;
Uint8 step_kind_old[PL_MAX] ;
Sint16 step_time[PL_MAX] ;
Float step_rate[PL_MAX] ;
Uint8 throw_hit_no[PL_MAX] ;
Sint16 mot_turned[PL_MAX] ;
Uint8 crouch_swap[PL_MAX] ;
Uint8 turn_pose[PL_MAX] ;
Sint16 mot_hold[PL_MAX] ;
Uint8 free_set[PL_MAX] ;
Uint8 hold_ok_on[PL_MAX] ;
Uint8 throw_ok_on[PL_MAX] ;
Uint8 att_on[PL_MAX] ;
Uint8 mot_restart[PL_MAX] ;
Sint32 hit_se[PL_MAX] ;
Sint32 counter_se[PL_MAX] ;
Float unk_0C258954[PL_MAX] ;
Sint16 bounce_slow[PL_MAX] ;
Uint8 turn_set[PL_MAX] ;
Uint8 mot_turn_off[PL_MAX] ;
Uint8 fade_on[PL_MAX] ;
Float fade_rate[PL_MAX] ;
Float fade_add[PL_MAX] ;
Uint8 mot_waited[PL_MAX] ;
Uint16 mot_move_old[PL_MAX] ;
Uint8 mot_act_old[PL_MAX] ;
Uint8 waist_ang_hold[PL_MAX] ;
Uint8 skel_ang_hold[PL_MAX] ;
Uint8 hand_shape[PL_MAX][2] ;
Sint8 pose_kind[PL_MAX] ;
Sint16 face_no[PL_MAX] ;
Uint8 mot_skip ;
Uint8 mix_kind[PL_MAX] ;
Float mix_speed[PL_MAX] ;
Sint32 mix_to[PL_MAX] ;
Sint32 mix_time_max[PL_MAX] ;
Sint16 mix_from[PL_MAX] ;
Sint32 mix_len[PL_MAX] ;
Uint8 shape_flip[PL_MAX] ;
LIMB limb[PL_MAX][LIMB_MAX] ;
Sint16 frame_max[PL_MAX] ;
Sint8 mix_timed_on[PL_MAX] ;
Sint32 mot_turn_deg[PL_MAX] ;
Sint8 mix_fix_limb[PL_MAX] ;
Sint8 next_fix_limb[PL_MAX] ;
Sint8 fix_limb[PL_MAX] ;
Sint16 mix_time_new[PL_MAX] ;
Sint16 mot_loop[PL_MAX] ;
Uint8 mot_cut[PL_MAX] ;
Sint8 look_mot[PL_MAX] ;
Sint8 look_hold[PL_MAX] ;
PL_POS body_front[PL_MAX] ;
PL_POS body_up[PL_MAX] ;
MATRIX joint_mtx ;
CURVE curve[PL_MAX][CURVE_MAX][3] ;
Uint8 touch_part_on[PL_MAX] ;
CHR_SHOWN chr_shown[PL_MAX] ;
Uint8 unk_0C259232[26] ;
Uint8 bone_mode_old ;
Sint8 scene_link_on ;
Uint8 scene_link_no ;
LOOK look[PL_MAX] ;

/* plmove.c's and plbody.c's, called here with no prototype */
extern void move_time_get() ;
extern void touch_part_set() ;

#pragma inline( limb_turn, mot_se, mot_se_ch, life_ahead_ck )
#pragma inline( rec_voice_set )
#pragma inline( rec_pose_eff_set )
#pragma inline( rec_wing_set )
#pragma inline( rec_camera_set )

/* how the other is thrown by the throw each character takes over from its partner */
static Uint16 tag_thrown_move[] = {
	MOVE_THROWN( ZACK_TAG_TAKE ),	/* ZACK */
	MOVE_THROWN( TINA_TAG_TAKE ),	/* TINA */
	MOVE_THROWN( JANNLEE_TAG_TAKE ),	/* JANNLEE */
	MOVE_THROWN( EIN_TAG_TAKE ),	/* EIN */
	MOVE_THROWN( HAYABUSA_TAG_TAKE ),	/* HAYABUSA */
	MOVE_THROWN( KASUMI_TAG_TAKE ),	/* KASUMI */
	MOVE_THROWN( GENFU_TAG_TAKE ),	/* GENFU */
	MOVE_THROWN( HELENA_TAG_TAKE ),	/* HELENA */
	MOVE_THROWN( LEON_TAG_TAKE ),	/* LEON */
	MOVE_THROWN( BASS_TAG_TAKE ),	/* BASS */
	0,	/* MAM */
	0,	/* RAIDOU */
	MOVE_THROWN( LEIFANG_TAG_TAKE ),	/* LEIFANG */
	MOVE_THROWN( AYANE_TAG_TAKE ),	/* AYANE */
	0,	/* WAKABASS */
	0,	/* INDIA */
	0,	/* ROLAND */
	0	/* BANKOTSUBOU */
} ;

#define SE_NONE		0xFFFE

#define STEP_TIME	10		/* going down into a crouch, or up out of it, takes ten frames */
#define STEP_CROUCH	1
#define STEP_RISE	2

/* the mix goes over the frames up to the one the motion starts at */
#define MIX_FRAMES_SET( pl, kind ) \
	mix_to[pl] = mot_top[pl] ; \
	mix_kind[pl] = kind ; \
	mix_on[pl] = 1

/* the mix starts and ends at the frame the motion is at */
#define MIX_SET( pl, kind ) \
	do { \
		mix_from[pl] = mot_top[pl] ; \
		mix_to[pl] = mot_top[pl] ; \
		mix_kind[pl] = kind ; \
		mix_on[pl] = 1 ; \
	} while( 0 )

/* what a replay keeps of the frame: a voice, a pose effect, the wings, the camera's shake */
static void rec_voice_set( Sint32 pl )
{
	REC_FRAME *rec = &rec_frame[pl] ;

	rec->voice = 1 ;
}

static void rec_pose_eff_set( Sint32 pl, Sint32 no )
{
	REC_FRAME *rec = &rec_frame[pl] ;

	rec->pose_eff = no ;
}

static void rec_wing_set( Sint32 pl, Sint32 time, Sint32 mode )
{
	REC_FRAME *rec = &rec_frame[pl] ;

	rec->wing_mode = mode ;
	rec->wing_time = time ;
}

static void rec_camera_set( Sint32 pl, Uint32 kind )
{
	REC_FRAME *rec = &rec_frame[pl] ;

	rec->camera = kind ;
}

/* sets up the next motion of a player's move */
void mot_start( Sint32 pl )
{
	PL_INFO *p ;
	Sint32 kept = 0 ;
	Sint32 timed = 0 ;
	Sint32 i ;
	LIMB *l ;

	p = &pl_info[pl] ;
	mot_wait[pl] = -1 ;
	mot_waited[pl] = 0 ;
	mix_on[pl] = 0 ;
	if( p->move_new || mot_restart[pl] ) {
		mot_script_set( pl ) ;
		mix_time[pl] = mix_time_get( pl ) ;
		if( step_kind[pl] == 0 && mix_time[pl] != 0 ) {
			mix_from[pl] = mot_top[pl] ;
			if( mix_time[pl] < 0 ) {
				mix_time[pl] = -mix_time[pl] ;
				mix_on[pl] = 0 ;
			} else {
				mix_on[pl] = 1 ;
			}
			mot_top[pl] = mot_top[pl] + mix_time[pl] - 1 ;
			if( p->move == MOVE_DASH_FRONT && mot_move_old[pl] == MOVE_DASH_FRONT ) mot_top[pl] = 9 ;
			mix_to[pl] = mot_top[pl] ;
			mix_kind[pl] = MIX_FRAMES ;
		}
		fix_limb[pl] = 0 ;
		if( mix_time_new[pl] != 0 ) {
			mix_time[pl] = mix_time_new[pl] ;
			mix_fix_limb[pl] = next_fix_limb[pl] ;
			fix_limb[pl] = next_fix_limb[pl] ;
			mix_time_new[pl] = 0 ;
		}
		do {
			if( p->chr == HAYABUSA ) {
				if( p->move != HAYABUSA_STANCE || p->act != ACT_STAND ) break ;
				if( mot_move_old[pl] < HAYABUSA_STANCE_IN || mot_move_old[pl] > HAYABUSA_STANCE_IN_END ) break ;
				mix_time[pl] = 7 ;
				MIX_SET( pl, MIX_FRAMES ) ;
			}
		} while( 0 ) ;
		if( p->act == ACT_HIT ) {
			Sint32 move = p->move ;

			if( move >= MOVE_EDGE_FALL && move <= MOVE_EDGE_FALL_END && edge_turn_ck() ) {
				Sint32 d ;

				MIX_SET( pl, MIX_PLAY ) ;
				d = ( p->ang - ang_old[pl] ) & 0xFFFF ;
				if( d > 0x4000 && d < 0xC000 ) turn_back_on[pl] = 1 ;
				waist_ofs[pl].y = 0.0F ;
				l = limb[pl] ;
				for( i = 0 ; i < LIMB_MAX ; l++, i++ ) l->pos.y -= waist_pos[pl].y ;
				mix_time[pl] = 10 ;
			}
		}
		if( p->act == ACT_OTHER ) {
			if( p->move == MOVE_TURNED_BACK || p->move == MOVE_TURNED_CROUCH_BACK ) {
				mix_from[pl] = mot_top[pl] ;
				mot_top[pl] = 4 ;
				MIX_FRAMES_SET( pl, MIX_FRAMES ) ;
				mix_time[pl] = 3 ;
			}
		}
		if( p->act == ACT_THROWN ) {
			if( p->move == tag_thrown_move[pl_info[pl ^ 1].chr] ) {
				mix_len[pl] = 3 ;
				mix_time[pl] = 3 ;
				mix_time_max[pl] = 3 ;
				mix_from[pl] = mot_top[pl] ;
				mix_to[pl] = mot_top[pl] ;
				mot_top[pl] += (Sint32)( mot_speed[pl] * 3.0F - 1.0F ) ;
				mix_speed[pl] = mot_speed[pl] ;
				mix_kind[pl] = MIX_PLAY ;
				mix_on[pl] = 1 ;
			}
		}
		if( p->act == ACT_ATT && ( p->move == MOVE_GETUP_ATT || p->move == MOVE_GETUP_ATT_LOW ) ) {
			mix_from[pl] = mot_top[pl] ;
			mot_top[pl] = 3 ;
			MIX_FRAMES_SET( pl, MIX_FRAMES ) ;
			mix_time[pl] = 2 ;
		}
		if( p->act == ACT_OTHER ) {
			if( p->move == MOVE_COLLAPSE ) {
				mix_from[pl] = mot_top[pl] ;
				mot_top[pl] = 11 ;
				MIX_FRAMES_SET( pl, MIX_FRAMES ) ;
				mix_time[pl] = 10 ;
			}
		}
		if( mot_act_old[pl] != ACT_THROW && p->act == ACT_THROW && wall_pushed[pl] == 0 ) {
			pos_ease[pl].on = 1 ;
			pos_ease[pl].time = 10 ;
		}
		if( waist_carry[pl].mode != WC_NONE ) {
			if( p->act == ACT_THROW || p->act == ACT_HOLD_HIT || p->act == ACT_THROWN || p->act == ACT_HELD ) {
				if( waist_carry[pl].time != 0 ) {
					mix_time[pl] = 5 ;
					mix_on[pl] = 1 ;
				} else {
					waist_carry[pl].mode = WC_NONE ;
				}
			} else {
				waist_carry[pl].mode = WC_NONE ;
			}
			foot_keep_on[pl] = FK_NONE ;
		}
		if( p->move_stat == MV_CUT && foot_keep_on[pl] == FK_KEPT ) {
			kept = 1 ;
			p->foot = foot_keep[pl] ;
			if( turn_back_next[pl] == 1 ) turn_back_on[pl] = 1 ;
		}
		p->move_stat = MV_PLAY ;
		foot_keep_on[pl] = FK_NONE ;
		turn_back_next[pl] = 0 ;
		if( p->act == ACT_STAND && ( p->move == MOVE_STAND || p->move == MOVE_CROUCH ) && pose_kind[pl] != POSE_OWN ) {
			if( pose_kind[pl] == POSE_SHARED ) mix_time[pl] = 7 ;
			else mix_time[pl] = 14 ;
		}
		if( p->act == ACT_JUMP && mot_move_old[pl] == MOVE_JUMP
				&& ( p->move == MOVE_JUMP_FRONT || p->move == MOVE_JUMP_BACK ) ) {
			mix_from[pl] = mot_frame[pl] ;
			mot_top[pl] = mot_frame[pl] + 3 ;
			mix_to[pl] = mot_top[pl] ;
			mix_time[pl] = 3 ;
			mix_kind[pl] = MIX_JUMP ;
			mix_on[pl] = 1 ;
		} else if( p->act == ACT_JUMP && ( p->move == MOVE_JUMP_FRONT || p->move == MOVE_JUMP
				|| p->move == MOVE_TURNED_JUMP || p->move == MOVE_JUMP_BACK ) ) {
			mix_from[pl] = mot_top[pl] ;
			mot_top[pl] = 4 ;
			MIX_FRAMES_SET( pl, MIX_JUMP ) ;
			mix_time[pl] = 3 ;
		}
		if( mix_timed_ck( pl ) ) {
			timed = 1 ;
			mix_from[pl] = mot_top[pl] ;
			move_time_get( p->move, pl ) ;
			mot_top[pl] = time_mix ;
			if( mot_top[pl] == 0 ) mot_top[pl] = 1 ;
			mix_time[pl] = mot_top[pl] - mix_from[pl] ;
			MIX_FRAMES_SET( pl, MIX_FRAMES ) ;
			if( mot_move_old[pl] == MOVE_BACK_GUARD || mot_move_old[pl] == MOVE_BACK_GUARD_LOW ) turn_back_on[pl] = 1 ;
		}
	}
	if( p->move_from == 1 || p->act == ACT_DOWN || p->act == ACT_DOWN_HIT || p->act == ACT_HIT
			|| ( p->act == ACT_STUN && turn_pose[pl] != 0 )
			|| ( p->act == ACT_ATT && ( p->move == MOVE_GETUP_ATT || p->move == MOVE_GETUP_ATT_LOW ) ) ) {
		limb_fit[pl] = LF_ON ;
	} else {
		limb_fit[pl] = LF_NONE ;
	}
	mot_script_run( pl ) ;
	if( timed ) {
		if( mix_timed_on[pl] == 1 && p->crouch != crouch_swap[pl] ) {
			mix_time[pl] = 5 ;
			mot_top[pl] += 2 ;
			mix_to[pl] = mot_top[pl] ;
		} else if( mix_timed_on[pl] == 0 ) {
			mot_top[pl] = mix_from[pl] ;
			mix_time[pl] = 0 ;
			mix_to[pl] = mot_top[pl] ;
			mix_kind[pl] = 0 ;
			mix_on[pl] = 0 ;
		}
	}
	if( p->free_used == 1 ) {
		mix_len[pl] = 3 ;
		mix_time[pl] = mix_len[pl] + 1 ;
		mix_time_max[pl] = mix_time[pl] ;
		mix_to[pl] = mot_top[pl] ;
		mot_top[pl] = mix_len[pl] * mot_speed[pl] + mix_to[pl] - 1.0F ;
		if( mot_top[pl] == 0 ) mot_top[pl] = 1 ;
		mix_speed[pl] = mot_speed[pl] ;
		mix_kind[pl] = MIX_PLAY ;
		mix_on[pl] = 1 ;
	}
	if( kept ) {
		foot_keep[pl] = 1 ;
		if( mix_len[pl] == 0 ) mix_time[pl] = 0 ;
		else mix_time[pl] = mix_len[pl] + 1 ;
		mix_time_max[pl] = mix_time[pl] ;
		mix_to[pl] = mot_top[pl] ;
		if( frame_max[pl] != 0 ) {
			mot_top[pl] = frame_max[pl] ;
			mix_to[pl] = 1 ;
		} else {
			mot_top[pl] = (Sint32)( mix_len[pl] * mot_speed[pl] ) + mix_to[pl] - 1 ;
		}
		if( mot_top[pl] == 0 ) mot_top[pl] = 1 ;
		if( mix_time[pl] != 0 ) {
			if( frame_max[pl] != 0 ) mix_speed[pl] = (Float)mot_top[pl] / (Float)mix_len[pl] ;
			else mix_speed[pl] = mot_speed[pl] ;
			mix_kind[pl] = MIX_PLAY ;
			mix_on[pl] = 1 ;
		}
	}
}

/* going down into a crouch or up out of it: which of the two it is, and how many of its ten frames are left.
   One that turns back on the way takes as many as it had gone */
Uint8 step_set( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Sint32 kind ;
	Sint32 frame ;
	Sint32 time ;

	if( p->act != ACT_STAND ) return 0 ;
	mot_top[pl] = STEP_TIME ;
	mix_time_new[pl] = 0 ;
	if( p->move == MOVE_GUARD ) {
		mot_top[pl] = 1 ;
		kind = STEP_RISE ;
	} else if( p->move == MOVE_GUARD_LOW ) {
		mot_top[pl] = 1 ;
		kind = STEP_CROUCH ;
	} else if( p->move == MOVE_RISE || p->move == MOVE_RISE_FRONT || p->move == MOVE_RISE_BACK ) {
		kind = STEP_RISE ;
	} else {
		kind = STEP_CROUCH ;
	}
	if( ( frame = mot_frame[pl] ) > STEP_TIME ) frame = STEP_TIME ;
	if( step_kind_old[pl] == 0 ) {
		time = STEP_TIME ;
	} else if( step_kind_old[pl] == kind ) {
		time = frame <= 0 ? 0 : STEP_TIME + 1 - frame ;
	} else {
		time = frame <= 0 ? STEP_TIME : frame ;
	}
	step_time[pl] = time ;
	return kind ;
}

/* finds the script of the move's motion and does its first command, and clears what a motion sets */
void mot_script_set( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Sint8 foot_on = 0 ;
	Sint16 no ;
	Sint16 **tbl ;
	Sint32 ang ;

	mix_len[pl] = 0 ;
	mot_ended[pl] = 0 ;
	mot_voice( pl ) ;
	mot_work_clr( pl ) ;
	body_part_init( pl ) ;
	p->free = p->part = PT_START ;
	p->hold_ok = 0 ;
	p->throw_ok = 0 ;
	p->hit_no = 0 ;
	p->fall = FALL_NONE ;
	p->face_down = 0 ;
	p->head_down = 0 ;
	mot_stop[pl] = 0 ;
	p->slam = SLAM_NONE ;
	/* the reactions of one on the ground start as lying too */
	if( p->act == ACT_DOWN || p->act == ACT_DOWN_HIT || ( p->act == ACT_HIT && p->move >= MOVE_LIE_HIT && p->move <= MOVE_LIE_HIT_LAST ) ) {
		p->lying = 1 ;
	} else {
		p->lying = 0 ;
	}
	no = p->motion & MOTION_NO ;
	if( p->motion < MOTION_COMMON ) {
		if( p->move_from == 1 ) tbl = slot_get( pl ^ 1, MD_SCRIPT ) ;
		else tbl = slot_get( pl, MD_SCRIPT ) ;
	} else {
		tbl = common_script ;
	}
	mot_script[pl] = tbl[no] ;
	if( *mot_script[pl] == MC_MARK ) mot_script[pl]++ ;
	step_kind_old[pl] = step_kind[pl] ;
	step_kind[pl] = 0 ;
	step_rate[pl] = 0.0F ;
	if( *mot_script[pl] == MC_SET ) {
		mot_script[pl]++ ;
		mot_no[pl] = *mot_script[pl]++ ;
		mot_top[pl] = *mot_script[pl]++ ;
	} else if( *mot_script[pl] == MC_SET_FOOT ) {
		mot_script[pl]++ ;
		mot_script[pl]++ ;
		mot_no[pl] = *mot_script[pl]++ ;
		mot_top[pl] = *mot_script[pl]++ ;
		foot_on = 1 ;
	} else if( *mot_script[pl] == MC_STEP ) {
		mot_script[pl] += 2 ;
		mot_no[pl] = *mot_script[pl]++ ;
		mot_script[pl]++ ;
		step_kind[pl] = step_set( pl ) ;
	}
	p->move_new = 0 ;
	if( p->act == ACT_STAND ) {
		if( p->move == MOVE_GUARD && p->crouch == 1 ) step_kind[pl] = step_set( pl ) ;
		if( p->move == MOVE_GUARD_LOW && p->crouch == 0 ) step_kind[pl] = step_set( pl ) ;
	}
	if( !foot_on ) {
		if( p->foot ) move_foot[pl] = -1 ;
		else move_foot[pl] = +1 ;
	}
	if( fight_stat == FS_END || fight_stat == FS_RESULT ) {
		if( pl != win_pl && p->chr == ZACK && pose_eff_shine_ck( pl, EFF_SHINE ) ) {
			Sint32 kind = pose_eff_set( pl, EFF_SHINE_OFF ) ;

			rec_pose_eff_set( pl, kind ) ;
		}
	}
	kasumi_put[pl] = 0 ;
	/* a motion that faces the other way */
	if( p->chr == KASUMI && p->motion == 0x101 && p->move_from == 0 ) {
		kasumi_put[pl] = 1 ;
		kasumi_put_ang[pl] = pl_info[pl ^ 1].move_ang ;
		p->ang += 0x8000 ;
	}
	if( p->act == ACT_ATT && ( p->move == MOVE_GETUP_ATT || p->move == MOVE_GETUP_ATT_LOW ) ) {
		if( move_foot[pl] == +1 ) ang = joint_turn_tbl[mot_move_old[pl] - MOVE_GETUP_TOP] ;
		else ang = -joint_turn_tbl[mot_move_old[pl] - MOVE_GETUP_TOP] ;
		joint_turn( pl, ang ) ;
		limb_turn( pl, -ang ) ;
		ang += p->ang ;
		p->move_ang = p->dir = p->ang = ang ;
	} else {
		p->move_ang = p->dir = p->ang ;
	}
}

/* turns the waist and the ends of the limbs by ang about the upright; the chest and the head go with the waist */
void joint_turn( Sint32 pl, Sint32 ang )
{
	JOINT *j = &joint[pl][2] ;
	Sint32 i ;

	for( i = 2 ; i < 7 ; i++, j++ ) {
		nlUnitMatrix() ;
		mtx_rot_y( -ang ) ;
		mtx_rot_z( j->z ) ;
		mtx_rot_y( j->y ) ;
		mtx_rot_x( j->x ) ;
		joint_ang_get( j ) ;
	}
}

/* the angles the current matrix is turned by */
void joint_ang_get( JOINT *j )
{
	register Float *m ;
	Float x ;
	Float y ;
	Float len ;

	mtx_store_d( &joint_mtx ) ;
	m = joint_mtx.m[0] ;
	j->x = fatan2( m[6], m[10] ) ;
	j->z = fatan2( m[1], m[0] ) ;
	m = joint_mtx.m[0] ;
	x = m[6] ;
	y = m[10] ;
	len = _builtin_sqrtf( x * x + y * y ) ;
	j->y = -fatan2( m[2], len ) ;
}

/* turns the hands and feet by ang about the upright */
void limb_turn( Sint32 pl, Sint32 ang )
{
	LIMB *l ;
	Sint32 i ;

	nlUnitMatrix() ;
	mtx_rot_y( ang ) ;
	l = limb[pl] ;
	for( i = 0 ; i < LIMB_MAX ; l++, i++ ) {
		vec_calc( &l->pos, &l->pos ) ;
		l->ang_y += ang ;
	}
}

/* a fighter that is struck or thrown has its voice and its face free again */
void mot_voice( Sint32 pl )
{
	PL_INFO *p ;

	if( cont_on && ( pl ^ 1 ) == win_pl ) return ;
	p = &pl_info[pl] ;
	if( p->act == ACT_HIT || p->act == ACT_STUN || p->act == ACT_THROWN || p->act == ACT_HELD || p->act == ACT_DOWN_HIT ) {
		snd_chr_voice( pl, pl_info[pl].chr ) ;
		rec_voice_set( pl ) ;
		voice_off[pl] = 0 ;
		face_lock[pl] = 0 ;
	}
}

/* the character's sound of a strength of 1 to 5 */
void chr_se1_set( Sint32 pl, Sint16 no )
{
	PL_INFO *p = &pl_info[pl] ;
	Sint32 se ;

	if( no <= 0 || no > 5 ) no = 0 ;
	else no = no - 1 ;
	se = chr_se1[p->chr][no].se ;
	if( se != SE_NONE ) mot_se( pl, se ) ;
}

void chr_se2_set( Sint32 pl, Sint16 no )
{
	PL_INFO *p = &pl_info[pl] ;
	Sint32 se ;

	if( no <= 0 || no > 5 ) no = 0 ;
	else no = no - 1 ;
	se = chr_se2[p->chr][no].se ;
	if( se != SE_NONE ) mot_se( pl, se ) ;
}

/* clears what the motion before has set */
void mot_work_clr( Sint32 pl )
{
	PL_INFO *p ;

	mix_timed_on[pl] = 1 ;
	do {
		if( pl_info[pl].act == ACT_STAND ) {
			Uint16 move = pl_info[pl].move ;

			if( move == MOVE_STAND || move == MOVE_CROUCH ) break ;
			if( move == MOVE_GUARD || move == MOVE_GUARD_LOW ) break ;
			if( pl_info[pl].chr == HAYABUSA ) {
				if( move == HAYABUSA_STANCE ) break ;
			}
			if( pl_info[pl].chr == HELENA ) {
				if( move == HELENA_STANCE ) break ;
			}
		}
		mix_fix_limb[pl] = 0 ;
		mix_time_new[pl] = 0 ;
	} while( 0 ) ;
	if( pl_info[pl].act == ACT_DOWN || pl_info[pl].act == ACT_STAND ) {
		waist_carry[0].mode = WC_NONE ;
		waist_carry[1].mode = WC_NONE ;
	}
	mot_turn_deg[pl] = -1 ;
	look_mot[pl] = LOOK_MOT_NONE ;
	look_hold[pl] = 0 ;
	pos_ease[pl].on = 0 ;
	mot_loop[pl] = LOOP_NONE ;
	hand_shape[pl][0] = 0 ;
	hand_shape[pl][1] = 0 ;
	hand_shape_set( pl, HAND_BOTH, 0, -1 ) ;
	waist_ang_hold[pl] = 0 ;
	skel_ang_hold[pl] = 0 ;
	unk_0C258954[pl] = 0.0F ;
	pose_on[pl] = PO_NONE ;
	thrown_free[pl] = 0 ;
	thrown_land[pl] = 0 ;
	mot_turn_off[pl] = 0 ;
	bounce_slow[pl] = 0 ;
	turn_pose[pl] = 0 ;
	throw_hit_no[pl] = 0 ;
	frame_max[pl] = 0 ;
	mot_restart[pl] = 0 ;
	mot_cut[pl] = 0 ;
	fade_on[pl] = 0 ;
	fade_rate[pl] = 1.0F ;
	fade_add[pl] = 0.0F ;
	if( face_lock[pl] == 0 ) {
		face_set( pl, 0 ) ;
		face_no[pl] = 0 ;
	}
	p = &pl_info[pl] ;
	if( p->chr == BANKOTSUBOU && ( p->act != ACT_STAND || p->move < MOVE_ROUND || p->move > MOVE_ROUND_LAST ) ) {
		wing_mode_set( p->slot, WING_FOLD, 20 ) ;
		rec_wing_set( pl, 20, WING_FOLD ) ;
	}
}

/* an attack or a hold out of a stand: the mix lasts until it is due to hit */
Sint32 mix_timed_ck( Sint32 pl )
{
	Sint32 ret = 0 ;
	PL_INFO *p = &pl_info[pl] ;

	if( mot_act_old[pl] == ACT_STAND ) {
		if( p->act == ACT_ATT || p->act == ACT_AIR_ATT || p->act == ACT_DOWN_ATT ) ret = 1 ;
		if( p->act == ACT_HOLD || p->act == ACT_THROW_TRY ) ret = 1 ;
	}
	return ret ;
}

/* how many frames the new move's motion is mixed with the old one's pose */
Sint32 mix_time_get( Sint32 pl )
{
	Uint16 move, old ;
	Uint8 act, act_old ;

	if( step_kind[pl] ) {
		if( step_time[pl] != 0 ) {
			mix_from[pl] = STEP_TIME + 1 - step_time[pl] ;
			mix_to[pl] = mot_top[pl] ;
			mix_kind[pl] = MIX_STEP ;
			mix_on[pl] = 1 ;
		}
		return step_time[pl] ;
	}
	move = pl_info[pl].move ;
	old = mot_move_old[pl] ;
	act = pl_info[pl].act ;
	act_old = mot_act_old[pl] ;
	if( act != ACT_STAND || act_old != ACT_STAND ) {
		if( act == ACT_STAND ) {
			if( act_old == ACT_GUARD ) return 7 ;
			if( move == MOVE_GUARD || move == MOVE_GUARD_LOW ) {
				if( mix_time_new[pl] == 0 ) return 5 ;
			}
			if( act_old == ACT_OTHER && old >= MOVE_GETUP_TOP && old <= MOVE_GETUP_END ) {
				if( move >= MOVE_FREE_WAY && move <= MOVE_FREE_WAY_END ) return 7 ;
			}
			if( act_old == ACT_JUMP && ( old == MOVE_JUMP_FRONT || old == MOVE_JUMP || old == MOVE_JUMP_BACK ) ) {
				if( move >= MOVE_FREE_WAY && move <= MOVE_FREE_WAY_END ) return 3 ;
			}
		}
		if( pl_info[pl].chr == AYANE && act == ACT_OTHER && move == AYANE_SLOW_IN ) return 5 ;
		if( pl_info[pl].chr == HELENA ) {
			if( act == ACT_OTHER && move == HELENA_EVADE_IN ) return 5 ;
			if( act == ACT_OTHER && move == HELENA_EVADE ) return 3 ;
		}
		return 0 ;
	}
	if( old == MOVE_APPEAR ) return 4 ;
	if( move == MOVE_GUARD ) {
		if( old >= MOVE_ROUND_STOP && old <= MOVE_ROUND_STOP_END ) return 3 ;
		return 5 ;
	}
	if( move == MOVE_GUARD_LOW ) return 5 ;
	if( move == MOVE_BACK_GUARD || move == MOVE_BACK_GUARD ) return 3 ;	/* the same twice: MOVE_BACK_GUARD_LOW was probably meant */
	if( old == MOVE_GUARD ) return 5 ;
	if( old == MOVE_GUARD_LOW ) return 5 ;
	if( pl_info[pl].chr == AYANE ) {
		if( old == AYANE_WALK_IN && move == AYANE_WALK_IN ) return 3 ;
		if( move == AYANE_WALK && old != AYANE_WALK ) return 3 ;
		if( old == AYANE_WALK && move != AYANE_WALK ) return 3 ;
	}
	if( pl_info[pl].chr == HELENA ) {
		if( move == HELENA_WALK_IN && old == HELENA_WALK_IN ) return 3 ;
		if( move == HELENA_WALK && old != HELENA_WALK ) return 3 ;
		if( old == HELENA_WALK && move != HELENA_WALK ) return 3 ;
		if( move == HELENA_STANCE_WALK && old != HELENA_STANCE_WALK ) return 3 ;
		if( old == HELENA_STANCE_WALK && move != HELENA_STANCE_WALK ) return 7 ;
		if( move == HELENA_STANCE_WALK2 && old != HELENA_STANCE_WALK2 ) return 3 ;
		if( old == HELENA_STANCE_WALK2 && move != HELENA_STANCE_WALK2 ) return 3 ;
	}
	if( move >= MOVE_FREE_WAY && move <= MOVE_FREE_WAY_END ) return 3 ;
	if( move >= MOVE_ROUND && move <= MOVE_ROUND_END ) {
		if( old >= MOVE_FREE_WAY && old <= MOVE_FREE_WAY_END ) return 0 ;
		else if( move != old ) return 3 ;
	}
	if( move >= MOVE_ROUND_STOP && move <= MOVE_ROUND_STOP_END ) return 7 ;
	if( old >= MOVE_ROUND_STOP && old <= MOVE_ROUND_STOP_END ) return 7 ;
	if( old == MOVE_TURNED_FRONT && move != MOVE_TURNED_FRONT ) return 3 ;
	if( move == MOVE_TURNED_FRONT && old != MOVE_TURNED_FRONT ) return 3 ;
	if( old >= MOVE_TURNED_BACK ) return 0 ;
	if( move >= MOVE_TURNED_BACK ) return 0 ;
	return mix_time_tbl[old][move] ;
}

/* a sound of the motion's, which a replay will make again */
void mot_se( Sint32 pl, Sint32 no )
{
	if( join_cnt == 0 ) snd_se( no ) ;
	rec_se_set( pl, no ) ;
}

/* a sound of the motion's on the player's own channel; the character's own sounds, from 0x1000, only with its voice
   on */
void mot_se_ch( Sint32 pl, Uint32 no )
{
	if( voice_off[pl] == 0 || no < 0x1000 ) {
		if( join_cnt == 0 ) snd_se_ch( pl, no ) ;
		rec_se_set( pl, no ) ;
	}
}

/* has player pl at least as much life left as the other? */
Sint32 life_ahead_ck( Sint32 pl )
{
	Sint32 ret = 0 ;

	if( pl_info[pl].life >= pl_info[pl ^ 1].life ) ret = 1 ;
	return ret ;
}

/* the shape of a hand, left and right by the way the motion is played; 2 for both */
void hand_set( Sint32 pl, Sint32 hand, Sint32 shape, Sint32 time )
{
	Uint8 *h ;

	if( move_foot[pl] == -1 ) hand ^= 1 ;
	if( pl_info[pl].chr == BANKOTSUBOU ) {
		if( hand != 0 ) {
			hand_shape[pl][1] = shape ;
			hand_shape_set( pl, 1, shape, time ) ;
		}
	} else {
		if( hand >= HAND_BOTH ) {
			hand_shape[pl][0] = shape ;
			h = hand_shape[pl] ;
			h[1] = shape ;
			hand = HAND_BOTH ;
		} else {
			hand_shape[pl][hand] = shape ;
		}
		hand_shape_set( pl, hand, shape, time ) ;
	}
}

/* does what the script has up to the frame the motion starts at */
void mot_script_skip( Sint32 pl )
{
	if( mot_top[pl] >= mot_wait[pl] && mot_wait[pl] != -1 ) {
		mot_skip = 1 ;
		while( *mot_script[pl] != MC_END_ALL ) {
			if( *mot_script[pl] == MC_WAIT ) {
				mot_script[pl]++ ;
				if( mot_top[pl] < *mot_script[pl] ) {
					mot_wait[pl] = *mot_script[pl]++ ;
					break ;
				}
				mot_script[pl]++ ;
			} else {
				mot_script_run( pl ) ;
			}
		}
		if( *mot_script[pl] == MC_END_ALL ) mot_wait[pl] = -1 ;
	}
	mot_skip = 0 ;
}

/* does the script's commands up to the next frame it waits for */
void mot_script_run( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Sint32 i ;
	Sint16 time ;

next:
	if( *mot_script[pl] == MC_MARK ) {
		mot_script[pl]++ ;
		goto next ;
	}
	if( *mot_script[pl] == MC_END_ALL ) return ;
	switch( *mot_script[pl] ) {
	case MC_SET:
		mot_script[pl]++ ;
		mot_no[pl] = *mot_script[pl]++ ;
		mot_top[pl] = *mot_script[pl]++ ;
		goto next ;
	case MC_WAIT:
		if( mot_skip == 1 ) return ;
		mot_script[pl]++ ;
		mot_wait[pl] = *mot_script[pl]++ ;
		break ;
	case MC_SPEED:
		mot_script[pl]++ ;
		mot_speed[pl] = *mot_script[pl] * 0.1F ;
		mot_script[pl]++ ;
		goto next ;
	case MC_SE:
		mot_script[pl]++ ;
		{
			Uint32 no = *mot_script[pl]++ ;

			mot_se_ch( pl, no ) ;
		}
		goto next ;
	case MC_ATT_ON:
		att_on[pl] = 1 ;
		mot_script[pl]++ ;
		att_part_set( pl, 1 ) ;
		goto next ;
	case MC_ATT_OFF:
		p->part = PT_END ;
		mot_script[pl]++ ;
		att_on[pl] = 0 ;
		goto next ;
	case MC_SLAM:
		mot_script[pl]++ ;
		p->slam = SLAM_FLOOR ;
		goto next ;
	case MC_STOP:
		mot_script[pl]++ ;
		mot_stop[pl] = 1 ;
		break ;
	case MC_MIX:
		mot_script[pl]++ ;
		if( mot_skip == 0 ) mix_time[pl] = *mot_script[pl]++ ;
		else mot_script[pl]++ ;
		goto next ;
	case MC_CANCEL:
		p->move_stat = MV_CANCEL ;
		mot_script[pl]++ ;
		goto next ;
	case MC_FOOT:
		mot_script[pl]++ ;
		p->foot ^= 1 ;
		mot_script[pl]++ ;
		goto next ;
	case MC_WAIST_HOLD:
		mot_script[pl]++ ;
		waist_ang_hold[pl] = 1 ;
		goto next ;
	case MC_HEAD_DOWN:
		mot_script[pl]++ ;
		p->head_down = *mot_script[pl] ;
		mot_script[pl]++ ;
		goto next ;
	case MC_TURN:
		mot_script[pl]++ ;
		if( +1 == move_foot[pl] ) {
			p->move_ang += (Sint32)( DEG_F( *mot_script[pl] ) ) ;
			p->dir += (Sint32)( DEG_F( *mot_script[pl] ) ) ;
		} else {
			p->move_ang -= (Sint32)( DEG_F( *mot_script[pl] ) ) ;
			p->dir -= (Sint32)( DEG_F( *mot_script[pl] ) ) ;
		}
		mot_script[pl]++ ;
		goto next ;
	case MC_THROW_HIT:
		mot_script[pl]++ ;
		throw_hit_no[pl]++ ;
		p->hit_no = throw_hit_no[pl] ;
		goto next ;
	case MC_CUT:
		mot_script[pl]++ ;
		mot_cut[pl] = 1 ;
		break ;
	case MC_CROUCH:
		mot_script[pl]++ ;
		crouch_swap[pl] = !crouch_swap[pl] ;
		goto next ;
	case MC_JUMP_PART:
		mot_script[pl]++ ;
		p->jump_part = *mot_script[pl] ;
		mot_script[pl]++ ;
		goto next ;
	case MC_TURN_POSE:
		mot_script[pl]++ ;
		turn_pose[pl] = *mot_script[pl] ;
		mot_script[pl]++ ;
		goto next ;
	case MC_CAMERA_ON:
		mot_script[pl]++ ;
		if( p->disp ) camera_shake_set( camera_no(), SHAKE_LONG ) ;
		rec_camera_set( pl, 1 ) ;
		goto next ;
	case MC_FACE:
		mot_script[pl]++ ;
		if( face_lock[pl] == 0 ) {
			face_no[pl] = *mot_script[pl]++ ;
			face_set( pl, face_no[pl] ) ;
		}		/* Tecmo's slip: with the face locked its number isn't passed over, and is taken for a command */
		goto next ;
	case MC_HOLD:
		mot_script[pl]++ ;
		mot_hold[pl] = *mot_script[pl] ;
		mot_script[pl]++ ;
		goto next ;
	case MC_LOOP_ON:
		mot_script[pl]++ ;
		mot_loop[pl] = LOOP_ON ;
		goto next ;
	case MC_SLAM_WALL:
		mot_script[pl]++ ;
		p->slam = SLAM_WALL ;
		goto next ;
	case MC_TURN_BACK:
		turn_back_on[pl] = 1 ;
		p->ang += 0x8000 ;
		mot_script[pl]++ ;
		goto next ;
	case MC_FREE:
		mot_script[pl]++ ;
		free_set[pl] = 1 ;
		goto next ;
	case MC_HOLD_OK_ON:
		mot_script[pl]++ ;
		hold_ok_on[pl] = 1 ;
		goto next ;
	case MC_HOLD_OK_OFF:
		mot_script[pl]++ ;
		p->hold_ok = 0 ;
		hold_ok_on[pl] = 0 ;
		goto next ;
	case MC_LYING_ON:
		mot_script[pl]++ ;
		p->lying = 1 ;
		goto next ;
	case MC_LYING_OFF:
		mot_script[pl]++ ;
		p->lying = 0 ;
		goto next ;
	case MC_FALL:
		mot_script[pl]++ ;
		p->fall = *mot_script[pl] ;
		mot_script[pl]++ ;
		goto next ;
	case MC_BODY_PART:
		mot_script[pl]++ ;
		body_part_set( pl, *mot_script[pl] ) ;
		mot_script[pl]++ ;
		goto next ;
	case MC_ATT_PART:
		mot_script[pl]++ ;
		att_on[pl] = 1 ;
		att_part_set( pl, *mot_script[pl] ) ;
		mot_script[pl]++ ;
		goto next ;
	case MC_HIT_SE:
		mot_script[pl]++ ;
		hit_se[pl] = *mot_script[pl] ;
		mot_script[pl]++ ;
		goto next ;
	case MC_OPP_SE:
		mot_script[pl]++ ;
		{
			Sint16 no ;

			if( ( p->hit_kind == HIT_COUNTER || p->hit_kind == HIT_LOW_COUNTER
					|| p->hit_kind == HIT_COUNTER_BACK || p->hit_kind == HIT_LOW_COUNTER_BACK )
					&& p->act != ACT_DOWN_HIT ) no = counter_se[pl ^ 1] ;
			else no = hit_se[pl ^ 1] ;
			mot_se( pl, no ) ;
		}
		goto next ;
	case MC_JUMP_PART2:
		mot_script[pl]++ ;
		p->jump_part = *mot_script[pl] ;
		mot_script[pl]++ ;
		goto next ;
	case MC_FRAME_MAX:
		mot_script[pl]++ ;
		frame_max[pl] = *mot_script[pl] ;
		mot_script[pl]++ ;
		goto next ;
	case MC_MIX_TIMED:
		mot_script[pl]++ ;
		mix_timed_on[pl] = *mot_script[pl]++ ;
		goto next ;
	case MC_TURN_MOVE:
		mot_script[pl]++ ;
		if( +1 == move_foot[pl] ) {
			p->move_ang += (Sint32)( DEG_F( *mot_script[pl] ) ) ;
		} else {
			p->move_ang -= (Sint32)( DEG_F( *mot_script[pl] ) ) ;
		}
		mot_script[pl]++ ;
		goto next ;
	case MC_TURN_DIR:
		mot_script[pl]++ ;
		if( +1 == move_foot[pl] ) {
			p->dir += (Sint32)( DEG_F( *mot_script[pl] ) ) ;
		} else {
			p->dir -= (Sint32)( DEG_F( *mot_script[pl] ) ) ;
		}
		mot_script[pl]++ ;
		goto next ;
	case MC_BOUNCE:
		mot_script[pl]++ ;
		bounce_slow[pl] = *mot_script[pl]++ ;
		goto next ;
	case MC_TURN_ON:
		turn_set[pl] = 1 ;
		mot_script[pl]++ ;
		mot_script[pl]++ ;
		goto next ;
	case MC_TURN_OFF:
		p->turn_on = 0 ;
		mot_script[pl]++ ;
		turn_set[pl] = 0 ;
		goto next ;
	case MC_MOT_TURN_OFF:
		mot_script[pl]++ ;
		mot_turn_off[pl] = 1 ;
		goto next ;
	case MC_COUNTER_SE:
		mot_script[pl]++ ;
		counter_se[pl] = *mot_script[pl] ;
		mot_script[pl]++ ;
		goto next ;
	case MC_HAND:
		mot_script[pl]++ ;
		{
			Sint16 hand = *mot_script[pl]++ ;
			Sint16 shape = *mot_script[pl]++ ;

			hand_set( pl, hand, shape, -1 ) ;
		}
		goto next ;
	case MC_NOP_2F:
		mot_script[pl]++ ;
		mot_script[pl]++ ;
		goto next ;
	case MC_END:
		mot_end_set( pl ) ;
		mot_script[pl]++ ;
		goto next ;
	case MC_FACE_LOCK:
		mot_script[pl]++ ;
		face_lock[pl] = *mot_script[pl]++ ;
		goto next ;
	case MC_TURN_ANG:
		mot_script[pl]++ ;
		p->ang += (Sint32)( DEG_F( *mot_script[pl] ) ) ;
		mot_script[pl]++ ;
		goto next ;
	case MC_FOOT_SWAP:
		mot_script[pl]++ ;
		if( move_foot[pl] == -1 ) move_foot[pl] = +1 ;
		else move_foot[pl] = -1 ;
		goto next ;
	case MC_TOUCH_PART:
		mot_script[pl]++ ;
		touch_part_set( pl, (Uint16)*mot_script[pl] ) ;
		touch_part_on[pl] = 1 ;
		mot_script[pl]++ ;
		goto next ;
	case MC_CAMERA:
		mot_script[pl]++ ;
		{
			Sint16 kind = *mot_script[pl] ;

			if( p->disp ) camera_shake_set( camera_no(), kind ) ;
			rec_camera_set( pl, kind ) ;
		}
		mot_script[pl]++ ;
		goto next ;
	case MC_MIX_ON:
		mot_script[pl]++ ;
		mix_time[pl] = *mot_script[pl]++ ;
		mix_on[pl] = 1 ;
		goto next ;
	case MC_ATT_PART_ON:
		mot_script[pl]++ ;
		att_part_set( pl, *mot_script[pl] ) ;
		mot_script[pl]++ ;
		att_on[pl] = 1 ;
		goto next ;
	case MC_LOOK:
		mot_script[pl]++ ;
		look_mot[pl] = *mot_script[pl]++ ;
		goto next ;
	case MC_CANCEL_KEEP:
		mot_script[pl]++ ;
		p->move_stat = MV_CANCEL ;
		foot_keep_on[pl] = FK_ASK ;
		if( p->act == ACT_HOLD_HIT || p->act == ACT_THROW ) {
			for( i = 0 ; i < PL_MAX ; i++ ) {
				waist_carry[i].x = 0.0F ;
				waist_carry[i].y = 0.0F ;
				waist_carry[i].z = 0.0F ;
				waist_carry[i].time = 0 ;
			}
			waist_carry[0].mode = WC_ASK ;
			waist_carry[1].mode = WC_ASK ;
		}
		goto next ;
	case MC_CANCEL_OFF:
		mot_script[pl]++ ;
		foot_keep_on[pl] = FK_NONE ;
		p->move_stat = MV_PLAY ;
		goto next ;
	case MC_MIX_LEN:
		mot_script[pl]++ ;
		mix_len[pl] = *mot_script[pl]++ ;
		goto next ;
	case MC_UNK_3C:
		mot_script[pl]++ ;
		unk_0C258954[pl] = *mot_script[pl] / 10.0F ;
		mot_script[pl]++ ;
		goto next ;
	case MC_UNK_3D:
		mot_script[pl]++ ;
		unk_0C258954[pl] = -( *mot_script[pl] * 0.1F ) ;
		mot_script[pl]++ ;
		goto next ;
	case MC_NOP_3E:
		mot_script[pl]++ ;
		mot_script[pl]++ ;
		goto next ;
	case MC_CHR_SE:
		mot_script[pl]++ ;
		{
			Sint16 no = *mot_script[pl]++ ;

			mot_se_ch( pl, chr_se[p->chr][no] ) ;
		}
		goto next ;
	case MC_NOP_40:
		mot_script[pl]++ ;
		mot_script[pl]++ ;
		goto next ;
	case MC_NOP_41:
		mot_script[pl]++ ;
		mot_script[pl]++ ;
		mot_script[pl]++ ;
		goto next ;
	case MC_FACE_SET:
		mot_script[pl]++ ;
		{
			Sint16 no = *mot_script[pl]++ ;

			if( face_lock[pl] == 0 ) if( no >= 0 ) {
				no = face_tbl[no] ;
				face_no[pl] = no ;
				face_set( pl, no ) ;
			}
		}
		goto next ;
	case MC_WAIST_HOLD_CHG:
		waist_ang_hold[pl] ^= 1 ;
		mot_script[pl]++ ;
		goto next ;
	case MC_SKEL_HOLD_CHG:
		skel_ang_hold[pl] ^= 1 ;
		mot_script[pl]++ ;
		goto next ;
	case MC_TURN_MIX:
		mot_script[pl]++ ;
		mot_turn_deg[pl] = *mot_script[pl]++ ;
		mix_time_new[pl] = *mot_script[pl]++ ;
		next_fix_limb[pl] = FIX_LEG ;
		goto next ;
	case MC_LOOP:
		mot_script[pl]++ ;
		mot_loop[pl] = *mot_script[pl]++ ;
		goto next ;
	case MC_FIX_LIMB:
		mot_script[pl]++ ;
		mix_fix_limb[pl] = next_fix_limb[pl] = *mot_script[pl]++ ;
		goto next ;
	case MC_MOVE_NEXT:
		mot_script[pl]++ ;
		throw_hit_no[pl] = 0 ;
		p->hit_no = 0 ;
		p->part = PT_START ;
		p->move++ ;
		att_hit_done[pl] = 0 ;
		goto next ;
	case MC_POSE_EFF:
		mot_script[pl]++ ;
		rec_pose_eff_set( pl, (Sint16)pose_eff_set( pl, *mot_script[pl] ) ) ;
		mot_script[pl]++ ;
		goto next ;
	case MC_FADE_IN:
		mot_script[pl]++ ;
		time = *mot_script[pl]++ ;
		if( time > 0 ) {
			if( fade_on[pl] == 0 ) fade_rate[pl] = 0.0F ;
			fade_add[pl] = ( 1.0F - fade_rate[pl] ) / time ;
		} else {
			fade_rate[pl] = 1.0F ;
			fade_add[pl] = 0.0F ;
		}
		fade_on[pl] = 1 ;
		goto next ;
	case MC_FADE_OUT:
		mot_script[pl]++ ;
		time = *mot_script[pl]++ ;
		if( time > 0 ) {
			if( fade_on[pl] == 0 ) fade_rate[pl] = 1.0F ;
			fade_add[pl] = ( 0.0F - fade_rate[pl] ) / time ;
		} else {
			fade_rate[pl] = 0.0F ;
			fade_add[pl] = 0.0F ;
		}
		fade_on[pl] = 1 ;
		goto next ;
	case MC_HAND_TIME:
		mot_script[pl]++ ;
		{
			Sint16 hand = *mot_script[pl]++ ;
			Sint16 shape = *mot_script[pl]++ ;

			time = *mot_script[pl]++ ;
			hand_set( pl, hand, shape, time ) ;
		}
		goto next ;
	case MC_POSE:
		mot_script[pl]++ ;
		if( pose_chr[p->chr] & 1 ) {
			pose_no[pl] = *mot_script[pl]++ ;
			time = *mot_script[pl]++ ;
			if( time > 0 ) {
				pose_rate_add[pl] = 1.0F / ( time + 1 ) ;
				pose_rate[pl] = 0.0F ;
			} else {
				pose_rate_add[pl] = 0.0F ;
				pose_rate[pl] = 1.0F ;
			}
			pose_on[pl] = PO_NEW ;
		} else {
			mot_script[pl] += 2 ;
		}
		goto next ;
	case MC_THROWN_FREE:
		thrown_free[pl] = 1 ;
		mot_script[pl]++ ;
		goto next ;
	case MC_THROWN_LAND:
		thrown_land[pl] = 1 ;
		mot_script[pl]++ ;
		goto next ;
	case MC_TURN_BACK_NEXT:
		turn_back_next[pl] = 1 ;
		mot_script[pl]++ ;
		goto next ;
	case MC_CHR_SE2:
		mot_script[pl]++ ;
		{
			Sint16 no = *mot_script[pl]++ ;

			chr_se2_set( pl, no ) ;
		}
		goto next ;
	case MC_CHR_SE1:
		mot_script[pl]++ ;
		{
			Sint16 no = *mot_script[pl]++ ;

			chr_se1_set( pl, no ) ;
		}
		goto next ;
	case MC_WING:
		mot_script[pl]++ ;
		{
			Sint16 mode = *mot_script[pl]++ ;

			time = *mot_script[pl]++ ;
			wing_mode_set( p->slot, mode, time ) ;
			rec_wing_set( pl, time, mode ) ;
		}
		goto next ;
	case MC_CROUCH_ON:
		mot_script[pl]++ ;
		p->crouch = 1 ;
		goto next ;
	case MC_VOICE_OFF:
		mot_script[pl]++ ;
		{
			Sint16 off = *mot_script[pl]++ ;

			if( 0 ) if( voice_off[pl] == 0 ) voice_off[pl] = off ;	/* switched off, a guess; forced */
			if( voice_off[pl] == 0 || off == 0 ) voice_off[pl] = off ;
		}
		goto next ;
	case MC_AHEAD_SE:
		mot_script[pl]++ ;
		{
			Uint32 no = *mot_script[pl]++ ;

			if( life_ahead_ck( pl ) ) mot_se_ch( pl, no ) ;
		}
		goto next ;
	case MC_POS_EASE:
		mot_script[pl]++ ;
		time = *mot_script[pl] ;
		if( time == 0 ) {
			pos_ease[pl].on = 0 ;
		} else if( wall_pushed[pl] == 0 ) {
			pos_ease[pl].on = 1 ;
			pos_ease[pl].time = time ;
		}
		mot_script[pl]++ ;
		goto next ;
	case MC_CHR_VOICE:
		mot_script[pl]++ ;
		{
			Sint16 no = *mot_script[pl]++ ;

			mot_se_ch( pl, chr_voice[p->chr][no] ) ;
		}
		goto next ;
	case MC_TURN_DEG:
		mot_script[pl]++ ;
		mot_turn_deg[pl] = *mot_script[pl]++ ;
		goto next ;
	case MC_GAZE:
		mot_script[pl]++ ;
		{
			Sint16 no = *mot_script[pl]++ ;

			gaze_start( pl, no ) ;
		}
		goto next ;
	case MC_LOOK_HOLD:
		mot_script[pl]++ ;
		look_hold[pl] = *mot_script[pl]++ ;
		goto next ;
	case MC_THROW_OK_ON:
		mot_script[pl]++ ;
		throw_ok_on[pl] = 1 ;
		goto next ;
	case MC_THROW_OK_OFF:
		mot_script[pl]++ ;
		p->throw_ok = 0 ;
		throw_ok_on[pl] = 0 ;
		goto next ;
	case MC_AHEAD_FACE:
		mot_script[pl]++ ;
		{
			Sint16 no = *mot_script[pl]++ ;

			if( face_lock[pl] == 0 ) if( no >= 0 && life_ahead_ck( pl ) ) {
				no = face_tbl[no] ;
				face_no[pl] = no ;
				face_set( pl, no ) ;
			}
		}
		goto next ;
	case MC_NOP_7781:
		mot_script[pl]++ ;
		mot_script[pl]++ ;
		goto next ;
	case MC_NOP_7782:
		mot_script[pl]++ ;
		mot_script[pl]++ ;
		mot_script[pl]++ ;
		goto next ;
	default:
		break ;
	}
}
