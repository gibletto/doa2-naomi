/* The models over a character's joints: each vertex is worked out between the two bones it joins, so
   the skin bends with them. */

#include "types.h"
#include "player.h"
#include "sega.h"
#include "matrix.h"
#include "modelobj.h"
#include "pldraw.h"
#include "camera.h"
#include "light.h"

#define CTL_MAX		4			/* the vectors of a ring's frame: its three axes and its place */
#define WEIGHT_MAX	16

#define UNIT_MTX	{ 1.0f, 0.0f, 0.0f, 0.0f,  0.0f, 1.0f, 0.0f, 0.0f,  0.0f, 0.0f, 1.0f, 0.0f,  0.0f, 0.0f, 0.0f, 1.0f }

/* a joint model of a character's file; the pointers count from the file's start */
typedef struct ENV_LIST {
	Uint32	vtx;		/* 0 */
	Sint8	bone;		/* 4: the two it joins */
	Sint8	bone2;		/* 5 */
	Sint8	obj;		/* 6 */
	Uint8	unk_07;
} ENV_LIST;

/* what is in a joint model's stream */
typedef union ENV_DATA {
	Sint32	n;
	Float	f;
} ENV_DATA;

ENV_PART env_part[CHR_SLOT_MAX][ENV_MAX] ;

#pragma aligndata8( ring_mtx, ctl_mtx )
static MATRIX ring_mtx = UNIT_MTX ;			/* the frame a ring of vertices is in */
static MATRIX ctl_mtx[CTL_MAX] = {				/* each of those at the joint's one end, its other and its middle */
	UNIT_MTX,
	UNIT_MTX,
	UNIT_MTX,
	UNIT_MTX,
} ;
static Float ctl_wt[WEIGHT_MAX][3] = {		/* how much of the three, by sixteenths along the joint */
	{ 1.0f, -0.0f, 0.0f },
	{ 0.8203125f, -0.0546875f, 0.234375f },
	{ 0.65625f, -0.09375f, 0.4375f },
	{ 0.5078125f, -0.1171875f, 0.609375f },
	{ 0.375f, -0.125f, 0.75f },
	{ 0.2578125f, -0.1171875f, 0.859375f },
	{ 0.15625f, -0.09375f, 0.9375f },
	{ 0.0703125f, -0.0546875f, 0.984375f },
	{ -0.0f, 0.0f, 1.0f },
	{ -0.0546875f, 0.0703125f, 0.984375f },
	{ -0.09375f, 0.15625f, 0.9375f },
	{ -0.1171875f, 0.2578125f, 0.859375f },
	{ -0.125f, 0.375f, 0.75f },
	{ -0.1171875f, 0.5078125f, 0.609375f },
	{ -0.09375f, 0.65625f, 0.4375f },
	{ -0.0546875f, 0.8203125f, 0.234375f },
} ;
static Uint32 *env_list_adr[CHR_SLOT_MAX] = {	/* where each slot's file is */
	( Uint32 * )0x0D8D0000,
	( Uint32 * )0x0D9B0000,
	( Uint32 * )0x0DA90000,
	( Uint32 * )0x0DB70000,
} ;

/* a slot's joint models: from tbl, or from its file */
void env_part_set( Sint32 slot, Uint32 *tbl )
{
	Sint32 **obj = chr_obj[slot] ;
	ENV_PART *part = env_part[slot] ;
	Uint32 base ;
	ENV_LIST *l ;
	Sint32 i ;

	if( tbl == NULL ) {
		tbl = env_list_adr[slot] ;
		base = ( Uint32 )tbl ;
	}
	else base = 0 ;
	for( i = 0 ; i < ENV_MAX ; i ++, part ++ ) {
		l = ( ENV_LIST * )*tbl ++ ;
		if( l == NULL ) break ;
		l = ( ENV_LIST * )( ( Uint32 )l + base ) ;
		part->bone = l->bone ;
		part->bone2 = l->bone2 ;
		part->data = ( void * )( l->vtx + base ) ;
		part->obj = obj[l->obj] ;
	}
	part->obj = NULL ;
}

void env_part_clear( Sint32 slot )
{
	ENV_PART *part ;
	Sint32 i ;

	part = env_part[slot] ;
	for( i = 0 ; i < ENV_MAX ; i ++ ) {
		part->obj = NULL ;
		part ++ ;
	}
}

#define VEC_DOT( a, b )			( ( a ).x * ( b ).x + ( a ).y * ( b ).y + ( a ).z * ( b ).z )
/* take what goes along b out of a */
#define VEC_SQUARE( a, b ) \
{ \
	d = VEC_DOT( a, b ) ; \
	( a ).x -= ( b ).x * d ; \
	( a ).y -= ( b ).y * d ; \
	( a ).z -= ( b ).z * d ; \
}

/* work a slot's joint models out, and draw them */
void env_part_put( Sint32 slot, MATRIX *mtx )
{
	ENV_PART *p ;
	ENV_DATA *data, *v, *to ;
	MATRIX *m ;
	Float *wt ;
	Sint32 n, i, scaled ;
	Float len, d ;

	len = mtx->m[1][0] * mtx->m[1][0] + mtx->m[2][0] * mtx->m[2][0] + mtx->m[0][0] * mtx->m[0][0] ;
	if( !( len > 0.999f && len < 1.001f ) ) scaled = 1 ;
	else scaled = 0 ;
	if( len > 0.001f ) {
		for( p = env_part[slot] ; p->obj ; p ++ ) {
			data = p->data ;
			mtx_load_d( &mtx[p->bone] ) ;
			if( scaled ) nlInvertMatrix( NULL ) ;
			else nlQuickInvertMatrix() ;
			mtx_mul_d( &mtx[p->bone2] ) ;
			m = &ctl_mtx[0] ;
			for( i = CTL_MAX - 1 ; i ; i -- ) {
				m->axis.x.x = data ++->f ;
				m->axis.x.y = data ++->f ;
				m->axis.x.z = data ++->f ;
				nlCalcVector( ( VECTOR * )data, &m->vec.y ) ;
				data += 3 ;
				m->axis.z.x = m->axis.x.x + m->axis.y.x ;
				m->axis.z.y = m->axis.x.y + m->axis.y.y ;
				m->axis.z.z = m->axis.x.z + m->axis.y.z ;
				nlVoidUnitVector( &m->vec.z ) ;
				m ++ ;
			}
			m->axis.x.x = data ++->f ;
			m->axis.x.y = data ++->f ;
			m->axis.x.z = data ++->f ;
			vec_calc( ( VECTOR * )data, &m->vec.y ) ;
			data += 3 ;
			vec_calc( ( VECTOR * )data, &m->vec.z ) ;
			data += 3 ;
			m->axis.z.x = ( m->axis.z.x + data ++->f ) * 0.5f ;
			m->axis.z.y = ( m->axis.z.y + data ++->f ) * 0.5f ;
			m->axis.z.z = ( m->axis.z.z + data ++->f ) * 0.5f ;
			for( ; ; ) {
				n = data ++->n ;
				if( n == 0 ) break ;
				if( n < WEIGHT_MAX ) {
					wt = ctl_wt[n] ;
					m = &ctl_mtx[0] ;
					v = ( ENV_DATA * )ring_mtx.m[0] ;
					mtx_load_calc( m, wt, ( VECTOR * )v ) ;
					m ++ ;
					v += 4 ;
					mtx_load_calc( m, wt, ( VECTOR * )v ) ;
					m ++ ;
					v += 4 ;
					mtx_load_calc( m, wt, ( VECTOR * )v ) ;
					m ++ ;
					v += 4 ;
					mtx_load_calc( m, wt, ( VECTOR * )v ) ;
					nlVoidUnitVector( &ring_mtx.vec.z ) ;
					VEC_SQUARE( ring_mtx.axis.y, ring_mtx.axis.z ) ;
					nlVoidUnitVector( &ring_mtx.vec.y ) ;
					VEC_SQUARE( ring_mtx.axis.x, ring_mtx.axis.z ) ;
					VEC_SQUARE( ring_mtx.axis.x, ring_mtx.axis.y ) ;
					nlVoidUnitVector( &ring_mtx.vec.x ) ;
					mtx_load_d( &ring_mtx ) ;
				}
				for( ; ; ) {
					n = data ++->n ;
					if( n == 0 ) break ;
					if( !( n & 1 ) ) {
						v = ( ENV_DATA * )( ( Uint32 )p->obj + n ) ;
						vec_calc( ( VECTOR * )data, ( VECTOR * )v ) ;
						data += 3 ;
						v->n |= 1 ;
						v += 3 ;
						nlCalcVector( ( VECTOR * )data, ( VECTOR * )v ) ;
						data += 3 ;
						v -= 3 ;
					}
					else {
						n -- ;
						to = ( ENV_DATA * )( ( Uint32 )p->obj + n ) ;
						to[0].n = v[0].n ;
						to[1].n = v[1].n ;
						to[2].n = v[2].n ;
						to[3].n = v[3].n ;
						to[4].n = v[4].n ;
						to[5].n = v[5].n ;
					}
				}
			}
		}
		env_part_draw( slot, mtx ) ;
	}
}

/* draw a slot's joint models as they are */
void env_part_draw( Sint32 slot, MATRIX *mtx )
{
	ENV_PART *part ;
	void ( *put )( Sint32 * ) ;

	part = env_part[slot] ;
	if( mlt_on ) put = obj_put_ml ;
	else put = obj_put_lit ;
	for( ; part->obj != NULL ; part ++ ) {
		mtx_load_d( &view_mtx ) ;
		mtx_mul_d( &mtx[part->bone] ) ;
		put( part->obj ) ;
	}
}
