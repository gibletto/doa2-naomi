/* kmCreateTextureSurface: room in video memory for a texture. */
#include "kmy.h"
#include "kmi.h"
#include "kmtex.h"

KMSTATUS kmCreateTextureSurface( KMSURFACEDESC *desc, Sint32 width, Sint32 height, KMDWORD type )
{
	KMSTATUS	status;

	KM_CHECK( desc );
	KM_CHECK( width <= 1024 );
	KM_CHECK( width >= 8 );
	KM_CHECK( height <= 1024 );
	KM_CHECK( height >= 8 );
	status = kmtex_CheckTextureFormat( desc, width, height, type );
	if( status != KMSTATUS_SUCCESS ) {
		return status;
	}
	if( ( desc->type & 0xFFFF ) == KM_SURFACETYPE_SMALLVQ_TEXTURE ) {
		if( kmiExtension.align_texture_2kb ) {
			status = kmyAllocateSmallVQArea( KMY_TEXTURE_ON_2KB, kmtex_ConfirmSmallVQ( desc ), &desc->surface );
		} else {
			status = kmyAllocateSmallVQArea( 0, kmtex_ConfirmSmallVQ( desc ), &desc->surface );
		}
	} else {
		if( kmiExtension.align_texture_2kb ) {
			status = kmyAllocateArea( KMY_TEXTURE_ON_2KB, desc->size, &desc->surface );
		} else {
			status = kmyAllocateArea( 0, desc->size, &desc->surface );
		}
	}
	if( status == KMSTATUS_NOT_ENOUGH_MEMORY ) {
		kmyRequestCallback( KM_CALL_TEXTURES_FULL );
	}
	return status;
}
