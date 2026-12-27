/* Stage 6: a single model. Stages 30 to 40 use it too. */
#include "types.h"
#include "sega.h"
#include "modelobj.h"
#include "stg.h"
#include "light.h"

#define OBJ_FLOOR	4		/* a flat square; the four before it are not drawn */

void stg06_init( Sint32 slot )
{
	STG_LIGHT_INIT( 0.7f, 0, 0x1000, 1.0f, 1.0f, 1.0f ) ;
	nlSetBackColorZ( 0x4000, 0x4000, 0x2000, 1000000.0f ) ;
}

void stg06_main( Sint32 slot )
{
	nlObjPutSetFadeColor( stg_fade.r, stg_fade.g, stg_fade.b ) ;
	AMBIENT_PUT( stg_ambient ) ;
	STG_LIGHT_TURN() ;
	nlTranslate( 0.0f, 1.0f, 0.0f ) ;
	nlObjPut( stg_obj[slot][OBJ_FLOOR] ) ;
}
