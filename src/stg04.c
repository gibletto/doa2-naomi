/* Stage 4: the opera house's gallery (stage 10) on fire: flames that sway, whose textures step through
   thirty frames, and sparks that rise from them. */
#include "types.h"
#include "matrix.h"
#include "sega.h"
#include "gamenow.h"
#include "modelobj.h"
#include "stg.h"
#include "screen.h"
#include "opera.h"
#include "camera.h"
#include "strip.h"

#define FRAME_MAX	30
#define FIRE_MAX	14
#define SPARK_MAX	150
#define LENS_MAX	7
#define FLAME_VTX	24
#define FLAME_MAX	3
#define BLAZE_MAX	48

/* how a flame sways: along its height, and in its size */
#define SWAY_ANG	0
#define SWAY_SCALE	1
#define SWAY_ADD	2		/* to SWAY_SCALE */
#define SWAY_WORK	3

typedef struct SPARK {
	Float	x, y, z;		/* 0x00: z of one on the lens is its turn */
	Float	width;			/* 0x0C: of its swing to the sides */
	Float	vy;				/* 0x10 */
	Float	top;			/* 0x14: where it ends */
	Sint32	ang, ang_add;	/* 0x18 */
} SPARK;

static SPARK spark[SPARK_MAX + LENS_MAX] ;
static Sint32 spark_num ;
static Sint32 tex_tmp[FRAME_MAX] ;
static Sint32 tex_adr[FRAME_MAX] ;
#define FLAME_STEP	( &fire_step[FIRE_MAX - FLAME_MAX] )
static Sint32 fire_step[FIRE_MAX] ;		/* the frame each shows; the flames' are the last */
static STG_VTX flame_vtx[FLAME_VTX] ;
static STG_VTX flame_put[FLAME_MAX][FLAME_VTX] ;
static Sint32 flame_num ;
static Uint32 sway[FLAME_MAX][SWAY_WORK] ;
static Float sway_width[FLAME_MAX] ;
static Sint32 blaze_time ;
static Sint32 **stg04_obj ;

/* the models of the stage's file that are drawn by name. The carpet is see-through: the wall, the sides, the doorway
   and the balustrade have their reflections in it built with them, upside down below the floor. */
enum {
	OBJ_CEILING = 1,
	OBJ_FIRE_TEX,				/* what holds the textures of the fires */
	OBJ_FLAME = 15,				/* the tall one that sways */
	OBJ_RUG_M = 17,				/* the carpet: its middle, the leaves on it, and its side */
	OBJ_RUG_LEAF,
	OBJ_RUG_L,
	OBJ_WALL,					/* the wall at the back */
	OBJ_SPARK = 22,
	OBJ_SIDE,					/* the gallery's side */
	OBJ_SIDE2,
	OBJ_DOORWAY,
	OBJ_BALCONY,
	OBJ_RAIL = 28				/* a length of the balustrade */
} ;

/* the fires' models */
static Sint32 fire_no[FIRE_MAX] = {
	3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, OBJ_FLAME, OBJ_FLAME, OBJ_FLAME,
} ;

/* the order of a fire's frames: as they come. It is applied twice, in stg04_init and fire_tex_step. */
static Sint8 frame_order[FRAME_MAX] = {
	0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14,
	15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29,
} ;

/* the gallery's doorways: ahead, to the left and to the right */
POST stg04_door[9] = {
	{ { 0.0f, 0.0f, -14.0f }, 0 },
	{ { -5.342f, 0.0f, -13.533f }, 1820 },
	{ { 5.342f, 0.0f, -13.533f }, -1820 },
	{ { -14.751f, 0.0f, -8.9f }, 8192 },
	{ { -17.323f, 0.0f, -4.428f }, 13653 },
	{ { -18.028f, 0.0f, 0.854f }, 16384 },
	{ { 14.751f, 0.0f, -8.9f }, -8192 },
	{ { 17.323f, 0.0f, -4.428f }, -13653 },
	{ { 18.028f, 0.0f, 0.854f }, -16384 },
} ;

/* and the balconies behind them */
POST stg04_balcony[9] = {
	{ { 0.0f, 3.8f, -17.904f }, 0 },
	{ { -6.019f, 3.8f, -17.374f }, 1820 },
	{ { 6.019f, 3.8f, -17.374f }, -1820 },
	{ { -17.331f, 3.8f, -11.478f }, 8192 },
	{ { -20.867f, 3.8f, -5.371f }, 13653 },
	{ { -21.279f, 3.8f, 0.864f }, 16384 },
	{ { 17.331f, 3.8f, -11.478f }, -8192 },
	{ { 20.867f, 3.8f, -5.371f }, -13653 },
	{ { 21.279f, 3.8f, 0.864f }, -16384 },
} ;

/* the frames of the blaze in a scene */
static Sint32 blaze_no[BLAZE_MAX] = {
	29, 29, 40, 40, 46, 46, 47, 47, 48, 48, 49, 49, 50, 50, 51, 51,
	52, 52, 30, 30, 31, 31, 32, 32, 33, 33, 34, 34, 35, 35, 36, 36,
	37, 37, 38, 38, 39, 39, 41, 41, 42, 42, 43, 43, 44, 44, 45, 45,
} ;

/* and of the one right before the lens */
static Sint32 lens_no[BLAZE_MAX] = {
	53, 53, 64, 64, 70, 70, 71, 71, 72, 72, 73, 73, 74, 74, 75, 75,
	76, 76, 54, 54, 55, 55, 56, 56, 57, 57, 58, 58, 59, 59, 60, 60,
	61, 61, 62, 62, 63, 63, 65, 65, 66, 66, 67, 67, 68, 68, 69, 69,
} ;

static void spark_init( SPARK *p, Sint32 lens ) ;
static void flame_get( Sint32 *obj, STG_VTX *v ) ;
static Sint32 vtx_get( Sint32 *p, STG_VTX *v ) ;
static void flame_set( Sint32 *obj, STG_VTX *v ) ;
static Sint32 vtx_set( Sint32 *p, STG_VTX *v ) ;
static void flame_main( Sint32 no, Sint32 slot ) ;
static Sint32 fire_tex_step( Sint32 *obj, Sint32 no ) ;
static void spark_main( Sint32 slot ) ;
static void blaze_main( void ) ;

void stg04_init( Sint32 slot )
{
	STG_STRIP *p, *s ;
	Sint32 *obj ;
	Sint32 i ;

	stg04_obj = &stg_obj[slot][0] ;
	blaze_time = 0 ;
	spark_num = SPARK_MAX ;
	for( i = 0 ; i < SPARK_MAX ; i ++ ) spark_init( &spark[i], 0 ) ;
	for( ; i < SPARK_MAX + LENS_MAX ; i ++ ) spark_init( &spark[i], 1 ) ;
	for( i = 0 ; i < FLAME_MAX ; i ++ ) {
		sway[i][SWAY_ANG] = nlRand() * 2 ;
		sway[i][SWAY_SCALE] = nlRand() * 2 ;
		sway[i][SWAY_ADD] = 64.0f + 512.0f * nlRandom() ;
		sway_width[i] = 0.1f ;
	}
	flame_get( stg04_obj[OBJ_FLAME], flame_vtx ) ;
	for( i = 0 ; i < FRAME_MAX ; i ++ ) tex_tmp[i] = 0 ;
	STG_TEX_GET( stg04_obj[OBJ_FIRE_TEX], tex_tmp ) ;
	tex_tmp[0] = tex_tmp[1] ;		/* the first frame shows the second's picture */
	for( i = 0 ; i < FRAME_MAX ; i ++ ) tex_adr[i] = tex_tmp[frame_order[i]] ;
	for( i = 0 ; i < FIRE_MAX ; i ++ ) {
		fire_step[i] = nlRand() % FRAME_MAX ;
		obj_blend_set( stg04_obj[fire_no[i]], BLEND_INV_COLOR, BLEND_DST_ALPHA ) ;
	}
	STG_LIGHT_INIT( 0.7f, 0, 0x1000, 1.0f, 1.0f, 1.0f ) ;
}

/* draw a doorway or a balcony where it stands */
#define POST_PUT( p, model ) \
	mtx_load_d( &view_mtx ) ; \
	nlTranslate( ( p ).pos.x, 1.0f + ( p ).pos.y, ( p ).pos.z ) ; \
	mtx_rot_y( ( p ).ang ) ; \
	obj_put_lit( stg04_obj[model] )

void stg04_main( Sint32 slot )
{
	Sint32 i ;
	Uint32 ang ;

	nlObjPutSetVtxColorMode( 1 ) ;
	ang = ( Uint16 )cam_ang_y ;
	stg04_obj = &stg_obj[slot][0] ;
	nlPushMatrix( NULL ) ;
	nlTranslate( 0.0f, 1.0f, 0.0f ) ;
	obj_put_lit( stg04_obj[OBJ_CEILING] ) ;
	obj_put( stg04_obj[OBJ_WALL] ) ;
	obj_put( stg04_obj[OBJ_SIDE] ) ;
	obj_put( stg04_obj[OBJ_SIDE2] ) ;
	obj_put( stg04_obj[OBJ_RUG_M] ) ;
	obj_put( stg04_obj[OBJ_RUG_LEAF] ) ;
	obj_put( stg04_obj[OBJ_RUG_L] ) ;

	/* the doorways and the balconies on the sides the camera sees */
	nlPushMatrix( NULL ) ;
	for( i = 0 ; i < 3 ; i ++ ) { POST_PUT( stg04_door[i], OBJ_DOORWAY ) ; }
	if( ang < 0x8800 || ang > 0xD800 ) {
		for( i = 3 ; i < 6 ; i ++ ) { POST_PUT( stg04_door[i], OBJ_DOORWAY ) ; }
	}
	if( ang < 0x2800 || ang > 0x7800 ) {
		for( i = 6 ; i < 9 ; i ++ ) { POST_PUT( stg04_door[i], OBJ_DOORWAY ) ; }
	}
	nlPopMatrix( 1 ) ;
	nlPushMatrix( NULL ) ;
	for( i = 0 ; i < 3 ; i ++ ) { POST_PUT( stg04_balcony[i], OBJ_BALCONY ) ; }
	if( ang < 0x8800 || ang > 0xD800 ) {
		for( i = 3 ; i < 6 ; i ++ ) { POST_PUT( stg04_balcony[i], OBJ_BALCONY ) ; }
	}
	if( ang < 0x2800 || ang > 0x7800 ) {
		for( i = 6 ; i < 9 ; i ++ ) { POST_PUT( stg04_balcony[i], OBJ_BALCONY ) ; }
	}
	nlPopMatrix( 1 ) ;

	/* the balustrade's seven lengths, side by side */
	nlPushMatrix( NULL ) ;
	obj_put_lit( stg04_obj[OBJ_RAIL] ) ;
	i = 3 ;
	while( i ) {
		nlTranslate( 4.5f, 0.0f, 0.0f ) ;
		obj_put_lit( stg04_obj[OBJ_RAIL] ) ;
		i -- ;
	}
	nlPopMatrix( 1 ) ;
	nlPushMatrix( NULL ) ;
	i = 3 ;
	while( i ) {
		nlTranslate( -4.5f, 0.0f, 0.0f ) ;
		obj_put_lit( stg04_obj[OBJ_RAIL] ) ;
		i -- ;
	}
	nlPopMatrix( 1 ) ;

	fire_step[0] = fire_tex_step( stg04_obj[fire_no[0]], fire_step[0] ) ;
	obj_put_lit( stg04_obj[fire_no[0]] ) ;
	for( i = 1 ; i < FIRE_MAX - FLAME_MAX ; i ++ ) {
		fire_step[i] = fire_tex_step( stg04_obj[fire_no[i]], fire_step[i] ) ;
		obj_put( stg04_obj[fire_no[i]] ) ;
	}

	/* the three flames, each drawn on both sides: the nearer the middle, the smaller */
	flame_main( 0, slot ) ;
	mtx_load_d( &view_mtx ) ;
	nlTranslate( 14.0f, 1.0f, 4.0f ) ;
	mtx_scale_xy( 2.0f, 2.0f ) ;
	nlSetScaleFactor( 2.0f ) ;
	obj_put_lit( stg04_obj[OBJ_FLAME] ) ;
	mtx_load_d( &view_mtx ) ;
	nlTranslate( -14.0f, 1.0f, 4.0f ) ;
	mtx_scale_xy( 2.0f, 2.0f ) ;
	nlSetScaleFactor( 2.0f ) ;
	obj_put_lit( stg04_obj[OBJ_FLAME] ) ;
	flame_main( 1, slot ) ;
	mtx_load_d( &view_mtx ) ;
	nlTranslate( 9.75f, 1.0f, 4.25f ) ;
	mtx_scale_xy( 1.5f, 1.5f ) ;
	nlSetScaleFactor( 1.5f ) ;
	obj_put_lit( stg04_obj[OBJ_FLAME] ) ;
	mtx_load_d( &view_mtx ) ;
	nlTranslate( -9.75f, 1.0f, 4.25f ) ;
	mtx_scale_xy( 1.5f, 1.5f ) ;
	nlSetScaleFactor( 1.5f ) ;
	obj_put_lit( stg04_obj[OBJ_FLAME] ) ;
	flame_main( 2, slot ) ;
	mtx_load_d( &view_mtx ) ;
	nlTranslate( 7.0f, 1.0f, 4.0f ) ;
	obj_put_lit( stg04_obj[OBJ_FLAME] ) ;
	mtx_load_d( &view_mtx ) ;
	nlTranslate( -7.0f, 1.0f, 4.0f ) ;
	obj_put_lit( stg04_obj[OBJ_FLAME] ) ;
	spark_main( slot ) ;
	nlPopMatrix( 1 ) ;
	if( conte_on ) blaze_main() ;
	stg_light_put() ;
}

/* take the flame's vertices from its model */
static void flame_get( Sint32 *obj, STG_VTX *v )
{
	Sint32 *p, *q ;
	Sint32 n, i ;

	n = 0 ;
	p = obj + OBJ_HEAD ;
	while( *p ) {
		if( *p < 0 ) p += STRIP_HEAD ;
		q = p + 1 ;
		if( *p & RUN_STRIP ) {
			i = *q ;
			p += RUN_HEAD ;
			while( i > 0 ) {
				if( vtx_get( p, &v[n] ) ) {
					p += VTX_SIZE ;
					n ++ ;
				}
				else p += VTX_REF ;
				i -- ;
			}
		}
		else if( *p & RUN_TRI ) {
			i = *q ;
			p += RUN_HEAD ;
			while( i > 0 ) {
				if( vtx_get( p, &v[n] ) ) {
					p += VTX_SIZE ;
					n ++ ;
				}
				else p += VTX_REF ;
				if( vtx_get( p, &v[n] ) ) {
					p += VTX_SIZE ;
					n ++ ;
				}
				else p += VTX_REF ;
				if( vtx_get( p, &v[n] ) ) {
					p += VTX_SIZE ;
					n ++ ;
				}
				else p += VTX_REF ;
				i -- ;
			}
		}
		else break ;
	}
	flame_num = n ;
}

/* take a vertex, if it is a whole one */
static Sint32 vtx_get( Sint32 *p, STG_VTX *v )
{
	STG_FLAG_F f ;

	if( p[0] & VTX_WHOLE ) {
		f.flag = p[0] ;
		v->x.f = f.f ;
		f.flag = p[1] ;
		v->y = f.f ;
		f.flag = p[2] ;
		v->z = f.f ;
		f.flag = p[3] ;
		v->nx = f.f ;
		f.flag = p[4] ;
		v->ny = f.f ;
		f.flag = p[5] ;
		v->nz = f.f ;
		f.flag = p[VTX_U] ;
		v->u = f.f ;
		f.flag = p[VTX_V] ;
		v->v.f = f.f ;
		return 1 ;
	}
	return 0 ;
}

/* put the flame's vertices in its model */
static void flame_set( Sint32 *obj, STG_VTX *v )
{
	Sint32 *p, *q ;
	Sint32 n, i ;

	n = 0 ;
	p = obj + OBJ_HEAD ;
	while( *p ) {
		if( *p < 0 ) p += STRIP_HEAD ;
		q = p + 1 ;
		if( *p & RUN_STRIP ) {
			i = *q ;
			p += RUN_HEAD ;
			while( i > 0 ) {
				if( vtx_set( p, &v[n] ) ) {
					p += VTX_SIZE ;
					n ++ ;
				}
				else p += VTX_REF ;
				i -- ;
			}
		}
		else if( *p & RUN_TRI ) {
			i = *q ;
			p += RUN_HEAD ;
			while( i > 0 ) {
				if( vtx_set( p, &v[n] ) ) {
					p += VTX_SIZE ;
					n ++ ;
				}
				else p += VTX_REF ;
				if( vtx_set( p, &v[n] ) ) {
					p += VTX_SIZE ;
					n ++ ;
				}
				else p += VTX_REF ;
				if( vtx_set( p, &v[n] ) ) {
					p += VTX_SIZE ;
					n ++ ;
				}
				else p += VTX_REF ;
				i -- ;
			}
		}
		else break ;
	}
}

/* put a vertex's place and normal, if it is a whole one */
static Sint32 vtx_set( Sint32 *p, STG_VTX *v )
{
	STG_FLAG_F f ;

	if( p[0] & VTX_WHOLE ) {
		f.f = v->x.f ;
		p[0] = f.flag | 1 ;
		f.f = v->y ;
		p[1] = f.flag ;
		f.f = v->z ;
		p[2] = f.flag ;
		f.f = v->nx ;
		p[3] = f.flag ;
		f.f = v->ny ;
		p[4] = f.flag ;
		f.f = v->nz ;
		p[5] = f.flag ;
		return 1 ;
	}
	return 0 ;
}

/* sway a flame and step its texture, for the ones drawn next: two and a half waves to a metre of its height,
   and its foot stands still */
static void flame_main( Sint32 no, Sint32 slot )
{
	STG_VTX *v, *o ;
	Sint32 i ;
	VECTOR scale ;
	Float r, s ;

	if( game_hold ) return ;
	v = flame_vtx ;
	o = flame_put[no] ;
	if( sway[no][SWAY_SCALE] > 0x10000 ) {
		r = nlRandom() ;
		if( r < 0.8f ) sway_width[no] = 0.1f ;
		else sway_width[no] = r * 0.25f ;
		sway[no][SWAY_SCALE] = ( Uint16 )sway[no][SWAY_SCALE] ;
		sway[no][SWAY_ADD] = 64.0f + 512.0f * nlRandom() ;
	}
	scale.x = 1.0f - sway_width[no] * nlSin( sway[no][SWAY_SCALE] ) ;
	scale.y = 1.0f - sway_width[no] * nlSin( sway[no][SWAY_SCALE] ) * 1.0f ;
	scale.z = scale.x ;
	i = flame_num ;
	while( i ) {
		s = nlSin( ( Sint32 )( sway[no][SWAY_ANG] + 2.5f * 65536.0f * v->y ) ) * 0.1f ;
		if( v->y > 0.0f ) {
			o->x.f = ( s + v->x.f * scale.x ) * scale.y ;
			o->y = v->y * scale.y ;
			o->z = v->z * scale.z ;
		}
		else {
			o->x.f = v->x.f ;
			o->y = v->y ;
			o->z = v->z ;
		}
		o->nx = v->nx ;
		o->ny = v->ny ;
		o->nz = v->nz ;
		o ++ ;
		v ++ ;
		i -- ;
	}
	sway[no][SWAY_ANG] += 0x2000 ;
	sway[no][SWAY_SCALE] += sway[no][SWAY_ADD] ;
	FLAME_STEP[no] = fire_tex_step( stg_obj[slot][OBJ_FLAME], FLAME_STEP[no] ) ;
	flame_set( stg_obj[slot][OBJ_FLAME], flame_put[no] ) ;
}

/* put the next frame's texture in a fire's strips; returns its number */
static Sint32 fire_tex_step( Sint32 *obj, Sint32 no )
{
	STG_STRIP *p, *s ;
	Sint32 n, next ;
	Sint32 adr ;

	n = -1 ;
	p = OBJ_STRIP( obj ) ;
	while( p->pcw ) {
		s = p ;
		p = s + 1 ;
		next = no + 1 ;
		n = next ;
		if( n == FRAME_MAX ) n = 0 ;
		adr = tex_adr[frame_order[n]] ;
		STG_TEX_SET( s, adr ) ;
		STG_STRIP_SKIP( p, s ) ;
	}
	return n ;
}

/* the sparks in the hall, then those before the lens */
static void spark_main( Sint32 slot )
{
	SPARK *p ;
	Sint32 i ;
	VECTOR pos ;
	Float col ;

	p = spark ;
	nlObjPutSetTrnslMode( BLEND_INV_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	i = spark_num ;
	while( i ) {
		col = 1.0f - p->y * 0.2f ;
		fade_color_set( col, col + 0.4f, col ) ;
		mtx_load_d( &view_mtx ) ;
		pos.x = p->x + p->width * fsca_cos( p->ang ) ;
		pos.y = p->y ;
		pos.z = p->z ;
		nlTranslate( pos.x, pos.y, pos.z ) ;
		mtx_rot_y( cam_ang_y ) ;
		mtx_rot_x( -cam_ang_x ) ;
		mtx_scale_xy( 1.5f, 1.5f ) ;
		nlSetScaleFactor( 1.5f ) ;
		obj_put_lit_a( stg04_obj[OBJ_SPARK], 0.0001f ) ;
		p->y += p->vy ;
		p->ang += p->ang_add ;
		if( p->y > p->top ) spark_init( p, 0 ) ;
		p ++ ;
		i -- ;
	}
	fade_color_set( 1.0f, 1.0f, 1.0f ) ;
	p = &spark[spark_num] ;
	i = LENS_MAX ;
	while( i ) {
		mtx_front_set( 0.31f ) ;
		pos.x = p->x + p->width * fsca_cos( p->ang ) ;
		pos.y = p->y ;
		pos.z = 0.0f ;
		mtx_rot_z( p->z ) ;
		nlTranslate( pos.x, pos.y, pos.z ) ;
		mtx_scale_xy( 0.00025f, 0.00025f ) ;
		obj_put_lit_a( stg04_obj[OBJ_SPARK], 0.00001f ) ;
		p->y += p->vy ;
		p->ang += p->ang_add ;
		if( p->y > p->top ) spark_init( p, 1 ) ;
		p ++ ;
		i -- ;
	}
	cam_view_set( 0 ) ;
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	fade_color_set( stg_fade.r, stg_fade.g, stg_fade.b ) ;
}

/* start a spark: in the hall, or across the lens */
static void spark_init( SPARK *p, Sint32 lens )
{
	Sint32 ang ;
	Float r ;

	if( !lens ) {
		ang = nlRand() * 2 ;
		r = 8.0f + 9.0f * nlRandom() ;
		p->x = r * nlCos( ang ) ;
		p->y = 1.0f + 1.0f * nlRandom() ;
		p->z = 24.0f + r * nlSin( ang ) ;
		p->width = nlRandom() * 1.0f ;
		p->vy = 0.02f + 0.07f * nlRandom() ;
		p->top = 1.0f + 5.0f * nlRandom() ;
		p->ang_add = nlRandom() * 768.0f ;
	}
	else {
		ang = nlRand() * 2 ;
		p->x = ( nlRandom() - 0.5f ) * 0.0014f ;
		p->y = -0.0005f ;
		p->z = nlRand() * 2 ;
		p->width = nlRandom() * 0.0001f ;
		p->vy = 0.000008f + 0.000005f * nlRandom() ;
		p->top = 0.0003f + 0.0002f * nlRandom() ;
		p->ang_add = nlRandom() * 512.0f ;
	}
	p->ang = nlRand() * 2 ;
}

/* the two blazes, which are drawn only while a scene plays */
static void blaze_main( void )
{
	if( !game_hold ) {
		blaze_time ++ ;
		if( blaze_time == BLAZE_MAX ) blaze_time = 0 ;
	}
	mtx_load_d( &view_mtx ) ;
	nlTranslate( -2.3f, 2.57f, 0.0f ) ;
	mtx_rot_y( 0x3A00 ) ;
	mtx_scale_xy( 0.33f, 0.33f ) ;
	obj_blend_set( stg04_obj[blaze_no[blaze_time]], BLEND_SRC_ALPHA, BLEND_ONE ) ;
	obj_put_lit( stg04_obj[blaze_no[blaze_time]] ) ;
	mtx_front_set( 0.151f ) ;
	nlTranslate( 0.0f, -0.0004f, 0.0f ) ;
	mtx_scale_xy( 0.000517f, 0.000517f ) ;
	obj_blend_set( stg04_obj[lens_no[blaze_time]], BLEND_SRC_ALPHA, BLEND_ONE ) ;
	obj_put_lit( stg04_obj[lens_no[blaze_time]] ) ;
	cam_view_set( 0 ) ;
}
