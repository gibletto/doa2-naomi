/* The scenes set in stage 18's garden, whose own things stg22.c draws. stg22.c doesn't include this, for the
   reason in stg18.h. */
#ifndef STG22_H
#define STG22_H

#include "types.h"

/* the scenes: by what is drawn in one, or by whose it is */
#define SCENE_SKY		2
#define SCENE_HELENA	12
#define SCENE_STORM		13
#define SCENE_HAYABUSA	20
#define SCENE_TENGU		21
#define SCENE_EIN		22
#define SCENE_BURST		23
#define SCENE_BLOSSOM		24
#define SCENE_SUN		26
#define SCENE_GENFU		28
#define SCENE_TRUNK	31
#define SCENE_HAYABUSA2	37
#define SCENE_TENGU2	40
#define SCENE_FLOWER		42

extern Uint16 fan_rec_no ;			/* the tengu's fan: the next frame to write for the replay */

#endif
