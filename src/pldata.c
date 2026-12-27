/* The tables plpos.c and plfly.c work by: the steps round the other, how a hit throws a player up or pushes
   it back, the jumps, and how big and heavy the characters are. */

#include "types.h"
#include "chr_id.h"
#include "player.h"
#include "pldata.h"
#include "angle.h"

/* the steps of going round the other, from the line to it: with the other near, and far */
ROUND_ROW round_fast[2] = {
	{ { 0, 0.04F }, { DEG( 60 ), 0.035F }, { DEG( 85 ), 0.05F }, { DEG( 120 ), 0.025F }, { DEG( 180 ), 0.025F } },
	{ { 0, 0.04F }, { DEG( 60 ), 0.07F }, { DEG( 80 ), 0.08F }, { DEG( 120 ), 0.025F }, { DEG( 180 ), 0.025F } },
} ;

ROUND_ROW round_normal[2] = {
	{ { 0, 0.038F }, { DEG( 60 ), 0.0325F }, { DEG( 85 ), 0.046F }, { DEG( 120 ), 0.023F }, { DEG( 180 ), 0.023F } },
	{ { 0, 0.038F }, { DEG( 60 ), 0.065F }, { DEG( 80 ), 0.075F }, { DEG( 120 ), 0.023F }, { DEG( 180 ), 0.023F } },
} ;

ROUND_ROW round_slow[2] = {
	{ { 0, 0.025F }, { DEG( 60 ), 0.0225F }, { DEG( 85 ), 0.03F }, { DEG( 120 ), 0.018F }, { DEG( 180 ), 0.018F } },
	{ { 0, 0.025F }, { DEG( 60 ), 0.04F }, { DEG( 80 ), 0.055F }, { DEG( 120 ), 0.018F }, { DEG( 180 ), 0.018F } },
} ;

ROUND_ROW *round_tbl[CHR_MAX] = {
	round_normal,	/* ZACK */
	round_normal,	/* TINA */
	round_normal,	/* JANNLEE */
	round_normal,	/* EIN */
	round_fast,		/* HAYABUSA */
	round_fast,		/* KASUMI */
	round_normal,	/* GENFU */
	round_normal,	/* HELENA */
	round_normal,	/* LEON */
	round_normal,	/* BASS */
	round_normal,	/* MAM */
	round_slow,		/* RAIDOU */
	round_normal,	/* LEIFANG */
	round_fast,		/* AYANE */
	round_normal,	/* WAKABASS */
	round_fast,		/* INDIA */
	round_fast,		/* ROLAND */
	round_normal,	/* BANKOTSUBOU */
	round_slow,		/* COTINA */
	round_slow,		/* BERSERK */
	round_normal,	/* RIVAL */
	round_normal,	/* GENRA */
	round_slow,		/* BOSS */
} ;

/* the round places one lands in from two stages' edges */
VECTOR drop_center = { -7.0F, 0.0F, 2.0F } ;
Float drop_center_r = 8.0F ;
VECTOR drop_center2 = { -3.0F, 0.0F, 2.0F } ;
Float drop_center2_r = 4.0F ;

Float apart_spd[PL_MAX] = { 0.0F, 0.0F } ;
Float body_rate_old = BODY_RATE ;
Float unk_0C16DED4 = BODY_RATE ;		/* read by nothing */
Float apart_add = 0.0003F ;

/* how a hit throws a player up; the number at the end is of the line's first */
FLY_DATA fly_data[FLY_DATA_MAX] = {
	{ DEG( 50 ), 0.06F, 0 }, { DEG( 10 ), 0.1F, 0 }, { DEG( 20 ), 0.1F, 0 }, { DEG( 64 ), 0.05F, 0 }, { DEG( 67 ), 0.05F, 0 },	/* 0 */
	{ DEG( 70 ), 0.05F, 0 }, { DEG( 64 ), 0.06F, 0 }, { DEG( 67 ), 0.06F, 0 }, { DEG( 70 ), 0.06F, 0 }, { DEG( 64 ), 0.075F, 0 },
	{ DEG( 67 ), 0.07F, 0 }, { DEG( 70 ), 0.07F, 0 }, { DEG( 25 ), 0.1F, 0 }, { DEG( 80 ), 0.085F, 0 }, { DEG( 30 ), 0.05F, 0 },	/* 10 */
	{ DEG( 90 ), 0.002F, 0 }, { DEG( 25 ), 0.03F, 0 }, { DEG( 15 ), 0.1F, 0 }, { DEG( 90 ), 0.08F, 0 }, { DEG( 90 ), 0.2F, 0 },
	{ DEG( 10 ), 0.06F, 0 }, { DEG( 15 ), 0.1F, 0 }, { DEG( -70 ), 0.2F, 0 }, { DEG( 10 ), 0.06F, 0 }, { DEG( 20 ), 0.1F, 0 },	/* 20 */
	{ -800, 0.24F, 1 }, { DEG( 20 ), 0.02F, 0 }, { DEG( 15 ), 0.02F, 0 }, { DEG( 10 ), 0.06F, 0 }, { DEG( 75 ), 0.065F, 0 },
	{ DEG( 64 ), 0.065F, 0 }, { DEG( 70 ), 0.073F, 0 }, { DEG( 20 ), 0.02F, 0 }, { DEG( 34 ), 0.065F, 0 }, { DEG( 50 ), 0.06F, 0 },	/* 30 */
	{ DEG( 70 ), 0.06F, 0 }, { DEG( 64 ), 0.059F, 0 }, { DEG( 20 ), 0.02F, 0 }, { DEG( 64 ), 0.055F, 0 }, { DEG( 40 ), 0.06F, 0 },
	{ DEG( 60 ), 0.06F, 0 }, { DEG( 33 ), 0.067F, 0 }, { DEG( 50 ), 0.067F, 0 }, { DEG( 63 ), 0.068F, 0 }, { DEG( 20 ), 0.02F, 0 },	/* 40 */
	{ DEG( 61 ), 0.057F, 0 }, { DEG( 43 ), 0.1F, 0 }, { DEG( 30 ), 0.02F, 0 }, { DEG( 30 ), 0.02F, 0 }, { DEG( 40 ), 0.02F, 0 },
	{ DEG( 15 ), 0.08F, 0 }, { DEG( 50 ), 0.03F, 0 }, { DEG( 50 ), 0.07F, 0 }, { DEG( 75 ), 0.1F, 0 }, { DEG( 55 ), 0.02F, 0 },	/* 50 */
	{ DEG( 30 ), 0.035F, 0 }, { DEG( 25 ), 0.02F, 0 }, { DEG( 57 ), 0.075F, 0 }, { DEG( 59 ), 0.087F, 0 }, { DEG( 5 ), 0.2F, 0 },
	{ DEG( 65 ), 0.09F, 0 }, { DEG( 120 ), 0.1F, 0 }, { DEG( 70 ), 0.1F, 0 }, { DEG( -160 ), 0.35F, 0 }, { DEG( -20 ), 0.15F, 0 },	/* 60 */
	{ DEG( -5 ), 0.15F, 0 }, { 0, 0.15F, 4 }, { 0, 0.3F, 3 }, { 0, 0.3F, 3 }, { DEG( 35 ), 0.1F, 4 },
	{ DEG( 55 ), 0.1F, 4 }, { DEG( -8 ), 0.24F, 1 }, { DEG( 30 ), 0.1F, 4 }, { DEG( 10 ), 0.15F, 0 }, { DEG( 56 ), 0.07F, 0 },	/* 70 */
	{ DEG( 61 ), 0.06F, 0 }, { DEG( 62 ), 0.052F, 0 }, { DEG( 80 ), 0.06F, 0 }, { DEG( 63 ), 0.06F, 0 }, { DEG( 40 ), 0.06F, 0 },
	{ DEG( 40 ), 0.04F, 0 }, { DEG( 20 ), 0.09F, 0 }, { DEG( 41 ), 0.045F, 0 }, { DEG( 40 ), 0.08F, 0 }, { DEG( 65 ), 0.076F, 0 },	/* 80 */
	{ DEG( 68 ), 0.055F, 0 }, { DEG( 61 ), 0.063F, 0 }, { DEG( 49 ), 0.08F, 0 }, { DEG( 45 ), 0.067F, 0 }, { DEG( 71 ), 0.08F, 0 },
	{ DEG( 61 ), 0.07F, 0 }, { DEG( 59 ), 0.068F, 0 }, { DEG( 41 ), 0.05F, 0 }, { DEG( 56 ), 0.049F, 0 }, { DEG( 69 ), 0.08F, 0 },	/* 90 */
	{ DEG( 69 ), 0.087F, 0 }, { DEG( 55 ), 0.043F, 0 }, { DEG( 55 ), 0.065F, 0 }, { DEG( 55 ), 0.055F, 0 }, { DEG( 45 ), 0.06F, 0 },
	{ DEG( 63 ), 0.073F, 0 }, { DEG( 55 ), 0.068F, 0 }, { DEG( 83 ), 0.066F, 0 }, { DEG( 34 ), 0.054F, 0 }, { DEG( 64 ), 0.057F, 0 },	/* 100 */
	{ DEG( 69 ), 0.05F, 0 }, { DEG( 69 ), 0.054F, 0 }, { DEG( 46 ), 0.054F, 0 }, { DEG( 49 ), 0.084F, 0 }, { DEG( 30 ), 0.07F, 0 },
	{ DEG( 51 ), 0.05F, 0 }, { DEG( 35 ), 0.05F, 0 }, { DEG( 46 ), 0.054F, 0 }, { DEG( 60 ), 0.067F, 0 }, { DEG( 70 ), 0.05F, 0 },	/* 110 */
	{ DEG( 60 ), 0.045F, 0 }, { DEG( 51 ), 0.054F, 0 }, { DEG( 64 ), 0.071F, 0 }, { DEG( 20 ), 0.08F, 0 }, { DEG( 60 ), 0.05F, 0 },
	{ DEG( 49 ), 0.08F, 0 }, { DEG( 40 ), 0.05F, 0 }, { DEG( 59 ), 0.07F, 0 }, { DEG( 49 ), 0.1F, 0 }, { DEG( 53 ), 0.055F, 0 },	/* 120 */
	{ DEG( 63 ), 0.06F, 0 }, { DEG( 55 ), 0.085F, 0 }, { DEG( 63 ), 0.055F, 0 }, { DEG( 20 ), 0.075F, 0 }, { DEG( 30 ), 0.07F, 0 },
	{ DEG( 47 ), 0.06F, 0 }, { DEG( 33 ), 0.058F, 0 }, { DEG( 58 ), 0.04F, 0 }, { DEG( 20 ), 0.035F, 0 }, { DEG( 55 ), 0.05F, 0 },	/* 130 */
	{ DEG( 15 ), 0.1F, 0 }, { DEG( -44 ), 0.15F, 0 },
} ;

FLY_FALL fly_fall[] = {
	{ 0.0035F, 0.0035F, 0.97F, 0.0F },
	{ 0.0F, 0.0F, 0.97F, 0.0F },
	{ 0.0005F, 0.01F, 1.01F, 0.05F },		/* no row of fly_data has it */
	{ 0.0F, 0.0F, 1.0F, 0.0F },
	{ 0.006F, 0.006F, 1.0F, 0.0F },
} ;

/* by hit_kind: a counter throws it higher and faster, one already in the air goes lower */
KNOCK knock_att[HIT_KIND_MAX] = {
	{ 0, 1.0F }, { DEG( 1 ), 1.1F }, { DEG( 2 ), 1.1F }, { DEG( 5 ), 1.15F },
	{ DEG( 5 ), 1.15F }, { DEG( 5 ), 1.15F }, { DEG( 5 ), 1.15F }, { DEG( 5 ), 1.15F },
	{ DEG( 7 ), 1.2F }, { DEG( 7 ), 1.2F }, { DEG( -10 ), 1.0F }, { DEG( -10 ), 1.0F },
} ;

/* only one already in the air goes lower */
KNOCK knock_att2[HIT_KIND_MAX] = {
	{ 0, 1.0F }, { 0, 1.0F }, { 0, 1.0F }, { 0, 1.0F },
	{ 0, 1.0F }, { 0, 1.0F }, { 0, 1.0F }, { 0, 1.0F },
	{ 0, 1.0F }, { 0, 1.0F }, { DEG( -10 ), 1.0F }, { DEG( -10 ), 1.0F },
} ;

/* nothing changed */
KNOCK knock_same[HIT_KIND_MAX] = {
	{ 0, 1.0F }, { 0, 1.0F }, { 0, 1.0F }, { 0, 1.0F },
	{ 0, 1.0F }, { 0, 1.0F }, { 0, 1.0F }, { 0, 1.0F },
	{ 0, 1.0F }, { 0, 1.0F }, { 0, 1.0F }, { 0, 1.0F },
} ;

KNOCK *knock_tbl[] = { knock_att, knock_att2, knock_same } ;

/* by the kind of jump: to the front, up and back */
JUMP_DATA jump_data[3][3] = {
	{ { 45, 4.0F }, { 45, 0.0F }, { 45, -3.0F } },
	{ { 35, 3.0F }, { 40, 0.0F }, { 35, -1.5F } },
	{ { 28, 1.35F }, { 28, 0.0F }, { 28, -1.3F } },
} ;

/* the first is not used */
JUMP_FALL jump_fall[] = {
	{ 0.0035F, 0.97F, 0.97F },
	{ 0.006F, 1.0F, 1.0F },
} ;

/* a hit throws the lighter ones faster */
Float chr_light[CHR_MAX] = {
	1.0F,			/* ZACK */
	1.0F,			/* TINA */
	1.0F,			/* JANNLEE */
	1.0F,			/* EIN */
	1.0F,			/* HAYABUSA */
	1.02F,			/* KASUMI */
	1.0F,			/* GENFU */
	1.0F,			/* HELENA */
	0.915F,			/* LEON */
	0.915F,			/* BASS */
	1.0F,			/* MAM */
	0.95F,			/* RAIDOU */
	1.02F,			/* LEIFANG */
	1.02F,			/* AYANE */
	1.0F,			/* WAKABASS */
	1.02F,			/* INDIA */
	1.0F,			/* ROLAND */
	0.9F,			/* BANKOTSUBOU */
	1.0F,			/* COTINA */
	1.0F,			/* BERSERK */
	1.0F,			/* RIVAL */
	1.0F,			/* GENRA */
	0.93F,			/* BOSS */
} ;

Float fly_height[CHR_MAX] = {
	1.002F,			/* ZACK */
	1.002F,			/* TINA */
	1.002F,			/* JANNLEE */
	1.002F,			/* EIN */
	1.002F,			/* HAYABUSA */
	0.988F,			/* KASUMI */
	0.962F,			/* GENFU */
	0.988F,			/* HELENA */
	1.089F,			/* LEON */
	1.089F,			/* BASS */
	1.0F,			/* MAM */
	1.034F,			/* RAIDOU */
	0.962F,			/* LEIFANG */
	0.988F,			/* AYANE */
	1.0F,			/* WAKABASS */
	1.0F,			/* INDIA */
	1.0F,			/* ROLAND */
	1.089F,			/* BANKOTSUBOU */
	1.0F,			/* COTINA */
	1.0F,			/* BERSERK */
	1.0F,			/* RIVAL */
	1.0F,			/* GENRA */
	1.0F,			/* BOSS */
} ;

Uint8 chr_build[CHR_MAX] = {
	1,				/* ZACK */
	1,				/* TINA */
	1,				/* JANNLEE */
	1,				/* EIN */
	1,				/* HAYABUSA */
	0,				/* KASUMI */
	1,				/* GENFU */
	1,				/* HELENA */
	2,				/* LEON */
	2,				/* BASS */
	1,				/* MAM */
	2,				/* RAIDOU */
	0,				/* LEIFANG */
	0,				/* AYANE */
	1,				/* WAKABASS */
	1,				/* INDIA */
	1,				/* ROLAND */
	2,				/* BANKOTSUBOU */
	1,				/* COTINA */
	1,				/* BERSERK */
	1,				/* RIVAL */
	1,				/* GENRA */
	1,				/* BOSS */
} ;

/* the row is the one that pushes */
Float build_push[BUILD_MAX][BUILD_MAX] = {
	{ 0.26F, 0.24F, 0.22F },
	{ 0.28F, 0.26F, 0.24F },
	{ 0.3F, 0.28F, 0.26F },
} ;

/* attacks from the front in the first six rows, from a side in the rest: three heights each, and for each the two
   sorts of holds that catch it */
PUSH_REC push_data[PUSH_ATT_MAX][PUSH_ROW] = {
	{
		{ 0.12F, 0.028F, 1.8F, 0 },
		{ 0.13F, 0.028F, 1.8F, 0 },
		{ 0.14F, 0.028F, 1.8F, 0 },
		{ 0.12F, 0.032F, 1.8F, 0 },
		{ 0 },
		{ 0 },
		{ 0 },
	},
	{
		{ 0.12F, 0.028F, 2.0F, 0 },
		{ 0.13F, 0.028F, 2.0F, 0 },
		{ 0.14F, 0.028F, 2.0F, 0 },
		{ 0.12F, 0.032F, 2.0F, 0 },
		{ 0 },
		{ 0 },
		{ 0 },
	},
	{
		{ 0.13F, 0.028F, 1.7F, 0 },
		{ 0.14F, 0.028F, 1.7F, 0 },
		{ 0.15F, 0.028F, 1.7F, 0 },
		{ 0.13F, 0.032F, 1.7F, 0 },
		{ 0 },
		{ 0 },
		{ 0 },
	},
	{
		{ 0.13F, 0.028F, 2.2F, 0 },
		{ 0.14F, 0.028F, 2.2F, 0 },
		{ 0.15F, 0.028F, 2.2F, 0 },
		{ 0.13F, 0.032F, 2.2F, 0 },
		{ 0 },
		{ 0 },
		{ 0 },
	},
	{
		{ 0.11F, 0.03F, 1.8F, 0 },
		{ 0.12F, 0.03F, 1.8F, 0 },
		{ 0.13F, 0.03F, 1.8F, 0 },
		{ 0.11F, 0.034F, 1.8F, 0 },
		{ 0 },
		{ 0 },
		{ 0 },
	},
	{
		{ 0.11F, 0.03F, 2.0F, 0 },
		{ 0.12F, 0.03F, 2.0F, 0 },
		{ 0.13F, 0.03F, 2.0F, 0 },
		{ 0.11F, 0.034F, 2.0F, 0 },
		{ 0 },
		{ 0 },
		{ 0 },
	},
	{
		{ 0.12F, 0.032F, 1.8F, 0 },
		{ 0.13F, 0.032F, 1.8F, 0 },
		{ 0.14F, 0.032F, 1.8F, 0 },
		{ 0.12F, 0.036F, 1.8F, 0 },
		{ 0.12F, 0.032F, 1.8F, DEG( 30 ) },
		{ 0.13F, 0.032F, 1.8F, DEG( 60 ) },
		{ 0.15F, 0.032F, 1.8F, DEG( 60 ) },
	},
	{
		{ 0.12F, 0.032F, 2.0F, 0 },
		{ 0.13F, 0.032F, 2.0F, 0 },
		{ 0.14F, 0.032F, 2.0F, 0 },
		{ 0.12F, 0.036F, 2.0F, 0 },
		{ 0.12F, 0.032F, 2.0F, DEG( 30 ) },
		{ 0.13F, 0.032F, 2.0F, DEG( 60 ) },
		{ 0.15F, 0.032F, 2.0F, DEG( 60 ) },
	},
	{
		{ 0.13F, 0.032F, 1.7F, 0 },
		{ 0.14F, 0.032F, 1.7F, 0 },
		{ 0.15F, 0.032F, 1.7F, 0 },
		{ 0.13F, 0.036F, 1.7F, 0 },
		{ 0.13F, 0.032F, 1.7F, DEG( 30 ) },
		{ 0.14F, 0.032F, 1.7F, DEG( 60 ) },
		{ 0.15F, 0.032F, 1.7F, DEG( 60 ) },
	},
	{
		{ 0.13F, 0.032F, 2.2F, 0 },
		{ 0.14F, 0.032F, 2.2F, 0 },
		{ 0.15F, 0.032F, 2.2F, 0 },
		{ 0.13F, 0.036F, 2.2F, 0 },
		{ 0.13F, 0.032F, 2.2F, DEG( 30 ) },
		{ 0.14F, 0.032F, 2.2F, DEG( 60 ) },
		{ 0.18F, 0.032F, 2.2F, DEG( 60 ) },
	},
	{
		{ 0.11F, 0.034F, 1.8F, 0 },
		{ 0.12F, 0.034F, 1.8F, 0 },
		{ 0.13F, 0.034F, 1.8F, 0 },
		{ 0.11F, 0.038F, 1.8F, 0 },
		{ 0.11F, 0.034F, 1.8F, DEG( 30 ) },
		{ 0.12F, 0.034F, 1.8F, DEG( 60 ) },
		{ 0.13F, 0.034F, 1.8F, DEG( 90 ) },
	},
	{
		{ 0.11F, 0.034F, 2.0F, 0 },
		{ 0.12F, 0.034F, 2.0F, 0 },
		{ 0.13F, 0.034F, 2.0F, 0 },
		{ 0.11F, 0.038F, 2.0F, 0 },
		{ 0.11F, 0.034F, 2.0F, DEG( 50 ) },
		{ 0.12F, 0.034F, 2.0F, DEG( 60 ) },
		{ 0.138F, 0.034F, 2.0F, DEG( 60 ) },
	},
} ;

/* the other classes, from PUSH_ROW on */
PUSH_REC push_data2[] = {
	{ 0.06F, 0.032F, 2.2F, 0 },
	{ 0.2F, 0.028F, 1.7F, 0 },
	{ 0.18F, 0.032F, 2.0F, DEG( 40 ) },
	{ 0.18F, 0.028F, 2.2F, 0 },
	{ 0.23F, 0.05F, 1.7F, 0 },
	{ 0.17F, 0.028F, 1.7F, 0 },
	{ 0.19F, 0.028F, 1.7F, 0 },
	{ 0.17F, 0.028F, 2.2F, 0 },
	{ 0.19F, 0.028F, 2.2F, 0 },
	{ 0.17F, 0.028F, 1.8F, 0 },
	{ 0.17F, 0.028F, 2.0F, 0 },
	{ 0.18F, 0.032F, 2.0F, DEG( 40 ) },
	{ 0.08F, 0.034F, 2.0F, DEG( 60 ) },
	{ 0.17F, 0.03F, 1.8F, 0 },
	{ 0.17F, 0.013F, 5.0F, 0 },
	{ 0.08F, 0.034F, 2.0F, 0 },
} ;

Float push_first = 0.3F ;
