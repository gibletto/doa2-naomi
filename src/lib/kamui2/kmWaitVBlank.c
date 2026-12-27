/* kmWaitVBlank: waits for the next vertical blank, by the count its interrupt keeps. */
#include "kmy.h"
#include "kmi.h"

KMSTATUS kmWaitVBlank( void )
{
	KMSTATUS	status;
	KMDWORD	count;
	KMDWORD	* volatile count_p;
	KMDWORD	tries;
	KMDWORD	* volatile tries_p;

	if( kmyGetInterruptLevel() == KMY_INT_NONE ) {
		count = kmiExtension.free_run_vsync_count;
		count_p = &kmiExtension.free_run_vsync_count;
		tries = 0x100000;
		tries_p = &tries;
		while( *count_p == count && *tries_p != 0 ) {
			kmyRequestCallback( KM_CALL_WAITING );
			( *tries_p )--;
		}
		if( *tries_p != 0 ) {
			status = KMSTATUS_SUCCESS;
		} else {
			status = KMSTATUS_ERROR;	/* timed out */
		}
	} else {
		status = KMSTATUS_SUCCESS;	/* in an interrupt, which the blank would wait for */
	}
	return status;
}
