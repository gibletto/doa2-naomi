/* kmBeginPass: starts a pass of the scene: where its lists are written, and a first polygon header
   for each list the pass has. */
#include "kmy.h"
#include "kmi.h"

/* the header that starts each list: a Gouraud-shaded polygon in strips of six, not clipped */
#define FIRST_HEADER	0x808C0002

KMSTATUS kmBeginPass( KMVERTEXBUFFDESC *desc )
{
	KMSTATUS	status;
	KMDWORD	list;
	KMDWORD	pass;
	KMDWORD	*base;
	KMDWORD	mode[KM_MAX_DISPLAY_LIST];
	KMDWORD	info;
	register KMDWORD	*sq;

	pass = desc->list_state->pass;
	desc->current = (KMDWORD **)&kmiExtension.current[pass];
	if( desc->list_state->flags & KM_VERTEX_LIST_SUPRESS_TEXTURE_DMA ) {
		while( kmQueryFinishLastTextureDMA() != KMSTATUS_SUCCESS )
			;
		kmyEnableASyncCopy( FALSE );
	}
	for( list = 0; list < KM_MAX_DISPLAY_LIST; list++ ) {
		kmiExtension.current[pass].list[list] = kmiExtension.bank[kmiExtension.list.bank].pass[pass].list[list];
	}
	status = kmiFLWCTRLStartPass( desc );
	kmyGetPassInfo( kmiExtension.native[0], desc->list_state->pass, &info );
	kmySeparatePassInfo( info, &mode[0], &mode[1], &mode[2], &mode[3], &mode[4] );
	for( list = 0; list < KM_MAX_DISPLAY_LIST; list++ ) {
		if( mode[list] != KMY_BLOCK_NONE ) {
			base = (KMDWORD *)( desc->current + list );
			/* through the store queues: their area is the list's */
			sq = (KMDWORD *)( ( *base & 0x03FFFFFF ) | 0xE0000000 );
			*(KMDWORD *)0xFF000038 = *(KMDWORD *)0xFF00003C = *base >> 24;
			*sq++ = FIRST_HEADER | ( list << 24 );
			*sq++ = 0x80000000;
			*sq++ = 0x20800000;
			_builtin_prefetch( sq );
			*base += 32;
		}
	}
	return status;
}
