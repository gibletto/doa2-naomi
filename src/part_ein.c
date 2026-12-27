/* What Ein is made of, by costume: the models for its bones, and the parts that swing about:
   a cloth on the chest in each.
   The meshes in part/ are tools/partgen.py's. */
#include "types.h"
#include "pldraw.h"
#include "plsway.h"

/* costume 1 */
static Uint8 c1_model[] = {
	PART_BONE, 0, 1, 2, 7, 8, 9, 10, 13, 14, 20, 21, 22, 23, 26, 27,
	PART_SHADOW, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43,
	PART_EXTRA, 25, 25, 25,
	PART_EYE, 6, 19,
	PART_NONE
} ;

#include "part/ein_c1_chest_cloth0.h"

static SWAY_HIT c1_chest_cloth0_hit[] = {
	{ BONE_CHEST, SHAPE_OVAL, { 0.0F, 0.115F, 0.0F, 0.165F, 0.285F, 0.133F } },
	{ BONE_WAIST, SHAPE_OVAL, { 0.0F, 0.102F, -0.016F, 0.162F, 0.189F, 0.129F } },
	{ 0, SHAPE_END }
} ;

static CLOTH_DATA c1_chest_cloth0 = {
	TRUE, BONE_CHEST, FALSE, 0, 13, 2, MID_HALF, 0,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.123F, 0.017F, 0.7F, 0.2F,	/* len, fall, follow, damp */
	0.0F, 0.025F, 0.8F, 0.0F, 1.0F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.065F, 0.065F, 0.065F, 0.065F, 0.065F, 0.065F, 0.065F, 0.065F, 0.065F, 0.065F },	/* wide */
	ANG_ALL_BY_POS,
	{ 0.093563F, 0.097497F, 0.09684F, 0.095316F, 0.09446F, 0.095421F, 0.095582F, 0.095421F, 0.09446F, 0.095316F,
		0.09684F, 0.097497F, 0.093563F, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT },	/* col_len */
	c1_chest_cloth0_pos, c1_chest_cloth0_ofs, c1_chest_cloth0_hit,
	NULL, NULL, NULL, NULL
} ;

static SWAY_SPHERE c1_sphere[] = {
	{ 0, 8, { 0.0F, 0.112F, -0.01F, 0.4F } },
	{ 0, 6976, { 0.0F, 0.112F, -0.01F, 0.4F } },
	{ OBJ_END }
} ;

static SWAY_LIST c1_sway[] = {
	{ PART_CLOTH, &c1_chest_cloth0 },
	{ PART_SPHERE, c1_sphere },
	{ PART_END, NULL }
} ;

static Uint32 c1_part[] = {
	( Uint32 )c1_model,
	PART_MOVE, ( Uint32 )c1_sway,
	0
} ;

/* costume 0 */
static Uint8 c0_model[] = {
	PART_BONE, 0, 1, 2, 7, 8, 9, 10, 13, 14, 20, 21, 22, 23, 26, 27,
	PART_SHADOW, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43,
	PART_EYE, 6, 19,
	PART_NONE
} ;

#include "part/ein_c0_chest_cloth0.h"

static SWAY_HIT c0_chest_cloth0_hit[] = {
	{ BONE_CHEST, SHAPE_OVAL, { 0.0F, 0.172F, -0.008F, 0.168F, 0.415F, 0.126F } },
	{ BONE_WAIST, SHAPE_OVAL, { 0.0F, 0.075F, -0.013F, 0.181F, 0.197F, 0.148F } },
	{ BONE_THIGH, SHAPE_POLE, { POLE_Z, 0.01F, -0.008F, 0.109F, 0.0F, 0.45F } },
	{ BONE_THIGH2, SHAPE_POLE, { POLE_Z, -0.01F, -0.008F, 0.109F, 0.0F, 0.45F } },
	{ 0, SHAPE_END }
} ;

static CLOTH_DATA c0_chest_cloth0 = {
	TRUE, BONE_CHEST, FALSE, 0, 13, 4, MID_HALF, 0,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.123F, 0.02F, 0.75F, 0.2F,	/* len, fall, follow, damp */
	0.01F, 0.025F, 0.9F, 0.0F, 1.0F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F },	/* wide */
	ANG_ALL_BY_POS,
	{ 0.103223F, 0.102557F, 0.106186F, 0.108583F, 0.107297F, 0.106521F, 0.106596F, 0.106521F, 0.107297F, 0.108583F,
		0.106186F, 0.102557F, 0.103223F, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT },	/* col_len */
	c0_chest_cloth0_pos, c0_chest_cloth0_ofs, c0_chest_cloth0_hit,
	NULL, NULL, NULL, NULL
} ;

static SWAY_SPHERE c0_sphere[] = {
	{ 0, 8, { 0.0F, 0.033F, 0.005F, 0.6F } },
	{ 0, 7936, { 0.0F, -0.035F, 0.058F, 0.58F } },
	{ 0, 9520, { 0.0F, 0.075F, 0.007F, 0.32F } },
	{ 0, 14640, { 0.0F, 0.075F, 0.007F, 0.32F } },
	{ 0, 19096, { 0.0F, 0.033F, 0.005F, 0.6F } },
	{ 0, 31088, { 0.0F, 0.033F, 0.005F, 0.6F } },
	{ 0, 33376, { 0.0F, 0.033F, 0.005F, 0.6F } },
	{ OBJ_END }
} ;

static SWAY_LIST c0_sway[] = {
	{ PART_CLOTH, &c0_chest_cloth0 },
	{ PART_SPHERE, c0_sphere },
	{ PART_END, NULL }
} ;

static Uint32 c0_part[] = {
	( Uint32 )c0_model,
	PART_MOVE, ( Uint32 )c0_sway,
	0
} ;

/* by costume */
Uint32 *part_ein[] = {
	c0_part,
	c1_part,
	NULL
} ;
