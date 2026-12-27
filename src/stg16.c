/* Stage 16, wooden towers and walkways over a pond with falls, and stage 26, the same at night: the models
   are ag2_*. The wooden fences break when a fighter is thrown at them. */
#include "types.h"
#include "sega.h"
#include "matrix.h"
#include "gamenow.h"
#include "stg_id.h"
#include "player.h"
#include "winpose.h"
#include "modelobj.h"
#include "replay.h"
#include "stg.h"
#include "water.h"
#include "puff.h"
#include "fence.h"
#include "hitmap.h"
#include "system.h"
#include "camera.h"
#include "light.h"
#include "line.h"
#include "plwork.h"
#include "stgnow.h"
#include "strip.h"
#include "angle.h"

#define WATER_Y			1.31f		/* how high the pond is */

#define DRAW_MAX		62
#define MOUNT_MAX		6
#define NO_SHADOW_MAX	94
#define POND_MAX		16
#define SPRAY_MAX		14
#define WALK_MAX		10
#define TRNSL_MAX		12
#define TREE_MAX		2
#define POND_VTX		370
#define FALL_VTX		150
#define FALL_MAX		11
#define TIME_MAX		0x7FFF
#define TIME_START		120		/* frames of stg_time before the fighters make rings, splashes and puffs */

#define FOG_DAY			0xF8FDDC

typedef struct STG16_DRAW {
	Sint32	no;				/* 0x0: in the stage's file */
	Sint8	disp;			/* 0x4 */
	char	*name;			/* 0x8 */
} STG16_DRAW;

static Float fall_u[FALL_MAX][FALL_VTX] ;	/* the textures' places, to set back */
static Float pond_u[POND_VTX] ;
static Float unk_0C299348[POND_VTX] ;
static Sint32 day ;
static Sint32 stg_cnt ;
static Uint32 tex_pond[POND_MAX] ;
static Uint32 tex_spray[SPRAY_MAX] ;
static Sint8 wait_old[PL_MAX] ;
static Sint8 is_set ;
static Sint32 stg_time ;					/* frames since frame_over was last set; TIME_MAX until it is */
static void ( *stg_put_lit )( Sint32 *obj ) ;
static void ( *stg_put )( Sint32 *obj ) ;
static PIECE_WORK piece ;
static Uint8 broken[FENCE_MAX] ;

/* the models of the stage's file that are drawn by name */
enum {
	OBJ_SKY = 71,				/* by its place among the names and its light at night */
	OBJ_TREE = 95,				/* ag2_tr, always turned to the camera */
	OBJ_FALL1 = 105,			/* the falls */
	OBJ_FALL2,
	OBJ_FALL3,
	OBJ_SPRAY_TEX,				/* what holds the spray's textures */
	OBJ_SPRAY1,
	OBJ_POND,
	OBJ_SPRAY2,
	OBJ_SPRAY3,
	OBJ_SPRAY4,
	OBJ_FALL4,
	OBJ_FALL5,
	OBJ_FALL6,
	OBJ_FALL7,
	OBJ_FALL8,
	OBJ_FALL9,
	OBJ_POND_TEX,				/* what holds the pond's */
	OBJ_FALL10,
	OBJ_FALL11
} ;

/* the stage, then the six mountains far off, all drawn each frame */
static STG16_DRAW draw_tbl[DRAW_MAX] = {
	{ 0, 1, "ag2_2f" },
	{ 1, 1, "ag2_3f" },
	{ 2, 1, "ag2_4f" },
	{ 3, 1, "ag2_5f" },
	{ 4, 1, "ag2_6f" },
	{ 25, 1, "ag2_fr1" },
	{ 26, 1, "ag2_fr2" },
	{ 27, 1, "ag2_gkd1_top" },
	{ 28, 1, "ag2_gkd1_und" },
	{ 29, 1, "ag2_gkd2_top" },
	{ 30, 1, "ag2_gkd2_und" },
	{ 31, 1, "ag2_gkd3_top" },
	{ 32, 1, "ag2_gkd3_und" },
	{ 33, 1, "ag2_gkd4_top" },
	{ 34, 1, "ag2_gkd4_und" },
	{ 35, 1, "ag2_gkd5_top" },
	{ 36, 1, "ag2_gkd5_und" },
	{ 37, 1, "ag2_kd1" },
	{ 38, 1, "ag2_kd2" },
	{ 39, 1, "ag2_kd3" },
	{ 40, 1, "ag2_kd4" },
	{ 41, 1, "ag2_kd5" },
	{ 42, 1, "ag2_kisi1" },
	{ 43, 1, "ag2_kisi2" },
	{ 44, 1, "ag2_kisi3" },
	{ 45, 1, "ag2_kisi4" },
	{ 46, 1, "ag2_kisi5" },
	{ 47, 1, "ag2_kisi6" },
	{ 48, 1, "ag2_kisi7" },
	{ 49, 1, "ag2_ksk1" },
	{ 50, 1, "ag2_mot" },
	{ 53, 1, "ag2_roc1" },
	{ 55, 1, "ag2_roc2" },
	{ 56, 1, "ag2_roc3" },
	{ 57, 1, "ag2_roc4" },
	{ 58, 1, "ag2_roc5" },
	{ 59, 1, "ag2_roc6" },
	{ 60, 1, "ag2_roc7" },
	{ 61, 1, "ag2_roc8" },
	{ 62, 1, "ag2_roc9" },
	{ 54, 1, "ag2_roc10" },
	{ 63, 1, "ag2_roka1_top" },
	{ 64, 1, "ag2_roka1_und" },
	{ 65, 1, "ag2_roka2_top" },
	{ 66, 1, "ag2_roka2_und" },
	{ 67, 1, "ag2_roka3_top" },
	{ 68, 1, "ag2_roka3_und" },
	{ 69, 1, "ag2_roka4_top" },
	{ 70, 1, "ag2_roka4_und" },
	{ 72, 1, "ag2_soko1" },
	{ 73, 1, "ag2_soko2" },
	{ 74, 1, "ag2_soko3" },
	{ 95, 0, "ag2_tr" },
	{ 96, 0, "ag2_udwall1_cl" },
	{ 97, 1, "ag2_udwall2" },
	{ 98, 0, "ag2_udwall2_cl" },
	{ 99, 0, "ag2_udwall3_cl" },
	{ 100, 1, "ag2_wall1" },
	{ 101, 1, "ag2_wall2" },
	{ 102, 1, "ag2_wall3" },
	{ 103, 1, "ag2_wall4" },
	{ 110, 1, "ag2e_pand" },
} ;

static STG16_DRAW mount_tbl[MOUNT_MAX] = {
	{ 5, 1, "ag2_fmot_1" },
	{ 6, 1, "ag2_fmot_2" },
	{ 7, 1, "ag2_fmot_3" },
	{ 8, 1, "ag2_fmot_4" },
	{ 9, 1, "ag2_fmot_5" },
	{ 10, 1, "ag2_fmot_6" },
} ;

/* the models no shadow falls on */
static Sint32 no_shadow[NO_SHADOW_MAX] = {
	0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 25, 26, 27,
	28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41,
	49, 50, 53, 55, 56, 57, 58, 59, 60, 61, 62, 54, 63, 64,
	65, 66, 67, 68, 69, 70, 71, 75, 77, 79, 81, 83, 85, 87,
	89, 91, 93, 76, 78, 80, 82, 84, 86, 88, 90, 92, 94, 95,
	96, 97, 98, 99, 100, 101, 102, 103, 110, 105, 106, 107, 121, 122,
	117, 118, 119, 114, 115, 116, 109, 111, 112, 113,
} ;

/* the order of the pond's textures */
static Sint16 pond_order[POND_MAX] = {
	0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
} ;

/* the walkways */
static Sint32 walk_no[WALK_MAX] = {
	75, 77, 79, 81, 83, 85, 87, 89, 91, 93,
} ;

static Sint32 trnsl_no[TRNSL_MAX] = {
	OBJ_FALL3, OBJ_FALL11, OBJ_FALL7, OBJ_FALL8, OBJ_FALL9, OBJ_FALL4,
	OBJ_FALL5, OBJ_FALL6, OBJ_SPRAY1, OBJ_SPRAY2, OBJ_SPRAY3, OBJ_SPRAY4,
} ;

static FENCE fence[FENCE_MAX] = {
	FENCE_AT( -10.191f, -7.695f, -13.132f, -7.18f, 21, 22 ),
	FENCE_AT( -13.132f, -7.18f, -13.048f, -5.805f, 11, 12 ),
	FENCE_AT( -13.048f, -5.805f, -12.814f, -4.51f, 13, 14 ),
	FENCE_AT( -12.654f, 1.148f, -14.66f, 1.978f, 23, 24 ),
	FENCE_AT( -14.66f, 1.978f, -15.947f, 2.85f, 19, 20 ),
	FENCE_AT( -15.947f, 2.85f, -16.222f, 4.378f, 15, 16 ),
	FENCE_AT( -16.222f, 4.378f, -14.533f, 6.74f, 17, 18 ),
} ;

static Sint32 piece_no[] = {
	123, 124, 125, 126, 127, 128, 129, 130,
} ;

/* walk_no's, seen through */
static Sint32 walk_cl_no[WALK_MAX] = {
	76, 78, 80, 82, 84, 86, 88, 90, 92, 94,
} ;

static VECTOR tree_pos[TREE_MAX] = {
	{ -6.978f, 1.746f, -17.778f },
	{ -10.121f, 1.746f, -12.223f },
} ;

/* a place in the pond where no ring spreads */
static VECTOR land_pos = { -12.2f, 0.0f, -1.6f } ;

static Sint32 trnsl_put( Sint32 slot ) ;
static Sint32 fence_init( Sint32 slot ) ;
static Sint32 fence_main( void ) ;
static Sint32 fence_put( Sint32 slot ) ;
static Sint32 walk_put( Sint32 slot ) ;
static void tree_put( Sint32 slot ) ;
static Sint32 water_move( Sint32 slot, Sint32 cnt ) ;
static Float water_y( Float x, Float z ) ;
static Sint32 obj_tex_get( Sint32 *obj, Uint32 *tbl, Sint32 max ) ;
static Sint32 obj_tex_set( Sint32 *obj, Uint32 adr ) ;
static void obj_uv_move( Sint32 *obj, Float u, Float v ) ;
static void obj_uv_get( Sint32 *obj, Float *tbl, Sint32 max, Sint32 is_v ) ;
static void obj_uv_put( Sint32 *obj, Float *tbl, Sint32 max, Sint32 is_v ) ;
static Sint32 land_ck( Float x, Float z ) ;

#define FOG_SET() \
	if( day ) { \
		stg_fog_set( 3000.0f, 0xFFFFFF ) ; \
		fog_density = 2500.0f ; \
		fog_color = FOG_DAY ; \
	} \
	else stg_fog_clear()

#define LIGHT_SET() \
	if( day ) { \
		STG_LIGHT_INIT( 0.7f, 0x3200, 0x3000, 1.0f, 1.0f, 1.0f ) ; \
	} \
	else { \
		STG_LIGHT_INIT( 0.699999f, 0x2C00, 0xF200, 0.609997f, 0.709997f, 0.949996f ) ; \
	}

void stg16_init( Sint32 slot )
{
	Sint32 i ;
	Sint32 *n, *obj ;
	SPOT_LIGHT *l ;
	STG16_DRAW *p ;
	Sint32 **tbl ;

	is_set = 0 ;
	if( stg_no[stg_bank] == STG_WATER_FALL_NIGHT ) day = 0 ;
	else day = 1 ;
	stg_cnt = 0 ;
	LIGHT_SET() ;
	FOG_SET() ;
	stg_light_put() ;
	puff_init( 0 ) ;
	ring_init() ;
	splash_init() ;
	drop_init() ;
	water_high_clear( 0 ) ;
	water_high_clear( 1 ) ;
	water_ck_set( land_ck ) ;
	water_y_set( water_y ) ;
	fence_init( slot ) ;
	wait_old[0] = wait_old[1] = 0 ;
	tbl = stg_obj[slot] ;
	for( i = NO_SHADOW_MAX, n = no_shadow ; i > 0 ; i --, n ++ ) {
		obj = tbl[*n] ;
		obj_shadow_set( obj, 0 ) ;
	}
	obj_tex_get( tbl[OBJ_POND_TEX], tex_pond, POND_MAX ) ;
	obj_tex_get( tbl[OBJ_SPRAY_TEX], tex_spray, SPRAY_MAX ) ;
	obj = tbl[OBJ_POND] ;
	obj_uv_get( obj, pond_u, POND_VTX, 0 ) ;
	obj = tbl[OBJ_FALL1] ;
	obj_uv_get( obj, fall_u[0], FALL_VTX, 0 ) ;
	obj = tbl[OBJ_FALL2] ;
	obj_uv_get( obj, fall_u[1], FALL_VTX, 0 ) ;
	obj = tbl[OBJ_FALL3] ;
	obj_uv_get( obj, fall_u[2], FALL_VTX, 0 ) ;
	obj = tbl[OBJ_FALL10] ;
	obj_uv_get( obj, fall_u[3], FALL_VTX, 0 ) ;
	obj = tbl[OBJ_FALL11] ;
	obj_uv_get( obj, fall_u[4], FALL_VTX, 0 ) ;
	obj = tbl[OBJ_FALL7] ;
	obj_uv_get( obj, fall_u[5], FALL_VTX, 0 ) ;
	obj = tbl[OBJ_FALL8] ;
	obj_uv_get( obj, fall_u[6], FALL_VTX, 0 ) ;
	obj = tbl[OBJ_FALL9] ;
	obj_uv_get( obj, fall_u[7], FALL_VTX, 0 ) ;
	obj = tbl[OBJ_FALL4] ;
	obj_uv_get( obj, fall_u[8], FALL_VTX, 0 ) ;
	obj = tbl[OBJ_FALL5] ;
	obj_uv_get( obj, fall_u[9], FALL_VTX, 0 ) ;
	obj = tbl[OBJ_FALL6] ;
	obj_uv_get( obj, fall_u[10], FALL_VTX, 0 ) ;
	if( day ) {
		ML_LIGHT( 4, ML_POS, 0.5f, 0.61f, 0.85f, 1.08f, 0, 0, 4.46f, 4.7f, -0.66f ) ;
		ML_LIGHT( 5, ML_POS, 0.0f, 1.0f, 0.92f, 0.79f, 0, 0, -3.26f, 8.4f, -9.0f ) ;
		ML_LIGHT( 6, ML_POS, 0.0f, 1.13f, 0.88f, 0.71f, 0, 0, -7.14f, 4.7f, 9.2f ) ;
		ML_LIGHT( 7, ML_POS, 0.0f, 1.02f, 1.13f, 1.0f, 0, 0, -17.7f, 3.0f, -2.06f ) ;
	}
	else {
		ML_LIGHT( 4, ML_DIR, 0.4f, 0.859989f, 0.829985f, 1.189954f, 0x2600, -0x29400, 0.0f, 0.0f, 0.0f ) ;
		ML_LIGHT( 5, ML_POS, 0.0f, 0.599999f, 0.75f, 2.099983f, 0, 0, 6.73f, 3.9f, 1.1f ) ;
		ML_LIGHT( 6, ML_POS, 0.0f, 0.71f, 0.84f, 0.79f, 0, 0, -5.631718f, 3.8f, 4.890247f ) ;
		ML_LIGHT( 7, ML_POS, 0.0f, 1.54f, 1.0f, 0.29f, 0, 0, -3.51f, 4.4f, -10.0f ) ;
	}
	ml_light_set( 1 ) ;
	mtx_load_d( &view_mtx ) ;
	mtx_move_y( 1.0f ) ;
	for( i = DRAW_MAX, p = draw_tbl ; i > 0 ; i --, p ++ ) nlObjPutMLPreCalcLight( tbl[p->no] ) ;
	for( i = WALK_MAX, n = walk_no ; i > 0 ; i --, n ++ ) nlObjPutMLPreCalcLight( tbl[*n] ) ;
	is_set = 1 ;
	ml_light_end( 1 ) ;
	stg_time = TIME_MAX ;
}

void stg16_main( Sint32 slot )
{
	Sint32 i ;
	STG16_DRAW *p ;
	Sint32 *obj ;
	Sint32 **tbl ;
	void ( *put )( Sint32 *obj ) ;
	Sint8 vtx ;
	Sint8 wait[PL_MAX] ;

	tbl = stg_obj[slot] ;
	vtx = is_set ? 1 : 0 ;
	if( stg_time < TIME_MAX ) stg_time ++ ;
	if( mlt_on && !conte_on ) {		/* both ways give the same routines */
		stg_put_lit = obj_put_lit ;
		stg_put = obj_put ;
	}
	else {
		stg_put_lit = obj_put_lit ;
		stg_put = obj_put ;
	}
	if( game_hold == 0 ) {
		FOG_SET() ;
	}
	LIGHT_SET() ;
	stg_light_put() ;
	mtx_load_d( &view_mtx ) ;
	mtx_move_y( 1.0f ) ;
	if( game_hold == 0 ) {
		water_high_set( 0 ) ;
		water_high_set( 1 ) ;
		stg_cnt ++ ;
	}
	nlObjPutSetVtxColorMode( vtx ) ;
	put = stg_put_lit ;
	for( p = draw_tbl, i = DRAW_MAX ; i > 0 ; i --, p ++ ) {
		if( p->disp == 0 ) continue ;
		obj = tbl[p->no] ;
		if( nlObjPutCheckSideCulling( obj ) == 0 ) continue ;
		( *put )( obj ) ;
		put = stg_put ;
	}
	if( !day ) fade_color_set( 1.0f, 1.0f, 1.0f ) ;
	nlObjPutSetVtxColorMode( 0 ) ;
	put = stg_put_lit ;
	for( p = mount_tbl, i = MOUNT_MAX ; i > 0 ; i --, p ++ ) {
		if( p->disp == 0 ) continue ;
		obj = tbl[p->no] ;
		if( nlObjPutCheckSideCulling( obj ) == 0 ) continue ;
		( *put )( obj ) ;
		put = stg_put ;
	}
	nlObjPutSetVtxColorMode( vtx ) ;
	if( !day ) {
		stg_fade.r = 0.29f ;
		stg_fade.g = 0.47f ;
		stg_fade.b = 0.86f ;
		stg_light_put() ;
	}
	obj_put_lit( tbl[OBJ_SKY] ) ;
	if( !day ) {
		stg_fade.r = 0.609997f ;
		stg_fade.g = 0.709997f ;
		stg_fade.b = 0.949996f ;
		stg_light_put() ;
	}
	if( edge_drop_on ) fence_init( slot ) ;
	if( game_hold == 0 ) fence_main() ;
	nlObjPutSetVtxColorMode( 1 ) ;
	walk_put( slot ) ;
	nlObjPutSetVtxColorMode( 0 ) ;
	if( fight_stat == FS_REPLAY && replay_back ) fence_init( slot ) ;
	trnsl_put( slot ) ;
	fence_put( slot ) ;
	tree_put( slot ) ;
	for( i = 0 ; i < PL_MAX ; i ++ ) wait[i] = win_pose_ck( i ) ;
	if( game_hold == 0 && stg_time > TIME_START ) {
		ring_pl_set() ;
		water_pl_set() ;
		puff_pl_set() ;
	}
	if( ( fight_stat_old != fight_stat && ( fight_stat == FS_START || fight_stat == FS_REPLAY ) ) || wait[0] != wait_old[0] || wait[1] != wait_old[1] ) {
		fence_init( slot ) ;
		ring_clear() ;
		splash_clear() ;
		drop_clear() ;
		water_high_clear( 0 ) ;
		water_high_clear( 1 ) ;
	}
	if( frame_over ) {
		puff_clear() ;
		ring_clear() ;
		if( stg_time <= TIME_START ) splash_clear() ;
		stg_time = 0 ;
	}
	if( game_hold == 0 ) {
		ring_move() ;
		splash_move() ;
		drop_move() ;
		puff_move() ;
		water_move( slot, stg_cnt ) ;
	}
	for( i = 0 ; i < PL_MAX ; i ++ ) wait_old[i] = wait[i] ;
	nlObjPutSetVtxColorMode( 0 ) ;
	ring_draw() ;
	splash_draw() ;
	drop_draw() ;
}

/* the falls and the spray; three falls fade by the camera's place or angle */
static Sint32 trnsl_put( Sint32 slot )
{
	Sint32 i ;
	Sint32 *n ;
	Sint32 *obj ;
	Sint32 ang ;
	Float a ;

	mtx_load_d( &view_mtx ) ;
	mtx_move_y( 1.0f ) ;
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	for( n = trnsl_no, i = TRNSL_MAX ; i > 0 ; i --, n ++ ) {
		obj = stg_obj[slot][*n] ;
		if( nlObjPutCheckSideCulling( obj ) == 0 ) continue ;
		obj_put_lit( obj ) ;
	}
	if( cam_x > -6.0f ) {
		obj_put_lit( stg_obj[slot][OBJ_FALL1] ) ;
		obj_put_lit( stg_obj[slot][OBJ_FALL2] ) ;
	}
	else if( cam_x > -8.0f ) {
		a = cam_x + 8.0f ;
		a *= 0.5f ;
		obj_put_lit_a( stg_obj[slot][OBJ_FALL1], a ) ;
		obj_put_lit_a( stg_obj[slot][OBJ_FALL2], a ) ;
	}
	ang = ( Uint16 )cam_ang_y ;
	if( ang < 0x6000 && ang > 0x2000 ) obj_put_lit( stg_obj[slot][OBJ_FALL10] ) ;
	else if( ang < 0x2000 ) {
		a = ang * ( 1.0f / 0x2000 ) ;
		obj_put_lit_a( stg_obj[slot][OBJ_FALL10], a ) ;
	}
	else if( ang < 0x8000 ) {
		a = ( ang - 0x6000 ) * ( 1.0f / 0x2000 ) ;
		a = 1.0f - a ;
		obj_put_lit_a( stg_obj[slot][OBJ_FALL10], a ) ;
	}
	return 1 ;
}

static Sint32 fence_init( Sint32 slot )
{
	Sint32 **tbl ;
	Uint8 *b ;
	PIECE *p ;
	Sint32 i ;
	Sint32 *n ;
	Uint32 k ;

	tbl = stg_obj[slot] ;
	for( b = broken, i = FENCE_MAX ; i > 0 ; i --, b ++ ) *b = 0 ;
	p = piece.p ;
	for( n = piece_no, k = 0, i = PIECE_MAX ; i > 0 ; i --, p ++, k ++ ) {
		if( k >= sizeof( piece_no ) / sizeof( piece_no[0] ) ) {
			n = piece_no ;
			k = 0 ;
		}
		p->obj = tbl[*n] ;
		n ++ ;
	}
	piece.on = 0 ;
	return 1 ;
}

/* break the fence nearest to a fighter thrown through one, and move the pieces */
static Sint32 fence_main( void )
{
	PL_INFO *hit ;
	FENCE *d, *near ;
	Uint8 *b, *near_b ;
	PIECE *q ;
	Sint32 i ;
	Float len, min ;
	Float r ;
	VECTOR pos, v ;

	hit = NULL ;
	for( i = 0 ; i < PL_MAX ; i ++ ) {
		if( pl_info[i].wall_touch == WT_BREAK ) hit = &pl_info[i] ;
	}
	if( hit ) {
		i = FENCE_MAX ;
		pos.x = hit->x ;
		pos.y = hit->y ;
		pos.z = hit->z ;
		min = 500.0f ;
		d = fence ;
		near = NULL ;
		near_b = NULL ;
		for( b = broken ; i > 0 ; i --, d ++, b ++ ) {
			len = nlLength( &pos, &d->mid ) ;
			if( min > len ) {
				min = len ;
				near = d ;
				near_b = b ;
			}
		}
		if( near ) {
			if( near_b ) *near_b = 1 ;
			v.x = 0.0f - near->n.x ;
			v.y = 0.0f - near->n.y ;
			v.z = 0.0f - near->n.z ;
			nlVoidUnitVector( &v ) ;
			piece.on = 1 ;
			for( q = piece.p, i = PIECE_MAX ; i > 0 ; i --, q ++ ) {
				r = ( i - 0.5f ) * ( 1.0f / PIECE_MAX ) ;
				q->pos.x = near->a.x ;
				q->pos.x += ( near->b.x - near->a.x ) * r ;
				q->pos.y = nlRandom() * 0.5f + 1.75f ;
				q->pos.z = near->a.z ;
				q->pos.z += ( near->b.z - near->a.z ) * r ;
				q->v.x = v.x + nlRandom() - 0.5f ;
				q->v.y = v.y + nlRandom() - 0.25f ;
				q->v.z = v.z + nlRandom() - 0.5f ;
				q->v.x *= 0.05f ;
				q->v.y *= 0.05f ;
				q->v.z *= 0.05f ;
				q->rx = 0 ;
				q->ry = 0 ;
				q->vrx = nlRand() % DEG( 20 ) - DEG( 10 ) ;
				q->vry = nlRand() % DEG( 20 ) - DEG( 10 ) ;
			}
		}
	}
	if( piece.on ) {
		for( i = PIECE_MAX, q = piece.p ; i > 0 ; i --, q ++ ) {
			q->pos.x += q->v.x ;
			q->pos.y += q->v.y ;
			q->pos.z += q->v.z ;
			q->rx += q->vrx ;
			q->ry += q->vry ;
			q->v.y -= 0.0015f ;
		}
	}
	return 1 ;
}

/* the fences, seen through where one is between the camera and a fighter, and the pieces */
static Sint32 fence_put( Sint32 slot )
{
	void ( *put )( Sint32 *obj ) ;
	void ( *put_a )( Sint32 *obj, Float a ) ;
	Sint32 i ;
	FENCE *d ;
	Uint8 *b ;
	PIECE *p ;
	Sint32 **tbl ;
	POINT_XZ a, e, cam, p1, p2 ;
	Sint8 hit ;

	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	tbl = stg_obj[slot] ;
	put = stg_put_lit ;
	put_a = obj_put_lit_a ;
	nlPushMatrix( NULL ) ;
	mtx_load_d( &view_mtx ) ;
	mtx_move_y( 1.0f ) ;
	cam.x = cam_x ;
	cam.z = cam_z ;
	p1.x = pl_info[0].x ;
	p1.z = pl_info[0].z ;
	p2.x = pl_info[1].x ;
	p2.z = pl_info[1].z ;
	for( d = fence, i = FENCE_MAX, b = broken ; i > 0 ; i --, d ++, b ++ ) {
		if( *b ) continue ;
		a.x = d->a.x ;
		a.z = d->a.z ;
		e.x = d->b.x ;
		e.z = d->b.z ;
		hit = ( line_ck( &a, &e, &cam, &p1 ) || line_ck( &a, &e, &cam, &p2 ) ) ;
		if( hit ) ( *put_a )( tbl[d->cl_no], 0.4f ) ;
		else ( *put )( tbl[d->no] ) ;
	}
	if( piece.on ) {
		nlPushMatrix( NULL ) ;
		p = piece.p ;
		for( i = PIECE_MAX ; i > 0 ; i --, p ++ ) {
			mtx_load_d( &view_mtx ) ;
			nlTranslate( p->pos.x, p->pos.y, p->pos.z ) ;
			mtx_rot_x( p->rx ) ;
			mtx_rot_y( p->ry ) ;
			( *put )( p->obj ) ;
		}
		nlPopMatrix( 1 ) ;
	}
	nlPopMatrix( 1 ) ;
	return 1 ;
}

#pragma inline( list_put )
static void list_put( Sint32 **tbl, Sint32 *n )
{
	Sint32 i ;

	nlPushMatrix( NULL ) ;
	mtx_load_d( &view_mtx ) ;
	mtx_move_y( 1.0f ) ;
	for( i = WALK_MAX ; i > 0 ; i --, n ++ ) ( *stg_put_lit )( tbl[*n] ) ;
	nlPopMatrix( 1 ) ;
}

#pragma inline( list_put_a )
static void list_put_a( Sint32 **tbl, Sint32 *n )
{
	Sint32 i ;

	nlPushMatrix( NULL ) ;
	mtx_load_d( &view_mtx ) ;
	mtx_move_y( 1.0f ) ;
	for( i = WALK_MAX ; i > 0 ; i --, n ++ ) obj_put_lit_a( tbl[*n], 0.6f ) ;
	nlPopMatrix( 1 ) ;
}

/* the camera is on the near side, by what stage_hit gives for its place */
#define CAM_NEAR( no )	( ( ( no ) < HIT_WALL ) ? 1 : 0 )

/* the walkways, seen through from the stage's far side */
static Sint32 walk_put( Sint32 slot )
{
	Sint32 **tbl ;
	Sint32 no, ang ;
	Float dist ;

	no = stage_hit( &ang, &dist, cam_x, cam_z ) ;
	tbl = stg_obj[slot] ;
	if( CAM_NEAR( no ) || 0.0f > cam_x ) {
		list_put( tbl, walk_no ) ;
	}
	else {
		list_put_a( tbl, walk_cl_no ) ;
	}
	return 1 ;
}

/* the trees, turned to the camera */
static void tree_put( Sint32 slot )
{
	Sint32 i ;
	VECTOR *p ;

	for( i = TREE_MAX, p = tree_pos ; i > 0 ; i --, p ++ ) {
		mtx_load_d( &view_mtx ) ;
		nlTranslate( p->x, p->y + 1.0f, p->z ) ;
		mtx_rot_y( cam_ang_y ) ;
		( *stg_put_lit )( stg_obj[slot][OBJ_TREE] ) ;
	}
}

/* step the textures of the pond and the spray, and move those of what runs down */
static Sint32 water_move( Sint32 slot, Sint32 cnt )
{
	Sint32 **tbl ;
	Sint32 n, wait ;
	Float v ;

	tbl = stg_obj[slot] ;
	wait = 4 / nl_vwait_count ;
	wait = wait > 0 ? wait : 1 ;
	n = cnt / wait & ( POND_MAX - 1 ) ;
	obj_tex_set( tbl[OBJ_POND], tex_pond[pond_order[n]] ) ;
	obj_tex_set( tbl[OBJ_SPRAY1], tex_spray[cnt / 2 % ( sizeof( tex_spray ) / sizeof( tex_spray[0] ) )] ) ;
	obj_tex_set( tbl[OBJ_SPRAY2], tex_spray[cnt / 2 % ( sizeof( tex_spray ) / sizeof( tex_spray[0] ) )] ) ;
	obj_tex_set( tbl[OBJ_SPRAY3], tex_spray[cnt / 2 % ( sizeof( tex_spray ) / sizeof( tex_spray[0] ) )] ) ;
	obj_tex_set( tbl[OBJ_SPRAY4], tex_spray[cnt / 2 % ( sizeof( tex_spray ) / sizeof( tex_spray[0] ) )] ) ;
	v = -0.002f ;
	if( nl_vwait_count > 1 ) v *= nl_vwait_count ;
	obj_uv_move( tbl[OBJ_POND], -v, 0.0f ) ;
	wait = nl_vwait_count * 500 ;
	if( cnt % wait == 0 ) obj_uv_put( tbl[OBJ_POND], pond_u, POND_VTX, 0 ) ;
	v = 0.01f ;
	obj_uv_move( tbl[OBJ_FALL3], v, 0.0f ) ;
	obj_uv_move( tbl[OBJ_FALL11], v, 0.0f ) ;
	v = 0.005f ;
	obj_uv_move( tbl[OBJ_FALL1], v, 0.0f ) ;
	obj_uv_move( tbl[OBJ_FALL2], v, 0.0f ) ;
	obj_uv_move( tbl[OBJ_FALL10], v, 0.0f ) ;
	obj_uv_move( tbl[OBJ_FALL7], v, 0.0f ) ;
	obj_uv_move( tbl[OBJ_FALL8], v, 0.0f ) ;
	obj_uv_move( tbl[OBJ_FALL9], v, 0.0f ) ;
	obj_uv_move( tbl[OBJ_FALL4], v, 0.0f ) ;
	obj_uv_move( tbl[OBJ_FALL5], v, 0.0f ) ;
	obj_uv_move( tbl[OBJ_FALL6], v, 0.0f ) ;
	if( cnt % 100 == 0 ) {
		obj_uv_put( tbl[OBJ_FALL3], fall_u[2], FALL_VTX, 0 ) ;
		obj_uv_put( tbl[OBJ_FALL11], fall_u[4], FALL_VTX, 0 ) ;
	}
	if( cnt % 200 == 0 ) {
		obj_uv_put( tbl[OBJ_FALL1], fall_u[0], FALL_VTX, 0 ) ;
		obj_uv_put( tbl[OBJ_FALL2], fall_u[1], FALL_VTX, 0 ) ;
		obj_uv_put( tbl[OBJ_FALL10], fall_u[3], FALL_VTX, 0 ) ;
		obj_uv_put( tbl[OBJ_FALL7], fall_u[5], FALL_VTX, 0 ) ;
		obj_uv_put( tbl[OBJ_FALL8], fall_u[6], FALL_VTX, 0 ) ;
		obj_uv_put( tbl[OBJ_FALL9], fall_u[7], FALL_VTX, 0 ) ;
		obj_uv_put( tbl[OBJ_FALL4], fall_u[8], FALL_VTX, 0 ) ;
		obj_uv_put( tbl[OBJ_FALL5], fall_u[9], FALL_VTX, 0 ) ;
		obj_uv_put( tbl[OBJ_FALL6], fall_u[10], FALL_VTX, 0 ) ;
	}
	return 1 ;
}

/* the floor's kind at a place: not water where the floor stands higher than the pond */
Sint32 stg16_floor_kind( VECTOR *pos )
{
	Sint32 kind ;
	Float y ;

	kind = floor_kind( pos->x, pos->z ) ;
	y = floor_y( pos->x, pos->z ) ;
	if( WATER_KIND_CK( kind ) && y > WATER_Y ) kind = 0 ;
	return kind ;
}

static Float water_y( Float x, Float z )
{
	return WATER_Y ;
}

/* put a model's texture addresses in tbl, max of them at most; 0 with nothing to do */
static Sint32 obj_tex_get( Sint32 *obj, Uint32 *tbl, Sint32 max )
{
	STG_STRIP *p, *s ;
	Sint32 i ;

	if( obj == NULL || obj[0] == 0 || tbl == NULL ) return 0 ;
	p = OBJ_STRIP( obj ) ;
	i = 0 ;
	while( p->pcw && max > i ) {
		s = p ;
		*tbl = s->tcw & STG_TEX_ADR ;
		tbl ++ ;
		STG_STRIP_NEXT( p, s ) ;
		i ++ ;
	}
	return 1 ;
}

static Sint32 obj_tex_set( Sint32 *obj, Uint32 adr )
{
	STG_STRIP *s ;
	register Uint32 tcw ;

	if( obj == NULL || obj[0] == 0 ) return 0 ;
	s = OBJ_STRIP( obj ) ;
	while( s->pcw ) {
		tcw = s->tcw & ~STG_TEX_ADR ;
		tcw |= adr ;
		s->tcw = tcw ;
		STG_STRIP_STEP( s ) ;
	}
	return 1 ;
}

/* move a model's texture */
static void obj_uv_move( Sint32 *obj, Float u, Float v )
{
	Sint32 n, k ;
	STG_FLAG_F *p ;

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
		for( k = n ; k > 0 ; k -- ) {
			if( *obj & VTX_WHOLE ) {
				p = VTX_WORD( obj, VTX_U ) ;
				p->f += u ;
				p = VTX_WORD( obj, VTX_V ) ;
				p->f += v ;
				p->flag |= 1 ;
				obj += VTX_SIZE ;
			}
			else obj += VTX_REF ;
		}
	}
}

/* keep the u's of a model's vertices in tbl, or with is_v the v's; and obj_uv_put puts them back */
static void obj_uv_get( Sint32 *obj, Float *tbl, Sint32 max, Sint32 is_v )
{
	Sint32 n, i, k ;
	Sint32 ofs ;
	Uint32 tsp ;

	if( OBJ_OFF( obj ) ) return ;
	if( OBJ_EMPTY( obj ) ) return ;
	ofs = is_v ? VTX_V : VTX_U ;
	obj += OBJ_HEAD ;
	i = 0 ;
	while( *obj ) {
		if( *obj < 0 ) {
			tsp = STRIP_TSP( obj ) ;
			tsp &= ~STRIP_CLAMP ;
			STRIP_TSP( obj ) = tsp ;
			obj += STRIP_HEAD ;
			continue ;
		}
		n = obj[1] ;
		if( *obj & RUN_TRI ) n *= 3 ;
		obj += RUN_HEAD ;
		for( k = n ; k > 0 ; k -- ) {
			if( *obj & VTX_WHOLE ) {
				*tbl ++ = STRIP_F( obj )[ofs] ;
				i ++ ;
				if( max <= i ) return ;
				obj += VTX_SIZE ;
			}
			else obj += VTX_REF ;
		}
	}
}

static void obj_uv_put( Sint32 *obj, Float *tbl, Sint32 max, Sint32 is_v )
{
	Sint32 n, i, k ;
	Sint32 ofs ;

	if( OBJ_OFF( obj ) ) return ;
	if( OBJ_EMPTY( obj ) ) return ;
	ofs = is_v ? VTX_V : VTX_U ;
	obj += OBJ_HEAD ;
	i = 0 ;
	while( *obj ) {
		if( *obj < 0 ) {
			obj += STRIP_HEAD ;
			continue ;
		}
		n = obj[1] ;
		if( *obj & RUN_TRI ) n *= 3 ;
		obj += RUN_HEAD ;
		for( k = n ; k > 0 ; k -- ) {
			if( *obj & VTX_WHOLE ) {
				STRIP_F( obj )[ofs] = *tbl ++ ;
				i ++ ;
				if( max <= i ) return ;
				obj += VTX_SIZE ;
			}
			else obj += VTX_REF ;
		}
	}
}

/* 1 where a ring may spread on the water, 0 near land_pos */
static Sint32 land_ck( Float x, Float z )
{
	VECTOR v ;

	v.x = x ;
	v.y = 0.0f ;
	v.z = z ;
	if( nlLength( &v, &land_pos ) < 3.0f ) return 0 ;
	return 1 ;
}
