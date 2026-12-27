/* The reactions all characters share: what becomes of a player in each, and what a pose goes on with. */
#include "types.h"
#include "chr_id.h"
#include "player.h"
#include "movedata.h"
#include "reacttbl.h"
#include "angle.h"

/* a move and a time, in lists that nothing reads */
typedef struct MOVE_TIME {
	Uint16	move;			/* 00: MOVE_NONE ends the list */
	Uint16	time;			/* 02: frames */
} MOVE_TIME;

/* the reactions from MOVE_REACT_TOP on, up to MOVE_OTHER_TOP: the motion, the pose it ends in (POSE_), the
   act, how long it reels, two bytes not read, the way it is thrown, and how it is thrown up (a row of fly_data) */
MOVE_ACT move_act_tbl[] = {
	{ 0x212D, POSE_STAND, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 1E */
	{ 0x213D, POSE_STAND, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 1F */
	{ 0x2134, POSE_STAND, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 20 */
	{ 0x212E, POSE_STAND, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 21 */
	{ 0x212E, POSE_STAND, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 22 */
	{ 0x2132, POSE_STAND, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 23 */
	{ 0x2133, POSE_STAND, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 24 */
	{ 0x2130, POSE_STAND, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 25 */
	{ 0x2131, POSE_STAND, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 26 */
	{ 0x213C, POSE_STAND, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 27 */
	{ 0x213E, POSE_STAND, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 28 */
	{ 0x2135, POSE_STAND, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 29 */
	{ 0x2135, POSE_STAND, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 2A */
	{ 0x212F, POSE_CROUCH, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 2B */
	{ 0x2136, POSE_CROUCH, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 2C */
	{ 0x2137, POSE_CROUCH, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 2D */
	{ 0x20F2, POSE_STAND, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 2E */
	{ 0x20F3, POSE_STAND, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 2F */
	{ 0x2156, POSE_CROUCH, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 30 */
	{ 0x2157, POSE_CROUCH, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 31 */
	{ 0x2158, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 32 */
	{ 0x2158, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 33 */
	{ 0x2110, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 34 */
	{ 0x2110, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 35 */
	{ 0x2158, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 36 */
	{ 0x2158, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 37 */
	{ 0x2159, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 38 */
	{ 0x2159, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 39 */
	{ 0x2111, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 3A */
	{ 0x2111, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 3B */
	{ 0x2159, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 3C */
	{ 0x2159, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 3D */
	{ 0x21B3, POSE_LIE_FACE, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 3E */
	{ 0x21B3, POSE_LIE_FACE, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 3F */
	{ 0x21B2, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 40 */
	{ 0x20B9, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 41 */
	{ 0x2051, POSE_LIE, ACT_STUN, 20, { 6, 6 }, 0, FLY_NONE },								/* 42 */
	{ 0x2051, POSE_LIE, ACT_STUN, 20, { 6, 6 }, 0, FLY_NONE },								/* 43 */
	{ 0x20BC, POSE_LIE_FACE, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 44 */
	{ 0x20BC, POSE_LIE_FACE, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 45 */
	{ 0x2056, POSE_LIE_FACE, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 46 */
	{ 0x2056, POSE_LIE_FACE, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 47 */
	{ 0x2057, POSE_LIE, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 48 */
	{ 0x2057, POSE_LIE, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 49 */
	{ 0x205A, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 4A */
	{ 0x205B, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 4B */
	{ 0x20BA, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 4C */
	{ 0x20BB, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 4D */
	{ 0x200E, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 4E */
	{ 0x200F, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 4F */
	{ 0x205D, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 50 */
	{ 0x205D, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 51 */
	{ 0x2060, POSE_LIE_FACE, ACT_STUN, 16, { 6, 6 }, 0, FLY_NONE },							/* 52 */
	{ 0x2061, POSE_LIE, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 53 */
	{ 0x2062, POSE_LIE_FACE, ACT_STUN, 15, { 6, 6 }, 0, FLY_NONE },							/* 54 */
	{ 0x2062, POSE_LIE_FACE, ACT_STUN, 15, { 6, 6 }, 0, FLY_NONE },							/* 55 */
	{ 0x2063, POSE_LIE, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 56 */
	{ 0x2064, POSE_LIE_FACE, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 57 */
	{ 0x206F, POSE_LIE_FACE, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 58 */
	{ 0x2070, POSE_LIE, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 59 */
	{ 0x20B1, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 5A */
	{ 0x20B1, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 5B */
	{ 0x20B2, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 5C */
	{ 0x20B2, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 5D */
	{ 0x20B3, POSE_LEVER, ACT_STUN, 20, { 6, 6 }, 0, FLY_NONE },							/* 5E */
	{ 0x20B3, POSE_LEVER, ACT_STUN, 20, { 6, 6 }, 0, FLY_NONE },							/* 5F */
	{ 0x20B6, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 60 */
	{ 0x20B6, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 61 */
	{ 0x2116, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 62 */
	{ 0x2116, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 63 */
	{ 0x2115, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 64 */
	{ 0x2115, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 65 */
	{ 0x2114, POSE_LIE, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 66 */
	{ 0x2114, POSE_LIE, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 67 */
	{ 0x2071, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 68 */
	{ 0x2071, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 69 */
	{ 0x2074, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 6A */
	{ 0x2074, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 6B */
	{ 0x2073, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 6C */
	{ 0x2073, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 6D */
	{ 0x2072, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 6E */
	{ 0x2072, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 6F */
	{ 0x2058, POSE_LEVER, ACT_STUN, 20, { 6, 6 }, 0, FLY_NONE },							/* 70 */
	{ 0x2059, POSE_LEVER, ACT_STUN, 20, { 6, 6 }, 0, FLY_NONE },							/* 71 */
	{ 0x218C, POSE_LEVER, ACT_STUN, 34, { 6, 6 }, 0, FLY_NONE },							/* 72 */
	{ 0x218C, POSE_LEVER, ACT_STUN, 34, { 6, 6 }, 0, FLY_NONE },							/* 73 */
	{ 0x222F, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 74 */
	{ 0x222F, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 75 */
	{ 0x2230, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 76 */
	{ 0x2230, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 77 */
	{ 0x2081, POSE_STAND, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 78 */
	{ 0x2081, POSE_STAND, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 79 */
	{ 0x218E, POSE_STAND, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 7A */
	{ 0x218E, POSE_STAND, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 7B */
	{ 0x218D, POSE_STAND, ACT_STUN, 18, { 6, 6 }, 0, FLY_NONE },							/* 7C */
	{ 0x218D, POSE_STAND, ACT_STUN, 18, { 6, 6 }, 0, FLY_NONE },							/* 7D */
	{ 0x2082, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 7E */
	{ 0x2083, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 7F */
	{ 0x206B, POSE_LIE_FACE, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 80 */
	{ 0x206B, POSE_LIE_FACE, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 81 */
	{ 0x206D, POSE_LIE_FACE, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 82 */
	{ 0x206D, POSE_LIE_FACE, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 83 */
	{ 0x2188, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 84 */
	{ 0x2188, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 85 */
	{ 0x2189, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 86 */
	{ 0x2189, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 87 */
	{ 0x2189, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 88 */
	{ 0x2189, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 89 */
	{ 0x218A, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 8A */
	{ 0x218A, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 8B */
	{ 0x218B, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 8C */
	{ 0x218B, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 8D */
	{ 0x218B, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 8E */
	{ 0x218B, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 8F */
	{ 0x21B3, POSE_LIE_FACE, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 90 */
	{ 0x21B3, POSE_LIE_FACE, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 91 */
	{ 0x21B4, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 92 */
	{ 0x21B5, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 93 */
	{ 0x2051, POSE_LIE, ACT_STUN, 20, { 6, 6 }, 0, FLY_NONE },								/* 94 */
	{ 0x2051, POSE_LIE, ACT_STUN, 20, { 6, 6 }, 0, FLY_NONE },								/* 95 */
	{ 0x20BC, POSE_LIE_FACE, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 96 */
	{ 0x20BC, POSE_LIE_FACE, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 97 */
	{ 0x2056, POSE_LIE_FACE, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 98 */
	{ 0x2056, POSE_LIE_FACE, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 99 */
	{ 0x2057, POSE_LIE, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 9A */
	{ 0x2057, POSE_LIE, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 9B */
	{ 0x21B8, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 9C */
	{ 0x21B9, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 9D */
	{ 0x21B6, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 9E */
	{ 0x21B7, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 9F */
	{ 0x21B8, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* A0 */
	{ 0x21B9, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* A1 */
	{ 0x21BA, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* A2 */
	{ 0x21BA, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* A3 */
	{ 0x2060, POSE_LIE_FACE, ACT_STUN, 16, { 6, 6 }, 0, FLY_NONE },							/* A4 */
	{ 0x2061, POSE_LIE, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* A5 */
	{ 0x2062, POSE_LIE_FACE, ACT_STUN, 15, { 6, 6 }, 0, FLY_NONE },							/* A6 */
	{ 0x2062, POSE_LIE_FACE, ACT_STUN, 15, { 6, 6 }, 0, FLY_NONE },							/* A7 */
	{ 0x2063, POSE_LIE, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* A8 */
	{ 0x2064, POSE_LIE_FACE, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* A9 */
	{ 0x206F, POSE_LIE_FACE, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* AA */
	{ 0x2070, POSE_LIE, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* AB */
	{ 0x21BB, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* AC */
	{ 0x21BB, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* AD */
	{ 0x21BC, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* AE */
	{ 0x21BC, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* AF */
	{ 0x21BD, POSE_LEVER, ACT_STUN, 20, { 6, 6 }, 0, FLY_NONE },							/* B0 */
	{ 0x21BD, POSE_LEVER, ACT_STUN, 20, { 6, 6 }, 0, FLY_NONE },							/* B1 */
	{ 0x21BE, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* B2 */
	{ 0x21BE, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* B3 */
	{ 0x21BF, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* B4 */
	{ 0x21BF, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* B5 */
	{ 0x21C0, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* B6 */
	{ 0x21C0, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* B7 */
	{ 0x2114, POSE_LIE, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* B8 */
	{ 0x2114, POSE_LIE, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* B9 */
	{ 0x2071, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* BA */
	{ 0x2071, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* BB */
	{ 0x2074, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* BC */
	{ 0x2074, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* BD */
	{ 0x2073, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* BE */
	{ 0x2073, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* BF */
	{ 0x2072, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* C0 */
	{ 0x2072, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* C1 */
	{ 0x2186, POSE_LEVER, ACT_STUN, 20, { 6, 6 }, 0, FLY_NONE },							/* C2 */
	{ 0x2187, POSE_LEVER, ACT_STUN, 20, { 6, 6 }, 0, FLY_NONE },							/* C3 */
	{ 0x218C, POSE_LEVER, ACT_STUN, 34, { 6, 6 }, 0, FLY_NONE },							/* C4 */
	{ 0x218C, POSE_LEVER, ACT_STUN, 34, { 6, 6 }, 0, FLY_NONE },							/* C5 */
	{ 0x222F, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* C6 */
	{ 0x222F, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* C7 */
	{ 0x2230, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* C8 */
	{ 0x2230, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* C9 */
	{ 0x2081, POSE_STAND, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* CA */
	{ 0x2081, POSE_STAND, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* CB */
	{ 0x218E, POSE_STAND, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* CC */
	{ 0x218E, POSE_STAND, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* CD */
	{ 0x218D, POSE_STAND, ACT_STUN, 18, { 6, 6 }, 0, FLY_NONE },							/* CE */
	{ 0x218D, POSE_STAND, ACT_STUN, 18, { 6, 6 }, 0, FLY_NONE },							/* CF */
	{ 0x2082, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* D0 */
	{ 0x2083, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* D1: MOVE_COLLAPSE */
	{ 0x206B, POSE_LIE_FACE, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* D2 */
	{ 0x206B, POSE_LIE_FACE, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* D3 */
	{ 0x206D, POSE_LIE_FACE, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* D4 */
	{ 0x206D, POSE_LIE_FACE, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* D5 */
	{ 0x200C, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* D6: MOVE_FALL */
	{ 0x200C, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* D7 */
	{ 0x200D, 20, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* D8 */
	{ 0x200D, 20, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* D9 */
	{ 0x200C, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* DA */
	{ 0x200C, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* DB */
	{ 0x200C, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* DC */
	{ 0x200C, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* DD */
	{ 0x200D, 20, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* DE */
	{ 0x200D, 20, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* DF */
	{ 0x200C, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* E0 */
	{ 0x200C, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* E1 */
	{ 0x200C, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* E2 */
	{ 0x200C, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* E3 */
	{ 0x214A, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 3 },									/* E4 */
	{ 0x214A, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 3 },									/* E5 */
	{ 0x200C, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* E6 */
	{ 0x200C, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* E7 */
	{ 0x200D, 20, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* E8 */
	{ 0x200D, 20, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* E9 */
	{ 0x200C, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* EA */
	{ 0x200C, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* EB */
	{ 0x200D, 20, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* EC */
	{ 0x200D, 20, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* ED */
	{ 0x2027, POSE_LEVER, ACT_STUN, 15, { 6, 6 }, 0, FLY_NONE },							/* EE */
	{ 0x2027, POSE_LEVER, ACT_STUN, 15, { 6, 6 }, 0, FLY_NONE },							/* EF */
	{ 0x200D, 20, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* F0 */
	{ 0x200D, 20, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* F1 */
	{ 0x2027, POSE_LEVER, ACT_STUN, 15, { 6, 6 }, 0, FLY_NONE },							/* F2 */
	{ 0x2027, POSE_LEVER, ACT_STUN, 15, { 6, 6 }, 0, FLY_NONE },							/* F3 */
	{ 0x218E, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* F4 */
	{ 0x218E, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* F5 */
	{ 0x200C, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* F6 */
	{ 0x200C, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* F7 */
	{ 0x200C, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* F8 */
	{ 0x200C, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* F9 */
	{ 0x205E, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* FA */
	{ 0x205F, POSE_LIE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* FB */
	{ 0x206F, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* FC */
	{ 0x2070, POSE_LIE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* FD */
	{ 0x200C, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* FE */
	{ 0x200C, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* FF */
	{ 0x200D, 20, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* 100 */
	{ 0x200D, 20, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* 101 */
	{ 0x200C, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* 102 */
	{ 0x200C, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* 103 */
	{ 0x2117, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 104 */
	{ 0x2117, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 105 */
	{ 0x2117, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 106 */
	{ 0x2117, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 107 */
	{ 0x218E, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 108 */
	{ 0x218E, POSE_LEVER, ACT_STUN, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 109 */
	{ 0x214A, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 3 },									/* 10A */
	{ 0x214A, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 3 },									/* 10B */
	{ 0x200C, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* 10C */
	{ 0x200C, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* 10D */
	{ 0x200C, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* 10E */
	{ 0x200C, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* 10F */
	{ 0x200D, 20, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* 110 */
	{ 0x200D, 20, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* 111 */
	{ 0x200D, 20, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* 112 */
	{ 0x200D, 20, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* 113 */
	{ 0x205E, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 114 */
	{ 0x205F, POSE_LIE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 115 */
	{ 0x200C, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* 116 */
	{ 0x200C, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* 117 */
	{ 0x2041, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 118 */
	{ 0x2042, POSE_LIE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 119 */
	{ 0x2041, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 11A */
	{ 0x2042, POSE_LIE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 11B */
	{ 0x2027, POSE_LEVER, ACT_STUN, 15, { 6, 6 }, 0, FLY_NONE },							/* 11C */
	{ 0x2027, POSE_LEVER, ACT_STUN, 15, { 6, 6 }, 0, FLY_NONE },							/* 11D */
	{ 0x200C, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* 11E */
	{ 0x200C, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* 11F */
	{ 0x20F9, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 120 */
	{ 0x20F9, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 121 */
	{ 0x2027, POSE_LEVER, ACT_STUN, 15, { 6, 6 }, 0, FLY_NONE },							/* 122 */
	{ 0x2027, POSE_LEVER, ACT_STUN, 15, { 6, 6 }, 0, FLY_NONE },							/* 123 */
	{ 0x200C, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* 124 */
	{ 0x200C, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* 125 */
	{ 0x200D, 20, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* 126 */
	{ 0x200D, 20, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* 127 */
	{ 0x206C, POSE_LIE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 128 */
	{ 0x205C, POSE_LIE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 129 */
	{ 0x20B4, POSE_LIE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 12A */
	{ 0x20B5, POSE_LIE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 12B */
	{ 0x205E, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 12C */
	{ 0x205F, POSE_LIE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 12D */
	{ 0x2041, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 12E */
	{ 0x2041, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 12F */
	{ 0x2042, POSE_LIE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 130 */
	{ 0x2042, POSE_LIE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 131 */
	{ 0x220F, POSE_LIE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 132 */
	{ 0x2022, POSE_LIE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 133 */
	{ 0x210F, POSE_STAND, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 134 */
	{ 0x210F, POSE_STAND, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 135 */
	{ 0x2087, POSE_LIE, ACT_DOWN_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },					/* 136 */
	{ 0x2087, POSE_LIE, ACT_DOWN_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },					/* 137 */
	{ 0x2087, POSE_LIE, ACT_DOWN_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },					/* 138 */
	{ 0x208A, POSE_LIE_FACE, ACT_DOWN_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },				/* 139 */
	{ 0x208A, POSE_LIE_FACE, ACT_DOWN_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },				/* 13A */
	{ 0x208A, POSE_LIE_FACE, ACT_DOWN_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },				/* 13B */
	{ 0x2128, POSE_LIE, ACT_DOWN_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },					/* 13C */
	{ 0x2129, POSE_LIE_FACE, ACT_DOWN_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },				/* 13D */
	{ 0x20E9, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 0 },									/* 13E */
	{ 0x20E9, 17, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 0 },									/* 13F */
	{ 0x20EA, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 14 },									/* 140 */
	{ 0x20EA, 17, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 14 },									/* 141 */
	{ 0x20F6, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 28 },									/* 142: MOVE_FALL_LOW */
	{ 0x20F6, 17, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 28 },									/* 143: MOVE_FALL_LOW_BACK */
	{ 0x20B0, 23, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 28 },									/* 144: MOVE_FALL_LOW_FACE */
	{ 0x20B0, 20, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 28 },									/* 145: MOVE_FALL_LOW_FACE_BACK */
	{ 0x2144, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 1 },									/* 146 */
	{ 0x2144, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 2 },									/* 147 */
	{ 0x20EE, 20, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 1 },									/* 148 */
	{ 0x20EF, 20, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 2 },									/* 149 */
	{ 0x2100, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 1 },									/* 14A */
	{ 0x2103, 20, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 1 },									/* 14B */
	{ 0x20F5, 23, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 14 },									/* 14C */
	{ 0x20F4, 17, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 14 },									/* 14D */
	{ 0x2036, 89, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 14 },									/* 14E */
	{ 0x2036, 90, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 14 },									/* 14F */
	{ 0x2032, 91, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 73 },									/* 150 */
	{ 0x2033, 92, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 73 },									/* 151 */
	{ 0x2149, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 11 },									/* 152 */
	{ 0x2149, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 8 },									/* 153 */
	{ 0x214A, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 5 },									/* 154 */
	{ 0x2149, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 10 },									/* 155 */
	{ 0x2149, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 7 },									/* 156 */
	{ 0x214A, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 4 },									/* 157 */
	{ 0x2149, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 9 },									/* 158 */
	{ 0x2149, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 6 },									/* 159 */
	{ 0x214A, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 3 },									/* 15A */
	{ 0x2149, 17, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 11 },									/* 15B */
	{ 0x2149, 17, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 8 },									/* 15C */
	{ 0x214A, 17, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 5 },									/* 15D */
	{ 0x2149, 17, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 10 },									/* 15E */
	{ 0x2149, 17, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 7 },									/* 15F */
	{ 0x214A, 17, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 4 },									/* 160 */
	{ 0x2149, 17, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 9 },									/* 161 */
	{ 0x2149, 17, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 6 },									/* 162 */
	{ 0x214A, 17, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 3 },									/* 163 */
	{ 0x20EA, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 16 },									/* 164 */
	{ 0x20EA, 17, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 16 },									/* 165 */
	{ 0x2144, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 17 },									/* 166 */
	{ 0x20EE, 20, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 17 },									/* 167 */
	{ 0x20F6, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 17 },									/* 168 */
	{ 0x20F6, 17, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 17 },									/* 169 */
	{ 0x2144, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* 16A */
	{ 0x2104, 20, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 20 },									/* 16B */
	{ 0x2144, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 21 },									/* 16C */
	{ 0x2105, 20, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 21 },									/* 16D */
	{ 0x20F7, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 23 },									/* 16E */
	{ 0x20F8, 20, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 23 },									/* 16F */
	{ 0x20EA, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, DEG( 270 ), 24 },							/* 170 */
	{ 0x20EA, 17, ACT_HIT, STUN_USUAL, { 6, 6 }, DEG( 270 ), 24 },							/* 171 */
	{ 0x20EA, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, DEG( 90 ), 24 },							/* 172 */
	{ 0x20EA, 17, ACT_HIT, STUN_USUAL, { 6, 6 }, DEG( 90 ), 24 },							/* 173 */
	{ 0x20EA, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, DEG( 315 ), 24 },							/* 174 */
	{ 0x20EA, 17, ACT_HIT, STUN_USUAL, { 6, 6 }, DEG( 315 ), 24 },							/* 175 */
	{ 0x20EA, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, DEG( 45 ), 24 },							/* 176 */
	{ 0x20EA, 17, ACT_HIT, STUN_USUAL, { 6, 6 }, DEG( 45 ), 24 },							/* 177 */
	{ 0x20EA, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 11 },									/* 178 */
	{ 0x20EA, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 8 },									/* 179 */
	{ 0x20EA, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 5 },									/* 17A */
	{ 0x20EA, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 10 },									/* 17B */
	{ 0x20EA, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 7 },									/* 17C */
	{ 0x20EA, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 4 },									/* 17D */
	{ 0x20EA, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 9 },									/* 17E */
	{ 0x20EA, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 6 },									/* 17F */
	{ 0x20EA, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 3 },									/* 180 */
	{ 0x20EA, 17, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 11 },									/* 181 */
	{ 0x20EA, 17, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 8 },									/* 182 */
	{ 0x20EA, 17, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 5 },									/* 183 */
	{ 0x20EA, 17, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 10 },									/* 184 */
	{ 0x20EA, 17, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 7 },									/* 185 */
	{ 0x20EA, 17, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 4 },									/* 186 */
	{ 0x20EA, 17, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 9 },									/* 187 */
	{ 0x20EA, 17, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 6 },									/* 188 */
	{ 0x20EA, 17, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 3 },									/* 189 */
	{ 0x20FA, 37, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 18 },									/* 18A: MOVE_DROP */
	{ 0x20FB, 38, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 18 },									/* 18B: MOVE_DROP_FACE */
	{ 0x20FC, 39, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 19 },									/* 18C: MOVE_DROP_HARD */
	{ 0x20FD, 39, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 19 },									/* 18D: MOVE_DROP_HARD_FACE */
	{ 0x2106, 41, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 1 },									/* 18E */
	{ 0x2212, 154, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 25 },									/* 18F */
	{ 0x2235, 159, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 14 },									/* 190 */
	{ 0x20EA, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 49 },									/* 191 */
	{ 0x20EA, 17, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 49 },									/* 192 */
	{ 0x20EA, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 26 },									/* 193 */
	{ 0x20EA, 17, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 26 },									/* 194 */
	{ 0x20EA, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 27 },									/* 195 */
	{ 0x20EA, 17, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 27 },									/* 196 */
	{ 0x2233, 158, ACT_HIT, STUN_USUAL, { 6, 6 }, DEG( 1 ), 136 },							/* 197 */
	{ 0x2233, 158, ACT_HIT, STUN_USUAL, { 6, 6 }, DEG( 1 ), 136 },							/* 198 */
	{ 0x2144, 14, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 50 },									/* 199 */
	{ 0x2144, 17, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 50 },									/* 19A */
	{ 0x2052, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 19B */
	{ 0x2053, POSE_LIE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 19C */
	{ 0x2053, POSE_LIE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 19D */
	{ 0x2052, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 19E */
	{ 0x2053, POSE_LIE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 19F */
	{ 0x2052, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 1A0 */
	{ 0x2052, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 1A1 */
	{ 0x2053, POSE_LIE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 1A2 */
	{ 0x2052, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 1A3 */
	{ 0x2053, POSE_LIE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 1A4 */
	{ 0x2053, POSE_LIE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 1A5 */
	{ 0x2052, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 1A6 */
	{ 0x2053, POSE_LIE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 1A7 */
	{ 0x2052, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 1A8 */
	{ 0x2053, POSE_LIE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 1A9 */
	{ 0x2052, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 1AA */
	{ 0x2053, POSE_LIE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 1AB */
	{ 0x2052, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 1AC */
	{ 0x2053, POSE_LIE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 1AD */
	{ 0x2052, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 1AE */
	{ 0x2053, POSE_LIE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 1AF */
	{ 0x2052, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 1B0 */
	{ 0x2053, POSE_LIE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 1B1 */
	{ 0x2052, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 1B2 */
	{ 0x2066, POSE_LIE, ACT_DOWN_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },					/* 1B3 */
	{ 0x2066, POSE_LIE, ACT_DOWN_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },					/* 1B4 */
	{ 0x2066, POSE_LIE, ACT_DOWN_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },					/* 1B5 */
	{ 0x2069, POSE_LIE_FACE, ACT_DOWN_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },				/* 1B6 */
	{ 0x2069, POSE_LIE_FACE, ACT_DOWN_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },				/* 1B7 */
	{ 0x2069, POSE_LIE_FACE, ACT_DOWN_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },				/* 1B8 */
	{ 0x212A, POSE_LIE, ACT_DOWN_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },					/* 1B9 */
	{ 0x212B, POSE_LIE_FACE, ACT_DOWN_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },				/* 1BA */
	{ 0x206B, POSE_LIE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },						/* 1BB */
	{ 0x206C, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },					/* 1BC */
	{ 0x206D, POSE_LIE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },						/* 1BD */
	{ 0x206E, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },					/* 1BE */
	{ 0x2073, POSE_LIE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },						/* 1BF */
	{ 0x20A2, POSE_LIE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },						/* 1C0 */
	{ 0x203A, POSE_LIE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },						/* 1C1 */
	{ 0x2076, POSE_LIE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },						/* 1C2 */
	{ 0x20A3, POSE_LIE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },						/* 1C3 */
	{ 0x203B, POSE_LIE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },						/* 1C4 */
	{ 0x2079, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },					/* 1C5 */
	{ 0x203E, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },					/* 1C6 */
	{ 0x203C, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },					/* 1C7 */
	{ 0x207C, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },					/* 1C8 */
	{ 0x20A5, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },					/* 1C9 */
	{ 0x203D, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },					/* 1CA */
	{ 0x2043, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },					/* 1CB */
	{ 0x2044, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },					/* 1CC */
	{ 0x2034, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },					/* 1CD */
	{ 0x2035, POSE_LIE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },						/* 1CE */
	{ 0x2084, POSE_LIE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },						/* 1CF */
	{ 0x2085, POSE_LIE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },						/* 1D0 */
	{ 0x210B, POSE_LIE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },						/* 1D1 */
	{ 0x210C, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },					/* 1D2 */
	{ 0x20C5, POSE_LIE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },						/* 1D3 */
	{ 0x20C7, POSE_LIE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },						/* 1D4 */
	{ 0x2077, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },					/* 1D5 */
	{ 0x21FA, POSE_LIE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },						/* 1D6 */
	{ 0x2232, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },					/* 1D7 */
	{ 0x2234, POSE_LIE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },						/* 1D8 */
	{ 0x2236, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },					/* 1D9 */
	{ 0x2216, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },					/* 1DA */
	{ 0x20F9, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 1DB */
	{ 0x204E, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 1DC */
	{ 0x210F, POSE_STAND, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },						/* 1DD */
	{ 0x20A8, 85, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 66 },									/* 1DE: MOVE_EDGE_FALL */
	{ 0x20A9, 86, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 66 },									/* 1DF */
	{ 0x20AA, 87, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 66 },									/* 1E0 */
	{ 0x20AB, 88, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 66 },									/* 1E1 */
	{ 0x20AC, POSE_LIE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },						/* 1E2 */
	{ 0x20AD, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },					/* 1E3 */
	{ 0x20AE, POSE_LIE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },						/* 1E4 */
	{ 0x20AF, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },					/* 1E5 */
	{ 0x20A6, 77, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },								/* 1E6 */
	{ 0x20A7, 78, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },								/* 1E7 */
	{ 0x20AA, 93, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 66 },									/* 1E8 */
	{ 0x20AA, 94, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 66 },									/* 1E9 */
	{ 0x20AE, POSE_LIE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },						/* 1EA */
	{ 0x20AE, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },					/* 1EB */
	{ 0x2028, 85, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 66 },									/* 1EC */
	{ 0x2029, 88, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 66 },									/* 1ED */
	{ 0x202B, 88, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 66 },									/* 1EE */
	{ 0x202A, 85, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 66 },									/* 1EF */
	{ 0x21FE, 121, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 69 },									/* 1F0 */
	{ 0x21FF, 122, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 69 },									/* 1F1 */
	{ 0x21FD, 121, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 70 },									/* 1F2 */
	{ 0x2202, 123, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 69 },									/* 1F3 */
	{ 0x2204, 124, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 69 },									/* 1F4 */
	{ 0x2200, POSE_LIE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },						/* 1F5 */
	{ 0x2201, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },					/* 1F6 */
	{ 0x2203, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },					/* 1F7 */
	{ 0x2205, POSE_LIE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },						/* 1F8 */
	{ 0x2206, 121, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 72 },									/* 1F9 */
	{ 0x2207, 122, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 72 },									/* 1FA */
	{ 0x2209, 122, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 72 },									/* 1FB */
	{ 0x2208, 121, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 72 },									/* 1FC */
	{ 0x21EA, 79, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 67 },									/* 1FD */
	{ 0x21EB, 80, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 67 },									/* 1FE */
	{ 0x21A2, 107, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, 64 },									/* 1FF */
	{ 0x21A4, 108, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, 64 },									/* 200 */
	{ 0x21F2, 102, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },							/* 201 */
	{ 0x21F3, 103, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },							/* 202 */
	{ 0x207A, 79, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 67 },									/* 203 */
	{ 0x2079, 79, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 67 },									/* 204 */
	{ 0x207D, 79, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 67 },									/* 205 */
	{ 0x207C, 80, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 67 },									/* 206 */
	{ 0x20D5, 115, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 67 },									/* 207 */
	{ 0x20D6, 116, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 67 },									/* 208 */
	{ 0x21AA, 111, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, 64 },									/* 209 */
	{ 0x21AC, 112, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, 64 },									/* 20A */
	{ 0x21ED, 83, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 67 },									/* 20B */
	{ 0x21EC, 84, ACT_HIT, STUN_USUAL, { 6, 6 }, 0, 67 },									/* 20C */
	{ 0x21A8, 109, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, 64 },									/* 20D */
	{ 0x21A6, 110, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, 64 },									/* 20E */
	{ 0x21F5, POSE_LIE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },						/* 20F */
	{ 0x21F4, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },					/* 210 */
	{ 0x222C, POSE_LIE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },						/* 211: MOVE_WALL_SIDE */
	{ 0x222B, POSE_LIE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },						/* 212: MOVE_WALL_SIDE_BACK */
	{ 0x222D, POSE_LIE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },						/* 213: MOVE_WALL_SIDE2 */
	{ 0x222E, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },					/* 214: MOVE_WALL_SIDE2_BACK */
	{ 0x207F, 81, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },								/* 215: MOVE_HIT_SIDE */
	{ 0x2080, 82, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },								/* 216: MOVE_HIT_SIDE2 */
	{ 0x21F6, POSE_LEVER, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },						/* 217 */
	{ 0x21F7, POSE_LEVER, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },						/* 218 */
	{ 0x21A3, POSE_LIE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },						/* 219 */
	{ 0x21A5, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },					/* 21A */
	{ 0x21A9, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },					/* 21B */
	{ 0x21A7, POSE_LIE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },						/* 21C */
	{ 0x21AB, POSE_LIE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },						/* 21D */
	{ 0x21AD, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },					/* 21E */
	{ 0x2112, POSE_STAND, ACT_GUARD, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 21F */
	{ 0x2113, POSE_CROUCH, ACT_GUARD, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 220 */
	{ 0x20B7, POSE_STAND, ACT_GUARD, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 221 */
	{ 0x20B8, POSE_CROUCH, ACT_GUARD, STUN_USUAL, { 6, 6 }, 0, FLY_NONE },					/* 222 */
	{ 0x2139, POSE_LIE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },						/* 223 */
	{ 0x213B, POSE_LIE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },						/* 224 */
	{ 0x2031, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },					/* 225 */
	{ 0x2213, POSE_LIE_FACE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },					/* 226 */
	{ 0x215D, POSE_LIE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },						/* 227 */
	{ 0x2107, POSE_LIE, ACT_HIT, STUN_USUAL, { 0, 0 }, 0, FLY_NONE },						/* 228 */
} ;

Float counter_frames = 3.0F ;		/* more of a hit, for one that was a counter */
Float down_att_fall = 0.008F ;		/* how much faster ACT_DOWN_ATT falls each frame */

/* nothing reads these: a number for each character, two more, and two lists of moves for each */
Float chr_rate[CHR_MAX] = {
	0.0F,		/* ZACK */
	0.0F,		/* TINA */
	0.0F,		/* JANNLEE */
	0.0F,		/* EIN */
	0.0F,		/* HAYABUSA */
	0.0F,		/* KASUMI */
	0.0F,		/* GENFU */
	0.0F,		/* HELENA */
	0.2F,		/* LEON */
	0.0F,		/* BASS */
	0.0F,		/* MAM */
	0.0F,		/* RAIDOU */
	0.0F,		/* LEIFANG */
	0.0F,		/* AYANE */
	0.0F,		/* WAKABASS */
	0.0F,		/* INDIA */
	0.0F,		/* ROLAND */
	0.0F,		/* BANKOTSUBOU */
	0.0F,		/* COTINA */
	0.0F,		/* BERSERK */
	0.0F,		/* RIVAL */
	0.0F,		/* GENRA */
	0.0F,		/* BOSS */
} ;
Float chr_rate2 = 0.3F ;
Float chr_rate3 = 0.5F ;

static MOVE_TIME frame_none[] = { { MOVE_NONE } } ;

MOVE_TIME *move_time_list[CHR_MAX] = {
	frame_none,		/* ZACK */
	frame_none,		/* TINA */
	frame_none,		/* JANNLEE */
	frame_none,		/* EIN */
	frame_none,		/* HAYABUSA */
	frame_none,		/* KASUMI */
	frame_none,		/* GENFU */
	frame_none,		/* HELENA */
	frame_none,		/* LEON */
	frame_none,		/* BASS */
	frame_none,		/* MAM */
	frame_none,		/* RAIDOU */
	frame_none,		/* LEIFANG */
	frame_none,		/* AYANE */
	frame_none,		/* WAKABASS */
	frame_none,		/* INDIA */
	frame_none,		/* ROLAND */
	frame_none,		/* BANKOTSUBOU */
	frame_none,		/* COTINA */
	frame_none,		/* BERSERK */
	frame_none,		/* RIVAL */
	frame_none,		/* GENRA */
	frame_none,		/* BOSS */
} ;

static MOVE_TIME frame2_tina[] = {
	{ MOVE_DROP_HARD, 20 },
	{ MOVE_FALL_FLY_END, 55 },
	{ MOVE_NONE },
} ;

static MOVE_TIME frame2_none[] = { { MOVE_NONE } } ;

MOVE_TIME *move_time_list2[CHR_MAX] = {
	frame2_none,	/* ZACK */
	frame2_tina,	/* TINA */
	frame2_none,	/* JANNLEE */
	frame2_none,	/* EIN */
	frame2_none,	/* HAYABUSA */
	frame2_none,	/* KASUMI */
	frame2_none,	/* GENFU */
	frame2_none,	/* HELENA */
	frame2_none,	/* LEON */
	frame2_none,	/* BASS */
	frame2_none,	/* MAM */
	frame2_none,	/* RAIDOU */
	frame2_none,	/* LEIFANG */
	frame2_none,	/* AYANE */
	frame2_none,	/* WAKABASS */
	frame2_none,	/* INDIA */
	frame2_none,	/* ROLAND */
	frame2_none,	/* BANKOTSUBOU */
	frame2_none,	/* COTINA */
	frame2_none,	/* BERSERK */
	frame2_none,	/* RIVAL */
	frame2_none,	/* GENRA */
	frame2_none,	/* BOSS */
} ;

/* the frames after a fall in which a button breaks it; the second is not read */
Uint8 ukemi_time[] = { 15, 20 } ;

/* what a pose goes on with: whether that is one of the reactions, and the move. When it is not, a move from 0xD3 on
   is of the character whose pose it is. The bare numbers with a 1 are ways to come down or lie, of the table above */
POSE_NEXT pose_tbl[] = {
	{ 0, MOVE_STAND },					/* 0 */
	{ 0, MOVE_FRONT },					/* 1 */
	{ 0, MOVE_BACK },					/* 2 */
	{ 0, MOVE_CROUCH },					/* 3 */
	{ 0, MOVE_CROUCH_FRONT },			/* 4 */
	{ 0, MOVE_CROUCH_BACK },			/* 5 */
	{ 0, MOVE_LIE },					/* 6 */
	{ 0, MOVE_LIE_FACE },				/* 7 */
	{ 1, 0x147 },						/* 8 */
	{ 1, 0x149 },						/* 9 */
	{ 1, 0x146 },						/* 10 */
	{ 1, 0x148 },						/* 11 */
	{ 1, 0x1BF },						/* 12 */
	{ 1, 0x1C0 },						/* 13 */
	{ 1, 0x1C1 },						/* 14 */
	{ 1, 0x1C2 },						/* 15 */
	{ 1, 0x1C3 },						/* 16 */
	{ 1, 0x1C4 },						/* 17 */
	{ 1, 0x1C5 },						/* 18 */
	{ 1, 0x1C6 },						/* 19 */
	{ 1, 0x1C7 },						/* 20 */
	{ 1, 0x1C8 },						/* 21 */
	{ 1, 0x1C9 },						/* 22 */
	{ 1, 0x1CA },						/* 23 */
	{ 1, 0x1BB },						/* 24 */
	{ 1, 0x1BC },						/* 25 */
	{ 1, 0x1BD },						/* 26 */
	{ 1, 0x1BE },						/* 27 */
	{ 0, 0x39 },						/* 28 */
	{ 0, 0x3A },						/* 29 */
	{ 0, MOVE_JUMP_END },				/* 30 */
	{ 1, 0x1CF },						/* 31 */
	{ 1, 0x1D0 },						/* 32 */
	{ 0, MOVE_AIR_ATT_LAND },			/* 33 */
	{ 0, MOVE_AIR_ATT_LAND + 1 },		/* 34 */
	{ 0, MOVE_AIR_ATT_LAND + 2 },		/* 35 */
	{ 0, MOVE_AIR_ATT_LAND_END },		/* 36 */
	{ 1, 0x1D1 },						/* 37 */
	{ 1, 0x1D2 },						/* 38 */
	{ 1, 0x1D3 },						/* 39 */
	{ 1, 0x1D4 },						/* 40 */
	{ 1, 0x228 },						/* 41 */
	{ 0, 0x106 },						/* 42 */
	{ 0, 0xF9 },						/* 43 */
	{ 0, 0xE3 },						/* 44 */
	{ 0, 0xE2 },						/* 45 */
	{ 0, 0xE4 },						/* 46 */
	{ 0, 0xE5 },						/* 47 */
	{ 0, 0xE1 },						/* 48 */
	{ 0, 0x17A },						/* 49 */
	{ 0, 0xE8 },						/* 50 */
	{ 0, 0x108 },						/* 51 */
	{ 0, MOVE_HOLD_TOP },				/* 52 */
	{ 0, 0x6B },						/* 53 */
	{ 1, 0x223 },						/* 54 */
	{ 1, 0x224 },						/* 55 */
	{ 0, 0xE4 },						/* 56 */
	{ 0, MOVE_ROUND },					/* 57 */
	{ 0, MOVE_ROUND + ROUND_BACK },		/* 58 */
	{ 0, MOVE_ROUND + ROUND_UP },		/* 59 */
	{ 0, MOVE_ROUND + ROUND_DOWN },		/* 60 */
	{ 0, MOVE_ROUND + ROUND_FRONT_DOWN },	/* 61 */
	{ 0, MOVE_ROUND + ROUND_FRONT_UP },	/* 62 */
	{ 0, MOVE_ROUND + ROUND_BACK_DOWN },	/* 63 */
	{ 0, MOVE_ROUND + ROUND_BACK_UP },	/* 64 */
	{ 0, 0x1A3 },						/* 65 */
	{ 0, 0x1A4 },						/* 66 */
	{ 0, 0x1A5 },						/* 67 */
	{ 0, 0x1A6 },						/* 68 */
	{ 0, 0xD3 },						/* 69 */
	{ 0, 0x3B },						/* 70 */
	{ 1, 0x225 },						/* 71 */
	{ 0, 0x2D },						/* 72 */
	{ 0, MOVE_STAND },					/* 73 */
	{ 0, MOVE_GUARD },					/* 74 */
	{ 0, MOVE_GUARD_LOW },				/* 75 */
	{ 0, 0x3C },						/* 76 */
	{ 1, MOVE_EDGE_FALL },				/* 77 */
	{ 1, MOVE_EDGE_FALL_END },			/* 78 */
	{ 1, 0x1FF },						/* 79 */
	{ 1, 0x200 },						/* 80 */
	{ 1, 0x217 },						/* 81 */
	{ 1, 0x218 },						/* 82 */
	{ 1, 0x20D },						/* 83 */
	{ 1, 0x20E },						/* 84 */
	{ 1, 0x1E2 },						/* 85 */
	{ 1, 0x1E3 },						/* 86 */
	{ 1, 0x1E4 },						/* 87 */
	{ 1, 0x1E5 },						/* 88 */
	{ 1, 0x1CB },						/* 89 */
	{ 1, 0x1CC },						/* 90 */
	{ 1, 0x1CD },						/* 91 */
	{ 1, 0x1CE },						/* 92 */
	{ 1, 0x1EA },						/* 93 */
	{ 1, 0x1EB },						/* 94 */
	{ 0, 0x106 },						/* 95 */
	{ 1, 0x1FD },						/* 96 */
	{ 1, 0x208 },						/* 97 */
	{ 1, 0x203 },						/* 98 */
	{ 1, 0x204 },						/* 99 */
	{ 1, 0x205 },						/* 100 */
	{ 1, 0x206 },						/* 101 */
	{ 1, MOVE_HIT_SIDE },				/* 102 */
	{ 1, MOVE_HIT_SIDE2 },				/* 103 */
	{ 0, 0xE3 },						/* 104 */
	{ 0, 0x119 },						/* 105 */
	{ 0, MOVE_TURNED_FRONT },			/* 106 */
	{ 1, 0x219 },						/* 107 */
	{ 1, 0x21A },						/* 108 */
	{ 1, 0x21B },						/* 109 */
	{ 1, 0x21C },						/* 110 */
	{ 1, 0x21D },						/* 111 */
	{ 1, 0x21E },						/* 112 */
	{ 1, 0x1D5 },						/* 113 */
	{ 1, 0x1D6 },						/* 114 */
	{ 1, 0x209 },						/* 115 */
	{ 1, 0x20A },						/* 116 */
	{ 0, 0x15E },						/* 117 */
	{ 0, 0x15F },						/* 118 */
	{ 0, 0x160 },						/* 119 */
	{ 0, 0x161 },						/* 120 */
	{ 1, 0x1F5 },						/* 121 */
	{ 1, 0x1F6 },						/* 122 */
	{ 1, 0x1F7 },						/* 123 */
	{ 1, 0x1F8 },						/* 124 */
	{ 0, 0x164 },						/* 125 */
	{ 0, 0x165 },						/* 126 */
	{ 0, 0x166 },						/* 127 */
	{ 0, 0x167 },						/* 128 */
	{ 0, 0x104 },						/* 129 */
	{ 0, 0x105 },						/* 130 */
	{ 0, 0x106 },						/* 131 */
	{ 0, 0x107 },						/* 132 */
	{ 0, 0x16A },						/* 133 */
	{ 0, 0x16B },						/* 134 */
	{ 0, 0x16C },						/* 135 */
	{ 0, 0x16D },						/* 136 */
	{ 0, 0x170 },						/* 137 */
	{ 0, 0x171 },						/* 138 */
	{ 0, 0x172 },						/* 139 */
	{ 0, 0x173 },						/* 140 */
	{ 0, 0x176 },						/* 141 */
	{ 0, 0x177 },						/* 142 */
	{ 0, 0x178 },						/* 143 */
	{ 0, 0x179 },						/* 144 */
	{ 0, 0x17C },						/* 145 */
	{ 0, 0x17D },						/* 146 */
	{ 0, 0x17E },						/* 147 */
	{ 0, 0x17F },						/* 148 */
	{ 1, 0x1DA },						/* 149 */
	{ 0, 0x3E },						/* 150 */
	{ 0, 0xE1 },						/* 151 */
	{ 0, 0xE6 },						/* 152 */
	{ 0, 0xE8 },						/* 153 */
	{ 1, 0x226 },						/* 154 */
	{ 1, 0x20B },						/* 155 */
	{ 1, 0x227 },						/* 156 */
	{ 1, 0x1D7 },						/* 157 */
	{ 1, 0x1D8 },						/* 158 */
	{ 1, 0x1D9 },						/* 159 */
} ;
