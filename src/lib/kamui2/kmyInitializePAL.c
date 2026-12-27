/* Sets the picture up for a PAL television: 625 lines at 50 Hz, or 312 without interlace. */
#include "types.h"

/* a display mode's bits */
#define MODE_VGA		0x01
#define MODE_INTERLACED	0x2C	/* any of three: two fields make a picture */
#define MODE_FLICKER	0x20	/* one of them */
#define MODE_WIDE		0x10	/* 640 dots across, not 320 */

#define INTERLACE( mode )	( ( ( mode ) & MODE_VGA ) == MODE_VGA ? 0U : ( ( mode ) & MODE_INTERLACED ) ? 1U : 0U )

/* what goes into the video chip's sync and output registers */
typedef struct KM_VIDEO {
	Uint32	hblank_end;			/* 0: in dots, from the sync */
	Uint32	hblank_start;		/* 4 */
	Uint32	hcount;				/* 8: dots in a line, less one */
	Sint32	vblank_end;			/* C: in lines */
	Uint32	vblank_start;		/* 10 */
	Uint32	vcount;				/* 14: lines in a picture, less one */
	Uint32	hsync_width;		/* 18 */
	Uint32	vsync_width;		/* 1C */
	Uint32	broad_width;		/* 20: the wide pulses of the vertical sync */
	Uint32	equal_width;		/* 24: and the short ones beside them */
	Uint32	ntsc;				/* 28 */
	Uint32	pal;				/* 2C */
	Uint32	interlace;			/* 30 */
	Uint32	hsync_high;			/* 34: the output's signals the other way up */
	Uint32	vsync_high;			/* 38 */
	Uint32	blank_high;			/* 3C */
	Uint32	blank_video;		/* 40: no picture, the border only */
	Uint32	field_mode;			/* 44 */
	Uint32	sync_out;			/* 48: the chip makes the sync */
	Uint32	csync_on_h;			/* 4C */
	Uint32	master_hsync_high;	/* 50 */
	Uint32	master_vsync_high;	/* 54 */
	Uint32	unk_58;
	Uint32	master_csync_high;	/* 5C */
	Uint32	force_field2;		/* 60 */
	Uint32	lines;				/* 64: shown in a field */
	Uint32	sync_lock;			/* 68 */
	Uint32	pixel_double;		/* 6C */
	Uint32	pixel_delay;		/* 70 */
	Uint32	vblank_in;			/* 74: the lines that make the vertical blank's interrupts */
	Uint32	vblank_out;			/* 78 */
	Uint32	unk_7C[( 0xF0 - 0x7C ) / 4];
	Uint32	start_y;			/* F0: where the picture starts, in the first field */
	Uint32	start_y2;			/* F4: and in the second */
	Uint32	start_x;			/* F8 */
} KM_VIDEO;

/* the display, as the library keeps it */
typedef struct KM_DISPLAY {
	Uint32	mode;				/* 0 */
	Sint32	unk_04;
	void	( *write_registers )( KM_VIDEO *v ) ;	/* 8 */
	Uint32	unk_0C[( 0xAC - 0xC ) / 4];
	Sint32	last_line;			/* AC */
	Sint32	first_line;			/* B0 */
	Sint32	lines;				/* B4 */
} KM_DISPLAY;

extern volatile KM_DISPLAY kmyDisplayExtension ;
extern Sint32 kmyiSetScreenSize( Uint32 mode ) ;

Sint32 kmyInitializePAL( Uint32 mode )
{
	KM_VIDEO v ;

	kmyDisplayExtension.mode = mode ;
	kmyiSetScreenSize( mode ) ;
	v.hcount = 863 ;
	if( INTERLACE( mode ) ) v.vcount = 624 ;
	else v.vcount = 312 ;
	v.hblank_end = 141 ;
	v.hblank_start = 843 ;
	if( INTERLACE( mode ) ) {
		v.vblank_end = 44 ;
		v.vblank_start = 620 ;
	}
	else {
		v.vblank_end = 22 ;
		v.vblank_start = 308 ;
	}
	v.hsync_width = 63 ;
	if( mode & MODE_FLICKER ) v.vblank_in = 310 ;
	else v.vblank_in = 308 ;
	v.vblank_out = 21 ;
	if( INTERLACE( mode ) ) {
		v.broad_width = 362 ;
		v.equal_width = 31 ;
		v.vsync_width = 5 ;
	}
	else {
		v.broad_width = 799 ;
		v.equal_width = 15 ;
		v.vsync_width = 3 ;
	}
	if( INTERLACE( mode ) ) v.interlace = 1 ;
	else v.interlace = 0 ;
	v.hsync_high = 0 ;
	v.vsync_high = 0 ;
	v.blank_high = 0 ;
	v.blank_video = 0 ;
	if( INTERLACE( mode ) ) v.field_mode = 0 ;
	else v.field_mode = 2 ;
	v.pixel_delay = 22 ;
	if( mode & MODE_WIDE ) v.pixel_double = 0 ;
	else v.pixel_double = 1 ;
	v.ntsc = 0 ;
	v.pal = 1 ;
	v.sync_out = 1 ;
	v.csync_on_h = 0 ;
	v.master_hsync_high = 0 ;
	v.master_vsync_high = 0 ;
	v.unk_58 = 0 ;
	v.master_csync_high = 0 ;
	v.sync_lock = 0 ;
	v.force_field2 = 0 ;
	v.lines = 240 ;
	v.start_x = 174 ;
	if( INTERLACE( mode ) ) v.start_y = 45 ;
	else v.start_y = 46 ;
	v.start_y2 = 46 ;
	kmyDisplayExtension.lines = 240 ;
	kmyDisplayExtension.last_line = v.vblank_end / 2 + kmyDisplayExtension.lines ;
	kmyDisplayExtension.first_line = v.vblank_end ;
	kmyDisplayExtension.write_registers( &v ) ;
	return 0 ;
}
