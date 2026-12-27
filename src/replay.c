/* The replay: each frame of a fight is written down, and a replay reads them back, at any speed and either way,
   with the frames between them mixed. */

#include "types.h"
#include "sega.h"
#include "gamenow.h"
#include "game.h"
#include "player.h"
#include "sound.h"
#include "camera.h"
#include "joint.h"
#include "plmorph.h"
#include "plpos.h"
#include "plwork.h"
#include "plmain.h"
#include "motion.h"
#include "pllook.h"
#include "hitmap.h"
#include "poseeff.h"
#include "replay.h"
#include "plsway.h"
#include "stgnow.h"
#include "angle.h"

REC_FRAME rec_frame[PL_MAX] ;
Sint8 replay_jump ;
Sint8 replay_new ;
Sint8 replay_back ;
Sint8 replay_skipped ;
Sint16 replay_no ;
Sint16 replay_mark ;
Sint16 replay_end ;
Sint16 replay_now_no ;
Sint16 replay_next_no ;
Float replay_rate ;
REPLAY *replay_to ;
REPLAY *replay_now ;
REPLAY *replay_next ;
Sint8 replay_slot ;
Float replay_time_old ;
Uint16 replay_frame_old ;
Uint8 replay_mode_old ;
Uint8 unk_0C25935B[17] ;

#pragma inline( replay_close )
#pragma inline( replay_copy )
#pragma inline( replay_copy_all )
#pragma inline( replay_quiet )
#pragma inline( replay_frame_set )
#pragma inline( rec_clear )
#pragma inline( replay_frame_new )

/* nothing is written yet */
void replay_init( void )
{
	replay_no = 0 ;
	replay_end = 0 ;
	replay_slot = 0 ;
	replay_mode_old = REPLAY_STAT_NONE ;
}

/* the frame a replay shows */
static void replay_frame_set( void )
{
	Sint32 i, on ;
	Sint32 no, next ;

	no = ( replay_no + replay_frame ) % REPLAY_MAX ;
	next = ( replay_no + replay_frame + 1 ) % REPLAY_MAX ;
	replay_now_no = no ;
	replay_now = &REPLAY_BUF[no] ;
	replay_next_no = next ;
	replay_next = &REPLAY_BUF[next] ;
	replay_rate = nlFraction( replay_time ) ;
	on = 1 ;
	do {
		replay_jump = 0 ;
		replay_new = 0 ;
		replay_skipped = 0 ;
		if( replay_now_no == replay_end ) {
			if( replay_frame_old < replay_frame - 1 ) {
				/* Tecmo's slip, 0 for i: what sways starts again on the first fighter, four times, and on no other */
				for( i = 0 ; i < 4 ; i++ ) sway_reset_keep( 0 ) ;
				replay_skipped = 1 ;
			}
			if( replay_frame != replay_frame_old ) replay_new = 1 ;
			replay_back = 0 ;
			on = 0 ;
			break ;
		}
		if( replay_frame_old == REPLAY_FRAME_NONE ) {
			replay_jump = 1 ;
			replay_new = 1 ;
			replay_back = 0 ;
			break ;
		}
		if( replay_time > replay_time_old ) {
			if( replay_frame == replay_frame_old + 1 ) replay_new = 1 ;
			replay_back = 0 ;
			break ;
		}
		if( replay_time < replay_time_old ) {
			if( !replay_back ) {
				for( i = 0 ; i < PL_MAX ; i++ ) snd_chr_voice( i, pl_info[i].chr ) ;
			}
			replay_back = 1 ;
			break ;
		}
		else replay_back = 0 ;
	} while( 0 ) ;
	on = replay_stg_set( on ) ;
	if( !on ) {
		replay_next_no = replay_now_no ;
		replay_next = replay_now ;
	}
	replay_frame_old = replay_frame ;
	replay_time_old = replay_time ;
}

/* what the fighters do in the frame, none of it yet */
static void rec_clear( void )
{
	Sint32 i ;
	REC_FRAME *rec ;

	rec = rec_frame ;
	for( i = 0 ; i <= 1 ; i++, rec++ ) {
		rec->se_num = 0 ;
		rec->voice = 0 ;
		rec->pose_eff = REPLAY_EFF_NONE ;
		rec->wing_mode = REPLAY_EFF_NONE ;
		rec->wing_time = 0 ;
		rec->camera = REPLAY_CAM_NONE ;
	}
	return ;
}

/* the frame to write */
static void replay_frame_new( void )
{
	Sint32 no ;
	REPLAY *r ;

	no = ( replay_no + 1 ) % REPLAY_MAX ;
	replay_no = no ;
	replay_to = &REPLAY_BUF[no] ;
	rec_clear() ;
	r = replay_to ;
	r->stg = stg_bank ;
	r->edge_drop_on = edge_drop_on ;
	r->part = stg_part ;
}

/* the start of a frame: the one a replay is to show, or the one to write */
void replay_main( void )
{
	if( replay_mode_old != fight_stat ) {
		if( fight_stat == FS_REPLAY ) replay_start() ;
		else if( replay_mode_old == FS_REPLAY ) replay_close() ;
		else if( fight_stat == FS_END ) replay_mark = replay_no ;
		replay_mode_old = fight_stat ;
	}
	if( fight_stat == FS_REPLAY ) replay_frame_set() ;
	else if( fight_stat != FS_RESULT && !game_hold ) replay_frame_new() ;
}

/* what a fighter says and shows stops */
static void replay_quiet( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Sint32 slot = p->slot ;

	snd_chr_voice( pl, p->chr ) ;
	pose_eff_clear( pl ) ;
	sway_reset_keep( slot ) ;
}

/* a replay begins */
void replay_start( void )
{
	Sint32 pl ;

	if( game_state == GS_ENTRY ) {
		replay_no = 0 ;
		replay_end = REPLAY_MAX - 1 ;
	}
	else {
		replay_end = replay_no % REPLAY_MAX ;
		replay_no = ( replay_no + 1 ) % REPLAY_MAX ;
	}
	for( pl = 0 ; pl <= 1 ; pl++ ) replay_quiet( pl ) ;
	replay_frame_old = REPLAY_FRAME_NONE ;
	replay_time_old = 0.0F ;
}

/* it is over */
void replay_close( void )
{
	Sint32 pl ;

	for( pl = 0 ; pl <= 1 ; pl++ ) replay_fit( pl ) ;
}

/* the hands and feet turn with the body again, as a motion has them */
void replay_fit( Sint32 pl )
{
	LIMB *l = limb[pl] ;
	Sint32 ang = skel_ang_keep[pl] ;
	Uint32 i ;

	for( i = LIMB_MAX ; i > 0 ; i-- ) {
		l->ang_y -= ang ;
		l++ ;
	}
	face_set( pl, face_no[pl] ) ;
	hand_shape_set( pl, 0, hand_shape[pl][0], 0 ) ;
	hand_shape_set( pl, 1, hand_shape[pl][1], 0 ) ;
}

/* the frame's part of the stage; 0 when it can't be mixed with the next */
Sint32 replay_stg_set( Sint32 on )
{
	REPLAY *r = replay_now ;
	Uint8 change ;
	Uint8 no ;

	no = r->stg ;
	change = 0 ;
	if( stg_bank != no ) {
		on = 0 ;
		change = 1 ;
	}
	stg_bank = no ;
	no = r->part ;
	if( stg_part != no ) change = 1 ;
	stg_part = no ;
	no = r->edge_drop_on ;
	edge_drop_on = no ;
	if( change ) stg_hit_set() ;
	return on ;
}

void replay_write( void )
{
	replay_put( 0 ) ;
	replay_put( 1 ) ;
}

void replay_read( void )
{
	replay_get( 0 ) ;
	replay_get( 1 ) ;
}

/* writes a fighter's part of the frame */
void replay_put( Sint32 pl )
{
	REC_FRAME *rec = &rec_frame[pl] ;
	PL_INFO *p = &pl_info[pl] ;
	REPLAY_BODY *body ;
	REPLAY_POSE *pose ;
	REPLAY_ACT *act ;
	LIMB *l ;
	JOINT *j, *j2 ;
	Float *f ;
	LOOK *lk ;
	Sint16 *s ;
	Uint16 *se ;
	Sint32 *from ;
	Sint32 k ;
	Sint32 i, n ;

	body = &replay_to->body[pl] ;
	body->pos.x = p->x ;
	body->pos.y = p->y ;
	body->pos.z = p->z ;
	body->ang = skel_ang_keep[pl] ;
	body->edge_drop = p->edge_drop ;
	body->wall_touch = p->wall_touch ;
	body->slam = p->slam ;
	body->alive = ( p->life ) ? 1 : 0 ;

	pose = &replay_to->pose[pl] ;
	if( fade_on[pl] ) pose->fade = fade_rate[pl] ;
	else pose->fade = 1.0F ;
	pose->waist_y = waist_pos[pl].y ;
	f = pose->limb_to ;
	s = pose->limb_ang ;
	l = limb[pl] ;
	j = &joint[pl][BODY_JOINT_MAX] ;
	for( k = LIMB_MAX ; k > 0 ; k-- ) {
		*f++ = l->to.x ;
		*f++ = l->to.y ;
		*f++ = l->to.z ;
		*s++ = j->x ;
		*s++ = j->y ;
		*s++ = j->z ;
		*s++ = l->ang_x ;
		*s++ = l->ang_y ;
		l++ ;
		j++ ;
	}
	s = pose->body_ang ;
	j = &joint[pl][0] ;
	j2 = j + 2 ;
	*s++ = j->x ;
	*s++ = j->y ;
	*s++ = j->z ;
	*s++ = j2->x ;
	*s++ = j2->y ;
	*s++ = j2->z ;
	s = pose->look_ang ;
	lk = &look[pl] ;
	*s++ = lk->ang_x ;
	*s++ = lk->ang_y ;
	*s++ = lk->ang_z ;
	*s++ = lk->ang_x2 ;
	pose->look_mode = lk->mode ;
	pose->flag = ( ( move_foot[pl] == -1 ) ? REPLAY_OTHER_FOOT : 0 ) | ( ( p->foot ) ? REPLAY_FOOT : 0 ) ;
	pose->tilt_on = tilt_on[pl] ;
	pose->wall_pushed = wall_pushed[pl] ;

	act = &replay_to->act[pl] ;
	se = act->se ;
	n = ( rec->se_num < REPLAY_SE_MAX ) ? rec->se_num : REPLAY_SE_MAX ;
	act->se_num = ( ( rec->voice ) ? REPLAY_VOICE : 0 ) | n ;
	for( i = 0 ; i < n ; i++ ) *se++ = rec->se[i] ;
	for( i = n ; i < REPLAY_SE_MAX ; i++ ) *se++ = 0xFFFF ;
	act->face = face_no[pl] ;
	act->hand[0] = hand_shape[pl][0] ;
	act->hand[1] = hand_shape[pl][1] ;
	if( rec->wing_mode != REPLAY_EFF_NONE ) {
		act->eff[0] = rec->wing_mode | REPLAY_EFF_WING ;
		act->eff[1] = rec->wing_time ;
	}
	else {
		if( rec->pose_eff != REPLAY_EFF_NONE ) act->eff[0] = rec->pose_eff | REPLAY_EFF_POSE ;
		else act->eff[0] = 0 ;
		act->eff[1] = pose_eff_shine_get( pl ) ;
	}
	act->camera = rec->camera ;
	act->tag_pos = tag_pos[pl] ;
}

/* reads it back: the place and the pose on the way to the next frame's, the rest as it was in this one */
void replay_get( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	REPLAY_BODY *body, *body2 ;
	REPLAY_POSE *pose, *pose2 ;
	REPLAY_ACT *act ;
	LIMB *l ;
	JOINT *j ;
	JOINT to ;
	LOOK *lk ;
	Sint32 ang_to[2] ;
	Float *f, *f2 ;
	Sint16 *s, *s2 ;
	Uint16 *se ;
	Float rate, rest, fade ;
	Sint32 ang, turn ;
	Sint32 k ;
	Sint32 i, n, time ;

	rate = replay_rate ;
	rest = 1.0F - rate ;
	body = &replay_now->body[pl] ;
	body2 = &replay_next->body[pl] ;
	p->x = body->pos.x * rest + body2->pos.x * rate ;
	p->y = body->pos.y * rest + body2->pos.y * rate ;
	p->z = body->pos.z * rest + body2->pos.z * rate ;
	ang = body->ang ;
	skel_ang_keep[pl] = ang ;
	turn = ( body2->ang - ang ) & 0xFFFF ;
	p->edge_drop = body->edge_drop ;
	p->wall_touch = body->wall_touch ;
	p->slam = body->slam ;

	pose = &replay_now->pose[pl] ;
	pose2 = &replay_next->pose[pl] ;
	fade = pose->fade * rest + pose2->fade * rate ;
	fade_rate[pl] = fade ;
	if( fade != 1.0F ) fade_on[pl] = 1 ;
	else fade_on[pl] = 0 ;
	waist_pos[pl].y = pose->waist_y * rest + pose2->waist_y * rate ;
	f = pose->limb_to ;
	f2 = pose2->limb_to ;
	s = pose->limb_ang ;
	s2 = pose2->limb_ang ;
	l = limb[pl] ;
	j = &joint[pl][BODY_JOINT_MAX] ;
	for( k = LIMB_MAX ; k > 0 ; k-- ) {
		l->to.x = *f++ * rest + *f2++ * rate ;
		l->to.y = *f++ * rest + *f2++ * rate ;
		l->to.z = *f++ * rest + *f2++ * rate ;
		j->x = *s++ ;
		j->y = *s++ ;
		j->z = *s++ ;
		to.x = *s2++ ;
		to.y = *s2++ ;
		to.z = *s2++ ;
		pose_joint_mix( j, &to, turn, rate ) ;
		l->ang_x = *s++ ;
		l->ang_y = *s++ + ang ;
		ang_to[0] = *s2++ ;
		ang_to[1] = *s2++ + ang ;
		pose_ang_mix( &l->ang_x, &ang_to[0], turn, rate ) ;
		l++ ;
		j++ ;
	}
	s = pose->body_ang ;
	s2 = pose2->body_ang ;
	j = &joint[pl][0] ;
	j->x = *s++ ;
	j->y = *s++ ;
	j->z = *s++ ;
	to.x = *s2++ ;
	to.y = *s2++ ;
	to.z = *s2++ ;
	pose_joint_mix( j, &to, 0, rate ) ;
	j[2].x = *s++ ;
	j[2].y = *s++ ;
	j[2].z = *s++ ;
	to.x = *s2++ ;
	to.y = *s2++ ;
	to.z = *s2++ ;
	pose_joint_mix( &j[2], &to, turn, rate ) ;
	s = pose->look_ang ;
	s2 = pose2->look_ang ;
	lk = &look[pl] ;
	look_ang_mix( lk, s, s2, rate ) ;
	lk->mode = pose->look_mode ;
	move_foot[pl] = ( pose->flag & REPLAY_OTHER_FOOT ) ? -1 : 1 ;
	p->foot = ( pose->flag & REPLAY_FOOT ) ? 1 : 0 ;
	tilt_on[pl] = pose->tilt_on ;
	wall_pushed[pl] = pose->wall_pushed ;

	act = &replay_now->act[pl] ;
	if( replay_new ) {
		n = act->se_num ;
		se = act->se ;
		if( n & REPLAY_VOICE ) {
			snd_chr_voice( pl, p->chr ) ;
			n += -REPLAY_VOICE ;
		}
		if( !join_cnt ) {
			for( i = 0 ; i < n ; i++ ) snd_se_ch( pl, *se++ ) ;
		}
	}
	if( replay_back || replay_jump ) time = 0 ;
	else time = -1 ;
	if( face_no[pl] != act->face || replay_jump ) {
		face_no[pl] = act->face ;
		face_set( pl, act->face ) ;
	}
	if( hand_shape[pl][0] != act->hand[0] || replay_jump ) {
		hand_shape[pl][0] = act->hand[0] ;
		hand_shape_set( pl, 0, act->hand[0], time ) ;
	}
	if( hand_shape[pl][1] != act->hand[1] || replay_jump ) {
		hand_shape[pl][1] = act->hand[1] ;
		hand_shape_set( pl, 1, act->hand[1], time ) ;
	}
	if( act->eff[0] & REPLAY_EFF_WING ) {
		if( replay_new ) {
			wing_mode_set( p->slot, act->eff[0] & 0xF, act->eff[1] ) ;
		}
	}
	else {
		if( act->eff[0] & REPLAY_EFF_POSE ) {
			if( replay_new ) pose_eff_set( pl, act->eff[0] ) ;
		}
		pose_eff_shine_put( pl, act->eff[1] ) ;
	}
	if( act->camera != REPLAY_CAM_NONE ) {
		if( replay_new ) camera_shake_set( camera_no(), act->camera ) ;
	}
	tag_pos[pl] = act->tag_pos ;
}

/* an angle past half a turn, as the turn the other way */
#define ANG_NEAR( a )	if( ( a ) >= 0x8000 ) ( a ) -= 0x10000

/* the head's turn between two frames: the shorter of the two ways to turn it there */
void look_ang_mix( LOOK *l, Sint16 *now, Sint16 *next, Float rate )
{
	Sint32 x, y, z ;
	Sint32 x2, y2, z2 ;
	Sint32 n ;

	x2 = next[0] ;
	y2 = next[1] ;
	z2 = next[2] ;
	x = ( x2 - now[0] ) & 0xFFFF ;
	y = ( y2 - now[1] ) & 0xFFFF ;
	z = ( z2 - now[2] ) & 0xFFFF ;
	n = 0 ;
	n += ANG_LEN( x ) + ANG_LEN( y ) + ANG_LEN( z ) ;
	x2 = ( 0x8000 - now[0] - x2 ) & 0xFFFF ;
	y2 = ( y2 - now[1] + 0x8000 ) & 0xFFFF ;
	z2 = ( z2 - now[2] + 0x8000 ) & 0xFFFF ;
	n -= ANG_LEN( x2 ) + ANG_LEN( y2 ) + ANG_LEN( z2 ) ;
	if( n > 0 ) {
		x = x2 ;
		y = y2 ;
		z = z2 ;
	}
	ANG_NEAR( x ) ;
	ANG_NEAR( y ) ;
	ANG_NEAR( z ) ;
	x2 = ( next[3] - now[3] ) & 0xFFFF ;
	ANG_NEAR( x2 ) ;
	l->ang_x = now[0] + x * rate ;
	l->ang_y = now[1] + y * rate ;
	l->ang_z = now[2] + z * rate ;
	l->ang_x2 = now[3] + x2 * rate ;
}

/* notes a sound the player makes in the frame */
void rec_se_set( Sint32 pl, Sint32 no )
{
	REC_FRAME *rec = &rec_frame[pl] ;
	Sint32 n = rec->se_num ;

	if( n < REPLAY_SE_MAX ) {
		rec->se[n] = no ;
		rec->se_num = n + 1 ;
	}
}

/* copies frames from no on, round the buffer they are in */
void replay_copy( REPLAY *to, REPLAY *from, Sint32 no, Sint32 n )
{
	while( n > 0 ) {
		*to++ = from[no] ;
		no = ( no + 1 ) % REPLAY_MAX ;
		n-- ;
	}
}

static void replay_copy_all( REPLAY *to, REPLAY *from, Sint32 no )
{
	replay_copy( to, from, no, REPLAY_MAX ) ;
}

/* the replay ends with the newest frame, and is put by. Not used */
void replay_save_all( Sint32 slot )
{
	replay_end = replay_no ;
	replay_save( slot ) ;
}

/* puts by the end of the fight, and two seconds more, in the first four of the places */
void replay_save( Sint32 slot )
{
	slot %= 4 ;
	replay_slot = slot ;
	replay_copy_all( REPLAY_SAVE( slot ), REPLAY_BUF, ( replay_mark + 120 ) % REPLAY_MAX ) ;
}

/* gets back one put by, counted from the last. Not used, nor is replay_load_no */
void replay_load( Sint32 back )
{
	Sint32 slot ;
	REPLAY *from, *to ;

	slot = ( replay_slot + back + 2 ) % 4 ;
	to = REPLAY_BUF ;
	from = REPLAY_SAVE( slot ) ;
	replay_copy( to, from, 0, REPLAY_MAX ) ;
	replay_no = 0 ;
}

/* the same, by the match */
void replay_save_no( Sint32 slot )
{
	slot %= REPLAY_SAVE_MAX ;
	replay_copy_all( REPLAY_SAVE( slot ), REPLAY_BUF, replay_no % REPLAY_MAX ) ;
}

void replay_load_no( Sint32 slot )
{
	REPLAY *from, *to ;

	slot = slot % REPLAY_SAVE_MAX ;
	to = REPLAY_BUF ;
	from = REPLAY_SAVE( slot ) ;
	replay_copy( to, from, 0, REPLAY_MAX ) ;
	replay_no = 0 ;
}
