/* kmSetPixelClipping: sets the pixels a render may draw, from the next render on. */
#include "kmy.h"
#include "kmi.h"

KMSTATUS kmSetPixelClipping( Sint32 x_min, Sint32 y_min, Sint32 x_max, Sint32 y_max )
{
	kmiExtension.pixel_clip.x_min = x_min;
	kmiExtension.pixel_clip.x_max = x_max;
	kmiExtension.pixel_clip.y_min = y_min;
	kmiExtension.pixel_clip.y_max = y_max;
	return KMSTATUS_SUCCESS;
}
