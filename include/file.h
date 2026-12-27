/* The file loader (file.c): the cart's file table, and loading a file by name from the cart's ROM
   (or the host PC on a development board); a new backup, its settings and first records. */
#ifndef FILE_H
#define FILE_H

#include "types.h"
#include "system.h"

#define FILE_TBL_MAX	420

/* a file in the cart's ROM */
typedef struct FILE_ENTRY {
	char	*name;			/* 0: "c:/doa2/bin/zack.bin" */
	Uint32	ofs;			/* 4: in the cart's ROM */
	Uint32	size;			/* 8 */
} FILE_ENTRY;

extern FILE_ENTRY file_tbl[];

extern Sint32 file_load( void *buf, char *name ) ;
extern Sint32 file_load_start( void *buf, char *name ) ;

extern Sint8 setting_tbl[SETTING_MAX][3];
extern RANK rank_time_att_def[RANK_MAX];
extern RANK rank_b_def[RANK_MAX];
extern RANK_TAG rank_tag_def[RANK_MAX];
extern RANK_SURV rank_surv_def[RANK_MAX];
extern Uint8 tag_pair_no[];
extern Uint8 tag_pair[TAG_PAIR_MAX][2];

extern void backup_init( void ) ;
extern void setting_check( void ) ;
extern Sint32 setting_bad( Sint32 no, Sint32 val ) ;
extern void setting_default( Sint32 no ) ;
extern void rank_init( void ) ;
extern void record_init( void ) ;

/* how far two places are from each other, and two on the floor */
extern Float dist3( Float x0, Float y0, Float z0, Float x1, Float y1, Float z1 ) ;
extern Float dist2( Float x0, Float z0, Float x1, Float z1 ) ;

#endif
