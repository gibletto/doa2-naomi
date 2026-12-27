/* Stage 18: the garden by the water, stage 28's by another light, and the scenes set in it. Its textures
   step frame by frame and its sky and clouds scroll; a scene has the storm, with its rain and lightning. */
#include "types.h"
#include "system.h"
#include "sega.h"
#include "matrix.h"
#include "gamenow.h"
#include "chr_id.h"
#include "modelobj.h"
#include "stg.h"
#include "conte.h"
#include "screen.h"
#include "stg22.h"
#include "camera.h"
#include "light.h"
#include "plwork.h"
#include "stgnow.h"
#include "strip.h"
#include "angle.h"

extern Uint32 color_step() ;		/* screen.c's, called here with no prototype */

#define ASH_MAX		300
#define ASH_NEAR	225		/* the flakes before this one fall in the middle */
#define SCROLL_MAX	7
#define BROOK_MAX	16		/* textures of a brook */
#define SPRAY_MAX	10
#define FALL_MAX	8
#define BURST_MAX	20
#define SPRAY_OBJ_MAX	5
#define FALL_OBJ_MAX	5
#define ROCK_MAX	10
#define STG18_SET_MAX		41
#define PAL_MAX		16
#define PAL_OBJ_MAX	4
#define FLASH_MAX	18
#define SPARK_MAX	15
#define FOG_COLOR	0x49FF
#define OBJ_FLARE	48		/* in scene_obj, the scenes' models */
#define STORM_FLASH	530		/* the frame of SCENE_STORM when the lightning strikes */

/* the textures that step: of the brooks, the falls and the spray at their feet */
#define TEX_BROOK	0
#define TEX_FALL	1
#define TEX_SPRAY	2

/* the models of the stage's file that are drawn by name */
enum {
	OBJ_TEX_FALL,				/* what holds the textures that step */
	OBJ_TEX_BROOK,
	OBJ_TEX_SPRAY,
	OBJ_SET_LIT = 8,			/* the first of the garden, which sets the light for set_no's */
	OBJ_CLOUD1 = 41,			/* the clouds, which scroll as the sky does */
	OBJ_CLOUD2,
	OBJ_CLOUD3,
	OBJ_CLOUD4,
	OBJ_CLOUD5,
	OBJ_CLOUD6,
	OBJ_BROOK1 = 61,			/* the brooks */
	OBJ_BROOK2,
	OBJ_BROOK3,
	OBJ_BROOK4,
	OBJ_BLOSSOM1 = 69,			/* branches in blossom */
	OBJ_BLOSSOM2,				/* a branch that hangs, at two places */
	OBJ_SHADOW1 = 73,			/* volumes that cast a shadow */
	OBJ_SHADOW2,
	OBJ_SHADOW3,
	OBJ_SHADOW4,
	OBJ_SHADOW5,
	OBJ_ROPE,					/* a rope with paper strips; see place_tbl */
	OBJ_SKY,
	OBJ_SKY2,					/* the evening's: set up, not drawn */
	OBJ_SIDE1 = 93,				/* left out where the camera looks the other way */
	OBJ_SIDE2,
	OBJ_TEX_BURST = 104,
	OBJ_BURST1,
	OBJ_BURST2,
	OBJ_CRAG,					/* a crag; see scene_crag */
	OBJ_SPARK,
	OBJ_RAIN2,
	OBJ_RAIN1 = 114
} ;

typedef struct ASH {
	VECTOR	pos;			/* 0x00 */
	VECTOR	v;				/* 0x0C */
	Uint16	time;			/* 0x18 */
	Uint16	no;				/* 0x1A */
} ASH;

/* a hit's burst, which grows and fades */
typedef struct BURST {
	Float	scale;			/* 0x0 */
	Uint8	step;			/* 0x4: its texture */
	Uint16	time;			/* 0x6: the frames left */
} BURST;

/* a streak of its light, which turns */
typedef struct SPARK {
	Sint32	rz, rz_add;		/* 0x00 */
	Float	sx, sy;			/* 0x08 */
	Sint16	time;			/* 0x10 */
} SPARK;

#pragma aligndata8( stg18_mtx )
static MATRIX stg18_mtx ;
static Uint32 tex_tmp[30] ;
static Uint32 tex_brook[BROOK_MAX] ;
static Uint32 tex_fall[FALL_MAX] ;
static Uint32 tex_spray[SPRAY_MAX] ;
static Uint8 step_brook ;
static Uint8 step_spray[SPRAY_OBJ_MAX] ;
static Uint8 step_fall[FALL_OBJ_MAX] ;
static Sint32 wave_ang ;
static Sint32 rope_ang ;
static STG_UV scroll_uv[SCROLL_MAX] ;
static Sint32 fog_far ;				/* the fog's colour, 0 in the dark scenes */
static Uint8 rope_on ;					/* the rope is drawn */
Uint8 scene_ready ;
static STG_UV rain_uv[2] ;
static Uint16 flash_time ;				/* the lightning's frames left */
static ASH ash[ASH_MAX] ;			/* set up, but nothing moves or draws them */
static Uint32 tex_burst[BURST_MAX] ;
static Sint32 unk_0C29BF90[10] ;		/* nothing uses it */
static VECTOR burst_pos ;
static BURST burst ;
static Uint8 unk_0C29BFCC ;			/* only ever cleared */
static SPARK spark[SPARK_MAX] ;
static Uint16 flare_time ;
static Float rock_y ;
Uint8 fan_on ;
static Sint32 **stg18_obj ;
Sint32 **garden_obj ;
Sint32 **scene_obj ;				/* the other slot's stage file: the scenes' models */

/* the bolt of lightning, by the frames left */
static Sint32 bolt_no[FLASH_MAX + 1] = {
	119, 119, 119, 119, 119, 119, 119, 119, 119, 119, 119, 119, 119,
	119, 119, 119, 118, 117, 116,
} ;

/* the rocks' light */
static MODEL_LIGHT rock_light[ROCK_MAX] = {
	{ { -0.395f, 0.383f, -0.835f }, 0.5f },
	{ { 0.62f, 0.383f, -0.685f }, 0.8f },
	{ { 0.62f, 0.383f, -0.685f }, 0.5f },
	{ { 0.62f, 0.383f, -0.685f }, 0.5f },
	{ { -0.772f, 0.049f, -0.634f }, 0.8f },
	{ { 0.57f, -0.29f, -0.769f }, 0.5f },
	{ { 0.57f, -0.29f, -0.769f }, 0.5f },
	{ { 0.0f, 0.243f, -0.97f }, 0.8f },
	{ { 0.0f, 0.243f, -0.97f }, 0.4f },
	{ { 0.093f, 0.773f, 0.628f }, 0.5f },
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

/* a colour for each of scroll_no's; nothing reads them */
static COLOR_F scroll_color[SCROLL_MAX] = {
	{ 1.0f, 0.7f, 0.5f },
	{ 1.0f, 0.7f, 0.5f },
	{ 1.0f, 0.7f, 0.5f },
	{ 1.0f, 0.7f, 0.5f },
	{ 1.0f, 0.7f, 0.5f },
	{ 1.0f, 0.7f, 0.5f },
	{ 0.6f, 0.7f, 0.5f },
} ;

static Sint32 fall_no[FALL_OBJ_MAX] = {
	 3,  4,  5,  6,  7,
} ;

static Sint32 spray_no[SPRAY_OBJ_MAX] = {
	81, 82, 83, 84, 85,
} ;

/* the models with palettes of their own */
static Sint32 pal1_no[PAL_OBJ_MAX] = {
	99, 100, 101, 102,
} ;

static Sint32 pal2_no[PAL_OBJ_MAX] = {
	95, 96, 97, 98,
} ;

static Sint32 rock_no[ROCK_MAX] = {
	48, 49, 50, 51, 52, 53, 54, 55, 56, 103,
} ;

static Sint32 set_no[STG18_SET_MAX] = {
	 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21,
	22, 23, 24, 25, 30, 31, 32, 33, 34, 35, 36, 37, 38,
	39, 40, 57, 58, 65, 66, 67, 68, 86, 87, 88, 89, 90,
	91, 92,
} ;

/* the frame each of a model's textures is for, from 1 */
static Sint32 brook_order[BROOK_MAX] = {
	11, 12, 13, 14, 16, 15, 10,  2,  4,  5,  6,  7,  8,  9,  3,  1,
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

/* two palettes of sixteen colours for each of the two states of mono_on */
static const Uint16 pal0[PAL_MAX] = {
	0x0010, 0x0000, 0xF360, 0x8230, 0xF471, 0xF582, 0xA110, 0xF361,
	0xF240, 0xF692, 0xE120, 0xF351, 0xF130, 0xF120, 0x0000, 0x0000,
} ;

static const Uint16 pal1[PAL_MAX] = {
	0x0140, 0x7250, 0xF030, 0xF020, 0xF010, 0xA030, 0xE050, 0xF040,
	0xE380, 0xF490, 0xE260, 0xF5A0, 0xE270, 0xF7C0, 0xF6B0, 0xF9D1,
} ;

static const Uint16 pal2[PAL_MAX] = {
	0x0000, 0x0000, 0xF333, 0x8111, 0xF444, 0xF555, 0xA000, 0xF333,
	0xF222, 0xF555, 0xE111, 0xF333, 0xF111, 0xF111, 0x0000, 0x0000,
} ;

static const Uint16 pal3[PAL_MAX] = {
	0x0111, 0x7222, 0xF111, 0xF000, 0xF000, 0xA111, 0xE111, 0xF111,
	0xE333, 0xF444, 0xE222, 0xF555, 0xE333, 0xF666, 0xF555, 0xF777,
} ;

static Sint32 stg18_tex_step( Sint32 *obj, Sint32 kind, Sint32 no ) ;
static void stg18_fog( void ) ;
static void rain_put( void ) ;
static void flash_main( void ) ;
static void ash_init( ASH *p ) ;
static void dusk_light( void ) ;
static void scene_blossom( void ) ;
static void scene_crag( void ) ;
static void scene_main( void ) ;

void stg18_init( Sint32 slot )
{
	STG_STRIP *p, *s ;
	ASH *q ;
	Sint32 *obj, *n ;
	Sint32 i ;

	fan_on = 0 ;
	stg18_obj = &stg_obj[slot][0] ;
	scene_ready = 0 ;
	fog_far = FOG_COLOR ;
	for( i = 0 ; i < SCROLL_MAX ; i ++ ) {
		scroll_uv[i].u = 0.0f ;
		scroll_uv[i].v = 0.0f ;
	}
	STG_TEX_GET( stg18_obj[OBJ_TEX_BROOK], tex_tmp ) ;
	for( i = 0 ; i < BROOK_MAX ; i ++ ) tex_brook[brook_order[i] - 1] = tex_tmp[i] ;
	STG_TEX_GET( stg18_obj[OBJ_TEX_SPRAY], tex_tmp ) ;
	for( i = 0 ; i < SPRAY_MAX ; i ++ ) tex_spray[spray_order[i] - 1] = tex_tmp[i] ;
	STG_TEX_GET( stg18_obj[OBJ_TEX_FALL], tex_tmp ) ;
	for( i = 0 ; i < FALL_MAX ; i ++ ) tex_fall[fall_order[i] - 1] = tex_tmp[i] ;
	wave_ang = 0 ;
	rope_ang = 0 ;
	step_brook = 0 ;
	step_fall[0] = 0 ;
	step_fall[1] = 8 ;
	step_fall[2] = 16 ;
	step_fall[3] = 24 ;		/* the fifth goes on from where it was */
	rock_y = 0.0f ;
	rope_on = 1 ;
	for( i = 0 ; i < SPRAY_OBJ_MAX ; i ++ ) step_spray[i] = spray_start[i] ;
	STG_LIGHT_INIT( 0.6f, 0x2C00, 0x8600, 0.5f, 0.35f, 0.1f ) ;
	obj_fog_set( stg18_obj[OBJ_SKY], 1 ) ;
	n = rock_no ;
	i = ROCK_MAX ;
	while( i ) {
		obj_fog_set( stg18_obj[*n], 0 ) ;
		n ++ ;
		i -- ;
	}
	obj_repeat_set( stg18_obj[OBJ_SKY] ) ;
	obj_repeat_set( stg18_obj[OBJ_SKY2] ) ;
	obj_repeat_set( stg18_obj[OBJ_CLOUD1] ) ;
	obj_repeat_set( stg18_obj[OBJ_CLOUD2] ) ;
	obj_repeat_set( stg18_obj[OBJ_CLOUD3] ) ;
	obj_repeat_set( stg18_obj[OBJ_CLOUD4] ) ;
	obj_repeat_set( stg18_obj[OBJ_CLOUD5] ) ;
	obj_repeat_set( stg18_obj[OBJ_CLOUD6] ) ;
	obj_repeat_set( stg18_obj[OBJ_BROOK1] ) ;
	obj_repeat_set( stg18_obj[OBJ_BROOK2] ) ;
	obj_repeat_set( stg18_obj[OBJ_BROOK3] ) ;
	obj_repeat_set( stg18_obj[OBJ_BROOK4] ) ;
	obj_blend_set( stg18_obj[OBJ_BROOK1], BLEND_SRC_ALPHA, BLEND_DST_ALPHA ) ;
	obj_blend_set( stg18_obj[OBJ_BROOK2], BLEND_SRC_ALPHA, BLEND_DST_ALPHA ) ;
	obj_blend_set( stg18_obj[OBJ_BROOK3], BLEND_SRC_ALPHA, BLEND_DST_ALPHA ) ;
	obj_blend_set( stg18_obj[OBJ_BROOK4], BLEND_SRC_ALPHA, BLEND_DST_ALPHA ) ;
	fan_rec_no = 0 ;
	obj_repeat_set( stg18_obj[OBJ_RAIN2] ) ;
	obj_repeat_set( stg18_obj[OBJ_RAIN1] ) ;
	for( i = 0 ; i < 2 ; i ++ ) {
		rain_uv[i].u = 0.0f ;
		rain_uv[i].v = 0.0f ;
	}
	flash_time = 0 ;
	unk_0C29BFCC = 0 ;
	STG_TEX_GET( stg18_obj[OBJ_TEX_BURST], tex_tmp ) ;
	for( i = 0 ; i < BURST_MAX ; i ++ ) tex_burst[i] = tex_tmp[BURST_MAX - 1 - i] ;
	q = ash ;
	i = ASH_MAX ;
	while( i ) {
		q->no = ASH_MAX - i ;
		ash_init( q ) ;
		q ++ ;
		i -- ;
	}
	stg22_fly_init() ;
}

/* the rocks, each in its own light */
#pragma inline( rock_put )
static void rock_put( Sint32 i, MODEL_LIGHT *l, Sint32 *n )
{
	while( i ) {
		fade_color_set( 1.0f, 0.9f, 0.8f ) ;
		nlObjPutSetGlobalAmbience( l->ambient ) ;
		stg_light_set( &l->v ) ;
		obj_put_lit( stg18_obj[*n] ) ;
		n ++ ;
		l ++ ;
		i -- ;
	}
}

#pragma inline( pal_set )
static void pal_set( Sint32 no )
{
	nlSetPaletteData( no, pal0, PAL_MAX ) ;
	no += PAL_MAX ;
	nlSetPaletteData( no, pal1, PAL_MAX ) ;
}

#pragma inline( pal2_set )
static void pal2_set( Sint32 no )
{
	nlSetPaletteData( no, pal2, PAL_MAX ) ;
	no += PAL_MAX ;
	nlSetPaletteData( no, pal3, PAL_MAX ) ;
}

void stg18_main( Sint32 slot )
{
	Sint32 i, ang, no ;
	Sint32 *n ;
	Float *speed ;
	STG_UV *uv ;
	PLACE *p ;
	MODEL_LIGHT *l ;
	Uint8 *step ;

	garden_obj = stg18_obj = &stg_obj[slot][0] ;
	scene_obj = &stg_obj[slot ^ 1][0] ;
	nlObjPutSetVtxColorMode( 1 ) ;
	stg_light_put() ;
	nlPushMatrix( NULL ) ;
	nlTranslate( 0.0f, 1.0f, 0.0f ) ;
	mtx_store_d( &stg18_mtx ) ;
	stg22_fan() ;
	scene_main() ;
	mtx_load_d( &stg18_mtx ) ;
	nlObjPutMvSetIntensity( 140 ) ;
	nlObjPutMvClosedVolume( stg18_obj[OBJ_SHADOW1] ) ;
	nlObjPutMvClosedVolume( stg18_obj[OBJ_SHADOW2] ) ;
	nlObjPutMvClosedVolume( stg18_obj[OBJ_SHADOW3] ) ;
	nlObjPutMvClosedVolume( stg18_obj[OBJ_SHADOW4] ) ;
	nlObjPutMvClosedVolume( stg18_obj[OBJ_SHADOW5] ) ;
	obj_put_lit( stg18_obj[OBJ_SET_LIT] ) ;
	n = set_no ;
	i = STG18_SET_MAX ;
	while( i ) {
		obj_put( stg18_obj[*n ++] ) ;
		i -- ;
	}
	if( conte_on && scene_now == SCENE_STORM ) {
		if( flash_time > 14 && flash_time < 17 ) {
			fade_color_set( 1.0f, 1.0f, 1.0f ) ;
			nlObjPutSetGlobalAmbience( 0.99f ) ;
		}
		else {
			fade_color_set( 0.58f, 0.35f, 0.0001f ) ;
			nlObjPutSetGlobalAmbience( 0.0001f ) ;
		}
	}
	i = SCROLL_MAX - 1 ;
	speed = scroll_speed ;
	uv = scroll_uv ;
	n = scroll_no ;
	while( i ) {
		obj_uv_scroll( stg18_obj[*n], *speed ++, 1.0f, uv ++ ) ;
		obj_put_lit( stg18_obj[*n ++] ) ;
		i -- ;
	}
	if( !conte_on || scene_now != SCENE_SKY ) {
		obj_uv_scroll( stg18_obj[OBJ_SKY], scroll_speed[SCROLL_MAX - 1], 1.0f, &scroll_uv[SCROLL_MAX - 1] ) ;
		obj_put( stg18_obj[OBJ_SKY] ) ;
	}
	stg_light_put() ;
	if( ( cam_ang_y > 0x1800 && cam_ang_y < 0xE000 ) || conte_on ) {
		obj_put( stg18_obj[OBJ_SIDE1] ) ;
		obj_put( stg18_obj[OBJ_SIDE2] ) ;
	}

	palette_busy = 1 ;
	no = slot * 0x100 + 0x200 ;
	if( mono_on == 0 ) pal_set( no ) ;
	else pal2_set( no ) ;
	palette_busy = 0 ;
	slot = slot * 16 + 32 ;
	n = pal1_no ;
	i = PAL_OBJ_MAX ;
	while( i ) {
		nlObjPutSetPaletteOffset( stg18_obj[*n], slot ) ;
		obj_put_lit( stg18_obj[*n ++] ) ;
		i -- ;
	}
	slot ++ ;
	n = pal2_no ;
	i = PAL_OBJ_MAX ;
	while( i ) {
		nlObjPutSetPaletteOffset( stg18_obj[*n], slot ) ;
		obj_put( stg18_obj[*n ++] ) ;
		i -- ;
	}

	n = spray_no ;
	for( i = 0 ; i < SPRAY_OBJ_MAX ; i ++ ) {
		stg18_tex_step( stg18_obj[*n], TEX_SPRAY, i ) ;
		obj_put_lit_a( stg18_obj[*n ++], 0.999f ) ;
	}
	n = fall_no ;
	for( i = 0 ; i < FALL_OBJ_MAX ; i ++ ) {
		stg18_tex_step( stg18_obj[*n], TEX_FALL, i ) ;
		obj_put_a( stg18_obj[*n ++], 0.999f ) ;
	}
	nlTranslate( 0.0f, 0.004f * fsca_sin( wave_ang ) - 0.004f, 0.0f ) ;
	stg18_tex_step( stg18_obj[OBJ_BROOK1], TEX_BROOK, 0 ) ;
	stg18_tex_step( stg18_obj[OBJ_BROOK2], TEX_BROOK, 0 ) ;
	stg18_tex_step( stg18_obj[OBJ_BROOK3], TEX_BROOK, 0 ) ;
	stg18_tex_step( stg18_obj[OBJ_BROOK4], TEX_BROOK, 0 ) ;
	nlObjPutSetVtxColorMode( 0 ) ;
	fade_color_set( 1.0f, 0.9f, 0.8f ) ;
	obj_put_lit_a( stg18_obj[OBJ_BROOK1], 0.6f ) ;
	obj_put_a( stg18_obj[OBJ_BROOK2], 0.6f ) ;
	obj_put_a( stg18_obj[OBJ_BROOK3], 0.6f ) ;
	obj_put_a( stg18_obj[OBJ_BROOK4], 0.6f ) ;
	stg_light_put() ;
	nlObjPutSetVtxColorMode( 1 ) ;

	if( rope_on ) {
		ang = 1456.0f * fsca_sin( rope_ang ) ;		/* 8 degrees to either side */
		p = place_tbl ;
		mtx_load_d( &stg18_mtx ) ;
		nlTranslate( p->pos.x, p->pos.y, p->pos.z ) ;
		mtx_rot_z( p->rz ) ;
		mtx_rot_y( p->ry ) ;
		mtx_rot_x( p->rx + ang ) ;
		obj_put_lit( stg18_obj[OBJ_ROPE] ) ;
	}

	/* the rocks, each in its own light */
	mtx_load_d( &stg18_mtx ) ;
	nlTranslate( 0.0f, rock_y, 0.0f ) ;
	if( ( cam_ang_y > 0x8000 && cam_ang_y < 0xF000 ) || conte_on ) rock_put( ROCK_MAX, rock_light, rock_no ) ;
	else rock_put( ROCK_MAX - 1, rock_light + 1, rock_no + 1 ) ;
	DEBUG_NOP	/* forced */
	stg_light_put() ;
	nlPopMatrix( 1 ) ;

	if( !game_hold ) {
		step_brook ++ ;
		if( step_brook >= BROOK_MAX * 3 ) step_brook = 0 ;
		step = step_spray ;
		i = SPRAY_OBJ_MAX ;
		while( i ) {
			( *step ) ++ ;
			if( *step >= SPRAY_MAX * 4 ) *step = 0 ;
			step ++ ;
			i -- ;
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
		rope_ang = ( rope_ang + DEG( 4 ) ) & 0xFFFF ;
		stg18_fog() ;
	}
}

/* give a model's strips the texture of the frame */
static Sint32 stg18_tex_step( Sint32 *obj, Sint32 kind, Sint32 no )
{
	STG_STRIP *p, *s ;
	Uint32 adr ;

	p = OBJ_STRIP( obj ) ;
	while( p->pcw ) {
		s = p ;
		p = s + 1 ;
		if( kind == TEX_BROOK ) adr = tex_brook[step_brook / 3] ;
		else if( kind == TEX_FALL ) adr = tex_fall[step_fall[no] / 4] ;
		else if( kind == TEX_SPRAY ) adr = tex_spray[step_spray[no] / 4] ;
		STG_TEX_SET( s, adr ) ;
		STG_STRIP_SKIP( p, s ) ;
	}
	return -1 ;
}

/* the fog, or SCENE_SKY's dark red one. That goes by scene_now alone, without conte_on, so it stays for a fight after a
   storyboard that ended in that scene */
static void stg18_fog( void )
{
	Float *p ;
	Sint32 i, start, end ;

	p = fog_table ;
	end = 75 ;
	start = 0 ;
	fog_busy = 1 ;
	fog_color = fog_far ;
	STG_FOG_TABLE( p, i, start, end ) ;
	fog_density = 7367.0f ;
	fog_busy = 0 ;
	if( scene_now == SCENE_SKY ) {
		p = fog_table ;
		end = 128 ;
		start = 46 ;
		fog_busy = 1 ;
		fog_color = 0x200000 ;
		fog_density = 48000.0f ;
		STG_FOG_TABLE( p, i, start, end ) ;
		fog_busy = 0 ;
	}
}

/* the storm's rain: two sheets before the camera that scroll, dim and bright by turns */
static void rain_put( void )
{
	Sint32 ang ;
	Float x ;

	ang = cam_ang_x >> 10 ;
	x = nlSin( cam_ang_y ) * 2.0f ;
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	fade_color_set( 1.0f, 0.86f, 0.95f ) ;
	nlObjPutSetGlobalAmbience( 0.99f ) ;
	obj_uv_scroll( stg18_obj[OBJ_RAIN1], 0.0f, 0.08f, &rain_uv[0] ) ;
	obj_uv_scroll( stg18_obj[OBJ_RAIN2], 0.0f, 0.18f, &rain_uv[1] ) ;
	mtx_front_set( 0.129f ) ;
	mtx_scale_xy( 0.00009f, 0.00009f ) ;
	mtx_rot_x( -ang ) ;
	nlTranslate( x, 0.0f, 0.0f ) ;
	obj_put_lit_a( stg18_obj[OBJ_RAIN1], ( nlRandom() * 0.5f + 0.5f ) * 0.5f ) ;
	ang *= 16 ;
	mtx_front_set( 30.0f ) ;
	mtx_scale_xy( 0.013f, 0.013f ) ;
	mtx_rot_x( ang ) ;
	obj_put_lit_a( stg18_obj[OBJ_RAIN2], ( nlRandom() * 0.1f + 0.9f ) * 0.85f ) ;
	cam_view_set( 0 ) ;
}

/* let a model's textures repeat past their edges, rather than stop there */
void obj_repeat_set( Sint32 *obj )
{
	STG_STRIP *s ;
	Sint32 n ;

	if( OBJ_OFF( obj ) ) return ;
	if( OBJ_EMPTY( obj ) ) return ;
	obj += OBJ_HEAD ;
	do {
		s = ( STG_STRIP * )obj ;
		obj += STRIP_HEAD ;
		s->tsp &= ~STRIP_CLAMP ;
		OBJ_STRIP_SKIP( obj, s ) ;
		n = *obj ;
	} while( n ) ;
}

/* a bolt of lightning, which fades after its first frames */
static void flash_main( void )
{
	Float a ;

	if( flash_time ) {
		if( flash_time > 14 ) a = 0.99f ;
		else a = 0.99f - ( 14 - flash_time ) * ( 0.99f / 14.0f ) ;
		nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
		nlObjPutSetVtxColorMode( 0 ) ;
		fade_color_set( 1.0f, 1.0f, 1.0f ) ;
		nlObjPutSetGlobalAmbience( 0.9f ) ;
		nlTranslate( 88.0f, 82.0f, 131.0f ) ;
		mtx_rot_y( cam_ang_y ) ;
		mtx_rot_x( -cam_ang_x ) ;
		mtx_scale_xy( 18.0f, 18.0f ) ;
		nlSetScaleFactor( 20.0f ) ;
		obj_put_lit_a( stg18_obj[bolt_no[flash_time]], a ) ;
		nlObjPutSetVtxColorMode( 1 ) ;
		nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	}
	if( !game_hold && flash_time ) flash_time -- ;
	cam_view_set( 0 ) ;
}

/* a hit's burst, drawn where burst_pos is; nothing calls it, nor the streaks' and the flare's routines */
void stg18_burst( void )
{
	STG_STRIP *p, *s ;
	Sint32 *obj ;
	Uint32 adr ;

	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	if( !game_hold && burst.time ) {
		burst.scale *= 1.2f ;
		burst.step ++ ;
		if( burst.step >= BURST_MAX ) burst.step = BURST_MAX - 1 ;
		burst.time -- ;
	}
	if( burst.time ) {
		obj = stg18_obj[OBJ_BURST1] ;
		p = OBJ_STRIP( obj ) ;
		while( p->pcw ) {
			s = p ;
			p = s + 1 ;
			adr = tex_burst[burst.step] ;
			STG_TEX_SET( s, adr ) ;
			STG_STRIP_SKIP( p, s ) ;
		}
		mtx_load_d( &view_mtx ) ;
		nlTranslate( burst_pos.x, burst_pos.y, burst_pos.z ) ;
		mtx_rot_y( cam_ang_y ) ;
		mtx_rot_x( -cam_ang_x ) ;
		nlScale( burst.scale, burst.scale, burst.scale ) ;
		scale_set( 100.0f ) ;
		obj_put_lit_a( stg18_obj[OBJ_BURST1], 0.999f ) ;
		obj_put_a( stg18_obj[OBJ_BURST2], 0.999f ) ;
	}
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
}

/* the burst's rays: long thin ones, each turned about its place at its own speed */
void stg18_spark_init( void )
{
	SPARK *p ;
	Sint32 i ;

	p = spark ;
	i = SPARK_MAX ;
	while( i ) {
		p->rz = nlRand() * 2 ;
		p->rz_add = nlRandom() * 1024.0f + 128.0f ;
		p->sx = nlRandom() * 0.1f + 0.05f ;
		p->sy = 3.0f ;
		p->time = 30 ;
		p ++ ;
		i -- ;
	}
}

void stg18_spark_main( void )
{
	SPARK *p ;
	Sint32 i ;

	p = spark ;
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	if( game_hold == 0 ) {
		i = SPARK_MAX ;
		while( i ) {
			if( p->time ) {
				p->rz += p->rz_add ;
				p->time -- ;
			}
			p ++ ;
			i -- ;
		}
	}
	p = spark ;
	i = SPARK_MAX ;
	while( i ) {
		if( p->time ) {
			mtx_load_d( &view_mtx ) ;
			nlTranslate( burst_pos.x, burst_pos.y, burst_pos.z ) ;
			mtx_rot_z( p->rz ) ;
			nlScale( p->sx, p->sy, 1.0f ) ;
			scale_set( 10.0f ) ;
			obj_put_lit_a( stg18_obj[OBJ_SPARK], 0.999f ) ;
		}
		p ++ ;
		i -- ;
	}
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
}

/* the burst's flare in the lens, on the line from the camera to it */
void stg18_flare( void )
{
	VECTOR pos, v ;
	Float r, a, len, scale ;
	Sint32 n ;
	VECTOR *q ;

	if( !game_hold ) {
		if( flare_time ) flare_time -- ;
	}
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	if( flare_time ) {
		n = 20 - flare_time ;
		scale = ( n - 1 ) * 0.15f + 0.05f ;
		if( n < 5 ) a = 0.99f ;
		else a = 0.99f - ( n - 5 ) * ( 0.99f / 15 ) ;
		v.x = burst_pos.x - cam_x ;
		v.y = burst_pos.y - cam_y + 0.5f ;
		v.z = burst_pos.z - cam_z ;
		len = nlScalor( &v ) ;
		q = &pos ;
		r = 0.45f / len ;
		q->x = cam_x + v.x * r ;
		q->y = cam_y + v.y * r ;
		q->z = cam_z + v.z * r ;
		mtx_load_d( &view_mtx ) ;
		nlTranslate( q->x, q->y, q->z ) ;
		mtx_rot_y( cam_ang_y ) ;
		mtx_rot_x( -cam_ang_x ) ;
		mtx_scale_xy( scale, scale ) ;
		obj_put_lit_a( scene_obj[OBJ_FLARE], a ) ;
	}
}

static void ash_init( ASH *p )
{
	if( p->no < ASH_NEAR ) {
		p->pos.x = ( nlRandom() - 0.5f ) * 20.0f ;
		p->pos.y = 10.0f ;
		p->pos.z = ( nlRandom() - 0.5f ) * 20.0f ;
	}
	else {
		p->pos.x = ( nlRandom() - 0.5f ) * 50.0f ;
		p->pos.y = 10.0f ;
		p->pos.z = ( nlRandom() - 0.5f ) * 50.0f ;
	}
	p->v.x = 0.0f ;
	p->v.y = -( nlRandom() * 1.0f ) - 1.0f ;
	p->v.z = 0.0f ;
	p->time = nlRand() % 10 + 10 ;
}

/* SCENE_BLOSSOM's light, from dusk to day */
static void dusk_light( void )
{
	Float f ;

	stg_ambient = 0.6f ;
	stg_light_rx = 0x2C00 ;
	stg_light_ry = 0x8600 ;
	if( conte_time < 30 ) {
		stg_fade.r = 0.5f ;
		stg_fade.g = 0.35f ;
		stg_fade.b = 0.1f ;
		fog_far = 0 ;
	}
	else if( conte_time < 180 ) {
		f = ( conte_time - 30 ) * ( 1.0f / 150.0f ) ;
		stg_fade.r = 0.5f + f * ( 1.0f - 0.5f ) ;
		stg_fade.g = 0.35f + f * ( 0.9f - 0.35f ) ;
		stg_fade.b = 0.1f + f * ( 0.8f - 0.1f ) ;
		fog_far = color_step( fog_far, FOG_COLOR, 180 - conte_time ) ;
	}
	else {
		stg_fade.r = 1.0f ;
		stg_fade.g = 0.9f ;
		stg_fade.b = 0.8f ;
		fog_far = FOG_COLOR ;
	}
}

/* SCENE_BLOSSOM: branches in blossom, where each of its cuts needs them */
static void scene_blossom( void )
{
	fade_color_set( 1.0f, 1.0f, 1.0f ) ;
	mtx_load_d( &view_mtx ) ;
	if( conte_time < 180 ) ;		/* no blossom yet */
	else {
		if( conte_time < 430 ) {
			nlTranslate( 0.0f, 3.0f, 0.0f ) ;
			obj_put_lit( stg18_obj[OBJ_BLOSSOM1] ) ;
		}
		else if( conte_time < 570 ) {
			nlTranslate( -2.45f, 0.69f, -3.9f ) ;
			mtx_rot_y( 0x1900 ) ;
			obj_put_lit( stg18_obj[OBJ_BLOSSOM1] ) ;
		}
		else {
			nlTranslate( 5.55f, 3.65f, -4.11f ) ;
			mtx_rot_y( 0xD000 ) ;
			obj_put_lit( stg18_obj[OBJ_BLOSSOM1] ) ;
			mtx_load_d( &view_mtx ) ;
			nlTranslate( 8.03f, 11.93f, 11.52f ) ;
			mtx_rot_y( 0x8800 ) ;
			obj_put_lit( stg18_obj[OBJ_BLOSSOM2] ) ;
			mtx_load_d( &view_mtx ) ;
			nlTranslate( -6.36f, 10.14f, 7.74f ) ;
			mtx_rot_y( 0x8200 ) ;
			obj_put_lit( stg18_obj[OBJ_BLOSSOM2] ) ;
		}
	}
	stg_light_put() ;
}

/* SCENE_FLOWER: a crag, at two places in the garden */
static void scene_crag( void )
{
	VECTOR pos ;
	Sint32 ry ;

	STG_LIGHT_INIT( 0.6f, 0x2C00, 0x8600, 1.0f, 1.0f, 1.0f ) ;
	stg_light_put() ;
	pos.x = -13.0986f ;
	pos.y = 7.2695f ;
	pos.z = -1.8295f ;
	ry = 0x2B00 ;
	mtx_load_d( &view_mtx ) ;
	nlTranslateV( &pos ) ;
	mtx_rot_y( ry ) ;
	obj_put_lit( stg18_obj[OBJ_CRAG] ) ;
	pos.x = -18.5959f ;
	pos.y = 4.9494f ;
	pos.z = -8.8188f ;
	ry = 0x1400 ;
	mtx_load_d( &view_mtx ) ;
	nlTranslateV( &pos ) ;
	mtx_rot_y( ry ) ;
	obj_put_lit( stg18_obj[OBJ_CRAG] ) ;
}

/* what the scene played here has of its own, then its light; a fight's is brown for the tengu */
static void scene_main( void )
{
	rope_on = 1 ;
	if( conte_on ) {
		switch( scene_now ) {
		case SCENE_SKY: {
			stg22_sky() ;
			rope_on = 0 ;
			break ;
		}
		case SCENE_HELENA: {
			rope_on = 0 ;
			break ;
		}
		case SCENE_STORM: {
			stg_light_put() ;
			rain_put() ;
			switch( conte_time ) {
			case STORM_FLASH:
				flash_time = FLASH_MAX ;
				break ;
			}
			flash_main() ;
			break ;
		}
		case SCENE_TENGU: {
			break ;
		}
		case SCENE_EIN: {
			rope_on = 0 ;
			break ;
		}
		case SCENE_BURST: {
			stg22_burst() ;
			rope_on = 0 ;
			break ;
		}
		case SCENE_BLOSSOM: {
			scene_blossom() ;
			stg22_fly() ;
			rope_on = 0 ;
			break ;
		}
		case SCENE_SUN: {
			stg22_sun() ;
			rope_on = 0 ;
			break ;
		}
		case SCENE_TRUNK: {
			rock_y = -6.0f ;
			stg22_trunk() ;
			stg22_bit() ;
			rope_on = 0 ;
			break ;
		}
		case SCENE_FLOWER: {
			scene_crag() ;
			stg22_flower() ;
			rope_on = 0 ;
			break ;
		}
		default: {
			break ;
		}
		}
		if( scene_now == SCENE_STORM ) {
			STG_LIGHT_INIT( 0.0001f, 0x1400, 0x3A00, 0.55f, 0.37f, 0.0001f ) ;
			fog_far = 0 ;
		}
		else if( scene_now == SCENE_SKY || scene_now == SCENE_STORM || scene_now == SCENE_HAYABUSA
			|| scene_now == SCENE_TENGU || scene_now == SCENE_GENFU || scene_now == SCENE_HAYABUSA2
			|| scene_now == SCENE_TENGU2 ) {
			STG_LIGHT_INIT( 0.6f, 0x2C00, 0x8600, 0.5f, 0.35f, 0.1f ) ;
			fog_far = 0 ;
		}
		else if( scene_now == SCENE_BLOSSOM ) dusk_light() ;
		else {
			STG_LIGHT_INIT( 0.6f, 0x2C00, 0x8600, 1.0f, 0.9f, 0.8f ) ;
			fog_far = FOG_COLOR ;
		}
	}
	else {
		if( pl_info[0].chr == BANKOTSUBOU || pl_info[1].chr == BANKOTSUBOU ) {
			STG_LIGHT_INIT( 0.6f, 0x2C00, 0x8600, 0.5f, 0.35f, 0.1f ) ;
			fog_far = 0 ;
		}
		else {
			STG_LIGHT_INIT( 0.6f, 0x2C00, 0x8600, 1.0f, 0.9f, 0.8f ) ;
			fog_far = FOG_COLOR ;
		}
	}
	stg_light_put() ;
}
