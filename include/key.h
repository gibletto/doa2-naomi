/* The controls: each player's switches as read from the JAMMA I/O boards once a frame
   (key_read in main.c), the cabinet's own switches, and the analog inputs. */
#ifndef KEY_H
#define KEY_H

#include "types.h"

#define KEY_MAX		4		/* players read; key[key_num] holds them all ORed */

/* a player's switches (KEY.on and the rest): the JVS reply's two bytes read as one little-endian
   word, so the first byte (start, service, the lever, buttons 1 and 2) is the low one */
#define KEY_START	0x0080
#define KEY_SERVICE	0x0040
#define KEY_UP		0x0020
#define KEY_DOWN	0x0010
#define KEY_LEFT	0x0008
#define KEY_RIGHT	0x0004
#define KEY_B1		0x0002
#define KEY_B2		0x0001
#define KEY_B3		0x8000
#define KEY_BUTTON	( KEY_B1 | KEY_B2 | KEY_B3 )

/* the cabinet's switches (sys_key): the JVS reply's system byte */
#define SYS_TEST	0x0080

/* the auto-repeat count's flag: the first repeat has come */
#define KEY_REPEAT	0x8000

typedef struct KEY {
	Uint16	on;			/* 00: held */
	Uint16	trg;		/* 02: pressed this frame (and each repeat) */
	Uint16	off;		/* 04: let go this frame */
	Uint16	old;		/* 06: last frame's */
	Uint16	rep_wait;	/* 08: frames held before the first repeat; 0 no repeat */
	Uint16	rep_rate;	/* 0a: frames between repeats */
	Uint16	rep_cnt;	/* 0c: frames held, KEY_REPEAT once repeating */
} KEY;

extern KEY key[KEY_MAX + 1];
extern KEY sys_key;
extern Sint16 analog[8];

extern void key_init( void ) ;
extern void key_read( void ) ;

/* a fighter's input history: its last 16 changes */
#define KEY_HIST_MAX	16

typedef struct KEY_HIST_REC {
	Uint16	frames;		/* held this long */
	Uint8	on;			/* the lever and buttons held (CMD_) */
	Uint8	trg;		/* those of them just pressed */
} KEY_HIST_REC;

typedef struct KEY_HIST {
	KEY_HIST_REC	rec[KEY_HIST_MAX];	/* 00: a ring */
	Uint8	no;				/* 40: the newest one's place in it */
} KEY_HIST;

#endif
