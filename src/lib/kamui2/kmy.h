/* Kamui2's lower layer ("Darkness"): the state it keeps for the hardware, which the API modules
   change and the driver writes out. */
#ifndef KAMUI2_KMY_H
#define KAMUI2_KMY_H

#include "kamui2.h"

/* the palette RAM's copy and which of it to write out at the next frame */
#define KMY_PALETTE_MODE	1	/* the palette's colour format */
#define KMY_PALETTE_ALL		2	/* all 1024 colours */
#define KMY_PALETTE_BANKS	4	/* the banks of 16 colours set in the masks */

typedef struct KMYPALETTE {
	KMDWORD	color[KM_PALETTE_ENTRY];
	KMDWORD	update;
	KMDWORD	bank_mask_low;		/* banks 0 to 31 */
	KMDWORD	bank_mask_high;		/* banks 32 to 63 */
	KMPALETTEMODE	mode;
} KMYPALETTE;

extern volatile KMYPALETTE kmyPaletteExtension;

/* the display: its mode, and the video registers as last written */
typedef struct KMYDISPLAY {
	KMDISPLAYMODE	mode;
	KMDWORD	bpp;
	void	( *write_video_registers )( struct KMYVIDEOREGS *regs );
	KMDWORD	FB_X_CLIP;
	KMDWORD	FB_Y_CLIP;
	KMDWORD	FB_BURSTCTRL;
	KMDWORD	FB_R_SIZE;
	KMDWORD	FB_W_LINESTRIDE;
	KMDWORD	FB_R_CTRL;
	KMDWORD	FB_W_CTRL;
	KMDWORD	FB_R_SOF1;
	KMDWORD	FB_R_SOF2;
	KMDWORD	FB_W_SOF1;
	KMDWORD	FB_W_SOF2;
	KMDWORD	SPG_CONTROL;
	KMDWORD	SPG_HBLANK_INT;
	KMDWORD	SPG_VBLANK_INT;
	KMDWORD	SPG_HBLANK;
	KMDWORD	SPG_LOAD;		/* the lines of a frame in its upper half */
	KMDWORD	SPG_VBLANK;
	KMDWORD	SPG_WIDTH;
	KMDWORD	Y_COEFF;
	KMDWORD	SCALER_CTL;
	KMDWORD	VO_CONTROL;
	KMDWORD	VO_STARTX;
	KMDWORD	VO_STARTY;
	KMDWORD	unk_68;
	KMDWORD	ISP_FEED_CFG;
	Sint32	screen_width;
	Sint32	screen_height;
	Sint32	center_x;		/* moved by kmAdjustDisplayCenter */
	Sint32	center_y;
	Sint32	area_width;
	Sint32	area_height;
	Sint32	start_x;		/* where the picture starts, as the mode has it */
	Sint32	start_y;		/* in the first field */
	Sint32	start_y2;		/* in the second */
	KMDWORD	line_stride[2];	/* bytes from a field's line to the next of the frame buffer: even, odd */
	KMDWORD	region_width;	/* the picture in tiles */
	KMDWORD	region_height;
	Sint32	adjust_line;
	Sint32	adjust_level;
	Sint32	vblank_start;		/* the line the picture ends at */
	Sint32	vblank_end;			/* the line it starts at */
	Sint32	vblank_size;		/* the lines of a field */
	Bool	strip_buffer;		/* the frame buffer is a strip, rendered to as it is shown */
	KMDWORD	unk_bc;
} KMYDISPLAY;

/* the video signal's timing, for the sync pulse generator */
typedef struct KMYSPGREGS {
	Sint32	hbend;
	Sint32	hblank_start;
	Sint32	hcount;
	Sint32	vbend;
	Sint32	vblank_start;
	Sint32	vcount;
	Sint32	hswidth;
	Sint32	vswidth;
	Sint32	broad_width;
	Sint32	eqwidth;
	Sint32	ntsc;
	Sint32	pal;
	Sint32	interlace;
	Sint32	hsync_pol;
	Sint32	vsync_pol;
	Sint32	blank_pol;
	Sint32	blank_video;
	Sint32	field_mode;
	Sint32	sync_direction;
	Sint32	csync_on_h;
	Sint32	mhsync_pol;
	Sint32	mvsync_pol;
	Sint32	unk_58;
	Sint32	mcsync_pol;
	Sint32	force_field2;
	Sint32	lines;
	Sint32	spg_lock;
	Sint32	pixel_double;
	Sint32	pclk_delay;
	Sint32	vblank_in;
	Sint32	vblank_out;
} KMYSPGREGS;

/* how the frame buffer is read out and written */
typedef struct KMYFBREGS {
	Sint32	xsize;				/* in words, less one */
	Sint32	lines;				/* in lines, less one */
	Sint32	mod;				/* words from a line's end to the next one's start, plus one */
	Sint32	hscale_enable;
	Sint32	vscale_factor;
	Sint32	vscale_coeff0;
	Sint32	vscale_coeff1;
	Sint32	field_select;
	Sint32	enable;
	Sint32	interlace;
	Sint32	line_double;
	Sint32	dither;
	Sint32	packmode;
	Sint32	kval;
	Sint32	alpha_threshold;
	Sint32	depth;
	Sint32	concat;
	Sint32	linestride;			/* in 8 bytes */
	Sint32	burst_ctrl;
	Sint32	latency;
	Sint32	write_burst;
	Sint32	xclip_max;
	Sint32	xclip_min;
	Sint32	yclip_max;
	Sint32	yclip_min;
	Sint32	strip_buf_en;
	Sint32	strip_size;
	Sint32	vclk_div;
	Sint32	chroma_threshold;
} KMYFBREGS;

/* what a video mode writes through write_video_registers */
typedef struct KMYVIDEOREGS {
	KMYSPGREGS	sync;
	KMYFBREGS	fb;
	Sint32	start_y;
	Sint32	start_y2;
	Sint32	start_x;
} KMYVIDEOREGS;

extern void kmyiSetScreenSize( KMDISPLAYMODE mode );
extern void kmiInitFBControl( void );

#define KMY_IS_VGA( mode )	( ( ( mode ) & KM_VGA ) == KM_VGA ? TRUE : FALSE )
#define KMY_IS_INTERLACED( mode )	( ( ( mode ) & KM_VGA ) == KM_VGA ? FALSE : \
	( ( mode ) & ( KM_DSPMODE_HEIGHT_480 | KM_DSPMODE_PSEUDONONINTERLACE | KM_DSPMODE_INTERLACE ) ) != 0 ? TRUE : FALSE )
/* 480 lines shown without interlace: the frame buffer is filtered down to the field's lines */
#define KMY_IS_FLICKER_FREE( mode )	( ( ( mode ) & KM_VGA ) == KM_VGA ? FALSE : \
	( ( mode ) & ( KM_DSPMODE_HEIGHT_480 | KM_DSPMODE_PSEUDONONINTERLACE | KM_DSPMODE_INTERLACE ) ) == KM_DSPMODE_HEIGHT_480 ? TRUE : FALSE )

/* the graphics chip's registers, by their offset */
#define REG_CHIP_ID			0x0000
#define REG_REVISION		0x0004
#define REG_SOFTRESET		0x0008
#define REG_STARTRENDER		0x0014
#define REG_PARAM_BASE		0x0020
#define REG_REGION_BASE		0x002C
#define REG_SPANSORT_CFG	0x0030
#define REG_FB_R_CTRL		0x0044
#define REG_FB_W_CTRL		0x0048
#define REG_FB_W_LINESTRIDE	0x004C
#define REG_FB_R_SIZE		0x005C
#define REG_FB_W_SOF1		0x0060
#define REG_FB_X_CLIP		0x0068
#define REG_FB_Y_CLIP		0x006C
#define REG_FPU_SHAD_SCALE	0x0074
#define REG_FPU_CULL_VAL	0x0078
#define REG_FPU_PARAM_CFG	0x007C
#define REG_HALF_OFFSET		0x0080
#define REG_FPU_PERP_VAL	0x0084
#define REG_ISP_BACKGND_D	0x0088
#define REG_ISP_BACKGND_T	0x008C
#define REG_ISP_FEED_CFG	0x0098
#define REG_SDRAM_REFRESH	0x00A0
#define REG_SDRAM_CFG		0x00A8
#define REG_FOG_COL_RAM		0x00B0
#define REG_FOG_COL_VERT	0x00B4
#define REG_FOG_CLAMP_MAX	0x00BC
#define REG_FOG_CLAMP_MIN	0x00C0
#define REG_SPG_HBLANK_INT	0x00C8
#define REG_SPG_VBLANK_INT	0x00CC
#define REG_SPG_CONTROL		0x00D0
#define REG_SPG_HBLANK		0x00D4
#define REG_SPG_LOAD		0x00D8
#define REG_SPG_VBLANK		0x00DC
#define REG_SPG_WIDTH		0x00E0
#define REG_TEXT_CONTROL	0x00E4
#define REG_VO_CONTROL		0x00E8
#define REG_VO_STARTX		0x00EC
#define REG_VO_STARTY		0x00F0
#define REG_SCALER_CTL		0x00F4
#define REG_SPG_STATUS		0x010C
#define REG_FB_BURSTCTRL	0x0110
#define REG_Y_COEFF			0x0118

/* what REG_CHIP_ID and REG_REVISION read on the chips */
#define CHIP_ID					0x17FD11DB
#define CHIP_REVISION_FIRST		0x01
#define CHIP_REVISION_SECOND	0x11

#define SPG_STATUS_LINE		0x003FF		/* the line being scanned */
#define SPG_STATUS_ODD		0x00400		/* the field being shown */
#define SPG_STATUS_BIT18	0x40000		/* taken as the line being in the second field */

extern KMDWORD kmiReadRegister( KMDWORD reg );
extern void kmiWriteRegister( KMDWORD reg, KMDWORD value );

/* the SH4's timer 0, which counts down; Kamui2 times the DMA and the renders with it */
#define TMU0_TCNT		( *(volatile KMDWORD *)0xFFD8000C )

extern void kmyMemCopy( void *dst, const void *src, Uint32 size );
extern void kmyZeroMemory( void *dst, Uint32 size );

/* the callbacks, by number, that kmyRequestCallback calls */
#define KM_CALL_RENDER_DONE		0	/* a render has ended */
#define KM_CALL_FRAME			1
#define KM_CALL_LINE			2
#define KM_CALL_TEXTURES_FULL	3
#define KM_CALL_VERTICES_SENT	5	/* a scene's vertices are all in the native buffer */
#define KM_CALL_WAITING			7
#define KM_CALL_FATAL			8

/* what the fatal error callback is told */
#define KM_FATAL_ERR_OVERFLW_VTXBUF	2	/* a vertex list outgrew its buffer */
#define KM_FATAL_ERR_TOO_MANY_VTX	3	/* the native buffer's parameters overflowed */

/* the interrupts, by their bit in the holly's status */
#define KMY_INT_RENDER_DONE	20
#define KMY_INT_FRAME		29
#define KMY_INT_LINE		30

typedef void	( *KMCALLBACK )( void *data );
typedef Bool	( *KMYISR )( void *irp, void *context );
typedef KMSTATUS	( *KMYVIDEOINIT )( KMDISPLAYMODE mode );

extern KMSTATUS kmyInitializeDriver( void );
extern KMSTATUS kmyInitializeHardware( KMDWORD device );
extern KMSTATUS kmyUnloadDevice( void );
extern void kmyInitializeCallback( void );
extern KMSTATUS kmyRegisterCallback( Sint32 id, KMCALLBACK func, void *data );
extern void kmyRequestCallback( Sint32 id );
extern void kmyInitializeInterrupt( void );
extern void kmyConnectInterrupt( Sint32 id, KMYISR isr, void *context );
extern void kmyEnableInterrupt( void );
extern void kmyInitDMADevice( void );
extern void kmyInitializeFog( void );
extern void kmyInitializeTA( void **ta );

/* texture memory */
#define KMY_TEXTURE_ON_2KB	1

extern KMSTATUS kmyInitAllocator( KMDWORD memory_size, KMDWORD textures, KMDWORD *work, KMDWORD small_vqs,
	KMDWORD *small_vq_work );
extern KMSTATUS kmyFreeArea( void *area );
extern void kmyFreeSmallVQArea( KMDWORD slot, void *area );
extern KMSTATUS kmyAllocateArea( KMDWORD mode, KMDWORD size, void **area );
extern KMSTATUS kmyAllocateSmallVQArea( KMDWORD mode, KMDWORD size, void **area );

/* a pass's list modes, packed: kmySeparatePassInfo unpacks them */
#define KMY_BLOCK_NONE	0
#define KMY_BLOCK_8		1
#define KMY_BLOCK_16	2
#define KMY_BLOCK_32	3

extern KMSTATUS kmyGeneratePassInfo( KMDWORD *info, KMDWORD opaque, KMDWORD opaque_mod, KMDWORD trans,
	KMDWORD trans_mod, KMDWORD punch );
extern KMSTATUS kmyEnablePassInfoZClear( KMDWORD *info );
extern KMSTATUS kmyDisablePassInfoZClear( KMDWORD *info );
extern KMSTATUS kmyEnablePassInfoPreSort( KMDWORD *info );
extern KMSTATUS kmyDisablePassInfoPreSort( KMDWORD *info );
extern KMSTATUS kmyUseAnotherList( KMDWORD *info, KMDWORD list );
extern KMSTATUS kmySetPassInfo( void *native, KMDWORD pass, KMDWORD info );
extern KMSTATUS kmyAllocateNativeCommandBuffer( KMDWORD size, KMDWORD **first, KMDWORD **second );
extern KMSTATUS kmyRegisterNativeBuffer( void *ta, void **native, KMDWORD base, KMDWORD size, Bool antialias );
extern KMSTATUS kmySetRegionArrayCallback( void *native, void ( *func )( void *args ) );
extern KMSTATUS kmyInitializeBGPlane( void *native );

/* kmyGetDisplayParametersInfo */
#define KMY_ASK_FB_WIDTH	7
#define KMY_ASK_FB_HEIGHT	8

extern KMSTATUS kmyGetDisplayParametersInfo( KMDWORD what, void *in, KMDWORD *out );
extern KMDWORD kmyGetFrameBufferSize( KMDWORD bpp );
extern KMSTATUS kmyAllocateFrameBuffer( KMDWORD size, KMDWORD **first, KMDWORD **second );
extern void *kmyGetFrameBufferHandle( KMDWORD *address );
extern KMSTATUS kmyReleaseFrameBufferHandle( void *fb );

extern void kmyGetDisplayRegionSize( KMDISPLAYMODE mode, Sint32 *width, Sint32 *height, Bool antialias );
/* the Darkness layer's driver: its devices, in a list */
struct KMY_DEVICE;
typedef KMSTATUS ( *KMYDEVICEFUNC )( struct KMY_DEVICE *device );

typedef struct KMY_DEVICE {
	struct KMY_DRIVER	*driver;
	struct KMY_DEVICE	*next;
	void	*extension;			/* the device's state */
	KMYDEVICEFUNC	initialize;
	KMDWORD	unk_10;
	KMYDEVICEFUNC	unload;
} KMY_DEVICE;

/* the display device, and its state */
extern volatile KMY_DEVICE kmyDisplayDevice;
extern volatile KMYDISPLAY kmyDisplayExtension;

extern void kmiInitializeDisplayModule( KMY_DEVICE *device );

typedef struct KMY_CREDITS {
	KMDWORD	unk_00;
	const char	*copyright;
	const char	*version;
} KMY_CREDITS;

typedef struct KMY_DRIVER {
	KMY_CREDITS	*extension;
	KMY_DEVICE	*device;		/* the last added */
	KMSTATUS	( *initialize )( struct KMY_DRIVER *driver );
	KMDWORD	unk_0c;
	KMSTATUS	( *unload )( struct KMY_DRIVER *driver );
	KMSTATUS	( *add_device )( struct KMY_DRIVER *driver, KMY_DEVICE *device, void *context );
} KMY_DRIVER;

extern KMSTATUS kmyiInitializeDriverObject( KMY_DRIVER *driver, KMY_CREDITS *extension );

/* what a region array callback is given: a tile's place in the order, to turn into the tile */
typedef struct KMY_TILE_ORDER {
	KMDWORD	index;
	KMDWORD	x;
	KMDWORD	y;
	KMDWORD	width;				/* in tiles */
	KMDWORD	height;
	Bool	empty;				/* the tile is outside the tile clip: no lists */
	KMDWORD	flags;				/* KMY_RACALLBACK_ */
	KMDWORD	unk_1c;
} KMY_TILE_ORDER;

#define KMY_RACALLBACK_FINAL_REGION	0x01

/* what starts a render: the registers the ISP/TSP is given */
typedef struct KMYRENDERPACKET {
	KMDWORD	unk_00;
	KMDWORD	fb_w_ctrl;
	KMDWORD	isp_backgnd_t;		/* the background plane's tag */
	KMDWORD	isp_backgnd_d;		/* the background plane's depth, a float's bits */
	KMDWORD	fb_w_linestride;
	KMDWORD	fb_x_clip;
	KMDWORD	fb_y_clip;
	Uint8	unk_1c[0x24 - 0x1C];
	KMDWORD	scaler_ctrl;		/* the vertical scale in its low half */
} KMYRENDERPACKET;

/* a pass's lists in a native buffer */
typedef struct KMYPASSALLOC {
	KMDWORD	alloc_ctrl;			/* each list's object pointer block size, and what it shares */
	KMDWORD	ol_base;			/* its object lists */
} KMYPASSALLOC;

/* alloc_ctrl: a list's object pointer block size, two bits in each nibble from the low one up */
#define KMY_OPB_MODE( alloc, list )	( ( ( alloc ) >> ( ( list ) * 4 ) ) & 3 )
#define KMY_OPAQUE_MOD_FROM_TRANS	0x00000040
#define KMY_OPAQUE_MOD_FROM_LAST	0x00000080
#define KMY_TRANS_MOD_FROM_OPAQUE	0x00004000
#define KMY_TRANS_MOD_FROM_LAST		0x00008000
#define KMY_PUNCH_FROM_TRANS		0x00040000

#define KMY_MAX_PASS_DEPTH	8

/* a native buffer: the TA's parameters, then the object lists, then the region array the ISP walks */
typedef struct KMY_BUFFER_MAP {
	KMDWORD	base;
	KMDWORD	size;
	KMDWORD	param_base;
	KMDWORD	region_array_base;
	KMDWORD	object_list_base;
	KMDWORD	param_limit;
	KMDWORD	object_list_limit;
	KMDWORD	ta_next_opb_init;
	KMDWORD	global_tile_clip;
	KMDWORD	bg_plane_base;
	Uint8	unk_28[0x30 - 0x28];
	KMYPASSALLOC	pass[KMY_MAX_PASS_DEPTH];
} KMY_BUFFER_MAP;

/* a region array entry: a tile's lists in one pass */
typedef struct KMYREGION {
	KMDWORD	header;				/* the tile, and its flags */
	KMDWORD	list[KM_MAX_DISPLAY_LIST];	/* each list's object pointer block, or KMY_EMPTY_LIST */
} KMYREGION;

#define KMY_REGION_SIZE		sizeof( KMYREGION )
#define KMY_REGION_LAST		0x80000000	/* the header of the region array's last entry */
#define KMY_EMPTY_LIST		0x80000000
#define KMY_BGPLANE_GAP		0x100	/* between the background plane and the region array */
#define KMY_PARAM_OPB_GAP	0x100	/* between the parameters and the object lists */

/* what a native buffer's handle points to */
typedef struct KMYFRAME {
	KMDWORD	unk_00;
	KMDWORD	region_width;		/* in tiles */
	KMDWORD	region_height;
	KMDWORD	pass_depth;
	KMDWORD	unk_10;
	void	( *callback )( KMY_TILE_ORDER *info );	/* the region array's order */
	KMY_BUFFER_MAP	native;
	KMYRENDERPACKET	*render;
} KMYFRAME;

/* the tile accelerator's state */
typedef struct KMY_TA_STATE {
	Uint8	unk_000[0x3B4];
	KMDWORD	current_vscale;		/* the last render's vertical scale */
} KMY_TA_STATE;

extern volatile KMY_TA_STATE kmyTAExtension;

/* a frame buffer's handle */
typedef struct KMYFRAMEBUFFER {
	KMDWORD	type;
	KMDWORD	bit_depth;
	KMDWORD	pixel_format;
	KMDWORD	width;
	KMDWORD	height;
	KMDWORD	size;
	KMDWORD	flags;
	void	*surface;
	Uint8	unk_20[0x2C - 0x20];
	KMDWORD	line_stride;		/* for FB_W_LINESTRIDE */
	KMDWORD	unk_30;
} KMYFRAMEBUFFER;

#define KMY_MAX_FRAMEBUFFER	4

extern volatile KMYFRAMEBUFFER kmyFBAttrib[KMY_MAX_FRAMEBUFFER];	/* the frame buffers' handles */

extern Bool kmyiCheckNativeHandle( void *native );
extern void kmyResetRenderer( void );
extern KMDWORD kmyGetCurrentVideoMode( void );
extern KMSTATUS kmySetPassDepth( void *native, KMDWORD width, KMDWORD height, KMDWORD depth );
extern KMSTATUS kmyCreateRegionArray( void *native );
extern void kmyCopyToFrameBuffer( void *dst, void *src, KMDWORD size );
extern void kmySetBGPlane( void *native );
extern void kmyEnableHolizontalScaler( void *native, Bool enable );
extern KMSTATUS kmySetVirticalFilterMode( void *native, Sint32 filter );
extern void kmyGetPassInfo( void *native, KMDWORD pass, KMDWORD *info );
extern void kmySeparatePassInfo( KMDWORD info, KMDWORD *opaque, KMDWORD *opaque_modifier, KMDWORD *trans,
	KMDWORD *trans_modifier, KMDWORD *punchthrough );
extern KMSTATUS kmQueryFinishLastTextureDMA( void );
extern KMSTATUS kmyEnableASyncCopy( Bool enable );
extern Bool kmyIsEnabledASyncCopy( void );

/* the PowerVR2 core */
typedef struct KMYPVR2 {
	KMDWORD	core;
	KMDWORD	caps;
	KMDWORD	revision;
	KMDWORD	sb_revision;
	KMDWORD	device;
	Bool	async_copy;			/* textures are copied by DMA, not waited for */
	Sint32	async_copy_id;		/* the last copy's DMA */
} KMYPVR2;

extern volatile KMYPVR2 kmyPVR2Extension;

/* core: the first chip, or the second, for which the library is built */
#define KMY_CORE_FIRST	5
#define KMY_CORE_SECOND	6

/* caps: a bit for each thing that depends on the system bus's revision, named by the revisions that
   have it. Kamui2 as linked here only sets them. */
#define KMY_CAP_FROM_1	0x01
#define KMY_CAP_FROM_2	0x02
#define KMY_CAP_FROM_4A	0x04
#define KMY_CAP_FROM_4B	0x08
#define KMY_CAP_4_TO_8	0x10
#define KMY_CAP_FROM_4C	0x20
#define KMY_CAP_FROM_4D	0x40

/* the system bus's revision */
#define SB_REVISION		( *(KMDWORD *)0xA05F689C )	/* read as plain memory */

extern volatile KMY_DRIVER kmyDarknessObject;
extern volatile KMY_CREDITS kmyDarknessExtension;
extern volatile KMY_DEVICE kmyPVR2Device;

#define KMY_INT_NONE			0	/* not in an interrupt's callback */
#define KMY_DMA_FOR_VERTICES	0
#define KMY_DMA_FOR_TEXTURES	1

/* how a DMA to the TA starts it */
#define KMY_SEND_MORE		0
#define KMY_SEND_FIRST		1	/* the first list of the first pass */
#define KMY_SEND_NEXT_PASS	2	/* the first list of a later pass */

/* the DMA's errors */
#define KMY_DMA_LISTS_FULL	0	/* the object lists are full */
#define KMY_DMA_PARAMS_FULL	1	/* the parameters are full */

extern Sint32 kmyGetInterruptLevel( void );
extern void *kmyGetDMAHANDLE( Sint32 priority );
extern void kmySetTextureDMA( void *dma, KMDWORD *dst, KMDWORD *src, KMDWORD size );
extern void kmySetDMACallback( void *dma, KMCALLBACK func );
extern Sint32 kmyRequestDMA( void *dma );
extern KMSTATUS kmyQueryFinishDMA( Sint32 id );
extern KMSTATUS kmySetDMAErrorCallback( Sint32 error, KMCALLBACK func );
extern void kmySetDMAValue( void *dma, KMDWORD value );
extern KMDWORD kmyGetDMAValue( void *dma );
extern void kmySetTADMA( void *dma, void *native, void *src, KMDWORD size, KMDWORD mode, KMDWORD list );

/* the vertical filters */
#define KMY_VSCALE_1			0
#define KMY_VSCALE_1_TV			1
#define KMY_VSCALE_NO_FLICKER	2
#define KMY_VSCALE_SQUARE		3
#define KMY_VSCALE_ANTIALIAS	4

extern KMSTATUS kmyGetDefaultFilterMode( KMDISPLAYMODE mode, Bool antialias, Bool *use_antialias, Sint32 *filter );
extern KMSTATUS kmyInitializeNTSC( KMDISPLAYMODE mode );
extern KMSTATUS kmyInitializePAL( KMDISPLAYMODE mode );
extern KMSTATUS kmyInitializeVGA( KMDISPLAYMODE mode );
extern KMSTATUS kmyInitializeJAMMA15KHz( KMDISPLAYMODE mode );
extern KMSTATUS kmyInitializeJAMMA31KHz( KMDISPLAYMODE mode );
extern KMSTATUS kmySetDisplayBpp( KMBPPMODE bpp );
extern void kmyBlankScreen( Bool blank );
extern void kmyWaitVBlank( void );
extern void kmySetStripBuffer( Bool enable, KMDWORD height );
extern void kmySetDisplayFrameBuffer( void *fb0, void *fb1 );
extern KMDWORD kmyIsDisplayOddField( void );

/* the TA and the renderer */
extern KMSTATUS kmySetupTA( void *native );
extern KMSTATUS kmyContinueTA( void *native );
extern KMSTATUS kmyMoveParameterBoundary( void *native, Bool increment, KMDWORD size );
extern KMSTATUS kmyGetNativeBufferStatus( void *native, void *status );
extern KMSTATUS kmyDeleteNativeBuffer( void *ta, void *native );
extern KMSTATUS kmyGenerateRegionArray( void *native );
extern KMSTATUS kmyUpdatePalette( void );
extern KMSTATUS kmyUpdateFogParameter( void );
extern KMSTATUS kmySetDitherMode( void *native, Bool dither );
extern KMSTATUS kmySetPixelClippingX( void *native, Sint32 min, Sint32 max );
extern KMSTATUS kmySetPixelClippingY( void *native, Sint32 min, Sint32 max );
extern KMSTATUS kmySetFlickerFilterMode( void *native, Bool odd );
extern KMSTATUS kmyStartRender( void *native, void *fb );
extern KMSTATUS kmyStartRenderTexture( void *native, KMDWORD *surface, KMUINT32 width );

#endif
