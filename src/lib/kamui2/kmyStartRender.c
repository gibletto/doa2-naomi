/* kmyStartRender: starts the ISP/TSP on a native buffer, rendering to a frame buffer. */
#include "kmy.h"

KMSTATUS kmyStartRender( void *native, void *fb )
{
	KMSTATUS	status;			/* never set: the success returns garbage */
	KMY_TA_STATE	*extension;
	KMYFRAME	*frame;
	KMY_BUFFER_MAP	*param;
	KMYFRAMEBUFFER	*buffer;
	KMDWORD	vscale;
	KMYRENDERPACKET	*render;

	if( kmyiCheckNativeHandle( native ) == FALSE ) {
		return KMSTATUS_ERROR;
	}
	if( fb == NULL ) {
		return KMSTATUS_ERROR;
	}
	buffer = (KMYFRAMEBUFFER *)fb;
	frame = (KMYFRAME *)native;
	param = &frame->native;
	render = frame->render;
	extension = (KMY_TA_STATE *)&kmyTAExtension;
	vscale = extension->current_vscale;
	extension->current_vscale = render->scaler_ctrl & 0xFFFF;
	if( vscale != extension->current_vscale ) {
		kmyResetRenderer();
	}
	kmiWriteRegister( REG_REGION_BASE, param->region_array_base );
	kmiWriteRegister( REG_PARAM_BASE, param->param_base );
	kmiWriteRegister( REG_SCALER_CTL, render->scaler_ctrl );
	kmiWriteRegister( REG_FB_W_CTRL, render->fb_w_ctrl );
	kmiWriteRegister( REG_ISP_BACKGND_T, render->isp_backgnd_t );
	kmiWriteRegister( REG_ISP_BACKGND_D, render->isp_backgnd_d & ~0x0F );
	kmiWriteRegister( REG_FB_X_CLIP, render->fb_x_clip );
	kmiWriteRegister( REG_FB_Y_CLIP, render->fb_y_clip );
	kmiWriteRegister( REG_FB_W_LINESTRIDE, buffer->line_stride );
	if( !kmyDisplayExtension.strip_buffer ) {
		kmiWriteRegister( REG_FB_W_SOF1, (KMDWORD)buffer->surface );
	}
	kmiWriteRegister( REG_STARTRENDER, 1 );
	return status;
}
