/* kmySetVirticalFilterMode: sets the vertical scaler of a native buffer's renders. */
#include "kmy.h"

KMSTATUS kmySetVirticalFilterMode( void *native, Sint32 filter )
{
	KMYFRAME	*frame;
	KMYRENDERPACKET	*render;
	KMY_BUFFER_MAP	*param;
	KMDWORD	scale;

	if( kmyiCheckNativeHandle( native ) == FALSE ) {
		return KMSTATUS_ERROR;
	}
	frame = (KMYFRAME *)native;
	param = &frame->native;
	render = frame->render;
	switch( filter ) {
	case KMY_VSCALE_1:
		scale = 0x400;
		break;
	case KMY_VSCALE_1_TV:
		scale = 0x401;
		break;
	case KMY_VSCALE_NO_FLICKER:
		scale = 0x800;
		break;
	case KMY_VSCALE_ANTIALIAS:
		scale = 0x800;
		break;
	case KMY_VSCALE_SQUARE:
		if( kmyGetCurrentVideoMode() == KM_NTSC ) {
			scale = 0x472;
		} else {
			scale = 0x400;
		}
		break;
	default:
		scale = 0x400;
		break;
	}
	render->scaler_ctrl &= 0xFFFF0000;
	render->scaler_ctrl |= scale;
	return KMSTATUS_SUCCESS;
}
