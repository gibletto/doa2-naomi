/* What the debug menus have shown over a fight (game.c): where the fighters stand, the drawing's mark, and a player's
   last attack. */
#ifndef DBGDISP_H
#define DBGDISP_H

#include "types.h"
#include "player.h"

/* ATT_INFO.kind: what an attack, a throw or a hold is for */
#define INFO_HIGH_MID	0		/* also an attack that cannot be guarded */
#define INFO_HIGH		1
#define INFO_MID		2
#define INFO_LOW		3
#define INFO_DOWN		4		/* one who lies */
#define INFO_MID_0		5		/* a hold for the even one of the two middle classes, */
#define INFO_MID_1		6		/* and for the odd */
#define INFO_OTHER		0xFF

/* what the training mode shows of a player's last attack (att_info) */
typedef struct ATT_INFO {
	Uint8	kind;			/* 00: INFO_ */
	Uint8	unk_01[0x15];	/* 01: set, not read */
	Uint16	damage;			/* 16: of its last hit */
	Uint16	unk_18;			/* 18: set, not read */
	Uint8	unk_1A[0x1C - 0x1A];
	Float	rate;			/* 1c: what the damage was multiplied by */
	Uint8	unk_20;			/* 20: set, not read */
	Uint8	unk_21[0x24 - 0x21];
	Float	reach;			/* 24: how far its throw got */
	Uint8	lever_end;		/* 28: its move ends in a pose the lever picks (POSE_LEVER) */
	Uint8	opp_back;		/* 29: the other's back is turned (pl_back_ck) */
	Uint8	throw_ng;		/* 2a: it cannot be thrown now */
	Uint8	rank;			/* 2b: that of its attack record */
	Uint8	hold_no;		/* 2c: the hold class that takes it */
	Uint8	unk_2D[0x30 - 0x2D];
} ATT_INFO;

extern Uint8 back_area_disp;		/* each fighter's way is drawn */
extern Uint8 ltd_disp;			/* the 2D drawing's mark is shown ("LTD") */
extern ATT_INFO att_info[PL_MAX];

#endif
