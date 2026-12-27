/* Angles: 0x10000 is the whole turn. */
#ifndef ANGLE_H
#define ANGLE_H

#define DEG( d )		( ( d ) * 65536 / 360 )						/* degrees as an angle, in integers */
#define DEG_F( d )		( ( d ) * ( 65536.0F / 360.0F ) )			/* and as a Float */
#define ANG_DEG( a )	( ( a ) * ( 360.0F / 65536.0F ) )			/* an angle as degrees */

#define ANG_SIGN( a )	( ( ( ( a ) + 0x8000 ) & 0xFFFF ) - 0x8000 )	/* an angle as -0x8000 to 0x7FFF */
#define ANG_SIGN_SHIFT( a )	( ( ( a ) << 16 & -0x10000 ) >> 16 )	/* the same by shifts */
#define ANG_SIGN_SET( a ) \
	a += 0x8000 ; \
	a &= 0xFFFF ; \
	a -= 0x8000													/* and of a variable, in place */
#define ANG_LEN( a )	( ( a ) > 0x8000 ? 0x10000 - ( a ) : ( a ) )	/* how far it turns, either way; of 0 to 0xFFFF */

#endif
