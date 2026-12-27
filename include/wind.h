/* The wind (stgwind.c), which moves hair, cloth and what is adrift. */
#ifndef WIND_H
#define WIND_H

#include "types.h"
#include "matrix.h"

/* the wind: a base and two waves for its strength, and a way that swings */
typedef struct WIND_WORK {
	Uint8	state;			/* 0x00: WIND_ in stgwind.c */
	Uint8	kind, kind2;	/* 0x01: the waves' shapes */
	Sint16	time, time_rnd;	/* 0x04: how long the first lasts, and what is added at random */
	Sint16	max, cnt;		/* 0x08 */
	Sint16	max2, cnt2;		/* 0x0C: the second */
	Float	base;			/* 0x10 */
	Float	amp_lo, amp_rnd, amp;	/* 0x14 */
	Float	amp2;			/* 0x20 */
	Uint8	unk_24[4];
	Uint16	rx, ry;			/* 0x28: the way it blows */
	Uint16	rx_amp;			/* 0x2C: how far each swings */
	Sint16	rx_cnt, rx_max;
	Uint16	ry_amp;			/* 0x32 */
	Sint16	ry_cnt, ry_max;
	Sint16	stop_cnt;		/* 0x38: a calm */
	Sint16	stop, stop_rnd;
	Sint16	stop_max;		/* 0x3E */
} WIND_WORK;

extern WIND_WORK wind_work ;
extern void wind_init( void ) ;
extern void wind_main( void ) ;
extern Sint32 swing_get( Float amp, Sint32 cnt, Sint32 max ) ;
extern void wind_add( VECTOR *v, Sint32 dist, VECTOR *pos ) ;

#endif
