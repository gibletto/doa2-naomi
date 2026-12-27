/* The fighters' input histories cleared, and the search of the moves a fighter has waiting. */
#include "types.h"
#include "command.h"
#include "keyhist.h"

#define KEY_HIST_OLD	999		/* the oldest entry's frames: longer ago than any command looks */

/* both players' histories emptied */
void key_hist_init( void )
{
	Uint32 i ;
	KEY_HIST *hist ;

	for( i = 0 ; i < PL_MAX ; i ++ ) {
		hist = &key_hist[i] ;
		hist->no = 0 ;
		hist->rec[0].on = 0 ;
		hist->rec[0].trg = 0 ;
		hist->rec[0].frames = 0 ;
		hist->rec[KEY_HIST_MAX - 1].on = 0 ;
		hist->rec[KEY_HIST_MAX - 1].trg = 0 ;
		hist->rec[KEY_HIST_MAX - 1].frames = KEY_HIST_OLD ;
	}
}

/* 1 if the player has asked for the move, whether it still waits or comes next */
Sint32 cmd_queue_ck( Uint16 move )
{
	Uint32 i ;

	for( i = 0 ; i < CMD_QUEUE_MAX ; i ++ ) {
		if( cmd_queue[cmd_pl][i] == move ) return 1 ;
	}
	if( cmd_info->move_next == move ) return 1 ;
	return 0 ;
}
