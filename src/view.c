/* The task that draws what is seen: it runs the scene, the lights and the screen's effects each frame,
   and keeps the fighters' models within the polygons that can be drawn. */
#include "types.h"
#include "chr_load.h"
#include "chr_id.h"
#include "view.h"
#include "task.h"
#include "seq.h"
#include "attract.h"
#include "hitmap.h"
#include "conte.h"
#include "light.h"
#include "screen.h"
#include "gamenow.h"
#include "stg_id.h"
#include "pldraw.h"
#include "plwork.h"
#include "stgnow.h"
#include "team.h"

static void poly_ck( void ) ;
static void shadow_light_set( void ) ;

#define POLY_MAX	12500			/* the polygons a frame can have, */
#define POLY_LOAD	8500			/* and those for the two fighters in a tag battle or survival in STG_DANGER_ZONE2 */

Uint8 shadow_light ;
Uint8 screen_req_old ;
Uint8 scene_old ;
Uint8 draw_load ;

/****************************************************************/
/*			Data												*/
/****************************************************************/
/* what the costumes that have nothing of their own cost */
POLY_COST poly_std[6] = {
	{ 3500, 0, 500, 160, 130, 0 },
	{ 3500, 0, 500, 160, 130, 0 },
	{ 3500, 0, 500, 160, 130, 0 },
	{ 3500, 0, 500, 160, 130, 0 },
	{ 3500, 0, 500, 160, 130, 0 },
	{ 3500, 0, 500, 160, 130, 0 }
} ;

POLY_COST poly_tina[6] = {
	{ 3500, 0, 500, 160, 130, 0 },
	{ 3500, 0, 500, 160, 130, 0 },
	{ 3500, 0, 500, 160, 130, 0 },
	{ 3500, 0, 500, 160, 130, 0 },
	{ 3500, 0, 500, 160, 130, 0 },
	{ 3500, 0, 500, 160, 130, 0 }
} ;

POLY_COST poly_kasumi[6] = {
	{ 3843, 128, 524, 172, 151, 2 },
	{ 3922, 123, 510, 172, 151, 2 },
	{ 3589, 152, 529, 204, 155, 1 },
	{ 3589, 152, 529, 204, 155, 1 },
	{ 4155, 345, 508, 172, 151, 3 },
	{ 3500, 0, 500, 160, 130, 0 }
} ;

POLY_COST poly_ayane[6] = {
	{ 3500, 0, 500, 160, 130, 0 },
	{ 4209, 256, 529, 169, 118, 3 },
	{ 3500, 0, 500, 160, 130, 0 },
	{ 3500, 0, 500, 160, 130, 0 },
	{ 3500, 0, 500, 160, 130, 0 },
	{ 3500, 0, 500, 160, 130, 0 }
} ;

POLY_COST poly_leifang[6] = {
	{ 3660, 118, 508, 160, 111, 1 },
	{ 3660, 118, 508, 160, 111, 1 },
	{ 3500, 0, 500, 160, 130, 0 },
	{ 3500, 0, 500, 160, 130, 0 },
	{ 3500, 0, 500, 160, 130, 0 },
	{ 3500, 0, 500, 160, 130, 0 }
} ;

POLY_COST poly_helena[6] = {
	{ 3500, 0, 500, 160, 130, 0 },
	{ 3850, 316, 587, 203, 131, 3 },
	{ 3500, 0, 500, 160, 130, 0 },
	{ 3500, 0, 500, 160, 130, 0 },
	{ 3500, 0, 500, 160, 130, 0 },
	{ 3500, 0, 500, 160, 130, 0 }
} ;

/* each character's, by costume */
POLY_COST *poly_cost[CHR_MAX] = {
	poly_std,		/* ZACK */
	poly_tina,		/* TINA */
	poly_std,		/* JANNLEE */
	poly_std,		/* EIN */
	poly_std,		/* HAYABUSA */
	poly_kasumi,		/* KASUMI */
	poly_std,		/* GENFU */
	poly_helena,		/* HELENA */
	poly_std,		/* LEON */
	poly_std,		/* BASS */
	poly_std,		/* MAM */
	poly_std,		/* RAIDOU */
	poly_leifang,		/* LEIFANG */
	poly_ayane,		/* AYANE */
	poly_std,		/* WAKABASS */
	poly_tina,		/* INDIA */
	poly_std,		/* ROLAND */
	poly_std,		/* BANKOTSUBOU */
	poly_std,		/* COTINA */
	poly_std,		/* BERSERK */
	poly_std,		/* RIVAL */
	poly_std,		/* GENRA */
	poly_std		/* BOSS */
} ;

/* and each stage's (STG_) */
Sint32 poly_stage[30] = {
	3000, 4000, 3000, 3000, 3000, 3600, 3000, 3000, 3000, 3000,
	3000, 3400, 3400, 3700, 3000, 4000, 3000, 3000, 3400, 3000,
	3400, 3400, 3000, 3000, 3000, 3000, 3400, 3000, 3000, 3000
} ;

/****************************************************************/
/*			Routines											*/
/****************************************************************/
void view_task( void )
{
	screen_req_old = 0 ;
	seq_init() ;
	tex_draw_init() ;
	light_init() ;
	screen_init() ;
	while( 1 ) {
		seq_main() ;
		light_main() ;
		tex_draw() ;
		screen_draw() ;
		poly_ck() ;
		screen_req_old = screen_req ;
		screen_req = 0 ;
		if( conte_on ) {
			light_scene_put() ;
			scene_old = scene_now ;
		}
		task_sleep( 1 ) ;
	}
}

/* the screen with no effects, and the lights as a fight has them */
void view_reset( void )
{
	screen_clear() ;
	light_reset() ;
}

/* the same, but for some of the effects. Nothing uses it */
void view_reset2( void )
{
	screen_clear2() ;
	light_reset() ;
}

/* the parts of the fighters that stop moving, when they and the stage are more than can be drawn: the mouth first,
   then the face, the bust and the hands */
static void poly_ck( void )
{
	POLY_COST	*cost[PL_MAX], *p ;
	Sint32	i, j, stg, rest, max, all ;

	poly_load = 0 ;
	poly_cut.mouth = poly_cut.face = poly_cut.bust = 0 ;
	poly_cut.hand = 0 ;
	shadow_light = 0xB9 ;
	draw_load = 0 ;
	if( game_mode == MODE_ATTRACT ) {
		if( attract_scene != SCENE_FIGHT && ( !conte_on || !conte_fight ) ) return ;
	}
	else if( game_state != GS_PLAY ) return ;
	for( i = 0 ; i < PL_MAX ; i ++ ) {
		cost[i] = poly_cost[pl_info[i].chr] ;
		cost[i] = &cost[i][pl_info[i].costume] ;
	}
	for( i = 0 ; i < PL_MAX ; i ++ ) poly_load += cost[i]->load ;
	stg = stg_no[stg_bank] ;
	if( stg == STG_DANGER_ZONE2 ) {
		if( game_mode == MODE_TAG ) {
			for( i = 0 ; i < PL_MAX ; i ++ ) {
				for( j = 0 ; j < 2 ; j ++ ) {
					p = poly_cost[team_chr[i][j]] ;
					p += team_costume[i][j] ;
					draw_load += p->load ;
				}
			}
		}
		else if( game_mode == MODE_SURVIVAL && play_stat == PLAY_ONE ) draw_load = DRAW_LOAD_FULL ;
	}
	if( conte_on ) {
		poly_cut = conte_cut ;
		return ;
	}
	if( stg == STG_AERIAL_GARDEN ) shadow_light_set() ;
	if( fight_stat == FS_RESULT || fight_stat == FS_LOAD || intro_pl ) return ;
	do {
		max = POLY_MAX ;
		all = POLY_LOAD ;
		if( poly_load == 0 ) {		/* two costumes that cost no more than the usual */
			poly_cut.mouth = poly_cut.face = poly_cut.bust = 0 ;
			poly_cut.hand = 0 ;
			break ;
		}
		do {
			if( stg == STG_DANGER_ZONE2 ) {
				if( game_mode == MODE_TAG ) rest = all ;
				else if( game_mode == MODE_SURVIVAL && play_stat == PLAY_ONE ) rest = all ;
				else rest = max - poly_stage[stg] ;
				break ;
			}
			rest = max - poly_stage[stg] ;
		} while( 0 ) ;
		if( rest < 0 || rest > POLY_MAX ) {		/* never, with these numbers */
			poly_cut.bust = 0 ;
			poly_cut.face = 0 ;
			poly_cut.mouth = 0 ;
			poly_cut.hand = 0 ;
			break ;
		}
		for( i = 0 ; i < PL_MAX ; i ++ ) rest -= cost[i]->body ;
		if( rest < 0 ) {
			poly_cut.bust = 1 ;
			poly_cut.face = 1 ;
			poly_cut.mouth = 1 ;
			poly_cut.hand = 1 ;
			break ;
		}
		rest -= cost[0]->hand > cost[1]->hand ? cost[0]->hand : cost[1]->hand ;
		if( rest < 0 ) {
			poly_cut.mouth = 1 ;
			poly_cut.face = 1 ;
			poly_cut.bust = 1 ;
			poly_cut.hand = 1 ;
			break ;
		}
		rest -= cost[0]->bust + cost[1]->bust ;
		if( rest < 0 ) {
			poly_cut.mouth = 1 ;
			poly_cut.face = 1 ;
			poly_cut.bust = 1 ;
			break ;
		}
		rest -= cost[0]->face + cost[1]->face ;
		if( rest < 0 ) {
			poly_cut.mouth = 1 ;
			poly_cut.face = 1 ;
			break ;
		}
		rest -= cost[0]->mouth + cost[1]->mouth ;
		if( rest < 0 ) poly_cut.mouth = 1 ;
	} while( 0 ) ;
}

/* in STG_AERIAL_GARDEN the shadows get darker as the floor rises, and there are none on the lowest: by the
   lighter of the two places */
static void shadow_light_set( void )
{
	Sint32	i ;
	Float	y ;
	Uint8	light[PL_MAX] ;

	for( i = 0 ; i < PL_MAX ; i ++ ) {
		y = floor_y( pl_info[i].x, pl_info[i].z ) ;
		if( y < 1.0F ) light[i] = 255 ;
		else if( y < 1.15F ) light[i] = ( 1.15F - y ) * ( 85.0F / 0.15F ) + 170.0F ;
		else light[i] = 170 ;
	}
	if( light[0] < light[1] ) shadow_light = light[1] ;
	else shadow_light = light[0] ;
}
