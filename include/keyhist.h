/* The players' history of lever and buttons (keyhist.c), which command.c has. */
#ifndef KEYHIST_H
#define KEYHIST_H

#include "types.h"

extern void key_hist_init( void ) ;
extern Sint32 cmd_queue_ck( Uint16 move ) ;

#endif
