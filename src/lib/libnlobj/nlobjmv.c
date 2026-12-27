/* libnlobj: models drawn as shadow volumes (modifier volumes), and how they are drawn. */
#include "nlobjput.h"
#include "../libnaomi/nlreg.h"

/* the store queues' two destination registers, and the TA's area */
#define QACR0	( *( Uint32 * )CCN_QACR0 )
#define QACR1	( *( Uint32 * )CCN_QACR1 )
#define QACR_TA	0x0C

#define PCW_USER_CLIP	0x00030000
#define PCW_VOLUME	0x818C0000	/* an opaque modifier volume */

#define CULL_NONE	0
#define CULL_MODEL	( -1 )		/* as the model's own groups have it */

#define ISP_VOLUME_SHIFT	29

Sint32 nl_objputmv_mode;
Sint32 nl_objputmv_closing_mode;

void nlObjPutMvSetMode( Sint32 mode );
void nlObjPutMvSetClosingMode( Sint32 mode );
void nlObjPutMvSub( NLOBJ *obj, Sint32 culling );

void nlObjPutMvInit( Sint32 intensity )
{
	kmSetCheapShadowMode( intensity );
	nlObjPutMvSetMode( 1 );
	nlObjPutMvSetClosingMode( 1 );
}

void nlObjPutMvSetIntensity( Sint32 intensity )
{
	kmSetCheapShadowMode( intensity );
}

/* how a volume counts: 2 leaves out what is inside, anything else (1) takes it */
void nlObjPutMvSetMode( Sint32 mode )
{
	if( mode != 2 ) mode = 1;
	nl_objputmv_mode = mode << ISP_VOLUME_SHIFT;
}

Sint32 nlObjPutMvGetMode( void )
{
	return nl_objputmv_mode >> ISP_VOLUME_SHIFT;
}

/* -1, or 1 for the assembler to close the volume */
void nlObjPutMvSetClosingMode( Sint32 mode )
{
	if( mode != -1 ) mode = 1;
	nl_objputmv_closing_mode = mode;
}

Sint32 nlObjPutMvGetClosingMode( void )
{
	return nl_objputmv_closing_mode;
}

void nlObjPutMvClosedVolume( NLOBJ *obj )
{
	nlMakeModelProjectMatrix( 0.0f, 0.0f );
	nlObjPutMvSub( obj, CULL_NONE );
}

void nlObjPutMvOpenedVolume( NLOBJ *obj )
{
	nlMakeModelProjectMatrix( 0.0f, 0.0f );
	nlObjPutMvSub( obj, CULL_MODEL );
}

void nlObjPutMvClosedVolumeUseViewMatrix( NLOBJ *obj )
{
	nlMakeModelViewProjectMatrix( 0.0f, 0.0f );
	nlObjPutMvSub( obj, CULL_NONE );
}

void nlObjPutMvOpenedVolumeUseViewMatrix( NLOBJ *obj )
{
	nlMakeModelViewProjectMatrix( 0.0f, 0.0f );
	nlObjPutMvSub( obj, CULL_MODEL );
}

void nlObjPutMvSub( NLOBJ *obj, Sint32 culling )
{
	Uint32 pcw = obj->mesh.pcw;

	if( obj->flag >= 0 && pcw != 0 ){
		QACR0 = QACR_TA;
		QACR1 = QACR_TA;
		nlPushMatrix( 0 );
		nlLoadRechangeMatrix( &nl_projConvMat );
		nlMultiMatrix( &nl_projectMatrix );
		NL_OBJPUT_PARAM[0] = ( ( pcw | nl_or_GP ) & PCW_USER_CLIP ) | PCW_VOLUME;
		NL_OBJPUT_PARAM[1] = 0;
		NL_OBJPUT_PARAM[2] = nl_objputmv_mode;
		nlObjPutMVAsm( obj, NL_OBJPUT_PARAM, culling, nl_objputmv_closing_mode );
		nlPopMatrix( 1 );
	}
}
