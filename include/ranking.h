/* The rankings (ranking.c): the four that scroll by in the demo, the one a name is entered in,
   and a game's result; and the font and marks they are written with. */
#ifndef RANKING_H
#define RANKING_H

#include "types.h"
#include "nlspr.h"

/* the ranking shown (rank_kind) */
enum {
	RANK_KIND_TIME,			/* time attack */
	RANK_KIND_SURV,			/* survival */
	RANK_KIND_CHR,			/* the fighters most used */
	RANK_KIND_PAIR,			/* and the tag teams */
	RANK_KIND_MAX
};

#define RANK_USE_MAX	12		/* places in the last two */

/* the work, in its order */
extern Sint8 rank_on ;			/* a ranking is shown */
extern NLSPR font ;
extern NLSPR face ;				/* a fighter's face, */
extern NLSPR face_frame ;		/* and its frame */
extern NLSPR title ;
extern NLSPR line ;
extern Float rank_y ;			/* where the first place is */
extern Float font_step ;		/* from a letter to the next */
extern Float rank_fade ;		/* 0 to 1 */
extern Float unk_0C2CAFE8 ;		/* never used */
extern Float rank_dim ;			/* how bright the other places are as a name is entered */
extern Sint32 rank_time ;		/* frames into the step */
extern Sint32 rank_time_max ;	/* and how many it has */
extern Sint32 rank_step ;		/* STEP_ */

/* set by the demo (attrank.c) */
extern Uint8 rank_use[RANK_USE_MAX] ;	/* who is in each place */
extern Uint32 rank_use_sum ;			/* games in all */

/* the demo's */
extern void rank_disp_init( void ) ;
extern Sint32 rank_disp_main( void ) ;	/* 1 when it is over */
extern void rank_disp_end( void ) ;
extern void rank_time_draw( void ) ;
extern void rank_surv_draw( void ) ;
extern void rank_chr_draw( void ) ;
extern void rank_pair_draw( void ) ;

/* the font */
extern Uint8 font_code( char c ) ;		/* a letter's place in it */
extern char font_char( char code ) ;
extern void font_spr_init( void ) ;
extern void font_pos_set( Float x, Float y ) ;
extern void font_pos_add( Float x, Float y ) ;
extern void font_step_set( Float step ) ;	/* from a letter to the next */
extern void font_z_set( Float z ) ;
extern void font_alpha_set( Float alpha ) ;
extern Float rank_alpha_set( Float y ) ;	/* by its height on the screen; 0 if it's off it */
extern Float rank_alpha_set2( Float y ) ;
extern void font_scale_set( Float sx, Float sy ) ;
extern void font_put( char *s ) ;
extern void font_put_w( char *s ) ;			/* each letter followed by its width */
extern Float font_width( char *s ) ;
extern void font_put_n( char *s, Sint32 n ) ;
extern void font_put_code( Sint8 *s, Sint32 skip, Sint32 n ) ;	/* a name as it's entered */
extern void rank_count_put( Sint32 time ) ;	/* the seconds left */
extern void font_put_2( Sint32 n ) ;		/* two figures */
extern void font_put_2b( Sint32 n ) ;		/* the first blank if it's 0 */
extern void font_num_put( Sint32 n, Sint32 fig, Sint32 blank ) ;
extern void font_num_put_dim( Sint32 n, Sint32 fig, Sint32 blank ) ;
extern void font_float_put( Float v, Sint32 fig, Sint32 dec, Sint32 blank ) ;
extern void rank_win_put( Sint32 n ) ;

/* the marks */
extern void face_init( void ) ;
extern void face_put( Sint32 chr, Float x, Float y ) ;
extern void face_put2( Sint32 chr, Float x, Float y ) ;	/* from the game's textures */
extern void rank_time_put( Uint32 time ) ;	/* frames */
extern void rank_time_put2( Uint32 min, Uint32 sec, Uint32 frame ) ;
extern void rank_time_put3( Uint32 time ) ;	/* hundredths of a second */
extern void rank_no_put( Sint32 no ) ;		/* a place */
extern void line_init( void ) ;
extern void line_put( Float x, Float y, Float w, Float h, Float alpha ) ;
extern void line_put2( Float x, Float y, Float w, Float h, Float alpha ) ;
extern void line_put3( Float x, Float y, Float w, Float h, Float alpha ) ;
extern void title_init( void ) ;
extern void title_time_put( Float x, Float y, Float z, Sint32 pal, Float alpha ) ;
extern void title_surv_put( Float x, Float y, Float z, Sint32 pal, Float alpha ) ;
extern void title_use_put( Float x, Float y, Float z, Sint32 pal, Float alpha ) ;
extern void title_time_put2( Float x, Float y, Float z, Sint32 pal, Float alpha ) ;
extern void title_surv_put2( Float x, Float y, Float z, Sint32 pal, Float alpha ) ;
extern void percent_put( Float x, Float y, Float scale ) ;
extern void and_put( Float x, Float y, Float scale ) ;
extern void bar_put( Float x, Float y, Float w, Float h ) ;		/* a line that fades upwards */
extern void bar_put2( Float x, Float y, Float w, Float h ) ;	/* and both ways */

/* a game's result, and the ranking a name is entered in */
extern void result_disp_init( void ) ;
extern void result_disp_main( void ) ;
extern void result_disp_end( void ) ;
extern void result_time_draw( void ) ;
extern void rank_entry_draw( Sint32 mode, Sint32 no, Sint8 *name, Sint32 skip, Sint32 n ) ;
extern void rank_entry_time_draw( Sint32 no, Sint8 *name, Sint32 skip, Sint32 n ) ;
extern void rank_entry_surv_draw( Sint32 no, Sint8 *name, Sint32 skip, Sint32 n ) ;
extern void result_surv_draw( void ) ;
extern void pair_sort( Uint8 *a, Uint8 *b ) ;	/* two characters in the order a team is shown in */

#endif
