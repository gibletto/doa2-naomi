/* The ground a fight is on (ground.c): its walls and edges, and what they make of a move. */
#ifndef GROUND_H
#define GROUND_H

#include "types.h"
#include "matrix.h"
#include "player.h"

/* edge_react_get: the reaction at a wall or an edge */
#define ER_WALL			0		/* against a wall, */
#define ER_BREAK_FALL	1		/* through one and down, in STG_CHURCH and STG_OPERA2, */
#define ER_BREAK		2		/* through one elsewhere, */
#define ER_EDGE			3		/* over an edge, */
#define ER_EDGE_UP		4		/* the same, sent up, */
#define ER_SIDE			5		/* or along a wall, met with one side */

/* throw_wall_ck: what to do with a throw that goes on at a wall or an edge. CK only looks which part it is in */
#define TW_START		0		/* starts it at the wall */
#define TW_WALL_CK		1
#define TW_OVER			2		/* on to the part over the edge */
#define TW_OVER_CK		3		/* the one thrown only */
#define TW_LAND			4		/* on to where it lands */
#define TW_OVER_ANY_CK	5		/* either of the two */
#define TW_LAND_CK		6		/* the one thrown only */

extern void ground_main( void ) ;
extern Sint32 turn_ang( Sint32 pl ) ;
extern void pos_save( void ) ;
extern void push_main( void ) ;
extern void stg_start_set( void ) ;
extern void wall_pos_fit( Sint32 pl, Float *x, Float *z ) ;
extern Uint8 throw_wall_ck( Sint32 pl, Sint32 kind ) ;
extern Uint8 slip_ck( Sint32 pl ) ;
extern Uint8 stun_start_ck( Sint32 pl, PL_INFO *p ) ;
extern Float throw_wall_search( Sint32 pl ) ;
extern void throw_pos_set( Sint32 pl ) ;
extern Uint8 throw_over_ck( Sint32 pl ) ;
extern void jump_next( Sint32 pl ) ;
extern void clash_main( Sint32 pl ) ;
extern void push_end_ck( void ) ;
extern Uint8 win_edge_ck( void ) ;
extern Uint8 wall_free_ck( Sint32 pl ) ;
extern Uint8 edge_find( Float *dist, Sint32 *ang, Sint32 pl ) ;
extern Uint8 edge_turn_ck( void ) ;
extern Uint8 wall_stop_ck( Sint32 kind ) ;
extern Sint32 stage_hit_get( Sint32 *ang, Float *dist, VECTOR *pos, Sint32 pl ) ;
extern Sint32 wall_hit_get( Sint32 *ang, Float *dist, VECTOR *pos, Sint32 no, Sint32 pl ) ;
extern void edge_disp( void ) ;
/* clash_ck and wall_touch are declared where they are called: plturn.c takes them otherwise */
extern Uint8 edge_damage_get( void ) ;

#endif
