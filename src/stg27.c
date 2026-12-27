/* Stage 27: stage 28's garden in the snow, or in petals. Its textures step frame by frame, its
   clouds scroll, flakes drift across it, and in one scene two bursts of snow go up from a player's feet. */
#include "types.h"
#include "sega.h"
#include "matrix.h"
#include "gamenow.h"
#include "model.h"
#include "chr_id.h"
#include "modelobj.h"
#include "stg.h"
#include "puff.h"
#include "system.h"
#include "conte.h"
#include "camera.h"
#include "light.h"
#include "plwork.h"
#include "stgnow.h"
#include "strip.h"
#include "angle.h"

#define FLAKE_MAX	200
#define FLAKE_NEAR	166		/* the flakes before this one fall in the middle */
#define SCROLL_MAX	7
#define BROOK_MAX	16		/* textures of a brook */
#define SPRAY_MAX	10
#define FALL_MAX	8
#define SPRAY_OBJ_MAX	6
#define FALL_OBJ_MAX	5
#define PAL_MAX		16
#define ROCK_MAX	10
#define SET_OBJ_MAX	40
#define UV_MAX		62
#define PUFF_MAX	8
#define PUFF_STEP	17		/* models of a puff */

#define SCENE_PUFF	47			/* two bursts of snow go up, */
#define PUFF_FRAME	442			/* at these frames */
#define PUFF_FRAME2	485

/* the textures that step: of the brooks, the falls and the spray at their feet */
#define TEX_BROOK	0
#define TEX_FALL	1
#define TEX_SPRAY	2

#define EFC_FLAKE	158			/* an effect's model */

/* the models of the stage's file that are drawn by name */
enum {
	OBJ_TEX_FALL,				/* what holds the textures that step */
	OBJ_TEX_BROOK,
	OBJ_TEX_SPRAY,
	OBJ_SET_LIT = 8,			/* the first of the garden, which sets the light for set_no's */
	OBJ_REPEAT = 26,			/* one of set_no's, whose textures repeat */
	OBJ_UV = 31,				/* another, which uv_tbl is for */
	OBJ_CLOUD1 = 37,			/* the clouds, which scroll */
	OBJ_CLOUD2,
	OBJ_CLOUD3,
	OBJ_CLOUD4,
	OBJ_CLOUD5,
	OBJ_CLOUD6,
	OBJ_BROOK1 = 54,			/* the brooks */
	OBJ_BROOK2,
	OBJ_BROOK3,
	OBJ_BROOK4,
	OBJ_SHADOW1 = 62,			/* volumes that cast a shadow */
	OBJ_SHADOW2,
	OBJ_SHADOW3,
	OBJ_SHADOW4,
	OBJ_ROPE,					/* a rope with paper strips; see place_tbl */
	OBJ_SKY,
	OBJ_SIDE1 = 81,				/* left out where the camera looks the other way */
	OBJ_SIDE2
} ;

typedef struct FLAKE {
	VECTOR	pos;			/* 0x00 */
	Float	vy;				/* 0x0C */
	Float	sway;			/* 0x10 */
	Uint16	ang;			/* 0x14: of the sway */
	Uint16	ang_add;		/* 0x16 */
	Uint16	no;				/* 0x18 */
} FLAKE;

typedef struct PUFF {
	VECTOR	pos;			/* 0x00 */
	VECTOR	v;				/* 0x0C */
	Float	scale;			/* 0x18 */
	Uint16	time;			/* 0x1C: frames left */
	Uint16	no;				/* 0x1E: in puff_no */
} PUFF;

#pragma aligndata8( stg27_mtx )
static MATRIX stg27_mtx ;
static Uint32 tex_tmp[20] ;
static Uint32 tex_brook[BROOK_MAX] ;
static Uint32 tex_fall[FALL_MAX] ;
static Uint32 tex_spray[SPRAY_MAX] ;
static Uint8 step_brook ;
static Uint8 step_spray[SPRAY_OBJ_MAX] ;
static Uint8 step_fall[FALL_OBJ_MAX] ;
static Sint32 wave_ang ;
static Sint32 rope_ang ;
static STG_UV scroll_uv[SCROLL_MAX] ;
static FLAKE flake[FLAKE_MAX] ;
static VECTOR wind ;
static Uint8 fog_off ;			/* no fog and no flakes, for one character's costume */
static PUFF puff[PUFF_MAX] ;
static Uint8 rope_disp ;		/* the rope is drawn */
static Sint32 **stg27_obj ;

static Sint32 puff_no[PUFF_STEP] = {
	107, 116, 117, 118, 119, 120, 121, 122, 123, 108, 109, 110, 111, 112, 113, 114, 115,
} ;

/* the texture coordinates of model 31's vertices. A v's low bit is set where the vertex is whole. */
static STG_FLAG_F uv_tbl[UV_MAX][2] = {
	0.7578125f, -0.015625002f, 0.7578125f, -1.9843752f, 0.4453125f, -0.015625002f,
	0.4453125f, -1.9843752f, 0.7578125f, -1.9843752f, 0.4453125f, -1.9843752f,
	0.7578125f, -0.9843751f, 0.4453125f, -0.9843751f, 0.7578125f, -0.015625002f,
	0.4453125f, -0.015625002f, 0.7578125f, -1.9843752f, 0.4453125f, -1.9843752f,
	0.4453125f, -0.35937503f, 0.30971003f, -0.48914323f, 0.44702682f, -0.9349881f,
	0.19668793f, -0.4541612f, 0.36436204f, -0.9577386f, 0.25956652f, -0.9880671f,
	0.27649883f, -1.3646886f, 0.06234697f, -2.0000008f, 0.0f, -1.8464f,
	0.30802331f, -1.6435382f, 0.038302657f, -1.6236724f, 0.042397216f, -1.3924772f,
	0.043881055f, -1.0490791f, 0.020947045f, -0.52603633f, 0.1572057f, -1.2400044e-7f,
	0.06301139f, -0.0018185903f, 0.5550979f, -1.6047828f, 0.9999996f, -1.182765f,
	0.60870141f, -1.4354543f, 0.99771721f, -1.1295647f, 0.6043334f, -1.2792463f,
	0.99361182f, -1.0650515f, 0.64483363f, -1.1808414f, 0.3516183f, -1.7850153f,
	0.08544104f, -1.439515f, 0.056977544f, -1.5172543f, 0.091470242f, -1.5131916f,
	0.6298196f, -2.9933365f, 0.6661268f, -3.0000003f, 0.056977544f, -1.5172543f,
	0.08544104f, -1.439515f, 0.0397898f, -1.4312729f, 0.56381184f, -0.8814094f,
	0.53125144f, -0.87705631f, 0.968854f, -0.36847416f, 0.8994421f, -0.34616522f,
	0.99717033f, -0.22420292f, 0.91428644f, -0.22141465f, 0.99999995f, -0.041219783f,
	0.92116672f, -0.029747541f, 0.83465142f, -0.30998663f, 0.8240948f, -0.36610684f,
	0.5114969f, -0.85139031f, 0.53125144f, -0.87705631f, 0.0f, -1.4200098f,
	0.008085843f, -1.5143632f, 0.59779001f, -2.971516f, 0.6298196f, -2.9933365f,
	0.8556297f, 9.920367e-7f, 0.854474f, -0.1942507f,
} ;

static MODEL_LIGHT rock_light[ROCK_MAX] = {
	{ { -0.395f, 0.383f, -0.835f }, 0.5f },
	{ { 0.62f, 0.383f, -0.685f }, 0.5f },
	{ { 0.62f, 0.383f, -0.685f }, 0.5f },
	{ { 0.62f, 0.383f, -0.685f }, 0.5f },
	{ { -0.772f, 0.049f, -0.634f }, 0.4f },
	{ { 0.57f, -0.29f, -0.769f }, 0.5f },
	{ { 0.57f, -0.29f, -0.769f }, 0.5f },
	{ { 0.0f, 0.243f, -0.97f }, 0.4f },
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

/* the sky is not scrolled: the loop stops before it */
static Sint32 scroll_no[SCROLL_MAX] = {
	OBJ_CLOUD1, OBJ_CLOUD2, OBJ_CLOUD3, OBJ_CLOUD4, OBJ_CLOUD5, OBJ_CLOUD6,
	OBJ_SKY,
} ;

static Sint32 fall_no[FALL_OBJ_MAX] = {
	 3,  4,  5,  6,  7,
} ;

static Sint32 spray_no[SPRAY_OBJ_MAX] = {
	68, 69, 70, 71, 72, 73,
} ;

static Sint32 rock_no[ROCK_MAX] = {
	43, 44, 45, 46, 47, 48, 49, 50, 51, 83,
} ;

static Sint32 set_no[SET_OBJ_MAX] = {
	 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21,
	22, 23, 24, 25, 26, 29, 30, 31, 32, 33, 34, 35, 36,
	27, 28, 52, 53, 58, 59, 60, 74, 75, 76, 77, 78, 79,
	80,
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

/* where each spray starts */
static Sint32 spray_start[SPRAY_MAX] = {
	 3,  6,  9, 12, 15, 18, 21, 24, 27, 30,
} ;

/* three palettes of sixteen colours, the first two of them stage 18's pal0 and pal1. Nothing reads them, and that
   they are this stage's is a guess: stage 28 fits as well */
static const Uint16 pal0[PAL_MAX] = {
	0x0010, 0x0000, 0xF360, 0x8230, 0xF471, 0xF582, 0xA110, 0xF361,
	0xF240, 0xF692, 0xE120, 0xF351, 0xF130, 0xF120, 0x0000, 0x0000,
} ;

static const Uint16 pal1[PAL_MAX] = {
	0x0140, 0x7250, 0xF030, 0xF020, 0xF010, 0xA030, 0xE050, 0xF040,
	0xE380, 0xF490, 0xE260, 0xF5A0, 0xE270, 0xF7C0, 0xF6B0, 0xF9D1,
} ;

static const Uint16 pal2[PAL_MAX] = {
	0x0031, 0x7130, 0xF240, 0xF280, 0x3131, 0x5131, 0xF040, 0xF030,
	0xF020, 0xF060, 0x9030, 0xF000, 0xF110, 0xF521, 0x9331, 0xF310,
} ;

/* where the second burst's puffs start */
static VECTOR puff_pos[PUFF_MAX + 1] = {
	{ -0.6f, 0.86f, 2.2f },
	{ -0.94f, 0.88f, 2.2f },
	{ -1.25f, 0.9f, 2.0f },
	{ -1.6f, 1.0f, 2.0f },
	{ -1.3f, 1.2f, 2.0f },
	{ -1.5f, 1.3f, 1.7f },
	{ -2.3f, 1.3f, 1.7f },
	{ -2.1f, 1.0f, 1.7f },
	{ -1.3f, 0.8f, 2.0f },
} ;

static Sint32 stg27_tex_step( Sint32 *obj, Sint32 kind, Sint32 no ) ;
static void stg27_fog( void ) ;
static void flake_init( FLAKE *p ) ;
static void flake_main( void ) ;
static void stg27_fall( void ) ;
static Sint32 stg27_fall_ck( VECTOR *pos ) ;
static void stg27_uv( Sint32 *obj ) ;
static void puff_main( void ) ;

void stg27_init( Sint32 slot )
{
	FLAKE *q ;
	STG_STRIP *p, *s ;
	Sint32 *obj ;
	Sint32 i ;

	rope_disp = 1 ;
	fog_off = 0 ;
	stg27_obj = &stg_obj[slot][0] ;
	obj_repeat_set( stg27_obj[OBJ_SKY] ) ;
	obj_repeat_set( stg27_obj[OBJ_CLOUD1] ) ;
	obj_repeat_set( stg27_obj[OBJ_CLOUD2] ) ;
	obj_repeat_set( stg27_obj[OBJ_CLOUD3] ) ;
	obj_repeat_set( stg27_obj[OBJ_CLOUD4] ) ;
	obj_repeat_set( stg27_obj[OBJ_CLOUD5] ) ;
	obj_repeat_set( stg27_obj[OBJ_CLOUD6] ) ;
	obj_repeat_set( stg27_obj[OBJ_REPEAT] ) ;
	stg27_uv( stg27_obj[OBJ_UV] ) ;
	q = flake ;
	i = FLAKE_MAX ;
	while( i ) {
		flake_init( q ++ ) ;
		q->no = FLAKE_MAX - i ;		/* the one after it, and the last past the end */
		i -- ;
	}
	wind.x = 0.02f ;
	wind.y = 0.0f ;
	wind.z = 0.02f ;
	for( i = 0 ; i < SCROLL_MAX ; i ++ ) {
		scroll_uv[i].u = 0.0f ;
		scroll_uv[i].v = 0.0f ;
	}
	STG_TEX_GET( stg27_obj[OBJ_TEX_BROOK], tex_tmp ) ;
	for( i = 0 ; i < BROOK_MAX ; i ++ ) tex_brook[brook_order[i] - 1] = tex_tmp[i] ;
	STG_TEX_GET( stg27_obj[OBJ_TEX_SPRAY], tex_tmp ) ;
	for( i = 0 ; i < SPRAY_MAX ; i ++ ) tex_spray[spray_order[i] - 1] = tex_tmp[i] ;
	STG_TEX_GET( stg27_obj[OBJ_TEX_FALL], tex_tmp ) ;
	for( i = 0 ; i < FALL_MAX ; i ++ ) tex_fall[fall_order[i] - 1] = tex_tmp[i] ;
	wave_ang = 0 ;
	rope_ang = 0 ;
	step_brook = 0 ;
	step_fall[0] = 0 ;
	step_fall[1] = 8 ;
	step_fall[2] = 16 ;
	step_fall[3] = 24 ;
	for( i = 0 ; i < SPRAY_OBJ_MAX ; i ++ ) step_spray[i] = spray_start[i] ;
	STG_LIGHT_INIT( 0.6f, 0x2C00, 0x8600, 1.0f, 1.0f, 1.0f ) ;
	obj_blend_set( stg27_obj[OBJ_BROOK1], BLEND_SRC_ALPHA, BLEND_DST_ALPHA ) ;
	obj_blend_set( stg27_obj[OBJ_BROOK2], BLEND_SRC_ALPHA, BLEND_DST_ALPHA ) ;
	obj_blend_set( stg27_obj[OBJ_BROOK3], BLEND_SRC_ALPHA, BLEND_DST_ALPHA ) ;
	obj_blend_set( stg27_obj[OBJ_BROOK4], BLEND_SRC_ALPHA, BLEND_DST_ALPHA ) ;
	puff_init( 1 ) ;
	puff_ck_set( stg27_fall_ck ) ;
}

/* step the falls' textures */
#pragma inline( fall_step )
static void fall_step( void )
{
	Uint8 *c ;
	Sint32 i ;

	c = step_fall ;
	i = FALL_OBJ_MAX ;
	while( i ) {
		( *c ) ++ ;
		if( *c >= FALL_MAX * 4 ) *c = 0 ;
		c ++ ;
		i -- ;
	}
	return ;
}

void stg27_main( Sint32 slot )
{
	Sint32 i, ang ;
	Sint32 *n ;
	Float *speed ;
	STG_UV *uv ;
	PLACE *p ;
	MODEL_LIGHT *l ;
	Uint8 *step ;

	if( ( pl_info[0].chr == ZACK && pl_info[0].costume == 2 ) || ( pl_info[1].chr == ZACK && pl_info[1].costume == 2 ) ) fog_off = 1 ;
	stg27_obj = &stg_obj[slot][0] ;
	nlObjPutSetVtxColorMode( 1 ) ;
	stg_light_put() ;
	nlPushMatrix( NULL ) ;
	nlTranslate( 0.0f, 1.0f, 0.0f ) ;
	mtx_store_d( &stg27_mtx ) ;
	nlObjPutMvSetIntensity( 140 ) ;
	nlObjPutMvClosedVolume( stg27_obj[OBJ_SHADOW1] ) ;
	nlObjPutMvClosedVolume( stg27_obj[OBJ_SHADOW2] ) ;
	nlObjPutMvClosedVolume( stg27_obj[OBJ_SHADOW3] ) ;
	nlTranslate( 0.0f, -0.05f, 0.0f ) ;
	nlObjPutMvClosedVolume( stg27_obj[OBJ_SHADOW4] ) ;
	if( !fog_off ) flake_main() ;
	stg27_fall() ;
	rope_disp = 1 ;
	if( conte_on && conte_fight == 0 ) switch( scene_now ) {
	case SCENE_PUFF:
		rope_disp = 0 ;
		puff_main() ;
		break ;
	}
	mtx_load_d( &stg27_mtx ) ;
	obj_put_lit( stg27_obj[OBJ_SET_LIT] ) ;
	n = set_no ;
	i = SET_OBJ_MAX ;
	while( i ) {
		obj_put( stg27_obj[*n ++] ) ;
		i -- ;
	}
	if( ( cam_ang_y > 0x1800 && cam_ang_y < 0xE000 ) || conte_on ) {
		nlTranslate( 0.0f, -0.05f, 0.0f ) ;
		obj_put_lit( stg27_obj[OBJ_SIDE1] ) ;
		obj_put( stg27_obj[OBJ_SIDE2] ) ;
		nlTranslate( 0.0f, 0.05f, 0.0f ) ;
	}
	speed = scroll_speed ;
	uv = scroll_uv ;
	n = scroll_no ;
	obj_put_lit( stg27_obj[OBJ_SKY] ) ;
	i = SCROLL_MAX - 1 ;
	while( i ) {
		obj_uv_scroll( stg27_obj[*n], *speed ++, 1.0f, uv ++ ) ;
		obj_put( stg27_obj[*n ++] ) ;
		i -- ;
	}
	n = spray_no ;
	for( i = 0 ; i < SPRAY_OBJ_MAX ; i ++ ) {
		stg27_tex_step( stg27_obj[*n], TEX_SPRAY, i ) ;
		obj_put_lit_a( stg27_obj[*n ++], 0.999f ) ;
	}
	n = fall_no ;
	for( i = 0 ; i < FALL_OBJ_MAX ; i ++ ) {
		stg27_tex_step( stg27_obj[*n], TEX_FALL, i ) ;
		obj_put_a( stg27_obj[*n ++], 0.999f ) ;
	}
	nlTranslate( 0.0f, 0.004f * fsca_sin( wave_ang ) - 0.004f, 0.0f ) ;
	stg27_tex_step( stg27_obj[OBJ_BROOK1], TEX_BROOK, 0 ) ;
	stg27_tex_step( stg27_obj[OBJ_BROOK2], TEX_BROOK, 0 ) ;
	stg27_tex_step( stg27_obj[OBJ_BROOK3], TEX_BROOK, 0 ) ;
	stg27_tex_step( stg27_obj[OBJ_BROOK4], TEX_BROOK, 0 ) ;
	nlObjPutSetVtxColorMode( 0 ) ;
	obj_put_lit_a( stg27_obj[OBJ_BROOK1], 0.6f ) ;
	obj_put_a( stg27_obj[OBJ_BROOK2], 0.6f ) ;
	obj_put_a( stg27_obj[OBJ_BROOK3], 0.6f ) ;
	obj_put_a( stg27_obj[OBJ_BROOK4], 0.6f ) ;
	nlObjPutSetVtxColorMode( 1 ) ;

	if( rope_disp ) {
		ang = 728.0f * fsca_sin( rope_ang ) ;		/* 4 degrees to either side */
		p = place_tbl ;
		mtx_load_d( &stg27_mtx ) ;
		nlTranslate( p->pos.x, p->pos.y - 0.05f, p->pos.z ) ;
		mtx_rot_z( p->rz ) ;
		mtx_rot_y( p->ry ) ;
		mtx_rot_x( p->rx + ang ) ;
		obj_put_lit( stg27_obj[OBJ_ROPE] ) ;
	}

	mtx_load_d( &stg27_mtx ) ;
	n = rock_no ;
	l = rock_light ;
	i = ROCK_MAX ;
	while( i ) {
		fade_color_set( 1.0f, 1.0f, 1.0f ) ;
		nlObjPutSetGlobalAmbience( l->ambient ) ;
		stg_light_set( &l->v ) ;
		obj_put_lit( stg27_obj[*n ++] ) ;
		l ++ ;
		i -- ;
	}
	stg_light_put() ;
	nlPopMatrix( 1 ) ;

	if( !game_hold ) {
		step_brook ++ ;
		if( step_brook >= BROOK_MAX * 4 ) step_brook = 0 ;
		step = step_spray ;
		i = SPRAY_OBJ_MAX ;
		while( i ) {
			( *step ) ++ ;
			if( *step >= SPRAY_MAX * 4 ) *step = 0 ;
			step ++ ;
			i -- ;
		}
		fall_step() ;
		wave_ang = ( wave_ang + DEG( 12 ) ) & 0xFFFF ;
		rope_ang = ( rope_ang + DEG( 2 ) ) & 0xFFFF ;
		stg27_fog() ;
	}
}

/* give a model's strips the texture of the frame */
static Sint32 stg27_tex_step( Sint32 *obj, Sint32 kind, Sint32 no )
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

static void stg27_fog( void )
{
	Float *p ;
	Sint32 i, near, mid, far ;
	Float top ;

	p = fog_table ;
	if( fog_off ) {
		fog_busy = 1 ;
		for( i = 0 ; i < FOG_TBL_MAX ; i ++, p ++ ) *p = 0.0f ;
		fog_busy = 0 ;
		return ;
	}
	far = 128 ;
	near = 70 ;
	mid = 80 ;
	fog_busy = 1 ;
	fog_color = 0xB0B0B0 ;
	for( i = 0 ; i < near ; i ++, p ++ ) *p = 0.4f + ( near - i ) * ( 0.6f / 70 ) ;
	for( i = near ; i < mid ; i ++, p ++ ) *p = 0.4f + ( i - near ) * ( 0.3f * ( 1.0f / 10 ) ) ;
	top = 0.7f ;
	for( i = mid ; i < far ; i ++, p ++ ) *p = top - ( i - mid ) * ( 0.7f * ( 1.0f / 48 ) ) ;
	for( i = far ; i < FOG_TBL_MAX ; i ++, p ++ ) *p = 0.0f ;
	fog_density = 2000.0f ;
	fog_busy = 0 ;
}

static void flake_init( FLAKE *p )
{
	if( p->no < FLAKE_NEAR ) {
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
}

/* the flakes, drifting with the wind and swaying; in a scene they stop at frame 495 */
static void flake_main( void )
{
	FLAKE *p ;
	Sint32 i ;
	Sint32 *obj ;
	VECTOR v ;

	if( !game_hold ) {
		p = flake ;
		if( conte_on == 0 || conte_time < 495 ) {
			i = FLAKE_MAX ;
			while( i ) {
				if( p->pos.y < -1.0f ) flake_init( p ) ;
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
	}
	obj = efc_obj[EFC_FLAKE] ;
	p = flake ;
	i = FLAKE_MAX ;
	while( i ) {
		v.x = p->pos.x + p->sway * fsca_sin( p->ang ) ;
		mtx_load_d( &view_mtx ) ;
		v.y = p->pos.y ;
		v.z = p->pos.z ;
		nlTranslateV( &v ) ;
		mtx_rot_y( cam_ang_y ) ;
		mtx_rot_x( -cam_ang_x ) ;
		obj_put_lit( obj ) ;
		p ++ ;
		i -- ;
	}
}

/* the puffs of snow the fighters throw up */
static void stg27_fall( void )
{
	Sint32 i ;

	if( game_hold == 0 && fight_stat_old == fight_stat ) {
		for( i = 0 ; i < nl_vwait_count ; i ++ ) puff_move() ;
		puff_pl_set() ;
	}
	if( fight_stat_old != fight_stat && ( fight_stat == FS_START || fight_stat == FS_REPLAY || fight_stat == FS_RESULT ) ) {
		puff_init( 1 ) ;
		puff_ck_set( stg27_fall_ck ) ;
	}
	if( frame_over ) {
		puff_init( 1 ) ;
		puff_ck_set( stg27_fall_ck ) ;
	}
	puff_draw() ;
}

/* the snow lies everywhere */
static Sint32 stg27_fall_ck( VECTOR *pos )
{
	return 1 ;
}

/* give a model's whole vertices the coordinates of uv_tbl */
static void stg27_uv( Sint32 *obj )
{
	Sint32 i, n, no ;

	no = 0 ;
	if( OBJ_OFF( obj ) ) return ;
	if( OBJ_EMPTY( obj ) ) return ;
	obj += OBJ_HEAD ;
	while( *obj ) {
		if( *obj < 0 ) {
			obj += STRIP_HEAD ;
			continue ;
		}
		n = obj[1] ;
		if( *obj & RUN_TRI ) n *= 3 ;
		obj += RUN_HEAD ;
		for( i = 0 ; i < n ; i ++ ) {
			if( *obj & VTX_WHOLE ) {
				if( no < UV_MAX ) {
					obj[VTX_U] = uv_tbl[no][0].flag ;
					obj[VTX_V] = uv_tbl[no ++][1].flag ;
				}
				obj += VTX_SIZE ;
			}
			else obj += VTX_REF ;
		}
	}
}

/* the snow a player's leg throws up, at two frames of the scene */
static void puff_main( void )
{
	PUFF *p ;
	VECTOR *t ;
	Sint32 i ;
	VECTOR pos, v ;
	Float r ;

	if( conte_time == PUFF_FRAME ) {
		pos.x = BONE_POS( 0, BONE_FOOT )->x ;
		pos.y = BONE_POS( 0, BONE_FOOT )->y ;
		pos.z = BONE_POS( 0, BONE_FOOT )->z ;
		v.x = ( BONE_POS( 0, BONE_FOOT2 )->x - pos.x ) * 0.05f ;
		v.y = BONE_POS( 0, BONE_FOOT2 )->y - pos.y ;
		v.z = ( BONE_POS( 0, BONE_FOOT2 )->z - pos.z ) * 0.05f ;
		p = puff ;
		i = 3 ;
		while( i ) {
			p->pos.x = pos.x + 0.5f * ( nlRandom() - 0.5f ) ;
			p->pos.y = pos.y ;
			p->pos.z = pos.z + 0.5f * ( nlRandom() - 0.5f ) ;
			p->v.x = v.x ;
			p->v.y = 0.005f + 0.003f * nlRandom() ;
			p->v.z = v.z ;
			p->scale = 0.2f + 0.2f * nlRandom() ;
			p->time = 60 ;
			p->no = 0 ;
			p ++ ;
			i -- ;
		}
	}
	else if( conte_time == PUFF_FRAME2 ) {
		pos.x = BONE_POS( 0, BONE_FOOT )->x ;
		pos.y = BONE_POS( 0, BONE_FOOT )->y ;
		pos.z = BONE_POS( 0, BONE_FOOT )->z ;
		v.x = BONE_POS( 0, BONE_FOOT2 )->x - pos.x ;
		v.y = BONE_POS( 0, BONE_FOOT2 )->y - pos.y ;
		v.z = BONE_POS( 0, BONE_FOOT2 )->z - pos.z ;
		pos.x += -v.x ;
		pos.z += -v.z ;
		v.x *= 0.25f ;
		v.z = 0.0f ;
		p = puff ;
		t = puff_pos ;
		i = PUFF_MAX ;
		while( i ) {
			p->pos.x = t->x ;
			p->pos.y = t->y ;
			p->pos.z = t->z ;
			p->v.x = v.x ;
			p->v.y = 0.001f ;
			p->v.z = v.z ;
			p->scale = 0.3f + 0.15f * nlRandom() ;
			p->time = 30 ;
			p->no = 0 ;
			t ++ ;
			p ++ ;
			i -- ;
		}
	}
	if( !game_hold && conte_time < 495 ) {
		p = puff ;
		i = PUFF_MAX ;
		while( i ) {
			if( p->time ) {
				p->pos.x += p->v.x ;
				p->pos.y += p->v.y ;
				p->pos.z += p->v.z ;
				p->v.x *= 0.95f ;
				p->v.z *= 0.95f ;
				p->scale += 0.05f ;
				if( p->scale > 1.0f ) p->scale = 1.0f ;
				p->no ++ ;
				if( p->no == PUFF_STEP ) p->no = PUFF_STEP - 1 ;
				p->time -- ;
			}
			p ++ ;
			i -- ;
		}
	}
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	p = puff ;
	i = PUFF_MAX ;
	while( i ) {
		if( p->time ) {
			v.x = p->pos.x - cam_x ;
			v.y = p->pos.y - cam_y ;
			v.z = p->pos.z - cam_z ;
			r = nlScalor( &v ) ;
			r = ( r - 0.8f ) / r ;
			pos.x = cam_x + v.x * r ;
			pos.y = cam_y + v.y * r ;
			pos.z = cam_z + v.z * r ;
			mtx_load_d( &view_mtx ) ;
			nlTranslateV( &pos ) ;
			mtx_rot_y( cam_ang_y ) ;
			mtx_rot_x( -cam_ang_x ) ;
			mtx_scale_xy( p->scale, p->scale ) ;
			obj_put_lit_a( efc_obj[puff_no[p->no]], 0.999f ) ;
		}
		p ++ ;
		i -- ;
	}
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
}
