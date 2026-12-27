/* A fight's flow: fight_task loads a match, starts each round, plays it, shows it again, and at the
   match's end counts the wins and picks the next opponent and stage; the continue and the game
   over; and the scenes of the story between the matches. */

#include "types.h"
#include "sega.h"
#include "chr_id.h"
#include "fight.h"
#include "view.h"
#include "task.h"
#include "key.h"
#include "player.h"
#include "system.h"
#include "sound.h"
#include "file.h"
#include "chr_load.h"
#include "command.h"
#include "camera.h"
#include "ground.h"
#include "motion.h"
#include "plmain.h"
#include "plmove.h"
#include "plpos.h"
#include "plhit.h"
#include "pldraw.h"
#include "stg.h"
#include "gamenow.h"
#include "stg_id.h"
#include "announce.h"
#include "select.h"
#include "game.h"
#include "continue.h"
#include "judge.h"
#include "replay.h"
#include "winpose.h"
#include "hud.h"
#include "hitmap.h"
#include "matrix.h"
#include "conte.h"
#include "conte_data.h"
#include "ending.h"
#include "ranking.h"
#include "partner.h"
#include "screen.h"
#include "stgnow.h"
#include "team.h"

static void fight_init( void ) ;
static void fight_task_create( void ) ;
static void fight_over( void ) ;
static void fight_continue( void ) ;
static void entry_count( void ) ;
static void fight_load( void ) ;
static void fight_start( void ) ;
static void fight_play( void ) ;
static void fight_end( void ) ;
static void fight_replay( void ) ;
static void fight_result( void ) ;
static void match_load( void ) ;
static void round_place_set( void ) ;
static void com_level_set( void ) ;
static void fight_bgm_load( void ) ;
static void fight_bgm_play( void ) ;
static void story_opp_set( void ) ;
static void time_opp_set( void ) ;
static void tag_opp_set( void ) ;
static void demo_opp_set( void ) ;
static void surv_opp_set( void ) ;
static void surv_opp_pick( void ) ;
static void fight_stage_set( void ) ;
static void match_keep( void ) ;
static Sint32 tag_next_in( void ) ;
static void tag_heal( void ) ;
static Sint32 surv_next( void ) ;
static Sint32 surv_next_in( void ) ;
static void surv_next_load( void ) ;
static void surv_voice_load( void ) ;
static void last_result( void ) ;
static void vs_count( Sint32 kind ) ;
static void game_count( void ) ;
static void stage_count( void ) ;
static void fight_intro( void ) ;
static void round_call( Sint32 first ) ;
static void scene_before( void ) ;
static void scene_after( void ) ;
static void story_scene_load( Uint8 after, Uint8 no ) ;
static void scene_before_load( void ) ;
static void match_reload( void ) ;
static void scene_load( void ) ;
static void match_req( Uint8 no ) ;
static void scene_req( Uint8 n, Uint8 no ) ;
static void scene_req2( Uint8 n, Uint8 no ) ;
static void scene_change( Uint8 no ) ;
static void opp_req( Uint8 no ) ;
static void story_next_load( void ) ;
static void lose_voice( void ) ;
static Uint8 match_next_get( Uint8 skip, Uint8 pl ) ;
static void match_fade( Uint8 step ) ;
static void start_place_turn( void ) ;
static void fight_pause( void ) ;
static void fight_restart( void ) ;
static void entry_end( void ) ;
static void opp_set( void ) ;
static void stg_first_part( void ) ;
#pragma inline( disp_off, pl_place, pl_place_opp, scene_start, scene_chr_get )
#pragma inline( fight_pause )
#pragma inline( fight_restart )
#pragma inline( entry_end )
#pragma inline( opp_set )
#pragma inline( stg_first_part )
#pragma inline( tag_life_full )
#pragma inline( team_life_full )

/* used here with no prototypes */
extern Uint8 partner_slot() ;			/* game.c's, with no prototype: conte.c takes it as a Sint32 */

Sint32 scene_costume_get( Sint8 chr, Sint8 costume, Uint8 no ) ;	/* conte.c calls it with no prototype */

/* the opponent is the match's: who it is, and what it wears */
#define OPP_SET( p, pl, no )	{ \
	(p)->chr = opp_chr[no] ; \
	(p)->costume = opp_costume( (p)->chr, no ) ; \
	team_chr[pl][0] = (p)->chr ; \
	team_costume[pl][0] = (p)->costume ; \
}

/* a stage's time goes in its record: what the clock says, less what it said before the stage */
#define STAGE_TIME( rec )	\
	if( stage_cnt == 0 ) backup[0].rec[stage_cnt].time += stage_time[stage_cnt] ; \
	else backup[0].rec[stage_cnt].time += stage_time[stage_cnt] - stage_time[stage_cnt - 1] ;

/* the life of a side's partner, the one who waits */
#define PARTNER_LIFE( pl )	( tag_life[pl][( pl_info[pl].slot >> 1 ) ^ 1] )

/* what the end of a match starts by itself (fight_result) */
#define GO_NONE		0
#define GO_SCENE	1		/* the scene that follows, */
#define GO_STORY	2		/* the story's next match, */
#define GO_TIME		3		/* or a time attack's next opponent */

/****************************************************************/
/*			Data												*/
/****************************************************************/
/* the computer's level in each match, by the setting */
Uint8 level_tbl[4][11] = {
	{ 0, 1, 2, 3, 4, 5, 6, 6, 7, 7, 7 },
	{ 1, 2, 3, 4, 5, 7, 7, 7, 7, 7, 7 },
	{ 1, 2, 4, 5, 7, 7, 7, 7, 7, 7, 7 },
	{ 3, 4, 6, 7, 7, 7, 7, 7, 7, 7, 7 }
} ;

/* in a tag battle */
Uint8 level_tag[4][6] = {
	{ 0, 1, 2, 3, 5, 5 },
	{ 1, 2, 5, 7, 7, 7 },
	{ 1, 3, 6, 7, 7, 7 },
	{ 2, 5, 7, 7, 7, 7 }
} ;

/* and in survival, by the matches won */
Uint8 level_surv[11][10] = {
	{ 0, 0, 1, 2, 3, 4, 5, 5, 6, 6 },
	{ 2, 3, 4, 4, 5, 5, 6, 6, 7, 7 },
	{ 3, 4, 5, 5, 6, 6, 6, 7, 7, 7 },
	{ 4, 5, 5, 6, 6, 6, 7, 7, 7, 7 },
	{ 5, 5, 6, 6, 6, 7, 7, 7, 7, 7 },
	{ 5, 6, 6, 6, 7, 7, 7, 7, 7, 7 },
	{ 6, 6, 6, 7, 7, 7, 7, 7, 7, 7 },
	{ 6, 6, 7, 7, 7, 7, 7, 7, 7, 7 },
	{ 6, 7, 7, 7, 7, 7, 7, 7, 7, 7 },
	{ 7, 7, 7, 7, 7, 7, 7, 7, 7, 7 },
	{ 7, 7, 7, 7, 7, 7, 7, 7, 7, 7 }
} ;

/* the life each setting gives */
Sint16 life_max_tbl[LIFE_FREE + 1] = { 200, 220, 240, 270, 300, -1 } ;

/* a round's seconds */
Uint8 time_tbl[5] = { 30, 40, 50, 60, 255 } ;

/* the rounds that win a match */
Uint8 win_tbl[5] = { 1, 2, 3, 4, 5 } ;

/* who a story's matches are against, where that is fixed */
Sint8 story_opp[18][7] = {
	{ CHR_NONE, CHR_NONE, TINA, CHR_NONE, LEON, CHR_NONE, BANKOTSUBOU },		/* ZACK */
	{ CHR_NONE, CHR_NONE, CHR_NONE, ZACK, CHR_NONE, BASS, BANKOTSUBOU },		/* TINA */
	{ CHR_NONE, ZACK, CHR_NONE, LEIFANG, CHR_NONE, GENFU, BANKOTSUBOU },		/* JANNLEE */
	{ CHR_NONE, HAYABUSA, CHR_NONE, HELENA, AYANE, KASUMI, BANKOTSUBOU },		/* EIN */
	{ CHR_NONE, CHR_NONE, KASUMI, CHR_NONE, CHR_NONE, EIN, BANKOTSUBOU },		/* HAYABUSA */
	{ CHR_NONE, KASUMI, HAYABUSA, CHR_NONE, AYANE, EIN, BANKOTSUBOU },		/* KASUMI */
	{ CHR_NONE, CHR_NONE, CHR_NONE, CHR_NONE, CHR_NONE, JANNLEE, BANKOTSUBOU },		/* GENFU */
	{ CHR_NONE, CHR_NONE, CHR_NONE, EIN, LEIFANG, AYANE, BANKOTSUBOU },		/* HELENA */
	{ CHR_NONE, CHR_NONE, CHR_NONE, ZACK, CHR_NONE, CHR_NONE, BANKOTSUBOU },		/* LEON */
	{ CHR_NONE, CHR_NONE, CHR_NONE, CHR_NONE, CHR_NONE, TINA, BANKOTSUBOU },		/* BASS */
	{ CHR_NONE, KASUMI, HAYABUSA, CHR_NONE, AYANE, EIN, BANKOTSUBOU },		/* MAM */
	{ CHR_NONE, KASUMI, HAYABUSA, CHR_NONE, AYANE, EIN, BANKOTSUBOU },		/* RAIDOU */
	{ CHR_NONE, TINA, GENFU, HELENA, CHR_NONE, JANNLEE, BANKOTSUBOU },		/* LEIFANG */
	{ CHR_NONE, CHR_NONE, HELENA, CHR_NONE, KASUMI, EIN, BANKOTSUBOU },		/* AYANE */
	{ CHR_NONE, KASUMI, HAYABUSA, CHR_NONE, AYANE, EIN, BANKOTSUBOU },		/* WAKABASS */
	{ CHR_NONE, KASUMI, HAYABUSA, CHR_NONE, AYANE, EIN, BANKOTSUBOU },		/* INDIA */
	{ CHR_NONE, KASUMI, HAYABUSA, CHR_NONE, AYANE, EIN, BANKOTSUBOU },		/* ROLAND */
	{ CHR_NONE, CHR_NONE, CHR_NONE, CHR_NONE, CHR_NONE, CHR_NONE, CHR_NONE }		/* BANKOTSUBOU */
} ;

/* and who the rest are picked from: how many, and who */
Uint8 story_cand[FIGHTER_MAX][14] = {
	{ 9, JANNLEE, EIN, HAYABUSA, KASUMI, GENFU, HELENA, BASS, LEIFANG, AYANE, CHR_NONE, CHR_NONE, CHR_NONE, CHR_NONE },		/* ZACK */
	{ 9, JANNLEE, EIN, HAYABUSA, KASUMI, GENFU, HELENA, LEON, LEIFANG, AYANE, CHR_NONE, CHR_NONE, CHR_NONE, CHR_NONE },		/* TINA */
	{ 8, TINA, EIN, HAYABUSA, KASUMI, HELENA, LEON, BASS, AYANE, CHR_NONE, CHR_NONE, CHR_NONE, CHR_NONE, CHR_NONE },		/* JANNLEE */
	{ 7, ZACK, TINA, JANNLEE, GENFU, LEON, BASS, LEIFANG, CHR_NONE, CHR_NONE, CHR_NONE, CHR_NONE, CHR_NONE, CHR_NONE },		/* EIN */
	{ 9, ZACK, TINA, JANNLEE, GENFU, HELENA, LEON, BASS, LEIFANG, AYANE, CHR_NONE, CHR_NONE, CHR_NONE, CHR_NONE },		/* HAYABUSA */
	{ 8, ZACK, TINA, JANNLEE, GENFU, HELENA, LEON, BASS, LEIFANG, CHR_NONE, CHR_NONE, CHR_NONE, CHR_NONE, CHR_NONE },		/* KASUMI */
	{ 10, ZACK, TINA, EIN, HAYABUSA, KASUMI, HELENA, LEON, BASS, LEIFANG, AYANE, CHR_NONE, CHR_NONE, CHR_NONE },		/* GENFU */
	{ 8, ZACK, TINA, JANNLEE, HAYABUSA, KASUMI, GENFU, LEON, BASS, CHR_NONE, CHR_NONE, CHR_NONE, CHR_NONE, CHR_NONE },		/* HELENA */
	{ 10, TINA, JANNLEE, EIN, HAYABUSA, KASUMI, GENFU, HELENA, BASS, LEIFANG, AYANE, CHR_NONE, CHR_NONE, CHR_NONE },		/* LEON */
	{ 10, ZACK, JANNLEE, EIN, HAYABUSA, KASUMI, GENFU, HELENA, LEON, LEIFANG, AYANE, CHR_NONE, CHR_NONE, CHR_NONE },		/* BASS */
	{ 12, ZACK, TINA, JANNLEE, EIN, HAYABUSA, KASUMI, GENFU, HELENA, LEON, BASS, LEIFANG, AYANE, CHR_NONE },		/* MAM */
	{ 12, ZACK, TINA, JANNLEE, EIN, HAYABUSA, KASUMI, GENFU, HELENA, LEON, BASS, LEIFANG, AYANE, CHR_NONE },		/* RAIDOU */
	{ 7, ZACK, EIN, HAYABUSA, KASUMI, LEON, BASS, AYANE, CHR_NONE, CHR_NONE, CHR_NONE, CHR_NONE, CHR_NONE, CHR_NONE },		/* LEIFANG */
	{ 8, ZACK, TINA, JANNLEE, HAYABUSA, GENFU, LEON, BASS, LEIFANG, CHR_NONE, CHR_NONE, CHR_NONE, CHR_NONE, CHR_NONE },		/* AYANE */
	{ 12, ZACK, TINA, JANNLEE, EIN, HAYABUSA, KASUMI, GENFU, HELENA, LEON, BASS, LEIFANG, AYANE, CHR_NONE },		/* WAKABASS */
	{ 12, ZACK, TINA, JANNLEE, EIN, HAYABUSA, KASUMI, GENFU, HELENA, LEON, BASS, LEIFANG, AYANE, CHR_NONE },		/* INDIA */
	{ 12, ZACK, TINA, JANNLEE, EIN, HAYABUSA, KASUMI, GENFU, HELENA, LEON, BASS, LEIFANG, AYANE, CHR_NONE },		/* ROLAND */
	{ 12, ZACK, TINA, JANNLEE, EIN, HAYABUSA, KASUMI, GENFU, HELENA, LEON, BASS, LEIFANG, AYANE, CHR_NONE },		/* BANKOTSUBOU */
} ;

/* the pairs met in a tag battle */
Uint8 tag_opp_tbl[6][2] = {
	{ GENFU, HELENA },
	{ TINA, BASS },
	{ ZACK, LEON },
	{ JANNLEE, LEIFANG },
	{ AYANE, EIN },
	{ KASUMI, HAYABUSA }
} ;

/* those met in the other modes */
Uint8 opp_tbl[12] = {
	ZACK, TINA, JANNLEE, EIN, HAYABUSA, KASUMI, GENFU, HELENA, LEON, BASS, LEIFANG, AYANE
} ;

/* each fighter's music */
Uint8 chr_bgm[23] = {
	4, 8, 7, 12, 10, 1, 3, 13, 2, 9, 1, 1, 6, 11, 1, 1, 1, 5, 1, 1, 1, 1, 1
} ;

/* the scenes of each fighter's story, by chr_sel_no */
STORY_SCENE story_scene_tbl[13][STORY_MAX] = {
	{		/* ZACK */
		{ LIST_NONE, PLACE_ANY, 1, 1, LIST_NONE },
		{ LIST_NONE, PLACE_ANY, 1, 1, LIST_NONE },
		{ 158, 0, 0, 1, LIST_NONE },
		{ LIST_NONE, PLACE_ANY, 1, 1, LIST_NONE },
		{ LIST_ZACK5, 0, 0, 1, LIST_NONE },
		{ LIST_DANGER_ZONE, 0, 1, 1, LIST_NONE },
		{ 164, PLACE_ANY, 0, 1, 169 }
	},
	{		/* TINA */
		{ LIST_NONE, PLACE_ANY, 1, 1, LIST_NONE },
		{ LIST_NONE, PLACE_ANY, 1, 1, LIST_TINA2_WON },
		{ LIST_NONE, PLACE_ANY, 1, 1, LIST_NONE },
		{ 127, PLACE_TURN, 0, 1, LIST_NONE },
		{ LIST_DANGER_ZONE, 0, 1, 1, LIST_NONE },
		{ 131, PLACE_ANY, 1, 0, 133 },
		{ 135, PLACE_ANY, 0, 0, 139 }
	},
	{		/* JANNLEE */
		{ LIST_NONE, PLACE_ANY, 1, 1, LIST_NONE },
		{ LIST_NONE, PLACE_ANY, 1, 1, LIST_NONE },
		{ LIST_NONE, PLACE_ANY, 1, 1, LIST_NONE },
		{ 171, PLACE_TURN | 2, 0, 1, LIST_NONE },
		{ LIST_DANGER_ZONE, 0, 1, 1, LIST_NONE },
		{ 175, PLACE_TURN | 2, 0, 0, LIST_NONE },
		{ 177, PLACE_ANY, 0, 0, 182 }
	},
	{		/* EIN */
		{ LIST_NONE, PLACE_ANY, 1, 1, LIST_NONE },
		{ 68, PLACE_TURN | 1, 0, 0, LIST_EIN2_WON },
		{ LIST_DANGER_ZONE, 0, 1, 1, LIST_NONE },
		{ LIST_EIN4, 1, 0, 1, LIST_NONE },
		{ 88, PLACE_TURN | 3, 0, 1, LIST_NONE },
		{ 78, PLACE_TURN | 1, 0, 0, 80 },
		{ 82, PLACE_ANY, 0, 0, 86 }
	},
	{		/* HAYABUSA */
		{ LIST_NONE, PLACE_ANY, 1, 1, LIST_NONE },
		{ LIST_NONE, PLACE_ANY, 1, 1, LIST_NONE },
		{ 90, 1, 0, 0, LIST_HAYABUSA3_WON },
		{ LIST_NONE, PLACE_ANY, 1, 1, LIST_NONE },
		{ LIST_DANGER_ZONE, 0, 1, 1, LIST_NONE },
		{ 96, 1, 0, 0, LIST_HAYABUSA6_WON },
		{ LIST_HAYABUSA7, PLACE_ANY, 0, 0, 106 }
	},
	{		/* KASUMI */
		{ LIST_NONE, PLACE_ANY, 1, 0, LIST_NONE },
		{ 0, 1, 0, 1, LIST_NONE },
		{ 7, PLACE_TURN | 1, 0, 1, LIST_NONE },
		{ LIST_DANGER_ZONE, 0, 1, 1, LIST_NONE },
		{ 11, PLACE_TURN | 1, 0, 0, LIST_KASUMI5_WON },
		{ 17, 1, 0, 0, 19 },
		{ 21, PLACE_ANY, 0, 0, LIST_NONE }
	},
	{		/* GENFU */
		{ LIST_NONE, PLACE_ANY, 1, 1, LIST_NONE },
		{ LIST_NONE, PLACE_ANY, 1, 1, LIST_NONE },
		{ LIST_NONE, PLACE_ANY, 1, 1, LIST_NONE },
		{ LIST_NONE, PLACE_ANY, 1, 1, LIST_NONE },
		{ LIST_DANGER_ZONE, 0, 1, 1, LIST_NONE },
		{ 186, 2, 0, 0, LIST_NONE },
		{ 188, PLACE_ANY, 0, 0, 193 }
	},
	{		/* HELENA */
		{ LIST_NONE, PLACE_ANY, 1, 1, LIST_NONE },
		{ LIST_NONE, PLACE_ANY, 1, 1, LIST_HELENA2_WON },
		{ LIST_DANGER_ZONE, 0, 1, 1, LIST_NONE },
		{ LIST_HELENA4, PLACE_TURN | 1, 0, 0, LIST_NONE },
		{ LIST_NONE, PLACE_ANY, 1, 1, LIST_NONE },
		{ 58, 1, 0, 0, 60 },
		{ 62, PLACE_ANY, 0, 0, 66 }
	},
	{		/* LEON */
		{ LIST_NONE, PLACE_ANY, 1, 1, LIST_NONE },
		{ LIST_NONE, PLACE_ANY, 1, 0, LIST_LEON2_WON },
		{ LIST_NONE, PLACE_ANY, 1, 1, LIST_NONE },
		{ LIST_LEON4, PLACE_TURN, 0, 1, LIST_NONE },
		{ LIST_NONE, PLACE_ANY, 1, 1, LIST_NONE },
		{ LIST_DANGER_ZONE, 0, 1, 0, LIST_NONE },
		{ 201, PLACE_ANY, 0, 0, 206 }
	},
	{		/* BASS */
		{ LIST_NONE, PLACE_ANY, 1, 1, LIST_NONE },
		{ LIST_NONE, PLACE_ANY, 1, 0, LIST_BASS2_WON },
		{ LIST_NONE, PLACE_ANY, 1, 1, LIST_NONE },
		{ LIST_NONE, PLACE_ANY, 1, 1, LIST_NONE },
		{ LIST_DANGER_ZONE, 0, 1, 1, LIST_NONE },
		{ 146, PLACE_ANY, 1, 0, LIST_NONE },
		{ 148, PLACE_ANY, 0, 0, 153 }
	},
	{		/* LEIFANG */
		{ LIST_NONE, PLACE_ANY, 1, 1, LIST_NONE },
		{ LIST_NONE, PLACE_ANY, 1, 1, LIST_NONE },
		{ 110, PLACE_TURN | 2, 0, 1, LIST_NONE },
		{ 112, PLACE_ANY, 0, 1, LIST_NONE },
		{ LIST_DANGER_ZONE, 0, 1, 1, LIST_NONE },
		{ 116, 2, 0, 0, LIST_NONE },
		{ 118, PLACE_ANY, 0, 0, 123 }
	},
	{		/* AYANE */
		{ LIST_NONE, PLACE_ANY, 1, 1, LIST_NONE },
		{ LIST_NONE, PLACE_ANY, 1, 1, LIST_NONE },
		{ 27, PLACE_TURN | 1, 0, 1, LIST_NONE },
		{ LIST_DANGER_ZONE, 0, 1, 1, LIST_NONE },
		{ 31, 1, 0, 0, LIST_AYANE5_WON },
		{ 37, 3, 0, 0, LIST_NONE },
		{ 39, PLACE_ANY, 0, 0, 44 }
	},
	{		/* BANKOTSUBOU */
		{ LIST_NONE, PLACE_ANY, 1, 1, LIST_NONE },
		{ LIST_NONE, PLACE_ANY, 1, 1, LIST_NONE },
		{ LIST_NONE, PLACE_ANY, 1, 1, LIST_NONE },
		{ LIST_NONE, PLACE_ANY, 1, 1, LIST_NONE },
		{ LIST_NONE, PLACE_ANY, 1, 1, LIST_NONE },
		{ LIST_NONE, PLACE_ANY, 1, 1, LIST_NONE },
		{ LIST_NONE, PLACE_ANY, 1, 1, LIST_NONE }
	}
} ;

/* the scenes shown one after another, each list ended by SCENE_NONE; STORY_SCENE has the lists' places */
Uint8 scene_list[212] = {
	3, SCENE_NONE, SCENE_NONE, 3, SCENE_NONE, SCENE_NONE, SCENE_NONE, 15, SCENE_NONE, 16, SCENE_NONE, 5, SCENE_NONE, 4, SCENE_NONE, 35, SCENE_NONE,
	7, SCENE_NONE, 8, SCENE_NONE, 13, 40, SCENE_NONE, SCENE_NONE, 42, SCENE_NONE, 10, SCENE_NONE, 16, SCENE_NONE, 5, SCENE_NONE, 6, SCENE_NONE,
	36, SCENE_NONE, 51, SCENE_NONE, 13, 40, SCENE_NONE, SCENE_NONE, SCENE_NONE, 2, SCENE_NONE, 43, SCENE_NONE, 44, SCENE_NONE, 11, SCENE_NONE,
	16, SCENE_NONE, 17, SCENE_NONE, 32, SCENE_NONE, 10, SCENE_NONE, 9, SCENE_NONE, 13, 40, SCENE_NONE, SCENE_NONE, 12, SCENE_NONE, 52, SCENE_NONE,
	19, SCENE_NONE, 17, SCENE_NONE, 19, SCENE_NONE, 16, SCENE_NONE, 7, SCENE_NONE, 14, SCENE_NONE, 13, 40, SCENE_NONE, SCENE_NONE, 22, SCENE_NONE,
	51, SCENE_NONE, 15, SCENE_NONE, 53, SCENE_NONE, 16, SCENE_NONE, 52, SCENE_NONE, 13, 40, SCENE_NONE, SCENE_NONE, 20, SCENE_NONE, 37, SCENE_NONE,
	23, SCENE_NONE, 54, SCENE_NONE, 41, SCENE_NONE, 32, SCENE_NONE, 16, SCENE_NONE, 18, SCENE_NONE, 13, 40, SCENE_NONE, SCENE_NONE, SCENE_NONE,
	24, SCENE_NONE, 30, SCENE_NONE, 46, SCENE_NONE, 16, SCENE_NONE, 33, SCENE_NONE, 25, SCENE_NONE, 13, 40, SCENE_NONE, SCENE_NONE,
	49, 50, SCENE_NONE, 30, SCENE_NONE, 16, SCENE_NONE, 33, SCENE_NONE, 13, 40, SCENE_NONE, SCENE_NONE, SCENE_NONE, 26, SCENE_NONE, SCENE_NONE,
	72, SCENE_NONE, 46, SCENE_NONE, 45, SCENE_NONE, 16, SCENE_NONE, 13, 40, SCENE_NONE, SCENE_NONE, SCENE_NONE, 47, SCENE_NONE, 18, SCENE_NONE,
	16, SCENE_NONE, 27, SCENE_NONE, 13, 40, SCENE_NONE, SCENE_NONE, SCENE_NONE, 31, SCENE_NONE, 16, SCENE_NONE, 27, SCENE_NONE, 13, 40, SCENE_NONE,
	SCENE_NONE, SCENE_NONE, 28, SCENE_NONE, 29, SCENE_NONE, 45, SCENE_NONE, 16, SCENE_NONE, 13, 40, SCENE_NONE, SCENE_NONE, SCENE_NONE, 48, SCENE_NONE,
	58, SCENE_NONE, 16, SCENE_NONE
} ;

/* nothing reads these */
Uint8 unk_0C155EFC[70] = {
	0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
} ;

/* the stages of a story's matches, STG_PICK where one is picked */
Sint8 story_stage[13][7] = {
	/* ZACK */
	{ STG_PICK, STG_PICK, STG_FIREFLY, STG_CHURCH, STG_DEATH_VALLEY, STG_DANGER_ZONE, STG_MIYAMA },
	/* TINA */
	{ STG_CHURCH, STG_PICK, STG_PICK, STG_FIREFLY, STG_DANGER_ZONE, STG_SPIRAL, STG_MIYAMA },
	/* JANNLEE */
	{ STG_CHURCH, STG_PICK, STG_PICK, STG_FIREFLY, STG_DANGER_ZONE, STG_WHITE_STORM, STG_MIYAMA },
	/* EIN */
	{ STG_DRAGON_HILLS, STG_CHURCH, STG_DANGER_ZONE, STG_SPIRAL, STG_FIREFLY, STG_MIYAMA, STG_MIYAMA },
	/* HAYABUSA */
	{ STG_PICK, STG_PICK, STG_FIREFLY, STG_PICK, STG_DANGER_ZONE, STG_CHURCH, STG_MIYAMA },
	/* KASUMI */
	{ STG_CHURCH, STG_BIO_LAB, STG_FIREFLY, STG_DANGER_ZONE, STG_WHITE_STORM, STG_MIYAMA, STG_MIYAMA },
	/* GENFU */
	{ STG_PICK, STG_PICK, STG_PICK, STG_OPERA, STG_DANGER_ZONE, STG_WHITE_STORM, STG_MIYAMA },
	/* HELENA */
	{ STG_PICK, STG_DRAGON_HILLS, STG_DANGER_ZONE, STG_SPIRAL, STG_PICK, STG_OPERA, STG_MIYAMA },
	/* LEON */
	{ STG_PICK, STG_DRAGON_HILLS, STG_PICK, STG_DEATH_VALLEY, STG_PICK, STG_DANGER_ZONE, STG_MIYAMA },
	/* BASS */
	{ STG_PICK, STG_PICK, STG_PICK, STG_OPERA, STG_DANGER_ZONE, STG_PICK, STG_MIYAMA },
	/* LEIFANG */
	{ STG_PICK, STG_PICK, STG_WHITE_STORM, STG_OPERA, STG_DANGER_ZONE, STG_FIREFLY, STG_MIYAMA },
	/* AYANE */
	{ STG_PICK, STG_PICK, STG_OPERA, STG_DANGER_ZONE, STG_WHITE_STORM, STG_FIREFLY, STG_MIYAMA },
	/* BANKOTSUBOU */
	{ STG_PICK, STG_PICK, STG_PICK, STG_PICK, STG_PICK, STG_PICK, STG_MIYAMA }
} ;

/* and what it is picked from: how many, and which */
Uint8 story_stage_cand[13][9] = {
	/* ZACK */
	{ 4, STG_WHITE_STORM, STG_OPERA, STG_DRAGON_HILLS, STG_SPIRAL, STG_NONE, STG_NONE, STG_NONE, STG_NONE },
	/* TINA */
	{ 4, STG_WHITE_STORM, STG_DEATH_VALLEY, STG_OPERA, STG_DRAGON_HILLS, STG_NONE, STG_NONE, STG_NONE, STG_NONE },
	/* JANNLEE */
	{ 4, STG_DEATH_VALLEY, STG_OPERA, STG_DRAGON_HILLS, STG_SPIRAL, STG_NONE, STG_NONE, STG_NONE, STG_NONE },
	/* EIN */
	{ 2, STG_DEATH_VALLEY, STG_DRAGON_HILLS, STG_NONE, STG_NONE, STG_NONE, STG_NONE, STG_NONE, STG_NONE },
	/* HAYABUSA */
	{ 5, STG_DEATH_VALLEY, STG_WHITE_STORM, STG_OPERA, STG_DRAGON_HILLS, STG_SPIRAL, STG_NONE, STG_NONE, STG_NONE },
	/* KASUMI */
	{ 3, STG_DEATH_VALLEY, STG_DRAGON_HILLS, STG_SPIRAL, STG_NONE, STG_NONE, STG_NONE, STG_NONE, STG_NONE },
	/* GENFU */
	{ 5, STG_FIREFLY, STG_DEATH_VALLEY, STG_CHURCH, STG_DRAGON_HILLS, STG_SPIRAL, STG_NONE, STG_NONE, STG_NONE },
	/* HELENA */
	{ 4, STG_FIREFLY, STG_DEATH_VALLEY, STG_WHITE_STORM, STG_CHURCH, STG_NONE, STG_NONE, STG_NONE, STG_NONE },
	/* LEON */
	{ 5, STG_FIREFLY, STG_WHITE_STORM, STG_CHURCH, STG_OPERA, STG_SPIRAL, STG_NONE, STG_NONE, STG_NONE },
	/* BASS */
	{ 6, STG_FIREFLY, STG_DEATH_VALLEY, STG_WHITE_STORM, STG_CHURCH, STG_DRAGON_HILLS, STG_SPIRAL, STG_NONE, STG_NONE },
	/* LEIFANG */
	{ 4, STG_DEATH_VALLEY, STG_CHURCH, STG_DRAGON_HILLS, STG_SPIRAL, STG_NONE, STG_NONE, STG_NONE, STG_NONE },
	/* AYANE */
	{ 4, STG_DEATH_VALLEY, STG_CHURCH, STG_DRAGON_HILLS, STG_SPIRAL, STG_NONE, STG_NONE, STG_NONE, STG_NONE },
	/* BANKOTSUBOU */
	{ 8, STG_FIREFLY, STG_DEATH_VALLEY, STG_WHITE_STORM, STG_CHURCH, STG_DANGER_ZONE, STG_OPERA, STG_DRAGON_HILLS, STG_SPIRAL }
} ;

/* the stages of the other modes */
Uint8 tag_stage[7] = {
	STG_DANGER_ZONE2, STG_DANGER_ZONE2, STG_DANGER_ZONE2, STG_DANGER_ZONE2, STG_DANGER_ZONE2, STG_DANGER_ZONE2,
	STG_DANGER_ZONE2
} ;

Uint8 time_stg[5] = {
	STG_DANGER_ZONE, STG_DRAGON_HILLS, STG_SPIRAL, STG_DEATH_VALLEY, STG_BIO_LAB
} ;

Uint8 time_stage[3] = {
	STG_FIREFLY, STG_CHURCH, STG_OPERA
} ;

Uint8 vs_stage[VS_STG_MAX] = {
	STG_DANGER_ZONE, STG_DRAGON_HILLS, STG_SPIRAL, STG_WHITE_STORM, STG_DANGER_ZONE2, STG_DEATH_VALLEY,
	STG_OPERA, STG_DANGER_ZONE, STG_FIREFLY, STG_BIO_LAB, STG_CHURCH,
	STG_DANGER_ZONE, STG_DRAGON_HILLS, STG_SPIRAL, STG_WHITE_STORM, STG_DANGER_ZONE2, STG_DEATH_VALLEY,
	STG_OPERA, STG_DANGER_ZONE, STG_AERIAL_GARDEN, STG_BIO_LAB, STG_CHURCH
} ;

/* the fighters a story can be played with */
Uint8 chr_story_no[12] = {
	KASUMI, BASS, TINA, JANNLEE, LEIFANG, ZACK, AYANE, HAYABUSA, EIN, HELENA, GENFU, LEON
} ;

/* where the fighters stand as a round or a scene begins */
START_PLACE start_place[28] = {
	{ 0.0f, 0.0f, 0x0000, 2.0f },
	{ 0.0f, 0.0f, 0x0000, 2.0f },
	{ 0.5f, 0.0f, 0x0000, 2.0f },
	{ 9.81f, -1.92f, 0x38E3, 2.21f },
	{ 0.0f, 0.0f, 0x0000, 2.0f },
	{ -11.1f, 0.7f, 0xFD27, 2.0f },
	{ 0.0f, -3.0f, 0x0000, 2.0f },
	{ -0.02f, -0.03f, 0x0000, 2.03f },
	{ -7.1f, 5.8f, 0x4E38, 2.0f },
	{ 1.36f, 2.0f, 0x0000, 2.08f },
	{ 0.0f, 0.0f, 0x0000, 2.0f },
	{ -1.5f, 1.0f, 0x0000, 2.0f },
	{ 0.0f, 0.0f, 0x0000, 2.0f },
	{ 0.07f, 0.02f, 0x0000, 2.18f },
	{ -2.5f, 12.0f, 0x8000, 2.0f },
	{ -8.5f, 11.5f, 0xE38E, 2.0f },
	{ -11.0f, 0.0f, 0x0000, 2.0f },
	{ 19.0f, 6.0f, 0x671C, 2.0f },
	{ 3.0f, 10.0f, 0x93E9, 2.0f },
	{ 6.0f, -20.0f, 0x582D, 2.0f },
	{ -10.0f, -13.5f, 0xCE38, 2.0f },
	{ -7.4f, -11.0f, 0x8000, 2.0f },
	{ 7.6f, 12.5f, 0xEEEE, 2.0f },
	{ 2.0f, -13.0f, 0xB49F, 2.0f },
	{ 6.0f, 19.0f, 0x182D, 2.0f },
	{ 0.0f, 0.0f, 0x8000, 2.0f },
	{ -4.0f, 2.0f, 0x58E3, 2.0f },
	{ 6.0f, 2.5f, 0xA38E, 2.0f }
} ;

/* those of each stage */
Uint8 start_place_no[30][12] = {
	{ 0, 1, 2, 0, 14, 15, 0, 0, 0, 0, 0, 0 },
	{ 0, 3, 4, 5, 16, 17, 18, 19, 20, 21, 22, 0 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 6, 7, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0, 13, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 16, 17, 18, 19, 20, 21, 22, 0 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0, 11, 12, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0, 10, 0, 0, 23, 24, 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 25, 26, 27, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 8, 9, 8, 8, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }
} ;


/****************************************************************/
/*			Work												*/
/****************************************************************/
Sint32 fight_step ;
Sint32 unk_0C243468 ;
Uint8 opp_again ;
Uint8 opp_main[2] ;
Sint32 count_wait ;
Sint32 over_wait ;
Sint32 over_wait2 ;
Uint8 cont_voice ;
Uint8 entry_old[2] ;
Sint8 load_first ;
Uint32 credit_old0 ;
Uint32 coin_old0 ;
Uint32 credit_old1 ;
Uint32 coin_old1 ;
Uint8 heal_cnt[2] ;
PL_INFO *win_info ;
PL_INFO *lose_info ;
Uint8 win_side ;
Uint8 round_next ;
Uint8 play_stat_old ;
Uint8 main_pl_old ;
Uint16 round_cnt ;
Float end_dist ;
Uint8 bgm_ready ;
Uint8 stage_order[13] ;
Uint8 scene_no ;
SCENE_CHR scene_chr[2] ;
Uint8 main_sel[3] ;
STORY_SCENE story_scene[STORY_MAX] ;
Uint8 scene_fight ;
Uint8 scene_on ;
Sint32 end_wait ;
Uint8 voice_step ;
Uint8 com_init_req ;
Uint8 scene_skip ;
Uint8 fade_step ;
Uint8 unk_0C2434F0 ;
Uint8 replay_save_slot ;
Uint8 tag_opp[5][2] ;
Uint8 result_load ;


/****************************************************************/
/*			Routines											*/
/****************************************************************/
/* the fight's task */
void fight_task( void )
{
	fight_init() ;
	while( 1 ) {
		task_sleep( 1 ) ;
		if( play_stat == PLAY_OVER ) {
			fight_over() ;
			continue ;
		}
		if( play_stat == PLAY_CONTINUE ) {
			fight_continue() ;
			continue ;
		}
		entry_count() ;
		switch( fight_step ) {
		case FS_START :
			fight_start() ;
			break ;
		case FS_PLAY :
			fight_play() ;
			break ;
		case FS_END :
			fight_end() ;
			break ;
		case FS_REPLAY :
			fight_replay() ;
			break ;
		case FS_RESULT :
			fight_result() ;
			break ;
		case FS_LOAD :
			fight_load() ;
			break ;
		case FS_NONE :
			break ;
		}
	}
}

/* the other tasks of a fight are held */
static void fight_pause( void )
{
	task_pause( TASK_VIEW ) ;
	task_pause( TASK_JUDGE ) ;
	task_pause( TASK_CMD ) ;
	task_pause( TASK_PL ) ;
	task_pause( TASK_PL_POS ) ;
	task_pause( TASK_PL_BONE ) ;
	task_pause( TASK_PL_HIT ) ;
	task_pause( TASK_CAMERA ) ;
	task_pause( TASK_PL_DRAW ) ;
	task_pause( TASK_STG ) ;
}

/* a game begins: it is all to be loaded */
static void fight_init( void )
{
	all_clear = 0 ;
	game_end = 0 ;
	camera_start() ;
	fight_task_create() ;
	fight_pause() ;
	cont_on = 0 ;
	count_wait = COUNT_TIME ;
	fight_set() ;
	fight_step = FS_LOAD ;
	fight_stat = FS_LOAD ;
	load_first = 1 ;
	play_stat_old = play_stat ;
	main_pl_old = main_pl ;
	scene_on = 0 ;
	announce_no = ANNOUNCE_NONE ;
	fade_step = FADE_NONE ;
	unk_0C2434F0 = 0 ;
}

/* the mode's settings: the level, the time, the life and the rounds to win */
void fight_set( void )
{
	Sint32	i, pl ;
	PL_INFO	*p ;

	match_ready = 1 ;
	round_over = 0 ;
	replay_save_slot = 0 ;
	round_start = 0 ;
	scene_first = 0 ;
	tag_next = 0 ;
	switch( game_mode ) {
	case MODE_STORY : {
		life_dec[0] = 1 ;
		life_dec[1] = 1 ;
		if( play_stat == PLAY_ONE ) {
			difficult = backup[0].level_story ;
			time_no = 0 ;
			time_full = 99 ;
			life_max[0] = life_max_tbl[4] ;
			life_max[1] = life_max_tbl[4] ;
			if( backup[0].life_free_story == LIFE_FREE ) {
				life_dec[0] = 0 ;
				life_dec[1] = 0 ;
			}
			win_need = win_tbl[backup[0].point_story] ;
			pl = ( pl_info[0].entry == 1 ) ? 0 : 1 ;
			main_chr = sel_chr[pl][0] ;
			main_costume = sel_costume[pl][0] ;
			story_on = 1 ;
			/* the same side again, as in the arm for a tag battle: not needed */
			pl = ( pl_info[0].entry == 1 ) ? 0 : 1 ;
		}
		else {
			time_no = backup[0].time_vs ;
			time_full = time_tbl[time_no] ;
			life_max[0] = life_max_tbl[backup[0].life_vs] ;
			life_max[1] = life_max_tbl[backup[0].life_vs] ;
			if( backup[0].life_vs == LIFE_FREE ) {
				life_dec[0] = 0 ;
				life_dec[1] = 0 ;
			}
			win_need = win_tbl[backup[0].point_vs] ;
			story_on = 0 ;
		}
		for( i = 0 ; i <= 7 ; i ++ ) best_stage_time[BEST_STORY][i] = backup[0].best_stage_time[BEST_STORY][i] ;
		break ;
	}
	case MODE_TIME : {
		life_dec[0] = 1 ;
		life_dec[1] = 1 ;
		if( play_stat == PLAY_ONE ) {
			difficult = backup[0].level_time ;
			time_no = backup[0].time_time ;
			time_full = time_tbl[time_no] ;
			life_max[0] = life_max_tbl[backup[0].life_time] ;
			life_max[1] = life_max_tbl[backup[0].life_time] ;
			if( backup[0].life_time == LIFE_FREE ) {
				life_dec[0] = 0 ;
				life_dec[1] = 0 ;
			}
			win_need = win_tbl[backup[0].point_time] ;
			pl = ( pl_info[0].entry == 1 ) ? 0 : 1 ;
			main_chr = sel_chr[pl][0] ;
			main_costume = sel_costume[pl][0] ;
			main_side = pl ;
			pl = ( pl_info[0].entry == 1 ) ? 0 : 1 ;	/* not needed */
		}
		else {
			time_no = backup[0].time_vs ;
			time_full = time_tbl[time_no] ;
			life_max[0] = life_max_tbl[backup[0].life_vs] ;
			life_max[1] = life_max_tbl[backup[0].life_vs] ;
			if( backup[0].life_vs == LIFE_FREE ) {
				life_dec[0] = 0 ;
				life_dec[1] = 0 ;
			}
			win_need = win_tbl[backup[0].point_vs] ;
		}
		for( i = 0 ; i <= 8 ; i ++ ) best_stage_time[BEST_TIME][i] = backup[0].best_stage_time[BEST_TIME][i] ;
		story_on = 0 ;
		break ;
	}
	case MODE_TAG : {
		life_dec[0] = 1 ;
		life_dec[1] = 1 ;
		if( play_stat == PLAY_ONE ) {
			difficult = backup[0].level_tag ;
			time_no = 0 ;
			time_full = 99 ;
			life_max[0] = life_max_tbl[backup[0].life_tag] ;
			life_max[1] = life_max_tbl[backup[0].life_tag] ;
			if( backup[0].life_tag == LIFE_FREE ) {
				life_dec[0] = 0 ;
				life_dec[1] = 0 ;
			}
			pl = ( pl_info[0].entry == 1 ) ? 0 : 1 ;
			win_need = win_tbl[backup[0].point_tag] ;
			if( pl_info[0].entry == 1 ) {
				p = &pl_info[0] ;
				pl = 0 ;
			}
			else {
				p = &pl_info[1] ;
				pl = 1 ;
			}
			p->slot = p->slot & 1 ;
			p->chr = team_chr[pl][0] ;
			p->costume = team_costume[pl][0] ;
			for( i = 0 ; i <= 7 ; i ++ ) stage_order[i] = tag_stage[i] ;
		}
		else {
			time_no = 0 ;
			time_full = 99 ;
			life_max[0] = life_max_tbl[backup[0].life_tag] ;
			life_max[1] = life_max_tbl[backup[0].life_tag] ;
			if( backup[0].life_tag == LIFE_FREE ) {
				life_dec[0] = 0 ;
				life_dec[1] = 0 ;
			}
			win_need = win_tbl[backup[0].point_tag] ;
		}
		time_full = 99 ;
		for( i = 0 ; i <= 5 ; i ++ ) best_stage_time[BEST_TAG][i] = backup[0].best_stage_time[BEST_TAG][i] ;
		story_on = 0 ;
		break ;
	}
	case MODE_SURVIVAL : {
		life_dec[0] = 1 ;
		life_dec[1] = 1 ;
		if( play_stat == PLAY_ONE ) {
			difficult = backup[0].level_surv ;
			time_no = backup[0].time_surv ;
			time_full = time_tbl[time_no] ;
			life_max[0] = life_max_tbl[backup[0].life_surv] ;
			life_max[1] = life_max_tbl[backup[0].life_surv] ;
			if( backup[0].life_surv == LIFE_FREE ) {
				life_dec[0] = 0 ;
				life_dec[1] = 0 ;
			}
			win_need = 1 ;
			pl = ( pl_info[0].entry == 1 ) ? 0 : 1 ;
			main_chr = sel_chr[pl][0] ;
			main_costume = sel_costume[pl][0] ;
			main_side = pl ;
		}
		else {
			time_no = backup[0].time_vs ;
			time_full = time_tbl[time_no] ;
			life_max[0] = life_max_tbl[backup[0].life_vs] ;
			life_max[1] = life_max_tbl[backup[0].life_vs] ;
			if( backup[0].life_vs == LIFE_FREE ) {
				life_dec[0] = 0 ;
				life_dec[1] = 0 ;
			}
			win_need = win_tbl[backup[0].point_vs] ;
			story_on = 0 ;
		}
		story_on = 0 ;
		break ;
	}
	case MODE_ATTRACT : {
		life_dec[0] = 0 ;
		life_dec[1] = 0 ;
		life_max[0] = life_max_tbl[backup[0].life_vs] ;
		life_max[1] = life_max_tbl[backup[0].life_vs] ;
		difficult = 3 ;
		win_need = 1 ;
		break ;
	}
	}
}

/* the other tasks of a fight */
static void fight_task_create( void )
{
	task_create( view_task, TASK_VIEW ) ;
	task_create( judge_task, TASK_JUDGE ) ;
	task_create( cmd_task, TASK_CMD ) ;
	task_create( pl_task, TASK_PL ) ;
	task_create( pl_pos_task, TASK_PL_POS ) ;
	task_create( pl_bone_task, TASK_PL_BONE ) ;
	task_create( pl_hit_task, TASK_PL_HIT ) ;
	task_create( camera_task, TASK_CAMERA ) ;
	task_create( pl_draw_task, TASK_PL_DRAW ) ;
	task_create( stg_task, TASK_STG ) ;
}

/* the game is over: its words for a while, and then the end of it */
static void fight_over( void )
{
	if( all_clear == 1 ) {
		game_end = 1 ;
		play_stat = PLAY_CONTINUE ;
		cont_count = 0 ;
		cont_on = 0 ;
		announce_no = ANNOUNCE_NONE ;
		pl_info[0].entry = 0 ;
		pl_info[1].entry = 0 ;
		game_count() ;
		if( game_mode == MODE_STORY && main_chr == KASUMI ) {
			fight_pause() ;
			fight_stat = FS_LOAD ;
		}
		/* nothing comes of this test */
		else if( game_mode == MODE_STORY && story_scene[STORY_MAX - 1].after == LIST_NONE ) ;
	}
	else if( over_wait == 0 && over_wait2 == 0 ) {
		pl_info[0].entry = 0 ;
		pl_info[1].entry = 0 ;
		cont_count = 0 ;
		cont_on = 0 ;
		if( game_mode != MODE_SURVIVAL ) fight_pause() ;
		game_end = 1 ;
		play_stat = PLAY_CONTINUE ;
		if( win_limit == 0 || win_row < win_limit ) game_count() ;
		all_clear = 0 ;
	}
	else {
		if( over_wait == OVER_TIME ) {
			win_pose = 0 ;
			if( over_wait2 == 0 ) over_wait2 = 180 ;
			if( game_mode == MODE_SURVIVAL ) {
				over_wait2 = 1 ;
				over_wait = 1 ;
			}
			if( ( win_limit != 0 && win_row >= win_limit ) || game_mode == MODE_SURVIVAL || cont_ok == 0 ) {
				if( game_mode == MODE_STORY || game_mode == MODE_TIME ) snd_se( VOICE_GAME_OVER ) ;
				else if( game_mode != MODE_SURVIVAL ) snd_se( VOICE_GAME_OVER ) ;
				switch( game_mode ) {
				case MODE_SURVIVAL :
					break ;
				default :
					announce_no = ANNOUNCE_GAME_OVER ;
					break ;
				}
			}
		}
		if( over_wait ) over_wait -- ;
		if( over_wait2 ) over_wait2 -- ;
		if( over_wait2 || over_wait == 0 ) return ;
		if( key[win_pl ^ 1].trg & KEY_START ) over_wait = 0 ;
	}
}

/* the one who lost may go on: the count, and the game over at its end */
static void fight_continue( void )
{
	if( pl_info[0].entry == 1 ) {
		if( credit_old0 < credit.slot[0].credit || coin_old0 < credit.slot[0].coin ) {
			cont_count = 10 ;
			count_wait = 0 ;
		}
		credit_old0 = credit.slot[0].credit ;
		coin_old0 = credit.slot[0].coin ;
	}
	else if( pl_info[1].entry == 1 ) {
		if( credit.chute_type == CHUTE_COMMON ) {
			if( credit_old0 < credit.slot[0].credit || coin_old0 < credit.slot[0].coin ) {
				cont_count = 10 ;
				count_wait = 0 ;
			}
			credit_old0 = credit.slot[0].credit ;
			coin_old0 = credit.slot[0].coin ;
		}
		else {
			if( credit_old1 < credit.slot[1].credit || coin_old1 < credit.slot[1].coin ) {
				cont_count = 10 ;
				count_wait = 0 ;
			}
			credit_old1 = credit.slot[1].credit ;
			coin_old1 = credit.slot[1].coin ;
		}
	}
	if( cont_count != 0 || count_wait != 0 ) {
		cont_on = 1 ;
		if( cont_count <= 7 ) {
			if( pl_info[0].entry == 1 ) {
				if( key[0].trg & KEY_BUTTON ) if( cont_count ) count_wait = 0 ;
			}
			else {
				if( key[1].trg & KEY_BUTTON ) if( cont_count ) count_wait = 0 ;
			}
		}
		if( count_wait ) count_wait -- ;
		else {
			cont_count -- ;
			count_wait = COUNT_TIME ;
			announce_no = ANNOUNCE_CONTINUE ;
			if( cont_count != 9 ) snd_se( SE_COUNT ) ;
			if( win_pose ) {
				win_pose = 0 ;
				pl_info[win_pl].disp = 0 ;
				pl_info[win_pl ^ 1].disp = 1 ;
				if( game_mode == MODE_TAG ) {
					tag_work.state = 0 ;
					tag_work.on = 0 ;
				}
			}
			if( cont_voice == 0 ) {
				cont_voice = 1 ;
				lose_voice() ;
			}
		}
		if( over_wait2 ) over_wait2 -- ;
	}
	else {
		snd_voice_free_all() ;
		snd_stop( SND_STOP_ALL ) ;
		snd_stop( SND_STOP_BGM ) ;
		play_stat = PLAY_OVER ;
		announce_no = ANNOUNCE_GAME_OVER ;
		snd_se( VOICE_GAME_OVER ) ;
		over_wait = OVER_TIME ;
	}
}

/* the count is over: the side that is out is on Kasumi or Ayane again when it next chooses */
static void entry_end( void )
{
	cont_on = 0 ;
	if( pl_info[0].entry == 0 ) {
		last_chr[0] = KASUMI ;
		last_costume[0] = 0 ;
	}
	else {
		last_chr[1] = AYANE ;
		last_costume[1] = 0 ;
	}
}

/* the count for the one who is out to come in, while the other plays */
static void entry_count( void )
{
	if( cont_on == 1 ) {
		if( cont_count != 0 || count_wait != 0 ) {
			if( pl_info[0].entry == 0 ) {
				if( credit_old0 < credit.slot[0].credit || coin_old0 < credit.slot[0].coin ) {
					cont_count = 10 ;
					count_wait = 0 ;
				}
				credit_old0 = credit.slot[0].credit ;
				coin_old0 = credit.slot[0].coin ;
			}
			else if( pl_info[1].entry == 0 ) {
				if( credit.chute_type == CHUTE_COMMON ) {
					if( credit_old0 < credit.slot[0].credit || coin_old0 < credit.slot[0].coin ) {
						cont_count = 10 ;
						count_wait = 0 ;
					}
					credit_old0 = credit.slot[0].credit ;
					coin_old0 = credit.slot[0].coin ;
				}
				else {
					if( credit_old1 < credit.slot[1].credit || coin_old1 < credit.slot[1].coin ) {
						cont_count = 10 ;
						count_wait = 0 ;
					}
					credit_old1 = credit.slot[1].credit ;
					coin_old1 = credit.slot[1].coin ;
				}
			}
			if( cont_count <= 7 ) {
				if( pl_info[0].entry == 0 ) {
					if( key[0].trg & KEY_BUTTON && cont_count ) count_wait = 0 ;
				}
				else {
					if( key[1].trg & KEY_BUTTON && cont_count ) count_wait = 0 ;
				}
			}
			if( count_wait ) {
				count_wait -- ;
				/* a frame that took two counts for two */
				if( count_wait && conte_on == 1 && nl_vwait_count != 1 ) count_wait -- ;
			}
			else {
				cont_count -- ;
				count_wait = COUNT_TIME ;
				/* nothing comes of this test */
				if( cont_count == 9 ) ;
			}
		}
		else {
			entry_end() ;
		}
	}
}

/* another kind of game than the last, or another player in it: all is set for it */
void fight_mode_ck( void )
{
	if( game_mode != mode_pl[main_pl] || play_stat_old != play_stat || main_pl_old != main_pl ) {
		game_mode = mode_pl[main_pl] ;
		mode_sel = mode_pl[main_pl] ;
		team_chr[main_pl][0] = sel_chr[main_pl][0] ;
		team_costume[main_pl][0] = sel_costume[main_pl][0] ;
		team_chr[main_pl][1] = sel_chr[main_pl][1] ;
		team_costume[main_pl][1] = sel_costume[main_pl][1] ;
		if( game_mode != MODE_TAG ) {
			pl_info[main_pl].chr = team_chr[main_pl][0] ;
			pl_info[main_pl].costume = team_costume[main_pl][0] ;
			pl_info[main_pl].slot = pl_info[main_pl].slot & 1 ;
		}
		fight_set() ;
	}
}

/* the other tasks go on */
static void fight_restart( void )
{
	task_restart( TASK_VIEW ) ;
	task_restart( TASK_JUDGE ) ;
	task_restart( TASK_CMD ) ;
	task_restart( TASK_PL ) ;
	task_restart( TASK_PL_POS ) ;
	task_restart( TASK_PL_BONE ) ;
	task_restart( TASK_PL_HIT ) ;
	task_restart( TASK_CAMERA ) ;
	task_restart( TASK_PL_DRAW ) ;
	task_restart( TASK_STG ) ;
}

/* a game's opponents, by its mode */
static void opp_set( void )
{
	if( game_mode == MODE_STORY ) story_opp_set() ;
	else if( game_mode == MODE_TIME ) time_opp_set() ;
	else if( game_mode == MODE_TAG ) tag_opp_set() ;
	else if( game_mode == MODE_SURVIVAL ) surv_opp_set() ;
	else demo_opp_set() ;
}

/* the stage's other part is the one the fight begins in */
static void stg_first_part( void )
{
	if( stg_pair[stg_no[stg_bank]] != STG_PAIR_NONE ) {
		if( stg_pair[stg_no[stg_bank]] == STG_PAIR_2ND ) stg_bank ^= 1 ;
	}
	stg_part = 0 ;
}

/* a side's fighter is the one loaded in its slot (n is the caller's); a side's five places follow the other's */
#define LOAD_CHR_GET( pl )							\
	n = pl_info[pl].slot >> 1 ;							\
	pl_info[pl].chr = load.now_no[pl][n] ;					\
	*( team_chr[0] + ( pl ) * 5 + n ) = load.now_no[pl][n] ;		\
	pl_info[pl].costume = load.now_costume[pl][n] ;			\
	*( team_costume[0] + ( pl ) * 5 + n ) = load.now_costume[pl][n] ;

/* the next match is loaded: who it is against and where, their files and voices */
static void fight_load( void )
{
	PL_INFO	*p ;
	Uint8	n ;

	announce_no = ANNOUNCE_NONE ;
	win_pose = 0 ;
	p = pl_info, p[0].disp = 1 ;	/* one statement */
	p[1].disp = 1 ;
	join_off = 0 ;
	view_reset() ;
	p[0].win = 0 ;
	p[1].win = 0 ;
	round_num = round_no = 0 ;
	fight_pause() ;
	if( play_stat == PLAY_ONE ) fight_mode_ck() ;
	entry_old[0] = pl_info[0].entry ;
	entry_old[1] = pl_info[1].entry ;
	if( play_stat == PLAY_TWO || play_stat == PLAY_DEMO || ( play_stat == PLAY_ONE && game_mode == MODE_TAG )
		|| ( play_stat == PLAY_ONE && ( game_mode == MODE_STORY || game_mode == MODE_SURVIVAL || game_mode == MODE_TIME )
			&& ( load_first == 1 || opp_new == 1 ) ) ) {
		load_first = 0 ;
		if( play_stat == PLAY_ONE ) opp_set() ;
		else if( play_stat == PLAY_DEMO ) demo_opp_set() ;
		nlSetBackColor( 0, 0, 0 ) ;
		if( game_mode == MODE_STORY && play_stat == PLAY_ONE ) {
			if( stage_cnt == 0 ) match_load() ;
			story_next_load() ;
			if( stage_cnt != 0 ) {
				snd_voice_free_all() ;
				fight_bgm_load() ;
				snd_voice_load( pl_info[0].chr, 0 ) ;
				snd_voice_load( pl_info[1].chr, 1 ) ;
			}
			if( stg_part ) {
				stg_part = 0 ;
				stg_reload = 1 ;
			}
		}
		else match_load() ;
	}
	else {
		if( game_mode == MODE_STORY ) {
			story_next_load() ;
			if( stg_part ) {
				stg_part = 0 ;
				stg_reload = 1 ;
			}
			if( story_scene[stage_cnt].before == LIST_NONE ) {
				snd_voice_free_all() ;
				fight_bgm_load() ;
				snd_voice_load( pl_info[0].chr, 0 ) ;
				snd_voice_load( pl_info[1].chr, 1 ) ;
				stg_first_part() ;
			}
			else snd_voice_free_all() ;
		}
		else {
			if( play_stat == PLAY_ONE && game_mode == MODE_SURVIVAL ) {
				if( stage_cnt % SURV_MAX == 0 ) opp_set() ;
			}
			match_reload() ;
			pl_info[0].disp = 1 ;
			p = &pl_info[1] ;
			p->disp = 1 ;
			stg_disp.on = 1 ;
			snd_voice_free_all() ;
			fight_bgm_load() ;
			snd_voice_load( pl_info[0].chr, 0 ) ;
			snd_voice_load( p->chr, 1 ) ;
			if( play_stat == PLAY_ONE ) stg_first_part() ;
			if( 0 ) stg_part ^= 1 ;		/* the stage's other part for a test, a guess; forced */
		}
	}
	com_level_set() ;
	next_stage_load() ;
	disp_off() ;
	LOAD_CHR_GET( 0 ) ;
	LOAD_CHR_GET( 1 ) ;
	stg_no[stg_bank] = load.now_no[LOAD_STG][stg_bank] ;
	stg_reload = 1 ;
	pl_new = 3 ;
	fight_restart() ;
	fight_stat = fight_step ;
	intro_pl = 0 ;
	task_sleep( 1 ) ;
	entry_count() ;
	fight_step = FS_START ;
	match_ready = 1 ;
}

/* a round begins: the story's scene before the first, and the fighters come out */
static void fight_start( void )
{
	Sint32	pl ;

	snd_stop( SND_STOP_SE ) ;
	tag_next = 0 ;
	com_init_req = 0 ;
	intro_pl = 0 ;
	fight_stat = fight_step ;
	if( match_ready == 1 ) {
		replay_save_slot = 0 ;
		next_stage_load() ;
		intro_done = 0 ;
	}
	else {
		round_place_set() ;
		intro_done = 1 ;
	}
	time_left = time_full ;
	time_frac = 0 ;
	pl = ( pl_info[0].entry == 1 ) ? 0 : 1 ;
	if( play_stat == PLAY_ONE && game_mode == MODE_STORY ) {
		if( match_ready == 1 ) {
			if( story_scene[stage_cnt].before == LIST_NONE ) {
				fight_bgm_play() ;
				fight_intro() ;
				round_call( 0 ) ;
			}
			else {
				scene_first = 1 ;
				disp_off() ;
				scene_before() ;
				round_over = 0 ;
			}
		}
		else round_call( 0 ) ;
	}
	else {
		if( match_ready == 1 ) {
			fight_bgm_play() ;
			fight_intro() ;
			round_call( 0 ) ;
		}
		else round_call( 0 ) ;
	}
	fight_step = FS_PLAY ;
	heal_cnt[0] = 0 ;
	heal_cnt[1] = 0 ;
	match_ready = 0 ;
	round_start = 1 ;
	round_cnt = 0 ;
	intro_pl = 0 ;
	scene_fight = 0 ;
	scene_skip = 0 ;
}

/* the round is fought: when it ends, the winner has another win */
static void fight_play( void )
{
	Sint32	ret ;
	Uint8	pl ;
	Sint32	st ;

	if( fight_stat != fight_step ) {
		scene_first = 0 ;
		fight_stat = fight_step ;
		scene_on = 0 ;
		com_init_req = 0 ;
		morph_off_clear() ;
	}
	morph_off_set() ;
	if( game_mode == MODE_TAG ) tag_heal() ;
	if( game_mode == MODE_SURVIVAL && play_stat == PLAY_ONE ) {
		pl = ( pl_info[0].entry == 0 ) ? 0 : 1 ;
		if( voice_step == NEXT_VOICE_NONE && load.run == 0
			&& ( time_left <= time_full >> 1 || pl_info[pl].life <= life_max[pl] / 2 ) ) {
			voice_step = NEXT_VOICE_READ ;
			snd_voice_read( team_chr[pl][PARTNER_NO( pl_info[pl].slot )], pl ) ;
		}
		else if( voice_step == NEXT_VOICE_READ ) {
			if( nlaCheckWaitROMDMA() ) voice_step = NEXT_VOICE_SEND ;
		}
	}
	if( round_over == 1 ) {
		if( game_mode == MODE_TAG ) {
			ret = tag_next_in() ;
			if( ret ) return ;
		}
		if( game_mode == MODE_SURVIVAL ) {
			ret = surv_next() ;
			if( ret ) return ;
		}
		if( play_stat == PLAY_DEMO ) return ;
		round_over = 0 ;
		if( win_pl == WIN_DRAW ) {
			if( win_need * 2 - 2 == round_no ) {
				if( game_mode == MODE_SURVIVAL ) if( play_stat == PLAY_ONE ) {
					if( pl_info[0].entry == 1 ) pl_info[1].win ++ ;
					else pl_info[0].win ++ ;
				}
			}
			else if( win_need * 2 - 1 == round_no ) {
				if( play_stat == PLAY_ONE ) {
					if( pl_info[0].entry == 1 ) pl_info[1].win ++ ;
					else pl_info[0].win ++ ;
				}
				else {
					if( main_pl == 0 ) pl_info[0].win ++ ;
					else pl_info[1].win ++ ;
				}
			}
			else {
				pl_info[0].win ++ ;
				pl_info[1].win ++ ;
			}
		}
		else pl_info[win_pl].win ++ ;
		fight_step = FS_END ;
	}
	else round_cnt ++ ;
}

/* a round is over: the words, whether the match is won too, and what comes next */
static void fight_end( void )
{
	Uint8	pl, skip ;

	join_off = 0 ;
	end_wait = 120 ;
	pl = ( pl_info[0].entry == 1 ) ? 0 : 1 ;
	if( game_mode == MODE_SURVIVAL && play_stat == PLAY_ONE ) end_wait = 10 ;
	else if( game_mode == MODE_STORY && play_stat == PLAY_ONE && main_chr == KASUMI && stage_cnt + 1 >= STORY_MAX && win_pl == pl ) end_wait = 20 ;
	skip = 0 ;
	announce_no = result_no ;
	result_no = ANNOUNCE_NONE ;
	round_next = round_no ;
	win_side = win_pl ;
	if( play_stat == PLAY_TWO ) {
		if( win_pl != WIN_DRAW ) {
			if( round_best[win_pl] > round_cnt ) round_best[win_pl] = round_cnt ;
		}
	}
	if( win_pl == 0 ) {
		win_info = &pl_info[0] ;
		lose_info = &pl_info[1] ;
		round_next ++ ;
	}
	else if( win_pl == 1 ) {
		win_info = &pl_info[1] ;
		lose_info = &pl_info[0] ;
		round_next ++ ;
	}
	else {
		if( game_mode == MODE_SURVIVAL && play_stat == PLAY_ONE ) {
			if( pl_info[0].entry == 1 ) {
				win_side = 1 ;
				win_info = &pl_info[1] ;
				lose_info = &pl_info[0] ;
			}
			else {
				win_side = 0 ;
				win_info = &pl_info[0] ;
				lose_info = &pl_info[1] ;
			}
		}
		if( win_need * 2 - 1 == round_no ) {
			if( play_stat == PLAY_ONE ) {
				if( pl_info[0].entry == 1 ) {
					win_side = 1 ;
					win_info = &pl_info[1] ;
					lose_info = &pl_info[0] ;
				}
				else {
					win_side = 0 ;
					win_info = &pl_info[0] ;
					lose_info = &pl_info[1] ;
				}
			}
			else {
				if( main_pl == 0 ) {
					win_side = 0 ;
					win_info = &pl_info[0] ;
					lose_info = &pl_info[1] ;
				}
				else {
					win_side = 1 ;
					win_info = &pl_info[1] ;
					lose_info = &pl_info[0] ;
				}
			}
		}
		else {
			if( pl_info[0].win >= pl_info[1].win ) {
				win_info = &pl_info[0] ;
				lose_info = &pl_info[1] ;
				if( win_need <= win_info->win ) win_side = 0 ;
			}
			else {
				win_info = &pl_info[1] ;
				lose_info = &pl_info[0] ;
				if( win_need <= win_info->win ) win_side = 1 ;
			}
			if( win_need * 2 - 2 == round_no ) round_next ++ ;
			else round_next += 2 ;
		}
	}
	if( win_need <= win_info->win ) {
		if( play_stat == PLAY_ONE ) {
			if( win_side != pl ) {
				join_off = 1 ;
				if( story_life[pl] > 0 ) {
					story_life[pl] -- ;
					if( story_life[pl] > 0 && game_mode == MODE_STORY ) join_off = 0 ;
				}
			}
			else if( game_mode == MODE_STORY && stage_cnt + 1 >= STORY_MAX ) join_off = 1 ;
			else if( game_mode == MODE_TIME && stage_cnt + 1 >= TIME_MAX ) join_off = 1 ;
			else if( game_mode == MODE_TAG && stage_cnt + 1 >= TAG_MAX ) join_off = 1 ;
			else if( game_mode == MODE_SURVIVAL && stage_cnt + 1 >= 99 ) join_off = 1 ;
			if( join_off ) {
				if( cont_on == 1 ) entry_end() ;
			}
		}
		if( play_stat == PLAY_TWO ) {
			if( main_pl == win_side ) {
				row_next = win_row + 1 ;
				row_pl = main_pl ;
			}
			else {
				row_next = 1 ;
				row_pl = main_pl ^ 1 ;
			}
			story_life[win_side ^ 1] = 0 ;
		}
	}
	fight_stat = fight_step ;
	while( end_wait > 0 ) {
		task_sleep( 1 ) ;
		entry_count() ;
		morph_off_set() ;
		end_wait -- ;
		if( finish_blur == 1 ) if( skip != finish_blur ) {
			skip = 1 ;
			if( end_wait < 15 ) end_wait = 15 ;
		}
	}
	if( win_pl == WIN_DRAW || ( !time_left && !time_frac ) ) {
		fight_step = FS_RESULT ;
		if( win_pl != WIN_DRAW ) win_pose_get() ;
		else if( win_need * 2 - 1 == round_no ) {
			win_pl = win_side ;
			win_pose_get() ;
			win_pl = WIN_DRAW ;
		}
		else if( win_need <= pl_info[win_side].win ) {
			win_pl = win_side ;
			win_pose_get() ;
			win_pl = WIN_DRAW ;
		}
	}
	else {
		fight_step = FS_REPLAY ;
		if( game_mode == MODE_TAG ) {
			win_pose_get() ;
			fight_step = FS_RESULT ;
		}
		else if( game_mode == MODE_SURVIVAL ) {
			win_pose_get() ;
			fight_step = FS_RESULT ;
		}
		else if( skip == 1 || finish_blur == 1 ) {
			win_pose_get() ;
			fight_step = FS_RESULT ;
		}
		else if( game_mode == MODE_STORY && play_stat == PLAY_ONE && replay_off_now == 1 ) {
			win_pose_get() ;
			fight_step = FS_RESULT ;
		}
		else if( game_mode == MODE_STORY && play_stat == PLAY_ONE && main_chr == KASUMI && win_pl == pl && stage_cnt + 1 >= STORY_MAX ) {
			win_pose_get() ;
			fight_step = FS_RESULT ;
		}
		else if( game_mode == MODE_STORY && play_stat == PLAY_ONE && main_chr == AYANE && win_pl == pl && stage_cnt == 4 ) {
			end_dist = pl_dist ;
			scene_change( stage_cnt ) ;
			if( story_scene[stage_cnt].after == LIST_AYANE5_FAR || story_scene[stage_cnt].after == LIST_AYANE5_FAR2 ) {
				win_pose_get() ;
				fight_step = FS_RESULT ;
			}
		}
		else if( replay_off == 1 ) {
			win_pose_get() ;
			fight_step = FS_RESULT ;
		}
	}
	morph_off_clear() ;
	if( win_need <= win_info->win || ( game_mode == MODE_SURVIVAL && play_stat == PLAY_ONE ) ) fade_step = match_next_get( skip, win_side ) ;
	match_fade( fade_step ) ;
	end_dist = pl_dist ;
}

/* the round's end is shown again, from half speed up to full: a winner who holds B1 and B3 as it
   begins can run it back with B2, and START ends it */
static void fight_replay( void )
{
	Float	add, spd ;
	Sint32	cnt, back, hold, mode ;

	cnt = REPLAY_MAX ;
	back = 0 ;
	mode = 0 ;
	spd = 0.5F ;
	add = 0.0041666668F ;
	fight_stat = fight_step ;
	replay_time = 60.0F ;
	hold = 0 ;
	replay_frame = 60 ;
	if( win_pl == WIN_DRAW || ( time_left == 0 && time_frac == 0 ) ) cnt = 0 ;
	else {
		announce_no = ANNOUNCE_REPLAY ;
		if( win_pl == 0 ) {
			if( key[0].on & KEY_B1 && key[0].on & KEY_B3 ) hold = 1 ;
		}
		else {
			if( key[1].on & KEY_B1 && key[1].on & KEY_B3 ) hold = 1 ;
		}
		if( pl_info[win_pl].entry == 1 && hold == 1 ) mode = 2 ;
	}
	while( cnt != 0 ) {
		task_sleep( 1 ) ;
		entry_count() ;
		if( cnt <= 240 ) {
			spd += add ;
			add += 0.0F ;
			if( add > 0.01F ) add = 0.01F ;
			if( spd > 1.0F ) spd = 1.0F ;
		}
		cnt -- ;
		if( mode == 0 ) {
			if( ( pl_info[0].entry == 1 && key[0].trg & KEY_START ) || ( pl_info[1].entry == 1 && key[1].trg & KEY_START ) ) break ;
			if( replay_time < REPLAY_MAX - 1.0F ) replay_time += spd ;
			else cnt = 0 ;
		}
		else {
			if( ( pl_info[0].entry == 1 && key[0].trg & KEY_START ) || ( pl_info[1].entry == 1 && key[1].trg & KEY_START ) ) break ;
			if( win_pl == 0 ) {
				if( key[0].on & KEY_B2 ) back = 1 ;
				else back = 0 ;
			}
			else if( win_pl == 1 ) {
				if( key[1].on & KEY_B2 ) back = 1 ;
				else back = 0 ;
			}
			if( back == 0 ) {
				if( replay_time < REPLAY_MAX - 1.0F ) replay_time += spd ;
				else cnt = 0 ;
			}
			else {
				replay_time -= spd ;
				if( 0.0F > replay_time ) replay_time = 0.0F ;
			}
		}
		replay_frame = replay_time ;
	}
	replay_frame = REPLAY_MAX - 1 ;
	replay_time = REPLAY_MAX - 1.0F ;
	fight_step = FS_RESULT ;
	win_pose_get() ;
	match_fade( fade_step ) ;
}

/* the match is over: the wins, who goes on and what follows, and the winner's pose */
static void fight_result( void )
{
	Uint8	words ;
	Uint8	pl, cont, cnt, step, scene, story, no, part, chr, edge, done, next, p, go ;
	PL_INFO	*win, *lose ;
	Sint32	wait, lost, se ;

	wait = RESULT_TIME ;
	win_pose = 0 ;
	cnt = stage_cnt ;
	play_stat_old = play_stat ;
	main_pl_old = main_pl ;
	no = stage_cnt ;
	story = 0 ;
	sec_count_on = 0 ;
	if( play_stat == PLAY_ONE ) {
		if( game_mode == MODE_STORY ) {
			story = 1 ;
			scene = 0 ;
			if( story_scene[no].after != LIST_NONE && story_scene[no].result == 0 ) scene = 1 ;
		}
		sec_count_on = 1 ;
	}
	pl = ( pl_info[0].entry == 1 ) ? 0 : 1 ;
	chr = pl_info[pl].chr ;
	if( play_stat == PLAY_TWO && game_mode != MODE_TAG ) {
		if( time_left != 0 || time_frac != 0 ) {
			replay_save( replay_save_slot ) ;
			replay_save_slot ++ ;
		}
	}
	if( win = win_info, win_pl != WIN_DRAW ) {	/* forced */
		if( pl_info[win_pl].entry == 1 ) {
			words = ANNOUNCE_WINNER ;
			se = VOICE_WINNER ;
		}
		else {
			words = ANNOUNCE_YOU_LOSE ;
			se = VOICE_YOU_LOSE ;
		}
	}
	else if( win_need * 2 - 1 == round_no ) {
		if( play_stat == PLAY_ONE ) {
			words = ANNOUNCE_YOU_LOSE ;
			se = VOICE_YOU_LOSE ;
		}
		else {
			words = ANNOUNCE_WINNER ;
			se = VOICE_WINNER ;
		}
	}
	else if( pl_info[0].win != pl_info[1].win ) {
		if( win_need <= win->win ) {
			if( win->entry == 1 ) {
				words = ANNOUNCE_WINNER ;
				se = VOICE_WINNER ;
			}
			else {
				words = ANNOUNCE_YOU_LOSE ;
				se = VOICE_YOU_LOSE ;
			}
		}
		else {
			se = VOICE_DRAW ;
			words = ANNOUNCE_DRAW ;
		}
	}
	else {
		words = ANNOUNCE_DRAW ;
		se = VOICE_DRAW ;
		if( 0 ) se ++ ;		/* forced */
	}
	lose = lose_info ;
	next = round_next ;
	win_pl = win_side ;
	if( win_need <= win->win ) {
		step = FS_LOAD ;
		if( play_stat == PLAY_ONE ) {
			lost = 0 ;
			if( win->entry == 0 ) {
				if( game_mode == MODE_STORY && story_life[pl] > 0 ) {
					pl_info[0].win = 0 ;
					pl_info[1].win = 0 ;
					round_no = 0 ;
					round_num = 0 ;
					story = 0 ;
					step = FS_START ;
				}
				else if( cont_ok == 1 && game_mode != MODE_SURVIVAL ) {
					play_stat = PLAY_CONTINUE ;
					cont_count = 10 ;
					count_wait = COUNT_TIME ;
					cont_voice = 0 ;
				}
				else {
					play_stat = PLAY_OVER ;
					over_wait = OVER_TIME ;
					lose->entry = 0 ;
				}
			}
			else {
				cnt ++ ;
				surv_life = win->life ;
				if( game_mode == MODE_SURVIVAL ) if( cnt > 99 ) {
					play_stat = PLAY_OVER ;
					step = FS_LOAD ;
					all_clear = 1 ;
					stage_cnt = 100 ;
				}
				match_keep() ;
				if( ( game_mode == MODE_STORY && cnt >= STORY_MAX ) || ( game_mode == MODE_TIME && cnt >= TIME_MAX )
					|| ( game_mode == MODE_TAG && cnt >= TAG_MAX ) ) {
					play_stat = PLAY_OVER ;
					step = FS_LOAD ;
					all_clear = 1 ;
				}
			}
		}
		else {
			unk_0C0D9C4A( 0 ) ;
			hud_reset() ;
			cont = 0 ;
			if( main_pl == win_pl ) {
				win_row = row_next ;
				load_first = 1 ;
				if( game_mode == MODE_SURVIVAL ) pl_info[win_pl].life = surv_life ;
			}
			else {
				cont = 0x80 ;
				game_pl = win_pl ;
				main_pl = win_pl ;
				win_row = row_next ;
				cnt = 0 ;
				stage_cnt = 0 ;
				opp_new = 1 ;
				clock_min = 0 ;
				clock_sec = 0 ;
				clock_frm = 0 ;
				continue_num = 0 ;
				continue_old = 0 ;
				surv_score = 0 ;
				surv_score_old = 0 ;
				chain_time = 0 ;
				chain_time_old = 0 ;
				chain_num = 0 ;
				chain_num_old = 0 ;
				score_combo_old = 0 ;
				surv_life = life_max_tbl[backup[0].life_surv] ;
				com_new[0] = 1 ;
				com_new[1] = 1 ;
			}
			if( win_limit == 0 || win_row < win_limit ) {
				play_stat = PLAY_ONE ;
				load_first = 1 ;
				unk_0C256179 = 1 ;
				if( cont_ok == 1 ) {
					cont_on = 1 ;
					cont_count = 10 ;
				}
				vs_count( cont ) ;
			}
			else {
				win->entry = 0 ;
				play_stat = PLAY_OVER ;
				over_wait = OVER_TIME ;
				cont ++ ;
				vs_count( cont ) ;
			}
			lose->entry = 0 ;
			lost = 1 ;
		}
	}
	else {
		step = FS_START ;
		if( play_stat == PLAY_TWO ) ;		/* nothing comes of this test */
	}
	if( story && step == FS_LOAD && story_scene[no].result == 0 && play_stat != PLAY_CONTINUE ) ;	/* a scene comes: no result screen */
	else {
		if( ( game_mode == MODE_SURVIVAL && play_stat == PLAY_OVER && play_stat_old == PLAY_ONE )
			|| ( game_mode == MODE_TIME && all_clear == 1 && play_stat_old == PLAY_ONE ) ) {
			fight_stat = FS_RESULT ;
			announce_no = ANNOUNCE_NONE ;
		}
		else {
			fight_stat = FS_RESULT ;
			announce_no = words ;
			snd_se( se ) ;
		}
	}
	if( game_mode == MODE_SURVIVAL && play_stat == PLAY_OVER && play_stat_old == PLAY_ONE ) {
		win_pl = pl ;
		pl_info[pl].entry = 1 ;
		win_pose_get() ;
		pl_info[pl].entry = 0 ;
		pl_info[pl ^ 1].disp = 0 ;
	}
	cont_sel_on = 0 ;
	if( play_stat != PLAY_OVER && step == FS_LOAD && lost == 1 && ( cont & 0x80 ) ) cont_sel_on = 1 ;
	else task_sleep( 1 ) ;
	join_off = 0 ;
	if( step == FS_LOAD ) ;		/* nothing comes of this test */
	if( win_pl == WIN_DRAW ) wait = 60 ;
	part = stg_bank ;
	go = GO_NONE ;
	done = 0 ;
	edge = win_edge_ck() ;
	if( story && step == FS_LOAD ) {
		if( play_stat != PLAY_CONTINUE ) {
			if( scene != 0 ) go = GO_SCENE ;
			else go = GO_STORY ;
		}
	}
	else if( play_stat_old == PLAY_ONE && game_mode == MODE_TIME && load_first != 1 && step == FS_LOAD ) if( cnt < TIME_MAX ) go = GO_TIME ;
	if( !edge && go != GO_NONE ) {
		if( go == GO_STORY ) {
			scene_change( no ) ;
			story_next_load() ;
			done = 1 ;
		}
		else if( go == GO_TIME ) {
			opp_req( cnt ) ;
			done = 1 ;
		}
	}
	if( game_mode == MODE_SURVIVAL && play_stat == PLAY_OVER && play_stat_old == PLAY_ONE ||
		game_mode == MODE_TIME && play_stat_old == PLAY_ONE && all_clear == 1 ) last_result() ;
	else if( cont_sel_on == 1 ) {
		join_off = 1 ;
		task_create( cont_sel_task, TASK_CONT_SEL ) ;
		while( cont_sel_on == 1 ) task_sleep( 1 ) ;
		join_off = 0 ;
	}
	else if( !story || step == FS_START || story_scene[no].result == 1 || play_stat == PLAY_CONTINUE ) {
		for( ; wait ; wait -- ) {
			task_sleep( 1 ) ;
			entry_count() ;
			if( go > GO_SCENE && edge != 0 && part != stg_bank && !done ) {
				if( go == GO_STORY ) {
					scene_change( no ) ;
					story_next_load() ;
					done = 1 ;
				}
				else if( go == GO_TIME ) {
					opp_req( cnt ) ;
					done = 1 ;
				}
			}
			if( win_pose == 0 ) {
				if( win_pl != WIN_DRAW ) p = win_pl ;
				else p = main_pl ;
				win_pose = win_pose_ck( p ) ;
				if( win_pose ) {
					pl_info[p ^ 1].disp = 0 ;
					nlsndSystemControl( BANK_VOICE, SND_SE_VOLUME_BIAS, backup[0].voice_vol + 10 ) ;
					nlsndSystemControl( BANK_VOICE + 1, SND_SE_VOLUME_BIAS, backup[0].voice_vol + 10 ) ;
					nlsndSystemControl( BANK_VOICE + 2, SND_SE_VOLUME_BIAS, backup[0].voice_vol + 10 ) ;
					nlsndSystemControl( BANK_VOICE + 3, SND_SE_VOLUME_BIAS, backup[0].voice_vol + 10 ) ;
					voice_off[p] = 0 ;
				}
			}
			if( pl_info[0].entry == 1 ) if( all_clear != 1 && play_stat != PLAY_CONTINUE ) if( win_pl != WIN_DRAW ) if( key[0].trg & KEY_START ) break ;
			if( pl_info[1].entry == 1 ) if( all_clear != 1 && play_stat != PLAY_CONTINUE ) if( win_pl != WIN_DRAW ) if( key[1].trg & KEY_START ) break ;
			if( all_clear != 1 ) if( win_pl != WIN_DRAW ) if( play_stat == PLAY_OVER ) {
				if( win_row < win_limit ) {
					if( key[win_pl].trg & KEY_START ) break ;
				}
				else {
					if( key[PL_MAX].trg & KEY_START ) break ;
				}
			}
			if( win_pose == 1 ) if( pl_info[win_pl].move_stat == MV_END ) break ;
		}
	}
	task_sleep( 1 ) ;
	entry_count() ;
	match_fade( fade_step ) ;
	if( go != GO_NONE && !done ) {
		if( go == GO_STORY ) {
			scene_change( no ) ;
			story_next_load() ;
		}
		else if( go == GO_TIME ) opp_req( cnt ) ;
		else {
			scene_change( no ) ;
			disp_off() ;
			story_scene_load( 1, no ) ;
		}
	}
	if( load.run == 1 ) {
		result_load = 1 ;
		load_wait() ;
	}
	else result_load = 0 ;
	if( game_mode == MODE_SURVIVAL && play_stat == PLAY_OVER ) win_pl = win_side ;
	if( all_clear == 1 ) stage_cnt = cnt ;
	else {
		if( step == FS_LOAD && play_stat != PLAY_CONTINUE && lost == 0 ) stage_count() ;
		stage_cnt = cnt ;
		round_no = next ;
		fight_step = step ;
		round_num ++ ;
	}
	if( story != 0 && story_scene[no].after != LIST_NONE
		&& ( ( step == FS_LOAD && play_stat != PLAY_CONTINUE ) || all_clear == 1 ) ) {
		if( all_clear == 1 || story_scene[no].after == LIST_EIN2_WON || story_scene[no].after == LIST_HAYABUSA6_WON || story_scene[no].after == LIST_LEON2_WON
			|| story_scene[no].after == LIST_HELENA2_WON || story_scene[no].after == LIST_BASS2_WON || story_scene[no].after == LIST_TINA2_WON ) {
			snd_voice_free_all() ;
			snd_stop( SND_STOP_ALL ) ;
			snd_stop( SND_STOP_BGM ) ;
		}
		disp_off() ;
		story_scene_load( 1, no ) ;
		scene_after() ;
	}
	if( step == FS_LOAD && win->entry == 1 ) {
		snd_voice_free_all() ;
		snd_stop( SND_STOP_ALL ) ;
		snd_stop( SND_STOP_BGM ) ;
	}
	if( step == FS_LOAD ) if( play_stat != PLAY_CONTINUE && ( game_mode != MODE_TAG || stage_cnt != cnt ) ) {
		snd_voice_free_all() ;
		snd_stop( SND_STOP_ALL ) ;
		snd_stop( SND_STOP_BGM ) ;
	}
	if( all_clear == 1 ) {
		pl_info[0].entry = 0 ;
		pl_info[1].entry = 0 ;
		if( game_mode == MODE_STORY ) {
			pl_info[win_pl].chr = main_chr ;
			pl_info[win_pl].costume = main_costume ;
		}
	}
	nlsndSystemControl( BANK_VOICE, SND_SE_VOLUME_BIAS, backup[0].voice_vol ) ;
	nlsndSystemControl( BANK_VOICE + 1, SND_SE_VOLUME_BIAS, backup[0].voice_vol ) ;
	nlsndSystemControl( BANK_VOICE + 2, SND_SE_VOLUME_BIAS, backup[0].voice_vol ) ;
	nlsndSystemControl( BANK_VOICE + 3, SND_SE_VOLUME_BIAS, backup[0].voice_vol ) ;
	if( game_mode == MODE_STORY && play_stat_old == PLAY_ONE ) continue_old = continue_num ;
}

/* the files of the match: the fighters' and the stage's where they are not loaded yet, and the voices */
static void match_load( void )
{
	Uint8	req, stg_req ;
	Uint8	a, b, pl ;

	pl_new = 3 ;
	stg_reload = 1 ;
	req = 0 ;
	stg_req = 0 ;
	if( game_mode == MODE_STORY || game_mode == MODE_TIME || game_mode == MODE_SURVIVAL
		|| ( game_mode == MODE_ATTRACT && demo_tag != 1 ) ) {
		if( play_stat == PLAY_ONE ) {
			a = pl_info[0].slot >> 1 ;
			b = pl_info[1].slot >> 1 ;
		}
		else {
			a = 0 ;
			b = 0 ;
		}
		if( load.now_no[0][a] != team_chr[0][a] || load.now_costume[0][a] != team_costume[0][a] || load.scene[0][a] != 0 ) {
			load_chr_req( pl_info[0].slot, 0, 0, team_chr[0][a], team_costume[0][a] ) ;
			req = 1 ;
		}
		else chr_ready[0][0] = 1 ;
		if( load.now_no[1][b] != team_chr[1][b] || load.now_costume[1][b] != team_costume[1][b] || load.scene[1][b] ) {
			load_chr_req( pl_info[1].slot, 0, 1, team_chr[1][b], team_costume[1][b] ) ;
			req = 1 ;
		}
		else chr_ready[1][0] = 1 ;
		fight_stage_set() ;
		if( load.now_no[LOAD_STG][0] != stg_no[0] ) {
			load_stg_req( 0, stg_no[0] ) ;
			stg_req = 1 ;
		}
		if( stg_pair[stg_no[0]] >= 0 ) {
			stg_no[1] = stg_pair[stg_no[0]] ;
			if( load.now_no[LOAD_STG][1] != stg_no[1] ) {
				load_stg_req( 1, stg_no[1] ) ;
				stg_req = 1 ;
			}
		}
		if( req | stg_req ) {
			load_start( 0 ) ;
			load_wait() ;
		}
		pl = ( pl_info[0].entry == 1 ) ? 0 : 1 ;
		if( play_stat != PLAY_ONE ) pl = 0 ;
		snd_voice_free_all() ;
		fight_bgm_load() ;
		if( bgm_ready ) {
			snd_voice_load( pl_info[pl].chr, pl ) ;
			snd_voice_load( pl_info[pl ^ 1].chr, pl ^ 1 ) ;
		}
		else if( req != 0 ) {
			snd_voice_free_all() ;
			snd_voice_load( pl_info[pl].chr, pl ) ;
			snd_voice_load( pl_info[pl ^ 1].chr, pl ^ 1 ) ;
		}
		else {
			snd_voice_load( pl_info[pl].chr, pl ) ;
			snd_voice_load( pl_info[pl ^ 1].chr, pl ^ 1 ) ;
		}
	}
	else {
		if( load.now_no[0][0] != team_chr[0][0] || load.now_costume[0][0] != team_costume[0][0] || load.scene[0][0] != 0 ) {
			load_chr_req( 0, 0, 0, team_chr[0][0], team_costume[0][0] ) ;
			req = 1 ;
		}
		if( load.now_no[0][1] != team_chr[0][1] || load.now_costume[0][1] != team_costume[0][1] || load.scene[0][1] ) {
			load_chr_req( 2, 0, 0, team_chr[0][1], team_costume[0][1] ) ;
			req = 1 ;
		}
		if( load.now_no[1][0] != team_chr[1][0] || load.now_costume[1][0] != team_costume[1][0] || load.scene[1][0] ) {
			load_chr_req( 1, 0, 1, team_chr[1][0], team_costume[1][0] ) ;
			req = 1 ;
		}
		if( load.now_no[1][1] != team_chr[1][1] || load.now_costume[1][1] != team_costume[1][1] || load.scene[1][1] ) {
			load_chr_req( 3, 0, 1, team_chr[1][1], team_costume[1][1] ) ;
			req = 1 ;
		}
		fight_stage_set() ;
		if( load.now_no[LOAD_STG][0] != stg_no[0] ) {
			load_stg_req( 0, stg_no[0] ) ;
			stg_req = 1 ;
		}
		if( stg_pair[stg_no[0]] >= 0 ) {
			stg_no[1] = stg_pair[stg_no[0]] ;
			if( load.now_no[LOAD_STG][1] != stg_no[1] ) {
				load_stg_req( 1, stg_no[1] ) ;
				stg_req = 1 ;
			}
		}
		if( req | stg_req ) {
			load_start( 0 ) ;
			load_wait() ;
		}
		snd_voice_free_all() ;
		fight_bgm_load() ;
		if( bgm_ready ) {
			snd_voice_load( team_chr[0][0], 0 ) ;
			snd_voice_load( team_chr[1][0], 1 ) ;
			snd_voice_load( team_chr[0][1], 2 ) ;
			snd_voice_load( team_chr[1][1], 3 ) ;
		}
		else if( req != 0 ) {
			snd_voice_free_all() ;
			snd_voice_load( team_chr[0][0], 0 ) ;
			snd_voice_load( team_chr[1][0], 1 ) ;
			snd_voice_load( team_chr[0][1], 2 ) ;
			snd_voice_load( team_chr[1][1], 3 ) ;
		}
		else {
			snd_voice_load( team_chr[0][0], 0 ) ;
			snd_voice_load( team_chr[1][0], 1 ) ;
			snd_voice_load( team_chr[0][1], 2 ) ;
			snd_voice_load( team_chr[1][1], 3 ) ;
		}
	}
	if( play_stat == PLAY_ONE ) stg_first_part() ;
}

/* both of a side's fighters are whole */
static void tag_life_full( Sint32 pl )
{
	Uint16	*t ;

	( t = tag_life[pl] )[0] = life_max[pl] ;
	t[1] = life_max[pl] ;
}

/* all four fighters are whole */
static void team_life_full( void )
{
	Uint16	( *t )[2] ;

	( t = tag_life )[0][0] = life_max[0] ;
	t[0][1] = life_max[0] ;
	tag_life[1][0] = life_max[1] ;
	tag_life[1][1] = life_max[1] ;
}

/* the fighters are put on the stage of a new match, with their life */
void next_stage_load( void )
{
	Uint16	life ;
	Uint8	pl, n ;

	if( play_stat == PLAY_ONE ) {
		if( game_mode == MODE_STORY ) {
			if( story_scene[stage_cnt].place != PLACE_ANY ) {
				start_place_set( story_scene[stage_cnt].place & PLACE_NO ) ;
				start_place_turn() ;
			}
			else {
				n = 0 ;
				if( stage_order[stage_cnt] == STG_WHITE_STORM ) n = ( nlRand() & 1 ) + 4 ;
				else if( stage_order[stage_cnt] == STG_FIREFLY || stage_order[stage_cnt] == STG_AERIAL_GARDEN ) n = nlRand() % 7 + 4 ;
				else if( stage_order[stage_cnt] == STG_SPIRAL ) n = ( nlRand() & 1 ) + 4 ;
				else if( stage_order[stage_cnt] == STG_DRAGON_HILLS ) n = ( nlRand() & 3 ) + 4 ;
				start_place_set( n ) ;
			}
		}
		else {
			n = 0 ;
			if( stage_order[stage_cnt] == STG_WHITE_STORM ) n = ( nlRand() & 1 ) + 4 ;
			else if( stage_order[stage_cnt] == STG_FIREFLY || stage_order[stage_cnt] == STG_AERIAL_GARDEN ) n = nlRand() % 7 + 4 ;
			else if( stage_order[stage_cnt] == STG_SPIRAL ) n = ( nlRand() & 1 ) + 4 ;
			else if( stage_order[stage_cnt] == STG_DRAGON_HILLS ) n = ( nlRand() & 3 ) + 4 ;
			start_place_set( n ) ;
		}
	}
	else {
		n = 0 ;
		if( stg_no[0] == STG_WHITE_STORM ) n = ( nlRand() & 1 ) + 4 ;
		else if( stg_no[0] == STG_FIREFLY || stg_no[0] == STG_AERIAL_GARDEN ) n = nlRand() % 7 + 4 ;
		else if( stg_no[0] == STG_SPIRAL ) n = ( nlRand() & 1 ) + 4 ;
		else if( stg_no[0] == STG_DRAGON_HILLS ) n = ( nlRand() & 3 ) + 4 ;
		start_place_set( n ) ;
	}
	pl_round_init() ;
	tag_life_full( 0 ) ;
	tag_life_full( 1 ) ;
	if( play_stat == PLAY_ONE && game_mode == MODE_SURVIVAL ) {
		if( life_max[0] != 0xFFFF ) {
			pl = ( pl_info[0].entry == 1 ) ? 0 : 1 ;
			life = life_max[0] >> 1 ;
			life += surv_life ;
			if( life_max[pl] < life ) life = life_max[pl] ;
			pl_info[pl].life = life ;
			tag_life[pl][0] = life ;
		}
	}
}

/* the players' work as a round begins */
void pl_round_init( void )
{
	PL_INFO	*p ;
	Uint16	*life ;

	life = life_max ;
	for( p = &pl_info[0] ; p <= &pl_info[1] ; p ++ ) {
		p->motion = 0 ;
		p->move_stat = MV_PLAY ;
		p->hold_no = 0 ;
		p->speed = 1.0F ;
		p->damage = 0 ;
		p->heal = 0 ;
		p->combo_damage = 0 ;
		p->loss = 0 ;
		p->move = 0 ;
		p->move_from = 0 ;
		p->move_next = 0 ;
		p->act = 0 ;
		p->crouch = 0 ;
		p->face_down = 0 ;
		p->head_down = 0 ;
		p->view_side = 0 ;
		p->att_side = 0 ;
		p->part = PT_START ;
		p->foot = 0 ;
		p->move_new = 0 ;
		p->att_hit = 0 ;
		p->touch = 0 ;
		p->wall_touch = WT_NONE ;
		p->guard = 0 ;
		p->jump_part = JP_START ;
		p->jump_kind = 0 ;
		p->jump_way = JW_FRONT ;
		p->hit_kind = 0 ;
		p->fly = 0 ;
		p->hit_height = 0 ;
		p->free = 0 ;
		p->hold_ok = 0 ;
		p->lying = 0 ;
		p->fall = 0 ;
		p->edge_drop = 0 ;
		p->att_height = 0 ;
		p->wall_part = 0 ;
		p->disp = 1 ;
		p->let_go = 0 ;
		p->turn_on = 0 ;
		p->hit_no = 0 ;
		p->turn_way = 0 ;
		p->unk_59 = 0 ;
		p->hit = 0 ;
		p->ukemi = 0 ;
		p->fall_done = 0 ;
		p->combo_on = 0 ;
		p->combo = 0 ;
		p->combo_new = 0 ;
		p->free_used = 0 ;
		p->stance = STANCE_NONE ;
		p->life = *life ++ ;
	}
}

/* the fighters are put where the last round left them, a step apart and off the walls */
static void round_place_set( void )
{
	Sint32	opp, ang, wall ;
	Float	dist, x, z ;
	PL_INFO	*p, *q ;

	if( win_pl != WIN_DRAW ) {
		opp = win_pl ^ 1 ;
		p = &pl_info[opp] ;
		q = &pl_info[win_pl] ;
	}
	else {
		opp = main_pl ^ 1 ;
		p = &pl_info[opp] ;
		q = &pl_info[main_pl] ;
	}
	if( stg_no[stg_bank] == STG_DEATH_VALLEY && stg_part ) {
		ang = fatan2( p->z, p->x ) ;
		x = 11.0F * fsca_cos( ang ) ;
		z = 11.0F * fsca_sin( ang ) ;
		ang = fatan2( -q->z + p->z, q->x - p->x ) ;
		pl_place( &pl_info[opp], x, z, 1.0F, ang ) ;
		ang = ( ang + 0x8000 ) & 0xFFFF ;
		pl_place( &pl_info[opp ^ 1], x, z, 1.0F, ang ) ;
	}
	else if( stg_no[stg_bank] == STG_BIO_LAB ) start_place_set( 0 ) ;
	else {
		ang = fatan2( -q->z + p->z, q->x - p->x ) ;
		if( stg_no[stg_bank] != STG_DRAGON_HILLS ) {
			p->x = p->x * ( 2.0F / 3.0F ) ;
			p->z = p->z * ( 2.0F / 3.0F ) ;
		}
		wall_near_get( &wall, &dist, p->x, p->z ) ;
		if( 0.0F > dist ) {
			wall = ( wall + 0xC000 ) & 0xFFFF ;
			p->x -= dist * fsca_cos( wall ) ;
			p->z += dist * fsca_sin( wall ) ;
		}
		p->y = floor_y( p->x, p->z ) ;
		p->ang = ang & 0xFFFF ;
		p->dir = p->ang ;
		ang = ( ang + 0x8000 ) & 0xFFFF ;
		x = -( fsca_cos( ang ) * 2.0F ) ;
		z = fsca_sin( ang ) * 2.0F ;
		q->x = p->x + x ;
		q->z = p->z + z ;
		wall_near_get( &wall, &dist, q->x, q->z ) ;
		if( 0.0F > dist ) {
			wall = ( wall + 0xC000 ) & 0xFFFF ;
			q->x -= dist * fsca_cos( wall ) ;
			q->z += dist * fsca_sin( wall ) ;
		}
		q->y = floor_y( q->x, q->z ) ;
		q->ang = ang ;
		q->dir = q->ang ;
		ang = fatan2( -q->z + p->z, q->x - p->x ) ;
		p->ang = ang ;
		q->ang = ( ang + 0x8000 ) & 0xFFFF ;
		if( 0.0F > dist ) {
			x = -( fsca_cos( ang ) * 2.0F ) ;
			z = fsca_sin( ang ) * 2.0F ;
			p->x = q->x + x ;
			p->z = q->z + z ;
			p->y = floor_y( p->x, p->z ) ;
			p->ang = ang ;
			p->dir = p->ang ;
			ang = fatan2( -q->z + p->z, q->x - p->x ) ;
			p->ang = ang ;
			q->ang = ( ang + 0x8000 ) & 0xFFFF ;
		}
	}
	pl_round_init() ;
	team_life_full() ;
}

/* a fighter is whole again */
void pl_life_full( Sint32 pl )
{
	pl_info[pl].damage = 0 ;
	pl_info[pl].life = life_max[pl] ;
}

/* what an opponent wears: another's costume where the player has the same fighter in it */
Uint8 opp_costume( register Uint8 chr, Uint8 no )
{
	Uint8	pl, costume ;

	costume = 0 ;
	pl = ( pl_info[0].entry == 1 ) ? 0 : 1 ;
	if( ( chr == KASUMI && no == 1 && game_mode == MODE_STORY && main_chr == KASUMI )
		|| ( game_state == GS_ENTRY && main_chr == KASUMI ) ) {
		costume = 2 ;
		if( main_costume == 2 ) costume = 3 ;
	}
	else if( chr == TINA && no == 5 && game_mode == MODE_STORY && main_chr == BASS ) goto one ;
	else if( chr == sel_chr[pl][0] && sel_costume[pl][0] == 0 ) {
one :
		costume = 1 ;
	}
	return costume ;
}

/* the computer's level for the match */
static void com_level_set( void )
{
	if( play_stat == PLAY_ONE ) {
		if( game_mode == MODE_STORY ) com_level_no = level_tbl[difficult][stage_cnt] ;
		else if( game_mode == MODE_TIME ) com_level_no = level_tbl[difficult][stage_cnt] ;
		else if( game_mode == MODE_SURVIVAL ) com_level_no = level_surv[stage_cnt / SURV_MAX][stage_cnt % SURV_MAX] ;
		else com_level_no = level_tag[difficult][stage_cnt] ;
		if( com_level_no > 7 ) com_level_no = 7 ;
	}
	else if( play_stat == PLAY_DEMO ) com_level_no = 7 ;
}

/* the match's music is loaded, with the stage's sounds, where it is not yet: that of the one the
   player meets (in Hayabusa's third match his own), or with two players the next fighter's in the
   order of the stories */
static void fight_bgm_load( void )
{
	Uint8	no, pl, i ;

	bgm_ready = 0 ;
	if( play_stat == PLAY_DEMO ) return ;
	if( play_stat == PLAY_ONE ) {
		pl = ( pl_info[0].entry == 0 ) ? 0 : 1 ;
		if( game_mode == MODE_STORY && play_stat == PLAY_ONE && main_chr == HAYABUSA && stage_cnt == 2 )
			pl = ( pl_info[0].entry == 1 ) ? 0 : 1 ;
		no = chr_bgm[pl_info[pl].chr] ;
	}
	else {
		i = chr_story_no[vs_bgm] ;
		no = chr_bgm[i] ;
	}
	if( bgm_no != (Uint32)no ) {
		snd_stop( SND_STOP_BGM ) ;
		snd_ext_free() ;
		if( stg_no[stg_bank] == STG_DANGER_ZONE ) snd_ext_load( "c:/doa2/bin/dangset.bin" ) ;
		else if( stg_no[stg_bank] == STG_FIREFLY || stg_no[stg_bank] == STG_AERIAL_GARDEN ) snd_ext_load( "c:/doa2/bin/water.bin" ) ;
		else if( stg_no[stg_bank] == STG_WHITE_STORM ) snd_ext_load( "c:/doa2/bin/brrizard.bin" ) ;
		bgm_load( no ) ;
		bgm_ready = 1 ;
	}
}

/* and played, once it has been loaded */
static void fight_bgm_play( void )
{
	Uint8	no, pl, i ;

	if( play_stat != PLAY_DEMO ) {
		if( play_stat == PLAY_ONE ) {
			pl = ( pl_info[0].entry == 0 ) ? 0 : 1 ;
			if( game_mode == MODE_STORY && play_stat == PLAY_ONE && main_chr == HAYABUSA && stage_cnt == 2 )
				pl = ( pl_info[0].entry == 1 ) ? 0 : 1 ;
			no = chr_bgm[pl_info[pl].chr] ;
		}
		else {
			i = chr_story_no[vs_bgm] ;
			no = chr_bgm[i] ;
		}
	}
	if( bgm_ready ) {
		bgm_play( no ) ;
		bgm_ready = 0 ;
	}
}

/* a story's opponents, stages and scenes: some are fixed, the rest picked without one coming twice */
static void story_opp_set( void )
{
	Sint32	i, pl ;
	Uint8	n, no ;
	Uint8	free[13] ;
	PL_INFO	*p, *opp ;

	if( pl_info[0].entry == 1 ) {
		p = &pl_info[0] ;
		opp = &pl_info[1] ;
		pl = 1 ;
	}
	else {
		p = &pl_info[1] ;
		opp = &pl_info[0] ;
		pl = 0 ;
	}
	if( stage_cnt == 0 && opp_new == 1 ) {
		opp_new = 0 ;
		opp_again = 0 ;
		opp_main[0] = p->chr ;
		for( i = 0 ; i < 13 ; i ++ ) free[i] = 0 ;
		for( i = 0 ; story_cand[p->chr][0] > i ; i ++ ) free[i] = 1 ;
		for( i = 0 ; i < STORY_MAX ; i ++ ) {
			if( story_opp[p->chr][i] != -1 ) opp_chr[i] = story_opp[p->chr][i] ;
			else {
				n = nlRand() % story_cand[p->chr][0] ;
				while( !free[n] ) {
					n ++ ;
					if( story_cand[p->chr][0] <= n ) n = 0 ;
				}
				free[n] = 0 ;
				opp_chr[i] = story_cand[p->chr][n + 1] ;
			}
		}
		opp->slot = opp->slot & 1 ;
		OPP_SET( opp, pl, stage_cnt )
		no = chr_sel_no[p->chr] ;
		for( i = 0 ; i < 8 ; i ++ ) free[i] = 0 ;
		for( i = 0 ; story_stage_cand[no][0] > i ; i ++ ) free[i] = 1 ;
		for( i = 0 ; i < STORY_MAX ; i ++ ) {
			if( story_stage[no][i] != STG_PICK ) stage_order[i] = story_stage[no][i] ;
			else {
				n = nlRand() % story_stage_cand[no][0] ;
				while( !free[n] ) {
					n ++ ;
					if( story_stage_cand[no][0] <= n ) n = 0 ;
				}
				free[n] = 0 ;
				stage_order[i] = story_stage_cand[no][n + 1] ;
			}
		}
		for( i = 0 ; i < STORY_MAX ; i ++ ) story_scene[i] = story_scene_tbl[chr_sel_no[p->chr]][i] ;
		if( game_mode == MODE_STORY ) {
			for( i = 0 ; i < STORY_MAX ; i ++ ) {
				if( stage_order[i] == STG_DRAGON_HILLS ) if( story_scene[i].before == LIST_NONE ) {
					story_scene[i].before = LIST_DRAGON_HILLS ;
					story_scene[i].place = 0 ;
				}
			}
		}
	}
	else if( opp_again ) {
		opp_again = 0 ;
		if( opp_main[0] != p->chr ) ;		/* nothing comes of this test */
		opp->slot = opp->slot & 1 ;
		OPP_SET( opp, pl, stage_cnt )
		stg_first_part() ;
	}
	opp->slot = opp->slot & 1 ;
	OPP_SET( opp, pl, stage_cnt )
}

/* those of a time attack: the first, the fourth and the last fight have stages of their own */
static void time_opp_set( void )
{
	Sint32	i, pl ;
	Uint8	n, stg ;
	Uint8	free[13] ;
	Uint8	free2[13] ;
	PL_INFO	*p, *opp ;

	if( pl_info[0].entry == 1 ) {
		p = &pl_info[0] ;
		opp = &pl_info[1] ;
		pl = 1 ;
	}
	else {
		p = &pl_info[1] ;
		opp = &pl_info[0] ;
		pl = 0 ;
	}
	if( stage_cnt == 0 && opp_new == 1 ) {
		opp_new = 0 ;
		opp_again = 0 ;
		opp_main[0] = p->chr ;
		for( i = 0 ; i < 12 ; i ++ ) free[i] = 1 ;
		free[chr_sel_no[p->chr]] = 0 ;
		for( i = 0 ; i < TIME_MAX ; i ++ ) {
			n = nlRand() % 11 ;
			while( !free[n] ) {
				n ++ ;
				if( n >= 12 ) n = 0 ;
			}
			free[n] = 0 ;
			opp_chr[i] = opp_tbl[n] ;
		}
		OPP_SET( opp, pl, stage_cnt )
		for( i = 0 ; i < 8 ; i ++ ) {
			free[i] = 1 ;
			free2[i] = 1 ;
		}
		for( i = 0 ; i < TIME_MAX ; i ++ ) {
			if( i == 0 || i == 3 || i == 7 ) {
				n = nlRand() % 3 ;
				while( !free2[n] ) {
					n ++ ;
					if( n >= 3 ) n = 0 ;
				}
				free2[n] = 0 ;
				stg = time_stage[n] ;
				if( stg == STG_FIREFLY ) stg = ( ( nlRand() & 1 ) == 0 ) ? STG_FIREFLY : STG_AERIAL_GARDEN ;
			}
			else {
				n = nlRand() % 5 ;
				while( !free[n] ) {
					n ++ ;
					if( n >= 5 ) n = 0 ;
				}
				free[n] = 0 ;
				stg = time_stg[n] ;
			}
			stage_order[i] = stg ;
		}
	}
	else if( opp_again ) {
		opp_again = 0 ;
		if( opp_main[0] != p->chr ) ;		/* nothing comes of this test */
		opp->slot = opp->slot & 1 ;
		OPP_SET( opp, pl, stage_cnt )
		stg_first_part() ;
	}
	opp->slot = opp->slot & 1 ;
	OPP_SET( opp, pl, stage_cnt )
}

/* those of a tag battle: the set pairs, but where the player has one of a pair its partner stands in */
static void tag_opp_set( void )
{
	Sint32	i, pl, side ;
	Uint8	n ;
	Uint8	free[6] ;
	Uint8	pair[6][2] ;
	Uint8	a[2], b[2] ;
	PL_INFO	*opp ;

	if( pl_info[0].entry == 1 ) {
		opp = &pl_info[1] ;
		side = 0 ;
		pl = 1 ;
	}
	else {
		opp = &pl_info[0] ;
		side = 1 ;
		pl = 0 ;
	}
	if( stage_cnt == 0 && opp_new == 1 ) {
		opp_new = 0 ;
		opp_again = 0 ;
		opp_main[0] = team_chr[side][0] ;
		opp_main[1] = team_chr[side][1] ;
		for( i = 0 ; i < 6 ; i ++ ) {
			if( tag_opp_tbl[i][0] == team_chr[side][0] ) {
				a[0] = i ;
				a[1] = 0 ;
			}
			else if( tag_opp_tbl[i][1] == team_chr[side][0] ) {
				a[0] = i ;
				a[1] = 1 ;
			}
			if( tag_opp_tbl[i][0] == team_chr[side][1] ) {
				b[0] = i ;
				b[1] = 0 ;
			}
			else if( tag_opp_tbl[i][1] == team_chr[side][1] ) {
				b[0] = i ;
				b[1] = 1 ;
			}
			pair[i][0] = tag_opp_tbl[i][0] ;
			pair[i][1] = tag_opp_tbl[i][1] ;
			free[i] = 1 ;
		}
		if( a[0] != b[0] ) {
			if( a[0] > b[0] ) {
				pair[a[0]][a[1]] = pair[b[0]][b[1] ^ 1] ;
				free[b[0]] = 0 ;
			}
			else {
				pair[b[0]][b[1]] = pair[a[0]][a[1] ^ 1] ;
				free[a[0]] = 0 ;
			}
		}
		else free[a[0]] = 0 ;
		if( free[5] != 0 ) {
			tag_opp[4][0] = pair[5][0] ;
			tag_opp[4][1] = pair[5][1] ;
			free[5] = 0 ;
		}
		else {
			tag_opp[4][0] = pair[4][0] ;
			tag_opp[4][1] = pair[4][1] ;
			free[4] = 0 ;
		}
		for( i = 0 ; i < 4 ; i ++ ) {
			n = nlRand() % 5 ;
			while( !free[n] ) {
				n ++ ;
				if( n > 4 ) n = 0 ;
			}
			tag_opp[i][0] = pair[n][0] ;
			tag_opp[i][1] = pair[n][1] ;
			free[n] = 0 ;
		}
	}
	else if( opp_again ) {
		opp_again = 0 ;
		/* nothing comes of this test */
		if( opp_main[0] != team_chr[side][0] && opp_main[1] != team_chr[side][1] ) ;
	}
	opp->slot = opp->slot & 1 ;
	opp->chr = tag_opp[stage_cnt][0] ;
	opp->costume = opp_costume( opp->chr, stage_cnt ) ;
	team_chr[pl][0] = opp->chr ;
	team_costume[pl][0] = opp->costume ;
	team_chr[pl][1] = tag_opp[stage_cnt][1] ;
	team_costume[pl][1] = opp_costume( team_chr[pl][1], stage_cnt ) ;
}

/* the fighters of the attract mode's fights: any two, or any two pairs, that have not been on yet */
static void demo_opp_set( void )
{
	Sint32	i, j ;
	Uint8	n, m, on ;

	if( demo_tag != 1 ) {
		for( i = 0 ; i <= 1 ; i ++ ) {
			n = nlRand() % DEMO_CHR_MAX ;
			if( demo_chr_used[n] ) {
				on = 0 ;
				for( j = 1 ; j < DEMO_CHR_MAX ; j ++ ) {
					m = ( n + j ) % DEMO_CHR_MAX ;
					if( demo_chr_used[m] == 0 ) {
						n = m ;
						on = 1 ;
						break ;
					}
				}
				if( on == 0 ) {
					for( j = 0 ; j < DEMO_CHR_MAX ; j ++ ) demo_chr_used[j] = 0 ;
				}
			}
			if( i ) {
				if( pl_info[0].chr == opp_tbl[n] ) {
					n ++ ;
					if( n >= DEMO_CHR_MAX ) n -= DEMO_CHR_MAX ;
				}
			}
			demo_chr_used[n] = 1 ;
			pl_info[i].chr = opp_tbl[n] ;
		}
		pl_info[0].costume = 0 ;
		pl_info[1].costume = 0 ;
		team_chr[0][0] = pl_info[0].chr ;
		team_costume[0][0] = pl_info[0].costume ;
		team_chr[1][0] = pl_info[1].chr ;
		team_costume[1][0] = pl_info[1].costume ;
	}
	else {
		for( i = 0 ; i <= 1 ; i ++ ) {
			n = nlRand() % DEMO_TAG_MAX ;
			if( demo_tag_used[n] ) {
				on = 0 ;
				for( j = 1 ; j < DEMO_TAG_MAX ; j ++ ) {
					m = ( n + j ) % DEMO_TAG_MAX ;
					if( demo_tag_used[m] == 0 ) {
						n = m ;
						on = 1 ;
						break ;
					}
				}
				if( on == 0 ) {
					for( j = 0 ; j < DEMO_TAG_MAX ; j ++ ) demo_tag_used[j] = 0 ;
				}
			}
			if( i && pl_info[0].chr == tag_opp_tbl[n][0] ) {
				n ++ ;
				if( n >= DEMO_TAG_MAX ) n -= DEMO_TAG_MAX ;
			}
			demo_tag_used[n] = 1 ;
			pl_info[i].costume = 0 ;
			pl_info[i].chr = tag_opp_tbl[n][0] ;
			team_chr[i][0] = pl_info[i].chr ;
			team_costume[i][0] = pl_info[i].costume ;
			team_chr[i][1] = tag_opp_tbl[n][1] ;
			team_costume[i][1] = 0 ;
		}
	}
}

/* those of survival: eleven at a time, and all on one stage */
static void surv_opp_set( void )
{
	Sint32	i, pl ;
	Uint8	free[13] ;
	PL_INFO	*p, *opp ;

	if( pl_info[0].entry == 1 ) {
		p = &pl_info[0] ;
		opp = &pl_info[1] ;
		pl = 1 ;
	}
	else {
		p = &pl_info[1] ;
		opp = &pl_info[0] ;
		pl = 0 ;
	}
	if( stage_cnt == 0 && opp_new == 1 ) {
		opp_new = 0 ;
		opp_again = 0 ;
		opp_main[0] = p->chr ;
		surv_opp_pick() ;
		opp->slot = opp->slot & 1 ;
		OPP_SET( opp, pl, stage_cnt % SURV_MAX )
		for( i = 0 ; i < SURV_MAX ; i ++ ) stage_order[i] = STG_DANGER_ZONE2 ;
	}
	else if( opp_again != 0 ) {
		opp_again = 0 ;
		if( opp_main[0] != p->chr ) ;		/* nothing comes of this test */
		opp->slot = opp->slot & 1 ;
		OPP_SET( opp, pl, stage_cnt % SURV_MAX )
		stg_first_part() ;
	}
	opp->slot = opp->slot & 1 ;
	OPP_SET( opp, pl, stage_cnt % SURV_MAX )
}

/* the next eleven opponents, in any order: everyone but the player's own */
static void surv_opp_pick( void )
{
	Sint32	i ;
	Uint8	n ;
	Uint8	free[13] ;
	PL_INFO	*p ;

	p = pl_info ;
	p = ( p->entry == 1 ) ? &p[0] : &p[1] ;
	for( i = 0 ; i < 12 ; i ++ ) free[i] = 1 ;
	free[chr_sel_no[p->chr]] = 0 ;
	for( i = 0 ; i < SURV_MAX ; i ++ ) {
		n = nlRand() % 11 ;
		while( !free[n] ) {
			n ++ ;
			if( n >= 12 ) n = 0 ;
		}
		free[n] = 0 ;
		opp_chr[i] = opp_tbl[n] ;
	}
}

/* the match's stage: with two players they come by turns, unless it was chosen */
static void fight_stage_set( void )
{
	Uint8	opp ;

	if( play_stat == PLAY_ONE ) {
		if( game_mode == MODE_SURVIVAL ) stg_no[0] = STG_DANGER_ZONE2 ;
		else stg_no[0] = stage_order[stage_cnt] ;
	}
	else if( play_stat == PLAY_TWO ) {
		if( game_mode == MODE_TAG ) {
			stg_no[0] = STG_DANGER_ZONE2 ;
			if( vs_cnt > 100 ) vs_cnt = 10 ;
		}
		else if( vs_stg_sel == 0 ) {
			opp = main_pl ^ 1 ;
			if( vs_stg02[opp] != 0 ) {
				stg_no[0] = STG_DANGER_ZONE2 ;
				if( vs_cnt > 100 ) vs_cnt = 10 ;
			}
			else {
				stg_no[0] = vs_stage[vs_stg_no] ;
				vs_stg_no ++ ;
				if( vs_stg_no > VS_STG_MAX - 1 ) vs_stg_no = 0 ;
			}
		}
		vs_bgm ++ ;
		if( vs_bgm > VS_BGM_MAX - 1 ) vs_bgm = 0 ;
	}
}

/* a match won is kept: who fought it, and its replay */
static void match_keep( void )
{
	match_chr[0][stage_cnt][0] = pl_info[0].chr ;
	match_chr[0][stage_cnt][1] = pl_info[0].costume ;
	match_chr[1][stage_cnt][0] = pl_info[1].chr ;
	match_chr[1][stage_cnt][1] = pl_info[1].costume ;
	replay_save_no( stage_cnt ) ;
}

/* in a tag battle the one beaten has a partner: it comes in, and the round goes on */
static Sint32 tag_next_in( void )
{
	Uint8	i, next ;
	Sint32	on ;

	on = 0 ;
	if( time_left != 0 || time_frac != 0 ) {
		next = 0 ;
		for( i = 0 ; i < 2 ; i ++ ) {
			if( i != win_pl && PARTNER_LIFE( i ) > 0 ) next |= 1 << i ;
		}
		if( next ) {
			snd_se( VOICE_KO ) ;
			fight_stat = FS_END ;
			ko_wait_set() ;
			while( !ko_wait_ck() ) {
				morph_off_set() ;
				task_sleep( 1 ) ;
			}
			tag_next = next ;
			while( !tag_next_ck() ) {
				morph_off_set() ;
				task_sleep( 1 ) ;
			}
			round_start = 1 ;
			round_over = 0 ;
			pl_info[i].damage = 0 ;		/* i is past the last of them */
			on = 1 ;
		}
	}
	return on ;
}

/* the partner who waits is given life back, a point every 20 frames, but not in the last round */
static void tag_heal( void )
{
	Uint8	i, no ;

	if( win_need * 2 - 1 != round_no ) {
		for( i = 0 ; i < 2 ; i ++ ) {
			no = ( pl_info[i].slot >> 1 ) ^ 1 ;
			if( tag_life[i][no] > 0 && life_max[i] > tag_life[i][no] ) {
				heal_cnt[i] ++ ;
				if( heal_cnt[i] >= 20 ) {
					heal_cnt[i] = 0 ;
					tag_life[i][no] ++ ;
				}
			}
		}
	}
}

/* a side can change its fighter now: none is changing, the partner has life left and what the two
   are doing lets it */
Sint32 tag_change_ck( Sint32 pl, Sint32 back )
{
	Sint32	on ;

	on = 0 ;
	if( tag_work.state == 0 && PARTNER_LIFE( pl ) > 0 && tag_out_ck( pl ^ 1 ) == 1 ) on = 1 ;
	return on ;
}

/* it has a partner with life left */
Sint32 partner_ck( Sint32 pl )
{
	Sint32	on ;

	on = 0 ;
	if( game_mode == MODE_TAG && PARTNER_LIFE( pl ) > 0 ) on = 1 ;
	return on ;
}

/* the two win together */
Sint32 partner_with_set( Sint32 pl, Sint32 motion, VECTOR *pos )
{
	Sint32	on ;

	on = 0 ;
	if( ( game_mode == MODE_TAG && PARTNER_LIFE( pl ) > 0 ) || ( demo_tag == 1 && play_stat == PLAY_DEMO ) ) {
		on = 1 ;
		partner_in_set( pl, motion, pos ) ;
	}
	return on ;
}

/* the partner takes over */
Sint32 partner_in( Sint32 pl )
{
	Sint32	on ;

	on = 0 ;
	if( game_mode == MODE_TAG && PARTNER_LIFE( pl ) > 0 ) {
		on = 1 ;
		tag_change( pl ) ;
		pl_info[pl].stance = STANCE_NONE ;
		pl_info[pl].act = 0 ;
		PL_NEW( pl ) ;
		pl_new_cmd = pl_new ;
	}
	return on ;
}

/* survival goes on without a break: the winner has life back, and the next one comes in */
static Sint32 surv_next( void )
{
	Sint32	on, pl ;
	Uint16	life ;

	on = 0 ;
	pl = ( pl_info[0].entry == 1 ) ? 0 : 1 ;
	if( play_stat == PLAY_ONE ) {
		if( time_left == 0 && time_frac == 0 ) win_pl = ( pl_info[0].entry == 0 ) ? 0 : 1 ;
		else if( win_pl == pl ) if( stage_cnt < 99 ) on = 1 ;
	}
	if( on ) {
		round_over = 0 ;
		stage_cnt ++ ;
		if( on ) {
			surv_life = pl_info[pl].life ;
			life = ( life_max[0] >> 1 ) + surv_life ;
			if( life_max[pl] < life ) life = life_max[pl] ;
			pl_info[pl].life = life ;
			tag_life[pl][0] = life ;
			PARTNER_LIFE( pl ^ 1 ) = life_max[pl ^ 1] ;
			if( time_left != 0 || time_frac != 0 ) snd_se( VOICE_KO ) ;
			time_left = time_full ;
			time_frac = 0 ;
			surv_next_load() ;
			surv_next_in() ;
			opp_req( ( stage_cnt + 1 ) % SURV_MAX ) ;
			com_level_set() ;
			if( ( stage_cnt + 2 ) % SURV_MAX == 0 ) {
				stage_cnt = stage_cnt + 2 ;
				surv_opp_pick() ;
				stage_cnt = stage_cnt - 2 ;
			}
		}
	}
	return on ;
}

/* survival: the one beaten leaves, and the next comes in as a partner would */
static Sint32 surv_next_in( void )
{
	Uint8	i, next ;
	Sint32	on ;

	on = 0 ;
	next = 0 ;
	if( time_left != 0 || time_frac != 0 ) {
		for( i = 0 ; i < 2 ; i ++ ) {
			if( i != win_pl && PARTNER_LIFE( i ) > 0 ) next |= 1 << i ;
		}
		if( next ) {
			fight_stat = FS_END ;
			match_ready = 1 ;
			snd_voice_free() ;
			task_sleep( 1 ) ;
			surv_voice_load() ;
			ko_wait_set() ;
			while( !ko_wait_ck() ) {
				morph_off_set() ;
				task_sleep( 1 ) ;
			}
			tag_next = next ;
			while( !tag_next_ck() ) {
				morph_off_set() ;
				task_sleep( 1 ) ;
			}
			round_start = 1 ;
			round_over = 0 ;
			match_ready = 0 ;
			pl_info[i].damage = 0 ;		/* i is past the last of them */
			on = 1 ;
		}
	}
	return on ;
}

/* the files of survival's next opponent, unless they are loaded or asked for already */
static void surv_next_load( void )
{
	Uint8	pl, no, slot ;
	Uint8	chr, costume ;

	while( load.run == 1 ) task_sleep( 1 ) ;
	pl = ( pl_info[0].entry == 0 ) ? 0 : 1 ;
	no = ( pl_info[pl].slot >> 1 ) ^ 1 ;
	chr = team_chr[pl][no] ;
	costume = team_costume[pl][no] ;
	if( load.no[pl][no] != chr || load.costume[pl][no] != costume
		|| load.now_no[pl][no] != chr || load.now_costume[pl][no] != costume ) {
		slot = partner_slot( pl ) ;
		load_chr_req( slot, 0, pl, chr, costume ) ;
		load_start( 0 ) ;
		load_wait() ;
	}
}

/* and its voices */
static void surv_voice_load( void )
{
	Uint8	pl ;

	pl = ( pl_info[0].entry == 0 ) ? 0 : 1 ;
	if( voice_step == NEXT_VOICE_NONE ) {
		snd_voice_load( team_chr[pl][( pl_info[pl].slot >> 1 ) ^ 1], pl ) ;
		voice_step = NEXT_VOICE_NONE ;
	}
	if( voice_step == NEXT_VOICE_READ ) {
		while( 1 ) {
			task_sleep( 1 ) ;
			if( nlaCheckWaitROMDMA() ) {
				voice_step = NEXT_VOICE_SEND ;
				break ;
			}
		}
	}
	if( voice_step == NEXT_VOICE_SEND ) {
		snd_voice_send( team_chr[pl][( pl_info[pl].slot >> 1 ) ^ 1] ) ;		/* the side is left out */
		voice_step = NEXT_VOICE_NONE ;
	}
}

/* the result of a game's last match: the winner's pose, until it ends or is skipped */
static void last_result( void )
{
	Sint32	cnt ;
	Uint8	pl ;

	cnt = RESULT_TIME ;
	if( win_pl != WIN_DRAW ) pl = win_pl ;
	else pl = main_pl ;
	if( game_mode == MODE_SURVIVAL ) {
		pl_round_init() ;
		win_posed[0] = 0 ;
		win_posed[1] = 0 ;
		pl_info[pl ^ 1].disp = 0 ;
		task_sleep( 1 ) ;
	}
	view_reset() ;
	result_disp_init() ;
	do {
		task_sleep( 1 ) ;
		entry_count() ;
		result_disp_main() ;
		if( win_pose == 0 ) {
			win_pose = win_pose_ck( pl ) ;
			if( win_pose != 0 ) {
				pl_info[pl ^ 1].disp = 0 ;
				nlsndSystemControl( BANK_VOICE, SND_SE_VOLUME_BIAS, backup[0].voice_vol + 10 ) ;
				nlsndSystemControl( BANK_VOICE + 1, SND_SE_VOLUME_BIAS, backup[0].voice_vol + 10 ) ;
				nlsndSystemControl( BANK_VOICE + 2, SND_SE_VOLUME_BIAS, backup[0].voice_vol + 10 ) ;
				nlsndSystemControl( BANK_VOICE + 3, SND_SE_VOLUME_BIAS, backup[0].voice_vol + 10 ) ;
				voice_off[pl] = 0 ;
			}
		}
		if( win_pose == 1 ) if( pl_info[win_pl].move_stat == MV_END ) break ;
		if( cnt < RESULT_TIME - 30 ) if( key[win_pl].trg & KEY_START ) break ;
		cnt -- ;
	} while( cnt ) ;
	task_pause( TASK_PL ) ;
}

/* a versus match is counted in the backup, and with it the game against the computer it broke into:
   the low bit of kind says the backup is dated too, any bit from 8 up that the beaten one's game was
   the one broken into */
static void vs_count( Sint32 kind )
{
	Sint32	side ;
	Sint32	n ;
	Uint8	no, mode ;

	side = kind >> 3 ;
	kind = kind & 1 ;
	if( game_mode != MODE_TAG ) backup[0].use_chr[chr_sel_no[pl_info[win_pl].chr]] ++ ;
	else {
		no = tag_pair_find( team_chr[win_pl][0], team_chr[win_pl][1] ) ;
		backup[0].use_team[no] ++ ;
		backup[0].team_num[no] ++ ;
	}
	if( game_mode != MODE_TAG ) backup[0].use_chr[chr_sel_no[pl_info[win_pl ^ 1].chr]] ++ ;
	else {
		no = tag_pair_find( team_chr[win_pl ^ 1][0], team_chr[win_pl ^ 1][1] ) ;
		backup[0].use_team[no] ++ ;
		backup[0].team_num[no] ++ ;
	}
	n = ( Uint32 )game_sec[0] / VS_LEN_UNIT ;
	if( n > LEN_MAX - 1 ) n = LEN_MAX - 1 ;
	if( game_mode != MODE_TAG ) {
		backup[0].cnt_story_vs ++ ;
		backup[0].sec_story_vs += game_sec[0] ;
		backup[0].len_sec_vs += game_sec[0] ;
		backup[0].len_vs[n] ++ ;
	}
	if( game_mode == MODE_TAG ) {
		backup[0].cnt_tag_vs ++ ;
		backup[0].sec_tag_vs += game_sec[0] ;
		backup[0].len_sec_vs_tag += game_sec[0] ;
		backup[0].len_vs_tag[n] ++ ;
	}
	if( kind || side ) {
		if( ( Uint32 )game_sec[1] > 0 ) {
			if( side ) mode = mode_pl[win_pl ^ 1] ;
			else mode = mode_pl[win_pl] ;
			n = ( Uint32 )game_sec[1] / LEN_UNIT ;
			if( n > LEN_MAX - 1 ) n = LEN_MAX - 1 ;
			if( mode == MODE_STORY ) {
				backup[0].sec_story += game_sec[1] ;
				backup[0].len_sec_story += game_sec[1] ;
				backup[0].len_story[n] ++ ;
			}
			if( mode == MODE_TIME ) {
				backup[0].sec_time += game_sec[1] ;
				backup[0].len_sec_time += game_sec[1] ;
				backup[0].len_time[n] ++ ;
			}
			if( mode == MODE_TAG ) {
				backup[0].sec_tag += game_sec[1] ;
				backup[0].len_sec_tag += game_sec[1] ;
				backup[0].len_tag[n] ++ ;
			}
			if( game_mode == MODE_SURVIVAL ) {
				backup[0].sec_surv += game_sec[1] ;
				backup[0].len_sec_surv += game_sec[1] ;
				backup[0].len_surv[n] ++ ;
			}
			game_sec[1] = 0 ;
		}
	}
	game_sec[0] = 0 ;
	game_win_count() ;
	if( kind == 1 ) {
		backup_date_save() ;
		nlaUpdateTotalTime() ;
	}
}

/* a game against the computer is over: it is counted in the backup, with how long it took */
static void game_count( void )
{
	Sint32	n, no ;
	Uint8	pl ;

	game_sec[0] += game_sec[1] ;
	game_sec[1] = 0 ;
	pl = win_pl ;
	if( all_clear == 0 ) pl = win_pl ^ 1 ;
	backup[0].sec_all += game_sec[0] ;
	switch( game_mode ) {
		case MODE_STORY :
		case MODE_TIME :
		case MODE_SURVIVAL :
			backup[0].use_chr[chr_sel_no[pl_info[pl].chr]] ++ ;
			break ;
		case MODE_VERSUS :
			break ;
		case MODE_TAG :
			no = tag_pair_find( team_chr[pl][0], team_chr[pl][1] ) ;
			backup[0].use_team[no] ++ ;
			break ;
		case 6 :				/* no mode has this number */
			break ;
	}
	if( all_clear == 1 ) {
		if( game_mode == MODE_STORY ) {
			stage_cnt = STORY_MAX - 1 ;
			stage_count() ;
			stage_cnt = STORY_MAX ;
			game_sec[0] = game_sec[1] ;
			game_sec[1] = 0 ;
		}
		else if( game_mode == MODE_TIME ) {
			stage_cnt = TIME_MAX - 1 ;
			stage_count() ;
			stage_cnt = TIME_MAX ;
			game_sec[0] = game_sec[1] ;
			game_sec[1] = 0 ;
		}
		else if( game_mode == MODE_TAG ) {
			stage_cnt = TAG_MAX - 1 ;
			stage_count() ;
			stage_cnt = TAG_MAX ;
			game_sec[0] = game_sec[1] ;
			game_sec[1] = 0 ;
		}
	}
	else {
		stage_time[stage_cnt] = clock_min * 3600 + clock_sec * 60 + clock_frm ;
		if( game_mode == MODE_STORY ) {
			backup[0].rec_story[stage_cnt].num ++ ;
			STAGE_TIME( rec_story )
		}
		else if( game_mode == MODE_TIME ) {
			backup[0].rec_time[stage_cnt].num ++ ;
			STAGE_TIME( rec_time )
		}
		else if( game_mode == MODE_TAG ) {
			backup[0].rec_tag[stage_cnt].num ++ ;
			STAGE_TIME( rec_tag )
		}
	}
	n = ( Uint32 )game_sec[0] / LEN_UNIT ;
	if( n > LEN_MAX - 1 ) n = LEN_MAX - 1 ;
	if( game_mode == MODE_STORY ) {
		backup[0].cnt_story ++ ;
		backup[0].sec_story += game_sec[0] ;
		backup[0].len_sec_story += game_sec[0] ;
		backup[0].len_story[n] ++ ;
	}
	if( game_mode == MODE_TIME ) {
		backup[0].cnt_time ++ ;
		backup[0].sec_time += game_sec[0] ;
		backup[0].len_sec_time += game_sec[0] ;
		backup[0].len_time[n] ++ ;
	}
	if( game_mode == MODE_TAG ) {
		backup[0].cnt_tag ++ ;
		backup[0].sec_tag += game_sec[0] ;
		backup[0].len_sec_tag += game_sec[0] ;
		backup[0].len_tag[n] ++ ;
	}
	if( game_mode == MODE_SURVIVAL ) {
		backup[0].cnt_surv ++ ;
		backup[0].sec_surv += game_sec[0] ;
		backup[0].len_sec_surv += game_sec[0] ;
		backup[0].len_surv[n] ++ ;
	}
	game_sec[0] = 0 ;
	backup_date_save() ;
	nlaUpdateTotalTime() ;
}

/* a match against the computer is won: it is counted in its stage's record */
static void stage_count( void )
{
	game_sec[1] += game_sec[0] ;
	game_sec[0] = 0 ;
	stage_time[stage_cnt] = clock_min * 3600 + clock_sec * 60 + clock_frm ;
	if( game_mode == MODE_STORY ) {
		backup[0].rec_story[stage_cnt].num ++ ;
		backup[0].rec_story[stage_cnt].win ++ ;
		STAGE_TIME( rec_story )
	}
	else if( game_mode == MODE_TIME ) {
		backup[0].rec_time[stage_cnt].num ++ ;
		backup[0].rec_time[stage_cnt].win ++ ;
		STAGE_TIME( rec_time )
	}
	else if( game_mode == MODE_TAG ) {
		backup[0].rec_tag[stage_cnt].num ++ ;
		backup[0].rec_tag[stage_cnt].win ++ ;
		STAGE_TIME( rec_tag )
	}
}

/* the number of the pair that two characters are, in either order */
Sint32 tag_pair_find( Sint32 a, Sint32 b )
{
	Uint8	hi, lo ;
	Sint32	i ;

	if( (Uint8)a < (Uint8)b ) {
		lo = a ;
		hi = b ;
	}
	else {
		hi = a ;
		lo = b ;
	}
	for( i = tag_pair_no[lo] ; tag_pair_no[lo + 1] > i ; i ++ ) {
		if( lo == tag_pair[i][0] && hi == tag_pair[i][1] ) break ;
	}
	return i ;
}

/* the fighters are shown one after the other before the first round, and what the next match needs
   is loaded meanwhile */
static void fight_intro( void )
{
	Sint32	cnt ;
	Uint8	pl ;

	cnt = 300 ;
	scene_on = 0 ;
	stg_disp.on = 1 ;
	if( match_ready == 1 && play_stat == PLAY_ONE && game_mode == MODE_STORY ) story_next_load() ;
	if( match_ready == 1 && play_stat == PLAY_ONE && game_mode == MODE_TIME ) if( stage_cnt + 1 < TIME_MAX )
		opp_req( stage_cnt + 1 ) ;
	if( match_ready == 1 && play_stat == PLAY_ONE && game_mode == MODE_SURVIVAL )
		opp_req( ( stage_cnt + 1 ) % SURV_MAX ) ;
	voice_step = NEXT_VOICE_NONE ;
	if( play_stat != PLAY_DEMO ) {
		pl = main_pl ^ 1 ;
		intro_pl = pl + 1 ;
		pl_info[pl].disp = 1 ;
		pl_info[pl ^ 1].disp = 0 ;
		task_sleep( 1 ) ;
		do {
			task_sleep( 1 ) ;
			entry_count() ;
			cnt -- ;
			if( pl_info[pl].move_stat == MV_END || cnt == 0 ) break ;
		} while( 1 ) ;
		cnt = 300 ;
		pl = pl ^ 1 ;
		intro_pl = pl + 1 ;
		pl_info[pl].disp = 1 ;
		pl_info[pl ^ 1].disp = 0 ;
		do {
			task_sleep( 1 ) ;
			entry_count() ;
			cnt -- ;
			if( pl_info[pl].move_stat == MV_END || cnt == 0 ) {
				pl_place_opp( pl ) ;
				intro_pl = 0 ;
				break ;
			}
		} while( 1 ) ;
		pl_info[1].disp = pl_info[0].disp = 1 ;
		if( game_mode == MODE_TAG ) {
			pl_info[0].x = -1.0F ;
			pl_info[0].y = 1.0F ;
			pl_info[0].z = 0.0F ;
			pl_info[0].ang = 0 ;
			pl_info[0].move_ang = 0 ;
			pl_info[0].dir = 0 ;
			pl_info[1].x = 1.0F ;
			pl_info[1].y = 1.0F ;
			pl_info[1].z = 0.0F ;
			pl_info[1].ang = 0x8000 ;
			pl_info[1].move_ang = 0x8000 ;
			pl_info[1].dir = 0x8000 ;
		}
	}
	else {
		task_sleep( 1 ) ;
		pl_info[1].disp = pl_info[0].disp = 1 ;
		intro_done = 1 ;
	}
}

/* "GET READY" for a second, and then "FIGHT"; the demo has neither. first isn't used */
static void round_call( Sint32 first )
{
	Sint32	cnt ;

	cnt = 60 ;
	scene_on = 0 ;
	if( match_ready != 0 && play_stat == PLAY_ONE && game_mode == MODE_STORY ) story_next_load() ;
	if( play_stat != PLAY_DEMO ) {
		if( win_need * 2 - 1 == round_no ) ;		/* nothing comes of this test */
		announce_no = ANNOUNCE_GET_READY ;
		snd_se( VOICE_GET_READY ) ;
		for( ; cnt > 0 ; cnt -- ) {
			task_sleep( 1 ) ;
			entry_count() ;
		}
		announce_no = ANNOUNCE_FIGHT ;
	}
	else intro_done = 1 ;
}

/* a story's scene before a match: it plays while the match is loaded, and can be skipped after
   two seconds */
static void scene_before( void )
{
	Uint8	pl, no, skip, first ;
	Uint32	cnt ;

	no = story_scene[stage_cnt].before ;
	fight_stat = FS_PLAY ;
	fight_pause() ;
	scene_no = no ;
	conte_hud_off = 1 ;
	scene_on = 1 ;
	if( no == LIST_HELENA4 || no == LIST_EIN4 || no == LIST_ZACK5 || no == LIST_LEON4 ) stg_part = 0 ;
	scene_start() ;
	pl = ( pl_info[0].entry == 1 ) ? 0 : 1 ;
	scene_skip = skip = 0 ;
	cnt = 0 ;
	while( 1 ) {
		task_sleep( 1 ) ;
		entry_count() ;
		if( conte_on == 0 ) break ;
		else if( key[pl].trg & KEY_START && cnt >= 120 ) {
			conte_stop = 1 ;
			task_sleep( 1 ) ;
			camera_script_set( -1 ) ;
			next_stage_load() ;
			skip = 1 ;
			rule_off = 0 ;
			scene_skip = 1 ;
			intro_done = 1 ;
			view_reset() ;
		}
		cnt ++ ;
		if( nl_vwait_count != 1 ) cnt ++ ;
	}
	nlSetVsyncCount( 1 ) ;
	if( story_scene[stage_cnt].place == PLACE_ANY || skip ) {
		pl_info[0].disp = 0 ;
		pl_info[1].disp = 0 ;
		stg_disp.on = 0 ;
	}
	match_reload() ;
	stg_first_part() ;
	com_init_req = 1 ;
	fight_stat = FS_START ;
	time_left = time_full ;
	time_frac = 0 ;
	round_start = 0 ;
	round_init() ;
	scene_fight = 0 ;
	first = 0 ;
	if( story_scene[stage_cnt].place != PLACE_ANY ) {
		first = 1 ;
		if( skip == 0 ) {
			pl_round_init() ;
			start_place_turn() ;
		}
		if( skip == 0 && stage_cnt != STORY_MAX - 1 ) {
			if( story_scene[stage_cnt].intro == 0 ) scene_fight = 1 ;
		}
		else {
			snd_voice_free_all() ;
			if( bgm_ready == 0 ) fight_bgm_load() ;
			snd_voice_load( pl_info[0].chr, 0 ) ;
			snd_voice_load( pl_info[1].chr, 1 ) ;
		}
	}
	else {
		intro_done = 1 ;
		story_scene[stage_cnt].place = 0 ;
		if( stage_order[stage_cnt] == STG_WHITE_STORM ) story_scene[stage_cnt].place = ( nlRand() & 1 ) + 4 ;
		else if( stage_order[stage_cnt] == STG_FIREFLY || stage_order[stage_cnt] == STG_AERIAL_GARDEN ) story_scene[stage_cnt].place = nlRand() % 7 + 4 ;
		else if( stage_order[stage_cnt] == STG_SPIRAL ) story_scene[stage_cnt].place = ( nlRand() & 1 ) + 4 ;
		else if( stage_order[stage_cnt] == STG_DRAGON_HILLS ) story_scene[stage_cnt].place = ( nlRand() & 3 ) + 4 ;
		start_place_set( story_scene[stage_cnt].place ) ;
		next_stage_load() ;
		snd_voice_free_all() ;
		if( bgm_ready != 1 ) fight_bgm_load() ;
		snd_voice_load( pl_info[0].chr, 0 ) ;
		snd_voice_load( pl_info[1].chr, 1 ) ;
	}
	conte_hud_off = 0 ;
	if( scene_fight == 0 ) {
		pl_info[0].disp = 0 ;
		pl_info[1].disp = 0 ;
		stg_disp.on = 0 ;
	}
	fight_restart() ;
	task_sleep( 1 ) ;
	if( story_scene[stage_cnt].place == PLACE_ANY || skip != 0 ) next_stage_load() ;
	fight_bgm_play() ;
	pl_info[0].disp = 1 ;
	pl_info[1].disp = 1 ;
	stg_disp.on = 1 ;
	scene_on = 0 ;
	story_scene[stage_cnt].before = LIST_NONE ;
	if( story_scene[stage_cnt].intro == 0 ) {
		story_scene[stage_cnt].intro = 1 ;
		stg_disp.on = 1 ;
	}
	else fight_intro() ;
	round_call( first ? 1 : 0 ) ;
}

/* the scene after a match */
static void scene_after( void )
{
	Uint32	cnt ;
	Uint8	no, pl ;

	no = story_scene[stage_cnt - 1].after ;
	fight_stat = FS_PLAY ;
	conte_hud_off = 1 ;
	scene_on = 1 ;
	scene_no = no ;
	scene_start() ;
	win_pose = 0 ;
	pl = ( pl_info[0].entry == 1 ) ? 0 : 1 ;
	cnt = 0 ;
	while( 1 ) {
		task_sleep( 1 ) ;
		entry_count() ;
		if( conte_on == 0 ) break ;
		else
		if( ( key[pl].trg & KEY_START ) && cnt >= 120 ) if( all_clear == 0 ) {
			conte_stop = 1 ;
			task_sleep( 1 ) ;
			camera_script_set( -1 ) ;
			next_stage_load() ;
			rule_off = 0 ;
			view_reset() ;
		}
		cnt ++ ;
		if( nl_vwait_count != 1 ) cnt ++ ;
	}
	nlSetVsyncCount( 1 ) ;
	fight_step = FS_LOAD ;
	fight_stat = FS_LOAD ;
	round_start = 0 ;
	if( all_clear == 1 ) {
		pl_info[win_pl].chr = main_chr ;
		pl_info[win_pl].costume = main_costume ;
	}
	conte_hud_off = 0 ;
	scene_on = 0 ;
	task_sleep( 1 ) ;
}

/* the scene's task is started */
void scene_start( void )
{
	view_reset() ;
	task_create( scene_task, TASK_SCENE ) ;
	task_sleep( 1 ) ;
}

/* the task that plays the scene */
void scene_task( void )
{
	conte_main( scene_list[scene_no] ) ;
	task_exit() ;
}

/* what comes after the scene that plays is loaded, once the scene asks for it: the next of its
   list, or the match */
void scene_load_ck( void )
{
	Uint8	no, n, before, old ;

	no = stage_cnt ;
	n = scene_no ;
	if( next_load_on ) {
		n ++ ;
		scene_no = n ;
		if( scene_list[n] != SCENE_NONE ) scene_load() ;
		else if( fight_step == FS_START ) match_req( no ) ;
		else if( stage_cnt < STORY_MAX ) {
			before = story_scene[stage_cnt].before ;
			if( story_scene[stage_cnt].before == LIST_NONE ) match_req( no ) ;
			else {
				old = scene_no ;
				scene_no = before ;
				scene_load() ;
				scene_no = old ;
			}
		}
		next_load_on = 0 ;
	}
}

/* the scene that plays goes over to the next of its list */
void scene_next_ck( void )
{
	Uint8	no ;

	if( conte_next != 0 ) {
		no = scene_list[scene_no] ;
		if( no != SCENE_NONE ) conte_next = no ;
	}
}

/* the files of scene list n's scene: the fighters' where they are not loaded, and the stage's */
void scene_files_load( Uint8 n )
{
	Sint8	slot, chr, costume, ret, other ;
	Uint8	req, no ;
	CONTE_LOAD	*p ;

	if( fight_step == FS_START ) no = stage_cnt ;
	else no = stage_cnt + 1 ;
	req = 0 ;
	p = conte_load_tbl[n] ;
	slot = partner_slot( 0 ) ;
	chr = scene_chr_get( p->chr0, no ) ;
	costume = scene_costume_get( chr, p->costume0, no ) ;
	ret = scene_slot_get( 0, chr, costume, slot, 1 ) ;
	if( ret == -1 ) {
		load_chr_req( slot, 1, 0, chr, costume ) ;
		ret = slot ;
		team_chr[0][ret >> 1] = chr ;
		team_costume[0][ret >> 1] = costume ;
		req = 1 ;
	}
	else if( ret != slot ) pl_info[0].slot = slot ;
	slot = partner_slot( 1 ) ;
	chr = scene_chr_get( p->chr1, no ) ;
	costume = scene_costume_get( chr, p->costume1, no ) ;
	ret = scene_slot_get( 1, chr, costume, slot, 1 ) ;
	if( ret == -1 ) {
		load_chr_req( slot, 1, 1, chr, costume ) ;
		ret = slot ;
		team_chr[1][ret >> 1] = chr ;
		team_costume[1][ret >> 1] = costume ;
		req = 1 ;
	}
	else if( ret != slot ) pl_info[1].slot = slot ;
	other = stg_bank ^ 1 ;
	if( stg_no[other] == p->stg && load.now_no[LOAD_STG][other] == p->stg ) ;
	else if( stg_no[stg_bank] == p->stg && load.now_no[LOAD_STG][stg_bank] == p->stg ) {
		stg_bank ^= 1 ;
		if( load.now_no[LOAD_STG][stg_bank] == LOAD_NONE ) {
			stg_no[stg_bank] = p->stg ;
			load_stg_req( stg_bank, stg_no[stg_bank] ) ;
			req = 1 ;
		}
	}
	else {
		stg_no[other] = p->stg ;
		load_stg_req( other, stg_no[other] ) ;
		req = 1 ;
	}
	if( req ) {
		load_start( 0 ) ;
		load_wait() ;
	}
}

/* those of the scene before match no, or after it */
static void story_scene_load( Uint8 after, Uint8 no )
{
	Sint8	slot, chr, costume, ret, other ;
	Uint8	req, n ;
	CONTE_LOAD	*p ;

	req = 0 ;
	if( after == 0 ) n = story_scene[no].before ;
	else n = story_scene[no].after ;
	p = conte_load_tbl[scene_list[n]] ;
	slot = partner_slot( 0 ) ;
	chr = scene_chr_get( p->chr0, no ) ;
	costume = scene_costume_get( chr, p->costume0, no ) ;
	ret = scene_slot_get( 0, chr, costume, slot, 1 ) ;
	if( ret == -1 ) {
		load_chr_req( slot, 1, 0, chr, costume ) ;
		ret = slot ;
		req = 1 ;
	}
	else if( ret != slot ) pl_info[0].slot = slot ;
	team_chr[0][ret >> 1] = chr ;
	team_costume[0][ret >> 1] = costume ;
	slot = partner_slot( 1 ) ;
	chr = scene_chr_get( p->chr1, no ) ;
	costume = scene_costume_get( chr, p->costume1, no ) ;
	ret = scene_slot_get( 1, chr, costume, slot, 1 ) ;
	if( ret == -1 ) {
		load_chr_req( slot, 1, 1, chr, costume ) ;
		ret = slot ;
		req = 1 ;
	}
	else if( ret != slot ) pl_info[1].slot = slot ;
	team_chr[1][ret >> 1] = chr ;
	team_costume[1][ret >> 1] = costume ;
	other = stg_bank ^ 1 ;
	if( stg_no[other] == p->stg && load.now_no[LOAD_STG][other] == p->stg ) ;
	else if( stg_no[stg_bank] == p->stg && load.now_no[LOAD_STG][stg_bank] == p->stg ) {
		stg_bank ^= 1 ;
		if( load.now_no[LOAD_STG][stg_bank] == LOAD_NONE ) {
			stg_no[stg_bank] = p->stg ;
			load_stg_req( stg_bank, stg_no[stg_bank] ) ;
			req = 1 ;
		}
	}
	else {
		stg_no[other] = p->stg ;
		load_stg_req( other, stg_no[other] ) ;
		req = 1 ;
	}
	if( req ) {
		task_sleep( 1 ) ;
		load_start( 0 ) ;
		load_wait() ;
	}
	load_retry() ;
}

/* those of the scene before this match, with nothing shown meanwhile */
static void scene_before_load( void )
{
	Sint8	slot, chr, costume, ret, other ;
	Uint8	no, req ;
	CONTE_LOAD	*p ;

	req = 0 ;
	no = story_scene[stage_cnt].before ;
	p = conte_load_tbl[scene_list[no]] ;
	slot = partner_slot( 0 ) ;
	chr = scene_chr_get( p->chr0, stage_cnt ) ;
	costume = scene_costume_get( chr, p->costume0, stage_cnt ) ;
	ret = scene_slot_get( 0, chr, costume, slot, 1 ) ;
	if( ret == -1 ) {
		load_chr_req( slot, 1, 0, chr, costume ) ;
		req = 1 ;
	}
	else if( ret != slot ) {
		pl_info[0].slot = slot ;
		slot = partner_slot( 0 ) ;
	}
	team_chr[0][slot >> 1] = chr ;
	team_costume[0][slot >> 1] = costume ;
	chr = scene_chr_get( p->chr1, stage_cnt ) ;
	costume = scene_costume_get( chr, p->costume1, stage_cnt ) ;
	slot = partner_slot( 1 ) ;
	ret = scene_slot_get( 1, chr, costume, slot, 1 ) ;
	if( ret == -1 ) {
		load_chr_req( slot, 1, 1, chr, costume ) ;
		req = 1 ;
	}
	else if( ret != slot ) {
		pl_info[1].slot = slot ;
		slot = partner_slot( 1 ) ;
	}
	team_chr[1][slot >> 1] = chr ;
	team_costume[1][slot >> 1] = costume ;
	other = stg_bank ^ 1 ;
	if( stg_no[other] == p->stg && load.now_no[LOAD_STG][other] == p->stg ) ;
	else if( stg_no[stg_bank] == p->stg && load.now_no[LOAD_STG][stg_bank] == p->stg ) {
		stg_bank ^= 1 ;
		if( load.now_no[LOAD_STG][stg_bank] == LOAD_NONE ) {
			stg_no[stg_bank] = p->stg ;
			load_stg_req( stg_bank, stg_no[stg_bank] ) ;
			req = 1 ;
		}
	}
	else {
		stg_no[other] = p->stg ;
		load_stg_req( other, stg_no[other] ) ;
		req = 1 ;
	}
	if( req ) {
		disp_off() ;
		task_sleep( 1 ) ;
		load_start( 0 ) ;
		load_wait() ;
	}
	load_retry() ;
}

/* the match's own files again, after a scene that had others */
static void match_reload( void )
{
	Uint8	req, no, chr, costume, pl, chr2, costume2, pl2 ;
	Sint8	slot, slot2, stg, stg2, s, s2 ;

	req = 0 ;
	no = stage_cnt ;
	if( game_mode == MODE_SURVIVAL ) no = stage_cnt % SURV_MAX ;
	chr = main_chr ;
	costume = main_costume ;
	pl = ( pl_info[0].entry == 1 ) ? 0 : 1 ;
	slot = pl ;
	slot = scene_slot_get( pl, chr, costume, slot, 0 ) ;
	if( slot == -1 ) {
		slot = pl ;
		load_chr_req( slot, 0, pl, chr, costume ) ;
		req = 1 ;
		team_chr[pl][0] = chr ;
		team_costume[pl][0] = costume ;
	}
	pl2 = ( pl_info[0].entry == 0 ) ? 0 : 1 ;
	chr2 = opp_chr[no] ;
	costume2 = opp_costume( chr2, no ) ;
	slot2 = pl2 ;
	slot2 = scene_slot_get( pl2, chr2, costume2, slot2, 0 ) ;
	if( slot2 == -1 ) {
		slot2 = pl2 ;
		load_chr_req( slot2, 0, pl2, chr2, costume2 ) ;
		req = 1 ;
		team_chr[pl2][0] = chr2 ;
		team_costume[pl2][0] = costume2 ;
	}
	stg = stage_order[no] ;
	stg2 = stg_pair[stg] ;
	if( stg2 < 0 ) {
		s = stg_slot_get( stg ) ;
		if( s == -1 ) {
			s = stg_bank ;
			load_stg_req( s, stg ) ;
			req = 1 ;
			stg_no[s] = stg ;
		}
	}
	else {
		s = stg_slot_get( stg ) ;
		s2 = stg_slot_get( stg2 ) ;
		if( s == -1 ) {
			if( s2 == -1 ) {
				s = stg_bank ;
				load_stg_req( s, stg ) ;
				load_stg_req( s ^ 1, stg2 ) ;
				req = 1 ;
				stg_no[s] = stg ;
				stg_no[s ^ 1] = stg2 ;
			}
			else {
				s = s2 ^ 1 ;
				load_stg_req( s, stg ) ;
				req = 1 ;
				stg_no[s] = stg ;
			}
		}
		else if( s2 == -1 ) {
			s2 = s ^ 1 ;
			load_stg_req( s2, stg2 ) ;
			req = 1 ;
			stg_no[s2] = stg2 ;
		}
	}
	if( req ) {
		fight_pause() ;
		load_start( 0 ) ;
		load_wait() ;
		fight_restart() ;
	}
	while( load.run == 1 ) {
		task_sleep( 1 ) ;
		entry_count() ;
	}
	pl_info[pl].slot = slot ;
	pl_info[pl].chr = chr ;
	pl_info[pl].costume = costume ;
	pl_info[pl2].slot = slot2 ;
	pl_info[pl2].chr = chr2 ;
	pl_info[pl2].costume = costume2 ;
	stg_bank = s ;
	pl_new = 3 ;
	stg_reload = 1 ;
	load_retry() ;
}

/* the same, but waited for only where the match can not begin without them */
void match_reload2( void )
{
	Uint8	req, wait, chr, costume, pl, chr2, costume2, pl2 ;
	Sint8	slot, slot2, stg, stg2, s, s2 ;

	req = 0 ;
	wait = 0 ;
	chr = main_chr ;
	costume = main_costume ;
	pl = ( pl_info[0].entry == 1 ) ? 0 : 1 ;
	slot = pl ;
	slot = scene_slot_get( pl, chr, costume, slot, 0 ) ;
	if( slot == -1 ) {
		slot = pl ;
		load_chr_req( slot, 0, pl, chr, costume ) ;
		req = 1 ;
		wait = 1 ;
		team_chr[pl][0] = chr ;
		team_costume[pl][0] = costume ;
	}
	pl2 = ( pl_info[0].entry == 0 ) ? 0 : 1 ;
	chr2 = opp_chr[stage_cnt] ;
	costume2 = opp_costume( chr2, stage_cnt ) ;
	slot2 = pl2 ;
	slot2 = scene_slot_get( pl2, chr2, costume2, slot2, 0 ) ;
	if( slot2 == -1 ) {
		slot2 = pl2 ;
		load_chr_req( slot2, 0, pl2, chr2, costume2 ) ;
		req = 1 ;
		wait = 1 ;
		team_chr[pl2][0] = chr2 ;
		team_costume[pl2][0] = costume2 ;
	}
	stg = stage_order[stage_cnt] ;
	stg2 = stg_pair[stg] ;
	if( stg2 < 0 ) {
		s = stg_slot_get( stg ) ;
		if( s == -1 ) {
			s = stg_bank ;
			load_stg_req( s, stg ) ;
			req = 1 ;
			wait = 1 ;
			stg_no[s] = stg ;
		}
	}
	else {
		s = stg_slot_get( stg ) ;
		s2 = stg_slot_get( stg2 ) ;
		if( s == -1 ) {
			if( s2 == -1 ) {
				s = stg_bank ;
				load_stg_req( s, stg ) ;
				load_stg_req( s ^ 1, stg2 ) ;
				req = 1 ;
				wait = 1 ;
				stg_no[s] = stg ;
				stg_no[s ^ 1] = stg2 ;
			}
			else {
				s = s2 ^ 1 ;
				load_stg_req( s, stg ) ;
				req = 1 ;
				wait = 1 ;
				stg_no[s] = stg ;
			}
		}
		else if( s2 == -1 ) {
			s2 = s ^ 1 ;
			load_stg_req( s2, stg2 ) ;
			req = 1 ;
			stg_no[s2] = stg2 ;
		}
	}
	if( req ) {
		load_start( 0 ) ;
		if( wait != 0 ) load_wait() ;
	}
	if( wait ) {
		while( load.run == 1 ) {
			task_sleep( 1 ) ;
			entry_count() ;
		}
	}
	pl_info[pl].slot = slot ;
	pl_info[pl].chr = chr ;
	pl_info[pl].costume = costume ;
	pl_info[pl2].slot = slot2 ;
	pl_info[pl2].chr = chr2 ;
	pl_info[pl2].costume = costume2 ;
	stg_disp.on = 1 ;
	load_retry() ;
}

/* the files of the scene that plays next are asked for, and not waited for */
static void scene_load( void )
{
	Sint8	slot, chr, costume, ret, s ;
	Uint8	no, req ;
	CONTE_LOAD	*p ;

	no = scene_list[scene_no] ;
	req = 0 ;
	p = conte_load_tbl[no] ;
	slot = pl_info[0].slot ;
	chr = scene_chr_get( p->chr0, stage_cnt ) ;
	costume = scene_costume_get( chr, p->costume0, stage_cnt ) ;
	ret = scene_slot_get( 0, chr, costume, slot, 1 ) ;
	if( ret == -1 ) {
		slot = partner_slot( 0 ) ;
		load_chr_req( slot, 1, 0, chr, costume ) ;
		req = 1 ;
		team_chr[0][slot >> 1] = chr ;
		team_costume[0][slot >> 1] = costume ;
	}
	slot = pl_info[1].slot ;
	chr = scene_chr_get( p->chr1, stage_cnt ) ;
	costume = scene_costume_get( chr, p->costume1, stage_cnt ) ;
	ret = scene_slot_get( 1, chr, costume, slot, 1 ) ;
	if( ret == -1 ) {
		slot = partner_slot( 1 ) ;
		load_chr_req( slot, 1, 1, chr, costume ) ;
		req = 1 ;
		team_chr[1][slot >> 1] = chr ;
		team_costume[1][slot >> 1] = costume ;
	}
	s = stg_slot_get( p->stg ) ;
	if( s == -1 ) {
		s = stg_bank ^ 1 ;
		load_stg_req( s, p->stg ) ;
		req = 1 ;
		stg_no[s] = p->stg ;
	}
	if( req ) load_start( 0 ) ;
}

/* those of match no: both fighters' and the stage's */
static void match_req( Uint8 no )
{
	Uint8	req, chr, costume, pl ;
	Sint8	slot, ret, stg, stg2, s, s2 ;

	req = 0 ;
	chr = main_chr ;
	costume = main_costume ;
	pl = ( pl_info[0].entry == 1 ) ? 0 : 1 ;
	slot = pl ;
	ret = scene_slot_get( pl, chr, costume, slot, 0 ) ;
	if( ret == -1 ) {
		slot = partner_slot( pl ) ;
		load_chr_req( slot, 0, pl, chr, costume ) ;
		req = 1 ;
		team_chr[pl][slot >> 1] = chr ;
		team_costume[pl][slot >> 1] = costume ;
	}
	pl = ( pl_info[0].entry == 0 ) ? 0 : 1 ;
	chr = opp_chr[no] ;
	costume = opp_costume( chr, no ) ;
	slot = pl ;
	ret = scene_slot_get( pl, chr, costume, slot, 0 ) ;
	if( ret == -1 ) {
		slot = partner_slot( pl ) ;
		load_chr_req( slot, 0, pl, chr, costume ) ;
		req = 1 ;
		team_chr[pl][slot >> 1] = chr ;
		team_costume[pl][slot >> 1] = costume ;
	}
	stg = stage_order[no] ;
	stg2 = stg_pair[stg] ;
	s = stg_slot_get( stg ) ;
	if( s == -1 ) {
		s2 = stg_bank ^ 1 ;
		load_stg_req( s2, stg ) ;
		req = 1 ;
		stg_no[s2] = stg ;
	}
	else if( stg2 >= 0 && stg_bank == s ) {
		s2 = stg_slot_get( stg2 ) ;
			if( s2 == -1 ) {
			s2 = s ^ 1 ;
			load_stg_req( s2, stg2 ) ;
			req = 1 ;
			stg_no[s2] = stg2 ;
		}
	}
	if( req ) load_start( 0 ) ;
}

/* those of match no's scene list n, unless the match's stage goes with another */
static void scene_req( Uint8 n, Uint8 no )
{
	Sint8	slot, chr, costume, ret ;
	Uint8	req ;
	CONTE_LOAD	*p ;

	n = scene_list[n] ;
	req = 0 ;
	p = conte_load_tbl[n] ;
	slot = pl_info[0].slot ;
	chr = scene_chr_get( p->chr0, no ) ;
	costume = scene_costume_get( chr, p->costume0, no ) ;
	ret = scene_slot_get( 0, chr, costume, slot, 1 ) ;
	if( ret == -1 ) {
		slot = partner_slot( 0 ) ;
		load_chr_req( slot, 1, 0, chr, costume ) ;
		team_chr[0][slot >> 1] = chr ;
		team_costume[0][slot >> 1] = costume ;
		req = 1 ;
	}
	slot = pl_info[1].slot ;
	chr = scene_chr_get( p->chr1, no ) ;
	costume = scene_costume_get( chr, p->costume1, no ) ;
	ret = scene_slot_get( 1, chr, costume, slot, 1 ) ;
	if( ret == -1 ) {
		slot = partner_slot( 1 ) ;
		load_chr_req( slot, 1, 1, chr, costume ) ;
		team_chr[1][slot >> 1] = chr ;
		team_costume[1][slot >> 1] = costume ;
		req = 1 ;
	}
	if( stg_pair[stage_order[stage_cnt]] == STG_PAIR_NONE ) {
		if( ( stg_no[0] == p->stg && load.now_no[LOAD_STG][0] == p->stg )
			|| ( stg_no[1] == p->stg && load.now_no[LOAD_STG][1] == p->stg ) ) ;
		else {
			stg_no[stg_bank ^ 1] = p->stg ;
			load_stg_req( stg_bank ^ 1, stg_no[stg_bank ^ 1] ) ;
			req = 1 ;
		}
	}
	if( req ) load_start( 0 ) ;
}

/* the same, whatever the stage */
static void scene_req2( Uint8 n, Uint8 no )
{
	Sint8	slot, chr, costume, ret ;
	Uint8	req ;
	CONTE_LOAD	*p ;

	n = scene_list[n] ;
	req = 0 ;
	p = conte_load_tbl[n] ;
	slot = pl_info[0].slot ;
	chr = scene_chr_get( p->chr0, no ) ;
	costume = scene_costume_get( chr, p->costume0, no ) ;
	ret = scene_slot_get( 0, chr, costume, slot, 1 ) ;
	if( ret == -1 ) {
		slot = partner_slot( 0 ) ;
		load_chr_req( slot, 1, 0, chr, costume ) ;
		team_chr[0][slot >> 1] = chr ;
		team_costume[0][slot >> 1] = costume ;
		req = 1 ;
	}
	slot = pl_info[1].slot ;
	chr = scene_chr_get( p->chr1, no ) ;
	costume = scene_costume_get( chr, p->costume1, no ) ;
	ret = scene_slot_get( 1, chr, costume, slot, 1 ) ;
	if( ret == -1 ) {
		slot = partner_slot( 1 ) ;
		load_chr_req( slot, 1, 1, chr, costume ) ;
		team_chr[1][slot >> 1] = chr ;
		team_costume[1][slot >> 1] = costume ;
		req = 1 ;
	}
	if( ( stg_no[0] == p->stg && load.now_no[LOAD_STG][0] == p->stg )
		|| ( stg_no[1] == p->stg && load.now_no[LOAD_STG][1] == p->stg ) ) ;
	else {
		stg_no[stg_bank ^ 1] = p->stg ;
		load_stg_req( stg_bank ^ 1, stg_no[stg_bank ^ 1] ) ;
		req = 1 ;
	}
	if( req ) load_start( 0 ) ;
}

/* some scenes have another form, by where the fight ended, how well it went or by chance */
static void scene_change( Uint8 no )
{
	if( story_scene[no].after == LIST_KASUMI5_WON ) {
		if( stg_pair[stg_no[stg_bank]] == STG_PAIR_2ND ) story_scene[no].after = LIST_KASUMI5_WON2 ;
	}
	else if( story_scene[no].after == LIST_AYANE5_WON ) {
		if( stg_pair[stg_no[stg_bank]] == STG_PAIR_2ND ) {
			story_scene[no].after = LIST_AYANE5_WON2 ;
			if( end_dist >= 5.0F ) story_scene[no].after = LIST_AYANE5_FAR2 ;
		}
		else if( end_dist >= 5.0F ) story_scene[no].after = LIST_AYANE5_FAR ;
	}
	else if( story_scene[no].after == LIST_HAYABUSA3_WON ) {
		if( stg_pair[stg_no[stg_bank]] == STG_PAIR_2ND ) story_scene[no].after = LIST_HAYABUSA3_WON2 ;
	}
	else if( story_scene[no].after == LIST_BASS2_WON ) {
		if( main_costume == 1 ) story_scene[no].after = LIST_BASS2_WON2 ;
	}
	else if( story_scene[no + 1].before == LIST_HAYABUSA7 ) {
		if( nlRand() & 1 ) story_scene[no + 1].before = LIST_HAYABUSA7_B ;
	}
}

/* the opponent and stage of match no are asked for, while this one goes on */
static void opp_req( Uint8 no )
{
	Uint8	req, chr, costume, pl ;
	Sint8	slot, ret, stg, stg2, s, s2 ;

	req = 0 ;
	pl = ( pl_info[0].entry == 0 ) ? 0 : 1 ;
	chr = opp_chr[no] ;
	costume = opp_costume( chr, no ) ;
	slot = partner_slot( pl ) ;
	ret = scene_slot_get( pl, chr, costume, slot, 0 ) ;
	if( ret == -1 ) {
		slot = partner_slot( pl ) ;
		load_chr_req( slot, 0, pl, chr, costume ) ;
		req = 1 ;
		team_chr[pl][slot >> 1] = chr ;
		team_costume[pl][slot >> 1] = costume ;
	}
	if( stg_pair[stg_no[stg_bank]] == STG_PAIR_NONE ) {
		stg = stage_order[no] ;
		stg2 = stg_pair[stg] ;
		s = stg_slot_get( stg ) ;
		if( s == -1 ) {
			s2 = stg_bank ^ 1 ;
			load_stg_req( s2, stg ) ;
			req = 1 ;
			stg_no[s2] = stg ;
		}
		else if( stg2 >= 0 && stg_bank == s ) {
			s2 = stg_slot_get( stg2 ) ;
			if( s2 == -1 ) {
				s2 = s ^ 1 ;
				load_stg_req( s2, stg2 ) ;
				req = 1 ;
				stg_no[s2] = stg2 ;
			}
		}
	}
	if( req ) load_start( 0 ) ;
}

/* the slot that has a fighter's files, loaded or being so, looked for from slot on; -1 for none */
Sint32 scene_slot_get( Uint8 pl, Uint8 chr, Uint8 costume, Uint8 slot, Uint8 scene )
{
	Sint32	ret ;
	Uint8	n ;

	ret = slot ;
	n = slot >> 1 ;
	if( team_chr[pl][n] == chr && load.no[pl][n] == chr && team_costume[pl][n] == costume && load.costume[pl][n] == costume
		&& load.now_no[pl][n] == chr && load.now_costume[pl][n] == costume && load.now_scene[pl][n] == scene ) ;
	else {
		if( team_chr[pl][n ^ 1] == chr && load.no[pl][n ^ 1] == chr && team_costume[pl][n ^ 1] == costume && load.costume[pl][n ^ 1] == costume
			&& load.now_no[pl][n ^ 1] == chr && load.now_costume[pl][n ^ 1] == costume && load.now_scene[pl][n ^ 1] == scene ) ret = pl + ( ( n ^ 1 ) << 1 ) ;
		else ret = -1 ;
	}
	scene_chr[pl].slot = ret ;
	scene_chr[pl].chr = chr ;
	scene_chr[pl].costume = costume ;
	scene_chr[pl].scene = scene ;
	return ret ;
}

/* the slot that has a stage, -1 for none */
Sint32 stg_slot_get( Uint8 stg )
{
	Sint8	s ;

	s = stg_bank ^ 1 ;
	if( stg_no[stg_bank] == stg && load.now_no[LOAD_STG][stg_bank] == stg ) s = stg_bank ;
	else if( stg_no[s] == stg && load.now_no[LOAD_STG][s] == stg ) ;
	else s = -1 ;
	return s ;
}

/* the character a scene's list means: CNC_PL the player's own, CNC_OPP the opponent of match no */
Sint32 scene_chr_get( Sint8 chr, Uint8 no )
{
	Sint32	ret ;

	ret = chr ;
	if( chr == CNC_PL ) ret = main_chr ;
	else if( chr == CNC_OPP ) ret = opp_chr[no] ;
	return ret ;
}

/* and the costume: CNC_COS_PL the player's own, CNC_COS_OPP the opponent's, CNC_COS_ANY that of the
   one of the two whose fighter it is, CNC_COS_OTHER the first, or the second where the player has
   the first */
Sint32 scene_costume_get( Sint8 chr, Sint8 costume, Uint8 no )
{
	Sint32	ret ;

	ret = costume ;
	if( costume == CNC_COS_PL ) ret = main_costume ;
	else if( costume == CNC_COS_OPP ) ret = opp_costume( chr, no ) ;
	else if( costume == CNC_COS_ANY ) {
		if( chr == main_chr ) ret = main_costume ;
		else ret = opp_costume( chr, no ) ;
	}
	else if( costume == CNC_COS_OTHER ) ret = main_costume ? 0 : 1 ;
	return ret ;
}

/* the music of the opponent's story: of the two, the fighter that is not the player's own */
Sint32 opp_bgm_get( void )
{
	Sint32	no ;

	no = chr_bgm[pl_info[0].chr] ;
	if( pl_info[0].chr == main_chr ) no = chr_bgm[pl_info[1].chr] ;
	return no ;
}

/* nothing is drawn: no fighters, no stage */
void disp_off( void )
{
	announce_no = ANNOUNCE_NONE ;
	pl_info[0].disp = 0 ;
	pl_info[1].disp = 0 ;
	stg_disp.on = 0 ;
	nlSetBackColor( 0, 0, 0 ) ;
}

/* what the story needs next is asked for: the scene before the match or after it, or the match */
static void story_next_load( void )
{
	Uint8	no, next, pl ;

	pl = ( pl_info[0].entry == 1 ) ? 0 : 1 ;
	no = stage_cnt ;
	next = no ;
	next ++ ;
	switch( fight_step ) {
		case FS_LOAD : {
			if( story_scene[no].before == LIST_NONE ) {
				match_reload() ;
				pl_info[0].disp = 1 ;
				pl_info[1].disp = 1 ;
				stg_disp.on = 1 ;
			}
			else scene_before_load() ;
			break ;
		}
		case FS_START : {
			if( story_scene[no].before == LIST_NONE ) {
				if( story_scene[no].after != LIST_NONE ) scene_req( story_scene[no].after, no ) ;
				else if( next < STORY_MAX ) {
					if( story_scene[next].before != LIST_NONE ) scene_req( story_scene[next].before, next ) ;
					else opp_req( next ) ;
				}
			}
			break ;
		}
		case FS_PLAY :
		case FS_END :
			break ;
		case FS_REPLAY :
			break ;
		case FS_RESULT : {
			if( story_scene[no].after != LIST_NONE ) scene_req2( story_scene[no].after, no ) ;
			else if( next < STORY_MAX ) {
				if( story_scene[next].before != LIST_NONE ) scene_req2( story_scene[next].before, next ) ;
				else opp_req( next ) ;
			}
			break ;
		}
		case FS_NONE :
			break ;
	}
}

/* the fighters are put at one of the stage's places */
void start_place_set( Sint32 no )
{
	START_PLACE	*p ;
	Float	dist ;
	Sint32	i, ang ;
	Uint8	stg ;

	stg = stg_no[stg_bank] ;
	if( stg >= STG_MOVIE ) stg = STG_EDITOR ;
	no = start_place_no[stg][no] ;
	p = &start_place[no] ;
	dist = p->dist * 0.5F ;
	for( i = 0 ; i < 2 ; i ++ ) {
		if( i == 0 ) ang = p->ang ;
		else ang = p->ang + 0x8000 ;
		pl_place( &pl_info[i], p->x, p->z, dist, ang ) ;
	}
}

/* a fighter is put a way off a point, looking at it along ang */
void pl_place( PL_INFO *p, Float x, Float z, Float dist, Sint32 ang )
{
	p->x = x - dist * fsca_cos( ang ) ;
	p->z = z + dist * fsca_sin( ang ) ;
	p->y = floor_y( p->x, p->z ) ;
	p->ang = ang & 0xFFFF ;
	p->dir = p->ang ;
}

/* the other fighter is put before this one */
void pl_place_opp( Sint32 pl )
{
	Sint32	opp ;

	opp = pl ^ 1 ;
	pl_place( &pl_info[opp], pl_info[pl].x, pl_info[pl].z, 2.0F, pl_info[opp].ang ) ;
}

/* the two change places where the story has the player on the other side */
static void start_place_turn( void )
{
	Uint8	pl, on ;
	Float	x, y, z ;
	Sint32	ang, move_ang, dir ;

	on = 0 ;
	pl = ( pl_info[0].entry == 1 ) ? 0 : 1 ;
	if( story_scene[stage_cnt].place >= PLACE_TURN ) {
		if( pl == 0 ) on = 1 ;
	}
	else if( pl == 1 ) on = 1 ;
	if( on ) {
		x = pl_info[0].x ;
		y = pl_info[0].y ;
		z = pl_info[0].z ;
		ang = pl_info[0].ang ;
		move_ang = pl_info[0].move_ang ;
		dir = pl_info[0].dir ;
		pl_info[0].x = pl_info[1].x ;
		pl_info[0].y = pl_info[1].y ;
		pl_info[0].z = pl_info[1].z ;
		pl_info[0].ang = pl_info[1].ang ;
		pl_info[0].move_ang = pl_info[1].move_ang ;
		pl_info[0].dir = pl_info[1].dir ;
		pl_info[1].x = x ;
		pl_info[1].y = y ;
		pl_info[1].z = z ;
		pl_info[1].ang = ang ;
		pl_info[1].move_ang = move_ang ;
		pl_info[1].dir = dir ;
	}
}

/* what the one who lost says before "continue", and how long it takes */
static void lose_voice( void )
{
	Uint8	pl ;

	pl = win_pl ^ 1 ;
	switch( pl_info[pl].chr ) {
		case ZACK : {
			snd_se( 0x1122 ) ;
			over_wait2 = 180 ;
			break ;
		}
		case TINA : {
			snd_se( 0x1511 ) ;
			over_wait2 = 180 ;
			break ;
		}
		case JANNLEE : {
			snd_se( 0x141A ) ;
			over_wait2 = 240 ;
			break ;
		}
		case EIN : {
			snd_se( 0x1B19 ) ;
			over_wait2 = 180 ;
			break ;
		}
		case HAYABUSA : {
			snd_se( 0x1322 ) ;
			over_wait2 = 180 ;
			break ;
		}
		case KASUMI : {
			snd_se( 0x1014 ) ;
			over_wait2 = 240 ;
			break ;
		}
		case GENFU : {
			if( ( nlRand() & 1 ) == 0 ) {
				snd_se( 0x171E ) ;
				over_wait2 = 360 ;
			}
			else {
				snd_se( 0x171F ) ;
				over_wait2 = 180 ;
			}
			break ;
		}
		case HELENA : {
			snd_se( 0x1C1B ) ;
			over_wait2 = 180 ;
			break ;
		}
		case LEON : {
			if( ( nlRand() & 1 ) == 0 ) {
				snd_se( 0x1621 ) ;
				over_wait2 = 180 ;
			}
			else {
				snd_se( 0x1622 ) ;
				over_wait2 = 240 ;
			}
			break ;
		}
		case BASS : {
			if( pl_info[pl ^ 1].chr == TINA ) {
				snd_se( 0x1925 ) ;
				over_wait2 = 300 ;
			}
			else {
				snd_se( 0x1924 ) ;
				over_wait2 = 240 ;
			}
			break ;
		}
		case LEIFANG : {
			if( pl_info[pl ^ 1].chr == JANNLEE ) {
				snd_se( 0x121F ) ;
				over_wait2 = 240 ;
			}
			else {
				snd_se( 0x1218 ) ;
				over_wait2 = 180 ;
			}
			break ;
		}
		case AYANE : {
			snd_se( 0x1A16 ) ;
			over_wait2 = 120 ;
			break ;
		}
		case BANKOTSUBOU : {
			snd_se( 0x1D24 ) ;
			over_wait2 = 450 ;
			break ;
		}
	}
}

/* the fighters are shown again */
void disp_on( void )
{
	win_pose = 0 ;
	pl_info[0].disp = 1 ;
	pl_info[1].disp = 1 ;
}

/* the step of a match just won at whose end the screen fades (fade_step): the pose, the replay or
   the result, or FADE_NONE, as the game ends there (a time attack's or tag battle's last match,
   or the player lost) */
static Uint8 match_next_get( Uint8 skip, Uint8 pl )
{
	Uint8	next, on ;

	if( ( game_mode == MODE_TIME && play_stat == PLAY_ONE && stage_cnt + 1 >= TIME_MAX )
		|| ( game_mode == MODE_TAG && play_stat == PLAY_ONE && stage_cnt + 1 >= TAG_MAX ) ) next = FADE_NONE ;
	else if( play_stat == PLAY_ONE && pl_info[pl].entry == 0 ) {
		if( game_mode == MODE_SURVIVAL ) next = FS_END ;
		else next = FADE_NONE ;
	}
	else {
		next = FS_RESULT ;
		on = 1 ;
		if( play_stat == PLAY_ONE && game_mode == MODE_STORY ) {
			if( story_scene[stage_cnt].result == 0 ) on = 0 ;
		}
		else if( game_mode == MODE_SURVIVAL && play_stat == PLAY_ONE ) on = 0 ;
		if( on == 0 ) {
			if( win_pl == WIN_DRAW || ( time_left == 0 && time_frac == 0 ) || game_mode == MODE_TAG
				|| game_mode == MODE_SURVIVAL || skip == 1 || finish_blur == 1
				|| ( game_mode == MODE_STORY && play_stat == PLAY_ONE && main_chr == KASUMI && stage_cnt + 1 >= STORY_MAX ) ) next = FS_END ;
			else next = FS_REPLAY ;
		}
	}
	return next ;
}

/* the screen fades, where the fight is at fade_step. step isn't used */
static void match_fade( Uint8 step )
{
	Sint32	cnt ;

	cnt = 30 ;
	if( fight_stat == fade_step ) {
		if( game_mode != MODE_SURVIVAL ) {
			if( game_mode == MODE_STORY && play_stat == PLAY_ONE && main_chr == KASUMI && stage_cnt + 1 >= STORY_MAX
				&& fight_stat == FS_END ) {
				screen_req = SCREEN_TO_WHITE ;
				fade_time_req = 35 ;
				cnt = 35 ;
			}
			else screen_req = SCREEN_TO_BLACK ;
		}
		else {
			screen_req = SCREEN_TO_WHITE ;
			if( game_mode == MODE_SURVIVAL ) cnt = 50 ;
		}
		announce_no = ANNOUNCE_NONE ;
		do {
			task_sleep( 1 ) ;
			entry_count() ;
			cnt -- ;
		} while( cnt > 0 ) ;
		fade_step = FADE_NONE ;
	}
}

/* nothing uses it */
void fight_dummy( void )
{
}
