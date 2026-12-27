/* Stage 21: a gallery of a palace in the mountains, open on its long side but for eleven wooden rails
   between red pillars, with the land and the sky beyond them. A fighter thrown at the rails breaks the
   nearest, as in stages 10 and 11. */
#include "types.h"
#include "sega.h"
#include "matrix.h"
#include "gamenow.h"
#include "player.h"
#include "modelobj.h"
#include "sound.h"
#include "stg.h"
#include "puff.h"
#include "system.h"
#include "plsway.h"
#include "camera.h"
#include "plwork.h"
#include "stgnow.h"

#define SKY_MAX		4
#define PIECE_MAX	40
#define CHIP_MAX	50
#define CHIP_KIND	6
#define SMOKE_MAX	5
#define SMOKE_TIME	65
#define DRAW_MAX	123
#define FAR_MAX		4
#define POST_MAX	4
#define STAR_MAX	31
#define PILLAR2_MAX	13			/* those of the far side */
#define PILLAR_MAX	12
#define RAIL_MAX	11
#define RAIL_TIME	180			/* how long a rail stays broken */
#define RAIL_Z		12.76f

/* the models of the stage's file that are drawn by name */
enum {
	OBJ_SIDE1 = 4,				/* shown only in some parts of the stage */
	OBJ_SIDE2,
	OBJ_SIDE3 = 8,
	OBJ_SIDE4,
	OBJ_SIDE5 = 29,
	OBJ_SIDE6 = 33,
	OBJ_SIDE7,
	OBJ_WALL1 = 37,				/* the far side: a low stone wall, */
	OBJ_WALL2,
	OBJ_WALL3,
	OBJ_WALL4,
	OBJ_WALL5,
	OBJ_WALL6,
	OBJ_WALL7,
	OBJ_WALL8,
	OBJ_WALL9,
	OBJ_WALL10,
	OBJ_WALL11,
	OBJ_WALL12,
	OBJ_WALL_CL1 = 53,			/* and the same, seen through */
	OBJ_WALL_CL2,
	OBJ_WALL_CL3,
	OBJ_WALL_CL4,
	OBJ_WALL_CL5,
	OBJ_WALL_CL6,
	OBJ_WALL_CL7,
	OBJ_WALL_CL8,
	OBJ_WALL_CL9,
	OBJ_WALL_CL10,
	OBJ_WALL_CL11,
	OBJ_WALL_CL12,
	OBJ_PILLAR = 82,			/* a pillar, from outside, */
	OBJ_PILLAR_CL,				/* seen through, */
	OBJ_PILLAR1,				/* and from inside, in two parts: its head and foot, */
	OBJ_PILLAR2,				/* and its shaft */
	OBJ_POST,					/* a thin pole */
	OBJ_RAIL,					/* a wooden rail between two pillars */
	OBJ_RAIL_OFF,				/* a broken one: its middle is gone */
	OBJ_STAR2 = 93,
	OBJ_STAR1,
	OBJ_SET_LIT = 106,			/* the first of the gallery, which sets the light for draw_no's */
	OBJ_SIDE8 = 113
} ;

/* sky.kind */
#define SKY_SUNSET	2
#define SKY_NIGHT	3

/* burst_state */
#define BURST_NONE	0
#define BURST_NEW	1			/* a rail breaks this frame */
#define BURST_ON	2

typedef struct SKY {
	Sint32	kind;			/* 0x0 */
	Sint32	unk_4;			/* these three are set, not read */
	Sint32	unk_8;			/* 0x8 */
	Float	unk_C;			/* 0xC */
} SKY;

/* the light a sky gives */
typedef struct SKY_LIGHT {
	Float	ambient;		/* 0x00 */
	Float	r, g, b;		/* 0x04 */
	Sint32	rx, ry;			/* 0x10 */
} SKY_LIGHT;

typedef struct STAR {
	VECTOR	pos;			/* 0x00 */
	Float	scale;			/* 0x0C */
	Uint8	kind;			/* 0x10 */
} STAR;

/* the rails in a frame, for the replay */
typedef struct REC {
	Uint16	time;			/* 0x0 */
	Uint8	rail[RAIL_MAX];	/* 0x2: 1, whole */
	Uint8	scene;			/* 0xD: stg_part_now */
	Uint8	who;			/* 0xE: the player thrown at one, 1 or 2 */
} REC;

/* a piece of a rail, one model each */
typedef struct PIECE {
	VECTOR	pos;			/* 0x00 */
	VECTOR	v;				/* 0x0C */
	Sint32	rx, ry;			/* 0x18 */
	Sint32	rx_add, ry_add;	/* 0x20 */
	Uint16	time;			/* 0x28: frames it still moves */
} PIECE;

typedef struct CHIP {
	VECTOR	pos;			/* 0x00 */
	VECTOR	v;				/* 0x0C */
	Float	scale;			/* 0x18 */
	Sint32	rx, ry;			/* 0x1C */
	Sint32	rx_add, ry_add;	/* 0x24 */
	Uint16	time;			/* 0x2C: frames it still moves */
	Uint16	no;				/* 0x2E */
} CHIP;

typedef struct SMOKE {
	VECTOR	pos;			/* 0x00 */
	VECTOR	v;				/* 0x0C */
	Float	scale;			/* 0x18 */
	Uint16	time;			/* 0x1C: frames left; not shown until SMOKE_TIME */
} SMOKE;


#pragma aligndata8( stg21_mtx )
static MATRIX stg21_mtx ;
static SKY sky ;						/* its kind is only ever set to 0: no sunset, no night and no stars */
static Sint32 **stg21_obj ;
static REC rec[REC_MAX] ;
static REC *rec_now ;					/* the frame a replay shows */
static Uint16 rec_no ;					/* the next to write */
static Uint16 rec_last ;				/* where the replay was a frame before */
static PIECE piece[PIECE_MAX] ;
static CHIP chip[CHIP_MAX] ;
static SMOKE smoke[SMOKE_MAX] ;
static Uint8 rail[RAIL_MAX] ;			/* 1, whole */
static VECTOR burst_pos ;
static Uint8 burst_state ;
static Uint16 burst_time ;				/* until the rails are whole again */
static Uint8 edge_drop_old ;				/* edge_drop_on a frame before */
static Float cam_side ;					/* how far out past the far wall the camera is; below 0, inside */

/* the sky's models */
static Sint32 sky_no[SKY_MAX] = {
	89, 90, 91, 92,
} ;

static Sint32 piece_no[PIECE_MAX] = {
	176, 177, 178, 179, 180, 176, 177, 178, 179, 180,
	176, 177, 178, 179, 180, 176, 177, 178, 179, 180,
	176, 177, 178, 179, 180, 176, 177, 178, 179, 180,
	176, 177, 178, 179, 180, 176, 177, 178, 179, 180,
} ;

static Sint32 chip_no[CHIP_KIND] = {
	181, 182, 183, 184, 185, 186,
} ;

/* the smoke's models, by the frames left */
static Sint32 smoke_no[SMOKE_TIME] = {
	115, 115, 115, 115, 115, 115, 114, 114, 114, 114, 114, 114,
	113, 113, 113, 113, 113, 113, 112, 112, 112, 112, 112, 112,
	111, 111, 111, 111, 111, 111, 110, 110, 110, 110, 110, 109,
	109, 109, 109, 109, 108, 108, 108, 123, 123, 123, 122, 122,
	122, 121, 121, 121, 120, 120, 120, 119, 119, 119, 118, 118,
	118, 117, 117, 117, 116,
} ;

static Sint32 draw_no[DRAW_MAX] = {
	0, 1, 2, 3, 6, 7, 10, 11, 12, 13, 14, 15, 16, 17,
	18, 19, 20, 21, 22, 23, 24, 28, 30, 31, 32, 35, 36, 49,
	50, 51, 52, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79,
	80, 81, 95, 96, 97, 98, 99, 100, 101, 102, 103, 104, 105, 107,
	108, 109, 110, 111, 112, 114, 115, 116, 117, 118, 119, 120, 121, 122,
	123, 124, 125, 126, 127, 128, 129, 130, 131, 132, 133, 134, 135, 136,
	137, 138, 139, 140, 141, 142, 143, 144, 145, 146, 147, 148, 149, 150,
	151, 152, 153, 154, 155, 156, 157, 158, 159, 160, 161, 162, 163, 164,
	165, 166, 167, 168, 169, 170, 171, 172, 173, 174, 175,
} ;

static Sint32 far_no[FAR_MAX] = {
	65, 66, 67, 68,
} ;

static VECTOR post_pos[POST_MAX] = {
	{ -32.044f, -20.686f, 23.612f },
	{ -21.252f, -21.531f, 23.856f },
	{ -10.458f, -22.389f, 24.103f },
	{ 0.336f, -23.229f, 24.35f },
} ;

static VECTOR rail_pos[RAIL_MAX] = {
	{ -24.0f, -16.156f, 12.75f },
	{ -21.0f, -15.856f, 12.75f },
	{ -18.0f, -15.556f, 12.75f },
	{ -15.0f, -15.256f, 12.75f },
	{ -12.0f, -14.956f, 12.75f },
	{ -9.0f, -14.656f, 12.75f },
	{ -6.0f, -14.356f, 12.75f },
	{ -3.0f, -14.056f, 12.75f },
	{ 0.0f, -13.756f, 12.75f },
	{ 3.0f, -13.456f, 12.75f },
	{ 6.0f, -13.156f, 12.75f },
} ;

static SKY_LIGHT sky_light[SKY_MAX] = {
	{ 0.41f, 1.0f, 1.0f, 1.0f, 0x2200, 0xEC00 },
	{ 0.41f, 1.0f, 1.0f, 1.0f, 0x2200, 0xEC00 },
	{ 0.3f, 1.0f, 0.86f, 0.68f, 0x1600, 0xF200 },
	{ 1.0f, 0.58f, 0.58f, 1.0f, 0x2600, 0xDA00 },
} ;

static STAR star[STAR_MAX] = {
	{ { 29.0f, 53.0f, 172.0f }, 10.5f, 0 },
	{ { 425.0f, 30.0f, 191.0f }, 12.5f, 0 },
	{ { 494.0f, 142.0f, 75.0f }, 32.8f, 0 },
	{ { 513.0f, 118.0f, 295.0f }, 49.0f, 0 },
	{ { -697.0f, 172.0f, -136.0f }, 45.7f, 0 },
	{ { -434.0f, 151.0f, 90.0f }, 38.3f, 0 },
	{ { -199.0f, 82.0f, 465.0f }, 56.7f, 1 },
	{ { 81.0f, 111.0f, 477.0f }, 35.4f, 1 },
	{ { 23.0f, 119.0f, 300.0f }, 18.5f, 1 },
	{ { 270.0f, 168.0f, 530.0f }, 67.1f, 1 },
	{ { 412.0f, 152.0f, 451.0f }, 37.2f, 1 },
	{ { 432.0f, 146.0f, 180.0f }, 36.9f, 1 },
	{ { 453.0f, 135.0f, 6.0f }, 57.0f, 1 },
	{ { 502.0f, 141.0f, -5.0f }, 35.7f, 1 },
	{ { 396.0f, 104.0f, 15.0f }, 35.1f, 1 },
	{ { 1026.0f, 215.0f, 4.0f }, 99.8f, 1 },
	{ { 352.0f, 110.0f, -35.0f }, 27.9f, 1 },
	{ { 456.0f, 67.0f, 116.0f }, 26.8f, 1 },
	{ { 640.0f, 207.0f, 381.0f }, 58.8f, 1 },
	{ { 868.0f, 83.0f, -48.0f }, 48.1f, 1 },
	{ { 544.0f, 177.0f, 115.0f }, 33.3f, 1 },
	{ { -354.0f, 158.0f, 332.0f }, 27.0f, 1 },
	{ { -443.0f, 94.0f, 253.0f }, 37.8f, 1 },
	{ { -556.0f, 148.0f, 251.0f }, 62.7f, 1 },
	{ { -660.0f, 136.0f, 67.0f }, 57.3f, 1 },
	{ { -772.0f, 217.0f, 137.0f }, 48.0f, 1 },
	{ { -391.0f, 122.0f, 155.0f }, 30.2f, 1 },
	{ { -427.0f, 137.0f, -62.0f }, 47.0f, 1 },
	{ { -584.0f, 171.0f, -60.0f }, 44.0f, 1 },
	{ { -869.0f, 286.0f, -154.0f }, 50.0f, 1 },
	{ { -576.0f, 104.0f, -63.0f }, 52.0f, 1 },
} ;

static void sky_main( void ) ;
static void rail_replay( void ) ;
static void rail_ck( void ) ;
static void burst_main( void ) ;
static void piece_init( void ) ;
static void piece_main( void ) ;
static void chip_init( void ) ;
static void chip_main( void ) ;
static void smoke_init( void ) ;
static void smoke_main( void ) ;
static void stg21_fog( void ) ;
static void air_main( void ) ;

void stg21_init( Sint32 slot )
{
	SKY_LIGHT *l ;
	REC *p ;
	Sint32 i ;

	sky.kind = 0 ;
	sky.unk_4 = 1 ;
	sky.unk_8 = 0 ;
	sky.unk_C = 1.0f ;
	edge_drop_old = 0 ;
	l = &sky_light[0] ;
	stg_ambient = l->ambient ;
	stg_fade.r = l->r ;
	stg_fade.g = l->g ;
	stg_fade.b = l->b ;
	stg_light_rx = l->rx ;
	stg_light_ry = l->ry ;
	if( fight_stat != FS_REPLAY ) {
		p = rec ;
		i = REC_MAX ;
		while( i ) {
			p->time = 0 ;
			p->scene = 0 ;
			p->who = 0 ;
			p ++ ;
			i -- ;
		}
		rec_no = 0 ;
	}
	burst_state = BURST_NONE ;
	burst_time = 0 ;
	for( i = 0 ; i < RAIL_MAX ; i ++ ) rail[i] = 1 ;
	flag_init( slot ) ;
	puff_init( 0 ) ;
}

/* the wall, the rails and the pillars fade before the camera, but in some scenes */
#define FADE_ON		( !conte_on || conte_fight )

void stg21_main( Sint32 slot )
{
	VECTOR v, line, n ;
	Sint32 i ;
	Sint32 *no ;
	VECTOR *p ;
	Float alpha ;

	nlObjPutSetVtxColorMode( 1 ) ;
	stg21_obj = &stg_obj[slot][0] ;
	stg_light_put() ;
	v.x = cam_x + 35.343f ;
	v.y = 0.0f ;
	v.z = cam_z - 23.5f ;
	line.x = 7.244f - cam_x ;
	line.y = 0.0f ;
	line.z = 24.494f - cam_z ;
	nlOuterProduct( &v, &line, &n ) ;
	cam_side = n.y ;
	nlPushMatrix( NULL ) ;
	nlTranslate( 0.0f, 1.0f, 0.0f ) ;
	mtx_store_d( &stg21_mtx ) ;
	air_main() ;
	if( fight_stat != FS_REPLAY ) {
		if( !game_hold ) rail_ck() ;
		for( i = 0 ; i < RAIL_MAX ; i ++ ) rec[rec_no].rail[i] = rail[i] ;
		rec[rec_no].scene = stg_part_now ;
		rec_no = ( rec_no + 1 ) % REC_MAX ;
	}
	else {
		rec_now = &rec[( rec_no + replay_frame ) % REC_MAX] ;
		stg_part_now = rec_now->scene ;
		rail_replay() ;
	}
	burst_main() ;
	mtx_load_d( &stg21_mtx ) ;
	obj_put_lit( stg21_obj[OBJ_SET_LIT] ) ;
	no = draw_no ;
	i = DRAW_MAX ;
	while( i ) {
		obj_put( stg21_obj[*no ++] ) ;
		i -- ;
	}
	if( stg_part_now == 0 || stg_part_now == 3 || ( stg_part_now == 1 && ( cam_ang_y > 0xD000 || cam_ang_y < 0x8000 ) ) ) {
		obj_put( stg21_obj[OBJ_SIDE1] ) ;
		obj_put( stg21_obj[OBJ_SIDE2] ) ;
		obj_put( stg21_obj[OBJ_SIDE3] ) ;
		obj_put( stg21_obj[OBJ_SIDE4] ) ;
		obj_put( stg21_obj[OBJ_SIDE8] ) ;
		obj_put( stg21_obj[OBJ_SIDE5] ) ;
		obj_put( stg21_obj[OBJ_SIDE6] ) ;
		obj_put( stg21_obj[OBJ_SIDE7] ) ;
		if( cam_side < 0.0f ) {
			obj_put( stg21_obj[OBJ_WALL1] ) ;
			obj_put( stg21_obj[OBJ_WALL2] ) ;
			obj_put( stg21_obj[OBJ_WALL3] ) ;
			obj_put( stg21_obj[OBJ_WALL4] ) ;
			obj_put( stg21_obj[OBJ_WALL5] ) ;
			obj_put( stg21_obj[OBJ_WALL6] ) ;
			obj_put( stg21_obj[OBJ_WALL7] ) ;
			obj_put( stg21_obj[OBJ_WALL8] ) ;
			obj_put( stg21_obj[OBJ_WALL9] ) ;
			obj_put( stg21_obj[OBJ_WALL10] ) ;
			obj_put( stg21_obj[OBJ_WALL11] ) ;
			obj_put( stg21_obj[OBJ_WALL12] ) ;
		}
		else if( FADE_ON ) {
			alpha = 1.0f - cam_side * 0.01f ;
			if( alpha < 0.3f ) alpha = 0.3f ;
			obj_put_lit_a( stg21_obj[OBJ_WALL_CL1], alpha ) ;
			obj_put_a( stg21_obj[OBJ_WALL_CL2], alpha ) ;
			obj_put_a( stg21_obj[OBJ_WALL_CL3], alpha ) ;
			obj_put_a( stg21_obj[OBJ_WALL_CL4], alpha ) ;
			obj_put_a( stg21_obj[OBJ_WALL_CL5], alpha ) ;
			obj_put_a( stg21_obj[OBJ_WALL_CL6], alpha ) ;
			obj_put_a( stg21_obj[OBJ_WALL_CL7], alpha ) ;
			obj_put_a( stg21_obj[OBJ_WALL_CL8], alpha ) ;
			obj_put_a( stg21_obj[OBJ_WALL_CL9], alpha ) ;
			obj_put_a( stg21_obj[OBJ_WALL_CL10], alpha ) ;
			obj_put_a( stg21_obj[OBJ_WALL_CL11], alpha ) ;
			obj_put_a( stg21_obj[OBJ_WALL_CL12], alpha ) ;
		}
		mtx_load_d( &stg21_mtx ) ;
		nlTranslate( -35.655f, -25.616f, 23.533f ) ;
		mtx_rot_y( -236 ) ;
		if( cam_side < 0.0f ) {
			i = PILLAR2_MAX ;
			while( i ) {
				obj_put_lit( stg21_obj[OBJ_PILLAR1] ) ;
				obj_put( stg21_obj[OBJ_PILLAR2] ) ;
				nlTranslate( 3.6f, -0.28f, 0.0f ) ;
				i -- ;
			}
		}
		else if( FADE_ON ) {
			alpha = 0.6f - cam_side * 0.01f ;
			if( alpha < 0.3f ) alpha = 0.3f ;
			i = PILLAR2_MAX ;
			while( i ) {		/* without their shafts, and alpha is not used */
				obj_put_lit( stg21_obj[OBJ_PILLAR1] ) ;
				nlTranslate( 3.6f, -0.28f, 0.0f ) ;
				i -- ;
			}
		}
		else {
			i = PILLAR2_MAX ;
			while( i ) {
				obj_put_lit( stg21_obj[OBJ_PILLAR] ) ;
				nlTranslate( 3.6f, -0.28f, 0.0f ) ;
				i -- ;
			}
		}
		p = post_pos ;
		i = POST_MAX ;
		while( i ) {
			mtx_load_d( &stg21_mtx ) ;
			nlTranslate( p->x, p->y, p->z ) ;
			obj_put_lit( stg21_obj[OBJ_POST] ) ;
			p ++ ;
			i -- ;
		}
		flag_main( slot ) ;
	}
	if( cam_z < RAIL_Z ) {
		mtx_load_d( &stg21_mtx ) ;
		nlTranslate( -24.0f, -15.911f, 12.761f ) ;
		for( i = 0 ; i < RAIL_MAX ; i ++ ) {
			if( !rail[i] ) obj_put_lit( stg21_obj[OBJ_RAIL_OFF] ) ;
			else obj_put_lit( stg21_obj[OBJ_RAIL] ) ;
			nlTranslate( 3.0f, 0.3f, 0.0f ) ;
		}
		mtx_load_d( &stg21_mtx ) ;
		nlTranslate( -25.523f, -16.765f, RAIL_Z ) ;
		i = PILLAR_MAX ;
		while( i ) {
			obj_put_lit( stg21_obj[OBJ_PILLAR1] ) ;
			obj_put( stg21_obj[OBJ_PILLAR2] ) ;
			nlTranslate( 3.0f, 0.3f, 0.0f ) ;
			i -- ;
		}
	}
	else if( FADE_ON ) {
		alpha = 1.0f - ( cam_z - RAIL_Z ) * ( 1.0f / 3 ) ;
		if( alpha < 0.3f ) alpha = 0.3f ;
		mtx_load_d( &stg21_mtx ) ;
		nlTranslate( -24.0f, -15.911f, 12.761f ) ;
		for( i = 0 ; i < RAIL_MAX ; i ++ ) {
			if( !rail[i] ) obj_put_lit_a( stg21_obj[OBJ_RAIL_OFF], alpha ) ;
			else obj_put_lit_a( stg21_obj[OBJ_RAIL], alpha ) ;
			nlTranslate( 3.0f, 0.3f, 0.0f ) ;
		}
		alpha = RAIL_Z + 0.6f - cam_z ;
		if( alpha < 0.3f ) alpha = 0.3f ;
		mtx_load_d( &stg21_mtx ) ;
		nlTranslate( -25.523f, -16.765f, RAIL_Z ) ;
		i = PILLAR_MAX ;
		while( i ) {
			obj_put_lit_a( stg21_obj[OBJ_PILLAR_CL], alpha ) ;
			obj_put( stg21_obj[OBJ_PILLAR1] ) ;
			nlTranslate( 3.0f, 0.3f, 0.0f ) ;
			i -- ;
		}
	}
	else {
		mtx_load_d( &stg21_mtx ) ;
		nlTranslate( -24.0f, -15.911f, 12.761f ) ;
		for( i = 0 ; i < RAIL_MAX ; i ++ ) {
			if( !rail[i] ) obj_put_lit( stg21_obj[OBJ_RAIL_OFF] ) ;
			else obj_put_lit( stg21_obj[OBJ_RAIL] ) ;
			nlTranslate( 3.0f, 0.3f, 0.0f ) ;
		}
		mtx_load_d( &stg21_mtx ) ;
		nlTranslate( -25.523f, -16.765f, RAIL_Z ) ;
		i = PILLAR_MAX ;
		while( i ) {
			obj_put_lit( stg21_obj[OBJ_PILLAR] ) ;
			nlTranslate( 3.0f, 0.3f, 0.0f ) ;
			i -- ;
		}
	}
	sky_main() ;
	if( !game_hold ) stg21_fog() ;
	nlPopMatrix( 1 ) ;
}

/* the sky, with its stars at night, and the land far off */
static void sky_main( void )
{
	Sint32 i ;
	STAR *p ;
	Sint32 *no ;
	Float scale ;

	mtx_load_d( &stg21_mtx ) ;
	if( sky.kind != SKY_NIGHT ) fade_color_set( 1.0f, 1.0f, 1.0f ) ;
	obj_put_lit( stg21_obj[sky_no[sky.kind]] ) ;
	fade_color_set( 1.0f, 1.0f, 1.0f ) ;
	if( sky.kind == SKY_NIGHT ) {
		p = star ;
		i = STAR_MAX ;
		while( i ) {
			mtx_load_d( &stg21_mtx ) ;
			nlTranslate( p->pos.x, p->pos.y, p->pos.z ) ;
			mtx_rot_y( cam_ang_y ) ;
			mtx_rot_x( -cam_ang_x ) ;
			scale = p->scale + p->scale * nlRandom() * 0.3f ;
			nlScale( scale, scale, 1.0f ) ;
			if( !p->kind ) obj_put_lit( stg21_obj[OBJ_STAR1] ) ;
			else obj_put_lit( stg21_obj[OBJ_STAR2] ) ;
			p ++ ;
			i -- ;
		}
		mtx_load_d( &stg21_mtx ) ;
	}
	stg_light_put() ;
	no = far_no ;
	i = FAR_MAX ;
	while( i ) {
		obj_put( stg21_obj[*no ++] ) ;
		i -- ;
	}
}

/* find the rail nearest a player: its number in n */
#define RAIL_NEAR( pl ) \
	for( i = 0 ; i < RAIL_MAX ; i ++ ) { \
		v.x = rail_pos[i].x - pl_info[pl].x ; \
		v.y = 0.0f ; \
		v.z = rail_pos[i].z - pl_info[pl].z ; \
		d = nlScalor( &v ) ; \
		if( min > d ) { \
			n = i ; \
			min = d ; \
		} \
	}

/* the rails as they were in the frame a replay shows */
static void rail_replay( void )
{
	Sint32 i, n ;
	Float min, d ;
	VECTOR v ;

	n = 0 ;
	if( fight_stat_old != FS_REPLAY ) burst_state = BURST_NONE ;
	min = 100000.0f ;
	if( replay_frame == ( rec_last + 1 ) % REC_MAX ) {
		if( rec_now->who == 1 ) {
			RAIL_NEAR( 0 ) ;
			burst_state = BURST_NEW ;
		}
		else if( rec_now->who == 2 ) {
			RAIL_NEAR( 1 ) ;
			burst_state = BURST_NEW ;
		}
	}
	if( rec_last == ( replay_frame + 1 ) % REC_MAX ) burst_state = BURST_NONE ;
	burst_time = rec_now->time ;
	for( i = 0 ; i < RAIL_MAX ; i ++ ) {
		rail[i] = rec_now->rail[i] ;
		if( !rec_now->rail[i] ) n = i ;
	}
	burst_pos.x = rail_pos[n].x ;
	burst_pos.y = rail_pos[n].y ;
	burst_pos.z = rail_pos[n].z ;
	rec_last = replay_frame ;
}

/* break the rail a fighter is thrown at */
static void rail_ck( void )
{
	Sint32 i, n ;
	Float min, d ;
	VECTOR v ;

	if( fight_stat == FS_RESULT && fight_stat_old != FS_RESULT && burst_time == 0 ) burst_state = BURST_NONE ;
	if( fight_stat == FS_START && fight_stat_old != FS_START ) {
		burst_state = BURST_NONE ;
		burst_time = 0 ;
	}
	rec[rec_no].time = burst_time ;
	if( stg_part_now != 2 ) rec[rec_no].who = 0 ;
	n = 0 ;
	min = 100000.0f ;
	if( pl_info[0].wall_touch == WT_BREAK ) {
		RAIL_NEAR( 0 ) ;
		rec[rec_no].who = 1 ;
	}
	else if( pl_info[1].wall_touch == WT_BREAK ) {
		RAIL_NEAR( 1 ) ;
		rec[rec_no].who = 2 ;
	}
	else {
		rec[rec_no].who = 0 ;
		return ;
	}
	burst_state = BURST_NONE ;
	burst_time = 0 ;
	for( i = 0 ; i < RAIL_MAX ; i ++ ) rail[i] = 1 ;
	burst_pos.x = rail_pos[n].x ;
	burst_pos.y = rail_pos[n].y ;
	burst_pos.z = rail_pos[n].z ;
	burst_state = BURST_NEW ;
	rail[n] = 0 ;
}

/* the burst of a rail, and the time until it is whole again */
static void burst_main( void )
{
	Sint32 i ;

	switch( burst_state ) {
	case BURST_NONE :
		if( fight_stat != FS_REPLAY && fight_stat != FS_RESULT ) {
			burst_state = BURST_NONE ;
			burst_time = 0 ;
			for( i = 0 ; i < RAIL_MAX ; i ++ ) rail[i] = 1 ;
		}
		break ;
	case BURST_NEW :
		piece_init() ;
		chip_init() ;
		smoke_init() ;
		burst_time = RAIL_TIME ;
		burst_state = BURST_ON ;
		snd_se( SE_BREAK ) ;
		break ;
	default :
		piece_main() ;
		chip_main() ;
		smoke_main() ;
		break ;
	}
	if( fight_stat != FS_REPLAY && !game_hold ) {
		if( burst_time ) {
			burst_time -- ;
			if( burst_time == 0 ) burst_state = BURST_NONE ;
		}
	}
}

static void piece_init( void )
{
	PIECE *p ;
	Sint32 i ;
	VECTOR d ;

	p = piece ;
	i = PIECE_MAX ;
	while( i ) {
		d.x = ( nlRandom() - 0.5f ) * 2.0f ;
		d.y = ( nlRandom() - 0.5f ) * 1.0f ;
		d.z = -( nlRandom() * 0.5f ) ;
		p->pos.x = burst_pos.x + d.x ;
		p->pos.y = burst_pos.y + d.y ;
		p->pos.z = burst_pos.z + d.z ;
		p->v.x = d.x * 0.1f ;
		p->v.y = ( d.y + 0.5f ) * 0.2f ;
		p->v.z = nlRandom() * 0.5f ;
		p->rx_add = nlRand() & 0xFFF ;
		p->ry_add = nlRand() & 0xFFF ;
		p->time = 60 + nlRand() % 60 ;
		p ++ ;
		i -- ;
	}
}

static void piece_main( void )
{
	PIECE *p ;
	Sint32 i ;

	if( game_hold == 0 ) {
		p = piece ;
		i = PIECE_MAX ;
		while( i ) {
			if( p->time ) {
				p->pos.x += p->v.x ;
				p->pos.y += p->v.y ;
				p->pos.z += p->v.z ;
				p->rx += p->rx_add ;
				p->ry += p->ry_add ;
				p->v.y -= 0.01f ;
				if( p->v.z > 0.0f ) p->v.z -= 0.005f ;
				p->time -- ;
			}
			p ++ ;
			i -- ;
		}
	}
	p = piece ;
	i = PIECE_MAX ;
	while( i ) {
		if( p->time ) {
			mtx_load_d( &stg21_mtx ) ;
			nlTranslateV( &p->pos ) ;
			mtx_rot_y( p->ry ) ;
			mtx_rot_x( p->rx ) ;
			obj_put_lit( stg21_obj[piece_no[PIECE_MAX - i]] ) ;
		}
		p ++ ;
		i -- ;
	}
}

/* the small pieces of a broken rail, which tumble as they fall */
static void chip_init( void )
{
	CHIP *p ;
	Sint32 i ;
	VECTOR d ;

	p = chip ;
	i = CHIP_MAX ;
	while( i ) {
		d.x = ( nlRandom() - 0.5f ) * 4.0f ;
		d.y = ( nlRandom() - 0.5f ) * 2.0f ;
		d.z = ( nlRandom() - 0.5f ) * 0.3f ;
		p->pos.x = burst_pos.x + d.x ;
		p->pos.y = burst_pos.y + d.y ;
		p->pos.z = burst_pos.z + d.z ;
		p->v.x = d.x * nlRandom() * 0.05f ;
		p->v.y = nlRandom() * 0.3f ;
		p->v.z = nlRandom() * 0.7f ;
		p->scale = 1.0f + nlRandom() * 1.5f ;
		p->rx_add = nlRand() & 0xFFF ;
		p->ry_add = nlRand() & 0xFFF ;
		p->time = 60 + nlRand() % 60 ;
		p->no = nlRand() % CHIP_KIND ;
		p ++ ;
		i -- ;
	}
}

static void chip_main( void )
{
	CHIP *p ;
	Sint32 i ;

	if( game_hold == 0 ) {
		p = chip ;
		i = CHIP_MAX ;
		while( i ) {
			if( p->time ) {
				p->pos.x += p->v.x ;
				p->pos.y += p->v.y ;
				p->pos.z += p->v.z ;
				p->rx += p->rx_add ;
				p->ry += p->ry_add ;
				p->v.y -= 0.01f ;
				if( p->v.z > 0.0f ) p->v.z -= 0.01f ;
				p->time -- ;
			}
			p ++ ;
			i -- ;
		}
	}
	p = chip ;
	i = CHIP_MAX ;
	while( i ) {
		if( p->time ) {
			mtx_load_d( &stg21_mtx ) ;
			nlTranslateV( &p->pos ) ;
			mtx_rot_y( p->ry ) ;
			mtx_rot_x( p->rx ) ;
			mtx_scale_xy( p->scale, p->scale ) ;
			obj_put_lit( stg21_obj[chip_no[p->no]] ) ;
		}
		p ++ ;
		i -- ;
	}
}

static void smoke_init( void )
{
	SMOKE *p ;
	Sint32 i ;
	VECTOR d ;
	VECTOR v[SMOKE_MAX] = {		/* read from 1 to SMOKE_MAX, one past its end: d itself */
		{ 1.1f, -0.2f, 0.8f },
		{ -1.2f, -0.5f, 0.7f },
		{ 0.05f, -0.1f, 0.2f },
		{ -0.75f, -0.6f, 1.3f },
		{ 0.65f, -0.5f, 1.2f },
	} ;

	p = smoke ;
	i = SMOKE_MAX ;
	while( i ) {
		d.x = v[i].x ;
		d.y = v[i].y ;
		d.z = v[i].z ;
		p->pos.x = burst_pos.x + d.x ;
		p->pos.y = burst_pos.y + d.y ;
		p->pos.z = burst_pos.z + d.z ;
		p->v.x = d.x * 0.04f ;
		p->v.y = 0.02f + 0.01f * nlRandom() ;
		p->v.z = 0.02f + 0.02f * nlRandom() ;
		p->scale = 1.2f + 0.5f * nlRandom() ;
		p->time = SMOKE_TIME + nlRand() % 3 ;
		p ++ ;
		i -- ;
	}
}

static void smoke_main( void )
{
	SMOKE *p ;
	Sint32 i ;

	if( game_hold == 0 ) {
		p = smoke ;
		i = SMOKE_MAX ;
		while( i ) {
			if( p->time ) {
				if( p->time < SMOKE_TIME ) {
					p->pos.x += p->v.x ;
					p->pos.y += p->v.y ;
					p->pos.z += p->v.z ;
					p->v.y *= 0.98f ;
					if( p->time > 45 ) p->scale += 0.06f ;
				}
				p->time -- ;
			}
			p ++ ;
			i -- ;
		}
	}
	p = smoke ;
	i = SMOKE_MAX ;
	while( i ) {
		if( p->time < SMOKE_TIME ) {
			mtx_load_d( &stg21_mtx ) ;
			nlTranslateV( &p->pos ) ;
			mtx_rot_y( cam_ang_y ) ;
			mtx_rot_x( -cam_ang_x ) ;
			mtx_scale_xy( p->scale, p->scale ) ;
			scale_set( 10.0f ) ;
			obj_put_lit_a( efc_obj[smoke_no[p->time]], p->time * ( 1.0f / SMOKE_TIME ) * 0.4f ) ;
		}
		p ++ ;
		i -- ;
	}
}

/* the fog of each sky */
static void stg21_fog( void )
{
	Float *p ;
	Sint32 i, start, end ;

	fog_busy = 1 ;
	if( sky.kind == SKY_SUNSET ) {
		p = fog_table ;
		end = 78 ;
		start = 0 ;
		fog_color = 0x7E2600 ;
		fog_density = 165107.0f ;
		STG_FOG_TABLE( p, i, start, end ) ;
	}
	else if( sky.kind == SKY_NIGHT ) {
		p = fog_table ;
		end = 62 ;
		start = 3 ;
		fog_color = 0x0D0051 ;
		fog_density = 110540.0f ;
		STG_FOG_TABLE( p, i, start, end ) ;
	}
	else {
		p = fog_table ;
		end = 57 ;
		start = 0 ;
		fog_color = 0xB8DEEF ;
		STG_FOG_TABLE( p, i, start, end ) ;
		fog_density = 109940.0f ;
	}
	fog_busy = 0 ;
}

static void air_main( void )
{
	Sint32 i ;

	if( game_hold == 0 && fight_stat_old == fight_stat ) {
		for( i = 0 ; i < nl_vwait_count ; i ++ ) puff_move() ;
		puff_pl_set() ;
	}
	if( fight_stat_old != fight_stat && ( fight_stat == FS_START || fight_stat == FS_REPLAY || fight_stat == FS_RESULT ) ) puff_init( 0 ) ;
	if( edge_drop_on && !edge_drop_old ) puff_init( 0 ) ;
	if( frame_over ) puff_init( 0 ) ;
	puff_draw() ;
	edge_drop_old = edge_drop_on ;
}
