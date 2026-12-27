/* Stage 9: stage 2's square room, on a lift. At the start of the way arms fit glowing tubes into its first wall;
   then the walls fold away to four rooms, whose tubes show through lit panes and break as stage 2's do. The
   floor goes up a shaft, along and out, and at the end goes by the same stretch over and over. The walls'
   motions come from the stage's file. */
#include "types.h"
#include "matrix.h"
#include "sega.h"
#include "gamenow.h"
#include "player.h"
#include "camera.h"
#include "modelobj.h"
#include "sound.h"
#include "attract.h"
#include "stg.h"
#include "screen.h"
#include "plwork.h"
#include "stgnow.h"
#include "angle.h"

/* screen.c's; not in its header, as stg18.c calls it with no prototype */
extern Uint32 color_step( Uint32 from, Uint32 to, Sint16 n ) ;

#define RIDE_BEGIN		330			/* the frame of the ride a fight begins at, */
#define RIDE_DEMO		1789		/* and one in a demo */
#define ROOM_MAX		4			/* the rooms round the middle, */
#define ROOM_PANE		5			/* and the panes of each */
#define PANE_MID		2			/* the middle one of them */
#define WINDOW_MAX		( ROOM_MAX * ROOM_PANE )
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
#define BURST_ROOM		20			/* the other rooms are drawn again and the fog opens; */
/* and pane.time, once the pane bursts, from PANE_TIME */
#define PANE_TIME		90
#define PANE_TIME_OFF	85			/* the broken pane is put in */

/* how many models each part of the way has */
#define GATE_DRAW		14
#define SHAFT_DRAW		40
#define YARD_DRAW		43
#define YARD2_DRAW		8
#define YARD3_DRAW		17
#define EXIT_DRAW		31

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

/* frame, along the way */
#define RIDE_FOLD		390			/* the walls are down */
#define RIDE_OPEN		539			/* the rooms are there; under RIDE_WAIT it stops a frame before */
#define RIDE_SHAKE		579
#define RIDE_START		599
#define RIDE_GATE		959			/* the gate opens, and at 1079 it is open */
#define RIDE_ON			1019
#define RIDE_SHAFT		1079		/* the shaft is left behind */
#define RIDE_YARD		1300
#define RIDE_TOP		1499
#define RIDE_TOP2		1559
#define RIDE_SHUT		1619
#define RIDE_LOOP		1799		/* and from here to 1919 over and over */
#define RIDE_END		1919

/* cnt: the ride's sounds, one and then four thuds that shake the camera */
#define RIDE_SE			257
#define RIDE_THUD		446
#define RIDE_THUD2		471
#define RIDE_THUD3		496
#define RIDE_THUD4		526

/* the ride's sounds: it starts, the walls are folded, and a thud */
#define SE_RIDE			( SND_STG + 4 )
#define SE_FOLD			( SND_STG + 8 )
#define SE_THUD			( SND_STG + 5 )

/* lift_work: another lift, which goes by at the end of the ride */
#define LIFT_KIND		0			/* 0, it is there, by chance */
#define LIFT_ANG		1			/* its red light's */

/* whether the ride waits before the rooms are there */
#define RIDE_WAIT		( game_state == GS_SELECT || ( game_state == GS_ATTRACT && attract_scene == SCENE_VIEW ) )

/* the file's pointers were made for it to lie here */
#define DAT_BASE		0x0C0D0F38

typedef struct PANE {
	VECTOR	pos;			/* 0x00 */
	Float	unk_0C, unk_10;	/* 0xC: set, not read */
	Uint16	smoke;			/* 0x14: frames of the smoke left */
	Uint16	unk_16;			/* not used */
	Float	light;			/* 0x18: how lit it is; set, not read */
	Uint16	time;			/* 0x1C */
	Uint8	room;			/* 0x1E */
	Uint8	off;			/* 0x1F: 1, broken */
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

typedef TRAIL TRAIL_ROW[TRAIL_LEN];		/* a spark's */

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

/* the panes in a frame, for the replay */
typedef struct REC {
	Uint16	frame;			/* 0x00 */
	Uint16	wait;			/* 0x02: burst_wait */
	Uint8	off[WINDOW_MAX];	/* 0x04: 1, broken */
	Sint8	room;			/* 0x18: burst_room */
	Uint8	no;				/* 0x19: the pane a player is thrown at, */
	Uint8	who;			/* 0x1A: and the player, 1 or 2 */
} REC;

typedef struct POST9 {
	VECTOR	pos;			/* 0x0 */
	Sint32	ang;			/* 0xC */
} POST9;

static Sint32 *dat_top ;
static Sint32 **stg09_obj ;
static Sint32 trk_no ;					/* the frame of the walls' motions */
static Sint32 frame ;					/* along the way */
static Sint32 flash_time ;
static VECTOR burst_pos ;
static Sint8 burst_room ;				/* the only room drawn, or ROOM_NONE */
static Sint8 burst_room2 ;				/* and the one to be */
static Uint16 burst_wait ;				/* until the fog is open again */
static Uint16 rec_last ;				/* where the replay was a frame before */
static Uint8 demo_on ;					/* a demo has set frame */
static Sint32 room_ang ;
static Uint8 round_old ;
static Uint8 round_cnt ;				/* the times intro_pl has changed */
static Uint16 cnt ;						/* the same way, but never held */
static Sint32 lamp_ang ;
static Uint32 fog_col ;
/* the walls' motions in the stage's file: a value a frame, in metres or degrees */
static Float *wall_z, *wall_z2, *wall_z3, *wall_z4 ;		/* the four walls, */
static Float *wall_rx, *wall_rx2, *wall_rx3, *wall_rx4 ;
static Float *sill_z, *sill_z2, *sill_z3, *sill_z4 ;		/* what they stand on, */
static Float *arm_y, *arm_z, *arm_rz, *arm_rx ;				/* the arms at the outer places, */
static Float *arm2_y, *arm2_z, *arm2_rx, *arm2_rz ;			/* and at the inner two; */
static Float *tube_y, *tube_z, *tube_rx, *tube_ry, *tube_rz ;	/* the tubes they hold */
static Float *tube2_rx, *tube2_ry, *tube2_rz, *tube2_y, *tube2_z ;
static Sint32 *dat ;
#pragma aligndata8( stg09_mtx, arm_mtx, pane_mtx, room_mtx )
static MATRIX stg09_mtx ;
static MATRIX arm_mtx ;
static MATRIX pane_mtx[WINDOW_MAX] ;
static MATRIX room_mtx[ROOM_MAX] ;
static VECTOR ride ;					/* how far it has gone */
static VECTOR lift ;					/* where the other lift is */
static Float corner_light ;				/* flickers */
static Sint32 light_ang[ROOM_PANE] ;	/* the panes' light, by their place in the room */
static Sint32 lift_work[2] ;
static PANE pane[WINDOW_MAX] ;
static SPARK spark[SPARK_MAX] ;
static SHARD shard[SHARD_MAX] ;
static TRAIL_ROW trail[TRAIL_MAX] ;
static CHIP chip[CHIP_MAX] ;
static REC rec[REC_MAX] ;
static REC *rec_now ;					/* the frame a replay shows */
static Uint16 rec_no ;					/* the next to write */

/* the models of the stage's file that are drawn by name; L and R are the sides at -x and +x */
enum {
	OBJ_HINGE = 5,				/* what a wall turns on */
	OBJ_SILL = 12,				/* what it stands on */
	OBJ_SHAFT = 18,				/* the first of the shaft, which sets the light for shaft_no's */
	OBJ_FINGER = 30,
	OBJ_FRAME_R = 37,			/* the frame of a room */
	OBJ_FRAME_MR,
	OBJ_FRAME_ML,
	OBJ_FRAME_L,
	OBJ_FLOOR4,					/* a quarter of the lift's floor */
	OBJ_CORNER_OPEN,			/* what stands at the lift's corners: with the walls away, */
	OBJ_FLOOR1 = 46,
	OBJ_FLOOR2,
	OBJ_FLOOR3,
	OBJ_GATE_L = 54,			/* the leaves of the shaft's gate, and what they stand in */
	OBJ_GATE_R,
	OBJ_GATE,
	OBJ_ARM = 60,
	OBJ_WALL_R_BARE,			/* a wall, before its tubes are in and with them */
	OBJ_WALL_R,
	OBJ_WALL_MR_BARE,
	OBJ_WALL_MR,
	OBJ_WALL_ML_BARE,
	OBJ_WALL_ML,
	OBJ_WALL_L_BARE,
	OBJ_WALL_L,
	OBJ_SLOPE = 73,				/* the ground at one side of the track */
	OBJ_BRIDGE = 76,			/* what comes down the shaft */
	OBJ_TRACK,					/* what the lift runs on */
	OBJ_BEACON_BEAM = 79,		/* a red lamp's light */
	OBJ_LIFT_GLOW,				/* the other lift's, and that lift */
	OBJ_LIFT,
	OBJ_DANGER,					/* the sign at a corner */
	OBJ_CORNER,					/* and with them there */
	OBJ_BEACON = 88,
	OBJ_YARD = 117,				/* the first of the yard, which sets the light for yard_no's and exit_no's */
	OBJ_PANE = 134,				/* a room's pane, whole and broken */
	OBJ_PANE_OFF,
	OBJ_WALL_PANE,				/* the five of a wall */
	OBJ_TUBE,
	OBJ_LAMP = 140,				/* a lamp beside the track */
	OBJ_FLOOR1_FOLD,			/* the floor's quarters with the walls there */
	OBJ_FLOOR2_FOLD,
	OBJ_FLOOR3_FOLD,
	OBJ_FLOOR4_FOLD,
	OBJ_RIB_L = 167,			/* ribbed walls beside the track */
	OBJ_RIB_R,
	OBJ_STREAK = 226,			/* a burst's */
	OBJ_RING = 228,
	OBJ_FLASH
} ;

/* the way out through each room */
static VECTOR room_dir[ROOM_MAX] = {
	{ 0.0f, 0.0f, -1.0f },
	{ -1.0f, 0.0f, 0.0f },
	{ 0.0f, 0.0f, 1.0f },
	{ 1.0f, 0.0f, 0.0f },
} ;

/* what the gate, the shaft and the yard after it are drawn with */
static Sint32 gate_no[GATE_DRAW] = { 57, 58, 59, 78, 150, 151, 152, 158, 163, 164, 175, 176, 177, 178 } ;

static Sint32 shaft_no[SHAFT_DRAW] = {
	19, 20, 21, 22, 23, 24, 25, 26, 51, 52, 69, 70, 71, 72, 74, 75, 84, 85, 86, 87,
	138, 139, 145, 146, 147, 148, 149, 159, 160, 161, 162, 174, 179, 180, 181, 182, 183, 184, 185, 186,
} ;

/* what is behind the camera most of the way round */
static Sint32 yard_no2[YARD2_DRAW] = { 127, 128, 129, 130, 131, 165, 167, 171 } ;

static Sint32 yard_no3[YARD3_DRAW] = { 122, 118, 119, 120, 121, 123, 124, 125, 126, 153, 154, 155, 156, 157, 166, 170, 173 } ;

static Sint32 yard_no[YARD_DRAW] = {
	73, 89, 90, 91, 92, 93, 94, 95, 96, 97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107,
	108, 109, 110, 111, 112, 113, 114, 115, 116, 6, 7, 8, 9, 10, 11, 168, 169, 172, 77, 27,
	28, 29, 140,
} ;

/* the yard as it is seen from the shaft */
static Sint32 exit_no[EXIT_DRAW] = {
	31, 32, 33, 34, 35, 36, 43, 44, 45, 49, 50, 122, 127, 128, 129, 130, 131, 112, 113, 114,
	115, 116, 167, 168, 171, 172, 77, 27, 28, 29, 140,
} ;

static Sint32 dat_adr[2] = { 0x0C7A0000, 0x0C920000 } ;	/* where each side's sNN_dat.bin is loaded */

/* the parts of a room behind its panes */
static Sint32 pane_no[ROOM_PANE] = { 4, 3, 2, 1, 0 } ;

/* and broken */
static Sint32 pane_no2[ROOM_PANE] = { 17, 16, 15, 14, 13 } ;

static Sint32 shard_no[3] = { 213, 214, 215 } ;

/* the smoke's models, by the frame */
static Sint32 smoke_no[SMOKE_TIME] = {
	187, 198, 206, 207, 208, 209, 210, 211, 212, 188, 188, 189, 189, 190, 190, 191, 191, 192, 192, 193,
	193, 193, 194, 194, 194, 195, 195, 195, 196, 196, 196, 197, 197, 197, 199, 199, 199, 200, 200, 200,
	201, 201, 201, 202, 202, 202, 202, 203, 203, 203, 203, 204, 204, 204, 204, 205, 205, 205, 205, 205,
} ;

static Sint32 spark_no[10] = { 217, 225, 224, 223, 222, 221, 220, 219, 218, 216 } ;

POST9 unk_0C1DFCD4[8] = {				/* never used */
	{ { -4.0f, 0.5f, -16.0f }, 0 },
	{ { 4.0f, 0.5f, -16.0f }, 0 },
	{ { 16.0f, 0.5f, -4.0f }, 0xC000 },
	{ { 16.0f, 0.5f, 4.0f }, 0xC000 },
	{ { 4.0f, 0.5f, 16.0f }, 0x8000 },
	{ { -4.0f, 0.5f, 16.0f }, 0x8000 },
	{ { -16.0f, 0.5f, 4.0f }, 0x4000 },
	{ { -16.0f, 0.5f, -4.0f }, 0x4000 },
} ;

/* the panes of a room, each from the one before */
static VECTOR pane_step[ROOM_PANE] = {
	{ -4.0f, 1.096f, 5.1f },
	{ 2.0f, 0.0f, 0.0f },
	{ 2.0f, 0.0f, 0.0f },
	{ 2.0f, 0.0f, 0.0f },
	{ 2.0f, 0.0f, 0.0f },
} ;

VECTOR unk_0C1DFD90[5] = {			/* never used */
	{ 0.0f, 3.0f, 0.0f },
	{ 0.3f, 2.5f, 0.0f },
	{ -0.3f, 2.5f, 0.0f },
	{ 0.3f, 2.0f, 0.0f },
	{ -0.3f, 2.0f, 0.0f },
} ;

static Sint32 light_ang_tbl[ROOM_PANE] = { 0, 0x8000, 0, 0x8000, 0 } ;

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

/* the places the ride goes by */
static VECTOR ride_up = { 0.0f, 20.0f, 0.0f } ;			/* at the shaft's top, */
static VECTOR ride_out = { 0.0f, 20.0f, 71.0f } ;
static VECTOR ride_end = { 0.0f, 45.0f, 121.0f } ;
static VECTOR ride_next = { 0.0f, 70.0f, 171.0f } ;
static VECTOR lift_pos = { 63.0f, 26.75f, 79.5f } ;

static void exit_draw( void ) ;
static void yard_draw( Sint32 last ) ;
static void yard_draw2( void ) ;
static void pane_set( Sint32 no ) ;
static void pane_draw( void ) ;
static void wall_draw( void ) ;
static void room_draw( void ) ;
static void arm_draw( void ) ;
static void shaft_draw( void ) ;
static void gate_draw( void ) ;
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
static void ride_main( void ) ;
static void ride_camera( void ) ;
static void ride_se( void ) ;

/* motion no of the file, and a motion's value now */
#define TRK_GET( no )	( ( Float * )( dat[no] + adr - DAT_BASE ) )
#define TRK( trk )		trk[trk_no]
#define TRK_ANG( trk )	( ( Sint32 )( DEG_F( TRK( trk ) ) ) )

void stg09_init( Sint32 slot )
{
	Sint32 i, j ;
	REC *r ;
	PANE *q ;
	VECTOR *v ;
	Sint32 *no ;
	Sint32 adr ;

	trk_no = 0 ;
	if( RIDE_WAIT ) frame = 0 ;
	else frame = RIDE_BEGIN ;
	cnt = 256 ;
	burst_room = ROOM_NONE ;
	burst_wait = 0 ;
	demo_on = 0 ;
	round_old = 0 ;
	round_cnt = 0 ;
	r = rec ;
	i = REC_MAX ;
	while( i ) {
		r->frame = 0 ;
		r->who = 0 ;
		for( j = 0 ; j < WINDOW_MAX ; j ++ ) r->off[j] = 0 ;
		r ++ ;
		i -- ;
	}
	rec_no = 0 ;
	corner_light = 1.0f ;
	q = pane ;
	v = pane_pos ;
	for( i = 0 ; i < WINDOW_MAX ; i ++ ) {
		q->pos.x = v->x ;
		q->pos.y = v->y ;
		q->pos.z = v->z ;
		q->light = 1.0f ;
		q->time = 0 ;
		q->off = 0 ;
		q->room = i / ROOM_PANE ;
		q->state = PANE_NONE ;
		q ++ ;
		v ++ ;
	}
	for( i = 0 ; i < ROOM_PANE ; i ++ ) light_ang[i] = light_ang_tbl[i] ;
	ride.x = 0.0f ;
	ride.y = 0.0f ;
	ride.z = 0.0f ;
	lift.x = 0.0f ;
	lift.y = 0.0f ;
	lift.z = 0.0f ;
	lift_work[LIFT_KIND] = nlRand() % 2 ;
	lift_work[LIFT_ANG] = 0 ;
	STG_LIGHT_INIT( 0.3f, 0x5600, 0x2C00, 1.0f, 1.0f, 1.0f ) ;
	lamp_ang = 0 ;
	stg09_obj = &stg_obj[slot][0] ;
	obj_blend_set( stg09_obj[OBJ_BEACON_BEAM], BLEND_SRC_ALPHA, BLEND_ONE ) ;
	no = smoke_no ;
	i = SMOKE_TIME ;
	while( i ) {
		obj_fog_set( stg09_obj[*no ++], 0 ) ;
		i -- ;
	}
	adr = dat_adr[slot] ;
	dat_top = ( Sint32 * )adr ;
	adr += dat_top[3] ;
	dat = ( Sint32 * )adr ;
	wall_z = TRK_GET( 0 ) ;
	wall_z2 = TRK_GET( 1 ) ;
	wall_z3 = TRK_GET( 2 ) ;
	wall_z4 = TRK_GET( 3 ) ;
	wall_rx = TRK_GET( 4 ) ;
	wall_rx2 = TRK_GET( 5 ) ;
	wall_rx3 = TRK_GET( 6 ) ;
	wall_rx4 = TRK_GET( 7 ) ;
	sill_z = TRK_GET( 8 ) ;
	sill_z2 = TRK_GET( 9 ) ;
	sill_z3 = TRK_GET( 10 ) ;
	sill_z4 = TRK_GET( 11 ) ;
	arm_y = TRK_GET( 12 ) ;
	arm_z = TRK_GET( 13 ) ;
	arm_rz = TRK_GET( 14 ) ;
	arm_rx = TRK_GET( 15 ) ;
	arm2_y = TRK_GET( 16 ) ;
	arm2_z = TRK_GET( 17 ) ;
	arm2_rx = TRK_GET( 18 ) ;
	arm2_rz = TRK_GET( 19 ) ;
	tube_y = TRK_GET( 20 ) ;
	tube_z = TRK_GET( 21 ) ;
	tube_rx = TRK_GET( 22 ) ;
	tube_ry = TRK_GET( 23 ) ;
	tube_rz = TRK_GET( 24 ) ;
	tube2_rx = TRK_GET( 25 ) ;
	tube2_ry = TRK_GET( 26 ) ;
	tube2_rz = TRK_GET( 27 ) ;
	tube2_y = TRK_GET( 28 ) ;
	tube2_z = TRK_GET( 29 ) ;
}

void stg09_main( Sint32 slot )
{
	VECTOR light ;
	Float level ;

	nlObjPutSetVtxColorMode( 1 ) ;
	stg09_obj = &stg_obj[slot][0] ;
	stg_light_put() ;
	if( intro_pl != round_old ) round_cnt ++ ;
	if( intro_pl == 1 ) {
		if( round_cnt == 2 ) {
			room_ang = 0 ;
			frame = cnt ;
		}
		else room_ang = 0 ;
	}
	else if( intro_pl == 2 ) {
		if( round_cnt == 2 ) {
			room_ang = 0 ;
			frame = cnt ;
		}
		else room_ang = DEG( 180 ) ;
	}
	else room_ang = 0 ;
	round_old = intro_pl ;
	if( conte_on && !demo_on ) {
		if( conte_fight ) frame = RIDE_DEMO ;
		else frame = 0 ;
		demo_on = 1 ;
	}
	if( !conte_on && stg_conte_old ) {
		if( RIDE_WAIT ) ;			/* it is held */
		else frame = RIDE_BEGIN ;
	}
	if( fight_stat != FS_REPLAY && !game_hold ) {
		cnt ++ ;
		if( cnt >= RIDE_END ) cnt = RIDE_LOOP ;
		if( RIDE_WAIT ) {
			frame ++ ;
			if( frame >= RIDE_OPEN ) frame = RIDE_OPEN - 1 ;
		}
		else {
			frame ++ ;
			if( frame >= RIDE_END ) frame = RIDE_LOOP ;
		}
	}
	if( frame <= RIDE_OPEN ) trk_no = frame ;
	else trk_no = RIDE_OPEN ;
	ride_main() ;
	fade_color_set( 0.82f, 0.91f, 1.0f ) ;
	nlObjPutSetGlobalAmbience( 0.5f ) ;
	light.x = fsca_sin( lamp_ang ) * fsca_cos( 0x2800 ) ;
	light.y = fsca_sin( 0x2800 ) ;
	light.z = fsca_cos( lamp_ang ) * fsca_cos( 0x2800 ) ;
	stg_light_set( &light ) ;
	nlPushMatrix( NULL ) ;
	nlTranslate( 0.0f, 1.0f, 0.0f ) ;
	mtx_rot_y( room_ang ) ;
	mtx_store_d( &stg09_mtx ) ;
	wall_draw() ;
	if( fight_stat != FS_REPLAY ) {
		pane_ck() ;
		rec_no = ( rec_no + 1 ) % REC_MAX ;
	}
	else {
		rec_now = &rec[( rec_no + replay_frame ) % REC_MAX] ;
		pane_replay() ;
	}
	if( frame >= RIDE_OPEN ) {
		pane_draw() ;
		room_draw() ;
	}
	burst_main() ;
	nlPopMatrix( 1 ) ;
	fade_color_set( 1.0f, 1.0f, 1.0f ) ;
	nlObjPutSetGlobalAmbience( 0.51f ) ;
	light.x = fsca_sin( 0x4800 ) * fsca_cos( 0x1200 ) ;
	light.y = fsca_sin( 0x1200 ) ;
	light.z = fsca_cos( 0x4800 ) * fsca_cos( 0x1200 ) ;
	stg_light_set( &light ) ;
	if( burst_room == ROOM_NONE ) {
		nlPushMatrix( NULL ) ;
		nlTranslate( -ride.x, 1.0f - ride.y, -ride.z ) ;
		mtx_rot_y( room_ang ) ;
		mtx_store_d( &stg09_mtx ) ;
		if( frame < RIDE_SHAFT ) {
			arm_draw() ;
			shaft_draw() ;
			gate_draw() ;
		}
		else if( frame < RIDE_YARD ) {
			shaft_draw() ;
			gate_draw() ;
			mtx_load_d( &stg09_mtx ) ;
			yard_draw2() ;
			nlTranslate( 0.0f, 25.0f, 50.0f ) ;
			exit_draw() ;
		}
		else if( frame < RIDE_SHUT ) {
			shaft_draw() ;
			gate_draw() ;
			mtx_load_d( &stg09_mtx ) ;
			yard_draw( 0 ) ;
			nlTranslate( 0.0f, 25.0f, 50.0f ) ;
			exit_draw() ;
		}
		else if( frame < RIDE_LOOP ) {
			gate_draw() ;
			mtx_load_d( &stg09_mtx ) ;
			yard_draw( 0 ) ;
			nlTranslate( 0.0f, 25.0f, 50.0f ) ;
			yard_draw( 0 ) ;
		}
		else {
			if( !lift_work[LIFT_KIND] ) {
				level = 0.6f + 0.4f * fsca_cos( lift_work[LIFT_ANG] ) ;
				nlTranslate( lift.x, lift.y, lift.z ) ;
				obj_put_lit( stg09_obj[OBJ_LIFT] ) ;
				nlTranslate( 0.0f, 1.0f, 0.0f ) ;
				fade_color_set( level, level, level ) ;
				obj_put_lit( stg09_obj[OBJ_LIFT_GLOW] ) ;
				fade_color_set( stg_fade.r, stg_fade.g, stg_fade.b ) ;
			}
			mtx_load_d( &stg09_mtx ) ;
			yard_draw( 1 ) ;
			nlTranslate( 0.0f, 25.0f, 50.0f ) ;
			yard_draw( 0 ) ;
			nlTranslate( 0.0f, 25.0f, 50.0f ) ;
			yard_draw( 0 ) ;
			nlTranslate( 0.0f, 25.0f, 50.0f ) ;
			exit_draw() ;
		}
		nlPopMatrix( 1 ) ;
	}
	ride_camera() ;
	if( !conte_on ) ride_se() ;
	fog_main() ;
	if( !game_hold ) lamp_ang += 0x100 ;
}

/* the end of the track, with its lamps */
static void exit_draw( void )
{
	Sint32 i ;

	obj_put_lit( stg09_obj[OBJ_TRACK] ) ;
	obj_put( stg09_obj[OBJ_LAMP] ) ;
	obj_put( stg09_obj[OBJ_RIB_L] ) ;
	obj_put( stg09_obj[OBJ_RIB_R] ) ;
	obj_put( stg09_obj[OBJ_SLOPE] ) ;
	i = 2 ;
	while( i ) {
		nlTranslate( 0.0f, 5.0f, 10.0f ) ;
		obj_put_lit( stg09_obj[OBJ_LAMP] ) ;
		i -- ;
	}
}

/* a stretch of the yard the ride goes over: what can't be seen from the camera is left out, and the track past
   it if it's the last */
static void yard_draw( Sint32 last )
{
	Sint32 i ;
	Sint32 *no ;

	obj_put_lit( stg09_obj[OBJ_YARD] ) ;
	OBJ_LIST_PUT( obj_put, stg09_obj, yard_no, YARD_DRAW ) ;
	if( cam_ang_y < 0x9000 || cam_ang_y > 0xC000 ) {
		OBJ_LIST_PUT( obj_put, stg09_obj, yard_no2, YARD2_DRAW ) ;
	}
	if( cam_ang_y < 0x7000 || cam_ang_y > 0xC000 ) {
		OBJ_LIST_PUT( obj_put, stg09_obj, yard_no3, YARD3_DRAW ) ;
	}
	if( cam_ang_y > DEG( 45 ) && cam_ang_y < DEG( 315 ) && !last ) {
		i = 4 ;
		while( i ) {
			nlTranslate( 0.0f, 5.0f, 10.0f ) ;
			obj_put_lit( stg09_obj[OBJ_TRACK] ) ;
			obj_put( stg09_obj[OBJ_LAMP] ) ;
			i -- ;
		}
		nlTranslate( 0.0f, -20.0f, -40.0f ) ;
	}
}

/* and as the shaft is left */
static void yard_draw2( void )
{
	Sint32 i ;
	Sint32 *no ;

	obj_put_lit( stg09_obj[OBJ_YARD] ) ;
	OBJ_LIST_PUT( obj_put, stg09_obj, exit_no, EXIT_DRAW ) ;
	i = 4 ;
	while( i ) {
		nlTranslate( 0.0f, 5.0f, 10.0f ) ;
		obj_put_lit( stg09_obj[OBJ_TRACK] ) ;
		obj_put( stg09_obj[OBJ_LAMP] ) ;
		i -- ;
	}
	nlTranslate( 0.0f, -20.0f, -40.0f ) ;
}

/* the light and the matrices of room no's panes, from the room's in the current matrix */
static void pane_set( Sint32 no )
{
	Sint32 i ;
	VECTOR *v ;
	MATRIX *m ;
	PANE *p ;

	v = pane_step ;
	m = &pane_mtx[no * ROOM_PANE] ;
	p = &pane[no * ROOM_PANE] ;
	i = ROOM_PANE ;
	while( i ) {
		p->light = 0.6f + 0.4f * fsca_cos( light_ang[ROOM_PANE - i] ) ;
		nlTranslate( v->x, v->y, v->z ) ;
		mtx_store_d( m ) ;
		v ++ ;
		m ++ ;
		p ++ ;
		i -- ;
	}
}

/* the rooms' panes */
static void pane_draw( void )
{
	Sint32 i ;
	PANE *p ;
	MATRIX *m ;

	p = pane ;
	m = pane_mtx ;
	i = WINDOW_MAX ;
	while( i ) {
		mtx_load_d( m ) ;
		if( burst_room == ROOM_NONE || p->room == burst_room ) {
			if( !p->off ) obj_put_lit( stg09_obj[OBJ_PANE] ) ;
			else obj_put_lit( stg09_obj[OBJ_PANE_OFF] ) ;
			fade_color_set( stg_fade.r, stg_fade.g, stg_fade.b ) ;
		}
		p ++ ;
		m ++ ;
		i -- ;
	}
}

#define CORNER_PUT( x, z, ang, no, light ) \
	mtx_load_d( &stg09_mtx ) ; \
	nlTranslate( x, 0.5f, z ) ; \
	mtx_rot_y( ang ) ; \
	obj_put_lit( stg09_obj[no] ) ; \
	fade_color_set( light, light, light ) ; \
	obj_put_lit( stg09_obj[OBJ_DANGER] ) ; \
	fade_color_set( stg_fade.r, stg_fade.g, stg_fade.b )

/* a wall with its tubes, as it folds away before a room */
#define WALL_PUT( room ) \
	obj_put_lit( stg09_obj[OBJ_WALL_R] ) ; \
	obj_put( stg09_obj[OBJ_WALL_MR] ) ; \
	obj_put( stg09_obj[OBJ_WALL_ML] ) ; \
	obj_put( stg09_obj[OBJ_WALL_L] ) ; \
	obj_put( stg09_obj[OBJ_WALL_PANE] ) ; \
	pane_set( room )

/* the four walls, folding, or the rooms in their place */
static void wall_draw( void )
{
	Sint32 i ;
	Sint32 *ang ;

	if( frame < RIDE_OPEN ) {
		obj_put_lit( stg09_obj[OBJ_FLOOR1_FOLD] ) ;
		obj_put( stg09_obj[OBJ_FLOOR2_FOLD] ) ;
		obj_put( stg09_obj[OBJ_FLOOR3_FOLD] ) ;
		obj_put( stg09_obj[OBJ_FLOOR4_FOLD] ) ;
		mtx_load_d( &stg09_mtx ) ;
		nlTranslate( 0.0f, 0.0f, TRK( wall_z ) + -4.0f ) ;
		mtx_rot_x( TRK_ANG( wall_rx ) ) ;
		if( frame < RIDE_FOLD ) {
			obj_put_lit( stg09_obj[OBJ_WALL_R_BARE] ) ;
			obj_put( stg09_obj[OBJ_WALL_MR_BARE] ) ;
			obj_put( stg09_obj[OBJ_WALL_ML_BARE] ) ;
			obj_put( stg09_obj[OBJ_WALL_L_BARE] ) ;
		}
		else {
			WALL_PUT( ROOM_NZ ) ;
		}
		mtx_load_d( &stg09_mtx ) ;
		mtx_rot_y( DEG( 90 ) ) ;
		nlTranslate( 0.0f, 0.0f, TRK( wall_z2 ) + -4.0f ) ;
		mtx_rot_x( TRK_ANG( wall_rx2 ) ) ;
		WALL_PUT( ROOM_NX ) ;
		mtx_load_d( &stg09_mtx ) ;
		mtx_rot_y( DEG( 180 ) ) ;
		nlTranslate( 0.0f, 0.0f, -4.0f - TRK( wall_z3 ) ) ;
		mtx_rot_x( TRK_ANG( wall_rx3 ) ) ;
		WALL_PUT( ROOM_PZ ) ;
		mtx_load_d( &stg09_mtx ) ;
		mtx_rot_y( DEG( 270 ) ) ;
		nlTranslate( 0.0f, 0.0f, TRK( wall_z4 ) + -4.0f ) ;
		mtx_rot_x( TRK_ANG( wall_rx4 ) ) ;
		WALL_PUT( ROOM_PX ) ;
		CORNER_PUT( -8.25f, 8.25f, DEG( 45 ), OBJ_CORNER, 0.1f ) ;
		CORNER_PUT( -8.25f, -8.25f, DEG( 315 ), OBJ_CORNER, 0.1f ) ;
		CORNER_PUT( 8.25f, 8.25f, DEG( 135 ), OBJ_CORNER, 0.1f ) ;
		CORNER_PUT( 8.25f, -8.25f, DEG( 225 ), OBJ_CORNER, 0.1f ) ;
	}
	else {
		obj_put_lit( stg09_obj[OBJ_FLOOR1] ) ;
		obj_put( stg09_obj[OBJ_FLOOR2] ) ;
		obj_put( stg09_obj[OBJ_FLOOR3] ) ;
		obj_put( stg09_obj[OBJ_FLOOR4] ) ;
		for( i = 0 ; i < ROOM_MAX ; i ++ ) {
			mtx_load_d( &stg09_mtx ) ;
			mtx_rot_y( i * DEG( 90 ) ) ;
			nlTranslate( 0.0f, 0.0f, -16.0f ) ;
			mtx_store_d( &room_mtx[i] ) ;
			pane_set( i ) ;
		}
		CORNER_PUT( -8.25f, 8.25f, DEG( 45 ), OBJ_CORNER_OPEN, corner_light ) ;
		CORNER_PUT( -8.25f, -8.25f, DEG( 315 ), OBJ_CORNER_OPEN, corner_light ) ;
		CORNER_PUT( 8.25f, 8.25f, DEG( 135 ), OBJ_CORNER_OPEN, corner_light ) ;
		CORNER_PUT( 8.25f, -8.25f, DEG( 225 ), OBJ_CORNER_OPEN, corner_light ) ;
	}
	if( 0.7f == corner_light ) corner_light = 1.0f ;
	else corner_light = 0.7f ;
	ang = light_ang ;
	i = ROOM_PANE ;
	while( i ) {
		*ang = ( *ang + 0x200 ) & 0xFFFF ;
		ang ++ ;
		i -- ;
	}
	lift_work[LIFT_ANG] = ( lift_work[LIFT_ANG] + 0x400 ) & 0xFFFF ;
}

/* the rooms' frames, and what is behind each pane */
static void room_draw( void )
{
	Sint32 i, j ;
	PANE *p ;
	MATRIX *m ;

	m = room_mtx ;
	for( i = 0 ; i < ROOM_MAX ; m ++, i ++ ) {
		if( burst_room == ROOM_NONE || i == burst_room ) {
			p = &pane[i * ROOM_PANE] ;
			mtx_load_d( m ) ;
			obj_put_lit( stg09_obj[OBJ_FRAME_R] ) ;
			obj_put( stg09_obj[OBJ_FRAME_MR] ) ;
			obj_put( stg09_obj[OBJ_FRAME_ML] ) ;
			obj_put( stg09_obj[OBJ_FRAME_L] ) ;
			for( j = 0 ; j < ROOM_PANE ; p ++, j ++ ) {
				if( !p->off ) obj_put( stg09_obj[pane_no[j]] ) ;
				else obj_put( stg09_obj[pane_no2[j]] ) ;
			}
		}
	}
}

/* one of an arm's three fingers */
#define FINGER_PUT( rx ) \
	nlTranslate( 0.0f, 0.0f, 0.4f ) ; \
	mtx_rot_x( TRK_ANG( rx ) ) ; \
	obj_put_lit( stg09_obj[OBJ_FINGER] )

#define ARM_PUT( x, y, z, rz, rx ) \
	mtx_load_d( &stg09_mtx ) ; \
	nlTranslate( x, TRK( y ), TRK( z ) + -4.0f ) ; \
	mtx_rot_x( 0xF000 ) ; \
	mtx_rot_z( TRK_ANG( rz ) ) ; \
	nlTranslate( 0.0f, 0.0f, 0.5f ) ; \
	mtx_store_d( &arm_mtx ) ; \
	obj_put_lit( stg09_obj[OBJ_ARM] ) ; \
	FINGER_PUT( rx ) ; \
	mtx_load_d( &arm_mtx ) ; \
	mtx_rot_z( DEG( 120 ) ) ; \
	FINGER_PUT( rx ) ; \
	mtx_load_d( &arm_mtx ) ; \
	mtx_rot_z( DEG( 240 ) ) ; \
	FINGER_PUT( rx )

#define TUBE_PUT( x, y, z, rz, ry, rx ) \
	mtx_load_d( &stg09_mtx ) ; \
	nlTranslate( x, TRK( y ), TRK( z ) + -4.0f ) ; \
	mtx_rot_z( TRK_ANG( rz ) ) ; \
	mtx_rot_y( TRK_ANG( ry ) ) ; \
	mtx_rot_x( TRK_ANG( rx ) ) ; \
	nlTranslate( 0.0f, 0.0f, 0.5f ) ; \
	obj_put_lit( stg09_obj[OBJ_TUBE] )

#define HINGE_PUT( x, rx ) \
	nlTranslate( x, -0.5f, -16.0f ) ; \
	mtx_rot_x( TRK_ANG( rx ) ) ; \
	obj_put_lit( stg09_obj[OBJ_HINGE] )

/* what the walls are folded by, and the arms that bring the first one its tubes */
static void arm_draw( void )
{
	nlTranslate( 0.0f, 0.5f, TRK( sill_z ) + -4.0f ) ;
	obj_put_lit( stg09_obj[OBJ_SILL] ) ;
	mtx_load_d( &stg09_mtx ) ;
	mtx_rot_y( DEG( 90 ) ) ;
	nlTranslate( 0.0f, 0.5f, TRK( sill_z2 ) + -4.0f ) ;
	obj_put_lit( stg09_obj[OBJ_SILL] ) ;
	mtx_load_d( &stg09_mtx ) ;
	mtx_rot_y( DEG( 180 ) ) ;
	nlTranslate( 0.0f, 0.5f, TRK( sill_z3 ) + -4.0f ) ;
	obj_put_lit( stg09_obj[OBJ_SILL] ) ;
	mtx_load_d( &stg09_mtx ) ;
	mtx_rot_y( DEG( 270 ) ) ;
	nlTranslate( 0.0f, 0.5f, TRK( sill_z4 ) + -4.0f ) ;
	obj_put_lit( stg09_obj[OBJ_SILL] ) ;
	ARM_PUT( 0.0f, arm_y, arm_z, arm_rz, arm_rx ) ;
	ARM_PUT( 2.0f, arm2_y, arm2_z, arm2_rz, arm2_rx ) ;
	ARM_PUT( -2.0f, arm2_y, arm2_z, arm2_rz, arm2_rx ) ;
	ARM_PUT( 4.0f, arm_y, arm_z, arm_rz, arm_rx ) ;
	ARM_PUT( -4.0f, arm_y, arm_z, arm_rz, arm_rx ) ;
	if( frame < RIDE_FOLD ) {
		TUBE_PUT( 0.0f, tube_y, tube_z, tube_rz, tube_ry, tube_rx ) ;
		TUBE_PUT( 2.0f, tube2_y, tube2_z, tube2_rz, tube2_ry, tube2_rx ) ;
		TUBE_PUT( -2.0f, tube2_y, tube2_z, tube2_rz, tube2_ry, tube2_rx ) ;
		TUBE_PUT( 4.0f, tube_y, tube_z, tube_rz, tube_ry, tube_rx ) ;
		TUBE_PUT( -4.0f, tube_y, tube_z, tube_rz, tube_ry, tube_rx ) ;
	}
	mtx_load_d( &stg09_mtx ) ;
	HINGE_PUT( 4.0f, wall_rx ) ;
	mtx_load_d( &stg09_mtx ) ;
	HINGE_PUT( -4.0f, wall_rx ) ;
	mtx_load_d( &stg09_mtx ) ;
	mtx_rot_y( DEG( 90 ) ) ;
	nlPushMatrix( NULL ) ;
	HINGE_PUT( 4.0f, wall_rx2 ) ;
	nlPopMatrix( 1 ) ;
	HINGE_PUT( -4.0f, wall_rx2 ) ;
	mtx_load_d( &stg09_mtx ) ;
	mtx_rot_y( DEG( 180 ) ) ;
	nlPushMatrix( NULL ) ;
	HINGE_PUT( 4.0f, wall_rx3 ) ;
	nlPopMatrix( 1 ) ;
	HINGE_PUT( -4.0f, wall_rx3 ) ;
	mtx_load_d( &stg09_mtx ) ;
	mtx_rot_y( DEG( 270 ) ) ;
	nlPushMatrix( NULL ) ;
	HINGE_PUT( 4.0f, wall_rx4 ) ;
	nlPopMatrix( 1 ) ;
	HINGE_PUT( -4.0f, wall_rx4 ) ;
}

/* the shaft, and the bridge that comes down it with its two turning red lamps */
static void shaft_draw( void )
{
	Sint32 i ;
	Sint32 *no ;
	Float y ;

	mtx_load_d( &stg09_mtx ) ;
	obj_put_lit( stg09_obj[OBJ_SHAFT] ) ;
	OBJ_LIST_PUT( obj_put, stg09_obj, shaft_no, SHAFT_DRAW ) ;
	if( frame < RIDE_SHAFT ) {
		y = -( ( frame - RIDE_START ) * ( 1.0f / 21.0f ) ) ;
		nlTranslate( 0.0f, y, 0.0f ) ;
		obj_put_lit( stg09_obj[OBJ_BRIDGE] ) ;
		mtx_load_d( &stg09_mtx ) ;
		nlTranslate( -4.125f, y + 33.5f, 15.5f ) ;
		mtx_rot_y( frame * 0x200 ) ;
		obj_put_lit( stg09_obj[OBJ_BEACON_BEAM] ) ;
		obj_put( stg09_obj[OBJ_BEACON] ) ;
		mtx_load_d( &stg09_mtx ) ;
		nlTranslate( 4.125f, y + 33.5f, 15.5f ) ;
		mtx_rot_y( -( frame * 0x200 ) ) ;
		obj_put_lit( stg09_obj[OBJ_BEACON_BEAM] ) ;
		obj_put( stg09_obj[OBJ_BEACON] ) ;
	}
}

/* the shaft's gate, of two leaves; from RIDE_SHUT nothing sets x */
static void gate_draw( void )
{
	Sint32 i ;
	Sint32 *no ;
	Float x ;

	mtx_load_d( &stg09_mtx ) ;
	obj_put_lit( stg09_obj[OBJ_GATE] ) ;
	OBJ_LIST_PUT( obj_put, stg09_obj, gate_no, GATE_DRAW ) ;
	if( frame < RIDE_GATE ) x = 0.0f ;
	else if( frame < RIDE_SHAFT ) x = -( ( frame - RIDE_GATE ) * 0.25f ) ;
	else if( frame < RIDE_TOP ) x = -30.0f ;
	else if( frame < RIDE_SHUT ) x = -30.0f + ( frame - RIDE_TOP ) * 0.25f ;
	nlTranslate( x, 0.0f, 0.0f ) ;
	obj_put_lit( stg09_obj[OBJ_GATE_L] ) ;
	x *= -2.0f ;
	nlTranslate( x, 0.0f, 0.0f ) ;
	obj_put_lit( stg09_obj[OBJ_GATE_R] ) ;
}

#define FOG_COLOR	0xFF001030
#define FOG_BLACK	0xFF000000

/* the fog: open outside, and nearer when the camera looks along the ride; a burst closes it */
static void fog_main( void )
{
	Sint32 start, end, n ;
	Sint32 i ;
	Float *p ;
	Float d ;

	fog_busy = 1 ;
	if( frame < RIDE_GATE ) {
		end = 80 ;
		start = 0 ;
		fog_density = 1000.0f ;
	}
	else if( frame < RIDE_SHAFT ) {
		n = frame - RIDE_GATE ;
		d = fog_density = 1000.0f + 1800.0f * fabs( fsca_sin( cam_ang_y ) ) ;
		end = n * 20 / 120 + 80 ;
		start = n * 65 / 120 ;
		fog_density = 1000.0f + ( d - 1000.0f ) * n * ( 1.0f / 120.0f ) ;
	}
	else {
		end = 100 ;
		start = 65 ;
		fog_density = 1000.0f + 1800.0f * fabs( fsca_sin( cam_ang_y ) ) ;
	}
	if( burst_wait ) {
		if( burst_wait < BURST_ROOM ) {
			end = end + ( 108 - end ) * burst_wait / BURST_ROOM ;
			start = start + ( 95 - start ) * burst_wait / BURST_ROOM ;
			fog_density = fog_density + ( 600.0f - fog_density ) * burst_wait * 0.05f ;
			/* what these give is not kept */
			color_step( fog_col, FOG_COLOR, ( Sint16 )burst_wait ) ;
			color_step( view_color.back, FOG_COLOR, ( Sint16 )burst_wait ) ;
		}
		else {
			end = 108 ;
			start = 95 ;
			fog_density = 600.0f ;
			fog_col = FOG_BLACK ;
			view_color.back = FOG_BLACK ;
		}
	}
	else {
		view_color.back = FOG_COLOR ;
		fog_col = FOG_COLOR ;
	}
	fog_color = fog_col ;
	p = fog_table ;
	for( i = 0 ; i < start ; i ++, p ++ ) *p = 1.0f ;
	for( i = start ; i < end ; i ++, p ++ ) *p = 1.0f - ( i - start ) / ( Float )( end - start ) ;
	for( i = end ; i < FOG_TBL_MAX ; i ++, p ++ ) *p = 0.0f ;
	fog_busy = 0 ;
}

/* how a pane's burst is told to the rest of the game */
#define BURST_HIT( no ) \
	blow_pos.x = burst_pos.x + room_dir[no].x ; \
	blow_pos.y = burst_pos.y + room_dir[no].y ; \
	blow_pos.z = burst_pos.z + room_dir[no].z ; \
	blow_on = 1

/* the panes as they were in the frame a replay shows */
static void pane_replay( void )
{
	Sint32 i ;
	VECTOR v ;

	blow_on = 0 ;
	if( replay_frame == ( rec_last + 1 ) % REC_MAX ) {
		if( rec_now->who == 1 ) {
			v.x = pl_info[0].x ;
			v.y = pl_info[0].y ;
			v.z = pl_info[0].z ;
			burst_pos.x = BODY_POS( 0 )->x ;
			burst_pos.y = 1.7f ;
			burst_pos.z = BODY_POS( 0 )->z ;
			pane[rec_now->no].state = PANE_NEW ;
			BURST_HIT( rec_now->no / ROOM_PANE ) ;
		}
		else if( rec_now->who == 2 ) {
			v.x = pl_info[1].x ;
			v.y = pl_info[1].y ;
			v.z = pl_info[1].z ;
			burst_pos.x = BODY_POS( 1 )->x ;
			burst_pos.y = 1.7f ;
			burst_pos.z = BODY_POS( 1 )->z ;
			pane[rec_now->no].state = PANE_NEW ;
			BURST_HIT( rec_now->no / ROOM_PANE ) ;
		}
	}
	if( rec_last == ( replay_frame + 1 ) % REC_MAX ) {
		for( i = 0 ; i < WINDOW_MAX ; i ++ ) pane[i].state = PANE_NONE ;
	}
	frame = rec_now->frame ;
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

	blow_on = 0 ;
	if( fight_stat == FS_RESULT && fight_stat_old != FS_RESULT && !burst_wait ) {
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
	rec[rec_no].frame = frame ;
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
	for( i = 0 ; i < ROOM_PANE ; p ++, i ++ ) {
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
	near = room * ROOM_PANE + near ;
	pane[near].state = PANE_NEW ;
	BURST_HIT( room ) ;
	rec[rec_no].no = near ;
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
			if( p->time == PANE_TIME_OFF ) p->off = 1 ;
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
	mtx_scale_xy( 0.45f, 0.57f ) ;
	obj_put_lit_a( stg09_obj[smoke_no[SMOKE_TIME - t]], a ) ;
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
		obj_put_lit_a( stg09_obj[OBJ_FLASH], a ) ;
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
	nlTranslate( burst_pos.x, 0.98f, burst_pos.z ) ;
	mtx_rot_y( ang ) ;
	nlScale( scale, 1.0f, scale ) ;
	scale_set( scale ) ;
	obj_put_lit_a( stg09_obj[OBJ_RING], a ) ;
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
			obj_put_lit_a( stg09_obj[spark_no[q->no]], q->alpha ) ;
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
			obj_put_lit( stg09_obj[shard_no[q->no]] ) ;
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
	TRAIL_ROW *t ;
	TRAIL *u ;
	Sint32 i, j ;
	Float a, s ;
	VECTOR v, d ;

	if( !game_hold ) {
		q = spark ;
		for( t = trail ; t < &trail[TRAIL_MAX] ; t = t + 1, q ++ ) {
			u = *t ;
			if( q->time ) {
				if( q->time < SPARK_TIME ) {
					v.x = 0.0f ;
					v.y = 0.0f ;
					v.z = 0.0f ;
					d.x = ( q->pos.x - u->pos.x ) * 0.05f ;
					d.y = ( q->pos.y - u->pos.y ) * 0.05f ;
					d.z = ( q->pos.z - u->pos.z ) * 0.05f ;
					a = 1.0f ;
					s = 1.0f ;
					i = TRAIL_LEN ;
					while( i ) {
						u->pos.x = q->pos.x - v.x ;
						u->pos.y = q->pos.y - v.y ;
						u->pos.z = q->pos.z - v.z ;
						u->scale = q->scale * s ;
						u->alpha = q->alpha ;
						u->no = q->no * a ;
						v.x += d.x ;
						v.y += d.y ;
						v.z += d.z ;
						a *= 0.88f ;
						s += 0.3f ;
						u ++ ;
						i -- ;
					}
				}
			}
		}
	}
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	q = spark ;
	for( t = trail ; t < &trail[TRAIL_MAX] ; t = t + 1, q ++ ) {
		if( q->time && q->time < SPARK_TIME ) {
			u = *t + 1 ;
			for( j = 1 ; j < TRAIL_LEN ; j ++ ) {
				mtx_load_d( &view_mtx ) ;
				nlTranslate( u->pos.x, u->pos.y, u->pos.z ) ;
				mtx_rot_y( cam_ang_y ) ;
				mtx_rot_x( -cam_ang_x ) ;
				mtx_scale_xy( u->scale, u->scale ) ;
				obj_put_lit_a( stg09_obj[spark_no[u->no]], u->alpha ) ;
				u ++ ;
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
			q->end.z = burst_pos.z + -1.0f ;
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
			q->end.x = burst_pos.x + -1.0f ;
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
			obj_put_lit_a( stg09_obj[OBJ_STREAK], q->alpha ) ;
		}
		q ++ ;
		i -- ;
	}
}

/* how far the ride is, and at its end the other lift's place */
static void ride_main( void )
{
	Sint32 n ;
	Float t, rate ;
	VECTOR d ;

	if( frame < RIDE_OPEN ) {
		ride.x = 0.0f ;
		ride.y = 0.0f ;
		ride.z = 0.0f ;
	}
	else if( frame < RIDE_START ) {
		ride.x = 0.0f ;
		ride.y = 0.0f ;
		ride.z = 0.0f ;
	}
	else if( frame < RIDE_GATE ) {
		ride.x = 0.0f ;
		ride.y = ride_up.y * ( frame - RIDE_START ) * ( 1.0f / 420.0f ) ;
		ride.z = 0.0f ;
	}
	else if( frame < RIDE_ON ) {
		ride.x = 0.0f ;
		ride.y = ride_up.y ;
		ride.z = 0.0f ;
	}
	else if( frame < RIDE_TOP ) {
		ride.x = ride_out.x * ( frame - RIDE_ON ) * ( 1.0f / 480.0f ) ;
		ride.y = ride_up.y + ( ride_out.y - ride_up.y ) * ( frame - RIDE_ON ) * ( 1.0f / 480.0f ) ;
		ride.z = ride_out.z * ( frame - RIDE_ON ) * ( 1.0f / 480.0f ) ;
	}
	else if( frame < RIDE_TOP2 ) {
		ride.x = ride_out.x ;
		ride.y = ride_out.y ;
		ride.z = ride_out.z ;
	}
	else if( frame < RIDE_LOOP ) {
		t = frame - RIDE_TOP2 ;
		t *= t ;
		t *= 1.0f / 57600.0f ;
		ride.x = ride_out.x + ( ride_end.x - ride_out.x ) * t ;
		ride.y = ride_out.y + ( ride_end.y - ride_out.y ) * t ;
		ride.z = ride_out.z + ( ride_end.z - ride_out.z ) * t ;
	}
	else {
		if( frame == RIDE_LOOP ) {
			n = 0 ;
			ride.x = ride_end.x ;
			ride.y = ride_end.y ;
			ride.z = ride_end.z ;
			lift.x = lift_pos.x ;
			lift.y = lift_pos.y ;
			lift.z = lift_pos.z ;
			lift_work[LIFT_KIND] = nlRand() % 8 ;
			lift_work[LIFT_ANG] = 0 ;
		}
		else n = frame - RIDE_LOOP ;
		d.x = ( ride_next.x - ride_end.x ) * ( 1.0f / 120.0f ) ;
		d.y = ( ride_next.y - ride_end.y ) * ( 1.0f / 120.0f ) ;
		d.z = ( ride_next.z - ride_end.z ) * ( 1.0f / 120.0f ) ;
		t = n ;
		ride.x = ride_end.x + d.x * t ;
		ride.y = ride_end.y + d.y * t ;
		ride.z = ride_end.z + d.z * t ;
		rate = 3.5f ;
		lift.y = lift_pos.y + d.y * t * rate ;
		lift.z = lift_pos.z + d.z * t * rate ;
	}
}

/* the camera shakes at five points of the way */
static void ride_camera( void )
{
	switch( frame ) {
	case RIDE_SHAKE :
		camera_shake_set( camera_no(), SHAKE_LONG + 3 ) ;
		break ;
	case RIDE_GATE :
		camera_shake_set( camera_no(), SHAKE_LONG + 2 ) ;
		break ;
	case RIDE_ON :
		camera_shake_set( camera_no(), SHAKE_LONG + 2 ) ;
		break ;
	case RIDE_TOP :
		camera_shake_set( camera_no(), SHAKE_LONG + 2 ) ;
		break ;
	case RIDE_TOP2 :
		camera_shake_set( camera_no(), SHAKE_LONG + 2 ) ;
		break ;
	}
}

/* and its sounds, by cnt */
static void ride_se( void )
{
	if( !RIDE_WAIT ) {
		switch( cnt ) {
		case RIDE_SE :
			snd_se( SE_RIDE ) ;
			break ;
		case RIDE_THUD :
			snd_se( SE_FOLD ) ;
			snd_se( SE_THUD ) ;
			camera_shake_set( camera_no(), SHAKE_LONG ) ;
			break ;
		case RIDE_THUD2 :
			snd_se( SE_THUD ) ;
			camera_shake_set( camera_no(), SHAKE_LONG ) ;
			break ;
		case RIDE_THUD3 :
			snd_se( SE_THUD ) ;
			camera_shake_set( camera_no(), SHAKE_LONG ) ;
			break ;
		case RIDE_THUD4 :
			snd_se( SE_THUD ) ;
			camera_shake_set( camera_no(), SHAKE_LONG ) ;
			break ;
		}
	}
}
