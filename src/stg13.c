/* Stage 13, a church in the snow. Its eight windows break, and fade when a player is behind one; when
   a fighter drops into it a window's pieces fall. A burst at a player throws up drops that leave
   trails, and lights the fog. */
#include "types.h"
#include "matrix.h"
#include "sega.h"
#include "gamenow.h"
#include "player.h"
#include "model.h"
#include "sound.h"
#include "modelobj.h"
#include "replay.h"
#include "stg.h"
#include "puff.h"
#include "system.h"
#include "camera.h"
#include "light.h"
#include "line.h"
#include "stgnow.h"
#include "plwork.h"
#include "angle.h"

#define DRAW_MAX	54
#define ARC_MAX		8
#define TOP_MAX		6
#define SIDE_MAX	7
#define FOG_MAX		4
#define SHADOW_MAX	131
#define WIN_MAX		8
#define SKY_MAX		4
#define SHARD_KIND	21
#define SHARD_MAX	( SHARD_KIND * 2 )
#define FLASH_MAX	2
#define FLASH_TIME	32
#define FLASH_UP	4		/* frames the fog takes to light up, */
#define FLASH_DOWN	20		/* and to go dark again */
#define SPLASH_MAX	16
#define SPLASH_TIME	120
#define SPLASH_FADE	30		/* its last frames, in which it fades */
#define TRAIL_MAX	64
#define TRAIL_TIME	30
#define SMOKE_MAX	2		/* only ever cleared */
#define WIN_ALPHA	0.4f	/* a window's least, with a player right behind it */
#define GLOW_MAX	1
#define GLOW_TIME	56

/* a model of a drawing list */
typedef struct SN_DRAW {
	Sint32	no;				/* 0x0 */
	Sint32	disp;			/* 0x4 */
	Sint32	light;			/* 0x8: in light_tbl */
	char	*name;			/* 0xC */
} SN_DRAW;

typedef struct SN_SIDE {
	Sint32	back, front;	/* 0x0 */
	Float	z;				/* 0x8 */
	Sint32	light;			/* 0xC */
} SN_SIDE;

typedef struct WINDOW {
	VECTOR	pos[2];			/* 0x00: its foot and its top */
	Sint32	back, front;	/* 0x18: its glass from each side */
	Float	z;				/* 0x20: where the sides meet */
	Sint32	unk_24;			/* 0x24: not read */
	Sint32	frame;			/* 0x28 */
	Sint32	broken;			/* 0x2C: its glass once broken */
	Sint32	unk_30;			/* 0x30: not read */
} WINDOW;

typedef struct SKY {
	STG_PLANE	plane;		/* 0x00 */
	Sint32	no, unk_1C;		/* 0x18: the second is not read */
} SKY;

/* what the routines of the stage share */
typedef struct SN_WORK {
	Sint32	**obj;			/* 0x00 */
	void	( *put_lit )( Sint32 *obj ) ;			/* 0x04 */
	void	( *put )( Sint32 *obj ) ;				/* 0x08 */
	void	( *put_lit_a )( Sint32 *obj, Float a ) ;	/* 0x0C */
	Uint32	fog_color;		/* 0x10 */
	Float	fog;			/* 0x14 */
	Uint8	unk_18;			/* 0x18: these two only ever cleared */
	Uint8	unk_19;
	Uint8	slot;			/* 0x1A */
	Uint8	shard_on;		/* 0x1B */
} SN_WORK;

typedef struct TURN {
	Sint32	x, y, z;		/* 0x0 */
} TURN;

typedef struct SHARD {
	VECTOR	pos;			/* 0x00 */
	VECTOR	v;				/* 0x0C */
	Sint32	rx, ry, rz;		/* 0x18 */
	Sint32	rx_add, ry_add, rz_add;		/* 0x24 */
	Sint32	kind;			/* 0x30 */
	Uint8	unk_34;			/* 0x34: only ever cleared */
	Uint8	on;				/* 0x35 */
} SHARD;

/* a flash, a trail or a glow: free when time is below 0 */
typedef struct SN_EFC {
	VECTOR	pos;			/* 0x0 */
	Sint16	time;			/* 0xC: frames left */
	Sint16	cnt;			/* 0xE: frames gone */
} SN_EFC;

typedef struct SPLASH {
	VECTOR	pos;			/* 0x00 */
	VECTOR	v;				/* 0x0C */
	Sint16	time;			/* 0x18 */
} SPLASH;

static SN_WORK sn ;
static Sint32 win_break[WIN_MAX] ;
static SHARD shard[SHARD_MAX] ;
static SN_EFC flash[FLASH_MAX] ;
static Sint32 unk_0C27EE04 ;			/* never used */
#pragma aligndata8( sn_mtx )
static MATRIX sn_mtx ;			/* turned to the camera */
static SPLASH splash[SPLASH_MAX] ;
static SN_EFC trail[TRAIL_MAX] ;
static SN_EFC smoke[SMOKE_MAX] ;
static SN_EFC glow[GLOW_MAX] ;
static Uint32 win_bits ;

/* the lights: the floor and the ground, the walls and the ceiling, and the arches, lamps, windows and sky */
static STG_LIGHT light_tbl[3] = {
	{ 0.41f, 0x6E00, -0x11600, 1.0f, 0.96f, 0.83f },
	{ 0.46f, 0x1E00, -0x9C00, 1.0f, 1.0f, 0.95f },
	{ 0.41f, 0x6E00, -0x7200, 1.0f, 0.96f, 0.83f },
} ;

/* what is always drawn */
static SN_DRAW draw_tbl[DRAW_MAX] = {
	{ 106, 1, 0, "sn_floor_a" },
	{ 107, 1, 0, "sn_floor_b" },
	{ 108, 1, 0, "sn_floor_c" },
	{ 110, 1, 0, "sn_gr1" },
	{ 111, 1, 0, "sn_gr2" },
	{ 112, 1, 0, "sn_gr3" },
	{ 113, 1, 0, "sn_gr4" },
	{ 114, 1, 0, "sn_gr5" },
	{ 129, 0, 0, "sn_sky1a" },
	{ 130, 0, 0, "sn_sky1b" },
	{ 131, 0, 0, "sn_sky1c" },
	{ 132, 0, 0, "sn_sky1d" },
	{ 133, 1, 0, "sn_sky2a" },
	{ 134, 1, 0, "sn_sky2b" },
	{ 135, 1, 0, "sn_sky2c" },
	{ 136, 1, 0, "sn_sky2d" },
	{ 2, 1, 2, "sn_arc3" },
	{ 140, 1, 1, "sn_tenjyou" },
	{ 127, 1, 0, "sn_shw" },
	{ 128, 1, 0, "sn_shw2" },
	{ 109, 1, 0, "sn_fr" },
	{ 38, 1, 1, "sn_cc_a1" },
	{ 39, 1, 1, "sn_cc_a2" },
	{ 40, 1, 1, "sn_cc_a3" },
	{ 41, 1, 1, "sn_cc_a4" },
	{ 43, 1, 1, "sn_cc_a5" },
	{ 45, 1, 1, "sn_cc_a6" },
	{ 47, 1, 1, "sn_cc_a7" },
	{ 48, 1, 1, "sn_cc_a7_top" },
	{ 49, 1, 1, "sn_cc_b6a" },
	{ 50, 1, 1, "sn_cc_b6b" },
	{ 51, 1, 1, "sn_cc_b6c" },
	{ 52, 1, 1, "sn_cc_b6d" },
	{ 53, 1, 1, "sn_cc_b6e" },
	{ 54, 1, 1, "sn_cc_c0" },
	{ 55, 1, 1, "sn_cc_c1" },
	{ 56, 1, 1, "sn_cc_c2" },
	{ 57, 1, 1, "sn_cc_c3" },
	{ 58, 1, 1, "sn_cc_c4" },
	{ 60, 1, 1, "sn_cc_c5" },
	{ 62, 1, 1, "sn_cc_c6" },
	{ 64, 1, 1, "sn_cc_c7" },
	{ 65, 1, 1, "sn_cc_c7_top" },
	{ 66, 1, 1, "sn_cc_s1" },
	{ 101, 1, 2, "sn_endwall0" },
	{ 138, 1, 1, "sn_std1" },
	{ 9, 0, 1, "sn_b6a_win" },
	{ 10, 0, 1, "sn_b6a_win0" },
	{ 11, 0, 1, "sn_b6b_win0" },
	{ 12, 0, 1, "sn_b6b_win1" },
	{ 13, 0, 1, "sn_b6c_win0" },
	{ 14, 0, 1, "sn_b6c_win1" },
	{ 36, 0, 1, "sn_c7_win0" },
	{ 37, 0, 1, "sn_c7_win1" },
} ;

/* the arches and the lamps */
static SN_DRAW arc_tbl[ARC_MAX] = {
	{ 0, 1, 2, "sn_arc1" },
	{ 1, 1, 2, "sn_arc2" },
	{ 117, 1, 2, "sn_rmp_2l" },
	{ 118, 1, 2, "sn_rmp_2r" },
	{ 115, 1, 2, "sn_rmp_1l" },
	{ 116, 1, 2, "sn_rmp_1r" },
	{ 67, 1, 2, "sn_cp1" },
	{ 68, 1, 2, "sn_cp2" },
} ;

/* the walls' tops */
static SN_DRAW top_tbl[TOP_MAX] = {
	{ 46, 1, 1, "sn_cc_a6_top" },
	{ 63, 1, 1, "sn_cc_c6_top" },
	{ 44, 1, 1, "sn_cc_a5_top" },
	{ 61, 1, 1, "sn_cc_c5_top" },
	{ 42, 1, 1, "sn_cc_a4_top" },
	{ 59, 1, 1, "sn_cc_c4_top" },
} ;

/* walls with two sides, by the side the camera is on */
static SN_SIDE side_tbl[SIDE_MAX] = {
	{ 3, 4, -20.91452f, 2 },
	{ 5, 6, -6.30553f, 2 },
	{ 7, 8, -6.30553f, 2 },
	{ 10, 9, -20.91452f, 0 },
	{ 11, 12, -20.91452f, 0 },
	{ 13, 14, -20.91452f, 0 },
	{ 36, 37, -20.91452f, 0 },
} ;

/* the sky, which the fog covers too */
static Sint16 fog_no[FOG_MAX] = {
	133, 134, 135, 136,
} ;

/* what no shadow falls on */
static Sint16 shadow_no[SHADOW_MAX] = {
	0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
	16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
	32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47,
	48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63,
	64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79,
	80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95,
	96, 97, 98, 99, 100, 101, 102, 103, 104, 105, 109, 115, 116, 117, 118, 119,
	120, 121, 122, 123, 124, 125, 126, 129, 130, 131, 132, 133, 134, 135, 136, 137,
	138, 139, 140,
} ;

static WINDOW win_tbl[WIN_MAX] = {
	{ { { -5.669f, 0.0f, -35.162f }, { -5.158f, 4.432f, -35.277f } }, 69, 71, -35.12347f, 0, 119, 93, 70 },
	{ { { -5.812f, 0.0f, -20.753f }, { -5.212f, 4.934f, -20.886f } }, 72, 74, -20.91452f, 0, 121, 94, 73 },
	{ { { -5.957f, 0.0f, -6.344f }, { -5.265f, 5.437f, -6.494f } }, 75, 77, -6.30553f, 0, 123, 95, 76 },
	{ { { -6.104f, 0.0f, 8.065f }, { -5.319f, 5.939f, 7.897f } }, 78, 80, 8.10344f, 0, 125, 96, 79 },
	{ { { 5.669f, 0.0f, -35.162f }, { 5.158f, 4.432f, -35.277f } }, 81, 83, -35.12347f, 0, 120, 97, 82 },
	{ { { 5.812f, 0.0f, -20.753f }, { 5.212f, 4.934f, -20.886f } }, 84, 86, -20.91452f, 0, 122, 98, 85 },
	{ { { 5.957f, 0.0f, -6.344f }, { 5.265f, 5.437f, -6.494f } }, 87, 89, -6.30553f, 0, 124, 99, 88 },
	{ { { 6.104f, 0.0f, 8.065f }, { 5.319f, 5.939f, 7.897f } }, 90, 92, 8.10344f, 0, 126, 100, 91 },
} ;

static SKY sky_tbl[SKY_MAX] = {
	{ { { 0.0f, 0.0f, -38.0f }, { 0.0f, 0.0f, 1.0f } }, 103, 103 },
	{ { { 0.0f, 0.0f, -38.0f }, { 0.0f, 0.0f, 1.0f } }, 104, 104 },
	{ { { 0.0f, 0.0f, -38.0f }, { 0.0f, 0.0f, 1.0f } }, 102, 102 },
	{ { { 0.0f, 0.0f, -38.0f }, { 0.0f, 0.0f, 1.0f } }, 105, 105 },
} ;

/* the pieces' models */
static Sint32 shard_no[SHARD_KIND] = {
	15, 26, 29, 30, 31, 32, 33, 34, 35, 16, 17, 18, 19, 20, 21, 22,
	23, 24, 25, 27, 28,
} ;

/* where each piece starts */
static VECTOR shard_pos[SHARD_KIND] = {
	{ 0.252f, 19.815f, 16.0f },
	{ 1.023f, 19.299f, 16.0f },
	{ 1.036f, 18.332f, 16.0f },
	{ 1.041f, 17.865f, 16.0f },
	{ -0.012f, 17.289f, 16.0f },
	{ -0.872f, 17.776f, 16.0f },
	{ -1.005f, 18.6f, 16.0f },
	{ -1.055f, 19.243f, 16.0f },
	{ -0.369f, 19.606f, 16.0f },
	{ 0.975f, 17.54f, 16.0f },
	{ 0.625f, 17.323f, 16.0f },
	{ 0.327f, 17.103f, 16.0f },
	{ -0.911f, 19.431f, 16.0f },
	{ -0.98f, 18.932f, 16.0f },
	{ -0.975f, 18.16f, 16.0f },
	{ -0.603f, 17.522f, 16.0f },
	{ -0.363f, 17.219f, 16.0f },
	{ 0.806f, 17.332f, 16.0f },
	{ 1.082f, 18.072f, 16.0f },
	{ 0.673f, 19.501f, 16.0f },
	{ 0.009f, 19.635f, 16.0f },
} ;

/* a drop's models; only the first four are used */
static Sint16 splash_no[10] = {
	124, 126, 127, 128, 129, 130, 131, 132, 133, 125,
} ;

/* a trail's models, by its age */
static Sint16 trail_no[16] = {
	91, 99, 100, 101, 102, 103, 104, 105, 106, 92, 93, 94, 95, 96, 97, 98,
} ;

/* the burst's models, by its age */
static Sint16 glow_no[29] = {
	46, 57, 68, 69, 70, 71, 72, 73, 74, 47, 48, 49, 50, 51, 52, 53,
	54, 55, 56, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67,
} ;
static Sint32 win_draw( SN_WORK *w ) ;
static void sky_draw( SN_WORK *w ) ;
static void shard_clear( void ) ;
static Sint32 shard_set( VECTOR *pos, VECTOR *v, TURN *add ) ;
static void shard_main( void ) ;
static Sint32 shard_draw( Sint32 slot ) ;
static Sint32 shard_burst( void ) ;
static Sint32 burst_ck( void ) ;
static Sint32 burst_main( SN_WORK *w ) ;
static Sint32 burst_set( VECTOR *pos ) ;
static Sint32 splash_main( void ) ;
static Sint32 splash_put( void ) ;
static Sint32 splash_set( VECTOR *pos, VECTOR *v ) ;
static Sint32 trail_draw( void ) ;
static Sint32 trail_set( VECTOR *pos ) ;
static Sint32 glow_draw( void ) ;
static Sint32 glow_set( VECTOR *pos ) ;
static Sint32 win_rec( void ) ;

#pragma inline( glow_clear )
static void glow_clear( void )
{
	SN_EFC *p ;
	Sint32 i ;

	p = glow ;
	for( i = GLOW_MAX ; i > 0 ; i --, p ++ ) p->time = -1 ;
	return ;
}

/* free every effect of the burst */
#pragma inline( burst_clear )
static void burst_clear( void )
{
	SN_EFC *p ;
	SPLASH *s ;
	Sint32 i ;

	p = flash ;
	for( i = FLASH_MAX ; i > 0 ; i --, p ++ ) p->time = -1 ;
	s = splash ;
	for( i = SPLASH_MAX ; i > 0 ; i --, s ++ ) s->time = -1 ;
	p = trail ;
	for( i = TRAIL_MAX ; i > 0 ; i --, p ++ ) p->time = -1 ;
	p = smoke ;
	for( i = SMOKE_MAX ; i > 0 ; i --, p ++ ) p->time = -1 ;
	glow_clear() ;
	return ;
}

#pragma inline( win_clear )
static void win_clear( void )
{
	Sint32 i ;

	for( i = 0 ; i < WIN_MAX ; i ++ ) win_break[i] = 0 ;
	shard_clear() ;
	sn.unk_18 = 0 ;
	sn.unk_19 = 0 ;
	win_bits = 0 ;
	sn.shard_on = 0 ;
	return ;
}

void stg13_init( Sint32 slot )
{
	Sint32 **obj ;
	Sint16 *p ;
	Sint32 i ;

	STG_LIGHT_INIT( 0.41f, 0x1400, 0xA00, 1.0f, 0.96f, 0.829998f ) ;
	win_clear() ;
	puff_init( 0 ) ;
	if( edge_drop_on ) {
		shard_burst() ;
		sn.shard_on = 1 ;
	}
	for( p = fog_no, i = FOG_MAX, obj = stg_obj[slot] ; i > 0 ; i --, p ++ ) obj_fog_set( obj[*p], 1 ) ;
	sn.fog_color = 0xFFFFA0 ;
	sn.fog = 0.0f ;
	burst_clear() ;
	for( p = shadow_no, i = SHADOW_MAX, obj = stg_obj[slot] ; i > 0 ; i --, p ++ ) obj_shadow_set( obj[*p], 0 ) ;
	return ;
}

/* the fog, of the colour of the lights that burst */
#pragma inline( fog_put )
static void fog_put( SN_WORK *w )
{
	Float *p ;
	Sint32 i ;

	stg_fog_set( 350.0f, w->fog_color ) ;
	for( p = fog_table, i = FOG_TBL_MAX ; i > 0 ; i --, p ++ ) *p = w->fog ;
}

#pragma inline( sn_light )
static void sn_light( STG_LIGHT *p )
{
	STG_LIGHT *l ;

	l = p ;
	STG_LIGHT_PUT( *l ) ;
	return ;
}

/* draw a model if it can be seen, with the light it needs; the first in a light sends the light */
#define SN_PUT( no, l ) \
	o = obj[no] ; \
	SN_PUTO( o, l )

#define SN_PUTO( o, l ) \
	if( !nlObjPutCheckSideCulling( o ) ) continue ; \
	if( light != ( l ) ) { \
		sn_light( &light_tbl[l] ) ; \
		light = ( l ) ; \
		func = put_lit ; \
	} \
	( *func )( o ) ; \
	func = put

void stg13_main( Sint32 slot )
{
	void ( *put_lit )( Sint32 *obj ) ;
	void ( *put )( Sint32 *obj ) ;
	void ( *put_lit_a )( Sint32 *obj, Float a ) ;
	void ( *func )( Sint32 *obj ) ;
	Sint32 **obj ;
	Sint32 *o ;
	SN_DRAW *d ;
	SN_WORK *w ;
	SN_SIDE *t ;
	STG_LIGHT keep ;
	Sint32 i, light ;

	if( game_state != GS_SELECT && game_state != GS_ATTRACT ) win_rec() ;
	STG_LIGHT_GET( keep ) ;
	stg_light_put() ;
	w = &sn ;
	obj = stg_obj[slot] ;
	light = -1 ;
	/* both ways the same: the plain ones */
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
	w->obj = obj ;
	w->put_lit = put_lit ;
	w->put = put ;
	w->put_lit_a = put_lit_a ;
	w->slot = slot ;
	mtx_load_d( &view_mtx ) ;
	mtx_move_y( 1.0f ) ;
	nlObjPutSetVtxColorMode( 0 ) ;
	for( d = draw_tbl, func = put_lit, i = DRAW_MAX ; i > 0 ; i --, d ++ ) {
		if( !d->disp ) continue ;
		SN_PUT( d->no, d->light ) ;
	}
	/* the more there is to draw, the more is left out */
	if( poly_load < 1 ) {
		for( d = top_tbl, i = TOP_MAX ; i > 0 ; i --, d ++ ) {
			if( !d->disp ) continue ;
			SN_PUT( d->no, d->light ) ;
		}
	}
	if( poly_load < 3 ) {
		for( d = arc_tbl, i = ARC_MAX ; i > 0 ; i --, d ++ ) {
			if( !d->disp ) continue ;
			SN_PUT( d->no, d->light ) ;
		}
	}
	for( t = side_tbl, func = put_lit, i = SIDE_MAX ; i > 0 ; i --, t ++ ) {
		o = t->z > cam_z ? obj[t->front] : obj[t->back] ;
		SN_PUTO( o, t->light ) ;
	}
	sn_light( &light_tbl[2] ) ;
	win_draw( w ) ;
	sky_draw( w ) ;
	STG_LIGHT_PUT( keep ) ;
	if( poly_load < 1 ) {
		if( !game_hold && fight_stat_old == fight_stat ) {
			for( i = 0 ; i < nl_vwait_count ; i ++ ) puff_move() ;
			puff_pl_set() ;
		}
		if( fight_stat_old != fight_stat && ( fight_stat == FS_START || fight_stat == FS_REPLAY || fight_stat == FS_RESULT ) ) puff_clear() ;
		if( frame_over ) puff_clear() ;
		puff_draw() ;
	}
	if( w->shard_on ) {
		if( !game_hold ) shard_main() ;
		w->shard_on = shard_draw( slot ) ;
	}
	burst_ck() ;
	burst_main( w ) ;
	fog_put( w ) ;
}

#pragma inline( vec_sub )
static void vec_sub( VECTOR *d, VECTOR *a, VECTOR *b )
{
	d->x = a->x - b->x ;
	d->y = a->y - b->y ;
	d->z = a->z - b->z ;
}

/* the windows. One with a player behind it is let through, more the nearer the line from the camera to the
   player passes, and all the more gently in the half metre around it. */
static Sint32 win_draw( SN_WORK *w )
{
	Sint32 **obj ;
	Sint32 *o ;
	Sint32 i, j ;
	VECTOR v ;
	Float z[2] ;
	VECTOR line[2] ;
	VECTOR cam ;
	VECTOR dir ;
	Float alpha, rate, rate2 ;
	VECTOR *pos, *top ;

	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	obj = w->obj ;
	nlPushMatrix( NULL ) ;
	mtx_load_d( &view_mtx ) ;
	mtx_move_y( 1.0f ) ;
	for( i = 0 ; i < PL_MAX ; i ++ ) {
		nlCalcPoint( PL_PLACE( i ), &v ) ;
		z[i] = v.z ;
	}
	for( i = 0 ; i < PL_MAX ; i ++ ) {
		line[i].x = bone_pos[i][BONE_CHEST][VEC_X] - cam_x ;
		line[i].y = bone_pos[i][BONE_CHEST][VEC_Y] - cam_y ;
		line[i].z = bone_pos[i][BONE_CHEST][VEC_Z] - cam_z ;
	}
	cam.x = cam_x ;
	cam.y = cam_y ;
	cam.z = cam_z ;
	for( i = 0 ; i < WIN_MAX ; i ++ ) {
		if( !nlObjPutCheckSideCulling( obj[win_tbl[i].front] ) ) continue ;
		pos = win_tbl[i].pos ;
		top = pos + 1 ;
		dir.x = top->x - win_tbl[i].pos[0].x ;
		dir.y = top->y - pos->y ;
		dir.z = top->z - pos->z ;
		nlCalcPoint( &win_tbl[i].pos[0], &v ) ;
		alpha = 1.0f ;
		if( win_break[i] == 0 ) {
			for( j = 0 ; j < PL_MAX ; j = j + 1 ) {
				if( !pl_info[j].disp ) continue ;
				if( z[j] - v.z >= 0.5f ) rate = 1.0f ;
				else if( z[j] - v.z <= 0.0f ) {
					rate = line_cross( &dir, pos, &line[j], &cam ) ;
					rate = MIN( rate, 2.0f ) ;
					rate = rate < 0.0f ? 2.0f : rate ;
					rate -= 1.0f ;
					rate2 = rate ;
					rate2 = MAX( rate2, 0.0f ) ;
					rate2 *= 1.0f - WIN_ALPHA ;
					rate = rate2 + WIN_ALPHA ;
				}
				else {
					rate = line_cross( &dir, pos, &line[j], &cam ) ;
					rate = MIN( rate, 2.0f ) ;
					rate = rate < 0.0f ? 2.0f : rate ;
					rate -= 1.0f ;
					rate = MAX( rate, 0.0f ) ;
					rate *= 1.0f ;
					rate2 = ( z[j] - v.z ) * 2.0f ;
					rate = MAX( rate2, rate ) ;
					rate *= 1.0f - WIN_ALPHA ;
					rate += WIN_ALPHA ;
				}
				alpha = MIN( alpha, rate ) ;
			}
			o = win_tbl[i].z > cam_z ? obj[win_tbl[i].front] : obj[win_tbl[i].back] ;
			( *w->put_lit )( obj[win_tbl[i].frame] ) ;
		}
		else o = obj[win_tbl[i].broken] ;
		if( alpha >= 1.0f ) ( *w->put_lit )( o ) ;
		else ( *w->put_lit_a )( o, alpha ) ;
	}
	nlPopMatrix( 1 ) ;
	return 1 ;
}

/* how many windows there are */
Sint32 win_max( void )
{
	return WIN_MAX ;
}

/* a window as something to hit */
Sint32 win_get( Sint32 no, WIN_HIT *p )
{
	if( no >= WIN_MAX ) return 0 ;
	if( no < 0 ) return 0 ;
	p->broken = win_break[no] ;
	p->pos.x = win_tbl[no].pos[0].x ;
	p->pos.y = win_tbl[no].pos[0].y ;
	p->pos.z = win_tbl[no].pos[0].z ;
	p->rx = 0.5f ;
	p->height = 10.0f ;
	p->rz = 0.7f ;
	return 1 ;
}

Sint32 win_broken( Sint32 no )
{
	if( no >= WIN_MAX || no < 0 ) return 0 ;
	return win_break[no] ;
}

/* break a window; returns 0 if it is broken already */
#pragma inline( win_broken_set )
Sint32 win_broken_set( Sint32 no )
{
	VECTOR v ;			/* not used */

	if( no >= WIN_MAX || no < 0 ) return 0 ;
	if( win_break[no] ) return 0 ;
	win_break[no] = 1 ;
	return 1 ;
}

/* the sides of the sky the camera is before */
static void sky_draw( SN_WORK *w )
{
	Sint32 **obj ;
	SKY *p ;
	Sint32 i ;
	VECTOR v ;

	obj = w->obj ;
	for( i = SKY_MAX - 1 ; i >= 0 ; i -- ) {
		p = &sky_tbl[i] ;
		v.x = cam_x - p->plane.pos.x ;
		v.y = cam_y - p->plane.pos.y ;
		v.z = cam_z - p->plane.pos.z ;
		if( nlInnerProduct( &v, &p->plane.n ) < 0.0f ) continue ;
		( *w->put_lit )( obj[p->no] ) ;
	}
}

static void shard_clear( void )
{
	Sint32 i ;
	SHARD *p ;

	for( i = 0 ; i < SHARD_MAX ; i ++ ) {
		p = &shard[i] ;
		p->pos.x = 0.0f ;
		p->pos.y = 0.0f ;
		p->pos.z = 0.0f ;
		p->rx = 0 ;
		p->ry = 0 ;
		p->rz = 0 ;
		p->v.x = 0.0f ;
		p->v.y = 0.0f ;
		p->v.z = 0.0f ;
		p->rx_add = 0 ;
		p->ry_add = 0 ;
		p->rz_add = 0 ;
		p->kind = i % SHARD_KIND ;
		p->unk_34 = 0 ;
		p->on = 0 ;
	}
}

/* start a piece of glass; it turns about its three axes at add's first speed */
static Sint32 shard_set( VECTOR *pos, VECTOR *v, TURN *add )
{
	Sint32 i ;
	SHARD *p ;

	for( i = 0 ; i < SHARD_MAX ; i ++ ) {
		p = &shard[i] ;
		if( !p->on ) break ;
	}
	if( i == SHARD_MAX ) return 0 ;
	p->pos.x = pos->x ;
	p->pos.y = pos->y ;
	p->pos.z = pos->z ;
	p->rx = 0 ;
	p->ry = 0 ;
	p->rz = 0 ;
	p->v.x = v->x ;
	p->v.y = v->y ;
	p->v.z = v->z ;
	p->rx_add = add->x ;
	p->ry_add = add->x ;
	p->rz_add = add->x ;
	p->on = 1 ;
	return 1 ;
}

/* the pieces fall, bounce and come to rest flat */
static void shard_main( void )
{
	SHARD *p ;
	Sint32 i ;

	for( p = shard, i = SHARD_MAX ; i > 0 ; i --, p ++ ) {
		if( !p->on ) continue ;
		p->pos.x += p->v.x ;
		p->pos.y += p->v.y ;
		p->pos.z += p->v.z ;
		p->rx += p->rx_add ;
		p->ry += p->ry_add ;
		p->rz += p->rz_add ;
		if( p->pos.y >= 1.06f ) p->v.y -= 0.002f ;
		if( p->pos.y < 1.06f ) {
			if( 0.0f > p->v.y ) {
				p->v.y = -( p->v.y * 0.5f ) + 0.0f ;
				if( p->v.y < 0.032f ) {
					p->rx_add = 0 ;
					p->rz_add = 0 ;
					p->rx = DEG( 90 ) ;
					p->rz = 0 ;
					p->v.y = 0.0f ;
					p->pos.y = 1.02f ;
				}
			}
			else if( !( p->v.y > 0.0f ) ) {
				p->ry_add = p->ry_add * 0.95f ;
				p->v.x = p->v.x * 0.95f ;
				p->v.z = p->v.z * 0.95f ;
			}
		}
	}
}

/* draw the pieces, and free the ones out of sight; returns 0 when none is left */
static Sint32 shard_draw( Sint32 slot )
{
	Sint32 **obj ;
	Sint32 *o ;
	SHARD *p ;
	Sint32 i, n ;
	VECTOR v[2] ;

	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	n = 0 ;
	obj = stg_obj[slot] ;
	for( p = shard, i = SHARD_MAX ; i > 0 ; i --, p ++ ) {
		if( !p->on ) continue ;
		n = 1 ;
		mtx_load_d( &view_mtx ) ;
		nlTranslate( p->pos.x, p->pos.y, p->pos.z ) ;
		mtx_rot_y( p->ry ) ;
		mtx_rot_x( p->rx ) ;
		o = obj[shard_no[p->kind]] ;
		if( nlObjPutCheckSideCulling( o ) ) obj_put_lit( o ) ;
		else p->on = 0 ;
	}
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	return n ;
}

/* burst the window: each piece twice, the second time slower */
static Sint32 shard_burst( void )
{
	Sint32 i ;
	VECTOR *p ;
	VECTOR pos ;
	VECTOR v ;
	TURN add ;

	for( i = 0 ; i < SHARD_MAX ; i ++ ) {
		p = &shard_pos[i % SHARD_KIND] ;
		pos.x = p->x ;
		pos.y = p->y ;
		pos.z = p->z ;
		v.x = ( nlRandom() - 0.5f ) * 0.32f ;
		v.y = ( nlRandom() - 0.5f ) * 0.32f ;
		if( i < SHARD_KIND ) v.z = ( -( nlRandom() * 6.5f ) - 0.5f ) * ( 1.0f / 32 ) ;
		else v.z = ( -( nlRandom() * 6.5f ) - 0.5f ) * ( 1.0f / 96 ) ;
		v.x *= 0.5f ;
		v.y *= 0.5f ;
		v.z *= 0.625f ;
		add.x = nlRand() % DEG( 25 ) - DEG( 25 ) / 2 ;
		add.y = nlRand() % DEG( 25 ) - DEG( 25 ) / 2 ;
		add.z = 0 ;
		shard_set( &pos, &v, &add ) ;
	}
	return 1 ;
}

/* start a burst over a player thrown at a wall */
static Sint32 burst_ck( void )
{
	PL_INFO *p ;
	Sint32 i ;
	VECTOR w, v ;

	p = NULL ;
	for( i = 0 ; i < PL_MAX ; i ++ ) {
		if( pl_info[i].wall_touch == WT_BREAK || pl_info[i].slam == SLAM_WALL ) p = &pl_info[i] ;
	}
	if( p ) {
		v.x = p->x ;
		v.y = 2.3f ;
		v.z = p->z ;
		burst_set( &v ) ;
	}
	return 1 ;
}

/* step the burst's effects and draw them; the brightest flash is the fog's */
static Sint32 burst_main( SN_WORK *w )
{
	SN_EFC *p ;
	Sint32 i ;
	Float max, a ;

	max = 0.0f ;
	for( p = flash, i = FLASH_MAX ; i > 0 ; i --, p ++ ) {
		if( p->time < 0 ) continue ;
		if( p->cnt < FLASH_UP ) a = p->cnt * ( 1.0f / FLASH_UP ) ;
		else if( p->cnt < FLASH_UP + FLASH_DOWN ) {
			a = ( p->cnt - FLASH_UP ) * ( 1.0f / FLASH_DOWN ) ;
			a = 1.0f - a ;
		}
		else a = 0.0f ;
		stg_burst = STG_BURST_ON ;
		max = MAX( max, a ) ;
		if( !game_hold ) {
			p->time -- ;
			p->cnt ++ ;
		}
	}
	w->fog = max ;
	if( !game_hold ) {
		splash_main() ;
		for( p = trail, i = TRAIL_MAX ; i > 0 ; i --, p ++ ) {
			if( p->time < 0 ) continue ;
			p->time -- ;
		}
		for( p = glow, i = GLOW_MAX ; i > 0 ; i --, p ++ ) {
			if( p->time < 0 ) continue ;
			p->time -- ;
		}
	}
	splash_put() ;
	trail_draw() ;
	glow_draw() ;
	return 1 ;
}

/* a free one of the list p, or the one with the least time left */
#define EFC_GET( p, q, list, max, limit ) \
	for( p = ( list ), i = ( max ) ; i > 0 ; i --, p ++ ) { \
		if( p->time < 0 ) break ; \
	} \
	if( i <= 0 ) { \
		time = ( limit ) ; \
		q = ( list ) ; \
		p = q ; \
		for( i = ( max ) ; i > 0 ; i --, q ++ ) { \
			if( time > q->time ) { \
				p = q ; \
				time = q->time ; \
			} \
		} \
	}

static Sint32 burst_set( VECTOR *pos )
{
	SN_EFC *p, *q ;
	Sint32 i, time ;
	VECTOR v ;

	if( pos == NULL ) return 0 ;
	EFC_GET( p, q, flash, FLASH_MAX, FLASH_TIME )
	p->time = FLASH_TIME ;
	p->cnt = 0 ;
	p->pos.x = pos->x ;
	p->pos.y = pos->y ;
	p->pos.z = pos->z ;
	for( i = 0 ; i < 8 ; i ++ ) {
		v.x = nlRandom() - 0.5f ;
		v.y = nlRandom() * 0.5f ;
		v.z = nlRandom() - 0.5f ;
		v.x *= 0.15f ;
		v.y *= 0.15f ;
		v.z *= 0.15f ;
		splash_set( pos, &v ) ;
	}
	glow_set( pos ) ;
	snd_se( SE_BREAK ) ;
	return 1 ;
}

/* the drops fall and bounce, and leave a trail every four frames */
static Sint32 splash_main( void )
{
	SPLASH *p ;
	Sint32 i ;

	for( p = splash, i = SPLASH_MAX ; i > 0 ; i --, p ++ ) {
		if( p->time < 0 ) continue ;
		p->pos.x += p->v.x ;
		p->pos.y += p->v.y ;
		p->pos.z += p->v.z ;
		p->v.y -= 0.0015f ;
		if( 1.0f > p->pos.y && 0.0f > p->v.y ) p->v.y *= -0.5f ;
		if( ( p->time & 3 ) == 0 ) trail_set( &p->pos ) ;
		p->time -- ;
	}
	return 1 ;
}

/* keep a matrix turned to the camera, which each effect moves to its place */
#define SN_MTX_SET() \
	nlPushMatrix( NULL ) ; \
	nlUnitMatrix() ; \
	mtx_rot_y( cam_ang_y ) ; \
	mtx_rot_x( -cam_ang_x ) ; \
	mtx_store_d( &sn_mtx )

static Sint32 splash_put( void )
{
	SPLASH *p ;
	Sint32 i ;
	Float a ;

	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	SN_MTX_SET() ;
	for( p = splash, i = SPLASH_MAX ; i > 0 ; i --, p ++ ) {
		if( p->time < 0 ) continue ;
		mtx_load_d( &sn_mtx ) ;
		nlSetTranslate( &p->pos ) ;
		nlMultiMatrixRevOrder8( &view_mtx ) ;
		a = 1.0f ;
		if( p->time < SPLASH_FADE ) a = p->time * ( 1.0f / SPLASH_FADE ) ;
		obj_put_lit_a( efc_obj[splash_no[p->time & 3]], a ) ;
	}
	nlPopMatrix( 1 ) ;
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	return 1 ;
}

static Sint32 splash_set( VECTOR *pos, VECTOR *v )
{
	SPLASH *p, *q ;
	Sint32 i, time ;

	if( pos == NULL || v == NULL ) return 0 ;
	EFC_GET( p, q, splash, SPLASH_MAX, SPLASH_TIME )
	p->time = SPLASH_TIME ;
	p->pos.x = pos->x ;
	p->pos.y = pos->y ;
	p->pos.z = pos->z ;
	p->v.x = v->x ;
	p->v.y = v->y ;
	p->v.z = v->z ;
	return 1 ;
}

static Sint32 trail_draw( void )
{
	SN_EFC *p ;
	Sint32 i ;
	Float s ;
	Sint32 *o ;

	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	SN_MTX_SET() ;
	fade_color_set( 0.25f, 0.25f, 0.25f ) ;
	for( p = trail, i = TRAIL_MAX ; i > 0 ; i --, p ++ ) {
		if( p->time < 0 ) continue ;
		mtx_load_d( &sn_mtx ) ;
		nlSetTranslate( &p->pos ) ;
		nlMultiMatrixRevOrder8( &view_mtx ) ;
		s = p->time * ( 1.0f / TRAIL_TIME ) ;		/* it grows to twice its size */
		s = 1.0f - s ;
		s += 1.0f ;
		nlScale( s, s, s ) ;
		scale_set( s ) ;
		o = efc_obj[trail_no[( TRAIL_TIME - p->time ) >> 1]] ;
		obj_put_lit( o ) ;
	}
	fade_color_set( stg_fade.r, stg_fade.g, stg_fade.b ) ;
	nlPopMatrix( 1 ) ;
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	return 1 ;
}

static Sint32 trail_set( VECTOR *pos )
{
	SN_EFC *p, *q ;
	Sint32 i, time ;

	if( pos == NULL ) return 0 ;
	EFC_GET( p, q, trail, TRAIL_MAX, TRAIL_TIME )
	p->time = TRAIL_TIME ;
	p->pos.x = pos->x ;
	p->pos.y = pos->y ;
	p->pos.z = pos->z ;
	return 1 ;
}

/* the burst itself, half a metre before its place */
static Sint32 glow_draw( void )
{
	SN_EFC *p ;
	Sint32 i ;
	VECTOR v ;

	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	SN_MTX_SET() ;
	for( p = glow, i = GLOW_MAX ; i > 0 ; i --, p ++ ) {
		if( p->time < 0 ) continue ;
		mtx_load_d( &sn_mtx ) ;
		v.x = cam_x - p->pos.x ;
		v.y = cam_y - p->pos.y ;
		v.z = cam_z - p->pos.z ;
		nlScaleUnitVector( &v, &v, 0.5f ) ;
		v.x += p->pos.x ;
		v.y += p->pos.y ;
		v.z += p->pos.z ;
		nlSetTranslate( &v ) ;
		nlMultiMatrixRevOrder8( &view_mtx ) ;
		obj_put_lit( efc_obj[glow_no[( GLOW_TIME - p->time ) >> 1]] ) ;
	}
	nlPopMatrix( 1 ) ;
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	return 1 ;
}

static Sint32 glow_set( VECTOR *pos )
{
	SN_EFC *p, *q ;
	Sint32 i, time ;

	if( pos == NULL ) return 0 ;
	EFC_GET( p, q, glow, GLOW_MAX, GLOW_TIME )
	p->time = GLOW_TIME ;
	p->pos.x = pos->x ;
	p->pos.y = pos->y ;
	p->pos.z = pos->z ;
	return 1 ;
}

/* break the windows a replay says are broken, or keep which are for one */
static Sint32 win_rec( void )
{
	Sint32 *p ;
	Uint32 i ;
	Uint32 *rec ;		/* win_bits, and win_old after it */
	Uint32 bits, now, old ;

	if( fight_stat == FS_REPLAY ) {
		rec = &replay_now->win_bits ;
		now = rec[0] ;
		old = rec[1] ;
		p = win_break ;
		for( i = 0 ; i < WIN_MAX ; i ++, p ++ ) {
			if( now & ( 1 << i ) ) {
				if( !( old & ( 1 << i ) ) && !*p ) win_broken_set( i ) ;
				*p = 1 ;
			}
			else *p = 0 ;
		}
		if( replay_back ) {
			burst_clear() ;
			shard_clear() ;
		}
	}
	else if( fight_stat == FS_START || fight_stat == FS_PLAY || fight_stat == FS_END ) {
		bits = 0 ;
		p = win_break ;
		for( i = 0 ; i < WIN_MAX ; i ++, p ++ ) {
			if( *p ) bits = bits | ( 1 << i ) ;
		}
		replay_to->win_bits = bits ;
		replay_to->win_old = win_bits ;
		win_bits = bits ;
	}
	return 1 ;
}
