/* The select screen: the mode, the fighters and their costumes, a versus
   game's stage, and the fighters shown behind it. */
#include "select.h"
#include "types.h"
#include "file_id.h"
#include "matrix.h"
#include "nlspr.h"
#include "sega.h"
#include "angle.h"
#include "chr_id.h"
#include "task.h"
#include "player.h"
#include "plpos.h"
#include "pldraw.h"
#include "model.h"
#include "camera.h"
#include "hitmap.h"
#include "stg.h"
#include "wind.h"
#include "file.h"
#include "modelobj.h"
#include "chr_load.h"
#include "system.h"
#include "key.h"
#include "sound.h"
#include "sprite.h"
#include "hud.h"
#include "gamenow.h"
#include "stg_id.h"
#include "announce.h"
#include "game.h"
#include "continue.h"
#include "motion.h"
#include "plwork.h"
#include "fight.h"
#include "reloc.h"
#include "light.h"
#include "plmorph.h"
#include "scroll.h"
#include "stgnow.h"
#include "team.h"
#include "view.h"

/* the tasks of its own, in the place of a fight's */
#define TASK_FILE_LOAD	5				/* chr_load_task, then stg_load_task */
#define TASK_SEL_LOAD	6
#define TASK_SEL_DRAW	13

#define BGM_SELECT		15

#define TEX_BUF			( ( void * )0xADE00000 )	/* files, on their way to where they go */
#define TEX_BUF2		( ( void * )0xADE60000 )
#define PATCH_BUF		( ( void * )0xADF00000 )
#define PATCH_MEM		0x0DF00000		/* the same through the cache */
#define LOAD_ADDR( adr )	( ( void * )( ( adr ) | 0xA0000000 ) )	/* an address past the cache */

/* the stage the fighters are shown in, and the one shown first */
#define SEL_STG			STG_DANGER_ZONE2
#define SEL_STG_FIRST	STG_EDITOR

#define SEL_TIME_MAX	7200			/* the counts of frames stop here, */
#define STEP_TIME_MAX	3600			/* and a step's here */
#define OPEN_TIME		32				/* the frames a step's pictures take to come in, and to go out */
#define SEL_LIMIT( sec )	( ( sec ) * 60 + 59 )	/* the frames to choose in, by the first number shown */

/* a key held is taken again after REP_WAIT frames, and then every REP_STEP */
#define REP_WAIT		32
#define REP_STEP		4

/* the cursors and what they are on grow bright and dim, 48 degrees a frame, from the dimmest */
#define BLINK_ANG( t )	( ( t ) * DEG( 48 ) + DEG( 180 ) )

#define CLIP_STG		267				/* the clip the stage behind is seen by, */
#define CLIP_CHR		241				/* and each fighter, until it is loaded */

#define SPR_PROF_TEX_OFS	0x100		/* where in the texture memory the fighters' data go */

/* the pictures that are drawn by number */
#define TEX_TITLE_CHR	0				/* the steps' titles */
#define TEX_TITLE_MODE	17
#define TEX_TITLE_STG	71
#define TEX_TURN_J		15				/* with two players: the words on the side that says */
#define TEX_TURN_E		76				/* whether it is a tag battle, in Japanese and English, */
#define TEX_TURN2_J		16				/* and on the other's, when that one then has to say so */
#define TEX_TURN2_E		77
#define TEX_NOT_TAG		18				/* and the two answers */
#define TEX_TAG			20
#define TEX_CUR_1P		55
#define TEX_CUR_2P		56
#define TEX_TIME		68				/* the numbers of the time */
#define TEX_BAR			417
#define TEX_BAR_EDGE	422

#define SEL_STG_HALF	5				/* the stages are in two rows of five */

#define TEX_FILE		0x0DE00000		/* TEX_BUF through the cache, where the loader puts files */

#define STG_NAME_MAX	42

#define SEL_HALF( wk )	( ( ( wk )->chr_num + 1 ) / 2 )	/* the fighters are in two rows */


/****************************************************************/
/*			Data												*/
/****************************************************************/
/* the costumes each fighter has */
Uint8 costume_num_tbl[CHR_MAX] = {
	3, 2, 3, 2, 3, 3, 2, 2, 2, 2, 1, 1, 4, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1
} ;

/* those who can't be chosen */
Uint8 chr_ng[] = { MAM, RAIDOU, INDIA, COTINA, BERSERK, RIVAL, GENRA, BOSS } ;

/* the fighters in the screen's order */
Uint8 chr_order[] = {
	KASUMI, GENFU, TINA, ZACK, JANNLEE, AYANE, HAYABUSA, HELENA, BASS, LEON, LEIFANG, EIN
} ;

Uint8 costume_std[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 } ;
Uint8 costume_kasumi[] = { 0, 1, 2, 4, 3, 5, 6, 7, 8, 9 } ;

/* and each one's costumes in their order */
Uint8 *costume_list[CHR_MAX] = {
	costume_std, costume_std, costume_std, costume_std, costume_std, costume_kasumi,
	costume_std, costume_std, costume_std, costume_std, costume_std, costume_std,
	costume_std, costume_std, costume_std, costume_std, costume_std, costume_std,
	costume_std, costume_std, costume_std, costume_std, costume_std
} ;

/* a fighter's rival: whom a side is given at first when it plays against the other */
Uint8 chr_rival[] = {
	LEON, BASS, LEIFANG, AYANE, KASUMI, HAYABUSA, HELENA, GENFU, ZACK, TINA, HELENA, AYANE,
	JANNLEE, EIN, COTINA, BERSERK, LEON, AYANE, WAKABASS, INDIA, KASUMI, GENFU, BANKOTSUBOU
} ;

/* the stages a versus game can have */
Sint16 sel_stg[] = {
	STG_WHITE_STORM, STG_DEATH_VALLEY, STG_DANGER_ZONE, STG_OPERA, STG_CHURCH,
	STG_AERIAL_GARDEN, STG_MIYAMA, STG_SPIRAL, STG_DRAGON_HILLS, STG_BIO_LAB
} ;

/* not used; the last two are one string for want of a comma */
char *mode_name[] = { "STORY", "TIME ATTACK", "SURVIVAL" "TAG BATTLE" } ;

/* not used */
Uint8 mode_no_tbl[] = { MODE_STORY, MODE_TIME, MODE_SURVIVAL, MODE_TAG } ;

char *chr_name[CHR_MAX] = {
	"ZACK", "TINA", "JANN-LEE", "EIN", "HAYABUSA", "KASUMI", "GEN-FU", "HELENA", "LEON", "BASS",
	"HELENA MAM", "RAIDOU", "LEI-FANG", "AYANE", "WAKA BASS", "INDIA", "ROLAND", "BANKOTSUBOU",
	"CoTINA", "BERSERK", "RIVAL", "GENRA", "BOSS"
} ;

/* the costumes with the secret ones, */
Uint8 costume_num_tbl2[CHR_MAX] = {
	3, 2, 3, 2, 3, 4, 2, 2, 2, 2, 1, 1, 4, 3, 1, 1, 1, 1, 1, 1, 1, 1, 1
} ;

/* and all that were made */
Uint8 costume_num_max[CHR_MAX] = {
	3, 3, 3, 2, 3, 6, 2, 3, 2, 2, 1, 1, 4, 3, 1, 1, 1, 1, 1, 1, 1, 1, 1
} ;

/* each mode's picture, large */
Sint32 mode_tex[SEL_MODE_MAX] = {
	78, 21, 19, 20
} ;

/* and its words */
Sint16 mode_word_tex[SEL_MODE_MAX] = {
	72, 75, 73, 74
} ;

/* the cursors, one a side */
Sint32 cur_tex[PL_MAX] = {
	TEX_CUR_1P, TEX_CUR_2P
} ;

/* the costumes' numbers, twice over: only the first five are used */
Sint32 costume_tex[10] = {
	29, 30, 31, 32, 33,
	29, 30, 31, 32, 33
} ;

/* the fighters' faces */
Sint32 face_tex[CHR_MAX] = {
	70, 69, 36, 38, 57, 37, 34, 35, 27, 26, 35, 38,
	39, 25, 26, 39, 35, 38, 69, 38, 38, 38, 38
} ;

/* their names */
Sint32 name_tex[CHR_MAX] = {
	54, 52, 47, 49, 51, 48, 44, 45, 43, 42, 40, 40,
	50, 41, 40, 40, 40, 40, 40, 40, 46, 40, 40
} ;

/* how wide each name is */
Float name_w[CHR_MAX] = {
	99.0f, 83.0f, 166.0f, 60.0f, 172.0f, 126.0f, 124.0f, 137.0f,
	94.0f, 96.0f, 74.0f, 74.0f, 151.0f, 110.0f, 74.0f, 74.0f,
	74.0f, 114.0f, 74.0f, 74.0f, 74.0f, 74.0f, 74.0f
} ;

/* and the texture it is in */
Float name_tex_w[CHR_MAX] = {
	128.0f, 128.0f, 256.0f, 64.0f, 256.0f, 128.0f, 128.0f, 256.0f,
	128.0f, 128.0f, 128.0f, 128.0f, 256.0f, 128.0f, 128.0f, 128.0f,
	128.0f, 128.0f, 128.0f, 128.0f, 128.0f, 128.0f, 128.0f
} ;

/* their data, in Japanese and in English */
Sint16 prof_tex_j[CHR_MAX] = {
	267, 266, 261, 263, 265, 262, 259, 260, 258, 257, 260, 263,
	264, 256, 257, 260, 260, 263, 266, 263, 263, 263, 263
} ;

Sint16 prof_tex_e[CHR_MAX] = {
	267, 266, 261, 263, 265, 262, 259, 260, 258, 257, 260, 263,
	264, 256, 257, 260, 260, 263, 266, 263, 263, 263, 263
} ;

/* the camera's clips of a fighter that stands */
Sint32 stand_clip[CHR_MAX] = {
	252, 250, 248, 245, 243, 242, 246, 247, 253, 251, 241, 241,
	249, 244, 241, 241, 241, 241, 241, 241, 241, 241, 241
} ;

/* and of one that has been chosen */
Sint32 pose_clip[CHR_MAX] = {
	264, 262, 260, 257, 255, 254, 258, 259, 265, 263, 241, 241,
	261, 256, 241, 241, 241, 241, 241, 241, 241, 241, 241
} ;

/* the stages' pictures */
Sint32 stg_tex_no[STG_NAME_MAX] = {
	58, 64, 61, 58, 62, 60, 60, 60, 60, 61, 62, 62, 63, 63,
	67, 64, 64, 59, 65, 58, 59, 66, 65, 60, 67, 60, 64, 60,
	60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60
} ;

/* and names */
Sint32 stg_name_tex[STG_NAME_MAX] = {
	5, 3, 14, 6, 10, 4, 11, 11, 11, 9, 10, 10, 7, 7,
	13, 1, 2, 8, 12, 5, 8, 11, 12, 11, 13, 11, 13, 11,
	11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11
} ;

/* the stages' names */
char *stg_name[STG_NAME_MAX] = {
	" 0 - THE WHITE STORM",
	" 1 - THE NIGHT OF FIREFLY",
	" 2 - THE DANGER ZONE 2",
	" 3 - THE BLUE CAVE",
	" 4 - THE GREAT OPERA",
	" 5 - THE DEATH VALLEY",
	" 6 - THE EDITOR STAGE",
	" 7 - THE UNDULATION CHECKER",
	" 8 - THE DUMMY STAGE",
	" 9 - THE DANGER ZONE",
	"10 - THE GREAT OPERA",
	"11 - THE GREAT OPERA",
	"12 - THE DEMON'S CHURCH",
	"13 - THE DEMON'S CHURCH",
	"14 - THE BIO LAB.",
	"15 - THE AERIAL GARDEN",
	"16 - THE WATER FALL",
	"17 - THE ELEVATOR",
	"18 - THE MIYAMA",
	"19 - THE BLIZZARD",
	"20 - THE SPIRAL",
	"21 - THE DRAGON HILLS",
	"22 - THE MIYAMA 2",
	"23 - ",
	"24 - THE BIO LAB.",
	"25 - ",
	"26 - THE WATER FALL",
	"27 - THE WHITE SNOW",
	"28 - ",
	"29 - ",
	"30 - Movie scene # 0",
	"31 - Movie scene # 1",
	"32 - Movie scene # 2",
	"33 - Movie scene # 3",
	"34 - Movie scene # 4",
	"35 - Movie scene # 5",
	"36 - Movie scene # 6",
	"37 - Movie scene # 7",
	"38 - Movie scene # 8",
	"39 - Movie scene # 9",
	"40 - Movie scene #10",
	"41 - ?\?\?\?\?\? "
} ;

/* the camera's clips of the stages */
Sint32 stg_clip[STG_NAME_MAX] = {
	266, 272, 267, 268, 270, 268, 268, 268, 268, 269, 270, 268, 271, 268,
	268, 272, 268, 268, 273, 268, 274, 275, 273, 268, 276, 268, 268, 266,
	268, 268, 268, 268, 268, 268, 268, 268, 268, 268, 268, 268, 268, 268
} ;

/* the stage each button gives: the third one is the same place in another guise */
Uint8 stg_another[STG_NAME_MAX][3] = {
	{ 0, 0, 0 }, { 1, 1, 15 }, { 2, 2, 2 }, { 3, 3, 3 }, { 4, 4, 4 }, { 5, 5, 5 }, { 6, 6, 6 },
	{ 7, 7, 7 }, { 8, 8, 8 }, { 9, 9, 9 }, { 10, 10, 10 }, { 11, 11, 11 }, { 12, 12, 12 }, { 13, 13, 13 },
	{ 14, 14, 14 }, { 15, 15, 1 }, { 16, 16, 16 }, { 17, 17, 17 }, { 18, 18, 18 }, { 19, 19, 19 }, { 20, 20, 20 },
	{ 21, 21, 21 }, { 22, 22, 22 }, { 23, 23, 23 }, { 24, 24, 24 }, { 25, 25, 25 }, { 26, 26, 26 }, { 27, 27, 27 },
	{ 28, 28, 28 }, { 29, 29, 29 }, { 30, 30, 30 }, { 31, 31, 31 }, { 32, 32, 32 }, { 33, 33, 33 }, { 34, 34, 34 },
	{ 35, 35, 35 }, { 36, 36, 36 }, { 37, 37, 37 }, { 38, 38, 38 }, { 39, 39, 39 }, { 40, 40, 40 }, { 41, 41, 41 }
} ;

/* the frames each step gives to choose */
Sint32 step_limit[SS_MAX] = { SEL_LIMIT( 10 ), SEL_LIMIT( 15 ), SEL_LIMIT( 10 ) } ;

/* the motions a fighter poses in once chosen */
Sint16 pose_motion[CHR_MAX] = {
	398, 398, 398, 398, SEL_MOT_POSE, SEL_MOT_POSE, 398, 398, 399, 398, 398, 398,
	398, SEL_MOT_POSE, 398, 398, 398, 398, 398, 398, 398, 398, 398
} ;

static Sint32 ( *step_tbl[SS_MAX] )( SEL_WORK *wk ) = { mode_sel_main, chr_sel_main, stg_sel_main } ;

/* the files of the motions the fighters have on this screen */
static Uint16 sel_motion_file[] = {
	FILE_C_ZACK_MOT, FILE_C_TINA_MOT, FILE_C_JANLEE_MOT, FILE_C_KARATE_MOT,
	FILE_C_RYU_MOT, FILE_C_KASUMI_MOT, FILE_C_GENFU_MOT, FILE_C_HIKA_MOT,
	FILE_C_BAYMAN_MOT, FILE_C_BASS_MOT, FILE_C_MAMA_MOT, FILE_C_KASUMI_MOT,
	FILE_C_LEIFAN_MOT, FILE_C_AYANE_MOT, FILE_C_WAKABS_MOT, FILE_C_IND_MOT,
	FILE_C_LORAN_MOT, FILE_C_TENGU_MOT
} ;

/* where a file's motions end */
static Uint16 sel_motion_ofs[] = {
	29524, 18692, 24152, 18664, 12244, 18956, 21236, 30124, 22840, 19232, 6828, 18956, 52020, 17000,
	7944, 43464, 6828, 24404
} ;

/* the slots' first common textures */
static Sint32 sel_chr_tex_ofs[CHR_SLOT_MAX] = { 0x200, 0x280, 0x300, 0x380 } ;
static Sint32 sel_stg_tex_ofs[STG_SLOT_MAX] = { 0x400, 0x500 } ;

/* and their models */
static MODEL_FILE *sel_chr_model[CHR_SLOT_MAX] = {
	( MODEL_FILE * )0x0D800000, ( MODEL_FILE * )0x0D8E0000, ( MODEL_FILE * )0x0D9C0000, ( MODEL_FILE * )0x0DAA0000
} ;
static MODEL_FILE *sel_stg_model[STG_SLOT_MAX] = { ( MODEL_FILE * )0x0C6A0000, ( MODEL_FILE * )0x0C820000 } ;

static void chr_load_move( SEL_CHR_LOAD *w ) ;
static void chr_load_motion( SEL_CHR_LOAD *w ) ;
static void chr_load_ep_adt( SEL_CHR_LOAD *w ) ;
static void chr_load_ep_mot( SEL_CHR_LOAD *w ) ;
static void chr_load_ep_copy( SEL_CHR_LOAD *w ) ;
static void chr_load_reloc( SEL_CHR_LOAD *w ) ;
static void chr_load_model( SEL_CHR_LOAD *w ) ;
static void chr_load_apv( SEL_CHR_LOAD *w ) ;
static void chr_load_sup( SEL_CHR_LOAD *w ) ;
static void chr_load_tex( SEL_CHR_LOAD *w ) ;
static void chr_load_tex_set( SEL_CHR_LOAD *w ) ;
static void stg_load_model( SEL_STG_LOAD *w ) ;
static void stg_load_dat( SEL_STG_LOAD *w ) ;
static void stg_load_tex( SEL_STG_LOAD *w ) ;
static void stg_load_tex_set( SEL_STG_LOAD *w ) ;

static void ( *chr_load_tbl[CHR_LOAD_END] )( SEL_CHR_LOAD *w ) = {
	chr_load_move, chr_load_motion, chr_load_ep_adt, chr_load_ep_mot, chr_load_ep_copy, chr_load_reloc,
	chr_load_model, chr_load_apv, chr_load_sup, chr_load_tex, chr_load_tex_set
} ;

static void ( *stg_load_tbl[STG_LOAD_END] )( SEL_STG_LOAD *w ) = {
	stg_load_model, stg_load_dat, stg_load_tex, stg_load_tex_set
} ;

/* a continue's screen: its fighters, */
static Uint8 cont_chr_order[] = {
	KASUMI, GENFU, TINA, ZACK, JANNLEE, AYANE, HAYABUSA, HELENA, BASS, LEON, LEIFANG, EIN
} ;

static void cont_mode_main( CONT_WORK *wk ) ;
static void cont_chr_main( CONT_WORK *wk ) ;
static void ( *cont_step_tbl[CS_END] )( CONT_WORK *wk ) = { cont_mode_main, cont_chr_main } ;

/* the frames each step gives to choose, */
static Sint32 cont_limit[CS_END] = { SEL_LIMIT( 10 ), SEL_LIMIT( 15 ) } ;

/* the modes, */
static Sint16 cont_mode[SEL_MODE_MAX] = { MODE_STORY, MODE_TIME, MODE_SURVIVAL, MODE_TAG } ;

/* and the pictures: each step's title, each mode's, and its words */
static Sint16 cont_title_tex[CS_END] = { TEX_TITLE_MODE, TEX_TITLE_CHR } ;
static Sint32 cont_mode_tex[SEL_MODE_MAX] = { 78, 21, 19, 20 } ;
static Sint16 cont_mode_word_tex[SEL_MODE_MAX] = { 72, 75, 73, 74 } ;


/****************************************************************/
/*			Work												*/
/****************************************************************/
SEL_WORK sel_work ;
SEL_KEY sel_key[PL_MAX] ;
Uint8 mode_list[SEL_MODE_MAX] ;
Uint8 chr_list[CHR_MAX] ;
Uint8 chr_costume_num[CHR_MAX] ;
Uint8 costume_num_a[CHR_MAX] ;
Uint8 costume_num_b[CHR_MAX] ;
Uint8 *chr_costume[CHR_MAX] ;
Sint32 unk_0C2431C0 ;
Uint32 unk_0C2431C4 ;
NLSPR sel_spr ;
NLSPR arrow_spr ;
SEL_CHR_LOAD sel_chr_load[PL_MAX] ;
Sint32 slot_tex_on[CHR_SLOT_MAX] ;
Sint16 slot_chr[CHR_SLOT_MAX] ;
Sint16 chr_load_cnt[PL_MAX][CHR_LOAD_END] ;
SEL_STG_LOAD sel_stg_load[STG_LOAD_MAX] ;
Sint32 stg_tex_on[STG_SLOT_MAX] ;
SEL_LOAD sel_load ;
CONT_WORK cont_work ;
Uint8 cont_chr_list[CHR_MAX] ;
Uint8 cont_chr_place[CHR_MAX] ;
Uint8 cont_costume_num_b[CHR_MAX] ;
Uint8 cont_costume_num_a[CHR_MAX] ;
Uint8 *cont_chr_costume[CHR_MAX] ;


/****************************************************************/
/*			Inline												*/
/****************************************************************/
static Sint16 stg_find( Sint16 stg ) ;
static Sint16 chr_find( Sint16 chr, SEL_WORK *wk ) ;
static Sint16 mode_get( Sint16 no ) ;
static Uint8 mode_no_get( Uint8 mode ) ;
static Sint16 mode_find( Sint16 no, SEL_WORK *wk ) ;
#pragma inline( stg_find, chr_find, mode_get, mode_no_get, mode_find, mode_now )

/* a stage's place in sel_stg */
static Sint16 stg_find( Sint16 stg )
{
	Sint32 i ;

	for( i = 0 ; i < TBL_MAX( sel_stg ) ; i ++ ) {
		if( stg == sel_stg[i] ) break ;
	}
	if( i >= TBL_MAX( sel_stg ) ) i = 0 ;
	return i ;
}

/* a fighter's place in chr_list, -1 if it isn't there */
static Sint16 chr_find( Sint16 chr, SEL_WORK *wk )
{
	Sint32 i ;

	for( i = 0 ; i < wk->chr_num ; i ++ ) {
		if( chr == chr_list[i] ) break ;
	}
	if( i >= wk->chr_num ) return -1 ;
	return i ;
}

static Uint8 mode_no_get( Uint8 mode )
{
	Sint16 no ;

	switch( mode ) {
	case MODE_STORY :
		no = SEL_STORY ;
		break ;
	case MODE_TIME :
		no = SEL_TIME ;
		break ;
	case MODE_SURVIVAL :
		no = SEL_SURV ;
		break ;
	case MODE_TAG :
		no = SEL_TAG ;
		break ;
	default :
		no = SEL_STORY ;
	}
	return no ;
}

/* a mode's place in mode_list, the first if it isn't there */
static Sint16 mode_find( Sint16 no, SEL_WORK *wk )
{
	Uint8 *p ;
	Sint32 n ;

	p = mode_list ;
	for( n = wk->mode_num ; n > 0 ; n --, p ++ ) {
		if( no == *p ) break ;
	}
	if( n == 0 ) n = wk->mode_num ;
	return wk->mode_num - n ;
}


/****************************************************************/
/*			Program												*/
/****************************************************************/
static void sel_init( SEL_WORK *wk ) ;
static void sel_end( SEL_WORK *wk ) ;
static void sel_file_load( SEL_WORK *wk ) ;
static Sint32 camera_close_each( Sint32 no, Sint32 arg ) ;
static void sel_view_start( SEL_WORK *wk ) ;
static void sel_view_end( SEL_WORK *wk ) ;
static void sel_motion_load( void ) ;
static void sel_key_init( void ) ;
static void sel_key_read( void ) ;
static void mode_sel_count( SEL_WORK *wk ) ;
static void mode_sel_key( SEL_WORK *wk ) ;
static void mode_sel_step( SEL_WORK *wk ) ;
static void mode_sel_back( SEL_WORK *wk ) ;
static void mode_sel_draw( SEL_WORK *wk ) ;
static void mode_sel_time( SEL_WORK *wk ) ;
static void chr_sel_join( SEL_WORK *wk ) ;
static void chr_sel_count( SEL_WORK *wk ) ;
static void chr_sel_key( SEL_WORK *wk ) ;
static void chr_sel_order( SEL_WORK *wk ) ;
static void chr_sel_step( SEL_WORK *wk ) ;
static Sint32 chr_sel_time( SEL_WORK *wk ) ;
static void chr_sel_back( SEL_WORK *wk ) ;
static void chr_sel_name( SEL_WORK *wk ) ;
static void chr_sel_prof( SEL_WORK *wk ) ;
static void chr_sel_face( SEL_WORK *wk ) ;
static void chr_sel_costume( SEL_WORK *wk ) ;
static void chr_sel_team( SEL_WORK *wk ) ;
static void chr_sel_show( SEL_WORK *wk ) ;
static void stg_sel_count( SEL_WORK *wk ) ;
static void stg_sel_key( SEL_WORK *wk ) ;
static void stg_sel_step( SEL_WORK *wk ) ;
static void stg_sel_time( SEL_WORK *wk ) ;
static void stg_sel_back( SEL_WORK *wk ) ;
static void stg_sel_draw( SEL_WORK *wk ) ;
static void stg_sel_name( SEL_WORK *wk ) ;
static void stg_sel_show( SEL_WORK *wk ) ;
static Sint32 sel_join( SEL_WORK *wk ) ;
static void costume_step( SEL_WORK *wk, Sint32 next, Sint32 pl ) ;
static void chr_step( SEL_WORK *wk, Sint32 next, Sint32 pl ) ;
static Sint32 chr_ok( Sint16 chr ) ;
static void chr_sel_set( SEL_WORK *wk, Uint8 pl ) ;
static void team_order_set( SEL_WORK *wk, Uint8 pl ) ;
static void sel_draw_task( void ) ;
static Sint32 sel_arrow_init( void ) ;
static Sint32 chr_load_init( void ) ;
static void chr_load_task( void ) ;
static Sint32 stg_load_init( void ) ;
static void stg_load_task( void ) ;
static Sint32 sel_stg_read( void ) ;
static void sel_load_init( void ) ;
static void sel_load_task( void ) ;
static void sel_bar_put( SEL_BAR *bar ) ;
static void sel_bar_put_thin( SEL_BAR *bar ) ;
static void sel_bar_put2( SEL_BAR *bar ) ;
static Sint32 sel_arrow_put( SEL_ARROW *arrow ) ;
static Sint32 sel_chr_show( Sint32 no, Sint32 slot, Sint32 chr, Sint32 costume ) ;

/* a continue's screen */
static void cont_sel_init( CONT_WORK *wk ) ;
static void cont_sel_end( CONT_WORK *wk ) ;
static void cont_title_put( Sint32 no, Float move, Sint32 stay ) ;
static void cont_time_put( Sint32 no, Float rate ) ;
static void cont_step_count( SEL_STEP *st ) ;
static void cont_mode_key( CONT_WORK *wk ) ;
static void cont_mode_draw( CONT_WORK *wk ) ;
static void cont_mode_step( CONT_WORK *wk ) ;
static void cont_chr_key( CONT_WORK *wk ) ;
static void cont_chr_draw( CONT_WORK *wk ) ;
static void cont_chr_step( CONT_WORK *wk ) ;

void mode_sel_task( void )
{
	SEL_WORK *wk ;

	wk = &sel_work ;
	sel_init( wk ) ;
	while( 1 ) {
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
		if( 0 <= wk->step && wk->step < SS_MAX ) step_tbl[wk->step]( wk ) ;
		if( wk->step >= SS_MAX ) break ;
		task_sleep( 1 ) ;
	}
	sel_end( wk ) ;
	task_exit() ;
}

static Sint32 sel_spr_init( void ) ;
#pragma inline( sel_spr_init )
static Sint32 sel_spr_init( void )
{
	sel_spr.u0 = sel_spr.v0 = 0.0f ;
	sel_spr.u1 = sel_spr.v1 = 1.0f ;
	sel_spr.ang = 0 ;
	sel_spr.alpha = 1.0f ;
	sel_spr.trans = NLSPR_TRNSL ;
	sel_spr.attr = NLSPR_LEFT_TOP ;
	return 1 ;
}

static void num_set( SEL_WORK *wk ) ;
#pragma inline( num_set )
static void num_set( SEL_WORK *wk )
{
	if( wk->mode == SEL_TAG ) wk->num = 2 ;
	else wk->num = 1 ;
}

/* the screen set up: the modes and the fighters that can be chosen, what each side comes with, and the
   step it begins at: the fighters' when there is no mode to choose */
static void sel_init( SEL_WORK *wk )
{
	SEL_PL *p1, *p2 ;
	Sint32 i, j ;
	Sint32 chr ;

	cont_sel_on = 0 ;
	nlSetBackColor( 0x808080, 0x808080, 0 ) ;
	unk_0C0D9C4A( 0 ) ;
	hud_reset() ;
	sel_spr_init() ;
	sel_arrow_init() ;
	if( join_pl == 0 && !continue_num ) mode_sel = MODE_STORY ;
	wk->mode_old = mode_sel ;
	wk->step_old = SS_NONE ;
	wk->step = SS_MODE ;
	wk->step_next = SS_CHR ;
	wk->mode = SEL_STORY ;
	wk->vs = 0 ;
	wk->stg_sel = -1 ;
	game_hold = 0 ;
	game_state = GS_SELECT ;
	stg_bank = 0 ;
	intro_pl = 0 ;
	fight_stat = FS_PLAY ;
	stg_burst = 0 ;
	edge_drop_on = 0 ;
	unk_0C25357C = 0 ;
	morph_off = 0 ;
	stg_burst = 0 ;
	poly_cut.bust = 0 ;
	poly_cut.face = 0 ;
	poly_cut.mouth = 0 ;
	poly_cut.hand = 0 ;
	announce_no = ANNOUNCE_NONE ;
	snd_voice_free_all() ;
	snd_stop( SND_STOP_ALL ) ;
	snd_stop( SND_STOP_BGM ) ;
	snd_ext_free() ;
	bgm_play( BGM_SELECT ) ;
	p1 = &wk->pl[0] ;
	p2 = &wk->pl[1] ;
	unk_0C2561D1.unk_00[0].unk_00 = unk_0C2561D1.unk_00[0].unk_01
		= unk_0C2561D1.unk_00[2].unk_00 = unk_0C2561D1.unk_00[2].unk_01
		= unk_0C2561D1.unk_00[3].unk_00 = unk_0C2561D1.unk_00[3].unk_01
		= unk_0C2561D1.unk_00[4].unk_00 = unk_0C2561D1.unk_00[4].unk_01
		= unk_0C2561D1.unk_00[5].unk_00 = unk_0C2561D1.unk_00[5].unk_01 = 0xFF ;
	sel_key_init() ;
	p1->show_no = p2->show_no = -1 ;
	p1->show_old = p2->show_old = -1 ;
	p1->ready = p2->ready = 0 ;
	wk->time = 0 ;
	p1->time = p2->time = 0 ;
	p1->wait = p2->wait = 24 ;
	wk->chr_num = 0 ;
	wk->unk_11B = 1 ;
	wk->cost_ck = 1 ;
	wk->show_stg_old = show_stg ;
	wk->stg_on = 0 ;
	wk->stg_slot = -1 ;
	wk->stg_slot_old = -1 ;
	wk->name_time = 0 ;
	wk->stg_time = 0 ;
	p1->posed = p2->posed = 0 ;
	p1->cur_time = p2->cur_time = 0 ;
	p1->costume_open = p2->costume_open = 0.0f ;
	for( i = 0 ; i < PL_MAX ; i ++ ) wk->pl[i].costume_num = costume_secret[i] ? costume_num_b : costume_num_a ;
	p1->order_on = p2->order_on = 0 ;
	p1->order_old = p2->order_old = 0 ;
	p1->order_num = p2->order_num = 0 ;
	p1->done_time = p2->done_time = 0 ;
	p1->order_cur = p2->order_cur = 0 ;
	p1->num = p2->num = 0 ;
	wk->stg_no = stg_find( show_stg ) ;
	wk->both = 0 ;
	if( wk->pl[0].on != wk->pl[1].on ) wk->side = main_pl ;
	else wk->side = main_pl == 0 ? 1 : 0 ;

	wk->tag_on = 0 ;
	wk->mode_num = 0 ;
	if( backup->open_story ) {
		mode_list[wk->mode_num] = SEL_STORY ;
		wk->mode_num ++ ;
	}
	if( backup->open_time ) {
		mode_list[wk->mode_num] = SEL_TIME ;
		wk->mode_num ++ ;
	}
	if( backup->open_surv ) {
		mode_list[wk->mode_num] = SEL_SURV ;
		wk->mode_num ++ ;
	}
	if( backup->open_tag ) {
		if( wk->mode_num ) wk->tag_on = 1 ;
		mode_list[wk->mode_num] = SEL_TAG ;
		wk->mode_num ++ ;
	}
	if( wk->mode_num == 0 ) {
		mode_list[wk->mode_num] = SEL_STORY ;
		wk->mode_num ++ ;
	}
	for( i = 0 ; i < SS_MAX ; i ++ ) {
		wk->st[i].time = 0 ;
		wk->st[i].limit = step_limit[i] ;
		wk->st[i].end = 0 ;
		wk->st[i].state = SEL_OPEN ;
	}
	if( 0 ) { wk->stg_time = OPEN_TIME ; wk->name_time = OPEN_TIME ; wk->chr_num = OPEN_TIME ; main_pl += wk->time + OPEN_TIME ; }	/* forced */
	wk->st[SS_MODE].cnt = OPEN_TIME ;
	wk->st[SS_CHR].cnt = OPEN_TIME ;
	wk->st[SS_STG].cnt = OPEN_TIME ;

	for( i = 0 ; i < CHR_MAX ; i ++ ) p1->cost[i] = p2->cost[i] = 0 ;
	for( i = 0 ; i < PL_MAX ; i ++ ) {
		for( j = 0 ; j < TEAM_MAX ; j ++ ) {
			wk->pl[i].team[j][0] = sel_chr[i][j] ;
			wk->pl[i].team[j][1] = sel_costume[i][j] ;
			wk->pl[i].order[j] = ORDER_NONE ;
			wk->pl[i].num_time[j] = 0 ;
		}
	}
	for( i = j = 0 ; i < CHR_MAX ; i ++ ) {
		if( i >= TBL_MAX( chr_order ) ) break ;
		chr = chr_order[i] ;
		chr_list[j] = chr ;
		chr_costume_num[j] = costume_num_max[chr] ;
		if( 0 ) chr_order[i] = costume_num_tbl[chr] ;		/* forced */
		if( 0 ) costume_num_tbl[chr] = chr_order[i] ;		/* forced */
		costume_num_a[j] = costume_num_tbl[chr] ;
		costume_num_b[j] = costume_num_tbl2[chr] ;
		chr_costume[j] = costume_list[chr] ;
		j ++ ;
		wk->chr_num ++ ;
	}

	if( join_pl != 0 ) {
		for( i = 0 ; i < TEAM_MAX ; i ++ ) {
			team_chr[main_pl][i] = sel_chr[main_pl][i] ;
			team_costume[main_pl][i] = sel_costume[main_pl][i] ;
		}
		pl_info[main_pl].chr = sel_chr[main_pl][0] ;
		pl_info[main_pl].costume = sel_costume[main_pl][0] ;
		pl_info[main_pl ^ 1].chr = sel_chr[main_pl ^ 1][0] ;
		pl_info[main_pl ^ 1].costume = sel_costume[main_pl ^ 1][0] ;
	}
	if( join_pl == 0 ) {
		wk->mode_no = 0 ;
		if( continue_num != 0 ) {
			p1->chr = last_chr[0] ;
			p2->chr = last_chr[1] ;
			p1->costume = last_costume[0] ;
			p2->costume = last_costume[1] ;
			p1->cur = chr_find( p1->chr, wk ) ;
			p2->cur = chr_find( p2->chr, wk ) ;
			p1->cost[p1->cur] = costume_find( p1->costume, 0, wk ) ;
			p2->cost[p2->cur] = costume_find( p2->costume, 1, wk ) ;
			wk->num = 1 ;
			wk->step_old = SS_NONE ;
			wk->step = SS_CHR ;
			wk->step_next = SS_CHR ;
		}
		else {
			wk->mode_old = mode_pl[0] = mode_pl[1] = mode_get( mode_list[0] ) ;
			show_stg = STG_DANGER_ZONE ;
			wk->stg_no = stg_find( STG_DANGER_ZONE ) ;
			show_stg = stg_no[stg_bank] = sel_stg[wk->stg_no] ;
			p1->chr = KASUMI ;
			p2->chr = AYANE ;
			p1->cur = chr_find( p1->chr, wk ) ;
			p2->cur = chr_find( p2->chr, wk ) ;
			p1->costume = chr_costume[p1->cur][p1->cost[p1->cur]] ;
			p2->costume = chr_costume[p2->cur][p2->cost[p2->cur]] ;
			team_chr[0][0] = p1->chr ;
			team_costume[0][0] = p1->costume ;
			team_chr[1][0] = p2->chr ;
			team_costume[1][0] = p2->costume ;
			wk->num = 1 ;
			if( pl_info[0].entry == 1 && pl_info[1].entry == 1 ) wk->both = 1 ;
		}
		p2->cur_cnt = p1->cur_cnt = 0 ;
		for( i = 0 ; i < PL_MAX ; i ++ ) {
			wk->pl[i].on = pl_info[i].entry == 1 ;
			wk->pl[i].num = wk->pl[i].on ? 0 : 0xFF ;
		}
		p2->unk_22 = p1->unk_22 = 0 ;
	}
	else {
		wk->mode = mode_no_get( mode_pl[main_pl & 1] ) ;
		wk->mode_no = mode_find( wk->mode, wk ) ;
		num_set( wk ) ;
		if( join_pl == 1 ) {
			p1->on = p2->on = 1 ;
			p1->num = 0 ;
			p2->num = wk->num ;
			p1->chr = last_chr[0] ;
			p1->costume = last_costume[0] ;
			if( start_cont ) {
				p1->chr = sel_chr[0][0] ;
				p1->costume = sel_costume[0][0] ;
			}
			p2->chr = pl_info[1].chr ;
			p2->costume = pl_info[1].costume ;
			p1->cur = chr_find( p1->chr, wk ) ;
			p2->cur = chr_find( p2->chr, wk ) ;
			p2->cur_cnt = p1->cur_cnt = 0 ;
			p1->cost[p1->cur] = costume_find( p1->costume, 0, wk ) ;
			p2->cost[p2->cur] = costume_find( p2->costume, 1, wk ) ;
			p2->unk_22 = p1->unk_22 = 0 ;
			if( wk->cost_ck ) {
				while( !costume_new_ck( wk, 0 ) ) {
					p1->cost[p1->cur] ++ ;
					p1->cost[p1->cur] %= p1->costume_num[p1->cur] ;
				}
			}
			p1->costume = chr_costume[p1->cur][p1->cost[p1->cur]] ;
		}
		else {
			p1->on = p2->on = 1 ;
			p1->num = wk->num ;
			p2->num = 0 ;
			p1->chr = pl_info[0].chr ;
			p1->costume = pl_info[0].costume ;
			p2->chr = last_chr[1] ;
			p2->costume = last_costume[1] ;
			if( start_cont ) {
				p2->chr = sel_chr[1][0] ;
				p2->costume = sel_costume[1][0] ;
			}
			p1->cur = chr_find( p1->chr, wk ) ;
			p2->cur = chr_find( p2->chr, wk ) ;
			p2->cur_cnt = p1->cur_cnt = 0 ;
			p1->cost[p1->cur] = costume_find( p1->costume, 0, wk ) ;
			p2->cost[p2->cur] = costume_find( p2->costume, 1, wk ) ;
			p2->unk_22 = p1->unk_22 = 0 ;
			if( wk->cost_ck ) {
				while( !costume_new_ck( wk, 1 ) ) {
					p2->cost[p2->cur] ++ ;
					p2->cost[p2->cur] %= p2->costume_num[p2->cur] ;
				}
			}
			p2->costume = chr_costume[p2->cur][p2->cost[p2->cur]] ;
		}
	}
	p1->cost[p1->cur] = costume_find( p1->costume, 0, wk ) ;
	p2->cost[p2->cur] = costume_find( p2->costume, 1, wk ) ;
	sel_file_load( wk ) ;
	wk->stg = show_stg ;
	sel_view_start( wk ) ;
	if( wk->mode_num == 1 ) {
		wk->mode = mode_list[0] ;
		mode_sel_end( wk ) ;
		wk->step_old = SS_NONE ;
		wk->step = SS_CHR ;
		wk->step_next = SS_CHR ;
		pl_info[0].chr = wk->pl[0].chr ;
		pl_info[1].chr = wk->pl[1].chr ;
		pl_info[0].costume = wk->pl[0].costume ;
		pl_info[1].costume = wk->pl[1].costume ;
		sel_chr_show( 0, 0, pl_info[0].chr, pl_info[0].costume ) ;
		sel_chr_show( 1, 1, pl_info[1].chr, pl_info[1].costume ) ;
	}
	else if( p1->on && p2->on && !wk->tag_on ) {
		wk->mode = mode_list[0] ;
		mode_sel_end( wk ) ;
		wk->step_old = SS_NONE ;
		wk->step = SS_CHR ;
		wk->step_next = SS_CHR ;
		pl_info[0].chr = wk->pl[0].chr ;
		pl_info[1].chr = wk->pl[1].chr ;
		pl_info[0].costume = wk->pl[0].costume ;
		pl_info[1].costume = wk->pl[1].costume ;
		sel_chr_show( 0, 0, pl_info[0].chr, pl_info[0].costume ) ;
		sel_chr_show( 1, 1, pl_info[1].chr, pl_info[1].costume ) ;
	}
	p1->mode = mode_pl[0] ;
	p2->mode = mode_pl[1] ;
	unk_0C2431C0 = nlRand() ;
	unk_0C2431C4 = backup->cnt_service ;
}

#define CREDIT_USE( mode, n ) { \
	if( ( mode ) == MODE_STORY ) backup->credit_story += credit.cost[n] ; \
	else if( ( mode ) == MODE_TAG ) backup->credit_tag += credit.cost[n] ; \
	else if( ( mode ) == MODE_SURVIVAL ) backup->credit_surv += credit.cost[n] ; \
	else backup->credit_time += credit.cost[n] ; \
}

/* the fight's textures and common files, which the select screen's were read over */
static void sel_game_load( void ) ;
#pragma inline( sel_game_load )
static void sel_game_load( void )
{
	game_tex_init() ;
	game_data_load() ;
	return ;
}

/* what was chosen handed to the fight, and the credits counted by the modes they paid for */
static void sel_end( SEL_WORK *wk )
{
	Sint32 i ;
	Sint32 n ;

	sel_step = SEL_STEP_NONE ;
	snd_stop( SND_STOP_BGM ) ;
	for( i = 0 ; i < PL_MAX ; i ++ ) {
		pl_info[i].chr = team_chr[i][0] ;
		pl_info[i].costume = team_costume[i][0] ;
		sel_num[i] = wk->num ;
		sel_pl_on[i] = wk->pl[i].on ;
		unk_0C257B1E[i] = 0 ;
		last_chr[i] = pl_info[i].chr ;
		last_costume[i] = pl_info[i].costume ;
	}
	if( play_stat != PLAY_ONE ) ;	/* nothing is done */
	sel_view_end( wk ) ;
	load_init() ;
	fight_stat = FS_LOAD ;
	task_sleep( 1 ) ;
	sel_game_load() ;
	unk_0C0D9C46( 0 ) ;
	pl_info[0].slot = 0 ;
	pl_info[1].slot = 1 ;
	stg_bank = 0 ;
	show_stg = stg_no[0] = wk->stg_sel >= 0 ? wk->stg_sel : sel_stg[wk->stg_no] ;
	sel_done = 1 ;
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	n = start_cont ? 1 : 0 ;
	if( pl_info[0].entry != pl_info[1].entry ) CREDIT_USE( mode_sel, n )
	else if( wk->both ) {
		for( i = 0 ; i < PL_MAX ; i ++ ) CREDIT_USE( mode_pl[i], 0 )
	}
	else CREDIT_USE( mode_pl[main_pl ^ 1], n )
	nlaWaitROMDMA() ;
	backup_date_save() ;
}

/* copies what is there of a texture mapped in pieces */
#define COPY( j, dst, src, n )		for( j = ( n ) ; j > 0 ; j -- ) *dst ++ = *src ++
#define SKIP( j, dst, src, n )		for( j = ( n ) ; j > 0 ; j -- ) { *dst ++ ; *src ++ ; }

/* the textures changed since the sprites were made, in the patch file: a sheet of 0x5000 bytes for
   each, of which two pieces of 0x4000 may be wanted */
#define PATCH_TOP( to, sheet )	{ \
	src32 = ( Uint32 * )PATCH_MEM ; \
	src32 += ( sheet ) / 4 ; \
	dst32 = ( Uint32 * )( to ) ; \
	COPY( i, dst32, src32, 0x800 ) ; \
	COPY( i, dst32, src32, 0x100 ) ; \
	SKIP( i, dst32, src32, 0x100 ) ; \
	COPY( i, dst32, src32, 0x100 ) ; \
	dst32 = ( Uint32 * )( to ) ; \
	cache_purge( ( Uint32 )dst32, 0x4000 ) ; \
}

#define PATCH_TOP2( to, sheet )	{ \
	src32 = ( Uint32 * )PATCH_MEM ; \
	src32 += ( sheet ) / 4 ; \
	src32 += 0xA00 ; \
	src32 += 0xA00 ; \
	dst32 = ( Uint32 * )( to ) ; \
	COPY( i, dst32, src32, 0x800 ) ; \
	COPY( i, dst32, src32, 0x100 ) ; \
	SKIP( i, dst32, src32, 0x100 ) ; \
	COPY( i, dst32, src32, 0x100 ) ; \
	dst32 = ( Uint32 * )( to ) ; \
	cache_purge( ( Uint32 )dst32, 0x4000 ) ; \
}

#define NEXT( src32 )		src32 += 0x100 ; src32 += 0x100
#define BACK( src32 )		src32 -= 0x100 ; src32 -= 0x100

#define PATCH_REST( to, sheet )	{ \
	src32 = ( Uint32 * )PATCH_MEM ; \
	src32 += ( sheet ) / 4 ; \
	src32 += 0x900 ; \
	dst32 = ( Uint32 * )( to ) ; \
	COPY( i, dst32, src32, 0x100 ) ; \
	NEXT( src32 ) ; \
	COPY( i, dst32, src32, 0x100 ) ; \
	BACK( src32 ) ; \
	COPY( i, dst32, src32, 0x100 ) ; \
	NEXT( src32 ) ; \
	COPY( i, dst32, src32, 0x100 ) ; \
	BACK( src32 ) ; \
	COPY( i, dst32, src32, 0x100 ) ; \
	NEXT( src32 ) ; \
	COPY( i, dst32, src32, 0x100 ) ; \
	BACK( src32 ) ; \
	COPY( i, dst32, src32, 0x100 ) ; \
	NEXT( src32 ) ; \
	COPY( i, dst32, src32, 0x100 ) ; \
	BACK( src32 ) ; \
	COPY( i, dst32, src32, 0x100 ) ; \
	SKIP( i, dst32, src32, 0x100 ) ; \
	COPY( i, dst32, src32, 0x100 ) ; \
	dst32 = ( Uint32 * )( to ) ; \
	cache_purge( ( Uint32 )dst32, 0x4000 ) ; \
}

/* a square of the font's texture from the test screen's */
#define FONT_COPY( skip )	{ \
	src += ( skip ) ; \
	COPY( j, dst, src, 0x1000 ) ; \
}

/* the screen's sprites, with the fighters' data in the cabinet's language, and the effects */
static void sel_file_load( SEL_WORK *wk )
{
	Sint32 i ;
	Uint32 *src32, *dst32 ;
	Sint32 j ;
	Sint32 n ;
	Uint16 *src, *dst ;
	Uint16 *top ;

	game_tex_init() ;
	file_load( TEX_BUF, file_name[FILE_SPR_BASE] ) ;
	file_load( TEX_BUF2, file_name[FILE_SPR_TEST] ) ;
	n = 0 ;
	src = ( Uint16 * )spr_test_tex[n].address ;
	src += 0x60000 / 2 ;
	n = 0 ;
	dst = ( Uint16 * )spr_font_tex[n].address ;
	top = dst ;
	FONT_COPY( 0x5000 ) ;
	FONT_COPY( 0x1000 ) ;
	FONT_COPY( 0x5000 ) ;
	FONT_COPY( 0x1000 ) ;
	FONT_COPY( 0x15000 ) ;
	FONT_COPY( 0x1000 ) ;
	FONT_COPY( 0x5000 ) ;
	FONT_COPY( 0x1000 ) ;
	cache_purge( ( Uint32 )top, 0x10000 ) ;
	nlSetCommonTextureOffset( SPR_FONT_TEX_OFS ) ;
	nlSpriteLoadTexture( spr_font_tex, NULL ) ;
	spr_font_init( 0 ) ;
	if( backup->nation == NATION_JAPAN ) {
		file_load( TEX_BUF, file_name[FILE_SPR_PROF_J] ) ;
		nlSetCommonTextureOffset( SPR_PROF_TEX_OFS ) ;
		nlSpriteLoadTexture( spr_prof_j_tex, NULL ) ;
	}
	else {
		file_load( TEX_BUF, file_name[FILE_SPR_PROF_E] ) ;
		nlSetCommonTextureOffset( SPR_PROF_TEX_OFS ) ;
		nlSpriteLoadTexture( spr_prof_e_tex, NULL ) ;
	}
	file_load( TEX_BUF, file_name[FILE_SPR_SELECT] ) ;
	file_load( PATCH_BUF, file_name[FILE_SPR_PATCH_SELECT] ) ;
	PATCH_TOP( 0x0DE22880, 0 ) ;
	PATCH_REST( 0x0DE26880, 0 ) ;
	PATCH_TOP2( 0x0DE4D080, 0 ) ;
	PATCH_TOP( 0x0DE55080, 0x8000 ) ;
	PATCH_REST( 0x0DE59080, 0x8000 ) ;
	PATCH_TOP2( 0x0DE5D080, 0x8000 ) ;
	PATCH_TOP( 0x0DE61080, 0x10000 ) ;
	PATCH_REST( 0x0DEDB880, 0x10000 ) ;
	PATCH_TOP2( 0x0DEDF880, 0x10000 ) ;
	file_load( PATCH_BUF, file_name[FILE_SPR_SEL_ETC] ) ;
	nlSetCommonTextureOffset( 0 ) ;
	nlSpriteLoadTexture( spr_select_tex, NULL ) ;
	spr_select_init( 0 ) ;
	efc_load() ;
}

static Sint32 camera_close_each( Sint32 no, Sint32 arg )
{
	camera_close( no ) ;
	return 1 ;
}

/* the stage behind the screen, the two fighters in it and the tasks that show them */
static void sel_view_start( SEL_WORK *wk )
{
	CAM_DOT dot ;
	CAM_ARG arg ;
	CAM_ARG arg2 ;			/* not used */
	Sint32 i, j, n ;

	nlPushMatrix( NULL ) ;
	nlUnitMatrix() ;
	for( n = 0 ; n < PL_MAX ; n ++ ) {
		for( i = 0 ; i < BONE_MAX ; i ++ ) mtx_store( &bone_mtx[n][i] ) ;
	}
	nlPopMatrix( 1 ) ;
	for( i = 0 ; i < 129 ; i ++ ) fog_table[i] = 1.0f - i * ( 1.0f / 128.0f ) ;
	fog_density = 3000.0f ;
	fog_color = 0x808080 ;
	pos_moved[0] = pos_moved[1] = 0.0f ;
	stg_part = stg_part_now = 0 ;
	stg_bank = 0 ;
	show_stg = stg_no[0] = SEL_STG_FIRST ;
	nlaWaitROMDMA() ;
	file_load( LOAD_ADDR( stg_adr[stg_bank].dat ), file_name[stg_file[show_stg].dat] ) ;
	stg_hit_set() ;
	wind_init() ;
	stg_disp.on = 1 ;
	sel_motion_load() ;
	next_stage_load() ;

	pl_info[0].entry = wk->pl[0].on ? 1 : 0 ;
	pl_info[0].chr = wk->pl[0].chr ;
	pl_info[0].costume = wk->pl[0].costume ;
	pl_info[0].move = 0 ;
	pl_info[0].act = ACT_STAND ;
	pl_info[0].motion = SEL_MOT_STAND ;
	pl_info[0].foot = 0 ;
	pl_info[0].move_stat = MV_PLAY ;
	pl_info[0].move_new = 1 ;
	pl_info[0].disp = 0 ;
	pl_info[0].move_from = 0 ;
	pl_info[0].slot = 0 ;
	pl_info[0].ang = 0 ;
	pl_info[0].x = -1.0f ;
	pl_info[0].y = 1.0f ;
	pl_info[0].z = 0.0f ;
	pl_info[1] = pl_info[0] ;
	pl_info[1].entry = wk->pl[1].on ? 1 : 0 ;
	pl_info[1].chr = wk->pl[1].chr ;
	pl_info[1].costume = wk->pl[1].costume ;
	pl_info[1].ang = DEG( 180 ) ;
	pl_info[1].disp = 0 ;
	pl_info[1].foot = 1 ;
	pl_info[1].slot = 1 ;
	pl_info[1].x = 1.0f ;
	pl_info[1].y = 1.0f ;
	pl_info[1].z = 0.0f ;
	for( n = 0 ; n < PL_MAX ; n ++ ) {
		for( i = 0 ; i < BONE_MAX ; i ++ ) {
			for( j = 0 ; j < 3 ; j ++ ) bone_pos[n][i][j] = 0.0f ;
		}
	}
	pl_info[0].motion = SEL_MOT_STAND ;
	pl_info[1].motion = SEL_MOT_STAND ;

	camera_start() ;
	camera_each( camera_close_each, 0 ) ;
	wk->camera = camera_open() ;
	wk->pl[0].camera = camera_open() ;
	wk->pl[1].camera = camera_open() ;
	camera_now_set( wk->camera ) ;
	memset( &arg, 0, sizeof( arg ) ) ;
	arg.on = 1 ;
	arg.arg = CLIP_STG ;
	arg.flag = CA_NO ;
	camera_set( wk->camera, CK_CLIP, &arg ) ;
	camera_shake_set( wk->camera, SHAKE_OFF ) ;
	memset( &arg, 0, sizeof( arg ) ) ;
	memset( &dot, 0, sizeof( dot ) ) ;
	arg.on = 1 ;
	arg.arg = CLIP_CHR ;
	arg.no = 0 ;
	arg.flag = CA_PL | CA_NO ;
	camera_set( wk->pl[0].camera, CK_CLIP, &arg ) ;
	camera_shake_set( wk->pl[0].camera, SHAKE_OFF ) ;
	arg.no = 1 ;
	camera_set( wk->pl[1].camera, CK_CLIP, &arg ) ;
	camera_shake_set( wk->pl[1].camera, SHAKE_OFF ) ;
	dot.x = 160 ;
	dot.y = 240 ;
	camera_scroll_set( wk->pl[0].camera, &dot ) ;
	dot.x = 480 ;
	dot.y = 240 ;
	camera_scroll_set( wk->pl[1].camera, &dot ) ;

	STG_LIGHT_INIT( 0.7f, 0, 0x1000, 1.0f, 1.0f, 1.0f ) ;
	morph_file_clear() ;
	task_create( sel_draw_task, TASK_SEL_DRAW ) ;
	task_create( view_task, TASK_VIEW ) ;
	task_create( pl_pos_task, TASK_PL_POS ) ;
	task_create( camera_task, TASK_CAMERA ) ;
	task_pause( TASK_PL_POS ) ;
	sel_load_init() ;
	task_create( sel_load_task, TASK_SEL_LOAD ) ;
	chr_load_init() ;
	task_create( chr_load_task, TASK_FILE_LOAD ) ;
	stg_load_init() ;
	stg_bank = 0 ;
	show_stg = stg_no[0] = SEL_STG ;
	sel_stg_read() ;
	task_create( stg_task, TASK_STG ) ;
	for( i = 0 ; i < CHR_SLOT_MAX ; i ++ ) pl_shine[i] = 0 ;
}

static void sel_view_end( SEL_WORK *wk )
{
	Sint32 i ;

	task_kill( TASK_FILE_LOAD ) ;
	task_kill( TASK_SEL_LOAD ) ;
	task_kill( TASK_SEL_DRAW ) ;
	task_kill( TASK_STG ) ;
	task_kill( TASK_CAMERA ) ;
	task_kill( TASK_PL_POS ) ;
	camera_start() ;
	for( i = 0 ; i < CHR_SLOT_MAX ; i ++ ) pl_shine[i] = 0 ;
}

#define MOTION_WORDS	26			/* a motion's head: where each bone's data begin */

/* one motion of a file kept, its data and then its head, with addresses for offsets;
   its end goes in the list */
#define MOTION_KEEP( chr, no, from )	{ \
	file_load( TEX_BUF, file_name[chr_file[0][chr][CHR_FILE_MOTION]] ) ; \
	to = from ; \
	ofs = ( ( Uint32 * )TEX_FILE )[no] ; \
	src = ( Uint32 * )( ofs + TEX_FILE ) ; \
	top = src[3] ; \
	src = ( Uint32 * )( top + TEX_FILE ) ; \
	size = ( ofs - top ) / 4 ; \
	for( i = size ; i > 0 ; i -- ) *dst ++ = *src ++ ; \
	if( 1 ) *tbl ++ = dst ;	/* forced */ \
	add = ( Uint32 )to - top ; \
	if( 0 ) dst = to + MOTION_WORDS ;	/* forced */ \
	for( i = 0 ; i < MOTION_WORDS ; i ++ ) *dst ++ = *src ++ + add ; \
}

/* the motions three of the fighters pose in, each from its own file */
static void sel_motion_load( void )
{
	Uint32 **tbl ;
	Uint32 *dst, *src, *to ;
	Uint32 ofs, top, add ;
	Sint32 size, i ;

	tbl = ( Uint32 ** )SEL_MOTION ;
	dst = ( Uint32 * )( SEL_MOTION + 0x100 ) ;
	MOTION_KEEP( KASUMI, 619, ( Uint32 * )( SEL_MOTION + 0x100 ) ) ;
	MOTION_KEEP( AYANE, 610, dst ) ;
	MOTION_KEEP( HAYABUSA, 68, dst ) ;
	if( 0 ) if( *dst < MOTION_WORDS ) file_load( src, file_name[i] ) ;	/* forced */
}

/* a player's keys as the screen takes them */
#define KEY_GET( to, from )	{ \
	to = 0 ; \
	if( from & KEY_UP ) to |= SK_UP ; \
	if( from & KEY_DOWN ) to |= SK_DOWN ; \
	if( from & KEY_RIGHT ) to |= SK_RIGHT ; \
	if( from & KEY_LEFT ) to |= SK_LEFT ; \
	if( from & KEY_B1 ) to |= SK_B1 ; \
	if( from & KEY_B2 ) to |= SK_B2 ; \
	if( from & KEY_B3 ) to |= SK_B3 ; \
}

static void sel_key_init( void )
{
	Uint16 on[PL_MAX], trg[PL_MAX] ;
	Uint16 *p, *q ;
	Sint32 i ;

	for( i = 0 ; i < PL_MAX ; i ++ ) {
		p = &on[i] ;
		q = &trg[i] ;
		KEY_GET( *p, key[i].on ) ;
		KEY_GET( *q, key[i].trg ) ;
	}
	for( i = 0 ; i < PL_MAX ; i ++ ) {
		sel_key[i].on = on[i] ;
		sel_key[i].trg = trg[i] ;
		sel_key[i].rep = trg[i] ;
	}
}

static void sel_key_read( void )
{
	Uint16 on[PL_MAX], trg[PL_MAX] ;
	Uint16 *p, *q ;
	Uint16 old, now ;
	Sint32 i ;

	for( i = 0 ; i < PL_MAX ; i ++ ) {
		p = &on[i] ;
		q = &trg[i] ;
		KEY_GET( *p, key[i].on ) ;
		KEY_GET( *q, key[i].trg ) ;
	}
	for( i = 0 ; i < PL_MAX ; i ++ ) {
		old = sel_key[i].on & 0xF7FF ;
		now = on[i] & 0xF7FF ;
		if( old == now ) {
			if( sel_key[i].cnt < SEL_TIME_MAX ) sel_key[i].cnt += nl_vwait_count ;
		}
		else sel_key[i].cnt = 0 ;
		sel_key[i].on = on[i] ;
		sel_key[i].trg = trg[i] ;
		if( sel_key[i].cnt >= REP_WAIT + REP_STEP ) sel_key[i].cnt = REP_WAIT ;
		if( sel_key[i].cnt == REP_WAIT ) sel_key[i].rep = sel_key[i].on ;
		else sel_key[i].rep = 0 ;
		if( sel_key[i].cnt == 0 ) sel_key[i].rep = sel_key[i].trg ;
	}
}

static void mode_sel_move( SEL_WORK *wk ) ;
static void mode_sel_disp( SEL_WORK *wk ) ;
#pragma inline( mode_sel_move, mode_sel_disp )

static void mode_sel_move( SEL_WORK *wk )
{
	SEL_STEP *st ;

	sel_step = SEL_STEP_MODE ;
	sel_key_read() ;
	st = &wk->st[SS_MODE] ;
	sel_join( wk ) ;
	if( st->end == 0 && st->state == SEL_ON ) ;		/* nothing is done */
	mode_sel_count( wk ) ;
	mode_sel_key( wk ) ;
	mode_sel_step( wk ) ;
}

static void mode_sel_disp( SEL_WORK *wk )
{
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	mode_sel_back( wk ) ;
	mode_sel_draw( wk ) ;
	mode_sel_time( wk ) ;
}

/* SS_MODE: the mode is chosen */
Sint32 mode_sel_main( SEL_WORK *wk )
{
	mode_sel_move( wk ) ;
	mode_sel_disp( wk ) ;
}

/* a player's times */
static void pl_count( SEL_PL *p ) ;
#pragma inline( pl_count )
static void pl_count( SEL_PL *p )
{
	if( p->on && p->time < SEL_TIME_MAX ) p->time += nl_vwait_count ;
	if( p->wait ) p->wait -= nl_vwait_count ;
}

/* the times that run while the mode is chosen */
static void mode_sel_count( SEL_WORK *wk )
{
	SEL_STEP *st ;
	SEL_PL *p ;

	st = &wk->st[SS_MODE] ;
	if( wk->time < SEL_TIME_MAX ) wk->time += nl_vwait_count ;
	for( p = wk->pl ; p < wk->pl + PL_MAX ; p ++ ) pl_count( p ) ;
	if( st->time < STEP_TIME_MAX ) st->time += nl_vwait_count ;
	if( st->state == SEL_ON ) st->limit = st->limit > 0 ? st->limit - nl_vwait_count : 0 ;
	if( st->end && st->wait > 0 ) st->wait -= nl_vwait_count ;
	st->cnt = st->cnt > 0 ? st->cnt - nl_vwait_count : 0 ;
}

/* the mode taken by the player whose turn it is. When both play, the one who came in says only
   whether it is a tag battle; if that isn't what the other plays, the other then says it too */
static void mode_sel_key( SEL_WORK *wk )
{
	SEL_STEP *st ;
	SEL_PL *p ;
	Sint32 i ;
	Sint32 tag, now ;
	Sint32 old ;

	st = &wk->st[SS_MODE] ;
	if( st->end == 0 && st->state == SEL_ON ) {
		tag = wk->pl[main_pl].mode == MODE_TAG ;
		if( wk->pl[0].on && wk->pl[1].on ) {
			for( i = 0 ; i < PL_MAX ; i ++ ) {
				p = &wk->pl[i] ;
				if( i == main_pl && !wk->vs ) continue ;
				else {
					if( i != main_pl && wk->vs ) continue ;
					if( mode_now( wk ) == SEL_TAG ) wk->mode_no = mode_find( SEL_TAG, wk ) ;
					else wk->mode_no = 0 ;
					if( p->on && sel_key[i].rep ) {
						old = wk->mode_no ;
						if( sel_key[i].rep & ( SK_LEFT | SK_RIGHT ) ) {
							if( mode_now( wk ) == SEL_TAG ) wk->mode_no = 0 ;
							else wk->mode_no = mode_find( SEL_TAG, wk ) ;
						}
						if( wk->mode_no != old ) snd_se( SE_CURSOR ) ;
						wk->mode = mode_now( wk ) ;
						if( ( sel_key[i].trg & SK_BUTTON ) && p->wait == 0 ) {
							if( i == main_pl ) {
								st->wait = 30 ;
								st->end = 1 ;
								wk->pl[i ^ 1].wait = p->wait = 60 ;
							}
							else {
								now = wk->mode == SEL_TAG ;
								if( now == tag ) {
									st->wait = 30 ;
									st->end = 1 ;
								}
								else {
									wk->vs = 1 ;
									st->limit = SEL_LIMIT( 10 ) ;
								}
								wk->pl[i ^ 1].wait = p->wait = 60 ;
							}
							snd_se( SE_DECIDE ) ;
						}
					}
				}
			}
		}
		else {
			for( i = 0 ; i < PL_MAX ; i ++ ) {
				p = &wk->pl[i] ;
				if( i != wk->side ) continue ;
				if( p->on && sel_key[i].rep ) {
					old = wk->mode_no ;
					if( sel_key[i].rep & SK_RIGHT ) {
						wk->mode_no = wk->mode_no + 1 ;
						if( wk->mode_num <= wk->mode_no ) wk->mode_no = 0 ;
					}
					if( sel_key[i].rep & SK_LEFT ) {
						wk->mode_no = wk->mode_no - 1 ;
						if( wk->mode_no < 0 ) wk->mode_no = wk->mode_num - 1 ;
					}
					if( wk->mode_no != old ) snd_se( SE_CURSOR ) ;
					wk->mode = mode_now( wk ) ;
					if( ( sel_key[i].trg & SK_BUTTON ) && p->wait == 0 ) {
						st->wait = 30 ;
						st->end = 1 ;
						wk->pl[i ^ 1].wait = p->wait = 60 ;
						snd_se( SE_DECIDE ) ;
					}
				}
			}
		}
	}
}

/* the screen opened, closed when its time is up or the mode is taken, and the next one begun */
static void mode_sel_step( SEL_WORK *wk )
{
	SEL_STEP *st ;
	SEL_PL *p ;
	Sint32 i ;
	Sint32 tag, no ;

	st = &wk->st[SS_MODE] ;
	if( st->limit <= 0 && st->end == 0 ) {
		st->wait = 30 ;
		st->end = 1 ;
		snd_se( SE_DECIDE ) ;
		if( wk->pl[0].on && wk->pl[1].on ) {
			wk->mode = mode_now( wk ) ;
			if( !wk->vs ) {
				tag = wk->pl[main_pl].mode == MODE_TAG ;
				no = wk->mode == SEL_TAG ;
				if( no != tag ) {
					wk->vs = 1 ;
					st->limit = SEL_LIMIT( 10 ) ;
					st->end = 0 ;
				}
			}
			wk->pl[0].wait = wk->pl[1].wait = 60 ;
		}
	}
	if( st->end ) {
		for( i = 0 ; i < PL_MAX ; i ++ ) {
			p = &wk->pl[i] ;
			if( !p->on ) continue ;
			if( sel_key[i].trg & SK_BUTTON ) st->wait = 0 ;
		}
	}
	if( st->wait <= 0 && st->end && st->state == SEL_ON ) {
		st->state = SEL_CLOSE ;
		st->cnt = OPEN_TIME ;
	}
	if( st->state == SEL_CLOSE && st->cnt <= 0 ) {
		mode_sel_end( wk ) ;
		wk->step_old = wk->step ;
		wk->step = SS_CHR ;
		for( i = 0 ; i < PL_MAX ; i ++ ) {
			if( wk->pl[i].on ) {
				Sint32 chr, costume ;

				chr = pl_info[i].chr = wk->pl[i].chr ;
				costume = pl_info[i].costume = wk->pl[i].costume ;
				sel_chr_show( i, i == 0 ? 0 : 1, chr, costume ) ;
			}
		}
		if( wk->pl[0].on && wk->pl[1].on && !wk->both ) {
			if( mode_sel == MODE_TAG && ( wk->pl[main_pl].mode == MODE_STORY || wk->pl[main_pl].mode == MODE_TIME ||
				wk->pl[main_pl].mode == MODE_SURVIVAL ) ) {
				Sint32 chr, costume, cur ;
				Sint32 pl, no, next, other ;

				p = &wk->pl[main_pl] ;
				chr = chr_rival[sel_chr[main_pl][0]] ;
				cur = chr_find( chr, wk ) ;
				p->cur = cur ;
				p->cost[cur] = costume_find( 0, main_pl, wk ) ;
				if( wk->cost_ck ) {
					while( !costume_new_ck( wk, main_pl ) ) {
						p->cost[cur] ++ ;
						p->cost[cur] %= p->costume_num[cur] ;
					}
				}
				p->chr = chr ;
				costume = chr_costume[cur][p->cost[cur]] ;
				p->costume = costume ;
				p->ready = 0 ;
				pl_info[main_pl].disp = 0 ;
				pl = main_pl ;
				other = pl ^ 1 ;
				no = other ? 0 : 1 ;
				next = other ? 2 : 3 ;
				if( p->show_no == no ) no = next ;
				sel_chr_show( pl, no, chr, costume ) ;
			}
		}
	}
	if( st->state == SEL_OPEN && st->cnt <= 0 ) st->state = SEL_ON ;
}

/* the time left, a number whose two digits are pictures of a texture of 4 by 8 */
static void mode_sel_time( SEL_WORK *wk )
{
	SEL_STEP *st ;
	NLSPR buf, *spr ;
	SEL_BAR bar ;
	Sint32 n, no ;
	Sint32 u, v ;
	Float t, a ;

	spr = &buf ;
	st = &wk->st[SS_MODE] ;
	nlSetCommonTextureOffset( 0 ) ;
	n = st->limit / 60 ;
	if( n > 30 ) n = 30 ;
	no = n < 0 ? 0 : n ;
	spr->tex = TEX_TIME ;
	spr->x = 320.0f ;
	spr->y = 82.0f ;
	spr->z = 0.1f ;
	spr->sx = 0.25f ;
	spr->sy = 0.125f ;
	spr->ang = 0 ;
	spr->alpha = 1.0f ;
	spr->trans = NLSPR_TRNSL ;
	spr->attr = NLSPR_TOP | NLSPR_BILINEAR ;
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	switch( st->state ) {
	case SEL_OPEN :
		t = 16 - st->cnt ;
		t *= 1.0f / 16.0f ;
		if( 0.0f < t ) {
			if( t > 1.0f ) t = 1.0f ;
			if( t < 0.0f ) a = 0.0f ;
			else a = t ;
			spr->u0 = spr->sx * ( no % 4 ) ;
			spr->v0 = spr->sy * ( no / 4 ) ;
			spr->u1 = spr->u0 + spr->sx ;
			spr->v1 = spr->v0 + spr->sy ;
			spr->sy *= a ;
			spr->y += 24.0f * ( 1.0f - a ) ;
			spr->sx *= 1.5f ;
			spr->sy *= 1.5f ;
			nlSprPut( spr ) ;
			bar.x = 272.0f ;
			bar.y = 84.0f ;
			bar.z = 0.3f ;
			bar.w = 96.0f ;
			bar.h = 48.0f ;
			bar.alpha = 0.5f ;
			bar.h *= a ;
			bar.y += ( 48.0f - bar.h ) * 0.5f ;
			sel_bar_put( &bar ) ;
		}
		break ;
	case SEL_ON :
		spr->u0 = spr->sx * ( no % 4 ) ;
		spr->v0 = spr->sy * ( no / 4 ) ;
		spr->u1 = spr->u0 + spr->sx ;
		spr->v1 = spr->v0 + spr->sy ;
		spr->sx *= 1.5f ;
		spr->sy *= 1.5f ;
		nlSprPut( spr ) ;
		bar.x = 272.0f ;
		bar.y = 84.0f ;
		bar.z = 0.3f ;
		bar.w = 96.0f ;
		bar.h = 48.0f ;
		bar.alpha = 0.5f ;
		sel_bar_put( &bar ) ;
		break ;
	case SEL_CLOSE :
		t = st->cnt ;
		t *= 1.0f / 16.0f ;
		if( t <= 0.0f ) break ;
		t = t > 1.0f ? 1.0f : t ;
		a = t < 0.0f ? 0.0f : t ;
		spr->u0 = spr->sx * ( no % 4 ) ;
		spr->v0 = spr->sy * ( no / 4 ) ;
		spr->u1 = spr->u0 + spr->sx ;
		spr->v1 = spr->v0 + spr->sy ;
		spr->sy *= a ;
		spr->y += 24.0f * ( 1.0f - a ) ;
		spr->sx *= 1.5f ;
		spr->sy *= 1.5f ;
		nlSprPut( spr ) ;
		bar.x = 272.0f ;
		bar.y = 84.0f ;
		bar.z = 0.3f ;
		bar.w = 96.0f ;
		bar.h = 48.0f ;
		bar.alpha = 0.5f ;
		bar.h *= a ;
		bar.y += ( 48.0f - bar.h ) * 0.5f ;
		sel_bar_put( &bar ) ;
		break ;
	}
}

/* the screen's title and its band, which come in from the right and the left */
static void mode_sel_back( SEL_WORK *wk )
{
	SEL_STEP *st ;
	NLSPR buf, *spr ;
	SEL_BAR bar ;
	Sint32 n ;
	Float t ;

	spr = &buf ;
	st = &wk->st[SS_MODE] ;
	nlSetCommonTextureOffset( 0 ) ;
	spr->tex = TEX_TITLE_MODE ;
	spr->x = 320.0f ;
	spr->y = 16.0f ;
	spr->z = 0.15f ;
	spr->sx = 1.4f ;
	spr->sy = 1.4f ;
	spr->u0 = spr->v0 = 0.0f ;
	spr->u1 = spr->v1 = 1.0f ;
	spr->ang = 0 ;
	spr->alpha = 1.0f ;
	spr->trans = NLSPR_TRNSL ;
	spr->attr = NLSPR_TOP | NLSPR_BILINEAR ;
	switch( st->state ) {
	case SEL_OPEN :
		n = st->cnt ;
		t = n * n ;
		t *= 1.0f * ( 1.0f / 16.0f ) ;
		t *= 1.0f * ( 1.0f / 16.0f ) ;
		spr->x += 320.0f * t ;
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
		nlSprPut( spr ) ;
		bar.x = st->cnt - 16 ;
		bar.x *= 40.0f ;
		bar.x = bar.x > 640.0f ? 640.0f : bar.x ;
		bar.x = bar.x < -32.0f ? -32.0f : bar.x ;
		bar.w = 960.0f ;
		bar.y = 8.0f ;
		bar.h = 64.0f ;
		bar.z = 0.3f ;
		bar.alpha = 0.5f ;
		sel_bar_put( &bar ) ;
		break ;
	case SEL_ON :
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
		nlSprPut( spr ) ;
		bar.x = 0.0f ;
		bar.w = 640.0f ;
		bar.y = 8.0f ;
		bar.h = 64.0f ;
		bar.z = 0.3f ;
		bar.alpha = 0.5f ;
		sel_bar_put2( &bar ) ;
		break ;
	case SEL_CLOSE :
		n = OPEN_TIME - st->cnt ;
		t = n * n ;
		t *= 1.0f * ( 1.0f / 16.0f ) ;
		t *= 1.0f * ( 1.0f / 16.0f ) ;
		spr->x -= 320.0f * t ;
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
		nlSprPut( spr ) ;
		bar.x = 0.0f ;
		bar.w = 640.0f ;
		bar.y = 8.0f ;
		bar.h = 64.0f ;
		bar.z = 0.3f ;
		bar.alpha = 0.5f ;
		sel_bar_put2( &bar ) ;
		break ;
	}
}

/* the modes in a row and the name of the one the cursor is on; with two players, whether the teams
   fight in turn, and whose turn it is to say so */
static void mode_sel_draw( SEL_WORK *wk )
{
	SEL_STEP *st ;
	NLSPR buf, *spr ;
	SEL_BAR bar ;
	Sint32 i ;
	Sint32 d, n ;
	Float x, a, b, t ;
	Float wave ;

	spr = &buf ;
	st = &wk->st[SS_MODE] ;
	nlSetCommonTextureOffset( 0 ) ;
	if( wk->pl[0].on && wk->pl[1].on ) {
		spr->y = 232.0f ;
		spr->z = 0.14f ;
		spr->sy = spr->sx = 1.0f ;
		spr->u0 = spr->v0 = 0.0f ;
		spr->u1 = spr->v1 = 1.0f ;
		spr->ang = 0 ;
		spr->alpha = 1.0f ;
		spr->trans = NLSPR_TRNSL ;
		spr->attr = NLSPR_TOP | NLSPR_BILINEAR ;
		if( wk->vs ) {
			x = main_pl == 0 ? 160 : 480 ;
			if( backup->nation == NATION_JAPAN ) spr->tex = TEX_TURN2_J ;
			else spr->tex = TEX_TURN2_E ;
		}
		else {
			x = main_pl != 0 ? 160 : 480 ;
			if( backup->nation == NATION_JAPAN ) spr->tex = TEX_TURN_J ;
			else spr->tex = TEX_TURN_E ;
		}
		spr->x = x ;
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
		nlSprPut( spr ) ;
		spr->x = x - 80.0f ;
		spr->y = 292.0f ;
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
		for( i = 0 ; i < PL_MAX ; i = i + 1 ) {
			spr->tex = i == 0 ? TEX_NOT_TAG : TEX_TAG ;
			if( ( mode_now( wk ) != SEL_TAG && i == 0 ) || ( mode_now( wk ) == SEL_TAG && i != 0 ) ) {
				wave = fsca_cos( BLINK_ANG( st->time ) ) * 0.125f ;
				spr->alpha = wave + 0.875f ;
				spr->sx = 1.0f ;
				spr->sy = 1.0f ;
				spr->y -= 0.0f ;
			}
			else {
				spr->alpha = 0.5f ;
				spr->sx = 1.0f ;
				spr->sy = 1.0f ;
				spr->y = 292.0f ;
				spr->sx = 0.75f ;
				spr->sy = 0.75f ;
				spr->y -= -16.0f ;
			}
			nlSprPut( spr ) ;
			spr->y = 292.0f ;
			spr->sx = 1.0f ;
			spr->sy = 1.0f ;
			spr->x += 160.0f ;
		}
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
		spr->tex = TEX_BAR ;
		spr->x = 0.0f ;
		spr->y = 212.0f ;
		spr->z = 0.3f ;
		spr->sx = 80.0f ;
		spr->sy = 25.0f ;
		spr->alpha = 0.5f ;
		spr->attr = NLSPR_LEFT_TOP ;
		nlSprPut( spr ) ;
		spr->tex = TEX_BAR_EDGE ;
		spr->z = 0.2f ;
		spr->sy = 0.25f ;
		spr->trans = NLSPR_OPAQUE ;
		nlSprPut( spr ) ;
		spr->y += 198.0f ;
		nlSprPut( spr ) ;
	}
	else {
		spr->x = 320.0f ;
		spr->y = 260.0f ;
		spr->z = 0.14f ;
		spr->sx = spr->sy = 1.0f ;
		spr->u0 = spr->v0 = 0.0f ;
		spr->u1 = spr->v1 = 1.0f ;
		spr->ang = 0 ;
		spr->alpha = 1.0f ;
		spr->trans = NLSPR_TRNSL ;
		spr->attr = NLSPR_TOP | NLSPR_BILINEAR ;
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
		switch( st->state ) {
		case SEL_OPEN :
			n = st->cnt ;
			t = n * n ;
			t *= 1.0f * ( 1.0f / 16.0f ) ;
			t *= 1.0f * ( 1.0f / 16.0f ) ;
			d = ( t + 1.0f ) * 64.0f ;
			spr->x -= ( wk->mode_num * d - d ) ;
			d *= 2 ;
			a = OPEN_TIME - st->cnt ;
			a *= 1.0f / 16.0f ;
			if( a > 1.0f ) a = 1.0f ;
			b = a < 0.0f ? 0.0f : a ;
			for( i = 0 ; i < wk->mode_num ; i ++ ) {
				spr->tex = mode_tex[mode_list[i]] ;
				spr->alpha = b * 0.5f ;
				spr->sx = 0.875f ;
				spr->sy = 0.875f ;
				spr->y = 268.0f ;
				nlSprPut( spr ) ;
				spr->x += d ;
			}
			spr->sx = 1.0f ;
			spr->sy = 1.0f ;
			spr->x = 320.0f ;
			spr->y = 380.0f ;
			spr->alpha = b ;
			spr->tex = mode_word_tex[mode_list[wk->mode_no]] ;
			nlSprPut( spr ) ;
			bar.x = st->cnt - 16 ;
			bar.x = 0.0f - bar.x * 40.0f ;
			bar.x -= 32.0f ;
			bar.x = bar.x > -32.0f ? -32.0f : bar.x ;
			bar.x = bar.x < -640.0f ? -640.0f : bar.x ;
			bar.w = 704.0f ;
			bar.y = 272.0f ;
			bar.h = 160.0f ;
			bar.z = 0.3f ;
			bar.alpha = 0.5f ;
			sel_bar_put( &bar ) ;
			break ;
		case SEL_ON :
			spr->x -= ( wk->mode_num * 64 - 64 ) ;
			wave = fsca_cos( BLINK_ANG( st->time - OPEN_TIME ) ) * 0.125f ;
			a = wave + 0.875f ;
			for( i = 0 ; i < wk->mode_num ; i ++ ) {
				spr->tex = mode_tex[mode_list[i]] ;
				spr->alpha = i == wk->mode_no ? a : 0.5f ;
				if( i == wk->mode_no ) {
					spr->sx = 1.0f ;
					spr->sy = 1.0f ;
					spr->y = 260.0f ;
				}
				else {
					spr->sx = 1.0f ;
					spr->sy = 1.0f ;
					spr->y = 260.0f ;
					spr->sx = 0.875f ;
					spr->sy = 0.875f ;
					spr->y -= -8.0f ;
				}
				nlSprPut( spr ) ;
				spr->x += 128.0f ;
			}
			spr->sx = 1.0f ;
			spr->sy = 1.0f ;
			spr->x = 320.0f ;
			spr->y = 380.0f ;
			spr->alpha = 1.0f ;
			spr->tex = mode_word_tex[mode_list[wk->mode_no]] ;
			nlSprPut( spr ) ;
			bar.x = 0.0f ;
			bar.w = 640.0f ;
			bar.y = 272.0f ;
			bar.h = 160.0f ;
			bar.z = 0.3f ;
			bar.alpha = 0.5f ;
			sel_bar_put2( &bar ) ;
			break ;
		case SEL_CLOSE :
			n = OPEN_TIME - st->cnt ;
			t = n * n ;
			t *= 1.0f * ( 1.0f / 16.0f ) ;
			t *= 1.0f * ( 1.0f / 16.0f ) ;
			d = ( t + 1.0f ) * 64.0f ;
			spr->x -= ( wk->mode_num * d - d ) ;
			d *= 2 ;
			a = st->cnt - 16 ;
			a *= 1.0f / 16.0f ;
			if( a > 1.0f ) a = 1.0f ;
			b = a < 0.0f ? 0.0f : a ;
			for( i = 0 ; i < wk->mode_num ; i ++ ) {
				spr->tex = mode_tex[mode_list[i]] ;
				spr->alpha = b * 0.5f ;
				spr->sx = 0.875f ;
				spr->sy = 0.875f ;
				spr->y = 268.0f ;
				nlSprPut( spr ) ;
				spr->x += d ;
			}
			spr->sx = 1.0f ;
			spr->sy = 1.0f ;
			spr->x = 320.0f ;
			spr->y = 380.0f ;
			spr->alpha = b ;
			spr->tex = mode_word_tex[mode_list[wk->mode_no]] ;
			nlSprPut( spr ) ;
			t = st->cnt ;
			t *= 1.0f / 16.0f ;
			t = t > 1.0f ? 1.0f : t ;
			t = t < 0.0f ? 0.0f : t ;
			bar.x = 0.0f ;
			bar.w = 640.0f ;
			bar.y = 272.0f ;
			bar.h = 160.0f * t ;
			bar.y += ( 160.0f - bar.h ) * 0.5f ;
			bar.z = 0.3f ;
			bar.alpha = 0.5f ;
			sel_bar_put2( &bar ) ;
			break ;
		}
	}
}

/****************************************************************/
/*			Fighters and costumes								*/
/****************************************************************/
/* the time given to choose the fighters */
static void chr_limit_set( SEL_WORK *wk ) ;
#pragma inline( chr_limit_set )

static void chr_limit_set( SEL_WORK *wk )
{
	if( wk->mode == SEL_TAG ) wk->st[SS_CHR].limit = SEL_LIMIT( 20 ) ;
	else wk->st[SS_CHR].limit = SEL_LIMIT( 15 ) ;
	return ;
}

/* the fighter under a side's cursor shown in its other place, the one shown now left until it has come */
#define CHR_SHOW( p, pl )	{ \
	Sint32 no, next ; \
	Sint32 chr, costume ; \
	no = ( pl ) == 0 ? 0 : 1 ; \
	next = ( pl ) == 0 ? 2 : 3 ; \
	if( ( p )->show_no != no ) next = no ; \
	chr = chr_list[( p )->cur] ; \
	costume = chr_costume[( p )->cur][( p )->cost[( p )->cur]] ; \
	( p )->ready = 0 ; \
	pl_info[pl].disp = 0 ; \
	sel_chr_show( ( pl ), next, chr, costume ) ; }

static Sint32 chr_sel_disp( SEL_WORK *wk ) ;
static void pl_again( SEL_PL *p ) ;
#pragma inline( pl_again )

static void pl_again( SEL_PL *p )
{
	p->num = 0 ;
	p->done_time = 0 ;
}

static void chr_sel_move( SEL_WORK *wk ) ;
#pragma inline( chr_sel_move )

static void chr_sel_move( SEL_WORK *wk )
{
	sel_step = SEL_STEP_CHR ;
	sel_key_read() ;
	chr_sel_join( wk ) ;
	chr_sel_count( wk ) ;
	chr_sel_key( wk ) ;
	chr_sel_order( wk ) ;
	chr_sel_step( wk ) ;
}

Sint32 chr_sel_main( SEL_WORK *wk )
{
	chr_sel_move( wk ) ;
	return chr_sel_disp( wk ) ;
}

/* a side that comes in chooses from the start */
static void chr_sel_join( SEL_WORK *wk )
{
	SEL_STEP *st ;
	SEL_PL *p ;
	Sint32 i, join ;

	st = &wk->st[SS_CHR] ;
	join = sel_join( wk ) ;
	if( join ) {
		if( st->end ) st->end = 0 ;
		if( st->state == SEL_CLOSE ) st->state = SEL_ON ;
		for( i = 0 ; i < PL_MAX ; i ++ ) {
			if( !( ( i + 1 ) & join ) ) continue ;
			pl_again( &wk->pl[i] ) ;
		}
		chr_limit_set( wk ) ;
	}
}

/* the times that run while the fighters are chosen: each side's under the cursor and for each
   fighter it has chosen, and the step's */
static void chr_sel_count( SEL_WORK *wk )
{
	SEL_STEP *st ;
	SEL_PL *p ;
	Sint32 i, j ;

	st = &wk->st[SS_CHR] ;
	if( wk->time < SEL_TIME_MAX ) wk->time += nl_vwait_count ;
	for( i = 0 ; i < PL_MAX ; i ++ ) {
		p = &wk->pl[i] ;
		if( p->on && p->time < SEL_TIME_MAX ) p->time += nl_vwait_count ;
		if( p->wait ) p->wait -= nl_vwait_count ;
		if( st->state == SEL_CLOSE ) {
			if( p->cur_time > 0 ) p->cur_time -= nl_vwait_count ;
		}
		else {
			if( p->on && st->time < STEP_TIME_MAX ) p->cur_time += nl_vwait_count ;
			if( p->on && st->time < STEP_TIME_MAX ) {
				for( j = 0 ; j < p->num ; j ++ ) p->num_time[j] += nl_vwait_count ;
			}
		}
	}
	if( st->time < STEP_TIME_MAX ) st->time += nl_vwait_count ;
	if( st->state == SEL_ON && st->limit > 0 ) st->limit -= nl_vwait_count ;
	if( st->end && st->wait > 0 ) st->wait -= nl_vwait_count ;
	for( i = 0 ; i < PL_MAX ; i ++ ) {
		p = &wk->pl[i] ;
		if( wk->num <= p->num ) {
			if( p->done_time < STEP_TIME_MAX ) p->done_time += nl_vwait_count ;
		}
	}
	st->cnt = st->cnt > 0 ? st->cnt - nl_vwait_count : 0 ;
}

/* the keys of a side still choosing. The fighters are in two rows: up and down go to the other
   row, or through the costumes of the one the cursor is on */
static void chr_sel_key( SEL_WORK *wk )
{
	SEL_PL *p ;
	Sint32 i ;
	Sint32 half ;
	Sint32 cur, cost ;
	Sint32 same, left, max ;
	Sint32 back, next ;
	Sint32 chr, costume ;
	Sint32 ok ;

	if( wk->st[SS_CHR].end ) return ;
	if( wk->st[SS_CHR].state == SEL_ON ) {
		half = SEL_HALF( wk ) ;
		for( i = 0 ; i < PL_MAX ; i ++ ) {
			p = &wk->pl[i] ;
			if( p->on && wk->num > p->num ) {
				cost = p->cost[p->cur] ;
				cur = p->cur ;
				same = 1 ;
				left = 1 ;
				if( sel_key[i].rep & SK_UP ) {
					if( half > p->cur ) {
						max = p->costume_num[p->cur] ;
						p->cost[p->cur] ++ ;
						p->cost[p->cur] %= max ;
						left = same = 1 ;
					}
					else {
						p->cur_cnt = 16 ;
						p->cur = p->cur - half ;
						if( p->cur < 0 ) p->cur = p->cur + wk->chr_num ;
						p->chr = chr_list[p->cur] ;
						same = 0 ;
						left = half / 2 > p->cur % half ? 1 : 0 ;
					}
				}
				if( sel_key[i].rep & SK_DOWN ) {
					if( half <= p->cur ) {
						max = p->costume_num[p->cur] ;
						p->cost[p->cur] ++ ;
						p->cost[p->cur] %= max ;
						left = same = 1 ;
					}
					else {
						p->cur_cnt = 16 ;
						p->cur = p->cur + half ;
						if( wk->chr_num <= p->cur ) p->cur = p->cur - wk->chr_num ;
						p->chr = chr_list[p->cur] ;
						same = 0 ;
						left = half / 2 > p->cur % half ? 1 : 0 ;
					}
				}
				if( sel_key[i].rep & SK_LEFT ) {
					p->cur_cnt = 16 ;
					if( p->cur % half == 0 ) {
						p->cur += half ;
						if( wk->chr_num <= p->cur ) p->cur = wk->chr_num ;
					}
					p->cur -- ;
					if( p->cur < 0 ) p->cur += wk->chr_num ;
					p->chr = chr_list[p->cur] ;
					left = same = 0 ;
				}
				if( sel_key[i].rep & SK_RIGHT ) {
					p->cur_cnt = 16 ;
					p->cur ++ ;
					if( p->cur % half == 0 ) p->cur -= half ;
					if( wk->chr_num <= p->cur ) p->cur -= wk->chr_num ;
					p->chr = chr_list[p->cur] ;
					same = 0 ;
					left = 1 ;
				}
				if( wk->cost_ck ) {
					back = same == 1 && left == 0 ? 1 : 0 ;
					next = back == 0 ;
					costume_step( wk, next, i ) ;
					if( !costume_new_ck( wk, i ) ) {
						if( same == 0 ) next = left == 1 ;
						else next = i == 0 ;
						chr_step( wk, next, i ) ;
					}
				}
				if( p->cost[p->cur] < 0 ) p->cost[p->cur] = p->costume_num[p->cur] - 1 ;
				if( p->costume_num[p->cur] <= p->cost[p->cur] ) p->cost[p->cur] = 0 ;
				p->chr = chr_list[p->cur] ;
				p->costume = chr_costume[p->cur][p->cost[p->cur]] ;
				if( sel_key[i].trg & SK_BUTTON ) {
					if( p->wait == 0 && chr_ok( p->chr ) ) {
						snd_se( SE_DECIDE ) ;
						chr_sel_set( wk, i ) ;
						p->wait = 24 ;
						p->num_time[p->num - 1] = 0 ;
						if( wk->num > p->num ) {
							Sint32 n ;

							n = p->num - 1 ;
							if( p->mode == MODE_TAG && start_cont ) {
								chr = *( sel_chr[i] + n + 1 ) ;
								costume = *( sel_costume[i] + n + 1 ) ;
							}
							else {
								chr = chr_rival[p->chr] ;
								costume = 0 ;
							}
							p->cur = chr_find( chr, wk ) ;
							p->cost[p->cur] = costume_find( costume, i, wk ) ;
							left = half / 2 > p->cur % half ? 1 : 0 ;
							if( wk->cost_ck ) {
								costume_step( wk, 1, i ) ;
								if( !costume_new_ck( wk, i ) ) {
									next = left == 1 ;
									chr_step( wk, next, i ) ;
								}
							}
						}
					}
				}
				p->chr = chr_list[p->cur] ;
				p->costume = chr_costume[p->cur][p->cost[p->cur]] ;
				ok = cost != p->cost[p->cur] ;
				ok = ok || cur != p->cur ;
				if( ok ) {
					p->cur_time = 0 ;
					p->wait = 0 ;
					snd_se( SE_CURSOR ) ;
					CHR_SHOW( p, i )
				}
			}
		}
	}
}

/* the order a team fights in, once its fighters are chosen */
static void chr_sel_order( SEL_WORK *wk )
{
	SEL_PL *p ;
	Sint32 i ;
	Sint32 down, move ;

	if( wk->st[SS_CHR].end ) return ;
	if( wk->st[SS_CHR].state == SEL_ON ) {
		for( i = 0 ; i < PL_MAX ; i ++ ) {
			p = &wk->pl[i] ;
			if( !p->order_on ) continue ;
			if( wk->num > p->num ) continue ;
			if( wk->num <= p->order_num ) continue ;
			move = 0 ;
			if( sel_key[i].rep & SK_DOWN ) {
				move = 1 ;
				down = 1 ;
			}
			if( sel_key[i].rep & SK_UP ) {
				move = 1 ;
				down = 0 ;
			}
			if( move ) {
				p->wait = 0 ;
				if( down ) {
					p->order_cur ++ ;
					if( p->order_cur >= 2 ) p->order_cur = 0 ;
				}
				else {
					if( p->order_cur <= 0 ) p->order_cur = 2 ;
					p->order_cur -- ;
				}
				snd_se( SE_CURSOR ) ;
			}
			if( ( sel_key[i].trg & SK_BUTTON ) && p->wait == 0 ) {
				team_order_set( wk, i ) ;
				p->wait = 24 ;
				snd_se( SE_DECIDE ) ;
			}
		}
	}
}

/* a stage asked for in a slot */
static void stg_ask( Sint32 no, Sint32 stg, Sint32 slot ) ;
#pragma inline( stg_ask )
static void stg_ask( Sint32 no, Sint32 stg, Sint32 slot )
{
	SEL_STG_LOAD *w ;

	if( no != 0 ) return ;
	w = &sel_stg_load[no] ;
	w->state = 0 ;
	w->slot = slot ;
	w->stg = stg ;
}

/* the first stage asked for, as the stages' screen opens */
static void stg_ask_first( Sint32 no, Sint32 slot, Sint32 stg ) ;
#pragma inline( stg_ask_first )
static void stg_ask_first( Sint32 no, Sint32 slot, Sint32 stg )
{
	if( no != 0 ) return ;
	sel_stg_load[no].state = 0 ;
	sel_stg_load[no].slot = slot ;
	sel_stg_load[no].stg = stg ;
}

/* the step opened, closed when its time is up or all is chosen, and the stage's begun, or the
   screen left */
static void chr_sel_step( SEL_WORK *wk )
{
	SEL_STEP *st ;
	SEL_PL *p ;
	SEL_PL *p1, *p2 ;
	Sint32 i ;
	Sint32 half, next ;
	Sint32 ok ;
	Sint32 chr ;

	p1 = &wk->pl[0] ;
	p2 = &wk->pl[1] ;
	st = &wk->st[SS_CHR] ;
	half = SEL_HALF( wk ) ;
	if( !st->end && st->limit <= 0 ) {
		for( i = 0 ; i < PL_MAX ; i ++ ) {
			p = &wk->pl[i] ;
			while( p->num < wk->num ) {
				if( wk->cost_ck ) {
					costume_step( wk, 1, i ) ;
					if( !costume_new_ck( wk, i ) ) {
						next = half / 2 > p->cur % half ? 1 : 0 ;
						chr_step( wk, next, i ) ;
					}
				}
				chr_sel_set( wk, i ) ;
				snd_se( SE_DECIDE ) ;
				if( p->num < wk->num ) {
					chr = chr_rival[p->chr] ;
					p->cur = chr_find( chr, wk ) ;
					p->cost[p->cur] = costume_find( 0, i, wk ) ;
					if( wk->cost_ck ) {
						costume_step( wk, 1, i ) ;
						if( !costume_new_ck( wk, i ) ) {
							next = half / 2 > p->cur % half ? 1 : 0 ;
							chr_step( wk, next, i ) ;
						}
					}
					p->chr = chr_list[p->cur] ;
					p->costume = chr_costume[p->cur][p->cost[p->cur]] ;
					p->wait = 0 ;
					snd_se( SE_CURSOR ) ;
					CHR_SHOW( p, i )
				}
			}
			if( p->order_on ) {
				while( p->order_num < wk->num ) team_order_set( wk, i ) ;
				snd_se( SE_DECIDE ) ;
			}
		}
	}
	if( st->end ) {
		if( pl_info[0].move_stat == MV_END || !wk->pl[0].on ) p1->posed = 1 ;
		if( pl_info[1].move_stat == MV_END || !wk->pl[1].on ) p2->posed = 1 ;
		ok = p1->posed && p2->posed ;
		if( !ok ) {
			if( st->wait <= 60 ) st->wait = 60 ;
		}
		for( i = 0 ; i < PL_MAX ; i ++ ) {
			p = &wk->pl[i] ;
			if( !p->on ) continue ;
			if( !( sel_key[i].trg & SK_BUTTON ) ) continue ;
			st->wait = 0 ;
		}
	}
	if( st->end == 0 ) {
		ok = wk->num <= p1->num && wk->num <= p2->num ;
		ok = ok && ( !p1->order_on || p1->order_num >= wk->num ) ;
		ok = ok && ( !p2->order_on || p2->order_num >= wk->num ) ;
		if( ok ) {
			st->wait = 60 ;
			st->end = 1 ;
		}
		wk->step_next = SS_MAX ;
	}
	ok = vs_cnt >= backup->vs_stage ;
	ok = ok && backup->vs_stage ;
	ok = ok && !vs_stg02[main_pl ^ 1] ;
	if( wk->mode == SEL_TAG ) {
		show_stg = STG_NOW = STG_DANGER_ZONE2 ;
		vs_stg_sel = 1 ;
		wk->stg_no = stg_find( STG_DANGER_ZONE2 ) ;
		ok = 0 ;
	}
	if( st->wait <= 0 && st->end ) {
		if( st->state == SEL_ON ) {
			st->state = SEL_CLOSE ;
			st->cnt = OPEN_TIME ;
			for( i = 0 ; i < PL_MAX ; i ++ ) {
				p = &wk->pl[i] ;
				if( !p->on ) continue ;
				p->cur_time = OPEN_TIME ;
			}
		}
		if( p1->on && p2->on && ok ) wk->step_next = SS_STG ;
		else wk->step_next = SS_MAX ;
	}
	if( st->state == SEL_CLOSE && st->cnt <= 0 ) {
		if( p1->on && p2->on && ok ) {
			CAM_DOT dot ;

			vs_cnt = 0 ;
			vs_stg_sel = 1 ;
			show_stg = STG_NOW = sel_stg[wk->stg_no] ;
			wk->step_old = wk->step ;
			wk->step_next = wk->step = SS_STG ;
			task_kill( TASK_SEL_DRAW ) ;
			task_kill( TASK_PL_POS ) ;
			task_kill( TASK_VIEW ) ;
			pl_info[0].disp = 0 ;
			pl_info[1].disp = 0 ;
			camera_start() ;
			camera_each( camera_close_each, 0 ) ;
			wk->camera = camera_open() ;
			camera_now_set( wk->camera ) ;
			dot.x = 320 ;
			dot.y = 176 ;
			camera_scroll_set( wk->camera, &dot ) ;
			task_pause( TASK_STG ) ;
			task_kill( TASK_FILE_LOAD ) ;
			task_create( stg_load_task, TASK_FILE_LOAD ) ;
			if( mode_sel == MODE_TAG ) {
				show_stg = STG_NOW = STG_DANGER_ZONE2 ;
				wk->stg_no = stg_find( STG_DANGER_ZONE2 ) ;
			}
			else if( show_stg == STG_DANGER_ZONE2 ) show_stg = STG_NOW = STG_DANGER_ZONE ;
			stg_ask_first( 0, 0, show_stg ) ;
		}
		else {
			wk->step = SS_MAX ;
			vs_stg_sel = 0 ;
		}
	}
	if( st->state == SEL_OPEN && st->cnt <= 0 ) st->state = SEL_ON ;
}

static void team_none( SEL_WORK *wk ) ;
#pragma inline( team_none )

static void team_none( SEL_WORK *wk )
{
	/* the first side twice, and nothing left to do */
	if( wk->pl[0].order_on || wk->pl[0].order_on ) ;
	if( wk->pl[0].order_on ) ;
	if( wk->pl[1].order_on ) ;
}

/* the step's pictures */
static Sint32 chr_sel_disp( SEL_WORK *wk )
{
	nlLocate( 5, 5 ) ;
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	chr_sel_back( wk ) ;
	chr_sel_name( wk ) ;
	chr_sel_prof( wk ) ;
	chr_sel_face( wk ) ;
	chr_sel_costume( wk ) ;
	chr_sel_team( wk ) ;
	team_none( wk ) ;
	chr_sel_show( wk ) ;
	return chr_sel_time( wk ) ;
}

/* the time left, as in mode_sel_time */
static Sint32 chr_sel_time( SEL_WORK *wk )
{
	SEL_STEP *st ;
	NLSPR buf, *spr ;
	SEL_BAR bar ;
	Sint32 n, no ;
	Sint32 u, v ;
	Float t, a ;

	spr = &buf ;
	st = &wk->st[SS_CHR] ;
	nlSetCommonTextureOffset( 0 ) ;
	n = st->limit / 60 ;
	if( n > 30 ) n = 30 ;
	no = n < 0 ? 0 : n ;
	spr->tex = TEX_TIME ;
	spr->x = 320.0f ;
	spr->y = 82.0f ;
	spr->z = 0.1f ;
	spr->sx = 0.25f ;
	spr->sy = 0.125f ;
	spr->ang = 0 ;
	spr->alpha = 1.0f ;
	spr->trans = NLSPR_TRNSL ;
	spr->attr = NLSPR_TOP | NLSPR_BILINEAR ;
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	switch( st->state ) {
	case SEL_OPEN :
		t = 16 - st->cnt ;
		t *= 1.0f / 16.0f ;
		if( 0.0f < t ) {
			if( t > 1.0f ) t = 1.0f ;
			if( t < 0.0f ) a = 0.0f ;
			else a = t ;
			spr->u0 = spr->sx * ( no % 4 ) ;
			spr->v0 = spr->sy * ( no / 4 ) ;
			spr->u1 = spr->u0 + spr->sx ;
			spr->v1 = spr->v0 + spr->sy ;
			spr->sy *= a ;
			spr->y += 24.0f * ( 1.0f - a ) ;
			spr->sx *= 1.5f ;
			spr->sy *= 1.5f ;
			nlSprPut( spr ) ;
			bar.x = 272.0f ;
			bar.y = 84.0f ;
			bar.z = 0.3f ;
			bar.w = 96.0f ;
			bar.h = 48.0f ;
			bar.alpha = 0.5f ;
			bar.h *= a ;
			bar.y += ( 48.0f - bar.h ) * 0.5f ;
			sel_bar_put( &bar ) ;
		}
		break ;
	case SEL_ON :
		spr->u0 = spr->sx * ( no % 4 ) ;
		spr->v0 = spr->sy * ( no / 4 ) ;
		spr->u1 = spr->u0 + spr->sx ;
		spr->v1 = spr->v0 + spr->sy ;
		spr->sx *= 1.5f ;
		spr->sy *= 1.5f ;
		nlSprPut( spr ) ;
		bar.x = 272.0f ;
		bar.y = 84.0f ;
		bar.z = 0.3f ;
		bar.w = 96.0f ;
		bar.h = 48.0f ;
		bar.alpha = 0.5f ;
		sel_bar_put( &bar ) ;
		break ;
	case SEL_CLOSE :
		t = st->cnt ;
		t *= 1.0f / 16.0f ;
		if( t <= 0.0f ) break ;
		t = t > 1.0f ? 1.0f : t ;
		a = t < 0.0f ? 0.0f : t ;
		spr->u0 = spr->sx * ( no % 4 ) ;
		spr->v0 = spr->sy * ( no / 4 ) ;
		spr->u1 = spr->u0 + spr->sx ;
		spr->v1 = spr->v0 + spr->sy ;
		spr->sy *= a ;
		spr->y += 24.0f * ( 1.0f - a ) ;
		spr->sx *= 1.5f ;
		spr->sy *= 1.5f ;
		nlSprPut( spr ) ;
		bar.x = 272.0f ;
		bar.y = 84.0f ;
		bar.z = 0.3f ;
		bar.w = 96.0f ;
		bar.h = 48.0f ;
		bar.alpha = 0.5f ;
		bar.h *= a ;
		bar.y += ( 48.0f - bar.h ) * 0.5f ;
		sel_bar_put( &bar ) ;
		break ;
	}
}

/* the step's title and its band. The band is there already and stays for the stage's step; into the
   fight it goes out */
static void chr_sel_back( SEL_WORK *wk )
{
	SEL_STEP *st ;
	NLSPR buf, *spr ;
	SEL_BAR bar ;
	Sint32 n ;
	Float t, x ;

	spr = &buf ;
	st = &wk->st[SS_CHR] ;
	nlSetCommonTextureOffset( 0 ) ;
	spr->tex = TEX_TITLE_CHR ;
	spr->x = 320.0f ;
	spr->y = 16.0f ;
	spr->z = 0.15f ;
	spr->sx = 1.4f ;
	spr->sy = 1.4f ;
	spr->u0 = spr->v0 = 0.0f ;
	spr->u1 = spr->v1 = 1.0f ;
	spr->ang = 0 ;
	spr->alpha = 1.0f ;
	spr->trans = NLSPR_TRNSL ;
	spr->attr = NLSPR_TOP | NLSPR_BILINEAR ;
	switch( st->state ) {
	case SEL_OPEN :
		if( wk->step_old == -1 ) {		/* never true: step_old is unsigned */
			t = st->cnt * st->cnt ;
			t *= 1.0f * ( 1.0f / 16.0f ) ;
			t *= 1.0f * ( 1.0f / 16.0f ) ;
			spr->x += 320.0f * t ;
			nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
			nlSprPut( spr ) ;
			bar.x = st->cnt - 16 ;
			bar.x *= 40.0f ;
			bar.x = bar.x > 640.0f ? 640.0f : bar.x ;
			bar.x = bar.x < -32.0f ? -32.0f : bar.x ;
			bar.w = 960.0f ;
			bar.y = 8.0f ;
			bar.h = 64.0f ;
			bar.z = 0.3f ;
			bar.alpha = 0.5f ;
			sel_bar_put( &bar ) ;
		}
		else {
			t = st->cnt * st->cnt ;
			t *= 1.0f * ( 1.0f / 16.0f ) ;
			t *= 1.0f * ( 1.0f / 16.0f ) ;
			spr->x += 320.0f * t ;
			nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
			nlSprPut( spr ) ;
			bar.x = 0.0f ;
			bar.w = 640.0f ;
			bar.y = 8.0f ;
			bar.h = 64.0f ;
			bar.z = 0.3f ;
			bar.alpha = 0.5f ;
			sel_bar_put2( &bar ) ;
		}
		break ;
	case SEL_ON :
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
		nlSprPut( spr ) ;
		bar.x = 0.0f ;
		bar.w = 640.0f ;
		bar.y = 8.0f ;
		bar.h = 64.0f ;
		bar.z = 0.3f ;
		bar.alpha = 0.5f ;
		sel_bar_put2( &bar ) ;
		break ;
	case SEL_CLOSE :
		n = OPEN_TIME - st->cnt ;
		t = n * n ;
		t *= 1.0f * ( 1.0f / 16.0f ) ;
		t *= 1.0f * ( 1.0f / 16.0f ) ;
		spr->x -= 320.0f * t ;
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
		nlSprPut( spr ) ;
		if( wk->step_next == SS_MAX ) {
			t = ( st->cnt - 16 ) * ( 1.0f / 16.0f ) ;
			t = t > 0.05f ? 0.05f : t ;
			t = t < -1.5f ? -1.5f : t ;
			x = t * 640.0f ;
			bar.x = x - 64.0f ;
			bar.w = 704.0f ;
			bar.y = 8.0f ;
			bar.h = 64.0f ;
			bar.z = 0.3f ;
			bar.alpha = 0.5f ;
			sel_bar_put( &bar ) ;
		}
		else {
			bar.x = 0.0f ;
			bar.w = 640.0f ;
			bar.y = 8.0f ;
			bar.h = 64.0f ;
			bar.z = 0.3f ;
			bar.alpha = 0.5f ;
			sel_bar_put2( &bar ) ;
		}
		break ;
	}
}

/* the name of the fighter each side is on, and the sides' cursors */
static void chr_sel_name( SEL_WORK *wk )
{
	SEL_STEP *st ;
	SEL_PL *p ;
	NLSPR buf ;
	SEL_BAR bar ;
	Sint32 i, ang ;
	Float t, step, a ;

	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	st = &wk->st[SS_CHR] ;
	for( i = 0 ; i < PL_MAX ; i ++ ) {
		if( !wk->pl[i].on ) continue ;
		if( wk->pl[i].num >= wk->num ) continue ;
		p = &wk->pl[i] ;
		a = p->cur_time * ( 1.0f / 16.0f ) ;
		a = a > 1.0f ? 1.0f : a ;
		t = a < 0.0f ? 0.0f : a ;
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
		buf.tex = name_tex[p->chr] ;
		buf.x = i == 0 ? 288.0f - name_w[p->chr] : 352.0f ;
		buf.y = 276.0f ;
		buf.z = 0.2f ;
		buf.sx = name_w[p->chr] / name_tex_w[p->chr] ;
		buf.sy = 1.0f ;			/* the next line replaces it, a guess; forced */
		buf.sy = t ;
		buf.y += 16.5f * ( 1.0f - t ) ;
		buf.u0 = buf.v0 = 0.0f ;
		buf.u1 = buf.sx ;
		buf.v1 = 1.0f ;
		buf.ang = 0 ;
		buf.alpha = 1.0f ;
		buf.trans = NLSPR_TRNSL ;
		buf.attr = NLSPR_LEFT_TOP ;
		if( t > 0.0f ) nlSprPut( &buf ) ;
		if( t > 0.0f ) {
			bar.x = buf.x - 16.0f ;
			bar.y = 274.0f ;
			bar.z = 0.3f ;
			bar.w = name_w[p->chr] + 32.0f ;
			bar.h = 40.0f ;
			bar.y += ( 1.0f - t ) * bar.h * 0.5f ;
			bar.h *= t ;
			bar.alpha = 0.75f ;
			sel_bar_put( &bar ) ;
		}
	}
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	if( wk->st[SS_CHR].state != SEL_ON ) return ;
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	buf.z = 0.1f ;
	buf.sx = 1.0f ;
	buf.sy = 0.95f ;
	buf.u0 = buf.v0 = 0.0f ;
	buf.u1 = 1.0f ;
	buf.v1 = 0.95f ;
	ang = BLINK_ANG( st->time - OPEN_TIME ) ;
	t = fsca_cos( ang ) * 0.25f ;
	buf.alpha = t + 0.75f ;
	buf.ang = 0 ;
	buf.trans = NLSPR_TRNSL ;
	buf.attr = 0 ;
	step = 80.0f ;
	for( i = 0 ; i < PL_MAX ; i ++ ) {
		if( !wk->pl[i].on ) continue ;
		if( wk->pl[i].num >= wk->num ) continue ;
		p = &wk->pl[i] ;
		buf.tex = cur_tex[i] ;
		buf.x = 320.0f - SEL_HALF( wk ) * step * 0.5f ;
		if( SEL_HALF( wk ) > p->cur ) {
			buf.x += 80.0f * p->cur ;
			buf.y = 320.0f ;
		}
		else {
			buf.x += 80.0f * p->cur ;
			buf.x -= SEL_HALF( wk ) * 80.0f ;
			buf.y = 380.0f ;
			if( wk->chr_num & 1 ) buf.x += 40.0f ;
		}
		buf.x -- ;
		buf.y -- ;
		nlSprPut( &buf ) ;
	}
	nlSetCommonTextureOffset( 0 ) ;
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
}

/* the fighter's data, on the side of the player who isn't there */
static void chr_sel_prof( SEL_WORK *wk )
{
	SEL_STEP *st ;
	NLSPR buf ;
	SEL_BAR bar ;
	Sint32 i ;
	Sint16 *tbl ;
	Float open, alpha, x, y, c ;

	st = &wk->st[SS_CHR] ;
	if( wk->pl[0].on && wk->pl[1].on ) return ;
	if( backup->nation == NATION_JAPAN ) tbl = prof_tex_j ;
	else tbl = prof_tex_e ;
	switch( st->state ) {
	case SEL_OPEN :
		x = OPEN_TIME - st->cnt ;
		x *= 1.0f / 16.0f ;
		y = 16 - st->cnt ;
		y *= 1.0f / 16.0f ;
		if( x > 1.0f ) c = 1.0f ;
		else c = x ;
		open = c < 0.0f ? 0.0f : c ;
		c = y > 1.0f ? 1.0f : y ;
		alpha = c < 0.0f ? 0.0f : c ;
		break ;
	case SEL_ON :
		open = 1.0f ;
		alpha = 1.0f ;
		break ;
	case SEL_CLOSE :
		x = st->cnt ;
		x *= 1.0f / 16.0f ;
		y = st->cnt - 16 ;
		y *= 1.0f / 16.0f ;
		if( x > 1.0f ) c = 1.0f ;
		else c = x ;
		open = c < 0.0f ? 0.0f : c ;
		c = y > 1.0f ? 1.0f : y ;
		alpha = c < 0.0f ? 0.0f : c ;
		break ;
	}
	for( i = 0 ; i < PL_MAX ; i ++ ) {
		if( wk->pl[i ^ 1].on ) continue ;
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
		nlSetCommonTextureOffset( 0 ) ;
		if( backup->nation == NATION_JAPAN ) {
			buf.tex = tbl[wk->pl[i].chr] ;
			buf.y = 96.0f ;
			buf.z = 0.15f ;
			buf.sx = 1.0f ;
			buf.sy = 1.0f ;
			buf.u0 = buf.v0 = 0.0f ;
			buf.u1 = buf.v1 = 1.0f ;
			buf.ang = 0 ;
			buf.alpha = alpha ;
			buf.trans = NLSPR_TRNSL ;
			if( i == 0 ) {
				buf.x = 356.0f ;
				buf.attr = NLSPR_LEFT_TOP | NLSPR_BILINEAR ;
			}
			else {
				buf.x = 284.0f ;
				buf.attr = NLSPR_RIGHT_TOP | NLSPR_BILINEAR ;
			}
			nlSprPut( &buf ) ;
		}
		else {
			buf.tex = tbl[wk->pl[i].chr] ;
			buf.y = 96.0f ;
			buf.z = 0.15f ;
			buf.sx = 1.0f ;
			buf.sy = 114.0f / 256.0f ;
			buf.u0 = buf.v0 = 0.0f ;
			buf.u1 = 1.0f ;
			buf.v1 = 114.0f / 256.0f ;
			buf.ang = 0 ;
			buf.alpha = alpha ;
			buf.trans = NLSPR_TRNSL ;
			if( i == 0 ) {
				buf.x = 356.0f ;
				buf.attr = NLSPR_LEFT_TOP | NLSPR_BILINEAR ;
			}
			else {
				buf.x = 284.0f ;
				buf.attr = NLSPR_RIGHT_TOP | NLSPR_BILINEAR ;
			}
			nlSprPut( &buf ) ;
			buf.y += 114.0f ;
			buf.sy = 49.0f / 256.0f ;
			if( backup->nation == NATION_EXPORT ) {
				buf.v0 = 114.0f / 256.0f ;
				buf.v1 = 163.0f / 256.0f ;
			}
			else {
				buf.v0 = 206.0f / 256.0f ;
				buf.v1 = 255.0f / 256.0f ;
			}
			nlSprPut( &buf ) ;
			buf.y += 49.0f ;
			buf.sy = 43.0f / 256.0f ;
			buf.v0 = 163.0f / 256.0f ;
			buf.v1 = 206.0f / 256.0f ;
			nlSprPut( &buf ) ;
			buf.y = 96.0f ;
		}
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
		if( 0.0f < open ) {
			bar.x = i == 0 ? 340.0f : 12.0f ;
			bar.y = 84.0f ;
			bar.z = 0.3f ;
			bar.w = 288.0f ;
			bar.h = 230.0f ;
			bar.y += bar.h * ( 1.0f - open ) * 0.5f ;
			bar.h *= open ;
			bar.alpha = 0.5f ;
			sel_bar_put( &bar ) ;
		}
	}
}

/* the frames a picture is still on its way, 0 to OPEN_TIME */
#define MOVE_LIMIT( n )		{ n = n > OPEN_TIME ? OPEN_TIME : n ; n = n < 0 ? 0 : n ; }

/* the fighters' faces in two rows, which come in from the two sides one after the other */
static void chr_sel_face( SEL_WORK *wk )
{
	SEL_STEP *st ;
	NLSPR buf, *spr ;
	Sint32 i ;
	Sint32 half ;
	Sint32 n ;
	Float x, t, w ;

	spr = &buf ;
	st = &wk->st[SS_CHR] ;
	nlSetCommonTextureOffset( 0 ) ;
	spr->y = 320.0f ;
	spr->z = 0.14f ;
	spr->sx = 0.625f ;
	spr->sy = 0.9375f ;
	spr->u0 = spr->v0 = 0.0f ;
	spr->u1 = 0.625f ;
	spr->v1 = 0.9375f ;
	spr->ang = 0 ;
	spr->alpha = 1.0f ;
	spr->trans = NLSPR_OPAQUE ;
	spr->attr = 0 ;
	w = 80.0f ;
	switch( st->state ) {
	case SEL_OPEN :
		x = 320.0f - SEL_HALF( wk ) * w * 0.5f ;
		half = SEL_HALF( wk ) ;
		for( i = 0 ; i < half ; i ++ ) {
			n = st->cnt - ( half - i - 1 ) * 2 ;
			MOVE_LIMIT( n ) ;
			t = n * n ;
			t *= 1.0f * ( 1.0f / 16.0f ) ;
			t *= 1.0f * ( 1.0f / 16.0f ) ;
			t *= 640.0f ;
			spr->x = x ;
			spr->x += t + w * i ;
			spr->tex = face_tex[chr_list[i]] ;
			nlSprPut( spr ) ;
		}
		x = 320.0f - SEL_HALF( wk ) * w * 0.5f ;
		spr->y += 60.0f ;
		if( wk->chr_num & 1 ) x += 40.0f ;
		for( i = SEL_HALF( wk ) ; i < wk->chr_num ; i ++ ) {
			n = st->cnt - ( i - half ) * 2 ;
			MOVE_LIMIT( n ) ;
			t = n * n ;
			t *= 1.0f * ( 1.0f / 16.0f ) ;
			t *= 1.0f * ( 1.0f / 16.0f ) ;
			t *= -640.0f ;
			spr->x = x ;
			spr->x += t + w * ( i - half ) ;
			spr->tex = face_tex[chr_list[i]] ;
			nlSprPut( spr ) ;
		}
		break ;
	case SEL_ON :
		spr->x = 320.0f - SEL_HALF( wk ) * w * 0.5f ;
		for( i = 0 ; i < SEL_HALF( wk ) ; i ++ ) {
			spr->tex = face_tex[chr_list[i]] ;
			nlSprPut( spr ) ;
			spr->x += w ;
		}
		spr->x = 320.0f - SEL_HALF( wk ) * w * 0.5f ;
		spr->y += 60.0f ;
		if( wk->chr_num & 1 ) spr->x += 40.0f ;
		for( i = SEL_HALF( wk ) ; i < wk->chr_num ; i ++ ) {
			spr->tex = face_tex[chr_list[i]] ;
			nlSprPut( spr ) ;
			spr->x += w ;
		}
		break ;
	case SEL_CLOSE :
		x = 320.0f - SEL_HALF( wk ) * w * 0.5f ;
		half = SEL_HALF( wk ) ;
		for( i = 0 ; i < half ; i ++ ) {
			n = OPEN_TIME - st->cnt ;
			n -= i * 2 ;
			MOVE_LIMIT( n ) ;
			t = n * n ;
			t *= 1.0f * ( 1.0f / 16.0f ) ;
			t *= 1.0f * ( 1.0f / 16.0f ) ;
			t *= -640.0f ;
			spr->x = x ;
			spr->x += t + w * i ;
			spr->tex = face_tex[chr_list[i]] ;
			nlSprPut( spr ) ;
		}
		x = 320.0f - SEL_HALF( wk ) * w * 0.5f ;
		spr->y += 60.0f ;
		if( wk->chr_num & 1 ) x += 40.0f ;
		for( i = half ; i < wk->chr_num ; i ++ ) {
			n = OPEN_TIME - st->cnt ;
			n -= ( wk->chr_num - i - 1 ) * 2 ;
			MOVE_LIMIT( n ) ;
			t = n * n ;
			t *= 1.0f * ( 1.0f / 16.0f ) ;
			t *= 1.0f * ( 1.0f / 16.0f ) ;
			t *= 640.0f ;
			spr->x = x ;
			spr->x += t + w * ( i - half ) ;
			spr->tex = face_tex[chr_list[i]] ;
			nlSprPut( spr ) ;
		}
		break ;
	}
}

/* the numbers of the fighter's costumes, a column that opens up or down from the cursor's row */
static void chr_sel_costume( SEL_WORK *wk )
{
	SEL_STEP *st ;
	SEL_PL *p ;
	NLSPR buf, *spr ;
	SEL_BAR bar ;
	Sint32 i, j ;
	Sint32 num ;
	Float y, h, step ;
	Float wave ;

	spr = &buf ;
	st = &wk->st[SS_CHR] ;
	nlSetCommonTextureOffset( 0 ) ;
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	spr->z = 0.28f ;
	spr->sx = 1.0f ;
	spr->sy = 1.0f ;
	spr->u0 = spr->v0 = 0.0f ;
	spr->u1 = spr->v1 = 1.0f ;
	spr->ang = 0 ;
	spr->trans = NLSPR_TRNSL ;
	spr->attr = NLSPR_CENTER ;
	switch( st->state ) {
	case SEL_OPEN :
		break ;
	case SEL_ON :
		for( i = 0 ; i < PL_MAX ; i ++ ) {
			p = &wk->pl[i] ;
			if( !p->on ) continue ;
			if( p->num >= wk->num ) continue ;
			bar.x = i == 0 ? 40.0f : 600.0f ;
			bar.w = 64.0f ;
			bar.x -= bar.w * 0.5f ;
			bar.y = 320.0f ;
			bar.h = 120.0f ;
			bar.z = 0.3f ;
			bar.alpha = 0.5f ;
			sel_bar_put_thin( &bar ) ;
			nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
			p->costume_open += p->cur < SEL_HALF( wk ) ? 0.25f : -0.25f ;
			p->costume_open = p->costume_open > 1.0f ? 1.0f : p->costume_open ;
			p->costume_open = p->costume_open < -1.0f ? -1.0f : p->costume_open ;
			num = p->costume_num[p->cur] ;
			h = 88.0f ;
			h *= num * 0.25f ;
			if( num > 1 ) step = h / ( num - 1 ) ;
			step *= 0.0f - p->costume_open ;
			h *= p->costume_open ;
			y = h * 0.5f ;
			y += 380.0f ;
			spr->x = i == 0 ? 40.0f : 600.0f ;
			wave = fsca_cos( BLINK_ANG( st->time - OPEN_TIME ) ) * 0.125f ;
			for( j = 0 ; j < num ; j ++ ) {
				spr->y = y ;
				spr->tex = costume_tex[j] ;
				spr->alpha = j == p->cost[p->cur] ? wave + 0.875f : 0.5f ;
				nlSprPut( spr ) ;
				y += step ;
			}
		}
		break ;
	case SEL_CLOSE :
		break ;
	}
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
}

/* the fighters each side of a tag battle has chosen, and the arrows that say to put them in order */
static void chr_sel_team( SEL_WORK *wk )
{
	SEL_STEP *st ;
	SEL_PL *p ;
	NLSPR buf, *spr ;
	SEL_ARROW arrow ;
	Sint32 i, j ;
	Sint32 chr ;
	Sint32 ang ;
	Float wave ;

	spr = &buf ;
	st = &wk->st[SS_CHR] ;
	nlSetCommonTextureOffset( 0 ) ;
	if( !wk->pl[0].order_old && !wk->pl[1].order_old ) {
		if( wk->num <= 1 ) return ;
	}
	spr->u0 = spr->v0 = 0.0f ;
	spr->ang = 0 ;
	spr->attr = NLSPR_LEFT_TOP | NLSPR_BILINEAR ;
	switch( st->state ) {
	case SEL_OPEN :
		break ;
	case SEL_ON :
		for( i = 0 ; i < PL_MAX ; i ++ ) {
			p = &wk->pl[i] ;
			if( !p->on ) continue ;
			if( wk->num <= 1 && !p->order_old ) continue ;
			spr->y = 84.0f ;
			for( j = 0 ; j < p->num ; j ++ ) {
				if( p->order_on && wk->num > 1 ) {
					chr = sel_chr[i][p->order_cur ^ j] ;
					if( p->order_num >= wk->num ) chr = team_chr[i][j] ;
				}
				else if( wk->num > 1 ) chr = team_chr[i][j] ;
				else chr = sel_chr[i][j] ;
				nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
				spr->x = p->num_time[j] * 8 - 120 ;
				spr->x = spr->x > 16.0f ? 16.0f : spr->x ;
				spr->x = spr->x < -120.0f ? -120.0f : spr->x ;
				if( i == 1 ) {
					spr->x = 640.0f - spr->x ;
					spr->x -= 60.0f ;
				}
				spr->z = 0.2f ;
				spr->sx = 60.0f / 128.0f ;
				spr->sy = 90.0f / 128.0f ;
				spr->u1 = 0.625f ;
				spr->v1 = 0.9375f ;
				spr->trans = NLSPR_OPAQUE ;
				spr->tex = face_tex[chr] ;
				spr->alpha = 1.0f ;
				nlSprPut( spr ) ;
				if( wk->num <= 1 && p->order_num == 0 && j == p->order_cur ) {
					spr->z = 0.195f ;
					spr->tex = cur_tex[i] ;
					spr->sx = 0.75f ;
					spr->sy = 0.75f ;
					spr->u1 = spr->v1 = 1.0f ;
					spr->trans = NLSPR_TRNSL ;
					ang = DEG( 48 ) ;
					ang *= st->time - OPEN_TIME ;
					ang += DEG( 180 ) ;
					wave = fsca_cos( ang ) * 0.125f ;
					spr->alpha = wave + 0.875f ;
					nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
					nlSprPut( spr ) ;
					nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
					spr->z = 0.2f ;
				}
				if( p->order_on ) {
					spr->y += 77.0f ;
					if( p->order_num < wk->num && j < 1 ) {
						ang = DEG( 48 ) ;
						ang *= st->time - OPEN_TIME ;
						ang += DEG( 180 ) ;
						wave = fsca_cos( ang ) * 0.125f ;
						wave = wave + 0.875f ;
						arrow.y = spr->y - 16.0f ;
						arrow.x = spr->x ;
						arrow.x += 15.0f ;
						arrow.z = spr->z ;
						arrow.h = 16.0f ;
						arrow.w = 16.0f ;
						arrow.alpha = wave ;
						arrow.down = 0 ;
						sel_arrow_put( &arrow ) ;
						arrow.down = 1 ;
						arrow.x += 30.0f ;
						sel_arrow_put( &arrow ) ;
					}
				}
				else spr->y += 53.0f ;
			}
		}
		break ;
	case SEL_CLOSE :
		break ;
	}
}

/* a side's fighter is loaded */
static Sint32 chr_load_ok( Sint32 no ) ;
#pragma inline( chr_load_ok )
static Sint32 chr_load_ok( Sint32 no )
{
	SEL_CHR_LOAD *p ;

	if( no < 0 || no >= PL_MAX ) return 0 ;
	p = &sel_chr_load[no] ;
	return p->state >= CHR_LOAD_END ;
}

/* TASK_PL_POS goes on once both sides have a first fighter to show */
#pragma inline( chr_show_first )
static void chr_show_first( SEL_WORK *wk )
{
	SEL_PL *p ;

	p = &wk->pl[0] ;
	if( p->show_no >= 0 ) {
		if( wk->pl[1].show_no >= 0 ) {
			if( p->show_old < 0 || wk->pl[1].show_old < 0 ) task_restart( TASK_PL_POS ) ;
		}
	}
}

/* a side's fighter put in its place and its camera started, once it is loaded */
static void chr_sel_show( SEL_WORK *wk )
{
	SEL_PL *p ;
	Sint32 i ;
	Sint32 no, next ;
	Sint32 ok ;
	CAM_ARG arg ;

	light_chr_set() ;
	memset( &arg, 0, sizeof( arg ) ) ;
	arg.on = 1 ;
	arg.flag = CA_PL | CA_NO ;
	for( i = 0 ; i < PL_MAX ; i = i + 1 ) {
		p = &wk->pl[i] ;
		light_pl_put( i ) ;
		ok = chr_load_ok( i ) ;
		if( ok && !p->ready ) {
			no = i == 0 ? 0 : 1 ;
			next = i == 0 ? 2 : 3 ;
			p->show_old = p->show_no ;
			p->show_no = p->show_no == no ? next : no ;
			pl_info[i].chr = p->chr ;
			pl_info[i].costume = p->costume ;
			pl_info[i].slot = p->show_no ;
			pl_info[i].disp = p->on ;
			pl_info[i].x = i == 0 ? -1.0f : 1.0f ;
			pl_info[i].y = 1.0f ;
			pl_info[i].z = 0.0f ;
			pl_info[i].ang = i == 0 ? 0 : DEG( 180 ) ;
			if( p->num >= wk->num && p->on ) {
				pl_info[i].motion = pose_motion[pl_info[i].chr] ;
				arg.arg = pose_clip[p->chr] ;
			}
			else {
				pl_info[i].motion = SEL_MOT_STAND ;
				arg.arg = stand_clip[p->chr] ;
			}
			arg.no = i ;
			camera_set( p->camera, CK_CLIP, &arg ) ;
			camera_shake_set( p->camera, SHAKE_OFF ) ;
			pl_info[i].move_new = 1 ;
			p->ready = 1 ;
			pl_new |= i + 1 ;
		}
	}
	chr_show_first( wk ) ;
}

/* TASK_SEL_DRAW: the two fighters drawn, each in its half of the screen and by its own camera */
static void sel_draw_task( void )
{
	Sint32 i ;
	SEL_WORK *wk ;
	SEL_PL *p ;
	Sint32 ready[PL_MAX] ;

	wk = &sel_work ;
	ready[0] = ready[1] = 0 ;
	pl_show_init() ;
	while( 1 ) {
		for( i = 0 ; i < PL_MAX ; i ++ ) {
			p = &wk->pl[i] ;
			pl_info[i].disp = p->on && p->ready ;
			if( ready[i] != p->ready && p->ready ) {
				pl_show_set( i ) ;
				morph_file_set( i ) ;
			}
		}
		pl_show_start() ;
		nlSetGP_TileClip( 2 ) ;
		for( i = 0 ; i < PL_MAX ; i ++ ) {
			if( i == 0 ) {
				nlFlushTileClip( 7, 0 ) ;
				nlSetUserTileClip( 0, 0, 9, 9, 7 ) ;
			}
			else {
				nlFlushTileClip( 7, 2 ) ;
				nlSetUserTileClip( 10, 0, 19, 9, 7 ) ;
			}
			p = &wk->pl[i] ;
			if( p->ready ) {
				cam_view_set( wk->pl[i].camera ) ;
				pl_show( i ) ;
			}
			ready[i] = p->ready ;
		}
		nlFlushTileClip( 7, 2 ) ;
		nlSetUserTileClip( 0, 0, 19, 14, 7 ) ;
		nlSetGP_TileClip( 0 ) ;
		pl_show_end() ;
		cam_view_set( wk->camera ) ;
		task_sleep( 1 ) ;
	}
}

/****************************************************************/
/*			The stage											*/
/****************************************************************/
static void stg_sel_move( SEL_WORK *wk ) ;
static void stg_sel_put( SEL_WORK *wk ) ;
static void stg_sel_disp( SEL_WORK *wk ) ;
#pragma inline( stg_sel_move, stg_sel_put, stg_sel_disp )

static void stg_sel_move( SEL_WORK *wk )
{
	sel_step = SEL_STEP_STG ;
	sel_key_read() ;
	stg_sel_count( wk ) ;
	stg_sel_key( wk ) ;
	stg_sel_step( wk ) ;
}

/* the title, the stages' pictures and the chosen one's name */
static void stg_sel_put( SEL_WORK *wk )
{
	stg_sel_back( wk ) ;
	stg_sel_draw( wk ) ;
	stg_sel_name( wk ) ;
	return ;
}

static void stg_sel_disp( SEL_WORK *wk )
{
	nlLocate( 5, 5 ) ;
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	stg_sel_put( wk ) ;
	stg_sel_show( wk ) ;
	stg_sel_time( wk ) ;
}

/* SS_STG: the loser of a versus game chooses the stage */
Sint32 stg_sel_main( SEL_WORK *wk )
{
	stg_sel_move( wk ) ;
	stg_sel_disp( wk ) ;
}

/* the times that run while the stage is chosen */
static void stg_sel_count( SEL_WORK *wk )
{
	SEL_STEP *st ;
	SEL_PL *p ;

	st = &wk->st[SS_STG] ;
	if( wk->time < SEL_TIME_MAX ) wk->time += nl_vwait_count ;
	for( p = wk->pl ; p < wk->pl + PL_MAX ; p ++ ) pl_count( p ) ;
	if( st->time < STEP_TIME_MAX ) st->time += nl_vwait_count ;
	if( st->state == SEL_ON ) {
		if( st->limit > 0 ) st->limit -= nl_vwait_count ;
		if( wk->name_time < STEP_TIME_MAX ) wk->name_time += nl_vwait_count ;
	}
	if( st->state == SEL_CLOSE && wk->name_time > 0 ) wk->name_time -= nl_vwait_count ;
	if( st->end && st->wait > 0 ) st->wait -= nl_vwait_count ;
	if( wk->stg_on ) wk->stg_time += nl_vwait_count ;
	else wk->stg_time = 0 ;
	st->cnt = st->cnt > 0 ? st->cnt - nl_vwait_count : 0 ;
}

/* the keys of the side that chooses the stage. The pictures are in two rows of SEL_STG_HALF; B3
   takes the stage's other guise, if it has one */
static void stg_sel_key( SEL_WORK *wk )
{
	SEL_STEP *st ;
	SEL_PL *p ;
	Sint32 i ;
	Sint32 stg, old, slot ;
	Sint32 slot0, slot1 ;
	Sint32 half ;

	st = &wk->st[SS_STG] ;
	if( st->end ) return ;
	if( st->state == SEL_ON ) {
		for( i = 0 ; i < PL_MAX ; i ++ ) {
			if( i == main_pl ) continue ;
			p = &wk->pl[i] ;
			if( !p->on || !sel_key[i].rep ) continue ;
			old = wk->stg_no ;
			stg = sel_stg[wk->stg_no] ;
			half = SEL_STG_HALF ;
			if( sel_key[i].rep & SK_RIGHT ) {
				wk->stg_no ++ ;
				if( wk->stg_no == half ) wk->stg_no = 0 ;
				else if( wk->stg_no >= TBL_MAX( sel_stg ) ) wk->stg_no = SEL_STG_HALF ;
			}
			if( sel_key[i].rep & SK_LEFT ) {
				if( wk->stg_no == 0 ) wk->stg_no = SEL_STG_HALF ;
				else if( wk->stg_no == half ) wk->stg_no = TBL_MAX( sel_stg ) ;
				wk->stg_no -- ;
			}
			if( sel_key[i].rep & ( SK_UP | SK_DOWN ) ) {
				if( half <= wk->stg_no ) wk->stg_no -= half ;
				else wk->stg_no += half ;
			}
			if( old != wk->stg_no ) snd_se( SE_CURSOR ) ;
			if( wk->stg_no < 0 ) wk->stg_no = 0 ;
			if( wk->stg_no >= TBL_MAX( sel_stg ) ) wk->stg_no = TBL_MAX( sel_stg ) - 1 ;
			if( stg != sel_stg[wk->stg_no] ) {
				stg = sel_stg[wk->stg_no] ;
				slot0 = 0 ;
				slot1 = 1 ;
				slot = wk->stg_slot == slot0 ? slot1 : slot0 ;
				wk->stg_on = 0 ;
				stg_ask( 0, stg, slot ) ;
				wk->name_time = 0 ;
			}
			if( ( sel_key[i].trg & SK_BUTTON ) && p->wait == 0 ) {
				st->wait = 60 ;
				st->end = 1 ;
				wk->pl[i ^ 1].wait = p->wait = 90 ;
				snd_se( SE_DECIDE ) ;
				stg = sel_stg[wk->stg_no] ;
				if( sel_key[i].trg & SK_B3 ) wk->stg_sel = stg_another[stg][2] ;
			}
		}
	}
}

/* the step opened, closed when its time is up or the stage is taken, and the screen left */
static void stg_sel_step( SEL_WORK *wk )
{
	SEL_STEP *st ;
	SEL_PL *p ;
	Sint32 i ;

	st = &wk->st[SS_STG] ;
	if( st->end ) {
		for( i = 0 ; i < PL_MAX ; i ++ ) {
			p = &wk->pl[i] ;
			if( !p->on ) continue ;
			if( sel_key[i].trg & SK_BUTTON ) st->wait = 0 ;
		}
	}
	if( !st->end && st->limit <= 0 ) {
		st->wait = 60 ;
		st->end = 1 ;
		snd_se( SE_DECIDE ) ;
	}
	if( st->wait <= 0 && st->end && st->state == SEL_ON ) {
		st->state = SEL_CLOSE ;
		st->cnt = OPEN_TIME ;
		wk->name_time = OPEN_TIME ;
	}
	if( st->state == SEL_CLOSE && st->cnt <= 0 ) wk->step = SS_MAX ;
	if( st->state == SEL_OPEN && st->cnt <= 0 ) st->state = SEL_ON ;
}

/* the time left, as in mode_sel_time */
static void stg_sel_time( SEL_WORK *wk )
{
	SEL_STEP *st ;
	NLSPR buf, *spr ;
	SEL_BAR bar ;
	Sint32 n, no ;
	Sint32 u, v ;
	Float t, a ;

	spr = &buf ;
	st = &wk->st[SS_STG] ;
	nlSetCommonTextureOffset( 0 ) ;
	n = st->limit / 60 ;
	if( n > 30 ) n = 30 ;
	no = n < 0 ? 0 : n ;
	spr->tex = TEX_TIME ;
	spr->x = 320.0f ;
	spr->y = 82.0f ;
	spr->z = 0.1f ;
	spr->sx = 0.25f ;
	spr->sy = 0.125f ;
	spr->ang = 0 ;
	spr->alpha = 1.0f ;
	spr->trans = NLSPR_TRNSL ;
	spr->attr = NLSPR_TOP | NLSPR_BILINEAR ;
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	switch( st->state ) {
	case SEL_OPEN :
		t = 16 - st->cnt ;
		t *= 1.0f / 16.0f ;
		if( 0.0f < t ) {
			if( t > 1.0f ) t = 1.0f ;
			if( t < 0.0f ) a = 0.0f ;
			else a = t ;
			spr->u0 = spr->sx * ( no % 4 ) ;
			spr->v0 = spr->sy * ( no / 4 ) ;
			spr->u1 = spr->u0 + spr->sx ;
			spr->v1 = spr->v0 + spr->sy ;
			spr->sy *= a ;
			spr->y += 24.0f * ( 1.0f - a ) ;
			spr->sx *= 1.5f ;
			spr->sy *= 1.5f ;
			nlSprPut( spr ) ;
			bar.x = 272.0f ;
			bar.y = 84.0f ;
			bar.z = 0.3f ;
			bar.w = 96.0f ;
			bar.h = 48.0f ;
			bar.alpha = 0.5f ;
			bar.h *= a ;
			bar.y += ( 48.0f - bar.h ) * 0.5f ;
			sel_bar_put( &bar ) ;
		}
		break ;
	case SEL_ON :
		spr->u0 = spr->sx * ( no % 4 ) ;
		spr->v0 = spr->sy * ( no / 4 ) ;
		spr->u1 = spr->u0 + spr->sx ;
		spr->v1 = spr->v0 + spr->sy ;
		spr->sx *= 1.5f ;
		spr->sy *= 1.5f ;
		nlSprPut( spr ) ;
		bar.x = 272.0f ;
		bar.y = 84.0f ;
		bar.z = 0.3f ;
		bar.w = 96.0f ;
		bar.h = 48.0f ;
		bar.alpha = 0.5f ;
		sel_bar_put( &bar ) ;
		break ;
	case SEL_CLOSE :
		t = st->cnt ;
		t *= 1.0f / 16.0f ;
		if( t <= 0.0f ) break ;
		t = t > 1.0f ? 1.0f : t ;
		a = t < 0.0f ? 0.0f : t ;
		spr->u0 = spr->sx * ( no % 4 ) ;
		spr->v0 = spr->sy * ( no / 4 ) ;
		spr->u1 = spr->u0 + spr->sx ;
		spr->v1 = spr->v0 + spr->sy ;
		spr->sy *= a ;
		spr->y += 24.0f * ( 1.0f - a ) ;
		spr->sx *= 1.5f ;
		spr->sy *= 1.5f ;
		nlSprPut( spr ) ;
		bar.x = 272.0f ;
		bar.y = 84.0f ;
		bar.z = 0.3f ;
		bar.w = 96.0f ;
		bar.h = 48.0f ;
		bar.alpha = 0.5f ;
		bar.h *= a ;
		bar.y += ( 48.0f - bar.h ) * 0.5f ;
		sel_bar_put( &bar ) ;
		break ;
	}
}

/* the step's title and its band */
static void stg_sel_back( SEL_WORK *wk )
{
	SEL_STEP *st ;
	NLSPR buf, *spr ;
	SEL_BAR bar ;
	Sint32 n ;
	Float t, x ;

	spr = &buf ;
	st = &wk->st[SS_STG] ;
	nlSetCommonTextureOffset( 0 ) ;
	spr->tex = TEX_TITLE_STG ;
	spr->x = 320.0f ;
	spr->y = 16.0f ;
	spr->z = 0.15f ;
	spr->sx = 1.4f ;
	spr->sy = 1.4f ;
	spr->u0 = spr->v0 = 0.0f ;
	spr->u1 = spr->v1 = 1.0f ;
	spr->ang = 0 ;
	spr->alpha = 1.0f ;
	spr->trans = NLSPR_TRNSL ;
	spr->attr = NLSPR_TOP | NLSPR_BILINEAR ;
	switch( st->state ) {
	case SEL_OPEN :
		t = st->cnt * st->cnt ;
		t *= 1.0f * ( 1.0f / 16.0f ) ;
		t *= 1.0f * ( 1.0f / 16.0f ) ;
		spr->x += 320.0f * t ;
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
		nlSprPut( spr ) ;
		bar.x = 0.0f ;
		bar.w = 640.0f ;
		bar.y = 8.0f ;
		bar.h = 64.0f ;
		bar.z = 0.3f ;
		bar.alpha = 0.5f ;
		sel_bar_put2( &bar ) ;
		break ;
	case SEL_ON :
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
		nlSprPut( spr ) ;
		bar.x = 0.0f ;
		bar.w = 640.0f ;
		bar.y = 8.0f ;
		bar.h = 64.0f ;
		bar.z = 0.3f ;
		bar.alpha = 0.5f ;
		sel_bar_put2( &bar ) ;
		break ;
	case SEL_CLOSE :
		n = OPEN_TIME - st->cnt ;
		t = n * n ;
		t *= 1.0f * ( 1.0f / 16.0f ) ;
		t *= 1.0f * ( 1.0f / 16.0f ) ;
		spr->x -= 320.0f * t ;
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
		nlSprPut( spr ) ;
		t = ( st->cnt - 16 ) * ( 1.0f / 16.0f ) ;
		if( t > 0.05f ) t = 0.05f ;
		if( t < -1.5f ) t = -1.5f ;
		x = 640.0f * t ;
		bar.x = x - 64.0f ;
		bar.w = 704.0f ;
		bar.y = 8.0f ;
		bar.h = 64.0f ;
		bar.z = 0.3f ;
		bar.alpha = 0.5f ;
		sel_bar_put( &bar ) ;
		break ;
	}
}

/* the next picture's place: the second row begins at the picture `half' */
#define STG_NEXT( x, y, i, half, left )	{ \
	x += 96.0f ; \
	if( ( i ) + 1 == ( half ) ) { \
		x = ( left ) ; \
		y += 72.0f ; \
	} \
}

/* the stages' pictures in two rows, the one the cursor is on bright and in a frame */
static void stg_sel_draw( SEL_WORK *wk )
{
	SEL_STEP *st ;
	NLSPR buf, *spr ;
	Sint32 i ;
	Sint32 half ;
	Sint32 n ;
	Sint32 cnt ;
	Sint32 stg ;
	Float x, y, t, a ;
	Float left ;

	spr = &buf ;
	st = &wk->st[SS_STG] ;
	nlSetCommonTextureOffset( 0 ) ;
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	half = SEL_STG_HALF ;
	spr->z = 0.14f ;
	spr->sx = 0.75f ;
	spr->sy = 0.5625f ;
	spr->u0 = spr->v0 = 0.0f ;
	spr->u1 = 1.0f ;
	spr->v1 = 0.75f ;
	spr->ang = 0 ;
	spr->alpha = 1.0f ;
	spr->trans = NLSPR_OPAQUE ;
	spr->attr = NLSPR_BILINEAR | NLSPR_FADE ;
	x = left = 80.0f ;
	y = 288.0f ;
	switch( st->state ) {
	case SEL_OPEN :
		nlObjPutSetFadeColor( 1.0f, 1.0f, 1.0f ) ;
		for( i = 0 ; i < TBL_MAX( sel_stg ) ; i ++ ) {
			if( i >= half ) {
				n = st->cnt - ( i - half ) * 2 ;
				MOVE_LIMIT( n ) ;
				t = n * n ;
				t *= 1.0f * ( 1.0f / 16.0f ) ;
				t *= 1.0f * ( 1.0f / 16.0f ) ;
				t *= -640.0f ;
			}
			else {
				n = st->cnt - ( half - i - 1 ) * 2 ;
				MOVE_LIMIT( n ) ;
				t = n * n ;
				t *= 1.0f * ( 1.0f / 16.0f ) ;
				t *= 1.0f * ( 1.0f / 16.0f ) ;
				t *= 640.0f ;
			}
			t += x ;
			spr->x = t ;
			spr->y = y ;
			spr->tex = stg_tex_no[sel_stg[i]] ;
			nlSprPut( spr ) ;
			STG_NEXT( x, y, i, half, left ) ;
		}
		break ;
	case SEL_ON :
		for( i = 0 ; i < TBL_MAX( sel_stg ) ; i ++ ) {
			if( i == wk->stg_no ) {
				a = fsca_cos( BLINK_ANG( st->time - OPEN_TIME ) ) * 0.125f ;
				a += 0.875f ;
				nlObjPutSetFadeColor( a, a, a ) ;
			}
			else nlObjPutSetFadeColor( 0.5f, 0.5f, 0.5f ) ;
			spr->x = x ;
			spr->y = y ;
			stg = sel_stg[i] ;
			spr->tex = stg_tex_no[stg] ;
			nlSprPut( spr ) ;
			if( i == wk->stg_no ) {
				nlObjPutSetFadeColor( 1.0f, 1.0f, 1.0f ) ;
				nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
				spr->tex = main_pl ? TEX_CUR_1P : TEX_CUR_2P ;
				spr->x = x - 1.0f ;
				spr->y = y - 1.0f ;
				spr->sx = 0.8f * 1.2f ;
				spr->sy = 1.2f ;
				spr->u0 = spr->v0 = 0.0f ;
				spr->u1 = 0.8f ;
				spr->v1 = 1.0f ;
				spr->z = 0.13f ;
				spr->trans = NLSPR_TRNSL ;
				nlSprPut( spr ) ;
				spr->z = 0.14f ;
				spr->sx = 0.75f ;
				spr->sy = 0.5625f ;
				spr->u0 = spr->v0 = 0.0f ;
				spr->u1 = 1.0f ;
				spr->v1 = 0.75f ;
				spr->trans = NLSPR_OPAQUE ;
				nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
			}
			STG_NEXT( x, y, i, half, left ) ;
		}
		nlObjPutSetFadeColor( 1.0f, 1.0f, 1.0f ) ;
		break ;
	case SEL_CLOSE :
		nlObjPutSetFadeColor( 1.0f, 1.0f, 1.0f ) ;
		for( i = 0 ; i < TBL_MAX( sel_stg ) ; i ++ ) {
			if( i >= half ) {
				cnt = OPEN_TIME - st->cnt ;
				n = cnt - ( half - i ) * 2 ;
				MOVE_LIMIT( n ) ;
				t = n * n ;
				t *= 1.0f * ( 1.0f / 16.0f ) ;
				t *= 1.0f * ( 1.0f / 16.0f ) ;
				t *= 640.0f ;
			}
			else {
				cnt = OPEN_TIME - st->cnt ;
				n = cnt - ( i - half ) * 2 ;
				MOVE_LIMIT( n ) ;
				t = n * n ;
				t *= 1.0f * ( 1.0f / 16.0f ) ;
				t *= 1.0f * ( 1.0f / 16.0f ) ;
				t *= -640.0f ;
			}
			t += x ;
			spr->x = t ;
			spr->y = y ;
			spr->tex = stg_tex_no[sel_stg[i]] ;
			nlSprPut( spr ) ;
			STG_NEXT( x, y, i, half, left ) ;
		}
		break ;
	}
}

/* the name of the stage the cursor is on */
static void stg_sel_name( SEL_WORK *wk )
{
	SEL_STEP *st ;
	NLSPR buf, *spr ;
	SEL_BAR bar ;
	Sint32 n ;
	Sint32 stg ;
	Float t ;

	spr = &buf ;
	st = &wk->st[SS_STG] ;
	nlSetCommonTextureOffset( 0 ) ;
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	stg = sel_stg[wk->stg_no] ;
	spr->tex = stg_name_tex[stg] ;
	spr->x = 460.0f ;
	spr->y = 256.0f ;
	spr->z = 0.14f ;
	spr->sx = 1.0f ;
	spr->u0 = spr->v0 = 0.0f ;
	spr->u1 = spr->v1 = 1.0f ;
	spr->ang = 0 ;
	spr->alpha = 1.0f ;
	spr->trans = NLSPR_TRNSL ;
	spr->attr = NLSPR_CENTER | NLSPR_BILINEAR ;
	switch( st->state ) {
	case SEL_OPEN :
		break ;
	case SEL_ON :
	case SEL_CLOSE :
		n = wk->name_time ;
		if( n > 8 ) n = 8 ;
		if( n < 0 ) n = 0 ;
		t = n * ( 1.0f / 8.0f ) ;
		if( t > 0.0f ) {
			spr->sy = t ;
			nlSprPut( spr ) ;
			bar.x = 320.0f ;
			bar.w = 280.0f ;
			bar.y = 16.0f * ( 1.0f - t ) + 240.0f ;
			bar.h = t * 32.0f ;
			bar.z = 0.3f ;
			bar.alpha = 0.75f ;
			sel_bar_put( &bar ) ;
		}
		break ;
	}
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
}

/* the stage asked for is loaded */
static Sint32 stg_load_ok( Sint32 no ) ;
#pragma inline( stg_load_ok )
static Sint32 stg_load_ok( Sint32 no )
{
	SEL_STG_LOAD *p ;

	if( no < 0 || no >= STG_LOAD_MAX ) return 0 ;
	p = &sel_stg_load[no] ;
	return p->state >= STG_LOAD_END ;
}

/* the stage behind the pictures, once it is loaded, and the camera that goes round it; Danger Zone
   begins again after 385 frames */
static void stg_sel_show( SEL_WORK *wk )
{
	CAM_ARG arg ;
	Sint32 stg ;
	Sint32 slot0, slot1 ;

	if( stg_load_ok( 0 ) && !wk->stg_on ) {
		stg = sel_stg[wk->stg_no] ;
		slot0 = 0 ;
		slot1 = 1 ;
		wk->stg_slot_old = wk->stg_slot ;
		wk->stg_slot = wk->stg_slot == slot0 ? slot1 : slot0 ;
		wk->stg_on = 1 ;
		stg_bank = wk->stg_slot ;
		show_stg = STG_NOW = stg ;
		stg_reload = 1 ;
		memset( &arg, 0, sizeof( arg ) ) ;
		arg.on = 1 ;
		arg.arg = stg_clip[stg] ;
		arg.flag = CA_NO ;
		camera_set( wk->camera, CK_CLIP, &arg ) ;
		camera_shake_set( wk->camera, SHAKE_OFF ) ;
	}
	if( wk->stg_time == 386 ) {
		if( show_stg == STG_DANGER_ZONE ) {
			stg_reload = 1 ;
			wk->stg_time = 1 ;
			stg = show_stg ;
			memset( &arg, 0, sizeof( arg ) ) ;
			arg.on = 1 ;
			arg.arg = stg_clip[stg] ;
			arg.flag = CA_NO ;
			camera_set( wk->camera, CK_CLIP, &arg ) ;
			camera_shake_set( wk->camera, SHAKE_OFF ) ;
		}
	}
	if( wk->stg_slot >= 0 && wk->stg_slot_old < 0 ) task_restart( TASK_STG ) ;
}

/****************************************************************/
/*			The players' choices								*/
/****************************************************************/
/* a side that comes in is given a fighter (its bit is returned); and the side whose choice of mode it
   is: main_pl, or the other when it was in before the screen began */
static Sint32 sel_join( SEL_WORK *wk )
{
	SEL_PL *p ;
	SEL_STEP *st ;
	Sint32 i, join ;
	Sint32 chr, costume ;

	join = 0 ;
	for( i = 0 ; i < PL_MAX ; i ++ ) {
		p = &wk->pl[i] ;
		if( pl_info[i].entry != p->on && !p->on ) {
			wk->both = 1 ;
			mode_pl[i] = mode_sel == MODE_TAG ? MODE_TAG : mode_get( mode_list[0] ) ;
			p->on = 1 ;
			join = join | ( i + 1 ) ;
			pl_info[i].disp = p->on ;
			pl_info[i].x = i == 0 ? -1.0f : 1.0f ;
			pl_info[i].y = 1.0f ;
			pl_info[i].z = 0.0f ;
			p->costume_num = costume_secret[i] ? costume_num_b : costume_num_a ;
			p->num = p->posed = 0 ;
			p->done_time = 0 ;
			st = &wk->st[SS_MODE] ;
			st->end = 0 ;
			st = &wk->st[SS_CHR] ;
			st->end = 0 ;
			if( wk->cost_ck ) costume_step( wk, 1, i ) ;
			chr = chr_list[p->cur] ;
			costume = chr_costume[p->cur][p->cost[p->cur]] ;
			p->chr = chr ;
			p->costume = costume ;
			if( wk->step == SS_CHR ) {
				Sint32 no, next ;

				no = i == 0 ? 0 : 1 ;
				next = i == 0 ? 2 : 3 ;
				if( p->show_no != no ) next = no ;
				p->ready = 0 ;
				pl_info[i].disp = 0 ;
				sel_chr_show( i, next, chr, costume ) ;
			}
		}
	}
	if( wk->pl[0].on != wk->pl[1].on ) wk->side = main_pl ;
	else if( wk->both ) wk->side = main_pl ;
	else wk->side = main_pl == 0 ? 1 : 0 ;
	return join ;
}

/* a side's costume moved on, or back, to one costume_new_ck lets it have */
static void costume_step( SEL_WORK *wk, Sint32 next, Sint32 pl )
{
	SEL_PL *p ;
	Sint32 i, num ;

	p = &wk->pl[pl] ;
	num = p->costume_num[p->cur] ;
	for( i = 0 ; i < num ; i ++ ) {
		if( costume_new_ck( wk, pl ) ) break ;
		else {
			if( next ) p->cost[p->cur] ++ ;
			else p->cost[p->cur] -- ;
			if( num <= p->cost[p->cur] ) p->cost[p->cur] %= num ;
			if( p->cost[p->cur] < 0 ) p->cost[p->cur] += num ;
		}
	}
}

/* its cursor moved along the row until there is a costume it can have */
static void chr_step( SEL_WORK *wk, Sint32 next, Sint32 pl )
{
	SEL_PL *p ;
	Sint32 i ;

	for( i = 0 ; i < SEL_HALF( wk ) ; i ++ ) {
		p = &wk->pl[pl] ;
		if( next ) {
			p->cur ++ ;
			if( p->cur % SEL_HALF( wk ) == 0 ) p->cur -= SEL_HALF( wk ) ;
		}
		else {
			if( p->cur % SEL_HALF( wk ) == 0 ) p->cur += SEL_HALF( wk ) ;
			p->cur -- ;
		}
		if( p->cur < 0 ) p->cur = wk->chr_num - 1 ;
		if( wk->chr_num <= p->cur ) p->cur = 0 ;
		p->chr = chr_list[p->cur] ;
		if( costume_new_ck( wk, pl ) ) break ;
		else {
			costume_step( wk, 1, pl ) ;
			if( costume_new_ck( wk, pl ) ) break ;
		}
	}
}

/* the game's number of a mode of the screen */
static Sint16 mode_get( Sint16 no )
{
	Sint16 mode ;

	switch( no ) {
	case SEL_STORY :
		mode = MODE_STORY ;
		break ;
	case SEL_TIME :
		mode = MODE_TIME ;
		break ;
	case SEL_SURV :
		mode = MODE_SURVIVAL ;
		break ;
	case SEL_TAG :
		mode = MODE_TAG ;
		break ;
	default :
		mode = MODE_STORY ;
	}
	return mode ;
}

/* costumes are stepped past the ones costume_new_ck refuses */
static void cost_ck_set( SEL_WORK *wk ) ;
#pragma inline( cost_ck_set )

static void cost_ck_set( SEL_WORK *wk )
{
	wk->cost_ck = 1 ;
}

void mode_sel_end( SEL_WORK *wk )
{
	SEL_PL *p ;
	Sint32 i ;

	switch( wk->mode ) {
	case SEL_STORY :
		mode_sel = MODE_STORY ;
		break ;
	case SEL_TIME :
		mode_sel = MODE_TIME ;
		break ;
	case SEL_SURV :
		mode_sel = MODE_SURVIVAL ;
		break ;
	case SEL_TAG :
		mode_sel = MODE_TAG ;
		break ;
	default :
		mode_sel = MODE_STORY ;
	}
	cost_ck_set( wk ) ;
	num_set( wk ) ;
	chr_limit_set( wk ) ;
	if( wk->pl[0].on != wk->pl[1].on ) mode_pl[main_pl] = mode_sel ;
	else if( wk->both ) mode_pl[main_pl] = mode_sel ;
	else mode_pl[main_pl ^ 1] = mode_sel ;
	if( wk->pl[main_pl].mode == mode_sel ) {
		if( wk->pl[main_pl].mode == MODE_TAG ) {
			for( i = 0 ; i < PL_MAX ; i ++ ) {
				p = &wk->pl[i] ;
				p->order_on = wk->num <= p->num && p->on ;
			}
		}
	}
	else {
		if( wk->pl[main_pl].mode == MODE_TAG ) {
			for( i = 0 ; i < PL_MAX ; i ++ ) {
				p = &wk->pl[i] ;
				p->order_on = wk->num < p->num && p->on ;
			}
		}
	}
	for( i = 0 ; i < PL_MAX ; i ++ ) {
		p = &wk->pl[i] ;
		p->order_old = p->order_on ;
	}
}

/* a fighter that can be chosen */
static Sint32 chr_ok( Sint16 chr )
{
	Sint32 i ;
	Sint32 ng ;

	ng = 0 ;
	for( i = 0 ; i < TBL_MAX( chr_ng ) ; i ++ ) {
		if( chr_ng[i] == chr ) {
			ng = 1 ;
			break ;
		}
	}
	return !ng ;
}

/* the fighter under a side's cursor chosen; after its last one the camera shows it posing */
static void chr_sel_set( SEL_WORK *wk, Uint8 pl )
{
	SEL_PL *p ;
	CAM_ARG arg ;

	memset( &arg, 0, sizeof( arg ) ) ;
	arg.on = 1 ;
	arg.flag = CA_PL | CA_NO ;
	p = &wk->pl[pl] ;
	team_chr[pl][p->num] = p->chr ;
	team_costume[pl][p->num] = p->costume ;
	sel_chr[pl][p->num] = p->chr ;
	sel_costume[pl][p->num] = p->costume ;
	p->num ++ ;
	if( p->num >= wk->num && p->ready ) {
		pl_info[pl].x = pl == 0 ? -1.0f : 1.0f ;
		pl_info[pl].y = 1.0f ;
		pl_info[pl].z = 0.0f ;
		pl_info[pl].ang = pl == 0 ? 0 : DEG( 180 ) ;
		pl_info[pl].motion = pose_motion[pl_info[pl].chr] ;
		pl_info[pl].move_new = 1 ;
		arg.arg = pose_clip[pl_info[pl].chr] ;
		arg.no = pl ;
		camera_set( p->camera, CK_CLIP, &arg ) ;
		camera_shake_set( p->camera, SHAKE_OFF ) ;
	}
}

/* the fighter under a side's order cursor put next in the team; the last one follows by itself */
static void team_order_set( SEL_WORK *wk, Uint8 pl )
{
	SEL_PL *p ;
	Sint32 i ;

	p = &wk->pl[pl] ;
	if( !p->order_on ) return ;
	if( wk->num > p->order_num ) {
		team_chr[pl][p->order_num] = p->team[p->order_cur][0] ;
		team_costume[pl][p->order_num] = p->team[p->order_cur][1] ;
		p->order[p->order_cur] = p->order_num ;
		p->order_num ++ ;
		for( i = 0 ; i < wk->num ; i ++ ) ;
		if( p->order_num != wk->num ) {
			for( i = 0 ; i < wk->num ; i ++ ) {
				if( p->order[p->order_cur] == ORDER_NONE ) break ;
				p->order_cur ++ ;
				if( wk->num <= p->order_cur ) p->order_cur = 0 ;
			}
			if( p->order_num == wk->num - 1 ) team_order_set( wk, pl ) ;
		}
	}
}

/* whether the fighter and costume under a side's cursor can be chosen: a costume it has, not in
   its team already, nor the other side's */
Sint32 costume_new_ck( SEL_WORK *wk, Uint8 pl )
{
	SEL_PL *p ;
	Sint32 i ;
	Sint32 n ;
	Uint8 chr[PL_MAX], costume[PL_MAX] ;

	for( i = 0 ; i < PL_MAX ; i ++ ) {
		p = &wk->pl[i] ;
		costume[i] = chr_costume[p->cur][p->cost[p->cur]] ;
		chr[i] = chr_list[p->cur] ;
	}
	for( i = 0 ; i < PL_MAX ; i ++ ) {
		if( i != pl ) continue ;
		p = &wk->pl[i] ;
		n = p->costume_num[p->cur] ;
		if( n <= p->cost[p->cur] ) return 0 ;
		if( p->cost[p->cur] < 0 ) return 0 ;
	}
	for( i = 0 ; i < wk->pl[pl].num ; i ++ ) {
		if( team_chr[pl][i] == chr[pl] ) return 0 ;
	}
	if( chr[0] == chr[1] && costume[0] == costume[1] && wk->pl[pl ^ 1].on ) return 0 ;
	for( i = 0 ; i < wk->pl[pl ^ 1].num ; i ++ ) {
		if( team_chr[pl ^ 1][i] == chr[pl] && team_costume[pl ^ 1][i] == costume[pl] && wk->pl[pl ^ 1].on ) return 0 ;
	}
	return 1 ;
}

Sint16 mode_now( SEL_WORK *wk )
{
	return mode_list[wk->mode_no % wk->mode_num] ;
}

/* a costume's place among those of the fighter under a side's cursor, -1 if it isn't there */
Sint32 costume_find( Sint16 costume, Uint8 pl, SEL_WORK *wk )
{
	Sint32 i ;

	for( i = 0 ; i < chr_costume_num[wk->pl[pl].cur] ; i ++ ) {
		if( costume == chr_costume[wk->pl[pl].cur][i] ) break ;
	}
	if( i >= chr_costume_num[wk->pl[pl].cur] ) return -1 ;
	return i ;
}

/* a dark band with a line above and below it, fading over 32 dots at each end */
static void sel_bar_put( SEL_BAR *bar )
{
	NLSPR *spr ;
	Sint32 i ;

	spr = &sel_spr ;
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	spr->x = bar->x ;
	spr->sx = 0.25f ;
	for( i = 0 ; i < 16 ; i ++ ) {
		spr->alpha = i * ( 1.0f / 16.0f ) ;
		spr->tex = TEX_BAR_EDGE ;
		spr->y = bar->y ;
		spr->z = bar->z - 0.00001f ;
		spr->sy = 0.25f ;
		nlSprPut( spr ) ;
		spr->y += bar->h ;
		spr->y -= 2.0f ;
		nlSprPut( spr ) ;
		spr->tex = TEX_BAR ;
		spr->y = bar->y + 2.0f ;
		spr->z = bar->z ;
		spr->sy = ( bar->h - 4.0f ) * 0.125f ;
		spr->alpha *= bar->alpha ;
		nlSprPut( spr ) ;
		spr->x += 2.0f ;
	}
	spr->tex = TEX_BAR_EDGE ;
	spr->y = bar->y ;
	spr->z = bar->z - 0.00001f ;
	spr->sx = ( bar->w - 64.0f ) * 0.125f ;
	spr->sy = 0.25f ;
	spr->alpha = 1.0f ;
	nlSprPut( spr ) ;
	spr->y += bar->h ;
	spr->y -= 2.0f ;
	nlSprPut( spr ) ;
	spr->tex = TEX_BAR ;
	spr->y = bar->y + 2.0f ;
	spr->z = bar->z ;
	spr->sy = ( bar->h - 4.0f ) * 0.125f ;
	spr->alpha = bar->alpha ;
	nlSprPut( spr ) ;
	spr->x = bar->w + bar->x - 32.0f ;
	spr->sx = 0.25f ;
	for( i = 15 ; i >= 0 ; i -- ) {
		spr->alpha = i * ( 1.0f / 16.0f ) ;
		spr->tex = TEX_BAR_EDGE ;
		spr->y = bar->y ;
		spr->z = bar->z - 0.00001f ;
		spr->sy = 0.25f ;
		nlSprPut( spr ) ;
		spr->y += bar->h ;
		spr->y -= 2.0f ;
		nlSprPut( spr ) ;
		spr->tex = TEX_BAR ;
		spr->y = bar->y + 2.0f ;
		spr->z = bar->z ;
		spr->sy = ( bar->h - 4.0f ) * 0.125f ;
		spr->alpha *= bar->alpha ;
		nlSprPut( spr ) ;
		spr->x += 2.0f ;
	}
}

/* the same, fading over 16 */
static void sel_bar_put_thin( SEL_BAR *bar )
{
	NLSPR *spr ;
	Sint32 i ;

	spr = &sel_spr ;
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	spr->x = bar->x ;
	spr->sx = 0.125f ;
	for( i = 0 ; i < 16 ; i ++ ) {
		spr->alpha = i * ( 1.0f / 16.0f ) ;
		spr->tex = TEX_BAR_EDGE ;
		spr->y = bar->y ;
		spr->z = bar->z - 0.00001f ;
		spr->sy = 0.25f ;
		nlSprPut( spr ) ;
		spr->y += bar->h ;
		spr->y -= 2.0f ;
		nlSprPut( spr ) ;
		spr->tex = TEX_BAR ;
		spr->y = bar->y + 2.0f ;
		spr->z = bar->z ;
		spr->sy = ( bar->h - 4.0f ) * 0.125f ;
		spr->alpha *= bar->alpha ;
		nlSprPut( spr ) ;
		spr->x += 1.0f ;
	}
	spr->tex = TEX_BAR_EDGE ;
	spr->y = bar->y ;
	spr->z = bar->z - 0.00001f ;
	spr->sx = ( bar->w - 32.0f ) * 0.125f ;
	spr->sy = 0.25f ;
	spr->alpha = 1.0f ;
	nlSprPut( spr ) ;
	spr->y += bar->h ;
	spr->y -= 2.0f ;
	nlSprPut( spr ) ;
	spr->tex = TEX_BAR ;
	spr->y = bar->y + 2.0f ;
	spr->z = bar->z ;
	spr->sy = ( bar->h - 4.0f ) * 0.125f ;
	spr->alpha = bar->alpha ;
	nlSprPut( spr ) ;
	spr->x = bar->w + bar->x - 16.0f ;
	spr->sx = 0.125f ;
	for( i = 15 ; i >= 0 ; i -- ) {
		spr->alpha = i * ( 1.0f / 16.0f ) ;
		spr->tex = TEX_BAR_EDGE ;
		spr->y = bar->y ;
		spr->z = bar->z - 0.00001f ;
		spr->sy = 0.25f ;
		nlSprPut( spr ) ;
		spr->y += bar->h ;
		spr->y -= 2.0f ;
		nlSprPut( spr ) ;
		spr->tex = TEX_BAR ;
		spr->y = bar->y + 2.0f ;
		spr->z = bar->z ;
		spr->sy = ( bar->h - 4.0f ) * 0.125f ;
		spr->alpha *= bar->alpha ;
		nlSprPut( spr ) ;
		spr->x += 1.0f ;
	}
}

/* the same with its ends cut off: they are outside the screen */
static void sel_bar_put2( SEL_BAR *bar )
{
	NLSPR *spr ;

	spr = &sel_spr ;
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	spr->tex = TEX_BAR_EDGE ;
	spr->x = bar->x ;
	spr->y = bar->y ;
	spr->z = bar->z - 0.00001f ;
	spr->sx = bar->w * 0.125f ;
	spr->sy = 0.25f ;
	spr->alpha = 1.0f ;
	nlSprPut( spr ) ;
	spr->y += bar->h ;
	spr->y -= 2.0f ;
	nlSprPut( spr ) ;
	spr->tex = TEX_BAR ;
	spr->y = bar->y + 2.0f ;
	spr->z = bar->z ;
	spr->sy = ( bar->h - 4.0f ) * 0.125f ;
	spr->alpha = bar->alpha ;
	nlSprPut( spr ) ;
}

/* the arrows' sprite: one line of them */
static Sint32 sel_arrow_init( void )
{
	NLSPR *spr ;

	spr = &arrow_spr ;
	spr->tex = TEX_BAR_EDGE ;
	spr->u0 = spr->v0 = 0.0f ;
	spr->u1 = spr->v1 = 1.0f ;
	spr->ang = 0 ;
	spr->sy = 0.125f ;
	spr->alpha = 1.0f ;
	spr->trans = NLSPR_TRNSL ;
	spr->attr = NLSPR_CENTER ;
	return 1 ;
}

/* an arrow up or down, drawn line by line */
static Sint32 sel_arrow_put( SEL_ARROW *arrow )
{
	NLSPR *spr ;
	Sint32 i ;
	Float step ;

	spr = &arrow_spr ;
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	spr->x = arrow->x ;
	spr->y = ( Sint32 )( arrow->y - arrow->h * 0.5f ) ;
	spr->z = arrow->z ;
	step = arrow->down ? arrow->w / arrow->h : 0.0f - arrow->w / arrow->h ;
	step *= 0.125f ;
	spr->sx = arrow->down ? 0.0f : arrow->w * 0.125f ;
	spr->alpha = arrow->alpha ;
	for( i = 0 ; i < arrow->h ; i ++ ) {
		nlSprPut( spr ) ;
		spr->y += 1.0f ;
		spr->sx += step ;
		if( 0.0f > spr->sx ) break ;
	}
	return 1 ;
}

/****************************************************************/
/*			Loading behind the screen							*/
/****************************************************************/
static Sint32 load_free_ck( Sint32 no ) ;
static Sint32 load_ask( Sint32 no, Uint32 adr, Sint32 file ) ;
#pragma inline( load_free_ck, load_ask )

/* one of the loader's requests is free */
static Sint32 load_free_ck( Sint32 no )
{
	SEL_LOAD *ld ;
	SEL_LOAD_REQ *req ;

	if( no < 0 || no >= SEL_REQ_MAX ) return 0 ;
	ld = &sel_load ;
	req = &ld->req[no] ;
	if( req->on || req->busy ) return 0 ;
	return 1 ;
}

/* and asked for a file */
static Sint32 load_ask( Sint32 no, Uint32 adr, Sint32 file )
{
	SEL_LOAD *ld ;
	SEL_LOAD_REQ *req ;

	if( no < 0 || no >= SEL_REQ_MAX ) return 0 ;
	ld = &sel_load ;
	req = &ld->req[no] ;
	req->on = 1 ;
	req->adr = adr ;
	req->file = file ;
	return 1 ;
}

/* nothing loaded for the two sides */
static Sint32 chr_load_init( void )
{
	SEL_CHR_LOAD *w ;
	Sint32 i, j ;

	w = sel_chr_load ;
	for( i = 0 ; i < PL_MAX ; w ++, i ++ ) {
		w->chr = -1 ;
		w->costume = 0 ;
		w->state = -1 ;
		w->req = i ;
		w->slot = i ;
	}
	for( i = 0 ; i < CHR_SLOT_MAX ; i ++ ) {
		slot_tex_on[i] = 0 ;
		slot_chr[i] = -1 ;
	}
	for( i = 0 ; i < PL_MAX ; i ++ ) {
		for( j = 0 ; j < CHR_LOAD_END ; j ++ ) chr_load_cnt[i][j] = 0 ;
	}
	return 1 ;
}

/* TASK_FILE_LOAD: the sides' fighters loaded, a step at a time */
static void chr_load_task( void )
{
	SEL_CHR_LOAD *p ;
	Sint32 i ;

	while( 1 ) {
		task_sleep( 1 ) ;
		for( i = 0 ; i < PL_MAX ; i ++ ) {
			p = &sel_chr_load[i] ;
			if( p->state >= 0 && p->state < CHR_LOAD_END ) {
				chr_load_tbl[p->state]( p ) ;
				chr_load_cnt[i][p->state] ++ ;
			}
		}
	}
}

/* a side's fighter asked for in a slot. If its moves are there already only the model is read */
static Sint32 sel_chr_show( Sint32 no, Sint32 slot, Sint32 chr, Sint32 costume )
{
	Sint32 i ;
	Sint16 *c ;
	SEL_CHR_LOAD *w ;

	if( no < 0 || no >= PL_MAX ) return 0 ;
	w = &sel_chr_load[no] ;
	if( slot_chr[slot] == chr ) w->state = CHR_LOAD_MODEL ;
	else w->state = 0 ;
	w->slot = slot ;
	w->chr = chr ;
	w->costume = costume ;
	for( i = 0 ; i < CHR_LOAD_END ; i ++ ) chr_load_cnt[no][i] = 0 ;
	return 1 ;
}

static void chr_load_move( SEL_CHR_LOAD *w )
{
	Sint32 chr, costume, slot ;
	Sint32 ok ;

	chr = w->chr ;
	costume = w->costume ;
	slot = w->slot ;
	if( load_free_ck( w->req ) ) {
		if( slot_chr[slot] != chr ) slot_chr[slot] = -1 ;
		ok = load_ask( w->req, chr_adr[slot][CHR_ADR_MOVE], chr_file[costume][chr][CHR_FILE_MOVE] ) ;
		if( ok ) w->state ++ ;
	}
}

/* its motions for this screen. LEON's lack the ones of an entrance, which are put in after them */
static void chr_load_motion( SEL_CHR_LOAD *w )
{
	Sint32 slot, chr ;
	Sint32 ok ;

	chr = w->chr ;
	slot = w->slot ;
	if( load_free_ck( w->req ) ) {
		ok = load_ask( w->req, chr_adr[slot][CHR_ADR_MOTION], sel_motion_file[chr] ) ;
		if( ok ) {
			w->state = w->state + 1 ;
			if( chr != LEON ) w->state += CHR_LOAD_RELOC - CHR_LOAD_EP_ADT ;
		}
	}
}

/* the entrances' two files for LEON */
static void chr_load_ep_adt( SEL_CHR_LOAD *w )
{
	Uint32 adr ;
	Sint32 file ;
	Sint32 ok ;

	if( load_free_ck( w->req ) ) {
		file = FILE_EPC_GY_ADT ;
		adr = TEX_FILE ;
		ok = load_ask( w->req, adr, file ) ;
		if( ok ) w->state = w->state + 1 ;
	}
}

#define SLOT_MOTION( slot )	( ( Uint32 * )chr_adr[slot][CHR_ADR_MOTION] )
#define EP_MOTION		300		/* the entrances' motions in a file, */
#define EP_MOTION_MAX	100

static void chr_load_ep_mot( SEL_CHR_LOAD *w )
{
	Sint32 chr, slot ;
	Sint32 i ;
	Uint32 *src, *dst ;
	Sint32 ok ;

	chr = w->chr ;		/* the value isn't used */
	slot = w->slot ;
	if( load_free_ck( w->req ) ) {
		src = ( Uint32 * )TEX_FILE ;
		dst = ( Uint32 * )( chr_adr[slot][CHR_ADR_MOTION] + EP_MOTION * 4 ) ;
		for( i = EP_MOTION_MAX ; i > 0 ; i -- ) *dst ++ = *src ++ ;
		ok = load_ask( w->req, TEX_FILE, FILE_EPC_GY_MOT ) ;
		if( ok ) w->state = w->state + 1 ;
	}
}

#define EP_MOT_SIZE		0x2800

static void chr_load_ep_copy( SEL_CHR_LOAD *w )
{
	Sint32 slot, chr ;
	Sint32 i ;
	Uint32 *src, *dst ;

	chr = w->chr ;
	slot = w->slot ;
	if( load_free_ck( w->req ) ) {
		src = ( Uint32 * )TEX_FILE ;
		dst = ( Uint32 * )( chr_adr[slot][CHR_ADR_MOTION] + sel_motion_ofs[chr] ) ;
		for( i = EP_MOT_SIZE / 4 ; i > 0 ; i -- ) *dst ++ = *src ++ ;
		w->state = w->state + 1 ;
	}
}

/* the motion three of the fighters pose in is one that sel_motion_load kept */
#define KEPT_MOTION			( ( Uint32 * )SEL_MOTION )

static void chr_load_reloc( SEL_CHR_LOAD *w )
{
	Sint32 chr, slot ;

	chr = w->chr ;
	slot = w->slot ;
	if( load_free_ck( w->req ) ) {
		chr_reloc( slot ) ;
		slot_chr[slot] = chr ;
		if( chr == KASUMI ) SLOT_MOTION( slot )[SEL_MOT_POSE] = KEPT_MOTION[0] ;
		if( chr == AYANE ) SLOT_MOTION( slot )[SEL_MOT_POSE] = KEPT_MOTION[1] ;
		if( chr == HAYABUSA ) SLOT_MOTION( slot )[SEL_MOT_POSE] = KEPT_MOTION[2] ;
		w->state = w->state + 1 ;
	}
}

/* the slot's old textures given up, and the model */
static void chr_load_model( SEL_CHR_LOAD *w )
{
	Sint32 chr, costume, slot ;
	Sint32 n ;
	Sint32 **obj ;
	Sint32 ok ;

	if( load_free_ck( w->req ) ) {
		chr = w->chr ;
		costume = w->costume ;
		slot = w->slot ;
		obj = chr_obj[slot] ;
		if( slot_tex_on[slot] ) {
			nlSetCommonTextureOffset( sel_chr_tex_ofs[slot] ) ;
			for( n = sel_chr_model[slot]->obj_num ; n > 0 ; n --, obj ++ ) nlObjPutFreeTexture( *obj ) ;
			slot_tex_on[slot] = 0 ;
		}
		ok = load_ask( w->req, chr_adr[slot][CHR_ADR_MODEL], chr_file[costume][chr][CHR_FILE_MODEL] ) ;
		if( ok ) w->state ++ ;
	}
}

static void chr_load_apv( SEL_CHR_LOAD *w )
{
	Sint32 chr, costume, slot ;
	Sint32 ok ;

	chr = w->chr ;
	costume = w->costume ;
	slot = w->slot ;
	if( load_free_ck( w->req ) ) {
		ok = load_ask( w->req, chr_adr[slot][CHR_ADR_APV], chr_file[costume][chr][CHR_FILE_APV] ) ;
		if( ok ) w->state ++ ;
	}
}

static void chr_load_sup( SEL_CHR_LOAD *w )
{
	Sint32 chr, costume, slot ;
	Sint32 ok ;

	chr = w->chr ;
	costume = w->costume ;
	slot = w->slot ;
	if( load_free_ck( w->req ) ) {
		ok = load_ask( w->req, chr_adr[slot][CHR_ADR_SUP], chr_file[costume][chr][CHR_FILE_SUP] ) ;
		if( ok ) w->state ++ ;
	}
}

static void chr_load_tex( SEL_CHR_LOAD *w )
{
	Sint32 chr, costume ;
	Sint32 ok ;

	chr = w->chr ;
	costume = w->costume ;
	if( load_free_ck( w->req ) ) {
		ok = load_ask( w->req, TEX_FILE, chr_file[costume][chr][CHR_FILE_TEX] ) ;
		if( ok ) w->state = w->state + 1 ;
	}
}

static void chr_load_tex_set( SEL_CHR_LOAD *w )
{
	Sint32 slot ;
	Sint32 n ;
	Sint32 **obj ;
	NLthd *thd ;

	slot = w->slot ;
	if( load_free_ck( w->req ) ) {
		chr_model_reloc( slot ) ;
		obj = chr_obj[slot] ;
		thd = chr_thd[slot] ;
		nlSetCommonTextureOffset( sel_chr_tex_ofs[slot] ) ;
		for( n = sel_chr_model[slot]->obj_num ; n > 0 ; n --, obj ++ ) nlObjPutLoadTexture( *obj, thd ) ;
		slot_tex_on[slot] = 1 ;
		w->state = w->state + 1 ;
	}
}

static Sint32 stg_load_init( void )
{
	SEL_STG_LOAD *w ;
	Sint32 i ;

	w = sel_stg_load ;
	for( i = 0 ; i < STG_LOAD_MAX ; i ++, w ++ ) {
		w->stg = 0 ;
		w->state = -1 ;
		w->req = i ;
		w->slot = i ;
	}
	for( i = 0 ; i < STG_SLOT_MAX ; i ++ ) stg_tex_on[i] = 0 ;
	return 1 ;
}

/* TASK_FILE_LOAD in the stage's step: the stage under the cursor loaded, a step at a time */
static void stg_load_task( void )
{
	SEL_STG_LOAD *p ;
	Sint32 i ;

	while( 1 ) {
		task_sleep( 1 ) ;
		for( i = 0 ; i < STG_LOAD_MAX ; i ++ ) {
			p = &sel_stg_load[i] ;
			if( p->state >= 0 && p->state < STG_LOAD_END ) stg_load_tbl[p->state]( p ) ;
		}
	}
}

/* a file's name by its number */
#define FILE_NAME( no )		( *( ( no ) + file_name ) )

/* the stage the fighters are shown in, all at once */
static Sint32 sel_stg_read( void )
{
	Sint32 n ;
	Sint32 **obj ;
	NLthd *thd ;

	file_load( LOAD_ADDR( stg_adr[stg_bank].model ), FILE_NAME( stg_file[show_stg].model ) ) ;
	file_load( LOAD_ADDR( stg_adr[stg_bank].dat ), FILE_NAME( stg_file[show_stg].dat ) ) ;
	file_load( TEX_BUF, FILE_NAME( stg_file[show_stg].tex ) ) ;
	stg_model_reloc( stg_bank ) ;
	stg_env_load( stg_bank ) ;
	nlSetCommonTextureOffset( sel_stg_tex_ofs[stg_bank] ) ;
	obj = stg_obj[stg_bank] ;
	thd = stg_thd[stg_bank] ;
	n = sel_stg_model[stg_bank]->obj_num ;
	for( ; n > 0 ; n --, obj ++ ) nlObjPutLoadTexture( *obj, thd ) ;
	stg_tex_on[stg_bank] = 1 ;
	return 1 ;
}

static void stg_load_model( SEL_STG_LOAD *w )
{
	Sint32 stg, slot ;
	Sint32 n ;
	Sint32 **obj ;
	Sint32 ok ;

	stg = w->stg ;
	slot = w->slot ;
	if( load_free_ck( w->req ) ) {
		obj = stg_obj[slot] ;
		if( stg_tex_on[slot] ) {
			nlSetCommonTextureOffset( sel_stg_tex_ofs[slot] ) ;
			for( n = sel_stg_model[slot]->obj_num ; n > 0 ; n --, obj ++ ) nlObjPutFreeTexture( *obj ) ;
			stg_tex_on[slot] = 0 ;
		}
		ok = load_ask( w->req, stg_adr[slot].model, stg_file[stg].model ) ;
		if( ok ) w->state ++ ;
	}
}

static void stg_load_dat( SEL_STG_LOAD *w )
{
	Sint32 stg, slot ;
	Sint32 ok ;

	stg = w->stg ;
	slot = w->slot ;
	if( load_free_ck( w->req ) ) {
		ok = load_ask( w->req, stg_adr[slot].dat, stg_file[stg].dat ) ;
		if( ok ) w->state ++ ;
	}
}

static void stg_load_tex( SEL_STG_LOAD *w )
{
	Sint32 stg ;
	Sint32 ok ;

	stg = w->stg ;
	if( load_free_ck( w->req ) ) {
		ok = load_ask( w->req, TEX_FILE, stg_file[stg].tex ) ;
		if( ok ) w->state ++ ;
	}
}

/* two stages have a texture changed */
#define PLUG_BUF		( ( void * )0xADE6ED40 )
#define IWA_BUF			( ( void * )0xADF21D00 )

static void stg_load_tex_set( SEL_STG_LOAD *w )
{
	Sint32 stg, slot ;
	Sint32 n ;
	Sint32 **obj ;
	NLthd *thd ;

	stg = w->stg ;
	slot = w->slot ;
	if( load_free_ck( w->req ) ) {
		if( stg == STG_DANGER_ZONE ) file_load( PLUG_BUF, file_name[FILE_PLUG] ) ;
		else if( stg == STG_MIYAMA ) file_load( IWA_BUF, file_name[FILE_IWA] ) ;
		stg_model_reloc( slot ) ;
		stg_env_load( slot ) ;
		nlSetCommonTextureOffset( sel_stg_tex_ofs[slot] ) ;
		obj = stg_obj[slot] ;
		thd = stg_thd[slot] ;
		n = sel_stg_model[slot]->obj_num ;
		for( ; n > 0 ; n --, obj ++ ) nlObjPutLoadTexture( *obj, thd ) ;
		stg_tex_on[slot] = 1 ;
		w->state ++ ;
	}
}

static void sel_load_init( void )
{
	SEL_LOAD *ld ;
	Sint32 i ;
	SEL_LOAD_REQ *p ;

	ld = &sel_load ;
	ld->busy = nlaCheckWaitROMDMA() == 0 ;
	ld->now = -1 ;
	ld->next = 0 ;
	for( i = 0 ; i < 4 ; i ++ ) {
		ld->unk_0C[i].a = -1 ;
		ld->unk_0C[i].b = -1 ;
	}
	for( i = 0 ; i < SEL_REQ_MAX ; i ++ ) {
		p = &ld->req[i] ;
		p->on = 0 ;
		p->busy = 0 ;
		p->adr = 0 ;
		p->file = 0 ;
	}
}

/* TASK_SEL_LOAD: the files asked for read one after the other, the two requests in turn */
static void sel_load_task( void )
{
	Sint32 i, no ;
	SEL_LOAD_REQ *req ;
	SEL_LOAD *ld ;

	ld = &sel_load ;
	while( 1 ) {
		task_sleep( 1 ) ;
		if( ld->busy ) {
			if( nlaCheckWaitROMDMA() ) {
				ld->busy = 0 ;
				if( ld->now >= 0 && ld->now < SEL_REQ_MAX ) {
					ld->req[ld->now].busy = 0 ;
					ld->now = -1 ;
				}
			}
		}
		else {
			for( i = 0 ; i < SEL_REQ_MAX ; i ++ ) {
				no = ld->next + i ;
				no %= SEL_REQ_MAX ;
				req = &ld->req[no] ;
				if( req->on ) {
					file_load_start( LOAD_ADDR( req->adr ), file_name[req->file] ) ;
					ld->busy = 1 ;
					ld->now = no ;
					ld->next ++ ;
					ld->next %= SEL_REQ_MAX ;
					req->busy = 1 ;
					req->on = 0 ;
					break ;
				}
			}
		}
	}
}

/****************************************************************/
/*			The mode and a partner chosen at a continue			*/
/****************************************************************/
/* what a cabinet with several modes shows a player who goes on: the mode, and, when a
   game for one becomes a tag battle, the second fighter */
void cont_sel_task( void )
{
	CONT_WORK *wk ;

	wk = &cont_work ;
	cont_sel_init( wk ) ;
	while( 1 ) {
		if( wk->step >= CS_END ) break ;
		sel_key_read() ;
		cont_step_tbl[wk->step]( wk ) ;
		task_sleep( 1 ) ;
	}
	cont_sel_end( wk ) ;
	task_exit() ;
}

/* the open modes, the fighters and the one offered first; with more than one mode the screen's
   pictures are read over the fight's */
static void cont_sel_init( CONT_WORK *wk )
{
	SEL_STEP *st ;
	Sint32 i ;
	Sint32 num, chr, own ;
	Uint32 *src32, *dst32 ;
	Sint32 j ;
	Sint32 n ;
	Uint16 *src, *dst ;
	Uint16 *top ;

	wk->mode_no = 0 ;
	wk->step = CS_MODE ;
	wk->step_next = CS_END ;
	wk->tex_on = 1 ;
	wk->costume_open = 0.0f ;
	sel_key_init() ;
	wk->mode_num = 0 ;
	if( backup->open_story ) {
		wk->mode_list[wk->mode_num] = SEL_STORY ;
		wk->mode_num ++ ;
	}
	if( backup->open_time ) {
		wk->mode_list[wk->mode_num] = SEL_TIME ;
		wk->mode_num ++ ;
	}
	if( backup->open_surv ) {
		wk->mode_list[wk->mode_num] = SEL_SURV ;
		wk->mode_num ++ ;
	}
	if( backup->open_tag ) {
		wk->mode_list[wk->mode_num] = SEL_TAG ;
		wk->mode_num ++ ;
	}
	if( wk->mode_num <= 1 ) {
		wk->step = CS_END ;
		wk->tex_on = 0 ;
	}
	else {
		i = wk->mode_num - 1 ;
		if( wk->mode_list[i] == SEL_TAG ) wk->mode_no = mode_sel != MODE_TAG ? 0 : i ;
	}
	if( wk->tex_on ) {
		for( i = 0 ; i < 4 ; i ++ ) task_sleep( 1 ) ;
		announce_time_set( ANNOUNCE_WINNER, 60 ) ;
		for( i = 0 ; i < 60 ; i ++ ) task_sleep( 1 ) ;
		for( i = 0 ; i < 4 ; i ++ ) task_sleep( 1 ) ;
		announce_no = ANNOUNCE_NONE ;
	}

	for( i = 0 ; i < CHR_MAX ; i ++ ) cont_chr_place[i] = 0 ;
	own = sel_chr[main_pl][0] ;
	for( i = num = 0 ; i < CHR_MAX ; i ++ ) {
		if( i >= TBL_MAX( cont_chr_order ) ) break ;
		chr = cont_chr_order[i] ;
		cont_chr_list[num] = chr ;
		cont_costume_num_a[num] = costume_num_tbl[chr] ;
		cont_costume_num_b[num] = costume_num_tbl2[chr] ;
		cont_chr_costume[num] = costume_list[chr] ;
		cont_chr_place[chr] = num ;
		num ++ ;
	}
	wk->chr_num = num ;
	chr = chr_rival[sel_chr[main_pl][0]] ;
	wk->cur = cont_chr_place[chr] ;
	for( i = 0 ; i < CHR_MAX ; i ++ ) wk->cost[i] = 0 ;
	wk->costume_num = costume_secret[main_pl] ? cont_costume_num_b : cont_costume_num_a ;
	if( mode_sel != MODE_TAG ) {
		team_chr[main_pl][1] = sel_chr[main_pl][1] = cont_chr_list[wk->cur] ;
		team_costume[main_pl][1] = sel_costume[main_pl][1] = cont_chr_costume[wk->cur][wk->cost[wk->cur]] ;
	}
	for( st = wk->st, i = 0 ; i < CS_END ; i ++, st ++ ) {
		st->time = 0 ;
		st->limit = cont_limit[i] ;
		st->wait = 15 ;
		st->end = 0 ;
		st->state = SEL_OPEN ;
		st->cnt = OPEN_TIME ;
	}
	if( !wk->tex_on ) return ;

	file_load_start( TEX_BUF, file_name[FILE_SPR_BASE] ) ;
	while( !nlaCheckWaitROMDMA() ) task_sleep( 1 ) ;
	file_load_start( TEX_BUF2, file_name[FILE_SPR_TEST] ) ;
	while( !nlaCheckWaitROMDMA() ) task_sleep( 1 ) ;
	n = 0 ;
	src = ( Uint16 * )spr_test_tex[n].address ;
	src += 0x60000 / 2 ;
	n = 0 ;
	dst = ( Uint16 * )spr_font_tex[n].address ;
	top = dst ;
	FONT_COPY( 0x5000 ) ;
	FONT_COPY( 0x1000 ) ;
	FONT_COPY( 0x5000 ) ;
	FONT_COPY( 0x1000 ) ;
	FONT_COPY( 0x15000 ) ;
	FONT_COPY( 0x1000 ) ;
	FONT_COPY( 0x5000 ) ;
	FONT_COPY( 0x1000 ) ;
	cache_purge( ( Uint32 )top, 0x10000 ) ;
	file_load_start( TEX_BUF, file_name[FILE_SPR_SELECT] ) ;
	while( !nlaCheckWaitROMDMA() ) task_sleep( 1 ) ;
	file_load_start( PATCH_BUF, file_name[FILE_SPR_PATCH_SELECT] ) ;
	while( !nlaCheckWaitROMDMA() ) task_sleep( 1 ) ;
	PATCH_TOP( 0x0DE22880, 0 ) ;
	PATCH_REST( 0x0DE26880, 0 ) ;
	PATCH_TOP2( 0x0DE4D080, 0 ) ;
	PATCH_TOP( 0x0DE55080, 0x8000 ) ;
	PATCH_REST( 0x0DE59080, 0x8000 ) ;
	PATCH_TOP2( 0x0DE5D080, 0x8000 ) ;
	PATCH_TOP( 0x0DE61080, 0x10000 ) ;
	PATCH_REST( 0x0DEDB880, 0x10000 ) ;
	PATCH_TOP2( 0x0DEDF880, 0x10000 ) ;
	file_load_start( PATCH_BUF, file_name[FILE_SPR_SEL_ETC] ) ;
	while( !nlaCheckWaitROMDMA() ) task_sleep( 1 ) ;
	nlSetCommonTextureOffset( 0 ) ;
	nlSpriteFreeTexture( spr_game_tex, NULL ) ;
	nlSetCommonTextureOffset( 0 ) ;
	nlSpriteLoadTexture( spr_select_tex, NULL ) ;
	spr_select_init( 0 ) ;
}

/* the fight's sprites are put back */
static void cont_sel_end( CONT_WORK *wk )
{
	if( wk->tex_on ) {
		nlSetCommonTextureOffset( 0 ) ;
		nlSpriteFreeTexture( spr_select_tex, NULL ) ;
		file_load_start( TEX_BUF, file_name[FILE_SPR_GAME] ) ;
		while( !nlaCheckWaitROMDMA() ) task_sleep( 1 ) ;
		spr_game_make( 0 ) ;
		file_load_start( ( void * )0xADF04000, file_name[FILE_SPR_SELECT] ) ;
		while( !nlaCheckWaitROMDMA() ) task_sleep( 1 ) ;
		file_load_start( ( void * )0xADE10000, file_name[FILE_SPR_SEL_ETC] ) ;
		while( !nlaCheckWaitROMDMA() ) task_sleep( 1 ) ;
		nlSpriteLoadTexture( spr_game_tex, NULL ) ;
		spr_game_init( 0 ) ;
		spr_game_etc_init( 0 ) ;
	}
	cont_sel_on = 0 ;
}

/* a step's title, moved by a part of the screen's width; its band stays where it is if
   another step comes */
static void cont_title_put( Sint32 no, Float move, Sint32 stay )
{
	NLSPR buf, *spr ;
	SEL_BAR bar ;
	Float x ;

	spr = &buf ;
	nlSetCommonTextureOffset( 0 ) ;
	spr->tex = cont_title_tex[no] ;
	spr->x = 320.0f ;
	spr->y = 16.0f ;
	spr->z = 0.15f ;
	spr->sx = 1.4f ;
	spr->sy = 1.4f ;
	spr->u0 = spr->v0 = 0.0f ;
	spr->u1 = spr->v1 = 1.0f ;
	spr->ang = 0 ;
	spr->alpha = 1.0f ;
	spr->trans = NLSPR_TRNSL ;
	spr->attr = NLSPR_TOP | NLSPR_BILINEAR ;
	x = move * 640.0f ;
	spr->x += x ;
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	nlSprPut( spr ) ;
	if( 0.0f == x || stay ) {
		bar.x = 0.0f ;
		bar.w = 640.0f ;
		bar.y = 8.0f ;
		bar.h = 64.0f ;
		bar.z = 0.3f ;
		bar.alpha = 0.66f ;
		sel_bar_put2( &bar ) ;
	}
	else {
		bar.x = x - 32.0f ;
		bar.w = 704.0f ;
		bar.y = 8.0f ;
		bar.h = 64.0f ;
		bar.z = 0.3f ;
		bar.alpha = 0.66f ;
		sel_bar_put( &bar ) ;
	}
}

/* the seconds left, open by a part of their height */
static void cont_time_put( Sint32 no, Float rate )
{
	NLSPR buf, *spr ;
	SEL_BAR bar ;

	spr = &buf ;
	nlSetCommonTextureOffset( 0 ) ;
	spr->tex = TEX_TIME ;
	spr->x = 320.0f ;
	spr->y = 82.0f ;
	spr->z = 0.1f ;
	spr->sx = 0.25f ;
	spr->sy = 0.125f ;
	spr->ang = 0 ;
	spr->alpha = 1.0f ;
	spr->trans = NLSPR_TRNSL ;
	spr->attr = NLSPR_TOP | NLSPR_BILINEAR ;
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	if( rate > 0.0f ) {
		rate = rate > 1.0f ? 1.0f : rate ;
		rate = rate < 0.0f ? 0.0f : rate ;
		spr->u0 = spr->sx * ( no % 4 ) ;
		spr->v0 = spr->sy * ( no / 4 ) ;
		spr->u1 = spr->u0 + spr->sx ;
		spr->v1 = spr->v0 + spr->sy ;
		spr->sy *= rate ;
		spr->y += 24.0f * ( 1.0f - rate ) ;
		spr->sx *= 1.5f ;
		spr->sy *= 1.5f ;
		nlSprPut( spr ) ;
		bar.x = 272.0f ;
		bar.y = 84.0f ;
		bar.z = 0.3f ;
		bar.w = 96.0f ;
		bar.h = 48.0f ;
		bar.alpha = 0.66f ;
		bar.h *= rate ;
		bar.y += ( 48.0f - bar.h ) * 0.5f ;
		sel_bar_put( &bar ) ;
	}
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
}

static void cont_step_count( SEL_STEP *st )
{
	st->time ++ ;
	if( st->state == SEL_ON ) st->limit = st->limit > 0 ? st->limit - 1 : 0 ;
	if( st->end ) st->wait = st->wait > 0 ? st->wait - 1 : 0 ;
	st->cnt = st->cnt > 0 ? st->cnt - 1 : 0 ;
}

static void cont_mode_main( CONT_WORK *wk )
{
	cont_mode_key( wk ) ;
	cont_mode_draw( wk ) ;
	cont_mode_step( wk ) ;
}

static void cont_mode_key( CONT_WORK *wk )
{
	SEL_STEP *st ;
	SEL_KEY *k ;
	Sint32 old ;

	st = &wk->st[wk->step] ;
	k = &sel_key[main_pl] ;
	switch( st->state ) {
	case SEL_OPEN :
		break ;
	case SEL_ON :
		if( st->end == 0 ) {
			old = wk->mode_no ;
			if( k->rep & SK_RIGHT ) {
				wk->mode_no ++ ;
				wk->mode_no = wk->mode_num <= wk->mode_no ? 0 : wk->mode_no ;
			}
			if( k->rep & SK_LEFT ) {
				wk->mode_no -- ;
				wk->mode_no = wk->mode_no < 0 ? wk->mode_num - 1 : wk->mode_no ;
			}
			if( old != wk->mode_no ) snd_se( SE_CURSOR ) ;
			wk->mode_no = wk->mode_no < 0 ? 0 : wk->mode_no ;
			wk->mode_no = wk->mode_num <= wk->mode_no ? wk->mode_num - 1 : wk->mode_no ;
			mode_pl[main_pl] = cont_mode[wk->mode_list[wk->mode_no]] ;
			if( ( k->trg & SK_BUTTON ) || st->limit <= 0 ) {
				snd_se( SE_DECIDE ) ;
				st->end = 1 ;
			}
		}
		break ;
	case SEL_CLOSE :
		break ;
	}
	cont_step_count( st ) ;
}

/* the title, the time, and the modes in a row with the name of the one the cursor is on */
static void cont_mode_draw( CONT_WORK *wk )
{
	SEL_STEP *st ;
	NLSPR buf, *spr ;
	SEL_BAR bar ;
	Sint32 i ;
	Sint32 d, n, stay ;
	Float move, rate ;
	Float a, b, t ;

	st = &wk->st[wk->step] ;
	spr = &buf ;
	nlSetCommonTextureOffset( 0 ) ;
	stay = 0 ;
	move = 0.0f ;
	rate = 1.0f ;
	n = st->limit / 60 ;
	switch( st->state ) {
	case SEL_OPEN :
		t = st->cnt * ( 1.0f / 32.0f ) ;
		t *= t ;
		move = t ;
		rate = 1.0f - t ;
		break ;
	case SEL_ON :
		move = 0.0f ;
		rate = 1.0f ;
		break ;
	case SEL_CLOSE :
		stay = wk->step_next != CS_END ;
		t = st->cnt * ( 1.0f / 32.0f ) ;
		t *= t ;
		move = t - 1.0f ;
		rate = t ;
		break ;
	}
	cont_title_put( wk->step, move, stay ) ;
	cont_time_put( n, rate ) ;
	spr->x = 320.0f ;
	spr->y = 260.0f ;
	spr->z = 0.14f ;
	spr->sx = spr->sy = 1.0f ;
	spr->u0 = spr->v0 = 0.0f ;
	spr->u1 = spr->v1 = 1.0f ;
	spr->ang = 0 ;
	spr->alpha = 1.0f ;
	spr->trans = NLSPR_TRNSL ;
	spr->attr = NLSPR_TOP | NLSPR_BILINEAR ;
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	switch( st->state ) {
	case SEL_OPEN :
	case SEL_CLOSE :
		t = st->cnt * ( 1.0f / 32.0f ) ;
		if( st->state == SEL_CLOSE ) t = 1.0f - t ;
		b = t * 2.0f ;
		b = b + 1.0f ;
		d = b * 64.0f ;
		spr->x -= ( wk->mode_num - 1 ) * ( Float )d ;
		d *= 2 ;
		b = 1.0f - t * 2.0f ;
		if( b > 1.0f ) b = 1.0f ;
		a = b < 0.0f ? 0.0f : b ;
		for( i = 0 ; i < wk->mode_num ; i = i + 1 ) {
			spr->tex = cont_mode_tex[wk->mode_list[i]] ;
			spr->alpha = a * 0.5f ;
			spr->y = 260.0f ;
			spr->sx = 0.875f ;
			spr->sy = 0.875f ;
			spr->y += 8.0f ;
			nlSprPut( spr ) ;
			spr->x += d ;
		}
		spr->sx = 1.0f ;
		spr->sy = 1.0f ;
		spr->x = 320.0f ;
		spr->y = 380.0f ;
		spr->alpha = a ;
		spr->tex = cont_mode_word_tex[wk->mode_list[wk->mode_no]] ;
		nlSprPut( spr ) ;
		b = 1.0f - ( t - 0.5f ) * 2.0f ;
		if( b > 1.0f ) b = 1.0f ;
		if( b < 0.0f ) b = 0.0f ;
		bar.x = 0.0f ;
		bar.w = 640.0f ;
		bar.y = 272.0f + 80.0f * ( 1.0f - b ) ;
		bar.h = 160.0f * b ;
		bar.z = 0.3f ;
		bar.alpha = 0.66f ;
		sel_bar_put2( &bar ) ;
		break ;
	case SEL_ON :
		spr->x -= wk->mode_num * 64.0f - 64.0f ;
		b = fsca_cos( BLINK_ANG( st->time - OPEN_TIME ) ) * 0.125f ;
		a = b + 0.875f ;
		for( i = 0 ; i < wk->mode_num ; i ++ ) {
			spr->tex = cont_mode_tex[wk->mode_list[i]] ;
			spr->alpha = i == wk->mode_no ? a : 0.5f ;
			if( i == wk->mode_no ) {
				spr->sx = 1.0f ;
				spr->sy = 1.0f ;
				spr->y = 260.0f ;
			}
			else {
				spr->y = 260.0f ;
				spr->sx = 0.875f ;
				spr->sy = 0.875f ;
				spr->y += 8.0f ;
			}
			nlSprPut( spr ) ;
			spr->x += 128.0f ;
		}
		spr->sx = 1.0f ;
		spr->sy = 1.0f ;
		spr->x = 320.0f ;
		spr->y = 380.0f ;
		spr->alpha = 1.0f ;
		spr->tex = cont_mode_word_tex[wk->mode_list[wk->mode_no]] ;
		nlSprPut( spr ) ;
		bar.x = 0.0f ;
		bar.w = 640.0f ;
		bar.y = 272.0f ;
		bar.h = 160.0f ;
		bar.z = 0.3f ;
		bar.alpha = 0.66f ;
		sel_bar_put2( &bar ) ;
		break ;
	}
}

/* a tag battle after a game for one needs a partner */
static void cont_mode_step( CONT_WORK *wk )
{
	SEL_STEP *st ;
	Sint32 old ;

	st = &wk->st[wk->step] ;
	old = st->state ;
	switch( st->state ) {
	case SEL_OPEN :
		if( st->cnt <= 0 ) st->state ++ ;
		break ;
	case SEL_ON :
		if( mode_pl[main_pl] == MODE_TAG && mode_sel != MODE_TAG ) wk->step_next = CS_CHR ;
		else wk->step_next = CS_END ;
		if( st->end && st->wait <= 0 ) st->state ++ ;
		break ;
	case SEL_CLOSE :
		if( st->cnt <= 0 ) {
			wk->step = wk->step_next ;
			st->state = SEL_OPEN ;
		}
		break ;
	}
	if( old != st->state ) st->cnt = OPEN_TIME ;
}

static void cont_chr_main( CONT_WORK *wk )
{
	cont_chr_key( wk ) ;
	cont_chr_draw( wk ) ;
	cont_chr_step( wk ) ;
}

/* the fighter the side already has is stepped over */
static void cont_chr_key( CONT_WORK *wk )
{
	SEL_STEP *st ;
	SEL_KEY *k ;
	Sint32 old ;
	Sint32 cost ;
	Sint32 own ;

	st = &wk->st[wk->step] ;
	k = &sel_key[main_pl] ;
	own = team_chr[main_pl][0] ;
	switch( st->state ) {
	case SEL_OPEN :
		break ;
	case SEL_ON :
		if( st->end == 0 ) {
			old = wk->cur ;
			cost = wk->cost[wk->cur] ;
			if( k->rep & SK_RIGHT ) {
				do {
					if( wk->cur == CONT_HALF - 1 ) wk->cur = -1 ;
					else if( wk->cur == CONT_HALF * 2 - 1 ) wk->cur = CONT_HALF - 1 ;
					wk->cur ++ ;
				} while( own == cont_chr_list[wk->cur] ) ;
			}
			if( k->rep & SK_LEFT ) {
				do {
					if( wk->cur == CONT_HALF ) wk->cur = CONT_HALF * 2 ;
					else if( wk->cur == 0 ) wk->cur = CONT_HALF ;
					wk->cur -- ;
				} while( own == cont_chr_list[wk->cur] ) ;
			}
			if( k->rep & SK_UP ) {
				if( wk->cur < CONT_HALF ) {
					wk->cost[wk->cur] ++ ;
					wk->cost[wk->cur] = wk->costume_num[wk->cur] <= wk->cost[wk->cur] ? 0 : wk->cost[wk->cur] ;
				}
				else {
					wk->cur -= CONT_HALF ;
					if( own == cont_chr_list[wk->cur] ) {
						if( wk->cur < CONT_HALF / 2 ) wk->cur ++ ;
						else wk->cur -- ;
					}
				}
			}
			if( k->rep & SK_DOWN ) {
				if( wk->cur >= CONT_HALF ) {
					wk->cost[wk->cur] ++ ;
					wk->cost[wk->cur] = wk->costume_num[wk->cur] <= wk->cost[wk->cur] ? 0 : wk->cost[wk->cur] ;
				}
				else {
					wk->cur += CONT_HALF ;
					if( own == cont_chr_list[wk->cur] ) {
						if( wk->cur < CONT_HALF + CONT_HALF / 2 ) wk->cur ++ ;
						else wk->cur -- ;
					}
				}
			}
			if( old != wk->cur || cost != wk->cost[wk->cur] ) {
				snd_se( SE_CURSOR ) ;
				st->cnt = OPEN_TIME ;
			}
			if( ( k->trg & SK_BUTTON ) || st->limit <= 0 ) {
				snd_se( SE_DECIDE ) ;
				st->end = 1 ;
			}
			team_chr[main_pl][1] = sel_chr[main_pl][1] = cont_chr_list[wk->cur] ;
			team_costume[main_pl][1] = sel_costume[main_pl][1] = cont_chr_costume[wk->cur][wk->cost[wk->cur]] ;
		}
		break ;
	case SEL_CLOSE :
		break ;
	}
	cont_step_count( st ) ;
}

/* the title, the time, and the fighters in two rows, with the costumes and the name of the one the cursor
   is on */
static void cont_chr_draw( CONT_WORK *wk )
{
	SEL_STEP *st ;
	NLSPR buf ;				/* these two aren't used: each part has its own */
	SEL_BAR bar ;
	Sint32 n, stay ;
	Float move, rate ;
	Float alpha, t ;

	st = &wk->st[wk->step] ;
	nlSetCommonTextureOffset( 0 ) ;
	stay = 0 ;
	move = 0.0f ;
	rate = 1.0f ;
	n = st->limit / 60 ;
	switch( st->state ) {
	case SEL_OPEN :
		stay = 1 ;
		t = st->cnt * ( 1.0f / 32.0f ) ;
		t *= t ;
		move = t ;
		rate = 1.0f - t ;
		break ;
	case SEL_ON :
		move = 0.0f ;
		rate = 1.0f ;
		break ;
	case SEL_CLOSE :
		t = st->cnt * ( 1.0f / 32.0f ) ;
		t *= t ;
		move = t - 1.0f ;
		rate = t ;
		break ;
	}
	cont_title_put( wk->step, move, stay ) ;
	cont_time_put( n, rate ) ;
	alpha = 1.0f ;
	switch( st->state ) {
	case SEL_OPEN :
		t = st->cnt * ( 1.0f / 32.0f ) ;
		alpha = 1.0f ;
		alpha -= t ;
		break ;
	case SEL_ON :
		break ;
	case SEL_CLOSE :
		t = st->cnt * ( 1.0f / 32.0f ) ;
		alpha = t ;
		break ;
	}

	/* the faces */
	{
		NLSPR buf, *spr ;
		Sint32 i ;
		Float w ;

		spr = &buf ;
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
		nlSetCommonTextureOffset( 0 ) ;
		spr->y = 320.0f ;
		spr->z = 0.14f ;
		spr->sx = 0.625f ;
		spr->sy = 0.9375f ;
		spr->u0 = spr->v0 = 0.0f ;
		spr->u1 = 0.625f ;
		spr->v1 = 0.9375f ;
		spr->ang = 0 ;
		spr->alpha = -1.0f ;		/* forced */
		spr->alpha = alpha ;
		spr->trans = 1.0f == alpha ? NLSPR_OPAQUE : NLSPR_TRNSL ;
		spr->attr = NLSPR_FADE ;
		spr->x = w = 80.0f ;
		for( i = 0 ; i < CONT_HALF ; i ++ ) {
			spr->tex = face_tex[cont_chr_list[i]] ;
			if( cont_chr_list[i] == sel_chr[main_pl][0] ) nlObjPutSetFadeColor( 0.6f, 0.6f, 0.6f ) ;
			else nlObjPutSetFadeColor( 1.0f, 1.0f, 1.0f ) ;
			nlSprPut( spr ) ;
			spr->x += w ;
		}
		spr->x = 80.0f ;
		spr->y += 60.0f ;
		for( i = CONT_HALF ; i < CONT_HALF * 2 ; i ++ ) {
			spr->tex = face_tex[cont_chr_list[i]] ;
			if( cont_chr_list[i] == sel_chr[main_pl][0] ) nlObjPutSetFadeColor( 0.6f, 0.6f, 0.6f ) ;
			else nlObjPutSetFadeColor( 1.0f, 1.0f, 1.0f ) ;
			nlSprPut( spr ) ;
			spr->x += w ;
		}
		nlObjPutSetFadeColor( 1.0f, 1.0f, 1.0f ) ;
	}

	/* the cursor */
	if( st->state == SEL_ON ) {
		NLSPR buf, *spr ;
		Sint32 i, n ;
		Sint32 ang ;
		Float wave, w, x ;

		spr = &buf ;
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
		spr->z = 0.1f ;
		spr->sx = 1.0f ;
		spr->sy = 0.95f ;
		spr->u0 = spr->v0 = 0.0f ;
		spr->u1 = 1.0f ;
		spr->v1 = 0.95f ;
		ang = BLINK_ANG( st->time - OPEN_TIME ) ;
		wave = fsca_cos( ang ) * 0.25f ;
		spr->alpha = wave + 0.75f ;
		spr->ang = 0 ;
		spr->attr = 0 ;
		spr->trans = NLSPR_TRNSL ;
		n = wk->cur ;
		i = 0 ;
		x = n * ( w = 80.0f ) ;
		for(  ; i < PL_MAX ; i ++ ) {
			if( i != main_pl ) continue ;
			spr->tex = cur_tex[i] ;
			spr->x = 80.0f ;
			if( n < CONT_HALF ) {
				spr->x += x ;
				spr->y = 320.0f ;
			}
			else {
				spr->x += x ;
				spr->x -= CONT_HALF * w ;
				spr->y = 380.0f ;
			}
			spr->x -- ;
			spr->y -- ;
			nlSprPut( spr ) ;
		}
		nlSetCommonTextureOffset( 0 ) ;
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	}

	/* the costumes */
	{
		NLSPR buf, *spr ;
		SEL_BAR bar ;
		Sint32 i, j ;
		Sint32 num ;
		Float y, h, step ;
		Float wave ;

		spr = &buf ;
		nlSetCommonTextureOffset( 0 ) ;
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
		spr->z = 0.28f ;
		spr->sx = 1.0f ;
		spr->sy = 1.0f ;
		spr->u0 = spr->v0 = 0.0f ;
		spr->u1 = spr->v1 = 1.0f ;
		spr->ang = 0 ;
		spr->trans = NLSPR_TRNSL ;
		spr->attr = NLSPR_CENTER ;
		for( i = 0 ; i < PL_MAX ; i ++ ) {
			if( i != main_pl ) continue ;
			bar.x = i == 0 ? 40.0f : 600.0f ;
			bar.w = 64.0f ;
			bar.x -= bar.w * 0.5f ;
			bar.y = 320.0f ;
			bar.h = 120.0f ;
			bar.z = 0.3f ;
			bar.alpha = alpha * 0.5f ;
			sel_bar_put_thin( &bar ) ;
			nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
			wk->costume_open += wk->cur < ( Float )CONT_HALF ? 0.25f : -0.25f ;
			wk->costume_open = wk->costume_open > 1.0f ? 1.0f : wk->costume_open ;
			wk->costume_open = wk->costume_open < -1.0f ? -1.0f : wk->costume_open ;
			num = wk->costume_num[wk->cur] ;
			h = 88.0f ;
			h *= num * 0.25f ;
			if( num > 1 ) step = h / ( num - 1 ) ;
			step *= 0.0f - wk->costume_open ;
			y = h * wk->costume_open * 0.5f ;
			y += 380.0f ;
			spr->x = i == 0 ? 40.0f : 600.0f ;
			wave = fsca_cos( BLINK_ANG( st->time - OPEN_TIME ) ) * 0.125f ;
			for( j = 0 ; j < num ; j ++ ) {
				spr->y = y ;
				spr->tex = costume_tex[j] ;
				spr->alpha = ( j == wk->cost[wk->cur] ? wave + 0.875f : 0.5f ) * alpha ;
				nlSprPut( spr ) ;
				y += step ;
			}
		}
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	}

	/* and the name */
	if( st->state == SEL_ON ) {
		NLSPR buf, *spr ;
		SEL_BAR bar ;
		Sint32 i ;
		Float t, c ;

		spr = &buf ;
		nlSetCommonTextureOffset( 0 ) ;
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
		for( i = 0 ; i < PL_MAX ; i ++ ) {
			if( i != main_pl ) continue ;
			c = ( st->cnt - 16.0f ) * ( 1.0f / 16.0f ) ;
			c = 1.0f - c ;
			c = c > 1.0f ? 1.0f : c ;
			t = c < 0.0f ? 0.0f : c ;
			spr->tex = name_tex[sel_chr[main_pl][1]] ;
			spr->x = i == 0 ? 288.0f - name_w[sel_chr[main_pl][1]] : 352.0f ;
			spr->y = 276.0f ;
			spr->z = 0.2f ;
			spr->sx = name_w[sel_chr[main_pl][1]] / name_tex_w[sel_chr[main_pl][1]] ;
			spr->sy = t ;
			spr->y += 16.5f * ( 1.0f - t ) ;
			spr->u0 = spr->v0 = 0.0f ;
			spr->u1 = spr->sx ;
			spr->v1 = 1.0f ;
			spr->ang = 0 ;
			spr->alpha = 1.0f ;
			spr->trans = NLSPR_TRNSL ;
			spr->attr = NLSPR_LEFT_TOP ;
			if( t > 0.0f ) nlSprPut( spr ) ;
			if( t > 0.0f ) {
				bar.x = spr->x - 16.0f ;
				bar.y = 274.0f ;
				bar.z = 0.3f ;
				bar.w = name_w[sel_chr[main_pl][1]] + 32.0f ;
				bar.h = 40.0f ;
				bar.y += ( 1.0f - t ) * bar.h * 0.5f ;
				bar.h *= t ;
				bar.alpha = 0.75f ;
				sel_bar_put( &bar ) ;
			}
		}
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	}
}

static void cont_chr_step( CONT_WORK *wk )
{
	SEL_STEP *st ;
	Sint32 old ;

	st = &wk->st[wk->step] ;
	old = st->state ;
	switch( st->state ) {
	case SEL_OPEN :
		if( st->cnt <= 0 ) st->state ++ ;
		break ;
	case SEL_ON :
		wk->step_next = CS_END ;
		if( st->end && st->wait <= 0 ) st->state ++ ;
		break ;
	case SEL_CLOSE :
		if( st->cnt <= 0 ) {
			wk->step = wk->step_next ;
			st->state = SEL_OPEN ;
		}
		break ;
	}
	if( old != st->state ) st->cnt = OPEN_TIME ;
}
