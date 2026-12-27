/* kmGetRenderStatus: how far a scene given to kmRender has got. */
#include "kmy.h"
#include "kmi.h"

KMSTATUS kmGetRenderStatus( Sint32 id )
{
	KMDWORD	i;
	KMIPACKET	*packet;

	packet = (KMIPACKET *)&kmiFlowCTRLExtension.packet[0];
	for( i = 0; i < KMI_MAX_PACKET; i++ ) {
		if( packet->used && packet->id == id ) {
			switch( packet->state ) {
			case KMI_PACKET_WAIT_DMA:
			case KMI_PACKET_DMA:
				return KMSTATUS_UNDER_DMA;
			case KMI_PACKET_WAIT_RENDER:
				return KMSTATUS_FINISH_DMA;
			case KMI_PACKET_RENDER:
				return KMSTATUS_UNDER_RENDER;
			case KMI_PACKET_WAIT_DISPLAY:
				return KMSTATUS_FINISH_RENDER;
			case KMI_PACKET_DISPLAY:
				return KMSTATUS_UNDER_DISPLAY;
			default:
				return KMSTATUS_FINISH_ALL_SEQUENCE;
			}
		}
		packet++;
	}
	return KMSTATUS_FINISH_ALL_SEQUENCE;
}
