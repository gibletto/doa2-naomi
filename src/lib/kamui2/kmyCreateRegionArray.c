/* kmyCreateRegionArray: lays out a native buffer's object lists and writes its region array, the
   list of tiles and their lists the ISP walks. */
#include "kmy.h"

/* a list's object pointer block, by its mode in alloc_ctrl: in words */
static const KMDWORD block_words[4] = { 0, 8, 16, 32 };

/* a list of a pass, as it is laid out */
typedef struct KMYOPBSTATE {
	KMDWORD	empty;				/* KMY_EMPTY_LIST if the pass has no such list */
	KMDWORD	base;				/* the first tile's block */
	KMDWORD	size;				/* a tile's block, in bytes */
} KMYOPBSTATE;

typedef struct KMYOPBINFO {
	KMYREGION	cell;
	KMYOPBSTATE	state[KM_MAX_DISPLAY_LIST];
} KMYOPBINFO;

/* writes each tile's entry for each pass, in the order the frame's callback gives the tiles */
KMSTATUS kmyGenerateRegionArray( void *native )
{
	KMYFRAME	*frame;
	KMY_BUFFER_MAP	*param;
	Sint32	i, j, k;
	KMDWORD	offset;
	KMDWORD	max_index;
	KMDWORD	index;
	KMDWORD	mode;
	KMYOPBINFO	opb_info[KMY_MAX_PASS_DEPTH];
	KMYOPBINFO	*info;
	KMYREGION	*cell;
	KMYREGION	region[KMY_MAX_PASS_DEPTH];
	KMYOPBSTATE	*state;
	KMY_TILE_ORDER	callback;

	frame = (KMYFRAME *)native;
	param = &frame->native;
	max_index = frame->region_width * frame->region_height;
	for( i = 0; i < frame->pass_depth; i++ ) {
		KMDWORD	alloc;

		alloc = param->pass[i].alloc_ctrl;
		info = &opb_info[i];
		cell = &opb_info[i].cell;
		cell->header = alloc & 0x7F000000;
		offset = 0;
		for( j = 0; j < KM_MAX_DISPLAY_LIST; j++ ) {
			state = &info->state[j];
			mode = ( alloc >> ( j * 4 ) ) & 3;
			state->base = param->pass[i].ol_base + offset;
			state->size = block_words[mode] * sizeof( KMDWORD );
			offset += state->size * max_index;
			if( mode == KMY_BLOCK_NONE ) {
				state->empty = KMY_EMPTY_LIST;
			} else {
				state->empty = 0;
			}
		}
	}
	callback.width = frame->region_width;
	callback.height = frame->region_height;
	for( i = 0; i < max_index; i++ ) {
		KMDWORD	place;

		callback.index = i;
		callback.empty = FALSE;
		callback.flags = 0;
		if( i == max_index - 1 ) {
			callback.flags |= KMY_RACALLBACK_FINAL_REGION;
		}
		frame->callback( &callback );
		place = ( ( callback.y & 0x3F ) << 8 ) | ( ( callback.x & 0x3F ) << 2 );
		index = callback.width * callback.y + callback.x;
		for( j = 0; j < frame->pass_depth; j++ ) {
			info = &opb_info[j];
			cell = &opb_info[j].cell;
			region[j].header = cell->header | place;
			for( k = 0; k < KM_MAX_DISPLAY_LIST; k++ ) {
				KMDWORD	empty;

				state = &opb_info[j].state[k];
				if( callback.empty != TRUE ) {
					empty = state->empty;
				} else {
					empty = KMY_EMPTY_LIST;
				}
				region[j].list[k] = empty | state->base + index * state->size;
			}
			/* kmyUseAnotherList's sharing of lists */
			if( frame->native.pass[j].alloc_ctrl & KMY_OPAQUE_MOD_FROM_TRANS ) {
				region[j].list[KM_OPAQUE_MODIFIER] = region[j].list[KM_TRANS_MODIFIER];
			}
			if( frame->native.pass[j].alloc_ctrl & KMY_TRANS_MOD_FROM_OPAQUE ) {
				region[j].list[KM_TRANS_MODIFIER] = region[j].list[KM_OPAQUE_MODIFIER];
			}
			if( frame->native.pass[j].alloc_ctrl & KMY_PUNCH_FROM_TRANS ) {
				region[j].list[KM_PUNCHTHROUGH_POLYGON] = region[j].list[KM_TRANS_POLYGON];
			}
			/* and of the pass before's */
			if( j > 0 ) {
				if( frame->native.pass[j].alloc_ctrl & KMY_OPAQUE_MOD_FROM_LAST ) {
					region[j].list[KM_OPAQUE_MODIFIER] = region[j - 1].list[KM_OPAQUE_MODIFIER];
				}
				if( frame->native.pass[j].alloc_ctrl & KMY_TRANS_MOD_FROM_LAST ) {
					region[j].list[KM_TRANS_MODIFIER] = region[j - 1].list[KM_TRANS_MODIFIER];
				}
			}
		}
		if( callback.flags & KMY_RACALLBACK_FINAL_REGION ) {
			break;
		}
		kmyCopyToFrameBuffer( (void *)( param->region_array_base + i * sizeof( KMYREGION ) * frame->pass_depth ),
			region, sizeof( KMYREGION ) * frame->pass_depth );
	}
	region[frame->pass_depth - 1].header |= KMY_REGION_LAST;
	kmyCopyToFrameBuffer( (void *)( param->region_array_base + callback.index * sizeof( KMYREGION ) * frame->pass_depth ),
		region, sizeof( KMYREGION ) * frame->pass_depth );
	/* no return value: kmyCreateRegionArray ignores it */
}

/* places the object lists and the parameters in the buffer, by the passes' block sizes, then writes the array; an
   error if they don't fit */
KMSTATUS kmyCreateRegionArray( void *native )
{
	KMYFRAME	*frame;
	KMY_BUFFER_MAP	*param;
	KMDWORD	opb_total;
	KMDWORD	opb_pass[KMY_MAX_PASS_DEPTH];
	KMDWORD	opb_size;
	KMDWORD	offset;
	KMDWORD	param_size;
	KMDWORD	region_count;
	KMDWORD	region_size;
	KMDWORD	alloc;
	Sint32	i;

	if( kmyiCheckNativeHandle( native ) == FALSE ) {
		return KMSTATUS_ERROR;
	}
	frame = (KMYFRAME *)native;
	param = &frame->native;
	if( frame->pass_depth == 0 || frame->pass_depth > KMY_MAX_PASS_DEPTH ) {
		return KMSTATUS_ERROR;
	}
	opb_total = 0;
	region_count = frame->region_width * frame->region_height;
	region_size = ( region_count * sizeof( KMYREGION ) ) * frame->pass_depth;
	for( i = 0; i < frame->pass_depth; i++ ) {
		alloc = frame->native.pass[i].alloc_ctrl;
		opb_size = block_words[KMY_OPB_MODE( alloc, KM_OPAQUE_POLYGON )]
			+ block_words[KMY_OPB_MODE( alloc, KM_OPAQUE_MODIFIER )]
			+ block_words[KMY_OPB_MODE( alloc, KM_TRANS_POLYGON )]
			+ block_words[KMY_OPB_MODE( alloc, KM_TRANS_MODIFIER )]
			+ block_words[KMY_OPB_MODE( alloc, KM_PUNCHTHROUGH_POLYGON )];
		opb_size *= region_count * sizeof( KMDWORD );
		opb_pass[i] = opb_size;
		opb_total += opb_size;
	}
	if( opb_total + region_size > param->size ) {
		return KMSTATUS_ERROR;
	}
	param_size = ( ( param->size - ( opb_total + region_size ) ) / 4 ) * 3;
	param->object_list_base = ( param->region_array_base - opb_total - KMY_BGPLANE_GAP ) & ~0x7F;
	param->object_list_limit = ( param->base + param_size ) & ~0x1F;
	param->ta_next_opb_init = param->object_list_base;
	param->param_limit = param->object_list_limit - KMY_PARAM_OPB_GAP;
	frame->render->isp_backgnd_t = frame->render->isp_backgnd_t & 0xFF000000
		| ( param->bg_plane_base - param->param_base ) << 1;
	offset = 0;
	for( i = 0; i < frame->pass_depth; i++ ) {
		param->pass[i].ol_base = param->object_list_base + offset;
		offset += opb_pass[i];
	}
	kmyGenerateRegionArray( native );
	return KMSTATUS_SUCCESS;
}
