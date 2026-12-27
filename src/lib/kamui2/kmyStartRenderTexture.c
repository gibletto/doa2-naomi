/* kmyStartRenderTexture: starts the ISP/TSP on a native buffer, rendering to a texture. */
#include "kmy.h"

#define KMY_32BIT_AREA		0x01000000	/* from a texture address to the same memory by the 32-bit path */

KMSTATUS kmyStartRenderTexture( void *native, KMDWORD *surface, KMUINT32 width )
{
	KMSTATUS	status;			/* never set: the success returns garbage */
	KMY_TA_STATE	*extension;
	KMYFRAME	*frame;
	KMY_BUFFER_MAP	*param;
	KMYRENDERPACKET	*render;
	KMDWORD	line_stride;
	KMDWORD	vscale;

	if( kmyiCheckNativeHandle( native ) == FALSE ) {
		return KMSTATUS_ERROR;
	}
	if( kmyDisplayExtension.strip_buffer ) {
		return KMSTATUS_ERROR;
	}
	frame = (KMYFRAME *)native;
	param = &frame->native;
	render = frame->render;
	extension = (KMY_TA_STATE *)&kmyTAExtension;
	vscale = extension->current_vscale;
	extension->current_vscale = render->scaler_ctrl & 0xFFFF;
	if( vscale != extension->current_vscale ) {
		kmyResetRenderer();
	}
	line_stride = ( width * 16 ) / 64;
	kmiWriteRegister( REG_REGION_BASE, param->region_array_base );
	kmiWriteRegister( REG_PARAM_BASE, param->param_base );
	kmiWriteRegister( REG_SCALER_CTL, render->scaler_ctrl );
	kmiWriteRegister( REG_FB_W_CTRL, render->fb_w_ctrl );
	kmiWriteRegister( REG_ISP_BACKGND_T, render->isp_backgnd_t );
	kmiWriteRegister( REG_ISP_BACKGND_D, render->isp_backgnd_d & ~0x0F );
	kmiWriteRegister( REG_FB_X_CLIP, render->fb_x_clip );
	kmiWriteRegister( REG_FB_Y_CLIP, render->fb_y_clip );
	kmiWriteRegister( REG_FB_W_LINESTRIDE, line_stride );
	kmiWriteRegister( REG_FB_W_SOF1, (KMDWORD)surface + KMY_32BIT_AREA );
	kmiWriteRegister( REG_STARTRENDER, 1 );
	return status;
}
