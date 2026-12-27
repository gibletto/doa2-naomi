/* kmFreeTexture: gives a texture's video memory back. */
#include "kmy.h"
#include "kmtex.h"

KMSTATUS kmFreeTexture( KMSURFACEDESC *desc )
{
	KMSTATUS	status = KMSTATUS_SUCCESS;

	KM_CHECK( desc );
	if( ( desc->type & 0xFFFF ) == KM_SURFACETYPE_SMALLVQ_TEXTURE ) {
		kmyFreeSmallVQArea( kmtex_ConfirmSmallVQ( desc ), desc->surface );
	} else {
		status = kmyFreeArea( desc->surface );
	}
	return status;
}
