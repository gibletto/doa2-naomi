/* The attract mode: the task that shows its scenes in turn, a stage, a fight,
   a movie and the rankings among them, until a player starts. */
#include "attract.h"
#include "conte.h"
#include "types.h"
#include "chr_id.h"
#include "nlspr.h"
#include "sega.h"
#include "system.h"
#include "task.h"
#include "sound.h"
#include "sprite.h"
#include "camera.h"
#include "chr_load.h"
#include "stg.h"
#include "gamenow.h"
#include "stg_id.h"
#include "announce.h"
#include "game.h"
#include "screen.h"
#include "judge.h"
#include "fight.h"
#include "command.h"
#include "plwork.h"
#include "scroll.h"
#include "stgnow.h"
#include "team.h"
#include "view.h"

extern void load_stg_req() ;		/* chr_load.c's, called here with no prototype */

#define TEX_LOGO		4
#define TEX_WHITE		422

/* the frames each scene is shown for */
#define LOGO_TIME		180
#define WAIT_TIME		120
#define FIGHT_TIME		1200
#define VIEW_TIME		600
#define VIEW_TIME_STG09	386			/* stage 9's view is shorter */
#define VIEW_TIME_COIN	60			/* what a view has left, always, while there is a coin in */

#define FADE_TIME		20			/* the logo comes in, and goes out, */
#define VIEW_FADE_TIME	34			/* and a view and the fight, before their end */
#define FIGHT_FADE_TIME	30
#define VIEW_KILL_TIME	2			/* a view's tasks end so long before it */

/* the scenes of conte.c that are shown, and their places in scene_list */
#define MOVIE_1			71
#define MOVIE_2			74
#define PLACE_MOVIE_1	2
#define PLACE_MOVIE_2	4

#define SCENE_END		0xFF

#define FIGHT_STG_MAX	24
#define TITLE_CHR_MAX	13

/* the scenes in their order */
static Uint8 scene_list[] = {
	SCENE_LOGO, SCENE_VIEW, SCENE_MOVIE, SCENE_VIEW, SCENE_MOVIE, SCENE_VIEW, SCENE_FIGHT, SCENE_RANK, SCENE_END
} ;

/* a longer list; not used */
static Uint8 scene_list2[] = {
	SCENE_LOGO, SCENE_VIEW, SCENE_MOVIE, SCENE_VIEW, SCENE_MOVIE, SCENE_VIEW, SCENE_MOVIE, SCENE_VIEW,
	SCENE_FIGHT, SCENE_RANK, SCENE_END
} ;

/* the place in scene_list to go on from, by the scene; right only for the logo, the view and the movie */
static Uint8 scene_place[] = { 0, 1, 2, 0, 4, 2, 0, 0 } ;

/* the stages of the fights */
static Uint8 fight_stg[FIGHT_STG_MAX] = {
	STG_DANGER_ZONE, STG_DRAGON_HILLS, STG_SPIRAL, STG_WHITE_STORM, STG_DANGER_ZONE2, STG_DEATH_VALLEY,
	STG_OPERA, STG_MIYAMA, STG_DANGER_ZONE, STG_FIREFLY, STG_BIO_LAB, STG_CHURCH,
	STG_DANGER_ZONE, STG_DRAGON_HILLS, STG_SPIRAL, STG_WHITE_STORM, STG_DANGER_ZONE2, STG_DEATH_VALLEY,
	STG_OPERA, STG_MIYAMA, STG_DANGER_ZONE, STG_AERIAL_GARDEN, STG_BIO_LAB, STG_CHURCH
} ;

/* the fighters' names; not used */
static char demo_name[][10] = {
	"ZACK    ", "TINA    ", "JANN LEE", "EIN     ", "HAYABUSA", "KASUMI  ", "GEN FU  ", "HELENA  ",
	"LEON    ", "BASS    ", "LEI FANG", "AYANE   ", "TENGU   "
} ;

/* who says the title, by turns */
static Uint8 title_chr[TITLE_CHR_MAX] = {
	KASUMI, BASS, TINA, JANNLEE, LEIFANG, ZACK, AYANE, HAYABUSA, EIN, HELENA, GENFU, LEON, BANKOTSUBOU
} ;

/* the clip each stage is seen by */
static Sint16 view_clip[] = {
	266, 272, 267, 268, 270, 268, 268, 268, 268, 269, 270, 268, 271, 268, 268, 272, 268, 268, 273, 268, 274, 275,
	273, 268, 276, 268, 268, 266, 268, 268, 268, 268, 268, 268, 268, 268, 268, 268, 268, 268, 268, 268
} ;

/* the stages seen */
static Uint8 view_stg[] = {
	STG_SPIRAL, STG_DRAGON_HILLS, STG_DANGER_ZONE, STG_CHURCH, STG_AERIAL_GARDEN, STG_WHITE_STORM,
	STG_DEATH_VALLEY, STG_BIO_LAB, STG_OPERA
} ;

Uint8 attract_first ;
Uint32 attract_time ;
Uint8 attract_no ;
Uint8 demo_stg_no ;
Sint32 view_time ;

#pragma inline( attract_init, attract_wait, attract_fight, attract_movie, attract_rank )
#pragma inline( view_kill )

void attract_task( void )
{
	Uint8 on ;

	attract_init() ;
	on = 1 ;
	while( on != 0 ) {
		task_sleep( 1 ) ;
		attract_coin_ck() ;
		on = attract_start_ck() ;
		if( on ) {
			attract_next() ;
			switch( attract_scene ) {
			case SCENE_LOGO:
				attract_logo() ;
				break ;
			case SCENE_WAIT:
				attract_wait() ;
				break ;
			case SCENE_VIEW:
				attract_view() ;
				break ;
			case SCENE_FIGHT:
				attract_fight() ;
				break ;
			case SCENE_MOVIE:
				attract_movie() ;
				break ;
			case SCENE_RANK:
				attract_rank() ;
				break ;
			}
		}
	}
	task_exit() ;
}

void attract_init( void )
{
	view_reset() ;
	attract_on = 1 ;
	demo_data_load() ;
	rank_demo_init() ;
}

/* starts the attract mode's first scene */
void attract_scene_set( void )
{
	attract_scene = attract_first ;
	attract_no = scene_place[attract_first & 7] ;
	if( attract_scene == SCENE_LOGO ) attract_time = LOGO_TIME ;
	else if( attract_scene == SCENE_VIEW ) {
		attract_time = VIEW_TIME ;
		view_start( 0 ) ;
		view_reset() ;
		attract_time = show_stg == STG_DANGER_ZONE ? VIEW_TIME_STG09 : VIEW_TIME ;
	}
	else if( attract_scene == SCENE_RANK ) attract_time = rank_demo_time() ;
}

/* ends the tasks that show a stage */
static void view_kill( void )
{
	task_kill( TASK_CAMERA ) ;
	task_kill( TASK_STG ) ;
	task_kill( TASK_VIEW ) ;
	fight_stat = FS_START ;
	return ;
}

/* counts the scene's time, and goes on to the next */
void attract_next( void )
{
	if( attract_scene == SCENE_MOVIE ) {
		if( conte_on == 0 ) attract_time = 0 ;
	}
	else {
		if( attract_scene != SCENE_VIEW || credit.free_play == 1 || ( credit.slot[0].status == CREDIT_NONE && credit.slot[1].status == CREDIT_NONE ) ) attract_time -- ;
		else attract_time = VIEW_TIME_COIN ;
		if( attract_scene == SCENE_VIEW ) {		/* nothing is done */
		}
	}
	if( attract_time != 0 ) return ;
	if( attract_scene == SCENE_FIGHT ) {
		demo_fight_end() ;
		view_reset() ;
	}
	else if( attract_scene == SCENE_RANK ) rank_demo_end() ;
	else if( attract_scene == SCENE_VIEW ) view_kill() ;
	attract_no ++ ;
	if( scene_list[attract_no] == SCENE_END ) {
		attract_no = 0 ;
		demo_data_load() ;
	}
	attract_scene = scene_list[attract_no] ;
	switch( attract_scene ) {
	case SCENE_LOGO:
		view_reset() ;
		attract_time = LOGO_TIME ;
		break ;
	case SCENE_WAIT:
		attract_time = WAIT_TIME ;
		break ;
	case SCENE_VIEW:
		snd_voice_free_all() ;
		snd_stop( SND_STOP_ALL ) ;
		snd_stop( SND_STOP_BGM ) ;
		snd_ext_free() ;
		snd_voice_se( title_chr[title_voice_no] ) ;
		title_voice_no ++ ;
		if( title_voice_no > TITLE_CHR_MAX - 1 ) title_voice_no = 0 ;
		view_start( 0 ) ;
		view_reset() ;
		attract_time = show_stg == STG_DANGER_ZONE ? VIEW_TIME_STG09 : VIEW_TIME ;
		break ;
	case SCENE_FIGHT:
		demo_fight_start() ;
		attract_time = FIGHT_TIME ;
		break ;
	case SCENE_MOVIE:
		movie_start() ;
		attract_time = 1 ;
		break ;
	case SCENE_RANK:
		attract_time = rank_demo_time() ;
		rank_demo_start() ;
		break ;
	}
}

/* the logo's scene: it fades in and out */
void attract_logo( void )
{
	NLSPR spr ;
	NLSPR *p ;
	Float fade ;

	p = &spr ;
	if( LOGO_TIME - attract_time < FADE_TIME ) fade = ( LOGO_TIME - attract_time ) * ( 1.0f / FADE_TIME ) ;
	else if( attract_time < FADE_TIME ) fade = attract_time * ( 1.0f / FADE_TIME ) ;
	else fade = 1.0f ;
	nlSetCommonTextureOffset( 0 ) ;
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	nlObjPutSetFadeColor( fade, fade, fade ) ;
	p->tex = TEX_LOGO ;
	p->x = 320.0f ;
	p->y = 240.0f ;
	p->z = 0.11f ;
	p->sx = 1.0f ;
	p->sy = 1.0f ;
	p->u0 = p->v0 = 0.0f ;
	p->u1 = p->v1 = 1.0f ;
	p->ang = 0 ;
	p->alpha = 1.0f ;
	p->trans = NLSPR_TRNSL ;
	p->attr = NLSPR_CENTER | NLSPR_FADE ;
	nlSprPut( p ) ;
	p->tex = TEX_WHITE ;
	p->z = 0.12f ;
	p->x = p->y = 0.0f ;
	p->sx = 80.0f ;
	p->sy = 60.0f ;
	p->trans = NLSPR_OPAQUE ;
	p->attr = NLSPR_LEFT_TOP | NLSPR_FADE ;
	nlSprPut( p ) ;
	nlObjPutSetFadeColor( 1.0f, 1.0f, 1.0f ) ;
}

/* the stage's scene: goes on to the next stage after VIEW_TIME */
void attract_view( void )
{
	Sint32 rest ;

	rest = show_stg == STG_DANGER_ZONE ? VIEW_TIME_STG09 : VIEW_TIME ;
	rest -= view_time ;
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	if( rest == VIEW_FADE_TIME ) screen_req = SCREEN_TO_BLACK ;
	if( rest == VIEW_KILL_TIME ) {
		view_kill() ;
		nlSetBackColor( 0, 0, 0 ) ;
	}
	if( rest < 0 ) {
		view_start( 1 ) ;
		screen_req = SCREEN_FROM_BLACK ;
	}
	if( attract_time == VIEW_KILL_TIME && rest != VIEW_KILL_TIME ) {
		view_kill() ;
		nlSetBackColor( 0, 0, 0 ) ;
		view_reset() ;
	}
	view_time ++ ;
}

void attract_wait( void )
{
}

void attract_fight( void )
{
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	if( attract_time == FIGHT_FADE_TIME ) screen_req = SCREEN_TO_WHITE ;
}

/* the movie ends by itself */
void attract_movie( void )
{
	if( attract_time == 1 ) attract_time = 2 ;
	else if( conte_on == 0 ) {
		snd_voice_free_all() ;
		snd_stop( SND_STOP_BGM ) ;
		game_state = GS_ATTRACT ;
	}
}

void attract_rank( void )
{
	rank_demo_main() ;
}

/* a coin put in goes to the scene of a stage */
void attract_coin_ck( void )
{
	Sint32 coin ;

	coin = 0 ;
	if( credit.free_play != 1 ) {
		if( credit.chute_type == CHUTE_COMMON ) {
			if( credit.slot[0].credit | credit.slot[0].coin ) coin = 1 ;
		}
		else {
			if( credit.slot[0].credit | credit.slot[0].coin | credit.slot[1].credit | credit.slot[1].coin ) coin = 1 ;
		}
	}
	if( coin == 0 ) return ;
	if( attract_scene != SCENE_VIEW ) {
		if( attract_scene == SCENE_FIGHT ) demo_fight_end() ;
		if( attract_scene == SCENE_MOVIE ) movie_end() ;
		if( attract_scene == SCENE_RANK ) rank_demo_end() ;
		view_start( 0 ) ;
		view_reset() ;
		attract_time = show_stg == STG_DANGER_ZONE ? VIEW_TIME_STG09 : VIEW_TIME ;
		attract_scene = SCENE_VIEW ;
		attract_no = scene_place[SCENE_VIEW] ;
	}
}

/* has a player started? */
Uint8 attract_start_ck( void )
{
	Uint8 on ;

	on = 1 ;
	if( join_2p == 1 ) {
		join_2p = 0 ;
		attract_on = 0 ;
		on = 0 ;
		pl_info[1].entry = 1 ;
		main_pl = 1 ;
		win_row = 0 ;
		game_pl = 1 ;
		play_stat = PLAY_ONE ;
	}
	if( join_1p == 1 ) {
		join_1p = 0 ;
		attract_on = 0 ;
		on = 0 ;
		pl_info[0].entry = 1 ;
		main_pl = 0 ;
		win_row = 0 ;
		game_pl = 0 ;
		play_stat = PLAY_ONE ;
	}
	if( pl_info[0].entry == 1 && pl_info[1].entry == 1 ) play_stat = PLAY_TWO ;
	if( on != 1 ) {
		load_cancel( 0 ) ;
		if( attract_scene == SCENE_FIGHT ) demo_fight_end() ;
		if( attract_scene == SCENE_MOVIE ) movie_end() ;
		if( attract_scene == SCENE_RANK ) rank_demo_end() ;
		if( attract_scene == SCENE_VIEW ) {
			view_kill() ;
			nlSetBackColor( 0, 0, 0 ) ;
			view_reset() ;
		}
	}
	return on ;
}

/* a fight between two of the computer's, by turns a single one and a tag battle */
void demo_fight_start( void )
{
	pl_info[0].chr = ZACK ;
	pl_info[0].costume = 0 ;
	pl_info[1].chr = TINA ;
	pl_info[1].costume = 0 ;
	team_chr[0][0] = pl_info[0].chr ;
	team_costume[0][0] = pl_info[0].costume ;
	team_chr[1][0] = pl_info[1].chr ;
	team_costume[1][0] = pl_info[1].costume ;
	pl_info[0].slot = 0 ;
	pl_info[1].slot = 1 ;
	next_stage_load() ;
	game_pairs_clear() ;
	pl_info[0].entry = 0 ;
	pl_info[1].entry = 0 ;
	play_stat = PLAY_DEMO ;
	game_end = 0 ;
	com_new[0] = 1 ;
	com_new[1] = 1 ;
	if( backup[0].open_tag ) demo_tag ^= 1 ;
	else demo_tag = 0 ;
	if( demo_tag == 0 ) {
		mode_sel = MODE_STORY ;
		stg_no[0] = fight_stg[demo_stg_no] ;
		demo_stg_no ++ ;
		if( demo_stg_no > FIGHT_STG_MAX - 1 ) demo_stg_no = 0 ;
		stg_bank = 0 ;
	}
	else {
		mode_sel = MODE_TAG ;
		stg_no[0] = STG_DANGER_ZONE2 ;
		stg_bank = 0 ;
	}
	task_create( fight_task, TASK_SCENE ) ;
}

void demo_fight_end( void )
{
	Sint32 i ;

	load_cancel( 0 ) ;
	for( i = TASK_SCENE ; i <= TASK_MAX - 1 ; i ++ ) {
		if( i != TASK_KEEP && i != TASK_HUD ) task_kill( i ) ;
	}
	snd_voice_free_all() ;
	snd_stop( SND_STOP_ALL ) ;
	snd_stop( SND_STOP_BGM ) ;
	snd_ext_free() ;
	nlSetBackColor( 0, 0, 0 ) ;
}

void movie_start( void )
{
	nlSpriteFreeTextureOnce( spr_demo_tex, 0, 4 ) ;
	pl_info[0].slot = 2 ;
	pl_info[1].slot = 3 ;
	stg_bank = 1 ;
	next_stage_load() ;
	if( attract_no == PLACE_MOVIE_1 ) conte_load( MOVIE_1 ) ;
	else if( attract_no == PLACE_MOVIE_2 ) conte_load( MOVIE_2 ) ;
	else conte_load( MOVIE_1 ) ;
	pl_info[0].slot = 0 ;
	pl_info[1].slot = 1 ;
	stg_bank = 0 ;
	task_create( movie_task, TASK_SCENE ) ;
}

void movie_task( void )
{
	if( attract_no == PLACE_MOVIE_1 ) conte_main( MOVIE_1 ) ;
	else if( attract_no == PLACE_MOVIE_2 ) conte_main( MOVIE_2 ) ;
	else conte_main( MOVIE_1 ) ;
	snd_voice_free_all() ;
	snd_stop( SND_STOP_BGM ) ;
	snd_ext_free() ;
	rule_off = 0 ;
	game_state = GS_ATTRACT ;
	game_mode = MODE_ATTRACT ;
	mode_sel = MODE_ATTRACT ;
	task_exit() ;
}

/* cuts the movie off */
void movie_end( void )
{
	Sint32 i ;

	if( conte_on != 0 && conte_stop == 0 ) {
		snd_voice_free_all() ;
		snd_stop( SND_STOP_ALL ) ;
		snd_stop( SND_STOP_BGM ) ;
		snd_ext_free() ;
		conte_stop = 1 ;
		nlSetVsyncCount( 1 ) ;
		rule_off = 0 ;
		load_cancel( 0 ) ;
		for( i = TASK_JUDGE ; i <= TASK_MAX - 1 ; i ++ ) {
			if( i != TASK_HUD ) task_kill( i ) ;
		}
		demo_data_load() ;
	}
}

/* the next stage in view_stg, seen by its clip; with next, two of them are passed over */
void view_start( Sint32 next )
{
	CAM_ARG arg ;

	load_wait() ;
	model_tex_free_all() ;
	load_init() ;
	view_time = 0 ;
	view_no %= sizeof( view_stg ) ;
	stg_bank = 0 ;
	show_stg = view_stg[view_no] ;
	view_no ++ ;
	if( next ) {
		if( show_stg == STG_AERIAL_GARDEN || show_stg == STG_DEATH_VALLEY ) {
			show_stg = view_stg[view_no] ;
			view_no ++ ;
		}
	}
	stg_no[stg_bank] = show_stg ;
	load_stg_req( stg_bank, stg_no[stg_bank] ) ;
	load_start( 0 ) ;
	load_wait() ;
	camera_start() ;
	task_create( camera_task, TASK_CAMERA ) ;
	task_create( stg_task, TASK_STG ) ;
	task_create( view_task, TASK_VIEW ) ;
	stg_disp.on = 1 ;
	stg_reload = 1 ;
	memset( &arg, 0, sizeof( arg ) ) ;
	arg.on = 1 ;
	arg.arg = view_clip[show_stg] ;
	arg.flag = CA_NO ;
	camera_set( camera_no(), CK_CLIP, &arg ) ;
	camera_shake_set( camera_no(), SHAKE_OFF ) ;
	intro_done = 0 ;
	fight_stat = FS_PLAY ;
	edge_drop_on = 0 ;
	intro_pl = 0 ;
	announce_no = ANNOUNCE_NONE ;
	game_hold = 0 ;
	stg_burst = 0 ;
	unk_0C25357C = 0 ;
	stg_part_now = 0 ;
	stg_part = 0 ;
	pos_moved[0] = pos_moved[1] = 0.0f ;
	next_stage_load() ;
	pl_info[1].disp = pl_info[0].disp = 0 ;
	view_time = 0 ;
}
