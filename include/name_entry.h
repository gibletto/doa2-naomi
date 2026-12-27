/* A record's name entered (name_entry.c): letters picked with the lever over the ranking, against a
   count. */
#ifndef NAME_ENTRY_H
#define NAME_ENTRY_H

#include "types.h"

#define NAME_MAX		8		/* a name's letters */

/* the work */
typedef struct NAME_ENTRY {
	Uint8	on;					/* 00 */
	Uint8	step;				/* 01: NE_ */
	Uint8	pl;					/* 02: the player who enters it */
	Uint8	blink;				/* 03: frames into the letter's blinking */
	Sint8	name[NAME_MAX + 1];	/* 04: codes of the font (font_code), NAME_END after them */
	Sint8	cursor;				/* 0d */
	Sint8	len;				/* 0e: letters entered */
	Uint8	repeat;				/* 0f: frames the lever has been held */
	Uint16	lever;				/* 10: as it was a frame before */
	Sint16	time;				/* 12: the frames the step has left */
} NAME_ENTRY;

extern NAME_ENTRY name_entry ;

extern void name_entry_init( void ) ;
extern void name_entry_load( void ) ;		/* the rankings' sprites */
/* for place no of time attack's or survival's ranking (mode, MODE_); 1 when it is done */
extern Sint32 name_entry_main( Sint32 mode, Sint32 no ) ;

#endif
