/* The computer players: the moves they pick, their holds, waits and side steps by the game's
   difficulty, and the scripts that move a player step by step. */

#include "types.h"
#include "angle.h"
#include "sega.h"
#include "gamenow.h"
#include "stg_id.h"
#include "game.h"
#include "player.h"
#include "chr_id.h"
#include "movedata.h"
#include "throwmove.h"
#include "command.h"
#include "com.h"
#include "cmdmain.h"
#include "pldata.h"
#include "plcall.h"
#include "plmain.h"
#include "fight.h"
#include "hitmap.h"
#include "camera.h"
#include "judge.h"
#include "plwork.h"
#include "stgnow.h"

/* plmove.c's: the types wanted here for some of its others keep plmove.h out */
extern Uint8 move_act( Uint16 move, Sint32 pl ) ;

extern Sint32 pl_side( Sint32 pl ) ;		/* plmove.c, whose own result is a Uint8 */
extern Sint32 tag_out_ck( Sint32 pl ) ;		/* the same */
extern void hold_time_get( Sint32 move, Sint32 pl ) ;		/* plmove.c, which takes a Uint16 and a Uint8 */

#pragma inline( com_log_add )
#pragma inline( com_rate_init )
#pragma inline( com_rate_get2, com_miss_ck )
#pragma inline( com_log_get )
#pragma inline( com_expect_ck )
#pragma inline( com_list_get, com_list_set, com_common_set, com_next_set, com_answer_set )
#pragma inline( com_script_set, com_hold_init, com_rate_ck, com_hold_answer, com_no_move )

/* COM_MOVE.stance holds for the player: a move is for any stance (0), for none of the character's own (-1), or
   for the first of them (1) */
#define COM_STANCE_CK( p )	( ( ( p )->stance == -1 && cmd_info->stance == STANCE_NONE ) || ( ( p )->stance == 1 && cmd_info->stance == 0 ) )
/* the characters whose moves differ by the stance */
#define COM_STANCE_CHR( chr )	( ( chr ) == HAYABUSA || ( chr ) == HELENA )
/* the computer player can step to the side here: on all but two stages, Bankotsubou (the tengu) on those too */
#define COM_SIDE_OK()		( cmd_info->chr == BANKOTSUBOU || ( stg_no[stg_bank] != STG_MIYAMA && stg_no[stg_bank] != STG_WATER_FALL_NIGHT ) )
/* the other player is in an attack that is not over */
#define COM_OPP_ATT( opp )	( ( ( opp )->act == ACT_ATT || ( opp )->act == ACT_AIR_ATT ) && ( ( opp )->part != PT_END || ( opp )->move_next != MOVE_NONE ) )
/* ACT_ of a move the player makes itself */
#define COM_ACT_MOVE( act )	( ( ( act ) >= ACT_AIR_ATT && ( act ) <= ACT_HOLD_HIT ) || ( act ) == ACT_OTHER )
/* ACT_ of a player who guards, is hit, or is down */
#define COM_ACT_HIT( act )	( ( ( act ) >= ACT_GUARD && ( act ) <= ACT_DOWN ) || ( act ) == ACT_DOWN_HIT )
/* a byte moved by n, within 0 and 255 */
#define COM_ADD( a, n )	{ \
	Sint16 v ; \
	v = a + n ; \
	if( v > 0xFF ) v = 0xFF ; \
	a = v ; \
}
#define COM_SUB( a, n )	{ \
	Sint16 v ; \
	v = a - n ; \
	if( v < 0 ) v = 0 ; \
	a = v ; \
}
#define COM_FOUND_MAX		8		/* places in the log com_log_next picks from */
/* a distance in a script is in 4096ths */
#define COM_DIST			( 1.0F / 4096.0F )
/* n times in 256 */
#define COM_RATE_CK( n )	( ( n ) > ( Uint8 )nlRand() )
/* the bit of COM_MOVE.level for the difficulty */
#define COM_LV( no )		( 0x80 >> ( no ) )
#define COM_LV_ALL			0xFF
#define COM_LEVEL_BIT		COM_LV( com_level_no )

/* scripts all characters share, by COM_SCRIPT_COMMON and on */
static CMD_SCRIPT com_script0[] = {
	{ SC_MOVE, MOVE_CROUCH },
	{ SC_KEEP, 20 },
	{ SC_KEEP_LEVEL, 48 },
	{ SC_END, 0 }
} ;
static CMD_SCRIPT com_script1[] = {
	{ SC_MOVE, MOVE_BACK },
	{ SC_KEEP, 10 },
	{ SC_KEEP_OPP_ATT, 0 },
	{ SC_KEEP_LEVEL, 32 },
	{ SC_END, 0 }
} ;
static CMD_SCRIPT com_script2[] = {
	{ SC_MOVE, MOVE_CROUCH_BACK },
	{ SC_KEEP, 10 },
	{ SC_KEEP_OPP_ATT, 0 },
	{ SC_KEEP_LEVEL, 32 },
	{ SC_END, 0 }
} ;
static CMD_SCRIPT com_script9[] = {
	{ SC_MOVE, MOVE_BACK },
	{ SC_OPP_STAND_GO, 2 },
	{ SC_MOVE, MOVE_CROUCH_BACK },
	{ SC_KEEP, 10 },
	{ SC_KEEP_OPP_ATT, 0 },
	{ SC_KEEP_LEVEL, 32 },
	{ SC_END, 0 }
} ;
static CMD_SCRIPT com_script3[] = {
	{ SC_MOVE_BACK, MOVE_BACK_GUARD },
	{ SC_WAIT, 7 },
	{ SC_MOVE, MOVE_GUARD },
	{ SC_WAIT, 10 },
	{ SC_OPP_ATT_END, 0 },
	{ SC_WAIT_LEVEL, 32 },
	{ SC_END, 0 }
} ;
static CMD_SCRIPT com_script4[] = {
	{ SC_MOVE_BACK, MOVE_BACK_GUARD_LOW },
	{ SC_WAIT, 7 },
	{ SC_MOVE, MOVE_GUARD_LOW },
	{ SC_WAIT, 10 },
	{ SC_OPP_ATT_END, 0 },
	{ SC_WAIT_LEVEL, 32 },
	{ SC_END, 0 }
} ;
static CMD_SCRIPT com_script5[] = {
	{ SC_MOVE_BACK, MOVE_BACK_GUARD_LOW },
	{ SC_WAIT, 7 },
	{ SC_MOVE, MOVE_HOLD_MID2 },
	{ SC_END, 0 }
} ;
static CMD_SCRIPT com_script6[] = {
	{ SC_MOVE_BACK, MOVE_BACK_GUARD_LOW },
	{ SC_WAIT, 7 },
	{ SC_MOVE, MOVE_HOLD_LOW },
	{ SC_END, 0 }
} ;
static CMD_SCRIPT com_script7[] = {
	{ SC_MOVE, MOVE_HOLD_MID2 },
	{ SC_END, 0 }
} ;
static CMD_SCRIPT com_script8[] = {
	{ SC_MOVE, MOVE_HOLD_MID },
	{ SC_END, 0 }
} ;
static CMD_SCRIPT com_script10[] = {
	{ SC_RAND_GO, 2 },
	{ 0, 2 },
	{ 0, 3 },
	{ SC_MOVE, MOVE_B2_HIGH },
	{ SC_END, 0xFFFF },
	{ SC_MOVE, MOVE_B3_HIGH },
	{ SC_END, 0xFFFF }
} ;
static CMD_SCRIPT com_script11[] = {
	{ SC_MOVE, MOVE_B2_MID },
	{ SC_END, 0xFFFF }
} ;
static CMD_SCRIPT com_script12[] = {
	{ SC_MOVE, MOVE_B3_MID },
	{ SC_END, 0xFFFF }
} ;
static CMD_SCRIPT com_script13[] = {
	{ SC_RAND_GO, 2 },
	{ 0, 2 },
	{ 0, 3 },
	{ SC_MOVE, MOVE_B2_LOW },
	{ SC_END, 0xFFFF },
	{ SC_MOVE, MOVE_B3_LOW },
	{ SC_END, 0xFFFF }
} ;
static CMD_SCRIPT com_script14[] = {
	{ SC_RAND_GO, 2 },
	{ 0, 2 },
	{ 0, 3 },
	{ SC_MOVE, MOVE_B2_MID },
	{ SC_END, 0xFFFF },
	{ SC_MOVE, MOVE_B3_MID },
	{ SC_END, 0xFFFF }
} ;
static CMD_SCRIPT com_script15[] = {
	{ SC_MOVE, MOVE_CROUCH_BACK },
	{ SC_KEEP, 10 },
	{ SC_KEEP_OPP_ATT, 0 },
	{ SC_END, 0 }
} ;
static CMD_SCRIPT com_script16[] = {
	{ SC_MOVE, MOVE_BACK },
	{ SC_KEEP, 15 },
	{ SC_KEEP_OPP_ATT, 0 },
	{ SC_END, 0 }
} ;
static CMD_SCRIPT com_script17[] = {
	{ SC_MOVE, MOVE_CROUCH_BACK },
	{ SC_KEEP, 15 },
	{ SC_KEEP_OPP_ATT, 0 },
	{ SC_END, 0 }
} ;

CMD_SCRIPT *com_common_script[] = {
	com_script0,
	com_script1,
	com_script2,
	com_script3,
	com_script4,
	com_script5,
	com_script6,
	com_script7,
	com_script8,
	com_script9,
	com_script10,
	com_script11,
	com_script12,
	com_script13,
	com_script14,
	com_script15,
	com_script16,
	com_script17
} ;

/* lists of moves all characters share */
#define COM_LIST_END	{ 0, 0, -1, COM_MOVE_END, 0x00 }
static COM_MOVE com_move_list0[] = {
	COM_LIST_END
} ;
static COM_MOVE com_move_list1[] = {
	COM_LIST_END
} ;
static COM_MOVE com_move_list2[] = {
	COM_LIST_END
} ;
static COM_MOVE com_move_list3[] = {
	COM_LIST_END
} ;
static COM_MOVE com_move_list4[] = {
	{ 100, -1, COM_SCRIPT_GUARD, COM_MOVE_SCRIPT, COM_LV_ALL },
	{ 60, 0, -1, COM_MOVE_ANY, COM_LV( 0 ) },
	{ 50, 0, -1, COM_MOVE_ANY, COM_LV( 1 ) },
	{ 40, 0, -1, COM_MOVE_ANY, COM_LV( 2 ) },
	{ 30, 0, -1, COM_MOVE_ANY, COM_LV( 3 ) },
	{ 20, 0, -1, COM_MOVE_ANY, COM_LV( 4 ) },
	{ 10, 0, -1, COM_MOVE_ANY, COM_LV( 5 ) },
	{ 5, 0, -1, COM_MOVE_ANY, COM_LV( 6 ) },
	{ 5, -1, MOVE_HOLD_MID2, COM_MOVE_ANY, COM_LV( 3 ) },
	{ 10, -1, MOVE_HOLD_MID2, COM_MOVE_ANY, COM_LV( 4 ) },
	{ 15, -1, MOVE_HOLD_MID2, COM_MOVE_ANY, COM_LV( 5 ) },
	{ 20, -1, MOVE_HOLD_MID2, COM_MOVE_ANY, COM_LV( 6 ) },
	{ 25, -1, MOVE_HOLD_MID2, COM_MOVE_ANY, COM_LV( 7 ) },
	COM_LIST_END
} ;
static COM_MOVE com_move_list5[] = {
	{ 100, -1, COM_SCRIPT_GUARD_LOW, COM_MOVE_SCRIPT, COM_LV_ALL },
	{ 60, 0, -1, COM_MOVE_ANY, COM_LV( 0 ) },
	{ 50, 0, -1, COM_MOVE_ANY, COM_LV( 1 ) },
	{ 40, 0, -1, COM_MOVE_ANY, COM_LV( 2 ) },
	{ 30, 0, -1, COM_MOVE_ANY, COM_LV( 3 ) },
	{ 20, 0, -1, COM_MOVE_ANY, COM_LV( 4 ) },
	{ 10, 0, -1, COM_MOVE_ANY, COM_LV( 5 ) },
	{ 5, 0, -1, COM_MOVE_ANY, COM_LV( 6 ) },
	{ 5, -1, MOVE_HOLD_LOW, COM_MOVE_ANY, COM_LV( 3 ) },
	{ 10, -1, MOVE_HOLD_LOW, COM_MOVE_ANY, COM_LV( 4 ) },
	{ 15, -1, MOVE_HOLD_LOW, COM_MOVE_ANY, COM_LV( 5 ) },
	{ 20, -1, MOVE_HOLD_LOW, COM_MOVE_ANY, COM_LV( 6 ) },
	{ 25, -1, MOVE_HOLD_LOW, COM_MOVE_ANY, COM_LV( 7 ) },
	COM_LIST_END
} ;
static COM_MOVE com_move_list6[] = {
	{ 100, -1, COM_SCRIPT_TURN_GUARD, COM_MOVE_SCRIPT, COM_LV_ALL },
	{ 60, 0, -1, COM_MOVE_ANY, COM_LV( 0 ) },
	{ 50, 0, -1, COM_MOVE_ANY, COM_LV( 1 ) },
	{ 40, 0, -1, COM_MOVE_ANY, COM_LV( 2 ) },
	{ 30, 0, -1, COM_MOVE_ANY, COM_LV( 3 ) },
	{ 20, 0, -1, COM_MOVE_ANY, COM_LV( 4 ) },
	{ 10, 0, -1, COM_MOVE_ANY, COM_LV( 5 ) },
	{ 5, 0, -1, COM_MOVE_ANY, COM_LV( 6 ) },
	{ 5, -1, COM_SCRIPT_TURN_HOLD_MID2, COM_MOVE_SCRIPT, COM_LV( 3 ) },
	{ 10, -1, COM_SCRIPT_TURN_HOLD_MID2, COM_MOVE_SCRIPT, COM_LV( 4 ) },
	{ 15, -1, COM_SCRIPT_TURN_HOLD_MID2, COM_MOVE_SCRIPT, COM_LV( 5 ) },
	{ 20, -1, COM_SCRIPT_TURN_HOLD_MID2, COM_MOVE_SCRIPT, COM_LV( 6 ) },
	{ 25, -1, COM_SCRIPT_TURN_HOLD_MID2, COM_MOVE_SCRIPT, COM_LV( 7 ) },
	COM_LIST_END
} ;
static COM_MOVE com_move_list7[] = {
	{ 100, -1, COM_SCRIPT_TURN_GUARD_LOW, COM_MOVE_SCRIPT, COM_LV_ALL },
	{ 60, 0, -1, COM_MOVE_ANY, COM_LV( 0 ) },
	{ 50, 0, -1, COM_MOVE_ANY, COM_LV( 1 ) },
	{ 40, 0, -1, COM_MOVE_ANY, COM_LV( 2 ) },
	{ 30, 0, -1, COM_MOVE_ANY, COM_LV( 3 ) },
	{ 20, 0, -1, COM_MOVE_ANY, COM_LV( 4 ) },
	{ 10, 0, -1, COM_MOVE_ANY, COM_LV( 5 ) },
	{ 5, 0, -1, COM_MOVE_ANY, COM_LV( 6 ) },
	{ 5, -1, COM_SCRIPT_TURN_HOLD_LOW, COM_MOVE_SCRIPT, COM_LV( 3 ) },
	{ 10, -1, COM_SCRIPT_TURN_HOLD_LOW, COM_MOVE_SCRIPT, COM_LV( 4 ) },
	{ 15, -1, COM_SCRIPT_TURN_HOLD_LOW, COM_MOVE_SCRIPT, COM_LV( 5 ) },
	{ 20, -1, COM_SCRIPT_TURN_HOLD_LOW, COM_MOVE_SCRIPT, COM_LV( 6 ) },
	{ 25, -1, COM_SCRIPT_TURN_HOLD_LOW, COM_MOVE_SCRIPT, COM_LV( 7 ) },
	COM_LIST_END
} ;
static COM_MOVE com_move_list8[] = {
	{ 100, -1, COM_SCRIPT_HOLD_MID2, COM_MOVE_SCRIPT, COM_LV_ALL },
	COM_LIST_END
} ;
static COM_MOVE com_move_list9[] = {
	{ 100, -1, COM_SCRIPT_HOLD_MID, COM_MOVE_SCRIPT, COM_LV_ALL },
	COM_LIST_END
} ;

Sint32 com_common_list[] = {
	( Sint32 )com_move_list0,
	( Sint32 )com_move_list1,
	( Sint32 )com_move_list2,
	( Sint32 )com_move_list3,
	( Sint32 )com_move_list4,
	( Sint32 )com_move_list5,
	( Sint32 )com_move_list6,
	( Sint32 )com_move_list7,
	( Sint32 )com_move_list8,
	( Sint32 )com_move_list9
} ;

/* each character's first throw: the move that reaches for it (ACT_THROW_TRY) */
Sint16 com_throw_tbl[FIGHTER_MAX] = {
	ZACK_TRY,
	TINA_TRY,
	JANNLEE_TRY,
	EIN_TRY,
	HAYABUSA_TRY_FRONT,
	KASUMI_TRY,
	GENFU_TRY,
	HELENA_TRY,
	LEON_TRY,
	BASS_TRY,
	0x128,			/* MAM: past the last move of its file */
	0x128,			/* RAIDOU: it has no file on the cartridge */
	LEIFANG_TRY,
	AYANE_TRY,
	0x128,			/* WAKABASS: past the last move of its file */
	0x10D,			/* INDIA: it has no file on the cartridge */
	0x125,			/* ROLAND: past the last move of its file */
	BANKOTSUBOU_TRY
} ;

/* each character's attack on one lying down (ACT_DOWN_ATT) */
Uint16 com_down_move[FIGHTER_MAX] = {
	ZACK_DOWN_ATT,
	TINA_DOWN_ATT,
	JANNLEE_DOWN_ATT,
	EIN_DOWN_ATT,
	HAYABUSA_DOWN_ATT,
	KASUMI_DOWN_ATT,
	GENFU_DOWN_ATT,
	HELENA_DOWN_ATT,
	LEON_DOWN_ATT,
	BASS_DOWN_ATT,
	MOVE_DOWN_ATT,	/* MAM */
	MOVE_DOWN_ATT,	/* RAIDOU */
	LEIFANG_DOWN_ATT,
	AYANE_DOWN_ATT,
	MOVE_DOWN_ATT,	/* WAKABASS */
	MOVE_DOWN_ATT,	/* INDIA */
	MOVE_DOWN_ATT,	/* ROLAND */
	BANKOTSUBOU_DOWN_ATT
} ;

/* the reach for a throw made with the partner it suits (tag_throw), 0 for none */
Sint16 com_tag_throw[FIGHTER_MAX] = {
	ZACK_TRY_TAG_FRONT2,
	TINA_TRY_TAG_FRONT2,
	JANNLEE_TRY_TAG_FRONT2,
	EIN_TRY_TAG_FRONT2,
	HAYABUSA_TRY_TAG_FRONT2,
	KASUMI_TRY_TAG_FRONT2,
	GENFU_TRY_TAG_FRONT2,
	HELENA_TRY_TAG_FRONT2,
	LEON_TRY_TAG_FRONT2,
	BASS_TRY_TAG_FRONT2,
	0,				/* MAM */
	0,				/* RAIDOU */
	LEIFANG_TRY_TAG_FRONT2,
	AYANE_TRY_TAG_FRONT2,
	0,				/* WAKABASS */
	0,				/* INDIA */
	0,				/* ROLAND */
	0				/* BANKOTSUBOU */
} ;

/* for the second such throw of TINA and BASS (tag_throw2) */
Sint16 com_tag_throw2[FIGHTER_MAX] = {
	0,				/* ZACK */
	TINA_TRY_TAG_DOWN_TO_FRONT,
	0,				/* JANNLEE */
	0,				/* EIN */
	0,				/* HAYABUSA */
	0,				/* KASUMI */
	0,				/* GENFU */
	0,				/* HELENA */
	0,				/* LEON */
	BASS_TRY_TAG_DOWN_TO_FRONT,
	0,				/* MAM */
	0,				/* RAIDOU */
	0,				/* LEIFANG */
	0,				/* AYANE */
	0,				/* WAKABASS */
	0,				/* INDIA */
	0,				/* ROLAND */
	0				/* BANKOTSUBOU */
} ;

/* and for the throw that any partner takes over (tag_throw3) */
Sint16 com_tag_throw3[FIGHTER_MAX] = {
	ZACK_TRY_TAG_BACK,
	TINA_TRY_TAG_BACK,
	JANNLEE_TRY_TAG_BACK,
	EIN_TRY_TAG_BACK,
	HAYABUSA_TRY_TAG_BACK,
	KASUMI_TRY_TAG_BACK,
	GENFU_TRY_TAG_BACK,
	HELENA_TRY_TAG_BACK,
	LEON_TRY_TAG_BACK,
	BASS_TRY_TAG_BACK,
	0,				/* MAM */
	0,				/* RAIDOU */
	LEIFANG_TRY_TAG_BACK,
	AYANE_TRY_TAG_BACK,
	0,				/* WAKABASS */
	0,				/* INDIA */
	0,				/* ROLAND */
	0				/* BANKOTSUBOU */
} ;

/* how often it steps out of a hit to the side, in 100, by the difficulty */
Sint32 com_ca_rate[8] = { 0, 3, 5, 8, 10, 20, 30, 50 } ;

/* a computer player's strength, from the first fight on (com_level_row) */
static COM_LEVEL com_level1[] = {
	{ 30, 25, 30, 90, 30, 28, 16, 0, 0, 8, 4, 0, 0, 0, 0, 0, 0, 8, 4, 0, 0, 0, 0, 0, -10, -5, -2 },
	{ 12, 18, 30, 70, 25, 33, 16, 16, 8, 16, 8, 0, 0, 0, 0, 0, 0, 12, 8, 0, 0, 0, 0, 0, -10, -5, -2 },
	{ 8, 12, 30, 50, 25, 30, 16, 48, 16, 24, 12, 0, 0, 16, 0, 4, 2, 16, 16, 8, 8, 4, 8, 24, -10, -6, -2 },
	{ 5, 10, 30, 30, 20, 35, 32, 80, 32, 32, 16, 0, 0, 32, 16, 8, 2, 20, 24, 16, 16, 8, 8, 48, -10, -7, -2 },
	{ 3, 7, 30, 30, 20, 35, 64, 112, 64, 48, 24, 0, 0, 80, 32, 12, 4, 24, 32, 24, 32, 16, 16, 64, -10, -7, -2 },
	{ 2, 7, 30, 30, 15, 35, 80, 144, 96, 80, 32, 0, 0, 144, 64, 16, 8, 32, 48, 32, 64, 32, 16, 80, -10, -8, -2 },
	{ 1, 7, 30, 30, 15, 30, 112, 192, 128, 96, 48, 0, 0, 176, 128, 24, 12, 40, 128, 48, 128, 64, 24, 96, -10, -8, -2 },
	{ 1, 6, 20, 40, 10, 35, 128, 224, 192, 112, 64, 0, 0, 192, 192, 32, 16, 48, 208, 64, 160, 112, 24, 112, -10, -9, -2 },
	{ 0, 6, 20, 40, 10, 30, 128, 240, 192, 120, 64, 0, 0, 208, 224, 40, 24, 52, 208, 64, 192, 160, 32, 128, -10, -9, -2 },
	{ 0, 5, 20, 40, 5, 25, 128, 240, 192, 128, 64, 0, 0, 224, 224, 48, 28, 56, 208, 64, 240, 192, 40, 144, -10, -10, -2 },
	{ 0, 5, 20, 40, 5, 20, 128, 240, 192, 128, 64, 0, 0, 240, 240, 56, 32, 56, 208, 64, 240, 192, 48, 160, -10, -10, -2 },
	{ 0, 3, 20, 40, 5, 20, 128, 240, 192, 128, 64, 0, 32, 224, 224, 96, 32, 56, 208, 64, 255, 192, 48, 160, -10, -10, -5 }
} ;
static COM_LEVEL com_level0[] = {
	{ 30, 30, 30, 90, 57, 1, 16, 0, 0, 8, 4, 0, 0, 0, 0, 0, 0, 4, 4, 0, 0, 0, 0, 0, -10, -5, -2 },
	{ 15, 25, 30, 70, 55, 3, 16, 16, 8, 16, 8, 0, 0, 8, 0, 0, 0, 4, 8, 0, 0, 0, 0, 0, -10, -5, -2 },
	{ 15, 15, 30, 50, 52, 6, 16, 32, 16, 32, 8, 0, 0, 16, 8, 0, 0, 8, 16, 8, 8, 4, 0, 16, -10, -5, -2 },
	{ 15, 10, 30, 30, 50, 8, 32, 48, 32, 32, 16, 0, 0, 24, 8, 4, 2, 8, 24, 8, 16, 8, 0, 32, -10, -5, -2 },
	{ 13, 10, 30, 30, 50, 5, 64, 64, 64, 32, 16, 0, 0, 32, 16, 4, 2, 16, 32, 16, 24, 16, 4, 48, -10, -6, -2 },
	{ 11, 10, 30, 30, 45, 10, 80, 80, 96, 48, 24, 0, 0, 48, 24, 8, 4, 24, 48, 24, 32, 32, 8, 64, -10, -6, -2 },
	{ 9, 10, 30, 30, 45, 5, 112, 96, 128, 48, 24, 0, 0, 64, 32, 12, 6, 32, 128, 32, 48, 64, 12, 80, -10, -6, -2 },
	{ 7, 10, 20, 40, 40, 10, 128, 112, 192, 48, 32, 0, 0, 96, 48, 16, 8, 40, 208, 40, 64, 96, 16, 96, -10, -7, -2 },
	{ 5, 10, 20, 40, 35, 10, 128, 128, 192, 64, 32, 0, 0, 128, 80, 20, 12, 48, 208, 48, 96, 128, 16, 112, -10, -7, -2 },
	{ 5, 10, 20, 40, 25, 15, 128, 128, 192, 64, 32, 0, 0, 128, 80, 20, 16, 48, 208, 48, 96, 128, 24, 128, -10, -8, -2 },
	{ 11, 10, 30, 30, 45, 10, 80, 80, 96, 48, 24, 0, 0, 48, 24, 8, 4, 24, 48, 24, 32, 32, 8, 64, -10, -6, -2 },
	{ 9, 10, 30, 30, 45, 5, 112, 96, 128, 48, 24, 0, 0, 64, 32, 12, 6, 32, 128, 32, 48, 64, 12, 80, -10, -6, -2 }
} ;
static COM_LEVEL com_level2[] = {
	{ 20, 20, 30, 90, 50, 8, 16, 0, 0, 16, 16, 0, 0, 0, 0, 0, 2, 12, 4, 0, 0, 0, 0, 0, -10, -5, -2 },
	{ 9, 11, 30, 70, 45, 13, 16, 16, 8, 32, 16, 0, 8, 16, 8, 0, 4, 16, 8, 0, 0, 4, 0, 16, -10, -6, -2 },
	{ 7, 9, 30, 50, 40, 15, 16, 48, 16, 48, 24, 0, 16, 32, 16, 4, 8, 20, 16, 8, 8, 8, 8, 32, -10, -6, -2 },
	{ 4, 8, 30, 30, 40, 10, 32, 96, 32, 64, 24, 0, 24, 48, 24, 8, 12, 24, 24, 16, 24, 16, 8, 64, -10, -7, -2 },
	{ 2, 6, 30, 30, 35, 15, 64, 128, 64, 80, 32, 8, 24, 96, 32, 16, 16, 32, 32, 32, 48, 24, 16, 96, -10, -8, -2 },
	{ 1, 5, 30, 30, 30, 20, 80, 160, 96, 96, 32, 8, 32, 160, 48, 24, 20, 40, 48, 40, 80, 40, 16, 128, -10, -8, -2 },
	{ 1, 4, 30, 30, 25, 15, 112, 208, 128, 112, 32, 8, 40, 192, 96, 40, 24, 48, 128, 48, 160, 80, 24, 160, -10, -9, -2 },
	{ 0, 4, 20, 40, 25, 10, 128, 240, 192, 128, 48, 16, 40, 224, 208, 48, 28, 56, 208, 64, 192, 160, 32, 160, -10, -10, -2 },
	{ 0, 3, 20, 40, 20, 15, 128, 255, 192, 128, 64, 16, 48, 240, 240, 56, 32, 64, 208, 80, 224, 192, 40, 176, -10, -10, -2 },
	{ 0, 3, 20, 40, 15, 15, 128, 255, 192, 128, 64, 16, 56, 240, 240, 56, 36, 64, 208, 80, 240, 192, 48, 192, -10, -10, -2 },
	{ 0, 3, 20, 40, 10, 10, 128, 255, 192, 128, 64, 16, 56, 240, 240, 56, 40, 64, 208, 80, 240, 192, 64, 191, -10, -10, -2 },
	{ 0, 2, 20, 40, 10, 10, 128, 255, 192, 128, 64, 24, 56, 240, 240, 112, 40, 64, 208, 80, 255, 192, 64, 191, -10, -10, -5 }
} ;
static COM_LEVEL com_level3[] = {
	{ 5, 2, 30, 50, 45, 13, 64, 128, 64, 16, 16, 16, 16, 128, 32, 24, 8, 32, 4, 16, 128, 16, 0, 8, -10, -5, -2 },
	{ 3, 4, 30, 50, 40, 18, 64, 128, 64, 32, 16, 16, 16, 144, 64, 40, 12, 32, 8, 24, 144, 32, 8, 16, -10, -6, -2 },
	{ 2, 4, 30, 30, 40, 10, 80, 144, 80, 48, 24, 16, 24, 160, 96, 56, 16, 40, 16, 32, 160, 48, 16, 32, -10, -7, -2 },
	{ 1, 5, 30, 30, 35, 15, 80, 144, 80, 64, 24, 24, 24, 176, 128, 64, 20, 40, 24, 40, 176, 64, 20, 64, -10, -8, -2 },
	{ 0, 6, 30, 30, 35, 10, 96, 160, 96, 80, 32, 24, 32, 192, 160, 72, 24, 48, 32, 48, 192, 80, 24, 104, -10, -9, -2 },
	{ 0, 5, 30, 30, 30, 10, 96, 160, 96, 96, 32, 24, 32, 208, 192, 80, 28, 48, 48, 56, 208, 96, 32, 128, -10, -10, -2 },
	{ 0, 3, 20, 40, 25, 10, 112, 208, 128, 112, 32, 32, 48, 224, 208, 88, 32, 56, 128, 64, 224, 128, 40, 152, -10, -10, -2 },
	{ 0, 2, 20, 40, 20, 10, 112, 255, 192, 128, 48, 32, 48, 240, 224, 96, 36, 56, 208, 72, 255, 192, 48, 176, -10, -10, -2 },
	{ 0, 1, 20, 40, 15, 10, 128, 255, 192, 128, 64, 32, 64, 255, 240, 104, 40, 64, 208, 80, 255, 192, 56, 184, -10, -10, -2 },
	{ 0, 1, 20, 40, 13, 5, 128, 255, 192, 128, 64, 32, 64, 255, 240, 112, 44, 64, 208, 80, 255, 192, 64, 191, -10, -10, -2 },
	{ 0, 1, 20, 40, 10, 5, 128, 255, 192, 128, 64, 32, 64, 255, 240, 112, 48, 64, 208, 80, 255, 192, 80, 175, -10, -10, -2 },
	{ 0, 1, 20, 40, 10, 5, 128, 255, 192, 128, 64, 32, 64, 255, 240, 192, 48, 64, 208, 80, 255, 192, 80, 175, -10, -10, -5 }
} ;

COM_LEVEL *com_level_tbl[] = {
	com_level0,
	com_level1,
	com_level2,
	com_level3,
	com_level0
} ;

COM_LEVEL com_level_demo[] = {
	{ 0, 1, 20, 40, 10, 10, 128, 255, 128, 96, 48, 16, 32, 255, 170, 64, 24, 32, 160, 80, 255, 96, 0, 96, -10, -5, -2 }
} ;
/* a computer player's work at the start of a round */
void com_init( Uint8 pl )
{
	COM_WORK *com ;
	COM_DATA *data ;

	com = &com_work[pl] ;
	com->act_wait = 0 ;
	com->wait_on = 0 ;
	com->script_on = 0 ;
	com->script_ret = NULL ;
	com->getup_att_done = 0 ;
	com->down_done = 0 ;
	com->ukemi_on = 0 ;
	com->quick = 0 ;
	com->att_broken = 0 ;
	com->answer = 0xFF ;
	com->follow_on = 0 ;
	com->expect = COM_ATT_NONE ;
	com->expect2 = COM_ATT_NONE ;
	com->act_from = ACT_STAND ;
	if( match_ready == 1 ) {
		com->expect_rate = 0 ;
		com->expect2_rate = 0 ;
		com->getup_att_rate = 0x7F ;
		com->jump_rate = 0x40 ;
		com->odd_rate = 0x7F ;
		com->odd_rate_low = 0x7F ;
		com->hold_total = com_stage * 8 ;
	}
	com->unk_F2 = 0 ;
	com->roll = 0 ;
	com_wk->unk_F4 = 0 ;
	com_wk->log_late = 0 ;
	dummy_no_old = 1 ;
	unk_0C252E84 = 0 ;
	unk_0C252E6C = MOVE_NONE ;
	unk_0C252E6E = 0 ;
	unk_0C252E6F = 0 ;
	unk_0C252E70 = 0 ;
	unk_0C252E71 = 0 ;
	data = slot_get( pl, MD_COM ) ;
	com->list = data->list ;
	com->param = data->param ;
	com->move_list = data->move_list ;
	com->script_list = data->script ;
	com_rate_init( &com->rate, com->param->rate ) ;
	com_rate_init( &com->rate2, com->param->rate2 ) ;
	com_open_set( COM_LIST_THROW, COM_OPEN_THROW ) ;
	com_open_set( COM_LIST_THROW_LOW, COM_OPEN_THROW_LOW ) ;
	com_open_set( COM_LIST_HOLD, COM_OPEN_HOLD ) ;
	com_open_set( COM_LIST_HOLD_LOW, COM_OPEN_HOLD_LOW ) ;
	if( com_new[pl] ) {
		com_learn_init() ;
		com_hold_init( com ) ;
		com_new[pl] = 0 ;
	}
	com_kind_old[pl] = COM_ATT ;
}

/* where a list of the character's is. The lists are kept as Sint32s, here and in com_common_list, and cast where they
   are used: as pointers four routines lose their match */
Sint32 com_list_get( Uint8 pl, Uint8 no )
{
	Sint32 *p ;

	p = com_work[pl].list ;
	return p[no] ;
}

/* the place in the log of the move the other player is likely to make next; COM_LOG_NONE for none, or if it has
   been answered */
static Uint8 com_log_get( void )
{
	if( com_wk->log_done == 0 ) return com_log_next( 2 ) ;
	else return COM_LOG_NONE ;
}

/* is the computer player ready for an attack of kind att? att must be one of the two it expects */
static Uint8 com_expect_ck( Uint8 att )
{
	if( ( com_wk->expect == att && com_rate_ck( com_wk->expect_rate ) ) || ( com_wk->expect2 == att && com_rate_ck( com_wk->expect2_rate ) ) ) return 1 ;
	return 0 ;
}

/* the start of a computer player's frame: what has changed since the last one, then what it does by its act */
void com_main( void )
{
	Sint8 n ;
	Sint16 rate ;
	Uint16 on ;
	Uint8 round ;

	com_wk = &com_work[cmd_pl] ;
	com_log_on = 0 ;
	com_list_done = 0 ;
	cmd_move = MOVE_NONE ;
	cmd_info->guard = 0 ;
	if( mode_sel == MODE_TAG && com_tag_ck() ) {
		com_init( cmd_pl ) ;
		return ;
	}
	if( fight_stat == FS_END && cmd_opp_info->act == ACT_DOWN && ( cmd_opp_info->act == ACT_HIT && cmd_opp_info->move == MOVE_HIT_SIDE )
	 && ( cmd_opp_info->act == ACT_HIT && cmd_opp_info->move == MOVE_HIT_SIDE2 ) ) return ;
	com_param = com_wk->param ;
	if( cmd_info->act != act_old[cmd_pl] ) com_wk->act_from = act_old[cmd_pl] ;
	if( cmd_info->act != ACT_GUARD && cmd_info->act != ACT_STAND ) com_wk->log_late = 0 ;
	com_log() ;
	if( cmd_info->move != move_old[cmd_pl] ) {
		if( cmd_info->act == ACT_ATT || cmd_info->act == ACT_AIR_ATT ) {
			com_wk->follow_on = 1 ;
			com_wk->att_result = COM_RESULT_NONE ;
			com_wk->result_done = 0 ;
		} else if( cmd_info->act == ACT_THROW && act_old[cmd_pl] == ACT_THROW_TRY ) com_rate_init( &com_wk->rate, com_param->rate ) ;
	}
	if( ( cmd_opp_info->act == ACT_STUN || cmd_opp_info->act == ACT_HIT ) && move_time[cmd_opp] == 1 ) {
		com_wk->att_result = COM_RESULT_HIT ;
		com_rate_init( &com_wk->rate, com_param->rate ) ;
	}
	if( cmd_info->act != act_old[cmd_pl] ) {
		com_wk->getup_att_done = 0 ;
		com_wk->first_wait = 0 ;
		switch( cmd_info->act ) {
		case ACT_STAND:
			com_wk->ukemi_on = 0 ;
			cmd_info->move_next = MOVE_NONE ;
			if( COM_ACT_HIT( act_old[cmd_pl] ) && com_wk->att_broken == 1 && com_rate_ck( com_level->quick ) == 1 ) com_wk->quick = 1 ;
			else if( act_old[cmd_pl] == ACT_ATT || act_old[cmd_pl] == ACT_AIR_ATT ) {
				if( !com_wk->result_done ) {
					n = 0 ;
					switch( com_wk->att_result ) {
					case COM_RESULT_GUARD:
						n += com_level->add_guard ;
						break ;
					case COM_RESULT_NONE:
						n += com_level->add_miss ;
						break ;
					default:
						n = 0 ;
						break ;
					}
					com_rate_add( &com_wk->rate, com_wk->kind_pick == COM_ATT_LOW, n ) ;
					com_wk->result_done = 1 ;
				}
			}
			if( cmd_info->move == MOVE_CROUCH ) move_next_old[cmd_pl] = MOVE_CROUCH ;
			com_wk->att_broken = 0 ;
			break ;
		case ACT_STUN:
		case ACT_HIT:
			if( cmd_opp_info->att_height != ATT_LOW ) {
				com_expect_set( COM_ATT ) ;
				com_rate_add_all( &com_wk->rate2, 10, -2, -4, -4 ) ;
				if( cmd_opp_info->hold_no == HOLD_MID2 ) COM_ADD( com_wk->odd_rate, 64 )
				else if( cmd_opp_info->hold_no == HOLD_MID ) COM_SUB( com_wk->odd_rate, 64 )
			} else {
				com_expect_set( COM_ATT_LOW ) ;
				com_rate_add_all( &com_wk->rate2, -2, 10, -4, -4 ) ;
				if( cmd_opp_info->hold_no == HOLD_LOW2 ) COM_ADD( com_wk->odd_rate_low, 64 )
				else if( cmd_opp_info->hold_no == HOLD_LOW ) COM_SUB( com_wk->odd_rate_low, 64 )
			}
			if( move_getup_att_ck( move_old[cmd_opp] ) == 1 ) {
				rate = com_wk->getup_att_rate ;
				if( cmd_opp_info->att_height != ATT_LOW ) {
					rate += 32 ;
					if( rate > 0xFF ) rate = 0xFF ;
				} else {
					rate -= 32 ;
					if( rate < 0 ) rate = 0 ;
				}
				com_wk->getup_att_rate = rate ;
			}
			if( cmd_opp_info->act == ACT_AIR_ATT ) COM_ADD( com_wk->jump_rate, 48 )
			else COM_SUB( com_wk->jump_rate, 12 )
			if( act_old[cmd_pl] == ACT_ATT || act_old[cmd_pl] == ACT_AIR_ATT || act_old[cmd_pl] == ACT_HOLD || act_old[cmd_pl] == ACT_THROW_TRY ) com_wk->att_broken = 1 ;
			com_wk->script_on = 0 ;
			cmd_info->move_next = MOVE_NONE ;
			com_wk->roll = 0 ;
			com_wk->unk_F2 = 0 ;
			n = com_stage + 1 ;
			if( com_wk->hold_on ) {
				if( act_old[cmd_pl] == ACT_STUN && cmd_info->act == ACT_HIT ) {
					com_wk->hold_total += n ;
					com_hold_learn( 9 ) ;
				} else com_hold_learn( 6 ) ;
				com_wk->hold_on = 0 ;
			} else if( act_old[cmd_pl] == ACT_STUN && cmd_info->act == ACT_HIT ) {
				com_wk->hold_total += n ;
				com_hold_learn( 9 ) ;
			}
			break ;
		case ACT_THROWN:
			com_expect_set( COM_ATT_THROW ) ;
			com_rate_add_all( &com_wk->rate2, -4, -4, 10, -2 ) ;
			com_wk->script_on = 0 ;
			cmd_info->move_next = MOVE_NONE ;
			if( com_wk->hold_on == 1 ) {
				if( com_wk->hold_total > 10 ) com_wk->hold_total -= 10 ;
			}
			break ;
		case ACT_HELD:
			if( move_hold_ck( move_old[cmd_opp] ) == 1 ) {
				com_wk->att_result = COM_RESULT_HELD ;
				com_rate_add( &com_wk->rate, com_wk->unk_1D == 3, com_level->add_held ) ;		/* never so: nothing sets unk_1D */
				com_wk->result_done = 1 ;
			} else {
				com_expect_set( COM_ATT_HOLD ) ;
				com_rate_add_all( &com_wk->rate2, -4, -2, -4, 10 ) ;
			}
			com_wk->script_on = 0 ;
			cmd_info->move_next = MOVE_NONE ;
			break ;
		case ACT_AIR_ATT:
		case ACT_ATT:
		case ACT_HOLD:
		case ACT_THROW_TRY:
			if( move_getup_att_ck( cmd_info->move ) == 1 && com_wk->att_broken == 1 && com_rate_ck( com_level->quick ) == 1 ) com_wk->quick = 1 ;
			com_wk->att_broken = 0 ;
			break ;
		case ACT_HOLD_HIT:
			if( move_getup_att_ck( move_old[cmd_opp] ) == 1 ) com_wk->getup_att_rate = 0x7F ;
			break ;
		case ACT_GUARD:
			if( move_getup_att_ck( move_old[cmd_opp] ) == 1 ) com_wk->getup_att_rate = 0x7F ;
			if( !conte_on && !cmd_off ) com_wk->script_on = 0 ;
			com_wk->ukemi_on = 0 ;
			cmd_info->move_next = MOVE_NONE ;
			break ;
		case ACT_DOWN:
		case ACT_DOWN_HIT:
			com_wk->script_on = 0 ;
			com_wk->ukemi_on = 0 ;
			unk_0C252E70 = 0 ;
			unk_0C252E6E = 0 ;
			cmd_info->move_next = MOVE_NONE ;
			break ;
		case ACT_OTHER:
			if( move_getup_ck( cmd_info->move ) == 1 && com_wk->att_broken == 1 && com_rate_ck( com_level->quick ) == 1 ) com_wk->quick = 1 ;
			break ;
		}
		if( act_old[cmd_pl] == ACT_THROW_TRY && cmd_info->act != ACT_THROW ) {
			if( com_wk->script_on ) com_wk->script_on = 0 ;
		}
	}
	if( cmd_opp_info->act != act_old[cmd_opp] ) {
		switch( cmd_opp_info->act ) {
		case ACT_STAND:
			com_wk->down_done = 0 ;
			break ;
		case ACT_GUARD:
			com_wk->att_result = COM_RESULT_GUARD ;
			break ;
		case ACT_STUN:
		case ACT_HIT:
		case ACT_THROWN:
		case ACT_HELD:
			com_rate_init( &com_wk->rate2, com_wk->param->rate2 ) ;
			break ;
		case ACT_OTHER:
			if( move_getup_ck( cmd_opp_info->move ) == 1 ) com_wk->script_on = 0 ;
			break ;
		case ACT_DOWN:
			com_wk->follow_on = 0 ;
			com_wk->script_on = 0 ;
			break ;
		case ACT_HOLD:
			if( com_hold_easy[cmd_pl] && cmd_info->act == ACT_STAND ) com_hold_answer() ;
			else if( ( ( cmd_info->life <= 60 && cmd_opp_info->life <= 60 )
			 || cmd_rand( 100 ) < ( 1.0F - com_level_no * 0.125F ) * ( 1.0F - ( Float )cmd_opp_info->life / life_max[cmd_opp] ) * 100.0F )
			 && cmd_info->act == ACT_STAND ) com_hold_answer() ;
			break ;
		}
	}
	nlLocate( 30, cmd_pl * 15 + 10 ) ;
	if( com_wk->script_on == 1 ) {
		if( ( cmd_info->act == ACT_THROW || cmd_info->act == ACT_HOLD_HIT ) && throw_next_len > 1 ) com_wk->script_on = 0 ;
		else com_script() ;
	} else {
		switch( cmd_info->act ) {
		case ACT_STAND:
			if( fight_stat == FS_PLAY && fight_stat != cmd_stat_old ) {
				if( game_mode == MODE_STORY || game_mode == MODE_TIME ) {
					round = 3 - difficult ;
					com_wk->act_wait = com_level->att_wait + cmd_rand( 15 - round - com_level_no ) + round ;
				} else if( game_mode == MODE_TRAINING ) com_wk->act_wait = 1 ;
				else com_wk->act_wait = com_level->att_wait + cmd_rand( 15 - com_level_no ) ;
				if( com_wk->act_wait != 0 ) com_wk->first_wait = 1 ;
				else {
					com_wk->first_wait = 0 ;
					com_wk->act_wait = com_level->att_wait + cmd_rand( com_level->att_rand ) ;
				}
			} else if( cmd_info->act != act_old[cmd_pl] ) com_attack_wait() ;
			if( cmd_back[cmd_pl] == 0 ) {
				if( ( ( cmd_info->ang - view_ang + cmd_pl * DEG( 180 ) + 0xAAA ) & 0xFFFF ) > 0x1554 && !( pl_dist < 1.8F ) && !com_wk->tag_follow ) com_step() ;
				else if( com_wk->quick == 1 ) com_attack() ;
				else if( com_wk->act_wait <= 0 ) {
					if( com_wk->follow_on == 1 ) com_follow() ;
					else com_opp_act() ;
					if( cmd_move == MOVE_NONE ) com_approach() ;
				} else if( com_wk->first_wait == 1 ) {
					com_wk->act_wait -- ;
					if( com_wk->act_wait <= 0 ) {
						com_wk->first_wait = 0 ;
						com_wk->act_wait = com_level->att_wait + cmd_rand( com_level->att_rand ) ;
						if( game_mode == MODE_TRAINING ) com_wk->act_wait = 0 ;
					}
				} else {
					com_approach() ;
					com_wk->act_wait -- ;
				}
			} else {
				if( com_wk->act_wait <= 0 ) {
					if( cmd_info->chr == AYANE && com_wk->follow_on == 1 && cmd_opp_info->act == ACT_HIT ) com_follow() ;
					else com_back() ;
				} else com_wk->act_wait -- ;
			}
			if( com_wk->script_on == 0 ) com_wall_ck() ;
			break ;
		case ACT_THROW:
			if( com_wk->act_from != ACT_THROWN ) com_next( COM_LIST_NEXT_THROW ) ;
			break ;
		case ACT_HOLD_HIT:
			if( com_wk->act_from != ACT_HELD ) com_next( COM_LIST_NEXT_HOLD ) ;
			break ;
		case ACT_GUARD:
			cmd_guard_set() ;
			break ;
		case ACT_STUN:
			com_speed() ;
			com_hold() ;
			break ;
		case ACT_HIT:
			com_ukemi() ;
			com_move_ca() ;
			break ;
		case ACT_THROWN:
			if( com_wk->act_from != ACT_THROW ) {
				if( cmd_info->move == MOVE_THROWN_PLAIN ) {
					if( move_time[cmd_pl] <= 1 ) {
						on = com_level->throw_break ;
						switch( act_old[cmd_pl] ) {
						case ACT_ATT:
						case ACT_AIR_ATT:
							on -= on >> 2 ;
							break ;
						case ACT_HOLD:
						case ACT_THROW_TRY:
							on >>= 1 ;
							break ;
						}
						if( com_rate_ck( on ) == 1 ) cmd_move = MOVE_THROW_BREAK ;
					}
				} else com_answer( COM_LIST_NEXT_THROW ) ;
			}
			com_ukemi() ;
			com_move_ca() ;
			break ;
		case ACT_HELD:
			if( com_wk->act_from != ACT_HOLD_HIT ) com_answer( COM_LIST_NEXT_HOLD ) ;
			com_ukemi() ;
			com_move_ca() ;
			break ;
		case ACT_DOWN:
			com_down() ;
			break ;
		case ACT_OTHER:
			if( move_getup_ck( cmd_info->move ) == 1 ) com_getup_att() ;
			break ;
		case ACT_DOWN_HIT:
			if( cmd_info->act != act_old[cmd_pl] ) opp_move_last[cmd_pl] = cmd_opp_info->move ;
			break ;
		case ACT_DOWN_ATT:
			if( cmd_info->chr == ZACK && cmd_info->move == MOVE_DOWN_ATT ) {
				if( move_time[cmd_pl] == 10 ) {
					if( nlRand() & 1 ) cmd_move = ZACK_DOWN_ATT_NEXT ;
				}
			}
			break ;
		}
	}
	if( cmd_opp_info->life <= 20 && ( cmd_move == MOVE_B2_LOW || cmd_move == MOVE_B3_LOW ) ) {
		if( cmd_opp_info->act != ACT_HOLD || cmd_opp_info->crouch != 1 || cmd_opp_info->part == PT_END ) {
			cmd_move = MOVE_NONE ;
			com_wk->script_on = 0 ;
		}
	}
	if( cmd_move != MOVE_NONE ) cmd_info->move_next = cmd_move ;
	com_guard() ;
}

/* a move by what the other player is doing */
void com_opp_act( void )
{
	switch( cmd_opp_info->act ) {
	case ACT_STAND:
	case ACT_GUARD:
	case ACT_DOWN_ATT:
		com_opp_free() ;
		break ;
	case ACT_HELD:
		com_opp_free() ;
		break ;
	case ACT_AIR_ATT:
	case ACT_ATT:
	case ACT_HOLD:
	case ACT_THROW_TRY:
		if( move_getup_att_ck( cmd_opp_info->move ) == 1 ) com_vs_getup() ;
		else if( ( cmd_opp_info->part == PT_END && cmd_opp_info->move_next == MOVE_NONE ) || move_hold_ck( cmd_opp_info->move ) == 1 ) com_opp_free() ;
		else com_near() ;
		break ;
	case ACT_JUMP:
		if( cmd_opp_info->jump_part == JP_UP || cmd_opp_info->jump_part == JP_DOWN ) {
			if( pl_dist < 1.8F ) {
				if( com_wk->jump_rate >= ( Uint8 )nlRand() ) { com_list_set( COM_LIST_VS_ATT ) ; }
				else { com_list_set( COM_LIST_VS_JUMP ) ; }
			}
		} else com_opp_free() ;
		break ;
	case ACT_HIT:
		com_opp_air() ;
		break ;
	case ACT_STUN:
		com_stand() ;
		break ;
	case ACT_DOWN:
		com_opp_down() ;
		break ;
	case ACT_OTHER:
		if( game_mode != MODE_TRAINING || dummy_no >= DUMMY_COM ) {
			if( move_getup_ck( cmd_opp_info->move ) == 1 ) com_vs_getup() ;
			else com_opp_free() ;
		}
		break ;
	}
}

/* a move after its own attack */
void com_follow( void )
{
	if( cmd_opp_info->act == ACT_HIT ) {
		com_opp_air() ;
		com_wk->follow_on = 0 ;
	} else if( cmd_opp_info->act == ACT_DOWN ) {
		com_opp_down() ;
		com_rate_init( &com_wk->rate, com_param->rate ) ;
		com_wk->follow_on = 0 ;
	} else if( move_getup_ck( cmd_opp_info->move ) == 1 || move_getup_att_ck( cmd_opp_info->move ) == 1 ) {
		com_rate_init( &com_wk->rate, com_param->rate ) ;
		com_wk->follow_on = 0 ;
	} else if( com_wk->att_result == COM_RESULT_HIT ) com_stand() ;
	else if( ( ( cmd_opp_info->act == ACT_ATT || cmd_opp_info->act == ACT_AIR_ATT || cmd_opp_info->act == ACT_HOLD || cmd_opp_info->act == ACT_THROW_TRY )
	 && ( cmd_opp_info->part != PT_END || cmd_opp_info->move_next != MOVE_NONE ) ) || cmd_opp_info->move == MOVE_DASH_FRONT || cmd_opp_info->move == MOVE_CROUCH_DASH_FRONT ) {
		com_near() ;
		com_wk->follow_on = 0 ;
	} else if( com_rate_ck( com_level->follow ) == 1 ) com_stand() ;
	else {
		com_near() ;
		com_wk->follow_on = 0 ;
	}
	com_wk->tag_follow = 0 ;
}

/* a move with the back turned */
void com_back( void )
{
	Float dist ;

	if( game_mode == MODE_TRAINING && dummy_no < DUMMY_COM ) dist = 7.2F ;
	else dist = 1.8F ;
	if( pl_dist <= dist ) {
		switch( cmd_opp_info->act ) {
		case ACT_GUARD:
		case ACT_STUN:
		case ACT_HIT:
		case ACT_THROWN:
		case ACT_HELD:
		case ACT_DOWN_ATT:
			com_list_set( COM_LIST_BACK ) ;
			break ;
		case ACT_AIR_ATT:
		case ACT_ATT:
		case ACT_HOLD:
		case ACT_THROW_TRY:
			if( cmd_opp_info->part == PT_END && cmd_opp_info->move_next == MOVE_NONE ) {
				if( nlRand() & 1 ) { com_list_set( COM_LIST_BACK ) ; }
				else { com_list_set( COM_LIST_BACK_TURN ) ; }
			} else { com_list_set( COM_LIST_BACK_TURN ) ; }
			break ;
		case ACT_STAND:
		case ACT_JUMP:
		case ACT_THROW:
		case ACT_HOLD_HIT:
			if( nlRand() & 1 ) { com_list_set( COM_LIST_BACK ) ; }
			else { com_list_set( COM_LIST_BACK_TURN ) ; }
			break ;
		case ACT_OTHER:
			if( !move_getup_ck( cmd_opp_info->move ) ) {
				if( nlRand() & 1 ) { com_list_set( COM_LIST_BACK ) ; }
				else { com_list_set( COM_LIST_BACK_TURN ) ; }
			}
			break ;
		case ACT_DOWN:
		case ACT_DOWN_HIT:
			if( com_rate_ck( com_level->walk ) == 1 && cmd_info->chr != AYANE && cmd_info->chr != HELENA ) cmd_move = MOVE_TURNED_BACK ;
			break ;
		}
	} else if( com_rate_ck( com_level->walk ) == 1 ) {
		if( cmd_info->chr == AYANE ) cmd_move = AYANE_WALK_IN ;
		else if( cmd_info->chr == HELENA ) {
			if( cmd_info->stance == STANCE_NONE ) cmd_move = HELENA_WALK_IN ;
			else cmd_move = HELENA_STANCE_TURNED ;
		} else cmd_move = MOVE_TURNED_BACK ;
	}
}

/* a move while the other player is free to act */
void com_opp_free( void )
{
	Uint8 no ;

	if( com_wk->log_late == 1 && cmd_opp_info->part == PT_END ) {
		com_wk->log_late = 0 ;
		com_opp_late() ;
	} else if( ( act_old[cmd_pl] >= ACT_STUN && act_old[cmd_pl] <= ACT_DOWN ) || act_old[cmd_pl] == ACT_DOWN_HIT ) {
		if( com_level_no >= 3 && difficult != 0 && cmd_opp_info->part == PT_END && att_left[cmd_opp] >= 5 && com_still_ck() == 1 ) {
			com_rate_add_all( &com_wk->rate, 10, 10, -10, -10 ) ;
			com_opp_late() ;
		} else com_near() ;
	} else if( act_old[cmd_pl] == ACT_GUARD ) {
		if( com_level_no >= 3 && difficult != 0 && cmd_opp_info->part == PT_END && com_still_ck() == 1 ) com_opp_late() ;
		else com_near() ;
	} else if( act_old[cmd_pl] == ACT_OTHER && move_old[cmd_pl] == MOVE_AWAY_TOP ) {
		if( com_level_no >= 3 && difficult != 0 && cmd_opp_info->part == PT_END && com_still_ck() == 1 ) com_opp_late() ;
		else com_stand() ;
	} else {
		no = com_log_get() ;
		if( no != COM_LOG_NONE ) com_log_answer( no ) ;
		else com_stand() ;
	}
}

/* a move the computer player starts itself, by the kind its weights pick and the distance */
void com_stand( void )
{
	com_wk->answer = 0 ;
	if( cmd_opp_info->act == ACT_STUN ) com_wk->kind_pick = com_rate_get2( &com_wk->rate ) ;
	else if( com_kind_old[cmd_pl] == COM_ATT_LOW ) {
		com_wk->kind_pick = COM_ATT_LOW ;
		while( ( com_wk->kind_pick = com_rate_get( &com_wk->rate ) ) == COM_ATT_LOW ) ;
	} else com_wk->kind_pick = com_rate_get( &com_wk->rate ) ;
	switch( com_wk->kind_pick ) {
	case COM_ATT:
		com_kind_old[cmd_pl] = com_wk->kind_pick ;
		if( pl_dist <= com_param->dist[0] ) { com_list_set( COM_LIST_ATT ) ; }
		else if( pl_dist <= com_param->dist[1] ) { com_list_set( COM_LIST_ATT2 ) ; }
		else if( pl_dist <= com_param->dist[2] ) { com_list_set( COM_LIST_ATT3 ) ; }
		if( game_mode == MODE_TRAINING && dummy_no < DUMMY_COM ) { com_list_set( COM_LIST_ATT ) ; }
		break ;
	case COM_ATT_LOW:
		com_kind_old[cmd_pl] = com_wk->kind_pick ;
		if( pl_dist <= com_param->dist[0] ) { com_list_set( COM_LIST_LOW ) ; }
		else if( pl_dist <= com_param->dist[1] ) { com_list_set( COM_LIST_LOW2 ) ; }
		else if( pl_dist <= com_param->dist[2] ) { com_list_set( COM_LIST_LOW3 ) ; }
		if( game_mode == MODE_TRAINING && dummy_no < DUMMY_COM ) { com_list_set( COM_LIST_LOW ) ; }
		break ;
	case COM_ATT_THROW:
		if( com_miss_ck( cmd_opp_info ) == 1 && pl_dist < 1.8F ) {
			com_kind_old[cmd_pl] = com_wk->kind_pick ;
			if( cmd_lane[cmd_opp] == 0 ) {
				if( cmd_opp_info->crouch == 0 ) com_open_get( COM_LIST_THROW, COM_OPEN_THROW ) ;
				else com_open_get( COM_LIST_THROW_LOW, COM_OPEN_THROW_LOW ) ;
			} else { com_list_set( COM_LIST_THROW_SIDE ) ; }
		}
		break ;
	case COM_ATT_HOLD:
		if( com_miss_ck( cmd_opp_info ) == 1 && pl_dist < 1.8F ) {
			if( cmd_opp_info->crouch == 0 ) com_open_get( COM_LIST_HOLD, COM_OPEN_HOLD ) ;
			else com_open_get( COM_LIST_HOLD_LOW, COM_OPEN_HOLD_LOW ) ;
		}
		break ;
	}
}

/* a move while the other player is still at the end of one, and so slow to act */
void com_opp_late( void )
{
	com_wk->answer = 0 ;
	if( att_left[cmd_opp] >= 12 ) com_wk->kind_pick = com_rate_get( &com_wk->rate ) ;
	else com_wk->kind_pick = com_rate_get2( &com_wk->rate ) ;
	switch( com_wk->kind_pick ) {
	case COM_ATT:
		if( pl_dist <= com_param->dist[0] ) { com_list_set( COM_LIST_ATT ) ; }
		else if( pl_dist <= com_param->dist[1] ) { com_list_set( COM_LIST_ATT2 ) ; }
		else if( pl_dist <= com_param->dist[2] ) { com_list_set( COM_LIST_ATT3 ) ; }
		break ;
	case COM_ATT_LOW:
		if( pl_dist <= com_param->dist[0] ) { com_list_set( COM_LIST_LOW ) ; }
		else if( pl_dist <= com_param->dist[1] ) { com_list_set( COM_LIST_LOW2 ) ; }
		else if( pl_dist <= com_param->dist[2] ) { com_list_set( COM_LIST_LOW3 ) ; }
		break ;
	case COM_ATT_THROW:
		if( com_miss_ck( cmd_opp_info ) == 1 && pl_dist < 1.8F ) {
			if( cmd_lane[cmd_pl] == 0 ) {
				if( cmd_opp_info->crouch == 0 ) { com_list_set( COM_LIST_THROW_LATE ) ; }
				else { com_list_set( COM_LIST_THROW_LATE_LOW ) ; }
			} else { com_list_set( COM_LIST_THROW_SIDE ) ; }
		}
		break ;
	case COM_ATT_HOLD:
		if( com_miss_ck( cmd_opp_info ) == 1 && pl_dist < 1.8F ) {
			if( cmd_opp_info->crouch == 0 ) com_open_get( COM_LIST_HOLD, COM_OPEN_HOLD ) ;
			else com_open_get( COM_LIST_HOLD_LOW, COM_OPEN_HOLD_LOW ) ;
		}
		break ;
	}
}

/* an answer to the attack it expects, or sees coming */
void com_near( void )
{
	Uint8 no ;
	Uint16 max ;
	Sint16 time ;
	Uint16 rate ;
	Uint8 on ;

	no = com_log_get() ;
	if( no != COM_LOG_NONE ) com_log_answer( no ) ;
	else {
		com_wk->answer = 1 ;
		max = 32 ;
		time = move_time[cmd_opp] - 10 ;
		if( time < 0 ) time = 0 ;
		else if( time > max ) time = max ;
		rate = com_level->see + com_level->see_add / max * time ;
		if( rate > 0xFF ) rate = 0xFF ;
		if( com_rate_ck( rate ) == 1 ) {
			com_wk->kind_pick = com_att_kind() ;
			if( com_wk->kind_pick == COM_ATT_NONE ) com_wk->kind_pick = com_expect_get() ;
		} else com_wk->kind_pick = com_expect_get() ;
		switch( com_wk->kind_pick ) {
		case COM_ATT:
			if( pl_dist < 1.8F ) {
				if( ( com_wk->expect == COM_ATT && com_rate_ck( com_wk->expect_rate ) ) || ( com_wk->expect2 == COM_ATT && com_rate_ck( com_wk->expect2_rate ) ) ) on = 1 ;
				else on = 0 ;
				if( on && ( cmd_opp_info->hold_no == HOLD_MID2 || cmd_opp_info->hold_no == HOLD_MID ) ) {
					if( com_rate_ck( com_wk->odd_rate ) ) { com_list_set( COM_LIST_VS_MID3 ) ; }
					else { com_list_set( COM_LIST_VS_MID2 ) ; }
				} else {
					if( cmd_opp_info->hold_no == HOLD_MID2 ) { com_list_set( COM_LIST_VS_MID2 ) ; }
					/* never so: Tecmo's slip, the test before it is meant for HOLD_MID */
					else if( cmd_opp_info->hold_no == HOLD_MID2 ) { com_list_set( COM_LIST_VS_MID3 ) ; }
					else { com_list_set( COM_LIST_VS_ATT ) ; }
					if( cmd_opp_info->att_height == 0 && cmd_move == MOVE_BACK && on ) cmd_move = MOVE_CROUCH_BACK ;
				}
			}
			break ;
		case COM_ATT_LOW:
			if( pl_dist < 1.8F ) {
				on = com_expect_ck( COM_ATT_LOW ) ;
				if( on && ( cmd_opp_info->hold_no == HOLD_LOW2 || cmd_opp_info->hold_no == HOLD_LOW ) ) {
					if( com_rate_ck( com_wk->odd_rate_low ) ) { com_list_set( COM_LIST_VS_LOW5 ) ; }
					else { com_list_set( COM_LIST_VS_LOW4 ) ; }
				} else { com_list_set( COM_LIST_VS_LOW ) ; }
			}
			break ;
		case COM_ATT_THROW:
			if( com_miss_ck( cmd_info ) == 1 && pl_dist < 1.8F ) {
				if( cmd_lane[cmd_pl] == 0 ) {
					if( cmd_opp_info->crouch == 0 ) { com_list_set( COM_LIST_VS_THROW ) ; }
					else { com_list_set( COM_LIST_VS_THROW_LOW ) ; }
				}
			}
			break ;
		case COM_ATT_HOLD:
			if( pl_dist < 1.8F ) {
				if( cmd_opp_info->crouch == 0 ) { com_list_set( COM_LIST_VS_HOLD ) ; }
				else { com_list_set( COM_LIST_VS_HOLD_LOW ) ; }
			}
			break ;
		}
	}
}

/* a move against the other player in the air, by its height over the floor */
void com_opp_air( void )
{
	Float y ;

	y = floor_y( cmd_opp_info->x, cmd_opp_info->z ) ;
	if( pl_dist < 2.0F ) {
		if( cmd_opp_info->fall == 0 ) com_stand() ;
		else if( cmd_opp_info->y < y + 2.5F ) {
			if( cmd_opp_info->fly == FP_DOWN ) {
				if( com_rate_ck( com_level->air_att ) == 1 || com_wk->tag_follow ) {
					if( cmd_opp_info->y >= y + com_param->high[0] ) { com_list_set( COM_LIST_AIR_HIGH ) ; }
					else if( cmd_opp_info->y >= y + com_param->high[1] ) { com_list_set( COM_LIST_AIR ) ; }
					else if( cmd_opp_info->life > 30 ) { com_list_set( COM_LIST_AIR_LOW ) ; }
				} else com_wk->act_wait = com_level->att_wait + cmd_rand( com_level->att_rand ) ;
			} else if( com_wk->tag_follow ) {
				if( cmd_opp_info->y >= y + com_param->high[0] ) { com_list_set( COM_LIST_AIR_HIGH ) ; }
				else if( cmd_opp_info->y >= y + com_param->high[1] ) { com_list_set( COM_LIST_AIR ) ; }
			}
		}
	}
}

/* a move against the other player lying down */
void com_opp_down( void )
{
	COM_DOWN *list ;
	Sint16 time ;
	Uint16 on ;

	if( pl_dist <= 2.8F && cmd_opp_info->lying == 1 && cmd_opp_info->life > 30 && com_wk->down_done == 0 ) {
		if( cmd_info->chr == BANKOTSUBOU ) on = 1 ;
		else on = com_rate_ck( com_level->down_att ) ;
		if( on == 1 ) {
			if( pl_dist <= 1.8F ) list = ( COM_DOWN * )com_list_get( cmd_pl, COM_LIST_DOWN ) ;
			else list = ( COM_DOWN * )com_list_get( cmd_pl, COM_LIST_DOWN_FAR ) ;
			time = ( cmd_wait[cmd_opp] >> 2 ) + cmd_rand( ( 7 - com_level_no ) * 2 ) + 20 ;
			while( time <= list->time ) list ++ ;
			cmd_move = list->move ;
			com_wk->down_done = 1 ;
		}
	}
	if( 180 - down_max[cmd_opp] > 120 ) {
		if( pl_dist <= 1.8F && cmd_info->stance == STANCE_NONE && cmd_back[cmd_pl] == 0 && cmd_info->life < cmd_opp_info->life ) cmd_move = com_down_move[cmd_info->chr] ;
	}
}
/* the answer to an attack the other player makes while getting up, close by: a step back, a guard or a hold */
void com_vs_getup( void )
{
	PL_INFO *opp ;
	COM_WORK *com ;

	if( pl_dist < 2.3F && com_wk->getup_att_done == 0 ) {
		if( cmd_info->stance == STANCE_NONE ) {
			opp = cmd_opp_info ;
			com = com_wk ;
			if( ( opp->act == ACT_ATT || opp->act == ACT_AIR_ATT ) && opp->part != PT_END ) {
				if( cmd_back[cmd_pl] == 0 ) {
					if( com->getup_att_rate >= ( Uint8 )nlRand() ) { com_common_set( COM_COMMON_ATT ) ; }
					else { com_common_set( COM_COMMON_LOW ) ; }
				} else {
					if( com->getup_att_rate >= ( Uint8 )nlRand() ) { com_common_set( COM_COMMON_BACK_ATT ) ; }
					else { com_common_set( COM_COMMON_BACK_LOW ) ; }
				}
			}
		}
	}
}

/* a move from the character's list no */
void com_list_set( Uint8 no )
{
	Sint32 list ;

	list = com_list_get( cmd_pl, no ) ;
	if( !list ) return ;
	cmd_move = com_move_get( ( COM_MOVE * )list ) ;
}

/* a move from the common list no */
void com_common_set( Uint8 no )
{
	Sint32 list ;

	list = com_common_list[no] ;
	if( !list ) return ;
	cmd_move = com_move_get( ( COM_MOVE * )list ) ;
}

/* goes on with a string: the move that follows the one being played, asked for as soon as it can be, or some
   frames later */
void com_next( Uint8 no )
{
	Sint32 list ;

	list = com_list_get( cmd_pl, no ) ;
	if( list == 0 ) return ;
	if( move_time[cmd_pl] == 3 ) {
		if( throw_next_len == 1 && cmd_info->chr != HAYABUSA ) {
			com_wk->wait_on = 0 ;
			if( com_rate_ck( com_level->next ) == 1 ) com_next_set( ( COM_NEXT * )list ) ;
		} else {
			com_wk->wait_on = 1 ;
			if( cmd_rand( 100 ) < 10 ) com_wk->wait = throw_next_from[cmd_pl] ;
			else com_wk->wait = throw_next_from[cmd_pl] + com_level->wait + cmd_rand( com_level->wait_rand ) ;
		}
	}
	if( com_wk->wait_on == 1 ) {
		if( throw_next_ok[cmd_pl] == 1 ) {
			com_wk->wait -- ;
			if( com_wk->wait <= 0 || move_time[cmd_pl] >= throw_next_to ) {
				com_next_set( ( COM_NEXT * )list ) ;
				com_wk->wait_on = 0 ;
			}
		} else com_wk->wait_on = 0 ;
	}
}

void com_next_set( COM_NEXT *list )
{
	while( list->move != MOVE_NONE ) {
		if( list->move == cmd_info->move ) {
			cmd_move = list->next ;
			break ;
		}
		list ++ ;
	}
}

/* the answer to the string the other player is in, from their own list */
void com_answer( Uint8 no )
{
	Sint32 list ;

	list = com_list_get( cmd_opp, no ) ;
	if( list == 0 ) return ;
	if( game_mode == MODE_TRAINING && dummy_no < DUMMY_COM ) return ;
	if( move_time[cmd_pl] <= 1 ) {
		/* the answer always waits */
		if( 0 ) com_wk->wait_on = 0 ;	/* an arm was switched off here, the field is a guess; forced */
		else {
			com_wk->wait_on = 1 ;
			if( cmd_rand( 100 ) > 90 ) com_wk->wait = throw_next_from[cmd_pl] ;
			else if( act_old[cmd_pl] == ACT_THROWN ) com_wk->wait = throw_next_from[cmd_pl] + ( com_level->wait >> 1 ) + cmd_rand( com_level->wait_rand * 2 ) ;
			else com_wk->wait = throw_next_from[cmd_pl] + com_level->wait + cmd_rand( com_level->wait_rand ) ;
			if( game_mode == MODE_ATTRACT ) com_wk->wait += 5 ;
		}
	}
	if( com_wk->wait_on == 1 ) {
		if( throw_next_ok[cmd_pl] == 1 ) {
			com_wk->wait -- ;
			if( com_wk->wait <= 0 || move_time[cmd_pl] >= throw_next_to ) {
				com_answer_set( ( COM_NEXT * )list ) ;
				com_wk->wait_on = 0 ;
			}
		} else com_wk->wait_on = 0 ;
	}
}

void com_answer_set( COM_NEXT *list )
{
	while( list->move != MOVE_NONE ) {
		if( list->move == cmd_opp_info->move ) {
			cmd_move = list->answer ;
			break ;
		}
		list ++ ;
	}
}

/* a script from its first step: one all characters share from COM_SCRIPT_COMMON on, else the character's */
void com_script_set( Uint16 no )
{
	com_wk->script_on = 1 ;
	com_wk->script_cnt = 0 ;
	if( no >= COM_SCRIPT_COMMON ) com_wk->script = com_common_script[no - COM_SCRIPT_COMMON] ;
	else com_wk->script = com_wk->script_list[no] ;
	com_wk->roll = 0 ;
	com_wk->unk_F2 = 0 ;
}

/* a computer player's script, or one cmd_place_main plays: step after step until one has to wait */
void com_script( void )
{
	Sint32 x ;		/* not used */
	Uint8 done ;
	Uint16 move ;
	Sint32 i ;
	CMD_SCRIPT *p ;
	CMD_SCRIPT *q ;

	done = 0 ;
	while( done == 0 && com_wk->script_on == 1 ) {
		switch( com_wk->script->op ) {
		case SC_MOVE:
			if( act_free_ck() == 1 ) {
				if( cmd_back[cmd_pl] == 0 ) {
					cmd_move = com_wk->script->arg ;
					com_wk->script ++ ;
				} else com_wk->script_on = 0 ;
			}
			done = 1 ;
			break ;
		case SC_MOVE_BACK:
			if( act_free_ck() == 1 ) {
				if( cmd_back[cmd_pl] == 1 ) {
					cmd_move = com_wk->script->arg ;
					com_wk->script ++ ;
				} else com_wk->script_on = 0 ;
			}
			done = 1 ;
			break ;
		case SC_NEXT:
			if( COM_ACT_MOVE( cmd_info->act ) && cmd_info->move_next == MOVE_NONE && ( att_next_ok[cmd_pl] == 1 || throw_next_ok[cmd_pl] == 1 ) ) {
				cmd_move = com_wk->script->arg ;
				com_wk->script ++ ;
			}
			if( cmd_info->act == ACT_STAND ) com_wk->script_on = 0 ;
			done = 1 ;
			break ;
		case SC_MOVE_JUMP:
			if( cmd_info->act == ACT_JUMP ) {
				cmd_move = com_wk->script->arg ;
				com_wk->script ++ ;
			}
			if( cmd_info->act == ACT_STAND ) com_wk->script_on = 0 ;
			done = 1 ;
			break ;
		case SC_MOVE_NOW:
			cmd_move = com_wk->script->arg ;
			com_wk->script ++ ;
			done = 1 ;
			break ;
		case SC_THROW:
			if( act_free_ck() == 1 && cmd_opp_info->act != ACT_STUN ) {
				cmd_move = com_throw_tbl[cmd_info->chr] + com_wk->script->arg ;
				if( mode_sel == MODE_TAG && cmd_opp_info->crouch == 0 ) {
					if( nlRand() & 1 ) {
						if( tag_throw_ck3( cmd_pl ) && com_tag_throw3[cmd_info->chr] && ( nlRand() & 1 ) ) cmd_move = com_tag_throw3[cmd_info->chr] ;
					} else if( nlRand() & 1 ) {
						if( ( nlRand() & 1 ) && tag_throw_ck2( cmd_pl ) && com_tag_throw2[cmd_info->chr] ) cmd_move = com_tag_throw2[cmd_info->chr] ;
						else if( tag_throw_ck( cmd_pl ) && com_tag_throw[cmd_info->chr] ) cmd_move = com_tag_throw[cmd_info->chr] ;
					}
				}
			} else com_wk->script_on = 0 ;
			com_wk->script ++ ;
			done = 1 ;
			break ;
		case SC_HOLD:
			if( act_free_ck2() == 1 && com_wk->script_cnt == 0 ) {
				if( com_log_on == 1 && move_hold_ck( com_wk->script->arg ) ) {
					move = com_wk->log[com_log_ans].move ;
					hold_time_get( move, cmd_opp ) ;
					com_wk->script_cnt = time_start - 12 ;
					if( ( cmd_opp_info->act == ACT_ATT || cmd_opp_info->act == ACT_AIR_ATT ) ) {
						if( cmd_opp_info->move == move && cmd_opp_info->part != PT_END ) com_wk->script_cnt -= move_time[cmd_opp] ;
						else if( cmd_opp_info->move == com_wk->log[( com_log_ans - 1 ) & ( COM_LOG_MAX - 1 )].move && cmd_opp_info->part == PT_END ) com_wk->script_cnt += att_left[cmd_opp] ;
					}
					if( com_wk->script_cnt <= 1 ) {
						cmd_move = com_wk->script->arg ;
						com_wk->script_cnt = 1 ;
					}
				} else {
					cmd_move = com_wk->script->arg ;
					com_wk->script_cnt = 1 ;
				}
			} else if( com_wk->script_cnt > 1 ) {
				com_wk->script_cnt -- ;
				if( com_wk->script_cnt == 1 ) {
					cmd_move = com_wk->script->arg ;
					com_wk->script_cnt = 1 ;
				}
			} else if( com_wk->script_cnt == 1 ) {
				if( cmd_info->act == ACT_HOLD_HIT || ( cmd_info->act == ACT_OTHER && cmd_info->move == MOVE_AWAY_TOP )
				 || ( cmd_info->act == ACT_OTHER && cmd_info->chr == KASUMI && cmd_info->move == KASUMI_AWAY ) ) {
					com_wk->script ++ ;
					com_wk->script_cnt = 0 ;
				} else if( cmd_info->act != ACT_HOLD ) com_wk->script_on = 0 ;
			}
			done = 1 ;
			break ;
		case SC_MOVE_LYING:
			if( act_free_ck() == 1 ) {
				if( cmd_opp_info->lying == 1 ) {
					cmd_move = com_wk->script->arg ;
					com_wk->script ++ ;
				} else com_wk->script_on = 0 ;
			}
			done = 1 ;
			break ;
		case SC_NEXT_OK:
			if( COM_ACT_MOVE( cmd_info->act ) && cmd_info->move_next == MOVE_NONE && att_next_ok[cmd_pl] == 1 ) {
				if( cmd_ok( com_wk->script->arg ) == 1 ) {
					cmd_move = NEXT_TBL( cmd_pl )[com_wk->script->arg].move ;
					com_wk->script ++ ;
				} else {
					cmd_move = NEXT_TBL( cmd_pl )[com_wk->script->arg].move_ng ;
					com_wk->script_on = 0 ;
				}
			} else if( cmd_info->act == ACT_STAND ) com_wk->script_on = 0 ;
			done = 1 ;
			break ;
		case SC_WAIT:
			if( act_free_ck() == 1 ) {
				if( com_wk->script_cnt == 0 ) com_wk->script_cnt = com_wk->script->arg ;
				com_script_wait() ;
			}
			done = 1 ;
			break ;
		case SC_TIME:
			if( com_wk->script_cnt == 0 ) com_wk->script_cnt = com_wk->script->arg ;
			com_script_wait() ;
			done = 1 ;
			break ;
		case SC_GETUP:
			cmd_move = getup_move_get( cmd_pl, com_wk->script->arg ) ;
			com_wk->script ++ ;
			done = 1 ;
			break ;
		case SC_WAIT_RAND:
			if( act_free_ck() == 1 ) {
				if( com_wk->script_cnt == 0 ) com_wk->script_cnt = cmd_rand( com_wk->script->arg ) ;
				com_script_wait() ;
			}
			done = 1 ;
			break ;
		case SC_WAIT_LEVEL:
			if( act_free_ck() == 1 ) {
				if( com_wk->script_cnt == 0 ) com_wk->script_cnt = com_wk->script->arg * ( 7 - com_level_no ) >> 4 ;
				com_script_wait() ;
			}
			done = 1 ;
			break ;
		case SC_WALK:
			if( act_free_ck() == 1 ) {
				if( com_wk->script_cnt == 0 ) com_wk->script_cnt = com_wk->script->arg ;
				com_script_wait() ;
			}
			if( !cmd_back[cmd_pl] ) com_approach() ;
			done = 1 ;
			break ;
		case SC_WALK_RAND:
			if( act_free_ck() == 1 ) {
				if( com_wk->script_cnt == 0 ) com_wk->script_cnt = cmd_rand( com_wk->script->arg ) ;
				com_script_wait() ;
			}
			if( !cmd_back[cmd_pl] ) com_approach() ;
			done = 1 ;
			break ;
		case SC_WALK_LEVEL:
			if( act_free_ck() == 1 ) {
				if( com_wk->script_cnt == 0 ) com_wk->script_cnt = com_wk->script->arg * ( 7 - com_level_no ) >> 4 ;
				com_script_wait() ;
			}
			if( !cmd_back[cmd_pl] ) com_approach() ;
			done = 1 ;
			break ;
		case SC_WAIT_NEXT:
			if( com_wk->script_cnt == 0 ) {
				com_wk->script_cnt = com_wk->script->arg ;
				if( com_wk->script_cnt == 0 ) {
					com_wk->script ++ ;
					break ;
				}
			}
			if( att_next_ok[cmd_pl] == 1 && cmd_info->move_next == MOVE_NONE && cmd_info->move_stat == MV_CANCEL ) com_script_wait() ;
			if( throw_next_ok[cmd_pl] == 1 && cmd_info->move_next == MOVE_NONE && !throw_next_lock[cmd_pl] ) com_script_wait() ;
			if( cmd_info->act == ACT_STAND ) com_wk->script_on = 0 ;
			done = 1 ;
			break ;
		case SC_WAIT_NEXT_RAND:
			if( com_wk->script_cnt == 0 ) {
				com_wk->script_cnt = cmd_rand( com_wk->script->arg ) ;
				if( com_wk->script_cnt == 0 ) {
					com_wk->script ++ ;
					break ;
				}
			}
			if( ( att_next_ok[cmd_pl] == 1 || throw_next_ok[cmd_pl] == 1 ) && cmd_info->move_next == MOVE_NONE && cmd_info->move_stat == MV_CANCEL ) com_script_wait() ;
			if( throw_next_ok[cmd_pl] == 1 && cmd_info->move_next == MOVE_NONE && !throw_next_lock[cmd_pl] ) com_script_wait() ;
			if( cmd_info->act == ACT_STAND ) com_wk->script_on = 0 ;
			done = 1 ;
			break ;
		case SC_KEEP:
			if( com_wk->script_cnt == 0 ) com_wk->script_cnt = com_wk->script->arg ;
			cmd_move = move_next_old[cmd_pl] ;
			com_script_wait() ;
			done = 1 ;
			break ;
		case SC_KEEP_RAND:
			if( com_wk->script_cnt == 0 ) com_wk->script_cnt = cmd_rand( com_wk->script->arg ) ;
			cmd_move = move_next_old[cmd_pl] ;
			com_script_wait() ;
			done = 1 ;
			break ;
		case SC_KEEP_LEVEL:
			if( com_wk->script_cnt == 0 ) com_wk->script_cnt = com_wk->script->arg * ( 7 - com_level_no ) >> 4 ;
			cmd_move = move_next_old[cmd_pl] ;
			com_script_wait() ;
			done = 1 ;
			break ;
		case SC_KEEP_OPP_ACT:
			if( cmd_opp_info->act != com_wk->script->arg ) cmd_move = move_next_old[cmd_pl] ;
			else com_wk->script ++ ;
			done = 1 ;
			break ;
		case SC_KEEP_OPP_ATT:
			if( ( cmd_opp_info->act == ACT_ATT || cmd_opp_info->act == ACT_AIR_ATT || cmd_opp_info->act == ACT_HOLD || cmd_opp_info->act == ACT_THROW_TRY )
			 && ( cmd_opp_info->part != PT_END || cmd_opp_info->move_next != MOVE_NONE ) ) cmd_move = move_next_old[cmd_pl] ;
			else com_wk->script ++ ;
			done = 1 ;
			break ;
		case SC_KEEP_MOVE:
			if( ( ( cmd_opp_info->act == ACT_ATT || cmd_opp_info->act == ACT_AIR_ATT ) && cmd_opp_info->move == com_wk->script->arg && cmd_opp_info->part == PT_END )
			 || ( cmd_opp_info->move != com_wk->script->arg && move_old[cmd_opp] == com_wk->script->arg ) ) com_wk->script ++ ;
			else cmd_move = move_next_old[cmd_pl] ;
			done = 1 ;
			break ;
		case SC_OPP_END:
			if( ( ( cmd_opp_info->act == ACT_ATT || cmd_opp_info->act == ACT_AIR_ATT ) && cmd_opp_info->move == com_wk->script->arg && cmd_opp_info->part == PT_END )
			 || ( cmd_opp_info->move != com_wk->script->arg && move_old[cmd_opp] == com_wk->script->arg ) ) com_wk->script ++ ;
			done = 1 ;
			break ;
		case SC_MOVE_TIME:
			if( move_time[cmd_pl] >= com_wk->script->arg ) com_wk->script ++ ;
			else done = 1 ;
			break ;
		case SC_MOVE_CK:
			if( cmd_info->move == com_wk->script->arg ) {
				com_wk->script ++ ;
				com_wk->script_cnt = 0 ;
				break ;
			}
			done = 1 ;
			break ;
		case SC_OPP_MOVE_CK:
			if( cmd_opp_info->move == com_wk->script->arg ) {
				com_wk->script ++ ;
				com_wk->script_cnt = 0 ;
				break ;
			}
			done = 1 ;
			break ;
		case SC_ACT_CK:
			if( cmd_info->act == com_wk->script->arg ) {
				com_wk->script ++ ;
				com_wk->script_cnt = 0 ;
				break ;
			}
			done = 1 ;
			break ;
		case SC_OPP_ACT_CK:
			if( cmd_opp_info->act == com_wk->script->arg ) {
				com_wk->script ++ ;
				com_wk->script_cnt = 0 ;
				break ;
			}
			done = 1 ;
			break ;
		case SC_ACT_NEXT:
			if( com_wk->script_cnt == 0 || ( com_wk->script_cnt == 1 && cmd_info->act != act_old[cmd_pl] ) ) {
				if( cmd_info->act == com_wk->script->arg ) {
					com_wk->script ++ ;
					com_wk->script_cnt = 0 ;
					break ;
				}
				if( com_wk->script_cnt == 1 ) {
					com_wk->script_on = 0 ;
					break ;
				} else com_wk->script_cnt = 1 ;
			}
			done = 1 ;
			break ;
		case SC_MOVE_NEXT:
			if( com_wk->script_cnt == 0 || ( com_wk->script_cnt == 1 && cmd_info->move != move_old[cmd_pl] ) ) {
				if( cmd_info->move == com_wk->script->arg ) {
					com_wk->script ++ ;
					com_wk->script_cnt = 0 ;
					break ;
				}
				if( com_wk->script_cnt == 1 ) {
					com_wk->script_on = 0 ;
					break ;
				} else com_wk->script_cnt = 1 ;
			}
			done = 1 ;
			break ;
		case SC_LIST:
			if( com_list_done == 0 ) {
				if( act_free_ck() == 1 ) {
					i = ( Sint32 )com_wk->script ;
					cmd_move = com_move_get( ( COM_MOVE * )com_wk->move_list[com_wk->script->arg] ) ;
					if( ( CMD_SCRIPT * )i == com_wk->script ) com_wk->script ++ ;
				}
				com_list_done = 1 ;
			} else {
				cmd_move = MOVE_NONE ;
				com_wk->script ++ ;
			}
			done = 1 ;
			break ;
		case SC_LIST_NEXT:
			if( com_list_done == 0 ) {
				if( COM_ACT_MOVE( cmd_info->act ) && cmd_info->move_next == MOVE_NONE && att_next_ok[cmd_pl] == 1 ) {
					i = ( Sint32 )com_wk->script ;
					cmd_move = com_move_get( ( COM_MOVE * )com_wk->move_list[com_wk->script->arg] ) ;
					if( ( CMD_SCRIPT * )i == com_wk->script ) com_wk->script ++ ;
				}
				com_list_done = 1 ;
			} else {
				cmd_move = MOVE_NONE ;
				com_wk->script ++ ;
			}
			done = 1 ;
			break ;
		case SC_HIT2:
		case SC_HIT:
			if( cmd_info->act == ACT_STAND ) com_wk->script_on = 0 ;
			if( cmd_info->move_next == MOVE_NONE && pl_info[cmd_pl].att_landed == 1 ) com_wk->script ++ ;
			else done = 1 ;
			break ;
		case SC_MISS:
			if( cmd_info->move_next == MOVE_NONE && pl_info[cmd_pl].att_landed == 1 ) com_wk->script_on = 0 ;
			if( cmd_info->act == ACT_STAND ) com_wk->script ++ ;
			else done = 1 ;
			break ;
		case SC_NEXT_HIT:
			if( cmd_info->part == PT_END ) com_wk->script_on = 0 ;
			if( cmd_info->move_next == MOVE_NONE && pl_info[cmd_pl].att_landed == 1 ) {
				if( COM_ACT_MOVE( cmd_info->act ) && cmd_info->move_next == MOVE_NONE && ( att_next_ok[cmd_pl] == 1 || throw_next_ok[cmd_pl] == 1 ) ) {
					cmd_move = com_wk->script->arg ;
					com_wk->script ++ ;
				}
				if( cmd_info->act == ACT_STAND ) com_wk->script_on = 0 ;
			}
			done = 1 ;
			break ;
		case SC_NEXT_MISS:
			if( cmd_info->move_next == MOVE_NONE && pl_info[cmd_pl].att_landed == 1 ) com_wk->script_on = 0 ;
			if( cmd_info->part == PT_END ) {
				if( COM_ACT_MOVE( cmd_info->act ) && cmd_info->move_next == MOVE_NONE && ( att_next_ok[cmd_pl] == 1 || throw_next_ok[cmd_pl] == 1 ) ) {
					cmd_move = com_wk->script->arg ;
					com_wk->script ++ ;
				}
				if( cmd_info->act == ACT_STAND ) com_wk->script_on = 0 ;
			}
			done = 1 ;
			break ;
		case SC_OPP_ATT_END:
			if( ( cmd_opp_info->act != ACT_ATT && cmd_opp_info->act != ACT_AIR_ATT && cmd_opp_info->act != ACT_HOLD && cmd_opp_info->act != ACT_THROW_TRY )
			 || ( cmd_opp_info->part == PT_END && cmd_opp_info->move_next == MOVE_NONE ) ) com_wk->script ++ ;
			done = 1 ;
			break ;
		case SC_NEAR:
			if( act_free_ck() == 1 ) {
				if( pl_dist <= com_wk->script->arg * COM_DIST ) com_wk->script ++ ;
				else com_wk->script_on = 0 ;
			} else done = 1 ;
			break ;
		case SC_FAR:
			if( act_free_ck() == 1 ) {
				if( pl_dist >= com_wk->script->arg * COM_DIST ) com_wk->script ++ ;
				else com_wk->script_on = 0 ;
			} else done = 1 ;
			break ;
		case SC_SET:
			com_script_set( com_wk->script->arg ) ;
			break ;
		case SC_HIT2_SET:
		case SC_HIT_SET:
			/* PL_INFO.att_landed of the player after the one cmd_info is on, for player 2 */
			if( cmd_info->move_next == MOVE_NONE && cmd_info[cmd_pl].att_landed == 1 ) com_script_set( com_wk->script->arg ) ;
			if( cmd_info->act == ACT_STAND ) com_wk->script ++ ;
			else done = 1 ;
			break ;
		case SC_MISS_SET:
			if( cmd_info->act == ACT_STAND ) com_script_set( com_wk->script->arg ) ;
			if( cmd_info->move_next == MOVE_NONE && pl_info[cmd_pl].att_landed == 1 ) com_wk->script ++ ;
			else done = 1 ;
			break ;
		case SC_MOVE_SET:
			p = com_wk->script + 1 ;
			if( com_wk->script_cnt != 0 && ( com_wk->script_cnt != 1 || cmd_info->move == move_old[cmd_pl] ) ) {
				done = 1 ;
				break ;
			} else {
				for( i = 0 ; i < com_wk->script->arg ; i ++ ) {
					if( cmd_info->move == p->op ) {
						com_script_set( p->arg ) ;
						com_wk->script_cnt = 0 ;
						break ;
					}
					p ++ ;
				}
				if( com_wk->script_cnt == 1 ) {
					com_wk->script_on = 0 ;
					break ;
				} else com_wk->script_cnt = 1 ;
				done = 1 ;
				break ;
			}
		case SC_FRONT_SET:
			if( !cmd_back[cmd_pl] ) com_script_set( com_wk->script->arg ) ;
			else com_wk->script ++ ;
			break ;
		case SC_BACK_SET:
			if( cmd_back[cmd_pl] == 1 ) com_script_set( com_wk->script->arg ) ;
			else com_wk->script ++ ;
			break ;
		case SC_NEAR_SET:
			if( act_free_ck() == 1 ) {
				if( pl_dist <= com_wk->script->arg * COM_DIST ) {
					com_wk->script ++ ;
					com_script_set( com_wk->script->arg ) ;
				} else com_wk->script += 2 ;
			} else done = 1 ;
			break ;
		case SC_FAR_SET:
			if( act_free_ck() == 1 ) {
				if( pl_dist >= com_wk->script->arg * COM_DIST ) {
					com_wk->script ++ ;
					com_script_set( com_wk->script->arg ) ;
				} else com_wk->script += 2 ;
			} else done = 1 ;
			break ;
		case SC_OPP_STAND_SET:
			if( cmd_opp_info->crouch == 0 ) com_script_set( com_wk->script->arg ) ;
			else com_wk->script ++ ;
			break ;
		case SC_OPP_CROUCH_SET:
			if( cmd_opp_info->crouch == 1 ) com_script_set( com_wk->script->arg ) ;
			else com_wk->script ++ ;
			break ;
		case SC_OPP_LIGHT_SET:
			if( chr_light[cmd_opp_info->chr] > 1.0F ) com_script_set( com_wk->script->arg ) ;
			else com_wk->script ++ ;
			break ;
		case SC_OPP_LIGHT_EQ_SET:
			if( chr_light[cmd_opp_info->chr] < 1.0F ) com_wk->script ++ ;
			else com_script_set( com_wk->script->arg ) ;
			break ;
		case SC_OPP_HEAVY_EQ_SET:
			if( chr_light[cmd_opp_info->chr] <= 1.0F ) com_script_set( com_wk->script->arg ) ;
			else com_wk->script ++ ;
			break ;
		case SC_OPP_HEAVY_SET:
			if( chr_light[cmd_opp_info->chr] < 1.0F ) com_script_set( com_wk->script->arg ) ;
			else com_wk->script ++ ;
			break ;
		case SC_CALL:
			com_wk->script_ret = com_wk->script + 1 ;
			com_script_set( com_wk->script->arg ) ;
			break ;
		case SC_END:
			if( com_wk->script_ret != NULL ) {
				com_wk->script = com_wk->script_ret ;
				com_wk->script_ret = NULL ;
			} else {
				com_wk->script_on = 0 ;
				done = 1 ;
			}
			break ;
		case SC_UKEMI:
			if( cmd_info->fall == 1 && fall_old[cmd_pl] != 1 ) {
				cmd_info->ukemi = com_wk->script->arg | UKEMI_ON ;
				com_wk->script ++ ;
			}
			done = 1 ;
			break ;
		case SC_OPP_LAND:
			if( cmd_opp_info->fall == 0 ) {
				com_wk->script ++ ;
				com_wk->script_cnt = 0 ;
			} else {
				com_wk->script_cnt ++ ;
				if( com_wk->script_cnt > 120 ) com_wk->script_on = 0 ;
			}
			done = 1 ;
			break ;
		case SC_RUN:
			if( act_free_ck() == 1 ) {
				if( cmd_back[cmd_pl] == 0 ) {
					if( pl_dist <= com_wk->script->arg * COM_DIST ) {
						com_wk->script ++ ;
						com_wk->script_cnt = 0 ;
					} else {
						if( com_wk->script_cnt == 0 ) cmd_move = MOVE_DASH_FRONT ;
						else if( com_wk->script_cnt == 10 ) cmd_move = MOVE_RUN ;
						else cmd_move = MOVE_FRONT ;
						com_wk->script_cnt ++ ;
						done = 1 ;
					}
				} else com_wk->script_on = 0 ;
			} else done = 1 ;
			break ;
		case SC_BACK:
			cmd_back[cmd_pl] = com_wk->script->arg ;
			com_wk->script ++ ;
			done = 1 ;
			break ;
		case SC_GO:
			com_wk->script += com_wk->script->arg ;
			break ;
		case SC_HIT2_GO:
		case SC_HIT_GO:
			if( cmd_info->move_next == MOVE_NONE && cmd_info[cmd_pl].att_landed == 1 ) com_wk->script += com_wk->script->arg ;
			else if( cmd_info->act == ACT_STAND ) com_wk->script ++ ;
			else done = 1 ;
			break ;
		case SC_MISS_GO:
			if( cmd_info->act == ACT_STAND ) {
				com_wk->script += com_wk->script->arg ;
				break ;
			}
			if( cmd_info->move_next == MOVE_NONE && pl_info[cmd_pl].att_landed == 1 ) com_wk->script ++ ;
			else done = 1 ;
			break ;
		case SC_MOVE_GO:
			q = com_wk->script + 1 ;
			if( com_wk->script_cnt == 0 || ( com_wk->script_cnt == 1 && cmd_info->move != move_old[cmd_pl] ) ) {
				for( i = 0 ; i < com_wk->script->arg ; i ++ ) {
					if( cmd_info->move == q->op ) {
						com_wk->script = q + q->arg ;
						com_wk->script_cnt = 0 ;
						break ;
					}
					q ++ ;
				}
				if( com_wk->script_cnt == 1 ) {
					com_wk->script_on = 0 ;
					break ;
				} else com_wk->script_cnt = 1 ;
			}
			done = 1 ;
			break ;
		case SC_NEAR_GO:
			if( act_free_ck() == 1 ) {
				if( pl_dist <= com_wk->script->arg * COM_DIST ) {
					com_wk->script ++ ;
					com_wk->script += com_wk->script->arg ;
				} else com_wk->script += 2 ;
			} else done = 1 ;
			break ;
		case SC_FAR_GO:
			if( act_free_ck() == 1 ) {
				if( pl_dist >= com_wk->script->arg * COM_DIST ) {
					com_wk->script ++ ;
					com_wk->script += com_wk->script->arg ;
				} else com_wk->script += 2 ;
			} else done = 1 ;
			break ;
		case SC_OPP_STAND_GO:
			if( cmd_opp_info->crouch == 0 ) com_wk->script += com_wk->script->arg ;
			else com_wk->script ++ ;
			break ;
		case SC_OPP_CROUCH_GO:
			if( cmd_opp_info->crouch == 1 ) com_wk->script += com_wk->script->arg ;
			else com_wk->script ++ ;
			break ;
		case SC_OPP_LIGHT_GO:
			if( chr_light[cmd_opp_info->chr] > 1.0F ) com_wk->script += com_wk->script->arg ;
			else com_wk->script ++ ;
			break ;
		case SC_OPP_LIGHT_EQ_GO:
			if( chr_light[cmd_opp_info->chr] < 1.0F ) com_wk->script ++ ;
			else com_wk->script += com_wk->script->arg ;
			break ;
		case SC_OPP_HEAVY_EQ_GO:
			if( chr_light[cmd_opp_info->chr] <= 1.0F ) com_wk->script += com_wk->script->arg ;
			else com_wk->script ++ ;
			break ;
		case SC_OPP_HEAVY_GO:
			if( chr_light[cmd_opp_info->chr] < 1.0F ) com_wk->script += com_wk->script->arg ;
			else com_wk->script ++ ;
			break ;
		case SC_OPP_FRONT_GO:
			if( cmd_back[cmd_opp] == 0 ) com_wk->script += com_wk->script->arg ;
			else com_wk->script ++ ;
			break ;
		case SC_OPP_BACK_GO:
			if( cmd_back[cmd_opp] ) com_wk->script += com_wk->script->arg ;
			else com_wk->script ++ ;
			break ;
		case SC_RAND_GO:
			com_wk->script += cmd_rand( com_wk->script->arg ) + 1 ;
			com_wk->script += com_wk->script->arg ;
			break ;
		case SC_OPP_STUN_GO:
			if( com_wk->script->arg > stun_max_get( cmd_opp ) - stun_damage_get( cmd_opp ) ) {
				com_wk->script ++ ;
				com_wk->script += com_wk->script->arg ;
			} else com_wk->script += 2 ;
			break ;
		case SC_ROLL:
			com_wk->roll = 1 ;
			com_wk->script ++ ;
			break ;
		case SC_FALL_SLOW:
			if( cmd_info->act == ACT_STUN ) {
				if( com_wk->script_cnt == 0 ) {
					mash_speed[cmd_pl] = 1.0F ;
					com_wk->script_cnt ++ ;
				} else {
					if( com_wk->script_cnt == com_wk->script->arg ) {
						mash_speed[cmd_pl] += 0.03F ;
						if( mash_speed[cmd_pl] > 2.0F ) ;	/* no upper limit was set */
						com_wk->script_cnt = 0 ;
					} else {
						mash_speed[cmd_pl] -= 0.01F ;
						if( mash_speed[cmd_pl] < 1.0F ) mash_speed[cmd_pl] = 1.0F ;
					}
					com_wk->script_cnt ++ ;
					cmd_info->speed = mash_speed[cmd_pl] ;
				}
			} else if( com_wk->script_cnt != 0 ) com_wk->script ++ ;
			done = 1 ;
			break ;
		case SC_NOP:
		case SC_NOP2:
			break ;
		}
	}
}

/* a script's step that waits: counts a frame, and goes to the next step after the last */
void com_script_wait( void )
{
	com_wk->script_cnt -- ;
	if( com_wk->script_cnt <= 0 ) {
		com_wk->script_cnt = 0 ;
		com_wk->script ++ ;
	}
}

void com_script_nop( void )
{
}

/* the computer player lying down: the wait, and once it is over a move to get up with */
void com_down( void )
{
	if( cmd_info->act != act_old[cmd_pl] ) cmd_wait_set() ;
	switch( down_step[cmd_pl] ) {
	case DOWN_STEP_WAIT:
		cmd_wait[cmd_pl] -- ;
		if( com_rate_ck( com_level->wait_cut ) == 1 ) cmd_wait[cmd_pl] -= 4 ;
		if( cmd_wait[cmd_pl] < 0 ) cmd_wait[cmd_pl] = 0 ;
		if( cmd_wait[cmd_pl] <= 0 ) {
			if( tag_throw_on[cmd_opp] != TAG_THROW_WITH ) {
				down_step[cmd_pl] = DOWN_STEP_GETUP ;
				down_cnt[cmd_pl] = 20 ;
			}
		}
		break ;
	case DOWN_STEP_GETUP:
		if( com_rate_ck( com_level->getup ) == 1 ) {
			cmd_move = com_no_move() ;
			if( cmd_move == MOVE_NONE ) cmd_move = getup_move_get( cmd_pl, cmd_rand( 5 ) ) ;
		}
		if( cmd_move == MOVE_NONE ) {
			down_cnt[cmd_pl] -- ;
			if( down_cnt[cmd_pl] < 0 ) cmd_move = getup_move_get( cmd_pl, GETUP_PLACE ) ;
		}
		break ;
	}
}

/* counts the wait lying down: one frame, or five by wait_cut's chance */
void com_down_wait( void )
{
	cmd_wait[cmd_pl] -- ;
	if( com_rate_ck( com_level->wait_cut ) == 1 ) cmd_wait[cmd_pl] -= 4 ;
	if( cmd_wait[cmd_pl] < 0 ) cmd_wait[cmd_pl] = 0 ;
}

/* the speed the computer player's move is played at: raised by speed's chance, else back down towards 1 */
void com_speed( void )
{
	if( cmd_info->hit == 1 ) mash_speed[cmd_pl] = 1.0F ;
	if( com_rate_ck( com_level->speed ) ) {
		mash_speed[cmd_pl] += 0.03F ;
		if( mash_speed[cmd_pl] > 2.0F ) ;		/* no upper limit was set */
	} else {
		mash_speed[cmd_pl] -= 0.01F ;
		if( mash_speed[cmd_pl] < 1.0F ) mash_speed[cmd_pl] = 1.0F ;
	}
	cmd_info->speed = mash_speed[cmd_pl] ;
}

/* the hold a computer player answers hits with: decided on a hit's first frame, made some frames later */
void com_hold( void )
{
	Uint16 move[4] = { MOVE_HOLD_HIGH, MOVE_HOLD_MID, MOVE_HOLD_MID2, MOVE_HOLD_LOW } ;
	Uint16 n ;
	Uint16 total ;
	Uint8 i ;
	Uint8 no ;
	Sint32 list ;

	if( game_mode == MODE_STORY && stage_cnt < 2 && difficult < 2 ) {
		com_wk->hold_on = 0 ;
		com_wk->act_wait = 0 ;
	} else if( cmd_info->chr != BANKOTSUBOU && ( life_max[cmd_opp] / 2 > cmd_opp_info->life || life_max[cmd_pl] / 2 <= cmd_info->life ) ) {
		com_wk->hold_on = 0 ;
		com_wk->act_wait = 0 ;
	} else if( move_time[cmd_pl] == 1 ) {
		if( act_old[cmd_pl] == ACT_STUN || com_wk->hold_on ) {
			com_wk->hold_total += com_stage + 1 ;
			com_hold_learn( 6 ) ;
		}
		if( com_wk->hold_total > 100 ) com_wk->hold_total = 100 ;
		if( com_wk->hold_total > cmd_rand( 100 ) ) {
			com_wk->hold_on = 1 ;
			com_wk->act_wait = 30 - ( com_stage >> 1 ) ;
		} else {
			com_wk->hold_on = 0 ;
			com_wk->act_wait = 0 ;
		}
	}
	if( com_wk->hold_on == 1 ) {
		com_wk->act_wait -- ;
		if( com_wk->act_wait <= 0 && ( cmd_opp_info->part == PT_END || cmd_opp_info->act == ACT_JUMP ) ) com_wk->act_wait = 1 ;
		else if( com_wk->act_wait <= 0 ) {
			n = cmd_rand( 100 ) ;
			total = com_wk->hold_rate[0] ;
			for( i = 0 ; total <= n && i < 4 ; ) {
				i ++ ;
				total += com_wk->hold_rate[i] ;
			}
			cmd_move = move[i] ;
			if( i == 2 && ( cmd_info->chr == KASUMI || cmd_info->chr == AYANE ) ) {
				cmd_move = MOVE_NONE ;
				no = COM_LIST_LOG_MID3 ;
				list = com_list_get( cmd_pl, no ) ;
				if( list ) cmd_move = com_move_get( ( COM_MOVE * )list ) ;
			}
		}
	}
}

/* sets the four ways to hold to equal chances */
void com_hold_init( COM_WORK *com )
{
	com->hold_rate[0] = 25 ;
	com->hold_rate[1] = 25 ;
	com->hold_rate[2] = 25 ;
	com->hold_rate[3] = 25 ;
}

/* com_hold_learn: n more in 100 for the hold that would have stopped this attack, taken from the other three */
#define HOLD_RATE_SUB( no )	\
	com_wk->hold_rate[no] -= sub ;	\
	if( com_wk->hold_rate[no] < 0 ) {	\
		n += com_wk->hold_rate[no] ;	\
		com_wk->hold_rate[no] = 0 ;	\
	}

void com_hold_learn( Sint8 n )
{
	Sint8 sub ;

	sub = n / 3 ;
	switch( cmd_opp_info->hold_no ) {
	case HOLD_HIGH:
	case HOLD_HIGH2:
		HOLD_RATE_SUB( 1 )
		HOLD_RATE_SUB( 2 )
		HOLD_RATE_SUB( 3 )
		com_wk->hold_rate[0] += n ;
		break ;
	case HOLD_MID:
		HOLD_RATE_SUB( 0 )
		HOLD_RATE_SUB( 2 )
		HOLD_RATE_SUB( 3 )
		com_wk->hold_rate[1] += n ;
		break ;
	case HOLD_MID2:
		HOLD_RATE_SUB( 0 )
		HOLD_RATE_SUB( 1 )
		HOLD_RATE_SUB( 3 )
		com_wk->hold_rate[2] += n ;
		break ;
	case HOLD_LOW:
	case HOLD_LOW2:
		HOLD_RATE_SUB( 0 )
		HOLD_RATE_SUB( 1 )
		HOLD_RATE_SUB( 2 )
		com_wk->hold_rate[3] += n ;
		break ;
	}
}

/* sometimes a step out of a hit that lets it, to either side: by the difficulty, the distance and
   whether the other player attacks */
void com_move_ca( void )
{
	Sint32 add ;

	add = 0 ;
	if( cmd_info->move == MOVE_HIT_SIDE || cmd_info->move == MOVE_HIT_SIDE2 ) {
		if( com_rate_ck( com_level->quick ) == 1 ) com_wk->quick = 1 ;
		if( cmd_info->move_next == MOVE_NONE && move_time[cmd_pl] == 5 ) {
			if( cmd_opp_info->act == ACT_ATT || cmd_opp_info->act == ACT_AIR_ATT ) add = 50 ;
			if( pl_dist < 1.1F ) add += 30 ;
			if( com_ca_rate[com_level_no] + add > cmd_rand( 100 ) ) {
				if( nlRand() & 1 ) cmd_move = hit_side_move_get( cmd_pl, GETUP_UP ) ;
				else cmd_move = hit_side_move_get( cmd_pl, GETUP_DOWN ) ;
			}
		}
	}
}

/* a computer player breaks its fall, more often a long one, and picks the way to roll */
void com_ukemi( void )
{
	Sint16 time ;
	Uint16 rate ;
	Uint8 way ;

	if( cmd_info->fall == 1 && fall_old[cmd_pl] != 1 ) {
		if( move_time[cmd_pl] == 1 ) time = move_time_old[cmd_pl] + 1 ;
		else time = move_time[cmd_pl] ;
		time -= 10 ;
		if( time < 0 ) time = 0 ;
		else if( time > 16 ) time = 16 ;
		rate = com_level->ukemi + ( com_level->ukemi_add >> 4 ) * time ;
		if( rate > 0xFF ) rate = 0xFF ;
		if( ( cmd_info->loss < 60 && ( cmd_info->act == ACT_HIT || act_old[cmd_pl] == ACT_HIT ) && time > 5 ) || com_rate_ck( rate ) == 1 ) {
			cmd_info->ukemi = 1 ;
			com_wk->ukemi_on = 1 ;
		}
	}
	if( cmd_info->ukemi == 1 ) {
		if( cmd_info->act == ACT_THROWN || act_old[cmd_pl] == ACT_THROWN || cmd_info->act == ACT_HELD || act_old[cmd_pl] == ACT_HELD ) way = GETUP_BACK ;
		else if( opp_move_ck( cmd_pl ) == 1 ) way = GETUP_BACK ;
		else {
			way = cmd_rand( 5 ) ;
			if( way == GETUP_PLACE || way == GETUP_FRONT ) way = GETUP_DOWN ;
		}
		cmd_info->ukemi = way | UKEMI_ON ;
	}
}

/* an attack while getting up close to the other player, thought of once */
void com_getup_att( void )
{
	Uint16 move[4] = { MOVE_GETUP_ATT, MOVE_GETUP_ATT_LOW, MOVE_GETUP_ATT, MOVE_GETUP_ATT_LOW } ;
	Uint8 dir ;

	if( pl_dist < 1.7F && com_wk->getup_att_done == 0 && att_next_ok[cmd_pl] == 1 && act_last[cmd_pl] == ACT_DOWN ) {
		if( com_rate_ck( com_level->getup_att ) == 1 ) {
			dir = getup_dir_get( cmd_info->move ) ;
			if( dir != GETUP_BACK && dir != GETUP_NONE ) cmd_move = move[nlRand() & 1] ;
		}
		com_wk->getup_att_done = 1 ;
	}
}

/* true n times in 256, never for 0 */
Uint8 com_rate_ck( Uint16 n )
{
	if( n == 0 ) return 0 ;
	if( ( Uint8 )nlRand() <= n ) return 1 ;
	return 0 ;
}

/* a move from a list, by weight among those open to the player */
Uint16 com_move_get( COM_MOVE *list )
{
	COM_MOVE *p, *top ;
	Uint16 total ;
	Uint16 n ;
	Uint8 bit ;

	if( list == NULL ) return MOVE_NONE ;
	top = list ;
	bit = COM_LEVEL_BIT ;
	total = 0 ;
	if( COM_STANCE_CHR( cmd_info->chr ) ) {
		for( p = list ; p->kind != COM_MOVE_END ; p ++ ) {
			if( p->level & bit ) {
				if( p->stance == 0 ) total += p->rate ;
				else if( COM_STANCE_CK( p ) ) total += p->rate ;
			}
		}
	} else {
		for( ; list->kind != COM_MOVE_END ; list ++ ) {
			if( list->level & bit ) total += list->rate ;
		}
	}
	if( total == 0 ) return MOVE_NONE ;
	n = cmd_rand( total ) ;
	total = 0 ;
	list = top ;
	if( COM_STANCE_CHR( cmd_info->chr ) ) {
		p = list ;
		do {
			if( p->kind == COM_MOVE_END ) return MOVE_NONE ;
			if( p->level & bit ) {
				if( p->stance == 0 ) total += p->rate ;
				else if( COM_STANCE_CK( p ) ) total += p->rate ;
			}
			p ++ ;
		} while( total <= n ) ;
		list = p ;
	} else {
		do {
			if( list->kind == COM_MOVE_END ) return MOVE_NONE ;
			if( list->level & bit ) total += list->rate ;
			list ++ ;
		} while( total <= n ) ;
	}
	list -- ;
	return com_move_ck( list->move, list->kind ) ;
}

/* marks the moves of list no that are open to the player, for com_open_get */
void com_open_set( Uint8 no, Uint8 n )
{
	COM_MOVE *list, *p ;
	COM_OPEN *open ;
	Uint32 all, on ;
	Uint8 bit ;

	list = ( COM_MOVE * )com_list_get( cmd_pl, no ) ;
	on = 1 ;
	bit = COM_LEVEL_BIT ;
	all = 0 ;
	if( COM_STANCE_CHR( pl_info[cmd_pl].chr ) ) {
		for( p = list ; p->kind != COM_MOVE_END ; on <<= 1, p ++ ) {
			if( p->level & bit ) {
				if( p->stance == 0 ) all |= on ;
				else if( ( p->stance == -1 && pl_info[cmd_pl].stance == STANCE_NONE ) || ( p->stance == 1 && pl_info[cmd_pl].stance == 0 ) ) all |= on ;
			}
		}
	} else if( list ) {
		for( ; list->kind != COM_MOVE_END ; on <<= 1, list ++ ) {
			if( list->level & bit ) all |= on ;
		}
	}
	open = &com_work[cmd_pl].open[n] ;
	open->rest = all ;
	open->all = all ;
}

/* a move from list no by weight, none twice before all have been picked */
void com_open_get( Uint8 no, Uint8 n )
{
	COM_MOVE *list, *p, *q ;
	COM_OPEN *open ;
	Uint32 on ;
	Uint16 total ;
	Uint16 r ;
	Uint8 bit ;

	list = ( COM_MOVE * )com_list_get( cmd_pl, no ) ;
	if( list == NULL ) return ;
	bit = COM_LEVEL_BIT ;
	on = 1 ;
	open = &com_work[cmd_pl].open[n] ;
	p = list ;
	total = 0 ;
	if( COM_STANCE_CHR( cmd_info->chr ) ) {
		for( q = p ; q->kind != COM_MOVE_END ; on <<= 1, q ++ ) {
			if( ( q->level & bit ) && ( open->rest & on ) ) {
				if( q->stance == 0 ) total += q->rate ;
				else if( COM_STANCE_CK( q ) ) total += q->rate ;
			}
		}
	} else {
		for( ; p->kind != COM_MOVE_END ; on <<= 1, p ++ ) {
			if( ( p->level & bit ) && ( open->rest & on ) ) total += p->rate ;
		}
	}
	if( total == 0 ) return ;
	r = cmd_rand( total ) ;
	p = list ;
	total = 0 ;
	on = 1 ;
	if( COM_STANCE_CHR( cmd_info->chr ) ) {
		for( q = p ; q->kind != COM_MOVE_END ; on <<= 1, q ++ ) {
			if( ( q->level & bit ) && ( open->rest & on ) ) {
				total += q->rate ;
				if( total > r ) {
					cmd_move = com_move_ck( q->move, q->kind ) ;
					open->rest &= ~on ;
					if( open->rest == 0 ) open->rest = open->all ;
					return ;
				}
			}
		}
	} else {
		for( ; p->kind != COM_MOVE_END ; on <<= 1, p ++ ) {
			if( ( p->level & bit ) && ( open->rest & on ) ) {
				total += p->rate ;
				if( total > r ) {
					cmd_move = com_move_ck( p->move, p->kind ) ;
					open->rest &= ~on ;
					if( open->rest == 0 ) open->rest = open->all ;
					return ;
				}
			}
		}
	}
}

/* what a list's move comes to: itself if its condition holds, a throw of the character's own, or
   the first move of a script */
Uint16 com_move_ck( Uint16 move, Uint8 kind )
{
	Uint16 ret ;

	ret = MOVE_NONE ;
	switch( kind ) {
	case COM_MOVE_ANY:
		ret = move ;
		break ;
	case COM_MOVE_BACK:
		if( cmd_back[cmd_pl] == 1 ) ret = move ;
		break ;
	case COM_MOVE_LYING:
		if( cmd_opp_info->lying == 1 ) ret = move ;
		break ;
	case COM_MOVE_THROW:
		ret = com_throw_tbl[cmd_info->chr] + move ;
		if( mode_sel == MODE_TAG && cmd_opp_info->crouch == 0 ) {
			if( nlRand() & 1 ) {
				if( tag_throw_ck3( cmd_pl ) && com_tag_throw3[cmd_info->chr] ) cmd_move = com_tag_throw3[cmd_info->chr] ;
			} else if( !( nlRand() & 1 ) ) {
				/* the throws with the partner never come: ret takes cmd_move's place */
			if( ( nlRand() & 1 ) && tag_throw_ck2( cmd_pl ) && com_tag_throw2[cmd_info->chr] ) move = com_tag_throw2[cmd_info->chr] ;
			else if( tag_throw_ck( cmd_pl ) && com_tag_throw[cmd_info->chr] ) cmd_move = com_tag_throw[cmd_info->chr] ;
			}
		}
		break ;
	case COM_MOVE_JUMP:
		if( cmd_info->act == ACT_JUMP ) ret = move ;
		break ;
	case COM_MOVE_SCRIPT:
		if( game_mode != MODE_TRAINING || unk_0C252E6C == MOVE_NONE ) {
			com_script_set( move ) ;
			com_wk->script_ret = NULL ;
			com_script() ;
			ret = cmd_move ;
		}
		break ;
	case COM_MOVE_8:
		break ;
	}
	return ret ;
}

/* up to the other player, not so near while it lies or gets up; a walk round it stops at a wall */
void com_approach( void )
{
	Float dist ;
	Sint32 ang ;

	if( cmd_opp_info->act == ACT_DOWN || ( cmd_opp_info->act == ACT_OTHER && move_getup_ck( cmd_opp_info->move ) == 1 )
	 || ( cmd_opp_info->act == ACT_ATT && move_getup_att_ck( cmd_opp_info->move ) == 1 ) ) dist = 2.0F ;
	else dist = 1.3F ;
	if( cmd_info->stance != STANCE_NONE ) {
		com_approach_stance( dist ) ;
		return ;
	}
	if( cmd_info->move >= MOVE_ROUND && cmd_info->move <= MOVE_FREE_WAY_END ) {
		if( pl_dist > 2.8F || move_time[cmd_pl] > 120 ) {
			com_walk( dist ) ;
			if( cmd_move == cmd_info->move ) cmd_move = MOVE_NONE ;
		} else if( pl_dist < dist - 0.1F ) {
			switch( cmd_info->move ) {
			case MOVE_ROUND + ROUND_FRONT_DOWN:
				cmd_move = MOVE_ROUND + ROUND_DOWN ;
				break ;
			case MOVE_ROUND + ROUND_FRONT_UP:
				cmd_move = MOVE_ROUND + ROUND_UP ;
				break ;
			}
		}
		ang = cmd_info->ang ;
		switch( cmd_info->move ) {
		case MOVE_FREE_WAY + ROUND_DOWN:
		case MOVE_FREE_WAY + ROUND_FRONT_DOWN:
		case MOVE_FREE_WAY + ROUND_BACK_DOWN:
			if( !cmd_info->foot ) {
				if( wall_ck( cmd_pl, 1.0F, ang - DEG( 90 ) ) ) cmd_move = cmd_info->move + ( MOVE_ROUND_STOP - MOVE_FREE_WAY ) ;
			} else {
				if( wall_ck( cmd_pl, 1.0F, ang + DEG( 90 ) ) ) cmd_move = cmd_info->move + ( MOVE_ROUND_STOP - MOVE_FREE_WAY ) ;
			}
			break ;
		case MOVE_FREE_WAY + ROUND_UP:
		case MOVE_FREE_WAY + ROUND_FRONT_UP:
		case MOVE_FREE_WAY + ROUND_BACK_UP:
			if( !cmd_info->foot ) {
				if( wall_ck( cmd_pl, 1.0F, ang + DEG( 90 ) ) ) cmd_move = cmd_info->move + ( MOVE_ROUND_STOP - MOVE_FREE_WAY ) ;
			} else {
				if( wall_ck( cmd_pl, 1.0F, ang - DEG( 90 ) ) ) cmd_move = cmd_info->move + ( MOVE_ROUND_STOP - MOVE_FREE_WAY ) ;
			}
			break ;
		case MOVE_ROUND + ROUND_DOWN:
		case MOVE_ROUND + ROUND_FRONT_DOWN:
		case MOVE_ROUND + ROUND_BACK_DOWN:
			if( !cmd_info->foot ) {
				if( wall_ck( cmd_pl, 1.0F, ang - DEG( 90 ) ) ) cmd_move = cmd_info->move + ( MOVE_ROUND_STOP - MOVE_ROUND ) ;
			} else {
				if( wall_ck( cmd_pl, 1.0F, ang + DEG( 90 ) ) ) cmd_move = cmd_info->move + ( MOVE_ROUND_STOP - MOVE_ROUND ) ;
			}
			break ;
		case MOVE_ROUND + ROUND_UP:
		case MOVE_ROUND + ROUND_FRONT_UP:
		case MOVE_ROUND + ROUND_BACK_UP:
			if( !cmd_info->foot ) {
				if( wall_ck( cmd_pl, 1.0F, ang + DEG( 90 ) ) ) cmd_move = cmd_info->move + ( MOVE_ROUND_STOP - MOVE_ROUND ) ;
			} else {
				if( wall_ck( cmd_pl, 1.0F, ang - DEG( 90 ) ) ) cmd_move = cmd_info->move + ( MOVE_ROUND_STOP - MOVE_ROUND ) ;
			}
			break ;
		}
	} else {
		switch( move_next_old[cmd_pl] ) {
		case MOVE_RUN:
		case MOVE_FRONT:
			if( cmd_info->move == MOVE_RUN ) {
				if( pl_dist > dist - 0.1F ) cmd_move = MOVE_FRONT ;
			} else {
				if( pl_dist > 2.3F ) com_walk( dist ) ;
				else if( pl_dist > dist - 0.1F ) cmd_move = MOVE_FRONT ;
			}
			break ;
		case MOVE_CROUCH_FRONT:
			if( pl_dist > 2.3F ) com_walk( dist ) ;
			else if( pl_dist > dist - 0.1F ) cmd_move = MOVE_CROUCH_FRONT ;
			break ;
		default:
			if( act_old[cmd_pl] == ACT_STAND && move_next_old[cmd_pl] != MOVE_NONE && move_time[cmd_pl] < 10 ) cmd_move = move_next_old[cmd_pl] ;
			else com_walk( dist ) ;
			break ;
		}
	}
}

/* com_approach for Hayabusa and Helena in their own stances */
void com_approach_stance( Float dist )
{
	Float rest ;

	rest = pl_dist - dist ;
	if( cmd_info->chr == HAYABUSA ) {
		/* Hayabusa springs off his hands from far off, and walks on them once near */
		if( cmd_info->move == HAYABUSA_STANCE_WALK ) {
			if( pl_dist > 2.3F ) cmd_move = HAYABUSA_STANCE_SPRING ;
		} else if( rest > 2.0F ) cmd_move = HAYABUSA_STANCE_SPRING ;
		else if( pl_dist > dist - 0.1F ) cmd_move = HAYABUSA_STANCE_WALK ;
	} else {
		switch( move_next_old[cmd_pl] ) {
		case HELENA_STANCE_WALK:
		case HELENA_STANCE_WALK_IN:
			if( cmd_info->move != HELENA_STANCE_WALK_IN ) {
				if( pl_dist > 2.3F ) {
					if( rest > 2.0F ) cmd_move = HELENA_STANCE_END ;
					else cmd_move = HELENA_STANCE_WALK ;
				} else if( pl_dist > dist - 0.1F ) cmd_move = HELENA_STANCE_WALK ;
			}
			break ;
		default:
			if( act_old[cmd_pl] == ACT_STAND && move_next_old[cmd_pl] != MOVE_NONE && move_time[cmd_pl] < 10 ) cmd_move = move_next_old[cmd_pl] ;
			else if( com_rate_ck( com_level->walk ) == 1 ) {
				if( rest > 2.0F ) cmd_move = HELENA_STANCE_END ;
				else if( pl_dist > dist - 0.1F ) cmd_move = HELENA_STANCE_WALK ;
			}
			break ;
		}
	}
}

/* a step towards the other player, to stand dist away: a longer one from farther off, or one to the side */
void com_walk( Float dist )
{
	Float rest ;
	Sint32 n ;

	rest = pl_dist - dist ;
	if( com_rate_ck( com_level->walk ) == 1 ) {
		if( rest > 2.0F ) {
			if( cmd_info->chr == BANKOTSUBOU ) {
				if( cmd_info->act == ACT_STAND && ( cmd_info->move == MOVE_FREE_WAY || cmd_info->move == MOVE_ROUND ) ) cmd_move = MOVE_NONE ;
				else if( cmd_rand( 100 ) <= 60 ) cmd_move = 0xE6 ;	/* one of his own */
				else cmd_move = MOVE_FREE_WAY ;
			} else cmd_move = MOVE_RUN ;
		} else if( rest > 0.4F ) {
			n = nlRand() ;
			if( n & 1 ) cmd_move = MOVE_DASH_FRONT ;
			else if( COM_SIDE_OK() ) cmd_move = MOVE_FREE_WAY + ROUND_FRONT_DOWN + ( ( n >> 1 ) & 1 ) ;
		} else if( rest > 0.0F ) {
			n = nlRand() ;
			if( n & 1 ) cmd_move = MOVE_FRONT ;
			else if( COM_SIDE_OK() ) cmd_move = MOVE_FREE_WAY + ROUND_UP + ( ( n >> 1 ) & 1 ) ;
		}
	} else if( com_level_no > 4 && pl_dist > 1.0F && COM_SIDE_OK() ) {
		if( cmd_info->move < MOVE_ROUND || cmd_info->move > MOVE_FREE_WAY_END ) {
			n = nlRand() ;
			cmd_move = MOVE_FREE_WAY + ROUND_UP + ( ( n >> 1 ) & 1 ) ;
		}
	}
}

/* a step forward, or back from too near, standing or crouching as it is: for one that doesn't face
   the other player */
void com_step( void )
{
	if( cmd_info->stance != STANCE_NONE ) {
		if( cmd_info->chr == HAYABUSA ) {
			cmd_move = HAYABUSA_STANCE_IN ;
		} else cmd_move = HELENA_STANCE_WALK ;
		return ;
	}
	if( cmd_info->move < MOVE_ROUND || cmd_info->move > MOVE_FREE_WAY_END ) {
		if( cmd_info->move == MOVE_RUN ) cmd_move = MOVE_NONE ;
		else if( cmd_info->crouch == 0 ) {
			if( pl_dist >= 1.8F ) cmd_move = MOVE_FRONT ;
			else cmd_move = MOVE_BACK ;
		} else {
			if( pl_dist >= 1.8F ) cmd_move = MOVE_CROUCH_FRONT ;
			else cmd_move = MOVE_CROUCH_BACK ;
		}
	}
}

/* gives up a walk that leads into a wall, or turns it to the side */
void com_wall_ck( void )
{
	Sint32 ang ;

	ang = cmd_info->ang ;
	if( game_mode == MODE_TRAINING && dummy_no < DUMMY_COM ) return ;
	switch( cmd_move ) {
	case MOVE_FRONT:
	case MOVE_RUN:
		if( cmd_info->move == MOVE_RUN ) {
			if( wall_ck( cmd_pl, 2.3F, ang ) == 1 || pl_dist <= 1.8F ) {
				if( pl_dist > 1.8F ) com_side() ;
				else if( com_level_no > 4 && pl_dist > 1.0F && ( nlRand() & 1 ) ) com_side() ;
				else cmd_move = MOVE_NONE ;
			}
		} else {
			if( wall_ck( cmd_pl, 1.6F, ang ) == 1 || pl_dist <= 1.0F ) {
				if( pl_dist > 1.0F ) com_side() ;
				else if( com_level_no > 4 && pl_dist > 1.0F && ( nlRand() & 1 ) ) com_side() ;
				else cmd_move = MOVE_NONE ;
			}
		}
		break ;
	case MOVE_CROUCH_FRONT:
		if( wall_ck( cmd_pl, 1.6F, ang ) == 1 || pl_dist <= 1.0F ) {
			if( pl_dist > 1.0F ) com_side() ;
			else cmd_move = MOVE_CROUCH ;
		}
		break ;
	case MOVE_BACK:
		if( wall_ck( cmd_pl, 1.6F, ang + DEG( 180 ) ) == 1 ) cmd_move = MOVE_NONE ;
		break ;
	case MOVE_CROUCH_BACK:
		if( wall_ck( cmd_pl, 1.6F, ang + DEG( 180 ) ) == 1 ) cmd_move = MOVE_CROUCH ;
		break ;
	case MOVE_DASH_FRONT:
	case MOVE_CROUCH_DASH_FRONT:
		if( wall_ck( cmd_pl, 1.8F, ang ) == 1 || pl_dist <= 1.2F ) {
			if( pl_dist > 1.2F ) com_side() ;
			else cmd_move = MOVE_NONE ;
		}
		break ;
	case MOVE_DASH_BACK:
	case MOVE_CROUCH_DASH_BACK:
		if( wall_ck( cmd_pl, 1.8F, ang + DEG( 180 ) ) == 1 ) cmd_move = MOVE_NONE ;
		break ;
	case MOVE_FREE_WAY + ROUND_DOWN:
	case MOVE_FREE_WAY + ROUND_FRONT_DOWN:
	case MOVE_FREE_WAY + ROUND_BACK_DOWN:
		if( !cmd_info->foot ) {
			if( wall_ck( cmd_pl, 1.0F, ang - DEG( 90 ) ) ) cmd_move = MOVE_NONE ;
		} else {
			if( wall_ck( cmd_pl, 1.0F, ang + DEG( 90 ) ) ) cmd_move = MOVE_NONE ;
		}
		break ;
	case MOVE_FREE_WAY + ROUND_UP:
	case MOVE_FREE_WAY + ROUND_FRONT_UP:
	case MOVE_FREE_WAY + ROUND_BACK_UP:
		if( !cmd_info->foot ) {
			if( wall_ck( cmd_pl, 1.0F, ang + DEG( 90 ) ) ) cmd_move = MOVE_NONE ;
		} else {
			if( wall_ck( cmd_pl, 1.0F, ang - DEG( 90 ) ) ) cmd_move = MOVE_NONE ;
		}
		break ;
	}
}

/* a quick attack: the wait for it, shorter the nearer the players are and none once the other player
   does something, then a move by what it expects of it */
void com_attack( void )
{
	if( ( cmd_opp_info->act != ACT_STAND && cmd_opp_info->act != ACT_JUMP )
	 || cmd_opp_info->move == MOVE_DASH_FRONT || cmd_opp_info->move == MOVE_CROUCH_DASH_FRONT || cmd_opp_info->move == MOVE_JUMP_FRONT ) com_wk->act_wait = 0 ;
	if( pl_dist < 1.2F ) com_wk->act_wait -= 3 ;
	else if( pl_dist < 1.5F ) com_wk->act_wait -= 2 ;
	else if( pl_dist < 1.8F ) com_wk->act_wait -= 1 ;
	if( com_wk->act_wait <= 0 ) {
		com_wk->quick = 0 ;
		if( com_rate_ck( com_wk->expect_rate ) == 1 && ( cmd_opp_info->act == ACT_ATT || cmd_opp_info->act == ACT_AIR_ATT ) && cmd_opp_info->part != PT_END ) {
			if( com_wk->expect == COM_ATT && cmd_opp_info->att_height != ATT_LOW ) {
				if( ( cmd_opp_info->hold_no == HOLD_MID2 || cmd_opp_info->hold_no == HOLD_MID ) && com_rate_ck( com_wk->expect_rate ) == 1 ) {
					if( cmd_opp_info->hold_no == HOLD_MID ) { com_list_set( COM_LIST_VS_MID2 ) ; }
					else { com_list_set( COM_LIST_READY_MID3 ) ; }
				} else { com_list_set( COM_LIST_READY_ATT ) ; }
			} else if( com_wk->expect == COM_ATT_LOW && cmd_opp_info->att_height == ATT_LOW ) { com_list_set( COM_LIST_READY_LOW ) ; }
			else com_near() ;
		} else com_near() ;
	}
	if( cmd_move == MOVE_NONE ) com_approach() ;
}

/* how long until its next attack: at once after an attack of the other player's it expected */
void com_attack_wait( void )
{
	if( com_wk->tag_follow ) {
		com_wk->act_wait = 0 ;
		com_wk->follow_on = 1 ;
	} else if( com_wk->quick == 1 ) {
		com_wk->act_wait = com_level->quick_wait + cmd_rand( com_level->quick_rand ) ;
		if( COM_ACT_HIT( act_old[cmd_pl] ) ) com_wk->act_wait = 0 ;
	} else if( COM_ACT_HIT( act_old[cmd_pl] ) ) {
		if( act_old[cmd_pl] == ACT_THROWN && com_log_next( 3 ) != COM_LOG_NONE ) com_wk->act_wait = 0 ;
		else if( ( com_rate_ck( com_wk->expect_rate ) == 1 && com_att_ck( com_wk->expect ) == 1 )
		 || ( com_rate_ck( com_wk->expect2_rate ) == 1 && com_att_ck( com_wk->expect2 ) == 1 ) ) com_wk->act_wait = 0 ;
		else if( com_level_no >= 3 && difficult != 0 ) com_wk->act_wait = 0 ;
		else com_wk->act_wait = 7 - com_level_no ;
	} else if( act_old[cmd_pl] == ACT_OTHER && move_getup_ck( move_old[cmd_pl] ) && com_log_next( 3 ) != COM_LOG_NONE ) com_wk->act_wait = 0 ;
	else if( act_old[cmd_pl] == ACT_OTHER && move_old[cmd_pl] == MOVE_AWAY_TOP ) com_wk->act_wait = 0 ;
	else com_wk->act_wait = com_level->att_wait + cmd_rand( com_level->att_rand ) ;
	if( game_mode == MODE_STORY && stage_cnt < 2 && difficult < 2 ) {
		if( cmd_opp_info->life < life_max[cmd_opp] >> 2 ) com_wk->act_wait <<= 1 ;
	}
}

/* the other player has attacked this way: it expects the same again, and more each time */
void com_expect_set( Uint8 att )
{
	Uint16 n ;

	if( com_wk->expect == att ) {
		n = com_wk->expect_rate + com_level->expect_add ;
		if( n > 0xFF ) com_wk->expect_rate = 0xFF ;
		else com_wk->expect_rate = n ;
	} else {
		com_wk->expect2 = com_wk->expect ;
		com_wk->expect2_rate = com_wk->expect_rate / ( 9 - com_level_no ) ;
		com_wk->expect = att ;
		com_wk->expect_rate = com_level->expect ;
	}
}

/* the kind of attack it is ready for: one it expects, if that is what comes, or any */
Uint8 com_expect_get( void )
{
	if( COM_RATE_CK( com_wk->expect_rate ) && com_att_ck( com_wk->expect ) == 1 ) return com_wk->expect ;
	if( COM_RATE_CK( com_wk->expect2_rate ) && com_att_ck( com_wk->expect2 ) == 1 ) return com_wk->expect2 ;
	return com_rate_get( &com_wk->rate2 ) ;
}

/* att, if the other player is attacking that way */
Uint8 com_att_get( Uint8 att )
{
	PL_INFO *opp ;

	opp = cmd_opp_info ;
	switch( att ) {
	case COM_ATT:
		if( COM_OPP_ATT( opp ) && opp->att_height != ATT_LOW ) return COM_ATT ;
		break ;
	case COM_ATT_LOW:
		if( COM_OPP_ATT( opp ) && opp->att_height == ATT_LOW ) return COM_ATT_LOW ;
		break ;
	case COM_ATT_THROW:
		if( opp->act == ACT_THROW_TRY ) return COM_ATT_THROW ;
		break ;
	case COM_ATT_HOLD:
		if( opp->act == ACT_HOLD && opp->part != PT_END ) return COM_ATT_HOLD ;
		break ;
	}
	return COM_ATT_NONE ;
}

/* is the other player attacking that way? */
Uint8 com_att_ck( Uint8 att )
{
	PL_INFO *opp ;

	opp = cmd_opp_info ;
	switch( att ) {
	case COM_ATT:
		if( COM_OPP_ATT( opp ) && opp->att_height != ATT_LOW ) return 1 ;
		break ;
	case COM_ATT_LOW:
		if( COM_OPP_ATT( opp ) && opp->att_height == ATT_LOW ) return 1 ;
		break ;
	case COM_ATT_THROW:
		if( opp->act == ACT_THROW_TRY ) return 1 ;
		break ;
	case COM_ATT_HOLD:
		if( opp->act == ACT_HOLD && opp->part != PT_END ) return 1 ;
		break ;
	}
	return 0 ;
}

/* which way the other player is attacking */
Uint8 com_att_kind( void )
{
	if( COM_OPP_ATT( cmd_opp_info ) ) {
		if( cmd_opp_info->att_height != ATT_LOW ) return COM_ATT ;
		else return COM_ATT_LOW ;
	}
	if( cmd_opp_info->act == ACT_THROW_TRY ) return COM_ATT_THROW ;
	if( cmd_opp_info->act == ACT_HOLD && !move_hold_ck( cmd_opp_info->move ) ) return COM_ATT_HOLD ;
	return COM_ATT_NONE ;
}

/* weights from a table, and their total */
void com_rate_init( COM_RATE *rate, Uint8 *src )
{
	Sint32 i ;

	rate->total = 0 ;
	for( i = 0 ; i < 4 ; i ++ ) {
		rate->rate[i] = src[i] ;
		rate->total += src[i] ;
	}
}

/* one weight more or less by n, kept from 0 to 255 */
void com_rate_add( COM_RATE *rate, Uint8 no, Sint8 n )
{
	Sint16 r ;

	r = rate->rate[no] + n ;
	if( r < 0 ) {
		rate->total -= rate->rate[no] ;
		rate->rate[no] = 0 ;
	} else if( r > 0xFF ) {
		rate->total += 0xFF - rate->rate[no] ;
		rate->rate[no] = 0xFF ;
	} else {
		rate->rate[no] = r ;
		rate->total += n ;
	}
}

/* all four weights more or less by a, b, c and d, kept from 1 to 255 */
void com_rate_add_all( COM_RATE *rate, Sint8 a, Sint8 b, Sint8 c, Sint8 d )
{
	Sint16 r[4] ;
	Sint32 i ;

	r[0] = rate->rate[0] + a ;
	r[1] = rate->rate[1] + b ;
	r[2] = rate->rate[2] + c ;
	r[3] = rate->rate[3] + d ;
	rate->total = 0 ;
	for( i = 0 ; i < 4 ; i ++ ) {
		if( r[i] < 1 ) r[i] = 1 ;
		if( r[i] > 0xFF ) r[i] = 0xFF ;
		rate->rate[i] = r[i] ;
		rate->total += r[i] ;
	}
}

/* picks one of the first three kinds by weight; the third has the fourth's weight too */
Uint8 com_rate_get( COM_RATE *rate )
{
	Uint16 rate0, rate1 ;
	Uint16 n ;

	rate0 = rate->rate[0] ;
	rate1 = rate->rate[1] ;
	n = cmd_rand( rate->total ) ;
	if( n <= rate0 && rate0 ) return 0 ;
	if( n <= rate0 + rate1 && rate1 ) return 1 ;
	return 2 ;
}

/* picks one of the first two kinds by weight */
Uint8 com_rate_get2( COM_RATE *rate )
{
	if( cmd_rand( rate->rate[0] + rate->rate[1] ) < rate->rate[0] ) return 0 ;
	return 1 ;
}

/* does the computer player act now, while the other is at the end of a move? By the frames that move has left:
   likeliest with many */
Uint8 com_still_ck( void )
{
	Uint16 rate[30] = {
		0, 0, 16, 32, 48, 64, 80, 96, 112, 128,
		64, 48, 32, 16, 16, 8, 8, 16, 32, 48,
		64, 80, 96, 128, 160, 192, 208, 224, 240, 256
	} ;
	Uint8 n ;

	if( cmd_opp_info->part == PT_END && cmd_opp_info->move_next == MOVE_NONE ) {
		if( att_left[cmd_opp] > sizeof( rate ) / sizeof( rate[0] ) - 1 ) n = sizeof( rate ) / sizeof( rate[0] ) - 1 ;
		else n = att_left[cmd_opp] ;
		if( COM_RATE_CK( rate[n] ) ) return 1 ;
	}
	return 0 ;
}

Uint8 com_miss_ck( PL_INFO *p )
{
	if( p->fall == 0 && p->head_down == 0 ) return 1 ;
	return 0 ;
}

/* empties both players' logs of the other's moves */
void com_learn_init( void )
{
	COM_LOG *p ;
	Sint32 i, j ;

	for( i = 0 ; i < PL_MAX ; i ++ ) {
		p = com_work[i].log ;
		for( j = 0 ; j < COM_LOG_MAX ; j ++ ) {
			p->move = MOVE_NONE ;
			p->stance = 0 ;
			p ++ ;
		}
		com_work[i].log_no = 0 ;
		com_work[i].log_done = 0 ;
	}
}

static void com_log_add( Uint16 move, Uint8 stance )
{
	com_wk->log[com_wk->log_no].move = move ;
	com_wk->log[com_wk->log_no].stance = stance ;
	com_wk->log_no = ( com_wk->log_no + 1 ) & ( COM_LOG_MAX - 1 ) ;
	com_wk->log_on = 0 ;
	com_wk->log_done = 0 ;
}

/* puts the log's last move in it once more */
void com_log_again( void )
{
	Sint32 no ;

	no = ( com_wk->log_no - 1 ) & ( COM_LOG_MAX - 1 ) ;
	com_wk->log[com_wk->log_no].move = com_wk->log[no].move ;
	com_wk->log[com_wk->log_no].stance = com_wk->log[no].stance ;
	com_wk->log_no = ( com_wk->log_no + 1 ) & ( COM_LOG_MAX - 1 ) ;
	com_wk->log_on = 0 ;
	com_wk->log_done = 0 ;
}

/* each move the other player makes goes in the log once */
void com_log( void )
{
	PL_INFO *opp ;

	if( move_time[cmd_opp] == 1 ) com_wk->log_on = 1 ;
	if( com_wk->log_on == 1 ) {
		opp = cmd_opp_info ;
		switch( opp->act ) {
		case ACT_STAND:
			if( move_time[cmd_opp] == 10 ) {
				if( com_wk->log[( com_wk->log_no - 1 ) & ( COM_LOG_MAX - 1 )].move != MOVE_STAND && cmd_info->act != ACT_THROWN ) com_log_add( MOVE_STAND, opp->crouch ) ;
				else com_wk->log_on = 0 ;
			}
			break ;
		case ACT_AIR_ATT:
		case ACT_ATT:
			if( ( opp->part == PT_HIT || opp->part == PT_END ) && ( opp->move_next != MOVE_NONE || opp->fall == 0 ) ) {
				if( act_old[cmd_pl] == ACT_THROWN ) com_log_again() ;
				com_log_add( cmd_opp_info->move, cmd_opp_info->crouch ) ;
			}
			break ;
		case ACT_HOLD:
		case ACT_THROW_TRY:
			if( opp->part != part_old[cmd_opp] && opp->part == PT_HIT ) com_log_add( opp->move, opp->crouch ) ;
			break ;
		case ACT_JUMP:
			if( move_time[cmd_opp] == 10 ) {
				if( opp->move >= MOVE_AIR_ATT_LAND && opp->move <= MOVE_AIR_ATT_LAND_END ) com_log_add( opp->move - ( MOVE_AIR_ATT_LAND - MOVE_AIR_ATT ), opp->crouch ) ;
			}
			break ;
		case ACT_OTHER:
			if( move_time[cmd_opp] == 10 ) {
				if( !move_getup_ck( opp->move ) ) com_log_add( cmd_opp_info->move, cmd_opp_info->crouch ) ;
			}
			break ;
		case ACT_STUN:
		case ACT_HIT:
		case ACT_THROWN:
		case ACT_HELD:
			if( opp->act != act_old[cmd_opp] ) com_log_add( MOVE_NONE, opp->crouch ) ;
			break ;
		case ACT_THROW:
		case ACT_HOLD_HIT:
		case ACT_GUARD:
		case ACT_DOWN:
		case ACT_DOWN_ATT:
		case ACT_DOWN_HIT:
			com_wk->log_on = 0 ;
			break ;
		}
	}
}

/* looks for the last n moves of the log, in their order, earlier in it: returns the place of the move that came
   after them, one at random if there are more, or COM_LOG_NONE */
Uint8 com_log_next( Uint8 n )
{
	COM_LOG *log ;
	Uint16 move ;
	Sint32 i ;
	Sint8 now, no, back, last, same ;
	Uint8 next ;
	Uint8 num ;
	Uint8 found[COM_FOUND_MAX] ;

	if( game_mode == MODE_STORY && stage_cnt < 2 && difficult < 2 ) {
		if( cmd_opp_info->life * 2 < life_max[cmd_opp] ) return COM_LOG_NONE ;
	}
	for( i = 0 ; i < COM_FOUND_MAX ; i ++ ) found[i] = COM_LOG_NONE ;
	num = 0 ;
	log = com_wk->log ;
	now = ( com_wk->log_no - 1 ) & ( COM_LOG_MAX - 1 ) ;
	no = ( now - 1 ) & ( COM_LOG_MAX - 1 ) ;
	move = log[now].move ;
	if( move == MOVE_NONE ) return COM_LOG_NONE ;
	do {
		if( log[no].move == move ) {
			same = 0 ;
			last = now ;
			back = no ;
			while( log[back].move == log[last].move ) {
				back = ( back - 1 ) & ( COM_LOG_MAX - 1 ) ;
				last = ( last - 1 ) & ( COM_LOG_MAX - 1 ) ;
				same ++ ;
				if( same >= n ) {
					next = ( no + 1 ) & ( COM_LOG_MAX - 1 ) ;
					if( log[next].move != MOVE_NONE ) {
						found[num] = next ;
						num ++ ;
					}
					break ;
				}
			}
		}
		no = ( no - 1 ) & ( COM_LOG_MAX - 1 ) ;
	} while( no != now && num < COM_FOUND_MAX ) ;
	if( num != 0 ) return found[cmd_rand( num )] ;
	return COM_LOG_NONE ;
}

/* answers the move at place no in the log, before the other player makes it */
void com_log_answer( Uint8 no )
{
	Uint16 move ;
	Uint8 stance ;
	Uint16 att ;
	MD_ATTACK_REC *rec ;
	MD_ATTACK_REC *atk ;
	MD_MOVE_REC *mv ;

	if( pl_dist > 1.8F ) return ;
	move = com_wk->log[no].move ;
	stance = com_wk->log[no].stance ;
	com_log_ans = no ;
	com_log_on = 1 ;
	switch( move_act( move, cmd_opp ) ) {
	case ACT_STAND:
		com_stand() ;
		break ;
	case ACT_JUMP:
		com_list_set( COM_LIST_VS_JUMP ) ;
		break ;
	case ACT_OTHER:
		/* two moves answered like a throw, standing and low */
		if( move == 0xBD ) {
			com_list_set( COM_LIST_VS_THROW ) ;
		} else if( move == 0xBE ) {
			com_list_set( COM_LIST_VS_THROW_LOW ) ;
		} else com_stand() ;
		break ;
	case ACT_ATT:
	case ACT_AIR_ATT:
		mv = MOVE_TBL( cmd_opp ) ;
		att = mv[move].attack ;
		atk = ATTACK_TBL( cmd_opp ) ;
		rec = &atk[att] ;
		/* the kind is the height and the side together */
		if( ( Float )cmd_opp_info->life / life_max[cmd_opp] < 1.0F - com_level_no * 0.125F ) {
			switch( rec->kind ) {
			case ATT_MID:
			case ATT_MID + ATT_SIDE1:
			case ATT_MID + ATT_SIDE2:
				com_script_set( COM_SCRIPT_LOG_GUARD_MID ) ;
				break ;
			case ATT_LOW:
			case ATT_LOW + ATT_SIDE1:
			case ATT_LOW + ATT_SIDE2:
				com_script_set( COM_SCRIPT_LOG_GUARD_LOW ) ;
				break ;
			default:
				com_script_set( COM_SCRIPT_LOG_GUARD ) ;
				break ;
			}
			com_wk->script_ret = NULL ;
			com_script() ;
			com_wk->log_late = 1 ;
		} else {
			switch( rec->kind ) {
			case 0:
			case ATT_SIDE1:
			case ATT_SIDE2:
				com_list_set( COM_LIST_LOG_NONE ) ;
				break ;
			case ATT_HIGH:
			case ATT_HIGH + ATT_SIDE1:
			case ATT_HIGH + ATT_SIDE2:
				switch( rec->hold ) {
				case HOLD_HIGH:
					com_list_set( COM_LIST_LOG_HIGH0 ) ;
					break ;
				case HOLD_HIGH2:
					com_list_set( COM_LIST_LOG_HIGH1 ) ;
					break ;
				default:
					com_list_set( COM_LIST_LOG_HIGH ) ;
					break ;
				}
				break ;
			case ATT_MID:
			case ATT_MID + ATT_SIDE1:
			case ATT_MID + ATT_SIDE2:
				switch( rec->hold ) {
				case HOLD_MID:
					com_list_set( COM_LIST_LOG_MID2 ) ;
					break ;
				case HOLD_MID2:
					com_list_set( COM_LIST_LOG_MID3 ) ;
					break ;
				default:
					if( rec->hold < HOLD_ALL_0 ) cmd_move = MOVE_HOLD_MID2 ;
					else cmd_move = MOVE_HOLD_MID ;
					break ;
				}
				break ;
			case ATT_LOW:
			case ATT_LOW + ATT_SIDE1:
			case ATT_LOW + ATT_SIDE2:
				switch( rec->hold ) {
				case HOLD_LOW:
					com_list_set( COM_LIST_LOG_LOW4 ) ;
					break ;
				case HOLD_LOW2:
					com_list_set( COM_LIST_LOG_LOW5 ) ;
					break ;
				default:
					com_list_set( COM_LIST_VS_LOW ) ;
					break ;
				}
				break ;
			}
		}
		break ;
	case ACT_HOLD:
	case ACT_HOLD_HIT:
		if( stance == 0 ) { com_list_set( COM_LIST_LOG_HOLD ) ; }
		else { com_list_set( COM_LIST_LOG_HOLD_LOW ) ; }
		break ;
	case ACT_THROW_TRY:
	case ACT_THROW:
		if( stance == 0 ) cmd_move = MOVE_B2_LOW ;
		else cmd_move = MOVE_B2_MID ;
		break ;
	}
	com_wk->log_done = 1 ;
	com_log_on = 0 ;
}

/* the still player of training: turned, standing or crouching as asked */
void com_dummy( void )
{
	Uint8 turn ;

	turn = 0 ;
	if( cmd_back[cmd_pl] == 1 ) {
		if( dummy_no == DUMMY_STAND || dummy_no == DUMMY_CROUCH || dummy_no == DUMMY_STAND2 ) {
			turn = 1 ;
			if( cmd_info->crouch == 1 ) cmd_move = MOVE_TURNED_CROUCH_BACK ;
			else cmd_move = MOVE_TURNED_BACK ;
		}
	} else {
		if( dummy_no == DUMMY_BACK_STAND || dummy_no == DUMMY_BACK_CROUCH ) {
			turn = 1 ;
			if( cmd_info->crouch == 1 ) cmd_move = MOVE_TURNED_CROUCH_BACK ;
			else cmd_move = MOVE_TURNED_BACK ;
		}
	}
	if( turn == 0 ) {
		dummy_no_old = dummy_no ;
		if( cmd_info->crouch == 1 ) {
			if( dummy_no == DUMMY_STAND || dummy_no == DUMMY_STAND2 || dummy_no == DUMMY_BACK_STAND ) cmd_move = MOVE_NONE ;
		} else if( cmd_info->crouch == 0 ) {
			if( dummy_no == DUMMY_CROUCH || dummy_no == DUMMY_BACK_CROUCH ) cmd_move = MOVE_CROUCH ;
		}
	}
}

/* does the player change with the partner now? */
Sint32 com_tag_ck( void )
{
	Uint32 n ;

	nlLocate( 20, cmd_pl + 12 ) ;
	if( cmd_info->act == ACT_STAND || cmd_info->act == ACT_ATT || cmd_info->act == ACT_AIR_ATT ) {
		if( tag_out_ck( cmd_opp ) ) {
			if( cmd_info->act == ACT_STAND && cmd_info->move != MOVE_BACK_GUARD && cmd_info->move != MOVE_BACK_GUARD_LOW && cmd_info->stance == STANCE_NONE ) {
				if( tag_life[cmd_pl][PARTNER_NO( cmd_info->slot )] - cmd_info->life > 20 && com_wk->tag_follow == 0 ) {
					if( tag_change_ck( cmd_pl, cmd_back[cmd_pl] ) ) {
						if( cmd_opp_info->act == ACT_DOWN ) {
							cmd_info->move_next = MOVE_TAG_IN ;
							com_wk->tag_follow = 0 ;
							return 1 ;
						} else if( ( cmd_opp_info->move == MOVE_TAG_CHANGE || cmd_opp_info->move == MOVE_TAG_CHANGE2 ) && move_time[cmd_opp] == 1
						 && cmd_info->life < tag_life[cmd_pl][PARTNER_NO( cmd_info->slot )] && cmd_info->life > cmd_opp_info->life && cmd_rand( 100 ) < 20 ) {
							cmd_info->move_next = MOVE_TAG_IN ;
							com_wk->tag_follow = 0 ;
							return 1 ;
						}
					}
				}
			} else if( cmd_info->act == ACT_ATT || cmd_info->act == ACT_AIR_ATT ) {
				if( !com_wk->script_on && cmd_info->move_next == MOVE_NONE && cmd_info->att_landed && move_time[cmd_pl] > 2
				 && cmd_info->part == PT_END && part_old[cmd_pl] != cmd_info->part && cmd_opp_info->fall && cmd_opp_info->fly != FP_DOWN
				 && cmd_opp_info->y > floor_y( cmd_opp_info->x, cmd_opp_info->z ) + 0.7F ) {
					n = ( nlRand() * 100 ) >> 15 ;
					if( n < 100 ) {
						if( tag_change_ck( cmd_pl, cmd_back[cmd_pl] ) ) {
							cmd_info->move_next = MOVE_TAG_IN ;
							com_wk->tag_follow = 1 ;
							return 1 ;
						}
					}
				}
			}
		}
	}
	return 0 ;
}

/* a step to the side, away from the wall */
void com_side( void )
{
	Sint32 ang ;

	if( COM_SIDE_OK() ) {
		ang = cmd_info->ang ;
		if( wall_ck( cmd_pl, 1.0F, ang + DEG( 90 ) ) ) {
			if( !cmd_info->foot ) cmd_move = MOVE_FREE_WAY + ROUND_FRONT_DOWN ;
			else cmd_move = MOVE_FREE_WAY + ROUND_FRONT_UP ;
		} else if( cmd_info->foot ) cmd_move = MOVE_FREE_WAY + ROUND_FRONT_DOWN ;
		else cmd_move = MOVE_FREE_WAY + ROUND_FRONT_UP ;
	}
}

/* sets the guard that goes with the computer player's move */
void com_guard( void )
{
	Uint16 move, next ;
	Uint8 *guard ;

	if( cmd_back[cmd_pl] == 0 && cmd_info->act == ACT_STAND ) {
		move = cmd_info->move ;
		next = cmd_info->move_next ;
		guard = &cmd_info->guard ;
		if( move == MOVE_BACK || move == MOVE_GUARD || ( move == MOVE_BACK_GUARD && move_time[cmd_pl] > 7 )
		 || ( cmd_info->chr == HELENA && move == HELENA_GUARD && move_time[cmd_pl] > 5 ) ) *guard = GUARD_STAND ;
		else if( move == MOVE_CROUCH_BACK || move == MOVE_GUARD_LOW || ( move == MOVE_BACK_GUARD_LOW && move_time[cmd_pl] > 7 )
		 || ( cmd_info->chr == HELENA && move == HELENA_EVADE_IN && move_time[cmd_pl] > 0 ) ) *guard = GUARD_CROUCH ;
		if( next == MOVE_BACK || next == MOVE_GUARD ) *guard = GUARD_STAND ;
		else if( next == MOVE_CROUCH_BACK || next == MOVE_GUARD_LOW ) *guard = GUARD_CROUCH ;
		if( cmd_info->move >= MOVE_ROUND && cmd_info->move <= MOVE_FREE_WAY_END ) {
			if( move == MOVE_FREE_WAY + ROUND_BACK || move == MOVE_ROUND + ROUND_BACK ) *guard = GUARD_STAND ;
			else {
				if( cmd_info->foot ^ pl_side( cmd_pl ) ^ cmd_pl ^ cam_side_now ) {
					if( move == MOVE_FREE_WAY + ROUND_UP || move == MOVE_ROUND + ROUND_UP ||
						move == MOVE_FREE_WAY + ROUND_BACK_UP || move == MOVE_ROUND + ROUND_BACK_UP ) *guard = GUARD_CROUCH ;
					else if( move == MOVE_FREE_WAY + ROUND_BACK_DOWN || move == MOVE_ROUND + ROUND_BACK_DOWN ) *guard = GUARD_STAND ;
				} else {
					if( move == MOVE_FREE_WAY + ROUND_DOWN || move == MOVE_ROUND + ROUND_DOWN ||
						move == MOVE_FREE_WAY + ROUND_BACK_DOWN || move == MOVE_ROUND + ROUND_BACK_DOWN ) *guard = GUARD_CROUCH ;
					else if( move == MOVE_FREE_WAY + ROUND_BACK_UP || move == MOVE_ROUND + ROUND_BACK_UP ) *guard = GUARD_STAND ;
				}
			}
		}
	}
}

/* the script that answers one of the other player's holds, close by */
void com_hold_answer( void )
{
	if( pl_dist < 2.0F ) {
		switch( cmd_opp_info->move ) {
		case MOVE_HOLD_TOP:
		case MOVE_HOLD_HIGH:
		case MOVE_HOLD_HIGH2:
			com_script_set( COM_SCRIPT_HIGH ) ;
			break ;
		case MOVE_HOLD_MID:
			com_script_set( COM_SCRIPT_B2_MID ) ;
			break ;
		case MOVE_HOLD_MID2:
			com_script_set( COM_SCRIPT_B3_MID ) ;
			break ;
		case 0x6B:		/* what it takes isn't known */
		case MOVE_HOLD_LOW:
		case MOVE_HOLD_LOW2:
			com_script_set( COM_SCRIPT_LOW ) ;
			break ;
		}
	}
}

/* clears what a computer player has chosen to do before the round */
void com_ready_init( void )
{
	Sint32 i ;

	for( i = 0 ; i < 3 ; i ++ ) com_ready_on[cmd_pl][i] = 0 ;
}

/* has the other player just begun the first of its own moves for before the round? */
Sint32 com_opp_free_ck( void )
{
	if( chr_free_move_top[cmd_opp_info->chr] == cmd_opp_info->move && move_time[cmd_opp] == 10 ) return 1 ;
	return 0 ;
}

/* before the round: a step to the side from out of reach, a turn with the back turned, and a move
   of its own (chr_free_move_top) in answer to the other player's */
void com_ready_move( void )
{
	static const Uint8 rate[3][8] = {
		{ 50, 60, 70, 80, 90, 100, 100, 100 },
		{ 5, 10, 15, 30, 50, 80, 90, 100 },
		{ 70, 40, 30, 20, 10, 5, 3, 0 }
	} ;

	if( !com_ready_on[cmd_pl][0] ) {
		if( pl_dist > 2.4F ) {
			if( rate[0][com_level_no] > cmd_rand( 100 ) ) {
				com_ready_on[cmd_pl][0] = 1 ;
				if( com_ready_on[cmd_pl][1] > 0 ) com_ready_on[cmd_pl][1] = 0 ;
				if( com_ready_on[cmd_pl][2] > 0 ) com_ready_on[cmd_pl][2] = 0 ;
				if( cmd_back[cmd_pl] == 0 ) cmd_info->move_next = MOVE_FREE_WAY + ROUND_FRONT_DOWN ;
				else if( cmd_info->chr == AYANE || cmd_info->chr == HELENA ) cmd_info->move_next = MOVE_DASH_BACK ;
				else cmd_info->move_next = MOVE_TURNED_BACK ;
			} else com_ready_on[cmd_pl][0] = -1 ;
		}
	}
	if( !com_ready_on[cmd_pl][1] ) {
		if( cmd_back[cmd_pl] == 1 ) {
			if( rate[1][com_level_no] > cmd_rand( 100 ) ) {
				com_ready_on[cmd_pl][1] = 1 ;
				if( com_ready_on[cmd_pl][0] > 0 ) com_ready_on[cmd_pl][0] = 0 ;
				if( com_ready_on[cmd_pl][2] > 0 ) com_ready_on[cmd_pl][2] = 0 ;
				cmd_info->move_next = MOVE_BACK_GUARD ;
			} else com_ready_on[cmd_pl][1] = -1 ;
		}
	}
	if( !com_ready_on[cmd_pl][2] && com_opp_free_ck() ) {
		if( rate[2][com_level_no] > cmd_rand( 100 ) ) {
			com_ready_on[cmd_pl][2] = 1 ;
			if( com_ready_on[cmd_pl][0] > 0 ) com_ready_on[cmd_pl][0] = 0 ;
			if( com_ready_on[cmd_pl][1] > 0 ) com_ready_on[cmd_pl][1] = 0 ;
			cmd_info->move_next = chr_free_move_top[cmd_info->chr] ;
		} else com_ready_on[cmd_pl][2] = -1 ;
	}
	if( com_ready_on[cmd_pl][0] == 1 ) {
		if( cmd_info->move != MOVE_FREE_WAY + ROUND_FRONT_DOWN && cmd_info->move != MOVE_ROUND + ROUND_FRONT_DOWN &&
			cmd_info->move_next != MOVE_FREE_WAY + ROUND_FRONT_DOWN ) com_ready_on[cmd_pl][0] = 0 ;
		else if( pl_dist < 1.5F ) {
			com_ready_on[cmd_pl][0] = 0 ;
			cmd_info->move_next = MOVE_ROUND_STOP + ROUND_FRONT_DOWN ;
		}
	}
	if( com_ready_on[cmd_pl][1] == 1 ) {
		if( cmd_info->move == MOVE_STAND && cmd_back[cmd_pl] == 0 ) com_ready_on[cmd_pl][1] = 0 ;
		if( cmd_info->move == MOVE_STAND && cmd_back[cmd_pl] == 1 && cmd_info->move_next != MOVE_BACK_GUARD ) cmd_info->move_next = MOVE_BACK_GUARD ;
	}
	if( com_ready_on[cmd_pl][2] == 1 ) {
		if( cmd_info->move == MOVE_STAND && cmd_info->move_next == MOVE_NONE ) com_ready_on[cmd_pl][2] = 0 ;
	}
}

void com_ready_nop( void )
{
}

/* a computer player before the round starts */
void com_ready( void )
{
	com_wk = &com_work[cmd_pl] ;
	if( fight_stat != cmd_stat_old ) {
		com_ready_step[cmd_pl] = 0 ;
		com_ready_init() ;
	}
	if( com_ready_step[cmd_pl] == 0 ) com_ready_move() ;
	else if( com_ready_step[cmd_pl] == 1 ) com_ready_nop() ;
}

/* returns no move: whatever was chosen from here is gone */
Uint16 com_no_move( void )
{
	return MOVE_NONE ;
}
