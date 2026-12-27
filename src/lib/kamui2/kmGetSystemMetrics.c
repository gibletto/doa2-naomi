/* kmGetSystemMetrics: the driver's statistics, for tuning a game's buffers. */
#include "kmy.h"
#include "kmi.h"

KMSTATUS kmGetSystemMetrics( KMSYSTEMMETRICS *metrics )
{
	if( metrics->flags & KMSYSTEMMETRICS_VERTEXBUFFER_INFO ) {
		kmyMemCopy( metrics->vertex_buffer_size, kmiExtension.vertex_buffer_size,
			KM_MAX_DISPLAY_LIST_PASS * KM_MAX_DISPLAY_LIST * sizeof( KMDWORD ) );
		kmyMemCopy( metrics->max_vertex_size, kmiExtension.max_vertex_size,
			KM_MAX_DISPLAY_LIST_PASS * KM_MAX_DISPLAY_LIST * sizeof( KMDWORD ) );
	}
	if( metrics->flags & KMSYSTEMMETRICS_RENDERPERFORM_INFO ) {
		KMDWORD	i, j;

		j = kmiExtension.last_render_time_next - 1;
		for( i = 0; i < KM_MAX_RENDER_TIME; i++ ) {
			j &= KM_MAX_RENDER_TIME - 1;
			metrics->last_render_time[i] = ( kmiExtension.last_render_time[j--] * 128 ) / 100;
		}
		for( i = 0; i < KM_MAX_DISPLAY_LIST_PASS; i++ ) {
			metrics->last_dma_time[i] = kmiExtension.last_dma_time[i];
		}
	}
	if( metrics->flags & KMSYSTEMMETRICS_TIMEOUT_INFO ) {
		metrics->obj_overflow_count = kmiExtension.obj_overflow_count;
		metrics->param_overflow_count = kmiExtension.itp_overflow_count;
		metrics->current_time_out_count = kmiExtension.eor_time_out;
		metrics->dma_time_out_count = 0;
		metrics->render_time_out_count = kmiExtension.render_time_out_count;
	}
	if( metrics->flags & KMSYSTEMMETRICS_NATIVE_INFO ) {
		KMNATIVESTATUS	*native;

		native = &kmiExtension.native_status;
		metrics->param_current = native->param_current - native->base;
		metrics->obj_current = ( ( native->object_next - native->base ) & 0x000FFFFF ) * 4;
		metrics->param_limit = native->param_limit - native->base;
		metrics->obj_limit = native->object_limit - native->base;
	}
	if( metrics->flags & KMSYSTEMMETRICS_FRAMEBUFFER_INFO ) {
		metrics->reserved[0] = kmiFlowCTRLExtension.display_fb;
		metrics->reserved[1] = kmiFlowCTRLExtension.display_count;
	}
	return KMSTATUS_SUCCESS;
}
