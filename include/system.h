/* The system (main.c): start-up, the frame loop, the vertical blank, the controls and the
   backup's load; the frame counts and the work every module shares. */
#ifndef SYSTEM_H
#define SYSTEM_H

#include "types.h"
#include "backup.h"

/* the settings, by the BACKUP field each one is */
enum {
	SET_STORY_LEVEL,		/* 0: level_story */
	SET_TIME_LEVEL,			/* 1: level_time */
	SET_TAG_LEVEL,			/* 2: level_tag */
	SET_SURV_LEVEL,			/* 3: level_surv */
	SET_STORY_LIFE_FREE,	/* 4: life_free_story */
	SET_TIME_LIFE,			/* 5: life_time */
	SET_TAG_LIFE,			/* 6: life_tag */
	SET_SURV_LIFE,			/* 7: life_surv */
	SET_VS_LIFE,			/* 8: life_vs */
	SET_VS_TIME,			/* 9: time_vs */
	SET_UNK_10,				/* 10: unk_0011 */
	SET_TIME_TIME,			/* 11: time_time */
	SET_SURV_TIME,			/* 12: time_surv */
	SET_STORY_POINT,		/* 13: point_story */
	SET_VS_POINT,			/* 14: point_vs */
	SET_TAG_POINT,			/* 15: point_tag */
	SET_UNK_16,				/* 16: unk_0A8B */
	SET_TIME_POINT,			/* 17: point_time */
	SET_UNK_18,				/* 18: unk_0A8D */
	SET_CONT_SEL,			/* 19: cont_sel */
	SET_VS_STAGE,			/* 20: vs_stage */
	SET_VS_FINISH,			/* 21: vs_finish */
	SET_TITLE_VOICE,		/* 22: title_voice */
	SET_UNK_23,				/* 23: unk_001D */
	SET_UNK_24,				/* 24: unk_001E */
	SET_UNK_25,				/* 25: unk_001F */
	SET_NATION,				/* 26: nation */
	SET_OPEN_STORY,			/* 27: open_story */
	SET_OPEN_TIME,			/* 28: open_time */
	SET_OPEN_TAG,			/* 29: open_tag */
	SET_OPEN_SURV,			/* 30: open_surv */
	SET_STORY_LIFE,			/* 31: life_story */
	SET_SPEAKER,			/* 32: speaker */
	SET_BGM_VOL,			/* 33: bgm_vol */
	SET_SE_VOL,				/* 34: se_vol */
	SET_VOICE_VOL,			/* 35: voice_vol */
	SET_SYS_VOL,			/* 36: sys_vol */
	SET_UNK_37,				/* 37: unk_001B */
	SET_UNK_38,				/* 38: unk_16BD */
	SET_UNK_39				/* 39: unk_0014 */
};

/* a setting's range and its default, in setting_tbl */
#define SETTING_MAX	40
#define SET_MIN		0
#define SET_MAX		1
#define SET_DEF		2

/* the country, and with it the language: BACKUP.nation, SYS_INFO.country */
#define NATION_JAPAN	0
#define NATION_USA		1
#define NATION_EXPORT	2

/* the system's information (nlaGetSystemFlag) */
typedef struct SYS_INFO {
	Sint32	country;		/* 00: NATION_ */
	Sint32	adv_sound;		/* 04: 1 lets the sounds play in the attract mode */
	Sint32	unk_08;			/* 08: the monitor's way up; not read */
	Sint32	display;		/* 0c: the picture's rate: 0 calls for nlInitLibrary's mode 9 */
} SYS_INFO;

/* a coin chute's count */
typedef struct CREDIT_SLOT {
	Uint32	credit;			/* 0: credits */
	Sint32	coin;			/* 4: coins towards the next */
	Uint32	rate;			/* 8: the coins that make a credit */
	Sint32	status;			/* c: CREDIT_ */
} CREDIT_SLOT;

/* no credit, some but not enough, and enough to start */
enum {
	CREDIT_NONE, CREDIT_SOME, CREDIT_READY
};

/* CREDIT.chute_type: one slot for both players, or one each */
#define CHUTE_COMMON	0
#define CHUTE_EACH		1

/* CREDIT.cost: what a start and a continue cost: in story, in tag, and in the modes with no cost of their own */
enum {
	COST_START, COST_CONTINUE,
	COST_STORY_START, COST_STORY_CONTINUE,
	COST_TAG_START, COST_TAG_CONTINUE,
	COST_MAX
};

/* the credits: the coin library's work (nlaGetCreditData) and the costs */
typedef struct CREDIT {
	CREDIT_SLOT slot[2];		/* 00: one for both players, or each player's */
	Uint8	unk_20[0x20];
	Sint32	free_play;		/* 40 */
	Sint32	chute_type;		/* 44: CHUTE_ */
	Sint32	unk_48;
	Uint32	cost[COST_MAX];	/* 4c */
	Uint8	unk_64[8];
} CREDIT;

/* of the shared work (work.c) */
extern Sint32 best_stage_time[BEST_MAX][REC_STG_MAX] ;		/* as BACKUP.best_stage_time */
extern BACKUP backup[1];		/* as the backup memory holds it */
extern Uint32 stage_time[STAGE_TIME_MAX];	/* kept in the backup with the best time */

/* main.c's work, in its order */
extern CREDIT credit;
extern Sint32 cpu_wait;			/* wait each frame till the CPU's count reaches 16000 */
extern SYS_INFO *sys_info;
extern Uint32 frame_cnt;		/* counts the frames */
extern Uint32 sec_vsync;		/* vertical blanks into this second */
extern Uint32 play_sec;			/* seconds since the start */
extern Sint32 key_num;			/* players read */
extern Sint32 coin_num;
extern Sint32 analog_num;
extern Sint32 key_board;		/* the I/O board read */
extern Sint32 key_bytes;		/* the bytes a player's switches take; never read */
extern Sint32 jvs_ofs;
extern Sint32 frame_over;		/* the last frame ran over: drawing is skipped */
extern Sint32 unk_0C217E88;		/* always 0: where nlaGetBackupData is told to copy to */
extern Uint32 backup_size;
extern Sint32 backup_stat;
extern Sint32 rand_seed;
extern volatile Uint32 vsync_cnt;	/* counts the vertical blanks */
extern volatile Sint32 vsync_cnt2;
extern volatile Sint32 vsync_fog;	/* the vertical blank sets the fog and palette */
extern Sint32 palette_busy;		/* 1 while a stage writes the palette */

extern Sint32 backup_error;		/* -1: the backup could not be read */

extern void back_color_cycle( void ) ;
extern void backup_date_save( void ) ;
extern void backup_write( void *p ) ;

/* the SH4 instructions print_swap and the like swap in */
#define OP_RTS		0x000B
#define OP_NOP		0x0009

#endif
