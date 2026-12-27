/* What Lei Fang is made of, by costume: the models for its bones, and the parts that swing about:
   two ropes on the head, in the first two with two cloths from the waist; in the fourth one rope on the head and two
   on each foot.
   The meshes in part/ are tools/partgen.py's. */
#include "types.h"
#include "pldraw.h"
#include "plsway.h"

/* costume 2 */
static Uint8 c2_model[] = {
	PART_BONE, 0, 1, 2, 6, 7, 8, 9, 17, 18, 23, 24, 25, 26, 34, 35,
	PART_SHADOW, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51,
	PART_EYE, 5, 22,
	PART_NONE
} ;

static Uint16 c2_head_rope0_obj[] = { 12, 13, 14, 15, 16 } ;

static Uint16 c2_head_rope1_obj[] = { 29, 30, 31, 32, 33 } ;

static SWAY_HIT c2_head_rope0_hit[] = {
	{ BONE_HEAD, SHAPE_POLE, { POLE_Y, 0.0F, 0.0F, 0.09F, -0.054F, 0.158F } },
	{ 0, SHAPE_END }
} ;

static ROPE_DATA c2_head_rope0 = {
	5, BONE_HEAD, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.036F, 0.012F, 0.7F, 0.5F,	/* len, fall, follow, damp */
	{ 0.0778F, 0.1673F, -0.0015F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.7F, 0.0F, 0.5F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c2_head_rope0_hit, c2_head_rope0_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

static ROPE_DATA c2_head_rope1 = {
	5, BONE_HEAD, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.036F, 0.012F, 0.7F, 0.5F,	/* len, fall, follow, damp */
	{ -0.0778F, 0.1673F, -0.0015F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.7F, 0.0F, 0.5F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c2_head_rope0_hit, c2_head_rope1_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

static SWAY_LIST c2_sway[] = {
	{ PART_ROPE, &c2_head_rope0 },
	{ PART_ROPE, &c2_head_rope1 },
	{ PART_END, NULL }
} ;

static Uint32 c2_part[] = {
	( Uint32 )c2_model,
	PART_MOVE, ( Uint32 )c2_sway,
	0
} ;

/* costume 0 */
static Uint8 c0_model[] = {
	PART_BONE, 0, 1, 2, 7, 8, 9, 11, 20, 21, 28, 29, 30, 32, 41, 42,
	PART_SHADOW, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59,
	PART_EYE, 6, 27,
	PART_NONE
} ;

static Uint16 c0_head_rope0_obj[] = { 14, 15, 16, 17, 18 } ;

static Uint16 c0_head_rope1_obj[] = { 35, 36, 37, 38, 39 } ;

static SWAY_HIT c0_head_rope0_hit[] = {
	{ BONE_HEAD, SHAPE_POLE, { POLE_Y, 0.0F, 0.0F, 0.09F, -0.054F, 0.158F } },
	{ 0, SHAPE_END }
} ;

static ROPE_DATA c0_head_rope0 = {
	5, BONE_HEAD, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.036F, 0.012F, 0.7F, 0.5F,	/* len, fall, follow, damp */
	{ 0.0778F, 0.1673F, -0.0015F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.7F, 0.0F, 0.5F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_head_rope0_hit, c0_head_rope0_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

static ROPE_DATA c0_head_rope1 = {
	5, BONE_HEAD, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.036F, 0.012F, 0.7F, 0.5F,	/* len, fall, follow, damp */
	{ -0.0778F, 0.1673F, -0.0015F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.7F, 0.0F, 0.5F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_head_rope0_hit, c0_head_rope1_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

#include "part/leifang_c0_waist_cloth0.h"

static SWAY_HIT c0_waist_cloth0_hit[] = {
	{ BONE_CHEST, SHAPE_POLE, { POLE_Y, 0.0F, -0.0F, 0.11F, -0.04F, 0.225F } },
	{ BONE_WAIST, SHAPE_BALL, { 0.0F, 0.048F, -0.056F, 0.14F } },
	{ BONE_THIGH, SHAPE_POLE, { POLE_Z, 0.02F, -0.01F, 0.085F, -0.0F, 0.4F } },
	{ BONE_THIGH2, SHAPE_POLE, { POLE_Z, -0.02F, -0.01F, 0.085F, -0.0F, 0.4F } },
	{ 0, SHAPE_END }
} ;

/* the chest's pole lies along z, with the height's numbers: Tecmo's slip, it seems, for POLE_Y */
static SWAY_HIT c0_waist_cloth1_hit[] = {
	{ BONE_CHEST, SHAPE_POLE, { POLE_Z, 0.0F, 0.0F, 0.107F, -0.05F, 0.231F } },
	{ BONE_WAIST, SHAPE_BALL, { 0.0F, 0.01F, 0.0F, 0.155F } },
	{ BONE_THIGH, SHAPE_POLE, { POLE_Z, 0.02F, -0.01F, 0.09F, -0.0F, 0.45F } },
	{ BONE_THIGH2, SHAPE_POLE, { POLE_Z, -0.02F, -0.01F, 0.09F, -0.0F, 0.45F } },
	{ BONE_SHIN, SHAPE_POLE, { POLE_Z, 0.01F, 0.0F, 0.08F, -0.45F } },
	{ BONE_SHIN2, SHAPE_POLE, { POLE_Z, -0.01F, 0.0F, 0.08F, -0.45F } },
	{ 0, SHAPE_END }
} ;

static CLOTH_DATA c0_waist_cloth0 = {
	TRUE, BONE_WAIST, FALSE, 2, 5, 8, MID_HALF, 0,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.094F, 0.025F, 0.7F, 0.5F,	/* len, fall, follow, damp */
	0.01F, 0.08F, 0.5F, 0.0F, 1.0F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.075F, 0.08F, 0.09F, 0.09F, 0.09F, 0.09F, 0.09F, 0.09F, 0.09F, 0.09F, 0.09F, 0.09F },	/* wide */
	{ 0 },	/* ang */
	COL_ALL_DEFAULT,
	c0_waist_cloth0_pos, c0_waist_cloth0_ofs, c0_waist_cloth0_hit,
	NULL, NULL, NULL, NULL
} ;

static CLOTH_DATA c0_waist_cloth1 = {
	TRUE, BONE_WAIST, FALSE, 2, 4, 7, MID_HALF, 0,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.105F, 0.025F, 0.7F, 0.5F,	/* len, fall, follow, damp */
	0.01F, 0.08F, 0.5F, 0.0F, 1.0F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.12F, 0.12F, 0.12F, 0.12F, 0.125F, 0.125F, 0.125F, 0.125F, 0.125F, 0.125F, 0.125F, 0.125F },	/* wide */
	{ 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000,
		0x8000, 0x8000 },	/* ang */
	COL_ALL_DEFAULT,
	c0_waist_cloth1_pos, c0_waist_cloth1_ofs, c0_waist_cloth1_hit,
	c0_waist_cloth1_norm, c0_waist_cloth1_tri, c0_waist_cloth1_nsame, NULL
} ;

static SWAY_SPHERE c0_sphere[] = {
	{ 2, 8, { 0.0F, 0.1F, -0.018F, 0.85F } },
	{ 2, 13184, { 0.0F, 0.1F, -0.018F, 0.85F } },
	{ 2, 17216, { 0.0F, 0.1F, -0.018F, 0.85F } },
	{ OBJ_END }
} ;

static SWAY_LIST c0_sway[] = {
	{ PART_ROPE, &c0_head_rope0 },
	{ PART_ROPE, &c0_head_rope1 },
	{ PART_CLOTH, &c0_waist_cloth0 },
	{ PART_CLOTH, &c0_waist_cloth1 },
	{ PART_SPHERE, c0_sphere },
	{ PART_END, NULL }
} ;

/* costume 1 */
static TEX_SWAP c1_swap[] = {
	SWAP_ALWAYS,
	60,		/* TEX_SWAP_SKIP */
	61, 0,		/* TEX_SWAP_OBJ_NUM, TEX_SWAP_OBJ */
	5,		/* TEX_SWAP_TEX_NUM */
	2, 30, 3, 31, 4, 32, 28, 34, 5, 33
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

/* costume 3 */
static Uint8 c3_model[] = {
	PART_BONE, 0, 1, 2, 6, 7, 8, 10, 14, 15, 21, 22, 23, 25, 29, 30,
	PART_SHADOW, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46,
	PART_EYE, 5, 20,
	PART_NONE
} ;

#include "part/leifang_c3_foot_rope0.h"

static Uint16 c3_foot_rope0_obj[] = { OBJ_SKIN, 9 } ;

static Uint16 c3_foot2_rope0_obj[] = { OBJ_SKIN, 24 } ;

static SWAY_HIT c3_foot_rope0_hit[] = {
	{ BONE_SHIN, SHAPE_POLE, { POLE_Z, 0.0F, 0.0F, 0.055F, -0.415F, 0.028F } },
	{ BONE_FOOT, SHAPE_OVAL, { -0.005F, -0.092F, -0.032F, 0.078F, 0.141F, 0.185F } },
	{ BONE_FOOT, SHAPE_POLE, { POLE_Z, -0.006F, -0.093F, 0.067F, -0.022F, 0.165F } },
	{ 0, SHAPE_END }
} ;

static SWAY_HIT c3_foot2_rope0_hit[] = {
	{ BONE_SHIN2, SHAPE_POLE, { POLE_Z, 0.0F, 0.0F, 0.055F, -0.415F, 0.028F } },
	{ BONE_FOOT2, SHAPE_OVAL, { 0.005F, -0.092F, -0.032F, 0.078F, 0.141F, 0.185F } },
	{ BONE_FOOT2, SHAPE_POLE, { POLE_Z, 0.006F, -0.093F, 0.067F, -0.022F, 0.165F } },
	{ 0, SHAPE_END }
} ;

static ROPE_DATA c3_foot_rope0 = {
	5, BONE_FOOT, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.030544F, 0.01F, 1.2F, 0.3F,	/* len, fall, follow, damp */
	{ -0.0047F, 0.0314F, 0.0639F },	/* pos */
	{ 0.005F, 0.0F, 0.0F },	/* dir */
	0.5F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c3_foot_rope0_hit, c3_foot_rope0_obj, c3_foot_rope0_vtx, c3_foot_rope0_ofs, c3_foot_rope0_same, NULL, NULL, NULL
} ;

static ROPE_DATA c3_foot_rope1 = {
	5, BONE_FOOT, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.030544F, 0.01F, 1.2F, 0.3F,	/* len, fall, follow, damp */
	{ -0.0047F, 0.0314F, 0.0639F },	/* pos */
	{ -0.005F, 0.0F, 0.0F },	/* dir */
	0.5F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c3_foot_rope0_hit, c3_foot_rope0_obj, c3_foot_rope0_vtx, c3_foot_rope0_ofs, c3_foot_rope0_same, NULL, NULL, NULL
} ;

static ROPE_DATA c3_foot2_rope0 = {
	5, BONE_FOOT2, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.030544F, 0.01F, 1.2F, 0.3F,	/* len, fall, follow, damp */
	{ 0.0047F, 0.0314F, 0.0639F },	/* pos */
	{ 0.005F, 0.0F, 0.0F },	/* dir */
	0.5F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c3_foot2_rope0_hit, c3_foot2_rope0_obj, c3_foot2_rope0_vtx, c3_foot2_rope0_ofs, c3_foot2_rope0_same, NULL, NULL, NULL
} ;

static ROPE_DATA c3_foot2_rope1 = {
	5, BONE_FOOT2, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.030544F, 0.01F, 1.2F, 0.3F,	/* len, fall, follow, damp */
	{ 0.0047F, 0.0314F, 0.0639F },	/* pos */
	{ -0.005F, 0.0F, 0.0F },	/* dir */
	0.5F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c3_foot2_rope0_hit, c3_foot2_rope0_obj, c3_foot2_rope0_vtx, c3_foot2_rope0_ofs, c3_foot2_rope0_same, NULL, NULL, NULL
} ;

#include "part/leifang_c3_head_rope0.h"

static Uint16 c3_head_rope0_obj[] = { OBJ_SKIN, 17 } ;

static SWAY_HIT c3_head_rope0_hit[] = {
	{ BONE_HEAD, SHAPE_POLE, { POLE_Y, 0.0F, 0.0F, 0.1F, -0.08F, 0.27F } },
	{ 0, SHAPE_END }
} ;

static ROPE_DATA c3_head_rope0 = {
	7, BONE_HEAD, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.027F, 0.015F, 0.7F, 0.3F,	/* len, fall, follow, damp */
	{ 0.0F, 0.217F, -0.0664F },	/* pos */
	{ 0.0F, 0.0F, -0.025F },	/* dir */
	0.6F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c3_head_rope0_hit, c3_head_rope0_obj, c3_head_rope0_vtx, c3_head_rope0_ofs, c3_head_rope0_same, NULL, NULL, NULL
} ;

static SWAY_LIST c3_sway[] = {
	{ PART_ROPE, &c3_foot_rope0 },
	{ PART_ROPE, &c3_foot_rope1 },
	{ PART_ROPE, &c3_foot2_rope0 },
	{ PART_ROPE, &c3_foot2_rope1 },
	{ PART_ROPE, &c3_head_rope0 },
	{ PART_END, NULL }
} ;

static Uint32 c3_part[] = {
	( Uint32 )c3_model,
	PART_MOVE, ( Uint32 )c3_sway,
	0
} ;

/* by costume */
Uint32 *part_leifang[] = {
	c0_part,
	c1_part,
	c2_part,
	c3_part,
	NULL
} ;
