/* kmySetBackGroundDepth: sets the depth of a native buffer's background plane. */
#include "kmy.h"

KMSTATUS kmySetBackGroundDepth( void *native, Float depth )
{
	KMYFRAME	*frame;
	KMYRENDERPACKET	*render;
	KMSTATUS	status;			/* never set: the success returns garbage */

	if( kmyiCheckNativeHandle( native ) == FALSE ) {
		return KMSTATUS_ERROR;
	}
	frame = (KMYFRAME *)native;
	render = frame->render;
	render->isp_backgnd_d = *(KMDWORD *)&depth;
	return status;
}
