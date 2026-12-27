/* What the young Bass is made of, by costume: the models for its bones, and the parts that swing about:
   one thing worn on the chest.
   The meshes in part/ are tools/partgen.py's. */
#include "types.h"
#include "pldraw.h"
#include "plsway.h"

/* costume 0 */
static Uint8 c0_model[] = {
	PART_BONE, 0, 1, 2, 7, 8, 9, 10, 13, 14, 20, 21, 22, 23, 26, 27,
	PART_EYE, 6, 19,
	PART_NONE
} ;

static HANG_DATA c0_chest_hang0 = {
	HANG_FIXED, BONE_CHEST, FALSE, 0,	/* kind, bone, base, hold */
	0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F,	/* hit_len, hit_rate, fall, bounce, r, deep */
	{ 0.0F, 0.0F, 0.0F },	/* pos */
	0, 0, 0,	/* ang */
	29	/* obj */
} ;

static SWAY_LIST c0_sway[] = {
	{ PART_HANG, &c0_chest_hang0 },
	{ PART_END, NULL }
} ;

static Uint32 c0_part[] = {
	( Uint32 )c0_model,
	PART_MOVE, ( Uint32 )c0_sway,
	0
} ;

/* by costume */
Uint32 *part_wakabass[] = {
	c0_part,
	NULL
} ;
