/* The tones of the characters' faces: skintone.c */
#ifndef SKINTONE_H
#define SKINTONE_H

#include "types.h"

#define TONE_MAX		4			/* one a data slot */
#define TONE_RATE		100			/* the rate of an unchanged one */

/* a tone asked for */
typedef struct TONE_SET {
	Sint8	on;				/* 00: 1 once set, 2 once drawn */
	Sint8	no;				/* 01: 0 the costume's own */
	Sint8	rate;			/* 02: in hundredths */
} TONE_SET;

/* one a data slot */
typedef struct TONE_WORK {
	Sint8	*tbl;			/* 00: the costume's row of its character's list, or 0 */
	Sint8	change;			/* 04 */
	Sint8	no, rate;		/* 05: as last put in the model */
	TONE_SET	eff;		/* 07: tone_set's, */
	TONE_SET	scene;		/* 0a: and a scene's, which goes first */
} TONE_WORK;

extern TONE_WORK tone_work[TONE_MAX] ;

extern void tone_set( Sint32 slot, Sint32 no, Sint32 rate ) ;
extern void tone_scene_set( Sint32 slot, Sint32 no, Sint32 rate ) ;
extern void tone_scene_end( void ) ;
extern void tone_clear( TONE_WORK *w ) ;
extern void tone_chr_set( Sint32 slot, Sint32 chr, Sint32 costume ) ;
extern void tone_init( void ) ;
extern void tone_put_all( void ) ;
extern void tone_put( Sint32 slot ) ;

#endif
