/* kmRender: renders the scene built, and shows it at the next frame unless told not to flip. */
#include "kmi.h"

#define KM_RENDER_NOFLIP	1

Sint32 kmRender( KMDWORD flip_mode )
{
	Sint32	dma;
	Bool	flip;

	if( ( kmiExtension.list.flags & KM_VERTEX_LIST_MASK_SCENE_STATE ) == KM_VERTEX_LIST_UNDERCONSTRUCT_SCENE ) {
		kmiExtension.list.flags &= ~KM_VERTEX_LIST_MASK_SCENE_STATE;
		kmiExtension.list.flags |= KM_VERTEX_LIST_LAUNCHED_SCENE;
		if( flip_mode == KM_RENDER_NOFLIP ) {
			kmiExtension.skip_wait_vsync = TRUE;
			flip = FALSE;
		} else {
			kmiExtension.skip_wait_vsync = FALSE;
			flip = TRUE;
		}
		dma = kmiFLWCTRLLaunchPacket( KMI_TO_FRAME, flip, kmiExtension.dither, NULL );
		kmiExtension.list.bank++;
		kmiExtension.list.bank = kmiExtension.list.bank % kmiExtension.max_bank;
	} else {
		dma = -1;
	}
	return dma;
}
