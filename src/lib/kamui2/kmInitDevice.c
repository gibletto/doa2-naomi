/* kmInitDevice: starts Kamui2 and the hardware under it. */
#include "kmy.h"
#include "kmi.h"

/* the line interrupt: passed on to the callback */
static Bool line_interrupt( void *irp, void *context )
{
	kmyRequestCallback( KM_CALL_LINE );
	return TRUE;
}

/* the fatal error callback, until the program sets its own */
static void ignore_fatal( void *data )
{
}

KMSTATUS kmInitDevice( KMDWORD device )
{
	KMSTATUS	status = KMSTATUS_SUCCESS;

	kmiExtension.device = device & 0xFFFF0000;
	kmiExtension.copyright = "KAMUI2 Copyright (C) NEC Corporation 1999 \nkamui2 Ver 16,2,6,0 Build:May 31 1999 12:09:33\n";
	kmiExtension.version = "16,2,6,0";
	if( kmiExtension.device == KM_NAOMI ) {
		kmiExtension.local_memory_size = 0x1000000;
	} else {
		kmiExtension.local_memory_size = 0x800000;
	}
	kmyInitializeDriver();
	kmyInitializeCallback();
	kmyRegisterCallback( KM_CALL_FATAL, ignore_fatal, kmiExtension.fatal_error );
	kmyInitializeHardware( device );
	kmyInitializeFog();
	kmiExtension.tile_clip.y_max = 15;
	kmiExtension.tile_clip.x_max = 40;
	kmiExtension.tile_clip.y_min = 0;
	kmiExtension.tile_clip.x_min = 0;
	kmyInitializeInterrupt();
	kmyConnectInterrupt( KMY_INT_LINE, line_interrupt, NULL );
	kmyInitDMADevice();
	kmyEnableInterrupt();
	kmyInitializeTA( &kmiExtension.ta );
	kmiExtension.free_run_vsync_count = 0;
	return status;
}
