/* The stage a fight is in: which it is, the part of it the fight has come to, and its bounds. */
#ifndef STGNOW_H
#define STGNOW_H

#include "types.h"
#include "hitmap.h"

/* of the shared work (work.c) */
extern Uint8 stg_no[2];			/* each stage slot's stage */
extern Uint8 pause_page;		/* PAUSE_: the page of Tecmo's own menu on a paused game; the arcade has no such menu left */
extern STG_DISP stg_disp;
extern Uint8 edge_drop_on;
extern Uint8 stg_part;			/* the part of the stage the fight has come to */
extern Uint8 stg_burst;		/* STG_BURST_: what goes off in the stage this frame, 0 for nothing */
extern Uint8 stg_part_now;
extern Uint32 stg_bits;
extern Uint8 poly_load;
extern Uint8 stg_bank;
extern Uint8 stg_reload;
extern Uint8 scene_first;
extern Uint8 scene_now;			/* the scene the stage is in */
extern Float stg_box_w;				/* the box box_room_get keeps a step in, about the middle */
extern Float stg_box_d;
extern Float stg_out_w;
extern Float stg_out_d;

/* stg_burst; either leaves the hands and faces out of the reshaping */
#define STG_BURST_DROPS	1		/* the drops of water.c */
#define STG_BURST_ON	2		/* a burst: no shadows, and it blurs the last blow */

/* pause_page */
#define PAUSE_FOG		3		/* "Fog Chng": the fog may be over the sky too */

/* the stage being fought on */
#define STG_NOW			( stg_no[stg_bank] )

#endif
