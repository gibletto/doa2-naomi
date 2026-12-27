/* The parts of a fighter's model that change shape: the face, the bust, the hands, the upper arms (plmorph.c). */
#ifndef PLMORPH_H
#define PLMORPH_H

#include "types.h"
#include "matrix.h"

/* the parts, in the order a file has them */
enum {
	MORPH_FACE,			/* 0 */
	MORPH_FACE2,		/* 1: worked as the first is */
	MORPH_MOUTH,		/* 2 */
	MORPH_BUST,			/* 3 */
	MORPH_NONE,			/* 4 */
	MORPH_HAND,			/* 5 */
	MORPH_HAND2,		/* 6 */
	MORPH_WRIST,		/* 7: what goes with the first hand, */
	MORPH_WRIST2,		/* 8: and with the other */
	MORPH_ELBOW,		/* 9: an upper arm, by how its elbow is bent, */
	MORPH_ELBOW2,		/* 10: and the other */
	MORPH_MAX
};

#define MORPH_PL_MAX	3		/* the players, and the tag partner */

/* a character's file: where each part is in it, -1 for none */
typedef struct MORPH_FILE {
	Sint32	num;
	Sint32	ofs[MORPH_MAX];
} MORPH_FILE;

/* a part, and what is in it, from its own start */
typedef struct MORPH_SHAPE {
	Sint32	unk_00;
	Sint32	vtx;			/* 04: where its vertices are in the model */
	Sint32	base;			/* 08: the shape at rest, */
	Sint32	shape[1];		/* 0c: and what each of the others adds to it */
} MORPH_SHAPE;

#define MORPH_ADR( type, top, ofs )	( ( type * )( ( ofs ) + ( Sint32 )( top ) ) )

/* a player's parts */
typedef struct MORPH {
	Sint32	pl;				/* 00 */
	Sint32	chr;			/* 04: whose parts they are, -1 for none yet */
	Sint32	costume;		/* 08 */
	Sint8	disp;			/* 0c: the model is drawn */
	Sint8	fighting;		/* 0d: the round goes on, or has just ended */
	Sint16	step;			/* 0e: fight_stat a frame before */
	Sint32	move;			/* 10: the move a frame before */
	Sint32	stg;			/* 14 */
	Sint16	slot;			/* 18 */
	Sint16	win;			/* 1a: win_pose_ck a frame before */
	MORPH_FILE	*file;		/* 1c */
	Sint32	face;			/* 20: the face it makes, 0 for its own */
	Sint32	blink;			/* 24: 1 while it may blink */
	Sint32	redraw;			/* 28: every part is to be set again */
	Sint32	unk_2C;			/* 2c: only ever cleared */
	Sint16	morph_off_old;	/* 30: morph_off a frame before */
	Sint16	burst_old;		/* 32: stg_burst */
	Sint32	wait[MORPH_MAX];	/* 34: the frames a hand has been waiting to be drawn */
	Sint8	on[MORPH_MAX];	/* 60: the file has the part */
	Sint8	cut_bust;			/* 6b: poly_cut a frame before */
	Sint8	cut_face;
	Sint8	cut_mouth;
	Sint8	cut_hand;
} MORPH;

/* how a part is worked */
typedef struct MORPH_PART {
	void	( *init )( Sint32 pl );
	void	( *main )( Sint32 pl, MORPH *w );
	void	( *draw )( MORPH *w );
	Sint32	bone;			/* c: the bone whose model it is of; not read */
} MORPH_PART;

#define FACE_SHAPE_MAX	24

/* a face, and the time it takes to come */
typedef struct FACE_KEY {
	Sint16	no;				/* 0: a shape */
	Sint16	time;			/* 2: 0 ends them */
	Float	rate;			/* 4 */
} FACE_KEY;

/* a face asked for */
typedef struct FACE_ASK {
	Sint16	pl;				/* 0 */
	Sint8	chr;			/* 2 */
	Sint8	costume;		/* 3 */
	Sint16	no;				/* 4 */
	Sint8	on;				/* 6 */
	Sint8	step;			/* 7: fight_stat then */
	Sint32	time;			/* 8: frames since */
} FACE_ASK;

/* how far the bust is out, -1 to 1 */
typedef struct BUST_WORK {
	Float	y;
} BUST_WORK;

/* a shape of a hand asked for */
typedef struct HAND_ASK {
	Sint16	on;				/* 0 */
	Sint16	chr;			/* 2 */
	Sint16	costume;		/* 4 */
	Sint16	shape;			/* 6 */
	Sint32	time;			/* 8: the frames it is to take, below 0 for the usual */
} HAND_ASK;

/* one shape of the face asked for, with no list */
typedef struct FACE_ONE {
	Sint16	pl;				/* 0 */
	Sint16	on;				/* 2 */
	Sint16	chr;			/* 4 */
	Sint16	costume;		/* 6 */
	Sint32	time;			/* 8 */
	Sint32	time2;			/* c */
} FACE_ONE;

/* what moves a face */
typedef struct FACE_MOVE {
	FACE_KEY	*key;		/* 000: the next, NULL for none */
	Sint16	old;			/* 004: the shape before, */
	Sint16	no;				/* 006: and the one that comes */
	Sint16	count;			/* 008 */
	Sint16	time;			/* 00a */
	Float	from[FACE_SHAPE_MAX];	/* 00c: how much of each shape showed at the key before, */
	Float	to[FACE_SHAPE_MAX];		/* 06c: does at the next, */
	Float	rate[FACE_SHAPE_MAX];	/* 0cc: and does now */
	Sint16	draw;			/* 12c: it has changed */
	Sint16	unk_12E;		/* 12e: only ever cleared */
} FACE_MOVE;

/* the face's has keys of its own, for a shape asked for alone */
typedef struct FACE_WORK {
	FACE_KEY	*key;		/* 000 */
	Sint16	old;			/* 004 */
	Sint16	no;				/* 006 */
	Sint16	count;			/* 008 */
	Sint16	time;			/* 00a */
	Float	from[FACE_SHAPE_MAX];	/* 00c */
	Float	to[FACE_SHAPE_MAX];		/* 06c */
	Float	rate[FACE_SHAPE_MAX];	/* 0cc */
	Sint16	draw;			/* 12c */
	Sint16	unk_12E;		/* 12e: only ever cleared */
	FACE_KEY	one[3];		/* 130 */
	Sint16	one_on;			/* 148 */
} FACE_WORK;

/* the shapes a hand goes through, by hand_shape_set's number */
typedef struct HAND_SHAPE {
	Sint16	num;			/* 0 */
	Sint16	*key;			/* 4: shapes in the file, NULL for the hand at rest */
} HAND_SHAPE;

#define HAND_SHAPE_MAX	23
/* the shapes a hand has a thing in, or uses it with (hand_shine_ck). The others are known by their keys alone */
#define HAND_HOLD		8		/* HAYABUSA and KASUMI, */
#define HAND_HOLD2		9		/* and KASUMI's other grip */
#define HAND_HELENA_HOLD	7
#define HAND_HELENA_OPEN	18	/* what she holds has a lid: it opens, */
#define HAND_HELENA_SHUT	19	/* and falls shut */
#define HAND_BANKOTSUBOU_HOLD	17

typedef struct HAND_WORK {
	HAND_SHAPE	*tbl;		/* 00: the character's */
	Sint32	bone;			/* 04: the hand's model */
	Float	rate;			/* 08: how far it has closed, 0 to 1, */
	Float	step;			/* 0c: and by how much a frame */
	Float	frac;			/* 10: how far it is from a key to the next */
	Sint32	key;			/* 14 */
	Sint16	shape;			/* 18 */
	Sint16	next;			/* 1a: the shape once the hand is open again, 0 for none */
	Sint16	shape_old;		/* 1c */
	Sint16	num;			/* 1e: the shapes the file has */
	MORPH_SHAPE	*data;		/* 20 */
	MORPH_SHAPE	*wrist;		/* 24 */
} HAND_WORK;

/* faces by number: keys of the face, and of the mouth */
typedef struct FACE_SET {
	FACE_KEY	*face;
	FACE_KEY	*mouth;
} FACE_SET;

typedef struct FACE_LIST {
	Sint32	num;
	FACE_SET	**tbl;
} FACE_LIST;

/* face numbers from here are of the other lists */
#define FACE_LIST2		0x2F00
#define FACE_LIST3		0x3F00
#define FACE_LIST4		0x7F00

#define FACE_BLINK		7

/* the face a move is made with */
typedef struct FACE_MOVE_TBL {
	Sint32	move;			/* 0xFFFF ends them */
	Sint32	face;
} FACE_MOVE_TBL;

/* of the shared work (work.c) */
extern Uint8 morph_off ;

/* the shapes of a model: each vertex that ofs names, to its -1, is set in the model, marked */
extern void vtx_mix( Sint32 *ofs, VECTOR *a, VECTOR *b, Uint8 *model, Float t ) ;	/* a and t of b */
extern void vtx_mix2( Sint32 *ofs, VECTOR *a, VECTOR *b, VECTOR *c, Uint8 *model, Float t ) ;	/* a and what lies between b and c */
extern void vtx_add( Sint32 *ofs, VECTOR *a, Uint8 *model, Float t ) ;	/* adds t of a */
extern void vtx_copy( Sint32 *ofs, VECTOR *a, Uint8 *model ) ;

extern MORPH morph[MORPH_PL_MAX] ;
extern FACE_ASK face_ask[MORPH_PL_MAX] ;
extern HAND_ASK hand_ask[MORPH_PL_MAX][2] ;
extern FACE_ONE face_one[MORPH_PL_MAX] ;
extern Sint32 blink_wait[2] ;
extern FACE_WORK face_work[MORPH_PL_MAX] ;
extern FACE_MOVE mouth_work[MORPH_PL_MAX] ;
extern BUST_WORK bust_work[MORPH_PL_MAX] ;
extern HAND_WORK hand_work[MORPH_PL_MAX][2] ;
extern Float elbow_bend[MORPH_PL_MAX][2] ;

extern void morph_init( void ) ;
extern void morph_file_clear( void ) ;
extern void morph_file_set( Sint32 pl ) ;
extern void morph_main( void ) ;
extern void morph_none_init( Sint32 pl ) ;
extern void morph_none_main( Sint32 pl, MORPH *w ) ;
extern void morph_none_draw( MORPH *w ) ;
extern void face_part_init( Sint32 pl ) ;
extern void face_main( Sint32 pl, MORPH *w ) ;
extern void face_draw( MORPH *w ) ;
extern void mouth_init( Sint32 pl ) ;
extern void mouth_main( Sint32 pl, MORPH *w ) ;
extern void mouth_draw( MORPH *w ) ;
extern void bust_main( Sint32 pl, MORPH *w ) ;
extern void bust_draw( MORPH *w ) ;
extern void hand_init( Sint32 pl ) ;
extern void hand2_init( Sint32 pl ) ;
extern void hand_main( Sint32 pl, MORPH *w ) ;
extern void hand2_main( Sint32 pl, MORPH *w ) ;
extern void hand_draw( MORPH *w ) ;
extern void hand2_draw( MORPH *w ) ;
extern void wrist_draw( MORPH *w ) ;
extern void wrist2_draw( MORPH *w ) ;
extern void elbow_main( Sint32 pl, MORPH *w ) ;
extern void elbow2_main( Sint32 pl, MORPH *w ) ;
extern void elbow_draw( MORPH *w ) ;
extern void elbow2_draw( MORPH *w ) ;
extern Sint32 blink_set( Sint32 pl, Sint32 on ) ;
extern Sint32 face_one_set( Sint32 pl, Sint32 time, Sint32 time2 ) ;

extern Sint32 face_set( Sint32 pl, Sint32 no ) ;
#define HAND_BOTH	2		/* hand_shape_set's hand */
extern Sint32 hand_shape_set( Sint32 pl, Sint32 hand, Sint32 shape, Sint32 time ) ;

#endif
