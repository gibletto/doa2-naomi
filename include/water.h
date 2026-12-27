/* The water of stages 15 and 16 (water.c): its rings, splashes and drops. */
#ifndef WATER_H
#define WATER_H

#include "types.h"

extern Sint32 ring_init( void ) ;				/* rings on it */
extern Sint32 ring_clear( void ) ;
extern Sint32 ring_move( void ) ;
extern Sint32 ring_draw( void ) ;
extern Sint32 ring_pl_set( void ) ;				/* round the players' legs */
extern Sint32 splash_init( void ) ;				/* splashes, */
extern Sint32 splash_clear( void ) ;
extern Sint32 splash_move( void ) ;
extern Sint32 splash_draw( void ) ;
extern Sint32 drop_init( void ) ;				/* and the drops they throw up */
extern Sint32 drop_clear( void ) ;
extern Sint32 drop_move( void ) ;
extern Sint32 drop_draw( void ) ;
extern Sint32 water_pl_set( void ) ;			/* both, where the players go in or come out */
extern Sint32 water_high_clear( Sint32 pl ) ;	/* forget how high a player's bones have been */
extern Sint32 water_high_set( Sint32 pl ) ;		/* and keep it for a frame */
extern Sint32 water_y_set( Float ( *func )( Float x, Float z ) ) ;		/* how high the water is */
extern Sint32 water_ring_set( Sint32 on ) ;
extern Sint32 water_ck_set( Sint32 ( *func )( Float x, Float z ) ) ;	/* where a ring may be */

#endif
