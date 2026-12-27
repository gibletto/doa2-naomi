/*
 * mister_set_game.c  The arcade's settings for the OSD's page, changed as its test menu (devmenu.c) does: compiled with
 * the game's headers
 */

#include <stddef.h>

#include "types.h"
#include "sega.h"
#include "backup.h"
#include "file.h"
#include "system.h"
#include "sound.h"
#include "game.h"
#include "mister_set.h"

/* setting_tbl's number for each, and its byte */
static const struct {
	Uint8 no;
	Uint16 at;
} set_tbl[OPT_GAME] = {
	[OPT_STORY_LEVEL] = { SET_STORY_LEVEL, offsetof( BACKUP, level_story ) },
	[OPT_STORY_LIFE] = { SET_STORY_LIFE, offsetof( BACKUP, life_story ) },
	[OPT_TIME_LEVEL] = { SET_TIME_LEVEL, offsetof( BACKUP, level_time ) },
	[OPT_TIME_POINT] = { SET_TIME_POINT, offsetof( BACKUP, point_time ) },
	[OPT_TIME_LIFE] = { SET_TIME_LIFE, offsetof( BACKUP, life_time ) },
	[OPT_TIME_TIME] = { SET_TIME_TIME, offsetof( BACKUP, time_time ) },
	[OPT_TAG_LEVEL] = { SET_TAG_LEVEL, offsetof( BACKUP, level_tag ) },
	[OPT_TAG_POINT] = { SET_TAG_POINT, offsetof( BACKUP, point_tag ) },
	[OPT_TAG_LIFE] = { SET_TAG_LIFE, offsetof( BACKUP, life_tag ) },
	[OPT_SURV_LEVEL] = { SET_SURV_LEVEL, offsetof( BACKUP, level_surv ) },
	[OPT_SURV_LIFE] = { SET_SURV_LIFE, offsetof( BACKUP, life_surv ) },
	[OPT_SURV_TIME] = { SET_SURV_TIME, offsetof( BACKUP, time_surv ) },
	[OPT_VS_POINT] = { SET_VS_POINT, offsetof( BACKUP, point_vs ) },
	[OPT_VS_LIFE] = { SET_VS_LIFE, offsetof( BACKUP, life_vs ) },
	[OPT_VS_TIME] = { SET_VS_TIME, offsetof( BACKUP, time_vs ) },
	[OPT_VS_STAGE] = { SET_VS_STAGE, offsetof( BACKUP, vs_stage ) },
	[OPT_VS_FINISH] = { SET_VS_FINISH, offsetof( BACKUP, vs_finish ) },
	[OPT_NATION] = { SET_NATION, offsetof( BACKUP, nation ) },
	[OPT_SPEAKER] = { SET_SPEAKER, offsetof( BACKUP, speaker ) },
	[OPT_BGM] = { SET_BGM_VOL, offsetof( BACKUP, bgm_vol ) },
	[OPT_SE] = { SET_SE_VOL, offsetof( BACKUP, se_vol ) },
	[OPT_VOICE] = { SET_VOICE_VOL, offsetof( BACKUP, voice_vol ) },
	[OPT_SYS] = { SET_SYS_VOL, offsetof( BACKUP, sys_vol ) },
} ;

int game_set_ready( void )
{
	return strcmp( backup[0].title, "DEAD OR ALIVE 2.1" ) == 0 ;
}

int game_set_get( int which )
{
	return *( ( Sint8 * )&backup[0] + set_tbl[which].at ) ;
}

/* the sound's settings to the sound board, as game_vol_set does, which would touch the round's time too */
static void sound_set( void )
{
	Sint32 i ;

	nlsndSystemControl( 8, backup[0].speaker == 0 ? SND_STEREO_SW : SND_MONO_SW, 0 ) ;
	nlsndSystemControl( BANK_BGM, SND_SONG_VOLUME_BIAS, backup[0].bgm_vol ) ;
	nlsndSystemControl( BANK_SYS, SND_SE_VOLUME_BIAS, backup[0].sys_vol ) ;
	nlsndSystemControl( BANK_SE, SND_SE_VOLUME_BIAS, backup[0].se_vol ) ;
	nlsndSystemControl( BANK_EXT, SND_SE_VOLUME_BIAS, backup[0].se_vol ) ;
	for( i = 0 ; i < 4 ; i ++ ) nlsndSystemControl( BANK_VOICE + i, SND_SE_VOLUME_BIAS, backup[0].voice_vol ) ;
}

int game_set_put( int which, int value )
{
	if( setting_bad( set_tbl[which].no, value ) ) return 0 ;
	*( ( Sint8 * )&backup[0] + set_tbl[which].at ) = value ;
	if( which >= OPT_SPEAKER ) sound_set() ;
	backup_date_save() ;
	return 1 ;
}

void game_set_defaults( void )
{
	Sint32 i ;

	for( i = 0 ; i < OPT_GAME ; i ++ ) setting_default( set_tbl[i].no ) ;
	sound_set() ;
	backup_date_save() ;
}

int game_set_open( int tag )
{
	return tag ? backup[0].open_tag : backup[0].open_surv ;
}

int game_set_finish( void )
{
	return win_limit ;
}
