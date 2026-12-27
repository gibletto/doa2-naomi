/* What Helena is made of, by costume: the models for its bones, and the parts that swing about:
   a rope on the head, cloths, and in the hand a thing with a lid that a rope hangs from.
   The meshes in part/ are tools/partgen.py's. */
#include "types.h"
#include "pldraw.h"
#include "plsway.h"

/* costume 0 */
static Uint8 c0_model[] = {
	PART_BONE, 1, 3, 5, 10, 11, 12, 13, 16, 17, 23, 24, 25, 26, 30, 31,
	PART_SHADOW, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49,
	PART_EYE, 9, 22,
	PART_NONE
} ;

#include "part/helena_c0_waist_cloth0.h"

static SWAY_HIT c0_waist_cloth0_hit[] = {
	{ BONE_CHEST, SHAPE_POLE, { POLE_Y, 0.0F, 0.016F, 0.125F, -0.004F, 0.251F } },
	{ BONE_WAIST, SHAPE_BALL, { 0.0F, 0.032F, 0.029F, 0.178F } },
	{ BONE_THIGH, SHAPE_POLE, { POLE_Z, 0.02F, -0.005F, 0.095F, -0.0F, 0.34F } },
	{ BONE_THIGH2, SHAPE_POLE, { POLE_Z, -0.02F, -0.005F, 0.095F, -0.0F, 0.34F } },
	{ 0, SHAPE_END }
} ;

static CLOTH_DATA c0_waist_cloth0 = {
	TRUE, BONE_WAIST, FALSE, 5, 4, 7, MID_HALF, 0,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.093F, 0.025F, 1.2F, 0.6F,	/* len, fall, follow, damp */
	0.004F, 0.015F, 0.5F, 0.0F, 1.0F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.17F, 0.19F, 0.21F, 0.22F, 0.23F, 0.24F, 0.25F },	/* wide */
	ANG_ALL_BY_POS,
	{ 0.059679F, 0.094012F, 0.094012F, 0.059679F, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT,
		COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT },	/* col_len */
	c0_waist_cloth0_pos, c0_waist_cloth0_ofs, c0_waist_cloth0_hit,
	NULL, NULL, NULL, NULL
} ;

#include "part/helena_c0_head_rope0.h"

static Uint16 c0_head_rope0_obj[] = { OBJ_SKIN, 32 } ;

static SWAY_HIT c0_head_rope0_hit[] = {
	{ BONE_CHEST, SHAPE_OVAL, { 0.0F, 0.135F, 0.029F, 0.13F, 0.257F, 0.126F } },
	{ BONE_CHEST, SHAPE_POLE, { POLE_X, 0.0F, 0.22F, 0.12F, -0.165F, 0.165F } },
	{ BONE_HEAD, SHAPE_POLE, { POLE_Y, 0.0F, 0.019F, 0.1F, -0.08F, 0.157F } },
	{ BONE_WAIST, SHAPE_BALL, { 0.0F, 0.02F, -0.01F, 0.19F } },
	{ 0, SHAPE_END }
} ;

static ROPE_DATA c0_head_rope0 = {
	10, BONE_HEAD, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.07F, 0.025F, 1.2F, 0.3F,	/* len, fall, follow, damp */
	{ 0.0F, 0.072926F, -0.07F },	/* pos */
	{ -0.0F, 0.0F, -0.02F },	/* dir */
	0.7F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_head_rope0_hit, c0_head_rope0_obj, c0_head_rope0_vtx, c0_head_rope0_ofs, c0_head_rope0_same, NULL, NULL, NULL
} ;

static HANG_DATA c0_hand2_hang0 = {
	HANG_NONE, BONE_HAND2, FALSE, 0,	/* kind, bone, base, hold */
	0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F,	/* hit_len, hit_rate, fall, bounce, r, deep */
	{ 0.0F, 0.0F, 0.0F },	/* pos */
	0, 0, 0,	/* ang */
	0	/* obj */
} ;

static HANG_DATA c0_hand2_hang1 = {
	HANG_FIXED, BONE_HAND2, FALSE, 0,	/* kind, bone, base, hold */
	0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F,	/* hit_len, hit_rate, fall, bounce, r, deep */
	{ 0.0F, 0.0F, 0.0F },	/* pos */
	0, 0, 0,	/* ang */
	0	/* obj */
} ;

static LID_DATA c0_lid = {
	BONE_HAND, 29,	/* bone, obj */
	{ 0.0427F, -0.0146F, 0.0004F },	/* pos */
	{ 0x438E, 0x471C, 0xCE39 },	/* ang */
	2,	/* the lid */
	{ 0.0F, 0.0F, -0.0285F },
	{ 0xA71D, 0, 0 },
	33,	/* what others hang from */
	{ -0.012F, 0.004F, -0.004F }
} ;

#include "part/helena_c0_hang_rope1.h"

static Uint16 c0_hang_rope0_obj[] = { OBJ_SKIN_PART, 33 } ;

static SWAY_HIT c0_hang_rope0_hit[] = {
	{ BONE_HAND, SHAPE_ROUND, { -0.072F, 0.171F, -0.013F, 0.034F, -0.044F, 0.046F } },
	{ 0, SHAPE_END }
} ;

static ROPE_DATA c0_hang_rope1 = {
	8, BONE_HANG, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.02F, 0.02F, 3.0F, 0.1F,	/* len, fall, follow, damp */
	{ 0.0905F, 0.0043F, 0.0451F },	/* pos */
	{ 0.0F, 0.015F, 0.0F },	/* dir */
	0.3F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_hang_rope0_hit, c0_hang_rope0_obj, c0_hang_rope1_vtx, c0_hang_rope1_ofs, c0_hang_rope0_same, NULL, NULL, NULL
} ;

static ROPE_DATA c0_hang_rope0 = {
	0, BONE_HANG, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.02F, 0.025F, 1.8F, 0.6F,	/* len, fall, follow, damp */
	{ 0.0905F, 0.0043F, 0.0451F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.0F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_hang_rope0_hit, c0_hang_rope0_obj, c0_hang_rope1_vtx, c0_hang_rope1_ofs, c0_hang_rope0_same, NULL, NULL, NULL
} ;

static SWAY_SPHERE c0_sphere[] = {
	{ 5, 8, { -0.0F, 0.1F, -0.054F, 0.7F } },
	{ 5, 10592, { -0.0F, 0.1F, -0.054F, 0.7F } },
	{ 5, 15576, { -0.0F, 0.1F, -0.054F, 0.7F } },
	{ OBJ_END }
} ;

static SWAY_LIST c0_sway[] = {
	{ PART_ROPE, &c0_head_rope0 },
	{ PART_CLOTH, &c0_waist_cloth0 },
	{ PART_HANG, &c0_hand2_hang0 },
	{ PART_ALT, &c0_hand2_hang1 },
	{ PART_LID, &c0_lid },
	{ PART_ROPE, &c0_hang_rope0 },
	{ PART_ALT, ALT_NONE },
	{ PART_ALT, &c0_hang_rope1 },
	{ PART_ALT, &c0_hang_rope1 },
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
	PART_BONE, 1, 3, 5, 10, 11, 12, 13, 16, 17, 23, 24, 25, 26, 30, 31,
	PART_SHADOW, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49,
	PART_EYE, 9, 22,
	PART_NONE
} ;

#include "part/helena_c1_waist_cloth0.h"

static SWAY_HIT c1_waist_cloth0_hit[] = {
	{ BONE_CHEST, SHAPE_POLE, { POLE_Y, 0.0F, 0.036F, 0.14F, -0.004F, 0.251F } },
	{ BONE_WAIST, SHAPE_OVAL, { 0.0F, 0.02F, -0.005F, 0.2F, 0.165F, 0.134F } },
	{ BONE_THIGH, SHAPE_POLE, { POLE_Z, 0.025F, -0.03F, 0.1F, -0.0F, 0.34F } },
	{ BONE_THIGH2, SHAPE_POLE, { POLE_Z, -0.025F, -0.03F, 0.1F, -0.0F, 0.34F } },
	{ 0, SHAPE_END }
} ;

static SWAY_HIT c1_waist_cloth1_hit[] = {
	{ BONE_CHEST, SHAPE_POLE, { POLE_Y, 0.0F, 0.016F, 0.14F, -0.004F, 0.251F } },
	{ BONE_WAIST, SHAPE_BALL, { 0.0F, 0.032F, -0.0F, 0.158F } },
	{ BONE_THIGH, SHAPE_POLE, { POLE_Z, 0.02F, -0.005F, 0.095F, -0.0F, 0.34F } },
	{ BONE_THIGH2, SHAPE_POLE, { POLE_Z, -0.02F, -0.005F, 0.095F, -0.0F, 0.34F } },
	{ BONE_SHIN, SHAPE_POLE, { POLE_Z, 0.02F, -0.005F, 0.095F, -0.45F } },
	{ BONE_SHIN2, SHAPE_POLE, { POLE_Z, -0.02F, -0.005F, 0.095F, -0.45F } },
	{ 0, SHAPE_END }
} ;

static CLOTH_DATA c1_waist_cloth0 = {
	TRUE, BONE_WAIST, FALSE, 5, 5, 8, MID_HALF, 0,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.093F, 0.025F, 0.7F, 0.5F,	/* len, fall, follow, damp */
	0.004F, 0.06F, 0.5F, 0.0F, 1.0F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.1F, 0.081F, 0.08F, 0.075F, 0.068F, 0.061F, 0.054F, 0.047F, 0.1F, 0.1F, 0.1F, 0.1F },	/* wide */
	{ 0, 0, 0, 0, 0, ANG_BY_POS, ANG_BY_POS, ANG_BY_POS, ANG_BY_POS, ANG_BY_POS, ANG_BY_POS, ANG_BY_POS, ANG_BY_POS,
		ANG_BY_POS, ANG_BY_POS, ANG_BY_POS },	/* ang */
	{ 0.093364F, 0.090304F, 0.089626F, 0.090304F, 0.093364F, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT,
		COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT },	/* col_len */
	c1_waist_cloth0_pos, c1_waist_cloth0_ofs, c1_waist_cloth0_hit,
	NULL, NULL, NULL, NULL
} ;

static CLOTH_DATA c1_waist_cloth1 = {
	TRUE, BONE_WAIST, FALSE, 5, 4, 7, MID_HALF, 0,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.093F, 0.025F, 0.7F, 0.5F,	/* len, fall, follow, damp */
	0.004F, 0.06F, 0.5F, 0.0F, 1.0F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.155F, 0.155F, 0.155F, 0.155F, 0.155F, 0.155F, 0.155F, 0.155F, 0.155F, 0.155F, 0.155F, 0.155F },	/* wide */
	ANG_ALL_BY_POS,
	{ 0.10714F, 0.110861F, 0.110861F, 0.10714F, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT,
		COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT },	/* col_len */
	c1_waist_cloth1_pos, c1_waist_cloth1_ofs, c1_waist_cloth1_hit,
	c1_waist_cloth1_norm, c1_waist_cloth1_tri, c1_waist_cloth1_nsame, NULL
} ;

#include "part/helena_c1_head_rope0.h"

static Uint16 c1_head_rope0_obj[] = { OBJ_SKIN, 32 } ;

static SWAY_HIT c1_head_rope0_hit[] = {
	{ BONE_CHEST, SHAPE_OVAL, { 0.0F, 0.135F, 0.029F, 0.13F, 0.257F, 0.126F } },
	{ BONE_CHEST, SHAPE_POLE, { POLE_X, 0.0F, 0.22F, 0.12F, -0.165F, 0.165F } },
	{ BONE_HEAD, SHAPE_POLE, { POLE_Y, 0.0F, 0.019F, 0.1F, -0.08F, 0.157F } },
	{ BONE_WAIST, SHAPE_BALL, { 0.0F, 0.02F, -0.01F, 0.19F } },
	{ 0, SHAPE_END }
} ;

static ROPE_DATA c1_head_rope0 = {
	10, BONE_HEAD, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.07F, 0.025F, 1.2F, 0.3F,	/* len, fall, follow, damp */
	{ 0.0F, 0.072926F, -0.07F },	/* pos */
	{ -0.0F, 0.0F, -0.02F },	/* dir */
	0.7F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c1_head_rope0_hit, c1_head_rope0_obj, c1_head_rope0_vtx, c1_head_rope0_ofs, c1_head_rope0_same, NULL, NULL, NULL
} ;

static HANG_DATA c1_hand2_hang0 = {
	HANG_NONE, BONE_HAND2, FALSE, 0,	/* kind, bone, base, hold */
	0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F,	/* hit_len, hit_rate, fall, bounce, r, deep */
	{ 0.0F, 0.0F, 0.0F },	/* pos */
	0, 0, 0,	/* ang */
	0	/* obj */
} ;

static HANG_DATA c1_hand2_hang1 = {
	HANG_FIXED, BONE_HAND2, FALSE, 0,	/* kind, bone, base, hold */
	0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F,	/* hit_len, hit_rate, fall, bounce, r, deep */
	{ 0.0F, 0.0F, 0.0F },	/* pos */
	0, 0, 0,	/* ang */
	0	/* obj */
} ;

static LID_DATA c1_lid = {
	BONE_HAND, 29,	/* bone, obj */
	{ 0.0427F, -0.0146F, 0.0004F },	/* pos */
	{ 0x438E, 0x471C, 0xCE39 },	/* ang */
	2,	/* the lid */
	{ 0.0F, 0.0F, -0.0285F },
	{ 0xA71D, 0, 0 },
	33,	/* what others hang from */
	{ -0.012F, 0.004F, -0.004F }
} ;

#include "part/helena_c1_hang_rope1.h"

static Uint16 c1_hang_rope0_obj[] = { OBJ_SKIN_PART, 33 } ;

static SWAY_HIT c1_hang_rope0_hit[] = {
	{ BONE_HAND, SHAPE_ROUND, { -0.072F, 0.171F, -0.013F, 0.034F, -0.044F, 0.046F } },
	{ 0, SHAPE_END }
} ;

static ROPE_DATA c1_hang_rope1 = {
	8, BONE_HANG, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.02F, 0.02F, 3.0F, 0.1F,	/* len, fall, follow, damp */
	{ 0.0905F, 0.0043F, 0.0451F },	/* pos */
	{ 0.0F, 0.015F, 0.0F },	/* dir */
	0.3F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c1_hang_rope0_hit, c1_hang_rope0_obj, c1_hang_rope1_vtx, c1_hang_rope1_ofs, c1_hang_rope0_same, NULL, NULL, NULL
} ;

static ROPE_DATA c1_hang_rope0 = {
	0, BONE_HANG, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.02F, 0.025F, 1.8F, 0.6F,	/* len, fall, follow, damp */
	{ 0.0905F, 0.0043F, 0.0451F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.0F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c1_hang_rope0_hit, c1_hang_rope0_obj, c1_hang_rope1_vtx, c1_hang_rope1_ofs, c1_hang_rope0_same, NULL, NULL, NULL
} ;

static SWAY_SPHERE c1_sphere[] = {
	{ 5, 8, { 0.0F, 0.097F, -0.026F, 0.85F } },
	{ 5, 14400, { 0.0F, 0.097F, -0.026F, 0.85F } },
	{ 5, 18608, { 0.0F, 0.097F, -0.026F, 0.85F } },
	{ OBJ_END }
} ;

static SWAY_LIST c1_sway[] = {
	{ PART_ROPE, &c1_head_rope0 },
	{ PART_CLOTH, &c1_waist_cloth0 },
	{ PART_CLOTH, &c1_waist_cloth1 },
	{ PART_HANG, &c1_hand2_hang0 },
	{ PART_ALT, &c1_hand2_hang1 },
	{ PART_LID, &c1_lid },
	{ PART_ROPE, &c1_hang_rope0 },
	{ PART_ALT, ALT_NONE },
	{ PART_ALT, &c1_hang_rope1 },
	{ PART_ALT, &c1_hang_rope1 },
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
	PART_BONE, 2, 4, 6, 11, 12, 13, 14, 17, 18, 24, 25, 26, 27, 31, 32,
	PART_SHADOW, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51,
	PART_EYE, 10, 23,
	PART_NONE
} ;

static TEX_SWAP c2_swap[] = {
	SWAP_SCENE,
	1,		/* TEX_SWAP_SKIP */
	1, 4,		/* TEX_SWAP_OBJ_NUM, TEX_SWAP_OBJ */
	1,		/* TEX_SWAP_TEX_NUM */
	13, 12
} ;

#include "part/helena_c2_head_rope0.h"

static Uint16 c2_head_rope0_obj[] = { OBJ_SKIN, 34 } ;

static SWAY_HIT c2_head_rope0_hit[] = {
	{ BONE_CHEST, SHAPE_OVAL, { 0.0F, 0.135F, 0.029F, 0.13F, 0.257F, 0.126F } },
	{ BONE_CHEST, SHAPE_POLE, { POLE_X, 0.0F, 0.22F, 0.12F, -0.165F, 0.165F } },
	{ BONE_HEAD, SHAPE_POLE, { POLE_Y, 0.0F, 0.019F, 0.1F, -0.08F, 0.157F } },
	{ BONE_WAIST, SHAPE_BALL, { 0.0F, 0.02F, -0.01F, 0.19F } },
	{ 0, SHAPE_END }
} ;

static ROPE_DATA c2_head_rope0 = {
	10, BONE_HEAD, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.07F, 0.025F, 1.2F, 0.3F,	/* len, fall, follow, damp */
	{ 0.0F, 0.072926F, -0.07F },	/* pos */
	{ -0.0F, 0.0F, -0.02F },	/* dir */
	0.7F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c2_head_rope0_hit, c2_head_rope0_obj, c2_head_rope0_vtx, c2_head_rope0_ofs, c2_head_rope0_same, NULL, NULL, NULL
} ;

#include "part/helena_c2_waist_cloth0.h"

static SWAY_HIT c2_waist_cloth0_hit[] = {
	{ BONE_CHEST, SHAPE_POLE, { POLE_Y, 0.0F, 0.0F, 0.116F, 0.0F, 0.243F } },
	{ BONE_WAIST, SHAPE_BALL, { 0.0F, 0.021F, -0.01F, 0.141F } },
	{ BONE_THIGH, SHAPE_POLE, { POLE_Z, 0.025F, -0.01F, 0.087F, -0.0F, 0.35F } },
	{ BONE_THIGH2, SHAPE_POLE, { POLE_Z, -0.025F, -0.01F, 0.087F, -0.0F, 0.35F } },
	{ BONE_SHIN, SHAPE_POLE, { POLE_Z, 0.02F, -0.005F, 0.095F, -0.45F } },
	{ BONE_SHIN2, SHAPE_POLE, { POLE_Z, -0.02F, -0.005F, 0.095F, -0.45F } },
	{ 0, SHAPE_END }
} ;

static CLOTH_DATA c2_waist_cloth0 = {
	FALSE, BONE_WAIST, FALSE, 6, 12, 7, MID_HALF, 0,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.142F, 0.02F, 1.1F, 0.5F,	/* len, fall, follow, damp */
	0.02F, 0.03F, 0.6F, 0.0F, 1.0F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.2F, 0.21F, 0.22F, 0.23F, 0.24F, 0.25F, 0.26F },	/* wide */
	ANG_ALL_BY_POS,
	COL_ALL_DEFAULT,
	c2_waist_cloth0_pos, c2_waist_cloth0_ofs, c2_waist_cloth0_hit,
	c2_waist_cloth0_norm, c2_waist_cloth0_tri, c2_waist_cloth0_nsame, NULL
} ;

#include "part/helena_c2_chest_cloth0.h"

static SWAY_HIT c2_chest_cloth0_hit[] = {
	{ BONE_ARM, SHAPE_POLE, { POLE_Z, 0.012F, 0.0F, 0.055F, 0.006F, 0.228F } },
	{ BONE_CHEST, SHAPE_POLE, { POLE_Y, 0.104F, -0.041F, 0.055F, 0.025F, 0.233F } },
	{ 0, SHAPE_END }
} ;

static SWAY_HIT c2_chest_cloth1_hit[] = {
	{ BONE_ARM2, SHAPE_POLE, { POLE_Z, -0.012F, 0.0F, 0.055F, 0.006F, 0.228F } },
	{ BONE_CHEST, SHAPE_POLE, { POLE_Y, -0.104F, -0.041F, 0.055F, 0.025F, 0.233F } },
	{ 0, SHAPE_END }
} ;

static CLOTH_DATA c2_chest_cloth0 = {
	TRUE, BONE_CHEST, FALSE, 2, 6, 3, MID_HALF, 0,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.238F, 0.02F, 0.7F, 0.5F,	/* len, fall, follow, damp */
	0.02F, 0.03F, 0.6F, 0.0F, 1.0F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.07F, 0.075F, 0.08F },	/* wide */
	ANG_ALL_BY_POS,
	{ 0.038866F, 0.047788F, 0.047292F, 0.046641F, 0.045541F, 0.04469F, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT,
		COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT },	/* col_len */
	c2_chest_cloth0_pos, c2_chest_cloth0_ofs, c2_chest_cloth0_hit,
	NULL, NULL, NULL, NULL
} ;

static CLOTH_DATA c2_chest_cloth1 = {
	TRUE, BONE_CHEST, FALSE, 2, 6, 3, MID_HALF, 0,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.238F, 0.02F, 0.7F, 0.5F,	/* len, fall, follow, damp */
	0.02F, 0.03F, 0.6F, 0.0F, 1.0F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.07F, 0.075F, 0.08F },	/* wide */
	ANG_ALL_BY_POS,
	{ 0.04469F, 0.045541F, 0.046641F, 0.047292F, 0.047788F, 0.038866F, 0.039812F, COL_DEFAULT, COL_DEFAULT,
		COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT },	/* col_len */
	c2_chest_cloth1_pos, c2_chest_cloth1_ofs, c2_chest_cloth1_hit,
	NULL, NULL, NULL, NULL
} ;

static HANG_DATA c2_hand2_hang0 = {
	HANG_NONE, BONE_HAND2, FALSE, 0,	/* kind, bone, base, hold */
	0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F,	/* hit_len, hit_rate, fall, bounce, r, deep */
	{ 0.0F, 0.0F, 0.0F },	/* pos */
	0, 0, 0,	/* ang */
	0	/* obj */
} ;

static HANG_DATA c2_hand2_hang1 = {
	HANG_FIXED, BONE_HAND2, FALSE, 0,	/* kind, bone, base, hold */
	0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F,	/* hit_len, hit_rate, fall, bounce, r, deep */
	{ 0.0F, 0.0F, 0.0F },	/* pos */
	0, 0, 0,	/* ang */
	0	/* obj */
} ;

static LID_DATA c2_lid = {
	BONE_HAND, 30,	/* bone, obj */
	{ 0.0427F, -0.0146F, 0.0004F },	/* pos */
	{ 0x438E, 0x471C, 0xCE39 },	/* ang */
	3,	/* the lid */
	{ 0.0F, 0.0F, -0.0285F },
	{ 0xA71D, 0, 0 },
	35,	/* what others hang from */
	{ -0.012F, 0.004F, -0.004F }
} ;

#include "part/helena_c2_hang_rope1.h"

static Uint16 c2_hang_rope0_obj[] = { OBJ_SKIN_PART, 35 } ;

static SWAY_HIT c2_hang_rope0_hit[] = {
	{ BONE_HAND, SHAPE_ROUND, { -0.072F, 0.171F, -0.013F, 0.034F, -0.044F, 0.046F } },
	{ 0, SHAPE_END }
} ;

static ROPE_DATA c2_hang_rope1 = {
	8, BONE_HANG, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.02F, 0.02F, 3.0F, 0.1F,	/* len, fall, follow, damp */
	{ 0.0905F, 0.0043F, 0.0451F },	/* pos */
	{ 0.0F, 0.015F, 0.0F },	/* dir */
	0.3F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c2_hang_rope0_hit, c2_hang_rope0_obj, c2_hang_rope1_vtx, c2_hang_rope1_ofs, c2_hang_rope0_same, NULL, NULL, NULL
} ;

static ROPE_DATA c2_hang_rope0 = {
	0, BONE_HANG, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.02F, 0.025F, 1.8F, 0.6F,	/* len, fall, follow, damp */
	{ 0.0905F, 0.0043F, 0.0451F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.0F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c2_hang_rope0_hit, c2_hang_rope0_obj, c2_hang_rope1_vtx, c2_hang_rope1_ofs, c2_hang_rope0_same, NULL, NULL, NULL
} ;

static SWAY_SPHERE c2_sphere[] = {
	{ 6, 8, { 0.0F, 0.094F, -0.049F, 1.14F } },
	{ 6, 11416, { 0.0F, 0.094F, -0.049F, 1.14F } },
	{ 2, 8, { 0.0F, 0.189F, 0.028F, 0.3F } },
	{ 2, 18792, { 0.0F, 0.207F, 0.016F, 0.3F } },
	{ OBJ_END }
} ;

static SWAY_LIST c2_sway[] = {
	{ PART_ROPE, &c2_head_rope0 },
	{ PART_CLOTH, &c2_waist_cloth0 },
	{ PART_CLOTH, &c2_chest_cloth0 },
	{ PART_CLOTH, &c2_chest_cloth1 },
	{ PART_HANG, &c2_hand2_hang0 },
	{ PART_ALT, &c2_hand2_hang1 },
	{ PART_LID, &c2_lid },
	{ PART_ROPE, &c2_hang_rope0 },
	{ PART_ALT, ALT_NONE },
	{ PART_ALT, &c2_hang_rope1 },
	{ PART_ALT, &c2_hang_rope1 },
	{ PART_SPHERE, c2_sphere },
	{ PART_END, NULL }
} ;

static Uint32 c2_part[] = {
	( Uint32 )c2_model,
	PART_MOVE, ( Uint32 )c2_sway,
	PART_SWAP, ( Uint32 )c2_swap,
	0
} ;

/* by costume */
Uint32 *part_helena[] = {
	c0_part,
	c1_part,
	c2_part,
	NULL
} ;
