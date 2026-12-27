/* The camera as the other modules see it: what it can be asked for. */
#ifndef CAMERA_H
#define CAMERA_H

#include "types.h"
#include "matrix.h"

#define CAMERA_MAX		3

#define CAM_FOV			35.5F	/* the usual angle of the view, in degrees, */
#define CAM_HIGH		0.975F	/* and the usual height of the eye, and of what it looks at, over the floor */

/* CAMERA.kind: what a camera does */
#define CK_NONE			0		/* none; a scene ends with it, and goes back to CK_FIGHT */
#define CK_MIDDLE		1		/* the middle of the stage, then CK_FIGHT; nothing asks for it */
#define CK_FIGHT		2		/* follows the fight: what the others go back to */
#define CK_SIDE			3		/* the players from the side, simply */
#define CK_STAY			4		/* stays as it is */
#define CK_PL_FLOOR		5		/* a player, from before it as it stood; farther if it goes up */
#define CK_PL_HEAD		6		/* before a player's head and turning with it */
#define CK_PL_CHEST		7		/* and the chest */
#define CK_PL_UP		8		/* a player, going up and down with it */
#define CK_PL_WATCH		9		/* stays, but looks at a player */
#define CK_PLACE		10		/* goes round to where a move will leave the players */
#define CK_TURN			11
#define CK_NEAR			12		/* between the players, from a place near one with no wall before it */
#define CK_OPP			13		/* a player, from beside the other */
#define CK_EDGE			14		/* a fall over the stage's edge */
#define CK_ROUND		15		/* goes round a player in the air until it is down */
#define CK_HIT			16		/* as the picture was, until both players are hit at once; nothing asks for it */
#define CK_REPLAY		17		/* a replay: goes round the two, looking for a place off the walls */
#define CK_WIN			18		/* goes round the winner */
#define CK_WIN_VIEW		19		/* its pose, by one of the pose's own views */
#define CK_WIN_KEY		20		/* the winner, moved with its stick and buttons */
#define CK_LOSER		21		/* the loser at the end: goes down and away from its head */
#define CK_SCRIPT		22		/* runs a small program; none is left in the game */
#define CK_CLIP			23		/* plays a clip of camera_data.c */
#define CK_PATH			24		/* goes along a path */
#define CK_MAX			25

/* CAMERA.shake_kind and shake_next */
#define SHAKE_OFF		0		/* stops it */
#define SHAKE_LONG		1		/* up and down; four of each, the strongest first */
#define SHAKE_LONG_SIDE		5		/* from side to side */
#define SHAKE_SHORT		9
#define SHAKE_SHORT_SIDE	13
#define SHAKE_NONE		0x11	/* no new one is asked for */

/* where a path is laid */
typedef struct CAM_PATH_PLACE {
	VECTOR	pos;
	Sint32	ang;
} CAM_PATH_PLACE;

#define PATH_ON			1		/* a point each frame */
#define PATH_STAY		2
#define PATH_BACK		3
#define PATH_HALF		4		/* two frames a point */
#define PATH_TIME		5		/* each point in its own time */

/* CAM_ARG.flag: what of it is given */
#define CA_PL		0x01	/* the player it is on */
#define CA_NO		0x02	/* which clip or path */
#define CA_FRAME	0x04	/* the frame it starts at */
#define CA_SPEED	0x08
#define CA_PLACE	0x10	/* where the path is laid */
#define CA_TIME		0x20	/* the frames it takes */
#define CA_SIDE		0x40	/* the side it goes to */

/* what a kind is started with: camera_set */
typedef struct CAM_ARG {
	Sint32	on;				/* 00: 0 when there is none */
	Uint32	flag;			/* 04: CA_ */
	Sint32	no;				/* 08 */
	Sint32	arg;			/* 0C */
	Sint32	arg2;			/* 10 */
	CAM_PATH_PLACE	*place;	/* 14 */
} CAM_ARG;

/* a point of the screen, in dots */
typedef struct CAM_DOT {
	Sint32	x;
	Sint32	y;
} CAM_DOT;

/* where a move is seen from */
typedef struct CAM_PLACE {
	Sint32	move;			/* 00: 0xFFFF ends the list */
	Sint16	unk_04;
	Sint16	unk_06;
	VECTOR	pos;			/* 08: where it leaves the one who does it, */
	VECTOR	opp;			/* 14: and the other */
} CAM_PLACE;

/* of the shared work (work.c) */
extern MATRIX view_mtx;				/* the view's matrix */
extern Uint8 cam_side_now;
extern Float pl_dist;				/* between the two players */
extern Sint32 view_ang;			/* the angle the view looks along */
extern Uint8 cam_kind_now;			/* the kind of the camera shown */
extern Sint8 cam_shake_now;			/* and its shake */
extern Sint32 cam_ang_x;			/* the camera's pitch */
extern Sint32 cam_ang_y;			/* the camera's heading: the angle the lever's directions are taken from */
extern Sint32 cam_ang_z;			/* its roll */
extern Float cam_x, cam_y, cam_z;		/* where the view is from */
extern Float cam_look_x;		/* where the camera looks: x, */
extern Float cam_look_y;		/* y */
extern Float cam_look_z;		/* and z */
extern Float cam_fov;			/* and its field of view, in degrees */

extern const CAM_PLACE *cam_place[];		/* by character */
extern CAM_PLACE lie_place[];

/* the camera shown, or any by its number; 0 when there is no such camera */
extern void camera_reset( void ) ;
extern Sint32 camera_start( void ) ;
extern Sint32 camera_open( void ) ;
extern Sint32 camera_close( Sint32 no ) ;
extern Sint32 camera_test_set( Sint32 no, Sint32 on ) ;
extern Sint32 camera_test_get( Sint32 no ) ;
extern Sint32 unk_0C08655C( void ) ;			/* gives 0; nothing calls it */
extern Sint32 camera_set( Sint32 no, Sint32 kind, CAM_ARG *arg ) ;	/* starts a camera on a kind */
extern Sint32 camera_kind_get( Sint32 no ) ;
extern Sint32 camera_kind_next( Sint32 no ) ;
extern Sint32 camera_pos_set( Sint32 no, VECTOR *look, VECTOR *pos ) ;
extern Sint32 camera_now_set( Sint32 no ) ;
extern Sint32 camera_no( void ) ;						/* the camera shown */
extern Sint32 camera_each( Sint32 ( *func )( Sint32 no, Sint32 arg ), Sint32 arg ) ;
extern Sint32 camera_on_ck( Sint32 no ) ;
extern Sint32 camera_shake_set( Sint32 no, Sint32 kind ) ;	/* shakes a camera */
extern Sint32 camera_shake_get( Sint32 no ) ;				/* the shake it is in */

extern Sint32 camera_scroll_set( Sint32 no, CAM_DOT *p ) ;
extern Sint32 camera_scroll_get( Sint32 no, CAM_DOT *p ) ;
extern Sint32 camera_scale_set( Sint32 no, Float scale ) ;
extern const CAM_PLACE *cam_place_get( Sint32 chr, Sint32 move ) ;
extern Sint32 camera_log_num( Sint32 no, Sint32 n ) ;
extern Sint32 camera_time( Sint32 no ) ;
extern Sint32 camera_script_set( Sint32 no ) ;	/* starts a scene, or ends it for -1 */


extern Sint32 view_ang_set( void ) ;
extern Sint32 cam_view_set( Sint32 no ) ;			/* a view's camera and matrices, as they were kept */
extern Sint32 win_view_get( Sint32 pl, Sint32 move, VECTOR *pos ) ;	/* where a pose is seen from */

extern void camera_task( void ) ;

#endif
