/* kmyGetDefaultFilterMode: the scalers that suit a display mode. */
#include "kmy.h"

KMSTATUS kmyGetDefaultFilterMode( KMDISPLAYMODE mode, Bool antialias, Bool *use_antialias, Sint32 *filter )
{
	KMY_CHECK( use_antialias );
	KMY_CHECK( filter );
	*use_antialias = antialias;
	if( antialias ) {
		if( mode & KM_DSPMODE_HEIGHT_480 ) {
			if( ( mode & ~( KM_PAL | KM_DSPMODE_WIDTH_640 ) ) == KM_DSPMODE_HEIGHT_480 ) {
				*filter = KMY_VSCALE_NO_FLICKER;
			} else {
				*filter = KMY_VSCALE_1_TV;
			}
		} else {
			*filter = KMY_VSCALE_ANTIALIAS;
		}
	} else {
		if( mode & KM_VGA ) {
			*filter = KMY_VSCALE_1;
		} else {
			if( ( mode & ~( KM_VGA | KM_PAL | KM_DSPMODE_WIDTH_640 ) ) == KM_DSPMODE_HEIGHT_480 ) {
				*filter = KMY_VSCALE_NO_FLICKER;
			} else {
				*filter = KMY_VSCALE_1_TV;
			}
		}
	}
	return KMSTATUS_SUCCESS;
}
