/* kmBeginScene: starts a scene, first bringing the native buffers up to the display's settings. */
#include "kmy.h"
#include "kmi.h"

#define KM_MAX_NATIVE_BUFFER	2

KMSTATUS kmBeginScene( KMSYSTEMCONFIGSTRUCT *config )
{
	KMSTATUS	status;

	if( config->flags & KM_CONFIGFLAG_ENABLE_2V_LATENCY ) {
		while( kmQueryFinishLastTextureDMA() != KMSTATUS_SUCCESS )
			;
	}
	if( ( kmiExtension.list.flags & KM_VERTEX_LIST_MASK_SCENE_STATE ) == KM_VERTEX_LIST_BEFORE_BEGINING_SCENE ) {
		kmiExtension.list.flags &= ~KM_VERTEX_LIST_MASK_SCENE_STATE;
		kmiExtension.list.flags |= KM_VERTEX_LIST_UNDERCONSTRUCT_SCENE;
		if( kmiExtension.update ) {
			Sint32	i;
			void	*native;
			Sint32	width;
			Sint32	height;

			while( kmiQueryFinishAllPacket() != KMSTATUS_SUCCESS )
				;
			if( kmiExtension.update & KMI_UPDATE_TILES ) {
				for( i = 0; i < KM_MAX_NATIVE_BUFFER; i++ ) {
					kmyGetDisplayRegionSize( kmiExtension.display_mode, &width, &height, kmiExtension.antialias );
					kmySetPassDepth( kmiExtension.native[i], width, height, config->pass_depth );
					kmyCreateRegionArray( kmiExtension.native[i] );
					kmySetBGPlane( kmiExtension.native[i] );
				}
			}
			if( kmiExtension.update & KMI_UPDATE_FILTER ) {
				for( i = 0; i < KM_MAX_NATIVE_BUFFER; i++ ) {
					native = kmiExtension.native[i];
					kmyEnableHolizontalScaler( native, kmiExtension.antialias );
					kmySetVirticalFilterMode( native, kmiExtension.vertical_filter );
				}
			}
			kmiExtension.update = 0;
		}
		kmiExtension.list.list_type = 0;
		kmiExtension.list.pass = 0;
		config->buffer_desc->pass_info = &config->pass[0];
		kmiExtension.latency_model = KM_LATENCYMODEL_3V;
		if( config->flags & KM_CONFIGFLAG_ENABLE_2V_LATENCY ) {
			kmiExtension.latency_model = KM_LATENCYMODEL_2V;
			if( config->flags & KM_CONFIGFLAG_NOWAIT_FINISH_TEXTUREDMA ) {
				config->buffer_desc->list_state->flags |= KM_VERTEX_LIST_SUPRESS_TEXTURE_DMA;
			}
		} else {
			config->buffer_desc->list_state->flags &= ~KM_VERTEX_LIST_SUPRESS_TEXTURE_DMA;
		}
		if( config != NULL ) {
			if( !( config->flags & KM_CONFIGFLAG_NOWAITVSYNC ) ) {
				kmiExtension.vblank_transition = TRUE;
			} else {
				kmiExtension.vblank_transition = FALSE;
			}
		}
		status = kmiFLWCTRLGetRenderPacket( config->buffer_desc, kmiExtension.latency_model );
		KM_CHECK( status == KMSTATUS_SUCCESS );
	} else {
		KM_CHECK( 0 );
		status = KMSTATUS_ERROR;
	}
	return status;
}
