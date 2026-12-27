/* The 2D drawing over the picture, and the sprites' textures it puts in. */
#ifndef HUD_H
#define HUD_H

#include "types.h"

/* the task's work */
typedef struct HUD_WORK {
	Sint16	state;			/* 00: game_state, */
	Sint16	step;			/* 02: fight_stat */
	Sint16	stg;			/* 04: and the stage as they were a frame before */
	Uint8	disp;			/* 06: hud_disp */
	Sint8	anim;			/* 07: conte_on a frame before */
	Uint8	on;				/* 08: the fight's are to be drawn */
	Uint8	unk_9[3];
} HUD_WORK;

/* a sprite the scenes show and move. The first seven are those a move can change, in their order */
typedef struct SPR_ANIM {
	Float	x, y, z;		/* 00 */
	Float	sx, sy;			/* 0c */
	Float	ang;			/* 14: in degrees */
	Float	alpha;			/* 18 */
	Sint32	attr;			/* 1c */
	Sint32	time;			/* 20: the frames it has left, -1 for no end */
	Sint16	no;				/* 24: what it is, in spr_type */
	Sint16	set;			/* 26: it is shown; in one to be copied, SPR_SET_ */
} SPR_ANIM;

#define SPR_ANIM_MAX	8
#define SPR_MOVE_NUM	7

/* what an SPR_ANIM or SPR_TO sets */
#define SPR_SET_X		0x001
#define SPR_SET_Y		0x002
#define SPR_SET_Z		0x004
#define SPR_SET_SX		0x008
#define SPR_SET_SY		0x010
#define SPR_SET_ANG		0x020
#define SPR_SET_ALPHA	0x040
#define SPR_SET_ATTR	0x080
#define SPR_SET_TIME	0x100
#define SPR_SET_NO		0x200

/* where a sprite's numbers go */
typedef struct SPR_TO {
	Sint32	set;			/* 00: which: SPR_SET_ */
	Float	to;				/* 04 */
	Sint32	time;			/* 08: in so many frames */
	Sint32	unk_C;
} SPR_TO;

/* a piece of a texture */
typedef struct SPR_UV {
	Float	u, v;			/* 00 */
	Float	w, h;			/* 08 */
} SPR_UV;

/* the work, in its order */
extern SPR_ANIM spr_anim[SPR_ANIM_MAX] ;
extern Sint32 unk_0C2C57CC[3] ;		/* never used */
extern HUD_WORK hud_work ;
extern Sint32 hud_disp ;

extern void hud_task( void ) ;
extern Sint32 spr_select_init( Sint32 a ) ;
extern Sint32 spr_ending_init( Sint32 a ) ;
extern void spr_anim_init( void ) ;
extern void spr_anim_draw( void ) ;
extern Sint32 spr_anim_set( Sint32 no, SPR_ANIM *src ) ;
extern Sint32 spr_anim_end( Sint32 no ) ;
extern Sint32 spr_anim_move( Sint32 no, SPR_TO *to ) ;
extern Sint32 spr_anim_stop( Sint32 no ) ;
extern Sint32 hud_reset( void ) ;
extern Sint32 hud_item_init( Sint32 a ) ;
extern Sint32 unk_0C0D9C46( Sint32 a ) ;		/* both take a 0, which they do not use */
extern Sint32 unk_0C0D9C4A( Sint32 a ) ;
/* figures that rise from a place in the fight: points, or life got back */
#define POINT_LIFE		0
#define POINT_SCORE		1
#define POINT_SMALL		2
extern Sint32 point_set( struct VECTOR *pos, Sint32 kind, Sint32 num ) ;

/* the kinds of counter the display names (disp_hit) and a survival game scores (score_hit) */
#define HM_COUNTER			1
#define HM_COUNTER_THROW	2
#define HM_COUNTER_HOLD		3
#define HM_HI_COUNTER		4
#define HM_HI_THROW			5
#define HM_HI_HOLD			6
#define HM_MAX				7

/* what the display is told a player can answer (hud_hold_set) */
#define GRIP_THROW	1
#define GRIP_HOLD	2

extern Sint32 hud_game_draw( HUD_WORK *p ) ;
extern Sint32 hud_game_init( HUD_WORK *p ) ;

/* the palettes, 16 colours each, and the numbers they are loaded at */
#define PAL_COLORS		16
#define PAL_LOAD( no, pal )	nlSetPaletteData( ( no ) * PAL_COLORS, pal, PAL_COLORS )
enum {
	PALNO_TEXT_WHITE = 2, PALNO_TEXT_RED, PALNO_TEXT_GREEN, PALNO_TEXT_BLUE,
	PALNO_RAMP_WHITE, PALNO_RAMP_RED, PALNO_RAMP_GREEN, PALNO_RAMP_BLUE,
	PALNO_GLINT, PALNO_GLINT2, PALNO_GLINT3,
	PALNO_FADE_BLACK, PALNO_FADE_BLUE, PALNO_FADE_ORANGE, PALNO_FADE_RED,
	PALNO_FADE_WHITE, PALNO_FADE_YELLOW, PALNO_FADE_GREEN,
	PALNO_FIGURE, PALNO_FADE_WHITE2, PALNO_FADE_WHITE3
};
extern Uint16 pal_text_white[16] ;
extern Uint16 pal_text_red[16] ;
extern Uint16 pal_text_green[16] ;
extern Uint16 pal_text_blue[16] ;
extern Uint16 pal_ramp_white[16] ;
extern Uint16 pal_ramp_red[16] ;
extern Uint16 pal_ramp_green[16] ;
extern Uint16 pal_ramp_blue[16] ;
extern Uint16 pal_glint[16] ;
extern Uint16 pal_glint2[16] ;
extern Uint16 pal_glint3[16] ;
extern Uint16 pal_fade_black[16] ;
extern Uint16 pal_fade_blue[16] ;
extern Uint16 pal_fade_orange[16] ;
extern Uint16 pal_fade_red[16] ;
extern Uint16 pal_fade_white[16] ;
extern Uint16 pal_fade_yellow[16] ;
extern Uint16 pal_fade_green[16] ;
extern Uint16 pal_figure[16] ;
extern Uint16 pal_fade_white2[16] ;
extern Uint16 pal_fade_white3[16] ;

extern SPR_UV announce_uv[] ;		/* the words over a fight, by AUV_: 0 to 9 are figures */
extern SPR_UV announce_uv2[] ;		/* and by AUV2_ */
enum {
	AUV_CONTINUE = 10, AUV_GAME_OVER, AUV_GET_READY, AUV_TIME_UP, AUV_WINNER, AUV_YOU_LOSE, AUV_DRAW,
	AUV_DOUBLE_KO, AUV_FINAL_SET,
	AUV_1ST,					/* to "9th" */
	AUV_SET = 28, AUV_FIGHT, AUV_SEMI_FINAL, AUV_FINAL_MATCH
};
enum {
	AUV2_GREAT, AUV2_GREATEST, AUV2_SUDDEN_DEATH, AUV2_CHALLENGER,
	AUV2_CONGRATULATIONS,		/* not used */
	AUV2_KO, AUV2_REPLAY,
	AUV2_PICTURE				/* what stands before the small REPLAY, in texture 0x140 */
};
extern void announce_time_set( Sint32 no, Sint32 time ) ;	/* the frames left of the words shown */
extern SPR_UV msg_uv[] ;			/* the figures of the messages, from 2 to 30, and their words, by MUV_ */
enum {
	MUV_HIT_COMBO = 29, MUV_COUNTER, MUV_BLOW, MUV_THROW, MUV_HOLD,
	MUV_HOLD2, MUV_HOLD3,		/* the same again; not used */
	MUV_CRITICAL, MUV_CLOSE, MUV_COMBO, MUV_HIT, MUV_HI,
	MUV_HIGH					/* not used */
};
extern SPR_UV credit_uv[] ;
extern SPR_UV score_uv[] ;
/* its places: */
#define SUV_CHANCE			0		/* the words of chance_disp */
#define SUV_DIGIT			2		/* the score's 0 to 9, */
#define SUV_SIDE			12		/* and what goes before the side's number */
#define SUV_LIFE_NONE		15		/* shown when no life is got back */
#define SUV_LIFE			17		/* before life got back, */
#define SUV_POINT_DIGIT		19		/* a point's 0 to 9 */
#define SUV_POINT_SIGN		29		/* and the sign before them; */
#define SUV_LIFE_DIGIT		30		/* the same for life */
#define SUV_LIFE_SIGN		40
extern Uint16 demo_year_tex[32][64] ;		/* the attract mode's "2000", a picture (tools/yeargen.py) */
extern Float face_uv[][2] ;			/* where each fighter's face is */


/* the words by a player's side, for the hits of plmain.c (hudgame.c) */
extern void disp_near_hit( Uint8 pl ) ;
extern void disp_stun( Uint8 pl ) ;
extern void disp_hit( Uint8 pl, Uint8 kind ) ;
extern void disp_hold( Uint8 pl ) ;
extern Sint32 efc_blend_init( Sint32 a ) ;
extern Sint32 fix_obj_make( Sint32 obj_num ) ;

#endif
