/* The commands all characters have, which are looked for after the character's own: for each state of a player
   (CMD_LIST_) the commands that count in it, the ones to try first of them first. */
#include "types.h"
#include "movedata.h"
#include "command.h"
#include "cmdmain.h"

/* a move's number in a command, and the byte its reading starts from */
#define CMD_MOVE( move )	( move ) & 0xFF, ( move ) >> 8
#define CMD( cmd )			&cmd[sizeof( cmd ) - 1]

/* the commands. Each is read from its end, the newest input first, so the move it gives stands at its start */
static Uint8 cmd_crouch[] = { CMD_MOVE( MOVE_CROUCH ), CC_END, CMD_DOWN, CC_ON_SAME } ;
static Uint8 cmd_front[] = { CMD_MOVE( MOVE_FRONT ), CC_END, CMD_RIGHT, CC_ON_SAME } ;
static Uint8 cmd_turned_front[] = { CMD_MOVE( MOVE_TURNED_FRONT ), CC_END, CMD_RIGHT, CC_ON_SAME } ;
static Uint8 cmd_turned_front2[] = { CMD_MOVE( MOVE_TURNED_FRONT ), CC_END, CMD_UP | CMD_RIGHT, CC_ON_SAME } ;
static Uint8 cmd_crouch_front[] = { CMD_MOVE( MOVE_CROUCH_FRONT ), CC_END, CMD_DOWN | CMD_RIGHT, CC_ON_SAME } ;
static Uint8 cmd_dash_front[] = {
	CMD_MOVE( MOVE_DASH_FRONT ), CC_END, CMD_RIGHT, CC_TRG_NEXT, 0, CC_ON_NEXT, 16, CC_TIME, CMD_RIGHT, CC_TRG_SAME,
	CC_SIDE_NOT,
} ;
static Uint8 cmd_dash_back[] = {
	CMD_MOVE( MOVE_DASH_BACK ), CC_END, CMD_LEFT, CC_TRG_NEXT, 0, CC_ON_NEXT, 16, CC_TIME, CMD_LEFT, CC_TRG_SAME,
	CC_SIDE_NOT,
} ;
static Uint8 cmd_crouch_dash_back[] = {
	CMD_MOVE( MOVE_CROUCH_DASH_BACK ), CC_END, CMD_LEFT, CC_TRG_ANY, 0, CC_TRG_SAME, 16, CC_TIME,
	CMD_DOWN | CMD_LEFT, CC_TRG_SAME, CC_SIDE_NOT,
} ;
static Uint8 cmd_crouch_dash_back2[] = {
	CMD_MOVE( MOVE_CROUCH_DASH_BACK ), CC_END, CMD_DOWN | CMD_RIGHT, CMD_DOWN | CMD_LEFT, CC_TRG_NOT,
	CMD_DOWN, CC_TRG_SAME, 16, CC_TIME, CMD_DOWN | CMD_LEFT, CC_TRG_SAME, CC_SIDE_NOT,
} ;
static Uint8 cmd_crouch_dash_back3[] = {
	CMD_MOVE( MOVE_CROUCH_DASH_BACK ), CC_END, CMD_DOWN | CMD_RIGHT, CMD_LEFT, CC_TRG_NOT, CMD_DOWN, CC_TRG_SAME,
	16, CC_TIME, CMD_DOWN | CMD_LEFT, CC_TRG_SAME, CC_SIDE_NOT,
} ;
static Uint8 cmd_crouch_dash_front[] = {
	CMD_MOVE( MOVE_CROUCH_DASH_FRONT ), CC_END, CMD_RIGHT, CC_TRG_ANY, 0, CC_TRG_SAME, 16, CC_TIME,
	CMD_DOWN | CMD_RIGHT, CC_TRG_SAME, CC_SIDE_NOT,
} ;
static Uint8 cmd_crouch_dash_front2[] = {
	CMD_MOVE( MOVE_CROUCH_DASH_FRONT ), CC_END, CMD_DOWN | CMD_LEFT, CMD_DOWN | CMD_RIGHT, CC_TRG_NOT,
	CMD_DOWN, CC_TRG_SAME, 16, CC_TIME, CMD_DOWN | CMD_RIGHT, CC_TRG_SAME, CC_SIDE_NOT,
} ;
static Uint8 cmd_crouch_dash_front3[] = {
	CMD_MOVE( MOVE_CROUCH_DASH_FRONT ), CC_END, CMD_DOWN | CMD_LEFT, CMD_RIGHT, CC_TRG_NOT, CMD_DOWN, CC_TRG_SAME,
	16, CC_TIME, CMD_DOWN | CMD_RIGHT, CC_TRG_SAME, CC_SIDE_NOT,
} ;
static Uint8 cmd_crouch_dash_back4[] = {
	CMD_MOVE( MOVE_CROUCH_DASH_BACK ), CC_END, CMD_DOWN | CMD_LEFT, CC_PUSH_NEXT, 0, CC_ON_SAME, 10, CC_TIME,
	CMD_DOWN | CMD_LEFT, CC_PUSH_NEXT, CC_SIDE_NOT,
} ;
static Uint8 cmd_crouch_dash_back5[] = {
	CMD_MOVE( MOVE_CROUCH_DASH_BACK ), CC_END, CMD_DOWN, CC_ON_SAME,
	CMD_DOWN | CMD_RIGHT, CMD_DOWN | CMD_LEFT, CC_TRG_NOT, CMD_DOWN, CC_TRG_SAME, 16, CC_TIME,
	CMD_DOWN | CMD_LEFT, CC_TRG_SAME, CC_SIDE_NOT,
} ;
static Uint8 cmd_run[] = {
	CMD_MOVE( MOVE_RUN ), CC_END, CMD_MOVE( MOVE_DASH_FRONT ), CC_MOVE_TIME, 10, CMD_RIGHT, CC_LONG_SAME,
} ;
static Uint8 cmd_turned_dash_front[] = {
	CMD_MOVE( MOVE_TURNED_DASH_FRONT ), CC_END, CMD_RIGHT, CC_TRG_NEXT, 0, CC_ON_NEXT, 16, CC_TIME,
	CMD_RIGHT, CC_TRG_SAME,
} ;
static Uint8 cmd_turned_crouch_dash_front[] = {
	CMD_MOVE( MOVE_TURNED_CROUCH_DASH_FRONT ), CC_END, CMD_DOWN | CMD_RIGHT, CC_PUSH_NEXT, 0, CC_ON_SAME, 16, CC_TIME,
	CMD_DOWN | CMD_RIGHT, CC_PUSH_NEXT,
} ;
static Uint8 cmd_turned_crouch_dash_front2[] = {
	CMD_MOVE( MOVE_TURNED_CROUCH_DASH_FRONT ), CC_END, CMD_DOWN, CC_ON_SAME,
	CMD_DOWN | CMD_LEFT, CMD_DOWN | CMD_RIGHT, CC_TRG_NOT, CMD_DOWN, CC_TRG_SAME, 16, CC_TIME,
	CMD_DOWN | CMD_RIGHT, CC_TRG_SAME,
} ;
static Uint8 cmd_jump_front[] = { CMD_MOVE( MOVE_JUMP_FRONT ), CC_END, CMD_UP | CMD_RIGHT, CC_PUSH_SAME } ;
static Uint8 cmd_jump_front2[] = {
	CMD_MOVE( MOVE_JUMP_FRONT ), CC_END, CMD_MOVE( MOVE_JUMP ), CC_REQ_TIME, 6, CC_TIME,
	CMD_UP | CMD_RIGHT, CC_PUSH_SAME, CMD_MOVE( MOVE_JUMP ), CC_REQ, CC_FRONT_CK,
} ;
static Uint8 cmd_jump_front3[] = {
	CMD_MOVE( MOVE_JUMP_FRONT ), CC_END, CMD_MOVE( MOVE_JUMP ), CC_REQ_TIME, 6, CC_TIME, CMD_RIGHT, CC_PUSH_SAME,
	CMD_MOVE( MOVE_JUMP ), CC_REQ, CC_FRONT_CK,
} ;
static Uint8 cmd_jump_front4[] = {
	CMD_MOVE( MOVE_JUMP_FRONT ), CC_END, CMD_RIGHT, CC_ON_SAME, 2, CC_TIME, CMD_UP, CC_TRG_SAME,
} ;
static Uint8 cmd_jump_back[] = { CMD_MOVE( MOVE_JUMP_BACK ), CC_END, CC_CROUCH_NOT, CMD_UP | CMD_LEFT, CC_TRG_SAME } ;
static Uint8 cmd_jump_back2[] = { CMD_MOVE( MOVE_JUMP_BACK ), CC_END, CC_CROUCH_NOT, CMD_UP | CMD_LEFT, CC_PUSH_SAME } ;
static Uint8 cmd_jump_back3[] = {
	CMD_MOVE( MOVE_JUMP_BACK ), CC_END, CMD_MOVE( MOVE_JUMP ), CC_REQ_TIME, 6, CC_TIME,
	CMD_UP | CMD_LEFT, CC_PUSH_SAME, CMD_MOVE( MOVE_JUMP ), CC_REQ, CC_FRONT_CK,
} ;
static Uint8 cmd_jump_back4[] = {
	CMD_MOVE( MOVE_JUMP_BACK ), CC_END, CMD_MOVE( MOVE_JUMP ), CC_REQ_TIME, 6, CC_TIME, CMD_LEFT, CC_PUSH_SAME,
	CMD_MOVE( MOVE_JUMP ), CC_REQ, CC_FRONT_CK,
} ;

/* no list has these */
static Uint8 cmd_jump_back5[] = {
	CMD_MOVE( MOVE_JUMP_BACK ), CC_END, CMD_LEFT, CC_ON_SAME, 2, CC_TIME, CMD_UP, CC_TRG_SAME,
} ;
static Uint8 cmd_jump_back6[] = {
	CMD_MOVE( MOVE_JUMP_BACK ), CC_END, CMD_UP | CMD_LEFT, CC_TRG_SAME, 0, CC_TRG_SAME, 16, CC_TIME,
	CMD_UP | CMD_LEFT, CC_TRG_SAME, CC_SIDE_NOT,
} ;
static Uint8 cmd_jump_back7[] = {
	CMD_MOVE( MOVE_JUMP_BACK ), CC_END, CMD_LEFT, CC_ON_SAME, CMD_DOWN | CMD_LEFT, CMD_UP | CMD_LEFT, CC_TRG_NOT,
	CMD_LEFT, CC_TRG_SAME, 16, CC_TIME, CMD_UP | CMD_LEFT, CC_TRG_SAME, CC_SIDE_NOT,
} ;

static Uint8 cmd_guard_high[] = { CMD_MOVE( MOVE_GUARD ), CC_END, CMD_B1, CC_TRG_SAME, CC_SIDE_NOT } ;
static Uint8 cmd_guard_low[] = {
	CMD_MOVE( MOVE_GUARD_LOW ), CC_END, CMD_DOWN, CC_ON_ANY, 1, CC_TIME, CMD_B1, CC_TRG_SAME, CC_SIDE_NOT,
} ;
static Uint8 cmd_back_guard[] = { CMD_MOVE( MOVE_BACK_GUARD ), CC_END, CMD_B1, CC_TRG_SAME, CC_SIDE_NOT } ;
static Uint8 cmd_back_guard2[] = {
	CMD_MOVE( MOVE_BACK_GUARD ), CC_END, CMD_MOVE( MOVE_TURNED_JUMP ), CC_REQ_TIME, 6, CC_TIME, CMD_B1, CC_TRG_SAME,
	CMD_MOVE( MOVE_TURNED_JUMP ), CC_REQ, CC_SIDE_NOT,
} ;
static Uint8 cmd_back_guard_low[] = {
	CMD_MOVE( MOVE_BACK_GUARD_LOW ), CC_END, CMD_DOWN, CC_ON_ANY, 1, CC_TIME, CMD_B1, CC_TRG_SAME, CC_SIDE_NOT,
} ;
static Uint8 cmd_tag_in[] = { CMD_MOVE( MOVE_TAG_IN ), CC_END, CMD_B1 | CMD_B2 | CMD_B3, CC_PUSH_SAME } ;
static Uint8 cmd_way_front_up[] = {
	CMD_MOVE( MOVE_FREE_WAY + ROUND_FRONT_UP ), CC_END, CMD_UP | CMD_RIGHT, CC_TRG_SAME, 12, CC_TIME,
	CMD_B1, CC_TRG_SAME, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_way_front_up2[] = {
	CMD_MOVE( MOVE_FREE_WAY + ROUND_FRONT_UP ), CC_END, CMD_MOVE( MOVE_JUMP_FRONT ), CC_REQ_TIME, 12, CC_TIME,
	CMD_B1, CC_TRG_SAME, CMD_MOVE( MOVE_JUMP_FRONT ), CC_REQ, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_way_front_up3[] = {
	CMD_MOVE( MOVE_FREE_WAY + ROUND_FRONT_UP ), CC_END, CMD_MOVE( MOVE_JUMP ), CC_REQ_TIME,
	CMD_UP | CMD_RIGHT, CC_TRG_SAME, 12, CC_TIME, CMD_B1, CC_TRG_SAME, CMD_MOVE( MOVE_JUMP ), CC_REQ, CC_FRONT_CK,
	CC_SIDE_NOT,
} ;
static Uint8 cmd_way_front_up4[] = {
	CMD_MOVE( MOVE_FREE_WAY + ROUND_FRONT_UP ), CC_END, CMD_MOVE( MOVE_JUMP ), CC_REQ_TIME, CMD_RIGHT, CC_TRG_SAME,
	12, CC_TIME, CMD_B1, CC_TRG_SAME, CMD_MOVE( MOVE_JUMP ), CC_REQ, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_way_front_up5[] = {
	CMD_MOVE( MOVE_FREE_WAY + ROUND_FRONT_UP ), CC_END, CMD_MOVE( MOVE_JUMP_BACK ), CC_REQ_TIME,
	CMD_UP | CMD_RIGHT, CC_TRG_SAME, 12, CC_TIME, CMD_B1, CC_TRG_SAME, CMD_MOVE( MOVE_JUMP_BACK ), CC_REQ,
	CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_way_up[] = {
	CMD_MOVE( MOVE_FREE_WAY + ROUND_UP ), CC_END, CMD_UP, CC_TRG_SAME, 12, CC_TIME, CMD_B1, CC_TRG_SAME, CC_FRONT_CK,
	CC_SIDE_NOT,
} ;
static Uint8 cmd_way_up2[] = {
	CMD_MOVE( MOVE_FREE_WAY + ROUND_UP ), CC_END, CMD_MOVE( MOVE_JUMP ), CC_REQ_TIME, 12, CC_TIME,
	CMD_B1, CC_TRG_SAME, CMD_MOVE( MOVE_JUMP ), CC_REQ, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_way_up3[] = {
	CMD_MOVE( MOVE_FREE_WAY + ROUND_UP ), CC_END, CMD_MOVE( MOVE_JUMP_BACK ), CC_REQ_TIME, CMD_UP, CC_TRG_SAME,
	12, CC_TIME, CMD_B1, CC_TRG_SAME, CMD_MOVE( MOVE_JUMP_BACK ), CC_REQ, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_way_back_up[] = {
	CMD_MOVE( MOVE_FREE_WAY + ROUND_BACK_UP ), CC_END, CMD_UP | CMD_LEFT, CC_TRG_SAME, 12, CC_TIME,
	CMD_B1, CC_TRG_SAME, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_way_back_up2[] = {
	CMD_MOVE( MOVE_FREE_WAY + ROUND_BACK_UP ), CC_END, CMD_MOVE( MOVE_JUMP_BACK ), CC_REQ_TIME, 12, CC_TIME,
	CMD_B1, CC_TRG_SAME, CMD_MOVE( MOVE_JUMP_BACK ), CC_REQ, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_way_back_up3[] = {
	CMD_MOVE( MOVE_FREE_WAY + ROUND_BACK_UP ), CC_END, CMD_MOVE( MOVE_JUMP ), CC_REQ_TIME,
	CMD_UP | CMD_LEFT, CC_TRG_SAME, 12, CC_TIME, CMD_B1, CC_TRG_SAME, CMD_MOVE( MOVE_JUMP ), CC_REQ, CC_FRONT_CK,
	CC_SIDE_NOT,
} ;
static Uint8 cmd_way_back_up4[] = {
	CMD_MOVE( MOVE_FREE_WAY + ROUND_BACK_UP ), CC_END, CMD_MOVE( MOVE_JUMP ), CC_REQ_TIME, CMD_LEFT, CC_TRG_SAME,
	12, CC_TIME, CMD_B1, CC_TRG_SAME, CMD_MOVE( MOVE_JUMP ), CC_REQ, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_way_front[] = {
	CMD_MOVE( MOVE_FREE_WAY ), CC_END, CMD_RIGHT, CC_TRG_NEXT, 0, CC_ON_SAME, CMD_RIGHT, CC_TRG_NEXT, 32, CC_TIME,
	CMD_B1, CC_TRG_SAME, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_way_back[] = {
	CMD_MOVE( MOVE_FREE_WAY + ROUND_BACK ), CC_END, CMD_LEFT, CC_TRG_NEXT, 0, CC_ON_SAME, CMD_LEFT, CC_TRG_NEXT,
	32, CC_TIME, CMD_B1, CC_TRG_SAME, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_way_front_down[] = {
	CMD_MOVE( MOVE_FREE_WAY + ROUND_FRONT_DOWN ), CC_END, CMD_DOWN | CMD_RIGHT, CC_TRG_SAME, 0, CC_TRG_SAME,
	CMD_DOWN | CMD_RIGHT, CC_TRG_SAME, 32, CC_TIME, CMD_B1, CC_TRG_SAME, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_way_front_down2[] = {
	CMD_MOVE( MOVE_FREE_WAY + ROUND_FRONT_DOWN ), CC_END, CMD_RIGHT, CC_TRG_ANY, 0, CC_TRG_SAME,
	CMD_DOWN | CMD_RIGHT, CC_TRG_SAME, 32, CC_TIME, CMD_B1, CC_TRG_SAME, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_way_front_down3[] = {
	CMD_MOVE( MOVE_FREE_WAY + ROUND_FRONT_DOWN ), CC_END, CMD_DOWN | CMD_LEFT, CMD_DOWN | CMD_RIGHT, CC_TRG_NOT,
	CMD_DOWN, CC_TRG_SAME, CMD_DOWN | CMD_RIGHT, CC_TRG_SAME, 32, CC_TIME, CMD_B1, CC_TRG_SAME, CC_FRONT_CK,
	CC_SIDE_NOT,
} ;
static Uint8 cmd_way_front_down4[] = {
	CMD_MOVE( MOVE_FREE_WAY + ROUND_FRONT_DOWN ), CC_END, CMD_DOWN | CMD_LEFT, CMD_RIGHT, CC_TRG_NOT,
	CMD_DOWN, CC_TRG_SAME, CMD_DOWN | CMD_RIGHT, CC_TRG_SAME, 32, CC_TIME, CMD_B1, CC_TRG_SAME, CC_FRONT_CK,
	CC_SIDE_NOT,
} ;
static Uint8 cmd_way_back_down[] = {
	CMD_MOVE( MOVE_FREE_WAY + ROUND_BACK_DOWN ), CC_END, CMD_DOWN | CMD_LEFT, CC_TRG_SAME, 0, CC_TRG_SAME,
	CMD_DOWN | CMD_LEFT, CC_TRG_SAME, 32, CC_TIME, CMD_B1, CC_TRG_SAME, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_way_back_down2[] = {
	CMD_MOVE( MOVE_FREE_WAY + ROUND_BACK_DOWN ), CC_END, CMD_LEFT, CC_TRG_ANY, 0, CC_TRG_SAME,
	CMD_DOWN | CMD_LEFT, CC_TRG_SAME, 32, CC_TIME, CMD_B1, CC_TRG_SAME, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_way_back_down3[] = {
	CMD_MOVE( MOVE_FREE_WAY + ROUND_BACK_DOWN ), CC_END, CMD_DOWN | CMD_RIGHT, CMD_DOWN | CMD_LEFT, CC_TRG_NOT,
	CMD_DOWN, CC_TRG_SAME, CMD_DOWN | CMD_LEFT, CC_TRG_SAME, 32, CC_TIME, CMD_B1, CC_TRG_SAME, CC_FRONT_CK,
	CC_SIDE_NOT,
} ;
static Uint8 cmd_way_back_down4[] = {
	CMD_MOVE( MOVE_FREE_WAY + ROUND_BACK_DOWN ), CC_END, CMD_DOWN | CMD_RIGHT, CMD_LEFT, CC_TRG_NOT,
	CMD_DOWN, CC_TRG_SAME, CMD_DOWN | CMD_LEFT, CC_TRG_SAME, 32, CC_TIME, CMD_B1, CC_TRG_SAME, CC_FRONT_CK,
	CC_SIDE_NOT,
} ;
static Uint8 cmd_way_down[] = {
	CMD_MOVE( MOVE_FREE_WAY + ROUND_DOWN ), CC_END, CMD_DOWN, CC_TRG_SAME, 0, CC_TRG_SAME, CMD_DOWN, CC_TRG_SAME,
	32, CC_TIME, CMD_B1, CC_TRG_SAME, CC_FRONT_CK, CC_SIDE_NOT,
} ;

/* no list has these */
static Uint8 cmd_way_front2[] = {
	CMD_MOVE( MOVE_FREE_WAY ), CC_END, CMD_LEFT, CMD_RIGHT, CC_TRG_NOT_ALL, 0, CC_ON_NEXT, 32, CC_TIME,
	CMD_RIGHT, CC_TRG_NEXT, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_way_back2[] = {
	CMD_MOVE( MOVE_FREE_WAY + ROUND_BACK ), CC_END, CMD_RIGHT, CMD_LEFT, CC_TRG_NOT_ALL, 0, CC_ON_NEXT, 32, CC_TIME,
	CMD_LEFT, CC_TRG_NEXT, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_way_down2[] = {
	CMD_MOVE( MOVE_FREE_WAY + ROUND_DOWN ), CC_END, CMD_UP, CMD_DOWN, CC_TRG_NOT_ALL, 0, CC_ON_NEXT, 32, CC_TIME,
	CMD_DOWN, CC_TRG_NEXT, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_way_up4[] = {
	CMD_MOVE( MOVE_FREE_WAY + ROUND_UP ), CC_END, CMD_DOWN, CMD_UP, CC_TRG_NOT_ALL, 0, CC_ON_NEXT, 32, CC_TIME,
	CMD_UP, CC_TRG_NEXT, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_way_back_down5[] = {
	CMD_MOVE( MOVE_FREE_WAY + ROUND_BACK_DOWN ), CC_END, CMD_RIGHT, CMD_DOWN | CMD_LEFT, CC_TRG_NOT_ALL,
	0, CC_ON_NEXT, 32, CC_TIME, CMD_DOWN | CMD_LEFT, CC_TRG_SAME, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_way_front_down5[] = {
	CMD_MOVE( MOVE_FREE_WAY + ROUND_FRONT_DOWN ), CC_END, CMD_LEFT, CMD_DOWN | CMD_RIGHT, CC_TRG_NOT_ALL,
	0, CC_ON_NEXT, 32, CC_TIME, CMD_DOWN | CMD_RIGHT, CC_TRG_SAME, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_way_back_up5[] = {
	CMD_MOVE( MOVE_FREE_WAY + ROUND_BACK_UP ), CC_END, CMD_RIGHT, CMD_UP | CMD_LEFT, CC_TRG_NOT_ALL, 0, CC_ON_NEXT,
	32, CC_TIME, CMD_UP | CMD_LEFT, CC_TRG_SAME, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_way_front_up6[] = {
	CMD_MOVE( MOVE_FREE_WAY + ROUND_FRONT_UP ), CC_END, CMD_LEFT, CMD_UP | CMD_RIGHT, CC_TRG_NOT_ALL, 0, CC_ON_NEXT,
	32, CC_TIME, CMD_UP | CMD_RIGHT, CC_TRG_SAME, CC_FRONT_CK, CC_SIDE_NOT,
} ;

static Uint8 cmd_throw_break[] = {
	CMD_MOVE( MOVE_THROW_BREAK ), CC_END, CMD_MOVE( MOVE_THROW_PLAIN ), CC_OPP_MOVE_TIME, 16, CC_TIME,
	CMD_B1 | CMD_B2, CC_PUSH_SAME,
} ;
static Uint8 cmd_b2_high[] = { CMD_MOVE( MOVE_B2_HIGH ), CC_END, CMD_B2, CC_TRG_SAME } ;
static Uint8 cmd_b2_mid[] = {
	CMD_MOVE( MOVE_B2_MID ), CC_END, CC_CROUCH_NOT, CMD_DOWN | CMD_RIGHT, CC_ON_SAME, CMD_B2, CC_TRG_SAME,
} ;
static Uint8 cmd_b2_mid2[] = {
	CMD_MOVE( MOVE_B2_MID ), CC_END, CMD_DOWN | CMD_RIGHT, CC_ON_SAME, 1, CC_TIME, CMD_B2, CC_TRG_SAME,
} ;
static Uint8 cmd_b2_low[] = { CMD_MOVE( MOVE_B2_LOW ), CC_END, CMD_DOWN, CC_ON_ANY, 1, CC_TIME, CMD_B2, CC_TRG_SAME } ;
static Uint8 cmd_b3_high[] = { CMD_MOVE( MOVE_B3_HIGH ), CC_END, CMD_B3, CC_TRG_SAME } ;
static Uint8 cmd_b3_mid[] = {
	CMD_MOVE( MOVE_B3_MID ), CC_END, CMD_DOWN | CMD_RIGHT, CC_ON_SAME, 1, CC_TIME, CMD_B3, CC_TRG_SAME,
} ;
static Uint8 cmd_b3_low[] = { CMD_MOVE( MOVE_B3_LOW ), CC_END, CMD_DOWN, CC_ON_ANY, 1, CC_TIME, CMD_B3, CC_TRG_SAME } ;

/* no list has this one */
static Uint8 cmd_b2_high2[] = { CMD_MOVE( MOVE_B2_HIGH ), CC_END, CMD_B1 | CMD_B2 | CMD_B3, CC_PUSH_SAME } ;

static Uint8 cmd_b2_high3[] = { CMD_MOVE( MOVE_B2_HIGH ), CC_END, CMD_B1 | CMD_B2, CC_PUSH_SAME } ;
static Uint8 cmd_b2_high4[] = { CMD_MOVE( MOVE_B2_HIGH ), CC_END, CMD_B2 | CMD_B3, CC_PUSH_SAME } ;
static Uint8 cmd_b3_high2[] = { CMD_MOVE( MOVE_B3_HIGH ), CC_END, CMD_B1 | CMD_B3, CC_PUSH_SAME } ;

/* no list has this one */
static Uint8 cmd_b2_low2[] = {
	CMD_MOVE( MOVE_B2_LOW ), CC_END, CMD_DOWN, CC_ON_ANY, 1, CC_TIME, CMD_B1 | CMD_B2 | CMD_B3, CC_PUSH_SAME,
} ;

static Uint8 cmd_b2_low3[] = {
	CMD_MOVE( MOVE_B2_LOW ), CC_END, CMD_DOWN, CC_ON_ANY, 1, CC_TIME, CMD_B1 | CMD_B2, CC_PUSH_SAME,
} ;
static Uint8 cmd_b2_low4[] = {
	CMD_MOVE( MOVE_B2_LOW ), CC_END, CMD_DOWN, CC_ON_ANY, 1, CC_TIME, CMD_B2 | CMD_B3, CC_PUSH_SAME,
} ;
static Uint8 cmd_b3_low2[] = {
	CMD_MOVE( MOVE_B3_LOW ), CC_END, CMD_DOWN, CC_ON_ANY, 1, CC_TIME, CMD_B1 | CMD_B3, CC_PUSH_SAME,
} ;
static Uint8 cmd_turned_b2_high[] = { CMD_MOVE( MOVE_TURNED_B2_HIGH ), CC_END, CMD_B2, CC_TRG_SAME } ;
static Uint8 cmd_turned_b2_high2[] = {
	CMD_MOVE( MOVE_TURNED_B2_HIGH ), CC_END, CMD_UP | CMD_LEFT, CC_PUSH_SAME, 6, CC_TIME, CMD_B2, CC_TRG_SAME,
} ;
static Uint8 cmd_turned_b2_mid[] = {
	CMD_MOVE( MOVE_TURNED_B2_MID ), CC_END, CMD_DOWN, CC_TRG_NEXT, 6, CC_TIME, CMD_B2, CC_TRG_SAME,
} ;
static Uint8 cmd_turned_b2_low[] = {
	CMD_MOVE( MOVE_TURNED_B2_LOW ), CC_END, CMD_DOWN, CC_ON_ANY, 1, CC_TIME, CMD_B2, CC_TRG_SAME,
} ;
static Uint8 cmd_turned_b3_high[] = { CMD_MOVE( MOVE_TURNED_B3_HIGH ), CC_END, CMD_B3, CC_TRG_SAME } ;
static Uint8 cmd_turned_b3_high2[] = {
	CMD_MOVE( MOVE_TURNED_B3_HIGH ), CC_END, CMD_UP | CMD_LEFT, CC_PUSH_SAME, 6, CC_TIME, CMD_B3, CC_TRG_SAME,
} ;
static Uint8 cmd_turned_b3_mid[] = {
	CMD_MOVE( MOVE_TURNED_B3_MID ), CC_END, CMD_DOWN, CC_TRG_NEXT, 6, CC_TIME, CMD_B3, CC_TRG_SAME,
} ;
static Uint8 cmd_turned_b3_low[] = {
	CMD_MOVE( MOVE_TURNED_B3_LOW ), CC_END, CMD_DOWN, CC_ON_ANY, 1, CC_TIME, CMD_B3, CC_TRG_SAME,
} ;
static Uint8 cmd_turned_b2_high3[] = {
	CMD_MOVE( MOVE_TURNED_B2_HIGH ), CC_END, CMD_B1 | CMD_B2 | CMD_B3, CC_PUSH_SAME,
} ;
static Uint8 cmd_turned_b2_high4[] = { CMD_MOVE( MOVE_TURNED_B2_HIGH ), CC_END, CMD_B1 | CMD_B2, CC_PUSH_SAME } ;
static Uint8 cmd_turned_b2_high5[] = { CMD_MOVE( MOVE_TURNED_B2_HIGH ), CC_END, CMD_B2 | CMD_B3, CC_PUSH_SAME } ;
static Uint8 cmd_turned_b3_high3[] = { CMD_MOVE( MOVE_TURNED_B3_HIGH ), CC_END, CMD_B1 | CMD_B3, CC_PUSH_SAME } ;
static Uint8 cmd_turned_b2_low2[] = {
	CMD_MOVE( MOVE_TURNED_B2_LOW ), CC_END, CMD_DOWN, CC_ON_ANY, 1, CC_TIME, CMD_B1 | CMD_B2 | CMD_B3, CC_PUSH_SAME,
} ;
static Uint8 cmd_turned_b2_low3[] = {
	CMD_MOVE( MOVE_TURNED_B2_LOW ), CC_END, CMD_DOWN, CC_ON_ANY, 1, CC_TIME, CMD_B1 | CMD_B2, CC_PUSH_SAME,
} ;
static Uint8 cmd_turned_b2_low4[] = {
	CMD_MOVE( MOVE_TURNED_B2_LOW ), CC_END, CMD_DOWN, CC_ON_ANY, 1, CC_TIME, CMD_B2 | CMD_B3, CC_PUSH_SAME,
} ;
static Uint8 cmd_turned_b3_low2[] = {
	CMD_MOVE( MOVE_TURNED_B3_LOW ), CC_END, CMD_DOWN, CC_ON_ANY, 1, CC_TIME, CMD_B1 | CMD_B3, CC_PUSH_SAME,
} ;
static Uint8 cmd_jump_front_b2[] = {
	CMD_MOVE( MOVE_JUMP_FRONT_B2 ), CC_END, CMD_MOVE( MOVE_JUMP_FRONT ), CC_REQ_TIME, 6, CC_TIME, CMD_B2, CC_TRG_SAME,
	CMD_MOVE( MOVE_JUMP_FRONT ), CC_REQ, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_jump_front_b22[] = {
	CMD_MOVE( MOVE_JUMP_FRONT_B2 ), CC_END, CMD_MOVE( MOVE_JUMP ), CC_REQ_TIME, CMD_UP | CMD_RIGHT, CC_TRG_SAME,
	6, CC_TIME, CMD_B2, CC_TRG_SAME, CMD_MOVE( MOVE_JUMP ), CC_REQ, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_jump_front_b23[] = {
	CMD_MOVE( MOVE_JUMP_FRONT_B2 ), CC_END, CMD_MOVE( MOVE_JUMP ), CC_REQ_TIME, CMD_RIGHT, CC_TRG_SAME, 6, CC_TIME,
	CMD_B2, CC_TRG_SAME, CMD_MOVE( MOVE_JUMP ), CC_REQ, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_jump_front_b3[] = {
	CMD_MOVE( MOVE_JUMP_FRONT_B3 ), CC_END, CMD_MOVE( MOVE_JUMP_FRONT ), CC_REQ_TIME, 6, CC_TIME, CMD_B3, CC_TRG_SAME,
	CMD_MOVE( MOVE_JUMP_FRONT ), CC_REQ, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_jump_front_b32[] = {
	CMD_MOVE( MOVE_JUMP_FRONT_B3 ), CC_END, CMD_MOVE( MOVE_JUMP ), CC_REQ_TIME, CMD_UP | CMD_RIGHT, CC_TRG_SAME,
	6, CC_TIME, CMD_B3, CC_TRG_SAME, CMD_MOVE( MOVE_JUMP ), CC_REQ, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_jump_front_b33[] = {
	CMD_MOVE( MOVE_JUMP_FRONT_B3 ), CC_END, CMD_MOVE( MOVE_JUMP ), CC_REQ_TIME, CMD_RIGHT, CC_TRG_SAME, 6, CC_TIME,
	CMD_B3, CC_TRG_SAME, CMD_MOVE( MOVE_JUMP ), CC_REQ, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_jump_front_b24[] = {
	CMD_MOVE( MOVE_JUMP_FRONT_B2 ), CC_END, CMD_UP | CMD_RIGHT, CC_ON_SAME, 6, CC_TIME, CMD_B2, CC_TRG_SAME,
	CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_jump_front_b34[] = {
	CMD_MOVE( MOVE_JUMP_FRONT_B3 ), CC_END, CMD_UP | CMD_RIGHT, CC_ON_SAME, 6, CC_TIME, CMD_B3, CC_TRG_SAME,
	CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_jump_b2[] = {
	CMD_MOVE( MOVE_JUMP_B2 ), CC_END, CMD_MOVE( MOVE_JUMP ), CC_REQ_TIME, 6, CC_TIME, CMD_B2, CC_TRG_SAME,
	CMD_MOVE( MOVE_JUMP ), CC_REQ, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_jump_b3[] = {
	CMD_MOVE( MOVE_JUMP_B3 ), CC_END, CMD_MOVE( MOVE_JUMP ), CC_REQ_TIME, 6, CC_TIME, CMD_B3, CC_TRG_SAME,
	CMD_MOVE( MOVE_JUMP ), CC_REQ, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_jump_b22[] = {
	CMD_MOVE( MOVE_JUMP_B2 ), CC_END, CMD_UP, CC_ON_NEXT, 6, CC_TIME, CMD_B2, CC_TRG_SAME, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_jump_b32[] = {
	CMD_MOVE( MOVE_JUMP_B3 ), CC_END, CMD_UP, CC_ON_NEXT, 6, CC_TIME, CMD_B3, CC_TRG_SAME, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_jump_back_b2[] = {
	CMD_MOVE( MOVE_JUMP_BACK_B2 ), CC_END, CMD_MOVE( MOVE_JUMP_BACK ), CC_REQ_TIME, 6, CC_TIME, CMD_B2, CC_TRG_SAME,
	CMD_MOVE( MOVE_JUMP_BACK ), CC_REQ, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_jump_back_b22[] = {
	CMD_MOVE( MOVE_JUMP_BACK_B2 ), CC_END, CMD_MOVE( MOVE_JUMP ), CC_REQ_TIME, CMD_UP | CMD_LEFT, CC_TRG_SAME,
	6, CC_TIME, CMD_B2, CC_TRG_SAME, CMD_MOVE( MOVE_JUMP ), CC_REQ, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_jump_back_b23[] = {
	CMD_MOVE( MOVE_JUMP_BACK_B2 ), CC_END, CMD_MOVE( MOVE_JUMP ), CC_REQ_TIME, CMD_LEFT, CC_TRG_SAME, 6, CC_TIME,
	CMD_B2, CC_TRG_SAME, CMD_MOVE( MOVE_JUMP ), CC_REQ, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_jump_back_b3[] = {
	CMD_MOVE( MOVE_JUMP_BACK_B3 ), CC_END, CMD_MOVE( MOVE_JUMP_BACK ), CC_REQ_TIME, 6, CC_TIME, CMD_B3, CC_TRG_SAME,
	CMD_MOVE( MOVE_JUMP_BACK ), CC_REQ, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_jump_back_b32[] = {
	CMD_MOVE( MOVE_JUMP_BACK_B3 ), CC_END, CMD_MOVE( MOVE_JUMP ), CC_REQ_TIME, CMD_LEFT, CC_TRG_SAME, 6, CC_TIME,
	CMD_B3, CC_TRG_SAME, CMD_MOVE( MOVE_JUMP ), CC_REQ, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_jump_back_b33[] = {
	CMD_MOVE( MOVE_JUMP_BACK_B3 ), CC_END, CMD_MOVE( MOVE_JUMP ), CC_REQ_TIME, CMD_UP | CMD_LEFT, CC_TRG_SAME,
	6, CC_TIME, CMD_B3, CC_TRG_SAME, CMD_MOVE( MOVE_JUMP ), CC_REQ, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_jump_back_b24[] = {
	CMD_MOVE( MOVE_JUMP_BACK_B2 ), CC_END, CMD_UP | CMD_LEFT, CC_ON_SAME, 6, CC_TIME, CMD_B2, CC_TRG_SAME,
	CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_jump_back_b34[] = {
	CMD_MOVE( MOVE_JUMP_BACK_B3 ), CC_END, CMD_UP | CMD_LEFT, CC_ON_SAME, 6, CC_TIME, CMD_B3, CC_TRG_SAME,
	CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_getup_att[] = { CMD_MOVE( MOVE_GETUP_ATT ), CC_END, CMD_B3, CC_TRG_SAME } ;
static Uint8 cmd_getup_att_low[] = {
	CMD_MOVE( MOVE_GETUP_ATT_LOW ), CC_END, CMD_DOWN, CC_ON_ANY, CMD_B3, CC_TRG_SAME,
} ;
static Uint8 cmd_way_front_up7[] = {
	CMD_MOVE( MOVE_FREE_WAY + ROUND_FRONT_UP ), CC_END, CMD_MOVE( MOVE_JUMP_FRONT ), CC_REQ_TIME, 12, CC_TIME,
	CMD_B1, CC_TRG_SAME, CMD_UP | CMD_RIGHT, CC_ON_NEXT, CMD_MOVE( MOVE_JUMP_FRONT ), CC_REQ, CC_FRONT_CK,
	CC_SIDE_NOT,
} ;
static Uint8 cmd_way_front_up8[] = {
	CMD_MOVE( MOVE_FREE_WAY + ROUND_FRONT_UP ), CC_END, CMD_MOVE( MOVE_JUMP ), CC_REQ_TIME,
	CMD_UP | CMD_RIGHT, CC_TRG_SAME, 12, CC_TIME, CMD_B1, CC_TRG_SAME, CMD_UP | CMD_RIGHT, CC_ON_NEXT,
	CMD_MOVE( MOVE_JUMP ), CC_REQ, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_way_front_up9[] = {
	CMD_MOVE( MOVE_FREE_WAY + ROUND_FRONT_UP ), CC_END, CMD_MOVE( MOVE_JUMP ), CC_REQ_TIME, CMD_RIGHT, CC_TRG_SAME,
	12, CC_TIME, CMD_B1, CC_TRG_SAME, CMD_RIGHT, CC_ON_NEXT, CMD_MOVE( MOVE_JUMP ), CC_REQ, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_way_up5[] = {
	CMD_MOVE( MOVE_FREE_WAY + ROUND_UP ), CC_END, CMD_MOVE( MOVE_JUMP ), CC_REQ_TIME, 12, CC_TIME,
	CMD_B1, CC_TRG_SAME, CMD_UP, CC_ON_NEXT, CMD_MOVE( MOVE_JUMP ), CC_REQ, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_way_back_up6[] = {
	CMD_MOVE( MOVE_FREE_WAY + ROUND_BACK_UP ), CC_END, CMD_MOVE( MOVE_JUMP_BACK ), CC_REQ_TIME, 12, CC_TIME,
	CMD_B1, CC_TRG_SAME, CMD_UP | CMD_LEFT, CC_ON_NEXT, CMD_MOVE( MOVE_JUMP_BACK ), CC_REQ, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_way_back_up7[] = {
	CMD_MOVE( MOVE_FREE_WAY + ROUND_BACK_UP ), CC_END, CMD_MOVE( MOVE_JUMP ), CC_REQ_TIME,
	CMD_UP | CMD_LEFT, CC_TRG_SAME, 12, CC_TIME, CMD_B1, CC_TRG_SAME, CMD_UP | CMD_LEFT, CC_ON_NEXT,
	CMD_MOVE( MOVE_JUMP ), CC_REQ, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_way_back_up8[] = {
	CMD_MOVE( MOVE_FREE_WAY + ROUND_BACK_UP ), CC_END, CMD_MOVE( MOVE_JUMP ), CC_REQ_TIME, CMD_LEFT, CC_TRG_SAME,
	12, CC_TIME, CMD_B1, CC_TRG_SAME, CMD_LEFT, CC_ON_NEXT, CMD_MOVE( MOVE_JUMP ), CC_REQ, CC_FRONT_CK, CC_SIDE_NOT,
} ;

/* no list has these two */
static Uint8 cmd_hold_high[] = {
	CMD_MOVE( MOVE_HOLD_HIGH ), CC_END, CMD_RIGHT, CC_TRG_ANY, CMD_UP | CMD_LEFT, CC_TRG_SAME, 16, CC_TIME,
	CMD_B1, CC_TRG_SAME,
} ;
static Uint8 cmd_hold_high2[] = {
	CMD_MOVE( MOVE_HOLD_HIGH ), CC_END, CMD_RIGHT, CC_TRG_ANY, 6, CC_TIME, CMD_UP, CC_TRG_SAME, 12, CC_TIME,
	CMD_B1, CC_TRG_SAME,
} ;

static Uint8 cmd_hold_high3[] = {
	CMD_MOVE( MOVE_HOLD_HIGH ), CC_END, CMD_RIGHT, CC_TRG_ANY, CMD_UP | CMD_LEFT, CC_TRG_SAME, 28, CC_TIME,
	CMD_MOVE( MOVE_JUMP ), CC_REQ_TIME, 12, CC_TIME, CMD_B1, CC_TRG_SAME, CMD_MOVE( MOVE_JUMP ), CC_REQ,
} ;
static Uint8 cmd_hold_high4[] = {
	CMD_MOVE( MOVE_HOLD_HIGH ), CC_END, CMD_RIGHT, CC_TRG_ANY, CMD_UP, CC_TRG_SAME, 28, CC_TIME,
	CMD_MOVE( MOVE_JUMP_FRONT ), CC_REQ_TIME, 12, CC_TIME, CMD_B1, CC_TRG_SAME, CMD_MOVE( MOVE_JUMP_FRONT ), CC_REQ,
} ;
static Uint8 cmd_hold_high5[] = {
	CMD_MOVE( MOVE_HOLD_HIGH ), CC_END, CMD_RIGHT, CC_TRG_ANY, CMD_UP | CMD_LEFT, CC_TRG_SAME, 28, CC_TIME,
	CMD_MOVE( MOVE_JUMP_BACK ), CC_REQ_TIME, 12, CC_TIME, CMD_B1, CC_TRG_SAME, CMD_MOVE( MOVE_JUMP_BACK ), CC_REQ,
} ;

/* no list has these */
static Uint8 cmd_hold_high6[] = {
	CMD_MOVE( MOVE_HOLD_HIGH ), CC_END, CMD_MOVE( MOVE_JUMP_BACK ), CC_REQ_TIME, 12, CC_TIME, CMD_B1, CC_TRG_SAME,
	CMD_MOVE( MOVE_JUMP_BACK ), CC_REQ, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_hold_high7[] = {
	CMD_MOVE( MOVE_HOLD_HIGH ), CC_END, CMD_MOVE( MOVE_JUMP ), CC_REQ_TIME, CMD_UP | CMD_LEFT, CC_TRG_SAME,
	12, CC_TIME, CMD_B1, CC_TRG_SAME, CMD_MOVE( MOVE_JUMP ), CC_REQ, CC_FRONT_CK, CC_SIDE_NOT,
} ;
static Uint8 cmd_hold_high8[] = {
	CMD_MOVE( MOVE_HOLD_HIGH ), CC_END, CMD_MOVE( MOVE_JUMP ), CC_REQ_TIME, CMD_LEFT, CC_TRG_SAME, 12, CC_TIME,
	CMD_B1, CC_TRG_SAME, CMD_MOVE( MOVE_JUMP ), CC_REQ, CC_FRONT_CK, CC_SIDE_NOT,
} ;

/* the lists of commands, by the player's state (CMD_LIST_) */
static Uint8 *list_lever[] = {
	CMD( cmd_run ), CMD( cmd_dash_front ), CMD( cmd_dash_back ), CMD( cmd_crouch_dash_back ),
	CMD( cmd_crouch_dash_back2 ), CMD( cmd_crouch_dash_back3 ), CMD( cmd_crouch_dash_back4 ),
	CMD( cmd_crouch_dash_back5 ), CMD( cmd_crouch_dash_front ), CMD( cmd_crouch_dash_front2 ),
	CMD( cmd_crouch_dash_front3 ), CMD( cmd_jump_front ), CMD( cmd_jump_back2 ), CMD( cmd_jump_front4 ),
	CMD( cmd_jump_back ), NULL,
} ;
static Uint8 *list_stun[] = { NULL } ;
static Uint8 *list_turned_lever[] = {
	CMD( cmd_turned_dash_front ), CMD( cmd_turned_crouch_dash_front ), CMD( cmd_turned_crouch_dash_front2 ),
	CMD( cmd_turned_front ), CMD( cmd_turned_front2 ), NULL,
} ;
static Uint8 *list_turned[] = {
	CMD( cmd_tag_in ), CMD( cmd_turned_b2_mid ), CMD( cmd_turned_b3_mid ), CMD( cmd_turned_b2_high2 ),
	CMD( cmd_turned_b3_high2 ), CMD( cmd_jump_b22 ), CMD( cmd_jump_b32 ), CMD( cmd_turned_b2_low ),
	CMD( cmd_turned_b3_low ), CMD( cmd_turned_b2_high ), CMD( cmd_turned_b3_high ), CMD( cmd_turned_b2_low2 ),
	CMD( cmd_turned_b2_low3 ), CMD( cmd_turned_b2_low4 ), CMD( cmd_turned_b3_low2 ), CMD( cmd_turned_b2_high3 ),
	CMD( cmd_turned_b2_high4 ), CMD( cmd_turned_b2_high5 ), CMD( cmd_turned_b3_high3 ), CMD( cmd_back_guard_low ),
	CMD( cmd_back_guard ), CMD( cmd_crouch_front ), CMD( cmd_crouch ), CMD( cmd_front ), NULL,
} ;
static Uint8 *list_att[] = { NULL } ;
static Uint8 *list_throw[] = { NULL } ;
static Uint8 *list_hold_hit[] = { NULL } ;
static Uint8 *list_jump_start[] = {
	CMD( cmd_back_guard2 ), CMD( cmd_way_front_up2 ), CMD( cmd_way_front_up3 ), CMD( cmd_way_front_up4 ),
	CMD( cmd_way_front_up5 ), CMD( cmd_way_up2 ), CMD( cmd_way_up3 ), CMD( cmd_way_back_up2 ),
	CMD( cmd_way_back_up3 ), CMD( cmd_way_back_up4 ), CMD( cmd_jump_front_b2 ), CMD( cmd_jump_front_b22 ),
	CMD( cmd_jump_front_b23 ), CMD( cmd_jump_front_b3 ), CMD( cmd_jump_front_b32 ), CMD( cmd_jump_front_b33 ),
	CMD( cmd_jump_back_b2 ), CMD( cmd_jump_back_b22 ), CMD( cmd_jump_back_b23 ), CMD( cmd_jump_back_b3 ),
	CMD( cmd_jump_back_b32 ), CMD( cmd_jump_back_b33 ), CMD( cmd_jump_b2 ), CMD( cmd_jump_b3 ),
	CMD( cmd_jump_front2 ), CMD( cmd_jump_front3 ), CMD( cmd_jump_back3 ), CMD( cmd_jump_back4 ), NULL,
} ;
static Uint8 *list_jump[] = {
	CMD( cmd_hold_high3 ), CMD( cmd_way_up5 ), CMD( cmd_way_front_up8 ), CMD( cmd_way_front_up9 ),
	CMD( cmd_way_back_up7 ), CMD( cmd_way_back_up8 ), NULL,
} ;
static Uint8 *list_jump_front[] = { CMD( cmd_hold_high4 ), CMD( cmd_way_front_up7 ), NULL } ;
static Uint8 *list_jump_back[] = {
	CMD( cmd_hold_high5 ), CMD( cmd_way_back_up6 ), CMD( cmd_way_front_up5 ), CMD( cmd_way_up3 ), NULL,
} ;
static Uint8 *list_down[] = { NULL } ;
static Uint8 *list_down_side[] = { NULL } ;
static Uint8 *list_down_face[] = { NULL } ;
static Uint8 *list_down_face_side[] = { NULL } ;
static Uint8 *list_getup[] = { CMD( cmd_getup_att_low ), CMD( cmd_getup_att ), NULL } ;
static Uint8 *list_thrown[] = { CMD( cmd_throw_break ), NULL } ;
static Uint8 *list_other[] = { NULL } ;
static Uint8 *list_guard[] = { NULL } ;
static Uint8 *list_b1[] = {
	CMD( cmd_way_front_down ), CMD( cmd_way_front_down2 ), CMD( cmd_way_front_down3 ), CMD( cmd_way_front_down4 ),
	CMD( cmd_way_back_down ), CMD( cmd_way_back_down2 ), CMD( cmd_way_back_down3 ), CMD( cmd_way_back_down4 ),
	CMD( cmd_way_down ), CMD( cmd_way_front ), CMD( cmd_way_back ), CMD( cmd_way_front_up ), CMD( cmd_way_back_up ),
	CMD( cmd_way_up ), CMD( cmd_guard_low ), CMD( cmd_guard_high ), NULL,
} ;
static Uint8 *list_b2[] = {
	CMD( cmd_jump_front_b24 ), CMD( cmd_jump_back_b24 ), CMD( cmd_jump_b22 ), CMD( cmd_b2_mid ), CMD( cmd_b2_mid2 ),
	CMD( cmd_b2_low ), CMD( cmd_b2_high ), NULL,
} ;
static Uint8 *list_b3[] = {
	CMD( cmd_jump_front_b34 ), CMD( cmd_jump_back_b34 ), CMD( cmd_jump_b32 ), CMD( cmd_b3_mid ), CMD( cmd_b3_low ),
	CMD( cmd_b3_high ), NULL,
} ;
static Uint8 *list_b12[] = { CMD( cmd_b2_low3 ), CMD( cmd_b2_high3 ), NULL } ;
static Uint8 *list_b13[] = { CMD( cmd_b3_low2 ), CMD( cmd_b3_high2 ), NULL } ;
static Uint8 *list_b23[] = { CMD( cmd_b2_low4 ), CMD( cmd_b2_high4 ), NULL } ;
static Uint8 *list_b123[] = { CMD( cmd_tag_in ), NULL } ;
static Uint8 *list_att_b1[] = { NULL } ;
static Uint8 *list_att_b2[] = { NULL } ;
static Uint8 *list_att_b3[] = { NULL } ;
static Uint8 *list_att_b12[] = { NULL } ;
static Uint8 *list_att_b13[] = { NULL } ;
static Uint8 *list_att_b23[] = { NULL } ;
static Uint8 *list_att_b123[] = { CMD( cmd_tag_in ), NULL } ;

Uint8 **cmd_list_tbl[CMD_LIST_MAX] = {
	list_lever,
	list_stun,
	list_turned_lever,
	list_turned,
	list_att,
	list_throw,
	list_hold_hit,
	list_jump_start,
	list_jump,
	list_jump_front,
	list_jump_back,
	list_down,
	list_down_side,
	list_down_face,
	list_down_face_side,
	list_getup,
	list_thrown,
	list_other,
	list_guard,
	list_b1,
	list_b2,
	list_b3,
	list_b12,
	list_b13,
	list_b23,
	list_b123,
	list_att_b1,
	list_att_b2,
	list_att_b3,
	list_att_b12,
	list_att_b13,
	list_att_b23,
	list_att_b123,
} ;
