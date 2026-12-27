/* The attract mode (attract.c): its scenes in turn, and the rankings behind which a stage is shown
   (attrank.c). */
#ifndef ATTRACT_H
#define ATTRACT_H

#include "types.h"

/* the scene shown (attract_scene) */
enum {
	SCENE_LOGO,				/* a sprite over the whole screen */
	SCENE_VIEW,				/* a stage seen from a camera that goes round it */
	SCENE_WAIT,
	SCENE_FIGHT = 4,		/* a fight of the computer's */
	SCENE_MOVIE,			/* the opening, or another of the fighters' scenes */
	SCENE_RANK				/* the rankings */
};

/* of the shared work (work.c) */
extern Uint8 attract_on;
extern Uint8 attract_scene;		/* SCENE_ */

/* the work, in its order */
extern Uint8 attract_first ;	/* the scene to start from */
extern Uint32 attract_time ;	/* the frames the scene has left */
extern Uint8 attract_no ;		/* its place in scene_list */
extern Uint8 demo_stg_no ;		/* the next fight's in fight_stg */
extern Sint32 view_time ;		/* the frames the stage has been shown */

extern void attract_init( void ) ;
extern void attract_next( void ) ;
extern void attract_logo( void ) ;
extern void attract_view( void ) ;
extern void attract_wait( void ) ;
extern void attract_fight( void ) ;
extern void attract_movie( void ) ;
extern void attract_rank( void ) ;
extern void attract_coin_ck( void ) ;
extern Uint8 attract_start_ck( void ) ;		/* 0 once a player has started */
extern void demo_fight_start( void ) ;
extern void demo_fight_end( void ) ;
extern void movie_start( void ) ;
extern void movie_task( void ) ;
extern void movie_end( void ) ;
extern void view_start( Sint32 next ) ;		/* the next stage, but some only as the first */

/* attrank.c, its work in its order */
extern Sint32 rank_demo_on ;	/* 0 once every ranking has been shown */
extern Sint32 rank_kind ;		/* RANK_KIND_ */
extern Sint32 rank_demo_step ;	/* the frames of this one, 0 for the next */
extern Sint32 unk_0C2CB020 ;	/* not used */

extern void rank_demo_init( void ) ;
extern void rank_demo_start( void ) ;
extern void rank_demo_main( void ) ;
extern void rank_demo_end( void ) ;
extern void rank_kind_next( void ) ;
extern Sint32 rank_demo_time( void ) ;		/* the frames all of them take */
extern void rank_use_chr_set( void ) ;
extern void rank_use_pair_set( void ) ;
extern void attract_task( void ) ;
extern void attract_scene_set( void ) ;
extern void view_task_start( void ) ;
extern void view_task_end( void ) ;

#endif
