/* Stage 2: a square room with four more round it behind lit panes, which a fighter thrown at one breaks,
   and lamps that are left out while one bursts. A game of survival is fought here, and drops things to
   pick up. */
#include "types.h"
#include "matrix.h"
#include "sega.h"
#include "gamenow.h"
#include "player.h"
#include "model.h"
#include "hitmap.h"
#include "sound.h"
#include "modelobj.h"
#include "stg.h"
#include "viewcol.h"
#include "judge.h"
#include "view.h"
#include "pldraw.h"
#include "camera.h"
#include "stgnow.h"
#include "strip.h"
#include "plwork.h"
#include "angle.h"

#define ROOM_MAX		4			/* the rooms round the middle, */
#define ROOM_PANE		5			/* and the panes of each */
#define PANE_MID		2			/* the middle one of them */
#define WINDOW_MAX		( ROOM_MAX * ROOM_PANE )
#define PANE_WORDS		150			/* the words of a pane's model */
#define ITEM_MAX		5
#define ITEM_KIND		7
#define LAMP_MAX		4
#define LAMP2_MAX		8			/* those near the ceiling */
#define LAMP_TILT		( 0.2f * 4551.0f )	/* 25 degrees at the 5 they hang at */
#define DRAW_MAX		55
#define DRAW2_MAX		20
#define SMOKE_TIME		60
#define FLASH_TIME		20
#define CHIP_MAX		7
#define SPARK_MAX		80
#define SPARK_TIME		50
#define SPARK_BRIGHT	9			/* the first of its models */
#define SHARD_MAX		25
#define SHARD_TIME		50
#define TRAIL_MAX		45			/* the sparks that leave a trail */
#define TRAIL_LEN		5

/* the frames of a burst: burst_wait counts down from BURST_WAIT_TIME, */
#define BURST_WAIT_TIME	70
#define BURST_LAMP		30			/* the lamps are lit again, */
#define BURST_ROOM		20			/* the other rooms are drawn again and the fog opens; */
/* and pane.time, once the pane bursts, from PANE_TIME */
#define PANE_TIME		90
#define PANE_TIME_OFF	85			/* the broken pane is put in */

/* a room, by the way it lies from the middle */
#define ROOM_NZ			0
#define ROOM_NX			1
#define ROOM_PZ			2
#define ROOM_PX			3
#define ROOM_NONE		( -1 )

/* pane.state */
#define PANE_NONE		0
#define PANE_NEW		1			/* it breaks this frame */
#define PANE_WAIT		2
#define PANE_ON			3
#define PANE_END		4

/* item.state */
#define ITEM_FALL		0
#define ITEM_STAY		1
#define ITEM_TAKE		2

/* something to pick up, which falls from a fighter hit while down */
typedef struct ITEM {
	VECTOR	pos;			/* 0x00 */
	VECTOR	v;				/* 0x0C */
	Float	alpha;			/* 0x18 */
	Float	scale;			/* 0x1C */
	Sint32	ang;			/* 0x20: of its float up and down */
	Sint32	ry, rz;			/* 0x24 */
	Uint16	time;			/* 0x2C: frames left */
	Uint8	kind;			/* 0x2E */
	Uint8	state;			/* 0x2F */
} ITEM;

typedef struct ITEM_DATA {
	Float	y;				/* 0x00: where it stays */
	Float	speed;			/* 0x04: along the floor, */
	Float	vy;				/* 0x08: and up */
	Sint32	ang;			/* 0x0C */
	Uint16	time;			/* 0x10 */
} ITEM_DATA;

/* a light on a pane's frame, which runs round the rooms */
typedef struct GLOW {
	VECTOR	pos;			/* 0x00 */
	Float	scale;			/* 0x0C */
	Uint16	time;			/* 0x10 */
} GLOW;

typedef struct PANE {
	VECTOR	pos;			/* 0x00 */
	Float	unk_0C, unk_10;	/* 0xC: set, not read */
	Uint16	smoke;			/* 0x14: frames of the smoke left */
	Uint16	unk_16;			/* not used */
	Float	light;			/* 0x18: how lit it is */
	Uint16	time;			/* 0x1C */
	Uint8	off;			/* 0x1E: 1, broken */
	Uint8	room;			/* 0x1F */
	Uint8	state;			/* 0x20 */
} PANE;

/* a spark that falls */
typedef struct SPARK {
	VECTOR	pos;			/* 0x00 */
	VECTOR	v;				/* 0x0C */
	Float	scale;			/* 0x18 */
	Float	alpha;			/* 0x1C */
	Uint16	max;			/* 0x20: how long it is seen */
	Uint16	time;			/* 0x22: frames left; not seen until max */
	Uint8	no;				/* 0x24: its model, of spark_no: 9 bright, down to 0 */
} SPARK;

/* a piece of the pane */
typedef struct SHARD {
	VECTOR	pos;			/* 0x00 */
	VECTOR	v;				/* 0x0C */
	Uint16	ry, rz;			/* 0x18 */
	Sint16	ry_add, rz_add;	/* 0x1C */
	Float	scale;			/* 0x20 */
	Uint16	max;			/* 0x24: as a spark's */
	Uint16	time;			/* 0x26 */
	Uint8	no;				/* 0x28 */
} SHARD;

/* where a spark was */
typedef struct TRAIL {
	VECTOR	pos;			/* 0x00 */
	Float	scale;			/* 0x0C */
	Float	alpha;			/* 0x10 */
	Uint8	no;				/* 0x14 */
} TRAIL;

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

typedef struct LAMP {
	VECTOR	pos;			/* 0x00 */
	Float	scale;			/* 0x0C: of its light */
	Sint32	rx, ry, rz;		/* 0x10 */
} LAMP;

/* the panes in a frame, for the replay */
typedef struct REC {
	Uint16	wait;			/* 0x00: burst_wait */
	Uint8	off[WINDOW_MAX];	/* 0x02: 1, broken */
	Sint8	room;			/* 0x16: burst_room */
	Uint8	no;				/* 0x17: the pane a player is thrown at, */
	Uint8	who;			/* 0x18: and the player, 1 or 2 */
} REC;

/* a room's sides */
typedef struct ROOM_BOX {
	Float	x0, x1, z0, z1;
} ROOM_BOX;

static ITEM item[ITEM_MAX] ;
static Uint8 item_no ;					/* the next to fall */
static Uint8 item_act[PL_MAX] ;				/* what each player did a frame before */
static Uint8 glow_cnt ;
static GLOW glow[WINDOW_MAX] ;
static Sint32 light_ang2[ROOM_PANE] ;	/* the panes' light while a chain of rounds is won */
static Sint32 lit_pane[PANE_WORDS] ;	/* a pane's model, with a texture of its own */
static Sint32 **stg02_obj ;
static Sint32 flash_time ;
static VECTOR burst_pos ;
static Sint8 burst_room ;				/* the only room drawn, or -1 */
static Sint8 burst_room2 ;				/* and the one to be */
static Uint16 burst_wait ;				/* frames of a burst left: no lamps down to 30, its room alone down to 20 */
static Uint16 rec_last ;				/* where the replay was a frame before */
static Sint8 cam_room ;					/* the room the camera is in, which isn't drawn, or -1 */
static PANE pane[WINDOW_MAX] ;
static SPARK spark[SPARK_MAX] ;
static SHARD shard[SHARD_MAX] ;
static TRAIL trail[TRAIL_MAX][TRAIL_LEN] ;
static CHIP chip[CHIP_MAX] ;
static Sint32 light_ang[ROOM_PANE] ;	/* the panes' light, by their place in the room */
static LAMP lamp[LAMP_MAX] ;
Uint8 unk_0C26DF00[4] ;					/* cleared, but never used */
static REC rec[REC_MAX] ;
static REC *rec_now ;					/* the frame a replay shows */
static Uint16 rec_no ;					/* the next to write */
#pragma aligndata8( stg02_mtx, pane_mtx, room_mtx, flare_mtx )
static MATRIX stg02_mtx ;
static MATRIX pane_mtx[WINDOW_MAX] ;
static MATRIX room_mtx[ROOM_MAX] ;
static MATRIX flare_mtx ;

/* the models of the stage's file that are drawn by name */
enum {
	OBJ_LIPSTICK_CASE,			/* the gold part, which reflects */
	OBJ_LIPSTICK,				/* what falls to be picked up */
	OBJ_MONEY,
	OBJ_ROOM = 13,				/* the first of the middle, which sets the light for draw_no's */
	OBJ_FRAME_R = 21,			/* the frame of a room round it, from +x to -x */
	OBJ_FRAME_MR,
	OBJ_FRAME_ML,
	OBJ_FRAME_L,
	OBJ_LAMP_BEAM,				/* what a lamp throws */
	OBJ_CORNER = 47,			/* what stands at the middle's corners */
	OBJ_EDGE1,					/* the middle's edge, a corner each */
	OBJ_EDGE2,
	OBJ_EDGE3,
	OBJ_EDGE4,
	OBJ_PANE = 68,				/* whole and broken */
	OBJ_PANE_OFF,
	OBJ_LAMP = 83,
	OBJ_STREAK = 142,			/* a burst's */
	OBJ_RING = 144,
	OBJ_FLASH,
	OBJ_HAMBURGER,
	OBJ_MEAT = 148,
	OBJ_MELON,
	OBJ_CARROT,
	OBJ_RICE_BALL,
	OBJ_ITEM_SHADOW
} ;

/* by kind (IK_) */
static Sint32 item_obj[ITEM_KIND] = { OBJ_LIPSTICK, OBJ_HAMBURGER, OBJ_MEAT, OBJ_CARROT, OBJ_RICE_BALL, OBJ_MONEY, OBJ_MELON } ;

static ITEM_DATA item_data[ITEM_KIND] = {
	{ 1.3999999f, 0.08f, 0.18f, 0, 960 },
	{ 1.3999999f, 0.08f, 0.18f, 0, 840 },
	{ 1.3999999f, 0.08f, 0.18f, 0, 600 },
	{ 1.3999999f, 0.08f, 0.18f, 0, 960 },
	{ 1.3999999f, 0.08f, 0.18f, 0x100, 720 },
	{ 1.3999999f, 0.08f, 0.18f, 0, 840 },
	{ 1.3999999f, 0.08f, 0.18f, 0, 720 },
} ;

/* how large one flickers before it goes */
static Float item_scale[3] = { 1.15f, 1.3f, 1.15f } ;

VIEW_COLOR unk_0C1DDDA0[2] = {			/* never used */
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0, 0xFF000000, 0 },
	{ 1.0f, 1.0f, 1.0f, 0xFFC0C0FF, 0, 0xFF000000, 0 },
} ;

static LAMP lamp_tbl[LAMP_MAX] = {
	{ { -12.4f, 0.0f, -12.4f }, 1.0f, 0, 0x2000, 0 },
	{ { -12.4f, 0.0f, 12.4f }, 1.0f, 0, 0x6000, 0 },
	{ { 12.4f, 0.0f, 12.4f }, 1.0f, 0, -0x6000, 0 },
	{ { 12.4f, 0.0f, -12.4f }, 1.0f, 0, -0x2000, 0 },
} ;

static LAMP lamp2_tbl[LAMP2_MAX] = {
	{ { -11.5f, 20.0f, -11.5f }, 1.0f, 0x2000, 0x2000, 0 },
	{ { -12.0f, 20.25f, 0.0f }, 1.0f, 0x2000, 0x4000, 0 },
	{ { -11.5f, 20.0f, 11.5f }, 1.0f, 0x2000, 0x6000, 0 },
	{ { 0.0f, 20.25f, 12.0f }, 1.0f, 0x2000, 0x8000, 0 },
	{ { 11.5f, 20.0f, 11.5f }, 1.0f, 0x2000, -0x6000, 0 },
	{ { 12.0f, 20.25f, 0.0f }, 1.0f, 0x2000, -0x4000, 0 },
	{ { 11.5f, 20.0f, -11.5f }, 1.0f, 0x2000, -0x2000, 0 },
	{ { 0.0f, 20.25f, -12.0f }, 1.0f, 0x2000, 0, 0 },
} ;

VECTOR unk_0C1DDF28[16] = {				/* never used */
	{ -7.8f, -0.85f, -3.5f },
	{ -7.8f, -0.85f, -1.25f },
	{ -7.8f, -0.85f, 1.25f },
	{ -7.8f, -0.85f, 3.5f },
	{ 7.8f, -0.85f, -3.5f },
	{ 7.8f, -0.85f, -1.25f },
	{ 7.8f, -0.85f, 1.25f },
	{ 7.8f, -0.85f, 3.5f },
	{ -3.5f, -0.85f, 7.8f },
	{ -1.25f, -0.85f, 7.8f },
	{ 1.25f, -0.85f, 7.8f },
	{ 3.5f, -0.85f, 7.8f },
	{ -3.5f, -0.85f, -7.8f },
	{ -1.25f, -0.85f, -7.8f },
	{ 1.25f, -0.85f, -7.8f },
	{ 3.5f, -0.85f, -7.8f },
} ;

/* the parts of a room behind its panes */
static Sint32 pane_no[ROOM_PANE] = { 7, 6, 5, 4, 3 } ;

/* and with it broken */
static Sint32 pane_no2[ROOM_PANE] = { 12, 11, 10, 9, 8 } ;

static Sint32 draw_no[DRAW_MAX] = {
	14, 15, 16, 17, 18, 19, 20, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38,
	39, 40, 41, 42, 43, 44, 45, 46, 52, 53, 54, 55, 56, 57, 58, 59, 60, 62, 64, 66,
	71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 100, 101, 102,
} ;

static Sint32 draw_no2[DRAW2_MAX] = { 61, 63, 65, 67, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95, 96, 97, 98, 99 } ;

static Sint32 shard_no[3] = { 129, 130, 131 } ;

/* the smoke's models, by the frame */
static Sint32 smoke_no[SMOKE_TIME] = {
	103, 114, 122, 123, 124, 125, 126, 127, 128, 104, 104, 105, 105, 106, 106, 107, 107, 108, 108, 109,
	109, 109, 110, 110, 110, 111, 111, 111, 112, 112, 112, 113, 113, 113, 115, 115, 115, 116, 116, 116,
	117, 117, 117, 118, 118, 118, 118, 119, 119, 119, 119, 120, 120, 120, 120, 121, 121, 121, 121, 121,
} ;

static Sint32 spark_no[10] = { 133, 141, 140, 139, 138, 137, 136, 135, 134, 132 } ;

/* the rooms on the floor's plan, */
static ROOM_BOX room_box[ROOM_MAX] = {
	{ -8.72f, -6.75f, -5.1f, 5.1f },
	{ 6.75f, 8.72f, -5.1f, 5.1f },
	{ -5.1f, 5.1f, -8.72f, -6.75f },
	{ -5.1f, 5.1f, 6.75f, 8.72f },
} ;

/* and within their walls; never used */
ROOM_BOX room_box2[ROOM_MAX] = {
	{ -10.75f, -6.75f, -2.35f, 2.35f },
	{ -2.35f, 2.35f, 6.75f, 10.75f },
	{ 6.75f, 10.75f, -2.35f, 2.35f },
	{ -2.35f, 2.35f, -10.75f, -6.75f },
} ;

static Sint32 light_ang_tbl[ROOM_PANE] = { 0, 0x8000, 0, 0x8000, 0 } ;

/* the panes of a room, each from the one before */
static VECTOR pane_step[ROOM_PANE] = {
	{ -4.0f, 1.096f, 5.1f },
	{ 2.0f, 0.0f, 0.0f },
	{ 2.0f, 0.0f, 0.0f },
	{ 2.0f, 0.0f, 0.0f },
	{ 2.0f, 0.0f, 0.0f },
} ;

static VECTOR pane_pos[WINDOW_MAX] = {
	{ -4.0f, 1.7f, -10.0f },
	{ -2.0f, 1.7f, -10.0f },
	{ 0.0f, 1.7f, -10.0f },
	{ 2.0f, 1.7f, -10.0f },
	{ 4.0f, 1.7f, -10.0f },
	{ -10.0f, 1.7f, 4.0f },
	{ -10.0f, 1.7f, 2.0f },
	{ -10.0f, 1.7f, 0.0f },
	{ -10.0f, 1.7f, -2.0f },
	{ -10.0f, 1.7f, -4.0f },
	{ 4.0f, 1.7f, 10.0f },
	{ 2.0f, 1.7f, 10.0f },
	{ 0.0f, 1.7f, 10.0f },
	{ -2.0f, 1.7f, 10.0f },
	{ -4.0f, 1.7f, 10.0f },
	{ 10.0f, 1.7f, -4.0f },
	{ 10.0f, 1.7f, -2.0f },
	{ 10.0f, 1.7f, 0.0f },
	{ 10.0f, 1.7f, 2.0f },
	{ 10.0f, 1.7f, 4.0f },
} ;

static VECTOR glow_pos[WINDOW_MAX] = {
	{ -4.0f, 2.1f, -10.6f },
	{ -2.0f, 2.1f, -10.6f },
	{ 0.0f, 2.1f, -10.6f },
	{ 2.0f, 2.1f, -10.6f },
	{ 4.0f, 2.1f, -10.6f },
	{ -10.6f, 2.1f, 4.0f },
	{ -10.6f, 2.1f, 2.0f },
	{ -10.6f, 2.1f, 0.0f },
	{ -10.6f, 2.1f, -2.0f },
	{ -10.6f, 2.1f, -4.0f },
	{ 4.0f, 2.1f, 10.6f },
	{ 2.0f, 2.1f, 10.6f },
	{ 0.0f, 2.1f, 10.6f },
	{ -2.0f, 2.1f, 10.6f },
	{ -4.0f, 2.1f, 10.6f },
	{ 10.6f, 2.1f, -4.0f },
	{ 10.6f, 2.1f, -2.0f },
	{ 10.6f, 2.1f, 0.0f },
	{ 10.6f, 2.1f, 2.0f },
	{ 10.6f, 2.1f, 4.0f },
} ;

/* the middle of each room's panes */
static VECTOR room_pos[ROOM_MAX] = {
	{ 0.0f, 1.7f, -10.0f },
	{ -10.0f, 1.7f, 0.0f },
	{ 0.0f, 1.7f, 10.0f },
	{ 10.0f, 1.7f, 0.0f },
} ;

/* the light on them */
static VECTOR room_light[ROOM_MAX] = {
	{ 0.0f, 0.0f, 1.0f },
	{ 1.0f, 0.0f, 0.0f },
	{ 0.0f, 0.0f, -1.0f },
	{ -1.0f, 0.0f, 0.0f },
} ;

static void pane_draw( void ) ;
static void mtx_set( void ) ;
static void room_draw( void ) ;
static void fog_main( void ) ;
static void pane_replay( void ) ;
static void pane_ck( void ) ;
static void burst_main( void ) ;
static void smoke_draw( PANE *p ) ;
static void flash_draw( PANE *p ) ;
static void ring_put( PANE *p ) ;
static void spark_init( PANE *p ) ;
static void spark_main( PANE *p ) ;
static void shard_init( PANE *p ) ;
static void shard_main( PANE *p ) ;
static void trail_init( PANE *p ) ;
static void trail_main( PANE *p ) ;
static void chip_init( PANE *p ) ;
static void chip_main( PANE *p ) ;
static void flare_draw( VECTOR *p, Sint32 no ) ;
static void cam_room_ck( void ) ;
static void item_main( void ) ;
static void item_set( void ) ;
static void item_draw( void ) ;
static void item_fall( ITEM *p ) ;
static void item_stay( ITEM *p ) ;
static void item_swing( ITEM *p ) ;
static void item_turn( ITEM *p ) ;
static void item_float( ITEM *p ) ;
static void item_float2( ITEM *p ) ;
static void item_float3( ITEM *p ) ;
static void item_take( ITEM *p ) ;
static void item_ck( void ) ;
static Sint32 item_kind_get( void ) ;
static void glow_main( void ) ;
static void pane_draw2( void ) ;

void stg02_init( Sint32 slot )
{
	Sint32 i, j ;
	ITEM *p ;
	GLOW *g ;
	PANE *q ;
	REC *r ;
	VECTOR *v ;
	Sint32 *obj, *dst ;

	stg02_obj = &stg_obj[slot][0] ;
	burst_room = ROOM_NONE ;
	cam_room = ROOM_NONE ;
	burst_wait = 0 ;
	glow_cnt = 0 ;
	p = item ;
	i = ITEM_MAX ;
	while( i ) {
		p->time = 0 ;
		p->state = ITEM_FALL ;
		p ++ ;
		i -- ;
	}
	item_no = 0 ;
	item_act[0] = 0 ;
	item_act[1] = 0 ;
	g = glow ;
	v = glow_pos ;
	i = WINDOW_MAX ;
	while( i ) {
		g->pos.x = v->x ;
		g->pos.y = v->y ;
		g->pos.z = v->z ;
		g->time = 0 ;
		v ++ ;
		g ++ ;
		i -- ;
	}
	dst = lit_pane ;
	obj = stg_obj[slot][OBJ_PANE] ;
	i = PANE_WORDS ;
	while( i ) {
		*dst = *obj ;
		dst ++ ;
		obj ++ ;
		i -- ;
	}
	for( i = 0 ; i < 4 ; i ++ ) unk_0C26DF00[i] = 0 ;
	r = rec ;
	i = REC_MAX ;
	while( i ) {
		r->who = 0 ;
		for( j = 0 ; j < WINDOW_MAX ; j ++ ) r->off[j] = 0 ;
		r ++ ;
		i -- ;
	}
	rec_no = 0 ;
	for( i = 0 ; i < ROOM_PANE ; i ++ ) light_ang[i] = light_ang_tbl[i] ;
	for( i = 0 ; i < ROOM_PANE ; i ++ ) light_ang2[i] = light_ang_tbl[i] ;
	for( i = 0 ; i < LAMP_MAX ; i ++ ) {
		lamp[i].pos.x = lamp_tbl[i].pos.x ;
		lamp[i].pos.y = 0.0f ;
		lamp[i].pos.z = lamp_tbl[i].pos.z ;
		lamp[i].scale = lamp_tbl[i].scale ;
		lamp[i].rx = lamp_tbl[i].rx ;
		lamp[i].ry = lamp_tbl[i].ry ;
		lamp[i].rz = lamp_tbl[i].rz ;
	}
	q = pane ;
	v = pane_pos ;
	for( i = 0 ; i < WINDOW_MAX ; q ++, v ++, i ++ ) {
		q->pos.x = v->x ;
		q->pos.y = v->y ;
		q->pos.z = v->z ;
		q->light = 1.0f ;
		q->time = 0 ;
		q->off = 0 ;
		q->room = i / ROOM_PANE ;
		q->state = PANE_NONE ;
	}
	STG_LIGHT_INIT( 0.6f, 0x5600, 0x200, 1.0f, 1.0f, 1.0f ) ;
	obj_blend_set( stg02_obj[OBJ_LAMP_BEAM], BLEND_SRC_ALPHA, BLEND_ONE ) ;
}

void stg02_main( Sint32 slot )
{
	Sint32 i ;
	Sint32 *no ;
	LAMP *p ;
	Sint32 rx ;
	Sint32 *ang ;

	nlObjPutSetVtxColorMode( 1 ) ;
	stg02_obj = &stg_obj[slot][0] ;
	stg_ambient = 0.6f ;
	stg_light_put() ;
	cam_room_ck() ;
	nlPushMatrix( NULL ) ;
	nlTranslate( 0.0f, 1.0f, 0.0f ) ;
	mtx_store_d( &stg02_mtx ) ;
	glow_main() ;
	item_main() ;
	mtx_load_d( &stg02_mtx ) ;
	stg_light_put() ;
	if( cam_room != ROOM_NONE ) {
		obj_put_lit( stg02_obj[OBJ_EDGE1] ) ;
		obj_put( stg02_obj[OBJ_EDGE2] ) ;
		obj_put( stg02_obj[OBJ_EDGE3] ) ;
		obj_put( stg02_obj[OBJ_EDGE4] ) ;
	}
	mtx_set() ;
	if( fight_stat != FS_REPLAY ) {
		pane_ck() ;
		rec_no = ( rec_no + 1 ) % REC_MAX ;
	}
	else {
		rec_now = &rec[( rec_no + replay_frame + 1 ) % REC_MAX] ;
		pane_replay() ;
	}
	if( game_mode != MODE_SURVIVAL || play_stat ) pane_draw() ;
	else pane_draw2() ;
	room_draw() ;
	mtx_load_d( &stg02_mtx ) ;
	obj_put_lit( stg02_obj[OBJ_ROOM] ) ;
	OBJ_LIST_PUT( obj_put, stg02_obj, draw_no, DRAW_MAX ) ;
	if( draw_load < DRAW_LOAD_FULL ) {
		OBJ_LIST_PUT( obj_put, stg02_obj, draw_no2, DRAW2_MAX ) ;
	}
	if( !game_hold ) {
		p = lamp ;
		i = LAMP_MAX ;
		while( i ) {
			p->scale = 0.95f + nlRandom() * 0.05f ;
			p->pos.y = 5.0f ;
			p->rz = cam_ang_y ;
			p ++ ;
			i -- ;
		}
	}
	if( burst_wait < BURST_LAMP ) {
		p = lamp ;
		for( i = 0 ; i < LAMP_MAX ; p ++, i ++ ) {
			rx = p->pos.y * LAMP_TILT ;
			mtx_load_d( &stg02_mtx ) ;
			nlTranslate( p->pos.x, p->pos.y, p->pos.z ) ;
			mtx_rot_y( p->ry ) ;
			mtx_rot_x( rx ) ;
			obj_put_lit( stg02_obj[OBJ_LAMP] ) ;
			nlTranslate( 0.0f, 0.0f, 1.67f ) ;
			nlScale( p->scale, p->scale, p->scale ) ;
			mtx_rot_z( p->rz ) ;
			obj_put_lit( stg02_obj[OBJ_LAMP_BEAM] ) ;
			if( ( i & 1 ) == draw_odd ) flare_draw( &p->pos, i ) ;
		}
		if( cam_look_y > 3.0f ) {
			p = lamp2_tbl ;
			for( i = 0 ; i < LAMP2_MAX ; p ++, i ++ ) {
				mtx_load_d( &stg02_mtx ) ;
				nlTranslate( p->pos.x, p->pos.y, p->pos.z ) ;
				mtx_rot_y( p->ry ) ;
				mtx_rot_x( p->rx ) ;
				obj_put_lit( stg02_obj[OBJ_LAMP] ) ;
				nlTranslate( 0.0f, 0.0f, 3.0f ) ;
				obj_put_lit( stg02_obj[OBJ_LAMP_BEAM] ) ;
				flare_draw( &p->pos, i ) ;
			}
		}
	}
	burst_main() ;
	nlPopMatrix( 1 ) ;
	if( !game_hold ) {
		ang = light_ang ;
		i = ROOM_PANE ;
		while( i ) {
			*ang = ( *ang + 0x200 ) & 0xFFFF ;
			ang ++ ;
			i -- ;
		}
	}
	fog_main() ;
	stg_ambient = 0.8f ;
}

/* whether room no is drawn: all are but the camera's, or in a burst only its own */
#define ROOM_CK( no )	( ( no ) != cam_room && ( burst_room == ROOM_NONE || ( no ) == burst_room ) )

/* the panes, their light rising and falling room by room */
static void pane_draw( void )
{
	Sint32 i, n ;
	PANE *p ;
	MATRIX *m ;
	Float a ;

	p = pane ;
	m = pane_mtx ;
	for( i = 0 ; i < WINDOW_MAX ; p ++, m ++, i ++ ) {
		if( ROOM_CK( p->room ) ) {
			n = i / ROOM_PANE ;
			a = 0.6f + 0.4f * fsca_cos( light_ang[n] ) ;
			mtx_load_d( m ) ;
			fade_color_set( a, a, a ) ;
			if( !p->off ) obj_put_lit( stg02_obj[OBJ_PANE] ) ;
			else obj_put_lit( stg02_obj[OBJ_PANE_OFF] ) ;
		}
	}
	fade_color_set( stg_fade.r, stg_fade.g, stg_fade.b ) ;
}

/* the matrices of room n's panes, each a step (v) on from the one before */
#pragma inline( pane_mtx_set )
static void pane_mtx_set( Sint32 n, VECTOR *v )
{
	Sint32 j ;
	MATRIX *m ;

	m = &pane_mtx[n * ROOM_PANE] ;
	j = ROOM_PANE ;
	while( j ) {
		nlTranslate( v->x, v->y, v->z ) ;
		mtx_store_d( m ) ;
		v ++ ;
		m ++ ;
		j -- ;
	}
}

#define CORNER_PUT( x, z, ang ) \
	mtx_load_d( &stg02_mtx ) ; \
	nlTranslate( x, 0.5f, z ) ; \
	mtx_rot_y( ang ) ; \
	obj_put_lit( stg02_obj[OBJ_CORNER] )

/* the rooms' and the panes' matrices, and the four corners between them */
static void mtx_set( void )
{
	Sint32 i ;
	VECTOR *p ;

	p = pane_step ;
	for( i = 0 ; i < ROOM_MAX ; i ++ ) {
		mtx_load_d( &stg02_mtx ) ;
		mtx_rot_y( i * DEG( 90 ) ) ;
		nlTranslate( 0.0f, 0.0f, -16.0f ) ;
		mtx_store_d( &room_mtx[i] ) ;
		pane_mtx_set( i, p ) ;
	}
	CORNER_PUT( -8.25f, 8.25f, DEG( 45 ) ) ;
	CORNER_PUT( -8.25f, -8.25f, DEG( 315 ) ) ;
	CORNER_PUT( 8.25f, 8.25f, DEG( 135 ) ) ;
	CORNER_PUT( 8.25f, -8.25f, DEG( 225 ) ) ;
}

/* the rooms' frames, and what is behind each pane */
static void room_draw( void )
{
	Sint32 i, j ;
	PANE *p ;
	MATRIX *m ;

	m = room_mtx ;
	for( i = 0 ; i < ROOM_MAX ; m ++, i ++ ) {
		if( ROOM_CK( i ) ) {
			p = &pane[i * ROOM_PANE] ;
			mtx_load_d( m ) ;
			obj_put_lit( stg02_obj[OBJ_FRAME_R] ) ;
			obj_put( stg02_obj[OBJ_FRAME_MR] ) ;
			obj_put( stg02_obj[OBJ_FRAME_ML] ) ;
			obj_put( stg02_obj[OBJ_FRAME_L] ) ;
			for( j = 0 ; j < ROOM_PANE ; p ++, j ++ ) {
				if( !p->off ) obj_put( stg02_obj[pane_no[j]] ) ;
				else obj_put( stg02_obj[pane_no2[j]] ) ;
			}
		}
	}
}

/* the fog, which closes in for a burst and opens again */
static void fog_main( void )
{
	Sint32 start, end ;
	Sint32 i ;
	Float *p ;

	fog_busy = 1 ;
	end = 80 ;
	start = 0 ;
	fog_density = 1000.0f ;
	if( burst_wait ) {
		if( burst_wait < BURST_ROOM ) {
			end = burst_wait * 28 / BURST_ROOM + 80 ;
			start = burst_wait * 95 / BURST_ROOM ;
			fog_density = fog_density + ( 600.0f - fog_density ) * burst_wait * 0.05f ;
		}
		else {
			end = 108 ;
			start = 95 ;
			fog_density = 600.0f ;
		}
	}
	fog_color = 0xFF000000 ;
	p = fog_table ;
	for( i = 0 ; i < start ; i ++, p ++ ) *p = 1.0f ;
	for( i = start ; i < end ; i ++, p ++ ) *p = 1.0f - ( i - start ) / ( Float )( end - start ) ;
	for( i = end ; i < FOG_TBL_MAX ; i ++, p ++ ) *p = 0.0f ;
	fog_busy = 0 ;
}

/* the panes as they were in the frame a replay shows */
static void pane_replay( void )
{
	Sint32 i ;
	VECTOR v ;

	if( replay_frame == ( rec_last + 1 ) % REC_MAX ) {
		if( rec_now->who == 1 ) {
			v.x = pl_info[0].x ;
			v.y = pl_info[0].y ;
			v.z = pl_info[0].z ;
			burst_pos.x = BODY_POS( 0 )->x ;
			burst_pos.y = 1.7f ;
			burst_pos.z = BODY_POS( 0 )->z ;
			pane[rec_now->no].state = PANE_NEW ;
		}
		else if( rec_now->who == 2 ) {
			v.x = pl_info[1].x ;
			v.y = pl_info[1].y ;
			v.z = pl_info[1].z ;
			burst_pos.x = BODY_POS( 1 )->x ;
			burst_pos.y = 1.7f ;
			burst_pos.z = BODY_POS( 1 )->z ;
			pane[rec_now->no].state = PANE_NEW ;
		}
	}
	if( rec_last == ( replay_frame + 1 ) % REC_MAX ) {
		for( i = 0 ; i < WINDOW_MAX ; i ++ ) pane[i].state = PANE_NONE ;
	}
	burst_wait = rec_now->wait ;
	burst_room = rec_now->room ;
	for( i = 0 ; i < WINDOW_MAX ; i ++ ) pane[i].off = rec_now->off[i] ;
	rec_last = replay_frame ;
}

/* break the pane a fighter is thrown at */
static void pane_ck( void )
{
	Sint32 i, room, near ;
	PANE *p ;
	Float min, len ;
	VECTOR d, v ;

	if( fight_stat == FS_RESULT && fight_stat_old != FS_RESULT && burst_wait == 0 ) {
		p = pane ;
		i = WINDOW_MAX ;
		while( i ) {
			if( p->state ) p->state = PANE_NONE ;
			p ++ ;
			i -- ;
		}
	}
	if( fight_stat == FS_START && fight_stat_old != FS_START ) {
		p = pane ;
		i = WINDOW_MAX ;
		while( i ) {
			if( p->state ) p->state = PANE_NONE ;
			p ++ ;
			i -- ;
		}
		burst_room = ROOM_NONE ;
		burst_wait = 0 ;
	}
	rec[rec_no].wait = burst_wait ;
	rec[rec_no].room = burst_room ;
	for( i = 0 ; i < WINDOW_MAX ; i ++ ) rec[rec_no].off[i] = pane[i].off ;
	if( pl_info[0].wall_touch == WT_BREAK || pl_info[0].slam == SLAM_WALL ) {
		v.x = pl_info[0].x ;
		v.y = pl_info[0].y ;
		v.z = pl_info[0].z ;
		burst_pos.x = BODY_POS( 0 )->x ;
		burst_pos.y = 1.7f ;
		burst_pos.z = BODY_POS( 0 )->z ;
		rec[rec_no].who = 1 ;
	}
	else if( pl_info[1].wall_touch == WT_BREAK || pl_info[1].slam == SLAM_WALL ) {
		v.x = pl_info[1].x ;
		v.y = pl_info[1].y ;
		v.z = pl_info[1].z ;
		burst_pos.x = BODY_POS( 1 )->x ;
		burst_pos.y = 1.7f ;
		burst_pos.z = BODY_POS( 1 )->z ;
		rec[rec_no].who = 2 ;
	}
	else {
		rec[rec_no].who = 0 ;
		return ;
	}
	min = 10000.0f ;
	room = 0 ;
	for( i = 0 ; i < ROOM_MAX ; i ++ ) {
		p = &pane[i * ROOM_PANE] + PANE_MID ;
		d.x = v.x - p->pos.x ;
		d.y = v.y - p->pos.y ;
		d.z = v.z - p->pos.z ;
		len = nlScalor2( &d ) ;
		if( min > len ) {
			room = i ;
			min = len ;
		}
	}
	near = PANE_MID ;
	p = &pane[room * ROOM_PANE] ;
	for( i = 0 ; i < ROOM_PANE ; i ++, p ++ ) {
		if( i == PANE_MID ) continue ;
		d.x = v.x - p->pos.x ;
		d.y = v.y - p->pos.y ;
		d.z = v.z - p->pos.z ;
		len = nlScalor2( &d ) ;
		if( min > len ) {
			near = i ;
			min = len ;
		}
	}
	pane[room * ROOM_PANE + near].state = PANE_NEW ;
	rec[rec_no].no = room * ROOM_PANE + near ;
}

/* a pane bursts, two frames after the fighter is thrown at it, with the effects at burst_pos */
static void burst_main( void )
{
	Sint32 i ;
	PANE *p ;

	p = pane ;
	i = WINDOW_MAX ;
	while( i ) {
		switch( p->state ) {
		case PANE_NONE :
			break ;
		case PANE_NEW :
			p->time = 2 ;
			p->state = PANE_WAIT ;
			if( fight_stat != FS_REPLAY ) burst_room2 = p->room ;
			burst_wait = BURST_WAIT_TIME ;
			stg_burst = STG_BURST_ON ;
			break ;
		case PANE_WAIT :
			if( !game_hold ) p->time -- ;
			if( p->time == 0 ) {
				p->smoke = SMOKE_TIME ;
				p->unk_0C = -0.15f ;
				p->unk_10 = 0.99f ;
				p->time = PANE_TIME ;
				p->state = PANE_ON ;
				spark_init( p ) ;
				trail_init( p ) ;
				shard_init( p ) ;
				chip_init( p ) ;
				flash_time = FLASH_TIME ;
				snd_se( SE_BREAK ) ;
			}
			stg_burst = STG_BURST_ON ;
			break ;
		case PANE_ON :
			if( !game_hold ) {
				p->time -- ;
				if( !p->time ) p->state = PANE_END ;
			}
			if( p->time == PANE_TIME_OFF ) {
				if( game_mode != MODE_SURVIVAL || play_stat ) p->off = 1 ;
			}
			if( p->time > 60 ) stg_burst = STG_BURST_ON ;
			break ;
		case PANE_END :
			break ;
		}
		if( p->state == PANE_ON ) {
			if( p->time ) {
				if( p->time < PANE_TIME - 1 ) {
					if( p->smoke ) smoke_draw( p ) ;
				}
				spark_main( p ) ;
				trail_main( p ) ;
				shard_main( p ) ;
				chip_main( p ) ;
				flash_draw( p ) ;
			}
		}
		p ++ ;
		i -- ;
	}
	if( fight_stat != FS_REPLAY && !game_hold ) {
		if( burst_wait ) {
			if( burst_wait > BURST_ROOM ) burst_room = burst_room2 ;
			else burst_room = ROOM_NONE ;
			burst_wait -- ;
			if( !burst_wait ) burst_room = ROOM_NONE ;
		}
	}
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
}

static void smoke_draw( PANE *p )
{
	Uint16 t ;
	Float y, a, r, len ;
	VECTOR pos, v ;

	nlObjPutSetTrnslMode( BLEND_INV_COLOR, BLEND_ONE ) ;
	t = p->smoke ;
	y = -1.09f + ( SMOKE_TIME - t ) * ( 0.25f / SMOKE_TIME ) ;
	if( t < 45 ) a = t * ( 1.0f / 45 ) ;
	else a = 0.99f ;
	pos.x = burst_pos.x ;
	pos.y = burst_pos.y + y ;
	pos.z = burst_pos.z ;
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
	mtx_scale_xy( 0.5f, 0.63f ) ;
	obj_put_lit_a( stg02_obj[smoke_no[SMOKE_TIME - t]], a ) ;
	ring_put( p ) ;
	if( !game_hold ) {
		if( p->smoke ) p->smoke -- ;
	}
}

static void flash_draw( PANE *p )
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
		scale = 0.2f + ( t - 1 ) * 0.5f ;
		if( t < 3 ) a = 0.99f ;
		else a = 0.99f - ( t - 3 ) * ( 0.99f * ( 1.0f / 12.0f ) ) ;
		v.x = burst_pos.x - cam_x ;
		v.y = burst_pos.y - cam_y + 0.5f ;
		v.z = burst_pos.z - cam_z ;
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
		obj_put_lit_a( stg02_obj[OBJ_FLASH], a ) ;
	}
}

/* a ring that spreads over the floor */
static void ring_put( PANE *p )
{
	Sint32 t, ang ;
	Float scale, a ;

	t = SMOKE_TIME - p->smoke ;
	if( t < 10 ) scale = 1.0f + t * 0.15f ;
	else scale = 2.5f ;
	if( t < 10 ) a = 0.99f ;
	else if( t < 30 ) a = 0.99f - ( t - 10 ) * ( 0.99f / 20 ) ;
	else a = 0.0f ;
	ang = p->room * DEG( 90 ) ;
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	mtx_load_d( &view_mtx ) ;
	nlTranslate( burst_pos.x, 1.05f, burst_pos.z ) ;
	mtx_rot_y( ang ) ;
	nlScale( scale, 1.0f, scale ) ;
	scale_set( scale ) ;
	obj_put_lit_a( stg02_obj[OBJ_RING], a ) ;
}

/* the sparks fly from the pane into the middle */
static void spark_init( PANE *p )
{
	SPARK *q ;
	Sint32 i ;

	q = spark ;
	i = SPARK_MAX ;
	while( i ) {
		q->pos.x = burst_pos.x + ( nlRandom() - 0.5f ) * 0.2f ;
		q->pos.y = burst_pos.y + ( nlRandom() - 0.5f ) * 1.0f ;
		q->pos.z = burst_pos.z + ( nlRandom() - 0.5f ) * 0.2f ;
		q->scale = 0.05f + nlRandom() * 0.1f ;
		switch( p->room ) {
		case ROOM_NZ :
			q->v.x = ( nlRandom() - 0.5f ) * 0.2f ;
			q->v.y = ( nlRandom() - 0.5f ) * 0.2f ;
			q->v.z = 0.02f + nlRandom() * 0.15f ;
			break ;
		case ROOM_NX :
			q->v.x = 0.02f + nlRandom() * 0.15f ;
			q->v.y = ( nlRandom() - 0.5f ) * 0.2f ;
			q->v.z = ( nlRandom() - 0.5f ) * 0.2f ;
			break ;
		case ROOM_PZ :
			q->v.x = ( nlRandom() - 0.5f ) * 0.2f ;
			q->v.y = ( nlRandom() - 0.5f ) * 0.2f ;
			q->v.z = -0.02f - nlRandom() * 0.15f ;
			break ;
		case ROOM_PX :
			q->v.x = -0.02f - nlRandom() * 0.15f ;
			q->v.y = ( nlRandom() - 0.5f ) * 0.2f ;
			q->v.z = ( nlRandom() - 0.5f ) * 0.2f ;
			break ;
		}
		q->alpha = 0.99999f ;
		q->no = SPARK_BRIGHT ;
		q->max = SPARK_TIME ;
		q->time = 40 + nlRand() % 30 ;
		q ++ ;
		i -- ;
	}
}

static void spark_main( PANE *p )
{
	SPARK *q ;
	Sint32 i ;

	if( !game_hold ) {
		q = spark ;
		i = SPARK_MAX ;
		while( i ) {
			if( q->time ) {
				if( q->time < SPARK_TIME ) {
					q->pos.x += q->v.x ;
					q->pos.y += q->v.y ;
					q->pos.z += q->v.z ;
					q->v.y -= 0.005f ;
					switch( p->room ) {
					case ROOM_NZ :
						q->v.z *= 0.97f ;
						break ;
					case ROOM_NX :
						q->v.x *= 0.97f ;
						break ;
					case ROOM_PZ :
						q->v.z *= 0.97f ;
						break ;
					case ROOM_PX :
						q->v.x *= 0.97f ;
						break ;
					}
					q->alpha = ( Float )q->time / q->max - 0.00001f ;
					q->no = q->alpha * 9.0f ;
				}
				q->time -- ;
			}
			q ++ ;
			i -- ;
		}
	}
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	q = spark ;
	i = SPARK_MAX ;
	while( i ) {
		if( q->time && q->time < SPARK_TIME ) {
			mtx_load_d( &view_mtx ) ;
			nlTranslate( q->pos.x, q->pos.y, q->pos.z ) ;
			mtx_rot_y( cam_ang_y ) ;
			mtx_rot_x( -cam_ang_x ) ;
			mtx_scale_xy( q->scale, q->scale ) ;
			obj_put_lit_a( stg02_obj[spark_no[q->no]], q->alpha ) ;
		}
		q ++ ;
		i -- ;
	}
}

static void shard_init( PANE *p )
{
	SHARD *q ;
	Sint32 i ;

	q = shard ;
	i = SHARD_MAX ;
	while( i ) {
		q->pos.x = burst_pos.x + ( nlRandom() - 0.5f ) * 0.2f ;
		q->pos.y = burst_pos.y + ( nlRandom() - 0.5f ) * 1.5f ;
		q->pos.z = burst_pos.z + ( nlRandom() - 0.5f ) * 0.2f ;
		q->scale = 0.2f + nlRandom() * 0.2f ;
		switch( p->room ) {
		case ROOM_NZ :
			q->v.x = ( nlRandom() - 0.5f ) * 0.3f ;
			q->v.y = ( nlRandom() - 0.5f ) * 0.3f ;
			q->v.z = 0.1f + nlRandom() * 0.2f ;
			break ;
		case ROOM_NX :
			q->v.x = 0.1f + nlRandom() * 0.2f ;
			q->v.y = ( nlRandom() - 0.5f ) * 0.3f ;
			q->v.z = ( nlRandom() - 0.5f ) * 0.3f ;
			break ;
		case ROOM_PZ :
			q->v.x = ( nlRandom() - 0.5f ) * 0.3f ;
			q->v.y = ( nlRandom() - 0.5f ) * 0.3f ;
			q->v.z = -0.1f - nlRandom() * 0.2f ;
			break ;
		case ROOM_PX :
			q->v.x = -0.1f - nlRandom() * 0.2f ;
			q->v.y = ( nlRandom() - 0.5f ) * 0.3f ;
			q->v.z = ( nlRandom() - 0.5f ) * 0.3f ;
			break ;
		}
		q->ry = nlRand() ;
		q->rz = nlRand() ;
		q->ry_add = nlRand() % 0x1FF ;
		q->rz_add = nlRand() % 0x1FF ;
		q->max = SHARD_TIME ;
		q->time = 40 + nlRand() % 30 ;
		q->no = nlRand() % 3 ;
		q ++ ;
		i -- ;
	}
}

static void shard_main( PANE *p )
{
	SHARD *q ;
	Sint32 i ;

	if( !game_hold ) {
		q = shard ;
		i = SHARD_MAX ;
		while( i ) {
			if( q->time ) {
				if( q->time < SHARD_TIME ) {
					q->pos.x += q->v.x ;
					q->pos.y += q->v.y ;
					q->pos.z += q->v.z ;
					q->v.y -= 0.01f ;
					switch( p->room ) {
					case ROOM_NZ :
						q->v.z *= 0.8f ;
						break ;
					case ROOM_NX :
						q->v.x *= 0.8f ;
						break ;
					case ROOM_PZ :
						q->v.z *= 0.8f ;
						break ;
					case ROOM_PX :
						q->v.x *= 0.8f ;
						break ;
					}
					q->ry += q->ry_add ;
					q->rz += q->rz_add ;
				}
				q->time -- ;
			}
			q ++ ;
			i -- ;
		}
	}
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	q = shard ;
	fade_color_set( 0.7f, 0.5f, 0.5f ) ;
	nlObjPutSetGlobalAmbience( 0.9f ) ;
	i = SHARD_MAX ;
	while( i ) {
		if( q->time && q->time < SHARD_TIME ) {
			mtx_load_d( &view_mtx ) ;
			nlTranslate( q->pos.x, q->pos.y, q->pos.z ) ;
			mtx_rot_y( q->ry ) ;
			mtx_rot_z( q->rz ) ;
			mtx_scale_xy( q->scale, q->scale ) ;
			obj_put_lit( stg02_obj[shard_no[q->no]] ) ;
		}
		q ++ ;
		i -- ;
	}
	stg_light_put() ;
}

/* the trails of the first sparks */
static void trail_init( PANE *p )
{
	SPARK *q ;
	TRAIL *t ;
	Sint32 i, j ;

	q = spark ;
	t = &trail[0][0] ;
	i = TRAIL_MAX ;
	while( i ) {
		j = TRAIL_LEN ;
		while( j ) {
			t->pos.x = q->pos.x ;
			t->pos.y = q->pos.y ;
			t->pos.z = q->pos.z ;
			t->scale = q->scale ;
			t->alpha = q->alpha ;
			t->no = q->no ;
			t ++ ;
			j -- ;
		}
		q ++ ;
		i -- ;
	}
}

static void trail_main( PANE *p )
{
	SPARK *q ;
	TRAIL *t ;
	Sint32 i, j ;
	Float a, s ;
	VECTOR v, d ;

	if( !game_hold ) {
		q = spark ;
		for( i = 0 ; i < TRAIL_MAX ; q ++, i ++ ) {
			t = trail[i] ;
			if( q->time ) {
				if( q->time < SPARK_TIME ) {
					v.x = 0.0f ;
					v.y = 0.0f ;
					v.z = 0.0f ;
					d.x = ( q->pos.x - t->pos.x ) * 0.05f ;
					d.y = ( q->pos.y - t->pos.y ) * 0.05f ;
					d.z = ( q->pos.z - t->pos.z ) * 0.05f ;
					a = 1.0f ;
					s = 1.0f ;
					j = TRAIL_LEN ;
					while( j ) {
						t->pos.x = q->pos.x - v.x ;
						t->pos.y = q->pos.y - v.y ;
						t->pos.z = q->pos.z - v.z ;
						t->scale = q->scale * s ;
						t->alpha = q->alpha ;
						t->no = q->no * a ;
						v.x += d.x ;
						v.y += d.y ;
						v.z += d.z ;
						a *= 0.88f ;
						s += 0.3f ;
						t ++ ;
						j -- ;
					}
				}
			}
		}
	}
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	q = spark ;
	for( i = 0 ; i < TRAIL_MAX ; q ++, i ++ ) {
		if( q->time && q->time < SPARK_TIME ) {
			t = &trail[i][1] ;
			for( j = 1 ; j < TRAIL_LEN ; j ++ ) {
				mtx_load_d( &view_mtx ) ;
				nlTranslate( t->pos.x, t->pos.y, t->pos.z ) ;
				mtx_rot_y( cam_ang_y ) ;
				mtx_rot_x( -cam_ang_x ) ;
				mtx_scale_xy( t->scale, t->scale ) ;
				obj_put_lit_a( stg02_obj[spark_no[t->no]], t->alpha ) ;
				t ++ ;
			}
		}
	}
}

/* the streaks: each starts close to the burst and ends 1 further into the middle, wider apart */
static void chip_init( PANE *p )
{
	CHIP *q ;
	Sint32 i ;
	VECTOR d ;

	q = chip ;
	i = CHIP_MAX ;
	while( i ) {
		switch( p->room ) {
		case ROOM_NZ :
			d.x = ( nlRandom() - 0.5f ) * 2.0f ;
			d.y = ( nlRandom() - 0.5f ) * 1.5f ;
			q->pos.x = burst_pos.x + d.x * 0.2f ;
			q->pos.y = burst_pos.y + d.y * 0.7f ;
			q->pos.z = burst_pos.z ;
			q->end.x = burst_pos.x + d.x ;
			q->end.y = burst_pos.y + d.y ;
			q->end.z = burst_pos.z + 1.0f ;
			q->v.x = d.x * 0.03f ;
			q->v.y = d.y * 0.03f ;
			q->v.z = 0.0f ;
			break ;
		case ROOM_NX :
			d.y = ( nlRandom() - 0.5f ) * 1.5f ;
			d.z = ( nlRandom() - 0.5f ) * 2.0f ;
			q->pos.x = burst_pos.x ;
			q->pos.y = burst_pos.y + d.y * 0.7f ;
			q->pos.z = burst_pos.z + d.z * 0.2f ;
			q->end.x = burst_pos.x + 1.0f ;
			q->end.y = burst_pos.y + d.y ;
			q->end.z = burst_pos.z + d.z ;
			q->v.x = 0.0f ;
			q->v.y = d.y * 0.03f ;
			q->v.z = d.z * 0.03f ;
			break ;
		case ROOM_PZ :
			d.x = ( nlRandom() - 0.5f ) * 2.0f ;
			d.y = ( nlRandom() - 0.5f ) * 1.5f ;
			q->pos.x = burst_pos.x + d.x * 0.2f ;
			q->pos.y = burst_pos.y + d.y * 0.7f ;
			q->pos.z = burst_pos.z ;
			q->end.x = burst_pos.x + d.x ;
			q->end.y = burst_pos.y + d.y ;
			q->end.z = burst_pos.z - 1.0f ;
			q->v.x = d.x * 0.03f ;
			q->v.y = d.y * 0.03f ;
			q->v.z = 0.0f ;
			break ;
		case ROOM_PX :
			d.y = ( nlRandom() - 0.5f ) * 1.5f ;
			d.z = ( nlRandom() - 0.5f ) * 2.0f ;
			q->pos.x = burst_pos.x ;
			q->pos.y = burst_pos.y + d.y * 0.7f ;
			q->pos.z = burst_pos.z + d.z * 0.2f ;
			q->end.x = burst_pos.x - 1.0f ;
			q->end.y = burst_pos.y + d.y ;
			q->end.z = burst_pos.z + d.z ;
			q->v.x = 0.0f ;
			q->v.y = d.y * 0.03f ;
			q->v.z = d.z * 0.03f ;
			break ;
		}
		q->len = nlRandom() * 0.5f ;
		q->alpha = 1.0f ;
		q->fade = 0.06f + nlRandom() * 0.03f ;
		q->time = 50 ;
		q ++ ;
		i -- ;
	}
}

static void chip_main( PANE *p )
{
	CHIP *q ;
	Sint32 i ;
	VECTOR n, v, dir ;
	MATRIX m ;

	if( !game_hold ) {
		q = chip ;
		i = CHIP_MAX ;
		while( i ) {
			if( q->time ) {
				q->end.x += q->v.x ;
				q->end.y += q->v.y ;
				q->end.z += q->v.z ;
				q->len += 0.5f ;
				if( q->len > 3.0f ) {
					q->len = 3.0f ;
					if( q->alpha > 0.0f ) q->alpha -= q->fade ;
				}
				q->time -- ;
			}
			q ++ ;
			i -- ;
		}
	}
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	q = chip ;
	i = CHIP_MAX ;
	while( i ) {
		if( q->time ) {
			v.x = cam_x - q->pos.x ;
			v.y = cam_y - q->pos.y ;
			v.z = cam_z - q->pos.z ;
			dir.x = q->end.x - q->pos.x ;
			dir.y = q->end.y - q->pos.y ;
			dir.z = q->end.z - q->pos.z ;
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
			nlTranslate( q->pos.x, q->pos.y, q->pos.z ) ;
			mtx_mul_pref( &m ) ;
			nlScale( q->alpha * 0.3f, 1.0f, q->len ) ;
			scale_set( 3.0f ) ;
			obj_put_lit_a( stg02_obj[OBJ_STREAK], q->alpha ) ;
		}
		q ++ ;
		i -- ;
	}
}

Sint32 stg02_room_ck( Float x, Float z )
{
	ROOM_BOX *p ;
	Sint32 i ;

	p = room_box ;
	i = ROOM_MAX ;
	while( i ) {
		if( p->x0 <= x && p->x1 >= x && p->z0 <= z && p->z1 >= z ) return 1 ;
		p ++ ;
		i -- ;
	}
	return 0 ;
}

/* put the matrix on the line from the camera to the light, turned as the flare is */
#define FLARE_PLACE_MTX( rate ) \
	r = ( rate ) / len ; \
	pos.x = cam_x + v.x * r ; \
	pos.y = cam_y + v.y * r ; \
	pos.z = cam_z + v.z * r ; \
	mtx_load_d( &view_mtx ) ; \
	nlTranslateV( &pos ) ; \
	mtx_mul_d( &flare_mtx )

#define FLARE_DIST1( d, lo, width ) \
	d = ( lo ) + ( width ) * ( 1.0f - fsca_cos( ang ) )

#define FLARE_PUT1( no, dist, scale, a ) \
	nlTranslate( dist, dist, 0.0f ) ; \
	mtx_scale_xy( scale, scale ) ; \
	obj_put_lit_a( efc_obj[no], a )

/* lamp no's flare in the lens */
static void flare_draw( VECTOR *p, Sint32 no )
{
	VECTOR v, pos, light ;
	Sint32 ang ;
	Float len, r, a, a2, d ;

	if( draw_load > 5 ) return ;	/* from DRAW_LOAD_FULL on */
	light.x = p->x ;
	light.y = p->y + 1.0f ;
	light.z = p->z ;
	ang = ( cam_ang_y - no * DEG( 90 ) + DEG( 315 ) ) & 0xFFFF ;
	nlUnitMatrix() ;
	mtx_rot_y( cam_ang_y ) ;
	mtx_rot_x( -cam_ang_x ) ;
	mtx_rot_z( ang + DEG( 180 ) ) ;
	mtx_store_d( &flare_mtx ) ;
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	v.x = light.x - cam_x ;
	v.y = light.y - cam_y ;
	v.z = light.z - cam_z ;
	len = nlScalor( &v ) ;

	a = 0.55f + 0.25f * nlRandom() ;
	FLARE_DIST1( d, 0.025f, 0.06f ) ;
	FLARE_PLACE_MTX( 0.48f ) ;
	nlPushMatrix( NULL ) ;
	FLARE_PUT1( EFC_GHOST, d, 0.02f, a * 0.7f ) ;
	nlPopMatrix( 1 ) ;
	FLARE_PUT1( EFC_GHOST, -d, 0.03f, a * 0.3f ) ;

	FLARE_DIST1( d, 0.04f, 0.15f ) ;
	FLARE_PLACE_MTX( 0.47f ) ;
	nlPushMatrix( NULL ) ;
	FLARE_PUT1( EFC_GHOST_RAINBOW, d, 0.02f, a ) ;
	nlPopMatrix( 1 ) ;
	FLARE_PUT1( EFC_GHOST_RAINBOW, -d, 0.02f, a * 0.3f ) ;

	a2 = 0.55f + 0.25f * nlRandom() ;
	FLARE_DIST1( d, 0.06f, 0.25f ) ;
	FLARE_PLACE_MTX( 0.46f ) ;
	FLARE_PUT1( EFC_GHOST, d, 0.01f, a2 * 0.5f ) ;

	FLARE_DIST1( d, 0.06f, 0.28f ) ;
	FLARE_PLACE_MTX( 0.45f ) ;
	FLARE_PUT1( EFC_GHOST_RING, d, 0.03f, a2 ) ;
}

/* the room the camera has gone back into */
static void cam_room_ck( void )
{
	Sint32 i, n ;
	VECTOR *p ;
	Float min, len ;
	VECTOR v ;

	n = 0 ;
	min = 10000000.0f ;
	p = room_pos ;
	i = ROOM_MAX ;
	while( i ) {
		v.x = cam_x - p->x ;
		v.y = 0.0f ;
		v.z = cam_z - p->z ;
		len = nlScalor2( &v ) ;
		if( min > len ) {
			n = ROOM_MAX - i ;
			min = len ;
		}
		p ++ ;
		i -- ;
	}
	cam_room = ROOM_NONE ;
	if( n == ROOM_NZ ) {
		if( cam_z < -10.0f ) cam_room = ROOM_NZ ;
	}
	else if( n == ROOM_NX ) {
		if( cam_x < -10.0f ) cam_room = ROOM_NX ;
	}
	else if( n == ROOM_PZ ) {
		if( cam_z > 10.0f ) cam_room = ROOM_PZ ;
	}
	else if( n == ROOM_PX ) {
		if( cam_x > 10.0f ) cam_room = ROOM_PX ;
	}
}

/* survival's things to pick up: one falls when the player's opponent is beaten, and when it is hit while down */
static void item_main( void )
{
	Sint32 i, n ;

	if( game_mode == MODE_SURVIVAL && play_stat == PLAY_ONE ) {
		if( pl_info[0].entry == 1 ) n = 0 ;
		else n = 1 ;
		if( fight_stat_old == FS_PLAY && fight_stat == FS_END && pl_info[n].life && ( time_left || time_frac ) ) item_set() ;
		if( pl_info[n ^ 1].act == ACT_DOWN_HIT && item_act[n ^ 1] != ACT_DOWN_HIT ) item_set() ;
		if( pl_info[0].entry ) n = 0 ;		/* not used again */
		else n = 1 ;
		item_draw() ;
		for( i = 0 ; i < PL_MAX ; i ++ ) item_act[i] = pl_info[i].act ;
	}
}

static void item_set( void )
{
	Sint32 n ;
	ITEM *p ;
	VECTOR *q ;
	Sint32 ang ;
	Float dist, r ;
	VECTOR v, d ;

	if( !pl_info[0].entry ) n = 0 ;
	else n = 1 ;
	p = &item[item_no] ;
	item_no = ( item_no + 1 ) % ITEM_MAX ;
	p->kind = item_kind_get() ;
	q = BONE_POS( n, BONE_CHEST ) ;
	p->pos.x = q->x ;
	p->pos.y = q->y ;
	p->pos.z = q->z ;
	if( stage_hit( &ang, &dist, p->pos.x, p->pos.z ) ) {
		v.x = -p->pos.x ;
		v.y = 0.0f ;
		v.z = -p->pos.z ;
		nlVoidUnitVector( &v ) ;
		dist += 0.3f ;
		p->pos.x += dist * v.x ;
		p->pos.z += dist * v.z ;
	}
	v.x = cam_look_x - cam_x ;
	d.x = pl_info[n].x - pl_info[n ^ 1].x ;
	v.y = 0.0f ;
	d.y = 0.0f ;
	v.z = cam_look_z - cam_z ;
	d.z = pl_info[n].z - pl_info[n ^ 1].z ;
	nlVoidUnitVector( &v ) ;
	nlVoidUnitVector( &d ) ;
	dist = nlRandom() ;
	r = 1.0f + dist ;
	dist = 1.0f - dist ;
	v.x = ( v.x * r + dist * d.x ) * 0.5f ;
	v.z = ( v.z * r + dist * d.z ) * 0.5f ;
	p->v.x = v.x * item_data[p->kind].speed ;
	p->v.z = v.z * item_data[p->kind].speed ;
	p->v.y = item_data[p->kind].vy ;
	p->alpha = 0.999f ;
	p->scale = 1.0f ;
	p->ang = item_data[p->kind].ang ;
	p->ry = 0 ;
	p->rz = 0 ;
	p->time = item_data[p->kind].time ;
	p->state = ITEM_FALL ;
}

/* move them and draw them */
static void item_draw( void )
{
	Sint32 i ;
	ITEM *p ;
	Sint32 rx, ry ;
	VECTOR light ;

	if( !game_hold ) {
		p = item ;
		i = ITEM_MAX ;
		while( i ) {
			if( p->time ) {
				switch( p->state ) {
				case ITEM_FALL :
					item_fall( p ) ;
					break ;
				case ITEM_STAY :
					item_stay( p ) ;
					break ;
				case ITEM_TAKE :
					item_take( p ) ;
					break ;
				}
				p->time -- ;
			}
			p ++ ;
			i -- ;
		}
	}
	item_ck() ;
	rx = cam_ang_x ;
	ry = cam_ang_y ;
	fade_color_set( 1.0f, 1.0f, 1.0f ) ;
	nlObjPutSetGlobalAmbience( 0.8f ) ;
	light.x = fsca_sin( ry ) * fsca_cos( rx ) ;
	light.y = fsca_sin( rx ) ;
	light.z = fsca_cos( ry ) * fsca_cos( rx ) ;
	stg_light_set( &light ) ;
	p = item ;
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	i = ITEM_MAX ;
	while( i ) {
		if( p->time ) {
			mtx_load_d( &view_mtx ) ;
			nlTranslate( p->pos.x, p->pos.y, p->pos.z ) ;
			mtx_rot_y( cam_ang_y + p->ry ) ;
			mtx_rot_z( p->rz ) ;
			nlScale( p->scale, p->scale, p->scale ) ;
			scale_set( p->scale ) ;
			obj_put_lit_a( stg02_obj[item_obj[p->kind]], p->alpha ) ;
			if( p->kind == IK_10000 ) {
				nlObjPutCheapEnvMap( stg02_obj[OBJ_LIPSTICK_CASE] ) ;
				obj_put_a( stg02_obj[OBJ_LIPSTICK_CASE], p->alpha ) ;
			}
			mtx_load_d( &view_mtx ) ;
			nlTranslate( p->pos.x, 1.05f, p->pos.z ) ;
			obj_put_lit_a( stg02_obj[OBJ_ITEM_SHADOW], 0.8f ) ;
		}
		p ++ ;
		i -- ;
	}
}

/* one flickers for its last two seconds */
#define ITEM_ALPHA( p ) \
	if( p->time < 120 ) p->alpha = 0.5f + p->time % 2 * 0.3f ; \
	else p->alpha = 0.999f

/* it stops at a wall, and at its place above the floor */
static void item_fall( ITEM *p )
{
	Sint32 ang ;
	Float dist ;
	VECTOR v ;

	p->pos.x += p->v.x ;
	p->pos.y += p->v.y ;
	p->pos.z += p->v.z ;
	if( 0.0f != p->v.x || 0.0f != p->v.z ) {
		v.x = p->pos.x ;
		v.y = 0.0f ;
		v.z = p->pos.z ;
		nlVoidUnitVector( &v ) ;
		v.x = p->pos.x + v.x * 0.5f ;
		v.z = p->pos.z + v.z * 0.5f ;
		if( stage_hit( &ang, &dist, v.x, v.z ) ) {
			p->pos.x -= p->v.x ;
			p->pos.z -= p->v.z ;
			p->v.x = 0.0f ;
			p->v.z = 0.0f ;
		}
	}
	p->v.y -= 0.015f ;
	if( p->pos.y <= item_data[p->kind].y && p->v.y < 0.0f ) {
		p->pos.y = item_data[p->kind].y ;
		p->v.x = 0.0f ;
		p->v.y = 0.0f ;
		p->v.z = 0.0f ;
		p->state = ITEM_STAY ;
	}
	ITEM_ALPHA( p ) ;
}

/* each kind waits in its way */
static void item_stay( ITEM *p )
{
	switch( p->kind ) {
	case IK_10000 :
		p->ry += 0x100 ;
		ITEM_ALPHA( p ) ;
		break ;
	case IK_LIFE50 :
		item_float( p ) ;
		break ;
	case IK_LIFE_FULL :
		item_float2( p ) ;
		break ;
	case IK_5000 :
		item_turn( p ) ;
		break ;
	case IK_LIFE100 :
		item_swing( p ) ;
		break ;
	case IK_20000 :
		item_float( p ) ;
		break ;
	case IK_30000 :
		item_float3( p ) ;
		break ;
	}
}

static void item_swing( ITEM *p )
{
	p->v.y = fsca_sin( p->ang ) * 0.05f ;
	p->pos.y += p->v.y ;
	p->rz += p->ang ;
	if( p->rz > 0x400 ) p->ang = -0x100 ;
	else if( p->rz < -0x400 ) p->ang = 0x100 ;
	ITEM_ALPHA( p ) ;
}

static void item_turn( ITEM *p )
{
	p->pos.y += p->v.y ;
	p->v.y = fsca_cos( p->ang ) * 0.003f ;
	p->ang += 0x400 ;
	p->ry += 0x200 ;
	ITEM_ALPHA( p ) ;
}

static void item_float( ITEM *p )
{
	p->pos.y += p->v.y ;
	p->v.y = fsca_cos( p->ang ) * 0.003f ;
	p->ang += 0x400 ;
	ITEM_ALPHA( p ) ;
}

static void item_float2( ITEM *p )
{
	p->pos.y += p->v.y ;
	p->v.y = fsca_cos( p->ang ) * 0.002f ;
	p->ang += 0x200 ;
	ITEM_ALPHA( p ) ;
}

static void item_float3( ITEM *p )
{
	p->pos.y += p->v.y ;
	p->v.y = fsca_cos( p->ang ) * 0.005f ;
	p->ang += 0x400 ;
	ITEM_ALPHA( p ) ;
}

/* taken, it goes up, and flickers there */
static void item_take( ITEM *p )
{
	Sint32 n ;

	p->pos.y += 0.12f ;
	if( p->pos.y > 2.5f ) {
		p->pos.y = 2.5f ;
		p->ang = 0 ;
		p->ry = 0 ;
		p->alpha = 0.5f + p->time % 2 * 0.3f ;
	}
	else p->alpha = 0.999f ;
	if( p->time < 30 ) {		/* at the end it swells every eleven frames */
		n = p->time % 11 ;
		if( n > 7 ) p->scale = item_scale[n - 8] ;
		else p->scale = 1.0f ;
		p->rz = 0 ;
	}
	else p->rz += 0x1000 ;
}

/* whether the player takes one: from 30 frames after it falls */
static void item_ck( void )
{
	Sint32 i, n, none ;
	ITEM *p ;
	VECTOR v ;

	if( pl_info[0].entry == 1 ) n = 0 ;
	else n = 1 ;
	none = 1 ;
	p = item ;
	i = ITEM_MAX ;
	while( i ) {
		if( p->time && p->time < item_data[p->kind].time - 30 && p->state != ITEM_TAKE ) {
			v.x = p->pos.x - pl_info[n].x ;
			v.y = 0.0f ;
			v.z = p->pos.z - pl_info[n].z ;
			if( nlScalor2( &v ) < 0.25f ) {
				p->state = ITEM_TAKE ;
				p->time = 60 ;
				item_get( p->kind, &p->pos ) ;
				none = 0 ;
			}
		}
		p ++ ;
		i -- ;
	}
	if( !none ) snd_se( SE_ITEM ) ;
}

/* a kind at random */
static Sint32 item_kind_get( void )
{
	Uint32 n ;

	n = nlRand() % 70 ;
	if( n < 10 ) n = IK_10000 ;
	else if( n < 20 ) n = IK_LIFE50 ;
	else if( n < 30 ) n = IK_LIFE_FULL ;
	else if( n < 40 ) n = IK_5000 ;
	else if( n < 50 ) n = IK_LIFE100 ;
	else if( n < 60 ) n = IK_20000 ;
	else n = IK_30000 ;
	return n ;
}

/* how lit the panes are. While survival's rounds are won in a chain, lights run round them too. */
static void glow_main( void )
{
	Sint32 i, n ;
	PANE *p ;
	GLOW *g ;
	Float len, r ;
	VECTOR pos, v ;

	if( game_mode != MODE_SURVIVAL || play_stat || !chain_time ) {
		p = pane ;
		for( i = 0 ; i < WINDOW_MAX ; i ++, p ++ ) {
			n = i / ROOM_PANE ;
			p->light = 0.6f + 0.4f * fsca_cos( light_ang[n] ) ;
		}
		return ;
	}
	if( !game_hold ) {
		glow_cnt ++ ;
		if( glow_cnt == WINDOW_MAX * 2 ) glow_cnt = 0 ;
		n = glow_cnt / 2 ;
		g = glow ;
		p = pane ;
		for( i = 0 ; i < WINDOW_MAX ; i ++, p ++, g ++ ) {
			if( n == i ) g->time = 5 ;
			if( g->time ) {
				g->scale = 0.2f + g->time * 0.08f ;
				g->time -- ;
			}
			p->light = 0.8f + 0.2f * fsca_cos( light_ang2[i % ROOM_PANE] ) ;
		}
		for( i = 0 ; i < ROOM_PANE ; i ++ ) light_ang2[i] += 0x2000 ;
	}
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	g = glow ;
	i = WINDOW_MAX ;
	while( i ) {
		if( g->time ) {
			v.x = g->pos.x - cam_x ;
			v.y = g->pos.y - cam_y ;
			v.z = g->pos.z - cam_z ;
			len = nlScalor( &v ) ;
			r = ( len - 0.5f ) / len ;
			pos.x = cam_x + v.x * r ;
			pos.y = cam_y + v.y * r ;
			pos.z = cam_z + v.z * r ;
			mtx_load_d( &view_mtx ) ;
			nlTranslate( pos.x, pos.y, pos.z ) ;
			mtx_rot_y( cam_ang_y ) ;
			mtx_rot_x( -cam_ang_x ) ;
			mtx_scale_xy( g->scale, g->scale ) ;
			obj_put_lit_a( efc_obj[EFC_FLASH], 0.999f ) ;
		}
		g ++ ;
		i -- ;
	}
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
}

/* the panes in survival, lit from their rooms; near the end of a chain they flicker */
static void pane_draw2( void )
{
	Sint32 i ;
	PANE *p ;
	MATRIX *m ;
	Float a ;
	STG_STRIP *s, *t ;
	VECTOR v ;

	nlObjPutSetGlobalAmbience( 0.99f ) ;
	fade_color_set( 1.0f, 1.0f, 1.0f ) ;
	p = pane ;
	m = pane_mtx ;
	if( chain_time > 50 || chain_time % 4 > 1 ) {
		i = WINDOW_MAX ;
		while( i ) {
			if( burst_room == ROOM_NONE || p->room == burst_room ) {
				a = p->light ;
				mtx_load_d( m ) ;
				fade_color_set( a, a, a ) ;
				stg_light_set( &room_light[p->room] ) ;
				obj_put_lit( lit_pane ) ;
			}
			p ++ ;
			m ++ ;
			i -- ;
		}
	}
	else {
		i = WINDOW_MAX ;
		while( i ) {
			if( burst_room == ROOM_NONE || p->room == burst_room ) {
				a = p->light ;
				mtx_load_d( m ) ;
				fade_color_set( a, a, a ) ;
				obj_put_lit( stg02_obj[OBJ_PANE] ) ;
			}
			p ++ ;
			m ++ ;
			i -- ;
		}
	}
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	s = OBJ_STRIP( lit_pane ) ;
	while( s->pcw ) {
		t = s ;
		s = t + 1 ;
		t->shade = 1 ;		/* lit with a highlight */
		STG_STRIP_SKIP( s, t ) ;
	}
	stg_light_put() ;
}
