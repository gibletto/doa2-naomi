/* Drawing the fighters: which of a character's models stand for its bones, and the work the modules
   that draw it share. Everything goes by the data slot (PL_INFO.slot), 0 to 3. */
#ifndef PLDRAW_H
#define PLDRAW_H

#include "types.h"
#include "sega.h"
#include "model.h"
#include "matrix.h"
#include "player.h"
#include "view.h"

/* what a part list's word is: a list of models, or a table for one of the modules, whose address follows. Any
   other word is itself the address of a list of models */
#define PART_KIND( d )	( ( d ) & 0xFFFFF000 )
#define PART_LIST		0xFFFF0000
#define PART_ENV		0xFFFF1000
#define PART_MOVE		0xFFFF2000
#define PART_SWAP		0xFFFF3000
#define PART_SHINE		0xFFFF4000

/* in a list of models: what those after it are for */
#define PART_BONE		0xFE
#define PART_FC			0xFC
#define PART_SHADOW		0xFB
#define PART_FD			0xFD
#define PART_EXTRA		0xFA
#define PART_EYE		0xF9
#define PART_NONE		0xFF	/* the end */

#define EXTRA_MAX		4
#define ENV_MAX			15		/* the models over a character's joints */
#define TEX_SWAP_MAX	8

/* textures a character changes for others, for good or while a scene has it so */
typedef Uint8 TEX_SWAP ;
#define TEX_SWAP_STATE		0		/* SWAP_ to start with */
#define TEX_SWAP_SKIP		1		/* the model that has both, left as it is */
#define TEX_SWAP_OBJ_NUM	2		/* how many models have them, */
#define TEX_SWAP_OBJ		3		/* from this one */
#define TEX_SWAP_TEX_NUM	4
#define TEX_SWAP_TEX( tbl, k )	( &( tbl )[5 + ( k ) * 2] )	/* a texture's number, and the other's */

#define SWAP_SCENE		1		/* only while the storyboard has it so */
#define SWAP_ALWAYS		2
#define SWAP_DONE		0x80	/* added once it is */

/* the colours a texture's shine takes */
typedef struct SHINE_TBL {
	Sint32	tex;			/* 0 */
	Float	color[2][3];	/* 4: while pl_shine is 1, and otherwise */
} SHINE_TBL;

/* a model over a joint, and the two bones it joins; it is drawn on the first */
typedef struct ENV_PART {
	Sint32	*obj;			/* 0: NULL ends them */
	void	*data;			/* 4: how its points follow two bones (envpart.c) */
	Uint8	unk_08[0xC - 0x8];
	Sint8	bone;			/* C */
	Sint8	bone2;			/* D */
	Uint8	unk_0E[2];
} ENV_PART;

/* SLOT_DRAW.light */
#define SL_NONE		0		/* it never shines */
#define SL_OFF		1
#define SL_ON		2		/* its models have the first of SHINE_TBL's colours */

/* whose body each data slot has, and the work of its drawing */
typedef struct SLOT_DRAW {
	Uint8	chr;
	Uint8	costume;
	Uint8	light;			/* SL_ */
	Uint8	swap;			/* how its textures are swapped, */
	Uint8	*swap_tbl;		/* and by which list (a TEX_SWAP) */
} SLOT_DRAW;

/* of the shared work (work.c) */
/* pl_shine: which of its things a fighter has in hand or on it, and what shines; each value by who has it */
#define SHINE_NONE		0
#define SHINE_HOLD		1		/* HELENA, HAYABUSA, KASUMI, BANKOTSUBOU: a thing is in the hand */
#define SHINE_HOLD2		2		/* KASUMI: in the other grip */
#define SHINE_OPEN		2		/* HELENA: its lid is open, */
#define SHINE_SHUT		3		/* and falls shut */
#define SHINE_SELECT	1		/* GENFU: on the select screen */
#define SHINE_EFF		1		/* BASS and ZACK: a pose effect asks for it */
#define SHINE_SCENE		2		/* BASS, ZACK, BANKOTSUBOU: in a scene that has conte_tex_swap */
extern Uint8 pl_shine[CHR_SLOT_MAX] ;
extern POLY_CUT poly_cut ;

extern SLOT_DRAW slot_draw[];
extern Uint8 draw_bone[CHR_SLOT_MAX][BONE_MAX] ;		/* the model of each bone */
extern Uint8 draw_shadow[CHR_SLOT_MAX][BONE_MAX] ;		/* the one that throws its shadow */
extern Uint8 unk_0C2C2C40[CHR_SLOT_MAX][BONE_MAX] ;		/* the parts after a PART_FD in a model's list; never read */
extern Uint8 draw_extra[CHR_SLOT_MAX][EXTRA_MAX] ;		/* the ones that fly about it in a pose (poseeff.c) */
extern Uint8 draw_eye[CHR_SLOT_MAX][2] ;				/* the eyes */
extern Uint8 draw_odd;			/* 0 and 1 by turns, a frame each, but while the game is held */
extern MATRIX env_mtx ;									/* the view's, inverted, in env_draw; others work in it too */
extern SHINE_TBL *chr_shine[CHR_SLOT_MAX] ;
extern Uint32 swap_tex_adr[CHR_SLOT_MAX][TEX_SWAP_MAX][2] ;	/* where TEX_SWAP's textures are */
extern ENV_PART env_part[CHR_SLOT_MAX][ENV_MAX] ;

extern Uint32 **model_part_tbl[] ;

/* a character's part lists, one for each costume (part_NAME.c) */
extern Uint32 *part_zack[], *part_tina[], *part_jannlee[], *part_ein[], *part_hayabusa[], *part_kasumi[] ;
extern Uint32 *part_genfu[], *part_helena[], *part_leon[], *part_bass[], *part_mam[], *part_leifang[] ;
extern Uint32 *part_ayane[], *part_wakabass[], *part_roland[], *part_bankotsubou[] ;

/* pldraw.c */
extern void pl_draw_task( void ) ;
extern void tag_draw_ck( void ) ;
extern Sint32 model_num_get( Sint32 slot ) ;
extern Uint32 model_tex_get( Sint32 slot ) ;
extern void model_color_set( Sint32 slot, Float *color, Sint32 obj_no, Sint32 no, Sint32 shade ) ;
extern void model_color_set_one( Sint32 slot, Float *color, Sint32 obj_no, Sint32 no, Sint32 shade ) ;
extern void model_strip_color_set( Sint32 slot, Float *color, Sint32 obj_no, Sint32 no, Sint32 shade ) ;
extern void model_cull_off( Sint32 slot, Sint32 obj_no ) ;

/* plset.c */
extern void slot_draw_set( Sint32 pl, Sint32 slot ) ;				/* ready for a new character */
extern void slot_draw_init( void ) ;
extern void slot_draw_reset( void ) ;
extern void slot_draw_end( void ) ;

/* plput.c */
extern void pl_put( Sint32 pl ) ;									/* draws a fighter */
extern void env_draw( Sint32 slot, MATRIX *mtx ) ;
extern void chr_shine_set( Sint32 slot, SHINE_TBL *tbl ) ;
extern void tex_swap_set( Sint32 slot, TEX_SWAP *tbl ) ;
extern void tex_swap_main( Sint32 slot ) ;
extern void bone_put( Sint32 slot, MATRIX *mtx ) ;
extern void eye_put( Sint32 slot, MATRIX *mtx ) ;

/* envpart.c */
extern void env_part_set( Sint32 slot, Uint32 *tbl ) ;
extern void env_part_clear( Sint32 slot ) ;
extern void env_part_put( Sint32 slot, MATRIX *mtx ) ;
extern void env_part_draw( Sint32 slot, MATRIX *mtx ) ;

extern void chr_color_set( Sint32 slot, SLOT_DRAW *w ) ;	/* chrcolor.c */
extern void obj_put_ml( Sint32 *obj ) ;		/* obj_put_lit by the multi-light */

#endif
