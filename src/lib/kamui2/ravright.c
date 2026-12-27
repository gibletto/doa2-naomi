/* ravright: the region array's order column by column, from the right. */
#include "kmy.h"
#include "kmi.h"

void kmiVRightArray( void *args )
{
	KMY_TILE_ORDER	*info;

	info = (KMY_TILE_ORDER *)args;
	info->x = ( info->width - 1 ) - info->index / info->height;
	info->y = info->index % info->height;
	if( info->y > kmiExtension.tile_clip.y_max || info->y < kmiExtension.tile_clip.y_min
			|| info->x > kmiExtension.tile_clip.x_max || info->x < kmiExtension.tile_clip.x_min ) {
		info->empty = TRUE;
	}
}
