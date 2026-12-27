/* What the backup memory holds: the settings, the records and the counts. */
#ifndef BACKUP_H
#define BACKUP_H

#include "types.h"

/* a date and time in the backup */
typedef struct DATE {
	Uint16	year;		/* 0 */
	Uint8	month;		/* 2 */
	Uint8	day;		/* 3 */
	Uint8	hour;		/* 4 */
	Uint8	min;		/* 5 */
	Uint8	sec;		/* 6 */
	Uint8	wday;		/* 7 */
} DATE;

/* a record in the rankings: a score or time, the character and the name entered */
typedef struct RANK {
	Uint32	score;			/* 00 */
	Uint8	chr;			/* 04 */
	char	name[19];		/* 05 */
} RANK;

/* a record of a tag team: its two characters */
typedef struct RANK_TAG {
	Uint32	score;			/* 00 */
	Uint8	chr[2];			/* 04 */
	char	name[18];		/* 06 */
} RANK_TAG;

/* a record of survival: the rounds won */
typedef struct RANK_SURV {
	Uint32	score;			/* 00 */
	Uint8	win;			/* 04 */
	Uint8	chr;			/* 05 */
	char	name[18];		/* 06 */
} RANK_SURV;

/* a stage's record in a mode */
typedef struct STG_REC {
	Uint32	num;			/* 0: games played there */
	Uint32	win;			/* 4 */
	Uint32	cont;			/* 8: games continued */
	Uint32	time;			/* c */
} STG_REC;

#define RANK_MAX	10
#define TAG_PAIR_MAX	66		/* the pairs of the twelve fighters a tag team can have */
#define REC_CHR_MAX	13		/* the fighters counted (chr_sel_no) */
#define REC_STG_MAX	13		/* a mode's stages */
#define LEN_MAX		21		/* how long play took, in steps of LEN_UNIT or VS_LEN_UNIT; the last is all those over it */
#define LEN_UNIT	30		/* seconds: a step for a game against the computer (len_story to len_surv), */
#define VS_LEN_UNIT	10		/* and for a versus match (len_vs, len_vs_tag) */

/* best_stage_time's modes */
enum {
	BEST_TIME, BEST_STORY, BEST_TAG, BEST_MAX
};

/* the backup: the cabinet's settings and records, kept in the backup memory. The settings
   (SETTING_MAX of them, setting_tbl) are bytes here and there. */
typedef struct BACKUP {
	Uint8	unk_0000;
	Uint8	open_story;		/* 01: a mode is open (settings 27..30): */
	Uint8	open_tag;		/* 02: a secret name opens these three */
	Uint8	open_time;
	Uint8	open_surv;
	Uint8	unk_0005;
	Uint8	level_story;	/* 06: the computer's level (settings 0..3) */
	Uint8	level_time;
	Uint8	level_tag;
	Uint8	level_surv;
	Uint8	unk_000A[4];
	Uint8	cont_sel;		/* 0e: a fighter can be chosen at a continue (19) */
	Uint8	unk_000F;
	Uint8	time_vs;		/* 10: a round's time (9..12) */
	Uint8	unk_0011;		/* 11: setting 10; not read */
	Uint8	time_time;
	Uint8	time_surv;
	Uint8	unk_0014;		/* 14: setting 39; not read */
	Uint8	unk_0015;
	Uint8	speaker;		/* 16: stereo or mono (32) */
	Sint8	bgm_vol;		/* 17: the music's volume (setting 33) */
	Sint8	se_vol;			/* 18: the effects' (34) */
	Sint8	voice_vol;		/* 19: the fighters' voices' (35) */
	Sint8	sys_vol;		/* 1a: the system voice's (36) */
	Uint8	unk_001B;		/* 1b: setting 37; not read */
	Uint8	title_voice;	/* 1c: the title is spoken (22) */
	Uint8	unk_001D;		/* 1d: settings 23 to 25; not read */
	Uint8	unk_001E;
	Uint8	unk_001F;
	Uint8	unk_0020[0x10];
	RANK	rank_time_att[RANK_MAX];	/* 030: time attack's */
	RANK_TAG rank_tag[RANK_MAX];	/* 120 */
	RANK	rank_b[RANK_MAX];	/* 210: set when the backup is made, not read */
	RANK_SURV rank_surv[RANK_MAX];	/* 300 */
	Uint32	use_chr[REC_CHR_MAX];	/* 3f0: how often each fighter was used */
	Uint32	use_team[TAG_PAIR_MAX];	/* 424: and each team */
	Sint32	sec_all;			/* 52c: seconds played in all */
	Sint32	best_stage_time[BEST_MAX][REC_STG_MAX];	/* 530: the stages' times in the best time attack; story's and tag's only the first ones */
	Uint32	win_chr[REC_CHR_MAX][REC_CHR_MAX];	/* 5cc: versus wins, [winner][loser] */
	Uint32	team_win[TAG_PAIR_MAX];	/* 870: a team's versus wins */
	Uint32	team_num[TAG_PAIR_MAX];	/* 978: and games */
	Uint8	life_free_story;	/* a80: story: life runs out or not (4) */
	Uint8	life_vs;		/* a81: how much life: versus (8) */
	Uint8	life_time;		/* a82: (5) */
	Uint8	unk_0A83;
	Uint8	life_tag;		/* a84: (6) */
	Uint8	unk_0A85;
	Uint8	life_surv;		/* a86: (7) */
	Uint8	unk_0A87;
	Uint8	point_story;	/* a88: rounds to win: story (13), */
	Uint8	point_vs;		/* a89: rounds to win (14) */
	Uint8	point_tag;		/* a8a: (15) */
	Uint8	unk_0A8B;		/* a8b: setting 16; not read */
	Uint8	point_time;		/* a8c: (17) */
	Uint8	unk_0A8D;		/* a8d: setting 18; not read */
	Uint8	unk_0A8E[2];
	Uint8	vs_finish;		/* a90: how a versus game ends (21) */
	Uint8	nation;			/* a91: the language (26, NATION_) */
	Uint8	unk_0A92[2];
	Uint32	cnt_story;		/* a94: games played, against the computer and then versus */
	Uint32	cnt_story_vs;
	Uint32	cnt_tag;
	Uint32	cnt_tag_vs;
	Uint32	cnt_time;
	Uint32	cnt_time_vs;	/* no menu shows this */
	Uint32	cnt_surv;
	Uint32	cnt_surv_vs;	/* nor this */
	Uint32	sec_story;		/* ab4: seconds played, the same */
	Uint32	sec_story_vs;
	Uint32	sec_tag;
	Uint32	sec_tag_vs;
	Uint32	sec_time;
	Uint32	sec_time_vs;
	Uint32	sec_surv;
	Uint32	sec_surv_vs;
	Uint32	credit_story;	/* ad4: credits used: story, */
	Uint32	credit_time;	/* ad8: time attack and versus, */
	Uint32	credit_tag;		/* adc: tag, */
	Uint32	credit_surv;	/* ae0: survival */
	Uint32	unk_0AE4;		/* ae4: these two only ever cleared */
	Uint32	unk_0AE8;
	Uint32	cnt_service;	/* aec: credits given without a coin */
	Uint8	unk_0AF0[0xB0C - 0xAF0];
	Uint32	len_story[LEN_MAX];	/* b0c: how many games took how long */
	Uint32	len_tag[LEN_MAX];	/* b60 */
	Uint32	len_time[LEN_MAX];	/* bb4 */
	Uint32	len_surv[LEN_MAX];	/* c08 */
	Uint32	len_vs[LEN_MAX];	/* c5c: versus matches */
	Uint32	len_vs_tag[LEN_MAX];	/* cb0 */
	Sint32	unk_0D04[LEN_MAX];	/* d04: these two only ever cleared */
	Sint32	unk_0D58[LEN_MAX];	/* d58 */
	Uint32	len_sec_story;	/* dac: what the games counted in each spread took, in seconds */
	Uint32	len_sec_tag;
	Uint32	len_sec_time;
	Uint32	len_sec_surv;
	Uint32	len_sec_vs;
	Uint32	len_sec_vs_tag;
	Uint32	unk_0DC4;		/* dc4: these two only ever cleared */
	Uint32	unk_0DC8;
	STG_REC	rec_story[REC_STG_MAX];	/* dcc: the stages' records */
	STG_REC	rec_tag[REC_STG_MAX];	/* e9c */
	STG_REC	rec_time[REC_STG_MAX];	/* f6c */
	STG_REC	rec_surv[REC_STG_MAX];	/* 103c: record_init leaves it */
	Uint8	unk_110C[0x166C - 0x110C];
	Uint8	unk_166C[REC_CHR_MAX];	/* 166c: these two only ever cleared */
	Uint8	unk_1679[TAG_PAIR_MAX];	/* 1679 */
	Uint8	vs_stage;		/* 16bb: how versus picks a stage (20) */
	Uint8	unk_16BC;
	Uint8	unk_16BD;		/* 16bd: setting 38; not read */
	Uint8	unk_16BE[2];
	Sint32	unk_16C0;		/* 16c0: only ever cleared */
	DATE	date_init;		/* 16c4: when the backup was made */
	DATE	date_boot;		/* 16cc: the start-up's, but main writes it past the end of backup */
	DATE	date_save;		/* 16d4: when backup_date_save last wrote it */
	Sint32	unk_16DC;		/* 16dc: only ever cleared */
	Sint8	life_story;		/* 16e0: how much life in story (31) */
	char	title[19];		/* 16e1: "DEAD OR ALIVE 2.1": a backup without it is made again */
} BACKUP;

#define STAGE_TIME_MAX	7		/* those of time attack whose times are kept */

#endif
