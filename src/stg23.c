/* Stage 23: the places of three scenes. In one a poster lifts from a wall in a street; the others are
   in a desert as the sun goes down, and in one of them the sun flares in the lens. */
#include "types.h"
#include "sega.h"
#include "matrix.h"
#include "gamenow.h"
#include "modelobj.h"
#include "stg.h"
#include "conte.h"
#include "camera.h"
#include "stgnow.h"

#define ANIM_MAX	120

#define SCENE_POSTER	30			/* a poster lifts from its wall */
#define SCENE_FLARE		33

#define EFC_GLARE		143			/* an effect's model */

/* the models of the stage's file that are drawn by name */
enum {
	OBJ_STREET,					/* SCENE_POSTER's: a picture of a street, */
	OBJ_WALL,					/* the wall the poster is on, */
	OBJ_GROUND,					/* the desert's ground, */
	OBJ_POLE,					/* and a pole */
	OBJ_SUNSET = 125			/* a picture of the desert's sun, far off */
} ;

Sint32 **stg23_obj ;
Sint32 stg23_time ;
Sint32 stg23_anim_no ;
Sint32 unk_0C2A44EC[6] ;		/* never used; could be stg24.c's */

/* the poster's models, one a frame: its front, lit, and its back, drawn after it */
static Sint32 poster_tbl[ANIM_MAX] = {
	 64,  64,  75,  75,  86,  86,  97,  97, 108, 108,
	119, 119, 121, 121, 122, 122, 123, 123,  65,  65,
	 66,  66,  67,  67,  68,  68,  69,  69,  70,  70,
	 71,  71,  72,  72,  73,  73,  74,  74,  76,  76,
	 77,  77,  78,  78,  79,  79,  80,  80,  81,  81,
	 82,  82,  83,  83,  84,  84,  85,  85,  87,  87,
	 88,  88,  89,  89,  90,  90,  91,  91,  92,  92,
	 93,  93,  94,  94,  95,  95,  96,  96,  98,  98,
	 99,  99, 100, 100, 101, 101, 102, 102, 103, 103,
	104, 104, 105, 105, 106, 106, 107, 107, 109, 109,
	110, 110, 111, 111, 112, 112, 113, 113, 114, 114,
	115, 115, 116, 116, 117, 117, 118, 118, 120, 120,
} ;

static Sint32 poster_back_tbl[ANIM_MAX] = {
	  4,   4,  15,  15,  26,  26,  37,  37,  48,  48,
	 59,  59,  61,  61,  62,  62,  63,  63,   5,   5,
	  6,   6,   7,   7,   8,   8,   9,   9,  10,  10,
	 11,  11,  12,  12,  13,  13,  14,  14,  16,  16,
	 17,  17,  18,  18,  19,  19,  20,  20,  21,  21,
	 22,  22,  23,  23,  24,  24,  25,  25,  27,  27,
	 28,  28,  29,  29,  30,  30,  31,  31,  32,  32,
	 33,  33,  34,  34,  35,  35,  36,  36,  38,  38,
	 39,  39,  40,  40,  41,  41,  42,  42,  43,  43,
	 44,  44,  45,  45,  46,  46,  47,  47,  49,  49,
	 50,  50,  51,  51,  52,  52,  53,  53,  54,  54,
	 55,  55,  56,  56,  57,  57,  58,  58,  60,  60,
} ;

static void stg23_poster( void ) ;
static void stg23_desert( void ) ;
static void stg23_fog( void ) ;
static void stg23_flare( void ) ;

void stg23_init( Sint32 slot )
{
	stg23_obj = &stg_obj[slot][0] ;
	STG_LIGHT_INIT( 0.7f, 0x2200, 0x9A30, 1.0f, 1.0f, 1.0f ) ;
	stg23_time = 0 ;
	stg23_anim_no = 0 ;
}

void stg23_main( Sint32 slot )
{
	nlObjPutSetVtxColorMode( 1 ) ;
	stg23_obj = &stg_obj[slot][0] ;
	switch( scene_now ) {
	case SCENE_POSTER :
		stg23_poster() ;
		break ;
	case SCENE_FLARE :
		stg23_desert() ;
		stg23_fog() ;
		stg23_flare() ;
		break ;
	default :
		stg23_desert() ;
		break ;
	}
}

/* the wall, and its poster, which begins to lift after 185 frames and stops at its last model */
static void stg23_poster( void )
{
	if( game_hold == 0 ) {
		stg23_time ++ ;
		if( stg23_time >= 186 ) {
			stg23_anim_no ++ ;
			if( stg23_anim_no == ANIM_MAX ) stg23_anim_no = ANIM_MAX - 1 ;
		}
	}
	stg_light_put() ;
	mtx_load_d( &view_mtx ) ;
	nlTranslate( 0.0f, 1.0f, 0.0f ) ;
	obj_put_lit( stg23_obj[OBJ_WALL] ) ;
	obj_put( stg23_obj[OBJ_POLE] ) ;
	nlTranslate( 0.01f, -0.05f, 0.21f ) ;
	if( conte_time < 60 || conte_time > 149 ) {
		obj_put_lit( stg23_obj[poster_tbl[stg23_anim_no]] ) ;
		obj_put( stg23_obj[poster_back_tbl[stg23_anim_no]] ) ;
	}
	mtx_load_d( &view_mtx ) ;
	nlTranslate( -0.9f, 0.5f, -4.1f ) ;
	obj_put_lit( stg23_obj[OBJ_STREET] ) ;
}

/* the ground, and the sun's picture far off, put elsewhere for each of the camera's views */
static void stg23_desert( void )
{
	stg_light_put() ;
	if( conte_time < 90 ) {
		mtx_load_d( &view_mtx ) ;
		nlTranslate( 0.0f, 1.0f, 0.0f ) ;
		obj_put_lit( stg23_obj[OBJ_GROUND] ) ;
		nlTranslate( -4.9f + 0.1f, 8.897f, 194.68f ) ;
		mtx_rot_y( 0x8000 ) ;
		mtx_scale_xy( 19.099f, 19.099f ) ;
		nlSetScaleFactor( 40.0f ) ;
		obj_put_lit( stg23_obj[OBJ_SUNSET] ) ;
	}
	else if( conte_time < 135 ) {
		mtx_load_d( &view_mtx ) ;
		nlTranslate( 0.0f, 1.0f, 0.0f ) ;
		obj_put_lit( stg23_obj[OBJ_GROUND] ) ;
		nlTranslate( -32.9f, 24.1f, 4.4f + 0.1f ) ;
		mtx_rot_y( 0x3600 ) ;
		mtx_scale_xy( -4.9f, -4.9f ) ;
		nlSetScaleFactor( 40.0f ) ;
		obj_put_lit( stg23_obj[OBJ_SUNSET] ) ;
	}
	else {
		mtx_load_d( &view_mtx ) ;
		nlTranslate( 0.0f, 1.0f, 0.0f ) ;
		obj_put_lit( stg23_obj[OBJ_GROUND] ) ;
		nlTranslate( -4.9f + 0.1f, 8.897f, 194.68f ) ;
		mtx_rot_y( 0x8000 ) ;
		mtx_scale_xy( 19.099f, 19.099f ) ;
		nlSetScaleFactor( 20.0f ) ;
		obj_put_lit( stg23_obj[OBJ_SUNSET] ) ;
	}
}

static void stg23_fog( void )
{
	Float *p ;
	Sint32 i, start, end ;

	p = fog_table ;
	end = 128 ;
	start = 125 ;
	fog_busy = 1 ;
	fog_color = 0xFFA454 ;
	fog_density = 55602.0f ;
	STG_FOG_TABLE( p, i, start, end ) ;
	fog_busy = 0 ;
}

/* a light's flare in the lens: its ghosts lie on the line from the camera to it */
static void stg23_flare( void )
{
	VECTOR v, pos, light ;
	Sint32 ang ;
	Float len, r, s, a, a2, a3, d1, d2, d3, d4, d5 ;

	light.x = -19.1f ;
	light.y = 7.0f ;
	light.z = 73.7f ;
	ang = ( Uint32 )( cam_ang_y + 0x8C00 ) % 0x10000 ;
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	v.x = light.x - cam_x ;
	v.y = light.y - cam_y ;
	v.z = light.z - cam_z ;
	len = nlScalor( &v ) ;

	FLARE_PLACE( 0.5f ) ;
	s = 0.6f + 1.0f * nlCos( ang ) ;
	a = 0.4f + 0.1f * nlRandom() ;
	mtx_scale_xy( s * 0.02f, s * 0.02f ) ;
	obj_put_lit_a( efc_obj[EFC_GLARE], a ) ;

	a2 = 0.55f + 0.25f * nlRandom() ;
	FLARE_DIST( d1, 0.02f, 0.04f, 2.5f ) ;
	FLARE_PLACE( 0.49f ) ;
	mtx_rot_z( ang + 0x8000 ) ;
	FLARE_PUT( EFC_GHOST_SOFT, d1, 0.02f, a2 ) ;
	FLARE_PUT( EFC_GHOST_SOFT, -d1, 0.02f, a2 * 0.3f ) ;

	FLARE_DIST( d2, 0.025f, 0.06f, 2.5f ) ;
	FLARE_PLACE( 0.48f ) ;
	mtx_rot_z( ang + 0x8000 ) ;
	FLARE_PUT( EFC_GHOST, d2, 0.02f, a2 * 0.7f ) ;
	FLARE_PUT( EFC_GHOST, -d2, 0.03f, a2 * 0.3f ) ;

	FLARE_DIST( d3, 0.04f, 0.15f, 2.5f ) ;
	FLARE_PLACE( 0.47f ) ;
	mtx_rot_z( ang + 0x8000 ) ;
	FLARE_PUT( EFC_GHOST_RAINBOW, d3, 0.02f, a2 ) ;
	FLARE_PUT( EFC_GHOST_RAINBOW, -d3, 0.02f, a2 * 0.3f ) ;

	a3 = 0.55f + 0.25f * nlRandom() ;
	FLARE_DIST( d4, 0.06f, 0.25f, 2.5f ) ;
	FLARE_PLACE( 0.46f ) ;
	mtx_rot_z( ang + 0x8000 ) ;
	FLARE_PUT( EFC_GHOST, d4, 0.01f, a3 * 0.5f ) ;

	FLARE_DIST( d5, 0.06f, 0.28f, 2.5f ) ;
	FLARE_PLACE( 0.45f ) ;
	mtx_rot_z( ang + 0x8000 ) ;
	FLARE_PUT( EFC_GHOST_RING, d5, 0.03f, a3 ) ;
}
