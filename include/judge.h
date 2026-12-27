/* The judge of a round (judge.c): the life taken and given back, the time, the winner, and
   survival's score. */
#ifndef JUDGE_H
#define JUDGE_H

#include "types.h"
#include "player.h"

/* a player's life by the setting; a side with no handicap has this number */
#define HANDICAP_NONE	5
#define LIFE_MAX_NUM	6

/* a round's time by the setting (time_no): one of them has no end */
#define TIME_NONE		4

/* what ends a round: the words shown (result_no) */
#define RESULT_KO		5
#define RESULT_TIME_UP	7
#define RESULT_DOUBLE_KO	12
#define RESULT_GREAT	14		/* the winner has all its life */
#define RESULT_GREATEST	15		/* and had it in every round */

#define APPEAL_MAX		4

/* of the shared work (work.c) */
extern Uint16 tag_life[2][2];		/* the life each of a side's two characters has left */
extern Sint32 surv_score;
extern Sint8 story_life[2];
extern Uint8 time_left;		/* the round's time left, */
extern Uint8 time_frac;		/* and its fraction */
extern Uint8 time_full;
extern Uint8 time_rate;		/* the frames each count of it takes */
extern Uint8 clock_min;		/* the play time of the game */
extern Uint8 clock_sec;
extern Uint8 clock_frm;
extern Uint8 round_over;
extern Uint8 match_ready;
extern Uint8 win_pl;			/* the round's winner, or WIN_DRAW */
#define WIN_DRAW	2
extern Uint8 win_need;			/* the rounds that win a match */
extern Uint16 life_max[2];		/* what each side's life starts at */
extern Uint8 round_start;		/* 1 starts the round's time */
extern Uint8 unk_0C256179;		/* set as the round is over, never read */
extern Uint8 result_no;		/* the words shown at the end of a round (RESULT_) */
extern Uint8 unk_0C2561CC;		/* only judge_main reads it and nothing sets it, so it is 0: at 7 the gauge
								   would lose a combo's damage at once, not 3 a frame */
extern Uint8 time_no;
extern Uint8 life_dec[2];
extern Uint8 handicap_1p;		/* a handicap: each side's life in life_tbl, HANDICAP_NONE for none; nothing sets them */
extern Uint8 handicap_2p;

extern Uint8 rule_off;			/* 1 stops the time, and lives are not lost */
extern Sint16 life_tbl[LIFE_MAX_NUM] ;
extern Uint16 appeal_move[][APPEAL_MAX] ;	/* each fighter's taunts, 0 after the last */

/* the work, in its order */
extern Uint8 time_cnt ;			/* the frames gone of the count the time is at */
extern Uint8 clock_cnt ;		/* and of the second the play time is at, */
extern Uint8 clock_cnt_old ;	/* and as the match began */
extern Uint8 round_on ;			/* the round goes on */
extern Uint16 unk_0C24341C[2] ;	/* only cleared */
extern Uint8 perfect_all[2];	/* a side has not been hit in any round of the match */
extern Uint8 ready_old ;		/* match_ready a frame before */
extern Uint8 time_up ;
extern Uint8 gain_wait[PL_MAX] ;	/* the frames before the gauge fills up */
extern Uint8 clock_min_old ;	/* the play time as the match began */
extern Uint8 clock_sec_old ;
extern Uint8 clock_frm_old ;
extern Sint32 join_old ;		/* join_pl a frame before */
extern Sint32 loss_combo[PL_MAX] ;	/* the life lost in the combo that goes on, */
extern Sint32 loss_left[PL_MAX] ;	/* and before it, which the gauge now loses */
extern Sint32 combo_old[PL_MAX] ;	/* pl_info's a frame before */
extern Sint32 combo_on_old[PL_MAX] ;
extern Sint32 surv_score_old ;
extern Uint16 chain_time;		/* survival: the frames left to send the other at a wall again in, from CHAIN_TIME */
extern Uint16 chain_time_old ;
extern Uint16 chain_num ;		/* and the times it has been, 0 for no chain */
extern Uint16 chain_num_old ;
extern Uint16 chain_move ;		/* the move that went on with the chain last */
extern Uint16 score_move_old ;	/* the player's move, combo and act a frame before */
extern Uint8 score_combo_old ;
extern Uint8 score_act_old ;
extern Uint8 unk_0C243462 ;		/* only cleared */

extern void judge_task( void ) ;		/* TASK_JUDGE */
extern void judge_main( void ) ;
extern void time_main( void ) ;
extern void life_main( void ) ;
extern void unk_0C03C768( void ) ;		/* does nothing */
extern void damage_clear( void ) ;
extern void judge_tag( void ) ;
extern void judge_tag_time( void ) ;
extern Sint32 appeal_ck( Uint16 move, Uint8 chr ) ;
extern void score_main( void ) ;
extern void score_hit( Uint8 pl, Uint8 kind ) ;

/* the items: points, or life, which is points to one who needs none */
enum {
	IK_10000, IK_LIFE50, IK_LIFE_FULL, IK_5000, IK_LIFE100, IK_20000, IK_30000
} ;
extern void item_get( Sint32 kind, struct VECTOR *pos ) ;	/* a fighter picks up an item: health or points */

/* judgeini.c */
extern void judge_init( void ) ;
extern void round_init( void ) ;
extern void unk_0C03D320( void ) ;		/* does nothing */

#endif
