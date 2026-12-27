/* The models' objects and textures in memory, which chr_load.c fills. The work is sprtex.c's, in its order. */
#ifndef MODELOBJ_H
#define MODELOBJ_H

#include "types.h"
#include "sega.h"
#include "player.h"

#define MODEL_OBJ_MAX	256		/* a model file's objects */
#define MODEL_TEX_MAX	512		/* and textures */
#define FIX_TEX_MAX		96		/* fix_model's textures */

extern Uint8 unk_0C25A55C[16];							/* never used */
extern Sint32 *chr_obj[CHR_SLOT_MAX][MODEL_OBJ_MAX];
extern Sint32 *stg_obj[STG_SLOT_MAX][MODEL_OBJ_MAX];
extern Sint32 *efc_obj[MODEL_OBJ_MAX];
extern Sint32 *fix_obj[128];
extern NLthd chr_thd[CHR_SLOT_MAX][MODEL_TEX_MAX];
extern NLthd stg_thd[STG_SLOT_MAX][MODEL_TEX_MAX];
extern NLthd efc_thd[MODEL_TEX_MAX];
extern NLthd fix_thd[FIX_TEX_MAX];
extern Uint8 unk_0C26A96C[4];							/* never used */

#endif
