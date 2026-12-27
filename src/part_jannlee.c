/* What Jann Lee is made of, by costume: the models for its bones, and the parts that swing about:
   two cloths on the chest, or in the third one and two ropes on the head.
   The meshes in part/ are tools/partgen.py's. */
#include "types.h"
#include "pldraw.h"
#include "plsway.h"

/* costume 2 */
static Uint8 c2_model[] = {
	PART_BONE, 0, 1, 2, 7, 8, 9, 10, 13, 14, 20, 21, 22, 23, 26, 27,
	PART_SHADOW, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44,
	PART_EYE, 6, 19,
	PART_NONE
} ;

static SWAY_HIT c2_head_rope0_hit[] = {
	{ BONE_CHEST, SHAPE_ROUND, { -0.23F, 0.23F, -0.1F, 0.317F, -0.148F, 0.108F } },
	{ BONE_HEAD, SHAPE_POLE, { POLE_Y, 0.0F, 0.027F, 0.1F, -0.08F, 0.164F } },
	{ 0, SHAPE_END }
} ;

static Uint16 c2_head_rope0_obj[] = { OBJ_SKIN, 28 } ;

#include "part/jannlee_c2_head_rope0.h"

static ROPE_DATA c2_head_rope0 = {
	6, BONE_HEAD, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.08F, 0.015F, 1.45F, 0.5F,	/* len, fall, follow, damp */
	{ 0.007F, 0.1166F, -0.0795F },	/* pos */
	{ 0.007F, 0.001F, -0.008F },	/* dir */
	0.3F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c2_head_rope0_hit, c2_head_rope0_obj, c2_head_rope0_vtx, c2_head_rope0_ofs, c2_head_rope0_same, NULL, NULL, NULL
} ;

static ROPE_DATA c2_head_rope1 = {
	6, BONE_HEAD, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.08F, 0.013F, 1.2F, 0.6F,	/* len, fall, follow, damp */
	{ -0.007F, 0.1166F, -0.0795F },	/* pos */
	{ -0.007F, 0.001F, -0.006F },	/* dir */
	0.3F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c2_head_rope0_hit, c2_head_rope0_obj, c2_head_rope0_vtx, c2_head_rope0_ofs, c2_head_rope0_same, NULL, NULL, NULL
} ;

#include "part/jannlee_c2_chest_cloth0.h"

static SWAY_HIT c2_chest_cloth0_hit[] = {
	{ BONE_CHEST, SHAPE_OVAL, { 0.0F, 0.144F, -0.005F, 0.166F, 0.368F, 0.131F } },
	{ 0, SHAPE_END }
} ;

static CLOTH_DATA c2_chest_cloth0 = {
	TRUE, BONE_CHEST, FALSE, 0, 13, 3, MID_HALF, 0,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.053F, 0.015F, 0.7F, 0.4F,	/* len, fall, follow, damp */
	0.0F, 0.025F, 0.9F, 0.0F, 0.6F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.076F, 0.076F, 0.076F, 0.08F, 0.08F, 0.08F, 0.08F, 0.08F, 0.08F, 0.08F, 0.08F, 0.08F },	/* wide */
	ANG_ALL_BY_POS,
	{ 0.055068F, 0.052438F, 0.047876F, 0.04486F, 0.04962F, 0.052248F, 0.05436F, 0.052248F, 0.04962F, 0.04486F,
		0.047876F, 0.052438F, 0.055068F, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT },	/* col_len */
	c2_chest_cloth0_pos, c2_chest_cloth0_ofs, c2_chest_cloth0_hit,
	NULL, NULL, NULL, NULL
} ;

static SWAY_SPHERE c2_sphere[] = {
	{ 0, 8, { -0.0F, 0.139F, -0.014F, 0.32F } },
	{ 0, 15688, { -0.0F, 0.139F, -0.014F, 0.32F } },
	{ 0, 18248, { -0.0F, 0.139F, -0.014F, 0.32F } },
	{ 0, 20568, { -0.0F, 0.139F, -0.014F, 0.32F } },
	{ OBJ_END }
} ;

static SWAY_LIST c2_sway[] = {
	{ PART_ROPE, &c2_head_rope0 },
	{ PART_ROPE, &c2_head_rope1 },
	{ PART_CLOTH, &c2_chest_cloth0 },
	{ PART_SPHERE, c2_sphere },
	{ PART_END, NULL }
} ;

static Uint32 c2_part[] = {
	( Uint32 )c2_model,
	PART_MOVE, ( Uint32 )c2_sway,
	0
} ;

/* costume 0 */
static Uint8 c0_model[] = {
	PART_BONE, 0, 1, 2, 8, 9, 10, 11, 14, 15, 21, 22, 23, 24, 27, 28,
	PART_SHADOW, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45,
	PART_EYE, 7, 20,
	PART_NONE
} ;

#include "part/jannlee_c0_chest_cloth0.h"

static SWAY_HIT c0_chest_cloth0_hit[] = {
	{ BONE_CHEST, SHAPE_OVAL, { 0.0F, 0.171F, -0.008F, 0.173F, 0.388F, 0.138F } },
	{ BONE_WAIST, SHAPE_OVAL, { 0.0F, 0.051F, -0.016F, 0.175F, 0.206F, 0.141F } },
	{ BONE_THIGH, SHAPE_POLE, { POLE_Z, 0.015F, -0.02F, 0.123F, 0.0F, 0.32F } },
	{ BONE_THIGH2, SHAPE_POLE, { POLE_Z, -0.015F, -0.02F, 0.123F, 0.0F, 0.32F } },
	{ 0, SHAPE_END }
} ;

static CLOTH_DATA c0_chest_cloth0 = {
	TRUE, BONE_CHEST, FALSE, 0, 13, 3, MID_HALF, 0,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.1F, 0.01F, 1.0F, 0.2F,	/* len, fall, follow, damp */
	0.003F, 0.02F, 0.9F, 0.0F, 1.0F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.08F, 0.09F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F },	/* wide */
	ANG_ALL_BY_POS,
	{ 0.078914F, 0.083676F, 0.08976F, 0.098551F, 0.108162F, 0.111828F, 0.111901F, 0.111828F, 0.108162F, 0.098551F,
		0.08976F, 0.083676F, 0.078914F, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT },	/* col_len */
	c0_chest_cloth0_pos, c0_chest_cloth0_ofs, c0_chest_cloth0_hit,
	NULL, NULL, NULL, NULL
} ;

#include "part/jannlee_c0_chest_cloth1.h"

static SWAY_HIT c0_chest_cloth1_hit[] = {
	{ BONE_HEAD, SHAPE_POLE, { POLE_Y, 0.0F, -0.006F, 0.069F, -0.08F, 0.164F } },
	{ BONE_HEAD, SHAPE_POLE, { POLE_Z, 0.0F, 0.067F, 0.063F, -0.011F, 0.053F } },
	{ 0, SHAPE_END }
} ;

static CLOTH_DATA c0_chest_cloth1 = {
	TRUE, BONE_CHEST, FALSE, 0, 11, 3, MID_HALF, 0,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.1F, 0.01F, 0.5F, 0.2F,	/* len, fall, follow, damp */
	0.01F, -0.03F, 0.9F, 0.0F, 1.0F, 0.03F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.05F, 0.052F, 0.055F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F },	/* wide */
	ANG_ALL_BY_POS,
	{ 0.023772F, 0.016647F, 0.010942F, 0.010759F, 0.012396F, 0.012396F, 0.012396F, 0.010759F, 0.010942F, 0.016647F,
		0.023772F, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT },	/* col_len */
	c0_chest_cloth1_pos, c0_chest_cloth1_ofs, c0_chest_cloth1_hit,
	NULL, NULL, NULL, NULL
} ;

static SWAY_SPHERE c0_sphere[] = {
	{ 0, 8, { 0.0F, 0.01F, -0.018F, 0.5F } },
	{ 0, 7464, { 0.0F, 0.01F, -0.018F, 0.5F } },
	{ 0, 11064, { 0.0F, 0.01F, -0.018F, 0.5F } },
	{ 0, 13656, { 0.0F, 0.01F, -0.018F, 0.5F } },
	{ 0, 21064, { 0.0F, 0.01F, -0.018F, 0.5F } },
	{ 0, 9296, { 0.0F, 0.01F, -0.018F, 0.5F } },
	{ OBJ_END }
} ;

static SWAY_LIST c0_sway[] = {
	{ PART_CLOTH, &c0_chest_cloth0 },
	{ PART_CLOTH, &c0_chest_cloth1 },
	{ PART_SPHERE, c0_sphere },
	{ PART_END, NULL }
} ;

/* costume 1 */
static TEX_SWAP c1_swap[] = {
	SWAP_ALWAYS,
	30,		/* TEX_SWAP_SKIP */
	46, 0,		/* TEX_SWAP_OBJ_NUM, TEX_SWAP_OBJ */
	5,		/* TEX_SWAP_TEX_NUM */
	2, 34, 3, 35, 4, 36, 7, 37, 27, 38
} ;

/* costume 0 */
static Uint32 c0_part[] = {
	( Uint32 )c0_model,
	PART_MOVE, ( Uint32 )c0_sway,
	0
} ;

/* costume 1 */
static Uint32 c1_part[] = {
	( Uint32 )c0_model,
	PART_MOVE, ( Uint32 )c0_sway,
	PART_SWAP, ( Uint32 )c1_swap,
	0
} ;

/* by costume */
Uint32 *part_jannlee[] = {
	c0_part,
	c1_part,
	c2_part,
	NULL
} ;
