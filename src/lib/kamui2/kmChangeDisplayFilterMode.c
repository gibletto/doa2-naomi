/* kmChangeDisplayFilterMode: dithering, and the anti-aliasing filter if the mode allows it. */
#include "kmy.h"
#include "kmi.h"

KMSTATUS kmChangeDisplayFilterMode( Bool dither, Bool antialias )
{
	kmiExtension.dither = dither;
	kmyGetDefaultFilterMode( kmiExtension.display_mode, antialias, &kmiExtension.antialias,
		&kmiExtension.vertical_filter );
	kmiExtension.update |= KMI_UPDATE_TILES | KMI_UPDATE_FILTER;
	return KMSTATUS_SUCCESS;
}
