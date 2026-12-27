/* What Zack is made of, by costume: the models for its bones, and the parts that swing about:
   in the second a cloth on the head, in the third a rope there and one on the chest; and
   things held, one of them thrown in a storyboard.
   The meshes in part/ are tools/partgen.py's. */
#include "types.h"
#include "stg_id.h"
#include "screen.h"
#include "pldraw.h"
#include "plsway.h"

/* costume 1 */
static Uint8 c1_model[] = {
	PART_BONE, 1, 2, 3, 7, 8, 9, 10, 13, 14, 20, 21, 22, 23, 26, 27,
	PART_SHADOW, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43,
	PART_NONE
} ;

static SWAY_HIT c1_old_hit[] = {
	{ 0, SHAPE_END }
} ;

static Uint16 c1_old_obj[] = { 0 } ;

static ROPE_DATA c1_old_rope = {
	1, BONE_WAIST, 0, ROPE_AS_BONE,	/* num, bone, model, kind */
	0.1F, 0.01F, 1.0F, 0.0F,	/* len, fall, follow, damp */
	{ 0.086F, 0.015F, 0.082F },	/* pos */
	{ 0.0F, 0.0F, 0.0F },	/* dir */
	1.0F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c1_old_hit, c1_old_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

#include "part/zack_c1_head_cloth0.h"

static SWAY_HIT c1_head_cloth0_hit[] = {
	{ BONE_HEAD, SHAPE_POLE, { POLE_Y, 0.0F, 0.023F, 0.096F, -0.083F, 0.177F } },
	{ 0, SHAPE_END }
} ;

static CLOTH_DATA c1_head_cloth0 = {
	TRUE, BONE_HEAD, TRUE, 15, 9, 3, MID_HALF, CLOTH_X,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.035F, 0.01F, 0.7F, 0.6F,	/* len, fall, follow, damp */
	0.07F, 0.0F, 0.8F, 0.0F, 1.0F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.1F, 0.15F, 0.2F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F },	/* wide */
	{ 0x2000, 0x271C, 0x3777, 0x4000, 0x5555, 0x6E38, 0x78E3, -0x7C71, -0x71C7, ANG_BY_POS, ANG_BY_POS, ANG_BY_POS,
		ANG_BY_POS, ANG_BY_POS, ANG_BY_POS, ANG_BY_POS },	/* ang */
	{ 0.040106F, 0.0402F, 0.03819F, 0.03628F, 0.034466F, 0.032743F, 0.031106F, 0.02955F, 0.029005F, COL_DEFAULT,
		COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT },	/* col_len */
	c1_head_cloth0_pos, c1_head_cloth0_ofs, c1_head_cloth0_hit,
	NULL, NULL, NULL, NULL
} ;

static HOLD_DATA c1_hold0 = {
	43, STG_MIYAMA2, 2, BONE_FOOT2,	/* obj, stg, shine, bone */
	{ 0.496F, -0.127F, 0.056F },	/* pos */
	{ 0, 0x4000, 0 }	/* ang */
} ;

static DEMO_DATA c1_demo0 = {
	SCENE_WARP, BONE_HAND2,	/* scene, bone */
	{ -0.068F, -0.008F, -0.012F },	/* pos */
	{ 0x7BBB, 0xF6C1, 0xF49F },	/* ang */
	145, 146,	/* obj, obj2 */
	235, 292,	/* hold_time, throw_time */
	{ 0.0F, 2.4F, 0.0F },	/* to */
	0.009F, 35	/* fall, time */
} ;

static SWAY_SPHERE c1_sphere[] = {
	{ 15, 8, { -0.0F, 0.22F, 0.016F, 0.225F } },
	{ 15, 40, { -0.0F, 0.22F, 0.016F, 0.225F } },
	{ OBJ_END }
} ;

static SWAY_LIST c1_sway[] = {
	{ PART_CLOTH, &c1_head_cloth0 },
	{ PART_HOLD, &c1_hold0 },
	{ PART_DEMO, &c1_demo0 },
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
	PART_BONE, 0, 1, 2, 6, 7, 8, 9, 12, 13, 18, 19, 20, 21, 24, 25,
	PART_SHADOW, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41,
	PART_NONE
} ;

static HOLD_DATA c0_hold0 = {
	43, STG_MIYAMA2, 2, BONE_FOOT2,	/* obj, stg, shine, bone */
	{ 0.496F, -0.127F, 0.056F },	/* pos */
	{ 0, 0x4000, 0 }	/* ang */
} ;

static DEMO_DATA c0_demo0 = {
	SCENE_WARP, BONE_HAND2,	/* scene, bone */
	{ -0.068F, -0.008F, -0.012F },	/* pos */
	{ 0x7BBB, 0xF6C1, 0xF49F },	/* ang */
	145, 146,	/* obj, obj2 */
	235, 292,	/* hold_time, throw_time */
	{ 0.0F, 2.4F, 0.0F },	/* to */
	0.009F, 35	/* fall, time */
} ;

static SWAY_LIST c0_sway[] = {
	{ PART_HOLD, &c0_hold0 },
	{ PART_DEMO, &c0_demo0 },
	{ PART_END, NULL }
} ;

static Uint32 c0_part[] = {
	( Uint32 )c0_model,
	PART_MOVE, ( Uint32 )c0_sway,
	0
} ;

/* costume 2 */
static Uint8 c2_model[] = {
	PART_BONE, 2, 4, 5, 10, 11, 12, 13, 16, 17, 22, 23, 24, 25, 28, 29,
	PART_SHADOW, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45,
	PART_NONE
} ;

#include "part/zack_c2_head_rope0.h"

static Uint16 c2_head_rope0_obj[] = { OBJ_SKIN_PART, 4 } ;

static SWAY_HIT c2_head_rope0_hit[] = {
	{ BONE_HEAD, SHAPE_POLE, { POLE_Y, 0.0F, 0.039F, 0.105F, -0.083F, 0.21F } },
	{ 0, SHAPE_END }
} ;

static ROPE_DATA c2_head_rope0 = {
	5, BONE_HEAD, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.05F, 0.025F, 1.8F, 0.6F,	/* len, fall, follow, damp */
	{ 0.0F, 0.2597F, 0.1132F },	/* pos */
	{ 0.0F, 0.05F, 0.012F },	/* dir */
	0.85F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c2_head_rope0_hit, c2_head_rope0_obj, c2_head_rope0_vtx, c2_head_rope0_ofs, c2_head_rope0_same,
		c2_head_rope0_norm, c2_head_rope0_tri, c2_head_rope0_nsame
} ;

static Uint16 c2_chest_rope0_obj[] = { 3 } ;

static SWAY_HIT c2_chest_rope0_hit[] = {
	{ BONE_CHEST, SHAPE_POLE, { POLE_Y, 0.0F, 0.0F, 0.12F, -0.05F, 0.3F } },
	{ 0, SHAPE_END }
} ;

static ROPE_DATA c2_chest_rope0 = {
	1, BONE_CHEST, 0, ROPE_TURN_XZ,	/* num, bone, model, kind */
	0.02F, 0.025F, 1.2F, 0.3F,	/* len, fall, follow, damp */
	{ 0.0F, 0.2911F, -0.1145F },	/* pos */
	{ -0.0F, 0.0F, -0.015F },	/* dir */
	0.7F, 0.0F, 0.1F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c2_chest_rope0_hit, c2_chest_rope0_obj, NULL, NULL, NULL, NULL, NULL, NULL
} ;

static Uint16 c2_trail = 6 ;

static HOLD_DATA c2_hold0 = {
	43, STG_MIYAMA2, 2, BONE_FOOT2,	/* obj, stg, shine, bone */
	{ 0.496F, -0.127F, 0.056F },	/* pos */
	{ 0, 0x4000, 0 }	/* ang */
} ;

static DEMO_DATA c2_demo0 = {
	SCENE_WARP, BONE_HAND2,	/* scene, bone */
	{ -0.068F, -0.008F, -0.012F },	/* pos */
	{ 0x7BBB, 0xF6C1, 0xF49F },	/* ang */
	145, 146,	/* obj, obj2 */
	235, 292,	/* hold_time, throw_time */
	{ 0.0F, 2.4F, 0.0F },	/* to */
	0.009F, 35	/* fall, time */
} ;

static SWAY_SPHERE c2_sphere[] = {
	{ 4, 8, { 0.0F, 0.274F, 0.126F, 0.25F } },
	{ OBJ_END }
} ;

static SWAY_LIST c2_sway[] = {
	{ PART_ROPE, &c2_head_rope0 },
	{ PART_ROPE, &c2_chest_rope0 },
	{ PART_TRAIL, &c2_trail },
	{ PART_HOLD, &c2_hold0 },
	{ PART_DEMO, &c2_demo0 },
	{ PART_SPHERE, c2_sphere },
	{ PART_END, NULL }
} ;

static SHINE_TBL c2_shine = {
	0,
	{
		{ 0.5F, 0.0F, 0.3F },
		{ 1.0F, 1.0F, 1.0F }
	}
} ;

static Uint32 c2_part[] = {
	( Uint32 )c2_model,
	PART_MOVE, ( Uint32 )c2_sway,
	PART_SHINE, ( Uint32 )&c2_shine,
	0
} ;

/* by costume */
Uint32 *part_zack[] = {
	c0_part,
	c1_part,
	c2_part,
	NULL
} ;
