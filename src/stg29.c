/* Stage 29: a living room, and the show its television has on. The television bursts and throws off
   smoke and chips; the show's eight lamps throw their beams, and a light flares in the lens. */
#include "types.h"
#include "sega.h"
#include "matrix.h"
#include "gamenow.h"
#include "modelobj.h"
#include "stg.h"
#include "conte.h"
#include "camera.h"
#include "stgnow.h"
#include "strip.h"

#define LAMP_MAX	8
#define SWING_MAX	4
#define CHIP_MAX	20
#define CHIP_TIME	30
#define SMOKE_MAX	5
#define SMOKE_TIME	65

#define SCENE_BEAM		49
#define SCENE_ROOM		50
#define SCENE_BEAM2		108			/* SCENE_BEAM's hall, from its frame BEAM2_START on */
#define BEAM2_START		80
#define BURST_START		340

/* the models of the stage's file that are drawn by name */
enum {
	OBJ_GLOW,
	OBJ_BOOKCASE,				/* the living room */
	OBJ_CHAIR,
	OBJ_SOFA,
	OBJ_LAMP_TABLE,
	OBJ_COAT_STAND = 6,
	OBJ_FLOOR = 16,
	OBJ_TV_PICTURE,				/* the show, as texdraw.c draws it; see stg29_uv */
	OBJ_TV_LIGHT = 23,			/* flickers, as OBJ_TV_LINES does */
	OBJ_POSTER,
	OBJ_LAMP_BASE = 27,			/* a lamp of the show: its base, its arm, */
	OBJ_LAMP_ARM,
	OBJ_LAMP_BEAM,				/* its beam */
	OBJ_CEILING,
	OBJ_SWING,					/* a beam that swings */
	OBJ_STAGE_BACK,				/* the hall of the show */
	OBJ_HALL_FLOOR,
	OBJ_STAGE,
	OBJ_LAMP_HEAD,				/* and the lamp's head */
	OBJ_HALL1,
	OBJ_HALL2,
	OBJ_HALL3,
	OBJ_TABLE = 40,
	OBJ_CHEST,
	OBJ_TV,
	OBJ_TV_LINES,
	OBJ_WALL1,
	OBJ_WALL2,
	OBJ_WALL3
} ;

/* a beam that swings about its place */
typedef struct SWING {
	Sint32	ang;			/* 0x0: of the swing's sine */
	Sint32	width;			/* 0x4 */
	Sint32	add;			/* 0x8 */
} SWING;

typedef struct CHIP {
	VECTOR	pos;			/* 0x00 */
	VECTOR	v;				/* 0x0C */
	Float	scale;			/* 0x18 */
	Sint32	rx, ry;			/* 0x1C */
	Sint32	rx_add, ry_add;	/* 0x24 */
	Uint16	time;			/* 0x2C: frames left; not shown until CHIP_TIME */
	Uint16	no;				/* 0x2E */
} CHIP;

typedef struct SMOKE {
	VECTOR	pos;			/* 0x00 */
	VECTOR	v;				/* 0x0C */
	Float	scale;			/* 0x18 */
	Uint16	time;			/* 0x1C: frames left; not shown until SMOKE_TIME */
} SMOKE;

Uint32 stg29_time ;
Sint32 unk_0C2A679C ;			/* never used, nor are the others without a name; */
#pragma aligndata8( stg29_mtx )
MATRIX stg29_mtx ;
Sint32 unk_0C2A67E0[18] ;
VECTOR beam_ofs ;				/* nothing sets it, */
Sint32 unk_0C2A6834[15] ;
VECTOR glow_pos ;				/* nor this, */
Sint32 unk_0C2A687C[57] ;
SWING swing[SWING_MAX] ;
Sint32 unk_0C2A6990 ;			/* this one is cleared, never read */
Float swing_alpha ;
CHIP chip[CHIP_MAX] ;
SMOKE smoke[SMOKE_MAX] ;
Sint32 **stg29_obj ;
Sint32 unk_0C2A6DFC ;
Float glow_scale ;				/* nor this: the glow is never drawn */
Sint32 unk_0C2A6E04 ;

static PLACE lamp_tbl[LAMP_MAX] = {
	{ { -1.6f, -0.65f, 1.3f }, 0xD800, 0x4A00, 0 },
	{ { -1.6f, -0.65f, 3.3f }, 0xE000, 0x4600, 0 },
	{ { -1.6f, -0.65f, 5.3f }, 0xE800, 0x4400, 0 },
	{ { -1.6f, -0.65f, 7.3f }, 0xF000, 0x4200, 0 },
	{ { 1.6f, -0.65f, 1.3f }, 0xD800, 0xB900, 0 },
	{ { 1.6f, -0.65f, 3.3f }, 0xE000, 0xBB00, 0 },
	{ { 1.6f, -0.65f, 5.3f }, 0xEE00, 0xBE00, 0 },
	{ { 1.6f, -0.65f, 7.3f }, 0xF000, 0xC000, 0 },
} ;

/* the beams, from their lamps */
static PLACE beam_tbl[LAMP_MAX] = {
	{ { -0.07f, 0.0f, -0.07f }, 0xF900, 0x400, 0xD200 },
	{ { -0.07f, 0.0f, -0.07f }, 0xF900, 0x400, 0xD200 },
	{ { -0.07f, 0.0f, -0.07f }, 0xF900, 0x400, 0xD200 },
	{ { -0.07f, 0.0f, -0.07f }, 0xF900, 0x400, 0xD200 },
	{ { 0.09f, 0.0f, -0.07f }, 0xF900, 0x400, 0x3800 },
	{ { 0.09f, 0.0f, -0.07f }, 0xF900, 0x400, 0x3800 },
	{ { 0.09f, 0.0f, -0.07f }, 0xF900, 0x400, 0x3800 },
	{ { 0.09f, 0.0f, -0.07f }, 0xF900, 0x400, 0x3800 },
} ;

static PLACE shine_tbl[8] = {
	{ { 1.07f, 3.84f, 0.75f }, 0x2800, 0xF500, 0 },
	{ { 1.31f, 4.24f, 0.0f }, 0x1200, 0xF600, 0 },
	{ { -2.31f, 3.37f, 0.84f }, 0x1800, 0, 0 },
	{ { -2.43f, 3.75f, 0.0f }, 0x1700, 0, 0 },
	{ { 3.08f, 4.06f, 0.0f }, 0, 0, 0 },
	{ { 3.13f, 3.98f, 0.0f }, 0xE00, 0, 0 },
	{ { -3.43f, 2.92f, 0.0f }, 0, 0, 0 },
	{ { -3.26f, 2.8f, 0.0f }, 0, 0, 0 },
} ;

static Sint32 shine_no[8] = {
	8, 9, 10, 11, 12, 13, 14, 11,
} ;

static Sint32 chip_no[CHIP_MAX] = {
	39, 38, 40, 41, 39, 38, 40, 41, 39, 38,
	40, 41, 39, 38, 40, 41, 39, 38, 40, 41,
} ;

/* the smoke's models, by the frames left */
static Sint32 smoke_no[SMOKE_TIME] = {
	115, 115, 115, 115, 115, 115, 114, 114, 114, 114, 114, 114, 113,
	113, 113, 113, 113, 113, 112, 112, 112, 112, 112, 112, 111, 111,
	111, 111, 111, 111, 110, 110, 110, 110, 110, 109, 109, 109, 109,
	109, 108, 108, 108, 123, 123, 123, 122, 122, 122, 121, 121, 121,
	120, 120, 120, 119, 119, 119, 118, 118, 118, 117, 117, 117, 116,
} ;

/* nothing reads it */
static PLACE unused_tbl[4] = {
	{ { -3.64f, -0.2f, -0.42f }, 0, 0, 0 },
	{ { -3.57f, -0.18f, -0.38f }, 0xFE00, 0, 0 },
	{ { 3.64f, -0.2f, -0.42f }, 0, 0, 0 },
	{ { 3.57f, -0.18f, -0.38f }, 0xFE00, 0, 0 },
} ;

static PLACE swing_tbl[SWING_MAX] = {
	{ { 1.36f, 4.45f, 0.0f }, 0xB00, 0x2C00, 0x200 },
	{ { 2.27f, 3.48f, 1.43f }, 0xA00, 0x2600, 0xF800 },
	{ { -2.56f, 4.0f, -0.13f }, 0xF100, 0x3500, 0x200 },
	{ { -2.97f, 2.46f, 1.14f }, 0xE800, 0x3500, 0x100 },
} ;

/* each swing's width and speed */
static Sint32 swing_init_tbl[SWING_MAX][2] = {
	{ -6432, 0x60 },
	{ 2432, 0x80 },
	{ 2768, 0x50 },
	{ 3088, 0x60 },
} ;

/* what the lights' models are called. Nothing reads it */
static char *light_name[16] = {
	"spotbase1", "spotbase2", "tinspot", "spotcone",
	"sidelight_a", "sidelight_b", "bigstreak", "tinarc",
	"light_a1", "light_a2", "light_a3", "light_a4",
	"light_b1", "light_b2", "light_b3", "light_b4",
} ;

static void stg29_room( void ) ;
static void stg29_lamp( Sint32 no ) ;
static void stg29_swing( void ) ;
static void stg29_shine( void ) ;
static void stg29_flare( void ) ;
static void stg29_fog( void ) ;
static void stg29_uv( Sint32 *obj ) ;
static void smoke_init( void ) ;
static void smoke_main( void ) ;
static void chip_init( void ) ;
static void chip_main( void ) ;

void stg29_init( Sint32 slot )
{
	Sint32 i ;

	unk_0C2A6990 = 0 ;
	for( i = 0 ; i < SWING_MAX ; i ++ ) {
		swing[i].ang = 0 ;
		swing[i].width = swing_init_tbl[i][0] ;
		swing[i].add = swing_init_tbl[i][1] ;
	}
	stg29_obj = &stg_obj[slot][0] ;
	STG_LIGHT_INIT( 0.7f, 0, 0x1290, 1.0f, 1.0f, 1.0f ) ;
	obj_fog_set( stg29_obj[OBJ_LAMP_BEAM], 0 ) ;
	stg29_uv( stg29_obj[OBJ_TV_PICTURE] ) ;
	obj_shadow_set( stg29_obj[OBJ_LAMP_BEAM], 0 ) ;
	obj_shadow_set( stg29_obj[OBJ_SWING], 0 ) ;
}

void stg29_main( Sint32 slot )
{
	nlObjPutSetVtxColorMode( 1 ) ;
	stg_light_put() ;
	stg29_obj = &stg_obj[slot][0] ;
	mtx_load_d( &view_mtx ) ;
	nlTranslate( 0.0f, 1.0f, 0.0f ) ;
	mtx_store_d( &stg29_mtx ) ;
	switch( scene_now ) {
	case SCENE_ROOM :
		stg29_room() ;
		break ;
	case SCENE_BEAM :
		stg29_time = conte_time ;
		stg29_beam() ;
		if( game_hold ) break ;
		stg29_fog() ;
		return ;
	case SCENE_BEAM2 :
		stg29_time = conte_time + BEAM2_START ;
		stg29_beam() ;
		if( game_hold ) break ;
		stg29_fog() ;
		return ;
	default :
		stg29_room() ;
		break ;
	}
}

/* the living room: at BURST_START the television bursts */
static void stg29_room( void )
{
	Float col ;

	stg_light_put() ;
	obj_put_lit( stg29_obj[OBJ_WALL1] ) ;
	obj_put( stg29_obj[OBJ_WALL2] ) ;
	obj_put( stg29_obj[OBJ_WALL3] ) ;
	obj_put( stg29_obj[OBJ_TABLE] ) ;
	obj_put( stg29_obj[OBJ_CHEST] ) ;
	obj_put( stg29_obj[OBJ_CEILING] ) ;
	obj_put( stg29_obj[OBJ_COAT_STAND] ) ;
	obj_put( stg29_obj[OBJ_FLOOR] ) ;
	obj_put( stg29_obj[OBJ_LAMP_TABLE] ) ;
	obj_put( stg29_obj[OBJ_BOOKCASE] ) ;
	nlTranslate( 1.55f, 0.0f, 0.75f ) ;
	mtx_rot_y( -0x4000 ) ;
	obj_put_lit( stg29_obj[OBJ_CHAIR] ) ;
	mtx_load_d( &stg29_mtx ) ;
	nlTranslate( 0.0f, 0.0f, -1.4f ) ;
	obj_put_lit( stg29_obj[OBJ_SOFA] ) ;
	mtx_load_d( &stg29_mtx ) ;
	nlTranslate( 0.0f, 0.3f, -1.3f ) ;
	obj_put_lit( stg29_obj[OBJ_POSTER] ) ;
	mtx_load_d( &stg29_mtx ) ;
	nlTranslate( 0.0f, 0.0f, 1.85f ) ;
	mtx_rot_y( 0x8000 ) ;
	obj_put_lit( stg29_obj[OBJ_TV] ) ;
	stg_light_ry = 0x4E00 ;
	stg_light_put() ;
	obj_put_lit( stg29_obj[OBJ_TV_PICTURE] ) ;
	stg_light_ry = 0x1290 ;
	stg_light_put() ;

	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	col = 0.7f + ( nlRand() % 4 ) * 0.1f ;
	fade_color_set( col, col, col ) ;
	obj_put_lit_a( stg29_obj[OBJ_TV_LINES], 0.2f ) ;
	col = 0.7f + 0.3f * nlRandom() ;
	fade_color_set( col, col, col ) ;
	obj_put_lit_a( stg29_obj[OBJ_TV_LIGHT], 0.99f ) ;

	if( !game_hold && conte_time == BURST_START ) {
		smoke_init() ;
		chip_init() ;
	}
	if( conte_time >= BURST_START ) {
		smoke_main() ;
		chip_main() ;
	}
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
}

/* the show */
void stg29_beam( void )
{
	Sint32 i ;
	VECTOR *p ;

	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	stg_light_put() ;
	mtx_load_d( &view_mtx ) ;
	nlTranslate( 0.0f, 1.0f, 0.0f ) ;
	mtx_store_d( &stg29_mtx ) ;
	obj_put_lit( stg29_obj[OBJ_STAGE] ) ;
	obj_put( stg29_obj[OBJ_STAGE_BACK] ) ;
	obj_put( stg29_obj[OBJ_HALL_FLOOR] ) ;
	obj_put( stg29_obj[OBJ_HALL1] ) ;
	obj_put( stg29_obj[OBJ_HALL2] ) ;
	obj_put( stg29_obj[OBJ_HALL3] ) ;
	for( i = LAMP_MAX ; i ; i -- ) stg29_lamp( i ) ;
	if( glow_scale > 0.0f ) {
		mtx_load_d( &stg29_mtx ) ;
		p = &glow_pos ;
		nlTranslate( p->x, p->y, p->z ) ;
		mtx_rot_y( cam_ang_y ) ;
		mtx_rot_x( -cam_ang_x ) ;
		nlScale( glow_scale, glow_scale, glow_scale ) ;
		obj_put_lit_a( stg29_obj[OBJ_GLOW], 0.999f ) ;
	}
	stg29_swing() ;
	stg29_shine() ;
	if( stg29_time >= 280 && stg29_time < 355 ) stg29_flare() ;
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
}

/* a lamp on its two joints, and its beam */
static void stg29_lamp( Sint32 no )
{
	PLACE *p ;
	VECTOR *o ;

	p = &lamp_tbl[LAMP_MAX - no] ;
	mtx_load_d( &stg29_mtx ) ;
	nlTranslate( p->pos.x, p->pos.y, p->pos.z ) ;
	obj_put_lit( stg29_obj[OBJ_LAMP_BASE] ) ;
	nlTranslate( 0.0f, 0.395f, 0.0f ) ;
	mtx_rot_y( p->ry ) ;
	obj_put_lit( stg29_obj[OBJ_LAMP_ARM] ) ;
	nlTranslate( 0.0f, 0.155f, 0.0f ) ;
	mtx_rot_x( p->rx ) ;
	obj_put_lit( stg29_obj[OBJ_LAMP_HEAD] ) ;

	p = &beam_tbl[LAMP_MAX - no] ;
	o = &beam_ofs ;
	nlTranslate( p->pos.x + o->x, p->pos.y, p->pos.z + o->z ) ;
	mtx_rot_z( p->rz ) ;
	mtx_rot_y( p->ry ) ;
	mtx_rot_x( p->rx ) ;
	nlScale( 1.0f, 1.0f, 1.0f + o->y ) ;
	scale_set( 1.0f + o->y ) ;
	obj_put_lit_a( stg29_obj[OBJ_LAMP_BEAM], 0.3f ) ;
}

/* the four beams that swing; they fade out from frame 350 to 400 */
static void stg29_swing( void )
{
	PLACE *p ;
	Sint32 i, ang ;

	if( game_hold == 0 ) {
		for( i = 0 ; i < SWING_MAX ; i ++ ) swing[i].ang += swing[i].add ;
	}
	if( stg29_time < 350 ) swing_alpha = 0.5f ;
	else if( stg29_time < 400 ) swing_alpha = ( 400 - stg29_time ) * 0.01f ;
	else swing_alpha = 0.0f ;
	nlObjPutSetVtxColorMode( 0 ) ;
	p = swing_tbl ;
	for( i = 0 ; i < SWING_MAX ; i ++, p ++ ) {
		ang = swing[i].width * nlSin( swing[i].ang ) ;
		mtx_load_d( &stg29_mtx ) ;
		nlTranslate( p->pos.x, p->pos.y, p->pos.z ) ;
		mtx_rot_z( p->rz + ang ) ;
		mtx_rot_y( p->ry ) ;
		mtx_rot_x( p->rx ) ;
		obj_put_lit_a( stg29_obj[OBJ_SWING], swing_alpha ) ;
	}
	nlObjPutSetVtxColorMode( 1 ) ;
}

static void stg29_shine( void )
{
	PLACE *p ;
	Sint32 i ;

	p = shine_tbl ;
	i = 8 ;
	do {
		mtx_load_d( &stg29_mtx ) ;
		nlTranslate( p->pos.x, p->pos.y, p->pos.z ) ;
		mtx_rot_z( p->rz ) ;
		mtx_rot_y( p->ry ) ;
		mtx_rot_x( p->rx ) ;
		obj_put_lit_a( stg29_obj[shine_no[8 - i]], 0.999f ) ;
		p ++ ;
	} while( -- i ) ;
}

/* a light's flare in the lens: its ghosts lie on the line from the camera to it */
static void stg29_flare( void )
{
	VECTOR v, pos, light ;
	Sint32 ang ;
	Float len, r, a, a2, d1, d2, d3, d4, d5 ;

	light.x = 3.08f ;
	light.y = 5.06f ;
	light.z = 0.0f ;
	ang = ( cam_ang_y + 0x2000 ) & 0xFFFF ;
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	v.x = light.x - cam_x ;
	v.y = light.y - cam_y ;
	v.z = light.z - cam_z ;
	len = nlScalor( &v ) ;

	a = 0.55f + 0.25f * nlRandom() ;
	FLARE_DIST( d1, 0.02f, 0.04f, 2.0f ) ;
	FLARE_PLACE( 0.49f ) ;
	mtx_rot_z( ang + 0x8000 ) ;
	FLARE_PUT( EFC_GHOST_SOFT, d1, 0.03f, a ) ;
	FLARE_PUT( EFC_GHOST_SOFT, -d1, 0.03f, a * 0.3f ) ;

	FLARE_DIST( d2, 0.025f, 0.06f, 2.0f ) ;
	FLARE_PLACE( 0.48f ) ;
	mtx_rot_z( ang + 0x8000 ) ;
	FLARE_PUT( EFC_GHOST, d2, 0.03f, a * 0.7f ) ;
	FLARE_PUT( EFC_GHOST, -d2, 0.04f, a * 0.3f ) ;

	FLARE_DIST( d3, 0.04f, 0.15f, 2.0f ) ;
	FLARE_PLACE( 0.47f ) ;
	mtx_rot_z( ang + 0x8000 ) ;
	FLARE_PUT( EFC_GHOST_RAINBOW, d3, 0.03f, a ) ;
	FLARE_PUT( EFC_GHOST_RAINBOW, -d3, 0.03f, a * 0.3f ) ;

	a2 = 0.55f + 0.25f * nlRandom() ;
	FLARE_DIST( d4, 0.06f, 0.25f, 2.0f ) ;
	FLARE_PLACE( 0.46f ) ;
	mtx_rot_z( ang + 0x8000 ) ;
	FLARE_PUT( EFC_GHOST, d4, 0.02f, a2 * 0.5f ) ;

	FLARE_DIST( d5, 0.06f, 0.28f, 2.0f ) ;
	FLARE_PLACE( 0.45f ) ;
	mtx_rot_z( ang + 0x8000 ) ;
	FLARE_PUT( EFC_GHOST_RING, d5, 0.05f, a2 ) ;
}

/* the fog clears from frame 350 to 414 */
static void stg29_fog( void )
{
	Float *p ;
	Sint32 i, start, end ;

	p = fog_table ;
	if( stg29_time < 350 ) end = 128 ;
	else if( stg29_time < 414 ) end = 128 - ( stg29_time - 350 ) * 2 ;
	else end = 0 ;
	start = 0 ;
	fog_busy = 1 ;
	fog_color = 0xE4E4C1 ;
	for( i = 0 ; i < start ; i ++, p ++ ) *p = 1.0f ;
	for( i = start ; i < end ; i ++, p ++ ) *p = 1.0f - ( Float )( i - start ) / ( end - start ) ;
	for( i = end ; i < FOG_TBL_MAX ; i ++, p ++ ) *p = 0.0f ;
	fog_density = 154.0f ;
	fog_busy = 0 ;
}

/* turn the negative v's of a model's vertices positive, and flag them */
static void stg29_uv( Sint32 *obj )
{
	Sint32 i, n ;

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
				if( 0.0f > ( ( STG_VTX * )obj )->v.f ) {
					( ( STG_VTX * )obj )->v.f = -( ( ( STG_VTX * )obj )->v.f * 1.0f ) ;
					( ( STG_VTX * )obj )->v.flag |= 1 ;
				}
				obj += VTX_SIZE ;
			}
			else obj += VTX_REF ;
		}
	}
}

static void smoke_init( void )
{
	SMOKE *p ;
	Sint32 i ;
	VECTOR v[SMOKE_MAX] = {
		{ -0.11f, 0.02f, -0.08f },
		{ -0.12f, 0.05f, -0.07f },
		{ -0.005f, 0.03f, -0.02f },
		{ -0.075f, 0.06f, -0.13f },
		{ -0.065f, 0.05f, -0.12f },
	} ;

	p = smoke ;
	i = SMOKE_MAX ;
	do {
		p->pos.x = 0.0f ;
		p->pos.y = 1.7f ;
		p->pos.z = 1.85f ;
		p->v.x = v[SMOKE_MAX - i].x ;
		p->v.y = v[SMOKE_MAX - i].y ;
		p->v.z = v[SMOKE_MAX - i].z ;
		p->scale = 0.5f + 0.5f * nlRandom() ;
		p->time = SMOKE_TIME + nlRand() % 3 ;
		p ++ ;
	} while( -- i ) ;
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
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	p = smoke ;
	i = SMOKE_MAX ;
	while( i ) {
		if( p->time < SMOKE_TIME ) {
			mtx_load_d( &view_mtx ) ;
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

static void chip_init( void )
{
	CHIP *p ;
	Sint32 i ;

	p = chip ;
	i = CHIP_MAX ;
	do {
		p->pos.x = 0.0f ;
		p->pos.y = 2.0f ;
		p->pos.z = 1.85f ;
		p->v.x = -0.1f - 0.18f * nlRandom() ;
		p->v.y = 0.02f + 0.18f * nlRandom() ;
		p->v.z = -0.1f - 0.15f * nlRandom() ;
		p->scale = 0.1f + 0.05f * nlRandom() ;
		p->rx_add = nlRand() & 0xFFF ;
		p->ry_add = nlRand() & 0xFFF ;
		p->time = CHIP_TIME + nlRand() % 5 ;
		p->no = CHIP_MAX - i ;
		p ++ ;
	} while( -- i ) ;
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
				if( p->time < CHIP_TIME ) {
					p->pos.x += p->v.x ;
					p->pos.y += p->v.y ;
					p->pos.z += p->v.z ;
					p->rx += p->rx_add ;
					p->ry += p->ry_add ;
					p->v.x *= 0.98f ;
					p->v.z *= 0.98f ;
					p->v.y -= 0.001f ;
				}
				p->time -- ;
			}
			p ++ ;
			i -- ;
		}
	}
	fade_color_set( 0.5f, 0.5f, 0.5f ) ;
	p = chip ;
	i = CHIP_MAX ;
	while( i ) {
		if( p->time && p->time < CHIP_TIME ) {
			mtx_load_d( &view_mtx ) ;
			nlTranslateV( &p->pos ) ;
			mtx_rot_y( p->ry ) ;
			mtx_rot_x( p->rx ) ;
			mtx_scale_xy( p->scale, p->scale ) ;
			obj_put_lit( efc_obj[chip_no[p->no]] ) ;
		}
		p ++ ;
		i -- ;
	}
}
