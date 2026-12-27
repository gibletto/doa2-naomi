/* The game's flow (game.c): game_task, the task that runs the attract mode, the title, a game,
   its continue and the record of its result. gamenow.h has what the rest of the game asks most, continue.h
   the continue. */
#ifndef GAME_H
#define GAME_H

#include "types.h"
#include "sega.h"
#include "nlspr.h"
#include "player.h"

#define VS_STG_MAX		22		/* versus's stages, which vs_stg_no goes round, */
#define VS_BGM_MAX		12		/* and vs_bgm its music */
#define DEMO_CHR_MAX	12		/* the fighters the attract mode's fights pick from, */
#define DEMO_TAG_MAX	6		/* and the tag teams */
#define MATCH_MAX		11		/* the matches match_chr keeps */

/* of the shared work (work.c) */
extern Uint8 unk_0C253268;		/* cleared, never read */
extern Uint8 unk_0C25357C ;		/* cleared, never read */
extern Uint8 pl_new;				/* the players, a bit each, whose fighter is new this frame */
#define PL_NEW( pl )	pl_new += ( pl ) + 1
extern Uint8 pl_new_cmd;
extern Uint8 play_sec_on[2];		/* whose play_sec_pl counts. Only cleared, so neither does */
extern PL_WAIT pl_wait[2];
extern Uint8 start_1p;			/* a start of the side's has been paid for; never read */
extern Uint8 start_2p;
extern Uint32 play_sec_pl[2];
extern Uint8 game_end;
extern Uint8 join_1p;			/* the side has pressed start and paid, until the game takes it in */
extern Uint8 join_2p;
extern Uint8 join_pl;			/* who came in on the other's game: 1 or 2, 0 for no one */
extern Uint8 unk_0C25617F;		/* cleared, never read */
extern Uint32 game_sec[2] ;		/* the seconds played */
extern Uint8 difficult;
extern Uint8 win_limit;
extern Uint8 joined[2];		/* set as each side comes in or goes on; never read */
extern Uint8 all_clear;
extern Uint8 unk_0C2561C0;		/* cleared, never read */
extern Uint8 unk_0C2561C2;		/* set as the ending begins, never read */
extern Uint8 game_pl;
extern Uint8 fall_level;		/* how much falls take: a row of fall_damage */
/* drop_level, the option for how much a throw's end hurts: how one the throw lets go of comes down */
#define DROP_NONE		0		/* only when beaten */
#define DROP_PLAIN		1		/* MOVE_DROP */
#define DROP_HARD		2		/* MOVE_DROP_HARD */
extern Uint8 drop_level;

/* game.c's work, in its order (gamenow.h has conte_on and conte_fight, dbgdisp.h what the debug menus show) */
extern MATRIX matrix_stack[16];
extern Sint32 tex_work[];
extern Sint32 sprite_work[];
extern Sint32 join_cnt;			/* the frames left of a new challenger's words */
extern Uint8 conte_busy;
extern Uint8 demo_chr_used[DEMO_CHR_MAX];
extern Uint8 demo_tag_used[DEMO_TAG_MAX];
extern Uint8 demo_tag;
extern Uint8 title_voice_no;
extern Sint8 view_no;
extern Sint16 surv_life;
extern Uint8 unk_0C2424FC;		/* cleared, never read */
extern Uint8 match_chr[2][MATCH_MAX][2];	/* each side's character and costume in each match */
extern Uint8 sec_count_on;

extern Uint8 chr_sel_no[];

extern void game_task( void ) ;
extern void game_init( void ) ;
extern void game_sys_init( void ) ;
extern void game_tex_init( void ) ;
extern void game_work_init( void ) ;
extern void game_vol_set( void ) ;
extern void game_reset( Uint8 demo ) ;
extern void game_time( void ) ;
extern void frame_init( void ) ;
extern void game_pairs_clear( void ) ;
extern void state_attract( void ) ;
extern void state_select( void ) ;
extern void state_play( void ) ;
extern void state_quit( void ) ;
extern void state_entry( void ) ;
extern void state_record( void ) ;
extern void task_kill_all( void ) ;
extern void game_pause( void ) ;
extern void game_restart( void ) ;
extern void game_start_check( void ) ;
extern Sint32 coin_use( Sint32 pl, Sint32 n ) ;	/* COST_START or COST_CONTINUE */
extern void game_start( void ) ;
extern void game_continue( void ) ;
extern void join_main( void ) ;
extern void game_time_add( Sint32 pl ) ;
extern void game_result( Sint32 pl ) ;
extern void game_win_count( void ) ;
extern Sint32 rank_place( void ) ;
extern Uint8 tag_change( Uint8 pl ) ;
extern void movie_end_ck( void ) ;
extern void movie_cut( void ) ;
extern void game_soft_reset( void ) ;
extern void game_soft_reset_ck( void ) ;
extern void draw_work_init( void ) ;

#endif
