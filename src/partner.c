/* The partner of a tag battle: the one that comes in or leaves has its own small motion and skeleton here,
   beside the players'. */

#include "types.h"
#include "sega.h"
#include "partner.h"
#include "chr_id.h"
#include "gamenow.h"
#include "game.h"
#include "player.h"
#include "movedata.h"
#include "tagmove.h"
#include "matrix.h"
#include "model.h"
#include "sound.h"
#include "camera.h"
#include "plmove.h"
#include "joint.h"
#include "light.h"
#include "plmain.h"
#include "plmorph.h"
#include "plwork.h"
#include "motion.h"
#include "pllook.h"
#include "poseeff.h"
#include "pldraw.h"
#include "team.h"
#include "angle.h"
#include "shadow.h"

extern void sway_main( Sint32 pl, Sint32 slot, MATRIX *mtx ) ;		/* plsway.c's */

/* TAG_WORK.state */
#define TAG_SCRIPT		0x01		/* its script runs, */
#define TAG_MOTION		0x02		/* and its motion */
#define TAG_FIRST		0x04		/* the motion has just been set */
#define TAG_LEAVE		0x08		/* it leaves when the motion is over, */
#define TAG_AGAIN		0x10		/* plays it again, */
#define TAG_GO_ON		0x20		/* or waits */
#define TAG_CUT			0x40		/* the motion ends at once */
#define TAG_STAY		0x80		/* its step doesn't move it */
#define TAG_PUSH		0x100		/* it is stopped by the players */


/* the partner's bones for each limb: limb_bone's columns */
#define TL_END			0
#define TL_UPPER		1
#define TL_LOWER		2
#define TL_ROOT			3			/* the one it hangs from */
#define TL_FLIP			4			/* its angles go the other way */
#define TL_MAX			5

static Sint8 limb_bone[LIMB_MAX][TL_MAX] = {
	{ BONE_HAND2, BONE_ARM2, BONE_FOREARM2, BONE_CHEST, 1 },
	{ BONE_HAND, BONE_ARM, BONE_FOREARM, BONE_CHEST, 0 },
	{ BONE_FOOT2, BONE_THIGH2, BONE_SHIN2, BONE_WAIST, 1 },
	{ BONE_FOOT, BONE_THIGH, BONE_SHIN, BONE_WAIST, 0 }
} ;

/* the lists of a motion's data each limb has: its place, the turn of its end and its own, as it is and with left
   and right the other way round */
#define TD_POS			0			/* three */
#define TD_TURN			3
#define TD_ANG			4
#define TD_MAX			5

static Sint8 limb_data[2][LIMB_MAX + 1][TD_MAX] = {
	{
		{ 6, 7, 8, 10, 9 },
		{ 11, 12, 13, 15, 14 },
		{ 16, 17, 18, 20, 19 },
		{ 21, 22, 23, 25, 24 },
	},
	{
		{ 11, 12, 13, 15, 14 },
		{ 6, 7, 8, 10, 9 },
		{ 21, 22, 23, 25, 24 },
		{ 16, 17, 18, 20, 19 },
	},
} ;
static Sint8 body_data[BODY_JOINT_MAX] = { 1, 2, 0 } ;

#define WAIST_DATA		3			/* the waist's place */

TAG_WORK tag_work ;

static void partner_script( void ) ;
static void partner_mot_set( Sint32 no, Sint32 frame ) ;
static void partner_mot_play() ;
static void tag_curve_run( TAG_CURVE *c, Float *out ) ;
void tag_joint_get( TAG_KEY *key, JOINT *j ) ;
static void partner_waist_clear( void ) ;
static void partner_step( void ) ;
static void partner_skel_set( void ) ;
static void partner_limb_to_set( void ) ;
static void partner_trunk_set( MATRIX *m, VECTOR *bone ) ;
static void partner_limb_init( VECTOR *bone ) ;
static void partner_limb_set( MATRIX *m, VECTOR *bone ) ;
static void partner_count( void ) ;
static void partner_mot_end( void ) ;
static void partner_start( Sint32 motion, Sint32 frame, VECTOR *pos ) ;
static void partner_mot_start( Sint32 motion, Sint32 frame ) ;
static void partner_take( void ) ;

/* the player goes on in the pose the partner is in */
static void partner_pose_give( Sint32 pl )
{
	Sint32 turn ;

	chr_shown[pl].chr = tag_work.chr ;
	chr_shown[pl].costume = tag_work.costume ;
	limb_init( pl, tag_work.chr ) ;
	look_init( pl ) ;
	joint[pl][0] = tag_work.body[0].turn ;
	joint[pl][1] = tag_work.body[1].turn ;
	joint[pl][2] = tag_work.body[2].turn ;
	limb[pl][LIMB_ARM2].pos = tag_work.limb[LIMB_ARM2].pos ;
	joint[pl][6] = tag_work.limb[LIMB_ARM2].turn ;
	limb[pl][LIMB_ARM2].ang_x = tag_work.limb[LIMB_ARM2].ang_x ;
	limb[pl][LIMB_ARM2].ang_y = tag_work.limb[LIMB_ARM2].ang_y ;
	limb[pl][LIMB_ARM].pos = tag_work.limb[LIMB_ARM].pos ;
	joint[pl][4] = tag_work.limb[LIMB_ARM].turn ;
	limb[pl][LIMB_ARM].ang_x = tag_work.limb[LIMB_ARM].ang_x ;
	limb[pl][LIMB_ARM].ang_y = tag_work.limb[LIMB_ARM].ang_y ;
	limb[pl][LIMB_LEG2].pos = tag_work.limb[LIMB_LEG2].pos ;
	joint[pl][5] = tag_work.limb[LIMB_LEG2].turn ;
	limb[pl][LIMB_LEG2].ang_x = tag_work.limb[LIMB_LEG2].ang_x ;
	limb[pl][LIMB_LEG2].ang_y = tag_work.limb[LIMB_LEG2].ang_y ;
	limb[pl][LIMB_LEG].pos = tag_work.limb[LIMB_LEG].pos ;
	joint[pl][3] = tag_work.limb[LIMB_LEG].turn ;
	limb[pl][LIMB_LEG].ang_x = tag_work.limb[LIMB_LEG].ang_x ;
	limb[pl][LIMB_LEG].ang_y = tag_work.limb[LIMB_LEG].ang_y ;
	waist_pos[pl].y = waist_ofs[pl].y = tag_work.waist.pos.y ;
	mix_time_new[pl] = tag_work.mix_time ;
	turn = tag_work.turn ;
	if( turn != 0 ) {
		if( move_foot[pl] == -1 ) turn = -turn ;
		skel_ang_keep[pl] += turn ;
		joint_turn( pl, turn ) ;
		limb_turn( pl, -turn ) ;
		mot_turned[pl] = 1 ;
	}
}

void partner_init( void )
{
	tag_work.state = 0 ;
	tag_work.on = 0 ;
	tag_work.pl = 0 ;
	tag_work.motion = 0 ;
}

/* a frame of the partner, after the players' */
void partner_main( void )
{
	if( !game_hold ) {
		if( tag_work.state == 0 ) {
			tag_work.on = 0 ;
			return ;
		}
		partner_count() ;
		partner_script() ;
		partner_mot_play() ;
		partner_step() ;
		partner_mot_end() ;
	}
	partner_skel_set() ;
}

void partner_draw( void )
{
	Sint32 slot = tag_work.slot ;
	SLOT_DRAW *w = &slot_draw[slot] ;

	if( w->light != 0 ) env_draw( slot, bone_mtx[TAG_MODEL] ) ;
	if( w->swap != 0 ) tex_swap_main( slot ) ;
	if( !conte_on || conte_fight ) light_pl_put( TAG_MODEL ) ;
	sway_main( tag_work.pl, slot, bone_mtx[TAG_MODEL] ) ;
	env_part_put( slot, bone_mtx[TAG_MODEL] ) ;
	bone_put( slot, bone_mtx[TAG_MODEL] ) ;
	eye_put( slot, bone_mtx[TAG_MODEL] ) ;
	shadow_put( TAG_MODEL ) ;
}

#pragma inline( tag_state_set )

static void tag_state_set( Sint32 state )
{
	tag_work.state = state ;
	tag_work.on = state ;
}

/* the partner is made the one that plays now, with its own motions or, when its move came from elsewhere, its
   partner's */
static void partner_same_set( Sint32 pl, Sint32 other )
{
	PL_INFO *p = &pl_info[pl] ;

	tag_work.pl = pl ;
	tag_work.chr = p->chr ;
	tag_work.costume = p->costume ;
	tag_work.slot = p->slot ;
	if( other ) {
		tag_work.mot_slot = p->slot ^ 2 ;
		tag_work.other_mot = 1 ;
	}
	else {
		tag_work.mot_slot = p->slot ;
		tag_work.other_mot = 0 ;
	}
	tag_work.ang = p->ang + 0x4000 ;
	tag_work.flip = p->foot ;
	tag_work.flip_next = p->foot ;
}

/* the partner is made the one that waits */
static void partner_other_set( Sint32 pl, Sint32 other )
{
	PL_INFO *p = &pl_info[pl] ;

	tag_work.pl = pl ;
	if( p->slot & 2 ) {
		tag_work.chr = team_chr[pl & 1][0] ;
		tag_work.costume = team_costume[pl & 1][0] ;
	}
	else {
		tag_work.chr = team_chr[pl & 1][1] ;
		tag_work.costume = team_costume[pl & 1][1] ;
	}
	tag_work.slot = p->slot ^ 2 ;
	if( other ) {
		tag_work.mot_slot = p->slot ;
		tag_work.other_mot = 1 ;
	}
	else {
		tag_work.mot_slot = p->slot ^ 2 ;
		tag_work.other_mot = 0 ;
	}
	tag_work.ang = p->ang + 0x4000 ;
	tag_work.flip = p->foot ;
	tag_work.flip_next = p->foot ;
}

/* the player leaves */
void partner_leave_set( Sint32 pl, Sint32 motion )
{
	tag_state_set( 0 ) ;
	partner_same_set( pl, 0 ) ;
	partner_start( motion, 0, NULL ) ;
}

/* the partner comes in, with a motion of the player's file */
void partner_in_set( Sint32 pl, Sint32 motion, VECTOR *pos )
{
	tag_state_set( 0 ) ;
	partner_other_set( pl, 1 ) ;
	partner_start( motion, 0, pos ) ;
}

/* the partner comes in for a throw, with a motion of its own file */
void partner_throw_set( Sint32 pl, Sint32 motion, VECTOR *pos )
{
	tag_state_set( 0 ) ;
	partner_other_set( pl, 0 ) ;
	partner_start( motion, 0, pos ) ;
}

/* the player stays in its motion as the partner takes its place */
void partner_stay_set( Sint32 pl )
{
	PL_INFO *p ;

	tag_work.state = 0 ;
	tag_work.on = 0 ;
	p = &pl_info[pl] ;
	partner_same_set( pl, p->move_from != 0 ) ;
	tag_work.flip = move_foot[pl] == -1 ;
	DEBUG_NOP	/* forced */
	partner_start( p->motion, mot_frame[pl] - 1, NULL ) ;
	tag_work.state |= TAG_LEAVE ;
	tag_work.state |= TAG_PUSH ;
}

/* the two change places: the player goes on as the partner, and it as the player */
void partner_end( void )
{
	Sint32 pl = tag_work.pl ;
	PL_INFO *p = &pl_info[pl] ;
	VECTOR pos ;
	Sint16 ang ;
	Sint16 *foot ;

	pos.x = p->x ;
	pos.y = p->y ;
	pos.z = p->z ;
	ang = p->ang ;
	foot = &move_foot[pl] ;
	partner_take() ;
	partner_same_set( pl, p->move_from != 0 ) ;
	if( *foot == -1 ) {
		tag_work.flip_next = tag_work.flip = 1 ;
	}
	else {
		tag_work.flip_next = tag_work.flip = 0 ;
	}
	tag_work.ang = ang + 0x4000 ;
	if( p->move_stat != MV_END && p->act != ACT_STAND ) partner_start( p->motion, mot_frame[pl] - 1, &pos ) ;
	else {
		tag_work.state = 0 ;
		tag_work.on = 0 ;
	}
	if( fade_on[pl] ) {
		tag_work.rate = fade_rate[pl] ;
		tag_work.rate_add = fade_add[pl] ;
	}
}

/* puts the player where the partner is */
static void partner_take( void )
{
	Sint32 pl = tag_work.pl ;
	PL_INFO *p = &pl_info[pl] ;
	Sint32 ang, turn ;

	p->x = tag_work.pos.x ;
	p->z = tag_work.pos.z ;
	if( tag_work.flip ) {
		p->ang = tag_work.ang - tag_work.turn - 0x4000 ;
		move_foot[pl] = -1 ;
	}
	else {
		p->ang = tag_work.ang + tag_work.turn - 0x4000 ;
		move_foot[pl] = 1 ;
	}
	p->foot = tag_work.flip_next ;
	partner_pose_give( pl ) ;
}

/* what the partner does when its motion is over (PARTNER_) */
void partner_end_set( Uint32 kind )
{
	if( kind & PARTNER_HOLD ) {
		tag_work.state |= TAG_GO_ON ;
		tag_work.state &= ~( TAG_LEAVE | TAG_AGAIN ) ;
	}
	if( kind & PARTNER_LEAVE ) {
		tag_work.state |= TAG_LEAVE ;
		tag_work.state &= ~( TAG_AGAIN | TAG_GO_ON ) ;
	}
	if( kind & PARTNER_NEXT ) {
		tag_work.state |= TAG_AGAIN ;
		tag_work.state &= ~( TAG_LEAVE | TAG_GO_ON ) ;
	}
}

/* turns the partner about a point (not used) */
void partner_turn( Sint32 ang, VECTOR *pos )
{
	VECTOR v ;
	Float x, z ;

	if( pos ) {
		x = pos->x ;
		z = pos->z ;
	}
	else {
		x = 0.0f ;
		z = 0.0f ;
	}
	nlUnitMatrix() ;
	nlTranslate( -x, 0.0f, -z ) ;
	mtx_rot_y( ang ) ;
	nlTranslate( x, 0.0f, z ) ;
	vec_calc_xyz( tag_work.pos.x, 0.0f, tag_work.pos.z, &v ) ;
	tag_work.pos.x = v.x ;
	tag_work.pos.z = v.z ;
	tag_work.ang += ang ;
}

/* starts the partner in a motion, from a place or where the player is */
static void partner_start( Sint32 motion, Sint32 frame, VECTOR *pos )
{
	PL_INFO *p ;
	VECTOR *bone ;

	tag_work.on = 1 ;
	p = &pl_info[tag_work.pl] ;
	bone = skeleton_tbl[tag_work.chr] ;
	if( pos ) {
		tag_work.pos.x = pos->x ;
		tag_work.pos.y = pos->y ;
		tag_work.pos.z = pos->z ;
	}
	else {
		tag_work.pos.x = p->x ;
		tag_work.pos.y = p->y ;
		tag_work.pos.z = p->z ;
	}
	tag_work.bone = bone ;
	partner_mot_start( motion, frame ) ;
	partner_waist_clear() ;
	partner_limb_init( bone ) ;
	light_partner_set() ;
}

/* a motion from its start, or going on from the player's */
static void partner_mot_start( Sint32 motion, Sint32 frame )
{
	Sint32 slot ;
	Sint32 pl ;
	Sint16 **script ;
	MOT_DATA **mot ;

	tag_work.state |= TAG_SCRIPT ;
	tag_work.motion = motion ;
	slot = tag_work.mot_slot ;
	script = slot_data( slot, MD_SCRIPT ) ;
	mot = slot_data( slot, MD_MOTION ) ;
	tag_work.scripts = script ;
	tag_work.mot = mot ;
	if( motion >= MOTION_COMMON ) script = common_script ;
	tag_work.speed = 1.0f ;
	if( frame == 0 ) {
		tag_work.script = script[motion & MOTION_NO] ;
		tag_work.wait = 0 ;
		tag_work.frame = 0 ;
		tag_work.mix_time = 0 ;
		tag_work.turn = 0 ;
	}
	else {
		pl = tag_work.pl ;
		tag_work.script = mot_script[pl] ;
		tag_work.wait = mot_wait[pl] ;
		partner_mot_set( mot_shown[pl], frame ) ;
		tag_work.mix_time = mix_time_new[pl] ;
		tag_work.turn = DEG_F( mot_turn_deg[pl] ) ;
	}
	tag_work.hold = 0 ;
	tag_work.push = 1.0f ;
	tag_work.rate = 1.0f ;
	tag_work.rate_add = 0.0f ;
}

#pragma inline( partner_face )
void partner_face( Sint16 *s ) ;
static void partner_hand( Sint16 *s, Sint32 timed ) ;

/* the motion's script, as far as this frame */
static void partner_script( void )
{
	Sint16 *s ;
	Sint16 cmd ;

	if( !( tag_work.state & TAG_SCRIPT ) ) return ;
	if( tag_work.frame < tag_work.wait ) return ;
	if( tag_work.hold ) return ;
	s = tag_work.script ;
	cmd = *s ;
	while( cmd >= 0 && tag_work.frame >= tag_work.wait ) {
		switch( cmd ) {
		case MC_SET :
			partner_mot_set( s[1], s[2] ) ;
			s += 3 ;
			break ;
		case MC_WAIT :
			tag_work.wait = s[1] ;
			s += 2 ;
			break ;
		case MC_SPEED :
			tag_work.speed = s[1] * 0.1f + 0.0001f ;
			s += 2 ;
			break ;
		case MC_SE :
			if( !join_cnt ) snd_se_ch( 1 ^ tag_work.pl, s[1] ) ;
			s += 2 ;
			break ;
		case MC_FOOT :
			s += 2 ;
			tag_work.flip_next ^= 1 ;
			break ;
		case MC_WAIST_HOLD :
			s ++ ;
			break ;
		case MC_CUT :
			tag_work.state &= ~TAG_SCRIPT ;
			tag_work.state |= TAG_CUT ;
			cmd = -1 ;
			s ++ ;
			continue ;
		case MC_CAMERA_ON :
			camera_shake_set( camera_no(), SHAKE_LONG ) ;
			s ++ ;
			break ;
		case MC_FACE :
			partner_face( s ) ;
			s += 2 ;
			break ;
		case MC_HOLD :
			tag_work.hold = s[1] ;
			s += 2 ;
			break ;
		case MC_LOOP_ON :
			tag_work.state |= TAG_GO_ON ;
			s ++ ;
			break ;
		case MC_SET_FOOT :
			s ++ ;
			break ;
		case MC_HAND :
			partner_hand( s, 0 ) ;
			s += 3 ;
			break ;
		case MC_END :
			tag_work.state &= ~( TAG_SCRIPT | TAG_MOTION ) ;
			tag_work.state |= TAG_CUT ;
			cmd = -1 ;
			s ++ ;
			continue ;
		case MC_TURN_ANG :
			tag_work.ang += ( Sint32 )( DEG_F( s[1] ) ) ;
			s += 2 ;
			break ;
		case MC_CAMERA :
			camera_shake_set( camera_no(), s[1] ) ;
			s += 2 ;
			break ;
		case MC_TURN_MIX :
			tag_work.turn = DEG_F( s[1] ) ;
			tag_work.mix_time = s[2] ;
			s += 3 ;
			break ;
		case MC_POSE_EFF :
			pose_eff_set( TAG_MODEL, s[1] ) ;
			s += 2 ;
			break ;
		case MC_FADE_IN :
			{
				Sint32 time = s[1] ;

				if( time > 0 ) {
					tag_work.rate = 0.0f ;
					tag_work.rate_add = 1.0f / time ;
				}
				else {
					tag_work.rate = 1.0f ;
					tag_work.rate_add = 0.0f ;
				}
			}
			s += 2 ;
			break ;
		case MC_FADE_OUT :
			{
				Sint32 time = s[1] ;

				if( time > 0 ) {
					tag_work.rate = 1.0f ;
					tag_work.rate_add = -1.0f / time ;
				}
				else {
					tag_work.rate = 0.0f ;
					tag_work.rate_add = 0.0f ;
				}
			}
			s += 2 ;
			break ;
		case MC_HAND_TIME :
			partner_hand( s, 1 ) ;
			s += 4 ;
			break ;
		case MC_TURN_DEG :
			tag_work.turn = DEG_F( s[1] ) ;
			s += 2 ;
			break ;
		case MC_STEP :
			s ++ ;
			break ;
		/* what a partner has no use for */
		case MC_MIX :
		case MC_HEAD_DOWN :
		case MC_TURN :
		case MC_TURN_POSE :
		case MC_FALL :
		case MC_BODY_PART :
		case MC_ATT_PART :
		case MC_HIT_SE :
		case MC_JUMP_PART2 :
		case MC_FRAME_MAX :
		case MC_MIX_TIMED :
		case MC_TURN_MOVE :
		case MC_TURN_DIR :
		case MC_BOUNCE :
		case MC_TURN_ON :
		case MC_COUNTER_SE :
		case MC_NOP_2F :
		case MC_FACE_LOCK :
		case MC_TOUCH_PART :
		case MC_MIX_ON :
		case MC_ATT_PART_ON :
		case MC_LOOK :
		case MC_MIX_LEN :
		case MC_UNK_3C :
		case MC_UNK_3D :
		case MC_NOP_3E :
		case MC_CHR_SE :
		case MC_NOP_40 :
			s += 2 ;
			break ;
		case MC_NOP_41 :
			s += 3 ;
			break ;
		case MC_FACE_SET :
		case MC_LOOP :
		case MC_FIX_LIMB :
			s += 2 ;
			break ;
		case MC_POSE :
			s += 3 ;
			break ;
		case MC_CHR_SE2 :
			s += 2 ;
			break ;
		case MC_CHR_SE1 :
			s += 2 ;
			break ;
		case MC_WING :
			s += 3 ;
			break ;
		case MC_VOICE_OFF :
		case MC_AHEAD_SE :
		case MC_POS_EASE :
		case MC_CHR_VOICE :
		case MC_GAZE :
		case MC_LOOK_HOLD :
		case MC_AHEAD_FACE :
			s += 2 ;
			break ;
		case MC_NOP_7781 :
			s += 2 ;
			break ;
		case MC_NOP_7782 :
			s += 3 ;
			break ;
		default :
			s ++ ;
		}
		cmd = *s ;
	}
	if( cmd < 0 ) tag_work.state &= ~TAG_SCRIPT ;
	tag_work.script = s ;
}

void partner_face( Sint16 *s )
{
	Sint32 no = s[1] ;

	face_set( TAG_MODEL, no ) ;
}

/* the script's shape for a hand: its words are the hand, the shape and, if timed, the time it takes */
static void partner_hand( Sint16 *s, Sint32 timed )
{
	Sint32 hand = s[1] ;
	Sint32 shape = s[2] ;
	Sint32 time ;

	if( tag_work.flip ) if( hand < 2 ) hand ^= 1 ;
	if( timed ) time = s[3] ;
	else time = -1 ;
	hand_shape_set( TAG_MODEL, hand, shape, time ) ;
}

#pragma inline( tag_key_set )
#pragma inline( tag_curve_start )

/* a list of turns of n words a frame, from the frame shown */
static void tag_key_set( TAG_KEY *key, MOT_DATA *data, Sint32 n )
{
	key->now = *data ;
	key->now += ( tag_work.frame - 1 ) * n ;
}

/* the three curves of a place, from their first keys */
static void tag_curve_start( TAG_CURVE *c, MOT_DATA *data )
{
	MOT_DATA *p = data ;
	TAG_CURVE *w = c ;
	Sint32 i ;

	for( i = 0 ; i < 3 ; i ++ ) {
		w->key = *p ;
		p ++ ;
		w->time = 1 ;
		w->len = 0 ;
		w ++ ;
	}
}

/* sets the motion that is played, from a frame */
static void partner_mot_set( Sint32 no, Sint32 frame )
{
	MOT_DATA **mot ;
	MOT_DATA *data ;
	const Sint8 *tbl ;
	TAG_BODY *b ;
	TAG_LIMB *l ;
	MOT_DATA *p ;
	TAG_CURVE *c ;
	Sint32 i ;

	tag_work.state |= TAG_MOTION | TAG_FIRST ;
	tag_work.no = no ;
	tag_work.frame = frame ;
	tag_work.wait = frame ;
	if( tag_work.motion < MOTION_COMMON && ( Uint16 )no < MOTION_COMMON ) mot = tag_work.mot ;
	else mot = mot_common ;
	data = mot[( Uint16 )no & MOTION_NO] ;
	b = tag_work.body ;
	tbl = body_data ;
	for( i = 0 ; i < BODY_JOINT_MAX ; i ++ ) {
		tag_key_set( &b->key, &data[*tbl], 3 ) ;
		tbl ++ ;
		b ++ ;
	}
	l = tag_work.limb ;
	tbl = limb_data[tag_work.flip][0] ;
	for( i = 0 ; i < LIMB_MAX ; i ++ ) {
		c = l->curve ;
		tag_curve_start( c, &data[tbl[TD_POS]] ) ;
		tag_key_set( &l->turn_key, &data[tbl[TD_TURN]], 3 ) ;
		tag_key_set( &l->ang_key, &data[tbl[TD_ANG]], 2 ) ;
		tbl += TD_MAX ;
		l ++ ;
	}
	p = &data[WAIST_DATA] ;
	tag_curve_start( tag_work.waist.curve, p ) ;
}

#pragma inline( tag_joint_get )
#pragma inline( tag_ang_get )

/* the two angles of a hand or foot */
static void tag_ang_get( TAG_KEY *key, Sint32 *ang )
{
	ang[0] = key->now[0] ;
	ang[1] = key->now[1] ;
	key->now += 2 ;
}

/* the pose of the frame. It takes a curve that no one passes any more, and clears it */
static void partner_mot_play( volatile TAG_CURVE c )
{
	TAG_BODY *b ;
	TAG_LIMB *l ;
	TAG_WAIST *w ;
	Sint32 i ;

	c.slope = 0.0f ;
	c.to = 0.0f ;
	c.slope_to = 0.0f ;
	if( !( tag_work.state & TAG_MOTION ) ) return ;
	if( tag_work.hold && !( tag_work.state & TAG_FIRST ) ) return ;
	w = &tag_work.waist ;
	tag_curve_run( w->curve, &w->pos.x ) ;
	if( tag_work.flip ) w->pos.x = -w->pos.x ;
	if( tag_work.state & TAG_FIRST ) tag_work.state &= ~TAG_FIRST ;
	else {
		w->move.x = w->pos.x - w->old.x ;
		w->move.z = w->pos.z - w->old.z ;
	}
	w->old.x = w->pos.x ;
	w->old.y = w->pos.y ;
	w->old.z = w->pos.z ;
	if( tag_work.waist.curve[0].len == 0 ) tag_work.state &= ~TAG_MOTION ;
	b = tag_work.body ;
	for( i = 0 ; i < BODY_JOINT_MAX ; i ++ ) {
		tag_joint_get( &b->key, &b->turn ) ;
		if( tag_work.flip ) {
			b->turn.y = -b->turn.y ;
			b->turn.z = -b->turn.z ;
		}
		b ++ ;
	}
	l = tag_work.limb ;
	for( i = 0 ; i < LIMB_MAX ; i ++ ) {
		tag_curve_run( l->curve, &l->pos.x ) ;
		tag_joint_get( &l->turn_key, &l->turn ) ;
		tag_ang_get( &l->ang_key, &l->ang_x ) ;
		if( tag_work.flip ) {
			l->pos.x = -l->pos.x ;
			l->turn.y = -l->turn.y ;
			l->turn.z = -l->turn.z ;
			l->ang_y = -l->ang_y ;
		}
		l ++ ;
	}
	tag_work.ang_shown = tag_work.ang ;
}

/* a place at the frame, by its three curves */
static void tag_curve_run( TAG_CURVE *c, Float *out )
{
	Sint32 i ;
	TAG_CURVE *w = c ;
	Float *o = out ;

	for( i = 0 ; i < 3 ; i ++ ) {
		CURVE_KEY *key, *prev ;
		Sint32 time, len ;
		Float t ;

		key = w->key ;
		time = tag_work.frame - w->time ;
		if( time >= ( len = w->len ) ) {
			while( 1 ) {
				time -= len ;
				w->time += len ;
				prev = key ;
				len = ( key->value & KEY_LEN ) >> KEY_LEN_SHIFT ;
				key ++ ;
				if( len == 0 || time < len ) break ;
			}
			w->from = KEY_VALUE( prev->value ) ;
			w->len = len ;
			if( len > 0 ) {
				w->slope = prev->slope ;
				w->slope_to = prev->slope_to ;
				w->to = KEY_VALUE( key->value ) ;
				w->key = key ;
				t = len ;
				w->a = ( -2.0f * ( w->to - w->from ) + ( w->slope_to + w->slope * 1.0f ) * t ) / ( t * t * t ) ;
				w->b = ( +3 * ( w->to - w->from ) - ( w->slope_to + w->slope * 2.0f ) * t ) / ( t * t ) ;
			}
			else {
				w->to = w->from ;
				w->slope = w->slope_to = 0.0f ;
				w->b = w->a = 0.0f ;
				w->key = prev ;
			}
		}
		t = tag_work.frame - w->time ;
		*o = ( ( w->a * t + w->b ) * t + w->slope ) * t + w->from ;
		o ++ ;
		w ++ ;
	}
}

/* a turn from a motion's list */
void tag_joint_get( TAG_KEY *key, JOINT *j )
{
	j->x = key->now[0] ;
	j->y = key->now[1] ;
	j->z = key->now[2] ;
	key->now += 3 ;
}

static void partner_waist_clear( void )
{
	tag_work.waist.pos.x = 0.0f ;
	tag_work.waist.pos.y = 0.0f ;
	tag_work.waist.pos.z = 0.0f ;
	tag_work.waist.old.x = 0.0f ;
	tag_work.waist.old.y = 0.0f ;
	tag_work.waist.old.z = 0.0f ;
	tag_work.waist.move.x = 0.0f ;
	tag_work.waist.move.y = 0.0f ;
	tag_work.waist.move.z = 0.0f ;
}

/* the step of the partner's motion moves it; with TAG_PUSH it comes to a stop as it goes toward the players */
static void partner_step( void )
{
	Sint32 ang ;
	Float c, s, x, z, rate, dx, dz ;
	VECTOR *w ;

	tag_work.move.x = 0.0f ;
	tag_work.move.y = 0.0f ;
	tag_work.move.z = 0.0f ;
	if( !( tag_work.state & TAG_MOTION ) ) return ;
	ang = tag_work.ang ;
	c = fsca_cos( ang ) ;
	s = fsca_sin( ang ) ;
	w = &tag_work.waist.move ;
	do {
		if( tag_work.hold ) break ;
		x = w->z * s + w->x * c ;
		z = w->z * c - w->x * s ;
		while( 0 ) if( tag_work.hold ) return ;	/* what the line was is a guess; forced */
		if( tag_work.state & TAG_STAY ) {
			tag_work.move.x = x ;
			tag_work.move.z = z ;
			break ;
		}
		if( tag_work.state & TAG_PUSH ) {
			dx = ( pl_info[0].x + pl_info[1].x ) * 0.5f ;
			dz = ( pl_info[0].z + pl_info[1].z ) * 0.5f ;
			dx -= tag_work.pos.x ;
			dz -= tag_work.pos.z ;
			c = dx * x + dz * z ;
			rate = tag_work.push ;
			if( c > 0.0f ) s = rate > 0.0f ? rate - 0.1f : 0.0f ;
			else s = 1.0f ;
			z *= s ;
			x *= s ;
			tag_work.push = s ;
		}
		tag_work.pos.x = tag_work.pos.x + x ;
		tag_work.pos.z = tag_work.pos.z + z ;
	} while( 0 ) ;
}

/* the partner's bones, as plskel.c does the players' */
static void partner_skel_set( void )
{
	VECTOR *bone = tag_work.bone ;
	MATRIX *m = bone_mtx[TAG_MODEL] ;

	nlUnitMatrix() ;
	nlTranslate( tag_work.pos.x, tag_work.pos.y, tag_work.pos.z ) ;
	mtx_rot_y( tag_work.ang_shown ) ;
	partner_limb_to_set() ;
	nlScale( tag_work.rate, 1.0f, tag_work.rate ) ;
	nlTranslate( 0.0f, tag_work.waist.pos.y, 0.0f ) ;
	partner_trunk_set( m, bone ) ;
	partner_limb_set( m, bone ) ;
}

/* the partner's hands and feet in the world */
static void partner_limb_to_set( void )
{
	TAG_LIMB *l = tag_work.limb ;
	VECTOR v ;
	Sint32 i, x, y ;
	Float c ;

	for( i = 0 ; i < LIMB_MAX ; i ++ ) {
		vec_calc( &l->pos, &l->to ) ;
		x = l->ang_x ;
		y = l->ang_y ;
		c = fsca_cos( x ) ;
		v.x = c * fsca_sin( y ) ;
		v.y = -fsca_sin( x ) ;
		v.z = c * fsca_cos( y ) ;
		nlCalcVector( &v, &l->dir ) ;
		l ++ ;
	}
}

#define JOINT_ROT( j ) \
	mtx_rot_z( ( j )->z ) ; \
	mtx_rot_y( ( j )->y ) ; \
	mtx_rot_x( ( j )->x )

static void partner_trunk_set( MATRIX *m, VECTOR *bone )
{
	TAG_BODY *b ;

	b = &tag_work.body[2] ;
	JOINT_ROT( &b->turn ) ;
	mtx_store_d( &m[BONE_WAIST] ) ;
	b = &tag_work.body[0] ;
	nlTranslateV( &bone[0] ) ;
	JOINT_ROT( &b->turn ) ;
	mtx_store_d( &m[0] ) ;
	b = &tag_work.body[1] ;
	nlTranslateV( &bone[BONE_HEAD] ) ;
	JOINT_ROT( &b->turn ) ;
	mtx_store_d( &m[BONE_HEAD] ) ;
	nlTranslateV( &bone[BONE_EYE] ) ;
	mtx_store_d( &m[BONE_EYE] ) ;
	mtx_load_d( &m[BONE_HEAD] ) ;
	nlTranslateV( &bone[BONE_EYE + 1] ) ;
	mtx_store_d( &m[BONE_EYE + 1] ) ;
}

/* how long the partner's arms and legs are */
static void partner_limb_init( VECTOR *bone )
{
	TAG_LIMB *l = tag_work.limb ;
	const Sint8 *tbl = limb_bone[0] ;
	Sint32 i ;
	Float up, low ;

	for( i = 0 ; i < LIMB_MAX ; i ++ ) {
		up = nlScalor( &bone[tbl[TL_LOWER]] ) ;
		low = nlScalor( &bone[tbl[TL_END]] ) ;
		l->len_upper = up ;
		l->len_lower = low ;
		l->len = up + low ;
		l->len_sq_diff = up * up - low * low ;
		tbl += TL_MAX ;
		l ++ ;
	}
}

/* the bones of the partner's limbs, as limb_bone_set does the players' */
static void partner_limb_set( MATRIX *m, VECTOR *bone )
{
	TAG_LIMB *l ;
	const Sint8 *tbl ;
	Sint32 i ;

	env_mtx.axis.pos.z = env_mtx.axis.pos.y = env_mtx.axis.pos.x = env_mtx.axis.z.w = env_mtx.axis.y.w = env_mtx.axis.x.w = 0.0f ;
	env_mtx.axis.pos.w = 1.0f ;
	l = tag_work.limb ;
	tbl = limb_bone[0] ;
	for( i = 0 ; i < LIMB_MAX ; i ++ ) {
		VECTOR root ;
		Float x, y, z, d, dist_sq ;
		Sint32 up, low ;
		VECTOR *pos ;

		mtx_load_d( &m[tbl[TL_ROOT]] ) ;
		pos = &bone[tbl[TL_UPPER]] ;
		nlTranslateV( pos ) ;
		nlGetTranslate( &root ) ;
		x = l->to.x - root.x ;
		y = l->to.y - root.y ;
		z = l->to.z - root.z ;
		env_mtx.axis.z.x = x ;
		env_mtx.axis.z.y = y ;
		env_mtx.axis.z.z = z ;
		nlVoidUnitVector( &env_mtx.vec.z ) ;
		env_mtx.axis.y.x = l->dir.x ;
		env_mtx.axis.y.y = l->dir.y ;
		env_mtx.axis.y.z = l->dir.z ;
		d = env_mtx.axis.y.x * env_mtx.axis.z.x + env_mtx.axis.y.y * env_mtx.axis.z.y + env_mtx.axis.y.z * env_mtx.axis.z.z ;
		env_mtx.axis.y.x -= d * env_mtx.axis.z.x ;
		env_mtx.axis.y.y -= d * env_mtx.axis.z.y ;
		env_mtx.axis.y.z -= d * env_mtx.axis.z.z ;
		nlVoidUnitVector( &env_mtx.vec.y ) ;
		env_mtx.axis.x.x = env_mtx.axis.y.y * env_mtx.axis.z.z - env_mtx.axis.y.z * env_mtx.axis.z.y ;
		env_mtx.axis.x.y = env_mtx.axis.y.z * env_mtx.axis.z.x - env_mtx.axis.y.x * env_mtx.axis.z.z ;
		env_mtx.axis.x.z = env_mtx.axis.y.x * env_mtx.axis.z.y - env_mtx.axis.y.y * env_mtx.axis.z.x ;
		dist_sq = x * x + y * y + z * z + 0.00097f ;
		d = sqrt( dist_sq ) ;
		if( d >= l->len ) {
			up = 0 ;
			low = 0 ;
		}
		else {
			d *= 2.0f ;
			up = nlArcCos( ( dist_sq + l->len_sq_diff ) / ( d * l->len_upper ) ) ;
			low = nlArcCos( ( dist_sq - l->len_sq_diff ) / ( d * l->len_lower ) ) ;
			if( tbl[TL_FLIP] == 1 ) {
				up = -up ;
				low = -low ;
			}
		}
		nlUnitRotation() ;
		nlScale( tag_work.rate, 1.0f, tag_work.rate ) ;
		mtx_mul_d( &env_mtx ) ;
		mtx_rot_y( up ) ;
		mtx_store_d( &m[tbl[TL_UPPER]] ) ;
		nlTranslate( 0.0f, 0.0f, l->len_upper ) ;
		mtx_rot_y( 0x8000 - up - low ) ;
		mtx_store_d( &m[tbl[TL_LOWER]] ) ;
		nlTranslate( 0.0f, 0.0f, -l->len_lower ) ;
		nlUnitRotation() ;
		mtx_rot_y( tag_work.ang_shown ) ;
		nlScale( tag_work.rate, 1.0f, tag_work.rate ) ;
		JOINT_ROT( &l->turn ) ;
		mtx_store_d( &m[tbl[TL_END]] ) ;
		tbl = tbl + TL_MAX ;
		l ++ ;
	}
}

/* the partner's motion goes on to the next frame */
static void partner_count( void )
{
	PL_INFO *p ;

	if( tag_work.hold == 0 ) {
		if( tag_work.rate_add != 0.0f ) {
			tag_work.rate += tag_work.rate_add ;
			if( tag_work.rate < 0.0f ) {
				tag_work.rate = 0.0f ;
				tag_work.rate_add = 0.0f ;
			}
			if( tag_work.rate > 1.0f ) {
				tag_work.rate = 1.0f ;
				tag_work.rate_add = 0.0f ;
			}
		}
		if( tag_work.state & ( TAG_SCRIPT | TAG_MOTION ) ) tag_work.frame ++ ;
	}
	else if( tag_work.hold > 0 ) tag_work.hold -- ;
	if( wall_hit[tag_work.pl ^ 1] ) {
		p = &pl_info[tag_work.pl] ;
		if( tag_work.chr == JANNLEE && p->chr == LEIFANG && p->act == ACT_THROW && p->move == LEIFANG_TAG_THROW_JANNLEE_WALL ) tag_work.state |= TAG_STAY ;
	}
}

/* what comes after the partner's motion */
static void partner_mot_end( void )
{
	Uint16 motion ;

	if( tag_work.state & TAG_GO_ON ) {
		if( tag_work.state & TAG_LEAVE ) tag_work.state &= ~TAG_GO_ON ;
	}
	if( tag_work.state & TAG_CUT ) tag_work.state &= TAG_LEAVE | TAG_AGAIN | TAG_GO_ON ;
	if( !( tag_work.state & ( TAG_SCRIPT | TAG_MOTION | TAG_GO_ON ) ) ) {
		if( tag_work.state & TAG_LEAVE ) {
			tag_work.state = 0 ;
			if( tag_work.flip ) tag_work.ang += tag_work.turn ;
			else tag_work.ang -= tag_work.turn ;
			tag_work.flip = tag_work.flip_next ;
			motion = leave_motion_get( tag_work.pl, &tag_work.pos, tag_work.ang - 0x4000 ) ;
			partner_mot_start( motion, 0 ) ;
		}
		else if( tag_work.state & TAG_AGAIN ) {
			tag_work.state = TAG_AGAIN ;
			partner_mot_start( tag_work.motion, 0 ) ;
		}
		else tag_work.state = 0 ;
	}
	tag_work.on = 1 ;
}
