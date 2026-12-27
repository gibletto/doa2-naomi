/* The task that draws what is seen (view.c), and how much of the fighters it leaves room for. */
#ifndef VIEW_H
#define VIEW_H

#include "types.h"

/* the polygons of a character in one costume */
typedef struct POLY_COST {
	Sint32	body;			/* 00: what is always drawn */
	Uint16	bust;			/* 04: and what each part of POLY_CUT adds while it moves */
	Uint16	hand;			/* 06 */
	Uint16	mouth;			/* 08 */
	Uint16	face;			/* 0a */
	Sint16	load;			/* 0c: how much it adds to poly_load and draw_load */
} POLY_COST;

/* 1 for each part that goes back to its shape at rest and stays so: the bust, the face, the mouth and the hands */
typedef struct POLY_CUT {
	Uint8	bust, face, mouth, hand;
} POLY_CUT;

/* the work, in its order */
extern Uint8 shadow_light ;			/* how light the shadows are in STG_AERIAL_GARDEN */
extern Uint8 screen_req_old ;			/* screen_req as it was this frame */
extern Uint8 scene_old ;			/* scene_now a frame before, or the last scene's once it is over */
#define DRAW_LOAD_FULL	6				/* from here on stg02.c leaves things out */
extern Uint8 draw_load;			/* in STG_DANGER_ZONE2, the load of all four fighters of a tag battle */

extern void view_task( void ) ;
extern void view_reset( void ) ;
extern void view_reset2( void ) ;

#endif
