/* kmEndPass: ends a pass, and sets where the next pass's lists start: after this pass's, or in the
   next bank, for the list sent straight to the TA under the 2V latency. */
#include "kmy.h"
#include "kmi.h"

/* the address that sends what is written straight to the tile accelerator */
#define KMI_TA_DIRECT	( (KMDWORD *)0x10000000 )

KMSTATUS kmEndPass( KMVERTEXBUFFDESC *desc )
{
	KMSTATUS	status;
	KMDWORD	previous;
	KMDWORD	pass;
	KMDWORD	list;

	status = kmiFLWCTRLFinalizePass( desc );
	previous = desc->list_state->pass;
	desc->list_state->pass++;
	desc->pass_info++;
	pass = desc->list_state->pass;
	if( !kmiExtension.separated_vbuf ) {
		if( pass < desc->list_state->max_pass ) {
			for( list = 0; list < KM_MAX_DISPLAY_LIST; list++ ) {
				if( kmiFlowCTRLExtension.latency_model == KM_LATENCYMODEL_2V ) {
					if( list == kmiExtension.direct_transfer_list[pass] ) {
						if( pass < KM_MAX_DISPLAY_LIST_PASS - 1 ) {
							if( list != kmiExtension.direct_transfer_list[previous] ) {
								kmiExtension.bank[kmiExtension.list.bank].pass[pass + 1].list[list]
									= kmiExtension.current[previous].list[list];
							} else {
								kmiExtension.bank[kmiExtension.list.bank].pass[pass + 1].list[list]
									= kmiExtension.bank[kmiExtension.list.bank].pass[pass].list[list];
							}
						}
						kmiExtension.bank[kmiExtension.list.bank].pass[pass].list[list] = KMI_TA_DIRECT;
					} else {
						if( list != kmiExtension.direct_transfer_list[previous] ) {
							kmiExtension.bank[kmiExtension.list.bank].pass[pass].list[list]
								= kmiExtension.current[previous].list[list];
						}
					}
				} else {
					kmiExtension.bank[kmiExtension.list.bank].pass[pass].list[list]
						= kmiExtension.current[previous].list[list];
				}
			}
		}
	}
	if( desc->list_state->flags & KM_VERTEX_LIST_SUPRESS_TEXTURE_DMA ) {
		kmyEnableASyncCopy( TRUE );
	}
	return status;
}
