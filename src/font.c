/* The game's own text: a font of coloured letters, whose colours lie one below another
   in its texture, a font of 16 by 16 characters with kana, and a panel to put behind them. */
#include "font.h"
#include "types.h"
#include "sega.h"
#include "system.h"
#include "nlspr.h"

#define TEXT_FIRST		32		/* the first character of the letters */
#define TEXT_NUM		224
#define KANA_NUM		256
/* the voicing marks, which go over the kana before them: the hiragana's and the katakana's */
#define KANA_HIRA_DAKUTEN		30
#define KANA_HIRA_HANDAKUTEN	31
#define KANA_KATA_DAKUTEN		222
#define KANA_KATA_HANDAKUTEN	223
#define COLOR_NUM		5

/* the textures, by number: the letters in every colour are in the first */
#define TEXT_TEX		0
#define TEXT_TEX_MARK	256		/* the marks with a texture of their own */
#define TEXT_TEX_ROW	416		/* the letters in one colour */
#define PANEL_TEX		417

static FONT_UV text_uv[TEXT_NUM] ;
static FONT_UV kana_uv[KANA_NUM] ;
static FONT_WORK text ;
static FONT_WORK kana ;

/* a mark's place: the no'th in the row of digits */
#define CHR_UV( p, no )	\
	( p )->u0 = ( no ) * +18.0f * ( 1.0f / 512.0f ) ; \
	( p )->u1 = ( p )->u0 + du ; \
	( p )->v0 = v * 2.0f ; \
	( p )->v1 = ( p )->v0 + dv

/* where each character is in its texture, and how text starts; with full, the letters are in the
   texture that has every colour, else in one of a single row */
Sint32 font_init( Sint32 full )
{
	FONT_UV *p ;
	FONT_WORK *w ;
	Sint32 num, i ;
	Float u, v, du, dv ;

	if( full ) {
		for( p = text_uv, i = TEXT_FIRST, num = TEXT_NUM ; num > 0 ; i ++, p ++, num -- ) {
			p->tex = TEXT_TEX ;
			p->color_h = 64 ;
		}
	}
	else {
		for( p = text_uv, i = TEXT_FIRST, num = TEXT_NUM ; num > 0 ; i ++, p ++, num -- ) {
			p->tex = TEXT_TEX_ROW ;
			p->color_h = 0 ;
		}
	}

	p = text_uv ;
	i = TEXT_FIRST ;
	u = 18.0f / 512.0f ;
	if( full ) {
		du = 18.0f / 512.0f ;
		v = 18.0f / 512.0f ;
		dv = 18.0f / 512.0f ;
	}
	else {
		du = 17.75f / 512.0f ;
		v = 18.0f / 64.0f ;
		dv = 18.0f / 64.0f ;
	}
	for( num = TEXT_NUM ; num > 0 ; i ++, p ++, num -- ) {
		if( i >= 'A' && i <= 'Z' ) {
			p->u0 = ( i - 'A' ) * +18.0f * ( 1.0f / 512.0f ) ;
			p->u1 = p->u0 + du ;
			p->v0 = 0.0f ;
			p->v1 = dv ;
		}
		else if( i >= 'a' && i <= 'z' ) {
			p->u0 = ( i - 'a' ) * +18.0f * ( 1.0f / 512.0f ) ;
			p->u1 = p->u0 + du ;
			p->v0 = v ;
			p->v1 = p->v0 + dv ;
		}
		else if( i >= '0' && i <= '9' ) {
			CHR_UV( p, i - '0' ) ;
		}
		else if( i == ',' ) {
			CHR_UV( p, 10 ) ;
		}
		else if( i == '!' ) {
			CHR_UV( p, 11 ) ;
		}
		else if( i == '?' ) {
			CHR_UV( p, 12 ) ;
		}
		else if( i == ':' ) {
			CHR_UV( p, 13 ) ;
		}
		else if( i == '\'' ) {
			CHR_UV( p, 14 ) ;
		}
		else if( i == '"' ) {
			CHR_UV( p, 15 ) ;
		}
		else if( i == '-' ) {
			CHR_UV( p, 16 ) ;
		}
		else if( i == '/' ) {
			CHR_UV( p, 17 ) ;
		}
		else if( i == '%' ) {
			if( full ) {
				p->tex = TEXT_TEX_MARK ;
				p->color_h = 72 ;
				p->u0 = 0.0f ;
				p->u1 = 144.0f / 512.0f ;
				p->v0 = 0.0f ;
				p->v1 = p->v0 + 72.0f / 512.0f ;
			}
			else {
				CHR_UV( p, 18 ) ;
			}
		}
		else if( i == '+' ) {
			CHR_UV( p, 19 ) ;
		}
		else if( i == '(' ) {
			CHR_UV( p, 20 ) ;
		}
		else if( i == ')' ) {
			CHR_UV( p, 21 ) ;
		}
		else if( i == ' ' ) {
			CHR_UV( p, 20 ) ;
		}
		else if( i == '_' ) {
			CHR_UV( p, 22 ) ;
		}
		else if( i == '&' ) {
			p->tex = TEXT_TEX_MARK ;
			p->color_h = 72 ;
			p->u0 = 144.0f / 512.0f ;
			p->u1 = 288.0f / 512.0f ;
			p->v0 = 0.0f ;
			p->v1 = p->v0 + 72.0f / 512.0f ;
		}
		else if( i == 0x80 ) {
			CHR_UV( p, 23 ) ;
		}
		else if( i == 0x81 ) {
			CHR_UV( p, 24 ) ;
		}
		else if( i == 0x82 ) {
			p->tex = TEXT_TEX_MARK ;
			p->color_h = 72 ;
			p->u0 = 288.0f / 512.0f ;
			p->u1 = p->u0 + 144.0f / 512.0f ;
			p->v0 = 0.0f ;
			p->v1 = p->v0 + 72.0f / 512.0f ;
		}
		else {
			CHR_UV( p, 12 ) ;
		}
	}

	w = &text ;
	if( full ) {
		w->tex = TEXT_TEX ;
		w->tex_h = 512 ;
	}
	else {
		w->tex = TEXT_TEX_ROW ;
		w->tex_h = 64 ;
	}
	w->tex_w = 512 ;
	w->chr_w = 18 ;
	w->chr_h = 18 ;
	w->x = 0 ;
	w->y = 0 ;
	w->w = 18 ;
	w->h = 18 ;
	w->now_x = w->x ;
	w->now_y = w->y ;
	w->color = 4 ;
	w->bright = 1.0f ;
	w->z = 0.095f ;
	w->alpha = 1.0f ;

	p = kana_uv ;
	i = 0 ;
	u = 16.0f / 256.0f ;
	v = 16.0f / 256.0f ;
	du = 16.0f / 256.0f ;
	dv = 16.0f / 256.0f ;
	for( num = KANA_NUM ; num > 0 ; i ++, p ++, num -- ) {
		p->u0 = ( i % 16 - ( i & 0xF0 ) ) * +16.0f * ( 1.0f / 256.0f ) ;		/* the row takes off whole widths of the texture */
		p->u1 = p->u0 + du ;
		p->v0 = i / 16 * v ;
		p->v1 = p->v0 + dv ;
	}

	w = &kana ;
	w->tex = 0 ;
	w->tex_w = 256 ;
	w->tex_h = 256 ;
	w->chr_w = 16 ;
	w->chr_h = 16 ;
	w->x = 0 ;
	w->y = 0 ;
	w->w = 16 ;
	w->h = 16 ;
	w->now_x = w->x ;
	w->now_y = w->y ;
	w->color = 0 ;
	w->bright = 1.0f ;
	w->z = 0.095f ;
	w->alpha = 1.0f ;
	return 1 ;
}

Sint32 text_color_set( Sint32 no )
{
	FONT_WORK *w = &text ;

	if( no >= COLOR_NUM ) {
		no -= COLOR_NUM ;
		w->bright = 0.67f ;
	}
	else w->bright = 1.0f ;
	w->color = no ;
	return 1 ;
}

/* (not used) */
Sint32 text_home( void )
{
	FONT_WORK *w = &text ;

	w->x = 0 ;
	w->y = 0 ;
	w->now_x = w->x ;
	w->now_y = w->y ;
	return 1 ;
}

Sint32 text_size_set( Sint32 x, Sint32 y )
{
	FONT_WORK *w = &text ;

	w->w = x ;
	w->h = y ;
	return 1 ;
}

Sint32 text_pos_set( Sint32 x, Sint32 y )
{
	FONT_WORK *w = &text ;

	w->x = x ;
	w->y = y ;
	w->now_x = w->x ;
	w->now_y = w->y ;
	return 1 ;
}

/* (not used) */
Sint32 text_alpha_set( Float alpha )
{
	FONT_WORK *w = &text ;

	w->alpha = alpha ;
	return 1 ;
}

Sint32 text_z_set( Float z )
{
	FONT_WORK *w = &text ;

	w->z = z ;
	return 1 ;
}

Sint32 text_put( char *str )
{
	FONT_WORK *w = &text ;
	FONT_UV *p ;
	NLSPR spr ;
	Uint8 *s = ( Uint8 * )str ;
	Float sx, sy, ofs ;

	spr.ang = 0 ;
	spr.trans = NLSPR_TRNSL ;
	spr.attr = NLSPR_LEFT_TOP | NLSPR_BILINEAR | NLSPR_FADE ;
	sx = ( Float )w->w / w->chr_w ;
	sy = ( Float )w->h / w->chr_h ;
	spr.z = w->z ;
	spr.alpha = w->alpha ;
	nlObjPutSetFadeColor( w->bright, w->bright, w->bright ) ;
	DPRINT( "%s:%3d,%3d\n", str, w->now_x, w->now_y ) ;
	while( *s != 0 ) {
		if( *s > TEXT_FIRST && *s <= 255 ) {
			p = &text_uv[*s - TEXT_FIRST] ;
			spr.tex = p->tex ;
			spr.u0 = p->u0 ;
			spr.u1 = p->u1 ;
			spr.v0 = p->v0 ;
			spr.v1 = p->v1 ;
			ofs = w->color * p->color_h ;
			ofs /= w->tex_h ;
			spr.v0 += ofs ;
			spr.v1 += ofs ;
			spr.sx = ( p->u1 - p->u0 ) * sx ;
			spr.sy = ( p->v1 - p->v0 ) * sy ;
			spr.x = w->now_x ;
			spr.y = w->now_y ;
			nlSprPut( &spr ) ;
		}
		else if( *s == '\n' ) {
			w->now_x = w->x ;
			w->now_y += w->h ;
			w->now_x -= w->w ;
		}
		w->now_x += w->w ;
		s ++ ;
	}
	nlObjPutSetFadeColor( 1.0f, 1.0f, 1.0f ) ;
	return 1 ;
}

/* the characters with kana, and the panel: nothing uses these three */
Sint32 kana_pos_set( Sint32 x, Sint32 y )
{
	FONT_WORK *w = &kana ;

	w->x = x ;
	w->y = y ;
	w->now_x = w->x ;
	w->now_y = w->y ;
	return 1 ;
}

/* num characters: a voicing mark goes over the kana before it */
Sint32 kana_put( char *str, Sint32 num )
{
	FONT_WORK *w = &kana ;
	FONT_UV *p ;
	NLSPR spr ;
	Uint8 *s = ( Uint8 * )str ;
	Sint32 is_kana, c ;

	spr.ang = 0 ;
	spr.alpha = 1.0f ;
	spr.trans = NLSPR_TRNSL ;
	spr.attr = NLSPR_LEFT_TOP | NLSPR_BILINEAR ;
	spr.tex = w->tex ;
	spr.sx = ( Float )w->chr_w / w->tex_w ;
	spr.sy = ( Float )w->chr_h / w->tex_h ;
	spr.z = w->z ;
	is_kana = 0 ;
	for( ; num ; num -- ) {
		if( is_kana ) {
			c = *s ;
			if( c == KANA_HIRA_DAKUTEN || c == KANA_HIRA_HANDAKUTEN
				|| c == KANA_KATA_DAKUTEN || c == KANA_KATA_HANDAKUTEN ) w->now_x -= w->w ;
		}
		p = &kana_uv[*s] ;
		spr.u0 = p->u0 ;
		spr.u1 = p->u1 ;
		spr.v0 = p->v0 ;
		spr.v1 = p->v1 ;
		spr.x = w->now_x ;
		spr.y = w->now_y ;
		nlSprPut( &spr ) ;
		c = *s ;
		is_kana = ( c >= 0 && c <= 29 ) || ( c >= 230 && c <= 255 ) || ( c >= 166 && c <= 221 ) ;
		w->now_x += w->w ;
		s ++ ;
	}
	return 1 ;
}

/* only where the library prints: without that its nlPrintf is a bare return */
Sint32 panel_put( PANEL *p )
{
	NLSPR spr ;

	if( *( Uint16 * )nlPrintf != OP_RTS ) {
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
		spr.tex = PANEL_TEX ;
		spr.x = p->x ;
		spr.y = p->y ;
		spr.z = p->z ;
		spr.sx = p->w * 0.125f ;
		spr.sy = p->h * 0.125f ;
		spr.u0 = spr.v0 = 0.0f ;
		spr.u1 = spr.v1 = 1.0f ;
		spr.ang = 0 ;
		spr.alpha = p->alpha ;
		spr.trans = NLSPR_TRNSL ;
		spr.attr = 0 ;
		nlSprPut( &spr ) ;
		return 1 ;
	}
}
