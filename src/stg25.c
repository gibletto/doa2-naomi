/* Stage 25's own routines, which nothing calls: the stage table gives stage 25 stage 0's. */
#include "types.h"
#include "stg.h"

void stg25_init( Sint32 slot )
{
	STG_LIGHT_INIT( 0.7f, 0, 0x1250, 1.0f, 1.0f, 1.0f ) ;
}

void stg25_main( Sint32 slot )
{
	stg_light_put() ;
}
