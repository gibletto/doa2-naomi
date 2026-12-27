/* Stage 24: a round machine among pipes and pillars. Bolts run between the electrodes around it, and
   leap to a fighter who is thrown at it. What stands between the camera and the fighters goes faint. */
#include "types.h"
#include "sega.h"
#include "matrix.h"
#include "gamenow.h"
#include "player.h"
#include "modelobj.h"
#include "model.h"
#include "sound.h"
#include "attract.h"
#include "stg.h"
#include "puff.h"
#include "system.h"
#include "camera.h"
#include "line.h"
#include "plwork.h"
#include "stgnow.h"
#include "strip.h"
#include "motion.h"
#include "replay.h"
#include "pllook.h"
#include "angle.h"

#define DRAW_MAX		21
#define NO_SHADOW_MAX	63
#define SIDE_MAX		21
#define TURN_MAX		6
#define WALL_MAX		4
#define LAMP_MAX		2
#define DOOR_MAX		9
#define BOLT_NO_MAX		4
#define POLE_MAX		6
#define OIL_MAX			20
#define BOLT_MAX		16
#define FLASH_MAX		1
#define ARC_MAX			8
#define ARC_POLE		4			/* bolts from each of the two nearest electrodes */
#define FALL_STOP		0x7FFF

/* the machine: a ring, its middle here, and the rings the bolts run on */
#define RING_X			-5.192f
#define RING_Y			2.023f
#define RING_Z			14.98f
#define RING_R			2.065f
#define RING_IN			0.4f

typedef struct NAMED {
	Sint32	no;
	char	*name;
} NAMED;

/* drawn unless the camera looks from between two angles */
typedef struct SIDE {
	Sint32	no;				/* 0x0 */
	Sint32	from, to;		/* 0x4 */
} SIDE;

/* the models of the stage's file that are drawn by name */
enum {
	OBJ_OIL = 23,
	OBJ_OIL_TEX,				/* what holds its textures */
	OBJ_LIGHT = 57,				/* the light in the gaps between the pipes */
	OBJ_GLOW = 101,				/* at the ends of a bolt */
	OBJ_FLASH = 106,
	OBJ_BOLT1,
	OBJ_BOLT2,
	OBJ_BOLT3,
	OBJ_BOLT4
} ;

/* a thing with a model for the way it is seen: from the left, ahead and the right */
typedef struct TURN {
	NAMED	m[3];			/* 0x00 */
	Float	x, z;			/* 0x18 */
	Sint32	from, to;		/* 0x20: not drawn between these */
} TURN;

/* what goes faint before the fighters */
typedef struct WALL {
	NAMED	m;				/* 0x00 */
	NAMED	faint;			/* 0x08 */
	TURN	*turn;			/* 0x10 */
	VECTOR	pos;			/* 0x14 */
} WALL;

typedef struct LAMP {
	VECTOR	a, b;			/* 0x00 */
	VECTOR	pos;			/* 0x18: between them */
	VECTOR	n;				/* 0x24 */
	Sint32	no;				/* 0x30 */
} LAMP;

/* a gap the fog of light comes through */
typedef struct DOOR {
	VECTOR	a, b;
} DOOR;

/* a bolt from one electrode to the next. The angles are around the ring's own thickness. */
typedef struct BOLT {
	Sint8	a, b;			/* 0x0: the electrodes */
	Sint8	time;			/* 0x2: below 0, none */
	Sint8	no;				/* 0x3 */
	Sint16	ang_a, ang_b;	/* 0x4 */
	Sint16	add_a, add_b;	/* 0x8 */
	Sint16	mid_a, mid_b;	/* 0xC: a third and two thirds of the way */
} BOLT;

typedef struct FLASH {
	Float	*pos;			/* 0x0 */
	Sint32	time;			/* 0x4: below 0, none */
} FLASH;

/* a bolt from an electrode to a fighter's bone */
typedef struct ARC {
	Float	*pos;			/* 0x00 */
	Sint16	a, b;			/* 0x04 */
	Sint16	ang_a, ang_b;	/* 0x08 */
	Sint16	mid_a, mid_b;	/* 0x0C */
	Sint8	time;			/* 0x10: below 0, none */
	Sint8	no;				/* 0x11 */
} ARC;

/* a piece of a bolt */
typedef struct BOLT_LINE {
	VECTOR	a, b;			/* 0x00 */
	Sint16	no;				/* 0x18 */
	Sint16	slot;			/* 0x1A */
	Float	alpha;			/* 0x1C */
} BOLT_LINE;

static Uint32 oil_tex[OIL_MAX] ;
static Sint32 fall_time ;				/* frames since frame_over was last set; FALL_STOP until it is. Over 120, the fighters make puffs */
static BOLT bolt[BOLT_MAX] ;
static FLASH flash[FLASH_MAX] ;
static ARC arc[ARC_MAX] ;

static NAMED draw_tbl[DRAW_MAX] = {
	{ 14, "bl_flr_a_1" },
	{ 15, "bl_flr_b" },
	{ 16, "bl_flr_c" },
	{ 17, "bl_flr_c1" },
	{ 18, "bl_flr_c2" },
	{ 19, "bl_flr_d" },
	{ 20, "bl_flr_e" },
	{ 21, "bl_flr_f" },
	{ 22, "bl_flr_g" },
	{ 27, "bl_pil_a_d" },
	{ 30, "bl_pil_b_d" },
	{ 33, "bl_pil_c_d" },
	{ 36, "bl_pils_cl" },
	{ 48, "bl_pipe_e" },
	{ 67, "bl_wl_e" },
	{ 23, "bl_oil" },
	{ 68, "bl_wl_e_l" },
	{ 56, "bl_weq" },
	{ 69, "bl_wl_f" },
	{ 65, "bl_wl_c_l" },
	{ 25, "bl_out" },
} ;

static Sint32 no_shadow_no[NO_SHADOW_MAX] = {
	 1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, 23, 24, 26, 27, 28, 29, 30, 31, 32,
	33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 50, 54, 55, 56, 58,
	59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 25, 49, 51, 52, 53,  0, 13,
} ;

static SIDE side_tbl[SIDE_MAX] = {
	{ 64, DEG( 265 ), DEG( 395 ) },
	{ 61, DEG( 350 ), DEG( 490 ) },
	{ 62, DEG( 350 ), DEG( 490 ) },
	{ 58, DEG( 50 ), DEG( 190 ) },
	{ 59, DEG( 50 ), DEG( 190 ) },
	{ 37, DEG( 100 ), DEG( 245 ) },
	{ 47, DEG( 200 ), DEG( 280 ) },
	{ 71, DEG( 200 ), DEG( 340 ) },
	{ 70, DEG( 200 ), DEG( 340 ) },
	{ 72, DEG( 200 ), DEG( 340 ) },
	{ 50, DEG( 200 ), DEG( 340 ) },
	{ 49, DEG( 200 ), DEG( 340 ) },
	{ 51, DEG( 200 ), DEG( 340 ) },
	{ 52, DEG( 200 ), DEG( 340 ) },
	{ 53, DEG( 200 ), DEG( 340 ) },
	{ 35, DEG( 200 ), DEG( 340 ) },
	{ 13, DEG( 290 ), DEG( 430 ) },
	{ 0, DEG( 290 ), DEG( 430 ) },
	{ 54, DEG( 290 ), DEG( 430 ) },
	{ 55, DEG( 290 ), DEG( 430 ) },
	{ 66, DEG( 290 ), DEG( 430 ) },
} ;

static TURN turn_tbl[TURN_MAX] = {
	{ { { 1, "bl_cta_1" }, { 2, "bl_cta_2" }, { 3, "bl_cta_3" } }, -5.25f, 14.8f, DEG( 360 ), 0x0 },
	{ { { 4, "bl_ctb_1" }, { 5, "bl_ctb_2" }, { 6, "bl_ctb_3" } }, -5.25f, 14.8f, DEG( 360 ), 0x0 },
	{ { { 7, "bl_ctc_1" }, { 8, "bl_ctc_2" }, { 9, "bl_ctc_3" } }, -5.25f, 14.8f, DEG( 360 ), 0x0 },
	{ { { 38, "bl_pipe_a_1" }, { 39, "bl_pipe_a_2" }, { 40, "bl_pipe_a_3" } }, -1.7f, 13.8f, DEG( 100 ), DEG( 245 ) },
	{ { { 41, "bl_pipe_b_1" }, { 42, "bl_pipe_b_2" }, { 43, "bl_pipe_b_3" } }, -8.62f, 16.57f, DEG( 100 ), DEG( 245 ) },
	{ { { 44, "bl_pipe_c_1" }, { 45, "bl_pipe_c_2" }, { 46, "bl_pipe_c_3" } }, -3.5f, 13.85f, DEG( 130 ), DEG( 220 ) },
} ;

static TURN ring_turn = { { { 10, "bl_drg_1" }, { 11, "bl_drg_2" }, { 12, "bl_drg_3" } }, -5.25f, 14.8f, 0x0, 0x0 } ;

static WALL wall_tbl[WALL_MAX] = {
	{ { 26, "bl_pil_a" }, { 28, "bl_pil_a_s" }, NULL, { -7.47f, 1.0f, 0.81f } },
	{ { 29, "bl_pil_b" }, { 31, "bl_pil_b_s" }, NULL, { -9.47f, 1.0f, 4.27f } },
	{ { 32, "bl_pil_c" }, { 34, "bl_pil_c_s" }, NULL, { -11.47f, 1.0f, 7.74f } },
	{ { 10, "bl_drg_1" }, { 10, "bl_drg_1" }, &ring_turn, { -5.25f, 1.0f, 14.8f } },
} ;

static Sint32 oil_cnt = 0 ;

static LAMP lamp_tbl[LAMP_MAX] = {
	{ { -16.0f, 0.0f, 7.325f }, { -10.35f, 0.0f, 17.0f }, { -13.175f, 0.0f, 12.1625f }, { 4.8375f, 0.0f, -2.825001f }, 60 },
	{ { -8.3f, 0.0f, -6.0f }, { -16.0f, 0.0f, 7.325f }, { -12.15f, 0.0f, 0.66249991f }, { 6.6625f, 0.0f, 3.8500004f }, 63 },
} ;

static DOOR door_tbl[DOOR_MAX] = {
	{ { -11.0f, 1.0f, -1.43f }, { -6.0f, 1.0f, -0.44f } },
	{ { -12.0f, 1.0f, 0.28f }, { -7.0f, 1.0f, 1.18f } },
	{ { -13.0f, 1.0f, 2.0f }, { -8.0f, 1.0f, 2.9f } },
	{ { -14.0f, 1.0f, 3.8f }, { -9.0f, 1.0f, 4.7f } },
	{ { -15.0f, 1.0f, 5.5f }, { -10.0f, 1.0f, 6.4f } },
	{ { -15.1f, 1.0f, 9.0f }, { -8.1f, 1.0f, 9.9f } },
	{ { -14.1f, 1.0f, 10.8f }, { -9.1f, 1.0f, 11.699999f } },
	{ { -13.1f, 1.0f, 12.5f }, { -8.1f, 1.0f, 13.4f } },
	{ { -12.1f, 1.0f, 14.2f }, { -7.0999995f, 1.0f, 15.1f } },
} ;

/* the electrodes around the ring: their angles and places */
static Sint32 pole_ang[POLE_MAX] = {
	0x1A4F, 0x2FA4, 0x45B0, 0x5B05, 0x705B, 0x85B0,
} ;

static VECTOR pole_pos[POLE_MAX] = {
	{ -3.5723f, 2.02f, 13.726f },
	{ -4.42f, 2.02f, 13.055f },
	{ -5.5f, 2.02f, 12.95f },
	{ -6.46f, 2.02f, 13.37f },
	{ -7.11f, 2.02f, 14.22f },
	{ -7.246f, 2.02f, 15.2805f },
} ;

static Sint16 bolt_no[BOLT_NO_MAX] = { OBJ_BOLT1, OBJ_BOLT2, OBJ_BOLT3, OBJ_BOLT4 } ;

/* a fighter's bones but the waist: arc_set picks one of 14 by its number instead. Nothing reads it, and that it is this
   stage's is a guess */
static Uint8 bolt_bone[] = {
	BONE_CHEST, BONE_HEAD, BONE_FOOT, BONE_FOREARM, BONE_HAND, BONE_THIGH, BONE_SHIN, BONE_ARM,
	BONE_FOOT2, BONE_FOREARM2, BONE_HAND2, BONE_THIGH2, BONE_SHIN2, BONE_ARM2,
} ;

static Sint32 side_draw( Sint32 slot ) ;
static Sint32 turn_draw( Sint32 slot ) ;
static Sint32 wall_draw( Sint32 slot ) ;
static Sint32 lamp_draw( Sint32 slot ) ;
static Sint32 bolt_init( Sint32 slot ) ;
static Sint32 bolt_main( Sint32 slot ) ;
static Sint32 bolt_set( void ) ;
static void bolt_put( VECTOR *a, VECTOR *b, void *arg ) ;
static void bolt_line( BOLT_LINE *l ) ;
static Sint32 flash_main( Sint32 slot ) ;
static Sint32 arc_main( Sint32 slot ) ;
static Sint32 arc_set( void ) ;
static Sint32 obj_tex_get( Sint32 *obj, Uint32 *tbl, Sint32 max ) ;
static Sint32 obj_tex_set( Sint32 *obj, Uint32 adr ) ;

#define ABS( x )	( ( x ) < 0 ? -( x ) : ( x ) )

#pragma inline( arc_clear )
static Sint32 arc_clear( void )
{
	ARC *p ;
	Sint32 i ;

	for( p = arc, i = ARC_MAX ; i > 0 ; i --, p ++ ) p->time = -1 ;
	return 1 ;
}

#pragma inline( flash_init )
static Sint32 flash_init( Sint32 slot )
{
	FLASH *p ;
	Sint32 *obj ;
	Sint32 i ;

	for( p = flash, i = FLASH_MAX ; i > 0 ; i --, p ++ ) p->time = -1 ;
	obj = stg_obj[slot][OBJ_FLASH] ;
	obj_fog_set( obj, 0 ) ;
	return 1 ;
}

#pragma inline( flash_set )
static Sint32 flash_set( Float *pos )
{
	FLASH *p ;
	Sint32 i ;

	p = flash ;
	for( i = FLASH_MAX ; i > 0 ; i --, p ++ ) {
		if( p->time < 0 ) break ;
	}
	if( i == 0 ) return 0 ;
	p->time = 30 ;
	p->pos = pos ;
	return 1 ;
}

void stg24_init( Sint32 slot )
{
	Sint32 **obj ;
	Sint32 *p, *o ;
	Sint32 i ;

	obj = stg_obj[slot] ;
	STG_LIGHT_INIT( 0.7f, 0x1600, 0xB840, 1.0f, 1.0f, 1.0f ) ;
	obj_tex_get( obj[OBJ_OIL_TEX], oil_tex, OIL_MAX ) ;
	for( p = no_shadow_no, i = NO_SHADOW_MAX ; i > 0 ; i --, p ++ ) {
		o = obj[*p] ;
		obj_shadow_set( o, 0 ) ;
	}
	bolt_init( slot ) ;
	arc_clear() ;
	flash_init( slot ) ;
	puff_init( 0 ) ;
	fall_time = FALL_STOP ;
	obj_blend_set( obj[OBJ_BOLT1], BLEND_SRC_ALPHA, BLEND_ONE ) ;
	obj_blend_set( obj[OBJ_BOLT2], BLEND_SRC_ALPHA, BLEND_ONE ) ;
	obj_blend_set( obj[OBJ_BOLT3], BLEND_SRC_ALPHA, BLEND_ONE ) ;
	obj_blend_set( obj[OBJ_BOLT4], BLEND_SRC_ALPHA, BLEND_ONE ) ;
}

#pragma inline( bolt_clear )
static Sint32 bolt_clear( void )
{
	BOLT *p ;
	Sint32 i ;

	for( p = bolt, i = BOLT_MAX ; i > 0 ; i --, p ++ ) p->time = -1 ;
	return 1 ;
}

/* the oil on the floor, an animation */
#pragma inline( oil_main )
static Sint32 oil_main( Sint32 slot )
{
	Sint32 **obj ;

	obj = stg_obj[slot] ;
	obj_tex_set( obj[OBJ_OIL], ( oil_tex + 1 )[( oil_cnt / 4 ) % ( OIL_MAX - 1 )] ) ;
	if( game_hold == 0 ) oil_cnt ++ ;
	return 1 ;
}

void stg24_main( Sint32 slot )
{
	void ( *func )( Sint32 *obj ) ;
	Sint32 **obj ;
	Sint32 *o ;
	NAMED *p ;
	Sint32 i ;

	stg_light_put() ;
	mtx_load_d( &view_mtx ) ;
	mtx_move_y( 1.0f ) ;
	nlObjPutSetVtxColorMode( 0 ) ;
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	func = obj_put_lit ;
	p = draw_tbl ;
	obj = stg_obj[slot] ;
	for( i = DRAW_MAX ; i > 0 ; i --, p ++ ) {
		o = obj[p->no] ;
		if( !nlObjPutCheckSideCulling( o ) ) continue ;
		( *func )( o ) ;
		func = obj_put ;
	}
	side_draw( slot ) ;
	turn_draw( slot ) ;
	wall_draw( slot ) ;
	lamp_draw( slot ) ;
	oil_main( slot ) ;
	if( fight_stat == FS_REPLAY && replay_back ) {
		bolt_clear() ;
		arc_clear() ;
		flash_init( slot ) ;
	}
	bolt_set() ;
	arc_set() ;
	bolt_main( slot ) ;
	arc_main( slot ) ;
	flash_main( slot ) ;
	if( frame_over ) {
		puff_clear() ;
		fall_time = 0 ;
	}
	if( game_hold == 0 && fight_stat_old == fight_stat && fall_time > 120 ) puff_pl_set() ;
	if( game_hold == 0 ) {
		for( i = 0 ; i < nl_vwait_count ; i ++ ) puff_move() ;
	}
	if( fall_time < FALL_STOP ) fall_time ++ ;
}

/* the parts of side_tbl but those between the camera's two angles for each; in a scene, all */
static Sint32 side_draw( Sint32 slot )
{
	void ( *func )( Sint32 *obj ) ;
	Sint32 **obj ;
	Sint32 *o ;
	SIDE *p ;
	Sint32 i, ang ;

	mtx_load_d( &view_mtx ) ;
	mtx_move_y( 1.0f ) ;
	ang = cam_ang_y + 0x8000 ;
	ang &= 0xFFFF ;
	obj = stg_obj[slot] ;
	for( func = obj_put_lit, p = side_tbl, i = SIDE_MAX ; i > 0 ; i --, p ++ ) {
		if( !conte_on ) {
			if( p->to < 0x10000 ) {
				if( ang > p->from && ang < p->to ) continue ;
			}
			else {
				if( ang < ( p->to & 0xFFFF ) || ang > p->from ) continue ;
			}
		}
		o = obj[p->no] ;
		if( !nlObjPutCheckSideCulling( o ) ) continue ;
		( *func )( o ) ;
		func = obj_put ;
	}
	return 1 ;
}

/* the parts of turn_tbl, each by the model for the side the camera sees it from */
static Sint32 turn_draw( Sint32 slot )
{
	Sint32 **obj ;
	Sint32 *o ;
	TURN *p ;
	NAMED *m ;
	Sint32 i, ang, d ;
	Float x, z ;

	obj = stg_obj[slot] ;
	mtx_load_d( &view_mtx ) ;
	mtx_move_y( 1.0f ) ;
	ang = cam_ang_y + 0x8000 ;
	ang &= 0xFFFF ;
	for( p = turn_tbl, i = TURN_MAX ; i > 0 ; i --, p ++ ) {
		o = obj[p->m[1].no] ;
		if( !nlObjPutCheckSideCulling( o ) ) continue ;
		if( ang > p->from && ang < p->to ) continue ;
		x = cam_x - p->x ;
		z = cam_z - p->z ;
		d = fatan2( -x, -z ) ;
		ANG_SIGN_SET( d ) ;
		if( ABS( d ) < DEG( 30 ) ) m = &p->m[1] ;
		else if( d > 0 ) m = &p->m[2] ;
		else m = &p->m[0] ;
		obj_put_lit( obj[m->no] ) ;
	}
	return 1 ;
}

/* the parts of wall_tbl, faint where one hides a fighter from the camera */
static Sint32 wall_draw( Sint32 slot )
{
	Float view_z[PL_MAX] ;
	VECTOR chest[PL_MAX] ;
	VECTOR cam, v, up ;
	Sint32 **obj ;
	Sint32 *o ;
	WALL *p ;
	VECTOR *pos ;
	Float x, z, alpha, d1, rate, rate2, len ;
	Uint32 i ;
	Sint32 j, ang ;

	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	obj = stg_obj[slot] ;
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	nlPushMatrix( NULL ) ;
	mtx_load_d( &view_mtx ) ;
	mtx_move_y( 1.0f ) ;
	for( j = 0 ; j < PL_MAX ; j ++ ) {
		vec_calc( PL_PLACE( j ), &v ) ;
		view_z[j] = v.z ;
	}
	for( j = 0 ; j < PL_MAX ; j ++ ) {
		chest[j].x = bone_pos[j][BONE_CHEST][VEC_X] - cam_x ;
		chest[j].y = bone_pos[j][BONE_CHEST][VEC_Y] - cam_y ;
		chest[j].z = bone_pos[j][BONE_CHEST][VEC_Z] - cam_z ;
	}
	cam.x = cam_x ;
	cam.y = cam_y ;
	cam.z = cam_z ;
	up.x = 0.0f ;
	up.y = 1.0f ;
	up.z = 0.0f ;
	for( p = wall_tbl, i = 0 ; i < WALL_MAX ; i ++, p ++ ) {
		o = obj[p->m.no] ;
		if( !nlObjPutCheckSideCulling( o ) ) continue ;
		pos = &p->pos ;
		vec_calc( pos, &v ) ;
		alpha = 1.0f ;
		for( j = 0 ; j < PL_MAX ; j ++ ) {
			if( !pl_info[j].disp ) continue ;
			if( view_z[j] - v.z >= 0.0f ) rate = 1.0f ;
			else {
				if( view_z[j] - v.z <= -0.5f ) {
					rate = line_cross( &up, pos, &chest[j], &cam ) ;
					rate = MIN( rate, 1.0f ) ;
					if( 0.0f > rate ) rate = 1.0f ;
					rate -= 0.5f ;
					rate2 = rate ;
					rate2 = MAX( rate2, 0.0f ) ;
					rate2 *= 2.0f * ( 1.0f - 0.6f ) ;
					rate = rate2 ;
				}
				else {
					rate = line_cross( &up, pos, &chest[j], &cam ) ;
					rate = MIN( rate, 1.0f ) ;
					if( 0.0f > rate ) rate = 1.0f ;
					rate -= 0.5f ;
					rate = MAX( rate, 0.0f ) ;
					rate *= 2.0f ;
					rate2 = ( -view_z[j] + v.z ) * 2.0f ;
					rate = MAX( rate2, rate ) ;
					rate *= ( 1.0f - 0.6f ) ;
				}
				rate += 0.6f ;
			}
			alpha = MIN( alpha, rate ) ;
		}
		len = nlLength( pos, &cam ) ;
		len -= 3.4f ;
		len *= 1.0f / 0.6f ;
		len = MAX( len, 0.0f ) ;
		if( len > 1.0f ) len = 1.0f ;
		if( alpha < 1.0f && alpha > len ) alpha = len ;
		if( p->turn == NULL ) {
			if( alpha < 1.0f ) o = obj[p->faint.no] ;
			else o = obj[p->m.no] ;
		}
		else {
			x = cam_x - p->turn->x ;
			z = cam_z - p->turn->z ;
			ang = fatan2( -x, -z ) ;
			ANG_SIGN_SET( ang ) ;
			if( ABS( ang ) < DEG( 30 ) ) o = obj[p->turn->m[1].no] ;
			else if( ang > 0 ) o = obj[p->turn->m[2].no] ;
			else o = obj[p->turn->m[0].no] ;
		}
		if( alpha >= 1.0f ) obj_put_lit( o ) ;
		else if( alpha >= 0.6f ) obj_put_lit_a( o, 0.6f ) ;
		else if( alpha > 0.0f ) obj_put_lit_a( o, alpha ) ;
	}
	nlObjPutSetVtxColorMode( 0 ) ;
	nlPopMatrix( 1 ) ;
	return 1 ;
}

/* the light in the gaps between the pipes: a fog, as strong as the view goes through one, and the lamps
   behind it as faint */
static Sint32 lamp_draw( Sint32 slot )
{
	VECTOR cam, look, n, dir, v ;
	LAMP *p ;
	DOOR *q ;
	Float *f ;
	Sint32 i ;
	Float max, level, t ;

	cam.x = cam_x ;
	cam.y = 1.0f ;
	cam.z = cam_z ;
	look.x = cam_look_x ;
	look.y = 1.0f ;
	look.z = cam_look_z ;
	dir.x = look.x - cam.x ;
	dir.y = look.y - cam.y ;
	dir.z = look.z - cam.z ;
	for( q = door_tbl, i = DOOR_MAX, max = 0.0f ; i > 0 ; i --, q ++ ) {
		n.x = q->b.x - q->a.x ;
		n.y = 0.0f ;
		n.z = q->b.z - q->a.z ;
		t = nlInnerProduct( &n, &dir ) ;
		if( t > 0.0f ) continue ;
		t = line_pos( &n, &q->a, &cam ) ;
		if( t > 1.0f ) t = 1.0f ;
		t = MAX( t, 0.0f ) ;
		level = ( 1.0f - t ) * 1.0f ;
		t = line_pos( &n, &q->a, &look ) ;
		if( t > 1.0f ) t = 1.0f ;
		t = MAX( t, 0.0f ) ;
		level *= ( 1.0f - t ) * 1.0f ;
		t = nlLength( &cam, &q->a ) ;
		if( t > 9.0f ) t = 9.0f ;
		if( 6.0f > t ) t = 6.0f ;
		t = 1.0f - ( t - 6.0f ) * ( 1.0f / 3.0f ) ;
		t = MIN( t, level ) ;
		max = MAX( max, t ) ;
	}
	max = max * 0.4f ;
	fog_color = 0xFFFFFF ;
	for( f = fog_table, i = 0 ; i < FOG_TBL_MAX ; i ++, f ++ ) *f = max ;
	fog_density = 100.0f ;
	mtx_load_d( &view_mtx ) ;
	mtx_move_y( 1.0f ) ;
	if( max > 0.0f ) obj_put_lit( stg_obj[slot][OBJ_LIGHT] ) ;
	if( max > 0.0f ) {
		for( p = lamp_tbl, i = LAMP_MAX ; i > 0 ; i --, p ++ ) {
			v.x = cam_x - p->pos.x ;
			v.z = cam_z - p->pos.z ;
			t = nlInnerProduct( &v, &p->n ) ;
			if( t > 0.0f ) obj_put_lit_a( stg_obj[slot][p->no], 1.0f - max * 2.5f ) ;
		}
	}
	else {
		for( p = lamp_tbl, i = LAMP_MAX ; i > 0 ; i --, p ++ ) {
			v.x = cam_x - p->pos.x ;
			v.z = cam_z - p->pos.z ;
			t = nlInnerProduct( &v, &p->n ) ;
			if( t > 0.0f ) obj_put_lit( stg_obj[slot][p->no] ) ;
		}
	}
	return 1 ;
}

/* draw a texture's u in towards its middle, over the whole object */
#pragma inline( obj_tex_shrink )
static void obj_tex_shrink( Sint32 *obj )
{
	STG_FLAG_F *q ;
	Sint32 n, k ;

	obj_fog_set( obj, 0 ) ;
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
				q = VTX_WORD( obj, VTX_U ) ;
				q->f = ( q->f - 0.5f ) * 0.9f + 0.5f ;
				obj += VTX_SIZE ;
			}
			else obj += VTX_REF ;
		}
	}
}

/* clear the bolts, and draw their texture in from its two sides */
static Sint32 bolt_init( Sint32 slot )
{
	Sint32 i ;
	Sint32 *obj ;
	Sint16 *p ;
	BOLT *b ;

	for( b = bolt, i = BOLT_MAX ; i > 0 ; i --, b ++ ) b->time = -1 ;
	for( p = bolt_no, i = BOLT_NO_MAX ; i > 0 ; i --, p ++ ) {
		obj = stg_obj[slot][*p] ;
		obj_tex_shrink( obj ) ;
	}
	return 1 ;
}

/* a point on the ring: a around its thickness, r from its middle, and b along it. Uses v. */
#define RING_POS( p, a, b, r ) \
	v.x = fsca_cos( a ) * ( r ) + RING_R ; \
	v.y = fsca_sin( a ) * ( r ) ; \
	v.z = -v.x + 0.0f ; \
	( p ).x = v.x * fsca_cos( b ) + RING_X ; \
	( p ).y = v.y + RING_Y ; \
	( p ).z = v.z * fsca_sin( b ) + RING_Z

/* the glow at a bolt's end, a little to the camera's side of it. Uses v and s. */
#define GLOW_PUT( p, t ) \
	mtx_load_d( &view_mtx ) ; \
	v.x = cam_x - ( p ).x ; \
	v.y = cam_y - ( p ).y ; \
	v.z = cam_z - ( p ).z ; \
	nlScaleUnitVector( &v, &v, 0.1f ) ; \
	nlTranslate( ( p ).x + v.x, ( p ).y + v.y, ( p ).z + v.z ) ; \
	mtx_rot_y( cam_ang_y ) ; \
	s = ( ( t ) & 1 ) ? 1.0f : 0.5f ; \
	nlScale( s, s, s ) ; \
	obj_put_lit_a( obj[OBJ_GLOW], s * line.alpha )

/* move the bolts between the electrodes, and draw each as a curve with a glow at both ends */
static Sint32 bolt_main( Sint32 slot )
{
	CURVE_LINE curve ;
	BOLT_LINE line ;
	VECTOR v ;
	Sint32 **obj ;
	BOLT *p ;
	Sint32 i, a, b, c, d ;
	Float s ;

	line.slot = slot ;
	curve.div = 4 ;
	curve.func = bolt_put ;
	curve.arg = &line ;
	curve.pos.t1 = 0.33f ;
	curve.pos.t2 = 0.67f ;
	obj = stg_obj[slot] ;
	for( p = bolt, i = BOLT_MAX ; i > 0 ; i --, p ++ ) {
		if( p->time < 0 ) continue ;
		p->mid_a = p->ang_b - p->ang_a ;
		p->mid_a = p->ang_a + p->mid_a / 3 ;
		p->mid_b = p->ang_b - p->ang_a ;
		p->mid_b = p->ang_a + p->mid_b * 2 / 3 ;
		if( game_hold ) continue ;
		if( p->time >= 16 ) {
			p->ang_a += p->add_a ;
			p->ang_b += p->add_b ;
			p->mid_a += nlRand() % 1820 - 910 ;
			p->mid_b += nlRand() % 1820 - 910 ;
			if( p->ang_a > 0x4000 && p->add_a > 0 ) p->add_a = -p->add_a ;
			if( p->ang_b > 0x4000 && p->add_b > 0 ) p->add_b = -p->add_b ;
			if( p->ang_a < -0x4000 && p->add_a < 0 ) p->add_a = -p->add_a ;
			if( p->ang_b < -0x4000 && p->add_b < 0 ) p->add_b = -p->add_b ;
			p->no ++ ;
		}
		p->no &= 3 ;
		p->time -- ;
	}
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	nlPushMatrix( NULL ) ;
	for( p = bolt, i = BOLT_MAX ; i > 0 ; i --, p ++ ) {
		if( p->time < 0 ) continue ;
		line.alpha = p->time * ( 1.0f / 16 ) ;
		line.alpha = MIN( line.alpha, 0.95f ) ;
		line.alpha = MAX( line.alpha, 0.0f ) ;
		line.no = p->no ;
		a = pole_ang[p->a] ;
		RING_POS( curve.pos.p0, p->ang_a, a, RING_IN ) ;
		b = pole_ang[p->b] ;
		RING_POS( curve.pos.p3, p->ang_b, b, RING_IN ) ;
		c = a + ( b - a ) / 3 ;
		RING_POS( curve.pos.p1, p->mid_a, c, 0.6f ) ;
		d = a + ( b - a ) * 2 / 3 ;
		RING_POS( curve.pos.p2, p->mid_b, d, 0.6f ) ;
		curve_draw( &curve ) ;
		GLOW_PUT( curve.pos.p0, p->time ) ;
		GLOW_PUT( curve.pos.p3, p->time ) ;
	}
	nlPopMatrix( 1 ) ;
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	return 1 ;
}

/* now and then, a new bolt */
static Sint32 bolt_set( void )
{
	BOLT *p ;
	Sint32 i, state ;

	if( game_hold ) return 0 ;
	if( conte_on ) return 0 ;
	state = game_state ;
	if( state == GS_SELECT ) return 0 ;
	if( state == GS_ATTRACT && attract_scene == SCENE_VIEW ) return 0 ;
	if( nlRand() & 31 ) return 0 ;
	for( p = bolt, i = BOLT_MAX ; i > 0 ; i --, p ++ ) {
		if( p->time < 0 ) break ;
	}
	if( i == 0 ) return 0 ;
	p->time = 60 ;
	p->no = nlRand() & 3 ;
	p->a = ( Uint32 )nlRand() % ( POLE_MAX - 1 ) ;
	p->b = p->a + 1 ;
	p->ang_a = nlRand() % 0x8000 ;
	p->ang_a -= 0x4000 ;
	p->ang_b = nlRand() % 0x8000 ;
	p->ang_b -= 0x4000 ;
	p->add_a = nlRand() % 728 ;
	p->add_a -= 364 ;
	p->add_b = nlRand() % 728 ;
	p->add_b -= 364 ;
	return 1 ;
}

/* a piece of a curve, from a to b */
static void bolt_put( VECTOR *a, VECTOR *b, void *arg )
{
	BOLT_LINE *l ;

	l = arg ;
	l->a.x = a->x ;
	l->a.y = a->y ;
	l->a.z = a->z ;
	l->b.x = b->x ;
	l->b.y = b->y ;
	l->b.z = b->z ;
	bolt_line( l ) ;
	return ;
}

/* a model stretched from a to b, turned to the camera. Its length is scaled by 1.67 besides; the clipper is given
   a scale a little over all of them */
static void bolt_line( BOLT_LINE *l )
{
	MATRIX m ;
	VECTOR mid, dir, v, n, u ;
	Float len, scale ;

	if( l->a.x == l->b.x && l->a.y == l->b.y && l->a.z == l->b.z ) return ;
	len = nlLength( &l->a, &l->b ) ;
	scale = len * 1.68f ;
	len *= 0.5f ;
	nlPushMatrix( NULL ) ;
	mid.x = ( l->a.x + l->b.x ) * 0.5f ;
	mid.y = ( l->a.y + l->b.y ) * 0.5f ;
	mid.z = ( l->a.z + l->b.z ) * 0.5f ;
	dir.x = l->b.x - l->a.x ;
	dir.y = l->b.y - l->a.y ;
	dir.z = l->b.z - l->a.z ;
	v.x = cam_x - l->a.x ;
	v.y = cam_y - l->a.y ;
	v.z = cam_z - l->a.z ;
	nlOuterProduct( &dir, &v, &n ) ;
	nlVoidUnitVector( &n ) ;
	nlOuterProduct( &n, &dir, &u ) ;
	nlVoidUnitVector( &u ) ;
	nlUnitMatrix() ;
	mtx_store( &m ) ;
	m.m[0][0] = l->a.x - mid.x ;
	m.m[0][1] = l->a.y - mid.y ;
	m.m[0][2] = l->a.z - mid.z ;
	m.m[1][0] = n.x ;
	m.m[1][1] = n.y ;
	m.m[1][2] = n.z ;
	m.m[2][0] = u.x ;
	m.m[2][1] = u.y ;
	m.m[2][2] = u.z ;
	mtx_load_d( &view_mtx ) ;
	nlTranslate( mid.x, mid.y, mid.z ) ;
	mtx_mul( &m ) ;
	nlScale( 1.67f, len, len ) ;
	if( scale > 1.0f ) scale_set( scale ) ;
	obj_put_lit_a( stg_obj[l->slot][bolt_no[l->no % BOLT_NO_MAX]], l->alpha ) ;
	nlPopMatrix( 1 ) ;
}

/* the flash on a fighter who is hit */
static Sint32 flash_main( Sint32 slot )
{
	VECTOR v ;
	Sint32 *obj ;
	FLASH *p ;
	Sint32 i, on ;
	Float a, s ;

	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	obj = stg_obj[slot][OBJ_FLASH] ;
	nlPushMatrix( NULL ) ;
	on = 0 ;
	for( p = flash, i = FLASH_MAX ; i > 0 ; i --, p ++ ) {
		if( p->time < 0 ) continue ;
		a = MIN( p->time * 0.125f, 0.95f ) ;
		a = MAX( a, 0.0f ) ;
		s = nlRandom() ;
		s *= 0.5f ;
		s += 0.5f ;
		a *= s ;
		mtx_load_d( &view_mtx ) ;
		v.x = cam_x - p->pos[0] ;
		v.y = cam_y - p->pos[1] ;
		v.z = cam_z - p->pos[2] ;
		v.x *= 0.5f ;
		v.y *= 0.5f ;
		v.z *= 0.5f ;
		nlTranslate( p->pos[0] + v.x, p->pos[1] + v.y, p->pos[2] + v.z ) ;
		mtx_rot_y( cam_ang_y ) ;
		s = a * 2.0f ;
		nlScale( s, s, a ) ;
		scale_set( s ) ;
		obj_put_lit_a( obj, a ) ;
		if( game_hold == 0 ) p->time -- ;
		if( p->time > 2 ) on = 1 ;
	}
	if( on ) stg_burst = STG_BURST_ON ;
	nlPopMatrix( 1 ) ;
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	return 1 ;
}

/* the same for the bolts that leap to a fighter */
static Sint32 arc_main( Sint32 slot )
{
	CURVE_LINE curve ;
	BOLT_LINE line ;
	VECTOR v ;
	Sint32 **obj ;
	ARC *p ;
	Sint32 i, a, b, c ;
	Float s ;

	line.slot = slot ;
	curve.div = 5 ;
	curve.func = bolt_put ;
	curve.arg = &line ;
	curve.pos.t1 = 0.33f ;
	curve.pos.t2 = 0.67f ;
	obj = stg_obj[slot] ;
	for( p = arc, i = ARC_MAX ; i > 0 ; i --, p ++ ) {
		if( p->time < 0 ) continue ;
		p->mid_a = p->ang_b - p->ang_a ;
		p->mid_a = p->ang_a + p->mid_a / 3 ;
		p->mid_b = p->ang_b - p->ang_a ;
		p->mid_b = p->ang_a + p->mid_b * 2 / 3 ;
		if( game_hold ) continue ;
		if( p->time >= 16 ) {
			p->mid_a += nlRand() % 3640 - 1820 ;
			p->mid_b += nlRand() % 3640 - 1820 ;
			p->no ++ ;
		}
		p->no &= 3 ;
		p->time -- ;
	}
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	nlPushMatrix( NULL ) ;
	for( p = arc, i = ARC_MAX ; i > 0 ; i --, p ++ ) {
		if( p->time < 0 ) continue ;
		line.alpha = p->time * ( 1.0f / 16 ) ;
		line.alpha = MIN( line.alpha, 0.95f ) ;
		line.alpha = MAX( line.alpha, 0.0f ) ;
		line.no = p->no ;
		a = p->a ;
		RING_POS( curve.pos.p0, p->ang_a, a, RING_IN ) ;
		b = p->b ;
		curve.pos.p3.x = p->pos[0] ;
		curve.pos.p3.y = p->pos[1] ;
		curve.pos.p3.z = p->pos[2] ;
		c = b - a ;
		ANG_SIGN_SET( c ) ;
		b = a + c / 3 ;
		RING_POS( curve.pos.p1, p->mid_a, b, 1.2f ) ;
		b = a + c * 2 / 3 ;
		RING_POS( curve.pos.p2, p->mid_b, b, 1.2f ) ;
		curve_draw( &curve ) ;
		GLOW_PUT( curve.pos.p0, p->time ) ;
		GLOW_PUT( curve.pos.p3, p->time ) ;
	}
	nlPopMatrix( 1 ) ;
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	return 1 ;
}

/* a fighter is thrown at the machine: bolts to the fighter's bones from the two nearest electrodes, or
   the second and third when the nearest is within 10 degrees of the fighter's angle about the ring */
static Sint32 arc_set( void )
{
	VECTOR v, u ;
	Sint32 diff[POLE_MAX] ;
	Sint16 no[POLE_MAX] ;
	Sint32 hit[PL_MAX] ;
	Sint32 *pole, *dist ;
	Sint16 *near ;
	Sint16 top, swap ;
	PL_INFO *w ;
	Float *pos ;
	ARC *p ;
	Sint32 i, j, ang, pl, state ;
	Sint32 m, n ;
	Float len ;

	if( game_hold ) return 0 ;
	if( conte_on ) return 0 ;
	state = game_state ;
	if( state == GS_SELECT ) return 0 ;
	if( state == GS_ATTRACT && attract_scene == SCENE_VIEW ) return 0 ;
	hit[0] = pl_info[0].wall_touch == WT_BREAK || pl_info[0].slam == SLAM_WALL ;
	hit[1] = pl_info[1].wall_touch == WT_BREAK || pl_info[1].slam == SLAM_WALL ;
	if( !hit[0] && !hit[1] ) return 0 ;
	w = hit[0] ? &pl_info[0] : &pl_info[1] ;
	pl = hit[0] ? 0 : 1 ;
	flash_set( bone_pos[pl][BONE_CHEST] ) ;
	snd_se( SE_BREAK ) ;
	v.x = w->x ;
	v.y = w->y ;
	v.z = w->z ;
	v.x -= RING_X ;
	v.z -= RING_Z ;
	ang = fatan2( -v.z + 0.0f, v.x ) ;
	pole = pole_ang ;
	dist = diff ;
	near = no ;
	for( i = POLE_MAX ; i > 0 ; pole ++, dist ++, near ++, i -- ) {
		*dist = *pole - ang ;
		*dist = ABS( *dist ) ;
		*near = POLE_MAX - i ;
	}
	for( m = 0 ; m < TBL_MAX( no ) ; m ++ ) {
		for( n = m + 1 ; n < TBL_MAX( no ) ; n ++ ) {
			if( diff[no[m]] > diff[no[n]] ) {
				swap = no[m] ;
				no[m] = no[n] ;
				no[n] = swap ;
			}
		}
	}
	top = diff[no[0]] < DEG( 10 ) ? 1 : 0 ;
	for( i = 0 ; i < 2 ; i ++ ) {
		for( j = 0 ; j < ARC_POLE ; j ++ ) {
			p = &arc[i * ARC_POLE | j] ;
			p->a = pole_ang[no[top + i]] ;
			n = ( Uint32 )nlRand() % 14 ;
			p->pos = pos = bone_pos[pl][n] ;
			v.x = bone_pos[pl][n][VEC_X] ;
			v.y = pos[VEC_Y] ;
			v.z = pos[VEC_Z] ;
			v.x -= RING_X ;
			v.z -= RING_Z ;
			p->b = fatan2( -v.z + 0.0f, v.x ) ;
			v.x = pos[VEC_X] ;
			v.z = pos[VEC_Z] ;
			v.x -= pole_pos[no[top + i]].x ;
			v.y -= pole_pos[no[top + i]].y ;
			v.z -= pole_pos[no[top + i]].z ;
			u.x = v.x ;
			u.y = 0.0f ;
			u.z = v.z ;
			len = nlScalor( &u ) ;
			p->ang_b = fatan2( v.y, len ) ;
			p->no = nlRand() & 3 ;
			p->ang_a = nlRand() % 0x4000 - 0x2000 ;
			p->ang_a += ( j & 1 ) ? 0x2000 : 0 ;
			p->time = 40 ;
		}
	}
	return 1 ;
}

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
