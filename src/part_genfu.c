/* What Gen Fu is made of, by costume: the models for its bones, and the parts that swing about:
   a rope on the head and two cloths from the waist, in the first two ropes from the waist too, and in the second
   the hat that he takes off.
   The meshes in part/ are tools/partgen.py's. */
#include "types.h"
#include "pldraw.h"
#include "plsway.h"

/* costume 1 */
static Uint8 c1_model[] = {
	PART_BONE, 1, 2, 4, 14, 15, 16, 17, 19, 20, 26, 27, 28, 29, 31, 32,
	PART_SHADOW, 36, 37, 38, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51,
	PART_EYE, 13, 25,
	PART_NONE
} ;

static SWAY_HIT c1_head_rope0_hit[] = {
	{ BONE_CHEST, SHAPE_ROUND, { -0.35F, 0.35F, -0.042F, 0.315F, -0.182F, 0.133F } },
	{ BONE_HEAD, SHAPE_POLE, { POLE_Y, 0.0F, 0.03F, 0.1F, -0.08F, 0.162F } },
	{ 0, SHAPE_END }
} ;

static Uint16 c1_head_rope0_obj[] = { 21, 21, 21, 21, 21, 21, 21, 21, 22 } ;

static ROPE_DATA c1_head_rope0 = {
	9, BONE_HEAD, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.03F, 0.015F, 1.5F, 0.3F,	/* len, fall, follow, damp */
	{ 0.0F, 0.093F, -0.0709F },	/* pos */
	{ -0.0F, 0.0004F, -0.0015F },	/* dir */
	0.6F, 0.0F, 0.5F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c1_head_rope0_hit, c1_head_rope0_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

static HANG_DATA c1_head_hang0 = {
	HANG_OWN, BONE_HEAD, TRUE, 50,	/* kind, bone, base, hold */
	0.2F, 0.3F, 0.005F, 0.4F, 0.24F, 0.12F,	/* hit_len, hit_rate, fall, bounce, r, deep */
	{ 0.0F, 0.144F, 0.026F },	/* pos */
	0, 0, 0,	/* ang */
	9	/* obj */
} ;

static HANG_DATA c1_head_hang1 = {
	HANG_NONE, BONE_HEAD, TRUE, 50,	/* kind, bone, base, hold */
	0.2F, 0.3F, 0.005F, 0.3F, 0.24F, 0.12F,	/* hit_len, hit_rate, fall, bounce, r, deep */
	{ 0.0F, 0.144F, 0.026F },	/* pos */
	0, 0, 0,	/* ang */
	9	/* obj */
} ;

static HANG_DATA c1_head_hang2 = {
	HANG_NEXT, BONE_HEAD, FALSE, 50,	/* kind, bone, base, hold */
	0.0F, 0.0F, 0.0F, 0.0F, 0.24F, 0.12F,	/* hit_len, hit_rate, fall, bounce, r, deep */
	{ 0.0F, 0.0F, 0.0F },	/* pos */
	0, 0, 0,	/* ang */
	0	/* obj */
} ;

static HANG_DATA c1_head_hang3 = {
	HANG_NONE, BONE_HEAD, FALSE, 50,	/* kind, bone, base, hold */
	0.0F, 0.0F, 0.0F, 0.0F, 0.24F, 0.12F,	/* hit_len, hit_rate, fall, bounce, r, deep */
	{ 0.0F, 0.0F, 0.0F },	/* pos */
	0, 0, 0,	/* ang */
	0	/* obj */
} ;

static Uint16 c1_hang_rope0_obj[] = { 3, 6 } ;

static Uint16 c1_hang_rope1_obj[] = { 3, 5 } ;

static Uint16 c1_hang_rope2_obj[] = { 3, 7 } ;

static Uint16 c1_hang_rope3_obj[] = { 3, 8 } ;

static ROPE_DATA c1_hang_rope0 = {
	2, BONE_HANG, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.036F, 0.01F, 0.7F, 0.6F,	/* len, fall, follow, damp */
	{ 0.0F, 0.0F, 0.24F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	1.0F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	NULL, c1_hang_rope0_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

static ROPE_DATA c1_hang_rope1 = {
	2, BONE_HANG, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.036F, 0.01F, 0.7F, 0.6F,	/* len, fall, follow, damp */
	{ 0.0F, 0.0F, -0.24F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	1.0F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	NULL, c1_hang_rope1_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

static ROPE_DATA c1_hang_rope2 = {
	2, BONE_HANG, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.036F, 0.01F, 0.7F, 0.6F,	/* len, fall, follow, damp */
	{ -0.24F, 0.0F, 0.0F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	1.0F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	NULL, c1_hang_rope2_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

static ROPE_DATA c1_hang_rope3 = {
	2, BONE_HANG, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.036F, 0.01F, 0.7F, 0.6F,	/* len, fall, follow, damp */
	{ 0.24F, 0.0F, 0.0F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	1.0F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	NULL, c1_hang_rope3_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

#include "part/genfu_c1_waist_cloth0.h"

static SWAY_HIT c1_waist_cloth0_hit[] = {
	{ BONE_CHEST, SHAPE_POLE, { POLE_Y, 0.0F, 0.0F, 0.18F, -0.108F, 0.123F } },
	{ BONE_WAIST, SHAPE_POLE, { POLE_Y, 0.0F, -0.075F, 0.171F, -0.1F, 0.1F } },
	{ BONE_THIGH, SHAPE_POLE, { POLE_Z, 0.005F, -0.02F, 0.13F, -0.0F, 0.45F } },
	{ BONE_THIGH2, SHAPE_POLE, { POLE_Z, -0.005F, -0.02F, 0.13F, -0.0F, 0.45F } },
	{ 0, SHAPE_END }
} ;

static CLOTH_DATA c1_waist_cloth0 = {
	TRUE, BONE_WAIST, TRUE, 34, 5, 4, MID_HALF, 0,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.15F, 0.025F, 1.0F, 0.4F,	/* len, fall, follow, damp */
	0.0F, 0.02F, 0.5F, 0.0F, 1.0F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F },	/* wide */
	ANG_ALL_BY_POS,
	COL_ALL_DEFAULT,
	c1_waist_cloth0_pos, c1_waist_cloth0_ofs, c1_waist_cloth0_hit,
	NULL, NULL, NULL, NULL
} ;

#include "part/genfu_c1_waist_cloth1.h"

static SWAY_HIT c1_waist_cloth1_hit[] = {
	{ BONE_CHEST, SHAPE_POLE, { POLE_Y, 0.0F, 0.0F, 0.18F, -0.05F, 0.16F } },
	{ BONE_WAIST, SHAPE_BALL, { 0.0F, -0.03F, -0.01F, 0.2F } },
	{ BONE_THIGH, SHAPE_POLE, { POLE_Z, -0.007F, 0.0F, 0.145F, -0.0F, 0.45F } },
	{ BONE_THIGH2, SHAPE_POLE, { POLE_Z, 0.007F, 0.0F, 0.145F, -0.0F, 0.45F } },
	{ 0, SHAPE_END }
} ;

static CLOTH_DATA c1_waist_cloth1 = {
	TRUE, BONE_WAIST, TRUE, 10, 9, 3, MID_HALF, 0,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.09F, 0.025F, 1.0F, 0.4F,	/* len, fall, follow, damp */
	0.012F, 0.03F, 0.5F, 0.0F, 1.0F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.1F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F },	/* wide */
	ANG_ALL_BY_POS,
	COL_ALL_DEFAULT,
	c1_waist_cloth1_pos, c1_waist_cloth1_ofs, c1_waist_cloth1_hit,
	NULL, NULL, NULL, NULL
} ;

static SWAY_SPHERE c1_sphere[] = {
	{ 10, 8, { 0.0F, 0.14F, -0.062F, 0.45F } },
	{ 10, 40, { 0.0F, 0.14F, -0.062F, 0.45F } },
	{ 10, 1728, { 0.0F, 0.14F, -0.062F, 0.45F } },
	{ 34, 8, { 0.0F, 0.11F, 0.114F, 0.65F } },
	{ 34, 40, { 0.0F, 0.11F, 0.114F, 0.65F } },
	{ 34, 1072, { 0.0F, 0.11F, 0.114F, 0.65F } },
	{ OBJ_END }
} ;

static SWAY_LIST c1_sway[] = {
	{ PART_ROPE, &c1_head_rope0 },
	{ PART_HANG, &c1_head_hang0 },
	{ PART_ALT, &c1_head_hang1 },
	{ PART_HANG, &c1_head_hang2 },
	{ PART_ALT, &c1_head_hang3 },
	{ PART_ROPE, &c1_hang_rope0 },
	{ PART_ROPE, &c1_hang_rope1 },
	{ PART_ROPE, &c1_hang_rope2 },
	{ PART_ROPE, &c1_hang_rope3 },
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

/* costume 0 */
static Uint8 c0_model[] = {
	PART_BONE, 0, 1, 2, 7, 8, 9, 10, 13, 14, 24, 25, 26, 27, 30, 31,
	PART_SHADOW, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49,
	PART_EYE, 6, 23,
	PART_NONE
} ;

static SWAY_HIT c0_head_rope0_hit[] = {
	{ BONE_CHEST, SHAPE_ROUND, { -0.23F, 0.23F, -0.1F, 0.3F, -0.141F, 0.08F } },
	{ BONE_HEAD, SHAPE_POLE, { POLE_Y, 0.0F, 0.034F, 0.106F, -0.017F, 0.159F } },
	{ 0, SHAPE_END }
} ;

static Uint16 c0_head_rope0_obj[] = { 18, 18, 18, 18, 18, 18, 18, 18, 19 } ;

static ROPE_DATA c0_head_rope0 = {
	9, BONE_HEAD, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.03F, 0.015F, 1.5F, 0.3F,	/* len, fall, follow, damp */
	{ 0.0F, 0.093F, -0.0709F },	/* pos */
	{ -0.0F, 0.0004F, -0.0015F },	/* dir */
	0.6F, 0.0F, 0.5F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_head_rope0_hit, c0_head_rope0_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

#include "part/genfu_c0_waist_rope0.h"

static Uint16 c0_waist_rope0_obj[] = { OBJ_SKIN, 16 } ;

static Uint16 c0_waist_rope1_obj[] = { OBJ_SKIN, 17 } ;

static SWAY_HIT c0_waist_rope0_hit[] = {
	{ BONE_CHEST, SHAPE_BOX, { -0.185F, 0.185F, -0.1F, 0.32F, -0.13F, 0.08F } },
	{ BONE_WAIST, SHAPE_BALL, { 0.005F, 0.013F, -0.07F, 0.238F } },
	{ BONE_THIGH, SHAPE_POLE, { POLE_Z, -0.007F, -0.019F, 0.14F, -0.0F, 0.45F } },
	{ 0, SHAPE_END }
} ;

static ROPE_DATA c0_waist_rope0 = {
	6, BONE_WAIST, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.09F, 0.015F, 1.5F, 0.3F,	/* len, fall, follow, damp */
	{ 0.15F, 0.15F, 0.08F },	/* pos */
	{ 0.0F, 0.0F, 0.005F },	/* dir */
	0.6F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_waist_rope0_hit, c0_waist_rope0_obj, c0_waist_rope0_vtx, c0_waist_rope0_ofs, c0_waist_rope0_same, NULL, NULL, NULL
} ;

static ROPE_DATA c0_waist_rope1 = {
	6, BONE_WAIST, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.09F, 0.015F, 1.5F, 0.3F,	/* len, fall, follow, damp */
	{ 0.17F, 0.15F, 0.06F },	/* pos */
	{ 0.0F, 0.0F, -0.005F },	/* dir */
	0.6F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_waist_rope0_hit, c0_waist_rope1_obj, c0_waist_rope1_vtx, c0_waist_rope1_ofs, c0_waist_rope1_same, NULL, NULL, NULL
} ;

#include "part/genfu_c0_waist_cloth0.h"

static SWAY_HIT c0_waist_cloth0_hit[] = {
	{ BONE_CHEST, SHAPE_POLE, { POLE_Y, 0.0F, 0.0F, 0.18F, 0.012F, 0.207F } },
	{ BONE_WAIST, SHAPE_OVAL, { 0.0F, 0.115F, 0.003F, 0.194F, 0.295F, 0.158F } },
	{ BONE_THIGH, SHAPE_POLE, { POLE_Z, 0.011F, -0.029F, 0.13F, -0.0F, 0.45F } },
	{ BONE_THIGH2, SHAPE_POLE, { POLE_Z, -0.011F, -0.029F, 0.13F, -0.0F, 0.45F } },
	{ 0, SHAPE_END }
} ;

static CLOTH_DATA c0_waist_cloth0 = {
	TRUE, BONE_WAIST, TRUE, 33, 7, 3, MID_HALF, CLOTH_HIT_END | CLOTH_TIGHT,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.1F, 0.02F, 1.0F, 0.0F,	/* len, fall, follow, damp */
	0.0F, 0.02F, 0.7F, 0.0F, 1.0F, 0.1F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F, 0.05F },	/* wide */
	ANG_ALL_BY_POS,
	{ 0.106056F, 0.103656F, 0.103096F, 0.102973F, 0.103096F, 0.103656F, 0.106056F, COL_DEFAULT, COL_DEFAULT,
		COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT },	/* col_len */
	c0_waist_cloth0_pos, c0_waist_cloth0_ofs, c0_waist_cloth0_hit,
	NULL, NULL, NULL, NULL
} ;

#include "part/genfu_c0_waist_cloth1.h"

static SWAY_HIT c0_waist_cloth1_hit[] = {
	{ BONE_CHEST, SHAPE_POLE, { POLE_Y, 0.0F, 0.014F, 0.184F, -0.005F, 0.227F } },
	{ BONE_WAIST, SHAPE_BALL, { 0.0F, 0.016F, -0.0F, 0.21F } },
	{ BONE_THIGH, SHAPE_POLE, { POLE_Z, -0.025F, -0.025F, 0.135F, 0.05F, 0.45F } },
	{ BONE_THIGH2, SHAPE_POLE, { POLE_Z, 0.025F, -0.025F, 0.135F, 0.05F, 0.45F } },
	{ 0, SHAPE_END }
} ;

static CLOTH_DATA c0_waist_cloth1 = {
	TRUE, BONE_WAIST, TRUE, 32, 7, 4, MID_HALF, 0,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.1F, 0.02F, 1.0F, 0.0F,	/* len, fall, follow, damp */
	0.012F, 0.02F, 0.8F, 0.0F, 1.0F, 0.1F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.1F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F },	/* wide */
	ANG_ALL_BY_POS,
	{ 0.146149F, 0.145919F, 0.145738F, 0.14428F, 0.145738F, 0.145919F, 0.146149F, COL_DEFAULT, COL_DEFAULT,
		COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT },	/* col_len */
	c0_waist_cloth1_pos, c0_waist_cloth1_ofs, c0_waist_cloth1_hit,
	NULL, NULL, NULL, NULL
} ;

static SWAY_SPHERE c0_sphere[] = {
	{ 32, 8, { 0.0F, 0.14F, -0.088F, 0.75F } },
	{ 32, 40, { 0.0F, 0.14F, -0.088F, 0.75F } },
	{ 32, 1584, { 0.0F, 0.14F, -0.088F, 0.75F } },
	{ 33, 8, { 0.0F, 0.137F, 0.072F, 0.4F } },
	{ 33, 40, { 0.0F, 0.137F, 0.072F, 0.4F } },
	{ 33, 1224, { 0.0F, 0.137F, 0.072F, 0.4F } },
	{ OBJ_END }
} ;

static SWAY_LIST c0_sway[] = {
	{ PART_ROPE, &c0_head_rope0 },
	{ PART_ROPE, &c0_waist_rope0 },
	{ PART_ROPE, &c0_waist_rope1 },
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

/* by costume */
Uint32 *part_genfu[] = {
	c0_part,
	c1_part,
	NULL
} ;
