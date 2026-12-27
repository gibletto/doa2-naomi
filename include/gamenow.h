/* How the game stands: the mode, the step of its flow, who plays and what the fight is doing. */
#ifndef GAMENOW_H
#define GAMENOW_H

#include "types.h"

/* game_mode: the kind of game played (credit_stat_kind's kinds among them) */
#define MODE_ATTRACT	0		/* the attract mode's demonstrations */
#define MODE_SELECT		1
#define MODE_STORY		2
#define MODE_TIME		3		/* time attack: ranked by the time taken */
#define MODE_VERSUS		4
#define MODE_SURVIVAL	5		/* ranked by the score and the rounds won */
#define MODE_TRAINING	7		/* it seems: only the computer's play asks for it, and nothing here sets it */
#define MODE_TAG		9		/* tag battle */
#define MODE_ENTRY		10		/* a record's name entered */
#define MODE_RECORD		11		/* the record kept */

#define SEL_TAG_CK( m )		( ( m ) == MODE_TAG )

/* game_state: which of game_task's steps runs each frame */
#define GS_SELECT		0		/* the select screen */
#define GS_PLAY			1
#define GS_ATTRACT		2
#define GS_ENTRY		3
#define GS_RECORD		4

/* play_stat: who plays */
#define PLAY_ONE		0
#define PLAY_TWO		1
#define PLAY_CONTINUE	2		/* the one who lost may go on */
#define PLAY_OVER		3		/* and does not: the game is over */
#define PLAY_DEMO		4		/* the attract mode's fights */

/* fight_stat: what the fight is doing (fight_step, what fight_task does each frame, is the same) */
#define FS_START		0		/* the round is set up */
#define FS_PLAY		1
#define FS_END		2		/* it is won: the pose */
#define FS_REPLAY	3
#define FS_RESULT	4		/* the match is over: its score, the next one picked */
#define FS_LOAD		5
#define FS_NONE		6

/* of the shared work (work.c) */
extern Uint8 game_mode;			/* MODE_ */
extern Uint8 mode_sel;
extern Uint8 game_state;		/* GS_ */
extern Uint8 play_stat;		/* PLAY_ */
extern Uint8 fight_stat;		/* FS_ */
extern Uint8 game_hold;		/* 1 while the game's tasks are held */
extern Uint8 main_pl;			/* the player, or the one of two who was in first */
extern Uint8 intro_pl;
extern Uint8 intro_done;
extern Float replay_time ;			/* how far the replay has come, in frames */
extern Uint16 replay_frame;		/* the frame a replay shows: replay_time, whole */

/* game.c's */
extern Uint8 conte_on;			/* a scene of the story runs */
extern Uint8 conte_fight;		/* and the fighters fight in it */

#endif
