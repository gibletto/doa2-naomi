/* What swings about on a fighter: plaits, ribbons and belts, skirts and long hair, and the things that
   hang from a bone. Each data slot has a set of its own, made when its character is loaded. */
#ifndef PLSWAY_H
#define PLSWAY_H

#include "types.h"
#include "matrix.h"
#include "player.h"
#include "modelobj.h"

#define SWAY_ROPE_MAX	20
#define SWAY_CLOTH_MAX	6
#define SWAY_HANG_MAX	3
#define SWAY_SP_MAX		3
#define SWAY_NODE_MAX	256
#define SWAY_ALT_MAX	4
#define SWAY_SHINE_MAX	4		/* how many values pl_shine has */
#define CLOTH_COL_MAX	16
#define CLOTH_ROW_MAX	12

#define LIST_END		( -1 )

/* a character's list of parts: a kind, and its data */
typedef struct SWAY_LIST {
	Uint8	kind;			/* 0: PART_ */
	void	*data;			/* 4 */
} SWAY_LIST;

#define PART_HANG		0
#define PART_ROPE		1
#define PART_CLOTH		2
#define PART_VTX		0xFC	/* vertices set back when all is started afresh */
#define PART_SPHERE		0xFD	/* and the spheres about models and their meshes */
#define PART_ALT		0xFE	/* other data for the part before, for the next value of pl_shine */
#define PART_END		0xFF

/* one point of a rope or a cloth */
typedef struct SWAY_NODE {
	VECTOR	pos;			/* 00 */
	VECTOR	dir;			/* 0C: to the next */
	VECTOR	v;				/* 18: its speed, */
	VECTOR	push;			/* 24: and what pushed it last */
} SWAY_NODE;

/* the shapes that parts are kept out of */
typedef struct HIT_BOX {
	Float	x0, x1, y0, y1, z0, z1 ;
} HIT_BOX;

#define POLE_X	0
#define POLE_Y	1
#define POLE_Z	2

typedef struct HIT_POLE {
	Float	axis;			/* the one it lies along: POLE_ */
	Float	a, b;			/* its place on the other two */
	Float	r;
	Float	from, to;
} HIT_POLE;

typedef struct HIT_BALL {
	Float	x, y, z, r;
} HIT_BALL;

typedef struct HIT_OVAL {
	Float	x, y, z, rx, ry, rz;
} HIT_OVAL;

typedef struct SWAY_HIT {
	Uint8	bone;			/* 00: it is on */
	Uint8	kind;			/* 01: SHAPE_ */
	union {
		HIT_BOX	box;
		HIT_POLE	pole;
		HIT_BALL	ball;
		HIT_OVAL	oval;
	} u;					/* 04 */
} SWAY_HIT;

#define SHAPE_BOX		0
#define SHAPE_ROUND		1		/* a box rounded by half its depth */
#define SHAPE_POLE		2
#define SHAPE_BALL		3
#define SHAPE_OVAL		4
#define SHAPE_END		0xFF

/* a model's triangle by its vertices, as offsets into the model */
typedef struct SWAY_TRI {
	Uint16	a, b, c;
} SWAY_TRI;

/* a model's or a mesh's sphere that goes with a vertex: that is copied to its centre */
typedef struct SWAY_SAME {
	Sint32	to, from;		/* offsets into the model: the sphere, the vertex */
	Float	r;				/* 8: its radius */
} SWAY_SAME;

/* a rope: links of one length */
typedef struct ROPE_DATA {
	Uint8	num;			/* 00: links */
	Uint8	bone;			/* 01 */
	Uint8	model;			/* 02: the model ofs is in */
	Uint8	kind;			/* 03: how its models are turned */
	Float	len;			/* 04: a link's */
	Float	fall;			/* 08: its weight */
	Float	follow;			/* 0C: how fast it is after what it hangs from */
	Float	damp;			/* 10 */
	VECTOR	pos;			/* 14: where it hangs, on the bone, */
	VECTOR	dir;			/* 20: and the way */
	Float	dir_rate;		/* 2C: dir's part from link to link */
	Float	bend;			/* 30: a link's part of the one before's way */
	Float	wind;			/* 34 */
	Float	push_max;		/* 38 */
	Sint32	ofs;			/* 3C: a vertex it hangs from, 0 for pos */
	SWAY_HIT	*hit;		/* 40 */
	Uint16	*obj;			/* 44: a model for each link, or a skin's */
	VECTOR	*vtx;			/* 48: a skin's vertices, for each link up to VTX_END, */
	Sint32	*vtx_ofs;		/* 4C: and where they go */
	SWAY_SAME	*same;		/* 50 */
	Sint32	*norm;			/* 54: the normals to work out, */
	SWAY_TRI	*tri;		/* 58: the triangles they come from, */
	Sint32	*norm_same;		/* 5C: and those that are the same */
} ROPE_DATA;

typedef struct SWAY_ROPE {
	Uint8	num;			/* 00 */
	Uint8	bone;			/* 01 */
	Uint8	kind;			/* 02 */
	Uint8	model;			/* 03 */
	Float	len;			/* 04 */
	Float	fall;			/* 08 */
	Float	follow;			/* 0C */
	Float	damp;			/* 10 */
	VECTOR	pos;			/* 14 */
	VECTOR	dir;			/* 20 */
	Float	dir_rate;		/* 2C */
	Float	bend;			/* 30 */
	Float	wind;			/* 34 */
	Float	push_max;		/* 38 */
	Sint32	ofs;			/* 3C */
	SWAY_NODE	*node;		/* 40 */
	SWAY_HIT	*hit;		/* 44 */
	Uint16	*obj;			/* 48 */
	VECTOR	*vtx;			/* 4C */
	Sint32	*vtx_ofs;		/* 50 */
	SWAY_SAME	*same;		/* 54 */
	Sint32	*norm;			/* 58 */
	SWAY_TRI	*tri;		/* 5C */
	Sint32	*norm_same;		/* 60 */
} SWAY_ROPE;

/* a rope's kind: how its models are turned */
#define ROPE_AS_BONE	0		/* as the bone it hangs from */
#define ROPE_TURN_XZ	1		/* the way each link goes, about x then z, */
#define ROPE_TURN_YX	2		/* y then x, */
#define ROPE_TURN_YZ	3		/* or y then z */
#define ROPE_BIG_ENV	4		/* as 0, with the light's play drawn twice as big */

#define OBJ_SKIN		0xFFFF	/* ROPE.obj[0]: obj[1] is one model for the whole rope, */
#define OBJ_SKIN_PART	0xFFFE	/* or a model that is drawn with something else */
#define OBJ_ENV			0x8000	/* with the light's play on it */
#define OBJ_NO			0x7FFF
#define VTX_END			999.999f

/* a cloth: columns of links */
typedef struct CLOTH_DATA {
	Uint8	open;			/* 00: its last column does not meet its first */
	Uint8	bone;			/* 01 */
	Uint8	disp;			/* 02: it is drawn here */
	Uint8	model;			/* 03 */
	Uint8	col_num;		/* 04 */
	Uint8	row_num;		/* 05 */
	Uint8	mid;			/* 06: the middle column, or MID_HALF */
	Uint8	flag;			/* 07: CLOTH_ */
	Float	len;			/* 08: a link's */
	Float	fall;			/* 0C: its weight */
	Float	follow;			/* 10 */
	Float	damp;			/* 14 */
	Float	out;			/* 18: how far out from the middle the columns start, */
	Float	down;			/* 1C: and how far down */
	Float	dir_rate;		/* 20: that way's part from link to link */
	Float	bend;			/* 24: a link's part of the one before's way */
	Float	wind;			/* 28 */
	Float	push_max;		/* 2C */
	Float	wide[CLOTH_ROW_MAX];	/* 30: how far apart each row's columns may be */
	Sint32	ang[CLOTH_COL_MAX];		/* 60: the way each column goes, -1 to go by its place */
	Float	col_len[CLOTH_COL_MAX];	/* A0: a link's in each column, COL_DEFAULT for len */
	VECTOR	*pos;			/* E0: where the columns hang */
	Sint32	*vtx_ofs;		/* E4: the model's vertices that go with the nodes */
	SWAY_HIT	*hit;		/* E8 */
	Sint32	*norm;			/* EC: as a rope's */
	SWAY_TRI	*tri;		/* F0 */
	Sint32	*norm_same;		/* F4 */
	Sint32	*pos_ofs;		/* F8: vertices of the model that go with pos, or that it hangs from */
} CLOTH_DATA;

/* a cloth's flag */
#define CLOTH_TWO_BONE	0x01	/* pos has a mark, and what follows it is on another bone */
#define CLOTH_Z			0x02	/* it hangs along z, */
#define CLOTH_X			0x08	/* or x */
#define CLOTH_LOOP		0x04	/* its first row is closed: the last column is the first again */
#define CLOTH_HIT_END	0x10	/* the end columns are kept out of the body by themselves too */
#define CLOTH_BY_VTX	0x20	/* it hangs from vertices of its model, not from pos */
#define CLOTH_TIGHT		0x40	/* the columns stay as far apart as they can be */
#define ANG_BY_POS		( -1 )
#define MID_HALF		0xFF	/* mid is half of the columns */
#define COL_DEFAULT		99.999f
/* all a cloth's columns so */
#define ANG_ALL_BY_POS { \
	ANG_BY_POS, ANG_BY_POS, ANG_BY_POS, ANG_BY_POS, ANG_BY_POS, ANG_BY_POS, ANG_BY_POS, ANG_BY_POS, \
	ANG_BY_POS, ANG_BY_POS, ANG_BY_POS, ANG_BY_POS, ANG_BY_POS, ANG_BY_POS, ANG_BY_POS, ANG_BY_POS \
}
#define COL_ALL_DEFAULT { \
	COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, \
	COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT \
}
#define POS_NEXT_BONE	99.9999f		/* in pos: the rest hang from the next bone */

typedef struct CLOTH_COL {
	VECTOR	dir;			/* 00 */
	Sint32	ang;			/* 0C */
	SWAY_NODE	*node;		/* 10 */
	Float	len;			/* 14 */
} CLOTH_COL;

typedef struct SWAY_CLOTH {
	Uint8	open;			/* 00: its last column does not meet its first */
	Uint8	bone;			/* 001 */
	Uint8	disp;			/* 02: it is drawn here */
	Uint8	model;			/* 003 */
	Uint8	col_num;		/* 004 */
	Uint8	row_num;		/* 005 */
	Uint8	mid;			/* 006 */
	Uint8	flag;			/* 007 */
	Float	len;			/* 08: a link's */
	Float	fall;			/* 0C: its weight */
	Float	follow;			/* 10 */
	Float	damp;			/* 14 */
	Float	out;			/* 18: how far out from the middle the columns start, */
	Float	down;			/* 1C: and how far down */
	Float	dir_rate;		/* 20: that way's part from link to link */
	Float	bend;			/* 24: a link's part of the one before's way */
	Float	wind;			/* 28 */
	Float	push_max;		/* 2C */
	VECTOR	unk_30;			/* 30: never used */
	CLOTH_COL	col[CLOTH_COL_MAX];	/* 03C */
	Float	wide[CLOTH_ROW_MAX];	/* 1BC */
	VECTOR	*pos;			/* 1EC */
	Sint32	*vtx_ofs;		/* 1F0 */
	SWAY_HIT	*hit;		/* 1F4 */
	Sint32	*norm;			/* 1F8 */
	SWAY_TRI	*tri;		/* 1FC */
	Sint32	*norm_same;		/* 200 */
	Sint32	*pos_ofs;		/* 204 */
} SWAY_CLOTH;

/* a thing worn on a bone, that may come off and fly about on its own */
typedef struct HANG_DATA {
	Uint8	kind;			/* 00: HANG_ */
	Uint8	bone;			/* 01 */
	Uint8	base;			/* 02: others hang from it */
	Uint8	hold;			/* 03 */
	Float	hit_len;		/* 04 */
	Float	hit_rate;		/* 08 */
	Float	fall;			/* 0C */
	Float	bounce;			/* 10 */
	Float	r;				/* 14 */
	Float	deep;			/* 18 */
	VECTOR	pos;			/* 1C */
	Uint16	ang_x, ang_y, ang_z;	/* 28 */
	Uint16	obj;			/* 2E */
} HANG_DATA;

typedef struct SWAY_HANG {
	Uint8	kind;			/* 00: HANG_ */
	Uint8	state;			/* 01: HS_ */
	Uint8	bone;			/* 02: it is worn on, */
	Uint8	base;			/* 03: and whether others hang from it */
	Uint8	hold;			/* 04: a hit that takes this much life knocks it off */
	Uint8	pos_on;			/* 05: pos isn't 0, */
	Uint8	ang_on;			/* 06: nor are the angles */
	Uint8	stg, part;		/* 07: the stage it came off in, and its part */
	Uint16	obj;			/* 0A: its model */
	Uint16	ang_x, ang_y, ang_z;	/* 0C: how it is worn */
	Uint16	unk_12, unk_14, unk_16;	/* 12: only ever cleared */
	Sint32	turn_x, turn_y, turn_z;	/* 18: what it turns each frame, once off */
	Float	hit_len;		/* 24: a hit throws it by what its bone moves beyond this */
	Float	hit_rate;		/* 28: times this */
	Float	fall;			/* 2C: its weight */
	Float	bounce;			/* 30: the part of its speed it keeps on the floor */
	Float	r;				/* 34: its radius, */
	Float	deep;			/* 38: and how deep it lies in water */
	Float	unk_3C;			/* 3C: never used */
	VECTOR	pos;			/* 40: where it is worn, on the bone */
	VECTOR	v;				/* 4C: its speed, once off */
	VECTOR	old;			/* 58: where it was the frame before */
} SWAY_HANG;

/* a part of the body: between two places of bone_pos, */
typedef struct HANG_BONE {
	Uint8	from, to;
	Float	r;				/* 4: and so thick */
} HANG_BONE;

#define HANG_BONE_MAX	5

/* a line along which a stage's water flows */
typedef struct STREAM {
	Float	x0, z0, x1, z1;
	Float	more;			/* 10: how much faster it is at the end */
} STREAM;

#define STREAM_END		999.0F

#define HANG_FIXED		0		/* never comes off */
#define HANG_OWN		1		/* comes off by itself */
#define HANG_NEXT		2		/* worn as long as the one before it is */
#define HANG_NONE		3

#define HS_NONE			0		/* gone */
#define HS_WORN			1
#define HS_OFF			2		/* knocked off */
#define HS_HAND			4		/* taken off by hand, */
#define HS_THROWN		5		/* and thrown */
#define HS_PUT_ON		6		/* a new one is put on */

/* what one character alone has: a part's kind, from PART_FIT on */
#define PART_FIT		4
#define PART_WING		5
#define PART_LID		6
#define PART_TRAIL		7
#define PART_HOLD		8
#define PART_DEMO		9

typedef struct ANG3 {
	Uint16	x, y, z;
} ANG3;

typedef struct ANG3S {
	Sint16	x, y, z;
} ANG3S;

/* a thing on a bone that moves, turns and shrinks with pl_shine, and the first cloth with it */
typedef struct FIT_DATA {
	Uint8	bone;			/* 00 */
	Uint16	obj;			/* 02 */
	VECTOR	pos;			/* 04 */
	ANG3	ang;			/* 10 */
} FIT_DATA;

typedef struct SWAY_FIT {
	Uint8	bone;			/* 00 */
	Uint16	obj;			/* 02 */
	VECTOR	pos;			/* 04 */
	ANG3	ang;			/* 10 */
	VECTOR	rest_pos;		/* 18: as its data has them */
	ANG3	rest_ang;		/* 24 */
	Float	scale;			/* 2C */
} SWAY_FIT;

/* a pair of wings: joints in a row, the left one's angles the right one's mirrored */
#define WING_MAX		3

typedef struct WING_DATA {
	Uint16	num;			/* 00: frames in the beat */
	ANG3	*rest;			/* 04: each joint's angles, folded, */
	ANG3	*key[WING_MAX];	/* 08: and in each frame of the beat */
	Uint16	*obj;			/* 14: a model for each joint, both wings the same */
	VECTOR	*pos;			/* 18: each joint, from the one before */
} WING_DATA;

typedef struct SWAY_WING {
	Uint8	mode;			/* 00: WING_, as wing_mode a frame before */
	Uint8	speed;			/* 01: how much slower it beats: 10 - speed frames of it each frame, 1 at least */
	Uint8	step;			/* 02: WS_ */
	Uint8	beat;			/* 03: beating */
	Sint16	time;			/* 04: until ang is at to */
	Uint16	frame;			/* 06: of the beat */
	Uint16	num;			/* 08 */
	ANG3	ang[WING_MAX];	/* 0A */
	ANG3	*to[WING_MAX];	/* 1C */
	ANG3	*key[WING_MAX];	/* 28 */
	ANG3	*rest;			/* 34 */
	Uint16	*obj;			/* 38 */
	VECTOR	*pos;			/* 3C */
} SWAY_WING;

#define WING_FOLD		0		/* what the wings do */
#define WING_UP			1
#define WING_HALF		2
#define WING_DOWN		3
#define WING_BEAT		4

#define WS_STAY			0		/* at to */
#define WS_TIME			1		/* there in time frames, */
#define WS_EASE			2		/* or a part of the way each frame, */
#define WS_FOLD			3		/* or from the folded angles; never set */

/* a thing with a lid, that pl_shine opens */
typedef struct LID_DATA {
	Uint8	bone;			/* 00 */
	Uint16	obj;			/* 02 */
	VECTOR	pos;			/* 04 */
	ANG3	ang;			/* 10 */
	Uint16	lid_obj;		/* 16 */
	VECTOR	lid_pos;		/* 18 */
	ANG3	lid_ang;		/* 24 */
	Uint16	obj2;			/* 2A: what others hang from */
	VECTOR	pos2;			/* 2C */
} LID_DATA;

typedef struct SWAY_LID {
	ANG3	ang;			/* 00: the lid's */
	Uint16	time;			/* 06 */
	Uint16	turn;			/* 08: how far it goes each frame */
	LID_DATA	*data;		/* 0C */
} SWAY_LID;

/* lights that stay behind the end of the first rope */
#define TRAIL_MAX		32

typedef struct TRAIL_NODE {
	VECTOR	pos;			/* 00 */
	Float	a;				/* 0C */
	Float	size;			/* 10 */
} TRAIL_NODE;

typedef struct SWAY_TRAIL {
	Uint8	on;				/* 000 */
	Uint8	no;				/* 001: the next of node */
	Uint16	time;			/* 002 */
	Uint16	obj;			/* 004 */
	Float	unk_08, unk_0C;			/* 08: only ever cleared */
	TRAIL_NODE	node[TRAIL_MAX];	/* 010 */
} SWAY_TRAIL;

/* one of a stage's models in a hand, for one value of pl_shine */
typedef struct HOLD_DATA {
	Uint16	obj;			/* 00 */
	Uint8	stg;			/* 02 */
	Uint8	shine;			/* 03 */
	Uint8	bone;			/* 04 */
	VECTOR	pos;			/* 08 */
	ANG3	ang;			/* 14 */
} HOLD_DATA;

typedef struct SWAY_HOLD {
	HOLD_DATA	*data;
} SWAY_HOLD;

/* a thing held, then thrown, in a storyboard: ZACK's in SCENE_WARP, TINA's in SCENE_WARP2 (screen.h) */
typedef struct DEMO_DATA {
	Uint8	scene;			/* 00 */
	Uint8	bone;			/* 01 */
	VECTOR	pos;			/* 04 */
	ANG3	ang;			/* 10 */
	Uint16	obj, obj2;		/* 16 */
	Uint16	hold_time;		/* 1A: the scene's frame when it is in the hand, */
	Uint16	throw_time;		/* 1C: and when it leaves it */
	VECTOR	to;				/* 20: where it goes, */
	Float	fall;			/* 2C */
	Uint16	time;			/* 30: and in how many frames */
} DEMO_DATA;

typedef struct SWAY_DEMO {
	Uint8	state;			/* 00: DEMO_ */
	VECTOR	v;				/* 04 */
	Uint8	unk_10[8];		/* 10: never used */
	DEMO_DATA	*data;		/* 18 */
} SWAY_DEMO;

#define DEMO_NONE		0
#define DEMO_HELD		1
#define DEMO_THROWN		2

typedef struct SWAY_SP {
	Uint8	kind;			/* 000 */
	union {
		SWAY_FIT	fit;
		SWAY_WING	wing;
		SWAY_LID	lid;
		SWAY_TRAIL	trail;
		SWAY_HOLD	hold;
		SWAY_DEMO	demo;
	} u;					/* 004 */
} SWAY_SP;

/* a cloth that hangs in a row of links on a stage: every link moves all the vertices of its part */
#define FLAG_MAX		4
#define FLAG_NODE_MAX	20

typedef struct FLAG_DATA {
	Uint8	num;			/* 00: links */
	Uint8	dist;			/* 01: how much later the wind reaches it */
	Float	len;			/* 04: a link's */
	Float	fall;			/* 08: its weight */
	Float	follow;			/* 0C */
	Float	damp;			/* 10 */
	VECTOR	push;			/* 14 */
	Float	push_rate;		/* 20: push's part from link to link */
	Float	wind;			/* 24 */
	VECTOR	pos;			/* 28: where it hangs, on the model */
	Uint16	*obj;			/* 34 */
	VECTOR	*vtx;			/* 38: the vertices for each link up to VTX_END, from its end, */
	Sint32	*vtx_ofs;		/* 3C: and where they go */
	SWAY_SAME	*same;		/* 40: as a rope's */
	Sint32	*norm;			/* 44 */
	SWAY_TRI	*tri;		/* 48 */
	Sint32	*norm_same;		/* 4C */
} FLAG_DATA;

typedef struct FLAG_WORK {
	Uint8	on;				/* 000 */
	Uint8	start;			/* 001 */
	FLAG_DATA	*data;		/* 004 */
	SWAY_NODE	node[FLAG_NODE_MAX];	/* 008 */
} FLAG_WORK;

#define ALT_NONE		( ( void * )-1 )		/* the part keeps what it has */

/* other data for a part, by pl_shine */
typedef struct SWAY_ALT {
	Uint8	kind;			/* 00 */
	Uint8	no;				/* 01: which of its kind */
	void	*data[SWAY_SHINE_MAX];	/* 04 */
} SWAY_ALT;

#define OBJ_END			0xFFFF	/* the end of a list of these two, for obj */

/* the sphere about a model or a mesh, that says whether it is in view, set back to what it was */
typedef struct SWAY_SPHERE {
	Uint16	obj, ofs;
	Float	f[4];			/* 04: x, y, z and r */
} SWAY_SPHERE;

/* and a vertex */
typedef struct SWAY_VTX {
	Uint16	obj, ofs;
	VECTOR	pos;			/* 04 */
} SWAY_VTX;

typedef struct SWAY_WORK {
	Uint8	reset;			/* 0000: RESET_ */
	Uint8	shine;			/* 0001: pl_shine a frame before */
	Uint8	rope_num;		/* 0002 */
	Uint8	cloth_num;		/* 0003 */
	Uint8	hang_num;		/* 0004 */
	Uint8	sp_num;			/* 0005 */
	Uint8	alt_num;		/* 0006 */
	SWAY_ROPE	rope[SWAY_ROPE_MAX];	/* 0008 */
	SWAY_CLOTH	cloth[SWAY_CLOTH_MAX];	/* 07D8 */
	SWAY_HANG	hang[SWAY_HANG_MAX];	/* 1408 */
	SWAY_SP	sp[SWAY_SP_MAX];			/* 1534 */
	SWAY_NODE	node[SWAY_NODE_MAX];	/* 1CF0 */
	SWAY_ALT	alt[SWAY_ALT_MAX];		/* 4CF0 */
	SWAY_SPHERE	*sphere;				/* 4D40 */
	SWAY_VTX	*vtx;					/* 4D44 */
} SWAY_WORK;

/* what is to be started afresh, hanging at rest */
#define RESET_ROPE		1
#define RESET_CLOTH		2
#define RESET_HANG		4
#define RESET_SP		8
#define RESET_ALL		0xFF

#define SWAY_BONE_MAX	16		/* the bones, and what hangs from the head */
#define BONE_HANG		15

/* the work, in the order it lies in */
extern Uint8 unk_0C2A92F4[0x2C] ;
extern SWAY_WORK sway_work[CHR_SLOT_MAX] ;
extern Sint32 **sway_obj ;				/* the models, */
extern MATRIX *sway_mtx ;				/* the bones' matrices, */
extern MATRIX *sway_inv ;				/* and those inverted, of the fighter being done */
extern Sint32 unk_0C2BC84C ;		/* never used */
extern MATRIX flag_mtx[6] ;				/* the flags'; only the first is used */
extern MATRIX hang_mtx ;				/* a thing's that others hang from */
extern MATRIX inv_mtx[2][SWAY_BONE_MAX] ;
extern MATRIX hang_work[CHR_SLOT_MAX][SWAY_HANG_MAX] ;	/* where they are */
extern MATRIX unk_0C2BD510[32] ;		/* never used */
extern MATRIX demo_mtx ;				/* where PART_DEMO is */
extern MATRIX hang_hand[CHR_SLOT_MAX] ;	/* one, from the hand that holds it */
extern VECTOR sway_wind ;
extern Uint8 hang_on ;					/* hang_mtx is set */
extern Uint8 hang_off[CHR_SLOT_MAX] ;	/* one has come off */
extern Uint8 sway_pl, sway_slot ;		/* whose are being done */
extern Uint8 wing_mode[CHR_SLOT_MAX] ;	/* what a slot's wings are to do, */
extern Uint8 wing_time[CHR_SLOT_MAX] ;	/* in how many frames, or for WING_BEAT how much slower */
extern FLAG_WORK flag_work[STG_SLOT_MAX][FLAG_MAX] ;
extern Uint8 flag_num[STG_SLOT_MAX] ;
extern VECTOR keep_pos[2][500] ;		/* where a cloth's links ended, to be kept there */
extern VECTOR *keep ;
extern Sint32 keep_on ;
extern Sint32 cloth_tight ;				/* CLOTH_TIGHT of the cloth being done */
extern void ( *sway_put )( Sint32 *obj ) ;	/* how the models are drawn */
extern Uint16 flag_swing ;				/* how far flag_main's swing is */

extern void sway_clear( Uint8 slot ) ;
extern void sway_set( Uint8 slot, SWAY_LIST *list ) ;
extern void sway_reset( Uint8 slot ) ;
extern void sway_reset_keep( Uint8 slot ) ;
extern void sway_main( Uint8 pl, Uint8 slot, MATRIX *mtx ) ;
extern void sway_main_wait( Uint8 pl, Uint8 slot, MATRIX *mtx ) ;
extern void wing_mode_set( Sint32 slot, Sint32 mode, Sint32 time ) ;
extern void sway_redraw( Uint8 pl ) ;
extern Sint32 flag_set( Sint32 slot, Sint32 stg ) ;
extern Sint32 flag_move( Sint32 slot, Sint32 no ) ;
extern void flag_init( Sint32 slot ) ;
extern void flag_main( Sint32 slot ) ;

#endif
