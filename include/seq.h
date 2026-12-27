/* The small script sequencer (seq.c). Nothing starts a script or reads the values. */
#ifndef SEQ_H
#define SEQ_H

#include "types.h"

typedef struct SEQ_VAL {
	Sint8	a, b, c, d;
	Sint8	unk_04;			/* 5 from the start, never read */
	Sint16	time;			/* 06: frames since the start */
	Sint16	next;			/* 08: the time of the next command, or SEQ_STOP */
} SEQ_VAL;

typedef struct SEQ_MOVE {
	float	a, b, c, d;		/* 00: the values now */
	float	to_a, to_b, to_c, to_d;	/* 10: where they go */
	Sint16	cnt;			/* 20: frames left */
} SEQ_MOVE;

/* a script's commands */
#define SEQ_SET			0	/* a, b, c, d, frames: set the values */
#define SEQ_MOVE_TO		1	/* a, b, c, d, frames: move to them */
#define SEQ_STOP		( -1 )	/* the end; also SEQ_VAL.next's "no script" */

extern SEQ_VAL seq_val;			/* the values and the script's clock */
extern SEQ_MOVE seq_move;		/* the move under way */
extern Sint16 *seq_ptr;			/* the script's next word */

extern void seq_main( void ) ;
extern void seq_init( void ) ;
extern void seq_work_init( void ) ;
extern void seq_work_main( void ) ;
extern void seq_step( void ) ;
extern void seq_command( void ) ;

#endif
