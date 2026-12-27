/* What Leon is made of, by costume: the models for its bones, and the parts that swing about:
   a cloth on the head and one on the chest, and in the second a thing on the waist. The third has none.
   The meshes in part/ are tools/partgen.py's. */
#include "types.h"
#include "pldraw.h"
#include "plsway.h"

/* costume 1 */
static Uint8 c1_model[] = {
	PART_BONE, 0, 1, 2, 8, 9, 10, 11, 14, 15, 21, 22, 23, 24, 27, 28,
	PART_SHADOW, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44,
	PART_EYE, 7, 20,
	PART_NONE
} ;

#include "part/leon_c1_chest_cloth0.h"

static SWAY_HIT c1_chest_cloth0_hit[] = {
	{ BONE_CHEST, SHAPE_OVAL, { 0.0F, 0.225F, -0.03F, 0.2F, 0.479F, 0.16F } },
	{ BONE_WAIST, SHAPE_OVAL, { 0.0F, 0.042F, -0.035F, 0.193F, 0.228F, 0.174F } },
	{ BONE_THIGH, SHAPE_POLE, { POLE_Z, -0.009F, -0.028F, 0.126F, -0.0F, 0.45F } },
	{ BONE_THIGH2, SHAPE_POLE, { POLE_Z, 0.009F, -0.028F, 0.126F, -0.0F, 0.45F } },
	{ 0, SHAPE_END }
} ;

static CLOTH_DATA c1_chest_cloth0 = {
	TRUE, BONE_CHEST, FALSE, 0, 11, 6, MID_HALF, 0,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.08F, 0.02F, 1.0F, 0.3F,	/* len, fall, follow, damp */
	0.005F, 0.025F, 0.7F, 0.0F, 1.0F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.1F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F },	/* wide */
	ANG_ALL_BY_POS,
	{ 0.108036F, 0.104358F, 0.089867F, 0.087067F, 0.096887F, 0.108345F, 0.096887F, 0.087067F, 0.089867F, 0.104358F,
		0.108036F, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT },	/* col_len */
	c1_chest_cloth0_pos, c1_chest_cloth0_ofs, c1_chest_cloth0_hit,
	c1_chest_cloth0_norm, c1_chest_cloth0_tri, c1_chest_cloth0_nsame, NULL
} ;

#include "part/leon_c1_head_cloth0.h"

static SWAY_HIT c1_head_cloth0_hit[] = {
	{ BONE_HEAD, SHAPE_POLE, { POLE_Y, 0.0F, 0.025F, 0.118F, 0.055F, 0.221F } },
	{ BONE_CHEST, SHAPE_POLE, { POLE_X, -0.074F, 0.205F, 0.139F, -0.131F, 0.131F } },
	{ 0, SHAPE_END }
} ;

static CLOTH_DATA c1_head_cloth0 = {
	TRUE, BONE_HEAD, FALSE, 1, 4, 4, MID_HALF, 0,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.073F, 0.02F, 1.0F, 0.2F,	/* len, fall, follow, damp */
	0.03F, 0.0F, 0.4F, 0.0F, 1.0F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.05F, 0.06F, 0.07F, 0.08F, 0.09F, 0.1F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F },	/* wide */
	ANG_ALL_BY_POS,
	COL_ALL_DEFAULT,
	c1_head_cloth0_pos, c1_head_cloth0_ofs, c1_head_cloth0_hit,
	NULL, NULL, NULL, NULL
} ;

static Uint16 c1_waist_rope0_obj[] = { 3 } ;

static ROPE_DATA c1_waist_rope0 = {
	1, BONE_WAIST, 0, ROPE_AS_BONE,	/* num, bone, model, kind */
	0.0F, 0.0F, 0.0F, 0.0F,	/* len, fall, follow, damp */
	{ 0.1162F, 0.1426F, 0.0786F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.1F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	NULL, c1_waist_rope0_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

static SWAY_SPHERE c1_sphere[] = {
	{ 0, 8, { 0.0F, 0.198F, -0.05F, 0.75F } },
	{ 0, 7976, { 0.0F, 0.198F, -0.05F, 0.75F } },
	{ 0, 10976, { 0.0F, 0.198F, -0.05F, 0.75F } },
	{ 0, 14944, { 0.0F, 0.198F, -0.05F, 0.75F } },
	{ 0, 18192, { 0.0F, 0.198F, -0.05F, 0.75F } },
	{ 1, 8, { -0.004F, 0.125F, -0.043F, 0.325F } },
	{ 1, 57608, { -0.004F, 0.125F, -0.043F, 0.325F } },
	{ OBJ_END }
} ;

static SWAY_LIST c1_sway[] = {
	{ PART_ROPE, &c1_waist_rope0 },
	{ PART_CLOTH, &c1_chest_cloth0 },
	{ PART_CLOTH, &c1_head_cloth0 },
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

#include "part/leon_c0_chest_cloth0.h"

static SWAY_HIT c0_chest_cloth0_hit[] = {
	{ BONE_THIGH, SHAPE_POLE, { POLE_Z, -0.008F, -0.011F, 0.135F, -0.0F, 0.45F } },
	{ BONE_THIGH2, SHAPE_POLE, { POLE_Z, 0.008F, -0.011F, 0.135F, -0.0F, 0.45F } },
	{ BONE_CHEST, SHAPE_OVAL, { 0.0F, 0.145F, 0.0F, 0.2F, 0.398F, 0.147F } },
	{ BONE_WAIST, SHAPE_OVAL, { 0.0F, 0.062F, -0.033F, 0.205F, 0.179F, 0.155F } },
	{ 0, SHAPE_END }
} ;

static CLOTH_DATA c0_chest_cloth0 = {
	TRUE, BONE_CHEST, FALSE, 0, 13, 4, MID_HALF, 0,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.065F, 0.02F, 1.0F, 0.3F,	/* len, fall, follow, damp */
	0.005F, 0.02F, 0.7F, 0.0F, 1.0F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.15F, 0.15F, 0.15F, 0.15F, 0.15F, 0.15F, 0.15F, 0.15F, 0.15F, 0.15F, 0.15F, 0.15F },	/* wide */
	ANG_ALL_BY_POS,
	{ 0.101653F, 0.092219F, 0.087344F, 0.082843F, 0.084441F, 0.09841F, 0.111105F, 0.09841F, 0.084441F, 0.082843F,
		0.087344F, 0.092219F, 0.101653F, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT },	/* col_len */
	c0_chest_cloth0_pos, c0_chest_cloth0_ofs, c0_chest_cloth0_hit,
	NULL, NULL, NULL, NULL
} ;

#include "part/leon_c0_head_cloth0.h"

static SWAY_HIT c0_head_cloth0_hit[] = {
	{ BONE_HEAD, SHAPE_POLE, { POLE_Y, 0.0F, 0.025F, 0.118F, 0.055F, 0.221F } },
	{ BONE_CHEST, SHAPE_POLE, { POLE_Y, 0.0F, -0.032F, 0.212F, -0.019F, 0.207F } },
	{ 0, SHAPE_END }
} ;

static CLOTH_DATA c0_head_cloth0 = {
	TRUE, BONE_HEAD, FALSE, 1, 4, 5, MID_HALF, 0,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.048F, 0.02F, 1.0F, 0.2F,	/* len, fall, follow, damp */
	0.01F, 0.0F, 0.6F, 0.0F, 1.0F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.05F, 0.06F, 0.07F, 0.08F, 0.09F, 0.1F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F },	/* wide */
	ANG_ALL_BY_POS,
	COL_ALL_DEFAULT,
	c0_head_cloth0_pos, c0_head_cloth0_ofs, c0_head_cloth0_hit,
	NULL, NULL, NULL, NULL
} ;

static SWAY_SPHERE c0_sphere[] = {
	{ 0, 8, { -0.0F, 0.147F, -0.048F, 0.6F } },
	{ 0, 6720, { -0.0F, 0.147F, -0.048F, 0.6F } },
	{ 0, 9680, { -0.0F, 0.147F, -0.048F, 0.6F } },
	{ 1, 8, { -0.002F, 0.14F, -0.086F, 0.3F } },
	{ 1, 58512, { -0.002F, 0.14F, -0.086F, 0.3F } },
	{ OBJ_END }
} ;

static SWAY_LIST c0_sway[] = {
	{ PART_CLOTH, &c0_chest_cloth0 },
	{ PART_CLOTH, &c0_head_cloth0 },
	{ PART_SPHERE, c0_sphere },
	{ PART_END, NULL }
} ;

static Uint32 c0_part[] = {
	( Uint32 )c0_model,
	PART_MOVE, ( Uint32 )c0_sway,
	0
} ;

/* costume 2 */
static Uint8 c2_model[] = {
	PART_BONE, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14,
	PART_NONE
} ;

static Uint32 c2_part[] = {
	( Uint32 )c2_model,
	0
} ;

/* by costume */
Uint32 *part_leon[] = {
	c0_part,
	c1_part,
	c2_part,
	NULL
} ;
