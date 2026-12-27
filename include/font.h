/* The game's own text (font.c): a font of coloured letters, one of 16 by 16 characters with kana,
   and a panel to put behind them. */
#ifndef FONT_H
#define FONT_H

#include "types.h"

/* a character's place in its font's texture */
typedef struct FONT_UV {
	Float	u0, u1;			/* 00 */
	Float	v0, v1;			/* 08 */
	Sint16	tex;			/* 10: the texture's number */
	Sint16	color_h;		/* 12: how far down the texture the next colour's letters are */
} FONT_UV;

/* a font, and how its next character is put */
typedef struct FONT_WORK {
	Sint16	tex;			/* 00 */
	Sint16	tex_w, tex_h;	/* 02: the texture's size */
	Sint16	chr_w, chr_h;	/* 06: a character's size in it */
	Sint16	x, y;			/* 0a: where the line starts */
	Sint16	w, h;			/* 0e: a character's size on the screen */
	Sint16	unk_12, unk_14;
	Sint16	now_x, now_y;	/* 16 */
	Sint16	color;			/* 1a */
	Float	bright;			/* 1c */
	Float	z;				/* 20 */
	Float	alpha;			/* 24 */
} FONT_WORK;

typedef struct PANEL {
	Float	x, y, z;		/* 00 */
	Float	w, h;			/* 0c */
	Float	alpha;			/* 14 */
} PANEL;

extern Sint32 font_init( Sint32 full ) ;

/* the coloured letters */
extern Sint32 text_color_set( Sint32 no ) ;		/* 5 and up are 0 and up, darker */
extern Sint32 text_home( void ) ;
extern Sint32 text_size_set( Sint32 w, Sint32 h ) ;
extern Sint32 text_pos_set( Sint32 x, Sint32 y ) ;
extern Sint32 text_alpha_set( Float alpha ) ;
extern Sint32 text_z_set( Float z ) ;
extern Sint32 text_put( char *s ) ;

/* the characters with kana */
extern Sint32 kana_pos_set( Sint32 x, Sint32 y ) ;
extern Sint32 kana_put( char *s, Sint32 num ) ;

extern Sint32 panel_put( PANEL *p ) ;

#endif
