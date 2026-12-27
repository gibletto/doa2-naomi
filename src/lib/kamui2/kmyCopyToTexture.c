/* kmyCopyToTexture: copies to video memory, by DMA where it can (32-byte aligned, interrupts
   enabled and asynchronous copies allowed), else by the CPU. */
#include "kmy.h"

#define get_imask()	_builtin_get_imask()

KMSTATUS kmyCopyToTexture( void *dst, void *src, KMDWORD size, KMCALLBACK func )
{
	void	*dma;
	KMDWORD	dma_size;
	Sint32	id;
	unsigned long	imask;

	KMY_CHECK( size );
	if( size == 0 ) {
		return KMSTATUS_ERROR;
	}
	imask = get_imask();
	if( ( (KMDWORD)dst & 0x1F ) == 0 && ( (KMDWORD)src & 0x1F ) == 0 && imask == 0
			&& kmyIsEnabledASyncCopy() ) {
		dma_size = size & ~0x1F;
		if( dma_size ) {
			if( kmyGetInterruptLevel() == KMY_INT_NONE ) {
				while( ( dma = kmyGetDMAHANDLE( KMY_DMA_FOR_TEXTURES ) ) == NULL ) {
				}
			} else {
				/* in an interrupt's callback: no DMA free, so the CPU copies */
				if( ( dma = kmyGetDMAHANDLE( KMY_DMA_FOR_TEXTURES ) ) == NULL ) {
					kmyMemCopy( (void *)( VRAM_64BIT + (KMDWORD)dst ), src, size );
					if( func != NULL ) {
						/* the callback is not called on this path */
					}
					return KMSTATUS_SUCCESS;
				}
			}
			kmySetTextureDMA( dma, (KMDWORD *)dst, (KMDWORD *)src, dma_size );
			if( func != NULL ) {
				kmySetDMACallback( dma, func );
			}
			id = kmyRequestDMA( dma );
			kmyPVR2Extension.async_copy_id = id;
		}
		/* the rest, under 32 bytes */
		if( size & 0x1F ) {
			kmyMemCopy( (KMDWORD *)( VRAM_64BIT + (KMDWORD)dst + dma_size ),
				(KMDWORD *)( (KMDWORD)src + dma_size ), size & 0x1F );
		}
		/* with no callback, wait for the DMA */
		if( func == NULL && kmyGetInterruptLevel() == KMY_INT_NONE && !kmyIsEnabledASyncCopy() ) {
			while( kmyQueryFinishDMA( id ) != KMSTATUS_FINISH_DMA ) {
			}
		}
	} else {
		kmyMemCopy( (void *)( VRAM_64BIT + (KMDWORD)dst ), src, size );
		if( func != NULL ) {
			/* nor on this one */
		}
	}
	return KMSTATUS_SUCCESS;
}
