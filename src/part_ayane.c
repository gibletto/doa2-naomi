/* What Ayane is made of, by costume: the models for its bones, and the parts that swing about:
   two ropes on the chest and a skirt from the waist in each, and in the second a cloth on each forearm.
   The meshes in part/ are tools/partgen.py's. */
#include "types.h"
#include "pldraw.h"
#include "plsway.h"

/* costume 0 */
static Uint8 c0_model[] = {
	PART_BONE, 0, 1, 2, 6, 7, 8, 9, 13, 14, 19, 20, 21, 22, 26, 27,
	PART_EXTRA, 29, 30, 31,
	PART_SHADOW, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47,
	PART_EYE, 5, 18,
	PART_NONE
} ;

static SWAY_HIT c0_chest_rope0_hit[] = {
	{ BONE_CHEST, SHAPE_ROUND, { -0.23F, 0.23F, -0.1F, 0.3F, -0.11F, 0.08F } },
	{ BONE_HEAD, SHAPE_POLE, { POLE_Y, 0.0F, 0.0F, 0.1F, -0.08F, 0.27F } },
	{ BONE_WAIST, SHAPE_BALL, { 0.0F, 0.05F, -0.01F, 0.15F } },
	{ BONE_THIGH, SHAPE_POLE, { POLE_Z, 0.0F, 0.0F, 0.13F, -0.0F, 0.45F } },
	{ BONE_THIGH2, SHAPE_POLE, { POLE_Z, 0.0F, 0.0F, 0.13F, -0.0F, 0.45F } },
	{ 0, SHAPE_END }
} ;

#include "part/ayane_c0_chest_rope0.h"

static Uint16 c0_chest_rope0_obj[] = { OBJ_SKIN, 12 } ;

static ROPE_DATA c0_chest_rope0 = {
	6, BONE_CHEST, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.1F, 0.022F, 1.2F, 0.3F,	/* len, fall, follow, damp */
	{ 0.04F, 0.035F, -0.093F },	/* pos */
	{ 0.005F, 0.0F, -0.005F },	/* dir */
	0.7F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_chest_rope0_hit, c0_chest_rope0_obj, c0_chest_rope0_vtx, c0_chest_rope0_ofs, c0_chest_rope0_same, NULL, NULL, NULL
} ;

static Uint16 c0_chest_rope1_obj[] = { OBJ_SKIN, 25 } ;

static ROPE_DATA c0_chest_rope1 = {
	6, BONE_CHEST, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.1F, 0.022F, 1.2F, 0.3F,	/* len, fall, follow, damp */
	{ -0.04F, 0.035F, -0.093F },	/* pos */
	{ -0.005F, 0.0F, -0.005F },	/* dir */
	0.7F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_chest_rope0_hit, c0_chest_rope1_obj, c0_chest_rope1_vtx, c0_chest_rope1_ofs, c0_chest_rope1_same, NULL, NULL, NULL
} ;

#include "part/ayane_c0_waist_cloth0.h"

static SWAY_HIT c0_waist_cloth0_hit[] = {
	{ BONE_CHEST, SHAPE_POLE, { POLE_Y, 0.0F, 0.0F, 0.116F, 0.0F, 0.243F } },
	{ BONE_WAIST, SHAPE_OVAL, { 0.0F, 0.034F, -0.009F, 0.157F, 0.15F, 0.111F } },
	{ BONE_THIGH, SHAPE_POLE, { POLE_Z, 0.035F, -0.012F, 0.085F, -0.0F, 0.45F } },
	{ BONE_THIGH2, SHAPE_POLE, { POLE_Z, -0.035F, -0.012F, 0.085F, -0.0F, 0.45F } },
	{ 0, SHAPE_END }
} ;

static CLOTH_DATA c0_waist_cloth0 = {
	TRUE, BONE_WAIST, FALSE, 2, 15, 4, MID_HALF, CLOTH_LOOP,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.06F, 0.012F, 0.7F, 0.3F,	/* len, fall, follow, damp */
	0.005F, 0.05F, 0.6F, 0.0F, 1.0F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.05F, 0.055F, 0.08F, 0.09F },	/* wide */
	ANG_ALL_BY_POS,
	COL_ALL_DEFAULT,
	c0_waist_cloth0_pos, c0_waist_cloth0_ofs, c0_waist_cloth0_hit,
	NULL, NULL, NULL, NULL
} ;

static SWAY_SPHERE c0_sphere[] = {
	{ 2, 8, { 0.0F, 0.151F, 0.0F, 0.4F } },
	{ 2, 11984, { 0.0F, 0.151F, 0.0F, 0.4F } },
	{ 2, 16120, { 0.0F, 0.151F, 0.0F, 0.4F } },
	{ OBJ_END }
} ;

static SWAY_LIST c0_sway[] = {
	{ PART_ROPE, &c0_chest_rope0 },
	{ PART_ROPE, &c0_chest_rope1 },
	{ PART_CLOTH, &c0_waist_cloth0 },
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
	PART_BONE, 0, 1, 2, 6, 7, 8, 9, 13, 14, 20, 21, 22, 23, 27, 28,
	PART_EXTRA, 29, 30, 31,
	PART_SHADOW, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47,
	PART_EYE, 5, 19,
	PART_NONE
} ;

#include "part/ayane_c1_forearm_cloth0.h"

/* the thighs, for the forearms' cloths to be kept out of; nothing points to these two: Tecmo's slip, it seems */
static SWAY_HIT c1_forearm_hit[] = {
	{ BONE_THIGH, SHAPE_POLE, { POLE_Z, 0.035F, -0.012F, 0.085F, -0.035F, 0.45F } },
	{ 0, SHAPE_END }
} ;

static SWAY_HIT c1_forearm2_hit[] = {
	{ BONE_THIGH2, SHAPE_POLE, { POLE_Z, -0.035F, -0.012F, 0.085F, -0.035F, 0.45F } },
	{ 0, SHAPE_END }
} ;

static CLOTH_DATA c1_forearm_cloth0 = {
	FALSE, BONE_FOREARM, FALSE, 7, 12, 4, MID_HALF, CLOTH_TWO_BONE,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.095F, 0.025F, 1.8F, 0.3F,	/* len, fall, follow, damp */
	0.0F, 0.0F, 0.6F, 0.0F, 1.0F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.085F, 0.085F, 0.085F, 0.085F, 0.085F, 0.085F, 0.085F, 0.085F, 0.085F, 0.085F, 0.085F, 0.085F },	/* wide */
	ANG_ALL_BY_POS,
	COL_ALL_DEFAULT,
	c1_forearm_cloth0_pos, c1_forearm_cloth0_ofs, NULL,
	NULL, NULL, NULL, c1_forearm_cloth0_pofs
} ;

static CLOTH_DATA c1_forearm2_cloth0 = {
	FALSE, BONE_FOREARM2, FALSE, 21, 12, 4, MID_HALF, CLOTH_TWO_BONE,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.095F, 0.025F, 1.8F, 0.3F,	/* len, fall, follow, damp */
	0.0F, 0.0F, 0.6F, 0.0F, 1.0F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.085F, 0.085F, 0.085F, 0.085F, 0.085F, 0.085F, 0.085F, 0.085F, 0.085F, 0.085F, 0.085F, 0.085F },	/* wide */
	ANG_ALL_BY_POS,
	COL_ALL_DEFAULT,
	c1_forearm2_cloth0_pos, c1_forearm2_cloth0_ofs, NULL,
	NULL, NULL, NULL, c1_forearm2_cloth0_pofs
} ;

#include "part/ayane_c1_waist_cloth0.h"

static SWAY_HIT c1_waist_cloth0_hit[] = {
	{ BONE_CHEST, SHAPE_POLE, { POLE_Y, 0.0F, 0.0F, 0.116F, 0.0F, 0.243F } },
	{ BONE_WAIST, SHAPE_OVAL, { 0.0F, 0.034F, -0.009F, 0.157F, 0.15F, 0.111F } },
	{ BONE_THIGH, SHAPE_POLE, { POLE_Z, 0.035F, -0.012F, 0.085F, -0.0F, 0.45F } },
	{ BONE_THIGH2, SHAPE_POLE, { POLE_Z, -0.035F, -0.012F, 0.085F, -0.0F, 0.45F } },
	{ 0, SHAPE_END }
} ;

static CLOTH_DATA c1_waist_cloth0 = {
	TRUE, BONE_WAIST, FALSE, 2, 15, 4, MID_HALF, CLOTH_LOOP,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.052F, 0.012F, 0.7F, 0.3F,	/* len, fall, follow, damp */
	0.005F, 0.05F, 0.6F, 0.0F, 1.0F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.05F, 0.06F, 0.075F, 0.09F },	/* wide */
	ANG_ALL_BY_POS,
	COL_ALL_DEFAULT,
	c1_waist_cloth0_pos, c1_waist_cloth0_ofs, c1_waist_cloth0_hit,
	NULL, NULL, NULL, NULL
} ;

#include "part/ayane_c1_chest_rope0.h"

static Uint16 c1_chest_rope0_obj[] = { OBJ_SKIN, 12 } ;

static Uint16 c1_chest_rope1_obj[] = { OBJ_SKIN, 26 } ;

static SWAY_HIT c1_chest_rope0_hit[] = {
	{ BONE_CHEST, SHAPE_ROUND, { -0.23F, 0.23F, -0.1F, 0.3F, -0.11F, 0.08F } },
	{ BONE_HEAD, SHAPE_POLE, { POLE_Y, 0.0F, 0.0F, 0.1F, -0.08F, 0.27F } },
	{ BONE_WAIST, SHAPE_BALL, { 0.0F, 0.05F, -0.01F, 0.15F } },
	{ BONE_THIGH, SHAPE_POLE, { POLE_Z, 0.0F, 0.0F, 0.13F, -0.0F, 0.45F } },
	{ BONE_THIGH2, SHAPE_POLE, { POLE_Z, 0.0F, 0.0F, 0.13F, -0.0F, 0.45F } },
	{ 0, SHAPE_END }
} ;

static ROPE_DATA c1_chest_rope0 = {
	6, BONE_CHEST, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.1F, 0.022F, 1.2F, 0.3F,	/* len, fall, follow, damp */
	{ 0.04F, 0.035F, -0.093F },	/* pos */
	{ 0.005F, 0.0F, -0.005F },	/* dir */
	0.7F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c1_chest_rope0_hit, c1_chest_rope0_obj, c1_chest_rope0_vtx, c1_chest_rope0_ofs, c1_chest_rope0_same, NULL, NULL, NULL
} ;

static ROPE_DATA c1_chest_rope1 = {
	6, BONE_CHEST, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.1F, 0.022F, 1.2F, 0.3F,	/* len, fall, follow, damp */
	{ -0.04F, 0.035F, -0.093F },	/* pos */
	{ -0.005F, 0.0F, -0.005F },	/* dir */
	0.7F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c1_chest_rope0_hit, c1_chest_rope1_obj, c1_chest_rope1_vtx, c1_chest_rope1_ofs, c1_chest_rope1_same, NULL, NULL, NULL
} ;

static SWAY_SPHERE c1_sphere[] = {
	{ 2, 8, { 0.0F, 0.176F, 0.005F, 0.4F } },
	{ 2, 12920, { 0.0F, 0.176F, 0.005F, 0.4F } },
	{ 2, 17528, { 0.0F, 0.176F, 0.005F, 0.4F } },
	{ 7, 8, { 0.0F, 0.0F, -0.015F, 0.65F } },
	{ 7, 5120, { 0.0F, 0.0F, -0.015F, 0.65F } },
	{ 21, 8, { 0.0F, 0.0F, -0.015F, 0.65F } },
	{ 21, 5120, { 0.0F, 0.0F, -0.015F, 0.65F } },
	{ OBJ_END }
} ;

static SWAY_LIST c1_sway[] = {
	{ PART_ROPE, &c1_chest_rope0 },
	{ PART_ROPE, &c1_chest_rope1 },
	{ PART_CLOTH, &c1_forearm_cloth0 },
	{ PART_CLOTH, &c1_forearm2_cloth0 },
	{ PART_CLOTH, &c1_waist_cloth0 },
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
	PART_BONE, 0, 1, 2, 6, 7, 8, 9, 13, 14, 19, 20, 21, 22, 26, 27,
	PART_EXTRA, 29, 30, 31,
	PART_SHADOW, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47,
	PART_EYE, 5, 18,
	PART_NONE
} ;

#include "part/ayane_c2_waist_cloth0.h"

static SWAY_HIT c2_waist_cloth0_hit[] = {
	{ BONE_CHEST, SHAPE_POLE, { POLE_Y, 0.0F, 0.02F, 0.126F, 0.0F, 0.243F } },
	{ BONE_WAIST, SHAPE_OVAL, { 0.0F, 0.033F, -0.011F, 0.157F, 0.15F, 0.119F } },
	{ BONE_THIGH, SHAPE_POLE, { POLE_Z, 0.035F, -0.012F, 0.085F, -0.0F, 0.45F } },
	{ BONE_THIGH2, SHAPE_POLE, { POLE_Z, -0.035F, -0.012F, 0.085F, -0.0F, 0.45F } },
	{ 0, SHAPE_END }
} ;

static CLOTH_DATA c2_waist_cloth0 = {
	FALSE, BONE_WAIST, TRUE, 28, 12, 4, MID_HALF, CLOTH_TIGHT,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.06F, 0.015F, 0.7F, 0.3F,	/* len, fall, follow, damp */
	0.012F, 0.01F, 0.6F, 0.0F, 1.0F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.09F, 0.1F, 0.11F, 0.12F },	/* wide */
	ANG_ALL_BY_POS,
	COL_ALL_DEFAULT,
	c2_waist_cloth0_pos, c2_waist_cloth0_ofs, c2_waist_cloth0_hit,
	NULL, NULL, NULL, NULL
} ;

#include "part/ayane_c2_chest_rope0.h"

static Uint16 c2_chest_rope0_obj[] = { OBJ_SKIN, 12 } ;

static Uint16 c2_chest_rope1_obj[] = { OBJ_SKIN, 25 } ;

static SWAY_HIT c2_chest_rope0_hit[] = {
	{ BONE_CHEST, SHAPE_POLE, { POLE_X, 0.061F, 0.163F, 0.069F, -0.06F, 0.06F } },
	{ BONE_CHEST, SHAPE_POLE, { POLE_X, -0.115F, 0.084F, 0.242F, -0.05F, 0.05F } },
	{ 0, SHAPE_END }
} ;

static ROPE_DATA c2_chest_rope0 = {
	4, BONE_CHEST, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.02325F, 0.01F, 0.5F, 0.1F,	/* len, fall, follow, damp */
	{ 0.004F, 0.262F, 0.0486F },	/* pos */
	{ 0.005F, -0.005F, 0.01F },	/* dir */
	0.7F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c2_chest_rope0_hit, c2_chest_rope0_obj, c2_chest_rope0_vtx, c2_chest_rope0_ofs, c2_chest_rope0_same, NULL, NULL, NULL
} ;

static ROPE_DATA c2_chest_rope1 = {
	4, BONE_CHEST, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.02325F, 0.01F, 0.5F, 0.1F,	/* len, fall, follow, damp */
	{ -0.004F, 0.262F, 0.0486F },	/* pos */
	{ -0.005F, -0.005F, 0.01F },	/* dir */
	0.7F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c2_chest_rope0_hit, c2_chest_rope1_obj, c2_chest_rope1_vtx, c2_chest_rope1_ofs, c2_chest_rope1_same, NULL, NULL, NULL
} ;

static SWAY_SPHERE c2_sphere[] = {
	{ 28, 8, { 0.0F, 0.08F, -0.015F, 0.4F } },
	{ 28, 40, { 0.0F, 0.08F, -0.015F, 0.4F } },
	{ OBJ_END }
} ;

static SWAY_LIST c2_sway[] = {
	{ PART_ROPE, &c2_chest_rope0 },
	{ PART_ROPE, &c2_chest_rope1 },
	{ PART_CLOTH, &c2_waist_cloth0 },
	{ PART_SPHERE, c2_sphere },
	{ PART_END, NULL }
} ;

static Uint32 c2_part[] = {
	( Uint32 )c2_model,
	PART_MOVE, ( Uint32 )c2_sway,
	0
} ;

/* by costume */
Uint32 *part_ayane[] = {
	c0_part,
	c1_part,
	c2_part,
	NULL
} ;
