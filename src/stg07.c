/* Stage 7: a single model. */
#include "types.h"
#include "sega.h"
#include "modelobj.h"
#include "stg.h"
#include "light.h"

void stg07_init( Sint32 slot )
{
	STG_LIGHT_INIT( 0.7f, 0, 0x1000, 1.0f, 1.0f, 1.0f ) ;
}

void stg07_main( Sint32 slot )
{
	nlObjPutSetFadeColor( stg_fade.r, stg_fade.g, stg_fade.b ) ;
	AMBIENT_PUT( stg_ambient ) ;
	STG_LIGHT_TURN() ;
	nlTranslate( 0.0f, 1.0f, 0.0f ) ;
	nlObjPut( stg_obj[slot][0] ) ;
}
