/* kmyObject: the Darkness layer's driver object, the list of its devices (the TA, the display, the
   palette, the fog), and the layer's copyright and version. */
#include "kmy.h"

static KMSTATUS devices_start( KMY_DRIVER *driver )
{
	KMY_DEVICE	*device;

	KMY_CHECK( driver );
	device = driver->device;
	while( device != NULL ) {
		if( device->initialize != NULL ) {
			/* each device is initialized as it is added */
		}
		device = device->next;
	}
	return KMSTATUS_SUCCESS;
}

static KMSTATUS devices_stop( KMY_DRIVER *driver )
{
	KMY_DEVICE	*device;

	KMY_CHECK( driver );
	device = driver->device;
	while( device != NULL ) {
		if( device->unload != NULL ) {
			device->unload( device );
		}
		device = device->next;
	}
	return KMSTATUS_SUCCESS;
}

static Bool device_is_added( KMY_DRIVER *driver, KMY_DEVICE *target, void *context )
{
	KMY_DEVICE	*device;
	Bool	found;

	KMY_CHECK( driver );
	KMY_CHECK( target );
	device = driver->device;
	found = FALSE;
	while( device != NULL ) {
		if( device == target ) {
			if( device != NULL ) {
				if( device->extension == context ) {
					found = TRUE;
				}
			}
		}
		device = device->next;
	}
	return found;
}

static KMSTATUS device_add( KMY_DRIVER *driver, KMY_DEVICE *device, void *context )
{
	KMSTATUS	status;
	KMY_DEVICE	*next;

	KMY_CHECK( driver );
	KMY_CHECK( device );
	if( !device_is_added( driver, device, context ) ) {
		device->driver = driver;
		next = driver->device;
		driver->device = device;
		device->next = next;
		device->extension = context;
		if( device->initialize != NULL ) {
			device->initialize( device );
		}
		status = KMSTATUS_SUCCESS;
	} else {
		status = KMSTATUS_ERROR;
	}
	return status;
}

KMSTATUS kmyiInitializeDriverObject( KMY_DRIVER *driver, KMY_CREDITS *extension )
{
	KMY_CHECK( driver );
	driver->extension = extension;
	driver->initialize = devices_start;
	driver->unload = devices_stop;
	driver->device = NULL;
	driver->add_device = device_add;
	extension->copyright = "KAMUI-Darkness Copyright (C) NEC Corporation 1999 \n"
		"kmdk Ver 1,2,6,0 Build:May 31 1999 12:07:17\n";
	extension->version = "1,2,6,0";
	return KMSTATUS_SUCCESS;
}
