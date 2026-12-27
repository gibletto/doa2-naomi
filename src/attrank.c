/* The rankings of the attract mode: shown one after the other before a stage, and who is in each
   place of the last two. */
#include "attract.h"
#include "types.h"
#include "chr_id.h"
#include "sega.h"
#include "system.h"
#include "task.h"
#include "camera.h"
#include "chr_load.h"
#include "player.h"
#include "stg.h"
#include "gamenow.h"
#include "stg_id.h"
#include "announce.h"
#include "game.h"
#include "ranking.h"
#include "fight.h"
#include "plwork.h"
#include "scroll.h"
#include "stgnow.h"
#include "team.h"
#include "view.h"

extern void load_stg_req() ;		/* chr_load.c's, called here with no prototype */

#define RANK_STG		STG_DANGER_ZONE2
#define RANK_CLIP		267		/* the clip it is seen by */
#define RANK_TIME		900		/* the frames a ranking takes */

/* the fighters from the one most used, while none has been */
static Uint16 rank_use_chr[REC_CHR_MAX] = {
	KASUMI, EIN, HELENA, LEON, ZACK, TINA, JANNLEE, HAYABUSA, LEIFANG, AYANE, GENFU, BASS, BANKOTSUBOU
} ;

/* the tag teams from the one most used, while none has been: places in tag_pair */
static Sint16 rank_use_pair[TAG_PAIR_MAX] = {
	38, 37, 51, 28, 18, 7, 50, 58, 30, 0, 31, 1, 2, 3, 4, 5, 6, 8,
	9, 10, 11, 12, 13, 14, 15, 16, 17, 19, 20, 21, 22, 23, 24, 25, 26, 27,
	29, 32, 33, 34, 35, 36, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 52,
	53, 54, 55, 56, 57, 59, 60, 61, 62, 63, 64, 65
} ;

Sint32 rank_demo_on ;
Sint32 rank_kind ;
Sint32 rank_demo_step ;
Sint32 unk_0C2CB020 ;
Uint8 rank_use[RANK_USE_MAX] ;
Uint32 rank_use_sum ;

#pragma inline( view_task_start, view_task_end )

void rank_demo_init( void )
{
	rank_kind = -1 ;
}

void rank_demo_start( void )
{
	PL_INFO *p0, *p1 ;
	Sint32 no ;
	CAM_ARG arg ;

	rank_disp_init() ;
	p0 = &pl_info[0] ;
	p1 = &pl_info[1] ;
	p0->disp = 0 ;
	p1->disp = 0 ;
	load_stg_req( -1, RANK_STG ) ;
	load_start( 0 ) ;
	load_wait() ;
	stg_bank ^= 1 ;
	show_stg = stg_no[stg_bank] = RANK_STG ;
	camera_start() ;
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
	no = camera_no() ;
	memset( &arg, 0, sizeof( arg ) ) ;
	arg.on = 1 ;
	arg.arg = RANK_CLIP ;
	arg.flag = CA_NO ;
	camera_set( no, CK_CLIP, &arg ) ;
	view_task_start() ;
	rank_demo_on = 1 ;
	rank_kind = -1 ;
	rank_demo_step = 0 ;
}

void rank_demo_main( void )
{
	if( rank_demo_step == 0 ) {
		rank_kind_next() ;
		switch( rank_kind ) {
		case RANK_KIND_CHR:
			rank_use_chr_set() ;
			break ;
		case RANK_KIND_PAIR:
			rank_use_pair_set() ;
			break ;
		}
		rank_disp_init() ;
		if( rank_kind >= RANK_KIND_MAX ) rank_demo_on = 0 ;
	}
	if( rank_demo_on ) {
		rank_demo_step ++ ;
		if( rank_disp_main() ) rank_demo_step = 0 ;
	}
}

void rank_demo_end( void )
{
	view_task_end() ;
	conte_on = 0 ;
}

/* the next ranking whose mode is open; RANK_KIND_MAX when there is no more */
void rank_kind_next( void )
{
	Sint8 ok ;

	ok = 0 ;
	do {
		rank_kind ++ ;
		switch( rank_kind ) {
		case RANK_KIND_TIME:
			if( backup[0].open_time ) ok = 1 ;
			break ;
		case RANK_KIND_SURV:
			if( backup[0].open_surv ) ok = 1 ;
			break ;
		case RANK_KIND_CHR:
			ok = 1 ;
			break ;
		case RANK_KIND_PAIR:
			if( backup[0].open_tag ) ok = 1 ;
			break ;
		}
	} while( ok == 0 && rank_kind < RANK_KIND_MAX ) ;
}

Sint32 rank_demo_time( void )
{
	Sint32 time ;

	time = 0 ;
	if( backup[0].open_time ) time = RANK_TIME ;
	if( backup[0].open_surv ) time += RANK_TIME ;
	time += RANK_TIME ;
	if( backup[0].open_tag ) time += RANK_TIME ;
	return time ;
}

/* fills rank_use with the fighters most used, most games first; ties stay in rank_use_chr's order */
void rank_use_chr_set( void )
{
	Uint8 no[REC_CHR_MAX] ;
	Uint32 *cnt ;
	Sint32 i, j ;
	Uint32 tmp ;

	cnt = backup[0].use_chr ;
	rank_use_sum = 0 ;
	for( i = 0 ; i < REC_CHR_MAX ; i ++ ) rank_use_sum += cnt[i] ;
	if( rank_use_sum == 0 ) rank_use_sum = 1 ;
	for( i = 0 ; i < REC_CHR_MAX ; i ++ ) no[i] = chr_sel_no[rank_use_chr[i]] ;
	for( i = 0 ; i < REC_CHR_MAX ; i ++ ) {
		for( j = REC_CHR_MAX - 1 ; i < j ; j -- ) {
			if( cnt[no[j - 1]] < cnt[no[j]] ) {
				tmp = no[j - 1] ;
				no[j - 1] = no[j] ;
				no[j] = tmp ;
			}
		}
	}
	for( i = 0 ; i < RANK_USE_MAX ; i ++ ) rank_use[i] = no[i] ;
}

/* fills rank_use with the tag teams most used, the same way */
void rank_use_pair_set( void )
{
	Uint8 no[TAG_PAIR_MAX] ;
	Uint32 *cnt ;
	Sint32 i, j ;
	Uint32 tmp ;

	cnt = backup[0].use_team ;
	rank_use_sum = 0 ;
	for( i = 0 ; i < TAG_PAIR_MAX ; i ++ ) rank_use_sum += cnt[i] ;
	if( rank_use_sum == 0 ) rank_use_sum = 1 ;
	for( i = 0 ; i < TAG_PAIR_MAX ; i ++ ) no[i] = rank_use_pair[i] ;
	for( i = 0 ; i < TAG_PAIR_MAX ; i ++ ) {
		for( j = TAG_PAIR_MAX - 1 ; i < j ; j -- ) {
			if( cnt[no[j - 1]] < cnt[no[j]] ) {
				tmp = no[j - 1] ;
				no[j - 1] = no[j] ;
				no[j] = tmp ;
			}
		}
	}
	for( i = 0 ; i < RANK_USE_MAX ; i ++ ) rank_use[i] = no[i] ;
}

/* starts the tasks that show a stage */
void view_task_start( void )
{
	task_create( view_task, TASK_VIEW ) ;
	task_create( camera_task, TASK_CAMERA ) ;
	task_create( stg_task, TASK_STG ) ;
}

void view_task_end( void )
{
	task_kill( TASK_VIEW ) ;
	task_kill( TASK_CAMERA ) ;
	task_kill( TASK_STG ) ;
}
