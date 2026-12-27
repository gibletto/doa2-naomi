/* What Bass is made of, by costume: the models for its bones, and the parts that swing about:
   three ropes in the first; in the second a cloth on the chest and things worn on the head and the waist.
   The meshes in part/ are tools/partgen.py's. */
#include "types.h"
#include "pldraw.h"
#include "plsway.h"

/* costume 0 */
static Uint8 c0_model[] = {
	PART_BONE, 2, 3, 4, 9, 10, 11, 12, 15, 16, 22, 23, 24, 25, 28, 29,
	PART_SHADOW, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45,
	PART_EYE, 8, 21,
	PART_NONE
} ;

static Uint16 c0_chest_rope0_obj[] = { 0, 1, 0, 1, 0 } ;

static SWAY_HIT c0_chest_rope0_hit[] = {
	{ BONE_CHEST, SHAPE_POLE, { POLE_Y, 0.0F, 0.0F, 0.12F, -0.05F, 0.3F } },
	{ 0, SHAPE_END }
} ;

static ROPE_DATA c0_chest_rope0 = {
	5, BONE_CHEST, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.06F, 0.025F, 1.3F, 0.51F,	/* len, fall, follow, damp */
	{ -0.2235F, 0.1971F, 0.1059F },	/* pos */
	{ -0.0F, 0.0F, -0.0F },	/* dir */
	1.0F, 0.0F, 0.1F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_chest_rope0_hit, c0_chest_rope0_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

static ROPE_DATA c0_chest_rope1 = {
	5, BONE_CHEST, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.06F, 0.025F, 1.1F, 0.566F,	/* len, fall, follow, damp */
	{ -0.2135F, 0.1641F, -0.1591F },	/* pos */
	{ -0.0F, 0.0F, -0.0F },	/* dir */
	1.0F, 0.0F, 0.1F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_chest_rope0_hit, c0_chest_rope0_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

static SWAY_HIT c0_thigh_rope0_hit[] = {
	{ BONE_THIGH, SHAPE_POLE, { POLE_Z, 0.0F, 0.0F, 0.13F, -0.0F, 0.45F } },
	{ 0, SHAPE_END }
} ;

static ROPE_DATA c0_thigh_rope0 = {
	5, BONE_THIGH, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.06F, 0.025F, 1.1F, 0.566F,	/* len, fall, follow, damp */
	{ -0.018F, -0.19F, 0.2063F },	/* pos */
	{ -0.0F, 0.0F, -0.0F },	/* dir */
	1.0F, 0.0F, 0.1F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_thigh_rope0_hit, c0_chest_rope0_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

static SWAY_LIST c0_sway[] = {
	{ PART_ROPE, &c0_chest_rope0 },
	{ PART_ROPE, &c0_chest_rope1 },
	{ PART_ROPE, &c0_thigh_rope0 },
	{ PART_END, NULL }
} ;

static Uint32 c0_part[] = {
	( Uint32 )c0_model,
	PART_MOVE, ( Uint32 )c0_sway,
	0
} ;

/* costume 1 */
static Uint8 c1_model[] = {
	PART_BONE, 0, 2, 4, 9, 10, 11, 12, 15, 16, 22, 23, 24, 25, 28, 29,
	PART_SHADOW, 31, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46,
	PART_EYE, 8, 21,
	PART_NONE
} ;

#include "part/bass_c1_chest_cloth0.h"

static SWAY_HIT c1_chest_cloth0_hit[] = {
	{ BONE_CHEST, SHAPE_OVAL, { 0.0F, 0.152F, -0.005F, 0.245F, 0.419F, 0.218F } },
	{ BONE_WAIST, SHAPE_POLE, { POLE_X, -0.027F, 0.031F, 0.196F, -0.05F, 0.05F } },
	{ BONE_THIGH, SHAPE_POLE, { POLE_Z, 0.016F, -0.041F, 0.143F, -0.0F, 0.45F } },
	{ BONE_THIGH2, SHAPE_POLE, { POLE_Z, -0.016F, -0.041F, 0.143F, -0.0F, 0.45F } },
	{ 0, SHAPE_END }
} ;

static CLOTH_DATA c1_chest_cloth0 = {
	TRUE, BONE_CHEST, FALSE, 0, 14, 2, MID_HALF, 0,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.123F, 0.015F, 0.6F, 0.5F,	/* len, fall, follow, damp */
	0.0F, 0.015F, 0.8F, 0.0F, 0.7F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.07F, 0.075F, 0.1F },	/* wide */
	ANG_ALL_BY_POS,
	{ 0.121279F, 0.121478F, 0.121613F, 0.12195F, 0.121435F, 0.121489F, 0.121458F, 0.121468F, 0.121495F, 0.12147F,
		0.12196F, 0.121617F, 0.121485F, 0.121281F, COL_DEFAULT, COL_DEFAULT },	/* col_len */
	c1_chest_cloth0_pos, c1_chest_cloth0_ofs, c1_chest_cloth0_hit,
	NULL, NULL, NULL, NULL
} ;

static HANG_DATA c1_head_hang0 = {
	HANG_OWN, BONE_HEAD, TRUE, 50,	/* kind, bone, base, hold */
	0.2F, 0.3F, 0.003F, 0.1F, 0.2F, 0.12F,	/* hit_len, hit_rate, fall, bounce, r, deep */
	{ 0.0F, 0.2058F, 0.0384F },	/* pos */
	0, 0, 0,	/* ang */
	1	/* obj */
} ;

static HANG_DATA c1_head_hang1 = {
	HANG_NONE, BONE_HEAD, TRUE, 50,	/* kind, bone, base, hold */
	0.2F, 0.3F, 0.003F, 0.1F, 0.2F, 0.12F,	/* hit_len, hit_rate, fall, bounce, r, deep */
	{ 0.0F, 0.2058F, 0.0384F },	/* pos */
	0, 0, 0,	/* ang */
	1	/* obj */
} ;

static HANG_DATA c1_waist_hang0 = {
	HANG_FIXED, BONE_WAIST, FALSE, 0,	/* kind, bone, base, hold */
	0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F,	/* hit_len, hit_rate, fall, bounce, r, deep */
	{ -0.1698F, 0.1526F, -0.1556F },	/* pos */
	0, 0, 0,	/* ang */
	3	/* obj */
} ;

static HANG_DATA c1_waist_hang1 = {
	HANG_NONE, BONE_WAIST, FALSE, 0,	/* kind, bone, base, hold */
	0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F,	/* hit_len, hit_rate, fall, bounce, r, deep */
	{ -0.1698F, 0.1526F, -0.1556F },	/* pos */
	0, 0, 0,	/* ang */
	3	/* obj */
} ;

static HANG_DATA c1_head_hang3 = {
	HANG_FIXED, BONE_HEAD, FALSE, 0,	/* kind, bone, base, hold */
	0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F,	/* hit_len, hit_rate, fall, bounce, r, deep */
	{ 0.0F, 0.2161F, 0.1484F },	/* pos */
	0, 0, 0,	/* ang */
	17	/* obj */
} ;

static HANG_DATA c1_head_hang2 = {
	HANG_NONE, BONE_HEAD, FALSE, 0,	/* kind, bone, base, hold */
	0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F,	/* hit_len, hit_rate, fall, bounce, r, deep */
	{ 0.0F, 0.2161F, 0.1484F },	/* pos */
	0, 0, 0,	/* ang */
	17	/* obj */
} ;

static SWAY_SPHERE c1_sphere[] = {
	{ 0, 8, { 0.0F, 0.119F, -0.002F, 0.45F } },
	{ 0, 14416, { 0.0F, 0.119F, -0.002F, 0.45F } },
	{ 0, 16824, { 0.0F, 0.119F, -0.002F, 0.45F } },
	{ OBJ_END }
} ;

static SWAY_LIST c1_sway[] = {
	{ PART_CLOTH, &c1_chest_cloth0 },
	{ PART_HANG, &c1_head_hang0 },
	{ PART_ALT, &c1_head_hang1 },
	{ PART_HANG, &c1_waist_hang0 },
	{ PART_ALT, &c1_waist_hang1 },
	{ PART_HANG, &c1_head_hang2 },
	{ PART_ALT, ALT_NONE },
	{ PART_ALT, &c1_head_hang3 },
	{ PART_SPHERE, c1_sphere },
	{ PART_END, NULL }
} ;

static Uint32 c1_part[] = {
	( Uint32 )c1_model,
	PART_MOVE, ( Uint32 )c1_sway,
	0
} ;

/* by costume */
Uint32 *part_bass[] = {
	c0_part,
	c1_part,
	NULL
} ;
