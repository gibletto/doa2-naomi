/* The players' commands: the task that turns the pads into the lever and button histories, lets each
   player's code (a person's or the computer's) ask for a move, and keeps what the last frame did;
   and the tests of moves and states that code shares. */
#include "types.h"
#include "angle.h"
#include "sega.h"
#include "matrix.h"
#include "chr_id.h"
#include "task.h"
#include "key.h"
#include "player.h"
#include "plmain.h"
#include "movedata.h"
#include "gamenow.h"
#include "hud.h"
#include "game.h"
#include "command.h"
#include "com.h"
#include "cmdmain.h"
#include "cmdplace.h"
#include "keyhist.h"
#include "plcall.h"
#include "hitmap.h"
#include "camera.h"
#include "fight.h"
#include "conte.h"
#include "plpos.h"
#include "judge.h"
#include "plwork.h"
#include "stgnow.h"

/* plmove.c's: the types wanted here for some of its others keep plmove.h out */
extern Uint8 move_act( Uint16 move, Sint32 pl ) ;
extern void move_time_get( Uint16 move, Uint8 pl ) ;

extern void hud_hold_set( Sint32 pl, Sint32 kind, Sint32 on ) ;		/* hudgame.c, which takes three bytes */

/* the work of the players' commands and the computer's, which command.h has in its order */
Uint8 com_level_row ;
Sint32 com_run_cnt ;
Sint32 cmd_off ;
Uint8 unk_0C252DFC[24] ;
Sint32 unk_0C252E14 ;
Sint32 down_held[PL_MAX] ;
Sint32 free_way[PL_MAX] ;
Uint8 free_way_on[PL_MAX] ;
Uint8 unk_0C252E2A[10] ;
Sint32 free_way_now[PL_MAX] ;
Sint32 cmd_list_no ;
Sint32 cmd_list_kind ;
Sint32 cmd_list_common ;
Sint32 stance_now ;
Sint32 down_keys[PL_MAX] ;
Sint32 down_max[PL_MAX] ;
Float front_y ;
Float unk_0C252E60 ;
Sint32 free_way_time[PL_MAX] ;
Uint16 unk_0C252E6C ;
Uint8 unk_0C252E6E ;
Uint8 unk_0C252E6F ;
Uint8 unk_0C252E70 ;
Uint8 unk_0C252E71 ;
Sint8 com_stage ;
Uint8 com_kind_old[PL_MAX] ;
Sint8 com_ready_step[PL_MAX] ;
Sint8 com_ready_on[PL_MAX][3] ;
Uint8 unk_0C252E7D[4] ;
Uint8 dummy_no ;
Uint8 dummy_no_old ;
Uint8 unk_0C252E83 ;
Uint8 unk_0C252E84 ;
Uint8 unk_0C252E85[13] ;
Uint8 cmd_pl ;
Uint8 cmd_opp ;
Uint8 unk_0C252E94[4] ;
Uint16 cmd_move ;
PL_INFO *cmd_info ;
PL_INFO *cmd_opp_info ;
Uint8 throw_next_ok[PL_MAX] ;
Uint8 att_next_ok[PL_MAX] ;
Uint16 move_time[PL_MAX] ;
Uint16 move_time_old[PL_MAX] ;
Uint8 cmd_act[PL_MAX] ;
Uint8 cmd_act_old[PL_MAX] ;
Uint8 cmd_act_old2[PL_MAX] ;
Uint16 cmd_req[PL_MAX] ;
Uint8 unk_0C252EBA[2] ;
Uint16 move_now[PL_MAX] ;
Uint16 cmd_req_old[PL_MAX] ;
Uint8 cmd_first ;
Uint8 unk_0C252EC5[2] ;
Uint8 unk_0C252EC7 ;
Uint8 unk_0C252EC8[2] ;
Sint16 crouch_time[PL_MAX] ;
Sint16 cmd_req_time[PL_MAX] ;
Uint8 cmd_back[PL_MAX] ;
Uint8 cmd_mirror[PL_MAX] ;
Uint8 cmd_lane[PL_MAX] ;
Sint16 cmd_wait[PL_MAX] ;
Sint16 down_cnt[PL_MAX] ;
Uint8 down_step[PL_MAX] ;
Uint8 opp_move_last[PL_MAX] ;
Uint16 cmd_queue[PL_MAX][CMD_QUEUE_MAX] ;
Sint8 cmd_queue_num[PL_MAX] ;
Uint8 unk_0C252EF6[14] ;
COM_LEVEL *com_level ;
COM_WORK com_work[PL_MAX] ;
COM_WORK *com_wk ;
COM_PARAM *com_param ;
Uint8 com_list_done ;
Uint8 unk_0C253101[5] ;
Sint16 unk_0C253106 ;
Sint16 att_start[PL_MAX] ;
Sint16 att_active[PL_MAX] ;
Sint16 att_recover[PL_MAX] ;
Sint16 att_left[PL_MAX] ;
Uint8 unk_0C253118[4] ;
Uint8 act_old[PL_MAX] ;
Uint8 part_old[PL_MAX] ;
Uint16 move_old[PL_MAX] ;
Uint16 move_next_old[PL_MAX] ;
Uint8 cmd_stat_old ;
Sint16 life_old[PL_MAX] ;
Uint8 match_ready_old ;
Uint8 free_old[PL_MAX] ;
Uint8 move_stat_old[PL_MAX] ;
Uint8 crouch_old[PL_MAX] ;
Uint8 fall_old[PL_MAX] ;
Uint8 act_last[PL_MAX] ;
Sint8 cmd_init_wait ;
Sint8 com_init_wait ;
Sint16 cancel_cnt ;
Sint16 throw_next_lock[PL_MAX] ;
Uint8 auto_guard ;
Uint8 unk_0C253143[3] ;
KEY_HIST key_hist[PL_MAX] ;
KEY_HIST *cmd_hist ;
Uint8 unk_0C2531D0[5] ;
Uint8 hist_past ;
Uint8 hist_past_on ;
Sint16 throw_next_from[PL_MAX] ;
Uint8 throw_next_miss[PL_MAX] ;
Sint16 throw_next_to ;
Sint16 throw_next_len ;
Uint8 hold_disp_old[PL_MAX] ;
Sint16 att_view_ang[PL_MAX] ;
GUARD_TRG guard_trg[PL_MAX] ;
Uint8 unk_0C2531EE[2] ;
Uint16 move_last[PL_MAX] ;
Uint8 com_log_ans ;
Uint8 com_log_on ;
Sint16 hold_cnt[PL_MAX][3] ;
Float mash_speed[PL_MAX] ;
Sint32 com_hold_easy[PL_MAX] ;
Uint8 unk_0C253214[4] ;

extern void hold_time_get( Sint32 move, Sint32 pl ) ;		/* plmove.c, which takes a Uint16 and a Uint8 */

#define GRIP_PL_NONE	0xFF		/* neither player has the other in a throw or a hold */
#define CMD_PLACE_END	( ( CMD_PLACE * )-1 )	/* cmd_place, the frame after the players' last step */

/* is the storyboard playing the moves, so that no player asks for any? */
#define CMD_STOP()		( conte_on || cmd_off )

#pragma inline( ryu_move_ck )

/* the moves that get up: by direction, by whether it lies on its face, and by view_side (getup_move_get) */
Sint16 getup_tbl[5][2][4] = {
	{ {  64,  65,  66,  67 }, {  68,  69,  70,  71 } },
	{ {  72,  73,  74,  75 }, {  76,  77,  78,  79 } },
	{ {  80,  81,  82,  83 }, {  84,  85,  86,  87 } },
	{ {  88,  89,  90,  91 }, {  92,  93,  94,  95 } },
	{ {  96,  97,  98,  99 }, { 100, 101, 102, 103 } },
} ;

/* each fighter's own moves, MOVE_NONE-ended; nothing reads this table */
Uint16 zack_list[] = { MOVE_NONE } ;
Uint16 tina_list[] = { 300, MOVE_NONE } ;
Uint16 jannlee_list[] = { MOVE_NONE } ;
Uint16 ein_list[] = { MOVE_NONE } ;
Uint16 hayabusa_list[] = { MOVE_NONE } ;
Uint16 kasumi_list[] = { MOVE_NONE } ;
Uint16 genfu_list[] = { MOVE_NONE } ;
Uint16 helena_list[] = { MOVE_NONE } ;
Uint16 leon_list[] = { MOVE_NONE } ;
Uint16 bass_list[] = { MOVE_NONE } ;
Uint16 raidou_list[] = { MOVE_NONE } ;
Uint16 leifang_list[] = { MOVE_NONE } ;
Uint16 ayane_list[] = { MOVE_NONE } ;
Uint16 bankotsu_list[] = { MOVE_NONE } ;

Uint16 *chr_move_list[FIGHTER_MAX] = {
	zack_list, tina_list, jannlee_list, ein_list, hayabusa_list, kasumi_list, genfu_list,
	helena_list, leon_list, bass_list, NULL, raidou_list, leifang_list, ayane_list,
	NULL, NULL, NULL, bankotsu_list,
} ;

/* the moves opp_move_ck looks for */
Uint16 jannlee_list2[] = { JANNLEE_FLY_KICK, MOVE_NONE } ;

Uint16 *chr_move_list2[FIGHTER_MAX] = { NULL, NULL, jannlee_list2 } ;

/* the moves Hayabusa makes the other way round: his stance on his hands, and what goes into it */
Uint16 ryu_turn_list[] = {
	HAYABUSA_STANCE_IN2, HAYABUSA_STANCE_IN3, HAYABUSA_STANCE, HAYABUSA_STANCE_IN_DOWN,
	HAYABUSA_STANCE_ATT, HAYABUSA_STANCE_ATT2,
	HAYABUSA_STANCE_IN, HAYABUSA_STANCE_IN + 1, HAYABUSA_STANCE_IN_END,
	HAYABUSA_STANCE_WALK, HAYABUSA_STANCE_WALK2, MOVE_NONE,
} ;

/* a player's switches as the command code's bits */
Uint16 pad_to_cmd( Uint16 pad )
{
	Uint16 cmd ;

	cmd = 0 ;
	if( pad & KEY_UP ) cmd = CMD_UP ;
	if( pad & KEY_DOWN ) cmd |= CMD_DOWN ;
	if( pad & KEY_LEFT ) cmd |= CMD_LEFT ;
	if( pad & KEY_RIGHT ) cmd |= CMD_RIGHT ;
	if( pad & KEY_B1 ) cmd |= CMD_B1 ;
	if( pad & KEY_B2 ) cmd |= CMD_B2 ;
	if( pad & KEY_B3 ) cmd |= CMD_B3 ;
	return cmd ;
}

/* the task: both players' commands, each frame */
void cmd_task( void )
{
	KEY_HIST *hist ;
	Sint32 dmy[1] ;			/* not used */
	Uint8 att, def ;
	Uint8 no ;
	Sint16 time ;
	Sint32 n ;
	Sint32 mode ;

	for( cmd_pl = 0 ; cmd_pl < PL_MAX ; cmd_pl ++ ) {
		cmd_queue_init() ;
		pl_info[cmd_pl].move_next = MOVE_NONE ;
		cmd_req_old[cmd_pl] = MOVE_NONE ;
		move_now[cmd_pl] = MOVE_NONE ;
		move_next_old[cmd_pl] = MOVE_NONE ;
		move_old[cmd_pl] = MOVE_NONE ;
		act_old[cmd_pl] = ACT_STAND ;
		cmd_act_old2[cmd_pl] = ACT_STAND ;
		cmd_act_old[cmd_pl] = ACT_STAND ;
		crouch_old[cmd_pl] = 0 ;
		act_last[cmd_pl] = ACT_STAND ;
		hold_disp_old[cmd_pl] = 0 ;
		com_work[cmd_pl].tag_follow = 0 ;
	}
	unk_0C252E14 = 0 ;
	while( 1 ) {
		task_sleep( 1 ) ;
		if( pl_new || pl_new_cmd ) {
			for( cmd_pl = 0 ; cmd_pl < PL_MAX ; cmd_pl ++ ) {
				if( ( pl_new_cmd | pl_new ) & ( cmd_pl + 1 ) ) {
					cmd_queue_init() ;
					if( ( conte_on | cmd_off ) == 0 ) com_init( cmd_pl ) ;
				}
			}
			pl_new_cmd = 0 ;
		}
		if( com_init_req != 0 ) {
			for( cmd_pl = 0 ; cmd_pl < PL_MAX ; cmd_pl ++ ) com_init( cmd_pl ) ;
			com_init_req = 0 ;
		}
		if( cmd_place == CMD_PLACE_END ) cmd_place = NULL ;
		else if( cmd_place != NULL ) {
			if( CMD_STOP() ) {
				cmd_place_set() ;
				com_run_cnt = 0 ;
				cmd_place = NULL ;
			}
		}
		if( com_work[0].script_on | com_work[1].script_on ) com_run_cnt ++ ;
		else if( com_run_cnt != 0 ) cmd_place = CMD_PLACE_END ;
		cmd_init_check() ;
		cmd_dir_set_all() ;

		/* the computer's strength, by the game and how far it has gone */
		mode = game_mode ;
		if( mode == MODE_ATTRACT ) {
			com_level = com_level_demo ;
			com_stage = 4 ;
		}
		else if( mode == MODE_TAG ) {
			com_level_row = stage_cnt + 2 ;
			com_level = com_level_tbl[difficult] + com_level_row ;
			com_stage = stage_cnt ;
		}
		else if( mode == MODE_SURVIVAL ) {
			com_level_row = n = stage_cnt % 10 ;
			com_level = com_level_tbl[difficult] + com_level_row ;
			com_stage = n ;
		}
		else {
			if( mode == MODE_STORY && stage_cnt > 4 ) {
				com_level_row = stage_cnt + 5 ;
				com_level = com_level_tbl[difficult] + com_level_row ;
			}
			else {
				com_level_row = stage_cnt ;
				com_level = com_level_tbl[difficult] + com_level_row ;
			}
			com_stage = stage_cnt ;
		}

		for( cmd_pl = 0 ; cmd_pl < PL_MAX ; cmd_pl ++ ) {
			if( ( pl_info[cmd_pl].act == ACT_THROW || pl_info[cmd_pl].act == ACT_HOLD_HIT ) && pl_info[cmd_pl].move_next != MOVE_NONE ) throw_next_ok[cmd_pl ^ 1] = 0 ;
			if( move_stat_old[cmd_pl] == MV_CANCEL && pl_info[cmd_pl].move_stat == MV_PLAY && pl_info[cmd_pl].move == move_old[cmd_pl] ) {
				Uint8 act ;

				act = pl_info[cmd_pl].act ;
				if( act == ACT_THROW || act == ACT_HOLD_HIT ) {
					throw_next_ok[0] = 0 ;
					throw_next_ok[1] = 0 ;
				}
				att_next_ok[cmd_pl] = 0 ;
			}
			if( throw_next_lock[cmd_pl] != 0 ) throw_next_lock[cmd_pl] -- ;
		}

		for( cmd_pl = 0 ; cmd_pl < PL_MAX ; cmd_pl ++ ) {
			/* the pad, and a new entry in the history when it changes */
			hist = &key_hist[cmd_pl] ;
			cmd_on[cmd_pl] = pad_to_cmd( key[cmd_pl].on ) & 0xFF ;
			cmd_old[cmd_pl] = pad_to_cmd( key[cmd_pl].old ) & 0xFF ;
			cmd_trg[cmd_pl] = pad_to_cmd( key[cmd_pl].trg ) & 0xFF ;
			if( cmd_on[cmd_pl] != hist->rec[hist->no].on ) {
				Uint8 next ;

				hist->no = ( hist->no + 1 ) & ( KEY_HIST_MAX - 1 ) ;
				hist->rec[hist->no].on = cmd_on[cmd_pl] ;
				hist->rec[hist->no].trg = cmd_trg[cmd_pl] ;
				if( ( cmd_on[cmd_pl] & CMD_LEVER ) != ( cmd_old[cmd_pl] & CMD_LEVER ) ) hist->rec[hist->no].trg |= cmd_on[cmd_pl] & CMD_LEVER ;
				hist->rec[hist->no].frames = 0 ;
				next = ( hist->no + 1 ) & ( KEY_HIST_MAX - 1 ) ;
				hist->rec[next].on = 0 ;
				hist->rec[next].trg = 0 ;
				hist->rec[next].frames = CMD_TIME_MAX ;
			}
			if( hist->rec[hist->no].frames < CMD_TIME_MAX ) hist->rec[hist->no].frames ++ ;

			/* a new move */
			if( act_old[cmd_pl] != pl_info[cmd_pl].act ) act_last[cmd_pl] = act_old[cmd_pl] ;
			if( move_old[cmd_pl] != pl_info[cmd_pl].move || ( pl_info[cmd_pl].act == ACT_HIT && pl_info[cmd_pl].hit == 1 ) ) {
				move_last[cmd_pl] = move_old[cmd_pl] ;
				move_now[cmd_pl] = pl_info[cmd_pl].move ;
				pl_info[cmd_pl].unk_59 = 0 ;
				if( pl_info[cmd_pl].act == ACT_OTHER || pl_info[cmd_pl].act == ACT_DOWN_ATT || ( ( pl_info[cmd_pl].act == ACT_ATT || pl_info[cmd_pl].act == ACT_AIR_ATT ) && !( act_old[cmd_pl] == ACT_ATT || act_old[cmd_pl] == ACT_AIR_ATT ) ) ) {
					att_next_ok[cmd_pl] = 1 ;
					att_view_ang[cmd_pl] = view_ang ;
				}
				move_time_old[cmd_pl] = move_time[cmd_pl] ;
				move_time[cmd_pl] = 0 ;
				if( cmd_pl == 0 ) {
					Uint8 act ;

					no = GRIP_PL_NONE ;
					act = pl_info[0].act ;
					if( act == ACT_THROW || act == ACT_HOLD_HIT ) no = 0 ;
					else if( act == ACT_THROWN || act == ACT_HELD ) no = 1 ;
					if( no != GRIP_PL_NONE ) {
						if( pl_info[no].move_from == 0 ) hold_time_get( pl_info[no].move, no ) ;
						else hold_time_get( pl_info[no].move, no ^ 1 ) ;
						if( time_active == 0 ) {
							throw_next_ok[0] = 0 ;
							throw_next_ok[1] = 0 ;
							time = 10000 ;		/* never */
						}
						else if( time_active == 1 ) {
							if( pl_info[no].move == MOVE_THROW_PLAIN ) {
								throw_next_ok[no] = 0 ;
								throw_next_ok[no ^ 1] = 1 ;
							}
							else {
								throw_next_ok[no] = 1 ;
								throw_next_ok[no ^ 1] = 0 ;
							}
							time = 15 ;
						}
						else {
							throw_next_ok[0] = 1 ;
							throw_next_ok[1] = 1 ;
							time = time_start - 10 ;
							if( time < 0 ) time = 0 ;
						}
						throw_next_lock[0] = time ;
						throw_next_lock[1] = time ;
						throw_next_from[0] = time ;
						throw_next_from[1] = time ;
						throw_next_len = time_active ;
						throw_next_to = time_start + time_active ;
					}
				}
			}

			/* the three parts of an attack, counted down: until it hits, while it does, and after */
			if( pl_info[cmd_pl].act == ACT_ATT || pl_info[cmd_pl].act == ACT_AIR_ATT || pl_info[cmd_pl].act == ACT_THROW_TRY ) {
				if( pl_info[cmd_pl].move != move_old[cmd_pl] ) {
					move_time_get( pl_info[cmd_pl].move, cmd_pl ) ;
					att_start[cmd_pl] = time_start ;
					att_active[cmd_pl] = time_active ;
					att_recover[cmd_pl] = time_recover ;
					att_left[cmd_pl] = att_start[cmd_pl] ;
				}
				if( pl_info[cmd_pl].part != part_old[cmd_pl] ) {
					switch( pl_info[cmd_pl].part ) {
					case PT_START :
						att_left[cmd_pl] = att_start[cmd_pl] ;
						break ;
					case PT_HIT :
						att_left[cmd_pl] = att_active[cmd_pl] ;
						break ;
					case PT_END :
						att_left[cmd_pl] = att_recover[cmd_pl] ;
						break ;
					}
				}
				if( game_hold == 0 ) att_left[cmd_pl] -- ;
			}

			/* the counts of frames */
			cmd_info = &pl_info[cmd_pl] ;
			if( ( cmd_info->act == ACT_THROW || cmd_info->act == ACT_HOLD_HIT ) && cmd_info->move_stat == MV_CANCEL ) {
				if( move_stat_old[cmd_pl] == MV_PLAY ) cancel_cnt = 0 ;
				cancel_cnt ++ ;
			}
			if( crouch_old[cmd_pl] != pl_info[cmd_pl].crouch ) {
				crouch_time[cmd_pl] = 0 ;
				if( down_held[cmd_pl] != 0 ) crouch_time[cmd_pl] = move_time_old[cmd_pl] ;
			}
			else if( crouch_time[cmd_pl] < CMD_TIME_MAX ) crouch_time[cmd_pl] ++ ;
			down_held[cmd_pl] = 0 ;
			if( cmd_req_time[cmd_pl] < CMD_TIME_MAX ) cmd_req_time[cmd_pl] ++ ;
			if( game_hold == 0 ) {
				if( move_time[cmd_pl] < CMD_TIME_MAX ) move_time[cmd_pl] ++ ;
			}
		}

		/* each player's code: a move asked for in cmd_move */
		for( cmd_pl = 0 ; cmd_pl < PL_MAX ; cmd_pl ++ ) {
			cmd_info = &pl_info[cmd_pl] ;
			cmd_opp = cmd_pl ^ 1 ;
			cmd_opp_info = &pl_info[cmd_opp] ;
			cmd_hist = &key_hist[cmd_pl] ;
			cmd_move = MOVE_NONE ;
			throw_next_miss[cmd_pl] = 0 ;
			if( CMD_STOP() ) cmd_place_main() ;
			else if( fight_stat == FS_PLAY || fight_stat == FS_START || ( fight_stat == FS_END && win_pl == cmd_pl ) ) {
				if( cmd_info->entry == 1 ) cmd_main() ;
				else if( fight_stat != FS_START ) com_main() ;
				else {
					if( !CMD_STOP() ) {
						n = ( Sint32 )slot_get( cmd_pl, MD_COM ) ;	/* a pointer here loses the match */
						if( com_work[cmd_pl].list != ( ( COM_DATA * )n )->list ) com_init( cmd_pl ) ;
					}
					com_ready() ;
				}
			}
			if( ( cmd_info->act == ACT_ATT || cmd_info->act == ACT_AIR_ATT ) && ( Uint16 )( att_view_ang[cmd_pl] - ( Sint16 )view_ang + DEG( 135 ) ) > DEG( 270 ) ) {
				if( cmd_info->entry == 1 ) cmd_queue_init() ;
				else {
					/* the computer has no queue */
				}
				cmd_info->move_next = MOVE_NONE ;
				cmd_move = MOVE_NONE ;
			}
			cmd_req[cmd_pl] = cmd_move ;
		}

		/* one of the two asked too soon, or for no move there is: the other can ask at once */
		if( pl_info[0].act == ACT_THROW || pl_info[0].act == ACT_HOLD_HIT ) {
			att = 0 ;
			def = 1 ;
		}
		else if( pl_info[1].act == ACT_THROW || pl_info[1].act == ACT_HOLD_HIT ) {
			att = 1 ;
			def = 0 ;
		}
		if( throw_next_miss[0] != throw_next_miss[1] ) {
			if( throw_next_miss[att] == 1 ) {
				if( move_time[def] > throw_next_from[def] ) throw_next_lock[def] = 0 ;
			}
			else {
				if( move_time[att] > throw_next_from[att] ) throw_next_lock[att] = 0 ;
				pl_info[def].move_next = MOVE_NONE ;
			}
		}
		hold_disp() ;

		for( cmd_pl = 0 ; cmd_pl < PL_MAX ; cmd_pl ++ ) {
			if( pl_info[cmd_pl].act == ACT_THROWN && pl_info[cmd_pl].move == MOVE_THROWN_PLAIN && pl_info[cmd_pl].move_next == MOVE_NONE && cmd_req_time[cmd_pl] == 1 && move_act( cmd_req_old[cmd_pl], cmd_pl ) == ACT_THROW ) {
				cmd_req[cmd_pl] = MOVE_THROW_BREAK ;
				pl_info[cmd_pl].move_next = cmd_req[cmd_pl] ;
			}
		}

		/* this frame kept for the next */
		for( cmd_pl = 0 ; cmd_pl < PL_MAX ; cmd_pl ++ ) {
			cmd_info = &pl_info[cmd_pl] ;
			if( cmd_req[cmd_pl] != MOVE_NONE ) {
				cmd_req_old[cmd_pl] = cmd_req[cmd_pl] ;
				cmd_req_time[cmd_pl] = 0 ;
			}
			act_old[cmd_pl] = cmd_info->act ;
			part_old[cmd_pl] = cmd_info->part ;
			move_old[cmd_pl] = cmd_info->move ;
			move_next_old[cmd_pl] = cmd_info->move_next ;
			life_old[cmd_pl] = cmd_info->life ;
			free_old[cmd_pl] = cmd_info->free ;
			move_stat_old[cmd_pl] = cmd_info->move_stat ;
			crouch_old[cmd_pl] = cmd_info->crouch ;
			fall_old[cmd_pl] = cmd_info->fall ;
			cmd_act_old2[cmd_pl] = cmd_act_old[cmd_pl] ;
			cmd_act_old[cmd_pl] = cmd_act[cmd_pl] ;
		}
		match_ready_old = match_ready ;
		cmd_stat_old = fight_stat ;
	}
}

/* a fight's start: the work cleared, at once or some frames later */
void cmd_init_check( void )
{
	Uint32 i ;
	Sint16 *p ;

	if( match_ready != match_ready_old && match_ready == 1 ) {
		cmd_init_wait = 0 ;
		if( stage_cnt <= 1 && game_mode == MODE_STORY && difficult < 2 ) {
			com_hold_easy[0] = 1 ;
			com_hold_easy[1] = 1 ;
		}
		else {
			com_hold_easy[0] = 0 ;
			com_hold_easy[1] = 0 ;
		}
	}
	if( cmd_init_wait >= 0 ) {
		cmd_init_wait -- ;
		if( cmd_init_wait < 0 ) {
			for( cmd_pl = 0 ; cmd_pl < PL_MAX ; cmd_pl ++ ) ;		/* nothing left in it */
			unk_0C253106 = 0x200 ;
		}
	}
	if( fight_stat == FS_START && fight_stat != cmd_stat_old ) {
		com_init_wait = 0 ;
		p = hold_cnt[0] ;
		for( i = 6 ; i ; i -- ) *p ++ = 0 ;
		free_way_now[0] = -1 ;
		free_way_now[1] = -1 ;
		free_way[0] = 0 ;
		free_way[1] = 0 ;
		down_held[0] = 0 ;
		down_held[1] = 0 ;
	}
	if( com_init_wait >= 0 ) {
		com_init_wait -- ;
		if( com_init_wait < 0 ) {
			for( cmd_pl = 0 ; cmd_pl < PL_MAX ; cmd_pl ++ ) {
				cmd_queue_init() ;
				pl_info[cmd_pl].move_next = MOVE_NONE ;
				com_init( cmd_pl ) ;
				com_work[cmd_pl].tag_follow = 0 ;
			}
			key_hist_init() ;
		}
	}
}

/* how each player stands to the view and to the other */
void cmd_dir_set_all( void )
{
	cmd_dir_set( 0, pl_info[0].ang, pl_info[0].dir ) ;
	cmd_dir_set( 1, pl_info[1].ang + DEG( 180 ), pl_info[1].dir + DEG( 180 ) ) ;
}

void cmd_dir_set( Uint8 pl, Sint32 ang, Sint32 dir )
{
	Sint32 d ;

	view_ang_set() ;
	d = dir - view_ang ;
	if( ryu_move_ck( pl ) ) d += DEG( 180 ) ;
	if( pl_info[pl].act != ACT_THROW && pl_info[pl].act != ACT_HOLD_HIT ) {
		if( pl_info[pl].move >= MOVE_TURNED_B2_HIGH && pl_info[pl].move <= MOVE_TURNED_B3_LOW ) cmd_mirror[pl] = cam_side_now ^ pl ;
		else if( pl_back_ck( pl ) == 0 ) cmd_mirror[pl] = cam_side_now ^ pl ;
		else cmd_mirror[pl] = cam_side_now ^ pl ^ 1 ;
		if( camera_time( camera_no() ) < 15 ) cmd_mirror[pl] ^= 1 ;
	}
	if( pl_back_ck( pl ) == 1 ) cmd_back[pl] = 1 ;
	else cmd_back[pl] = 0 ;
	if( ( ( d + DEG( 45 ) ) & 0xFFFF ) < DEG( 90 ) ) cmd_lane[pl] = 0 ;
	else if( ( ( d + DEG( 225 ) ) & 0xFFFF ) < DEG( 90 ) ) cmd_lane[pl] = 1 ;
	else cmd_lane[pl] = CMD_LANE_ACROSS ;
}

/* the frames until cmd_pl can move again, by what it was doing */
void cmd_wait_set( void )
{
	Uint16 *p ;
	Uint16 move ;

	switch( act_old[cmd_pl] ) {
	case ACT_HIT :
		cmd_wait[cmd_pl] = cmd_info->combo_damage - 14 ;
		if( cmd_wait[cmd_pl] < 1 ) cmd_wait[cmd_pl] = 1 ;
		if( wall_hit[cmd_pl] == 1 ) cmd_wait[cmd_pl] += 60 ;
		break ;

	case ACT_THROWN :
	case ACT_HELD :
		cmd_wait[cmd_pl] = cmd_info->combo_damage ;
		for( p = slot_get( cmd_opp, MD_GRIP_WAIT ) ; *p != MOVE_NONE ; p += 2 ) {
			if( *p == move_old[cmd_pl] ) {
				cmd_wait[cmd_pl] += p[1] ;
				break ;
			}
		}
		break ;

	case ACT_DOWN_HIT :
		cmd_wait[cmd_pl] = 0 ;
		for( p = slot_get( cmd_opp, MD_DOWN_HIT_WAIT ) ; *p != MOVE_NONE ; p += 2 ) {
			if( *p == opp_move_last[cmd_pl] ) {
				cmd_wait[cmd_pl] = p[1] ;
				break ;
			}
		}
		break ;

	default :
		p = slot_get( cmd_pl, MD_DOWN_WAIT ) ;
		move = move_old[cmd_pl] ;
		cmd_wait[cmd_pl] = 0 ;
		for( ; *p != MOVE_NONE ; p += 2 ) {
			if( *p == move ) {
				cmd_wait[cmd_pl] = p[1] ;
				break ;
			}
		}
		break ;
	}
	if( cmd_wait[cmd_pl] > 0 ) down_step[cmd_pl] = DOWN_STEP_WAIT ;
	else {
		down_step[cmd_pl] = DOWN_STEP_GETUP ;
		down_cnt[cmd_pl] = 20 ;
	}
}

/* a script's test (com.c), always passed */
Uint8 cmd_ok( Sint16 no )
{
	return 1 ;
}

/* the guard for the other player's attack: middle standing, low crouching, high as it stands */
void cmd_guard_set( void )
{
	switch( cmd_opp_info->att_height ) {
	case ATT_HIGH :
		if( cmd_info->crouch == 0 ) cmd_info->guard = GUARD_STAND ;
		else cmd_info->guard = GUARD_CROUCH ;
		break ;
	case ATT_MID :
		cmd_info->guard = GUARD_STAND ;
		break ;
	case ATT_LOW :
		cmd_info->guard = GUARD_CROUCH ;
		break ;
	}
}

/* is it one of getup_tbl's: is it getting up? */
Uint8 move_getup_ck( Uint16 move )
{
	if( move >= MOVE_GETUP_TOP && move <= MOVE_GETUP_END ) return 1 ;
	return 0 ;
}

/* an attack while getting up? */
Uint8 move_getup_att_ck( Uint16 move )
{
	if( move >= MOVE_GETUP_ATT && move <= MOVE_GETUP_ATT_LOW ) return 1 ;
	return 0 ;
}

/* a try at a hold? */
Uint8 move_hold_ck( Uint16 move )
{
	if( move >= MOVE_HOLD_TOP && move <= MOVE_HOLD_TURNED2 ) return 1 ;
	return 0 ;
}

/* is a reaction one of those from 0x3E up to the first stun? 0x3E is the first that ends on the face (not used) */
Sint32 move_3e_ck( Uint8 move )
{
	if( move >= 0x3E && move <= MOVE_STUN - 1 ) return 1 ;
	return 0 ;
}

/* the other player attacks, and a hold of an even column takes it (HOLD_ALL_0); nothing calls these two */
Sint32 opp_att_even_ck( void )
{
	if( ( cmd_opp_info->act == ACT_ATT || cmd_opp_info->act == ACT_AIR_ATT ) && ( cmd_opp_info->hold_no == HOLD_HIGH || cmd_opp_info->hold_no == HOLD_MID || cmd_opp_info->hold_no == HOLD_LOW ) ) return 1 ;
	return 0 ;
}

/* the same of an odd one (HOLD_ALL_1) */
Sint32 opp_att_odd_ck( void )
{
	if( ( cmd_opp_info->act == ACT_ATT || cmd_opp_info->act == ACT_AIR_ATT ) && ( cmd_opp_info->hold_no == HOLD_HIGH2 || cmd_opp_info->hold_no == HOLD_MID2 || cmd_opp_info->hold_no == HOLD_LOW2 ) ) return 1 ;
	return 0 ;
}

/* can the player start a move? */
Uint8 act_free_ck( void )
{
	if( cmd_info->act == ACT_STAND || ( cmd_info->act == ACT_GUARD && cmd_info->free == 1 ) || ( cmd_info->act == ACT_HIT && cmd_info->free == 1 ) ) return 1 ;
	return 0 ;
}

/* the same, or stunned for more than seven frames? */
Uint8 act_free_ck2( void )
{
	if( cmd_info->act == ACT_STAND || ( cmd_info->act == ACT_GUARD && cmd_info->free == 1 ) || ( cmd_info->act == ACT_HIT && cmd_info->free == 1 ) || ( cmd_info->act == ACT_STUN && move_time[cmd_pl] > 7 ) ) return 1 ;
	return 0 ;
}

/* Hayabusa in a move he makes the other way round */
Uint8 ryu_move_ck( Uint8 pl )
{
	PL_INFO *p ;

	p = &pl_info[pl] ;
	if( p->chr == HAYABUSA && move_list_ck( p->move, ryu_turn_list ) && p->head_down == 1 ) return 1 ;
	return 0 ;
}

/* is the place dist away at ang from the player against a wall? */
Uint8 wall_ck( Uint8 pl, Float dist, Sint32 ang )
{
	Float x, z ;
	Sint32 dmy[1] ;			/* where the way and the distance both go, not wanted here */
	Sint32 n ;

	x = pl_info[pl].x + fsca_cos( ang ) * dist ;
	z = pl_info[pl].z - fsca_sin( ang ) * dist ;
	n = stage_hit( dmy, ( Float * )dmy, x, z ) ;
	return n > HIT_WALL - 1 ;
}

/* is a place outside the stage? */
Sint32 stage_out_ck( Float x, Float z )
{
	if( x < -( stg_out_w * 0.5F ) || x > stg_out_w * 0.5F || z < -( stg_out_d * 0.5F ) || z > stg_out_d * 0.5F ) return 1 ;
	return 0 ;
}

/* a random number below n */
Uint16 cmd_rand( Uint16 n )
{
	if( n == 0 ) return 0 ;
	return nlRand() % n ;
}

/* the step to a side out of MOVE_HIT_SIDE and MOVE_HIT_SIDE2: no is GETUP_DOWN or GETUP_UP */
Sint32 hit_side_move_get( Uint8 pl, Uint8 no )
{
	if( cmd_info->move == MOVE_HIT_SIDE2 ) {
		if( no == GETUP_UP ) return MOVE_SIDE_STEP + 3 ;
		else return MOVE_SIDE_STEP + 2 ;
	}
	else {
		if( no == GETUP_UP ) return MOVE_SIDE_STEP + 1 ;
		else return MOVE_SIDE_STEP ;
	}
}

/* the player's move to get up in direction no, seen from the screen's side */
Sint32 getup_move_get( Uint8 pl, Uint8 no )
{
	Uint8 foot ;
	PL_INFO *p ;

	p = &pl_info[pl] ;
	foot = p->view_side ;
	pl ^= cam_side_now ;
	if( CMD_STOP() ) pl = 0 ;
	if( ( p->foot ^ pl ) == 1 ) {
		if( no == GETUP_UP ) no = GETUP_DOWN ;
		else if( no == GETUP_DOWN ) no = GETUP_UP ;
	}
	if( foot == DIR_LEFT || foot == DIR_RIGHT ) {
		if( p->foot == 1 ) foot ^= 1 ;
	}
	return getup_tbl[no][p->face_down][foot] ;
}

/* and the direction of one */
Uint8 getup_dir_get( Uint16 move )
{
	Uint8 no ;

	if( move >= MOVE_GETUP_PLACE && move <= MOVE_GETUP_FRONT - 1 ) no = GETUP_PLACE ;
	else if( move >= MOVE_GETUP_FRONT && move <= MOVE_GETUP_BACK - 1 ) no = GETUP_FRONT ;
	else if( move >= MOVE_GETUP_BACK && move <= MOVE_GETUP_DOWN - 1 ) no = GETUP_BACK ;
	else if( move >= MOVE_GETUP_DOWN && move <= MOVE_GETUP_UP - 1 ) no = GETUP_DOWN ;
	else if( move >= MOVE_GETUP_UP && move <= MOVE_GETUP_END ) no = GETUP_UP ;
	else no = GETUP_NONE ;
	return no ;
}

/* was the other player in a move of chr_move_list2's when one of the two last hit? */
Uint8 opp_move_ck( Uint8 pl )
{
	Uint16 *list ;
	Uint16 move ;
	Uint8 find ;

	pl ^= 1 ;
	find = 0 ;
	list = chr_move_list2[pl_info[pl].chr] ;
	if( list ) {
		move = pl_info[pl].hit_move ;
		while( *list != MOVE_NONE ) {
			if( *list == move ) {
				find = 1 ;
				break ;
			}
			list ++ ;
		}
	}
	return find ;
}

/* is the move in a MOVE_NONE-ended list? */
Uint8 move_list_ck( Uint16 move, Uint16 *list )
{
	Uint8 find ;

	find = 0 ;
	if( list ) {
		while( *list != MOVE_NONE ) {
			if( *list == move ) {
				find = 1 ;
				break ;
			}
			list ++ ;
		}
	}
	return find ;
}

/* nothing calls it */
Sint32 cmd_same( Sint32 a )
{
	return a ;
}

/* the display told when the one who throws or holds can ask for its next move, and when that ends */
void hold_disp( void )
{
	Uint8 act0, act1 ;
	Uint8 pl ;
	Sint32 kind ;
	Sint32 on[PL_MAX] ;
	Sint32 i ;

	act0 = pl_info[0].act ;
	act1 = pl_info[1].act ;
	pl = GRIP_PL_NONE ;
	if( act0 == ACT_THROW ) {
		pl = 0 ;
		kind = GRIP_THROW ;
	}
	else if( act0 == ACT_HOLD_HIT ) {
		pl = 0 ;
		kind = GRIP_HOLD ;
	}
	else if( act1 == ACT_THROW ) {
		pl = 1 ;
		kind = GRIP_THROW ;
	}
	else if( act1 == ACT_HOLD_HIT ) {
		pl = 1 ;
		kind = GRIP_HOLD ;
	}
	on[0] = 0 ;
	on[1] = 0 ;
	if( pl != GRIP_PL_NONE && pl_info[0].move_next == MOVE_NONE && pl_info[1].move_next == MOVE_NONE ) {
		switch( pl_info[pl].move ) {
		case MOVE_THROW_PLAIN :
			break ;
		default :
			if( throw_next_ok[pl] == 1 && move_time[pl] >= throw_next_from[pl] - 1 && move_time[pl] <= throw_next_to ) on[pl] = 1 ;
			break ;
		}
	}
	for( i = 0 ; i < PL_MAX ; i ++ ) {
		if( on[i] != hold_disp_old[i] ) {
			if( on[i] == 1 ) hud_hold_set( i, kind, 1 ) ;
			else hud_hold_set( i, kind, 2 ) ;
		}
		hold_disp_old[i] = on[i] ;
	}
}

/* no more placing */
void cmd_place_end( void )
{
	com_work[0].script_on = 0 ;
	com_work[1].script_on = 0 ;
	cmd_place = NULL ;
}

/* a placed player's frame: the next move of its script */
void cmd_place_main( void )
{
	com_wk = &com_work[cmd_pl] ;
	com_log_on = 0 ;
	com_list_done = 0 ;
	cmd_move = MOVE_NONE ;
	cmd_info->guard = 0 ;
	if( com_wk->script_on == 1 ) {
		com_script() ;
		if( cmd_move != MOVE_NONE ) {
			cmd_info->move_next = cmd_move ;
			if( cmd_move == MOVE_TAG_IN ) tag_change_ck( cmd_pl, cmd_back[cmd_pl] ) ;
			if( cmd_move == MOVE_BACK ) cmd_info->guard = GUARD_STAND ;
			else if( cmd_move == MOVE_CROUCH_BACK ) cmd_info->guard = GUARD_CROUCH ;
		}
	}
}

/* the players put where cmd_place says */
void cmd_place_set( void )
{
	CMD_PLACE *place ;
	Sint32 i ;
	Float dist ;
	Uint16 ang ;
	COM_WORK *com ;
	PL_INFO *p ;

	place = cmd_place ;
	for( i = 0 ; i < PL_MAX ; i ++ ) {
		com = &com_work[i] ;
		p = &pl_info[i] ;
		com->script_on = 1 ;
		com->script_cnt = 0 ;
		com->script = place->pl[i].script ;
		com->script_ret = NULL ;
		dist = place->dist * 0.5F ;
		if( dist != 0.0F ) {
			if( i == 0 ) ang = place->ang ;
			else ang = place->ang + 32768.0F ;
			p->foot = place->pl[i].foot ;
			p->x = place->x - dist * fsca_cos( ang ) ;
			p->z = place->z + dist * fsca_sin( ang ) ;
			p->y = floor_y( p->x, p->z ) ;
			p->ang = ( ang + place->pl[i].ang ) & 0xFFFF ;
			p->dir = p->ang ;
		}
	}
	cmd_dir_set_all() ;
	if( pl_new == 0 ) {
		for( cmd_pl = 0 ; cmd_pl < PL_MAX ; cmd_pl ++ ) {
			cmd_queue_init() ;
			pl_info[cmd_pl].move_next = MOVE_NONE ;
			pl_info[cmd_pl].move_stat = MV_END ;
			pl_pos_init( cmd_pl ) ;
		}
	}
}

/* a fallen player asks to roll: the lever down in the last frames, or the computer's choice. Tecmo's slip: that part goes
   by cmd_pl, not pl, and pl_task calls it, when cmd_pl is PL_MAX: com_work[PL_MAX].roll is guard_trg[1].guard, and opp is
   past pl_info */
Sint32 cmd_down_ck( Sint32 pl )
{
	KEY_HIST *hist ;
	PL_INFO *p, *opp ;
	Sint32 no ;
	Sint32 time ;

	p = &pl_info[pl] ;
	if( p->life && p->move_next == MOVE_NONE ) {
		if( p->entry != 0 && !CMD_STOP() ) {
			hist = &key_hist[pl] ;
			for( time = 0, no = hist->no ; time < 15 ; ) {
				if( hist->rec[no].on & CMD_DOWN ) {
					return down_held[pl] = 1 ;
				}
				time += hist->rec[no].frames ;
				if( -- no < 0 ) no = KEY_HIST_MAX - 1 ;
			}
		}
		else {
			opp = &pl_info[cmd_pl ^ 1] ;
			if( com_work[cmd_pl].roll ) {
				com_work[cmd_pl].roll = 0 ;
				return 1 ;
			}
			if( com_level_no > 5 && opp->act == ACT_THROW_TRY ) {
				if( opp->att_height != ATT_LOW && !CMD_STOP() ) return 1 ;
			}
			else {
				if( ( nlRand() & 1 ) && !CMD_STOP() ) return 1 ;
			}
		}
	}
	return 0 ;
}

/* a player holding the first button in the fight */
Sint32 cmd_b1_ck( Sint32 pl )
{
	KEY_HIST *hist ;
	Sint32 no ;

	if( pl_info[pl].life && fight_stat == FS_PLAY && conte_on == 0 && cmd_off == 0 && pl_info[pl].entry != 0 ) {
		hist = &key_hist[pl] ;
		no = hist->no ;
		if( hist->rec[no].on & CMD_B1 ) return 1 ;
	}
	return 0 ;
}
