/* The parts of the players' bodies: which can be hit, and which hit. */

#include "types.h"
#include "sega.h"
#include "chr_id.h"
#include "gamenow.h"
#include "player.h"
#include "movedata.h"
#include "matrix.h"
#include "chrtbl.h"
#include "joint.h"
#include "plcall.h"
#include "plfly.h"
#include "plwork.h"
#include "model.h"
#include "plpos.h"
#include "plbody.h"
#include "motion.h"

#define PART_END	0xFF

/* the sets of parts that are the same for every character */
#define BODY_PART_GETUP_LOW		1		/* in the low attack made while getting up */
#define BODY_PART_REEL_HEAD		60		/* the head's ball is bigger and off to one side */
#define BODY_PART_LIE			63		/* one capsule: on the back */
#define BODY_PART_LIE_FACE		64		/* and on the face */

/* the reel that needs BODY_PART_REEL_HEAD, mostly from middle hits, and the same for the other side */
#define MOVE_REEL_HEAD		0x38
#define MOVE_REEL_HEAD2		0x39

/* plmove.c's. pose_stand_ck's own result is a Uint8, so plmove.h isn't included */
extern Sint32 pose_stand_ck( Sint32 pl ) ;
extern Uint8 pl_cond_ck( Sint32 pl, Sint32 no ) ;


/* pairs that nothing reads */
Uint16 unk_0C16EE80[9][2] = { { 2, 10 }, { 5, 10 }, { 25, 6 }, { 7, 9 }, { 8, 8 }, { 2, 54 }, { 9, 6 }, { 2, 6 }, { 2, 8 } } ;

/* the set of parts of each character, by what it is doing */
Sint8 stand_part[] = { 28, 29, 30, 29, 31, 32, 33, 35, 34, 34, 28, 57, 35, 32, 28, 32, 28, 34 } ;
Sint8 act_part[] = { 36, 37, 38, 37, 39, 40, 41, 43, 42, 42, 36, 58, 43, 40, 36, 40, 36, 42 } ;
Sint8 getup_part[] = { 44, 45, 46, 45, 47, 48, 49, 51, 50, 50, 44, 59, 51, 48, 44, 48, 44, 50 } ;
Sint8 crouch_part[] = { 53, 53, 53, 53, 53, 53, 53, 53, 53, 53, 53, 53, 53, 53, 53, 53, 53, 53 } ;
/* three more such tables, of other numbers, that nothing reads */
Uint16 unk_0C16EEEC[3][18] = {
	{ 0, 1, 2, 1, 14, 3, 4, 6, 5, 5, 0, 40, 6, 3, 0, 3, 0, 5 },
	{ 7, 8, 9, 8, 15, 10, 11, 13, 12, 12, 7, 41, 13, 10, 7, 10, 7, 12 },
	{ 16, 17, 18, 17, 19, 20, 21, 23, 22, 23, 16, 42, 23, 20, 16, 20, 16, 23 },
} ;

/* the sets: a bone (BONE_), the kind of part there and which of its shapes, to the end */
static Uint8 body_part_0[] = {
	PART_END
} ;
static Uint8 body_part_1[] = {
	1, PART_BALL, 1,	4, PART_CAPSULE, 20,	6, PART_CAPSULE, 21,	7, PART_CAPSULE, 22,
	8, PART_CAPSULE, 19,	10, PART_CAPSULE, 20,	12, PART_CAPSULE, 21,	13, PART_CAPSULE, 22,
	14, PART_CAPSULE, 19,	0, PART_CAPSULE, 23,	2, PART_BALL, 10,
	PART_END
} ;
static Uint8 body_part_2[] = {
	0, PART_CAPSULE, 23,	2, PART_BALL, 2,	1, PART_BALL, 1,	4, PART_CAPSULE, 4,
	6, PART_CAPSULE, 6,	7, PART_CAPSULE, 7,	8, PART_CAPSULE, 8,	10, PART_CAPSULE, 4,
	12, PART_CAPSULE, 6,	13, PART_CAPSULE, 7,	14, PART_CAPSULE, 8,
	PART_END
} ;
static Uint8 body_part_3[] = {
	0, PART_CAPSULE, 23,	2, PART_BALL, 2,	1, PART_BALL, 1,	3, PART_BALL, 3,
	4, PART_BALL, 4,	5, PART_BALL, 5,	6, PART_BALL, 6,	7, PART_BALL, 7,
	8, PART_BALL, 8,	9, PART_BALL, 3,	10, PART_BALL, 4,	11, PART_BALL, 5,
	12, PART_BALL, 6,	13, PART_BALL, 7,	14, PART_BALL, 8,
	PART_END
} ;
static Uint8 body_part_4[] = {
	0, PART_BALL, 0,	1, PART_BALL, 1,	2, PART_BALL, 2,	4, PART_CAPSULE, 4,
	5, PART_BALL, 5,	6, PART_CAPSULE, 6,	7, PART_CAPSULE, 7,	8, PART_CAPSULE, 8,
	10, PART_CAPSULE, 4,	11, PART_BALL, 5,	12, PART_CAPSULE, 6,	13, PART_CAPSULE, 7,
	14, PART_CAPSULE, 8,
	PART_END
} ;
static Uint8 body_part_5[] = {
	0, PART_CAPSULE, 23,	2, PART_BALL, 2,	1, PART_BALL, 1,	4, PART_CAPSULE, 4,
	6, PART_CAPSULE, 6,	7, PART_CAPSULE, 7,	8, PART_CAPSULE, 8,	10, PART_CAPSULE, 4,
	12, PART_CAPSULE, 6,	13, PART_CAPSULE, 7,	14, PART_CAPSULE, 8,
	PART_END
} ;
static Uint8 body_part_25[] = {
	0, PART_CAPSULE, 23,	2, PART_BALL, 2,	1, PART_BALL, 1,	4, PART_CAPSULE, 4,
	6, PART_CAPSULE, 6,	7, PART_CAPSULE, 7,	8, PART_CAPSULE, 8,	10, PART_CAPSULE, 4,
	12, PART_CAPSULE, 6,	13, PART_CAPSULE, 7,	14, PART_CAPSULE, 8,
	PART_END
} ;
static Uint8 body_part_54[] = {
	0, PART_CAPSULE, 23,	2, PART_BALL, 2,	1, PART_BALL, 1,	4, PART_CAPSULE, 4,
	6, PART_CAPSULE, 6,	7, PART_CAPSULE, 7,	8, PART_CAPSULE, 8,	10, PART_CAPSULE, 4,
	12, PART_CAPSULE, 6,	13, PART_CAPSULE, 7,	14, PART_CAPSULE, 8,
	PART_END
} ;
static Uint8 body_part_6[] = {
	0, PART_CAPSULE, 23,	2, PART_BALL, 2,	1, PART_BALL, 1,	4, PART_CAPSULE, 4,
	6, PART_CAPSULE, 6,	7, PART_CAPSULE, 7,	8, PART_CAPSULE, 8,	10, PART_CAPSULE, 4,
	12, PART_CAPSULE, 6,	13, PART_CAPSULE, 7,	14, PART_CAPSULE, 8,
	PART_END
} ;
static Uint8 body_part_7[] = {
	0, PART_CAPSULE, 23,	2, PART_BALL, 2,	1, PART_BALL, 1,	4, PART_CAPSULE, 4,
	6, PART_CAPSULE, 6,	7, PART_CAPSULE, 7,	8, PART_CAPSULE, 8,	10, PART_CAPSULE, 4,
	12, PART_CAPSULE, 6,	13, PART_CAPSULE, 7,	14, PART_CAPSULE, 8,
	PART_END
} ;
static Uint8 body_part_8[] = {
	0, PART_CAPSULE, 23,	2, PART_BALL, 2,	1, PART_BALL, 1,	4, PART_CAPSULE, 4,
	6, PART_CAPSULE, 6,	7, PART_CAPSULE, 7,	8, PART_CAPSULE, 8,	10, PART_CAPSULE, 4,
	12, PART_CAPSULE, 6,	13, PART_CAPSULE, 7,	14, PART_CAPSULE, 8,
	PART_END
} ;
static Uint8 body_part_9[] = {
	0, PART_CAPSULE, 23,	2, PART_BALL, 2,	1, PART_BALL, 1,	4, PART_CAPSULE, 4,
	6, PART_CAPSULE, 6,	7, PART_CAPSULE, 7,	8, PART_CAPSULE, 8,	10, PART_CAPSULE, 4,
	12, PART_CAPSULE, 6,	13, PART_CAPSULE, 7,	14, PART_CAPSULE, 8,
	PART_END
} ;
static Uint8 body_part_10[] = {
	0, PART_CAPSULE, 23,	2, PART_BALL, 2,	1, PART_BALL, 1,	4, PART_CAPSULE, 4,
	6, PART_CAPSULE, 6,	7, PART_CAPSULE, 7,	8, PART_CAPSULE, 8,	10, PART_CAPSULE, 4,
	12, PART_CAPSULE, 6,	13, PART_CAPSULE, 7,	14, PART_CAPSULE, 8,
	PART_END
} ;
static Uint8 body_part_11[] = {
	2, PART_BALL, 2,	3, PART_BALL, 3,	6, PART_CAPSULE, 6,	7, PART_CAPSULE, 7,
	9, PART_BALL, 3,	12, PART_CAPSULE, 6,	13, PART_CAPSULE, 7,
	PART_END
} ;
static Uint8 body_part_12[] = {
	2, PART_BALL, 2,	3, PART_BALL, 3,	6, PART_CAPSULE, 6,	7, PART_CAPSULE, 7,
	9, PART_BALL, 3,	12, PART_CAPSULE, 6,	13, PART_CAPSULE, 7,
	PART_END
} ;
static Uint8 body_part_13[] = {
	1, PART_BALL, 1,	6, PART_CAPSULE, 21,	7, PART_CAPSULE, 22,	10, PART_CAPSULE, 20,
	12, PART_CAPSULE, 21,	13, PART_CAPSULE, 22,	14, PART_CAPSULE, 19,	0, PART_CAPSULE, 23,
	2, PART_BALL, 2,
	PART_END
} ;
static Uint8 body_part_26[] = {
	2, PART_BALL, 2,	3, PART_BALL, 3,	6, PART_CAPSULE, 6,	7, PART_CAPSULE, 7,
	9, PART_BALL, 3,	12, PART_CAPSULE, 6,	13, PART_CAPSULE, 7,
	PART_END
} ;
static Uint8 body_part_55[] = {
	2, PART_BALL, 2,	3, PART_BALL, 3,	6, PART_CAPSULE, 6,	7, PART_CAPSULE, 7,
	9, PART_BALL, 3,	12, PART_CAPSULE, 6,	13, PART_CAPSULE, 7,
	PART_END
} ;
static Uint8 body_part_14[] = {
	2, PART_BALL, 2,	3, PART_BALL, 3,	6, PART_CAPSULE, 6,	7, PART_CAPSULE, 7,
	9, PART_BALL, 3,	12, PART_CAPSULE, 6,	13, PART_CAPSULE, 7,
	PART_END
} ;
static Uint8 body_part_15[] = {
	2, PART_BALL, 2,	3, PART_BALL, 3,	6, PART_CAPSULE, 6,	7, PART_CAPSULE, 7,
	9, PART_BALL, 3,	12, PART_CAPSULE, 6,	13, PART_CAPSULE, 7,
	PART_END
} ;
static Uint8 body_part_16[] = {
	2, PART_BALL, 2,	3, PART_BALL, 3,	6, PART_CAPSULE, 6,	7, PART_CAPSULE, 7,
	9, PART_BALL, 3,	12, PART_CAPSULE, 6,	13, PART_CAPSULE, 7,
	PART_END
} ;
static Uint8 body_part_17[] = {
	2, PART_BALL, 2,	3, PART_BALL, 3,	6, PART_CAPSULE, 6,	7, PART_CAPSULE, 7,
	9, PART_BALL, 3,	12, PART_CAPSULE, 6,	13, PART_CAPSULE, 7,
	PART_END
} ;
static Uint8 body_part_18[] = {
	0, PART_CAPSULE, 23,	1, PART_BALL, 1,	4, PART_CAPSULE, 4,	5, PART_BALL, 5,
	8, PART_CAPSULE, 8,	10, PART_CAPSULE, 4,	11, PART_BALL, 5,	14, PART_CAPSULE, 8,
	PART_END
} ;
static Uint8 body_part_19[] = {
	0, PART_CAPSULE, 23,	2, PART_BALL, 2,	1, PART_BALL, 1,	4, PART_CAPSULE, 4,
	5, PART_BALL, 5,	8, PART_CAPSULE, 8,	10, PART_CAPSULE, 4,	11, PART_BALL, 5,
	14, PART_CAPSULE, 8,
	PART_END
} ;
static Uint8 body_part_20[] = {
	0, PART_CAPSULE, 23,	1, PART_BALL, 1,	4, PART_CAPSULE, 4,	5, PART_BALL, 5,
	8, PART_CAPSULE, 8,	10, PART_CAPSULE, 4,	11, PART_BALL, 5,	14, PART_CAPSULE, 8,
	PART_END
} ;
static Uint8 body_part_27[] = {
	0, PART_CAPSULE, 23,	2, PART_BALL, 2,	1, PART_BALL, 1,	10, PART_CAPSULE, 4,
	11, PART_BALL, 5,	14, PART_CAPSULE, 8,	12, PART_CAPSULE, 6,	13, PART_CAPSULE, 7,
	PART_END
} ;
static Uint8 body_part_56[] = {
	0, PART_CAPSULE, 23,	2, PART_BALL, 2,	1, PART_BALL, 1,	4, PART_CAPSULE, 4,
	5, PART_BALL, 5,	8, PART_CAPSULE, 8,	10, PART_CAPSULE, 4,	11, PART_BALL, 5,
	14, PART_CAPSULE, 8,
	PART_END
} ;
static Uint8 body_part_21[] = {
	0, PART_CAPSULE, 23,	1, PART_BALL, 1,	8, PART_CAPSULE, 8,	10, PART_CAPSULE, 4,
	11, PART_BALL, 5,	14, PART_CAPSULE, 8,
	PART_END
} ;
static Uint8 body_part_22[] = {
	0, PART_CAPSULE, 23,	1, PART_BALL, 1,	4, PART_CAPSULE, 4,	5, PART_BALL, 5,
	8, PART_CAPSULE, 8,	10, PART_CAPSULE, 4,	11, PART_BALL, 5,	14, PART_CAPSULE, 8,
	PART_END
} ;
static Uint8 body_part_23[] = {
	0, PART_CAPSULE, 23,	1, PART_BALL, 1,	4, PART_CAPSULE, 4,	5, PART_BALL, 5,
	8, PART_CAPSULE, 8,	10, PART_CAPSULE, 4,	11, PART_BALL, 5,	14, PART_CAPSULE, 8,
	PART_END
} ;
static Uint8 body_part_24[] = {
	0, PART_CAPSULE, 23,	1, PART_BALL, 1,	4, PART_CAPSULE, 4,	5, PART_BALL, 5,
	8, PART_CAPSULE, 8,	10, PART_CAPSULE, 4,	11, PART_BALL, 5,	14, PART_CAPSULE, 8,
	PART_END
} ;
static Uint8 body_part_28[] = {
	0, PART_CAPSULE, 16,	1, PART_BALL, 1,	2, PART_CAPSULE, 17,	7, PART_CAPSULE, 18,
	13, PART_CAPSULE, 18,
	PART_END
} ;
static Uint8 body_part_30[] = {
	0, PART_CAPSULE, 16,	1, PART_BALL, 1,	2, PART_CAPSULE, 17,	7, PART_CAPSULE, 18,
	13, PART_CAPSULE, 18,
	PART_END
} ;
static Uint8 body_part_31[] = {
	1, PART_BALL, 1,	0, PART_CAPSULE, 16,	2, PART_CAPSULE, 17,	7, PART_CAPSULE, 18,
	13, PART_CAPSULE, 18,
	PART_END
} ;
static Uint8 body_part_57[] = {
	1, PART_BALL, 1,	0, PART_CAPSULE, 16,	2, PART_CAPSULE, 17,	7, PART_CAPSULE, 18,
	13, PART_CAPSULE, 18,
	PART_END
} ;
static Uint8 body_part_32[] = {
	1, PART_BALL, 1,	0, PART_CAPSULE, 16,	2, PART_CAPSULE, 17,	7, PART_CAPSULE, 18,
	13, PART_CAPSULE, 18,
	PART_END
} ;
static Uint8 body_part_33[] = {
	1, PART_BALL, 1,	0, PART_CAPSULE, 16,	2, PART_CAPSULE, 17,	7, PART_CAPSULE, 18,
	13, PART_CAPSULE, 18,
	PART_END
} ;
static Uint8 body_part_34[] = {
	0, PART_CAPSULE, 16,	1, PART_BALL, 1,	2, PART_CAPSULE, 17,	7, PART_CAPSULE, 18,
	13, PART_CAPSULE, 18,
	PART_END
} ;
static Uint8 body_part_35[] = {
	0, PART_CAPSULE, 16,	1, PART_BALL, 1,	2, PART_CAPSULE, 17,	7, PART_CAPSULE, 18,
	13, PART_CAPSULE, 18,
	PART_END
} ;
static Uint8 body_part_29[] = {
	0, PART_CAPSULE, 16,	1, PART_BALL, 1,	2, PART_CAPSULE, 17,	7, PART_CAPSULE, 18,
	13, PART_CAPSULE, 18,
	PART_END
} ;
static Uint8 body_part_36[] = {
	1, PART_BALL, 1,	4, PART_CAPSULE, 20,	6, PART_CAPSULE, 21,	7, PART_CAPSULE, 22,
	8, PART_CAPSULE, 19,	10, PART_CAPSULE, 20,	12, PART_CAPSULE, 21,	13, PART_CAPSULE, 22,
	14, PART_CAPSULE, 19,	0, PART_CAPSULE, 23,	2, PART_BALL, 2,
	PART_END
} ;
static Uint8 body_part_37[] = {
	1, PART_BALL, 1,	4, PART_CAPSULE, 20,	6, PART_CAPSULE, 21,	7, PART_CAPSULE, 22,
	8, PART_CAPSULE, 19,	10, PART_CAPSULE, 20,	12, PART_CAPSULE, 21,	13, PART_CAPSULE, 22,
	14, PART_CAPSULE, 19,	0, PART_CAPSULE, 23,	2, PART_BALL, 2,
	PART_END
} ;
static Uint8 body_part_38[] = {
	1, PART_BALL, 1,	4, PART_CAPSULE, 20,	6, PART_CAPSULE, 21,	7, PART_CAPSULE, 22,
	8, PART_CAPSULE, 19,	10, PART_CAPSULE, 20,	12, PART_CAPSULE, 21,	13, PART_CAPSULE, 22,
	14, PART_CAPSULE, 19,	0, PART_CAPSULE, 23,	2, PART_BALL, 2,
	PART_END
} ;
static Uint8 body_part_39[] = {
	1, PART_BALL, 1,	4, PART_CAPSULE, 20,	6, PART_CAPSULE, 21,	7, PART_CAPSULE, 22,
	8, PART_CAPSULE, 19,	10, PART_CAPSULE, 20,	12, PART_CAPSULE, 21,	13, PART_CAPSULE, 22,
	14, PART_CAPSULE, 19,	0, PART_CAPSULE, 23,	2, PART_BALL, 2,
	PART_END
} ;
static Uint8 body_part_58[] = {
	1, PART_BALL, 1,	4, PART_CAPSULE, 20,	6, PART_CAPSULE, 21,	7, PART_CAPSULE, 22,
	8, PART_CAPSULE, 19,	10, PART_CAPSULE, 20,	12, PART_CAPSULE, 21,	13, PART_CAPSULE, 22,
	14, PART_CAPSULE, 19,	0, PART_CAPSULE, 23,	2, PART_BALL, 2,
	PART_END
} ;
static Uint8 body_part_40[] = {
	1, PART_BALL, 1,	4, PART_CAPSULE, 20,	6, PART_CAPSULE, 21,	7, PART_CAPSULE, 22,
	8, PART_CAPSULE, 19,	10, PART_CAPSULE, 20,	12, PART_CAPSULE, 21,	13, PART_CAPSULE, 22,
	14, PART_CAPSULE, 19,	0, PART_CAPSULE, 23,	2, PART_BALL, 2,
	PART_END
} ;
static Uint8 body_part_41[] = {
	1, PART_BALL, 1,	4, PART_CAPSULE, 20,	6, PART_CAPSULE, 21,	7, PART_CAPSULE, 22,
	8, PART_CAPSULE, 19,	10, PART_CAPSULE, 20,	12, PART_CAPSULE, 21,	13, PART_CAPSULE, 22,
	14, PART_CAPSULE, 19,	0, PART_CAPSULE, 23,	2, PART_BALL, 2,
	PART_END
} ;
static Uint8 body_part_42[] = {
	1, PART_BALL, 1,	4, PART_CAPSULE, 20,	6, PART_CAPSULE, 21,	7, PART_CAPSULE, 22,
	8, PART_CAPSULE, 19,	10, PART_CAPSULE, 20,	12, PART_CAPSULE, 21,	13, PART_CAPSULE, 22,
	14, PART_CAPSULE, 19,	0, PART_CAPSULE, 23,	2, PART_BALL, 2,
	PART_END
} ;
static Uint8 body_part_43[] = {
	1, PART_BALL, 1,	4, PART_CAPSULE, 20,	6, PART_CAPSULE, 21,	7, PART_CAPSULE, 22,
	8, PART_CAPSULE, 19,	10, PART_CAPSULE, 20,	12, PART_CAPSULE, 21,	13, PART_CAPSULE, 22,
	14, PART_CAPSULE, 19,	0, PART_CAPSULE, 23,	2, PART_BALL, 2,
	PART_END
} ;
static Uint8 body_part_44[] = {
	0, PART_CAPSULE, 23,	2, PART_BALL, 2,	1, PART_BALL, 1,	6, PART_CAPSULE, 6,
	7, PART_CAPSULE, 7,	12, PART_CAPSULE, 6,	13, PART_CAPSULE, 7,
	PART_END
} ;
static Uint8 body_part_46[] = {
	0, PART_CAPSULE, 23,	2, PART_BALL, 2,	1, PART_BALL, 1,	6, PART_CAPSULE, 6,
	7, PART_CAPSULE, 7,	12, PART_CAPSULE, 6,	13, PART_CAPSULE, 7,
	PART_END
} ;
static Uint8 body_part_47[] = {
	0, PART_CAPSULE, 23,	2, PART_BALL, 2,	1, PART_BALL, 1,	6, PART_CAPSULE, 6,
	7, PART_CAPSULE, 7,	12, PART_CAPSULE, 6,	13, PART_CAPSULE, 7,
	PART_END
} ;
static Uint8 body_part_59[] = {
	0, PART_BALL, 0,	1, PART_BALL, 1,	2, PART_BALL, 2,	7, PART_CAPSULE, 18,
	13, PART_CAPSULE, 18,
	PART_END
} ;
static Uint8 body_part_48[] = {
	0, PART_CAPSULE, 23,	2, PART_BALL, 2,	1, PART_BALL, 1,	6, PART_CAPSULE, 6,
	7, PART_CAPSULE, 7,	12, PART_CAPSULE, 6,	13, PART_CAPSULE, 7,
	PART_END
} ;
static Uint8 body_part_49[] = {
	0, PART_CAPSULE, 23,	2, PART_BALL, 2,	1, PART_BALL, 1,	6, PART_CAPSULE, 6,
	7, PART_CAPSULE, 7,	12, PART_CAPSULE, 6,	13, PART_CAPSULE, 7,
	PART_END
} ;
static Uint8 body_part_50[] = {
	0, PART_CAPSULE, 23,	2, PART_BALL, 2,	1, PART_BALL, 1,	6, PART_CAPSULE, 6,
	7, PART_CAPSULE, 7,	12, PART_CAPSULE, 6,	13, PART_CAPSULE, 7,
	PART_END
} ;
static Uint8 body_part_51[] = {
	0, PART_CAPSULE, 23,	2, PART_BALL, 2,	1, PART_BALL, 1,	6, PART_CAPSULE, 6,
	7, PART_CAPSULE, 7,	12, PART_CAPSULE, 6,	13, PART_CAPSULE, 7,
	PART_END
} ;
static Uint8 body_part_45[] = {
	0, PART_CAPSULE, 23,	2, PART_BALL, 2,	1, PART_BALL, 1,	6, PART_CAPSULE, 6,
	7, PART_CAPSULE, 7,	12, PART_CAPSULE, 6,	13, PART_CAPSULE, 7,
	PART_END
} ;
static Uint8 body_part_52[] = {
	2, PART_CAPSULE, 15,
	PART_END
} ;
static Uint8 body_part_53[] = {
	2, PART_CAPSULE, 25,
	PART_END
} ;
static Uint8 body_part_60[] = {
	1, PART_BALL, 9,	4, PART_CAPSULE, 20,	6, PART_CAPSULE, 21,	7, PART_CAPSULE, 22,
	8, PART_CAPSULE, 19,	10, PART_CAPSULE, 20,	12, PART_CAPSULE, 21,	13, PART_CAPSULE, 22,
	14, PART_CAPSULE, 19,	0, PART_CAPSULE, 23,	2, PART_BALL, 2,
	PART_END
} ;
static Uint8 body_part_61[] = {
	15, PART_CAPSULE, 26,
	PART_END
} ;
static Uint8 body_part_65[] = {
	15, PART_CAPSULE, 30,	3, PART_BALL, 3,	7, PART_BALL, 7,	9, PART_BALL, 3,
	13, PART_BALL, 7,
	PART_END
} ;
static Uint8 body_part_62[] = {
	15, PART_CAPSULE, 27,
	PART_END
} ;
static Uint8 body_part_63[] = {
	15, PART_CAPSULE, 28,
	PART_END
} ;
static Uint8 body_part_64[] = {
	15, PART_CAPSULE, 29,
	PART_END
} ;
static Uint8 body_part_66[] = {
	1, PART_BALL, 12,	4, PART_CAPSULE, 20,	6, PART_CAPSULE, 21,	7, PART_CAPSULE, 22,
	8, PART_CAPSULE, 19,	10, PART_CAPSULE, 20,	12, PART_CAPSULE, 21,	13, PART_CAPSULE, 22,
	14, PART_CAPSULE, 19,	0, PART_CAPSULE, 23,	2, PART_BALL, 2,
	PART_END
} ;

static Uint8 *body_part_tbl[] = {
	body_part_0, body_part_1, body_part_2, body_part_3, body_part_4,
	body_part_5, body_part_6, body_part_7, body_part_8, body_part_9,
	body_part_10, body_part_11, body_part_12, body_part_13, body_part_14,
	body_part_15, body_part_16, body_part_17, body_part_18, body_part_19,
	body_part_20, body_part_21, body_part_22, body_part_23, body_part_24,
	body_part_25, body_part_26, body_part_27, body_part_28, body_part_29,
	body_part_30, body_part_31, body_part_32, body_part_33, body_part_34,
	body_part_35, body_part_36, body_part_37, body_part_38, body_part_39,
	body_part_40, body_part_41, body_part_42, body_part_43, body_part_44,
	body_part_45, body_part_46, body_part_47, body_part_48, body_part_49,
	body_part_50, body_part_51, body_part_52, body_part_53, body_part_54,
	body_part_55, body_part_56, body_part_57, body_part_58, body_part_59,
	body_part_60, body_part_61, body_part_62, body_part_63, body_part_64,
	body_part_65, body_part_66,
} ;

/* the parts that push the bodies apart, by the move: 0 on the chest, 1 on the head, 2 on the waist, and 3 on the
   waist but upright */
static Uint8 touch_part_0[] = {
	3, PART_CAPSULE, 3,	1, PART_CAPSULE, 0,
	PART_END
} ;
static Uint8 touch_part_5[] = {
	3, PART_CAPSULE, 3,	1, PART_CAPSULE, 1,
	PART_END
} ;
static Uint8 touch_part_2[] = {
	3, PART_CAPSULE, 6,
	PART_END
} ;
static Uint8 touch_part_3[] = {
	2, PART_BALL, 4,	0, PART_BALL, 5,	1, PART_BALL, 3,
	PART_END
} ;
static Uint8 touch_part_4[] = {
	2, PART_BALL, 6,	0, PART_BALL, 7,	1, PART_BALL, 3,
	PART_END
} ;
static Uint8 touch_part_1[] = {
	3, PART_CAPSULE, 3,
	PART_END
} ;
static Uint8 touch_part_6[] = {
	3, PART_CAPSULE, 4,
	PART_END
} ;
static Uint8 touch_part_9[] = {
	3, PART_CAPSULE, 7,
	PART_END
} ;
static Uint8 touch_part_10[] = {
	3, PART_CAPSULE, 8,
	PART_END
} ;
static Uint8 touch_part_8[] = {
	3, PART_CAPSULE, 5,
	PART_END
} ;
static Uint8 touch_part_7[] = {
	PART_END
} ;

static Uint8 *touch_part_tbl[] = {
	touch_part_0, touch_part_1, touch_part_2, touch_part_3, touch_part_4,
	touch_part_5, touch_part_6, touch_part_7, touch_part_8, touch_part_9,
	touch_part_10,
} ;

#pragma inline( body_shape_set )
#pragma inline( touch_shape_set )

#define VEC_ADD( v, a ) { \
	( v )->x += ( a )->x ; \
	( v )->y += ( a )->y ; \
	( v )->z += ( a )->z ; \
}

/* (not used) */
void unk_0C077F6C( void )
{
}

/* the parts that can be hit, by what the player is doing */
void body_part_init( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;

	if( p->act == ACT_STAND ) {
		body_part_set( pl, stand_part[p->chr] ) ;
	} else if( p->act == ACT_DOWN ) {
		if( p->face_down == 0 ) body_part_set( pl, BODY_PART_LIE ) ;
		else body_part_set( pl, BODY_PART_LIE_FACE ) ;
	} else if( p->act == ACT_OTHER && p->move >= MOVE_GETUP_TOP && p->move <= MOVE_GETUP_END ) {
		body_part_set( pl, getup_part[p->chr] ) ;
	} else if( p->act == ACT_HIT ) {
		if( pose_stand_ck( pl ) == 0 ) body_part_set( pl, crouch_part[p->chr] ) ;
		else body_part_set( pl, act_part[p->chr] ) ;
	} else if( p->act == ACT_HOLD && p->move >= MOVE_HOLD_TOP && p->move <= MOVE_HOLD_TURNED2 ) {
		body_part_set( pl, stand_part[p->chr] ) ;
	} else if( p->act == ACT_STUN && ( p->move == MOVE_REEL_HEAD || p->move == MOVE_REEL_HEAD2 ) ) {
		body_part_set( pl, BODY_PART_REEL_HEAD ) ;
	} else if( p->act == ACT_ATT && p->move == MOVE_GETUP_ATT_LOW ) {
		body_part_set( pl, BODY_PART_GETUP_LOW ) ;
	} else {
		body_part_set( pl, act_part[p->chr] ) ;
	}
	touch_part_on[pl] = 0 ;
}

/* the parts that hit, of the attack's class */
void att_part_set( Sint32 pl, Uint16 no )
{
	PART *part ;
	PART *q ;
	Uint8 **tbl ;
	Uint8 *list ;
	Sint32 i = 0 ;

	part = att_part[pl] ;
	q = part ;
	for( ; i < ATT_PART_MAX ; i++, q++ ) {
		q->type = 0 ;
		q->shape = 0 ;
	}
	tbl = slot_get( pl, MD_PART ) ;
	list = tbl[no] ;
	while( *list != PART_END ) {
		i = *list++ ;
		q = part + i ;
		q->type = *list++ ;
		q->shape = *list++ ;
	}
}

/* the parts that can be hit */
void body_part_set( Sint32 pl, Uint16 no )
{
	PART *part ;
	PART *q ;
	Uint8 *list ;
	Sint32 i = 0 ;

	if( no == 0 ) body_part_none[pl] = 1 ;
	else body_part_none[pl] = 0 ;
	part = body_part[pl] ;
	q = part ;
	for( ; i < BODY_PART_MAX ; i++, q++ ) {
		q->type = 0 ;
		q->shape = 0 ;
	}
	list = body_part_tbl[no] ;
	while( *list != PART_END ) {
		i = *list++ ;
		q = part + i ;
		q->type = *list++ ;
		q->shape = *list++ ;
	}
}

/* where a player's bones are, and what is on them */
void bone_pos_set( Sint32 pl )
{
	MATRIX *m ;
	VECTOR *pos ;
	Sint32 i ;

	if( body_shift_on[pl] != 0 ) if( game_hold == 0 && fight_stat != FS_REPLAY ) {
		VEC_ADD( &pl_info[pl], &body_shift[pl] ) ;
		VEC_ADD( &body_front[pl], &body_shift[pl] ) ;
		VEC_ADD( &body_up[pl], &body_shift[pl] ) ;
		for( i = 0, m = bone_mtx[pl] ; i < BONE_POS_MAX ; i++, m++ ) {
			VEC_ADD( &m->axis.pos, &body_shift[pl] ) ;
		}
		body_shift_on[pl] = 0 ;
	}
	for( i = 0, m = bone_mtx[pl] ; i < BONE_MAX ; i++, m++ ) {
		mtx_load_d( m ) ;
		pos = BONE_POS( pl, i ) ;
		nlGetTranslate( pos ) ;
		if( game_hold == 0 ) {
			bone_move[pl][i][1] = bone_move[pl][i][0] ;
			bone_move[pl][i][0] = *BONE_POS( pl, i ) ;
			bone_shape_set( pl, i ) ;
		}
	}
}

/* the points in front of a player's waist and above it, by the current matrix */
void pl_pos_calc( Sint32 pl )
{
	VECTOR *pos = &body_front[pl] ;
	Float zero = 0.0F ;

	vec_calc_xyz( zero, zero, 1.0F, pos ) ;
	pos = &body_up[pl] ;
	vec_calc_xyz( zero, 1.0F, zero, pos ) ;
}

/* the shapes on a bone: a motion played the other way round has those of the bone on the other side */
Sint32 bone_shape_set( Sint32 pl, Sint32 bone )
{
	Sint32 part ;

	if( bone > BONE_ARM && bone != BONE_EYE ) shape_flip[pl] = 1 ;
	else shape_flip[pl] = 0 ;
	if( move_foot[pl] == -1 ) {
		part = bone_swap[bone] ;
		if( bone == BONE_EYE || bone < BONE_FOOT ) shape_flip[pl] = 1 ;
	} else {
		part = bone ;
	}
	if( pl_info[pl].chr != MAM && pl_info[pl].chr != WAKABASS && pl_info[pl].chr != ROLAND ) {
		att_shape_set( pl, bone, part ) ;
		body_shape_set( pl, bone, part ) ;
	}
	return 0 ;
}

/* what a part of the body hits with */
void att_shape_set( Sint32 pl, Sint32 bone, Sint32 no )
{
	PART *part = &att_part[pl][no] ;
	MD_SHAPE_REC **tbl ;
	MD_SHAPE_REC *rec ;
	Float x ;

	if( part->type == PART_BALL ) {
		tbl = slot_get( pl, MD_SHAPE ) ;
		rec = tbl[part->shape] ;
		if( shape_flip[pl] ) x = -rec->x ;
		else x = rec->x ;
		vec_calc_xyz( x, rec->y, -rec->z, &att_ball[pl][bone] ) ;
		att_ball_r[pl][bone] = rec->radius ;
	}
}

/* where a part of the body is hit */
void body_shape_set( Sint32 pl, Sint32 bone, Sint32 no )
{
	register PART *part = &body_part[pl][no] ;

	switch( part->type ) {
	case PART_BALL:
		body_ball_set( pl, bone, part->shape ) ;
		break ;
	case PART_CAPSULE:
		body_capsule_set( pl, bone, part->shape ) ;
		break ;
	}
}

void body_ball_set( Sint32 pl, Sint32 bone, Uint8 shape )
{
	MD_SHAPE_REC **tbl = slot_get( pl, MD_BODY_BALL ) ;
	MD_SHAPE_REC *rec = tbl[shape] ;
	Float x ;

	if( shape_flip[pl] ) x = -rec->x ;
	else x = rec->x ;
	vec_calc_xyz( x, rec->y, -rec->z, &body_ball[pl][bone] ) ;
	body_ball_r[pl][bone] = rec->radius ;
}

void body_capsule_set( Sint32 pl, Sint32 bone, Uint8 shape )
{
	MD_CAPSULE_REC **tbl = slot_get( pl, MD_BODY_CAPSULE ) ;
	MD_CAPSULE_REC *rec = tbl[shape] ;
	Float x, x2 ;

	if( shape_flip[pl] ) {
		x = -rec->x + 0.0F ;
		x2 = -rec->x2 + 0.0F ;
	} else {
		x = rec->x ;
		x2 = rec->x2 ;
	}
	vec_calc_xyz( x, rec->y, -rec->z, &body_capsule[pl][bone].from ) ;
	vec_calc_xyz( x2, rec->y2, -rec->z2, &body_capsule[pl][bone].to ) ;
	body_capsule_r[pl][bone] = rec->radius ;
}

/* the parts that push the other */
void touch_part_set( Sint32 pl, Uint16 no )
{
	PART *part ;
	PART *q ;
	Uint8 *list ;
	Sint32 i = 0 ;

	q = part = touch_part[pl] ;
	for( ; i < TOUCH_PART_MAX ; i++, q++ ) {
		q->type = 0 ;
		q->shape = 0 ;
	}
	list = touch_part_tbl[no] ;
	while( *list != PART_END ) {
		i = *list++ ;
		q = part + i ;
		q->type = *list++ ;
		q->shape = *list++ ;
	}
}

/* where a player pushes the other: its trunk, as it stands */
void touch_pos_set( Sint32 pl )
{
	register VECTOR *skeleton ;
	register JOINT *j ;
	VECTOR pos ;

	nlUnitMatrix() ;
	nlTranslate( pl_info[pl].x, pl_info[pl].y + waist_pos[pl].y, pl_info[pl].z ) ;
	mtx_rot_y( skel_ang[pl] ) ;
	j = joint[pl] ;
	skeleton = skeleton_tbl[pl_info[pl].chr] ;
	touch_shape_set( pl, 3 ) ;
	mtx_rot_z( j[2].z ) ;
	mtx_rot_y( j[2].y ) ;
	mtx_rot_x( j[2].x ) ;
	touch_shape_set( pl, 2 ) ;
	nlTranslate( skeleton[0].x, skeleton[0].y, skeleton[0].z ) ;
	mtx_rot_z( j[0].z ) ;
	mtx_rot_y( j[0].y ) ;
	mtx_rot_x( j[0].x ) ;
	touch_shape_set( pl, 0 ) ;
	nlTranslate( skeleton[1].x, skeleton[1].y, skeleton[1].z ) ;
	nlPushMatrix( NULL ) ;
	nlGetTranslate( &pos ) ;
	nlUnitMatrix() ;
	nlTranslateV( &pos ) ;
	touch_shape_set( pl, 1 ) ;
	DEBUG_NOP	/* forced */
	nlPopMatrix( 1 ) ;
}

void touch_shape_set( Sint32 pl, Sint32 no )
{
	PART *part = &touch_part[pl][no] ;

	switch( part->type ) {
	case PART_BALL:
		touch_ball_set( pl, no, part->shape ) ;
		break ;
	case PART_CAPSULE:
		touch_capsule_set( pl, no, part->shape ) ;
		break ;
	}
}

void touch_ball_set( Sint32 pl, Sint32 no, Uint8 shape )
{
	MD_SHAPE_REC **tbl = slot_get( pl, MD_TOUCH_BALL ) ;
	MD_SHAPE_REC *rec = tbl[shape] ;
	Float x ;

	if( move_foot[pl] == -1 ) x = -rec->x ;
	else x = rec->x ;
	vec_calc_xyz( x, rec->y, -rec->z, &touch_ball[pl][no] ) ;
	touch_ball_r[pl][no] = rec->radius * body_rate ;
}

void touch_capsule_set( Sint32 pl, Sint32 no, Uint8 shape )
{
	MD_CAPSULE_REC **tbl = slot_get( pl, MD_TOUCH_CAPSULE ) ;
	MD_CAPSULE_REC *rec = tbl[shape] ;
	Float x, x2 ;

	if( move_foot[pl] == -1 ) {
		x = -rec->x + 0.0F ;
		x2 = -rec->x2 + 0.0F ;
	} else {
		x = rec->x ;
		x2 = rec->x2 ;
	}
	vec_calc_xyz( x, rec->y, -rec->z, &touch_capsule[pl][no].from ) ;
	vec_calc_xyz( x2, rec->y2, -rec->z2, &touch_capsule[pl][no].to ) ;
	touch_capsule_r[pl][no] = rec->radius * body_rate ;
}

/* do the two bodies touch? */
Sint32 body_touch_ck( void )
{
	PART *part, *part2 ;
	Sint32 i, j ;

	touch_pos_set( 0 ) ;
	touch_pos_set( 1 ) ;
	for( i = 0, part = touch_part[0] ; i < TOUCH_PART_MAX ; i++, part++ ) {
		switch( part->type ) {
		case PART_BALL:
			part2 = touch_part[1] ;
			for( j = 0 ; j < TOUCH_PART_MAX ; j++ ) {
				if( part2->type == PART_BALL ) {
					if( ball_ball_ck( &touch_ball[0][i], touch_ball_r[0][i], &touch_ball[1][j], touch_ball_r[1][j] ) ) return 1 ;
				} else if( part2->type == PART_CAPSULE ) {
					if( capsule_ball_ck( &touch_capsule[1][j], touch_capsule_r[1][j], &touch_ball[0][i], touch_ball_r[0][i] ) ) return 1 ;
				}
				part2++ ;
			}
			break ;
		case PART_CAPSULE:
			part2 = touch_part[1] ;
			for( j = 0 ; j < TOUCH_PART_MAX ; j++ ) {
				if( part2->type == PART_BALL ) {
					if( capsule_ball_ck( &touch_capsule[0][i], touch_capsule_r[0][i], &touch_ball[1][j], touch_ball_r[1][j] ) ) return 1 ;
				} else if( part2->type == PART_CAPSULE ) {
					if( touch_capsule_ck( i, j ) ) return 1 ;
				}
				part2++ ;
			}
		}
	}
	return 0 ;
}

/* two upright shapes: near enough in height, and then on the ground */
Sint32 touch_capsule_ck( Sint32 no, Sint32 no2 )
{
	CAPSULE *a = &touch_capsule[0][no] ;
	CAPSULE *b = &touch_capsule[1][no2] ;
	VECTOR d ;
	Float y, h, len, r, r2 ;

	y = a->from.y + a->to.y - b->from.y - b->to.y ;
	y = fabs( y * 0.5F ) ;
	h = ( fabs( a->from.y - a->to.y ) + fabs( b->from.y - b->to.y ) ) * 0.5F ;
	if( y <= h ) {
		d.x = a->from.x - b->from.x ;
		d.y = 0.0F ;
		d.z = a->from.z - b->from.z ;
		len = nlScalor2( &d ) ;
		r = touch_capsule_r[0][no] + touch_capsule_r[1][no2] ;
		r2 = r * r ;
		if( len <= r2 ) {
			touch_depth = r - _builtin_sqrtf( len ) ;
			return 1 ;
		}
	}
	return 0 ;
}

/* the parts that push the other, by what the players are doing */
void touch_part_main( void )
{
	Sint32 pl ;

	for( pl = 0 ; pl < PL_MAX ; pl++ ) {
		PL_INFO *p ;
		PL_INFO *opp ;

		if( touch_part_on[pl] ) continue ;
		p = &pl_info[pl] ;
		opp = &pl_info[pl ^ 1] ;
		if( p->act == ACT_STAND ) {
			if( p->move == MOVE_STAND || p->move == MOVE_CROUCH ) touch_part_set( pl, TOUCH_STAND ) ;
			else touch_part_set( pl, TOUCH_MOVE ) ;
		} else if( p->act == ACT_HOLD || p->act == ACT_GUARD ) {
			touch_part_set( pl, TOUCH_MOVE ) ;
		} else if( p->act == ACT_JUMP ) {
			if( MOVE_LAND_CK( p->move ) || ( p->move >= MOVE_AIR_ATT_LAND && p->move <= MOVE_AIR_ATT_LAND_END ) ) touch_part_set( pl, TOUCH_MOVE ) ;
			else touch_part_set( pl, TOUCH_AIR ) ;
		} else if( p->act == ACT_ATT || p->act == ACT_AIR_ATT || p->act == ACT_THROW_TRY ) {
			if( p->fall == FALL_FLY ) touch_part_set( pl, TOUCH_AIR ) ;
			else if( p->part != PT_END || p->move_next != MOVE_NONE || opp->fall == FALL_FLY ) touch_part_set( pl, TOUCH_ATT ) ;
			else touch_part_set( pl, TOUCH_MOVE ) ;
		} else if( p->act == ACT_AIR_ATT ) {		/* never: the test above has taken it */
			if( p->fall == FALL_FLY ) touch_part_set( pl, TOUCH_AIR ) ;
			else touch_part_set( pl, TOUCH_ATT ) ;
		} else if( p->act == ACT_HIT || p->act == ACT_STUN ) {
			if( pose_stand_ck( pl ) == 1 ) touch_part_set( pl, TOUCH_REEL ) ;
			else touch_part_set( pl, TOUCH_OTHER ) ;
		} else if( p->act == ACT_DOWN_ATT && p->fall == FALL_NONE ) {
			touch_part_set( pl, TOUCH_ATT ) ;
		} else if( p->act == ACT_DOWN ) {
			touch_part_set( pl, TOUCH_LIE ) ;
		} else if( p->act == ACT_OTHER && p->move >= MOVE_GETUP_TOP && p->move <= MOVE_GETUP_END ) {		/* as the rest */
			touch_part_set( pl, TOUCH_OTHER ) ;
		} else {
			touch_part_set( pl, TOUCH_OTHER ) ;
		}
		if( p->fall == FALL_FLY && pl_cond_ck( pl, PC_AWAY ) ) touch_part_set( pl, TOUCH_OTHER ) ;
	}
}
