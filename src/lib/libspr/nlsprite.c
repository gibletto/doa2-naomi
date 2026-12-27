/* nlsprite: the sprites of the NAOMI graphics library: loading their textures and palettes, and
   drawing them through the store queues. Built without optimisation. */
#include "nlsprite.h"
#include "../libnaomi/nlreg.h"

/* a texture format, from its control word, and the two that use a palette */
#define TEX_FORMAT( tex )	( ( ( tex ) >> 27 ) & 7 )
#define TEX_PAL4	5
#define TEX_PAL8	6

/* the palette's place in the texture control word */
#define TEX_PALETTE_MASK	0x07E00000
#define TEX_PALETTE_SHIFT	21

/* the store queues, their address registers and the instruction that sends one */
#define SQ_QACR		( (volatile Uint32 *)CCN_QACR0 )
#define PREFETCH( p )	_builtin_prefetch( (void *)( p ) )

Sint32 nlSprLibErrID;
static Sint16 *nl_sprno_trans_tbl;	/* each texture's place in nl_SprRes, or -1 */
static Sint32 nl_SprLoadMax;
static Uint32 *nl_sprite_loadbit;	/* a bit for each place in use */
static NLSPRRES *nl_SprRes;
static Float nl_spr_img_size[2];	/* 1 / the imaginary screen's size */
static Float nl_sprImaginaryScreenSize[2];

/* a texture's side, by its three bits of the TSP word */
static const Float nl_sprTextureSize[8] = { 8.0f, 16.0f, 32.0f, 64.0f, 128.0f, 256.0f, 512.0f, 1024.0f };

/* Shares the work out for nbLoad textures loaded at once, of nbMax. */
void nlInitSprite( void *work, Sint32 nbLoad, Sint32 nbMax )
{
	Sint32 i;

	nlSprLibErrID = -1;
	if( nbLoad > nbMax ){
		nlSprLibErrID = 0;
		for( ;; )
			;
	}
	nlSpriteSetImaginaryScreenSize( 640.0f, 480.0f );
	nl_SprLoadMax = nbLoad;
	nl_sprno_trans_tbl = work;
	work = (void *)( ( (Sint32)work + nbMax * 2 + 3 ) & ~3 );
	nl_sprite_loadbit = work;
	work = (void *)( ( (Sint32)work + ( nbLoad + 31 ) / 32 * 4 + 3 ) & ~3 );
	nl_SprRes = work;
	for( i = 0; i < nbMax; i++ )
		nl_sprno_trans_tbl[i] = -1;
	for( i = 0; i < ( nl_SprLoadMax + 31 ) / 32; i++ )
		nl_sprite_loadbit[i] = 0;
}

/* Loads a texture of a list and, if it uses one, its palette. */
Sint32 nlSpriteLoadTextureOnce( NLTEXHEAD *list, Sint32 *palette, Sint32 index )
{
	Sint32 num;
	Sint32 no;
	Sint32 unused;	/* not used */
	NLTEXHEAD *thd;
	NLTEXPARAM *param;
	NLSPRRES *res;
	Sint32 format;
	Sint32 pal;
	Sint32 err;
	Sint32 n;

	n = index;
	num = nl_txt_ofs + index;
	thd = &list[n];
	index = num;
	if( !nl_texture_loadflag[index].loaded )
		nl_texture_loadflag[index].slot = nlCommonTextureGetNextTextureIndex();
	nl_texture_loadflag[index].loaded++;
	index = nl_texture_loadflag[index].slot;
	param = &nl_texture_param[index];
	if( nl_sprno_trans_tbl[num] == -1 )
		nl_sprno_trans_tbl[num] = nlSpriteGetNextSpriteIndex();
	no = nl_sprno_trans_tbl[num];
	if( param->used == 0 ){
		if( ( err = nlLoadTextureMem( thd, index, thd->address ) ) != 0 ){
			nlSprLibErrID = 1;
			return err;
		}
		nlCreateTextureParam( index );
		param->index = index;
		nlSpriteSetVtxContext( &nl_SprRes[no], index );
	} else {
		/* loaded already */
	}
	param->used++;
	if( palette ){
		pal = palette[n];
		res = &nl_SprRes[no];
		format = TEX_FORMAT( res->context.tex );
		if( !nl_palette_direct_mode ){
			if( NLobjput_palList && ( format == TEX_PAL4 || format == TEX_PAL8 ) && pal < NLSystemWork_.palettes ){
				NLPALETTE *p;
				NLPALLIST *src;
				Sint32 id;
				Sint32 count;

				p = NLSystemWork_.palette;
				src = &NLobjput_palList[pal];
				p += pal;
				if( p->users != 0 ){
					p->users++;
					id = p->id;
				} else {
					p->type = src->type;
					p->size = ( src->count + 15 ) >> 4;
					p->users = 1;
					p->no = pal;
					count = src->count;
					if( ( id = nlSearchPalette( src->type, count ) ) >= 0 ){
						p->id = id;
						nlSetPaletteMap( id, count );
						nlSetPaletteData( id << 4, src->data, count );
					} else
						id = 0;
				}
				res->context.tex = ( res->context.tex & ~TEX_PALETTE_MASK ) | ( id << TEX_PALETTE_SHIFT );
			}
		} else if( format == TEX_PAL4 || format == TEX_PAL8 ){
			Sint32 bank;

			bank = pal;
			res->context.tex = ( res->context.tex & ~TEX_PALETTE_MASK ) | ( bank << TEX_PALETTE_SHIFT );
		}
	}
	return 0;
}

/* Loads all the textures of a list. */
Sint32 nlSpriteLoadTexture( NLTEXHEAD *list, Sint32 *palette )
{
	NLTEXHEAD *thd;
	Sint32 ret;
	Sint32 i;

	ret = 0;
	i = 0;
	thd = list;
	while( thd->type != -1 ){
		ret |= nlSpriteLoadTextureOnce( list, palette, i );
		thd++;
		i++;
	}
	return ret;
}

/* Sets the textures of a list again after the texture memory was tidied up. Gives back -1 if one
   isn't loaded. */
Sint32 nlSpriteSetGarbagedTexture( NLTEXHEAD *list )
{
	NLTEXHEAD *thd;
	Uint32 pal;
	Sint32 ret;
	Sint32 index;
	Sint32 num;
	Sint32 no;

	ret = 0;
	thd = list;
	for( num = nl_txt_ofs; thd->type != -1; thd++, num++ ){
		index = num;
		if( nl_texture_loadflag[index].loaded == 0 ){
			ret = -1;
		} else {
			index = nl_texture_loadflag[index].slot;
			no = nl_sprno_trans_tbl[num];
			pal = nl_SprRes[no].context.tex & TEX_PALETTE_MASK;
			nlSetTextureParameter( &nl_SprRes[no].context, index );
			nl_SprRes[no].context.tex |= pal;
		}
	}
	return ret;
}

/* Frees a texture of a list and, if it uses one, its palette. */
Sint32 nlSpriteFreeTextureOnce( NLTEXHEAD *list, Sint32 *palette, Sint32 index )
{
	Sint32 num;
	Sint32 slot;
	Sint32 no;
	Sint32 unused1;	/* not used */
	NLTEXHEAD *thd;
	Sint32 unused2;	/* not used */
	Sint32 err;
	NLSPRRES *res;
	Sint32 format;
	Sint32 pal;
	Sint32 n;

	n = index;
	num = nl_txt_ofs + index;
	thd = &list[n];
	index = num;
	if( nl_texture_loadflag[index].loaded > 0 ){
		nl_texture_loadflag[index].loaded--;
		if( nl_texture_loadflag[index].loaded == 0 ){
			slot = nl_texture_loadflag[index].slot;
			if( !nl_texture_param[slot].status ){
				if( ( err = kmFreeTexture( nl_texture_param[slot].desc ) ) ){
					nlSprLibErrID = 2;
					return err;
				}
			}
			nl_texture_param[slot].used = 0;
			nl_texture_param[slot].index = -1;
			no = nl_sprno_trans_tbl[index];
			nlCommonTextureClearTextureIndex( slot );
			nlSpriteClearSpriteIndex( no );
			nl_texture_loadflag[index].slot = -1;
			nl_sprno_trans_tbl[index] = -1;
			if( !nl_palette_direct_mode ){
				if( palette ){
					pal = palette[n];
					res = &nl_SprRes[no];
					format = TEX_FORMAT( res->context.tex );
					if( NLobjput_palList && ( format == TEX_PAL4 || format == TEX_PAL8 ) )
						nlFreePalette( pal );
				}
			}
		}
	}
	return 0;
}

/* Frees all the textures of a list. */
Sint32 nlSpriteFreeTexture( NLTEXHEAD *list, Sint32 *palette )
{
	NLTEXHEAD *thd;
	Sint32 ret;
	Sint32 i;

	ret = 0;
	i = 0;
	thd = list;
	while( thd->type != -1 ){
		ret |= nlSpriteFreeTextureOnce( list, palette, i );
		thd++;
		i++;
	}
	return ret;
}

/* Sets the size of the screen that the sprites' places and sizes are in. */
void nlSpriteSetImaginaryScreenSize( Float width, Float height )
{
	nl_spr_img_size[0] = 1.0f / width;
	nl_spr_img_size[1] = 1.0f / height;
	nl_sprImaginaryScreenSize[0] = width;
	nl_sprImaginaryScreenSize[1] = height;
}

void nlSpriteGetImaginaryScreenSize( Float *width, Float *height )
{
	*width = nl_sprImaginaryScreenSize[0];
	*height = nl_sprImaginaryScreenSize[1];
}

/* Draws a sprite: a header and a quad, straight into the vertex buffer of its list. */
void nlSprPut( NLSPRITE *spr )
{
	Float z;
	Float w, h;
	NLSPRRES *res;
	Float x[4];
	Float y[4];
	Float s, c;
	Sint32 depth;
	Float u0, u1;
	Float v0, v1;
	Sint32 trans;
	Float alpha;
	Sint32 no;
	Uint32 u0bits, u1bits;
	Uint32 v0bits, v1bits;
	union { Float f; Uint32 l; } bits;

	if( ( no = nl_sprno_trans_tbl[spr->tex] ) == -1 )
		return;
	res = &nl_SprRes[no];
	switch( spr->trans ){
	default:
		alpha = spr->alpha;
		trans = 0;
		if( alpha < 1.0f || res->alpha )
			trans = 1;
		break;
	case 0:
		trans = 0;
		break;
	case 2:
	case 4:
		alpha = spr->alpha;
		trans = 1;
		break;
	}
	w = res->width * spr->sx * 0.5f;
	h = res->height * spr->sy * 0.5f;
	z = 1.0f / spr->z;
	s = nlSin( spr->ang );
	c = nlCos( spr->ang );
	nlSprPutPosSet( spr, x, y, w, h, s, c );
	{
		Float sx, sy;
		Sint32 i;

		sx = nl_spr_img_size[0] * nl_projectMatrixWidth;
		sy = nl_spr_img_size[1] * nl_projectMatrixHeight;
		for( i = 0; i < 4; i++ ){
			x[i] *= sx;
			y[i] *= sy;
		}
	}
	res->context.pcw &= 0xF8FCFFFF;
	res->context.isp &= 0x1FFFFFFF;
	res->context.tsp &= 0x03278FFF;
	if( spr->attr & NLSPR_FOG ){
		/* the fog bits stay clear: the table's fog */
	} else
		res->context.tsp |= 0x00800000;
	if( spr->attr & NLSPR_BILINEAR )
		res->context.tsp |= 0x00002000;
	if( spr->attr & NLSPR_SUPER )
		res->context.tsp |= 0x00001000;
	if( ( depth = NLSPR_DEPTH( spr->attr ) ) == 0 )
		depth = 4;
	res->context.isp |= depth << 29;
	if( trans ){
		if( spr->trans == 4 ){
			res->context.tsp |= 0x94100000;
			res->context.pcw |= 0x04000000;
		} else {
			res->context.tsp |= ( ( nl_trnsl_blend_mode ^ 0xFC ) << 24 ) | 0x00100000;
			res->context.pcw |= 0x02000000;
		}
	} else {
		res->context.tsp |= 0x20080000;
		alpha = 1.0f;
	}
	if( spr->attr & NLSPR_FADE )
		res->color = nlSpriteF2ARGB( alpha, nl_fade_color[0], nl_fade_color[1], nl_fade_color[2] );
	else
		res->color = nlSpriteF2ARGB( alpha, 1.0f, 1.0f, 1.0f );
	{
		Sint32 flip;

		flip = spr->attr & ( NLSPR_FLIP_H | NLSPR_FLIP_V );
		u0 = spr->u0;
		u1 = spr->u1;
		if( flip & NLSPR_FLIP_H ){
			u0 = 1.0f - u0;
			u1 = 1.0f - u1;
		}
		v0 = spr->v0;
		v1 = spr->v1;
		if( flip & NLSPR_FLIP_V ){
			/* a texture's first line is its bottom one */
		} else {
			v0 = 1.0f - v0;
			v1 = 1.0f - v1;
		}
	}
	switch( spr->attr & NLSPR_CLIP ){
	case NLSPR_CLIP_IN:
		res->context.pcw |= 0x00020000;
		break;
	case NLSPR_CLIP_OUT:
		res->context.pcw |= 0x00030000;
		break;
	}
	bits.f = u0;
	u0bits = bits.l & 0xFFFF0000;
	bits.f = u1;
	u1bits = bits.l & 0xFFFF0000;
	bits.f = v0;
	v0bits = bits.l >> 16;
	bits.f = v1;
	v1bits = bits.l >> 16;
	{
		Uint32 *p;
		Sint32 list;
		volatile Uint32 *qacr;

		list = spr->trans;
		if( list == -1 )
			list = trans ? 2 : 0;
		p = kmiCurrentVertexBuff[list];
		qacr = SQ_QACR;
		qacr[1] = qacr[0] = (Uint32)p >> 24;
		p = (Uint32 *)( ( (Uint32)p & SQ_MASK ) | SQ_AREA );
		p[0] = res->context.pcw | nl_or_GP.pcw;
		p[1] = res->context.isp;
		p[2] = res->context.tsp | nl_or_GP.tsp;
		p[3] = res->context.tex;
		p[4] = res->color;
		PREFETCH( p );
		p += 8;
		p[0] = 0xFFFFFFFF;
		p[1] = ( (Uint32 *)x )[0];
		p[2] = ( (Uint32 *)y )[0];
		( (Float *)p )[3] = z;
		p[4] = ( (Uint32 *)x )[1];
		p[5] = ( (Uint32 *)y )[1];
		( (Float *)p )[6] = z;
		p[7] = ( (Uint32 *)x )[2];
		p[8] = ( (Uint32 *)y )[2];
		( (Float *)p )[9] = z;
		p[10] = ( (Uint32 *)x )[3];
		p[11] = ( (Uint32 *)y )[3];
		p[12] = no | 0x53500000;
		p[13] = u0bits | v0bits;
		p[14] = u1bits | v0bits;
		p[15] = u1bits | v1bits;
		PREFETCH( p );
		p += 8;
		PREFETCH( p );
		p += 8;
		kmiCurrentVertexBuff[list] = (Uint32 *)( ( (Uint32)kmiCurrentVertexBuff[list] & ~SQ_MASK ) | ( (Uint32)p & SQ_MASK ) );
	}
}

/* Gives a loaded texture another palette. Gives back the one it had. */
Sint32 nlSpriteChangePalette( Sint32 *palette, Sint32 index, Sint32 no )
{
	Sint32 n;
	Sint32 num;
	Sint32 spr;
	Sint32 pal;
	Sint32 format;
	Sint32 old;
	NLSPRRES *res;

	n = index;
	num = nl_txt_ofs + index;
	index = num;
	spr = nl_sprno_trans_tbl[num];
	res = &nl_SprRes[spr];
	format = TEX_FORMAT( res->context.tex );
	if( nl_palette_direct_mode ){
		if( format == TEX_PAL4 || format == TEX_PAL8 ){
			old = ( res->context.tex >> TEX_PALETTE_SHIFT ) & 63;
			res->context.tex = ( res->context.tex & ~TEX_PALETTE_MASK ) | ( no << TEX_PALETTE_SHIFT );
		}
		return old;
	}
	if( NLobjput_palList && ( format == TEX_PAL4 || format == TEX_PAL8 ) ){
		if( !palette )
			return -1;
		old = pal = palette[n];
		nlFreePalette( pal );
		pal = no;
		if( pal < NLSystemWork_.palettes ){
			NLPALETTE *p;
			NLPALLIST *src;
			Sint32 id;
			Sint32 count;

			p = NLSystemWork_.palette;
			src = &NLobjput_palList[pal];
			p += pal;
			if( p->users != 0 ){
				p->users++;
				id = p->id;
			} else {
				p->type = src->type;
				p->size = ( src->count + 15 ) >> 4;
				p->users = 1;
				p->no = pal;
				count = src->count;
				if( ( id = nlSearchPalette( src->type, count ) ) >= 0 ){
					p->id = id;
					nlSetPaletteMap( id, count );
					nlSetPaletteData( id << 4, src->data, count );
				} else
					id = 0;
			}
			res->context.tex = ( res->context.tex & ~TEX_PALETTE_MASK ) | ( id << TEX_PALETTE_SHIFT );
		}
	}
	return old;
}

/* Works out a sprite's four corners from half its size (w and h), its rotation and its pivot. */
void nlSprPutPosSet( NLSPRITE *spr, Float *x, Float *y, Float w, Float h, Float s, Float c )
{
	register Float wc, hs, ws, hc;
	register Float ox, oy;
	register Float dx, dy;
	register Float px, py;

	wc = w * c;
	hs = h * s;
	ws = w * s;
	hc = h * c;
	{
		Float corner[8] = { 1.0f, 1.0f, 3.0f, 1.0f, 3.0f, 3.0f, 1.0f, 3.0f };
		register Sint32 i;
		register Float *p;

		p = corner;
		if( ( spr->attr & NLSPR_PIVOT ) == 0 ){
			ox = 1.0f;
			oy = 1.0f;
		} else {
			ox = spr->attr & 3;
			oy = ( spr->attr >> 2 ) & 3;
		}
		for( i = 0; i < 4; i++ ){
			dx = *p++;
			dy = *p++;
			dx -= ox;
			dy -= oy;
			px = spr->x;
			py = spr->y;
			if( dx != 0.0f ){
				px += dx * wc;
				py += -( ws * dx );
			}
			if( dy != 0.0f ){
				px += dy * hs;
				py += dy * hc;
			}
			*x++ = px;
			*y++ = py;
		}
	}
}

/* Packs a colour. */
Uint32 nlSpriteF2ARGB( Float a, Float r, Float g, Float b )
{
	register Uint32 ia, ir, ig, ib;

	a *= 255.0f;
	r *= 255.0f;
	g *= 255.0f;
	b *= 255.0f;
	ia = a;
	ir = r;
	ig = g;
	ib = b;
	if( ia < 0 )
		ia = 0;
	if( ia > 255 )
		ia = 255;
	if( ir < 0 )
		ir = 0;
	if( ir > 255 )
		ir = 255;
	if( ig < 0 )
		ig = 0;
	if( ig > 255 )
		ig = 255;
	if( ib < 0 )
		ib = 0;
	if( ib > 255 )
		ib = 255;
	ia <<= 8;
	ia |= ir;
	ia <<= 8;
	ia |= ig;
	ia <<= 8;
	ia |= ib;
	return ia;
}

/* Sets up a texture's header words and size. */
void nlSpriteSetVtxContext( NLSPRRES *res, Sint32 index )
{
	Sint32 format;

	res->context.pcw = 0xA0000009;
	res->context.isp = 0;
	res->context.tsp = 0x4C0;
	res->context.tex = 0;
	nlSetTextureParameter( &res->context, index );
	format = TEX_FORMAT( res->context.tex );
	res->alpha = 0;
	switch( format ){
	case 0:
	case 2:
	case TEX_PAL4:
	case TEX_PAL8:
		res->alpha = 1;
	}
	res->width = nl_sprTextureSize[( res->context.tsp >> 3 ) & 7];
	res->height = nl_sprTextureSize[res->context.tsp & 7];
}

/* Takes the first place that is free, or gives back -1. */
Sint32 nlSpriteGetNextSpriteIndex( void )
{
	Sint32 i;
	Sint32 j;
	Uint32 flag;
	Uint32 bit;

	for( i = 0; i < ( nl_SprLoadMax + 31 ) / 32; i++ ){
		flag = nl_sprite_loadbit[i];
		if( flag != -1 ){
			j = 0;
			bit = 1;
			while( 1 ){
				if( !( flag & bit ) ){
					nl_sprite_loadbit[i] |= bit;
					return i * 32 + j;
				}
				bit <<= 1;
				j++;
			}
		}
	}
	return -1;
}

/* Gives a place back. */
void nlSpriteClearSpriteIndex( Sint32 index )
{
	Sint32 word;
	Uint32 bit;

	bit = 1 << ( index & 31 );
	word = index >> 5;
	nl_sprite_loadbit[word] &= ~bit;
}
