/* km2cfg: kmSetSystemConfiguration, which lays out video memory, the vertex buffers and the frame
   buffers, and starts the flow control over them. */
#include "kmy.h"
#include "kmi.h"

KMSTATUS kmSetSystemConfiguration( KMSYSTEMCONFIGSTRUCT *config )
{
	KMSTATUS	status;
	KMDWORD	i;
	KMDWORD	pass;
	KMDWORD	list;

	status = kmiCheckSysConfigSetting( config );
	KM_CHECK( status == KMSTATUS_SUCCESS );
	if( config->flags & KM_CONFIGFLAG_ALIGN_TEXTURE_2K_BOUNDARY ) {
		kmiExtension.align_texture_2kb = TRUE;
	} else {
		kmiExtension.align_texture_2kb = FALSE;
	}
	status = kmyInitAllocator( kmiExtension.local_memory_size, config->texture_count, config->texture_work,
		config->small_vq_count, config->texture_work + config->texture_count * 24 / sizeof( KMDWORD ) );
	KM_CHECK( status == KMSTATUS_SUCCESS );
	if( config->flags & KM_CONFIGFLAG_NOWAIT_FINISH_TEXTUREDMA ) {
		kmyEnableASyncCopy( TRUE );
	} else {
		kmyEnableASyncCopy( FALSE );
	}
	if( config->flags & KM_CONFIGFLAG_ENABLE_STRIPBUFFER ) {
		kmiExtension.strip_buffer = TRUE;
		kmySetStripBuffer( TRUE, config->strip_buffer_height );
	} else {
		kmiExtension.strip_buffer = FALSE;
		kmySetStripBuffer( FALSE, 0 );
	}
	kmiFLWCTRLInitFLWControl();
	status = kmiCalculateWorkSize( config );
	KM_CHECK( status == KMSTATUS_SUCCESS );
	status = kmiSetNativeBufferInfo( config );
	KM_CHECK( status == KMSTATUS_SUCCESS );
	status = kmiAllocateFB( config );
	KM_CHECK( status == KMSTATUS_SUCCESS );
	status = kmiSetVertexBufferBase( config );
	KM_CHECK( status == KMSTATUS_SUCCESS );
	status = kmiInitVertexBufferDesc( config );
	KM_CHECK( status == KMSTATUS_SUCCESS );
	status = kmiSetFBSurfaceDesc( config );
	KM_CHECK( status == KMSTATUS_SUCCESS );
	kmiSetDisplayClipSize();
	for( i = 0; i < KM_MAX_NATIVE_BUFFER; i++ ) {
		kmiFlowCTRLExtension.native[i] = kmiExtension.native[i];
	}
	for( i = 0; i < config->frame_buffer_count; i++ ) {
		kmiFlowCTRLExtension.fb[i] = kmiExtension.fb[i];
		if( config->flags & KM_CONFIGFLAG_ENABLE_CLEAR_FRAMEBUFFER ) {
			kmyZeroMemory( (void *)( (KMDWORD)config->frame_buffers[i]->surface + VRAM_32BIT ),
				config->frame_buffers[i]->size );
		}
	}
	kmiExtension.eor_time_out = 30;
	kmiExtension.vsync_count = 0;
	kmiFlowCTRLExtension.vertex_buffer_count = config->vertex_bank_count;
	kmiFlowCTRLExtension.native_buffer_count = KM_MAX_NATIVE_BUFFER;
	kmiFlowCTRLExtension.frame_buffer_count = config->frame_buffer_count;
	kmiFlowCTRLExtension.passes = kmiExtension.list.max_pass;
	kmiExtension.render_time_out_count = 0;
	kmiExtension.obj_overflow_count = 0;
	kmiExtension.itp_overflow_count = 0;
	for( pass = 0; pass < KM_MAX_DISPLAY_LIST_PASS; pass++ ) {
		for( list = 0; list < KM_MAX_DISPLAY_LIST; list++ ) {
			kmiExtension.max_vertex_size[pass][list] = 0;
		}
	}
	if( kmiExtension.strip_buffer || kmiExtension.flicker_filter ) {
		kmySetDisplayFrameBuffer( kmiFlowCTRLExtension.fb[0], kmiFlowCTRLExtension.fb[1] );
	}
	kmiExtension.vo_disabled = TRUE;
	status = KMSTATUS_SUCCESS;
	return status;
}
