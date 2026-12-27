#ifndef _VERTEX_H_
#define _VERTEX_H_

#include "matrix.h"

/* a file's table: a count, then offsets from its start, made pointers when it is loaded */
typedef struct OFS_TBL {
	Sint32 num ;
	Sint32 ofs[1] ;
} OFS_TBL ;

typedef struct OFS_TBL2 {
	Sint32 num ;
	Sint32 a ;
	Sint32 b ;
	Sint32 ofs[1] ;
} OFS_TBL2 ;

/* a vertex in a packed model, by its first word: the lowest bit of x is a mark */
#define VTX_MARK	1

typedef union VTX {
	Float f[3] ;
	Sint32 w ;
} VTX ;

extern void ofs_tbl_set( Sint32 *top ) ;
extern void ofs_tbl2_set( Sint32 *top ) ;
extern void ofs_list_set( void *obj, Uint32 top ) ;
extern void vtx_move( VECTOR **list, VECTOR *a, VECTOR *b, Float rate ) ;
extern void vtx_pack_move( Sint32 *list, Float *a, Float *b, Sint32 top, Float rate ) ;
extern void vtx_pack_blend( Sint32 *list, Float *a, Float *b, Float *c, Sint32 top, Float rate ) ;
extern void vtx_pack_set( Sint32 *list, Float *a, Sint32 top ) ;
extern void vtx_pack_add( Sint32 *list, Float *a, Sint32 top, Float rate ) ;

#endif
