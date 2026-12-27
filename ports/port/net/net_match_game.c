/*
 * net_match_game.c  Where the game stands, for netplay: compiled with the game's headers
 */

#include "types.h"
#include "gamenow.h"
#include "game.h"
#include "fight.h"
#include "judge.h"
#include "player.h"
#include "plwork.h"
#include "team.h"
#include "stgnow.h"
#include "announce.h"
#include "../net/net_game.h"

/* 1 in a match of two players, from its first round's set-up till the match is decided. What follows (the pose, 15 frames of
   it at least, then the replay, which START ends, and the loads) and the modes for one player, which load the next
   opponent as they go, are outside it; and so is the wait after a second player has come in (join_cnt), till the select */
int net_match( void )
{
	if( game_state != GS_PLAY || play_stat != PLAY_TWO || fight_stat >= FS_LOAD || join_cnt != 0 ) return 0 ;
	if( fight_step < FS_END ) return 1 ;		/* not fight_stat, which is a frame behind as a round begins */
	return pl_info[0].win < win_need && pl_info[1].win < win_need && round_no + 1 < win_need * 2 - 1 ;
}

/* any match, one player's too: nothing is written to the disk while it is on (host_log.c) */
int host_playing( void )
{
	if( game_state != GS_PLAY || fight_stat >= FS_LOAD ) return 0 ;
	return fight_step < FS_END || ( pl_info[0].win < win_need && pl_info[1].win < win_need ) ;
}

int net_stage( void )
{
	return STG_NOW ;
}

/* the first row of the picture that the life bars' frames take: in a tag battle the partners' bars stand higher, behind */
int net_bars_top( void )
{
	return game_state == GS_PLAY && mode_sel == MODE_TAG ? 20 : 28 ;
}

/* a side's life left, a fighter's or a tag team's: 0 only once beaten */
static int life_left( Sint32 pl, Sint32 tag )
{
	Sint32 life = pl_info[pl].life, most = life_max[pl], n ;

	if( tag ) life += tag_life[pl][PARTNER_NO( pl_info[pl].slot )], most *= 2 ;
	n = most > 0 ? life * 100 / most : 0 ;
	return life <= 0 ? 0 : n < 1 ? 1 : n > 100 ? 100 : n ;
}

void net_fight( NET_FIGHT *f )
{
	Sint32 pl, said ;

	memset( f, 0, sizeof( *f ) ) ;
	f->two = game_state == GS_PLAY && play_stat == PLAY_TWO && fight_stat < FS_LOAD && join_cnt == 0 ;
	if( !f->two ) return ;
	f->fighting = fight_step == FS_PLAY ;
	f->decided = fight_step == FS_END ;
	f->round_no = round_no ;
	f->need = win_need ;
	f->tag = game_mode == MODE_TAG ;
	f->stage = STG_NOW ;
	f->winner = win_pl ;
	said = result_no != ANNOUNCE_NONE ? result_no : announce_no ;
	f->end = said == RESULT_DOUBLE_KO ? END_DOUBLE_KO : said == RESULT_TIME_UP ? END_TIME_UP
		: said == RESULT_GREAT || said == RESULT_GREATEST ? END_GREAT : END_KO ;
	f->time = time_left > 99 ? 99 : time_left ;
	for( pl = 0 ; pl < 2 ; pl ++ ) {
		f->side[pl].chr = pl_info[pl].chr ;
		f->side[pl].team[0] = pl_info[pl].chr ;
		f->side[pl].team[1] = team_chr[pl][PARTNER_NO( pl_info[pl].slot )] ;
		f->side[pl].wins = pl_info[pl].win ;
		f->side[pl].life = life_left( pl, f->tag ) ;
		if( pl_info[pl].combo_on == 1 && pl_info[pl].combo > 1 ) f->side[pl].combo = pl_info[pl].combo > 30 ? 30 : pl_info[pl].combo ;
	}
}
