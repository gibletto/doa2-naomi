/* What Hayabusa is made of, by costume: the models for its bones, and the parts that swing about:
   two ropes on the head, or in the third on the chest, and what is worn on the chest, for which pl_shine puts
   another model in the hand.
   The meshes in part/ are tools/partgen.py's. */
#include "types.h"
#include "pldraw.h"
#include "plsway.h"

/* costume 0 */
static Uint8 c0_model[] = {
	PART_BONE, 0, 1, 2, 11, 12, 13, 14, 17, 18, 22, 23, 24, 25, 28, 29,
	PART_EXTRA, 6, 7, 8,
	PART_SHADOW, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46,
	PART_EYE, 10, 21,
	PART_NONE
} ;

static Uint16 c0_head_rope0_obj[] = { 4, 5 } ;

static SWAY_HIT c0_head_rope0_hit[] = {
	{ BONE_HEAD, SHAPE_POLE, { POLE_Y, -0.013F, 0.025F, 0.1F, 0.0F, 0.195F } },
	{ 0, SHAPE_END }
} ;

static ROPE_DATA c0_head_rope0 = {
	2, BONE_HEAD, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.0673F, 0.025F, 1.2F, 0.5F,	/* len, fall, follow, damp */
	{ 0.0785F, 0.173F, 0.05F },	/* pos */
	{ -0.0F, 0.0F, 0.0007F },	/* dir */
	1.0F, 0.0F, 0.3F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_head_rope0_hit, c0_head_rope0_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

#include "part/hayabusa_c0_head_rope1.h"

static Uint16 c0_head_rope1_obj[] = { OBJ_SKIN, 19 } ;

static SWAY_HIT c0_head_rope1_hit[] = {
	{ BONE_CHEST, SHAPE_ROUND, { -0.23F, 0.23F, -0.1F, 0.334F, -0.13F, 0.08F } },
	{ BONE_HEAD, SHAPE_POLE, { POLE_Y, 0.0F, 0.012F, 0.1F, 0.0F, 0.195F } },
	{ 0, SHAPE_END }
} ;

static ROPE_DATA c0_head_rope1 = {
	10, BONE_HEAD, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.06F, 0.025F, 1.6F, 0.4F,	/* len, fall, follow, damp */
	{ 0.0F, 0.09F, -0.088F },	/* pos */
	{ -0.0F, 0.0F, -0.0015F },	/* dir */
	0.5F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_head_rope1_hit, c0_head_rope1_obj, c0_head_rope1_vtx, c0_head_rope1_ofs, c0_head_rope1_same, NULL, NULL, NULL
} ;

static Uint16 c0_chest_rope0_obj[] = { 30 } ;

static ROPE_DATA c0_chest_rope0 = {
	1, BONE_CHEST, 0, ROPE_AS_BONE,	/* num, bone, model, kind */
	0.0F, 0.0F, 0.0F, 0.0F,	/* len, fall, follow, damp */
	{ 0.0F, 0.0F, 0.0F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.1F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	NULL, c0_chest_rope0_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

static Uint16 c0_hand2_rope0_obj[] = { OBJ_ENV | 3 } ;

static ROPE_DATA c0_hand2_rope0 = {
	1, BONE_HAND2, 0, ROPE_AS_BONE,	/* num, bone, model, kind */
	0.0F, 0.0F, 0.0F, 0.0F,	/* len, fall, follow, damp */
	{ 0.0F, 0.0F, 0.0F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.1F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	NULL, c0_hand2_rope0_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

static SWAY_LIST c0_sway[] = {
	{ PART_ROPE, &c0_head_rope0 },
	{ PART_ROPE, &c0_head_rope1 },
	{ PART_ROPE, &c0_chest_rope0 },
	{ PART_ALT, &c0_hand2_rope0 },
	{ PART_END, NULL }
} ;

static Uint32 c0_part[] = {
	( Uint32 )c0_model,
	PART_MOVE, ( Uint32 )c0_sway,
	0
} ;

/* costume 1 */
static Uint8 c1_model[] = {
	PART_BONE, 0, 1, 2, 11, 12, 13, 14, 17, 18, 22, 23, 24, 25, 28, 29,
	PART_EXTRA, 6, 7, 8,
	PART_SHADOW, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46,
	PART_EYE, 10, 21,
	PART_NONE
} ;

static Uint16 c1_head_rope0_obj[] = { 4, 5 } ;

static SWAY_HIT c1_head_rope0_hit[] = {
	{ BONE_HEAD, SHAPE_POLE, { POLE_Y, -0.013F, 0.025F, 0.1F, 0.0F, 0.195F } },
	{ 0, SHAPE_END }
} ;

static ROPE_DATA c1_head_rope0 = {
	2, BONE_HEAD, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.0673F, 0.025F, 1.2F, 0.5F,	/* len, fall, follow, damp */
	{ 0.0785F, 0.173F, 0.05F },	/* pos */
	{ -0.0F, 0.0F, 0.0007F },	/* dir */
	1.0F, 0.0F, 0.3F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c1_head_rope0_hit, c1_head_rope0_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

#include "part/hayabusa_c1_head_rope1.h"

static Uint16 c1_head_rope1_obj[] = { OBJ_SKIN, 19 } ;

static SWAY_HIT c1_head_rope1_hit[] = {
	{ BONE_CHEST, SHAPE_ROUND, { -0.23F, 0.23F, -0.1F, 0.334F, -0.13F, 0.08F } },
	{ BONE_HEAD, SHAPE_POLE, { POLE_Y, 0.0F, 0.012F, 0.1F, 0.0F, 0.195F } },
	{ 0, SHAPE_END }
} ;

static ROPE_DATA c1_head_rope1 = {
	10, BONE_HEAD, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.06F, 0.025F, 1.6F, 0.4F,	/* len, fall, follow, damp */
	{ 0.0F, 0.09F, -0.088F },	/* pos */
	{ -0.0F, 0.0F, -0.0015F },	/* dir */
	0.5F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c1_head_rope1_hit, c1_head_rope1_obj, c1_head_rope1_vtx, c1_head_rope1_ofs, c1_head_rope1_same, NULL, NULL, NULL
} ;

static Uint16 c1_chest_rope0_obj[] = { 30 } ;

static ROPE_DATA c1_chest_rope0 = {
	1, BONE_CHEST, 0, ROPE_AS_BONE,	/* num, bone, model, kind */
	0.0F, 0.0F, 0.0F, 0.0F,	/* len, fall, follow, damp */
	{ 0.0F, 0.0F, 0.0F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.1F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	NULL, c1_chest_rope0_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

static Uint16 c1_hand2_rope0_obj[] = { OBJ_ENV | 3 } ;

static ROPE_DATA c1_hand2_rope0 = {
	1, BONE_HAND2, 0, ROPE_AS_BONE,	/* num, bone, model, kind */
	0.0F, 0.0F, 0.0F, 0.0F,	/* len, fall, follow, damp */
	{ 0.0F, 0.0F, 0.0F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.1F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	NULL, c1_hand2_rope0_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

static SWAY_LIST c1_sway[] = {
	{ PART_ROPE, &c1_head_rope0 },
	{ PART_ROPE, &c1_head_rope1 },
	{ PART_ROPE, &c1_chest_rope0 },
	{ PART_ALT, &c1_hand2_rope0 },
	{ PART_END, NULL }
} ;

static Uint32 c1_part[] = {
	( Uint32 )c1_model,
	PART_MOVE, ( Uint32 )c1_sway,
	0
} ;

/* costume 2 */
static Uint8 c2_model[] = {
	PART_BONE, 0, 1, 2, 10, 11, 12, 13, 16, 17, 23, 24, 25, 26, 29, 30,
	PART_EXTRA, 5, 6, 7,
	PART_SHADOW, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47,
	PART_EYE, 9, 22,
	PART_NONE
} ;

#include "part/hayabusa_c2_chest_rope0.h"

static Uint16 c2_chest_rope0_obj[] = { OBJ_SKIN, 18 } ;

static Uint16 c2_chest_rope1_obj[] = { OBJ_SKIN, 19 } ;

static SWAY_HIT c2_chest_rope0_hit[] = {
	{ BONE_CHEST, SHAPE_ROUND, { -0.23F, 0.23F, -0.159F, 0.334F, -0.13F, 0.08F } },
	{ BONE_HEAD, SHAPE_POLE, { POLE_Y, 0.0F, 0.012F, 0.1F, 0.0F, 0.195F } },
	{ 0, SHAPE_END }
} ;

static ROPE_DATA c2_chest_rope0 = {
	6, BONE_CHEST, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.08F, 0.018F, 1.0F, 0.3F,	/* len, fall, follow, damp */
	{ -0.0321F, 0.3069F, -0.1445F },	/* pos */
	{ 0.005F, 0.0F, -0.007F },	/* dir */
	0.6F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c2_chest_rope0_hit, c2_chest_rope0_obj, c2_chest_rope0_vtx, c2_chest_rope0_ofs, c2_chest_rope0_same,
		c2_chest_rope0_norm, c2_chest_rope0_tri, NULL
} ;

static ROPE_DATA c2_chest_rope1 = {
	6, BONE_CHEST, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.09F, 0.02F, 1.2F, 0.3F,	/* len, fall, follow, damp */
	{ -0.0321F, 0.3069F, -0.1445F },	/* pos */
	{ -0.005F, 0.0F, -0.005F },	/* dir */
	0.6F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c2_chest_rope0_hit, c2_chest_rope1_obj, c2_chest_rope1_vtx, c2_chest_rope1_ofs, c2_chest_rope1_same,
		c2_chest_rope1_norm, c2_chest_rope1_tri, NULL
} ;

static Uint16 c2_chest_rope2_obj[] = { 31 } ;

static ROPE_DATA c2_chest_rope2 = {
	1, BONE_CHEST, 0, ROPE_AS_BONE,	/* num, bone, model, kind */
	0.0F, 0.0F, 0.0F, 0.0F,	/* len, fall, follow, damp */
	{ 0.0F, 0.0F, 0.0F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.1F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	NULL, c2_chest_rope2_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

static Uint16 c2_hand2_rope0_obj[] = { OBJ_ENV | 3 } ;

static ROPE_DATA c2_hand2_rope0 = {
	1, BONE_HAND2, 0, ROPE_AS_BONE,	/* num, bone, model, kind */
	0.0F, 0.0F, 0.0F, 0.0F,	/* len, fall, follow, damp */
	{ 0.0F, 0.0F, 0.0F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	0.1F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	NULL, c2_hand2_rope0_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

static SWAY_LIST c2_sway[] = {
	{ PART_ROPE, &c2_chest_rope0 },
	{ PART_ROPE, &c2_chest_rope1 },
	{ PART_ROPE, &c2_chest_rope2 },
	{ PART_ALT, &c2_hand2_rope0 },
	{ PART_END, NULL }
} ;

static Uint32 c2_part[] = {
	( Uint32 )c2_model,
	PART_MOVE, ( Uint32 )c2_sway,
	0
} ;

/* by costume */
Uint32 *part_hayabusa[] = {
	c0_part,
	c1_part,
	c2_part,
	NULL
} ;
