/* The judge of a round: takes the damage off the players' lives, counts the
   time, says who has won, and keeps survival's score. */
#include "judge.h"
#include "types.h"
#include "matrix.h"
#include "sega.h"
#include "chr_id.h"
#include "task.h"
#include "player.h"
#include "movedata.h"
#include "model.h"
#include "sound.h"
#include "gamenow.h"
#include "game.h"
#include "hud.h"
#include "plwork.h"

#define CHAIN_TIME		600
#define SCORE_MAX		999999999
#define CLOCK_MIN_MAX	99

/* the gauge: what it loses and gains a frame, and the frames before it gains */
#define LOSS_SPEED		3
#define GAIN_SPEED		2
#define GAIN_WAIT		20

/* a life in ten thousandths of what it started at */
#define LIFE_RATE( life, pl )	( ( life ) * 10000 / life_max[pl] )

/* the life of a side's fighter that waits */
#define TAG_LIFE( pl )	tag_life[pl][PARTNER_NO( pl_info[pl].slot )]

/* the lost life the gauge still shows goes, now that the combo is over */
#define LOSS_END( pl )	{ \
	loss_left[pl] += loss_combo[pl] ; \
	loss_combo[pl] = 0 ; \
}


/****************************************************************/
/*			Data												*/
/****************************************************************/
Uint8 rule_off = 0 ;

Sint16 life_tbl[LIFE_MAX_NUM] = { 20, 45, 60, 75, 90, 90 } ;

Uint16 appeal_move[FIGHTER_MAX][APPEAL_MAX] = {
	{ 217, 218, 0, 0 },		/* ZACK */
	{ 214, 215, 0, 0 },		/* TINA */
	{ 219, 0, 0, 0 },		/* JANNLEE */
	{ 216, 217, 0, 0 },		/* EIN */
	{ 218, 219, 220, 0 },	/* HAYABUSA */
	{ 221, 0, 0, 0 },		/* KASUMI */
	{ 217, 218, 0, 0 },		/* GENFU */
	{ 221, 222, 0, 0 },		/* HELENA */
	{ 215, 216, 0, 0 },		/* LEON */
	{ 224, 225, 226, 232 },	/* BASS */
	{ 0, 0, 0, 0 },			/* MAM */
	{ 0, 0, 0, 0 },			/* RAIDOU */
	{ 219, 220, 221, 222 },	/* LEIFANG */
	{ 219, 220, 221, 0 },	/* AYANE */
	{ 0, 0, 0, 0 },			/* WAKABASS */
	{ 0, 0, 0, 0 },			/* INDIA */
	{ 0, 0, 0, 0 },			/* ROLAND */
	{ 215, 216, 0, 0 }		/* BANKOTSUBOU */
} ;

/* not used: survival's points, which score_main and score_hit have as numbers */
Sint32 score_tbl[4] = { 1000, 3000, 5000, 10000 } ;


/****************************************************************/
/*			Work												*/
/****************************************************************/
Uint8 time_cnt ;
Uint8 clock_cnt ;
Uint8 clock_cnt_old ;
Uint8 round_on ;
Uint16 unk_0C24341C[2] ;
Uint8 perfect_all[2] ;
Uint8 ready_old ;
Uint8 time_up ;
Uint8 gain_wait[PL_MAX] ;
Uint8 clock_min_old ;
Uint8 clock_sec_old ;
Uint8 clock_frm_old ;
Sint32 join_old ;
Sint32 loss_combo[PL_MAX] ;
Sint32 loss_left[PL_MAX] ;
Sint32 combo_old[PL_MAX] ;
Sint32 combo_on_old[PL_MAX] ;
Sint32 surv_score_old ;
Uint16 chain_time ;
Uint16 chain_time_old ;
Uint16 chain_num ;
Uint16 chain_num_old ;
Uint16 chain_move ;
Uint16 score_move_old ;
Uint8 score_combo_old ;
Uint8 score_act_old ;
Uint8 unk_0C243462 ;


/****************************************************************/
/*			Routines											*/
/****************************************************************/
/* the judge's task */
void judge_task( void )
{
	judge_init() ;
	while( 1 ) {
		task_sleep( 1 ) ;
		judge_main() ;
		if( game_mode == MODE_SURVIVAL ) score_main() ;
	}
}

/* a frame of the round: the gauges, the lives, the time and the winner */
void judge_main( void )
{
	Sint32 i ;
	Sint32 opl ;

	nlLocate( 30, 45 ) ;		/* nothing is printed there */
	for( i = 0 ; i < PL_MAX ; i ++ ) {
		opl = 1 - i ;
		if( pl_info[i].combo_new == 1 ) LOSS_END( opl )
		if( pl_info[i].combo_on == 1 ) {
			if( combo_old[i] > pl_info[i].combo ) LOSS_END( opl )
			combo_old[i] = pl_info[i].combo ;
		}
		else {
			if( combo_on_old[i] == 1 ) LOSS_END( opl )
			combo_old[i] = 0 ;
		}
		combo_on_old[i] = pl_info[i].combo_on ;
	}
	for( i = 0 ; i < PL_MAX ; i ++ ) {
		if( loss_left[i] != 0 ) {
			pl_info[i].gain = 0 ;
			gain_wait[i] = 0 ;
			if( unk_0C2561CC != 7 ) {
				if( loss_left[i] < LOSS_SPEED ) {
					loss_left[i] = 0 ;
					pl_info[i].loss = loss_combo[i] + loss_left[i] ;
				}
				else {
					loss_left[i] -= LOSS_SPEED ;
					pl_info[i].loss = loss_combo[i] + loss_left[i] ;
				}
			}
			else loss_left[i] = 0 ;
		}
		else if( pl_info[i].gain != 0 ) {
			loss_left[i] = 0 ;
			if( gain_wait[i] != 0 ) gain_wait[i] -- ;
			else {
				pl_info[i].loss = loss_combo[i] ;
				if( pl_info[i].gain > GAIN_SPEED ) pl_info[i].gain -= GAIN_SPEED ;
				else pl_info[i].gain = 0 ;
			}
		}
	}
	/* a challenger has come in: the play time and the score go back to what they were as the match began */
	if( join_old == 0 && join_old != join_pl ) {
		clock_min = clock_min_old ;
		clock_sec = clock_sec_old ;
		clock_frm = clock_frm_old ;
		clock_cnt = clock_cnt_old ;
		chain_time = chain_time_old ;
		chain_num = chain_num_old ;
		surv_score = surv_score_old ;
	}
	join_old = join_pl ;
	if( match_ready == 1 && ready_old == 0 ) round_init() ;
	ready_old = match_ready ;
	if( round_start == 1 ) {
		round_start = 0 ;
		round_on = 1 ;
		time_cnt = time_rate + 0xFF ;
		time_up = 0 ;
		if( conte_on == 0 && game_mode != MODE_ATTRACT ) {
			if( game_mode == MODE_TAG ) {
				/* only while each side's two have the same life, not as a partner comes in for one who was hit */
				if( !( tag_life[0][0] ^ tag_life[0][1] ) && !( tag_life[1][0] ^ tag_life[1][1] ) ) snd_sys_wait( VOICE_START, 3 ) ;
			}
			else snd_sys_wait( VOICE_START, 3 ) ;
		}
	}
	if( round_on ) {
		if( time_up != 1 ) {
			if( game_mode != MODE_ATTRACT || conte_fight != 0 ) life_main() ;
			else {		/* the attract mode's fights take no life */
				pl_info[0].damage = 0 ;
				pl_info[1].damage = 0 ;
				pl_info[0].heal = 0 ;
				pl_info[1].heal = 0 ;
				pl_info[0].combo_damage = 0 ;
				pl_info[1].combo_damage = 0 ;
			}
			if( game_mode == MODE_TAG ) judge_tag() ;
			else if( pl_info[0].life != 0 ) {
				if( pl_info[1].life == 0 ) {
					win_pl = 0 ;
					round_over = 1 ;
					perfect_all[1] = 0 ;
					if( pl_info[0].life == life_max[0] && pl_info[0].entry == 1 ) {
						if( pl_info[0].win == win_need - 1 && perfect_all[0] == 1 ) {
							if( game_mode == MODE_STORY && play_stat == PLAY_ONE ) {
								result_no = RESULT_KO ;
								snd_se( VOICE_KO ) ;
							}
							else {
								result_no = RESULT_GREATEST ;
								snd_se( VOICE_GREATEST ) ;
							}
						}
						else {
							if( game_mode == MODE_STORY && play_stat == PLAY_ONE ) {
								result_no = RESULT_KO ;
								snd_se( VOICE_KO ) ;
							}
							else {
								result_no = RESULT_GREAT ;
								snd_se( VOICE_GREAT ) ;
							}
						}
					}
					else {
						result_no = RESULT_KO ;
						snd_se( VOICE_KO ) ;
						perfect_all[0] = 0 ;
					}
				}
			}
			else {
				if( pl_info[1].life != 0 ) {
					win_pl = 1 ;
					round_over = 1 ;
					perfect_all[0] = 0 ;
					if( pl_info[1].life == life_max[1] && pl_info[1].entry == 1 ) {
						if( pl_info[1].win == win_need - 1 && perfect_all[1] == 1 ) {
							if( game_mode == MODE_STORY && play_stat == PLAY_ONE ) {
								result_no = RESULT_KO ;
								snd_se( VOICE_KO ) ;
							}
							else {
								result_no = RESULT_GREATEST ;
								snd_se( VOICE_GREATEST ) ;
							}
						}
						else {
							if( game_mode == MODE_STORY && play_stat == PLAY_ONE ) {
								result_no = RESULT_KO ;
								snd_se( VOICE_KO ) ;
							}
							else {
								result_no = RESULT_GREAT ;
								snd_se( VOICE_GREAT ) ;
							}
						}
					}
					else {
						result_no = RESULT_KO ;
						snd_se( VOICE_KO ) ;
						perfect_all[1] = 0 ;
					}
				}
				else {
					win_pl = WIN_DRAW ;
					round_over = 1 ;
					result_no = RESULT_DOUBLE_KO ;
					snd_se( VOICE_DOUBLE_KO ) ;
				}
			}
		}
		if( pl_info[0].life != 0 && pl_info[1].life != 0 ) {
			if( time_up == 0 ) {
				if( rule_off == 0 ) time_main() ;
			}
			else {
				time_up = 0 ;
				perfect_all[0] = 0 ;
				perfect_all[1] = 0 ;
				time_frac = 0 ;
				result_no = RESULT_TIME_UP ;
				snd_se( VOICE_TIME_UP ) ;
				if( game_mode == MODE_TAG ) judge_tag_time() ;
				else if( handicap_1p != HANDICAP_NONE && life_tbl[handicap_1p] == pl_info[0].life
					&& handicap_2p != HANDICAP_NONE && life_tbl[handicap_2p] == pl_info[1].life ) win_pl = WIN_DRAW ;
				else if( LIFE_RATE( pl_info[0].life, 0 ) > LIFE_RATE( pl_info[1].life, 1 ) ) win_pl = 0 ;
				else if( LIFE_RATE( pl_info[0].life, 0 ) < LIFE_RATE( pl_info[1].life, 1 ) ) win_pl = 1 ;
				else win_pl = WIN_DRAW ;
				round_over = 1 ;
			}
		}
		if( fight_stat == FS_PLAY ) {
			if( rule_off == 0 ) ;		/* tested, and nothing done */
		}
		if( round_over == 1 ) {
			unk_0C256179 = 1 ;
			round_on = 0 ;
			unk_0C24341C[0] = 0 ;
			unk_0C24341C[1] = 0 ;
			LOSS_END( 0 )
			LOSS_END( 1 )
		}
	}
}

/* the round's time, and the time played */
void time_main( void )
{
	time_cnt ++ ;
	if( time_rate <= time_cnt ) {
		time_cnt = 0 ;
		if( time_left == 0 ) time_up = 1 ;
		else if( time_no != TIME_NONE && play_stat != PLAY_DEMO ) time_left -- ;
	}
	time_frac = ( time_rate - time_cnt - 1 ) * 100 / time_rate ;
	if( time_up != 1 ) {
		if( play_stat == PLAY_ONE ) {
			clock_cnt ++ ;
			if( time_rate <= clock_cnt ) {
				clock_cnt = 0 ;
				clock_sec ++ ;
				if( clock_sec >= 60 ) {
					clock_sec = 0 ;
					clock_min ++ ;
					if( clock_min >= CLOCK_MIN_MAX ) clock_min = CLOCK_MIN_MAX ;
				}
			}
			clock_frm = clock_cnt ;
		}
	}
	else time_frac = 0 ;
}

/* the damage taken off the lives, or what a fighter gets back given to it */
void life_main( void )
{
	Sint32 i ;

	for( i = 0 ; i < PL_MAX ; i ++ ) {
		if( pl_info[i].damage ) {
			pl_info[i].gain = 0 ;
			gain_wait[i] = 0 ;
			if( pl_info[i].life >= pl_info[i].damage ) {
				if( pl_info[1 - i].combo_on == 1 ) loss_combo[i] += pl_info[i].damage ;
				else {
					loss_combo[i] += pl_info[i].damage ;
					LOSS_END( i )
				}
				pl_info[i].loss = loss_combo[i] + loss_left[i] ;
				if( !rule_off ) {
					if( life_dec[i] != 0 ) pl_info[i].life -= pl_info[i].damage ;
				}
			}
			else {
				loss_left[i] += pl_info[i].life ;
				pl_info[i].loss = loss_combo[i] + loss_left[i] ;
				if( !rule_off ) pl_info[i].life = 0 ;
			}
			pl_info[i].damage = 0 ;
		}
		else if( pl_info[i].heal != 0 ) {
			loss_left[i] = 0 ;
			pl_info[i].loss = loss_combo[i] ;
			if( pl_info[i].life + pl_info[i].heal > life_max[i] ) pl_info[i].heal = life_max[i] - pl_info[i].life ;
			pl_info[i].life += pl_info[i].heal ;
			pl_info[i].gain = pl_info[i].heal ;
			if( pl_info[i].gain ) gain_wait[i] = GAIN_WAIT ;
			else gain_wait[i] = 0 ;
			pl_info[i].heal = 0 ;
		}
	}
}

/* nothing calls it */
void unk_0C03C768( void )
{
}

/* nor this */
void damage_clear( void )
{
	pl_info[0].damage = 0 ;
	pl_info[1].damage = 0 ;
	pl_info[0].heal = 0 ;
	pl_info[1].heal = 0 ;
}

/* a tag battle's: the round ends as a fighter is beaten, but the words are shown only when its partner is too */
void judge_tag( void )
{
	if( pl_info[0].life != 0 ) {
		if( pl_info[1].life == 0 ) {
			win_pl = 0 ;
			round_over = 1 ;
			perfect_all[1] = 0 ;
			if( !TAG_LIFE( 1 ) ) {
				if( pl_info[0].life == life_max[0] && TAG_LIFE( 0 ) == life_max[0] && pl_info[0].entry == 1 ) {
					if( pl_info[0].win == win_need - 1 && perfect_all[0] == 1 ) {
						result_no = RESULT_GREATEST ;
						snd_se( VOICE_GREATEST ) ;
					}
					else {
						result_no = RESULT_GREAT ;
						snd_se( VOICE_GREAT ) ;
					}
				}
				else {
					result_no = RESULT_KO ;
					snd_se( VOICE_KO ) ;
					perfect_all[0] = 0 ;
				}
			}
		}
	}
	else {
		if( pl_info[1].life != 0 ) {
			win_pl = 1 ;
			round_over = 1 ;
			perfect_all[0] = 0 ;
			if( !TAG_LIFE( 0 ) ) {
				if( pl_info[1].life == life_max[1] && TAG_LIFE( 1 ) == life_max[1] && pl_info[1].entry == 1 ) {
					if( pl_info[1].win == win_need - 1 && perfect_all[1] == 1 ) {
						result_no = RESULT_GREATEST ;
						snd_se( VOICE_GREAT ) ;		/* Tecmo's slip: the first side has GREATEST's voice here */
					}
					else {
						result_no = RESULT_GREAT ;
						snd_se( VOICE_GREAT ) ;
					}
				}
				else {
					result_no = RESULT_KO ;
					snd_se( VOICE_KO ) ;
					perfect_all[1] = 0 ;
				}
			}
		}
		else {
			if( TAG_LIFE( 0 ) && !TAG_LIFE( 1 ) ) win_pl = 0 ;
			else if( TAG_LIFE( 1 ) && !TAG_LIFE( 0 ) ) win_pl = 1 ;
			else win_pl = WIN_DRAW ;
			round_over = 1 ;
			if( !TAG_LIFE( 0 ) && !TAG_LIFE( 1 ) ) {
				result_no = RESULT_DOUBLE_KO ;
				snd_se( VOICE_DOUBLE_KO ) ;
			}
		}
	}
}

/* and its winner when the time is up */
void judge_tag_time( void )
{
	Sint32 life0, life1 ;

	if( ( pl_info[0].life == 0 || !TAG_LIFE( 0 ) ) && pl_info[1].life != 0 && TAG_LIFE( 1 ) ) win_pl = 1 ;
	else if( ( pl_info[1].life == 0 || !TAG_LIFE( 1 ) ) && pl_info[0].life != 0 && TAG_LIFE( 0 ) ) win_pl = 0 ;
	else if( handicap_1p != HANDICAP_NONE && life_tbl[handicap_1p] == pl_info[0].life
		&& life_tbl[handicap_1p] == TAG_LIFE( 0 )
		&& handicap_2p != HANDICAP_NONE && life_tbl[handicap_2p] == pl_info[1].life
		&& life_tbl[handicap_2p] == TAG_LIFE( 1 ) ) win_pl = WIN_DRAW ;
	else {
		life0 = pl_info[0].life + TAG_LIFE( 0 ) ;
		life1 = pl_info[1].life + TAG_LIFE( 1 ) ;
		if( LIFE_RATE( life0, 0 ) > LIFE_RATE( life1, 1 ) ) win_pl = 0 ;
		else if( LIFE_RATE( life0, 0 ) < LIFE_RATE( life1, 1 ) ) win_pl = 1 ;
		else win_pl = WIN_DRAW ;
	}
}

/* 1 when the move is one of the fighter's taunts */
Sint32 appeal_ck( Uint16 move, Uint8 chr )
{
	Sint32 i ;

	for( i = 0 ; i < APPEAL_MAX ; i ++ ) {
		if( appeal_move[chr][i] == 0 ) return 0 ;
		if( move == appeal_move[chr][i] ) return 1 ;
	}
	return 0 ;
}

/* survival's score: the time, and what is left of it at a win; the combos and the taunts; and a hit that sends
   the other at a wall, which starts a chain: while that lasts, throws and more such hits score too */
void score_main( void )
{
	Sint32 pl, opl ;
	Sint32 rate ;
	Sint32 point ;
	Sint32 time ;
	Sint32 min ;
	Uint32 num ;
	Sint32 appeal ;
	Sint32 move ;

	if( play_stat != PLAY_ONE ) return ;
	if( pl_info[0].entry == 1 ) {
		pl = 0 ;
		opl = 1 ;
	}
	else {
		pl = 1 ;
		opl = 0 ;
	}
	rate = 1 ;
	if( chain_num > 1 && chain_time ) rate = 2 ;
	point = 0 ;
	if( !rule_off && round_on ) surv_score ++ ;
	if( round_over && win_pl == pl && time_no != TIME_NONE ) {
		time = time_left ;
		if( time_no > 1 ) {
			time -= ( time_no - 1 ) * 10 ;
			if( time < 0 ) time = 0 ;
		}
		if( result_no == RESULT_GREAT ) surv_score += time * 3000 ;
		else surv_score += time * 1000 ;
	}
	if( score_combo_old != pl_info[pl].combo || pl_info[pl].combo_new ) {
		if( chain_time ) min = 1 ;		/* the hits a combo scores from */
		else min = 4 ;
		if( pl_info[pl].combo >= min ) {
			point = ( pl_info[pl].combo - min + 1 ) * 1000 + ( pl_info[pl].combo - min ) * 1000 ;
		}
	}
	score_combo_old = pl_info[pl].combo ;
	if( point ) {
		surv_score += num = rate * point ;
		point_set( BONE_POS( opl, BONE_CHEST ), POINT_SCORE | POINT_SMALL, num ) ;
	}
	if( chain_time ) {
		if( pl_info[pl].act == ACT_THROW && score_act_old == ACT_THROW_TRY ) {
			num = 5000 ;
			surv_score += num ;
			point_set( BONE_POS( pl, BONE_HEAD ), POINT_SCORE | POINT_SMALL, num ) ;
		}
	}
	score_act_old = pl_info[pl].act ;
	if( chain_time ) {
		if( ( pl_info[opl].slam == SLAM_WALL || pl_info[opl].wall_touch == WT_BREAK ) && chain_move != pl_info[pl].move ) {
			chain_num ++ ;
			chain_time = CHAIN_TIME ;
			num = 10000 ;
			surv_score += num ;
			point_set( BONE_POS( pl, BONE_HEAD ), POINT_SCORE | POINT_SMALL, num ) ;
			chain_move = pl_info[pl].move ;
		}
		move = chain_move ;
		if( move != MOVE_NONE && move != pl_info[pl].move ) chain_move = MOVE_NONE ;
		if( round_on ) {
			chain_time -- ;
			if( !chain_time ) chain_num = 0 ;
		}
	}
	else if( pl_info[opl].slam == SLAM_WALL || pl_info[opl].wall_touch == WT_BREAK ) {
		chain_num = 1 ;
		chain_time = CHAIN_TIME ;
		num = 3000 ;
		surv_score += num ;
		point_set( BONE_POS( pl, BONE_HEAD ), POINT_SCORE | POINT_SMALL, num ) ;
		chain_move = pl_info[pl].move ;
	}
	if( score_move_old != pl_info[pl].move && appeal_ck( score_move_old, pl_info[pl].chr )
		&& pl_info[pl].act != ACT_STUN && pl_info[pl].act != ACT_HIT
		&& pl_info[pl].act != ACT_THROWN && pl_info[pl].act != ACT_HELD ) {
		appeal = rate * 5000 ;
		surv_score += appeal ;
		point_set( BONE_POS( pl, BONE_HEAD ), POINT_SCORE | POINT_SMALL, appeal ) ;
	}
	score_move_old = pl_info[pl].move ;
	if( ( Uint32 )surv_score > SCORE_MAX ) surv_score = SCORE_MAX ;
}

/* the points for a hit on pl whose word is shown: a counter's, or a high one's. A player who is hit gives none */
void score_hit( Uint8 pl, Uint8 kind )
{
	if( game_mode == MODE_SURVIVAL && play_stat == PLAY_ONE ) {
		if( pl_info[pl].entry != 1 ) {
			if( kind > 0 && kind < HM_HI_COUNTER ) {
				surv_score += 1000 ;
				point_set( BONE_POS( pl, BONE_HEAD ), POINT_SCORE | POINT_SMALL, 1000 ) ;
			}
			else if( kind > HM_COUNTER_HOLD && kind < HM_MAX ) {
				surv_score += 3000 ;
				point_set( BONE_POS( pl, BONE_HEAD ), POINT_SCORE | POINT_SMALL, 3000 ) ;
			}
		}
	}
}

/* survival: an item is picked up at pos; what gives life gives points to one who needs none */
void item_get( Sint32 kind, VECTOR *pos )
{
	Sint32 pl ;
	Sint32 rate ;

	if( game_mode == MODE_SURVIVAL && play_stat == PLAY_ONE ) {
		if( pl_info[0].entry == 1 ) pl = 0 ;
		else pl = 1 ;
		rate = 1 ;
		if( chain_time ) {
			if( chain_num == 1 ) rate = 2 ;
			else rate = 4 ;
		}
		switch( kind ) {
		case IK_10000 :
			surv_score += rate * 10000 ;
			point_set( pos, POINT_SCORE, rate * 10000 ) ;
			break ;
		case IK_LIFE50 :
			if( pl_info[pl].life == life_max[pl] ) {
				surv_score += rate * 20000 ;
				point_set( pos, POINT_SCORE, rate * 20000 ) ;
			}
			else {
				pl_info[pl].life += 50 ;
				point_set( pos, POINT_LIFE, 50 ) ;
			}
			break ;
		case IK_LIFE_FULL :
			if( pl_info[pl].life == life_max[pl] ) {
				surv_score += rate * 50000 ;
				point_set( pos, POINT_SCORE, rate * 50000 ) ;
			}
			else {
				pl_info[pl].life = life_max[pl] ;
				point_set( pos, POINT_LIFE, 0 ) ;
			}
			break ;
		case IK_5000 :
			surv_score += rate * 5000 ;
			point_set( pos, POINT_SCORE, rate * 5000 ) ;
			break ;
		case IK_LIFE100 :
			if( pl_info[pl].life == life_max[pl] ) {
				surv_score += rate * 30000 ;
				point_set( pos, POINT_SCORE, rate * 30000 ) ;
			}
			else {
				pl_info[pl].life += 100 ;
				point_set( pos, POINT_LIFE, 100 ) ;
			}
			break ;
		case IK_20000 :
			surv_score += rate * 20000 ;
			point_set( pos, POINT_SCORE, rate * 20000 ) ;
			break ;
		case IK_30000 :
			surv_score += rate * 30000 ;
			point_set( pos, POINT_SCORE, rate * 30000 ) ;
			break ;
		}
		if( pl_info[pl].life > life_max[pl] ) pl_info[pl].life = life_max[pl] ;
	}
}
