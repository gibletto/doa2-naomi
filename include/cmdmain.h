/* A player's lever and buttons read as commands (cmdmain.c): the lists of them (cmdlist.c), and the codes they
   are written in. */
#ifndef CMDMAIN_H
#define CMDMAIN_H

#include "types.h"

/* a move's command being read backwards, against the history from its newest change */
typedef struct CMD_READ {
	Uint8	*p;				/* 00: the next byte of the command, read downwards */
	Uint8	ng;				/* 04: 1 once it can't be this command */
	Uint8	ok;				/* 05: 1 once all of it is found */
	Uint8	used;			/* 06: CR_LEVER, CR_BUTTON: what this frame has answered for */
	Uint8	no;				/* 07: the change being looked at */
	Uint8	next;			/* 08: the one before it */
	Uint8	no0, next0;		/* 09: where the reading starts, for the next command */
	Sint16	time;			/* 0c: frames left to find the rest in */
	Sint16	past;			/* 0e: frames gone back */
	Sint16	rest;			/* 10: those of them in this change */
	Sint16	past0, rest0;	/* 12 */
} CMD_READ;

#define CR_LEVER	1
#define CR_BUTTON	2

/* a command's codes; each stands after its parameters, as the command is read backwards */
enum {
	CC_TIME,
	CC_WAIT,
	CC_TRG_SAME,
	CC_TRG_ANY,
	CC_ON_SAME,
	CC_ON_ANY,
	CC_PUSH_SAME,
	CC_LONG_SAME,
	CC_LONG_ALL,
	CC_TRG_NEXT,
	CC_TRG_NEXT_ALL,
	CC_ON_NEXT,
	CC_ON_NEXT_ALL,
	CC_TRG_NOT,
	CC_TRG_NOT_ALL,
	CC_PUSH_NEXT,
	CC_REQ_TIME,
	CC_REQ,
	CC_MOVE_TIME,
	CC_MOVE,
	CC_OPP_MOVE_TIME,
	CC_NG,
	CC_BACK_CK,
	CC_OPP_DOWN_CK,
	CC_CROUCH_NOT,
	CC_CROUCH_CK,
	CC_STAT_CK,
	CC_FRAME_CK,
	CC_NOP1,
	CC_TURN_SET,
	CC_NOP2,
	CC_END,
	CC_FRONT_CK,
	CC_SIDE_CK,
	CC_SIDE_NOT,
	CC_MOVE_NOT,
	CC_OPP_ACT_TIME,
	CC_OPP_HIGH,
	CC_TAG_CK,
	CC_DOWN_ATT_CK,
	CC_TAG_CK2,
	CC_GENFU_CK,
	CC_TAG_CK3,
	CC_OPP_CHR_MOVE
};

/* the lists of commands by what the player is doing */
enum {
	CMD_LIST_LEVER,			/* free, with no button pressed */
	CMD_LIST_STUN,
	CMD_LIST_TURNED_LEVER,	/* the same two with the back turned: no button, */
	CMD_LIST_TURNED,		/* and any */
	CMD_LIST_ATT,			/* in an attack, with no button newly pressed */
	CMD_LIST_THROW,
	CMD_LIST_HOLD_HIT,
	CMD_LIST_JUMP_START,	/* a jump before it leaves the ground, then by the way it goes */
	CMD_LIST_JUMP,
	CMD_LIST_JUMP_FRONT,
	CMD_LIST_JUMP_BACK,
	CMD_LIST_DOWN,			/* lying on its back, by view_side, */
	CMD_LIST_DOWN_SIDE,
	CMD_LIST_DOWN_FACE,		/* and on its face */
	CMD_LIST_DOWN_FACE_SIDE,
	CMD_LIST_GETUP,			/* the attacks out of getting up */
	CMD_LIST_THROWN,		/* the other's list: out of its throw or hold */
	CMD_LIST_OTHER,
	CMD_LIST_GUARD,
	CMD_LIST_B1,			/* free, by the buttons pressed */
	CMD_LIST_B2,
	CMD_LIST_B3,
	CMD_LIST_B12,
	CMD_LIST_B13,
	CMD_LIST_B23,
	CMD_LIST_B123,
	CMD_LIST_ATT_B1,		/* the same in an attack */
	CMD_LIST_ATT_B2,
	CMD_LIST_ATT_B3,
	CMD_LIST_ATT_B12,
	CMD_LIST_ATT_B13,
	CMD_LIST_ATT_B23,
	CMD_LIST_ATT_B123,
	CMD_LIST_MAX,
	/* after them, eight for each stance of the character's own: no button, and by the buttons */
	CMD_LIST_STANCE = CMD_LIST_MAX,
	CMD_LIST_STANCE_B1,
	CMD_LIST_STANCE_B2,
	CMD_LIST_STANCE_B3,
	CMD_LIST_STANCE_B12,
	CMD_LIST_STANCE_B13,
	CMD_LIST_STANCE_B23,
	CMD_LIST_STANCE_B123
};

extern Uint8 **cmd_list_tbl[];			/* the command lists all characters have */
extern Uint16 chr_free_move_top[];		/* the first of each character's own moves for before the round */

extern void cmd_main( void ) ;
extern void cmd_free( void ) ;
extern void cmd_stance( void ) ;
extern void cmd_free_first( void ) ;
extern void cmd_stance_first( void ) ;
extern void hit_side_move_set( void ) ;
extern void ukemi_ck( void ) ;
extern void cmd_jump( void ) ;
extern void cmd_down( void ) ;
extern void down_move_set( void ) ;
extern void cmd_getup( void ) ;
extern void down_wait( void ) ;
extern void cmd_speed( void ) ;
extern void guard_trg_init( void ) ;
extern void guard_trg_main( void ) ;
extern void guard_set( void ) ;
extern Uint8 hist_on( Sint16 n ) ;
extern Uint8 hist_trg( Sint16 n ) ;
extern Uint8 hist_trg2( Sint16 n ) ;
extern void cmd_list_read( Sint32 no ) ;
extern void cmd_list_read2( Sint32 no, Sint32 no2 ) ;
extern void cmd_list_read_opp( Sint32 no ) ;
extern void cmd_read( Uint8 n, Uint8 **list ) ;
extern Uint8 cmd_turn( Uint8 a ) ;
extern void cr_use( Uint8 a, CMD_READ *cr ) ;
extern Uint8 cr_on( CMD_READ *cr ) ;
extern Uint8 cr_trg( CMD_READ *cr ) ;
extern Uint8 cr_trg2( CMD_READ *cr ) ;
extern void cr_skip( Sint16 n, CMD_READ *cr ) ;
extern void cr_time( CMD_READ *cr ) ;
extern void cr_wait( CMD_READ *cr ) ;
extern void cr_trg_same( CMD_READ *cr ) ;
extern void cr_trg_any( CMD_READ *cr ) ;
extern void cr_on_same( CMD_READ *cr ) ;
extern void cr_on_any( CMD_READ *cr ) ;
extern void cr_push_same( CMD_READ *cr ) ;
extern void cr_long_same( CMD_READ *cr ) ;
extern void cr_long_all( CMD_READ *cr ) ;
extern void cr_trg_next( CMD_READ *cr ) ;
extern void cr_trg_next_all( CMD_READ *cr ) ;
extern void cr_on_next( CMD_READ *cr ) ;
extern void cr_on_next_all( CMD_READ *cr ) ;
extern void cr_trg_not( CMD_READ *cr ) ;
extern void cr_trg_not_all( CMD_READ *cr ) ;
extern void cr_push_next( CMD_READ *cr ) ;
extern void cr_req_time( CMD_READ *cr ) ;
extern void cr_req( CMD_READ *cr ) ;
extern void cr_move_time( CMD_READ *cr ) ;
extern void cr_move_not( CMD_READ *cr ) ;
extern void cr_move( CMD_READ *cr ) ;
extern void cr_opp_move_time( CMD_READ *cr ) ;
extern void cr_opp_chr_move( CMD_READ *cr ) ;
extern void cr_opp_act_time( CMD_READ *cr ) ;
extern void cr_opp_high( CMD_READ *cr ) ;
extern void cr_ng( CMD_READ *cr ) ;
extern void cr_back_ck( CMD_READ *cr ) ;
extern void cr_front_ck( CMD_READ *cr ) ;
extern void cr_side_ck( CMD_READ *cr ) ;
extern void cr_side_not( CMD_READ *cr ) ;
extern void cr_tag_ck( CMD_READ *cr ) ;
extern void cr_tag_ck2( CMD_READ *cr ) ;
extern void cr_tag_ck3( CMD_READ *cr ) ;
extern void cr_genfu_ck( CMD_READ *cr ) ;
extern void cr_down_att_ck( CMD_READ *cr ) ;
extern void cr_crouch_ck( CMD_READ *cr ) ;
extern void cr_crouch_not( CMD_READ *cr ) ;
extern void cr_stat_ck( CMD_READ *cr ) ;
extern void cr_frame_ck( CMD_READ *cr ) ;
extern void cr_opp_down_ck( CMD_READ *cr ) ;
extern void cr_turn_set( CMD_READ *cr ) ;
extern void cr_end( CMD_READ *cr ) ;
extern void cr_prev( CMD_READ *cr ) ;
extern void cr_back( Sint16 n, CMD_READ *cr ) ;
extern void cr_hold_end( CMD_READ *cr ) ;
extern void turn_opp_set( void ) ;
extern void cmd_queue_init( void ) ;
extern Sint32 guard_move_ck( void ) ;
extern void cmd_queue_next( void ) ;
extern void next_ok_init( void ) ;
extern void free_way_main( void ) ;
extern void free_way_start( void ) ;
extern void helena_way_start( void ) ;
extern void hold_count( Sint32 pl ) ;
extern void free_way_end( void ) ;
extern void cmd_guard( void ) ;

#endif
