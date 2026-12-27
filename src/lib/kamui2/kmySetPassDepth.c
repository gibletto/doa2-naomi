/* kmySetPassDepth: lays out a native buffer for a screen of tiles and a number of passes. */
#include "kmy.h"

KMSTATUS kmySetPassDepth( void *native, KMDWORD width, KMDWORD height, KMDWORD depth )
{
	KMY_TA_STATE	*extension;
	KMYFRAME	*frame;
	KMY_BUFFER_MAP	*param;
	KMYRENDERPACKET	*render;

	if( kmyiCheckNativeHandle( native ) == FALSE ) {
		return KMSTATUS_ERROR;
	}
	extension = (KMY_TA_STATE *)&kmyTAExtension;
	frame = (KMYFRAME *)native;
	param = &frame->native;
	render = frame->render;
	frame->pass_depth = depth;
	frame->region_width = width;
	frame->region_height = height;
	frame->native.global_tile_clip = ( ( height - 1 ) << 16 ) | ( width - 1 );
	param->param_base = param->base;
	param->region_array_base = ( param->base + param->size )
		- ( ( frame->region_width * frame->region_height ) * ( KMY_REGION_SIZE * frame->pass_depth ) );
	param->bg_plane_base = param->region_array_base - KMY_BGPLANE_GAP;
	render->fb_x_clip = kmyDisplayExtension.FB_X_CLIP;
	render->fb_y_clip = kmyDisplayExtension.FB_Y_CLIP;
	render->fb_w_linestride = kmyDisplayExtension.FB_W_LINESTRIDE;
	render->fb_w_ctrl = kmyDisplayExtension.FB_W_CTRL;
	return KMSTATUS_SUCCESS;
}
