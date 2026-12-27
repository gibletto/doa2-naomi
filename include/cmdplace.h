/* Where a storyboard puts both players, and what each then does by itself (cmdplace.c). */
#ifndef CMDPLACE_H
#define CMDPLACE_H

#include "types.h"
#include "player.h"
#include "com.h"		/* CMD_SCRIPT */

/* both players put in place, and what each then does by itself */
typedef struct CMD_PLACE {
	Float	x, z;			/* 00: the middle */
	Float	ang;			/* 08: the line through both */
	Float	dist;			/* 0c: between them; 0 leaves them where they are */
	struct {
		Sint8	foot;		/* PL_INFO.foot */
		Uint8	unk_01;		/* not read */
		Sint16	ang;		/* from facing the other */
		CMD_SCRIPT *script;
	} pl[PL_MAX];			/* 10 */
} CMD_PLACE;

extern CMD_PLACE cmd_place_tbl[];

#endif
