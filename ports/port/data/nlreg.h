/* nlreg.h: the library's hardware places as a host has them, in place of the decompilation's nlreg.h, whose guard
   port_prefix.h has defined already: should that one be found first, its names are missing and the build stops. */
#ifndef HOST_NLREG_H
#define HOST_NLREG_H

/* texture memory by its 64-bit view, which only surfaces' numbers are added to */
#define VRAM_64BIT	0xA4000000

/* the store queues are ordinary memory, which prefetch reads (port/nl/nl_port.h: NL_SQ_BASE); their address registers do
   nothing, and nor does the part of the frame buffer drawn in */
#define SQ_AREA		0xB0000000
#define SQ_MASK		0x03FFFFFF
#define CCN_QACR0	( ( Uint32 )&host_qacr[0] )
#define CCN_QACR1	( ( Uint32 )&host_qacr[1] )
#define PVR_FB_X_CLIP	( ( Uint32 )&host_fb_clip[0] )
#define PVR_FB_Y_CLIP	( ( Uint32 )&host_fb_clip[1] )

#endif
