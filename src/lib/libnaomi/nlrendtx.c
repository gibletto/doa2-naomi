/* nlrendtx: render textures of the NAOMI graphics library: a table of textures the scene can be
   drawn into, and the window and projection set up while it is. */
#include "nl_tex.h"
#include "nlsystem.h"
#include "nlreg.h"

/* a render texture: its texture number, its slot, its size and the part of it drawn into */
typedef struct NLRENDERTEX {
	Sint32	num;		/* 00: -1 when free */
	Sint32	slot;		/* 04: its place in nl_texture_param */
	Sint16	width;		/* 08: rounded up to a power of two */
	Sint16	height;		/* 0a */
	Sint16	view_width;	/* 0c: no wider than the screen */
	Sint16	view_height;	/* 0e */
} NLRENDERTEX;

/* the table, the one being drawn into and the window it replaced */
typedef struct NLRENDERTEXWORK {
	NLRENDERTEX	*list;		/* 00 */
	Sint32	count;		/* 04 */
	Sint32	current;	/* 08: -1 when none */
	Float	left, top;	/* 0c */
	Float	width, height;	/* 14 */
} NLRENDERTEXWORK;

#define KM_TEXTURE_RECTANGLE	0x0900
#define KM_TEXTURE_STRIDE	0x0B00
#define KM_TEXTURE_RGB565	0x0001

extern Sint32 nl_multi_pass;
extern Uint32 *kmiCurrentVertexBuff;
extern KMVERTEXBUFFDESC nl_vertex_buffer;
extern KMSYSTEMCONFIGSTRUCT nl_system_config;
extern Float nl_windowSizeWidth, nl_windowSizeHeight, nl_windowSizeLeft, nl_windowSizeTop;
extern Sint8 nlCurrentMatrixMode;
extern void nlSetWindowSize( Float left, Float top, Float width, Float height );
extern void nlMatrixMode( Sint32 mode );
extern void nl_set_cnv_proj_pers( void );
extern Sint32 nlCommonTextureGetNextTextureIndex( void );
extern void nlCommonTextureClearTextureIndex( Sint32 slot );
extern void nlCreateTextureParam( Sint32 num );
extern void kmBeginScene( KMSYSTEMCONFIGSTRUCT *config );
extern void kmEndScene( KMSYSTEMCONFIGSTRUCT *config );
extern void kmBeginPass( KMVERTEXBUFFDESC *buff );
extern void kmEndPass( KMVERTEXBUFFDESC *buff );
extern Sint32 kmRenderTexture( KMSURFACEDESC *desc, Uint32 flags );

Sint32 nlRenderTextureSet_Sub( Uint32 id, Sint32 num, Sint32 width, Sint32 height, Sint32 rect );

NLRENDERTEXWORK nl_render_texture_work;

/* the table in buf (32-byte aligned), of count textures, all free */
void nlRenderTextureInit( void *buf, Sint32 count )
{
	NLRENDERTEX *p;

	p = (NLRENDERTEX *)( ( (Uint32)buf + 31 ) & ~31 );
	nl_render_texture_work.list = p;
	if( count < 0 )
		count = 0;
	nl_render_texture_work.count = count;
	nl_render_texture_work.current = -1;
	while( count-- > 0 ){
		p->num = -1;
		p->slot = -1;
		p++;
	}
}

/* render texture id as texture number num, width by height: a rectangle texture or a stride one */
Sint32 nlRenderTextureSet( Uint32 id, Sint32 num, Sint32 width, Sint32 height )
{
	return nlRenderTextureSet_Sub( id, num, width, height, 1 );
}

Sint32 nlRenderTextureSet_Stride( Uint32 id, Sint32 num, Sint32 width, Sint32 height )
{
	return nlRenderTextureSet_Sub( id, num, width, height, 0 );
}

/* makes its surface; -1 when id or num is taken or out of range */
Sint32 nlRenderTextureSet_Sub( Uint32 id, Sint32 num, Sint32 width, Sint32 height, Sint32 rect )
{
	Sint32 w, h;
	Sint32 slot, first, n, ret;
	NLTEXPARAM *param;
	NLRENDERTEX *tex;

	first = num;	/* the caller's number; num becomes its place in the load table */
	tex = nl_render_texture_work.list;
	if( id > nl_render_texture_work.count )
		return -1;
	if( num < 0 )
		return -1;
	tex += id;
	if( tex->num >= 0 )
		return -1;
	if( width <= 32 )
		w = 32;
	else if( width <= 64 )
		w = 64;
	else if( width <= 128 )
		w = 128;
	else if( width <= 256 )
		w = 256;
	else if( width <= 512 )
		w = 512;
	else
		w = 1024;
	if( height <= 32 )
		h = 32;
	else if( height <= 64 )
		h = 64;
	else if( height <= 128 )
		h = 128;
	else if( height <= 256 )
		h = 256;
	else
		h = 512;
	num += nl_txt_ofs;
	if( nl_texture_loadflag[num].loaded )
		return -1;
	nl_texture_loadflag[num].loaded = 1;
	nl_texture_loadflag[num].slot = nlCommonTextureGetNextTextureIndex();
	slot = nl_texture_loadflag[num].slot;
	param = &nl_texture_param[slot];
	if( param->used )
		return -1;
	if( rect )
		ret = kmCreateTextureSurface( &param->desc, w, h, KM_TEXTURE_RECTANGLE | KM_TEXTURE_RGB565 );
	else
		ret = kmCreateTextureSurface( &param->desc, w, h, KM_TEXTURE_STRIDE | KM_TEXTURE_RGB565 );
	n = slot;	/* a copy: a guess, only the match supports it */
	nl_texture_param[n].status = ret;
	nlCreateTextureParam( slot );
	param->index = slot;
	param->used = 1;
	tex = nl_render_texture_work.list;
	tex += id;
	tex->num = first;
	tex->slot = slot;
	tex->width = w;
	tex->height = h;
	if( w > nl_scr.width )
		w = nl_scr.width;
	if( h > nl_scr.height )
		h = nl_scr.height;
	tex->view_width = w;
	tex->view_height = h;
	return ret;
}

/* frees render texture id and its surface */
void nlRenderTextureFree( Uint32 id )
{
	NLRENDERTEX *p;
	Sint32 n, slot;

	p = nl_render_texture_work.list;
	if( id > nl_render_texture_work.count )
		return;
	p += id;
	n = p->num;
	if( n < 0 )
		return;
	p->num = -1;
	p->slot = -1;
	n += nl_txt_ofs;
	if( nl_texture_loadflag[n].loaded == 0 )
		return;
	nl_texture_loadflag[n].loaded = 0;
	slot = nl_texture_loadflag[n].slot;
	nl_texture_loadflag[n].slot = -1;
	nlCommonTextureClearTextureIndex( slot );
	if( nl_texture_param[slot].used == 0 )
		return;
	if( nl_texture_param[slot].status == 0 )
		kmFreeTexture( &nl_texture_param[slot].desc );
	nl_texture_param[slot].status = -1;
	nl_texture_param[slot].used = 0;
	nl_texture_param[slot].index = -1;
}

void nlRenderTextureFreeAll( void )
{
	Sint32 i;

	for( i = 0; i < nl_render_texture_work.count; i++ )
		nlRenderTextureFree( i );
}

/* draws what follows into render texture id: its window, and the projection made for it */
void nlRenderTextureBegin( Uint32 id )
{
	NLRENDERTEX *p;
	Sint32 mode;

	p = nl_render_texture_work.list;
	if( nl_render_texture_work.current >= 0 ){
		nl_render_texture_work.current = -1;
		nlSetWindowSize( nl_render_texture_work.left, nl_render_texture_work.top,
			nl_render_texture_work.width, nl_render_texture_work.height );
	}
	if( id > nl_render_texture_work.count )
		return;
	p += id;
	if( p->num < 0 )
		return;
	if( p->slot < 0 )
		return;
	nl_render_texture_work.current = id;
	nl_render_texture_work.left = nl_windowSizeLeft;
	nl_render_texture_work.top = nl_windowSizeTop;
	nl_render_texture_work.width = nl_windowSizeWidth;
	nl_render_texture_work.height = nl_windowSizeHeight;
	nlSetWindowSize( 0.0f, 0.0f, p->view_width, p->view_height );
	mode = nlCurrentMatrixMode;
	nlMatrixMode( 3 );
	nl_set_cnv_proj_pers();
	nlMatrixMode( mode );
}

/* renders the scene into the current render texture, and puts back the window */
void nlRenderTextureEnd( void )
{
	NLRENDERTEX *p;
	Sint32 slot;
	Sint32 mode;

	p = nl_render_texture_work.list;
	if( nl_render_texture_work.current < 0 )
		return;
	p += nl_render_texture_work.current;
	slot = p->slot;
	if( nl_texture_param[slot].status == 0 ){
		if( nl_multi_pass == 0 ){
			kmEndPass( &nl_vertex_buffer );
			kmRenderTexture( &nl_texture_param[slot].desc, 0 );
			kmEndScene( &nl_system_config );
			kmBeginScene( &nl_system_config );
			kmBeginPass( &nl_vertex_buffer );
			kmiCurrentVertexBuff = nl_vertex_buffer.pBuffer;
		}else
			kmRenderTexture( &nl_texture_param[slot].desc, 0 );
	}
	*(Uint32 *)PVR_FB_X_CLIP = ( p->view_width - 1 ) << 16;
	*(Uint32 *)PVR_FB_Y_CLIP = ( p->view_height - 1 ) << 16;
	nl_render_texture_work.current = -1;
	nlSetWindowSize( nl_render_texture_work.left, nl_render_texture_work.top,
		nl_render_texture_work.width, nl_render_texture_work.height );
	mode = nlCurrentMatrixMode;
	nlMatrixMode( 3 );
	nl_set_cnv_proj_pers();
	nlMatrixMode( mode );
}

KMSURFACEDESC *nlRenderTextureGetSurfaceFromID( Uint32 id )
{
	NLRENDERTEX *p;
	Sint32 slot;

	p = nl_render_texture_work.list;
	p += id;
	slot = p->slot;
	return &nl_texture_param[slot].desc;
}

/* the surface being drawn into, 0 when none */
KMSURFACEDESC *nlRenderTextureGetCurrentSurface( void )
{
	NLRENDERTEX *p;
	Sint32 id;
	Sint32 slot;

	id = nl_render_texture_work.current;
	p = nl_render_texture_work.list;
	if( id < 0 )
		return 0;
	if( (Uint32)id > nl_render_texture_work.count )
		return 0;
	p += id;
	if( p->num < 0 )
		return 0;
	if( p->slot < 0 )
		return 0;
	slot = p->slot;
	return &nl_texture_param[slot].desc;
}

void nlRenderTextureGetSizeFromID( Uint32 id, Sint32 *width, Sint32 *height )
{
	NLRENDERTEX *p;

	p = nl_render_texture_work.list;
	p += id;
	*width = p->width;
	*height = p->height;
}

void nlRenderTextureGetCurrentSize( Sint32 *width, Sint32 *height )
{
	NLRENDERTEX *p;

	p = nl_render_texture_work.list;
	p += nl_render_texture_work.current;
	*width = p->width;
	*height = p->height;
}
