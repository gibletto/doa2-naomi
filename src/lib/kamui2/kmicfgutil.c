/* kmicfgutil: kmSetSystemConfiguration's steps: the video memory shared out, the frame buffers,
   the native buffers and their passes, and the vertex buffers' lists. */
#include "kmy.h"
#include "kmi.h"

/* allocates the two native buffers, and gives each pass its lists' block sizes, sorting and shared lists */
KMSTATUS kmiSetNativeBufferInfo( KMSYSTEMCONFIGSTRUCT *config )
{
	KMSTATUS	status;
	KMDWORD	i, pass, list;
	KMDWORD	*native_addr[2];
	KMDWORD	opb_mode[KM_MAX_DISPLAY_LIST];
	KMDWORD	pass_info;
	Sint32	width, height;

	for( i = 0; i < KM_MAX_NATIVE_BUFFER; i++ ) {
		kmiExtension.native[i] = NULL;
	}
	status = kmyAllocateNativeCommandBuffer( kmiExtension.native_memory_size / KM_MAX_NATIVE_BUFFER,
		&native_addr[0], &native_addr[1] );
	if( status != KMSTATUS_SUCCESS ) {
		return status;
	}
	for( i = 0; i < KM_MAX_NATIVE_BUFFER; i++ ) {
		kmyRegisterNativeBuffer( kmiExtension.ta, &kmiExtension.native[i], (KMDWORD)native_addr[i],
			kmiExtension.native_memory_size / KM_MAX_NATIVE_BUFFER, kmiExtension.antialias );
		if( !( config->flags & KM_CONFIGFLAG_ENABLE_STRIPBUFFER ) ) {
			kmySetRegionArrayCallback( kmiExtension.native[i], kmiVRightArray );
		} else {
			kmySetRegionArrayCallback( kmiExtension.native[i], kmiHolizontalStripBufferArray );
		}
		kmyGetDisplayRegionSize( kmiExtension.display_mode, &width, &height, kmiExtension.antialias );
		kmySetPassDepth( kmiExtension.native[i], width, height, config->pass_depth );
		for( pass = 0; pass < config->pass_depth; pass++ ) {
			for( list = 0; list < KM_MAX_DISPLAY_LIST; list++ ) {
				if( config->pass[pass].buffer_size[list] == 0.0f ) {
					/* a list sent straight to the TA has no buffer, but its full object lists */
					if( ( config->flags & KM_CONFIGFLAG_ENABLE_2V_LATENCY )
						&& config->pass[pass].direct_transfer_list == list ) {
						opb_mode[list] = KMY_BLOCK_32;
					} else {
						opb_mode[list] = KMY_BLOCK_NONE;
					}
				} else {
					switch( list ) {
					case KM_OPAQUE_POLYGON:
					case KM_PUNCHTHROUGH_POLYGON:
					case KM_TRANS_POLYGON:
						if( config->pass[pass].buffer_size[list] > 50.0f ) {
							opb_mode[list] = KMY_BLOCK_32;
						} else {
							opb_mode[list] = KMY_BLOCK_16;
						}
						break;
					default:
						opb_mode[list] = KMY_BLOCK_8;	/* the modifier volumes */
						break;
					}
				}
			}
			kmyGeneratePassInfo( &pass_info, opb_mode[KM_OPAQUE_POLYGON], opb_mode[KM_OPAQUE_MODIFIER],
				opb_mode[KM_TRANS_POLYGON], opb_mode[KM_TRANS_MODIFIER], opb_mode[KM_PUNCHTHROUGH_POLYGON] );
			if( pass != 0 ) {
				kmyDisablePassInfoZClear( &pass_info );
			} else {
				kmyEnablePassInfoZClear( &pass_info );
			}
			if( config->pass[pass].region_array_flag & KM_PASSINFO_PRESORT ) {
				kmyEnablePassInfoPreSort( &pass_info );
			} else {
				kmyDisablePassInfoPreSort( &pass_info );
			}
			if( config->pass[pass].region_array_flag & KM_PASSINFO_USE_ANOTHERLIST ) {
				if( config->pass[pass].region_array_flag & KM_PASSINFO_UA_TRMOD_AS_OPMOD ) {
					if( opb_mode[KM_TRANS_MODIFIER] != KMY_BLOCK_NONE ) {
						kmyUseAnotherList( &pass_info, KM_OPAQUE_MODIFIER );
					}
				} else if( config->pass[pass].region_array_flag & KM_PASSINFO_UA_OPMOD_AS_TRMOD ) {
					if( opb_mode[KM_OPAQUE_MODIFIER] != KMY_BLOCK_NONE ) {
						kmyUseAnotherList( &pass_info, KM_TRANS_MODIFIER );
					}
				}
				if( config->pass[pass].region_array_flag & KM_PASSINFO_UA_DISCADING_TRANSPOLY ) {
					if( opb_mode[KM_PUNCHTHROUGH_POLYGON] != KMY_BLOCK_NONE ) {
						kmyUseAnotherList( &pass_info, KM_PUNCHTHROUGH_POLYGON );
					}
				}
			}
			kmySetPassInfo( kmiExtension.native[i], pass, pass_info );
		}
		kmyCreateRegionArray( kmiExtension.native[i] );
		kmyInitializeBGPlane( kmiExtension.native[i] );
	}
	if( kmiExtension.strip_buffer ) {
		for( i = 0; i < KM_MAX_NATIVE_BUFFER; i++ ) {
			kmySetVirticalFilterMode( kmiExtension.native[i], KMY_VSCALE_1 );
		}
	}
	return KMSTATUS_SUCCESS;
}

#define ZERO_SHARES( ratio ) \
	for( list = 0; list < KM_MAX_DISPLAY_LIST; list++ ) { \
		ratio[list] = 0.0f; \
	}

/* shares the vertex buffer out among the banks and lists, by each list's percentage: pass by pass if each has a buffer
   of its own, else by the mean over the passes. A list sent straight to the TA gets the store queue's address */
KMSTATUS kmiSetVertexBufferBase( KMSYSTEMCONFIGSTRUCT *config )
{
	KMVERTEXBUFFDESC	*desc;
	KMDWORD	bank, pass, list;
	KMDWORD	base;
	KMDWORD	size;
	Float	ratio[KM_MAX_DISPLAY_LIST];

	desc = config->buffer_desc;
	kmiExtension.list.max_pass = config->pass_depth;
	base = (KMDWORD)config->vertex_buffer;
	size = config->vertex_buffer_size;
	base = ( base + 0x1F ) & ~0x1F;
	size = size - ( base & 0x1F );
	if( config->flags & KM_CONFIGFLAG_ENABLE_2V_LATENCY ) {
		kmiExtension.max_bank = desc->max_bank = 1;
	} else {
		kmiExtension.max_bank = desc->max_bank = config->vertex_bank_count;
		size = size / config->vertex_bank_count;
		size = size & ~0x1F;
	}
	for( bank = 0; bank < kmiExtension.max_bank; bank++ ) {
		kmiExtension.bases[bank] = &kmiExtension.bank[bank].pass[0];
		for( pass = 0; pass < config->pass_depth; pass++ ) {
			for( list = 0; list < KM_MAX_DISPLAY_LIST; list++ ) {
				kmiExtension.bank[bank].pass[pass].list[list] = (KMDWORD *)0;
			}
		}
	}
	if( config->flags & KM_CONFIGFLAG_SEPARATE_EACH_PASS ) {
		kmiExtension.separated_vbuf = TRUE;
		for( pass = 0; pass < config->pass_depth; pass++ ) {
			kmiExtension.direct_transfer_list[pass] = config->pass[pass].direct_transfer_list;
			ZERO_SHARES( ratio );
			for( list = 0; list < KM_MAX_DISPLAY_LIST; list++ ) {
				if( config->flags & KM_CONFIGFLAG_ENABLE_2V_LATENCY ) {
					if( config->pass[pass].direct_transfer_list != list ) {
						ratio[list] = config->pass[pass].buffer_size[list];
					}
				} else {
					ratio[list] = config->pass[pass].buffer_size[list];
				}
			}
			base = (KMDWORD)config->pass[pass].vertex_buffer;
			size = config->pass[pass].vertex_buffer_size;
			if( !( config->flags & KM_CONFIGFLAG_ENABLE_2V_LATENCY ) ) {
				size = size / config->vertex_bank_count;
			}
			size = size & ~0x1F;
			for( list = 0; list < KM_MAX_DISPLAY_LIST; list++ ) {
				kmiExtension.vertex_buffer_size[pass][list]
					= (KMDWORD)( ratio[list] * (Float)size / 100.0f ) & ~0x1F;
			}
			for( bank = 0; bank < kmiExtension.max_bank; bank++ ) {
				for( list = 0; list < KM_MAX_DISPLAY_LIST; list++ ) {
					if( ( config->flags & KM_CONFIGFLAG_ENABLE_2V_LATENCY )
						&& list == config->pass[pass].direct_transfer_list ) {
						kmiExtension.bank[bank].pass[pass].list[list] = (KMDWORD *)KMI_SQ_ADDRESS;
					} else {
						kmiExtension.bank[bank].pass[pass].list[list] = (KMDWORD *)base;
						base += kmiExtension.vertex_buffer_size[pass][list];
					}
				}
			}
			for( list = 0; list < KM_MAX_DISPLAY_LIST; list++ ) {
				kmiExtension.current[pass].list[list] = kmiExtension.bank[0].pass[pass].list[list];
			}
		}
	} else {
		kmiExtension.separated_vbuf = FALSE;
		ZERO_SHARES( ratio );
		for( pass = 0; pass < config->pass_depth; pass++ ) {
			kmiExtension.direct_transfer_list[pass] = config->pass[pass].direct_transfer_list;
			for( list = 0; list < KM_MAX_DISPLAY_LIST; list++ ) {
				if( config->flags & KM_CONFIGFLAG_ENABLE_2V_LATENCY ) {
					if( config->pass[pass].direct_transfer_list != list ) {
						ratio[list] += config->pass[pass].buffer_size[list];
					}
				} else {
					ratio[list] += config->pass[pass].buffer_size[list];
				}
			}
		}
		for( list = 0; list < KM_MAX_DISPLAY_LIST; list++ ) {
			ratio[list] = ratio[list] / (Float)config->pass_depth;
		}
		for( bank = 0; bank < kmiExtension.max_bank; bank++ ) {
			for( list = 0; list < KM_MAX_DISPLAY_LIST; list++ ) {
				KMDWORD	list_size;

				if( ( config->flags & KM_CONFIGFLAG_ENABLE_2V_LATENCY )
					&& config->pass[0].direct_transfer_list == list ) {
					kmiExtension.bank[bank].pass[0].list[list] = (KMDWORD *)KMI_SQ_ADDRESS;
					kmiExtension.bank[bank].pass[1].list[list] = (KMDWORD *)base;
					list_size = (KMDWORD)( ratio[list] * (Float)size / 100.0f ) & ~0x1F;
					kmiExtension.vertex_buffer_size[0][list] = list_size;
					base += list_size;
				} else {
					kmiExtension.bank[bank].pass[0].list[list] = (KMDWORD *)base;
					list_size = (KMDWORD)( ratio[list] * (Float)size / 100.0f ) & ~0x1F;
					kmiExtension.vertex_buffer_size[0][list] = list_size;
					base += list_size;
				}
			}
		}
		for( list = 0; list < KM_MAX_DISPLAY_LIST; list++ ) {
			kmiExtension.current[0].list[list] = kmiExtension.bank[0].pass[0].list[list];
		}
	}
	return KMSTATUS_SUCCESS;
}

KMSTATUS kmiSetDisplayClipSize( void )
{
	kmiExtension.pixel_clip.x_min = 0;
	kmiExtension.pixel_clip.y_min = 0;
	kmyGetDisplayParametersInfo( KMY_ASK_FB_WIDTH, (void *)NULL, (KMDWORD *)&kmiExtension.pixel_clip.x_max );
	kmyGetDisplayParametersInfo( KMY_ASK_FB_HEIGHT, (void *)NULL, (KMDWORD *)&kmiExtension.pixel_clip.y_max );
	if( kmiExtension.antialias ) {
		kmiExtension.pixel_clip.y_max -= 1;
	}
	return KMSTATUS_SUCCESS;
}

/* the video memory: the frame buffers (in pairs) and the textures, and the rest for the native
   buffers */
KMSTATUS kmiCalculateWorkSize( KMSYSTEMCONFIGSTRUCT *config )
{
	kmiExtension.texture_memory_size = config->texture_memory_size;
	kmiExtension.frame_buffer_memory_size = kmyGetFrameBufferSize( kmiExtension.bpp )
		* ( ( config->frame_buffer_count + 1 ) & ~1 );
	if( kmiExtension.texture_memory_size + kmiExtension.frame_buffer_memory_size >= kmiExtension.local_memory_size ) {
		kmiExtension.texture_memory_size = kmiExtension.local_memory_size - kmiExtension.frame_buffer_memory_size
			- KMI_NATIVE_RESERVE;
	}
	kmiExtension.native_memory_size = kmiExtension.local_memory_size
		- ( kmiExtension.frame_buffer_memory_size + kmiExtension.texture_memory_size );
	return KMSTATUS_SUCCESS;
}

KMSTATUS kmiAllocateFB( KMSYSTEMCONFIGSTRUCT *config )
{
	KMDWORD	fb_size;
	KMDWORD	*fb1, *fb2;

	fb_size = kmyGetFrameBufferSize( kmiExtension.bpp );
	kmyAllocateFrameBuffer( fb_size, &fb1, &fb2 );
	kmyReleaseFrameBufferHandle( kmiExtension.fb[0] );
	kmyReleaseFrameBufferHandle( kmiExtension.fb[1] );
	kmiExtension.fb[0] = kmyGetFrameBufferHandle( fb1 );
	kmiExtension.fb[1] = kmyGetFrameBufferHandle( fb2 );
	config->frame_buffers[0]->surface = fb1;
	config->frame_buffers[0]->size = fb_size;
	if( config->frame_buffer_count > 1 ) {
		config->frame_buffers[1]->surface = fb2;
		config->frame_buffers[1]->size = fb_size;
	}
	if( !( config->flags & KM_CONFIGFLAG_ENABLE_STRIPBUFFER ) ) {
		if( config->frame_buffer_count > 2 ) {
			/* a third and a fourth */
			kmyAllocateFrameBuffer( fb_size, &fb1, &fb2 );
			kmyReleaseFrameBufferHandle( kmiExtension.fb[2] );
			kmyReleaseFrameBufferHandle( kmiExtension.fb[3] );
			kmiExtension.fb[2] = kmyGetFrameBufferHandle( fb1 );
			kmiExtension.fb[3] = kmyGetFrameBufferHandle( fb2 );
			config->frame_buffers[2]->surface = fb1;
			config->frame_buffers[2]->size = fb_size;
			if( config->frame_buffer_count > 3 ) {
				config->frame_buffers[3]->surface = fb2;
				config->frame_buffers[3]->size = fb_size;
			}
		}
	}
	return KMSTATUS_SUCCESS;
}

KMSTATUS kmiInitVertexBufferDesc( KMSYSTEMCONFIGSTRUCT *config )
{
	KMDWORD	global_param;
	KMVERTEXBUFFDESC	*desc;

	desc = config->buffer_desc;
	kmiExtension.list.bank = 0;
	kmiExtension.list.vertex_type = 0;
	kmiExtension.list.global_param_size = 0;
	kmiExtension.list.pass = 0;
	kmiExtension.list.list_type = KM_OPAQUE_POLYGON;
	kmiExtension.list.flags = 0;
	desc->current = (KMDWORD **)&kmiExtension.current[0];
	desc->first_pass = (KMDWORD **)&kmiExtension.current[0];
	global_param = (KMDWORD)&kmiExtension.global_param[8];
	desc->global_param = (KMDWORD *)( global_param & ~0x1F );
	desc->list_state = &kmiExtension.list;
	desc->buffer = kmiExtension.bases;
	desc->pass_info = &config->pass[0];
	return KMSTATUS_SUCCESS;
}

KMSTATUS kmiSetFBSurfaceDesc( KMSYSTEMCONFIGSTRUCT *config )
{
	KMDWORD	i;
	KMDWORD	count;
	KMSURFACEDESC	*desc;
	const int	bit_depth[] = { KM_BITDEPTH_16, KM_BITDEPTH_16, KM_BITDEPTH_16, KM_BITDEPTH_16,
		KM_BITDEPTH_24, KM_BITDEPTH_32 };

	if( config->flags & KM_CONFIGFLAG_ENABLE_STRIPBUFFER ) {
		count = 2;
	} else {
		count = config->frame_buffer_count;
	}
	for( i = 0; i < count; i++ ) {
		desc = config->frame_buffers[i];
		desc->type = KM_SURFACETYPE_FRAMEBUFFER;
		desc->pixel_format = kmiExtension.bpp;
		desc->bit_depth = bit_depth[kmiExtension.bpp];
		desc->flags = 0;
		if( kmiExtension.strip_buffer ) {
			desc->flags |= KM_SURFACEFLAGS_STRIPBUFFER;
		}
		kmyGetDisplayParametersInfo( KMY_ASK_FB_WIDTH, NULL, &desc->width );
		kmyGetDisplayParametersInfo( KMY_ASK_FB_HEIGHT, NULL, &desc->height );
	}
	return KMSTATUS_SUCCESS;
}

/* the strip buffer and the flicker filter need two frame buffers, flipped at the vertical blank */
KMSTATUS kmiCheckSysConfigSetting( KMSYSTEMCONFIGSTRUCT *config )
{
	if( ( config->flags & KM_CONFIGFLAG_ENABLE_STRIPBUFFER ) || kmiExtension.flicker_filter ) {
		if( config->frame_buffer_count != 2 ) {
			KM_CHECK( 0 );
			return KMSTATUS_ERROR;
		}
		if( config->flags & KM_CONFIGFLAG_NOWAITVSYNC ) {
			KM_CHECK( 0 );
			return KMSTATUS_ERROR;
		}
	}
	return KMSTATUS_SUCCESS;
}
