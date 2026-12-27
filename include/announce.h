/* The words over a fight (hudgame.c), and which are shown. */
#ifndef ANNOUNCE_H
#define ANNOUNCE_H

#include "types.h"

/* announce_no: the words over a fight, named as their pictures read. 5 to 15 are also judge.h's RESULT_ */
#define ANNOUNCE_BLANK			0	/* nothing shown */
#define ANNOUNCE_CHALLENGER_1P	1	/* "NEW CHALLENGER!", the first side come in */
#define ANNOUNCE_CONTINUE		2	/* "CONTINUE?" and the count */
#define ANNOUNCE_GAME_OVER		3
#define ANNOUNCE_GET_READY		4
#define ANNOUNCE_KO				5
#define ANNOUNCE_UNK_6			6	/* a second of nothing */
#define ANNOUNCE_TIME_UP		7
#define ANNOUNCE_WINNER			8
#define ANNOUNCE_YOU_LOSE		9
#define ANNOUNCE_REPLAY			10	/* blinks for a second */
#define ANNOUNCE_DRAW			11
#define ANNOUNCE_DOUBLE_KO		12
#define ANNOUNCE_SET			13	/* "1st SET" to "9th SET", "FINAL SET" or "SUDDEN DEATH" */
#define ANNOUNCE_GREAT			14
#define ANNOUNCE_GREATEST		15
#define ANNOUNCE_TIME_UP_16		16	/* "TIME UP" again */
#define ANNOUNCE_CHALLENGER_17	17	/* "NEW CHALLENGER!" again: nothing sets these two by number */
#define ANNOUNCE_CHALLENGER_18	18
#define ANNOUNCE_CHALLENGER_2P	19	/* the second side come in */
#define ANNOUNCE_FIGHT			20	/* "FIGHT!!" */
#define ANNOUNCE_SEMI_FINAL		21
#define ANNOUNCE_FINAL_MATCH	22
#define ANNOUNCE_REPLAY_SMALL	23	/* "REPLAY" small behind a picture of texture 0x140, both blinking */
#define ANNOUNCE_NONE			0xFF

/* of the shared work (work.c) */
extern Uint8 announce_no;		/* ANNOUNCE_ */

#endif
