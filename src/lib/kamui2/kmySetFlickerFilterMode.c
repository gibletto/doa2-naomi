/* kmySetFlickerFilterMode: makes a native buffer's renders filter for one field of an
   interlaced screen. */
#include "kmy.h"

#define KMY_SCALER_FIELD_SELECT		0x00020000	/* the odd field */
#define KMY_SCALER_INTERLACE		0x00040000

KMSTATUS kmySetFlickerFilterMode( void *native, Bool odd )
{
	KMYFRAME	*frame;
	KMYRENDERPACKET	*render;
	KMY_BUFFER_MAP	*param;

	if( kmyiCheckNativeHandle( native ) == FALSE ) {
		return KMSTATUS_ERROR;
	}
	frame = (KMYFRAME *)native;
	param = &frame->native;
	render = frame->render;
	render->scaler_ctrl &= ~( KMY_SCALER_INTERLACE | KMY_SCALER_FIELD_SELECT );
	render->scaler_ctrl |= KMY_SCALER_INTERLACE;
	if( odd ) {
		render->scaler_ctrl |= KMY_SCALER_FIELD_SELECT;
	}
	return KMSTATUS_SUCCESS;
}
