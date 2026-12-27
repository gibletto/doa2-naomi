/* A player's motion frame by frame: runs its time on, takes the pose from its curves and turns, and blends in
   another motion's pose when the script asks for one. Then setting a motion, at the frame it starts at. */

#include "types.h"
#include "sega.h"
#include "chr_id.h"
#include "player.h"
#include "movedata.h"
#include "matrix.h"
#include "model.h"
#include "joint.h"
#include "plwork.h"
#include "motion.h"
#include "plhit.h"

#pragma inline( curve_get )
#pragma inline( curve_run )
#pragma inline( joint_rot )

/* where a motion's list has each limb's place, turn and angles, the waist's place, and the body's turns. A
   place is three curves in a row */
#define LIST_POS	0
#define LIST_JOINT	1
#define LIST_ANG	2
#define LIST_WAIST	LIMB_MAX
#define LIST_BODY	( LIMB_MAX + 1 )
#define LIST_MAX	( LIMB_MAX + 2 )

static Sint8 mot_list[LIST_MAX][3] = {
	{ 6, 10, 9 }, { 11, 15, 14 }, { 16, 20, 19 }, { 21, 25, 24 },
	{ 3, 4, 5 },		/* not read: the routines have these numbers themselves */
	{ 1, 2, 0 }
} ;

/* turns an angle the nearer way round, and adds how far it is to n, or takes it off */
#define ANG_ADD( n, a ) \
	if( ( a ) > 0x8000 ) { \
		( a ) = ( a ) - 0x10000 ; \
		( n ) -= ( a ) ; \
	} else { \
		( n ) += ( a ) ; \
	}
#define ANG_SUB( n, a ) \
	if( ( a ) > 0x8000 ) { \
		( a ) = ( a ) - 0x10000 ; \
		( n ) += ( a ) ; \
	} else { \
		( n ) -= ( a ) ; \
	}

/* where a curve is */
static Float curve_get( CURVE *c )
{
	Float t = c->time ;
	Float f ;

	f = ( ( c->a * t + c->b ) * t + c->slope ) * t + c->from ;
	return f ;
}

/* where a curve is, which is then taken a frame on */
static Float curve_run( CURVE *c )
{
	Float t = c->time ;
	Float f ;

	c->time++ ;
	f = ( ( c->a * t + c->b ) * t + c->slope ) * t + c->from ;
	return f ;
}

/* turns the current matrix by a joint */
static void joint_rot( JOINT *j )
{
	mtx_rot_z( j->z ) ;
	mtx_rot_y( j->y ) ;
	mtx_rot_x( j->x ) ;
}

/* a frame of the motion */
void mot_play( Sint32 pl )
{
	Sint32 n ;

	n = 0 ;
	if( mot_frame[pl] != 0 || mot_cut[pl] != 0 ) {
		if( mot_held[pl] != MOT_HELD ) {
			if( curve[pl][CURVE_WAIST][0].time == curve[pl][CURVE_WAIST][0].len && curve[pl][CURVE_WAIST][0].last != 0 ) n = curve_hold_ck( pl ) ;
			else n = mot_time_run( pl ) ;
		}
		if( mot_cut[pl] ) {
			mot_cut[pl] = 0 ;
			if( n == 0 ) n = 1 ;
			mot_held[pl] = MOT_HELD ;
			mot_wait[pl] = -1 ;
		}
		if( n != 0 ) {
			mot_pos_set( pl ) ;
			mot_ang_set( pl, n ) ;
			if( pose_on[pl] ) pose_mix( pl, n ) ;
			if( limb_fit[pl] == LF_ON ) limb_fit[pl] = LF_READY ;
		}
		if( mot_held[pl] == MOT_HELD && mot_wait[pl] == -1 ) mot_end_set( pl ) ;
	}
	if( mot_frame[pl] == 0 ) {
		if( mot_stop[pl] != 0 ) {
			pl_info[pl].move_stat = MV_PLAY ;
			mot_stop[pl] = 0 ;
			mot_restart[pl] = 1 ;
			mot_frame[pl] = 1 ;
		} else if( mot_loop[pl] != LOOP_NONE ) {
			pl_info[pl].move_stat = MV_PLAY ;
			mot_frame[pl] = FRAME_LOOP ;
		}
	}
	if( mot_loop[pl] == LOOP_STOP ) mot_loop[pl] = LOOP_STOPPED ;
	pl_info[pl].speed = 1.0F ;
}

/* runs the time on, and the curves with it frame by frame, up to where the script waits. The frames gone by */
Sint32 mot_time_run( Sint32 pl )
{
	Sint32 n ;
	Sint32 i ;
	Sint32 end ;

	end = 0 ;
	if( mot_frame[pl] == 1 ) {
		mot_time[pl] += 1.0F ;
		mot_count[pl]++ ;
		mot_frame[pl]++ ;
		return 1 ;
	}
	mot_time[pl] += mot_speed[pl] * pl_info[pl].speed ;
	n = mot_time[pl] + 0.5F ;
	i = 0 ;
	while( mot_count[pl] < n ) {
		end = curve_step( pl, i ) ;
		mot_count[pl]++ ;
		mot_frame[pl]++ ;
		i++ ;
		if( mot_wait[pl] == mot_frame[pl] ) {
			mot_time[pl] = mot_count[pl] ;
			mot_waited[pl] = 1 ;
			break ;
		}
		if( end ) break ;
	}
	if( end ) curve_hold_ck( pl ) ;
	return i ;
}

/* takes the waist and the limbs along their curves. In the motions that aren't his own, the tengu's feet are
   raised by up to 0.18 where they come near the ground */
void mot_pos_set( Sint32 pl )
{
	VECTOR pos ;
	Float *z ;
	Float old ;
	PL_INFO *p ;
	Float y, h, rate ;
	LIMB *l ;
	Sint32 i ;

	z = NULL ;
	pos.x = curve_run( &curve[pl][CURVE_WAIST][0] ) ;
	pos.y = curve_run( &curve[pl][CURVE_WAIST][1] ) ;
	pos.z = curve_run( &curve[pl][CURVE_WAIST][2] ) ;
	if( fix_limb[pl] != 0 && mix_time[pl] == 0 ) {
		if( +1 == move_foot[pl] ) {
			if( fix_limb[pl] == FIX_LEG ) z = &limb[pl][LIMB_LEG].pos.z ;
			else if( fix_limb[pl] == FIX_LEG2 ) z = &limb[pl][LIMB_LEG2].pos.z ;
			else if( fix_limb[pl] == FIX_ARM ) z = &limb[pl][LIMB_ARM].pos.z ;
			else if( fix_limb[pl] == FIX_ARM2 ) z = &limb[pl][LIMB_ARM2].pos.z ;
		} else {
			if( fix_limb[pl] == FIX_LEG ) z = &limb[pl][LIMB_LEG2].pos.z ;
			else if( fix_limb[pl] == FIX_LEG2 ) z = &limb[pl][LIMB_LEG].pos.z ;
			else if( fix_limb[pl] == FIX_ARM ) z = &limb[pl][LIMB_ARM2].pos.z ;
			else if( fix_limb[pl] == FIX_ARM2 ) z = &limb[pl][LIMB_ARM].pos.z ;
		}
		old = *z ;
		fix_limb[pl] = 0 ;
	}
	if( +1 == move_foot[pl] ) {
		for( i = 0 ; i < LIMB_MAX ; i++ ) {
			limb[pl][i].pos.x = curve_run( &curve[pl][i][0] ) ;
			limb[pl][i].pos.y = curve_run( &curve[pl][i][1] ) ;
			limb[pl][i].pos.z = curve_run( &curve[pl][i][2] ) ;
		}
		waist_pos[pl].x += pos.x - foot_pos[pl].x ;
		waist_pos[pl].y = pos.y ;
		waist_pos[pl].z += pos.z - foot_pos[pl].z ;
	} else {
		for( i = 0 ; i < LIMB_MAX ; i++ ) {
			limb[pl][i].pos.x = -curve_run( &curve[pl][i][0] ) ;
			limb[pl][i].pos.y = curve_run( &curve[pl][i][1] ) ;
			limb[pl][i].pos.z = curve_run( &curve[pl][i][2] ) ;
		}
		waist_pos[pl].x -= pos.x - foot_pos[pl].x ;
		waist_pos[pl].y = pos.y ;
		waist_pos[pl].z += pos.z - foot_pos[pl].z ;
	}
	foot_pos[pl].x = pos.x ;
	foot_pos[pl].z = pos.z ;
	if( z != NULL ) waist_pos[pl].z -= *z - old ;

	p = &pl_info[pl] ;
	l = limb[pl] ;
	if( p->chr == BANKOTSUBOU && ( p->move_from == 1 || p->motion >= MOTION_COMMON ) ) {
		y = waist_pos[pl].y ;
		for( i = LIMB_LEG2 ; i <= LIMB_LEG ; i++ ) {
			h = l[i].pos.y ;
			if( y <= 0.0F || y >= 1.18F ) continue ;
			if( h < 0.0F ) continue ;
			if( h > 0.36F ) rate = 0.0F ;
			else if( h > 0.18F ) rate = ( 0.36F - h ) * ( 1.0F / 0.18F ) ;
			else rate = 1.0F ;
			if( y <= 0.6F ) rate = y * rate * ( 1.0F / 0.6F ) ;
			l[i].pos.y += 0.18F * rate ;
		}
	}
}

/* takes the turns of the joints and limbs n frames on */
void mot_ang_set( Sint32 pl, Sint32 n )
{
	Sint32 i ;
	LIMB *l ;
	Sint32 x, y, z ;

	for( ; n != 0 ; n-- ) {
		if( move_foot[pl] == -1 ) {
			for( i = 0 ; i < BODY_JOINT_MAX ; i++ ) {
				x = joint_key[pl][i][0] ;
				y = joint_key[pl][i][1] ;
				z = joint_key[pl][i][2] ;
				joint_key[pl][i] += 3 ;
				joint[pl][i].x = x ;
				joint[pl][i].y = -y ;
				joint[pl][i].z = -z ;
			}
			for( i = 0 ; i < LIMB_MAX ; i++ ) {
				l = &limb[pl][i] ;
				x = LIMB_TURN( pl )[i][0] ;
				y = LIMB_TURN( pl )[i][1] ;
				z = LIMB_TURN( pl )[i][2] ;
				LIMB_TURN( pl )[i] += 3 ;
				joint[pl][l->joint].x = x ;
				joint[pl][l->joint].y = -y ;
				joint[pl][l->joint].z = -z ;
				x = limb_key[pl][i][0] ;
				y = limb_key[pl][i][1] ;
				limb_key[pl][i] += 2 ;
				l->ang_x = x ;
				l->ang_y = -y ;
			}
		} else {
			for( i = 0 ; i < BODY_JOINT_MAX ; i++ ) {
				x = joint_key[pl][i][0] ;
				y = joint_key[pl][i][1] ;
				z = joint_key[pl][i][2] ;
				joint_key[pl][i] += 3 ;
				joint[pl][i].x = x ;
				joint[pl][i].y = y ;
				joint[pl][i].z = z ;
			}
			for( i = 0 ; i < LIMB_MAX ; i++ ) {
				l = &limb[pl][i] ;
				x = LIMB_TURN( pl )[i][0] ;
				y = LIMB_TURN( pl )[i][1] ;
				z = LIMB_TURN( pl )[i][2] ;
				LIMB_TURN( pl )[i] += 3 ;
				joint[pl][l->joint].x = x ;
				joint[pl][l->joint].y = y ;
				joint[pl][l->joint].z = z ;
				x = limb_key[pl][i][0] ;
				y = limb_key[pl][i][1] ;
				limb_key[pl][i] += 2 ;
				l->ang_x = x ;
				l->ang_y = y ;
			}
		}
	}
}

/* takes the pose n frames nearer to the other motion's */
void pose_mix( Sint32 pl, Sint32 n )
{
	Sint32 ang ;
	Float rate ;
	VECTOR *bone ;
	VECTOR pos ;
	LIMB *l ;
	JOINT *j ;
	Sint32 i ;

	if( pose_on[pl] == PO_NEW ) {
		pose_get( pl, ( Uint16 )pose_no[pl] ) ;
		pose_on[pl] = PO_ON ;
	}
	if( n == 0 ) return ;

	nlUnitMatrix() ;
	bone = skeleton_std ;
	joint_rot( &joint[pl][2] ) ;
	nlTranslateV( &bone[0] ) ;
	joint_rot( &joint[pl][0] ) ;
	vec_calc( &bone[1], &pos ) ;
	ang = fatan2( pos.x, pos.z ) - ( Uint16 )pose_ang[pl] ;

	rate = pose_rate[pl] + n * pose_rate_add[pl] ;
	if( rate > 1.0F ) {
		rate = 1.0F ;
	} else if( rate < 0.0F ) {
		rate = 0.0F ;
		pose_on[pl] = PO_NONE ;
	}
	pose_rate[pl] = rate ;

	/* the body's turns stand behind the limbs' in pose_joint_to, in the order of a motion's list */
	j = joint[pl] ;
	pose_joint_mix( &j[2], &pose_joint_to[pl][4], ang, rate ) ;
	pose_joint_mix( &j[0], &pose_joint_to[pl][5], 0, rate ) ;
	pose_joint_mix( &j[1], &pose_joint_to[pl][6], 0, rate ) ;
	pose_joint_mix( &j[6], &pose_joint_to[pl][0], ang, rate ) ;
	pose_joint_mix( &j[4], &pose_joint_to[pl][1], ang, rate ) ;
	pose_joint_mix( &j[5], &pose_joint_to[pl][2], ang, rate ) ;
	pose_joint_mix( &j[3], &pose_joint_to[pl][3], ang, rate ) ;
	for( i = 0, l = limb[pl] ; i < LIMB_MAX ; l++, i++ ) {
		pose_ang_mix( &l->ang_x, pose_limb_ang[pl][i], ang, rate ) ;
		pose_pos_mix( &l->pos, &pose_limb_pos[pl][i], ang, rate ) ;
	}
	waist_pos[pl].y += ( pose_waist_y[pl] - waist_pos[pl].y ) * rate ;
}

/* gets the pose a shared motion starts from, and the way its chest points */
void pose_get( Sint32 pl, Sint32 no )
{
	MOT_DATA *list = mot_common[no] ;
	Sint32 i ;
	Sint16 *key ;
	CURVE_KEY *ckey ;
	VECTOR *bone ;
	JOINT *j ;
	VECTOR pos ;

	if( +1 == move_foot[pl] ) {
		j = &pose_joint_to[pl][LIMB_MAX] ;
		for( i = 0 ; i < BODY_JOINT_MAX ; i++ ) {
			key = list[i] ;
			j->x = ( Uint16 )key[0] ;
			j->y = ( Uint16 )key[1] ;
			j->z = ( Uint16 )key[2] ;
			j++ ;
		}
		j = pose_joint_to[pl] ;
		for( i = 0 ; i < LIMB_MAX ; i++ ) {
			ckey = list[mot_list[i][LIST_POS]] ;
			pose_limb_pos[pl][i].x = KEY_VALUE( ckey->value ) ;
			ckey = list[mot_list[i][LIST_POS] + 1] ;
			pose_limb_pos[pl][i].y = KEY_VALUE( ckey->value ) ;
			ckey = list[mot_list[i][LIST_POS] + 2] ;
			pose_limb_pos[pl][i].z = KEY_VALUE( ckey->value ) ;
			key = list[mot_list[i][LIST_JOINT]] ;
			j->x = ( Uint16 )key[0] ;
			j->y = ( Uint16 )key[1] ;
			j->z = ( Uint16 )key[2] ;
			key = list[mot_list[i][LIST_ANG]] ;
			pose_limb_ang[pl][i][0] = ( Uint16 )key[0] ;
			pose_limb_ang[pl][i][1] = ( Uint16 )key[1] ;
			j++ ;
		}
	} else {
		j = &pose_joint_to[pl][LIMB_MAX] ;
		for( i = 0 ; i < BODY_JOINT_MAX ; i++ ) {
			key = list[i] ;
			j->x = ( Uint16 )key[0] ;
			j->y = -( Uint16 )key[1] ;
			j->z = -( Uint16 )key[2] ;
			j++ ;
		}
		j = pose_joint_to[pl] ;
		for( i = 0 ; i < LIMB_MAX ; i++ ) {
			ckey = list[mot_list[i ^ 1][LIST_POS]] ;
			pose_limb_pos[pl][i].x = -KEY_VALUE( ckey->value ) ;
			ckey = list[mot_list[i ^ 1][LIST_POS] + 1] ;
			pose_limb_pos[pl][i].y = KEY_VALUE( ckey->value ) ;
			ckey = list[mot_list[i ^ 1][LIST_POS] + 2] ;
			pose_limb_pos[pl][i].z = KEY_VALUE( ckey->value ) ;
			key = list[mot_list[i ^ 1][LIST_JOINT]] ;
			j->x = ( Uint16 )key[0] ;
			j->y = -( Uint16 )key[1] ;
			j->z = -( Uint16 )key[2] ;
			j++ ;
			key = list[mot_list[i ^ 1][LIST_ANG]] ;
			pose_limb_ang[pl][i][0] = ( Uint16 )key[0] ;
			pose_limb_ang[pl][i][1] = -( Uint16 )key[1] ;
		}
	}
	ckey = list[4] ;
	pose_waist_y[pl] = KEY_VALUE( ckey->value ) ;
	nlUnitMatrix() ;
	bone = skeleton_std ;
	joint_rot( &pose_joint_to[pl][LIMB_MAX] ) ;
	nlTranslateV( bone ) ;
	joint_rot( &pose_joint_to[pl][LIMB_MAX + 1] ) ;
	vec_calc( &bone[1], &pos ) ;
	pose_ang[pl] = fatan2( pos.x, pos.z ) ;
}

/* a place, taken part of the way to the other pose's as that is turned by ang */
void pose_pos_mix( VECTOR *p, VECTOR *to, Sint32 ang, Float rate )
{
	Float s, c ;
	Float x, z ;
	Float keep ;

	if( ang != 0 ) {
		c = fsca_cos( ang ) ;
		s = fsca_sin( ang ) ;
		x = c * to->x + s * to->z ;
		z = -( s * to->x ) + c * to->z ;
	} else {
		x = to->x ;
		z = to->z ;
	}
	keep = 1.0F - rate ;
	p->x = p->x * keep + x * rate ;
	p->y = p->y * keep + to->y * rate ;
	p->z = p->z * keep + z * rate ;
}

/* the turn the current matrix is */
void pose_joint_get( JOINT *j )
{
	Float len ;

	mtx_store_d( &joint_mtx ) ;
	j->x = fatan2( joint_mtx.axis.y.z, joint_mtx.axis.z.z ) & 0xFFFF ;
	j->z = fatan2( joint_mtx.axis.x.y, joint_mtx.axis.x.x ) & 0xFFFF ;
	len = _builtin_sqrtf( joint_mtx.axis.x.x * joint_mtx.axis.x.x + joint_mtx.axis.x.y * joint_mtx.axis.x.y ) ;
	j->y = -fatan2( joint_mtx.axis.x.z, len ) & 0xFFFF ;
}

/* a joint's turn, the same way. What lies between the two can be written in two ways: takes the nearer one */
void pose_joint_mix( JOINT *j, JOINT *to, Sint32 ang, Float rate )
{
	JOINT d ;
	Sint32 x, y, z ;
	Sint32 x2, y2, z2 ;
	Sint32 n ;

	nlUnitMatrix() ;
	mtx_rot_x( -j->x ) ;
	mtx_rot_y( -j->y ) ;
	mtx_rot_z( -j->z ) ;
	mtx_rot_y( ang ) ;
	mtx_rot_z( to->z ) ;
	mtx_rot_y( to->y ) ;
	mtx_rot_x( to->x ) ;
	pose_joint_get( &d ) ;

	nlUnitMatrix() ;
	mtx_rot_z( j->z ) ;
	mtx_rot_y( j->y ) ;
	mtx_rot_x( j->x ) ;
	x = d.x & 0xFFFF ;
	y = d.y & 0xFFFF ;
	z = d.z & 0xFFFF ;
	x2 = ( d.x + 0x8000 ) & 0xFFFF ;
	y2 = ( 0x8000 - d.y ) & 0xFFFF ;
	z2 = ( d.z + 0x8000 ) & 0xFFFF ;
	n = 0 ;
	ANG_ADD( n, x )
	ANG_SUB( n, x2 )
	ANG_ADD( n, y )
	ANG_SUB( n, y2 )
	ANG_ADD( n, z )
	ANG_SUB( n, z2 )
	if( n > 0 ) {
		x = x2 ;
		y = y2 ;
		z = z2 ;
	}
	mtx_rot_z( z * rate ) ;
	mtx_rot_y( y * rate ) ;
	mtx_rot_x( x * rate ) ;
	pose_joint_get( j ) ;
}

/* a limb's turn about x and y, taken part of the way to the other pose's */
void pose_ang_mix( Sint32 *a, Sint32 *to, Sint32 ang, Float rate )
{
	Sint32 x, y, x2, y2, n ;

	n = 0 ;
	ang = ang + to[1] ;
	x = ( to[0] - a[0] ) & 0xFFFF ;
	y = ( ang - a[1] ) & 0xFFFF ;
	x2 = ( 0x8000 - ( Uint32 )to[0] - a[0] ) & 0xFFFF ;
	y2 = ( ( Uint32 )ang - a[1] + 0x8000 ) & 0xFFFF ;
	ANG_ADD( n, x )
	ANG_SUB( n, x2 )
	ANG_ADD( n, y )
	ANG_SUB( n, y2 )
	if( n > 0 ) {
		x = x2 ;
		y = y2 ;
	}
	a[0] = ( Sint32 )( x * rate ) + a[0] ;
	a[1] = ( Sint32 )( y * rate ) + a[1] ;
}

/* sets a motion */
void mot_set( Sint32 pl, Sint32 no )
{
	PL_INFO *p = &pl_info[pl] ;
	MOT_DATA **tbl ;

	mot_shown[pl] = no ;
	if( p->motion < MOTION_COMMON && no < MOTION_COMMON ) {
		if( p->move_from == 1 ) tbl = slot_get( pl ^ 1, MD_MOTION ) ;
		else tbl = slot_get( pl, MD_MOTION ) ;
	} else {
		tbl = mot_common ;
	}
	no &= MOTION_NO ;
	p->turn_on = 0 ;
	if( crouch_swap[pl] ) {
		p->crouch = 1 ;
		crouch_swap[pl] = 0 ;
	} else if( p->move != MOVE_GUARD_LOW ) {
		p->crouch = 0 ;
	}
	att_hit_done[pl] = 0 ;
	mot_no[pl] = MOT_NONE ;
	mot_turned[pl] = 0 ;
	mot_data_set( pl, tbl[no] ) ;
}

/* the turns of a list of data, from the word ofs on */
#define TURN_KEY( data, ofs )	( ( Sint16 * )( data ) + ( ofs ) )

/* sets a motion's keys and curves, from its lists of data, at the frame it starts at */
void mot_data_set( Sint32 pl, MOT_DATA *list )
{
	Sint32 i ;
	Sint32 top ;

	mot_held[pl] = 0 ;
	if( mix_kind[pl] != 0 ) mot_frame[pl] = 1 ;
	else mot_frame[pl] = mot_top[pl] ;
	top = mot_top[pl] - 1 ;
	joint_key[pl][0] = TURN_KEY( list[mot_list[LIST_BODY][0]], top * 3 ) ;
	joint_key[pl][1] = TURN_KEY( list[mot_list[LIST_BODY][1]], top * 3 ) ;
	joint_key[pl][2] = TURN_KEY( list[mot_list[LIST_BODY][2]], top * 3 ) ;
	if( +1 == move_foot[pl] ) {
		for( i = 0 ; i < LIMB_MAX ; i++ ) {
			limb_key[pl][i] = TURN_KEY( list[mot_list[i][LIST_ANG]], top * 2 ) ;
			LIMB_TURN( pl )[i] = TURN_KEY( list[mot_list[i][LIST_JOINT]], top * 3 ) ;
			curve_key[pl][i][0] = list[mot_list[i][LIST_POS]] ;
			curve_key[pl][i][1] = list[mot_list[i][LIST_POS] + 1] ;
			curve_key[pl][i][2] = list[mot_list[i][LIST_POS] + 2] ;
		}
	} else {
		for( i = 0 ; i < LIMB_MAX ; i++ ) {
			limb_key[pl][i] = TURN_KEY( list[mot_list[i ^ 1][LIST_ANG]], top * 2 ) ;
			LIMB_TURN( pl )[i] = TURN_KEY( list[mot_list[i ^ 1][LIST_JOINT]], top * 3 ) ;
			curve_key[pl][i][0] = list[mot_list[i ^ 1][LIST_POS]] ;
			curve_key[pl][i][1] = list[mot_list[i ^ 1][LIST_POS] + 1] ;
			curve_key[pl][i][2] = list[mot_list[i ^ 1][LIST_POS] + 2] ;
		}
	}
	curve_key[pl][CURVE_WAIST][0] = list[3] ;
	curve_key[pl][CURVE_WAIST][1] = list[4] ;
	curve_key[pl][CURVE_WAIST][2] = list[5] ;
	if( mix_kind[pl] > MIX_PLAY && mix_from[pl] > 2 ) {
		waist_ofs_get( pl, mix_from[pl] ) ;
		foot_pos[pl].x = waist_ofs[pl].x ;
		foot_pos[pl].z = waist_ofs[pl].z ;
	} else {
		if( mot_top[pl] > 1 ) {
			waist_ofs_get( pl, mot_top[pl] ) ;
			foot_pos[pl].x = waist_ofs[pl].x ;
			foot_pos[pl].z = waist_ofs[pl].z ;
			waist_ofs[pl].z = 0.0F ;
			waist_ofs[pl].x = 0.0F ;
		} else {
			foot_pos[pl].z = 0.0F ;
			foot_pos[pl].x = 0.0F ;
			waist_ofs[pl].z = 0.0F ;
			waist_ofs[pl].x = 0.0F ;
		}
	}
	curve_start( pl ) ;
	waist_to[pl].x = curve_get( &curve[pl][CURVE_WAIST][0] ) - waist_ofs[pl].x ;
	waist_to[pl].y = curve_get( &curve[pl][CURVE_WAIST][1] ) ;
	waist_to[pl].z = curve_get( &curve[pl][CURVE_WAIST][2] ) - waist_ofs[pl].z ;
	waist_to[pl].x *= move_foot[pl] ;
	mot_count[pl] = mot_top[pl] ;
	mot_time[pl] = mot_top[pl] ;
	mot_top[pl] = 1 ;
}
