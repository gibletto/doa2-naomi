/* The sprites: each screen's textures, loaded together from its sprite file, and what the sprite
   module sets up once they are in. */
#ifndef SPRITE_H
#define SPRITE_H

#include "types.h"
#include "sega.h"

/* a texture's type: how it is stored, and its colours */
#define TEX_TWID		0x0100
#define TEX_VQ			0x0300
#define TEX_PAL4		0x0500	/* 16 colours, from a palette */
#define TEX_TWID_RECT	0x0D00	/* wider than it is high, or the other way: twiddled squares in a row */
#define TEX_1555		0
#define TEX_565			1
#define TEX_4444		2

/* each screen's textures (sprtex.c); a type of -1 ends a list */
extern NLthd spr_game_tex[];
extern NLthd spr_game_etc_tex[];
extern NLthd spr_select_tex[];
extern NLthd spr_demo_tex[];
extern NLthd spr_ranking_tex[];
extern NLthd spr_ending_tex[];
extern NLthd spr_end_etc_tex[];		/* the third and fourth from memory (end_year_tex) */
extern NLthd spr_test_tex[];
extern NLthd spr_font_tex[];
#define SPR_FONT_TEX_OFS	0x1A0	/* where in the texture memory spr_font_tex goes */
extern NLthd spr_prof_j_tex[];
extern NLthd spr_prof_e_tex[];
extern NLthd spr_prof_etc_tex[];	/* never used */
extern NLthd spr_movie_tg_tex[];
extern NLthd spr_movie_hi_tex[];

extern Uint16 end_year_tex[2][256] ;	/* two textures in the program: "2000", bottom row first (tools/yeargen.py) */

/* the sprite module's routines */
extern Sint32 spr_game_init( Sint32 a ) ;
extern Sint32 spr_game_make( Sint32 a ) ;
extern Sint32 spr_game_etc_init( Sint32 a ) ;
extern Sint32 spr_demo_make( Sint32 a ) ;
extern Sint32 spr_demo_init( Sint32 a ) ;
extern Sint32 spr_font_init( Sint32 a ) ;

#endif
