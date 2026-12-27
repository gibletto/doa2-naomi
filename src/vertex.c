/* Vertices: the offsets of a loaded table made pointers, and the vertices of a model set, moved or blended through a
   list of the places they are at. Nothing calls any of them. */
#include "types.h"
#include "matrix.h"
#include "vertex.h"

#define prefetch( p )	_builtin_prefetch( p )

/* the entries of a table, from offsets to pointers */
void ofs_tbl_set( Sint32 *top )
{
	OFS_TBL *t ;
	Sint32 i ;

	t = ( OFS_TBL * )top ;
	for( i = 0 ; i < t->num ; i ++ ) {
		if( t->ofs[i] > 0 ) t->ofs[i] = t->ofs[i] + ( Sint32 )top ;
	}
}

/* the entries of a table with two more offsets before them, from offsets to pointers */
void ofs_tbl2_set( Sint32 *top )
{
	OFS_TBL2 *t ;
	Sint32 i ;

	t = ( OFS_TBL2 * )top ;
	if( t->a > 0 ) t->a += ( Sint32 )top ;
	if( t->b > 0 ) t->b += ( Sint32 )top ;
	for( i = 0 ; i < t->num ; i ++ ) {
		if( t->ofs[i] > 0 ) t->ofs[i] = t->ofs[i] + ( Sint32 )top ;
	}
}

/* the entries of a list that ends with -1, from offsets to pointers; the zeros stay */
void ofs_list_set( void *obj, Uint32 top )
{
	Uint32 *list ;
	Sint32 i ;

	list = obj ;
	for( i = 0 ; list[i] != -1 ; i ++ ) {
		if( list[i] > 0 ) list[i] += top ;
	}
}

/* each of the list's vertices: a and a part of b */
void vtx_move( VECTOR **list, VECTOR *a, VECTOR *b, Float rate )
{
	Sint32 i ;
	VECTOR *v ;

	i = 0 ;
	while( list[i] != ( VECTOR * )-1 ) {
		v = list[i] ;
		v->x = a->x + b->x * rate ;
		v->y = a->y + b->y * rate ;
		v->z = a->z + b->z * rate ;
		i ++ ;
		a ++ ;
		b ++ ;
	}
}

/* a and a part of b, in a packed model at top: the list has offsets, and each vertex's first word is marked */
void vtx_pack_move( Sint32 *list, Float *a_top, Float *b_top, Sint32 top, Float rate )
{
	VTX *w ;
	Float *v ;
	Float *a, *b ;
	Float x, y, z ;

	a = a_top ;
	b = b_top ;
	while( *list != -1 ) {
		prefetch( a ) ;
		x = *a ++ + *b ++ * rate ;
		y = *a ++ + *b ++ * rate ;
		v = ( Float * )( *list ++ + top ) ;
		w = ( VTX * )v ;
		z = *a ++ + *b ++ * rate ;
		w->f[0] = x ;
		v += 2 ;
		*v = z ;
		w->w = w->w | VTX_MARK ;
		*-- v = y ;
	}
}

/* a, and a blend of b and c */
void vtx_pack_blend( Sint32 *list, Float *a_top, Float *b_top, Float *c_top, Sint32 top, Float rate )
{
	VTX *w ;
	Float *v ;
	Float *a, *b, *c ;
	Float x, y, z, rest ;

	if( 0 ) rate = 0.0f ;		/* switched off, a guess; forced */
	rest = 1.0f - rate ;
	a = a_top ;
	b = b_top ;
	c = c_top ;
	while( *list != -1 ) {
		prefetch( a ) ;
		x = *b ++ * rest + *c ++ * rate + *a ++ ;
		y = *b ++ * rest + *c ++ * rate + *a ++ ;
		v = ( Float * )( *list ++ + top ) ;
		w = ( VTX * )v ;
		z = *b ++ * rest + *c ++ * rate + *a ++ ;
		w->f[0] = x ;
		v += 2 ;
		*v = z ;
		w->w = w->w | VTX_MARK ;
		*-- v = y ;
	}
}

/* the vertices as they are in a */
void vtx_pack_set( Sint32 *list, Float *a_top, Sint32 top )
{
	VTX *w ;
	Float *v ;
	Float *a ;
	Float x, y, z ;

	a = a_top ;
	prefetch( a ) ;
	while( *list != -1 ) {
		x = *a ++ ;
		y = *a ++ ;
		v = ( Float * )( *list ++ + top ) ;
		w = ( VTX * )v ;
		z = *a ++ ;
		w->f[0] = x ;
		v += 2 ;
		*v = z ;
		w->w = w->w | VTX_MARK ;
		*-- v = y ;
		prefetch( a ) ;
	}
}

/* a part of a added to the vertices there */
void vtx_pack_add( Sint32 *list, Float *a_top, Sint32 top, Float rate )
{
	VTX *w ;
	Float *v ;
	Float x, y, z ;
	Float *a ;

	a = a_top ;
	prefetch( a ) ;
	while( *list != -1 ) {
		v = ( Float * )( *list ++ + top ) ;
		w = ( VTX * )v ;
		x = *v ++ + *a ++ * rate ;
		y = *v ++ + *a ++ * rate ;
		z = *v ++ + *a ++ * rate ;
		w->f[0] = x ;
		*-- v = z ;
		w->w = w->w | VTX_MARK ;
		*-- v = y ;
		prefetch( a ) ;
	}
}
