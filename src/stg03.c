/* Stage 3, a cave of ice. Shafts of light stand in it, each dimmed where a nearer one covers it; its walls
   change for rougher models when they are far. In one of Ayane's throws fourteen flames are lit beside
   her, then a beam goes up, and rings of light fly to the other. */
#include "types.h"
#include "matrix.h"
#include "sega.h"
#include "gamenow.h"
#include "stg_id.h"
#include "player.h"
#include "model.h"
#include "chr_id.h"
#include "modelobj.h"
#include "stg.h"
#include "hitmap.h"
#include "camera.h"
#include "light.h"
#include "plwork.h"
#include "stgnow.h"
#include "strip.h"
#include "angle.h"
#include "movedata.h"

#define LIGHT_MAX	4
#define DRAW_MAX	41
#define NO_SHADOW_MAX	35
#define FAR_MAX		59
#define SHADOW_MAX	49
#define SHAFT_MAX	4
#define SHAFT_ANG	DEG( 10 )	/* the shafts are brightest with the camera half of this off level, and unseen this far from there */
#define RING_MAX	32
#define RING_STEP	30
#define FLASH_MAX	2
#define BEAM_STEP	6
#define FLAME_MAX	14
#define FLAME_STEP	4			/* frames of its animation */

/* the models it asks for by name, as they look */
enum {
	OBJ_FLASH = 32,					/* a star with blue round it */
	OBJ_SHAFT = 101,				/* a shaft of light, from its top down */
	OBJ_POOL = 179,					/* the pools of light on the ground, */
	OBJ_POOL2,						/* gl2_light02 and on */
	OBJ_POOL3,
	OBJ_POOL4
} ;

#define FOG_BLUE	0x306E
#define FOG_DENSITY	72.0f
#define FOG_STEP	16			/* of its table's, from thick to clear */

/* the throw: its two moves, and the frames of it (burst_time) */
#define MOVE_LIGHT	0x197	/* the flames are lit */
#define MOVE_THROW	0x198
#define FLAME_WAIT	8			/* a flame is lit each time so many frames have gone, */
#define TIME_FLAME	114			/* before this one */
#define TIME_DARK	60			/* the fog has gone dark */
#define TIME_SKIP	90			/* the second move starts here at least */
#define TIME_BEAM	251
#define TIME_WHITE	270			/* the fog goes white, in thirty frames */
#define TIME_RING	275

typedef struct GL_DRAW {
	Sint32	no;				/* 0x0 */
	Sint32	light;			/* 0x4: in light_tbl; -1, the stage's own */
	Sint32	disp;			/* 0x8 */
	char	*name;			/* 0xC */
} GL_DRAW;

typedef struct GL_FAR {
	Sint32	near, far;		/* 0x0 */
	Sint16	light;			/* 0x8 */
	Sint16	unk_0A;			/* 0xA: not read */
	Float	dist;			/* 0xC: from here on it is far */
} GL_FAR;

typedef struct SHAFT {
	VECTOR	top, foot;		/* 0x00 */
	Float	size;			/* 0x18 */
} SHAFT;

typedef struct RING {
	VECTOR	pos;			/* 0x00 */
	VECTOR	v;				/* 0x0C */
	Float	alpha;			/* 0x18 */
	Float	scale;			/* 0x1C */
	Sint32	ang;			/* 0x20 */
	Sint16	time;			/* 0x24 */
	Sint16	on;				/* 0x26 */
	Sint16	head;			/* 0x28: it flies, and leaves the others behind it; not drawn */
	Sint16	no;				/* 0x2A: in ring_no */
} RING;

typedef struct FLASH {
	VECTOR	pos;			/* 0x00 */
	Float	alpha;			/* 0x0C */
	Sint16	time;			/* 0x10 */
	Sint16	on;				/* 0x12 */
} FLASH;

typedef struct BEAM {
	VECTOR	pos, end;		/* 0x00 */
	Float	alpha;			/* 0x18 */
	Sint16	time;			/* 0x1C: below 0 without one */
	Sint16	no;				/* 0x1E: its model's, in beam_no */
} BEAM;

typedef struct FLAME {
	VECTOR	pos;			/* 0x00 */
	Float	add;			/* 0x0C: to alpha */
	Float	alpha;			/* 0x10 */
	Sint16	no;				/* 0x14: in flame_no */
	Sint16	time;			/* 0x16 */
} FLAME;

static Sint32 unk_0C270408[2] ;			/* these two: set, never read */
static Sint32 unk_0C270410[2] ;
static STG_LIGHT light_ofs ;		/* added to the stage's light, for what has none in light_tbl */
static FOG_COLOR put_color ;			/* the fog's, as it is this frame */
static FOG_COLOR fog_rgb ;
static Float fog_min ;				/* the fog is this thick at least */
static Uint32 flame_tex[16][8] ;	/* the frames' textures */
static Sint32 burst_time ;
static RING ring[RING_MAX] ;
static FLASH flash[FLASH_MAX] ;
static BEAM beam ;
static FLAME flame[FLAME_MAX] ;
static Sint16 unk_0C270D58 ;			/* only ever cleared */
#pragma aligndata8( flame_mtx )
static MATRIX flame_mtx ;			/* where the player stood */

static STG_LIGHT light_tbl[LIGHT_MAX] = {
	{ 0.7f, 0, 0x1000, 1.0f, 1.0f, 1.0f },
	{ 0.7f, -0x2A00, 0x40000, 1.0f, 1.0f, 1.0f },
	{ 0.71f, -0x3200, -0x1A00, 0.69f, 0.92f, 1.0f },
	{ 0.71f, -0x3C00, 0x12C00, 0.69f, 0.92f, 1.0f },
} ;

/* what is always drawn */
static GL_DRAW draw_tbl[DRAW_MAX] = {
	{ 168, -1, 1, "gl2_ground17" },
	{ 169, -1, 1, "gl2_ground18" },
	{ 170, -1, 1, "gl2_ground19" },
	{ 200, -1, 1, "gl2_rock04" },
	{ 201, -1, 1, "gl2_rock05" },
	{ 202, -1, 1, "gl2_rock06" },
	{ 203, -1, 1, "gl2_rock09" },
	{ 209, -1, 1, "gl2_rock13" },
	{ 212, -1, 1, "gl2_rock15" },
	{ 213, -1, 1, "gl2_rock16" },
	{ 89, -1, 1, "gl2_cliff01" },
	{ 90, -1, 1, "gl2_cliff02" },
	{ 91, -1, 1, "gl2_cliff03" },
	{ 92, -1, 1, "gl2_cliff04" },
	{ 93, -1, 1, "gl2_cliff05" },
	{ 94, -1, 1, "gl2_cliff06" },
	{ 95, -1, 1, "gl2_cliff07" },
	{ 96, -1, 1, "gl2_cliff08" },
	{ 98, -1, 1, "gl2_cliff10" },
	{ 99, -1, 1, "gl2_cliff11" },
	{ 171, -1, 1, "gl2_ice01" },
	{ 172, -1, 1, "gl2_ice02" },
	{ 173, -1, 1, "gl2_ice03" },
	{ 174, -1, 1, "gl2_ice04" },
	{ 175, -1, 1, "gl2_ice05" },
	{ 176, -1, 1, "gl2_ice07" },
	{ 177, -1, 1, "gl2_ice08" },
	{ 178, -1, 1, "gl2_ice09" },
	{ 179, -1, 1, "gl2_light02" },
	{ 180, -1, 1, "gl2_light03" },
	{ 181, -1, 1, "gl2_light04" },
	{ 182, -1, 1, "gl2_light06" },
	{ 214, -1, 1, "gl2_sky01" },
	{ 215, -1, 1, "gl2_sky02" },
	{ 216, -1, 1, "gl2_sky03" },
	{ 217, -1, 1, "gl2_sky04" },
	{ 218, -1, 1, "gl2_sky05" },
	{ 230, 3, 1, "gl2_tura01" },
	{ 231, 3, 1, "gl2_tura01" },
	{ 232, 3, 1, "gl2_tura02" },
	{ 244, 2, 1, "gl2_tura051" },
} ;

/* what is drawn from a rougher model when it is far */
static GL_FAR far_tbl[FAR_MAX] = {
	{ 152, 73, -1, 1, 30.0f },
	{ 153, 74, -1, 1, 30.0f },
	{ 154, 75, -1, 1, 30.0f },
	{ 155, 76, -1, 1, 30.0f },
	{ 156, 77, -1, 1, 30.0f },
	{ 157, 78, -1, 1, 30.0f },
	{ 158, 79, -1, 1, 30.0f },
	{ 159, 80, -1, 1, 30.0f },
	{ 160, 81, -1, 1, 30.0f },
	{ 161, 82, -1, 1, 30.0f },
	{ 162, 83, -1, 1, 30.0f },
	{ 163, 84, -1, 1, 30.0f },
	{ 164, 85, -1, 1, 30.0f },
	{ 165, 86, -1, 1, 30.0f },
	{ 166, 87, -1, 1, 30.0f },
	{ 167, 88, -1, 1, 30.0f },
	{ 193, 116, -1, 0, 30.0f },
	{ 194, 117, -1, 0, 30.0f },
	{ 195, 118, -1, 0, 30.0f },
	{ 196, 119, -1, 0, 30.0f },
	{ 197, 120, -1, 0, 30.0f },
	{ 198, 121, -1, 0, 30.0f },
	{ 199, 122, -1, 0, 30.0f },
	{ 204, 123, -1, 0, 30.0f },
	{ 205, 124, -1, 0, 30.0f },
	{ 206, 125, -1, 0, 30.0f },
	{ 207, 126, -1, 0, 30.0f },
	{ 208, 127, -1, 0, 30.0f },
	{ 210, 128, -1, 0, 30.0f },
	{ 211, 129, -1, 0, 30.0f },
	{ 97, 71, -1, 0, 30.0f },
	{ 100, 72, -1, 0, 30.0f },
	{ 221, 130, -1, 0, 30.0f },
	{ 222, 131, -1, 0, 30.0f },
	{ 223, 132, -1, 0, 30.0f },
	{ 224, 133, -1, 0, 30.0f },
	{ 225, 134, -1, 0, 30.0f },
	{ 226, 135, -1, 0, 30.0f },
	{ 227, 136, -1, 0, 30.0f },
	{ 228, 137, 3, 0, 30.0f },
	{ 229, 138, 3, 0, 30.0f },
	{ 234, 142, 2, 0, 30.0f },
	{ 235, 143, 2, 0, 30.0f },
	{ 236, 144, 2, 0, 30.0f },
	{ 233, 141, 2, 0, 30.0f },
	{ 238, 146, 2, 0, 30.0f },
	{ 239, 147, 2, 0, 30.0f },
	{ 240, 148, 2, 0, 30.0f },
	{ 241, 149, 2, 0, 30.0f },
	{ 242, 150, 2, 0, 30.0f },
	{ 243, 151, 2, 0, 30.0f },
	{ 237, 145, 2, 0, 30.0f },
	{ 183, 106, 3, 0, 30.0f },
	{ 184, 107, 3, 0, 30.0f },
	{ 185, 108, 3, 0, 30.0f },
	{ 186, 109, 3, 0, 30.0f },
	{ 188, 111, 3, 0, 30.0f },
	{ 190, 113, 3, 0, 30.0f },
	{ 191, 114, 3, 0, 30.0f },
} ;

/* what a shadow falls on as it does on the floor */
static Sint32 shadow_no[SHADOW_MAX] = {
	152, 153, 154, 155, 156, 157, 158, 159, 160, 161, 162, 163, 164, 165, 166, 167,
	168, 169, 170, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85,
	86, 87, 88, 130, 131, 132, 133, 134, 135, 136, 221, 222, 223, 224, 225, 226,
	227,
} ;

/* what no shadow falls on */
static Sint32 no_shadow_no[NO_SHADOW_MAX] = {
	116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128, 129, 193, 194,
	195, 196, 197, 198, 199, 200, 201, 202, 203, 204, 205, 206, 207, 208, 209, 210,
	211, 212, 213,
} ;

static SHAFT shaft_tbl[SHAFT_MAX] = {
	{ { 0.0f, 25.0f, -2.0f }, { 0.0f, 4.0f, -4.0f }, 2.0f },
	{ { -6.0f, 25.0f, -6.0f }, { -9.5f, 6.0f, -4.0f }, 1.25f },
	{ { 7.0f, 25.0f, -4.0f }, { 10.0f, 6.0f, -10.0f }, 1.25f },
	{ { 5.0f, 25.0f, 1.0f }, { 5.0f, 4.0f, 10.0f }, 1.0f },
} ;

/* a ring's models, by its age */
static Sint16 ring_no[RING_STEP] = {
	0, 11, 22, 24, 25, 26, 27, 28, 29, 1, 2, 3, 4, 5, 6, 7,
	8, 9, 10, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 23,
} ;

static Sint16 flame_no[FLAME_MAX] = {
	34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47,
} ;

static Sint16 beam_no[BEAM_STEP] = {
	65, 66, 67, 68, 69, 70,
} ;

/* nothing reads it */
static Sint32 unused_no[5] = {
	32, 33, 48, 49, 50,
} ;

/* the models whose textures step, and those that hold each one's frames */
static Sint32 flame_tex_no[FLAME_MAX] = {
	34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47,
} ;

static Sint32 flame_src_no[FLAME_MAX] = {
	51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64,
} ;

/* where the flames burn, from the player */
static VECTOR flame_pos[FLAME_MAX] = {
	{ -0.392f, 1.44999981f, 0.21000013f },
	{ -0.392f, 1.33f, 0.21000013f },
	{ -0.392f, 1.2099998f, 0.21000013f },
	{ -0.392f, 1.09f, 0.21000013f },
	{ -0.392f, 0.96999991f, 0.21000013f },
	{ -0.45399997f, 1.44999981f, 0.2800003f },
	{ -0.45399997f, 1.33f, 0.2800003f },
	{ -0.45399997f, 1.2099998f, 0.2800003f },
	{ -0.45399997f, 1.09f, 0.2800003f },
	{ -0.45399997f, 0.96999991f, 0.2800003f },
	{ -0.516f, 1.44999981f, 0.35f },
	{ -0.516f, 1.33f, 0.35f },
	{ -0.516f, 1.2099998f, 0.35f },
	{ -0.516f, 1.09f, 0.35f },
} ;

static Sint32 shaft_draw( Sint32 slot ) ;
static Sint32 obj_tex_get( Sint32 *obj, Uint32 *tbl, Sint32 max ) ;
static Sint32 obj_tex_set( Sint32 *obj, Uint32 adr ) ;
static Sint32 burst_init( Sint32 slot ) ;
static Sint32 ring_set( VECTOR *pos, VECTOR *v, Sint32 head, Sint32 ang ) ;
static void ring_main( void ) ;
static Sint32 ring_put( Sint32 slot ) ;
static Sint32 flash_set( VECTOR *pos ) ;
static void flash_draw( Sint32 slot ) ;
static void beam_main( void ) ;
static void beam_draw( VECTOR *a, VECTOR *b, Sint32 slot, Sint32 no, Float alpha ) ;
static void flame_clear( void ) ;
static void flame_mtx_set( void ) ;
static void flame_set( VECTOR *pos ) ;
static void flame_main( Sint32 slot, Sint32 time ) ;
static void flame_draw( Sint32 slot ) ;

#pragma inline( gl_light )
static void gl_light( STG_LIGHT *p )
{
	STG_LIGHT_PUT( *p ) ;
	return ;
}

#pragma inline( shadow_init )
static void shadow_init( Sint32 **obj )
{
	Sint32 *p ;
	Sint32 i ;
	Sint32 *o ;

	for( p = no_shadow_no, i = NO_SHADOW_MAX ; i > 0 ; i --, p ++ ) {
		o = obj[*p] ;
		obj_shadow_set( o, 0 ) ;
	}
	for( p = shadow_no, i = SHADOW_MAX ; i > 0 ; i --, p ++ ) {
		o = obj[*p] ;
		obj_shadow_set( o, 2 ) ;
	}
}

/* a light that shines from a place; l points to it */
#define POINT_LIGHT( no, red, green, blue, px, py, pz ) \
	l = &ml_light[no] ; \
	l->kind = ML_POS ; \
	l->ambient[COL_A] = 0.0f ; \
	l->ambient[COL_R] = l->ambient[COL_G] = l->ambient[COL_B] = 0.0f ; \
	l->color[COL_A] = 0.0f ; \
	l->color[COL_R] = ( red ) ; \
	l->color[COL_G] = ( green ) ; \
	l->color[COL_B] = ( blue ) ; \
	l->pos.x = ( px ) ; \
	l->pos.y = ( py ) ; \
	l->pos.z = ( pz ) ; \
	l->rx = 0 ; \
	l->ry = 0

void stg03_init( Sint32 slot )
{
	Sint32 i ;
	Float *f ;
	Sint32 **obj ;
	Sint32 *p ;
	GL_DRAW *d ;
	GL_FAR *q ;
	SPOT_LIGHT *l ;
	STG_LIGHT keep ;

	unk_0C270408[0] = 10 ;
	unk_0C270408[1] = 1 ;
	unk_0C270410[0] = 5 ;		/* set twice; never read */
	unk_0C270410[0] = 4 ;
	unk_0C270410[1] = 1 ;
	STG_LIGHT_INIT( 0.71f, 0xA00, 0x6E00, 0.689997f, 0.919992f, 1.0f ) ;
	light_ofs.ambient = 0.0f ;
	light_ofs.rx = 0 ;
	light_ofs.ry = 0 ;
	light_ofs.r = 0.0f ;
	light_ofs.g = 0.0f ;
	light_ofs.b = 0.0f ;
	fog_min = 0.0f ;
	fog_rgb.color = put_color.color = FOG_BLUE ;
	stg_fog_set( FOG_DENSITY, put_color.color ) ;
	f = fog_table ;
	for( i = 0 ; i < FOG_STEP ; i ++, f ++ ) *f = 1.0f - i * ( 1.0f / FOG_STEP ) ;
	for( i = FOG_STEP ; i < FOG_TBL_MAX ; i ++, f ++ ) *f = 0.0f ;
	obj = stg_obj[slot] ;
	obj_blend_set( obj[OBJ_SHAFT], BLEND_SRC_ALPHA, BLEND_ONE ) ;
	obj_blend_set( obj[OBJ_POOL], BLEND_COLOR, BLEND_ONE ) ;
	obj_blend_set( obj[OBJ_POOL2], BLEND_COLOR, BLEND_ONE ) ;
	obj_blend_set( obj[OBJ_POOL3], BLEND_COLOR, BLEND_ONE ) ;
	obj_blend_set( obj[OBJ_POOL4], BLEND_COLOR, BLEND_ONE ) ;
	shadow_init( obj ) ;
	ML_LIGHT( 4, ML_DIR, 0.0f, 0.75f, 0.83f, 0.8f, -0x600, 0xA00, 0.0f, 0.0f, 0.0f ) ;
	ML_LIGHT( 5, ML_DIR, 0.0f, 1.0f, 0.72f, 0.89f, -0x7800, 0x400, 0.0f, 0.0f, 0.0f ) ;
	POINT_LIGHT( 6, 1.0f, 0.75f, 0.6f, -26.0f, 6.199838f, 6.268245f ) ;
	POINT_LIGHT( 7, 1.0f, 0.95f, 0.75f, 9.275777f, 5.2f, -17.742582f ) ;
	STG_LIGHT_GET( keep ) ;
	gl_light( &keep ) ;
	ml_light_set( 1 ) ;
	mtx_load_d( &view_mtx ) ;
	mtx_move_y( 1.0f ) ;
	for( d = draw_tbl, i = DRAW_MAX ; i > 0 ; i --, d ++ ) nlObjPutMLPreCalcLight( obj[d->no] ) ;
	for( q = far_tbl, i = FAR_MAX ; i > 0 ; i --, q ++ ) {
		nlObjPutMLPreCalcLight( obj[q->far] ) ;
		nlObjPutMLPreCalcLight( obj[q->near] ) ;
	}
	ml_light_end( 1 ) ;
	burst_time = 0 ;
}

void stg03_main( Sint32 slot )
{
	void ( *put_lit )( Sint32 *obj ) ;
	void ( *put )( Sint32 *obj ) ;
	void ( *func )( Sint32 *obj ) ;
	Sint32 **obj ;
	Sint32 *o ;
	GL_DRAW *d ;
	GL_FAR *q ;
	Float *f ;
	STG_LIGHT keep, now ;
	STG_LIGHT *l ;
	VECTOR cam ;
	Sint32 i, light ;
	Float len ;

	nlPushMatrix( NULL ) ;
	mtx_load_d( &view_mtx ) ;
	mtx_move_y( 1.0f ) ;
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	/* both ways the same: the plain ones */
	if( mlt_on && conte_on ) {
		put_lit = obj_put_lit ;
		put = obj_put ;
	}
	else {
		put_lit = obj_put_lit ;
		put = obj_put ;
	}
	cam.x = cam_x ;
	cam.y = cam_y ;
	cam.z = cam_z ;
	STG_LIGHT_GET( keep ) ;
	l = &now ;
	l->ambient = keep.ambient + light_ofs.ambient ;
	l->rx = keep.rx + light_ofs.rx ;
	l->ry = keep.ry + light_ofs.ry ;
	l->r = keep.r + light_ofs.r ;
	l->g = keep.g + light_ofs.g ;
	l->b = keep.b + light_ofs.b ;
	nlObjPutSetVtxColorMode( 1 ) ;
	obj = stg_obj[slot] ;
	light = -128 ;		/* none set yet */
	for( d = draw_tbl, func = put_lit, i = DRAW_MAX ; i > 0 ; i --, d ++ ) {
		o = obj[d->no] ;
		if( !d->disp ) continue ;
		if( !nlObjPutCheckSideCulling( o ) ) continue ;
		if( light != d->light ) {
			l = d->light < 0 ? &now : &light_tbl[d->light] ;
			gl_light( l ) ;
			func = put_lit ;
			light = d->light ;
		}
		( *func )( o ) ;
		func = put ;
	}
	for( q = far_tbl, i = FAR_MAX ; i > 0 ; i --, q ++ ) {
		o = obj[q->near] ;
		if( !nlObjPutCheckSideCulling( o ) ) continue ;
		len = nlLength( &cam, OBJ_POS( o ) ) ;
		nlObjPutSetVtxColorMode( 1 ) ;
		if( light != q->light ) {
			l = q->light < 0 ? &now : &light_tbl[q->light] ;
			gl_light( l ) ;
			light = q->light ;
			func = put_lit ;
		}
		if( len > q->dist ) o = obj[q->far] ;
		( *func )( o ) ;
		func = put ;
	}
	nlObjPutSetVtxColorMode( 0 ) ;
	light_ofs.ry += 10 ;
	l = &keep ;
	STG_LIGHT_PUT( *l ) ;
	shaft_draw( slot ) ;
	fog_min = 0.0f ;
	put_color.color = fog_rgb.color ;
	stg03_burst_main( slot, &fog_rgb.color, &put_color.color, &fog_min ) ;
	stg_fog_set( FOG_DENSITY, put_color.color ) ;
	f = fog_table ;
	for( i = 0 ; i < FOG_STEP ; i ++, f ++ ) {
		*f = 1.0f - i * ( 1.0f / FOG_STEP ) ;
		*f = MAX( *f, fog_min ) ;
	}
	for( i = FOG_STEP ; i < FOG_TBL_MAX ; i ++, f ++ ) *f = fog_min ;
	if( fight_stat != FS_REPLAY && stg_no[stg_bank ^ 1] == STG_WHITE_STORM ) stg00_rec_count() ;		/* the other slot still has stage 0, whose replay record goes on */
	nlPopMatrix( 1 ) ;
}

#define ABS( x )	( ( x ) < 0 ? -( x ) : ( x ) )

/* the shafts of light. One is dimmed where a nearer one covers it, and all of them as the camera looks
   up or down. */
static Sint32 shaft_draw( Sint32 slot )
{
	Sint32 *obj ;
	Float s, c, level, k, d ;
	MATRIX m ;
	VECTOR v ;
	VECTOR cam ;
	VECTOR at[SHAFT_MAX] ;
	Float depth[SHAFT_MAX] ;
	Float size[SHAFT_MAX] ;
	Float alpha[SHAFT_MAX] ;
	Sint32 i, j, n, ang ;
	SHAFT *p ;
	Float *a, *z, *r ;
	VECTOR *q ;

	obj = stg_obj[slot][OBJ_SHAFT] ;
	s = fsca_sin( cam_ang_y ) ;
	c = fsca_cos( cam_ang_y ) ;
	cam.x = cam_x ;
	cam.y = cam_y ;
	cam.z = cam_z ;
	ang = cam_ang_x ;
	ANG_SIGN_SET( ang ) ;
	ang += SHAFT_ANG / 2 ;
	if( ABS( ang ) > SHAFT_ANG ) level = 0.0f ;
	else level = 1.0f - ABS( ang ) * ( 1.0f / SHAFT_ANG ) ;
	mtx_load_d( &view_mtx ) ;
	z = depth ;
	q = at ;
	r = size ;
	for( i = SHAFT_MAX, p = shaft_tbl ; i > 0 ; z ++, r ++, q ++, i --, p ++ ) {
		vec_calc( &p->foot, &v ) ;
		if( 0.0f != ( *z = v.z ) ) {
			k = 3.5f / *z ;
			k = ABS( k ) ;
			*r = p->size / *z ;
			*r = ABS( *r ) ;
		}
		else {
			k = 1.0f ;
			*r = p->size ;
		}
		q->x = ( p->foot.x - cam.x ) * k ;
		q->y = ( p->foot.y - cam.y ) * k ;
		q->z = ( p->foot.z - cam.z ) * k ;
		q->x += cam.x ;
		q->y += cam.y ;
		q->z += cam.z ;
		q->y = 0.0f ;
	}
	for( z = depth, q = at, r = size, a = alpha, i = SHAFT_MAX ; i > 0 ; z ++, q ++, r ++, a ++, i -- ) {
		*a = 1.0f ;
		for( j = SHAFT_MAX ; j > 0 ; j -- ) {
			if( i == j ) continue ;
			n = SHAFT_MAX - j ;
			if( *z < depth[n] ) continue ;
			d = nlLength( q, &at[n] ) ;
			d = d - size[n] - *r ;
			d -= 0.5f ;
			if( d > 1.0f ) d = 1.0f ;
			d = MAX( d, 0.0f ) ;
			*a = MIN( *a, d ) ;
		}
	}
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	for( a = alpha, i = SHAFT_MAX ; i > 0 ; i --, a ++ ) *a *= level ;
	for( a = alpha, i = SHAFT_MAX, p = shaft_tbl ; i > 0 ; i --, p ++, a ++ ) {
		if( 0.0f == *a ) continue ;
		nlUnitMatrix() ;
		mtx_store( &m ) ;
		v.x = ( p->top.x - p->foot.x ) * 0.1f ;
		v.y = ( p->top.y - p->foot.y ) * 0.1f ;
		v.z = ( p->top.z - p->foot.z ) * 0.1f ;
		m.m[0][0] = c * p->size ;
		m.m[0][1] = 0.0f ;
		m.m[0][2] = -( s * p->size ) + 0.0f ;
		m.m[1][0] = v.x ;
		m.m[1][1] = v.y ;
		m.m[1][2] = v.z ;
		m.m[2][0] = s * p->size ;
		m.m[2][1] = 0.0f ;
		m.m[2][2] = c * p->size ;
		mtx_load_d( &view_mtx ) ;
		nlTranslate( p->top.x, p->top.y, p->top.z ) ;
		mtx_mul( &m ) ;
		nlSetScaleFactor( nlScalor( &v ) * 1.5f ) ;
		obj_put_lit_a( obj, *a ) ;
	}
	if( 0 ) obj_put_lit_a( obj, nlScalor( &v ) * 1.5f ) ;	/* forced */
	if( 0 ) nlTranslate( cam_x, 0.0f, s ) ;	/* forced */
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	return 1 ;
}

/* a model's texture addresses, max of them at most */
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

/* and give them all one address */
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

#pragma inline( ring_off )
static Sint32 ring_off( void )
{
	RING *p ;
	Sint32 i ;

	for( p = ring, i = RING_MAX ; i > 0 ; i --, p ++ ) p->on = 0 ;
	return 1 ;
}

#pragma inline( beam_clear )
static Sint32 beam_clear( void )
{
	beam.time = -1 ;
	return 1 ;
}

#pragma inline( beam_set )
static Sint32 beam_set( VECTOR *pos )
{
	beam.pos.x = pos->x ;
	beam.pos.y = pos->y ;
	beam.pos.z = pos->z ;
	beam.end.x = pos->x ;
	beam.end.y = pos->y + 7.5f ;
	beam.end.z = pos->z ;
	beam.alpha = 1.0f ;
	beam.time = 0 ;
	return 1 ;
}

#pragma inline( flash_clear )
static Sint32 flash_clear( void )
{
	FLASH *p ;
	Sint32 i ;

	for( p = flash, i = FLASH_MAX ; i > 0 ; i --, p ++ ) p->on = 0 ;
	return 1 ;
}

/* get the throw's effects ready; 0 if the slot's stage isn't this one */
static Sint32 burst_init( Sint32 slot )
{
	Sint32 **obj ;
	Sint16 *p ;
	Sint32 i ;

	if( stg_no[slot] != STG_BLUE_CAVE ) return 0 ;
	obj = stg_obj[slot] ;
	for( p = beam_no, i = BEAM_STEP ; i > 0 ; i --, p ++ ) obj_blend_set( obj[*p], BLEND_SRC_ALPHA, BLEND_ONE ) ;
	for( i = 0 ; i < TBL_MAX( flame_src_no ) ; i ++ ) {
		obj_tex_get( obj[flame_src_no[i]], flame_tex[i], FLAME_STEP ) ;
	}
	burst_time = 0 ;
	ring_off() ;
	flash_clear() ;
	beam_clear() ;
	flame_clear() ;
	return 1 ;
}

Sint32 stg03_burst_init( void )
{
	burst_time = 0 ;
	return 1 ;
}

/* the frame's part of lighting the flames */
#define FLAME_LIGHT() \
	if( burst_time == 2 ) flame_mtx_set() ; \
	flame_next()

#pragma inline( beam_put )
static Sint32 beam_put( Sint32 slot )
{
	if( beam.time < 0 ) return 0 ;
	if( !( beam.alpha > 0.0f ) ) return 0 ;
	beam_draw( &beam.pos, &beam.end, slot, beam.no, beam.alpha ) ;
	return 1 ;
}

/* light the next flame. Tecmo's slip: the count starts at 1, so flame_pos's first place is never used, and the
   last flame's is read past its end. */
#pragma inline( flame_next )
static void flame_next( void )
{
	if( burst_time < TIME_FLAME ) {
		if( ( burst_time + 1 ) % FLAME_WAIT == 0 ) flame_set( flame_pos + ( burst_time + 2 ) / FLAME_WAIT ) ;
	}
}

#pragma inline( flash_main )
static Sint32 flash_main( void )
{
	FLASH *p ;
	Sint32 i ;

	for( p = flash, i = FLASH_MAX ; i > 0 ; i --, p ++ ) {
		if( !p->on ) continue ;
		p->time ++ ;
		p->alpha -= 0.05f ;
		if( 0.0f > p->alpha ) p->on = 0 ;
	}
	return 1 ;
}

/* Ayane's throw, by the frames since it began. It also darkens the fog, and at the end lights it: the
   fog's own colour is in color, this frame's and the least of it go to put and fog. */
Sint32 stg03_burst_main( Sint32 slot, Uint32 *color, Uint32 *put, Float *fog )
{
	VECTOR v, d ;
	FOG_COLOR src, dst ;
	FOG_COLOR *q ;
	Sint32 i ;
	Sint16 pl ;
	Float level ;
	Sint32 n ;

	src.color = *color ;
	q = &dst ;
	q->color = *put ;
	if( !conte_on ) {
		burst_time = 0 ;
		return 0 ;
	}
	if( stg_no[slot] != STG_BLUE_CAVE ) {
		burst_time = 0 ;
		return 0 ;
	}
	if( pl_info[0].chr != AYANE && pl_info[1].chr != AYANE ) {
		burst_time = 0 ;
		return 0 ;
	}
	if( pl_info[0].chr == AYANE ) pl = 0 ;		/* with two of her, always the first */
	else pl = 1 ;
	if( !game_hold ) {
		if( pl_info[pl].move == MOVE_THROW || pl_info[pl].move == MOVE_LIGHT ) {
			if( burst_time == 0 ) burst_init( slot ) ;
			burst_time ++ ;
		}
		else {
			/* any other move leaves the time as it is */
		}
	}
	if( burst_time != 0 && burst_time < TIME_SKIP ) {
		if( pl_info[pl].move == MOVE_LIGHT ) {
			for( ; burst_time < TIME_SKIP ; burst_time ++ ) {
				FLAME_LIGHT() ;
				for( i = 0 ; i < nl_vwait_count ; i ++ ) flame_main( slot, burst_time ) ;
			}
		}
	}
	if( burst_time == 0 ) return 1 ;
	if( !game_hold ) {
		if( burst_time == 2 ) flame_mtx_set() ;
		if( burst_time == TIME_BEAM ) {
			mtx_load( &bone_mtx[pl][BONE_HAND2] ) ;
			vec_calc_xyz( 0.0f, 0.0f, 0.0f, &v ) ;
			flash_set( &v ) ;
			beam_set( &v ) ;
		}
		if( burst_time == TIME_RING ) {
			mtx_load( &bone_mtx[pl][BONE_HAND] ) ;
			vec_calc_xyz( 0.0f, 0.0f, 0.0f, &v ) ;
			flash_set( &v ) ;
			mtx_load( &bone_mtx[pl ^ 1][BONE_HAND2] ) ;
			vec_calc_xyz( 0.0f, 0.0f, 0.0f, &d ) ;
			d.y += 0.75f ;
			d.x -= v.x ;
			d.y -= v.y ;
			d.z -= v.z ;
			nlScaleUnitVector( &d, &d, 1.5f ) ;
			ring_set( &v, &d, 1, 0 ) ;
		}
		flame_next() ;
		ring_main() ;
		flash_main() ;
		beam_main() ;
		for( i = 0 ; i < nl_vwait_count ; i ++ ) flame_main( slot, burst_time ) ;
	}
	ring_put( slot ) ;
	flash_draw( slot ) ;
	beam_put( slot ) ;
	flame_draw( slot ) ;
	if( burst_time < TIME_DARK ) {
		level = 1.0f - burst_time * ( 1.0f / TIME_DARK ) ;
		level = MIN( level, 1.0f ) ;
		level = MAX( level, 0.0f ) ;
		q->c.a = level * src.c.a ;
		q->c.r = level * src.c.r ;
		q->c.g = level * src.c.g ;
		q->c.b = level * src.c.b ;
	}
	else if( burst_time > TIME_WHITE ) {
		level = ( burst_time - TIME_WHITE ) * ( 1.0f / 30 ) ;
		level = MIN( level, 1.0f ) ;
		level = MAX( level, 0.0f ) ;
		n = level * 255.0f ;
		q->c.a = n ;
		q->c.r = n ;
		q->c.g = n ;
		q->c.b = n ;
		*fog = level ;
	}
	else q->color = 0 ;
	*color = src.color ;
	*put = q->color ;
	return 1 ;
}

/* start a ring at pos: the head flies by v, the others stay and spread. 0 with none free. */
static Sint32 ring_set( VECTOR *pos, VECTOR *v, Sint32 head, Sint32 ang )
{
	RING *p ;
	Sint32 i ;

	for( p = ring, i = RING_MAX ; i > 0 ; i --, p ++ ) {
		if( !p->on ) break ;
	}
	if( i == 0 ) return 0 ;
	p->on = 1 ;
	p->pos.x = pos->x ;
	p->pos.y = pos->y ;
	p->pos.z = pos->z ;
	p->v.x = v->x ;
	p->v.y = v->y ;
	p->v.z = v->z ;
	p->scale = 0.75f ;
	p->alpha = 1.0f ;
	p->no = 0 ;
	p->time = 0 ;
	p->head = head ;
	p->ang = ang ;
	return 1 ;
}

/* move the rings; the head leaves one behind it in each of its first twelve frames */
static void ring_main( void )
{
	RING *p ;
	Sint32 i ;

	for( p = ring, i = RING_MAX ; i > 0 ; i --, p ++ ) {
		if( !p->on ) continue ;
		if( p->head ) {
			p->pos.x += p->v.x ;
			p->pos.y += p->v.y ;
			p->pos.z += p->v.z ;
			if( p->time < 12 ) ring_set( &p->pos, &p->v, 0, p->time * DEG( 20 ) ) ;
		}
		p->time ++ ;
		if( p->time & 1 ) p->no ++ ;
		p->alpha -= 1.0f / 64 ;
		p->scale += 0.125f ;
		if( 0.0f > p->alpha ) p->on = 0 ;
		if( p->no >= TBL_MAX( ring_no ) ) p->on = 0 ;
	}
}

static Sint32 ring_put( Sint32 slot )
{
	RING *p ;
	Sint32 i ;
	VECTOR axis ;

	axis.x = 0.0f ;
	axis.y = 0.0f ;
	axis.z = -1.0f ;
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	for( p = ring, i = RING_MAX ; i > 0 ; i --, p ++ ) {
		if( !p->on ) continue ;
		if( p->head ) continue ;
		mtx_load_d( &view_mtx ) ;
		nlTranslate( p->pos.x, p->pos.y, p->pos.z ) ;
		nlRotateV( &axis, &p->v ) ;
		mtx_rot_z( p->ang ) ;
		nlScale( p->scale, p->scale, p->scale ) ;
		scale_set( p->scale ) ;
		obj_put_lit_a( stg_obj[slot][ring_no[p->no]], p->alpha ) ;
	}
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	return 1 ;
}

/* start a flash; 0 with none free */
static Sint32 flash_set( VECTOR *pos )
{
	FLASH *p ;
	Sint32 i ;

	for( p = flash, i = FLASH_MAX ; i > 0 ; i --, p ++ ) {
		if( !p->on ) break ;
	}
	if( i == 0 ) return 0 ;
	p->on = 1 ;
	p->time = 0 ;
	p->alpha = 1.0f ;
	p->pos.x = pos->x ;
	p->pos.y = pos->y ;
	p->pos.z = pos->z ;
	return 1 ;
}

/* the flashes, drawn a little nearer the camera, and never right at it */
static void flash_draw( Sint32 slot )
{
	FLASH *p ;
	Sint32 i ;
	Float scale, a ;
	VECTOR cam, v ;

	cam.x = cam_x ;
	cam.y = cam_y ;
	cam.z = cam_z ;
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	for( p = flash, i = FLASH_MAX ; i > 0 ; i --, p ++ ) {
		if( !p->on ) continue ;
		scale = nlRandom() * 0.5f + 0.75f ;
		v.x = cam_x - p->pos.x ;
		v.y = cam_y - p->pos.y ;
		v.z = cam_z - p->pos.z ;
		nlScaleVector( &v, &v, 0.9f ) ;
		v.x += p->pos.x ;
		v.y += p->pos.y ;
		v.z += p->pos.z ;
		if( nlLength( &cam, &v ) < 0.35f ) {
			v.x = p->pos.x - cam_x ;
			v.y = p->pos.y - cam_y ;
			v.z = p->pos.z - cam_z ;
			nlScaleUnitVector( &v, &v, 0.35f ) ;
			v.x += cam_x ;
			v.y += cam_y ;
			v.z += cam_z ;
		}
		mtx_load_d( &view_mtx ) ;
		nlTranslate( v.x, v.y, v.z ) ;
		mtx_rot_y( cam_ang_y ) ;
		nlScale( scale, scale, scale ) ;
		a = p->alpha * scale ;
		scale_set( scale ) ;
		obj_put_lit_a( stg_obj[slot][OBJ_FLASH], a ) ;
	}
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
}

/* the beam shakes for eight frames, then fades */
static void beam_main( void )
{
	if( beam.time < 0 ) return ;
	if( beam.time < 8 ) {
		beam.end.x = beam.pos.x ;
		beam.end.z = beam.pos.z ;
		beam.end.x += ( nlRandom() - 0.5f ) * 3.0f ;
		beam.end.z += ( nlRandom() - 0.5f ) * 3.0f ;
		beam.no ++ ;
	}
	else {
		beam.alpha -= 0.1f ;
		if( 0.0f > beam.alpha ) beam.alpha = 0.0f ;
	}
	beam.time ++ ;
}

/* a beam from a to b, turned to the camera about its line */
static void beam_draw( VECTOR *a, VECTOR *b, Sint32 slot, Sint32 no, Float alpha )
{
	Float len, w ;
	VECTOR mid, dir, unused, v, n ;		/* one not used */
	MATRIX m ;

	if( a->x == b->x && a->y == b->y && a->z == b->z ) return ;
	len = nlLength( a, b ) ;
	w = len * 0.25f ;
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	nlPushMatrix( NULL ) ;
	mid.x = ( a->x + b->x ) * 0.5f ;
	mid.y = ( a->y + b->y ) * 0.5f ;
	mid.z = ( a->z + b->z ) * 0.5f ;
	dir.x = b->x - a->x ;
	dir.y = b->y - a->y ;
	dir.z = b->z - a->z ;
	v.x = cam_x - a->x ;
	v.y = cam_y - a->y ;
	v.z = cam_z - a->z ;
	nlOuterProduct( &dir, &v, &n ) ;
	nlVoidUnitVector( &n ) ;
	n.x *= -0.25f ;
	n.y *= -0.25f ;
	n.z *= -0.25f ;
	nlUnitMatrix() ;
	mtx_store( &m ) ;
	m.m[0][0] = n.x ;
	m.m[0][1] = n.y ;
	m.m[0][2] = n.z ;
	m.m[1][0] = a->x - mid.x ;
	m.m[1][1] = a->y - mid.y ;
	m.m[1][2] = a->z - mid.z ;
	mtx_load( &view_mtx ) ;
	nlTranslate( mid.x, mid.y, mid.z ) ;
	mtx_mul( &m ) ;
	nlScale( 1.0f, 0.25f, 1.0f ) ;
	if( w > 1.0f ) scale_set( w ) ;
	obj_put_lit_a( stg_obj[slot][beam_no[no % BEAM_STEP]], alpha ) ;
	nlPopMatrix( 1 ) ;
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
}

static void flame_clear( void )
{
	FLAME *p ;
	Sint32 i ;

	for( p = flame, i = FLAME_MAX ; i > 0 ; i --, p ++ ) {
		p->pos.x = p->pos.y = p->pos.z = 0.0f ;
		p->add = 0.0f ;
		p->alpha = 0.0f ;
		p->no = i - 1 ;
		p->time = 0 ;
	}
	unk_0C270D58 = 0 ;
}

/* keep where the player stands, and the way the view looks: the flames burn by that */
static void flame_mtx_set( void )
{
	Sint16 pl ;
	PL_INFO *p ;
	Sint32 ang ;

	pl = pl_info[0].chr == AYANE ? 0 : 1 ;
	p = &pl_info[pl] ;
	ang = pl == 0 ? view_ang + DEG( 90 ) : view_ang + DEG( 270 ) ;
	nlPushMatrix( NULL ) ;
	nlUnitMatrix() ;
	nlTranslate( p->x, floor_y( p->x, p->z ), p->z ) ;
	mtx_rot_y( ang ) ;
	mtx_store_d( &flame_mtx ) ;
	nlPopMatrix( 1 ) ;
}

/* light a flame that is out */
static void flame_set( VECTOR *pos )
{
	FLAME *p ;
	Sint32 i ;

	for( p = flame, i = FLAME_MAX ; i > 0 ; i --, p ++ ) {
		if( !( 0.0f < p->alpha || 0.0f < p->add ) ) {
			p->alpha = 0.0f ;
			p->add = 0.04f ;
			p->pos.x = pos->x ;
			p->pos.y = pos->y ;
			p->pos.z = pos->z ;
			p->time = 0 ;
			return ;
		}
	}
}

/* the flames come up, burn ninety frames and go out; time picks the frame of their textures */
static void flame_main( Sint32 slot, Sint32 time )
{
	Sint32 **obj ;
	FLAME *p ;
	Sint32 i ;

	obj = stg_obj[slot] ;
	p = flame ;
	for( i = FLAME_MAX ; i > 0 ; i --, p ++ ) {
		if( 0.0f < p->alpha || 0.0f < p->add ) {
			p->time ++ ;
			if( p->time > 90.0f ) p->add = -0.04f ;
			p->alpha += p->add ;
			p->alpha = MIN( p->alpha, 0.8f ) ;
			p->alpha = MAX( p->alpha, 0.0f ) ;
		}
	}
	for( i = 0 ; i < TBL_MAX( flame_tex_no ) ; i ++ ) {
		obj_tex_set( obj[flame_tex_no[i]], flame_tex[i][time & ( FLAME_STEP - 1 )] ) ;
	}
}

static void flame_draw( Sint32 slot )
{
	Sint32 **obj ;
	FLAME *p ;
	Sint32 i ;
	VECTOR v ;
	Float a ;
	Sint32 n ;

	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	obj = stg_obj[slot] ;
	for( p = flame, i = FLAME_MAX ; i > 0 ; i --, p ++ ) {
		if( 0.0f < p->alpha ) {
			mtx_load_d( &flame_mtx ) ;
			vec_calc( &p->pos, &v ) ;
			mtx_load_d( &view_mtx ) ;
			nlTranslate( v.x, v.y, v.z ) ;
			mtx_rot_y( cam_ang_y ) ;
			a = p->alpha + p->alpha * ( nlRandom() * 0.8f - 0.4f ) ;
			a = MIN( a, 1.0f ) ;
			a = MAX( a, 0.0f ) ;
			nlScale( 0.25f, 0.25f, 0.25f ) ;
			obj_put_lit_a( obj[flame_no[p->no]], a ) ;
		}
	}
}
