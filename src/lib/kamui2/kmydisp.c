/* kmydisp: the display's registers, worked out from the video mode and the frame buffer's pixel
   format, and written to the hardware. */
#include "kmy.h"

static void kmiWriteVideoRegister( KMYVIDEOREGS *param );

void kmiInitializeDisplayModule( KMY_DEVICE *device )
{
	KMYDISPLAY	*extension;

	extension = (KMYDISPLAY *)device->extension;
	extension->write_video_registers = kmiWriteVideoRegister;
	extension->strip_buffer = FALSE;
	kmiInitFBControl();
}

/* the frame buffer's registers; the picture stays off until the first frame is shown */
static void write_fb_registers( void )
{
	kmiWriteRegister( REG_FB_X_CLIP, kmyDisplayExtension.FB_X_CLIP );
	kmiWriteRegister( REG_FB_Y_CLIP, kmyDisplayExtension.FB_Y_CLIP );
	kmiWriteRegister( REG_FB_R_SIZE, kmyDisplayExtension.FB_R_SIZE );
	kmiWriteRegister( REG_FB_W_LINESTRIDE, kmyDisplayExtension.FB_W_LINESTRIDE );
	kmiWriteRegister( REG_Y_COEFF, kmyDisplayExtension.Y_COEFF );
	kmiWriteRegister( REG_SCALER_CTL, kmyDisplayExtension.SCALER_CTL );
	kmiWriteRegister( REG_FB_W_CTRL, kmyDisplayExtension.FB_W_CTRL );
	kmiWriteRegister( REG_FB_R_CTRL, kmyDisplayExtension.FB_R_CTRL & 0xFFFFFFFE );
	kmiWriteRegister( REG_VO_CONTROL, kmyDisplayExtension.VO_CONTROL | 8 );
}

static void kmiWriteFBRegister( KMYFBREGS fb )
{
	kmyDisplayExtension.FB_X_CLIP = ( fb.xclip_min & 0x7FF ) | ( ( fb.xclip_max & 0x7FF ) << 16 );
	kmyDisplayExtension.FB_Y_CLIP = ( fb.yclip_min & 0x7FF ) | ( ( fb.yclip_max & 0x7FF ) << 16 );
	kmyDisplayExtension.FB_BURSTCTRL = ( fb.burst_ctrl & 0x0F )
		| ( ( fb.latency & 0x1F ) << 4 )
		| ( ( fb.write_burst & 0x0F ) << 9 );
	kmyDisplayExtension.area_width = fb.xsize;
	kmyDisplayExtension.area_height = fb.lines;
	if( kmyDisplayExtension.center_y > 0 ) {
		kmyDisplayExtension.FB_R_SIZE = ( fb.xsize & 0x3FF )
			| ( ( ( fb.lines - kmyDisplayExtension.center_y ) & 0x3FF ) << 10 )
			| ( ( fb.mod & 0x3FF ) << 20 );
	} else {
		kmyDisplayExtension.FB_R_SIZE = ( fb.xsize & 0x3FF )
			| ( ( fb.lines & 0x3FF ) << 10 )
			| ( ( fb.mod & 0x3FF ) << 20 );
	}
	kmyDisplayExtension.Y_COEFF = ( fb.vscale_coeff0 & 0xFF ) | ( ( fb.vscale_coeff1 & 0xFF ) << 8 );
	kmyDisplayExtension.SCALER_CTL = ( fb.vscale_factor & 0xFFFF )
		| ( ( fb.hscale_enable & 1 ) << 16 )
		| ( ( fb.field_select & 1 ) << 18 );
	kmyDisplayExtension.FB_W_LINESTRIDE = fb.linestride & 0x1FF;
	kmyDisplayExtension.FB_W_CTRL = ( fb.packmode & 7 )
		| ( ( fb.dither & 1 ) << 3 )
		| ( ( fb.kval & 0xFF ) << 8 )
		| ( ( fb.alpha_threshold & 0xFF ) << 16 );
	kmyDisplayExtension.FB_R_CTRL = ( fb.enable & 1 )
		| ( ( fb.line_double & 1 ) << 1 )
		| ( ( fb.depth & 3 ) << 2 )
		| ( ( fb.concat & 7 ) << 4 )
		| ( ( fb.chroma_threshold & 0xFF ) << 8 )
		| ( ( fb.strip_size & 0x1F ) << 16 )
		| ( ( fb.strip_buf_en & 1 ) << 22 )
		| ( ( fb.vclk_div & 1 ) << 23 );
}

/* the frame buffer's format and size, and how it is scaled to the picture; antialias renders
   it at twice the width (and the height of a 240-line mode) and filters it down */
static Sint32 kmiFBControl( KMBPPMODE format, Bool antialias )
{
	KMYFBREGS	fb;
	Sint32	xsize;
	Sint32	lines;
	Bool	interlace;
	const int	bpp_table[6] = { 16, 16, 16, 16, 24, 32 };
	int	hscale;
	int	vextra;
	int	vscale;
	int	bpp;

	bpp = bpp_table[format];
	if( KMY_IS_INTERLACED( kmyDisplayExtension.mode ) ) {
		interlace = TRUE;
	} else {
		interlace = FALSE;
	}
	xsize = kmyDisplayExtension.screen_width;
	lines = kmyDisplayExtension.screen_height;
	if( antialias != 0 && lines == 240 ) {
		lines = lines * 2;
	}
	fb.enable = 1;
	fb.alpha_threshold = 0;
	fb.kval = 0;
	fb.concat = 0;
	fb.chroma_threshold = 0;
	fb.strip_size = 0;
	fb.strip_buf_en = 0;
	if( KMY_IS_VGA( kmyDisplayExtension.mode ) ) {
		fb.vclk_div = 1;
		vscale = 1;
		vextra = 0;
	} else {
		fb.vclk_div = 0;
		if( interlace == 1 ) {
			vscale = 2;
			vextra = 0;
		} else {
			vscale = 1;
			vextra = 1;
		}
	}
	switch( bpp ) {
	case 16:
		if( format == KM_DSPBPP_ARGB1555 ) {
			fb.packmode = 3;
			fb.depth = 0;
			fb.dither = 0;
		} else if( format == KM_DSPBPP_RGB565 ) {
			fb.packmode = 1;
			fb.depth = 1;
			fb.dither = 0;
		} else if( format == KM_DSPBPP_RGB555 ) {
			fb.packmode = 0;
			fb.depth = 0;
			fb.dither = 0;
		} else {
			fb.packmode = 1;
			fb.depth = 1;
			fb.dither = 0;
		}
		break;
	case 24:
		fb.packmode = 4;
		fb.depth = 2;
		fb.dither = 0;
		break;
	case 32:
		fb.packmode = 6;
		fb.depth = 3;
		fb.dither = 0;
		break;
	}
	if( KMY_IS_VGA( kmyDisplayExtension.mode ) ) {
		if( ( kmyDisplayExtension.mode & KM_DSPMODE_HEIGHT_480 ) != 0 ) {
			fb.line_double = 0;
		} else {
			fb.line_double = 1;
		}
	} else {
		fb.line_double = 0;
	}
	fb.interlace = interlace;
	fb.field_select = 0;
	fb.linestride = ( xsize * bpp ) / 64;
	fb.xsize = ( xsize * bpp ) / 32 - 1;
	if( interlace == 1 ) {
		if( lines == 480 ) {
			fb.lines = 240 - 1;
			fb.mod = ( xsize * bpp ) / 32 + 1;
			if( kmyDisplayExtension.mode & KM_PAL ) {
				kmyDisplayExtension.line_stride[0] = 0;
				kmyDisplayExtension.line_stride[1] = xsize * ( bpp / 8 );
			} else {
				kmyDisplayExtension.line_stride[0] = 0;
				kmyDisplayExtension.line_stride[1] = xsize * ( bpp / 8 );
			}
		} else {
			fb.lines = lines - 1;
			kmyDisplayExtension.line_stride[0] = 0;
			kmyDisplayExtension.line_stride[1] = xsize * ( bpp / 8 );
			fb.mod = 1;
		}
	} else {
		if( kmyDisplayExtension.mode & KM_VGA ) {
			fb.lines = lines - 1;
			kmyDisplayExtension.line_stride[0] = 0;
			kmyDisplayExtension.line_stride[1] = xsize * ( bpp / 8 );
			fb.mod = 1;
		} else if( lines == 480 ) {
			fb.lines = 240 - 1;
			kmyDisplayExtension.line_stride[0] = 0;
			kmyDisplayExtension.line_stride[1] = xsize * ( bpp / 8 );
			fb.mod = ( xsize * bpp ) / 32 + 1;
		} else {
			fb.lines = lines - 1;
			kmyDisplayExtension.line_stride[0] = 0;
			kmyDisplayExtension.line_stride[1] = xsize * ( bpp / 8 );
			fb.mod = 1;
		}
	}
	if( antialias != 0 ) {
		fb.hscale_enable = 1;
		hscale = 2;
		if( kmyDisplayExtension.mode & KM_VGA ) {
			fb.vscale_factor = 0x401;
			fb.lines = fb.lines - 2;
		} else {
			switch( kmyDisplayExtension.mode & ~( KM_VGA | KM_PAL | KM_DSPMODE_WIDTH_640 ) ) {
			case KM_DSPMODE_HEIGHT_480 | KM_DSPMODE_INTERLACE:
			case KM_DSPMODE_HEIGHT_480 | KM_DSPMODE_PSEUDONONINTERLACE:
				fb.vscale_factor = 0x401;
				fb.mod = ( xsize * bpp ) / 32 + 1;
				fb.lines = fb.lines - 2;
				break;
			case KM_DSPMODE_HEIGHT_480:
			case 0:
			case KM_DSPMODE_INTERLACE:
				kmyDisplayExtension.line_stride[0] = 0;
				kmyDisplayExtension.line_stride[1] = 0;
				fb.vscale_factor = 0x800;
				fb.mod = 1;
				fb.lines = fb.lines - 2;
				break;
			default:
				break;
			}
		}
	} else {
		fb.hscale_enable = 0;
		if( KMY_IS_FLICKER_FREE( kmyDisplayExtension.mode ) ) {
			fb.vscale_factor = 0x800;
			fb.lines = 240 - 2;
			kmyDisplayExtension.line_stride[0] = 0;
			kmyDisplayExtension.line_stride[1] = 0;
			fb.mod = 1;
		} else {
			if( kmyDisplayExtension.mode & KM_VGA ) {
				fb.vscale_factor = 0x400;
			} else if( kmyDisplayExtension.mode & KM_DSPMODE_HEIGHT_480 ) {
				fb.vscale_factor = 0x401;
			} else {
				fb.vscale_factor = 0x400;
			}
		}
		hscale = 1;
	}
	fb.vscale_coeff0 = 0x40;
	fb.vscale_coeff1 = 0x80;
	kmyDisplayExtension.region_width = ( xsize / 32 ) * hscale;
	kmyDisplayExtension.region_height = ( lines * vscale / 32 ) + vextra;
	if( kmyDisplayExtension.region_height > 15 ) {
		kmyDisplayExtension.region_height = 15;
	}
	fb.latency = 9;
	fb.burst_ctrl = 15 - fb.latency;
	if( bpp == 16 ) {
		fb.write_burst = 8;
	} else {
		fb.write_burst = 11;
	}
	fb.xclip_min = 0;
	fb.xclip_max = xsize - 1;
	fb.yclip_min = 0;
	if( KMY_IS_FLICKER_FREE( kmyDisplayExtension.mode ) ) {
		fb.yclip_max = lines / 2 - 1;
	} else {
		fb.yclip_max = lines - 1;
	}
	kmiWriteFBRegister( fb );
	kmyDisplayExtension.adjust_line = 0;
	kmyDisplayExtension.adjust_level = 0;
	return 0;
}

/* a video mode's timing: kept, and written with the picture off */
static void kmiWriteVideoRegister( KMYVIDEOREGS *param )
{
	kmyDisplayExtension.center_x = 0;
	kmyDisplayExtension.center_y = 0;
	kmyDisplayExtension.start_x = param->start_x;
	kmyDisplayExtension.start_y = param->start_y;
	kmyDisplayExtension.start_y2 = param->start_y2;
	kmyDisplayExtension.SPG_CONTROL = param->sync.mhsync_pol
		| ( param->sync.mvsync_pol << 1 )
		| ( param->sync.mcsync_pol << 2 )
		| ( param->sync.spg_lock << 3 )
		| ( param->sync.interlace << 4 )
		| ( param->sync.force_field2 << 5 )
		| ( param->sync.ntsc << 6 )
		| ( param->sync.pal << 7 )
		| ( param->sync.sync_direction << 8 )
		| ( param->sync.csync_on_h << 9 );
	kmyDisplayExtension.SPG_HBLANK = ( param->sync.hblank_start & 0x7FF ) | ( ( param->sync.hbend & 0x7FF ) << 16 );
	kmyDisplayExtension.SPG_HBLANK_INT = ( param->sync.hblank_start & 0x7FF ) << 16;
	kmyDisplayExtension.SPG_LOAD = ( param->sync.hcount & 0x7FF ) | ( ( param->sync.vcount & 0x7FF ) << 16 );
	kmyDisplayExtension.SPG_VBLANK = ( param->sync.vblank_start & 0x7FF ) | ( ( param->sync.vbend & 0x7FF ) << 16 );
	kmyDisplayExtension.SPG_VBLANK_INT = ( param->sync.vblank_in & 0x7FF ) | ( ( param->sync.vblank_out & 0x7FF ) << 16 );
	kmyDisplayExtension.SPG_WIDTH = ( param->sync.hswidth & 0x7F )
		| ( ( param->sync.vswidth & 0x0F ) << 8 )
		| ( ( param->sync.broad_width & 0x3FF ) << 12 )
		| ( ( param->sync.eqwidth & 0x7F ) << 22 );
	kmyDisplayExtension.VO_CONTROL = ( param->sync.hsync_pol & 1 )
		| ( ( param->sync.vsync_pol & 1 ) << 1 )
		| ( ( param->sync.blank_pol & 1 ) << 2 )
		| ( ( param->sync.blank_video & 1 ) << 3 )
		| ( ( param->sync.field_mode & 0x0F ) << 4 )
		| ( ( param->sync.pixel_double & 1 ) << 8 )
		| ( ( param->sync.pclk_delay & 0x3F ) << 16 );
	kmyDisplayExtension.VO_STARTX = kmyDisplayExtension.start_x + kmyDisplayExtension.center_x;
	kmyDisplayExtension.VO_STARTY = ( kmyDisplayExtension.start_y + kmyDisplayExtension.center_y )
		| ( ( kmyDisplayExtension.start_y2 + kmyDisplayExtension.center_y ) << 16 );
	kmiWriteRegister( REG_FB_R_CTRL, kmiReadRegister( REG_FB_R_CTRL ) & ( 1 << 23 ) );
	kmiWriteRegister( REG_FB_R_SIZE, 0 );
	kmiWriteRegister( REG_SPG_VBLANK_INT, kmyDisplayExtension.SPG_VBLANK_INT );
	kmiWriteRegister( REG_SPG_CONTROL, kmyDisplayExtension.SPG_CONTROL );
	kmiWriteRegister( REG_SPG_HBLANK, kmyDisplayExtension.SPG_HBLANK );
	kmiWriteRegister( REG_SPG_LOAD, kmyDisplayExtension.SPG_LOAD );
	kmiWriteRegister( REG_SPG_VBLANK, kmyDisplayExtension.SPG_VBLANK );
	kmiWriteRegister( REG_SPG_WIDTH, kmyDisplayExtension.SPG_WIDTH );
	kmiWriteRegister( REG_VO_STARTX, kmyDisplayExtension.VO_STARTX );
	kmiWriteRegister( REG_VO_STARTY, kmyDisplayExtension.VO_STARTY );
	kmiWriteRegister( REG_VO_CONTROL, kmyDisplayExtension.VO_CONTROL | 8 );
	kmiWriteRegister( REG_SPG_HBLANK_INT, kmyDisplayExtension.SPG_HBLANK_INT );
}

void kmyiSetScreenSize( KMDISPLAYMODE mode )
{
	if( mode & KM_DSPMODE_HEIGHT_480 ) {
		kmyDisplayExtension.screen_height = 480;
	} else {
		kmyDisplayExtension.screen_height = 240;
	}
	if( mode & KM_DSPMODE_WIDTH_640 ) {
		kmyDisplayExtension.screen_width = 640;
	} else {
		kmyDisplayExtension.screen_width = 320;
	}
}

KMSTATUS kmySetDisplayBpp( KMBPPMODE format )
{
	kmyDisplayExtension.bpp = format;
	kmiFBControl( format, FALSE );
	write_fb_registers();
	return KMSTATUS_SUCCESS;
}
