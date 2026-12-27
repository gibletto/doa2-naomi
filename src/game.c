/* The game's flow: game_task runs the attract mode, the title, a game, its continue and the
   record of its result, one step each frame; the start buttons, the credits and the play time. */

#include "types.h"
#include "matrix.h"
#include "nlspr.h"
#include "sega.h"

/* the first of the work, before the headers that declare it: its order is that of the names */
#define MATRIX_MAX		16

MATRIX matrix_stack[MATRIX_MAX] ;
MATRIX unk_0C21A578 ;			/* never used */
Sint32 tex_work[27280] ;
Sint32 render_tex_work[263] ;
Sint32 sprite_work[13104] ;
Sint32 palette_work[256] ;
Uint8 unk_0C2424D4 ;			/* cleared, never read */
Sint32 join_cnt ;
Uint8 conte_on ;
Uint8 conte_busy ;
Uint8 join_conte ;
Uint8 conte_fight ;
Uint32 last_sec ;			/* play_sec as game_time last counted it */

#include "chr_id.h"
#include "task.h"
#include "key.h"
#include "player.h"
#include "angle.h"
#include "system.h"
#include "sound.h"
#include "file.h"
#include "chr_load.h"
#include "command.h"
#include "motion.h"
#include "pllook.h"
#include "gamenow.h"
#include "stg_id.h"
#include "announce.h"
#include "game.h"
#include "continue.h"
#include "attract.h"
#include "fight.h"
#include "judge.h"
#include "hitmap.h"
#include "camera.h"
#include "view.h"
#include "conte.h"
#include "select.h"
#include "ending.h"
#include "name_entry.h"
#include "font.h"
#include "hud.h"
#include "bounce.h"
#include "movedata.h"
#include "screen.h"
#include "stgnow.h"
#include "team.h"
#include "winpose.h"

static void frame_sleep( void ) ;
#pragma inline( frame_sleep )
#pragma inline( game_tex_init )
#pragma inline( game_init, frame_init, state_entry )

/* the debug menus' words (dbg_msg) */
enum {
	DBG_PAUSE, DBG_MAIN_MENU, DBG_CURSOR, DBG_BLANK,
	DBG_EXIT, DBG_CAMERA_MOVE, DBG_LIGHT_MOVE, DBG_FOG, DBG_STG_UNDULATE, DBG_CHAR_POS, DBG_GAME_CONF,	/* the main menu */
	DBG_NECK, DBG_EYE, DBG_SKILL, DBG_SOUND_TEST, DBG_CAMERA_EDIT, DBG_PLURAL_LIGHT, DBG_DEB_ETC,
	DBG_RULE, DBG_FREE, DBG_ON, DBG_OFF, DBG_1P, DBG_2P, DBG_F_BUTTON, DBG_FK_BUTTON, DBG_CHNG, DBG_RESET,
	DBG_BACK_AREA, DBG_LTD, DBG_HIT_AREA, DBG_INPUT_DISP, DBG_STG_BANK, DBG_FIX_DISP, DBG_PUSH_TEST,
	DBG_AIR_TEST, DBG_MORF_STOP,
	DBG_MANCOM, DBG_CHRDISP, DBG_HITP, DBG_TAG_HP, DBG_TIME, DBG_WIN, DBG_COM_LVL, DBG_MAX_7,
	DBG_DIFFICULT, DBG_MAX_3, DBG_TIME_RATE, DBG_AUTO_GUARD,
	DBG_MAX
} ;

#define MAIN_MENU_MAX	( DBG_DEB_ETC - DBG_EXIT + 1 )

/* the lines of the settings' menu */
enum {
	CONF_EXIT, CONF_RULE, CONF_MANCOM, CONF_CHRDISP, CONF_HITP, CONF_TAG_HP, CONF_TIME, CONF_WIN,
	CONF_COM_LVL, CONF_DIFFICULT, CONF_STG_BANK, CONF_TIME_RATE, CONF_AUTO_GUARD
} ;

/* and of the last one */
enum {
	ETC_EXIT, ETC_BACK_AREA, ETC_LTD, ETC_HIT_AREA, ETC_INPUT_DISP, ETC_FIX_DISP, ETC_PUSH_TEST,
	ETC_AIR_TEST, ETC_MORF_STOP
} ;

/* a fighter moved by hand (pos_move) */
#define POS_TURN		0x16C		/* two degrees a frame */
#define POS_SPEED_MIN	0.005F
#define POS_SPEED_MAX	0.06F
#define POS_SPEED_ADD	0.0005F

/* the lines of its menu (pos_menu) */
enum {
	POS_EXIT, POS_RESET, POS_CHNG
} ;

/* a debug menu's cursor */
typedef struct DBG_MENU {
	Uint8	side;			/* 00: moved by left and right */
	Uint8	pl;				/* 01: the player whose lever moves it, 2 for both */
	Uint8	max;			/* 02 */
	Uint8	no;				/* 03 */
} DBG_MENU;

#define TEX_PANEL		417			/* font.c's panels are drawn with it */

#define JOIN_TIME		120			/* the frames a new challenger's words are shown */
#define GAME_OVER_TIME	120
#define CONTINUE_MAX	100			/* continue_num stops there */
#define NAME_COPY		16			/* the letters of a name that move down a ranking with its record */

/* the sizes game_sys_init gives the library */
#define RENDER_TEX_MAX	32
#define SPR_TEX_MAX		0x600
#define COMMON_TEX_MAX	0x600

void pos_speed_set( Sint32 pl ) ;
void pos_speed_y_set( Sint32 pl ) ;
void conf_menu_put( Uint8 no ) ;
void dbg_cursor_put( Uint8 no, Uint8 line ) ;
void etc_menu_put( Uint8 no ) ;
void fight_test_start( void ) ;

#pragma inline( dbg_msg_put, dbg_cursor_put )


/****************************************************************/
/*			Data												*/
/****************************************************************/
/* the stage that a stage's fight can go on to */
Sint8 stg_pair[41] = {
	STG_BLUE_CAVE, STG_WATER_FALL_NIGHT, STG_PAIR_NONE, STG_PAIR_2ND, STG_PAIR_NONE,		/* 0 */
	STG_PAIR_NONE, STG_PAIR_NONE, STG_PAIR_NONE, STG_PAIR_NONE, STG_PAIR_NONE,		/* 5 */
	STG_OPERA2, STG_PAIR_2ND, STG_CHURCH2, STG_PAIR_2ND, STG_PAIR_NONE,		/* 10 */
	STG_WATER_FALL, STG_PAIR_2ND, STG_PAIR_NONE, STG_MIYAMA2, STG_PAIR_NONE,		/* 15 */
	STG_PAIR_NONE, STG_PAIR_NONE, STG_PAIR_2ND, STG_PAIR_NONE, STG_PAIR_NONE,		/* 20 */
	STG_BLUE_CAVE, STG_PAIR_2ND, STG_PAIR_NONE, STG_PAIR_NONE, STG_PAIR_NONE,		/* 25 */
	STG_PAIR_NONE, STG_PAIR_NONE, STG_PAIR_NONE, STG_PAIR_NONE, STG_PAIR_NONE,		/* 30 */
	STG_PAIR_NONE, STG_PAIR_NONE, STG_PAIR_NONE, STG_PAIR_NONE, STG_PAIR_NONE,		/* 35 */
	STG_PAIR_NONE		/* 40 */
} ;

/* a fighter's number among the thirteen a player picks, for the records */
Uint8 chr_sel_no[FIGHTER_MAX] = {
	0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0, 0, 10, 11, 0, 0, 0, 12
} ;

/* not used */
char unk_0C13DDBB[4][16] = { "NUE ", "EHA ", "MI2O", "ABU " } ;

/* counts game_start_check's calls; never read */
Sint32 start_check_cnt = 0 ;

char dbg_msg[DBG_MAX][16] = {
	"Pause!!\n\n", "Main Menu\n", ">> ", "   ",
	"Exit\n", "Camera Move\n", "Light Move\n", "Fog Chng\n",
	"Stg Undulate\n", "Char Pos\n", "Game Conf\n", "Neck Chng\n",
	"Eye Chng\n", "Skill Debg\n", "Sound Test\n", "Camera Edit\n",
	"Plural Light\n", "Deb Etc.", "RULE ", "FREE\n",
	"ON \n", "OFF\n", "1P   ", "2P   ",
	"F Button\n", "F+K Button\n", "CHNG\n", "RESET\n",
	"Back Area  ", "LTD        ", "Hit Area   ", "Input Disp ",
	"Stg Bank Chng", "FixDisp ", "Push Test  ", "Air Test   ",
	"MorfStop ", "MANCOM  ", "CHRDISP ", "HITP    ",
	"TAG HP  ", "Time    ", "WIN     ", "ComLvl",
	"(MAX 7) ", "Difficult", "(MAX 3) ", "TIME 1/100",
	"Auto Guard "
} ;


/****************************************************************/
/*			Work												*/
/****************************************************************/
Uint8 demo_chr_used[DEMO_CHR_MAX] ;
Uint8 demo_tag_used[DEMO_TAG_MAX] ;
Uint8 demo_tag ;
Uint8 title_voice_no ;
Sint8 view_no ;
Sint16 surv_life ;
Uint8 unk_0C2424FC ;
Uint8 match_chr[2][MATCH_MAX][2] ;
Uint8 sec_count_on ;
Uint8 game_mode_old ;			/* only kept up with game_mode; nothing comes of it */
Uint8 unk_0C24252B ;			/* cleared, never read */
Uint8 unk_0C24252C ;			/* cleared, never read */
Uint8 unk_0C24252D ;			/* cleared, never read */
Uint8 unk_0C24252E ;			/* set, never read */
DBG_MENU main_menu ;
Sint32 unk_0C242534 ;			/* never used */
Uint8 pos_on_1p ;				/* the lever is held, */
Uint8 pos_on_2p ;
Float pos_speed_1p ;			/* and how far a frame moves the fighter */
Float pos_speed_2p ;
Sint32 unk_0C242544[2] ;			/* never used */
Sint32 unk_0C24254C ;			/* cleared, never read */
Uint32 unk_0C242550 ;			/* cleared, never read */
Sint32 unk_0C242554 ;			/* set, never read */
Uint8 unk_0C242558 ;			/* cleared, never read */
Uint8 input_disp ;				/* this one, and hit_area_disp to morf_stop: only the debug menus set and show them */
Uint8 unk_0C24255A ;			/* cleared, never read */
Uint8 unk_0C24255B ;			/* set, never read */
Uint8 unk_0C24255C ;			/* set, never read */
Uint8 unk_0C24255D ;			/* cleared, never read */
Uint8 back_area_disp ;
Uint8 ltd_disp ;
Uint8 hit_area_disp ;			/* 0, 1 or 2 */
Uint8 stg_bank_chng ;
Uint8 push_test ;
Uint8 air_test ;
Uint8 morf_stop ;
Uint8 unk_0C242565[2] ;			/* cleared, never read */
NLSPR panel_spr ;			/* a panel as panel_put draws one; never drawn */

#include "dbgdisp.h"		/* here for the work's order */

ATT_INFO att_info[PL_MAX] ;
Uint8 unk_0C242600 ;			/* cleared, never read */
Uint8 unk_0C242601 ;			/* cleared, never read */
Uint8 chr_disp[PL_MAX] ;
Uint8 unk_0C242604 ;			/* cleared, never read */
Sint32 entry_last[PL_MAX] ;			/* each side's entry as the last frame ended; never read */
Sint32 unk_0C242610 ;			/* never used; could be chr_load.c's */


/****************************************************************/
/*			Routines											*/
/****************************************************************/
/* a frame's wait, then conte_on is cleared if the movie or scene has ended */
static void frame_sleep( void )
{
	task_sleep( 1 ) ;
	movie_end_ck() ;
}

/* the game's task: set up, then each frame the step game_state says */
void game_task( void )
{
	setting_check() ;
	game_init() ;
	game_reset( 0 ) ;
	task_create( hud_task, TASK_HUD ) ;
	draw_work_init() ;
	while( 1 ) {
		frame_init() ;
		stg_bits = 0 ;
		frame_sleep() ;
		game_start_check() ;
		switch( game_state ) {
		case GS_ATTRACT :
			state_attract() ;
			break ;
		case GS_SELECT :
			state_select() ;
			break ;
		case GS_PLAY :
			if( join_cnt ) join_main() ;
			else {
				state_play() ;
				if( join_cnt ) join_main() ;
			}
			break ;
		case GS_ENTRY :
			state_entry() ;
			break ;
		case GS_RECORD :
			state_record() ;
			break ;
		}
		game_time() ;
		entry_last[0] = pl_info[0].entry ;
		entry_last[1] = pl_info[1].entry ;
	}
}

/* the libraries and the game's work set up */
void game_init( void )
{
	last_sec = play_sec ;
	game_sys_init() ;
	font_init( 0 ) ;
	hud_item_init( 0 ) ;
	game_vol_set() ;
	game_work_init() ;
	game_data_load() ;
	load_init() ;
}

/* the NAOMI library's drawing set up */
void game_sys_init( void )
{
	nlSetVsyncCount( 1 ) ;
	nlInitMatrix( matrix_stack, MATRIX_MAX ) ;
	nlFreeCommonTextureAll() ;
	nlRenderTextureFreeAll() ;
	nlRenderTextureInit( render_tex_work, RENDER_TEX_MAX ) ;
	nlInitSprite( sprite_work, SPR_TEX_MAX, SPR_TEX_MAX ) ;
	nlInitCommonTexture( tex_work, COMMON_TEX_MAX, 0x800 ) ;
	nlObjPutInit() ;
	nlObjPutInitTexture() ;
	nlObjPutMvInit( 0x80 ) ;
	nlObjPutMvSetMode( 1 ) ;
	nlObjPutMvSetClosingMode( 1 ) ;
	nlUseSameModifier() ;
	nlPrnIndentOn() ;
	nlSetBackColor( 0, 0, 0 ) ;
	nlSetCullingVal( 0.01f ) ;
	nlLightInit() ;
	nlInitPalette( palette_work, 0x80 ) ;
	nlPaletteDirectMode( 1 ) ;
	nlSetPaletteMode( 2 ) ;
}

/* the textures freed and their work set up again */
void game_tex_init( void )
{
	nlFreeCommonTextureAll() ;
	nlRenderTextureFreeAll() ;
	nlRenderTextureInit( render_tex_work, RENDER_TEX_MAX ) ;
	nlInitSprite( sprite_work, SPR_TEX_MAX, SPR_TEX_MAX ) ;
}

/* the game's work cleared */
void game_work_init( void )
{
	Sint32 i ;

	unk_0C242550 = 0 ;
	unk_0C242554 = 0x10000 ;
	stg_no[0] = STG_WHITE_STORM ;
	unk_0C2561C0 = 0 ;
	unk_0C25617F = 0 ;
	stg_box_w = 24.0f ;
	stg_box_d = 24.0f ;
	stg_out_w = 24.0f ;
	stg_out_d = 24.0f ;
	fall_level = 2 ;
	drop_level = DROP_PLAIN ;
	life_dec[0] = 1 ;
	life_dec[1] = 1 ;
	win_need = 1 ;
	time_rate = 60 ;
	game_hold = 0 ;
	fight_stat = FS_START ;
	join_pl = 0 ;
	join_1p = 0 ;
	join_2p = 0 ;
	start_1p = 0 ;
	start_2p = 0 ;
	game_sec[0] = 0 ;
	game_sec[1] = 0 ;
	play_sec_pl[0] = 0 ;
	play_sec_pl[1] = 0 ;
	cont_ok = 1 ;
	cont_sel_ok = backup[0].cont_sel ;
	bounce_ok[0] = 1 ;
	bounce_ok[1] = 1 ;
	stg_disp.on = 1 ;
	game_pairs_clear() ;
	conte_on = 0 ;
	conte_busy = 0 ;
	conte_fight = 0 ;
	play_sec_on[0] = 0 ;
	play_sec_on[1] = 0 ;
	game_mode_old = 0xFF ;
	sec_count_on = 0 ;
	for( i = 0 ; i < DEMO_CHR_MAX ; i ++ ) demo_chr_used[i] = 0 ;
	for( i = 0 ; i < DEMO_TAG_MAX ; i ++ ) demo_tag_used[6] = 0 ;	/* Tecmo's slip: 6 for i, the one after the last */
	demo_tag = 1 ;
	title_voice_no = 0 ;
	view_no = 0 ;
	vs_cnt = 0 ;
	vs_stg02[0] = 0 ;
	vs_stg02[1] = 0 ;
	costume_secret[0] = 0 ;
	costume_secret[1] = 0 ;
	vs_stg_no = 0 ;
	vs_bgm = VS_BGM_MAX - 1 ;
	stg_burst = 0 ;
	start_cont = 0 ;
	intro_pl = 0 ;
	demo_stg_no = 0 ;
	win_pose = 0 ;
	stg_bits = 0 ;
	mono_on = 0 ;
	join_off = 0 ;
	surv_life = life_max_tbl[backup[0].life_surv] ;
	unk_0C2424FC = 0 ;
	cont_sel_on = 0 ;
	story_life[0] = 0 ;
	story_life[1] = 0 ;
}

/* the settings checked, and what is set from them: the sound's volumes, and how many versus matches a player
   may win in a row */
void game_vol_set( void )
{
	setting_check() ;
	if( backup[0].speaker == 0 ) nlsndSystemControl( 8, SND_STEREO_SW, 0 ) ;
	else nlsndSystemControl( 8, SND_MONO_SW, 0 ) ;
	nlsndSystemControl( BANK_BGM, SND_SONG_VOLUME_BIAS, backup[0].bgm_vol ) ;
	nlsndSystemControl( BANK_SYS, SND_SE_VOLUME_BIAS, backup[0].sys_vol ) ;
	nlsndSystemControl( BANK_SE, SND_SE_VOLUME_BIAS, backup[0].se_vol ) ;
	nlsndSystemControl( BANK_EXT, SND_SE_VOLUME_BIAS, backup[0].se_vol ) ;
	nlsndSystemControl( BANK_VOICE, SND_SE_VOLUME_BIAS, backup[0].voice_vol ) ;
	nlsndSystemControl( BANK_VOICE + 1, SND_SE_VOLUME_BIAS, backup[0].voice_vol ) ;
	nlsndSystemControl( BANK_VOICE + 2, SND_SE_VOLUME_BIAS, backup[0].voice_vol ) ;
	nlsndSystemControl( BANK_VOICE + 3, SND_SE_VOLUME_BIAS, backup[0].voice_vol ) ;
	win_limit = backup[0].vs_finish ;
	time_full = 40 ;
}

/* back to the attract mode */
void game_reset( Uint8 demo )
{
	Sint32 i ;

	nlSetBackColor( 0, 0, 0 ) ;
	attract_first = demo ;
	attract_scene_set() ;
	pl_info[0].entry = 0 ;
	pl_info[1].entry = 0 ;
	last_chr[0] = KASUMI ;
	last_costume[0] = 0 ;
	last_chr[1] = AYANE ;
	last_costume[1] = 0 ;
	mode_pl[0] = MODE_ATTRACT ;
	mode_pl[1] = MODE_ATTRACT ;
	vs_cnt = 0 ;
	vs_stg02[0] = 0 ;
	vs_stg02[1] = 0 ;
	costume_secret[0] = 0 ;
	costume_secret[1] = 0 ;
	story_on = 0 ;
	scene_fight = 0 ;
	intro_pl = 0 ;
	play_stat = PLAY_DEMO ;
	win_pose = 0 ;
	join_off = 0 ;
	surv_life = life_max_tbl[backup[0].life_surv] ;
	unk_0C2424FC = 0 ;
	for( i = 0 ; i < MATCH_MAX ; i ++ ) {
		match_chr[0][i][0] = 0 ;
		match_chr[0][i][1] = 0 ;
		match_chr[1][i][0] = 0 ;
		match_chr[1][i][1] = 0 ;
	}
	cont_sel_on = 0 ;
	story_life[0] = 0 ;
	story_life[1] = 0 ;
	snd_voice_free_all() ;
	snd_stop( SND_STOP_ALL ) ;
	snd_stop( SND_STOP_BGM ) ;
	snd_ext_free() ;
	game_mode = MODE_ATTRACT ;
	game_state = GS_ATTRACT ;
	task_create( attract_task, TASK_MODE ) ;
}

/* the seconds played since the last frame counted in the game's play time and the players' */
void game_time( void )
{
	Sint32 n ;

	if( play_sec > last_sec ) {
		n = play_sec - last_sec ;
		if( game_mode == MODE_STORY || game_mode == MODE_TAG || game_mode == MODE_TIME
			|| game_mode == MODE_SURVIVAL || game_mode == MODE_SELECT ) {
			game_sec[0] += n ;
			if( play_stat == PLAY_ONE && ( fight_stat != FS_RESULT || sec_count_on == 1 ) ) {
				if( play_sec_on[0] != 0 ) play_sec_pl[0] += n ;
				if( play_sec_on[1] != 0 ) play_sec_pl[1] += n ;
			}
		}
		last_sec = play_sec ;
	}
}

/* the start of a frame: a unit matrix */
void frame_init( void )
{
	unk_0C253268 = 0 ;
	nlUnitMatrix() ;
}

/* seven pairs set to none; nothing reads them */
void game_pairs_clear( void )
{
	unk_0C2561D1.unk_00[2].unk_00 = 0xFF ;
	unk_0C2561D1.unk_00[2].unk_01 = 0xFF ;
	unk_0C2561D1.unk_00[3].unk_00 = 0xFF ;
	unk_0C2561D1.unk_00[3].unk_01 = 0xFF ;
	unk_0C2561D1.unk_00[4].unk_00 = 0xFF ;
	unk_0C2561D1.unk_00[4].unk_01 = 0xFF ;
	unk_0C2561D1.unk_00[5].unk_00 = 0xFF ;
	unk_0C2561D1.unk_00[5].unk_01 = 0xFF ;
	unk_0C2561D1.unk_00[0].unk_00 = 0xFF ;
	unk_0C2561D1.unk_00[0].unk_01 = 0xFF ;
	unk_0C2561D1.unk_00[1].unk_00 = 0xFF ;
	unk_0C2561D1.unk_00[1].unk_01 = 0xFF ;
	unk_0C2561D1.unk_00[6].unk_00 = 0xFF ;
	unk_0C2561D1.unk_00[6].unk_01 = 0xFF ;
}

/* the attract mode */
void state_attract( void )
{
	if( game_mode_old != game_mode ) game_mode_old = game_mode ;
	if( attract_on != 1 ) {
		task_create( mode_sel_task, TASK_MODE ) ;
		sel_done = 0 ;
		game_state = GS_SELECT ;
		sel_step = SEL_STEP_NONE ;
		game_mode = MODE_SELECT ;
		stage_cnt = 0 ;
		opp_new = 1 ;
		clock_min = 0 ;
		clock_sec = 0 ;
		clock_frm = 0 ;
		win_row = 0 ;
		continue_num = 0 ;
		continue_old = 0 ;
		chain_time = 0 ;
		chain_time_old = 0 ;
		chain_num = 0 ;
		chain_num_old = 0 ;
		surv_score = 0 ;
		surv_score_old = 0 ;
		story_on = 0 ;
		com_new[0] = 1 ;
		com_new[1] = 1 ;
		if( vs_stg_no > VS_STG_MAX - 1 ) vs_stg_no = 0 ;
		if( vs_bgm > VS_BGM_MAX - 1 ) vs_bgm = 0 ;
		game_start() ;
		view_reset() ;
	}
	else {
		/* the demo goes on */
	}
	if( pl_new != 0 ) pl_new = 0 ;
	if( stg_reload != 0 ) stg_reload = 0 ;
}

/* the select screen, till all is chosen (sel_done): then the fight starts */
void state_select( void )
{
	if( game_mode_old != game_mode ) game_mode_old = game_mode ;
	if( sel_done == 1 ) {
		game_mode = mode_sel ;
		game_state = GS_PLAY ;
		task_create( fight_task, TASK_MODE ) ;
	}
	else game_start() ;
	if( pl_new != 0 ) pl_new = 0 ;
	if( stg_reload != 0 ) stg_reload = 0 ;
}

#pragma inline( task_kill_all )

/* a game: a player joins or comes back, or the game ends */
void state_play( void )
{
	Sint32 join ;

	join = 0 ;
	if( game_mode_old != game_mode ) game_mode_old = game_mode ;
	if( game_end != 0 ) {
		scene_fight = 0 ;
		game_end = 0 ;
		pl_info[0].win = 0 ;
		pl_info[1].win = 0 ;
		join_pl = 0 ;
		if( all_clear == 1 || game_mode == MODE_SURVIVAL ) {
			all_clear = 0 ;
			task_kill( TASK_MODE ) ;
			game_state = GS_ENTRY ;
			game_mode = MODE_ENTRY ;
			unk_0C2561C2 = 120 ;
			ending_init() ;
			if( mode_sel != MODE_TIME && mode_sel != MODE_SURVIVAL ) view_reset() ;
		}
		else {
			view_reset() ;
			task_kill_all() ;
			model_tex_free_all() ;
			snd_stop( SND_STOP_BGM ) ;
			snd_voice_free_all() ;
			game_pairs_clear() ;
			game_reset( 0 ) ;
		}
		return ;
	}
	if( play_stat != PLAY_OVER ) {
		if( play_stat == PLAY_CONTINUE ) {
			if( pl_info[0].entry == 1 ) {
				if( join_1p == 1 ) {
					join = 1 ;
					join_1p = 0 ;
					play_stat = PLAY_ONE ;
					cont_on = 0 ;
					game_result( 0 ) ;
					win_row = 0 ;
					joined[0] = 1 ;
				}
			}
			else if( join_2p == 1 ) {
				join = 1 ;
				join_2p = 0 ;
				play_stat = PLAY_ONE ;
				cont_on = 0 ;
				game_result( 1 ) ;
				win_row = 0 ;
				joined[1] = 1 ;
			}
			if( join == 1 ) {
				com_new[0] = 1 ;
				com_new[1] = 1 ;
				game_continue() ;
			}
		}
		else {
			if( pl_info[0].entry == 1 ) {
				if( pl_info[1].entry == 0 ) {
					if( join_2p == 1 ) {
						join_2p = 0 ;
						pl_info[1].entry = 1 ;
						join_pl = 2 ;
						play_stat = PLAY_TWO ;
						joined[1] = 1 ;
						join = 1 ;
						game_time_add( 1 ) ;
						vs_cnt ++ ;
					}
					else {
						join_pl = 0 ;
						play_stat = PLAY_ONE ;
					}
				}
			}
			else if( join_1p == 1 ) {
				join_1p = 0 ;
				pl_info[0].entry = 1 ;
				join_pl = 1 ;
				play_stat = PLAY_TWO ;
				joined[0] = 1 ;
				join = 1 ;
				game_time_add( 1 ) ;
				vs_cnt ++ ;
			}
			else {
				join_pl = 0 ;
				play_stat = PLAY_ONE ;
			}
			if( join == 1 ) {
				join_cnt = JOIN_TIME ;
				clock_min = clock_min_old ;
				clock_sec = clock_sec_old ;
				clock_frm = clock_frm_old ;
				clock_cnt = clock_cnt_old ;
				chain_time = chain_time_old ;
				chain_num = chain_num_old ;
				surv_score = surv_score_old ;
			}
		}
	}
	if( pl_new != 0 ) pl_new = 0 ;
	if( stg_reload != 0 ) stg_reload = 0 ;
}

/* a game given up: back to the attract mode. Nothing calls it */
void state_quit( void )
{
	if( game_mode_old != game_mode ) game_mode_old = game_mode ;
	if( game_end ) {
		game_end = 0 ;
		task_kill_all() ;
		model_tex_free_all() ;
		snd_stop( SND_STOP_BGM ) ;
		snd_voice_free_all() ;
		game_reset( 0 ) ;
	}
	else {
		if( pl_new != 0 ) pl_new = 0 ;
		if( stg_reload != 0 ) stg_reload = 0 ;
	}
}

/* a record's name entered */
void state_entry( void )
{
	if( ending_main() ) {
		game_state = GS_RECORD ;
		game_mode = MODE_RECORD ;
		win_pose = 0 ;
		mono_on = 0 ;
	}
	if( pl_new != 0 ) pl_new = 0 ;
	if( stg_reload != 0 ) stg_reload = 0 ;
}

/* the record kept in its ranking, then back to the attract mode */
void state_record( void )
{
	Sint32 n ;
	Sint32 i, j ;
	Uint32 time ;

	n = rank_place() ;
	if( n < RANK_MAX ) {
		if( mode_sel == MODE_TIME ) {
			time = clock_min * 3600 + clock_sec * 60 + clock_frm ;
			for( i = RANK_MAX - 1 ; n < i ; i -- ) {
				backup[0].rank_time_att[i].score = backup[0].rank_time_att[i - 1].score ;
				backup[0].rank_time_att[i].chr = backup[0].rank_time_att[i - 1].chr ;
				for( j = 0 ; j < NAME_COPY ; j ++ ) backup[0].rank_time_att[i].name[j] = backup[0].rank_time_att[i - 1].name[j] ;
			}
			backup[0].rank_time_att[n].score = time ;
			backup[0].rank_time_att[n].chr = sel_chr[game_pl][0] ;
		}
		else if( mode_sel == MODE_SURVIVAL ) {
			for( i = RANK_MAX - 1 ; n < i ; i -- ) {
				backup[0].rank_surv[i].score = backup[0].rank_surv[i - 1].score ;
				backup[0].rank_surv[i].win = backup[0].rank_surv[i - 1].win ;
				backup[0].rank_surv[i].chr = backup[0].rank_surv[i - 1].chr ;
				for( j = 0 ; j < NAME_COPY ; j ++ ) backup[0].rank_surv[i].name[j] = backup[0].rank_surv[i - 1].name[j] ;
			}
			backup[0].rank_surv[n].score = surv_score ;
			backup[0].rank_surv[n].win = stage_cnt ;
			backup[0].rank_surv[n].chr = sel_chr[game_pl][0] ;
		}
		name_entry_init() ;
		while( name_entry_main( mode_sel, n ) == 0 ) task_sleep( 1 ) ;
		backup_date_save() ;
		nlaUpdateTotalTime() ;
	}
	if( mode_sel != MODE_STORY ) {
		announce_no = ANNOUNCE_GAME_OVER ;
		snd_se( VOICE_GAME_OVER ) ;
		for( i = 0 ; i < GAME_OVER_TIME ; i ++ ) task_sleep( 1 ) ;
	}
	view_reset() ;
	task_kill_all() ;
	model_tex_free_all() ;
	snd_stop( SND_STOP_BGM ) ;
	snd_voice_free_all() ;
	game_pairs_clear() ;
	game_reset( 0 ) ;
}

/* every task but this one, TASK_KEEP and the 2D drawing's ended */
void task_kill_all( void )
{
	Uint8 i ;

	for( i = TASK_MODE ; i <= TASK_MAX - 1 ; i ++ ) {
		if( i != TASK_KEEP && i != TASK_HUD ) task_kill( i ) ;
	}
}

#pragma inline( game_pause, game_restart )

/* the game's tasks held */
void game_pause( void )
{
	task_pause( TASK_MODE ) ;
	task_pause( TASK_PL ) ;
	task_pause( TASK_CMD ) ;
	task_pause( TASK_JUDGE ) ;
	task_pause( TASK_PL_POS ) ;
	game_hold = 1 ;
}

/* and let go */
void game_restart( void )
{
	task_restart( TASK_MODE ) ;
	task_restart( TASK_PL ) ;
	task_restart( TASK_CMD ) ;
	task_restart( TASK_JUDGE ) ;
	task_restart( TASK_PL_POS ) ;
	game_hold = 0 ;
}

#pragma inline( coin_use )

/* the start buttons: what a credit is asked for now, and a player's start or continue paid for */
void game_start_check( void )
{
	Sint32 pl ;
	Sint32 ok ;

	if( game_state != GS_ATTRACT ) {
		if( join_1p == 1 ) join_1p = 0 ;
		if( join_2p == 1 ) join_2p = 0 ;
	}
	if( game_hold == 1 ) return ;
	if( credit.free_play == 1 ) ;		/* free play: no credit sequence to set */
	else {
		if( game_state == GS_PLAY ) {
			if( play_stat == PLAY_CONTINUE && cont_ok == 1 ) {
				if( credit.chute_type == CHUTE_EACH ) {
					if( pl_info[0].entry == 1 ) nlaChangeCreditSequence( 0, COST_CONTINUE ) ;
					else nlaChangeCreditSequence( 1, COST_CONTINUE ) ;
				}
				else nlaChangeCreditSequence( 0, COST_CONTINUE ) ;
			}
			else if( play_stat == PLAY_ONE && cont_on == 1 && cont_sel_on == 0 ) {
				if( credit.chute_type == CHUTE_EACH ) {
					if( pl_info[0].entry == 0 ) nlaChangeCreditSequence( 0, COST_CONTINUE ) ;
					else nlaChangeCreditSequence( 1, COST_CONTINUE ) ;
				}
				else nlaChangeCreditSequence( 0, COST_CONTINUE ) ;
			}
			else if( play_stat == PLAY_ONE ) {
				if( credit.chute_type == CHUTE_EACH ) {
					if( pl_info[0].entry == 0 ) nlaChangeCreditSequence( 0, COST_START ) ;
					else nlaChangeCreditSequence( 1, COST_START ) ;
				}
				else nlaChangeCreditSequence( 0, COST_START ) ;
			}
		}
		else if( game_state == GS_ATTRACT ) {
			nlaChangeCreditSequence( 0, COST_START ) ;
			nlaChangeCreditSequence( 1, COST_START ) ;
		}
		else if( game_state == GS_SELECT ) {
			nlaChangeCreditSequence( 0, COST_START ) ;
			nlaChangeCreditSequence( 1, COST_START ) ;
		}
	}
	start_check_cnt ++ ;
	for( pl = 0 ; pl < PL_MAX ; pl ++ ) {
		if( join_1p == 1 ) return ;
		ok = 0 ;
		if( key[pl].trg & KEY_START ) {
			if( game_state == GS_PLAY ) {
				if( play_stat == PLAY_CONTINUE && cont_ok == 1 ) {
					if( pl_info[pl].entry == 1 ) {
						ok = coin_use( pl, COST_CONTINUE ) ;
						if( ok ) {
							if( cont_sel_ok == 0 ) {
								if( game_mode == MODE_STORY ) backup[0].credit_story += credit.cost[COST_CONTINUE] ;
								else backup[0].credit_time += credit.cost[COST_CONTINUE] ;
							}
							else start_cont = 1 ;
						}
					}
				}
				else if( play_stat == PLAY_ONE && cont_sel_on == 0 && cont_on == 1 ) {
					if( pl_info[pl].entry == 0 ) {
						ok = coin_use( pl, COST_CONTINUE ) ;
						if( ok ) start_cont = 1 ;
					}
				}
				else if( play_stat == PLAY_ONE ) {
					if( ( fight_stat == FS_END || fight_stat == FS_REPLAY || fight_stat == FS_RESULT ) && join_off == 1 ) ;		/* too late to come in */
					else {
						if( pl_info[pl].entry == 0 ) {
							ok = coin_use( pl, COST_START ) ;
							if( ok ) start_cont = 0 ;
						}
					}
				}
			}
			else if( game_state == GS_ATTRACT ) {
				if( pl_info[pl ^ 1].entry == 1 ) return ;
				if( credit.free_play == 1 ) {
					ok = coin_use( pl, COST_START ) ;
					if( ok ) start_cont = 0 ;
				}
				else if( attract_scene == SCENE_VIEW ) {
					ok = coin_use( pl, COST_START ) ;
					if( ok ) start_cont = 0 ;
				}
			}
			else if( game_state == GS_SELECT && sel_step >= SEL_STEP_CHR ) {
				if( pl_info[pl].entry == 0 ) {
					ok = coin_use( pl, COST_START ) ;
					if( ok ) start_cont = 0 ;
				}
			}
			if( ok == 1 ) {
				if( pl == 0 ) {
					join_1p = 1 ;
					start_1p = 1 ;
					play_sec_pl[0] = 0 ;
				}
				else {
					join_2p = 1 ;
					start_2p = 1 ;
					play_sec_pl[1] = 0 ;
				}
				if( ( key[pl].on & KEY_B1 ) && ( key[pl].on & KEY_B3 ) && ( key[pl].on & KEY_B2 ) ) vs_stg02[pl] = 1 ;
				else {
					vs_stg02[pl] = 0 ;
					if( ( key[pl].on & KEY_B3 ) && ( key[pl].on & KEY_B2 ) ) costume_secret[pl] = 1 ;
					else costume_secret[pl] = 0 ;
				}
				story_life[pl] = backup[0].life_story + 1 ;
			}
		}
	}
}

/* a player's start or continue paid for: 1 when it is, always with free play */
Sint32 coin_use( Sint32 pl, Sint32 n )
{
	Sint32 ret ;

	if( credit.free_play != 1 ) ret = nlaCheckCreditEnough( pl, n ) ;
	else ret = 1 ;
	return ret ;
}

/* the players who pressed start join */
void game_start( void )
{
	if( join_1p == 1 && join_2p == 1 ) {
		join_1p = 0 ;
		join_2p = 0 ;
		pl_info[0].entry = 1 ;
		pl_info[1].entry = 1 ;
		joined[0] = 1 ;
		joined[1] = 1 ;
		main_pl = game_pl ;
		play_stat = PLAY_TWO ;
		vs_cnt ++ ;
		game_time_add( 1 ) ;
	}
	else {
		if( join_1p == 1 ) {
			join_1p = 0 ;
			pl_info[0].entry = 1 ;
			joined[0] = 1 ;
			if( pl_info[1].entry == 0 ) {
				play_stat = PLAY_ONE ;
				main_pl = 0 ;
			}
			else {
				play_stat = PLAY_TWO ;
				main_pl = 1 ;
				game_time_add( 1 ) ;
				vs_cnt ++ ;
			}
		}
		if( join_2p == 1 ) {
			join_2p = 0 ;
			pl_info[1].entry = 1 ;
			joined[1] = 1 ;
			if( pl_info[0].entry == 0 ) {
				play_stat = PLAY_ONE ;
				main_pl = 1 ;
			}
			else {
				play_stat = PLAY_TWO ;
				main_pl = 0 ;
				game_time_add( 1 ) ;
				vs_cnt ++ ;
			}
		}
	}
	if( play_stat ) ;		/* tested, and nothing done */
}

/* the game goes on with the players in it */
void game_continue( void )
{
	Uint8 i, j ;
	Uint8 from, to ;

	pl_info[0].win = 0 ;
	pl_info[1].win = 0 ;
	if( cont_sel_ok == 0 && play_stat == PLAY_ONE ) {
		task_kill_all() ;
		task_sleep( 1 ) ;
		if( join_pl == 0 ) {
			if( pl_info[0].entry == 1 && pl_info[1].entry == 1 ) {
				from = 0 ;
				to = 1 ;
			}
			else if( pl_info[0].entry == 1 && pl_info[1].entry == 0 ) {
				from = 0 ;
				to = 0 ;
			}
			else if( pl_info[0].entry == 0 && pl_info[1].entry == 1 ) {
				from = 1 ;
				to = 1 ;
			}
		}
		else if( join_pl == 1 ) {
			from = 0 ;
			to = 0 ;
		}
		else {
			from = 1 ;
			to = 1 ;
		}
		for( i = from ; to >= i ; i ++ ) {
			pl_info[i].chr = last_chr[i] ;
			pl_info[i].costume = last_costume[i] ;
			if( game_mode == MODE_TAG ) {
				for( j = 0 ; sel_num[i] > j ; j ++ ) {
					team_chr[i][j] = sel_chr[i][j] ;
					team_costume[i][j] = sel_costume[i][j] ;
				}
			}
			else {
				/* one fighter a side: nothing more */
			}
		}
		unk_0C2424D4 = 0 ;
		game_state = GS_PLAY ;
		task_create( fight_task, TASK_MODE ) ;
	}
	else {
		task_kill_all() ;
		task_sleep( 1 ) ;
		unk_0C2424D4 = 0 ;
		game_mode = MODE_SELECT ;
		game_state = GS_SELECT ;
		sel_done = 0 ;
		task_create( mode_sel_task, TASK_MODE ) ;
		sel_step = SEL_STEP_NONE ;
	}
}

/* someone comes in on the other's game: the game is held and the words shown, then the fighters are chosen */
void join_main( void )
{
	Uint8 pl ;

	if( join_cnt == JOIN_TIME ) {
		join_conte = conte_on ;
		if( fight_stat != FS_RESULT ) snd_stop( SND_STOP_SE ) ;
		else {
			pl = win_pl ;
			if( win_pl == WIN_DRAW ) pl = main_pl ;
			snd_chr_voice( pl ^ 1, pl_info[pl ^ 1].chr ) ;
		}
		nlsndSystemControl( BANK_BGM, SND_SONG_VOLUME_BIAS, -50 ) ;
		while( pl_wait[0].busy != 0 || pl_wait[1].busy != 0 ) {
			frame_sleep() ;
		}
		if( game_hold ) game_restart() ;
		load_cancel( 0 ) ;
		if( fight_stat == FS_LOAD ) task_kill_all() ;
		else if( fight_stat == FS_REPLAY || ( game_mode == MODE_TAG && fight_stat == FS_START && intro_pl ) ) game_pause() ;
		else {
			if( conte_on == 0 ) task_pause( TASK_CMD ) ;
			task_pause( TASK_JUDGE ) ;
			task_pause( TASK_MODE ) ;
		}
		if( join_pl == 1 ) {
			announce_no = ANNOUNCE_CHALLENGER_1P ;
			snd_se( VOICE_CHALLENGER ) ;
		}
		else {
			announce_no = ANNOUNCE_CHALLENGER_2P ;
			snd_se( VOICE_CHALLENGER ) ;
		}
	}
	join_cnt -- ;
	if( conte_on ) {
		if( nl_vwait_count != 1 ) {
			if( join_cnt > 0 ) join_cnt -- ;
		}
	}
	if( join_cnt <= 0 ) {
		if( conte_on != 0 ) {
			task_restart( TASK_SCENE ) ;
			conte_stop = 1 ;
			frame_sleep() ;
			camera_script_set( -1 ) ;
			while( conte_on != 0 ) {
				frame_sleep() ;
			}
			next_stage_load() ;
		}
		rule_off = 0 ;
		nlSetVsyncCount( 1 ) ;
		game_hold = 0 ;
		game_state = GS_SELECT ;
		if( cont_on == 1 ) {
			cont_on = 0 ;
			game_continue() ;
			win_pose = 0 ;
			scene_fight = 0 ;
			join_off = 0 ;
		}
		else {
			task_kill_all() ;
			snd_voice_free_all() ;
			model_tex_free_all() ;
			game_pairs_clear() ;
			pl_info[0].disp = 1 ;
			pl_info[1].disp = 1 ;
			stg_disp.on = 1 ;
			game_mode = MODE_SELECT ;
			game_state = GS_SELECT ;
			sel_done = 0 ;
			task_create( mode_sel_task, TASK_MODE ) ;
			game_hold = 0 ;
			win_pose = 0 ;
			scene_fight = 0 ;
			join_off = 0 ;
			sel_step = SEL_STEP_NONE ;
		}
	}
	else {
		if( conte_on == 0 ) {
			task_pause( TASK_CMD ) ;
			if( join_conte != 0 ) {
				pl_info[0].disp = 0 ;
				pl_info[1].disp = 0 ;
				stg_disp.on = 0 ;
			}
		}
		join_conte = conte_on ;
		if( pl_new != 0 ) pl_new = 0 ;
		if( stg_reload != 0 ) stg_reload = 0 ;
	}
}

/* the play time counted in the records; pl isn't used */
void game_time_add( Sint32 pl )
{
	backup[0].sec_all += game_sec[0] ;
	if( game_mode == MODE_STORY ) backup[0].sec_story += game_sec[0] ;
	else if( game_mode == MODE_TIME ) backup[0].sec_time += game_sec[0] ;
	else if( game_mode == MODE_TAG ) backup[0].sec_tag += game_sec[0] ;
	else if( game_mode == MODE_SURVIVAL ) backup[0].sec_surv += game_sec[0] ;
	game_sec[0] = 0 ;
}

/* a game that its player goes on from with a continue, counted in the records */
void game_result( Sint32 pl )
{
	BACKUP *p ;
	Sint32 n ;

	p = backup ;
	game_sec[0] += game_sec[1] ;
	game_sec[1] = 0 ;
	p->sec_all += game_sec[0] ;
	if( game_mode == MODE_STORY || game_mode == MODE_TIME || game_mode == MODE_SURVIVAL ) {
		p->use_chr[chr_sel_no[pl_info[pl].chr]] ++ ;
	}
	else if( game_mode == MODE_TAG ) {
		n = tag_pair_find( team_chr[pl][0], team_chr[pl][1] ) ;
		backup[0].use_team[n] ++ ;
	}
	if( game_mode == MODE_STORY || game_mode == MODE_TIME || game_mode == MODE_TAG ) {
		if( continue_num < CONTINUE_MAX ) continue_num ++ ;
	}
	n = game_sec[0] / LEN_UNIT ;
	if( n > LEN_MAX - 1 ) n = LEN_MAX - 1 ;
	if( game_mode == MODE_STORY ) {
		p->cnt_story ++ ;
		p->sec_story += game_sec[0] ;
		p->len_sec_story += game_sec[0] ;
		p->len_story[n] ++ ;
		p->rec_story[stage_cnt].num ++ ;
		p->rec_story[stage_cnt].cont ++ ;
	}
	if( game_mode == MODE_TIME ) {
		p->cnt_time ++ ;
		p->sec_time += game_sec[0] ;
		p->len_sec_time += game_sec[0] ;
		p->len_time[n] ++ ;
		p->rec_time[stage_cnt].num ++ ;
		p->rec_time[stage_cnt].cont ++ ;
	}
	if( game_mode == MODE_TAG ) {
		p->cnt_tag ++ ;
		p->sec_tag += game_sec[0] ;
		p->len_sec_tag += game_sec[0] ;
		p->len_tag[n] ++ ;
		p->rec_tag[stage_cnt].num ++ ;
		p->rec_tag[stage_cnt].cont ++ ;
	}
	if( game_mode == MODE_SURVIVAL ) {
		p->cnt_surv ++ ;
		p->sec_surv += game_sec[0] ;
		p->len_sec_surv += game_sec[0] ;
		p->len_surv[n] ++ ;
		p->rec_surv[stage_cnt].num ++ ;
		p->rec_surv[stage_cnt].cont ++ ;
	}
	game_sec[0] = 0 ;
}

/* a versus game's winner counted against the loser */
void game_win_count( void )
{
	Uint8 win, lose ;
	Sint32 res ;
	Uint8 win_no, lose_no ;
	Uint8 pair ;

	res = win_pl ;
	if( res != WIN_DRAW ) {
		win = 0 ;
		lose = 1 ;
		if( res ) {
			lose = 0 ;
			win = 1 ;
		}
		if( game_mode != MODE_TAG ) {
			win_no = chr_sel_no[pl_info[win].chr] ;
			lose_no = chr_sel_no[pl_info[lose].chr] ;
			backup[0].win_chr[win_no][lose_no] ++ ;
		}
		else {
			pair = tag_pair_find( team_chr[win][0], team_chr[win][1] ) ;
			backup[0].team_win[pair] ++ ;
		}
	}
}

/* the place a record takes in its ranking, RANK_MAX for none */
Sint32 rank_place( void )
{
	Sint32 i ;
	Uint32 j ;
	Uint32 time ;
	RANK *rank ;
	RANK_SURV *surv ;
	Uint32 score ;

	i = 0xFF ;
	switch( mode_sel ) {
	case MODE_TIME : {
		rank = backup[0].rank_time_att ;
		time = clock_min * 3600 + clock_sec * 60 + clock_frm ;
		for( i = 0 ; i < RANK_MAX ; i ++ ) {
			if( time <= rank[i].score ) break ;
		}
		if( i == 0 ) {
			for( j = 0 ; j < STAGE_TIME_MAX ; j ++ ) backup[0].best_stage_time[BEST_TIME][j] = stage_time[j] ;
		}
		break ;
	}
	case MODE_SURVIVAL :
		surv = backup[0].rank_surv ;
		i = 0 ;
		score = surv_score ;
		for( ; i < RANK_MAX ; i ++ ) {
			if( score > surv[i].score || ( score == surv[i].score && stage_cnt >= surv[i].win ) ) break ;
		}
		break ;
	}
	return i ;
}

#pragma inline( partner_slot, movie_end_ck )

/* the data slot of a player's partner */
Uint8 partner_slot( Uint8 pl )
{
	Uint8 no ;
	Uint8 slot ;

	no = pl_info[pl].slot >> 1 ;
	slot = pl + ( ( no ^ 1 ) << 1 ) ;
	return slot ;
}

/* a side's two characters change over, each with the life it has left */
Uint8 tag_change( Uint8 pl )
{
	Uint8 slot ;
	Uint8 no ;

	slot = partner_slot( pl ) ;
	no = slot >> 1 ;
	pl_info[pl].slot = slot ;
	pl_info[pl].chr = team_chr[pl][no] ;
	pl_info[pl].costume = team_costume[pl][no] ;
	tag_life[pl][no ^ 1] = pl_info[pl].life ;
	pl_info[pl].life = tag_life[pl][no] ;
	return slot ;
}

/* the movie or scene, once it has ended */
void movie_end_ck( void )
{
	if( conte_on == 1 && conte_busy == 0 ) conte_on = conte_busy ;
}

/* cuts it off, and waits until it has */
void movie_cut( void )
{
	conte_stop = 1 ;
	frame_sleep() ;
	camera_script_set( -1 ) ;
	while( conte_on != 0 ) {
		frame_sleep() ;
	}
	rule_off = 0 ;
	nlSetVsyncCount( 1 ) ;
}

/* everything stopped and set up again, as when the game is switched on */
void game_soft_reset( void )
{
	Uint8 i ;

	while( load.run == 1 ) task_sleep( 1 ) ;
	snd_voice_free_all() ;
	snd_stop( SND_STOP_ALL ) ;
	snd_stop( SND_STOP_BGM ) ;
	snd_ext_free() ;
	cmd_place_end() ;
	for( i = TASK_MODE ; i <= TASK_MAX - 1 ; i ++ ) task_kill( i ) ;
	join_1p = 0 ;
	join_2p = 0 ;
	join_pl = 0 ;
	task_sleep( 1 ) ;
	nlSetVsyncCount( 1 ) ;
	game_tex_init() ;
	game_vol_set() ;
	game_work_init() ;
	load_init() ;
	game_data_load() ;
	game_reset( 0 ) ;
	task_create( hud_task, TASK_HUD ) ;
}

/* it is done by holding the second player's start and all three buttons */
void game_soft_reset_ck( void )
{
	if( ( key[1].on & KEY_START ) && ( key[1].on & KEY_B1 ) && ( key[1].on & KEY_B2 ) && ( key[1].on & KEY_B3 ) ) game_soft_reset() ;
}

/* the drawing's flags and the training mode's work, as they start */
void draw_work_init( void )
{
	Sint32 i, j ;

	unk_0C24252D = 0 ;
	unk_0C24252E = 30 ;
	unk_0C24254C = 0 ;
	main_menu.side = 0 ;
	main_menu.pl = 0 ;
	main_menu.max = MAIN_MENU_MAX ;
	main_menu.no = 0 ;
	unk_0C242565[0] = 0 ;
	unk_0C242565[1] = 0 ;
	unk_0C242558 = 0 ;
	input_disp = 0 ;
	unk_0C24255A = 0 ;
	unk_0C24255B = 1 ;
	unk_0C24255C = 1 ;
	unk_0C24255D = 0 ;
	back_area_disp = 0 ;
	ltd_disp = 0 ;
	hit_area_disp = 0 ;
	unk_0C242600 = 0 ;
	unk_0C242601 = 0 ;
	chr_disp[0] = 1 ;
	chr_disp[1] = 1 ;
	stg_bank_chng = 0 ;
	push_test = 0 ;
	air_test = 0 ;
	morf_stop = 0 ;
	rule_off = 0 ;
	for( i = 0 ; i < PL_MAX ; i ++ ) {
		att_info[i].kind = INFO_HIGH ;
		att_info[i].damage = 0 ;
		att_info[i].unk_18 = 0 ;
		att_info[i].rate = 1 ;
		att_info[i].unk_20 = 0 ;
		att_info[i].reach = 0 ;
		att_info[i].lever_end = 0 ;
		att_info[i].opp_back = 0 ;
		att_info[i].throw_ng = 0 ;
		att_info[i].rank = 0 ;
		att_info[i].hold_no = HOLD_NONE ;
		for( j = 0 ; j < ( Sint32 )sizeof( att_info[i].unk_01 ) ; j ++ ) att_info[i].unk_01[j] = 0xFF ;
	}
	panel_spr.tex = TEX_PANEL ;
	panel_spr.z = 0.1 ;
	panel_spr.u0 = 0 ;
	panel_spr.v0 = 0 ;
	panel_spr.u1 = 1 ;
	panel_spr.v1 = 1 ;
	panel_spr.ang = 0 ;
	panel_spr.alpha = 0.5 ;
	panel_spr.trans = NLSPR_TRNSL ;
	panel_spr.attr = 0 ;
	unk_0C242604 = 0 ;
	unk_0C24252B = 0 ;
	unk_0C24252C = 0 ;
}

/* What is left of the development board's pause menus: nothing calls them, and some are empty. */
void dbg_empty_1( void )
{
}

void dbg_empty_2( void )
{
}

void dbg_msg_put( Sint32 no )
{
	nlPrintf( "%s", dbg_msg[no] ) ;
}

void dbg_empty_3( void )
{
}

/* the lever moves a menu's cursor, round its ends */
void dbg_menu_move( DBG_MENU *menu )
{
	Sint32 pl1, pl2 ;

	if( menu->pl == 0 ) {
		pl1 = 0 ;
		pl2 = 0 ;
	}
	else if( menu->pl == 1 ) {
		pl1 = 1 ;
		pl2 = 1 ;
	}
	else {
		pl1 = 1 ;
		pl2 = 0 ;
	}
	if( menu->side == 0 ) {
		if( ( key[pl1].trg & KEY_UP ) | ( key[pl2].trg & KEY_UP ) ) {
			if( menu->no > 0 ) menu->no -- ;
			else menu->no = menu->max - 1 ;
		}
		else if( ( key[pl1].trg & KEY_DOWN ) | ( key[pl2].trg & KEY_DOWN ) ) {
			if( menu->max - 1 > menu->no ) menu->no ++ ;
			else menu->no = 0 ;
		}
	}
	else {
		if( ( key[pl1].trg & KEY_RIGHT ) | ( key[pl2].trg & KEY_RIGHT ) ) {
			if( menu->no > 0 ) menu->no -- ;
			else menu->no = menu->max - 1 ;
		}
		else if( ( key[pl1].trg & KEY_LEFT ) | ( key[pl2].trg & KEY_LEFT ) ) {
			if( menu->max - 1 > menu->no ) menu->no ++ ;
			else menu->no = 0 ;
		}
	}
}

/* the main menu written, the cursor before the item picked */
void main_menu_put( void )
{
	Sint32 i ;

	for( i = 0 ; i < MAIN_MENU_MAX ; i ++ ) {
		if( i != main_menu.no ) dbg_msg_put( DBG_BLANK ) ;
		else dbg_msg_put( DBG_CURSOR ) ;
		dbg_msg_put( DBG_EXIT + i ) ;
	}
}

/* the fighters' places: 1 when it is left */
Sint32 pos_menu( Uint8 no )
{
	Sint32 ret ;

	ret = 0 ;
	nlPrintf( "ChrPos Mode\n" ) ;
	switch( no ) {
	case POS_EXIT :
		dbg_msg_put( DBG_CURSOR ) ;
		dbg_msg_put( DBG_EXIT ) ;
		dbg_msg_put( DBG_BLANK ) ;
		dbg_msg_put( DBG_RESET ) ;
		dbg_msg_put( DBG_BLANK ) ;
		dbg_msg_put( DBG_CHNG ) ;
		if( key[PL_MAX].trg & KEY_BUTTON ) ret = 1 ;
		break ;
	case POS_RESET :
		dbg_msg_put( DBG_BLANK ) ;
		dbg_msg_put( DBG_EXIT ) ;
		dbg_msg_put( DBG_CURSOR ) ;
		dbg_msg_put( DBG_RESET ) ;
		dbg_msg_put( DBG_BLANK ) ;
		dbg_msg_put( DBG_CHNG ) ;
		if( key[PL_MAX].trg & KEY_BUTTON ) {
			pl_info[0].x = -1 ;
			pl_info[0].y = 1 ;
			pl_info[0].z = 0 ;
			pl_info[1].x = 1 ;
			pl_info[1].y = 1 ;
			pl_info[1].z = 0 ;
			ret = 1 ;
		}
		break ;
	case POS_CHNG :
		dbg_msg_put( DBG_BLANK ) ;
		dbg_msg_put( DBG_EXIT ) ;
		dbg_msg_put( DBG_BLANK ) ;
		dbg_msg_put( DBG_RESET ) ;
		dbg_msg_put( DBG_CURSOR ) ;
		dbg_msg_put( DBG_CHNG ) ;
		break ;
	}
	return ret ;
}

/* the fighters moved by hand: with a button held along the view, with another up and down, with
   both the pair turned about its middle, with neither one turned */
void pos_move( void )
{
	PL_INFO *p ;
	PL_INFO *p0, *p1 ;
	Sint32 i ;
	Sint32 ang, turn ;
	Float mid_x, mid_z ;
	Float half ;

	if( ( key[0].on & KEY_B2 ) && ( key[0].on & KEY_B3 ) ) {
		p0 = &pl_info[0] ;
		p1 = &pl_info[1] ;
		ang = fatan2( - p1->z + p0->z, p1->x - p0->x ) ;
		mid_x = ( p0->x + p1->x ) * 0.5f ;
		mid_z = ( p0->z + p1->z ) * 0.5f ;
		turn = 0 ;
		if( key[0].on & KEY_LEFT ) turn = - POS_TURN ;
		if( key[0].on & KEY_RIGHT ) turn = POS_TURN ;
		if( turn != 0 ) {
			half = pl_dist * 0.5f ;
			ang += turn ;
			for( i = 0 ; i < PL_MAX ; i ++ ) {
				if( i == 1 ) ang = ang + DEG( 180 ) ;
				ang = ang & 0xFFFF ;
				p = &pl_info[i] ;
				p->x = mid_x - half * fsca_cos( ang ) ;
				p->z = mid_z + half * fsca_sin( ang ) ;
				if( p->fall != FALL_FLY ) p->y = floor_y( p->x, p->z ) ;
				p->ang = p->ang + turn ;
				p->dir = p->ang ;
				skel_ang_keep[i] += turn ;
				look[i].ang_y += turn ;
			}
		}
	}
	else if( key[0].on & KEY_B2 ) {
		pos_speed_set( 0 ) ;
		if( key[0].on & KEY_UP ) {
			pl_info[0].x -= fsca_sin( cam_ang_y ) * pos_speed_1p ;
			pl_info[0].z -= fsca_cos( cam_ang_y ) * pos_speed_1p ;
		}
		if( key[0].on & KEY_DOWN ) {
			pl_info[0].x += fsca_sin( cam_ang_y ) * pos_speed_1p ;
			pl_info[0].z += fsca_cos( cam_ang_y ) * pos_speed_1p ;
		}
		if( key[0].on & KEY_LEFT ) {
			pl_info[0].x -= fsca_cos( cam_ang_y ) * pos_speed_1p ;
			pl_info[0].z += fsca_sin( cam_ang_y ) * pos_speed_1p ;
		}
		if( key[0].on & KEY_RIGHT ) {
			pl_info[0].x += fsca_cos( cam_ang_y ) * pos_speed_1p ;
			pl_info[0].z -= fsca_sin( cam_ang_y ) * pos_speed_1p ;
		}
	}
	else if( key[0].on & KEY_B3 ) {
		pos_speed_y_set( 0 ) ;
		if( key[0].on & KEY_UP ) pl_info[0].y += pos_speed_1p ;
		if( key[0].on & KEY_DOWN ) pl_info[0].y -= pos_speed_1p ;
	}
	else {
		/* Tecmo's slip: p is not set here */
		if( key[0].on & KEY_LEFT ) {
			skel_ang_keep[0] -= POS_TURN ;
			pl_info[0].ang -= POS_TURN ;
			pl_info[0].dir = p->ang ;
			look[0].ang_y -= POS_TURN ;
		}
		if( key[0].on & KEY_RIGHT ) {
			skel_ang_keep[0] += POS_TURN ;
			pl_info[0].ang += POS_TURN ;
			pl_info[0].dir = p->ang ;
			look[0].ang_y += POS_TURN ;
		}
	}
	if( ( key[1].on & KEY_B2 ) && ( key[1].on & KEY_B3 ) ) {
		p0 = &pl_info[0] ;
		p1 = &pl_info[1] ;
		ang = fatan2( - p1->z + p0->z, p1->x - p0->x ) ;
		mid_x = ( p0->x + p1->x ) * 0.5f ;
		mid_z = ( p0->z + p1->z ) * 0.5f ;
		if( 0 ) mid_z = 0.0f ;		/* switched off, a guess; forced */
		turn = 0 ;
		if( key[1].on & KEY_LEFT ) turn = - POS_TURN ;
		if( key[1].on & KEY_RIGHT ) turn = POS_TURN ;
		if( turn != 0 ) {
			half = pl_dist * 0.5f ;
			ang += turn ;
			for( i = 0 ; i < PL_MAX ; i ++ ) {
				if( i == 1 ) ang += DEG( 180 ) ;
				ang = ang & 0xFFFF ;
				p = &pl_info[i] ;
				p->x = mid_x - half * fsca_cos( ang ) ;
				p->z = mid_z + half * fsca_sin( ang ) ;
				if( p->fall != FALL_FLY ) p->y = floor_y( p->x, p->z ) ;
				p->ang = p->ang + turn ;
				p->dir = p->ang ;
				skel_ang_keep[i] += turn ;
				look[i].ang_y += turn ;
			}
		}
	}
	else if( key[1].on & KEY_B2 ) {
		pos_speed_set( 1 ) ;
		if( key[1].on & KEY_UP ) {
			pl_info[1].x -= fsca_sin( cam_ang_y ) * pos_speed_2p ;
			pl_info[1].z -= fsca_cos( cam_ang_y ) * pos_speed_2p ;
		}
		if( key[1].on & KEY_DOWN ) {
			pl_info[1].x += fsca_sin( cam_ang_y ) * pos_speed_2p ;
			pl_info[1].z += fsca_cos( cam_ang_y ) * pos_speed_2p ;
		}
		if( key[1].on & KEY_LEFT ) {
			pl_info[1].x -= fsca_cos( cam_ang_y ) * pos_speed_2p ;
			pl_info[1].z += fsca_sin( cam_ang_y ) * pos_speed_2p ;
		}
		if( key[1].on & KEY_RIGHT ) {
			pl_info[1].x += fsca_cos( cam_ang_y ) * pos_speed_2p ;
			pl_info[1].z -= fsca_sin( cam_ang_y ) * pos_speed_2p ;
		}
	}
	else if( key[1].on & KEY_B3 ) {
		pos_speed_y_set( 1 ) ;
		if( key[1].on & KEY_UP ) pl_info[1].y += pos_speed_2p ;
		if( key[1].on & KEY_DOWN ) pl_info[1].y -= pos_speed_2p ;
	}
	else {
		/* Tecmo's slip: p is not set here */
		if( key[1].on & KEY_LEFT ) {
			skel_ang_keep[1] -= POS_TURN ;
			pl_info[1].ang -= POS_TURN ;
			pl_info[1].dir = p->ang ;
			look[1].ang_y -= POS_TURN ;
		}
		if( key[1].on & KEY_RIGHT ) {
			skel_ang_keep[1] += POS_TURN ;
			pl_info[1].ang += POS_TURN ;
			pl_info[1].dir = p->ang ;
			look[1].ang_y += POS_TURN ;
		}
	}
}

/* how fast one is moved: faster while the lever is held */
void pos_speed_set( Sint32 pl )
{
	Uint8 on ;
	Float speed ;

	if( pl == 0 ) {
		on = pos_on_1p ;
		speed = pos_speed_1p ;
	}
	else {
		on = pos_on_2p ;
		speed = pos_speed_2p ;
	}
	if( on == 0 && ( ( key[pl].trg & KEY_UP ) || ( key[pl].trg & KEY_DOWN ) || ( key[pl].trg & KEY_LEFT ) || ( key[pl].trg & KEY_RIGHT ) ) ) {
		on = 1 ;
		speed = POS_SPEED_MIN ;
	}
	else if( ( key[pl].on & KEY_UP ) || ( key[pl].on & KEY_DOWN ) || ( key[pl].on & KEY_LEFT ) || ( key[pl].on & KEY_RIGHT ) ) {
		if( speed < POS_SPEED_MAX ) speed += POS_SPEED_ADD ;
	}
	else {
		on = 0 ;
		speed = POS_SPEED_MIN ;
	}
	if( pl == 0 ) {
		pos_on_1p = on ;
		pos_speed_1p = speed ;
	}
	else {
		pos_on_2p = on ;
		pos_speed_2p = speed ;
	}
}

/* the same, up and down */
void pos_speed_y_set( Sint32 pl )
{
	Uint8 on ;
	Float speed ;

	if( pl == 0 ) {
		on = pos_on_1p ;
		speed = pos_speed_1p ;
	}
	else {
		on = pos_on_2p ;
		speed = pos_speed_2p ;
	}
	if( on == 0 && ( ( key[pl].trg & KEY_UP ) || ( key[pl].trg & KEY_DOWN ) ) ) {
		on = 1 ;
		speed = POS_SPEED_MIN ;
	}
	else if( ( key[pl].on & KEY_UP ) || ( key[pl].on & KEY_DOWN ) ) {
		if( speed < POS_SPEED_MAX ) speed += POS_SPEED_ADD ;
	}
	else {
		on = 0 ;
		speed = POS_SPEED_MIN ;
	}
	if( pl == 0 ) {
		pos_on_1p = on ;
		pos_speed_1p = speed ;
	}
	else {
		pos_on_2p = on ;
		pos_speed_2p = speed ;
	}
}

/* the game's settings while it runs: 1 when it is left */
Sint32 conf_menu( Uint8 no )
{
	Sint32 i ;
	Sint32 n ;
	Sint32 ret ;

	ret = 0 ;
	dbg_msg_put( DBG_BLANK ) ;
	dbg_msg_put( DBG_GAME_CONF ) ;
	nlPrintf( "\n" ) ;
	conf_menu_put( no ) ;
	switch( no ) {
	case CONF_EXIT :
		if( key[PL_MAX].trg & KEY_BUTTON ) ret = 1 ;
		break ;
	case CONF_RULE :
		if( key[PL_MAX].trg & KEY_BUTTON ) rule_off ^= 1 ;
		break ;
	case CONF_MANCOM :
		if( key[0].trg & KEY_BUTTON ) pl_info[0].entry ^= 1 ;
		if( key[1].trg & KEY_BUTTON ) pl_info[1].entry ^= 1 ;
		break ;
	case CONF_CHRDISP :
		if( key[0].trg & KEY_BUTTON ) chr_disp[0] ^= 1 ;
		if( key[1].trg & KEY_BUTTON ) chr_disp[1] ^= 1 ;
		break ;
	case CONF_HITP :
		for( i = 0 ; i < PL_MAX ; i ++ ) {
			if( key[i].trg & KEY_B3 ) {
				if( pl_info[i].life != 0 ) pl_info[i].life = 0 ;
				else pl_info[i].life = life_max[i] ;
			}
			else {
				n = 1 ;
				if( key[i].on & KEY_B1 ) n = 10 ;
				if( key[i].on & KEY_B2 ) n = 100 ;
				if( key[i].trg & KEY_LEFT ) pl_info[i].life -= n ;
				if( key[i].trg & KEY_RIGHT ) pl_info[i].life += n ;
			}
		}
		break ;
	case CONF_TAG_HP :
		for( i = 0 ; i < PL_MAX ; i ++ ) {
			if( key[i].trg & KEY_B3 ) {
				if( tag_life[i][PARTNER_NO( pl_info[i].slot )] != 0 ) tag_life[i][PARTNER_NO( pl_info[i].slot )] = 0 ;
				else tag_life[i][PARTNER_NO( pl_info[i].slot )] = life_max[i] ;
			}
			else {
				n = 1 ;
				if( key[i].on & KEY_B1 ) n = 10 ;
				if( key[i].on & KEY_B2 ) n = 100 ;
				if( key[i].trg & KEY_LEFT ) tag_life[i][PARTNER_NO( pl_info[i].slot )] -= n ;
				if( key[i].trg & KEY_RIGHT ) tag_life[i][PARTNER_NO( pl_info[i].slot )] += n ;
			}
		}
		break ;
	case CONF_TIME :
		if( key[PL_MAX].trg & KEY_B3 ) {
			if( time_left != 0 ) time_left = 0 ;
			else time_left = time_full ;
		}
		n = 1 ;
		if( key[PL_MAX].on & KEY_B1 ) n = 10 ;
		if( key[PL_MAX].on & KEY_B2 ) n = 100 ;
		if( key[PL_MAX].trg & KEY_LEFT ) time_left -= n ;
		if( key[PL_MAX].trg & KEY_RIGHT ) time_left += n ;
		break ;
	case CONF_WIN :
		if( key[PL_MAX].trg & KEY_LEFT ) win_row -- ;
		if( key[PL_MAX].trg & KEY_RIGHT ) win_row ++ ;
		break ;
	case CONF_COM_LVL :
		if( key[PL_MAX].trg & KEY_LEFT ) com_level_no -- ;
		if( key[PL_MAX].trg & KEY_RIGHT ) com_level_no ++ ;
		break ;
	case CONF_DIFFICULT :
		if( key[PL_MAX].trg & KEY_LEFT ) difficult -- ;
		if( key[PL_MAX].trg & KEY_RIGHT ) difficult ++ ;
		break ;
	case CONF_STG_BANK :
		if( key[PL_MAX].trg & KEY_BUTTON ) stg_bank_chng = 1 ;
		break ;
	case CONF_TIME_RATE :
		if( key[PL_MAX].trg & KEY_BUTTON ) {
			if( time_rate == 60 ) time_rate = 100 ;
			else time_rate = 60 ;
		}
		break ;
	case CONF_AUTO_GUARD :
		if( key[PL_MAX].trg & KEY_BUTTON ) auto_guard ^= 1 ;
		break ;
	}
	pl_info[0].disp = chr_disp[0] ;
	pl_info[1].disp = chr_disp[1] ;
	return ret ;
}

/* the settings written, the cursor on item no */
void conf_menu_put( Uint8 no )
{
	dbg_cursor_put( no, CONF_EXIT ) ;
	dbg_msg_put( DBG_EXIT ) ;
	dbg_cursor_put( no, CONF_RULE ) ;
	dbg_msg_put( DBG_RULE ) ;
	if( rule_off != 0 ) dbg_msg_put( DBG_OFF ) ;
	else dbg_msg_put( DBG_ON ) ;
	dbg_cursor_put( no, CONF_MANCOM ) ;
	dbg_msg_put( DBG_MANCOM ) ;
	nlPrintf( "%d, %d\n", pl_info[0].entry, pl_info[1].entry ) ;
	dbg_cursor_put( no, CONF_CHRDISP ) ;
	dbg_msg_put( DBG_CHRDISP ) ;
	nlPrintf( "%d, %d\n", pl_info[0].disp, pl_info[1].disp ) ;
	dbg_cursor_put( no, CONF_HITP ) ;
	dbg_msg_put( DBG_HITP ) ;
	nlPrintf( "%d, %d\n", pl_info[0].life, pl_info[1].life ) ;
	dbg_cursor_put( no, CONF_TAG_HP ) ;
	dbg_msg_put( DBG_TAG_HP ) ;
	nlPrintf( "%d, %d\n", tag_life[0][PARTNER_NO( pl_info[0].slot )], tag_life[1][PARTNER_NO( pl_info[1].slot )] ) ;
	dbg_cursor_put( no, CONF_TIME ) ;
	dbg_msg_put( DBG_TIME ) ;
	nlPrintf( "%d\n", time_left ) ;
	dbg_cursor_put( no, CONF_WIN ) ;
	dbg_msg_put( DBG_WIN ) ;
	nlPrintf( "%d\n", win_row ) ;
	dbg_cursor_put( no, CONF_COM_LVL ) ;
	dbg_msg_put( DBG_COM_LVL ) ;
	dbg_msg_put( DBG_MAX_7 ) ;
	nlPrintf( "%d\n", com_level_no ) ;
	dbg_cursor_put( no, CONF_DIFFICULT ) ;
	dbg_msg_put( DBG_DIFFICULT ) ;
	dbg_msg_put( DBG_MAX_3 ) ;
	nlPrintf( "%d\n", difficult ) ;
	dbg_cursor_put( no, CONF_STG_BANK ) ;
	dbg_msg_put( DBG_STG_BANK ) ;
	nlPrintf( "\n" ) ;
	dbg_cursor_put( no, CONF_TIME_RATE ) ;
	dbg_msg_put( DBG_TIME_RATE ) ;
	nlPrintf( " %d\n", time_rate ) ;
	dbg_cursor_put( no, CONF_AUTO_GUARD ) ;
	dbg_msg_put( DBG_AUTO_GUARD ) ;
	nlPrintf( " %d\n", auto_guard ) ;
}

/* the cursor before a line if item no is on it, else a blank */
void dbg_cursor_put( Uint8 no, Uint8 line )
{
	if( no == line ) nlPrintf( "%s", dbg_msg[DBG_CURSOR] ) ;
	else nlPrintf( "%s", dbg_msg[DBG_BLANK] ) ;
}

/* what is shown and tested: 1 when it is left */
Sint32 etc_menu( Uint8 no )
{
	Sint32 ret ;

	ret = 0 ;
	dbg_msg_put( DBG_BLANK ) ;
	dbg_msg_put( DBG_DEB_ETC ) ;
	nlPrintf( "\n" ) ;
	etc_menu_put( no ) ;
	switch( no ) {
	case ETC_EXIT :
		if( key[0].trg & KEY_B1 ) ret = 1 ;
		break ;
	case ETC_BACK_AREA :
		if( key[0].trg & KEY_B1 ) back_area_disp ^= 1 ;
		break ;
	case ETC_LTD :
		if( key[0].trg & KEY_B1 ) ltd_disp ^= 1 ;
		break ;
	case ETC_HIT_AREA :
		if( key[0].trg & KEY_B1 ) {
			if( hit_area_disp < 2 ) hit_area_disp ++ ;
			else hit_area_disp = 0 ;
		}
		break ;
	case ETC_INPUT_DISP :
		if( key[0].trg & KEY_B1 ) input_disp ^= 1 ;
		break ;
	case ETC_FIX_DISP :
		if( key[0].trg & KEY_B1 ) hud_disp ^= 1 ;
		break ;
	case ETC_PUSH_TEST :
		if( key[0].trg & KEY_B1 ) push_test ^= 1 ;
		break ;
	case ETC_AIR_TEST :
		if( key[0].trg & KEY_B1 ) air_test ^= 1 ;
		break ;
	case ETC_MORF_STOP :
		if( key[0].trg & KEY_B1 ) morf_stop ^= 1 ;
		break ;
	}
	return ret ;
}

/* what is shown and tested, each on or off, the cursor on item no */
void etc_menu_put( Uint8 no )
{
	dbg_cursor_put( no, ETC_EXIT ) ;
	dbg_msg_put( DBG_EXIT ) ;
	dbg_cursor_put( no, ETC_BACK_AREA ) ;
	dbg_msg_put( DBG_BACK_AREA ) ;
	if( back_area_disp == 0 ) dbg_msg_put( DBG_OFF ) ;
	else dbg_msg_put( DBG_ON ) ;
	dbg_cursor_put( no, ETC_LTD ) ;
	dbg_msg_put( DBG_LTD ) ;
	if( ltd_disp == 0 ) dbg_msg_put( DBG_OFF ) ;
	else dbg_msg_put( DBG_ON ) ;
	dbg_cursor_put( no, ETC_HIT_AREA ) ;
	dbg_msg_put( DBG_HIT_AREA ) ;
	nlPrintf( "= %d\n", hit_area_disp ) ;
	dbg_cursor_put( no, ETC_INPUT_DISP ) ;
	dbg_msg_put( DBG_INPUT_DISP ) ;
	if( input_disp == 0 ) dbg_msg_put( DBG_OFF ) ;
	else dbg_msg_put( DBG_ON ) ;
	dbg_cursor_put( no, ETC_FIX_DISP ) ;
	dbg_msg_put( DBG_FIX_DISP ) ;
	if( hud_disp == 0 ) dbg_msg_put( DBG_OFF ) ;
	else dbg_msg_put( DBG_ON ) ;
	dbg_cursor_put( no, ETC_PUSH_TEST ) ;
	dbg_msg_put( DBG_PUSH_TEST ) ;
	if( push_test == 0 ) dbg_msg_put( DBG_OFF ) ;
	else dbg_msg_put( DBG_ON ) ;
	dbg_cursor_put( no, ETC_AIR_TEST ) ;
	dbg_msg_put( DBG_AIR_TEST ) ;
	if( air_test == 0 ) dbg_msg_put( DBG_OFF ) ;
	else dbg_msg_put( DBG_ON ) ;
	dbg_cursor_put( no, ETC_MORF_STOP ) ;
	dbg_msg_put( DBG_MORF_STOP ) ;
	if( morf_stop == 0 ) dbg_msg_put( DBG_OFF ) ;
	else dbg_msg_put( DBG_ON ) ;
}

void dbg_empty_4( void )
{
}

void dbg_empty_5( void )
{
}

/* a game_task for tests: straight into a fight, with no attract mode and no levers read. Nothing starts it */
void fight_test_task( void )
{
	Sint32 i ;

	game_init() ;
	nlSetBackColor( 0, 0, 0 ) ;
	task_sleep( 1 ) ;
	fight_test_start() ;
	task_create( hud_task, TASK_HUD ) ;
	while( 1 ) {
		frame_init() ;
		stg_bits = 0 ;
		frame_sleep() ;
		for( i = 0 ; i < PL_MAX ; i ++ ) {
			key[i].on = 0 ;
			key[i].trg = 0 ;
			key[i].off = 0 ;
			key[i].old = 0 ;
		}
		switch( game_mode ) {
		case MODE_STORY :
			state_play() ;
			break ;
		case MODE_ENTRY :
			state_entry() ;
			break ;
		default :
			fight_test_start() ;
			break ;
		}
	}
}

/* one player as KASUMI in the story mode */
void fight_test_start( void )
{
	mode_pl[0] = MODE_STORY ;
	mode_pl[1] = MODE_STORY ;
	mode_sel = MODE_STORY ;
	game_mode = mode_sel ;
	game_state = GS_PLAY ;
	pl_info[0].chr = KASUMI ;
	pl_info[0].costume = 0 ;
	team_chr[0][0] = pl_info[0].chr ;
	team_costume[0][0] = pl_info[0].costume ;
	sel_chr[0][0] = pl_info[0].chr ;
	sel_costume[0][0] = pl_info[0].costume ;
	pl_info[0].slot = 0 ;
	pl_info[1].slot = 1 ;
	next_stage_load() ;
	game_pairs_clear() ;
	pl_info[0].entry = 1 ;
	pl_info[1].entry = 0 ;
	play_stat = PLAY_ONE ;
	game_end = 0 ;
	com_new[0] = 1 ;
	com_new[1] = 1 ;
	opp_new = 1 ;
	stage_cnt = 0 ;
	game_tex_init() ;
	game_data_load() ;
	task_create( fight_task, TASK_MODE ) ;
}

/* which modes are open, put back to the default. Nothing calls it */
void mode_open_default( void )
{
	setting_default( SET_OPEN_STORY ) ;
	setting_default( SET_OPEN_TIME ) ;
	setting_default( SET_OPEN_TAG ) ;
	setting_default( SET_OPEN_SURV ) ;
}
