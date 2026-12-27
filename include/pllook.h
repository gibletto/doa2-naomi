/* What the fighters look at (pllook.c): the head and eyes, turned to the other, a place, or a script's targets. */
#ifndef PLLOOK_H
#define PLLOOK_H

#include "types.h"
#include "matrix.h"
#include "player.h"
#include "joint.h"

/* what a fighter looks at: a point as a matrix has it */
typedef struct GAZE {
	MATRIX	*mtx;			/* NULL: the point is a place */
	VECTOR	*pos;
} GAZE;

/* a fighter's head and eyes */
typedef struct LOOK {
	VECTOR	pos;			/* 00: the place it looks at, */
	Float	dist;			/* 0C: and how far that is, 1 at least */
	Float	height;			/* 10: of its eyes over the head's joint */
	VECTOR	*point;			/* 14: the points of its gaze's script, NULL for no gaze */
	const Uint8	*script;	/* 18 */
	GAZE	now, next;		/* 1C, 24 */
	Sint16	ang_x2;			/* 2C: how the head is turned: about y, x, z and x again */
	Sint16	ang_z;			/* 2E */
	Sint16	ang_x;			/* 30 */
	Sint16	ang_y;			/* 32 */
	Sint16	body_x;			/* 34: the way the body under it points */
	Sint16	body_y;			/* 36 */
	struct {
		Sint16	x, y;
	} eye[2];				/* 38 */
	Sint16	count;			/* 40: the frames of the script's wait gone, */
	Sint16	time;			/* 42: and all of them */
	Uint16	motion;			/* 44: PL_INFO.motion as the gaze started */
	Sint8	mode;			/* 46: LOOK_ */
	Sint8	side;			/* 47: the side its target is on, 1 or 2, 0 for the front */
	Sint8	held;			/* 48: the head turns with the body */
	Sint8	unk_49;			/* 49: only ever cleared */
} LOOK;

#define LOOK_NONE		-1		/* as it was last */
#define LOOK_OWN		0		/* as its motion has it */
#define LOOK_HEAD		1		/* turned to the target: the head, */
#define LOOK_EYES		2		/* and the eyes */
#define LOOK_WAIT		4		/* both, before the fight starts, */
#define LOOK_WAIT_TAG	5		/* but neither in a tag battle */

extern LOOK look[PL_MAX];

extern void look_init( Sint32 pl ) ;
extern void work_clear( Uint8 *p, Sint32 n ) ;
extern void look_main( Sint32 pl ) ;
extern void look_other( void ) ;
extern void look_joint_set( Sint32 pl ) ;
extern Sint32 look_mode_get( Sint32 pl ) ;
extern void look_head_keep( Sint32 pl ) ;
extern void look_head_own( Sint32 pl, JOINT *j ) ;
extern void look_head_turn( Sint32 pl, JOINT *j ) ;
extern void gaze_start( Sint32 pl, Sint32 no ) ;
extern void gaze_set( Sint32 pl, Sint32 no, Sint32 time ) ;
extern void gaze_main( Sint32 pl ) ;
extern void gaze_script( Sint32 pl ) ;
extern const Uint8 *gaze_target_set( Sint32 pl, const Uint8 *s, Sint32 next ) ;
extern void gaze_move( Sint32 pl ) ;
extern void gaze_pos_get( Sint32 pl, GAZE *g, VECTOR *out ) ;
extern void look_eyes_set( Sint32 pl, Sint32 mode ) ;
extern void look_end( void ) ;
extern void look_eyes( Sint32 pl, Sint32 mode ) ;

#endif
