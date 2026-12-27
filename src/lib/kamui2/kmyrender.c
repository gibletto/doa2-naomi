/* kmyrender: the pixel format and dither of a native buffer's renders. */
#include "kmy.h"

#define KMY_FB_W_PACKMODE		0x07	/* FB_W_CTRL's pixel format */
#define KMY_FB_W_DITHER			0x08

KMSTATUS kmySetRenderBpp( void *native, Sint32 bpp )
{
	KMSTATUS	status;			/* never set: the success returns garbage */
	KMDWORD	packmode;
	KMYRENDERPACKET	*render;
	KMYFRAME	*frame;

	if( kmyiCheckNativeHandle( native ) == FALSE ) {
		return KMSTATUS_ERROR;
	}
	frame = (KMYFRAME *)native;
	render = frame->render;
	switch( bpp ) {
	case KM_DSPBPP_ARGB1555:
		packmode = 3;
		break;
	case KM_DSPBPP_RGB565:
		packmode = 1;
		break;
	case KM_DSPBPP_RGB555:
		packmode = 0;
		break;
	case KM_DSPBPP_ARGB4444:
		packmode = 2;
		break;
	case KM_DSPBPP_RGB888:
		packmode = 4;			/* 24 bits, packed */
		break;
	case KM_DSPBPP_ARGB8888:
		packmode = 6;
		break;
	default:
		packmode = 1;
		break;
	}
	render->fb_w_ctrl &= ~KMY_FB_W_PACKMODE;
	render->fb_w_ctrl |= packmode & KMY_FB_W_PACKMODE;
	return status;
}

KMSTATUS kmySetDitherMode( void *native, Bool dither )
{
	KMSTATUS	status;			/* never set: the success returns garbage */
	KMYRENDERPACKET	*render;
	KMYFRAME	*frame;

	if( kmyiCheckNativeHandle( native ) == FALSE ) {
		return KMSTATUS_ERROR;
	}
	frame = (KMYFRAME *)native;
	render = frame->render;
	if( dither ) {
		render->fb_w_ctrl |= KMY_FB_W_DITHER;
	} else {
		render->fb_w_ctrl &= ~KMY_FB_W_DITHER;
	}
	return status;
}
