/* What flies about a fighter in a pose (poseeff.c). */
#ifndef POSEEFF_H
#define POSEEFF_H

#include "types.h"

#define EFF_WORK_MAX	4		/* one for each side, then a tag battle's partner's; the last isn't used */

/* what a motion asks for (MC_POSE_EFF) */
#define EFF_RISE		1		/* the models go round and up, then out */
#define EFF_CLOSE		2		/* they go round and out, then in, and away */
#define EFF_TRAIL		3		/* they leave one after another, and every other one turns back, twice */
#define EFF_TRAIL_FAST	4		/* the same, sooner */
#define EFF_IN			5		/* eight come in from all round, and out again */
#define EFF_IN_NEAR		6		/* the same from nearer, and faster round before they go */
#define EFF_IN_FOLLOW	7		/* in, strung out from where the fighter was to where it is, */
#define EFF_IN_HIGH		8		/* which leads to this: high over it, up and out */
#define EFF_SHINE		9		/* a hand shines; asked for again, it stops */
#define EFF_SHINE_OFF	10
#define EFF_BUBBLE		16		/* bubbles, in place of EFF_IN_FOLLOW on the stage that has them */

extern void pose_eff_init( void ) ;
extern void pose_eff_reset( void ) ;					/* but what was just asked for */
extern void pose_eff_clear( Sint32 no ) ;
extern Sint32 pose_eff_shine_ck( Sint32 no, Sint32 kind ) ;
extern Sint32 pose_eff_set( Sint32 no, Sint32 kind ) ;		/* gives the kind it became */
extern void pose_eff_main( Sint32 no ) ;
extern Sint32 pose_eff_shine_get( Sint32 pl ) ;			/* for the replay */
extern Sint32 pose_eff_shine_put( Sint32 pl, Sint32 kind ) ;

#endif
