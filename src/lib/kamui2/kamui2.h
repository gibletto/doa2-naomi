/* Kamui2's own types and status codes, as its API has them, and the calls between its modules. */
#ifndef KAMUI2_KAMUI2_H
#define KAMUI2_KAMUI2_H

#include "types.h"

/* the library's NULL is a plain 0, an int */
#undef NULL
#define NULL	0

typedef Uint32	KMDWORD;
typedef unsigned int	KMUINT32;
typedef Sint32	KMSTATUS;
typedef Uint32	KMPALETTEMODE;

/* checks of the arguments (KMY_CHECK in the Darkness layer): they are built to nothing */
#define KM_CHECK( x )	while( 0 ) { }
#define KMY_CHECK( x )	while( 0 ) { }

#define KMSTATUS_SUCCESS	0
#define KMSTATUS_INVALID_DISPLAY_MODE	1
#define KMSTATUS_NOT_ENOUGH_MEMORY	3
#define KMSTATUS_UNDER_RENDER	102
#define KMSTATUS_FINISH_RENDER	103
#define KMSTATUS_UNDER_DISPLAY	104
#define KMSTATUS_FINISH_ALL_SEQUENCE	105
#define KMSTATUS_UNDER_DMA		0x100
#define KMSTATUS_FINISH_DMA		0x101

/* video memory by its 64-bit path, as textures are laid out */
#define VRAM_64BIT		0xA4000000
#define VRAM_32BIT		0xA5000000
#define KMSTATUS_ERROR	0xEEEE

/* the machine kmInitDevice is given */
#define KM_DREAMCAST	0x00000
#define KM_NAOMI		0x10000

/* the lists of a pass: opaque polygons and modifiers, translucent polygons and modifiers, punch-through */
#define KM_MAX_DISPLAY_LIST			5
#define KM_MAX_DISPLAY_LIST_PASS	8
#define KM_OPAQUE_POLYGON			0
#define KM_OPAQUE_MODIFIER			1
#define KM_TRANS_POLYGON			2
#define KM_TRANS_MODIFIER			3
#define KM_PUNCHTHROUGH_POLYGON		4

/* the frame buffer's pixel formats */
typedef enum {
	KM_DSPBPP_RGB565 = 0,
	KM_DSPBPP_RGB555 = 1,
	KM_DSPBPP_ARGB4444 = 2,
	KM_DSPBPP_ARGB1555 = 3,
	KM_DSPBPP_RGB888 = 4,
	KM_DSPBPP_ARGB8888 = 5
} KMBPPMODE;

/* the video standards */
#define KM_NTSC		0

/* a display mode, by its bits */
typedef enum KMDISPLAYMODE {
	KM_VGA = 0x01,				/* 31kHz, never interlaced */
	KM_PAL = 0x02,
	KM_DSPMODE_INTERLACE = 0x04,
	KM_DSPMODE_PSEUDONONINTERLACE = 0x08,
	KM_DSPMODE_WIDTH_640 = 0x10,
	KM_DSPMODE_HEIGHT_480 = 0x20
} KMDISPLAYMODE;

#define KM_PALETTE_ENTRY	1024	/* the colours of the palette RAM */

/* a texture or frame buffer in video memory */
typedef struct KMSURFACEDESC {
	KMDWORD	type;				/* its low half: KM_SURFACETYPE_ */
	KMDWORD	bit_depth;
	KMDWORD	pixel_format;
	KMDWORD	width;
	KMDWORD	height;
	KMDWORD	size;				/* in bytes */
	KMDWORD	flags;
	void	*surface;
} KMSURFACEDESC;

#define KM_SURFACETYPE_FRAMEBUFFER		1
#define KM_SURFACETYPE_SMALLVQ_TEXTURE	3

#define KM_SURFACEFLAGS_STRIPBUFFER		0x01
#define KM_SURFACEFLAGS_STRIDE			0x02000000	/* rendered to with kmiMiscParam's stride */

/* bit_depth */
#define KM_BITDEPTH_16	1
#define KM_BITDEPTH_24	2
#define KM_BITDEPTH_32	3

/* a whole palette, as the calls take it */
typedef struct KMPALETTEDATA {
	KMDWORD	dwPaletteData[KM_PALETTE_ENTRY];
} KMPALETTEDATA;

/* what kmGetSystemMetrics fills in */
#define KMSYSTEMMETRICS_VERTEXBUFFER_INFO	0x01
#define KMSYSTEMMETRICS_RENDERPERFORM_INFO	0x02
#define KMSYSTEMMETRICS_TIMEOUT_INFO		0x04
#define KMSYSTEMMETRICS_FRAMEBUFFER_INFO	0x08
#define KMSYSTEMMETRICS_NATIVE_INFO			0x10

typedef struct KMSYSTEMMETRICS {
	KMDWORD	flags;				/* KMSYSTEMMETRICS_, what to fill in */
	KMDWORD	last_render_time[8];	/* the latest first */
	KMDWORD	last_dma_time[8];	/* by pass */
	KMDWORD	current_time_out_count;
	KMDWORD	dma_time_out_count;
	KMDWORD	render_time_out_count;
	KMDWORD	obj_overflow_count;
	KMDWORD	param_overflow_count;
	KMDWORD	param_current;
	KMDWORD	obj_current;
	KMDWORD	obj_limit;
	KMDWORD	param_limit;
	KMDWORD	vertex_buffer_size[8][5];	/* by pass and list */
	KMDWORD	max_vertex_size[8][5];
	KMDWORD	reserved[16];
} KMSYSTEMMETRICS;

#endif
