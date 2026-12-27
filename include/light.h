/* The lights (light.c): the one each fighter is drawn in, the four that light the models of a scene,
   and the two editors they were made with. */
#ifndef LIGHT_H
#define LIGHT_H

#include "types.h"
#include "chr_id.h"
#include "player.h"
#include "matrix.h"

typedef struct ARGB_F {
	Float	a, r, g, b;
} ARGB_F;

enum {
	COL_A, COL_R, COL_G, COL_B
};

/* one of the lights of the multi-light models */
typedef struct SPOT_LIGHT {
	VECTOR	pos;			/* 0x00 */
	Float	ambient[4];		/* 0x0C */
	Float	color[4];			/* 0x1C */
	Sint32	rx, ry;			/* 0x2C */
	Uint16	kind;			/* 0x34 */
} SPOT_LIGHT;

/* a light over a whole model: NML, normal models */
typedef struct NML_LIGHT {
	Float	ambient;		/* 00 */
	Float	r, g, b;		/* 04: the colour the model is drawn in */
	Sint32	rx, ry;			/* 10: its height and heading */
} NML_LIGHT;

#define RX_KEEP		0xFFFF	/* rx: the height it has */

/* one of the two lights of a fighter who shines (shine_chr): it adds the camera's heading */
typedef struct SHINE_LIGHT {
	Float	gray;			/* 00: its ambient */
	Float	r, g, b;		/* 04 */
	Sint32	rx, ry;			/* 10 */
} SHINE_LIGHT;

#define SHINE_MAX		2
#define SHINE_POSE		13		/* poses, two lights each; the first is for the fighter shown before the first round */

/* what a storyboard does to the scene's light */
enum {
	NML_STAY, NML_SET, NML_MOVE
};

typedef struct NML_CMD {
	NML_LIGHT	to;			/* 00 */
	Uint16	cmd;			/* 18: NML_ */
	Uint16	time;			/* 1a: the frames it takes to get there */
} NML_CMD;

/* and to one of the four lights of its models: MLT, multi-light models */
enum {
	MLT_STAY = 3, MLT_SET, MLT_MOVE, MLT_OFF
};

typedef struct MLT_CMD {
	VECTOR	pos;			/* 00 */
	Float	ambient[4];		/* 0c */
	Float	color[4];			/* 1c */
	Sint32	rx, ry;			/* 2c */
	Uint16	no;				/* 34: which light (mlt_slot): 0..3 one with a direction, 4..7 a place */
	Uint16	cmd;			/* 36: MLT_ */
	Uint16	time;			/* 38 */
} MLT_CMD;

/* SPOT_LIGHT's kind */
#define ML_OFF		0
#define ML_DIR		2		/* from a direction */
#define ML_POS		3		/* from a place */

/* MLT_CMD.no: the last of those with a direction */
#define MLT_DIR_LAST	3

#define ML_PL		4		/* the first four of ml_light, the fighters' and a scene's; then the stage's four, */
#define ML_FADE		8		/* and one for each player as the lights go back */

#define NML_CMD_MAX	113
#define MLT_CMD_MAX	604

/* of the shared work (work.c) */
extern Uint8 mlt_on;

/* the work, in its order: light.c has edit_back before it */
extern NML_CMD nml_cmd ;		/* what the scene's light does, */
extern MLT_CMD mlt_cmd[ML_PL] ;		/* and its models' four */
extern NML_LIGHT scene_light ;
extern SPOT_LIGHT ml_light[ML_FADE + PL_MAX] ;
extern NML_LIGHT pl_light[PL_MAX + 1] ;	/* the players', and the partner's */
extern Sint8 mlt_menu ;			/* the editor's light, 0 to pick one */
extern Sint8 mlt_menu_no ;
extern Sint8 nml_menu ;
extern Sint8 nml_menu_no ;
extern Uint8 light_end_old ;	/* win_pose, intro_pl and fight_stat last frame */
extern Uint8 light_intro_old ;
extern Uint8 light_step_old ;
extern Uint8 light_chr_old[PL_MAX] ;	/* and the characters */
extern Uint16 light_fade ;		/* frames until the lights are back */
extern Uint8 light_move_old ;		/* scene_fight last frame */
extern Float unk_0C2438E8 ;		/* cleared, never used */

/* the lights' data (build/gen/light_data.c) */
extern Uint8 shine_chr[CHR_MAX] ;						/* the fighters who may shine */
extern SHINE_LIGHT *shine_pose_tbl[CHR_MAX] ;			/* their lights, two for each pose */
extern NML_LIGHT chr_select_light[CHR_MAX] ;				/* the fighters' on the select screen */
extern NML_CMD nml_cmd_tbl[NML_CMD_MAX] ;				/* what the storyboards do to a scene's light, */
extern MLT_CMD mlt_cmd_tbl[MLT_CMD_MAX] ;				/* and to its models' */
extern Sint32 mlt_slot[8] ;								/* which of ml_light MLT_CMD.no is */
extern NML_LIGHT chr_light_tbl[CHR_MAX] ;				/* the fighters' own */

extern void light_init( void ) ;
extern void light_main( void ) ;			/* each frame */
extern void scene_light_put( void ) ;		/* hand the library a scene's light */
extern void light_conte_init( void ) ;		/* a scene's, as it begins */
extern void light_conte_end( void ) ;
extern void light_nml_set( Sint32 no ) ;	/* do nml_cmd_tbl's */
extern void light_mlt_set( Sint32 no ) ;	/* and mlt_cmd_tbl's */
extern Sint32 light_mlt_edit( void ) ;		/* the editors, 0 once left */
extern Sint32 light_nml_edit( void ) ;
extern void light_mlt_menu_init( void ) ;	/* start them from the menu */
extern void light_nml_menu_init( void ) ;
extern void light_edit_back( void ) ;		/* the dark board under an editor's numbers */
extern void ml_light_set( Sint32 stg ) ;	/* hand the library the fighters' lights, or the stage's */
extern void ml_light_end( Sint32 stg ) ;	/* and take them away */
extern void light_pl_put( Sint32 pl ) ;		/* the light a fighter is drawn in */
extern void light_chr_set( void ) ;			/* the fighters' own lights */
extern void light_partner_set( void ) ;		/* and the partner's */
extern void light_reset( void ) ;
extern void light_scene_put( void ) ;		/* a scene's */
#define AMBIENT_PUT( ambient )	nlObjPutSetGlobalAmbience( ambient )

#endif
