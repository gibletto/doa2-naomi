/* kmEndScene: ends the scene, and waits for the frame it is shown in unless told not to. */
#include "kmy.h"
#include "kmi.h"

KMSTATUS kmEndScene( KMSYSTEMCONFIGSTRUCT *config )
{
	KMSTATUS	status = KMSTATUS_SUCCESS;

	kmiExtension.list.flags &= ~KM_VERTEX_LIST_MASK_SCENE_STATE;
	kmiExtension.list.flags |= KM_VERTEX_LIST_BEFORE_BEGINING_SCENE;
	if( config != NULL ) {
		if( !( config->flags & KM_CONFIGFLAG_NOWAITVSYNC ) && !kmiExtension.skip_wait_vsync ) {
			kmWaitVBlank();
			if( !kmiFLWCTRLCheckFreeNBuf() ) {
				kmWaitVBlank();
			}
		}
	}
	return status;
}
