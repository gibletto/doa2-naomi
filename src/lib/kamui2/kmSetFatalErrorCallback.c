/* kmSetFatalErrorCallback: the call for a fatal error of the hardware. */
#include "kmy.h"
#include "kmi.h"

KMSTATUS kmSetFatalErrorCallback( KMCALLBACK func, void *data )
{
	return kmyRegisterCallback( KM_CALL_FATAL, func, kmiExtension.fatal_error );
}
