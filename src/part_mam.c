/* What Helena's mother is made of, by costume: the models for its bones, and the parts that swing about:
   a cloth all round the waist.
   The meshes in part/ are tools/partgen.py's. */
#include "types.h"
#include "pldraw.h"
#include "plsway.h"

/* costume 0 */
static Uint8 c0_model[] = {
	PART_BONE, 0, 1, 2, 7, 8, 9, 10, 13, 14, 20, 21, 22, 23, 26, 27,
	PART_SHADOW, 28, 29, 30, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43,
	PART_EYE, 6, 19,
	PART_NONE
} ;

#include "part/mam_c0_waist_cloth0.h"

static SWAY_HIT c0_waist_cloth0_hit[] = {
	{ BONE_CHEST, SHAPE_POLE, { POLE_Y, 0.0F, 0.0F, 0.116F, 0.0F, 0.243F } },
	{ BONE_WAIST, SHAPE_BALL, { 0.0F, 0.021F, -0.01F, 0.141F } },
	{ BONE_THIGH, SHAPE_POLE, { POLE_Z, 0.025F, -0.01F, 0.087F, -0.0F, 0.35F } },
	{ BONE_THIGH2, SHAPE_POLE, { POLE_Z, -0.025F, -0.01F, 0.087F, -0.0F, 0.35F } },
	{ BONE_SHIN, SHAPE_POLE, { POLE_Z, 0.02F, -0.005F, 0.095F, -0.45F } },
	{ BONE_SHIN2, SHAPE_POLE, { POLE_Z, -0.02F, -0.005F, 0.095F, -0.45F } },
	{ 0, SHAPE_END }
} ;

static CLOTH_DATA c0_waist_cloth0 = {
	FALSE, BONE_WAIST, TRUE, 31, 12, 8, MID_HALF, 0,	/* open, bone, disp, model, col_num, row_num, mid, flag */
	0.119F, 0.02F, 1.1F, 0.5F,	/* len, fall, follow, damp */
	0.02F, 0.03F, 0.6F, 0.0F, 1.0F, 0.05F,	/* out, down, dir_rate, bend, wind, push_max */
	{ 0.2F, 0.21F, 0.22F, 0.23F, 0.24F, 0.3F, 0.3F, 0.3F, 0.3F, 0.3F, 0.3F, 0.3F },	/* wide */
	ANG_ALL_BY_POS,
	COL_ALL_DEFAULT,
	c0_waist_cloth0_pos, c0_waist_cloth0_ofs, c0_waist_cloth0_hit,
	NULL, NULL, NULL, NULL
} ;

static SWAY_SPHERE c0_sphere[] = {
	{ 31, 8, { 0.0F, 0.074F, 0.0F, 1.1F } },
	{ 31, 40, { 0.0F, 0.074F, 0.0F, 1.1F } },
	{ 31, 3720, { 0.0F, 0.074F, 0.0F, 0.45F } },
	{ OBJ_END }
} ;

static SWAY_LIST c0_sway[] = {
	{ PART_CLOTH, &c0_waist_cloth0 },
	{ PART_SPHERE, c0_sphere },
	{ PART_END, NULL }
} ;

static Uint32 c0_part[] = {
	( Uint32 )c0_model,
	PART_MOVE, ( Uint32 )c0_sway,
	0
} ;

/* by costume */
Uint32 *part_mam[] = {
	c0_part,
	NULL
} ;
