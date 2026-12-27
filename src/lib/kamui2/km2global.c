/* km2global: kmSetWaitVsyncCount, how many vertical blanks a scene is shown for. */
#include "kmy.h"
#include "kmi.h"

/* A count of 0 or less also stops the wait for the end of a render after that many interrupts. */
KMSTATUS kmSetWaitVsyncCount( Sint32 count )
{
	if( count <= 0 ) {
		count = -count;
		kmiExtension.eor_time_out = count + 1;
	}
	kmiExtension.vsync_count = count - 1;
	return KMSTATUS_SUCCESS;
}
