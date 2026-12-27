/* The relocation (reloc.c) of a character's data once loaded: the offsets in its move data and
   its motions made pointers; and the common motions'. */
#ifndef RELOC_H
#define RELOC_H

#include "types.h"

/* the four slots' motions (2 MB each) */
#define MOT_SLOT0	( ( Uint32 * )0x0D000000 )
#define MOT_SLOT1	( ( Uint32 * )0x0D200000 )
#define MOT_SLOT2	( ( Uint32 * )0x0D400000 )
#define MOT_SLOT3	( ( Uint32 * )0x0D600000 )

/* the common motions (comon.mot), and a table loaded with the common data */
#define COMMON_MOT	( ( Uint32 * )0x0C3A0000 )
#define COMMON_TBL	( ( Uint32 * )0x0C560000 )

#define MOT_TRACK_MAX	26		/* a motion's tracks */

extern Uint32 *md_adr[4];
extern Uint32 *mot_adr[4];

extern void md_reloc( Sint8 slot ) ;
extern void chr_reloc() ;		/* the slot; no prototype: load_task passes it unconverted */
extern void common_reloc( void ) ;

#endif
