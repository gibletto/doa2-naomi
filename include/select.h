/* The select screen (select.c): the mode, the fighters and their costumes, and a versus game's
   stage. */
#ifndef SELECT_H
#define SELECT_H

#include "types.h"
#include "chr_id.h"
#include "player.h"
#include "nlspr.h"

#define TEAM_MAX		5		/* the places a side has in team_chr and sel_chr */

/* the modes in mode_list */
enum {
	SEL_STORY,
	SEL_TIME,
	SEL_SURV,
	SEL_TAG,
	SEL_MODE_MAX
};

/* the screen's steps (SEL_WORK.step) */
enum {
	SS_MODE,
	SS_CHR,
	SS_STG,
	SS_MAX
};
#define SS_NONE			0xFF	/* step_old: no step before */

/* SEL_STEP.state */
#define SEL_OPEN		0		/* its pictures come in, */
#define SEL_ON			1		/* it takes the players' keys, */
#define SEL_CLOSE		2		/* and they go out */

/* the buttons as the screen takes them (sel_key) */
#define SK_UP			0x1000
#define SK_RIGHT		0x2000
#define SK_DOWN			0x4000
#define SK_LEFT			0x8000
#define SK_B1			0x0080
#define SK_B2			0x0040
#define SK_B3			0x0020
#define SK_BUTTON		( SK_B1 | SK_B2 | SK_B3 )

typedef struct SEL_KEY {
	Uint16	on;				/* 0: held */
	Uint16	trg;			/* 2: just pressed */
	Uint16	rep;			/* 4: the same, and again while it is held */
	Uint16	cnt;			/* 6: the frames it has been held */
} SEL_KEY;

#define ORDER_NONE		0xFF	/* SEL_PL.order: no place yet */

/* a side's */
typedef struct SEL_PL {
	Uint8	on;				/* 00: it is played */
	Uint8	chr;			/* 01: the fighter under the cursor, */
	Sint8	costume;		/* 02: and the costume */
	Uint8	*costume_num;	/* 04: how many each fighter has */
	Sint8	cur;			/* 08: the cursor's place in chr_list */
	Uint8	cur_cnt;		/* 09: 16 as the cursor moves; not read */
	Sint8	cost[CHR_MAX];	/* 0a: each fighter's costume, a place in its costume_list */
	Uint8	num;			/* 21: the fighters chosen */
	Uint8	unk_22;			/* 22: only ever cleared */
	Uint8	order_on;
	Uint8	order_num;
	Uint8	order_cur;
	Uint8	order[TEAM_MAX];	/* each one's place in the team, ORDER_NONE until it has one */
	Uint8	order_old;			/* 2b: order_on a frame before */
	Uint8	team[TEAM_MAX][2];	/* 2c: each fighter chosen, and its costume */
	Sint32	time;			/* 38: the frames it has been in */
	Sint32	wait;			/* 3c: the frames before it can choose */
	Sint32	cur_time;
	Sint32	done_time;
	Sint32	num_time[TEAM_MAX];
	Sint32	camera;			/* 5c: the one that shows its fighter */
	Float	costume_open;	/* 60: how far the costumes' column is open: 1 down, -1 up */
	Sint32	show_no;		/* 64: the data slot of the fighter shown, */
	Sint32	show_old;		/* 68: and of the one before it, -1 for none */
	Sint32	ready;			/* 6c: its fighter is there */
	Sint8	mode;			/* 70: the mode it has chosen (MODE_) */
	Uint8	posed;
} SEL_PL;

/* a step's */
typedef struct SEL_STEP {
	Sint32	time;			/* 0: the frames gone */
	Sint32	limit;			/* 4: the frames left to choose in */
	Sint16	wait;			/* 8: once it is chosen, the frames until it closes */
	Sint16	end;			/* a: it is chosen */
	Sint16	state;			/* c: SEL_OPEN.. */
	Sint16	cnt;			/* e: the frames left of the state */
} SEL_STEP;

typedef struct SEL_WORK {
	SEL_PL	pl[PL_MAX];		/* 000 */
	SEL_STEP st[SS_MAX];	/* 0e8 */
	Sint8	mode_num;		/* 118: the modes in mode_list */
	Uint8	tag_on;			/* 119: a tag battle is one of several */
	Sint8	side;			/* 11a: who picks the mode */
	Uint8	unk_11B;		/* 11b: not read */
	Uint8	step;			/* 11c: SS_ */
	Uint8	step_old;		/* 11d: SS_NONE to set the step up again */
	Uint8	step_next;
	Uint8	chr_num;		/* 11f: the fighters in chr_list */
	Uint8	mode;			/* 120: SEL_STORY.. */
	Sint8	mode_no;		/* 121: its place in mode_list */
	Uint8	stg;			/* 122 */
	Sint8	stg_no;			/* 123: the stage's place in sel_stg */
	Uint8	num;			/* 124: the fighters each side chooses */
	Uint8	cost_ck;
	Uint8	both;			/* 126: two started the game together */
	Uint8	vs;				/* 127: the two choose different modes: they fight each other */
	Uint8	mode_old;		/* 128: mode_sel as the screen came */
	Sint32	show_stg_old;	/* 12c: show_stg as it began; not read */
	Sint32	time;			/* 130 */
	Sint32	camera;			/* 134 */
	Uint8	stg_on;			/* 138: the stage under the cursor is shown */
	Sint8	stg_slot;		/* 139: the data slot it is in, */
	Sint8	stg_slot_old;	/* 13a: and the one shown before it, -1 for none */
	Sint32	name_time;		/* 13c: the frames its name has been there */
	Sint32	stg_time;		/* 140: and the stage */
	Sint8	stg_sel;		/* 144: the stage chosen, -1 for none */
} SEL_WORK;

/* a dark band: its corner, its size, its depth and how dark it is */
typedef struct {
	Float	x, y;
	Float	w, h;
	Float	z;
	Float	alpha;
} SEL_BAR;

/* an arrow up or down */
typedef struct {
	Float	x, y;
	Float	w, h;
	Float	z;
	Float	alpha;
	Sint32	down;
} SEL_ARROW;

/* a side's fighter being loaded: its state is the next step (chr_load_tbl) */
typedef struct SEL_CHR_LOAD {
	Sint32	chr;			/* 00: -1 for none */
	Sint32	costume;		/* 04 */
	Sint32	state;			/* 08: CHR_LOAD_ */
	Sint32	req;			/* 0c: the loader's request it uses */
	Sint32	slot;			/* 10: the data slot it goes to */
} SEL_CHR_LOAD;

#define CHR_LOAD_EP_ADT		2
#define CHR_LOAD_RELOC		5
#define CHR_LOAD_MODEL		6
#define CHR_LOAD_END		11

/* and the stage under the cursor (stg_load_tbl) */
typedef struct SEL_STG_LOAD {
	Sint32	stg;			/* 0 */
	Sint32	state;			/* 4 */
	Sint32	req;			/* 8 */
	Sint32	slot;			/* c */
} SEL_STG_LOAD;

#define STG_LOAD_END		4
#define STG_LOAD_MAX		1

/* the loader (sel_load_task) */
#define SEL_REQ_MAX			2

typedef struct SEL_LOAD_REQ {
	Sint32	on;				/* 0: asked for */
	Uint32	adr;			/* 4 */
	Sint32	file;			/* 8: a file number */
	Sint32	busy;			/* c: being read */
} SEL_LOAD_REQ;

typedef struct SEL_LOAD {
	Sint32	busy;			/* 00: the DMA is running */
	Sint32	now;			/* 04: the request being read, -1 for none */
	Sint32	next;			/* 08: the one to look at first */
	struct {
		Sint32	a, b;
	} unk_0C[4];					/* 0c: not read */
	SEL_LOAD_REQ req[SEL_REQ_MAX];	/* 2c */
} SEL_LOAD;

/* a continue's screen (cont_sel_task) and its steps */
#define CONT_HALF		6				/* its fighters are in two rows of six */

enum {
	CS_MODE,
	CS_CHR,							/* a tag battle's second fighter */
	CS_END
};

typedef struct CONT_WORK {
	SEL_STEP st[CS_END];	/* 00 */
	Sint32	mode_num;		/* 20: the modes in mode_list */
	Sint32	chr_num;		/* 24: the fighters in cont_chr_list */
	Sint32	step;			/* 28: CS_ */
	Sint32	step_next;		/* 2c: the one after it */
	Float	costume_open;	/* 30: as SEL_PL's */
	Uint8	*costume_num;	/* 34: how many costumes each fighter has */
	Sint16	mode_no;		/* 38: the cursor's place in mode_list */
	Sint16	cur;			/* 3a: and in cont_chr_list */
	Sint8	cost[CHR_MAX];	/* 3c: each fighter's costume */
	Sint8	mode_list[SEL_MODE_MAX];	/* 53: the modes that are open (SEL_STORY..) */
	Sint8	tex_on;			/* 57: the screen is shown: its pictures take the fight's place */
} CONT_WORK;

/* sel_step: the step of the select screen now */
#define SEL_STEP_NONE	0
#define SEL_STEP_MODE	1
#define SEL_STEP_CHR	2
#define SEL_STEP_STG	3

/* of the shared work (work.c) */
extern Uint8 sel_step;			/* SEL_STEP_ */
extern Uint8 cont_sel_on;
extern Uint8 cont_sel_ok;

extern SEL_WORK sel_work ;
extern SEL_KEY sel_key[PL_MAX] ;
extern Uint8 mode_list[SEL_MODE_MAX] ;	/* the modes that are open */
extern Uint8 chr_list[CHR_MAX] ;		/* the fighters there are, by their places, */
extern Uint8 chr_costume_num[CHR_MAX] ;
extern Uint8 costume_num_a[CHR_MAX] ;
extern Uint8 costume_num_b[CHR_MAX] ;
extern Uint8 *chr_costume[CHR_MAX] ;	/* and each one's costumes */
extern Sint32 unk_0C2431C0 ;		/* set, never read */
extern Uint32 unk_0C2431C4 ;		/* set, never read */
extern NLSPR sel_spr ;
extern NLSPR arrow_spr ;
extern SEL_CHR_LOAD sel_chr_load[PL_MAX] ;
extern Sint32 slot_tex_on[] ;			/* a slot's textures are loaded */
extern Sint16 slot_chr[] ;				/* the fighter whose moves are in a slot, -1 for none */
extern Sint16 chr_load_cnt[PL_MAX][CHR_LOAD_END] ;	/* the frames each step has taken */
extern SEL_STG_LOAD sel_stg_load[] ;
extern Sint32 stg_tex_on[] ;
extern SEL_LOAD sel_load ;
extern CONT_WORK cont_work ;
extern Uint8 cont_chr_list[CHR_MAX] ;	/* the fighters by their places, */
extern Uint8 cont_chr_place[CHR_MAX] ;	/* and each one's place */
extern Uint8 cont_costume_num_b[CHR_MAX] ;
extern Uint8 cont_costume_num_a[CHR_MAX] ;
extern Uint8 *cont_chr_costume[CHR_MAX] ;

/* the motions three of the fighters pose in, by their place there (sel_motion_load) */
#define SEL_MOTION		0x0CB40000

#define SEL_MOT_STAND	3		/* the motion a fighter stands in on this screen, */
#define SEL_MOT_POSE	14		/* and the one three of them pose in */

extern void mode_sel_task( void ) ;
extern void cont_sel_task( void ) ;	/* the mode and the fighter chosen again at a continue */
extern Sint32 mode_sel_main( SEL_WORK *wk ) ;
extern Sint32 chr_sel_main( SEL_WORK *wk ) ;
extern Sint32 stg_sel_main( SEL_WORK *wk ) ;
extern void mode_sel_end( SEL_WORK *wk ) ;		/* the mode chosen is the game's */
extern Sint32 costume_new_ck( SEL_WORK *wk, Uint8 pl ) ;
extern Sint32 costume_find( Sint16 costume, Uint8 pl, SEL_WORK *wk ) ;

extern Sint16 mode_now( SEL_WORK *wk ) ;		/* the mode the cursor is on (SEL_STORY..) */

#endif
