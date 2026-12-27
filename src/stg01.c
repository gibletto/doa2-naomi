/* Stage 1's own routines, which nothing calls: the stage table gives stage 1 stage 15's. */
#include "types.h"
#include "sega.h"
#include "stg.h"

void stg01_init( Sint32 slot )
{
	STG_LIGHT_INIT( 0.7f, 0, 0x1000, 1.0f, 1.0f, 1.0f ) ;
}

void stg01_main( Sint32 slot )
{
	nlObjPutSetFadeColor( stg_fade.r, stg_fade.g, stg_fade.b ) ;
	nlObjPutSetGlobalAmbience( stg_ambient ) ;
	STG_LIGHT_TURN() ;
}
