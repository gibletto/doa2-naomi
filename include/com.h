/* The computer player (com.c), and the scripts it and a storyboard's fighters play. */
#ifndef COM_H
#define COM_H

#include "types.h"
#include "player.h"

/* a step of a script a player's moves are read from (com_script) */
typedef struct CMD_SCRIPT {
	Uint16	op;				/* SC_ */
	Uint16	arg;
} CMD_SCRIPT;

/* the steps, 0x55 of them (com_script). A script goes on at once after a step that has nothing to wait for */
#define SC_MOVE			0x00	/* once free: this move */
#define SC_MOVE_BACK	0x01	/* the same with the back turned */
#define SC_NEXT			0x02	/* this move out of the one being played */
#define SC_MOVE_JUMP	0x03	/* this move out of a jump, once in ACT_JUMP */
#define SC_MOVE_NOW		0x04	/* this move whatever the player is doing */
#define SC_THROW		0x05	/* a throw: the character's own numbers start at com_throw_tbl */
#define SC_HOLD			0x06	/* this move, timed to the other player's */
#define SC_MOVE_LYING	0x07	/* once free: this move if the other has PL_INFO.lying */
#define SC_WAIT			0x08	/* frames to stand free */
#define SC_WAIT_RAND	0x09	/* the same, up to so many */
#define SC_WAIT_LEVEL	0x0A	/* the same, fewer the harder the game */
#define SC_WAIT_NEXT	0x0B	/* frames to wait once the next move can be asked for */
#define SC_WAIT_NEXT_RAND	0x0C	/* the same, up to so many */
#define SC_KEEP			0x0D	/* frames to go on asking for the last move */
#define SC_KEEP_RAND	0x0E	/* the same, up to so many */
#define SC_KEEP_LEVEL	0x0F	/* the same, fewer the harder the game */
#define SC_KEEP_OPP_ACT	0x10	/* go on asking for the last move until the other is doing this (ACT_) */
#define SC_KEEP_OPP_ATT	0x11	/* the same until the other's attack is over */
#define SC_MOVE_TIME	0x12	/* until the move is this many frames in */
#define SC_ACT_NEXT		0x13	/* this is what the player does next, or the script ends */
#define SC_MOVE_NEXT	0x14	/* this is the move played next, or the script ends */
#define SC_HIT2			0x15	/* until the attack connects */
#define SC_HIT			0x16	/* until the attack connects */
#define SC_MISS			0x17	/* until it is over without connecting */
#define SC_OPP_ATT_END	0x18	/* until the other's attack is over */
#define SC_SET			0x19	/* another script */
#define SC_HIT2_SET		0x1A	/* another script once the attack connects */
#define SC_HIT_SET		0x1B	/* the same */
#define SC_MISS_SET		0x1C	/* another script if it does not */
#define SC_MOVE_SET		0x1D	/* so many steps {move, script} follow: the one for the move played */
#define SC_LIST			0x1E	/* once free: a move of this list (COM_WORK.move_list) */
#define SC_LIST_NEXT	0x1F	/* the same out of the move being played */
#define SC_NOP			0x20
#define SC_CALL			0x21	/* another script, and back after it */
#define SC_END			0x22
#define SC_FRONT_SET	0x23	/* another script unless the back is turned */
#define SC_BACK_SET		0x24	/* another script with the back turned */
#define SC_NEXT_OK		0x25	/* the first move of this MD_NEXT_REC if it can be done, else its second */
#define SC_NEAR			0x26	/* go on only this close (COM_DIST) */
#define SC_FAR			0x27	/* go on only this far off */
#define SC_NEAR_SET		0x28	/* this close: the next step's script */
#define SC_FAR_SET		0x29	/* this far off: the next step's script */
#define SC_WALK			0x2A	/* frames to walk about for */
#define SC_WALK_RAND	0x2B	/* the same, up to so many */
#define SC_WALK_LEVEL	0x2C	/* the same, fewer the harder the game */
#define SC_UKEMI		0x2D	/* once it falls: how it breaks the fall (PL_INFO.ukemi) */
#define SC_OPP_LAND		0x2E	/* until the other is out of the air, two seconds at most */
#define SC_RUN			0x2F	/* run until this close */
#define SC_OPP_STAND_SET	0x30	/* another script by the other's PL_INFO.crouch */
#define SC_OPP_CROUCH_SET	0x31
#define SC_MOVE_CK		0x32	/* until this move is being played */
#define SC_OPP_MOVE_CK	0x33	/* the same of the other player */
#define SC_ACT_CK		0x34	/* until the player is doing this (ACT_) */
#define SC_OPP_ACT_CK	0x35	/* the same of the other player */
#define SC_TIME			0x36	/* frames, whatever the player is doing */
#define SC_GETUP		0x37	/* gets up this way (getup_move_get) */
#define SC_BACK			0x38	/* cmd_back */
#define SC_NOP2			0x39
#define SC_ROLL			0x3A	/* it will roll out of its fall (COM_WORK.roll) */
#define SC_OPP_LIGHT_SET	0x3B	/* another script by how light the other is (chr_light) */
#define SC_OPP_LIGHT_EQ_SET	0x3C
#define SC_OPP_HEAVY_EQ_SET	0x3D
#define SC_OPP_HEAVY_SET	0x3E
#define SC_GO			0x3F	/* so many steps on */
#define SC_HIT2_GO		0x40	/* from here as the _SET steps, but so many steps on */
#define SC_HIT_GO		0x41
#define SC_MISS_GO		0x42
#define SC_MOVE_GO		0x43
#define SC_NEAR_GO		0x44
#define SC_FAR_GO		0x45
#define SC_OPP_STAND_GO	0x46
#define SC_OPP_CROUCH_GO	0x47
#define SC_OPP_LIGHT_GO	0x48
#define SC_OPP_LIGHT_EQ_GO	0x49
#define SC_OPP_HEAVY_EQ_GO	0x4A
#define SC_OPP_HEAVY_GO	0x4B
#define SC_OPP_FRONT_GO	0x4C	/* by the other's back */
#define SC_OPP_BACK_GO	0x4D
#define SC_RAND_GO		0x4E	/* one of the so many steps that follow, each with how far to go from it */
#define SC_OPP_STUN_GO	0x4F	/* less than this left of the other's stun: the next step's */
#define SC_KEEP_MOVE	0x50	/* go on asking for the last move until the other player's ends */
#define SC_OPP_END		0x51	/* until the other player's move ends */
#define SC_NEXT_HIT		0x52	/* SC_NEXT once the attack connects */
#define SC_NEXT_MISS	0x53	/* SC_NEXT once it does not */
#define SC_FALL_SLOW	0x54	/* in ACT_STUN, a change of speed every so many frames */

#define COM_SCRIPT_COMMON	0xFC	/* scripts all characters share are numbered from here (com_common_script) */
enum {
	COM_SCRIPT_CROUCH = COM_SCRIPT_COMMON,
	COM_SCRIPT_GUARD,			/* guards until the other's attack is over: standing, */
	COM_SCRIPT_GUARD_LOW,		/* or low */
	COM_SCRIPT_TURN_GUARD,		/* the same with the back turned: it turns first */
	COM_SCRIPT_TURN_GUARD_LOW,
	COM_SCRIPT_TURN_HOLD_MID2,	/* turns, and holds */
	COM_SCRIPT_TURN_HOLD_LOW,
	COM_SCRIPT_HOLD_MID2,
	COM_SCRIPT_HOLD_MID,
	COM_SCRIPT_GUARD_OPP,		/* guards standing or low, as the other stands */
	COM_SCRIPT_HIGH,			/* attacks: high, by either button, */
	COM_SCRIPT_B2_MID,
	COM_SCRIPT_B3_MID,
	COM_SCRIPT_LOW,				/* low, */
	COM_SCRIPT_MID,				/* or middle, by either */
	COM_SCRIPT_LOG_GUARD,		/* guards against what its log says comes: one that is neither middle nor low, */
	COM_SCRIPT_LOG_GUARD_MID,
	COM_SCRIPT_LOG_GUARD_LOW
};

/* a computer player's strength */
typedef struct COM_LEVEL {
	Uint8	att_wait;		/* 00: frames between its attacks, */
	Uint8	att_rand;		/* 01: and up to so many more */
	Uint8	quick_wait;		/* 02: the same for a quick one */
	Uint8	quick_rand;		/* 03 */
	Uint8	wait;			/* 04: frames it waits before a string's next move, */
	Uint8	wait_rand;		/* 05: and up to so many more */
	/* times in 256 (com_rate_ck): */
	Uint8	walk;			/* 06: it walks up to the other player */
	Uint8	follow;			/* 07: it goes on with a move of its own after its attack */
	Uint8	quick;			/* 08: its next wait is a quick one (COM_WORK.quick) */
	Uint8	expect;			/* 09: it is ready for an attack it has seen, */
	Uint8	expect_add;		/* 0a: and more each time it sees that again */
	Uint8	see;			/* 0b: it sees what attack is coming, */
	Uint8	see_add;		/* 0c: and so many more at the 42nd frame of it */
	Uint8	next;			/* 0d: it goes on with a string */
	Uint8	unk_0E;			/* 0e: not read */
	Uint8	throw_break;	/* 0f: it breaks a throw, more seldom out of an attack or a hold */
	Uint8	speed;			/* 10: it moves faster */
	Uint8	wait_cut;		/* 11: its wait lying down gets shorter */
	Uint8	getup;			/* 12: it gets up */
	Uint8	getup_att;		/* 13: it attacks as it gets up */
	Uint8	air_att;		/* 14: it attacks one in the air, */
	Uint8	down_att;		/* 15: and one who lies */
	Uint8	ukemi;			/* 16: it breaks its fall, */
	Uint8	ukemi_add;		/* 17: and more often the longer the fall, by its high half */
	Sint8	add_held;		/* 18: added to the weight of what just failed (com_rate_add): held, */
	Sint8	add_guard;		/* 19: guarded, */
	Sint8	add_miss;		/* 1a: or missed */
} COM_LEVEL;

/* COM_MOVE.kind: a condition on the move, or what it stands for (com_move_ck) */
enum {
	COM_MOVE_ANY,
	COM_MOVE_BACK,		/* with the back turned */
	COM_MOVE_JUMP,		/* while the player is in ACT_JUMP */
	COM_MOVE_THROW,		/* one of the character's throws, counted from the first */
	COM_MOVE_LYING,		/* with the other player lying (PL_INFO.lying) */
	COM_MOVE_SCRIPT,	/* a script's number */
	COM_MOVE_8 = 8,
	COM_MOVE_END
};

/* a computer player's lists of moves, each character's own (COM_DATA.list), by when they are picked */
enum {
	COM_LIST_ATT,			/* 0: high and mid attacks: up to COM_PARAM.dist[0] away, */
	COM_LIST_ATT2,			/* 1: up to dist[1], */
	COM_LIST_ATT3,			/* 2: up to dist[2] */
	COM_LIST_LOW,			/* 3: low attacks, the same */
	COM_LIST_LOW2,
	COM_LIST_LOW3,
	COM_LIST_THROW,			/* 6: throws: at one who stands, none twice before all have been picked (com_open_get), */
	COM_LIST_THROW_LOW,		/* 7: who crouches, */
	COM_LIST_THROW_SIDE,	/* 8: who doesn't face along the view; */
	COM_LIST_THROW_LATE,	/* 9: once the other is slow to act: at one who stands */
	COM_LIST_THROW_LATE_LOW,	/* 10: or crouches */
	COM_LIST_HOLD,			/* 11: likely holds, by the place among the kinds (COM_ATT_HOLD): at one who stands, */
	COM_LIST_HOLD_LOW,		/* 12: who crouches. Empty in every character's file */
	COM_LIST_VS_ATT,		/* 13: against an attack that comes: any high or mid one, */
	COM_LIST_VS_MID3,		/* 14: hold_no 3, */
	COM_LIST_VS_MID2,		/* 15: 2, */
	COM_LIST_VS_LOW5,		/* 16: 5, */
	COM_LIST_VS_LOW4,		/* 17: 4, */
	COM_LIST_VS_LOW,		/* 18: any low one */
	COM_LIST_READY_ATT,		/* 19: against one it expected (com_attack): any high or mid one, */
	COM_LIST_READY_MID3,	/* 20: hold_no 3 (2 has VS_MID2), */
	COM_LIST_READY_LOW,		/* 21: any low one */
	COM_LIST_VS_THROW,		/* 22: against a throw: from one who stands */
	COM_LIST_VS_THROW_LOW,	/* 23: or crouches */
	COM_LIST_VS_HOLD,		/* 24: against a hold: the same */
	COM_LIST_VS_HOLD_LOW,
	COM_LIST_VS_JUMP,		/* 26: against a jump */
	COM_LIST_AIR_HIGH,		/* 27: at one in the air: from COM_PARAM.high[0] over the floor, */
	COM_LIST_AIR,			/* 28: from high[1], */
	COM_LIST_AIR_LOW,		/* 29: below */
	COM_LIST_BACK,			/* 30: with its back turned: attacks */
	COM_LIST_BACK_TURN,		/* 31: or a turn, or a step */
	COM_LIST_DOWN,			/* 32: at one who lies (COM_DOWN): near, */
	COM_LIST_DOWN_FAR,		/* 33: further away */
	COM_LIST_NEXT_THROW,	/* 34: the string its throw begins, and the other's answer (COM_NEXT) */
	COM_LIST_NEXT_HOLD,		/* 35: and its hold */
	COM_LIST_LOG_HIGH0,		/* 36: against the attack its log says comes next: by the attack's hold_no */
	COM_LIST_LOG_HIGH1,
	COM_LIST_LOG_MID2,
	COM_LIST_LOG_MID3,
	COM_LIST_LOG_LOW4,
	COM_LIST_LOG_LOW5,
	COM_LIST_LOG_NONE,		/* 42: one of no height, */
	COM_LIST_LOG_HIGH,		/* 43: a high one no single hold takes */
	COM_LIST_LOG_HOLD,		/* 44: a hold: by one who stands */
	COM_LIST_LOG_HOLD_LOW,	/* 45: or crouches */
	COM_LIST_MAX
};

/* and those all characters share (com_common_list) */
#define COM_COMMON_ATT		4		/* against an attack out of getting up: taken for one that isn't low, */
#define COM_COMMON_LOW		5		/* for a low one, */
#define COM_COMMON_BACK_ATT	6		/* and the same with its back turned */
#define COM_COMMON_BACK_LOW	7

/* a move a computer player can pick (com_move_get) */
typedef struct COM_MOVE {
	Uint8	rate;			/* its weight among those open */
	Sint8	stance;			/* only with PL_INFO.stance at STANCE_NONE (-1) or 0 (1) */
	Sint16	move;
	Uint8	kind;			/* COM_MOVE_ */
	Uint8	level;			/* a bit for each difficulty it is open at, from bit 7 */
} COM_MOVE;

/* a string's step: what follows a move, or answers it when it is the other player's */
typedef struct COM_NEXT {
	Uint16	move;			/* 0xFFFF the end */
	Sint16	next;
	Sint16	answer;
} COM_NEXT;

/* the weights the four kinds are picked by (COM_ATT to COM_ATT_HOLD) */
typedef struct COM_RATE {
	Uint8	rate[4];
	Sint16	total;
} COM_RATE;

typedef struct COM_PARAM {
	Float	dist[3];		/* 00: up to where each of a kind's three lists is for */
	Float	high[2];		/* 0c: heights over the floor, for hitting the other in the air */
	Uint8	rate[4];		/* 14: for COM_WORK's */
	Uint8	rate2[4];		/* 18 */
} COM_PARAM;

/* a move against a player lying down, for the time it has left there */
typedef struct COM_DOWN {
	Uint16	time;			/* picked with more than this left; the last is 0 */
	Sint16	move;
} COM_DOWN;

/* a list's moves, a bit each: those not picked yet, and all that are open to the player */
typedef struct COM_OPEN {
	Uint32	rest;
	Uint32	all;
} COM_OPEN;

/* what a character's file has for a computer player (slot section 9): addresses, once relocated */
typedef struct COM_DATA {
	Sint32	*list;			/* 00: the lists, of COM_MOVE and of COM_NEXT */
	Sint32	unk_04[2];		/* 04: the lists' address twice more; not read */
	COM_PARAM *param;		/* 0c */
	Sint32	unk_10[2];		/* 10: param's, the same */
	Sint32	*move_list;		/* 18: the lists its scripts pick from */
	Sint32	unk_1C[2];		/* 1c: and move_list's */
	CMD_SCRIPT **script;	/* 24 */
} COM_DATA;

/* the moves of the other player's that a computer player keeps */
#define COM_LOG_MAX		16

typedef struct COM_LOG {
	Uint16	move;
	Uint8	stance;			/* its crouch */
	Uint8	unk_03;
} COM_LOG;

#define COM_LOG_NONE	0xFF	/* no place in the log */

/* the lists whose moves are not picked twice before all have been (COM_WORK.open) */
enum {
	COM_OPEN_THROW, COM_OPEN_THROW_LOW, COM_OPEN_HOLD, COM_OPEN_HOLD_LOW, COM_OPEN_MAX
};

/* how a computer player's attack went (COM_WORK.att_result) */
enum {
	COM_RESULT_NONE,		/* no effect yet */
	COM_RESULT_HIT,
	COM_RESULT_GUARD,
	COM_RESULT_HELD
};

/* what the still player of training does (dummy_no; com_dummy). Nothing sets it, so it does none of this */
#define DUMMY_STAND			1		/* faces the other: stands, */
#define DUMMY_CROUCH		2		/* or crouches */
#define DUMMY_STAND2		3		/* as DUMMY_STAND */
#define DUMMY_BACK_STAND	4		/* the same with the back turned */
#define DUMMY_BACK_CROUCH	5
#define DUMMY_COM			11		/* from here on it fights as a computer player */

/* the kinds of attack a computer player tells apart, and picks from for its own (COM_RATE) */
enum {
	COM_ATT,			/* high or mid */
	COM_ATT_LOW,
	COM_ATT_THROW,			/* ACT_THROW_TRY */
	COM_ATT_HOLD,			/* ACT_HOLD */
	COM_ATT_NONE = 0xFF
};

/* a computer player's work */
typedef struct COM_WORK {
	Sint16	act_wait;		/* 00: frames until its next attack or hold */
	Uint8	wait_on;		/* 02: a string's next move is waiting, */
	Uint8	unk_03;
	Sint16	wait;			/* 04: this many frames more */
	Uint8	script_on;		/* 06: 1 while a script moves the player */
	Uint8	unk_07;
	Sint16	script_cnt;		/* 08: the script step's own counter */
	Uint8	unk_0A[2];
	CMD_SCRIPT *script;		/* 0c: the step it is on */
	CMD_SCRIPT *script_ret;	/* 10: where to go on after a script's end, NULL to stop */
	Uint8	getup_att_done;	/* 14: an attack while getting up has been thought of in this act */
	Uint8	down_done;		/* 15: the other has been attacked where it lies; 0 once it stands */
	Uint8	ukemi_on;		/* 16: set with a fall broken; not read */
	Uint8	quick;			/* 17: the next wait is a quick one */
	Uint8	att_broken;		/* 18: a hit broke its own attack, hold or throw */
	Uint8	first_wait;		/* 19: act_wait is the round's first, in which it stands still */
	Uint8	answer;			/* 1a: 0 a move of its own, 1 one against an attack; not read */
	Uint8	kind_pick;		/* 1b: the kind of move picked by weight, or of attack the other's is taken for */
	Uint8	follow_on;		/* 1c: it has attacked: com_follow is to pick what follows */
	Uint8	unk_1D;			/* 1d: read once (com_main), never set */
	Uint8	att_result;		/* 1e: how its attack went (COM_RESULT_) */
	Uint8	result_done;	/* 1f: the weights have been changed for it */
	Uint8	expect;			/* 20: the kind of attack it expects (COM_ATT), */
	Uint8	expect_rate;	/* 21: and how often it is ready for it */
	Uint8	expect2;		/* 22: the kind it expected before */
	Uint8	expect2_rate;	/* 23 */
	Uint8	act_from;		/* 24: the act before this one */
	Uint8	getup_att_rate;	/* 25: how often it takes the other's attack while getting up for one that isn't low */
	Uint8	jump_rate;		/* 26: how often it takes a jump for an attack */
	Uint8	odd_rate;		/* 27: how often it holds as for hold_no 3, not 2, */
	Uint8	odd_rate_low;	/* 28: and for 5, not 4 */
	Uint8	unk_29;
	COM_RATE rate;			/* 2a */
	COM_RATE rate2;			/* 30 */
	Uint8	unk_36[0x78 - 0x36];
	Sint32	*list;			/* 78: where the character's lists are, of COM_MOVE and of COM_NEXT */
	Sint32	*move_list;		/* 7c: the lists of COM_MOVE its scripts pick from */
	CMD_SCRIPT **script_list;	/* 80: the character's scripts */
	COM_PARAM *param;		/* 84 */
	COM_OPEN open[COM_OPEN_MAX];	/* 88 */
	COM_LOG	log[COM_LOG_MAX];	/* a8: what the other player did, round and round */
	Uint8	log_no;			/* e8: where the next goes */
	Uint8	log_on;			/* e9: the move being made isn't in it yet */
	Uint8	log_done;		/* ea: the log has been answered since the other's last move */
	Uint8	hold_on;		/* eb: 1 with a hold on its way */
	Sint8	hold_rate[4];	/* ec: how often it holds each way, in 100: against what hits it most */
	Sint8	hold_total;		/* f0: how often it holds at all, more with each hit taken */
	Uint8	tag_follow;		/* f1: it has just come in with the other in the air: it goes on at once */
	Uint8	unk_F2;			/* f2: only ever cleared */
	Uint8	roll;			/* f3: a script's choice to roll out of the fall */
	Uint8	unk_F4;			/* f4: only ever cleared */
	Uint8	log_late;		/* f5: it guards by the log, and goes on once the other is slow to act */
	Uint8	unk_F6[2];
} COM_WORK;

extern void com_init( Uint8 pl ) ;
extern Sint32 com_list_get( Uint8 pl, Uint8 no ) ;
extern void com_main( void ) ;
extern void com_opp_act( void ) ;
extern void com_follow( void ) ;
extern void com_back( void ) ;
extern void com_opp_free( void ) ;
extern void com_opp_late( void ) ;
extern void com_opp_air( void ) ;
extern void com_opp_down( void ) ;
extern void com_vs_getup( void ) ;
extern void com_list_set( Uint8 no ) ;
extern void com_common_set( Uint8 no ) ;
extern void com_next( Uint8 no ) ;
extern void com_next_set( COM_NEXT *list ) ;
extern void com_answer( Uint8 no ) ;
extern void com_answer_set( COM_NEXT *list ) ;
extern void com_script_set( Uint16 no ) ;
extern void com_script( void ) ;
extern void com_script_wait( void ) ;
extern void com_script_nop( void ) ;
extern void com_down( void ) ;
extern void com_down_wait( void ) ;
extern void com_speed( void ) ;
extern void com_hold( void ) ;
extern void com_hold_init( COM_WORK *com ) ;
extern void com_hold_learn( Sint8 n ) ;
extern void com_move_ca( void ) ;
extern void com_ukemi( void ) ;
extern void com_getup_att( void ) ;
extern Uint8 com_rate_ck( Uint16 n ) ;
extern Uint16 com_move_get( COM_MOVE *list ) ;
extern void com_open_set( Uint8 no, Uint8 n ) ;
extern void com_open_get( Uint8 no, Uint8 n ) ;
extern void com_stand( void ) ;
extern void com_near( void ) ;
extern void com_approach( void ) ;
extern void com_approach_stance( Float dist ) ;
extern void com_walk( Float dist ) ;
extern void com_step( void ) ;
extern void com_wall_ck( void ) ;
extern void com_attack( void ) ;
extern void com_attack_wait( void ) ;
extern void com_expect_set( Uint8 att ) ;
extern Uint8 com_expect_get( void ) ;
extern Uint8 com_att_get( Uint8 att ) ;
extern Uint8 com_att_ck( Uint8 att ) ;
extern Uint8 com_att_kind( void ) ;
extern void com_rate_init( COM_RATE *rate, Uint8 *src ) ;
extern void com_rate_add( COM_RATE *rate, Uint8 no, Sint8 n ) ;
extern void com_rate_add_all( COM_RATE *rate, Sint8 a, Sint8 b, Sint8 c, Sint8 d ) ;
extern Uint8 com_rate_get( COM_RATE *rate ) ;
extern Uint8 com_rate_get2( COM_RATE *rate ) ;
extern Uint8 com_still_ck( void ) ;
extern Uint8 com_miss_ck( PL_INFO *p ) ;
extern void com_learn_init( void ) ;
extern void com_log_again( void ) ;
extern void com_log( void ) ;
extern Uint8 com_log_next( Uint8 n ) ;
extern void com_log_answer( Uint8 no ) ;
extern void com_dummy( void ) ;
extern Sint32 com_tag_ck( void ) ;
extern void com_side( void ) ;
extern void com_guard( void ) ;
extern void com_hold_answer( void ) ;
extern void com_ready_init( void ) ;
extern Sint32 com_opp_free_ck( void ) ;
extern void com_ready_move( void ) ;
extern void com_ready_nop( void ) ;
extern void com_ready( void ) ;
extern Uint16 com_no_move( void ) ;
extern Uint16 com_move_ck( Uint16 move, Uint8 kind ) ;

/* its tables */
extern Uint16 com_down_move[];		/* a move against one lying down, by character */
extern COM_LEVEL com_level_demo[];
extern COM_LEVEL *com_level_tbl[];		/* by the game's difficulty */

extern CMD_SCRIPT *com_common_script[];
extern Sint16 com_throw_tbl[];			/* each character's first throw */
extern Sint16 com_tag_throw[];			/* and those made with the partner (tag_throw_ck), 0 for none */
extern Sint16 com_tag_throw2[];
extern Sint16 com_tag_throw3[];
extern Sint32 com_ca_rate[];			/* by the difficulty, in 100 */
extern Sint32 com_common_list[];			/* where the lists all characters share are */

#endif
