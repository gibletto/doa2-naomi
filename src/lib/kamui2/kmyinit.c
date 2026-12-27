/* kmyinit: the Darkness driver's devices, and the graphics chip set up from reset. */
#include "kmy.h"

extern void *memset( void *s, int c, unsigned long n );

KMSTATUS kmyiUnloadPVR2Hardware( KMY_DEVICE *device )
{
	KMYPVR2	*extension;

	extension = (KMYPVR2 *)device->extension;
	if( extension != NULL ) {
		extension->async_copy_id = 0;
		extension->async_copy = FALSE;
	}
	return KMSTATUS_SUCCESS;
}

KMSTATUS kmyiInitializePVR2Hardware( KMY_DEVICE *device )
{
	KMYPVR2	*extension;

	extension = (KMYPVR2 *)device->extension;
	if( extension != NULL ) {
		extension->async_copy_id = 0;
		extension->async_copy = FALSE;
	}
	return KMSTATUS_SUCCESS;
}

KMSTATUS kmyInitializeDriver( void )
{
	kmyiInitializeDriverObject( (KMY_DRIVER *)&kmyDarknessObject, (KMY_CREDITS *)&kmyDarknessExtension );
	kmyDisplayDevice.initialize = (KMYDEVICEFUNC)kmiInitializeDisplayModule;
	kmyDarknessObject.add_device( (KMY_DRIVER *)&kmyDarknessObject, (KMY_DEVICE *)&kmyDisplayDevice,
		(void *)&kmyDisplayExtension );
	kmyPVR2Device.initialize = kmyiInitializePVR2Hardware;
	kmyDarknessObject.add_device( (KMY_DRIVER *)&kmyDarknessObject, (KMY_DEVICE *)&kmyPVR2Device,
		(void *)&kmyPVR2Extension );
	return KMSTATUS_SUCCESS;
}

KMSTATUS kmyUnloadDevice( void )
{
	if( kmyDarknessObject.unload != NULL ) {
		kmyDarknessObject.unload( (KMY_DRIVER *)&kmyDarknessObject );
	}
	memset( (void *)&kmyDarknessObject, 0, sizeof( kmyDarknessObject ) );
	return KMSTATUS_SUCCESS;
}

#define ONE_FRAME_TIME	( 20 * 1000 * 100 / 128 )			/* 20ms, in the timer's ticks */

/* waits for the display to pass line 0, if it is running (else for no more than a frame) */
static KMSTATUS wait_frame_top( void )
{
	KMDWORD	status;
	KMDWORD	start;
	Bool	timeout;

	start = TMU0_TCNT;
	timeout = TRUE;
	while( start - TMU0_TCNT < ONE_FRAME_TIME ) {
		status = kmiReadRegister( REG_SPG_STATUS );
		if( ( status & SPG_STATUS_LINE ) != 0 ) {
			timeout = FALSE;
			break;
		}
	}
	if( !timeout ) {
		while( start - TMU0_TCNT < ONE_FRAME_TIME ) {
			status = kmiReadRegister( REG_SPG_STATUS );
			if( ( status & SPG_STATUS_LINE ) == 0 ) {
				timeout = FALSE;
				break;
			}
		}
	}
	return KMSTATUS_SUCCESS;
}

/* finds which chip and system bus it runs on, sets the memory and the drawing registers up with the picture off, and
   clears the video memory. It stops for ever on the first chip */
KMSTATUS kmyInitializeHardware( KMDWORD type )
{
	KMSTATUS	status = KMSTATUS_SUCCESS;
	KMDWORD	sdram_cfg;
	KMDWORD	spansort_cfg;
	KMDWORD	id;
	KMDWORD	revision;
	KMDWORD	sb_revision;
	KMDWORD	isp_feed_cfg;
	KMDWORD	device;

	sdram_cfg = 0x0DD18957;
	isp_feed_cfg = 0;
	device = type & 0xFFFF0000;
	kmyPVR2Extension.device = device;

	/* which chip */
	id = kmiReadRegister( REG_CHIP_ID );
	revision = kmiReadRegister( REG_REVISION );
	kmyPVR2Extension.core = KMY_CORE_FIRST;
	if( id != CHIP_ID ) {
		kmyPVR2Extension.core = KMY_CORE_FIRST;
	} else if( revision == CHIP_REVISION_FIRST ) {
		kmyPVR2Extension.core = KMY_CORE_FIRST;
	} else {
		if( revision >= CHIP_REVISION_SECOND ) {
			kmyPVR2Extension.core = KMY_CORE_SECOND;
			isp_feed_cfg = ( 0x200 << 14 ) | ( 0x40 << 4 ) | ( 1 << 3 );
			if( device == KM_DREAMCAST ) {
				sdram_cfg = 0x15D1C951;
			} else {
				sdram_cfg = 0x15D1C955;
			}
		}
	}
	sb_revision = SB_REVISION;
	kmyPVR2Extension.sb_revision = sb_revision;
	switch( sb_revision ) {
	case 0:
		kmyPVR2Extension.caps = 0;
		spansort_cfg = 0;
		break;
	case 1:
		kmyPVR2Extension.caps = KMY_CAP_FROM_1;
		spansort_cfg = 0;
		break;
	case 2:
		kmyPVR2Extension.caps = KMY_CAP_FROM_1
			| KMY_CAP_FROM_2;
		spansort_cfg = 0x101;
		break;
	case 4:
	case 5:
	case 6:
		kmyPVR2Extension.caps = KMY_CAP_FROM_1
			| KMY_CAP_FROM_4D
			| KMY_CAP_FROM_4C
			| KMY_CAP_FROM_4B
			| KMY_CAP_FROM_2
			| KMY_CAP_FROM_4A
			| KMY_CAP_4_TO_8;
		spansort_cfg = 0x10101;
		break;
	case 8:
		kmyPVR2Extension.caps = KMY_CAP_FROM_1
			| KMY_CAP_FROM_4D
			| KMY_CAP_FROM_4C
			| KMY_CAP_FROM_4B
			| KMY_CAP_FROM_2
			| KMY_CAP_FROM_4A
			| KMY_CAP_4_TO_8;
		spansort_cfg = 0x101;
		break;
	case 9:
		kmyPVR2Extension.caps = KMY_CAP_FROM_1
			| KMY_CAP_FROM_4D
			| KMY_CAP_FROM_4C
			| KMY_CAP_FROM_4B
			| KMY_CAP_FROM_2
			| KMY_CAP_FROM_4A;
		spansort_cfg = 0x101;
		break;
	default:
		kmyPVR2Extension.caps = KMY_CAP_FROM_1
			| KMY_CAP_FROM_4D
			| KMY_CAP_FROM_4C
			| KMY_CAP_FROM_4B
			| KMY_CAP_FROM_2
			| KMY_CAP_FROM_4A;
		spansort_cfg = 0x101;
		break;
	}

	/* the memory, out of reset */
	kmiWriteRegister( REG_SDRAM_CFG, sdram_cfg );
	kmiWriteRegister( REG_SDRAM_REFRESH, 0x20 );
	kmiWriteRegister( REG_SOFTRESET, 0 );
	kmiWriteRegister( REG_TEXT_CONTROL, 3 );
	kmiWriteRegister( REG_FB_W_CTRL, 9 );

	/* the picture off, at the top of a frame so the change shows no noise */
	wait_frame_top();
	kmiWriteRegister( REG_FB_R_CTRL, kmiReadRegister( REG_FB_R_CTRL ) & ( 1 << 23 ) );
	kmiWriteRegister( REG_FB_R_SIZE, 0 );
	kmiWriteRegister( REG_FB_X_CLIP, 0x02800000 );
	kmiWriteRegister( REG_FB_Y_CLIP, 0x01E00000 );
	if( kmyPVR2Extension.core == KMY_CORE_SECOND ) {
		kmiWriteRegister( REG_FB_BURSTCTRL, 0x00093F39 );
		kmiWriteRegister( REG_ISP_FEED_CFG, isp_feed_cfg );
	} else {
		kmiWriteRegister( REG_FB_BURSTCTRL, 0x00092039 );
	}
	kmiWriteRegister( REG_FB_W_LINESTRIDE, 0xA0 );
	kmiWriteRegister( REG_FPU_SHAD_SCALE, 0 );
	kmiWriteRegister( REG_FPU_CULL_VAL, 0x3F800000 );
	kmiWriteRegister( REG_FPU_PERP_VAL, 0 );
	kmiWriteRegister( REG_SPANSORT_CFG, spansort_cfg );
	kmiWriteRegister( REG_FOG_COL_RAM, 0x007F7F7F );
	kmiWriteRegister( REG_FOG_COL_VERT, 0x007F7F7F );
	kmiWriteRegister( REG_FOG_CLAMP_MIN, 0 );
	kmiWriteRegister( REG_FOG_CLAMP_MAX, 0xFFFFFFFF );
	kmiWriteRegister( REG_HALF_OFFSET, 7 );
	kmiWriteRegister( REG_ISP_BACKGND_D, 0x3727C5A0 );
	kmiWriteRegister( REG_ISP_BACKGND_T, 0x01203000 );
	kmiWriteRegister( REG_FPU_SHAD_SCALE, 1 );

	/* the library is built for the second chip alone */
	if( kmyPVR2Extension.core != KMY_CORE_SECOND ) {
		while( 1 ) {
		}
	}
	if( kmyPVR2Extension.core == KMY_CORE_SECOND ) {
		kmiWriteRegister( REG_FPU_PARAM_CFG, 0x0027DF77 );
	} else {
		kmiWriteRegister( REG_FPU_PARAM_CFG, 0x0007DF77 );
	}

	/* the video memory cleared */
	{
		KMDWORD	data;
		int	i;

		data = 0;
		for( i = 0; i < 0x800000 / 4; i++ ) {
			kmyMemCopy( (KMDWORD *)( VRAM_32BIT + i * 4 ), &data, 4 );
		}
	}
	return status;
}

KMDWORD kmyGetDeviceType( void )
{
	return kmyPVR2Extension.device;
}

KMDWORD kmyGetPVRCoreType( void )
{
	return kmyPVR2Extension.core;
}

KMDWORD kmyGetPVRCoreRevision( void )
{
	return kmyPVR2Extension.sb_revision;
}
