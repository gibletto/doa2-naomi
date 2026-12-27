/* The hit test: the parts of a body an attack is made with against the other's parts that can be hit. Which of
   two attacks wins, and what a hit does, is plmain.c's. */

#include "types.h"
#include "gamenow.h"
#include "player.h"
#include "matrix.h"
#include "plbody.h"
#include "model.h"
#include "plhit.h"
#include "plwork.h"

Sint8 *part_bone[PL_MAX] ;
Uint8 unk_0C259374[4] ;
Float hit_pos[3] ;
VECTOR hit_place[PL_MAX] ;

#define ABS( x )	( ( x ) < 0.0F ? -( x ) : ( x ) )

#pragma inline( hit_height_set )

extern Sint8 bone_swap[] ;		/* a bone's other side; plbody.c has it unsigned */

/* each part's bone, for a pose that isn't turned over */
Sint8 bone_same[BODY_PART_MAX] = {
	0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15
} ;

/* the hits of both players' attacks */
Sint32 pl_hit_main( void )
{
	Sint32 i ;

	if( !game_hold ) {
		if( move_foot[0] == -1 ) part_bone[0] = bone_swap ;
		else part_bone[0] = bone_same ;
		if( move_foot[1] == -1 ) part_bone[1] = bone_swap ;
		else part_bone[1] = bone_same ;
		pl_info[0].att_hit = 0 ;
		pl_info[1].att_hit = 0 ;
		for( i = 0 ; i < PL_MAX ; i++ ) {
			if( pl_info[i].part == PT_HIT ) {
				if( att_hit_done[i] == 0 ) pl_hit_ck( i ) ;
			}
		}
	}
	return 0 ;
}

/* pl's attack against the other: the first of its parts that reaches one of the other's connects */
Sint32 pl_hit_ck( Sint32 pl )
{
	Sint32 hit = 0 ;
	Sint32 opl = pl ^ 1 ;
	Sint32 i, j ;
	Sint32 att, body ;

	for( i = 0 ; i < ATT_PART_MAX ; i++ ) {
		att = att_part[pl][part_bone[pl][i]].type ;
		if( att ) {
			for( j = 0 ; j < BODY_PART_MAX ; j++ ) {
				body = body_part[opl][part_bone[opl][j]].type ;
				if( body ) {
					if( att == PART_BALL ) {
						if( body == PART_CAPSULE ) {
							hit = capsule_ball_ck( &body_capsule[opl][j], body_capsule_r[opl][j], &att_ball[pl][i], att_ball_r[pl][i] ) ;
						}
						else if( body == PART_BALL ) {
							hit = ball_ball_ck( &att_ball[pl][i], att_ball_r[pl][i], &body_ball[opl][j], body_ball_r[opl][j] ) ;
						}
					}
					if( hit ) {
						hit_place[pl].x = hit_pos[0] ;
						hit_place[pl].y = hit_pos[1] ;
						hit_place[pl].z = hit_pos[2] ;
					}
				}
				if( hit ) {
					hit_att_part[pl] = i ;
					hit_body_part[opl] = j ;
					hit_height_set( opl, j ) ;
					pl_info[pl].att_hit = 1 ;
					if( pl_info[pl].act != ACT_HOLD ) att_hit_done[pl] = 1 ;
					return 0 ;
				}
			}
		}
	}
	return 0 ;
}

/* how high the part that was hit is */
void hit_height_set( Sint32 pl, Sint32 part )
{
	if( part == BONE_HEAD ) pl_info[pl].hit_height = HIT_HIGH ;
	else if( part == BONE_FOOT || part == BONE_SHIN || part == BONE_FOOT2 || part == BONE_SHIN2 ) pl_info[pl].hit_height = HIT_BOTTOM ;
	else pl_info[pl].hit_height = HIT_MIDDLE ;
}

/* do two balls touch? */
Sint32 ball_ball_ck( VECTOR *a, Float ar, VECTOR *b, Float br )
{
	Float x = b->x - a->x ;
	Float y = b->y - a->y ;
	Float z = b->z - a->z ;
	Float r = ar + br ;
	Float d ;

	if( ABS( y ) > r ) return 0 ;
	if( ABS( x ) > r ) return 0 ;
	if( ABS( z ) > r ) return 0 ;
	d = x * x + y * y + z * z ;
	if( d <= r * r ) return 1 ;
	return 0 ;
}

/* does a ball touch one drawn from a place to another? One whose centre lies past either end never does, though the
   shape is round there */
Sint32 capsule_ball_ck( CAPSULE *a, Float ar, register VECTOR *b, Float br )
{
	VECTOR way, to, d ;
	register Float t ;
	Float r, len ;
	VECTOR *p = &a->to ;

	way.x = p->x - a->from.x ;
	way.y = p->y - a->from.y ;
	way.z = p->z - a->from.z ;
	to.x = b->x - a->from.x ;
	to.y = b->y - a->from.y ;
	to.z = b->z - a->from.z ;
	r = ar ;
	r += br ;
	t = way.x * to.x + way.y * to.y + way.z * to.z ;
	if( t > 0.0F ) {
		len = way.x * way.x + way.y * way.y + way.z * way.z ;
		if( t < len ) {
			t /= len ;
			way.x = t * way.x ;
			way.y = t * way.y ;
			way.z = t * way.z ;
			d.x = to.x - way.x ;
			d.y = to.y - way.y ;
			d.z = to.z - way.z ;
			if( d.x * d.x + d.y * d.y + d.z * d.z <= r * r ) return 1 ;
		}
	}
	return 0 ;
}

/* do the parts of one's bones touch the other's last two shapes to push with? Nothing calls it: the
   game uses body_touch_ck */
Sint32 bone_touch_ck( void )
{
	Sint32 hit = 0 ;
	Sint32 i, j ;

	for( i = 0 ; i < ATT_PART_MAX ; i++ ) {
		if( bone_part[1][part_bone[1][i]].type ) {
			for( j = 2 ; j < TOUCH_PART_MAX ; j++ ) {
				if( touch_part[0][j].type == PART_CAPSULE ) {
					hit = capsule_ball_ck( &touch_capsule[0][j], touch_capsule_r[0][j], &bone_ball[1][i], bone_ball_r[1][i] ) ;
				}
				else if( touch_part[0][j].type == PART_BALL ) {
					hit = ball_ball_ck( &bone_ball[1][i], bone_ball_r[1][i], &touch_ball[0][j], touch_ball_r[0][j] ) ;
				}
				if( hit ) {
					pl_info[0].touch = 1 ;
					pl_info[1].touch = 1 ;
					return hit ;
				}
			}
		}
	}
	for( i = 0 ; i < ATT_PART_MAX ; i++ ) {
		if( bone_part[0][part_bone[0][i]].type ) {
			for( j = 2 ; j < TOUCH_PART_MAX ; j++ ) {
				if( touch_part[1][j].type == PART_CAPSULE ) {
					hit = capsule_ball_ck( &touch_capsule[1][j], touch_capsule_r[1][j], &bone_ball[0][i], bone_ball_r[0][i] ) ;
				}
				else if( touch_part[1][j].type == PART_BALL ) {
					hit = ball_ball_ck( &bone_ball[0][i], bone_ball_r[0][i], &touch_ball[1][j], touch_ball_r[1][j] ) ;
				}
				if( hit ) {
					pl_info[0].touch = 1 ;
					pl_info[1].touch = 1 ;
					return hit ;
				}
			}
		}
	}
	return hit ;
}
