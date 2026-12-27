/* The storyboards (conte.c), the scenes between the fights played by the fighters themselves: the one being
   played, and what it asks of the other modules. conte_data.h has what they are written in. */
#ifndef CONTE_H
#define CONTE_H

#include "types.h"
#include "matrix.h"
#include "view.h"

/* a storyboard being played */
typedef struct CONTE {
	Sint16	step;			/* 0: CNT_ */
	Sint16	no;				/* 2 */
	Sint16	wait;			/* 4: frames */
	Sint16	*pc;			/* 8: the next instruction, a word at a time */
	Sint16	*loop;			/* c: where CN_LOOP goes */
} CONTE;

#define CNT_INIT		( -1 )
#define CNT_END			0
#define CNT_RUN			1
#define CNT_WAIT		2
#define CNT_KEY			3		/* until the test switch */

#define CONTE_LOG_MAX	512

/* the work, in its order. conte.c includes this header before the others that name some of it */
extern Sint32 conte_vsync ;			/* CN_VSYNC's, less one; not read */
extern Sint16 unk_0C2426F8 ;		/* set, never read */
extern CONTE conte ;
extern Sint8 chr_load_req[4] ;		/* for conte_load_task: data slots to load, */
extern Sint8 stg_load_req[2] ;		/* a stage's, */
extern Sint8 chr_free_req[4] ;		/* and to free */
extern Sint8 stg_free_req[2] ;
extern Uint8 unk_0C242718[2] ;		/* nothing uses it */
extern Uint8 conte_wait_cmd ;		/* 1 waits for the moves of CN_CMD, else holds */
extern Uint8 conte_hud_off ;
extern struct CMD_PLACE *cmd_place ;	/* command.h's */
extern Uint32 conte_time ;
extern Uint32 conte_cmd_time ;		/* and since CN_CMD */
extern Sint32 unk_0C242728 ;		/* nothing uses it */
extern Uint8 unk_0C24272C ;		/* set, never read */
extern Sint16 conte_chr[2][5] ;		/* team_chr as the storyboard set it */
extern Uint8 stg14_seq ;
extern Uint8 conte_shadow_off ;
extern Uint8 look_set ;			/* a bit for each player that looks at a place, */
extern VECTOR look_pos[2] ;		/* and the places */
extern Uint8 eff_scene ;
extern Uint8 eff_scene2 ;
extern Sint16 cross_time ;
extern Uint8 conte_tex_swap ;
extern Uint8 next_load_on ;			/* the next fight is being loaded */
extern Sint8 conte_next ;			/* the storyboard to go on with, -1 for none */
extern Uint8 conte_stop ;
extern Uint8 story_on ;
extern Uint8 bgm_fade ;				/* the music's volume is on its way */
extern Sint8 bgm_fade_vol ;			/* what it is, */
extern Sint8 bgm_fade_to ;			/* and goes to */
extern Sint16 bgm_fade_now ;		/* in 256ths, */
extern Sint16 bgm_fade_add ;		/* and in a frame */
extern POLY_CUT conte_cut ;		/* the storyboard's own poly_cut, set by CN_POLY_CUT */
extern Uint8 conte_log_num ;
extern Uint32 conte_log[CONTE_LOG_MAX] ;	/* CN_LOG's times; not read */
extern Uint8 conte_wait_load ;
extern Uint8 conte_wait_tag ;
extern Sint32 conte_test_step ;

extern void conte_main( Sint32 no ) ;			/* plays one to its end */
extern void conte_load( Sint32 no ) ;			/* the fighters and the stage it begins with */
extern void conte_test_task( void ) ;

#endif
