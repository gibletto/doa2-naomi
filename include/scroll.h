/* The world moved under a fight that wanders off, to keep it near the middle. Nothing calls it, so all of its
   work stays 0. */
#ifndef SCROLL_H
#define SCROLL_H

#include "types.h"

/* a block of SCROLL_CELL x SCROLL_CELL cells goes on for ever; the players are kept in one of its cells */
#define SCROLL_CELL		5
#define SCROLL_SIZE		4.0F	/* a cell's side */
#define SCROLL_LIMIT	3.0F	/* how far from the middle the players may go */

/* of the shared work (work.c) */
extern Sint32 scroll_x, scroll_z;	/* the block the players are in */
extern Uint8 scroll_cell;			/* the cell of the block they are in, 12 the middle one */
extern Float pos_moved[2];				/* x and z, added to where the bodies are this frame */

extern void scroll_init( void ) ;
extern void scroll_main( void ) ;
extern void scroll_move( void ) ;
extern Uint8 scroll_cell_get( void ) ;

#endif
