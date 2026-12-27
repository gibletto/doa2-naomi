/* The tone of the characters' faces: a colour for each costume, which a scene may change for a while. */

#include "types.h"
#include "chr_id.h"
#include "partner.h"
#include "model.h"
#include "plwork.h"
#include "pldraw.h"
#include "skintone.h"
#include "screen.h"

TONE_WORK tone_work[TONE_MAX] ;

/* a colour in the form model_strip_color_set takes: alpha, red, green and blue, then the added colour. Only the
   first is used, its red, green and blue set from tone_tbl */
static Float tone_color[3][7] = {
	{ 0.75f, 0.0f, 0.0f, 0.0f, 0.12f, 0.13f, 0.14f },
	{ 0.75f, 0.8f, 0.8f, 0.7f, 0.12f, 0.13f, 0.14f },
	{ 0.75f, 0.78f, 0.78f, 0.74f, 0.12f, 0.13f, 0.14f },
} ;

static Float tone_tbl[2][3] = {
	{ 0.8f, 0.8f, 0.7f },
	{ 0.78f, 0.78f, 0.74f },
} ;

/* by costume: its tone, then three strips of its head; the last of them is the one coloured */
static Sint8 tone_zack[3][4] = { { 0, 10, 8, 9 }, { 0, 13, 11, 12 }, { 0, 4, 2, 3 } } ;
static Sint8 tone_tina[3][4] = { { 1, 13, 11, 12 }, { 1, 13, 11, 12 }, { 1, 13, 11, 12 } } ;
static Sint8 tone_jannlee[3][4] = { { 0, 10, -1, 9 }, { 0, 10, -1, 9 }, { 0, 11, -1, 10 } } ;
static Sint8 tone_ein[2][4] = { { 0, 16, 14, 15 }, { 0, 5, 3, 4 } } ;
static Sint8 tone_hayabusa[3][4] = { { 0, 13, 11, 12 }, { 0, 13, 11, 12 }, { 0, -1, -1, -1 } } ;
static Sint8 tone_kasumi[4][4] = { { 1, 11, 9, 10 }, { 1, 10, 8, 9 }, { 1, 11, 9, 10 }, { 1, -1, -1, -1 } } ;
static Sint8 tone_helena[3][4] = { { 1, 13, 11, 12 }, { 1, 13, 11, 12 }, { 1, 13, 11, 12 } } ;
static Sint8 tone_leon[2][4] = { { 0, 15, 13, 14 }, { 0, 12, 10, 11 } } ;
static Sint8 tone_bass[2][4] = { { 0, 17, 14, 16 }, { 0, 12, 10, 11 } } ;
static Sint8 tone_leifang[4][4] = { { 1, 11, 9, 10 }, { 1, 11, 9, 10 }, { 1, 10, 8, 9 }, { 1, 9, 7, 8 } } ;
static Sint8 tone_ayane[3][4] = { { 1, 22, 20, 21 }, { 1, 22, 20, 21 }, { 1, -1, -1, -1 } } ;
static Sint8 tone_roland[1][4] = { { 1, 15, 13, 14 } } ;
static Sint8 tone_bankotsubou[1][4] = { { 0, 4, -1, 3 } } ;

static Sint8 ( *tone_chr[FIGHTER_MAX] )[4] = {
	tone_zack, tone_tina, tone_jannlee, tone_ein, tone_hayabusa, tone_kasumi, NULL, tone_helena, tone_leon,
	tone_bass, NULL, NULL, tone_leifang, tone_ayane, NULL, NULL, tone_roland, tone_bankotsubou
} ;

#pragma inline( tone_clear )

static void tone_put_color( Sint32 slot, Sint32 no, Sint32 rate ) ;

/* asks for a tone, which a scene's goes before. Not used */
void tone_set( Sint32 slot, Sint32 no, Sint32 rate )
{
	TONE_WORK *w = &tone_work[slot] ;

	w->eff.on = 1 ;
	w->eff.no = no ;
	w->eff.rate = rate ;
	w->change = 1 ;
}

/* a scene asks for one. All ask for tone 0: tone_tbl has none for the others */
void tone_scene_set( Sint32 slot, Sint32 no, Sint32 rate )
{
	TONE_WORK *w = &tone_work[slot] ;

	w->scene.on = 1 ;
	w->scene.no = no ;
	w->scene.rate = rate ;
	w->change = 1 ;
}

/* all tones as they were, after a scene */
void tone_scene_end( void )
{
	TONE_WORK *w = tone_work ;
	Sint32 i ;

	i = TONE_MAX ;
	while( i > 0 ) {
		tone_clear( w ) ;
		w ++ ;
		i -- ;
	}
}

void tone_clear( TONE_WORK *w )
{
	w->no = -1 ;
	w->rate = TONE_RATE ;
	w->scene.on = 0 ;
	w->scene.no = 0 ;
	w->scene.rate = TONE_RATE ;
	w->eff.on = 0 ;
	w->eff.no = 0 ;
	w->eff.rate = TONE_RATE ;
	w->change = 1 ;
}

/* a character has been put in a data slot */
void tone_chr_set( Sint32 slot, Sint32 chr, Sint32 costume )
{
	TONE_WORK *w = &tone_work[slot] ;
	Sint8 ( *tbl )[4] ;
	Sint8 *row ;

	w->tbl = NULL ;
	tbl = tone_chr[chr] ;
	if( tbl != NULL ) {
		row = tbl[costume] ;
		w->tbl = row ;
	}
	tone_clear( w ) ;
}

void tone_init( void )
{
	TONE_WORK *w = tone_work ;
	Sint32 i ;

	i = TONE_MAX ;
	while( i > 0 ) {
		tone_clear( w ) ;
		w ++ ;
		i -- ;
	}
}

/* the players' tones, and the partner's. Not used */
void tone_put_all( void )
{
	tone_put( pl_info[0].slot ) ;
	tone_put( pl_info[1].slot ) ;
	if( tag_work.on ) tone_put( tag_work.slot ) ;
}

/* puts a slot's tone in its model, when it has changed */
void tone_put( Sint32 slot )
{
	TONE_WORK *w = &tone_work[slot] ;
	Sint32 no, rate ;

	if( w->change ) {
		w->change = 0 ;
		if( w->tbl == NULL ) return ;
		if( w->scene.on ) {
			no = w->scene.no ;
			rate = w->scene.rate ;
			w->scene.on = 2 ;
		}
		else if( w->eff.on ) {
			no = w->eff.no ;
			rate = w->eff.rate ;
			w->eff.on = 2 ;
		}
		else {
			no = 0 ;
			rate = TONE_RATE ;
		}
		if( w->no != no || w->rate != rate ) {
			w->no = no ;
			w->rate = rate ;
			tone_put_color( slot, no, rate ) ;
		}
	}
}

static void tone_put_color( Sint32 slot, Sint32 no, Sint32 rate )
{
	TONE_WORK *w = &tone_work[slot] ;
	Sint8 *tbl = w->tbl ;
	Float *color ;
	Float *src ;
	Float r ;
	Sint32 obj ;

	if( no == 0 ) no = tbl[0] ;
	else no = no + 1 ;
	src = tone_tbl[no] ;
	r = rate * 0.01f ;
	color = tone_color[0] ;
	color[1] = src[0] * r ;
	color[2] = src[1] * r ;
	color[3] = src[2] * r ;
	if( mono_on ) {
		color[1] = color[2] = color[3] = ( color[1] + color[2] + color[3] ) * ( 1.0f / 3.0f ) ;
	}
	obj = draw_bone[slot][BONE_HEAD] ;
	if( tbl[3] >= 0 ) model_strip_color_set( slot, tone_color[0], obj, tbl[3], 0 ) ;
}
