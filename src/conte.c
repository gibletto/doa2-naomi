/* The storyboards: the scenes between the fights, played by the fighters themselves. conte_main plays
   one, an instruction at a time; conte_test_task picks one by its number. */
#include "types.h"
#include "matrix.h"
#include "sega.h"
#include "chr_id.h"
#include "conte.h"
#include "conte_data.h"
#include "task.h"
#include "key.h"
#include "player.h"
#include "system.h"
#include "sound.h"
#include "command.h"
#include "camera.h"
#include "hitmap.h"
#include "partner.h"
#include "plwork.h"
#include "motion.h"
#include "pllook.h"
#include "plmain.h"
#include "plpos.h"
#include "plhit.h"
#include "judge.h"
#include "fight.h"
#include "stg.h"
#include "gamenow.h"
#include "stg_id.h"
#include "announce.h"
#include "game.h"
#include "continue.h"
#include "hud.h"
#include "skintone.h"
#include "ending.h"
#include "light.h"
#include "chr_load.h"
#include "pldraw.h"
#include "plmorph.h"
#include "screen.h"
#include "cmdplace.h"
#include "stgnow.h"
#include "team.h"
#include "view.h"

/* these two are called with no prototypes: their own take smaller numbers, and partner_slot gives a Uint8 */
extern Sint32 partner_slot() ;			/* game.c */
extern Sint32 scene_costume_get() ;		/* fight.c */


/* the instruction's next number, and one it doesn't use */
#define ARG( c )		( *( c )->pc ++ )
#define ARG_SKIP( c )	( c )->pc ++

#define CONTE_LOG_CLR	100			/* how many of conte_log are cleared */

#pragma inline( conte_wait_main, conte_key_ck )
#pragma inline( conte_wait, conte_restart, conte_loop_start, conte_loop, conte_wait_cmd_set, conte_time_reset )
#pragma inline( conte_wait_time, conte_unk_08, conte_wait_key, conte_cpu_wait_set, conte_wait_load_set )
#pragma inline( conte_nop, conte_voice_load, conte_voice_free, conte_next_load, conte_ext_load, conte_step_set )
#pragma inline( conte_entry, conte_slot, conte_life, conte_show, conte_life_dec, conte_judge, conte_round_time, conte_move )
#pragma inline( conte_cmd, conte_hold, conte_vsync_set, conte_se, conte_hud_off_set, conte_camera_scene, conte_mode )
#pragma inline( conte_partner_leave, conte_stg14, conte_shadow_off_set, conte_fade, conte_face_one, conte_light, conte_light_part )
#pragma inline( conte_face, conte_log_set, conte_unk_65, conte_fight_set, conte_announce, conte_color, conte_stg_bit )
#pragma inline( conte_tex_swap_set, conte_fly, conte_tone, conte_scene, conte_stg_part, conte_gaze, conte_shake )
#pragma inline( conte_mono, conte_scene_fight, conte_poly_cut )

/****************************************************************/
/*			Work												*/
/****************************************************************/
Sint32 conte_vsync ;
Sint16 unk_0C2426F8 ;
CONTE conte ;
Sint8 chr_load_req[4] ;
Sint8 stg_load_req[2] ;
Sint8 chr_free_req[4] ;
Sint8 stg_free_req[2] ;
Uint8 unk_0C242718[2] ;			/* nothing uses it */
Uint8 conte_wait_cmd ;
Uint8 conte_hud_off ;
CMD_PLACE *cmd_place ;
Uint32 conte_time ;
Uint32 conte_cmd_time ;
Sint32 unk_0C242728 ;			/* nothing uses it */
Uint8 unk_0C24272C ;
Sint16 conte_chr[2][5] ;
Uint8 stg14_seq ;
Uint8 conte_shadow_off ;
Uint8 look_set ;
VECTOR look_pos[2] ;
Uint8 eff_scene ;
Uint8 eff_scene2 ;
Sint16 cross_time ;
Uint8 conte_tex_swap ;
Uint8 next_load_on ;
Sint8 conte_next ;
Uint8 conte_stop ;
Uint8 story_on ;
Uint8 bgm_fade ;
Sint8 bgm_fade_vol ;
Sint8 bgm_fade_to ;
Sint16 bgm_fade_now ;
Sint16 bgm_fade_add ;
POLY_CUT conte_cut ;
Uint8 conte_log_num ;
Uint32 conte_log[CONTE_LOG_MAX] ;
Uint8 conte_wait_load ;
Uint8 conte_wait_tag ;
Sint32 conte_test_step ;

void conte_wait_main( CONTE *c ) ;
void conte_init( CONTE *c ) ;
void conte_run( CONTE *c ) ;
void conte_nothing( void ) ;
void conte_key_ck( CONTE *c ) ;
void conte_load_end( void ) ;
void conte_frame( CONTE *c ) ;
void conte_wait( CONTE *c ) ;
void conte_restart( CONTE *c ) ;
void conte_loop_start( CONTE *c ) ;
void conte_loop( CONTE *c ) ;
void conte_end( CONTE *c ) ;
void conte_wait_cmd_set( CONTE *c ) ;
void conte_time_reset( CONTE *c ) ;
void conte_wait_time( CONTE *c ) ;
void conte_wait_key( CONTE *c ) ;
void conte_unk_08( CONTE *c ) ;
void conte_cpu_wait_set( CONTE *c ) ;
void conte_wait_load_set( CONTE *c ) ;
void conte_task_start( CONTE *c ) ;
void conte_task_kill( CONTE *c ) ;
void conte_task_pause( CONTE *c ) ;
void conte_task_restart( CONTE *c ) ;
void conte_hud( CONTE *c ) ;
void conte_load_wait( CONTE *c ) ;
void conte_load_start( CONTE *c ) ;
void conte_nop( CONTE *c ) ;
void conte_sound( CONTE *c ) ;
void conte_voice_load( CONTE *c ) ;
void conte_voice_free( CONTE *c ) ;
void conte_file_load( CONTE *c ) ;
void conte_file_load_alone( CONTE *c ) ;
void conte_voice_set( CONTE *c ) ;
void conte_next_load( CONTE *c ) ;
void conte_talk_load( CONTE *c ) ;
void conte_ext_load( CONTE *c ) ;
void conte_game_init( CONTE *c ) ;
void conte_pl_init( CONTE *c ) ;
void conte_pl_place( CONTE *c ) ;
void conte_step_set( CONTE *c ) ;
void conte_pl_reset( CONTE *c ) ;
void conte_chr_set( CONTE *c ) ;
void conte_entry( CONTE *c ) ;
void conte_slot( CONTE *c ) ;
void conte_life( CONTE *c ) ;
void conte_show( CONTE *c ) ;
void conte_life_dec( CONTE *c ) ;
void conte_judge( CONTE *c ) ;
void conte_round_time( CONTE *c ) ;
void conte_move( CONTE *c ) ;
void conte_team( CONTE *c ) ;
void conte_change_slot( CONTE *c ) ;
void conte_team_set( CONTE *c ) ;
void conte_change( CONTE *c ) ;
void conte_cmd( CONTE *c ) ;
void conte_hold( CONTE *c ) ;
void conte_vsync_set( CONTE *c ) ;
void conte_se( CONTE *c ) ;
void conte_camera( CONTE *c ) ;
void conte_hud_off_set( CONTE *c ) ;
void conte_camera_scene( CONTE *c ) ;
void conte_mode( CONTE *c ) ;
void conte_partner_leave( CONTE *c ) ;
void conte_stg14( CONTE *c ) ;
void conte_look_set( CONTE *c ) ;
void conte_shadow_off_set( CONTE *c ) ;
void conte_fade( CONTE *c ) ;
void conte_face_one( CONTE *c ) ;
void conte_hand( CONTE *c ) ;
void conte_light( CONTE *c ) ;
void conte_light_part( CONTE *c ) ;
void conte_face( CONTE *c ) ;
void conte_sprite( CONTE *c ) ;
void conte_log_set( CONTE *c ) ;
void conte_unk_65( CONTE *c ) ;
void conte_fight_set( CONTE *c ) ;
void conte_announce( CONTE *c ) ;
void conte_color( CONTE *c ) ;
void conte_stg_bit( CONTE *c ) ;
void conte_tex_swap_set( CONTE *c ) ;
void conte_fly( CONTE *c ) ;
void conte_tone( CONTE *c ) ;
void conte_scene( CONTE *c ) ;
void conte_volume( CONTE *c ) ;
void conte_stg_part( CONTE *c ) ;
void conte_gaze( CONTE *c ) ;
void conte_shake( CONTE *c ) ;
void conte_mono( CONTE *c ) ;
void conte_scene_fight( CONTE *c ) ;
void conte_poly_cut( CONTE *c ) ;
void conte_load_task( void ) ;
void conte_test_init( void ) ;
Sint32 conte_test_sel( Sint32 *no ) ;

/* does nothing, and nothing calls it */
void conte_dummy( void )
{
}

/****************************************************************/
/*			The task											*/
/****************************************************************/
void conte_main( Sint32 no )
{
	CONTE *c = &conte ;
	Sint32 i, run ;

	run = 1 ;
	c->step = CNT_INIT ;
	c->no = no ;
	scene_now = no ;
	conte_on = 1 ;
	conte_busy = 1 ;
	conte_log_num = 0 ;
	for( i = 0 ; i < CONTE_LOG_CLR ; i ++ ) conte_log[i] = 0 ;
	camera_shake_set( camera_no(), SHAKE_OFF ) ;
	do {
		task_sleep( 1 ) ;
		conte_time ++ ;
		conte_cmd_time ++ ;
		if( conte_stop ) {
			conte_stop = 0 ;
			c->step = CNT_END ;
			load_cancel() ;
			task_kill( TASK_LOAD ) ;
			conte_task_pause( c ) ;
			run = 0 ;
			continue ;
		}
		switch( c->step ) {
		case CNT_INIT :
			conte_init( c ) ;
			break ;
		case CNT_RUN :
			conte_run( c ) ;
			break ;
		case CNT_WAIT :
			conte_wait_main( c ) ;
			break ;
		case CNT_END :
			task_kill( TASK_LOAD ) ;
			run = 0 ;
			continue ;
		case CNT_KEY :
			conte_key_ck( c ) ;
			break ;
		}
		conte_frame( c ) ;
	} while( run == 1 ) ;
	screen_reset() ;
	light_conte_end() ;
	conte_busy = 0 ;
	conte_fight = 0 ;
	spr_movie_free() ;
	conte_tex_swap = 0 ;
	tone_scene_end() ;
	mono_on = 0 ;
}

/* nothing to do as it waits: conte_frame counts */
void conte_wait_main( CONTE *c )
{
}

/* the work as a storyboard begins */
void conte_init( CONTE *c )
{
	Sint32 i ;

	c->step = CNT_RUN ;
	conte_wait_cmd = 0 ;
	c->pc = ( Sint16 * )conte_tbl[c->no] ;
	c->wait = 0 ;
	for( i = 0 ; i < 4 ; i ++ ) {
		chr_load_req[i] = -1 ;
		chr_free_req[i] = -1 ;
	}
	for( i = 0 ; i < 2 ; i ++ ) {
		stg_load_req[i] = -1 ;
		stg_free_req[i] = -1 ;
	}
	task_create( conte_load_task, TASK_LOAD ) ;
	conte_time = 0 ;
	unk_0C24272C = 0 ;
	conte_vsync = 0 ;
	look_set = 0 ;
	conte_shadow_off = 0 ;
	eff_scene = EFF_NONE ;
	eff_scene2 = 0 ;
	cross_time = 0 ;
	next_load_on = 0 ;
	conte_next = 0 ;
	conte_stop = 0 ;
	conte_tex_swap = 0 ;
	light_conte_init() ;
	bgm_fade = 0 ;
	bgm_fade_vol = backup[0].bgm_vol ;
	bgm_fade_now = bgm_fade_vol << 8 ;
	bgm_fade_add = 0 ;
	bgm_fade_to = 0 ;
	conte_wait_load = 0 ;
	conte_wait_tag = 0 ;
	conte_cut.bust = 0 ;
	conte_cut.face = 0 ;
	conte_cut.mouth = 0 ;
	conte_cut.hand = 0 ;
}

/* the instructions, up to one that waits */
void conte_run( CONTE *c )
{
	while( c->step == CNT_RUN ) {
		switch( ARG( c ) ) {
		case CN_WAIT :			conte_wait( c ) ; break ;
		case CN_RESTART :		conte_restart( c ) ; break ;
		case CN_LOOP_START :	conte_loop_start( c ) ; break ;
		case CN_LOOP :			conte_loop( c ) ; break ;
		case CN_END :			conte_end( c ) ; break ;
		case CN_WAIT_CMD :		conte_wait_cmd_set( c ) ; break ;
		case CN_TIME_RESET :	conte_time_reset( c ) ; break ;
		case CN_WAIT_TIME :		conte_wait_time( c ) ; break ;
		case CN_WAIT_KEY :		conte_wait_key( c ) ; break ;
		case CN_UNK_08 :		conte_unk_08( c ) ; break ;
		case CN_CPU_WAIT :		conte_cpu_wait_set( c ) ; break ;
		case CN_WAIT_LOAD :		conte_wait_load_set( c ) ; break ;
		case CN_TASK_START :	conte_task_start( c ) ; break ;
		case CN_TASK_KILL :		conte_task_kill( c ) ; break ;
		case CN_TASK_PAUSE :	conte_task_pause( c ) ; break ;
		case CN_TASK_RESTART :	conte_task_restart( c ) ; break ;
		case CN_HUD :			conte_hud( c ) ; break ;
		case CN_LOAD_WAIT :		conte_load_wait( c ) ; break ;
		case CN_LOAD_START :	conte_load_start( c ) ; break ;
		case CN_NOP :			conte_nop( c ) ; break ;
		case CN_SOUND :			conte_sound( c ) ; break ;
		case CN_VOICE_LOAD :	conte_voice_load( c ) ; break ;
		case CN_VOICE_FREE :	conte_voice_free( c ) ; break ;
		case CN_LOAD :			conte_file_load( c ) ; break ;
		case CN_LOAD_ALONE :	conte_file_load_alone( c ) ; break ;
		case CN_VOICE_SET :		conte_voice_set( c ) ; break ;
		case CN_NEXT_LOAD :		conte_next_load( c ) ; break ;
		case CN_TALK_LOAD :		conte_talk_load( c ) ; break ;
		case CN_EXT_LOAD :		conte_ext_load( c ) ; break ;
		case CN_INIT :			conte_game_init( c ) ; break ;
		case CN_PL_INIT :		conte_pl_init( c ) ; break ;
		case CN_PL_PLACE :		conte_pl_place( c ) ; break ;
		case CN_STEP :			conte_step_set( c ) ; break ;
		case CN_PL_RESET :		conte_pl_reset( c ) ; break ;
		case CN_CHR :			conte_chr_set( c ) ; break ;
		case CN_ENTRY :			conte_entry( c ) ; break ;
		case CN_SLOT :			conte_slot( c ) ; break ;
		case CN_LIFE :			conte_life( c ) ; break ;
		case CN_SHOW :			conte_show( c ) ; break ;
		case CN_LIFE_DEC :		conte_life_dec( c ) ; break ;
		case CN_JUDGE :			conte_judge( c ) ; break ;
		case CN_ROUND_TIME :	conte_round_time( c ) ; break ;
		case CN_MOVE :			conte_move( c ) ; break ;
		case CN_TEAM :			conte_team( c ) ; break ;
		case CN_CHANGE_SLOT :	conte_change_slot( c ) ; break ;
		case CN_TEAM_SET :		conte_team_set( c ) ; break ;
		case CN_CHANGE :		conte_change( c ) ; break ;
		case CN_CMD :			conte_cmd( c ) ; break ;
		case CN_HOLD :			conte_hold( c ) ; break ;
		case CN_VSYNC :			conte_vsync_set( c ) ; break ;
		case CN_SE :			conte_se( c ) ; break ;
		case CN_CAMERA :		conte_camera( c ) ; break ;
		case CN_HUD_OFF :		conte_hud_off_set( c ) ; break ;
		case CN_CAMERA_SCENE :	conte_camera_scene( c ) ; break ;
		case CN_MODE :			conte_mode( c ) ; break ;
		case CN_PARTNER_LEAVE :	conte_partner_leave( c ) ; break ;
		case CN_STG14 :		conte_stg14( c ) ; break ;
		case CN_LOOK :			conte_look_set( c ) ; break ;
		case CN_SHADOW_OFF :		conte_shadow_off_set( c ) ; break ;
		case CN_FADE :			conte_fade( c ) ; break ;
		case CN_FACE_ONE :		conte_face_one( c ) ; break ;
		case CN_HAND :			conte_hand( c ) ; break ;
		case CN_LIGHT :			conte_light( c ) ; break ;
		case CN_LIGHT_PART :	conte_light_part( c ) ; break ;
		case CN_FACE :			conte_face( c ) ; break ;
		case CN_SPRITE :		conte_sprite( c ) ; break ;
		case CN_LOG :			conte_log_set( c ) ; break ;
		case CN_UNK_65 :		conte_unk_65( c ) ; break ;
		case CN_FIGHT :		conte_fight_set( c ) ; break ;
		case CN_ANNOUNCE :		conte_announce( c ) ; break ;
		case CN_COLOR :			conte_color( c ) ; break ;
		case CN_STG_BIT :		conte_stg_bit( c ) ; break ;
		case CN_TEX_SWAP :		conte_tex_swap_set( c ) ; break ;
		case CN_FLY :			conte_fly( c ) ; break ;
		case CN_TONE :			conte_tone( c ) ; break ;
		case CN_SCENE :			conte_scene( c ) ; break ;
		case CN_VOLUME :		conte_volume( c ) ; break ;
		case CN_STG_PART :		conte_stg_part( c ) ; break ;
		case CN_GAZE :			conte_gaze( c ) ; break ;
		case CN_SHAKE :			conte_shake( c ) ; break ;
		case CN_MONO :		conte_mono( c ) ; break ;
		case CN_SCENE_FIGHT :		conte_scene_fight( c ) ; break ;
		case CN_POLY_CUT :		conte_poly_cut( c ) ; break ;
		}
	}
}

/* not used */
void conte_nothing( void )
{
}

/* the test switch lets it go on */
void conte_key_ck( CONTE *c )
{
	if( sys_key.trg & SYS_TEST ) c->step = CNT_RUN ;
}

/* the end of the loading task, not used */
void conte_load_end( void )
{
	if( conte_wait_cmd == 0 ) {
		task_kill( TASK_LOAD ) ;
		task_exit() ;
	}
}

/* what it waits for, and the music's volume */
void conte_frame( CONTE *c )
{
	Sint8 old ;
	TAG_WORK *p ;

	if( conte_wait_load != 0 ) {
		if( load.run != 1 ) {
			c->wait = 0 ;
			c->step = CNT_RUN ;
			conte_wait_load = 0 ;
		}
	}
	else if( conte_wait_tag != 0 ) {
		p = &tag_work ;
		if( p->state == 0 && p->on == 0 ) {
			c->wait = 0 ;
			c->step = CNT_RUN ;
			conte_wait_tag = 0 ;
		}
	}
	else {
		if( cmd_place == ( CMD_PLACE * )-1 ) {
			if( conte_wait_cmd == 1 ) conte_wait_cmd = 0 ;
		}
		if( conte_wait_cmd == 0 && c->step != CNT_END ) {
			if( c->wait != 0 ) c->wait -- ;
			if( c->wait == 0 ) c->step = CNT_RUN ;
		}
		if( bgm_fade != 0 ) {
			old = bgm_fade_vol ;
			bgm_fade_now += bgm_fade_add ;
			if( bgm_fade_add < 0 ) {
				if( bgm_fade_to <= bgm_fade_now / 256 ) bgm_fade_vol = bgm_fade_now / 256 ;
				else {
					bgm_fade_vol = bgm_fade_to ;
					bgm_fade = 0 ;
				}
			}
			else {
				if( bgm_fade_to >= bgm_fade_now / 256 ) bgm_fade_vol = bgm_fade_now / 256 ;
				else {
					bgm_fade_vol = bgm_fade_to ;
					bgm_fade = 0 ;
				}
			}
			if( old != bgm_fade_vol ) nlsndSystemControl( BANK_BGM, SND_SONG_VOLUME_BIAS, bgm_fade_vol ) ;
		}
	}
}


/****************************************************************/
/*			The flow											*/
/****************************************************************/
void conte_wait( CONTE *c )
{
	c->wait = ARG( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	c->step = CNT_WAIT ;
}

void conte_restart( CONTE *c )
{
	c->pc = ( Sint16 * )conte_tbl[c->no] ;
}

/* pc is never set, so it would go on from anywhere: no storyboard uses it */
void conte_loop_start( CONTE *c )
{
	Sint16 *pc ;

	c->pc = ( Sint16 * )conte_tbl[c->no] ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	c->loop = c->pc ;
	c->pc = pc ;
}

void conte_loop( CONTE *c )
{
	c->pc = c->loop ;
}

void conte_end( CONTE *c )
{
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	conte_next = -1 ;
	if( story_on ) scene_next_ck() ;
	if( conte_next >= 0 ) {
		c->no = conte_next ;
		scene_now = conte_next ;
		scene_files_load( conte_next ) ;
		c->pc = ( Sint16 * )conte_tbl[conte_next] ;
		conte_init( c ) ;
		conte_next = 0 ;
	}
	else {
		conte_next = 0 ;
		c->step = CNT_END ;
	}
}

void conte_wait_cmd_set( CONTE *c )
{
	conte_wait_cmd = ARG( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	c->step = CNT_WAIT ;
}

void conte_time_reset( CONTE *c )
{
	conte_time = 0 ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
}

/* at least a frame, if it is late */
void conte_wait_time( CONTE *c )
{
	Sint32 time ;

	time = ARG( c ) ;
	if( time <= conte_time ) time = 1 ;
	else time = time - conte_time ;
	c->wait = time ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	c->step = CNT_WAIT ;
}

void conte_wait_key( CONTE *c )
{
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	c->step = CNT_RUN ;
	while( ( key[2].trg & KEY_SERVICE ) == 0 ) task_sleep( 1 ) ;
}

void conte_unk_08( CONTE *c )
{
	unk_0C24272C = ARG( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
}

/* whether the frame loop waits for the CPU's count */
void conte_cpu_wait_set( CONTE *c )
{
	cpu_wait = ARG( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
}

void conte_wait_load_set( CONTE *c )
{
	Sint16 kind ;

	kind = ARG( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	if( kind == CNW_LOAD ) {
		conte_wait_load = 1 ;
		c->step = CNT_WAIT ;
	}
	else if( tag_work.state != 0 || tag_work.on != 0 ) {
		conte_wait_tag = 1 ;
		c->step = CNT_WAIT ;
	}
}


/****************************************************************/
/*			Tasks and files										*/
/****************************************************************/
void conte_task_start( CONTE *c )
{
	task_create( view_task, TASK_VIEW ) ;
	task_create( judge_task, TASK_JUDGE ) ;
	task_create( cmd_task, TASK_CMD ) ;
	task_create( pl_task, TASK_PL ) ;
	task_create( pl_pos_task, TASK_PL_POS ) ;
	task_create( pl_bone_task, TASK_PL_BONE ) ;
	task_create( pl_hit_task, TASK_PL_HIT ) ;
	task_create( camera_task, TASK_CAMERA ) ;
	task_create( pl_draw_task, TASK_PL_DRAW ) ;
	task_create( stg_task, TASK_STG ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
}

void conte_task_kill( CONTE *c )
{
	task_kill( TASK_VIEW ) ;
	task_kill( TASK_JUDGE ) ;
	task_kill( TASK_CMD ) ;
	task_kill( TASK_PL ) ;
	task_kill( TASK_PL_POS ) ;
	task_kill( TASK_PL_BONE ) ;
	task_kill( TASK_PL_HIT ) ;
	task_kill( TASK_CAMERA ) ;
	task_kill( TASK_PL_DRAW ) ;
	task_kill( TASK_STG ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	nlSetBackColor( 0, 0, 0 ) ;
}

void conte_task_pause( CONTE *c )
{
	task_pause( TASK_VIEW ) ;
	task_pause( TASK_JUDGE ) ;
	task_pause( TASK_CMD ) ;
	task_pause( TASK_PL ) ;
	task_pause( TASK_PL_POS ) ;
	task_pause( TASK_PL_BONE ) ;
	task_pause( TASK_PL_HIT ) ;
	task_pause( TASK_CAMERA ) ;
	task_pause( TASK_PL_DRAW ) ;
	task_pause( TASK_STG ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
}

void conte_task_restart( CONTE *c )
{
	task_restart( TASK_VIEW ) ;
	task_restart( TASK_JUDGE ) ;
	task_restart( TASK_CMD ) ;
	task_restart( TASK_PL ) ;
	task_restart( TASK_PL_POS ) ;
	task_restart( TASK_PL_BONE ) ;
	task_restart( TASK_PL_HIT ) ;
	task_restart( TASK_CAMERA ) ;
	task_restart( TASK_PL_DRAW ) ;
	task_restart( TASK_STG ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
}

void conte_hud( CONTE *c )
{
	Sint16 end ;

	end = ARG( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	if( end == 0 ) task_create( hud_task, TASK_HUD ) ;
	else {
		task_kill( TASK_VIEW ) ;
		task_kill( TASK_JUDGE ) ;
		task_kill( TASK_CMD ) ;
		task_kill( TASK_PL ) ;
		task_kill( TASK_PL_POS ) ;
		task_kill( TASK_PL_BONE ) ;
		task_kill( TASK_PL_HIT ) ;
		task_kill( TASK_CAMERA ) ;
		task_kill( TASK_PL_DRAW ) ;
		task_kill( TASK_STG ) ;
	}
}

/* the four fighters: a side's first, the other's, then their partners */
#define FIGHTER_LOAD( no, pl, n, a ) \
	team_chr[pl][n] = a >> 8 ; \
	team_costume[pl][n] = a & 0xFF ; \
	load_chr_req( no, 1, pl, team_chr[pl][n], team_costume[pl][n] )

void conte_load_wait( CONTE *c )
{
	Sint16 kind, no, what ;

	kind = ARG( c ) ;
	no = ARG( c ) ;
	what = ARG( c ) ;
	if( kind == CNL_CHR ) {
		if( no == 0 ) { FIGHTER_LOAD( 0, 0, 0, what ) ; }
		else if( no == 1 ) { FIGHTER_LOAD( 0, 1, 0, what ) ; }
		else if( no == 2 ) { FIGHTER_LOAD( 1, 0, 1, what ) ; }
		else { FIGHTER_LOAD( 1, 1, 1, what ) ; }
	}
	else {
		stg_no[no] = what ;
		load_stg_req( no, what ) ;
	}
	load_wait() ;
	load_start( 1 ) ;
}

void conte_load_start( CONTE *c )
{
	Sint16 kind, no, what ;

	kind = ARG( c ) ;
	no = ARG( c ) ;
	what = ARG( c ) ;
	if( kind == CNL_CHR ) {
		if( no == 0 ) { FIGHTER_LOAD( 0, 0, 0, what ) ; }
		else if( no == 1 ) { FIGHTER_LOAD( 0, 1, 0, what ) ; }
		else if( no == 2 ) { FIGHTER_LOAD( 1, 0, 1, what ) ; }
		else { FIGHTER_LOAD( 1, 1, 1, what ) ; }
	}
	else {
		stg_no[no] = what ;
		load_stg_req( no, what ) ;
	}
	load_start( 0 ) ;
}

void conte_nop( CONTE *c )
{
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
}

void conte_sound( CONTE *c )
{
	Sint16 no, kind ;

	no = ARG( c ) ;
	if( no == CNS_NEXT ) no = opp_bgm_get() ;
	kind = ARG( c ) ;
	ARG_SKIP( c ) ;
	if( kind == CNS_SE ) snd_req_set( no ) ;
	else if( kind == CNS_BGM_LOAD ) {
		snd_stop( SND_STOP_BGM ) ;
		bgm_load( no ) ;
		bgm_ready = 1 ;
	}
	else if( kind == CNS_BGM ) {
		bgm_play( no ) ;
		bgm_ready = 0 ;
		if( no == 17 ) nlsndSystemControl( BANK_BGM, SND_SONG_VOLUME_BIAS, 0 ) ;
	}
	else snd_stop( SND_STOP_BGM ) ;
}

void conte_voice_load( CONTE *c )
{
	Sint16 chr ;

	chr = ARG( c ) ;
	snd_voice_load( chr, 0 ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
}

void conte_voice_free( CONTE *c )
{
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	snd_voice_free_all() ;
}

/* a side's next fighter, the next stage or a movie's sprites */
void conte_file_load( CONTE *c )
{
	Sint16 kind, pl, what, slot ;
	Sint8 chr, costume ;

	kind = ARG( c ) ;
	if( kind == CNL_CHR ) {
		pl = ARG( c ) ;
		what = ARG( c ) ;
		chr = what >> 8 ;
		costume = what ;
		if( pl == 0 ) {
			if( pl_info[0].slot == 0 ) slot = 2 ;
			else slot = 0 ;
		}
		else {
			if( pl_info[1].slot == 1 ) slot = 3 ;
			else slot = 1 ;
		}
		if( chr == CNC_PL || chr == CNC_OPP ) team_chr[pl][slot >> 1] = scene_chr_get( chr, stage_cnt ) ;
		else team_chr[pl][slot >> 1] = chr ;
		if( costume == CNC_COS_PL || costume == CNC_COS_OPP || costume == CNC_COS_ANY || costume == CNC_COS_OTHER )
			team_costume[pl][slot >> 1] = scene_costume_get( chr, costume, stage_cnt ) ;
		else team_costume[pl][slot >> 1] = costume ;
		load_chr_req( slot, 1, pl, team_chr[pl][slot >> 1], team_costume[pl][slot >> 1] ) ;
	}
	else if( kind == CNL_STG ) {
		what = ARG( c ) ;
		ARG_SKIP( c ) ;
		if( stg_bank == 0 ) slot = 1 ;
		else slot = 0 ;
		stg_no[slot] = what ;
		load_stg_req( slot, what ) ;
	}
	else {
		what = ARG( c ) ;
		ARG_SKIP( c ) ;
		spr_movie_load( what ) ;
		return ;
	}
	load_start( 0 ) ;
}

void conte_file_load_alone( CONTE *c )
{
	Sint16 kind, pl, what, slot ;
	Sint8 chr, costume ;

	kind = ARG( c ) ;
	if( kind == CNL_CHR ) {
		pl = ARG( c ) ;
		what = ARG( c ) ;
		chr = what >> 8 ;
		costume = what ;
		if( pl == 0 ) {
			if( pl_info[0].slot == 0 ) slot = 2 ;
			else slot = 0 ;
		}
		else {
			if( pl_info[1].slot == 1 ) slot = 3 ;
			else slot = 1 ;
		}
		if( chr == CNC_PL || chr == CNC_OPP ) team_chr[pl][slot >> 1] = scene_chr_get( chr, stage_cnt ) ;
		else team_chr[pl][slot >> 1] = chr ;
		if( costume == CNC_COS_PL || costume == CNC_COS_OPP || costume == CNC_COS_ANY || costume == CNC_COS_OTHER )
			team_costume[pl][slot >> 1] = scene_costume_get( chr, costume, stage_cnt ) ;
		else team_costume[pl][slot >> 1] = costume ;
		load_chr_req( slot, 0, pl, team_chr[pl][slot >> 1], team_costume[pl][slot >> 1] ) ;
	}
	else if( kind == CNL_STG ) {
		what = ARG( c ) ;
		ARG_SKIP( c ) ;
		if( stg_bank == 0 ) slot = 1 ;
		else slot = 0 ;
		stg_no[slot] = what ;
		load_stg_req( slot, what ) ;
	}
	else {
		what = ARG( c ) ;
		ARG_SKIP( c ) ;
		spr_movie_load( what ) ;
		return ;
	}
	load_start( 0 ) ;
}

void conte_voice_set( CONTE *c )
{
	Sint16 now, pl, no, no2 ;

	now = ARG( c ) ;
	pl = ARG( c ) ;
	ARG_SKIP( c ) ;
	if( pl != PL_MAX ) {
		if( now != 0 ) no = pl_info[pl].slot ;
		else if( pl == 0 ) {
			if( pl_info[0].slot == 0 ) no = 2 ;
			else no = 0 ;
		}
		else {
			if( pl_info[1].slot == 1 ) no = 3 ;
			else no = 1 ;
		}
		chr_voice_load( no ) ;
	}
	else {
		if( now != 0 ) {
			no = pl_info[0].slot ;
			no2 = pl_info[1].slot ;
		}
		else {
			if( pl_info[0].slot == 0 ) no = 2 ;
			else no = 0 ;
			if( pl_info[1].slot == 1 ) no2 = 3 ;
			else no2 = 1 ;
		}
		if( no < no2 ) {
			chr_voice_load( no ) ;
			chr_voice_load( no2 ) ;
		}
		else {
			chr_voice_load( no2 ) ;
			chr_voice_load( no ) ;
		}
	}
}

void conte_next_load( CONTE *c )
{
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	next_load_on = 1 ;
	scene_load_ck() ;
	next_load_on = 0 ;
}

void conte_talk_load( CONTE *c )
{
	Sint16 no ;
	Sint32 chr, chr2 ;

	no = ARG( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	if( no != -1 ) snd_talk_load( no ) ;
	else {
		chr = scene_chr_get( CNC_PL, stage_cnt ) ;
		chr2 = scene_chr_get( CNC_OPP, stage_cnt ) ;
		snd_voice_load( chr2, 0 ) ;
		snd_voice_load( chr, 1 ) ;
	}
}

void conte_ext_load( CONTE *c )
{
	Sint16 no ;

	no = ARG( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	snd_stop( SND_STOP_BGM ) ;
	snd_ext_free() ;
	if( no == 0 ) snd_ext_load( "c:/doa2/bin/dangset.bin" ) ;
	else if( no == 1 ) snd_ext_load( "c:/doa2/bin/water.bin" ) ;
	else snd_ext_load( "c:/doa2/bin/brrizard.bin" ) ;
}


/****************************************************************/
/*			The players											*/
/****************************************************************/
void conte_game_init( CONTE *c )
{
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	all_clear = 0 ;
	game_end = 0 ;
	camera_start() ;
	win_need = 2 ;
	life_dec[0] = 1 ;
	life_dec[1] = 1 ;
	cont_on = 0 ;
	match_ready = 1 ;
	round_start = 0 ;
	life_max[0] = 320 ;
	life_max[1] = 320 ;
	time_left = time_full ;
	time_frac = 0 ;
	move_foot[0] = 1 ;
	move_foot[1] = 1 ;
	cmd_place = NULL ;
}

void conte_pl_init( CONTE *c )
{
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	start_place_set( 0 ) ;
	pl_round_init() ;
	tag_life[0][0] = life_max[0] ;
	tag_life[0][1] = life_max[0] ;
	tag_life[1][0] = life_max[1] ;
	tag_life[1][1] = life_max[1] ;
	pl_start_main() ;
	pl_info[0].win = 0 ;
	pl_info[1].win = 0 ;
}

void conte_pl_place( CONTE *c )
{
	Sint16 pl, no ;

	pl = ARG( c ) ;
	no = ARG( c ) ;
	ARG_SKIP( c ) ;
	pl_info[pl].x = conte_place[no].x ;
	pl_info[pl].z = conte_place[no].z ;
	pl_info[pl].y = floor_y( pl_info[pl].x, pl_info[pl].z ) ;
	pl_info[pl].ang = conte_place[no].ang ;
	pl_info[pl].move_ang = conte_place[no].move_ang ;
	pl_info[pl].dir = conte_place[no].dir ;
}

void conte_step_set( CONTE *c )
{
	fight_stat = ARG( c ) ;
	if( fight_stat == FS_PLAY ) {
		match_ready = 0 ;
		round_start = 1 ;
		round_no = 0 ;
		round_num = 0 ;
	}
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
}

void conte_pl_reset( CONTE *c )
{
	PL_INFO *p ;

	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	pl_info[0].x = -1.0F ;
	pl_info[0].y = 1.0F ;
	pl_info[0].z = 0.0F ;
	pl_info[0].ang = 0 ;
	pl_info[0].move_ang = 0 ;
	pl_info[0].dir = 0 ;
	pl_info[1].x = 1.0F ;
	pl_info[1].y = 1.0F ;
	pl_info[1].z = 0.0F ;
	pl_info[1].ang = 0x8000 ;
	pl_info[1].move_ang = 0x8000 ;
	pl_info[1].dir = 0x8000 ;
	for( p = &pl_info[0] ; p <= &pl_info[1] ; p ++ ) {
		p->motion = 0 ;
		p->move_stat = MV_PLAY ;
		p->hold_no = 0 ;
		p->speed = 1.0F ;
		p->move = 0 ;
		p->move_from = 0 ;
		p->move_next = 0 ;
		p->act = ACT_STAND ;
		p->crouch = 0 ;
		p->face_down = 0 ;
		p->head_down = 0 ;
		p->view_side = 0 ;
		p->att_side = 0 ;
		p->part = PT_START ;
		p->foot = 0 ;
		p->move_new = 0 ;
		p->att_hit = 0 ;
		p->touch = 0 ;
		p->wall_touch = WT_NONE ;
		p->guard = 0 ;
		p->jump_part = JP_START ;
		p->jump_kind = 0 ;
		p->jump_way = JW_FRONT ;
		p->hit_kind = 0 ;
		p->fly = 0 ;
		p->hit_height = 0 ;
		p->free = 0 ;
		p->hold_ok = 0 ;
		p->lying = 0 ;
		p->fall = 0 ;
		p->edge_drop = 0 ;
		p->att_height = 0 ;
		p->wall_part = 0 ;
		p->disp = 1 ;
		p->let_go = 0 ;
		p->turn_on = 0 ;
		p->turn_way = 0 ;
		p->unk_59 = 0 ;
		p->hit = 0 ;
		p->ukemi = 0 ;
		p->fall_done = 0 ;
		p->combo_on = 0 ;
		p->combo = 0 ;
		p->combo_new = 0 ;
		p->free_used = 0 ;
		p->stance = STANCE_NONE ;
	}
	pl_info[0].win = 0 ;
	pl_info[1].win = 0 ;
	pl_start_main() ;
}

void conte_chr_set( CONTE *c )
{
	Sint32 pl ;
	Sint16 chr, costume ;
	Uint8 n ;

	pl = ARG( c ) ;
	chr = ARG( c ) ;
	costume = ARG( c ) ;
	if( chr == CNC_PL || chr == CNC_OPP ) {
		n = pl_info[pl].slot >> 1 ;
		chr = team_chr[pl][n] ;
	}
	if( costume == CNC_COS_PL || costume == CNC_COS_OPP || costume == CNC_COS_ANY ) {
		n = pl_info[pl].slot >> 1 ;
		costume = team_costume[pl][n] ;
	}
	else if( costume == CNC_COS_OTHER ) costume = scene_costume_get( chr, costume, stage_cnt ) ;
	pl_info[pl].chr = chr ;
	pl_info[pl].costume = costume ;
}

void conte_entry( CONTE *c )
{
	Sint32 pl ;

	pl = ARG( c ) ;
	pl_info[pl].entry = ARG( c ) ;
	ARG_SKIP( c ) ;
}

void conte_slot( CONTE *c )
{
	Sint16 kind, slot, pl ;

	kind = ARG( c ) ;
	slot = ARG( c ) ;
	pl = ARG( c ) ;
	if( kind == CNL_CHR ) pl_info[pl].slot = slot ;
	else stg_bank = slot ;
}

void conte_life( CONTE *c )
{
	Sint16 pl, life, n ;

	pl = ARG( c ) ;
	life = ARG( c ) ;
	ARG_SKIP( c ) ;
	n = pl_info[pl].slot >> 1 ;
	pl_info[pl].life = life ;
	tag_life[pl][n] = life ;
}

void conte_show( CONTE *c )
{
	Sint16 pl, on ;

	pl = ARG( c ) ;
	on = ARG( c ) ;
	ARG_SKIP( c ) ;
	if( pl < 2 ) pl_info[pl].disp = on ;
	else stg_disp.on = on ;
}

void conte_life_dec( CONTE *c )
{
	Sint16 pl, dec ;

	pl = ARG( c ) ;
	dec = ARG( c ) ;
	ARG_SKIP( c ) ;
	life_dec[pl] = dec ;
}

void conte_judge( CONTE *c )
{
	rule_off = ARG( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	if( rule_off == 0 ) {
		round_start = 1 ;
		round_over = 0 ;
	}
}

void conte_round_time( CONTE *c )
{
	time_left = ARG( c ) ;
	time_frac = ARG( c ) ;
	ARG_SKIP( c ) ;
}

void conte_move( CONTE *c )
{
	Sint32 pl ;

	cmd_place_end() ;
	pl = ARG( c ) ;
	pl_info[pl].move_next = ARG( c ) ;
	ARG_SKIP( c ) ;
}

void conte_team( CONTE *c )
{
	Sint32 no, chr, costume ;

	no = ARG( c ) ;
	chr = ARG( c ) ;
	costume = ARG( c ) ;
	if( no == 0 ) {
		conte_chr[0][0] = chr ;
		team_chr[0][0] = chr ;
		team_costume[0][0] = costume ;
	}
	else if( no == 1 ) {
		conte_chr[1][0] = chr ;
		team_chr[1][0] = chr ;
		team_costume[1][0] = costume ;
	}
	else if( no == 2 ) {
		conte_chr[0][1] = chr ;
		team_chr[0][1] = chr ;
		team_costume[0][1] = costume ;
	}
	else {
		conte_chr[1][1] = chr ;
		team_chr[1][1] = chr ;
		team_costume[1][1] = costume ;
	}
}

void conte_change_slot( CONTE *c )
{
	Sint16 kind, no, stg ;

	kind = ARG( c ) ;
	no = ARG( c ) ;
	stg = ARG( c ) ;
	if( kind == CNL_CHR ) {
		pl_new = 3 ;
		if( no == 0 ) {
			if( pl_info[0].slot == 0 ) pl_info[0].slot = 2 ;
			else pl_info[0].slot = 0 ;
		}
		else {
			if( pl_info[1].slot == 1 ) pl_info[1].slot = 3 ;
			else pl_info[1].slot = 1 ;
		}
	}
	else if( no != -1 ) {
		stg_bank ^= 1 ;
		stg_reload = 1 ;
		stg_hit_set() ;
	}
	else if( stg == stg_no[stg_bank] ) return ;
	else {
		stg_bank ^= 1 ;
		stg_reload = 1 ;
		stg_hit_set() ;
	}
}

#define TEAM_SET( pl, n ) \
	conte_chr[pl][n] = chr ; \
	team_chr[pl][n] = chr ; \
	team_costume[pl][n] = costume

void conte_team_set( CONTE *c )
{
	Sint16 now, pl, who ;
	Sint16 chr, costume ;

	now = ARG( c ) ;
	pl = ARG( c ) ;
	who = ARG( c ) ;
	chr = who >> 8 ;
	costume = who & 0xFF ;
	if( now != 0 ) {
		if( pl == 0 ) {
			if( pl_info[0].slot == 0 ) { TEAM_SET( 0, 0 ) ; }
			else { TEAM_SET( 0, 1 ) ; }
		}
		else {
			if( pl_info[1].slot == 1 ) { TEAM_SET( 1, 0 ) ; }
			else { TEAM_SET( 1, 1 ) ; }
		}
	}
	else {
		if( pl == 0 ) {
			if( pl_info[0].slot == 0 ) { TEAM_SET( 0, 1 ) ; }
			else { TEAM_SET( 0, 0 ) ; }
		}
		else {
			if( pl_info[1].slot == 1 ) { TEAM_SET( 1, 1 ) ; }
			else { TEAM_SET( 1, 0 ) ; }
		}
	}
}

void conte_change( CONTE *c )
{
	Sint16 kind, slot, pl ;

	kind = ARG( c ) ;
	slot = ARG( c ) ;
	pl = ARG( c ) ;
	if( kind == CNL_CHR ) {
		if( pl == 0 ) {
			PL_NEW( 0 ) ;
			if( pl_info[0].slot == 0 ) {
				pl_info[0].slot = 2 ;
				pl_info[0].chr = team_chr[0][1] ;
				tag_life[0][0] = pl_info[0].life ;
				pl_info[0].life = tag_life[0][1] ;
			}
			else {
				pl_info[0].slot = 0 ;
				pl_info[0].chr = team_chr[0][0] ;
				tag_life[0][1] = pl_info[0].life ;
				pl_info[0].life = tag_life[0][0] ;
			}
		}
		else {
			PL_NEW( 1 ) ;
			if( pl_info[1].slot == 1 ) {
				pl_info[1].slot = 3 ;
				pl_info[1].chr = team_chr[1][1] ;
				tag_life[1][0] = pl_info[1].life ;
				pl_info[1].life = tag_life[1][1] ;
			}
			else {
				pl_info[1].slot = 1 ;
				pl_info[1].chr = team_chr[1][0] ;
				tag_life[1][1] = pl_info[1].life ;
				pl_info[1].life = tag_life[1][0] ;
			}
		}
	}
	else {
		stg_reload = 1 ;
		stg_bank = slot ;
	}
}

void conte_cmd( CONTE *c )
{
	cmd_place_end() ;
	cmd_place = &cmd_place_tbl[ARG( c )] ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	conte_cmd_time = 0 ;
}


/****************************************************************/
/*			The picture and the rest							*/
/****************************************************************/
void conte_hold( CONTE *c )
{
	game_hold = ARG( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
}

void conte_vsync_set( CONTE *c )
{
	Sint32 count ;

	count = ARG( c ) ;
	nlSetVsyncCount( count ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	conte_vsync = count - 1 ;
}

void conte_se( CONTE *c )
{
	Uint32 no ;

	no = ARG( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	snd_se( no ) ;
}

void conte_camera( CONTE *c )
{
	Sint16 kind, no, clip ;
	CAM_ARG arg, path ;
	CAM_PATH_PLACE place ;

	kind = ARG( c ) ;
	no = ARG( c ) ;
	clip = ARG( c ) ;
	if( kind == CNM_CLIP ) {
		arg.on = 1 ;
		arg.arg = clip ;
		arg.flag = CA_NO ;
		camera_set( no, CK_CLIP, &arg ) ;
	}
	else {
		if( conte_path[clip].pl == 0 ) {
			place.pos.x = pl_info[0].x ;
			place.pos.y = pl_info[0].y + -1.0F ;
			place.pos.z = pl_info[0].z ;
			place.ang = view_ang ;
		}
		else if( conte_path[clip].pl == 1 ) {
			place.pos.x = pl_info[1].x ;
			place.pos.y = pl_info[1].y + -1.0F ;
			place.pos.z = pl_info[1].z ;
			place.ang = view_ang + 0x8000 ;
		}
		else {
			place.pos.x = 0.0F ;
			place.pos.y = 0.0F ;
			place.pos.z = 0.0F ;
			place.ang = 0xC000 ;
		}
		path.on = 1 ;
		path.no = conte_path[clip].no ;
		path.place = &place ;
		path.arg = 0 ;
		path.arg2 = PATH_TIME ;
		path.flag = CA_NO | CA_FRAME | CA_SPEED | CA_PLACE ;
		camera_set( no, CK_PATH, &path ) ;
	}
}

void conte_hud_off_set( CONTE *c )
{
	conte_hud_off = ARG( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
}

void conte_camera_scene( CONTE *c )
{
	camera_script_set( ARG( c ) ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
}

void conte_mode( CONTE *c )
{
	game_mode = ARG( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	mode_sel = game_mode ;
}

void conte_partner_leave( CONTE *c )
{
	Sint32 pl ;

	pl = ARG( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	partner_leave_set( pl, 0x123 ) ;
}

void conte_stg14( CONTE *c )
{
	stg14_seq = ARG( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	conte_cmd_time = 0 ;
}

void conte_look_set( CONTE *c )
{
	Sint16 no, pl ;

	no = ARG( c ) ;
	pl = ARG( c ) ;
	ARG_SKIP( c ) ;
	if( no == -1 ) {
		if( pl == 0 ) {
			if( look_set == 3 ) look_set = 2 ;
			else look_set = 0 ;
		}
		else {
			if( look_set == 3 ) look_set = 1 ;
			else look_set = 0 ;
		}
	}
	else {
		if( pl == 0 ) look_set |= 1 ;
		else look_set |= 2 ;
		look_pos[pl].x = conte_look[no].x ;
		look_pos[pl].y = conte_look[no].y ;
		look_pos[pl].z = conte_look[no].z ;
	}
}

void conte_shadow_off_set( CONTE *c )
{
	conte_shadow_off = ARG( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
}

void conte_fade( CONTE *c )
{
	Sint16 scene, kind, time ;

	scene = ARG( c ) ;
	kind = ARG( c ) ;
	time = ARG( c ) ;
	eff_scene = scene ;
	if( scene == EFF_NONE && kind != 0 ) {
		eff_scene2 = kind ;
		if( kind == EFF_CROSS ) cross_time = time ;
	}
}

void conte_face_one( CONTE *c )
{
	Sint16 pl, time, time2 ;

	pl = ARG( c ) ;
	time = ARG( c ) ;
	time2 = ARG( c ) ;
	face_one_set( pl, time, time2 ) ;
}

void conte_hand( CONTE *c )
{
	Sint16 who, shape, time ;
	Uint8 pl, hand ;

	who = ARG( c ) ;
	pl = who >> 8 ;
	hand = who ;
	shape = ARG( c ) ;
	time = ARG( c ) ;
	hand_shape_set( pl, hand, shape, time ) ;
	if( hand != HAND_BOTH ) hand_shape[pl][hand] = shape ;
	else {
		hand_shape[pl][0] = shape ;
		hand_shape[pl][1] = shape ;
	}
}

void conte_light( CONTE *c )
{
	Sint16 no ;

	no = ARG( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	light_nml_set( no ) ;
}

void conte_light_part( CONTE *c )
{
	Sint16 no ;

	no = ARG( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	light_mlt_set( no ) ;
}

void conte_face( CONTE *c )
{
	Sint16 pl, no ;

	pl = ARG( c ) ;
	no = ARG( c ) ;
	ARG_SKIP( c ) ;
	face_set( pl, no + 0x7F00 ) ;
}

void conte_fight_set( CONTE *c )
{
	conte_fight = ARG( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
}

void conte_announce( CONTE *c )
{
	announce_no = ARG( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
}

void conte_color( CONTE *c )
{
	Sint16 no, rate ;

	no = ARG( c ) ;
	rate = ARG( c ) ;
	ARG_SKIP( c ) ;
	view_color_no( no, rate ) ;
}

void conte_stg_bit( CONTE *c )
{
	Sint32 no ;

	no = ARG( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	stg_bits |= 1 << no ;
}

void conte_tex_swap_set( CONTE *c )
{
	conte_tex_swap = ARG( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
}

void conte_fly( CONTE *c )
{
	Sint16 end, no ;

	end = ARG( c ) ;
	no = ARG( c ) ;
	ARG_SKIP( c ) ;
	if( end == 0 ) stg22_fly_start( no ) ;
	else stg22_fly_end() ;
}

void conte_tone( CONTE *c )
{
	Sint16 pl, no, rate ;
	Uint8 slot ;

	pl = ARG( c ) ;
	no = ARG( c ) ;
	rate = ARG( c ) ;
	slot = pl_info[pl].slot ;
	tone_scene_set( slot, no, rate ) ;
}

void conte_scene( CONTE *c )
{
	scene_now = ARG( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
}

void conte_volume( CONTE *c )
{
	Sint16 time, vol ;

	time = ARG( c ) ;
	vol = ARG( c ) ;
	ARG_SKIP( c ) ;
	if( time == CNV_INIT ) {
		bgm_fade = 0 ;
		bgm_fade_vol = 0 ;
		bgm_fade_now = 0 ;
		bgm_fade_add = 0 ;
		bgm_fade_to = 0 ;
		nlsndSystemControl( BANK_BGM, SND_SONG_VOLUME_BIAS, 0 ) ;
	}
	else if( time == CNV_SET ) {
		bgm_fade_vol = vol ;
		bgm_fade_now = vol * 256 ;
		bgm_fade_to = vol ;
		nlsndSystemControl( BANK_BGM, SND_SONG_VOLUME_BIAS, bgm_fade_vol ) ;
	}
	else if( time == CNV_STOP ) bgm_fade = 0 ;
	else if( time == CNV_GO ) bgm_fade = 1 ;
	else {
		bgm_fade = 1 ;
		bgm_fade_now = bgm_fade_vol << 8 ;
		bgm_fade_add = ( vol << 8 ) / time ;
		bgm_fade_to = vol ;
	}
}

void conte_stg_part( CONTE *c )
{
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	stg_part = 0 ;
}

void conte_gaze( CONTE *c )
{
	Sint16 no, pl, time ;

	no = ARG( c ) ;
	pl = ARG( c ) ;
	time = ARG( c ) ;
	gaze_set( pl, no, time ) ;
}

void conte_shake( CONTE *c )
{
	Sint16 kind ;

	kind = ARG( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	camera_shake_set( camera_no(), kind ) ;
}

void conte_mono( CONTE *c )
{
	mono_on = ARG( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
}

void conte_scene_fight( CONTE *c )
{
	scene_fight = 1 ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
}

void conte_poly_cut( CONTE *c )
{
	Sint16 on, no ;

	on = ARG( c ) ;
	no = ARG( c ) ;
	ARG_SKIP( c ) ;
	switch( no ) {
	case 1 :
		conte_cut.bust = on ;
		break ;
	case 2 :
		conte_cut.face = on ;
		break ;
	case 3 :
		conte_cut.mouth = on ;
		break ;
	case 4 :
		conte_cut.hand = on ;
		break ;
	}
}

void conte_sprite( CONTE *c )
{
	Sint16 kind, no, data ;
	SPR_ANIM spr ;		/* not used */
	SPR_TO to ;

	kind = ARG( c ) ;
	if( kind == CNP_SET ) {
		no = ARG( c ) ;
		data = ARG( c ) ;
		spr_anim_set( no, &conte_spr[data] ) ;
	}
	else if( kind == CNP_END ) {
		no = ARG( c ) ;
		ARG_SKIP( c ) ;
		spr_anim_end( no ) ;
	}
	else if( kind == CNP_MOVE ) {
		no = ARG( c ) ;
		data = ARG( c ) ;
		spr_anim_move( no, &conte_spr_to[data] ) ;
	}
	else if( kind == CNP_STOP ) {
		no = ARG( c ) ;
		ARG_SKIP( c ) ;
		spr_anim_stop( no ) ;
	}
}

void conte_log_set( CONTE *c )
{
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
	conte_log[conte_log_num] = conte_time ;
	conte_log_num ++ ;
}

void conte_unk_65( CONTE *c )
{
	unk_0C2426F8 = ARG( c ) ;
	ARG_SKIP( c ) ;
	ARG_SKIP( c ) ;
}


/****************************************************************/
/*			Loading, and the test								*/
/****************************************************************/
/* does what is asked for in the four lists, one thing a frame, the lowest slot first */
void conte_load_task( void )
{
	Sint32 i ;
	Sint8 no ;

	while( 1 ) {
		task_sleep( 1 ) ;
		no = -1 ;
		if( no == -1 ) {		/* each list is tried the same way, the first one too */
			for( i = 3 ; i >= 0 ; i -- ) if( chr_free_req[i] != -1 ) no = i ;
			if( no != -1 ) {
				chr_free_req[no] = -1 ;
				chr_tex_free( no ) ;
			}
		}
		if( no == -1 ) {
			no = -1 ;
			for( i = 1 ; i >= 0 ; i -- ) if( stg_free_req[i] != -1 ) no = i ;
			if( no != -1 ) {
				stg_tex_free( no ) ;
				stg_free_req[no] = -1 ;
			}
		}
		if( no == -1 ) {
			for( i = 3 ; i >= 0 ; i -- ) if( chr_load_req[i] != -1 ) no = i ;
			if( no != -1 ) {
				chr_load( no ) ;
				chr_load_req[no] = -1 ;
			}
		}
		if( no == -1 ) {
			no = -1 ;
			for( i = 1 ; i >= 0 ; i -- ) if( stg_load_req[i] != -1 ) no = i ;
			if( no != -1 ) {
				stg_load( no ) ;
				stg_load_req[no] = -1 ;
			}
		}
	}
}

/* the test's steps */
#define TEST_INIT		0
#define TEST_SEL		1
#define TEST_LOAD		2
#define TEST_PLAY		3

/* the storyboard with the ending's sprites */
#define CONTE_ENDING	56

/* a storyboard is picked by its number and played, over and over */
void conte_test_task( void )
{
	CONTE *c ;
	Sint32 no, old, step ;

	step = TEST_INIT ;
	old = 0 ;
	no = 0 ;
	c = &conte ;
	while( 1 ) {
		task_sleep( 1 ) ;
		conte_test_step = step ;
		if( old != step ) {
			if( step == TEST_SEL ) {
				key[0].rep_wait = 30 ;
				key[0].rep_rate = 2 ;
				key[1].rep_wait = 30 ;
				key[1].rep_rate = 2 ;
			}
			else {
				key[0].rep_wait = 0 ;
				key[0].rep_rate = 0 ;
				key[1].rep_wait = 0 ;
				key[1].rep_rate = 0 ;
			}
			old = step ;
		}
		switch( step ) {
		case TEST_INIT :
			conte_test_init() ;
			step = TEST_SEL ;
			break ;
		case TEST_SEL :
			step = conte_test_sel( &no ) ;
			break ;
		case TEST_LOAD :
			if( no == CONTE_ENDING ) ending_test_init() ;
			conte_load( no ) ;
			conte_task_restart( c ) ;
			step = TEST_PLAY ;
			break ;
		case TEST_PLAY :
			conte_main( no ) ;
			step = TEST_SEL ;
			break ;
		}
	}
}

/* KASUMI, AYANE and a stage loaded, and the fight's tasks started and held */
void conte_test_init( void )
{
	CONTE *c = &conte ;

	demo_data_load() ;
	team_chr[0][0] = KASUMI ;
	team_costume[0][0] = 0 ;
	team_chr[1][0] = AYANE ;
	team_costume[1][0] = 0 ;
	main_chr = KASUMI ;
	main_costume = 0 ;
	stage_cnt = 0 ;
	stg_no[0] = STG_EDITOR ;
	load_chr_req( 0, 0, 0, team_chr[0][0], team_costume[0][0] ) ;
	load_chr_req( 1, 0, 1, team_chr[1][0], team_costume[1][0] ) ;
	load_stg_req( 0, 0, stg_no[0] ) ;		/* one too many: it takes the stage from the second */
	load_start( 1 ) ;
	pl_info[0].slot = 0 ;
	pl_info[0].chr = team_chr[0][0] ;
	pl_info[0].costume = team_costume[0][0] ;
	pl_info[1].slot = 1 ;
	pl_info[1].chr = team_chr[1][0] ;
	pl_info[1].costume = team_costume[1][0] ;
	stg_bank = 0 ;
	conte_task_start( c ) ;
	conte_game_init( c ) ;
	game_state = GS_PLAY ;
	conte_pl_init( c ) ;
	pl_info[0].disp = 0 ;
	pl_info[1].disp = 0 ;
	stg_disp.on = 0 ;
	fight_stat = FS_LOAD ;
	task_sleep( 1 ) ;
	stg_disp.on = 0 ;
	fight_stat = FS_START ;
	task_sleep( 1 ) ;
	stg_disp.on = 0 ;
	fight_stat = FS_PLAY ;
	task_sleep( 1 ) ;
	stg_disp.on = 0 ;
	conte_task_pause( c ) ;
	pl_info[0].disp = 1 ;
	pl_info[1].disp = 1 ;
	stg_disp.on = 1 ;
}

/* returns the test's next step */
Sint32 conte_test_sel( Sint32 *no )
{
	Sint32 ret ;

	ret = TEST_SEL ;
	if( key[2].trg & KEY_UP ) {
		if( *no < CONTE_MAX - 1 ) *no += 1 ;
		else *no = 0 ;
	}
	if( key[2].trg & KEY_DOWN ) {
		if( *no > 0 ) *no -= 1 ;
		else *no = CONTE_MAX - 1 ;
	}
	if( key[0].trg & KEY_BUTTON ) ret = TEST_LOAD ;
	nlLocate( 30, 30 ) ;
	nlPrintf( "Select No : 1P Lever Up/Down\n" ) ;
	nlPrintf( "Entry     : 1P Button On\n" ) ;
	nlPrintf( "CONTE No = %d\n", *no ) ;
	return ret ;
}

/* the fighters a storyboard begins with, in the data slots not shown, and its stage */
void conte_load( Sint32 no )
{
	CONTE_LOAD *p ;
	Uint8 n ;
	Sint8 chr, costume ;

	p = conte_load_tbl[no] ;
	n = partner_slot( 0 ) >> 1 ;
	chr = p->chr0 ;
	costume = p->costume0 ;
	if( chr == CNC_PL ) chr = main_chr ;
	else if( chr == CNC_OPP ) chr = AYANE ;
	if( costume == CNC_COS_PL ) costume = main_costume ;
	else if( costume == CNC_COS_OPP ) costume = opp_costume( chr, 0 ) ;
	else if( costume == CNC_COS_ANY ) costume = 1 ;
	else if( costume == CNC_COS_OTHER ) costume = 0 ;
	team_chr[0][n] = chr ;
	team_costume[0][n] = costume ;
	load_chr_req( -1, 1, 0, team_chr[0][n], team_costume[0][n] ) ;
	n = partner_slot( 1 ) >> 1 ;
	chr = p->chr1 ;
	costume = p->costume1 ;
	if( chr == CNC_PL ) chr = main_chr ;
	else if( chr == CNC_OPP ) chr = AYANE ;
	if( costume == CNC_COS_PL ) costume = main_costume ;
	else if( costume == CNC_COS_OPP ) costume = opp_costume( chr, 0 ) ;
	else if( costume == CNC_COS_ANY ) costume = 1 ;
	else if( costume == CNC_COS_OTHER ) costume = 0 ;
	team_chr[1][n] = chr ;
	team_costume[1][n] = costume ;
	load_chr_req( -1, 1, 1, team_chr[1][n], team_costume[1][n] ) ;
	stg_no[stg_bank ^ 1] = p->stg ;
	load_stg_req( stg_bank ^ 1, stg_no[stg_bank ^ 1] ) ;
	load_start( 0 ) ;
	load_wait() ;
}

/* not used */
void conte_nothing2( void )
{
}
