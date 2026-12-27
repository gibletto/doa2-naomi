/* What Tina is made of, by costume: the models for its bones, and the parts that swing about:
   nine ropes on each forearm in the first, cloths in the others, and a thing thrown in a storyboard.
   The meshes in part/ are tools/partgen.py's. */
#include "types.h"
#include "screen.h"
#include "pldraw.h"
#include "plsway.h"

/* costume 0 */
static Uint8 c0_model[] = {
	PART_BONE, 0, 1, 2, 6, 7, 8, 9, 12, 13, 18, 19, 20, 21, 24, 25,
	PART_SHADOW, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41,
	PART_EYE, 5, 17,
	PART_NONE
} ;

#include "part/tina_c0_forearm_rope0.h"

static Uint16 c0_forearm_rope0_obj[] = { OBJ_SKIN_PART, 7 } ;

static Uint16 c0_forearm2_rope0_obj[] = { OBJ_SKIN_PART, 19 } ;

static SWAY_HIT c0_forearm_rope0_hit[] = {
	{ BONE_FOREARM, SHAPE_POLE, { POLE_Z, 0.025F, 0.0F, 0.055F, -0.36F, 0.04F } },
	{ 0, SHAPE_END }
} ;

static SWAY_HIT c0_forearm2_rope0_hit[] = {
	{ BONE_FOREARM2, SHAPE_POLE, { POLE_Z, -0.025F, 0.0F, 0.055F, -0.36F, 0.04F } },
	{ 0, SHAPE_END }
} ;

static ROPE_DATA c0_forearm_rope0 = {
	4, BONE_FOREARM, 0, ROPE_TURN_YZ,	/* num, bone, model, kind */
	0.06F, 0.015F, 2.14F, 0.5F,	/* len, fall, follow, damp */
	{ -0.0281585F, 0.007329F, -0.02005F },	/* pos */
	{ 0.0F, 0.001F, 0.004F },	/* dir */
	0.7F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_forearm_rope0_hit, c0_forearm_rope0_obj, c0_forearm_rope0_vtx, c0_forearm_rope0_ofs, NULL, NULL, NULL, NULL
} ;

static ROPE_DATA c0_forearm_rope1 = {
	4, BONE_FOREARM, 0, ROPE_TURN_YZ,	/* num, bone, model, kind */
	0.06F, 0.0152F, 2.035F, 0.5F,	/* len, fall, follow, damp */
	{ -0.031347F, 0.008324F, -0.040049997F },	/* pos */
	{ 0.0F, 0.0F, 0.0029999996F },	/* dir */
	0.7F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_forearm_rope0_hit, c0_forearm_rope0_obj, c0_forearm_rope1_vtx, c0_forearm_rope1_ofs, NULL, NULL, NULL, NULL
} ;

static ROPE_DATA c0_forearm_rope2 = {
	4, BONE_FOREARM, 0, ROPE_TURN_YZ,	/* num, bone, model, kind */
	0.06F, 0.015399999F, 1.9299999F, 0.5F,	/* len, fall, follow, damp */
	{ -0.0334405F, 0.010324F, -0.0600495F },	/* pos */
	{ 0.0F, -0.001F, 0.002F },	/* dir */
	0.7F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_forearm_rope0_hit, c0_forearm_rope0_obj, c0_forearm_rope2_vtx, c0_forearm_rope2_ofs, NULL, NULL, NULL, NULL
} ;

static ROPE_DATA c0_forearm_rope3 = {
	4, BONE_FOREARM, 0, ROPE_TURN_YZ,	/* num, bone, model, kind */
	0.06F, 0.0152F, 1.825F, 0.5F,	/* len, fall, follow, damp */
	{ -0.0322535F, 0.012824F, -0.080049493F },	/* pos */
	{ 0.0F, 0.0F, 0.0009999997F },	/* dir */
	0.7F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_forearm_rope0_hit, c0_forearm_rope0_obj, c0_forearm_rope3_vtx, c0_forearm_rope3_ofs, NULL, NULL, NULL, NULL
} ;

static ROPE_DATA c0_forearm_rope4 = {
	4, BONE_FOREARM, 0, ROPE_TURN_YZ,	/* num, bone, model, kind */
	0.06F, 0.015F, 1.72F, 0.5F,	/* len, fall, follow, damp */
	{ -0.029846998F, 0.014324F, -0.099643492F },	/* pos */
	{ 0.0F, 0.001F, 0.0F },	/* dir */
	0.7F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_forearm_rope0_hit, c0_forearm_rope0_obj, c0_forearm_rope4_vtx, c0_forearm_rope4_ofs, NULL, NULL, NULL, NULL
} ;

static ROPE_DATA c0_forearm_rope5 = {
	4, BONE_FOREARM, 0, ROPE_TURN_YZ,	/* num, bone, model, kind */
	0.06F, 0.0152F, 1.615F, 0.5F,	/* len, fall, follow, damp */
	{ -0.025791F, 0.015324F, -0.120049991F },	/* pos */
	{ 0.0F, 0.0F, -0.001F },	/* dir */
	0.7F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_forearm_rope0_hit, c0_forearm_rope0_obj, c0_forearm_rope5_vtx, c0_forearm_rope5_ofs, NULL, NULL, NULL, NULL
} ;

static ROPE_DATA c0_forearm_rope6 = {
	4, BONE_FOREARM, 0, ROPE_TURN_YZ,	/* num, bone, model, kind */
	0.06F, 0.015399999F, 1.5099999F, 0.5F,	/* len, fall, follow, damp */
	{ -0.0196005F, 0.016841F, -0.14004998F },	/* pos */
	{ 0.0F, -0.001F, -0.002F },	/* dir */
	0.7F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_forearm_rope0_hit, c0_forearm_rope0_obj, c0_forearm_rope6_vtx, c0_forearm_rope6_ofs, NULL, NULL, NULL, NULL
} ;

static ROPE_DATA c0_forearm_rope7 = {
	4, BONE_FOREARM, 0, ROPE_TURN_YZ,	/* num, bone, model, kind */
	0.06F, 0.0152F, 1.4049999F, 0.5F,	/* len, fall, follow, damp */
	{ -0.011787F, 0.015824F, -0.16005F },	/* pos */
	{ 0.0F, 0.0F, -0.003F },	/* dir */
	0.7F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_forearm_rope0_hit, c0_forearm_rope0_obj, c0_forearm_rope7_vtx, c0_forearm_rope7_ofs, NULL, NULL, NULL, NULL
} ;

static ROPE_DATA c0_forearm_rope8 = {
	4, BONE_FOREARM, 0, ROPE_TURN_YZ,	/* num, bone, model, kind */
	0.06F, 0.015F, 1.3F, 0.5F,	/* len, fall, follow, damp */
	{ -0.006854F, 0.016324F, -0.18005F },	/* pos */
	{ 0.0F, 0.001F, -0.004F },	/* dir */
	0.7F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_forearm_rope0_hit, c0_forearm_rope0_obj, c0_forearm_rope8_vtx, c0_forearm_rope8_ofs, NULL, NULL, NULL, NULL
} ;

static ROPE_DATA c0_forearm2_rope0 = {
	4, BONE_FOREARM2, 0, ROPE_TURN_YZ,	/* num, bone, model, kind */
	0.06F, 0.015F, 2.14F, 0.5F,	/* len, fall, follow, damp */
	{ 0.0281585F, 0.007329F, -0.02005F },	/* pos */
	{ 0.0F, 0.001F, 0.004F },	/* dir */
	0.7F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_forearm2_rope0_hit, c0_forearm2_rope0_obj, c0_forearm2_rope0_vtx, c0_forearm2_rope0_ofs, NULL, NULL, NULL, NULL
} ;

static ROPE_DATA c0_forearm2_rope1 = {
	4, BONE_FOREARM2, 0, ROPE_TURN_YZ,	/* num, bone, model, kind */
	0.06F, 0.0152F, 2.035F, 0.5F,	/* len, fall, follow, damp */
	{ 0.031347F, 0.008324F, -0.040049997F },	/* pos */
	{ 0.0F, 0.0F, 0.0029999996F },	/* dir */
	0.7F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_forearm2_rope0_hit, c0_forearm2_rope0_obj, c0_forearm2_rope1_vtx, c0_forearm2_rope1_ofs, NULL, NULL, NULL, NULL
} ;

static ROPE_DATA c0_forearm2_rope2 = {
	4, BONE_FOREARM2, 0, ROPE_TURN_YZ,	/* num, bone, model, kind */
	0.06F, 0.015399999F, 1.9299999F, 0.5F,	/* len, fall, follow, damp */
	{ 0.0334405F, 0.010324F, -0.0600495F },	/* pos */
	{ 0.0F, -0.001F, 0.002F },	/* dir */
	0.7F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_forearm2_rope0_hit, c0_forearm2_rope0_obj, c0_forearm2_rope2_vtx, c0_forearm2_rope2_ofs, NULL, NULL, NULL, NULL
} ;

static ROPE_DATA c0_forearm2_rope3 = {
	4, BONE_FOREARM2, 0, ROPE_TURN_YZ,	/* num, bone, model, kind */
	0.06F, 0.0152F, 1.825F, 0.5F,	/* len, fall, follow, damp */
	{ 0.0322535F, 0.012824F, -0.080049493F },	/* pos */
	{ 0.0F, 0.0F, 0.0009999997F },	/* dir */
	0.7F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_forearm2_rope0_hit, c0_forearm2_rope0_obj, c0_forearm2_rope3_vtx, c0_forearm2_rope3_ofs, NULL, NULL, NULL, NULL
} ;

static ROPE_DATA c0_forearm2_rope4 = {
	4, BONE_FOREARM2, 0, ROPE_TURN_YZ,	/* num, bone, model, kind */
	0.06F, 0.015F, 1.72F, 0.5F,	/* len, fall, follow, damp */
	{ 0.029846998F, 0.014324F, -0.099643492F },	/* pos */
	{ 0.0F, 0.001F, 0.0F },	/* dir */
	0.7F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_forearm2_rope0_hit, c0_forearm2_rope0_obj, c0_forearm2_rope4_vtx, c0_forearm2_rope4_ofs, NULL, NULL, NULL, NULL
} ;

static ROPE_DATA c0_forearm2_rope5 = {
	4, BONE_FOREARM2, 0, ROPE_TURN_YZ,	/* num, bone, model, kind */
	0.06F, 0.0152F, 1.615F, 0.5F,	/* len, fall, follow, damp */
	{ 0.025791F, 0.015324F, -0.120049991F },	/* pos */
	{ 0.0F, 0.0F, -0.001F },	/* dir */
	0.7F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_forearm2_rope0_hit, c0_forearm2_rope0_obj, c0_forearm2_rope5_vtx, c0_forearm2_rope5_ofs, NULL, NULL, NULL, NULL
} ;

static ROPE_DATA c0_forearm2_rope6 = {
	4, BONE_FOREARM2, 0, ROPE_TURN_YZ,	/* num, bone, model, kind */
	0.06F, 0.015399999F, 1.5099999F, 0.5F,	/* len, fall, follow, damp */
	{ 0.0196005F, 0.016841F, -0.14004998F },	/* pos */
	{ 0.0F, -0.001F, -0.002F },	/* dir */
	0.7F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_forearm2_rope0_hit, c0_forearm2_rope0_obj, c0_forearm2_rope6_vtx, c0_forearm2_rope6_ofs, NULL, NULL, NULL, NULL
} ;

static ROPE_DATA c0_forearm2_rope7 = {
	4, BONE_FOREARM2, 0, ROPE_TURN_YZ,	/* num, bone, model, kind */
	0.06F, 0.0152F, 1.4049999F, 0.5F,	/* len, fall, follow, damp */
	{ 0.011787F, 0.015824F, -0.16005F },	/* pos */
	{ 0.0F, 0.0F, -0.003F },	/* dir */
	0.7F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_forearm2_rope0_hit, c0_forearm2_rope0_obj, c0_forearm2_rope7_vtx, c0_forearm2_rope7_ofs, NULL, NULL, NULL, NULL
} ;

static ROPE_DATA c0_forearm2_rope8 = {
	4, BONE_FOREARM2, 0, ROPE_TURN_YZ,	/* num, bone, model, kind */
	0.06F, 0.015F, 1.3F, 0.5F,	/* len, fall, follow, damp */
	{ 0.006854F, 0.016324F, -0.18005F },	/* pos */
	{ 0.0F, 0.001F, -0.004F },	/* dir */
	0.7F, 0.0F, 1.0F, 0.05F,	/* dir_rate, bend, wind, push_max */
	0,	/* ofs */
	c0_forearm2_rope0_hit, c0_forearm2_rope0_obj, c0_forearm2_rope8_vtx, c0_forearm2_rope8_ofs, NULL, NULL, NULL, NULL
} ;

static DEMO_DATA c0_demo0 = {
	SCENE_WARP2, BONE_HAND2,	/* scene, bone */
	{ -0.047F, -0.006F, -0.027F },	/* pos */
	{ 0x7C71, 0xEFA4, 0x038E },	/* ang */
	145, 146,	/* obj, obj2 */
	170, 228,	/* hold_time, throw_time */
	{ 0.0F, 2.4F, 0.0F },	/* to */
	0.009F, 35	/* fall, time */
} ;

static SWAY_SPHERE c0_sphere[] = {
	{ 7, 8, { 0.004F, 0.0F, -0.122F, 0.36F } },
	{ 7, 6664, { 0.004F, 0.0F, -0.122F, 0.36F } },
	{ 19, 8, { -0.004F, 0.0F, -0.122F, 0.36F } },
	{ 19, 6640, { -0.004F, 0.0F, -0.122F, 0.36F } },
	{ OBJ_END }
} ;

#include "part/tina_c0_still.h"

static SWAY_LIST c0_sway[] = {
	{ PART_ROPE, &c0_forearm_rope0 },
	{ PART_ROPE, &c0_forearm_rope1 },
	{ PART_ROPE, &c0_forearm_rope2 },
	{ PART_ROPE, &c0_forearm_rope3 },
	{ PART_ROPE, &c0_forearm_rope4 },
	{ PART_ROPE, &c0_forearm_rope5 },
	{ PART_ROPE, &c0_forearm_rope6 },
	{ PART_ROPE, &c0_forearm_rope7 },
	{ PART_ROPE, &c0_forearm_rope8 },
	{ PART_ROPE, &c0_forearm2_rope0 },
	{ PART_ROPE, &c0_forearm2_rope1 },
	{ PART_ROPE, &c0_forearm2_rope2 },
	{ PART_ROPE, &c0_forearm2_rope3 },
	{ PART_ROPE, &c0_forearm2_rope4 },
	{ PART_ROPE, &c0_forearm2_rope5 },
	{ PART_ROPE, &c0_forearm2_rope6 },
	{ PART_ROPE, &c0_forearm2_rope7 },
	{ PART_ROPE, &c0_forearm2_rope8 },
	{ PART_DEMO, &c0_demo0 },
	{ PART_SPHERE, c0_sphere },
	{ PART_VTX, c0_still },
	{ PART_END, NULL }
} ;

static Uint32 c0_part[] = {
	( Uint32 )c0_model,
	PART_MOVE, ( Uint32 )c0_sway,
	0
} ;

/* costume 1 */
static Uint8 c1_model[] = {
	PART_BONE, 0, 1, 2, 7, 8, 9, 10, 13, 14, 20, 21, 22, 23, 26, 27,
	PART_SHADOW, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43,
	PART_EYE, 6, 19,
	PART_NONE
} ;

#include "part/tina_c1_chest_cloth0.h"

static SWAY_HIT c1_chest_cloth0_hit[] = {
	{ BONE_CHEST, SHAPE_OVAL, { 0.0F, 0.201F, 0.014F, 0.144F, 0.303F, 0.119F } },
	{ BONE_WAIST, SHAPE_OVAL, { 0.0F, 0.021F, -0.005F, 0.178F, 0.193F, 0.132F } },
	{ 0, SHAPE_END }
} ;

static CLOTH_DATA c1_chest_cloth0 = {
	TRUE, BONE_CHEST, FALSE, 0, 12, 3, MID_HALF, 0,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.06F, 0.015F, 0.6F, 0.45F,	/* len, fall, follow, damp */
	0.0F, 0.02F, 0.8F, 0.0F, 0.6F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.06F, 0.062F, 0.064F },	/* wide */
	ANG_ALL_BY_POS,
	{ 0.061887F, 0.0626F, 0.062209F, 0.063849F, 0.063201F, 0.063655F, 0.063655F, 0.063201F, 0.063849F, 0.062209F,
		0.0626F, 0.061887F, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT, COL_DEFAULT },	/* col_len */
	c1_chest_cloth0_pos, c1_chest_cloth0_ofs, c1_chest_cloth0_hit,
	NULL, NULL, NULL, NULL
} ;

static DEMO_DATA c1_demo0 = {
	SCENE_WARP2, BONE_HAND2,	/* scene, bone */
	{ -0.047F, -0.006F, -0.027F },	/* pos */
	{ 0x7C71, 0xEFA4, 0x038E },	/* ang */
	145, 146,	/* obj, obj2 */
	170, 228,	/* hold_time, throw_time */
	{ 0.0F, 2.4F, 0.0F },	/* to */
	0.009F, 35	/* fall, time */
} ;

static SWAY_SPHERE c1_sphere[] = {
	{ 0, 8, { 0.0F, 0.132F, 0.007F, 0.35F } },
	{ 0, 16328, { 0.0F, 0.132F, 0.007F, 0.35F } },
	{ OBJ_END }
} ;

static SWAY_LIST c1_sway[] = {
	{ PART_CLOTH, &c1_chest_cloth0 },
	{ PART_DEMO, &c1_demo0 },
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
	PART_BONE, 0, 1, 2, 7, 8, 9, 10, 13, 14, 20, 21, 22, 23, 26, 27,
	PART_SHADOW, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43,
	PART_EYE, 6, 19,
	PART_NONE
} ;

#include "part/tina_c2_chest_cloth0.h"

/* the second forearm's pole ends at -0.03, the first's at 0.03: Tecmo's slip, it seems, as only x is mirrored */
static SWAY_HIT c2_chest_cloth0_hit[] = {
	{ BONE_FOREARM, SHAPE_POLE, { POLE_Z, -0.05F, 0.0F, 0.1F, -0.165F, 0.03F } },
	{ BONE_FOREARM2, SHAPE_POLE, { POLE_Z, 0.05F, 0.0F, 0.1F, -0.165F, -0.03F } },
	{ BONE_CHEST, SHAPE_OVAL, { 0.0F, 0.218F, 0.031F, 0.175F, 0.409F, 0.133F } },
	{ BONE_WAIST, SHAPE_OVAL, { 0.0F, -0.02F, -0.008F, 0.194F, 0.257F, 0.153F } },
	{ BONE_THIGH, SHAPE_POLE, { POLE_Z, 0.02F, -0.002F, 0.115F, -0.025F, 0.34F } },
	{ BONE_THIGH2, SHAPE_POLE, { POLE_Z, -0.02F, -0.002F, 0.115F, -0.025F, 0.34F } },
	{ 0, SHAPE_END }
} ;

static CLOTH_DATA c2_chest_cloth0 = {
	TRUE, BONE_CHEST, FALSE, 0, 11, 6, MID_HALF, CLOTH_HIT_END,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.129F, 0.02F, 1.0F, 0.2F,	/* len, fall, follow, damp */
	0.01F, 0.03F, 0.9F, 0.1F, 1.0F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.1F, 0.11F, 0.12F, 0.13F, 0.14F, 0.15F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F, 0.1F },	/* wide */
	ANG_ALL_BY_POS,
	COL_ALL_DEFAULT,
	c2_chest_cloth0_pos, c2_chest_cloth0_ofs, c2_chest_cloth0_hit,
	c2_chest_cloth0_norm, c2_chest_cloth0_tri, NULL, NULL
} ;

#include "part/tina_c2_waist_cloth0.h"

static SWAY_HIT c2_waist_cloth0_hit[] = {
	{ BONE_CHEST, SHAPE_POLE, { POLE_Y, 0.0F, 0.0F, 0.116F, 0.0F, 0.243F } },
	{ BONE_WAIST, SHAPE_OVAL, { 0.0F, 0.013F, -0.009F, 0.157F, 0.156F, 0.113F } },
	{ BONE_THIGH, SHAPE_POLE, { POLE_Z, 0.025F, -0.016F, 0.088F, -0.005F, 0.45F } },
	{ BONE_THIGH2, SHAPE_POLE, { POLE_Z, -0.025F, -0.016F, 0.088F, -0.005F, 0.45F } },
	{ 0, SHAPE_END }
} ;

static CLOTH_DATA c2_waist_cloth0 = {
	FALSE, BONE_WAIST, FALSE, 2, 14, 4, MID_HALF, 0,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.057F, 0.012F, 0.5F, 0.0F,	/* len, fall, follow, damp */
	-0.03F, 0.05F, 0.6F, 0.0F, 1.0F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.05F, 0.06F, 0.07F, 0.08F },	/* wide */
	ANG_ALL_BY_POS,
	{ 0.052597F, 0.052682F, 0.052703F, 0.052227F, 0.050645F, 0.047576F, 0.046757F, 0.047573F, 0.050645F, 0.052225F,
		0.052706F, 0.052682F, 0.052597F, 0.052114F, COL_DEFAULT, COL_DEFAULT },	/* col_len */
	c2_waist_cloth0_pos, c2_waist_cloth0_ofs, c2_waist_cloth0_hit,
	NULL, NULL, NULL, NULL
} ;

static DEMO_DATA c2_demo0 = {
	SCENE_WARP2, BONE_HAND2,	/* scene, bone */
	{ -0.047F, -0.006F, -0.027F },	/* pos */
	{ 0x7C71, 0xEFA4, 0x038E },	/* ang */
	145, 146,	/* obj, obj2 */
	170, 228,	/* hold_time, throw_time */
	{ 0.0F, 2.4F, 0.0F },	/* to */
	0.009F, 35	/* fall, time */
} ;

static SWAY_SPHERE c2_sphere[] = {
	{ 2, 8, { 0.0F, 0.11F, 0.0F, 0.37F } },
	{ 2, 12112, { 0.0F, 0.11F, 0.0F, 0.37F } },
	{ 0, 8, { 0.0F, 0.096F, 0.0F, 1.0F } },
	{ 0, 11672, { 0.0F, 0.096F, 0.0F, 1.0F } },
	{ OBJ_END }
} ;

static SWAY_LIST c2_sway[] = {
	{ PART_CLOTH, &c2_chest_cloth0 },
	{ PART_CLOTH, &c2_waist_cloth0 },
	{ PART_DEMO, &c2_demo0 },
	{ PART_SPHERE, c2_sphere },
	{ PART_END, NULL }
} ;

static Uint32 c2_part[] = {
	( Uint32 )c2_model,
	PART_MOVE, ( Uint32 )c2_sway,
	0
} ;

/* by costume */
Uint32 *part_tina[] = {
	c0_part,
	c1_part,
	c2_part,
	NULL
} ;
