/* Stage 26's own routines, which nothing calls: the stage table gives stage 26 stage 16's. */
#include "types.h"
#include "stg.h"

void stg26_init( Sint32 slot )
{
	STG_LIGHT_INIT( 0.7f, 0, 0x1260, 1.0f, 1.0f, 1.0f ) ;
}

void stg26_main( Sint32 slot )
{
	stg_light_put() ;
}
