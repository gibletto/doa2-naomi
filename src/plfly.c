/* The players off the ground: a flight after a hit, a jump, an attack on one who lies and a drop over an
   edge, each with what starts it and what moves it a frame; how high the ground is under a player; and
   how the two bodies push each other apart. */

#include "types.h"
#include "sega.h"
#include "stg_id.h"
#include "player.h"
#include "movedata.h"
#include "model.h"
#include "hitmap.h"
#include "ground.h"
#include "matrix.h"
#include "pldata.h"
#include "plfly.h"
#include "reacttbl.h"
#include "plmain.h"
#include "plpos.h"
#include "plcall.h"
#include "camera.h"
#include "motion.h"
#include "plwork.h"
#include "stgnow.h"
#include "plbody.h"

/* plmove.c's. react_fly_get takes a Uint16 there, so plmove.h isn't included */
extern Uint8 opp_away_ck( Sint32 pl ) ;
extern Uint8 react_fly_get( Sint32 pl, Sint32 move ) ;

#pragma inline( ground_y_get, throw_vec_set )

/* how far ang, pl's own, is off the line from it to the other */
#define LINE_ANG( d, ang, pl ) \
	if( pl == 0 ) d = ang - view_ang ; \
	else d = ang - view_ang - 0x8000

/* more than a right angle, to either side */
#define LINE_BACK( d )	( ( ( d + 0x4000 ) & 0xFFFF ) > 0x8000 )

/* the way pl pushes: along its own line to the other's side, or away from it when it is pl itself that
   is moved */
#define PUSH_ANG_SET( ang, pl, to ) { \
	Sint32 d ; \
 \
	if( to != pl ) { \
		if( pl_info[pl].act == ACT_OTHER && pl_info[pl].move >= MOVE_GETUP_TOP && pl_info[pl].move <= MOVE_GETUP_END ) { \
			if( pl == 0 ) ang = view_ang & 0xFFFF ; \
			else ang = ( view_ang + 0x8000 ) & 0xFFFF ; \
		} else { \
			ang = pl_info[pl].ang ; \
			LINE_ANG( d, ang, pl ) ; \
			if( LINE_BACK( d ) ) ang = ( ang + 0x8000 ) & 0xFFFF ; \
		} \
	} else { \
		PL_INFO *opp ; \
 \
		ang = pl_info[pl].ang ; \
		LINE_ANG( d, ang, pl ) ; \
		if( !LINE_BACK( d ) ) ang = ( ang + 0x8000 ) & 0xFFFF ; \
		opp = &pl_info[pl ^ 1] ; \
		if( opp->act == ACT_DOWN && 0.0F == opp->y ) { \
			if( pl_info[pl].foot == 1 ) ang = ( ang + 0x4000 ) & 0xFFFF ; \
			else ang = ( ang + 0xC000 ) & 0xFFFF ; \
		} \
	} \
}

/* pl moves to, which can be itself, by dist (not used) */
void body_push_set( Uint8 pl, Uint8 to, Float dist )
{
	Sint32 ang ;
	Float x, z ;
	PUSH_XZ pos ;

	if( 0.0F == dist ) return ;
	PUSH_ANG_SET( ang, pl, to ) ;
	x = fsca_cos( ang ) * dist ;
	z = -( fsca_sin( ang ) * dist ) ;
	pl_info[to].x += x ;
	pl_info[to].z += z ;
	body_push[to][PUSH_X] += x ;
	body_push[to][PUSH_Z] += z ;
}

/* the one of the two that is not to, moved the other way by dist (not used). body_push gets it with the wrong sign */
void body_push_back( Uint8 pl, Uint8 to, Float dist )
{
	Sint32 ang ;
	Float x, z ;
	PUSH_XZ pos ;

	if( 0.0F == dist ) return ;
	PUSH_ANG_SET( ang, pl, to ) ;
	x = fsca_cos( ang ) * dist ;
	z = -( fsca_sin( ang ) * dist ) ;
	pl_info[to ^ 1].x -= x ;
	pl_info[to ^ 1].z -= z ;
	body_push[to ^ 1][PUSH_X] += x ;
	body_push[to ^ 1][PUSH_Z] += z ;
}

/* the way a throw goes (ang, and rise for how steeply), as a vector of length len, in throw_vec_x, y and z */
void throw_vec_set( Sint32 ang, Sint32 rise, Float len )
{
	Float flat = fsca_cos( rise ) * len ;

	throw_vec_x = fsca_cos( ang ) * flat ;
	throw_vec_y = fsca_sin( rise ) * len ;
	throw_vec_z = -( fsca_sin( ang ) * flat ) ;
}

#define WAY_BACK	0x8000

#define DROP_FALL	0.006F		/* how much faster one who drops falls each frame */

/* a hit from behind, by its kind */
#define KIND_BACK_CK( k )	( ( k ) == HIT_BACK || ( k ) == HIT_COUNTER_BACK || ( k ) == HIT_LOW_BACK || \
	( k ) == HIT_LOW_COUNTER_BACK || ( k ) == HIT_AIR_BACK )

/* the way a hit sends the player: along the way it faces when it comes from behind */
#define FLY_WAY_SET( way, p, k ) \
	if( KIND_BACK_CK( k ) ) way = p->ang ; \
	else way = ( p->ang + WAY_BACK ) & 0xFFFF

/* the frames until one that rises at spd has come down by h */
#define DROP_TIME( h, spd, add )	( ( 0.0F == add ) ? -( h / spd ) : \
	nlRoundUp( ( spd + nlAbsSqrt( spd * spd + add * h * 2.0F ) ) / add ) )

/* would the hit that has just landed take the player over the edge in its way? */
Uint8 edge_fly_ck( Sint32 pl, PL_INFO *p )
{
	Uint8 ret = 0 ;
	Uint8 no, hit_kind ;
	Sint32 opl ;
	Sint32 ang, way, kind, dir ;
	FLY_FALL *fall ;
	Float spd, add, rate, h, t, dist, len, far ;
	MD_ATTACK_REC *att ;
	KNOCK *knock ;
	VECTOR *body ;
	VECTOR pos ;

	no = react_fly_get( pl, p->move ) ;
	ang = fly_data[no].ang ;
	spd = fly_data[no].spd ;
	fall = &fly_fall[fly_data[no].fall] ;
	add = fall->add2 ;
	rate = fall->rate ;
	opl = pl ^ 1 ;
	hit_kind = p->hit_kind ;
	att = ATTACK_TBL( opl ) ;
	knock = knock_tbl[att[att_no[opl]].knockback] ;
	ang = ang + knock[hit_kind].ang ;
	spd *= knock[hit_kind].rate ;
	spd *= chr_light[p->chr] ;
	if( ( ( ang + 0x4000 ) & 0xFFFF ) > 0x8000 ) return 0 ;
	FLY_WAY_SET( way, p, p->hit_kind ) ;
	body = &body_pos[pl][0] ;
	dir = way + 0x4000 ;
	pos.x = body->x - fsca_sin( dir ) * 0.5F ;
	pos.z = body->z - fsca_cos( dir ) * 0.5F ;
	kind = wall_dist_get( &dist, pos.x, pos.z, dir ) ;
	if( kind != STG_EDGE ) return 0 ;
	body = &body_pos[pl][0] ;
	throw_vec_set( way, ang, spd ) ;
	h = body->y - ground_y_pos( pl, body->x, body->z ) ;
	t = DROP_TIME( h, throw_vec_y, add ) ;
	if( t > 0.0F ) {
		far = ( nlPow( rate, t - 1.0F ) - 1.0F / rate ) / nlLog( rate ) ;
		len = _builtin_sqrtf( throw_vec_x * throw_vec_x + throw_vec_z * throw_vec_z ) ;
		len *= far ;
	} else len = 0.0F ;
	if( dist - 0.5F <= len ) ret = 1 ;
	return ret ;
}

/* a hit throws the player up: how high it starts, and how fast it goes which way */
void fly_start( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Uint8 no, hit_kind, opl ;
	Sint32 ang, way ;
	FLY_FALL *fall ;
	Float y, low, spd, brake ;
	KNOCK *knock ;

	if( p->damage_kind == DK_THROWN ) p->y = body_pos[pl][0].y ;
	else if( p->damage_kind == DK_HANG ) {
		y = ground_y_get( pl ) ;
		low = y + 0.2F ;
		if( body_pos[pl][0].y > low ) p->y = low ;
		else p->y = body_pos[pl][0].y ;
	} else if( !( p->hit_kind == HIT_AIR || p->hit_kind == HIT_AIR_BACK || ( p->move >= MOVE_DROP && p->move <= MOVE_DROP_HARD_FACE ) ) ) {
		y = ground_y_get( pl ) ;
		low = y + 0.885F * fly_height[p->chr] ;
		/* the two reactions by number aren't known better */
		if( low > body_pos[pl][0].y && p->move != 0x16E && p->move != 0x16F && p->move != MOVE_FALL_LOW_FACE &&
			p->move != MOVE_FALL_LOW_FACE_BACK && p->move != MOVE_FALL_LOW && p->move != MOVE_FALL_LOW_BACK ) p->y = low ;
		else p->y = body_pos[pl][0].y ;
	} else p->y = body_pos[pl][0].y ;
	no = slot_fly_get( pl ) ;
	ang = fly_data[no].ang ;
	spd = fly_data[no].spd ;
	fall = &fly_fall[fly_data[no].fall] ;
	fall_add[pl] = fall->add ;
	fall_add2[pl] = fall->add2 ;
	air_rate_xz[pl] = fall->rate ;
	opl = pl ^ 1 ;
	hit_kind = p->hit_kind ;
	if( p->damage_kind == DK_TO_WALL || p->damage_kind == DK_THROWN ) knock = knock_tbl[2] ;		/* knock_same: nothing added */
	else {
		MD_ATTACK_REC *att = ATTACK_TBL( opl ) ;

		knock = knock_tbl[att[att_no[opl]].knockback] ;
	}
	ang = ang + knock[hit_kind].ang ;
	spd = spd * knock[hit_kind].rate * chr_light[p->chr] ;
	if( tag_air_no[pl] ) {
		Sint32 rise = ang & 0xFFFF ;

		if( rise <= 0x4000 ) ang = ( Float )rise * nlPow( 0.9F, ( Float )( tag_air_no[pl] - 1 ) ) ;
	}
	FLY_WAY_SET( way, p, hit_kind ) ;
	brake = fly_fall[fly_data[no].fall].brake ;
	/* z has the wrong sign, but every brake in use is 0 */
	air_brake_x[pl] = fsca_cos( way ) * brake ;
	air_brake_z[pl] = fsca_sin( way ) * brake ;
	throw_vec_set( way, ang, spd ) ;
	air_spd_x[pl] = throw_vec_x ;
	air_spd_y[pl] = throw_vec_y ;
	air_spd_z[pl] = throw_vec_z ;
	fly_moved[pl].x = 0.0F ;
	fly_moved[pl].y = 0.0F ;
	fly_moved[pl].z = 0.0F ;
	if( 0.0F <= air_spd_y[pl] ) p->fly = FP_UP ;
	else {
		p->fly = FP_DOWN ;
		fall_add[pl] = fall_add2[pl] ;
	}
	if( edge_over[pl] == EO_GOING ) {
		Float h, t ;
		VECTOR pos ;

		h = p->y - floor_y( 0.0F, 0.0F ) ;
		t = DROP_TIME( h, air_spd_y[pl], fall_add[pl] ) ;
		if( t > 0.0F ) {
			pos.x = p->x + air_spd_x[pl] * t ;
			pos.z = p->z + air_spd_z[pl] * t ;
		} else {
			pos.x = p->x ;
			pos.z = p->z ;
		}
		tag_pos[pl].x = pos.x ;
		tag_pos[pl].z = pos.z ;
		tag_pos[pl].y = floor_y( pos.x, pos.z ) ;
	}
}

/* a player thrown up moves on, until it has come down */
void fly_main( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Float y ;

	fly_moved[pl].x += air_spd_x[pl] ;
	fly_moved[pl].y += air_spd_y[pl] ;
	fly_moved[pl].z += air_spd_z[pl] ;
	p->x += air_spd_x[pl] ;
	p->y += air_spd_y[pl] ;
	p->z += air_spd_z[pl] ;
	y = ground_y_get( pl ) ;
	if( p->y <= y ) pl_land( pl ) ;
	air_spd_y[pl] -= fall_add[pl] ;
	air_spd_x[pl] = air_spd_x[pl] * air_rate_xz[pl] * 1.0F - air_brake_x[pl] ;
	air_spd_z[pl] = air_spd_z[pl] * air_rate_xz[pl] * 1.0F - air_brake_z[pl] ;
	if( p->fly == FP_UP && 0.0F > air_spd_y[pl] ) {
		p->fly = FP_DOWN ;
		fall_add[pl] = fall_add2[pl] ;
	}
}

void jump_start( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Sint32 ang ;
	Uint8 kind, way ;
	Float time, dist, spd, up, fall ;

	kind = p->jump_kind ;
	way = p->jump_way ;
	ang = p->ang & 0xFFFF ;
	time = jump_data[kind][way].time ;
	dist = jump_data[kind][way].dist ;
	fall = jump_fall[JUMP_FALL_NOW].add * time ;
	up = -0.0001F + 0.5F * fall ;
	spd = 0.0F ;
	if( 0.0F != dist ) spd = dist / time ;
	air_spd_x[pl] = fsca_cos( ang ) * spd * 1.0F ;
	air_spd_y[pl] = up * 1.0F ;
	air_spd_z[pl] = -( fsca_sin( ang ) * spd * 1.0F ) ;
}

/* how much of a step of len, along the way the player faces, there is room for in the stage's box: the
   walls are looked for on the side it would reach first (not used) */
Float box_room_get( Sint32 pl, Float len )
{
	PL_INFO *p = &pl_info[pl] ;
	Sint32 ang = p->ang & 0xFFFF ;
	Sint32 part ;
	Float to_x, to_z ;
	Float dx, dz, room, w, h, s, c, n, add, d, d2 ;

	to_x = p->x + fsca_cos( ang ) * len ;
	to_z = p->z - fsca_sin( ang ) * len ;
	room = len ;
	w = stg_box_w * 0.5F ;
	h = stg_box_d * 0.5F ;
	if( !( to_x < w + -0.7F && to_x >= 0.7F - w ) || !( to_z < h + -0.7F && to_z >= 0.7F - h ) ) {
		if( 0.0F > len ) ang = ( ang + 0x8000 ) & 0xFFFF ;
		s = fsca_sin( ang ) ;
		c = fsca_cos( ang ) ;
		if( ang >= 0xC000 ) part = 3 ;
		else if( ang >= 0x8000 ) part = 2 ;
		else if( ang >= 0x4000 ) part = 1 ;
		else part = 0 ;
		switch( part ) {
		case 0:
			dx = w - p->x ;
			dz = h - p->z ;
			break ;
		case 1:
			dx = -w - p->x ;
			dz = h - p->z ;
			break ;
		case 2:
			dx = -w - p->x ;
			dz = -h - p->z ;
			break ;
		case 3:
			dx = w - p->x ;
			dz = -h - p->z ;
			break ;
		}
		room = add = 0.0F ;
		n = 1.0F ;
		if( 0.0F == s || ( 0.0F != c && _builtin_fabsf( dx / c ) <= _builtin_fabsf( dz / s ) ) ) {
			if( len > 0.0F ) {
				d = 1.6F ;
				d2 = 1.3F ;
			} else {
				d = 1.2F ;
				d2 = 0.7F ;
			}
			if( 0.0F < to_x ) {
				Float s_z ;

				dx = w - d - p->x ;
				if( dx >= 0.0F ) {
					s_z = add ;
					if( c ) s_z = dx * s * n / c ;
					if( d2 - h <= s_z + p->z && h - d2 > s_z + p->z ) {
						room = _builtin_fabsf( dx / c ) ;
						if( 0.0F > len ) room = -( room * n ) ;
					} else if( 0.0F < to_z ) {
						dz = h - d2 - p->z ;
						if( dz >= 0.0F ) {
							if( s ) add = dz * c * n / s ;
							if( d - w <= add + p->x && w - d > add + p->x ) {
								room = _builtin_fabsf( dz / s ) ;
								if( 0.0F > len ) room = -( room * n ) ;
							}
						}
					} else {
						dz = -h + d2 - p->z ;
						if( 0.0F > dz ) {
							if( s ) add = dz * c * n / s ;
							if( d - w <= add + p->x && w - d > add + p->x ) {
								room = _builtin_fabsf( dz / s ) ;
								if( 0.0F > len ) room = -( room * n ) ;
							}
						}
					}
				}
			} else {
				Float s_z ;

				dx = -w + d - p->x ;
				if( 0.0F > dx ) {
					s_z = add ;
					if( c ) s_z = dx * s * n / c ;
					if( d2 - h <= s_z + p->z && h - d2 > s_z + p->z ) {
						room = _builtin_fabsf( dx / c ) ;
						if( 0.0F > len ) room = -( room * n ) ;
					} else if( 0.0F < to_z ) {
						dz = h - d2 - p->z ;
						if( dz >= 0.0F ) {
							if( s ) add = dz * c * n / s ;
							if( d - w <= add + p->x && w - d > add + p->x ) {
								room = _builtin_fabsf( dz / s ) ;
								if( 0.0F > len ) room = -( room * n ) ;
							}
						}
					} else {
						dz = -h + d2 - p->z ;
						if( 0.0F > dz ) {
							if( s ) add = dz * c * n / s ;
							if( d - w <= add + p->x && w - d > add + p->x ) {
								room = _builtin_fabsf( dz / s ) ;
								if( 0.0F > len ) room = -( room * n ) ;
							}
						}
					}
				}
			}
		} else {
			/* the same both ways */
			if( len > 0.0F ) {
				d = 0.7F ;
				d2 = 1.2F ;
			} else {
				d = 0.7F ;
				d2 = 1.2F ;
			}
			if( 0.0F < to_z ) {
				Float s_x ;

				dz = h - d2 - p->z ;
				if( dz >= 0.0F ) {
					s_x = add ;
					if( s ) s_x = dz * c * n / s ;
					if( d - w <= s_x + p->x && w - d > s_x + p->x ) {
						room = _builtin_fabsf( dz / s ) ;
						if( 0.0F > len ) room = -( room * n ) ;
					} else if( 0.0F < to_x ) {
						dx = w - d - p->x ;
						if( dx >= 0.0F ) {
							if( c ) add = dx * s * n / c ;
							if( d2 - h <= add + p->z && h - d2 > add + p->z ) {
								room = _builtin_fabsf( dx / c ) ;
								if( 0.0F > len ) room = -( room * n ) ;
							}
						}
					} else {
						dx = -w + d - p->x ;
						if( 0.0F > dx ) {
							if( c ) add = dx * s * n / c ;
							if( d2 - h <= add + p->z && h - d2 > add + p->z ) {
								room = _builtin_fabsf( dx / c ) ;
								if( 0.0F > len ) room = -( room * n ) ;
							}
						}
					}
				}
			} else {
				Float s_x ;

				dz = -h + d2 - p->z ;
				if( 0.0F > dz ) {
					s_x = add ;
					if( s ) s_x = dz * c * n / s ;
					if( d - w <= s_x + p->x && w - d > s_x + p->x ) {
						room = _builtin_fabsf( dz / s ) ;
						if( 0.0F > len ) room = -( room * n ) ;
					} else if( 0.0F < to_x ) {
						/* z for x, here and in the next, which has the wrong slope as well */
						dx = w - d - p->z ;
						if( dx >= 0.0F ) {
							if( c ) add = dx * s * n / c ;
							if( d2 - h <= add + p->z && h - d2 > add + p->z ) {
								room = _builtin_fabsf( dx / c ) ;
								if( 0.0F > len ) room = -( room * n ) ;
							}
						}
					} else {
						dx = -w + d - p->z ;
						if( 0.0F > dx ) {
							if( c ) add = dx * c * n / s ;
							if( d2 - h <= add + p->z && h - d2 > add + p->z ) {
								room = _builtin_fabsf( dx / c ) ;
								if( 0.0F > len ) room = -( room * n ) ;
							}
						}
					}
				}
			}
		}
		return room ;
	}
	return room ;
}

void jump_main( Sint32 pl )
{
	Sint32 opl = pl ^ 1 ;
	PL_INFO *p = &pl_info[pl] ;
	PL_INFO *opp = &pl_info[opl] ;
	Float step = 1.0F ;
	Float y ;
	JUMP_FALL *fall ;

	p->y += air_spd_y[pl] ;
	if( p->touch == 1 && p->act == ACT_JUMP && p->move != MOVE_JUMP_BACK &&
		!( opp->act == ACT_JUMP && opp->move == MOVE_JUMP_BACK ) && opp->act != ACT_DOWN && opp->act != ACT_DOWN_HIT ) {
		air_spd_x[pl] = air_spd_x[pl] * 0.5F ;
		air_spd_z[pl] = air_spd_z[pl] * 0.5F ;
	} else if( p->touch == 1 && p->act == ACT_AIR_ATT && opp->act != ACT_DOWN && opp->act != ACT_DOWN_HIT ) {
		p->x += step * air_spd_x[pl] ;
		p->z += step * air_spd_z[pl] ;
		opp->x += step * air_spd_x[pl] ;
		opp->z += step * air_spd_z[pl] ;
	} else {
		p->x += step * air_spd_x[pl] ;
		p->z += step * air_spd_z[pl] ;
	}
	y = ground_y_get( pl ) ;
	if( p->y <= y && 0.0F > air_spd_y[pl] ) pl_land( pl ) ;
	fall = &jump_fall[JUMP_FALL_NOW] ;
	air_spd_y[pl] -= fall->add * step ;
	air_spd_x[pl] = fall->rate_x * air_spd_x[pl] * step ;
	air_spd_z[pl] = fall->rate_z * air_spd_z[pl] * step ;
	if( p->jump_part == JP_UP && 0.0F > air_spd_y[pl] ) p->jump_part = JP_DOWN ;
}

/* an attack on one who lies jumps to where the other will be */
void down_att_start( Sint32 pl )
{
	Sint32 opl = pl ^ 1 ;
	PL_INFO *p = &pl_info[pl] ;
	PL_INFO *opp = &pl_info[opl] ;
	Sint32 from = pl ;
	Sint32 ang ;
	Uint8 no ;
	MD_MOVE_REC *move ;
	MD_DOWN_ATT_REC *rec ;
	VECTOR pos, v ;
	Float dist, up, time, spd ;

	if( p->move_from == 1 ) from ^= 1 ;
	move = MOVE_TBL( from ) ;
	no = move[p->move].attack ;
	rec = DOWN_ATT_TBL( pl ) ;
	pos.x = opp->x ;
	pos.y = opp->y ;
	pos.z = opp->z ;
	if( air_now_ck( opl ) == 1 ) {
		v.x = air_spd_x[opl] ;
		v.y = air_spd_y[opl] ;
		v.z = air_spd_z[opl] ;
		while( pos.y > ground_y_pos( opl, pos.x, pos.z ) ) {
			pos.x += v.x ;
			pos.y += v.y ;
			pos.z += v.z ;
			v.x = v.x * air_rate_xz[opl] - air_brake_x[opl] ;
			v.y -= fall_add[opl] ;
			v.z = v.z * air_rate_xz[opl] - air_brake_z[opl] ;
		}
		ang = fatan2( air_spd_x[opl], air_spd_z[opl] ) ;
		pos.x += fsca_sin( ang ) * 0.25F ;
		pos.z += fsca_cos( ang ) * 0.25F ;
	}
	v = body_up[opl] ;
	VEC_SUB( &v, BONE_POS( opl, BONE_WAIST ) ) ;
	ang = fatan2( v.x, v.z ) ;
	pos.x += fsca_sin( ang ) * 0.1F ;
	pos.z += fsca_cos( ang ) * 0.1F ;
	DIST_SET( &dist, &pos, p ) ;
	dist += rec[no].dist ;
	up = ground_y_pos( opl, pos.x, pos.z ) - p->y ;
	up += rec[no].y ;
	if( dist > rec[no].reach + 1.0F ) dist = rec[no].reach + -0.5F ;
	if( 0.0F > dist ) dist = 0.0F ;
	time = rec[no].time ;
	fall_add[pl] = down_att_fall ;
	air_spd_y[pl] = up / time + 0.5F * ( fall_add[pl] * time ) ;
	spd = dist / time ;
	ang = fatan2( pos.x - p->x, pos.z - p->z ) ;
	air_spd_x[pl] = fsca_sin( ang ) * spd ;
	air_spd_z[pl] = fsca_cos( ang ) * spd ;
}

void down_att_main( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Float y ;

	p->x += air_spd_x[pl] ;
	p->y += air_spd_y[pl] ;
	p->z += air_spd_z[pl] ;
	y = ground_y_get( pl ) ;
	if( p->y <= y && 0.0F > air_spd_y[pl] ) pl_land( pl ) ;
	air_spd_y[pl] -= fall_add[pl] ;
	if( p->jump_part == JP_UP && 0.0F > air_spd_y[pl] ) p->jump_part = JP_DOWN ;
}

/* over an edge: the player goes on the way its body was going, or straight down */
void edge_drop_set( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;

	air_spd_x[pl] = body_pos[pl][0].x - body_pos[pl][1].x ;
	air_spd_y[pl] = body_pos[pl][0].y - body_pos[pl][1].y ;
	air_spd_z[pl] = body_pos[pl][0].z - body_pos[pl][1].z ;
	fall_add[pl] = DROP_FALL ;
	air_spd_y[pl] -= fall_add[pl] ;
	if( 0.0F < air_spd_y[pl] ) air_spd_y[pl] = 0.0F ;
	switch( STG_NOW ) {
	case STG_BLUE_CAVE:
		if( stg_part == 1 ) {
			PL_INFO *opp = &pl_info[pl ^ 1] ;
			VECTOR v ;
			Sint32 ang ;

			v.x = p->x - opp->x ;
			v.z = p->z - opp->z ;
			ang = fatan2( v.x, v.z ) ;
			p->x = opp->x + fsca_sin( ang ) * 3.0F ;
			p->z = opp->z + fsca_cos( ang ) * 3.0F ;
			air_spd_x[pl] = 0.0F ;
			air_spd_y[pl] = -0.3F ;
			air_spd_z[pl] = 0.0F ;
		}
		break ;
	}
	if( throw_wall_ck( pl, TW_OVER_ANY_CK ) == 1 ) {
		air_spd_x[pl] = 0.0F ;
		air_spd_y[pl] = -0.3F ;
		air_spd_z[pl] = 0.0F ;
	}
}

/* the wall of a round place, from inside it */
#define ROUND_WALL_GET( ang, dist, x, z, center, r ) { \
	Float dx = x - center.x ; \
	Float dz = z - center.z ; \
	Float len = _builtin_sqrtf( dx * dx + dz * dz ) ; \
 \
	*ang = fatan2( dx, dz ) + 0x8000 ; \
	*dist = r - len ; \
}

/* what is round x, z where a player lands: two stages have a round place there */
Sint32 edge_wall_get( Sint32 *ang, Float *dist, Float x, Float z )
{
	Sint32 kind ;

	if( STG_NOW == STG_BLUE_CAVE && stg_part == 0 ) {
		ROUND_WALL_GET( ang, dist, x, z, drop_center, drop_center_r ) ;
		kind = HIT_WALL ;
	} else if( STG_NOW == STG_WATER_FALL || STG_NOW == STG_WATER_FALL_NIGHT ) {
		ROUND_WALL_GET( ang, dist, x, z, drop_center2, drop_center2_r ) ;
		kind = HIT_WALL ;
	} else kind = wall_near_get( ang, dist, x, z ) ;
	return kind ;
}

/* where the player will land, kept off the walls there */
void edge_drop_calc( Sint32 pl )
{
	Sint32 opl = pl ^ 1 ;
	PL_INFO *p = &pl_info[pl] ;
	PL_INFO *opp = &pl_info[opl] ;
	VECTOR v, pos ;
	Float t, dist, x, z ;
	Sint32 ang, kind, dir ;

	t = drop_time_get( pl ) ;
	if( t > 0.0F ) {
		v.x = air_spd_x[pl] * t ;
		v.z = air_spd_z[pl] * t ;
	} else {
		v.x = 0.0F ;
		v.z = 0.0F ;
	}
	pos.x = p->x + v.x ;
	pos.z = p->z + v.z ;
	if( !( p->act == ACT_JUMP && p->move == MOVE_EDGE_FOLLOW ) ) {
		kind = edge_wall_get( &ang, &dist, pos.x, pos.z ) ;
		if( kind >= HIT_WALL && 0.0F >= dist && 0.0F < t ) {
			dir = fatan2( v.x, v.z ) ;
			if( ( ( dir - ang + 0x4000 ) & 0xFFFF ) >= 0x8000 ) {
				air_spd_x[pl] *= 0.5F ;
				air_spd_z[pl] *= 0.5F ;
				v.x *= 0.5F ;
				v.z *= 0.5F ;
				pos.x = p->x + v.x ;
				pos.z = p->z + v.z ;
				kind = edge_wall_get( &ang, &dist, pos.x, pos.z ) ;
			}
		}
		if( kind >= HIT_WALL && dist + -1.0F <= 0.0F ) {
			pos.x -= fsca_sin( ang ) * ( dist + -1.0F ) ;
			pos.z -= fsca_cos( ang ) * ( dist + -1.0F ) ;
			if( edge_pos_pl != -1 ) {
				VECTOR to, spd ;

				to = pos ;
				VEC_SUB( &to, &edge_pos ) ;
				ang = fatan2( to.x, to.z ) - fatan2( v.x, v.z ) ;
				spd.x = air_spd_x[pl] ;
				spd.y = air_spd_y[pl] ;
				spd.z = air_spd_z[pl] ;
				VEC_TURN( &spd, ang ) ;
				air_spd_x[pl] = spd.x ;
				air_spd_z[pl] = spd.z ;
				VEC_TURN( &v, ang ) ;
			}
			x = pos.x - v.x - p->x ;
			z = pos.z - v.z - p->z ;
			if( opp->edge_drop == ED_DROP ) {
				opp->x += x ;
				opp->z += z ;
				tag_pos[opl].x += x ;
				tag_pos[opl].z += z ;
				wall_pushed[opl] = 1 ;
			}
			p->x += x ;
			p->z += z ;
			wall_pushed[pl] = 1 ;
		}
	}
	tag_pos[pl].x = pos.x ;
	tag_pos[pl].z = pos.z ;
	tag_pos[pl].y = floor_y( pos.x, pos.z ) ;
}

/* one frame of a drop */
void drop_main( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;

	p->x += air_spd_x[pl] ;
	p->y += air_spd_y[pl] ;
	p->z += air_spd_z[pl] ;
	if( p->act == ACT_JUMP && p->jump_part == JP_UP && 0.0F > air_spd_y[pl] ) p->jump_part = JP_DOWN ;
	if( !( over_pl >= 0 && over_pl < PL_MAX ) && edge_gone[pl] == 0 && p->y <= ground_y_get( pl ) &&
		0.0F > air_spd_y[pl] ) pl_land( pl ) ;
	air_spd_y[pl] -= fall_add[pl] ;
}

/* the two are moved together towards the stage's middle (not used) */
void pair_shift( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	PL_INFO *opp = &pl_info[pl ^ 1] ;
	Sint32 ang ;
	Float x, z ;

	ang = fatan2( -p->z, p->x ) & 0xFFFF ;
	x = fsca_cos( ang ) * 0.1F ;
	z = -( fsca_sin( ang ) * 0.1F ) ;
	p->x -= x ;
	p->z -= z ;
	opp->x -= x ;
	opp->z -= z ;
}

/* is the player in the air now? */
Uint8 air_now_ck( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Uint8 ret = 0 ;

	if( p->edge_drop == ED_DROP && air_mode[pl] == AIR_EDGE ) ret = 1 ;
	else if( ( p->act == ACT_JUMP && p->move >= MOVE_JUMP_FRONT && p->move <= MOVE_JUMP_BACK ) ||
		( p->act == ACT_AIR_ATT && p->move >= MOVE_AIR_ATT && p->move <= MOVE_AIR_ATT_END ) ) {
		if( ( p->jump_part == JP_UP || p->jump_part == JP_DOWN ) && air_mode[pl] == AIR_JUMP ) ret = 1 ;
	} else if( p->act == ACT_HIT && slot_fly_get( pl ) != FLY_NONE ) {
		if( p->fly == FP_UP || p->fly == FP_DOWN ) ret = 1 ;
	} else if( p->act == ACT_DOWN_ATT ) {
		if( ( p->jump_part == JP_UP || p->jump_part == JP_DOWN ) && air_mode[pl] == AIR_DOWN_ATT ) ret = 1 ;
	}
	return ret ;
}

/* over an edge the ground counts as high as it was before */
#define EDGE_GROUND_CK( p, pl )	( p->edge_drop == ED_NONE && ( ( edge_drop_on == 0 && edge_over[pl] == EO_GOING ) || \
	( edge_drop_on == 1 && edge_over[pl] != EO_DOWN ) ) )

void ground_keep( void )
{
	Sint32 i ;

	for( i = 0 ; i < PL_MAX ; i ++ ) {
		PL_INFO *p = &pl_info[i] ;

		if( !EDGE_GROUND_CK( p, i ) && edge_gone[i] != 1 ) ground_kept[i] = floor_y( p->x, p->z ) ;
	}
}

/* how high the ground is under a player, and at x, z for that player */
Float ground_y_get( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Float y ;

	y = ground_y_pos( pl, p->x, p->z ) ;
	return y ;
}

Float ground_y_pos( Sint32 pl, Float x, Float z )
{
	PL_INFO *p = &pl_info[pl] ;
	Float y ;

	if( EDGE_GROUND_CK( p, pl ) || edge_gone[pl] == 1 ) y = ground_kept[pl] ;
	else y = floor_y( x, z ) ;
	return y ;
}

/* the height a player is put on the ground at */
static Float land_y_get( Sint32 pl ) ;
#pragma inline( land_y_get )

static Float land_y_get( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;

	return ground_y_pos( pl, p->x, p->z ) ;
}

/* the player has come down */
void pl_land( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Float y ;

	if( p->act == ACT_HIT ) p->fly = FP_LAND ;
	else if( p->act == ACT_JUMP || p->act == ACT_AIR_ATT ) p->jump_part = JP_LAND ;
	else if( p->act == ACT_DOWN_ATT ) p->jump_part = JP_LAND ;
	if( edge_over[pl] != EO_GOING || p->edge_drop != ED_NONE ) {
		if( p->edge_drop == ED_DROP ) p->edge_drop = ED_LAND ;
		y = land_y_get( pl ) ;
		p->y = y ;
	}
}

/* a partner's drop into the fight */
#define DROP_IN_CK( p )	( p->act == ACT_JUMP && p->move == MOVE_TAG_DROP )

/* a jump after the other over an edge, or a partner's drop into the fight: to where the other has landed,
   or to its own place */
void drop_start( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Sint32 opl = pl ^ 1 ;
	VECTOR spd, pos ;
	Float h, t, len, wait, dx, dz ;
	Sint32 ang ;

	fall_add[pl] = DROP_FALL ;
	if( DROP_IN_CK( p ) ) wait = 0.0F ;
	else wait = 10.0F ;
	spd.y = fall_add[pl] * wait ;
	if( DROP_IN_CK( p ) ) pos = tag_pos[pl] ;
	else pos = tag_pos[opl] ;
	h = p->y - pos.y ;
	t = DROP_TIME( h, spd.y, fall_add[pl] ) ;
	dx = pos.x - p->x ;
	dz = pos.z - p->z ;
	len = _builtin_sqrtf( dx * dx + dz * dz ) ;
	ang = fatan2( dx, dz ) ;
	if( DROP_IN_CK( p ) ) {
		/* it comes down at its place, which tag_far_set chose */
	} else {
		VECTOR to ;
		Float dist, rest ;
		Sint32 near = 0 ;

		to = pos ;
		rest = len + -2.5F ;
		if( rest < 0.2F + 0.1F * h ) near = 1 ;
		else {
			Sint32 kind ;

			to = pos ;
			to.x -= fsca_sin( ang ) * 2.5F ;
			to.z -= fsca_cos( ang ) * 2.5F ;
			kind = wall_dist_get( &dist, to.x, to.z, ang + 0x8000 ) ;
			if( STG_OPEN_CK( kind ) == 1 || 0.5F > dist ) near = 1 ;
		}
		if( near == 1 ) {
			to = pos ;
			to.x += fsca_sin( ang ) * 1.5F ;
			to.z += fsca_cos( ang ) * 1.5F ;
		}
		pos = to ;
	}
	if( t > 0.0F ) {
		spd.x = ( pos.x - p->x ) / t ;
		spd.z = ( pos.z - p->z ) / t ;
	} else spd.z = spd.x = 0.0F ;
	air_spd_x[pl] = spd.x ;
	air_spd_y[pl] = spd.y ;
	air_spd_z[pl] = spd.z ;
	tag_pos[pl].x = pos.x ;
	tag_pos[pl].z = pos.z ;
	tag_pos[pl].y = floor_y( pos.x, pos.z ) ;
}

/* the frames until one who goes over an edge lands */
Sint32 drop_time_get( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Sint32 ret = 0 ;
	Float h, y ;

	if( p->edge_drop == ED_DROP && air_mode[pl] == AIR_EDGE ) {
		y = ground_y_get( pl ) ;
		h = p->y - y ;
		ret = DROP_TIME( h, air_spd_y[pl], fall_add[pl] ) ;
		if( ret < 0 ) ret = 0 ;
	}
	return ret ;
}

/* going round the other: a step of the move, by the character and how near the other is. A row has five: front,
   front and aside, aside, back and aside, back */
void round_step( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Sint32 ang, row ;
	Float spd ;

	if( p->act != ACT_STAND || p->move < MOVE_ROUND || p->move > MOVE_ROUND_STOP_END ) return ;
	if( round_far[pl] ) {
		if( pl_dist < 2.0F ) round_far[pl] = 0 ;
	} else if( pl_dist > 2.5F ) round_far[pl] = 1 ;
	row = round_far[pl] ;
	switch( p->move ) {
	case MOVE_ROUND + ROUND_FRONT:
		ang = round_tbl[p->chr][row][0].ang ;
		spd = round_tbl[p->chr][row][0].spd ;
		break ;
	case MOVE_ROUND + ROUND_BACK:
		ang = round_tbl[p->chr][row][4].ang ;
		spd = round_tbl[p->chr][row][4].spd ;
		break ;
	case MOVE_ROUND + ROUND_UP:
		ang = round_tbl[p->chr][row][2].ang ;
		spd = round_tbl[p->chr][row][2].spd ;
		break ;
	case MOVE_ROUND + ROUND_DOWN:
		ang = -round_tbl[p->chr][row][2].ang ;
		spd = round_tbl[p->chr][row][2].spd ;
		break ;
	case MOVE_ROUND + ROUND_FRONT_DOWN:
		ang = -round_tbl[p->chr][row][1].ang ;
		spd = round_tbl[p->chr][row][1].spd ;
		break ;
	case MOVE_ROUND + ROUND_FRONT_UP:
		ang = round_tbl[p->chr][row][1].ang ;
		spd = round_tbl[p->chr][row][1].spd ;
		break ;
	case MOVE_ROUND + ROUND_BACK_DOWN:
		ang = -round_tbl[p->chr][row][3].ang ;
		spd = round_tbl[p->chr][row][3].spd ;
		break ;
	case MOVE_ROUND + ROUND_BACK_UP:
		ang = round_tbl[p->chr][row][3].ang ;
		spd = round_tbl[p->chr][row][3].spd ;
		break ;
	default:
		ang = 0 ;
		spd = 0.0F ;
		break ;
	}
	if( move_foot[pl] != 1 ) ang = -ang ;
	if( pl == 0 ) ang = view_ang + ang ;
	else ang = view_ang + ang + 0x8000 ;
	ang &= 0xFFFF ;
	if( 0.0F != spd ) {
		p->x += spd * fsca_cos( ang ) ;
		p->z -= spd * fsca_sin( ang ) ;
	}
}

/* an attack made too near the other, with something behind the other it can be stopped by: how far
   back the player has to go, and which way */
void near_push_get( Sint8 *on, Float *len, Sint32 *ang, Sint32 pl )
{
	Sint32 opl = pl ^ 1 ;
	PL_INFO *p = &pl_info[pl] ;
	PL_INFO *opp = &pl_info[opl] ;
	Float dist ;

	DIST_SET( &dist, opp, p ) ;
	if( 0.6F > dist && ( p->act == ACT_ATT || p->act == ACT_AIR_ATT ) && ( *on == 0 || 0.25F > dist ) &&
		edge_over[opl] != EO_GOING && opp_away_ck( pl ) == 0 && view_back_ck( pl ) == 0 ) {
		STG_FIND find ;
		STG_RANGE range ;
		STG_LINE line ;
		Sint32 kind ;

		range.dist = 1.0F ;
		range.ang_min = 0x2000 ;
		range.ang_max = 0 ;
		line.x = opp->x ;
		line.z = opp->z ;
		line.ang = pl_way_get( pl ) + 0x4000 ;
		line.mode = FIND_ANG ;
		kind = stg_search( &find, &range, &line ) ;
		if( STG_OPEN_CK( kind ) == 0 ) {
			*len = 0.6F - dist ;
			*ang = find.ang ;
			*on = 1 ;
		}
	}
}

/* when the two are more than 6.0 apart each is put back to within that of the other's body */
void body_near_fit( void )
{
	Sint32 i ;
	Float dist ;

	if( scene_ck() == 1 ) return ;
	DIST_SET( &dist, &pl_info[1], &pl_info[0] ) ;
	if( dist > 6.0F ) {
		for( i = 0 ; i < PL_MAX ; i ++ ) {
			PL_INFO *p = &pl_info[i] ;
			VECTOR v ;

			v.x = p->x - body_pos[i ^ 1][0].x ;
			v.y = 0.0F ;
			v.z = p->z - body_pos[i ^ 1][0].z ;
			if( nlScalor( &v ) > 6.0F ) {
				nlScaleUnitVector( &v, &v, 6.0F ) ;
				p->x = v.x + body_pos[i ^ 1][0].x ;
				p->z = v.z + body_pos[i ^ 1][0].z ;
			}
		}
	}
}

/* attacking */
#define ATT_CK( p )	( ( ( p )->act == ACT_ATT || ( p )->act == ACT_AIR_ATT || ( p )->act == ACT_DOWN_ATT ) ? 1 : 0 )

/* attacking, reaching for a throw or holding */
#define ATT_WAY_CK( p )	( ( ( p )->act == ACT_ATT || ( p )->act == ACT_AIR_ATT || ( p )->act == ACT_DOWN_ATT || \
	( p )->act == ACT_THROW_TRY || ( p )->act == ACT_HOLD ) ? 1 : 0 )

/* the bodies push each other: the one that moves into the other takes it along, by their builds, and the
   longer they touch the further they go apart */
void body_push_main( void )
{
	Sint32 i ;
	PL_INFO *p, *opp ;

	for( i = 0 ; i < PL_MAX ; i ++ ) {
		PL_INFO *from = &pl_info[i] ;
		VECTOR *to = &pos_kept[i] ;

		to->x = from->x ;
		to->y = from->y ;
		to->z = from->z ;
	}
	pl_info[0].touch = 0 ;
	pl_info[1].touch = 0 ;
	if( pl_info[0].disp == 0 || pl_info[1].disp == 0 ) return ;
	if( pl_info[0].edge_drop == ED_DROP || pl_info[1].edge_drop == ED_DROP ) return ;
	body_rate = body_rate_old ;
	p = &pl_info[0] ;
	opp = &pl_info[1] ;
	if( body_touch_ck() == 1 ) {
		p->touch = 1 ;
		opp->touch = 1 ;
		body_rate = 1.0F ;
	} else {
		p->touch = 0 ;
		opp->touch = 0 ;
		body_rate = BODY_RATE ;
	}
	if( ( Uint8 )body_push_off_ck() == 0 && ( pl_info[0].touch == 1 || pl_info[1].touch == 1 ) ) {
		Sint32 way[PL_MAX], ang[PL_MAX] ;
		VECTOR move[PL_MAX] = { 0 } ;
		VECTOR to[PL_MAX] = { 0 } ;
		VECTOR push[PL_MAX] = { 0 } ;
		Sint32 rank[PL_MAX] ;
		Float dist, add, front, side ;

		for( i = 0 ; i < PL_MAX ; i ++ ) {
			PL_INFO *p = &pl_info[i] ;

			body_push[i][PUSH_X] = -p->x ;
			body_push[i][PUSH_Z] = -p->z ;
			move[i].x = p->x - body_pos[i][0].x ;
			move[i].z = p->z - body_pos[i][0].z ;
		}
		{
			Float dx, dz ;

			dx = body_pos[1][0].x - body_pos[0][0].x ;
			dz = body_pos[1][0].z - body_pos[0][0].z ;
			way[0] = fatan2( dx, dz ) ;
		}
		way[1] = way[0] + 0x8000 ;
		for( i = 0 ; i < PL_MAX ; i ++ ) {
			PL_INFO *p = &pl_info[i] ;

			if( ATT_WAY_CK( p ) == 1 ) {
				ang[i] = pl_way_get( i ) + 0x4000 ;
				if( ( ( ang[i] - way[i] + 0x4000 ) & 0xFFFF ) > 0x8000 ) ang[i] += 0x8000 ;
			} else ang[i] = way[i] ;
		}
		for( i = 0 ; i < PL_MAX ; i ++ ) {
			Sint32 opl = i ^ 1 ;
			PL_INFO *p = &pl_info[i] ;
			PL_INFO *opp = &pl_info[opl] ;
			Float c = fsca_cos( ang[i] ) ;
			Float s = fsca_sin( ang[i] ) ;

			front = c * move[i].z + s * move[i].x ;
			side = ( -s ) * move[i].z + c * move[i].x ;
			if( front > 0.0F ) {
				if( opp->act == ACT_GUARD || ATT_CK( p ) != 1 ) front *= build_push[chr_build[p->chr]][chr_build[opp->chr]] ;
				to[i].x += s * front ;
				to[i].z += c * front ;
				push[opl].x += s * front ;
				push[opl].z += c * front ;
			} else {
				to[i].x += front * s ;
				to[i].z += front * c ;
			}
			to[i].x += side * c ;
			to[i].z += -( side * s ) ;
		}
		p = &pl_info[0] ;
		opp = &pl_info[1] ;
		DIST_SET( &dist, opp, p ) ;
		add = apart_add / dist ;
		if( add > 0.005F ) add = 0.005F ;
		apart_spd[0] += add ;
		apart_spd[1] += add ;
		for( i = 0 ; i < PL_MAX ; i ++ ) {
			if( apart_spd[i] > 0.0F ) {
				push[i].x -= fsca_sin( ang[i] ) * apart_spd[i] ;
				push[i].z -= fsca_cos( ang[i] ) * apart_spd[i] ;
			} else apart_spd[i] = 0.0F ;
		}
		for( i = 0 ; i < PL_MAX ; i ++ ) {
			PL_INFO *p = &pl_info[i] ;

			rank[i] = 0 ;
			if( p->fall == FALL_DOWN ) rank[i] = 2 ;
			else if( ( ATT_CK( p ) == 1 && air_now_ck( i ) == 0 ) || p->act == ACT_GUARD ) rank[i] = 1 ;
			else if( p->fall == FALL_FLY ) rank[i] = -1 ;
		}
		for( i = 0 ; i < PL_MAX ; i ++ ) {
			PL_INFO *p = &pl_info[i] ;

			if( rank[i] <= rank[i ^ 1] ) {
				to[i].x += push[i].x ;
				to[i].z += push[i].z ;
				if( rank[i] < rank[i ^ 1] ) {
					to[i].x -= push[i ^ 1].x ;
					to[i].z -= push[i ^ 1].z ;
				}
			}
			p->x = body_pos[i][0].x + to[i].x ;
			p->z = body_pos[i][0].z + to[i].z ;
			body_push[i][PUSH_X] += p->x ;
			body_push[i][PUSH_Z] += p->z ;
		}
	} else {
		apart_spd[0] = 0.0F ;
		apart_spd[1] = 0.0F ;
		body_push[0][PUSH_X] = 0.0F ;
		body_push[0][PUSH_Z] = 0.0F ;
		body_push[1][PUSH_X] = 0.0F ;
		body_push[1][PUSH_Z] = 0.0F ;
	}
	body_rate_old = body_rate ;
	body_rate = 1.0F ;
}

/* the players that are not in the air stand on the ground */
void ground_fit( void )
{
	Sint32 i ;
	Float y ;

	for( i = 0 ; i < PL_MAX ; i ++ ) {
		PL_INFO *p = &pl_info[i] ;

		if( edge_over[i] == EO_GOING && p->edge_drop == ED_NONE ) continue ;
		if( p->act == ACT_JUMP && p->move == MOVE_TAG_DROP ) continue ;
		if( air_now_ck( i ) ) continue ;
		y = land_y_get( i ) ;
		p->y = y ;
	}
}

/* BANKOTSUBOU's flight down at one who lies goes to just past the other */
void bankotsu_down_move( Sint32 pl )
{
	if( move_frame[pl] >= 6 && move_frame[pl] <= 16 ) {
		PL_INFO *p = &pl_info[pl] ;
		PL_INFO *opp = &pl_info[pl ^ 1] ;
		Sint32 ang ;
		Float x, z, rest ;

		x = opp->x - p->x ;
		z = opp->z - p->z ;
		ang = p->ang + 0x4000 ;
		x += fsca_sin( ang ) * 0.7F ;
		z += fsca_cos( ang ) * 0.7F ;
		rest = 17.0F - ( Float )move_frame[pl] ;
		x /= rest ;
		z /= rest ;
		p->x += x ;
		p->z += z ;
	}
}

/* a push of len back from ang, none for a player that goes through the walls */
void push_vec_get( VECTOR *v, Sint32 pl, Sint32 ang, Float len )
{
	if( 0.0F < len && wall_free_ck( pl ) != 1 ) {
		v->x = -( fsca_sin( ang ) * len ) ;
		v->y = 0.0F ;
		v->z = -( fsca_cos( ang ) * len ) ;
	} else {
		v->x = 0.0F ;
		v->y = 0.0F ;
		v->z = 0.0F ;
	}
}

/* how steeply, and how fast, reaction move throws the player up; FLY_NONE when it doesn't */
Uint8 fly_get( Sint32 *ang, Float *speed, Sint32 pl, Uint16 move )
{
	Uint8 no = react_fly_get( pl, move ) ;

	if( no != FLY_NONE ) {
		*ang = fly_data[no].ang ;
		*speed = fly_data[no].spd ;
	}
	return no ;
}

/* the way the player's body has moved (not used) */
Sint32 body_ang_get( Sint32 pl )
{
	Float x = body_pos[pl][0].x - body_pos[pl][1].x ;
	Float z = body_pos[pl][0].z - body_pos[pl][1].z ;

	return fatan2( -z, x ) ;
}

/* a jump's length in frames, 0 when the player is in none */
Sint32 jump_time_get( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Sint32 ret = 0 ;

	if( p->act == ACT_JUMP ) ret = jump_data[p->jump_kind][p->jump_way].time + 2 ;
	return ret ;
}

/* where on the screen a place is, from its middle */
void screen_pos_get( VECTOR *scr, VECTOR *pos )
{
	VECTOR v ;
	PUSH_XZ p ;

	nlPushMatrix( NULL ) ;
	mtx_load_d( &view_mtx ) ;
	vec_calc( pos, &v ) ;
	nlUnitMatrix() ;
	nlMakeModelProjectMatrix( 640.0F, 480.0F ) ;
	nlProjectScreen( &v, &p ) ;
	nlPopMatrix( 1 ) ;
	scr->x = p.x ;
	scr->y = p.z ;
	scr->z = 0.0F ;
	scr->x -= 320.0F ;
	scr->y -= 240.0F ;
}

/* a player that walks off to change with its partner goes as much faster as it needs to be off the
   screen by the end of its walk */
void tag_move_fit( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Float max, rest, len, d ;
	Sint32 ang ;
	VECTOR scr, pos, scr2 ;

	if( p->move == MOVE_TAG_CHANGE ) {
		max = 35.0F ;
		/* how far it goes: two of the shared motions have their own */
		if( p->motion == 0x2227 ) len = 1.3F ;
		else if( p->motion == 0x2228 ) len = 1.5F ;
		else len = 1.4F ;
	} else {
		max = 15.0F ;
		len = 1.1F ;
	}
	rest = max - ( Float )move_frame[pl] + 1.0F ;
	if( rest > 0.0F ) d = rest * len / max + -0.8F ;
	else {
		rest = 1.0F ;
		d = 0.0F ;
	}
	ang = p->ang + 0x4000 ;
	if( p->move == MOVE_TAG_CHANGE ) ang += 0x8000 ;
	pos.x = p->x ;
	pos.y = p->y ;
	pos.z = p->z ;
	pos.x += fsca_sin( ang ) * d ;
	pos.z += fsca_cos( ang ) * d ;
	screen_pos_get( &scr, &pos ) ;
	if( _builtin_fabsf( scr.x ) < 320.0F ) {
		pos.x = p->x ;
		pos.y = p->y ;
		pos.z = p->z ;
		screen_pos_get( &scr2, &pos ) ;
		if( scr.x != scr2.x ) {
			d = _builtin_fabsf( d / ( scr.x - scr2.x ) ) ;
			d = ( 320.0F - _builtin_fabsf( scr.x ) ) * d / rest ;
		} else d = 0.0F ;
		p->x += fsca_sin( ang ) * d ;
		p->z += fsca_cos( ang ) * d ;
	}
}

void tag_move_main( void )
{
	Sint32 i ;

	for( i = 0 ; i < PL_MAX ; i ++ ) {
		PL_INFO *p = &pl_info[i] ;

		if( p->act == ACT_OTHER && ( p->move == MOVE_TAG_CHANGE || p->move == MOVE_TAG_CHANGE2 ) ) tag_move_fit( i ) ;
	}
}
