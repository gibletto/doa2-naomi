/* The hand-written matrix and vector routines. They work on the
   matrix in the SH-4's back bank, XMTRX, which is also the NAOMI library's current matrix.
   Angles are 0x10000 to the turn. */
#ifndef MATRIX_H
#define MATRIX_H

#include "types.h"
#include "sega.h"

/* a VECTOR's three as an array of Floats */
#define VEC_X	0
#define VEC_Y	1
#define VEC_Z	2

extern Float fsca_sin( Sint32 ang ) ;
extern Float fsca_cos( Sint32 ang ) ;

/* the current matrix; the _d routines move doubles, so theirs must be 8-byte aligned */
extern void mtx_load_d( MATRIX *m ) ;
extern void mtx_load_pref( MATRIX *m ) ;	/* loads m, prefetched */
extern void mtx_store_d( MATRIX *m ) ;
extern void mtx_load( MATRIX *m ) ;
extern void mtx_store( MATRIX *m ) ;
extern void mtx_load_turned( MATRIX *m ) ;	/* its rows for columns */
extern void mtx_mul( MATRIX *m ) ;			/* current = m * current */
extern void mtx_mul_pref( MATRIX *m ) ;		/* the same, with m prefetched */
extern void mtx_mul_d( MATRIX *m ) ;
extern void mtx_store33( Float *m ) ;		/* its turn alone, */
extern void mtx_load33( Float *m ) ;		/* and back, the place left */
extern void mtx_rot_x( Sint32 ang ) ;
extern void mtx_rot_y( Sint32 ang ) ;
extern void mtx_rot_z( Sint32 ang ) ;
extern void mtx_move_y( Float y ) ;			/* moves it along its y */
extern void mtx_scale_xy( Float x, Float y ) ;

/* points and vectors */
extern void vec_calc_xyz( Float x, Float y, Float z, VECTOR *dst ) ;	/* a point by the matrix */
extern void vec_calc_self( VECTOR *v ) ;				/* the same, in place */
extern void vec_calc( VECTOR *src, VECTOR *dst ) ;		/* the same; in place if dst is NULL */
extern void vec_scale( VECTOR *v, Float s ) ;
extern void vec_set_length( VECTOR *v, Float len ) ;
extern void vec_set_length_to( VECTOR *to, VECTOR *v, Float len ) ;
extern void vec_outer( VECTOR *a, VECTOR *b, VECTOR *dst ) ;	/* a x b */
extern void vec_normal2( VECTOR *a, VECTOR *b, VECTOR *c, VECTOR *n ) ;	/* a triangle's normal */
extern void vec_step( VECTOR *v, VECTOR *pos, VECTOR *now ) ;	/* pos[0] = now, pos[1] = v, and now moves by v */
extern Sint32 fatan2( Float y, Float x ) ;				/* an angle, 0..0xFFFF */

/* drawing a model with the current matrix; the _lit ones turn the light by it, and the _a ones
   take the value the others give as 1 */
extern void obj_put_lit( Sint32 *obj ) ;
extern void obj_put_lit_a( Sint32 *obj, Float a ) ;
extern void obj_put( Sint32 *obj ) ;
extern void obj_put_a( Sint32 *obj, Float a ) ;

extern void cache_invalidate( void *adrs, Sint32 size ) ;	/* drops the lines, unwritten */
extern void cache_purge( Uint32 adrs, Uint32 size ) ;		/* writes the lines back and drops them; it can miss an area's last */
extern void cache_write_back( void *adrs ) ;			/* one line, which stays */

/* loads the matrix, then turns v by it */
extern void mtx_load_calc( MATRIX *src, Float *v, VECTOR *dst ) ;

/* a taken from v, and v turned about y */
#define VEC_SUB( v, a ) { \
	( v )->x -= ( a )->x ; \
	( v )->y -= ( a )->y ; \
	( v )->z -= ( a )->z ; \
}

#define VEC_TURN( v, ang ) { \
	Float x = ( v )->x ; \
	Float z = ( v )->z ; \
	Float s = fsca_sin( ang ) ; \
	Float c = fsca_cos( ang ) ; \
	( v )->x = x * c + z * s ; \
	( v )->z = z * c - x * s ; \
}

#endif
