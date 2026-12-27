/* A person's commands: each move's command read backwards against the history of the lever and
   buttons, the moves found kept waiting until the fighter can make them, and the way it guards,
   holds and steps aside. */
#include "types.h"
#include "angle.h"
#include "chr_id.h"
#include "key.h"
#include "player.h"
#include "movedata.h"
#include "posemove.h"
#include "gamenow.h"
#include "command.h"
#include "cmdmain.h"
#include "com.h"
#include "plcall.h"
#include "ground.h"
#include "reacttbl.h"
#include "plmain.h"
#include "plsway.h"
#include "fight.h"
#include "camera.h"
#include "motion.h"
#include "plwork.h"
#include "team.h"

/* plmove.c's: the types wanted here for some of its others keep plmove.h out */
extern Uint8 move_act( Uint16 move, Sint32 pl ) ;

extern Sint32 pl_side( Sint32 pl ) ;		/* plmove.c, whose own result is a Uint8 */

#define HIST_NEXT( n )	( ( ( n ) - 1 ) & ( KEY_HIST_MAX - 1 ) )
#define CMD_BUTTON		0x0F

/* left and right change places */
#define LEVER_TURN( a )	( ( ( a & CMD_LEFT ) >> 1 ) | ( ( a & CMD_RIGHT ) << 1 ) | ( a & 0x3F ) )

/* is it a move of the free way, the walk round the other player? */
#define MOVE_IS_FREE_WAY( m )	( ( m ) >= MOVE_FREE_WAY && ( m ) <= MOVE_FREE_WAY_END )

/* the moves that can be made before the round has begun */
Uint16 free_move_list[] = {
	MOVE_STAND, MOVE_CROUCH, MOVE_FRONT, MOVE_BACK, MOVE_DASH_FRONT, MOVE_DASH_BACK, MOVE_CROUCH_FRONT,
	MOVE_CROUCH_BACK, MOVE_CROUCH_DASH_FRONT, MOVE_TURNED_BACK, MOVE_TURNED_CROUCH_BACK, MOVE_JUMP_FRONT,
	MOVE_JUMP, MOVE_JUMP_BACK, MOVE_TURNED_JUMP, MOVE_GUARD, MOVE_GUARD_LOW, MOVE_BACK_GUARD,
	MOVE_BACK_GUARD_LOW, MOVE_TURNED_DASH_FRONT, MOVE_TURNED_CROUCH_DASH_FRONT,
	MOVE_ROUND + ROUND_FRONT, MOVE_ROUND + ROUND_BACK, MOVE_ROUND + ROUND_UP, MOVE_ROUND + ROUND_DOWN,
	MOVE_ROUND + ROUND_FRONT_DOWN, MOVE_ROUND + ROUND_FRONT_UP, MOVE_ROUND + ROUND_BACK_DOWN, MOVE_ROUND + ROUND_BACK_UP,
	MOVE_FREE_WAY + ROUND_FRONT, MOVE_FREE_WAY + ROUND_BACK, MOVE_FREE_WAY + ROUND_UP, MOVE_FREE_WAY + ROUND_DOWN,
	MOVE_FREE_WAY + ROUND_FRONT_DOWN, MOVE_FREE_WAY + ROUND_FRONT_UP, MOVE_FREE_WAY + ROUND_BACK_DOWN, MOVE_FREE_WAY + ROUND_BACK_UP,
	MOVE_ROUND_STOP + ROUND_FRONT, MOVE_ROUND_STOP + ROUND_BACK, MOVE_ROUND_STOP + ROUND_UP, MOVE_ROUND_STOP + ROUND_DOWN,
	MOVE_ROUND_STOP + ROUND_FRONT_DOWN, MOVE_ROUND_STOP + ROUND_FRONT_UP, MOVE_ROUND_STOP + ROUND_BACK_DOWN, MOVE_ROUND_STOP + ROUND_BACK_UP,
	0x2D, 0x2E, MOVE_ROUND_LAST, MOVE_NONE
} ;

/* each character's own moves for before the round */
static Uint16 zack_free_move[] = { ZACK_FREE, ZACK_FREE2, MOVE_NONE } ;
static Uint16 tina_free_move[] = { TINA_FREE, TINA_FREE2, MOVE_NONE } ;
static Uint16 jannlee_free_move[] = { JANNLEE_FREE, MOVE_NONE } ;
static Uint16 ein_free_move[] = { EIN_FREE, EIN_FREE2, MOVE_NONE } ;
static Uint16 hayabusa_free_move[] = {
	HAYABUSA_FREE, HAYABUSA_FREE2, HAYABUSA_FREE3,
	HAYABUSA_STANCE_IN_DOWN, HAYABUSA_STANCE_END, HAYABUSA_STANCE_SPRING,
	HAYABUSA_STANCE, HAYABUSA_STANCE_IN, HAYABUSA_STANCE_IN + 1, HAYABUSA_STANCE_IN_END,
	HAYABUSA_STANCE_WALK, HAYABUSA_STANCE_WALK2, MOVE_NONE
} ;
static Uint16 kasumi_free_move[] = { KASUMI_FREE, MOVE_NONE } ;
static Uint16 genfu_free_move[] = { GENFU_FREE, GENFU_TAKE_OFF, MOVE_NONE } ;
static Uint16 helena_free_move[] = {
	HELENA_FREE, HELENA_FREE2, HELENA_STANCE, HELENA_FREE3, HELENA_FREE4, HELENA_STANCE_WALK, HELENA_STANCE_WALK2,
	HELENA_STANCE_END, HELENA_STANCE_TURNED, HELENA_WALK_IN,
	HELENA_STANCE_WALK_IN, HELENA_STANCE_WALK2_IN, HELENA_EVADE_IN, MOVE_NONE
} ;
static Uint16 leon_free_move[] = { LEON_FREE, LEON_FREE2, MOVE_NONE } ;
static Uint16 bass_free_move[] = { BASS_APPEAL, BASS_FREE, MOVE_NONE } ;
static Uint16 raidou_free_move[] = { RAIDOU_FREE, MOVE_NONE } ;
static Uint16 leifang_free_move[] = { LEIFANG_FREE, LEIFANG_FREE2, LEIFANG_FREE3, LEIFANG_FREE4, MOVE_NONE } ;
static Uint16 ayane_free_move[] = {
	AYANE_FREE, AYANE_FREE2, AYANE_FREE3, AYANE_FREE4, AYANE_WALK_IN, AYANE_FREE5, AYANE_FREE6, AYANE_WALK, MOVE_NONE
} ;
static Uint16 bankotsubou_free_move[] = { BANKOTSUBOU_FREE, BANKOTSUBOU_FREE2, MOVE_NONE } ;

Uint16 *chr_free_move_tbl[FIGHTER_MAX] = {
	zack_free_move, tina_free_move, jannlee_free_move, ein_free_move, hayabusa_free_move,
	kasumi_free_move, genfu_free_move, helena_free_move, leon_free_move, bass_free_move, NULL,
	raidou_free_move, leifang_free_move, ayane_free_move, NULL, NULL, NULL,
	bankotsubou_free_move
} ;

/* the first of each character's own */
Uint16 chr_free_move_top[FIGHTER_MAX] = {
	ZACK_FREE, TINA_FREE, JANNLEE_FREE, EIN_FREE, HAYABUSA_FREE,
	KASUMI_FREE, GENFU_FREE, HELENA_FREE, LEON_FREE, BASS_APPEAL,
	0, RAIDOU_FREE, LEIFANG_FREE, AYANE_FREE, 0,
	0, 0, BANKOTSUBOU_FREE
} ;

/* the free way (the step into the ring's depth): its names by the way of the lever, as on a keypad,
   on one side and on the other */
static char *free_way_name[10] = {
	"FREE WAY NEUTRAL",
	"FREE WAY RIGHT BACK",
	"FREE WAY RIGHT",
	"FREE WAY RIGHT FORWARD",
	"FREE WAY BACK",
	"FREE WAY NEUTRAL",
	"FREE WAY FORWARD",
	"FREE WAY LEFT BACK",
	"FREE WAY LEFT",
	"FREE WAY LEFT FORWARD"
} ;

static char *free_way_name2[10] = {
	"FREE WAY NEUTRAL",
	"FREE WAY LEFT BACK",
	"FREE WAY LEFT",
	"FREE WAY LEFT FORWARD",
	"FREE WAY BACK",
	"FREE WAY NEUTRAL",
	"FREE WAY FORWARD",
	"FREE WAY RIGHT BACK",
	"FREE WAY RIGHT",
	"FREE WAY RIGHT FORWARD"
} ;

/* the free way's moves, by the lever as on a keypad, */
Uint16 free_way_tbl[10] = {
	0,
	MOVE_FREE_WAY + ROUND_BACK_DOWN,
	MOVE_FREE_WAY + ROUND_DOWN,
	MOVE_FREE_WAY + ROUND_FRONT_DOWN,
	MOVE_FREE_WAY + ROUND_BACK,
	0,
	MOVE_FREE_WAY + ROUND_FRONT,
	MOVE_FREE_WAY + ROUND_BACK_UP,
	MOVE_FREE_WAY + ROUND_UP,
	MOVE_FREE_WAY + ROUND_FRONT_UP
} ;
Uint16 free_way_tbl2[10] = {
	0,
	MOVE_FREE_WAY + ROUND_BACK_UP,
	MOVE_FREE_WAY + ROUND_UP,
	MOVE_FREE_WAY + ROUND_FRONT_UP,
	MOVE_FREE_WAY + ROUND_BACK,
	0,
	MOVE_FREE_WAY + ROUND_FRONT,
	MOVE_FREE_WAY + ROUND_BACK_DOWN,
	MOVE_FREE_WAY + ROUND_DOWN,
	MOVE_FREE_WAY + ROUND_FRONT_DOWN
} ;
/* and the moves that end them */
static Uint16 free_way_end_tbl[10] = {
	0,
	MOVE_ROUND_STOP + ROUND_BACK_DOWN,
	MOVE_ROUND_STOP + ROUND_DOWN,
	MOVE_ROUND_STOP + ROUND_FRONT_DOWN,
	MOVE_ROUND_STOP + ROUND_BACK,
	0,
	MOVE_ROUND_STOP + ROUND_FRONT,
	MOVE_ROUND_STOP + ROUND_BACK_UP,
	MOVE_ROUND_STOP + ROUND_UP,
	MOVE_ROUND_STOP + ROUND_FRONT_UP
} ;
static Uint16 free_way_end_tbl2[10] = {
	0,
	MOVE_ROUND_STOP + ROUND_BACK_UP,
	MOVE_ROUND_STOP + ROUND_UP,
	MOVE_ROUND_STOP + ROUND_FRONT_UP,
	MOVE_ROUND_STOP + ROUND_BACK,
	0,
	MOVE_ROUND_STOP + ROUND_FRONT,
	MOVE_ROUND_STOP + ROUND_BACK_DOWN,
	MOVE_ROUND_STOP + ROUND_DOWN,
	MOVE_ROUND_STOP + ROUND_FRONT_DOWN
} ;

/* the way each of those moves goes, and its lever */
static Sint32 free_way_dir[8] = { 6, 4, 8, 2, 3, 9, 1, 7 } ;
static Uint8 free_way_lever[8] = {
	CMD_RIGHT, CMD_LEFT, CMD_UP, CMD_DOWN, CMD_RIGHT | CMD_DOWN, CMD_RIGHT | CMD_UP,
	CMD_LEFT | CMD_DOWN, CMD_LEFT | CMD_UP
} ;

#pragma inline( cmd_queue_put )
#pragma inline( cmd_queue_add )
#pragma inline( cmd_queue_del )
#pragma inline( cmd_queue_init, cmd_turn, cr_use, cr_trg, hist_on, turn_opp_set )
#pragma inline( cr_time, cr_wait, cr_trg_any, cr_on_any, cr_req, cr_move, cr_opp_act_time, cr_ng, cr_end )
#pragma inline( cr_back_ck, cr_front_ck, cr_side_ck, cr_tag_ck, cr_tag_ck2, cr_tag_ck3, cr_genfu_ck )
#pragma inline( cr_down_att_ck, cr_crouch_ck, cr_crouch_not, cr_stat_ck, cr_frame_ck, cr_opp_down_ck )

/* puts cmd_move with the moves waiting */
static void cmd_queue_put( void )
{
	if( cmd_queue_num[cmd_pl] < CMD_QUEUE_MAX ) {
		cmd_queue[cmd_pl][cmd_queue_num[cmd_pl]] = cmd_move ;
		cmd_queue_num[cmd_pl] ++ ;
	}
}

/* puts cmd_move with the moves waiting, if one was found */
static void cmd_queue_add( void )
{
	if( cmd_queue_num[cmd_pl] < CMD_QUEUE_MAX && cmd_move != MOVE_NONE ) {
		cmd_queue[cmd_pl][cmd_queue_num[cmd_pl]] = cmd_move ;
		cmd_queue_num[cmd_pl] ++ ;
	}
}

/* takes the last of the moves waiting off */
static void cmd_queue_del( void )
{
	if( cmd_queue_num[cmd_pl] > 0 ) {
		cmd_queue_num[cmd_pl] -- ;
		cmd_queue[cmd_pl][cmd_queue_num[cmd_pl]] = MOVE_NONE ;
	}
}

/* the frame's work on a person's player: the moves its lever and buttons ask for */
void cmd_main( void )
{
	Uint8 lever ;

	cmd_info->guard = 0 ;
	stance_now = cmd_info->stance ;
	if( cmd_info->act != act_old[cmd_pl] &&
		( ( cmd_info->act >= ACT_GUARD && cmd_info->act <= ACT_DOWN ) || cmd_info->act == ACT_DOWN_HIT || cmd_info->act == ACT_STAND ) ) {
		cmd_queue_init() ;
		cmd_info->move_next = MOVE_NONE ;
	}
	if( free_way[cmd_pl] == 1 && ( hist_on( 1 ) & CMD_B1 ) == 0 ) free_way[cmd_pl] = -1 ;
	else if( free_way[cmd_pl] == 1 && ( ( act_old[cmd_pl] == ACT_STAND && cmd_info->act != ACT_STAND ) ||
		cmd_info->move < MOVE_ROUND || cmd_info->move > MOVE_ROUND_LAST ) ) free_way[cmd_pl] = -1 ;
	else if( free_way[cmd_pl] == 0 && cmd_info->move >= MOVE_ROUND && cmd_info->move <= MOVE_ROUND_END ) free_way[cmd_pl] = 1 ;
	if( ( cmd_queue_num[cmd_pl] <= 0 && cmd_info->move_next == MOVE_NONE ) ||
		( cmd_act[cmd_pl] == ACT_STAND && cmd_info->act != ACT_STAND ) ) {
		cmd_act[cmd_pl] = cmd_info->act ;
	}
	if( ( cmd_act[cmd_pl] != cmd_act_old[cmd_pl] && cmd_act[cmd_pl] == ACT_STAND &&
		!( cmd_info->move == MOVE_BACK_GUARD || cmd_info->move == MOVE_BACK_GUARD_LOW ) ) ||
		( ( cmd_info->move == MOVE_BACK_GUARD || cmd_info->move == MOVE_BACK_GUARD_LOW ) &&
		move_time[cmd_pl] == 8 && cmd_back[cmd_pl] == 0 ) ) {
		cmd_first = 1 ;
		cmd_req_old[cmd_pl] = MOVE_NONE ;
		if( cmd_info->stance == STANCE_NONE ) {
			cmd_free_first() ;
			if( cmd_info->move_next == MOVE_BACK_GUARD || cmd_info->move_next == MOVE_BACK_GUARD_LOW ||
				cmd_info->move_next == MOVE_GUARD || cmd_info->move_next == MOVE_GUARD_LOW ) cmd_info->move_next = MOVE_NONE ;
		} else cmd_stance_first() ;
		cmd_queue_next() ;
		cmd_move = MOVE_NONE ;
	}
	unk_0C252EC7 = 0 ;
	hist_past_on = 0 ;
	switch( cmd_act[cmd_pl] ) {
	case ACT_STAND :
		if( cmd_info->stance != STANCE_NONE ) cmd_stance() ;
		else {
			if( cmd_info->move == MOVE_BACK_GUARD || cmd_info->move == MOVE_BACK_GUARD_LOW ) {
				if( cmd_back[cmd_pl] == 0 && move_time[cmd_pl] > 7 ) {
					cmd_free() ;
					if( cmd_info->move_next == MOVE_BACK_GUARD || cmd_info->move_next == MOVE_BACK_GUARD_LOW ||
						cmd_info->move_next == MOVE_GUARD || cmd_info->move_next == MOVE_GUARD_LOW ) cmd_info->move_next = MOVE_NONE ;
				}
			} else cmd_free() ;
		}
		if( cmd_move != MOVE_NONE ) {
			cmd_act[cmd_pl] = move_act( cmd_move, cmd_pl ) ;
			if( cmd_first == 1 && cmd_act[cmd_pl] != ACT_STAND && cmd_queue_num[cmd_pl] > 0 ) {
				cmd_info->move_next = MOVE_NONE ;
				cmd_queue_next() ;
			}
		}
		break ;
	case ACT_AIR_ATT :
	case ACT_ATT :
	case ACT_DOWN_ATT :
		if( att_next_ok[cmd_pl] == 1 ) {
			if( ( cmd_act[cmd_pl] == cmd_act_old[cmd_pl] && cmd_act[cmd_pl] == cmd_act_old2[cmd_pl] ) ||
				cmd_act_old2[cmd_pl] == ACT_ATT || cmd_act_old2[cmd_pl] == ACT_AIR_ATT ) {
				if( ( hist_trg( 1 ) & CMD_BUTTON ) && ( hist_trg( 2 ) & CMD_BUTTON ) == 0 ) {
					switch( hist_trg2( 1 ) & CMD_BUTTON ) {
					case CMD_B1 :
						cmd_list_read( CMD_LIST_ATT_B1 ) ;
						if( cmd_move == MOVE_NONE ) {
							att_next_ok[cmd_pl] = 0 ;
							throw_next_ok[cmd_pl] = 0 ;
						}
						break ;
					case CMD_B2 :
						cmd_list_read( CMD_LIST_ATT_B2 ) ;
						break ;
					case CMD_B3 :
						cmd_list_read( CMD_LIST_ATT_B3 ) ;
						break ;
					case CMD_B1 | CMD_B2 :
						cmd_list_read( CMD_LIST_ATT_B12 ) ;
						break ;
					case CMD_B1 | CMD_B3 :
						cmd_list_read( CMD_LIST_ATT_B13 ) ;
						break ;
					case CMD_B2 | CMD_B3 :
						cmd_list_read( CMD_LIST_ATT_B23 ) ;
						break ;
					case CMD_B1 | CMD_B2 | CMD_B3 :
						cmd_list_read( CMD_LIST_ATT_B123 ) ;
						break ;
					}
				} else cmd_list_read( CMD_LIST_ATT ) ;
			}
		} else if( ( hist_trg2( 1 ) & CMD_BUTTON ) == ( CMD_B1 | CMD_B2 | CMD_B3 ) ) cmd_list_read( CMD_LIST_ATT_B123 ) ;
		cmd_queue_next() ;
		break ;
	case ACT_HOLD :
		cmd_queue_next() ;
		break ;
	case ACT_THROW :
		if( cmd_act[cmd_pl] == cmd_act_old[cmd_pl] && cmd_act[cmd_pl] == cmd_act_old2[cmd_pl] ) {
			if( hist_trg( 1 ) & CMD_BUTTON ) {
				if( throw_next_ok[cmd_pl] == 1 && cmd_info->move_next == MOVE_NONE ) {
					if( throw_next_lock[cmd_pl] > 0 && throw_next_from[cmd_pl] + 20 > move_time[cmd_pl] ) {
						throw_next_miss[cmd_pl] = 1 ;
						if( throw_next_lock[cmd_pl] < 15 ) throw_next_lock[cmd_pl] = 15 ;
					} else {
						cmd_list_read( CMD_LIST_THROW ) ;
						if( cmd_move == MOVE_NONE ) {
							throw_next_miss[cmd_pl] = 1 ;
							throw_next_lock[cmd_pl] = 15 ;
						}
					}
				}
			}
		}
		cmd_queue_next() ;
		break ;
	case ACT_THROW_TRY :
		cmd_queue_next() ;
		break ;
	case ACT_HOLD_HIT :
		if( cmd_act[cmd_pl] == cmd_act_old[cmd_pl] && cmd_act[cmd_pl] == cmd_act_old2[cmd_pl] ) {
			if( hist_trg( 1 ) & CMD_BUTTON ) {
				if( throw_next_ok[cmd_pl] == 1 && cmd_info->move_next == MOVE_NONE ) {
					if( throw_next_lock[cmd_pl] > 0 && throw_next_from[cmd_pl] + 20 > move_time[cmd_pl] ) {
						throw_next_miss[cmd_pl] = 1 ;
						if( throw_next_lock[cmd_pl] < 15 ) throw_next_lock[cmd_pl] = 15 ;
					} else {
						cmd_list_read( CMD_LIST_HOLD_HIT ) ;
						if( cmd_move == MOVE_NONE ) {
							throw_next_miss[cmd_pl] = 1 ;
							throw_next_lock[cmd_pl] = 15 ;
						}
					}
				}
			}
		}
		cmd_queue_next() ;
		break ;
	case ACT_GUARD :
		if( cmd_info->free == 1 ) cmd_free() ;
		else guard_set() ;
		break ;
	case ACT_JUMP :
		if( cmd_first == 1 ) {
			cmd_list_read( CMD_LIST_JUMP_START ) ;
			cmd_queue_next() ;
		} else if( cmd_info->move_next == MOVE_NONE ) cmd_jump() ;
		break ;
	case ACT_STUN :
		cmd_list_read( CMD_LIST_STUN ) ;
		cmd_queue_next() ;
		cmd_speed() ;
		break ;
	case ACT_OTHER :
		if( att_next_ok[cmd_pl] == 1 ) {
			if( move_getup_ck( cmd_info->move ) == 1 ) cmd_getup() ;
			else cmd_list_read( CMD_LIST_OTHER ) ;
		}
		cmd_queue_next() ;
		break ;
	case ACT_THROWN :
	case ACT_HELD :
		if( cmd_info->move == MOVE_THROWN_PLAIN ) {
			if( hist_trg( 1 ) & CMD_BUTTON ) cmd_list_read_opp( CMD_LIST_THROWN ) ;
		} else {
			if( ( hist_trg2( 1 ) & CMD_BUTTON ) == ( CMD_B1 | CMD_B2 | CMD_B3 ) ) {
				if( throw_next_ok[cmd_pl] == 1 && cmd_info->move_next == MOVE_NONE ) {
					if( throw_next_lock[cmd_pl] > 0 && throw_next_from[cmd_pl] + 20 > move_time[cmd_pl] ) {
						throw_next_miss[cmd_pl] = 1 ;
						if( throw_next_lock[cmd_pl] < 15 ) throw_next_lock[cmd_pl] = 15 ;
						cmd_list_read_opp( CMD_LIST_THROWN ) ;
					} else {
						cmd_list_read_opp( CMD_LIST_THROWN ) ;
						if( cmd_move == MOVE_NONE ) {
							throw_next_miss[cmd_pl] = 1 ;
							throw_next_lock[cmd_pl] = 15 ;
						}
					}
				}
			}
		}
		cmd_queue_next() ;
		if( cmd_info->fall == 1 && fall_old[cmd_pl] != 1 ) ukemi_ck() ;
		else if( cmd_info->move == MOVE_HIT_SIDE || cmd_info->move == MOVE_HIT_SIDE2 ) hit_side_move_set() ;
		break ;
	case ACT_HIT :
		if( cmd_info->free == 1 ) cmd_free() ;
		else if( cmd_info->fall == 1 && fall_old[cmd_pl] != 1 ) ukemi_ck() ;
		else if( cmd_info->move == MOVE_HIT_SIDE || cmd_info->move == MOVE_HIT_SIDE2 ) hit_side_move_set() ;
		break ;
	case ACT_DOWN :
		cmd_down() ;
		break ;
	case ACT_DOWN_HIT :
		if( cmd_info->act != act_old[cmd_pl] ) opp_move_last[cmd_pl] = cmd_opp_info->move ;
		break ;
	}
	if( free_way[cmd_pl] == -1 ) {
		free_way[cmd_pl] = 0 ;
		if( cmd_info->move_next == MOVE_NONE || ( cmd_info->move_next >= MOVE_ROUND && cmd_info->move_next <= MOVE_ROUND_STOP_END ) ) free_way_end() ;
	} else if( free_way[cmd_pl] == 0 ) {
		if( cmd_info->move_next == MOVE_NONE && cmd_info->move >= MOVE_ROUND && cmd_info->move <= MOVE_ROUND_LAST - 1 ) free_way_end() ;
	}
	cmd_first = 0 ;
	if( fight_stat == FS_START && cmd_info->move_next != MOVE_NONE ) {
		if( move_list_ck( cmd_info->move_next, free_move_list ) == 0 &&
			move_list_ck( cmd_info->move_next, chr_free_move_tbl[pl_info[cmd_pl].chr] ) == 0 ) {
			move_act( cmd_info->move_next, cmd_pl ) ;
			cmd_move = MOVE_NONE ;
			cmd_queue_init() ;
			cmd_guard() ;
			if( cmd_move == MOVE_NONE ) {
				lever = hist_on( 1 ) & CMD_LEVER ;
				if( cmd_info->act == ACT_STAND && lever && cmd_info->stance == STANCE_NONE &&
					cmd_info->move != MOVE_GUARD && cmd_info->move != MOVE_GUARD_LOW &&
					cmd_info->move != MOVE_BACK_GUARD_LOW && cmd_info->move != MOVE_BACK_GUARD ) {
					if( cmd_back[cmd_pl] == 0 ) {
						switch( cmd_turn( lever ) ) {
						case CMD_UP :
							cmd_move = MOVE_JUMP ;
							break ;
						case CMD_DOWN :
							cmd_move = MOVE_CROUCH ;
							break ;
						case CMD_RIGHT :
							cmd_move = MOVE_FRONT ;
							break ;
						case CMD_LEFT :
							cmd_move = MOVE_BACK ;
							break ;
						case CMD_DOWN | CMD_RIGHT :
							cmd_move = MOVE_CROUCH_FRONT ;
							break ;
						case CMD_DOWN | CMD_LEFT :
							cmd_move = MOVE_CROUCH_BACK ;
							break ;
						case CMD_UP | CMD_LEFT :
							cmd_move = MOVE_BACK ;
							break ;
						case CMD_UP | CMD_RIGHT :
							cmd_move = MOVE_JUMP_FRONT ;
							break ;
						}
					} else if( cmd_info->move != MOVE_BACK_GUARD && cmd_info->move != MOVE_BACK_GUARD_LOW ) {
						switch( cmd_turn( lever ) ) {
						case CMD_UP :
							cmd_move = MOVE_TURNED_JUMP ;
							break ;
						case CMD_DOWN :
							cmd_move = MOVE_CROUCH ;
							break ;
						case CMD_RIGHT :
							cmd_move = MOVE_FRONT ;
							break ;
						case CMD_LEFT :
							cmd_move = MOVE_TURNED_BACK ;
							break ;
						case CMD_DOWN | CMD_RIGHT :
							cmd_move = MOVE_CROUCH_FRONT ;
							break ;
						case CMD_DOWN | CMD_LEFT :
							cmd_move = MOVE_TURNED_CROUCH_BACK ;
							break ;
						case CMD_UP | CMD_LEFT :
							cmd_move = MOVE_TURNED_BACK ;
							break ;
						case CMD_UP | CMD_RIGHT :
							cmd_move = MOVE_FRONT ;
							break ;
						}
					}
				}
			}
			if( move_list_ck( cmd_move, free_move_list ) == 0 ) cmd_move = MOVE_NONE ;
			cmd_info->move_next = cmd_move ;
		}
	}
}

/* a player free to move: reads the lists of commands by the buttons pressed, else does what the lever asks for
   */
void cmd_free( void )
{
	Uint8 lever ;
	Uint16 move ;

	lever = hist_on( 1 ) ;
	move = cmd_info->move ;
	if( cmd_back[cmd_pl] == 0 ) {
		if( ( hist_trg( 1 ) & CMD_BUTTON ) == 0 ) {
			if( hist_on( 1 ) ) {
				if( move == MOVE_GUARD ) {
					cmd_list_read( CMD_LIST_GUARD ) ;
					if( cmd_move == MOVE_NONE ) {
						if( hist_on( 1 ) & CMD_DOWN ) {
							cmd_move = MOVE_GUARD_LOW ;
							if( ( hist_on( 1 ) & CMD_B1 ) == 0 ) cmd_move = MOVE_CROUCH ;
						} else {
							if( ( hist_on( 1 ) & CMD_B1 ) == 0 ) cmd_move = MOVE_STAND ;
						}
					}
					if( cmd_move != MOVE_NONE ) cmd_queue_put() ;
				} else if( move == MOVE_GUARD_LOW ) {
					cmd_list_read( CMD_LIST_GUARD ) ;
					if( cmd_move == MOVE_NONE ) {
						if( ( hist_on( 1 ) & CMD_DOWN ) == 0 ) {
							cmd_move = MOVE_GUARD ;
							if( ( hist_on( 1 ) & CMD_B1 ) == 0 ) cmd_move = MOVE_STAND ;
						} else {
							if( ( hist_on( 1 ) & CMD_B1 ) == 0 ) cmd_move = MOVE_CROUCH ;
						}
					}
					if( cmd_move != MOVE_NONE ) cmd_queue_put() ;
				} else {
					if( cmd_info->act == ACT_STAND && cmd_info->move != MOVE_BACK_GUARD && cmd_info->move != MOVE_BACK_GUARD_LOW ) {
						cmd_guard() ;
						if( cmd_move == MOVE_NONE ) cmd_list_read( CMD_LIST_LEVER ) ;
					} else cmd_list_read( CMD_LIST_LEVER ) ;
					if( cmd_move == MOVE_NONE ) {
						if( free_way[cmd_pl] == 1 ) free_way_main() ;
						else if( cmd_info->move != MOVE_BACK_GUARD && cmd_info->move != MOVE_BACK_GUARD_LOW ) {
							switch( cmd_turn( hist_on( 1 ) ) & CMD_LEVER ) {
							case CMD_UP :
								cmd_move = MOVE_JUMP ;
								break ;
							case CMD_DOWN :
								cmd_move = MOVE_CROUCH ;
								break ;
							case CMD_RIGHT :
								cmd_move = MOVE_FRONT ;
								break ;
							case CMD_LEFT :
								cmd_move = MOVE_BACK ;
								break ;
							case CMD_DOWN | CMD_RIGHT :
								cmd_move = MOVE_CROUCH_FRONT ;
								break ;
							case CMD_DOWN | CMD_LEFT :
								cmd_move = MOVE_CROUCH_BACK ;
								break ;
							case CMD_UP | CMD_LEFT :
								cmd_move = MOVE_BACK ;
								break ;
							case CMD_UP | CMD_RIGHT :
								cmd_move = MOVE_JUMP_FRONT ;
								break ;
							}
						}
						cmd_queue_add() ;
					}
				}
			} else if( move == MOVE_GUARD || move == MOVE_GUARD_LOW ) {
				if( ( hist_on( 1 ) & CMD_B1 ) == 0 && move == MOVE_GUARD ) cmd_move = MOVE_STAND ;
				else if( ( hist_on( 1 ) & CMD_B1 ) == 0 && move == MOVE_GUARD_LOW ) cmd_move = MOVE_CROUCH ;
				cmd_queue_put() ;
			}
		} else {
			switch( hist_trg2( 1 ) & CMD_BUTTON ) {
			case CMD_B1 :
				cmd_list_read( CMD_LIST_B1 ) ;
				break ;
			case CMD_B2 :
				cmd_list_read( CMD_LIST_B2 ) ;
				break ;
			case CMD_B3 :
				cmd_list_read( CMD_LIST_B3 ) ;
				break ;
			case CMD_B1 | CMD_B2 :
				cmd_list_read( CMD_LIST_B12 ) ;
				break ;
			case CMD_B1 | CMD_B3 :
				cmd_list_read( CMD_LIST_B13 ) ;
				break ;
			case CMD_B2 | CMD_B3 :
				cmd_list_read( CMD_LIST_B23 ) ;
				break ;
			case CMD_B1 | CMD_B2 | CMD_B3 :
				cmd_list_read( CMD_LIST_B123 ) ;
				break ;
			}
		}
	} else {
		if( ( hist_trg( 1 ) & CMD_BUTTON ) == 0 ) {
			if( hist_on( 1 ) ) {
				if( cmd_info->act == ACT_STAND ) {
					cmd_guard() ;
					if( move == MOVE_GUARD || move == MOVE_GUARD_LOW ) ;	/* goes on guarding */
					else if( cmd_move == MOVE_NONE ) cmd_list_read( CMD_LIST_TURNED_LEVER ) ;
				} else cmd_list_read( CMD_LIST_TURNED_LEVER ) ;
				if( cmd_move == MOVE_NONE && move != MOVE_BACK_GUARD && move != MOVE_BACK_GUARD_LOW &&
					move != MOVE_GUARD && move != MOVE_GUARD_LOW ) {
					switch( cmd_turn( hist_on( 1 ) ) & CMD_LEVER ) {
					case CMD_UP :
						cmd_move = MOVE_TURNED_JUMP ;
						break ;
					case CMD_DOWN :
						cmd_move = MOVE_CROUCH ;
						break ;
					case CMD_RIGHT :
						cmd_move = MOVE_FRONT ;
						break ;
					case CMD_LEFT :
						cmd_move = MOVE_TURNED_BACK ;
						break ;
					case CMD_DOWN | CMD_RIGHT :
						cmd_move = MOVE_CROUCH_FRONT ;
						break ;
					case CMD_DOWN | CMD_LEFT :
						cmd_move = MOVE_TURNED_CROUCH_BACK ;
						break ;
					case CMD_UP | CMD_LEFT :
						cmd_move = MOVE_TURNED_BACK ;
						break ;
					case CMD_UP | CMD_RIGHT :
						cmd_move = MOVE_FRONT ;
						break ;
					}
					cmd_queue_put() ;
				}
			}
			if( cmd_move == MOVE_NONE && ( move == MOVE_GUARD || move == MOVE_GUARD_LOW ) ) {
				if( ( hist_on( 1 ) & CMD_B1 ) == 0 ) {
					if( move == MOVE_GUARD ) cmd_move = MOVE_STAND ;
					else cmd_move = MOVE_CROUCH ;
				} else if( move == MOVE_GUARD && ( hist_on( 1 ) & CMD_DOWN ) ) cmd_move = MOVE_BACK_GUARD_LOW ;
				else if( move == MOVE_GUARD_LOW && ( hist_on( 1 ) & CMD_DOWN ) == 0 ) cmd_move = MOVE_BACK_GUARD ;
				if( cmd_move != MOVE_NONE && cmd_queue_num[cmd_pl] < CMD_QUEUE_MAX ) {
					cmd_queue[cmd_pl][cmd_queue_num[cmd_pl]] = cmd_move ;
					cmd_queue_num[cmd_pl] ++ ;
				}
			}
		} else if( cmd_info->move != MOVE_BACK_GUARD_LOW && cmd_info->move != MOVE_BACK_GUARD ) cmd_list_read( CMD_LIST_TURNED ) ;
	}
	cmd_queue_next() ;
	guard_set() ;
}

/* a player free to move in a stance of the character's own: the same with that stance's lists */
void cmd_stance( void )
{
	Sint32 list ;

	list = cmd_info->stance * 8 ;
	switch( hist_trg2( 1 ) & CMD_BUTTON ) {
	case CMD_B1 :
		cmd_list_read2( list + CMD_LIST_STANCE_B1, list ) ;
		break ;
	case CMD_B2 :
		cmd_list_read2( list + CMD_LIST_STANCE_B2, list ) ;
		break ;
	case CMD_B3 :
		cmd_list_read2( list + CMD_LIST_STANCE_B3, list ) ;
		break ;
	case CMD_B1 | CMD_B2 :
		cmd_list_read2( list + CMD_LIST_STANCE_B12, list ) ;
		break ;
	case CMD_B1 | CMD_B3 :
		cmd_list_read2( list + CMD_LIST_STANCE_B13, list ) ;
		break ;
	case CMD_B2 | CMD_B3 :
		cmd_list_read2( list + CMD_LIST_STANCE_B23, list ) ;
		break ;
	case CMD_B1 | CMD_B2 | CMD_B3 :
		cmd_list_read2( list + CMD_LIST_STANCE_B123, list ) ;
		break ;
	default :
		if( cmd_move == MOVE_NONE && cmd_info->chr == HELENA ) cmd_guard() ;
		if( cmd_move == MOVE_NONE ) cmd_list_read2( 0, list ) ;
	}
	cmd_queue_next() ;
}

/* what the frames before the first free one have in them */
#define FIRST_NONE		0
#define FIRST_LEVER		1
#define FIRST_BUTTON	2

/* a player's first free frame: looks for a command given in the last frames of the move before */
void cmd_free_first( void )
{
	Uint8 kind, no, no2 ;
	Sint32 max ;
	Sint16 n, past ;
	KEY_HIST_REC *rec ;

	if( cmd_info->move == MOVE_BACK_GUARD || cmd_info->move == MOVE_BACK_GUARD_LOW ) max = 7 ;
	else if( move_time_old[cmd_pl] > 12 || act_old[cmd_pl] == ACT_JUMP ) max = 12 ;
	else max = move_time_old[cmd_pl] ;
	kind = FIRST_NONE ;
	unk_0C252EC7 = 1 ;
	hist_past_on = 1 ;
	cmd_act_old2[cmd_pl] = cmd_act_old[cmd_pl] ;
	cmd_act_old[cmd_pl] = cmd_act[cmd_pl] ;
	cmd_act[cmd_pl] = ACT_STAND ;
	n = 2 ;
	no = cmd_hist->no ;
	while( n >= cmd_hist->rec[no].frames ) {
		n -= cmd_hist->rec[no].frames ;
		no = HIST_NEXT( no ) ;
	}
	past = cmd_hist->rec[no].frames - n + 1 ;
	hist_past = past ;
	no2 = no ;
	while( hist_past <= max ) {
		if( cmd_hist->rec[no2].trg & CMD_BUTTON ) {
			kind = FIRST_BUTTON ;
			rec = cmd_hist->rec ;
			rec += HIST_NEXT( no2 ) ;
			if( rec->frames == 1 && ( rec->trg & CMD_BUTTON ) ) hist_past ++ ;
			unk_0C252EC7 = 0 ;
			break ;
		}
		no2 = HIST_NEXT( no2 ) ;
		hist_past += cmd_hist->rec[no2].frames ;
	}
	if( kind == FIRST_NONE ) {
		hist_past = past ;
		while( hist_past <= max ) {
			if( cmd_hist->rec[no].trg & CMD_LEVER ) {
				kind = FIRST_LEVER ;
				break ;
			}
			no = HIST_NEXT( no ) ;
			hist_past += cmd_hist->rec[no].frames ;
		}
	}
	cmd_move = MOVE_NONE ;
	if( kind == FIRST_NONE ) return ;
	if( kind == FIRST_BUTTON ) {
		if( cmd_back[cmd_pl] == 0 ) {
			switch( hist_trg2( hist_past ) & CMD_BUTTON ) {
			case CMD_B1 :
				cmd_list_read( CMD_LIST_B1 ) ;
				break ;
			case CMD_B2 :
				cmd_list_read( CMD_LIST_B2 ) ;
				break ;
			case CMD_B3 :
				cmd_list_read( CMD_LIST_B3 ) ;
				break ;
			case CMD_B1 | CMD_B2 :
				cmd_list_read( CMD_LIST_B12 ) ;
				break ;
			case CMD_B1 | CMD_B3 :
				cmd_list_read( CMD_LIST_B13 ) ;
				break ;
			case CMD_B2 | CMD_B3 :
				cmd_list_read( CMD_LIST_B23 ) ;
				break ;
			case CMD_B1 | CMD_B2 | CMD_B3 :
				cmd_list_read( CMD_LIST_B123 ) ;
				break ;
			}
		} else cmd_list_read( CMD_LIST_TURNED ) ;
	} else {
		if( cmd_back[cmd_pl] == 0 ) {
			cmd_list_read( CMD_LIST_LEVER ) ;
			if( cmd_move == MOVE_NONE && free_way[cmd_pl] == 0 ) {
				switch( cmd_turn( hist_on( hist_past ) ) & CMD_LEVER ) {
				case CMD_UP :
					cmd_move = MOVE_JUMP ;
					break ;
				case CMD_UP | CMD_RIGHT :
					cmd_move = MOVE_JUMP_FRONT ;
					break ;
				}
				if( cmd_move != MOVE_NONE ) cmd_queue_put() ;
			}
		} else {
			cmd_list_read( CMD_LIST_TURNED_LEVER ) ;
			if( cmd_move == MOVE_NONE ) {
				switch( cmd_turn( hist_on( hist_past ) ) & CMD_LEVER ) {
				case CMD_UP :
					cmd_move = MOVE_TURNED_JUMP ;
					break ;
				}
				if( cmd_move != MOVE_NONE ) cmd_queue_put() ;
			}
		}
	}
	if( cmd_move == MOVE_NONE ) return ;
	cmd_act[cmd_pl] = move_act( cmd_move, cmd_pl ) ;
	if( ( cmd_act[cmd_pl] == ACT_STAND && cmd_move != MOVE_DASH_FRONT && cmd_move != MOVE_DASH_BACK &&
		cmd_move != MOVE_CROUCH_DASH_FRONT && cmd_move != MOVE_CROUCH_DASH_BACK &&
		cmd_move != MOVE_FREE_WAY + ROUND_BACK && cmd_move != MOVE_FREE_WAY + ROUND_FRONT &&
		cmd_move != MOVE_FREE_WAY + ROUND_UP && cmd_move != MOVE_FREE_WAY + ROUND_DOWN &&
		cmd_move != MOVE_FREE_WAY + ROUND_BACK_UP && cmd_move != MOVE_FREE_WAY + ROUND_FRONT_UP &&
		cmd_move != MOVE_FREE_WAY + ROUND_BACK_DOWN && cmd_move != MOVE_FREE_WAY + ROUND_FRONT_DOWN &&
		!( cmd_move == AYANE_WALK_IN && cmd_info->chr == AYANE ) && !( cmd_move == HELENA_WALK_IN && cmd_info->chr == HELENA ) ) ||
		( cmd_move >= MOVE_JUMP_FRONT && cmd_move <= MOVE_JUMP_END && ( hist_on( 1 ) & CMD_B1 ) ) ||
		( cmd_info->chr == HELENA && cmd_info->move == MOVE_TURNED_BACK &&
		( cmd_move == MOVE_JUMP_FRONT || cmd_move == MOVE_JUMP ) && hist_past > 6 ) ) {
		cmd_move = MOVE_NONE ;
		cmd_queue_del() ;
	} else if( cmd_act[cmd_pl] == ACT_THROW ) {
		if( hist_past <= 5 || act_old[cmd_pl] == ACT_JUMP ||
			( act_old[cmd_pl] == ACT_OTHER && ( move_old[cmd_pl] == MOVE_TURNED_BACK || move_old[cmd_pl] == MOVE_TURNED_CROUCH_BACK ) ) ) {
			/* kept */
		} else {
			cmd_move = MOVE_NONE ;
			cmd_queue_del() ;
			cmd_act[cmd_pl] = ACT_STAND ;
		}
	} else if( cmd_act[cmd_pl] == ACT_ATT || cmd_act[cmd_pl] == ACT_AIR_ATT || cmd_act[cmd_pl] == ACT_OTHER ) {
		att_next_ok[cmd_pl] = 1 ;
	}
	cmd_req_old[cmd_pl] = cmd_move ;
	cmd_req_time[cmd_pl] = hist_past ;
	cmd_act_old[cmd_pl] = cmd_act[cmd_pl] ;
	if( hist_past != 2 ) cmd_act_old2[cmd_pl] = cmd_act[cmd_pl] ;
}

/* cmd_free_first for a stance of the character's own */
void cmd_stance_first( void )
{
	Uint8 kind, no, no2 ;
	Sint32 list ;
	Sint32 max ;
	Sint16 n, past ;

	kind = FIRST_NONE ;
	unk_0C252EC7 = 1 ;
	hist_past_on = 1 ;
	list = cmd_info->stance * 8 ;
	cmd_act_old2[cmd_pl] = cmd_act_old[cmd_pl] ;
	cmd_act_old[cmd_pl] = cmd_act[cmd_pl] ;
	cmd_act[cmd_pl] = ACT_STAND ;
	if( move_time_old[cmd_pl] > 12 ) max = 12 ;
	else max = move_time_old[cmd_pl] ;
	n = 2 ;
	no = cmd_hist->no ;
	while( n >= cmd_hist->rec[no].frames ) {
		n -= cmd_hist->rec[no].frames ;
		no = HIST_NEXT( no ) ;
	}
	past = cmd_hist->rec[no].frames - n + 1 ;
	hist_past = past ;
	no2 = no ;
	while( hist_past <= max ) {
		if( cmd_hist->rec[no2].trg & CMD_BUTTON ) {
			kind = FIRST_BUTTON ;
			if( cmd_hist->rec[HIST_NEXT( no2 )].frames == 1 && ( cmd_hist->rec[HIST_NEXT( no2 )].trg & CMD_BUTTON ) ) hist_past ++ ;
			break ;
		}
		no2 = HIST_NEXT( no2 ) ;
		hist_past += cmd_hist->rec[no2].frames ;
	}
	if( kind == FIRST_NONE ) {
		no2 = no ;
		hist_past = past ;
		while( hist_past <= max ) {
			if( cmd_hist->rec[no2].trg & CMD_LEVER ) {
				kind = FIRST_LEVER ;
				break ;
			}
			no2 = HIST_NEXT( no2 ) ;
			hist_past += cmd_hist->rec[no2].frames ;
		}
	}
	cmd_move = MOVE_NONE ;
	if( kind == FIRST_NONE ) return ;
	if( kind == FIRST_BUTTON ) {
		switch( hist_trg2( hist_past ) & CMD_BUTTON ) {
		case CMD_B1 :
			cmd_list_read2( list + CMD_LIST_STANCE_B1, list ) ;
			break ;
		case CMD_B2 :
			cmd_list_read2( list + CMD_LIST_STANCE_B2, list ) ;
			break ;
		case CMD_B3 :
			cmd_list_read2( list + CMD_LIST_STANCE_B3, list ) ;
			break ;
		case CMD_B1 | CMD_B2 :
			cmd_list_read2( list + CMD_LIST_STANCE_B12, list ) ;
			break ;
		case CMD_B1 | CMD_B3 :
			cmd_list_read2( list + CMD_LIST_STANCE_B13, list ) ;
			break ;
		case CMD_B2 | CMD_B3 :
			cmd_list_read2( list + CMD_LIST_STANCE_B23, list ) ;
			break ;
		case CMD_B1 | CMD_B2 | CMD_B3 :
			cmd_list_read2( list + CMD_LIST_STANCE_B123, list ) ;
			break ;
		}
	} else cmd_list_read2( 0, list ) ;
	if( cmd_move != MOVE_NONE ) {
		cmd_act[cmd_pl] = move_act( cmd_move, cmd_pl ) ;
		if( cmd_act[cmd_pl] == ACT_STAND && cmd_move != MOVE_DASH_FRONT && cmd_move != MOVE_DASH_BACK &&
		cmd_move != MOVE_CROUCH_DASH_FRONT && cmd_move != MOVE_CROUCH_DASH_BACK ) {
			cmd_move = MOVE_NONE ;
			cmd_queue_del() ;
		} else if( cmd_act[cmd_pl] == ACT_THROW ) {
			if( hist_past > 5 && act_old[cmd_pl] != ACT_JUMP &&
				!( act_old[cmd_pl] == ACT_OTHER && ( move_old[cmd_pl] == MOVE_TURNED_BACK || move_old[cmd_pl] == MOVE_TURNED_CROUCH_BACK ) ) ) {
				cmd_move = MOVE_NONE ;
				cmd_queue_del() ;
				cmd_act[cmd_pl] = ACT_STAND ;
			}
		} else if( cmd_act[cmd_pl] == ACT_ATT || cmd_act[cmd_pl] == ACT_AIR_ATT || cmd_act[cmd_pl] == ACT_OTHER ) {
			att_next_ok[cmd_pl] = 1 ;
		}
		cmd_req_old[cmd_pl] = cmd_move ;
		cmd_req_time[cmd_pl] = hist_past ;
		cmd_act_old[cmd_pl] = cmd_act[cmd_pl] ;
		if( hist_past != 2 ) cmd_act_old2[cmd_pl] = cmd_act[cmd_pl] ;
	}
}

/* the step out of MOVE_HIT_SIDE and MOVE_HIT_SIDE2, by the lever up or down, if no other move is asked for */
void hit_side_move_set( void )
{
	Sint32 flip ;
	Uint8 lever ;

	flip = pl_side( cmd_pl ) ^ cmd_pl ^ cam_side_now ^ cmd_info->foot ;
	if( cmd_info->move_next == MOVE_NONE ) {
		lever = hist_on( 1 ) & CMD_LEVER ;
		if( flip == 0 ) {
			if( lever & CMD_UP ) cmd_info->move_next = hit_side_move_get( cmd_pl, 3 ) ;
			else if( lever & CMD_DOWN ) cmd_info->move_next = hit_side_move_get( cmd_pl, 4 ) ;
		} else {
			if( lever & CMD_UP ) cmd_info->move_next = hit_side_move_get( cmd_pl, 4 ) ;
			else if( lever & CMD_DOWN ) cmd_info->move_next = hit_side_move_get( cmd_pl, 3 ) ;
		}
	}
}

/* breaks a fall if a button is pressed in time, once and only once; ukemi gets the way to roll */
void ukemi_ck( void )
{
	Uint8 max, a ;
	Sint16 no, next, n ;

	max = ukemi_time[0] ;
	if( move_time[cmd_pl] == 1 ) {
		if( max > move_time_old[cmd_pl] + 1 ) max = move_time_old[cmd_pl] + 1 ;
	} else if( max > move_time[cmd_pl] ) max = move_time[cmd_pl] ;
	cmd_info->ukemi = 0 ;
	no = cmd_hist->no ;
	next = HIST_NEXT( no ) ;
	n = cmd_hist->rec[no].frames ;
	while( n <= max ) {
		if( cmd_hist->rec[next].frames == 1 && n < max ) {
			a = cmd_hist->rec[no].trg | cmd_hist->rec[next].trg ;
			no = next ;
			next = HIST_NEXT( next ) ;
			n += cmd_hist->rec[no].frames ;
		} else a = cmd_hist->rec[no].trg ;
		if( a & CMD_BUTTON ) {
			if( cmd_info->ukemi == 1 ) {
				cmd_info->ukemi = 0 ;
				break ;
			}
			cmd_info->ukemi = 1 ;
		}
		no = next ;
		next = HIST_NEXT( no ) ;
		n += cmd_hist->rec[no].frames ;
	}
	if( cmd_info->ukemi == 1 ) {
		if( cmd_info->act == ACT_THROWN || act_old[cmd_pl] == ACT_THROWN || cmd_info->act == ACT_HELD || act_old[cmd_pl] == ACT_HELD ) a = GETUP_BACK ;
		else if( opp_move_ck( cmd_pl ) == 1 ) a = GETUP_BACK ;
		else {
			a = hist_on( 1 ) & CMD_LEVER ;
			if( cam_side_now ^ cmd_pl ) a = LEVER_TURN( a ) ;
			if( a & CMD_LEFT ) a = GETUP_BACK ;
			else if( a & CMD_UP ) a = GETUP_UP ;
			else a = GETUP_DOWN ;
		}
		cmd_info->ukemi = a | UKEMI_ON ;
	}
}

/* a player in a jump: reads the lists of commands by the jump's part and way */
void cmd_jump( void )
{
	switch( cmd_info->jump_part ) {
	case JP_START :
		if( hist_trg( 1 ) ) cmd_list_read( CMD_LIST_JUMP_START ) ;
		break ;
	case JP_UP :
	case JP_DOWN :
		switch( cmd_info->jump_way ) {
		case JW_FRONT :
			cmd_list_read( CMD_LIST_JUMP_FRONT ) ;
			break ;
		case JW_UP :
			cmd_list_read( CMD_LIST_JUMP ) ;
			break ;
		case JW_BACK :
			cmd_list_read( CMD_LIST_JUMP_BACK ) ;
			break ;
		}
		break ;
	case JP_LAND :
		break ;
	}
	cmd_queue_next() ;
}

/* a player lying down: once the wait is over, the moves to get up with */
void cmd_down( void )
{
	Uint8 trg, lever, no ;

	if( cmd_info->act != act_old[cmd_pl] ) {
		cmd_wait_set() ;
		down_keys[cmd_pl] = 0 ;
		down_max[cmd_pl] = 180 ;
	}
	switch( down_step[cmd_pl] ) {
	case DOWN_STEP_WAIT :
		down_wait() ;
		if( cmd_wait[cmd_pl] > 0 ) break ;
		if( tag_throw_on[cmd_opp] != TAG_THROW_WITH ) {
			down_step[cmd_pl] = DOWN_STEP_GETUP ;
			down_cnt[cmd_pl] = 20 ;
		}
		break ;
	case DOWN_STEP_GETUP :
		if( hist_trg( 1 ) ) {
			if( cmd_info->face_down == 0 ) {
				if( cmd_info->view_side == DIR_HEAD ) cmd_list_read( CMD_LIST_DOWN ) ;
				else cmd_list_read( CMD_LIST_DOWN_SIDE ) ;
			} else {
				if( cmd_info->view_side == DIR_HEAD ) cmd_list_read( CMD_LIST_DOWN_FACE ) ;
				else cmd_list_read( CMD_LIST_DOWN_FACE_SIDE ) ;
			}
		}
		cmd_queue_next() ;
		if( cmd_move == MOVE_NONE ) {
			trg = hist_trg( 1 ) & CMD_BUTTON ;
			if( trg != 0 ) {
				lever = hist_on( 1 ) & CMD_LEVER ;
				if( cam_side_now ^ cmd_pl ) lever = LEVER_TURN( lever ) ;
				if( trg & CMD_B1 ) {
					if( lever & CMD_RIGHT ) no = GETUP_FRONT ;
					else if( lever & CMD_LEFT ) no = GETUP_BACK ;
					else if( lever & CMD_UP ) no = GETUP_UP ;
					else if( lever & CMD_DOWN ) no = GETUP_DOWN ;
					else no = GETUP_PLACE ;
				} else {
					if( lever & CMD_RIGHT ) no = GETUP_FRONT ;
					else if( lever & CMD_LEFT ) no = GETUP_BACK ;
					else no = GETUP_PLACE ;
				}
				cmd_info->move_next = getup_move_get( cmd_pl, no ) ;
			} else {
				if( game_hold == 0 ) down_cnt[cmd_pl] -- ;
				if( down_cnt[cmd_pl] < 0 ) down_move_set() ;
			}
		}
		break ;
	}
}

/* getting up with no button: by the lever alone */
void down_move_set( void )
{
	Uint8 lever, no ;

	lever = cmd_hist->rec[cmd_hist->no].on & CMD_LEVER ;
	if( cam_side_now ^ cmd_pl ) lever = LEVER_TURN( lever ) ;
	if( lever & CMD_RIGHT ) no = GETUP_FRONT ;
	else if( lever & CMD_LEFT ) no = GETUP_BACK ;
	else no = GETUP_PLACE ;
	cmd_info->move_next = getup_move_get( cmd_pl, no ) ;
}

/* a player getting up, any way but to the back: a button gives an attack */
void cmd_getup( void )
{
	Uint8 dir ;

	dir = getup_dir_get( cmd_info->move ) ;
	if( dir != GETUP_NONE ) {
		if( dir != GETUP_BACK ) {
			if( act_last[cmd_pl] != ACT_DOWN ) return ;
			if( hist_trg( 1 ) & CMD_BUTTON ) {
				if( cmd_info->move_next != MOVE_NONE ) cmd_info->move_next = MOVE_NONE ;
				cmd_list_read( CMD_LIST_GETUP ) ;
			}
		}
	}
}

/* counts the wait lying down, faster as the lever and buttons are worked */
void down_wait( void )
{
	if( game_hold == 0 ) cmd_wait[cmd_pl] -- ;
	if( ( cmd_wait[cmd_pl] & down_keys[cmd_pl] ) == 0 ) {
		cmd_wait[cmd_pl] = 1 ;
		if( game_hold == 0 ) down_max[cmd_pl] -- ;
		if( down_max[cmd_pl] == 0 ) cmd_wait[cmd_pl] = 0 ;
	}
	if( cmd_hist->rec[cmd_hist->no].frames == 1 ) {
		cmd_wait[cmd_pl] -= 4 ;
		down_keys[cmd_pl] ++ ;
	}
	if( cmd_wait[cmd_pl] < 0 ) cmd_wait[cmd_pl] = 0 ;
}

/* the speed the player's move is played at, raised by working the lever and buttons */
void cmd_speed( void )
{
	if( cmd_info->hit == 1 ) mash_speed[cmd_pl] = 1.0F ;
	if( game_hold == 0 ) {
		if( cmd_hist->rec[cmd_hist->no].frames == 1 ) {
			mash_speed[cmd_pl] += 0.03F ;
			if( mash_speed[cmd_pl] > 2.0F ) ;		/* no limit set */
		} else {
			mash_speed[cmd_pl] -= 0.01F ;
			if( mash_speed[cmd_pl] < 1.0F ) mash_speed[cmd_pl] = 1.0F ;
		}
	}
	cmd_info->speed = mash_speed[cmd_pl] ;
}

void guard_trg_init( void )
{
	GUARD_TRG *p ;

	p = &guard_trg[cmd_pl] ;
	p->guard = 0 ;
	p->time = 0 ;
	p->wait = 0 ;
}

/* a push of the lever down or away guards for some frames; another push within fifteen frames starts no new
   guard */
void guard_trg_main( void )
{
	GUARD_TRG *p ;
	Uint8 lever ;

	p = &guard_trg[cmd_pl] ;
	lever = hist_trg2( 1 ) & CMD_LEVER ;
	if( cmd_pl ^ cam_side_now ) lever = LEVER_TURN( lever ) ;
	if( lever == CMD_DOWN || lever == CMD_LEFT || lever == ( CMD_LEFT | CMD_DOWN ) ) {
		if( p->wait > 0 ) cmd_info->guard = 0 ;
		else {
			if( lever & CMD_DOWN ) p->guard = GUARD_CROUCH ;
			else p->guard = GUARD_STAND ;
			p->time = 10 ;
		}
		p->wait = 15 ;
	}
	if( p->time >= 0 && !game_hold ) {
		cmd_info->guard = p->guard ;
		p->time -- ;
	} else cmd_info->guard = 0 ;
	if( p->wait > 0 && game_hold == 0 ) p->wait -- ;
}

/* sets *guard by the lever held back or down, and by the moves that guard */
void guard_set( void )
{
	Uint8 *guard ;
	Uint8 lever ;
	Uint16 move ;

	guard = &cmd_info->guard ;
	if( cmd_back[cmd_pl] == 0 ) {
		lever = cmd_hist->rec[cmd_hist->no].on & CMD_LEVER ;
		if( ( cmd_pl ^ cam_side_now ) == 0 ) {
			if( lever == CMD_LEFT || lever == ( CMD_LEFT | CMD_UP ) ) *guard = GUARD_STAND ;
			else if( lever == ( CMD_LEFT | CMD_DOWN ) ) *guard = GUARD_CROUCH ;
			else if( lever == CMD_DOWN ) *guard = GUARD_CROUCH ;
		} else {
			if( lever == CMD_RIGHT || lever == ( CMD_RIGHT | CMD_UP ) ) *guard = GUARD_STAND ;
			else if( lever == ( CMD_RIGHT | CMD_DOWN ) ) *guard = GUARD_CROUCH ;
			else if( lever == CMD_DOWN ) *guard = GUARD_CROUCH ;
		}
		move = cmd_info->move ;
		if( move == MOVE_GUARD ) *guard = GUARD_STAND ;
		else if( move == MOVE_GUARD_LOW ) *guard = GUARD_CROUCH ;
		else if( move == MOVE_BACK_GUARD && move_time[cmd_pl] > 7 ) *guard = GUARD_STAND ;
		else if( move == MOVE_BACK_GUARD_LOW && move_time[cmd_pl] > 7 ) *guard = GUARD_CROUCH ;
		else if( cmd_info->chr == HELENA && move == HELENA_GUARD && move_time[cmd_pl] > 5 ) *guard = GUARD_STAND ;
		else if( cmd_info->chr == HELENA && move == HELENA_EVADE_IN && move_time[cmd_pl] > 0 ) *guard = GUARD_CROUCH ;
		if( *guard == 0 ) {
			move = cmd_info->move_next ;
			if( move == MOVE_GUARD ) *guard = GUARD_STAND ;
			else if( move == MOVE_GUARD_LOW ) *guard = GUARD_CROUCH ;
		}
	}
}

/* the lever and buttons held n frames ago */
Uint8 hist_on( Sint16 n )
{
	Uint8 no ;

	no = cmd_hist->no ;
	while( n >= cmd_hist->rec[no].frames ) {
		n -= cmd_hist->rec[no].frames ;
		no = HIST_NEXT( no ) ;
	}
	return cmd_hist->rec[no].on ;
}

/* the buttons pressed, and the lever pushed, n frames ago */
Uint8 hist_trg( Sint16 n )
{
	Uint8 no ;

	no = cmd_hist->no ;
	while( n >= cmd_hist->rec[no].frames ) {
		n -= cmd_hist->rec[no].frames ;
		no = HIST_NEXT( no ) ;
	}
	if( cmd_hist->rec[no].frames - n == 1 ) return cmd_hist->rec[no].trg ;
	return 0 ;
}

/* hist_trg, with the buttons and lever of the change after it too, if this one lasted a single frame */
Uint8 hist_trg2( Sint16 n )
{
	Uint8 no ;

	no = cmd_hist->no ;
	while( n >= cmd_hist->rec[no].frames ) {
		n -= cmd_hist->rec[no].frames ;
		no = HIST_NEXT( no ) ;
	}
	if( cmd_hist->rec[no].frames - n == 1 ) {
		if( cmd_hist->rec[no].frames == 1 ) {
			return cmd_hist->rec[no].trg | cmd_hist->rec[( no + 1 ) & ( KEY_HIST_MAX - 1 )].trg ;
		}
		return cmd_hist->rec[no].trg ;
	}
	return 0 ;
}

/* the player's own command list no, and if that gives no move, the one all characters have */
void cmd_list_read( Sint32 no )
{
	Uint8 n ;
	Uint8 ***lists ;
	Uint8 **list ;

	cmd_list_no = no ;
	cmd_list_kind = 0 ;
	cmd_list_common = 0 ;
	if( hist_past_on == 1 ) n = hist_past ;
	else n = 1 ;
	lists = slot_get( cmd_pl, MD_COMMAND ) ;
	list = lists[no] ;
	cmd_read( n, list ) ;
	if( cmd_move == MOVE_NONE ) {
		cmd_list_common = 1 ;
		cmd_read( n, cmd_list_tbl[no] ) ;
	}
}

/* the player's own lists only: no of the first kind (0 for none), then no2 of the second */
void cmd_list_read2( Sint32 no, Sint32 no2 )
{
	Uint8 n ;
	Uint8 ***lists ;
	Uint8 **list ;

	cmd_list_no = no ;
	cmd_list_kind = 1 ;
	cmd_list_common = 0 ;
	if( hist_past_on == 1 ) n = hist_past ;
	else n = 1 ;
	lists = slot_get( cmd_pl, MD_COMMAND ) ;
	if( no ) {
		list = lists[no] ;
		cmd_read( n, list ) ;
	}
	if( cmd_move == MOVE_NONE ) {
		cmd_list_common = 1 ;
		list = ( lists + no2 )[CMD_LIST_STANCE] ;
		cmd_read( n, list ) ;
	}
}

/* cmd_list_read with the other player's character's list no */
void cmd_list_read_opp( Sint32 no )
{
	Uint8 n ;
	Uint8 ***lists ;
	Uint8 **list ;

	cmd_list_no = no ;
	cmd_list_kind = 2 ;
	cmd_list_common = 0 ;
	if( hist_past_on == 1 ) n = hist_past ;
	else n = 1 ;
	lists = slot_get( cmd_opp, MD_COMMAND ) ;
	list = lists[no] ;
	cmd_read( n, list ) ;
	if( cmd_move == MOVE_NONE ) {
		cmd_list_common = 1 ;
		cmd_read( n, cmd_list_tbl[no] ) ;
	}
}

/* Finds the first command of a list that the history n frames ago ends with, and puts its move
   with those waiting. Each command is read from its end. */
void cmd_read( Uint8 n, Uint8 **list )
{
	CMD_READ work ;
	CMD_READ *cr ;
	Sint32 i ;
	Sint32 move ;

	cr = &work ;
	i = 0 ;
	cr->p = list[i] ;
	cr->ng = 0 ;
	cr->ok = 0 ;
	cr->time = 0 ;
	cr->past = 0 ;
	cr->rest = 0 ;
	cr->used = 0 ;
	cr->no = cmd_hist->no ;
	cr->next = HIST_NEXT( cr->no ) ;
	cr_skip( n, cr ) ;
	cr->past0 = cr->past ;
	cr->rest0 = cr->rest ;
	cr->no0 = cr->no ;
	cr->next0 = cr->next ;
	while( cr->p ) {
		switch( *cr->p -- ) {
		case CC_TIME :
			cr_time( cr ) ;
			break ;
		case CC_WAIT :
			cr_wait( cr ) ;
			break ;
		case CC_TRG_SAME :
			cr_trg_same( cr ) ;
			break ;
		case CC_TRG_ANY :
			cr_trg_any( cr ) ;
			break ;
		case CC_ON_SAME :
			cr_on_same( cr ) ;
			break ;
		case CC_ON_ANY :
			cr_on_any( cr ) ;
			break ;
		case CC_LONG_SAME :
			cr_long_same( cr ) ;
			break ;
		case CC_LONG_ALL :
			cr_long_all( cr ) ;
			break ;
		case CC_TRG_NEXT :
			cr_trg_next( cr ) ;
			break ;
		case CC_TRG_NEXT_ALL :
			cr_trg_next_all( cr ) ;
			break ;
		case CC_ON_NEXT :
			cr_on_next( cr ) ;
			break ;
		case CC_ON_NEXT_ALL :
			cr_on_next_all( cr ) ;
			break ;
		case CC_PUSH_SAME :
			cr_push_same( cr ) ;
			break ;
		case CC_TRG_NOT :
			cr_trg_not( cr ) ;
			break ;
		case CC_TRG_NOT_ALL :
			cr_trg_not_all( cr ) ;
			break ;
		case CC_PUSH_NEXT :
			cr_push_next( cr ) ;
			break ;
		case CC_REQ_TIME :
			cr_req_time( cr ) ;
			break ;
		case CC_REQ :
			cr_req( cr ) ;
			break ;
		case CC_MOVE_TIME :
			cr_move_time( cr ) ;
			break ;
		case CC_MOVE_NOT :
			cr_move_not( cr ) ;
			break ;
		case CC_MOVE :
			cr_move( cr ) ;
			break ;
		case CC_OPP_MOVE_TIME :
			cr_opp_move_time( cr ) ;
			break ;
		case CC_OPP_ACT_TIME :
			cr_opp_act_time( cr ) ;
			break ;
		case CC_NG :
			cr_ng( cr ) ;
			break ;
		case CC_BACK_CK :
			cr_back_ck( cr ) ;
			break ;
		case CC_CROUCH_CK :
			cr_crouch_ck( cr ) ;
			break ;
		case CC_CROUCH_NOT :
			cr_crouch_not( cr ) ;
			break ;
		case CC_STAT_CK :
			cr_stat_ck( cr ) ;
			break ;
		case CC_FRAME_CK :
			cr_frame_ck( cr ) ;
			break ;
		case CC_OPP_DOWN_CK :
			cr_opp_down_ck( cr ) ;
			break ;
		case CC_NOP1 :
			break ;
		case CC_TURN_SET :
			cr_turn_set( cr ) ;
			break ;
		case CC_NOP2 :
			break ;
		case CC_END :
			cr_end( cr ) ;
			break ;
		case CC_FRONT_CK :
			cr_front_ck( cr ) ;
			break ;
		case CC_SIDE_CK :
			cr_side_ck( cr ) ;
			break ;
		case CC_SIDE_NOT :
			cr_side_not( cr ) ;
			break ;
		case CC_OPP_HIGH :
			cr_opp_high( cr ) ;
			break ;
		case CC_TAG_CK :
			cr_tag_ck( cr ) ;
			break ;
		case CC_DOWN_ATT_CK :
			cr_down_att_ck( cr ) ;
			break ;
		case CC_TAG_CK2 :
			cr_tag_ck2( cr ) ;
			break ;
		case CC_GENFU_CK :
			cr_genfu_ck( cr ) ;
			break ;
		case CC_TAG_CK3 :
			cr_tag_ck3( cr ) ;
			break ;
		case CC_OPP_CHR_MOVE :
			cr_opp_chr_move( cr ) ;
			break ;
		}
		if( cr->ng == 1 ) {
next :
			i ++ ;
			cr->p = list[i] ;
			cr->ng = 0 ;
			cr->time = 0 ;
			cr->past = cr->past0 ;
			cr->rest = cr->rest0 ;
			cr->no = cr->no0 ;
			cr->next = cr->next0 ;
			cr->used = 0 ;
		} else if( cr->ok == 1 ) {
			if( cmd_first && move_time_old[cmd_pl] < cr->past &&
				( act_last[cmd_pl] == ACT_HIT || act_last[cmd_pl] == ACT_STUN || act_last[cmd_pl] == ACT_GUARD ) ) {
				cmd_move = MOVE_NONE ;
				cr->ok = 0 ;
				goto next ;
			}
			/* these two are not for a command to ask for */
			if( cmd_move == 0xBD || cmd_move == 0xBE ) cmd_move = MOVE_NONE ;
			move = cmd_move ;
			if( free_way[cmd_pl] == 1 && move >= MOVE_JUMP_FRONT && move <= MOVE_JUMP_BACK ) cmd_move = MOVE_NONE ;
			cmd_queue_add() ;
			break ;
		}
	}
}

/* a command's lever and buttons as the player's side sees them */
Uint8 cmd_turn( Uint8 a )
{
	if( cmd_mirror[cmd_pl] == 1 ) {
		return LEVER_TURN( a ) ;
	}
	return a ;
}

/* one frame answers for the lever once and for the buttons once: asked again, the reading goes a frame back */
void cr_use( Uint8 a, CMD_READ *cr )
{
	Uint8 kind ;

	if( a & CMD_BUTTON ) kind = CR_BUTTON ;
	else kind = CR_LEVER ;
	if( cr->used & kind ) {
		cr_back( 1, cr ) ;
		cr->used = 0 ;
	}
	cr->used |= kind ;
}

Uint8 cr_on( CMD_READ *cr )
{
	return cmd_hist->rec[cr->no].on ;
}

Uint8 cr_trg( CMD_READ *cr )
{
	cr_hold_end( cr ) ;
	return cmd_hist->rec[cr->no].trg ;
}

Uint8 cr_trg2( CMD_READ *cr )
{
	KEY_HIST *hist ;

	cr_hold_end( cr ) ;
	hist = cmd_hist ;
	if( hist->rec[cr->no].frames == 1 ) {
		return hist->rec[cr->no].trg | hist->rec[( cr->no + 1 ) & ( KEY_HIST_MAX - 1 )].trg ;
	}
	if( hist->rec[cr->next].frames == 1 ) {
		return hist->rec[cr->no].trg | hist->rec[cr->next].trg ;
	}
	return ( hist->rec[cr->no].on ^ hist->rec[cr->next].on ) & hist->rec[cr->no].on ;
}

/* goes back to the last frame of the change before */
void cr_prev( CMD_READ *cr )
{
	Sint16 n ;

	n = cmd_hist->rec[cr->no].frames - cr->rest ;
	cr->time -= n ;
	if( cr->time < 0 ) {
		cr->ng = 1 ;
		return ;
	}
	cr->past += n ;
	cr->rest = 0 ;
	cr->no = cr->next ;
	cr->next = HIST_NEXT( cr->next ) ;
}

/* goes n frames back, out of the time left */
void cr_back( Sint16 n, CMD_READ *cr )
{
	cr->time -= n ;
	if( cr->time < 0 ) {
		cr->ng = 1 ;
		return ;
	}
	cr->past += n ;
	cr->rest += n ;
	while( cr->rest >= cmd_hist->rec[cr->no].frames ) {
		cr->rest -= cmd_hist->rec[cr->no].frames ;
		cr->no = cr->next ;
		cr->next = HIST_NEXT( cr->next ) ;
	}
}

/* goes n frames back, whatever the time left */
void cr_skip( Sint16 n, CMD_READ *cr )
{
	cr->past += n ;
	cr->rest += n ;
	while( cr->rest >= cmd_hist->rec[cr->no].frames ) {
		cr->rest -= cmd_hist->rec[cr->no].frames ;
		cr->no = cr->next ;
		cr->next = HIST_NEXT( cr->next ) ;
	}
}

/* goes back to the frame this change came in */
void cr_hold_end( CMD_READ *cr )
{
	Sint16 n ;

	n = cmd_hist->rec[cr->no].frames - cr->rest ;
	if( n != 1 ) {
		cr->time -= n - 1 ;
		if( cr->time < 0 ) {
			cr->ng = 1 ;
			return ;
		}
		cr->past += n - 1 ;
		cr->rest = cmd_hist->rec[cr->no].frames - 1 ;
	}
}

/* what each code of a command does */
void cr_time( CMD_READ *cr )
{
	cr->time = *cr->p -- ;
}

void cr_wait( CMD_READ *cr )
{
	Uint8 n ;

	n = *cr->p -- ;
	cr_back( n, cr ) ;
}

void cr_trg_same( CMD_READ *cr )
{
	Uint8 key ;

	key = cmd_turn( *cr->p -- ) ;
	cr_use( key, cr ) ;
	if( key & CMD_BUTTON ) {
		while( cr->ng != 1 && ( cr_trg( cr ) & CMD_BUTTON ) != key ) cr_prev( cr ) ;
	} else {
		while( cr->ng != 1 && ( cr_trg( cr ) & CMD_LEVER ) != key ) cr_prev( cr ) ;
	}
}

void cr_trg_any( CMD_READ *cr )
{
	Uint8 key ;

	key = cmd_turn( *cr->p -- ) ;
	cr_use( key, cr ) ;
	while( cr->ng != 1 && !( cr_trg( cr ) & key ) ) cr_prev( cr ) ;
}

void cr_on_same( CMD_READ *cr )
{
	Uint8 key ;

	key = cmd_turn( *cr->p -- ) ;
	cr_use( key, cr ) ;
	if( key & CMD_BUTTON ) {
		while( cr->ng != 1 && ( cr_on( cr ) & CMD_BUTTON ) != key ) cr_prev( cr ) ;
	} else {
		while( cr->ng != 1 && ( cr_on( cr ) & CMD_LEVER ) != key ) cr_prev( cr ) ;
	}
}

void cr_on_any( CMD_READ *cr )
{
	Uint8 key ;

	key = cmd_turn( *cr->p -- ) ;
	cr_use( key, cr ) ;
	while( cr->ng != 1 && !( cr_on( cr ) & key ) ) cr_prev( cr ) ;
}

/* these pressed together, a frame apart at most; with bit 3, only buttons, and the lever must be free now */
void cr_push_same( CMD_READ *cr )
{
	Uint8 key, mask ;

	key = cmd_turn( *cr->p -- ) ;
	if( key & 8 ) {
		if( hist_on( 1 ) & CMD_LEVER ) {
			cr->ng = 1 ;
			return ;
		}
		key = key & 7 ;
		mask = CMD_BUTTON ;
	} else if( key & CMD_BUTTON ) mask = CMD_BUTTON ;
	else mask = CMD_LEVER ;
	cr_use( key, cr ) ;
	while( cr->ng != 1 && ( cr_trg2( cr ) & mask ) != key ) cr_prev( cr ) ;
}

/* the lever held this way for so many frames */
void cr_long_same( CMD_READ *cr )
{
	Uint8 key, n, no ;
	Sint16 len ;

	key = cmd_turn( *cr->p -- ) ;
	n = *cr->p -- ;
	cr_use( key, cr ) ;
	if( key & CMD_BUTTON ) {
		while( cr->ng != 1 && ( cr_on( cr ) & CMD_BUTTON ) != key ) cr_prev( cr ) ;
	} else {
		while( cr->ng != 1 && ( cr_on( cr ) & CMD_LEVER ) != key ) cr_prev( cr ) ;
	}
	if( cr->ng == 1 ) return ;
	no = HIST_NEXT( cr->no ) ;
	len = cmd_hist->rec[cr->no].frames - cr->rest ;
	while( ( cmd_hist->rec[no].on & CMD_LEVER ) == key ) {
		len += cmd_hist->rec[no].frames ;
		no = HIST_NEXT( no ) ;
	}
	if( len < n ) cr->ng = 1 ;
	else cr_skip( n, cr ) ;
}

void cr_long_all( CMD_READ *cr )
{
	Uint8 key, n, no ;
	Sint16 len ;

	key = cmd_turn( *cr->p -- ) ;
	n = *cr->p -- ;
	cr_use( key, cr ) ;
	while( cr->ng != 1 && ( cr_on( cr ) & key ) != key ) cr_prev( cr ) ;
	if( cr->ng == 1 ) return ;
	no = HIST_NEXT( cr->no ) ;
	len = cmd_hist->rec[cr->no].frames - cr->rest ;
	while( ( cmd_hist->rec[no].on & CMD_LEVER ) == key ) {
		len += cmd_hist->rec[no].frames ;
		no = HIST_NEXT( no ) ;
	}
	if( len < n ) cr->ng = 1 ;
	else cr_skip( n, cr ) ;
}

/* the tests above, where any other lever or button in between fails */
void cr_trg_next( CMD_READ *cr )
{
	Uint8 key, now ;

	key = cmd_turn( *cr->p -- ) ;
	cr_use( key, cr ) ;
	if( key & CMD_BUTTON ) {
		now = cr_trg( cr ) & CMD_BUTTON ;
		while( cr->ng != 1 && now != key ) {
			if( now ) {
				cr->ng = 1 ;
				return ;
			}
			cr_prev( cr ) ;
			now = cr_trg( cr ) & CMD_BUTTON ;
		}
	} else {
		now = cr_trg( cr ) & CMD_LEVER ;
		while( cr->ng != 1 && now != key ) {
			if( now ) {
				cr->ng = 1 ;
				return ;
			}
			cr_prev( cr ) ;
			now = cr_trg( cr ) & CMD_LEVER ;
		}
	}
}

void cr_trg_next_all( CMD_READ *cr )
{
	Uint8 key, now, mask ;

	key = cmd_turn( *cr->p -- ) ;
	if( key & CMD_BUTTON ) mask = CMD_BUTTON ;
	else mask = CMD_LEVER ;
	cr_use( key, cr ) ;
	now = cr_trg( cr ) & mask ;
	while( cr->ng != 1 && ( now & key ) != key ) {
		if( now ) {
			cr->ng = 1 ;
			return ;
		}
		cr_prev( cr ) ;
		now = cr_trg( cr ) & mask ;
	}
}

void cr_on_next( CMD_READ *cr )
{
	Uint8 key, now ;

	key = cmd_turn( *cr->p -- ) ;
	cr_use( key, cr ) ;
	if( key & CMD_BUTTON ) {
		now = cr_on( cr ) & CMD_BUTTON ;
		while( cr->ng != 1 && now != key ) {
			if( now ) {
				cr->ng = 1 ;
				return ;
			}
			cr_prev( cr ) ;
			now = cr_on( cr ) & CMD_BUTTON ;
		}
	} else {
		now = cr_on( cr ) & CMD_LEVER ;
		while( cr->ng != 1 && now != key ) {
			if( now ) {
				cr->ng = 1 ;
				return ;
			}
			cr_prev( cr ) ;
			now = cr_on( cr ) & CMD_LEVER ;
		}
	}
}

void cr_on_next_all( CMD_READ *cr )
{
	Uint8 key, now ;

	key = cmd_turn( *cr->p -- ) ;
	cr_use( key, cr ) ;
	now = cr_on( cr ) ;
	while( cr->ng != 1 && ( now & key ) != key ) {
		if( now ) {
			cr->ng = 1 ;
			return ;
		}
		cr_prev( cr ) ;
		now = cr_on( cr ) ;
	}
}

/* the lever pushed this way, found before any push that way as the history is read back */
void cr_trg_not( CMD_READ *cr )
{
	Uint8 key, not, now ;

	key = cmd_turn( *cr->p -- ) & CMD_LEVER ;
	not = cmd_turn( *cr->p -- ) & CMD_LEVER ;
	cr_use( key, cr ) ;
	now = cr_trg( cr ) & CMD_LEVER ;
	while( cr->ng != 1 && now != key ) {
		if( now == not ) {
			cr->ng = 1 ;
			return ;
		}
		cr_prev( cr ) ;
		now = cr_trg( cr ) & CMD_LEVER ;
	}
}

void cr_trg_not_all( CMD_READ *cr )
{
	Uint8 key, not, now ;

	key = cmd_turn( *cr->p -- ) & CMD_LEVER ;
	not = cmd_turn( *cr->p -- ) & CMD_LEVER ;
	cr_use( key, cr ) ;
	now = cr_trg( cr ) & CMD_LEVER ;
	while( cr->ng != 1 && now != key ) {
		if( ( now & not ) == not ) {
			cr->ng = 1 ;
			return ;
		}
		cr_prev( cr ) ;
		now = cr_trg( cr ) & CMD_LEVER ;
	}
}

void cr_push_next( CMD_READ *cr )
{
	Uint8 key, now, mask ;

	key = cmd_turn( *cr->p -- ) ;
	if( key & 8 ) {
		key &= ~8 ;
		mask = 0 ;
	} else if( key & CMD_BUTTON ) mask = CMD_BUTTON ;
	else mask = CMD_LEVER ;
	cr_use( key, cr ) ;
	now = cr_trg2( cr ) & mask ;
	while( cr->ng != 1 && now != key ) {
		if( now ) {
			cr->ng = 1 ;
			break ;
		}
		cr_prev( cr ) ;
		now = cr_trg2( cr ) & mask ;
	}
}

/* the last move asked for, in the time left */
void cr_req_time( CMD_READ *cr )
{
	Uint16 move ;

	move = *cr->p -- << 8 ;
	move |= *cr->p -- ;
	if( cmd_req_old[cmd_pl] != move || cmd_req_time[cmd_pl] > cr->past + cr->time
			|| cmd_req_time[cmd_pl] < cr->past ) cr->ng = 1 ;
}

void cr_req( CMD_READ *cr )
{
	Uint16 move ;

	move = *cr->p -- << 8 ;
	move |= *cr->p -- ;
	if( move != cmd_req_old[cmd_pl] ) cr->ng = 1 ;
}

/* the move being played, in the time left */
void cr_move_time( CMD_READ *cr )
{
	Uint16 move ;

	move = *cr->p -- << 8 ;
	move |= *cr->p -- ;
	if( move_now[cmd_pl] != move || cmd_info->move != move || cmd_info->move_next != MOVE_NONE
			|| move_time[cmd_pl] > cr->past + cr->time || move_time[cmd_pl] < cr->past ) cr->ng = 1 ;
}

/* fails if this move is played now or comes next */
void cr_move_not( CMD_READ *cr )
{
	Uint16 move ;

	move = *cr->p -- << 8 ;
	move |= *cr->p -- ;
	if( move_now[cmd_pl] == move || cmd_info->move == move || move_next_old[cmd_pl] == move
			|| cmd_info->move_next != MOVE_NONE ) cr->ng = 1 ;
}

void cr_move( CMD_READ *cr )
{
	Uint16 move ;

	move = *cr->p -- << 8 ;
	move |= *cr->p -- ;
	if( cmd_info->move != move ) cr->ng = 1 ;
}

/* the other player's move, in the time left */
void cr_opp_move_time( CMD_READ *cr )
{
	Uint16 move ;

	move = *cr->p -- << 8 ;
	move |= *cr->p -- ;
	if( move_now[cmd_opp] != move || cmd_opp_info->move != move
			|| cmd_info->move_next != MOVE_NONE || move_time[cmd_opp] > cr->past + cr->time
			|| move_time[cmd_opp] < cr->past ) cr->ng = 1 ;
}

/* the same, of this character's data */
void cr_opp_chr_move( CMD_READ *cr )
{
	Uint8 chr ;
	Uint16 move ;
	Uint8 opp_chr ;

	chr = *cr->p -- ;
	move = *cr->p -- << 8 ;
	move |= *cr->p -- ;
	if( cmd_opp_info->move_from == 0 ) opp_chr = cmd_opp_info->chr ;
	else if( cmd_info->slot != opp_slot[cmd_opp] ) {
		opp_chr = team_chr[cmd_pl][opp_slot[cmd_opp] >> 1] ;
	} else opp_chr = cmd_info->chr ;
	if( move_now[cmd_opp] != move || opp_chr != chr || cmd_opp_info->move != move
			|| cmd_info->move_next != MOVE_NONE || move_time[cmd_opp] > cr->past + cr->time
			|| move_time[cmd_opp] < cr->past ) cr->ng = 1 ;
}

/* what the other player is doing, in the time left */
void cr_opp_act_time( CMD_READ *cr )
{
	Uint8 act ;

	act = *cr->p -- ;
	if( cmd_opp_info->act != act || move_time[cmd_opp] > cr->past + cr->time
			|| move_time[cmd_opp] < cr->past ) cr->ng = 1 ;
}

/* the other player this much higher, in tenths */
void cr_opp_high( CMD_READ *cr )
{
	Float y ;

	y = *cr->p -- ;
	if( !( body_front[cmd_opp].y - body_front[cmd_pl].y > y * 0.1F )
			|| move_time[cmd_opp] > cr->past + cr->time || move_time[cmd_opp] < cr->past ) cr->ng = 1 ;
	unk_0C252E60 = y * 0.1F ;
	front_y = body_front[cmd_opp].y - body_front[cmd_pl].y ;
}

/* never */
void cr_ng( CMD_READ *cr )
{
	cr->p -= 2 ;
	cr->ng = 1 ;
	return ;
}

/* the back turned */
void cr_back_ck( CMD_READ *cr )
{
	if( cmd_back[cmd_pl] == 0 ) cr->ng = 1 ;
}

/* and not */
void cr_front_ck( CMD_READ *cr )
{
	if( cmd_back[cmd_pl] == 1 || cmd_info->move == MOVE_BACK_GUARD || cmd_info->move == MOVE_BACK_GUARD_LOW ) cr->ng = 1 ;
}

/* the player walks the free way */
void cr_side_ck( CMD_READ *cr )
{
	if( free_way[cmd_pl] == 0 ) cr->ng = 1 ;
}

/* the player doesn't walk it, nor is about to */
void cr_side_not( CMD_READ *cr )
{
	Sint32 i ;

	if( free_way[cmd_pl] != 0 || MOVE_IS_FREE_WAY( cmd_info->move_next )
			|| MOVE_IS_FREE_WAY( cmd_info->move ) ) {
		cr->ng = 1 ;
		return ;
	}
	for( i = cmd_queue_num[cmd_pl] - 1 ; i >= 0 ; i -- ) {
		if( MOVE_IS_FREE_WAY( cmd_queue[cmd_pl][i] ) ) {
			cr->ng = 1 ;
			return ;
		}
	}
}

void cr_tag_ck( CMD_READ *cr )
{
	if( tag_throw_ck( cmd_pl ) == 0 ) cr->ng = 1 ;
}

void cr_tag_ck2( CMD_READ *cr )
{
	if( tag_throw_ck2( cmd_pl ) == 0 ) cr->ng = 1 ;
}

void cr_tag_ck3( CMD_READ *cr )
{
	if( tag_throw_ck3( cmd_pl ) == 0 ) cr->ng = 1 ;
}

/* Gen Fu in his second dress, once in his data's life */
void cr_genfu_ck( CMD_READ *cr )
{
	if( cmd_info->chr != GENFU || cmd_info->costume != 1 || hang_off[cmd_info->slot] != 0 ) cr->ng = 1 ;
}

void cr_down_att_ck( CMD_READ *cr )
{
	if( cmd_info->act != ACT_DOWN_ATT ) cr->ng = 1 ;
}

void cr_crouch_ck( CMD_READ *cr )
{
	if( pl_info[cmd_pl].crouch != 1 && crouch_time[cmd_pl] > cr->past + cr->time ) cr->ng = 1 ;
}

void cr_crouch_not( CMD_READ *cr )
{
	if( pl_info[cmd_pl].crouch != 0 && crouch_time[cmd_pl] > cr->past + cr->time ) cr->ng = 1 ;
}

void cr_stat_ck( CMD_READ *cr )
{
	if( cmd_info->move_stat != MV_CANCEL || cmd_info->move_next != MOVE_NONE ) cr->ng = 1 ;
}

/* the move so many to so many frames in */
void cr_frame_ck( CMD_READ *cr )
{
	Uint16 lo, hi ;

	lo = *cr->p -- ;
	hi = *cr->p -- ;
	if( move_time[cmd_pl] < lo || move_time[cmd_pl] > hi ) cr->ng = 1 ;
}

void cr_opp_down_ck( CMD_READ *cr )
{
	if( cmd_opp_info->lying == 0 && ( cmd_opp_info->life != 0 || cmd_opp_info->act != ACT_DOWN ) ) {
		cr->ng = 1 ;
	}
}

/* which way to turn, by the lever, and with none by where the other player is */
void cr_turn_set( CMD_READ *cr )
{
	Uint8 lever ;

	lever = hist_on( 1 ) & CMD_LEVER ;
	if( lever & CMD_DOWN ) {
		if( ( ( cmd_info->dir - cam_ang_y + DEG( 90 ) ) & 0xFFFF ) < DEG( 180 ) ) cmd_info->turn_way = 1 ;
		else cmd_info->turn_way = 0 ;
	} else if( lever & CMD_UP ) {
		if( ( ( cmd_info->dir - cam_ang_y + DEG( 90 ) ) & 0xFFFF ) < DEG( 180 ) ) cmd_info->turn_way = 0 ;
		else cmd_info->turn_way = 1 ;
	} else if( lever & CMD_LEFT ) {
		if( ( ( cmd_info->dir - cam_ang_y ) & 0xFFFF ) < DEG( 180 ) ) cmd_info->turn_way = 0 ;
		else cmd_info->turn_way = 1 ;
	} else if( lever & CMD_RIGHT ) {
		if( ( ( cmd_info->dir - cam_ang_y ) & 0xFFFF ) < DEG( 180 ) ) cmd_info->turn_way = 1 ;
		else cmd_info->turn_way = 0 ;
	} else turn_opp_set() ;
	cr->p -- ;
}

void turn_opp_set( void )
{
	if( ( ( turn_ang( cmd_pl ) - cmd_info->dir ) & 0xFFFF ) < DEG( 180 ) ) cmd_info->turn_way = 0 ;
	else cmd_info->turn_way = 1 ;
}

/* the command's move, at its end */
void cr_end( CMD_READ *cr )
{
	cr->ok = 1 ;
	cmd_move = *cr->p -- << 8 ;
	cmd_move |= *cr->p ;
}

/* drops the player's waiting moves */
void cmd_queue_init( void )
{
	Uint32 i ;

	for( i = 0 ; i < CMD_QUEUE_MAX ; i ++ ) cmd_queue[cmd_pl][i] = MOVE_NONE ;
	cmd_queue_num[cmd_pl] = 0 ;
}

Sint32 guard_move_ck( void )
{
	Sint32 ret ;

	ret = 0 ;
	if( cmd_info->move == MOVE_GUARD ) ret = 1 ;
	return ret ;
}

/* gives the fighter the first of the waiting moves, once it has taken the last one */
void cmd_queue_next( void )
{
	Sint32 i ;

	if( cmd_info->move_next != MOVE_NONE ) return ;
	if( cmd_queue_num[cmd_pl] <= 0 ) return ;
	if( cmd_queue[cmd_pl][0] == MOVE_TAG_IN ) {
		if( ( cmd_info->act == ACT_ATT || cmd_info->act == ACT_AIR_ATT ) && cmd_info->part != PT_END ) return ;
	}
	cmd_info->move_next = cmd_queue[cmd_pl][0] ;
	for( i = 0 ; i < CMD_QUEUE_MAX - 1 ; i ++ ) *( cmd_queue[cmd_pl] + i ) = *( cmd_queue[cmd_pl] + i + 1 ) ;
	cmd_queue[cmd_pl][i] = MOVE_NONE ;
	cmd_queue_num[cmd_pl] -- ;
	if( MOVE_IS_FREE_WAY( cmd_info->move_next ) && free_way[cmd_pl] == 0 ) {
		free_way[cmd_pl] = 1 ;
		free_way_now[cmd_pl] = -1 ;
		free_way_start() ;
		cmd_info->move_next = cmd_move ;
	}
	if( cmd_info->chr == HELENA && ( cmd_info->move_next == HELENA_STANCE_UP || cmd_info->move_next == HELENA_STANCE_DOWN ) ) {
		helena_way_start() ;
		cmd_info->move_next = cmd_move ;
	}
	if( cmd_info->move_next == MOVE_GUARD || cmd_info->move_next == MOVE_GUARD_LOW ) {
		if( free_way[cmd_pl] == 1 ) ;		/* nothing done for it */
	}
	if( cmd_info->move_next == MOVE_TAG_IN ) {
		if( mode_sel == MODE_TAG ) {
			if( tag_change_ck( cmd_pl, cmd_back[cmd_pl] ) == 0 ) {
				if( cmd_info->act == ACT_ATT || cmd_info->act == ACT_AIR_ATT ) cmd_info->move_next = MOVE_NONE ;
				else if( cmd_back[cmd_pl] ) cmd_info->move_next = cmd_info->crouch * 2 + MOVE_TURNED_B2_HIGH ;
				else cmd_info->move_next = cmd_info->crouch * 2 + MOVE_B2_HIGH ;
			} else com_init( cmd_pl ) ;
		} else {
			if( cmd_info->act == ACT_ATT || cmd_info->act == ACT_AIR_ATT ) cmd_info->move_next = MOVE_NONE ;
			else if( cmd_back[cmd_pl] ) cmd_info->move_next = cmd_info->crouch * 2 + MOVE_TURNED_B2_HIGH ;
			else cmd_info->move_next = cmd_info->crouch * 2 + MOVE_B2_HIGH ;
		}
	}
}

void next_ok_init( void )
{
	att_next_ok[cmd_pl] = 0 ;
	throw_next_ok[cmd_pl] = 0 ;
}

/* walking round the other player: the move for the way the lever is held */
void free_way_main( void )
{
	Sint32 dir, dir_old, flip ;
	Uint8 lever ;
	Uint16 *p ;
	Uint16 move ;

	if( ( cmd_info->move > MOVE_BACK && cmd_info->move < MOVE_CROUCH_IN ) || cmd_info->move == MOVE_APPEAR ) {
		free_way_now[cmd_pl] = -1 ;
		return ;
	}
	dir = 0 ;
	dir_old = free_way_now[cmd_pl] ;
	flip = pl_side( cmd_pl ) ^ cmd_pl ^ cam_side_now ^ cmd_info->foot ;
	lever = hist_on( 1 ) ;
	if( ( lever & CMD_LEVER ) == free_way_on[cmd_pl] && ( hist_on( 1 ) & CMD_LEVER ) ) dir = dir_old ;
	else {
		lever = hist_on( 1 ) ;
		switch( cmd_turn( lever ) & CMD_LEVER ) {
		case CMD_UP :
			dir = 8 ;
			break ;
		case CMD_DOWN :
			dir = 2 ;
			break ;
		case CMD_RIGHT :
			dir = 6 ;
			break ;
		case CMD_LEFT :
			dir = 4 ;
			break ;
		case CMD_DOWN | CMD_RIGHT :
			dir = 3 ;
			break ;
		case CMD_DOWN | CMD_LEFT :
			dir = 1 ;
			break ;
		case CMD_UP | CMD_LEFT :
			dir = 7 ;
			break ;
		case CMD_UP | CMD_RIGHT :
			dir = 9 ;
			break ;
		}
	}
	free_way_on[cmd_pl] = hist_on( 1 ) & CMD_LEVER ;
	if( flip ) p = &free_way_tbl2[dir] ;
	else p = &free_way_tbl[dir] ;
	move = *p ;
	if( dir != dir_old ) {
		if( move != 0 ) cmd_move = move + ( MOVE_ROUND - MOVE_FREE_WAY ) ;
		else if( cmd_info->move >= MOVE_ROUND && cmd_info->move <= MOVE_FREE_WAY_END ) {
			if( cmd_info->move < MOVE_FREE_WAY ) {
				cmd_move = cmd_info->move + ( MOVE_ROUND_STOP - MOVE_ROUND ) ;
				free_way_time[cmd_pl] = 4 ;
			} else free_way_time[cmd_pl] = 4 ;
			free_way_time[cmd_pl] = 4 ;
		} else cmd_move = move ;
	} else if( ( dir | dir_old ) == 0 ) {
		if( !game_hold ) free_way_time[cmd_pl] -- ;
		if( free_way_time[cmd_pl] == 0 ) free_way[cmd_pl] = -1 ;
	}
	free_way_now[cmd_pl] = dir ;
}

/* turns the walk asked for into the one for where the players stand */
void free_way_start( void )
{
	Sint32 dir, flip, i ;
	Uint16 *p ;
	Uint16 move ;

	flip = pl_side( cmd_pl ) ^ cmd_pl ^ cam_side_now ^ cmd_info->foot ;
	dir = free_way_dir[cmd_info->move_next - MOVE_FREE_WAY] ;
	free_way_on[cmd_pl] = cmd_turn( free_way_lever[cmd_info->move_next - MOVE_FREE_WAY] ) ;
	if( flip ) p = &free_way_tbl2[dir] ;
	else p = &free_way_tbl[dir] ;
	move = *p ;
	if( move != 0 ) cmd_move = move ;
	else {
		cmd_move = MOVE_NONE ;
		free_way[cmd_pl] = 0 ;
	}
	free_way_now[cmd_pl] = dir ;
	for( i = cmd_queue_num[cmd_pl] - 1 ; i >= 0 ; i -- ) {
		if( MOVE_IS_FREE_WAY( cmd_queue[cmd_pl][i] ) ) cmd_queue[cmd_pl][i] = MOVE_NONE ;
	}
}

/* free_way_start for Helena's side steps out of her low stance */
void helena_way_start( void )
{
	Sint32 dir, flip ;

	flip = pl_side( cmd_pl ) ^ cmd_pl ^ cam_side_now ^ cmd_info->foot ;
	cmd_move = cmd_info->move_next ;
	switch( cmd_move ) {
	case HELENA_STANCE_UP :
		dir = 8 ;
		free_way_on[cmd_pl] = CMD_UP ;
		if( flip ) {
			dir = 2 ;
			cmd_move = HELENA_STANCE_UP2 ;
		}
		break ;
	case HELENA_STANCE_DOWN :
		dir = 2 ;
		free_way_on[cmd_pl] = CMD_DOWN ;
		if( flip ) {
			dir = 8 ;
			cmd_move = HELENA_STANCE_DOWN2 ;
		}
		break ;
	}
	free_way_now[cmd_pl] = dir ;
}

/* counts the frames each of the three buttons has been held */
void hold_count( Sint32 pl )
{
	Sint16 *p ;

	p = hold_cnt[pl] ;
	if( key[pl].on & KEY_B1 ) ( *p ) ++ ;
	else *p = 0 ;
	p ++ ;
	if( key[pl].on & KEY_B2 ) ( *p ) ++ ;
	else *p = 0 ;
	p ++ ;
	if( key[pl].on & KEY_B3 ) ( *p ) ++ ;
	else *p = 0 ;
}

/* asks for the move that ends the walk round the other player */
void free_way_end( void )
{
	cmd_move = MOVE_NONE ;
	if( cmd_info->move >= MOVE_ROUND && cmd_info->move <= MOVE_FREE_WAY_END ) {
		if( cmd_info->move < MOVE_FREE_WAY ) cmd_move = cmd_info->move + ( MOVE_ROUND_STOP - MOVE_ROUND ) ;
		else cmd_move = cmd_info->move + ( MOVE_ROUND_STOP - MOVE_FREE_WAY ) ;
	} else if( cmd_info->move >= MOVE_ROUND_STOP_END + 1 && cmd_info->move <= MOVE_ROUND_LAST - 1 ) cmd_move = MOVE_ROUND_LAST ;
	cmd_queue_add() ;
	cmd_queue_next() ;
}

/* the first button (free) held: the guard, standing or low; in Helena's stance her step aside */
void cmd_guard( void )
{
	if( free_way[cmd_pl] == 0 && cmd_info->move != MOVE_BACK_GUARD && cmd_info->move != MOVE_BACK_GUARD_LOW ) {
		if( cmd_move == MOVE_NONE && cmd_info->move != MOVE_GUARD && cmd_info->move != MOVE_GUARD_LOW ) {
			if( cmd_info->stance != STANCE_NONE && cmd_info->chr == HELENA ) {
				if( hist_on( 1 ) & CMD_B1 ) {
					cmd_move = HELENA_EVADE_IN ;
					cmd_queue_put() ;
					cmd_queue_next() ;
				}
			} else if( cmd_info->stance == STANCE_NONE ) {
				if( hist_on( 1 ) & CMD_B1 ) {
					cmd_move = MOVE_GUARD ;
					if( hist_on( 1 ) & CMD_DOWN ) cmd_move = MOVE_GUARD_LOW ;
					if( cmd_back[cmd_pl] != 0 ) cmd_move += MOVE_BACK_GUARD - MOVE_GUARD ;
					cmd_queue_put() ;
					cmd_queue_next() ;
				}
			}
		}
	}
}
