/* A small sequencer: four values set, or moved to over a time, by a script of short words. It runs
   each frame, but nothing starts a script and nothing reads the values. */
#include "types.h"
#include "gamenow.h"
#include "seq.h"

SEQ_VAL seq_val ;
SEQ_MOVE seq_move ;
Sint16 *seq_ptr ;

/* two scripts that nothing starts */
Sint16 seq_script_a[] = {
	SEQ_SET, 0, 9, 19, 11, 60,
	SEQ_MOVE_TO, 0, 2, 19, 4, 10,
	SEQ_STOP
} ;
Sint16 seq_script_b[] = {
	SEQ_SET, 18, 9, 19, 11, 1,
	SEQ_MOVE_TO, 0, 9, 19, 11, 15,
	SEQ_SET, 0, 9, 19, 11, 160,
	SEQ_MOVE_TO, 0, 0, 19, 14, 13,
	SEQ_SET, 0, 0, 19, 14, 50,
	SEQ_STOP
} ;

#pragma inline( seq_work_init )

void seq_main( void )
{
	if( game_hold == 0 ) {
		if( seq_val.next != SEQ_STOP ) {
			if( seq_val.next == seq_val.time ) seq_command() ;
			if( seq_move.cnt != 0 ) seq_step() ;
			seq_val.time ++ ;
		}
		else seq_work_init() ;
	}
}

void seq_init( void )
{
	seq_work_init() ;
}

void seq_work_init( void )
{
	seq_val.a = 20 ;
	seq_val.b = 0 ;
	seq_val.c = 21 ;
	seq_val.d = 8 ;
	seq_val.unk_04 = 5 ;
	seq_val.time = 0 ;
	seq_val.next = SEQ_STOP ;
	seq_move.cnt = 0 ;
}

void seq_work_main( void )
{
	if( seq_val.next != SEQ_STOP ) {
		if( seq_val.next == seq_val.time ) seq_command() ;
		if( seq_move.cnt != 0 ) seq_step() ;
		seq_val.time ++ ;
	}
	else seq_work_init() ;
}

/* one frame of the move */
void seq_step( void )
{
	seq_move.a += ( seq_move.to_a - seq_move.a ) / seq_move.cnt ;
	seq_move.b += ( seq_move.to_b - seq_move.b ) / seq_move.cnt ;
	seq_move.c += ( seq_move.to_c - seq_move.c ) / seq_move.cnt ;
	seq_move.d += ( seq_move.to_d - seq_move.d ) / seq_move.cnt ;
	seq_val.a = seq_move.a ;
	seq_val.b = seq_move.b ;
	seq_val.c = seq_move.c ;
	seq_val.d = seq_move.d ;
	seq_move.cnt -- ;
}

/* the script's next command */
void seq_command( void )
{
	switch( *seq_ptr ) {
	case SEQ_SET :
		seq_ptr ++ ;
		seq_val.a = *seq_ptr ++ ;
		seq_val.b = *seq_ptr ++ ;
		seq_val.c = *seq_ptr ++ ;
		seq_val.d = *seq_ptr ++ ;
		seq_val.next = seq_val.time + *seq_ptr ++ ;
		break ;

	case SEQ_MOVE_TO :
		seq_ptr ++ ;
		seq_move.a = seq_val.a ;
		seq_move.b = seq_val.b ;
		seq_move.c = seq_val.c ;
		seq_move.d = seq_val.d ;
		seq_move.to_a = *seq_ptr ++ ;
		seq_move.to_b = *seq_ptr ++ ;
		seq_move.to_c = *seq_ptr ++ ;
		seq_move.to_d = *seq_ptr ++ ;
		seq_move.cnt = *seq_ptr ++ ;
		seq_val.next = seq_val.time + seq_move.cnt ;
		break ;

	case SEQ_STOP :
		seq_val.next = SEQ_STOP ;
		break ;

	default :
		seq_val.next = SEQ_STOP ;
		break ;
	}
}
