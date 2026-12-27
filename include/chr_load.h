/* The loader (chr_load.c): the game's files by number, a fighter's and a stage's files and where
   they go, the task that loads them behind the game, and their models' relocation. */
#ifndef CHR_LOAD_H
#define CHR_LOAD_H

#include "types.h"
#include "sega.h"
#include "chr_id.h"
#include "file_id.h"
#include "player.h"

#define COSTUME_MAX		6

/* chr_file: a fighter's files, as file numbers */
#define CHR_FILE_MOVE	0		/* move data */
#define CHR_FILE_MOTION	1
#define CHR_FILE_TEX	2		/* textures */
#define CHR_FILE_MODEL	3
#define CHR_FILE_APV	4
#define CHR_FILE_SUP	5
#define CHR_FILE_MAX	6

/* a row of it: move data, motions, textures, model, .apv, .sup */
#define CHR_FILES( move, motion, chr )	{ FILE_##move##_BIN, FILE_##motion##_MOT, \
	FILE_##chr##_BIN, FILE_##chr##_CHR, FILE_##chr##_APV, FILE_##chr##_SUP }

/* a stage's */
typedef struct STG_FILE {
	Uint16	model;			/* 00 */
	Uint16	tex;			/* 02 */
	Uint16	dat;			/* 04 */
} STG_FILE;

#define STG_FILES( n )	{ FILE_STG_CHR + ( n ), FILE_STG_BIN + ( n ), FILE_STG_DAT + ( n ) }

/* an entrance's two files: the motion's table and the motion */
#define EP_ADT			0
#define EP_MOT			1
#define EP_FILE_MAX		2

#define EP_FILES( ep )	{ FILE_##ep##_ADT, FILE_##ep##_MOT }

/* chr_adr: where a slot's files are loaded */
#define CHR_ADR_MOVE	0
#define CHR_ADR_MOTION	1
#define CHR_ADR_MODEL	2
#define CHR_ADR_APV		3
#define CHR_ADR_SUP		4
#define CHR_ADR_MAX		5

typedef struct STG_ADR {
	Uint32	model;			/* 00 */
	Uint32	dat;			/* 04 */
} STG_ADR;

/* a model file (.chr): its objects and textures. The offsets are made addresses once loaded */
typedef struct MODEL_TEX {
	Uint16	width, height;	/* 00 */
	Uint32	type;			/* 04 */
	Uint32	adr;			/* 08: in the texture file */
} MODEL_TEX;

typedef struct MODEL_FILE {
	Uint32	base;			/* 00: added to the objects' offsets */
	Uint32	obj;			/* 04: the objects (MODEL_OBJ) */
	Uint32	tex;			/* 08: the textures (MODEL_TEXS) */
	Uint32	obj_num;		/* 0c */
	Uint32	tex_num;		/* 10 */
} MODEL_FILE;

/* the objects are offsets first, then addresses; as pointers from the start the routines that list them lose their match */
#define MODEL_OBJ( m )		( ( Uint32 * )( m )->obj )
#define MODEL_TEXS( m )		( ( MODEL_TEX * )( m )->tex )

/* the textures of a slot */
typedef struct TEX_LOAD {
	Sint8	state;			/* 00 */
	Uint32	ofs;			/* 04: their first number in the common textures */
	Uint32	cnt;			/* 08: objects whose textures are loaded, or freed */
} TEX_LOAD;

/* TEX_LOAD.state */
#define TEX_NONE		0
#define TEX_LOADED		1
#define TEX_LOADING		( -1 )
#define TEX_FREEING		( -2 )

/* the loader's work: a request each for the sides' first and second fighters, then the stages */
#define LOAD_CHR		0		/* [side][member] */
#define LOAD_STG		2		/* [LOAD_STG][slot] */
#define LOAD_MAX		3

#define LOAD_NONE		0xFF

typedef struct LOAD_WORK {
	Uint8	run;							/* 00: the task runs */
	Uint8	no_sleep;						/* 01: it doesn't wait a frame between its steps */
	Uint8	req[LOAD_MAX][2];				/* 02: to load */
	Uint8	no[LOAD_MAX][2];				/* 08: the character, or the stage */
	Uint8	costume[LOAD_MAX][2];			/* 0e */
	Uint8	scene[LOAD_MAX][2];				/* 14: 1 with the motions of the story's scenes */
	Uint8	now_no[LOAD_MAX][2];			/* 1a: what is loaded, LOAD_NONE for nothing */
	Uint8	now_costume[LOAD_MAX][2];		/* 20 */
	Uint8	now_scene[LOAD_MAX][2];			/* 26 */
} LOAD_WORK;

extern char *file_name[FILE_MAX];
extern Uint16 chr_file[COSTUME_MAX][FIGHTER_MAX][CHR_FILE_MAX];
extern STG_FILE stg_file[STG_MAX];
extern Uint16 chr_file_scene[COSTUME_MAX][FIGHTER_MAX][CHR_FILE_MAX];
extern Uint16 ep_file[2][FIGHTER_MAX][EP_FILE_MAX];
extern Uint32 chr_tex_ofs[CHR_SLOT_MAX + STG_SLOT_MAX];	/* the fighters' slots, then the stages' */
#define stg_tex_ofs		( &chr_tex_ofs[CHR_SLOT_MAX] )
extern Uint32 chr_adr[CHR_SLOT_MAX][CHR_ADR_MAX];
extern STG_ADR stg_adr[STG_SLOT_MAX];
extern Uint32 ep_ofs[3][FIGHTER_MAX];
extern Uint8 ep_use[3][FIGHTER_MAX];

extern MODEL_FILE *chr_model[CHR_SLOT_MAX];
extern MODEL_FILE *stg_model[STG_SLOT_MAX];
extern MODEL_FILE *efc_model;
extern MODEL_FILE *fix_model;
extern TEX_LOAD chr_tex[CHR_SLOT_MAX];
extern TEX_LOAD stg_tex[STG_SLOT_MAX];
extern LOAD_WORK load;
extern Uint8 chr_slot_no[CHR_SLOT_MAX];		/* the character in each slot */
extern Sint32 spr_movie;					/* the movie sprites loaded: their file, 0 for none */
extern Uint8 chr_ready[2][2];				/* a side's first and second fighter: just loaded; pldraw.c clears it as it takes them */
extern Uint8 tex_error[LOAD_MAX][2];		/* a texture didn't load */

extern void efc_load( void ) ;
extern void game_data_load( void ) ;
extern void common_data_load( void ) ;
extern void demo_data_load( void ) ;
extern void chr_model_reloc( Sint32 slot ) ;
extern void stg_model_reloc( Sint32 slot ) ;
extern void model_tex_free_all( void ) ;
extern void chr_tex_free( Sint32 slot ) ;
extern void stg_tex_free( Sint32 slot ) ;
extern void load_init( void ) ;
/* these three have no prototypes: the callers hand the numbers on as ints, and conte.c gives load_cancel none */
extern void load_chr_req() ;		/* the side's slot, 1 for the motions of the story's scenes, the side, the character, the costume */
extern void load_stg_req() ;		/* the slot, -1 for the one not in use, and the stage */
extern void load_start( Sint32 wait ) ;
extern void load_cancel() ;
extern void load_wait( void ) ;
extern void load_task( void ) ;
extern void spr_movie_load( Sint32 no ) ;
extern void spr_movie_free( void ) ;
extern void ep_load( Sint32 mode, Sint32 chr, Sint32 slot ) ;
extern void ep_free( void ) ;
extern void chr_change_task( void ) ;
extern void chr_load( Sint32 slot ) ;
extern void chr_file_load( Sint32 slot ) ;
extern void chr_voice_load( Sint32 slot ) ;
extern void stg_load( Sint32 slot ) ;
extern void stg_file_load( Sint32 slot ) ;
extern void dma_wait( void ) ;
extern void load_retry( void ) ;

#endif
