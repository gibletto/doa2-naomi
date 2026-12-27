/* What Kasumi is made of, by costume: the models for its bones, and the parts that swing about:
   a rope on the head, ropes and cloths from the waist, and those that go to a hand by pl_shine.
   The meshes in part/ are tools/partgen.py's. */
#include "types.h"
#include "pldraw.h"
#include "plsway.h"

/* costume 0 */
static Uint8 c0_model[] = {
	PART_BONE, 0, 4, 5, 13, 14, 15, 17, 21, 22, 29, 30, 31, 33, 37, 38,
	PART_EXTRA, 1, 2, 3,
	PART_SHADOW, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55,
	PART_EYE, 12, 28,
	PART_NONE
} ;

static Uint16 c0_head_rope0_obj[] = { 24, 24, 24, 24, 24, 25 } ;

static SWAY_HIT c0_head_rope0_hit[] = {
	{ BONE_CHEST, SHAPE_ROUND, { -0.2F, 0.2F, -0.1F, 0.3F, -0.11F, 0.08F } },
	{ BONE_HEAD, SHAPE_POLE, { POLE_Y, 0.0F, 0.031F, 0.105F, -0.08F, 0.178F } },
	{ 0, SHAPE_END }
} ;

static ROPE_DATA c0_head_rope0 = {
	6, BONE_HEAD, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.045F, 0.01F, 1.0F, 0.3F,	/* len, fall, follow, damp */
	{ 0.0F, 0.074F, -0.0534F },	/* pos */
	{ -0.0F, 0.0F, -0.008F },	/* dir */
	0.6F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_head_rope0_hit, c0_head_rope0_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

static Uint16 c0_waist_rope0_obj[] = { 20 } ;

static Uint16 c0_waist_rope1_obj[] = { 36 } ;

static ROPE_DATA c0_waist_rope0 = {
	1, BONE_WAIST, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.1F, 0.02F, 1.0F, 0.3F,	/* len, fall, follow, damp */
	{ 0.1392F, 0.1033F, 0.0F },	/* pos */
	{ 0.0006F, 0.0F, -0.0F },	/* dir */
	0.5F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	NULL, c0_waist_rope0_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

static ROPE_DATA c0_waist_rope1 = {
	1, BONE_WAIST, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.1F, 0.02F, 1.0F, 0.3F,	/* len, fall, follow, damp */
	{ -0.1392F, 0.1033F, 0.0F },	/* pos */
	{ -0.0006F, 0.0F, -0.0F },	/* dir */
	0.5F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	NULL, c0_waist_rope1_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

#include "part/kasumi_c0_waist_rope2.h"

static Uint16 c0_waist_rope2_obj[] = { OBJ_SKIN, 16 } ;

static Uint16 c0_waist_rope4_obj[] = { OBJ_SKIN, 32 } ;

static SWAY_HIT c0_waist_rope2_hit[] = {
	{ BONE_WAIST, SHAPE_BALL, { 0.0F, 0.05F, -0.01F, 0.15F } },
	{ BONE_THIGH, SHAPE_POLE, { POLE_Z, 0.0F, 0.0F, 0.1F, -0.0F, 0.45F } },
	{ 0, SHAPE_END }
} ;

static SWAY_HIT c0_waist_rope4_hit[] = {
	{ BONE_WAIST, SHAPE_BALL, { 0.0F, 0.05F, -0.01F, 0.15F } },
	{ BONE_THIGH2, SHAPE_POLE, { POLE_Z, 0.0F, 0.0F, 0.1F, -0.0F, 0.45F } },
	{ 0, SHAPE_END }
} ;

static ROPE_DATA c0_waist_rope2 = {
	4, BONE_WAIST, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.05675F, 0.015F, 1.2F, 0.2F,	/* len, fall, follow, damp */
	{ 0.1392F, 0.1033F, 0.0F },	/* pos */
	{ 0.0F, 0.0F, 0.005F },	/* dir */
	0.5F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_waist_rope2_hit, c0_waist_rope2_obj, c0_waist_rope2_vtx, c0_waist_rope2_ofs, c0_waist_rope2_same, NULL, NULL, NULL
} ;

static ROPE_DATA c0_waist_rope3 = {
	4, BONE_WAIST, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.05675F, 0.015F, 1.2F, 0.2F,	/* len, fall, follow, damp */
	{ 0.1392F, 0.1033F, 0.0F },	/* pos */
	{ 0.0F, 0.0F, -0.005F },	/* dir */
	0.5F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_waist_rope2_hit, c0_waist_rope2_obj, c0_waist_rope2_vtx, c0_waist_rope2_ofs, c0_waist_rope2_same, NULL, NULL, NULL
} ;

static ROPE_DATA c0_waist_rope4 = {
	4, BONE_WAIST, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.05675F, 0.015F, 1.2F, 0.2F,	/* len, fall, follow, damp */
	{ -0.1392F, 0.1033F, 0.0F },	/* pos */
	{ 0.0F, 0.0F, 0.005F },	/* dir */
	0.5F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_waist_rope4_hit, c0_waist_rope4_obj, c0_waist_rope4_vtx, c0_waist_rope4_ofs, c0_waist_rope4_same, NULL, NULL, NULL
} ;

static ROPE_DATA c0_waist_rope5 = {
	4, BONE_WAIST, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.05675F, 0.015F, 1.2F, 0.2F,	/* len, fall, follow, damp */
	{ -0.1392F, 0.1033F, 0.0F },	/* pos */
	{ 0.0F, 0.0F, -0.005F },	/* dir */
	0.5F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_waist_rope4_hit, c0_waist_rope4_obj, c0_waist_rope4_vtx, c0_waist_rope4_ofs, c0_waist_rope4_same, NULL, NULL, NULL
} ;

#include "part/kasumi_c0_waist_rope6.h"

static Uint16 c0_waist_rope6_obj[] = { OBJ_SKIN, 8 } ;

static Uint16 c0_waist_rope7_obj[] = { OBJ_SKIN, 9 } ;

static SWAY_HIT c0_waist_rope6_hit[] = {
	{ BONE_CHEST, SHAPE_BOX, { -0.14F, 0.14F, -0.1F, 0.3F, -0.11F, 0.08F } },
	{ BONE_WAIST, SHAPE_BALL, { 0.0F, 0.05F, -0.01F, 0.15F } },
	{ BONE_THIGH2, SHAPE_POLE, { POLE_Z, 0.0F, 0.0F, 0.1F, -0.0F, 0.45F } },
	{ 0, SHAPE_END }
} ;

static SWAY_HIT c0_hand2_rope0_hit[] = {
	{ BONE_THIGH2, SHAPE_POLE, { POLE_Z, 0.0F, 0.0F, 0.1F, -0.0F, 0.45F } },
	{ BONE_THIGH, SHAPE_POLE, { POLE_Z, 0.0F, 0.0F, 0.1F, -0.0F, 0.45F } },
	{ BONE_FOREARM2, SHAPE_POLE, { POLE_Z, 0.0F, 0.0F, 0.055F, -0.27F } },
	{ BONE_ARM2, SHAPE_POLE, { POLE_Z, 0.0F, 0.013F, 0.075F, 0.039F, 0.228F } },
	{ 0, SHAPE_END }
} ;

static ROPE_DATA c0_waist_rope6 = {
	11, BONE_WAIST, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.05F, 0.02F, 1.2F, 0.3F,	/* len, fall, follow, damp */
	{ -0.2336F, 0.2201F, -0.0723F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.4F, 0.0F, 1.0F, 1.0F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_waist_rope6_hit, c0_waist_rope6_obj, c0_waist_rope6_vtx, c0_waist_rope6_ofs, c0_waist_rope6_same, NULL, NULL, NULL
} ;

static ROPE_DATA c0_waist_rope7 = {
	7, BONE_WAIST, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.05F, 0.017F, 1.6F, 0.2F,	/* len, fall, follow, damp */
	{ -0.2336F, 0.2201F, -0.0723F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.1F, 0.0F, 1.0F, 1.0F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_waist_rope6_hit, c0_waist_rope7_obj, c0_waist_rope7_vtx, c0_waist_rope7_ofs, c0_waist_rope7_same, NULL, NULL, NULL
} ;

static ROPE_DATA c0_hand2_rope0 = {
	11, BONE_HAND2, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.05F, 0.02F, 1.2F, 0.3F,	/* len, fall, follow, damp */
	{ -0.093F, -0.025F, 0.088F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.4F, 0.0F, 1.0F, 1.0F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_hand2_rope0_hit, c0_waist_rope6_obj, c0_waist_rope6_vtx, c0_waist_rope6_ofs, c0_waist_rope6_same, NULL, NULL, NULL
} ;

static ROPE_DATA c0_hand2_rope2 = {
	7, BONE_HAND2, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.05F, 0.017F, 1.6F, 0.2F,	/* len, fall, follow, damp */
	{ -0.093F, -0.025F, 0.088F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.1F, 0.0F, 1.0F, 1.0F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_hand2_rope0_hit, c0_waist_rope7_obj, c0_waist_rope7_vtx, c0_waist_rope7_ofs, c0_waist_rope7_same, NULL, NULL, NULL
} ;

static ROPE_DATA c0_hand2_rope1 = {
	11, BONE_HAND2, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.05F, 0.02F, 1.2F, 0.3F,	/* len, fall, follow, damp */
	{ -0.0461F, -0.0274F, -0.0813F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.4F, 0.0F, 1.0F, 1.0F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_hand2_rope0_hit, c0_waist_rope6_obj, c0_waist_rope6_vtx, c0_waist_rope6_ofs, c0_waist_rope6_same, NULL, NULL, NULL
} ;

static ROPE_DATA c0_hand2_rope3 = {
	7, BONE_HAND2, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.05F, 0.017F, 1.6F, 0.2F,	/* len, fall, follow, damp */
	{ -0.0461F, -0.0274F, -0.0813F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.1F, 0.0F, 1.0F, 1.0F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_hand2_rope0_hit, c0_waist_rope7_obj, c0_waist_rope7_vtx, c0_waist_rope7_ofs, c0_waist_rope7_same, NULL, NULL, NULL
} ;

static Uint16 c0_waist_rope8_obj[] = { 7 } ;

static ROPE_DATA c0_waist_rope8 = {
	1, BONE_WAIST, 0, ROPE_AS_BONE,	/* num, bone, model, kind */
	0.0F, 0.0F, 0.0F, 0.0F,	/* len, fall, follow, damp */
	{ 0.0F, 0.0F, 0.0F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.1F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	NULL, c0_waist_rope8_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

static Uint16 c0_hand2_rope4_obj[] = { OBJ_ENV | 39 } ;

static ROPE_DATA c0_hand2_rope4 = {
	1, BONE_HAND2, 0, ROPE_BIG_ENV,	/* num, bone, model, kind */
	0.0F, 0.0F, 0.0F, 0.0F,	/* len, fall, follow, damp */
	{ 0.0F, 0.0F, 0.0F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.1F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	NULL, c0_hand2_rope4_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

static Uint16 c0_hand2_rope5_obj[] = { OBJ_ENV | 6 } ;

static ROPE_DATA c0_hand2_rope5 = {
	1, BONE_HAND2, 0, ROPE_BIG_ENV,	/* num, bone, model, kind */
	0.0F, 0.0F, 0.0F, 0.0F,	/* len, fall, follow, damp */
	{ 0.0F, 0.0F, 0.0F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.1F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	NULL, c0_hand2_rope5_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

#include "part/kasumi_c0_waist_cloth0.h"

static SWAY_HIT c0_waist_cloth0_hit[] = {
	{ BONE_CHEST, SHAPE_POLE, { POLE_Y, 0.0F, 0.026F, 0.137F, -0.014F, 0.2F } },
	{ BONE_WAIST, SHAPE_OVAL, { 0.0F, 0.049F, -0.033F, 0.186F, 0.143F, 0.138F } },
	{ BONE_THIGH, SHAPE_POLE, { POLE_Z, 0.015F, -0.01F, 0.093F, -0.0F, 0.45F } },
	{ BONE_THIGH2, SHAPE_POLE, { POLE_Z, -0.015F, -0.01F, 0.093F, -0.0F, 0.45F } },
	{ 0, SHAPE_END }
} ;

static SWAY_HIT c0_waist_cloth1_hit[] = {
	{ BONE_CHEST, SHAPE_POLE, { POLE_Y, 0.0F, 0.0F, 0.129F, -0.035F, 0.193F } },
	{ BONE_WAIST, SHAPE_BALL, { 0.0F, 0.016F, 0.043F, 0.2F } },
	{ BONE_THIGH, SHAPE_POLE, { POLE_Z, 0.0F, 0.0F, 0.09F, 0.0F, 0.45F } },
	{ BONE_THIGH2, SHAPE_POLE, { POLE_Z, 0.0F, 0.0F, 0.09F, 0.0F, 0.45F } },
	{ 0, SHAPE_END }
} ;

static CLOTH_DATA c0_waist_cloth0 = {
	TRUE, BONE_WAIST, FALSE, 5, 3, 6, MID_HALF, CLOTH_HIT_END | CLOTH_TIGHT,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.065F, 0.02F, 1.2F, 0.3F,	/* len, fall, follow, damp */
	0.0F, 0.01F, 0.3F, 0.0F, 1.0F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.09F, 0.09F, 0.09F, 0.09F, 0.09F, 0.09F, 0.09F, 0.09F, 0.09F, 0.09F, 0.09F, 0.09F },	/* wide */
	ANG_ALL_BY_POS,
	COL_ALL_DEFAULT,
	c0_waist_cloth0_pos, c0_waist_cloth0_ofs, c0_waist_cloth0_hit,
	NULL, NULL, NULL, NULL
} ;

static CLOTH_DATA c0_waist_cloth1 = {
	TRUE, BONE_WAIST, FALSE, 5, 4, 6, MID_HALF, CLOTH_TIGHT,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.07F, 0.02F, 1.2F, 0.3F,	/* len, fall, follow, damp */
	0.0F, 0.01F, 0.3F, 0.0F, 1.0F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.085F, 0.085F, 0.085F, 0.085F, 0.085F, 0.085F, 0.085F, 0.085F, 0.085F, 0.085F, 0.085F, 0.085F },	/* wide */
	ANG_ALL_BY_POS,
	COL_ALL_DEFAULT,
	c0_waist_cloth1_pos, c0_waist_cloth1_ofs, c0_waist_cloth1_hit,
	c0_waist_cloth1_norm, c0_waist_cloth1_tri, NULL, NULL
} ;

static SWAY_SPHERE c0_sphere[] = {
	{ 5, 8, { 0.0F, 0.066F, -0.026F, 0.55F } },
	{ 5, 944, { -0.0F, 0.073F, 0.066F, 0.5F } },
	{ 5, 20872, { -0.0F, 0.073F, 0.066F, 0.5F } },
	{ 5, 3072, { 0.0F, 0.073F, -0.09F, 0.5F } },
	{ 5, 19536, { 0.0F, 0.073F, -0.09F, 0.5F } },
	{ OBJ_END }
} ;

static SWAY_LIST c0_sway[] = {
	{ PART_ROPE, &c0_head_rope0 },
	{ PART_ROPE, &c0_waist_rope0 },
	{ PART_ROPE, &c0_waist_rope1 },
	{ PART_ROPE, &c0_waist_rope2 },
	{ PART_ROPE, &c0_waist_rope3 },
	{ PART_ROPE, &c0_waist_rope4 },
	{ PART_ROPE, &c0_waist_rope5 },
	{ PART_ROPE, &c0_waist_rope6 },
	{ PART_ALT, &c0_hand2_rope0 },
	{ PART_ALT, &c0_hand2_rope1 },
	{ PART_ROPE, &c0_waist_rope7 },
	{ PART_ALT, &c0_hand2_rope2 },
	{ PART_ALT, &c0_hand2_rope3 },
	{ PART_ROPE, &c0_waist_rope8 },
	{ PART_ALT, &c0_hand2_rope4 },
	{ PART_ALT, &c0_hand2_rope5 },
	{ PART_CLOTH, &c0_waist_cloth0 },
	{ PART_CLOTH, &c0_waist_cloth1 },
	{ PART_SPHERE, c0_sphere },
	{ PART_END, NULL }
} ;

static Uint32 c0_part[] = {
	( Uint32 )c0_model,
	PART_MOVE, ( Uint32 )c0_sway,
	0
} ;

/* costume 1 */
static Uint8 c1_model[] = {
	PART_BONE, 0, 4, 5, 12, 13, 14, 16, 21, 22, 29, 30, 31, 34, 38, 39,
	PART_EXTRA, 1, 2, 3,
	PART_SHADOW, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58,
	PART_EYE, 11, 28,
	PART_NONE
} ;

static Uint16 c1_head_rope0_obj[] = { 24, 24, 24, 24, 24, 25 } ;

static SWAY_HIT c1_head_rope0_hit[] = {
	{ BONE_CHEST, SHAPE_ROUND, { -0.2F, 0.2F, -0.1F, 0.3F, -0.11F, 0.08F } },
	{ BONE_HEAD, SHAPE_POLE, { POLE_Y, 0.0F, 0.031F, 0.105F, -0.08F, 0.178F } },
	{ 0, SHAPE_END }
} ;

static ROPE_DATA c1_head_rope0 = {
	6, BONE_HEAD, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.045F, 0.01F, 1.0F, 0.3F,	/* len, fall, follow, damp */
	{ 0.0F, 0.074F, -0.0534F },	/* pos */
	{ -0.0F, 0.0F, -0.008F },	/* dir */
	0.6F, 0.0F, 0.5F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c1_head_rope0_hit, c1_head_rope0_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

#include "part/kasumi_c1_waist_rope6.h"

static Uint16 c1_waist_rope6_obj[] = { OBJ_SKIN, 7 } ;

static Uint16 c1_waist_rope7_obj[] = { OBJ_SKIN, 8 } ;

static SWAY_HIT c1_waist_rope6_hit[] = {
	{ BONE_CHEST, SHAPE_BOX, { -0.14F, 0.14F, -0.1F, 0.3F, -0.11F, 0.08F } },
	{ BONE_WAIST, SHAPE_BALL, { 0.0F, 0.05F, -0.01F, 0.15F } },
	{ BONE_THIGH2, SHAPE_POLE, { POLE_Z, 0.0F, 0.0F, 0.1F, -0.0F, 0.45F } },
	{ 0, SHAPE_END }
} ;

static SWAY_HIT c1_hand2_rope0_hit[] = {
	{ BONE_THIGH2, SHAPE_POLE, { POLE_Z, 0.0F, 0.0F, 0.1F, -0.0F, 0.45F } },
	{ BONE_THIGH, SHAPE_POLE, { POLE_Z, 0.0F, 0.0F, 0.1F, -0.0F, 0.45F } },
	{ BONE_FOREARM2, SHAPE_POLE, { POLE_Z, 0.0F, 0.0F, 0.055F, -0.27F } },
	{ BONE_ARM2, SHAPE_POLE, { POLE_Z, 0.0F, 0.013F, 0.075F, 0.039F, 0.228F } },
	{ 0, SHAPE_END }
} ;

static ROPE_DATA c1_waist_rope6 = {
	11, BONE_WAIST, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.05F, 0.02F, 1.2F, 0.5F,	/* len, fall, follow, damp */
	{ -0.2336F, 0.2201F, -0.0723F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.4F, 0.0F, 1.0F, 0.5F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c1_waist_rope6_hit, c1_waist_rope6_obj, c1_waist_rope6_vtx, c1_waist_rope6_ofs, c1_waist_rope6_same, NULL, NULL, NULL
} ;

static ROPE_DATA c1_waist_rope7 = {
	7, BONE_WAIST, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.05F, 0.017F, 1.7F, 0.4F,	/* len, fall, follow, damp */
	{ -0.2336F, 0.2201F, -0.0723F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.1F, 0.0F, 1.0F, 0.5F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c1_waist_rope6_hit, c1_waist_rope7_obj, c1_waist_rope7_vtx, c1_waist_rope7_ofs, c1_waist_rope7_same, NULL, NULL, NULL
} ;

static ROPE_DATA c1_hand2_rope0 = {
	11, BONE_HAND2, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.05F, 0.02F, 1.2F, 0.5F,	/* len, fall, follow, damp */
	{ -0.093F, -0.025F, 0.088F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.4F, 0.0F, 1.0F, 0.5F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c1_hand2_rope0_hit, c1_waist_rope6_obj, c1_waist_rope6_vtx, c1_waist_rope6_ofs, c1_waist_rope6_same, NULL, NULL, NULL
} ;

static ROPE_DATA c1_hand2_rope2 = {
	7, BONE_HAND2, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.05F, 0.017F, 1.7F, 0.4F,	/* len, fall, follow, damp */
	{ -0.093F, -0.025F, 0.088F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.1F, 0.0F, 1.0F, 0.5F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c1_hand2_rope0_hit, c1_waist_rope7_obj, c1_waist_rope7_vtx, c1_waist_rope7_ofs, c1_waist_rope7_same, NULL, NULL, NULL
} ;

static ROPE_DATA c1_hand2_rope1 = {
	11, BONE_HAND2, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.05F, 0.02F, 1.2F, 0.5F,	/* len, fall, follow, damp */
	{ -0.0461F, -0.0274F, -0.0813F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.4F, 0.0F, 1.0F, 0.5F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c1_hand2_rope0_hit, c1_waist_rope6_obj, c1_waist_rope6_vtx, c1_waist_rope6_ofs, c1_waist_rope6_same, NULL, NULL, NULL
} ;

static ROPE_DATA c1_hand2_rope3 = {
	7, BONE_HAND2, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.05F, 0.017F, 1.7F, 0.4F,	/* len, fall, follow, damp */
	{ -0.0461F, -0.0274F, -0.0813F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.1F, 0.0F, 1.0F, 0.5F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c1_hand2_rope0_hit, c1_waist_rope7_obj, c1_waist_rope7_vtx, c1_waist_rope7_ofs, c1_waist_rope7_same, NULL, NULL, NULL
} ;

static Uint16 c1_waist_rope8_obj[] = { 42 } ;

static ROPE_DATA c1_waist_rope8 = {
	1, BONE_WAIST, 0, ROPE_AS_BONE,	/* num, bone, model, kind */
	0.0F, 0.0F, 0.0F, 0.0F,	/* len, fall, follow, damp */
	{ 0.0F, 0.0F, 0.0F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.1F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	NULL, c1_waist_rope8_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

static Uint16 c1_hand2_rope4_obj[] = { OBJ_ENV | 40 } ;

static ROPE_DATA c1_hand2_rope4 = {
	1, BONE_HAND2, 0, ROPE_BIG_ENV,	/* num, bone, model, kind */
	0.0F, 0.0F, 0.0F, 0.0F,	/* len, fall, follow, damp */
	{ 0.0F, 0.0F, 0.0F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.1F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	NULL, c1_hand2_rope4_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

static Uint16 c1_hand2_rope5_obj[] = { OBJ_ENV | 6 } ;

static ROPE_DATA c1_hand2_rope5 = {
	1, BONE_HAND2, 0, ROPE_BIG_ENV,	/* num, bone, model, kind */
	0.0F, 0.0F, 0.0F, 0.0F,	/* len, fall, follow, damp */
	{ 0.0F, 0.0F, 0.0F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.1F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	NULL, c1_hand2_rope5_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

static Uint16 c1_waist_rope0_obj[] = { 20 } ;

static Uint16 c1_waist_rope1_obj[] = { 37 } ;

static ROPE_DATA c1_waist_rope0 = {
	1, BONE_WAIST, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.1F, 0.02F, 1.0F, 0.3F,	/* len, fall, follow, damp */
	{ 0.1392F, 0.1033F, 0.0F },	/* pos */
	{ -0.0003F, 0.0F, -0.0F },	/* dir */
	0.5F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	NULL, c1_waist_rope0_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

static ROPE_DATA c1_waist_rope1 = {
	1, BONE_WAIST, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.1F, 0.02F, 1.0F, 0.3F,	/* len, fall, follow, damp */
	{ -0.1392F, 0.1033F, 0.0F },	/* pos */
	{ 0.0003F, 0.0F, -0.0F },	/* dir */
	0.5F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	NULL, c1_waist_rope1_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

#include "part/kasumi_c1_waist_rope2.h"

static SWAY_HIT c1_waist_rope2_hit[] = {
	{ BONE_WAIST, SHAPE_BALL, { 0.0F, 0.05F, -0.01F, 0.15F } },
	{ BONE_THIGH, SHAPE_POLE, { POLE_Z, 0.0F, 0.0F, 0.1F, -0.0F, 0.45F } },
	{ 0, SHAPE_END }
} ;

static SWAY_HIT c1_waist_rope4_hit[] = {
	{ BONE_WAIST, SHAPE_BALL, { 0.0F, 0.05F, -0.01F, 0.15F } },
	{ BONE_THIGH2, SHAPE_POLE, { POLE_Z, 0.0F, 0.0F, 0.1F, -0.0F, 0.45F } },
	{ 0, SHAPE_END }
} ;

static Uint16 c1_waist_rope2_obj[] = { OBJ_SKIN, 15 } ;

static Uint16 c1_waist_rope4_obj[] = { OBJ_SKIN, 33 } ;

static ROPE_DATA c1_waist_rope2 = {
	4, BONE_WAIST, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.05675F, 0.015F, 1.2F, 0.2F,	/* len, fall, follow, damp */
	{ 0.1392F, 0.1033F, 0.0F },	/* pos */
	{ 0.0F, 0.0F, 0.005F },	/* dir */
	0.5F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c1_waist_rope2_hit, c1_waist_rope2_obj, c1_waist_rope2_vtx, c1_waist_rope2_ofs, c1_waist_rope2_same, NULL, NULL, NULL
} ;

static ROPE_DATA c1_waist_rope3 = {
	4, BONE_WAIST, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.05675F, 0.015F, 1.2F, 0.2F,	/* len, fall, follow, damp */
	{ 0.1392F, 0.1033F, 0.0F },	/* pos */
	{ 0.0F, 0.0F, -0.005F },	/* dir */
	0.5F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c1_waist_rope2_hit, c1_waist_rope2_obj, c1_waist_rope2_vtx, c1_waist_rope2_ofs, c1_waist_rope2_same, NULL, NULL, NULL
} ;

static ROPE_DATA c1_waist_rope4 = {
	4, BONE_WAIST, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.05675F, 0.015F, 1.2F, 0.2F,	/* len, fall, follow, damp */
	{ -0.1392F, 0.1033F, 0.0F },	/* pos */
	{ 0.0F, 0.0F, 0.005F },	/* dir */
	0.5F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c1_waist_rope4_hit, c1_waist_rope4_obj, c1_waist_rope4_vtx, c1_waist_rope4_ofs, c1_waist_rope4_same, NULL, NULL, NULL
} ;

static ROPE_DATA c1_waist_rope5 = {
	4, BONE_WAIST, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.05675F, 0.015F, 1.2F, 0.2F,	/* len, fall, follow, damp */
	{ -0.1392F, 0.1033F, 0.0F },	/* pos */
	{ 0.0F, 0.0F, -0.005F },	/* dir */
	0.5F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c1_waist_rope4_hit, c1_waist_rope4_obj, c1_waist_rope4_vtx, c1_waist_rope4_ofs, c1_waist_rope4_same, NULL, NULL, NULL
} ;

#include "part/kasumi_c1_waist_cloth0.h"

static SWAY_HIT c1_waist_cloth0_hit[] = {
	{ BONE_CHEST, SHAPE_POLE, { POLE_Y, 0.0F, 0.026F, 0.137F, -0.014F, 0.2F } },
	{ BONE_WAIST, SHAPE_POLE, { POLE_X, -0.021F, 0.023F, 0.105F, -0.058F, 0.058F } },
	{ BONE_THIGH, SHAPE_POLE, { POLE_Z, 0.015F, -0.01F, 0.09F, -0.0F, 0.45F } },
	{ BONE_THIGH2, SHAPE_POLE, { POLE_Z, -0.015F, -0.01F, 0.09F, -0.0F, 0.45F } },
	{ 0, SHAPE_END }
} ;

static SWAY_HIT c1_waist_cloth1_hit[] = {
	{ BONE_CHEST, SHAPE_POLE, { POLE_Y, 0.0F, 0.0F, 0.129F, -0.035F, 0.193F } },
	{ BONE_WAIST, SHAPE_BALL, { 0.0F, 0.016F, 0.043F, 0.2F } },
	{ BONE_THIGH, SHAPE_POLE, { POLE_Z, 0.0F, 0.0F, 0.09F, 0.0F, 0.45F } },
	{ BONE_THIGH2, SHAPE_POLE, { POLE_Z, 0.0F, 0.0F, 0.09F, 0.0F, 0.45F } },
	{ 0, SHAPE_END }
} ;

static CLOTH_DATA c1_waist_cloth0 = {
	TRUE, BONE_WAIST, FALSE, 5, 3, 6, MID_HALF, CLOTH_HIT_END,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.065F, 0.02F, 1.0F, 0.5F,	/* len, fall, follow, damp */
	0.0F, 0.01F, 0.3F, 0.0F, 1.0F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.09F, 0.09F, 0.09F, 0.09F, 0.09F, 0.09F, 0.09F, 0.09F, 0.09F, 0.09F, 0.09F, 0.09F },	/* wide */
	ANG_ALL_BY_POS,
	COL_ALL_DEFAULT,
	c1_waist_cloth0_pos, c1_waist_cloth0_ofs, c1_waist_cloth0_hit,
	NULL, NULL, NULL, NULL
} ;

static CLOTH_DATA c1_waist_cloth1 = {
	TRUE, BONE_WAIST, FALSE, 5, 4, 6, MID_HALF, 0,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.07F, 0.02F, 1.0F, 0.5F,	/* len, fall, follow, damp */
	0.0F, 0.01F, 0.3F, 0.0F, 1.0F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.085F, 0.085F, 0.085F, 0.085F, 0.085F, 0.085F, 0.085F, 0.085F, 0.085F, 0.085F, 0.085F, 0.085F },	/* wide */
	ANG_ALL_BY_POS,
	COL_ALL_DEFAULT,
	c1_waist_cloth1_pos, c1_waist_cloth1_ofs, c1_waist_cloth1_hit,
	c1_waist_cloth1_norm, c1_waist_cloth1_tri, NULL, NULL
} ;

static SWAY_SPHERE c1_sphere[] = {
	{ 5, 8, { 0.0F, 0.079F, -0.026F, 0.55F } },
	{ 5, 12112, { 0.0F, 0.062F, 0.066F, 0.5F } },
	{ 5, 20784, { 0.0F, 0.062F, 0.066F, 0.5F } },
	{ 5, 13880, { 0.0F, 0.08F, -0.133F, 0.525F } },
	{ 5, 19448, { 0.0F, 0.08F, -0.133F, 0.525F } },
	{ OBJ_END }
} ;

static SWAY_LIST c1_sway[] = {
	{ PART_ROPE, &c1_head_rope0 },
	{ PART_ROPE, &c1_waist_rope0 },
	{ PART_ROPE, &c1_waist_rope1 },
	{ PART_ROPE, &c1_waist_rope2 },
	{ PART_ROPE, &c1_waist_rope3 },
	{ PART_ROPE, &c1_waist_rope4 },
	{ PART_ROPE, &c1_waist_rope5 },
	{ PART_ROPE, &c1_waist_rope6 },
	{ PART_ALT, &c1_hand2_rope0 },
	{ PART_ALT, &c1_hand2_rope1 },
	{ PART_ROPE, &c1_waist_rope7 },
	{ PART_ALT, &c1_hand2_rope2 },
	{ PART_ALT, &c1_hand2_rope3 },
	{ PART_ROPE, &c1_waist_rope8 },
	{ PART_ALT, &c1_hand2_rope4 },
	{ PART_ALT, &c1_hand2_rope5 },
	{ PART_CLOTH, &c1_waist_cloth0 },
	{ PART_CLOTH, &c1_waist_cloth1 },
	{ PART_SPHERE, c1_sphere },
	{ PART_END, NULL }
} ;

static Uint32 c1_part[] = {
	( Uint32 )c1_model,
	PART_MOVE, ( Uint32 )c1_sway,
	0
} ;

/* costume 2 */
static Uint8 c2_model[] = {
	PART_BONE, 0, 4, 5, 12, 13, 14, 15, 18, 19, 27, 28, 29, 30, 34, 35,
	PART_EXTRA, 1, 2, 3,
	PART_SHADOW, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55,
	PART_EYE, 11, 26,
	PART_NONE
} ;

#include "part/kasumi_c2_head_rope0.h"

static Uint16 c2_head_rope0_obj[] = { OBJ_SKIN, 37 } ;

static SWAY_HIT c2_head_rope0_hit[] = {
	{ BONE_CHEST, SHAPE_ROUND, { -0.23F, 0.23F, -0.1F, 0.3F, -0.11F, 0.08F } },
	{ BONE_HEAD, SHAPE_POLE, { POLE_Y, 0.0F, 0.031F, 0.105F, -0.08F, 0.178F } },
	{ 0, SHAPE_END }
} ;

static ROPE_DATA c2_head_rope0 = {
	10, BONE_HEAD, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.06F, 0.025F, 1.5F, 0.5F,	/* len, fall, follow, damp */
	{ 0.0F, 0.2446F, -0.0869F },	/* pos */
	{ 0.0F, 0.006F, -0.015F },	/* dir */
	0.7F, 0.0F, 0.5F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c2_head_rope0_hit, c2_head_rope0_obj, c2_head_rope0_vtx, c2_head_rope0_ofs, c2_head_rope0_same, NULL, NULL, NULL
} ;

#include "part/kasumi_c2_waist_rope0.h"

static Uint16 c2_waist_rope0_obj[] = { OBJ_SKIN, 7 } ;

static Uint16 c2_waist_rope1_obj[] = { OBJ_SKIN, 8 } ;

static SWAY_HIT c2_waist_rope0_hit[] = {
	{ BONE_CHEST, SHAPE_BOX, { -0.14F, 0.14F, -0.1F, 0.3F, -0.11F, 0.08F } },
	{ BONE_WAIST, SHAPE_BALL, { 0.0F, 0.05F, -0.01F, 0.15F } },
	{ BONE_THIGH2, SHAPE_POLE, { POLE_Z, 0.0F, 0.0F, 0.1F, -0.0F, 0.45F } },
	{ 0, SHAPE_END }
} ;

static SWAY_HIT c2_hand2_rope0_hit[] = {
	{ BONE_THIGH2, SHAPE_POLE, { POLE_Z, 0.0F, 0.0F, 0.1F, -0.0F, 0.45F } },
	{ BONE_THIGH, SHAPE_POLE, { POLE_Z, 0.0F, 0.0F, 0.1F, -0.0F, 0.45F } },
	{ BONE_FOREARM2, SHAPE_POLE, { POLE_Z, 0.0F, 0.0F, 0.055F, -0.27F } },
	{ BONE_ARM2, SHAPE_POLE, { POLE_Z, 0.0F, 0.013F, 0.075F, 0.039F, 0.228F } },
	{ 0, SHAPE_END }
} ;

static ROPE_DATA c2_waist_rope0 = {
	11, BONE_WAIST, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.05F, 0.02F, 1.2F, 0.5F,	/* len, fall, follow, damp */
	{ -0.2336F, 0.2201F, -0.0723F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.4F, 0.0F, 1.0F, 0.5F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c2_waist_rope0_hit, c2_waist_rope0_obj, c2_waist_rope0_vtx, c2_waist_rope0_ofs, c2_waist_rope0_same, NULL, NULL, NULL
} ;

static ROPE_DATA c2_waist_rope1 = {
	7, BONE_WAIST, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.05F, 0.017F, 1.7F, 0.4F,	/* len, fall, follow, damp */
	{ -0.2336F, 0.2201F, -0.0723F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.1F, 0.0F, 1.0F, 0.5F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c2_waist_rope0_hit, c2_waist_rope1_obj, c2_waist_rope1_vtx, c2_waist_rope1_ofs, c2_waist_rope1_same, NULL, NULL, NULL
} ;

static ROPE_DATA c2_hand2_rope0 = {
	11, BONE_HAND2, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.05F, 0.02F, 1.2F, 0.5F,	/* len, fall, follow, damp */
	{ -0.093F, -0.025F, 0.088F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.4F, 0.0F, 1.0F, 0.5F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c2_hand2_rope0_hit, c2_waist_rope0_obj, c2_waist_rope0_vtx, c2_waist_rope0_ofs, c2_waist_rope0_same, NULL, NULL, NULL
} ;

static ROPE_DATA c2_hand2_rope2 = {
	7, BONE_HAND2, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.05F, 0.017F, 1.7F, 0.4F,	/* len, fall, follow, damp */
	{ -0.093F, -0.025F, 0.088F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.1F, 0.0F, 1.0F, 0.5F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c2_hand2_rope0_hit, c2_waist_rope1_obj, c2_waist_rope1_vtx, c2_waist_rope1_ofs, c2_waist_rope1_same, NULL, NULL, NULL
} ;

static ROPE_DATA c2_hand2_rope1 = {
	11, BONE_HAND2, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.05F, 0.02F, 1.2F, 0.5F,	/* len, fall, follow, damp */
	{ -0.0461F, -0.0274F, -0.0813F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.4F, 0.0F, 1.0F, 0.5F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c2_hand2_rope0_hit, c2_waist_rope0_obj, c2_waist_rope0_vtx, c2_waist_rope0_ofs, c2_waist_rope0_same, NULL, NULL, NULL
} ;

static ROPE_DATA c2_hand2_rope3 = {
	7, BONE_HAND2, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.05F, 0.017F, 1.7F, 0.4F,	/* len, fall, follow, damp */
	{ -0.0461F, -0.0274F, -0.0813F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.1F, 0.0F, 1.0F, 0.5F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c2_hand2_rope0_hit, c2_waist_rope1_obj, c2_waist_rope1_vtx, c2_waist_rope1_ofs, c2_waist_rope1_same, NULL, NULL, NULL
} ;

static Uint16 c2_waist_rope2_obj[] = { 39 } ;

static ROPE_DATA c2_waist_rope2 = {
	1, BONE_WAIST, 0, ROPE_AS_BONE,	/* num, bone, model, kind */
	0.0F, 0.0F, 0.0F, 0.0F,	/* len, fall, follow, damp */
	{ 0.0F, 0.0F, 0.0F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.1F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	NULL, c2_waist_rope2_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

static Uint16 c2_hand2_rope4_obj[] = { OBJ_ENV | 36 } ;

static ROPE_DATA c2_hand2_rope4 = {
	1, BONE_HAND2, 0, ROPE_BIG_ENV,	/* num, bone, model, kind */
	0.0F, 0.0F, 0.0F, 0.0F,	/* len, fall, follow, damp */
	{ 0.0F, 0.0F, 0.0F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.1F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	NULL, c2_hand2_rope4_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

static Uint16 c2_hand2_rope5_obj[] = { OBJ_ENV | 6 } ;

static ROPE_DATA c2_hand2_rope5 = {
	1, BONE_HAND2, 0, ROPE_BIG_ENV,	/* num, bone, model, kind */
	0.0F, 0.0F, 0.0F, 0.0F,	/* len, fall, follow, damp */
	{ 0.0F, 0.0F, 0.0F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.1F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	NULL, c2_hand2_rope5_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

#include "part/kasumi_c2_chest_rope0.h"

static Uint16 c2_chest_rope0_obj[] = { OBJ_SKIN, 20 } ;

static SWAY_HIT c2_chest_rope0_hit[] = {
	{ BONE_CHEST, SHAPE_POLE, { POLE_Y, 0.0F, 0.003F, 0.122F, -0.015F, 0.229F } },
	{ BONE_CHEST, SHAPE_POLE, { POLE_X, -0.016F, 0.195F, 0.096F, -0.175F, 0.175F } },
	{ BONE_HEAD, SHAPE_POLE, { POLE_Y, 0.0F, 0.031F, 0.1F, 0.022F, 0.173F } },
	{ 0, SHAPE_END }
} ;

static ROPE_DATA c2_chest_rope0 = {
	8, BONE_CHEST, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.046385F, 0.015F, 1.2F, 0.0F,	/* len, fall, follow, damp */
	{ -0.0457F, 0.2906F, -0.0857F },	/* pos */
	{ 0.005F, 0.0F, -0.01F },	/* dir */
	0.6F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c2_chest_rope0_hit, c2_chest_rope0_obj, c2_chest_rope0_vtx, c2_chest_rope0_ofs, c2_chest_rope0_same,
		c2_chest_rope0_norm, c2_chest_rope0_tri, NULL
} ;

#include "part/kasumi_c2_waist_rope3.h"

static Uint16 c2_waist_rope3_obj[] = { OBJ_SKIN, 22 } ;

static Uint16 c2_waist_rope4_obj[] = { OBJ_SKIN, 23 } ;

static SWAY_HIT c2_waist_rope3_hit[] = {
	{ BONE_CHEST, SHAPE_POLE, { POLE_Y, 0.0F, 0.0F, 0.134F, 0.062F, 0.23F } },
	{ BONE_WAIST, SHAPE_BALL, { 0.0F, 0.073F, -0.052F, 0.158F } },
	{ 0, SHAPE_END }
} ;

static SWAY_HIT c2_waist_rope4_hit[] = {
	{ BONE_CHEST, SHAPE_POLE, { POLE_Y, 0.0F, 0.0F, 0.134F, 0.062F, 0.23F } },
	{ BONE_WAIST, SHAPE_BALL, { 0.0F, 0.073F, -0.052F, 0.158F } },
	{ BONE_THIGH, SHAPE_POLE, { POLE_Z, 0.019F, 0.0F, 0.1F, -0.0F, 0.45F } },
	{ 0, SHAPE_END }
} ;

static ROPE_DATA c2_waist_rope3 = {
	4, BONE_WAIST, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.0415F, 0.018F, 1.0F, 0.3F,	/* len, fall, follow, damp */
	{ 0.0389F, 0.1771F, 0.07F },	/* pos */
	{ -0.01F, 0.0F, -0.007F },	/* dir */
	0.6F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c2_waist_rope3_hit, c2_waist_rope3_obj, c2_waist_rope3_vtx, c2_waist_rope3_ofs, c2_waist_rope3_same, NULL, NULL, NULL
} ;

static ROPE_DATA c2_waist_rope4 = {
	4, BONE_WAIST, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.0415F, 0.018F, 1.0F, 0.3F,	/* len, fall, follow, damp */
	{ 0.0389F, 0.1771F, 0.07F },	/* pos */
	{ 0.005F, 0.0F, -0.007F },	/* dir */
	0.6F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c2_waist_rope4_hit, c2_waist_rope4_obj, c2_waist_rope3_vtx, c2_waist_rope3_ofs, c2_waist_rope3_same, NULL, NULL, NULL
} ;

static SWAY_LIST c2_sway[] = {
	{ PART_ROPE, &c2_head_rope0 },
	{ PART_ROPE, &c2_waist_rope0 },
	{ PART_ALT, &c2_hand2_rope0 },
	{ PART_ALT, &c2_hand2_rope1 },
	{ PART_ROPE, &c2_waist_rope1 },
	{ PART_ALT, &c2_hand2_rope2 },
	{ PART_ALT, &c2_hand2_rope3 },
	{ PART_ROPE, &c2_waist_rope2 },
	{ PART_ALT, &c2_hand2_rope4 },
	{ PART_ALT, &c2_hand2_rope5 },
	{ PART_ROPE, &c2_chest_rope0 },
	{ PART_ROPE, &c2_waist_rope3 },
	{ PART_ROPE, &c2_waist_rope4 },
	{ PART_END, NULL }
} ;

static Uint32 c2_part[] = {
	( Uint32 )c2_model,
	PART_MOVE, ( Uint32 )c2_sway,
	0
} ;

/* costume 3 */
static Uint32 c3_part[] = {
	( Uint32 )c2_model,
	PART_MOVE, ( Uint32 )c2_sway,
	0
} ;

/* costume 4 */
static Uint8 c4_model[] = {
	PART_BONE, 0, 4, 5, 9, 10, 11, 12, 17, 18, 26, 27, 28, 29, 32, 33,
	PART_EXTRA, 1, 2, 3,
	PART_SHADOW, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50,
	PART_EYE, 8, 25,
	PART_NONE
} ;

static Uint16 c4_head_rope0_obj[] = { 21, 21, 21, 21, 21, 22 } ;

static SWAY_HIT c4_head_rope0_hit[] = {
	{ BONE_CHEST, SHAPE_ROUND, { -0.23F, 0.23F, -0.1F, 0.3F, -0.11F, 0.08F } },
	{ BONE_HEAD, SHAPE_POLE, { POLE_Y, 0.0F, 0.031F, 0.105F, -0.08F, 0.178F } },
	{ 0, SHAPE_END }
} ;

static ROPE_DATA c4_head_rope0 = {
	6, BONE_HEAD, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.045F, 0.01F, 1.0F, 0.3F,	/* len, fall, follow, damp */
	{ 0.0F, 0.074F, -0.0534F },	/* pos */
	{ -0.0F, 0.0F, -0.008F },	/* dir */
	0.6F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c4_head_rope0_hit, c4_head_rope0_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

#include "part/kasumi_c4_waist_cloth0.h"

static SWAY_HIT c4_waist_cloth0_hit[] = {
	{ BONE_CHEST, SHAPE_POLE, { POLE_Y, 0.0F, 0.0F, 0.116F, 0.0F, 0.243F } },
	{ BONE_WAIST, SHAPE_OVAL, { 0.0F, 0.024F, -0.009F, 0.152F, 0.158F, 0.124F } },
	{ BONE_THIGH, SHAPE_POLE, { POLE_Z, 0.025F, -0.01F, 0.09F, -0.0F, 0.45F } },
	{ BONE_THIGH2, SHAPE_POLE, { POLE_Z, -0.025F, -0.01F, 0.09F, -0.0F, 0.45F } },
	{ 0, SHAPE_END }
} ;

static CLOTH_DATA c4_waist_cloth0 = {
	FALSE, BONE_WAIST, TRUE, 34, 12, 5, MID_HALF, CLOTH_TIGHT,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.055F, 0.015F, 0.7F, 0.0F,	/* len, fall, follow, damp */
	0.013F, 0.013F, 0.6F, 0.1F, 1.0F, 0.03F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.07F, 0.085F, 0.095F, 0.11F, 0.12F },	/* wide */
	ANG_ALL_BY_POS,
	COL_ALL_DEFAULT,
	c4_waist_cloth0_pos, c4_waist_cloth0_ofs, c4_waist_cloth0_hit,
	NULL, NULL, NULL, NULL
} ;

#include "part/kasumi_c4_waist_old.h"

static SWAY_HIT c4_chest_cloth0_hit[] = {
	{ BONE_CHEST, SHAPE_OVAL, { 0.0F, 0.1F, 0.013F, 0.116F, 0.226F, 0.089F } },
	{ BONE_WAIST, SHAPE_OVAL, { 0.0F, 0.068F, -0.003F, 0.132F, 0.135F, 0.119F } },
	{ 0, SHAPE_END }
} ;

static CLOTH_DATA c4_chest_cloth0 = {
	FALSE, BONE_CHEST, FALSE, 0, 9, 2, MID_HALF, CLOTH_BY_VTX,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.06F, 0.012F, 0.7F, 0.1F,	/* len, fall, follow, damp */
	-0.001F, 0.025F, 0.6F, 0.0F, 1.0F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.08F, 0.08F, 0.12F, 0.13F },	/* wide */
	ANG_ALL_BY_POS,
	{ 0.067624F, 0.064268F, 0.059264F, 0.057919F, 0.057919F, 0.059264F, 0.064268F, 0.067624F, 0.069467F, COL_DEFAULT,
		COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT },	/* col_len */
	NULL, c4_chest_cloth0_ofs, c4_chest_cloth0_hit,
	NULL, NULL, NULL, c4_chest_cloth0_pofs
} ;

#include "part/kasumi_c4_chest_rope0.h"

static SWAY_HIT c4_chest_rope0_hit[] = {
	{ BONE_CHEST, SHAPE_POLE, { POLE_X, 0.016F, 0.131F, 0.119F, -0.05F, 0.05F } },
	{ BONE_CHEST, SHAPE_POLE, { POLE_Y, 0.0F, -0.021F, 0.128F, -0.05F, 0.163F } },
	{ 0, SHAPE_END }
} ;

static Uint16 c4_chest_rope0_obj[] = { OBJ_SKIN, 19 } ;

static ROPE_DATA c4_chest_rope0 = {
	5, BONE_CHEST, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.0312F, 0.01F, 0.8F, 0.3F,	/* len, fall, follow, damp */
	{ 0.0F, 0.0F, 0.0F },	/* pos */
	{ 0.005F, -0.005F, 0.003F },	/* dir */
	0.7F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	43056,	/* ofs */
	c4_chest_rope0_hit, c4_chest_rope0_obj, c4_chest_rope0_vtx, c4_chest_rope0_ofs, c4_chest_rope0_same, NULL, NULL, NULL
} ;

static ROPE_DATA c4_chest_rope1 = {
	5, BONE_CHEST, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.0312F, 0.01F, 0.8F, 0.3F,	/* len, fall, follow, damp */
	{ 0.0F, 0.0F, 0.0F },	/* pos */
	{ -0.005F, -0.005F, -0.003F },	/* dir */
	0.7F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	43056,	/* ofs */
	c4_chest_rope0_hit, c4_chest_rope0_obj, c4_chest_rope0_vtx, c4_chest_rope0_ofs, c4_chest_rope0_same, NULL, NULL, NULL
} ;

static SWAY_SPHERE c4_sphere[] = {
	{ 0, 8, { 0.0F, 0.114F, 0.006F, 0.25F } },
	{ 0, 12352, { 0.0F, 0.114F, 0.006F, 0.25F } },
	{ 34, 8, { 0.0F, 0.122F, 0.0F, 0.4F } },
	{ 34, 40, { 0.0F, 0.122F, 0.0F, 0.4F } },
	{ OBJ_END }
} ;

static SWAY_LIST c4_sway[] = {
	{ PART_ROPE, &c4_head_rope0 },
	{ PART_ROPE, &c4_chest_rope0 },
	{ PART_ROPE, &c4_chest_rope1 },
	{ PART_CLOTH, &c4_waist_cloth0 },
	{ PART_CLOTH, &c4_chest_cloth0 },
	{ PART_SPHERE, c4_sphere },
	{ PART_END, NULL }
} ;

static Uint32 c4_part[] = {
	( Uint32 )c4_model,
	PART_MOVE, ( Uint32 )c4_sway,
	0
} ;

/* costume 5 */
static Uint8 c5_model[] = {
	PART_BONE, 0, 1, 2, 7, 8, 9, 10, 15, 16, 23, 24, 25, 26, 29, 30,
	PART_EXTRA, 6, 6, 6,
	PART_EYE, 6, 22,
	PART_NONE
} ;

static SWAY_HIT c5_head_cloth0_hit[] = {
	{ BONE_HEAD, SHAPE_POLE, { POLE_Y, 0.0F, 0.02F, 0.089F, -0.037F, 0.191F } },
	{ BONE_CHEST, SHAPE_POLE, { POLE_Y, 0.0F, 0.016F, 0.119F, -0.083F, 0.188F } },
	{ BONE_CHEST, SHAPE_POLE, { POLE_X, -0.006F, 0.211F, 0.093F, -0.123F, 0.123F } },
	{ 0, SHAPE_END }
} ;

#include "part/kasumi_c5_head_cloth0.h"

static CLOTH_DATA c5_head_cloth0 = {
	TRUE, BONE_HEAD, FALSE, 13, 2, 6, MID_HALF, 0,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.05F, 0.015F, 1.4F, 0.3F,	/* len, fall, follow, damp */
	0.01F, 0.03F, 0.3F, 0.1F, 1.0F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F },	/* wide */
	ANG_ALL_BY_POS,
	COL_ALL_DEFAULT,
	c5_head_cloth0_pos, c5_head_cloth0_ofs, c5_head_cloth0_hit,
	NULL, NULL, NULL, NULL
} ;

static CLOTH_DATA c5_head_cloth1 = {
	TRUE, BONE_HEAD, FALSE, 13, 2, 6, MID_HALF, 0,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.05F, 0.015F, 1.4F, 0.3F,	/* len, fall, follow, damp */
	0.01F, 0.03F, 0.3F, 0.1F, 1.0F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F },	/* wide */
	ANG_ALL_BY_POS,
	COL_ALL_DEFAULT,
	c5_head_cloth1_pos, c5_head_cloth1_ofs, c5_head_cloth0_hit,
	NULL, NULL, NULL, NULL
} ;

static CLOTH_DATA c5_head_cloth2 = {
	TRUE, BONE_HEAD, TRUE, 13, 9, 6, MID_HALF, 0,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.08F, 0.015F, 1.4F, 0.3F,	/* len, fall, follow, damp */
	0.02F, 0.03F, 0.3F, 0.1F, 1.0F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F },	/* wide */
	ANG_ALL_BY_POS,
	{ 0.091811F, 0.098029F, 0.103038F, 0.106562F, 0.106603F, 0.106562F, 0.103038F, 0.098029F, 0.091811F, COL_DEFAULT,
		COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT },	/* col_len */
	c5_head_cloth2_pos, c5_head_cloth2_ofs, c5_head_cloth0_hit,
	NULL, NULL, NULL, NULL
} ;

static CLOTH_DATA c5_head_cloth3 = {
	TRUE, BONE_HEAD, TRUE, 14, 11, 6, MID_HALF, 0,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.07F, 0.015F, 1.4F, 0.3F,	/* len, fall, follow, damp */
	0.01F, 0.03F, 0.3F, 0.1F, 1.0F, 0.045F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F },	/* wide */
	ANG_ALL_BY_POS,
	COL_ALL_DEFAULT,
	c5_head_cloth3_pos, c5_head_cloth3_ofs, c5_head_cloth0_hit,
	NULL, NULL, NULL, NULL
} ;

static SWAY_SPHERE c5_sphere[] = {
	{ 13, 8, { 0.0F, 0.183F, -0.035F, 0.73F } },
	{ 13, 2016, { 0.0F, 0.183F, -0.035F, 0.73F } },
	{ 14, 8, { 0.0F, 0.135F, 0.0F, 0.5F } },
	{ 14, 40, { 0.0F, 0.135F, 0.0F, 0.5F } },
	{ 14, 2688, { 0.0F, 0.135F, 0.0F, 0.5F } },
	{ 14, 3680, { 0.0F, 0.135F, 0.0F, 0.5F } },
	{ OBJ_END }
} ;

static SWAY_LIST c5_sway[] = {
	{ PART_CLOTH, &c5_head_cloth0 },
	{ PART_CLOTH, &c5_head_cloth1 },
	{ PART_CLOTH, &c5_head_cloth2 },
	{ PART_CLOTH, &c5_head_cloth3 },
	{ PART_SPHERE, c5_sphere },
	{ PART_END, NULL }
} ;

static Uint32 c5_part[] = {
	( Uint32 )c5_model,
	PART_MOVE, ( Uint32 )c5_sway,
	0
} ;

/* by costume */
Uint32 *part_kasumi[] = {
	c0_part,
	c1_part,
	c2_part,
	c3_part,
	c4_part,
	c5_part,
	NULL
} ;
