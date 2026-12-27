/* kmloadtexture_rom: loads a texture into video memory like Kamui2's kmLoadTexture, from the ROM
   board's memory or, when a user's callback has read it, from the main memory. */
#include "nl_tex.h"

#define get_imask()	_builtin_get_imask()

#define SURFACE_SMALLVQ	3	/* a surface type: VQ with a small codebook */

/* the bits of a surface's flags that say how its texels are laid out */
#define SURFACE_MIPMAP		0x80000000
#define SURFACE_VQ			0x40000000
#define SURFACE_NOT_TWIDDLED	0x04000000
#define SURFACE_PALETTIZED	0x00008000

#define VQ_CODEBOOK		2048	/* the bytes a codebook takes in video memory */
#define VRAM_64BIT		0xA4000000
#define DMA_NORMAL		1		/* a priority */
#define KM_FINISH_DMA	0x101	/* a status */

typedef void ( *KMDMACALLBACK )( void *arg );

/* the bytes of a codebook and of the texels, by the texture's size */
extern const Uint32 kmtex_CodebookSize[];
extern const Uint32 kmtex_CodebookSizeMM[];
extern const Uint32 kmtex_MapSize2[];
extern const Uint32 kmtex_VQsize[];
extern const Uint32 kmtex_VQMMsize[];

/* the part of Kamui2's state this module changes */
typedef struct KMY_COPY_STATE {
	Uint32	unk_00[6];
	Sint32	async_copy_id;	/* the last copy's DMA */
} KMY_COPY_STATE;

extern KMY_COPY_STATE kmyPVR2Extension;

extern Sint32 kmtex_GetTextureLevel( Uint32 width, Uint32 height );
extern Bool kmyIsEnabledASyncCopy( void );
extern Sint32 kmyGetInterruptLevel( void );
extern void *kmyGetDMAHANDLE( Sint32 priority );
extern void kmySetTextureDMA( void *dma, Uint32 *dst, Uint32 *src, Uint32 size );
extern void kmySetLocal64DMA( void *dma, Uint32 *dst, Uint32 *src, Uint32 size, Uint32 mode );
extern void kmySetDMACallback( void *dma, KMDMACALLBACK func );
extern Sint32 kmyRequestDMA( void *dma );
extern Uint32 kmyQueryFinishDMA( Sint32 id );
extern void kmyMemCopy( void *dst, const void *src, Uint32 size );

static void load_vq_texture( void *surface, void *src, Uint32 width, Uint32 flags );
static Uint32 copy_to_texture( void *dst, void *src, Uint32 size, KMDMACALLBACK func );

Sint32 kmLoadTextureRom( KMSURFACEDESC *desc, void *src )
{
	Sint32	level;

	if( ( desc->SurfaceType & 0xFFFF ) == SURFACE_SMALLVQ ){
		load_vq_texture( desc->pSurface, src, desc->USize, desc->fSurfaceFlags );
	}else if( !( desc->fSurfaceFlags & SURFACE_NOT_TWIDDLED ) && ( desc->fSurfaceFlags & SURFACE_MIPMAP )
			&& !( desc->fSurfaceFlags & SURFACE_VQ ) && !( desc->fSurfaceFlags & SURFACE_PALETTIZED ) ){
		level = kmtex_GetTextureLevel( desc->USize, desc->USize );
		copy_to_texture( desc->pSurface + 1, src, kmtex_MapSize2[level] + 4, NULL );
	}else{
		copy_to_texture( desc->pSurface, src, desc->dwTextureSize, NULL );
	}
	return 0;
}

/* a VQ texture with a small codebook: the codebook and the map are apart in video memory */
static void load_vq_texture( void *surface, void *src, Uint32 width, Uint32 flags )
{
	Sint32	level;
	Uint32	codebook;
	Uint32	map;
	Uint8	*d, *s;

	s = src;
	d = surface;
	level = kmtex_GetTextureLevel( width, width );
	if( flags & SURFACE_MIPMAP ){
		codebook = kmtex_CodebookSizeMM[level];
		map = kmtex_VQMMsize[level] + 10;
	}else{
		codebook = kmtex_CodebookSize[level];
		map = kmtex_VQsize[level];
	}
	copy_to_texture( d, s, codebook, NULL );
	s += codebook;
	d += VQ_CODEBOOK;
	copy_to_texture( d, s, map, NULL );
}

/* Kamui2's kmyCopyToTexture, with a choice of DMA: copies by DMA where it can (32-byte aligned,
   interrupts enabled and asynchronous copies allowed), else by the CPU */
static Uint32 copy_to_texture( void *dst, void *src, Uint32 size, KMDMACALLBACK func )
{
	void	*dma;
	Uint32	dma_size;
	Sint32	id;
	unsigned long	imask;

	if( size == 0 ){
		return 0xEEEE;
	}
	imask = get_imask();
	if( ( (Uint32)dst & 0x1F ) == 0 && ( (Uint32)src & 0x1F ) == 0 && imask == 0
			&& kmyIsEnabledASyncCopy() ){
		dma_size = size & ~0x1F;
		if( dma_size ){
			if( kmyGetInterruptLevel() == 0 ){
				while( ( dma = kmyGetDMAHANDLE( DMA_NORMAL ) ) == NULL ){
				}
			}else{
				/* in an interrupt's callback: no DMA free, so the CPU copies */
				if( ( dma = kmyGetDMAHANDLE( DMA_NORMAL ) ) == NULL ){
					kmyMemCopy( (void *)( VRAM_64BIT + (Uint32)dst ), src, size );
					if( func != NULL ){
						/* the callback is not called on this path */
					}
					return 0;
				}
			}
			if( nl_tex_load_user_callback == NULL ){
				kmySetTextureDMA( dma, (Uint32 *)dst, (Uint32 *)src, dma_size );
			}else{
				kmySetLocal64DMA( dma, (Uint32 *)dst, (Uint32 *)src, dma_size, 0 );
			}
			if( func != NULL ){
				kmySetDMACallback( dma, func );
			}
			id = kmyRequestDMA( dma );
			kmyPVR2Extension.async_copy_id = id;
		}
		/* the rest, under 32 bytes */
		if( size & 0x1F ){
			kmyMemCopy( (Uint32 *)( VRAM_64BIT + (Uint32)dst + dma_size ),
				(Uint32 *)( (Uint32)src + dma_size ), size & 0x1F );
		}
		/* with no callback, wait for the DMA */
		if( func == NULL && kmyGetInterruptLevel() == 0 && !kmyIsEnabledASyncCopy() ){
			while( kmyQueryFinishDMA( id ) != KM_FINISH_DMA ){
			}
		}
	}else{
		kmyMemCopy( (void *)( VRAM_64BIT + (Uint32)dst ), src, size );
		if( func != NULL ){
			/* nor on this one */
		}
	}
	return 0;
}
