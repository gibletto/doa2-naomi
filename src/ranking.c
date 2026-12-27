/* The rankings: the four that scroll by in the demo, the one a name is entered in, and a time
   attack's or survival's result. */
#include "types.h"
#include "nlspr.h"
#include "sega.h"
#include "system.h"
#include "file.h"
#include "gamenow.h"
#include "attract.h"
#include "ranking.h"
#include "name_entry.h"
#include "hud.h"
#include "chr_id.h"
#include "fight.h"
#include "judge.h"

/* the font's texture, 512 by 128: a letter's part of it */
#define FONT_W		( 27.0f / 512.0f )
#define FONT_H		( 27.0f / 128.0f )
#define FONT_Z_ADD	( -0.0001f )	/* from a letter to the next, which is over it */

/* a letter's place in the font: A to Z are the first */
enum {
	FONT_0 = 26,
	FONT_1,
	FONT_EXCLAM = 36,
	FONT_QUESTION,
	FONT_MINUS,
	FONT_COMMA,
	FONT_DOT,
	FONT_LESS = 42,
	FONT_EQUAL,
	FONT_DQUOTE,
	FONT_QUOTE,
	FONT_SPACE,
	FONT_NONE					/* no letter yet, in a name as it's entered */
};

/* the textures; a title is drawn from two or three */
#define TEX_FACE	0
#define TEX_FACE_FRAME	1
#define TEX_FACE2	4
#define TEX_FACE2_FRAME	5
#define TEX_TITLE_TIME2		256
#define TEX_TITLE_USE		257
#define TEX_TITLE_USE2		258
#define TEX_TITLE_RANK		259		/* the last of a ranking's title */
#define TEX_TITLE_RESULT	260		/* and of a result's */
#define TEX_TITLE_SURV		261
#define TEX_TITLE_TIME		262
#define TEX_MARK	263
#define TEX_LINE	417
#define TEX_FONT	421
#define TEX_LINE2	422
#define TEX_LINE3	423

/* the titles' palettes */
#define PAL_SHADOW	13
#define PAL_TIME	14
#define PAL_PAIR	15
#define PAL_CHR		18
#define PAL_SURV	19

#define SCORE_FIG	9			/* a score's figures */

/* the frames of the steps */
#define FADE_TIME	60
#define ROLL_TIME	480
#define STAY_TIME	299

/* the steps of a ranking in the demo */
enum {
	STEP_IN,				/* it comes in */
	STEP_ROLL,				/* scrolls up to its end */
	STEP_STAY,				/* stays with its first places shown */
	STEP_OUT,				/* and goes */
	STEP_END
};

#define FACE_W		0.0625f
#define FACE_H		0.796875f

#define ROW_H		64.0f		/* from a place to the next */

/* where each letter is in the font */
static Float font_uv[][2] = {
	{ FONT_W * 0, 0.0f }, { FONT_W * 1, 0.0f }, { FONT_W * 2, 0.0f }, { FONT_W * 3, 0.0f },
	{ FONT_W * 4, 0.0f }, { FONT_W * 5, 0.0f }, { FONT_W * 6, 0.0f }, { FONT_W * 7, 0.0f },
	{ FONT_W * 8, 0.0f }, { FONT_W * 9, 0.0f }, { FONT_W * 10, 0.0f }, { FONT_W * 11, 0.0f },
	{ FONT_W * 12, 0.0f }, { FONT_W * 13, 0.0f }, { FONT_W * 14, 0.0f }, { FONT_W * 15, 0.0f },
	{ FONT_W * 16, 0.0f }, { FONT_W * 17, 0.0f },
	{ FONT_W * 0, FONT_H }, { FONT_W * 1, FONT_H }, { FONT_W * 2, FONT_H }, { FONT_W * 3, FONT_H },
	{ FONT_W * 4, FONT_H }, { FONT_W * 5, FONT_H }, { FONT_W * 6, FONT_H }, { FONT_W * 7, FONT_H },
	{ FONT_W * 8, FONT_H }, { FONT_W * 9, FONT_H }, { FONT_W * 10, FONT_H }, { FONT_W * 11, FONT_H },
	{ FONT_W * 12, FONT_H }, { FONT_W * 13, FONT_H }, { FONT_W * 14, FONT_H }, { FONT_W * 15, FONT_H },
	{ FONT_W * 16, FONT_H }, { FONT_W * 17, FONT_H },
	{ FONT_W * 4, FONT_H * 2 }, { FONT_W * 5, FONT_H * 2 }, { FONT_W * 7, FONT_H * 2 }, { FONT_W * 0, FONT_H * 2 },
	{ FONT_W * 1, FONT_H * 2 }, { FONT_W * 8, FONT_H * 2 }, { FONT_W * 6, FONT_H * 2 }, { FONT_W * 9, FONT_H * 2 },
	{ FONT_W * 2, FONT_H * 2 }, { FONT_W * 3, FONT_H * 2 }, { FONT_W * 10, FONT_H * 2 }
} ;

/* the fighters' names, each eight letters wide */
static char *rank_name[] = {
	"ZACK    ", "TINA    ", "JANN-LEE", "EIN     ", "HAYABUSA", "KASUMI  ", "GEN-FU  ", "HELENA  ",
	"LEON    ", "BASS    ", "        ", "        ", "LEI-FANG", "AYANE   "
} ;

/* how many of each name's letters count; not used */
static Uint8 rank_name_len[] = { 4, 4, 8, 3, 8, 6, 6, 6, 4, 4, 0, 0, 8, 5 } ;

/* the fighters by the backup's order */
static Uint8 rank_chr[] = {
	ZACK, TINA, JANNLEE, EIN, HAYABUSA, KASUMI, GENFU, HELENA, LEON, BASS, LEIFANG, AYANE, BANKOTSUBOU
} ;

/* words, each letter followed by its width */
static char str_single[] = "S\013I\013N\017G\016L\016E\017 \012M\017O\017D\017E\017\0" ;
static char str_tag[] = "T\015A\016G\017 \012B\016A\015T\017T\016L\017E\017 \012M\017O\017D\017E\017\0" ;
static char str_stage[] = "S\030T\024A\027G\030E\030\0" ;
static char str_win[] = "W\022I\022N\030\0" ;
static char str_wins[] = "W\010I\010N\012S\012\0" ;
static char str_total[] = "T\030O\030T\024A\025L\030 \010T\020I\020M\030E\030\0" ;
static char str_average[] = "A\023V\027E\027R\027A\027G\030E\030\0" ;

/* the order a tag team's two are shown in */
static Uint8 pair_order[] = {
	KASUMI, GENFU, TINA, ZACK, JANNLEE, AYANE, HAYABUSA, HELENA, BASS, LEON, LEIFANG, EIN
} ;

Sint8 rank_on ;
NLSPR font ;
NLSPR face ;
NLSPR face_frame ;
NLSPR title ;
NLSPR line ;
Float rank_y ;
Float font_step ;
Float rank_fade ;
Float unk_0C2CAFE8 ;
Float rank_dim ;
Sint32 rank_time ;
Sint32 rank_time_max ;
Sint32 rank_step ;
Sint32 unk_0C2CAFFC[2] ;		/* never used; could be attract.c's */

#pragma inline( rank_disp_init, font_pos_set, font_pos_add, font_step_set, font_z_set, font_alpha_set, font_scale_set, font_width )
#pragma inline( line_put, line_put2, pair_sort )

/* draws a letter of the font where p is */
#define FONT_PUT( p, no )	{ \
	( p )->u0 = font_uv[no][0] ; \
	( p )->v0 = font_uv[no][1] ; \
	( p )->u1 = ( p )->u0 + FONT_W ; \
	( p )->v1 = ( p )->v0 + FONT_H ; \
	nlSprPut( p ) ; \
}

void rank_disp_init( void )
{
	font_spr_init() ;
	face_init() ;
	title_init() ;
	line_init() ;
	font_step = 27.0f ;
	rank_on = 1 ;
	rank_step = STEP_IN ;
	rank_time = 0 ;
	rank_y = -680.0f ;
	rank_fade = 0.0f ;
}

Sint32 rank_disp_main( void )
{
	if( rank_on ) {
		switch( rank_step ) {
		case STEP_IN:
			rank_fade = rank_time * ( 1.0f / 60.0f ) ;
			rank_time_max = FADE_TIME ;
			break ;
		case STEP_ROLL:
			switch( rank_kind ) {
			case RANK_KIND_TIME:
			case RANK_KIND_SURV:
				rank_y = rank_time * 656 / ROLL_TIME - 552 ;
				break ;
			case RANK_KIND_CHR:
			case RANK_KIND_PAIR:
				rank_y = rank_time * 784 / ROLL_TIME - 680 ;
				break ;
			}
			rank_fade = 1.0f ;
			rank_time_max = ROLL_TIME ;
			break ;
		case STEP_STAY:
			rank_y = 104.0f ;
			rank_fade = 1.0f ;
			rank_time_max = STAY_TIME ;
			break ;
		case STEP_OUT:
			rank_fade = 1.0f - rank_time * ( 1.0f / 60.0f ) ;
			rank_time_max = FADE_TIME ;
			break ;
		case STEP_END:
			rank_fade = 0.0f ;
			rank_time_max = 0 ;
			rank_on = 0 ;
			break ;
		}
		if( rank_time_max ) {
			rank_time ++ ;
			if( rank_time >= rank_time_max ) {
				rank_time = 0 ;
				rank_step ++ ;
			}
		}
		if( rank_fade != 0.0f ) {
			nlObjPutSetFadeColor( 1.0f, 1.0f, 1.0f ) ;
			nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
			font_alpha_set( rank_fade ) ;
			switch( rank_kind ) {
			case RANK_KIND_TIME:
				rank_time_draw() ;
				break ;
			case RANK_KIND_SURV:
				rank_surv_draw() ;
				break ;
			case RANK_KIND_CHR:
				rank_chr_draw() ;
				break ;
			case RANK_KIND_PAIR:
				rank_pair_draw() ;
				break ;
			}
		}
	}
	return rank_on == 0 ;
}

void rank_disp_end( void )
{
	rank_on = 0 ;
}

/* time attack: the times, the shortest first */
void rank_time_draw( void )
{
	RANK *p ;
	Sint32 i ;
	Float y ;

	title_time_put( 78.0f, 37.0f, 0.21f, PAL_SHADOW, rank_fade * 0.5f ) ;
	title_time_put( 73.0f, 32.0f, 0.2f, PAL_TIME, rank_fade ) ;
	font_scale_set( 1.0f, 1.0f ) ;
	font_step_set( 25.0f ) ;
	font_z_set( 0.22f ) ;
	p = backup[0].rank_time_att ;
	y = rank_y ;
	for( i = 1 ; i < RANK_MAX + 1 ; p ++, i = i + 1 ) {
		if( rank_alpha_set( y ) != 0.0f ) {
			bar_put( 0.0f, y + 14.0f, 640.0f, 27.0f ) ;
			font_step_set( 27.0f ) ;
			font_pos_set( 32.0f, y + 14.0f ) ;
			rank_no_put( i ) ;
			font_pos_set( 104.0f, y + 14.0f ) ;
			rank_time_put( p->score ) ;
			font_step_set( 25.0f ) ;
			font_pos_set( 320.0f, y + 14.0f ) ;
			font_put_n( p->name, NAME_MAX ) ;
			face_put( p->chr, 544.0f, y ) ;
		}
		y += ROW_H ;
	}
}

/* survival: the scores, and the rounds won */
void rank_surv_draw( void )
{
	RANK_SURV *p ;
	Sint32 i ;
	Float y ;

	title_surv_put( 109.0f, 37.0f, 0.21f, PAL_SHADOW, rank_fade * 0.5f ) ;
	title_surv_put( 104.0f, 32.0f, 0.2f, PAL_SURV, rank_fade ) ;
	font_z_set( 0.2f ) ;
	font_scale_set( 0.4f, 0.4f ) ;
	font_step_set( 10.0f ) ;
	font_pos_set( 152.0f, 88.0f ) ;
	font_put( "SCORE" ) ;
	font_pos_set( 302.0f, 88.0f ) ;
	font_put_w( str_wins ) ;
	font_scale_set( 1.0f, 1.0f ) ;
	font_step_set( 25.0f ) ;
	font_z_set( 0.22f ) ;
	p = backup[0].rank_surv ;
	y = rank_y ;
	for( i = 1 ; i < RANK_MAX + 1 ; p ++, i = i + 1 ) {
		if( rank_alpha_set( y ) != 0.0f ) {
			bar_put( 0.0f, y + 14.0f, 640.0f, 27.0f ) ;
			font_pos_set( 16.0f, y + 14.0f ) ;
			rank_no_put( i ) ;
			font_step_set( 23.0f ) ;
			font_pos_set( 72.0f, y + 14.0f ) ;
			font_num_put( p->score, SCORE_FIG, 1 ) ;
			font_pos_set( 295.0f, y + 14.0f ) ;
			rank_win_put( p->win ) ;
			font_step_set( 24.0f ) ;
			font_pos_set( 357.0f, y + 14.0f ) ;
			font_put_n( p->name, NAME_MAX ) ;
			face_put( p->chr, 560.0f, y ) ;
		}
		y += ROW_H ;
	}
}

/* how often each fighter is used */
void rank_chr_draw( void )
{
	Uint8 chr ;
	Sint32 i ;
	Float y, rate ;

	title_use_put( 78.0f, 37.0f, 0.21f, PAL_SHADOW, rank_fade * 0.5f ) ;
	title_use_put( 73.0f, 32.0f, 0.2f, PAL_CHR, rank_fade ) ;
	if( backup[0].open_tag ) {
		font_z_set( 0.2f ) ;
		font_step_set( 15.0f ) ;
		font_scale_set( 0.6f, 0.6f ) ;
		font_pos_set( ( 640.0f - font_width( str_single ) ) * 0.5f, 64.0f ) ;
		font_put_w( str_single ) ;
	}
	font_scale_set( 1.0f, 1.0f ) ;
	font_z_set( 0.22f ) ;
	y = rank_y ;
	for( i = 0 ; i < RANK_USE_MAX ; i ++ ) {
		if( rank_alpha_set( y ) != 0.0f ) {
			bar_put( 0.0f, y + 14.0f, 640.0f, 27.0f ) ;
			font_pos_set( 48.0f, y + 14.0f ) ;
			rank_no_put( i + 1 ) ;
			chr = rank_chr[rank_use[i]] ;
			face_put( chr, 120.0f, y ) ;
			font_step_set( 25.0f ) ;
			font_pos_set( 216.0f, y + 14.0f ) ;
			font_put_n( rank_name[chr], NAME_MAX ) ;
			rate = ( Float )backup[0].use_chr[rank_use[i]] / rank_use_sum * 100.0f ;
			font_step_set( 24.0f ) ;
			font_pos_set( 440.0f, y + 14.0f ) ;
			font_float_put( rate, 3, 2, 1 ) ;
			percent_put( 570.0f, y + 21.0f, 1.0f ) ;
		}
		y += ROW_H ;
	}
}

/* how often each tag team is used */
void rank_pair_draw( void )
{
	Uint8 chr1, chr2, no ;
	Sint32 i ;
	Float y, rate ;

	title_use_put( 78.0f, 37.0f, 0.21f, PAL_SHADOW, rank_fade * 0.5f ) ;
	title_use_put( 73.0f, 32.0f, 0.2f, PAL_PAIR, rank_fade ) ;
	font_z_set( 0.2f ) ;
	font_step_set( 15.0f ) ;
	font_scale_set( 0.6f, 0.6f ) ;
	font_pos_set( ( 640.0f - font_width( str_tag ) ) * 0.5f, 64.0f ) ;
	font_put_w( str_tag ) ;
	font_scale_set( 1.0f, 1.0f ) ;
	font_z_set( 0.22f ) ;
	y = rank_y ;
	for( i = 0 ; i < RANK_USE_MAX ; i ++ ) {
		if( rank_alpha_set( y ) != 0.0f ) {
			bar_put( 0.0f, y + 14.0f, 640.0f, 27.0f ) ;
			font_step_set( 27.0f ) ;
			font_pos_set( 32.0f, y + 14.0f ) ;
			rank_no_put( i + 1 ) ;
			no = rank_use[i] ;
			chr1 = tag_pair[no][0] ;
			chr2 = tag_pair[no][1] ;
			pair_sort( &chr1, &chr2 ) ;
			face_put( chr1, 88.0f, y ) ;
			face_put( chr2, 154.0f, y ) ;
			font_scale_set( 0.7f, 0.7f ) ;
			font_step_set( 16.0f ) ;
			font_pos_set( 234.0f, y + 6.0f ) ;
			font_put_n( rank_name[chr1], NAME_MAX ) ;
			font_pos_set( 296.0f, y + 23.0f ) ;
			font_put_n( rank_name[chr2], NAME_MAX ) ;
			and_put( 280.0f, y + 27.0f, 0.7f ) ;
			font_scale_set( 1.0f, 1.0f ) ;
			rate = ( Float )backup[0].use_team[no] / rank_use_sum * 100.0f ;
			font_step_set( 24.0f ) ;
			font_pos_set( 460.0f, y + 14.0f ) ;
			font_float_put( rate, 3, 2, 1 ) ;
			percent_put( 590.0f, y + 21.0f, 1.0f ) ;
		}
		y += ROW_H ;
	}
}

Uint8 font_code( char c )
{
	if( c >= 'a' && c <= 'z' ) c -= 'a' ;
	else if( c >= 'A' && c <= 'Z' ) c -= 'A' ;
	else if( c >= '0' && c <= '9' ) c -= '0' - FONT_0 ;
	else if( c == '-' ) c = FONT_MINUS ;
	else if( c == ',' ) c = FONT_COMMA ;
	else if( c == '.' ) c = FONT_DOT ;
	else if( c == '!' ) c = FONT_EXCLAM ;
	else if( c == '?' ) c = FONT_QUESTION ;
	else if( c == ' ' ) c = FONT_SPACE ;
	else if( c == '"' ) c = FONT_DQUOTE ;
	else if( c == '\'' ) c = FONT_QUOTE ;
	else if( c == '<' ) c = FONT_LESS ;
	else if( c == '=' ) c = FONT_EQUAL ;
	else c = FONT_SPACE ;
	return c ;
}

/* the other way */
char font_char( char code )
{
	if( code < FONT_0 ) code += 'A' ;
	else if( code < FONT_EXCLAM ) code += '0' - FONT_0 ;
	else if( code == FONT_MINUS ) code = '-' ;
	else if( code == FONT_COMMA ) code = ',' ;
	else if( code == FONT_DOT ) code = '.' ;
	else if( code == FONT_EXCLAM ) code = '!' ;
	else if( code == FONT_QUESTION ) code = '?' ;
	else if( code == FONT_SPACE ) code = ' ' ;
	else code = ' ' ;
	return code ;
}

void font_spr_init( void )
{
	font.tex = TEX_FONT ;
	font.x = 0.0f ;
	font.y = 0.0f ;
	font.z = 0.225f ;
	font.sx = FONT_W ;
	font.sy = FONT_H ;
	font.ang = 0 ;
	font.trans = NLSPR_TRNSL ;
	font.alpha = 1.0f ;
	font.attr = NLSPR_LEFT_TOP | NLSPR_BILINEAR | NLSPR_FADE ;
}

void font_pos_set( Float x, Float y )
{
	NLSPR *p ;

	p = &font ;
	p->x = x ;
	p->y = y ;
}

void font_pos_add( Float x, Float y )
{
	NLSPR *p ;

	p = &font ;
	p->x += x ;
	p->y += y ;
}

void font_step_set( Float step )
{
	font_step = step ;
}

void font_z_set( Float z )
{
	font.z = z ;
}

void font_alpha_set( Float alpha )
{
	font.alpha = alpha ;
	face.alpha = alpha ;
	face_frame.alpha = alpha ;
}

/* the alpha of a place in a ranking by its height: it fades in and out at the bottom and the top */
Float rank_alpha_set( Float y )
{
	Float dist, alpha ;

	if( y > 40.0f && y < 424.0f ) {
		dist = y - 40.0f ;
		alpha = 424.0f - y ;
		if( dist > alpha ) dist = alpha ;
		if( dist > 64.0f ) alpha = 1.0f ;
		else alpha = dist * ( 1.0f / 64.0f ) ;
		alpha *= rank_fade ;
	}
	else alpha = 0.0f ;
	font.alpha = alpha ;
	face.alpha = alpha ;
	face_frame.alpha = alpha ;
	return alpha ;
}

/* rank_alpha_set 16 lower: for the ranking a name is entered in */
Float rank_alpha_set2( Float y )
{
	Float dist, alpha ;

	if( y > 56.0f && y < 440.0f ) {
		dist = y - 56.0f ;
		alpha = 440.0f - y ;
		if( dist > alpha ) dist = alpha ;
		if( dist > 64.0f ) alpha = 1.0f ;
		else alpha = dist * ( 1.0f / 64.0f ) ;
		alpha *= rank_fade ;
	}
	else alpha = 0.0f ;
	font.alpha = alpha ;
	face.alpha = alpha ;
	face_frame.alpha = alpha ;
	return alpha ;
}

void font_scale_set( Float sx, Float sy )
{
	NLSPR *p ;

	p = &font ;
	p->sx = sx * FONT_W ;
	p->sy = sy * FONT_H ;
	if( sx == 1.0f && sy == 1.0f ) p->attr &= ~NLSPR_BILINEAR ;
	else p->attr |= NLSPR_BILINEAR ;
}

void font_put( char *s )
{
	NLSPR *p ;
	Uint8 code ;
	Float z ;

	p = &font ;
	z = p->z ;
	while( *s ) {
		code = font_code( *s ++ ) ;
		FONT_PUT( p, code ) ;
		p->x += font_step ;
		p->z += FONT_Z_ADD ;
	}
	p->z = z ;
}

void font_put_w( char *s )
{
	NLSPR *p ;
	Uint8 code ;
	Float z ;

	p = &font ;
	z = p->z ;
	while( *s ) {
		code = font_code( *s ) ;
		FONT_PUT( p, code ) ;
		p->x += s[1] ;
		s += 2 ;
		p->z += FONT_Z_ADD ;
	}
	p->z = z ;
}

Float font_width( char *s )
{
	Uint16 w ;

	w = 0 ;
	while( *s ) {
		w += s[1] ;
		s += 2 ;
	}
	return w ;
}

void font_put_n( char *s, Sint32 n )
{
	NLSPR *p ;
	Uint8 code ;
	Float z ;

	p = &font ;
	z = p->z ;
	for( ; n > 0 ; n -- ) {
		code = font_code( *s ++ ) ;
		FONT_PUT( p, code ) ;
		p->x += font_step ;
		p->z += FONT_Z_ADD ;
	}
	p->z = z ;
}

void font_put_code( Sint8 *s, Sint32 skip, Sint32 n )
{
	NLSPR *p ;
	Uint8 i, code ;
	Float z ;

	p = &font ;
	z = p->z ;
	for( i = 0 ; i < n ; i ++ ) {
		code = *s ;
		if( i != skip && code != FONT_NONE ) FONT_PUT( p, code ) ;
		s ++ ;
		p->x += 25.0f ;
		p->z += FONT_Z_ADD ;
	}
	p->z = z ;
}

void rank_count_put( Sint32 time )
{
	Sint32 sec ;

	nlObjPutSetFadeColor( 1.0f, 1.0f, 1.0f ) ;
	font_alpha_set( rank_fade ) ;
	font_scale_set( 1.0f, 1.0f ) ;
	font_step_set( 25.0f ) ;
	sec = ( time + 59 ) / 60 ;
	if( sec >= 10 ) {
		font_pos_set( 295.0f, 80.0f ) ;
		font_num_put( sec, 2, 0 ) ;
	}
	else {
		font_pos_set( 307.0f, 80.0f ) ;
		font_num_put( sec, 1, 0 ) ;
	}
}

void font_put_2( Sint32 n )
{
	NLSPR *p ;
	Uint8 code ;

	p = &font ;
	code = n / 10 + FONT_0 ;
	FONT_PUT( p, code ) ;
	p->x += font_step ;
	code = n % 10 + FONT_0 ;
	FONT_PUT( p, code ) ;
	p->x += font_step ;
}

void font_put_2b( Sint32 n )
{
	NLSPR *p ;
	Uint8 code ;
	Float alpha ;

	p = &font ;
	alpha = p->alpha ;
	code = n / 10 + FONT_0 ;
	if( code != FONT_0 ) FONT_PUT( p, code ) ;
	p->x += font_step ;
	p->alpha = alpha ;
	code = n % 10 + FONT_0 ;
	FONT_PUT( p, code ) ;
	p->x += font_step ;
}

/* a number: fig figures, those before its first left out if blank */
void font_num_put( Sint32 n, Sint32 fig, Sint32 blank )
{
	NLSPR *p ;
	Uint8 code ;
	Sint32 unit ;
	Float z ;

	p = &font ;
	z = p->z ;
	unit = nlPow( 10.0f, fig - 1 ) ;
	for( ; fig > 0 ; fig -- ) {
		code = n / unit ;
		n = n % unit ;
		unit /= 10 ;
		if( !blank || code || fig == 1 ) {
			code += FONT_0 ;
			FONT_PUT( p, code ) ;
			blank = 0 ;
		}
		p->x += font_step ;
		p->z += FONT_Z_ADD ;
	}
	p->z = z ;
}

/* font_num_put with those figures drawn dim; not used */
void font_num_put_dim( Sint32 n, Sint32 fig, Sint32 blank )
{
	NLSPR *p ;
	Uint8 code ;
	Sint32 unit ;
	Float alpha, z ;

	p = &font ;
	alpha = p->alpha ;
	z = p->z ;
	p->alpha = alpha * 0.2f ;
	unit = nlPow( 10.0f, fig - 1 ) ;
	for( ; fig > 0 ; fig -- ) {
		code = n / unit ;
		n = n % unit ;
		unit /= 10 ;
		if( !blank || code || fig == 1 ) {
			p->alpha = alpha ;
			blank = 0 ;
		}
		code += FONT_0 ;
		FONT_PUT( p, code ) ;
		p->x += font_step ;
		p->z += FONT_Z_ADD ;
	}
	p->z = z ;
}

/* a number with dec figures after its point */
void font_float_put( Float v, Sint32 fig, Sint32 dec, Sint32 blank )
{
	NLSPR *p ;
	Uint8 code ;
	Sint32 unit, n, i ;
	Float z ;

	p = &font ;
	i = fig + dec ;
	z = p->z ;
	unit = nlPow( 10.0f, i - 1 ) ;
	n = v * nlPow( 10.0f, dec ) + 0.5f ;
	for( ; i > 0 ; i -- ) {
		code = n / unit ;
		n = n % unit ;
		unit /= 10 ;
		if( !blank || code || i <= dec + 1 ) {
			code += FONT_0 ;
			FONT_PUT( p, code ) ;
			blank = 0 ;
		}
		p->x += font_step ;
		p->z += FONT_Z_ADD ;
		if( i == dec + 1 && dec != 0 ) {
			p->x -= 4.0f ;
			FONT_PUT( p, FONT_DOT ) ;
			p->x += font_step - 12.0f ;
			p->z += FONT_Z_ADD ;
		}
	}
	p->z = z ;
}

/* the rounds won in survival, in the width of two figures */
void rank_win_put( Sint32 n )
{
	if( n >= 100 ) {
		font_scale_set( 0.7f, 1.0f ) ;
		font_step_set( 15.0f ) ;
		font_num_put( 100, 3, 0 ) ;
		font_scale_set( 1.0f, 1.0f ) ;
	}
	else if( n >= 10 ) {
		font_scale_set( 1.0f, 1.0f ) ;
		font_step_set( 23.0f ) ;
		font_num_put( n, 2, 0 ) ;
	}
	else {
		font_scale_set( 1.0f, 1.0f ) ;
		font_step_set( 23.0f ) ;
		font_pos_add( 13.0f, 0.0f ) ;
		font_num_put( n, 1, 0 ) ;
	}
}

void face_init( void )
{
	face.z = 0.22f ;
	face.sx = FACE_W ;
	face.sy = FACE_H ;
	face.ang = 0 ;
	face.trans = NLSPR_TRNSL ;
	face.alpha = 1.0f ;
	face.attr = NLSPR_LEFT_TOP | NLSPR_FADE ;
	face_frame.z = 0.23f ;
	face_frame.u0 = 0.0f ;
	face_frame.v0 = 0.0f ;
	face_frame.u1 = 1.0f ;
	face_frame.v1 = 1.0f ;
	face_frame.sx = 1.0f ;
	face_frame.sy = 1.0f ;
	face_frame.ang = 0 ;
	face_frame.trans = NLSPR_TRNSL ;
	face_frame.alpha = 1.0f ;
	face_frame.attr = NLSPR_LEFT_TOP | NLSPR_FADE ;
}

void face_put( Sint32 chr, Float x, Float y )
{
	NLSPR *p ;

	p = &face ;
	p->tex = TEX_FACE ;
	p->x = x ;
	p->y = y ;
	p->u0 = face_uv[chr][0] ;
	p->v0 = face_uv[chr][1] ;
	p->u1 = p->u0 + FACE_W ;
	p->v1 = p->v0 + FACE_H ;
	nlSprPut( p ) ;
	p = &face_frame ;
	p->tex = TEX_FACE_FRAME ;
	p->x = x ;
	p->y = y ;
	nlSprPut( p ) ;
}

void face_put2( Sint32 chr, Float x, Float y )
{
	NLSPR *p ;

	p = &face ;
	p->tex = TEX_FACE2 ;
	p->x = x ;
	p->y = y ;
	p->u0 = face_uv[chr][0] ;
	p->v0 = face_uv[chr][1] ;
	p->u1 = p->u0 + FACE_W ;
	p->v1 = p->v0 + FACE_H ;
	nlSprPut( p ) ;
	p = &face_frame ;
	p->tex = TEX_FACE2_FRAME ;
	p->x = x ;
	p->y = y ;
	nlSprPut( p ) ;
}

/* a time: 0'00"00 */
void rank_time_put( Uint32 time )
{
	Uint32 min, sec, cent ;

	min = time / 3600 ;
	sec = time % 3600 / 60 ;
	cent = nlRoundUp( ( time % 60 ) * ( 1.0f / 60.0f * 100.0f ) ) ;
	font_step_set( 25.0f ) ;
	font_put_2b( min ) ;
	font_pos_add( -4.0f, 0.0f ) ;
	font_put( "\'" ) ;
	font_pos_add( -4.0f, 0.0f ) ;
	font_put_2( sec ) ;
	font_pos_add( -4.0f, 0.0f ) ;
	font_put( "\"" ) ;
	font_pos_add( -4.0f, 0.0f ) ;
	font_put_2( cent ) ;
}

void rank_time_put2( Uint32 min, Uint32 sec, Uint32 frame )
{
	frame = nlRoundUp( frame * ( 1.0f / 60.0f * 100.0f ) ) ;
	font_step_set( 25.0f ) ;
	font_put_2b( min ) ;
	font_pos_add( -4.0f, 0.0f ) ;
	font_put( "\'" ) ;
	font_pos_add( -4.0f, 0.0f ) ;
	font_put_2( sec ) ;
	font_pos_add( -4.0f, 0.0f ) ;
	font_put( "\"" ) ;
	font_pos_add( -4.0f, 0.0f ) ;
	font_put_2( frame ) ;
}

void rank_time_put3( Uint32 time )
{
	Uint32 min, sec, cent ;

	min = time / 6000 ;
	sec = time % 6000 / 100 ;
	cent = time % 100 ;
	font_step_set( 25.0f ) ;
	font_put_2b( min ) ;
	font_pos_add( -4.0f, 0.0f ) ;
	font_put( "\'" ) ;
	font_pos_add( -4.0f, 0.0f ) ;
	font_put_2( sec ) ;
	font_pos_add( -4.0f, 0.0f ) ;
	font_put( "\"" ) ;
	font_pos_add( -4.0f, 0.0f ) ;
	font_put_2( cent ) ;
}

void rank_no_put( Sint32 no )
{
	NLSPR *p ;
	Sint32 code ;

	p = &font ;
	if( no > 0 && no < 10 ) {
		p->x += 13.0f ;
		code = no + FONT_0 ;
		FONT_PUT( p, code ) ;
		p->x += 27.0f ;
	}
	else if( no >= 10 ) {
		p->x -= 5.0f ;
		FONT_PUT( p, FONT_1 ) ;
		p->x += 18.0f ;
		code = no - 10 + FONT_0 ;
		FONT_PUT( p, code ) ;
		p->x += 27.0f ;
	}
}

void line_init( void )
{
	line.tex = TEX_LINE ;
	line.u0 = 0.0f ;
	line.v0 = 0.0f ;
	line.u1 = 1.0f ;
	line.v1 = 1.0f ;
	line.ang = 0 ;
	line.trans = NLSPR_TRNSL ;
	line.attr = NLSPR_LEFT_TOP | NLSPR_FADE ;
	line.z = 0.25f ;
}

void line_put( Float x, Float y, Float w, Float h, Float alpha )
{
	NLSPR *p ;

	p = &line ;
	p->tex = TEX_LINE ;
	p->x = x ;
	p->y = y ;
	p->sx = w * 0.125f ;
	p->sy = h * 0.125f ;
	p->alpha = alpha ;
	nlSprPut( p ) ;
}

void line_put2( Float x, Float y, Float w, Float h, Float alpha )
{
	NLSPR *p ;

	p = &line ;
	p->tex = TEX_LINE2 ;
	p->x = x ;
	p->y = y ;
	p->sx = w * 0.125f ;
	p->sy = h * 0.125f ;
	p->alpha = alpha ;
	nlSprPut( p ) ;
}

void line_put3( Float x, Float y, Float w, Float h, Float alpha )
{
	NLSPR *p ;

	p = &line ;
	p->tex = TEX_LINE3 ;
	p->x = x ;
	p->y = y ;
	p->sx = w * 0.125f ;
	p->sy = h * 0.125f ;
	p->alpha = alpha ;
	nlSprPut( p ) ;
}

void title_init( void )
{
	title.u0 = 0.0f ;
	title.v0 = 0.0f ;
	title.u1 = 1.0f ;
	title.v1 = 1.0f ;
	title.sx = 1.0f ;
	title.sy = 1.0f ;
	title.ang = 0 ;
	title.trans = NLSPR_TRNSL ;
	title.attr = NLSPR_LEFT_TOP | NLSPR_FADE ;
}

void title_time_put( Float x, Float y, Float z, Sint32 pal, Float alpha )
{
	NLSPR *p ;

	p = &title ;
	nlSpriteChangePalette( 0, TEX_TITLE_TIME, pal ) ;
	nlSpriteChangePalette( 0, TEX_TITLE_TIME2, pal ) ;
	nlSpriteChangePalette( 0, TEX_TITLE_RANK, pal ) ;
	p->y = y ;
	p->z = z ;
	p->alpha = alpha ;
	p->tex = TEX_TITLE_TIME ;
	p->x = x ;
	nlSprPut( p ) ;
	x += 103.0f ;
	p->tex = TEX_TITLE_TIME2 ;
	p->x = x ;
	nlSprPut( p ) ;
	x += 190.0f ;
	p->tex = TEX_TITLE_RANK ;
	p->x = x ;
	nlSprPut( p ) ;
}

void title_surv_put( Float x, Float y, Float z, Sint32 pal, Float alpha )
{
	NLSPR *p ;

	p = &title ;
	nlSpriteChangePalette( 0, TEX_TITLE_SURV, pal ) ;
	nlSpriteChangePalette( 0, TEX_TITLE_RANK, pal ) ;
	p->y = y ;
	p->z = z ;
	p->alpha = alpha ;
	p->tex = TEX_TITLE_SURV ;
	p->x = x ;
	nlSprPut( p ) ;
	x += 231.0f ;
	p->tex = TEX_TITLE_RANK ;
	p->x = x ;
	nlSprPut( p ) ;
}

void title_use_put( Float x, Float y, Float z, Sint32 pal, Float alpha )
{
	NLSPR *p ;

	p = &title ;
	nlSpriteChangePalette( 0, TEX_TITLE_USE, pal ) ;
	nlSpriteChangePalette( 0, TEX_TITLE_USE2, pal ) ;
	nlSpriteChangePalette( 0, TEX_TITLE_RANK, pal ) ;
	p->y = y ;
	p->z = z ;
	p->alpha = alpha ;
	p->tex = TEX_TITLE_USE ;
	p->x = x ;
	nlSprPut( p ) ;
	x += 247.0f ;
	p->tex = TEX_TITLE_USE2 ;
	p->x = x ;
	nlSprPut( p ) ;
	x += 46.0f ;
	p->tex = TEX_TITLE_RANK ;
	p->x = x ;
	nlSprPut( p ) ;
}

void title_time_put2( Float x, Float y, Float z, Sint32 pal, Float alpha )
{
	NLSPR *p ;

	p = &title ;
	nlSpriteChangePalette( 0, TEX_TITLE_TIME, pal ) ;
	nlSpriteChangePalette( 0, TEX_TITLE_TIME2, pal ) ;
	nlSpriteChangePalette( 0, TEX_TITLE_RESULT, pal ) ;
	p->y = y ;
	p->z = z ;
	p->alpha = alpha ;
	p->tex = TEX_TITLE_TIME ;
	p->x = x ;
	nlSprPut( p ) ;
	x += 103.0f ;
	p->tex = TEX_TITLE_TIME2 ;
	p->x = x ;
	nlSprPut( p ) ;
	x += 190.0f ;
	p->tex = TEX_TITLE_RESULT ;
	p->x = x ;
	nlSprPut( p ) ;
}

void title_surv_put2( Float x, Float y, Float z, Sint32 pal, Float alpha )
{
	NLSPR *p ;

	p = &title ;
	nlSpriteChangePalette( 0, TEX_TITLE_SURV, pal ) ;
	nlSpriteChangePalette( 0, TEX_TITLE_RESULT, pal ) ;
	p->y = y ;
	p->z = z ;
	p->alpha = alpha ;
	p->tex = TEX_TITLE_SURV ;
	p->x = x ;
	nlSprPut( p ) ;
	x += 231.0f ;
	p->tex = TEX_TITLE_RESULT ;
	p->x = x ;
	nlSprPut( p ) ;
}

void percent_put( Float x, Float y, Float scale )
{
	NLSPR spr ;

	spr.ang = 0 ;
	spr.alpha = font.alpha ;
	spr.trans = NLSPR_TRNSL ;
	spr.attr = NLSPR_LEFT_TOP | NLSPR_BILINEAR | NLSPR_FADE ;
	spr.x = x ;
	spr.y = y ;
	spr.z = 0.22f ;
	spr.tex = TEX_MARK ;
	spr.u0 = 0.0f ;
	spr.v0 = 0.5625f ;
	spr.u1 = spr.u0 + 0.28025f ;
	spr.v1 = spr.v0 + 0.140625f ;
	spr.sx = scale * 0.28125f ;
	spr.sy = scale * 0.140625f ;
	nlSprPut( &spr ) ;
}

/* the & between a tag team's names */
void and_put( Float x, Float y, Float scale )
{
	NLSPR spr ;

	spr.ang = 0 ;
	spr.alpha = font.alpha ;
	spr.trans = NLSPR_TRNSL ;
	spr.attr = NLSPR_LEFT_TOP | NLSPR_BILINEAR | NLSPR_FADE ;
	spr.x = x ;
	spr.y = y ;
	spr.z = 0.22f ;
	spr.tex = TEX_MARK ;
	spr.u0 = 0.28125f ;
	spr.v0 = 0.5625f ;
	spr.u1 = spr.u0 + 0.28025f ;
	spr.v1 = spr.v0 + 0.140625f ;
	spr.sx = scale * 0.28125f ;
	spr.sy = scale * 0.140625f ;
	nlSprPut( &spr ) ;
}

void bar_put( Float x, Float y, Float w, Float h )
{
	Sint32 i ;
	Float yy, alpha, add ;

	alpha = font.alpha * 0.8f ;
	add = alpha / h ;
	yy = y + h - 1.0f ;
	line_put2( x, yy, w, 2.0f, alpha ) ;
	for( i = 0 ; i < h ; i ++ ) {
		yy -= 1.0f ;
		alpha -= add ;
		if( alpha < 0.0f ) break ;
		line_put( x, yy, w, 1.0f, alpha ) ;
	}
}

void bar_put2( Float x, Float y, Float w, Float h )
{
	Sint32 i ;
	Float yy, alpha, add ;

	h *= 0.5f ;
	yy = y + h ;
	alpha = font.alpha * 0.8f ;
	add = alpha / h ;
	line_put( x, yy, w, 1.0f, alpha ) ;
	for( i = 1 ; i < h ; i ++ ) {
		alpha -= add ;
		if( alpha < 0.0f ) break ;
		line_put( x, yy + i, w, 1.0f, alpha ) ;
		line_put( x, yy - i, w, 1.0f, alpha ) ;
	}
}

void result_disp_init( void )
{
	name_entry_load() ;
	rank_disp_init() ;
}

void result_disp_main( void )
{
	nlObjPutSetFadeColor( 1.0f, 1.0f, 1.0f ) ;
	switch( mode_sel ) {
	case MODE_TIME:
		result_time_draw() ;
		break ;
	case MODE_SURVIVAL:
		result_surv_draw() ;
		break ;
	}
}

void result_disp_end( void )
{
}

/* time attack's result: the time in all, and the average of its eight stages */
void result_time_draw( void )
{
	Uint32 time ;

	title_time_put2( 94.0f, 37.0f, 0.21f, PAL_SHADOW, 0.5f ) ;
	title_time_put2( 89.0f, 32.0f, 0.2f, PAL_TIME, 1.0f ) ;
	font_scale_set( 1.0f, 1.0f ) ;
	font_step_set( 24.0f ) ;
	font_pos_set( 112.0f, 328.0f ) ;
	font_put_w( str_total ) ;
	font_step_set( 27.0f ) ;
	font_pos_set( 352.0f, 328.0f ) ;
	rank_time_put2( clock_min, clock_sec, clock_frm ) ;
	bar_put2( 0.0f, 328.0f, 640.0f, 27.0f ) ;
	font_pos_set( 112.0f, 376.0f ) ;
	font_step_set( 24.0f ) ;
	font_put_w( str_average ) ;
	time = clock_min * 3600 + clock_sec * 60 + clock_frm ;
	font_step_set( 27.0f ) ;
	font_pos_set( 352.0f, 376.0f ) ;
	time = nlRoundUp( time * ( 1.0f / 60.0f * 100.0f ) ) ;
	time = ( time + 4 ) * 0.125f ;
	rank_time_put3( time ) ;
	bar_put2( 0.0f, 376.0f, 640.0f, 27.0f ) ;
}

void rank_entry_draw( Sint32 mode, Sint32 no, Sint8 *name, Sint32 skip, Sint32 n )
{
	if( rank_on && rank_fade != 0.0f ) {
		nlObjPutSetFadeColor( 1.0f, 1.0f, 1.0f ) ;
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
		font_alpha_set( rank_fade ) ;
		switch( mode ) {
		case MODE_TIME:
			rank_entry_time_draw( no, name, skip, n ) ;
			break ;
		case MODE_SURVIVAL:
			rank_entry_surv_draw( no, name, skip, n ) ;
			break ;
		}
	}
}

/* the ranking, with the name being entered in place no and the others dim */
void rank_entry_time_draw( Sint32 no, Sint8 *name, Sint32 skip, Sint32 n )
{
	RANK *p ;
	Sint32 i ;
	Float y ;

	title_time_put( 78.0f, 37.0f, 0.21f, PAL_SHADOW, rank_fade * 0.5f ) ;
	title_time_put( 73.0f, 32.0f, 0.2f, PAL_TIME, rank_fade ) ;
	font_scale_set( 1.0f, 1.0f ) ;
	font_z_set( 0.22f ) ;
	p = backup[0].rank_time_att ;
	y = rank_y ;
	for( i = 0 ; i < RANK_MAX ; p ++, i = i + 1 ) {
		if( rank_alpha_set2( y ) != 0.0f ) {
			if( i == no ) nlObjPutSetFadeColor( 1.0f, 1.0f, 1.0f ) ;
			else nlObjPutSetFadeColor( rank_dim, rank_dim, rank_dim ) ;
			bar_put( 0.0f, y + 14.0f, 640.0f, 27.0f ) ;
			font_step_set( 27.0f ) ;
			font_pos_set( 32.0f, y + 14.0f ) ;
			rank_no_put( i + 1 ) ;
			font_pos_set( 104.0f, y + 14.0f ) ;
			rank_time_put( p->score ) ;
			font_step_set( 25.0f ) ;
			font_pos_set( 320.0f, y + 14.0f ) ;
			if( i == no ) font_put_code( name, skip, n ) ;
			else font_put_n( p->name, NAME_MAX ) ;
			face_put2( p->chr, 544.0f, y ) ;
		}
		y += ROW_H ;
	}
}

/* rank_entry_time_draw for the survival ranking */
void rank_entry_surv_draw( Sint32 no, Sint8 *name, Sint32 skip, Sint32 n )
{
	RANK_SURV *p ;
	Sint32 i ;
	Float y ;

	title_surv_put( 109.0f, 37.0f, 0.21f, PAL_SHADOW, rank_fade * 0.5f ) ;
	title_surv_put( 104.0f, 32.0f, 0.2f, PAL_SURV, rank_fade ) ;
	font_scale_set( 1.0f, 1.0f ) ;
	font_step_set( 25.0f ) ;
	font_z_set( 0.22f ) ;
	p = backup[0].rank_surv ;
	y = rank_y ;
	for( i = 0 ; i < RANK_MAX ; p ++, i ++ ) {
		if( rank_alpha_set2( y ) != 0.0f ) {
			if( i == no ) {
				nlObjPutSetFadeColor( 1.0f, 1.0f, 1.0f ) ;
				font_z_set( 0.2f ) ;
				font_scale_set( 0.4f, 0.4f ) ;
				font_step_set( 10.0f ) ;
				font_pos_set( 152.0f, y ) ;
				font_put( "SCORE" ) ;
				font_pos_set( 302.0f, y ) ;
				font_put_w( str_wins ) ;
				font_z_set( 0.22f ) ;
				font_scale_set( 1.0f, 1.0f ) ;
				font_step_set( 25.0f ) ;
			}
			else nlObjPutSetFadeColor( rank_dim, rank_dim, rank_dim ) ;
			bar_put( 0.0f, y + 14.0f, 640.0f, 27.0f ) ;
			font_pos_set( 16.0f, y + 14.0f ) ;
			rank_no_put( i + 1 ) ;
			font_step_set( 23.0f ) ;
			font_pos_set( 72.0f, y + 14.0f ) ;
			font_num_put( p->score, SCORE_FIG, 1 ) ;
			font_pos_set( 295.0f, y + 14.0f ) ;
			rank_win_put( p->win ) ;
			font_step_set( 24.0f ) ;
			font_pos_set( 357.0f, y + 14.0f ) ;
			if( i == no ) font_put_code( name, skip, n ) ;
			else font_put_n( p->name, NAME_MAX ) ;
			face_put2( p->chr, 560.0f, y ) ;
		}
		y += ROW_H ;
	}
}

/* survival's result: the score, the rounds won, and the score for each fought, the lost one too */
void result_surv_draw( void )
{
	Float average ;

	title_surv_put2( 125.0f, 37.0f, 0.21f, PAL_SHADOW, 0.5f ) ;
	title_surv_put2( 120.0f, 32.0f, 0.2f, PAL_SURV, 1.0f ) ;
	font_scale_set( 1.0f, 1.0f ) ;
	font_step_set( 24.0f ) ;
	font_pos_set( 112.0f, 312.0f ) ;
	font_put( "SCORE" ) ;
	font_step_set( 27.0f ) ;
	font_pos_set( 304.0f, 312.0f ) ;
	font_num_put( surv_score, SCORE_FIG, 1 ) ;
	bar_put2( 0.0f, 312.0f, 640.0f, 27.0f ) ;
	font_pos_set( 112.0f, 344.0f ) ;
	font_step_set( 24.0f ) ;
	font_put_w( str_win ) ;
	if( stage_cnt >= 2 ) font_put( "S" ) ;
	font_step_set( 27.0f ) ;
	font_pos_set( 304.0f, 344.0f ) ;
	font_num_put( stage_cnt, SCORE_FIG, 1 ) ;
	bar_put2( 0.0f, 344.0f, 640.0f, 27.0f ) ;
	font_pos_set( 112.0f, 376.0f ) ;
	font_step_set( 24.0f ) ;
	font_put_w( str_average ) ;
	average = ( Uint32 )surv_score / ( stage_cnt + 1.0f ) + 0.5f ;
	font_step_set( 27.0f ) ;
	font_pos_set( 304.0f, 376.0f ) ;
	font_num_put( average, SCORE_FIG, 1 ) ;
	bar_put2( 0.0f, 376.0f, 640.0f, 27.0f ) ;
}

/* a fighter's place in pair_order */
#pragma inline( pair_order_get )
static Sint8 pair_order_get( Uint8 chr )
{
	Sint32 i ;

	for( i = 0 ; i < sizeof( pair_order ) ; i ++ ) {
		if( chr == *( pair_order + i ) ) break ;
	}
	return i ;
}

void pair_sort( Uint8 *a, Uint8 *b )
{
	Uint8 tmp ;

	if( pair_order_get( *a ) > pair_order_get( *b ) ) {
		tmp = *a ;
		*a = *b ;
		*b = tmp ;
	}
}
