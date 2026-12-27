/* The mix from one motion's pose into the next: works out how far everything has to go each frame, and takes it
   there step by step. */

#include "types.h"
#include "sega.h"
#include "chr_id.h"
#include "player.h"
#include "movedata.h"
#include "matrix.h"
#include "joint.h"
#include "plwork.h"
#include "motion.h"
#include "pllook.h"
#include "angle.h"

#pragma inline( curve_get )
#pragma inline( limb_pos_mix_set )

/* a pose to stand in */
typedef struct STAND_POSE {
	struct {
		VECTOR	pos ;
		JOINT	joint ;		/* of the joint it hangs from */
		Sint32	ang_x ;
		Sint32	ang_y ;
	} limb[LIMB_MAX] ;
	JOINT	waist ;
} STAND_POSE ;

/* each with the one foot in front, and with the other */
STAND_POSE hold_pose = {
	{
		{ { -0.3F, 0.97F, 0.1F }, { 6350, 19879, 14820 }, -7470, -19013 },
		{ { 0.0F, 0.97F, 0.5F }, { -2372, -26542, -9727 }, -6539, 12684 },
		{ { -0.1F, 0.11F, -0.3F }, { 0, -14563, 0 }, 4606, 2382 },
		{ { 0.1F, 0.11F, 0.35F }, { 0, -3640, 0 }, 2864, -20167 }
	},
	{ 796, -9153, -404 }
} ;

STAND_POSE hold_pose_l = {
	{
		{ { -0.0F, 0.97F, 0.5F }, { -2372, 26542, 9727 }, -6539, -12684 },
		{ { 0.3F, 0.97F, 0.1F }, { 6350, -19879, -14820 }, -7470, 19013 },
		{ { -0.1F, 0.11F, 0.35F }, { 0, 3640, 0 }, 2864, 20167 },
		{ { 0.1F, 0.11F, -0.3F }, { 0, 14563, 0 }, 4606, -2382 }
	},
	{ 796, 9153, 404 }
} ;

STAND_POSE stand_pose = {
	{
		{ { -0.3F, 1.05F, 0.1F }, { 6529, 19932, 14821 }, -7617, -19153 },
		{ { 0.0F, 1.05F, 0.5F }, { -1648, -26187, -9516 }, -7157, 13269 },
		{ { -0.1F, 0.11F, -0.3F }, { 0, -14563, 0 }, 4048, 3062 },
		{ { 0.1F, 0.11F, 0.35F }, { 0, -3640, 0 }, 2742, -20632 }
	},
	{ 910, -10922, -546 }
} ;

STAND_POSE stand_pose_l = {
	{
		{ { -0.0F, 1.05F, 0.5F }, { -1648, 26187, 9516 }, -7157, -13269 },
		{ { 0.3F, 1.05F, 0.1F }, { 6529, -19932, -14821 }, -7617, 19153 },
		{ { -0.1F, 0.11F, 0.35F }, { 0, 3640, 0 }, 2742, 20632 },
		{ { 0.1F, 0.11F, -0.3F }, { 0, 14563, 0 }, 4048, -3062 }
	},
	{ 910, 10922, 546 }
} ;

STAND_POSE crouch_pose = {
	{
		{ { -0.3F, 0.8F, 0.1F }, { 6529, 19932, 14821 }, -7617, -19153 },
		{ { 0.0F, 0.8F, 0.5F }, { -1648, -26187, -9516 }, -7157, 13269 },
		{ { -0.1F, 0.11F, -0.3F }, { 0, -14563, 0 }, 6293, 570 },
		{ { 0.1F, 0.11F, 0.35F }, { 0, -3640, 0 }, 3492, -19005 }
	},
	{ 910, -10922, -546 }
} ;

STAND_POSE crouch_pose_l = {
	{
		{ { -0.0F, 0.8F, 0.5F }, { -1648, 26187, 9516 }, -7157, -13269 },
		{ { 0.3F, 0.8F, 0.1F }, { 6529, -19932, -14821 }, -7617, 19153 },
		{ { -0.1F, 0.11F, 0.35F }, { 0, 3640, 0 }, 3492, 19005 },
		{ { 0.1F, 0.11F, -0.3F }, { 0, 14563, 0 }, 6293, -570 }
	},
	{ 910, 10922, 546 }
} ;

/* the joint each limb hangs from */
Sint8 pose_joint[LIMB_MAX] = { 6, 4, 5, 3 } ;

/* where a curve is */
static Float curve_get( CURVE *c )
{
	Float t = c->time ;

	return ( ( c->a * t + c->b ) * t + c->slope ) * t + c->from ;
}

/* a frame of the mix. With the step it takes as many as the move's speed makes */
void mix_main( Sint32 pl )
{
	Float t ;
	Sint32 n ;

	if( step_kind[pl] != 0 ) {
		t = pl_info[pl].speed + step_rate[pl] ;
		step_rate[pl] = nlFraction( t ) ;
		n = t + 0.5F ;
		while( n != 0 ) {
			mix_step( pl ) ;
			n-- ;
			if( mix_time[pl] == 0 ) break ;
		}
	} else {
		mix_step( pl ) ;
	}
}

/* takes the pose a frame on, and the motion's frame with it */
void mix_step( Sint32 pl )
{
	Sint32 i ;
	JOINT *j ;
	JOINT *add ;
	Float z ;
	Float t ;
	Sint32 n ;
	Sint16 frame ;

	for( i = 0 ; i < LIMB_MAX ; i++ ) {
		limb[pl][i].pos.x += limb_add[pl][i].x ;
		limb[pl][i].pos.y += limb_add[pl][i].y ;
		limb[pl][i].pos.z += limb_add[pl][i].z ;
		limb[pl][i].ang_x += limb_add_x[pl][i] ;
		limb[pl][i].ang_y += limb_add_y[pl][i] ;
	}
	if( mix_fix_limb[pl] != 0 ) {
		if( +1 == move_foot[pl] ) {
			if( mix_fix_limb[pl] == FIX_LEG ) z = 0.0F - limb_add[pl][LIMB_LEG].z ;
			else if( mix_fix_limb[pl] == FIX_LEG2 ) z = 0.0F - limb_add[pl][LIMB_LEG2].z ;
			else if( mix_fix_limb[pl] == FIX_ARM ) z = 0.0F - limb_add[pl][LIMB_ARM].z ;
			else if( mix_fix_limb[pl] == FIX_ARM2 ) z = 0.0F - limb_add[pl][LIMB_ARM2].z ;
		} else {
			if( mix_fix_limb[pl] == FIX_LEG ) z = 0.0F - limb_add[pl][LIMB_LEG2].z ;
			else if( mix_fix_limb[pl] == FIX_LEG2 ) z = 0.0F - limb_add[pl][LIMB_LEG].z ;
			else if( mix_fix_limb[pl] == FIX_ARM ) z = 0.0F - limb_add[pl][LIMB_ARM2].z ;
			else if( mix_fix_limb[pl] == FIX_ARM2 ) z = 0.0F - limb_add[pl][LIMB_ARM].z ;
		}
		waist_pos[pl].z += z ;
	} else {
		waist_pos[pl].z += waist_add[pl].z ;
	}
	waist_pos[pl].x += waist_add[pl].x ;
	waist_pos[pl].y += waist_add[pl].y ;
	j = joint[pl] ;
	add = joint_add[pl] ;
	for( i = 0 ; i < MIX_JOINT_MAX ; j++, add++, i++ ) {
		j->x += add->x ;
		j->y += add->y ;
		j->z += add->z ;
	}
	mix_time[pl]-- ;
	if( mix_kind[pl] != 0 ) {
		if( mix_kind[pl] == MIX_FRAMES ) {
			if( mot_frame[pl] == 1 ) {
				t = mix_to[pl] / ( mix_time[pl] + 1 ) ;
				n = t ;
			} else {
				t = ( mix_to[pl] - mot_frame[pl] ) / ( mix_time[pl] + 1 ) ;
				n = mot_frame[pl] + ( Sint32 )t ;
			}
			frame = n ;
		} else if( mix_kind[pl] == MIX_JUMP ) {
			frame = mix_from[pl] - mix_time[pl] + 3 ;
		} else if( mix_kind[pl] == MIX_STEP ) {
			frame = mix_from[pl] + step_time[pl] - mix_time[pl] - 1 ;
		} else {
			t = mix_len[pl] * ( mix_len[pl] - mix_time[pl] + 1 ) / mix_time_max[pl] ;
			n = t + 0.5F ;
			frame = ( Sint32 )( n * mix_speed[pl] + 0.5F ) + mix_to[pl] - 1 ;
		}
		if( frame <= 0 ) frame = 1 ;
		if( frame_max[pl] != 0 ) {
			if( frame > frame_max[pl] ) frame = frame_max[pl] ;
		}
		mot_frame[pl] = frame ;
		while( mot_wait[pl] != -1 && mot_frame[pl] > mot_wait[pl] ) {
			mot_wait[pl] = -1 ;
			mot_script_run( pl ) ;
			script_mark_set( pl ) ;
		}
	}
	if( !mix_time[pl] ) {
		mix_kind[pl] = 0 ;
		if( step_kind[pl] != 0 ) {
			if( pl_info[pl].act == ACT_STAND && ( pl_info[pl].move == MOVE_GUARD || pl_info[pl].move == MOVE_GUARD_LOW ) ) step_kind[pl] = 0 ;
		}
		if( curve[pl][CURVE_WAIST][0].len == 0 && mot_wait[pl] == -1 ) mot_end_set( pl ) ;
	}
}

/* puts a player straight into the pose it stands in */
void stand_pose_set( Sint32 pl )
{
	const STAND_POSE *pose ;
	Sint32 i ;
	JOINT *j ;
	LIMB *l ;

	if( move_foot[pl] == +1 ) {
		if( pose_kind[pl] == POSE_HOLD ) pose = &hold_pose ;
		else pose = ( !pl_info[pl].crouch ) ? &stand_pose : &crouch_pose ;
	} else {
		if( pose_kind[pl] == POSE_HOLD ) pose = &hold_pose_l ;
		else pose = ( !pl_info[pl].crouch ) ? &stand_pose_l : &crouch_pose_l ;
	}
	joint[pl][2].x = pose->waist.x ;
	joint[pl][2].y = pose->waist.y ;
	joint[pl][2].z = pose->waist.z ;
	for( i = 0 ; i < LIMB_MAX ; i++ ) {
		j = &joint[pl][pose_joint[i]] ;
		j->x = pose->limb[i].joint.x ;
		j->y = pose->limb[i].joint.y ;
		j->z = pose->limb[i].joint.z ;
	}
	for( i = 0 ; i < LIMB_MAX ; i++ ) {
		l = &limb[pl][i] ;
		l->pos.x = pose->limb[i].pos.x ;
		l->pos.y = pose->limb[i].pos.y ;
		l->pos.z = pose->limb[i].pos.z ;
		l->ang_x = pose->limb[i].ang_x ;
		l->ang_y = pose->limb[i].ang_y ;
		if( pl_info[pl].chr == BANKOTSUBOU && ( i == LIMB_LEG2 || i == LIMB_LEG ) ) l->pos.y += 0.18F ;
	}
}

/* a limb's place in the mix */
static void limb_pos_mix_set( Sint32 pl, VECTOR *to, VECTOR *from, VECTOR *add )
{
	add->x = ( to->x - from->x ) / mix_time[pl] ;
	add->y = ( to->y - from->y ) / mix_time[pl] ;
	add->z = ( to->z - from->z ) / mix_time[pl] ;
}

/* works out what the mix adds each frame: from the pose it is in to the motion's */
void mix_set( Sint32 pl )
{
	JOINT ang ;
	VECTOR pos ;
	LIMB *l ;
	JOINT *j ;
	Sint32 i ;
	Float f ;

	mix_time[pl]++ ;
	if( pose_kind[pl] != POSE_OWN ) {
		if( pl_info[pl].act == ACT_STAND ) stand_pose_set( pl ) ;
	} else if( turn_back_on[pl] != 0 ) {
		l = limb[pl] ;
		for( i = 0 ; i < LIMB_MAX ; l++, i++ ) {
			l->pos.x = 0.0F - l->pos.x ;
			l->pos.z = 0.0F - l->pos.z ;
			l->ang_y = l->ang_y + 0x8000 ;
		}
		j = &joint[pl][2] ;
		for( i = 2 ; i < 7 ; j++, i++ ) {
			j->y = j->y + 0x8000 ;
			j->z = -j->z ;
		}
	}
	if( waist_carry[pl].mode != WC_NONE ) {
		waist_to[pl].x = waist_carry[pl].x ;
		waist_to[pl].z = waist_carry[pl].z ;
		waist_carry[pl].mode = WC_NONE ;
	}
	waist_pos[pl].y = waist_ofs[pl].y ;
	if( mix_on[pl] != 0 ) {
		waist_add[pl].x = waist_to[pl].x / mix_time[pl] ;
		waist_add[pl].y = ( waist_to[pl].y - waist_ofs[pl].y ) / mix_time[pl] ;
		waist_add[pl].z = waist_to[pl].z / mix_time[pl] ;
	} else {
		waist_add[pl].x = 0.0F ;
		waist_add[pl].y = ( waist_to[pl].y - waist_ofs[pl].y ) / mix_time[pl] ;
		waist_add[pl].z = 0.0F ;
	}
	for( i = 0 ; i < LIMB_MAX ; i++ ) {
		f = curve_get( &curve[pl][i][0] ) ;
		pos.x = f ;
		f = curve_get( &curve[pl][i][1] ) ;
		pos.y = f ;
		f = curve_get( &curve[pl][i][2] ) ;
		pos.z = f ;
		pos.x *= move_foot[pl] ;
		limb_pos_mix_set( pl, &pos, &limb[pl][i].pos, &limb_add[pl][i] ) ;
		if( +1 == move_foot[pl] ) {
			ang.x = LIMB_TURN( pl )[i][0] ;
			ang.y = LIMB_TURN( pl )[i][1] ;
			ang.z = LIMB_TURN( pl )[i][2] ;
		} else {
			ang.x = LIMB_TURN( pl )[i][0] ;
			ang.y = -LIMB_TURN( pl )[i][1] ;
			ang.z = -LIMB_TURN( pl )[i][2] ;
		}
		joint_mix_set( pl, limb[pl][i].joint, &ang ) ;
		limb_mix_set( pl, i, limb_key[pl][i] ) ;
	}
	look_joint_set( pl ) ;
	for( i = 0 ; i < BODY_JOINT_MAX ; i++ ) {
		ang.x = joint_key[pl][i][0] ;
		ang.y = joint_key[pl][i][1] * move_foot[pl] ;
		ang.z = joint_key[pl][i][2] * move_foot[pl] ;
		joint_mix_set( pl, i, &ang ) ;
	}
	mix_time[pl]-- ;
}

/* a joint's part of the mix. The same turn can be written in two ways, the other with x and z half a circle on and y
   taken from half a circle: the joint's turn is first put the other way when that is nearer to the new one */
void joint_mix_set( Sint32 pl, Sint32 no, JOINT *to )
{
	JOINT *j = &joint[pl][no] ;
	Sint32 x2, y2, z2 ;		/* the way to go with the turn put the other way, */
	Sint32 x, y, z ;		/* and with it as it is */
	Sint32 n ;				/* how much longer it is as it is: over 0 for the other way */
	Sint32 time ;
	JOINT *add ;

	x = ( ( int )to->x - ( int )j->x ) & 0xFFFF ;	/* the casts change nothing but the code */
	y = ( to->y - j->y ) & 0xFFFF ;
	z = ( ( int )to->z - ( int )j->z ) & 0xFFFF ;
	x2 = ( to->x - j->x + 0x8000 ) & 0xFFFF ;
	y2 = ( to->y + j->y + 0x8000 ) & 0xFFFF ;
	z2 = ( to->z - j->z + 0x8000 ) & 0xFFFF ;
	n = 0 ;
	if( x < 0x8000 ) {
		n += x ;
		x2 -= 0x10000 ;
		n += x2 ;
	} else {
		x -= 0x10000 ;
		n -= x ;
		n -= x2 ;
	}
	if( z < 0x8000 ) {
		n += z ;
		z2 -= 0x10000 ;
		n += z2 ;
	} else {
		z -= 0x10000 ;
		n -= z ;
		n -= z2 ;
	}
	if( y < 0x8000 ) {
		n += y ;
	} else {
		y -= 0x10000 ;
		n -= y ;
	}
	if( y2 < 0x8000 ) {
		n -= y2 ;
	} else {
		y2 -= 0x10000 ;
		n += y2 ;
	}
	if( n > 0 ) {
		x = x2 ;
		y = y2 ;
		z = z2 ;
		j->x += 0x8000 ;
		j->y = 0x8000 - j->y ;
		j->z = 0x8000 + j->z ;
	}
	add = &joint_add[pl][no] ;
	time = mix_time[pl] ;
	add->x = x / time ;
	add->y = y / time ;
	add->z = z / time ;
}

/* a limb's part of the mix, the same way */
void limb_mix_set( Sint32 pl, Sint32 no, Sint16 *to )
{
	Sint32 ang_x, ang_y ;
	Sint32 x, y ;
	Sint32 x2, y2 ;
	Sint32 n ;

	n = 0 ;
	if( move_foot[pl] == 1 ) {
		ang_x = to[0] ;
		ang_y = to[1] ;
	} else {
		ang_x = to[0] ;
		ang_y = -to[1] ;
	}
	x = ( ( Uint32 )ang_x - limb[pl][no].ang_x ) & 0xFFFF ;
	y = ( ( Uint32 )ang_y - limb[pl][no].ang_y ) & 0xFFFF ;
	n += ANG_LEN( x ) + ANG_LEN( y ) ;
	x2 = ( -ang_x - limb[pl][no].ang_x + 0x8000 ) & 0xFFFF ;
	y2 = ( ang_y - limb[pl][no].ang_y + 0x8000 ) & 0xFFFF ;
	n -= ANG_LEN( x2 ) + ANG_LEN( y2 ) ;
	if( n > 0 ) {
		x = x2 ;
		y = y2 ;
	}
	if( x > 0x8000 ) x -= 0x10000 ;
	if( y > 0x8000 ) y -= 0x10000 ;
	limb_add_x[pl][no] = x / mix_time[pl] ;
	limb_add_y[pl][no] = y / mix_time[pl] ;
}
