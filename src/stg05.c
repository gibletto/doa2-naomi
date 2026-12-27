/* Stage 5: a round floor inside an electric fence, high over a sea that scrolls, with wind turbines round it.
   Bolts run along the fence, and a fighter thrown at it sets off a burst, which a replay shows again. */
#include "types.h"
#include "matrix.h"
#include "sega.h"
#include "gamenow.h"
#include "player.h"
#include "model.h"
#include "sound.h"
#include "modelobj.h"
#include "stg.h"
#include "replay.h"
#include "hitmap.h"
#include "camera.h"
#include "light.h"
#include "line.h"
#include "plwork.h"
#include "stgnow.h"
#include "strip.h"
#include "angle.h"

#define FENCE_MAX		24			/* the outer fence's panels */
#define FENCE_R			16.7f		/* how far out it stands */
#define FENCE_STEP		DEG( 15 )	/* from one to the next */
#define HALL_MAX		8			/* the panels in the middle */
#define WINDOW_MAX		4
#define TURBINE_MAX		5
#define PRE_MAX			79
#define PRE_MAX2		4
#define SKY_MAX			6
#define SKY_STEP		0x2AABU		/* a sixth of the turn, rounded up */
#define DRAW_MAX		17
#define DRAW2_MAX		4			/* with poly_load under 4 */
#define FLOOR_MAX		9
#define FLOOR2_MAX		14
#define WALL_MAX		8
#define FAR_MAX			19			/* seen from above */
#define SEA_MAX			4
#define SEA_TEX			16			/* the frames of the sea's textures */
#define TEX_MAX			30
#define BOLT_MAX		20
#define BOLT_OUT		12			/* the first are on the outer fence */
#define BOLT_PART		4
#define BOLT_KIND		4			/* the models of a part */
#define BOLT_FLARE		30			/* the frames its flare shows, and its parts flicker */
#define SMOKE_TIME		30
#define FLASH_TIME		20
#define CHIP_MAX		7
#define SPARK_MAX		240
#define SPARK_TIME		50
#define SPARK_KIND		8
#define BURST_WAIT_TIME	50			/* the fog closes in ten frames, and opens in the last thirty */
#define BURST_TIME		90			/* burst.time, once it bursts */

/* what of the sky and the sea scrolls: uv_step */
#define UV_SKY			0
#define UV_SEA			1
#define UV_CLOUD		2
#define UV_MAX			3

/* burst.state */
#define BURST_NONE		0
#define BURST_NEW		1			/* a fighter touches the fence this frame */
#define BURST_WAIT		2
#define BURST_ON		3
#define BURST_END		4

#define FOG_COLOR		0xFFEFFFDF
#define FOG_BLACK		0xFF000000

/* a frame, for the replay */
typedef struct REC {
	Uint16	wait;			/* 0x0: burst_wait */
	Uint8	part;			/* 0x2: stg_part_now */
	Uint8	who;			/* 0x3: the player thrown at the fence, 1 or 2 */
} REC;

typedef struct BURST {
	VECTOR	pos;			/* 0x00 */
	Float	unk_0C, unk_10;	/* 0xC: set, not read */
	Uint16	smoke;			/* 0x14: frames of the smoke left */
	Uint16	unk_16;			/* not used */
	Uint16	ang;			/* 0x18: the way it goes */
	Uint16	time;			/* 0x1A */
	Uint8	state;			/* 0x1C */
} BURST;

/* a piece of a bolt */
typedef struct BOLT_LINE {
	Float	y;				/* 0x0: how far up its end is from its start */
	Float	alpha;			/* 0x4 */
	Uint8	no;				/* 0x8: its model, of bolt_no */
	Uint8	flip;			/* 0x9 */
	Uint16	time;			/* 0xA */
} BOLT_LINE;

typedef struct BOLT {
	VECTOR	a, b;			/* 0x00: from one post to the next */
	Uint16	time;			/* 0x18: frames left; its flare shows in the last BOLT_FLARE */
	BOLT_LINE	line[BOLT_PART];	/* 0x1C */
} BOLT;

/* a spark that falls */
typedef struct SPARK {
	VECTOR	pos;			/* 0x00 */
	VECTOR	v;				/* 0x0C */
	Float	w, h;			/* 0x18 */
	Float	alpha;			/* 0x20 */
	Uint16	max;			/* 0x24: how long it is seen */
	Uint16	time;			/* 0x26: frames left; not seen until max */
	Uint8	no;				/* 0x28 */
} SPARK;

/* a streak, from pos towards end */
typedef struct CHIP {
	VECTOR	pos;			/* 0x00 */
	VECTOR	end;			/* 0x0C */
	VECTOR	v;				/* 0x18: the end's */
	Float	len;			/* 0x24 */
	Float	alpha;			/* 0x28 */
	Float	fade;			/* 0x2C */
	Uint16	time;			/* 0x30 */
} CHIP;

/* a colour, as one word or by its parts */
typedef union COLOR_B {
	Uint32	color;
	struct {
		Uint8	b, g, r, a;
	} c;
} COLOR_B;

typedef struct POS_XZ {
	Float	x, z;
} POS_XZ;

typedef struct TURBINE {
	VECTOR	pos;			/* 0x00 */
	VECTOR	light;			/* 0x0C */
	Uint16	ang;			/* 0x18 */
} TURBINE;

/* the lines from the camera to the fighters */
typedef struct WIN_LINE {
	VECTOR	cam;			/* 0x00 */
	VECTOR	line[PL_MAX];	/* 0x0C */
	Float	z[PL_MAX];		/* 0x24: how far off each is */
} WIN_LINE;

static REC rec[REC_MAX] ;
static REC *rec_now ;					/* the frame a replay shows */
static Uint16 rec_no ;					/* the next to write */
static Uint16 rec_last ;				/* where the replay was a frame before */
#pragma aligndata8( stg05_mtx, bolt_mtx )
static MATRIX stg05_mtx ;
static MATRIX bolt_mtx ;
static BOLT bolt[BOLT_MAX] ;
static Sint32 bolt_cnt ;
static Sint32 flash_time ;
static BURST burst ;
static Float burst_floor ;				/* the floor's height below the burst */
static Uint16 burst_wait ;				/* until the bolts run again */
static Uint8 burst_in ;					/* 1, at the middle's panels */
static Sint32 sea_ang ;				/* turned each frame, never read */
static Uint32 tex_tmp[TEX_MAX] ;
static Uint32 tex_sea[SEA_TEX] ;
static Sint32 sea_cnt ;
static Sint32 lamp_cnt ;
static STG_UV uv_step[UV_MAX] ;
static STG_UV uv_sky[SKY_MAX] ;
static STG_UV uv_cloud[SKY_MAX] ;
static Sint32 turbine_ang[TURBINE_MAX] ;
static Sint32 **stg05_obj ;
Uint8 unk_0C273B54[5] ;					/* never used */
static Uint8 hall_on[HALL_MAX] ;		/* 0, it stands before the camera */
static SPARK spark[SPARK_MAX] ;
static CHIP chip[CHIP_MAX] ;
static Uint8 fence_on[FENCE_MAX] ;		/* 0, it stands before the camera */

/* the models of the stage's file that are drawn by name */
enum {
	OBJ_STREAK,					/* a burst's, */
	OBJ_WAVE,					/* and its ring on the floor */
	OBJ_SEA_TEX = 7,			/* what holds the sea's textures */
	OBJ_GLINT = 64,				/* the light on the floor's rim */
	OBJ_HALL = 73,				/* the middle's ring of floor, from far off, and what is inside it */
	OBJ_HALL_FLOOR,
	OBJ_SEA_NEAR = 92,
	OBJ_SEA_FAR,
	OBJ_BLADES = 134,			/* a turbine's */
	OBJ_FLASH = 214,
	OBJ_BOLT_FLARE = 223
} ;

/* the frame each strip of the sea's model has the texture of, from 1 */
static Sint32 sea_frame[SEA_TEX] = { 3, 4, 5, 6, 7, 8, 10, 11, 12, 13, 14, 15, 16, 1, 2, 9 } ;

/* the posts of the outer fence, */
static POS_XZ fence_pos[FENCE_MAX] = {
	{ -2.133975f, -16.570213f },
	{ -6.28115f, -15.456047f },
	{ -10.00029f, -13.288568f },
	{ -13.037912f, -10.215508f },
	{ -15.187027f, -6.446277f },
	{ -16.301174f, -2.237727f },
	{ -16.570213f, 2.133967f },
	{ -15.456042f, 6.281159f },
	{ -13.288571f, 10.000285f },
	{ -10.215513f, 13.037909f },
	{ -6.446263f, 15.187033f },
	{ -2.237732f, 16.301172f },
	{ 2.133963f, 16.570213f },
	{ 6.281158f, 15.456042f },
	{ 10.000281f, 13.288574f },
	{ 13.037905f, 10.215516f },
	{ 15.187027f, 6.446275f },
	{ 16.301172f, 2.237738f },
	{ 16.570215f, -2.133957f },
	{ 15.456047f, -6.281146f },
	{ 13.288577f, -10.000278f },
	{ 10.215521f, -13.037901f },
	{ 6.44628f, -15.187024f },
	{ 2.237743f, -16.301174f },
} ;

/* and of the middle's */
static POS_XZ hall_pos[HALL_MAX] = {
	{ -3.2f, -6.15f },
	{ -5.9f, -3.0f },
	{ -5.9f, 3.0f },
	{ -3.2f, 6.15f },
	{ 3.2f, 6.15f },
	{ 5.9f, 3.0f },
	{ 5.9f, -3.0f },
	{ 3.2f, -6.15f },
} ;

static VECTOR window_pos[WINDOW_MAX] = {
	{ -5.900001f, -1.5305f, -2.999997f },
	{ -5.900001f, -1.5305f, 2.999997f },
	{ 5.899999f, -1.5305f, -3.000002f },
	{ 5.899999f, -1.5305f, 3.000002f },
} ;

static TURBINE turbine[TURBINE_MAX] = {
	{ { -0.239f, 5.5f, -28.9f }, { -0.644f, 0.741f, -0.19f }, 0xA71D },
	{ { 36.048f, 5.5f, -26.0f }, { 0.338f, 0.707f, 0.621f }, 0xA71D },
	{ { 26.51f, 5.5f, -3.3f }, { 0.338f, 0.707f, 0.621f }, 0x98E4 },
	{ { 79.683f, 5.5f, 43.0f }, { 0.338f, 0.707f, 0.621f }, 0x98E4 },
	{ { 5.015f, 5.5f, 22.89f }, { -0.637f, 0.098f, -0.764f }, 0x98E4 },
} ;

static Float bolt_y[3] = { -1.5f, -1.9f, -2.3f } ;

/* the models the lights are worked out for */
static Sint32 pre_no2[PRE_MAX2] = { 121, 122, 123, 124 } ;

static Sint32 pre_no[PRE_MAX] = {
	64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83,
	84, 85, 86, 87, 88, 89, 90, 91, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114, 115,
	116, 117, 118, 119, 120, 135, 137, 138, 140, 142, 143, 145, 146, 148, 150, 151, 153, 155, 156, 157,
	158, 159, 160, 161, 162, 163, 164, 165, 166, 167, 168, 175, 176, 177, 178, 179, 180, 181, 182,
} ;

static Sint32 bolt_no[BOLT_KIND] = { 215, 216, 217, 218 } ;

static Sint32 draw_no[DRAW_MAX] = { 104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114, 115, 116, 117, 118, 119, 120 } ;

static Sint32 draw_no2[DRAW2_MAX] = { 121, 122, 123, 124 } ;

static Sint32 turbine_no[TURBINE_MAX] = { 2, 3, 4, 5, 6 } ;

static Sint32 floor_no[FLOOR_MAX] = { 83, 84, 85, 86, 87, 88, 89, 90, 91 } ;

static Sint32 fence_no[FENCE_MAX] = {
	16, 18, 20, 22, 24, 26, 28, 30, 32, 34, 36, 38, 40, 42, 44, 46, 48, 50, 52, 54,
	56, 58, 60, 62,
} ;

/* the same, to be seen through */
static Sint32 fence_no2[FENCE_MAX] = {
	17, 19, 21, 23, 25, 27, 29, 31, 33, 35, 37, 39, 41, 43, 45, 47, 49, 51, 53, 55,
	57, 59, 61, 63,
} ;

static Sint32 sea_no[SEA_MAX] = { 94, 95, 96, 97 } ;

static Sint32 cloud_no[SKY_MAX] = { 103, 102, 101, 100, 99, 98 } ;

static Sint32 sky_no[SKY_MAX] = { 169, 170, 171, 172, 173, 174 } ;

static Sint32 hall_no[HALL_MAX] = { 65, 66, 67, 68, 69, 70, 71, 72 } ;

static Sint32 lamp_no[8] = { 8, 9, 10, 11, 12, 13, 14, 15 } ;

static Sint32 wall_no[WALL_MAX] = { 136, 139, 141, 144, 147, 149, 152, 154 } ;

static Sint32 window_no[WINDOW_MAX] = { 137, 142, 150, 155 } ;

static Sint32 floor_no2[FLOOR2_MAX] = { 135, 138, 140, 143, 145, 146, 148, 151, 153, 175, 176, 177, 178, 133 } ;

static Sint32 far_no[FAR_MAX] = { 64, 156, 157, 158, 159, 160, 161, 162, 163, 164, 165, 166, 167, 168, 179, 180, 181, 182, 133 } ;

/* the smoke's models, by the frame */
static Sint32 smoke_no[SMOKE_TIME] = {
	183, 194, 199, 200, 201, 202, 203, 204, 205, 184, 185, 186, 186, 187, 187, 188, 188, 189, 189, 190,
	190, 191, 191, 192, 192, 193, 195, 196, 197, 198,
} ;

static Sint32 spark_no[SPARK_KIND] = {
	206, 207, 208, 209, 210, 211,
	212, 213,
} ;

/* the panels before the camera, from 1, by the eight ways it can stand */
static Sint8 hall_off[HALL_MAX][3] = {
	{ 5, 0, 0 },
	{ 5, 6, 7 },
	{ 7, 0, 0 },
	{ 1, 7, 8 },
	{ 1, 0, 0 },
	{ 1, 2, 3 },
	{ 3, 0, 0 },
	{ 3, 4, 5 },
} ;
static void fog_main( void ) ;
static Uint32 color_mix( Uint32 a, Uint32 b, Uint16 max, Uint16 n ) ;
static void sea_move( void ) ;
static void sky_draw( void ) ;
static void cloud_draw( void ) ;
static void hall_draw( void ) ;
static void bolt_main( void ) ;
static void bolt_draw( BOLT *p, Sint32 no ) ;
static void bolt_flare( BOLT *p ) ;
static void bolt_set( BOLT *p, Sint32 no ) ;
static void bolt_move( BOLT *p ) ;
static void burst_replay( void ) ;
static void burst_ck( void ) ;
static void burst_main( void ) ;
static void smoke_draw( void ) ;
static void flash_draw( void ) ;
static void wave_draw( void ) ;
static void chip_init( void ) ;
static void chip_main( void ) ;
static void spark_init( void ) ;
static void spark_main( void ) ;
static void line_get( WIN_LINE *p ) ;
static Float window_alpha( WIN_LINE *p, VECTOR *pos ) ;
static void fence_ck( void ) ;
static Uint8 fence_front( Sint32 no ) ;
static void turbine_draw( void ) ;
static void stg_spot_init( void ) ;

void stg05_init( Sint32 slot )
{
	Sint32 i ;
	Sint32 *no ;
	REC *r ;
	BOLT *b ;
	Sint32 *obj ;
	STG_STRIP *p, *s ;
	STG_UV *uv ;
	VECTOR v ;

	stg05_obj = &stg_obj[slot][0] ;
	if( fight_stat != FS_REPLAY ) {
		r = rec ;
		i = REC_MAX ;
		while( i ) {
			r->wait = 0 ;
			r->part = 0 ;
			r->who = 0 ;
			r ++ ;
			i -- ;
		}
		rec_no = 0 ;
	}
	burst.state = BURST_NONE ;
	burst.time = 0 ;
	burst_wait = 0 ;
	burst_in = 0 ;
	b = bolt ;
	i = BOLT_MAX ;
	while( i ) {
		b->time = 0 ;
		b ++ ;
		i -- ;
	}
	bolt_cnt = 0 ;
	sea_ang = 0x1000 ;
	STG_TEX_GET( stg05_obj[OBJ_SEA_TEX], tex_tmp ) ;
	for( i = 0 ; i < SEA_TEX ; i ++ ) tex_sea[sea_frame[i] - 1] = tex_tmp[i] ;
	for( i = 0 ; i < UV_MAX ; i ++ ) {
		uv_step[i].u = 0.0f ;
		uv_step[i].v = 0.0f ;
	}
	for( i = 0 ; i < TURBINE_MAX ; i ++ ) turbine_ang[i] = nlRand() << 1 ;
	sea_cnt = 0 ;
	lamp_cnt = 0 ;
	STG_LIGHT_INIT( 0.6f, 0x2000, 0x1450, 1.0f, 1.0f, 1.0f ) ;
	uv = uv_sky ;
	i = SKY_MAX ;
	while( i ) {
		uv->u = 0.0f ;
		uv->v = 0.0f ;
		uv ++ ;
		i -- ;
	}
	uv = uv_cloud ;
	i = SKY_MAX ;
	while( i ) {
		uv->u = 0.0f ;
		uv->v = 0.0f ;
		uv ++ ;
		i -- ;
	}
	no = sea_no ;
	i = SEA_MAX ;
	while( i ) {
		obj_blend_set( stg05_obj[*no], BLEND_COLOR, BLEND_COLOR ) ;
		obj_shadow_set( stg05_obj[*no ++], 0 ) ;
		i -- ;
	}
	no = cloud_no ;
	i = SKY_MAX ;
	while( i ) {
		obj_blend_set( stg05_obj[*no ++], BLEND_COLOR, BLEND_COLOR ) ;
		i -- ;
	}
	obj_blend_set( stg05_obj[OBJ_SEA_NEAR], BLEND_COLOR, BLEND_COLOR ) ;
	obj_blend_set( stg05_obj[OBJ_SEA_FAR], BLEND_COLOR, BLEND_COLOR ) ;
	obj_blend_set( stg05_obj[OBJ_GLINT], BLEND_SRC_ALPHA, BLEND_ONE ) ;
	stg_spot_init() ;
}

/* give a model of the sea this frame's texture. Uses obj, p, s and adr. */
#define SEA_TEX_SET( model ) \
	obj = ( model ) ; \
	p = OBJ_STRIP( obj ) ; \
	while( p->pcw ) { \
		s = p ; \
		p = s + 1 ; \
		adr = tex_sea[sea_cnt / 4] ; \
		STG_TEX_SET( s, adr ) ; \
		STG_STRIP_SKIP( p, s ) ; \
	}

void stg05_main( Sint32 slot )
{
	Sint32 i ;
	Sint32 *no, *no2 ;
	Uint8 *on ;
	Sint32 *obj ;
	STG_STRIP *p, *s ;
	Uint32 adr ;
	VECTOR *pos ;
	Float alpha ;
	WIN_LINE line ;
	VECTOR light ;

	nlObjPutSetVtxColorMode( 1 ) ;
	stg05_obj = &stg_obj[slot][0] ;
	stg_light_put() ;
	nlPushMatrix( NULL ) ;
	mtx_load_d( &view_mtx ) ;
	nlTranslate( 0.0f, 1.0f, 0.0f ) ;
	mtx_store_d( &stg05_mtx ) ;
	if( fight_stat != FS_REPLAY ) {
		burst_ck() ;
		rec[rec_no].part = stg_part_now ;
		rec_no = ( rec_no + 1 ) % REC_MAX ;
	}
	else {
		rec_now = &rec[( rec_no + replay_frame ) % REC_MAX] ;
		stg_part_now = rec_now->part ;
		burst_replay() ;
	}
	if( stg_part_now ) burst_main() ;
	mtx_load_d( &stg05_mtx ) ;
	sky_draw() ;
	fence_ck() ;
	on = fence_on ;
	no = fence_no ;
	no2 = fence_no2 ;
	i = FENCE_MAX ;
	while( i ) {
		if( *on ) obj_put( stg05_obj[*no] ) ;
		else obj_put_a( stg05_obj[*no2], 0.3f ) ;
		on ++, no ++, no2 ++ ;
		i -- ;
	}
	hall_draw() ;
	if( stg_part_now ) {
		OBJ_LIST_PUT( obj_put, stg05_obj, floor_no2, FLOOR2_MAX ) ;
		OBJ_LIST_PUT( obj_put, stg05_obj, floor_no, FLOOR_MAX ) ;
		light.x = 0.84f ;
		light.y = 0.29f ;
		light.z = -0.458f ;
		stg_light_set( &light ) ;
		OBJ_LIST_PUT( obj_put, stg05_obj, wall_no, WALL_MAX ) ;
		stg_light_put() ;
		line_get( &line ) ;
		no = window_no ;
		pos = window_pos ;
		nlObjPutSetVtxColorMode( 0 ) ;
		i = WINDOW_MAX ;
		while( i ) {
			alpha = window_alpha( &line, pos ) ;
			if( alpha != 1.0f ) obj_put_a( stg05_obj[*no ++], alpha ) ;
			else obj_put( stg05_obj[*no ++] ) ;
			pos ++ ;
			i -- ;
		}
		nlObjPutSetVtxColorMode( 1 ) ;
	}
	else {
		OBJ_LIST_PUT( obj_put, stg05_obj, far_no, FAR_MAX ) ;
		obj_put( stg05_obj[OBJ_HALL_FLOOR] ) ;
	}
	if( !stg_part_now ) obj_put( stg05_obj[lamp_no[lamp_cnt >> 1]] ) ;
	mtx_load_d( &stg05_mtx ) ;
	obj_put_lit( stg05_obj[OBJ_SEA_NEAR] ) ;
	obj_put( stg05_obj[OBJ_SEA_FAR] ) ;
	OBJ_LIST_PUT( obj_put, stg05_obj, draw_no, DRAW_MAX ) ;
	if( poly_load < 4 ) {
		OBJ_LIST_PUT( obj_put, stg05_obj, draw_no2, DRAW2_MAX ) ;
	}
	nlTranslate( 0.0f, -3.1f, 0.0f ) ;
	no = sea_no ;
	i = SEA_MAX ;
	while( i ) {
		SEA_TEX_SET( stg05_obj[*no ++] ) ;
		i -- ;
	}
	no = cloud_no ;
	i = SKY_MAX ;
	while( i ) {
		SEA_TEX_SET( stg05_obj[*no ++] ) ;
		i -- ;
	}
	SEA_TEX_SET( stg05_obj[OBJ_SEA_NEAR] ) ;
	sea_move() ;
	no = sea_no ;
	obj_put_lit( stg05_obj[*no ++] ) ;
	i = SEA_MAX - 1 ;
	while( i ) {
		obj_put( stg05_obj[*no ++] ) ;
		i -- ;
	}
	cloud_draw() ;
	turbine_draw() ;
	if( stg_part_now && !burst_wait ) bolt_main() ;
	nlPopMatrix( 1 ) ;
	if( !game_hold ) {
		fog_main() ;
		if( ++ sea_cnt >= SEA_TEX * 4 ) sea_cnt = 0 ;
		lamp_cnt ++ ;
		if( lamp_cnt >= 16 ) lamp_cnt = 0 ;
		for( i = 0 ; i < TURBINE_MAX ; i ++ ) turbine_ang[i] += 0x100 ;
	}
}

/* the fog, which closes in black for a burst and opens again */
static void fog_main( void )
{
	Sint32 i, n ;
	Sint32 start, end ;
	Float *p ;

	fog_busy = 1 ;
	end = 15 ;
	start = 0 ;
	fog_density = 6098.0f ;
	fog_color = FOG_COLOR ;
	if( burst_wait ) {
		if( burst_wait < 30 ) {
			end = burst_wait * ( 128 - 15 ) / 30 + 15 ;
			start = 0 ;
			fog_density = fog_density + ( 6000.0f - fog_density ) * burst_wait * ( 1.0f / 30 ) ;
			fog_color = color_mix( FOG_COLOR, FOG_BLACK, 30, burst_wait ) ;
		}
		else if( burst_wait < 40 ) {
			end = 128 ;
			start = 0 ;
			fog_density = 6000.0f ;
			fog_color = FOG_BLACK ;
		}
		else {
			n = BURST_WAIT_TIME - burst_wait ;
			end = n * ( 128 - 15 ) / 10 + 15 ;
			start = -( n * start ) / 10 ;		/* 0, as it was */
			fog_density = fog_density + ( 6000.0f - fog_density ) * n * ( 1.0f / 10 ) ;
			fog_color = color_mix( FOG_COLOR, FOG_BLACK, 10, n ) ;
		}
	}
	p = fog_table ;
	for( i = 0 ; i < start ; i ++, p ++ ) *p = 1.0f ;
	for( i = start ; i < end ; i ++, p ++ ) *p = 1.0f - ( i - start ) / ( Float )( end - start ) ;
	for( i = end ; i < FOG_TBL_MAX ; i ++, p ++ ) *p = 0.0f ;
	fog_busy = 0 ;
}

/* the colour n steps of max from a to b */
static Uint32 color_mix( register Uint32 a, Uint32 b, Uint16 max, Uint16 n )
{
	COLOR_B c1, c2 ;
	COLOR_B *p, *q ;
	Uint16 d ;

	p = &c1 ;
	p->color = a ;
	q = &c2 ;
	q->color = b ;
	d = ( Sint16 )( q->c.b - p->c.b ) / max ;
	q->c.b = ( d = d * n ) + p->c.b ;
	d = ( Sint16 )( q->c.g - p->c.g ) / max ;
	q->c.g = ( d = d * n ) + p->c.g ;
	d = ( Sint16 )( q->c.r - p->c.r ) / max ;
	q->c.r = ( d = d * n ) + p->c.r ;
	d = ( Sint16 )( q->c.a - p->c.a ) / max ;
	q->c.a = ( d = d * n ) + p->c.a ;
	return q->color ;
}

/* move a texture's place, and give the step its vertices take: past 2 it goes back by the whole part */
static void uv_move( Float u, Float v, STG_UV *uv, STG_UV *d )
{
	uv->u += u ;
	uv->v += v ;
	d->u = uv->u > 0.0f ? uv->u : -uv->u + 0.0f ;
	d->v = uv->v > 0.0f ? uv->v : -uv->v + 0.0f ;
	if( d->u > 2.0f ) {
		d->u = -( Sint32 )uv->u ;
		uv->u = nlFraction( uv->u ) ;
		d->u += u ;
	}
	else d->u = u ;
	if( d->v > 2.0f ) {
		d->v = -( Sint32 )uv->v ;
		uv->v = nlFraction( uv->v ) ;
		d->v += v ;
	}
	else d->v = v ;
}

/* add to the place in the texture of each of a model's vertices */
static void obj_uv_add( Sint32 *obj, STG_UV *uv )
{
	Sint32 n ;
	Sint32 k ;
	STG_FLAG_F *p ;
	Sint32 *q ;

	q = obj + OBJ_HEAD ;
	while( ( n = *q ) != 0 ) {
		if( n < 0 ) {
			q += STRIP_HEAD ;
			continue ;
		}
		k = q[1] ;
		if( n & RUN_TRI ) k = k * 3 ;
		q += RUN_HEAD ;
		for( ; k ; k -- ) {
			if( *q & VTX_WHOLE ) {
				p = VTX_WORD( q, VTX_U ) ;
				q += VTX_SIZE ;
				p->f += uv->u ;
				p ++ ;
				p->f += uv->v ;
				p->flag |= 1 ;
			}
			else q += VTX_REF ;
		}
	}
}

/* uv_move once more, for the sea */
#define UV_MOVE( uv, d, u_add, v_add ) \
	uv.u += ( u_add ) ; \
	uv.v += ( v_add ) ; \
	d.u = uv.u > 0.0f ? uv.u : -uv.u + 0.0f ; \
	d.v = uv.v > 0.0f ? uv.v : -uv.v + 0.0f ; \
	if( d.u > 2.0f ) { \
		d.u = -( Sint32 )uv.u ; \
		uv.u = nlFraction( uv.u ) ; \
		d.u += ( u_add ) ; \
	} \
	else d.u = ( u_add ) ; \
	if( d.v > 2.0f ) { \
		d.v = -( Sint32 )uv.v ; \
		uv.v = nlFraction( uv.v ) ; \
		d.v += ( v_add ) ; \
	} \
	else d.v = ( v_add )

static void sea_move( void )
{
	Sint32 *no ;
	Sint32 i ;
	STG_UV d ;

	UV_MOVE( uv_step[UV_SEA], d, 0.0f, -0.002f ) ;
	no = sea_no ;
	i = SEA_MAX ;
	while( i ) {
		obj_uv_add( stg05_obj[*no ++], &d ) ;
		i -- ;
	}
	sea_ang += 0x10 ;
}

/* move the texture's places of the six models round the sky. Past 2 the whole part is added once more, where
   uv_move takes it off: a slip, but the steps uv_move gives (d) hardly let one get there. Uses d, and uv, i and q
   as set before it. */
#define UV_STEP()	uv->u += d.u, uv->v += d.v
#define UV_ADD() \
	while( i ) { \
		UV_STEP() ; \
		q->u = uv->u > 0.0f ? uv->u : -uv->u + 0.0f ; \
		q->v = uv->v > 0.0f ? uv->v : -uv->v + 0.0f ; \
		if( q->u > 2.0f ) uv->u -= -( Sint32 )uv->u ; \
		if( q->v > 2.0f ) uv->v -= -( Sint32 )uv->v ; \
		uv ++ ; \
		i -- ; \
	}

/* the sky: the two models of its six the camera looks at, or all of them */
static void sky_draw( void )
{
	Sint32 i, n, k ;
	Sint32 *no ;
	STG_UV *uv ;
	STG_UV d, t ;
	STG_UV *q ;

	uv_move( 0.0f, -1.0f / 1440, &uv_step[UV_SKY], &d ) ;
	q = &t ;
	i = SKY_MAX ;
	uv = uv_sky ;
	UV_ADD() ;
	if( fight_stat != FS_START && fight_stat != FS_RESULT && cam_fov < 45.0f && !conte_on ) {
		n = ( Uint16 )cam_ang_y / SKY_STEP ;
		k = ( SKY_MAX - n ) % SKY_MAX ;
		no = &sky_no[k] ;
		obj_uv_add( stg05_obj[*no], &uv_sky[k] ) ;
		uv_sky[k].u = 0.0f ;
		uv_sky[k].v = 0.0f ;
		obj_put_lit( stg05_obj[*no] ) ;
		k = SKY_MAX - 1 - n ;
		no = &sky_no[k] ;
		obj_uv_add( stg05_obj[*no], &uv_sky[k] ) ;
		uv_sky[k].u = 0.0f ;
		uv_sky[k].v = 0.0f ;
		obj_put( stg05_obj[*no] ) ;
	}
	else {
		uv = uv_sky ;
		no = sky_no ;
		i = SKY_MAX ;
		while( i ) {
			obj_uv_add( stg05_obj[*no], uv ) ;
			obj_put_lit( stg05_obj[*no ++] ) ;
			uv->u = 0.0f ;
			uv->v = 0.0f ;
			uv ++ ;
			i = i - 1 ;
		}
	}
}

/* and the clouds: three of the six */
static void cloud_draw( void )
{
	Sint32 i, n, k ;
	Sint32 *no ;
	STG_UV *uv ;
	STG_UV d, t ;
	STG_UV *q ;

	uv_move( 0.0f, -0.002f, &uv_step[UV_CLOUD], &d ) ;
	uv = uv_cloud ;
	i = SKY_MAX ;
	q = &t ;
	UV_ADD() ;
	if( cam_fov < 45.0f ) {
		n = ( Uint16 )( cam_ang_y + 0xEAAB ) / SKY_STEP ;		/* half of one back */
		no = &cloud_no[n] ;
		obj_uv_add( stg05_obj[*no], &uv_cloud[n] ) ;
		uv_cloud[n].u = 0.0f ;
		uv_cloud[n].v = 0.0f ;
		obj_put_lit( stg05_obj[*no] ) ;
		k = ( n + 1 ) % SKY_MAX ;
		no = &cloud_no[k] ;
		obj_uv_add( stg05_obj[*no], &uv_cloud[k] ) ;
		uv_cloud[k].u = 0.0f ;
		uv_cloud[k].v = 0.0f ;
		obj_put( stg05_obj[*no] ) ;
		k = ( n + SKY_MAX - 1 ) % SKY_MAX ;
		no = &cloud_no[k] ;
		obj_uv_add( stg05_obj[*no], &uv_cloud[k] ) ;
		uv_cloud[k].u = 0.0f ;
		uv_cloud[k].v = 0.0f ;
		obj_put( stg05_obj[*no] ) ;
	}
	else {
		no = cloud_no ;
		i = SKY_MAX ;
		uv = uv_cloud ;
		while( i ) {
			obj_uv_add( stg05_obj[*no], uv ) ;
			obj_put_lit( stg05_obj[*no ++] ) ;
			if( 0 ) no ++ ;		/* a guess; forced */
			uv->u = 0.0f ;
			uv->v = 0.0f ;
			uv ++ ;
			i = i - 1 ;
		}
	}
}

/* the panels of the middle, but those the camera stands behind */
static void hall_draw( void )
{
	Sint32 i, way ;		/* 0, inside them; then round from 1 */
	Sint32 *no ;
	Uint8 *p ;
	Sint8 *q ;

	if( stg_part_now ) {
		if( cam_z < -6.0f ) {
			if( cam_x < -6.0f ) way = 8 ;
			else if( cam_x < 6.0f ) way = 1 ;
			else way = 2 ;
		}
		else if( cam_z < 6.0f ) {
			if( cam_x < -6.0f ) way = 7 ;
			else if( cam_x < 6.0f ) way = 0 ;
			else way = 3 ;
		}
		else {
			if( cam_x < -6.0f ) way = 6 ;
			else if( cam_x < 6.0f ) way = 5 ;
			else way = 4 ;
		}
		p = hall_on ;
		i = HALL_MAX ;
		while( i ) {
			*p ++ = 1 ;
			i -- ;
		}
		no = hall_no ;
		if( way ) {
			q = hall_off[way - 1] ;
			i = 3 ;
			while( i ) {
				if( *q ) hall_on[*q - 1] = 0 ;
				q ++ ;
				i -- ;
			}
			p = hall_on ;
			for( i = HALL_MAX ; i ; i -- ) {
				if( *p ++ == 0 ) {
					no ++ ;
					continue ;
				}
				obj_put( stg05_obj[*no ++] ) ;
			}
		}
		else {
			i = HALL_MAX ;
			while( i ) {
				obj_put( stg05_obj[*no ++] ) ;
				i -- ;
			}
		}
	}
	else obj_put( stg05_obj[OBJ_HALL] ) ;
}

/* move the bolts, and draw every other one, by turns */
static void bolt_main( void )
{
	BOLT *p ;
	Sint32 i ;

	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	fade_color_set( 1.0f, 1.0f, 1.0f ) ;
	if( !game_hold ) {
		p = bolt ;
		i = BOLT_MAX ;
		while( i ) {
			if( !p->time ) bolt_set( p, BOLT_MAX - i ) ;
			else {
				if( p->time < BOLT_FLARE ) bolt_move( p ) ;
				p->time -- ;
			}
			p ++ ;
			i -- ;
		}
	}
	p = bolt ;
	i = BOLT_MAX ;
	while( i ) {
		if( bolt_cnt & 1 ) {
			if( p->time ) bolt_draw( p, i ) ;
		}
		bolt_cnt ++ ;
		p ++ ;
		i -- ;
	}
	bolt_cnt ++ ;
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
}

/* a piece of a bolt from a to b, facing the middle */
static void bolt_line_put( VECTOR *a, VECTOR *b, BOLT_LINE *p )
{
	Float len, r ;
	VECTOR pos, d, n ;

	pos.x = ( a->x + b->x ) * 0.5f ;
	pos.y = ( a->y + b->y ) * 0.5f ;
	pos.z = ( a->z + b->z ) * 0.5f ;
	d.x = b->x - a->x ;
	n.x = -pos.x + 0.0f ;
	d.y = b->y - a->y ;
	n.y = -pos.y + 0.0f ;
	d.z = b->z - a->z ;
	n.z = -pos.z + 0.0f ;
	len = nlScalor( &d ) ;
	nlVoidUnitVector( &n ) ;
	r = 1.0f / len ;
	len *= 0.83333f ;
	d.x *= r ;
	if( len < 1.0f ) len = 1.0f ;
	d.y *= r ;
	d.z *= r ;
	nlUnitMatrix() ;
	mtx_store_d( &bolt_mtx ) ;
	bolt_mtx.axis.x.x = d.x ;
	bolt_mtx.axis.x.y = d.y ;
	bolt_mtx.axis.x.z = d.z ;
	if( p->flip ) bolt_mtx.axis.y.y *= -0.5f ;
	else bolt_mtx.axis.y.y *= 0.5f ;
	bolt_mtx.axis.z.x = n.x ;
	bolt_mtx.axis.z.y = n.y ;
	bolt_mtx.axis.z.z = n.z ;
	mtx_load_d( &stg05_mtx ) ;
	nlTranslateV( &pos ) ;
	mtx_mul_d( &bolt_mtx ) ;
	nlScale( len, 1.0f, 1.0f ) ;
	nl_scale_factor = len ;
	obj_put_lit_a( stg05_obj[bolt_no[p->no]], p->alpha ) ;
}

/* no counts down from BOLT_MAX */
static void bolt_draw( BOLT *p, Sint32 no )
{
	Sint32 i ;
	BOLT_LINE *l ;
	VECTOR pos, next, d ;

	if( no > BOLT_MAX - BOLT_OUT && !fence_on[( no - ( BOLT_MAX - BOLT_OUT ) ) * 2 - 1] ) return ;
	d.x = ( p->b.x - p->a.x ) * 0.25f ;
	d.y = 0.0f ;
	d.z = ( p->b.z - p->a.z ) * 0.25f ;
	pos.x = p->a.x ;
	pos.y = p->a.y ;
	pos.z = p->a.z ;
	l = p->line ;
	i = BOLT_PART ;
	while( i ) {
		next.x = pos.x + d.x ;
		next.y = pos.y + l->y ;
		next.z = pos.z + d.z ;
		bolt_line_put( &pos, &next, l ) ;
		pos = next ;
		l ++ ;
		i -- ;
	}
	if( no > BOLT_MAX - BOLT_OUT ) bolt_flare( p ) ;
}

static void bolt_flare( BOLT *p )
{
	Float a, scale ;

	if( p->time <= BOLT_FLARE ) {
		if( p->time > 15 ) a = 0.99f ;
		else a = p->time * ( 0.99f * ( 1.0f / 15 ) ) ;
		scale = 0.6f + nlRandom() * 0.2f ;
		mtx_load_d( &stg05_mtx ) ;
		nlTranslate( p->a.x, p->a.y, p->a.z ) ;
		mtx_rot_y( cam_ang_y ) ;
		mtx_rot_x( -cam_ang_x ) ;
		mtx_scale_xy( scale, scale ) ;
		obj_put_lit_a( stg05_obj[OBJ_BOLT_FLARE], a ) ;
	}
}

/* one time in twelve it doesn't start */
static void bolt_set( BOLT *p, Sint32 no )
{
	Sint32 i, flip, ang ;
	BOLT_LINE *l ;
	POS_XZ *q ;

	if( nlRand() % 12 == 0 ) return ;
	flip = nlRand() & 1 ;
	if( no < BOLT_OUT ) {
		no <<= 1 ;
		ang = no * FENCE_STEP + DEG( 285 ) ;
		p->a.x = fsca_cos( ang ) * FENCE_R ;
		p->a.y = bolt_y[nlRand() % 3] ;
		p->a.z = fsca_sin( ang ) * FENCE_R ;
		if( !flip ) ang += FENCE_STEP ;
		else ang -= FENCE_STEP ;
		p->b.x = fsca_cos( ang ) * FENCE_R ;
		p->b.y = p->a.y ;
		p->b.z = fsca_sin( ang ) * FENCE_R ;
		p->time = BOLT_FLARE + nlRand() % 120 ;
		l = p->line ;
		i = BOLT_PART ;
		while( i ) {
			if( i == 1 ) l->y = 0.0f ;
			else l->y = ( nlRandom() - 0.5f ) * 0.4f ;
			l->alpha = 0.0f ;
			l->no = nlRand() % BOLT_KIND ;
			l->flip = flip ;
			l->time = i * 2 ;
			l ++ ;
			i -- ;
		}
	}
	else {
		no += -BOLT_OUT ;
		p->a.x = hall_pos[no].x ;
		p->a.y = bolt_y[nlRand() % 3] ;
		p->a.z = hall_pos[no].z ;
		no = ( no + 1 ) % HALL_MAX ;
		q = &hall_pos[no] ;
		p->b.x = q->x ;
		p->b.y = p->a.y ;
		p->b.z = q->z ;
		p->time = BOLT_FLARE + nlRand() % 120 ;
		flip = 0 ;
		l = p->line ;
		i = BOLT_PART ;
		while( i ) {
			if( i == 1 ) l->y = 0.0f ;
			else l->y = ( nlRandom() - 0.5f ) * 0.4f ;
			l->alpha = 0.0f ;
			l->no = nlRand() % BOLT_KIND ;
			l->flip = flip ;
			l->time = i * 2 ;
			l ++ ;
			i -- ;
		}
	}
}

/* the pieces flicker and jump; the last one ends at the height the bolt began at */
static void bolt_move( BOLT *p )
{
	Sint32 i ;
	BOLT_LINE *l ;
	Float y ;

	l = p->line ;
	y = 0.0f ;
	i = BOLT_PART ;
	while( i ) {
		if( l->time < 8 ) l->alpha = 0.0f ;
		else if( l->time < 15 ) l->alpha = 0.999f ;
		else if( l->time < 30 ) l->alpha = 0.999f - ( l->time - 15 ) * 0.0666f ;
		else l->alpha = 0.0f ;
		if( l->time < 15 ) {
			if( i == 1 ) l->y = y ;
			else l->y = ( nlRandom() - 0.5f ) * 0.4f ;
			l->no ++ ;
			if( l->no == BOLT_KIND ) l->no = 0 ;
		}
		y -= l->y ;
		l->time ++ ;
		l ++ ;
		i -- ;
	}
}

/* a burst where a fighter's middle is */
#pragma inline( burst_pos_set )
static void burst_pos_set( Sint32 pl )
{
	burst.pos.x = BODY_POS( pl )->x ;
	burst.pos.y = BODY_POS( pl )->y ;
	burst.pos.z = BODY_POS( pl )->z ;
}

/* the burst as it was in the frame a replay shows; its ring on the floor keeps the way and the height of the
   last one (burst.ang, burst_floor) */
static void burst_replay( void )
{
	blow_on = 0 ;
	if( replay_frame == ( rec_last + 1 ) % REC_MAX ) {
		if( rec_now->who == 1 ) {
			burst_pos_set( 0 ) ;
			burst.state = BURST_NEW ;
			blow_pos.x = burst.pos.x * 1.07f ;
			blow_pos.y = burst.pos.y ;
			blow_pos.z = burst.pos.z * 1.07f ;
			blow_on = 1 ;
		}
		else if( rec_now->who == 2 ) {
			burst_pos_set( 1 ) ;
			burst.state = BURST_NEW ;
			blow_pos.x = burst.pos.x * 1.07f ;
			blow_pos.y = burst.pos.y ;
			blow_pos.z = burst.pos.z * 1.07f ;
			blow_on = 1 ;
		}
	}
	if( rec_last == ( replay_frame + 1 ) % REC_MAX ) burst.state = BURST_NONE ;
	burst_wait = rec_now->wait ;
	rec_last = replay_frame ;
}

/* start a burst where a fighter is thrown at the fence, or at the middle's panels */
static void burst_ck( void )
{
	blow_on = 0 ;
	if( fight_stat == FS_RESULT && fight_stat_old != FS_RESULT && burst_wait == 0 ) burst.state = BURST_NONE ;
	if( fight_stat == FS_START && fight_stat_old != FS_START ) {
		burst.state = BURST_NONE ;
		burst.time = 0 ;
		burst_wait = 0 ;
	}
	rec[rec_no].wait = burst_wait ;
	if( pl_info[0].wall_touch == WT_BREAK || pl_info[0].slam == SLAM_WALL ) {
		burst_pos_set( 0 ) ;
		rec[rec_no].who = 1 ;
	}
	else if( pl_info[1].wall_touch == WT_BREAK || pl_info[1].slam == SLAM_WALL ) {
		burst_pos_set( 1 ) ;
		rec[rec_no].who = 2 ;
	}
	else {
		rec[rec_no].who = 0 ;
		return ;
	}
	if( 0.0f == burst.pos.x ) burst.ang = ( -nlArcTan2( burst.pos.z, 0.000001f ) - DEG( 90 ) ) & 0xFFFF ;
	else burst.ang = ( -nlArcTan2( burst.pos.z, burst.pos.x ) - DEG( 90 ) ) & 0xFFFF ;
	burst_floor = floor_y( burst.pos.x, burst.pos.z ) ;
	if( burst_floor < -1.75f ) burst_floor = -1.75f ;
	burst.state = BURST_NEW ;
	blow_pos.x = burst.pos.x * 1.07f ;
	blow_pos.y = burst.pos.y ;
	blow_pos.z = burst.pos.z * 1.07f ;
	blow_on = 1 ;
}

/* the burst, two frames after that, with its effects */
static void burst_main( void )
{
	Float len ;
	VECTOR v ;

	switch( burst.state ) {
	case BURST_NONE :
		break ;
	case BURST_NEW :
		burst.time = 2 ;
		burst.state = BURST_WAIT ;
		burst_wait = BURST_WAIT_TIME ;
		v.x = burst.pos.x ;
		v.y = 0.0f ;
		v.z = burst.pos.z ;
		len = nlScalor( &v ) ;
		stg_burst = STG_BURST_ON ;
		if( len > 10.0f ) burst_in = 0 ;
		else burst_in = 1 ;
		break ;
	case BURST_WAIT :
		if( !game_hold ) burst.time -- ;
		if( burst.time == 0 ) {
			burst.smoke = SMOKE_TIME ;
			burst.unk_0C = -0.15f ;
			burst.unk_10 = 0.99f ;
			burst.time = BURST_TIME ;
			burst.state = BURST_ON ;
			chip_init() ;
			spark_init() ;
			flash_time = FLASH_TIME ;
			snd_se( SE_BREAK ) ;
		}
		stg_burst = STG_BURST_ON ;
		break ;
	case BURST_ON :
		if( !game_hold ) {
			burst.time -- ;
			if( !burst.time ) burst.state = BURST_END ;
		}
		if( burst.time > 60 ) stg_burst = STG_BURST_ON ;
		break ;
	case BURST_END :
		break ;
	}
	if( burst.state == BURST_ON ) {
		if( burst.time ) {
			if( burst.time < BURST_TIME - 1 ) {
				if( burst.smoke ) smoke_draw() ;
			}
			flash_draw() ;
			chip_main() ;
			spark_main() ;
		}
	}
	if( fight_stat != FS_REPLAY && !game_hold ) {
		if( burst_wait ) burst_wait -- ;
	}
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
}

static void smoke_draw( void )
{
	Uint16 t ;
	Float y, a, r, len ;
	VECTOR pos, v ;

	nlObjPutSetTrnslMode( BLEND_INV_COLOR, BLEND_ONE ) ;
	t = burst.smoke ;
	y = -1.5f + ( SMOKE_TIME - t ) * ( 0.3f / SMOKE_TIME ) ;
	if( t < 20 ) a = t * 0.05f ;
	else a = 0.99f ;
	pos.x = burst.pos.x * 1.02f ;
	pos.y = burst.pos.y + y ;
	pos.z = burst.pos.z * 1.02f ;
	v.x = pos.x - cam_x ;
	v.y = pos.y - cam_y ;
	v.z = pos.z - cam_z ;
	len = nlScalor( &v ) ;
	r = ( len - 0.5f ) / len ;
	pos.x = cam_x + v.x * r ;
	pos.y = cam_y + v.y * r ;
	pos.z = cam_z + v.z * r ;
	mtx_load_d( &view_mtx ) ;
	nlTranslate( pos.x, pos.y, pos.z ) ;
	mtx_rot_y( cam_ang_y ) ;
	mtx_rot_x( -cam_ang_x ) ;
	mtx_scale_xy( 0.65f, 0.65f ) ;
	obj_put_lit_a( stg05_obj[smoke_no[SMOKE_TIME - t]], a ) ;
	wave_draw() ;
	if( !game_hold ) {
		if( burst.smoke ) burst.smoke -- ;
	}
}

static void flash_draw( void )
{
	Sint32 t ;
	Float scale, a, r, len ;
	VECTOR pos, v ;

	if( !game_hold ) {
		if( flash_time ) flash_time -- ;
	}
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	if( flash_time ) {
		t = FLASH_TIME - flash_time ;
		scale = 0.2f + ( t - 1 ) * 0.4f ;
		if( t < 3 ) a = 0.99f ;
		else a = 0.99f - ( t - 3 ) * ( 0.99f * ( 1.0f / 12 ) ) ;
		v.x = burst.pos.x - cam_x ;
		v.y = burst.pos.y - cam_y + 0.3f ;
		v.z = burst.pos.z - cam_z ;
		len = nlScalor( &v ) ;
		r = 0.45f / len ;
		pos.x = cam_x + v.x * r ;
		pos.y = cam_y + v.y * r ;
		pos.z = cam_z + v.z * r ;
		mtx_load_d( &view_mtx ) ;
		nlTranslate( pos.x, pos.y, pos.z ) ;
		mtx_rot_y( cam_ang_y ) ;
		mtx_rot_x( -cam_ang_x ) ;
		mtx_scale_xy( scale, scale ) ;
		scale_set( 20.0f ) ;
		obj_put_lit_a( stg05_obj[OBJ_FLASH], a ) ;
	}
}

/* the ring that spreads on the floor */
static void wave_draw( void )
{
	Sint32 t, ang ;
	Float scale, a ;

	t = -burst.smoke + SMOKE_TIME ;
	if( t < 10 ) scale = 1.0f + t * 0.16f ;
	else scale = 2.5f ;
	if( t < 10 ) a = 0.99f ;
	else if( t < 30 ) a = 0.99f - ( t - 10 ) * ( 0.99f / 20 ) ;
	else a = 0.0f ;
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	mtx_load_d( &view_mtx ) ;
	nlTranslate( burst.pos.x * 1.08f, burst_floor, burst.pos.z * 1.08f ) ;
	if( !burst_in ) mtx_rot_y( burst.ang ) ;
	else mtx_rot_y( burst.ang + DEG( 180 ) ) ;
	nlScale( scale, 1.0f, scale ) ;
	scale_set( scale ) ;
	obj_put_lit_a( stg05_obj[OBJ_WAVE], a ) ;
}

/* the streaks fly towards the middle, or away from it at its panels */
static void chip_init( void )
{
	CHIP *p ;
	Sint32 i ;
	VECTOR d, dir ;

	p = chip ;
	if( !burst_in ) {
		dir.x = -burst.pos.x ;
		dir.z = -burst.pos.z ;
	}
	else {
		dir.x = burst.pos.x ;
		dir.z = burst.pos.z ;
	}
	i = CHIP_MAX ;
	while( i ) {
		if( i < 4 ) {
			d.x = -( dir.z * ( nlRandom() - 0.5f ) * 0.25f ) ;
			d.y = ( nlRandom() - 0.5f ) * 1.5f ;
			d.z = dir.x * ( nlRandom() - 0.5f ) * 0.25f ;
		}
		else {
			d.x = dir.z * ( nlRandom() - 0.5f ) * 0.25f ;
			d.y = ( nlRandom() - 0.5f ) * 1.5f ;
			d.z = -( dir.x * ( nlRandom() - 0.5f ) * 0.25f ) ;
		}
		p->pos.x = burst.pos.x * 1.04f + d.x * 0.2f ;
		p->pos.y = burst.pos.y + d.y * 0.6f + 0.3f ;
		p->pos.z = burst.pos.z * 1.04f + d.z * 0.2f ;
		p->end.x = burst.pos.x + dir.x * 0.7f + d.x ;
		p->end.y = burst.pos.y + d.y * 5.0f ;
		p->end.z = burst.pos.z + dir.z * 0.7f + d.z ;
		p->v.x = d.x * 0.05f ;
		p->v.y = d.y * 0.05f ;
		p->v.z = d.z * 0.05f ;
		p->len = nlRandom() * 0.5f ;
		p->alpha = 1.0f ;
		p->fade = 0.06f + nlRandom() * 0.03f ;
		p->time = 30 ;
		p ++ ;
		i -- ;
	}
}

static void chip_main( void )
{
	CHIP *p ;
	Sint32 i ;
	VECTOR n, v, dir ;
	MATRIX m ;

	if( !game_hold ) {
		p = chip ;
		i = CHIP_MAX ;
		while( i ) {
			if( p->time ) {
				p->end.x += p->v.x ;
				p->end.y += p->v.y ;
				p->end.z += p->v.z ;
				p->len += 0.5f ;
				if( p->len > 4.0f ) {
					p->len = 4.0f ;
					if( p->alpha > 0.0f ) p->alpha -= p->fade ;
				}
				p->time -- ;
			}
			p ++ ;
			i -- ;
		}
	}
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	p = chip ;
	i = CHIP_MAX ;
	while( i ) {
		if( p->time ) {
			v.x = cam_x - p->pos.x ;
			v.y = cam_y - p->pos.y ;
			v.z = cam_z - p->pos.z ;
			dir.x = p->end.x - p->pos.x ;
			dir.y = p->end.y - p->pos.y ;
			dir.z = p->end.z - p->pos.z ;
			vec_outer( &v, &dir, &n ) ;
			nlVoidUnitVector( &n ) ;
			nlVoidUnitVector( &dir ) ;
			nlUnitMatrix() ;
			mtx_store( &m ) ;
			m.m[0][0] = n.x ;
			m.m[0][1] = n.y ;
			m.m[0][2] = n.z ;
			m.m[2][0] = dir.x ;
			m.m[2][1] = dir.y ;
			m.m[2][2] = dir.z ;
			mtx_load_d( &view_mtx ) ;
			nlTranslate( p->pos.x, p->pos.y, p->pos.z ) ;
			mtx_mul_pref( &m ) ;
			nlScale( p->alpha * 0.3f, 1.0f, p->len ) ;
			scale_set( 3.0f ) ;
			obj_put_lit_a( stg05_obj[OBJ_STREAK], p->alpha ) ;
		}
		p ++ ;
		i -- ;
	}
}

/* and so do the sparks */
static void spark_init( void )
{
	SPARK *p ;
	Sint32 i ;
	VECTOR d, dir ;

	p = spark ;
	if( !burst_in ) {
		dir.x = -burst.pos.x ;
		dir.z = -burst.pos.z ;
	}
	else {
		dir.x = burst.pos.x * 2.0f ;
		dir.z = burst.pos.z * 2.0f ;
	}
	i = SPARK_MAX ;
	while( i ) {
		if( i < SPARK_MAX / 2 ) {
			d.x = -( dir.z * ( nlRandom() - 0.5f ) * 0.25f ) ;
			d.y = ( nlRandom() - 0.5f ) * 1.3f ;
			d.z = dir.x * ( nlRandom() - 0.5f ) * 0.25f ;
		}
		else {
			d.x = dir.z * ( nlRandom() - 0.5f ) * 0.25f ;
			d.y = ( nlRandom() - 0.5f ) * 1.3f ;
			d.z = -( dir.x * ( nlRandom() - 0.5f ) * 0.25f ) ;
		}
		p->pos.x = burst.pos.x * 1.03f + d.x * 0.2f ;
		p->pos.y = burst.pos.y + d.y * 0.6f ;
		p->pos.z = burst.pos.z * 1.03f + d.z * 0.2f ;
		p->v.x = dir.x * ( 0.3f + nlRandom() * 0.7f ) * 0.015f + d.x * 0.1f ;
		p->v.y = d.y * 0.2f ;
		p->v.z = dir.z * ( 0.3f + nlRandom() * 0.7f ) * 0.015f + d.z * 0.1f ;
		p->w = 0.08f + nlRandom() * 0.15f ;
		p->h = 0.08f + nlRandom() * 0.15f ;
		p->alpha = 0.99999f ;
		p->no = spark_no[nlRand() % SPARK_KIND] ;
		p->max = SPARK_TIME ;
		p->time = 40 + nlRand() % 20 ;
		p ++ ;
		i -- ;
	}
}

static void spark_main( void )
{
	SPARK *p ;
	Sint32 i ;

	if( !game_hold ) {
		p = spark ;
		i = SPARK_MAX ;
		while( i ) {
			if( p->time ) {
				if( p->time < SPARK_TIME ) {
					p->pos.x += p->v.x ;
					p->pos.y += p->v.y ;
					p->pos.z += p->v.z ;
					p->v.x *= 0.995f ;
					p->v.y -= 0.0013f ;
					p->v.z *= 0.995f ;
					p->alpha = ( Float )p->time / p->max - 0.00001f ;
					p->no = spark_no[nlRand() % SPARK_KIND] ;
				}
				p->time -- ;
			}
			p ++ ;
			i -- ;
		}
	}
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	p = spark ;
	i = SPARK_MAX ;
	while( i ) {
		if( p->time && p->time < SPARK_TIME ) {
			mtx_load_d( &view_mtx ) ;
			nlTranslate( p->pos.x, p->pos.y, p->pos.z ) ;
			mtx_rot_y( cam_ang_y ) ;
			mtx_rot_x( -cam_ang_x ) ;
			mtx_scale_xy( p->w, p->h ) ;
			obj_put_lit( stg05_obj[p->no] ) ;
		}
		p ++ ;
		i -- ;
	}
}

/* the lines from the camera to the fighters' chests */
static void line_get( WIN_LINE *p )
{
	PL_INFO *pl ;
	VECTOR *q ;
	Float *z ;
	Sint32 i ;
	VECTOR pos, v ;

	mtx_load_d( &stg05_mtx ) ;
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
}

/* how solid a window is drawn: less where it hides a fighter */
static Float window_alpha( WIN_LINE *p, VECTOR *pos )
{
	Sint32 i ;
	Float a, b, t ;
	VECTOR v ;
	VECTOR dir ;

	mtx_load_d( &stg05_mtx ) ;
	vec_calc( pos, &v ) ;
	dir.x = dir.z = 0.0f ;
	dir.y = 1.0f ;
	a = 1.0f ;
	for( i = 0 ; i < PL_MAX ; i ++ ) {
		if( !pl_info[i].disp ) continue ;
		if( p->z[i] - v.z >= 0.0f ) b = 1.0f ;
		else if( p->z[i] - v.z <= -0.5f ) {
			b = line_cross( &dir, pos, &p->line[i], &p->cam ) ;
			b = MIN( b, 1.0f ) ;
			b = b < 0.0f ? 1.0f : b ;
			b -= 0.5f ;
			t = b ;
			t = MAX( t, 0.0f ) ;
			t *= 2.0f * ( 1.0f - 0.3f ) ;
			b = t + 0.3f ;
		}
		else {
			b = line_cross( &dir, pos, &p->line[i], &p->cam ) ;
			b = MIN( b, 1.0f ) ;
			b = b < 0.0f ? 1.0f : b ;
			b -= 0.5f ;
			b = MAX( b, 0.0f ) ;
			b *= 2.0f ;
			t = ( -p->z[i] + v.z ) * 2.0f ;
			b = MAX( t, b ) ;
			b *= 1.0f - 0.3f ;
			b += 0.3f ;
		}
		a = MIN( a, b ) ;
	}
	return a ;
}

/* the panels of the fence the camera stands behind */
static void fence_ck( void )
{
	Sint32 i, ang, no ;
	Uint8 *p ;
	Float len ;
	VECTOR v ;

	for( i = 0 ; i < FENCE_MAX ; i ++ ) fence_on[i] = 1 ;
	v.x = cam_x ;
	v.y = 0.0f ;
	v.z = cam_z ;
	len = nlScalor( &v ) ;
	if( len > FENCE_R ) {
		if( 0.0f == v.x ) ang = ( -nlArcTan2( v.z, 0.000001f ) - DEG( 90 ) ) & 0xFFFF ;
		else ang = ( -nlArcTan2( v.z, v.x ) - DEG( 90 ) ) & 0xFFFF ;
		no = ang / FENCE_STEP % FENCE_MAX ;
		fence_on[no] = 0 ;
		i = ( no + 1 ) % FENCE_MAX ;
		fence_on[i] = fence_front( i ) ;
		i = ( no + FENCE_MAX - 1 ) % FENCE_MAX ;
		fence_on[i] = fence_front( i ) ;
	}
}

/* 0 for a panel the camera sees from outside */
static Uint8 fence_front( Sint32 no )
{
	VECTOR n, v ;

	n.x = -fence_pos[no].x + 0.0f ;
	v.x = fence_pos[no].x - cam_x ;
	n.y = 0.0f ;
	v.y = 0.0f ;
	n.z = -fence_pos[no].z + 0.0f ;
	v.z = fence_pos[no].z - cam_z ;
	if( nlInnerProduct( &n, &v ) > 0.0f ) return 0 ;
	return 1 ;
}

static void turbine_draw( void )
{
	Sint32 i ;
	Sint32 *no ;
	Sint32 *ang ;
	Sint32 *obj ;
	TURBINE *p ;
	VECTOR v ;

	p = turbine ;
	ang = turbine_ang ;
	no = turbine_no ;
	obj = stg05_obj[OBJ_BLADES] ;
	for( i = TURBINE_MAX ; i ; no ++, p ++, ang ++, i -- ) {
		stg_light_set( &p->light ) ;
		mtx_load_d( &stg05_mtx ) ;
		obj_put_lit( stg05_obj[*no] ) ;
		nlTranslate( p->pos.x, p->pos.y, p->pos.z ) ;
		if( !nlObjPutCheckSideCulling( obj ) ) continue ;
		mtx_rot_y( p->ang ) ;
		nlTranslate( 0.0f, 0.0f, 3.0f ) ;
		mtx_rot_z( *ang ) ;
		obj_put_lit( obj ) ;
	}
}

/* one of the stage's lights. Uses l. */
#define LIGHT_AT( no, k, gray, red, green, blue, ax, ay, px, py, pz ) \
	l = &ml_light[no] ; \
	l->kind = ( k ) ; \
	l->pos.x = ( px ) ; \
	l->pos.y = ( py ) ; \
	l->pos.z = ( pz ) ; \
	l->ambient[COL_A] = 0.0f ; \
	l->ambient[COL_R] = ( gray ) ; \
	l->ambient[COL_G] = ( gray ) ; \
	l->ambient[COL_B] = ( gray ) ; \
	l->color[COL_A] = 0.0f ; \
	l->color[COL_R] = ( red ) ; \
	l->color[COL_G] = ( green ) ; \
	l->color[COL_B] = ( blue ) ; \
	l->rx = ( ax ) ; \
	l->ry = ( ay )

static void stg_spot_init( void )
{
	SPOT_LIGHT *l ;
	Sint32 i ;
	Sint32 *no ;

	LIGHT_AT( 4, ML_DIR, 0.25f, 1.1f, 1.04f, 0.88f, 0x5000, 0xB800, 0.0f, 0.0f, 0.0f ) ;
	LIGHT_AT( 5, ML_POS, 0.0f, 0.67f, 0.6f, 0.53f, 0, 0, -4.95f, -4.2f, 15.05f ) ;
	LIGHT_AT( 6, ML_DIR, 0.0f, 0.47f, 0.63f, 0.58f, 0xDC00, 0xEA00, 0.0f, 0.0f, 0.0f ) ;
	LIGHT_AT( 7, ML_POS, 0.0f, 0.38f, 0.42f, 0.44f, 0, 0, -6.52f, 0.1f, -5.23f ) ;
	ml_light_set( 1 ) ;
	mtx_load_d( &view_mtx ) ;
	nlTranslate( 0.0f, 1.0f, 0.0f ) ;
	no = pre_no ;
	i = PRE_MAX ;
	while( i ) {
		nlObjPutMLPreCalcLight( stg05_obj[*no ++] ) ;
		i -- ;
	}
	ml_light_end( 1 ) ;
	l = &ml_light[4] ;
	l->ambient[COL_R] = 0.01f ;
	l->ambient[COL_G] = 0.01f ;
	l->ambient[COL_B] = 0.01f ;
	l->color[COL_R] = 0.9f ;
	l->color[COL_G] = 0.84f ;
	l->color[COL_B] = 0.68f ;
	l->rx = -0x5000 ;
	l = &ml_light[5] ;
	l->rx = 0 ;
	l = &ml_light[6] ;
	l->rx = -0xDC00 ;
	l->color[COL_R] = 0.27f ;
	l->color[COL_G] = 0.43f ;
	l->color[COL_B] = 0.38f ;
	l = &ml_light[7] ;
	l->rx = 0 ;
	ml_light_set( 1 ) ;
	mtx_load_d( &view_mtx ) ;
	nlTranslate( 0.0f, 1.0f, 0.0f ) ;
	no = pre_no2 ;
	i = PRE_MAX2 ;
	while( i ) {
		nlObjPutMLPreCalcLight( stg05_obj[*no ++] ) ;
		i -- ;
	}
	ml_light_end( 1 ) ;
}
