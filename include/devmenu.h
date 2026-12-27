/* The test menus of a development board (devmenu.c). */
#ifndef DEVMENU_H
#define DEVMENU_H

#include "types.h"

extern void dev_task( void ) ;
extern void dev_frame_init( void ) ;

/* the names that open a mode when they are entered in a ranking */
extern Sint32 secret_name_ck( char *name ) ;
extern Sint32 secret_name_ck_one( char *name, Uint8 no ) ;

#endif
