/* What the storyboards are written in (conte_data.c, made by tools/contegen.py): the instructions, their numbers,
   and the tables those go into. */
#ifndef CONTE_DATA_H
#define CONTE_DATA_H

#include "types.h"
#include "matrix.h"
#include "hud.h"

#define CONTE_MAX		75

/* an instruction: what it does and up to three numbers */
typedef struct CONTE_OP {
	Sint16	op;				/* 0: CN_ */
	Sint16	arg[3];			/* 2 */
} CONTE_OP;

enum {
	CN_WAIT,				/* 00: frames */
	CN_RESTART,				/* 01: from the start again */
	CN_LOOP_START,			/* 02 */
	CN_LOOP,				/* 03: back to the place kept */
	CN_END,					/* 04: the next storyboard, if one is to follow, or the end */
	CN_WAIT_CMD,			/* 05: 1: until the moves of CN_CMD are over */
	CN_TIME_RESET,			/* 06 */
	CN_WAIT_TIME,			/* 07: until so many frames after CN_TIME_RESET */
	CN_UNK_08,				/* 08: sets a byte that nothing reads */
	CN_WAIT_KEY,			/* 09: until the service switch */
	CN_CPU_WAIT,			/* 0a: whether the frame loop waits for the CPU's count */
	CN_WAIT_LOAD,			/* 0b: 0 until the loader is done, 1 until the partner has come or gone */
	CN_TASK_START = 0x10,	/* the fight's tasks */
	CN_TASK_KILL,
	CN_TASK_PAUSE,
	CN_TASK_RESTART,
	CN_HUD,					/* 14: 0: starts the 2D drawing's task; else ends the fight's */
	CN_LOAD_WAIT = 0x20,	/* 0 a fighter: which, character and costume; 1 a stage: slot, stage */
	CN_LOAD_START,			/* 21: the same, without waiting */
	CN_NOP,
	CN_SOUND,				/* 23: number, CNS_ */
	CN_VOICE_LOAD,			/* 24: character */
	CN_VOICE_FREE,
	CN_LOAD,				/* 26: CNL_, side or stage, character and costume */
	CN_VOICE_SET,			/* 27: the voices of the fighters shown (1) or to come (0); side, 2 for both */
	CN_NEXT_LOAD,			/* 28: what the next fight needs */
	CN_TALK_LOAD,			/* 29: a talk's number, -1 for both fighters' voices */
	CN_EXT_LOAD,			/* 2a: a scene's own effects */
	CN_LOAD_ALONE,			/* 2b: CN_LOAD, without a tag match's motions */
	CN_INIT = 0x30,
	CN_PL_INIT,				/* 31 */
	CN_PL_PLACE,			/* 32: player, place in conte_place */
	CN_STEP,				/* 33: the step of the fight (fight_stat) */
	CN_PL_RESET,			/* 34 */
	CN_CHR = 0x40,			/* player, character, costume (CNC_) */
	CN_ENTRY,				/* 41: player, whether a person plays it */
	CN_SLOT,				/* 42: 0, data slot, player; or 1, stage slot */
	CN_LIFE,				/* 43: player, life */
	CN_SHOW,				/* 44: player, 2 for the stage; shown */
	CN_LIFE_DEC,				/* 45: player, whether it loses life (life_dec) */
	CN_JUDGE,				/* 46: the round is judged or not (rule_off) */
	CN_ROUND_TIME,			/* 47: seconds and fraction */
	CN_MOVE,				/* 48: player, move */
	CN_TEAM,				/* 49: which, character, costume */
	CN_CHANGE_SLOT,			/* 4a: 0 player: to its other data slot; 1: the stage's */
	CN_TEAM_SET,			/* 4b: 1 the one shown, 0 the one to come; side, character and costume */
	CN_CHANGE = 0x50,		/* 0: the partner of a side comes in; 1 stage slot */
	CN_CMD,					/* 51: both players placed, and their moves (cmd_place_tbl) */
	CN_HOLD,				/* 52: the game is held */
	CN_VSYNC,				/* 53: vertical blanks to a frame */
	CN_SE,					/* 54 */
	CN_CAMERA,				/* 55: 0, camera, clip; 1, camera, path in conte_path */
	CN_HUD_OFF,				/* 56: the 2D drawing is left out */
	CN_CAMERA_SCENE,		/* 57 */
	CN_MODE,				/* 58: game_mode */
	CN_PARTNER_LEAVE,		/* 59: player */
	CN_STG14,				/* 5a: which of stage 14's sequences plays (stg14_seq) */
	CN_LOOK,				/* 5b: place in conte_look, -1 for none; player: where it looks */
	CN_SHADOW_OFF,				/* 5c: no shadows */
	CN_FADE,				/* 5d */
	CN_FACE_ONE,				/* 5e: player, frames, frames back: the face's first shape */
	CN_HAND,				/* 5f: player and hand (2 for both), shape, frames */
	CN_LIGHT,				/* 60 */
	CN_LIGHT_PART,			/* 61 */
	CN_FACE,				/* 62: player, face */
	CN_SPRITE,				/* 63: CNP_, sprite, its place in conte_spr or conte_spr_to */
	CN_LOG,					/* 64: the time is kept */
	CN_UNK_65,				/* 65: sets a number that nothing reads */
	CN_FIGHT,				/* 66: the fighters fight in it (conte_fight) */
	CN_ANNOUNCE,				/* 67: announce_no */
	CN_COLOR,				/* 68 */
	CN_STG_BIT,				/* 69: a bit of stg_bits */
	CN_TEX_SWAP,				/* 6a: conte_tex_swap */
	CN_FLY,					/* 6b: stage 22's: 0, way; 1 the end */
	CN_TONE,				/* 6c: player, tone, rate: of the skin */
	CN_SCENE,				/* 6d: scene_now */
	CN_VOLUME,				/* 6e: the music's: frames or CNV_, volume */
	CN_STG_PART,			/* 6f: back to the stage's first part, whatever the numbers */
	CN_GAZE,				/* 70: gaze, player, frames */
	CN_SHAKE,				/* 71: the camera's */
	CN_MONO,				/* 72: everything is grey (mono_on) */
	CN_SCENE_FIGHT,				/* 73: it runs on into the fight (scene_fight) */
	CN_POLY_CUT,				/* 74: 1 or 0, which of conte_cut */
	CN_MAX
};

/* CN_SOUND: */
#define CNS_SE			0
#define CNS_BGM_LOAD	1
#define CNS_BGM			2
#define CNS_STOP		3
#define CNS_NEXT		( -1 )	/* the number: the next stage's music */

/* CN_LOAD: a fighter, a stage, or a movie's sprites. The first two for CN_LOAD_WAIT, CN_SLOT, CN_CHANGE_SLOT and
   CN_CHANGE too */
#define CNL_CHR			0
#define CNL_STG			1
#define CNL_SPR			2

/* a character: */
#define CNC_PL			( -1 )	/* the one the player chose */
#define CNC_OPP			( -2 )	/* the opponent */

/* and a costume: */
#define CNC_COS_PL		( -1 )	/* the player's */
#define CNC_COS_OPP		( -2 )	/* the opponent's */
#define CNC_COS_ANY		( -3 )	/* one or the other, by whose the character is */
#define CNC_COS_OTHER	( -4 )	/* not the player's */

/* a character and a costume in one number */
#define CNC( chr, cos )	( ( chr ) << 8 | ( ( cos ) & 0xFF ) )

/* CN_SPRITE: */
#define CNP_SET			0
#define CNP_END			1
#define CNP_MOVE		2
#define CNP_STOP		3

/* CN_VOLUME, in place of the frames: */
#define CNV_INIT		( -1 )
#define CNV_SET			( -2 )
#define CNV_STOP		( -3 )		/* the change stops where it is, */
#define CNV_GO			( -4 )		/* and goes on */

/* CN_WAIT_LOAD: */
#define CNW_LOAD		0
#define CNW_TAG			1

/* CN_CAMERA: */
#define CNM_CLIP		0
#define CNM_PATH		1

/* what conte_load loads: each player's character and costume, and the stage */
typedef struct CONTE_LOAD {
	Sint8	chr0, costume0;	/* 0 */
	Sint8	chr1, costume1;	/* 2 */
	Sint8	stg;			/* 4 */
} CONTE_LOAD;

/* where a player is put */
typedef struct CONTE_PLACE {
	Float	x, y, z;		/* 00: y is the floor's, whatever this says */
	Sint32	ang;			/* 0c */
	Sint32	move_ang;		/* 10 */
	Sint32	dir;			/* 14 */
} CONTE_PLACE;

/* where a camera's path is laid: at a player (0, 1) or in the stage, and which path */
typedef struct CONTE_PATH {
	Sint16	pl;				/* 0 */
	Sint16	no;				/* 2 */
} CONTE_PATH;

/* conte_data.c, made by tools/contegen.py */
extern CONTE_LOAD *conte_load_tbl[CONTE_MAX] ;
extern CONTE_OP *conte_tbl[CONTE_MAX] ;
extern CONTE_PLACE conte_place[] ;
extern VECTOR conte_look[] ;
extern SPR_ANIM conte_spr[] ;
extern SPR_TO conte_spr_to[] ;
extern CONTE_PATH conte_path[] ;

extern VECTOR gaze_point[];		/* the places the gazes' scripts look at (pllook.c) */

#endif
