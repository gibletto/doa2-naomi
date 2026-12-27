/* kmflowcontrol: the render packets, from the scene's vertex buffers through the TA's DMA, the
   renderer and the display, moved along by kmRender and the interrupts. */
#include "kmy.h"
#include "kmi.h"

#define get_imask()			_builtin_get_imask()
#define set_imask( mask )	_builtin_set_imask( mask )
#define prefetch( p )		_builtin_prefetch( p )

#define LIST_STEP		0x2000	/* what the object lists are given back when they overflow */
#define PARAM_STEP		0x8000	/* what the parameters are given when they overflow */
#define KMI_EOL_SIZE	32		/* an end of list: one store queue */

/* the store queues: an address in their area, and the 64MB area they write to */
#define SQ_QACR0	( *(KMDWORD *)0xFF000038 )	/* written as plain memory */
#define SQ_QACR1	( *(KMDWORD *)0xFF00003C )
#define SQ_ADDRESS( addr )	( (KMDWORD *)( ( (KMDWORD)( addr ) & 0x03FFFFFF ) | 0xE0000000 ) )
#define SQ_SET_AREA( addr )	( SQ_QACR0 = SQ_QACR1 = (KMDWORD)( addr ) >> 24 )

KMIPACKET *kmiFLWCTRLFindVacantQueue( void );
KMIPACKET *kmiFLWCTRLFindTopQueue( void );
KMIPACKET *kmiFLWCTRLFindTailQueue( void );
KMSTATUS kmiFLWCTRLVsyncCallBackFunc( void );
KMSTATUS kmiFLWCTRLEORCallBackFunc( void );
KMSTATUS kmiFLWCTRLEOVCallBackFunc( void *context );
Bool kmiFLWCTRLCheckFinishPacket( KMIPACKET *packet );
KMSTATUS kmiFLWCTRLStartDMAEntry( KMIPACKET *packet );
KMSTATUS kmiFLWCTRLStartRenderEntry( KMIPACKET *packet );
KMSTATUS kmiFLWCTRLStartDisplayEntry( KMIPACKET *packet );

/* the TA ran out of object list space: the native buffer gives some of the parameters' back */
void kmiFLWCTRLOBJOverflowCallback( void )
{
	KMIPACKET	*packet;

	if( ( packet = kmiFLWCTRLFindTopQueue() ) != NULL ) {
		do {
			if( packet->state == KMI_PACKET_DMA ) {
				kmyMoveParameterBoundary( packet->native, FALSE, LIST_STEP );
				break;
			}
		} while( ( packet = packet->next ) != NULL );
	}
	kmiExtension.obj_overflow_count++;
}

/* the TA ran out of parameter space: fatal, after the boundary is moved */
void kmiFLWCTRLITPOverflowCallback( void )
{
	KMIPACKET	*packet;

	if( ( packet = kmiFLWCTRLFindTopQueue() ) != NULL ) {
		do {
			if( packet->state == KMI_PACKET_DMA ) {
				kmyMoveParameterBoundary( packet->native, TRUE, PARAM_STEP );
				break;
			}
		} while( ( packet = packet->next ) != NULL );
	}
	kmiExtension.itp_overflow_count++;
	kmiExtension.fatal_error[0] = KM_FATAL_ERR_TOO_MANY_VTX;
	kmyRequestCallback( KM_CALL_FATAL );
}

KMSTATUS kmiQueryFinishAllPacket( void )
{
	KMDWORD	i;

	for( i = 0; i < KMI_MAX_PACKET; i++ ) {
		if( kmiFlowCTRLExtension.packet[i].used ) {
			return KMSTATUS_ERROR;
		}
	}
	return KMSTATUS_SUCCESS;
}

/* sets up the flow control, or resets it and lets go of the old buffers */
void kmiFLWCTRLInitFLWControl( void )
{
	KMDWORD	i;

	if( kmiFlowCTRLObject == NULL ) {
		kmiFlowCTRLObject = (KMIFLOWCTRL *)&kmiFlowCTRLExtension;
		for( i = 0; i < KM_MAX_NATIVE_BUFFER; i++ ) {
			kmiExtension.native[i] = NULL;
		}
		for( i = 0; i < KMI_MAX_FRAME_BUFFER; i++ ) {
			kmiExtension.fb[i] = NULL;
		}
	} else {
		kmResetRenderer();
		for( i = 0; i < KM_MAX_NATIVE_BUFFER; i++ ) {
			if( kmiExtension.native[i] != NULL ) {
				kmyDeleteNativeBuffer( kmiExtension.ta, kmiExtension.native[i] );
			}
		}
		for( i = 0; i < KMI_MAX_FRAME_BUFFER; i++ ) {
			if( kmiExtension.fb[i] != NULL ) {
				kmyReleaseFrameBufferHandle( kmiExtension.fb[i] );
			}
		}
	}
	kmiFlowCTRLExtension.rendering = FALSE;
	kmiFlowCTRLExtension.displaying = FALSE;
	kmiFlowCTRLExtension.display_fb = KMI_NO_BUFFER;
	kmiFlowCTRLExtension.locked_vertex_buffers = 0;
	kmiFlowCTRLExtension.locked_native_buffers = 0;
	kmiFlowCTRLExtension.locked_frame_buffers = 0;
	kmiFlowCTRLExtension.next_fb = 0;
	kmiFlowCTRLExtension.last_dma_id = 0;
	kmiFlowCTRLExtension.next_packet_id = 0;
	for( i = 0; i < KMI_MAX_PACKET; i++ ) {
		kmiFlowCTRLExtension.packet[i].used = FALSE;
		kmiFlowCTRLExtension.packet[i].prev = NULL;
		kmiFlowCTRLExtension.packet[i].next = NULL;
	}
	kmyConnectInterrupt( KMY_INT_RENDER_DONE, (KMYISR)kmiFLWCTRLEORCallBackFunc, NULL );
	kmyConnectInterrupt( KMY_INT_FRAME, (KMYISR)kmiFLWCTRLVsyncCallBackFunc, NULL );
	kmySetDMAErrorCallback( KMY_DMA_LISTS_FULL, (KMCALLBACK)kmiFLWCTRLOBJOverflowCallback );
	kmySetDMAErrorCallback( KMY_DMA_PARAMS_FULL, (KMCALLBACK)kmiFLWCTRLITPOverflowCallback );
}

KMIPACKET *kmiFLWCTRLFindVacantQueue( void )
{
	KMDWORD	i;

	for( i = 0; i < KMI_MAX_PACKET; i++ ) {
		if( !kmiFlowCTRLExtension.packet[i].used ) {
			return (KMIPACKET *)&kmiFlowCTRLExtension.packet[i];
		}
	}
	return NULL;
}

/* the oldest packet in the queue */
KMIPACKET *kmiFLWCTRLFindTopQueue( void )
{
	KMDWORD	i;

	for( i = 0; i < KMI_MAX_PACKET; i++ ) {
		if( kmiFlowCTRLExtension.packet[i].used == TRUE && kmiFlowCTRLExtension.packet[i].prev == NULL ) {
			return (KMIPACKET *)&kmiFlowCTRLExtension.packet[i];
		}
	}
	return NULL;
}

/* the newest */
KMIPACKET *kmiFLWCTRLFindTailQueue( void )
{
	KMDWORD	i;

	for( i = 0; i < KMI_MAX_PACKET; i++ ) {
		if( kmiFlowCTRLExtension.packet[i].used == TRUE && kmiFlowCTRLExtension.packet[i].next == NULL ) {
			return (KMIPACKET *)&kmiFlowCTRLExtension.packet[i];
		}
	}
	return NULL;
}

/* the buffers a packet holds, a bit for each */
#pragma inline( kmiFLWCTRLGetVBufLockStatus, kmiFLWCTRLGetNBufLockStatus )

Bool kmiFLWCTRLGetVBufLockStatus( KMDWORD n )
{
	return ( kmiFlowCTRLExtension.locked_vertex_buffers >> n ) & 1;
}

Bool kmiFLWCTRLGetNBufLockStatus( KMDWORD n )
{
	return ( kmiFlowCTRLExtension.locked_native_buffers >> n ) & 1;
}

Bool kmiFLWCTRLGetFBLockStatus( KMDWORD n )
{
	return ( kmiFlowCTRLExtension.locked_frame_buffers >> n ) & 1;
}

#pragma inline( kmiFLWCTRLLockVBuf, kmiFLWCTRLLockNBuf, kmiFLWCTRLLockFB )

void kmiFLWCTRLLockVBuf( KMDWORD n )
{
	kmiFlowCTRLExtension.locked_vertex_buffers |= 1 << n;
}

void kmiFLWCTRLLockNBuf( KMDWORD n )
{
	kmiFlowCTRLExtension.locked_native_buffers |= 1 << n;
}

void kmiFLWCTRLLockFB( KMDWORD n )
{
	kmiFlowCTRLExtension.locked_frame_buffers |= 1 << n;
}

#pragma inline( kmiFLWCTRLUnLockVBuf, kmiFLWCTRLUnLockNBuf, kmiFLWCTRLUnLockFB )

void kmiFLWCTRLUnLockVBuf( KMDWORD n )
{
	if( n < kmiFlowCTRLExtension.vertex_buffer_count ) {
		kmiFlowCTRLExtension.locked_vertex_buffers &= ~( 1 << n );
	}
}

void kmiFLWCTRLUnLockNBuf( KMDWORD n )
{
	if( n < kmiFlowCTRLExtension.native_buffer_count ) {
		kmiFlowCTRLExtension.locked_native_buffers &= ~( 1 << n );
	}
}

void kmiFLWCTRLUnLockFB( KMDWORD n )
{
	if( n < kmiFlowCTRLExtension.frame_buffer_count ) {
		kmiFlowCTRLExtension.locked_frame_buffers &= ~( 1 << n );
	}
}

KMDWORD kmiFLWCTRLFindFreeNBuf( void )
{
	KMDWORD	i;

	for( i = 0; i < kmiFlowCTRLExtension.native_buffer_count; i++ ) {
		if( ( kmiFlowCTRLExtension.locked_native_buffers & ( 1 << i ) ) == 0 ) {
			return i;
		}
	}
	return KMI_NO_BUFFER;
}

/* a render that has not ended in time is ended, and the renderer reset */
void kmiFLWCTRLCheckTimeOut( void )
{
	KMDWORD	i;

	if( kmiFlowCTRLExtension.rendering ) {
		kmiFlowCTRLExtension.render_time_out--;
		if( kmiFlowCTRLExtension.render_time_out == 0 ) {
			kmiExtension.render_time_out_count++;
			kmiFLWCTRLEORCallBackFunc();
			kmyResetRenderer();
			if( kmiExtension.eor_time_out != 1 ) {
				for( i = 0; i < KM_MAX_NATIVE_BUFFER; i++ ) {
					kmyCreateRegionArray( kmiExtension.native[i] );
				}
			}
			kmiFlowCTRLExtension.render_time_out = kmiExtension.eor_time_out;
		}
	}
}

/* the vertical blank: the packet shown is done with once its count runs out */
KMSTATUS kmiFLWCTRLVsyncCallBackFunc( void )
{
	if( kmiFlowCTRLExtension.displaying ) {
		kmiFlowCTRLExtension.display_count--;
		if( kmiFlowCTRLExtension.display_count < 0 ) {
			kmiFlowCTRLExtension.display->state = KMI_PACKET_DISPLAYED;
			kmiFLWCTRLUnLockFB( kmiFlowCTRLExtension.display->frame_buffer );
			kmiFlowCTRLExtension.display->frame_buffer = KMI_NO_BUFFER;
			kmiFlowCTRLExtension.displaying = FALSE;
		}
	}
	kmiFLWCTRLCheckTimeOut();
	kmiFLWCTRLRotateReadyQueue( TRUE );
	kmyRequestCallback( KM_CALL_FRAME );
	kmiExtension.free_run_vsync_count++;
	return KMSTATUS_SUCCESS;
}

/* the end of a render: its native buffer is free, and it waits to be shown */
KMSTATUS kmiFLWCTRLEORCallBackFunc( void )
{
	if( !kmiFlowCTRLExtension.rendering ) {
		return KMSTATUS_SUCCESS;
	}
	kmiExtension.last_render_time[kmiExtension.last_render_time_next++] -= TMU0_TCNT;
	kmiExtension.last_render_time_next &= KM_MAX_RENDER_TIME - 1;
	kmiFlowCTRLExtension.rendering = FALSE;
	kmiFlowCTRLExtension.render->state = KMI_PACKET_WAIT_DISPLAY;
	kmiFLWCTRLUnLockNBuf( kmiFlowCTRLExtension.render->native_buffer );
	kmiFlowCTRLExtension.render->native_buffer = KMI_NO_BUFFER;
	kmiFLWCTRLRotateReadyQueue( FALSE );
	kmyRequestCallback( KM_CALL_RENDER_DONE );
	return KMSTATUS_SUCCESS;
}

/* the end of a scene's DMA: its vertex buffer is free, and it waits to be rendered */
KMSTATUS kmiFLWCTRLEOVCallBackFunc( void *context )
{
	KMIPACKET	*packet;
	KMDWORD	pass;

	if( ( packet = kmiFLWCTRLFindTopQueue() ) != NULL ) {
		pass = kmyGetDMAValue( context );
		kmiExtension.last_dma_time[pass] = kmiExtension.dma_start_time - TMU0_TCNT;
		kmyGetNativeBufferStatus( packet->native, &kmiExtension.native_status );
		do {
			if( packet->state == KMI_PACKET_DMA ) {
				kmiFLWCTRLUnLockVBuf( packet->vertex_buffer );
				packet->vertex_buffer = KMI_NO_BUFFER;
				packet->state = KMI_PACKET_WAIT_RENDER;
				break;
			}
		} while( ( packet = packet->next ) != NULL );
		kmiFLWCTRLRotateReadyQueue( FALSE );
		kmyRequestCallback( KM_CALL_VERTICES_SENT );
	}
	return KMSTATUS_SUCCESS;
}

/* kmBeginScene: a packet for the scene, with its vertex buffer (and, sent straight to the TA, its
   native buffer) locked, at the end of the queue */
KMSTATUS kmiFLWCTRLGetRenderPacket( KMVERTEXBUFFDESC *desc, KMDWORD latency )
{
	register KMIPACKET	*packet;
	KMIPACKET	*prev;
	KMDWORD	bank;
	register KMDWORD	native;
	KMDWORD	imask;

	while( ( packet = kmiFLWCTRLFindVacantQueue() ) == NULL ) {
		kmyRequestCallback( KM_CALL_WAITING );
	}
	bank = desc->list_state->bank;
	packet->vertex_buffer = KMI_NO_BUFFER;
	packet->native_buffer = KMI_NO_BUFFER;
	packet->frame_buffer = KMI_NO_BUFFER;
	kmiFlowCTRLExtension.latency_model = latency;
	if( latency == KM_LATENCYMODEL_3V ) {
		while( kmiFLWCTRLGetVBufLockStatus( bank ) ) {
			kmyRequestCallback( KM_CALL_WAITING );
		}
		kmiFLWCTRLLockVBuf( bank );
		packet->state = KMI_PACKET_VERTEX;
		packet->vertex_buffer = bank;
		if( kmiExtension.eor_time_out == 1 ) {
			kmiExtension.eor_time_out == 30;	/* a comparison: sets nothing */
		}
	} else {
		if( kmiExtension.eor_time_out == 1 && kmiExtension.vblank_transition ) {
			kmiExtension.eor_time_out == 30;	/* a comparison: sets nothing */
		}
		while( kmiFLWCTRLGetVBufLockStatus( bank ) ) {
			kmyRequestCallback( KM_CALL_WAITING );
		}
		kmiFLWCTRLLockVBuf( bank );
		packet->vertex_buffer = bank;
		while( ( native = kmiFLWCTRLFindFreeNBuf() ) == KMI_NO_BUFFER ) {
			kmyRequestCallback( KM_CALL_WAITING );
		}
		kmiFLWCTRLLockNBuf( native );
		packet->native_buffer = native;
		packet->native = kmiFlowCTRLExtension.native[native];
		packet->state = KMI_PACKET_DMA;
		kmySetupTA( packet->native );
	}
	imask = get_imask();
	set_imask( 15 );
	if( ( prev = kmiFLWCTRLFindTailQueue() ) != NULL ) {
		prev->next = packet;
		packet->prev = prev;
	} else {
		packet->prev = (KMIPACKET *)NULL;
	}
	packet->next = (KMIPACKET *)NULL;
	packet->id = kmiFlowCTRLExtension.next_packet_id & 0x7FFFFFFF;
	packet->used = TRUE;
	set_imask( imask );
	kmiFlowCTRLExtension.next_packet_id++;
	kmiFlowCTRLExtension.current = packet;
	return KMSTATUS_SUCCESS;
}

/* kmBeginPass: sent straight to the TA, a pass starts it (once the last pass's DMA is done) */
KMSTATUS kmiFLWCTRLStartPass( KMVERTEXBUFFDESC *desc )
{
	KMIPACKET	*packet;
	KMDWORD	pass;

	if( kmiFlowCTRLExtension.latency_model == KM_LATENCYMODEL_3V ) {
		return KMSTATUS_SUCCESS;
	}
	packet = kmiFlowCTRLExtension.current;
	pass = desc->list_state->pass;
	while( kmyQueryFinishDMA( kmiFlowCTRLExtension.last_dma_id ) != KMSTATUS_FINISH_DMA ) {
		kmyRequestCallback( KM_CALL_WAITING );
	}
	if( pass == 0 ) {
		return kmySetupTA( packet->native );
	} else {
		return kmyContinueTA( packet->native );
	}
}

/* keeps the largest list written, and fails if a list has run past its buffer */
KMSTATUS kmiFLWCTRLCheckVBufOverflow( KMVERTEXBUFFDESC *desc, KMIPACKET *packet, KMDWORD pass, KMDWORD list )
{
	KMDWORD	size;
	KMDWORD	used;

	if( kmiExtension.separated_vbuf ) {
		size = kmiExtension.vertex_buffer_size[pass][list];
		used = packet->dma_size[pass][list];
	} else {
		KMDWORD	i;

		/* the passes share the buffer: this pass has what the ones before left */
		size = 0;
		for( i = 0; i < pass; i++ ) {
			size += packet->dma_size[i][list];
		}
		used = size + packet->dma_size[pass][list];
		size = kmiExtension.vertex_buffer_size[0][list] - size;
	}
	if( used > kmiExtension.max_vertex_size[pass][list] ) {
		kmiExtension.max_vertex_size[pass][list] = used;
	}
	if( size < packet->dma_size[pass][list] ) {
		kmiExtension.fatal_error[0] = KM_FATAL_ERR_OVERFLW_VTXBUF;
		kmyRequestCallback( KM_CALL_FATAL );
	}
	return KMSTATUS_SUCCESS;
}

/* kmEndPass: each list's DMA, ended with an end of list; sent straight to the TA, the pass's
   lists are sent now, the direct list's by an end of list alone */
KMSTATUS kmiFLWCTRLFinalizePass( KMVERTEXBUFFDESC *desc )
{
	register KMDWORD	list;
	register KMIPACKET	*packet;
	KMDWORD	pass;
	KMDWORD	bank;
	void	*dma;
	KMDWORD	direct;
	KMDWORD	i;
	KMDWORD	*end;

	direct = desc->pass_info->direct_transfer_list;
	pass = desc->list_state->pass;
	bank = desc->list_state->bank;		/* not used */
	packet = kmiFlowCTRLExtension.current;
	packet->lists[pass] = 0;
	if( kmiFlowCTRLExtension.latency_model == KM_LATENCYMODEL_3V ) {
		list = 0;
	} else {
		list = direct;
		kmiExtension.dma_start_time = TMU0_TCNT;
	}
	for( i = 0; i < KM_MAX_DISPLAY_LIST; i++ ) {
		packet->dma_size[pass][list] = (KMDWORD)desc->current[list]
			- ( packet->dma_start[pass][list] = (KMDWORD)desc->buffer[desc->list_state->bank][pass].list[list] );
		if( kmiFlowCTRLExtension.latency_model == KM_LATENCYMODEL_3V || list != direct ) {
			kmiFLWCTRLCheckVBufOverflow( desc, packet, pass, list );
		}
		if( packet->dma_size[pass][list] ) {
			if( kmiFlowCTRLExtension.latency_model == KM_LATENCYMODEL_3V ) {
				end = SQ_ADDRESS( desc->current[list] );
				SQ_SET_AREA( desc->current[list] );
				*end = 0;
				prefetch( end );
				desc->current[list] += KMI_EOL_SIZE / sizeof( KMDWORD );
				packet->dma_size[pass][list] += KMI_EOL_SIZE;
				packet->lists[pass] |= 1 << list;
			} else {
				if( list != direct ) {
					end = SQ_ADDRESS( desc->current[list] );
					SQ_SET_AREA( desc->current[list] );
					*end = 0;
					prefetch( end );
					packet->dma_size[pass][list] += KMI_EOL_SIZE;
					packet->lists[pass] |= 1 << list;
				} else {
					packet->lists[pass] |= 1 << list;
					packet->dma_start[pass][list] = (KMDWORD)&kmiEOL;
					packet->dma_size[pass][list] = KMI_EOL_SIZE;
				}
				desc->current[list] += KMI_EOL_SIZE / sizeof( KMDWORD );
				if( pass != kmiFlowCTRLExtension.passes - 1 ) {
					while( ( dma = kmyGetDMAHANDLE( KMY_DMA_FOR_VERTICES ) ) == NULL ) {
						kmyRequestCallback( KM_CALL_WAITING );
					}
					kmySetTADMA( dma, packet->native, (void *)packet->dma_start[pass][list],
						packet->dma_size[pass][list], KMY_SEND_MORE, 1 << list );
					kmiFlowCTRLExtension.last_dma_id = kmyRequestDMA( dma );
				}
			}
		}
		list++;
		if( list >= KM_MAX_DISPLAY_LIST ) {
			list = 0;
		}
	}
	return KMSTATUS_SUCCESS;
}

Bool kmiFLWCTRLCheckFreeNBuf( void )
{
	if( kmiFlowCTRLExtension.latency_model == KM_LATENCYMODEL_3V ) {
		return TRUE;
	}
	if( kmiFLWCTRLFindFreeNBuf() == KMI_NO_BUFFER ) {
		return FALSE;
	}
	return TRUE;
}

/* kmRender: the scene is done; its last pass is sent now if it goes straight to the TA */
Sint32 kmiFLWCTRLLaunchPacket( KMDWORD type, Bool flip, Bool dither, KMSURFACEDESC *texture )
{
	register KMIPACKET	*packet;
	KMDWORD	i;
	KMDWORD	list;
	KMDWORD	last;
	KMDWORD	direct;
	void	*dma;

	packet = kmiFlowCTRLExtension.current;
	if( kmiExtension.vblank_transition && flip ) {
		packet->vblank_only = TRUE;
	} else {
		packet->vblank_only = FALSE;
	}
	packet->dither = dither;
	packet->render_type = type;
	packet->pixel_clip.x_min = kmiExtension.pixel_clip.x_min;
	packet->pixel_clip.x_max = kmiExtension.pixel_clip.x_max;
	packet->pixel_clip.y_min = kmiExtension.pixel_clip.y_min;
	packet->pixel_clip.y_max = kmiExtension.pixel_clip.y_max;
	packet->region_clip.x_min = kmiExtension.region_clip.x_min;
	packet->region_clip.x_max = kmiExtension.region_clip.x_max;
	packet->region_clip.y_min = kmiExtension.region_clip.y_min;
	packet->region_clip.y_max = kmiExtension.region_clip.y_max;
	if( type == KMI_TO_TEXTURE ) {
		packet->dest.texture = texture;
		flip = FALSE;
	}
	packet->dest_fb = kmiFlowCTRLExtension.next_fb;
	if( flip ) {
		packet->final_state = KMI_PACKET_DISPLAYED;
		kmiFlowCTRLExtension.next_fb++;
		if( kmiFlowCTRLExtension.next_fb >= kmiFlowCTRLExtension.frame_buffer_count ) {
			kmiFlowCTRLExtension.next_fb = 0;
		}
	} else {
		packet->final_state = KMI_PACKET_WAIT_DISPLAY;
	}
	packet->display_count = kmiExtension.vsync_count;
	if( kmiFlowCTRLExtension.latency_model == KM_LATENCYMODEL_3V ) {
		packet->state = KMI_PACKET_WAIT_DMA;
	} else {
		/* the last list with vertices, counting from the direct list */
		direct = kmiExtension.direct_transfer_list[kmiExtension.list.max_pass - 1];
		i = KM_MAX_DISPLAY_LIST;
		list = direct;
		while( i ) {
			if( packet->lists[kmiExtension.list.max_pass - 1] & ( 1 << list ) ) {
				last = list;
			}
			list = ( list + 1 ) % KM_MAX_DISPLAY_LIST;
			i--;
		}
		i = KM_MAX_DISPLAY_LIST;
		list = direct;
		while( i ) {
			if( packet->lists[kmiFlowCTRLExtension.passes - 1] & ( 1 << list ) ) {
				while( ( dma = kmyGetDMAHANDLE( KMY_DMA_FOR_VERTICES ) ) == NULL ) {
					kmyRequestCallback( KM_CALL_WAITING );
				}
				kmySetTADMA( dma, packet->native,
					(void *)packet->dma_start[kmiFlowCTRLExtension.passes - 1][list],
					packet->dma_size[kmiFlowCTRLExtension.passes - 1][list], KMY_SEND_MORE, 1 << list );
				if( list == last ) {
					kmySetDMACallback( dma, (KMCALLBACK)kmiFLWCTRLEOVCallBackFunc );
					kmySetDMAValue( dma, kmiFlowCTRLExtension.passes );
				}
				kmiFlowCTRLExtension.last_dma_id = kmyRequestDMA( dma );
			}
			list = ( list + 1 ) % KM_MAX_DISPLAY_LIST;
			i--;
		}
	}
	kmiFLWCTRLRotateReadyQueue( FALSE );
	return packet->id;
}

/* a packet at its last stage lets go of its buffers and leaves the queue (FALSE) */
Bool kmiFLWCTRLCheckFinishPacket( KMIPACKET *packet )
{
	KMIPACKET	*prev;
	KMIPACKET	*next;

	if( packet->state == packet->final_state ) {
		if( packet->vertex_buffer != KMI_NO_BUFFER ) {
			kmiFLWCTRLUnLockVBuf( packet->vertex_buffer );
		}
		if( packet->native_buffer != KMI_NO_BUFFER ) {
			kmiFLWCTRLUnLockNBuf( packet->native_buffer );
		}
		if( packet->frame_buffer != KMI_NO_BUFFER ) {
			kmiFLWCTRLUnLockFB( packet->frame_buffer );
		}
		packet->used = FALSE;
		prev = packet->prev;
		next = packet->next;
		if( prev != NULL ) {
			if( next != NULL ) {
				prev->next = next;
				next->prev = prev;
			} else {
				prev->next = NULL;
			}
		} else {
			if( next != NULL ) {
				next->prev = NULL;
			}
		}
		return FALSE;
	} else {
		return TRUE;
	}
}

/* a native buffer for the packet, and the DMA of all its passes' lists to the TA */
KMSTATUS kmiFLWCTRLStartDMAEntry( KMIPACKET *packet )
{
	KMDWORD	native;
	KMDWORD	pass;
	KMDWORD	list;
	Bool	first;
	void	*dma;
	KMDWORD	mode;
	KMDWORD	last;
	int	i;

	if( ( native = kmiFLWCTRLFindFreeNBuf() ) != KMI_NO_BUFFER ) {
		kmiFLWCTRLLockNBuf( native );
		packet->native = kmiFlowCTRLExtension.native[native];
		packet->native_buffer = native;
		packet->state = KMI_PACKET_DMA;
		for( i = KM_MAX_DISPLAY_LIST - 1; i >= 0; i-- ) {
			if( packet->lists[kmiFlowCTRLExtension.passes - 1] & ( 1 << i ) ) {
				last = i;
				break;
			}
		}
		for( pass = 0; pass < kmiFlowCTRLExtension.passes; pass++ ) {
			kmiExtension.dma_start_time = TMU0_TCNT;
			first = TRUE;
			for( list = 0; list < KM_MAX_DISPLAY_LIST; list++ ) {
				if( packet->lists[pass] & ( 1 << list ) ) {
					if( first ) {
						if( pass == 0 ) {
							mode = KMY_SEND_FIRST;
						} else {
							mode = KMY_SEND_NEXT_PASS;
						}
						first = FALSE;
					} else {
						mode = KMY_SEND_MORE;
					}
					dma = kmyGetDMAHANDLE( KMY_DMA_FOR_VERTICES );
					KM_CHECK( dma != NULL );
					kmySetTADMA( dma, packet->native, (void *)packet->dma_start[pass][list],
						packet->dma_size[pass][list], mode, 1 << list );
					if( pass == kmiFlowCTRLExtension.passes - 1 && list == last ) {
						kmySetDMACallback( dma, (KMCALLBACK)kmiFLWCTRLEOVCallBackFunc );
						kmySetDMAValue( dma, pass );
					}
					kmyRequestDMA( dma );
				}
			}
		}
	}
	return KMSTATUS_SUCCESS;
}

/* the region array of a render to a part of the screen: its tiles, by columns */
static void clip_tile_order( void *args )
{
	KMY_TILE_ORDER	*info = args;
	KMDWORD	width;
	KMDWORD	height;

	width = kmiExtension.current_region->x_max - kmiExtension.current_region->x_min + 1;
	height = kmiExtension.current_region->y_max - kmiExtension.current_region->y_min + 1;
	info->x = info->index / height + kmiExtension.current_region->x_min;
	info->y = info->index % height + kmiExtension.current_region->y_min;
	if( info->index == width * height - 1 ) {
		info->flags = KMY_RACALLBACK_FINAL_REGION;
	}
}

/* starts the packet's render, to its frame buffer once that is free, or to its texture */
KMSTATUS kmiFLWCTRLStartRenderEntry( KMIPACKET *packet )
{
	kmyUpdatePalette();
	kmyUpdateFogParameter();
	if( packet->render_type != KMI_TO_TEXTURE ) {
		if( kmiFlowCTRLExtension.frame_buffer_count == 1
			|| ( !kmiFLWCTRLGetFBLockStatus( packet->dest_fb ) && kmiFlowCTRLExtension.display_fb != packet->dest_fb ) ) {
			if( kmiExtension.eor_time_out == 1 ) {
				kmyResetRenderer();
			}
			packet->dest.fb = kmiFlowCTRLExtension.fb[packet->dest_fb];
			packet->frame_buffer = packet->dest_fb;
			if( kmiFlowCTRLExtension.frame_buffer_count != 1 ) {
				kmiFLWCTRLLockFB( packet->frame_buffer );
			}
			kmySetDitherMode( packet->native, packet->dither );
			kmySetPixelClippingX( packet->native, packet->pixel_clip.x_min, packet->pixel_clip.x_max - 1 );
			kmySetPixelClippingY( packet->native, packet->pixel_clip.y_min, packet->pixel_clip.y_max - 1 );
			if( packet->render_type == KMI_TO_FRAME_PART && kmiExtension.strip_buffer == FALSE ) {
				kmiExtension.current_region = &packet->region_clip;
				kmySetRegionArrayCallback( packet->native, clip_tile_order );
				kmyGenerateRegionArray( packet->native );
			}
			if( kmiExtension.strip_buffer && kmiExtension.vo_disabled ) {
				kmiExtension.vo_disabled = FALSE;
				kmyBlankScreen( FALSE );
			}
			kmiSetupRender( packet->native_buffer, packet->native );
			kmiExtension.last_render_time[kmiExtension.last_render_time_next] = TMU0_TCNT;
			if( kmiExtension.flicker_filter ) {
				packet->odd = kmyIsDisplayOddField();
				kmySetFlickerFilterMode( packet->native, packet->odd );
			}
			kmyStartRender( packet->native, packet->dest.fb );
			kmiFlowCTRLExtension.render = packet;
			kmiFlowCTRLExtension.rendering = TRUE;
			packet->state = KMI_PACKET_RENDER;
			kmiFlowCTRLExtension.render_time_out = kmiExtension.eor_time_out;
		}
	} else {
		KMSURFACEDESC	*texture;
		KMDWORD	width;

		if( kmiExtension.eor_time_out == 1 ) {
			kmyResetRenderer();
		}
		texture = packet->dest.texture;
		kmySetDitherMode( packet->native, packet->dither );
		kmySetPixelClippingX( packet->native, 0, texture->width - 1 );
		kmySetPixelClippingY( packet->native, 0, texture->height - 1 );
		kmiSetupRender( packet->native_buffer, packet->native );
		kmySetVirticalFilterMode( packet->native, KMY_VSCALE_1 );
		kmiExtension.last_render_time[kmiExtension.last_render_time_next] = TMU0_TCNT;
		if( texture->flags & KM_SURFACEFLAGS_STRIDE ) {
			width = kmiMiscParam.texture_stride_width;
		} else {
			width = texture->width;
		}
		kmyStartRenderTexture( packet->native, texture->surface, width );
		kmySetVirticalFilterMode( packet->native, kmiExtension.vertical_filter );
		kmiFlowCTRLExtension.render = packet;
		kmiFlowCTRLExtension.rendering = TRUE;
		packet->state = KMI_PACKET_RENDER;
		kmiFlowCTRLExtension.render_time_out = kmiExtension.eor_time_out + 10;
	}
	return KMSTATUS_SUCCESS;
}

/* shows the packet's frame buffer from the next vertical blank */
KMSTATUS kmiFLWCTRLStartDisplayEntry( KMIPACKET *packet )
{
	kmiFlowCTRLExtension.displaying = TRUE;
	kmiFlowCTRLExtension.display_count = packet->display_count;
	kmiFlowCTRLExtension.display = packet;
	kmiFlowCTRLExtension.display_fb = packet->dest_fb;
	packet->state = KMI_PACKET_DISPLAY;
	if( kmiExtension.flicker_filter ) {
		if( packet->odd == packet->dest_fb ) {
			kmySetDisplayFrameBuffer( kmiExtension.fb[0], kmiExtension.fb[1] );
		} else {
			kmySetDisplayFrameBuffer( kmiExtension.fb[1], kmiExtension.fb[0] );
		}
	} else {
		if( !kmiExtension.strip_buffer ) {
			kmySetDisplayFrameBuffer( packet->dest.fb, NULL );
		}
	}
	if( kmiExtension.vo_disabled ) {
		kmiExtension.vo_disabled = FALSE;
		kmyBlankScreen( FALSE );
	}
	return KMSTATUS_SUCCESS;
}

/* moves each waiting packet on to its next stage if it can; the display only in the vertical
   blank */
KMSTATUS kmiFLWCTRLRotateReadyQueue( Bool display )
{
	KMIPACKET	*packet;
	KMDWORD	imask;

	if( ( packet = kmiFLWCTRLFindTopQueue() ) == NULL ) {
		return KMSTATUS_SUCCESS;
	}
	imask = get_imask();
	set_imask( 15 );
	do {
		if( kmiFLWCTRLCheckFinishPacket( packet ) ) {
			if( !( packet->state & 1 ) ) {	/* waiting, not under way */
				switch( packet->state ) {
				case KMI_PACKET_WAIT_DMA:
					kmiFLWCTRLStartDMAEntry( packet );
					break;
				case KMI_PACKET_WAIT_RENDER:
					if( packet->vblank_only == FALSE || display == TRUE ) {
						if( !kmiFlowCTRLExtension.rendering ) {
							kmiFLWCTRLStartRenderEntry( packet );
						}
					}
					break;
				case KMI_PACKET_WAIT_DISPLAY:
					if( !kmiFlowCTRLExtension.displaying && display ) {
						kmiFLWCTRLStartDisplayEntry( packet );
					}
					break;
				}
			}
		}
	} while( ( packet = packet->next ) != NULL );
	set_imask( imask );
	return KMSTATUS_SUCCESS;
}
