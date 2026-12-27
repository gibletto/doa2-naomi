/* The test menus of a development board: dev_task runs in place of the game when the
   board has Tecmo's name, and shows the settings, the sounds, the rankings and the bookkeeping.
   And the names that open the modes when they are entered in a ranking. */
#include "devmenu.h"
#include "font.h"
#include "types.h"
#include "nlspr.h"
#include "sega.h"
#include "system.h"
#include "task.h"
#include "key.h"
#include "chr_id.h"
#include "chr_load.h"
#include "file_id.h"
#include "file.h"
#include "sound.h"
#include "sprite.h"
#include "gamenow.h"
#include "game.h"

#define DEV_OK			8		/* game_state */

#define REPEAT_TIME		12		/* the frames a key is held to count again */
#define COUNT_MAX		9999	/* the most the counts show */

/* the screens */
enum {
	SCR_MAIN, SCR_GAME, SCR_SOUND, SCR_RANK, SCR_BOOK, SCR_MODE, SCR_EXIT
};

/* the text's colours */
#define COL_ON			2
#define COL_TEXT		4
#define COL_OFF			9

#define TIME_NUM		13		/* the rows shown of LEN_MAX + 1 */
#define TIME_PAGE		9		/* the last row that can be at the top */

#define CHR_NUM			12		/* the fighters counted */
#define PAIR_NUM		66		/* the tag teams, */
#define PAIR_PAGE		11		/* and those on a screen */

/* the columns of the tables of the fighters used, and of the teams' records */
enum {
	USE_NUM, USE_NO
};
enum {
	TEAM_WIN, TEAM_NUM, TEAM_RATE, TEAM_NO
};

#define SND_MAX			80
#define VOL_MAX			50		/* a volume is from -50 to 50 */

/* the sounds' kinds */
#define SND_KIND_BGM	0
#define SND_KIND_VOICE	3
#define SND_KIND_TALK	4
#define SND_KIND_SE		5
#define SND_KIND_EXT	6
#define SND_KIND_NONE	0xFF

#define KEY_OK()		( ( key[0].trg & KEY_B1 ) || ( sys_key.trg & SYS_TEST ) )

/* the menus' items */
enum {
	GAME_MENU_STORY, GAME_MENU_TIME, GAME_MENU_TAG, GAME_MENU_SURV, GAME_MENU_VERSUS, GAME_MENU_NATION, GAME_MENU_EXIT,
	GAME_MENU_MAX
};
enum {
	SND_MENU_TEST, SND_MENU_SUB, SND_MENU_SPEAKER, SND_MENU_BGM, SND_MENU_VOICE, SND_MENU_SYS, SND_MENU_SE, SND_MENU_FACTORY, SND_MENU_EXIT,
	SND_MENU_MAX
};
enum {
	RANK_MENU_TIME, RANK_MENU_SURV, RANK_MENU_CHR, RANK_MENU_VERSUS, RANK_MENU_CLEAR, RANK_MENU_EXIT,
	RANK_MENU_MAX
};
enum {
	BOOK_MENU_COUNT, BOOK_MENU_TIME, BOOK_MENU_CPU, BOOK_MENU_VS, BOOK_MENU_STAGE, BOOK_MENU_CLEAR, BOOK_MENU_EXIT,
	BOOK_MENU_MAX
};
enum {
	MODE_MENU_TAG, MODE_MENU_SURV, MODE_MENU_FACTORY, MODE_MENU_EXIT,
	MODE_MENU_MAX
};
/* the menu item_put puts an item of */
enum {
	ITEM_MAIN, ITEM_GAME, ITEM_SOUND, ITEM_RANK, ITEM_BOOK, ITEM_MODE, ITEM_SET = 7
};

/* a menu or a number picked with the lever */
typedef struct MENU {
	Uint8	side;			/* 0: left and right, not up and down */
	Uint8	no;				/* 1 */
	Uint8	num;			/* 2 */
	Uint8	rep;			/* 3: frames the lever is held */
} MENU;

#define MENU_SET( m, s, n, max ) \
	( m ).side = ( s ) ; \
	( m ).no = ( n ) ; \
	( m ).num = ( max ) ; \
	( m ).rep = 0 ;

/* which screen is shown */
typedef struct DEV_WORK {
	Uint8	scr;			/* 0: SCR_ */
	Uint8	no;				/* 1: the item of the main menu */
	Uint8	rep;			/* 2 */
} DEV_WORK;

/* a sound to try */
typedef struct SND_ITEM {
	char	name[20];		/* 00 */
	Uint8	kind;			/* 14: SND_KIND_ */
	Uint8	no;				/* 15: which music, voices or bank, */
	Uint8	num;			/* 16: and how many are in it */
} SND_ITEM;

/* a fighter's record against another */
typedef struct WIN_RATE {
	Uint8	chr;			/* 00: chr_place */
	Uint32	rate;			/* 04: in hundredths */
	Uint32	num;			/* 08: the fights, */
	Uint32	win;			/* 0C: won, */
	Uint32	lose;			/* 10: and lost */
} WIN_RATE;

/* and against all of them */
typedef struct CHR_RATE {
	Uint8	chr;			/* 00 */
	Uint32	rate;			/* 04 */
	Uint32	num;			/* 08 */
	Uint32	win;			/* 0C */
	Uint32	lose;			/* 10 */
	WIN_RATE vs[REC_CHR_MAX];		/* 14 */
} CHR_RATE;

/* menu_msg's texts */
enum {
	MSG_GAME_OPTION, MSG_SOUND_OPTION, MSG_RANKING, MSG_BOOKKEEPING, MSG_PLAYMODE_OPTION,
	MSG_EXIT, MSG_CPU_DIFFICULTY, MSG_CPU_LIFE_GAUGE, MSG_VS_LIFE_GAUGE, MSG_SET_TIME,
	MSG_CPU_MATCH_POINT, MSG_VS_MATCH_POINT, MSG_CPU_MATCH_POINT2, MSG_VS_MATCH_POINT2,
	MSG_CPU_MATCH_POINT3, MSG_VS_MATCH_POINT3, MSG_SELECT_AT_CONTINUE, MSG_VS_STAGE_SELECTOR,
	MSG_VS_FINISH, MSG_TITLE_VOICE, MSG_NO_INTRUDE, MSG_NO_INTRUDE_TIME, MSG_NO_INTRUDE_TAG,
	MSG_NATION, MSG_STORY_OPEN, MSG_TIME_OPEN, MSG_TAG_OPEN, MSG_SURV_OPEN, MSG_FACTORY,
	MSG_RANK_CLEAR, MSG_BOOK_CLEAR, MSG_BAR, MSG_SPACE, MSG_ON, MSG_OFF, MSG_BEGINNER,
	MSG_NORMAL, MSG_HARD, MSG_VERY_HARD, MSG_SMALLEST, MSG_SMALL, MSG_LARGE, MSG_LARGEST,
	MSG_NO_LIMIT, MSG_JAPAN, MSG_USA, MSG_EXPORT, MSG_1, MSG_2, MSG_3, MSG_4, MSG_5,
	MSG_6, MSG_7, MSG_8, MSG_9, MSG_30, MSG_40, MSG_50, MSG_60, MSG_SOUND_TEST, MSG_SPACE2,
	MSG_SPEAKER, MSG_BGM_VOLUME, MSG_CHARCTER_VOICE_VOLUME, MSG_SYSTEM_VOICE_VOLUME,
	MSG_SE_VOLUME, MSG_STEREO, MSG_MONO, MSG_STORY, MSG_TIME, MSG_TAG, MSG_SURV, MSG_VERSUS,
	MSG_CHARACTER, MSG_ZACK, MSG_TINA, MSG_JANN_LEE, MSG_EIN, MSG_HAYABUSA, MSG_KASUMI,
	MSG_GEN_FU, MSG_HELENA, MSG_LEON, MSG_BASS, MSG_LEI_FANG, MSG_AYANE, MSG_TENGU,
	MSG_TOTAL, MSG_CPU, MSG_VS, MSG_RATE, MSG_AVERAGE, MSG_WIN, MSG_CONTINUE, MSG_TODAY,
	MSG_WEEK, MSG_COIN_INIT, MSG_NO, MSG_YES, MSG_ALL, MSG_GAME_COUNT, MSG_COIN_COUNT,
	MSG_TIME_COUNT, MSG_DIST_CPU, MSG_DIST_VS, MSG_DIST_STAGE, MSG_SINGLE, MSG_CREDIT,
	MSG_COIN, MSG_PAIR,	/* the tag teams, 66 of them */
	MSG_TITLE = 176, MSG_MAIN_MENU, MSG_STAGE, MSG_STORY_NOW_OPEN, MSG_TIME_NOW_OPEN,
	MSG_TAG_NOW_OPEN, MSG_SURV_NOW_OPEN, MSG_COSTUME_OPEN, MSG_TAG_CLOSE, MSG_SURV_CLOSE,
	MSG_VS_SET_TIME, MSG_LIFE,
	MSG_MAX
};
#define MSG_CHR		MSG_ZACK	/* the fighters, by chr_place */

/* the texts, by MSG_ */
static char menu_msg[MSG_MAX][28] = {
	"GAME OPTION\n",		/* 0 */
	"SOUND OPTION\n",
	"RANKING\n",
	"BOOKKEEPING\n",
	"PLAYMODE OPTION\n",
	"EXIT & SAVE\n",
	"CPU DIFFICULTY",
	"CPU LIFE GAUGE",
	"VS LIFE GAUGE",
	"SET TIME",
	"CPU MATCH POINT",		/* 10 */
	"VS MATCH POINT",
	"CPU MATCH POINT",
	"VS MATCH POINT",
	"CPU MATCH POINT",
	"VS MATCH POINT",
	"SELECT AT CONTINUE",
	"VS STAGE SELECTOR",
	"VS FINISH",
	"TITLE VOICE",
	"NO INTRUDE(TOURNAMENT)",		/* 20 */
	"NO INTRUDE(TIME ATTACK)",
	"NO INTRUDE(TAG)",
	"NATION",
	"STORY OPEN",
	"TIME OPEN",
	"TAG OPEN",
	"SURV OPEN",
	"FACTORY SETTING",
	"RANKING DATA CLEAR",
	"BOOKKEEPING DATA CLEAR",		/* 30 */
	"-",
	" ",
	"ON",
	"OFF",
	"BEGINNER",
	"NORMAL",
	"HARD",
	"VERY-HARD",
	"SMALLEST",
	"SMALL",		/* 40 */
	"LARGE",
	"LARGEST",
	"NO-LIMIT",
	"JAPAN",
	"USA",
	"EXPORT",
	"1",
	"2",
	"3",
	"4",		/* 50 */
	"5",
	"6",
	"7",
	"8",
	"9",
	"30",
	"40",
	"50",
	"60",
	"SOUND TEST",		/* 60 */
	" ",
	"SPEAKER",
	"BGM VOLUME",
	"CHARCTER VOICE VOLUME",
	"SYSTEM VOICE VOLUME",
	"SE VOLUME",
	"STEREO",
	"MONO",
	"STORY MODE",
	"TIME ATTACK MODE",		/* 70 */
	"TAG BATTLE MODE",
	"SURVIVAL MODE",
	"VERSUS MODE",
	"CHARACTER",
	"ZACK",
	"TINA",
	"JANN-LEE",
	"EIN",
	"HAYABUSA",
	"KASUMI",		/* 80 */
	"GEN-FU",
	"HELENA",
	"LEON",
	"BASS",
	"LEI-FANG",
	"AYANE",
	"TENGU",
	"TOTAL",
	"CPU",
	"VS",		/* 90 */
	"RATE",
	"AVERAGE",
	"WIN",
	"CONTINUE",
	"TODAY",
	"WEEK",
	"COIN INIT",
	"NO",
	"YES",
	"ALL",		/* 100 */
	"GAME COUNT",
	"COIN COUNT",
	"TIME COUNT",
	"DISTRIBUTION (CPU)",
	"DISTRIBUTION (VS)",
	"DISTRIBUTION (STAGE)",
	"SINGLE",
	"CREDIT",
	"COIN",
	"ZACK TINA",		/* 110 */
	"ZACK JANN-LEE",
	"ZACK EIN",
	"ZACK HAYABUSA",
	"ZACK KASUMI",
	"ZACK GEN-FU",
	"ZACK HELENA",
	"ZACK LEON",
	"ZACK BASS",
	"ZACK LEI-FANG",
	"ZACK AYANE",		/* 120 */
	"TINA JANN-LEE",
	"TINA EIN",
	"TINA HAYABUSA",
	"TINA KASUMI",
	"TINA GEN-FU",
	"TINA HELENA",
	"TINA LEON",
	"TINA BASS",
	"TINA LEI-FANG",
	"TINA AYANE",		/* 130 */
	"JANN-LEE EIN",
	"JANN-LEE HAYABUSA",
	"JANN-LEE KASUMI",
	"JANN-LEE GEN-FU",
	"JANN-LEE HELENA",
	"JANN-LEE LEON",
	"JANN-LEE BASS",
	"JANN-LEE LEI-FANG",
	"JANN-LEE AYANE",
	"EIN HAYABUSA",		/* 140 */
	"EIN KASUMI",
	"EIN GEN-FU",
	"EIN HELENA",
	"EIN LEON",
	"EIN BASS",
	"EIN LEI-FANG",
	"EIN AYANE",
	"HAYABUSA KASUMI",
	"HAYABUSA GEN-FU",
	"HAYABUSA HELENA",		/* 150 */
	"HAYABUSA LEON",
	"HAYABUSA BASS",
	"HAYABUSA LEI-FANG",
	"HAYABUSA AYANE",
	"KASUMI GEN-FU",
	"KASUMI HELENA",
	"KASUMI LEON",
	"KASUMI BASS",
	"KASUMI LEI-FANG",
	"KASUMI AYANE",		/* 160 */
	"GEN-FU HELENA",
	"GEN-FU LEON",
	"GEN-FU BASS",
	"GEN-FU LEI-FANG",
	"GEN-FU AYANE",
	"HELENA LEON",
	"HELENA BASS",
	"HELENA LEI-FANG",
	"HELENA AYANE",
	"LEON BASS",		/* 170 */
	"LEON LEI-FANG",
	"LEON AYANE",
	"BASS LEI-FANG",
	"BASS AYANE",
	"LEI-FANG AYANE",
	"DEAD OR ALIVE2 TEST MODE",
	"MAIN MENU",
	"STAGE",
	"  STORY MODE OPEN!!",
	"TIME ATTACK MODE OPEN!!",		/* 180 */
	"TAG BATTLE MODE OPEN!!",
	" SURVIVAL MODE OPEN!!",
	"  NEW COSTUME OPEN!!",
	"CLOSE TAG BATTLE MODE",
	"CLOSE SURVIVAL MODE",
	"VS SET TIME",
	"LIFE",
};

/* 0 to 100, and 0 to -100 */
static char num_msg[101][4] = {
	"0", "1", "2", "3", "4", "5", "6", "7", "8", "9",
	"10", "11", "12", "13", "14", "15", "16", "17", "18", "19",
	"20", "21", "22", "23", "24", "25", "26", "27", "28", "29",
	"30", "31", "32", "33", "34", "35", "36", "37", "38", "39",
	"40", "41", "42", "43", "44", "45", "46", "47", "48", "49",
	"50", "51", "52", "53", "54", "55", "56", "57", "58", "59",
	"60", "61", "62", "63", "64", "65", "66", "67", "68", "69",
	"70", "71", "72", "73", "74", "75", "76", "77", "78", "79",
	"80", "81", "82", "83", "84", "85", "86", "87", "88", "89",
	"90", "91", "92", "93", "94", "95", "96", "97", "98", "99",
	"100",
};

static char minus_msg[101][5] = {
	"0", "-1", "-2", "-3", "-4", "-5", "-6", "-7", "-8", "-9",
	"-10", "-11", "-12", "-13", "-14", "-15", "-16", "-17", "-18", "-19",
	"-20", "-21", "-22", "-23", "-24", "-25", "-26", "-27", "-28", "-29",
	"-30", "-31", "-32", "-33", "-34", "-35", "-36", "-37", "-38", "-39",
	"-40", "-41", "-42", "-43", "-44", "-45", "-46", "-47", "-48", "-49",
	"-50", "-51", "-52", "-53", "-54", "-55", "-56", "-57", "-58", "-59",
	"-60", "-61", "-62", "-63", "-64", "-65", "-66", "-67", "-68", "-69",
	"-70", "-71", "-72", "-73", "-74", "-75", "-76", "-77", "-78", "-79",
	"-80", "-81", "-82", "-83", "-84", "-85", "-86", "-87", "-88", "-89",
	"-90", "-91", "-92", "-93", "-94", "-95", "-96", "-97", "-98", "-99",
	"-100",
};

/* the lengths counted: of a game against the computer, and of a versus match. TIME_NUM of them are
   on the screen at once */
static char game_time_msg[LEN_MAX + 1][12] = {
	"0:00-0:30", "0:30-1:00", "1:00-1:30", "1:30-2:00",
	"2:00-2:30", "2:30-3:00", "3:00-3:30", "3:30-4:00",
	"4:00-4:30", "4:30-5:00", "5:00-5:30", "5:30-6:00",
	"6:00-6:30", "6:30-7:00", "7:00-7:30", "7:30-8:00",
	"8:00-8:30", "8:30-9:00", "9:00-9:30", "9:30-10:00",
	"10:00 OVER", "AVRG      ",
};

static char round_time_msg[LEN_MAX + 1][10] = {
	"0:00-0:10", "0:10-0:20", "0:20-0:30", "0:30-0:40",
	"0:40-0:50", "0:50-1:00", "1:00-1:10", "1:10-1:20",
	"1:20-1:30", "1:30-1:40", "1:40-1:50", "1:50-2:00",
	"2:00-2:10", "2:10-2:20", "2:20-2:30", "2:30-2:40",
	"2:40-2:50", "2:50-3:00", "3:00-3:10", "3:10-3:20",
	"3:20 OVER", "AVRG     ",
};

/* the letters a mode's word is entered with */
static Uint8 letter_tbl[40] = {
	'0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', 'B', 'C', 'D', 'E', 'F',
	'G', 'H', 'I', 'J', 'K', 'L', 'M', 'N', 'O', 'P', 'Q', 'R', 'S', 'T', 'U', 'V',
	'W', 'X', 'Y', 'Z', '-', '?', '_', 0x80,
};

/* the settings, SET_STORY_LEVEL to SET_STORY_LIFE, each at its own place */
static Uint8 set_no[32] = {
	0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
	16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
};
static Uint8 set_no2[2] = { SET_UNK_38, SET_UNK_39 } ;	/* not used */
static Uint8 snd_set[7] = {
	SET_SPEAKER, SET_SPEAKER, SET_SPEAKER, SET_BGM_VOL, SET_VOICE_VOL, SET_SYS_VOL, SET_SE_VOL
} ;
static Uint8 game_msg[7] = {
	MSG_STORY, MSG_TIME, MSG_TAG, MSG_SURV, MSG_VERSUS, MSG_NATION, MSG_EXIT,
};
static Uint8 story_msg[4] = { MSG_CPU_DIFFICULTY, MSG_LIFE, MSG_FACTORY, MSG_EXIT } ;
static Uint8 time_msg[6] = {
	MSG_CPU_DIFFICULTY, MSG_CPU_MATCH_POINT, MSG_CPU_LIFE_GAUGE, MSG_SET_TIME, MSG_FACTORY,
	MSG_EXIT,
};
static Uint8 tag_msg[5] = {
	MSG_CPU_DIFFICULTY, MSG_CPU_MATCH_POINT, MSG_CPU_LIFE_GAUGE, MSG_FACTORY, MSG_EXIT,
};
static Uint8 surv_msg[5] = {
	MSG_CPU_DIFFICULTY, MSG_CPU_LIFE_GAUGE, MSG_SET_TIME, MSG_FACTORY, MSG_EXIT,
};
static Uint8 vs_msg[7] = {
	MSG_CPU_MATCH_POINT, MSG_VS_LIFE_GAUGE, MSG_SET_TIME, MSG_VS_STAGE_SELECTOR, MSG_VS_FINISH,
	MSG_FACTORY, MSG_EXIT,
};
static Uint8 nation_msg[3] = { MSG_NATION, MSG_FACTORY, MSG_EXIT } ;
static Uint8 nation_msg2[3] = { MSG_NATION, MSG_FACTORY, MSG_EXIT } ;	/* not used */
static Uint8 set_msg[32] = {
	MSG_CPU_DIFFICULTY, MSG_CPU_DIFFICULTY, MSG_CPU_DIFFICULTY, MSG_CPU_DIFFICULTY,
	MSG_CPU_LIFE_GAUGE, MSG_CPU_LIFE_GAUGE, MSG_CPU_LIFE_GAUGE, MSG_CPU_LIFE_GAUGE,
	MSG_VS_LIFE_GAUGE, MSG_SET_TIME, MSG_SET_TIME, MSG_SET_TIME, MSG_SET_TIME, MSG_CPU_MATCH_POINT,
	MSG_VS_MATCH_POINT, MSG_CPU_MATCH_POINT2, MSG_VS_MATCH_POINT2, MSG_CPU_MATCH_POINT3,
	MSG_VS_MATCH_POINT3, MSG_SELECT_AT_CONTINUE, MSG_VS_STAGE_SELECTOR, MSG_VS_FINISH,
	MSG_TITLE_VOICE, MSG_NO_INTRUDE, MSG_NO_INTRUDE_TIME, MSG_NO_INTRUDE_TAG, MSG_NATION,
	MSG_STORY_OPEN, MSG_TIME_OPEN, MSG_TAG_OPEN, MSG_SURV_OPEN, MSG_LIFE,
};
static Uint8 life_msg[6] = {
	MSG_SMALLEST, MSG_SMALL, MSG_NORMAL, MSG_LARGE, MSG_LARGEST, MSG_NO_LIMIT,
};
static Uint8 time_set_msg[5] = { MSG_30, MSG_40, MSG_50, MSG_60, MSG_NO_LIMIT } ;
static Uint8 point_msg[10] = {
	MSG_OFF, MSG_1, MSG_2, MSG_3, MSG_4, MSG_5, MSG_6, MSG_7, MSG_8, MSG_9,
};
static Uint8 on_msg[2] = { MSG_ON, MSG_OFF } ;
static Uint8 point2_msg[6] = { MSG_OFF, MSG_1, MSG_2, MSG_3, MSG_4, MSG_5 } ;
static Uint8 snd_msg[9] = {
	MSG_SOUND_TEST, MSG_SPACE2, MSG_SPEAKER, MSG_BGM_VOLUME, MSG_CHARCTER_VOICE_VOLUME,
	MSG_SYSTEM_VOICE_VOLUME, MSG_SE_VOLUME, MSG_FACTORY, MSG_EXIT,
};
static Uint8 rank_msg[6] = {
	MSG_TIME, MSG_SURV, MSG_CHARACTER, MSG_VERSUS, MSG_RANK_CLEAR, MSG_EXIT,
};
static Uint8 book_msg[7] = {
	MSG_GAME_COUNT, MSG_TIME_COUNT, MSG_DIST_CPU, MSG_DIST_VS, MSG_DIST_STAGE, MSG_BOOK_CLEAR,
	MSG_EXIT,
};
static Uint8 stg_msg[4] = { MSG_TOTAL, MSG_WIN, MSG_CONTINUE, MSG_AVERAGE } ;
/* cpu_mode.no */
enum {
	CPU_MODE_STORY,
	CPU_MODE_TIME,
	CPU_MODE_TAG,
	CPU_MODE_SURV,
	CPU_MODE_MAX
} ;
static Uint8 cpu_msg[4] = { MSG_STORY, MSG_TIME, MSG_TAG, MSG_SURV } ;
static Uint8 vs_time_msg[2] = { MSG_SINGLE, MSG_TAG } ;
static Uint8 mode_msg[5] = { MSG_TAG, MSG_SURV, MSG_FACTORY, MSG_EXIT, MSG_EXIT } ;

/* the word a mode is opened or closed by, as places in letter_tbl: -CLOSED-, -OPENED- and none. 16 are read of
   the first two, on into the next */
static Uint8 letter0[9] = { 36, 12, 21, 24, 28, 14, 13, 36, 38 } ;
static Uint8 letter1[9] = { 36, 24, 25, 14, 23, 14, 13, 36, 38 } ;
static Uint8 letter2[9] = { 39, 38, 38, 38, 38, 38, 38, 38, 38 } ;

static SND_ITEM snd_tbl[SND_MAX] = {
	{ "BGM KL", SND_KIND_BGM, 4, 1 },
	{ "BGM TI", SND_KIND_BGM, 8, 1 },
	{ "BGM LU", SND_KIND_BGM, 7, 1 },
	{ "BGM KT", SND_KIND_BGM, 12, 1 },
	{ "BGM KM", SND_KIND_BGM, 10, 1 },
	{ "BGM KS", SND_KIND_BGM, 1, 1 },
	{ "BGM FA", SND_KIND_BGM, 3, 1 },
	{ "BGM HI", SND_KIND_BGM, 13, 1 },
	{ "BGM GY", SND_KIND_BGM, 2, 1 },
	{ "BGM BA", SND_KIND_BGM, 9, 1 },
	{ "BGM LE", SND_KIND_BGM, 6, 1 },
	{ "BGM AY", SND_KIND_BGM, 11, 1 },
	{ "BGM TG", SND_KIND_BGM, 5, 1 },
	{ "BGM SEL", SND_KIND_BGM, 15, 1 },
	{ "BGM END", SND_KIND_BGM, 16, 1 },
	{ "BGM OP", SND_KIND_BGM, 17, 1 },
	{ "BGM NAME", SND_KIND_BGM, 18, 1 },
	{ "BGM KL END", SND_KIND_BGM, 23, 1 },
	{ "BGM LU END", SND_KIND_BGM, 26, 1 },
	{ "BGM LE END", SND_KIND_BGM, 25, 1 },
	{ "BGM 01", SND_KIND_BGM, 33, 1 },
	{ "BGM HI UTA", SND_KIND_BGM, 34, 1 },
	{ "BGM TG MAI", SND_KIND_BGM, 35, 1 },
	{ "BGM BA MS", SND_KIND_BGM, 36, 1 },
	{ "SE KL ", SND_KIND_VOICE, 0, 39 },
	{ "SE TN ", SND_KIND_VOICE, 1, 20 },
	{ "SE LU ", SND_KIND_VOICE, 2, 31 },
	{ "SE KT ", SND_KIND_VOICE, 3, 31 },
	{ "SE KM ", SND_KIND_VOICE, 4, 42 },
	{ "SE KS ", SND_KIND_VOICE, 5, 31 },
	{ "SE FA ", SND_KIND_VOICE, 6, 35 },
	{ "SE HI ", SND_KIND_VOICE, 7, 32 },
	{ "SE GY ", SND_KIND_VOICE, 8, 36 },
	{ "SE BA ", SND_KIND_VOICE, 9, 43 },
	{ "SE LE ", SND_KIND_VOICE, 12, 32 },
	{ "SE AY ", SND_KIND_VOICE, 13, 30 },
	{ "SE TG ", SND_KIND_VOICE, 17, 44 },
	{ "SE AY C1", SND_KIND_TALK, 0, 1 },
	{ "SE AY C2", SND_KIND_TALK, 1, 1 },
	{ "SE AY C3", SND_KIND_TALK, 2, 5 },
	{ "SE AY END", SND_KIND_TALK, 3, 6 },
	{ "SE BA C1", SND_KIND_TALK, 4, 7 },
	{ "SE BA C2", SND_KIND_TALK, 5, 3 },
	{ "SE BA END", SND_KIND_TALK, 6, 3 },
	{ "SE BA END2", SND_KIND_TALK, 7, 6 },
	{ "SE FA C1", SND_KIND_TALK, 8, 5 },
	{ "SE FA END", SND_KIND_TALK, 9, 3 },
	{ "SE GY C1", SND_KIND_TALK, 10, 10 },
	{ "SE GY END", SND_KIND_TALK, 11, 2 },
	{ "SE HI C1", SND_KIND_TALK, 12, 5 },
	{ "SE HI C2", SND_KIND_TALK, 13, 5 },
	{ "SE HI C3", SND_KIND_TALK, 14, 1 },
	{ "SE HI C4", SND_KIND_TALK, 15, 6 },
	{ "SE HI C5", SND_KIND_TALK, 16, 1 },
	{ "SE HI END", SND_KIND_TALK, 17, 2 },
	{ "SE KL C1", SND_KIND_TALK, 18, 4 },
	{ "SE KL C2", SND_KIND_TALK, 19, 3 },
	{ "SE KL END", SND_KIND_TALK, 20, 2 },
	{ "SE KM C1", SND_KIND_TALK, 21, 12 },
	{ "SE KM C2", SND_KIND_TALK, 22, 4 },
	{ "SE KM END", SND_KIND_TALK, 23, 7 },
	{ "SE KS C1", SND_KIND_TALK, 24, 14 },
	{ "SE KS C2", SND_KIND_TALK, 25, 3 },
	{ "SE KS C3", SND_KIND_TALK, 26, 4 },
	{ "SE KS C4", SND_KIND_TALK, 27, 1 },
	{ "SE KS END", SND_KIND_TALK, 28, 5 },
	{ "SE KT C1", SND_KIND_TALK, 29, 2 },
	{ "SE KT END", SND_KIND_TALK, 30, 7 },
	{ "SE LE C2", SND_KIND_TALK, 31, 2 },
	{ "SE LU END", SND_KIND_TALK, 32, 3 },
	{ "SE TG C123", SND_KIND_TALK, 33, 21 },
	{ "SE TN C1", SND_KIND_TALK, 34, 2 },
	{ "SE AY VSKT", SND_KIND_TALK, 35, 1 },
	{ "SE KM VSKS", SND_KIND_TALK, 36, 2 },
	{ "SE KM VSKT", SND_KIND_TALK, 37, 3 },
	{ "DANG SET", SND_KIND_EXT, 0, 8 },
	{ "WATER", SND_KIND_EXT, 1, 9 },
	{ "BRRIZARD", SND_KIND_EXT, 2, 9 },
	{ "GAME SE", SND_KIND_SE, 0, 79 },
	{ "SYS VOICE", SND_KIND_SE, 1, 16 },
};

/* where each character's voices start, by chr_id.h */
static Uint16 voice_no[18] = {
	0x1100, 0x1500, 0x1400, 0x1B00, 0x1300, 0x1000, 0x1700, 0x1C00, 0x1600, 0x1900, 0x0000, 0x0000, 0x1200, 0x1A00, 0x0000, 0x0000, 0x0000, 0x1D00
};

static Uint8 chr_place[18] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0, 0, 10, 11, 0, 0, 0, 12 } ;
static Uint8 place_chr[REC_CHR_MAX] = {
	ZACK, TINA, JANNLEE, EIN, HAYABUSA, KASUMI, GENFU, HELENA, LEON, BASS, LEIFANG, AYANE, BANKOTSUBOU
} ;

/* not used: where the faces are in their texture, as hudgame.c's face_uv */
static Float unused_tbl[23][2] = {
	{ 0.5f, 0.0f }, { 0.1875f, 0.0f }, { 0.3125f, 0.0f }, { 0.5625f, 0.0f }, { 0.25f, 0.0f }, { 0.0625f, 0.0f },
	{ 0.4375f, 0.0f }, { 0.625f, 0.0f }, { 0.75f, 0.0f }, { 0.375f, 0.0f }, { 0.8125f, 0.0f }, { 0.5625f, 0.0f },
	{ 0.125f, 0.0f }, { 0.0f, 0.0f }, { 0.375f, 0.0f }, { 0.125f, 0.0f }, { 0.125f, 0.0f }, { 0.6875f, 0.0f },
	{ 0.1875f, 0.0f }, { 0.5625f, 0.0f }, { 0.5625f, 0.0f }, { 0.6875f, 0.0f }, { 0.6875f, 0.0f }
};

/* the names' places in secret_name */
enum {
	SECRET_TIME,
	SECRET_TAG,
	SECRET_SURV
} ;
/* names to be entered in a ranking: the first three open time attack, the tag battle and survival */
static char secret_name[5][9] = {
	"TOMONOBU", "LOVE?   ", "MIRAI   ", "KATUNORI", "ALLCLEAR",
};

/* the words that follow each other in menu_msg */
#define level_msg		( menu_msg + MSG_BEGINNER )
#define speaker_msg		( menu_msg + MSG_STEREO )
#define num_set_msg		( menu_msg + MSG_1 )
#define country_msg		( menu_msg + MSG_JAPAN )
#define chr_msg			( menu_msg + MSG_CHR )
#define pair_msg		( menu_msg + MSG_PAIR )

static DEV_WORK dev ;
static MENU game_menu ;			/* the modes to set, */
static MENU set_menu ;			/* and a mode's settings */
static MENU snd_menu ;
static MENU snd_no ;			/* the sound's place in snd_tbl, */
static MENU snd_sub ;			/* and which of its own */
static MENU bgm_vol ;
static MENU se_vol ;
static MENU voice_vol ;
static MENU sys_vol ;
static MENU rank_menu ;
static MENU rate_no ;			/* all the fighters, one of them or the tag teams */
static MENU use_no ;			/* the fighters or the tag teams */
static MENU book_menu ;
static MENU cpu_mode ;
static MENU vs_mode ;
static MENU stg_mode ;
static MENU mode_menu ;
static MENU mode_col[2] ;		/* the letter picked of a mode's word, */
static MENU mode_chr[2][16] ;	/* and the letters: letter_tbl */
static Uint8 game_top ;			/* the screens' first menus are shown */
static Uint8 rank_top ;
static Uint8 book_top ;
static Uint8 cpu_time_top ;		/* the first row shown of game_time_msg */
static Uint8 vs_time_top ;
static Uint8 voice_kind ;		/* the voices loaded, */
static Uint8 voice_bank ;
static Uint8 ext_kind ;			/* and the stage's effects */
static Uint8 ext_bank ;
static Uint8 mode_edit ;		/* a mode's word is being entered */
static NLSPR cursor ;
static NLSPR cursor_off ;
static NLSPR back ;
static NLSPR frame ;
static Float cursor_red ;
static Uint8 cursor_dir ;
static Uint8 back_r ;			/* how bright each part of the back's colour is, */
static Uint8 back_g ;
static Uint8 back_b ;
static Uint32 back_r_col ;		/* the part it is of the colour, */
static Uint32 back_g_col ;
static Uint32 back_b_col ;
static Uint8 back_r_dir ;		/* and whether it goes up */
static Uint8 back_g_dir ;
static Uint8 back_b_dir ;
static CHR_RATE chr_rate[REC_CHR_MAX] ;	/* from the one that wins most */
static Uint8 confirm[2] ;		/* a question: answered yes, and yes picked */
static Uint8 confirm2[2] ;		/* only cleared */
static Uint32 confirm3[2] ;		/* not used */
static Sint32 mode_time ;
static Uint32 unk_0C2CC050[4] ;	/* never used; could be task.src's */

static void dev_init( void ) ;
static void dev_work_init( void ) ;
static void main_scr( void ) ;
static void game_scr( void ) ;
static void game_menu_draw( void ) ;
static void set_menu_init( void ) ;
static void set_story_draw( void ) ;
static void set_time_draw( void ) ;
static void set_tag_draw( void ) ;
static void set_surv_draw( void ) ;
static void set_vs_draw( void ) ;
static void set_nation_draw( void ) ;
static void snd_scr( void ) ;
static void rank_scr( void ) ;
static void book_scr( void ) ;
static void mode_scr( void ) ;
static void mode_word_main( void ) ;
static void mode_draw( void ) ;
static Sint32 set_put( Uint8 no, Uint8 row, Sint32 val ) ;
static void set_val_put( Uint8 no, Sint32 val ) ;
static void snd_no_draw( void ) ;
static void snd_sub_draw( void ) ;
static void snd_test( void ) ;
static void speaker_draw( void ) ;
static void bgm_vol_draw( void ) ;
static void voice_vol_draw( void ) ;
static void sys_vol_draw( void ) ;
static void se_vol_draw( void ) ;
static void snd_default_draw( void ) ;
static void rank_menu_draw( void ) ;
static void rank_time_list( void ) ;
static void rank_surv_list( void ) ;
static void rate_draw( void ) ;
static void rank_clear_draw( void ) ;
static void book_menu_draw( void ) ;
static void game_count_draw( void ) ;
static void time_count_draw( void ) ;
static void cpu_time_draw( void ) ;
static void vs_time_draw( void ) ;
static void stg_count_draw( void ) ;
static void book_clear_draw( void ) ;
static void menu_main( MENU *p ) ;
static Sint32 val_step( Sint32 side, Sint32 val ) ;
static void num_main( MENU *p ) ;
static void item_put( Uint8 no, Uint8 i, Uint8 kind ) ;
static void cursor_put( Sint32 on, Float x, Float y, Float w, Float h ) ;
static void chr_use_draw( void ) ;
static void pair_use_draw( void ) ;
static void rate_calc( void ) ;
static void rate_all_draw( void ) ;
static void rate_chr_draw( Sint32 no ) ;
static void rate_pair_draw( Sint32 page ) ;
static void num_put( Uint32 num, Sint32 x, Sint32 y, Sint32 w ) ;
static void sec_put( Uint32 time, Sint32 x, Sint32 y, Sint32 w ) ;
static void frame_put( Uint32 time, Sint32 x, Sint32 y, Sint32 w ) ;
static void rate_put( Uint32 num, Uint32 all, Sint32 x, Sint32 y, Sint32 w ) ;
static Sint32 confirm_main( Uint8 no, Uint8 sel, Uint8 *p ) ;
static void back_color_main( void ) ;

#pragma inline( dev_frame_init )

/* the test menus: a screen a frame until EXIT is picked, then the board's own test mode */
void dev_task( void )
{
	Sint32 on ;

	dev_init() ;
	dev_work_init() ;
	setting_check() ;
	on = 1 ;
	while( on == 1 ) {
		dev_frame_init() ;
		task_sleep( 1 ) ;
		back_color_main() ;
		back.x = 0.0f ;
		back.y = 0.0f ;
		nlSprPut( &back ) ;
		switch( dev.scr ) {
		case SCR_MAIN:
			main_scr() ;
			break ;
		case SCR_GAME:
			game_scr() ;
			break ;
		case SCR_SOUND:
			snd_scr() ;
			break ;
		case SCR_RANK:
			rank_scr() ;
			break ;
		case SCR_BOOK:
			book_scr() ;
			break ;
		case SCR_MODE:
			mode_scr() ;
			break ;
		case SCR_EXIT:
			on = 0 ;
		default:
			break ;
		}
	}
	backup_date_save() ;
	nlaJumpTestMode() ;
}

/* the library, the screen and the menus' sprites set up */
static void dev_init( void )
{
	nlaInTestMode() ;
	nlSetVsyncCount( 1 ) ;
	nlInitMatrix( matrix_stack, 16 ) ;
	nlInitDrawModel( ScreenVertexBuffer, LightFragmentBuffer ) ;
	nlInitSprite( sprite_work, 0x600, 0x600 ) ;
	nlInitCommonTexture( tex_work, 0x600, 0x800 ) ;
	nlFreeCommonTextureAll() ;
	nlRenderTextureFreeAll() ;
	nlObjPutInit() ;
	nlObjPutInitTexture() ;
	nlPrnIndentOn() ;
	nlSetBackColor( 0, 0x8000, 0x80 ) ;
	nlSetCullingVal( 0.01f ) ;
	font_init( 1 ) ;
	file_load( SND_BUF, file_name[FILE_SPR_TEST] ) ;
	nlSetCommonTextureOffset( 0 ) ;
	nlSpriteLoadTexture( spr_test_tex, NULL ) ;
	file_load( SND_BUF, file_name[FILE_SPR_PATCH_TEST] ) ;
	nlSetCommonTextureOffset( 0x100 ) ;
	nlSpriteLoadTexture( &spr_test_tex[8], NULL ) ;

	cursor.tex = 6 ;
	cursor.z = 0.1f ;
	cursor.u0 = 0.0f ;
	cursor.v0 = 0.0f ;
	cursor.u1 = 1.0f ;
	cursor.v1 = 1.0f ;
	cursor.ang = 0 ;
	cursor.alpha = 0.5f ;
	cursor.trans = NLSPR_TRNSL ;
	cursor.attr = NLSPR_FADE ;

	cursor_off.tex = 6 ;
	cursor_off.z = 0.1f ;
	cursor_off.u0 = 0.0f ;
	cursor_off.v0 = 0.0f ;
	cursor_off.u1 = 1.0f ;
	cursor_off.v1 = 1.0f ;
	cursor_off.ang = 0 ;
	cursor_off.alpha = 0.5f ;
	cursor_off.trans = NLSPR_TRNSL ;
	cursor_off.attr = NLSPR_FADE ;

	back.tex = 3 ;
	back.z = 0.3f ;
	back.u0 = 0.0f ;
	back.v0 = 0.0f ;
	back.u1 = 1.0f ;
	back.v1 = 0.9375f ;
	back.ang = 0 ;
	back.alpha = 1.0f ;
	back.sx = 1.25f ;
	back.sy = 0.9375f ;
	back.trans = NLSPR_TRNSL ;
	back.attr = NLSPR_BILINEAR ;

	frame.tex = 4 ;
	frame.z = 0.2f ;
	frame.u0 = 0.0f ;
	frame.v0 = 0.0f ;
	frame.u1 = 1.0f ;
	frame.v1 = 1.0f ;
	frame.ang = 0 ;
	frame.alpha = 1.0f ;
	frame.sx = 0.02f * 1.25f ;
	frame.sy = 0.34f * 0.9375f ;
	frame.trans = NLSPR_TRNSL ;
	frame.attr = 0 ;
}

/* the menus' work as it starts */
static void dev_work_init( void )
{
	fight_stat = FS_START ;
	game_state = DEV_OK ;
	dev.scr = SCR_MAIN ;
	dev.no = 0 ;
	dev.rep = 0 ;
	cursor_red = 0.4f ;
	cursor_dir = 0 ;
	back_r = 0 ;
	back_r_col = 0x10000 ;
	back_r_dir = 0 ;
	back_g = 85 ;
	back_g_col = 0x100 ;
	back_g_dir = 0 ;
	back_b = 170 ;
	back_b_col = 1 ;
	back_b_dir = 0 ;
	confirm[0] = 0 ;
	confirm[1] = 0 ;
	confirm2[0] = 0 ;
	confirm2[1] = 0 ;
}

/* the start of a frame: a unit matrix */
void dev_frame_init( void )
{
	unk_0C253268 = 0 ;
	nlUnitMatrix() ;
}

/* the main menu */
static void main_scr( void )
{
	Sint32 i, j, hit ;
	Uint8 *s ;

	text_color_set( COL_TEXT ) ;
	text_size_set( 20, 20 ) ;
	text_pos_set( 100, 50 ) ;
	text_put( menu_msg[MSG_TITLE] ) ;
	text_size_set( 18, 18 ) ;
	text_pos_set( 236, 80 ) ;
	text_put( menu_msg[MSG_MAIN_MENU] ) ;
	text_color_set( COL_TEXT ) ;
	text_size_set( 18, 18 ) ;
	text_pos_set( 200, 120 ) ;
	for( i = 0 ; i < SCR_EXIT ; i ++ ) {
		item_put( dev.no, i, ITEM_MAIN ) ;
		text_put( menu_msg[i] ) ;
	}
	hit = 0 ;
	if( key[0].trg & KEY_UP ) {
		hit = 1 ;
		dev.rep = 0 ;
	}
	else if( key[0].on & KEY_UP ) {
		dev.rep ++ ;
		if( dev.rep >= REPEAT_TIME ) {
			hit = 1 ;
			dev.rep = 0 ;
		}
	}
	if( hit ) {
		if( dev.no > 0 ) dev.no -- ;
		else dev.no = SCR_EXIT - 1 ;
	}
	hit = 0 ;
	if( ( key[0].trg & KEY_DOWN ) || ( key[0].trg & KEY_SERVICE ) ) {
		hit = 1 ;
		dev.rep = 0 ;
	}
	else if( ( key[0].on & KEY_DOWN ) || ( key[0].on & KEY_SERVICE ) ) {
		dev.rep ++ ;
		if( dev.rep >= REPEAT_TIME ) {
			hit = 1 ;
			dev.rep = 0 ;
		}
	}
	if( hit ) {
		if( dev.no < SCR_EXIT - 1 ) dev.no ++ ;
		else dev.no = 0 ;
	}
	if( !KEY_OK() ) return ;
	dev.scr = dev.no + 1 ;
	switch( dev.scr ) {
	case SCR_GAME:
		game_top = 1 ;
		MENU_SET( game_menu, 0, GAME_MENU_EXIT, GAME_MENU_MAX )
		MENU_SET( set_menu, 0, 6, 7 )
		break ;
	case SCR_SOUND:
		MENU_SET( snd_menu, 0, SND_MENU_EXIT, SND_MENU_MAX )
		voice_kind = SND_KIND_NONE ;
		voice_bank = SND_KIND_NONE ;
		ext_kind = SND_KIND_NONE ;
		ext_bank = SND_KIND_NONE ;
		MENU_SET( snd_no, 1, 0, SND_MAX )
		MENU_SET( snd_sub, 1, 0, snd_tbl[0].num - 1 )
		MENU_SET( bgm_vol, 1, backup[0].bgm_vol + VOL_MAX, VOL_MAX * 2 + 1 )
		MENU_SET( voice_vol, 1, backup[0].voice_vol + VOL_MAX, VOL_MAX * 2 + 1 )
		MENU_SET( sys_vol, 1, backup[0].sys_vol + VOL_MAX, VOL_MAX * 2 + 1 )
		MENU_SET( se_vol, 1, backup[0].se_vol + VOL_MAX, VOL_MAX * 2 + 1 )
		break ;
	case SCR_RANK:
		rank_top = 1 ;
		MENU_SET( rank_menu, 0, RANK_MENU_EXIT, RANK_MENU_MAX )
		MENU_SET( rate_no, 1, 0, 1 + CHR_NUM + PAIR_NUM / PAIR_PAGE )
		MENU_SET( use_no, 1, 0, 1 + PAIR_NUM / PAIR_PAGE )
		rate_calc() ;
		break ;
	case SCR_BOOK:
		book_top = 1 ;
		MENU_SET( book_menu, 0, BOOK_MENU_EXIT, BOOK_MENU_MAX )
		cpu_time_top = 0 ;
		vs_time_top = 0 ;
		MENU_SET( cpu_mode, 1, 0, CPU_MODE_MAX )
		MENU_SET( vs_mode, 1, 0, 2 )
		MENU_SET( stg_mode, 1, 0, 3 )
		break ;
	case SCR_MODE:
		mode_time = 0 ;
		MENU_SET( mode_menu, 0, MODE_MENU_EXIT, MODE_MENU_MAX )
		for( i = 0 ; i < 2 ; i ++ ) {
			MENU_SET( mode_col[i], 1, 0, 8 )
		}
		for( i = 0 ; i < 2 ; i ++ ) {
			if( i == 0 ) {
				if( backup[0].open_tag == 0 ) s = &letter0[0] ;
				else s = &letter1[0] ;
			}
			else {
				if( backup[0].open_surv == 0 ) s = &letter0[0] ;
				else s = &letter1[0] ;
			}
			for( j = 0 ; j < 16 ; j ++ ) {
				MENU_SET( mode_chr[i][j], 0, s[j], sizeof( letter_tbl ) )
			}
		}
		mode_edit = 0 ;
		break ;
	}
}

/* the game's settings: a mode is picked, then its settings */
static void game_scr( void )
{
	if( game_top ) {
		text_color_set( COL_TEXT ) ;
		text_size_set( 18, 18 ) ;
		text_pos_set( 220, 80 ) ;
		text_put( menu_msg[MSG_GAME_OPTION] ) ;
		menu_main( &game_menu ) ;
		game_menu_draw() ;
		if( KEY_OK() ) {
			if( game_menu.no == GAME_MENU_EXIT ) {
				dev.scr = SCR_MAIN ;
				backup_date_save() ;
			}
			else if( ( game_menu.no != GAME_MENU_TAG || backup[0].open_tag ) && ( game_menu.no != GAME_MENU_SURV || backup[0].open_surv ) ) {
				game_top ^= 1 ;
				set_menu_init() ;
			}
		}
	}
	else {
		menu_main( &set_menu ) ;
		set_story_draw() ;
		set_time_draw() ;
		set_tag_draw() ;
		set_surv_draw() ;
		set_vs_draw() ;
		set_nation_draw() ;
	}
}

/* the modes to set, those not open in another colour */
static void game_menu_draw( void )
{
	Sint32 i ;
	Uint8 on[GAME_MENU_MAX] ;

	on[GAME_MENU_STORY] = backup[0].open_story ;
	on[GAME_MENU_TIME] = backup[0].open_time ;
	on[GAME_MENU_TAG] = backup[0].open_tag ;
	on[GAME_MENU_SURV] = backup[0].open_surv ;
	on[GAME_MENU_VERSUS] = 1 ;
	on[GAME_MENU_NATION] = 1 ;
	on[GAME_MENU_EXIT] = 1 ;
	text_size_set( 18, 18 ) ;
	for( i = 0 ; i <= GAME_MENU_MAX - 1 ; i ++ ) {
		text_pos_set( 200, i * 18 + 120 ) ;
		text_color_set( COL_TEXT ) ;
		item_put( game_menu.no, i, ITEM_GAME ) ;
		if( on[i] ) text_color_set( COL_TEXT ) ;
		else text_color_set( COL_OFF ) ;
		text_put( menu_msg[game_msg[i]] ) ;
	}
}

/* starts on the last item */
static void set_menu_init( void )
{
	set_menu.side = 0 ;
	set_menu.rep = 0 ;
	switch( game_menu.no ) {
	case GAME_MENU_STORY:
		set_menu.no = 3 ;
		set_menu.num = 4 ;
		break ;
	case GAME_MENU_TIME:
		set_menu.no = 5 ;
		set_menu.num = 6 ;
		break ;
	case GAME_MENU_TAG:
		set_menu.no = 4 ;
		set_menu.num = 5 ;
		break ;
	case GAME_MENU_SURV:
		set_menu.no = 4 ;
		set_menu.num = 5 ;
		break ;
	case GAME_MENU_VERSUS:
		set_menu.no = 6 ;
		set_menu.num = 7 ;
		break ;
	case GAME_MENU_NATION:
		set_menu.no = 2 ;
		set_menu.num = 3 ;
		break ;
	}
}

/* story mode's settings, worked and written while they are the ones picked. The other modes' are the same, but for
   a mode that isn't open, which goes back to the first menu */
static void set_story_draw( void )
{
	Sint32 ok ;

	if( game_menu.no == GAME_MENU_STORY ) {
		text_color_set( COL_TEXT ) ;
		text_size_set( 18, 18 ) ;
		text_pos_set( 220, 80 ) ;
		text_put( menu_msg[MSG_STORY] ) ;
		text_color_set( COL_TEXT ) ;
		backup[0].level_story = set_put( SET_STORY_LEVEL, 0, backup[0].level_story ) ;
		text_color_set( COL_TEXT ) ;
		backup[0].life_story = set_put( SET_STORY_LIFE, 1, backup[0].life_story ) ;
		text_color_set( COL_TEXT ) ;
		text_pos_set( 20, 160 ) ;
		item_put( set_menu.no, 2, ITEM_SET ) ;
		text_put( menu_msg[story_msg[2]] ) ;
		text_pos_set( 220, 160 ) ;
		ok = confirm_main( 2, set_menu.no, confirm ) ;
		if( ok ) {
			setting_default( set_no[SET_STORY_LEVEL] ) ;
			setting_default( set_no[SET_STORY_LIFE] ) ;
		}
		text_color_set( COL_TEXT ) ;
		text_pos_set( 20, 180 ) ;
		item_put( set_menu.no, 3, ITEM_SET ) ;
		text_put( menu_msg[story_msg[3]] ) ;
		if( set_menu.no == 3 && KEY_OK() ) {
			game_top ^= 1 ;
			backup_date_save() ;
		}
	}
}

static void set_time_draw( void )
{
	Sint32 ok ;

	if( game_menu.no == GAME_MENU_TIME ) {
		if( backup[0].open_time ) {
			text_color_set( COL_TEXT ) ;
			text_size_set( 18, 18 ) ;
			text_pos_set( 220, 80 ) ;
			text_put( menu_msg[MSG_TIME] ) ;
			text_color_set( COL_TEXT ) ;
			backup[0].level_time = set_put( SET_TIME_LEVEL, 0, backup[0].level_time ) ;
			text_color_set( COL_TEXT ) ;
			backup[0].point_time = set_put( SET_TIME_POINT, 1, backup[0].point_time ) ;
			text_color_set( COL_TEXT ) ;
			backup[0].life_time = set_put( SET_TIME_LIFE, 2, backup[0].life_time ) ;
			text_color_set( COL_TEXT ) ;
			backup[0].time_time = set_put( SET_TIME_TIME, 3, backup[0].time_time ) ;
			text_color_set( COL_TEXT ) ;
			text_pos_set( 20, 200 ) ;
			item_put( set_menu.no, 4, ITEM_SET ) ;
			text_put( menu_msg[time_msg[4]] ) ;
			text_pos_set( 220, 200 ) ;
			ok = confirm_main( 4, set_menu.no, confirm ) ;
			if( ok ) {
				setting_default( set_no[SET_TIME_LEVEL] ) ;
				setting_default( set_no[SET_TIME_POINT] ) ;
				setting_default( set_no[SET_TIME_LIFE] ) ;
				setting_default( set_no[SET_TIME_TIME] ) ;
			}
			text_color_set( COL_TEXT ) ;
			text_pos_set( 20, 220 ) ;
			item_put( set_menu.no, 5, ITEM_SET ) ;
			text_put( menu_msg[time_msg[5]] ) ;
			if( set_menu.no == 5 && KEY_OK() ) {
				game_top ^= 1 ;
				backup_date_save() ;
			}
		}
		else game_top ^= 1 ;
	}
}

static void set_tag_draw( void )
{
	Sint32 ok ;

	if( game_menu.no == GAME_MENU_TAG ) {
		if( backup[0].open_tag ) {
			text_color_set( COL_TEXT ) ;
			text_size_set( 18, 18 ) ;
			text_pos_set( 220, 80 ) ;
			text_put( menu_msg[MSG_TAG] ) ;
			text_color_set( COL_TEXT ) ;
			backup[0].level_tag = set_put( SET_TAG_LEVEL, 0, backup[0].level_tag ) ;
			text_color_set( COL_TEXT ) ;
			backup[0].point_tag = set_put( SET_TAG_POINT, 1, backup[0].point_tag ) ;
			text_color_set( COL_TEXT ) ;
			backup[0].life_tag = set_put( SET_TAG_LIFE, 2, backup[0].life_tag ) ;
			text_color_set( COL_TEXT ) ;
			text_pos_set( 20, 180 ) ;
			item_put( set_menu.no, 3, ITEM_SET ) ;
			text_put( menu_msg[tag_msg[3]] ) ;
			text_pos_set( 220, 180 ) ;
			ok = confirm_main( 3, set_menu.no, confirm ) ;
			if( ok ) {
				setting_default( set_no[SET_TAG_LEVEL] ) ;
				setting_default( set_no[SET_TAG_LIFE] ) ;
				setting_default( set_no[SET_TAG_POINT] ) ;
			}
			text_color_set( COL_TEXT ) ;
			text_pos_set( 20, 200 ) ;
			item_put( set_menu.no, 4, ITEM_SET ) ;
			text_put( menu_msg[tag_msg[4]] ) ;
			if( set_menu.no == 4 && KEY_OK() ) {
				game_top ^= 1 ;
				backup_date_save() ;
			}
		}
		else game_top ^= 1 ;
	}
}

static void set_surv_draw( void )
{
	Sint32 ok ;

	if( game_menu.no == GAME_MENU_SURV ) {
		if( backup[0].open_surv ) {
			text_color_set( COL_TEXT ) ;
			text_size_set( 18, 18 ) ;
			text_pos_set( 220, 80 ) ;
			text_put( menu_msg[MSG_SURV] ) ;
			text_color_set( COL_TEXT ) ;
			backup[0].level_surv = set_put( SET_SURV_LEVEL, 0, backup[0].level_surv ) ;
			text_color_set( COL_TEXT ) ;
			backup[0].life_surv = set_put( SET_SURV_LIFE, 1, backup[0].life_surv ) ;
			text_color_set( COL_TEXT ) ;
			backup[0].time_surv = set_put( SET_SURV_TIME, 2, backup[0].time_surv ) ;
			text_color_set( COL_TEXT ) ;
			text_pos_set( 20, 180 ) ;
			item_put( set_menu.no, 3, ITEM_SET ) ;
			text_put( menu_msg[surv_msg[3]] ) ;
			text_pos_set( 220, 180 ) ;
			ok = confirm_main( 3, set_menu.no, confirm ) ;
			if( ok ) {
				setting_default( set_no[SET_SURV_LEVEL] ) ;
				setting_default( set_no[SET_SURV_LIFE] ) ;
				setting_default( set_no[SET_SURV_TIME] ) ;
			}
			text_color_set( COL_TEXT ) ;
			text_pos_set( 20, 200 ) ;
			item_put( set_menu.no, 4, ITEM_SET ) ;
			text_put( menu_msg[surv_msg[4]] ) ;
			if( set_menu.no == 4 && KEY_OK() ) {
				game_top ^= 1 ;
				backup_date_save() ;
			}
		}
		else game_top ^= 1 ;
	}
}

static void set_vs_draw( void )
{
	Sint32 ok ;

	if( game_menu.no == GAME_MENU_VERSUS ) {
		text_color_set( COL_TEXT ) ;
		text_size_set( 18, 18 ) ;
		text_pos_set( 220, 80 ) ;
		text_put( menu_msg[MSG_VERSUS] ) ;
		backup[0].point_vs = set_put( SET_VS_POINT, 0, backup[0].point_vs ) ;
		backup[0].life_vs = set_put( SET_VS_LIFE, 1, backup[0].life_vs ) ;
		backup[0].time_vs = set_put( SET_VS_TIME, 2, backup[0].time_vs ) ;
		backup[0].vs_stage = set_put( SET_VS_STAGE, 3, backup[0].vs_stage ) ;
		backup[0].vs_finish = set_put( SET_VS_FINISH, 4, backup[0].vs_finish ) ;
		text_color_set( COL_TEXT ) ;
		text_pos_set( 20, 220 ) ;
		item_put( set_menu.no, 5, ITEM_SET ) ;
		text_put( menu_msg[vs_msg[5]] ) ;
		text_pos_set( 220, 220 ) ;
		ok = confirm_main( 5, set_menu.no, confirm ) ;
		if( ok ) {
			setting_default( set_no[SET_VS_POINT] ) ;
			setting_default( set_no[SET_VS_LIFE] ) ;
			setting_default( set_no[SET_VS_TIME] ) ;
			setting_default( set_no[SET_VS_STAGE] ) ;
			setting_default( set_no[SET_VS_FINISH] ) ;
		}
		text_color_set( COL_TEXT ) ;
		text_pos_set( 20, 240 ) ;
		item_put( set_menu.no, 6, ITEM_SET ) ;
		text_put( menu_msg[vs_msg[6]] ) ;
		if( set_menu.no == 6 && KEY_OK() ) {
			game_top ^= 1 ;
			backup_date_save() ;
		}
	}
}

static void set_nation_draw( void )
{
	Sint32 ok ;

	if( game_menu.no == GAME_MENU_NATION ) {
		text_color_set( COL_TEXT ) ;
		text_size_set( 18, 18 ) ;
		text_pos_set( 220, 80 ) ;
		text_put( menu_msg[MSG_NATION] ) ;
		backup[0].nation = set_put( SET_NATION, 0, backup[0].nation ) ;
		text_color_set( COL_TEXT ) ;
		text_pos_set( 20, 140 ) ;
		item_put( set_menu.no, 1, ITEM_SET ) ;
		text_put( menu_msg[nation_msg[1]] ) ;
		text_pos_set( 220, 140 ) ;
		ok = confirm_main( 1, set_menu.no, confirm ) ;
		if( ok ) setting_default( set_no[SET_NATION] ) ;
		text_color_set( COL_TEXT ) ;
		text_pos_set( 20, 160 ) ;
		item_put( set_menu.no, 2, ITEM_SET ) ;
		text_put( menu_msg[nation_msg[2]] ) ;
		if( set_menu.no == 2 && KEY_OK() ) {
			game_top ^= 1 ;
			backup_date_save() ;
		}
	}
}

/* the sounds */
static void snd_scr( void )
{
	text_color_set( COL_TEXT ) ;
	text_size_set( 18, 18 ) ;
	text_pos_set( 220, 80 ) ;
	text_put( menu_msg[MSG_SOUND_OPTION] ) ;
	menu_main( &snd_menu ) ;
	text_color_set( COL_TEXT ) ;
	snd_no_draw() ;
	snd_sub_draw() ;
	speaker_draw() ;
	bgm_vol_draw() ;
	voice_vol_draw() ;
	sys_vol_draw() ;
	se_vol_draw() ;
	snd_default_draw() ;
	text_pos_set( 124, 264 ) ;
	item_put( snd_menu.no, SND_MENU_EXIT, ITEM_SOUND ) ;
	text_put( menu_msg[MSG_EXIT] ) ;
	if( snd_menu.no == SND_MENU_EXIT && KEY_OK() ) {
		dev.scr = SCR_MAIN ;
		snd_stop( SND_STOP_ALL ) ;
		backup_date_save() ;
	}
	if( dev.scr != SCR_MAIN && snd_menu.no != SND_MENU_FACTORY ) snd_test() ;
}

/* the rankings, and how often each fighter wins and is picked */
static void rank_scr( void )
{
	if( rank_top ) {
		text_color_set( COL_TEXT ) ;
		text_size_set( 18, 18 ) ;
		text_pos_set( 220, 80 ) ;
		text_put( menu_msg[MSG_RANKING] ) ;
		menu_main( &rank_menu ) ;
		rank_menu_draw() ;
		if( KEY_OK() ) {
			if( rank_menu.no == RANK_MENU_EXIT ) {
				dev.scr = SCR_MAIN ;
				backup_date_save() ;
			}
			else if( rank_menu.no != RANK_MENU_CLEAR ) rank_top ^= 1 ;
		}
		rank_clear_draw() ;
	}
	else {
		text_size_set( 18, 18 ) ;
		text_pos_set( 220, 80 ) ;
		rank_time_list() ;
		rank_surv_list() ;
		if( rank_menu.no == RANK_MENU_CHR ) {
			num_main( &use_no ) ;
			if( use_no.no == 0 ) chr_use_draw() ;
			else pair_use_draw() ;
		}
		else use_no.no = 0 ;
		rate_draw() ;
		if( KEY_OK() ) rank_top ^= 1 ;
	}
}

/* the bookkeeping */
static void book_scr( void )
{
	if( book_top ) {
		text_color_set( COL_TEXT ) ;
		text_size_set( 18, 18 ) ;
		text_pos_set( 220, 80 ) ;
		text_put( menu_msg[MSG_BOOKKEEPING] ) ;
		menu_main( &book_menu ) ;
		book_menu_draw() ;
		if( KEY_OK() ) {
			if( book_menu.no == BOOK_MENU_EXIT ) {
				dev.scr = SCR_MAIN ;
				backup_date_save() ;
			}
			else if( book_menu.no != BOOK_MENU_CLEAR ) book_top ^= 1 ;
		}
		book_clear_draw() ;
	}
	else {
		text_size_set( 12, 18 ) ;
		text_pos_set( 220, 80 ) ;
		game_count_draw() ;
		time_count_draw() ;
		cpu_time_draw() ;
		vs_time_draw() ;
		stg_count_draw() ;
		if( KEY_OK() ) book_top ^= 1 ;
	}
}

/* the modes that can be opened */
static void mode_scr( void )
{
	Sint32 ok ;

	text_color_set( COL_TEXT ) ;
	text_size_set( 18, 18 ) ;
	text_pos_set( 220, 80 ) ;
	text_put( menu_msg[MSG_PLAYMODE_OPTION] ) ;
	mode_word_main() ;
	text_pos_set( 120, 240 ) ;
	mode_draw() ;
	text_pos_set( 340, 156 ) ;
	ok = confirm_main( MODE_MENU_FACTORY, mode_menu.no, confirm ) ;
	if( ok ) {
		setting_default( SET_OPEN_STORY ) ;
		setting_default( SET_OPEN_TIME ) ;
		setting_default( SET_OPEN_TAG ) ;
		setting_default( SET_OPEN_SURV ) ;
	}
	if( mode_menu.no == MODE_MENU_TAG ) {
		if( ( key[0].trg & KEY_LEFT ) || ( key[0].trg & KEY_RIGHT ) ) backup[0].open_tag ^= 1 ;
	}
	else if( mode_menu.no == MODE_MENU_SURV ) {
		if( ( key[0].trg & KEY_LEFT ) || ( key[0].trg & KEY_RIGHT ) ) backup[0].open_surv ^= 1 ;
	}
	else if( mode_menu.no == MODE_MENU_EXIT ) {
		if( KEY_OK() ) {
			dev.scr = SCR_MAIN ;
			backup_date_save() ;
		}
	}
}

/* a mode's word entered letter by letter (mode_edit is never set: the lever opens it now) */
static void mode_word_main( void )
{
	Uint8 no, old, col ;

	if( mode_edit == 0 ) {
		menu_main( &mode_menu ) ;
		mode_col[0].no = 0 ;
		mode_col[1].no = 0 ;
	}
	no = mode_menu.no ;
	if( mode_edit && no < 2 ) {
		old = mode_col[no].no ;
		menu_main( &mode_col[no] ) ;
		if( old != mode_col[no].no ) snd_se( SE_CURSOR ) ;
		col = mode_col[no].no ;
		old = mode_chr[no][col].no ;
		menu_main( &mode_chr[no][col] ) ;
		if( old != mode_chr[no][col].no ) snd_se( SE_CURSOR ) ;
	}
}

/* the modes and whether each is open */
static void mode_draw( void )
{
	Sint32 i ;
	Uint8 no, col, chr ;
	Uint8 on[2] ;

	on[0] = 0 ;
	on[1] = 0 ;
	no = mode_menu.no ;
	col = mode_col[no].no ;
	chr = mode_chr[no][col].no ;	/* not used: the words are only OPEN and CLOSE now */
	text_size_set( 12, 18 ) ;
	text_color_set( COL_TEXT ) ;
	for( i = 0 ; i < MODE_MENU_MAX ; i ++ ) {
		text_pos_set( 40, i * 18 + 120 ) ;
		if( mode_edit == 0 ) item_put( no, i, ITEM_MODE ) ;
		else item_put( MODE_MENU_MAX, i, ITEM_MODE ) ;		/* the cursor on none */
		text_put( menu_msg[mode_msg[i]] ) ;
	}
	text_size_set( 16, 18 ) ;
	on[0] = backup[0].open_tag ;
	on[1] = backup[0].open_surv ;
	for( i = 0 ; i < 2 ; i ++ ) {
		text_pos_set( 340, i * 18 + 120 ) ;
		if( on[i] ) text_color_set( COL_TEXT ) ;
		else text_color_set( COL_OFF ) ;
		text_put( "OPEN " ) ;
		if( on[i] == 0 ) text_color_set( COL_TEXT ) ;
		else text_color_set( COL_OFF ) ;
		text_put( "CLOSE" ) ;
	}
}

/* a setting: its name and what it can be; the lever changes the one the cursor is on */
static Sint32 set_put( Uint8 no, Uint8 row, Sint32 val )
{
	Sint32 i, set, v ;

	text_color_set( COL_TEXT ) ;
	text_size_set( 10, 20 ) ;
	text_pos_set( 20, row * 20 + 120 ) ;
	item_put( set_menu.no, row, ITEM_SET ) ;
	if( game_menu.no == GAME_MENU_VERSUS && row == 2 ) text_put( menu_msg[MSG_VS_SET_TIME] ) ;
	else text_put( menu_msg[set_msg[no]] ) ;
	if( row == set_menu.no ) {
		set = set_no[no] ;
		v = val_step( 1, val ) ;
		if( setting_bad( set, v ) == 0 ) val = v ;
		else {
			if( setting_tbl[set][SET_MIN] > v ) val = setting_tbl[set][SET_MAX] ;
			else if( setting_tbl[set][SET_MAX] < v ) val = setting_tbl[set][SET_MIN] ;
		}
	}
	text_color_set( COL_TEXT ) ;
	text_size_set( 9, 20 ) ;
	text_pos_set( 220, row * 20 + 120 ) ;
	for( i = 0 ; setting_tbl[set_no[no]][SET_MAX] >= i ; i ++ ) {
		if( i == val ) text_color_set( COL_ON ) ;
		else text_color_set( COL_OFF ) ;
		set_val_put( no, i ) ;
	}
	return val ;
}

/* a setting's value, as the menu words it */
static void set_val_put( Uint8 no, Sint32 val )
{
	switch( no ) {
	case SET_STORY_LEVEL: {
	case SET_TIME_LEVEL:
	case SET_TAG_LEVEL:
	case SET_SURV_LEVEL:
		text_put( level_msg[val] ) ;
		text_put( " " ) ;
		break ;
	}
	case SET_STORY_LIFE_FREE: {
	case SET_TIME_LIFE:
	case SET_TAG_LIFE:
	case SET_SURV_LIFE:
		text_put( menu_msg[life_msg[val]] ) ;
		text_put( " " ) ;
		break ;
	}
	case SET_VS_LIFE: {
		text_put( menu_msg[life_msg[val]] ) ;
		text_put( " " ) ;
		break ;
	}
	case SET_VS_TIME: {
	case SET_UNK_10:
	case SET_TIME_TIME:
	case SET_SURV_TIME:
		text_put( menu_msg[time_set_msg[val]] ) ;
		text_put( " " ) ;
		break ;
	}
	case SET_STORY_POINT: {
		text_put( num_set_msg[val] ) ;
		text_put( " " ) ;
		break ;
	}
	case SET_VS_POINT: {
		text_put( num_set_msg[val] ) ;
		text_put( " " ) ;
		break ;
	}
	case SET_TAG_POINT: {
		text_put( num_set_msg[val] ) ;
		text_put( " " ) ;
		break ;
	}
	case SET_UNK_16: {
		text_put( num_set_msg[val] ) ;
		text_put( " " ) ;
		break ;
	}
	case SET_TIME_POINT: {
		text_put( num_set_msg[val] ) ;
		text_put( " " ) ;
		break ;
	}
	case SET_UNK_18: {
		text_put( num_set_msg[val] ) ;
		text_put( " " ) ;
		break ;
	}
	case SET_CONT_SEL: {
		text_put( menu_msg[on_msg[val ^ 1]] ) ;
		text_put( " " ) ;
		break ;
	}
	case SET_VS_STAGE: {
		text_put( menu_msg[point2_msg[val]] ) ;
		text_put( " " ) ;
		break ;
	}
	case SET_VS_FINISH: {
		text_put( menu_msg[point_msg[val]] ) ;
		text_put( " " ) ;
		break ;
	}
	case SET_TITLE_VOICE: {
		text_put( menu_msg[on_msg[val ^ 1]] ) ;
		text_put( " " ) ;
		break ;
	}
	case SET_UNK_23: {
		text_put( menu_msg[on_msg[val ^ 1]] ) ;
		text_put( " " ) ;
		break ;
	}
	case SET_UNK_24: {
		text_put( menu_msg[on_msg[val ^ 1]] ) ;
		text_put( " " ) ;
		break ;
	}
	case SET_UNK_25: {
		text_put( menu_msg[on_msg[val ^ 1]] ) ;
		text_put( " " ) ;
		break ;
	}
	case SET_NATION: {
		text_put( country_msg[val] ) ;
		text_put( " " ) ;
		break ;
	}
	case SET_OPEN_STORY: {
		text_put( menu_msg[on_msg[val ^ 1]] ) ;
		text_put( " " ) ;
		break ;
	}
	case SET_OPEN_TIME: {
		text_put( menu_msg[on_msg[val ^ 1]] ) ;
		text_put( " " ) ;
		break ;
	}
	case SET_OPEN_TAG: {
		text_put( menu_msg[on_msg[val ^ 1]] ) ;
		text_put( " " ) ;
		break ;
	}
	case SET_OPEN_SURV: {
		text_put( menu_msg[on_msg[val ^ 1]] ) ;
		text_put( " " ) ;
		break ;
	}
	case SET_STORY_LIFE: {
		text_put( ( num_msg + 1 )[val] ) ;
		text_put( " " ) ;
		break ;
	}
	}
}

/* the sound menu's items, a routine each: written, and changed by the lever while the cursor is on them */
static void snd_no_draw( void )
{
	Uint8 old ;

	text_size_set( 18, 18 ) ;
	text_pos_set( 124, 120 ) ;
	item_put( snd_menu.no, SND_MENU_TEST, ITEM_SOUND ) ;
	text_put( menu_msg[snd_msg[0]] ) ;
	if( snd_menu.no == SND_MENU_TEST ) {
		old = snd_no.no ;
		num_main( &snd_no ) ;
		if( old != snd_no.no ) {
			snd_sub.no = 0 ;
			snd_sub.num = snd_tbl[snd_no.no].num ;
		}
	}
	text_pos_set( 430, 120 ) ;
	text_put( snd_tbl[snd_no.no].name ) ;
}

static void snd_sub_draw( void )
{
	Sint32 kind ;

	text_pos_set( 124, 138 ) ;
	item_put( snd_menu.no, SND_MENU_SUB, ITEM_SOUND ) ;
	text_put( menu_msg[snd_msg[1]] ) ;
	if( snd_menu.no == SND_MENU_SUB ) num_main( &snd_sub ) ;
	kind = snd_tbl[snd_no.no].kind ;
	if( kind == SND_KIND_VOICE || kind == SND_KIND_TALK || kind == SND_KIND_SE || kind == SND_KIND_EXT ) {
		text_pos_set( 430, 138 ) ;
		text_put( menu_msg[MSG_SPACE] ) ;
		text_put( num_msg[snd_sub.no] ) ;
	}
}

/* plays the sound picked, its bank loaded first */
static void snd_test( void )
{
	Uint8 no, sub ;

	no = snd_no.no ;
	sub = snd_sub.no ;
	if( KEY_OK() ) {
		if( snd_tbl[no].kind == SND_KIND_BGM ) bgm_play( snd_tbl[no].no ) ;
		if( snd_tbl[no].kind == SND_KIND_VOICE ) {
			if( voice_kind != snd_tbl[no].kind || voice_bank != snd_tbl[no].no ) {
				snd_voice_free_all() ;
				snd_voice_load( snd_tbl[no].no, 0 ) ;
				voice_kind = snd_tbl[no].kind ;
				voice_bank = snd_tbl[no].no ;
			}
			snd_send( voice_no[snd_tbl[no].no] + sub ) ;
		}
		if( snd_tbl[no].kind == SND_KIND_TALK ) {
			if( voice_kind != snd_tbl[no].kind || voice_bank != snd_tbl[no].no ) {
				snd_voice_free_all() ;
				snd_talk_load( snd_tbl[no].no ) ;
				voice_kind = snd_tbl[no].kind ;
				voice_bank = snd_tbl[no].no ;
			}
			snd_send( SND_EXT + sub ) ;
		}
		if( snd_tbl[no].kind == SND_KIND_SE ) {
			if( snd_tbl[no].no == 0 ) snd_se( sub ) ;
			else snd_se( SND_SYS + sub ) ;
		}
		if( snd_tbl[no].kind == SND_KIND_EXT ) {
			if( ext_kind != snd_tbl[no].kind || ext_bank != snd_tbl[no].no ) {
				snd_voice_free_all() ;
				snd_stop( SND_STOP_BGM ) ;
				snd_ext_free() ;
				if( snd_tbl[no].no == 0 ) snd_ext_load( "c:/doa2/bin/dangset.bin" ) ;
				else if( snd_tbl[no].no == 1 ) snd_ext_load( "c:/doa2/bin/water.bin" ) ;
				else snd_ext_load( "c:/doa2/bin/brrizard.bin" ) ;
				ext_kind = snd_tbl[no].kind ;
				ext_bank = snd_tbl[no].no ;
			}
			snd_se( SND_STG + sub ) ;
		}
	}
	if( key[0].trg & KEY_B2 ) snd_stop( SND_STOP_ALL ) ;
}

static void speaker_draw( void )
{
	text_size_set( 18, 18 ) ;
	text_pos_set( 124, 156 ) ;
	item_put( snd_menu.no, SND_MENU_SPEAKER, ITEM_SOUND ) ;
	text_put( menu_msg[snd_msg[2]] ) ;
	if( snd_menu.no == SND_MENU_SPEAKER ) {
		if( ( key[0].trg & KEY_RIGHT ) || ( key[0].trg & KEY_LEFT ) ) {
			backup[0].speaker ^= 1 ;
			if( backup[0].speaker == 0 ) nlsndSystemControl( 8, SND_STEREO_SW, 0 ) ;
			else nlsndSystemControl( 8, SND_MONO_SW, 0 ) ;
		}
	}
	text_pos_set( 430, 156 ) ;
	text_put( speaker_msg[backup[0].speaker] ) ;
}

static void bgm_vol_draw( void )
{
	text_size_set( 18, 18 ) ;
	text_pos_set( 124, 174 ) ;
	item_put( snd_menu.no, SND_MENU_BGM, ITEM_SOUND ) ;
	text_put( menu_msg[snd_msg[3]] ) ;
	if( snd_menu.no == SND_MENU_BGM ) {
		num_main( &bgm_vol ) ;
		backup[0].bgm_vol = bgm_vol.no - VOL_MAX ;
		nlsndSystemControl( BANK_BGM, SND_SONG_VOLUME_BIAS, backup[0].bgm_vol ) ;
	}
	text_pos_set( 430, 174 ) ;
	if( backup[0].bgm_vol >= 0 ) text_put( num_msg[backup[0].bgm_vol] ) ;
	else text_put( minus_msg[-backup[0].bgm_vol] ) ;
}

static void voice_vol_draw( void )
{
	text_pos_set( 124, 192 ) ;
	text_size_set( 18, 18 ) ;
	item_put( snd_menu.no, SND_MENU_VOICE, ITEM_SOUND ) ;
	text_size_set( 12, 18 ) ;
	text_put( menu_msg[snd_msg[4]] ) ;
	if( snd_menu.no == SND_MENU_VOICE ) {
		num_main( &voice_vol ) ;
		backup[0].voice_vol = voice_vol.no - VOL_MAX ;
		nlsndSystemControl( BANK_VOICE, SND_SE_VOLUME_BIAS, backup[0].voice_vol ) ;
		nlsndSystemControl( BANK_VOICE + 1, SND_SE_VOLUME_BIAS, backup[0].voice_vol ) ;
		nlsndSystemControl( BANK_VOICE + 2, SND_SE_VOLUME_BIAS, backup[0].voice_vol ) ;
		nlsndSystemControl( BANK_VOICE + 3, SND_SE_VOLUME_BIAS, backup[0].voice_vol ) ;
	}
	text_size_set( 18, 18 ) ;
	text_pos_set( 430, 192 ) ;
	if( backup[0].voice_vol >= 0 ) text_put( num_msg[backup[0].voice_vol] ) ;
	else text_put( minus_msg[-backup[0].voice_vol] ) ;
}

static void sys_vol_draw( void )
{
	text_pos_set( 124, 210 ) ;
	text_size_set( 18, 18 ) ;
	item_put( snd_menu.no, SND_MENU_SYS, ITEM_SOUND ) ;
	text_size_set( 12, 18 ) ;
	text_put( menu_msg[snd_msg[5]] ) ;
	if( snd_menu.no == SND_MENU_SYS ) {
		num_main( &sys_vol ) ;
		backup[0].sys_vol = sys_vol.no - VOL_MAX ;
		nlsndSystemControl( BANK_SYS, SND_SE_VOLUME_BIAS, backup[0].sys_vol ) ;
	}
	text_size_set( 18, 18 ) ;
	text_pos_set( 430, 210 ) ;
	if( backup[0].sys_vol >= 0 ) text_put( num_msg[backup[0].sys_vol] ) ;
	else text_put( minus_msg[-backup[0].sys_vol] ) ;
}

static void se_vol_draw( void )
{
	text_size_set( 18, 18 ) ;
	text_pos_set( 124, 228 ) ;
	item_put( snd_menu.no, SND_MENU_SE, ITEM_SOUND ) ;
	text_put( menu_msg[snd_msg[6]] ) ;
	if( snd_menu.no == SND_MENU_SE ) {
		num_main( &se_vol ) ;
		backup[0].se_vol = se_vol.no - VOL_MAX ;
		nlsndSystemControl( BANK_SE, SND_SE_VOLUME_BIAS, backup[0].se_vol ) ;
		nlsndSystemControl( BANK_EXT, SND_SE_VOLUME_BIAS, backup[0].se_vol ) ;
	}
	text_pos_set( 430, 228 ) ;
	if( backup[0].se_vol >= 0 ) text_put( num_msg[backup[0].se_vol] ) ;
	else text_put( minus_msg[-backup[0].se_vol] ) ;
}

/* the sound's settings as they come */
static void snd_default_draw( void )
{
	Sint32 ok ;

	text_size_set( 18, 18 ) ;
	text_pos_set( 124, 246 ) ;
	item_put( snd_menu.no, SND_MENU_FACTORY, ITEM_SOUND ) ;
	text_put( menu_msg[snd_msg[7]] ) ;
	text_put( menu_msg[MSG_SPACE] ) ;
	ok = confirm_main( SND_MENU_FACTORY, snd_menu.no, confirm ) ;
	if( ok ) {
		setting_default( snd_set[2] ) ;
		setting_default( snd_set[3] ) ;
		bgm_vol.no = backup[0].bgm_vol + VOL_MAX ;
		/* the voices' and the system's numbers go in se_vol too: Tecmo's slip */
		setting_default( snd_set[6] ) ;
		se_vol.no = backup[0].voice_vol + VOL_MAX ;
		setting_default( snd_set[4] ) ;
		se_vol.no = backup[0].sys_vol + VOL_MAX ;
		setting_default( snd_set[5] ) ;
		se_vol.no = backup[0].se_vol + VOL_MAX ;
		setting_default( snd_set[6] ) ;
		nlsndSystemControl( BANK_BGM, SND_SONG_VOLUME_BIAS, backup[0].bgm_vol ) ;
		nlsndSystemControl( BANK_SYS, SND_SE_VOLUME_BIAS, backup[0].sys_vol ) ;
		nlsndSystemControl( BANK_SE, SND_SE_VOLUME_BIAS, backup[0].se_vol ) ;
		nlsndSystemControl( BANK_EXT, SND_SE_VOLUME_BIAS, backup[0].se_vol ) ;
		nlsndSystemControl( BANK_VOICE, SND_SE_VOLUME_BIAS, backup[0].voice_vol ) ;
		nlsndSystemControl( BANK_VOICE + 1, SND_SE_VOLUME_BIAS, backup[0].voice_vol ) ;
		nlsndSystemControl( BANK_VOICE + 2, SND_SE_VOLUME_BIAS, backup[0].voice_vol ) ;
		nlsndSystemControl( BANK_VOICE + 3, SND_SE_VOLUME_BIAS, backup[0].voice_vol ) ;
	}
}

/* the rankings to look at */
static void rank_menu_draw( void )
{
	Sint32 i ;

	for( i = 0 ; i <= RANK_MENU_MAX - 1 ; i ++ ) {
		text_pos_set( 124, i * 18 + 120 ) ;
		text_size_set( 18, 18 ) ;
		item_put( rank_menu.no, i, ITEM_RANK ) ;
		if( i != RANK_MENU_CLEAR ) text_size_set( 18, 18 ) ;
		else text_size_set( 12, 18 ) ;
		text_put( menu_msg[rank_msg[i]] ) ;
	}
}

/* the ranking of time attack */
static void rank_time_list( void )
{
	Sint32 i, chr ;
	Uint32 time, min, sec, dec ;

	if( rank_menu.no == RANK_MENU_TIME ) {
		text_put( menu_msg[rank_msg[0]] ) ;
		text_size_set( 12, 26 ) ;
		for( i = 0 ; i <= RANK_MAX - 1 ; i ++ ) {
			chr = chr_place[backup[0].rank_time_att[i].chr] ;
			time = backup[0].rank_time_att[i].score ;
			min = time / 3600 ;
			time = time % 3600 ;
			sec = time / 60 ;
			dec = nlRoundUp( ( Float )( time % 60 ) * 1.6666666f ) ;
			text_pos_set( 66, i * 26 + 120 ) ;
			text_put( chr_msg[chr] ) ;
			text_pos_set( 210, i * 26 + 120 ) ;
			text_put( num_msg[min / 10] ) ;
			text_put( num_msg[min % 10] ) ;
			text_put( menu_msg[MSG_BAR] ) ;
			text_put( num_msg[sec / 10] ) ;
			text_put( num_msg[sec % 10] ) ;
			text_put( menu_msg[MSG_BAR] ) ;
			text_put( num_msg[dec / 10] ) ;
			text_put( num_msg[dec % 10] ) ;
			text_pos_set( 390, i * 26 + 120 ) ;
			text_put( backup[0].rank_time_att[i].name ) ;
		}
	}
}

/* and of survival */
static void rank_surv_list( void )
{
	char score_s[12] ;
	char win_s[4] ;
	Uint8 chr ;
	Uint32 score ;
	Sint32 win ;
	Sint32 i ;

	if( rank_menu.no == RANK_MENU_SURV ) {
		text_put( menu_msg[rank_msg[1]] ) ;
		text_size_set( 12, 26 ) ;
		for( i = 0 ; i <= RANK_MAX - 1 ; i ++ ) {
			chr = chr_place[backup[0].rank_surv[i].chr] ;
			score = backup[0].rank_surv[i].score ;
			win = backup[0].rank_surv[i].win ;
			text_pos_set( 66, i * 26 + 120 ) ;
			text_put( chr_msg[chr] ) ;
			vsprintf( score_s, "%10d", &score ) ;
			text_pos_set( 210, i * 26 + 120 ) ;
			text_put( score_s ) ;
			vsprintf( win_s, "%2d", &win ) ;
			text_pos_set( 390, i * 26 + 120 ) ;
			text_put( win_s ) ;
			text_pos_set( 510, i * 26 + 120 ) ;
			text_put( backup[0].rank_surv[i].name ) ;
		}
	}
}

/* how often the fighters win */
static void rate_draw( void )
{
	if( rank_menu.no == RANK_MENU_VERSUS ) {
		menu_main( &rate_no ) ;
		text_put( menu_msg[rank_msg[3]] ) ;
		text_size_set( 12, 22 ) ;
		if( rate_no.no == 0 ) {
			text_put( menu_msg[MSG_SPACE] ) ;
			text_put( menu_msg[MSG_TOTAL] ) ;
			text_size_set( 7, 11 ) ;
			text_pos_set( 210, 120 ) ;
			text_put( menu_msg[MSG_RATE] ) ;
			text_pos_set( 390, 120 ) ;
			text_put( menu_msg[MSG_TOTAL] ) ;
			text_pos_set( 510, 120 ) ;
			text_put( menu_msg[MSG_WIN] ) ;
			text_size_set( 12, 22 ) ;
			rate_all_draw() ;
		}
		else if( rate_no.no >= 1 && rate_no.no <= CHR_NUM ) {
			text_put( menu_msg[MSG_SPACE] ) ;
			text_put( chr_msg[chr_rate[rate_no.no - 1].chr] ) ;
			text_size_set( 7, 11 ) ;
			text_pos_set( 210, 120 ) ;
			text_put( menu_msg[MSG_RATE] ) ;
			text_pos_set( 390, 120 ) ;
			text_put( menu_msg[MSG_TOTAL] ) ;
			text_pos_set( 510, 120 ) ;
			text_put( menu_msg[MSG_WIN] ) ;
			text_size_set( 12, 22 ) ;
			rate_chr_draw( rate_no.no - 1 ) ;
		}
		else {
			text_put( menu_msg[MSG_SPACE] ) ;
			text_put( menu_msg[MSG_TAG] ) ;
			text_put( menu_msg[MSG_SPACE] ) ;
			text_put( num_msg[rate_no.no - CHR_NUM] ) ;
			text_size_set( 7, 11 ) ;
			text_pos_set( 210, 120 ) ;
			text_put( menu_msg[MSG_RATE] ) ;
			text_pos_set( 390, 120 ) ;
			text_put( menu_msg[MSG_TOTAL] ) ;
			text_pos_set( 510, 120 ) ;
			text_put( menu_msg[MSG_WIN] ) ;
			text_size_set( 12, 22 ) ;
			rate_pair_draw( rate_no.no - ( CHR_NUM + 1 ) ) ;
		}
	}
	else rate_no.no = 0 ;
}

/* the rankings cleared, once it is answered yes */
static void rank_clear_draw( void )
{
	Sint32 ok ;

	text_pos_set( 430, 192 ) ;
	text_size_set( 18, 18 ) ;
	ok = confirm_main( RANK_MENU_CLEAR, rank_menu.no, confirm ) ;
	if( ok ) {
		rank_init() ;
		rate_calc() ;
	}
}

/* the bookkeeping to look at */
static void book_menu_draw( void )
{
	Sint32 i ;

	for( i = 0 ; i <= BOOK_MENU_MAX - 1 ; i ++ ) {
		text_pos_set( 160, i * 18 + 120 ) ;
		text_size_set( 18, 18 ) ;
		item_put( book_menu.no, i, ITEM_BOOK ) ;
		if( i != BOOK_MENU_CLEAR ) text_size_set( 18, 18 ) ;
		else text_size_set( 12, 18 ) ;
		text_put( menu_msg[book_msg[i]] ) ;
	}
}

/* the games played, against the computer and against each other */
static void game_count_draw( void )
{
	BACKUP *p ;
	Sint32 line ;
	Uint32 vs, cpu, all, num ;

	if( book_menu.no == BOOK_MENU_COUNT ) {
		p = backup ;
		text_put( menu_msg[book_msg[0]] ) ;
		text_size_set( 12, 20 ) ;
		line = 0 ;
		text_pos_set( 210, line * 20 + 120 ) ;
		text_put( menu_msg[MSG_TOTAL] ) ;
		text_pos_set( 294, line * 20 + 120 ) ;
		text_put( menu_msg[MSG_CPU] ) ;
		text_pos_set( 378, line * 20 + 120 ) ;
		text_put( menu_msg[MSG_VS] ) ;
		line ++ ;
		vs = p->cnt_story_vs + p->cnt_tag_vs + p->cnt_time_vs ;
		cpu = p->cnt_story + p->cnt_tag + p->cnt_time + p->cnt_surv ;
		if( vs > COUNT_MAX ) vs = COUNT_MAX ;
		if( cpu > COUNT_MAX ) cpu = COUNT_MAX ;
		all = vs + cpu ;
		if( all > COUNT_MAX ) all = COUNT_MAX ;
		num = backup[0].credit_story + backup[0].credit_time + backup[0].credit_tag ;
		if( num > COUNT_MAX ) num = COUNT_MAX ;
		text_pos_set( 30, line * 20 + 120 ) ;
		text_put( menu_msg[MSG_TOTAL] ) ;
		num_put( all, 210, line * 20 + 120, 12 ) ;
		num_put( cpu, 294, line * 20 + 120, 12 ) ;
		num_put( vs, 378, line * 20 + 120, 12 ) ;

		line ++ ;
		text_pos_set( 30, line * 20 + 120 ) ;
		text_put( menu_msg[MSG_STORY] ) ;
		num = p->cnt_story_vs + p->cnt_story ;
		if( num > COUNT_MAX ) num = COUNT_MAX ;
		num_put( num, 210, line * 20 + 120, 12 ) ;
		num = p->cnt_story ;
		if( num > COUNT_MAX ) num = COUNT_MAX ;
		num_put( num, 294, line * 20 + 120, 12 ) ;
		num = p->cnt_story_vs ;
		if( num > COUNT_MAX ) num = COUNT_MAX ;
		num_put( num, 378, line * 20 + 120, 12 ) ;

		line ++ ;
		text_pos_set( 30, line * 20 + 120 ) ;
		text_size_set( 9, 20 ) ;
		text_put( menu_msg[MSG_TIME] ) ;
		text_size_set( 12, 20 ) ;
		num = p->cnt_time_vs + p->cnt_time ;
		if( num > COUNT_MAX ) num = COUNT_MAX ;
		num_put( num, 210, line * 20 + 120, 12 ) ;
		num = p->cnt_time ;
		if( num > COUNT_MAX ) num = COUNT_MAX ;
		num_put( num, 294, line * 20 + 120, 12 ) ;

		line ++ ;
		text_pos_set( 30, line * 20 + 120 ) ;
		text_size_set( 9, 20 ) ;
		text_put( menu_msg[MSG_TAG] ) ;
		text_size_set( 12, 20 ) ;
		num = p->cnt_tag_vs + p->cnt_tag ;
		if( num > COUNT_MAX ) num = COUNT_MAX ;
		num_put( num, 210, line * 20 + 120, 12 ) ;
		num = p->cnt_tag ;
		if( num > COUNT_MAX ) num = COUNT_MAX ;
		num_put( num, 294, line * 20 + 120, 12 ) ;
		num = p->cnt_tag_vs ;
		if( num > COUNT_MAX ) num = COUNT_MAX ;
		num_put( num, 378, line * 20 + 120, 12 ) ;

		line ++ ;
		text_pos_set( 30, line * 20 + 120 ) ;
		text_put( menu_msg[MSG_SURV] ) ;
		num = p->cnt_surv_vs + p->cnt_surv ;
		if( num > COUNT_MAX ) num = COUNT_MAX ;
		num_put( num, 210, line * 20 + 120, 12 ) ;
		num = p->cnt_surv ;
		if( num > COUNT_MAX ) num = COUNT_MAX ;
		num_put( num, 294, line * 20 + 120, 12 ) ;
	}
}

/* the time played, and how long a game is */
static void time_count_draw( void )
{
	BACKUP *p ;
	Sint32 line ;
	Uint32 vs_num, cpu_num, vs_time, cpu_time, sys_time, all, num, time ;
	char s[2] = "%" ;

	if( book_menu.no == BOOK_MENU_TIME ) {
		p = &backup[0] ;
		text_put( menu_msg[book_msg[1]] ) ;
		text_size_set( 12, 20 ) ;
		vs_time = p->sec_story_vs + p->sec_tag_vs + p->sec_time_vs + p->sec_surv_vs ;
		cpu_time = p->sec_story + p->sec_tag + p->sec_time + p->sec_surv ;
		vs_num = p->cnt_story_vs + p->cnt_tag_vs + p->cnt_time_vs + p->cnt_surv_vs ;
		cpu_num = p->cnt_story + p->cnt_tag + p->cnt_time + p->cnt_surv ;
		sys_time = nlaGetTotalTime() ;
		line = 0 ;
		text_pos_set( 210, line * 20 + 120 ) ;
		text_put( menu_msg[MSG_TOTAL] ) ;
		text_pos_set( 330, line * 20 + 120 ) ;
		text_put( menu_msg[MSG_CPU] ) ;
		text_pos_set( 450, line * 20 + 120 ) ;
		text_put( menu_msg[MSG_VS] ) ;

		line ++ ;
		text_size_set( 12, 20 ) ;
		text_pos_set( 30, line * 20 + 120 ) ;
		text_put( menu_msg[MSG_TOTAL] ) ;
		text_size_set( 9, 20 ) ;
		sec_put( sys_time, 210, line * 20 + 120, 9 ) ;
		sec_put( cpu_time, 330, line * 20 + 120, 9 ) ;
		sec_put( vs_time, 450, line * 20 + 120, 9 ) ;

		line ++ ;
		text_size_set( 12, 20 ) ;
		text_pos_set( 30, line * 20 + 120 ) ;
		text_put( menu_msg[MSG_STORY] ) ;
		text_size_set( 9, 20 ) ;
		sec_put( p->sec_story + p->sec_story_vs, 210, line * 20 + 120, 9 ) ;
		sec_put( p->sec_story, 330, line * 20 + 120, 9 ) ;
		sec_put( p->sec_story_vs, 450, line * 20 + 120, 9 ) ;

		line ++ ;
		text_size_set( 8, 20 ) ;
		text_pos_set( 30, line * 20 + 120 ) ;
		text_put( menu_msg[MSG_TIME] ) ;
		text_size_set( 9, 20 ) ;
		sec_put( p->sec_time + p->sec_time_vs, 210, line * 20 + 120, 9 ) ;
		sec_put( p->sec_time, 330, line * 20 + 120, 9 ) ;

		line ++ ;
		text_size_set( 8, 20 ) ;
		text_pos_set( 30, line * 20 + 120 ) ;
		text_put( menu_msg[MSG_TAG] ) ;
		text_size_set( 9, 20 ) ;
		sec_put( p->sec_tag + p->sec_tag_vs, 210, line * 20 + 120, 9 ) ;
		sec_put( p->sec_tag, 330, line * 20 + 120, 9 ) ;
		sec_put( p->sec_tag_vs, 450, line * 20 + 120, 9 ) ;

		line ++ ;
		text_size_set( 12, 20 ) ;
		text_pos_set( 30, line * 20 + 120 ) ;
		text_put( menu_msg[MSG_SURV] ) ;
		text_size_set( 9, 20 ) ;
		sec_put( p->sec_surv + p->sec_surv_vs, 210, line * 20 + 120, 9 ) ;
		sec_put( p->sec_surv, 330, line * 20 + 120, 9 ) ;

		line += 2 ;
		text_size_set( 12, 20 ) ;
		text_pos_set( 54, line * 20 + 120 ) ;
		text_put( menu_msg[MSG_AVERAGE] ) ;

		time = 0 ;
		line ++ ;
		num = cpu_num + vs_num ;
		all = cpu_time + vs_time ;
		if( num ) time = all / num ;
		text_pos_set( 30, line * 20 + 120 ) ;
		text_put( menu_msg[MSG_TOTAL] ) ;
		text_size_set( 9, 20 ) ;
		sec_put( time, 210, line * 20 + 120, 9 ) ;
		time = 0 ;
		if( cpu_num ) time = cpu_time / cpu_num ;
		sec_put( time, 330, line * 20 + 120, 9 ) ;
		time = 0 ;
		if( vs_num ) time = vs_time / vs_num ;
		sec_put( time, 450, line * 20 + 120, 9 ) ;

		line ++ ;
		text_size_set( 12, 20 ) ;
		text_pos_set( 30, line * 20 + 120 ) ;
		text_put( menu_msg[MSG_STORY] ) ;
		text_size_set( 9, 20 ) ;
		time = 0 ;
		if( p->cnt_story + p->cnt_story_vs ) time = ( p->sec_story + p->sec_story_vs ) / ( p->cnt_story + p->cnt_story_vs ) ;
		sec_put( time, 210, line * 20 + 120, 9 ) ;
		time = 0 ;
		if( p->cnt_story ) time = p->sec_story / p->cnt_story ;
		sec_put( time, 330, line * 20 + 120, 9 ) ;
		time = 0 ;
		if( p->cnt_story_vs ) time = p->sec_story_vs / p->cnt_story_vs ;
		sec_put( time, 450, line * 20 + 120, 9 ) ;

		line ++ ;
		text_size_set( 8, 20 ) ;
		text_pos_set( 30, line * 20 + 120 ) ;
		text_put( menu_msg[MSG_TIME] ) ;
		text_size_set( 9, 20 ) ;
		time = 0 ;
		if( p->cnt_time + p->cnt_time_vs ) time = ( p->sec_time + p->sec_time_vs ) / ( p->cnt_time + p->cnt_time_vs ) ;
		sec_put( time, 210, line * 20 + 120, 9 ) ;
		time = 0 ;
		if( p->cnt_time ) time = p->sec_time / p->cnt_time ;
		sec_put( time, 330, line * 20 + 120, 9 ) ;

		line ++ ;
		text_size_set( 8, 20 ) ;
		text_pos_set( 30, line * 20 + 120 ) ;
		text_put( menu_msg[MSG_TAG] ) ;
		text_size_set( 9, 20 ) ;
		time = 0 ;
		if( p->cnt_tag + p->cnt_tag_vs ) time = ( p->sec_tag + p->sec_tag_vs ) / ( p->cnt_tag + p->cnt_tag_vs ) ;
		sec_put( time, 210, line * 20 + 120, 9 ) ;
		time = 0 ;
		if( p->cnt_tag ) time = p->sec_tag / p->cnt_tag ;
		sec_put( time, 330, line * 20 + 120, 9 ) ;
		time = 0 ;
		if( p->cnt_tag_vs ) time = p->sec_tag_vs / p->cnt_tag_vs ;
		sec_put( time, 450, line * 20 + 120, 9 ) ;

		line ++ ;
		text_size_set( 12, 20 ) ;
		text_pos_set( 30, line * 20 + 120 ) ;
		text_put( menu_msg[MSG_SURV] ) ;
		text_size_set( 9, 20 ) ;
		time = 0 ;
		if( p->cnt_surv + p->cnt_surv_vs ) time = ( p->sec_surv + p->sec_surv_vs ) / ( p->cnt_surv + p->cnt_surv_vs ) ;
		sec_put( time, 210, line * 20 + 120, 9 ) ;
		time = 0 ;
		if( p->cnt_surv ) time = p->sec_surv / p->cnt_surv ;
		sec_put( time, 330, line * 20 + 120, 9 ) ;

		line += 2 ;
		text_size_set( 12, 20 ) ;
		text_pos_set( 30, line * 20 + 120 ) ;
		text_put( menu_msg[MSG_RATE] ) ;
		rate_put( all, sys_time, 210, line * 20 + 120, 12 ) ;
		text_put( &s[0] ) ;
	}
}

/* how many games against the computer took how long; the average comes last */
static void cpu_time_draw( void )
{
	Uint32 i, no, sum, num ;
	Uint32 *p, *time ;
	Uint8 old ;

	if( book_menu.no == BOOK_MENU_CPU ) {
		old = cpu_mode.no ;
		num_main( &cpu_mode ) ;
		if( old != cpu_mode.no ) cpu_time_top = 0 ;
		if( key[0].trg & KEY_DOWN ) {
			if( cpu_time_top < TIME_PAGE ) cpu_time_top ++ ;
		}
		if( key[0].trg & KEY_UP ) {
			if( cpu_time_top > 0 ) cpu_time_top -- ;
		}
		text_put( menu_msg[book_msg[2]] ) ;
		text_size_set( 12, 20 ) ;
		text_pos_set( 30, 120 ) ;
		text_put( menu_msg[cpu_msg[cpu_mode.no]] ) ;
		if( cpu_mode.no == CPU_MODE_STORY ) {
			p = backup[0].len_story ;
			time = &backup[0].len_sec_story ;
		}
		else if( cpu_mode.no == CPU_MODE_TIME ) {
			p = backup[0].len_time ;
			time = &backup[0].len_sec_time ;
		}
		else if( cpu_mode.no == CPU_MODE_TAG ) {
			p = backup[0].len_tag ;
			time = &backup[0].len_sec_tag ;
		}
		else if( cpu_mode.no == CPU_MODE_SURV ) {
			p = backup[0].len_surv ;
			time = &backup[0].len_sec_surv ;
		}
		sum = 0 ;
		for( i = 0 ; i < LEN_MAX ; i ++ ) sum += p[i] ;
		for( i = 0 ; i < TIME_NUM ; i ++ ) {
			no = cpu_time_top ;
			text_pos_set( 30, ( i + 1 ) * 20 + 120 ) ;
			text_put( game_time_msg[no + i] ) ;
			if( no == TIME_PAGE && i == TIME_NUM - 1 ) {
				num = *time / sum ;
				sec_put( num, 210, ( i + 1 ) * 20 + 120, 12 ) ;
			}
			else {
				num = p[no + i] ;
				num_put( num, 210, ( i + 1 ) * 20 + 120, 12 ) ;
			}
		}
	}
	else {
		cpu_time_top = 0 ;
		MENU_SET( cpu_mode, 1, 0, CPU_MODE_MAX )
	}
}

/* the same for games against each other */
static void vs_time_draw( void )
{
	Uint32 i, no, sum, num ;
	Uint32 *p, *time ;
	Uint8 old ;

	if( book_menu.no == BOOK_MENU_VS ) {
		old = vs_mode.no ;
		num_main( &vs_mode ) ;
		if( old != vs_mode.no ) vs_time_top = 0 ;
		if( key[0].trg & KEY_DOWN ) {
			if( vs_time_top < TIME_PAGE ) vs_time_top ++ ;
		}
		if( key[0].trg & KEY_UP ) {
			if( vs_time_top > 0 ) vs_time_top -- ;
		}
		text_put( menu_msg[book_msg[3]] ) ;
		text_size_set( 12, 20 ) ;
		text_pos_set( 30, 120 ) ;
		text_put( menu_msg[vs_time_msg[vs_mode.no]] ) ;
		if( vs_mode.no == 0 ) {
			p = backup[0].len_vs ;
			time = &backup[0].len_sec_vs ;
		}
		else if( vs_mode.no == 1 ) {
			p = backup[0].len_vs_tag ;
			time = &backup[0].len_sec_vs_tag ;
		}
		sum = 0 ;
		for( i = 0 ; i < LEN_MAX ; i ++ ) sum += p[i] ;
		for( i = 0 ; i < TIME_NUM ; i ++ ) {
			no = vs_time_top ;
			text_pos_set( 30, ( i + 1 ) * 20 + 120 ) ;
			text_put( round_time_msg[no + i] ) ;
			if( no == TIME_PAGE && i == TIME_NUM - 1 ) {
				num = *time / sum ;
				sec_put( num, 210, ( i + 1 ) * 20 + 120, 12 ) ;
			}
			else {
				num = p[no + i] ;
				num_put( num, 210, ( i + 1 ) * 20 + 120, 12 ) ;
			}
		}
	}
	else {
		vs_time_top = 0 ;
		MENU_SET( vs_mode, 1, 0, 2 )
	}
}

/* the stages: how often each is played and won, and the time it takes */
static void stg_count_draw( void )
{
	Sint32 i, num ;
	Uint32 time ;
	STG_REC *p ;

	if( book_menu.no == BOOK_MENU_STAGE ) {
		menu_main( &stg_mode ) ;
		text_put( menu_msg[book_msg[4]] ) ;
		text_pos_set( 220, 98 ) ;
		text_put( menu_msg[MSG_SPACE] ) ;
		if( stg_mode.no == 0 ) {
			p = backup[0].rec_story ;
			text_put( menu_msg[MSG_STORY] ) ;
			num = 7 ;
		}
		else if( stg_mode.no == 1 ) {
			p = backup[0].rec_time ;
			text_put( menu_msg[MSG_TIME] ) ;
			num = 8 ;
		}
		else {
			p = backup[0].rec_tag ;
			text_put( menu_msg[MSG_TAG] ) ;
			num = 5 ;
		}
		text_size_set( 7, 11 ) ;
		text_pos_set( 210, 120 ) ;
		text_put( menu_msg[stg_msg[0]] ) ;
		text_pos_set( 294, 120 ) ;
		text_put( menu_msg[stg_msg[1]] ) ;
		text_pos_set( 378, 120 ) ;
		text_put( menu_msg[stg_msg[2]] ) ;
		text_pos_set( 462, 120 ) ;
		text_put( menu_msg[stg_msg[3]] ) ;
		text_size_set( 12, 20 ) ;
		for( i = 0 ; num > i ; i ++, p ++ ) {
			text_pos_set( 100, ( i + 1 ) * 20 + 120 ) ;
			text_put( menu_msg[MSG_STAGE] ) ;
			text_put( menu_msg[MSG_SPACE] ) ;
			text_put( ( num_msg + 1 )[i] ) ;
			num_put( p->num, 210, ( i + 1 ) * 20 + 120, 12 ) ;
			num_put( p->win, 294, ( i + 1 ) * 20 + 120, 12 ) ;
			num_put( p->cont, 378, ( i + 1 ) * 20 + 120, 12 ) ;
			time = 0 ;
			if( p->num ) time = p->time / p->num ;
			frame_put( time, 462, ( i + 1 ) * 20 + 120, 12 ) ;
		}
	}
	else {
		MENU_SET( stg_mode, 1, 0, 3 )
	}
}

/* the bookkeeping cleared, once it is answered yes */
static void book_clear_draw( void )
{
	Sint32 ok ;

	text_pos_set( 466, 210 ) ;
	text_size_set( 18, 18 ) ;
	ok = confirm_main( BOOK_MENU_CLEAR, book_menu.no, confirm ) ;
	if( ok ) {
		record_init() ;
		backup_date_save() ;
	}
	text_size_set( 12, 18 ) ;
}

/* moves a menu's cursor by the lever, or the service button */
static void menu_main( MENU *p )
{
	Uint8 hit ;

	if( p->side == 0 ) {
		hit = 0 ;
		if( ( key[0].trg & KEY_DOWN ) || ( key[0].trg & KEY_SERVICE ) ) {
			p->rep = 0 ;
			hit = 1 ;
		}
		else if( ( key[0].on & KEY_DOWN ) || ( key[0].on & KEY_SERVICE ) ) {
			p->rep ++ ;
			if( p->rep >= REPEAT_TIME ) {
				p->rep = 0 ;
				hit = 1 ;
			}
		}
		if( hit ) {
			if( p->num - 1 > p->no ) p->no ++ ;
			else p->no = 0 ;
		}
		hit = 0 ;
		if( key[0].trg & KEY_UP ) {
			p->rep = 0 ;
			hit = 1 ;
		}
		else if( key[0].on & KEY_UP ) {
			p->rep ++ ;
			if( p->rep >= REPEAT_TIME ) {
				p->rep = 0 ;
				hit = 1 ;
			}
		}
		if( hit ) {
			if( p->no > 0 ) p->no -- ;
			else p->no = p->num - 1 ;
		}
	}
	else {
		hit = 0 ;
		if( ( key[0].trg & KEY_RIGHT ) || ( key[0].trg & KEY_SERVICE ) ) {
			p->rep = 0 ;
			hit = 1 ;
		}
		else if( ( key[0].on & KEY_RIGHT ) || ( key[0].trg & KEY_SERVICE ) ) {
			p->rep ++ ;
			if( p->rep >= REPEAT_TIME ) {
				p->rep = 0 ;
				hit = 1 ;
			}
		}
		if( hit ) {
			if( p->num - 1 > p->no ) p->no ++ ;
			else p->no = 0 ;
		}
		hit = 0 ;
		if( key[0].trg & KEY_LEFT ) {
			p->rep = 0 ;
			hit = 1 ;
		}
		else if( key[0].on & KEY_LEFT ) {
			p->rep ++ ;
			if( p->rep >= REPEAT_TIME ) {
				p->rep = 0 ;
				hit = 1 ;
			}
		}
		if( hit ) {
			if( p->no > 0 ) p->no -- ;
			else p->no = p->num - 1 ;
		}
	}
}

/* a value, one up or down by the lever (up and down for side 0, left and right for 1), or up by the
   test switch */
static Sint32 val_step( Sint32 side, Sint32 val )
{
	if( side == 0 ) {
		if( ( key[0].trg & KEY_DOWN ) || ( sys_key.trg & SYS_TEST ) ) val ++ ;
		if( key[0].trg & KEY_UP ) val -- ;
	}
	else {
		if( ( key[0].trg & KEY_RIGHT ) || ( sys_key.trg & SYS_TEST ) ) val ++ ;
		if( key[0].trg & KEY_LEFT ) val -- ;
	}
	return val ;
}

/* the same as menu_main but for the service button */
static void num_main( MENU *p )
{
	Uint8 hit ;

	if( p->side == 0 ) {
		hit = 0 ;
		if( key[0].trg & KEY_DOWN ) {
			p->rep = 0 ;
			hit = 1 ;
		}
		else if( key[0].on & KEY_DOWN ) {
			p->rep ++ ;
			if( p->rep >= REPEAT_TIME ) {
				p->rep = 0 ;
				hit = 1 ;
			}
		}
		if( hit ) {
			if( p->num - 1 > p->no ) p->no ++ ;
			else p->no = 0 ;
		}
		hit = 0 ;
		if( key[0].trg & KEY_UP ) {
			p->rep = 0 ;
			hit = 1 ;
		}
		else if( key[0].on & KEY_UP ) {
			p->rep ++ ;
			if( p->rep >= REPEAT_TIME ) {
				p->rep = 0 ;
				hit = 1 ;
			}
		}
		if( hit ) {
			if( p->no > 0 ) p->no -- ;
			else p->no = p->num - 1 ;
		}
	}
	else {
		hit = 0 ;
		if( key[0].trg & KEY_RIGHT ) {
			p->rep = 0 ;
			hit = 1 ;
		}
		else if( key[0].on & KEY_RIGHT ) {
			p->rep ++ ;
			if( p->rep >= REPEAT_TIME ) {
				p->rep = 0 ;
				hit = 1 ;
			}
		}
		if( hit ) {
			if( p->num - 1 > p->no ) p->no ++ ;
			else p->no = 0 ;
		}
		hit = 0 ;
		if( key[0].trg & KEY_LEFT ) {
			p->rep = 0 ;
			hit = 1 ;
		}
		else if( key[0].on & KEY_LEFT ) {
			p->rep ++ ;
			if( p->rep >= REPEAT_TIME ) {
				p->rep = 0 ;
				hit = 1 ;
			}
		}
		if( hit ) {
			if( p->no > 0 ) p->no -- ;
			else p->no = p->num - 1 ;
		}
	}
}

/* before an item is written: the cursor if it is on it */
static void item_put( Uint8 no, Uint8 i, Uint8 kind )
{
	Float x, y, w, h ;
	char s[2] ;

	s[0] = 0x82 ;		/* the mark before the item picked */
	s[1] = 0 ;
	switch( kind ) {
	case ITEM_MAIN:
		x = 200.0f ;
		y = i * 18 + 120 ;
		w = 40.0f ;
		h = 2.0f ;
		break ;
	case ITEM_GAME:
		x = 200.0f ;
		y = i * 18 + 120 ;
		w = 45.0f ;
		h = 2.0f ;
		break ;
	case ITEM_SOUND:
		x = 124.0f ;
		y = i * 18 + 120 ;
		w = 62.0f ;
		h = 2.4f ;
		break ;
	case ITEM_RANK:
		x = 124.0f ;
		y = i * 18 + 120 ;
		w = 58.0f ;
		h = 2.4f ;
		break ;
	case ITEM_BOOK:
		x = 160.0f ;
		y = i * 18 + 120 ;
		w = 58.0f ;
		h = 2.4f ;
		break ;
	case ITEM_MODE:
		x = 40.0f ;
		y = i * 18 + 120 ;
		w = 34.0f ;
		h = 2.4f ;
		break ;
	case ITEM_SET:
		x = 20.0f ;
		y = i * 20 + 120 ;
		w = 80.0f ;
		h = 2.4f ;
		break ;
	case 8:		/* none is asked for */
		x = 340.0f ;
		y = i * 18 + 120 ;
		w = 20.0f ;
		h = 2.4f ;
		break ;
	}
	if( i == no ) {
		text_put( s ) ;
		cursor_put( 1, x, y, w, h ) ;
	}
	else text_put( menu_msg[MSG_SPACE] ) ;
}

/* the bar behind an item: red while on, else grey */
static void cursor_put( Sint32 on, Float x, Float y, Float w, Float h )
{
	if( on == 0 ) {
		nlObjPutSetFadeColor( 0.5f, 0.5f, 0.5f ) ;
		cursor_off.x = x ;
		cursor_off.y = y ;
		cursor_off.sx = w ;
		cursor_off.sy = h ;
		nlSprPut( &cursor_off ) ;
	}
	else {
		nlObjPutSetFadeColor( cursor_red + 0.4f, 0.0f, 0.0f ) ;
		cursor.x = x ;
		cursor.y = y ;
		cursor.sx = w ;
		cursor.sy = h ;
		nlSprPut( &cursor ) ;
	}
}

/* the fighters from the one most picked */
static void chr_use_draw( void )
{
	Sint32 i, j ;
	Uint32 use[2][CHR_NUM], tmp[2] ;

	for( i = 0 ; i < CHR_NUM ; i ++ ) {
		use[USE_NUM][i] = backup[0].use_chr[i] ;
		use[USE_NO][i] = i ;
		if( use[USE_NUM][i] > COUNT_MAX ) use[USE_NUM][i] = COUNT_MAX ;
	}
	for( i = 0 ; i < CHR_NUM ; i ++ ) {
		for( j = i + 1 ; j < CHR_NUM ; j ++ ) {
			if( use[USE_NUM][i] <= use[USE_NUM][j] ) {
				tmp[USE_NUM] = use[USE_NUM][i] ;
				tmp[USE_NO] = use[USE_NO][i] ;
				use[USE_NUM][i] = use[USE_NUM][j] ;
				use[USE_NO][i] = use[USE_NO][j] ;
				use[USE_NUM][j] = tmp[USE_NUM] ;
				use[USE_NO][j] = tmp[USE_NO] ;
			}
		}
	}
	text_put( menu_msg[rank_msg[2]] ) ;
	text_size_set( 12, 22 ) ;
	text_pos_set( 30, 120 ) ;
	text_put( menu_msg[MSG_SINGLE] ) ;
	for( i = 0 ; i < CHR_NUM ; i ++ ) {
		text_pos_set( 30, i * 22 + 142 ) ;
		text_put( menu_msg[MSG_CHR + use[USE_NO][i]] ) ;
		num_put( use[USE_NUM][i], 270, i * 22 + 142, 12 ) ;
	}
}

/* and the tag teams, a page of them */
static void pair_use_draw( void )
{
	Sint32 i, j ;
	Uint32 use[2][PAIR_NUM], tmp[2] ;

	for( i = 0 ; i < PAIR_NUM ; i ++ ) {
		use[USE_NUM][i] = backup[0].use_team[i] ;
		use[USE_NO][i] = i ;
		if( use[USE_NUM][i] > COUNT_MAX ) use[USE_NUM][i] = COUNT_MAX ;
	}
	for( i = 0 ; i < PAIR_NUM ; i ++ ) {
		for( j = i + 1 ; j < PAIR_NUM ; j ++ ) {
			if( use[USE_NUM][i] <= use[USE_NUM][j] ) {
				tmp[USE_NUM] = use[USE_NUM][i] ;
				tmp[USE_NO] = use[USE_NO][i] ;
				use[USE_NUM][i] = use[USE_NUM][j] ;
				use[USE_NO][i] = use[USE_NO][j] ;
				use[USE_NUM][j] = tmp[USE_NUM] ;
				use[USE_NO][j] = tmp[USE_NO] ;
			}
		}
	}
	text_put( menu_msg[rank_msg[2]] ) ;
	text_size_set( 12, 22 ) ;
	text_pos_set( 30, 120 ) ;
	text_put( menu_msg[MSG_TAG] ) ;
	text_put( menu_msg[MSG_SPACE] ) ;
	text_put( num_msg[use_no.no] ) ;
	for( i = 0 ; i < PAIR_PAGE ; i ++ ) {
		text_pos_set( 30, ( i + 1 ) * 22 + 120 ) ;
		j = ( use_no.no - 1 ) * PAIR_PAGE + i ;
		text_put( menu_msg[MSG_PAIR + use[USE_NO][j]] ) ;
		num_put( use[USE_NUM][j], 270, ( i + 1 ) * 22 + 120, 12 ) ;
	}
}

/* how often each fighter wins, in all and against each other, and their order by it */
static void rate_calc( void )
{
	Sint32 i, j, k ;
	CHR_RATE tmp ;
	WIN_RATE tmp2 ;

	for( i = 0 ; i < CHR_NUM ; i ++ ) {
		chr_rate[i].chr = i ;
		chr_rate[i].rate = 0 ;
		chr_rate[i].num = 0 ;
		chr_rate[i].win = 0 ;
		chr_rate[i].lose = 0 ;
	}
	for( i = 0 ; i < CHR_NUM ; i ++ ) {
		for( j = 0 ; j < CHR_NUM ; j ++ ) {
			chr_rate[i].win += backup[0].win_chr[i][j] ;
			chr_rate[i].lose += backup[0].win_chr[j][i] ;
			chr_rate[i].vs[j].chr = j ;
			chr_rate[i].vs[j].win = backup[0].win_chr[i][j] ;
			chr_rate[i].vs[j].lose = backup[0].win_chr[j][i] ;
			chr_rate[i].vs[j].num = backup[0].win_chr[i][j] + backup[0].win_chr[j][i] ;
			if( chr_rate[i].vs[j].num == 0 ) chr_rate[i].vs[j].rate = 0 ;
			else chr_rate[i].vs[j].rate = chr_rate[i].vs[j].win * 100 / chr_rate[i].vs[j].num ;
			if( chr_rate[i].vs[j].win > COUNT_MAX ) chr_rate[i].vs[j].win = COUNT_MAX ;
			if( chr_rate[i].vs[j].lose > COUNT_MAX ) chr_rate[i].vs[j].lose = COUNT_MAX ;
			if( chr_rate[i].vs[j].num > COUNT_MAX ) chr_rate[i].vs[j].num = COUNT_MAX ;
		}
		chr_rate[i].num = chr_rate[i].win + chr_rate[i].lose ;
		if( chr_rate[i].num == 0 ) chr_rate[i].rate = 0 ;
		else chr_rate[i].rate = chr_rate[i].win * 100 / chr_rate[i].num ;
		if( chr_rate[i].win > COUNT_MAX ) chr_rate[i].win = COUNT_MAX ;
		if( chr_rate[i].lose > COUNT_MAX ) chr_rate[i].lose = COUNT_MAX ;
		if( chr_rate[i].num > COUNT_MAX ) chr_rate[i].num = COUNT_MAX ;
	}
	for( i = 0 ; i < CHR_NUM ; i ++ ) {
		for( j = i + 1 ; j < CHR_NUM ; j ++ ) {
			if( chr_rate[i].rate < chr_rate[j].rate || ( chr_rate[i].rate == chr_rate[j].rate && chr_rate[i].num < chr_rate[j].num ) ) {
				tmp = chr_rate[i] ;
				chr_rate[i] = chr_rate[j] ;
				chr_rate[j] = tmp ;
			}
		}
		for( j = 0 ; j < CHR_NUM ; j ++ ) {
			for( k = j + 1 ; k < CHR_NUM ; k ++ ) {
				if( chr_rate[i].vs[j].rate < chr_rate[i].vs[k].rate || ( chr_rate[i].vs[j].rate == chr_rate[i].vs[k].rate && chr_rate[i].vs[j].num < chr_rate[i].vs[k].num ) ) {
					tmp2 = chr_rate[i].vs[j] ;
					chr_rate[i].vs[j] = chr_rate[i].vs[k] ;
					chr_rate[i].vs[k] = tmp2 ;
				}
			}
		}
	}
}

/* every fighter's wins against all the others, from the one that wins most */
static void rate_all_draw( void )
{
	Sint32 i ;
	char s[2] = "%" ;

	for( i = 0 ; i < CHR_NUM ; i ++ ) {
		text_pos_set( 30, i * 22 + 142 ) ;
		text_put( chr_msg[chr_rate[i].chr] ) ;
		num_put( chr_rate[i].rate, 210, i * 22 + 142, 12 ) ;
		text_put( &s[0] ) ;
		num_put( chr_rate[i].num, 390, i * 22 + 142, 12 ) ;
		num_put( chr_rate[i].win, 510, i * 22 + 142, 12 ) ;
	}
}

/* the wins of the fighter in place no against each of the others */
static void rate_chr_draw( Sint32 no )
{
	Sint32 i ;
	char s[2] = "%" ;

	for( i = 0 ; i < CHR_NUM ; i ++ ) {
		text_pos_set( 30, i * 22 + 142 ) ;
		text_put( chr_msg[chr_rate[no].vs[i].chr] ) ;
		num_put( chr_rate[no].vs[i].rate, 210, i * 22 + 142, 12 ) ;
		text_put( &s[0] ) ;
		num_put( chr_rate[no].vs[i].num, 390, i * 22 + 142, 12 ) ;
		num_put( chr_rate[no].vs[i].win, 510, i * 22 + 142, 12 ) ;
	}
}

/* the tag teams from the one that wins most, a page of them */
static void rate_pair_draw( Sint32 page )
{
	Sint32 i, j ;
	Uint32 use[4][PAIR_NUM], tmp[4] ;
	char s[2] = "%" ;

	for( i = 0 ; i < PAIR_NUM ; i ++ ) {
		use[TEAM_WIN][i] = backup[0].team_win[i] ;
		use[TEAM_NUM][i] = backup[0].team_num[i] ;
		if( use[TEAM_NUM][i] ) use[TEAM_RATE][i] = use[TEAM_WIN][i] * 100 / use[TEAM_NUM][i] ;
		else use[TEAM_RATE][i] = 0 ;
		use[TEAM_NO][i] = i ;
		if( use[TEAM_WIN][i] > COUNT_MAX ) use[TEAM_WIN][i] = COUNT_MAX ;
		if( use[TEAM_NUM][i] > COUNT_MAX ) use[TEAM_NUM][i] = COUNT_MAX ;
	}
	for( i = 0 ; i < PAIR_NUM ; i ++ ) {
		for( j = i + 1 ; j < PAIR_NUM ; j ++ ) {
			if( use[TEAM_RATE][i] < use[TEAM_RATE][j] || ( use[TEAM_RATE][i] == use[TEAM_RATE][j] && use[TEAM_NUM][i] < use[TEAM_NUM][j] ) ) {
				tmp[TEAM_WIN] = use[TEAM_WIN][i] ;
				tmp[TEAM_NUM] = use[TEAM_NUM][i] ;
				tmp[TEAM_RATE] = use[TEAM_RATE][i] ;
				tmp[TEAM_NO] = use[TEAM_NO][i] ;
				use[TEAM_WIN][i] = use[TEAM_WIN][j] ;
				use[TEAM_NUM][i] = use[TEAM_NUM][j] ;
				use[TEAM_RATE][i] = use[TEAM_RATE][j] ;
				use[TEAM_NO][i] = use[TEAM_NO][j] ;
				use[TEAM_WIN][j] = tmp[TEAM_WIN] ;
				use[TEAM_NUM][j] = tmp[TEAM_NUM] ;
				use[TEAM_RATE][j] = tmp[TEAM_RATE] ;
				use[TEAM_NO][j] = tmp[TEAM_NO] ;
			}
		}
	}
	for( i = 0 ; i < PAIR_PAGE ; i ++ ) {
		j = page * PAIR_PAGE + i ;
		text_pos_set( 30, i * 22 + 142 ) ;
		text_size_set( 8, 22 ) ;
		text_put( menu_msg[MSG_PAIR + use[TEAM_NO][j]] ) ;
		text_size_set( 12, 22 ) ;
		num_put( use[TEAM_RATE][j], 210, i * 22 + 142, 12 ) ;
		text_put( &s[0] ) ;
		num_put( use[TEAM_NUM][j], 390, i * 22 + 142, 12 ) ;
		num_put( use[TEAM_WIN][j], 510, i * 22 + 142, 12 ) ;
	}
}

/* a number of four figures, w apart, without its first noughts */
static void num_put( Uint32 num, Sint32 x, Sint32 y, Sint32 w )
{
	Uint8 on ;
	Uint32 rest, n1000, n100, n10 ;

	on = 0 ;
	rest = num ;
	n1000 = rest / 1000 ;
	rest = rest % 1000 ;
	n100 = rest / 100 ;
	rest = rest % 100 ;
	n10 = rest / 10 ;
	rest = rest % 10 ;
	text_pos_set( x, y ) ;
	if( n1000 ) {
		on = 1 ;
		text_put( num_msg[n1000] ) ;
	}
	else text_put( menu_msg[MSG_SPACE] ) ;
	text_pos_set( x + w, y ) ;
	if( n100 || on ) {
		on = 1 ;
		text_put( num_msg[n100] ) ;
	}
	else text_put( menu_msg[MSG_SPACE] ) ;
	text_pos_set( x + w * 2, y ) ;
	if( n10 || on ) text_put( num_msg[n10] ) ;
	else text_put( menu_msg[MSG_SPACE] ) ;
	text_pos_set( x + w * 3, y ) ;
	text_put( num_msg[rest] ) ;
}

/* a time in seconds: days, hours, minutes and seconds */
static void sec_put( Uint32 time, Sint32 x, Sint32 y, Sint32 w )
{
	Uint32 rest, day, hour, min, n10, n1 ;

	day = time / 86400 ;
	if( day > 99 ) day = 99 ;
	rest = time % 86400 ;
	hour = rest / 3600 ;
	rest = rest % 3600 ;
	min = rest / 60 ;
	rest = rest % 60 ;
	n10 = day / 10 ;
	n1 = day % 10 ;
	text_pos_set( x, y ) ;
	text_put( num_msg[n10] ) ;
	text_pos_set( x + w, y ) ;
	text_put( num_msg[n1] ) ;
	text_pos_set( x + w * 2, y ) ;
	text_put( menu_msg[MSG_BAR] ) ;
	n10 = hour / 10 ;
	n1 = hour % 10 ;
	text_pos_set( x + w * 3, y ) ;
	text_put( num_msg[n10] ) ;
	text_pos_set( x + w * 4, y ) ;
	text_put( num_msg[n1] ) ;
	text_pos_set( x + w * 5, y ) ;
	text_put( menu_msg[MSG_BAR] ) ;
	n10 = min / 10 ;
	n1 = min % 10 ;
	text_pos_set( x + w * 6, y ) ;
	text_put( num_msg[n10] ) ;
	text_pos_set( x + w * 7, y ) ;
	text_put( num_msg[n1] ) ;
	text_pos_set( x + w * 8, y ) ;
	text_put( menu_msg[MSG_BAR] ) ;
	n10 = rest / 10 ;
	n1 = rest % 10 ;
	text_pos_set( x + w * 9, y ) ;
	text_put( num_msg[n10] ) ;
	text_pos_set( x + w * 10, y ) ;
	text_put( num_msg[n1] ) ;
}

/* a time in frames: minutes, seconds and hundredths */
static void frame_put( Uint32 time, Sint32 x, Sint32 y, Sint32 w )
{
	Uint32 rest, min, sec, dec ;

	min = time / 3600 ;
	rest = time % 3600 ;
	sec = rest / 60 ;
	dec = nlRoundUp( ( Float )( rest % 60 ) * 1.6666666f ) ;
	text_pos_set( x, y ) ;
	text_put( num_msg[min / 10] ) ;
	text_put( num_msg[min % 10] ) ;
	text_put( menu_msg[MSG_BAR] ) ;
	text_put( num_msg[sec / 10] ) ;
	text_put( num_msg[sec % 10] ) ;
	text_put( menu_msg[MSG_BAR] ) ;
	text_put( num_msg[dec / 10] ) ;
	text_put( num_msg[dec % 10] ) ;
}

/* num in hundredths of all */
static void rate_put( Uint32 num, Uint32 all, Sint32 x, Sint32 y, Sint32 w )
{
	Sint32 rate, n100, n10 ;
	Uint8 on ;

	on = 0 ;
	rate = 0 ;
	if( all ) rate = num * 100 / all ;
	n100 = rate / 100 ;
	rate = rate % 100 ;
	n10 = rate / 10 ;
	rate = rate % 10 ;
	text_pos_set( x, y ) ;
	if( n100 ) {
		on = 1 ;
		text_put( num_msg[n100] ) ;
	}
	else text_put( menu_msg[MSG_SPACE] ) ;
	text_pos_set( x + w, y ) ;
	if( n10 || on ) text_put( num_msg[n10] ) ;
	else text_put( menu_msg[MSG_SPACE] ) ;
	text_pos_set( x + w * 2, y ) ;
	text_put( num_msg[rate] ) ;
}

/* asks no or yes while the cursor is on item no: 1 once it is yes */
static Sint32 confirm_main( Uint8 no, Uint8 sel, Uint8 *p )
{
	Sint32 ok ;

	ok = 0 ;
	if( no != sel ) {
		p[0] = 0 ;
		p[1] = 0 ;
	}
	else {
		if( ( key[0].trg & KEY_LEFT ) || ( key[0].trg & KEY_RIGHT ) ) p[1] ^= 1 ;
		else if( KEY_OK() ) {
			if( p[1] == 0 ) {
				p[0] = 0 ;
				p[1] = 0 ;
				ok = 0 ;
			}
			else {
				p[0] = 1 ;
				ok = 1 ;
			}
		}
	}
	if( p[1] == 0 ) {
		text_color_set( COL_ON ) ;
		text_put( menu_msg[MSG_NO] ) ;
		text_put( menu_msg[MSG_SPACE] ) ;
		text_color_set( COL_OFF ) ;
		text_put( menu_msg[MSG_YES] ) ;
	}
	else {
		text_color_set( COL_OFF ) ;
		text_put( menu_msg[MSG_NO] ) ;
		text_put( menu_msg[MSG_SPACE] ) ;
		text_color_set( COL_ON ) ;
		text_put( menu_msg[MSG_YES] ) ;
	}
	text_color_set( COL_TEXT ) ;
	return ok ;
}

/* the colours of the back and the cursor, which come and go */
static void back_color_main( void )
{
	if( back_r == 0 ) {
		back_r_col = ( back_r_col << 8 ) & 0xFFFFFF ;
		if( back_r_col == 0 ) back_r_col = 1 ;
		back_r_dir = 1 ;
	}
	if( back_g == 0 ) {
		back_g_col = ( back_g_col << 8 ) & 0xFFFFFF ;
		if( back_g_col == 0 ) back_g_col = 1 ;
		back_g_dir = 1 ;
	}
	if( back_b == 0 ) {
		back_b_col = ( back_b_col << 8 ) & 0xFFFFFF ;
		if( back_b_col == 0 ) back_b_col = 1 ;
		back_b_dir = 1 ;
	}
	if( back_r_dir == 0 ) back_r -- ;
	else {
		back_r ++ ;
		if( back_r >= 128 ) back_r_dir = 0 ;
	}
	if( back_g_dir == 0 ) back_g -- ;
	else {
		back_g ++ ;
		if( back_g >= 128 ) back_g_dir = 0 ;
	}
	if( back_b_dir == 0 ) back_b -- ;
	else {
		back_b ++ ;
		if( back_b >= 128 ) back_b_dir = 0 ;
	}
	nlSetBackColor( back_r * back_r_col, back_g * back_g_col, back_b * back_b_col ) ;
	if( cursor_dir == 0 ) {
		cursor_red -= 0.005f ;
		if( 0.0f >= cursor_red ) cursor_dir = 1 ;
	}
	else {
		cursor_red += 0.005f ;
		if( 0.4f <= cursor_red ) cursor_dir = 0 ;
	}
}

/* the names that open a mode: the number of the one entered, 0 if it's none or the mode is open. The first,
   time attack's, isn't looked for */
Sint32 secret_name_ck( char *name )
{
	Sint32 i, j, ret ;
	Sint32 ok[4] ;

	ret = 0 ;
	for( i = 1 ; i < 3 ; i ++ ) {
		ok[i] = 1 ;
		for( j = 0 ; j < 9 ; j ++ ) {
			if( secret_name[i][j] != name[j] ) ok[i] = 0 ;
		}
		if( ok[i] == 1 ) {
			ret = i + 1 ;
			if( i == SECRET_TIME ) {
				if( backup[0].open_time ) ret = 0 ;
				else backup[0].open_time = 1 ;
			}
			else if( i == SECRET_TAG ) {
				if( backup[0].open_tag ) ret = 0 ;
				else backup[0].open_tag = 1 ;
			}
			else if( i == SECRET_SURV ) {
				if( backup[0].open_surv ) ret = 0 ;
				else backup[0].open_surv = 1 ;
			}
		}
	}
	if( ret ) backup_date_save() ;
	return ret ;
}

/* the same for the name after no */
Sint32 secret_name_ck_one( char *name, Uint8 no )
{
	Sint32 i, ok, ret ;

	no += 1 ;
	ret = 0 ;
	ok = 1 ;
	for( i = 0 ; i < 9 ; i ++ ) {
		if( secret_name[no][i] != name[i] ) ok = 0 ;
	}
	if( ok == 1 ) {
		ret = no + 1 ;
		if( no == SECRET_TIME ) {
			if( backup[0].open_time ) ret = 0 ;
			else backup[0].open_time = 1 ;
		}
		else if( no == SECRET_TAG ) {
			if( backup[0].open_tag ) ret = 0 ;
			else backup[0].open_tag = 1 ;
		}
		else if( no == SECRET_SURV ) {
			if( backup[0].open_surv ) ret = 0 ;
			else backup[0].open_surv = 1 ;
		}
	}
	return ret ;
}
