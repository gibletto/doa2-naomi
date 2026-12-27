/* The clips a camera plays (CK_CLIP) and the scenes, as the code reads them: a clip's instructions, those
   of the tracks it starts, and what is kept of one being played. */
#ifndef CAMCLIP_H
#define CAMCLIP_H

#include "types.h"
#include "matrix.h"

/* A clip of camera_data.c, which CK_CLIP plays, is a list of instructions, and so are the tracks it
   starts: one for what the camera looks at, one for its place, its roll and its angle of view. Each
   begins with what it does and how many words long it is, these included */
typedef struct CLIP_OP {
	Sint16	op;				/* 0: CO_ in a clip, TO_ in a track */
	Sint16	len;			/* 2 */
} CLIP_OP;

/* a clip's */
#define CO_ORIGIN		0		/* the tracks are in the stage's own space */
#define CO_PLACE		1		/* or in one at a place, turned */
#define CO_TURN			2		/* turned about a point of its own, */
#define CO_TURN_AT		3		/* or of the stage's */
#define CO_PL			4		/* at a player, turned with the two */
#define CO_FLIP			5		/* left and right change (CF_) */
#define CO_WHO			6		/* the player it is on */
#define CO_NOP			7
#define CO_CUT			8
#define CO_KEEP			9		/* whether it is kept over the floor, or before the walls */
#define CO_JUMP			10		/* to another clip */
#define CO_JUMP_IF		11		/* the same, if (CJ_) */
#define CO_TRACK		12		/* starts a track of the lists */
#define CO_TRACK_AT		13		/* or one by its address */
#define CO_WAIT			14
#define CO_MAX			15

/* a track's */
#define TO_NONE			0
#define TO_STILL		1
#define TO_LINE			2
#define TO_CURVE		3
#define TO_BONE			4		/* follows a player's bone */
#define TO_LINE_ON		5		/* from where the camera is */
#define TO_CURVE_ON		6		/* the same, going on the way it goes */
#define TO_MTX			7		/* the space it is in from here */
#define TO_WAIT			8
#define TO_MAX			9

/* CO_PL's argument: whom the clip is laid at, and how it is turned */
#define CP_1P			0
#define CP_2P			1
#define CP_PL			2		/* the player it is on */
#define CP_OPP			3
#define CP_PL_WALL		4		/* the same two, turned by the wall behind them if there is one */
#define CP_OPP_WALL		5
#define CP_PL_FRONT		6		/* the player, turned as it stands */

/* CO_WHO's, and a player in TO_BONE's and TO_MTX's */
#define CW_1P			0
#define CW_2P			1
#define CW_PL			2		/* the camera's own */
#define CW_OPP			3

/* CO_KEEP's */
#define CLIP_FLOOR		0
#define CLIP_WALL		1

/* CO_FLIP's argument */
#define CF_OFF			0
#define CF_ON			1
#define CF_SIDE			2		/* when the clip's player stands on the right of the picture */
#define CF_SIDE_NOT		3
#define CF_FOOT			4		/* as its feet are */
#define CF_WALL			5		/* to the side where the walls are farther */
#define CF_NOT			6		/* the other way from now */

/* CO_JUMP_IF's */
#define CJ_FOOT			0		/* the player has the other foot in front */
#define CJ_WALL			1		/* a wall is nearer on the side the camera is on */
#define CJ_SIDE			2		/* the player stands on the right */
#define CJ_NEVER		3
#define CJ_SIDE_FOOT	4		/* one of CJ_SIDE and CJ_FOOT, not both */
#define CJ_OPEN			5		/* the wall near the two is behind the player; not used */

/* CO_TRACK's and CO_TRACK_AT's */
#define CT_LOOK			0
#define CT_POS			1
#define CT_ROLL			2
#define CT_FOV			3

/* instructions with numbers after them */
typedef struct CLIP_ARG {
	Sint16	op;
	Sint16	len;
	Sint32	arg[3];			/* 04 */
} CLIP_ARG;

/* CO_PLACE, CO_TURN and CO_TURN_AT */
typedef struct CLIP_PLACE {
	Sint16	op;
	Sint16	len;
	VECTOR	pos;			/* 04 */
	Sint32	ang;			/* 10 */
	VECTOR	shift;			/* 14: the last two's */
} CLIP_PLACE;

/* CO_TRACK, */
typedef struct CLIP_TRACK {
	Sint16	op;
	Sint16	len;
	Sint32	track;			/* 04: CT_ */
	Sint32	no;				/* 08: which of its table */
} CLIP_TRACK;

/* and CO_TRACK_AT */
typedef struct CLIP_TRACK_AT {
	Sint16	op;
	Sint16	len;
	Sint32	time;			/* 04 */
	Sint32	track;			/* 08 */
	const CLIP_OP	*list;	/* 0C */
} CLIP_TRACK_AT;

/* TO_STILL */
typedef struct TRACK_STILL {
	Sint16	op;
	Sint16	len;
	VECTOR	pos;			/* 04 */
} TRACK_STILL;

/* TO_LINE */
typedef struct TRACK_LINE {
	Sint16	op;
	Sint16	len;
	Sint32	time;			/* 04 */
	Sint32	ease;			/* 08: TE_ */
	VECTOR	from;			/* 0C */
	VECTOR	to;			/* 18 */
} TRACK_LINE;

/* TO_CURVE: by two on the way */
typedef struct TRACK_CURVE {
	Sint16	op;
	Sint16	len;
	Sint32	time;			/* 04 */
	Sint32	ease;			/* 08 */
	VECTOR	from;			/* 0C */
	VECTOR	a;			/* 18 */
	VECTOR	b;			/* 24 */
	VECTOR	to;			/* 30 */
} TRACK_CURVE;

/* TO_LINE_ON */
typedef struct TRACK_LINE_ON {
	Sint16	op;
	Sint16	len;
	Sint32	time;			/* 04 */
	Sint32	ease;			/* 08 */
	VECTOR	to;			/* 0C */
} TRACK_LINE_ON;

/* TO_CURVE_ON */
typedef struct TRACK_CURVE_ON {
	Sint16	op;
	Sint16	len;
	Sint32	time;			/* 04 */
	Sint32	ease;			/* 08 */
	VECTOR	b;			/* 0C */
	VECTOR	to;			/* 18 */
} TRACK_CURVE_ON;

/* the same in the tracks of a single value */
typedef struct TRACK_STILL_VAL {
	Sint16	op;
	Sint16	len;
	Float	v;				/* 04 */
} TRACK_STILL_VAL;

typedef struct TRACK_MOVE_VAL {
	Sint16	op;
	Sint16	len;
	Sint32	time;			/* 04 */
	Sint32	ease;			/* 08 */
	Float	v[4];			/* 0C */
} TRACK_MOVE_VAL;

#define TE_EVEN			0
#define TE_IN			1		/* starts slowly */
#define TE_OUT			2		/* ends slowly */

/* what a track does now: CAM_TRACK.kind */
#define TK_NONE			0
#define TK_STILL		1
#define TK_LINE			2
#define TK_CURVE		3
#define TK_BEZIER		4
#define TK_BONE			5

/* a track of points */
typedef struct CAM_TRACK {
	MATRIX	*mtx;			/* 00: the space it is in, NULL for the stage's */
	const VECTOR	*from;	/* 04 */
	const VECTOR	*to;	/* 08 */
	const VECTOR	*a;		/* 0C: the two on the way */
	const VECTOR	*b;		/* 10 */
	VECTOR	*val;			/* 14: what it moves, */
	VECTOR	*old;			/* 18: and where that was two frames ago */
	VECTOR	start;			/* 1C: TO_LINE_ON and TO_CURVE_ON go from here, */
	VECTOR	start_a;		/* 28: by here */
	VECTOR	now;			/* 34 */
	Sint32	kind;			/* 40: TK_ */
	Sint32	kind_old;		/* 44: the last one that ended */
	Sint32	ease;			/* 48: TE_ */
	Sint32	time;			/* 4C */
	Sint32	count;			/* 50 */
	Sint32	wait;			/* 54: frames until the next instruction */
	Sint32	at;				/* 58: 1 when CO_TRACK_AT started it; not read */
	const VECTOR	*bone;	/* 5C: TK_BONE's */
	union {
		const CLIP_OP	*op;
		const CLIP_ARG	*arg;
		const TRACK_STILL	*still;
		const TRACK_LINE	*line;
		const TRACK_CURVE	*curve;
		const TRACK_LINE_ON	*line_on;
		const TRACK_CURVE_ON	*curve_on;
		const Sint32	*l;
	} pc;					/* 60: the next instruction */
	struct CAMERA	*cam;	/* 64 */
} CAM_TRACK;

/* a track of one value */
typedef struct CAM_TRACK_VAL {
	const Float	*from;		/* 00 */
	const Float	*to;		/* 04 */
	const Float	*a;			/* 08 */
	const Float	*b;			/* 0C */
	Float	*val;			/* 10 */
	Float	*old;			/* 14 */
	Float	start;			/* 18 */
	Float	start_a;		/* 1C */
	Float	now;			/* 20 */
	Sint32	kind;			/* 24 */
	Sint32	ease;			/* 28 */
	Sint32	time;			/* 2C */
	Sint32	count;			/* 30 */
	Sint32	wait;			/* 34 */
	Sint32	at;				/* 38: the same */
	union {
		const CLIP_OP	*op;
		const CLIP_ARG	*arg;
		const TRACK_STILL_VAL	*still;
		const TRACK_MOVE_VAL	*move;
		const Sint32	*l;
	} pc;					/* 3C */
	struct CAMERA	*cam;	/* 40 */
} CAM_TRACK_VAL;

typedef struct CAM_CLIP_WORK {
	CAM_TRACK	look;		/* 000 */
	CAM_TRACK	pos;		/* 068 */
	CAM_TRACK_VAL	roll;	/* 0D0 */
	CAM_TRACK_VAL	fov;	/* 114 */
	MATRIX	mtx;			/* 158: the space the clip is in */
	MATRIX	pl_mtx[2];		/* 198: and that of each player */
	Uint32	follow[1];		/* 218: it moves with the player */
	Uint32	flip;			/* 21C: left and right change */
	Sint32	pl;				/* 220: the player it is on */
	Sint32	side;			/* 224: CAMERA.side as it began */
	Sint32	unk_228;
	Sint32	wait;			/* 22C: frames until the next instruction, below 0 at the end */
	union {
		const CLIP_OP	*op;
		const CLIP_ARG	*arg;
		const CLIP_PLACE	*place;
		const CLIP_TRACK	*track;
		const CLIP_TRACK_AT	*track_at;
		const Sint32	*l;
	} pc;					/* 230: the next instruction */
	Sint32	next;			/* 234: CK_, what comes after it */
} CAM_CLIP_WORK;

/* a table of camera_data.c and how many there are in it */
typedef struct CAM_CLIP_TBL {
	Sint32	num;
	const CLIP_OP	*const *list;
} CAM_CLIP_TBL;

/* the clips, and the tracks they start */
typedef struct CAM_CLIP_DATA {
	CAM_CLIP_TBL	clip;	/* 00 */
	CAM_CLIP_TBL	look;	/* 08 */
	CAM_CLIP_TBL	pos;	/* 10 */
	CAM_CLIP_TBL	roll;	/* 18 */
	CAM_CLIP_TBL	fov;	/* 20 */
} CAM_CLIP_DATA;

/* a step of a scene: the kind the camera changes to */
typedef struct CAM_CUE {
	Sint32	frame;			/* 0 */
	Sint32	kind;			/* 4: CK_, 0 for the end */
	Sint32	no;				/* 8: which clip, path or player */
	Sint32	base;			/* C: CK_PATH: what the path is laid at: 0 the stage, 1 and 2 a player */
} CAM_CUE;

extern const CAM_CUE *camera_scene[];
extern CAM_CLIP_DATA cam_clip;

#endif
