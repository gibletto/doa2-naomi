/* The staff roll of the ending: a list of steps says what goes where, and the sprites are
   cut from the ending's textures. Japan's board has its own, and the others share one. */
#include "staff.h"
#include "hud.h"
#include "types.h"
#include "sega.h"
#include "system.h"
#include "chr_id.h"
#include "judge.h"
#include "nlspr.h"
#include "plwork.h"

#define SCREEN_H		480.0f
#define STAFF_SPR_H		32.0f		/* the tallest sprite */

/* the roll goes by, and ROLL_REST dots more, in so many frames */
#define ROLL_TIME			4230.0f
#define ROLL_TIME_KASUMI	4110.0f		/* and in Kasumi's ending */
#define ROLL_REST			272.0f

typedef struct STAFF_SPR {
	Sint32	tex;			/* 00 */
	Float	u, v;			/* 04: its place in the texture */
	Float	u_w, v_h;		/* 0c */
	Float	w, h;			/* 14: its size on the screen, not used */
} STAFF_SPR;

/* a piece by its dots in a texture of 512 */
#define STAFF_SPR( tex, x, y, x_w, y_h, w, h )	\
	{ tex, ( x ) / 512.0f, ( y ) / 512.0f, ( x_w ) / 512.0f, ( y_h ) / 512.0f, w, h }

/* the steps of the roll: 0 ends it */
#define STEP_X			1
#define STEP_PUT		2
#define STEP_DOWN		3
#define AT_X( x )		( STEP_X << 24 | ( x ) )
#define PUT( no )		( STEP_PUT << 24 | ( no ) )
#define DOWN( h )		( STEP_DOWN << 24 | ( h ) )
#define STEP_KIND( s )	( ( s ) >> 24 & 0x7F )
#define STEP_VAL( s )	( ( s ) & 0xFFFFFF )

/* Japan's roll: the pieces of its textures */
static STAFF_SPR staff_spr[] = {
	STAFF_SPR( 4, 0, 0, 120, 30, 120, 30 ),
	STAFF_SPR( 4, 0, 30, 180, 30, 180, 30 ),
	STAFF_SPR( 4, 0, 60, 210, 30, 210, 30 ),
	STAFF_SPR( 4, 0, 90, 240, 30, 240, 30 ),
	STAFF_SPR( 4, 0, 120, 150, 30, 150, 30 ),
	STAFF_SPR( 4, 0, 360, 210, 30, 210, 30 ),
	STAFF_SPR( 4, 0, 150, 210, 30, 210, 30 ),
	STAFF_SPR( 4, 240, 150, 150, 30, 150, 30 ),
	STAFF_SPR( 4, 240, 180, 210, 30, 210, 30 ),
	STAFF_SPR( 4, 0, 180, 150, 30, 150, 30 ),
	STAFF_SPR( 4, 0, 210, 90, 30, 90, 30 ),
	STAFF_SPR( 4, 0, 240, 150, 30, 150, 30 ),
	STAFF_SPR( 4, 0, 270, 150, 30, 150, 30 ),
	STAFF_SPR( 4, 0, 300, 60, 30, 60, 30 ),
	STAFF_SPR( 4, 0, 330, 180, 30, 180, 30 ),
	STAFF_SPR( 4, 0, 360, 210, 30, 210, 30 ),
	STAFF_SPR( 4, 0, 390, 210, 30, 210, 30 ),
	STAFF_SPR( 4, 0, 420, 210, 30, 210, 30 ),
	STAFF_SPR( 4, 0, 450, 150, 30, 150, 30 ),
	STAFF_SPR( 4, 0, 210, 90, 30, 90, 30 ),
	STAFF_SPR( 4, 240, 0, 180, 30, 180, 30 ),
	STAFF_SPR( 4, 240, 30, 150, 30, 150, 30 ),
	STAFF_SPR( 4, 240, 60, 60, 30, 60, 30 ),
	STAFF_SPR( 4, 240, 90, 180, 30, 180, 30 ),
	STAFF_SPR( 4, 240, 210, 150, 30, 150, 30 ),
	STAFF_SPR( 4, 210, 240, 300, 30, 300, 30 ),
	STAFF_SPR( 4, 240, 120, 180, 30, 180, 30 ),
	STAFF_SPR( 4, 0, 480, 450, 30, 450, 30 ),
	STAFF_SPR( 5, 0, 0, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 0, 30, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 0, 60, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 0, 90, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 0, 120, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 0, 150, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 0, 180, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 0, 210, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 0, 240, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 0, 270, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 0, 300, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 0, 330, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 0, 360, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 0, 390, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 0, 420, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 0, 450, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 0, 480, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 120, 0, 120, 30, 120, 30 ),
	STAFF_SPR( 6, 240, 300, 240, 30, 120, 30 ),
	STAFF_SPR( 5, 120, 30, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 120, 60, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 120, 90, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 120, 120, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 120, 150, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 120, 180, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 120, 210, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 120, 240, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 120, 270, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 120, 300, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 120, 330, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 120, 360, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 120, 390, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 120, 420, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 120, 450, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 120, 480, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 240, 0, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 240, 30, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 240, 60, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 240, 90, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 240, 120, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 240, 150, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 240, 180, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 240, 210, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 240, 240, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 240, 270, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 240, 300, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 240, 330, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 240, 360, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 240, 390, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 240, 420, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 240, 450, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 240, 480, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 360, 0, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 360, 30, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 360, 60, 120, 30, 120, 30 ),
	STAFF_SPR( 6, 240, 330, 240, 30, 120, 30 ),
	STAFF_SPR( 5, 360, 90, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 360, 120, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 360, 150, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 360, 180, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 360, 210, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 360, 240, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 360, 270, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 360, 300, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 360, 330, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 360, 360, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 360, 390, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 360, 420, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 360, 450, 120, 30, 120, 30 ),
	STAFF_SPR( 5, 360, 480, 120, 30, 120, 30 ),
	STAFF_SPR( 6, 0, 0, 240, 30, 120, 30 ),
	STAFF_SPR( 6, 0, 30, 240, 30, 120, 30 ),
	STAFF_SPR( 6, 0, 60, 240, 30, 120, 30 ),
	STAFF_SPR( 6, 0, 90, 240, 30, 120, 30 ),
	STAFF_SPR( 6, 0, 120, 240, 30, 120, 30 ),
	STAFF_SPR( 6, 0, 150, 240, 30, 120, 30 ),
	STAFF_SPR( 6, 0, 180, 240, 30, 120, 30 ),
	STAFF_SPR( 6, 0, 210, 240, 30, 120, 30 ),
	STAFF_SPR( 6, 0, 240, 240, 30, 120, 30 ),
	STAFF_SPR( 6, 0, 270, 240, 30, 120, 30 ),
	STAFF_SPR( 6, 0, 300, 240, 30, 120, 30 ),
	STAFF_SPR( 6, 0, 330, 240, 30, 120, 30 ),
	STAFF_SPR( 6, 0, 360, 240, 30, 120, 30 ),
	STAFF_SPR( 6, 0, 390, 240, 30, 120, 30 ),
	STAFF_SPR( 6, 0, 60, 240, 30, 120, 30 ),
	STAFF_SPR( 6, 0, 420, 300, 30, 150, 30 ),
	STAFF_SPR( 6, 240, 0, 240, 30, 120, 30 ),
	STAFF_SPR( 6, 240, 30, 240, 30, 120, 30 ),
	STAFF_SPR( 6, 240, 60, 240, 30, 120, 30 ),
	STAFF_SPR( 6, 0, 450, 480, 30, 240, 30 ),
	STAFF_SPR( 6, 240, 90, 240, 30, 120, 30 ),
	STAFF_SPR( 6, 240, 120, 240, 30, 120, 30 ),
	STAFF_SPR( 6, 240, 150, 240, 30, 120, 30 ),
	STAFF_SPR( 6, 0, 480, 360, 30, 180, 30 ),
	STAFF_SPR( 6, 240, 180, 240, 30, 120, 30 ),
	STAFF_SPR( 6, 240, 210, 240, 30, 120, 30 ),
	STAFF_SPR( 6, 240, 240, 240, 30, 120, 30 ),
	STAFF_SPR( 6, 240, 270, 240, 30, 120, 30 ),
	STAFF_SPR( 6, 240, 360, 240, 30, 120, 30 ),
	STAFF_SPR( 4, 240, 270, 90, 30, 90, 30 ),
	STAFF_SPR( 4, 240, 300, 120, 30, 120, 30 ),
	STAFF_SPR( 4, 240, 330, 150, 30, 150, 30 ),
	STAFF_SPR( 4, 240, 360, 120, 30, 120, 30 ),
	STAFF_SPR( 256, 0, 0, 480, 60, 120, 30 ),
	STAFF_SPR( 256, 0, 60, 480, 60, 120, 30 ),
	STAFF_SPR( 256, 0, 120, 480, 60, 120, 30 ),
	STAFF_SPR( 256, 0, 180, 480, 60, 120, 30 ),
	STAFF_SPR( 256, 0, 240, 480, 60, 120, 30 ),
	STAFF_SPR( 256, 0, 300, 480, 60, 120, 30 ),
	STAFF_SPR( 256, 0, 360, 480, 60, 120, 30 ),
	STAFF_SPR( 259, 0, 0, 512, 512, 64, 16 ),
};

/* the others' */
static STAFF_SPR staff_spr2[] = {
	STAFF_SPR( 0, 0, 0, 196, 28, 196, 28 ),
	STAFF_SPR( 0, 0, 28, 140, 28, 140, 28 ),
	STAFF_SPR( 0, 0, 56, 168, 28, 168, 28 ),
	STAFF_SPR( 0, 0, 84, 224, 28, 224, 28 ),
	STAFF_SPR( 0, 0, 112, 168, 28, 168, 28 ),
	STAFF_SPR( 0, 0, 140, 196, 28, 196, 28 ),
	STAFF_SPR( 0, 0, 168, 224, 28, 224, 28 ),
	STAFF_SPR( 0, 224, 140, 224, 28, 224, 28 ),
	STAFF_SPR( 0, 224, 168, 168, 28, 168, 28 ),
	STAFF_SPR( 0, 0, 196, 196, 28, 196, 28 ),
	STAFF_SPR( 0, 0, 224, 168, 28, 168, 28 ),
	STAFF_SPR( 0, 0, 252, 112, 28, 112, 28 ),
	STAFF_SPR( 0, 0, 280, 140, 28, 140, 28 ),
	STAFF_SPR( 0, 0, 308, 84, 28, 84, 28 ),
	STAFF_SPR( 0, 0, 336, 168, 28, 168, 28 ),
	STAFF_SPR( 0, 0, 364, 196, 28, 196, 28 ),
	STAFF_SPR( 0, 0, 392, 140, 28, 140, 28 ),
	STAFF_SPR( 0, 0, 420, 140, 28, 140, 28 ),
	STAFF_SPR( 0, 0, 448, 140, 28, 140, 28 ),
	STAFF_SPR( 0, 0, 224, 168, 28, 168, 28 ),
	STAFF_SPR( 0, 224, 0, 224, 28, 224, 28 ),
	STAFF_SPR( 0, 224, 28, 140, 28, 140, 28 ),
	STAFF_SPR( 0, 224, 56, 112, 28, 112, 28 ),
	STAFF_SPR( 0, 224, 84, 140, 28, 140, 28 ),
	STAFF_SPR( 0, 224, 196, 84, 28, 84, 28 ),
	STAFF_SPR( 257, 0, 448, 392, 56, 196, 28 ),
	STAFF_SPR( 0, 224, 112, 140, 28, 140, 28 ),
	STAFF_SPR( 0, 0, 476, 448, 28, 448, 28 ),
	STAFF_SPR( 1, 0, 0, 196, 28, 196, 28 ),
	STAFF_SPR( 1, 0, 28, 168, 28, 168, 28 ),
	STAFF_SPR( 1, 0, 56, 168, 28, 168, 28 ),
	STAFF_SPR( 1, 0, 84, 168, 28, 168, 28 ),
	STAFF_SPR( 1, 0, 112, 168, 28, 168, 28 ),
	STAFF_SPR( 1, 0, 140, 168, 28, 168, 28 ),
	STAFF_SPR( 1, 0, 224, 196, 28, 196, 28 ),
	STAFF_SPR( 1, 0, 168, 140, 28, 140, 28 ),
	STAFF_SPR( 1, 0, 280, 168, 28, 168, 28 ),
	STAFF_SPR( 1, 0, 308, 140, 28, 140, 28 ),
	STAFF_SPR( 1, 0, 336, 140, 28, 140, 28 ),
	STAFF_SPR( 1, 0, 364, 196, 28, 196, 28 ),
	STAFF_SPR( 1, 0, 392, 196, 28, 196, 28 ),
	STAFF_SPR( 1, 0, 420, 140, 28, 140, 28 ),
	STAFF_SPR( 1, 0, 448, 196, 28, 196, 28 ),
	STAFF_SPR( 1, 0, 476, 168, 28, 168, 28 ),
	STAFF_SPR( 1, 224, 0, 196, 28, 196, 28 ),
	STAFF_SPR( 1, 224, 28, 140, 28, 140, 28 ),
	STAFF_SPR( 1, 224, 56, 224, 28, 224, 28 ),
	STAFF_SPR( 1, 224, 84, 168, 28, 168, 28 ),
	STAFF_SPR( 1, 224, 112, 168, 28, 168, 28 ),
	STAFF_SPR( 1, 224, 140, 140, 28, 140, 28 ),
	STAFF_SPR( 1, 224, 168, 168, 28, 168, 28 ),
	STAFF_SPR( 1, 0, 196, 140, 28, 140, 28 ),
	STAFF_SPR( 1, 0, 252, 168, 28, 168, 28 ),
	STAFF_SPR( 2, 0, 252, 196, 28, 196, 28 ),
	STAFF_SPR( 2, 0, 280, 140, 28, 140, 28 ),
	STAFF_SPR( 2, 0, 196, 168, 28, 168, 28 ),
	STAFF_SPR( 2, 0, 224, 196, 28, 196, 28 ),
	STAFF_SPR( 1, 224, 224, 168, 28, 168, 28 ),
	STAFF_SPR( 1, 224, 252, 140, 28, 140, 28 ),
	STAFF_SPR( 1, 224, 280, 140, 28, 140, 28 ),
	STAFF_SPR( 1, 224, 308, 168, 28, 168, 28 ),
	STAFF_SPR( 1, 224, 336, 112, 28, 112, 28 ),
	STAFF_SPR( 1, 224, 364, 196, 28, 196, 28 ),
	STAFF_SPR( 1, 224, 392, 140, 28, 140, 28 ),
	STAFF_SPR( 1, 224, 420, 168, 28, 168, 28 ),
	STAFF_SPR( 1, 224, 448, 196, 28, 196, 28 ),
	STAFF_SPR( 1, 224, 476, 168, 28, 168, 28 ),
	STAFF_SPR( 2, 0, 0, 112, 28, 112, 28 ),
	STAFF_SPR( 2, 0, 28, 196, 28, 196, 28 ),
	STAFF_SPR( 2, 0, 56, 168, 28, 168, 28 ),
	STAFF_SPR( 2, 0, 84, 168, 28, 168, 28 ),
	STAFF_SPR( 2, 0, 112, 168, 28, 168, 28 ),
	STAFF_SPR( 2, 0, 140, 168, 28, 168, 28 ),
	STAFF_SPR( 2, 0, 168, 224, 28, 224, 28 ),
	STAFF_SPR( 2, 0, 308, 112, 28, 112, 28 ),
	STAFF_SPR( 2, 0, 336, 140, 28, 140, 28 ),
	STAFF_SPR( 2, 0, 364, 168, 28, 168, 28 ),
	STAFF_SPR( 2, 0, 392, 196, 28, 196, 28 ),
	STAFF_SPR( 2, 0, 420, 196, 28, 196, 28 ),
	STAFF_SPR( 2, 0, 448, 168, 28, 168, 28 ),
	STAFF_SPR( 2, 0, 476, 168, 28, 168, 28 ),
	STAFF_SPR( 2, 224, 0, 168, 28, 168, 28 ),
	STAFF_SPR( 2, 224, 28, 140, 28, 140, 28 ),
	STAFF_SPR( 2, 224, 56, 140, 28, 140, 28 ),
	STAFF_SPR( 2, 364, 56, 112, 28, 112, 28 ),
	STAFF_SPR( 2, 224, 84, 84, 28, 84, 28 ),
	STAFF_SPR( 2, 336, 84, 140, 28, 140, 28 ),
	STAFF_SPR( 2, 224, 112, 84, 28, 84, 28 ),
	STAFF_SPR( 2, 336, 112, 140, 28, 140, 28 ),
	STAFF_SPR( 2, 224, 140, 56, 28, 56, 28 ),
	STAFF_SPR( 2, 336, 140, 28 * 6.2f, 28, 28 * 6.2f, 28 ),
	STAFF_SPR( 2, 224, 168, 84, 28, 84, 28 ),
	STAFF_SPR( 2, 336, 168, 140, 28, 140, 28 ),
	STAFF_SPR( 2, 196, 196, 112, 28, 112, 28 ),
	STAFF_SPR( 2, 308, 196, 196, 28, 196, 28 ),
	STAFF_SPR( 2, 224, 224, 84, 28, 84, 28 ),
	STAFF_SPR( 2, 336, 224, 28 * 6.3f, 28, 28 * 6.3f, 28 ),
	STAFF_SPR( 2, 224, 252, 112, 28, 112, 28 ),
	STAFF_SPR( 2, 364, 252, 140, 28, 140, 28 ),
	STAFF_SPR( 2, 224, 280, 84, 28, 84, 28 ),
	STAFF_SPR( 2, 336, 280, 140, 28, 140, 28 ),
	STAFF_SPR( 2, 224, 308, 84, 28, 84, 28 ),
	STAFF_SPR( 2, 336, 308, 168, 28, 168, 28 ),
	STAFF_SPR( 2, 224, 336, 56, 28, 56, 28 ),
	STAFF_SPR( 2, 336, 336, 140, 28, 140, 28 ),
	STAFF_SPR( 2, 224, 364, 112, 28, 112, 28 ),
	STAFF_SPR( 2, 336, 364, 140, 28, 140, 28 ),
	STAFF_SPR( 2, 224, 392, 56, 28, 56, 28 ),
	STAFF_SPR( 2, 308, 392, 196, 28, 196, 28 ),
	STAFF_SPR( 2, 224, 420, 84, 28, 84, 28 ),
	STAFF_SPR( 2, 336, 420, 140, 28, 140, 28 ),
	STAFF_SPR( 257, 0, 392, 224, 56, 112, 28 ),
	STAFF_SPR( 2, 336, 448, 140, 28, 140, 28 ),
	STAFF_SPR( 2, 168, 476, 168, 28, 168, 28 ),
	STAFF_SPR( 2, 336, 476, 140, 28, 140, 28 ),
	STAFF_SPR( 3, 0, 0, 224, 28, 112, 28 ),
	STAFF_SPR( 3, 0, 28, 280, 28, 140, 28 ),
	STAFF_SPR( 3, 0, 56, 448, 28, 224, 28 ),
	STAFF_SPR( 3, 0, 84, 392, 28, 196, 28 ),
	STAFF_SPR( 3, 0, 112, 392, 28, 196, 28 ),
	STAFF_SPR( 3, 0, 140, 336, 28, 168, 28 ),
	STAFF_SPR( 3, 0, 168, 336, 28, 168, 28 ),
	STAFF_SPR( 3, 0, 196, 392, 28, 196, 28 ),
	STAFF_SPR( 3, 0, 224, 392, 28, 196, 28 ),
	STAFF_SPR( 3, 0, 252, 336, 28, 168, 28 ),
	STAFF_SPR( 3, 0, 280, 280, 28, 140, 28 ),
	STAFF_SPR( 3, 0, 308, 224, 28, 112, 28 ),
	STAFF_SPR( 3, 0, 336, 448, 28, 224, 28 ),
	STAFF_SPR( 3, 0, 364, 280, 28, 140, 28 ),
	STAFF_SPR( 3, 0, 392, 280, 28, 140, 28 ),
	STAFF_SPR( 1, 224, 196, 196, 28, 196, 28 ),
	STAFF_SPR( 257, 0, 0, 224, 56, 112, 28 ),
	STAFF_SPR( 257, 0, 56, 392, 56, 196, 28 ),
	STAFF_SPR( 257, 0, 112, 336, 56, 168, 28 ),
	STAFF_SPR( 257, 0, 168, 336, 56, 168, 28 ),
	STAFF_SPR( 257, 0, 224, 336, 56, 168, 28 ),
	STAFF_SPR( 257, 0, 280, 280, 56, 140, 28 ),
	STAFF_SPR( 257, 0, 336, 392, 56, 196, 28 ),
	STAFF_SPR( 258, 0, 0, 512, 512, 64, 16 ),
};

/* Japan's roll: a line is what lies between two DOWNs */
static Uint32 staff_list[] = {
	AT_X( 59 ), PUT( 0 ), AT_X( 315 ), PUT( 28 ), DOWN( 40 ),
	DOWN( 40 ),
	AT_X( 59 ), PUT( 1 ), AT_X( 315 ), PUT( 29 ), DOWN( 40 ),
	AT_X( 59 ), PUT( 2 ), AT_X( 315 ), PUT( 30 ), AT_X( 453 ), PUT( 31 ), DOWN( 40 ),
	AT_X( 59 ), PUT( 3 ), AT_X( 315 ), PUT( 32 ), DOWN( 40 ),
	AT_X( 59 ), PUT( 4 ), AT_X( 315 ), PUT( 33 ), DOWN( 40 ),
	AT_X( 59 ), PUT( 6 ), AT_X( 315 ), PUT( 35 ), DOWN( 40 ),
	AT_X( 59 ), PUT( 7 ), AT_X( 315 ), PUT( 51 ), DOWN( 40 ),
	AT_X( 59 ), PUT( 5 ), AT_X( 315 ), PUT( 34 ), DOWN( 40 ),
	AT_X( 59 ), PUT( 8 ), AT_X( 315 ), PUT( 52 ), DOWN( 40 ),
	AT_X( 59 ), PUT( 9 ), AT_X( 315 ), PUT( 36 ), DOWN( 40 ),
	AT_X( 59 ), PUT( 10 ), AT_X( 315 ), PUT( 37 ), DOWN( 40 ),
	AT_X( 59 ), PUT( 11 ), AT_X( 315 ), PUT( 38 ), DOWN( 40 ),
	DOWN( 40 ),
	AT_X( 59 ), PUT( 12 ), AT_X( 315 ), PUT( 39 ), AT_X( 453 ), PUT( 40 ), DOWN( 40 ),
	AT_X( 315 ), PUT( 41 ), AT_X( 453 ), PUT( 42 ), DOWN( 40 ),
	AT_X( 315 ), PUT( 43 ), AT_X( 453 ), PUT( 44 ), DOWN( 40 ),
	AT_X( 315 ), PUT( 45 ), AT_X( 453 ), PUT( 46 ), DOWN( 40 ),
	AT_X( 315 ), PUT( 47 ), DOWN( 40 ),
	DOWN( 30 ),
	AT_X( 59 ), PUT( 13 ), AT_X( 315 ), PUT( 48 ), AT_X( 453 ), PUT( 49 ), DOWN( 40 ),
	AT_X( 315 ), PUT( 50 ), AT_X( 453 ), PUT( 130 ), DOWN( 40 ),
	DOWN( 30 ),
	AT_X( 59 ), PUT( 16 ), AT_X( 315 ), PUT( 57 ), AT_X( 453 ), PUT( 58 ), DOWN( 40 ),
	AT_X( 315 ), PUT( 59 ), AT_X( 453 ), PUT( 60 ), DOWN( 40 ),
	AT_X( 315 ), PUT( 61 ), AT_X( 453 ), PUT( 62 ), DOWN( 40 ),
	AT_X( 315 ), PUT( 63 ), AT_X( 453 ), PUT( 64 ), DOWN( 40 ),
	AT_X( 315 ), PUT( 65 ), AT_X( 453 ), PUT( 66 ), DOWN( 40 ),
	AT_X( 315 ), PUT( 67 ), AT_X( 453 ), PUT( 68 ), DOWN( 40 ),
	AT_X( 315 ), PUT( 69 ), AT_X( 453 ), PUT( 70 ), DOWN( 40 ),
	AT_X( 315 ), PUT( 71 ), DOWN( 40 ),
	DOWN( 30 ),
	AT_X( 59 ), PUT( 17 ), AT_X( 315 ), PUT( 72 ), AT_X( 453 ), PUT( 73 ), DOWN( 40 ),
	DOWN( 30 ),
	AT_X( 59 ), PUT( 15 ), AT_X( 315 ), PUT( 55 ), AT_X( 453 ), PUT( 56 ), DOWN( 40 ),
	DOWN( 30 ),
	AT_X( 59 ), PUT( 8 ), AT_X( 315 ), PUT( 53 ), AT_X( 453 ), PUT( 54 ), DOWN( 40 ),
	DOWN( 30 ),
	AT_X( 59 ), PUT( 18 ), AT_X( 315 ), PUT( 74 ), AT_X( 453 ), PUT( 75 ), DOWN( 40 ),
	AT_X( 315 ), PUT( 76 ), AT_X( 453 ), PUT( 77 ), DOWN( 40 ),
	AT_X( 315 ), PUT( 78 ), DOWN( 40 ),
	DOWN( 30 ),
	AT_X( 59 ), PUT( 19 ), AT_X( 315 ), PUT( 79 ), AT_X( 453 ), PUT( 80 ), DOWN( 40 ),
	DOWN( 30 ),
	AT_X( 59 ), PUT( 20 ), AT_X( 315 ), PUT( 81 ), AT_X( 453 ), PUT( 82 ), DOWN( 40 ),
	AT_X( 315 ), PUT( 83 ), DOWN( 40 ),
	DOWN( 30 ),
	AT_X( 59 ), PUT( 22 ), AT_X( 315 ), PUT( 84 ), DOWN( 57 ),
	AT_X( 315 ), PUT( 85 ), AT_X( 479 ), PUT( 86 ), DOWN( 40 ),
	AT_X( 315 ), PUT( 87 ), AT_X( 479 ), PUT( 88 ), DOWN( 40 ),
	AT_X( 315 ), PUT( 89 ), AT_X( 479 ), PUT( 90 ), DOWN( 40 ),
	AT_X( 315 ), PUT( 91 ), AT_X( 479 ), PUT( 92 ), DOWN( 40 ),
	AT_X( 315 ), PUT( 93 ), AT_X( 479 ), PUT( 94 ), DOWN( 40 ),
	AT_X( 315 ), PUT( 95 ), AT_X( 479 ), PUT( 96 ), DOWN( 40 ),
	AT_X( 315 ), PUT( 97 ), AT_X( 479 ), PUT( 98 ), DOWN( 40 ),
	AT_X( 315 ), PUT( 99 ), AT_X( 479 ), PUT( 100 ), DOWN( 40 ),
	AT_X( 315 ), PUT( 101 ), AT_X( 479 ), PUT( 102 ), DOWN( 40 ),
	AT_X( 315 ), PUT( 103 ), AT_X( 479 ), PUT( 104 ), DOWN( 40 ),
	AT_X( 315 ), PUT( 105 ), AT_X( 479 ), PUT( 106 ), DOWN( 40 ),
	AT_X( 315 ), PUT( 107 ), AT_X( 479 ), PUT( 108 ), DOWN( 40 ),
	AT_X( 315 ), PUT( 109 ), AT_X( 479 ), PUT( 110 ), DOWN( 40 ),
	AT_X( 315 ), PUT( 111 ), AT_X( 479 ), PUT( 112 ), DOWN( 40 ),
	AT_X( 315 ), PUT( 113 ), AT_X( 479 ), PUT( 114 ), DOWN( 40 ),
	DOWN( 30 ),
	AT_X( 59 ), PUT( 23 ), AT_X( 315 ), PUT( 115 ), AT_X( 453 ), PUT( 116 ), DOWN( 40 ),
	DOWN( 20 ),
	AT_X( 315 ), PUT( 117 ), DOWN( 40 ),
	AT_X( 347 ), PUT( 118 ), AT_X( 485 ), PUT( 119 ), DOWN( 40 ),
	AT_X( 347 ), PUT( 120 ), DOWN( 40 ),
	DOWN( 30 ),
	AT_X( 59 ), PUT( 131 ), AT_X( 315 ), PUT( 132 ), AT_X( 453 ), PUT( 133 ), DOWN( 40 ),
	AT_X( 315 ), PUT( 134 ), AT_X( 453 ), PUT( 135 ), DOWN( 40 ),
	AT_X( 315 ), PUT( 136 ), DOWN( 40 ),
	DOWN( 30 ),
	AT_X( 59 ), PUT( 26 ), AT_X( 315 ), PUT( 121 ), DOWN( 40 ),
	AT_X( 347 ), PUT( 122 ), AT_X( 485 ), PUT( 123 ), DOWN( 40 ),
	AT_X( 347 ), PUT( 124 ), AT_X( 485 ), PUT( 125 ), DOWN( 40 ),
	AT_X( 347 ), PUT( 126 ), DOWN( 40 ),
	DOWN( 30 ),
	AT_X( 59 ), PUT( 24 ), AT_X( 315 ), PUT( 128 ), DOWN( 40 ),
	DOWN( 30 ),
	AT_X( 59 ), PUT( 137 ), AT_X( 315 ), PUT( 127 ), DOWN( 40 ),
	DOWN( 30 ),
	AT_X( 59 ), PUT( 25 ), DOWN( 40 ),
	AT_X( 315 ), PUT( 129 ), DOWN( 40 ),
	DOWN( 80 ),
	AT_X( 64 ), PUT( 27 ), DOWN( 7 ),
	AT_X( 520 ), PUT( 138 ), DOWN( 393 ),
	0
};

/* the others' */
static Uint32 staff_list2[] = {
	AT_X( 65 ), PUT( 0 ), AT_X( 367 ), PUT( 28 ), DOWN( 28 ),
	DOWN( 28 ),
	AT_X( 65 ), PUT( 1 ), AT_X( 367 ), PUT( 29 ), DOWN( 40 ),
	AT_X( 65 ), PUT( 2 ), AT_X( 367 ), PUT( 30 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 31 ), DOWN( 40 ),
	AT_X( 65 ), PUT( 3 ), AT_X( 367 ), PUT( 32 ), DOWN( 40 ),
	AT_X( 65 ), PUT( 4 ), AT_X( 367 ), PUT( 33 ), DOWN( 40 ),
	AT_X( 65 ), PUT( 6 ), AT_X( 367 ), PUT( 35 ), DOWN( 40 ),
	AT_X( 65 ), PUT( 7 ), AT_X( 367 ), PUT( 51 ), DOWN( 40 ),
	AT_X( 65 ), PUT( 5 ), AT_X( 367 ), PUT( 34 ), DOWN( 40 ),
	AT_X( 65 ), PUT( 8 ), AT_X( 367 ), PUT( 52 ), DOWN( 40 ),
	AT_X( 65 ), PUT( 9 ), AT_X( 367 ), PUT( 36 ), DOWN( 40 ),
	AT_X( 65 ), PUT( 10 ), AT_X( 367 ), PUT( 37 ), DOWN( 40 ),
	AT_X( 65 ), PUT( 11 ), AT_X( 367 ), PUT( 38 ), DOWN( 40 ),
	DOWN( 28 ),
	AT_X( 65 ), PUT( 12 ), AT_X( 367 ), PUT( 39 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 40 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 41 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 42 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 43 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 44 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 45 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 46 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 47 ), DOWN( 28 ),
	DOWN( 28 ),
	AT_X( 65 ), PUT( 13 ), AT_X( 367 ), PUT( 48 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 49 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 50 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 130 ), DOWN( 28 ),
	DOWN( 28 ),
	AT_X( 65 ), PUT( 16 ), AT_X( 367 ), PUT( 57 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 58 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 59 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 60 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 61 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 62 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 63 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 64 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 65 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 66 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 67 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 68 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 69 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 70 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 71 ), DOWN( 28 ),
	DOWN( 28 ),
	AT_X( 65 ), PUT( 17 ), AT_X( 367 ), PUT( 72 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 73 ), DOWN( 28 ),
	DOWN( 28 ),
	AT_X( 65 ), PUT( 15 ), AT_X( 367 ), PUT( 55 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 56 ), DOWN( 28 ),
	DOWN( 28 ),
	AT_X( 65 ), PUT( 8 ), AT_X( 367 ), PUT( 53 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 54 ), DOWN( 28 ),
	DOWN( 28 ),
	AT_X( 65 ), PUT( 18 ), AT_X( 367 ), PUT( 74 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 75 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 76 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 77 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 78 ), DOWN( 28 ),
	DOWN( 28 ),
	AT_X( 65 ), PUT( 19 ), AT_X( 367 ), PUT( 79 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 80 ), DOWN( 28 ),
	DOWN( 28 ),
	AT_X( 65 ), PUT( 20 ), AT_X( 367 ), PUT( 81 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 82 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 83 ), DOWN( 28 ),
	DOWN( 28 ),
	AT_X( 65 ), PUT( 22 ), AT_X( 263 ), PUT( 84 ), DOWN( 40 ),
	AT_X( 263 ), PUT( 85 ), AT_X( 431 ), PUT( 86 ), DOWN( 31 ),
	AT_X( 263 ), PUT( 87 ), AT_X( 431 ), PUT( 88 ), DOWN( 31 ),
	AT_X( 263 ), PUT( 89 ), AT_X( 431 ), PUT( 90 ), DOWN( 31 ),
	AT_X( 263 ), PUT( 91 ), AT_X( 431 ), PUT( 92 ), DOWN( 31 ),
	AT_X( 263 ), PUT( 93 ), AT_X( 431 ), PUT( 94 ), DOWN( 31 ),
	AT_X( 263 ), PUT( 95 ), AT_X( 431 ), PUT( 96 ), DOWN( 31 ),
	AT_X( 263 ), PUT( 97 ), AT_X( 431 ), PUT( 98 ), DOWN( 31 ),
	AT_X( 263 ), PUT( 99 ), AT_X( 431 ), PUT( 100 ), DOWN( 31 ),
	AT_X( 263 ), PUT( 101 ), AT_X( 431 ), PUT( 102 ), DOWN( 31 ),
	AT_X( 263 ), PUT( 103 ), AT_X( 431 ), PUT( 104 ), DOWN( 31 ),
	AT_X( 263 ), PUT( 105 ), AT_X( 431 ), PUT( 106 ), DOWN( 31 ),
	AT_X( 263 ), PUT( 107 ), AT_X( 431 ), PUT( 108 ), DOWN( 31 ),
	AT_X( 263 ), PUT( 109 ), AT_X( 431 ), PUT( 110 ), DOWN( 31 ),
	AT_X( 263 ), PUT( 111 ), AT_X( 431 ), PUT( 112 ), DOWN( 31 ),
	AT_X( 263 ), PUT( 113 ), AT_X( 431 ), PUT( 114 ), DOWN( 31 ),
	DOWN( 28 ),
	AT_X( 65 ), PUT( 23 ), AT_X( 367 ), PUT( 115 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 116 ), DOWN( 28 ),
	DOWN( 14 ),
	AT_X( 367 ), PUT( 117 ), DOWN( 28 ),
	AT_X( 399 ), PUT( 118 ), DOWN( 28 ),
	AT_X( 399 ), PUT( 119 ), DOWN( 28 ),
	AT_X( 399 ), PUT( 120 ), DOWN( 28 ),
	DOWN( 28 ),
	AT_X( 65 ), PUT( 131 ), AT_X( 367 ), PUT( 132 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 133 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 134 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 135 ), DOWN( 28 ),
	AT_X( 367 ), PUT( 136 ), DOWN( 28 ),
	DOWN( 28 ),
	AT_X( 65 ), PUT( 26 ), AT_X( 367 ), PUT( 121 ), DOWN( 28 ),
	AT_X( 399 ), PUT( 122 ), DOWN( 28 ),
	AT_X( 399 ), PUT( 123 ), DOWN( 28 ),
	AT_X( 399 ), PUT( 124 ), DOWN( 28 ),
	AT_X( 399 ), PUT( 125 ), DOWN( 28 ),
	AT_X( 399 ), PUT( 126 ), DOWN( 28 ),
	DOWN( 28 ),
	AT_X( 65 ), PUT( 24 ), AT_X( 367 ), PUT( 128 ), DOWN( 28 ),
	DOWN( 28 ),
	AT_X( 65 ), PUT( 137 ), AT_X( 367 ), PUT( 127 ), DOWN( 28 ),
	DOWN( 28 ),
	AT_X( 65 ), PUT( 25 ), AT_X( 367 ), PUT( 129 ), DOWN( 28 ),
	DOWN( 80 ),
	AT_X( 64 ), PUT( 27 ), DOWN( 5 ),
	AT_X( 506 ), PUT( 138 ), DOWN( 395 ),
	0
};

Float staff_y ;
Float staff_speed ;
Sint32 staff_lang ;
Float staff_alpha ;

/* starts the roll, at the speed that takes all of it past in the ending's time */
void staff_init( void *work )
{
	Uint32 *s ;
	Float h ;

	staff_y = SCREEN_H ;
	staff_lang = backup[0].nation ;
	if( staff_lang == NATION_JAPAN ) s = staff_list ;
	else s = staff_list2 ;
	h = 0.0f ;
	while( *s ) {
		if( STEP_KIND( *s ) == STEP_DOWN ) h += STEP_VAL( *s ) ;
		s ++ ;
	}
	if( pl_info[win_pl].chr == KASUMI ) staff_speed = ( h + ROLL_REST ) * ( 1.0f / ROLL_TIME_KASUMI ) ;
	else staff_speed = ( h + ROLL_REST ) * ( 1.0f / ROLL_TIME ) ;
	staff_alpha = 1.0f ;
}

void staff_draw( void *work )
{
	Uint32 *s ;
	STAFF_SPR *tbl, *q ;
	NLSPR spr ;
	NLSPR *p ;
	Float x, y ;

	PAL_LOAD( PALNO_FADE_WHITE3, pal_fade_white3 ) ;
	PAL_LOAD( PALNO_GLINT2, pal_glint2 ) ;
	spr_ending_init( 0 ) ;
	p = &spr ;
	p->z = 0.105f ;
	p->ang = 0 ;
	p->alpha = staff_alpha ;
	p->trans = NLSPR_TRNSL ;
	p->attr = NLSPR_LEFT_TOP | NLSPR_BILINEAR ;
	if( staff_lang == NATION_JAPAN ) {
		s = staff_list ;
		tbl = staff_spr ;
	}
	else {
		s = staff_list2 ;
		tbl = staff_spr2 ;
	}
	nlSetCommonTextureOffset( 0 ) ;
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	x = 0.0f ;
	y = staff_y ;
	while( *s && y < -STAFF_SPR_H ) {
		if( STEP_KIND( *s ) == STEP_DOWN ) y += STEP_VAL( *s ) ;
		s ++ ;
	}
	while( *s && !( y > SCREEN_H ) ) {
		switch( STEP_KIND( *s ) ) {
		case STEP_X:
			x = STEP_VAL( *s ) ;
			break ;
		case STEP_PUT:
			p->x = x ;
			p->y = y ;
			q = &tbl[STEP_VAL( *s )] ;
			p->tex = q->tex ;
			p->sx = q->u_w ;
			p->sy = q->v_h ;
			p->u0 = q->u ;
			p->u1 = q->u + q->u_w ;
			p->v0 = q->v ;
			p->v1 = q->v + q->v_h ;
			nlSprPut( p ) ;
			break ;
		case STEP_DOWN:
			y += STEP_VAL( *s ) ;
			x = 0.0f ;
			break ;
		}
		s ++ ;
	}
}
