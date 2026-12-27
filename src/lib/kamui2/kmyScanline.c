/* kmyScanline: the line the display is on, and the line the H-blank interrupt comes at. */
#include "kmy.h"

KMDWORD kmyIsDisplayOddField( void )
{
	return ( kmiReadRegister( REG_SPG_STATUS ) & SPG_STATUS_ODD ) >> 10;
}

/* line counts from the top of the picture; one before it counts back from the end of the frame */
KMSTATUS kmySetHSyncInterruptLine( Sint32 line )
{
	KMDWORD	line_int;
	Sint32	lines;
	Sint32	top;
	Sint32	at;

	top = kmyDisplayExtension.start_y + kmyDisplayExtension.center_y;
	if( KMY_IS_INTERLACED( kmyDisplayExtension.mode ) ) {
		lines = kmyDisplayExtension.SPG_LOAD >> 17;
	} else {
		lines = kmyDisplayExtension.SPG_LOAD >> 16;
	}
	if( KMY_IS_VGA( kmyDisplayExtension.mode ) ) {
		at = line + top;
	} else if( kmyDisplayExtension.mode & KM_DSPMODE_HEIGHT_480 ) {
		at = line / 2 + top;
	} else {
		at = line + top;
	}
	if( at < 0 ) {
		at = lines + at;
	}
	if( at > lines ) {
		at = lines;
	}
	if( at < 0 ) {
		at = 0;
	}
	line = at & 0x3FF;

	line_int = kmyDisplayExtension.SPG_HBLANK_INT & 0x3FF0000;
	line_int |= line;
	kmyDisplayExtension.SPG_HBLANK_INT = line_int;
	kmiWriteRegister( REG_SPG_HBLANK_INT, line_int );
	return KMSTATUS_SUCCESS;
}

/* the horizontal interrupt's line, given as a line of the picture and made one of the video signal's */
KMSTATUS kmSetHSyncLine( Sint32 line )
{
	KMDWORD	line_int;
	Sint32	lines;
	Sint32	top;
	Sint32	at;

	top = kmyDisplayExtension.start_y + kmyDisplayExtension.center_y;
	if( KMY_IS_INTERLACED( kmyDisplayExtension.mode ) ) {
		lines = kmyDisplayExtension.SPG_LOAD >> 17;
	} else {
		lines = kmyDisplayExtension.SPG_LOAD >> 16;
	}
	if( KMY_IS_VGA( kmyDisplayExtension.mode ) ) {
		at = line + top;
	} else if( kmyDisplayExtension.mode & KM_DSPMODE_HEIGHT_480 ) {
		at = line / 2 + top;
	} else {
		at = line + top;
	}
	if( at < 0 ) {
		at = lines + at;
	}
	if( at > lines ) {
		at = lines;
	}
	if( at < 0 ) {
		at = 0;
	}
	line = at & 0x3FF;

	line_int = kmyDisplayExtension.SPG_HBLANK_INT & 0x3FF0000;
	line_int |= line;
	kmyDisplayExtension.SPG_HBLANK_INT = line_int;
	kmiWriteRegister( REG_SPG_HBLANK_INT, line_int );
	return KMSTATUS_SUCCESS;
}

/* the line the display is on, from the top of the picture, in the lines of the screen mode; it
   sets no status, though it is declared to */
KMSTATUS kmGetCurrentScanline( Sint32 *scanline )
{
	register KMDWORD	status;
	Sint32	line;
	Sint32	lines;
	Sint32	height;
	Sint32	top;
	Float	ratio;

	status = kmiReadRegister( REG_SPG_STATUS );
	line = status & SPG_STATUS_LINE;
	ratio = 1.0f;
	top = kmyDisplayExtension.start_y + kmyDisplayExtension.center_y;
	if( KMY_IS_INTERLACED( kmyDisplayExtension.mode ) ) {
		if( kmyDisplayExtension.mode & KM_DSPMODE_HEIGHT_480 ) {
			height = 480;
			ratio = 1.0f;
			top *= 2;
		} else {
			top *= 2;
			ratio = 0.5f;
			height = 240;
		}
	} else if( kmyDisplayExtension.mode & KM_DSPMODE_HEIGHT_480 ) {
		height = 480;
		ratio = 1.0f;
	} else {
		height = 240;
		if( KMY_IS_VGA( kmyDisplayExtension.mode ) ) {
			ratio = 0.5f;
		} else {
			ratio = 1.0f;
		}
	}
	lines = kmyDisplayExtension.SPG_LOAD >> 16;
	if( KMY_IS_INTERLACED( kmyDisplayExtension.mode ) ) {
		if( status & SPG_STATUS_BIT18 ) {
			line++;
		}
	}
	line -= top;
	line *= ratio;
	if( line <= height ) {
		*scanline = line;
	} else {
		*scanline = line - lines;
	}
}
