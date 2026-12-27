/* kmSetDisplayMode: the screen mode, its colour depth and filters. */
#include "kmy.h"
#include "kmi.h"

KMSTATUS kmSetDisplayMode( KMDISPLAYMODE mode, KMDWORD bpp, Bool dither, Bool antialias )
{
	KMYVIDEOINIT	init[4];	/* by the mode's video output: NTSC, VGA, PAL, and VGA again */

	if( kmiExtension.device == KM_DREAMCAST ) {
		init[0] = kmyInitializeNTSC;
		init[1] = kmyInitializeVGA;
		init[2] = kmyInitializePAL;
		init[3] = kmyInitializeVGA;
	} else if( kmiExtension.device == KM_NAOMI ) {
		init[0] = kmyInitializeJAMMA15KHz;
		init[1] = kmyInitializeJAMMA31KHz;
		init[2] = kmyInitializeJAMMA15KHz;
		init[3] = kmyInitializeJAMMA31KHz;
	} else {
		return KMSTATUS_INVALID_DISPLAY_MODE;
	}
	kmiExtension.vertical_filter_mode = 1;
	kmiExtension.display_mode = mode;
	kmiExtension.bpp = bpp;
	kmiExtension.dither = dither;
	kmyGetDefaultFilterMode( kmiExtension.display_mode, antialias, &kmiExtension.antialias,
		&kmiExtension.vertical_filter );
	if( kmiExtension.vertical_filter == 2 ) {
		kmiExtension.flicker_filter = TRUE;
	} else {
		kmiExtension.flicker_filter = FALSE;
	}
	kmiExtension.update |= KMI_UPDATE_TILES | KMI_UPDATE_FILTER;
	kmyWaitVBlank();
	init[mode & 3]( mode );
	kmySetDisplayBpp( bpp );
	kmyBlankScreen( TRUE );
	kmiExtension.vo_disabled = TRUE;
	return KMSTATUS_SUCCESS;
}
