/* Stage 17: a lift with a window that goes up over a town at night until frame 515 of its scene: the
   town sinks by. Its doors open, a sign changes colour and 17 lights on the towers swell. */
#include "types.h"
#include "sega.h"
#include "matrix.h"
#include "gamenow.h"
#include "modelobj.h"
#include "stg.h"
#include "conte.h"
#include "camera.h"

#define LAMP_MAX	17

/* the models of the stage's file that are drawn by name */
enum {
	OBJ_DOORWAY = 0,
	OBJ_SKY,					/* the town, which sinks as the lift goes up: its sky, */
	OBJ_SIGN,					/* a sign on a roof, */
	OBJ_TOWN1,					/* its towers, */
	OBJ_TOWN2,
	OBJ_TOWN3,
	OBJ_TOWN4,
	OBJ_TOWN5,
	OBJ_TOWN6,
	OBJ_TOWN7,
	OBJ_FLOOR,					/* the lift's */
	OBJ_DOOR1,
	OBJ_DOOR2,
	OBJ_WINDOW,					/* not drawn from frame 516 on, when the lift has stopped */
	OBJ_TOWN_FLOOR,				/* the lights below, */
	OBJ_PIPE,					/* the lift's frame passing by: its pipes, and its columns (OBJ_COLUMN) */
	OBJ_ROAD1,					/* and the lights of its roads */
	OBJ_ROAD2,
	OBJ_ROAD3,
	OBJ_OUT_WALL,				/* a wall beyond the doors, in a light of its own */
	OBJ_SIDE1,					/* the lift's sides */
	OBJ_SIDE2 = 23,
	OBJ_LAMP,					/* a red light on a tower */
	OBJ_ROAD4,
	OBJ_ROAD5,
	OBJ_ROAD6,
	OBJ_ROOF,					/* the lift's */
	OBJ_ROAD7 = 31,
	OBJ_COLUMN
} ;

typedef struct LAMP {
	Uint8	cnt;		/* 0: 0 to 10 and back */
	Uint8	down;		/* 1 */
} LAMP;

LAMP lamp[LAMP_MAX] ;
Float unk_0C299C90[6] ;		/* never used */
Float town_y ;
Sint32 lamp_ang ;
Sint32 sign_ang[3] ;
VECTOR unk_vec ;				/* set, never read */

static VECTOR lamp_pos[LAMP_MAX] = {
	{   6.0f, 145.0f, -250.0f },
	{   6.0f, 140.0f, -250.0f },
	{ -60.0f, 150.0f, -212.0f },
	{ -82.0f, 150.0f, -212.0f },
	{  37.5f, 130.0f, -123.0f },
	{ -18.0f,  62.0f,  -47.0f },
	{  30.0f, 145.0f, -270.0f },
	{ -34.5f,  62.0f,  -63.0f },
	{  32.0f,  92.0f,  -66.0f },
	{  32.0f,  92.0f,  -47.0f },
	{ -75.0f, 112.0f, -160.0f },
	{ -69.0f, 110.0f, -160.0f },
	{ -34.5f,  62.0f,  -31.0f },
	{  50.0f,  92.0f,  -66.0f },
	{ -25.0f, 125.0f, -143.0f },
	{ -13.0f, 125.0f, -156.0f },
	{ -50.0f,  62.0f,  -47.0f },
} ;

/* a lamp's models, it seems: 24 is the lamp's. Nothing reads it */
static Sint32 lamp_no[13] = { 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24 } ;

static void stg17_sign( Sint32 slot ) ;
static void stg17_lamp( Sint32 slot ) ;
static void stg17_light( void ) ;

void stg17_init( Sint32 slot )
{
	LAMP *p ;

	unk_vec.x = 0.0f ;
	unk_vec.y = 0.0f ;
	unk_vec.z = -1.3f ;
	for( p = lamp ; p < &lamp[LAMP_MAX] ; p ++ ) {
		p->cnt = 0 ;
		p->down = 0 ;
	}
	town_y = 0.0f ;
	STG_LIGHT_INIT( 0.7f, 0x7200, 0x9C00, 1.0f, 1.0f, 1.0f ) ;
}

void stg17_main( Sint32 slot )
{
	Float x ;

	if( conte_time == 0 ) town_y = 0.0f ;

	nlObjPutSetGlobalAmbience( 0.7f ) ;
	fade_color_set( 0.85f, 1.0f, 1.0f ) ;
	STG_LIGHT_TURN() ;
	mtx_load_d( &view_mtx ) ;
	nlTranslate( 0.0f, 0.6f, 0.0f ) ;
	obj_put_lit( stg_obj[slot][OBJ_OUT_WALL] ) ;

	mtx_load_d( &view_mtx ) ;
	nlTranslate( 0.0f, 1.0f, 0.0f ) ;
	nlObjPutSetGlobalAmbience( stg_ambient ) ;
	fade_color_set( stg_fade.r, stg_fade.g, stg_fade.b ) ;
	STG_LIGHT_TURN() ;
	obj_put_lit( stg_obj[slot][OBJ_FLOOR] ) ;
	obj_put( stg_obj[slot][OBJ_ROOF] ) ;
	obj_put( stg_obj[slot][OBJ_SIDE1] ) ;
	obj_put( stg_obj[slot][OBJ_SIDE2] ) ;
	obj_put( stg_obj[slot][OBJ_DOORWAY] ) ;
	if( conte_time < 516 ) obj_put_lit( stg_obj[slot][OBJ_WINDOW] ) ;

	nlPushMatrix( 0 ) ;
	if( conte_time < 207 ) x = 0.0f ;
	else if( conte_time < 287 ) x = ( conte_time - 207 ) * 0.015625f ;
	else x = 1.25f ;
	nlTranslate( x, 0.0f, 1.76f ) ;
	obj_put_lit( stg_obj[slot][OBJ_DOOR1] ) ;
	nlPopMatrix( 1 ) ;

	nlPushMatrix( 0 ) ;
	if( conte_time < 207 ) x = 0.62f ;
	else if( conte_time < 277 ) x = 0.62f + ( conte_time - 207 ) * 0.009f ;
	else x = 1.25f ;
	nlTranslate( x, 0.0f, 1.68f ) ;
	obj_put_lit( stg_obj[slot][OBJ_DOOR2] ) ;
	nlPopMatrix( 1 ) ;

	nlTranslate( 0.0f, town_y, 0.0f ) ;
	obj_put_lit( stg_obj[slot][OBJ_SKY] ) ;
	obj_put( stg_obj[slot][OBJ_TOWN1] ) ;
	obj_put( stg_obj[slot][OBJ_TOWN2] ) ;
	obj_put( stg_obj[slot][OBJ_TOWN3] ) ;
	obj_put( stg_obj[slot][OBJ_TOWN4] ) ;
	obj_put( stg_obj[slot][OBJ_TOWN5] ) ;
	obj_put( stg_obj[slot][OBJ_TOWN6] ) ;
	obj_put( stg_obj[slot][OBJ_TOWN7] ) ;
	obj_put( stg_obj[slot][OBJ_ROAD7] ) ;
	obj_put( stg_obj[slot][OBJ_ROAD1] ) ;
	obj_put( stg_obj[slot][OBJ_ROAD2] ) ;
	obj_put( stg_obj[slot][OBJ_ROAD3] ) ;
	obj_put( stg_obj[slot][OBJ_TOWN_FLOOR] ) ;
	obj_put( stg_obj[slot][OBJ_ROAD4] ) ;
	obj_put( stg_obj[slot][OBJ_ROAD5] ) ;
	obj_put( stg_obj[slot][OBJ_ROAD6] ) ;
	stg17_lamp( slot ) ;
	stg17_sign( slot ) ;

	if( game_hold == 0 ) {
		if( conte_time < 515 ) town_y -= 0.2f ;
	}
	if( -103.0f > town_y ) town_y = 0.0f ;
	stg17_light() ;
}

/* the sign, in three colours that swing each at its own speed, and the lift's frame, in 14 lengths */
static void stg17_sign( Sint32 slot )
{
	VECTOR light ;
	Float col[3] ;
	Sint32 i ;

	sign_ang[0] += 0x100 ;
	sign_ang[1] += 0x800 ;
	sign_ang[2] += 0x300 ;
	col[0] = nlSin( sign_ang[0] ) * 0.45f + 0.5f ;
	col[1] = nlCos( sign_ang[1] ) * 0.25f + 0.7f ;
	col[2] = nlSin( sign_ang[2] ) * 0.05f + 0.9f ;
	fade_color_set( col[0], col[1], col[2] ) ;
	nlPushMatrix( 0 ) ;
	nlTranslate( -22.0f, 115.0f, -155.5f ) ;
	obj_put_lit( stg_obj[slot][OBJ_SIGN] ) ;
	nlPopMatrix( 1 ) ;

	fade_color_set( 1.0f, 1.0f, 1.0f ) ;
	nlObjPutSetGlobalAmbience( 0.37f ) ;
	light.x = nlSin( 0x2600 ) * nlCos( 0xA800 ) ;
	light.y = nlSin( 0xA800 ) ;
	light.z = nlCos( 0x2600 ) * nlCos( 0xA800 ) ;
	stg_light_set( &light ) ;
	nlPushMatrix( 0 ) ;
	nlTranslate( 0.0f, -4.0f - town_y * 0.5f, 0.0f ) ;
	for( i = 0 ; i < 14 ; i ++ ) {
		nlTranslate( 0.0f, 4.0f, 0.0f ) ;
		obj_put_lit( stg_obj[slot][OBJ_COLUMN] ) ;
		obj_put( stg_obj[slot][OBJ_PIPE] ) ;
	}
	nlPopMatrix( 1 ) ;
}

/* the 17 lamps, all swelling as one; what each counts, 0 to 10 and back, nothing shows */
static void stg17_lamp( Sint32 slot )
{
	MATRIX m ;
	Sint32 i ;
	Float scale ;
	VECTOR *pos ;

	lamp_ang += 0x300 ;
	nlPushMatrix( 0 ) ;
	pos = lamp_pos ;
	mtx_store( &m ) ;
	for( i = 0 ; i < LAMP_MAX ; i ++ ) {
		scale = nlSin( lamp_ang ) * 0.7f + 0.3f ;
		mtx_load( &m ) ;
		nlTranslate( pos->x, pos->y, pos->z ) ;
		nlScale( scale, scale, 1.0f ) ;
		obj_put_lit_a( stg_obj[slot][OBJ_LAMP], scale ) ;
		if( lamp[i].down == 0 ) {
			lamp[i].cnt ++ ;
			if( lamp[i].cnt == 10 ) lamp[i].down = 1 ;
		}
		else {
			lamp[i].cnt -- ;
			if( lamp[i].cnt == 0 ) lamp[i].down = 0 ;
		}
		pos ++ ;
	}
	nlPopMatrix( 1 ) ;
}

void stg17_dummy( void )
{
}

static void stg17_light( void )
{
	stg_ambient = 0.7f ;
	stg_light_ry = 0x9C00 ;
	stg_light_rx = 0x7200 ;
	stg_fade.r = 1.0f ;
	stg_fade.g = 0.9f ;
	stg_fade.b = 1.0f ;
	nlObjPutSetGlobalAmbience( stg_ambient ) ;
	fade_color_set( stg_fade.r, stg_fade.g, stg_fade.b ) ;
	STG_LIGHT_TURN() ;
}
