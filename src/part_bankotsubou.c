/* What the tengu is made of, by costume: the models for its bones, and the parts that swing about:
   the wings, a cloth from the waist, and what is in the hands.
   The meshes in part/ are tools/partgen.py's. */
#include "types.h"
#include "pldraw.h"
#include "plsway.h"

/* costume 0 */
static Uint8 c0_model[] = {
	PART_BONE, 0, 1, 2, 6, 7, 8, 9, 12, 13, 24, 25, 26, 27, 30, 31,
	PART_SHADOW, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54,
	PART_EYE, 5, 23,
	PART_NONE
} ;

#include "part/bankotsubou_c0_wing.h"

static Uint16 c0_wing_obj[] = { 14, 15, 16, 32, 33, 34 } ;

static VECTOR c0_wing_pos[] = {
	{ 0.125F, 0.3F, -0.2F },
	{ 0.0F, 0.0F, -0.45F },
	{ 0.0F, 0.0F, -0.575F }
} ;

static WING_DATA c0_wing = {
	79,	/* num */
	c0_wing_rest,
	{ c0_wing_key0, c0_wing_key1, c0_wing_key2 },
	c0_wing_obj, c0_wing_pos
} ;

static FIT_DATA c0_fit = {
	BONE_HAND2, 38,	/* bone, obj */
	{ -0.111F, -0.002F, 0.025F },	/* pos */
	{ 0x360B, 0xF60B, 0 }	/* ang */
} ;

#include "part/bankotsubou_c0_hang_cloth0.h"

static CLOTH_DATA c0_hang_cloth0 = {
	FALSE, BONE_HANG, FALSE, 38, 8, 3, MID_HALF, CLOTH_Z,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.12F, 0.0F, 0.6F, 0.75F,	/* len, fall, follow, damp */
	0.1F, 0.0F, 0.8F, 0.0F, 1.0F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 5.0F, 5.0F, 5.0F, 5.0F, 5.0F, 5.0F, 5.0F, 5.0F, 5.0F, 5.0F, 5.0F, 5.0F },	/* wide */
	{ -0x6000, -0x4000, -0x2000, 0, 0x2000, 0x4000, 0x6000, 0x8000, ANG_BY_POS, ANG_BY_POS, ANG_BY_POS, ANG_BY_POS,
		ANG_BY_POS, ANG_BY_POS, ANG_BY_POS, ANG_BY_POS },	/* ang */
	COL_ALL_DEFAULT,
	c0_hang_cloth0_pos, c0_hang_cloth0_ofs, NULL,
	NULL, NULL, NULL, NULL
} ;

#include "part/bankotsubou_c0_waist_cloth0.h"

static SWAY_HIT c0_waist_cloth0_hit[] = {
	{ BONE_CHEST, SHAPE_POLE, { POLE_Y, 0.0F, -0.03F, 0.277F, -0.065F, 0.227F } },
	{ BONE_WAIST, SHAPE_BALL, { 0.0F, 0.016F, -0.0F, 0.26F } },
	{ BONE_THIGH, SHAPE_POLE, { POLE_Z, -0.04F, -0.021F, 0.192F, -0.0F, 0.45F } },
	{ BONE_THIGH2, SHAPE_POLE, { POLE_Z, 0.04F, -0.021F, 0.192F, -0.0F, 0.45F } },
	{ 0, SHAPE_END }
} ;

static CLOTH_DATA c0_waist_cloth0 = {
	TRUE, BONE_WAIST, TRUE, 20, 13, 4, MID_HALF, 0,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.12F, 0.015F, 0.6F, 0.5F,	/* len, fall, follow, damp */
	0.0F, 0.005F, 0.8F, 0.0F, 1.0F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.12F, 0.12F, 0.12F, 0.12F, 0.12F, 0.12F, 0.12F, 0.12F, 0.12F, 0.12F, 0.12F, 0.12F },	/* wide */
	ANG_ALL_BY_POS,
	{ 0.097795F, 0.101068F, 0.099788F, 0.093206F, 0.083772F, 0.078774F, 0.078F, 0.078774F, 0.083772F, 0.093206F,
		0.099788F, 0.101068F, 0.097797F, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT },	/* col_len */
	c0_waist_cloth0_pos, c0_waist_cloth0_ofs, c0_waist_cloth0_hit,
	c0_waist_cloth0_norm, c0_waist_cloth0_tri, NULL, NULL
} ;

static HANG_DATA c0_hand_hang0 = {
	HANG_NONE, BONE_HAND, FALSE, 0,	/* kind, bone, base, hold */
	0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F,	/* hit_len, hit_rate, fall, bounce, r, deep */
	{ 0.0F, 0.0F, 0.0F },	/* pos */
	0, 0, 0,	/* ang */
	37	/* obj */
} ;

static HANG_DATA c0_hand_hang1 = {
	HANG_FIXED, BONE_HAND, FALSE, 0,	/* kind, bone, base, hold */
	0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F,	/* hit_len, hit_rate, fall, bounce, r, deep */
	{ 0.126F, -0.015F, -0.347F },	/* pos */
	0x4000, 0, 0,	/* ang */
	37	/* obj */
} ;

static SWAY_SPHERE c0_sphere[] = {
	{ 20, 8, { 0.0F, 0.014F, -0.032F, 0.6F } },
	{ 20, 40, { 0.0F, 0.014F, -0.032F, 0.6F } },
	{ 38, 8, { 0.0F, 0.1F, 0.0F, 0.38F } },
	{ 38, 1584, { 0.0F, 0.1F, 0.0F, 0.38F } },
	{ OBJ_END }
} ;

static SWAY_LIST c0_sway[] = {
	{ PART_WING, &c0_wing },
	{ PART_FIT, &c0_fit },
	{ PART_CLOTH, &c0_hang_cloth0 },
	{ PART_CLOTH, &c0_waist_cloth0 },
	{ PART_HANG, &c0_hand_hang0 },
	{ PART_ALT, &c0_hand_hang1 },
	{ PART_SPHERE, c0_sphere },
	{ PART_END, NULL }
} ;

static Uint32 c0_part[] = {
	( Uint32 )c0_model,
	PART_MOVE, ( Uint32 )c0_sway,
	0
} ;

/* by costume */
Uint32 *part_bankotsubou[] = {
	c0_part,
	NULL
} ;
