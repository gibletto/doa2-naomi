/* The cameras' own work, for camera.c, camkind.c and their tables: where a view is and where it goes, and
   what each kind of camera keeps. */
#ifndef CAMWORK_H
#define CAMWORK_H

#include "types.h"
#include "matrix.h"
#include "player.h"
#include "camera.h"
#include "camclip.h"

/* the angles from one point to another, and the distance */
typedef struct CAM_ANG {
	Sint32	x;
	Sint32	y;
	Sint32	z;
	Float	dist;
} CAM_ANG;

/* where a view is from and what it looks at. It is kept twice, as the two points and as the angles
   and distance between them: view_calc makes the one from the other */
typedef struct CAM_VIEW {
	VECTOR	pos;			/* 00 */
	Float	unk_0C;
	VECTOR	look;			/* 10 */
	Float	look_high;		/* 1C: how high over the floor it looks, less CAM_HIGH */
	CAM_ANG	ang;			/* 20: from what is looked at to pos */
	Float	fov;			/* 30: degrees */
	Float	roll;			/* 34: degrees */
} CAM_VIEW;

/* CAMERA.to_calc and now_calc: what view_calc finds */
#define VIEW_POS		0		/* pos, from look, the angles and the distance */
#define VIEW_ANG		1		/* the angles and the distance, from pos and look */
#define VIEW_LOOK		2		/* look, from pos, the angles and the distance */

/* a path a camera goes along: a table of points, each with its time */
typedef struct CAM_PATH {
	const VECTOR	*pos;		/* 00 */
	const VECTOR	*look;		/* 04 */
	const Float	*fov;		/* 08 */
	const Float	*roll;		/* 0C */
	const Sint32	*time;		/* 10: frames to the next */
} CAM_PATH;

/* what follows the last point */
#define PATH_END		1.0e20F

/* a camera on a path */
typedef struct CAM_PATH_WORK {
	CAM_PATH	now;		/* 00: the point it left */
	CAM_PATH_PLACE	place;	/* 14 */
	Sint32	step;			/* 24: how it goes along: PATH_, 0 if there is none */
	Sint32	frame;			/* 28: which point that is */
	Sint32	time;			/* 2C: frames left to the next */
} CAM_PATH_WORK;

/* an instruction of CK_SCRIPT's program (script_main), in the shapes it takes */
typedef struct CAM_OP {
	Uint8	op;				/* 0: CS_ */
	Uint8	no;				/* 1: what it sets, a value or a register */
	Uint8	b;				/* 2: two more registers */
	Uint8	c;				/* 3 */
} CAM_OP;

typedef struct CAM_OP_NUM {
	Uint8	op;
	Uint8	no;
	Sint16	n;				/* 2: a number */
} CAM_OP_NUM;

typedef struct CAM_OP_LONG {
	Uint8	op;
	Uint8	no;
	Uint8	b;
	Uint8	c;
	Sint32	n[2];			/* 4: the numbers after it */
} CAM_OP_LONG;

/* which byte of an instruction is what */
#define CO_OP	0
#define CO_NO	1
#define CO_B	2
#define CO_C	3
#define CO_VAL	4		/* CS_MOVE_RT's registers */
#define CO_TIME	6

#define CAM_SCRIPT_REG	6
#define CAM_SCRIPT_VAL	4		/* ang.x, ang.y, ang.dist and how high it looks */

typedef struct CAM_SCRIPT_WORK {
	union {
		const CAM_OP	*op;
		const CAM_OP_NUM	*num;
		const CAM_OP_LONG	*l;
		const Uint8	*b;			/* by CO_ */
	} pc;					/* 00: the next instruction */
	Sint32	wait;			/* 04: frames to wait first */
	Sint32	time;			/* 08: what left was at the start */
	Sint32	left;			/* 0C: frames left; then the kind is next */
	Sint32	shift;			/* 10: how far it looks off the middle to the player, of 0x2000 */
	Sint32	reg[CAM_SCRIPT_REG];	/* 14 */
	Sint8	mode[CAM_SCRIPT_VAL];	/* 2C: how a value goes to its end: CSM_ */
	Sint16	frame[CAM_SCRIPT_VAL];	/* 30 */
	Sint16	total[CAM_SCRIPT_VAL];	/* 38: the frames it takes */
	Uint8	unk_40;			/* 40: CS_SET's third; not read */
	Uint8	flip;			/* 41: left and right change */
	Uint8	unk_42[2];
	Sint32	next;			/* 44: CK_ */
} CAM_SCRIPT_WORK;

/* how long a kind lasts, in frames */
typedef struct CAM_TIME {
	Sint32	left;			/* 00 */
	Sint32	total;			/* 04 */
} CAM_TIME;

/* and one that counts them up */
typedef struct CAM_COUNT {
	Sint32	time;			/* 00 */
	Sint32	count;			/* 04 */
} CAM_COUNT;

/* the way round a player to look from, and how far */
typedef struct CAM_ROUND {
	Sint32	ang;			/* 00 */
	Float	dist;			/* 04 */
} CAM_ROUND;

/* CAM_EDGE.kind, by the stage */
enum {
	EK_NONE = -1,
	EK_CHURCH,
	EK_OPERA,
	EK_HILLS,
	EK_CAVE,
	EK_WATER,
	EK_SPIRAL,
	EK_VALLEY
} ;

/* a fall over a stage's edge, down to its next part */
typedef struct CAM_EDGE {
	Sint16	kind;			/* 00: how the stage's is shown (EK_) */
	Sint16	pl;				/* 02: who falls, PL_MAX for both */
	Sint16	step;			/* 04: the view it has come to */
	Sint16	step_old;		/* 06 */
	Sint32	work;			/* 08: the frames of the step, or the angle it is seen from */
} CAM_EDGE;

/* round a pose of the winner's */
typedef struct CAM_WIN {
	Float	tag;			/* 00: how far it looks from the winner to a partner that is coming or going */
	Sint32	time;			/* 04 */
	Sint32	count;			/* 08 */
} CAM_WIN;

/* the winner's pose by one of its own views (win_view) */
typedef struct CAM_WIN_VIEW {
	Sint32	ang;			/* 00: PL_INFO.ang as it began */
	Sint32	count;			/* 04 */
	Sint32	no;				/* 08: which of the pose's views */
	Sint16	chr;			/* 0C */
	Sint16	costume;		/* 0E: PL_INFO.costume */
	Sint16	pose;			/* 10 */
	Sint16	foot;			/* 12: PL_INFO.foot: the pose is the other way round */
} CAM_WIN_VIEW;

/* goes round to one side of the players */
typedef struct CAM_TURN {
	Sint32	time;			/* 00: the frames it takes */
	Sint32	count;			/* 04: and those gone */
	Sint16	back;			/* 08: to their other side */
	Sint16	by_ang;			/* 0A: by the angles, not the two points */
	Sint32	far;			/* 0C: the angle is less than half a turn */
} CAM_TURN;

struct CAMERA_WORK ;

#define CAM_LOG_MAX		32		/* the frames CAMERA.log goes back */

/* a camera */
typedef struct CAMERA {
	CAM_VIEW	now;		/* 000 */
	CAM_VIEW	to;			/* 038: where it goes */
	CAM_VIEW	base;		/* 070 */
	CAM_VIEW	div;		/* 0A8: what part of the way it goes each frame, one over each of these */
	CAM_VIEW	old2;		/* 0E0: now, two frames ago, */
	CAM_VIEW	old;		/* 118: and one */
	CAM_VIEW	disp;		/* 150: as it is shown, shaken */
	MATRIX	mtx;			/* 188 */
	VECTOR	scroll;			/* 1C8: how far the picture is moved on the screen */
	VECTOR	scale;			/* 1D4: and how much larger it is */
	VECTOR	lift;			/* 1E0: added to both of the view's points as it is shown */
	Float	look_shift;		/* 1EC: how far it looks along the line between the players: always 0 */
	Float	lean;			/* 1F0: how far CK_FIGHT looks off the middle to a player */
	Uint8	unk_1F4[0x210 - 0x1F4];
	const Sint32	*shake;		/* 210: the shake's list, at this frame */
	Uint8	shake_on;		/* 214 */
	Uint8	shake_side;		/* 215: from side to side, not up and down */
	Sint8	shake_kind;		/* 216: SHAKE_ */
	Sint8	shake_next;		/* 217: the one asked for */
	Sint32	rnd;			/* 218: which of the kinds a move may have is next */
	Sint32	turn;			/* 21C: how far it turns round the players this frame */
	Uint8	turn_fast;		/* 220 */
	Uint8	unk_221;
	Uint16	to_calc;		/* 222: VIEW_ */
	Uint16	now_calc;		/* 224 */
	Uint8	kind;			/* 226: CK_, as asked for, */
	Uint8	kind_now;		/* 227: and as it runs */
	Uint8	kind_old;		/* 228: a frame ago */
	Uint8	unk_229;
	Sint16	unk_22A;		/* 22A: only ever cleared */
	Uint8	start;			/* 22C: the kind has just been set */
	Uint8	reset;			/* 22D */
	Uint8	on;				/* 22E */
	Uint8	step_on;		/* 22F: now goes to to */
	Uint8	cut;			/* 230: at once */
	Uint8	near_ck;		/* 231: it is kept from coming too near */
	Uint8	floor_ck;		/* 232: it is kept over the floor, */
	Uint8	wall_ck;		/* 233: before the walls, */
	Uint8	look_ck;		/* 234: and what it looks at off them */
	Uint8	near;			/* 235: it has been NEAR_DIST off, and may come no nearer now */
	Uint8	lift_on;		/* 236: it is raised for the picture to end at the floor, */
	Uint8	lift_old;		/* 237: and was a frame ago */
	Float	dist_to;		/* 238 */
	Uint16	unk_23C;		/* 23C: counted down, never set */
	Uint8	pl;				/* 23E: the player it is on */
	Uint8	stat_old;		/* 23F-243: the game's state as the last frame left it: fight_stat, */
	Uint8	intro_pl_old;	/* 240: intro_pl, */
	Uint8	edge_drop_old;	/* 241: edge_drop_on, */
	Uint8	play_stat_old;	/* 242: play_stat, which is not read, */
	Uint8	announce_old;	/* 243: and announce_no */
	Uint8	pushed;			/* 244: a player is pushed off a wall (wall_pushed) */
	Uint8	side_set;		/* 245 */
	Uint8	side;			/* 246: it is behind the line between the players: left and right change */
	Uint8	side_old;		/* 247 */
	Uint8	side_far;		/* 248: the same, of the line kept in CAMERA_WORK.line */
	Uint8	test;			/* 249: the test camera, moved with the buttons; waits this many frames first */
	Uint8	kind_ck;		/* 24A: moves may ask for kinds */
	Uint8	unk_24B;
	CAM_TIME	place_time;	/* 24C: CK_PLACE's */
	CAM_SCRIPT_WORK	script;	/* 254: CK_SCRIPT's */
	CAM_PATH_WORK	path;	/* 29C: CK_PATH's */
	CAM_CLIP_WORK	clip;	/* 2CC: CK_CLIP's */
	CAM_TURN	turn_to;	/* 504: CK_TURN's */
	CAM_COUNT	near_time;	/* 514: CK_NEAR's */
	CAM_COUNT	opp_time;	/* 51C: CK_OPP's */
	CAM_EDGE	edge;		/* 524: CK_EDGE's */
	CAM_WIN		win;		/* 530: CK_WIN's */
	Sint32	loser_time;		/* 53C: CK_LOSER's: how long it has run */
	CAM_WIN_VIEW	win_view;	/* 540: CK_WIN_VIEW's */
	Sint16	unk_554;			/* 554: only ever cleared */
	Uint8	unk_556[2];
	struct CAMERA_WORK	*work;	/* 558 */
	Sint32	no;				/* 55C: which of the cameras this is */
	Sint16	still;			/* 560 */
	Sint16	log_no;			/* 562: the place in log to write */
	Uint8	log[CAM_LOG_MAX];		/* 564 */
} CAMERA;

/* a player, as the camera follows it */
typedef struct CAM_PL {
	VECTOR	pos;			/* 00: where it was as its partner was called */
	Sint8	hit;			/* 0C: it is hit, guards or reels */
	Sint8	move_new;		/* 0D: its move, or hit, isn't last frame's */
	Sint8	tag;			/* 0E: its partner is coming in for it */
	Sint8	line_keep;		/* 0F: its move keeps the line between the players as it was */
} CAM_PL;

/* and as it was a frame ago */
typedef struct CAM_PL_OLD {
	VECTOR	pos;			/* 00 */
	Uint16	life;			/* 0C */
	Uint16	move;			/* 0E */
	Uint8	entry;			/* 10 */
	Uint8	att_hit;		/* 11 */
	Uint8	hit_now;		/* 12: PL_INFO.hit */
	Uint8	act;			/* 13 */
	Uint8	hit;			/* 14: CAM_PL's */
	Uint8	combo_on;		/* 15 */
	Uint8	combo;			/* 16 */
	Uint8	tag;			/* 17 */
} CAM_PL_OLD;

/* a move that turns the players about without the cameras taking the new sides */
typedef struct CAM_LINE {
	Sint8	chr;			/* 0: -1 ends the list */
	Sint8	hit;			/* 1: CAM_PL.hit */
	Sint16	move;			/* 2 */
} CAM_LINE;

/* a way of coming in that has clips of its own */
typedef struct APPEAR_CLIP {
	Sint16	chr;			/* 0: -1 ends the list */
	Sint16	move;			/* 2 */
	Sint32	no[2];			/* 4: the clip, by main_pl */
} APPEAR_CLIP;

/* a move that asks for a kind */
typedef struct CAM_ASK {
	Sint32	hit;			/* 00: CAM_PL.hit; 2 ends the list */
	Sint32	move;			/* 04 */
	Float	wall;			/* 08: above 0, the wall must be farther than this; below 0, nearer */
	Sint32	kind;			/* 0C: CK_ */
	Sint32	no;				/* 10: CAM_ARG's */
	Sint32	arg;			/* 14 */
} CAM_ASK;

#define CAM_ASK_END		2

/* the same for a move that has just hit the other */
typedef struct CAM_ASK_HIT {
	Uint32	move;			/* 00: 0xFFFF ends the list */
	Sint32	unk_04;
	Sint32	unk_08;
	Float	wall;			/* 0C */
	Sint32	kind;			/* 10 */
	Sint32	no;				/* 14 */
} CAM_ASK_HIT;

typedef struct CAMERA_WORK {
	CAMERA	cam[CAMERA_MAX];	/* 0000 */
	CAM_PL	pl[PL_MAX];		/* 108C */
	CAM_PL_OLD	old[PL_MAX];	/* 10AC */
	Uint8	unk_10DC[0x1164 - 0x10DC];
	Sint32	line;			/* 1164: view_ang, but as it was before a move that turns it */
	Sint8	win_view_no;	/* 1168: the view for CK_WIN_VIEW, -1 for none (win_view_get) */
	Sint8	now;			/* 1169: the camera shown, -1 for none */
	Uint8	hold;			/* 116A: game_hold */
	const CAM_CUE	*scene;		/* 116C */
	Sint32	scene_time;		/* 1170 */
} CAMERA_WORK;

/* cam_view_set: the view of a picture drawn over the screen */
#define CAM_VIEW_FLAT	0x7FFFFFFF

/* an end of a win pose's view: from where round the player */
typedef struct WIN_VIEW_POS {
	Sint32	x, y;			/* 00: the angles */
	Float	roll;			/* 08 */
	Float	fov;			/* 0C */
	Float	dist;			/* 10 */
} WIN_VIEW_POS;

/* a view of a win pose, from one place to another */
typedef struct WIN_VIEW {
	WIN_VIEW_POS	from, to;	/* 00 */
	Sint32	time;			/* 28: frames */
} WIN_VIEW;

/* the views a pose may have, and a character's poses: first those all have, then its own */
#define WIN_VIEW_ALL	5			/* how many all have */

typedef struct WIN_VIEW_LIST {
	const WIN_VIEW	*const *view;
	Sint16	num;
} WIN_VIEW_LIST;

typedef struct WIN_VIEW_CHR {
	const WIN_VIEW_LIST	*const *list;
	Sint16	num;
} WIN_VIEW_CHR;

/* how long each button of the test camera is held: 0 to 1 */
typedef struct TEST_KEY_TIME {
	Float	up;				/* 00 */
	Float	down;
	Float	right;
	Float	left;
	Float	b1;				/* 10 */
	Float	b3;
} TEST_KEY_TIME;

/* turns a roll to the same angle within half a turn, by way of x */
#define ROLL_WRAP( r, x ) \
	if( 180.0F < r ) { \
		x = r ; \
		x = nlFraction( x * ( 1.0F / 360.0F ) ) * 360.0F ; \
		if( x > 180.0F ) x = x - 360.0F ; \
		r = x ; \
	} \
	if( -180.0F > r ) { \
		x = 0.0F - r ; \
		x = nlFraction( x * ( 1.0F / 360.0F ) ) * 360.0F ; \
		if( x > 180.0F ) x = x - 360.0F ; \
		r = 0.0F - x ; \
	}

extern TEST_KEY_TIME test_key_time;
extern CAMERA_WORK camera_work;
extern CAM_LINE camera_line[];
extern APPEAR_CLIP appear_clip[];
extern const CAM_ASK *cam_ask_chr[];		/* by character, first */
extern CAM_ASK cam_ask_all[];
extern const CAM_ASK *cam_ask_chr2[];	/* and after those of all */
extern CAM_ASK cam_ask_all2[];
extern const CAM_ASK_HIT *cam_ask_hit[];
extern Sint32 cam_wall_react[];
#define SHAKE_LIST_END	0xFFFF			/* the end of one of cam_shake */
extern const Sint32 *cam_shake[];
extern Sint32 cam_shake_num;
extern const CAM_PATH *cam_path[];
extern const CAM_OP *cam_script[];	/* CK_SCRIPT's: none is left */
extern const WIN_VIEW_CHR *win_view[];	/* by character */

/* the places to look at the players from, on either side of the line between them */
extern Sint32 side_pos_get( VECTOR *a, VECTOR *b, VECTOR *right, VECTOR *left ) ;
extern Sint32 lie_wall_ck( Sint32 pl, Sint32 side ) ;	/* a wall is too near for the one who lies to be seen from this side */

extern void camera_kind( CAMERA *cam ) ;		/* runs the one it has (camkind.c) */
extern Sint32 lie_view_ang( PL_INFO *info ) ;

/* a step of a value to its goal, and the distance between two places over the floor */
extern void ease_to( Float *v, Float goal, Float min, Float div, Float max ) ;
extern void ease_ang( Sint32 *v, Sint32 to, Sint32 min, Sint32 div, Sint32 max ) ;	/* the same for an angle */
extern Float len_xz( Float x0, Float z0, Float x1, Float z1 ) ;

#endif
