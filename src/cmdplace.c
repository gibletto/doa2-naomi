/* The places the two players are put in, and the scripts that then move them: the event scripts name
   an entry of cmd_place_tbl, and cmd_place_set and com_script (the computer players' module) play it.
   A move without a name is the character's own: above each script stand its character and the storyboards
   (build/gen/conte_data.c) that play it. Where none does, whose moves they are is not known. */
#include "player.h"
#include "movedata.h"
#include "cmdplace.h"
#include "angle.h"

/* no storyboard plays it */
static CMD_SCRIPT place01_a[] = { { SC_END, 0 } } ;
static CMD_SCRIPT place01_b[] = { { SC_END, 0 } } ;
static CMD_SCRIPT place_stand[] = {
	{ SC_MOVE_NOW, MOVE_STAND }, { SC_WAIT, 1 }, { SC_MOVE, MOVE_STAND }, { SC_END, 0 },
} ;
/* no storyboard plays it */
static CMD_SCRIPT place02_a[] = {
	{ SC_WAIT, 120 }, { SC_WAIT, 100 }, { SC_MOVE_BACK, 0xE5 }, { SC_MOVE, MOVE_B2_MID },
	{ SC_MOVE, 0xFB }, { SC_MOVE, 0xFD }, { SC_MOVE_BACK, MOVE_TURNED_B2_HIGH }, { SC_NEXT, 0x113 },
	{ SC_NEXT, 0x11A }, { SC_WAIT_NEXT, 10 }, { SC_NEXT, 0x11C }, { SC_END, 0 },
} ;
static CMD_SCRIPT place02_b[] = {
	{ SC_WAIT, 120 }, { SC_MOVE, MOVE_ROUND + ROUND_DOWN }, { SC_MOVE_TIME, 125 },
	{ SC_MOVE, MOVE_ROUND_STOP + ROUND_DOWN }, { SC_MOVE_TIME, 10 }, { SC_MOVE, MOVE_DASH_FRONT },
	{ SC_WAIT, 15 }, { SC_OPP_MOVE_CK, MOVE_B2_MID }, { SC_TIME, 5 }, { SC_MOVE, MOVE_B3_HIGH },
	{ SC_END, 0 },
} ;
/* no storyboard plays it */
static CMD_SCRIPT place03_a[] = {
	{ SC_MOVE_NOW, MOVE_STAND }, { SC_WAIT, 400 }, { SC_WAIT, 50 }, { SC_MOVE, MOVE_B3_HIGH },
	{ SC_UKEMI, 4 }, { SC_MOVE, 0xED }, { SC_ACT_CK, ACT_STUN }, { SC_MOVE_TIME, 30 },
	{ SC_MOVE_NOW, MOVE_HOLD_HIGH }, { SC_MOVE, MOVE_DASH_FRONT }, { SC_WAIT, 10 },
	{ SC_MOVE, 0xF1 }, { SC_ACT_CK, ACT_DOWN }, { SC_MOVE_TIME, 10 },
	{ SC_MOVE_NOW, MOVE_GETUP_PLACE + 1 }, { SC_ACT_CK, ACT_STAND }, { SC_MOVE, MOVE_DASH_FRONT },
	{ SC_WAIT, 10 }, { SC_MOVE, MOVE_HOLD_HIGH }, { SC_WAIT, 70 }, { SC_MOVE, MOVE_FRONT },
	{ SC_KEEP, 10 }, { SC_MOVE, 0xDE }, { SC_MOVE, 0xE2 }, { SC_NEXT, 0xF6 }, { SC_MOVE, 0xF3 },
	{ SC_WAIT, 25 }, { SC_MOVE, MOVE_STAND }, { SC_END, 0 },
} ;
static CMD_SCRIPT place03_b[] = {
	{ SC_MOVE_NOW, MOVE_STAND }, { SC_WAIT, 400 }, { SC_MOVE, MOVE_JUMP_FRONT_B2 },
	{ SC_MOVE, 0x115 }, { SC_NEXT, 0x116 }, { SC_NEXT, 0x117 }, { SC_MOVE, 0x109 }, { SC_UKEMI, 4 },
	{ SC_MOVE, 0xF1 }, { SC_MOVE, MOVE_JUMP_B3 }, { SC_UKEMI, 4 }, { SC_MOVE, MOVE_DASH_FRONT },
	{ SC_WAIT, 10 }, { SC_MOVE, MOVE_HOLD_HIGH }, { SC_ACT_CK, ACT_HOLD_HIT }, { SC_NEXT, 0x18A },
	{ SC_NEXT, 0x18C }, { SC_MOVE, MOVE_DASH_FRONT }, { SC_WAIT, 6 }, { SC_MOVE, 0x115 },
	{ SC_ACT_CK, ACT_STAND }, { SC_BACK, 1 }, { SC_MOVE_BACK, MOVE_TURNED_DASH_FRONT },
	{ SC_MOVE, MOVE_ROUND + ROUND_FRONT_UP }, { SC_MOVE_TIME, 50 },
	{ SC_MOVE, MOVE_ROUND_STOP + ROUND_FRONT_UP }, { SC_WAIT, 10 }, { SC_MOVE, MOVE_BACK },
	{ SC_KEEP, 80 }, { SC_MOVE, MOVE_STAND }, { SC_WAIT, 1 }, { SC_END, 0 },
} ;
/* no storyboard plays it */
static CMD_SCRIPT place04_a[] = {
	{ SC_MOVE_NOW, MOVE_STAND }, { SC_WAIT, 720 }, { SC_MOVE, 0x110 },
	{ SC_MOVE_BACK, MOVE_TURNED_B2_HIGH }, { SC_NEXT, 0x113 }, { SC_NEXT, 0x115 },
	{ SC_NEXT, 0x116 }, { SC_NEXT, 0x119 }, { SC_MOVE, 0xF6 }, { SC_WAIT_NEXT, 10 },
	{ SC_NEXT, 0xF9 }, { SC_UKEMI, 4 }, { SC_MOVE, 0x109 }, { SC_MOVE_BACK, MOVE_TURNED_B2_MID },
	{ SC_MOVE, MOVE_B2_HIGH }, { SC_MOVE_BACK, 0x12A }, { SC_MOVE_BACK, MOVE_DASH_BACK },
	{ SC_WAIT, 5 }, { SC_MOVE_BACK, 0xE5 }, { SC_MOVE_BACK, MOVE_TURNED_B2_HIGH },
	{ SC_NEXT, 0x113 }, { SC_NEXT, 0x115 }, { SC_NEXT, 0x116 }, { SC_NEXT, 0x117 },
	{ SC_ACT_CK, ACT_DOWN }, { SC_MOVE_TIME, 5 }, { SC_GETUP, 1 }, { SC_MOVE, MOVE_HOLD_TOP },
	{ SC_MOVE, 0x137 }, { SC_WAIT, 10 }, { SC_MOVE, 0xF6 }, { SC_MOVE_BACK, 0x126 },
	{ SC_UKEMI, 4 }, { SC_MOVE, MOVE_DASH_FRONT }, { SC_WAIT, 10 }, { SC_MOVE, MOVE_BACK },
	{ SC_KEEP, 55 }, { SC_MOVE, MOVE_HOLD_MID2 }, { SC_MOVE, 0x110 }, { SC_END, 0 },
} ;
static CMD_SCRIPT place04_b[] = {
	{ SC_MOVE_NOW, MOVE_STAND }, { SC_WAIT, 720 }, { SC_WAIT, 30 }, { SC_MOVE, MOVE_CROUCH },
	{ SC_KEEP, 40 }, { SC_MOVE, MOVE_BACK }, { SC_KEEP, 100 }, { SC_MOVE, MOVE_B3_HIGH },
	{ SC_ACT_CK, ACT_STUN }, { SC_MOVE_TIME, 30 }, { SC_MOVE_NOW, MOVE_HOLD_MID }, { SC_WAIT, 5 },
	{ SC_MOVE, MOVE_DASH_FRONT }, { SC_WAIT, 15 }, { SC_MOVE, MOVE_B3_HIGH },
	{ SC_ACT_CK, ACT_DOWN }, { SC_MOVE_TIME, 30 }, { SC_MOVE_NOW, MOVE_GETUP_PLACE },
	{ SC_MOVE, MOVE_BACK }, { SC_KEEP, 60 }, { SC_MOVE, MOVE_HOLD_HIGH },
	{ SC_MOVE, MOVE_DASH_FRONT }, { SC_WAIT, 15 }, { SC_MOVE, 0x110 }, { SC_OPP_ACT_CK, ACT_ATT },
	{ SC_BACK, 1 }, { SC_MOVE_BACK, MOVE_TURNED_B3_HIGH }, { SC_ACT_CK, ACT_STUN },
	{ SC_MOVE, 0x120 }, { SC_MOVE, MOVE_B2_HIGH }, { SC_NEXT, 0xFD }, { SC_NEXT, 0xFF },
	{ SC_NEXT, 0x100 }, { SC_END, 0 },
} ;
/* no storyboard plays it */
static CMD_SCRIPT place05_a[] = {
	{ SC_MOVE, MOVE_STAND }, { SC_WAIT, 120 }, { SC_MOVE, MOVE_BACK }, { SC_KEEP, 25 },
	{ SC_MOVE, 0x10F }, { SC_ACT_CK, ACT_THROW }, { SC_NEXT, 0x165 }, { SC_MOVE, MOVE_DASH_FRONT },
	{ SC_WAIT, 8 }, { SC_MOVE, 0xEB }, { SC_NEXT, 0xEC }, { SC_NEXT, 0xEE },
	{ SC_ACT_CK, ACT_DOWN }, { SC_MOVE_TIME, 10 }, { SC_MOVE_NOW, MOVE_GETUP_PLACE + 4 },
	{ SC_NEXT, MOVE_GETUP_ATT }, { SC_MOVE_CK, 0x17F }, { SC_UKEMI, 2 },
	{ SC_MOVE, MOVE_DASH_FRONT }, { SC_WAIT, 10 }, { SC_MOVE, MOVE_RUN }, { SC_MOVE, MOVE_FRONT },
	{ SC_KEEP, 15 }, { SC_MOVE, MOVE_JUMP_FRONT }, { SC_MOVE_TIME, 10 },
	{ SC_MOVE_NOW, MOVE_AIR_FRONT_B3 }, { SC_WAIT, 10 }, { SC_MOVE, MOVE_CROUCH_BACK },
	{ SC_KEEP, 30 }, { SC_OPP_MOVE_CK, 0xFF }, { SC_TIME, 17 }, { SC_MOVE_NOW, MOVE_HOLD_MID2 },
	{ SC_ACT_CK, ACT_HOLD_HIT }, { SC_NEXT, 0x181 }, { SC_ACT_CK, ACT_STAND }, { SC_WAIT, 60 },
	{ SC_MOVE_NOW, 0xAA }, { SC_TIME, 220 }, { SC_MOVE, MOVE_STAND }, { SC_WAIT, 100 },
	{ SC_END, 0 },
} ;
static CMD_SCRIPT place05_b[] = {
	{ SC_MOVE, MOVE_STAND }, { SC_WAIT, 120 }, { SC_MOVE, 0xFF }, { SC_ACT_CK, ACT_DOWN },
	{ SC_MOVE_TIME, 10 }, { SC_MOVE_NOW, MOVE_GETUP_PLACE + 4 }, { SC_MOVE, MOVE_BACK },
	{ SC_KEEP, 30 }, { SC_MOVE, MOVE_HOLD_LOW }, { SC_MOVE, MOVE_HOLD_MID2 }, { SC_MOVE_CK, 0x17C },
	{ SC_NEXT, 0x17E }, { SC_MOVE, 0xE1 }, { SC_ACT_CK, ACT_DOWN }, { SC_MOVE_TIME, 20 },
	{ SC_MOVE_NOW, 0x10C }, { SC_MOVE, 0xF2 }, { SC_WAIT, 20 }, { SC_MOVE, 0xF0 },
	{ SC_MOVE, 0xFF }, { SC_ACT_CK, ACT_DOWN }, { SC_MOVE_TIME, 10 }, { SC_END, 0 },
} ;
/* no storyboard plays it */
static CMD_SCRIPT place07_a[] = {
	{ SC_MOVE_NOW, MOVE_STAND }, { SC_WAIT, 120 }, { SC_END, 0 },
} ;
static CMD_SCRIPT place07_b[] = {
	{ SC_MOVE_NOW, 0x11F }, { SC_WAIT, 10 }, { SC_END, 0 },
} ;
/* no storyboard plays it */
static CMD_SCRIPT place06_a[] = {
	{ SC_MOVE_NOW, MOVE_STAND }, { SC_OPP_MOVE_CK, 0xF6 }, { SC_TIME, 5 },
	{ SC_MOVE_NOW, MOVE_HOLD_MID }, { SC_WAIT, 15 }, { SC_MOVE, MOVE_JUMP_BACK_B3 },
	{ SC_MOVE, MOVE_DASH_FRONT }, { SC_WAIT, 5 }, { SC_MOVE, 0xF8 }, { SC_MOVE, MOVE_CROUCH },
	{ SC_KEEP, 10 }, { SC_MOVE, 0x116 }, { SC_END, 0 },
} ;
static CMD_SCRIPT place06_b[] = {
	{ SC_MOVE_NOW, 0xF2 }, { SC_MOVE, 0xF4 }, { SC_NEXT, 0xF5 }, { SC_NEXT, 0xF6 },
	{ SC_OPP_MOVE_CK, 0xFC }, { SC_MOVE_NOW, 0x1A0 }, { SC_TIME, 120 }, { SC_END, 0 },
} ;
/* no storyboard plays it */
static CMD_SCRIPT place08_a[] = {
	{ SC_MOVE_NOW, MOVE_STAND }, { SC_WAIT, 120 }, { SC_MOVE_NOW, 0x15F }, { SC_WAIT, 140 },
	{ SC_MOVE, 0x160 }, { SC_MOVE, MOVE_STAND }, { SC_WAIT, 200 }, { SC_END, 0 },
} ;
static CMD_SCRIPT place08_b[] = {
	{ SC_MOVE_NOW, 0x1A5 }, { SC_MOVE, MOVE_STAND }, { SC_WAIT, 1 }, { SC_END, 0 },
} ;
/* no storyboard plays it */
static CMD_SCRIPT place09_a[] = {
	{ SC_MOVE_NOW, 0x17F }, { SC_WAIT, 1 }, { SC_END, 0 },
} ;
/* no storyboard plays it */
static CMD_SCRIPT place10_a[] = {
	{ SC_MOVE, 0x116 }, { SC_WAIT, 1 }, { SC_MOVE, 0xDE }, { SC_MOVE, MOVE_CROUCH }, { SC_KEEP, 5 },
	{ SC_MOVE, 0xE3 }, { SC_MOVE, 0x101 }, { SC_MOVE, 0xE3 }, { SC_MOVE, 0xEC }, { SC_WAIT, 60 },
	{ SC_WAIT, 60 }, { SC_END, 0 },
} ;
static CMD_SCRIPT place10_b[] = {
	{ SC_MOVE_NOW, 0x1B6 }, { SC_WAIT, 1 }, { SC_END, 0 },
} ;
/* no storyboard plays it */
static CMD_SCRIPT place11_a[] = {
	{ SC_MOVE_NOW, MOVE_APPEAR }, { SC_MOVE_CK, MOVE_STAND }, { SC_OPP_MOVE_CK, MOVE_STAND },
	{ SC_MOVE, 0x128 }, { SC_MOVE, MOVE_JUMP_FRONT_B2 }, { SC_MOVE, MOVE_B2_HIGH },
	{ SC_NEXT, 0xF4 }, { SC_NEXT, 0xF6 }, { SC_NEXT, 0xF8 }, { SC_ACT_CK, ACT_DOWN },
	{ SC_GETUP, 2 }, { SC_OPP_MOVE_CK, MOVE_STAND }, { SC_END, 0 },
} ;
static CMD_SCRIPT place11_b[] = {
	{ SC_MOVE_NOW, MOVE_APPEAR }, { SC_MOVE_CK, MOVE_STAND }, { SC_OPP_MOVE_CK, MOVE_STAND },
	{ SC_MOVE, MOVE_DASH_FRONT }, { SC_KEEP, 5 }, { SC_UKEMI, 3 }, { SC_MOVE, MOVE_BACK },
	{ SC_KEEP, 120 }, { SC_MOVE, 0x11A }, { SC_NEXT, 0x155 }, { SC_NEXT, 0x159 },
	{ SC_MOVE_CK, MOVE_STAND }, { SC_END, 0 },
} ;
/* no storyboard plays it */
static CMD_SCRIPT place12_a[] = {
	{ SC_ACT_CK, ACT_DOWN }, { SC_GETUP, 2 }, { SC_UKEMI, 2 }, { SC_MOVE, MOVE_DASH_FRONT },
	{ SC_KEEP, 15 }, { SC_MOVE, 0x12A }, { SC_OPP_ACT_CK, ACT_DOWN }, { SC_END, 0 },
} ;
static CMD_SCRIPT place12_b[] = {
	{ SC_MOVE, MOVE_TAG_IN }, { SC_MOVE, 0x117 }, { SC_NEXT, 0x136 }, { SC_NEXT, 0x13A },
	{ SC_MOVE, MOVE_DASH_FRONT }, { SC_KEEP, 20 }, { SC_MOVE, 0x116 }, { SC_END, 0 },
} ;
/* no storyboard plays it */
static CMD_SCRIPT place13_a[] = {
	{ SC_MOVE, MOVE_TAG_IN }, { SC_MOVE, MOVE_DASH_FRONT }, { SC_MOVE, 0x137 }, { SC_WAIT, 10 },
	{ SC_MOVE, MOVE_DASH_FRONT }, { SC_KEEP, 5 }, { SC_MOVE, 0x135 }, { SC_MOVE, MOVE_DASH_FRONT },
	{ SC_KEEP, 15 }, { SC_OPP_MOVE_CK, 0xF5 }, { SC_MOVE, MOVE_BACK }, { SC_KEEP, 5 },
	{ SC_OPP_MOVE_CK, 0xF6 }, { SC_WAIT, 5 }, { SC_MOVE, MOVE_HOLD_MID }, { SC_MOVE, 0xDC },
	{ SC_MOVE, MOVE_STAND }, { SC_WAIT, 120 }, { SC_WAIT, 120 }, { SC_END, 0 },
} ;
static CMD_SCRIPT place13_b[] = {
	{ SC_OPP_MOVE_CK, MOVE_STAND }, { SC_TIME, 10 }, { SC_GETUP, 2 }, { SC_MOVE, MOVE_HOLD_TOP },
	{ SC_ACT_CK, ACT_STAND }, { SC_MOVE_BACK, MOVE_HOLD_TURNED }, { SC_UKEMI, 2 },
	{ SC_MOVE, 0xF4 }, { SC_NEXT, 0xF5 }, { SC_NEXT, 0xF6 }, { SC_END, 0 },
} ;
/* no storyboard plays it */
static CMD_SCRIPT place14_a[] = {
	{ SC_MOVE_NOW, 0x17C }, { SC_WAIT, 1 }, { SC_END, 0 },
} ;
/* no storyboard plays it */
static CMD_SCRIPT place15_a[] = {
	{ SC_MOVE_NOW, 0x17D }, { SC_WAIT, 1 }, { SC_END, 0 },
} ;
/* AYANE: conte_43, 44, 57, 60 */
static CMD_SCRIPT place16_a[] = {
	{ SC_MOVE, 0x198 }, { SC_WAIT, 1 }, { SC_END, 0 },
} ;
/* KASUMI: conte_43, 44, 57, 60 */
static CMD_SCRIPT place16_b[] = {
	{ SC_WAIT, 231 }, { SC_MOVE, 0x195 }, { SC_WAIT, 1 }, { SC_END, 0 },
} ;
/* AYANE: conte_71 */
static CMD_SCRIPT place82_a[] = {
	{ SC_MOVE, 0x197 }, { SC_WAIT, 1 }, { SC_END, 0 },
} ;
/* KASUMI: conte_71 */
static CMD_SCRIPT place82_b[] = {
	{ SC_WAIT, 141 }, { SC_MOVE, 0x195 }, { SC_WAIT, 1 }, { SC_END, 0 },
} ;
/* no storyboard plays it */
static CMD_SCRIPT place17_a[] = {
	{ SC_MOVE_NOW, MOVE_STAND }, { SC_WAIT, 20 }, { SC_MOVE, 0x127 }, { SC_ACT_CK, ACT_STAND },
	{ SC_ACT_CK, ACT_STAND }, { SC_MOVE, MOVE_DASH_FRONT }, { SC_KEEP, 2 },
	{ SC_MOVE, MOVE_JUMP_B3 }, { SC_ACT_CK, ACT_STAND }, { SC_MOVE, 0x149 }, { SC_NEXT, 0x14A },
	{ SC_NEXT, 0x14C }, { SC_OPP_ACT_CK, ACT_ATT }, { SC_MOVE, MOVE_HOLD_LOW2 },
	{ SC_ACT_CK, ACT_STAND }, { SC_WAIT, 3 }, { SC_MOVE, 0xE7 }, { SC_ACT_CK, ACT_STAND },
	{ SC_MOVE, 0xE9 }, { SC_KEEP, 5 }, { SC_OPP_MOVE_CK, 0xEE }, { SC_MOVE_NOW, MOVE_HOLD_MID2 },
	{ SC_UKEMI, 4 }, { SC_ACT_CK, ACT_STAND }, { SC_MOVE, MOVE_CROUCH }, { SC_KEEP, 20 },
	{ SC_MOVE, 0x111 }, { SC_ACT_CK, ACT_STAND }, { SC_MOVE, MOVE_JUMP_FRONT_B2 },
	{ SC_ACT_CK, ACT_STAND }, { SC_MOVE, MOVE_DASH_FRONT }, { SC_KEEP, 5 }, { SC_MOVE, 0x155 },
	{ SC_ACT_CK, ACT_STAND }, { SC_MOVE, 0xE7 }, { SC_ACT_CK, ACT_STAND }, { SC_MOVE, 0xEA },
	{ SC_KEEP, 10 }, { SC_WAIT, 17 }, { SC_MOVE, 0x152 }, { SC_ACT_CK, ACT_STAND },
	{ SC_MOVE, 0x11E }, { SC_ACT_CK, ACT_STAND }, { SC_MOVE, MOVE_CROUCH_IN }, { SC_KEEP, 6 },
	{ SC_MOVE, 0x120 }, { SC_ACT_CK, ACT_STAND }, { SC_MOVE, MOVE_JUMP_BACK_B3 },
	{ SC_ACT_CK, ACT_STAND }, { SC_MOVE_BACK, 0x139 }, { SC_WAIT, 120 }, { SC_END, 0 },
} ;
static CMD_SCRIPT place17_b[] = {
	{ SC_MOVE_NOW, MOVE_STAND }, { SC_WAIT, 20 }, { SC_ACT_CK, ACT_DOWN }, { SC_MOVE_TIME, 15 },
	{ SC_MOVE_NOW, MOVE_GETUP_FRONT + 1 }, { SC_NEXT, MOVE_GETUP_ATT_LOW }, { SC_ACT_CK, ACT_DOWN },
	{ SC_MOVE_TIME, 15 }, { SC_MOVE_NOW, MOVE_GETUP_FRONT + 4 }, { SC_NEXT, MOVE_GETUP_ATT },
	{ SC_ACT_CK, ACT_STAND }, { SC_MOVE, 0xEE }, { SC_ACT_CK, ACT_STAND },
	{ SC_MOVE, MOVE_DASH_FRONT }, { SC_KEEP, 5 }, { SC_OPP_ACT_CK, ACT_STAND }, { SC_MOVE, 0x11D },
	{ SC_OPP_MOVE_CK, MOVE_DASH_FRONT }, { SC_MOVE_NOW, MOVE_HOLD_MID2 }, { SC_ACT_CK, ACT_DOWN },
	{ SC_MOVE_TIME, 15 }, { SC_MOVE_NOW, MOVE_GETUP_DOWN + 4 }, { SC_NEXT, MOVE_GETUP_ATT },
	{ SC_END, 0 },
} ;
/* no storyboard plays it */
static CMD_SCRIPT place18_a[] = {
	{ SC_MOVE_NOW, 0x18E }, { SC_WAIT, 1 }, { SC_END, 0 },
} ;
static CMD_SCRIPT place18_b[] = {
	{ SC_MOVE_NOW, MOVE_STAND }, { SC_WAIT, 1000 }, { SC_MOVE_NOW, 0x177 }, { SC_WAIT, 1 },
	{ SC_END, 0 },
} ;
/* no storyboard plays it */
static CMD_SCRIPT place19_a[] = {
	{ SC_MOVE_NOW, MOVE_JUMP_B3 }, { SC_ACT_CK, ACT_STAND }, { SC_MOVE, 0x14D }, { SC_NEXT, 0x14E },
	{ SC_MOVE, 0x140 }, { SC_NEXT, 0x141 }, { SC_NEXT, 0x142 }, { SC_NEXT, 0x104 }, { SC_WAIT, 10 },
	{ SC_MOVE_BACK, MOVE_TURNED_B3_MID }, { SC_UKEMI, 2 }, { SC_ACT_CK, ACT_STAND },
	{ SC_MOVE, MOVE_ROUND + ROUND_UP }, { SC_MOVE_TIME, 120 },
	{ SC_MOVE, MOVE_ROUND_STOP + ROUND_UP }, { SC_END, 0 },
} ;
static CMD_SCRIPT place19_b[] = {
	{ SC_MOVE_NOW, MOVE_STAND }, { SC_WAIT, 10 }, { SC_MOVE, 0xF8 }, { SC_UKEMI, 3 },
	{ SC_OPP_MOVE_CK, 0x141 }, { SC_ACT_CK, ACT_STAND }, { SC_MOVE, MOVE_B3_HIGH },
	{ SC_OPP_MOVE_CK, MOVE_TURNED_B3_MID }, { SC_MOVE, MOVE_BACK }, { SC_KEEP, 10 },
	{ SC_MOVE, 0x11E }, { SC_NEXT, 0x135 }, { SC_NEXT, 0x139 },
	{ SC_OPP_MOVE_CK, MOVE_ROUND + ROUND_UP }, { SC_MOVE, MOVE_ROUND + ROUND_UP },
	{ SC_MOVE_TIME, 120 }, { SC_MOVE, MOVE_ROUND_STOP + ROUND_DOWN }, { SC_END, 0 },
} ;
/* no storyboard plays it */
static CMD_SCRIPT place20_a[] = {
	{ SC_WAIT, 50 }, { SC_MOVE, MOVE_B3_HIGH }, { SC_UKEMI, 4 }, { SC_MOVE, 0xED },
	{ SC_ACT_CK, ACT_STUN }, { SC_MOVE_TIME, 30 }, { SC_MOVE_NOW, MOVE_HOLD_HIGH },
	{ SC_MOVE, MOVE_DASH_FRONT }, { SC_WAIT, 10 }, { SC_MOVE, 0xF1 }, { SC_ACT_CK, ACT_DOWN },
	{ SC_MOVE_TIME, 10 }, { SC_MOVE_NOW, MOVE_GETUP_PLACE + 1 }, { SC_ACT_CK, ACT_STAND },
	{ SC_MOVE, MOVE_DASH_FRONT }, { SC_WAIT, 10 }, { SC_MOVE, MOVE_HOLD_HIGH }, { SC_WAIT, 70 },
	{ SC_MOVE, MOVE_FRONT }, { SC_KEEP, 10 }, { SC_MOVE, 0xDE }, { SC_MOVE, 0xE2 },
	{ SC_NEXT, 0xF6 }, { SC_MOVE, 0xF3 }, { SC_WAIT, 25 }, { SC_MOVE, 0x10E },
	{ SC_MOVE, MOVE_STAND }, { SC_END, 0 },
} ;
static CMD_SCRIPT place20_b[] = {
	{ SC_MOVE, MOVE_JUMP_FRONT_B2 }, { SC_MOVE, 0x115 }, { SC_NEXT, 0x116 }, { SC_NEXT, 0x117 },
	{ SC_MOVE, 0x109 }, { SC_UKEMI, 4 }, { SC_MOVE, 0xF1 }, { SC_MOVE, MOVE_JUMP_B3 },
	{ SC_UKEMI, 4 }, { SC_MOVE, MOVE_DASH_FRONT }, { SC_WAIT, 10 }, { SC_MOVE, MOVE_HOLD_HIGH },
	{ SC_ACT_CK, ACT_HOLD_HIT }, { SC_NEXT, 0x18A }, { SC_NEXT, 0x18C },
	{ SC_MOVE, MOVE_DASH_FRONT }, { SC_WAIT, 6 }, { SC_MOVE, 0x115 }, { SC_ACT_CK, ACT_STAND },
	{ SC_BACK, 1 }, { SC_MOVE_BACK, MOVE_TURNED_DASH_FRONT },
	{ SC_MOVE, MOVE_ROUND + ROUND_FRONT_UP }, { SC_MOVE_TIME, 50 },
	{ SC_MOVE, MOVE_ROUND_STOP + ROUND_FRONT_UP }, { SC_WAIT, 10 }, { SC_MOVE, MOVE_BACK },
	{ SC_KEEP, 80 }, { SC_MOVE, MOVE_STAND }, { SC_WAIT, 1 }, { SC_END, 0 },
} ;
/* KASUMI: conte_55, 57, 74 */
static CMD_SCRIPT place21_a[] = {
	{ SC_MOVE_NOW, 0x17E }, { SC_WAIT, 1 }, { SC_END, 0 },
} ;
/* AYANE: conte_05, 56, 57, 59, 60 */
static CMD_SCRIPT place22_a[] = {
	{ SC_MOVE, 0x191 }, { SC_WAIT, 1 }, { SC_END, 0 },
} ;
/* KASUMI: conte_05, 56, 57, 59, 60 */
static CMD_SCRIPT place22_b[] = {
	{ SC_MOVE, 0x180 }, { SC_WAIT, 1 }, { SC_END, 0 },
} ;
/* AYANE: conte_06, 36, 59 */
static CMD_SCRIPT place23_a[] = {
	{ SC_MOVE, 0x192 }, { SC_WAIT, 1 }, { SC_END, 0 },
} ;
/* nothing plays this one */
static CMD_SCRIPT place23_b2[] = {
	{ SC_MOVE_NOW, MOVE_STAND }, { SC_WAIT, 30 }, { SC_MOVE_NOW, MOVE_JUMP }, { SC_WAIT, 30 },
	{ SC_END, 0 },
} ;
/* AYANE: conte_02, 59, 60 */
static CMD_SCRIPT place24_a[] = {
	{ SC_MOVE, 0x193 }, { SC_WAIT, 410 }, { SC_END, 0 },
} ;
/* KASUMI: conte_03, 56, 57 */
static CMD_SCRIPT place25_a[] = {
	{ SC_MOVE, 0x187 }, { SC_WAIT, 240 }, { SC_END, 0 },
} ;
/* KASUMI: conte_03, 56, 57 */
static CMD_SCRIPT place25_b[] = {
	{ SC_WAIT, 8 }, { SC_MOVE, 0x189 }, { SC_WAIT, 1 }, { SC_MOVE_BACK, 0x188 },
	{ SC_WAIT, 1 }, { SC_END, 0 },
} ;
/* KASUMI: conte_74 */
static CMD_SCRIPT place83_b[] = {
	{ SC_MOVE_BACK, 0x188 }, { SC_WAIT, 1 }, { SC_END, 0 },
} ;
/* KASUMI: conte_03, 56, 57, 74 */
static CMD_SCRIPT place26_b[] = {
	{ SC_MOVE, 0x183 }, { SC_WAIT, 180 }, { SC_END, 0 },
} ;
/* KASUMI: conte_04, 35, 56 */
static CMD_SCRIPT place27_a[] = {
	{ SC_MOVE, 0x189 }, { SC_WAIT, 240 }, { SC_END, 0 },
} ;
/* AYANE: conte_04, 35, 56 */
static CMD_SCRIPT place27_b[] = {
	{ SC_MOVE, 0x196 }, { SC_WAIT, 240 }, { SC_END, 0 },
} ;
/* KASUMI: conte_07, 56, 57, 61 */
static CMD_SCRIPT place28_a[] = {
	{ SC_MOVE, 0x180 }, { SC_END, 0 },
} ;
/* EIN: conte_07, 56, 57, 61 */
static CMD_SCRIPT place28_b[] = {
	{ SC_MOVE, 0x171 }, { SC_END, 0 },
} ;
/* KASUMI: conte_08 */
static CMD_SCRIPT place29_a[] = {
	{ SC_MOVE_BACK, 0x18A }, { SC_END, 0 },
} ;
/* EIN: conte_08 */
static CMD_SCRIPT place29_b[] = {
	{ SC_MOVE, 0x166 }, { SC_END, 0 },
} ;
/* HELENA: conte_09, 38, 65 */
static CMD_SCRIPT place30_a[] = {
	{ SC_MOVE, 0x19A }, { SC_END, 0 },
} ;
/* HELENA: conte_10, 57, 59, 60, 65 */
static CMD_SCRIPT place31_a[] = {
	{ SC_MOVE, 0x193 }, { SC_MOVE, 0x194 }, { SC_END, 0 },
} ;
/* AYANE: conte_10, 57, 59, 60, 65 */
static CMD_SCRIPT place31_b[] = {
	{ SC_MOVE, 0x194 }, { SC_WAIT, 59 }, { SC_MOVE, 0x195 }, { SC_END, 0 },
} ;
/* no storyboard plays it */
static CMD_SCRIPT place32_a[] = {
	{ SC_MOVE, 0x19B }, { SC_END, 0 },
} ;
static CMD_SCRIPT place32_b[] = {
	{ SC_MOVE, 0x197 }, { SC_END, 0 },
} ;
/* HELENA: conte_11, 65 */
static CMD_SCRIPT place33_a[] = {
	{ SC_MOVE, 0x196 }, { SC_MOVE, 0x198 }, { SC_END, 0 },
} ;
/* HELENA: conte_11, 65 */
static CMD_SCRIPT place81_a[] = {
	{ SC_MOVE_BACK, 0x195 }, { SC_END, 0 },
} ;
/* MAM: conte_11, 65 */
static CMD_SCRIPT place33_b[] = {
	{ SC_WAIT, 240 }, { SC_MOVE, 0xD2 }, { SC_WAIT, 149 }, { SC_MOVE_BACK, 0xD3 },
	{ SC_END, 0 },
} ;
/* no storyboard plays it */
static CMD_SCRIPT place34_a[] = {
	{ SC_MOVE_BACK, 0x18C }, { SC_MOVE, 0x194 }, { SC_END, 0 },
} ;
static CMD_SCRIPT place34_b[] = {
	{ SC_MOVE, 0x168 }, { SC_END, 0 },
} ;
/* HELENA: conte_12 */
static CMD_SCRIPT place35_a[] = {
	{ SC_MOVE, 0x19C }, { SC_END, 0 },
} ;
/* BANKOTSUBOU: conte_13 */
static CMD_SCRIPT place36_a[] = {
	{ SC_WAIT, 60 }, { SC_MOVE, 0x120 }, { SC_WAIT, 14 }, { SC_MOVE, 0x120 }, { SC_WAIT, 119 },
	{ SC_MOVE, 0x121 }, { SC_END, 0 },
} ;
/* EIN: conte_14 */
static CMD_SCRIPT place37_a[] = {
	{ SC_MOVE_BACK, 0x165 }, { SC_END, 0 },
} ;
/* KASUMI: conte_14 */
static CMD_SCRIPT place37_b[] = {
	{ SC_MOVE, 0x18B }, { SC_END, 0 },
} ;
/* no storyboard plays it */
static CMD_SCRIPT place38_a[] = {
	{ SC_MOVE_BACK, 0x167 }, { SC_MOVE, 0x169 }, { SC_END, 0 },
} ;
static CMD_SCRIPT place38_b[] = {
	{ SC_MOVE, 0x18D }, { SC_END, 0 },
} ;
/* no storyboard plays it */
static CMD_SCRIPT place39_a[] = {
	{ SC_MOVE, 0x184 }, { SC_END, 0 },
} ;
/* HAYABUSA: conte_15, 56, 57, 62 */
static CMD_SCRIPT place40_a[] = {
	{ SC_WAIT, 15 }, { SC_MOVE, 0x1BA }, { SC_WAIT, 24 }, { SC_MOVE, 0x1BC }, { SC_WAIT, 14 },
	{ SC_MOVE, 0x1BD }, { SC_MOVE, 0x1BE }, { SC_END, 0 },
} ;
/* KASUMI: conte_15, 56, 57, 62 */
static CMD_SCRIPT place40_b[] = {
	{ SC_MOVE, 0x18E }, { SC_WAIT, 29 }, { SC_MOVE, 0x18F }, { SC_WAIT, 43 },
	{ SC_MOVE_BACK, 0x190 }, { SC_END, 0 },
} ;
/* EIN: conte_17, 39, 57, 61, 65 */
static CMD_SCRIPT place41_a[] = {
	{ SC_MOVE, 0x162 }, { SC_END, 0 },
} ;
/* HELENA: conte_17, 39, 57, 61, 65 */
static CMD_SCRIPT place41_b[] = {
	{ SC_MOVE, 0x1A0 }, { SC_END, 0 },
} ;
/* LEIFANG: conte_18, 38, 57, 64, 70, 71 */
static CMD_SCRIPT place42_a[] = {
	{ SC_MOVE, 0x17B }, { SC_WAIT, 59 }, { SC_MOVE, 0x17C }, { SC_END, 0 },
} ;
/* JANNLEE: conte_18, 38, 57, 64, 70, 71 */
static CMD_SCRIPT place42_b[] = {
	{ SC_WAIT, 89 }, { SC_MOVE, 0x161 }, { SC_END, 0 },
} ;
/* EIN: conte_19, 61 */
static CMD_SCRIPT place43_a[] = {
	{ SC_MOVE, 0x16A }, { SC_TIME, 329 }, { SC_MOVE, 0x16B }, { SC_WAIT, 99 },
	{ SC_MOVE, 0x16C }, { SC_WAIT, 164 }, { SC_MOVE, 0x16D }, { SC_END, 0 },
} ;
/* BANKOTSUBOU: conte_19, 61 */
static CMD_SCRIPT place43_b[] = {
	{ SC_MOVE, 0x12A }, { SC_MOVE_BACK, 0x12A }, { SC_MOVE_BACK, 0x12B }, { SC_END, 0 },
} ;
/* HAYABUSA: conte_20, 37, 62 */
static CMD_SCRIPT place44_a[] = {
	{ SC_MOVE, 0x1BF }, { SC_END, 0 },
} ;
/* BANKOTSUBOU: conte_20, 37, 62 */
static CMD_SCRIPT place44_b[] = {
	{ SC_WAIT, 60 }, { SC_MOVE, 0x12C }, { SC_END, 0 },
} ;
/* BANKOTSUBOU: conte_21 */
static CMD_SCRIPT place45_a[] = {
	{ SC_MOVE, 0x127 }, { SC_END, 0 },
} ;
/* EIN: conte_22, 61 */
static CMD_SCRIPT place46_a[] = {
	{ SC_MOVE, 0x16E }, { SC_MOVE_BACK, 0x170 }, { SC_END, 0 },
} ;
/* HAYABUSA: conte_23, 62 */
static CMD_SCRIPT place47_a[] = {
	{ SC_MOVE, 0x1C0 }, { SC_END, 0 },
} ;
/* BANKOTSUBOU: conte_23, 62 */
static CMD_SCRIPT place47_b[] = {
	{ SC_MOVE_BACK, 0x12D }, { SC_END, 0 },
} ;
/* LEIFANG: conte_24, 64 */
static CMD_SCRIPT place48_a[] = {
	{ SC_MOVE, 0x17D }, { SC_END, 0 },
} ;
/* TINA: conte_25, 67, 73 */
static CMD_SCRIPT place49_a[] = {
	{ SC_WAIT, 179 }, { SC_MOVE, 0x1AC }, { SC_END, 0 },
} ;
/* BASS: conte_25, 67, 73 */
static CMD_SCRIPT place49_b[] = {
	{ SC_MOVE, 0x1AB }, { SC_END, 0 },
} ;
/* BASS: conte_26, 67, 73 */
static CMD_SCRIPT place50_a[] = {
	{ SC_WAIT, 26 }, { SC_MOVE_BACK, 0x1AC }, { SC_END, 0 },
} ;
/* TINA: conte_26, 67, 73 */
static CMD_SCRIPT place50_b[] = {
	{ SC_MOVE, 0x1AE }, { SC_WAIT, 103 }, { SC_MOVE, 0x1AD }, { SC_END, 0 },
} ;
/* GENFU: conte_27, 41, 64, 69, 70 */
static CMD_SCRIPT place51_a[] = {
	{ SC_MOVE, 0x167 }, { SC_END, 0 },
} ;
/* JANNLEE: conte_27, 69, 70 */
static CMD_SCRIPT place51_b[] = {
	{ SC_MOVE, 0x161 }, { SC_END, 0 },
} ;
/* GENFU: conte_28, 69 */
static CMD_SCRIPT place52_a[] = {
	{ SC_MOVE, 0x169 }, { SC_END, 0 },
} ;
/* BANKOTSUBOU: conte_28, 69 */
static CMD_SCRIPT place52_b[] = {
	{ SC_MOVE, 0x12D }, { SC_END, 0 },
} ;
/* no storyboard plays it */
static CMD_SCRIPT place53_a[] = {
	{ SC_MOVE, 0x19E }, { SC_END, 0 },
} ;
static CMD_SCRIPT place53_b[] = {
	{ SC_WAIT, 80 }, { SC_MOVE_BACK, 0xD2 }, { SC_END, 0 },
} ;
/* BASS: conte_30, 63, 67, 72, 73 */
static CMD_SCRIPT place54_a[] = {
	{ SC_WAIT, 59 }, { SC_MOVE, 0x1A9 }, { SC_END, 0 },
} ;
/* no storyboard plays it */
static CMD_SCRIPT place55_a[] = {
	{ SC_MOVE, 0x164 }, { SC_END, 0 },
} ;
/* HELENA: conte_32, 64 */
static CMD_SCRIPT place56_a[] = {
	{ SC_MOVE_BACK, 0x18E }, { SC_END, 0 },
} ;
/* LEIFANG: conte_32, 64 */
static CMD_SCRIPT place56_b[] = {
	{ SC_WAIT, 206 }, { SC_MOVE, 0x177 }, { SC_END, 0 },
} ;
/* WAKABASS: conte_33, 63, 67, 73 */
static CMD_SCRIPT place57_a[] = {
	{ SC_MOVE, 0xD2 }, { SC_END, 0 },
} ;
/* EIN: conte_38 */
static CMD_SCRIPT place58_a[] = {
	{ SC_MOVE, 0x175 }, { SC_END, 0 },
} ;
/* JANNLEE: conte_38 */
static CMD_SCRIPT place59_a[] = {
	{ SC_MOVE, MOVE_BACK }, { SC_KEEP, 40 }, { SC_OPP_MOVE_CK, 0xF5 }, { SC_HOLD, MOVE_HOLD_MID },
	{ SC_MOVE, MOVE_JUMP_BACK_B3 }, { SC_MOVE, MOVE_JUMP_FRONT_B2 }, { SC_MOVE, MOVE_B2_MID },
	{ SC_MOVE, 0xF8 }, { SC_NEXT, 0xFA }, { SC_MOVE, 0xF6 }, { SC_END, 0 },
} ;
/* ZACK: conte_38 */
static CMD_SCRIPT place59_b[] = {
	{ SC_MOVE, MOVE_B2_HIGH }, { SC_NEXT, 0xF1 }, { SC_NEXT, 0xF3 }, { SC_NEXT, 0xF5 },
	{ SC_END, 0 },
} ;
/* LEIFANG: conte_38 */
static CMD_SCRIPT place60_a[] = {
	{ SC_MOVE, MOVE_B2_HIGH }, { SC_NEXT, 0xFD }, { SC_NEXT, 0x113 }, { SC_NEXT, 0x114 },
	{ SC_ACT_CK, ACT_DOWN }, { SC_OPP_ACT_CK, ACT_STAND }, { SC_GETUP, 0 },
	{ SC_MOVE, MOVE_FREE_WAY + ROUND_UP }, { SC_MOVE_TIME, 180 }, { SC_END, 0 },
} ;
/* AYANE: conte_38 */
static CMD_SCRIPT place60_b[] = {
	{ SC_MOVE, MOVE_BACK }, { SC_KEEP, 80 }, { SC_MOVE, 0x137 }, { SC_MOVE, 0xF6 },
	{ SC_NEXT, 0xF9 }, { SC_MOVE, 0xFD }, { SC_WAIT_NEXT, 3 }, { SC_NEXT, 0xFF },
	{ SC_MOVE_CK, MOVE_EDGE_FOLLOW }, { SC_MOVE, MOVE_FREE_WAY + ROUND_UP }, { SC_MOVE_TIME, 180 },
	{ SC_END, 0 },
} ;
/* ZACK: conte_38 */
static CMD_SCRIPT place61_a[] = {
	{ SC_WAIT, 10 }, { SC_MOVE, MOVE_CROUCH_BACK }, { SC_KEEP, 30 }, { SC_OPP_MOVE_CK, 0x10F },
	{ SC_MOVE, MOVE_BACK }, { SC_KEEP, 20 }, { SC_WAIT, 5 }, { SC_MOVE, MOVE_B2_MID },
	{ SC_MOVE, 0xEB }, { SC_NEXT, 0xEC }, { SC_NEXT, 0x109 }, { SC_WAIT, 10 }, { SC_MOVE, 0x12F },
	{ SC_END, 0 },
} ;
/* BASS: conte_38 */
static CMD_SCRIPT place61_b[] = {
	{ SC_WAIT, 10 }, { SC_MOVE, 0x10E }, { SC_NEXT, 0x10F }, { SC_MOVE, MOVE_B3_HIGH },
	{ SC_END, 0 },
} ;
/* LEIFANG: conte_41, 64 */
static CMD_SCRIPT place62_b[] = {
	{ SC_MOVE, 0x178 }, { SC_END, 0 },
} ;
/* BASS: conte_50 */
static CMD_SCRIPT place63_a[] = {
	{ SC_MOVE, 0x1AE }, { SC_WAIT, 29 }, { SC_MOVE, 0x1B0 }, { SC_END, 0 },
} ;
/* TINA: conte_50 */
static CMD_SCRIPT place63_b[] = {
	{ SC_MOVE, 0x1B0 }, { SC_END, 0 },
} ;
/* ZACK: conte_45, 57, 66, 68 */
static CMD_SCRIPT place64_a[] = {
	{ SC_WAIT, 80 }, { SC_MOVE, 0x175 }, { SC_MOVE, 0x176 }, { SC_END, 0 },
} ;
/* LEON: conte_45, 57, 66, 68 */
static CMD_SCRIPT place64_b[] = {
	{ SC_MOVE, 0x1A1 }, { SC_WAIT, 15 }, { SC_MOVE, 0x1A2 }, { SC_END, 0 },
} ;
/* ZACK: conte_46, 63, 66 */
static CMD_SCRIPT place65_a[] = {
	{ SC_MOVE, 0x177 }, { SC_WAIT, 50 }, { SC_MOVE, 0x178 }, { SC_END, 0 },
} ;
/* TINA: conte_46, 63, 66 */
static CMD_SCRIPT place65_b[] = {
	{ SC_MOVE, 0x1B1 }, { SC_WAIT, 119 }, { SC_MOVE, 0x1B2 }, { SC_END, 0 },
} ;
/* HAYABUSA: conte_52, 62 */
static CMD_SCRIPT place66_a[] = {
	{ SC_MOVE, 0x1C1 }, { SC_END, 0 },
} ;
/* EIN: conte_52, 62 */
static CMD_SCRIPT place66_b[] = {
	{ SC_WAIT, 65 }, { SC_MOVE, 0x172 }, { SC_END, 0 },
} ;
/* HAYABUSA: conte_53, 62 */
static CMD_SCRIPT place67_a[] = {
	{ SC_MOVE, 0x1C2 }, { SC_END, 0 },
} ;
/* KASUMI: conte_53, 62 */
static CMD_SCRIPT place67_b[] = {
	{ SC_WAIT, 40 }, { SC_MOVE, 0x196 }, { SC_END, 0 },
} ;
/* AYANE: conte_51, 57, 59, 60, 61 */
static CMD_SCRIPT place68_a[] = {
	{ SC_WAIT, 45 }, { SC_MOVE, 0x199 }, { SC_END, 0 },
} ;
/* EIN: conte_51, 57, 59, 60, 61 */
static CMD_SCRIPT place68_b[] = {
	{ SC_MOVE, 0x173 }, { SC_WAIT, 58 }, { SC_MOVE, 0x174 }, { SC_END, 0 },
} ;
/* TINA: conte_49, 57 */
static CMD_SCRIPT place69_a[] = {
	{ SC_WAIT, 83 }, { SC_MOVE, 0x1B0 }, { SC_END, 0 },
} ;
/* LEON: conte_48, 68 */
static CMD_SCRIPT place70_a[] = {
	{ SC_MOVE, 0x1A0 }, { SC_END, 0 },
} ;
/* ZACK: conte_47, 66 */
static CMD_SCRIPT place71_a[] = {
	{ SC_MOVE, 0x172 }, { SC_END, 0 },
} ;
/* HAYABUSA: conte_54 */
static CMD_SCRIPT place72_a[] = {
	{ SC_MOVE, 0x1C2 }, { SC_END, 0 },
} ;
/* KASUMI: conte_54 */
static CMD_SCRIPT place72_b[] = {
	{ SC_WAIT, 40 }, { SC_MOVE, 0x196 }, { SC_END, 0 },
} ;
/* EIN: conte_57, 74 */
static CMD_SCRIPT place73_a[] = {
	{ SC_MOVE, 0xEC }, { SC_NEXT, 0xED }, { SC_MOVE, MOVE_B2_HIGH }, { SC_NEXT, 0xE6 },
	{ SC_NEXT, 0xE7 }, { SC_MOVE, MOVE_FREE_WAY + ROUND_FRONT_UP }, { SC_MOVE_TIME, 25 },
	{ SC_MOVE, MOVE_DASH_FRONT }, { SC_WAIT, 15 }, { SC_MOVE, 0x108 }, { SC_NEXT, 0x10A },
	{ SC_ACT_CK, ACT_DOWN }, { SC_GETUP, 4 }, { SC_MOVE, 0x100 }, { SC_NEXT, 0x101 },
	{ SC_WAIT, 10 }, { SC_MOVE, MOVE_DASH_FRONT }, { SC_WAIT, 10 }, { SC_MOVE, MOVE_RUN },
	{ SC_MOVE, MOVE_FRONT }, { SC_KEEP, 30 }, { SC_MOVE_CK, MOVE_EDGE_FOLLOW },
	{ SC_MOVE, MOVE_FREE_WAY + ROUND_DOWN }, { SC_ACT_CK, ACT_STUN }, { SC_FALL_SLOW, 2 },
	{ SC_ACT_CK, ACT_STUN }, { SC_OPP_END, 0x141 }, { SC_MOVE_NOW, MOVE_HOLD_MID },
	{ SC_OPP_MOVE_CK, MOVE_GETUP_ATT_LOW }, { SC_TIME, 10 }, { SC_MOVE, MOVE_HOLD_LOW },
	{ SC_END, 0 },
} ;
/* HELENA: conte_57, 74 */
static CMD_SCRIPT place73_b[] = {
	{ SC_ACT_CK, ACT_HIT }, { SC_MOVE_CK, 0x215 }, { SC_MOVE_NOW, 0xCB }, { SC_OPP_END, 0x108 },
	{ SC_MOVE, MOVE_HOLD_MID }, { SC_ACT_CK, ACT_DOWN }, { SC_OPP_ACT_CK, ACT_STAND },
	{ SC_GETUP, 4 }, { SC_MOVE, 0x12C }, { SC_NEXT, 0x10A }, { SC_MOVE, MOVE_JUMP_B3 },
	{ SC_MOVE, 0x140 }, { SC_NEXT, 0x141 }, { SC_NEXT, 0x142 }, { SC_ACT_CK, ACT_DOWN },
	{ SC_GETUP, 0 }, { SC_NEXT, MOVE_GETUP_ATT_LOW }, { SC_END, 0 },
} ;
/* AYANE: conte_57, 71 */
static CMD_SCRIPT place74_b[] = {
	{ SC_MOVE, MOVE_FREE_WAY + ROUND_UP }, { SC_WAIT, 25 }, { SC_MOVE, MOVE_ROUND_STOP + ROUND_UP },
	{ SC_MOVE, 0x109 }, { SC_NEXT, 0x10A }, { SC_NEXT, 0x12C }, { SC_MOVE_BACK, 0xE2 },
	{ SC_MOVE, 0x137 }, { SC_MOVE, 0xF6 }, { SC_NEXT, 0xF9 }, { SC_MOVE, 0xFD },
	{ SC_WAIT_NEXT, 3 }, { SC_NEXT, 0xFF }, { SC_WAIT, 10 }, { SC_MOVE, MOVE_DASH_FRONT },
	{ SC_WAIT, 10 }, { SC_MOVE, MOVE_RUN }, { SC_MOVE, MOVE_FRONT }, { SC_KEEP, 15 },
	{ SC_MOVE, 0x10E }, { SC_MOVE_CK, MOVE_EDGE_FOLLOW }, { SC_MOVE, MOVE_FREE_WAY + ROUND_UP },
	{ SC_WAIT, 20 }, { SC_MOVE, MOVE_ROUND_STOP + ROUND_UP }, { SC_OPP_MOVE_CK, 0x145 },
	{ SC_WAIT, 5 }, { SC_MOVE, MOVE_B3_HIGH }, { SC_UKEMI, 0 }, { SC_WAIT, 20 },
	{ SC_OPP_END, 0x113 }, { SC_MOVE, MOVE_HOLD_MID }, { SC_END, 0 },
} ;
/* HELENA: conte_57, 71 */
static CMD_SCRIPT place74_a[] = {
	{ SC_MOVE, MOVE_FREE_WAY + ROUND_UP }, { SC_WAIT, 25 }, { SC_MOVE, MOVE_ROUND_STOP + ROUND_UP },
	{ SC_MOVE, MOVE_BACK }, { SC_KEEP_MOVE, 0x12C }, { SC_MOVE, MOVE_HOLD_MID },
	{ SC_ACT_CK, ACT_DOWN }, { SC_OPP_ACT_CK, ACT_STAND }, { SC_GETUP, 0 }, { SC_MOVE, 0xE5 },
	{ SC_MOVE, 0x145 }, { SC_NEXT, 0x146 }, { SC_NEXT, 0x148 }, { SC_MOVE, 0x140 },
	{ SC_NEXT, 0x141 }, { SC_NEXT, 0x142 }, { SC_MOVE, MOVE_DASH_FRONT }, { SC_WAIT, 20 },
	{ SC_MOVE, 0x158 }, { SC_MOVE, MOVE_JUMP_FRONT_B3 }, { SC_NEXT, 0x113 }, { SC_NEXT, 0x114 },
	{ SC_END, 0 },
} ;
/* ZACK: conte_57 */
static CMD_SCRIPT place75_a[] = {
	{ SC_MOVE, MOVE_DASH_FRONT }, { SC_WAIT, 10 }, { SC_MOVE, 0x139 }, { SC_MOVE_CK, 0x155 },
	{ SC_UKEMI, 2 }, { SC_MOVE, MOVE_BACK }, { SC_KEEP_MOVE, 0xF4 }, { SC_MOVE, MOVE_HOLD_MID },
	{ SC_ACT_CK, ACT_STAND }, { SC_MOVE_NOW, MOVE_TAG_IN }, { SC_ACT_CK, ACT_DOWN },
	{ SC_OPP_ACT_CK, ACT_STAND }, { SC_GETUP, 3 }, { SC_MOVE, MOVE_B3_HIGH }, { SC_NEXT, 0x11F },
	{ SC_NEXT, 0x120 }, { SC_WAIT_NEXT, 3 }, { SC_NEXT, 0x121 }, { SC_END, 0 },
} ;
/* HAYABUSA: conte_57 */
static CMD_SCRIPT place75_b[] = {
	{ SC_MOVE, MOVE_DASH_FRONT }, { SC_WAIT, 10 }, { SC_ACT_CK, ACT_DOWN },
	{ SC_OPP_ACT_CK, ACT_STAND }, { SC_GETUP, 0 }, { SC_MOVE, 0xE6 }, { SC_MOVE, 0x137 },
	{ SC_MOVE, MOVE_DASH_FRONT }, { SC_WAIT, 10 }, { SC_MOVE, MOVE_B2_HIGH }, { SC_NEXT, 0xF4 },
	{ SC_NEXT, 0x102 }, { SC_ACT_CK, ACT_DOWN }, { SC_GETUP, 0 }, { SC_MOVE, 0x139 },
	{ SC_MOVE, MOVE_BACK }, { SC_KEEP_MOVE, 0x120 }, { SC_MOVE, MOVE_HOLD_MID2 },
	{ SC_MOVE, MOVE_FRONT }, { SC_KEEP, 3 }, { SC_WAIT, 2 }, { SC_MOVE, 0x101 },
	{ SC_MOVE_BACK, MOVE_TURNED_B2_MID }, { SC_HIT, 0 }, { SC_MOVE_NOW, MOVE_TAG_IN },
	{ SC_WAIT, 8 }, { SC_MOVE, MOVE_B2_HIGH }, { SC_NEXT, 0xF4 }, { SC_NEXT, 0xF6 }, { SC_HIT, 0 },
	{ SC_MOVE_NOW, MOVE_TAG_IN }, { SC_MOVE, MOVE_B2_HIGH }, { SC_NEXT, 0xE7 }, { SC_NEXT, 0xEA },
	{ SC_HIT, 0 }, { SC_MOVE_NOW, MOVE_TAG_IN }, { SC_MOVE, 0xF3 }, { SC_NEXT, 0x11C },
	{ SC_NEXT, 0x123 }, { SC_END, 0 },
} ;
/* KASUMI: conte_57 */
static CMD_SCRIPT place76_a[] = {
	{ SC_MOVE, MOVE_BACK }, { SC_KEEP_MOVE, 0x126 }, { SC_MOVE, MOVE_HOLD_HIGH },
	{ SC_MOVE, MOVE_B2_MID }, { SC_NEXT, 0xF3 }, { SC_MOVE, MOVE_DASH_FRONT }, { SC_WAIT, 5 },
	{ SC_MOVE, 0xE4 }, { SC_NEXT, 0x116 }, { SC_MOVE, MOVE_JUMP_FRONT_B2 }, { SC_MOVE, 0x12B },
	{ SC_MOVE, MOVE_DASH_FRONT }, { SC_WAIT, 10 }, { SC_MOVE, MOVE_RUN }, { SC_MOVE, MOVE_FRONT },
	{ SC_KEEP, 10 }, { SC_MOVE, MOVE_B2_HIGH }, { SC_NEXT, 0xE7 }, { SC_NEXT, 0xF9 },
	{ SC_MOVE, 0x101 }, { SC_END, 0 },
} ;
/* HAYABUSA: conte_57 */
static CMD_SCRIPT place76_b[] = {
	{ SC_MOVE, MOVE_B2_HIGH }, { SC_NEXT, 0xF4 }, { SC_NEXT, 0x125 }, { SC_NEXT, 0x126 },
	{ SC_NEXT, 0x127 }, { SC_OPP_MOVE_CK, MOVE_B2_MID }, { SC_MOVE_BACK, MOVE_TURNED_B3_HIGH },
	{ SC_OPP_MOVE_CK, MOVE_JUMP_FRONT_B2 }, { SC_WAIT, 15 }, { SC_MOVE, MOVE_HOLD_MID },
	{ SC_UKEMI, 2 }, { SC_MOVE, MOVE_FREE_WAY + ROUND_DOWN }, { SC_WAIT, 20 },
	{ SC_MOVE, MOVE_ROUND_STOP + ROUND_DOWN }, { SC_OPP_MOVE_CK, MOVE_B2_HIGH }, { SC_MOVE, 0x12D },
	{ SC_OPP_MOVE_CK, 0x101 }, { SC_TIME, 10 }, { SC_MOVE_NOW, MOVE_HOLD_MID },
	{ SC_MOVE_CK, 0x190 }, { SC_NEXT, 0x192 }, { SC_NEXT, 0x162 }, { SC_END, 0 },
} ;
/* BASS: conte_57, 71 */
static CMD_SCRIPT place77_a[] = {
	{ SC_MOVE, 0x10E }, { SC_NEXT, 0x10F }, { SC_UKEMI, 2 }, { SC_MOVE, 0xE8 }, { SC_NEXT, 0x111 },
	{ SC_ACT_CK, ACT_DOWN }, { SC_GETUP, 0 }, { SC_MOVE, MOVE_BACK }, { SC_KEEP_MOVE, 0xFD },
	{ SC_MOVE, MOVE_HOLD_LOW }, { SC_MOVE_CK, MOVE_EDGE_FOLLOW }, { SC_WAIT, 6 },
	{ SC_MOVE, MOVE_DASH_FRONT }, { SC_WAIT, 10 }, { SC_MOVE, MOVE_RUN }, { SC_MOVE, MOVE_FRONT },
	{ SC_KEEP, 5 }, { SC_MOVE, 0xF2 }, { SC_MOVE, MOVE_JUMP_FRONT_B2 }, { SC_MOVE, 0xFF },
	{ SC_MOVE_BACK, MOVE_TURNED_BACK }, { SC_WAIT, 10 }, { SC_MOVE, MOVE_DASH_FRONT },
	{ SC_WAIT, 10 }, { SC_MOVE, MOVE_RUN }, { SC_MOVE, MOVE_FRONT }, { SC_KEEP, 30 },
	{ SC_ACT_CK, ACT_DOWN }, { SC_OPP_ACT_CK, ACT_STAND }, { SC_GETUP, 0 },
	{ SC_MOVE, MOVE_FREE_WAY + ROUND_DOWN }, { SC_WAIT, 60 }, { SC_END, 0 },
} ;
/* LEIFANG: conte_57, 71 */
static CMD_SCRIPT place77_b[] = {
	{ SC_OPP_END, 0x10E }, { SC_MOVE_NOW, MOVE_HOLD_MID }, { SC_MOVE, MOVE_FREE_WAY + ROUND_UP },
	{ SC_OPP_MOVE_CK, 0x111 }, { SC_WAIT, 20 }, { SC_MOVE, MOVE_ROUND_STOP + ROUND_DOWN },
	{ SC_MOVE, MOVE_HOLD_HIGH }, { SC_MOVE, MOVE_DASH_FRONT }, { SC_WAIT, 10 },
	{ SC_MOVE, MOVE_B2_MID }, { SC_NEXT, 0xFD }, { SC_NEXT, 0x104 }, { SC_ACT_CK, ACT_DOWN },
	{ SC_OPP_ACT_CK, ACT_STAND }, { SC_GETUP, 0 }, { SC_MOVE, MOVE_FREE_WAY + ROUND_UP },
	{ SC_ACT_CK, ACT_DOWN }, { SC_GETUP, 3 }, { SC_MOVE, 0x11E }, { SC_NEXT, 0x135 },
	{ SC_NEXT, 0x13D }, { SC_MOVE_CK, MOVE_EDGE_FOLLOW }, { SC_MOVE, MOVE_FREE_WAY + ROUND_UP },
	{ SC_WAIT, 60 }, { SC_END, 0 },
} ;
/* BASS: conte_57, 74 */
static CMD_SCRIPT place79_a[] = {
	{ SC_MOVE, 0x127 }, { SC_MOVE, MOVE_FREE_WAY + ROUND_FRONT_DOWN }, { SC_OPP_ACT_CK, ACT_STAND },
	{ SC_MOVE, 0xE2 }, { SC_ACT_CK, ACT_STAND }, { SC_MOVE, MOVE_GUARD }, { SC_ACT_CK, ACT_DOWN },
	{ SC_OPP_ACT_CK, ACT_STAND }, { SC_GETUP, 0 }, { SC_WAIT, 7 }, { SC_MOVE, MOVE_JUMP_FRONT_B2 },
	{ SC_MOVE, MOVE_JUMP_FRONT_B3 }, { SC_MOVE, 0xEB }, { SC_NEXT, 0xEC }, { SC_NEXT, 0xEE },
	{ SC_OPP_ACT_CK, ACT_ATT }, { SC_MOVE, MOVE_HOLD_MID }, { SC_OPP_ACT_CK, ACT_STAND },
	{ SC_MOVE, 0x101 }, { SC_UKEMI, 2 }, { SC_MOVE, MOVE_HOLD_HIGH }, { SC_END, 0 },
} ;
/* LEIFANG: conte_57, 74 */
static CMD_SCRIPT place79_b[] = {
	{ SC_MOVE, MOVE_HOLD_HIGH }, { SC_ACT_CK, ACT_DOWN }, { SC_OPP_ACT_CK, ACT_STAND },
	{ SC_GETUP, 2 }, { SC_MOVE, MOVE_HOLD_TOP }, { SC_OPP_ACT_CK, ACT_STAND }, { SC_MOVE, 0x129 },
	{ SC_ACT_CK, ACT_STAND }, { SC_MOVE, 0xF6 }, { SC_UKEMI, 4 }, { SC_ROLL, 0 }, { SC_MOVE, 0xFC },
	{ SC_ACT_CK, ACT_DOWN }, { SC_GETUP, 0 }, { SC_MOVE, MOVE_JUMP_BACK_B3 }, { SC_HIT, 0 },
	{ SC_TIME, 4 }, { SC_MOVE_NOW, MOVE_TAG_IN }, { SC_MOVE, MOVE_JUMP_B2 },
	{ SC_MOVE, MOVE_B2_MID }, { SC_NEXT, 0xFD }, { SC_NEXT, 0xFF }, { SC_NEXT, 0x100 },
	{ SC_HIT, 0 }, { SC_TIME, 1 }, { SC_MOVE_NOW, MOVE_TAG_IN }, { SC_MOVE, MOVE_JUMP_FRONT_B3 },
	{ SC_NEXT, 0xF7 }, { SC_MOVE, MOVE_DASH_FRONT }, { SC_MOVE, MOVE_FREE_WAY + ROUND_FRONT_DOWN },
	{ SC_OPP_ACT_CK, ACT_STAND }, { SC_MOVE, 0x125 }, { SC_ACT_CK, ACT_STAND },
	{ SC_OPP_ACT_CK, ACT_STAND }, { SC_END, 0 },
} ;
/* KASUMI: conte_57, 71 */
static CMD_SCRIPT place80_b[] = {
	{ SC_MOVE, MOVE_BACK }, { SC_KEEP_MOVE, 0x113 }, { SC_MOVE, MOVE_HOLD_LOW },
	{ SC_MOVE, MOVE_FREE_WAY + ROUND_UP }, { SC_WAIT, 30 }, { SC_MOVE, MOVE_DASH_FRONT },
	{ SC_WAIT, 10 }, { SC_MOVE, MOVE_JUMP_B3 }, { SC_MOVE, MOVE_B2_HIGH }, { SC_NEXT, 0xE7 },
	{ SC_UKEMI, 2 }, { SC_MOVE, MOVE_DASH_FRONT }, { SC_WAIT, 10 }, { SC_ACT_CK, ACT_DOWN },
	{ SC_OPP_ACT_CK, ACT_STAND }, { SC_GETUP, 0 }, { SC_MOVE, MOVE_JUMP_B2 }, { SC_NEXT, 0xE7 },
	{ SC_NEXT, 0x107 }, { SC_NEXT, 0xEC }, { SC_END, 0 },
} ;
/* AYANE: conte_57, 71 */
static CMD_SCRIPT place80_a[] = {
	{ SC_MOVE_BACK, MOVE_TURNED_B2_HIGH }, { SC_NEXT, 0x113 }, { SC_NEXT, 0x131 },
	{ SC_ACT_CK, ACT_DOWN }, { SC_GETUP, 0 }, { SC_OPP_END, 0x84 }, { SC_MOVE_NOW, MOVE_HOLD_HIGH },
	{ SC_MOVE, MOVE_DASH_FRONT }, { SC_WAIT, 10 }, { SC_MOVE, MOVE_RUN }, { SC_MOVE, MOVE_FRONT },
	{ SC_KEEP, 10 }, { SC_MOVE, 0x109 }, { SC_NEXT, 0x10A }, { SC_NEXT, 0x10B },
	{ SC_MOVE, MOVE_DASH_FRONT }, { SC_WAIT, 10 }, { SC_MOVE, 0xF6 }, { SC_NEXT, 0xF9 },
	{ SC_MOVE, 0x10E }, { SC_MOVE, MOVE_DASH_FRONT }, { SC_WAIT, 10 }, { SC_MOVE, MOVE_RUN },
	{ SC_MOVE, MOVE_FRONT }, { SC_KEEP, 20 }, { SC_MOVE_CK, MOVE_EDGE_FOLLOW },
	{ SC_MOVE, MOVE_FREE_WAY + ROUND_UP }, { SC_WAIT, 30 }, { SC_MOVE, MOVE_BACK },
	{ SC_KEEP_MOVE, 0x107 }, { SC_MOVE, MOVE_HOLD_MID2 }, { SC_WAIT, 5 }, { SC_MOVE, 0x110 },
	{ SC_END, 0 },
} ;
/* LEIFANG: conte_74 */
static CMD_SCRIPT place84_b[] = {
	{ SC_MOVE, 0x118 }, { SC_MOVE, MOVE_B2_HIGH }, { SC_NEXT, 0xFD }, { SC_NEXT, 0x113 },
	{ SC_ACT_CK, ACT_DOWN }, { SC_OPP_ACT_CK, ACT_STAND }, { SC_GETUP, 4 },
	{ SC_MOVE, MOVE_FREE_WAY + ROUND_UP }, { SC_WAIT, 10 }, { SC_OPP_MOVE_CK, 0xEB },
	{ SC_MOVE_NOW, MOVE_HOLD_MID }, { SC_END, 0 },
} ;
/* JANNLEE: conte_74 */
static CMD_SCRIPT place84_a[] = {
	{ SC_OPP_MOVE_CK, 0x113 }, { SC_MOVE_NOW, MOVE_HOLD_HIGH }, { SC_MOVE, 0xF6 },
	{ SC_MOVE_CK, MOVE_EDGE_FOLLOW }, { SC_MOVE, MOVE_FREE_WAY + ROUND_UP }, { SC_WAIT, 25 },
	{ SC_MOVE, MOVE_DASH_FRONT }, { SC_WAIT, 12 }, { SC_MOVE, MOVE_JUMP_BACK_B3 },
	{ SC_MOVE, MOVE_B2_HIGH }, { SC_NEXT, 0xE9 }, { SC_NEXT, 0xEA }, { SC_NEXT, 0xEB },
	{ SC_END, 0 },
} ;
/* AYANE: conte_74 */
static CMD_SCRIPT place85_b[] = {
	{ SC_MOVE, MOVE_ROUND + ROUND_UP }, { SC_WAIT, 7 }, { SC_MOVE, 0x145 },
	{ SC_MOVE, MOVE_FREE_WAY + ROUND_UP }, { SC_OPP_ACT_CK, ACT_STAND }, { SC_MOVE, 0xE3 },
	{ SC_MOVE, MOVE_B2_MID }, { SC_MOVE, 0x100 }, { SC_MOVE, MOVE_JUMP_FRONT_B2 }, { SC_HIT, 0 },
	{ SC_TIME, 4 }, { SC_MOVE_NOW, MOVE_TAG_IN }, { SC_MOVE, 0x109 }, { SC_NEXT, 0x10A },
	{ SC_NEXT, 0x10C }, { SC_HIT, 0 }, { SC_TIME, 4 }, { SC_MOVE_NOW, MOVE_TAG_IN }, { SC_WAIT, 4 },
	{ SC_MOVE, 0x108 }, { SC_NEXT, 0x10B }, { SC_NEXT, 0x10D }, { SC_MOVE, MOVE_TAG_IN },
	{ SC_MOVE, 0xDC }, { SC_ACT_CK, ACT_STUN }, { SC_TIME, 8 }, { SC_MOVE_NOW, MOVE_HOLD_MID },
	{ SC_END, 0 },
} ;
/* GENFU: conte_74 */
static CMD_SCRIPT place85_a[] = {
	{ SC_MOVE, MOVE_ROUND + ROUND_UP }, { SC_WAIT, 7 }, { SC_ACT_CK, ACT_DOWN }, { SC_GETUP, 0 },
	{ SC_MOVE, MOVE_HOLD_TOP }, { SC_MOVE, MOVE_DASH_FRONT }, { SC_WAIT, 3 }, { SC_MOVE, 0x108 },
	{ SC_MOVE_CK, MOVE_STAND }, { SC_WAIT, 1 }, { SC_MOVE, 0xF3 }, { SC_MOVE, 0x108 },
	{ SC_MOVE, MOVE_TAG_IN }, { SC_MOVE, MOVE_DASH_FRONT }, { SC_WAIT, 5 }, { SC_MOVE, MOVE_STAND },
	{ SC_WAIT, 6 }, { SC_MOVE, 0x12A }, { SC_NEXT, 0x105 }, { SC_NEXT, 0x106 },
	{ SC_MOVE, MOVE_FREE_WAY + ROUND_DOWN }, { SC_END, 0 },
} ;

/* x, z, the line's angle, the distance, and for each player the foot, unk_01, angle and script */
CMD_PLACE cmd_place_tbl[] = {
	/* 0 */
	{ 0.0, 0.0, 0, 2.0, { { 0, 0, 0, place_stand }, { 0, 0, 0, place_stand } } },
	{ 0.0, -30.0, 0, 2.0, { { 0, 0, 0, place01_a }, { 0, 0, 0, place01_b } } },
	{ -2.0, 0.0, DEG( 90 ), 4.0, { { 0, 0, DEG( 240 ), place02_a }, { 0, 0, 0, place02_b } } },
	{ -2.7, -5.5, DEG( 310 ), 2.0, { { 0, 0, 0, place03_a }, { 0, 0, 0, place03_b } } },
	{ 6.0, 2.5, DEG( 50 ), 2.0, { { 0, 0, 0, place04_a }, { 0, 0, 0, place04_b } } },
	{ -4.0, 1.0, DEG( -110 ), 2.5, { { 0, 0, 0, place05_a }, { 0, 0, 0, place05_b } } },
	{ 2.0, -3.0, DEG( 330 ), 1.5, { { 0, 0, 0, place06_a }, { 0, 0, 0, place06_b } } },
	{ 0.0, 1.0, DEG( 90 ), 1.0, { { 0, 0, 0, place07_a }, { 0, 0, 0, place07_b } } },
	{ 0.0, 15.5, DEG( 90 ), -2.0, { { 0, 0, 0, place08_a }, { 0, 0, 0, place08_b } } },
	{ 0.1, 2.0, DEG( 270 ), 4.0, { { 1, 0, 0, place09_a }, { 0, 0, 0, place_stand } } },
	/* 10 */
	{ 14.644, 1.014, DEG( 177 ), 1.22, { { 0, 0, 0, place10_a }, { 0, 0, 0, place10_b } } },
	{ 0.0, 0.0, 0, 0.0, { { 0, 0, 0, place11_a }, { 0, 0, 0, place11_b } } },
	{ 0.0, 0.0, 0, 0.0, { { 0, 0, 0, place12_a }, { 0, 0, 0, place12_b } } },
	{ 0.0, 0.0, 0, 0.0, { { 0, 0, 0, place13_a }, { 0, 0, 0, place13_b } } },
	{ 0.1, 2.0, DEG( 270 ), 4.0, { { 1, 0, 0, place14_a }, { 0, 0, 0, place_stand } } },
	{ 0.25, 2.2, DEG( 270 ), 4.0, { { 1, 0, 0, place15_a }, { 0, 0, 0, place_stand } } },
	{ 0.0, 0.0, DEG( 270 ), 10.0, { { 0, 0, 0, place16_a }, { 0, 0, 0, place16_b } } },
	{ 0.0, 0.0, DEG( 90 ), 1.0, { { 0, 0, 0, place17_a }, { 0, 0, 0, place17_b } } },
	{ 0.7, 0.7, DEG( 280 ), 3.2, { { 0, 0, DEG( 170 ), place18_a }, { 0, 0, DEG( 80 ), place18_b } } },
	{ 0.0, 0.0, DEG( 270 ), 1.0, { { 0, 0, 0, place19_a }, { 0, 0, 0, place19_b } } },
	/* 20 */
	{ 12.5, -0.5, 0, 1.0, { { 0, 0, 0, place20_a }, { 0, 0, 0, place20_b } } },
	{ 0.1, 2.0, DEG( 270 ), 4.0, { { 1, 0, 0, place21_a }, { 0, 0, 0, place_stand } } },
	{ 0.0, 0.0, 0, 2.0, { { 0, 0, DEG( 30 ), place22_a }, { 0, 0, 0, place22_b } } },
	{ 0.0, 0.0, 0, 2.0, { { 0, 0, DEG( -30 ), place23_a }, { 0, 0, 0, place_stand } } },
	{ -1.0, 1.0, DEG( -100 ), 2.0, { { 0, 0, DEG( 10 ), place24_a }, { 0, 0, 0, place_stand } } },
	{ -0.6, 2.0, 0, 6.0, { { 0, 0, 0, place25_a }, { 0, 0, DEG( -35 ), place25_b } } },
	{ 0.0, 0.0, DEG( 180 ), 2.0, { { 0, 0, 0, place_stand }, { 0, 0, 0, place26_b } } },
	{ 0.0, 0.0, 0, 2.0, { { 0, 0, DEG( -15 ), place27_a }, { 0, 0, DEG( -30 ), place27_b } } },
	{ -1.5, 1.0, 0, 2.0, { { 0, 0, DEG( -10 ), place28_a }, { 0, 0, 0, place28_b } } },
	{ 0.0, -4.5, DEG( 90 ), -0.48, { { 0, 0, DEG( 10 ), place29_a }, { 0, 0, DEG( 180 ), place29_b } } },
	/* 30 */
	{ 0.0, 0.0, 0, 2.0, { { 1, 0, 0, place30_a }, { 0, 0, 0, place_stand } } },
	{ 0.0, -0.3, 0, 2.0, { { 0, 0, 0, place31_a }, { 0, 0, DEG( 100 ), place31_b } } },
	{ 0.0, 0.0, 0, 1.5, { { 0, 0, 0, place32_a }, { 0, 0, DEG( 120 ), place32_b } } },
	{ 0.0, 0.0, DEG( 30 ), 3.0, { { 0, 0, DEG( -90 ), place33_a }, { 0, 0, DEG( 45 ), place33_b } } },
	{ -2.5, 0.5, DEG( 90 ), -0.6, { { 0, 0, 0, place34_a }, { 0, 0, DEG( 180 ), place34_b } } },
	{ -0.93, -5.33, DEG( -97 ), 2.0, { { 0, 0, 0, place35_a }, { 0, 0, 0, place_stand } } },
	{ 0.0, 0.0, 0, 2.0, { { 0, 0, 0, place36_a }, { 0, 0, 0, place_stand } } },
	{ 0.0, -4.5, DEG( 90 ), -0.46, { { 0, 0, DEG( -5 ), place37_a }, { 0, 0, DEG( 185 ), place37_b } } },
	{ -2.5, 0.5, DEG( 90 ), -0.57, { { 0, 0, 0, place38_a }, { 0, 0, DEG( 180 ), place38_b } } },
	{ 1.0, 0.0, 0, 2.0, { { 0, 0, DEG( -90 ), place39_a }, { 0, 0, DEG( 180 ), place_stand } } },
	/* 40 */
	{ 3.0, 2.0, DEG( -45 ), 10.0, { { 0, 0, 0, place40_a }, { 0, 0, 0, place40_b } } },
	{ 0.0, 0.0, 0, 2.0, { { 0, 0, 0, place41_a }, { 0, 0, 0, place41_b } } },
	{ 0.0, 0.0, 0, 2.0, { { 0, 0, DEG( -15 ), place42_a }, { 0, 0, 0, place42_b } } },
	{ 0.0, 0.0, 0, 4.0, { { 0, 0, 0, place43_a }, { 0, 0, 0, place43_b } } },
	{ 0.0, 0.0, DEG( 90 ), 2.0, { { 0, 0, 0, place44_a }, { 0, 0, 0, place44_b } } },
	{ 0.0, 0.0, DEG( 360 ), 2.0, { { 0, 0, 0, place45_a }, { 0, 0, 0, place_stand } } },
	{ 0.0, 0.0, 0, 2.0, { { 0, 0, 0, place46_a }, { 0, 0, 0, place_stand } } },
	{ -1.62, 0.8, DEG( -90 ), 3.0, { { 0, 0, DEG( 45 ), place47_a }, { 0, 0, DEG( -150 ), place47_b } } },
	{ -1.0, -5.7, DEG( -90 ), 2.0, { { 0, 0, 0, place48_a }, { 0, 0, 0, place_stand } } },
	{ 0.0, 0.0, 0, 2.0, { { 0, 0, 0, place49_a }, { 0, 0, 0, place49_b } } },
	/* 50 */
	{ 0.0, 0.0, DEG( -90 ), 8.0, { { 0, 0, 0, place50_a }, { 0, 0, 0, place50_b } } },
	{ 0.0, 0.0, 0, 3.0, { { 0, 0, 0, place51_a }, { 0, 0, 0, place51_b } } },
	{ 5.1, -4.9, DEG( -90 ), 2.9, { { 0, 0, DEG( -4 ), place52_a }, { 0, 0, 0, place52_b } } },
	{ 0.0, 0.0, 0, 2.0, { { 0, 0, 0, place53_a }, { 0, 0, DEG( 180 ), place53_b } } },
	{ 8.65, -3.5, 0, 2.22, { { 0, 0, DEG( -38 ), place54_a }, { 0, 0, 0, place_stand } } },
	{ 0.0, 0.0, 0, 2.0, { { 0, 0, 0, place55_a }, { 0, 0, 0, place_stand } } },
	{ 0.7, 0.7, DEG( 280 ), 3.2, { { 0, 0, DEG( 170 ), place56_a }, { 0, 0, DEG( 80 ), place56_b } } },
	{ 0.0, 8.0, DEG( -90 ), 2.0, { { 0, 0, 0, place57_a }, { 0, 0, 0, place_stand } } },
	{ 0.0, 0.0, 0, 2.0, { { 0, 0, 0, place58_a }, { 0, 0, 0, place_stand } } },
	{ 0.0, -3.0, 0, 1.5, { { 0, 0, 0, place59_a }, { 0, 0, 0, place59_b } } },
	/* 60 */
	{ -0.5, -2.7, DEG( -60 ), 1.5, { { 0, 0, 0, place60_a }, { 0, 0, 0, place60_b } } },
	{ 8.5, 0.0, 0, 1.8, { { 0, 0, 0, place61_a }, { 0, 0, 0, place61_b } } },
	{ 0.0, 0.0, 0, 3.0, { { 0, 0, 0, place51_a }, { 0, 0, 0, place62_b } } },
	{ 0.0, 0.14999998, DEG( -90 ), 2.0, { { 0, 0, 0, place63_a }, { 0, 0, 0, place63_b } } },
	{ 0.0, 0.0, 0, 3.0, { { 0, 0, 0, place64_a }, { 0, 0, 0, place64_b } } },
	{ 0.0, 0.0, 0, 3.0, { { 0, 0, 0, place65_a }, { 0, 0, 0, place65_b } } },
	{ 0.0, 0.0, 0, 2.0, { { 0, 0, DEG( -48 ), place66_a }, { 0, 0, 0, place66_b } } },
	{ 4.3, -2.2, 0, 2.0, { { 0, 0, DEG( -60 ), place67_a }, { 1, 0, 0, place67_b } } },
	{ -11.0, 0.65, 0, 2.0, { { 0, 0, DEG( 10 ), place68_a }, { 0, 0, 0, place68_b } } },
	{ 1.0, -0.5, DEG( -90 ), 2.0, { { 0, 0, DEG( 5 ), place69_a }, { 0, 0, 0, place_stand } } },
	/* 70 */
	{ 6.853, -2.645, DEG( -110 ), 2.0, { { 0, 0, 0, place70_a }, { 0, 0, 0, place_stand } } },
	{ -2.0, -2.0, DEG( -90 ), 2.0, { { 0, 0, 0, place71_a }, { 0, 0, 0, place_stand } } },
	{ -1.7, -1.0, 0, 2.0, { { 0, 0, DEG( -60 ), place72_a }, { 1, 0, 0, place72_b } } },
	{ 1.5, 9.0, DEG( 10 ), 1.5, { { 0, 0, 0, place73_a }, { 1, 0, 0, place73_b } } },
	{ 0.0, 0.0, 0, 2.0, { { 0, 0, 0, place74_a }, { 0, 0, 0, place74_b } } },
	{ 0.0, 1.5, 0, 2.0, { { 0, 0, 0, place75_a }, { 0, 0, 0, place75_b } } },
	{ -20.190001, 3.58, 45510, 1.5, { { 0, 0, 0, place76_a }, { 0, 0, 0, place76_b } } },
	{ 1.31, -3.76, DEG( -138 ), 1.43, { { 0, 0, 0, place77_a }, { 0, 0, 0, place77_b } } },
	{ 1.31, -3.76, DEG( -138 ), 1.43, { { 0, 0, 0, place_stand }, { 0, 0, 0, place_stand } } },
	{ 0.0, 0.0, 0, 2.0, { { 0, 0, 0, place79_a }, { 0, 0, 0, place79_b } } },
	/* 80 */
	{ 2.5, 8.5, DEG( 135 ), 1.5, { { 0, 0, DEG( 180 ), place80_a }, { 0, 0, 0, place80_b } } },
	{ 2.956, 4.067, DEG( 180 ), 2.0, { { 1, 0, DEG( -195 ), place81_a }, { 0, 0, 0, place_stand } } },
	{ 0.0, 0.0, DEG( 270 ), 10.0, { { 0, 0, 0, place82_a }, { 0, 0, 0, place82_b } } },
	{ -0.6, 2.0, 0, 6.0, { { 0, 0, 0, place_stand }, { 0, 0, DEG( 145 ), place83_b } } },
	{ 2.0, -2.0, DEG( 45 ), 1.5, { { 0, 0, 0, place84_a }, { 0, 0, 0, place84_b } } },
	{ 0.0, 0.0, 0, 1.0, { { 0, 0, 0, place85_a }, { 0, 0, 0, place85_b } } },
} ;
