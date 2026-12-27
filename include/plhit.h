/* The hit test: what of the one's attack has reached what of the other's body. */
#ifndef PLHIT_H
#define PLHIT_H

#include "types.h"
#include "matrix.h"
#include "player.h"
#include "model.h"

/* of the shared work (work.c) */
extern Uint8 att_hit_done[PL_MAX];
extern VECTOR bone_ball[PL_MAX][ATT_PART_MAX] ;		/* parts that only bone_touch_ck reads, as is bone_part */
extern Float bone_ball_r[PL_MAX][ATT_PART_MAX] ;
extern Uint8 hit_att_part[PL_MAX] ;			/* the part it hit with */
extern Uint8 hit_body_part[PL_MAX] ;		/* the part it was hit on */
extern PART bone_part[PL_MAX][ATT_PART_MAX] ;

extern Sint8 *part_bone[PL_MAX] ;			/* the bone each part is on now, the other side's for a turned pose */
extern Uint8 unk_0C259374[4] ;				/* never used */
extern Float hit_pos[3] ;					/* nothing sets it: always 0 */
extern VECTOR hit_place[PL_MAX] ;			/* hit_pos, when its attack connected; never read */

/* plhit.c */
extern void pl_hit_task( void ) ;
extern Sint32 pl_hit_main( void ) ;
extern Sint32 pl_hit_ck( Sint32 pl ) ;
extern void hit_height_set( Sint32 pl, Sint32 part ) ;
extern Sint32 bone_touch_ck( void ) ;

#endif
