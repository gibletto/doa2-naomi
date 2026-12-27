/* The task that moves the fighters' bodies: it starts their models afresh, runs their motions, joins a fight on to
   the scene before it, and puts their bones in place. The screens that show a fighter on its own are served too. */

#include "types.h"
#include "sega.h"
#include "chr_id.h"
#include "task.h"
#include "gamenow.h"
#include "player.h"
#include "movedata.h"
#include "matrix.h"
#include "model.h"
#include "joint.h"
#include "partner.h"
#include "pldraw.h"
#include "plfly.h"
#include "plmorph.h"
#include "plbody.h"
#include "motion.h"
#include "pllook.h"
#include "poseeff.h"
#include "replay.h"
#include "fight.h"
#include "sound.h"
#include "stgnow.h"
#include "angle.h"

#pragma inline( pl_show_pose )
#pragma inline( pl_show_draw )

/* how a fight goes on from the scene before it: a row of scene_link_tbl */
#define LINK_SCENE	0
#define LINK_CHR	1		/* who should stand on side 0: if somebody else does, the sides change places */
#define LINK_CHR2	2		/* and on side 1 */
#define LINK_TIME	3		/* the frames the mix into the first motion takes */
#define LINK_TURN	4		/* how far each side has to turn, in degrees */
#define LINK_SIZE	6

#define SCENE_LINK_MAX	8

static Sint8 scene_link_tbl[SCENE_LINK_MAX][LINK_SIZE] = {
	{ 99, 0, 0, 0, 0, 0 },		/* none */
	{ 10, HELENA, AYANE, 10, 0, -45 },
	{ 15, HAYABUSA, KASUMI, 15, -85, -10 },
	{ 17, EIN, HELENA, 15, 0, -20 },
	{ 51, AYANE, EIN, 10, -10, 0 },
	{ 52, HAYABUSA, EIN, 5, 0, 0 },
	{ 46, ZACK, TINA, 10, 0, 0 },
	{ 45, ZACK, LEON, 10, 0, 0 },
} ;

/* the bodies' task */
void pl_bone_task( void )
{
	pl_bone_init() ;
	bone_mode_old = 0xFF ;
	while( 1 ) {
		task_sleep( 1 ) ;
		pl_bone_start() ;
		if( fight_stat != FS_REPLAY ) {
			if( game_hold == 0 ) {
				pl_motion_main( 0 ) ;
				pl_motion_main( 1 ) ;
				touch_part_main() ;
			}
		}
		else replay_read() ;
		waist_step( 0 ) ;
		waist_step( 1 ) ;
		if( fight_stat != FS_REPLAY && game_hold == 0 ) {
			if( !conte_on || conte_fight ) {
				body_push_main() ;
				body_near_fit() ;
			}
			ground_fit() ;
		}
		skel_set( 0 ) ;
		skel_set( 1 ) ;
		if( tag_work.on ) partner_main() ;
		if( fight_stat != FS_REPLAY && game_hold == 0 ) wall_push_main() ;
		bone_pos_set( 0 ) ;
		bone_pos_set( 1 ) ;
		pl_bone_end() ;
	}
}

/* nobody is shown yet: every bone at the origin */
void pl_bone_init( void )
{
	Sint32 pl, i ;

	bone_reset = BR_NOW ;
	for( pl = 0 ; pl < PL_MAX ; pl++ ) {
		chr_shown[pl].chr = CHR_NONE ;
		chr_shown[pl].costume = 0xFF ;
		nlUnitMatrix() ;
		for( i = 0 ; i < BONE_MAX ; i++ ) {
			mtx_store_d( &bone_mtx[pl][i] ) ;
			bone_pos[pl][i][VEC_X] = 0.0F ;
			bone_pos[pl][i][VEC_Y] = 0.0F ;
			bone_pos[pl][i][VEC_Z] = 0.0F ;
		}
	}
	scene_link_on = 0 ;
	scene_keep = 0 ;
	partner_init() ;
}

/* the start of a frame: a fighter who has changed gets its body, and a new fight begins afresh, or from the pose
   the scene before it left them in */
void pl_bone_start( void )
{
	Sint32 pl, reset ;

	scene_link_ck() ;
	for( pl = 0 ; pl < PL_MAX ; pl++ ) {
		if( chr_shown[pl].chr != pl_info[pl].chr || chr_shown[pl].costume != pl_info[pl].costume ) {
			mot_pl_init( pl ) ;
			chr_shown[pl].chr = pl_info[pl].chr ;
			chr_shown[pl].costume = pl_info[pl].costume ;
		}
	}
	reset = bone_reset ;
	if( reset == BR_NOW || fight_stat == FS_LOAD || fight_stat == FS_START ) {
		if( reset != BR_NONE ) {
			if( !scene_keep ) mot_init() ;
			else scene_link_set() ;
			bone_reset = BR_NONE ;
			bone_time = 0 ;
			scene_keep = 0 ;
		}
	}
	else bone_reset = BR_NEXT ;
	replay_main() ;
	look_other() ;
}

/* the end of a frame */
void pl_bone_end( void )
{
	Sint32 pl ;
	PL_INFO *p ;

	if( game_hold == 0 ) {
		if( fight_stat <= FS_END ) replay_write() ;
		for( pl = 0 ; pl < PL_MAX ; pl++ ) {
			p = &pl_info[pl] ;
			voice_off[pl] = ( voice_off[pl] > 0 ) ? voice_off[pl] - 1 : 0 ;
			face_lock[pl] = ( face_lock[pl] > 0 ) ? face_lock[pl] - 1 : 0 ;
			mot_frame_end( pl ) ;
			ang_old[pl] = p->ang ;
		}
		if( bone_time < 64 ) bone_time++ ;
	}
	bone_mode_old = fight_stat ;
}

/* a frame of a player's motion: the mix into it while that lasts, then the motion itself */
void pl_motion_main( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;

	if( p->move_new ) mot_hold[pl] = 0 ;
	if( mot_hold[pl] == 0 ) {
		if( p->move_stat == MV_CANCEL && foot_keep_on[pl] == FK_NONE ) p->move_stat = MV_PLAY ;
		if( mix_time[pl] == 0 || p->move_new ) {
			mix_kind[pl] = 0 ;
			if( mot_wait[pl] == mot_frame[pl] || p->move_new || mot_restart[pl] || mot_waited[pl] != 0 ) mot_start( pl ) ;
			if( mot_loop[pl] > 0 && mot_frame[pl] == FRAME_LOOP && mot_no[pl] == MOT_NONE ) {
				mot_top[pl] = mot_loop[pl] ;
				mot_no[pl] = mot_shown[pl] ;
			}
			if( mot_no[pl] != MOT_NONE ) {
				if( mix_kind[pl] == 0 ) mot_script_skip( pl ) ;
				mot_set( pl, mot_no[pl] ) ;
			}
			script_mark_set( pl ) ;
			if( mix_time[pl] ) {
				mix_set( pl ) ;
				goto mix ;
			}
			else if( mot_loop[pl] != LOOP_STOPPED ) mot_play( pl ) ;
		}
		else if( mix_time[pl] ) {
mix:
			mix_main( pl ) ;
		}
	}
	else {
		mot_hold[pl]-- ;
		if( mot_hold[pl] == 0 ) {
			if( mot_frame[pl] == 0 ) mot_end_set( pl ) ;
		}
	}
	if( !waist_ang_hold[pl] || mot_ended[pl] == 0 ) waist_ang[pl] = pl_info[pl].ang ;
}

/* looks out for a scene that a fight goes on from. The frame after it scene_keep is set, for two frames */
void scene_link_ck( void )
{
	const Sint8 *link ;
	Sint32 i ;

	if( conte_on && !conte_fight ) {
		scene_link_on = 0 ;
		scene_keep = 0 ;
		for( i = 1 ; i <= SCENE_LINK_MAX - 1 ; i++ ) {
			link = scene_link_tbl[i] ;
			if( scene_now == link[LINK_SCENE] ) {
				scene_link_on = 1 ;
				scene_link_no = i ;
				break ;
			}
		}
	}
	else {
		if( scene_skip ) scene_keep = 0 ;
		else if( scene_link_on != 0 ) scene_keep = 2 ;
		else if( scene_keep > 0 ) scene_keep-- ;
		else scene_keep = 0 ;
		scene_link_on = 0 ;
	}
}

/* starts the fight from the scene's last pose: turns the two as they have to stand, and gives each the other's
   pose if they are on the other sides */
void scene_link_set( void )
{
	const Sint8 *link ;
	Sint32 pl, ang, i, t ;
	JOINT *j, *j2 ;
	LIMB *l, *l2 ;
	VECTOR pos ;
	JOINT joint_w ;
	LOOK w ;
	Float y ;

	link = scene_link_tbl[scene_link_no] ;
	for( pl = 0 ; pl <= 1 ; pl++ ) {
		mix_time_new[pl] = link[LINK_TIME] ;
		ang = ( link + LINK_TURN )[pl] ;
		if( ang ) {
			ang = DEG_F( ang ) ;
			skel_ang_keep[pl] += ang ;
			skel_ang[pl] += ang ;
			joint_turn( pl, ang ) ;
			limb_turn( pl, -ang ) ;
		}
		next_fix_limb[pl] = 0 ;
	}
	if( pl_info[0].chr != link[LINK_CHR] ) {
		j = joint[0] ;
		j2 = joint[1] ;
		for( i = 0 ; i < MIX_JOINT_MAX ; j++, j2++, i++ ) {
			joint_w = *j ;
			*j = *j2 ;
			*j2 = joint_w ;
		}
		l = limb[0] ;
		l2 = limb[1] ;
		for( i = 0 ; i < LIMB_MAX ; l++, l2++, i++ ) {
			pos = l->pos ;
			l->pos = l2->pos ;
			l2->pos = pos ;
			t = l->ang_x ;
			l->ang_x = l2->ang_x ;
			l2->ang_x = t ;
			t = l->ang_y ;
			l->ang_y = l2->ang_y ;
			l2->ang_y = t ;
		}
		y = waist_ofs[0].y ;
		waist_ofs[0].y = waist_ofs[1].y ;
		waist_ofs[1].y = y ;
		w = look[0] ;
		look[0] = look[1] ;
		look[1] = w ;
		look[0].ang_y += 0x8000 ;
		look[1].ang_y += 0x8000 ;
	}
}

/* a fighter shown on its own, moved and drawn */
void pl_show( Sint32 pl )
{
	pl_show_pose( pl ) ;
	pl_show_draw( pl ) ;
}

/* the same (not used) */
void pl_show_main( Sint32 pl )
{
	pl_show_pose( pl ) ;
	pl_show_draw( pl ) ;
}

void pl_show_pose( Sint32 pl )
{
	pl_motion_main( pl ) ;
	skel_ang[pl] = ( pl_info[pl].ang + 0x4000 ) & 0xFFFF ;
	skel_set( pl ) ;
}

void pl_show_draw( Sint32 pl )
{
	pl_put( pl ) ;
	pose_eff_main( pl ) ;
}

/* a new fighter to show */
void pl_show_set( Sint32 pl )
{
	SLOT_DRAW *w = &slot_draw[pl_info[pl].slot] ;

	chr_shown[pl].chr = pl_info[pl].chr ;
	chr_shown[pl].costume = pl_info[pl].costume ;
	w->chr = pl_info[pl].chr ;
	w->costume = pl_info[pl].costume ;
	mot_pl_init( pl ) ;
	slot_draw_set( pl, pl_info[pl].slot ) ;
}

/* the start of a frame that shows fighters on their own */
void pl_show_start( void )
{
	Sint32 pl ;

	for( pl = 0 ; pl < PL_MAX ; pl++ ) ;		/* nothing is left to do for each */
	morph_main() ;
	look_other() ;
}

/* the end of a frame that shows fighters on their own */
void pl_show_end( void )
{
	if( bone_time < 240 ) bone_time++ ;
}

void pl_show_init( void )
{
	partner_init() ;
	mot_init() ;
	morph_init() ;
	pose_eff_init() ;
	bone_time = 0 ;
	scene_link_on = 0 ;
	scene_keep = 0 ;
}

/* is player pl making a step in guard? */
Sint32 guard_step_ck( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Sint32 ret = 0 ;

	if( p->act == ACT_STAND ) {
		if( p->move == MOVE_GUARD || p->move == MOVE_GUARD_LOW ) {
			if( step_kind[pl] ) ret = 1 ;
		}
	}
	return ret ;
}
