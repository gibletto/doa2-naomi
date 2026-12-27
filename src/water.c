/* Water, for stages 15 and 16: the rings a foot makes in it, the splash where a bone goes in or comes
   out, and the drops that fly up. How high the waist, the head, the feet and the hands have been is kept
   for a second, and the higher one comes down from, the more drops there are. */
#include "types.h"
#include "matrix.h"
#include "sega.h"
#include "gamenow.h"
#include "player.h"
#include "model.h"
#include "modelobj.h"
#include "stg.h"
#include "hitmap.h"
#include "water.h"
#include "camera.h"
#include "plwork.h"
#include "stgnow.h"


#define RING_MAX		24
#define SPLASH_MAX		8
#define DROP_MAX		128
#define HIGH_MAX		60		/* the frames a height is kept */
#define WATER_BONE_MAX	6
#define RING_BONE_MAX	2
#define RING_WAIT		16		/* frames between two of a leg's rings */
#define RING_STEP( p )	( ( p )->time >> 1 )	/* the step of its models */
#define SPLASH_RING		16		/* when a splash makes a ring */
#define DROP_FALL		( -9.8f / 60.0f / 60.0f )
#define DROP_SPEED		0.15f
#define ABOVE			0.0001f	/* a ring lies this much over the water */

typedef struct RING {
	VECTOR	pos;			/* 0x00 */
	Sint16	time;			/* 0x0C */
	Sint16	on;				/* 0x0E */
	Sint32	no;				/* 0x10: where it is in the list */
	Float	scale;			/* 0x14 */
} RING;

typedef struct RING_WORK {
	RING	ring[RING_MAX];		/* 0x000 */
	RING	*list[RING_MAX];	/* 0x240: the ones in use */
	Sint32	last;				/* 0x2A0: the list's last, -1 for none */
} RING_WORK;

typedef struct SPLASH {
	VECTOR	pos;			/* 0x00 */
	Sint32	no;				/* 0x0C */
	Sint16	on;				/* 0x10 */
	Sint16	time;			/* 0x12 */
	Float	unk_14;			/* 0x14: set, not read */
	Float	alpha;			/* 0x18 */
	Float	size;			/* 0x1C */
	Float	scale;			/* 0x20 */
} SPLASH;

typedef struct SPLASH_WORK {
	SPLASH	splash[SPLASH_MAX];	/* 0x000 */
	SPLASH	*list[SPLASH_MAX];	/* 0x120 */
	Sint32	last;				/* 0x140 */
} SPLASH_WORK;

typedef struct DROP {
	VECTOR	pos;			/* 0x00 */
	VECTOR	v;				/* 0x0C */
	Sint32	no;				/* 0x18 */
	Sint16	on;				/* 0x1C */
	Sint16	kind;			/* 0x1E */
} DROP;

typedef struct DROP_WORK {
	DROP	drop[DROP_MAX];		/* 0x0000 */
	DROP	*list[DROP_MAX];	/* 0x1000 */
	Sint32	last;				/* 0x1200 */
} DROP_WORK;

/* how high a bone was in each of the last frames, written round and round */
typedef struct HIGH {
	Float	y[HIGH_MAX];	/* 0x00 */
	Sint32	from;			/* 0xF0: the oldest, */
	Sint32	to;				/* 0xF4: and where the next goes */
} HIGH;

typedef struct SPLASH_STEP {
	Sint32	obj;
	Float	alpha;
} SPLASH_STEP;

static RING_WORK ring_work ;
static SPLASH_WORK splash_work ;
static DROP_WORK drop_work ;
static Float ( *water_y )( Float x, Float z ) ;		/* how high the water is */
static Sint32 water_ring ;							/* what falls in it makes rings */
static Sint32 ( *water_ck )( Float x, Float z ) ;	/* whether a ring may be there */
static Sint32 ring_wait[PL_MAX][RING_BONE_MAX] ;	/* frames until the bone may make another */
#pragma aligndata8( drop_mtx )
static MATRIX drop_mtx ;
static HIGH high[PL_MAX * WATER_BONE_MAX] ;

static Sint8 water_bone[WATER_BONE_MAX] = { BONE_WAIST, BONE_HEAD, BONE_FOOT, BONE_FOOT2, BONE_HAND, BONE_HAND2 } ;

/* the models of a ring's steps */
static Sint32 ring_no[] = {
	0x02, 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12, 0x13, 0x14, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C,
} ;
static Sint16 ring_bone[RING_BONE_MAX] = { BONE_FOOT, BONE_FOOT2 } ;

/* a splash's models, and which it shows in each frame */
static Sint16 splash_no[] = {
	0x15, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D,
} ;
static SPLASH_STEP splash_step[] = {
	0x15, 1.0f,		0x15, 1.0f,		0x1E, 1.0f,		0x1F, 1.0f,
	0x1F, 1.0f,		0x20, 1.0f,		0x21, 1.0f,		0x21, 1.0f,
	0x22, 1.0f,		0x23, 1.0f,		0x23, 1.0f,		0x24, 1.0f,
	0x25, 1.0f,		0x25, 1.0f,		0x16, 1.0f,		0x17, 1.0f,
	0x17, 1.0f,		0x18, 1.0f,		0x18, 1.0f,		0x19, 1.0f,
	0x19, 1.0f,		0x1A, 1.0f,		0x1A, 1.0f,		0x1A, 1.0f,
	0x1B, 0.95f,	0x1B, 0.9f,		0x1B, 0.85f,	0x1B, 0.8f,
	0x1C, 0.75f,	0x1C, 0.7f,		0x1C, 0.65f,	0x1C, 0.6f,
	0x1D, 0.5f,		0x1D, 0.4f,		0x1D, 0.2f,		0x1D, 0.1f,
} ;

static RING *ring_get( RING_WORK *w ) ;
static Sint32 ring_free( RING *p, RING_WORK *w ) ;
static Sint32 ring_set( VECTOR *pos, Float scale ) ;
static Sint32 water_ck_all( Float x, Float z ) ;
static SPLASH *splash_get( SPLASH_WORK *w ) ;
static Sint32 splash_free( SPLASH *p, SPLASH_WORK *w ) ;
static Sint32 splash_set( VECTOR *pos, Float scale ) ;
static DROP *drop_get( DROP_WORK *w ) ;
static Sint32 drop_free( DROP *p, DROP_WORK *w ) ;
static Sint32 drop_set( VECTOR *pos, VECTOR *v, Float speed ) ;
static Sint32 high_put( Uint32 no, Float y ) ;
static Float high_get( Uint32 no, Sint32 num ) ;
static Float water_y_0( Float x, Float z ) ;

/* cuts a vector to the length max */
#define VEC_LIMIT( v, max ) \
	len = nlScalor( &( v ) ) ; \
	if( len > ( max ) ) { \
		len = ( max ) / len ; \
		( v ).x *= len ; \
		( v ).y *= len ; \
		( v ).z *= len ; \
	}

#pragma inline( ring_reset )
static void ring_reset( void )
{
	RING *p ;
	Sint32 i ;

	ring_work.last = -1 ;
	p = ring_work.ring ;
	for( i = RING_MAX ; i > 0 ; i --, p ++ ) p->on = 0 ;
	for( i = RING_BONE_MAX - 1 ; i >= 0 ; i -- ) ring_wait[0][i] = ring_wait[1][i] = 0 ;
}

Sint32 ring_init( void )
{
	ring_reset() ;
	water_y = water_y_0 ;
	water_ring = 1 ;
	water_ck = water_ck_all ;
	return 1 ;
}

Sint32 ring_clear( void )
{
	ring_reset() ;
	return 1 ;
}

/* a free ring, put on the list */
static RING *ring_get( RING_WORK *w )
{
	RING *p ;
	Sint32 i ;

	for( p = w->ring, i = RING_MAX ; i > 0 ; i --, p ++ ) {
		if( !p->on ) break ;
	}
	if( i > 0 ) {
		w->last ++ ;
		w->list[w->last] = p ;
		p->no = w->last ;
		p->on = 1 ;
	}
	else p = NULL ;
	return p ;
}

/* free a ring; the list's last takes its place */
static Sint32 ring_free( RING *p, RING_WORK *w )
{
	Sint32 ret, ok ;

	ret = 0 ;
	ok = 0 ;
	if( p ) {
		ok = p->no >= 0 ;
		ok = ok && p->no < RING_MAX ;
		ok = ok && w->last >= 0 ;
		ok = ok && w->last < RING_MAX ;
	}
	if( ok ) {
		p->on = 0 ;
		w->list[w->last]->no = p->no ;
		w->list[p->no] = w->list[w->last] ;
		ret = 1 ;
		w->last -- ;
	}
	return ret ;
}

static Sint32 ring_set( VECTOR *pos, Float scale )
{
	RING *p ;

	if( !( *water_ck )( pos->x, pos->z ) ) return 0 ;
	p = ring_get( &ring_work ) ;
	if( p == NULL ) return 0 ;
	p->pos.x = pos->x ;
	p->pos.y = pos->y ;
	p->pos.z = pos->z ;
	p->scale = scale ;
	p->time = 0 ;
	return 1 ;
}

Sint32 ring_move( void )
{
	RING_WORK *w ;
	RING **q ;
	RING *p ;
	Sint32 i ;

	w = &ring_work ;
	for( q = w->list, i = w->last ; i >= 0 ; i --, q ++ ) {
		p = *q ;
		p->time ++ ;
		if( RING_STEP( p ) >= TBL_MAX( ring_no ) ) ring_free( p, w ) ;
	}
	return 1 ;
}

Sint32 ring_draw( void )
{
	RING_WORK *w ;
	RING **q ;
	RING *p ;
	Float scale ;
	Sint32 i ;

	if( game_state == GS_SELECT ) return ;
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	w = &ring_work ;
	for( q = w->list, i = w->last ; i >= 0 ; i --, q ++ ) {
		p = *q ;
		mtx_load_d( &view_mtx ) ;
		nlTranslate( p->pos.x, p->pos.y, p->pos.z ) ;
		scale = p->scale * 2.0f ;
		nlScale( scale, 1.0f, scale ) ;
		scale_set( scale ) ;
		obj_put_lit( efc_obj[ring_no[RING_STEP( p )]] ) ;
	}
	if( w->last >= 0 ) ;		/* tested for nothing, as in puff_draw */
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	return 1 ;
}

/* makes the rings round the players' legs, while they move in the water */
Sint32 ring_pl_set( void )
{
	VECTOR pos ;
	VECTOR *now, *old ;
	Sint16 *bone ;
	Sint32 *wait ;
	Sint32 pl, i, kind ;
	Float y, len ;

	for( pl = 0 ; pl < PL_MAX ; pl ++ ) {
		bone = ring_bone ;
		if( !pl_info[pl].disp ) continue ;
		for( i = RING_BONE_MAX ; i > 0 ; i --, bone ++ ) {
			now = &bone_move[pl][*bone][0] ;
			old = &bone_move[pl][*bone][1] ;
			wait = &ring_wait[pl][i - 1] ;
			y = ( *water_y )( now->x, now->z ) ;
			if( y > now->y ) {
				pos.x = now->x ;
				pos.y = now->y ;
				pos.z = now->z ;
				kind = stg_floor_kind( &pos ) ;
				if( *wait <= 0 && WATER_KIND_CK( kind ) ) {
					len = nlLength( now, old ) ;
					if( len > 0.005f ) {
						pos.x = now->x ;
						pos.z = now->z ;
						pos.y = y + ABOVE ;
						ring_set( &pos, 0.75f ) ;
						*wait = RING_WAIT ;
					}
				}
			}
			if( *wait > 0 ) ( *wait ) -- ;
		}
	}
	return 1 ;
}

/* a ring may be anywhere: what water_ck is until a stage sets its own */
static Sint32 water_ck_all( Float x, Float z )
{
	return 1 ;
}

#pragma inline( splash_reset )
static void splash_reset( void )
{
	SPLASH *p ;
	Sint32 i ;

	splash_work.last = -1 ;
	p = splash_work.splash ;
	for( i = SPLASH_MAX ; i > 0 ; i --, p ++ ) {
		p->on = 0 ;
		p->scale = 1.0f ;
	}
}

Sint32 splash_init( void )
{
	Sint16 *no ;
	Sint32 i ;

	splash_reset() ;
	water_y = water_y_0 ;
	water_ring = 1 ;
	no = splash_no ;
	i = TBL_MAX( splash_no ) ;
	do {
		obj_shadow_set( efc_obj[*no], 0 ) ;
		no ++ ;
		i -- ;
	} while( i > 0 ) ;
	return 1 ;
}

Sint32 splash_clear( void )
{
	splash_reset() ;
	return 1 ;
}

static SPLASH *splash_get( SPLASH_WORK *w )
{
	SPLASH *p ;
	Sint32 i ;

	for( p = w->splash, i = SPLASH_MAX ; i > 0 ; i --, p ++ ) {
		if( !p->on ) break ;
	}
	if( i > 0 ) {
		w->last ++ ;
		w->list[w->last] = p ;
		p->no = w->last ;
		p->on = 1 ;
	}
	else p = NULL ;
	return p ;
}

static Sint32 splash_free( SPLASH *p, SPLASH_WORK *w )
{
	Sint32 ret, ok ;

	ret = 0 ;
	ok = 0 ;
	if( p ) {
		ok = p->no >= 0 ;
		ok = ok && p->no < SPLASH_MAX ;
		ok = ok && w->last >= 0 ;
		ok = ok && w->last < SPLASH_MAX ;
	}
	if( ok ) {
		p->on = 0 ;
		w->list[w->last]->no = p->no ;
		w->list[p->no] = w->list[w->last] ;
		ret = 1 ;
		w->last -- ;
	}
	return ret ;
}

static Sint32 splash_set( VECTOR *pos, Float scale )
{
	SPLASH *p ;

	p = splash_get( &splash_work ) ;
	if( p == NULL ) return 0 ;
	p->pos.x = pos->x ;
	p->pos.y = pos->y ;
	p->pos.z = pos->z ;
	p->time = 0 ;
	p->unk_14 = 1.0f ;
	p->size = nlRandom() + 1.5f ;
	p->size *= 1.125f ;
	p->scale = scale ;
	p->alpha = nlRandom() * 0.25f + 0.75f ;
	return 1 ;
}

Sint32 splash_move( void )
{
	VECTOR pos ;
	SPLASH_WORK *w ;
	SPLASH **q ;
	SPLASH *p ;
	Sint32 i ;

	w = &splash_work ;
	for( q = w->list, i = w->last ; i >= 0 ; i --, q ++ ) {
		p = *q ;
		p->time ++ ;
		if( p->time == SPLASH_RING ) {
			pos.x = p->pos.x ;
			pos.y = p->pos.y + ABOVE ;
			pos.z = p->pos.z ;
			if( water_ring ) ring_set( &pos, p->scale * 1.0f ) ;
		}
		if( p->time >= ( Sint32 )TBL_MAX( splash_step ) ) splash_free( p, w ) ;
	}
	return 1 ;
}

/* draws the splashes, turned to the camera and each brought 0.5 nearer to it */
Sint32 splash_draw( void )
{
	SPLASH_WORK *w ;
	SPLASH **q ;
	SPLASH *p ;
	VECTOR d ;
	Float scale, alpha ;
	Sint32 i, no ;

	if( game_state == GS_SELECT ) return ;
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	w = &splash_work ;
	for( q = w->list, i = w->last ; i >= 0 ; i --, q ++ ) {
		p = *q ;
		mtx_load_d( &view_mtx ) ;
		nlTranslate( p->pos.x, p->pos.y, p->pos.z ) ;
		d.x = cam_x - p->pos.x ;
		d.y = cam_y - p->pos.y ;
		d.z = cam_z - p->pos.z ;
		vec_set_length( &d, 0.5f ) ;
		nlTranslate( d.x, d.y, d.z ) ;
		mtx_rot_y( cam_ang_y ) ;
		mtx_rot_x( -cam_ang_x ) ;
		scale = p->size * p->scale ;
		nlScale( scale, scale * 0.75f, scale ) ;
		mtx_move_y( -0.2f ) ;
		scale_set( scale ) ;
		no = splash_step[p->time].obj ;
		alpha = splash_step[p->time].alpha ;
		alpha *= p->alpha ;
		nlScale( 0.66f, 0.66f, 0.66f ) ;
		nlObjPutTrnsl( efc_obj[no], alpha ) ;
	}
	if( w->last >= 0 ) ;		/* tested for nothing, as in puff_draw */
	return 1 ;
}

#pragma inline( drop_reset )
static void drop_reset( void )
{
	DROP *p ;
	Sint32 i ;

	drop_work.last = -1 ;
	p = drop_work.drop ;
	for( i = DROP_MAX ; i > 0 ; i --, p ++ ) p->on = 0 ;
}

Sint32 drop_init( void )
{
	drop_reset() ;
	water_y = water_y_0 ;
	water_ring = 1 ;
	return 1 ;
}

Sint32 drop_clear( void )
{
	drop_reset() ;
	return 1 ;
}

static DROP *drop_get( DROP_WORK *w )
{
	DROP *p ;
	Sint32 i ;

	for( p = w->drop, i = DROP_MAX ; i > 0 ; i --, p ++ ) {
		if( !p->on ) break ;
	}
	if( i > 0 ) {
		w->last ++ ;
		w->list[w->last] = p ;
		p->no = w->last ;
		p->on = 1 ;
	}
	else p = NULL ;
	return p ;
}

static Sint32 drop_free( DROP *p, DROP_WORK *w )
{
	Sint32 ret, ok ;

	ret = 0 ;
	ok = 0 ;
	if( p ) {
		ok = p->no >= 0 ;
		ok = ok && p->no < DROP_MAX ;
		ok = ok && w->last >= 0 ;
		ok = ok && w->last < DROP_MAX ;
	}
	if( ok ) {
		p->on = 0 ;
		w->list[w->last]->no = p->no ;
		w->list[p->no] = w->list[w->last] ;
		ret = 1 ;
		w->last -- ;
	}
	return ret ;
}

/* a drop from pos, moving by v and, any way at random, by 0.4 to 1.4 times speed of v's length */
static Sint32 drop_set( VECTOR *pos, VECTOR *v, Float speed )
{
	DROP *p ;
	register Float size ;
	Sint32 rx, ry, r ;

	p = drop_get( &drop_work ) ;
	if( p == NULL ) return 0 ;
	size = nlScalor( v ) ;
	size = speed * size ;
	size *= nlRandom() + 0.4f ;
	p->pos.x = pos->x ;
	p->pos.y = pos->y ;
	p->pos.z = pos->z ;
	p->v.x = v->x ;
	p->v.y = v->y ;
	p->v.z = v->z ;
	r = nlRand() ;
	rx = r * 2 ;
	ry = nlRand() * 2 ;
	p->v.x += size * fsca_cos( rx ) * fsca_sin( ry ) ;
	p->v.y += size * fsca_sin( rx ) ;
	p->v.z += size * fsca_cos( rx ) * fsca_cos( ry ) ;
	p->kind = r & 1 ;
	return 1 ;
}

/* moves the drops a frame: one that falls through the water makes a small ring and is gone */
Sint32 drop_move( void )
{
	VECTOR pos ;
	DROP_WORK *w ;
	DROP **q ;
	DROP *p ;
	Float y, len ;
	Sint32 i, kind ;

	w = &drop_work ;
	for( q = w->list, i = w->last ; i >= 0 ; i --, q ++ ) {
		p = *q ;
		p->pos.x += p->v.x ;
		p->pos.y += p->v.y ;
		p->pos.z += p->v.z ;
		if( p->pos.y < -1.0f ) drop_free( p, w ) ;
		y = ( *water_y )( p->pos.x, p->pos.z ) ;
		if( y > p->pos.y && p->pos.y - p->v.y > y ) {
			pos.x = p->pos.x ;
			pos.z = p->pos.z ;
			pos.y = y + ABOVE ;
			kind = floor_kind( pos.x, pos.z ) ;
			if( water_ring && WATER_KIND_CK( kind ) ) ring_set( &pos, 0.2f ) ;
			drop_free( p, w ) ;
		}
		p->v.y += DROP_FALL ;
		VEC_LIMIT( p->v, DROP_SPEED )
	}
	return 1 ;
}

Sint32 drop_draw( void )
{
	DROP_WORK *w ;
	DROP **q ;
	DROP *p ;
	Sint32 *obj, *obj2 ;
	Sint32 i ;

	if( game_state == GS_SELECT ) return ;
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	nlUnitMatrix() ;
	mtx_rot_y( cam_ang_y ) ;
	mtx_rot_x( -cam_ang_x ) ;
	mtx_store_d( &drop_mtx ) ;
	obj = efc_obj[0] ;
	obj2 = efc_obj[1] ;
	w = &drop_work ;
	for( q = w->list, i = w->last ; i >= 0 ; i --, q ++ ) {
		p = *q ;
		mtx_load_d( &drop_mtx ) ;
		nlSetTranslate( &p->pos ) ;
		nlMultiMatrixRevOrder8( &view_mtx ) ;
		obj_put_lit( p->kind & 1 ? obj : obj2 ) ;
	}
	if( w->last >= 0 ) stg_burst = STG_BURST_DROPS ;		/* in a fight the faces and hands aren't reshaped meanwhile */
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	return 1 ;
}

#pragma inline( high_reset )
static Sint32 high_reset( Uint32 no )
{
	HIGH *h ;
	Sint32 i ;

	if( no >= PL_MAX * WATER_BONE_MAX ) return 0 ;
	h = &high[no] ;
	for( i = 0 ; i < HIGH_MAX ; i ++ ) h->y[i] = 0.0f ;
	h->from = 0 ;
	h->to = 0 ;
	return 1 ;
}

#pragma inline( water_bone_clear, water_bone_high )
Sint32 water_bone_clear( Sint32 pl, Sint32 bone ) ;
Float water_bone_high( Sint32 pl, Sint32 bone ) ;

/* makes a splash where the players' hands, feet and bodies come out of the water, and one with drops where they go
   in from high enough; the largest for a waist or head when no bone was in it before */
Sint32 water_pl_set( void )
{
	VECTOR pos, v ;
	Sint32 wet[PL_MAX] ;
	VECTOR *now, *old ;
	Sint8 *bone ;
	Sint32 pl, i, kind, num ;
	Float y, up, len ;

	for( pl = 0 ; pl < PL_MAX ; pl ++ ) {
		wet[pl] = 0 ;
		for( bone = water_bone, i = WATER_BONE_MAX ; i > 0 ; i --, bone ++ ) {
			old = &bone_move[pl][*bone][1] ;
			y = ( *water_y )( old->x, old->z ) ;
			if( y > old->y ) {
				wet[pl] = 1 ;
				break ;
			}
		}
	}
	for( pl = 0 ; pl < PL_MAX ; pl ++ ) {
		if( !pl_info[pl].disp ) continue ;
		for( bone = water_bone, i = WATER_BONE_MAX ; i > 0 ; i --, bone ++ ) {
			now = &bone_move[pl][*bone][0] ;
			old = now + 1 ;
			y = ( *water_y )( now->x, now->z ) ;
			kind = stg_floor_kind( old ) ;
			if( WATER_KIND_CK( kind ) && now->y > y && old->y <= y ) {
				pos.x = now->x ;
				pos.z = now->z ;
				pos.y = y ;
				splash_set( &pos, 0.3f ) ;
			}
			kind = stg_floor_kind( now ) ;
			if( WATER_KIND_CK( kind ) && y > now->y && old->y > y ) {
				up = water_bone_high( pl, *bone ) ;
				up = up - y + 1.0f ;
				pos.x = now->x ;
				pos.z = now->z ;
				pos.y = y ;
				if( up > 1.2f ) {
					v.x = now->x - old->x ;
					v.z = now->z - old->z ;
					v.y = 0.0f ;
					VEC_LIMIT( v, 0.075f )
					v.y = 0.1f ;		/* the next line replaces it */
					v.y = 0.05f + up * 0.00625f ;
					num = up * 4.0f + 32.0f ;
					water_bone_clear( pl, *bone ) ;
					VEC_LIMIT( v, DROP_SPEED )
					for( kind = 0 ; kind < num ; kind ++ ) {
						if( !drop_set( &pos, &v, 0.5f ) ) break ;
					}
					pos.y += 0.00001f ;
					if( ( *bone == BONE_WAIST || *bone == BONE_HEAD ) && !wet[pl] ) {
						if( up > 4.0f ) splash_set( &pos, 0.85f ) ;
						else splash_set( &pos, 0.8f ) ;
						continue ;
					}
					splash_set( &pos, 0.5f ) ;
				}
			}
		}
	}
	return 1 ;
}

/* keeps a bone's height for this frame */
static Sint32 high_put( Uint32 no, Float y )
{
	HIGH *h ;

	if( no >= PL_MAX * WATER_BONE_MAX ) return 0 ;
	h = &high[no] ;
	h->y[h->to] = y ;
	h->to ++ ;
	if( h->to >= HIGH_MAX ) h->to = 0 ;
	if( h->from == h->to ) h->from ++ ;
	if( h->from >= HIGH_MAX ) h->from = 0 ;
	return 1 ;
}

/* the greatest height of a bone in its last num frames */
static Float high_get( Uint32 no, Sint32 num )
{
	HIGH *h ;
	Sint32 i, k ;
	Float y ;

	if( no >= PL_MAX * WATER_BONE_MAX ) return 0.0f ;
	h = &high[no] ;
	y = 0.0f ;
	i = h->to ;
	for( k = 0 ; k < num ; k ++ ) {
		if( i == h->from ) break ;
		y = y > h->y[i] ? y : h->y[i] ;
		i -- ;
		if( i < 0 ) i = HIGH_MAX - 1 ;
	}
	return y ;
}

Sint32 water_high_clear( Sint32 pl )
{
	Uint32 no ;
	Sint32 i ;

	no = pl * WATER_BONE_MAX ;
	for( i = 0 ; i < TBL_MAX( water_bone ) ; i ++ ) high_reset( no + i ) ;
	return 1 ;
}

Sint32 water_bone_clear( Sint32 pl, Sint32 bone )
{
	Sint32 i, no ;

	no = pl * WATER_BONE_MAX ;
	for( i = 0 ; i < TBL_MAX( water_bone ) ; i ++ ) {
		if( bone == water_bone[i] ) high_reset( no + i ) ;
	}
	return 1 ;
}

Sint32 water_high_set( Sint32 pl )
{
	Uint32 no ;
	Sint32 i ;

	no = pl * WATER_BONE_MAX ;
	for( i = 0 ; i < TBL_MAX( water_bone ) ; i ++ ) high_put( no + i, bone_move[pl][water_bone[i]][0].y ) ;
	return 1 ;
}

Float water_bone_high( Sint32 pl, Sint32 bone )
{
	Sint32 no, i ;
	Float y ;

	no = pl * WATER_BONE_MAX ;
	y = 0.0f ;
	for( i = 0 ; i < TBL_MAX( water_bone ) ; i ++ ) {
		if( bone == water_bone[i] ) {
			y = high_get( no + i, HIGH_MAX ) ;
			break ;
		}
	}
	return y ;
}

Sint32 water_y_set( Float ( *func )( Float x, Float z ) )
{
	water_y = func ;
	return 1 ;
}

static Float water_y_0( Float x, Float z )
{
	return 1.0f ;
}

Sint32 water_ring_set( Sint32 on )
{
	water_ring = on ;
	return 1 ;
}

Sint32 water_ck_set( Sint32 ( *func )( Float x, Float z ) )
{
	water_ck = func ;
	return 1 ;
}
