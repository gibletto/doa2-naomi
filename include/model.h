/* A fighter's model: its bones' matrices and positions, and the skeletons by character. */
#ifndef MODEL_H
#define MODEL_H

#include "types.h"
#include "matrix.h"

#define BONE_MAX		15
#define BONE_CHEST		0		/* the head and the arms hang from it */
#define BONE_HEAD		1
#define BONE_WAIST		2		/* the bone the others hang from */
#define BONE_FOOT		3		/* a leg: 6, 7 and 3 from the waist down */
#define BONE_FOREARM	4		/* an arm: 8, 4 and 5 */
#define BONE_HAND		5
#define BONE_THIGH		6
#define BONE_SHIN		7
#define BONE_ARM		8
#define BONE_FOOT2		9		/* the other leg: 12, 13 and 9 */
#define BONE_FOREARM2	10		/* the other arm: 14, 10 and 11 */
#define BONE_HAND2		11
#define BONE_THIGH2		12
#define BONE_SHIN2		13
#define BONE_ARM2		14
#define BONE_POS_MAX	17		/* and the eyes, */
#define BONE_EYE		15		/* these two */

#define BONE_MTX_MAX	23		/* the matrices kept for a player; those from BONE_POS_MAX on aren't used */

#define MODEL_MAX		4		/* the players' and their partners' */

extern VECTOR *skeleton_tbl[];		/* BONE_POS_MAX of a character, each from the one before it */
extern VECTOR skeleton_std[];		/* one that is no character's */

/* what a part of the body has on it: to be hit, to hit with or to push the other with */
typedef struct PART {
	Uint8	type;			/* 00: PART_, 0 for none */
	Uint8	shape;
} PART;

/* where a shape with two ends is */
typedef struct CAPSULE {
	VECTOR	from ;
	VECTOR	to ;
} CAPSULE ;

#define PART_BALL		1
#define PART_CAPSULE	3		/* a ball drawn from one place to another */
#define ATT_PART_MAX	15
#define BODY_PART_MAX	16
#define TOUCH_PART_MAX	4

#endif
