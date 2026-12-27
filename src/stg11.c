/* Stage 11, the opera house's hall: rows of red seats that go down to a wooden balustrade of three lengths (rail),
   with the stage and the boxes beyond it. A fighter thrown at it breaks the nearest, as in stage 10, whose
   record of the balustrade for the replay it shares. The lamps go on or off
   each time a fighter falls to the stage's other part, by the textures of the models they light. */
#include "types.h"
#include "matrix.h"
#include "sega.h"
#include "gamenow.h"
#include "player.h"
#include "modelobj.h"
#include "sound.h"
#include "stg.h"
#include "puff.h"
#include "opera.h"
#include "system.h"
#include "camera.h"
#include "plwork.h"
#include "stgnow.h"
#include "strip.h"

#define PIECE_MAX	20
#define CHIP_MAX	50
#define CHIP_KIND	6
#define SMOKE_MAX	5
#define SMOKE_TIME	65
#define HALL_MAX	41
#define SEAT_MAX	15
#define LAMP_MAX	18
#define TEX_MAX		10
#define RAIL_NUM	3
#define RAIL_TIME	80			/* how long a rail stays broken */
#define RAIL_Y		1.8f
#define RAIL_Z		6.6f

/* a model the lamps light: which of its textures it has with them off and on */
typedef struct LAMP_TEX {
	Sint32	no;				/* 0x0 */
	Sint32	tex[2];			/* 0x4: in the stage's file; in lamp_tex the texture's address */
} LAMP_TEX;

#pragma aligndata8( stg11_mtx )
static MATRIX stg11_mtx ;
static Sint32 **stg11_obj ;
static LAMP_TEX lamp_tex[LAMP_MAX] ;
static Uint8 lamp[2] ;					/* the lamps are on: now, and a frame before */
static Uint8 edge_drop_old ;				/* edge_drop_on a frame before */
static Sint32 tex_adr[TEX_MAX] ;
static PIECE piece[PIECE_MAX] ;
static CHIP chip[CHIP_MAX] ;
static SMOKE smoke[SMOKE_MAX] ;
static Uint8 rail[RAIL_NUM] ;			/* 1, whole */
static VECTOR burst_pos ;
static Uint8 burst_state ;
static Uint16 burst_time ;				/* until the rails are whole again */

/* the models of the stage's file that are drawn by name; L and R are the sides at -x and +x, M the middle */
enum {
	OBJ_DOME,					/* a quarter of the dome, which sets the light for hall_no's */
	OBJ_LANDING_M = 4,			/* the floor behind the seats */
	OBJ_LANDING_R,
	OBJ_LANDING_L,
	OBJ_BACK_R1 = 18,			/* the wall behind it, with its doors */
	OBJ_BACK_R2,
	OBJ_BACK_R3,
	OBJ_BACK_R4,
	OBJ_BACK_L1,
	OBJ_BACK_L2,
	OBJ_BACK_L3,
	OBJ_BACK_L4,
	OBJ_ARCH_R1 = 37,			/* what frames the stage, in three heights; */
	OBJ_NEAR_BOX_R,				/* the boxes next to the seats, one storey; */
	OBJ_ARCH_L1,
	OBJ_ARCH_L2,
	OBJ_ARCH_L3,
	OBJ_BOX_TOP_L,				/* those between them and the stage: the top storey, */
	OBJ_BOX_L,					/* one of the others, */
	OBJ_LOW_WALL_L,				/* and the wall below; */
	OBJ_COLUMN_L1,				/* and the columns between these */
	OBJ_COLUMN_L2,
	OBJ_NEAR_BOX_TOP_L,
	OBJ_ARCH_R2,
	OBJ_NEAR_BOX_L,
	OBJ_ARCH_R3,
	OBJ_COLUMN_R2,
	OBJ_BOX_TOP_R,
	OBJ_BOX_R,
	OBJ_LOW_WALL_R,
	OBJ_COLUMN_R1,
	OBJ_NEAR_BOX_TOP_R,
	OBJ_GATE,					/* a barred gate */
	OBJ_BAR_A1_OFF = 69,		/* the stairs' handrails, seen from one side (A) or the other (B), from the lowest */
	OBJ_BAR_A1_ON,				/* part (1) up, with the lamps off and on */
	OBJ_BAR_B1_OFF,
	OBJ_BAR_B1_ON,
	OBJ_BAR_A2_OFF,
	OBJ_BAR_A2_ON,
	OBJ_BAR_B2_OFF,
	OBJ_BAR_B2_ON,
	OBJ_BAR_A3_OFF,
	OBJ_BAR_B3_OFF,
	OBJ_BAR_B3_ON,
	OBJ_BAR_A3_ON,
	OBJ_BAR_END_R_OFF,			/* and where they turn at the top */
	OBJ_BAR_END_R_ON,
	OBJ_BAR_END_L_OFF,
	OBJ_BAR_END_L_ON,
	OBJ_STEP_MR1,				/* the red steps the seats stand on, from the highest: the middle's halves, */
	OBJ_STEP_EDGE,				/* the strips that join them, */
	OBJ_STEP_EDGE2,
	OBJ_STEP_EDGE3,
	OBJ_STEP_MR2,
	OBJ_STEP_MR3,
	OBJ_STEP_ML1,
	OBJ_STEP_ML2,
	OBJ_STEP_ML3,
	OBJ_STEP_L1 = 101,			/* and the sides', with the walls beside them */
	OBJ_STEP_L2,
	OBJ_STEP_L3,
	OBJ_SIDE_L1,
	OBJ_SIDE_L2,
	OBJ_SIDE_L3,
	OBJ_STEP_R1 = 112,
	OBJ_STEP_R2,
	OBJ_STEP_R3,
	OBJ_SIDE_R1,
	OBJ_SIDE_R2,
	OBJ_SIDE_R3,
	OBJ_LAMP_TEX = 121,			/* what holds the textures for the lamps on */
	OBJ_RAIL,					/* a length of the balustrade, */
	OBJ_RAIL_CL,				/* the same to see through, */
	OBJ_RAIL_FOOT,				/* and its foot, there when it is broken too */
	OBJ_POST = 130,				/* what stands between two lengths */
	OBJ_POST_CL
} ;

static Float rail_x[RAIL_NUM] = { RAIL_W, 0.0f, -RAIL_W } ;

/* where the rows of seats of a side stand, each from the one before */
static VECTOR seat_pos[SEAT_MAX] = {
	{ 8.0f, 1.3f, 0.2f },
	{ 0.0f, 0.1f, -1.0f },
	{ 0.0f, 0.6f, -7.0f },
	{ 0.0f, 0.6f, -7.0f },
	{ 0.0f, -1.1f, 13.0f },
	{ 0.0f, 0.6f, -7.0f },
	{ 0.0f, 0.6f, -7.0f },
	{ 0.0f, -1.1f, 13.0f },
	{ 0.0f, 0.6f, -7.0f },
	{ 0.0f, 0.6f, -7.0f },
	{ 0.0f, -1.1f, 13.0f },
	{ 0.0f, 0.6f, -7.0f },
	{ 0.0f, 0.6f, -7.0f },
	{ 0.0f, -1.1f, 13.0f },
	{ 0.0f, 0.6f, -7.0f },
} ;

/* the models the lamps light, and their two textures */
static LAMP_TEX lamp_tbl[LAMP_MAX] = {
	{ OBJ_LANDING_M, { 0, 5 } },
	{ OBJ_LANDING_R, { 0, 4 } },
	{ OBJ_LANDING_L, { 0, 4 } },
	{ OBJ_STEP_MR1, { 0, 2 } },
	{ OBJ_STEP_MR2, { 0, 2 } },
	{ OBJ_STEP_MR3, { 0, 2 } },
	{ OBJ_STEP_ML1, { 0, 2 } },
	{ OBJ_STEP_ML2, { 0, 2 } },
	{ OBJ_STEP_ML3, { 0, 2 } },
	{ OBJ_STEP_EDGE, { 0, 3 } },
	{ OBJ_STEP_EDGE2, { 0, 1 } },
	{ OBJ_STEP_EDGE3, { 0, 0 } },
	{ OBJ_STEP_R1, { 0, 2 } },
	{ OBJ_STEP_R2, { 0, 2 } },
	{ OBJ_STEP_R3, { 0, 2 } },
	{ OBJ_STEP_L1, { 0, 2 } },
	{ OBJ_STEP_L2, { 0, 2 } },
	{ OBJ_STEP_L3, { 0, 2 } },
} ;

static Sint32 piece_no[PIECE_MAX] = {
	125, 126, 127, 128, 129, 125, 126, 127, 128, 129,
	125, 126, 127, 128, 129, 125, 126, 127, 128, 129,
} ;

/* what is always drawn: the dome, the curtain, the floors, the seats' steps and the stairs between them */
static Sint32 hall_no[HALL_MAX] = {
	1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14,
	15, 16, 17, 85, 86, 87, 88, 89, 90, 91, 92, 93, 95, 96,
	97, 98, 99, 100, 94, 107, 108, 109, 110, 111, 120, 118, 119,
} ;

/* the rows of seats at +x and at -x, as they are seen from their front, and the same from their back; the last
   of each is not used */
static Sint32 right_no[SEAT_MAX + 1] = {
	26, 27, 27, 27, 29, 29, 29, 31, 31, 31, 33, 33, 33, 35, 35, 35,
} ;

static Sint32 left_no[SEAT_MAX + 1] = {
	58, 59, 59, 59, 61, 61, 61, 63, 63, 63, 65, 65, 65, 67, 67, 67,
} ;

static Sint32 right_no2[SEAT_MAX + 1] = {
	26, 28, 28, 28, 30, 30, 30, 32, 32, 32, 34, 34, 34, 36, 36, 36,
} ;

static Sint32 left_no2[SEAT_MAX + 1] = {
	58, 60, 60, 60, 62, 62, 62, 64, 64, 64, 66, 66, 66, 68, 68, 68,
} ;

static Sint32 chip_no[CHIP_KIND] = {
	132, 133, 134, 135, 136, 137,
} ;

/* the smoke's models (the effects'), by the frames left */
static Sint32 smoke_no[SMOKE_TIME] = {
	115, 115, 115, 115, 115, 115, 114, 114, 114, 114, 114, 114, 113,
	113, 113, 113, 113, 113, 112, 112, 112, 112, 112, 112, 111, 111,
	111, 111, 111, 111, 110, 110, 110, 110, 110, 109, 109, 109, 109,
	109, 108, 108, 108, 123, 123, 123, 122, 122, 122, 121, 121, 121,
	120, 120, 120, 119, 119, 119, 118, 118, 118, 117, 117, 117, 116,
} ;

static void rail_replay( void ) ;
static void rail_ck( void ) ;
static void burst_main( void ) ;
static void piece_init( void ) ;
static void piece_main( void ) ;
static void chip_init( void ) ;
static void chip_main( void ) ;
static void smoke_init( void ) ;
static void smoke_main( void ) ;
static void lamp_set( Sint32 no, Sint32 on ) ;
static void lamp_main( void ) ;
static void dust_main( void ) ;

void stg11_init( Sint32 slot )
{
	STG_STRIP *p, *s ;
	LAMP_TEX *l, *t ;
	Sint32 *obj ;
	Sint32 i, j, n ;

	stg11_obj = &stg_obj[slot][0] ;
	edge_drop_old = 0 ;
	lamp[0] = 1 ;
	lamp[1] = 1 ;
	l = lamp_tbl ;
	t = lamp_tex ;
	n = LAMP_MAX ;
	while( n ) {
		STG_TEX_GET( stg11_obj[l->no], tex_adr ) ;
		t->no = l->no ;
		t->tex[0] = tex_adr[0] ;
		t ++ ;
		l ++ ;
		n -- ;
	}
	STG_TEX_GET( stg11_obj[OBJ_LAMP_TEX], tex_adr ) ;
	l = lamp_tbl ;
	t = lamp_tex ;
	n = LAMP_MAX ;
	while( n ) {
		t->tex[1] = tex_adr[l->tex[1]] ;
		t ++ ;
		l ++ ;
		n -- ;
	}
	burst_state = BURST_NONE ;
	burst_time = 0 ;
	for( j = 0 ; j < RAIL_NUM ; j ++ ) rail[j] = 1 ;
	STG_LIGHT_INIT( 0.7f, 0x2200, 0x8200, 1.0f, 1.0f, 1.0f ) ;
	puff_init( 0 ) ;
}

/* the handrails of one flight of steps: its lower, middle and upper part */
#define BAR_PUT( low, mid, up ) \
	obj_put_lit( stg11_obj[low] ) ; \
	obj_put( stg11_obj[mid] ) ; \
	obj_put( stg11_obj[up] )

/* draw a side's rows of seats */
#define SEAT_PUT( tbl, x ) \
	pos = seat_pos ; \
	no = tbl ; \
	i = SEAT_MAX ; \
	while( i ) { \
		x ; \
		obj_put_lit( stg11_obj[*no ++] ) ; \
		pos ++ ; \
		i -- ; \
	}

/* the rails still whole, from the seats' side */
#pragma inline( rail_put )
static void rail_put( void )
{
	Sint32 i ;

	nlTranslate( RAIL_W, 0.0f, RAIL_Z ) ;
	i = 0 ;
	while( 1 ) {
		if( rail[i] ) obj_put_lit( stg11_obj[OBJ_RAIL] ) ;
		nlTranslate( -RAIL_W, 0.0f, 0.0f ) ;
		i ++ ;
		if( i >= RAIL_NUM ) break ;
	}
	return ;
}

void stg11_main( Sint32 slot )
{
	Sint32 i ;
	Float alpha ;
	Uint32 ang ;
	Sint32 *no ;
	VECTOR *pos ;

	ang = ( Uint16 )cam_ang_y ;
	nlObjPutSetVtxColorMode( 1 ) ;
	stg11_obj = &stg_obj[slot][0] ;
	stg_light_put() ;
	nlPushMatrix( NULL ) ;
	mtx_move_y( 1.0f ) ;
	mtx_store_d( &stg11_mtx ) ;
	dust_main() ;
	if( fight_stat != FS_REPLAY ) {
		if( !game_hold ) rail_ck() ;
		for( i = 0 ; i < RAIL_NUM ; i ++ ) rail_rec[rail_rec_no].rail[i] = rail[i] ;
		rail_rec[rail_rec_no].lamp = lamp[0] ;
		rail_rec_no = ( rail_rec_no + 1 ) % REC_MAX ;
	}
	else {
		rail_now = &rail_rec[( rail_rec_no + replay_frame ) % REC_MAX] ;
		lamp[0] = rail_now->lamp ;
		rail_replay() ;
	}
	burst_main() ;
	lamp_main() ;
	mtx_load_d( &stg11_mtx ) ;
	obj_put_lit( stg11_obj[OBJ_DOME] ) ;
	OBJ_LIST_PUT( obj_put, stg11_obj, hall_no, HALL_MAX ) ;
	if( lamp[0] == 0 ) {
		obj_put( stg11_obj[OBJ_BAR_END_R_OFF] ) ;
		obj_put( stg11_obj[OBJ_BAR_END_L_OFF] ) ;
	}
	else {
		obj_put( stg11_obj[OBJ_BAR_END_R_ON] ) ;
		obj_put( stg11_obj[OBJ_BAR_END_L_ON] ) ;
	}

	/* the sides the camera sees */
	if( ang < 0x5000 || ang > 0xB000 ) {
		obj_put( stg11_obj[OBJ_BACK_R1] ) ;
		obj_put( stg11_obj[OBJ_BACK_R2] ) ;
		obj_put( stg11_obj[OBJ_BACK_R3] ) ;
		obj_put( stg11_obj[OBJ_BACK_R4] ) ;
		obj_put( stg11_obj[OBJ_BACK_L1] ) ;
		obj_put( stg11_obj[OBJ_BACK_L2] ) ;
		obj_put( stg11_obj[OBJ_BACK_L3] ) ;
		obj_put( stg11_obj[OBJ_BACK_L4] ) ;
	}
	if( ang > 0x7000 ) {
		obj_put( stg11_obj[OBJ_ARCH_R1] ) ;
		obj_put( stg11_obj[OBJ_ARCH_R2] ) ;
		obj_put( stg11_obj[OBJ_ARCH_R3] ) ;
		obj_put( stg11_obj[OBJ_COLUMN_R2] ) ;
		obj_put( stg11_obj[OBJ_BOX_TOP_R] ) ;
		obj_put( stg11_obj[OBJ_BOX_R] ) ;
		obj_put( stg11_obj[OBJ_LOW_WALL_R] ) ;
		obj_put( stg11_obj[OBJ_COLUMN_R1] ) ;
		obj_put( stg11_obj[OBJ_NEAR_BOX_TOP_R] ) ;
		obj_put( stg11_obj[OBJ_NEAR_BOX_R] ) ;
		nlTranslate( 0.0f, 4.5f, 0.0f ) ;
		obj_put_lit( stg11_obj[OBJ_BOX_R] ) ;
		obj_put( stg11_obj[OBJ_NEAR_BOX_R] ) ;
		nlTranslate( 0.0f, 4.5f, 0.0f ) ;
		obj_put_lit( stg11_obj[OBJ_BOX_R] ) ;
		obj_put( stg11_obj[OBJ_NEAR_BOX_R] ) ;
	}
	mtx_load_d( &stg11_mtx ) ;
	if( ang < 0x9000 ) {
		obj_put_lit( stg11_obj[OBJ_NEAR_BOX_R] ) ;
		obj_put( stg11_obj[OBJ_ARCH_L1] ) ;
		obj_put( stg11_obj[OBJ_ARCH_L2] ) ;
		obj_put( stg11_obj[OBJ_ARCH_L3] ) ;
		obj_put( stg11_obj[OBJ_BOX_TOP_L] ) ;
		obj_put( stg11_obj[OBJ_BOX_L] ) ;
		obj_put( stg11_obj[OBJ_LOW_WALL_L] ) ;
		obj_put( stg11_obj[OBJ_COLUMN_L1] ) ;
		obj_put( stg11_obj[OBJ_COLUMN_L2] ) ;
		obj_put( stg11_obj[OBJ_NEAR_BOX_TOP_L] ) ;
		obj_put( stg11_obj[OBJ_NEAR_BOX_L] ) ;
		mtx_move_y( 4.5f ) ;
		obj_put_lit( stg11_obj[OBJ_BOX_L] ) ;
		obj_put( stg11_obj[OBJ_NEAR_BOX_L] ) ;
		mtx_move_y( 4.5f ) ;
		obj_put_lit( stg11_obj[OBJ_BOX_L] ) ;
		obj_put( stg11_obj[OBJ_NEAR_BOX_L] ) ;
	}
	mtx_load_d( &stg11_mtx ) ;
	if( ang < 0x1000 || ang > 0x8000 ) {
		obj_put_lit( stg11_obj[OBJ_STEP_R1] ) ;
		obj_put( stg11_obj[OBJ_STEP_R2] ) ;
		obj_put( stg11_obj[OBJ_STEP_R3] ) ;
		obj_put( stg11_obj[OBJ_SIDE_R1] ) ;
		obj_put( stg11_obj[OBJ_SIDE_R2] ) ;
		obj_put( stg11_obj[OBJ_SIDE_R3] ) ;
		if( ang < 0xB000 && ang > 0x5000 ) { SEAT_PUT( right_no2, nlTranslateV( pos ) ) ; }
		else { SEAT_PUT( right_no, nlTranslateV( pos ) ) ; }
	}
	mtx_load_d( &stg11_mtx ) ;
	if( ang < 0x8000 || ang > 0xF000 ) {
		obj_put_lit( stg11_obj[OBJ_STEP_L1] ) ;
		obj_put( stg11_obj[OBJ_STEP_L2] ) ;
		obj_put( stg11_obj[OBJ_STEP_L3] ) ;
		obj_put( stg11_obj[OBJ_SIDE_L1] ) ;
		obj_put( stg11_obj[OBJ_SIDE_L2] ) ;
		obj_put( stg11_obj[OBJ_SIDE_L3] ) ;
		if( ang < 0xB000 && ang > 0x5000 ) { SEAT_PUT( left_no2, nlTranslate( -pos->x, pos->y, pos->z ) ) ; }
		else { SEAT_PUT( left_no, nlTranslate( -pos->x, pos->y, pos->z ) ) ; }
	}
	mtx_load_d( &stg11_mtx ) ;
	if( lamp[0] == 0 ) {
		if( ang < 0x1000 || ang > 0xF000 || ( ang > 0x7000 && ang < 0x9000 ) ) {
			nlTranslate( 5.8f, 0.0f, 0.0f ) ;
			BAR_PUT( OBJ_BAR_A1_OFF, OBJ_BAR_A2_OFF, OBJ_BAR_A3_OFF ) ;
			nlTranslate( -11.6f, 0.0f, 0.0f ) ;
			BAR_PUT( OBJ_BAR_B1_OFF, OBJ_BAR_B2_OFF, OBJ_BAR_B3_OFF ) ;
		}
		else if( ang < 0x8000 ) {
			nlTranslate( 5.8f, 0.0f, 0.0f ) ;
			BAR_PUT( OBJ_BAR_B1_OFF, OBJ_BAR_B2_OFF, OBJ_BAR_B3_OFF ) ;
			nlTranslate( -11.6f, 0.0f, 0.0f ) ;
			BAR_PUT( OBJ_BAR_B1_OFF, OBJ_BAR_B2_OFF, OBJ_BAR_B3_OFF ) ;
		}
		else {
			nlTranslate( 5.8f, 0.0f, 0.0f ) ;
			BAR_PUT( OBJ_BAR_A1_OFF, OBJ_BAR_A2_OFF, OBJ_BAR_A3_OFF ) ;
			nlTranslate( -11.6f, 0.0f, 0.0f ) ;
			BAR_PUT( OBJ_BAR_A1_OFF, OBJ_BAR_A2_OFF, OBJ_BAR_A3_OFF ) ;
		}
	}
	else {
		if( ang < 0x1000 || ang > 0xF000 || ( ang > 0x7000 && ang < 0x9000 ) ) {
			nlTranslate( 5.8f, 0.0f, 0.0f ) ;
			BAR_PUT( OBJ_BAR_A1_ON, OBJ_BAR_A2_ON, OBJ_BAR_A3_ON ) ;
			nlTranslate( -11.6f, 0.0f, 0.0f ) ;
			BAR_PUT( OBJ_BAR_B1_ON, OBJ_BAR_B2_ON, OBJ_BAR_B3_ON ) ;
		}
		else if( ang < 0x8000 ) {
			nlTranslate( 5.8f, 0.0f, 0.0f ) ;
			BAR_PUT( OBJ_BAR_B1_ON, OBJ_BAR_B2_ON, OBJ_BAR_B3_ON ) ;
			nlTranslate( -11.6f, 0.0f, 0.0f ) ;
			BAR_PUT( OBJ_BAR_B1_ON, OBJ_BAR_B2_ON, OBJ_BAR_B3_ON ) ;
		}
		else {
			nlTranslate( 5.8f, 0.0f, 0.0f ) ;
			BAR_PUT( OBJ_BAR_A1_ON, OBJ_BAR_A2_ON, OBJ_BAR_A3_ON ) ;
			nlTranslate( -11.6f, 0.0f, 0.0f ) ;
			BAR_PUT( OBJ_BAR_A1_ON, OBJ_BAR_A2_ON, OBJ_BAR_A3_ON ) ;
		}
	}
	if( ang < 0x5000 || ang > 0xB000 ) {
		nlTranslate( 5.8f, 0.0f, 0.0f ) ;
		obj_put_lit( stg11_obj[OBJ_GATE] ) ;
		nlTranslate( 5.0f, 0.0f, 0.0f ) ;
		obj_put_lit( stg11_obj[OBJ_GATE] ) ;
	}

	/* the balustrade, to see through from beyond it */
	mtx_load_d( &stg11_mtx ) ;
	if( cam_z > 6.5f ) {
		alpha = 0.6f ;
		nlObjPutSetVtxColorMode( 0 ) ;
		nlTranslate( RAIL_W, 0.0f, RAIL_Z ) ;
		for( i = 0 ; i < RAIL_NUM ; i ++ ) {
			if( rail[i] ) obj_put_lit_a( stg11_obj[OBJ_RAIL_CL], alpha ) ;
			obj_put_lit( stg11_obj[OBJ_RAIL_FOOT] ) ;
			nlTranslate( -RAIL_W, 0.0f, 0.0f ) ;
		}
		mtx_load_d( &stg11_mtx ) ;
		nlTranslate( RAIL_W * 1.5f, 0.0f, RAIL_Z ) ;
		i = RAIL_NUM + 1 ;
		while( i ) {
			obj_put_lit_a( stg11_obj[OBJ_POST_CL], alpha ) ;
			nlTranslate( -RAIL_W, 0.0f, 0.0f ) ;
			i -- ;
		}
		nlObjPutSetVtxColorMode( 1 ) ;
	}
	else {
		rail_put() ;
		mtx_load_d( &stg11_mtx ) ;
		nlTranslate( RAIL_W * 1.5f, 0.0f, RAIL_Z ) ;
		i = RAIL_NUM + 1 ;
		while( i ) {
			obj_put_lit( stg11_obj[OBJ_POST] ) ;
			nlTranslate( -RAIL_W, 0.0f, 0.0f ) ;
			i -- ;
		}
	}
	nlPopMatrix( 1 ) ;
	edge_drop_old = edge_drop_on ;
}

/* the rails as they were in the frame a replay shows */
static void rail_replay( void )
{
	Sint32 i, n ;
	Float min, d ;
	VECTOR v ;

	if( fight_stat_old != FS_REPLAY ) burst_state = BURST_NONE ;
	min = 100000.0f ;
	n = 0 ;
	if( replay_frame == ( rail_rec_last + 1 ) % REC_MAX ) {
		if( rail_now->who == 1 ) {
			RAIL_NEAR( 0, RAIL_NUM ) ;
			burst_state = BURST_NEW ;
		}
		else if( rail_now->who == 2 ) {
			RAIL_NEAR( 1, RAIL_NUM ) ;
			burst_state = BURST_NEW ;
		}
	}
	if( rail_rec_last == ( replay_frame + 1 ) % REC_MAX ) burst_state = BURST_NONE ;
	burst_time = rail_now->time ;
	for( i = 0 ; i < RAIL_NUM ; i ++ ) {
		rail[i] = rail_now->rail[i] ;
		if( !rail_now->rail[i] ) n = i ;
	}
	burst_pos.x = rail_x[n] ;
	burst_pos.y = RAIL_Y ;
	burst_pos.z = RAIL_Z ;
	rail_rec_last = replay_frame ;
}

/* break the rail a fighter is thrown at */
static void rail_ck( void )
{
	Sint32 i, n ;
	Float min, d ;
	VECTOR v ;

	if( fight_stat == FS_RESULT && fight_stat_old != FS_RESULT && burst_time == 0 ) burst_state = BURST_NONE ;
	if( fight_stat == FS_START && fight_stat_old != FS_START ) {
		burst_state = BURST_NONE ;
		burst_time = 0 ;
	}
	rail_rec[rail_rec_no].time = burst_time ;
	n = 0 ;
	min = 100000.0f ;
	if( pl_info[0].wall_touch == WT_BREAK ) {
		RAIL_NEAR( 0, RAIL_NUM ) ;
		rail_rec[rail_rec_no].who = 1 ;
	}
	else if( pl_info[1].wall_touch == WT_BREAK ) {
		RAIL_NEAR( 1, RAIL_NUM ) ;
		rail_rec[rail_rec_no].who = 2 ;
	}
	else {
		rail_rec[rail_rec_no].who = 0 ;
		return ;
	}
	burst_state = BURST_NONE ;
	burst_time = 0 ;
	for( i = 0 ; i < RAIL_NUM ; i ++ ) rail[i] = 1 ;
	burst_pos.x = rail_x[n] ;
	burst_pos.y = RAIL_Y ;
	burst_pos.z = RAIL_Z ;
	burst_state = BURST_NEW ;
	rail[n] = 0 ;
}

static void burst_main( void )
{
	Sint32 i ;

	if( edge_drop_on ) {
		burst_state = BURST_NONE ;
		burst_time = 0 ;
		for( i = 0 ; i < RAIL_NUM ; i ++ ) rail[i] = 1 ;
	}
	switch( burst_state ) {
	case BURST_NONE :
		if( fight_stat != FS_REPLAY && fight_stat != FS_RESULT ) {
			burst_state = BURST_NONE ;
			burst_time = 0 ;
			for( i = 0 ; i < RAIL_NUM ; i ++ ) rail[i] = 1 ;
		}
		break ;
	case BURST_NEW :
		piece_init() ;
		chip_init() ;
		smoke_init() ;
		burst_time = RAIL_TIME ;
		burst_state = BURST_ON ;
		snd_se( SE_BREAK ) ;
		break ;
	default :
		piece_main() ;
		chip_main() ;
		smoke_main() ;
		break ;
	}
	if( fight_stat != FS_REPLAY && !game_hold ) {
		if( burst_time ) {
			burst_time -- ;
			if( burst_time == 0 ) burst_state = BURST_NONE ;
		}
	}
}

static void piece_init( void )
{
	PIECE *p ;
	Sint32 i ;
	VECTOR d ;

	p = piece ;
	i = PIECE_MAX ;
	while( i ) {
		d.x = ( nlRandom() - 0.5f ) * 3.5f ;
		d.y = ( nlRandom() - 0.5f ) * 0.3f ;
		d.z = ( nlRandom() - 0.5f ) * 0.1f ;
		p->pos.x = burst_pos.x + d.x ;
		p->pos.y = burst_pos.y + d.y ;
		p->pos.z = burst_pos.z + d.z ;
		p->v.x = d.x * 0.1f ;
		p->v.y = nlRandom() * 0.4f ;
		p->v.z = nlRandom() * 0.35f ;
		p->rx_add = nlRand() & 0xFFF ;
		p->ry_add = nlRand() & 0xFFF ;
		p->time = 60 ;
		p ++ ;
		i -- ;
	}
}

static void piece_main( void )
{
	PIECE *p ;
	Sint32 i ;

	if( game_hold == 0 ) {
		p = piece ;
		i = PIECE_MAX ;
		while( i ) {
			if( p->time ) {
				p->pos.x += p->v.x ;
				p->pos.y += p->v.y ;
				p->pos.z += p->v.z ;
				p->rx += p->rx_add ;
				p->ry += p->ry_add ;
				p->v.y -= 0.01f ;
				if( p->v.z > 0.0f ) p->v.z -= 0.005f ;
				p->time -- ;
			}
			p ++ ;
			i -- ;
		}
	}
	p = piece ;
	i = PIECE_MAX ;
	while( i ) {
		if( p->time ) {
			mtx_load_d( &stg11_mtx ) ;
			nlTranslateV( &p->pos ) ;
			mtx_rot_y( p->ry ) ;
			mtx_rot_x( p->rx ) ;
			obj_put_lit( stg11_obj[piece_no[PIECE_MAX - i]] ) ;
		}
		p ++ ;
		i -- ;
	}
}

static void chip_init( void )
{
	CHIP *p ;
	Sint32 i ;
	VECTOR d ;

	p = chip ;
	i = CHIP_MAX ;
	while( i ) {
		d.x = ( nlRandom() - 0.5f ) * 4.0f ;
		d.y = ( nlRandom() - 0.5f ) * 2.0f ;
		d.z = ( nlRandom() - 0.5f ) * 0.3f ;
		p->pos.x = burst_pos.x + d.x ;
		p->pos.y = burst_pos.y + d.y ;
		p->pos.z = burst_pos.z + d.z ;
		p->v.x = d.x * nlRandom() * 0.05f ;
		p->v.y = nlRandom() * 0.3f ;
		p->v.z = nlRandom() * 0.7f ;
		p->scale = 0.2f + nlRandom() * 0.4f ;
		p->rx_add = nlRand() & 0xFFF ;
		p->ry_add = nlRand() & 0xFFF ;
		p->time = 60 ;
		p->no = nlRand() % CHIP_KIND ;
		p ++ ;
		i -- ;
	}
}

static void chip_main( void )
{
	CHIP *p ;
	Sint32 i ;

	if( game_hold == 0 ) {
		p = chip ;
		i = CHIP_MAX ;
		while( i ) {
			if( p->time ) {
				p->pos.x += p->v.x ;
				p->pos.y += p->v.y ;
				p->pos.z += p->v.z ;
				p->rx += p->rx_add ;
				p->ry += p->ry_add ;
				p->v.y -= 0.01f ;
				if( p->v.z > 0.0f ) p->v.z -= 0.01f ;
				p->time -- ;
			}
			p ++ ;
			i -- ;
		}
	}
	p = chip ;
	i = CHIP_MAX ;
	while( i ) {
		if( p->time ) {
			mtx_load_d( &stg11_mtx ) ;
			nlTranslateV( &p->pos ) ;
			mtx_rot_y( p->ry ) ;
			mtx_rot_x( p->rx ) ;
			mtx_scale_xy( p->scale, p->scale ) ;
			obj_put_lit( stg11_obj[chip_no[p->no]] ) ;
		}
		p ++ ;
		i -- ;
	}
}

static void smoke_init( void )
{
	SMOKE *p ;
	Sint32 i ;
	VECTOR d ;
	VECTOR v[SMOKE_MAX + 1] = {		/* from 1: the first is not used */
		{ 1.1f, -0.2f, 0.8f },
		{ -1.2f, -0.5f, 0.7f },
		{ 0.05f, -0.1f, 0.2f },
		{ -0.75f, -0.6f, 1.3f },
		{ 0.65f, -0.5f, 1.2f },
		{ 1.1f, -0.2f, 0.8f },
	} ;

	p = smoke ;
	i = SMOKE_MAX ;
	while( i ) {
		d.x = v[i].x ;
		d.y = v[i].y ;
		d.z = v[i].z ;
		p->pos.x = burst_pos.x + d.x ;
		p->pos.y = burst_pos.y + d.y ;
		p->pos.z = burst_pos.z + d.z ;
		p->v.x = d.x * 0.04f ;
		p->v.y = 0.02f + 0.01f * nlRandom() ;
		p->v.z = 0.02f + 0.02f * nlRandom() ;
		p->scale = 1.2f + 0.5f * nlRandom() ;
		p->time = SMOKE_TIME + nlRand() % 3 ;
		p ++ ;
		i -- ;
	}
}

static void smoke_main( void )
{
	SMOKE *p ;
	Sint32 i ;

	if( game_hold == 0 ) {
		p = smoke ;
		i = SMOKE_MAX ;
		while( i ) {
			if( p->time ) {
				if( p->time < SMOKE_TIME ) {
					p->pos.x += p->v.x ;
					p->pos.y += p->v.y ;
					p->pos.z += p->v.z ;
					p->v.y *= 0.98f ;
					if( p->time > 45 ) p->scale += 0.06f ;
				}
				p->time -- ;
			}
			p ++ ;
			i -- ;
		}
	}
	p = smoke ;
	i = SMOKE_MAX ;
	while( i ) {
		if( p->time < SMOKE_TIME ) {
			mtx_load_d( &stg11_mtx ) ;
			nlTranslateV( &p->pos ) ;
			mtx_rot_y( cam_ang_y ) ;
			mtx_rot_x( -cam_ang_x ) ;
			mtx_scale_xy( p->scale, p->scale ) ;
			scale_set( 10.0f ) ;
			obj_put_lit_a( efc_obj[smoke_no[p->time]], p->time * ( 1.0f / SMOKE_TIME ) * 0.4f ) ;
		}
		p ++ ;
		i -- ;
	}
}

/* give a model its texture for the lamps on or off */
static void lamp_set( Sint32 no, Sint32 on )
{
	STG_STRIP *p, *s ;
	Sint32 adr ;

	p = OBJ_STRIP( stg11_obj[lamp_tex[no].no] ) ;
	while( p->pcw ) {
		s = p ;
		p = s + 1 ;
		if( on == 0 ) adr = lamp_tex[no].tex[0] ;
		else adr = lamp_tex[no].tex[1] ;
		STG_TEX_SET( s, adr ) ;
		STG_STRIP_SKIP( p, s ) ;
	}
}

/* turn the lamps on or off as a fighter has fallen over the edge */
static void lamp_main( void )
{
	Sint32 i ;

	if( fight_stat != FS_REPLAY ) {
		if( edge_drop_on && !edge_drop_old ) {
			if( lamp[0] ) lamp[0] = 0 ;
			else lamp[0] = 1 ;
		}
		if( lamp[0] != lamp[1] ) {
			for( i = 0 ; i < LAMP_MAX ; i ++ ) lamp_set( i, lamp[0] ) ;
		}
		lamp[1] = lamp[0] ;
	}
	else {
		for( i = 0 ; i < LAMP_MAX ; i ++ ) lamp_set( i, lamp[0] ) ;
	}
}

/* the puffs of the fighters' feet, cleared as a part of the fight begins or a fighter falls over the edge */
static void dust_main( void )
{
	Sint32 i ;

	if( game_hold == 0 && fight_stat_old == fight_stat ) {
		for( i = 0 ; i < nl_vwait_count ; i ++ ) puff_move() ;
		puff_pl_set() ;
	}
	if( fight_stat_old != fight_stat && ( fight_stat == FS_START || fight_stat == FS_REPLAY || fight_stat == FS_RESULT ) ) puff_init( 0 ) ;
	if( edge_drop_on && !edge_drop_old ) puff_init( 0 ) ;
	if( frame_over ) puff_init( 0 ) ;
	puff_draw() ;
}
