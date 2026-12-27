/* What the camera uses by move, stage and win pose: the reactions that a view beside the player suits, the
   lines a view must not cross on some stages, the moves that turn the pair about, the entrances' clips,
   the paths, and the views of the win poses. */

#include "types.h"
#include "chr_id.h"
#include "movedata.h"
#include "throwmove.h"
#include "tagmove.h"
#include "posemove.h"
#include "winpose.h"
#include "line.h"
#include "camwork.h"

/* what the player who is hit is put in: four reactions, and those at a wall (movetbl.c's wall_react and, with
   the head down, MOVE_WALL_HEAD and MOVE_WALL_HEAD_BACK) */
Sint32 cam_wall_react[] = {
	MOVE_FLOWN,
	MOVE_FLOWN + 1,
	MOVE_FLOWN + 2,
	MOVE_FLOWN_END,
	MOVE_WALL_MID,
	MOVE_WALL_MID_BACK,
	MOVE_WALL_HIGH,
	MOVE_WALL_HIGH_BACK,
	MOVE_WALL_HEAD,
	MOVE_WALL_HEAD_BACK,
	MOVE_NONE
} ;

static FLOOR_LINE white_storm_line[] = {
	{ { -15.9F, -8.0F }, { -18.9F, -7.6F }, 0 },
	{ { 1.0F, -16.7F }, { 0.2F, -20.0F }, 0 },
	{ { 16.5F, -8.8F }, { 20.0F, -7.9F }, 0 },
	{ { 16.7F, -0.9F }, { 19.8F, -0.7F }, 0 }
} ;

static FLOOR_LINE firefly_line[] = {
	{ { 27.8F, 2.55F }, { 24.2F, 2.73F }, 0 },
	{ { 24.2F, 2.73F }, { 24.0F, -1.4F }, 0 },
	{ { 24.0F, -1.4F }, { 27.3F, -1.53F }, 0 },
	{ { 31.2F, -21.6F }, { 23.1F, -21.2F }, 0 },
	{ { 23.1F, -21.2F }, { 23.0F, -25.3F }, 0 },
	{ { 27.0F, -5.48F }, { 29.5F, -4.3F }, 0 }
} ;

static FLOOR_LINE blue_cave_line[] = {
	{ { 15.35F, -18.73F }, { 13.9F, -13.94F }, 0 },
	{ { 13.9F, -13.94F }, { 14.15F, -11.72F }, 0 },
	{ { 14.15F, -11.72F }, { 15.28F, -10.27F }, 0 },
	{ { 15.28F, -10.27F }, { 20.51F, -11.06F }, 0 },
	{ { 22.98F, 4.61F }, { 24.78F, 6.27F }, 0 },
	{ { 8.03F, 19.29F }, { 10.8F, 21.82F }, 0 },
	{ { -23.42F, 12.88F }, { -24.42F, 13.84F }, 0 },
	{ { -27.38F, -7.71F }, { -24.14F, -7.59F }, 0 },
	{ { -24.14F, -7.59F }, { -19.9F, -8.29F }, 0 },
	{ { -19.9F, -8.29F }, { -18.16F, -10.0F }, 0 },
	{ { -18.16F, -10.0F }, { -17.97F, -11.91F }, 0 },
	{ { -17.97F, -11.91F }, { -20.43F, -15.18F }, 0 },
	{ { -17.69F, -21.8F }, { -14.09F, -20.32F }, 0 },
	{ { -5.7F, -19.98F }, { -5.1F, -22.23F }, 0 }
} ;

static FLOOR_LINE water_fall_line[] = {
	{ { 2.52F, 7.09F }, { 6.3F, 9.44F }, 0 },
	{ { -0.44F, 9.56F }, { 1.47F, 10.8F }, 0 },
	{ { -11.7F, 10.3F }, { -13.9F, 10.8F }, 0 }
} ;

static FLOOR_LINE dragon_hills_line[] = {
	{ { 7.26F, -0.6F }, { 10.1F, -3.97F }, 0 },
	{ { -19.05F, -5.27F }, { -20.93F, -6.84F }, 1 },
	{ { -5.89F, 6.76F }, { -4.3F, 3.82F }, 2 },
	{ { 8.28F, 12.81F }, { 11.17F, 15.7F }, 2 }
} ;

FLOOR_LINE_TBL stg_line[] = {
	{ white_storm_line, 4, 0 },		/* STG_WHITE_STORM */
	{ firefly_line, 6, 0 },			/* STG_FIREFLY */
	{ NULL, 0, 0 },					/* STG_DANGER_ZONE2 */
	{ blue_cave_line, 14, 0 },		/* STG_BLUE_CAVE */
	{ NULL, 0, 0 },					/* STG_OPERA3 */
	{ NULL, 0, 0 },					/* STG_DEATH_VALLEY */
	{ NULL, 0, 0 },					/* STG_EDITOR */
	{ NULL, 0, 0 },					/* STG_UNDULATION */
	{ NULL, 0, 0 },					/* STG_DUMMY */
	{ NULL, 0, 0 },					/* STG_DANGER_ZONE */
	{ NULL, 0, 0 },					/* STG_OPERA */
	{ NULL, 0, 0 },					/* STG_OPERA2 */
	{ NULL, 0, 0 },					/* STG_CHURCH */
	{ NULL, 0, 0 },					/* STG_CHURCH2 */
	{ NULL, 0, 0 },					/* STG_BIO_LAB2 */
	{ firefly_line, 6, 0 },			/* STG_AERIAL_GARDEN */
	{ water_fall_line, 3, 0 },		/* STG_WATER_FALL */
	{ NULL, 0, 0 },					/* STG_ELEVATOR */
	{ NULL, 0, 0 },					/* STG_MIYAMA */
	{ NULL, 0, 0 },					/* STG_BLIZZARD */
	{ NULL, 0, 0 },					/* STG_SPIRAL */
	{ dragon_hills_line, 4, 1 },	/* STG_DRAGON_HILLS */
	{ NULL, 0, 0 },					/* STG_MIYAMA2 */
	{ NULL, 0, 0 },					/* 23 */
	{ NULL, 0, 0 },					/* STG_BIO_LAB */
	{ NULL, 0, 0 },					/* STG_SUNSET */
	{ water_fall_line, 3, 0 },		/* STG_WATER_FALL_NIGHT */
	{ NULL, 0, 0 },					/* STG_WHITE_SNOW */
	{ NULL, 0, 0 },					/* 28 */
	{ NULL, 0, 0 },					/* 29 */
	{ NULL, 0, 0 },					/* STG_MOVIE */
	{ NULL, 0, 0 },					/* 31 */
	{ NULL, 0, 0 },					/* 32 */
	{ NULL, 0, 0 },					/* 33 */
	{ NULL, 0, 0 },					/* 34 */
	{ NULL, 0, 0 },					/* 35 */
	{ NULL, 0, 0 },					/* 36 */
	{ NULL, 0, 0 },					/* 37 */
	{ NULL, 0, 0 },					/* 38 */
	{ NULL, 0, 0 },					/* 39 */
	{ NULL, 0, 0 },					/* 40 */
	{ NULL, 0, 0 }					/* 41 */
} ;

CAM_LINE camera_line[] = {
	{ HAYABUSA, 0, HAYABUSA_IZUNA + 2 },
	{ HAYABUSA, 0, HAYABUSA_IZUNA + 4 },
	{ HAYABUSA, 0, HAYABUSA_IZUNA_HIGH + 2 },
	{ HAYABUSA, 0, HAYABUSA_IZUNA_HIGH + 4 },
	{ HAYABUSA, 0, HAYABUSA_IZUNA_MID + 2 },
	{ HAYABUSA, 0, HAYABUSA_IZUNA_MID + 4 },
	{ HAYABUSA, 0, HAYABUSA_IZUNA_LOW + 2 },
	{ HAYABUSA, 0, HAYABUSA_IZUNA_LOW + 4 },
	{ BANKOTSUBOU, 0, BANKOTSUBOU_THROW_DOWN_FRONT2 },
	{ -1, 0, -1 }
} ;

/* the ways of coming in that have clips: a character's own, and the pairs' of a tag battle */
APPEAR_CLIP appear_clip[] = {
	{ KASUMI, KASUMI_APPEAR4, { 317, 318 } },
	{ AYANE, AYANE_APPEAR3, { 317, 318 } },
	{ LEIFANG, LEIFANG_APPEAR2, { 345, 346 } },
	{ TINA, MOVE_APPEAR, { 285, 286 } },
	{ TINA, TINA_APPEAR_BASS, { 287, 288 } },
	{ JANNLEE, MOVE_APPEAR, { 291, 292 } },
	{ JANNLEE, JANNLEE_APPEAR, { 291, 292 } },
	{ JANNLEE, JANNLEE_APPEAR2, { 291, 292 } },
	{ JANNLEE, JANNLEE_APPEAR3, { 291, 292 } },
	{ AYANE, AYANE_TAG_APPEAR_EIN, { 348, 347 } },
	{ BASS, BASS_TAG_APPEAR_TINA, { 338, 337 } },
	{ BASS, BASS_TAG_APPEAR_LEON, { 340, 339 } },
	{ EIN, EIN_TAG_APPEAR_AYANE, { 293, 294 } },
	{ GENFU, GENFU_TAG_APPEAR_HELENA, { 327, 328 } },
	{ HAYABUSA, HAYABUSA_TAG_APPEAR_KASUMI, { 303, 304 } },
	{ HELENA, HELENA_TAG_APPEAR_GENFU, { 330, 329 } },
	{ HELENA, HELENA_TAG_APPEAR_LEIFANG, { 331, 332 } },
	{ JANNLEE, JANNLEE_TAG_APPEAR_LEIFANG, { 290, 289 } },
	{ KASUMI, KASUMI_TAG_APPEAR_HAYABUSA, { 316, 315 } },
	{ LEIFANG, LEIFANG_TAG_APPEAR_JANNLEE, { 342, 341 } },
	{ LEIFANG, LEIFANG_TAG_APPEAR_HELENA, { 343, 344 } },
	{ LEON, LEON_TAG_APPEAR_ZACK, { 333, 334 } },
	{ LEON, LEON_TAG_APPEAR_BASS, { 336, 335 } },
	{ TINA, TINA_TAG_APPEAR_BASS, { 282, 281 } },
	{ TINA, TINA_TAG_APPEAR_ZACK, { 283, 284 } },
	{ ZACK, ZACK_TAG_APPEAR_LEON, { 278, 277 } },
	{ ZACK, ZACK_TAG_APPEAR_TINA, { 280, 279 } },
	{ -1, -1, { -1, -1 } }
} ;

/* empty lists that nothing reads, and a table of them */
static Sint32 empty0[] = { 0xFFFF, 0 } ;
static Sint32 empty1[] = { 0xFFFF, 0 } ;
static Sint32 empty2[] = { 0xFFFF, 0 } ;
static Sint32 empty3[] = { 0xFFFF, 0 } ;
static Sint32 empty4[] = { 0xFFFF, 0 } ;
static Sint32 empty5[] = { 0xFFFF, 0 } ;
static Sint32 empty6[] = { 0xFFFF, 0 } ;
static Sint32 empty7[] = { 0xFFFF, 0 } ;
static Sint32 empty8[] = { 0xFFFF, 0 } ;
static Sint32 empty9[] = { 0xFFFF, 0 } ;
static Sint32 empty10[] = { 0xFFFF, 0 } ;
static Sint32 empty11[] = { 0xFFFF, 0 } ;
static Sint32 empty12[] = { 0xFFFF, 0 } ;
static Sint32 empty13[] = { 0xFFFF, 0 } ;
static Sint32 empty14[] = { 0xFFFF, 0 } ;
static Sint32 empty15[] = { 0xFFFF, 0 } ;

static const Sint32 *empty_tbl[] = {
	empty0, empty1, empty2, empty3, empty4, empty5,
	empty6, empty7, empty8, empty9, empty10, empty11,
	empty12, empty13, empty14, empty15, empty15, empty15,
	empty15, empty15, empty15, empty15, empty15, empty15,
	empty15, empty15, empty15, empty15, empty15, empty15,
	empty15
} ;

const CAM_OP *cam_script[] = { NULL } ;

static VECTOR path0_pos[] = {
	{ PATH_END, PATH_END, PATH_END }
} ;

static VECTOR path0_look[] = {
	{ PATH_END, PATH_END, PATH_END }
} ;

static Float path0_fov[] = { 30.8221F } ;

static Float path0_roll[] = { -5.9326F } ;

static Sint32 path0_time[] = { 1 } ;

static CAM_PATH path0 = { path0_pos, path0_look, path0_fov, path0_roll, path0_time } ;

static VECTOR path1_pos[] = {
	{ PATH_END, PATH_END, PATH_END }
} ;

static VECTOR path1_look[] = {
	{ PATH_END, PATH_END, PATH_END }
} ;

static Float path1_fov[] = { 45.0F } ;

static Float path1_roll[] = { -9.558105F } ;

static Sint32 path1_time[] = { 1 } ;

static CAM_PATH path1 = { path1_pos, path1_look, path1_fov, path1_roll, path1_time } ;

static VECTOR path2_pos[] = {
	{ PATH_END, PATH_END, PATH_END }
} ;

static VECTOR path2_look[] = {
	{ PATH_END, PATH_END, PATH_END }
} ;

static Float path2_fov[] = { 0.0625F } ;

static Float path2_roll[] = { 0.0F } ;

static Sint32 path2_time[] = { 1 } ;

static CAM_PATH path2 = { path2_pos, path2_look, path2_fov, path2_roll, path2_time } ;

static VECTOR path3_pos[] = {
	{ -0.7059F, 7.4256F, -39.194302F },
	{ -0.7059F, 7.4256F, -39.194302F },
	{ PATH_END, PATH_END, PATH_END }
} ;

static VECTOR path3_look[] = {
	{ 0.7824F, 5.4483F, -23.598101F },
	{ 0.7824F, 5.4483F, -23.598101F },
	{ PATH_END, PATH_END, PATH_END }
} ;

static Float path3_fov[] = { 50.49146F, 50.49146F, 50.49146F } ;

static Float path3_roll[] = { 0.0F, 0.0F, 0.0F } ;

static Sint32 path3_time[] = { 60, 60, 60 } ;

static CAM_PATH path3 = { path3_pos, path3_look, path3_fov, path3_roll, path3_time } ;

static VECTOR path4_pos[] = {
	{ PATH_END, PATH_END, PATH_END }
} ;

static VECTOR path4_look[] = {
	{ 0.7824F, 5.4483F, -23.598101F },
	{ PATH_END, PATH_END, PATH_END }
} ;

static Float path4_roll[] = { 0.0F, 0.0F } ;

static Float path4_fov[] = { 50.49146F, 58.3644F } ;

static Sint32 path4_time[] = { 1, 1 } ;

static CAM_PATH path4 = { path4_pos, path4_look, path4_fov, path4_roll, path4_time } ;

static VECTOR path5_pos[] = {
	{ -3.15696F, 4.63081F, -5.26543F },
	{ PATH_END, PATH_END, PATH_END }
} ;

static VECTOR path5_look[] = {
	{ -0.37433F, 2.08078F, 0.65433F },
	{ PATH_END, PATH_END, PATH_END }
} ;

static Float path5_fov[] = { 45.0F } ;

static Float path5_roll[] = { 0.0F } ;

static Sint32 path5_time[] = { 1 } ;

static CAM_PATH path5 = { path5_pos, path5_look, path5_fov, path5_roll, path5_time } ;

const CAM_PATH *cam_path[] = {
	&path0,
	&path1,
	&path2,
	&path3,
	&path4,
	&path5
} ;

static WIN_VIEW plain_pose_view = { { 1820, -8192, 0.0F, 35.5F, 6.0F }, { -910, 5461, 0.0F, 35.5F, 3.0F }, 120 } ;
static const WIN_VIEW *plain_pose_tbl[] = { &plain_pose_view } ;
static WIN_VIEW_LIST plain_pose = { plain_pose_tbl, 1 } ;

static const WIN_VIEW_LIST *plain_win[] = {
	&plain_pose, &plain_pose, &plain_pose, &plain_pose, &plain_pose
} ;
static WIN_VIEW_CHR plain_views = { plain_win, 5 } ;

static WIN_VIEW kasumi_win9_view = { { 868, 28859, 0.0F, 35.5F, 1.91F }, { 1148, -29624, 0.0F, 20.0F, 1.75F }, 140 } ;
static const WIN_VIEW *kasumi_win9_tbl[] = { &kasumi_win9_view } ;
static WIN_VIEW_LIST kasumi_win9 = { kasumi_win9_tbl, 1 } ;

static WIN_VIEW kasumi_win8_view = { { 4075, 31393, 0.0F, 35.5F, 1.28F }, { 3016, 14044, 0.0F, 20.0F, 1.81F }, 200 } ;
static const WIN_VIEW *kasumi_win8_tbl[] = { &kasumi_win8_view } ;
static WIN_VIEW_LIST kasumi_win8 = { kasumi_win8_tbl, 1 } ;

static WIN_VIEW kasumi_win7_view = { { 8192, 24576, 0.0F, 25.0F, 3.0F }, { -2472, -8192, 0.0F, 35.5F, 3.22F }, 240 } ;
static const WIN_VIEW *kasumi_win7_tbl[] = { &kasumi_win7_view } ;
static WIN_VIEW_LIST kasumi_win7 = { kasumi_win7_tbl, 1 } ;

static WIN_VIEW kasumi_win5_view = { { 1103, 928, 0.0F, 35.5F, 6.0F }, { 3462, 928, 0.0F, 20.0F, 1.91F }, 200 } ;
static const WIN_VIEW *kasumi_win5_tbl[] = { &kasumi_win5_view } ;
static WIN_VIEW_LIST kasumi_win5 = { kasumi_win5_tbl, 1 } ;

static WIN_VIEW kasumi_win6_view = { { 3400, 24576, 0.0F, 25.0F, 3.0F }, { -152, -8192, 0.0F, 35.5F, 3.22F }, 240 } ;
static const WIN_VIEW *kasumi_win6_tbl[] = { &kasumi_win6_view } ;
static WIN_VIEW_LIST kasumi_win6 = { kasumi_win6_tbl, 1 } ;

static WIN_VIEW kasumi_win0_view = { { 1146, -4259, 0.0F, 35.5F, 3.0F }, { -1911, -20753, 0.0F, 35.5F, 1.5F }, 250 } ;
static const WIN_VIEW *kasumi_win0_tbl[] = { &kasumi_win0_view } ;
static WIN_VIEW_LIST kasumi_win0 = { kasumi_win0_tbl, 1 } ;

static WIN_VIEW kasumi_win4_view = { { 1820, 5461, 0.0F, 35.5F, 5.0F }, { 387, 22797, 0.0F, 35.5F, 1.15F }, 150 } ;
static const WIN_VIEW *kasumi_win4_tbl[] = { &kasumi_win4_view } ;
static WIN_VIEW_LIST kasumi_win4 = { kasumi_win4_tbl, 1 } ;

static WIN_VIEW kasumi_win2_view = { { 546, 2366, 0.0F, 35.5F, 4.0F }, { 1820, -4369, 0.0F, 35.5F, 1.2F }, 300 } ;
static const WIN_VIEW *kasumi_win2_tbl[] = { &kasumi_win2_view } ;
static WIN_VIEW_LIST kasumi_win2 = { kasumi_win2_tbl, 1 } ;

static WIN_VIEW kasumi_win3_view = { { -910, -10012, 0.0F, 35.5F, 3.0F }, { 1037, 983, 0.0F, 20.0F, 2.2F }, 120 } ;
static const WIN_VIEW *kasumi_win3_tbl[] = { &kasumi_win3_view } ;
static WIN_VIEW_LIST kasumi_win3 = { kasumi_win3_tbl, 1 } ;

static const WIN_VIEW_LIST *kasumi_win[] = {
	&kasumi_win0, &kasumi_win0, &kasumi_win2, &kasumi_win3, &kasumi_win4, &kasumi_win5,
	&kasumi_win6, &kasumi_win7, &kasumi_win8, &kasumi_win9
} ;
static WIN_VIEW_CHR kasumi_views = { kasumi_win, 10 } ;

static WIN_VIEW leifang_win9_view = { { -294, 10731, 0.0F, 35.5F, 4.05F }, { 2239, 2852, 0.0F, 20.0F, 1.94F }, 150 } ;
static const WIN_VIEW *leifang_win9_tbl[] = { &leifang_win9_view } ;
static WIN_VIEW_LIST leifang_win9 = { leifang_win9_tbl, 1 } ;

static WIN_VIEW leifang_win5_view = { { -10, 3540, 0.0F, 35.5F, 4.38F }, { -1811, 6300, 0.0F, 20.0F, 2.43F }, 200 } ;
static const WIN_VIEW *leifang_win5_tbl[] = { &leifang_win5_view } ;
static WIN_VIEW_LIST leifang_win5 = { leifang_win5_tbl, 1 } ;

static WIN_VIEW leifang_win8_view = { { -1545, 4627, 0.0F, 35.5F, 2.36F }, { -2519, -3185, 0.0F, 35.5F, 1.7F }, 300 } ;
static const WIN_VIEW *leifang_win8_tbl[] = { &leifang_win8_view } ;
static WIN_VIEW_LIST leifang_win8 = { leifang_win8_tbl, 1 } ;

static WIN_VIEW leifang_win7_view = { { 1669, -9373, 0.0F, 35.5F, 4.68F }, { 2024, 1969, 0.0F, 25.0F, 1.77F }, 150 } ;
static const WIN_VIEW *leifang_win7_tbl[] = { &leifang_win7_view } ;
static WIN_VIEW_LIST leifang_win7 = { leifang_win7_tbl, 1 } ;

static WIN_VIEW leifang_win10_view = { { 3489, -3234, 0.0F, 35.5F, 6.0F }, { 3063, -4625, 0.0F, 25.0F, 1.39F }, 250 } ;
static const WIN_VIEW *leifang_win10_tbl[] = { &leifang_win10_view } ;
static WIN_VIEW_LIST leifang_win10 = { leifang_win10_tbl, 1 } ;

static WIN_VIEW leifang_win1_view = { { 1401, 2366, 0.0F, 35.5F, 2.84F }, { -491, -5202, 0.0F, 25.0F, 1.73F }, 130 } ;
static const WIN_VIEW *leifang_win1_tbl[] = { &leifang_win1_view } ;
static WIN_VIEW_LIST leifang_win1 = { leifang_win1_tbl, 1 } ;

static WIN_VIEW leifang_win0_view = { { 1820, -13671, 0.0F, 35.5F, 3.0F }, { 2439, 4259, 0.0F, 25.1F, 2.26F }, 180 } ;
static const WIN_VIEW *leifang_win0_tbl[] = { &leifang_win0_view } ;
static WIN_VIEW_LIST leifang_win0 = { leifang_win0_tbl, 1 } ;

static WIN_VIEW leifang_win2_view = { { 0, 0, 0.0F, 35.5F, 5.0F }, { 3415, -15249, 0.0F, 25.0F, 1.49F }, 200 } ;
static const WIN_VIEW *leifang_win2_tbl[] = { &leifang_win2_view } ;
static WIN_VIEW_LIST leifang_win2 = { leifang_win2_tbl, 1 } ;

static WIN_VIEW leifang_win3_view = { { 910, 3640, 0.0F, 35.5F, 5.0F }, { 3196, 12391, 0.0F, 20.7F, 2.1F }, 130 } ;
static const WIN_VIEW *leifang_win3_tbl[] = { &leifang_win3_view } ;
static WIN_VIEW_LIST leifang_win3 = { leifang_win3_tbl, 1 } ;

static WIN_VIEW leifang_win4_view = { { 964, 6935, 0.0F, 35.5F, 4.0F }, { 2248, -2446, 0.0F, 35.5F, 1.51F }, 200 } ;
static const WIN_VIEW *leifang_win4_tbl[] = { &leifang_win4_view } ;
static WIN_VIEW_LIST leifang_win4 = { leifang_win4_tbl, 1 } ;

static const WIN_VIEW_LIST *leifang_win[] = {
	&leifang_win0, &leifang_win1, &leifang_win2, &leifang_win3, &leifang_win4, &leifang_win5,
	&plain_pose, &leifang_win7, &leifang_win8, &leifang_win9, &leifang_win10
} ;
static WIN_VIEW_CHR leifang_views = { leifang_win, 11 } ;

static WIN_VIEW helena_win9_view = { { 4083, -6009, 0.0F, 35.5F, 4.5F }, { 963, -6009, 0.0F, 25.0F, 2.75F }, 200 } ;
static const WIN_VIEW *helena_win9_tbl[] = { &helena_win9_view } ;
static WIN_VIEW_LIST helena_win9 = { helena_win9_tbl, 1 } ;

static WIN_VIEW helena_win7_view = { { 4250, 7753, 0.0F, 35.5F, 2.29F }, { 1159, 29181, 0.0F, 20.0F, 2.47F }, 150 } ;
static const WIN_VIEW *helena_win7_tbl[] = { &helena_win7_view } ;
static WIN_VIEW_LIST helena_win7 = { helena_win7_tbl, 1 } ;

static WIN_VIEW helena_win6_view = { { -1194, -9653, 0.0F, 35.5F, 5.0F }, { 3910, -26081, 0.0F, 25.0F, 1.53F }, 120 } ;
static const WIN_VIEW *helena_win6_tbl[] = { &helena_win6_view } ;
static WIN_VIEW_LIST helena_win6 = { helena_win6_tbl, 1 } ;

static WIN_VIEW helena_win8_view = { { 1310, -9624, 0.0F, 25.0F, 1.65F }, { -1769, -708, 0.0F, 35.5F, 6.25F }, 270 } ;
static const WIN_VIEW *helena_win8_tbl[] = { &helena_win8_view } ;
static WIN_VIEW_LIST helena_win8 = { helena_win8_tbl, 1 } ;

static WIN_VIEW helena_win5_view = { { -1829, 11223, 0.0F, 35.5F, 2.26F }, { 2118, 8204, 0.0F, 25.0F, 4.98F }, 160 } ;
static const WIN_VIEW *helena_win5_tbl[] = { &helena_win5_view } ;
static WIN_VIEW_LIST helena_win5 = { helena_win5_tbl, 1 } ;

static WIN_VIEW helena_win10_view = { { -2210, -20500, 0.0F, 35.5F, 3.95F }, { 1898, -5304, 0.0F, 20.0F, 3.01F }, 250 } ;
static const WIN_VIEW *helena_win10_tbl[] = { &helena_win10_view } ;
static WIN_VIEW_LIST helena_win10 = { helena_win10_tbl, 1 } ;

static WIN_VIEW helena_win1_view = { { -2184, 4004, 0.0F, 35.5F, 4.7F }, { 5006, 6353, 0.0F, 25.0F, 1.6F }, 270 } ;
static const WIN_VIEW *helena_win1_tbl[] = { &helena_win1_view } ;
static WIN_VIEW_LIST helena_win1 = { helena_win1_tbl, 1 } ;

static WIN_VIEW helena_win0_view = { { 748, 5825, 0.0F, 35.5F, 3.15F }, { -1237, 2366, 0.0F, 25.0F, 1.78F }, 230 } ;
static const WIN_VIEW *helena_win0_tbl[] = { &helena_win0_view } ;
static WIN_VIEW_LIST helena_win0 = { helena_win0_tbl, 1 } ;

static WIN_VIEW helena_win3_view = { { -910, 5497, 0.0F, 35.5F, 2.8F }, { 1820, -1729, 0.0F, 25.0F, 1.55F }, 170 } ;
static const WIN_VIEW *helena_win3_tbl[] = { &helena_win3_view } ;
static WIN_VIEW_LIST helena_win3 = { helena_win3_tbl, 1 } ;

static WIN_VIEW helena_win2_view = { { 1456, 1820, 0.0F, 35.5F, 5.0F }, { 0, 5825, 0.0F, 20.0F, 1.7F }, 80 } ;
static const WIN_VIEW *helena_win2_tbl[] = { &helena_win2_view } ;
static WIN_VIEW_LIST helena_win2 = { helena_win2_tbl, 1 } ;

static WIN_VIEW helena_win4_view = { { -1820, -16384, 0.0F, 35.5F, 2.2F }, { -1820, 5770, 0.0F, 35.5F, 1.2F }, 240 } ;
static const WIN_VIEW *helena_win4_tbl[] = { &helena_win4_view } ;
static WIN_VIEW_LIST helena_win4 = { helena_win4_tbl, 1 } ;

static const WIN_VIEW_LIST *helena_win[] = {
	&helena_win0, &helena_win1, &helena_win2, &helena_win3, &helena_win4, &helena_win5,
	&helena_win6, &helena_win7, &helena_win8, &helena_win9, &helena_win10
} ;
static WIN_VIEW_CHR helena_views = { helena_win, 11 } ;

static WIN_VIEW zack_win7_view = { { 6963, -16152, 0.0F, 35.5F, 4.57F }, { 256, -2958, 0.0F, 25.0F, 1.48F }, 200 } ;
static const WIN_VIEW *zack_win7_tbl[] = { &zack_win7_view } ;
static WIN_VIEW_LIST zack_win7 = { zack_win7_tbl, 1 } ;

static WIN_VIEW zack_win5_view = { { 2024, 1931, 0.0F, 35.5F, 4.65F }, { -2246, 8233, 0.0F, 25.0F, 1.7F }, 120 } ;
static const WIN_VIEW *zack_win5_tbl[] = { &zack_win5_view } ;
static WIN_VIEW_LIST zack_win5 = { zack_win5_tbl, 1 } ;

static WIN_VIEW zack_win8_view = { { -285, -16384, 0.0F, 35.5F, 5.0F }, { 3145, 8177, 0.0F, 25.0F, 1.47F }, 250 } ;
static const WIN_VIEW *zack_win8_tbl[] = { &zack_win8_view } ;
static WIN_VIEW_LIST zack_win8 = { zack_win8_tbl, 1 } ;

static WIN_VIEW zack_win6_view = { { 1536, -17487, 0.0F, 35.5F, 4.41F }, { -2326, 666, 0.0F, 20.0F, 2.64F }, 250 } ;
static const WIN_VIEW *zack_win6_tbl[] = { &zack_win6_view } ;
static WIN_VIEW_LIST zack_win6 = { zack_win6_tbl, 1 } ;

static WIN_VIEW zack_win1_view = { { -1820, 9102, 0.0F, 35.5F, 4.5F }, { -2703, 2113, 0.0F, 20.0F, 2.2F }, 135 } ;
static const WIN_VIEW *zack_win1_tbl[] = { &zack_win1_view } ;
static WIN_VIEW_LIST zack_win1 = { zack_win1_tbl, 1 } ;

static WIN_VIEW zack_win0_view = { { -1685, 12684, 0.0F, 35.5F, 6.5F }, { -3875, -12522, 0.0F, 25.0F, 2.57F }, 180 } ;
static const WIN_VIEW *zack_win0_tbl[] = { &zack_win0_view } ;
static WIN_VIEW_LIST zack_win0 = { zack_win0_tbl, 1 } ;

static WIN_VIEW zack_win2_view = { { 5461, -9102, 0.0F, 35.5F, 5.0F }, { 3640, 9102, 0.0F, 25.0F, 2.58F }, 300 } ;
static const WIN_VIEW *zack_win2_tbl[] = { &zack_win2_view } ;
static WIN_VIEW_LIST zack_win2 = { zack_win2_tbl, 1 } ;

static WIN_VIEW zack_win3_view = { { -1456, -910, 0.0F, 35.5F, 8.0F }, { 1820, 7281, 0.0F, 25.0F, 2.1F }, 150 } ;
static const WIN_VIEW *zack_win3_tbl[] = { &zack_win3_view } ;
static WIN_VIEW_LIST zack_win3 = { zack_win3_tbl, 1 } ;

static WIN_VIEW zack_win4_view = { { 0, -22755, 0.0F, 35.5F, 4.0F }, { 3052, -1638, 0.0F, 35.5F, 1.12F }, 140 } ;
static const WIN_VIEW *zack_win4_tbl[] = { &zack_win4_view } ;
static WIN_VIEW_LIST zack_win4 = { zack_win4_tbl, 1 } ;

static const WIN_VIEW_LIST *zack_win[] = {
	&zack_win0, &zack_win1, &zack_win2, &zack_win3, &zack_win4, &zack_win5,
	&zack_win6, &zack_win7, &zack_win8
} ;
static WIN_VIEW_CHR zack_views = { zack_win, 9 } ;

static WIN_VIEW hayabusa_win5_view = { { -2373, -10172, 0.0F, 35.5F, 5.0F }, { -972, 10718, 0.0F, 20.0F, 2.66F }, 300 } ;
static const WIN_VIEW *hayabusa_win5_tbl[] = { &hayabusa_win5_view } ;
static WIN_VIEW_LIST hayabusa_win5 = { hayabusa_win5_tbl, 1 } ;

static WIN_VIEW hayabusa_win1_view = { { -728, 7281, 0.0F, 35.5F, 4.0F }, { 1820, -8465, 0.0F, 20.0F, 2.52F }, 280 } ;
static const WIN_VIEW *hayabusa_win1_tbl[] = { &hayabusa_win1_view } ;
static WIN_VIEW_LIST hayabusa_win1 = { hayabusa_win1_tbl, 1 } ;

static WIN_VIEW hayabusa_win0_view = { { 0, 7281, 0.0F, 35.5F, 4.0F }, { 1820, -4587, 0.0F, 25.0F, 2.01F }, 120 } ;
static const WIN_VIEW *hayabusa_win0_tbl[] = { &hayabusa_win0_view } ;
static WIN_VIEW_LIST hayabusa_win0 = { hayabusa_win0_tbl, 1 } ;

static WIN_VIEW hayabusa_win2_view = { { -462, 19540, 0.0F, 35.5F, 3.83F }, { 1918, -2821, 0.0F, 25.0F, 1.78F }, 180 } ;
static const WIN_VIEW *hayabusa_win2_tbl[] = { &hayabusa_win2_view } ;
static WIN_VIEW_LIST hayabusa_win2 = { hayabusa_win2_tbl, 1 } ;

static WIN_VIEW hayabusa_win3_view = { { 910, -1820, 0.0F, 35.5F, 4.0F }, { 182, -1274, 0.0F, 25.0F, 2.09F }, 60 } ;
static const WIN_VIEW *hayabusa_win3_tbl[] = { &hayabusa_win3_view } ;
static WIN_VIEW_LIST hayabusa_win3 = { hayabusa_win3_tbl, 1 } ;

static WIN_VIEW hayabusa_win4_view = { { 2912, 6371, 0.0F, 35.5F, 3.0F }, { -910, 12743, 0.0F, 20.0F, 2.42F }, 110 } ;
static const WIN_VIEW *hayabusa_win4_tbl[] = { &hayabusa_win4_view } ;
static WIN_VIEW_LIST hayabusa_win4 = { hayabusa_win4_tbl, 1 } ;

static const WIN_VIEW_LIST *hayabusa_win[] = {
	&hayabusa_win0, &hayabusa_win1, &hayabusa_win2, &hayabusa_win3, &hayabusa_win4, &hayabusa_win5
} ;
static WIN_VIEW_CHR hayabusa_views = { hayabusa_win, 6 } ;

static WIN_VIEW jannlee_win8_view = { { -3092, 7054, 0.0F, 35.5F, 4.0F }, { 2097, 2191, 0.0F, 25.0F, 1.53F }, 260 } ;
static const WIN_VIEW *jannlee_win8_tbl[] = { &jannlee_win8_view } ;
static WIN_VIEW_LIST jannlee_win8 = { jannlee_win8_tbl, 1 } ;

static WIN_VIEW jannlee_win5_view = { { -1474, -336, 0.0F, 35.5F, 5.8F }, { -6458, -1159, 0.0F, 25.0F, 2.34F }, 170 } ;
static const WIN_VIEW *jannlee_win5_tbl[] = { &jannlee_win5_view } ;
static WIN_VIEW_LIST jannlee_win5 = { jannlee_win5_tbl, 1 } ;

static WIN_VIEW jannlee_win9_view = { { -3440, 18954, 0.0F, 35.5F, 2.01F }, { -5623, 30625, 0.0F, 30.0F, 2.16F }, 240 } ;
static const WIN_VIEW *jannlee_win9_tbl[] = { &jannlee_win9_view } ;
static WIN_VIEW_LIST jannlee_win9 = { jannlee_win9_tbl, 1 } ;

static WIN_VIEW jannlee_win1_view = { { 2579, -2057, 0.0F, 20.0F, 5.0F }, { -6462, 24393, 0.0F, 34.0F, 1.43F }, 350 } ;
static const WIN_VIEW *jannlee_win1_tbl[] = { &jannlee_win1_view } ;
static WIN_VIEW_LIST jannlee_win1 = { jannlee_win1_tbl, 1 } ;

static WIN_VIEW jannlee_win0_view = { { 1820, -10376, 0.0F, 35.5F, 4.5F }, { -1456, 3568, 0.0F, 25.0F, 1.9F }, 150 } ;
static const WIN_VIEW *jannlee_win0_tbl[] = { &jannlee_win0_view } ;
static WIN_VIEW_LIST jannlee_win0 = { jannlee_win0_tbl, 1 } ;

static WIN_VIEW jannlee_win2_view = { { 1820, -3640, 0.0F, 35.5F, 4.0F }, { -1820, 16566, 0.0F, 25.0F, 2.0F }, 150 } ;
static const WIN_VIEW *jannlee_win2_tbl[] = { &jannlee_win2_view } ;
static WIN_VIEW_LIST jannlee_win2 = { jannlee_win2_tbl, 1 } ;

static WIN_VIEW jannlee_win3_view = { { 3640, 0, 0.0F, 35.5F, 5.0F }, { -1265, 3578, 0.0F, 25.0F, 2.0F }, 400 } ;
static const WIN_VIEW *jannlee_win3_tbl[] = { &jannlee_win3_view } ;
static WIN_VIEW_LIST jannlee_win3 = { jannlee_win3_tbl, 1 } ;

static WIN_VIEW jannlee_win4_view = { { 5224, -7773, 0.0F, 35.5F, 4.75F }, { 0, 2311, 0.0F, 25.0F, 2.25F }, 100 } ;
static const WIN_VIEW *jannlee_win4_tbl[] = { &jannlee_win4_view } ;
static WIN_VIEW_LIST jannlee_win4 = { jannlee_win4_tbl, 1 } ;

static const WIN_VIEW_LIST *jannlee_win[] = {
	&jannlee_win0, &jannlee_win1, &jannlee_win2, &jannlee_win3, &jannlee_win4, &jannlee_win5,
	&plain_pose, &plain_pose, &jannlee_win8, &jannlee_win9
} ;
static WIN_VIEW_CHR jannlee_views = { jannlee_win, 10 } ;

static WIN_VIEW bass_win10_view = { { -2075, -21, 0.0F, 35.5F, 5.11F }, { -1902, -3269, 10.0F, 20.0F, 1.98F }, 200 } ;
static const WIN_VIEW *bass_win10_tbl[] = { &bass_win10_view } ;
static WIN_VIEW_LIST bass_win10 = { bass_win10_tbl, 1 } ;

static WIN_VIEW bass_win7_view = { { 1436, -14352, 0.0F, 35.5F, 3.63F }, { -4201, 3140, 0.0F, 25.0F, 1.96F }, 250 } ;
static const WIN_VIEW *bass_win7_tbl[] = { &bass_win7_view } ;
static WIN_VIEW_LIST bass_win7 = { bass_win7_tbl, 1 } ;

static WIN_VIEW bass_win6_view = { { 1749, -15593, 0.0F, 35.5F, 4.51F }, { -3657, 3848, 0.0F, 25.0F, 2.21F }, 180 } ;
static const WIN_VIEW *bass_win6_tbl[] = { &bass_win6_view } ;
static WIN_VIEW_LIST bass_win6 = { bass_win6_tbl, 1 } ;

static WIN_VIEW bass_win5_view = { { -3356, -7083, 0.0F, 35.5F, 2.85F }, { 746, 1361, 0.0F, 25.0F, 1.95F }, 230 } ;
static const WIN_VIEW *bass_win5_tbl[] = { &bass_win5_view } ;
static WIN_VIEW_LIST bass_win5 = { bass_win5_tbl, 1 } ;

static WIN_VIEW bass_win9_view = { { -3224, -1103, 0.0F, 20.0F, 2.52F }, { -1940, -29218, 0.0F, 35.5F, 2.6F }, 320 } ;
static const WIN_VIEW *bass_win9_tbl[] = { &bass_win9_view } ;
static WIN_VIEW_LIST bass_win9 = { bass_win9_tbl, 1 } ;

static WIN_VIEW bass_win8_view = { { -2113, 13389, 0.0F, 35.5F, 4.76F }, { -200, 855, 0.0F, 30.0F, 1.84F }, 200 } ;
static const WIN_VIEW *bass_win8_tbl[] = { &bass_win8_view } ;
static WIN_VIEW_LIST bass_win8 = { bass_win8_tbl, 1 } ;

static WIN_VIEW bass_win1_view = { { 1092, 5461, 0.0F, 35.5F, 4.0F }, { -910, -11323, 0.0F, 20.0F, 2.76F }, 180 } ;
static const WIN_VIEW *bass_win1_tbl[] = { &bass_win1_view } ;
static WIN_VIEW_LIST bass_win1 = { bass_win1_tbl, 1 } ;

static WIN_VIEW bass_win0_view = { { 2730, 10922, 0.0F, 35.5F, 4.0F }, { 364, -2494, 0.0F, 25.0F, 2.3F }, 200 } ;
static const WIN_VIEW *bass_win0_tbl[] = { &bass_win0_view } ;
static WIN_VIEW_LIST bass_win0 = { bass_win0_tbl, 1 } ;

static WIN_VIEW bass_win4_view = { { 1820, -910, 0.0F, 35.5F, 4.0F }, { -4228, 3957, 0.0F, 20.0F, 3.1F }, 110 } ;
static const WIN_VIEW *bass_win4_tbl[] = { &bass_win4_view } ;
static WIN_VIEW_LIST bass_win4 = { bass_win4_tbl, 1 } ;

static WIN_VIEW bass_win2_view = { { 1820, 1820, 0.0F, 35.5F, 4.5F }, { 0, -1274, 0.0F, 25.0F, 2.21F }, 150 } ;
static const WIN_VIEW *bass_win2_tbl[] = { &bass_win2_view } ;
static WIN_VIEW_LIST bass_win2 = { bass_win2_tbl, 1 } ;

static WIN_VIEW bass_win3_view = { { -1820, 10376, 0.0F, 35.5F, 4.0F }, { -1820, 2184, 0.0F, 20.0F, 2.67F }, 240 } ;
static const WIN_VIEW *bass_win3_tbl[] = { &bass_win3_view } ;
static WIN_VIEW_LIST bass_win3 = { bass_win3_tbl, 1 } ;

static const WIN_VIEW_LIST *bass_win[] = {
	&bass_win0, &bass_win1, &bass_win2, &bass_win3, &bass_win4, &bass_win5,
	&bass_win6, &bass_win7, &bass_win8, &bass_win9, &bass_win10
} ;
static WIN_VIEW_CHR bass_views = { bass_win, 11 } ;

static WIN_VIEW leon_win5_view = { { -2166, -4103, 0.0F, 35.5F, 5.0F }, { -1328, -3731, 0.0F, 25.0F, 2.8F }, 280 } ;
static const WIN_VIEW *leon_win5_tbl[] = { &leon_win5_view } ;
static WIN_VIEW_LIST leon_win5 = { leon_win5_tbl, 1 } ;

static WIN_VIEW leon_win4_view = { { -2033, 2093, 0.0F, 35.5F, 2.34F }, { -5625, 449, 0.0F, 25.0F, 1.72F }, 240 } ;
static const WIN_VIEW *leon_win4_tbl[] = { &leon_win4_view } ;
static WIN_VIEW_LIST leon_win4 = { leon_win4_tbl, 1 } ;

static WIN_VIEW leon_win1_view = { { -3021, -9102, 0.0F, 20.0F, 1.8F }, { -1365, 15200, 0.0F, 35.5F, 3.0F }, 300 } ;
static const WIN_VIEW *leon_win1_tbl[] = { &leon_win1_view } ;
static WIN_VIEW_LIST leon_win1 = { leon_win1_tbl, 1 } ;

static WIN_VIEW leon_win2_view = { { -618, 5697, 0.0F, 35.5F, 2.6F }, { 4878, -10795, 0.0F, 28.3F, 1.55F }, 300 } ;
static const WIN_VIEW *leon_win2_tbl[] = { &leon_win2_view } ;
static WIN_VIEW_LIST leon_win2 = { leon_win2_tbl, 1 } ;

static WIN_VIEW leon_win0_view = { { -2912, 8556, 0.0F, 35.5F, 3.4F }, { -5370, 7809, 0.0F, 30.0F, 2.4F }, 180 } ;
static const WIN_VIEW *leon_win0_tbl[] = { &leon_win0_view } ;
static WIN_VIEW_LIST leon_win0 = { leon_win0_tbl, 1 } ;

static WIN_VIEW leon_win3_view = { { 546, -14563, 0.0F, 35.5F, 3.0F }, { -2548, -30583, 0.0F, 23.1F, 2.5F }, 90 } ;
static const WIN_VIEW *leon_win3_tbl[] = { &leon_win3_view } ;
static WIN_VIEW_LIST leon_win3 = { leon_win3_tbl, 1 } ;

static const WIN_VIEW_LIST *leon_win[] = {
	&leon_win0, &leon_win1, &leon_win2, &leon_win3, &leon_win4, &leon_win5
} ;
static WIN_VIEW_CHR leon_views = { leon_win, 6 } ;

static WIN_VIEW ein_win6_view = { { -1046, 9102, 0.0F, 35.5F, 6.0F }, { 3808, 25628, 0.0F, 25.0F, 1.52F }, 300 } ;
static const WIN_VIEW *ein_win6_tbl[] = { &ein_win6_view } ;
static WIN_VIEW_LIST ein_win6 = { ein_win6_tbl, 1 } ;

static WIN_VIEW ein_win5_view = { { -2271, -5710, 0.0F, 35.5F, 3.0F }, { 1627, 3436, 0.0F, 25.0F, 1.63F }, 250 } ;
static const WIN_VIEW *ein_win5_tbl[] = { &ein_win5_view } ;
static WIN_VIEW_LIST ein_win5 = { ein_win5_tbl, 1 } ;

static WIN_VIEW ein_win1_view = { { -1354, 7198, 0.0F, 35.5F, 5.33F }, { -2397, 12373, 0.0F, 25.0F, 5.28F }, 330 } ;
static const WIN_VIEW *ein_win1_tbl[] = { &ein_win1_view } ;
static WIN_VIEW_LIST ein_win1 = { ein_win1_tbl, 1 } ;

static WIN_VIEW ein_win0_view = { { 3640, 4478, 0.0F, 35.5F, 6.0F }, { -4551, -3185, 0.0F, 25.0F, 2.31F }, 160 } ;
static const WIN_VIEW *ein_win0_tbl[] = { &ein_win0_view } ;
static WIN_VIEW_LIST ein_win0 = { ein_win0_tbl, 1 } ;

static WIN_VIEW ein_win4_view = { { 910, -2730, 0.0F, 35.5F, 3.6F }, { -1820, 7281, 0.0F, 25.0F, 1.63F }, 160 } ;
static const WIN_VIEW *ein_win4_tbl[] = { &ein_win4_view } ;
static WIN_VIEW_LIST ein_win4 = { ein_win4_tbl, 1 } ;

static WIN_VIEW ein_win2_view = { { 0, 3731, 0.0F, 35.5F, 5.0F }, { -1092, 9102, 0.0F, 25.0F, 1.53F }, 100 } ;
static const WIN_VIEW *ein_win2_tbl[] = { &ein_win2_view } ;
static WIN_VIEW_LIST ein_win2 = { ein_win2_tbl, 1 } ;

static WIN_VIEW ein_win3_view = { { -1274, -2457, 0.0F, 35.5F, 4.0F }, { 2685, -2435, 0.0F, 20.0F, 3.11F }, 240 } ;
static const WIN_VIEW *ein_win3_tbl[] = { &ein_win3_view } ;
static WIN_VIEW_LIST ein_win3 = { ein_win3_tbl, 1 } ;

static const WIN_VIEW_LIST *ein_win[] = {
	&ein_win0, &ein_win1, &ein_win2, &ein_win3, &ein_win4, &ein_win5,
	&ein_win6
} ;
static WIN_VIEW_CHR ein_views = { ein_win, 7 } ;

static WIN_VIEW genfu_win7_view = { { 1445, 1476, 0.0F, 35.5F, 4.2F }, { 913, -5696, 0.0F, 25.0F, 1.59F }, 150 } ;
static const WIN_VIEW *genfu_win7_tbl[] = { &genfu_win7_view } ;
static WIN_VIEW_LIST genfu_win7 = { genfu_win7_tbl, 1 } ;

static WIN_VIEW genfu_win6_view = { { 1496, -24470, 0.0F, 35.5F, 4.25F }, { -2561, 26127, 0.0F, 25.0F, 1.86F }, 200 } ;
static const WIN_VIEW *genfu_win6_tbl[] = { &genfu_win6_view } ;
static WIN_VIEW_LIST genfu_win6 = { genfu_win6_tbl, 1 } ;

static WIN_VIEW genfu_win5_view = { { 5461, -14563, 0.0F, 35.5F, 4.0F }, { 187, 6730, 0.0F, 25.0F, 1.7F }, 350 } ;
static const WIN_VIEW *genfu_win5_tbl[] = { &genfu_win5_view } ;
static WIN_VIEW_LIST genfu_win5 = { genfu_win5_tbl, 1 } ;

static WIN_VIEW genfu_win1_view = { { -910, 6371, 0.0F, 35.5F, 5.0F }, { -2366, -8374, 0.0F, 25.0F, 2.33F }, 280 } ;
static const WIN_VIEW *genfu_win1_tbl[] = { &genfu_win1_view } ;
static WIN_VIEW_LIST genfu_win1 = { genfu_win1_tbl, 1 } ;

static WIN_VIEW genfu_win0_view = { { 1456, -4915, 0.0F, 35.5F, 4.0F }, { -910, 546, 0.0F, 15.0F, 2.98F }, 160 } ;
static const WIN_VIEW *genfu_win0_tbl[] = { &genfu_win0_view } ;
static WIN_VIEW_LIST genfu_win0 = { genfu_win0_tbl, 1 } ;

static WIN_VIEW genfu_win4_view = { { 3640, -1820, 0.0F, 35.5F, 6.0F }, { -2184, 6371, 0.0F, 25.0F, 2.28F }, 140 } ;
static const WIN_VIEW *genfu_win4_tbl[] = { &genfu_win4_view } ;
static WIN_VIEW_LIST genfu_win4 = { genfu_win4_tbl, 1 } ;

static WIN_VIEW genfu_win2_view = { { 0, 3640, 0.0F, 35.5F, 5.0F }, { 200, 1547, 0.0F, 25.0F, 1.86F }, 130 } ;
static const WIN_VIEW *genfu_win2_tbl[] = { &genfu_win2_view } ;
static WIN_VIEW_LIST genfu_win2 = { genfu_win2_tbl, 1 } ;

static WIN_VIEW genfu_win3_view = { { -1820, -455, 0.0F, 35.5F, 3.0F }, { -2006, -8838, 0.0F, 25.0F, 2.13F }, 100 } ;
static const WIN_VIEW *genfu_win3_tbl[] = { &genfu_win3_view } ;
static WIN_VIEW_LIST genfu_win3 = { genfu_win3_tbl, 1 } ;

static const WIN_VIEW_LIST *genfu_win[] = {
	&genfu_win0, &genfu_win1, &genfu_win2, &genfu_win3, &genfu_win4, &genfu_win5,
	&genfu_win6, &genfu_win7
} ;
static WIN_VIEW_CHR genfu_views = { genfu_win, 8 } ;

static WIN_VIEW bankotsubou_win6_view = { { -1667, 5233, 0.0F, 35.5F, 5.43F }, { 1150, 141, 0.0F, 20.0F, 3.05F }, 120 } ;
static const WIN_VIEW *bankotsubou_win6_tbl[] = { &bankotsubou_win6_view } ;
static WIN_VIEW_LIST bankotsubou_win6 = { bankotsubou_win6_tbl, 1 } ;

static WIN_VIEW bankotsubou_win5_view = { { -1154, 722, 0.0F, 35.5F, 5.22F }, { 2819, -4851, 0.0F, 20.0F, 2.91F }, 220 } ;
static const WIN_VIEW *bankotsubou_win5_tbl[] = { &bankotsubou_win5_view } ;
static WIN_VIEW_LIST bankotsubou_win5 = { bankotsubou_win5_tbl, 1 } ;

static WIN_VIEW bankotsubou_win7_view = { { -2013, -12834, 0.0F, 35.5F, 4.74F }, { -2211, -9577, 0.0F, 20.0F, 2.26F }, 190 } ;
static const WIN_VIEW *bankotsubou_win7_tbl[] = { &bankotsubou_win7_view } ;
static WIN_VIEW_LIST bankotsubou_win7 = { bankotsubou_win7_tbl, 1 } ;

static WIN_VIEW bankotsubou_win0_view = { { 1820, 3640, 0.0F, 35.5F, 6.0F }, { -4551, -5643, 0.0F, 20.0F, 3.69F }, 60 } ;
static const WIN_VIEW *bankotsubou_win0_tbl[] = { &bankotsubou_win0_view } ;
static WIN_VIEW_LIST bankotsubou_win0 = { bankotsubou_win0_tbl, 1 } ;

static WIN_VIEW bankotsubou_win4_view = { { -886, 13114, 0.0F, 35.5F, 4.69F }, { 1418, 2677, 0.0F, 20.0F, 2.84F }, 140 } ;
static const WIN_VIEW *bankotsubou_win4_tbl[] = { &bankotsubou_win4_view } ;
static WIN_VIEW_LIST bankotsubou_win4 = { bankotsubou_win4_tbl, 1 } ;

static WIN_VIEW bankotsubou_win1_view = { { 1820, -4551, 0.0F, 35.5F, 4.4F }, { 0, 3640, 0.0F, 20.0F, 3.35F }, 140 } ;
static const WIN_VIEW *bankotsubou_win1_tbl[] = { &bankotsubou_win1_view } ;
static WIN_VIEW_LIST bankotsubou_win1 = { bankotsubou_win1_tbl, 1 } ;

static WIN_VIEW bankotsubou_win2_view = { { -2388, -10276, 0.0F, 35.5F, 4.0F }, { 1272, 5277, 0.0F, 20.0F, 2.54F }, 165 } ;
static const WIN_VIEW *bankotsubou_win2_tbl[] = { &bankotsubou_win2_view } ;
static WIN_VIEW_LIST bankotsubou_win2 = { bankotsubou_win2_tbl, 1 } ;

static WIN_VIEW bankotsubou_win3_view = { { 2821, -6553, 0.0F, 35.5F, 5.0F }, { -1092, 5461, 0.0F, 20.0F, 3.46F }, 100 } ;
static const WIN_VIEW *bankotsubou_win3_tbl[] = { &bankotsubou_win3_view } ;
static WIN_VIEW_LIST bankotsubou_win3 = { bankotsubou_win3_tbl, 1 } ;

static const WIN_VIEW_LIST *bankotsubou_win[] = {
	&bankotsubou_win0, &bankotsubou_win1, &bankotsubou_win2, &bankotsubou_win3, &bankotsubou_win4, &bankotsubou_win5,
	&bankotsubou_win6, &bankotsubou_win7
} ;
static WIN_VIEW_CHR bankotsubou_views = { bankotsubou_win, 8 } ;

static WIN_VIEW ayane_win10_view = { { 23, -6761, 0.0F, 35.5F, 2.37F }, { 3568, 9990, 0.0F, 25.0F, 1.59F }, 140 } ;
static const WIN_VIEW *ayane_win10_tbl[] = { &ayane_win10_view } ;
static WIN_VIEW_LIST ayane_win10 = { ayane_win10_tbl, 1 } ;

static WIN_VIEW ayane_win9_view = { { 431, 4316, 0.0F, 35.5F, 2.76F }, { 520, 10829, 0.0F, 25.0F, 1.43F }, 200 } ;
static const WIN_VIEW *ayane_win9_tbl[] = { &ayane_win9_view } ;
static WIN_VIEW_LIST ayane_win9 = { ayane_win9_tbl, 1 } ;

static WIN_VIEW ayane_win6_view = { { -2015, 2002, 0.0F, 35.5F, 3.66F }, { -1363, 6943, 0.0F, 20.0F, 1.78F }, 200 } ;
static const WIN_VIEW *ayane_win6_tbl[] = { &ayane_win6_view } ;
static WIN_VIEW_LIST ayane_win6 = { ayane_win6_tbl, 1 } ;

static WIN_VIEW ayane_win8_view = { { -1430, 10878, 0.0F, 35.5F, 2.21F }, { 3229, -23791, 0.0F, 25.0F, 2.49F }, 260 } ;
static const WIN_VIEW *ayane_win8_tbl[] = { &ayane_win8_view } ;
static WIN_VIEW_LIST ayane_win8 = { ayane_win8_tbl, 1 } ;

static WIN_VIEW ayane_win5_view = { { -1459, 12743, 0.0F, 20.0F, 2.0F }, { -1940, -4265, 0.0F, 30.0F, 4.89F }, 180 } ;
static const WIN_VIEW *ayane_win5_tbl[] = { &ayane_win5_view } ;
static WIN_VIEW_LIST ayane_win5 = { ayane_win5_tbl, 1 } ;

static WIN_VIEW ayane_win7_view = { { -546, -9424, 0.0F, 35.5F, 3.0F }, { 49, 9034, 0.0F, 25.0F, 1.51F }, 190 } ;
static const WIN_VIEW *ayane_win7_tbl[] = { &ayane_win7_view } ;
static WIN_VIEW_LIST ayane_win7 = { ayane_win7_tbl, 1 } ;

static WIN_VIEW ayane_win0_view = { { 3640, 910, 0.0F, 35.5F, 2.5F }, { -2730, -12379, 0.0F, 35.5F, 1.2F }, 235 } ;
static const WIN_VIEW *ayane_win0_tbl[] = { &ayane_win0_view } ;
static WIN_VIEW_LIST ayane_win0 = { ayane_win0_tbl, 1 } ;

static WIN_VIEW ayane_win1_view = { { 3344, 1767, 0.0F, 35.5F, 2.5F }, { 3913, -91, 0.0F, 20.0F, 1.8F }, 200 } ;
static const WIN_VIEW *ayane_win1_tbl[] = { &ayane_win1_view } ;
static WIN_VIEW_LIST ayane_win1 = { ayane_win1_tbl, 1 } ;

static WIN_VIEW ayane_win2_view = { { -1820, 3640, 0.0F, 35.5F, 2.0F }, { 4032, 32221, 0.0F, 35.5F, 1.17F }, 290 } ;
static const WIN_VIEW *ayane_win2_tbl[] = { &ayane_win2_view } ;
static WIN_VIEW_LIST ayane_win2 = { ayane_win2_tbl, 1 } ;

static WIN_VIEW ayane_win3_view = { { -2494, -4096, 0.0F, 35.5F, 3.5F }, { 1485, -22573, 0.0F, 25.0F, 1.58F }, 200 } ;
static const WIN_VIEW *ayane_win3_tbl[] = { &ayane_win3_view } ;
static WIN_VIEW_LIST ayane_win3 = { ayane_win3_tbl, 1 } ;

static WIN_VIEW ayane_win4_view = { { 1601, 633, 0.0F, 35.5F, 2.27F }, { -1146, -8155, 0.0F, 20.0F, 1.98F }, 280 } ;
static const WIN_VIEW *ayane_win4_tbl[] = { &ayane_win4_view } ;
static WIN_VIEW_LIST ayane_win4 = { ayane_win4_tbl, 1 } ;

static const WIN_VIEW_LIST *ayane_win[] = {
	&ayane_win0, &ayane_win1, &ayane_win2, &ayane_win3, &ayane_win4, &ayane_win5,
	&ayane_win6, &ayane_win7, &ayane_win8, &ayane_win9, &ayane_win10
} ;
static WIN_VIEW_CHR ayane_views = { ayane_win, 11 } ;

static WIN_VIEW tina_win5_view = { { 5501, 28231, 0.0F, 35.5F, 3.62F }, { 427, -31939, 0.0F, 20.0F, 3.04F }, 180 } ;
static const WIN_VIEW *tina_win5_tbl[] = { &tina_win5_view } ;
static WIN_VIEW_LIST tina_win5 = { tina_win5_tbl, 1 } ;

static WIN_VIEW tina_win1_view = { { -364, 14563, 0.0F, 45.0F, 1.2F }, { -2912, 5807, 0.0F, 25.0F, 3.0F }, 220 } ;
static const WIN_VIEW *tina_win1_tbl[] = { &tina_win1_view } ;
static WIN_VIEW_LIST tina_win1 = { tina_win1_tbl, 1 } ;

static WIN_VIEW tina_win0_view = { { 6189, 10012, 0.0F, 35.5F, 5.0F }, { -1456, -8009, 0.0F, 35.5F, 1.2F }, 190 } ;
static const WIN_VIEW *tina_win0_tbl[] = { &tina_win0_view } ;
static WIN_VIEW_LIST tina_win0 = { tina_win0_tbl, 1 } ;

static WIN_VIEW tina_win3_view = { { -2148, -892, 0.0F, 35.5F, 4.0F }, { -2676, 30947, 0.0F, 35.5F, 1.9F }, 225 } ;
static const WIN_VIEW *tina_win3_tbl[] = { &tina_win3_view } ;
static WIN_VIEW_LIST tina_win3 = { tina_win3_tbl, 1 } ;

static WIN_VIEW tina_win2_view0 = { { 1820, 5461, 0.0F, 35.5F, 3.5F }, { -1092, -5825, 0.0F, 30.0F, 1.1F }, 250 } ;
static WIN_VIEW tina_win2_view1 = { { -910, -7281, 0.0F, 35.5F, 3.5F }, { 1128, -16566, 0.0F, 35.5F, 2.43F }, 180 } ;
static const WIN_VIEW *tina_win2_tbl[] = { &tina_win2_view0, &tina_win2_view1 } ;
static WIN_VIEW_LIST tina_win2 = { tina_win2_tbl, 2 } ;

static WIN_VIEW tina_win4_view = { { 3258, 9539, 0.0F, 35.5F, 3.2F }, { 1456, -9648, 0.0F, 35.5F, 1.1F }, 210 } ;
static const WIN_VIEW *tina_win4_tbl[] = { &tina_win4_view } ;
static WIN_VIEW_LIST tina_win4 = { tina_win4_tbl, 1 } ;

static const WIN_VIEW_LIST *tina_win[] = {
	&tina_win0, &tina_win1, &tina_win2, &tina_win3, &tina_win4, &tina_win5
} ;
static WIN_VIEW_CHR tina_views = { tina_win, 6 } ;

const WIN_VIEW_CHR *win_view[] = {
	&zack_views,		/* ZACK */
	&tina_views,		/* TINA */
	&jannlee_views,		/* JANNLEE */
	&ein_views,		/* EIN */
	&hayabusa_views,		/* HAYABUSA */
	&kasumi_views,		/* KASUMI */
	&genfu_views,		/* GENFU */
	&helena_views,		/* HELENA */
	&leon_views,		/* LEON */
	&bass_views,		/* BASS */
	&plain_views,		/* MAM */
	&plain_views,		/* RAIDOU */
	&leifang_views,		/* LEIFANG */
	&ayane_views,		/* AYANE */
	&plain_views,		/* WAKABASS */
	&plain_views,		/* INDIA */
	&plain_views,		/* ROLAND */
	&bankotsubou_views,		/* BANKOTSUBOU */
	&plain_views,		/* COTINA */
	&plain_views,		/* BERSERK */
	&plain_views,		/* RIVAL */
	&plain_views,		/* GENRA */
	&plain_views		/* BOSS */
} ;
