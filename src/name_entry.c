/* A record's name entered: its place in the ranking scrolls in, the player picks the letters with
   the lever, and it is kept with the record. */
#include "types.h"
#include "sega.h"
#include "file_id.h"
#include "key.h"
#include "system.h"
#include "file.h"
#include "sound.h"
#include "chr_load.h"
#include "sprite.h"
#include "ranking.h"
#include "devmenu.h"
#include "gamenow.h"
#include "game.h"
#include "name_entry.h"
#include "screen.h"

#define TEX_BUF			( ( void * )0xADE00000 )	/* textures, on their way to the texture memory */
#define SPR_ETC_TEX_OFS	0x100

#define BGM_NAME_ENTRY	33

#define KEY_LEVER		( KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT )
#define KEY_ENTER		( KEY_B1 | KEY_B3 )
#define KEY_DELETE		KEY_B2

/* NAME_ENTRY.step */
enum {
	NE_IN,						/* the ranking scrolls in */
	NE_ENTER,					/* the name is entered */
	NE_SHOW,					/* it is shown a while, */
	NE_OUT						/* and fades */
};

/* the frames of the steps */
#define IN_TIME			1800	/* not counted: the ranking comes in at its own pace */
#define ENTER_TIME		2700
#define SHOW_TIME		120
#define OUT_TIME		60

/* codes of the font: a name's letters go up to NAME_LAST, those after it have another use */
#define NAME_LAST		41		/* the last letter */
#define NAME_DELETE		42		/* takes the letter before away */
#define NAME_END		43
#define NAME_NONE		47		/* none entered */

#define REPEAT_WAIT		20		/* the lever held for so many frames repeats, */
#define REPEAT_RATE		3		/* and then this often */
#define BLINK_ON		20		/* the letter at the cursor is shown so long of these, then not */
#define BLINK_TIME		30
#define BLINK_MOVED		24		/* the cursor has moved: it is out already */

#define FADE_SPEED		( 1.0f / 60.0f )

void name_entry_end( void ) ;
Sint32 name_entry_key( Sint32 mode, Sint32 no, NAME_ENTRY *w ) ;
void name_entry_enter( NAME_ENTRY *w ) ;
void name_entry_delete( NAME_ENTRY *w ) ;
void name_entry_letter( NAME_ENTRY *w, Uint16 trg ) ;
void name_entry_cursor( NAME_ENTRY *w, Uint16 trg ) ;
void name_entry_store( Sint32 mode, Sint32 no ) ;

#pragma inline( name_entry_load, name_entry_end )

/* where the ranking stops, by the place whose name is entered */
Float name_entry_y[RANK_MAX] = {
	120.0f, 120.0f, 120.0f, 56.0f, -8.0f, -72.0f, -136.0f, -200.0f, -200.0f, -200.0f
};
Sint8 name_default[] = "NINJA" ;	/* for one who enters none */

NAME_ENTRY name_entry ;

void name_entry_init( void )
{
	Sint32 i ;
	Sint8 *p ;
	NAME_ENTRY *w ;

	w = &name_entry ;
	p = w->name ;
	*p ++ = 0 ;
	for( i = 1 ; i < NAME_MAX ; i ++ ) *p ++ = NAME_NONE ;
	*p = NAME_END ;
	w->on = 1 ;
	w->step = NE_IN ;
	w->pl = game_pl ;
	w->blink = 0 ;
	w->cursor = 0 ;
	w->len = 0 ;
	w->repeat = 0 ;
	w->lever = 0 ;
	w->time = IN_TIME ;
	name_entry_load() ;
	rank_disp_init() ;
	snd_voice_free_all() ;
	snd_stop( SND_STOP_ALL ) ;
	snd_stop( SND_STOP_BGM ) ;
	snd_ext_free() ;
	bgm_play( BGM_NAME_ENTRY ) ;
	screen_req = SCREEN_KEEP ;
}

void name_entry_load( void )
{
	nlSetCommonTextureOffset( SPR_ETC_TEX_OFS ) ;
	nlSpriteFreeTexture( spr_game_etc_tex, NULL ) ;
	file_load( TEX_BUF, file_name[FILE_SPR_RANKING] ) ;
	nlSetCommonTextureOffset( SPR_ETC_TEX_OFS ) ;
	nlSpriteLoadTexture( spr_ranking_tex, NULL ) ;
	nlSetCommonTextureOffset( 0 ) ;
}

Sint32 name_entry_main( Sint32 mode, Sint32 no )
{
	Sint32 n, skip, i ;
	NAME_ENTRY *w ;

	w = &name_entry ;
	if( w->on ) {
		switch( w->step ) {
		case NE_IN :
			rank_entry_draw( mode, no, w->name, 0, 0 ) ;
			n = 0 ;
			rank_fade += FADE_SPEED ;
			if( rank_fade > 1.0f ) {
				rank_fade = 1.0f ;
				n ++ ;
			}
			rank_y += 8.0f ;
			if( rank_y >= name_entry_y[no] ) {
				n ++ ;
				rank_y = name_entry_y[no] ;
			}
			if( n == 2 ) {
				w->step ++ ;
				w->time = ENTER_TIME ;
			}
			rank_dim = 1.0f ;
			break ;
		case NE_ENTER :
			rank_dim -= FADE_SPEED ;
			if( rank_dim < 0.5f ) rank_dim = 0.5f ;
			rank_count_put( w->time ) ;
			w->time -- ;
			if( name_entry_key( mode, no, w ) || w->time <= 0 ) {
				snd_se( SE_DECIDE ) ;
				if( w->len == 0 ) {
					for( i = 0 ; i < sizeof( name_default ) ; i ++ ) {
						w->name[i] = font_code( name_default[i] ) ;
						w->len = sizeof( name_default ) - 1 ;
					}
					for( ; i < NAME_MAX ; i ++ ) w->name[i] = NAME_NONE ;
				}
				name_entry_store( mode, no ) ;
				skip = -1 ;
				n = w->len ;
				w->step ++ ;
				w->time = SHOW_TIME ;
			}
			else {
				skip = w->cursor ;
				if( w->blink < BLINK_ON ) skip = -1 ;
				else if( w->blink >= BLINK_TIME ) w->blink = 0 ;
				w->blink += nl_vwait_count ;
				n = w->len + 1 ;
			}
			rank_entry_draw( mode, no, w->name, skip, n ) ;
			break ;
		case NE_SHOW :
			rank_count_put( 0 ) ;
			rank_entry_draw( mode, no, w->name, -1, w->len ) ;
			w->time -- ;
			if( w->time <= 0 ) {
				w->step ++ ;
				w->time = OUT_TIME ;
			}
			break ;
		case NE_OUT :
			rank_count_put( 0 ) ;
			rank_entry_draw( mode, no, w->name, -1, w->len ) ;
			w->time -- ;
			rank_fade -= FADE_SPEED ;
			if( w->time <= 0 ) w->on = 0 ;
			break ;
		}
	}
	if( !w->on ) name_entry_end() ;
	return !w->on ;
}

/* nothing is left to do as the entry ends */
void name_entry_end( void )
{
}

/* the player's switches: 1 when the name is ended */
Sint32 name_entry_key( Sint32 mode, Sint32 no, NAME_ENTRY *w )
{
	Uint16 lever, trg, button ;
	Sint32 end ;
	Sint8 c ;

	end = 0 ;
	lever = key[w->pl].on & KEY_LEVER ;
	trg = key[w->pl].trg & KEY_LEVER ;
	if( lever != 0 && lever == w->lever ) {
		if( w->repeat >= REPEAT_WAIT ) {
			trg = lever ;
			w->repeat = REPEAT_WAIT - REPEAT_RATE ;
		}
		else w->repeat += nl_vwait_count ;
	}
	else w->repeat = 0 ;
	w->lever = lever ;
	button = key[w->pl].trg & KEY_BUTTON ;
	if( button & KEY_ENTER ) {
		c = w->name[w->cursor] ;
		if( c == NAME_END ) end = 1 ;
		else if( c == NAME_DELETE ) name_entry_delete( w ) ;
		else name_entry_enter( w ) ;
	}
	else if( button & KEY_DELETE ) name_entry_delete( w ) ;
	else if( lever & ( KEY_UP | KEY_DOWN ) ) name_entry_letter( w, trg ) ;
	else if( lever & ( KEY_LEFT | KEY_RIGHT ) ) name_entry_cursor( w, trg ) ;
	return end ;
}

/* enters the letter at the cursor: at the name's end the next letter starts as the same one, inside the name
   one more is put in */
void name_entry_enter( NAME_ENTRY *w )
{
	Sint8 len, cursor, i ;

	len = w->len ;
	cursor = w->cursor ;
	if( len == cursor ) {
		len ++ ;
		if( len >= NAME_MAX + 1 ) len = NAME_MAX ;
		if( len == NAME_MAX ) w->name[len] = NAME_END ;
		else w->name[len] = w->name[cursor] ;
		cursor = len ;
	}
	else {
		len ++ ;
		if( len >= NAME_MAX + 1 ) len = NAME_MAX ;
		i = len ;
		if( len >= NAME_MAX ) len = NAME_MAX - 1 ;
		for( ; i > cursor ; i -- ) w->name[i] = w->name[i - 1] ;
		cursor ++ ;
	}
	if( len != w->len ) {
		w->len = len ;
		w->cursor = cursor ;
		w->blink = 0 ;
		snd_se( SE_DECIDE ) ;
	}
	else if( cursor != w->cursor ) {
		w->cursor = cursor ;
		w->blink = BLINK_MOVED ;
		snd_se( SE_DECIDE ) ;
	}
}

/* takes away the last letter, or inside the name the one at the cursor */
void name_entry_delete( NAME_ENTRY *w )
{
	Sint8 len, cursor, i ;

	len = w->len ;
	cursor = w->cursor ;
	if( len == cursor ) {
		if( len == 0 ) w->name[0] = 0 ;
		else {
			w->name[len] = NAME_NONE ;
			len -- ;
			if( len < 0 ) len = 0 ;
			cursor = len ;
		}
	}
	else {
		if( len != 0 ) {
			for( i = cursor ; i < len ; i ++ ) w->name[i] = w->name[i + 1] ;
			w->name[len] = NAME_NONE ;
			len -- ;
		}
		cursor -- ;
		if( cursor < 0 ) cursor = 0 ;
	}
	if( len != w->len ) {
		w->len = len ;
		w->cursor = cursor ;
		w->blink = 0 ;
		snd_se( SE_DELETE ) ;
	}
	else if( cursor != w->cursor ) {
		w->cursor = cursor ;
		w->blink = BLINK_MOVED ;
		snd_se( SE_DELETE ) ;
	}
}

/* the lever up or down: the letter before or after. The first can't be deleted, the end is only
   offered after the last letter, and past the eighth there is only the end or a delete */
void name_entry_letter( NAME_ENTRY *w, Uint16 trg )
{
	Sint8 c, last ;
	Sint32 cursor ;

	cursor = w->cursor ;
	c = w->name[cursor] ;
	if( cursor == NAME_MAX ) {
		if( trg & ( KEY_UP | KEY_DOWN ) ) {
			if( c == NAME_END ) c = NAME_DELETE ;
			else c = NAME_END ;
		}
	}
	else {
		if( cursor == w->len ) last = NAME_END ;
		else last = NAME_LAST ;
		if( trg & KEY_UP ) {
			c -- ;
			if( cursor == 0 && c == NAME_DELETE ) c -- ;
			if( c < 0 ) c = last ;
		}
		if( trg & KEY_DOWN ) {
			c ++ ;
			if( cursor == 0 && c == NAME_DELETE ) c ++ ;
			if( c > last ) c = 0 ;
		}
	}
	if( w->name[cursor] != c ) {
		w->name[cursor] = c ;
		w->blink = 0 ;
		snd_se( SE_CURSOR ) ;
	}
}

void name_entry_cursor( NAME_ENTRY *w, Uint16 trg )
{
	Sint32 cursor ;

	cursor = w->cursor ;
	if( trg & KEY_RIGHT ) {
		cursor ++ ;
		if( cursor > w->len ) cursor = w->len ;
	}
	else if( trg & KEY_LEFT ) {
		cursor -- ;
		if( cursor < 0 ) cursor = 0 ;
	}
	if( w->cursor != cursor ) {
		w->cursor = cursor ;
		w->blink = BLINK_MOVED ;
		snd_se( SE_CURSOR ) ;
	}
}

/* puts the name into its record, with blanks after it; some names open a secret */
void name_entry_store( Sint32 mode, Sint32 no )
{
	Sint32 i ;
	Sint8 len ;
	char *name, *top ;
	Sint8 *p ;

	name = NULL ;
	switch( mode ) {
	case MODE_TIME :
		name = backup->rank_time_att[no].name ;
		break ;
	case MODE_SURVIVAL :
		name = backup->rank_surv[no].name ;
		break ;
	}
	if( name != NULL ) {
		top = name ;
		p = name_entry.name ;
		len = name_entry.len ;
		for( i = 0 ; i < len ; i ++ ) {
			*name = font_char( *p ) ;
			p ++ ;
			name ++ ;
		}
		for( ; i < NAME_MAX ; i ++ ) *name ++ = ' ' ;
		*name = 0 ;
		secret_name_ck( top ) ;
	}
}
