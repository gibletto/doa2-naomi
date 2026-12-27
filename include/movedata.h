/* A character's move data: the 33-section file each fighter loads into a data slot, and its
   records. Offsets in the file are made pointers by the loader. */
#ifndef MOVEDATA_H
#define MOVEDATA_H

#include "types.h"

#define MD_SECTION_MAX	33

/* the sections the code reads */
#define MD_MOVE		0	/* MD_MOVE_REC per move */
#define MD_COMMAND	1	/* lists of commands (cmd_read) */
#define MD_ATTACK	2	/* MD_ATTACK_REC per attack */
#define MD_HOLD_MOVE	3	/* HOLD_ROW moves per hold */
#define MD_DOWN_ATT	4	/* MD_DOWN_ATT_REC per attack on one who lies */
#define MD_DOWN_REACT	5	/* rows of MD_DOWN_REACT_MAX moves: what the one who lies does then */
#define MD_DOWN_REACT_MAX	8		/* by how it lies (DOWN_ in plmain.c) */
#define MD_THROW		6	/* MD_THROW_REC per throw */
#define MD_HOLD		7	/* and per hold that has caught an attack */
#define MD_REACT		8	/* MOVE_ACT (reacttbl.h) per reaction, but for the shared ones */
#define MD_COM		9	/* COM_DATA (command.h): what the computer fights with */
#define MD_SHAPE	13	/* the shapes on the bones: those that hit (MD_SHAPE_REC), */
#define MD_BODY_CAPSULE	14	/* those hit (MD_CAPSULE_REC, */
#define MD_BODY_BALL	16	/* and MD_SHAPE_REC), */
#define MD_TOUCH_CAPSULE	17	/* and those that push the other */
#define MD_TOUCH_BALL	18
#define MD_PART		19	/* per attack class: 0xFF-ended {part, type, shape} */
#define MD_TIME		20	/* MD_TIME_REC per move */
#define MD_SCRIPT	21	/* the script of each motion (motion.h) */
#define MD_MOTION	22	/* the slot's motions, set by chr_reloc */
#define MD_GAZE		23	/* the points its gazes look at, then their scripts (pllook.c) */
#define MD_FACE		24	/* the character's own faces (FACE_LIST, plmorph.c) */
#define MD_DOWN_WAIT	25	/* {move, frames}, MOVE_NONE the end: how long one lies there after a move of its own, */
#define MD_DOWN_HIT_WAIT	26	/* after one of the other's that hit it as it lay, */
#define MD_GRIP_WAIT	29	/* and how much longer after its throw or hold (cmd_wait_set) */
#define MD_NEXT		30	/* MD_NEXT_REC, picked by a script (SC_NEXT_OK) */

#define MD_DAMAGE	31	/* MD_DAMAGE_REC per attack of ACT_OTHER */
#define MD_THROW_MOVE	32	/* THROW_ROW words per throw one reaches for */

#define ATTACK_NONE	0xFF

#define MOVE_NONE		0xFFFF

/* moves every character has, by the lever and the free button. MOVE_TURNED_ are those with the
   back turned; the guards with it turned (MOVE_BACK_GUARD) turn the player round */
#define MOVE_STAND				0x00
#define MOVE_FRONT				0x01
#define MOVE_BACK				0x02
#define MOVE_DASH_FRONT			0x03
#define MOVE_DASH_BACK			0x04
#define MOVE_RUN				0x05
#define MOVE_RUN_END			0x06
#define MOVE_CROUCH_IN			0x07		/* going down into the three that follow */
#define MOVE_CROUCH_FRONT_IN	0x08
#define MOVE_CROUCH_BACK_IN		0x09
#define MOVE_CROUCH				0x0A
#define MOVE_CROUCH_FRONT		0x0B
#define MOVE_CROUCH_BACK		0x0C
#define MOVE_RISE				0x0D		/* up out of a crouch, and on to the front or back */
#define MOVE_RISE_FRONT			0x0E
#define MOVE_RISE_BACK			0x0F
#define MOVE_CROUCH_DASH_FRONT	0x10
#define MOVE_CROUCH_DASH_BACK	0x11
#define MOVE_TURNED_BACK		0x12
#define MOVE_TURNED_CROUCH_BACK	0x13
#define MOVE_TURNED_FRONT		0x14
/* going round the other: eight moves of each kind, and the eight they stop with */
#define MOVE_ROUND				0x15
#define MOVE_ROUND_END			0x1C
#define MOVE_FREE_WAY			0x1D
#define MOVE_FREE_WAY_END		0x24
#define MOVE_ROUND_STOP			0x25
#define MOVE_ROUND_STOP_END		0x2C
#define MOVE_ROUND_LAST			0x2F		/* the last of all these: 0x2D and 0x2E stop with it */
/* added to the first of each, the way it goes by the lever of one that faces right */
#define ROUND_FRONT				0
#define ROUND_BACK				1
#define ROUND_UP				2
#define ROUND_DOWN				3
#define ROUND_FRONT_DOWN		4
#define ROUND_FRONT_UP			5
#define ROUND_BACK_DOWN			6
#define ROUND_BACK_UP			7
#define MOVE_JUMP_FRONT			0x30
#define MOVE_JUMP				0x31
#define MOVE_JUMP_BACK			0x38
#define MOVE_TAG_DROP			0x35		/* the next of a beaten pair drops in */
#define MOVE_TAG_DROP2			0x36		/* its motion when the partner has life left */
#define MOVE_TURNED_JUMP		0x32
#define MOVE_EDGE_FOLLOW		0x33		/* over the edge after the other */
#define MOVE_EDGE_FOLLOW2		0x34		/* its motion on STG_BLUE_CAVE */
#define MOVE_FLOOR_FALL			0x37		/* down with the floor */
#define MOVE_DROP_LAND_BACK		0x3D		/* landing from those two with the back to the view */
#define MOVE_JUMP_END			0x3F		/* the last of the jumps, from MOVE_JUMP_FRONT */
/* landing from a jump: a hit then is a high counter (counter_get) */
#define MOVE_LAND_CK( m )		( ( m ) >= 0x39 && ( m ) <= MOVE_JUMP_END )
#define MOVE_GETUP_TOP			0x40		/* getting up, up to MOVE_GETUP_END: */
#define MOVE_GETUP_PLACE		0x40		/* MOVE_GETUP_WAYS moves in each direction, in the order of GETUP_ (command.h) */
#define MOVE_GETUP_FRONT		0x48
#define MOVE_GETUP_BACK			0x50
#define MOVE_GETUP_DOWN			0x58
#define MOVE_GETUP_UP			0x60
#define MOVE_GETUP_END			0x67
#define MOVE_GETUP_WAYS			8
#define MOVE_LIE				0x68		/* lying on the back */
#define MOVE_LIE_FACE			0x69		/* lying on the face */
/* the holds, up to MOVE_HOLD_TURNED2: these six by the hold_no of what they are for */
#define MOVE_HOLD_TOP			0x6A
#define MOVE_HOLD_HIGH			0x6C
#define MOVE_HOLD_HIGH2			0x6D
#define MOVE_HOLD_MID			0x6E
#define MOVE_HOLD_MID2			0x6F
#define MOVE_HOLD_LOW			0x70
#define MOVE_HOLD_LOW2			0x71
#define MOVE_HOLD_PAIR			0x72		/* two whose motions are a pair, one for each side */
#define MOVE_HOLD_PAIR2			0x73
#define MOVE_HOLD_TURNED		0x74		/* the two holds with the back to the other */
#define MOVE_HOLD_TURNED2		0x75
#define MOVE_THROW_PLAIN		0x7E		/* a throw all have, what it does to the other, and the other's way out of it */
#define MOVE_THROWN_PLAIN		0x7F
#define MOVE_THROW_BREAK		0x80
/* the attacks of buttons 2 and 3 by themselves; the same six with the back turned; and in a jump */
#define MOVE_B2_HIGH			0x84
#define MOVE_B2_MID				0x85
#define MOVE_B2_LOW				0x86
#define MOVE_B3_HIGH			0x87
#define MOVE_B3_MID				0x88
#define MOVE_B3_LOW				0x89
#define MOVE_TURNED_B2_HIGH		0x8A
#define MOVE_TURNED_B2_MID		0x8B
#define MOVE_TURNED_B2_LOW		0x8C
#define MOVE_TURNED_B3_HIGH		0x8D
#define MOVE_TURNED_B3_MID		0x8E
#define MOVE_TURNED_B3_LOW		0x8F
#define MOVE_JUMP_FRONT_B2		0x90
#define MOVE_JUMP_FRONT_B3		0x91
#define MOVE_JUMP_B2			0x92
#define MOVE_JUMP_B3			0x93
#define MOVE_JUMP_BACK_B2		0x94
#define MOVE_JUMP_BACK_B3		0x95
#define MOVE_AIR_ATT			0x96		/* the attacks made in a jump, four of them */
#define MOVE_AIR_ATT_END		0x99
/* those four, by the way of the jump and the button; the same later in the jump; and in a jump back */
#define MOVE_AIR_FRONT_B2		0x96
#define MOVE_AIR_FRONT_B3		0x97
#define MOVE_AIR_B2				0x98
#define MOVE_AIR_B3				0x99
#define MOVE_AIR_LATE_FRONT_B2	0x9A
#define MOVE_AIR_LATE_FRONT_B3	0x9B
#define MOVE_AIR_LATE_B2		0x9C
#define MOVE_AIR_LATE_B3		0x9D
#define MOVE_AIR_BACK_B2		0x9E
#define MOVE_AIR_BACK_B3		0x9F
#define MOVE_AIR_ATT_LAND		0xA0		/* what each of the first four ends in, in their order */
#define MOVE_AIR_ATT_LAND_END	0xA3
#define MOVE_GETUP_ATT			0xA4		/* the two attacks made while getting up: a middle one and a low one */
#define MOVE_GETUP_ATT_LOW		0xA5
#define MOVE_APPEAR				0xA6		/* how one comes in who has no way of its own */
#define MOVE_POSE				0xA7		/* the winner's poses: five all have, */
#define MOVE_POSE_OWN			0xD2		/* and from here the character's own */
#define MOVE_LOSE				0xAC		/* beaten on time */
#define MOVE_DOWN_ATT			0xAE		/* at one who lies, by up and buttons 2 and 3 */
#define MOVE_AWAY_TOP			0xB1		/* round an attack, one for each of ten holds */
#define MOVE_AWAY_END			0xBA
#define MOVE_TURNED_DASH_FRONT	0xBB
#define MOVE_TURNED_CROUCH_DASH_FRONT	0xBC
#define MOVE_TAG_IN				0xC3		/* the partner that has come in; as a move asked for, the change */
#define MOVE_TAG_CHANGE			0xC4		/* the partner comes in at its end */
#define MOVE_TAG_CHANGE2		0xC5
#define MOVE_SIDE_STEP			0xCA		/* the steps out of MOVE_HIT_SIDE and MOVE_HIT_SIDE2 (hit_side_move_get), */
#define MOVE_SIDE_STEP_END		0xCD		/* two for each */
#define MOVE_GUARD				0xC6
#define MOVE_GUARD_LOW			0xC7
#define MOVE_BACK_GUARD			0xC8
#define MOVE_BACK_GUARD_LOW		0xC9
/* from 0xD0 up a number is one of these reactions only when it is played on a player who guards, is hit or is thrown. As a
   character's own move it means that character's throw, pose or stance (the moves of one character, below) */
#define MOVE_COLLAPSE			0xD1		/* goes down where it stands, with no life left */
/* the reactions come in three blocks of the same order: a short reel, a stun and a fall; the first of each */
#define MOVE_HIT				0x32
#define MOVE_STUN				0x84
#define MOVE_FALL				0xD6
#define MOVE_FALL_END			0x127
#define MOVE_FLOWN				0x128		/* thrown up and off to a side, four of them */
#define MOVE_FLOWN_END			0x12B
#define MOVE_STUN_END			0x13E		/* a stun ends in it, whatever the attack was: from the front */
#define MOVE_STUN_END_BACK		0x13F		/* and from behind */
#define MOVE_FALL_HIGH			0x140		/* hit in the air: from the front and from behind; when it is too near the ground, one of the four that follow */
#define MOVE_FALL_HIGH_BACK		0x141
#define MOVE_FALL_LOW			0x142		/* hit too near the ground to fly: from the front and from behind, */
#define MOVE_FALL_LOW_BACK		0x143
#define MOVE_FALL_LOW_FACE		0x144		/* and the same on the face */
#define MOVE_FALL_LOW_FACE_BACK	0x145
#define MOVE_HEAD_FALL			0x14C		/* sent flying with the head down: slowly, out of MOVE_FALL_FLY and the like, and fast */
#define MOVE_HEAD_FALL_BACK		0x14D
#define MOVE_HEAD_FALL2			0x14E
#define MOVE_HEAD_FALL2_BACK	0x14F
#define MOVE_HEAD_FALL_FAST		0x150
#define MOVE_HEAD_FALL_FAST_BACK	0x151
#define MOVE_DOWN_HIT			0x164		/* hit while down; near the ground MOVE_FALL_LOW */
#define MOVE_DOWN_HIT_BACK		0x165
#define MOVE_BREAK				0x166		/* through a wall that breaks, and the same too near the ground */
#define MOVE_BREAK_BACK			0x167
#define MOVE_BREAK_LOW			0x168
#define MOVE_BREAK_LOW_BACK		0x169
#define MOVE_FALL_FLY			0x178		/* thrown up, by nine rows of fly_data (3 to 11) from the front, and the same from behind */
#define MOVE_FALL_FLY_END		0x189
#define MOVE_DROP				0x18A		/* falling out of a throw, by drop_level, onto the back or the face */
#define MOVE_DROP_FACE			0x18B
#define MOVE_DROP_HARD			0x18C
#define MOVE_DROP_HARD_FACE		0x18D
#define MOVE_LIE_HIT			0x1BB		/* the reactions taken as lying: for ground_hit up to MOVE_LIE_HIT_END, */
#define MOVE_LIE_HIT_END		0x1D2
#define MOVE_LIE_HIT_LAST		0x1D4		/* and for PL_INFO.lying up to this */
#define MOVE_EDGE_FALL			0x1DE		/* over an edge out of a hit, up to MOVE_EDGE_FALL_END */
#define MOVE_EDGE_FALL_END		0x1E1
#define MOVE_EDGE_FALL_FACE		0x1DF		/* the same on the face, */
#define MOVE_EDGE_FALL_BACK		0x1E0		/* and from behind; the last of the four is both */
#define MOVE_BREAK_FALL			0x1EC		/* through a wall and down, from the front and from behind, and with the head down */
#define MOVE_BREAK_FALL_BACK	0x1ED
#define MOVE_BREAK_FALL_HEAD	0x1EE
#define MOVE_BREAK_FALL_HEAD_BACK	0x1EF
#define MOVE_EDGE_OVER			0x1F0		/* hit over an edge, the same; UP when it is sent up, from the front */
#define MOVE_EDGE_OVER_BACK		0x1F1
#define MOVE_EDGE_OVER_UP		0x1F2
#define MOVE_EDGE_OVER_HEAD		0x1F3
#define MOVE_EDGE_OVER_HEAD_BACK	0x1F4
#define MOVE_EDGE_HANG			0x1F9		/* over an edge it lay across (edge_hang), as MOVE_EDGE_FALL and its three */
#define MOVE_EDGE_HANG_FACE_BACK	0x1FA
#define MOVE_EDGE_HANG_FACE		0x1FB
#define MOVE_EDGE_HANG_BACK		0x1FC
#define MOVE_FLY_WALL			0x201		/* flying, it meets a wall: from the front and from behind, and with the head down */
#define MOVE_FLY_WALL_BACK		0x202
#define MOVE_FLY_WALL_HEAD		0x20F
#define MOVE_FLY_WALL_HEAD_BACK	0x210
#define MOVE_EDGE_TIP			0x1E6		/* at their end they go over the edge, into MOVE_EDGE_FALL and MOVE_EDGE_FALL_END */
#define MOVE_EDGE_TIP2			0x1E7
#define MOVE_WALL_MID			0x1FD		/* against a wall (wall_react), by WALL_MOVE.kind */
#define MOVE_WALL_MID_BACK		0x1FE
#define MOVE_WALL_HIGH			0x207
#define MOVE_WALL_HIGH_BACK		0x208
#define MOVE_WALL_HEAD			0x20B		/* and with the head down */
#define MOVE_WALL_HEAD_BACK		0x20C
#define MOVE_WALL_SIDE			0x211		/* sent along a wall, from the front and from behind; the 2 with the head down */
#define MOVE_WALL_SIDE_BACK		0x212
#define MOVE_WALL_SIDE2			0x213
#define MOVE_WALL_SIDE2_BACK	0x214
#define MOVE_HIT_SIDE			0x215		/* two hits it can step to the side out of */
#define MOVE_HIT_SIDE2			0x216
#define MOVE_WALL_BACK_AIR		0x23F		/* against a wall, turned in the air (WALL_BACK_AIR) */
#define MOVE_WALL_BACK_AIR_BACK	0x240

/* the other's side of a throw, or of a hold that took an attack, comes after it in the thrower's moves */
#define MOVE_THROWN( m )	( ( m ) + 1 )

/* moves of one character that more than one module tests; those of a pair are in tagmove.h */
#define AYANE_WALK_IN		0xE1	/* going into AYANE_WALK */
#define AYANE_WALK			0xE6	/* ends when the lever is let go */
#define AYANE_SLOW_IN		0xE9	/* mixed into over five frames */
#define HELENA_STANCE		0xE4	/* the low stance, and the steps and walks in it */
#define HELENA_STANCE_WALK	0xE9
#define HELENA_STANCE_WALK2	0xEA
#define HELENA_STANCE_END	0xEB	/* up out of it */
#define HELENA_STANCE_TURNED	0xEC	/* out of it when the other is behind */
#define HELENA_STANCE_WALK_IN	0xEE
#define HELENA_STANCE_WALK2_IN	0xEF
#define HELENA_STANCE_UP	0xF3	/* to the side in it, up, and the same for the other foot */
#define HELENA_STANCE_UP2	0xF4
#define HELENA_STANCE_DOWN2	0xF6
#define HELENA_STANCE_DOWN	0xF7
#define HELENA_GUARD		0xF0	/* she guards standing from its sixth frame */
#define HELENA_EVADE_IN		0xF1
#define HELENA_WALK_IN		0xED
#define HELENA_WALK			0xF2
#define HELENA_EVADE		0xF5	/* middle attacks miss it */
#define HAYABUSA_STANCE			0xE3	/* on his hands, held like the stand; HAYABUSA_STANCE_IN and the two after come before it */
#define HAYABUSA_STANCE_IN		0xE8
#define HAYABUSA_STANCE_IN_END	0xEA
#define HAYABUSA_STANCE_IN2		0xE0	/* onto his hands, by no command */
#define HAYABUSA_STANCE_IN3		0xE1
#define HAYABUSA_STANCE_IN_DOWN	0xE6	/* and by down and buttons 2 and 3 */
#define HAYABUSA_STANCE_END		0xE2	/* down off them, by down or all three buttons, and with a spring, by the lever pushed twice */
#define HAYABUSA_STANCE_SPRING	0xE7
#define HAYABUSA_STANCE_WALK	0xEB	/* steps on his hands, by the lever one way and the other */
#define HAYABUSA_STANCE_WALK2	0xEC
#define HAYABUSA_STANCE_ATT		0x103	/* attacks that end on his hands */
#define HAYABUSA_STANCE_ATT2	0x109
#define HAYABUSA_IZUNA		0x148	/* his throw in the air: 2 and 4 more are the throws that go on from it. */
#define HAYABUSA_IZUNA_HIGH	0x188	/* The same out of a hold, by the height of the attack it took */
#define HAYABUSA_IZUNA_MID	0x190
#define HAYABUSA_IZUNA_LOW	0x198
#define HAYABUSA_WALL_JUMP	0xED	/* off a wall and over the other; it cannot follow a landing */
#define KASUMI_OVER_ATT		0x110	/* an attack in the air that goes over the other */
#define JANNLEE_FLY_KICK		0xF6
#define AYANE_OVER				0xE5	/* a leap over the other */
#define KASUMI_AWAY			0x179	/* hers of MOVE_AWAY_TOP's */
#define KASUMI_AWAY2		0x17A
#define GENFU_TAKE_OFF		0xDA	/* what hangs on him in his second costume comes off, and goes on */
#define GENFU_PUT_ON		0xD4

/* section 30: a move out of another, for a script */
typedef struct MD_NEXT_REC {
	Sint16	move;
	Sint16	move_ng;		/* the one for when it cannot be done */
} MD_NEXT_REC;

/* section 0: a move */
typedef struct MD_MOVE_REC {
	Sint16	motion;			/* 0 */
	Uint8	pose;			/* 2: what it leaves the player in (pose_tbl) */
	Sint8	act;			/* 3: ACT_ */
	Uint8	attack;			/* 4: its attack record, ATTACK_NONE for none */
	Uint8	unk_05[2];
	Uint8	push;			/* 7: how it pushes back one it hits (PUSH_REC in pldata.h), from 1; 0 not */
} MD_MOVE_REC;

/* an attack record's kind byte: the height, 0 to 3, and the side it comes from (PL_INFO.att_side) */
#define ATT_HIGH	1
#define ATT_MID		2
#define ATT_LOW		3
#define ATT_HEIGHT( k )	( ( k ) & 3 )
#define ATT_SIDE( k )	( ( k ) >> 2 )
#define ATT_SIDE1	4		/* added to the height: from the one side, */
#define ATT_SIDE2	8		/* or the other */

/* section 2: an attack */
typedef struct MD_ATTACK_REC {
	Sint16	reaction[12];		/* 00: the victim's reaction moves, by how it is found (HIT_) */
	Uint16	hold;			/* 18: the hold that takes it, or HOLD_ */
	Uint8	kind;			/* 1a: height (bits 0-1) and side */
	Uint8	unk_1B;
	Sint16	next;			/* 1c: the move that follows once it has hit, -1 for none */
	Uint8	rank;			/* 1e: the higher wins when two attacks meet */
	Sint8	guard_adv;		/* 1f: how many frames before its end one who guards it is free */
	Sint8	hit_adv;		/* 20: and one it hits */
	Uint8	knockback;		/* 21: knockback class */
	Uint8	by_view;		/* 22: throws along the view's line, not the attacker's */
	Uint8	damage;			/* 23 */
} MD_ATTACK_REC;

/* MD_ATTACK_REC.hold: 0 to 5, a column of section 3: two for each height, high, middle and low.
   From HOLD_ALL_1 on it takes a hold that every attack of the height has to be open to */
#define HOLD_HIGH		0
#define HOLD_HIGH2		1
#define HOLD_MID		2
#define HOLD_MID2		3
#define HOLD_LOW		4
#define HOLD_LOW2		5
#define HOLD_NONE		0xFF
#define HOLD_ALL_1		0xFFEB	/* the odd columns */
#define HOLD_ALL_0		0xFFF5	/* and the even */

/* sections 3 and 32 are rows of moves: a hold's by the class of attack it takes, and a throw's by
   how it finds the other (THROW_ in plmain.h) */
#define HOLD_ROW		6
#define THROW_ROW		17

/* sections 6 and 7: a throw, or a hold that has caught an attack */
typedef struct MD_THROW_REC {
	Float	dist;			/* 00: how far apart it puts the two */
	Uint8	fall_hit;		/* 04: 1 when the fall it ends in hurts, and can break the floor */
	Uint8	fall;			/* 05: 1 when the fall it ends in can be broken */
	Uint8	unk_06[2];
	Uint8	*damage;		/* 08: a DAMAGE_END-ended list of each hit's */
	Uint8	edge_stay;		/* 0c: 1 when one thrown over an edge hangs on to it */
	Uint8	wall;			/* 0d: it can end at a wall */
	Uint8	unk_0E[2];
	Float	wall_dist;		/* 10: no further away than this */
	Sint32	wall_ang;		/* 14: and this way from the thrower's */
} MD_THROW_REC;

#define DAMAGE_END		0xFF
#define DAMAGE_LIST_MAX	30

/* section 31: the damage of a move of ACT_OTHER, by the attack of its MD_MOVE_REC */
typedef struct MD_DAMAGE_REC {
	Uint8	*list;			/* 00: a DAMAGE_END-ended list of each hit's */
} MD_DAMAGE_REC;			/* 04 */

/* section 20: a move in frames */
typedef struct MD_TIME_REC {
	Uint16	start;			/* 00: until it hits */
	Uint16	active;			/* 02: it can hit */
	Uint16	recover;		/* 04: and after */
	Uint16	mix;			/* 06: the frame it is mixed in at, out of the stand */
	Uint16	wall;			/* 08: a throw: by when the other is at the wall */
	Uint16	turn_end;		/* 0a: it turns to the other until then; 0 as long as it hasn't hit */
} MD_TIME_REC;

/* section 4: an attack on one who lies */
typedef struct MD_DOWN_ATT_REC {
	Uint8	time;			/* 00: how long its jump takes, in frames */
	Uint8	by_view;		/* 01: 1 for the way it faces set by the view */
	Uint8	unk_02[2];
	Uint8	*damage;		/* 04: a DAMAGE_END-ended list of each hit's damage */
	Uint8	at_land;		/* 08: 1 when next_hit comes as it lands, not at its end */
	Uint8	unk_09[0x0C - 0x09];
	Float	reach;			/* 0c: it can't jump further than this */
	Float	dist;			/* 10: past the place the other lies at */
	Float	y;				/* 14: and above it */
	Uint16	next_hit;		/* 18: the move that follows once it has hit, MOVE_NONE for none */
	Uint16	next;			/* 1a: and when it has not */
	Uint8	react;			/* 1c: its row of MD_DOWN_REACT */
	Uint8	fall_hit;		/* 1d: 1 when the landing hurts, and can break the floor */
	Uint8	unk_1E[0x20 - 0x1E];
} MD_DOWN_ATT_REC;


/* sections 6 and 7 as the loader sees them */
typedef struct MD_LIST_REC {
	Uint8	unk_00[8];
	Sint32	list;			/* 08: the offset of its list; -1 ends the records */
	Uint8	unk_0C[0x18 - 0x0C];
} MD_LIST_REC;

/* a shape */
typedef struct MD_SHAPE_REC {
	Float	x, y, z;
	Float	radius;
} MD_SHAPE_REC;

/* a shape from one place to another */
typedef struct MD_CAPSULE_REC {
	Float	x, y, z;
	Float	x2, y2, z2;		/* 0c */
	Float	radius;			/* 18 */
} MD_CAPSULE_REC;

/* the four data slots a character's file is loaded in */
#define SLOT0		( ( Uint32 * )0x0C5A0000 )
#define SLOT1		( ( Uint32 * )0x0C5E0000 )
#define SLOT2		( ( Uint32 * )0x0C620000 )
#define SLOT3		( ( Uint32 * )0x0C660000 )

/* a section of player pl's move data, or of the move data in a slot */
extern void *slot_get( Uint8 pl, Uint8 no ) ;
extern void *slot_data( Uint8 slot, Uint8 no ) ;

/* a player's moves, attacks, attacks on one who lies, and what a script picks from */
#define MOVE_TBL( pl )		( ( MD_MOVE_REC * )slot_get( pl, MD_MOVE ) )
#define ATTACK_TBL( pl )	( ( MD_ATTACK_REC * )slot_get( pl, MD_ATTACK ) )
#define DOWN_ATT_TBL( pl )	( ( MD_DOWN_ATT_REC * )slot_get( pl, MD_DOWN_ATT ) )
#define NEXT_TBL( pl )		( ( MD_NEXT_REC * )slot_get( pl, MD_NEXT ) )

#endif
