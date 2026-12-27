/* kmSetRegionClipping: sets the tiles a render covers, from the next render on. */
#include "kmy.h"
#include "kmi.h"

KMSTATUS kmSetRegionClipping( Sint32 x_min, Sint32 y_min, Sint32 x_max, Sint32 y_max )
{
	kmiExtension.region_clip.x_min = x_min;
	kmiExtension.region_clip.x_max = x_max;
	kmiExtension.region_clip.y_min = y_min;
	kmiExtension.region_clip.y_max = y_max;
	return KMSTATUS_SUCCESS;
}
