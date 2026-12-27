/* Stage 28: a garden by the water. Its textures step frame by frame, its sky and clouds scroll, leaves fall
   swaying (their wind is nil; only the second player's lever, with the game held, changes it), and six
   models cast shadow volumes. */
#include "types.h"
#include "sega.h"
#include "matrix.h"
#include "gamenow.h"
#include "key.h"
#include "modelobj.h"
#include "stg.h"
#include "camera.h"
#include "light.h"
#include "strip.h"
#include "angle.h"

#define LEAF_MAX	50
#define LEAF_NEAR	41		/* the leaves before this one fall in the middle */
#define SCROLL_MAX	7
#define BROOK_MAX	18		/* textures of a brook */
#define SPRAY_MAX	10
#define FALL_MAX	8
#define SPRAY_OBJ_MAX	6
#define FALL_OBJ_MAX	5
#define ROCK_MAX	10
#define SET_OBJ_MAX	41

/* the textures that step: of the brooks, the falls and the spray at their feet */
#define TEX_BROOK	0
#define TEX_FALL	1
#define TEX_SPRAY	2
#define TEX_BROOK2	3

/* the models of the stage's file that are drawn by name */
enum {
	OBJ_TEX_FALL,				/* what holds the textures that step */
	OBJ_TEX_BROOK,
	OBJ_TEX_BROOK2,
	OBJ_TEX_SPRAY,
	OBJ_SET_LIT = 9,			/* the first of the garden, which sets the light for set_no's */
	OBJ_LEAF2 = 27,
	OBJ_LEAF1,
	OBJ_CLOUD1 = 40,			/* the clouds, which scroll as the sky does */
	OBJ_CLOUD2,
	OBJ_CLOUD3,
	OBJ_CLOUD4,
	OBJ_CLOUD5,
	OBJ_CLOUD6,
	OBJ_BROOK5 = 57,			/* the brooks: TEX_BROOK2's, then TEX_BROOK's */
	OBJ_BROOK6,
	OBJ_BROOK7,
	OBJ_BROOK8,
	OBJ_BROOK1,
	OBJ_BROOK2,
	OBJ_BROOK3,
	OBJ_BROOK4,
	OBJ_SHADOW1 = 69,			/* volumes that cast a shadow */
	OBJ_SHADOW2,
	OBJ_SHADOW3,
	OBJ_SHADOW4,
	OBJ_SHADOW5,
	OBJ_SHADOW6,
	OBJ_ROPE,					/* a rope with paper strips; see place_tbl */
	OBJ_SKY,
	OBJ_SIDE1 = 90,				/* left out where the camera looks the other way */
	OBJ_SIDE2
} ;

typedef struct LEAF {
	VECTOR	pos;			/* 0x00 */
	Float	vy;				/* 0x0C */
	Float	sway;			/* 0x10 */
	Uint16	ang;			/* 0x14: of the sway */
	Uint16	ang_add;		/* 0x16 */
	Uint16	rx, ry, rz;		/* 0x18 */
	Uint8	no;				/* 0x1E */
	Uint8	kind;			/* 0x1F: which of the two models */
} LEAF;

#pragma aligndata8( stg28_mtx )
MATRIX stg28_mtx ;
Uint32 tex_tmp[20] ;
Uint32 tex_brook[BROOK_MAX] ;
Uint32 tex_brook2[BROOK_MAX] ;
Uint32 tex_fall[FALL_MAX] ;
Uint32 tex_spray[SPRAY_MAX] ;
Uint8 step_brook ;
Uint8 step_spray[SPRAY_OBJ_MAX] ;
Uint8 step_fall[FALL_OBJ_MAX] ;
Sint32 wave_ang ;
Sint32 wave_ang2 ;				/* turns, and nothing reads it */
Sint32 rope_ang ;
STG_UV scroll_uv[SCROLL_MAX] ;
Sint32 unk_0C2A6118[11] ;		/* never used */
LEAF leaf[LEAF_MAX] ;
VECTOR wind ;
Sint32 **stg28_obj ;
Sint32 unk_0C2A6794 ;			/* never used */

static MODEL_LIGHT rock_light[ROCK_MAX] = {
	{ { -0.091f, 0.383f, 0.919f }, 0.4f },
	{ { -0.707f, 0.0f, 0.707f }, 0.4f },
	{ { -0.807f, 0.243f, 0.539f }, 0.4f },
	{ { -0.659f, 0.195f, 0.727f }, 0.4f },
	{ { 0.831f, 0.556f, 0.0f }, 0.4f },
	{ { 0.462f, 0.195f, 0.865f }, 0.4f },
	{ { 0.913f, 0.243f, 0.327f }, 0.4f },
	{ { 0.539f, 0.428f, 0.726f }, 0.5f },
	{ { 0.379f, 0.147f, 0.914f }, 0.4f },
	{ { 0.0f, 0.803f, 0.593f }, 0.5f },
} ;

/* the first is the rope; nothing reads the rest */
static PLACE place_tbl[21] = {
	{ { 1.538f, 1.066f, 8.78f }, 0x5A1, 0x8DA, 0xDA },
	{ { 4.0f, 21.0f, -46.0f }, -0x9F4, -0xEEE, 0x18E3 },
	{ { 9.0f, 12.0f, -47.0f }, -0x444, -0x149F, 0x888 },
	{ { 1.0f, 20.0f, -49.0f }, 0x105B, 0, 0 },
	{ { -3.0f, 16.0f, -57.0f }, 0, 0, 0x2D8 },
	{ { -6.0f, 23.0f, -53.0f }, 0x4FA, 0, -0xD82 },
	{ { -13.0f, 19.0f, -36.0f }, 0xFA4, 0x18E3, 0xC16 },
	{ { -19.0f, 12.0f, -44.0f }, 0x38E, 0x1C71, 0x5B0 },
	{ { -10.0f, 21.0f, -50.0f }, -0x666, 0x1333, -0xE38 },
	{ { -13.0f, 15.0f, -44.0f }, -0x16C, 0xCCC, -0x4FA },
	{ { -17.0f, 19.0f, -33.0f }, 0x16C, 0x1DDD, -0x7D2 },
	{ { -9.0f, 12.0f, -55.0f }, 0xD82, 0x888, 0 },
	{ { -21.0f, 13.0f, -32.0f }, 0x7D2, 0x238E, 0 },
	{ { -14.0f, 10.0f, -48.0f }, 0x71C, 0x149F, 0 },
	{ { -24.0f, 14.0f, -28.0f }, 0, 0x2AAA, 0 },
	{ { -26.0f, 9.0f, -26.0f }, -0x182D, 0x238E, -0x1F49 },
	{ { 22.0f, 14.0f, -39.0f }, -0x444, -0x238E, 0x4FA },
	{ { 17.0f, 15.0f, -44.0f }, 0x7D2, -0x2444, -0x5B0 },
	{ { 23.0f, 14.0f, -23.0f }, -0x9F4, -0x1A4F, 0xFA4 },
	{ { 13.0f, 20.0f, -38.0f }, 0x666, -0x2000, -0x888 },
	{ { 18.0f, 18.0f, -32.0f }, -0x13E9, -0x1E93, 0x1B05 },
} ;

/* four spot lights; nothing reads them */
static SPOT_LIGHT spot_tbl[4] = {
	{ { 0.0f, 1.5f, 0.0f }, { 0.0f, 0.5f, 0.5f, 0.5f }, { 0.0f, 0.7f, 1.0f, 1.0f }, 0x600, 0x5000, 2 },
	{ { -1.3f, 7.5f, -22.0f }, { 0.0f, 1.0f, 1.0f, 1.0f }, { 0.0f, 2.5f, 1.0f, 1.0f }, 0x0, 0x0, 3 },
	{ { 0.0f, 1.5f, 0.0f }, { 0.0f, 1.0f, 1.0f, 1.0f }, { 0.0f, 2.0f, 0.7f, 0.3f }, 0x400, 0x5C00, 2 },
	{ { 0.0f, 1.5f, 0.0f }, { 0.0f, 1.0f, 1.0f, 1.0f }, { 0.0f, 2.0f, 0.7f, 0.3f }, 0xF600, 0x4600, 2 },
} ;

static Float scroll_speed[SCROLL_MAX] = {
	1.0f / 1440.0f,
	1.0f / 1200.0f,
	1.0f / 1920.0f,
	1.0f / 2160.0f,
	1.0f / 1920.0f,
	1.0f / 1680.0f,
	1.0f / 1440.0f,
} ;

static Sint32 scroll_no[SCROLL_MAX] = {
	OBJ_CLOUD1, OBJ_CLOUD2, OBJ_CLOUD3, OBJ_CLOUD4, OBJ_CLOUD5, OBJ_CLOUD6,
	OBJ_SKY,
} ;

static Sint32 fall_no[FALL_OBJ_MAX] = {
	 4,  5,  6,  7,  8,
} ;

static Sint32 spray_no[SPRAY_OBJ_MAX] = {
	77, 78, 79, 80, 81, 82,
} ;

static Sint32 rock_no[ROCK_MAX] = {
	46, 47, 48, 49, 50, 51, 52, 53, 54, 92,
} ;

static Sint32 set_no[SET_OBJ_MAX] = {
	10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22,
	23, 24, 25, 26, 29, 32, 33, 34, 35, 36, 37, 38, 39,
	30, 31, 55, 56, 65, 66, 67, 68, 83, 84, 85, 86, 87,
	88, 89,
} ;

/* the frame each of a model's textures is for, from 1 */
static Sint32 brook_order[BROOK_MAX] = {
	11, 12, 13, 14, 18, 17, 16, 15, 10,  2,  4,  5,  6,  7,  8,  9,  3,  1,
} ;

static Sint32 brook2_order[BROOK_MAX] = {
	11, 12, 13, 14, 18, 17, 16, 15, 10,  2,  4,  5,  6,  7,  8,  9,  3,  1,
} ;

static Sint32 spray_order[SPRAY_MAX] = {
	10,  9,  1,  2,  4,  5,  6,  7,  8,  3,
} ;

static Sint32 fall_order[FALL_MAX] = {
	 8,  7,  6,  5,  4,  3,  2,  1,
} ;

/* where each spray starts; there are only SPRAY_OBJ_MAX of them */
static Sint32 spray_start[SPRAY_MAX] = {
	 3,  6,  9, 12, 15, 18, 21, 24, 27, 30,
} ;

static Sint32 stg28_tex_step( Sint32 *obj, Sint32 kind, Sint32 no ) ;
static void stg28_fog( void ) ;
static void leaf_init( LEAF *p ) ;
static void leaf_main( void ) ;
static void stg28_shadow( void ) ;

void stg28_init( Sint32 slot )
{
	LEAF *q, *r ;
	STG_STRIP *p, *s ;
	Sint32 *obj ;
	Sint32 i ;

	stg28_obj = &stg_obj[slot][0] ;
	q = leaf ;
	i = LEAF_MAX ;
	while( i ) {
		r = q ;
		q ++ ;
		leaf_init( r ) ;
		q->no = LEAF_MAX - i ;		/* the one after it, and the last past the end */
		i -- ;
	}
	wind.x = 0.0f ;
	wind.y = 0.0f ;
	wind.z = 0.0f ;
	for( i = 0 ; i < SCROLL_MAX ; i ++ ) {
		scroll_uv[i].u = 0.0f ;
		scroll_uv[i].v = 0.0f ;
	}
	STG_TEX_GET( stg28_obj[OBJ_TEX_BROOK], tex_tmp ) ;
	for( i = 0 ; i < BROOK_MAX ; i ++ ) tex_brook[brook_order[i] - 1] = tex_tmp[i] ;
	STG_TEX_GET( stg28_obj[OBJ_TEX_BROOK2], tex_tmp ) ;
	for( i = 0 ; i < BROOK_MAX ; i ++ ) tex_brook2[brook2_order[i] - 1] = tex_tmp[i] ;
	STG_TEX_GET( stg28_obj[OBJ_TEX_SPRAY], tex_tmp ) ;
	for( i = 0 ; i < SPRAY_MAX ; i ++ ) tex_spray[spray_order[i] - 1] = tex_tmp[i] ;
	STG_TEX_GET( stg28_obj[OBJ_TEX_FALL], tex_tmp ) ;
	for( i = 0 ; i < FALL_MAX ; i ++ ) tex_fall[fall_order[i] - 1] = tex_tmp[i] ;
	wave_ang = 0 ;
	rope_ang = 0 ;
	wave_ang2 = 0 ;
	step_brook = 0 ;
	step_fall[0] = 0 ;
	step_fall[1] = 8 ;
	step_fall[2] = 16 ;
	step_fall[3] = 24 ;		/* the fifth goes on from where it was */
	for( i = 0 ; i < SPRAY_OBJ_MAX ; i ++ ) step_spray[i] = spray_start[i] ;
	STG_LIGHT_INIT( 0.6f, 0x2C00, 0x8600, 1.0f, 1.0f, 1.0f ) ;
	obj_blend_set( stg28_obj[OBJ_BROOK1], BLEND_SRC_ALPHA, BLEND_DST_ALPHA ) ;
	obj_blend_set( stg28_obj[OBJ_BROOK2], BLEND_SRC_ALPHA, BLEND_DST_ALPHA ) ;
	obj_blend_set( stg28_obj[OBJ_BROOK3], BLEND_SRC_ALPHA, BLEND_DST_ALPHA ) ;
	obj_blend_set( stg28_obj[OBJ_BROOK4], BLEND_SRC_ALPHA, BLEND_DST_ALPHA ) ;
	obj_repeat_set( stg28_obj[OBJ_SKY] ) ;
	obj_repeat_set( stg28_obj[OBJ_CLOUD1] ) ;
	obj_repeat_set( stg28_obj[OBJ_CLOUD2] ) ;
	obj_repeat_set( stg28_obj[OBJ_CLOUD3] ) ;
	obj_repeat_set( stg28_obj[OBJ_CLOUD4] ) ;
	obj_repeat_set( stg28_obj[OBJ_CLOUD5] ) ;
	obj_repeat_set( stg28_obj[OBJ_CLOUD6] ) ;
}

/* the rocks, each in its own light */
#pragma inline( rock_put )
static void rock_put( void ( *put_lit )( Sint32 *obj ) )
{
	Sint32 *n ;
	Sint32 i ;
	MODEL_LIGHT *l ;

	n = rock_no ;
	l = rock_light ;
	i = ROCK_MAX ;
	while( i ) {
		fade_color_set( 1.0f, 1.0f, 1.0f ) ;
		nlObjPutSetGlobalAmbience( l->ambient ) ;
		stg_light_set( &l->v ) ;
		put_lit( stg28_obj[*n ++] ) ;
		l ++ ;
		i = i - 1 ;
	}
}

void stg28_main( Sint32 slot )
{
	Sint32 i, ang ;
	Sint32 *n ;
	Float *speed ;
	STG_UV *uv ;
	PLACE *p ;
	Uint8 *step ;
	void ( *put )( Sint32 *obj ) ;
	void ( *put_lit )( Sint32 *obj ) ;

	put_lit = obj_put_lit ;
	put = obj_put ;
	DEBUG_NOP	/* forced */
	stg28_obj = &stg_obj[slot][0] ;
	if( game_hold == 0 ) stg28_fog() ;
	nlObjPutSetVtxColorMode( 1 ) ;
	stg_light_put() ;
	nlPushMatrix( NULL ) ;
	nlTranslate( 0.0f, 1.0f, 0.0f ) ;
	mtx_store_d( &stg28_mtx ) ;
	leaf_main() ;
	stg28_shadow() ;
	mtx_load_d( &stg28_mtx ) ;
	put_lit( stg28_obj[OBJ_SET_LIT] ) ;
	n = set_no ;
	i = SET_OBJ_MAX ;
	while( i ) {
		put( stg28_obj[*n ++] ) ;
		i -- ;
	}
	if( ( cam_ang_y > 0x1800 && cam_ang_y < 0xE000 ) || conte_on ) {
		put( stg28_obj[OBJ_SIDE1] ) ;
		put( stg28_obj[OBJ_SIDE2] ) ;
	}
	speed = scroll_speed ;
	uv = scroll_uv ;
	n = scroll_no ;
	i = SCROLL_MAX ;
	while( i ) {
		Float v = 1.0f ;

		obj_uv_scroll( stg28_obj[*n], *speed ++, v, uv ++ ) ;
		put_lit( stg28_obj[*n ++] ) ;
		i -- ;
	}
	n = spray_no ;
	for( i = 0 ; i < SPRAY_OBJ_MAX ; i ++ ) {
		stg28_tex_step( stg28_obj[*n], TEX_SPRAY, i ) ;
		obj_put_lit_a( stg28_obj[*n ++], 0.999f ) ;
	}
	n = fall_no ;
	for( i = 0 ; i < FALL_OBJ_MAX ; i ++ ) {
		stg28_tex_step( stg28_obj[*n], TEX_FALL, i ) ;
		obj_put_a( stg28_obj[*n ++], 0.999f ) ;
	}
	nlTranslate( 0.0f, 0.004f * fsca_sin( wave_ang ) - 0.004f, 0.0f ) ;
	stg28_tex_step( stg28_obj[OBJ_BROOK1], TEX_BROOK, 0 ) ;
	stg28_tex_step( stg28_obj[OBJ_BROOK2], TEX_BROOK, 0 ) ;
	stg28_tex_step( stg28_obj[OBJ_BROOK3], TEX_BROOK, 0 ) ;
	stg28_tex_step( stg28_obj[OBJ_BROOK4], TEX_BROOK, 0 ) ;
	stg28_tex_step( stg28_obj[OBJ_BROOK5], TEX_BROOK2, 0 ) ;
	stg28_tex_step( stg28_obj[OBJ_BROOK6], TEX_BROOK2, 0 ) ;
	stg28_tex_step( stg28_obj[OBJ_BROOK7], TEX_BROOK2, 0 ) ;
	stg28_tex_step( stg28_obj[OBJ_BROOK8], TEX_BROOK2, 0 ) ;
	obj_put_lit_a( stg28_obj[OBJ_BROOK1], 0.999f ) ;
	obj_put_a( stg28_obj[OBJ_BROOK2], 0.999f ) ;
	obj_put_a( stg28_obj[OBJ_BROOK3], 0.999f ) ;
	obj_put_a( stg28_obj[OBJ_BROOK4], 0.999f ) ;
	obj_put_a( stg28_obj[OBJ_BROOK5], 0.999f ) ;
	obj_put_a( stg28_obj[OBJ_BROOK6], 0.999f ) ;
	obj_put_a( stg28_obj[OBJ_BROOK7], 0.999f ) ;
	obj_put_a( stg28_obj[OBJ_BROOK8], 0.999f ) ;

	ang = 1456.0f * fsca_sin( rope_ang ) ;		/* 8 degrees to either side */
	p = place_tbl ;
	mtx_load_d( &stg28_mtx ) ;
	nlTranslate( p->pos.x, p->pos.y, p->pos.z ) ;
	mtx_rot_z( p->rz ) ;
	mtx_rot_y( p->ry ) ;
	mtx_rot_x( p->rx + ang ) ;
	put_lit( stg28_obj[OBJ_ROPE] ) ;

	mtx_load_d( &stg28_mtx ) ;
	rock_put( put_lit ) ;
	stg_light_put() ;
	nlPopMatrix( 1 ) ;

	if( game_hold == 0 ) {
		step_brook ++ ;
		if( step_brook >= BROOK_MAX * 4 ) step_brook = 0 ;
		step = step_spray ;
		i = SPRAY_OBJ_MAX ;
		while( i ) {
			( *step ) ++ ;
			if( *step >= SPRAY_MAX * 4 ) *step = 0 ;
			step ++ ;
			i = i - 1 ;
		}
		step = step_fall ;
		i = FALL_OBJ_MAX ;
		while( i ) {
			( *step ) ++ ;
			if( *step >= FALL_MAX * 4 ) *step = 0 ;
			step ++ ;
			i -- ;
		}
		wave_ang = ( wave_ang + DEG( 12 ) ) & 0xFFFF ;
		wave_ang2 = ( wave_ang2 + DEG( 3 ) ) & 0xFFFF ;
		rope_ang = ( rope_ang + DEG( 4 ) ) & 0xFFFF ;
	}
}

/* give a model's strips the texture of the frame. TEX_BROOK2 is asked for, and has no arm:
   tex_brook2 is never shown, and those models get the one before's, tex_brook's frame. */
static Sint32 stg28_tex_step( Sint32 *obj, Sint32 kind, Sint32 no )
{
	STG_STRIP *p, *s ;
	Uint32 adr ;

	p = OBJ_STRIP( obj ) ;
	while( p->pcw ) {
		s = p ;
		p = s + 1 ;
		if( kind == TEX_BROOK ) adr = tex_brook[step_brook / 4] ;
		else if( kind == TEX_FALL ) adr = tex_fall[step_fall[no] / 4] ;
		else if( kind == TEX_SPRAY ) adr = tex_spray[step_spray[no] / 4] ;
		STG_TEX_SET( s, adr ) ;
		STG_STRIP_SKIP( p, s ) ;
	}
	return -1 ;
}

static void stg28_fog( void )
{
	Float *p ;
	Sint32 i, start, end ;

	p = fog_table ;
	end = 100 ;
	start = 0 ;
	fog_busy = 1 ;
	fog_color = 0 ;
	STG_FOG_TABLE( p, i, start, end ) ;
	fog_density = 25000.0f ;
	fog_busy = 0 ;
}

static void leaf_init( LEAF *p )
{
	Float width ;

	if( p->no < LEAF_NEAR ) {
		p->pos.x = ( nlRandom() - 0.5f ) * 25.0f ;
		p->pos.y = 10.0f ;
		p->pos.z = ( nlRandom() - 0.5f ) * 25.0f ;
	}
	else {
		p->pos.x = ( nlRandom() - 0.5f ) * 50.0f ;
		p->pos.y = 10.0f ;
		p->pos.z = ( nlRandom() - 0.5f ) * 50.0f ;
	}
	p->vy = -0.03f - 0.05f * nlRandom() ;
	p->sway = -( p->vy * 10.0f ) ;
	p->ang = nlRand() ;
	p->ang_add = nlRand() & 0x200 ;
	p->rx = nlRand() ;
	p->ry = nlRand() ;
	p->rz = nlRand() ;
	p->kind = nlRand() % 2 ;
}

/* the leaves; while the game is held, player 2's lever turns the wind */
static void leaf_main( void )
{
	LEAF *p ;
	Sint32 i ;
	VECTOR v ;

	if( game_hold == 0 ) {
		p = leaf ;
		i = LEAF_MAX ;
		while( i ) {
			if( p->pos.y < -1.0f ) leaf_init( p ) ;
			else {
				p->pos.x += wind.x ;
				p->pos.y += p->vy ;
				p->pos.z += wind.z ;
				p->ang += p->ang_add ;
			}
			p ++ ;
			i -- ;
		}
	}
	else {
		if( key[1].on & KEY_UP ) wind.z += 0.001f ;
		if( key[1].on & KEY_DOWN ) wind.z -= 0.001f ;
		if( key[1].on & KEY_LEFT ) wind.x += 0.001f ;
		if( key[1].on & KEY_RIGHT ) wind.x -= 0.001f ;
		nlLocate( 30, 30 ) ;
		nlPrintf( "x = %f\n", wind.x ) ;
		nlPrintf( "z = %f\n", wind.z ) ;
	}
	p = leaf ;
	i = LEAF_MAX ;
	while( i ) {
		v.x = p->pos.x + p->sway * nlSin( p->ang ) ;
		mtx_load_d( &view_mtx ) ;
		v.y = p->pos.y ;
		v.z = p->pos.z ;
		nlTranslateV( &v ) ;
		mtx_rot_z( p->rz ) ;
		mtx_rot_y( p->ry ) ;
		mtx_rot_x( p->rx ) ;
		if( p->kind ) obj_put_lit( stg28_obj[OBJ_LEAF2] ) ;
		else obj_put_lit( stg28_obj[OBJ_LEAF1] ) ;
		p ++ ;
		i -- ;
	}
}

static void stg28_shadow( void )
{
	nlObjPutMvSetIntensity( 120 ) ;
	mtx_load_d( &stg28_mtx ) ;
	nlObjPutMvClosedVolume( stg28_obj[OBJ_SHADOW1] ) ;
	nlObjPutMvClosedVolume( stg28_obj[OBJ_SHADOW2] ) ;
	nlObjPutMvClosedVolume( stg28_obj[OBJ_SHADOW3] ) ;
	nlObjPutMvClosedVolume( stg28_obj[OBJ_SHADOW4] ) ;
	nlObjPutMvClosedVolume( stg28_obj[OBJ_SHADOW5] ) ;
	nlObjPutMvClosedVolume( stg28_obj[OBJ_SHADOW6] ) ;
}
