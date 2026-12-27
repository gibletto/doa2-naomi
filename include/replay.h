/* The replay: what is kept of each of the last frames of a fight, for it to be shown again. */
#ifndef REPLAY_H
#define REPLAY_H

#include "types.h"
#include "matrix.h"
#include "player.h"
#include "joint.h"
#include "pllook.h"

/* a fighter's place */
typedef struct REPLAY_BODY {
	VECTOR	pos;			/* 00: PL_INFO.x, y and z */
	Uint16	ang;			/* 0C: skel_ang_keep */
	Uint8	edge_drop;		/* 0E: PL_INFO's */
	Uint8	wall_touch;		/* 0F */
	Uint8	slam;			/* 10 */
	Uint8	alive;			/* 11: it has life left */
	Uint8	unk_12[2];
} REPLAY_BODY;

/* its pose. The angles are in the order they are written in */
typedef struct REPLAY_POSE {
	Float	fade;						/* 00: how wide it is drawn, 1 as it is (fade_rate) */
	Float	waist_y;					/* 04 */
	Float	limb_to[LIMB_MAX * 3];		/* 08: LIMB.to */
	Sint16	limb_ang[LIMB_MAX * 5];		/* 38: the turn of its joint (x, y, z), and LIMB.ang_x and ang_y */
	Sint16	body_ang[2 * 3];			/* 60: the turns of the first and third of the body's joints */
	Sint16	look_ang[4];				/* 6C: LOOK.ang_x, ang_y, ang_z and ang_x2 */
	Sint8	flag;						/* 74: REPLAY_ */
	Sint8	tilt_on;					/* 75 */
	Uint8	wall_pushed;				/* 76 */
	Sint8	look_mode;					/* 77: LOOK.mode */
} REPLAY_POSE;

#define REPLAY_OTHER_FOOT	1		/* move_foot is -1 */
#define REPLAY_FOOT			2		/* PL_INFO.foot is set */

/* what it did in the frame: its sounds, face, hands and effects, and the camera's shake its motion asked for */
#define REPLAY_SE_MAX	4

typedef struct REPLAY_ACT {
	VECTOR	tag_pos;				/* 00 */
	Uint16	se[REPLAY_SE_MAX];		/* 0C: 0xFFFF for none */
	Uint16	eff[2];					/* 14: REPLAY_EFF_ and a number, and what goes with it */
	Uint8	hand[2];				/* 18: hand_shape */
	Uint16	face;					/* 1A: face_no */
	Uint8	camera;					/* 1C: how the camera shakes (camera_shake_set), 0xFF for not */
	Uint8	se_num;					/* 1D: the sounds in se, and REPLAY_VOICE */
	Uint8	unk_1E[2];
} REPLAY_ACT;

/* what a player's motion does in the frame, for the replay to keep */
typedef struct REC_FRAME {
	Sint32	se_num;			/* 00 */
	Sint32	voice;			/* 04: snd_chr_voice was called */
	Sint32	se[4];			/* 08 */
	Uint8	unk_18[0x1C - 0x18];	/* not used */
	Uint16	pose_eff;		/* 1c: what pose_eff_set gave, 0xFFFF for none */
	Uint16	wing_mode;		/* 1e: BANKOTSUBOU's wings: wing_mode_set's mode, 0xFFFF for none, */
	Sint16	wing_time;		/* 20: and time */
	Uint8	camera;			/* 22: the camera shake it asks for (SHAKE_), 0xFF for none */
	Uint8	unk_23;			/* not used */
} REC_FRAME;

#define REPLAY_VOICE	0x80		/* snd_chr_voice was called */
#define REPLAY_EFF_NONE	0xFFFF		/* REC_FRAME.pose_eff or .wing_mode: none this frame */
#define REPLAY_CAM_NONE	0xFF		/* REC_FRAME.camera, REPLAY_ACT.camera: no shake */
#define REPLAY_FRAME_NONE	0xFFFF	/* replay_frame_old: none shown yet */
#define REPLAY_STAT_NONE	0xFF	/* replay_mode_old, at first */
#define REPLAY_EFF_POSE	0x1000		/* REC_FRAME.pose_eff */
#define REPLAY_EFF_WING	0x2000		/* REC_FRAME.wing_mode and wing_time */

/* a frame */
typedef struct REPLAY {
	Uint8	stg;					/* 000: the stage slot shown, */
	Uint8	edge_drop_on;			/* 001: edge_drop_on */
	Uint8	part;					/* 002: and stg_part */
	Uint8	unk_3;
	REPLAY_BODY	body[PL_MAX];		/* 004 */
	REPLAY_POSE	pose[PL_MAX];		/* 02C */
	REPLAY_ACT	act[PL_MAX];		/* 11C */
	Uint32	win_bits, win_old;		/* 15C: the windows broken in stg13.c, and the frame before's */
	Uint8	unk_164[0x178 - 0x164];
	Sint32	edge_pl;				/* 178: the camera's CAM_EDGE.pl */
	Uint32	clock;					/* 17C: the round and the time shown; not read */
} REPLAY;

#define REPLAY_MAX		300			/* the frames kept: five seconds */
#define REPLAY_SAVE_MAX	8			/* and the replays put by */

/* they go round this buffer, and those put by lie behind it */
#define REPLAY_BUF			( ( REPLAY * )0x0CA20000 )
#define REPLAY_SAVE( no )	( ( REPLAY * )( 0x0CA40000 + ( no ) * 0x20000 ) )

extern REC_FRAME rec_frame[PL_MAX];
extern Sint8 replay_jump ;			/* this frame doesn't follow on from the last: all is set again */
extern Sint8 replay_new ;			/* the frame is shown for the first time, and is heard */
extern Sint8 replay_back ;			/* it runs backwards */
extern Sint8 replay_skipped ;		/* the last frame was jumped to, past others */
extern Sint16 replay_no ;			/* the newest frame in the buffer, */
extern Sint16 replay_mark ;			/* the one the fight ended with, */
extern Sint16 replay_end ;			/* and the last one a replay shows */
extern Sint16 replay_now_no ;		/* the frame shown, */
extern Sint16 replay_next_no ;		/* the one after it, */
extern Float replay_rate ;			/* and how far it is on the way there */
extern REPLAY *replay_to ;			/* the frame being written */
extern REPLAY *replay_now ;
extern REPLAY *replay_next ;
extern Sint8 replay_slot ;			/* where the last one was put by */
extern Float replay_time_old ;		/* replay_time, */
extern Uint16 replay_frame_old ;	/* and replay_frame, a frame before */
extern Uint8 replay_mode_old ;		/* fight_stat a frame before */
extern Uint8 unk_0C25935B[17] ;		/* never used */

extern void replay_init( void ) ;
extern void rec_se_set( Sint32 pl, Sint32 no ) ;
extern void replay_main( void ) ;
extern void replay_start( void ) ;
extern void replay_close( void ) ;
extern void replay_fit( Sint32 pl ) ;
extern Sint32 replay_stg_set( Sint32 on ) ;
extern void replay_write( void ) ;
extern void replay_read( void ) ;
extern void replay_put( Sint32 pl ) ;
extern void replay_get( Sint32 pl ) ;
extern void look_ang_mix( LOOK *l, Sint16 *now, Sint16 *next, Float rate ) ;
extern void replay_copy( REPLAY *to, REPLAY *from, Sint32 no, Sint32 n ) ;
extern void replay_save_all( Sint32 slot ) ;
extern void replay_save( Sint32 slot ) ;
extern void replay_load( Sint32 back ) ;
extern void replay_save_no( Sint32 slot ) ;
extern void replay_load_no( Sint32 slot ) ;

#endif
