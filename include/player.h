/* The two players: what each fights as and does now (pl_info), and where their bodies are.
   PL_INFO is below, after the values its fields take. */
#ifndef PLAYER_H
#define PLAYER_H

#include "types.h"
#include "matrix.h"

#define PL_MAX		2
#define CHR_SLOT_MAX	4		/* fighters in memory: slot / 2 is the side's member, slot & 1 the side */
#define STG_SLOT_MAX	2		/* and stages */

/* PL_INFO.act: what a player is doing */
#define ACT_STAND	0		/* free */
#define ACT_JUMP	1		/* in a jump, no attack yet */
#define ACT_AIR_ATT	2		/* attacking out of a jump */
#define ACT_ATT		3		/* attacking */
#define ACT_THROW	4		/* throwing the other */
#define ACT_HOLD	5		/* holding: a stance that catches an attack */
#define ACT_HOLD_HIT	6		/* the hold has caught one */
#define ACT_GUARD	7		/* guarding a hit */
#define ACT_STUN	8		/* reeling (a stun, or critical) */
#define ACT_HIT		9		/* hit: a short reel, or a fall */
#define ACT_THROWN	10		/* being thrown */
#define ACT_HELD	11		/* caught by a hold */
#define ACT_DOWN	12		/* lying, or getting up */
#define ACT_OTHER	13		/* changing over, waits */
#define ACT_DOWN_ATT	14		/* attacking one who is down */
#define ACT_DOWN_HIT	15		/* hit while down */
#define ACT_THROW_TRY	16		/* reaching for a throw */

/* it is struck, or guards a hit */
#define ACT_HIT_CK( act )	( ( act ) == ACT_GUARD || ( act ) == ACT_STUN || ( act ) == ACT_HIT || ( act ) == ACT_DOWN_HIT )

/* it is struck, thrown or held */
#define ACT_STRUCK_CK( act )	( ( act ) == ACT_STUN || ( act ) == ACT_HIT || ( act ) == ACT_DOWN_HIT || ( act ) == ACT_THROWN || ( act ) == ACT_HELD )

/* PL_INFO.hit_kind: how a hit finds a player; the first ten pick the reaction in MD_ATTACK_REC */
#define HIT_FRONT		0
#define HIT_BACK		1		/* from behind */
#define HIT_GUARD		2
#define HIT_COUNTER		3		/* out of an attack or a throw */
#define HIT_COUNTER_BACK	4
#define HIT_LOW			5		/* in a crouch */
#define HIT_LOW_BACK		6
#define HIT_LOW_GUARD		7
#define HIT_LOW_COUNTER		8
#define HIT_LOW_COUNTER_BACK	9
#define HIT_AIR			10		/* in the air: it stays in the air */
#define HIT_AIR_BACK		11
#define HIT_KIND_MAX	12

/* how high a hit lands: PL_INFO.hit_height */
#define HIT_HIGH		0		/* on the head */
#define HIT_MIDDLE		1
#define HIT_BOTTOM		2		/* on a shin or a foot */

#define STANCE_NONE		0xFF

/* PL_INFO.part: where the move is with its hit */
#define PT_START		0		/* before it can hit */
#define PT_HIT			1		/* it can hit now */
#define PT_END			2		/* after that */

/* PL_INFO.guard: how it would guard, 0 for not */
#define GUARD_STAND		1
#define GUARD_CROUCH	2

/* PL_INFO.jump_part and jump_way */
#define JP_START		0		/* not off the ground yet */
#define JP_UP			1
#define JP_DOWN			2
#define JP_LAND			3
#define JK_BANKOTSUBOU	1		/* 0 until its first jump */
#define JK_USUAL		2
#define JW_FRONT		0
#define JW_UP			1
#define JW_BACK			2

/* PL_INFO.fly: a hit throws it up; 0 for not */
#define FP_START		1
#define FP_UP			2
#define FP_DOWN			3
#define FP_LAND			4

/* what a player has come up against: PL_INFO.wall_touch */
#define WT_NONE			0
#define WT_HIT			1		/* it falls, or is thrown, against a wall */
#define WT_STOP			2		/* a wall or an edge only stops it */
#define WT_OVER			3		/* it goes over an edge */
#define WT_BREAK		4		/* as WT_HIT, at a wall that can break or burst */

/* what a throw drives a player into: PL_INFO.slam */
#define SLAM_NONE		0
#define SLAM_FLOOR		1
#define SLAM_WALL		2

/* a player's state, one per side */
typedef struct PL_INFO {
	Uint8	entry;			/* 00: 1 when a person plays this side */
	Uint8	chr;			/* 01: the character (chr_id.h) */
	Uint8	costume;		/* 02: its costume */
	Uint8	win;			/* 03: the rounds it has won */
	Float	x, y, z;		/* 04: where it stands */
	Float	speed;			/* 10: of the move being played */
	Sint32	ang;			/* 14 */
	Sint32	move_ang;		/* 18: the way its move goes: throws and walls are looked for along it */
	Sint32	dir;			/* 1c: the way it faces */
	Uint16	life;			/* 20: 0 once beaten */
	Uint16	damage;			/* 22: what it has taken so far; as much as its life and it is beaten */
	Uint16	heal;			/* 24: the life it is given back this frame */
	Sint16	combo_damage;	/* 26: the damage of the hits in a row */
	Uint16	loss;			/* 28: the life just lost, which the gauge still shows, */
	Uint16	gain;			/* 2a: and the life just given back */
	Uint16	motion;			/* 2c: the motion of the move */
	Uint16	move;			/* 2e: the move being played */
	Uint16	move_next;		/* 30: the move asked for, 0xFFFF for none */
	Uint8	move_from;		/* 32: the move comes from the other player (throws) */
	Uint8	act;			/* 33: what it is doing (ACT_) */
	Uint8	crouch;			/* 34: 1 in a crouch */
	Uint8	face_down;		/* 35: how it lies: 1 on its face, 0 on its back */
	Uint8	head_down;		/* 36: 1 with its body upside down: found as it is sent at a wall, or set by a motion's script */
	Uint8	view_side;		/* 37: view_side_get as it lies */
	Uint8	att_side;		/* 38: the side its attack comes from, 1 or 2; 0 the front */
	Uint8	part;			/* 39: the move's part (PT_) */
	Sint8	foot;			/* 3a: which foot, or side, is in front */
	Uint8	move_stat;		/* 3b: where the move is (MV_) */
	Uint8	move_new;		/* 3c: the move has just been set */
	Uint8	att_landed;		/* 3d: att_landed, a frame late */
	Uint8	att_hit;		/* 3e: the attack connected */
	Uint8	touch;			/* 3f: its body touches the other's (body_touch_ck) */
	Uint8	wall_touch;		/* 40: what it has come up against (WT_) */
	Uint8	guard;			/* 41: how to guard (GUARD_) */
	Uint8	jump_part;		/* 42: a jump's part (JP_) */
	Uint8	jump_kind;		/* 43: how it jumps, jump_data's row (JK_) */
	Uint8	jump_way;		/* 44: which way it jumps (JW_) */
	Uint8	hit_kind;		/* 45: how it is hit (HIT_) */
	Uint8	fly;			/* 46: thrown up by a hit: the part of that (FP_) */
	Uint8	hit_height;		/* 47: how high the part is that was hit (hit_height_set) */
	Uint8	free;			/* 48: the reel or guard is over, a move may come */
	Uint8	hold_ok;		/* 49: its attack can be held now */
	Uint8	lying;			/* 4a: it lies, for the moves against one who does */
	Uint8	fall;			/* 4b: falling (FALL_) */
	Uint8	edge_drop;		/* 4c: over an edge (ED_) */
	Uint8	unk_4D;
	Uint16	att_height;		/* 4e: the attack's height (ATT_HIGH, ATT_MID, ATT_LOW) */
	Uint16	hit_move;		/* 50: hit_move, a frame late */
	Uint8	wall_part;		/* 52: how much of it is at a wall: 7 all; while fall is 0, 5 both sides */
	Uint8	disp;			/* 53: its model is drawn */
	Uint8	let_go;			/* 54: a throw lets go of it this frame */
	Uint8	turn_on;		/* 55: its motion lets it turn to the other */
	Uint8	hit_no;			/* 56: which hit of a throw this is */
	Uint8	turn_way;		/* 57: which way to turn: 0 the angle grows, 1 it falls; not read */
	Uint8	hold_no;
	Uint8	unk_59;			/* 59: only ever cleared */
	Uint8	hit;			/* 5a: it took a hit this frame */
	Uint8	ukemi;			/* 5b: how the fall is broken (ukemi_ck) */
	Uint8	fall_done;		/* 5c: the fall's end has been counted */
	Uint8	combo_on;		/* 5d: its hits are one combo */
	Uint8	combo;			/* 5e: hits in the combo */
	Uint8	combo_new;		/* 5f: the combo has just begun */
	Uint8	free_used;		/* 60: a reel gave way to a move this frame */
	Uint8	slot;			/* 61: the data slot the character's file is in */
	Uint8	stance;			/* 62: which of its own stances it stands in (the attack record of the move), STANCE_NONE for none */
	Uint8	slam;			/* 63: a throw drives it into something this frame (SLAM_) */
	Uint8	damage_kind;	/* 64: damage_kind, a frame late */
	Uint8	throw_ok;		/* 65: so early in its attack that a throw still takes it */
	Uint8	unk_66[0x68 - 0x66];
} PL_INFO;

/* the place in a pair of the one that waits, by the slot of the one in play (its upper bit is that one's
   place) */
#define PARTNER_NO( slot )	( ( ( slot ) >> 1 ) ^ 1 )

typedef VECTOR PL_POS;

/* where a player stands, as a VECTOR */
#define PL_PLACE( pl )	( ( VECTOR * )&pl_info[pl].x )

/* PL_INFO.edge_drop */
#define ED_NONE			0
#define ED_DROP			1
#define ED_LAND			2		/* down from it */

/* PL_INFO.wall_part. Others are only some of it */
#define WALL_PART_SIDES	5		/* both sides, while fall is FALL_NONE */
#define WALL_PART_ALL	7

#define UKEMI_ON		0x80	/* in PL_INFO.ukemi: the fall is broken; the rest is how */

/* PL_INFO.fall */
#define FALL_NONE		0
#define FALL_DOWN		1
#define FALL_AIR		2		/* its move has it off the ground (pl_air_set) */
#define FALL_FLY		3		/* thrown up */

/* each side's (pl_wait): the game over waits while either is busy */
typedef struct PL_WAIT {
	Uint8	unk_00;
	Uint8	busy;			/* 01 */
	Uint8	unk_02[3];
} PL_WAIT;

typedef struct {
	Uint8	unk_00, unk_01;		/* set to 0xFF, never read */
} UNK_PAIR;

/* 0xFF for none (game_pairs_clear, sel_init). Only its start is ever addressed: it is one struct */
typedef struct {
	UNK_PAIR unk_00[7];
} UNK_PAIRS;

/* PL_INFO.move_stat: where the move is */
#define MV_PLAY		0
#define MV_END		1		/* over: the next one is set (pl_move_next) */
#define MV_CANCEL		2		/* another may come out of it now */
#define MV_CUT		3		/* as it begins: the move before it was cut short */

#define OPP_MAX			12		/* a game's matches */

#endif
