/* A fight's flow (fight.c): fight_task, the task that loads, starts, plays, shows again and ends
   each round, the opponents and stages of each mode, and the story's scenes between them. */
#ifndef FIGHT_H
#define FIGHT_H

#include "types.h"
#include "player.h"
#include "matrix.h"

#define COUNT_TIME	60			/* the frames of each figure of the continue count */
#define OVER_TIME	300			/* and of the game over */

#define RESULT_TIME	960			/* and of the result, unless it is skipped */

#define LIFE_FREE	5			/* the last of the settings of how much life: it never runs out */
#define STORY_MAX	7			/* a story's matches, */
#define TIME_MAX	8			/* those of a time attack */
#define TAG_MAX		5			/* and of a tag battle */
#define SURV_MAX	11			/* a survival's opponents until they are picked anew: all but the player's own */

/* a story's scenes round a match: numbers of scene lists (LIST_) */
typedef struct STORY_SCENE {
	Uint8	before;			/* 0: shown before the fight */
	Uint8	place;			/* 1: where they start from: PLACE_ANY, or a number in start_place_no, with PLACE_TURN */
	Uint8	intro;			/* 2: 1 the fight has its own intro, 0 the scene runs on into it */
	Uint8	result;			/* 3: 1 the match's result is shown, 0 it goes straight on */
	Uint8	after;			/* 4: shown once it is won */
} STORY_SCENE;

#define PLACE_ANY	0xFF		/* any the stage has for it */
#define PLACE_TURN	0x80		/* the scene has the player on the other side */
#define PLACE_NO	0x7F

/* scene lists (places in scene_list) that the code asks for: the one before a match of a fighter's story,
   by the match, or after it (WON), and the other form scene_change may put for it. The rest are only
   in the stories' table */
#define LIST_KASUMI5_WON	13
#define LIST_KASUMI5_WON2	15		/* in the stage's other half */
#define LIST_AYANE5_WON		33
#define LIST_AYANE5_WON2	35		/* in the stage's other half */
#define LIST_AYANE5_FAR		46		/* the two were far apart, */
#define LIST_AYANE5_FAR2	48		/* in the other half */
#define LIST_HELENA2_WON	50
#define LIST_HELENA4		54
#define LIST_EIN2_WON		70
#define LIST_EIN4			72
#define LIST_HAYABUSA3_WON	92
#define LIST_HAYABUSA3_WON2	108		/* in the stage's other half */
#define LIST_HAYABUSA6_WON	98
#define LIST_HAYABUSA7		102
#define LIST_HAYABUSA7_B	104		/* by chance */
#define LIST_TINA2_WON		125
#define LIST_BASS2_WON		142
#define LIST_BASS2_WON2		156		/* in costume 1 */
#define LIST_ZACK5			160
#define LIST_LEON2_WON		195
#define LIST_LEON4			197
#define LIST_DRAGON_HILLS	208		/* any match on that stage with no scene of its own */
#define LIST_DANGER_ZONE	210		/* and on this one */
#define LIST_NONE			0xFF

/* a place to stand */
typedef struct START_PLACE {
	Float	x, z;			/* 00: the middle of the two */
	Sint32	ang;			/* 08: the way the first looks */
	Float	dist;			/* 0c: and how far apart they are */
} START_PLACE;

/* a fighter as a scene's list has it */
typedef struct SCENE_CHR {
	Uint8	slot;
	Uint8	chr;
	Uint8	costume;
	Uint8	scene;			/* 3: scene_slot_get's scene; not read */
} SCENE_CHR;

/* the first player's fighter, its costume, and side */
#define main_chr		main_sel[0]
#define main_costume	main_sel[1]
#define main_side		main_sel[2]

#define CHR_NONE	0xFF
#define STG_NONE	0xFF
#define STG_PICK	( -1 )		/* a story's match whose stage is picked */

#define FADE_NONE	0xFF		/* fade_step: the screen doesn't fade */

/* voice_step: survival's next opponent's voices */
#define NEXT_VOICE_NONE	0
#define NEXT_VOICE_READ	1			/* being read, */
#define NEXT_VOICE_SEND	2			/* and ready to be sent */

#define STG_PAIR_NONE	( -1 )
#define STG_PAIR_2ND	( -2 )		/* it is the other half itself */

/* of the shared work (work.c) */
extern Uint8 tag_next;			/* the players, a bit each, whose beaten one's partner comes in */
extern Uint8 row_pl ;				/* the side that has won the most in a row, */
extern Uint8 row_next ;				/* and how many */
extern Uint32 round_best[2] ;			/* each side's shortest round won, in frames */
extern Uint8 stage_cnt;		/* the opponents beaten so far, which picks the next */
extern Uint8 round_no ;				/* the rounds decided */
extern Uint8 round_num;
extern Uint8 win_row;			/* the matches won in a row */

extern Sint16 life_max_tbl[];
extern Sint8 stg_pair[] ;			/* by stage: the one its other half is, or one of these */

/* the work, in its order */
extern Sint32 fight_step ;
extern Sint32 unk_0C243468 ;				/* nothing uses it */
extern Uint8 opp_again ;					/* the opponents are kept, for a game that goes on */
extern Uint8 opp_main[2] ;					/* the fighters they were picked for */
extern Sint32 count_wait ;					/* the frames the continue count's figure has left */
extern Sint32 over_wait ;					/* those the game over has left, */
extern Sint32 over_wait2 ;					/* and the voice before it */
extern Uint8 cont_voice ;					/* the one who won has spoken at the continue */
extern Uint8 entry_old[2] ;				/* who played as the match was loaded */
extern Sint8 load_first ;					/* the game's first load */
extern Uint32 credit_old0 ;				/* the credits and coins a frame before */
extern Uint32 coin_old0 ;
extern Uint32 credit_old1 ;
extern Uint32 coin_old1 ;
extern Uint8 heal_cnt[2] ;
extern PL_INFO *win_info ;					/* the winner, */
extern PL_INFO *lose_info ;				/* and the other */
extern Uint8 win_side ;
extern Uint8 round_next ;					/* another round follows */
extern Uint8 play_stat_old ;				/* play_stat and main_pl as the mode was last set */
extern Uint8 main_pl_old ;
extern Uint16 round_cnt ;					/* the round's frames */
extern Float end_dist ;
extern Uint8 bgm_ready ;
extern Uint8 stage_order[13] ;
extern Uint8 scene_no ;
extern SCENE_CHR scene_chr[2] ;
extern Uint8 main_sel[3] ;
extern STORY_SCENE story_scene[STORY_MAX] ;
extern Uint8 scene_fight ;
extern Uint8 scene_on ;
extern Sint32 end_wait ;
extern Uint8 voice_step ;
extern Uint8 com_init_req ;
extern Uint8 scene_skip ;
extern Uint8 fade_step ;
extern Uint8 unk_0C2434F0 ;		/* cleared, never read */
extern Uint8 replay_save_slot ;
extern Uint8 tag_opp[5][2] ;
extern Uint8 result_load ;				/* fight_result waits on a load; set, never read */

extern void fight_task( void ) ;
extern void fight_set( void ) ;
extern void fight_mode_ck( void ) ;
extern void next_stage_load( void ) ;
extern void pl_round_init( void ) ;
extern void pl_life_full( Sint32 pl ) ;
extern void start_place_set( Sint32 no ) ;
extern Uint8 opp_costume( Uint8 chr, Uint8 no ) ;
extern void scene_start( void ) ;
extern void scene_task( void ) ;
extern void scene_load_ck( void ) ;
extern void scene_next_ck( void ) ;
extern void scene_files_load( Uint8 n ) ;
extern void match_reload2( void ) ;
extern Sint32 scene_slot_get( Uint8 pl, Uint8 chr, Uint8 costume, Uint8 slot, Uint8 scene ) ;
extern Sint32 stg_slot_get( Uint8 stg ) ;
extern Sint32 scene_chr_get( Sint8 chr, Uint8 no ) ;
extern Sint32 opp_bgm_get( void ) ;
extern void disp_off( void ) ;
extern void disp_on( void ) ;
extern void pl_place( PL_INFO *p, Float x, Float z, Float dist, Sint32 ang ) ;
extern void pl_place_opp( Sint32 pl ) ;
extern Sint32 tag_pair_find( Sint32 a, Sint32 b ) ;
extern Sint32 tag_change_ck( Sint32 pl, Sint32 back ) ;

extern Sint32 partner_with_set( Sint32 pl, Sint32 motion, VECTOR *pos ) ;

#endif
