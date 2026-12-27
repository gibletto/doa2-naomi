/* What stage 18 has for the scenes set in its garden. stg18.c doesn't include this: the compiler lays a file's
   variables in the order it first sees them, and its static ones stand between these. */
#ifndef STG18_H
#define STG18_H

#include "types.h"

extern Uint8 scene_ready ;			/* the scene's models are put right */
extern Uint8 fan_on ;				/* the tengu has swung its fan */
extern Sint32 **scene_obj ;			/* the other stage slot's file: the scenes' models */

#endif
