/* The staff roll of the ending (staff.c). */
#ifndef STAFF_H
#define STAFF_H

#include "types.h"

extern Float staff_y ;			/* where its top is */
extern Float staff_speed ;		/* what it goes up in a frame */
extern Sint32 staff_lang ;		/* NATION_ */
extern Float staff_alpha ;

extern void staff_init( void *work ) ;
extern void staff_draw( void *work ) ;

#endif
