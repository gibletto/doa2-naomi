/* Stage 12, the church a fighter falls from to stage 13's: its models are sn2_*. The pillars on the camera's side
   fade out as it passes them. */
#include "types.h"
#include "matrix.h"
#include "sega.h"
#include "gamenow.h"
#include "modelobj.h"
#include "stg.h"
#include "puff.h"
#include "system.h"
#include "camera.h"
#include "stgnow.h"
#include "line.h"

#define DRAW_NUM		38
#define DRAW_SHADOW		36		/* two shadows, not drawn before a game */
#define SIDE_NUM		31
#define NO_SHADOW_NUM	78
#define PILLAR_NUM		4

typedef struct STG12_PILLAR {
	VECTOR	pos;		/* 0x0 */
	Sint16	no;			/* 0xC: its model */
} STG12_PILLAR;

static STG_LIGHT stg12_light[] = {
	{ 0.3f, 0x6800, 0x17200, 1.0f, 1.0f, 0.85f },
	{ 0.65f, 0x6C00, 0x15000, 1.0f, 1.0f, 0.85f },
	{ 0.7f, -0x4400, 0x18200, 1.0f, 1.0f, 0.85f },
	{ 0.7f, -0x4400, 0x10200, 1.0f, 1.0f, 0.85f },
} ;

/* the ground, the sky and the walls */
static STG_DRAW stg12_draw[] = {
	{ 40, 0, NULL, "sn2_rg00", 1 },
	{ 41, 0, NULL, "sn2_rg01", 1 },
	{ 42, 2, NULL, "sn2_rg02", 1 },
	{ 43, 2, NULL, "sn2_rg03", 1 },
	{ 44, 1, NULL, "sn2_rg04", 1 },
	{ 45, 1, NULL, "sn2_rg05", 1 },
	{ 46, 3, NULL, "sn2_rg06", 1 },
	{ 47, 3, NULL, "sn2_rg07", 1 },
	{ 48, 0, NULL, "sn2_rg08", 1 },
	{ 53, 0, NULL, "sn2_sky1", 1 },
	{ 54, 0, NULL, "sn2_sky2", 1 },
	{ 55, 0, NULL, "sn2_sky3", 1 },
	{ 56, 0, NULL, "sn2_sky4", 1 },
	{ 33, 0, NULL, "sn2_gr1", 1 },
	{ 34, 0, NULL, "sn2_gr2", 1 },
	{ 35, 0, NULL, "sn2_gr3", 1 },
	{ 36, 0, NULL, "sn2_gr4", 1 },
	{ 37, 0, NULL, "sn2_gr5", 1 },
	{ 83, 2, NULL, "sn2_wall_r01", 1 },
	{ 84, 2, NULL, "sn2_wall_r02", 1 },
	{ 85, 2, NULL, "sn2_wall_r03", 1 },
	{ 86, 2, NULL, "sn2_wall_r04", 1 },
	{ 79, 3, NULL, "sn2_wall_l01", 1 },
	{ 80, 3, NULL, "sn2_wall_l02", 1 },
	{ 81, 3, NULL, "sn2_wall_l03", 1 },
	{ 82, 3, NULL, "sn2_wall_l04", 1 },
	{ 73, 0, NULL, "sn2_wall_a1", 1 },
	{ 75, 0, NULL, "sn2_wall_b1", 1 },
	{ 77, 0, NULL, "sn2_wall_c1", 1 },
	{ 74, 1, NULL, "sn2_wall_a2", 1 },
	{ 76, 1, NULL, "sn2_wall_b2", 1 },
	{ 78, 1, NULL, "sn2_wall_c2", 1 },
	{ 0, 0, NULL, "sn2_arc1", 1 },
	{ 1, 0, NULL, "sn2_arc2", 1 },
	{ 2, 0, NULL, "sn2_arc3", 1 },
	{ 32, 0, NULL, "sn2_cel", 1 },
	{ 50, 0, NULL, "sn2_sdw3", 1 },
	{ 51, 0, NULL, "sn2_sdw5", 1 },
} ;

static STG_PLANE stg12_plane[] = {
	{ { 8.0f, 0.0f, 0.0f }, { -1.0f, 0.0f, 0.0f } },
	{ { -8.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f } },
	{ { 0.0f, 0.0f, 8.0f }, { 0.0f, 0.0f, -1.0f } },
	{ { 0.0f, 0.0f, -8.0f }, { 0.0f, 0.0f, 1.0f } },
	{ { 0.0f, 0.0f, -8.0f }, { 0.0f, 0.0f, 1.0f } },
	{ { -6.5f, 0.0f, -6.5f }, { 0.71f, 0.0f, 0.71f } },
	{ { -8.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f } },
	{ { -6.5f, 0.0f, 6.5f }, { 0.71f, 0.0f, -0.71f } },
	{ { 0.0f, 0.0f, 8.0f }, { 0.0f, 0.0f, -1.0f } },
	{ { 6.5f, 0.0f, 6.5f }, { -0.71f, 0.0f, -0.71f } },
	{ { 8.0f, 0.0f, 0.0f }, { -1.0f, 0.0f, 0.0f } },
	{ { 6.5f, 0.0f, -6.5f }, { -0.71f, 0.0f, 0.71f } },
} ;

/* the pillars and the lanterns, not drawn from behind their planes */
static STG_DRAW stg12_side[] = {
	{ 8, 0, &stg12_plane[4], "sn2_cc_w1", 1 },
	{ 11, 0, &stg12_plane[5], "sn2_cc_w2", 1 },
	{ 14, 3, &stg12_plane[6], "sn2_cc_w3", 1 },
	{ 17, 3, &stg12_plane[7], "sn2_cc_w4", 1 },
	{ 20, 1, &stg12_plane[8], "sn2_cc_w5", 1 },
	{ 23, 1, &stg12_plane[9], "sn2_cc_w6", 1 },
	{ 26, 2, &stg12_plane[10], "sn2_cc_w7", 1 },
	{ 29, 2, &stg12_plane[11], "sn2_cc_w8", 1 },
	{ 10, 0, &stg12_plane[4], "sn2_cc_w1", 0 },
	{ 13, 0, &stg12_plane[5], "sn2_cc_w2", 0 },
	{ 16, 3, &stg12_plane[6], "sn2_cc_w3", 0 },
	{ 19, 3, &stg12_plane[7], "sn2_cc_w4", 0 },
	{ 22, 1, &stg12_plane[8], "sn2_cc_w5", 0 },
	{ 25, 1, &stg12_plane[9], "sn2_cc_w6", 0 },
	{ 28, 2, &stg12_plane[10], "sn2_cc_w7", 0 },
	{ 31, 2, &stg12_plane[11], "sn2_cc_w8", 0 },
	{ 9, 0, &stg12_plane[4], "sn2_cc_w1", 0 },
	{ 12, 0, &stg12_plane[5], "sn2_cc_w2", 0 },
	{ 15, 3, &stg12_plane[6], "sn2_cc_w3", 0 },
	{ 18, 3, &stg12_plane[7], "sn2_cc_w4", 0 },
	{ 21, 1, &stg12_plane[8], "sn2_cc_w5", 0 },
	{ 24, 1, &stg12_plane[9], "sn2_cc_w6", 0 },
	{ 27, 2, &stg12_plane[10], "sn2_cc_w7", 0 },
	{ 30, 2, &stg12_plane[11], "sn2_cc_w8", 0 },
	{ 69, 3, &stg12_plane[1], "sn2_std_s3", 1 },
	{ 39, 3, &stg12_plane[1], "sn2_li_s3", 1 },
	{ 70, 1, &stg12_plane[2], "sn2_std_s5", 1 },
	{ 57, 0, &stg12_plane[3], "sn2_std_b1", 1 },
	{ 65, 0, &stg12_plane[3], "sn2_std_f1", 1 },
	{ 60, 2, &stg12_plane[0], "sn2_std_b7", 1 },
	{ 67, 2, &stg12_plane[0], "sn2_std_f7", 1 },
} ;

/* the models no shadow falls on */
static Sint16 stg12_no_shadow[] = {
	0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12,
	13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25,
	26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38,
	39, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60,
	61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73,
	74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86,
} ;

static STG12_PILLAR stg12_pillar_tbl[] = {
	{ { -6.5f, 0.0f, -6.5f }, 11 },
	{ { -6.5f, 0.0f, 6.5f }, 17 },
	{ { 6.5f, 0.0f, 6.5f }, 23 },
	{ { 6.5f, 0.0f, -6.5f }, 29 },
} ;

static void stg12_pillar( Sint32 slot ) ;

#pragma inline( light_put )
/* set a light, and give its height back (no caller takes it) */
static Sint32 light_put( STG_LIGHT *l )
{
	stg_ambient = l->ambient ;
	stg_light_rx = l->rx ;
	stg_light_ry = l->ry ;
	stg_fade.r = l->r ;
	stg_fade.g = l->g ;
	stg_fade.b = l->b ;
	stg_light_put() ;
	return l->rx ;
}

Sint32 stg12_init( Sint32 slot )
{
	Sint32 **tbl ;
	Sint16 *p ;
	Sint32 i ;

	STG_LIGHT_INIT( 0.5f, 0x1600, 0, 1.0f, 1.0f, 0.85f ) ;
	tbl = stg_obj[slot] ;
	for( p = stg12_no_shadow, i = NO_SHADOW_NUM ; i > 0 ; i --, p ++ ) obj_shadow_set( tbl[*p], 0 ) ;
	return puff_init( 0 ) ;
}

void stg12_main( Sint32 slot )
{
	void (*put)( Sint32 *obj ) ;
	STG_DRAW *p ;
	Sint32 **tbl, *obj ;
	Sint32 i, light ;
	Float dist ;
	VECTOR v ;
	VECTOR unused[3] ;		/* not used */
	STG_LIGHT save ;
	Sint32 unused2[2] ;		/* nor these */

	stg_fog_clear() ;
	nlPushMatrix( NULL ) ;
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	tbl = stg_obj[slot] ;
	light = -1 ;
	STG_LIGHT_GET( save ) ;
	stg12_pillar( slot ) ;

	if( game_state == GS_SELECT || game_state == GS_ATTRACT ) {
		stg12_draw[DRAW_SHADOW + 1].disp = 0 ;
		stg12_draw[DRAW_SHADOW].disp = 0 ;
	}
	else {
		stg12_draw[DRAW_SHADOW + 1].disp = 1 ;
		stg12_draw[DRAW_SHADOW].disp = 1 ;
	}

	mtx_load_d( &view_mtx ) ;
	mtx_move_y( 1.0f ) ;
	put = obj_put_lit ;
	p = stg12_draw ;
	for( i = DRAW_NUM ; i > 0 ; i --, p ++ ) {
		obj = tbl[p->no] ;
		if( nlObjPutCheckSideCulling( obj ) == 0 ) continue ;
		if( p->disp == 0 ) continue ;
		if( light != p->light ) {
			light_put( &stg12_light[p->light] ) ;
			light = p->light ;
			put = obj_put_lit ;
		}
		(*put)( obj ) ;
		put = obj_put ;
	}

	p = stg12_side ;
	for( i = SIDE_NUM ; i > 0 ; i --, p ++ ) {
		obj = tbl[p->no] ;
		if( nlObjPutCheckSideCulling( obj ) == 0 ) continue ;
		if( light != p->light ) {
			light_put( &stg12_light[p->light] ) ;
			light = p->light ;
		}
		v.x = cam_x - p->plane->pos.x ;
		v.y = cam_y - p->plane->pos.y ;
		v.z = cam_z - p->plane->pos.z ;
		dist = nlInnerProduct( &v, &p->plane->n ) ;
		if( p->disp == 0 ) {		/* here: 0, it fades in the last half metre before its plane */
			if( dist < 0.5f && dist > 0.0f ) {
				dist *= 2.0f ;
				obj_put_lit_a( obj, dist ) ;
			}
			else if( dist >= 0.5f ) obj_put_lit( obj ) ;
		}
		else {
			if( dist >= 0.0f ) obj_put_lit( obj ) ;
		}
	}

	mtx_load_d( &view_mtx ) ;
	mtx_move_y( 1.0f ) ;
	STG_LIGHT_PUT( save ) ;
	if( game_hold == 0 && fight_stat_old == fight_stat ) {
		for( i = 0 ; i < nl_vwait_count ; i = i + 1 ) puff_move() ;	/* forced */
		puff_pl_set() ;
	}
	if( fight_stat_old != fight_stat && ( fight_stat == FS_START || fight_stat == FS_REPLAY || fight_stat == FS_RESULT ) ) puff_clear() ;
	if( frame_over ) puff_clear() ;
	puff_draw() ;
	nlPopMatrix( 1 ) ;
}

/* set each pillar's mip-map adjustment by its distance from the camera */
static void stg12_pillar( Sint32 slot )
{
	VECTOR eye ;
	STG12_PILLAR *p ;
	Sint32 **tbl ;
	Sint32 i, n ;
	Float d ;

	eye.x = cam_x ;
	eye.y = 0.0f ;
	eye.z = cam_z ;
	tbl = stg_obj[slot] ;
	p = stg12_pillar_tbl ;
	for( i = PILLAR_NUM ; i > 0 ; i --, p ++ ) {
		d = nlLength( &p->pos, &eye ) ;
		d = 2.0f + ( d - 2.0f ) * 0.5f ;
		d = MIN( d, 15.0f ) ;
		d = MAX( d, 4.0f ) ;
		n = d ;
		n = MIN( n, 15 ) ;
		n = MAX( n, 1 ) ;
		obj_mipmap_set( tbl[p->no], n ) ;
	}
}
