/* The routines Kamui2's texture calls share. */
#ifndef KAMUI2_KMTEX_H
#define KAMUI2_KMTEX_H

#include "kamui2.h"

extern KMSTATUS kmtex_CheckTextureFormat( KMSURFACEDESC *desc, Sint32 width, Sint32 height, KMDWORD type );
extern KMDWORD kmtex_ConfirmSmallVQ( KMSURFACEDESC *desc );

#endif
