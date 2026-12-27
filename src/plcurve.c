/* The curves a motion's places run along, from key to key: set at the frame the motion starts at, taken on a
   frame at a time, and held at their ends. */

#include "types.h"
#include "joint.h"
#include "motion.h"

#pragma inline( curve_to_set, curve_len_set )
#pragma inline( curve_get )
#pragma inline( key_next )

/* where a curve is */
static Float curve_get( CURVE *c )
{
	Float t = c->time ;

	return ( ( c->a * t + c->b ) * t + c->slope ) * t + c->from ;
}

/* the key after one; the last has none */
static CURVE_KEY *key_next( CURVE_KEY *key )
{
	if( key->value & KEY_LEN ) key++ ;
	return key ;
}

/* where the waist is at a frame of the motion: x and z of it */
void waist_ofs_get( Sint32 pl, Sint32 frame )
{
	CURVE *c ;
	CURVE_KEY *key ;
	Sint32 n ;
	Sint32 i ;
	Float f ;

	frame-- ;
	for( i = 0 ; i <= 2 ; i += 2 ) {
		key = curve_key[pl][CURVE_WAIST][i] ;
		c = &curve[pl][CURVE_WAIST][i] ;
		n = frame ;
		curve_len_set( c, key ) ;
		while( c->len < n ) {
			n -= c->len ;
			key = key_next( key ) ;
			curve_len_set( c, key ) ;
			if( c->len == 0 ) {
				n = 1 ;
				break ;
			}
		}
		c->time = n - 1 ;
		curve_set( c, key ) ;
		f = curve_get( c ) ;
		( &waist_ofs[pl].x )[i] = f ;
	}
}

/* sets the curves at the frame the motion starts at */
void curve_start( Sint32 pl )
{
	CURVE *c ;
	CURVE_KEY *key ;
	Sint32 n ;
	Sint32 i, j ;

	c = curve[pl][0] ;
	for( i = 0 ; i < CURVE_MAX ; i++ ) {
		for( j = 0 ; j < 3 ; c++, j++ ) {
			key = curve_key[pl][i][j] ;
			c->last = 0 ;
			curve_len_set( c, key ) ;
			n = mot_top[pl] ;
			while( c->len < n ) {
				n = n - c->len ;
				key = key_next( key ) ;
				curve_key[pl][i][j] = key ;
				curve_len_set( c, key ) ;
				if( c->len == 0 ) {
					c->time = 0 ;
					c->slope = c->slope_to = c->a = c->b = 0.0F ;
					curve_to_set( c, key ) ;
					c->from = c->to ;
					c->last = 1 ;
					goto next ;
				}
			}
			c->time = n - 1 ;
			curve_set( c, key ) ;
next: ;
		}
	}
}

/* lets the time run on with the curves held at their ends. 1 when a frame has gone by */
Sint32 curve_hold_ck( Sint32 pl )
{
	CURVE *c ;
	Sint32 n ;
	Sint32 i ;

	mot_time[pl] += mot_speed[pl] * pl_info[pl].speed ;
	n = mot_time[pl] + 0.5F ;
	if( mot_count[pl] < n ) {
		c = curve[pl][0] ;
		for( i = 0 ; i < CURVE_MAX * 3 ; c++, i++ ) {
			c->slope = c->slope_to = c->a = c->b = 0.0F ;
			c->from = c->to ;
		}
		mot_held[pl] = MOT_HELD ;
		mot_frame[pl]++ ;
		if( mot_wait[pl] == mot_frame[pl] ) mot_waited[pl] = 1 ;
		return 1 ;
	}
	return 0 ;
}

/* takes the curves on to the next keys, a frame further first if on is set. 1 at the motion's end */
Sint32 curve_step( Sint32 pl, Sint32 on )
{
	CURVE *c ;
	CURVE_KEY *key ;
	Sint32 i, j ;

	c = &curve[pl][CURVE_WAIST][0] ;
	if( on != 0 && c->last != 0 && c->time == c->len - 1 ) return 1 ;
	c = curve[pl][0] ;
	for( i = 0 ; i < CURVE_MAX ; i++ ) {
		if( on != 0 ) {
			c[0].time++ ;
			c[1].time++ ;
			c[2].time++ ;
		}
		for( j = 0 ; j < 3 ; c++, j++ ) {
			if( c->time == c->len ) {
				c->time = 0 ;
				key = key_next( curve_key[pl][i][j] ) ;
				curve_key[pl][i][j] = key ;
				curve_next( c, key ) ;
			}
		}
	}
	return 0 ;
}

/* starts a curve at a key */
void curve_next( CURVE *c, CURVE_KEY *key )
{
	Uint32 v ;
	Float d ;
	Float t ;

	v = key->value ;
	c->from = KEY_VALUE( v ) ;
	c->len = ( v & KEY_LEN ) >> KEY_LEN_SHIFT ;
	if( ( v & KEY_LEN ) == 0 ) {
		c->slope_to = c->slope = 0.0F ;
		c->to = c->from ;
		c->a = c->b = 0.0F ;
	} else {
		c->slope = key->slope ;
		c->slope_to = key->slope_to ;
		curve_to_set( c, key + 1 ) ;
		d = c->to - c->from ;
		t = c->len ;
		c->a = -2.0F * d / ( t * t * t ) + ( c->slope_to + c->slope * 1.0F ) / ( t * t ) ;
		c->b = +3.0F * d / ( t * t ) - ( c->slope_to + c->slope * 2.0F ) / t ;
	}
}

/* sets a curve from a key, its time and length being set */
void curve_set( CURVE *c, CURVE_KEY *key )
{
	Uint32 v ;
	Float d ;
	Float t ;

	v = key->value ;
	c->from = KEY_VALUE( v ) ;
	if( ( v & KEY_LEN ) == 0 ) {
		c->slope_to = c->slope = 0.0F ;
		c->to = c->from ;
		c->a = c->b = 0.0F ;
		c->last = 1 ;
	} else {
		c->slope = key->slope ;
		c->slope_to = key->slope_to ;
		key++ ;
		curve_to_set( c, key ) ;
		d = c->to - c->from ;
		t = c->len ;
		c->a = -2.0F * d / ( t * t * t ) + ( c->slope_to + c->slope * 1.0F ) / ( t * t ) ;
		c->b = +3.0F * d / ( t * t ) - ( c->slope_to + c->slope * 2.0F ) / t ;
	}
}

/* the value a curve goes to */
void curve_to_set( CURVE *c, CURVE_KEY *key )
{
	Uint32 v = key->value ;

	if( ( v & KEY_LEN ) == 0 ) c->last = 1 ;
	c->to = KEY_VALUE( v ) ;
}

/* the frames to the next key */
void curve_len_set( CURVE *c, CURVE_KEY *key )
{
	c->len = ( key->value & KEY_LEN ) >> KEY_LEN_SHIFT ;
}
