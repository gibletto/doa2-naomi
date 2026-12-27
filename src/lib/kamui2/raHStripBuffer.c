/* raHStripBuffer: the region array's order for a strip buffer, row by row. */
#include "kmy.h"
#include "kmi.h"

void kmiHolizontalStripBufferArray( void *args )
{
	KMY_TILE_ORDER	*info;

	info = (KMY_TILE_ORDER *)args;
	info->x = info->index % info->width;
	info->y = info->index / info->width;
	if( info->y > kmiExtension.tile_clip.y_max || info->y < kmiExtension.tile_clip.y_min
			|| info->x > kmiExtension.tile_clip.x_max || info->x < kmiExtension.tile_clip.x_min ) {
		info->empty = TRUE;
	}
}
