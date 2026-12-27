/* Stage 15, the aerial garden, and stage 1, the same at night: pavilions and bridges around a pond, high
   among the rocks. The models are ag_*. The wooden fences break when a fighter is thrown at them, lanterns
   stand in the garden, lit by night, cloths swing in the wind by day and fireflies drift by night. */
#include "types.h"
#include "sega.h"
#include "matrix.h"
#include "gamenow.h"
#include "stg_id.h"
#include "player.h"
#include "model.h"
#include "sound.h"
#include "winpose.h"
#include "modelobj.h"
#include "replay.h"
#include "attract.h"
#include "hitmap.h"
#include "stg.h"
#include "water.h"
#include "puff.h"
#include "fence.h"
#include "system.h"
#include "conte.h"
#include "plsway.h"
#include "camera.h"
#include "light.h"
#include "line.h"
#include "plwork.h"
#include "stgnow.h"
#include "strip.h"
#include "angle.h"

#define DRAW_MAX		116
#define WALL_MAX		15
#define FLOOR_MAX		4
#define NO_SHADOW_MAX	104
#define POND_MAX		16
#define SPRAY_MAX		14
#define FAR_MAX			2
#define LAMP_MAX		5
#define CLOTH_MAX		20
#define CLOTH_MAX2		12		/* with poly_load over 1 */
#define POND_VTX		370
#define FALL_VTX		150
#define FALL_MAX		6
#define FLY_MAX			500
#define FLY_NUM			100		/* how many are drawn */
#define PART_MAX		5
#define SPARK_MAX		2
#define TIME_MAX		0x7FFF
#define TIME_START		120		/* frames of AG_WORK.time before the fighters make rings, splashes and puffs */

#define FOG_DAY			0xF8FDDC

#define SCENE_FIREFLY	34
#define WING_TIME		45		/* the frames its first two parts take to open */
#define WING_TIME2		25

typedef struct AG_DRAW {
	Sint16	no;				/* 0x0: in the stage's file */
	Sint16	disp;			/* 0x2 */
	char	*name;			/* 0x4 */
} AG_DRAW;

typedef struct AG_FAR {
	Sint32	no;				/* 0x0 */
	VECTOR	pos;			/* 0x4 */
} AG_FAR;

/* a place, and the way it faces */
typedef struct AG_PLACE {
	VECTOR	pos;			/* 0x0 */
	Sint32	ry;				/* 0xC */
} AG_PLACE;

/* what the routines of the stage share */
typedef struct AG_WORK {
	Sint32	**obj;			/* 0x00 */
	void	( *put_lit )( Sint32 *obj ) ;			/* 0x04 */
	void	( *put )( Sint32 *obj ) ;				/* 0x08 */
	void	( *put_lit_a )( Sint32 *obj, Float a ) ;	/* 0x0C */
	Sint32	state;			/* 0x10: fight_stat a frame ago */
	Sint32	is_set;			/* 0x14: the lights are in the models */
	Sint32	day;			/* 0x18 */
	Sint32	cloth_num;		/* 0x1C */
	Float	water_y;		/* 0x20 */
	Sint32	cnt;			/* 0x24 */
	Sint32	time;			/* 0x28: frames since frame_over was last set; TIME_MAX until it is */
	Sint16	se;				/* 0x2C: its sounds are started */
	Uint8	wait_old[PL_MAX];	/* 0x2E */
} AG_WORK;

/* the lines from the camera to the fighters */
typedef struct AG_LINE {
	VECTOR	cam;			/* 0x00 */
	VECTOR	line[PL_MAX];	/* 0x0C */
	Float	z[PL_MAX];		/* 0x24: how far off each is */
} AG_LINE;

/* a firefly: it goes round its place, and grows and shrinks */
typedef struct FIREFLY {
	VECTOR	pos;			/* 0x00 */
	Float	r, h;			/* 0x0C: how far it swings, round and up */
	Float	scale;			/* 0x14 */
	Sint32	ang, ang2;		/* 0x18 */
	Float	scale_add;		/* 0x20 */
} FIREFLY;

/* matrix.src's */
extern void swing_pos_set( VECTOR *out, FIREFLY *p ) ;

/* a part of the big firefly of SCENE_FIREFLY */
typedef struct FLY_PART {
	VECTOR	pos;			/* 0x00 */
	Sint32	rx, ry, rz;		/* 0x0C */
	Sint32	cnt;			/* 0x18 */
} FLY_PART;

typedef struct ANGLE {
	Sint32	rx, ry, rz;		/* 0x0 */
} ANGLE;

static FIREFLY firefly[FLY_MAX] ;
static Sint32 firefly_num ;
static Sint32 lantern_ang[LAMP_MAX] ;
static FLY_PART part[6] ;
static FIREFLY spark[SPARK_MAX] ;
#pragma aligndata8( ag_mtx )
static MATRIX ag_mtx ;			/* the stage's: the view, a metre up */
static AG_WORK ag ;
static Float fall_u[FALL_MAX][FALL_VTX] ;	/* the textures' places, to set back */
static Float pond_u[POND_VTX] ;
static Float water_y ;
static Uint32 tex_pond[POND_MAX] ;
static PIECE_WORK piece ;
static Uint8 broken[FENCE_MAX] ;

/* the models of the stage's file that are drawn by name */
enum {
	OBJ_BRIDGE = 47,				/* ag_builb1_mid3, with white railings; see obj_two_side */
	OBJ_PERCH = 92,				/* the grass the big firefly sits on, and its tip that nods */
	OBJ_PERCH_TIP,
	OBJ_WING_A,					/* its wings, two pairs, each a side at a time */
	OBJ_WING_A2,
	OBJ_WING_B,
	OBJ_WING_B2,
	OBJ_FIREFLY,				/* the big firefly without them */
	OBJ_SKY = 148,				/* by its place among the names and its light at night */
	OBJ_LANTERN = 162,
	OBJ_LANTERN_CL,				/* to see through */
	OBJ_LANTERN_GLOW,
	OBJ_FALL1 = 184,			/* the water that runs into the pond */
	OBJ_FALL2,
	OBJ_FALL3,
	OBJ_FALL4,
	OBJ_FALL5,
	OBJ_FALL6,
	OBJ_POND = 204,
	OBJ_POND_TEX = 206,			/* what holds its textures */
	OBJ_FLY = 208				/* a small firefly, and the big one's light */
} ;

/* where the big firefly's wings open to, and how they turn */
static VECTOR part_pos[2] = {
	{ -0.0125f, 0.0f, 0.017f },
	{ -0.02f, -0.0147f, 0.0f },
} ;

static ANGLE part_ang[2] = {
	{ -DEG( 15 ), -DEG( 48 ), -DEG( 20 ) },
	{ -DEG( 30 ), -DEG( 75 ), 0 },
} ;

/* the garden and its pavilions */
static AG_DRAW draw_tbl[DRAW_MAX] = {
	{ 85, 1, "ag_fr1" },
	{ 86, 1, "ag_fr2" },
	{ 87, 1, "ag_fr3" },
	{ 88, 1, "ag_fr4" },
	{ 89, 1, "ag_fr5" },
	{ 90, 1, "ag_fr6" },
	{ 91, 1, "ag_fr7" },
	{ 115, 1, "ag_mot1" },
	{ 116, 1, "ag_mot2" },
	{ 117, 1, "ag_mot3" },
	{ 118, 1, "ag_mot4" },
	{ 119, 1, "ag_nr" },
	{ 121, 1, "ag_rg_a1" },
	{ 124, 1, "ag_rg_a2" },
	{ 125, 1, "ag_rg_a3" },
	{ 126, 1, "ag_rg_a4" },
	{ 127, 1, "ag_rg_a5" },
	{ 128, 1, "ag_rg_a6" },
	{ 130, 1, "ag_rg_a7" },
	{ 131, 1, "ag_rg_a8" },
	{ 133, 1, "ag_rg_a9" },
	{ 122, 1, "ag_rg_a10" },
	{ 135, 1, "ag_rg_b1" },
	{ 136, 1, "ag_rg_b2" },
	{ 137, 1, "ag_rg_b3" },
	{ 138, 1, "ag_rg_b4" },
	{ 139, 1, "ag_rg_b5" },
	{ 140, 1, "ag_rg_b6" },
	{ 141, 1, "ag_rg_c1" },
	{ 142, 1, "ag_rg_c2" },
	{ 143, 1, "ag_rg_c3" },
	{ 144, 1, "ag_rg_c4" },
	{ 145, 1, "ag_rg_c5" },
	{ 146, 1, "ag_rg_c6" },
	{ 147, 1, "ag_rg_c7" },
	{ 17, 1, "ag_buila1_brg" },
	{ 20, 1, "ag_buila1_top" },
	{ 19, 1, "ag_buila1_mid" },
	{ 21, 1, "ag_buila1_und" },
	{ 24, 1, "ag_buila2_top" },
	{ 23, 1, "ag_buila2_mid" },
	{ 25, 1, "ag_buila2_und" },
	{ 28, 1, "ag_buila3_top1" },
	{ 29, 1, "ag_buila3_top2" },
	{ 27, 1, "ag_buila3_mid" },
	{ 30, 1, "ag_buila3_und" },
	{ 33, 1, "ag_buila4_top" },
	{ 32, 1, "ag_buila4_mid" },
	{ 34, 1, "ag_buila4_und" },
	{ 35, 1, "ag_buila5_brg1" },
	{ 36, 1, "ag_buila5_brg2" },
	{ 39, 1, "ag_buila5_top" },
	{ 38, 1, "ag_buila5_mid" },
	{ 40, 1, "ag_buila5_und" },
	{ 41, 1, "ag_buila6_brg1" },
	{ 42, 1, "ag_buila6_brg2" },
	{ 44, 1, "ag_buila6_top" },
	{ 43, 1, "ag_buila6_mid" },
	{ 45, 1, "ag_builb1_mid1" },
	{ 46, 1, "ag_builb1_mid2" },
	{ 47, 1, "ag_builb1_mid3" },
	{ 48, 1, "ag_builb1_und1" },
	{ 49, 1, "ag_builb1_und2" },
	{ 51, 1, "ag_builb2_top" },
	{ 50, 1, "ag_builb2_mid" },
	{ 52, 1, "ag_builb2_und" },
	{ 54, 1, "ag_builb3_top" },
	{ 53, 1, "ag_builb3_mid" },
	{ 55, 1, "ag_builb3_und" },
	{ 57, 1, "ag_builb4_top" },
	{ 56, 1, "ag_builb4_mid" },
	{ 58, 1, "ag_builb4_und" },
	{ 59, 1, "ag_builc" },
	{ 165, 1, "ag_wall1" },
	{ 169, 1, "ag_wall2" },
	{ 172, 1, "ag_wall3" },
	{ 167, 1, "ag_wall1b" },
	{ 171, 1, "ag_wall2b" },
	{ 174, 1, "ag_wall3b" },
	{ 110, 1, "ag_ksk1" },
	{ 111, 1, "ag_ksk3" },
	{ 112, 1, "ag_ksk5" },
	{ 113, 1, "ag_ksk6" },
	{ 99, 1, "ag_kisi1" },
	{ 102, 1, "ag_kisi2" },
	{ 103, 1, "ag_kisi3" },
	{ 104, 1, "ag_kisi4" },
	{ 105, 1, "ag_kisi5" },
	{ 106, 1, "ag_kisi6" },
	{ 107, 1, "ag_kisi7" },
	{ 108, 1, "ag_kisi8" },
	{ 109, 1, "ag_kisi9" },
	{ 100, 1, "ag_kisi10" },
	{ 101, 1, "ag_kisi11" },
	{ 149, 1, "ag_soko_1" },
	{ 154, 1, "ag_soko_2" },
	{ 155, 1, "ag_soko_3" },
	{ 156, 1, "ag_soko_4" },
	{ 157, 1, "ag_soko_5" },
	{ 158, 1, "ag_soko_6" },
	{ 159, 1, "ag_soko_7" },
	{ 160, 1, "ag_soko_8" },
	{ 161, 1, "ag_soko_9" },
	{ 150, 1, "ag_soko_10" },
	{ 151, 1, "ag_soko_11" },
	{ 152, 1, "ag_soko_12" },
	{ 153, 1, "ag_soko_14" },
	{ 0, 1, "ag_" },
	{ 1, 1, "ag_" },
	{ 2, 1, "ag_" },
	{ 3, 1, "ag_" },
	{ 4, 1, "ag_" },
	{ 5, 1, "ag_" },
	{ 6, 1, "ag_" },
	{ 7, 1, "ag_" },
	{ 8, 1, "ag_" },
} ;

/* the parts that are left out in a fight */
static AG_DRAW wall_tbl[WALL_MAX] = {
	{ 129, 0, "ag_rg_a6_cl" },
	{ 132, 0, "ag_rg_a8_cl" },
	{ 134, 0, "ag_rg_a9_cl" },
	{ 123, 0, "ag_rg_a10_cl" },
	{ 18, 0, "ag_buila1_cl" },
	{ 22, 0, "ag_buila2_cl" },
	{ 26, 0, "ag_buila3_cl" },
	{ 31, 0, "ag_buila4_cl" },
	{ 37, 0, "ag_buila5_cl" },
	{ 60, 0, "ag_builc_cl" },
	{ 166, 0, "ag_wall1_cl" },
	{ 170, 0, "ag_wall2_cl" },
	{ 173, 0, "ag_wall3_cl" },
	{ 168, 0, "ag_wall1b_cl" },
	{ 175, 0, "ag_wall3b_cl" },
} ;

static Sint32 floor_no[FLOOR_MAX] = { OBJ_FALL1, OBJ_FALL2, OBJ_FALL3, OBJ_FALL5 } ;

/* the models no shadow falls on */
static Sint16 no_shadow[NO_SHADOW_MAX] = {
	9, 10, 11, 12, 13, 14, 15, 16, 17, 20, 19, 21, 18, 24, 23, 25,
	22, 28, 29, 27, 30, 26, 33, 32, 34, 31, 35, 36, 39, 38, 40, 37,
	41, 42, 44, 43, 45, 46, 47, 48, 49, 51, 50, 52, 54, 53, 55, 57,
	56, 58, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95, 96, 97, 98,
	110, 111, 112, 113, 114, 115, 116, 117, 118, 119, 120, 148, 162, 163, 164, 165,
	166, 167, 169, 170, 171, 172, 173, 174, 184, 185, 186, 187, 188, 189, 204, 0,
	1, 2, 3, 4, 5, 6, 7, 8,
} ;

/* the order of the pond's textures */
static Sint16 pond_order[POND_MAX] = { 0, 1, 3, 2, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 } ;

/* two that show only from afar */
static AG_FAR far_tbl[FAR_MAX] = {
	{ OBJ_FALL4, { -12.5f, 0.0f, -13.5f } },
	{ OBJ_FALL6, { 10.5f, 0.0f, 20.5f } },
} ;

static FENCE fence[FENCE_MAX] = {
	FENCE_AT( -13.148f, -9.887f, -18.334f, -8.337f, 69, 70 ),
	FENCE_AT( -18.334f, -8.337f, -21.479f, -7.169f, 81, 82 ),
	FENCE_AT( -21.479f, -7.169f, -21.432f, -5.905f, 71, 72 ),
	FENCE_AT( -21.432f, -5.905f, -22.412f, -4.606f, 83, 84 ),
	FENCE_AT( -22.412f, -4.606f, -26.105f, -3.806f, 62, 63 ),
	FENCE_AT( -26.105f, -3.806f, -25.9f, -1.029f, 73, 74 ),
	FENCE_AT( -25.9f, -1.029f, -27.162f, 3.137f, 64, 65 ),
} ;

static Sint32 piece_no[] = { 176, 177, 178, 179, 180, 181, 182, 183 } ;

static AG_PLACE lantern_tbl[] = {
	{ { 18.269f, 0.0f, -14.693f }, -0x24C3 },
	{ { -0.65f, 0.0f, -17.5f }, 0xA86 },
	{ { 18.075f, 0.0f, 3.609f }, -0x2AAA },
	{ { 17.215f, 0.0f, 13.209f }, -0x5777 },
} ;

static AG_PLACE cloth_tbl[CLOTH_MAX] = {
	{ { -1.367f, 5.912f, 21.69f }, DEG( 133 ) },
	{ { -5.4f, 6.06f, 23.455f }, DEG( 133 ) },
	{ { -9.952f, 6.06f, 18.623f }, DEG( 133 ) },
	{ { -7.799f, 5.912f, 14.789f }, DEG( 133 ) },
	{ { -12.279f, 5.912f, 9.988f }, DEG( 133 ) },
	{ { -22.079f, 5.912f, 19.126f }, DEG( 133 ) },
	{ { -17.635f, 5.912f, 23.96f }, DEG( 133 ) },
	{ { -14.785f, 6.06f, 23.175f }, DEG( 133 ) },
	{ { -10.232f, 6.06f, 28.008f }, DEG( 133 ) },
	{ { -11.167f, 5.912f, 30.828f }, DEG( 133 ) },
	{ { -6.723f, 5.912f, 35.662f }, DEG( 133 ) },
	{ { 3.113f, 5.912f, 26.491f }, DEG( 133 ) },
	{ { 23.921f, 18.18f, 6.691f }, DEG( 133 ) },
	{ { 40.904f, 18.18f, 5.927f }, DEG( 133 ) },
	{ { 40.366f, 18.18f, -6.06f }, DEG( 133 ) },
	{ { 39.827f, 18.18f, -18.048f }, DEG( 133 ) },
	{ { 39.288f, 18.18f, -30.036f }, DEG( 133 ) },
	{ { 22.305f, 18.18f, -29.273f }, DEG( 133 ) },
	{ { 22.844f, 18.18f, -17.285f }, DEG( 133 ) },
	{ { 23.383f, 18.18f, -5.297f }, DEG( 133 ) },
} ;

static Sint32 spray_no[SPRAY_MAX] = { 190, 196, 197, 198, 199, 200, 201, 202, 203, 191, 192, 193, 194, 195 } ;

/* two places in the pond where no ring spreads */
static VECTOR land_pos[2] = {
	{ -14.3f, 0.0f, -13.0f },
	{ 11.3f, 0.0f, 21.4f },
} ;

static Sint32 far_put( AG_WORK *w ) ;
static Sint32 fence_init( AG_WORK *w ) ;
static Sint32 fence_main( AG_WORK *w ) ;
static Sint32 fence_put( AG_WORK *w ) ;
static Sint32 line_get( AG_LINE *p ) ;
static Float lantern_alpha( AG_LINE *p, VECTOR *pos ) ;
static void lantern_put( AG_WORK *w ) ;
static Sint32 cloth_put( AG_WORK *w, Sint32 slot ) ;
static void obj_uv_move( Sint32 *obj, Float u, Float v ) ;
static void obj_uv_get( Sint32 *obj, Float *tbl, Sint32 max, Sint32 is_v ) ;
static void obj_uv_put( Sint32 *obj, Float *tbl, Sint32 max, Sint32 is_v ) ;
static void water_init( AG_WORK *w ) ;
static Sint32 water_move( AG_WORK *w ) ;
static Sint32 obj_tex_get( Sint32 *obj, Uint32 *tbl, Sint32 max ) ;
static Sint32 obj_tex_set( Sint32 *obj, Uint32 adr ) ;
static Sint32 land_ck( Float x, Float z ) ;
static void firefly_main( Sint32 slot ) ;
static void firefly_big( Sint32 slot ) ;
static void firefly_init( void ) ;
static Sint32 obj_two_side( Sint32 slot ) ;

#define FOG_SET( density ) \
	if( w->day ) stg_fog_set( density, FOG_DAY ) ; \
	else stg_fog_clear()

void stg15_init( Sint32 slot )
{
	AG_WORK *w ;
	Sint32 **obj ;
	Sint32 *o ;
	Sint16 *n ;
	AG_DRAW *p ;
	SPOT_LIGHT *l ;
	Sint32 i ;

	w = &ag ;
	obj = stg_obj[slot] ;
	w->obj = obj ;
	w->is_set = 0 ;
	w->cnt = -1 ;
	w->se = 0 ;
	w->state = -1 ;
	w->time = TIME_MAX ;
	if( stg_no[stg_bank] == STG_FIREFLY ) w->day = 0 ;
	else w->day = 1 ;
	if( w->day ) {
		STG_LIGHT_INIT( 0.7f, 0x2200, -0x12800, 1.0f, 1.0f, 1.0f ) ;
		obj_blend_set( obj[OBJ_POND], BLEND_SRC_ALPHA, BLEND_ONE ) ;
	}
	else {
		firefly_init() ;
		STG_LIGHT_INIT( 0.699999f, 0x2C00, 0xF200, 0.609997f, 0.709997f, 0.949996f ) ;
	}
	if( w->day ) {
		stg_fog_set( 3000.0f, 0xFFFFFF ) ;
		fog_density = 2500.0f ;
		fog_color = FOG_DAY ;
	}
	else stg_fog_clear() ;
	water_init( w ) ;
	w->cloth_num = flag_set( slot, stg_no[stg_bank] ) ;
	fence_init( w ) ;
	puff_init( 0 ) ;
	ring_init() ;
	splash_init() ;
	drop_init() ;
	water_high_clear( 0 ) ;
	water_high_clear( 1 ) ;
	water_ck_set( land_ck ) ;
	for( n = no_shadow, i = NO_SHADOW_MAX ; i > 0 ; i --, n ++ ) {
		o = obj[*n] ;
		obj_shadow_set( o, 0 ) ;
	}
	obj_tex_get( obj[OBJ_POND_TEX], tex_pond, POND_MAX ) ;
	w->wait_old[0] = w->wait_old[1] = 0 ;
	if( w->day ) {
		ML_LIGHT( 4, ML_DIR, 0.5f, 0.86f, 0.75f, 0.57f, 0x2200, -0x39200, 0.0f, 0.0f, 0.0f ) ;
		ML_LIGHT( 5, ML_POS, 0.0f, 0.7f, 0.67f, 0.8f, 0, 0, 8.4f, 4.6f, -25.0f ) ;
		ML_LIGHT( 6, ML_POS, 0.0f, 0.9f, 1.15f, 0.92f, 0, 0, 20.5f, 5.3f, -7.8f ) ;
		ML_LIGHT( 7, ML_POS, 0.0f, 0.86f, 1.0f, 0.67f, 0, 0, -1.64f, 4.7f, 0.11f ) ;
	}
	else {
		ML_LIGHT( 4, ML_DIR, 0.419999f, 0.0f, 0.26f, 1.519968f, 0x5000, -0x27200, 0.0f, 0.0f, 0.0f ) ;
		ML_LIGHT( 5, ML_POS, 0.0f, 1.409933f, 1.01996f, 0.299951f, 0, 0, 18.371962f, 4.889609f, 9.265143f ) ;
		ML_LIGHT( 6, ML_POS, 0.0f, 1.509919f, 0.939894f, 0.239996f, 0, 0, 23.766932f, 5.299808f, -15.590796f ) ;
		ML_LIGHT( 7, ML_POS, 0.0f, 2.069903f, 1.329953f, 0.29f, 0, 0, -1.183383f, 4.999839f, -17.394314f ) ;
	}
	stg_light_put() ;
	ml_light_set( 1 ) ;
	mtx_load_d( &view_mtx ) ;
	mtx_move_y( 1.0f ) ;
	if( w->is_set ) {
		for( p = draw_tbl, i = DRAW_MAX ; i > 0 ; i --, p ++ ) nlObjPutMLPreCalcLightRestore( obj[p->no] ) ;
		for( p = wall_tbl, i = WALL_MAX ; i > 0 ; i --, p ++ ) nlObjPutMLPreCalcLightRestore( obj[p->no] ) ;
	}
	else {
		for( p = draw_tbl, i = DRAW_MAX ; i > 0 ; i --, p ++ ) nlObjPutMLPreCalcLight( obj[p->no] ) ;
		for( p = wall_tbl, i = WALL_MAX ; i > 0 ; i --, p ++ ) nlObjPutMLPreCalcLight( obj[p->no] ) ;
	}
	w->is_set = !w->is_set ;
	ml_light_end( 1 ) ;
	obj_two_side( slot ) ;
}

/* the title, or the attract's view of a stage */
#define IS_DEMO()	( game_state == GS_SELECT || ( game_state == GS_ATTRACT && attract_scene == SCENE_VIEW ) )

/* the spray: its models in turn, two frames each */
#pragma inline( spray_put )
static Sint32 spray_put( AG_WORK *w )
{
	Sint32 no ;
	Sint32 *o ;

	nlPushMatrix( NULL ) ;
	mtx_load_d( &view_mtx ) ;
	mtx_move_y( 1.0f ) ;
	no = w->cnt / 2 % ( sizeof( spray_no ) / sizeof( spray_no[0] ) ) ;
	o = w->obj[spray_no[no]] ;
	( *w->put_lit )( o ) ;
	nlPopMatrix( 1 ) ;
	return 1 ;
}

void stg15_main( Sint32 slot )
{
	AG_WORK *w ;
	Sint32 **obj ;
	void ( *put_lit )( Sint32 *obj ) ;
	void ( *put )( Sint32 *obj ) ;
	void ( *put_lit_a )( Sint32 *obj, Float a ) ;
	void ( *func )( Sint32 *obj ) ;
	AG_DRAW *p ;
	Sint32 *n ;
	Sint32 *o ;
	Sint32 i, no, step, ang ;
	Uint8 wait[PL_MAX] ;

	w = &ag ;
	if( w->state != fight_stat && w->state == FS_RESULT ) w->se = 0 ;
	w->state = fight_stat ;
	obj = w->obj ;
	if( w->time < TIME_MAX ) w->time ++ ;
	if( !w->se ) {
		snd_se( SND_STG + 0 ) ;
		snd_se( SND_STG + 2 ) ;
		w->se = 1 ;
	}
	if( game_hold == 0 ) {
		FOG_SET( 2500.0f ) ;
		obj_fog_set( obj[OBJ_SKY], 0 ) ;
	}
	else if( pause_page == PAUSE_FOG ) obj_fog_set( obj[OBJ_SKY], 1 ) ;
	stg_light_put() ;
	/* both ways give the same routines */
	if( mlt_on && conte_on ) {
		put_lit = obj_put_lit ;
		put = obj_put ;
		put_lit_a = obj_put_lit_a ;
	}
	else {
		put_lit = obj_put_lit ;
		put = obj_put ;
		put_lit_a = obj_put_lit_a ;
	}
	w->put_lit = put_lit ;
	w->put = put ;
	w->put_lit_a = put_lit_a ;
	mtx_load_d( &view_mtx ) ;
	mtx_move_y( 1.0f ) ;
	mtx_store_d( &ag_mtx ) ;
	if( game_hold == 0 ) {
		w->cnt ++ ;
		water_high_set( 0 ) ;
		water_high_set( 1 ) ;
	}
	ang = w->cnt * DEG( 2 ) ;
	water_y = fsca_sin( ang ) * 0.005f ;
	if( conte_on ) water_y = 0.0f ;
	w->water_y = water_y ;
	/* the first drawn sets the light for the rest */
	nlObjPutSetVtxColorMode( 0 ) ;
	for( n = floor_no, func = put_lit, i = FLOOR_MAX ; i > 0 ; i --, n ++ ) {
		o = obj[*n] ;
		if( !nlObjPutCheckSideCulling( o ) ) continue ;
		( *func )( o ) ;
		func = put ;
	}
	far_put( w ) ;
	nlObjPutSetVtxColorMode( 1 ) ;
	for( p = draw_tbl, func = put_lit, i = DRAW_MAX ; i > 0 ; i --, p ++ ) {
		if( !p->disp ) continue ;
		o = obj[p->no] ;
		if( !nlObjPutCheckSideCulling( o ) ) continue ;
		( *func )( o ) ;
		func = put ;
	}
	nlObjPutSetVtxColorMode( 1 ) ;
	if( conte_on || IS_DEMO() ) {
		for( p = wall_tbl, func = put_lit, i = WALL_MAX ; i > 0 ; i --, p ++ ) {
			o = obj[p->no] ;
			if( !nlObjPutCheckSideCulling( o ) ) continue ;
			( *func )( o ) ;
			func = put ;
		}
	}
	nlObjPutSetVtxColorMode( 1 ) ;
	if( w->day ) ( *put_lit )( obj[OBJ_SKY] ) ;
	else {
		stg_fade.r = 0.23f ;
		stg_fade.g = 0.31f ;
		stg_fade.b = 0.67f ;
		stg_light_put() ;
		( *put_lit )( obj[OBJ_SKY] ) ;
		stg_fade.r = 0.609997f ;
		stg_fade.g = 0.709997f ;
		stg_fade.b = 0.949996f ;
		stg_light_put() ;
	}
	if( game_hold == 0 ) fence_main( w ) ;
	if( fight_stat == FS_REPLAY && replay_back ) fence_init( w ) ;
	fence_put( w ) ;
	lantern_put( w ) ;
	if( w->day ) cloth_put( w, slot ) ;
	mtx_load_d( &ag_mtx ) ;
	mtx_move_y( water_y ) ;
	nlObjPutSetVtxColorMode( 1 ) ;
	( *put_lit )( obj[OBJ_POND] ) ;
	nlObjPutSetVtxColorMode( 0 ) ;
	spray_put( w ) ;
	nlObjPutSetVtxColorMode( 1 ) ;
	if( frame_over ) {
		puff_clear() ;
		ring_clear() ;
		if( w->time <= TIME_START ) splash_clear() ;
		w->time = 0 ;
	}
	if( game_hold == 0 && fight_stat_old == fight_stat && w->time > TIME_START ) {
		ring_pl_set() ;
		water_pl_set() ;
		puff_pl_set() ;
	}
	if( game_hold == 0 ) {
		for( i = 0 ; i < nl_vwait_count ; i ++ ) {
			ring_move() ;
			splash_move() ;
			drop_move() ;
			puff_move() ;
		}
	}
	for( i = 0 ; i < PL_MAX ; i ++ ) wait[i] = win_pose_ck( i ) ;
	if( ( fight_stat_old != fight_stat && ( fight_stat == FS_START || fight_stat == FS_REPLAY ) )
		|| wait[0] != w->wait_old[0] || wait[1] != w->wait_old[1] ) {
		fence_init( w ) ;
		puff_clear() ;
		ring_clear() ;
		splash_clear() ;
		drop_clear() ;
		water_high_clear( 0 ) ;
		water_high_clear( 1 ) ;
	}
	for( i = 0 ; i < PL_MAX ; i ++ ) w->wait_old[i] = wait[i] ;
	if( !IS_DEMO() ) {
		ring_draw() ;
		splash_draw() ;
		drop_draw() ;
		puff_draw() ;
	}
	if( !w->day ) firefly_main( slot ) ;
	water_move( w ) ;
	step = 4 / nl_vwait_count ;
	step = step <= 0 ? 1 : step ;
	no = ( w->cnt / step ) & ( POND_MAX - 1 ) ;
	obj_tex_set( obj[OBJ_POND], tex_pond[pond_order[no]] ) ;
}

/* what shows only from afar, coming in with the camera's distance */
static Sint32 far_put( AG_WORK *w )
{
	AG_FAR *p ;
	Sint32 i ;
	Float a ;
	VECTOR cam ;

	cam.x = cam_x ;
	cam.y = 0.0f ;
	cam.z = cam_z ;
	for( p = far_tbl, i = FAR_MAX ; i > 0 ; i --, p ++ ) {
		a = nlLength( &cam, &p->pos ) ;
		a -= 6.0f ;
		a *= 0.5f ;
		if( a > 1.0f ) obj_put_lit( w->obj[p->no] ) ;
		else if( a > 0.0f ) obj_put_lit_a( w->obj[p->no], a ) ;
	}
	return 1 ;
}

static Sint32 fence_init( AG_WORK *w )
{
	Uint8 *b ;
	PIECE *p ;
	Sint32 i ;
	Sint32 *n ;
	Uint32 k ;

	for( b = broken, i = FENCE_MAX ; i > 0 ; i --, b ++ ) *b = 0 ;
	p = piece.p ;
	for( n = piece_no, k = 0, i = PIECE_MAX ; i > 0 ; i --, p ++, k ++ ) {
		if( k >= sizeof( piece_no ) / sizeof( piece_no[0] ) ) {
			n = piece_no ;
			k = 0 ;
		}
		p->obj = w->obj[*n] ;
		n ++ ;
	}
	piece.on = 0 ;
	return 1 ;
}

/* break the fence nearest to a fighter thrown through one, and move the pieces */
static Sint32 fence_main( AG_WORK *w )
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
static Sint32 fence_put( AG_WORK *w )
{
	void ( *put )( Sint32 *obj ) ;
	void ( *put_a )( Sint32 *obj, Float a ) ;
	Sint32 i ;
	FENCE *d ;
	Uint8 *b ;
	PIECE *p ;
	Sint32 **obj ;
	POINT_XZ a, e, cam, p1, p2 ;
	Sint8 hit ;

	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	obj = w->obj ;
	put = w->put_lit ;
	put_a = w->put_lit_a ;
	nlPushMatrix( NULL ) ;
	mtx_load_d( &ag_mtx ) ;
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
		if( hit && !IS_DEMO() ) ( *put_a )( obj[d->cl_no], 0.4f ) ;
		else ( *put )( obj[d->no] ) ;
	}
	if( piece.on ) {
		nlPushMatrix( NULL ) ;
		p = piece.p ;
		for( i = PIECE_MAX ; i > 0 ; i --, p ++ ) {
			mtx_load_d( &view_mtx ) ;
			nlTranslate( p->pos.x, p->pos.y, p->pos.z ) ;
			mtx_rot_x( p->rx ) ;
			mtx_rot_y( p->ry ) ;
			obj_put_lit( p->obj ) ;
		}
		nlPopMatrix( 1 ) ;
	}
	nlPopMatrix( 1 ) ;
	return 1 ;
}

/* p's lines from the camera to both fighters' chests, and how far off each fighter is */
static Sint32 line_get( AG_LINE *p )
{
	PL_INFO *pl ;
	VECTOR *q ;
	Float *z ;
	Sint32 i ;
	VECTOR pos, v ;

	nlPushMatrix( NULL ) ;
	mtx_load_d( &ag_mtx ) ;
	pl = pl_info ;
	q = p->line ;
	z = p->z ;
	p->cam.x = cam_x ;
	p->cam.y = cam_y ;
	p->cam.z = cam_z ;
	for( i = 0 ; i < PL_MAX ; i ++, pl ++, z ++, q ++ ) {
		pos.x = pl->x ;
		pos.y = pl->y ;
		pos.z = pl->z ;
		nlCalcPoint( &pos, &v ) ;
		*z = v.z ;
		q->x = bone_pos[i][BONE_CHEST][VEC_X] - cam_x ;
		q->y = bone_pos[i][BONE_CHEST][VEC_Y] - cam_y ;
		q->z = bone_pos[i][BONE_CHEST][VEC_Z] - cam_z ;
	}
	nlPopMatrix( 1 ) ;
	return 1 ;
}

/* how much of a lantern shows: less where it hides a fighter, or the camera is close */
static Float lantern_alpha( AG_LINE *p, VECTOR *pos )
{
	Sint32 i ;
	Float a, b, t ;
	VECTOR v ;
	VECTOR dir ;
	VECTOR d ;

	nlPushMatrix( NULL ) ;
	mtx_load_d( &ag_mtx ) ;
	vec_calc( pos, &v ) ;
	dir.z = 0.0f ;
	dir.x = 0.0f ;
	dir.y = 1.0f ;
	a = 1.0f ;
	for( i = 0 ; i < PL_MAX ; i ++ ) {
		if( !pl_info[i].disp ) continue ;
		if( p->z[i] - v.z >= 0.0f ) b = 1.0f ;
		else if( p->z[i] - v.z <= -0.5f ) {
			b = line_cross( &dir, pos, &p->line[i], &p->cam ) ;
			if( b > 1.0f ) b = 1.0f ;
			if( b < 0.0f ) b = 1.0f ;
			b -= 0.5f ;
			t = b ;
			t = MAX( t, 0.0f ) ;
			t *= 2.0f * ( 1.0f - 0.4f ) ;
			b = t + 0.4f ;
		}
		else {
			b = line_cross( &dir, pos, &p->line[i], &p->cam ) ;
			if( b > 1.0f ) b = 1.0f ;
			if( b < 0.0f ) b = 1.0f ;
			b -= 0.5f ;
			b = MAX( b, 0.0f ) ;
			b *= 2.0f ;
			t = ( -p->z[i] + v.z ) * 2.0f ;
			if( !( b > t ) ) b = t ;
			b *= 1.0f - 0.4f ;
			b += 0.4f ;
		}
		if( a <= b ) ; else a = b ;		/* the lesser */
	}
	b = nlLength( pos, &p->cam ) ;
	b -= 3.4f ;
	b *= 2.5f ;
	if( b < 0.0f ) b = 0.0f ;
	if( b > 1.0f ) b = 1.0f ;
	if( a < 1.0f && a > b ) a = b ;
	if( a > 0.4f && a < 1.0f ) a = 0.4f ;
	nlPopMatrix( 1 ) ;
	return a ;
}

/* how many lanterns there are: fewer as poly_load is higher */
#define LANTERN_MAX	( sizeof( lantern_tbl ) / sizeof( lantern_tbl[0] ) )
#define LANTERN_NUM()	( LANTERN_MAX - poly_load / 2 < 1 ? 2 : LANTERN_MAX - poly_load / 2 )

/* the lanterns that show; by night each has a light, a little to the camera's side, that swells and sinks */
static void lantern_put( AG_WORK *w )
{
	void ( *put )( Sint32 *obj ) ;
	void ( *put_a )( Sint32 *obj, Float a ) ;
	Sint32 **obj ;
	Sint32 *o ;
	AG_PLACE *p ;
	Sint32 i ;
	Float a, scale ;
	AG_LINE line ;
	VECTOR v, pos ;

	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	line_get( &line ) ;
	if( poly_load > 2 ) return ;
	obj = w->obj ;
	put = w->put_lit ;
	put_a = w->put_lit_a ;
	nlPushMatrix( NULL ) ;
	mtx_load_d( &ag_mtx ) ;
	if( w->day ) {
		p = lantern_tbl ;
		for( i = LANTERN_NUM() ; i > 0 ; i --, p ++ ) {
			mtx_load_d( &ag_mtx ) ;
			nlTranslate( p->pos.x, p->pos.y, p->pos.z ) ;
			mtx_rot_y( p->ry ) ;
			o = obj[OBJ_LANTERN_CL] ;
			if( !nlObjPutCheckSideCulling( o ) ) continue ;
			pos.x = p->pos.x ;
			pos.y = p->pos.y ;
			pos.z = p->pos.z ;
			a = lantern_alpha( &line, &pos ) ;
			if( a >= 1.0f ) ( *put )( obj[OBJ_LANTERN] ) ;
			else if( a > 0.0f ) ( *put_a )( obj[OBJ_LANTERN_CL], a ) ;
		}
	}
	else {
		for( p = lantern_tbl, i = 0 ; i < LANTERN_NUM() ; i ++, p ++ ) {
			scale = 0.9f - nlSin( lantern_ang[i] ) * 0.1f ;
			pos.x = p->pos.x ;
			pos.y = p->pos.y ;
			pos.z = p->pos.z ;
			a = lantern_alpha( &line, &pos ) ;
			mtx_load_d( &ag_mtx ) ;
			nlTranslate( p->pos.x, p->pos.y, p->pos.z ) ;
			mtx_rot_y( p->ry ) ;
			if( a >= 1.0f ) ( *put )( obj[OBJ_LANTERN] ) ;
			else if( a > 0.0f ) ( *put_a )( obj[OBJ_LANTERN_CL], a ) ;
			v.x = cam_x - p->pos.x ;
			v.y = cam_y - p->pos.y - 3.0f ;
			v.z = cam_z - p->pos.z ;
			nlScaleUnitVector( &v, &v, 0.8f ) ;
			mtx_load_d( &ag_mtx ) ;
			nlTranslate( p->pos.x, p->pos.y + 2.0f, p->pos.z ) ;
			nlTranslate( v.x, v.y, v.z ) ;
			mtx_rot_y( cam_ang_y ) ;
			mtx_rot_x( -cam_ang_x ) ;
			nlScale( scale, scale, 1.0f ) ;
			( *put )( obj[OBJ_LANTERN_GLOW] ) ;
		}
	}
	nlPopMatrix( 1 ) ;
}

/* the cloths that hang about the garden: each of cloth_num moves once, and is drawn at several places */
static Sint32 cloth_put( AG_WORK *w, Sint32 slot )
{
	void ( *put )( Sint32 *obj ) ;
	AG_PLACE *p ;
	Sint32 i, cnt, num, no ;
	Sint32 obj ;

	if( w->cloth_num <= 0 ) return 0 ;
	if( poly_load > 2 ) return 0 ;
	nlPushMatrix( 0 ) ;
	p = cloth_tbl ;
	put = w->put_lit ;
	cnt = 0 ;
	num = ( poly_load > 1 ? CLOTH_MAX2 : sizeof( cloth_tbl ) / sizeof( cloth_tbl[0] ) ) / w->cloth_num ;
	for( no = 0, i = poly_load > 1 ? CLOTH_MAX2 : CLOTH_MAX ; i > 0 ; i --, p ++ ) {
		if( cnt == 0 ) {
			nlUnitMatrix() ;
			nlTranslate( p->pos.x, p->pos.y + 1.0f, p->pos.z ) ;
			mtx_rot_y( p->ry ) ;
			obj = flag_move( slot, no % w->cloth_num ) ;
		}
		cnt ++ ;
		if( cnt >= num ) {
			cnt = 0 ;
			no ++ ;
		}
		if( obj != -1 ) {
			mtx_load_d( &ag_mtx ) ;
			nlTranslate( p->pos.x, p->pos.y, p->pos.z ) ;
			mtx_rot_y( p->ry ) ;
			( *put )( ( Sint32 * )obj ) ;
		}
	}
	nlPopMatrix( 1 ) ;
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

static void water_init( AG_WORK *w )
{
	Sint32 *o ;

	o = w->obj[OBJ_FALL1] ;
	obj_uv_get( o, fall_u[0], FALL_VTX, 0 ) ;
	o = w->obj[OBJ_FALL2] ;
	obj_uv_get( o, fall_u[1], FALL_VTX, 0 ) ;
	o = w->obj[OBJ_FALL3] ;
	obj_uv_get( o, fall_u[2], FALL_VTX, 0 ) ;
	o = w->obj[OBJ_FALL4] ;
	obj_uv_get( o, fall_u[3], FALL_VTX, 0 ) ;
	o = w->obj[OBJ_FALL5] ;
	obj_uv_get( o, fall_u[4], FALL_VTX, 0 ) ;
	o = w->obj[OBJ_FALL6] ;
	obj_uv_get( o, fall_u[5], FALL_VTX, 0 ) ;
	o = w->obj[OBJ_POND] ;
	obj_uv_get( o, pond_u, POND_VTX, 0 ) ;
}

/* move the textures of the pond and what runs into it */
static Sint32 water_move( AG_WORK *w )
{
	Sint32 **obj ;
	Float v ;
	Sint32 wait ;

	obj = w->obj ;
	if( !game_hold ) {
		v = 0.01f ;
		obj_uv_move( obj[OBJ_FALL1], v, 0.0f ) ;
		obj_uv_move( obj[OBJ_FALL3], v, 0.0f ) ;
		obj_uv_move( obj[OBJ_FALL5], v, 0.0f ) ;
		v = 0.005f ;
		obj_uv_move( obj[OBJ_FALL2], v, 0.0f ) ;
		obj_uv_move( obj[OBJ_FALL4], v, 0.0f ) ;
		obj_uv_move( obj[OBJ_FALL6], v, 0.0f ) ;
		v = -0.002f ;
		if( nl_vwait_count > 1 ) v *= nl_vwait_count ;
		if( poly_load < 4 ) obj_uv_move( obj[OBJ_POND], -v, 0.0f ) ;
		if( w->cnt % 100 == 0 ) {
			obj_uv_put( obj[OBJ_FALL1], fall_u[0], FALL_VTX, 0 ) ;
			obj_uv_put( obj[OBJ_FALL3], fall_u[2], FALL_VTX, 0 ) ;
			obj_uv_put( obj[OBJ_FALL5], fall_u[4], FALL_VTX, 0 ) ;
		}
		if( w->cnt % 200 == 0 ) {
			obj_uv_put( obj[OBJ_FALL2], fall_u[1], FALL_VTX, 0 ) ;
			obj_uv_put( obj[OBJ_FALL4], fall_u[3], FALL_VTX, 0 ) ;
			obj_uv_put( obj[OBJ_FALL6], fall_u[5], FALL_VTX, 0 ) ;
		}
		wait = nl_vwait_count * 500 ;
		if( w->cnt % wait == 0 ) obj_uv_put( obj[OBJ_POND], pond_u, POND_VTX, 0 ) ;
	}
	return 1 ;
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

/* how many lanterns a fighter can hit */
Sint32 stg15_wall_max( void )
{
	if( poly_load > 2 ) return 0 ;
	return LANTERN_NUM() ;
}

/* lantern no as something to hit: a post half a unit wide */
Sint32 stg15_wall_get( Sint32 no, WIN_HIT *p )
{
	if( LANTERN_NUM() <= no || no < 0 ) return 0 ;
	p->broken = 0 ;
	p->pos.x = lantern_tbl[no].pos.x ;
	p->pos.y = lantern_tbl[no].pos.y ;
	p->pos.z = lantern_tbl[no].pos.z ;
	p->rx = 0.25f ;
	p->height = 3.5f ;
	p->rz = 0.25f ;
	return 1 ;
}

/* the floor's kind at a place: not water where the floor stands higher than it */
Sint32 stg15_floor_kind( VECTOR *pos )
{
	Sint32 kind ;
	Float y ;

	kind = floor_kind( pos->x, pos->z ) ;
	y = floor_y( pos->x, pos->z ) ;
	if( WATER_KIND_CK( kind ) && y > water_y + 1.0f ) kind = 0 ;
	return kind ;
}

/* 1 where a ring may spread on the water, 0 near the two places of land_pos */
static Sint32 land_ck( Float x, Float z )
{
	VECTOR v ;

	v.x = x ;
	v.y = 0.0f ;
	v.z = z ;
	if( nlLength( &v, &land_pos[0] ) < 3.0f || nlLength( &v, &land_pos[1] ) < 2.0f ) return 0 ;
	return 1 ;
}

/* the fireflies, and their light on the water under them */
static void firefly_main( Sint32 slot )
{
	Sint32 **obj ;
	Sint32 *o ;
	FIREFLY *p ;
	Sint32 i ;
	VECTOR v ;

	obj = stg_obj[slot] ;
	for( i = 0 ; i < LAMP_MAX ; i ++ ) lantern_ang[i] += 0x200 ;
	o = obj[OBJ_FLY] ;
	fade_color_set( 1.0f, 1.0f, 1.0f ) ;
	obj_blend_set( o, BLEND_SRC_ALPHA, BLEND_ONE ) ;
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	if( poly_load ) firefly_num = FLY_NUM - poly_load * 6 ;
	else firefly_num = FLY_NUM ;
	p = firefly ;
	i = firefly_num ;
	while( i ) {
		mtx_load_d( &view_mtx ) ;
		mtx_move_y( water_y + 1.0f ) ;
		swing_pos_set( &v, p ) ;
		mtx_rot_y( cam_ang_y ) ;
		mtx_rot_x( -cam_ang_x ) ;
		mtx_scale_xy( p->scale, p->scale ) ;
		obj_put_lit( o ) ;
		if( v.y < 0.3f ) {
			if( ( nlRand() * 3 ) >> 16 ) {
				mtx_load_d( &view_mtx ) ;
				mtx_move_y( water_y + 1.0f ) ;
				nlTranslate( v.x, 0.02f, v.z ) ;
				mtx_rot_x( 0xC000 ) ;
				mtx_scale_xy( 1.5f, 1.5f ) ;
				nlSetScaleFactor( 1.5f ) ;
				obj_put_lit_a( o, 0.7f - v.y * 2.0f ) ;
			}
		}
		p->scale += p->scale_add ;
		if( p->scale < 0.1f ) p->scale_add = 0.05f ;
		else if( p->scale > 1.0f ) p->scale_add = -0.01f ;
		p ++ ;
		i -- ;
	}
	if( conte_time == 1 ) {
		for( i = 0 ; i < 4 ; i ++ ) {
			part[i].pos.x = 0.0f ;
			part[i].pos.y = 0.0f ;
			part[i].pos.z = 0.0f ;
			part[i].rx = 0 ;
			part[i].ry = 0 ;
			part[i].rz = 0 ;
			part[i].cnt = 0 ;
		}
		for( i = 0 ; i < SPARK_MAX ; i ++ ) {
			spark[i].pos.x = 0.0f ;
			spark[i].pos.y = 0.0f ;
			spark[i].pos.z = 0.0f ;
			spark[i].scale = 0.4f ;
			spark[i].scale_add = -0.0015f ;
		}
	}
	if( conte_on && scene_now == SCENE_FIREFLY ) firefly_big( slot ) ;
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
}

/* part no of the big firefly moves to its place in max frames */
#define PART_MOVE( no, max ) \
	part[no].cnt ++ ; \
	if( part[no].cnt > ( max ) ) part[no].cnt = ( max ) ; \
	if( part[no].cnt < ( max ) ) { \
		part[no].pos.x = part[no].cnt * part_pos[no].x * ( 1.0f / ( max ) ) ; \
		part[no].pos.y = part[no].cnt * part_pos[no].y * ( 1.0f / ( max ) ) ; \
		part[no].pos.z = part[no].cnt * part_pos[no].z * ( 1.0f / ( max ) ) ; \
		part[no].rx = part[no].cnt * part_ang[no].rx / ( max ) ; \
		part[no].ry = part[no].cnt * part_ang[no].ry / ( max ) ; \
		part[no].rz = part[no].cnt * part_ang[no].rz / ( max ) ; \
	}

/* SCENE_FIREFLY: one firefly close by, which opens its wings and flies off */
static void firefly_big( Sint32 slot )
{
	Sint32 **obj ;
	Float scale ;
	VECTOR pos2, pos ;

	obj = stg_obj[slot] ;
	if( part[0].cnt ) {
		PART_MOVE( 0, WING_TIME ) ;
		if( part[0].cnt == WING_TIME ) {
			part[0].pos.x = part_pos[0].x ;
			part[0].pos.y = part_pos[0].y ;
			part[0].pos.z = part_pos[0].z ;
			part[0].rx = part_ang[0].rx ;
			part[0].ry = part_ang[0].ry + nlRand() % 0x800 ;
			part[0].rz = part_ang[0].rz ;
		}
		PART_MOVE( 1, WING_TIME2 ) ;
		if( part[1].cnt == WING_TIME2 ) {
			part[1].pos.x = part_pos[1].x ;
			part[1].pos.y = part_pos[1].y ;
			part[1].pos.z = part_pos[1].z ;
			part[1].rx = part_ang[1].rx ;
			part[1].ry = part_ang[1].ry ;
			part[1].rz = part_ang[1].rz ;
		}
		part[2].cnt ++ ;
		if( part[2].cnt < 100 ) part[2].ry = 0 ;
		else if( part[2].cnt < 130 ) part[2].ry = ( part[2].cnt - 100 ) * DEG( 12 ) ;
		else part[2].ry = 0 ;
		part[3].cnt ++ ;
		if( part[3].cnt < 110 ) {
			part[3].pos.x = 0.0f ;
			part[3].pos.y = 0.0f ;
			part[3].pos.z = 0.0f ;
		}
		else {
			part[3].pos.x += 0.007f ;
			part[3].pos.y += 0.02f ;
			part[3].pos.z += 0.003f ;
		}
	}
	part[2].rx += 0x100 ;
	part[2].pos.y = nlSin( part[2].rx ) * 0.05f - nlSin( part[2].ry ) * 0.01f ;
	part[3].rx += 0xA0 ;
	mtx_load_d( &view_mtx ) ;
	nlTranslate( part[4].pos.x, part[4].pos.y + 1.0f, part[4].pos.z ) ;
	nlScale( 0.2f, 0.2f, 0.2f ) ;
	mtx_rot_y( part[4].ry ) ;
	obj_put_lit( obj[OBJ_PERCH] ) ;
	nlTranslate( 0.0f, part[2].pos.y, 0.0f ) ;
	obj_put_lit( obj[OBJ_PERCH_TIP] ) ;
	nlTranslate( part[3].pos.x, part[3].pos.y + 4.148f, part[3].pos.z + 5.055f ) ;
	mtx_rot_x( 0x20FE ) ;
	obj_put_lit( obj[OBJ_FIREFLY] ) ;
	nlPushMatrix( NULL ) ;
	nlTranslate( part[0].pos.x - 0.0061f, part[0].pos.y, part[0].pos.z - 0.0012f ) ;
	obj_put_lit( obj[OBJ_WING_A] ) ;
	nlPopMatrix( 1 ) ;
	nlPushMatrix( NULL ) ;
	nlTranslate( -part[0].pos.x + 0.0061f, part[0].pos.y, part[0].pos.z - 0.0012f ) ;
	obj_put_lit( obj[OBJ_WING_A2] ) ;
	nlPopMatrix( 1 ) ;
	nlPushMatrix( NULL ) ;
	nlTranslate( part[1].pos.x - 0.015f, part[1].pos.y - 0.0147f, part[1].pos.z + 0.015f ) ;
	obj_put_lit( obj[OBJ_WING_B] ) ;
	nlPopMatrix( 1 ) ;
	nlPushMatrix( NULL ) ;
	nlTranslate( -part[1].pos.x + 0.015f, part[1].pos.y - 0.0147f, part[1].pos.z + 0.015f ) ;
	obj_put_lit( obj[OBJ_WING_B2] ) ;
	nlPopMatrix( 1 ) ;
	spark[0].scale += spark[0].scale_add ;
	if( spark[0].scale < 0.12f ) spark[0].scale_add = 0.01f ;
	else if( spark[0].scale > 0.4f ) spark[0].scale_add = -0.0017f ;
	scale = spark[0].scale ;
	pos2.x = 0.0f ;
	pos2.y = 0.0f ;
	pos2.z = 0.17f ;
	vec_calc( &pos2, &pos ) ;
	nlUnitMatrix() ;
	nlTranslate( pos.x, pos.y, pos.z + 0.007f ) ;
	mtx_rot_x( 0xEA00 ) ;
	mtx_scale_xy( scale, scale ) ;
	obj_put_lit( obj[OBJ_FLY] ) ;
	fade_color_set( stg_fade.r, stg_fade.g, stg_fade.b ) ;
}

/* the big firefly at rest, the lanterns' swing begun at random, and the small ones: 30 about one corner, the rest all round */
static void firefly_init( void )
{
	Sint32 i ;

	for( i = 0 ; i < PART_MAX ; i ++ ) {
		part[i].pos.x = 0.0f ;
		part[i].pos.y = 0.0f ;
		part[i].pos.z = 0.0f ;
		part[i].rx = 0 ;
		part[i].ry = 0 ;
		part[i].rz = 0 ;
		part[i].cnt = 0 ;
	}
	part[4].pos.x = 20.5f ;
	part[4].pos.y = -0.6f ;
	part[4].pos.z = -22.0f ;
	part[4].ry = 0xCE00 ;
	for( i = 0 ; i < LAMP_MAX ; i ++ ) lantern_ang[i] = nlRand() & 0xFFFF ;
	for( i = 0 ; i < FLY_MAX ; i ++ ) {
		if( i < 30 ) {
			firefly[i].pos.x = 15.0f + ( nlRandom() - 0.5f ) * 20.0f ;
			firefly[i].pos.z = -15.0f + ( nlRandom() - 0.5f ) * 20.0f ;
			if( i < 10 ) firefly[i].pos.y = nlRandom() * 0.5f ;
			else firefly[i].pos.y = nlRandom() * 4.0f ;
			firefly[i].h = firefly[i].pos.y * nlRandom() ;
		}
		else {
			firefly[i].pos.x = ( nlRandom() - 0.5f ) * 30.0f ;
			firefly[i].pos.y = nlRandom() * 4.0f ;
			firefly[i].pos.z = ( nlRandom() - 0.5f ) * 30.0f ;
			firefly[i].h = firefly[i].pos.y * nlRandom() ;
			if( firefly[i].pos.y - firefly[i].h < 0.3f ) firefly[i].pos.y += 0.3f ;
		}
		firefly[i].r = nlRandom() * 10.0f ;
		firefly[i].scale = 0.2f + nlRandom() * 0.8f ;
		firefly[i].ang2 = nlRand() * 2 ;
		firefly[i].ang = nlRand() * 2 ;
		firefly[i].scale_add = nlRand() % 2 ? 0.05f : -0.01f ;
	}
	firefly_num = FLY_NUM ;
}

/* let both sides of the bridge's strips be seen */
static Sint32 obj_two_side( Sint32 slot )
{
	Sint32 *obj ;
	STG_STRIP *p ;

	obj = stg_obj[slot][OBJ_BRIDGE] ;
	if( obj == NULL || *obj == 0 ) return 0 ;
	p = OBJ_STRIP( obj ) ;
	while( p->pcw ) {
		STG_STRIP_KIND( p )->cull = CULL_SMALL ;
		STG_STRIP_STEP( p ) ;
	}
	return 1 ;
}
