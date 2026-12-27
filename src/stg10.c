/* Stage 10, the opera house's gallery: a stone balustrade of nine lengths (rail) along one side looks out on the
   hall. A fighter thrown at it breaks the nearest, which stays broken for three seconds; a replay breaks them
   again where they broke. Each throws its pieces, chips and smoke. */
#include "types.h"
#include "matrix.h"
#include "sega.h"
#include "gamenow.h"
#include "player.h"
#include "modelobj.h"
#include "sound.h"
#include "stg.h"
#include "screen.h"
#include "opera.h"
#include "conte.h"
#include "camera.h"
#include "plwork.h"
#include "stgnow.h"

#define PIECE_MAX	13
#define CHIP_MAX	50
#define CHIP_KIND	6
#define SMOKE_MAX	5
#define SMOKE_TIME	65
#define HALL_MAX	70
#define WALL_MAX	10
#define WALL_BACK_Z	-14.278999f		/* of the two walls next to the back's */
#define RAIL_TIME	180			/* how long a rail stays broken */
#define RAIL_Z		3.7f

#define SCENE_OPERA	11			/* the storyboard's scene with a fog of its own */

RAIL_REC rail_rec[REC_MAX] ;
RAIL_REC *rail_now ;
Uint16 rail_rec_no ;
Uint16 rail_rec_last ;
#pragma aligndata8( stg10_mtx )
static MATRIX stg10_mtx ;
static PIECE piece[PIECE_MAX] ;
static CHIP chip[CHIP_MAX] ;
static SMOKE smoke[SMOKE_MAX] ;
static Uint8 rail[RAIL_MAX] ;			/* 1, whole */
static Sint32 unk_0C27D588[2] ;			/* never used */
static Sint32 **stg10_obj ;
static VECTOR burst_pos ;
static Uint8 burst_state ;
static Uint16 burst_time ;				/* until the rails are whole again */
static Uint8 sight_on ;

/* the models of the stage's file that are drawn by name; L and R are the sides at -x and +x */
enum {
	OBJ_DOME,					/* a quarter of the hall's dome, which sets the light for the rest */
	OBJ_SIDE_L = 23,			/* a side of the gallery */
	OBJ_RUG_WHITE = 65,			/* the carpet's pattern, by its colours: petals, leaves and lines */
	OBJ_RUG_EDGE = 70,
	OBJ_RUG_BLACK,
	OBJ_RUG_GREEN_L,
	OBJ_RUG_GREEN_R,
	OBJ_RUG_LINE_M,
	OBJ_RUG_LINE_L,
	OBJ_RUG_LINE_R,
	OBJ_RUG_RING,
	OBJ_RUG_RED,
	OBJ_GATE_REFLECT = 85,		/* a barred gate's reflection in the floor, */
	OBJ_GATE,					/* and the gate */
	OBJ_SIDE_R = 97,
	OBJ_DOORWAY = 99,			/* what a gate stands in, */
	OBJ_BALCONY = 105,			/* and the balcony behind it, with drapes */
	OBJ_RAIL = 126,				/* a length of the balustrade, */
	OBJ_RAIL_CL,				/* the same to see through, */
	OBJ_RAIL_FOOT,				/* and what is left of it, broken */
	OBJ_END_L,					/* the balustrade's ends */
	OBJ_END_L_CL,
	OBJ_END_R,
	OBJ_END_R_CL,
	OBJ_POST = 144,				/* what stands between two lengths */
	OBJ_POST_CL,
	OBJ_LEDGE,					/* below it, seen from outside */
	OBJ_SIGHT_CROSS = 163,		/* a sight's cross hairs, and the sight */
	OBJ_SIGHT
} ;

/* the smoke's models (the effects'), by the frames left */
static Sint32 smoke_no[SMOKE_TIME] = {
	115, 115, 115, 115, 115, 115, 114, 114, 114, 114, 114, 114, 113,
	113, 113, 113, 113, 113, 112, 112, 112, 112, 112, 112, 111, 111,
	111, 111, 111, 111, 110, 110, 110, 110, 110, 109, 109, 109, 109,
	109, 108, 108, 108, 123, 123, 123, 122, 122, 122, 121, 121, 121,
	120, 120, 120, 119, 119, 119, 118, 118, 118, 117, 117, 117, 116,
} ;

static Sint32 chip_no[CHIP_KIND] = {
	147, 148, 149, 150, 151, 152,
} ;

static Sint32 piece_no[PIECE_MAX] = {
	133, 134, 135, 136, 137, 138, 139, 140, 141, 141, 141, 142, 143,
} ;

/* the gallery and the hall beyond it, seen from inside the gallery. The floor shines: the walls are built once
   more upside down below it, and show through the carpet's pattern (rug_put). */
static Sint32 in_no[HALL_MAX] = {
	1, 2, 3, 4, 5, 6, 7, 8, 17, 19, 21, 24, 25, 26,
	27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40,
	41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54,
	55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 66, 67, 68, 69,
	79, 80, 81, 82, 83, 84, 87, 89, 90, 93, 94, 98, 101, 103,
} ;

/* the same from over the balustrade, where the pattern is solid: walls without the reflection */
static Sint32 out_no[HALL_MAX] = {
	1, 2, 3, 4, 5, 6, 7, 8, 18, 20, 22, 24, 25, 26,
	27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40,
	41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54,
	55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 66, 67, 68, 69,
	79, 80, 81, 82, 83, 84, 88, 92, 91, 96, 95, 98, 102, 104,
} ;

/* the walls round the gallery, and the dark side of each, drawn with it while it lets the view through */
static Sint32 wall_no[WALL_MAX] = {
	106, 110, 112, 114, 116, 118, 120, 122, 124, 107,
} ;

static Sint32 wall_on_no[WALL_MAX] = {
	109, 111, 113, 115, 117, 119, 121, 123, 125, 108,
} ;

/* where a rail's pieces start */
static VECTOR piece_pos[PIECE_MAX] = {
	{ 1.4f, 1.0f, 3.7f },
	{ 0.8f, 1.0f, 3.6f },
	{ 0.7f, 1.0f, 3.75f },
	{ 0.0f, 1.0f, 3.6f },
	{ -0.25f, 1.0f, 3.785f },
	{ -0.875f, 1.0f, 3.625f },
	{ -0.8f, 1.0f, 3.77f },
	{ -1.5f, 1.0f, 3.7f },
	{ -1.125f, 0.575f, 3.704f },
	{ -0.375f, 0.575f, 3.704f },
	{ 1.125f, 0.575f, 3.704f },
	{ 0.364f, 0.75f, 3.704f },
	{ 0.375f, 0.4f, 3.704f },
} ;

static VECTOR wall_pos[WALL_MAX] = {
	{ -18.9f, 1.0f, -1.8f },
	{ -17.2f, 1.0f, -7.2499999f },
	{ -14.3f, 1.0f, -11.55f },
	{ -8.208f, 1.0f, WALL_BACK_Z },
	{ -2.7f, 1.0f, -15.0f },
	{ 2.7f, 1.0f, -15.0f },
	{ 8.208f, 1.0f, WALL_BACK_Z },
	{ 14.3f, 1.0f, -11.55f },
	{ 17.2f, 1.0f, -7.2499999f },
	{ 18.9f, 1.0f, -1.8f },
} ;

static Float rail_x[RAIL_MAX] = {
	-15.0f, -11.25f, -7.5f, -3.75f, 0.0f, 3.75f, 7.5f, 11.25f, 15.0f,
} ;

static void rail_replay( void ) ;
static void rail_ck( void ) ;
static void burst_main( void ) ;
static void piece_put( void ) ;
static void piece_init( void ) ;
static void piece_main( void ) ;
static void chip_init( void ) ;
static void chip_main( void ) ;
static void smoke_init( void ) ;
static void smoke_main( void ) ;
static void wall_put( void ) ;
static void rug_put( void ) ;
static void sight_put( void ) ;
static void stg10_fog( void ) ;

void stg10_init( register Sint32 slot )
{
	RAIL_REC *p ;
	Sint32 i ;

	stg10_obj = &stg_obj[slot][0] ;
	if( fight_stat != FS_REPLAY ) {
		p = rail_rec ;
		i = REC_MAX ;
		do {
			p->time = 0 ;
			p->lamp = 0 ;
			p->who = 0 ;
			p = p + 1 ;
		} while( -- i ) ;
		rail_rec_no = 0 ;
	}
	burst_state = BURST_NONE ;
	burst_time = 0 ;
	for( i = 0 ; i < RAIL_MAX ; i ++ ) rail[i] = 1 ;
	sight_on = 0 ;
	STG_LIGHT_INIT( 0.7f, 0, 0x1000, 1.0f, 1.0f, 1.0f ) ;
}

/* draw a doorway, its gate and the gate's reflection */
#define POST_PUT( p ) \
	mtx_load_d( &view_mtx ) ; \
	nlTranslate( ( p ).pos.x, 1.0f + ( p ).pos.y, ( p ).pos.z ) ; \
	mtx_rot_y( ( p ).ang ) ; \
	obj_put_lit( stg10_obj[OBJ_DOORWAY] ) ; \
	nlTranslate( 0.0f, -2.4f, 0.0f ) ; \
	obj_put_lit( stg10_obj[OBJ_GATE] ) ; \
	nlTranslate( 0.0f, 2.4f, 0.0f ) ; \
	obj_put_lit( stg10_obj[OBJ_GATE_REFLECT] )

/* a side of the gallery, and the place of its doorway i */
#define ROW_PUT( i, end ) \
	mtx_load_d( &view_mtx ) ; \
	nlTranslate( 0.0f, 1.0f, 0.0f ) ; \
	obj_put_lit( stg10_obj[end] ) ; \
	nlTranslate( stg04_door[i].pos.x, stg04_door[i].pos.y, stg04_door[i].pos.z ) ; \
	mtx_rot_y( stg04_door[i].ang )

#define BALCONY_PUT( p ) \
	mtx_load_d( &view_mtx ) ; \
	nlTranslate( ( p ).pos.x, 1.0f + ( p ).pos.y, ( p ).pos.z ) ; \
	mtx_rot_y( ( p ).ang ) ; \
	obj_put_lit( stg10_obj[OBJ_BALCONY] )

void stg10_main( Sint32 slot )
{
	Sint32 i ;
	Uint32 ang ;
	Float alpha ;
	Sint32 *no ;
	Uint8 *p ;

	nlObjPutSetVtxColorMode( 1 ) ;
	ang = ( Uint16 )cam_ang_y ;
	stg10_obj = &stg_obj[slot][0] ;
	stg_light_put() ;
	nlPushMatrix( NULL ) ;
	nlTranslate( 0.0f, 1.0f, 0.0f ) ;
	mtx_store_d( &stg10_mtx ) ;
	sight_put() ;
	if( fight_stat != FS_REPLAY ) {
		if( !game_hold ) rail_ck() ;
		for( i = 0 ; i < RAIL_MAX ; i ++ ) rail_rec[rail_rec_no].rail[i] = rail[i] ;
		rail_rec_no = ( rail_rec_no + 1 ) % REC_MAX ;
	}
	else {
		rail_now = &rail_rec[( rail_rec_no + replay_frame ) % REC_MAX] ;
		rail_replay() ;
	}
	burst_main() ;
	rug_put() ;
	mtx_load_d( &stg10_mtx ) ;
	obj_put_lit( stg10_obj[OBJ_DOME] ) ;
	if( cam_z > RAIL_Z ) {
		alpha = 0.6f ;
		OBJ_LIST_PUT( obj_put, stg10_obj, out_no, HALL_MAX ) ;
		obj_put( stg10_obj[OBJ_LEDGE] ) ;
		obj_put( stg10_obj[OBJ_END_L_CL] ) ;
		obj_put( stg10_obj[OBJ_END_R_CL] ) ;
		nlObjPutSetVtxColorMode( 0 ) ;
		nlTranslate( -13.125f, 0.0f, 3.5f ) ;
		i = RAIL_MAX - 1 ;
		while( i ) {
			obj_put_lit_a( stg10_obj[OBJ_POST_CL], alpha ) ;
			nlTranslate( RAIL_W, 0.0f, 0.0f ) ;
			i -- ;
		}
		mtx_load_d( &stg10_mtx ) ;
		nlTranslate( -15.0f, 0.0f, RAIL_Z ) ;
		p = rail ;
		i = RAIL_MAX ;
		while( i ) {
			if( *p ) obj_put_lit_a( stg10_obj[OBJ_RAIL_CL], alpha ) ;
			nlTranslate( RAIL_W, 0.0f, 0.0f ) ;
			p ++ ;
			i -- ;
		}
	}
	else {
		OBJ_LIST_PUT( obj_put, stg10_obj, in_no, HALL_MAX ) ;
		obj_put( stg10_obj[OBJ_END_L] ) ;
		obj_put( stg10_obj[OBJ_END_R] ) ;
		nlTranslate( -13.125f, 0.0f, 3.5f ) ;
		i = RAIL_MAX - 1 ;
		while( i ) {
			obj_put_lit( stg10_obj[OBJ_POST] ) ;
			nlTranslate( RAIL_W, 0.0f, 0.0f ) ;
			i -- ;
		}
		mtx_load_d( &stg10_mtx ) ;
		nlTranslate( -15.0f, 0.0f, RAIL_Z ) ;
		p = rail ;
		i = RAIL_MAX ;
		while( i ) {
			if( *p ) obj_put_lit( stg10_obj[OBJ_RAIL] ) ;
			else obj_put_lit( stg10_obj[OBJ_RAIL_FOOT] ) ;
			nlTranslate( RAIL_W, 0.0f, 0.0f ) ;
			p ++ ;
			i -- ;
		}
	}
	nlObjPutSetVtxColorMode( 1 ) ;

	/* the doorways on the sides the camera sees */
	for( i = 0 ; i < 3 ; i ++ ) { POST_PUT( stg04_door[i] ) ; }
	if( ang < 0x8800 || ang > 0xD800 ) {
		for( i = 3 ; i < 6 ; i ++ ) {
			ROW_PUT( i, OBJ_SIDE_L ) ;
			if( i != 5 ) obj_put_lit( stg10_obj[OBJ_DOORWAY] ) ;
			nlTranslate( 0.0f, -2.4f, 0.0f ) ;
			obj_put_lit( stg10_obj[OBJ_GATE] ) ;
			nlTranslate( 0.0f, 2.4f, 0.0f ) ;
			obj_put_lit( stg10_obj[OBJ_GATE_REFLECT] ) ;
		}
	}
	if( ang < 0x2800 || ang > 0x7800 ) {
		for( i = 6 ; i < 9 ; i ++ ) {
			ROW_PUT( i, OBJ_SIDE_R ) ;
			if( i != 8 ) obj_put_lit( stg10_obj[OBJ_DOORWAY] ) ;
			nlTranslate( 0.0f, -2.4f, 0.0f ) ;
			obj_put_lit( stg10_obj[OBJ_GATE] ) ;
			nlTranslate( 0.0f, 2.4f, 0.0f ) ;
			obj_put_lit( stg10_obj[OBJ_GATE_REFLECT] ) ;
		}
	}
	for( i = 0 ; i < 3 ; i ++ ) { BALCONY_PUT( stg04_balcony[i] ) ; }
	if( ang < 0x8800 || ang > 0xD800 ) {
		for( i = 3 ; i < 6 ; i ++ ) { BALCONY_PUT( stg04_balcony[i] ) ; }
	}
	if( ang < 0x2800 || ang > 0x7800 ) {
		for( i = 6 ; i < 9 ; i ++ ) { BALCONY_PUT( stg04_balcony[i] ) ; }
	}
	wall_put() ;
	nlPopMatrix( 1 ) ;
	if( game_hold ) return ;
	stg10_fog() ;
}

/* the rails as they were in the frame a replay shows */
static void rail_replay( void )
{
	Sint32 i, n ;
	Float min, d ;
	VECTOR v ;

	n = 0 ;
	if( fight_stat_old != FS_REPLAY ) burst_state = BURST_NONE ;
	min = 100000.0f ;
	if( replay_frame == ( rail_rec_last + 1 ) % REC_MAX ) {
		if( rail_now->who == 1 ) {
			RAIL_NEAR( 0, RAIL_MAX ) ;
			burst_state = BURST_NEW ;
		}
		else if( rail_now->who == 2 ) {
			RAIL_NEAR( 1, RAIL_MAX ) ;
			burst_state = BURST_NEW ;
		}
	}
	if( rail_rec_last == ( replay_frame + 1 ) % REC_MAX ) burst_state = BURST_NONE ;
	burst_time = rail_now->time ;
	for( i = 0 ; i < RAIL_MAX ; i ++ ) {
		rail[i] = rail_now->rail[i] ;
		if( !rail_now->rail[i] ) n = i ;
	}
	burst_pos.x = rail_x[n] ;
	burst_pos.y = 1.0f ;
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
		RAIL_NEAR( 0, RAIL_MAX ) ;
		rail_rec[rail_rec_no].who = 1 ;
	}
	else if( pl_info[1].wall_touch == WT_BREAK ) {
		RAIL_NEAR( 1, RAIL_MAX ) ;
		rail_rec[rail_rec_no].who = 2 ;
	}
	else {
		rail_rec[rail_rec_no].who = 0 ;
		return ;
	}
	burst_state = BURST_NONE ;
	burst_time = 0 ;
	for( i = 0 ; i < RAIL_MAX ; i ++ ) rail[i] = 1 ;
	burst_pos.x = rail_x[n] ;
	burst_pos.y = 1.0f ;
	burst_pos.z = RAIL_Z ;
	burst_state = BURST_NEW ;
	rail[n] = 0 ;
}

static void burst_main( void )
{
	Sint32 i ;

	switch( burst_state ) {
	case BURST_NONE :
		if( fight_stat != FS_REPLAY && fight_stat != FS_RESULT ) {
			burst_state = BURST_NONE ;
			burst_time = 0 ;
			for( i = 0 ; i < RAIL_MAX ; i ++ ) rail[i] = 1 ;
		}
		break ;
	case BURST_NEW :
		piece_init() ;
		chip_init() ;
		smoke_init() ;
		piece_put() ;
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

static void piece_put( void )
{
	PIECE *p ;
	Sint32 i ;

	p = piece ;
	i = PIECE_MAX ;
	do {
		mtx_load_d( &stg10_mtx ) ;
		nlTranslateV( &p->pos ) ;
		mtx_rot_y( p->ry ) ;
		mtx_rot_x( p->rx ) ;
		obj_put_lit( stg10_obj[piece_no[PIECE_MAX - i]] ) ;
		p ++ ;
	} while( -- i ) ;
}

static void piece_init( void )
{
	PIECE *p ;
	VECTOR *o ;
	Sint32 i ;

	p = piece ;
	o = piece_pos ;
	i = PIECE_MAX ;
	while( i ) {
		p->pos.x = o->x + burst_pos.x ;
		p->pos.y = o->y ;
		p->pos.z = o->z ;
		p->v.x = o->x * nlRandom() * 0.1f ;
		p->v.y = nlRandom() * 0.2f ;
		p->v.z = nlRandom() * 1.0f ;
		p->rx_add = nlRand() & 0xFFF ;
		p->ry_add = nlRand() & 0xFFF ;
		p->time = 60 + nlRand() % 120 ;
		o ++ ;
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
		mtx_load_d( &stg10_mtx ) ;
		nlTranslateV( &p->pos ) ;
		mtx_rot_y( p->ry ) ;
		mtx_rot_x( p->rx ) ;
		obj_put_lit( stg10_obj[piece_no[PIECE_MAX - i]] ) ;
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
		p->time = 60 + nlRand() % 120 ;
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
	do {
		mtx_load_d( &stg10_mtx ) ;
		nlTranslateV( &p->pos ) ;
		mtx_rot_y( p->ry ) ;
		mtx_rot_x( p->rx ) ;
		mtx_scale_xy( p->scale, p->scale ) ;
		obj_put_lit( stg10_obj[chip_no[p->no]] ) ;
		p ++ ;
	} while( -- i ) ;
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
			mtx_load_d( &stg10_mtx ) ;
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

/* the walls round the gallery: one that stands before a fighter lets the view through */
static void wall_put( void )
{
	Sint32 i ;
	VECTOR *pos ;
	Sint32 *no, *on ;
	VECTOR v, n ;
	Float dist[3] ;
	Float a ;

	for( i = 0 ; i < PL_MAX ; i ++ ) {
		v.x = pl_info[i].x - cam_x ;
		v.y = pl_info[i].y - cam_y ;
		v.z = pl_info[i].z - cam_z ;
		dist[i] = nlScalor( &v ) ;
	}
	if( dist[0] >= dist[1] ) {
		dist[2] = dist[0] ;
		dist[0] = dist[1] ;
		dist[1] = dist[2] ;
	}
	mtx_load_d( &view_mtx ) ;
	nlTranslate( 0.0f, 1.0f, 0.0f ) ;
	no = wall_no ;
	on = wall_on_no ;
	pos = wall_pos ;
	i = WALL_MAX ;
	while( i ) {
		nlObjPutSetVtxColorMode( 0 ) ;
		v.x = pos->x - cam_x ;
		v.y = pos->y - cam_y ;
		v.z = pos->z - cam_z ;
		dist[2] = nlScalor( &v ) ;
		if( dist[1] > dist[2] ) {
			v.y = 0.0f ;
			nlVoidUnitVector( &v ) ;
			n.x = 0.0f - pos->x ;
			n.y = 0.0f ;
			n.z = 0.0f - pos->z ;
			nlVoidUnitVector( &n ) ;
			a = nlInnerProduct( &v, &n ) ;
			a = _builtin_fabsf( a ) ;
			if( a < 0.8f ) {
				a = a * a * 1.5625f ;		/* over 0.8 squared: 1 at the test above */
				if( a < 0.3f ) a = 0.3f ;
				obj_put_lit_a( stg10_obj[*no], a ) ;
				obj_put( stg10_obj[*on] ) ;
			}
			else {
				nlObjPutSetVtxColorMode( 1 ) ;
				obj_put_lit( stg10_obj[*no] ) ;
			}
		}
		else {
			nlObjPutSetVtxColorMode( 1 ) ;
			obj_put_lit( stg10_obj[*no] ) ;
		}
		no ++ ;
		on ++ ;
		pos ++ ;
		i -- ;
	}
}

/* the carpet: with the camera inside the gallery its pattern is see-through, the more the further in, and the
   walls' reflection shows in it */
static void rug_put( void )
{
	Float a ;

	mtx_load_d( &stg10_mtx ) ;
	obj_put_lit( stg10_obj[OBJ_RUG_EDGE] ) ;
	obj_put( stg10_obj[OBJ_RUG_RING] ) ;
	obj_put( stg10_obj[OBJ_RUG_LINE_M] ) ;
	obj_put( stg10_obj[OBJ_RUG_LINE_L] ) ;
	obj_put( stg10_obj[OBJ_RUG_LINE_R] ) ;
	if( cam_z < 1.7f ) {
		if( cam_z < -2.3f ) a = 1.0f ;
		else a = 1.0f + ( cam_z + 2.3f ) * 0.25f ;
		obj_put_a( stg10_obj[OBJ_RUG_GREEN_L], a * 0.6f ) ;
		obj_put_a( stg10_obj[OBJ_RUG_GREEN_R], a * 0.6f ) ;
		obj_put_a( stg10_obj[OBJ_RUG_WHITE], a * 0.7f ) ;
		obj_put_a( stg10_obj[OBJ_RUG_RED], a * 0.65f ) ;
		obj_put_a( stg10_obj[OBJ_RUG_BLACK], a * 0.75f ) ;
	}
	else {
		obj_put( stg10_obj[OBJ_RUG_GREEN_L] ) ;
		obj_put( stg10_obj[OBJ_RUG_GREEN_R] ) ;
		obj_put( stg10_obj[OBJ_RUG_WHITE] ) ;
		obj_put( stg10_obj[OBJ_RUG_RED] ) ;
		obj_put( stg10_obj[OBJ_RUG_BLACK] ) ;
	}
}

/* the sight before the camera, which the storyboard turns on and off by stg_bits */
static void sight_put( void )
{
	if( conte_on ) {
		if( stg_bits ) {
			if( sight_on ) sight_on = 0 ;
			else sight_on = 1 ;
		}
	}
	else sight_on = 0 ;
	if( sight_on ) {
		fade_color_set( 0.1f, 0.1f, 0.1f ) ;
		mtx_front_set2( 0.129f ) ;
		mtx_scale_xy( 0.0043f, 0.0043f ) ;
		obj_put_lit( stg10_obj[OBJ_SIGHT] ) ;
		obj_put_a( stg10_obj[OBJ_SIGHT_CROSS], 0.5f ) ;
		cam_view_set( 0 ) ;
		mtx_load_d( &stg10_mtx ) ;
		fade_color_set( 1.0f, 1.0f, 1.0f ) ;
	}
}

/* the fog of the scene set here, thinner in three stretches of it; none elsewhere */
static void stg10_fog( void )
{
	Float *p ;
	Sint32 i, start, end ;

	fog_busy = 1 ;
	p = fog_table ;
	if( conte_on && scene_now == SCENE_OPERA ) {
		if( conte_time >= 240 && conte_time <= 285 ) fog_density = 1200.0f ;
		else if( conte_time >= 420 && conte_time <= 449 ) fog_density = 1800.0f ;
		else if( conte_time >= 510 && conte_time <= 539 ) fog_density = 2500.0f ;
		else fog_density = 1100.0f ;
		end = 103 ;
		start = 83 ;
		fog_color = 0x100000 ;
		for( i = 0 ; i < start ; i ++, p ++ ) *p = 1.0f ;
		for( i = start ; i < end ; i ++, p ++ ) *p = 1.0f - ( i - 83 ) * 0.05f ;
		for( i = end ; i < FOG_TBL_MAX ; i ++, p ++ ) *p = 0.0f ;
	}
	else {
		for( i = 0 ; i < FOG_TBL_MAX ; i ++, p ++ ) *p = 0.0f ;
	}
	fog_busy = 0 ;
}
