/* Stage 22: an empty stage, for the title; and what flies, falls and shines in the scenes set in the garden
   (stage 18), with the wind the tengu's fan raises there. */
#include "types.h"
#include "sega.h"
#include "matrix.h"
#include "gamenow.h"
#include "model.h"
#include "chr_id.h"
#include "modelobj.h"
#include "stg.h"
#include "screen.h"
#include "conte.h"
#include "stg18.h"
#include "camera.h"
#include "line.h"
#include "plwork.h"
#include "stgnow.h"
#include "strip.h"
#include "angle.h"

#define UV_MAX		20
#define TEX_MAX		40
#define SKY_MAX		32			/* textures of the sky */
#define TRUNK_MAX	7
#define TRUNK_BREAK	308		/* the frame the trunk breaks */
#define SMOKE_MAX	51
#define BIT_MAX		120
#define BIT_NO_MAX	18
#define DUST_MAX	50
#define FAN_MOTION	111			/* the tengu swings its fan */
#define FAN_TIME	82
#define FAN_CUT		10			/* the frames before its end that show the cut */
#define WIND_TIME	90
#define LOOK_TIME	30			/* the bird looks this far ahead, to lean into its turns */

/* the fan's wind: a cut in the air, then a ring that grows, with dust */
#define FAN_NONE	0
#define FAN_SWING	1
#define FAN_WIND	2

/* the fan in a frame, for the replay */
#define REC_NEW		1
#define REC_NONE	2

/* the effects' models */
#define EFC_DUST	84
#define EFC_GLARE	143
#define EFC_SUN		144
#define EFC_RING	155

/* the scenes' models drawn by name: each scene has its own file, in the other stage slot */
enum {
	OBJ_BIRD,					/* SCENE_BLOSSOM: a bird of prey */
	OBJ_SKY,					/* SCENE_SKY */
	OBJ_FLOWER = 21,			/* SCENE_FLOWER: a plant's flower; see OBJ_STEM */
	OBJ_BURST1,					/* SCENE_BURST */
	OBJ_BURST2,
	OBJ_BURST3,					/* set up, not drawn */
	OBJ_TRUNK = 26,				/* SCENE_TRUNK: a tree's trunk, whole; see trunk_tbl */
	OBJ_STEM = 41,				/* the plant's */
	OBJ_LEAVES,
	OBJ_TEX_SKY = 49,			/* what holds the sky's textures */
	OBJ_CUT2 = 52,				/* the fan's cut: this one is set up, not drawn */
	OBJ_CUT1
} ;

/* a piece of what breaks */
typedef struct BIT {
	VECTOR	pos;			/* 0x00 */
	VECTOR	v;				/* 0x0C */
	Float	scale;			/* 0x18 */
	Sint32	no;				/* 0x1C: in bit_no */
} BIT;

typedef struct FAN {
	VECTOR	pos;			/* 0x00 */
	VECTOR	scale;			/* 0x0C */
	STG_UV	uv, uv2;		/* 0x18 */
	Float	alpha;			/* 0x28 */
	Uint16	ang;			/* 0x2C */
	Uint16	time;			/* 0x2E: the frames left */
	Uint8	state;			/* 0x30: FAN_ */
} FAN;

/* the dust the wind throws up, turning about its place as it goes out */
typedef struct DUST {
	VECTOR	pos;			/* 0x00 */
	VECTOR	v;				/* 0x0C */
	Float	r, r_add;		/* 0x18 */
	Uint16	ang, ang_add;	/* 0x20 */
	Uint16	time;			/* 0x24 */
} DUST;

/* the bird's way: curves of four points, each starting where the last ends */
typedef struct FLY_PATH {
	VECTOR	*pos;			/* 0x0 */
	Sint32	*time;			/* 0x4: the frames each takes, 0 at the end */
	Sint32	pos_max;		/* 0x8 */
} FLY_PATH;

typedef struct FLY {
	FLY_PATH	*path;		/* 0x00 */
	VECTOR	pos;			/* 0x04 */
	VECTOR	v;				/* 0x10 */
	Sint32	rx, ry, rz;		/* 0x1C */
	Sint32	stop;			/* 0x28 */
	Sint32	no;				/* 0x2C: the curve it is on */
	Sint32	cnt;			/* 0x30 */
	Sint32	unk_34;
	Uint8	on;				/* 0x38 */
} FLY;

static Sint32 **stg22_obj ;
static STG_UV uv[UV_MAX] ;
static Uint32 tex_tmp[TEX_MAX] ;
static Uint32 tex_sky[TEX_MAX] ;
static Uint16 sky_cnt ;
static VECTOR flower_pos ;
static Sint32 flower_ang ;
static Sint32 trunk_no ;
static BIT bit[BIT_MAX] ;
static VECTOR sun_pos ;
static Sint32 sun_ang ;
static Float sun_scale ;
static VECTOR burst_pos ;
static Float burst_speed ;
static Float burst_alpha ;
static FAN fan ;
static Uint16 motion_old ;
static DUST dust[DUST_MAX] ;
static Sint32 fan_pl ;
static Float cut_time ;				/* how far the cut has gone, 0 to 1 */
static VECTOR cut_pos[2] ;			/* where it is, and a hundredth later */
Uint16 fan_rec_no ;					/* the next frame of fan_rec */
static Uint16 rec_last ;			/* where the replay was a frame before */
static Uint8 fan_rec[REC_MAX] ;
static Uint8 *rec_now ;
static FLY fly ;
static Sint32 unk_0C2A449C[17] ;		/* never used; could be stg23.c's */

/* SCENE_TRUNK's trunk as it breaks: what is lit, and what is not */
static Sint32 trunk_tbl[TRUNK_MAX] = { 27, 28, 29, 30, 31, 32, 33 } ;

static Sint32 trunk_tbl2[TRUNK_MAX] = { 34, 35, 36, 37, 38, 39, 40 } ;

/* the smoke's models, by the frame */
static Sint32 smoke_no[SMOKE_MAX] = {
	107, 107, 107, 116, 116, 116, 117, 117, 117, 118, 118, 118,
	119, 119, 119, 120, 120, 120, 121, 121, 121, 122, 122, 122,
	123, 123, 123, 108, 108, 108, 109, 109, 109, 110, 110, 110,
	111, 111, 111, 112, 112, 112, 113, 113, 113, 114, 114, 114,
	115, 115, 115,
} ;

static Sint32 bit_no[BIT_NO_MAX] = { 2, 3, 4, 5, 6, 7, 8, 9, 10, 12, 13, 14, 15, 16, 17, 18, 20, 11 } ;

static VECTOR path_pos[13] = {
	{ 3.60829f, 2.7f, -2.62109f },
	{ 2.79706f, 2.8f, 2.92343f },
	{ -1.48614f, 2.3f, 4.36363f },
	{ -2.982f, 2.1f, -0.32809f },
	{ -0.98598f, 1.89999f, -2.92537f },
	{ 1.78434f, 2.1f, -4.33082f },
	{ 4.90145f, 2.2f, -1.57338f },
	{ 5.94892f, 1.7f, 7.19374f },
	{ 1.35854f, 1.9f, 10.51159f },
	{ -4.73255f, 2.4f, 4.61008f },
	{ -3.40439f, 2.49999f, -2.88965f },
	{ 1.21783f, 2.3f, -7.41125f },
	{ 7.54247f, 2.1f, 0.02505f },
} ;

static VECTOR path_pos2[4] = {
	{ -7.37426f, 14.09963f, 17.59081f },
	{ -0.92831f, 11.89972f, 20.4665f },
	{ 7.68403f, 10.09974f, 19.60118f },
	{ 11.66226f, 10.29978f, 14.06263f },
} ;

static VECTOR path_pos3[10] = {
	{ 13.29146f, 15.19993f, 30.09476f },
	{ -3.70751f, 12.69995f, 24.91994f },
	{ -4.85752f, 12.99993f, 42.55334f },
	{ 15.79823f, 14.59993f, 59.31216f },
	{ 34.1874f, 13.99996f, 50.4294f },
	{ 22.25545f, 11.89994f, 36.29423f },
	{ 5.85595f, 10.79992f, 45.42836f },
	{ 18.03103f, 9.49991f, 61.39064f },
	{ 48.83451f, 8.29994f, 59.95576f },
	{ 72.59219f, 7.19996f, 48.82653f },
} ;

static Sint32 path_time[5] = { 60, 60, 60, 60, 0 } ;

static Sint32 path_time2[2] = { 100, 0 } ;

static Sint32 path_time3[4] = { 205, 205, 205, 0 } ;

static FLY_PATH path = { path_pos, path_time, sizeof( path_pos ) / sizeof( path_pos[0] ) } ;

static FLY_PATH path2 = { path_pos2, path_time2, sizeof( path_pos2 ) / sizeof( path_pos2[0] ) } ;

static FLY_PATH path3 = { path_pos3, path_time3, sizeof( path_pos3 ) / sizeof( path_pos3[0] ) } ;

static FLY_PATH *path_tbl[3] = { &path, &path2, &path3 } ;

/* the way of the fan's cut, from the one that swings it */
static VECTOR cut_tbl[4] = {
	{ -0.33509007f, 1.17499f, 1.2017499f },
	{ 0.57583994f, 1.67499f, 0.08813f },
	{ -0.1081301f, 1.5749901f, -0.65817994f },
	{ -2.2001398f, 0.87499f, -0.18213f },
} ;

/* a place or a way; nothing reads it */
static VECTOR unk_0C1E6A24 = { 1.253f, -1.225f, -0.071f } ;

static void sky_tex_set( Sint32 *obj ) ;
static void bit_init( void ) ;
static void bit_main( void ) ;
static void fly_init( void ) ;
static void fly_move( void ) ;
static void fly_draw( void ) ;
static void cut_move( void ) ;
static void fan_set( void ) ;
static void ring_put( void ) ;
static void cut_draw( void ) ;
static void dust_set( DUST *p ) ;
static void dust_main( void ) ;

void stg22_init( Sint32 slot )
{
	Sint32 i ;

	stg22_obj = &stg_obj[slot][0] ;
	STG_LIGHT_INIT( 0.6f, 0xA00, 0x4800, 0.7f, 0.76f, 0.8f ) ;
	flower_pos.x = 0.0f ;
	flower_pos.y = 0.0f ;
	flower_pos.z = 0.0f ;
	flower_ang = 0 ;
	/* eight models of this stage's own file, which nothing draws */
	obj_repeat_set( stg22_obj[44] ) ;
	obj_repeat_set( stg22_obj[45] ) ;
	obj_repeat_set( stg22_obj[46] ) ;
	obj_repeat_set( stg22_obj[47] ) ;
	obj_repeat_set( stg22_obj[50] ) ;
	obj_repeat_set( stg22_obj[51] ) ;
	obj_repeat_set( stg22_obj[52] ) ;
	obj_repeat_set( stg22_obj[53] ) ;
	for( i = 0 ; i < UV_MAX ; i ++ ) {
		uv[i].u = 0.0f ;
		uv[i].v = 0.0f ;
	}
	stg22_fly_init() ;
}

void stg22_main( Sint32 slot )
{
	nlObjPutSetVtxColorMode( 1 ) ;
	stg22_obj = &stg_obj[slot][0] ;
	stg_light_put() ;
	switch( stg_bits ) {
	case 0:			/* does nothing */
		break ;
	}
}

void stg22_none( void )
{
}

/* have a model's strips seen from one side, the same for all */
#pragma inline( obj_turn_out )
static void obj_turn_out( Sint32 *obj )
{
	STG_STRIP *p ;

	if( obj == NULL || *obj == 0 ) return ;
	p = OBJ_STRIP( obj ) ;
	while( p->pcw ) {
		STG_STRIP_KIND( p )->cull = CULL_NEG ;
		STG_STRIP_STEP( p ) ;
	}
}

/* SCENE_BURST: a burst of light about the first player */
void stg22_burst( void )
{
	Float scale ;
	MATRIX m ;
	VECTOR v ;

	if( !scene_ready ) {
		obj_repeat_set( scene_obj[OBJ_BURST1] ) ;
		obj_repeat_set( scene_obj[OBJ_BURST2] ) ;
		obj_repeat_set( scene_obj[OBJ_BURST3] ) ;
		obj_turn_out( scene_obj[OBJ_BURST1] ) ;
		obj_turn_out( scene_obj[OBJ_BURST2] ) ;
		obj_turn_out( scene_obj[OBJ_BURST3] ) ;
		scene_ready = 1 ;
	}
	if( conte_time > 380 && conte_time < 440 ) {
		nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
		if( conte_time < 385 ) {
			scale = 0.35f ;
			burst_speed = -0.2f ;
			burst_alpha = 0.45f ;
		}
		else if( conte_time < 390 ) {
			if( !game_hold ) {
				burst_speed *= 0.9f ;
				burst_alpha *= 0.8f ;
			}
			scale = 0.35f ;
		}
		else {
			if( !game_hold ) {
				burst_speed *= 0.97f ;
				burst_alpha *= 0.92f ;
			}
			scale = 0.3f + ( conte_time - 390 ) * ( 0.3f * 0.01f ) ;
		}
		if( !game_hold ) {
			obj_uv_scroll( scene_obj[OBJ_BURST1], 0.0f, burst_speed, &uv[6] ) ;
			obj_uv_scroll( scene_obj[OBJ_BURST2], 0.0f, burst_speed, &uv[7] ) ;
			obj_uv_scroll( scene_obj[OBJ_BURST3], 0.0f, burst_speed, &uv[8] ) ;
			if( conte_time > 380 && conte_time < 390 ) {
				if( conte_time == 381 ) {
					burst_pos.x = pl_info[0].x - 0.5f ;
					burst_pos.y = 1.2f ;
					burst_pos.z = pl_info[0].z - 0.3f ;
				}
				else if( conte_time == 382 ) {
					burst_pos.x = pl_info[0].x - 0.3f ;
					burst_pos.y = 1.2f ;
					burst_pos.z = pl_info[0].z - 0.1f ;
				}
				else if( conte_time == 383 ) {
					burst_pos.x = pl_info[0].x - 0.1f ;
					burst_pos.y = 1.2f ;
					burst_pos.z = pl_info[0].z ;
				}
				else {
					burst_pos.x = pl_info[0].x + ( nlRandom() - 0.5f ) * 0.2f ;
					burst_pos.y = 1.2f + ( nlRandom() - 0.5f ) * 0.3f ;
					burst_pos.z = pl_info[0].z + ( nlRandom() - 0.5f ) * 0.2f ;
				}
				scale = 0.3f + ( nlRandom() - 0.5f ) * 0.1f ;
			}
			else {
				burst_pos.x = pl_info[0].x ;
				burst_pos.y = 1.2f ;
				burst_pos.z = pl_info[0].z ;
			}
		}
		nlObjPutSetVtxColorMode( 0 ) ;
		mtx_load_d( &view_mtx ) ;
		nlTranslate( burst_pos.x, burst_pos.y, burst_pos.z ) ;
		mtx_store( &m ) ;
		fade_color_set( 1.0f, 1.0f, 1.0f ) ;
		nlScale( scale * 0.8f, 0.7f, scale * 0.8f ) ;
		scale_set( 10.0f ) ;
		obj_put_lit_a( scene_obj[OBJ_BURST1], burst_alpha * 2.0f ) ;
		mtx_load_pref( &m ) ;
		fade_color_set( 0.01f, 0.01f, 0.01f ) ;
		nlScale( scale, 0.7f, scale ) ;
		scale_set( 10.0f ) ;
		obj_put_lit_a( scene_obj[OBJ_BURST2], burst_alpha * 1.0f ) ;
		mtx_load_d( &view_mtx ) ;
		nlTranslate( burst_pos.x, burst_pos.y + 0.05f, burst_pos.z ) ;
		fade_color_set( 0.01f, 0.01f, 0.01f ) ;
		nlScale( scale * 1.1f, 0.7f, scale * 1.1f ) ;
		scale_set( 10.0f ) ;
		obj_put_lit_a( scene_obj[OBJ_BURST1], burst_alpha * 1.3f ) ;
		mtx_load_d( &view_mtx ) ;
		nlTranslate( burst_pos.x, burst_pos.y - 0.05f, burst_pos.z ) ;
		fade_color_set( 1.0f, 1.0f, 1.0f ) ;
		nlScale( scale * 1.2f, 0.7f, scale * 1.2f ) ;
		scale_set( 10.0f ) ;
		obj_put_lit_a( scene_obj[OBJ_BURST1], burst_alpha ) ;
		mtx_load_pref( &m ) ;
		fade_color_set( 1.0f, 1.0f, 1.0f ) ;
		nlScale( scale * 1.3f, 0.7f, scale * 1.3f ) ;
		scale_set( 10.0f ) ;
		obj_put_lit_a( scene_obj[OBJ_BURST1], burst_alpha * 0.8f ) ;
		nlObjPutSetVtxColorMode( 1 ) ;
	}
}

/* the textures of the sky's model */
#pragma inline( sky_tex_get )
static void sky_tex_get( Sint32 *obj )
{
	STG_STRIP *p, *s ;
	Sint32 i ;

	i = 0 ;
	p = OBJ_STRIP( obj ) ;
	while( p->pcw ) {
		s = p ;
		p = s + 1 ;
		tex_tmp[i ++] = s->tcw & STG_TEX_ADR ;
		STG_STRIP_SKIP( p, s ) ;
	}
}

/* SCENE_SKY: the sky, which moves */
void stg22_sky( void )
{
	Sint32 i ;

	if( !scene_ready ) {
		sky_cnt = 0 ;
		sky_tex_get( scene_obj[OBJ_TEX_SKY] ) ;
		for( i = 0 ; i < SKY_MAX ; i ++ ) tex_sky[i] = tex_tmp[SKY_MAX - 1 - i] ;
		scene_ready = 1 ;
	}
	if( !game_hold ) {
		sky_cnt ++ ;
		if( sky_cnt >= SKY_MAX * 2 ) sky_cnt = 0 ;
	}
	sky_tex_set( scene_obj[OBJ_SKY] ) ;
	fade_color_set( 1.0f, 1.0f, 1.0f ) ;
	mtx_load_d( &view_mtx ) ;
	mtx_rot_y( cam_ang_y + 0x7E00 ) ;
	nlTranslate( 0.0f, 400.0f, 0.0f ) ;
	nlScale( 8.0f, 8.0f, 8.0f ) ;
	scale_set( 100.0f ) ;
	obj_put_lit( scene_obj[OBJ_SKY] ) ;
}

/* SCENE_FLOWER: a plant in the garden, with three flowers */
void stg22_flower( void )
{
	flower_pos.x = -4.899f ;
	flower_pos.y = 9.2095f ;
	flower_pos.z = -9.9286f ;
	flower_ang = 0x2100 ;
	mtx_load_d( &view_mtx ) ;
	nlTranslateV( &flower_pos ) ;
	nlTranslate( 0.0f, 1.0f, 0.0f ) ;
	mtx_rot_y( flower_ang ) ;
	obj_put_lit( scene_obj[OBJ_STEM] ) ;
	obj_put( scene_obj[OBJ_LEAVES] ) ;
	nlPushMatrix( NULL ) ;
	nlTranslate( -0.0583f, 0.4593f, -0.0058f ) ;
	mtx_rot_y( -0x5385 ) ;
	mtx_rot_x( 0x4956 ) ;
	obj_put_lit( scene_obj[OBJ_FLOWER] ) ;
	nlPopMatrix( 1 ) ;
	nlPushMatrix( NULL ) ;
	nlTranslate( -0.0482f, 0.4443f, 0.0108f ) ;
	mtx_rot_z( 0x71C7 ) ;
	mtx_rot_y( -0x55A2 ) ;
	mtx_rot_x( 0x9A95 ) ;
	nlScale( 0.8f, 0.8f, 0.8f ) ;
	obj_put_lit( scene_obj[OBJ_FLOWER] ) ;
	nlPopMatrix( 1 ) ;
	nlPushMatrix( NULL ) ;
	nlTranslate( -0.0073f, 0.4212f, 0.0308f ) ;
	mtx_rot_z( -0x8000 ) ;
	mtx_rot_y( -0x6C16 ) ;
	mtx_rot_x( 0xB8E3 ) ;
	nlScale( 0.8f, 0.8f, 0.8f ) ;
	obj_put_lit( scene_obj[OBJ_FLOWER] ) ;
	nlPopMatrix( 1 ) ;
}

static void sky_tex_set( Sint32 *obj )
{
	STG_STRIP *p, *s ;
	Uint32 adr ;

	p = OBJ_STRIP( obj ) ;
	while( p->pcw ) {
		s = p ;
		p = s + 1 ;
		adr = tex_sky[sky_cnt / 2] ;
		STG_TEX_SET( s, adr ) ;
		STG_STRIP_SKIP( p, s ) ;
	}
}

/* SCENE_TRUNK: a trunk before the camera, which breaks; a flash; and smoke */
void stg22_trunk( void )
{
	Float scale, alpha, dist, x, y ;
	Sint32 time ;

	stg_ambient = 0.9f ;
	stg_fade.r = 1.0f ;
	stg_fade.g = 1.0f ;
	stg_fade.b = 1.0f ;
	stg_light_put() ;
	fade_color_set( 0.73f, 0.73f, 0.65f ) ;
	if( conte_time < 294 ) ;		/* no trunk yet */
	else if( conte_time < TRUNK_BREAK ) {
		mtx_front_set2( 0.3f ) ;
		nlTranslate( 0.0f, 0.02f, 0.0f ) ;
		nlScale( 0.0295f, 0.0295f, 0.0295f ) ;
		obj_put_lit( scene_obj[OBJ_TRUNK] ) ;
		cam_view_set( 0 ) ;
	}
	else if( conte_time < 315 ) {
		if( conte_time == TRUNK_BREAK ) trunk_no = 0 ;
		mtx_front_set2( 0.3f ) ;
		nlTranslate( 0.0f, 0.02f, 0.0f ) ;
		nlScale( 0.0295f, 0.0295f, 1.0f ) ;
		obj_put_lit( scene_obj[trunk_tbl[trunk_no]] ) ;
		obj_put( scene_obj[trunk_tbl2[trunk_no]] ) ;
		cam_view_set( 0 ) ;
		if( !game_hold ) {
			trunk_no ++ ;
			if( trunk_no >= TRUNK_MAX ) trunk_no = TRUNK_MAX - 1 ;
		}
	}
	if( conte_time > 305 && conte_time < 318 ) {
		if( conte_time < 315 ) scale = 0.0223f + ( conte_time - 305 ) * 0.03f ;
		else scale = 0.3223f ;
		if( conte_time < 309 ) alpha = 0.999f ;
		else alpha = 0.8f - ( conte_time - 309 ) * 0.08f ;
		if( conte_time < TRUNK_BREAK ) dist = 0.4f ;
		else dist = 0.2f ;
		nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
		mtx_front_set2( dist ) ;
		mtx_scale_xy( scale, scale ) ;
		obj_put_lit_a( efc_obj[EFC_GLARE], alpha ) ;
		cam_view_set( 0 ) ;
		nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	}
	if( conte_time > 310 && conte_time < 370 ) {
		fade_color_set( 1.0f, 1.0f, 0.8f ) ;
		nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
		time = conte_time - 310 ;
		x = time * ( 0.4f / 60.0f ) ;
		y = -0.2f + time * ( 0.05f / 60.0f ) ;
		if( time < 10 ) {
			alpha = 0.99f ;
			scale = 0.3f + time * 0.03f ;
		}
		else {
			alpha = 0.99f - time * ( 0.99f / 50.0f ) ;
			scale = 0.57f + time * 0.01f ;
		}
		mtx_front_set2( 0.25f ) ;
		nlTranslate( x, y, 0.0f ) ;
		mtx_scale_xy( scale, scale ) ;
		obj_put_lit_a( efc_obj[smoke_no[time]], alpha ) ;
		x = -( time * ( 0.6f / 60.0f ) ) ;
		y = -0.2f + time * ( 0.2f / 60.0f ) ;
		if( time < 10 ) {
			alpha = 0.99f ;
			scale = 0.2f + time * 0.02f ;
		}
		else {
			alpha = 0.99f - time * ( 0.99f / 50.0f ) ;
			scale = 0.38f + time * 0.01f ;
		}
		mtx_front_set2( 0.26f ) ;
		nlTranslate( x, y, 0.0f ) ;
		mtx_scale_xy( scale, scale ) ;
		obj_put_lit_a( efc_obj[smoke_no[time]], alpha ) ;
		x = time * ( 0.3f / 60.0f ) ;
		y = time * ( 0.6f / 60.0f ) ;
		if( time < 10 ) {
			alpha = 0.99f ;
			scale = time * 0.03f ;
		}
		else {
			alpha = 0.99f - time * 0.0138f ;
			scale = 0.45f + time * 0.01f ;
		}
		mtx_front_set2( 0.26f ) ;
		nlTranslate( x, y, 0.0f ) ;
		mtx_scale_xy( scale, scale ) ;
		obj_put_lit_a( efc_obj[smoke_no[time]], alpha ) ;
		cam_view_set( 0 ) ;
	}
	stg_light_put() ;
}

/* the pieces of SCENE_TRUNK that fly at the camera */
void stg22_bit( void )
{
	if( conte_time == TRUNK_BREAK ) bit_init() ;
	if( conte_time > TRUNK_BREAK && conte_time < 320 ) bit_main() ;
}

/* move x away from 0 by d */
#define SPREAD( x, d ) \
	if( ( x ) < 0.0f ) ( x ) -= ( d ) ; \
	else ( x ) += ( d )

/* the splinters of the trunk: from the first fighter's forearm, towards the camera */
static void bit_init( void )
{
	BIT *p ;
	Sint32 i ;
	VECTOR pos, v ;

	pos.x = bone_pos[0][BONE_FOREARM][VEC_X] ;
	pos.y = bone_pos[0][BONE_FOREARM][VEC_Y] ;
	pos.z = bone_pos[0][BONE_FOREARM][VEC_Z] ;
	p = bit ;
	i = BIT_MAX ;
	while( i ) {
		p->pos.x = pos.x ;
		p->pos.y = pos.y ;
		p->pos.z = pos.z ;
		v.x = ( nlRandom() - 0.5f ) * 0.5f ;
		v.y = ( nlRandom() - 0.5f ) * 0.5f ;
		v.z = ( nlRandom() - 0.5f ) * 0.5f ;
		SPREAD( v.x, 0.07f ) ;
		SPREAD( v.y, 0.07f ) ;
		SPREAD( v.z, 0.07f ) ;
		p->v.x = cam_x - p->pos.x + v.x ;
		p->v.y = cam_y - p->pos.y + v.y ;
		p->v.z = cam_z - p->pos.z + v.z ;
		p->v.x *= 0.1f + nlRandom() * 0.05f ;
		p->v.y *= 0.1f + nlRandom() * 0.05f ;
		p->v.z *= 0.1f + nlRandom() * 0.05f ;
		p->scale = nlRandom() * 0.15f ;
		p->no = nlRand() % BIT_NO_MAX ;
		p ++ ;
		i -- ;
	}
}

static void bit_main( void )
{
	BIT *p ;
	Sint32 i ;
	MATRIX m ;
	VECTOR v[3] ;

	if( !game_hold ) {
		p = bit ;
		i = BIT_MAX ;
		while( i ) {
			p->pos.x += p->v.x ;
			p->pos.y += p->v.y ;
			p->pos.z += p->v.z ;
			p ++ ;
			i -- ;
		}
	}
	p = bit ;
	i = BIT_MAX ;
	while( i ) {
		mtx_load_d( &view_mtx ) ;
		nlTranslate( p->pos.x, p->pos.y, p->pos.z ) ;
		nlScale( p->scale, p->scale, p->scale ) ;
		obj_put_lit( scene_obj[bit_no[p->no]] ) ;
		p ++ ;
		i -- ;
	}
}

/* SCENE_BLOSSOM: the bird, round the blossom */
void stg22_fly( void )
{
	if( !game_hold ) fly_move() ;
	fly_draw() ;
}

#pragma inline( stg22_fly_init )
Sint32 stg22_fly_init( void )
{
	fly_init() ;
	return 1 ;
}

/* put the bird, p, at the start of its way, turned nowhere */
#define FLY_START( p ) \
	( p )->pos.x = ( p )->path->pos[0].x ; \
	( p )->pos.y = ( p )->path->pos[0].y ; \
	( p )->pos.z = ( p )->path->pos[0].z ; \
	( p )->v.x = ( p )->path->pos[1].x ; \
	( p )->v.y = ( p )->path->pos[1].y ; \
	( p )->v.z = ( p )->path->pos[1].z ; \
	( p )->v.x -= ( p )->pos.x ; \
	( p )->v.y -= ( p )->pos.y ; \
	( p )->v.z -= ( p )->pos.z ; \
	( p )->rx = 0 ; \
	( p )->ry = 0 ; \
	( p )->rz = 0 ; \
	( p )->stop = 0 ; \
	( p )->no = 0 ; \
	( p )->cnt = 0

static void fly_init( void )
{
	FLY *p ;

	p = &fly ;
	p->path = path_tbl[0] ;
	FLY_START( p ) ;
	p->on = 0 ;
}

Sint32 stg22_fly_start( Sint32 no )
{
	FLY *p ;

	p = &fly ;
	if( no >= 0 ) p->path = path_tbl[no] ;
	FLY_START( p ) ;
	p->on = 1 ;
	return 1 ;
}

Sint32 stg22_fly_end( void )
{
	FLY *p ;

	p = &fly ;
	p->on = 0 ;
	return 1 ;
}

/* the four points of a curve, from q on, into c */
#define CURVE_GET( c, q ) \
	( c ).p0.x = ( q )->x ; \
	( c ).p0.y = ( q )->y ; \
	( c ).p0.z = ( q )->z ; \
	( q ) ++ ; \
	( c ).p1.x = ( q )->x ; \
	( c ).p1.y = ( q )->y ; \
	( c ).p1.z = ( q )->z ; \
	( q ) ++ ; \
	( c ).p2.x = ( q )->x ; \
	( c ).p2.y = ( q )->y ; \
	( c ).p2.z = ( q )->z ; \
	( q ) ++ ; \
	( c ).p3.x = ( q )->x ; \
	( c ).p3.y = ( q )->y ; \
	( c ).p3.z = ( q )->z

/* move the bird along its curves, leaning into the turn that comes LOOK_TIME frames ahead */
static void fly_move( void )
{
	FLY *p ;
	VECTOR *q ;
	Float t ;
	Sint32 i, ang, ang2 ;
	FLY next ;
	CURVE_POS c ;

	p = &fly ;
	if( p->on ) {
		if( p->stop ) return ;
		if( p->path->pos_max / 3 == 0 ) return ;
		if( p->path->time[p->no] ) t = ( Float )p->cnt / ( Float )p->path->time[p->no] ;
		else {
			t = 0.0f ;
			p->on = 0 ;
		}
		q = &p->path->pos[p->no * 3] ;
		CURVE_GET( c, q ) ;
		c.t1 = 0.33f ;
		c.t2 = 0.67f ;
		c.t = t ;
		curve_pos( &c ) ;
		p->v.x = c.now.x - p->pos.x ;
		p->v.y = c.now.y - p->pos.y ;
		p->v.z = c.now.z - p->pos.z ;
		p->ry = fatan2( p->v.x, p->v.z ) ;
		p->pos.x = c.now.x ;
		p->pos.y = c.now.y ;
		p->pos.z = c.now.z ;
		next.cnt = p->cnt ;
		next.no = p->no ;
		for( i = LOOK_TIME ; i ; i -- ) {
			next.cnt ++ ;
			if( next.cnt >= p->path->time[next.no] ) {
				next.cnt = 0 ;
				next.no ++ ;
				if( next.no > p->path->pos_max ) next.no = 0 ;		/* it counts points, not curves: past the last curve the look ahead runs on */
			}
		}
		if( p->path->time[next.no] ) t = ( Float )next.cnt / ( Float )p->path->time[next.no] ;
		else t = 0.0f ;
		q = &p->path->pos[next.no * 3] ;
		CURVE_GET( c, q ) ;
		c.t = t ;
		curve_pos( &c ) ;
		ang = fatan2( p->v.x, p->v.z ) ;
		ang2 = fatan2( c.now.x - p->pos.x, c.now.z - p->pos.z ) ;
		ang2 -= ang ;
		ang2 &= 0xFFFF ;
		if( ang2 > 0x8000 ) ang2 += -0x10000 ;
		ang2 = ang2 * ( ( Float )DEG( 150 ) / 0x8000 ) ;
		p->rz = -ang2 ;
		p->rz = MIN( p->rz, DEG( 60 ) ) ;
		p->rz = MAX( p->rz, -DEG( 60 ) ) ;
		p->cnt ++ ;
		if( p->cnt >= p->path->time[p->no] ) {
			p->cnt = 0 ;
			p->no ++ ;
			if( p->no > p->path->pos_max ) {
				p->no = 0 ;
				p->on = 0 ;
			}
		}
	}
}

static void fly_draw( void )
{
	FLY *p ;
	Sint32 *obj ;

	p = &fly ;
	obj = scene_obj[OBJ_BIRD] ;
	if( p->on ) {
		mtx_load_d( &view_mtx ) ;
		nlTranslate( p->pos.x, p->pos.y, p->pos.z ) ;
		mtx_rot_y( p->ry ) ;
		mtx_rot_z( p->rz ) ;
		nlScale( 0.125f, 0.125f, 0.125f ) ;
		obj_put_lit( obj ) ;
	}
}

/* SCENE_SUN: the sun, and its flare in the lens */
void stg22_sun( void )
{
	VECTOR v, pos, light ;
	Sint32 ang ;
	Float len, r, s, a, a2, a3, bright, d1, d2, d3, d4, d5 ;

	light.x = 5.5f ;
	light.y = 7.0f ;
	light.z = -9.1f ;
	if( conte_time < 113 ) {
		sun_pos.x = 47.5f ;
		sun_pos.y = 43.6f ;
		sun_pos.z = -78.9f ;
	}
	else if( conte_time < 146 ) {
		sun_pos.x = 47.5f - ( conte_time - 113 ) * 0.1727273f ;
		sun_pos.y = 43.6f + ( conte_time - 113 ) * 0.006060629f ;
		sun_pos.z = -78.9f ;
	}
	else {
		sun_pos.x = 84.4f ;
		sun_pos.y = 73.6f ;
		sun_pos.z = -78.9f ;
	}
	if( conte_time < 170 ) {
		sun_ang = 0 ;
		sun_scale = 1.0f ;
	}
	else if( conte_time < 190 ) {
		sun_ang = 0x1100 ;
		sun_scale = 1.0f ;
	}
	else if( conte_time < 210 ) {
		sun_ang = 0x1100 + ( 190 - conte_time ) * 0xF3 ;
		sun_scale = 1.0f + ( conte_time - 190 ) * 0.05f ;
	}
	else {
		sun_ang = 0xFD00 ;
		sun_scale = 2.0f ;
	}
	if( conte_time > 145 && conte_time < 158 ) {
		bright = 1.0f - ( conte_time - 145 ) * 0.2f ;
		if( 0.0f > bright ) bright = 0.0f ;
	}
	else bright = 1.0f ;
	ang = ( cam_ang_y + sun_ang ) & 0xFFFF ;
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	v.x = light.x - cam_x ;
	v.y = light.y - cam_y ;
	v.z = light.z - cam_z ;
	len = nlScalor( &v ) ;

	mtx_load_d( &view_mtx ) ;
	nlTranslateV( &sun_pos ) ;
	mtx_rot_y( cam_ang_y ) ;
	mtx_rot_x( -cam_ang_x ) ;
	mtx_scale_xy( 10.0f, 10.0f ) ;
	scale_set( 10.0f ) ;
	obj_put_lit_a( efc_obj[EFC_SUN], 0.7f ) ;

	FLARE_PLACE( 0.5f ) ;
	s = 0.4f + 0.8f * nlCos( ang ) ;
	a = 0.8f + 0.1f * nlRandom() ;
	mtx_scale_xy( s * 0.02f, s * 0.02f ) ;
	obj_put_lit_a( efc_obj[EFC_GLARE], a * bright ) ;

	a2 = 0.55f + 0.25f * nlRandom() ;
	FLARE_DIST( d1, 0.02f, 0.04f, 2.5f ) ;
	FLARE_PLACE( 0.49f ) ;
	mtx_rot_z( ang + 0x8000 ) ;
	FLARE_PUT( EFC_GHOST_SOFT, d1, 0.02f, bright * a2 ) ;
	FLARE_PUT( EFC_GHOST_SOFT, -d1, 0.02f, bright * a2 * 0.3f ) ;

	FLARE_DIST( d2, 0.025f, 0.06f, 2.5f ) ;
	FLARE_PLACE( 0.48f ) ;
	mtx_rot_z( ang + 0x8000 ) ;
	FLARE_PUT( EFC_GHOST, d2, 0.02f, bright * a2 * 0.7f ) ;
	FLARE_PUT( EFC_GHOST, -d2, 0.03f, bright * a2 * 0.3f ) ;

	FLARE_DIST( d3, 0.04f, 0.15f, 2.5f ) ;
	FLARE_PLACE( 0.47f ) ;
	mtx_rot_z( ang + 0x8000 ) ;
	FLARE_PUT( EFC_GHOST_RAINBOW, d3, 0.02f, bright * a2 ) ;
	FLARE_PUT( EFC_GHOST_RAINBOW, -d3, 0.02f, bright * a2 * 0.3f ) ;

	a3 = 0.55f + 0.25f * nlRandom() ;
	FLARE_DIST( d4, 0.06f, 0.25f, 2.5f ) ;
	FLARE_PLACE( 0.46f ) ;
	mtx_rot_z( ang + 0x8000 ) ;
	FLARE_PUT( EFC_GHOST, d4, sun_scale * 0.01f, bright * a3 * 0.5f ) ;

	FLARE_DIST( d5, 0.06f, 0.28f, 2.5f ) ;
	FLARE_PLACE( 0.45f ) ;
	mtx_rot_z( ang + 0x8000 ) ;
	FLARE_PUT( EFC_GHOST_RING, d5, sun_scale * 0.03f, bright * a3 ) ;
}

/* where the fan's cut is, and where it goes next */
static void cut_move( void )
{
	Sint32 i ;
	Uint16 n ;
	Float t, s ;
	VECTOR *q ;
	CURVE_POS c ;

	if( fan.time >= FAN_CUT ) {
		cut_pos[0].x = 0.0f ;
		cut_pos[0].y = 0.0f ;
		cut_pos[0].z = 0.0f ;
	}
	else {
		cut_time = 1.0f - fan.time * 0.1f ;
		for( i = 0 ; i < 2 ; i ++ ) {
			t = cut_time + i * 0.01f ;
			n = ( Sint32 )t * 3 ;
			s = nlFraction( t ) ;
			q = &cut_tbl[n] ;
			CURVE_GET( c, q ) ;
			c.t1 = 0.33f ;
			c.t2 = 0.67f ;
			c.t = s ;
			curve_pos( &c ) ;
			cut_pos[i].x = c.now.x ;
			cut_pos[i].y = c.now.y ;
			cut_pos[i].z = c.now.z ;
		}
	}
}

/* the tengu's fan: its cut, its wind, and the frames a replay needs */
void stg22_fan( void )
{
	if( pl_info[0].chr == BANKOTSUBOU ) fan_pl = 0 ;
	else if( pl_info[1].chr == BANKOTSUBOU ) fan_pl = 1 ;
	else return ;
	if( fight_stat == FS_START && fight_stat_old != FS_START ) {
		motion_old = 0 ;
		fan.state = FAN_NONE ;
		fan_on = 0 ;
	}
	if( fight_stat != FS_REPLAY ) {
		if( pl_info[fan_pl].motion != FAN_MOTION ) {
			motion_old = 0 ;
			fan.state = FAN_NONE ;
		}
		if( motion_old != FAN_MOTION && pl_info[fan_pl].motion == FAN_MOTION ) {
			fan_set() ;
			fan_rec[fan_rec_no] = REC_NEW ;
			fan_on = 1 ;
		}
		else if( fan.state == FAN_NONE ) fan_rec[fan_rec_no] = REC_NONE ;
		else fan_rec[fan_rec_no] = 0 ;
		fan_rec_no = ( fan_rec_no + 1 ) % REC_MAX ;
	}
	else {
		rec_now = &fan_rec[( fan_rec_no + replay_frame ) % REC_MAX] ;
		if( replay_frame == ( rec_last + 1 ) % REC_MAX ) {
			if( *rec_now == REC_NEW ) fan_set() ;
		}
		if( rec_last == ( replay_frame + 1 ) % REC_MAX ) fan.state = FAN_NONE ;
		if( *rec_now == REC_NONE ) fan.state = FAN_NONE ;
		rec_last = replay_frame ;
	}
	switch( fan.state ) {
	case FAN_NONE :
		break ;
	case FAN_SWING :
		if( !game_hold ) fan.time -- ;
		if( fan.time ) {
			cut_move() ;
			cut_draw() ;
		}
		if( !fan.time ) {
			fan.time = WIND_TIME ;
			fan.state = FAN_WIND ;
		}
		break ;
	case FAN_WIND :
		if( fan.time ) {
			ring_put() ;
			dust_main() ;
		}
		if( !game_hold ) fan.time -- ;
		if( fan.time == 0 ) fan.state = FAN_NONE ;
		break ;
	}
	motion_old = pl_info[fan_pl].motion ;
	if( fan_on ) replay_off_now = 1 ;
}

/* begin the fan's wind: the ring a unit from the tengu toward the other fighter, and the dust */
static void fan_set( void )
{
	DUST *p ;
	Sint32 i ;
	Float len ;
	VECTOR v ;

	fan.pos.x = bone_pos[fan_pl][BONE_WAIST][VEC_X] ;
	fan.pos.y = 1.3f ;
	fan.pos.z = bone_pos[fan_pl][BONE_WAIST][VEC_Z] ;
	v.x = bone_pos[fan_pl ^ 1][BONE_WAIST][VEC_X] - fan.pos.x ;
	v.y = 0.0f ;
	v.z = bone_pos[fan_pl ^ 1][BONE_WAIST][VEC_Z] - fan.pos.z ;
	len = nlScalor( &v ) ;
	fan.pos.x = fan.pos.x + v.x * 1.0f / len ;
	fan.pos.z = fan.pos.z + v.z * 1.0f / len ;
	fan.scale.x = 0.6f ;
	fan.scale.y = 0.6f ;
	fan.scale.z = 3.6f ;
	fan.uv.u = 0.0f ;
	fan.uv.v = 0.0f ;
	fan.uv2.u = 0.0f ;
	fan.uv2.v = 0.0f ;
	fan.alpha = 0.7f ;
	fan.ang = 0 ;
	fan.time = FAN_TIME ;
	fan.state = FAN_SWING ;
	p = dust ;
	i = DUST_MAX ;
	while( i ) {
		p->time = 0 ;
		p ++ ;
		i -- ;
	}
}

/* the ring of wind, which grows and fades */
static void ring_put( void )
{
	obj_repeat_set( scene_obj[OBJ_CUT2] ) ;
	obj_repeat_set( scene_obj[OBJ_CUT1] ) ;
	if( !game_hold ) {
		fan.scale.x += 0.5f ;
		fan.scale.y += 0.5f ;
		fan.scale.z += 0.0f ;
		fan.alpha -= 0.05f ;
	}
	obj_uv_scroll( efc_obj[EFC_RING], 0.0f, 0.06f, &fan.uv ) ;
	obj_uv_scroll( scene_obj[OBJ_CUT1], 0.0f, 0.06f, &fan.uv2 ) ;
	fan.ang += 0x1000 ;
	if( fan.time > WIND_TIME - 10 && fan.time < WIND_TIME ) {
		fade_color_set( 1.0f, 1.0f, 1.0f ) ;
		nlObjPutSetVtxColorMode( 0 ) ;
		nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_COLOR ) ;
		mtx_load_d( &view_mtx ) ;
		nlTranslate( fan.pos.x, fan.pos.y + 1.039f, fan.pos.z ) ;
		mtx_rot_x( 0x4000 ) ;
		mtx_rot_z( fan.ang ) ;
		nlScale( fan.scale.x + 2.41f, fan.scale.y + 2.42f, fan.scale.z - 2.57f ) ;
		scale_set( 100.0f ) ;
		obj_put_lit_a( efc_obj[EFC_RING], fan.alpha ) ;
		nlObjPutSetVtxColorMode( 1 ) ;
	}
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
}

#pragma inline( vec_sub )
static void vec_sub( VECTOR *a, VECTOR *b, VECTOR *out )
{
	out->x = a->x - b->x ;
	out->y = a->y - b->y ;
	out->z = a->z - b->z ;
}

/* the cut, drawn the way it goes */
static void cut_draw( void )
{
	VECTOR v, pos ;
	MATRIX m ;
	Float a ;
	VECTOR *p, *q ;

	obj_repeat_set( scene_obj[OBJ_CUT2] ) ;
	if( !game_hold ) obj_uv_scroll( scene_obj[OBJ_CUT2], 0.0f, -0.1f, &fan.uv ) ;
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	nlObjPutSetVtxColorMode( 0 ) ;
	fade_color_set( 1.0f, 1.0f, 1.0f ) ;
	if( fan.time < FAN_CUT ) {
		nlUnitMatrix() ;
		mtx_store( &m ) ;
		p = &v ;
		q = &cut_pos[0] ;
		p->x = cut_pos[1].x - q->x ;
		p->y = cut_pos[1].y - q->y ;
		p->z = cut_pos[1].z - q->z ;
		nlVoidUnitVector( p ) ;
		m.m[2][0] = p->x ;
		m.m[2][1] = p->y ;
		m.m[2][2] = p->z ;
		a = 0.69f - fan.time * 0.07f ;
		mtx_load_d( &view_mtx ) ;
		nlTranslateV( PL_PLACE( fan_pl ) ) ;
		mtx_rot_y( pl_info[fan_pl].ang ) ;
		nlTranslateV( &cut_pos[0] ) ;
		mtx_mul_pref( &m ) ;
		nlPushMatrix( NULL ) ;
		nlScale( -0.44f, -0.08f, 0.71f ) ;
		scale_set( 100.0f ) ;
		obj_put_lit_a( scene_obj[OBJ_CUT1], a ) ;
		nlPopMatrix( 1 ) ;
		nlPushMatrix( NULL ) ;
		nlTranslate( 0.2f, 0.1f, 0.3f ) ;
		nlScale( -0.44f, -0.08f, 0.71f ) ;
		scale_set( 100.0f ) ;
		obj_put_lit_a( scene_obj[OBJ_CUT1], a ) ;
		nlPopMatrix( 1 ) ;
	}
	nlObjPutSetVtxColorMode( 1 ) ;
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
}

static void dust_set( DUST *p )
{
	p->pos.x = fan.pos.x ;
	p->pos.y = 0.0f ;
	p->pos.z = fan.pos.z ;
	p->v.x = 0.0f ;
	p->v.y = 0.05f + nlRandom() * 0.08f ;
	p->v.z = 0.0f ;
	p->r = 0.2f ;
	p->r_add = 0.3f + nlRandom() * 0.3f ;
	p->ang = nlRand() * 2 ;
	p->ang_add = nlRand() % 256 ;
	p->time = nlRand() % 3 + 60 ;
}

/* the dust the ring of wind raises: five more every other frame, each going up and round in a growing ring */
static void dust_main( void )
{
	Sint32 i, n ;
	DUST *p ;
	Float a ;
	VECTOR pos ;

	if( fan.time > WIND_TIME - 10 && fan.time <= WIND_TIME ) {
		n = WIND_TIME - fan.time ;
		if( n % 2 ) {
			p = &dust[n * 5] ;
			i = 5 ;
			while( i ) {
				dust_set( p ) ;
				p ++ ;
				i -- ;
			}
		}
	}
	if( !game_hold ) {
		p = dust ;
		i = DUST_MAX ;
		while( i ) {
			if( p->time ) {
				p->pos.x += p->v.x ;
				p->pos.y += p->v.y ;
				p->pos.z += p->v.z ;
				p->ang += p->ang_add ;
				p->r += p->r_add ;
				p->time -- ;
			}
			p ++ ;
			i -- ;
		}
	}
	fade_color_set( 0.9f, 1.0f, 1.0f ) ;
	p = dust ;
	i = DUST_MAX ;
	while( i ) {
		if( p->time && p->time <= 60 ) {
			a = p->time * ( 0.999f * ( 1.0f / 60.0f ) ) ;
			mtx_load_d( &view_mtx ) ;
			pos.x = p->pos.x + p->r * fsca_cos( p->ang ) ;
			pos.y = p->pos.y ;
			pos.z = p->pos.z + p->r * fsca_sin( p->ang ) ;
			nlTranslateV( &pos ) ;
			mtx_rot_y( cam_ang_y ) ;
			mtx_rot_x( -cam_ang_x ) ;
			mtx_scale_xy( 5.0f, 5.0f ) ;
			scale_set( 5.0f ) ;
			obj_put_lit_a( efc_obj[EFC_DUST], a ) ;
		}
		p ++ ;
		i -- ;
	}
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
}
