/* The cooperative tasks (task.src): eighteen tasks, each on its own stack, run in turn once a
   frame by task_exec and give the CPU back with task_sleep. */
#ifndef TASK_H
#define TASK_H

#include "types.h"

#define TASK_MAX	18

/* the tasks, in the order they run: each has the number of the routine it runs in a fight. The select
   screen and the start-up run their own routines in some of them (select.c, main.c) */
enum {
	TASK_GAME,				/* game_task, or dev_task on a development board */
	TASK_MODE,				/* attract_task, mode_sel_task or fight_task, by the game's state */
	TASK_KEEP,				/* nothing starts it, but the end of a game leaves it running */
	TASK_SCENE,				/* scene_task, movie_task, ending_task, or the attract mode's fight_task */
	TASK_CONT_SEL,			/* cont_sel_task */
	TASK_JUDGE,
	TASK_CMD,
	TASK_PL,
	TASK_PL_POS,
	TASK_PL_BONE,
	TASK_PL_HIT,			/* 10 */
	TASK_CAMERA,
	TASK_VIEW,
	TASK_PL_DRAW,
	TASK_STG,
	TASK_HUD,
	TASK_IO_CHECK,
	TASK_LOAD				/* load_task, or conte_load_task */
} ;

/* task_state() */
#define TASK_FREE	0
#define TASK_SLEEP	1
#define TASK_START	2
#define TASK_HOLD	0x8000		/* set by task_pause */

extern void task_init( void ) ;
extern void task_exec( void ) ;
extern void task_create( void ( *func )( void ), Uint32 no ) ;
extern void task_exit( void ) ;
extern void task_kill( Uint8 no ) ;
extern void task_sleep( Uint32 count ) ;
extern void task_pause( Uint8 no ) ;
extern void task_restart( Uint8 no ) ;
extern Uint32 task_state( Uint32 no ) ;

#endif
