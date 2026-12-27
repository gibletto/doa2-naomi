/* Puffs of dust and snow (puff.c). */
#ifndef PUFF_H
#define PUFF_H

#include "types.h"
#include "matrix.h"

/* puffs of dust (kind 0), or the smaller, lighter ones of the stages in the snow (kind 1) */
extern Sint32 puff_init( Sint16 kind ) ;		/* kind picks the models and how they blend */
extern Sint32 puff_clear( void ) ;
extern Sint32 puff_set( VECTOR *pos, VECTOR *v, Float scale ) ;		/* a new one */
extern Sint32 puff_move( void ) ;
extern Sint32 puff_draw( void ) ;
extern Sint32 puff_pl_set( void ) ;				/* the ones the players throw up */
extern Sint32 puff_ck_set( Sint32 ( *func )( VECTOR *pos ) ) ;	/* what says whether a bone may throw one up */
extern Sint32 puff_blend_set( Sint8 src, Sint8 dst ) ;

#endif
