/* The sprite library of the NAOMI graphics library: textures drawn as rotated and scaled
   rectangles. */
#ifndef LIBSPR_NLSPRITE_H
#define LIBSPR_NLSPRITE_H

#include "types.h"

/* libnaomi's: a texture's header, its surface and slot, a common texture's place in the slots, and
   a polygon header's words */
typedef struct NLTEXHEAD {
	Sint16	width, height;
	Sint32	type;
	Uint32	*address;
	Sint32	globl_index;
} NLTEXHEAD;

typedef struct NLTEXPARAM {
	Uint32	desc[8];	/* Kamui2's surface */
	Sint32	unk_20[2];
	Sint32	status;		/* 28: 0 when its surface was made, -1 when free */
	Sint32	used;		/* 2c: how many use it */
	Uint32	tsp_size;	/* 30 */
	Uint32	tsp_addr;	/* 34 */
	Sint32	index;		/* 38: its own number, -1 when free */
} NLTEXPARAM;

typedef struct NLTEXLOAD {
	Uint32	loaded;
	Sint32	slot;
} NLTEXLOAD;

typedef struct NLTEXCONTEXT {
	Uint32	pcw;
	Uint32	isp;
	Uint32	tsp;
	Uint32	tex;
} NLTEXCONTEXT;

/* a sprite as the game gives it to nlSprPut */
typedef struct NLSPRITE {
	Sint32	tex;		/* 00: its texture's number, from nl_txt_ofs */
	Float	x, y, z;	/* 04: in the imaginary screen's units */
	Float	sx, sy;		/* 10: its scale */
	Float	u0, v0;		/* 18 */
	Float	u1, v1;		/* 20 */
	Sint32	ang;		/* 28: its rotation */
	Float	alpha;		/* 2c */
	Sint32	trans;		/* 30: its list: 0 opaque, 2 translucent, 4 punch-through, -1 by its alpha */
	Sint32	attr;		/* 34 */
} NLSPRITE;

/* NLSPRITE's attr */
#define NLSPR_PIVOT_X	0x00000003	/* its centre, in halves of its size */
#define NLSPR_PIVOT_Y	0x0000000C
#define NLSPR_PIVOT	( NLSPR_PIVOT_X | NLSPR_PIVOT_Y )
#define NLSPR_FLIP_H	0x00000010
#define NLSPR_FLIP_V	0x00000020
#define NLSPR_DEPTH(attr)	( ( (attr) >> 8 ) & 7 )	/* its depth compare mode, 0 for the usual */
#define NLSPR_FOG	0x00000800
#define NLSPR_BILINEAR	0x00001000
#define NLSPR_FADE	0x00002000	/* coloured by nl_fade_color */
#define NLSPR_CLIP	0x0000C000
#define NLSPR_CLIP_IN	0x00008000
#define NLSPR_CLIP_OUT	0x0000C000
#define NLSPR_SUPER	0x00010000	/* super sampling */

/* a palette of NLobjput_palList */
typedef struct NLPALLIST {
	Sint16	unk_00;
	Sint16	type;		/* 02 */
	void	*data;		/* 04 */
	Sint32	count;		/* 08: how many colours */
} NLPALLIST;

/* a loaded palette: its first 16-colour block, how many blocks it takes and its users */
typedef struct NLPALETTE {
	Sint16	id;		/* 00 */
	Sint8	type;		/* 02 */
	Sint8	size;		/* 03 */
	Sint16	users;		/* 04 */
	Sint16	no;		/* 06 */
} NLPALETTE;

/* what the library keeps of a texture used by sprites: the header words of its polygons, whether
   it has alpha and its size */
typedef struct NLSPRRES {
	NLTEXCONTEXT	context;	/* 00 */
	Uint32	color;		/* 10 */
	Sint32	alpha;		/* 14 */
	Float	width, height;	/* 18 */
} NLSPRRES;

/* libnaomi's global settings for a polygon header's words */
typedef struct NLGP {
	Uint32	pcw;
	Uint32	tsp;
} NLGP;

/* the start of libnaomi's work: the palettes that are loaded, and how many */
typedef struct NLSYSWORK {
	Sint16	unk_00[2];
	Sint16	palettes;	/* 04 */
	Sint16	unk_06;
	Sint32	unk_08[4];
	NLPALETTE	*palette;	/* 18 */
} NLSYSWORK;

extern NLSYSWORK NLSystemWork_;
extern NLTEXPARAM *nl_texture_param;
extern Sint32 nl_txt_ofs;
extern NLTEXLOAD *nl_texture_loadflag;
extern Sint32 nl_palette_direct_mode;
extern Sint32 nl_trnsl_blend_mode;
extern Float nl_fade_color[4];
extern Float nl_projectMatrixWidth, nl_projectMatrixHeight;
extern NLGP nl_or_GP;
extern Uint32 **kmiCurrentVertexBuff;
extern NLPALLIST *NLobjput_palList;

extern Sint32 kmFreeTexture( Uint32 *desc );
extern Float nlSin( Sint32 ang );
extern Float nlCos( Sint32 ang );
extern Sint32 nlCommonTextureGetNextTextureIndex( void );
extern void nlCommonTextureClearTextureIndex( Sint32 index );
extern Sint32 nlLoadTextureMem( NLTEXHEAD *thd, Sint32 index, Uint32 *data );
extern void nlCreateTextureParam( Sint32 index );
extern void nlSetTextureParameter( NLTEXCONTEXT *context, Sint32 num );
extern Sint32 nlSearchPalette( Sint32 type, Sint32 count );
extern void nlSetPaletteMap( Sint32 id, Sint32 count );
extern void nlSetPaletteData( Sint32 entry, void *data, Sint32 count );
extern void nlFreePalette( Sint32 no );

extern void nlInitSprite( void *work, Sint32 nbLoad, Sint32 nbMax );
extern Sint32 nlSpriteLoadTextureOnce( NLTEXHEAD *list, Sint32 *palette, Sint32 index );
extern Sint32 nlSpriteLoadTexture( NLTEXHEAD *list, Sint32 *palette );
extern Sint32 nlSpriteSetGarbagedTexture( NLTEXHEAD *list );
extern Sint32 nlSpriteFreeTextureOnce( NLTEXHEAD *list, Sint32 *palette, Sint32 index );
extern Sint32 nlSpriteFreeTexture( NLTEXHEAD *list, Sint32 *palette );
extern void nlSpriteSetImaginaryScreenSize( Float width, Float height );
extern void nlSpriteGetImaginaryScreenSize( Float *width, Float *height );
extern void nlSprPut( NLSPRITE *spr );
extern Sint32 nlSpriteChangePalette( Sint32 *palette, Sint32 index, Sint32 no );
extern void nlSprPutPosSet( NLSPRITE *spr, Float *x, Float *y, Float w, Float h, Float s, Float c );
extern Uint32 nlSpriteF2ARGB( Float a, Float r, Float g, Float b );
extern void nlSpriteSetVtxContext( NLSPRRES *res, Sint32 index );
extern Sint32 nlSpriteGetNextSpriteIndex( void );
extern void nlSpriteClearSpriteIndex( Sint32 index );

#endif
