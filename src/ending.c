/* The ending: the last scene of the character who has won the story, with the staff roll over it. It
   ends with the roll, or as the player presses start. */
#include "types.h"
#include "matrix.h"
#include "sega.h"
#include "chr_id.h"
#include "file_id.h"
#include "task.h"
#include "key.h"
#include "file.h"
#include "sound.h"
#include "chr_load.h"
#include "sprite.h"
#include "staff.h"
#include "fight.h"
#include "gamenow.h"
#include "game.h"
#include "hud.h"
#include "conte.h"
#include "ending.h"
#include "judge.h"
#include "plwork.h"
#include "screen.h"
#include "stgnow.h"

#define BGM_ENDING		16

/* the ending's frames */
#define ENDING_TIME		4500
#define FADE_START		4440
#define FADE_TIME		( ENDING_TIME - FADE_START )
#define ROLL_END		4230		/* the staff roll stops, */
#define ROLL_END_KASUMI	4200		/* and in Kasumi's ending */

#define ROLL_Y			480.0f		/* where it starts: under the screen */

/* two characters' other endings: Ayane's, by the scene after her fifth match, and Bass's, in his
   second costume */
#define SCENE_AYANE2	60
#define SCENE_BASS2		73

#define END_ETC_TEX_OFS	0x100		/* where in the texture memory spr_end_etc_tex goes */
#define END_TEX_WORK	2			/* spr_end_etc_tex's two that are in memory */

void ending_end( void ) ;
void ending_tex_load( void ) ;
void ending_snd_stop( void ) ;
void ending_scene_start( void ) ;
void ending_task( void ) ;
void ending_scene_cut( void ) ;

#pragma inline( ending_end, ending_snd_stop, ending_scene_cut )

/* each character's ending */
Uint8 ending_scene_tbl[] = {
	66,			/* ZACK */
	63,			/* TINA */
	70,			/* JANNLEE */
	61,			/* EIN */
	62,			/* HAYABUSA */
	56,			/* KASUMI */
	69,			/* GENFU */
	65,			/* HELENA */
	68,			/* LEON */
	67,			/* BASS */
	SCENE_NONE,	/* MAM */
	SCENE_NONE,	/* RAIDOU */
	64,			/* LEIFANG */
	59,			/* AYANE */
	0,			/* WAKABASS */
	0,			/* INDIA */
};

Uint8 ending_on ;
Sint32 ending_time ;
Uint8 ending_scene ;
Uint8 unk_0C242F89 ;
Sint32 unk_0C242F8C[3] ;		/* never used; could be name_entry.c's */

void ending_init( void )
{
	ending_on = 0 ;
	ending_scene = SCENE_NONE ;
	unk_0C242F89 = 0 ;
	if( mode_sel == MODE_STORY ) {
		mono_on = 1 ;
		game_tex_init() ;
		load_init() ;
		ending_tex_load() ;
		ending_snd_stop() ;
		ending_on = 1 ;
		ending_time = 0 ;
		staff_y = ROLL_Y ;
		ending_scene_start() ;
	}
}

void ending_test_init( void )
{
	game_tex_init() ;
	ending_tex_load() ;
	ending_snd_stop() ;
	ending_on = 1 ;
	ending_time = 0 ;
	staff_y = ROLL_Y ;
	unk_0C242F89 = 0 ;
	mono_on = 1 ;
	ending_scene = 0 ;
	game_state = GS_ENTRY ;
}

Sint32 ending_main( void )
{
	Sint32 end, fade ;

	if( key[game_pl].trg & KEY_START ) ending_end() ;
	if( ending_on ) {
		if( ending_time == 0 ) bgm_play( BGM_ENDING ) ;
		if( ending_time < ENDING_TIME ) {
			ending_time += nl_vwait_count ;
			if( pl_info[win_pl].chr == KASUMI ) end = ROLL_END_KASUMI ;
			else end = ROLL_END ;
			if( ending_time < end ) {
				staff_y -= staff_speed * nl_vwait_count ;
				staff_alpha = 1.0f ;
			}
			else if( ending_time > FADE_START ) {
				fade = ending_time - FADE_START ;
				staff_alpha = 1.0f - fade * ( 1.0f / FADE_TIME ) ;
			}
		}
		else ending_end() ;
	}
	return !ending_on ;
}

void ending_end( void )
{
	ending_on = 0 ;
	mono_on = 0 ;
	ending_snd_stop() ;
	if( ending_scene != SCENE_NONE ) ending_scene_cut() ;
	task_kill_all() ;
}

void ending_tex_load( void )
{
	NLthd *thd ;
	Uint32 adr ;

	file_load( SND_BUF, file_name[FILE_SPR_BASE] ) ;
	nlSetCommonTextureOffset( SPR_FONT_TEX_OFS ) ;
	nlSpriteLoadTexture( spr_font_tex, NULL ) ;
	spr_font_init( 0 ) ;
	efc_load() ;
	file_load( SND_BUF, file_name[FILE_SPR_ENDING] ) ;
	nlSetCommonTextureOffset( 0 ) ;
	nlSpriteLoadTexture( spr_ending_tex, NULL ) ;
	file_load( SND_BUF, file_name[FILE_SPR_END_ETC] ) ;
	nlSetCommonTextureOffset( END_ETC_TEX_OFS ) ;
	thd = &spr_end_etc_tex[END_TEX_WORK] ;
	thd->address = ( Uint32 )end_year_tex ;
	cache_purge( ( Uint32 )thd, 64 ) ;
	adr = ( Uint32 )( thd + 1 ) ;		/* the next one, by its address as the cache takes it */
	( ( NLthd * )adr )->address = thd->address + 0x200 ;
	cache_purge( adr, 64 ) ;
	nlSpriteLoadTexture( spr_end_etc_tex, NULL ) ;
	spr_ending_init( 0 ) ;
}

void ending_snd_stop( void )
{
	snd_voice_free_all() ;
	snd_stop( SND_STOP_ALL ) ;
	snd_stop( SND_STOP_BGM ) ;
	snd_ext_free() ;
}

/* picks the ending's scene for the winner, loads it and starts its task */
void ending_scene_start( void )
{
	Uint8 chr, costume ;

	chr = pl_info[game_pl].chr ;
	costume = pl_info[game_pl].costume ;
	if( chr == AYANE && ( story_scene[4].after == LIST_AYANE5_FAR || story_scene[4].after == LIST_AYANE5_FAR2 ) ) ending_scene = SCENE_AYANE2 ;
	else if( chr == BASS && costume == 1 ) ending_scene = SCENE_BASS2 ;
	else ending_scene = ending_scene_tbl[chr] ;
	if( ending_scene != SCENE_NONE ) {
		pl_info[0].slot = 2 ;
		pl_info[1].slot = 3 ;
		stg_bank = 1 ;
		next_stage_load() ;
		conte_load( ending_scene ) ;
		pl_info[0].slot = 0 ;
		pl_info[1].slot = 1 ;
		stg_bank = 0 ;
		task_create( ending_task, TASK_SCENE ) ;
	}
}

void ending_task( void )
{
	if( ending_scene == SCENE_NONE ) return ;
	conte_main( ending_scene ) ;
	snd_voice_free_all() ;
	snd_stop( SND_STOP_BGM ) ;
	rule_off = 0 ;
	nlSetVsyncCount( 1 ) ;
	task_exit() ;
}

void ending_scene_cut( void )
{
	movie_cut() ;
	task_kill( TASK_SCENE ) ;
}
