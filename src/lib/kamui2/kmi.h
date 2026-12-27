/* Kamui2's upper layer: the state the API keeps between calls, kmiExtension. */
#ifndef KAMUI2_KMI_H
#define KAMUI2_KMI_H

#include "kamui2.h"

/* what kmiExtension says has changed, for the next scene to send to the hardware */
#define KMI_UPDATE_TILES	0x01
#define KMI_UPDATE_FILTER	0x02

typedef struct KMRECT {
	Sint32	x_min;
	Sint32	y_min;
	Sint32	x_max;
	Sint32	y_max;
} KMRECT;

#define KM_MAX_RENDER_TIME	8

/* a native buffer's addresses, as the TA left them */
typedef struct KMNATIVESTATUS {
	KMDWORD	base;
	KMDWORD	unk_04;
	KMDWORD	param_limit;
	KMDWORD	object_limit;
	KMDWORD	param_current;
	KMDWORD	object_next;		/* in words */
} KMNATIVESTATUS;

/* the scene being built: the state of its vertex lists */
typedef struct KMLISTSTATE {
	KMDWORD	list_type;
	KMDWORD	global_param_size;
	KMDWORD	vertex_type;
	KMDWORD	bank;				/* the vertex buffer being filled */
	KMDWORD	pass;
	KMDWORD	max_pass;
	KMDWORD	flags;				/* KM_VERTEX_LIST_ */
} KMLISTSTATE;

#define KM_VERTEX_LIST_MASK_SCENE_STATE		0x03
#define KM_VERTEX_LIST_BEFORE_BEGINING_SCENE	0x00
#define KM_VERTEX_LIST_UNDERCONSTRUCT_SCENE	0x01	/* from kmBeginScene to kmRender */
#define KM_VERTEX_LIST_LAUNCHED_SCENE		0x02	/* from kmRender to kmEndScene */

#define KM_VERTEX_LIST_SUPRESS_TEXTURE_DMA	0x04	/* no texture copies from kmBeginPass to kmEndPass */

#define KM_MAX_VERTEX_BUFFER		8

typedef struct KMLISTBASES {
	KMDWORD	*list[KM_MAX_DISPLAY_LIST];
} KMLISTBASES;

/* a pass of the scene, as kmSetSystemConfiguration is given it */
typedef struct KMPASSINFO {
	KMDWORD	region_array_flag;
	KMDWORD	*vertex_buffer;
	KMUINT32	vertex_buffer_size;
	KMUINT32	direct_transfer_list;
	Float	buffer_size[KM_MAX_DISPLAY_LIST];	/* each list's share of the buffer, in percent */
	KMDWORD	opb_size[KM_MAX_DISPLAY_LIST];
} KMPASSINFO;

/* region_array_flag */
#define KM_PASSINFO_PRESORT					0x01	/* the lists are drawn in order, not sorted */
#define KM_PASSINFO_UA_TRMOD_AS_OPMOD		0x10
#define KM_PASSINFO_UA_OPMOD_AS_TRMOD		0x20
#define KM_PASSINFO_UA_DISCADING_TRANSPOLY	0x40
#define KM_PASSINFO_USE_ANOTHERLIST			0x80	/* a list shares another's object lists */

/* where a pass's vertices are written: what kmBeginPass gives back */
typedef struct KMVERTEXBUFFDESC {
	KMDWORD	**current;			/* the lists' write pointers */
	KMDWORD	*global_param;
	KMLISTSTATE	*list_state;
	KMLISTBASES	**buffer;	/* each vertex buffer's lists */
	KMDWORD	**first_pass;
	KMDWORD	max_bank;
	KMPASSINFO	*pass_info;
	KMDWORD	reserved;
} KMVERTEXBUFFDESC;

/* how Kamui2 is set up: kmSetSystemConfiguration's argument */
typedef struct KMSYSTEMCONFIGSTRUCT {
	KMDWORD	size;
	KMDWORD	flags;				/* KM_CONFIGFLAG_ */
	KMSURFACEDESC	**frame_buffers;
	KMUINT32	frame_buffer_count;
	KMUINT32	strip_buffer_height;
	KMUINT32	texture_memory_size;
	KMUINT32	texture_count;
	KMUINT32	small_vq_count;
	KMDWORD	*texture_work;
	KMVERTEXBUFFDESC	*buffer_desc;
	KMUINT32	vertex_bank_count;
	KMDWORD	*vertex_buffer;
	KMUINT32	vertex_buffer_size;
	KMUINT32	pass_depth;
	KMPASSINFO	pass[KM_MAX_DISPLAY_LIST_PASS];
} KMSYSTEMCONFIGSTRUCT;

#define KM_CONFIGFLAG_ENABLE_CLEAR_FRAMEBUFFER	0x000001
#define KM_CONFIGFLAG_ENABLE_STRIPBUFFER		0x000002
#define KM_CONFIGFLAG_ENABLE_2V_LATENCY			0x000010
#define KM_CONFIGFLAG_NOWAITVSYNC				0x000020
#define KM_CONFIGFLAG_SEPARATE_EACH_PASS		0x000040	/* each pass has a vertex buffer of its own */
#define KM_CONFIGFLAG_ALIGN_TEXTURE_2K_BOUNDARY	0x000100
#define KM_CONFIGFLAG_NOWAIT_FINISH_TEXTUREDMA	0x100000

#define KM_LATENCYMODEL_3V	0
#define KM_LATENCYMODEL_2V	1

/* what kmiFLWCTRLLaunchPacket renders to */
#define KMI_TO_TEXTURE		0
#define KMI_TO_FRAME		1
#define KMI_TO_FRAME_PART	2

typedef struct KMI_STATE {
	KMDWORD	device;				/* KM_DREAMCAST or KM_NAOMI */
	char	*copyright;
	char	*version;
	KMDISPLAYMODE	display_mode;
	Bool	dither;
	Bool	antialias;
	KMDWORD	bpp;
	KMDWORD	update;				/* KMI_UPDATE_ */
	Sint32	vertical_filter;
	Sint32	vertical_filter_mode;
	Bool	flicker_filter;
	Bool	strip_buffer;
	KMDWORD	max_bank;			/* the vertex buffers */
	KMLISTSTATE	list;
	KMDWORD	global_param[24];	/* a pass's global parameters, from its first 32-byte boundary */
	KMLISTBASES	current[KM_MAX_DISPLAY_LIST_PASS];	/* the lists being written, by pass */
	KMLISTBASES	*bases[KM_MAX_VERTEX_BUFFER];
	struct {
		KMLISTBASES	pass[KM_MAX_DISPLAY_LIST_PASS];
	} bank[KM_MAX_VERTEX_BUFFER];	/* each vertex buffer's lists, by pass */
	KMDWORD	direct_transfer_list[KM_MAX_DISPLAY_LIST_PASS];	/* each pass's list sent straight to the TA */
	KMDWORD	vertex_buffer_size[KM_MAX_DISPLAY_LIST_PASS][KM_MAX_DISPLAY_LIST];
	Bool	separated_vbuf;		/* each pass has a vertex buffer of its own */
	void	*ta;				/* the tile accelerator's handle */
	void	*native[2];			/* the native buffers */
	void	*fb[4];				/* the frame buffers */
	KMDWORD	latency_model;		/* KM_LATENCYMODEL_ */
	Sint32	vsync_count;
	KMDWORD	local_memory_size;	/* the video memory */
	KMDWORD	texture_memory_size;
	KMDWORD	native_memory_size;	/* what is left: the two native buffers */
	KMDWORD	frame_buffer_memory_size;
	KMRECT	pixel_clip;			/* set for the next render */
	KMRECT	region_clip;
	KMRECT	*current_region;	/* the region clip of the packet being rendered */
	KMDWORD	eor_time_out;		/* in interrupts */
	KMDWORD	render_time_out_count;
	KMDWORD	obj_overflow_count;
	KMDWORD	itp_overflow_count;
	KMNATIVESTATUS	native_status;	/* the last native buffer's use */
	KMDWORD	max_vertex_size[KM_MAX_DISPLAY_LIST_PASS][KM_MAX_DISPLAY_LIST];
	KMDWORD	last_dma_time[KM_MAX_DISPLAY_LIST_PASS];
	KMDWORD	last_render_time[KM_MAX_RENDER_TIME];	/* a ring of the last renders' times */
	KMDWORD	dma_start_time;		/* when the last pass's DMA started */
	KMDWORD	last_render_time_next;

	Bool	vo_disabled;		/* the picture is blanked */
	KMDWORD	free_run_vsync_count;
	KMRECT	tile_clip;			/* in tiles of 32 pixels */
	Bool	vblank_transition;	/* the scene changes state in the vertical blank */
	Bool	skip_wait_vsync;	/* the scene is not flipped to the display */
	KMDWORD	fatal_error[1];		/* what the fatal error callback is given */
	Bool	align_texture_2kb;	/* textures go on 2KB boundaries */
} KMI_STATE;

extern KMI_STATE kmiExtension;

/* a render packet's stage on its way from the vertex buffers to the display */
#define KMI_PACKET_WAIT_VERTEX		0
#define KMI_PACKET_VERTEX			1
#define KMI_PACKET_WAIT_DMA			2
#define KMI_PACKET_DMA				3
#define KMI_PACKET_WAIT_RENDER		4
#define KMI_PACKET_RENDER			5
#define KMI_PACKET_WAIT_DISPLAY		6
#define KMI_PACKET_DISPLAY			7
#define KMI_PACKET_DISPLAYED		8

#define KMI_MAX_PACKET		8

#define KMI_MAX_FRAME_BUFFER	4
#define KMI_NO_BUFFER			0xFFFFFFFF	/* a packet holds no buffer of this kind */

/* one scene's render packet */
typedef struct KMIPACKET {
	Bool	used;
	Sint32	id;					/* what kmRender returned for it */
	KMDWORD	render_type;		/* KMI_TO_ */
	struct KMIPACKET	*prev;	/* the queue, oldest first */
	struct KMIPACKET	*next;
	KMDWORD	state;				/* KMI_PACKET_ */
	KMDWORD	final_state;		/* the stage it leaves the queue at */
	KMDWORD	vertex_buffer;		/* the buffers it holds locked, or KMI_NO_BUFFER */
	KMDWORD	native_buffer;
	KMDWORD	frame_buffer;
	KMDWORD	dest_fb;			/* the frame buffer it is rendered to */
	Sint32	display_count;		/* the vertical blanks it is shown for, less one */
	Bool	dither;
	Bool	odd;				/* rendered for the odd field */
	Bool	vblank_only;		/* rendered only from the vertical blank */
	void	*native;
	union {
		void	*fb;
		KMSURFACEDESC	*texture;
	} dest;
	KMDWORD	dma_start[KM_MAX_DISPLAY_LIST_PASS][KM_MAX_DISPLAY_LIST];
	KMDWORD	dma_size[KM_MAX_DISPLAY_LIST_PASS][KM_MAX_DISPLAY_LIST];
	KMDWORD	lists[KM_MAX_DISPLAY_LIST_PASS];	/* a bit for each list with vertices */
	KMRECT	pixel_clip;
	KMRECT	region_clip;
} KMIPACKET;

/* the flow control: the render packets going from the vertex buffers to the display */
typedef struct KMIFLOWCTRL {
	KMDWORD	vertex_buffer_count;
	KMDWORD	native_buffer_count;
	KMDWORD	frame_buffer_count;
	KMDWORD	locked_vertex_buffers;	/* a bit for each buffer a packet holds */
	KMDWORD	locked_native_buffers;
	KMDWORD	locked_frame_buffers;
	KMIPACKET	packet[KMI_MAX_PACKET];
	KMDWORD	latency_model;		/* KM_LATENCYMODEL_ */
	void	*native[2];
	void	*fb[KMI_MAX_FRAME_BUFFER];
	KMIPACKET	*current;		/* the scene being built */
	Bool	rendering;
	KMIPACKET	*render;		/* the packet being rendered */
	Bool	displaying;
	KMDWORD	display_fb;			/* the frame buffer shown */
	KMIPACKET	*display;		/* the packet shown */
	Sint32	display_count;		/* the vertical blanks it has still to be shown */
	KMDWORD	passes;
	KMDWORD	next_fb;			/* the frame buffer the next scene is rendered to */
	Sint32	last_dma_id;
	KMDWORD	render_time_out;	/* in vertical blanks */
	KMDWORD	next_packet_id;
} KMIFLOWCTRL;

extern volatile KMIFLOWCTRL kmiFlowCTRLExtension;
extern KMIFLOWCTRL * volatile kmiFlowCTRLObject;	/* set once the flow control is set up */
extern KMDWORD kmiEOL;			/* an end of list, sent for an empty direct list */

/* kmiMiscParam */
typedef struct KMIMISCPARAM {
	Uint8	unk_00[0x14];
	KMDWORD	texture_stride_width;	/* for textures rendered with KM_SURFACEFLAGS_STRIDE */
	Uint8	unk_18[0x30 - 0x18];
} KMIMISCPARAM;

extern KMIMISCPARAM kmiMiscParam;

extern KMSTATUS kmiQueryFinishAllPacket( void );
extern void kmiFLWCTRLInitFLWControl( void );
extern KMSTATUS kmiFLWCTRLRotateReadyQueue( Bool display );
extern void kmiSetupRender( KMDWORD native_buffer, void *native );
extern KMSTATUS kmResetRenderer( void );
#define KM_MAX_NATIVE_BUFFER	2
#define KMI_NATIVE_RESERVE		0x40000	/* kept for the native buffers when the textures would take it */
#define KMI_SQ_ADDRESS			0x10000000	/* the TA's input, by the store queues */

extern void kmiHolizontalStripBufferArray( void *args );
extern void kmiVRightArray( void *args );
extern KMSTATUS kmiCheckSysConfigSetting( KMSYSTEMCONFIGSTRUCT *config );
extern KMSTATUS kmiCalculateWorkSize( KMSYSTEMCONFIGSTRUCT *config );
extern KMSTATUS kmiSetNativeBufferInfo( KMSYSTEMCONFIGSTRUCT *config );
extern KMSTATUS kmiAllocateFB( KMSYSTEMCONFIGSTRUCT *config );
extern KMSTATUS kmiSetVertexBufferBase( KMSYSTEMCONFIGSTRUCT *config );
extern KMSTATUS kmiInitVertexBufferDesc( KMSYSTEMCONFIGSTRUCT *config );
extern KMSTATUS kmiSetFBSurfaceDesc( KMSYSTEMCONFIGSTRUCT *config );
extern KMSTATUS kmiSetDisplayClipSize( void );
extern KMSTATUS kmiFLWCTRLGetRenderPacket( KMVERTEXBUFFDESC *desc, KMDWORD latency );
extern KMSTATUS kmiFLWCTRLStartPass( KMVERTEXBUFFDESC *desc );
extern KMSTATUS kmiFLWCTRLFinalizePass( KMVERTEXBUFFDESC *desc );
extern Bool kmiFLWCTRLCheckFreeNBuf( void );
extern KMSTATUS kmWaitVBlank( void );
extern Sint32 kmiFLWCTRLLaunchPacket( KMDWORD type, Bool flip, Bool dither, KMSURFACEDESC *texture );

#endif
