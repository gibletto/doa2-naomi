/* kmRenderTexture: renders the scene built to a texture instead of the display. */
#include "kmi.h"

Sint32 kmRenderTexture( KMSURFACEDESC *texture, KMDWORD dither )
{
	Sint32	dma;

	if( ( kmiExtension.list.flags & KM_VERTEX_LIST_MASK_SCENE_STATE ) == KM_VERTEX_LIST_UNDERCONSTRUCT_SCENE ) {
		kmiExtension.list.flags &= ~KM_VERTEX_LIST_MASK_SCENE_STATE;
		kmiExtension.list.flags |= KM_VERTEX_LIST_LAUNCHED_SCENE;
		dma = kmiFLWCTRLLaunchPacket( KMI_TO_TEXTURE, FALSE, dither, texture );
		kmiExtension.list.bank++;
		kmiExtension.list.bank = kmiExtension.list.bank % kmiExtension.max_bank;
	} else {
		dma = -1;
	}
	kmiExtension.skip_wait_vsync = TRUE;
	return dma;
}
