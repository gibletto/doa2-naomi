/* The two players as they are now, and where each one's body and bones are. */
#ifndef PLWORK_H
#define PLWORK_H

#include "types.h"
#include "matrix.h"
#include "model.h"
#include "player.h"
#include "sega.h"

/* of the shared work (work.c) */
extern VECTOR bone_move[2][BONE_MAX][2];	/* a bone's place, and the frame before's */
extern PL_INFO pl_info[PL_MAX];
extern Sint16 move_foot[PL_MAX];		/* the foot an attack is made with */
extern MATRIX pl_mtx[MODEL_MAX];			/* where each stands, and the way it faces */
extern MATRIX bone_mtx[MODEL_MAX][BONE_MTX_MAX];	/* each player's bones */
extern Float bone_pos[MODEL_MAX][BONE_POS_MAX][3];	/* each player's; Floats, as a dozen routines need for their match */

#define BONE_POS( pl, no )	( ( VECTOR * )bone_pos[pl][no] )	/* one of them as a VECTOR */
#define BONE_POS_VEC	( ( VECTOR ( * )[BONE_POS_MAX] )bone_pos )	/* all of them as VECTORs, */
#define BONE_MOVE_VEC	( ( VECTOR ( * )[BONE_MAX][2] )bone_move )	/* and bone_move */

#endif
