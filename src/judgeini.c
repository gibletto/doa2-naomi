/* The judge's work set up: as its task starts, and at the start of each match. */
#include "judge.h"
#include "types.h"
#include "player.h"
#include "movedata.h"
#include "gamenow.h"
#include "continue.h"
#include "plwork.h"

/* the work set up as the judge's task starts */
void judge_init( void )
{
	Sint32 i ;

	if( continue_num == 0 ) clock_cnt = 0 ;
	round_init() ;
	for( i = 0 ; i < PL_MAX ; i ++ ) {
		loss_combo[i] = 0 ;
		loss_left[i] = 0 ;
		combo_old[i] = 0 ;
		combo_on_old[i] = 0 ;
	}
	if( game_mode == MODE_SURVIVAL && play_stat == PLAY_ONE && !continue_num ) {
		surv_score = 0 ;
		chain_time = 0 ;
		chain_num = 0 ;
	}
}

/* and as a match starts, or a tag battle's partner has come in; what a player who joins in puts back is kept */
void round_init( void )
{
	round_on = 0 ;
	unk_0C24341C[0] = 0 ;
	unk_0C24341C[1] = 0 ;
	if( game_mode != MODE_SURVIVAL ) {
		perfect_all[0] = 1 ;
		perfect_all[1] = 1 ;
	}
	else {
		perfect_all[0] = 0 ;
		perfect_all[1] = 0 ;
	}
	gain_wait[0] = 0 ;
	gain_wait[1] = 0 ;
	ready_old = match_ready ;
	time_up = 0 ;
	clock_min_old = clock_min ;
	clock_sec_old = clock_sec ;
	clock_frm_old = clock_frm ;
	clock_cnt_old = clock_cnt ;
	pl_info[0].loss = 0 ;
	pl_info[1].loss = 0 ;
	if( game_mode == MODE_SURVIVAL && play_stat == PLAY_ONE ) {
		surv_score_old = surv_score ;
		chain_time_old = chain_time ;
		chain_num_old = chain_num ;
		score_move_old = 0 ;
		score_act_old = 0 ;
		unk_0C243462 = 0 ;
		chain_move = MOVE_NONE ;
	}
}

/* nothing calls it */
void unk_0C03D320( void )
{
}
