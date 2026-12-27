/* Stage 20: a gallery that winds down around a tower at night, with neon tubes along both sides, three
   great screens on its wall and the lights of a town far off. A fighter who is thrown at the tubes sets
   off a flash, smoke and sparks at the nearest; it is marked broken, and drawn as before. */
#include "types.h"
#include "sega.h"
#include "matrix.h"
#include "gamenow.h"
#include "player.h"
#include "modelobj.h"
#include "sound.h"
#include "attract.h"
#include "stg.h"
#include "camera.h"
#include "light.h"
#include "plwork.h"
#include "stgnow.h"
#include "strip.h"

#define LIGHT_MAX		40
#define RUN_MAX			32
#define RUN_TAIL		3			/* smaller ones behind the moving light */
#define PILLAR_MAX		8
#define TUBE_MAX		22
#define POST_MAX		20
#define SIDE_OBJ_MAX	15
#define PRE_MAX			138
#define BLEND_MAX		12
#define DRAW_MAX		34
#define DRAW2_MAX		32
#define NEON_MAX		3
#define SMOKE_TIME		30
#define FLASH_TIME		20
#define BURST_WAIT_TIME	50
#define CHIP_MAX		10
#define SPARK_MAX		180
#define SPARK_TIME		50
#define TEX_MAX			50
#define ANIM_A			16
#define ANIM_B			122
#define MID_X			35.0f		/* the middle of the ring the gallery makes */

/* side: the middle of the gallery, its ends at -z and +z, and the demos */
#define SIDE_MID		0
#define SIDE_NZ			1
#define SIDE_PZ			2
#define SIDE_DEMO		3

/* a list for each side: _a is SIDE_NZ's, _b SIDE_MID's, _c SIDE_PZ's and _d SIDE_DEMO's */

/* the animations: anim_a, and anim_b by one counter or the other */
#define ANIM_KIND_A		0
#define ANIM_KIND_B		1
#define ANIM_KIND_B2	2

/* burst.state */
#define BURST_NONE		0
#define BURST_NEW		1			/* a tube breaks this frame */
#define BURST_WAIT		2
#define BURST_ON		3
#define BURST_END		4

/* where a tube or a post stands */
typedef struct STAND {
	VECTOR	pos;			/* 0x0 */
	Uint16	ang;			/* 0xC */
} STAND;

typedef struct RUN {
	VECTOR	pos;			/* 0x00 */
	Uint16	rx, ry, rz;		/* 0x0C */
} RUN;

/* the tubes in a frame, for the replay */
typedef struct REC {
	Uint16	wait;			/* 0x00: burst_wait */
	Uint8	off[TUBE_MAX];	/* 0x02: 1, broken */
	Uint8	who;			/* 0x18: the player thrown at one, 1 or 2 */
} REC;

typedef struct BURST {
	VECTOR	pos;			/* 0x00 */
	Float	unk_0C, unk_10;	/* 0xC: set, not read */
	Uint16	smoke;			/* 0x14: frames of the smoke left */
	Uint16	unk_16;
	Uint16	ang;			/* 0x18: the way it goes */
	Uint16	time;			/* 0x1A */
	Uint8	state;			/* 0x1C */
} BURST;


/* the models of the stage's file that are drawn by name */
enum {
	OBJ_CHIP,
	OBJ_SET_LIT = 2,			/* the first of the gallery, which sets the light for draw_no's */
	OBJ_TEX_B1 = 46,			/* what holds the textures of anim_b, in parts, */
	OBJ_TEX_B2,
	OBJ_TEX_B3,
	OBJ_TEX_B4,
	OBJ_TEX_B5,
	OBJ_TEX_B6,
	OBJ_TEX_A,					/* anim_a's, */
	OBJ_TEX_B7,					/* and the last parts of anim_b */
	OBJ_TEX_B8,
	OBJ_RUN,					/* the moving light */
	OBJ_TUBE1,					/* the neon tubes, on each side of the gallery */
	OBJ_TUBE2 = 58,
	OBJ_MOON = 66,				/* always turned to the camera */
	OBJ_POST_A1,				/* a metal post of each kind, on each side of the gallery */
	OBJ_POST_B1 = 69,
	OBJ_POST_C1,
	OBJ_POST_A2,
	OBJ_POST_B2 = 73,
	OBJ_POST_C2,
	OBJ_LIGHT					/* a red light of the town */
} ;

/* a spark that falls */
typedef struct SPARK {
	VECTOR	pos;			/* 0x00 */
	VECTOR	v;				/* 0x0C */
	Float	w, h;			/* 0x18 */
	Float	alpha;			/* 0x20 */
	Uint16	max;			/* 0x24: how long it is seen */
	Uint16	time;			/* 0x26: frames left; not seen until max */
	Uint8	no;				/* 0x28 */
} SPARK;

/* a streak, from pos towards end */
typedef struct CHIP {
	VECTOR	pos;			/* 0x00 */
	VECTOR	end;			/* 0x0C */
	VECTOR	v;				/* 0x18: the end's */
	Float	len;			/* 0x24 */
	Float	alpha;			/* 0x28 */
	Float	fade;			/* 0x2C */
	Uint16	time;			/* 0x30 */
} CHIP;

typedef struct POST {
	Float	alpha;			/* 0x0: set to 1, never read */
	Sint32	*obj;			/* 0x4 */
	Uint8	hide;			/* 0x8: it stands before the camera */
} POST;

static REC rec[REC_MAX] ;
static REC *rec_now ;					/* the frame a replay shows */
static Uint16 rec_no ;					/* the next to write */
static Uint16 rec_last ;				/* where the replay was a frame before */
#pragma aligndata8( stg20_mtx )
static MATRIX stg20_mtx ;
static Sint32 flash_time ;
static BURST burst ;
static Uint16 burst_wait ;				/* counts down from BURST_WAIT_TIME at a burst; a result that begins at 0 clears the burst */
static SPARK spark[SPARK_MAX] ;
static CHIP chip[CHIP_MAX] ;
static Uint8 tube_off[TUBE_MAX] ;		/* 1, broken: the last one a fighter was thrown at; nothing draws by it */
static Sint32 *tube_obj[TUBE_MAX] ;
static Sint32 **stg20_obj ;
static Uint32 tex[TEX_MAX] ;
static Uint32 anim_a[ANIM_A] ;
static Uint32 anim_b[ANIM_B] ;
static Uint16 anim_cnt ;
static Uint16 anim_cnt2 ;
static Uint16 anim_cnt3 ;
static POST post[POST_MAX] ;
static Uint8 pillar_off[PILLAR_MAX] ;	/* it stands before the camera */
static Uint8 side ;						/* SIDE_: the part of the gallery the fighters are in */
static Uint8 run_cnt ;
static Sint32 side_ang ;				/* from the middle to the fighters */
static Uint16 light_ang[LIGHT_MAX] ;
static Float cam_dist ;					/* from the middle */
static void ( *lit_func )( Sint32 *obj ) ;
static void ( *put_func )( Sint32 *obj ) ;

static VECTOR light_pos[LIGHT_MAX] = {
	{ -337.587f, 100.745f, 97.548f },
	{ -324.829f, 100.745f, 113.62f },
	{ -316.642f, 64.345f, 124.418f },
	{ -303.883f, 64.345f, 140.49f },
	{ -411.184f, 45.29f, 259.012f },
	{ -379.391f, 45.29f, 274.172f },
	{ -302.215f, 77.881f, 158.506f },
	{ -301.972f, 77.881f, 174.588f },
	{ -351.63f, 55.259f, 89.406f },
	{ -363.894f, 55.259f, 72.846f },
	{ -417.314f, 28.882f, 454.323f },
	{ -449.745f, 28.882f, 454.314f },
	{ -195.184f, 45.29f, 335.803f },
	{ -223.283f, 45.29f, 321.741f },
	{ -83.635f, 77.881f, 275.836f },
	{ -112.379f, 77.881f, 273.703f },
	{ 257.846f, 39.486f, 375.47f },
	{ 283.265f, 39.485f, 376.893f },
	{ 86.167f, 115.872f, 375.016f },
	{ 100.08f, 115.872f, 361.606f },
	{ 164.09f, 35.723f, 335.891f },
	{ 150.103f, 35.723f, 335.108f },
	{ -70.727f, 40.401f, 282.601f },
	{ -45.787f, 40.401f, 290.152f },
	{ 29.597f, 76.501f, 308.692f },
	{ -0.475f, 76.501f, 299.587f },
	{ 456.266f, 19.056f, 307.314f },
	{ 426.348f, 19.056f, 329.347f },
	{ 309.193f, 28.166f, 338.489f },
	{ 297.615f, 28.166f, 362.24f },
	{ 655.625f, 18.606f, 99.559f },
	{ 714.052f, 16.167f, 48.988f },
	{ 712.566f, 10.594f, 141.759f },
	{ 633.538f, 58.251f, 90.187f },
	{ 631.53f, 58.251f, 103.685f },
	{ 531.628f, 53.033f, 211.026f },
	{ 518.698f, 53.033f, 225.758f },
	{ 596.737f, 15.344f, 194.12f },
	{ 103.559f, 49.648f, 327.535f },
	{ 88.378f, 49.649f, 326.684f },
} ;

/* the way the moving light goes, down around the tower */
static RUN run_tbl[RUN_MAX] = {
	{ { 15.302f, 8.054f, 19.776f }, 0xEF98, 0x1C48, 0xE811 },
	{ { 24.369f, 7.414f, 25.808f }, 0xDF6F, 0x2853, 0xDBCF },
	{ { 35.055f, 6.774f, 27.912f }, 0xC000, 0x2E12, 0xC000 },
	{ { 45.732f, 6.134f, 25.766f }, 0x2091, 0x57AC, 0x2431 },
	{ { 54.776f, 5.494f, 19.698f }, 0x1068, 0x63B7, 0x17EF },
	{ { 60.808f, 4.854f, 10.631f }, 0x71D, 0x7198, 0x1334 },
	{ { 62.912f, 4.214f, -0.055f }, 0x0, 0x8000, 0x11ED },
	{ { 60.766f, 3.574f, -10.732f }, 0xF8E3, 0x8E68, 0x1334 },
	{ { 54.698f, 2.934f, -19.776f }, 0xEF98, 0x9C49, 0x17EF },
	{ { 45.631f, 2.294f, -25.808f }, 0xDF6F, 0xA854, 0x2431 },
	{ { 34.945f, 1.654f, -27.912f }, 0x4000, 0xD1EE, 0xC000 },
	{ { 24.268f, 1.014f, -25.766f }, 0x2092, 0xD7AD, 0xDBCF },
	{ { 9.192f, -0.266f, -10.631f }, 0x71D, 0xF199, 0xECCC },
	{ { 7.088f, -0.906f, 0.055f }, 0x0, 0x0, 0xEE13 },
	{ { 9.234f, -1.546f, 10.732f }, 0xF8E3, 0xE67, 0xECCC },
	{ { 24.369f, -2.826f, 25.808f }, 0xDF6E, 0x2853, 0xDBCF },
	{ { 35.055f, -3.466f, 27.912f }, 0xC000, 0x2E12, 0xC000 },
	{ { 45.732f, -4.106f, 25.766f }, 0x2091, 0x57AC, 0x2431 },
	{ { 54.776f, -4.746f, 19.698f }, 0x1068, 0x63B7, 0x17EF },
	{ { 60.808f, -5.386f, 10.631f }, 0x71D, 0x7198, 0x1334 },
	{ { 62.912f, -6.026f, -0.055f }, 0x0, 0x8000, 0x11ED },
	{ { 60.766f, -6.666f, -10.732f }, 0xF8E3, 0x8E68, 0x1334 },
	{ { 54.698f, -7.306f, -19.776f }, 0xEF98, 0x9C49, 0x17EF },
	{ { 45.631f, -7.946f, -25.808f }, 0xDF6F, 0xA854, 0x2431 },
	{ { 34.945f, -8.586f, -27.912f }, 0x4000, 0xD1EE, 0xC000 },
	{ { 24.268f, -9.226f, -25.766f }, 0x2091, 0xD7AD, 0xDBCF },
	{ { 15.224f, -9.866f, -19.698f }, 0x1068, 0xE3B8, 0xE811 },
	{ { 9.192f, -10.506f, -10.631f }, 0x71D, 0xF199, 0xECCC },
	{ { 7.088f, -11.146f, 0.055f }, 0x0, 0x0, 0xEE13 },
	{ { 9.234f, -11.786f, 10.732f }, 0xF8E3, 0xE67, 0xECCC },
	{ { 15.302f, -12.426f, 19.776f }, 0xEF98, 0x1C48, 0xE811 },
	{ { 24.369f, -13.066f, 25.808f }, 0xDF6E, 0x2853, 0xDBCF },
} ;

static VECTOR pillar_pos[PILLAR_MAX] = {
	{ 12.384f, 0.96f, -15.112f },
	{ 8.323f, 0.32f, -5.306f },
	{ 8.323f, -0.32f, 5.306f },
	{ 12.384f, -0.96f, 15.112f },
	{ -0.587f, 0.96f, -23.778f },
	{ -6.978f, 0.32f, -8.35f },
	{ -6.978f, -0.32f, 8.35f },
	{ -0.587f, -0.96f, 23.778f },
} ;

/* the neon tubes, a side at a time */
static STAND tube_tbl[TUBE_MAX] = {
	{ { 9.168f, 0.457f, 10.7f }, 0x1000 },
	{ { 10.786f, 0.245f, 13.98f }, 0x1555 },
	{ { 7.993f, 0.67f, 7.237f }, 0xAAA },
	{ { 9.168f, 1.737f, -10.7f }, 0xF000 },
	{ { 7.04f, 1.097f, 0.0f }, 0x0 },
	{ { 7.279f, 0.885f, 3.65f }, 0x555 },
	{ { 7.279f, 1.31f, -3.65f }, 0xFAAB },
	{ { 10.786f, 1.95f, -13.98f }, 0xEAAB },
	{ { 7.993f, 1.525f, -7.237f }, 0xF556 },
	{ { 12.818f, 2.162f, -17.021f }, 0xE556 },
	{ { 12.818f, 0.03f, 17.021f }, 0x1AAA },
	{ { -6.532f, 0.882f, 5.468f }, 0x555 },
	{ { -6.532f, 1.314f, -5.468f }, 0xFAAB },
	{ { -6.89f, 1.098f, 0.0f }, 0x0 },
	{ { -1.278f, 0.242f, 20.945f }, 0x1555 },
	{ { -5.463f, 0.674f, 10.842f }, 0xAAA },
	{ { -3.701f, 0.458f, 16.031f }, 0x1000 },
	{ { -5.463f, 1.522f, -10.842f }, 0xF556 },
	{ { -1.278f, 1.954f, -20.945f }, 0xEAAB },
	{ { -3.701f, 1.738f, -16.031f }, 0xF000 },
	{ { 1.766f, 2.162f, -25.501f }, 0xE556 },
	{ { 1.766f, 0.035f, 25.501f }, 0x1AAA },
} ;

static STAND post_tbl[POST_MAX] = {
	{ { 16.67f, 1.2f, -20.901f }, 0x5D55 },
	{ { 14.099f, 0.96f, -18.33f }, 0x62AA },
	{ { 10.067f, 0.56f, -12.296f }, 0x6D55 },
	{ { 8.675f, 0.32f, -8.936f }, 0x72AA },
	{ { 7.26f, -0.08f, -1.818f }, 0x7D55 },
	{ { 7.26f, -0.32f, 1.818f }, 0x82AB },
	{ { 8.675f, -0.72f, 8.936f }, 0x8D56 },
	{ { 10.067f, -0.96f, 12.296f }, 0x92AB },
	{ { 14.099f, -1.36f, 18.33f }, 0x9D56 },
	{ { 16.67f, -1.6f, 20.901f }, 0xA2AB },
	{ { 7.176f, 1.2f, -31.728f }, 0xDD56 },
	{ { 3.272f, 0.96f, -27.824f }, 0xE2AB },
	{ { -2.848f, 0.56f, -18.665f }, 0xED56 },
	{ { -4.96f, 0.32f, -13.565f }, 0xF2AB },
	{ { -7.11f, -0.08f, -2.76f }, 0xFD56 },
	{ { -7.11f, -0.32f, 2.76f }, 0x2AA },
	{ { -4.96f, -0.72f, 13.565f }, 0xD55 },
	{ { -2.848f, -0.96f, 18.665f }, 0x12AA },
	{ { 3.272f, -1.36f, 27.824f }, 0x1D55 },
	{ { 7.176f, -1.6f, 31.728f }, 0x22AA },
} ;

/* the kinds of the posts, by the part of the gallery the fighters are in (side): 0 is OBJ_POST_A1 or 2, 1 _B and 2 _C */
static Uint8 post_kind_a[POST_MAX] = { 1, 1, 0, 0, 2, 2, 2, 2, 2, 2, 1, 1, 0, 0, 2, 2, 2, 2, 2, 2 } ;

static Uint8 post_kind_b[POST_MAX] = { 1, 1, 1, 1, 0, 0, 2, 2, 2, 2, 1, 1, 1, 1, 0, 0, 2, 2, 2, 2 } ;

static Uint8 post_kind_c[POST_MAX] = { 1, 1, 1, 1, 1, 1, 0, 0, 2, 2, 1, 1, 1, 1, 1, 1, 0, 0, 2, 2 } ;

static Uint8 post_kind_d[POST_MAX] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } ;

/* the models the lights are worked out for */
static Sint32 light_no[PRE_MAX] = {
	2, 3, 4, 5, 6, 7, 40, 42, 44, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86,
	87, 88, 89, 90, 91, 92, 93, 94, 95, 96, 97, 98, 99, 100, 101, 106, 107, 108, 109, 110,
	111, 112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128, 129, 130,
	131, 132, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143, 144, 145, 146, 147, 148, 149, 150,
	151, 152, 153, 154, 155, 156, 157, 158, 159, 160, 161, 162, 163, 164, 165, 166, 167, 168, 169, 170,
	171, 172, 173, 174, 175, 176, 177, 178, 183, 184, 185, 186, 187, 188, 189, 190, 191, 192, 193, 194,
	195, 196, 197, 198, 199, 200, 201, 202, 203, 204, 205, 206, 207, 208, 209, 210, 211, 212,
} ;

/* the neon tubes: of the last four, OBJ_TUBE1 and OBJ_TUBE2 are drawn by tube_tbl, 57 and 59 not at all */
static Sint32 blend_no[BLEND_MAX] = { 102, 103, 104, 105, 179, 180, 181, 182, 56, 58, 57, 59 } ;

static Sint32 draw_no2[DRAW2_MAX] = {
	8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27,
	28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39,
} ;

static Sint32 pillar_no_a[PILLAR_MAX] = { 121, 147, 168, 177, 124, 150, 171, 178 } ;

static Sint32 pillar_no_b[PILLAR_MAX] = { 122, 145, 168, 177, 125, 148, 171, 178 } ;

static Sint32 pillar_no_c[PILLAR_MAX] = { 122, 146, 166, 177, 125, 149, 169, 178 } ;

static Sint32 pillar_no_d[PILLAR_MAX] = { 121, 145, 166, 177, 124, 148, 169, 178 } ;

/* the bays, each with its girders and its lit roof, drawn where the camera looks their way */
static Sint32 bay_no_a[4] = { 83, 183, 184, 205 } ;
static Sint32 bay_no_b[2] = { 84, 185 } ;
static Sint32 bay_no_c[2] = { 85, 186 } ;
static Sint32 bay_no_d[2] = { 86, 187 } ;
static Sint32 bay_no_e[2] = { 87, 188 } ;
static Sint32 bay_no_f[2] = { 88, 189 } ;
static Sint32 bay_no_g[2] = { 89, 190 } ;
static Sint32 bay_no_h[2] = { 90, 191 } ;
static Sint32 bay_no_i[2] = { 91, 192 } ;
static Sint32 bay_no_j[2] = { 92, 193 } ;
static Sint32 bay_no_k[3] = { 93, 94, 194 } ;

/* the bright frames of the screens */
static Sint32 neon_no[NEON_MAX] = { 41, 43, 45 } ;

static Sint32 draw_no[DRAW_MAX] = {
	3, 4, 5, 6, 7, 76, 78, 80, 82, 98, 97, 95, 100, 101, 96, 99, 172, 173, 174, 175,
	176, 195, 196, 197, 198, 199, 201, 203, 207, 208, 209, 210, 211, 212,
} ;

static Sint32 side_no_a[SIDE_OBJ_MAX] = { 106, 109, 112, 115, 118, 129, 132, 135, 139, 144, 153, 156, 159, 162, 165 } ;

static Sint32 side_no_b[SIDE_OBJ_MAX] = { 107, 110, 113, 116, 119, 127, 130, 133, 137, 142, 153, 156, 159, 162, 165 } ;

static Sint32 side_no_c[SIDE_OBJ_MAX] = { 107, 110, 113, 116, 119, 128, 131, 134, 138, 143, 151, 154, 157, 160, 163 } ;

static Sint32 side_no_d[SIDE_OBJ_MAX] = { 106, 109, 112, 115, 118, 127, 130, 133, 137, 142, 151, 154, 157, 160, 163 } ;

/* the great screens, in two layers, and the walls they hang on */
static Sint32 screen_no[3] = { 60, 62, 64 } ;

static Sint32 screen_no2[3] = { 61, 63, 65 } ;

static Sint32 front_no[3] = { 40, 42, 44 } ;

/* the smoke's models, by the frame */
static Sint32 smoke_no[SMOKE_TIME] = {
	213, 224, 229, 230, 231, 232, 233, 234, 235, 214, 215, 216, 216, 217, 217, 218, 218, 219, 219, 220,
	220, 221, 221, 222, 222, 223, 225, 226, 227, 228,
} ;

/* only the first eight are picked from */
static Sint32 spark_no[10] = { 236, 236, 236, 236, 236, 237, 237, 237, 237, 237 } ;

/* the frames of the animations, where their textures are not in order */
static Uint8 frame_a[ANIM_A] = { 15, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14 } ;

static Uint8 frame_c[23] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 0, 20, 21, 22 } ;

static Uint8 frame_b[10] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 0 } ;

static Uint8 frame_d[5] = { 4, 0, 2, 3, 1 } ;

static void obj_anim( Sint32 *obj, Sint32 kind ) ;
static void side_set( void ) ;
static void bay_draw( void ) ;
static void run_draw( void ) ;
static void side_draw( void ) ;
static void pillar_draw( void ) ;
static void tube_replay( void ) ;
static void tube_ck( void ) ;
static void burst_main( void ) ;
static void smoke_draw( void ) ;
static void flash_draw( void ) ;
static void chip_init( void ) ;
static void chip_main( void ) ;
static void spark_init( void ) ;
static void spark_main( void ) ;
static void post_set( void ) ;
static void light_draw( void ) ;
static void stg_spot_init( void ) ;
static void front_draw( void ) ;

void stg20_init( Sint32 slot )
{
	Sint32 i ;
	Sint32 *no ;
	REC *r ;
	Sint32 *obj ;
	STG_STRIP *p, *s ;
	Uint32 *q ;

	stg20_obj = &stg_obj[slot][0] ;
	no = blend_no ;
	i = BLEND_MAX ;
	while( i ) {
		obj_blend_set( stg20_obj[*no], BLEND_SRC_ALPHA, BLEND_ONE ) ;
		no ++ ;
		i -- ;
	}
	for( i = 0 ; i < LIGHT_MAX ; i ++ ) light_ang[i] = nlRand() ;
	if( fight_stat != FS_REPLAY ) {
		r = rec ;
		i = REC_MAX ;
		while( i ) {
			r->wait = 0 ;
			r->who = 0 ;
			r ++ ;
			i -- ;
		}
		rec_no = 0 ;
	}
	side = SIDE_MID ;
	run_cnt = 0 ;
	anim_cnt = 2 ;
	anim_cnt2 = 0 ;
	anim_cnt3 = 100 ;
	for( i = 0 ; i < TUBE_MAX ; i ++ ) tube_off[i] = 0 ;
	burst.state = BURST_NONE ;
	burst.time = 0 ;
	burst_wait = 0 ;
	STG_TEX_GET( stg20_obj[OBJ_TEX_A], tex ) ;
	for( i = 0 ; i < ANIM_A ; i ++ ) anim_a[i] = tex[frame_a[i]] ;
	q = anim_b ;
	STG_TEX_GET( stg20_obj[OBJ_TEX_B1], tex ) ;
	for( i = 0 ; i < 10 ; i ++, q ++ ) *q = tex[i] ;
	STG_TEX_GET( stg20_obj[OBJ_TEX_B2], tex ) ;
	for( i = 0 ; i < 10 ; i ++, q ++ ) *q = tex[i] ;
	STG_TEX_GET( stg20_obj[OBJ_TEX_B3], tex ) ;
	for( i = 0 ; i < 11 ; i ++, q ++ ) *q = tex[i] ;
	STG_TEX_GET( stg20_obj[OBJ_TEX_B4], tex ) ;
	for( i = 0 ; i < 40 ; i ++, q ++ ) *q = tex[i] ;
	STG_TEX_GET( stg20_obj[OBJ_TEX_B5], tex ) ;
	for( i = 0 ; i < 13 ; i ++, q ++ ) *q = tex[i] ;
	STG_TEX_GET( stg20_obj[OBJ_TEX_B8], tex ) ;
	for( i = 0 ; i < 10 ; i ++, q ++ ) *q = tex[frame_b[i]] ;
	STG_TEX_GET( stg20_obj[OBJ_TEX_B6], tex ) ;
	for( i = 0 ; i < 23 ; i ++, q ++ ) *q = tex[frame_c[i]] ;
	STG_TEX_GET( stg20_obj[OBJ_TEX_B7], tex ) ;
	for( i = 0 ; i < 5 ; i ++, q ++ ) *q = tex[frame_d[i]] ;
	stg_spot_init() ;
	STG_LIGHT_INIT( 0.7f, 0, 0x1330, 1.0f, 1.0f, 1.0f ) ;
}

/* draw a list of the stage's models */
#define LIST_PUT( list, max ) \
	no = list ; \
	i = ( max ) ; \
	while( i ) { \
		( *put_func )( stg20_obj[*no] ) ; \
		no ++ ; \
		i -- ; \
	}

void stg20_main( Sint32 slot )
{
	Sint32 i ;
	Sint32 *no ;
	Float level ;
	Sint32 **obj ;
	STAND *p ;
	POST *q ;
	VECTOR v ;
	Uint16 *ang ;

	nlObjPutSetVtxColorMode( 1 ) ;
	stg20_obj = &stg_obj[slot][0] ;
	lit_func = obj_put_lit ;
	put_func = obj_put ;
	stg_light_put() ;
	side_set() ;
	if( fight_stat != FS_REPLAY ) {
		tube_ck() ;
		for( i = 0 ; i < TUBE_MAX ; i ++ ) rec[rec_no].off[i] = tube_off[i] ;
		rec_no = ( rec_no + 1 ) % REC_MAX ;
	}
	else {
		rec_now = &rec[( rec_no + replay_frame ) % REC_MAX] ;
		tube_replay() ;
	}
	nlPushMatrix( NULL ) ;
	nlTranslate( 0.0f, 1.0f, 0.0f ) ;
	mtx_store_d( &stg20_mtx ) ;
	burst_main() ;
	mtx_load_d( &stg20_mtx ) ;
	( *lit_func )( stg20_obj[OBJ_SET_LIT] ) ;
	LIST_PUT( draw_no, DRAW_MAX ) ;
	side_draw() ;
	bay_draw() ;
	level = 0.8f + nlRandom() * 0.2f ;
	fade_color_set( level, level, level ) ;
	LIST_PUT( neon_no, NEON_MAX ) ;
	stg_light_put() ;
	LIST_PUT( draw_no2, DRAW2_MAX ) ;
	front_draw() ;
	no = screen_no ;
	i = 3 ;
	while( i ) {
		obj_anim( stg20_obj[*no], ANIM_KIND_B ) ;
		( *put_func )( stg20_obj[*no] ) ;
		no ++ ;
		i -- ;
	}
	no = screen_no2 ;
	i = 3 ;
	while( i ) {
		obj_anim( stg20_obj[*no], ANIM_KIND_B2 ) ;
		obj_put_a( stg20_obj[*no], 0.3f ) ;
		no ++ ;
		i -- ;
	}
	no = blend_no ;
	i = BLEND_MAX ;
	while( i ) {
		obj_anim( stg20_obj[*no], ANIM_KIND_A ) ;
		no ++ ;
		i -- ;
	}
	LIST_PUT( blend_no, 8 ) ;
	obj = tube_obj ;
	i = TUBE_MAX / 2 ;
	while( i ) {
		*obj ++ = stg20_obj[OBJ_TUBE1] ;
		i -- ;
	}
	i = TUBE_MAX / 2 ;
	while( i ) {
		*obj ++ = stg20_obj[OBJ_TUBE2] ;
		i -- ;
	}
	obj = tube_obj ;
	p = tube_tbl ;
	i = TUBE_MAX ;
	while( i ) {
		mtx_load_d( &stg20_mtx ) ;
		nlTranslateV( &p->pos ) ;
		mtx_rot_y( p->ang ) ;
		( *lit_func )( *obj ) ;
		p ++ ;
		obj ++ ;
		i -- ;
	}
	post_set() ;
	fade_color_set( 1.0f, 1.0f, 0.88f ) ;
	nlObjPutSetGlobalAmbience( 0.7f ) ;
	v.x = -0.722f ;
	v.y = 0.29f ;
	v.z = 0.628f ;
	stg_light_set( &v ) ;
	q = post ;
	p = post_tbl ;
	i = POST_MAX / 2 ;
	while( i ) {
		mtx_load_d( &stg20_mtx ) ;
		nlTranslateV( &p->pos ) ;
		mtx_rot_y( p->ang ) ;
		if( !q->hide ) ( *lit_func )( q->obj ) ;
		q ++ ;
		p ++ ;
		i -- ;
	}
	v.x = 0.957f ;
	v.y = 0.29f ;
	v.z = 0.019f ;
	stg_light_set( &v ) ;
	i = POST_MAX / 2 ;
	while( i ) {
		mtx_load_d( &stg20_mtx ) ;
		nlTranslateV( &p->pos ) ;
		mtx_rot_y( p->ang ) ;
		if( !q->hide ) ( *lit_func )( q->obj ) ;
		q ++ ;
		p ++ ;
		i -- ;
	}
	stg_light_put() ;
	pillar_draw() ;
	if( poly_load < 4 ) {
		run_draw() ;
		mtx_load_d( &stg20_mtx ) ;
		nlTranslate( 80.0f, 110.0f, -400.0f ) ;
		mtx_rot_y( cam_ang_y + 0x8000 ) ;
		mtx_rot_x( -cam_ang_x ) ;
		obj_put_lit( stg20_obj[OBJ_MOON] ) ;
		light_draw() ;
	}
	nlPopMatrix( 1 ) ;
	if( !game_hold ) {
		anim_cnt ++ ;
		if( anim_cnt >= ANIM_A * 2 ) anim_cnt = 2 ;
		anim_cnt2 ++ ;
		if( anim_cnt2 >= ANIM_B * 4 ) anim_cnt2 = 0 ;
		anim_cnt3 ++ ;
		if( anim_cnt3 >= ANIM_B * 4 ) anim_cnt3 = 0 ;
		run_cnt ++ ;
		if( run_cnt >= RUN_MAX * 3 ) run_cnt = 0 ;
		ang = light_ang ;
		i = LIGHT_MAX ;
		while( i ) {
			*ang += 0x200 ;
			ang ++ ;
			i -- ;
		}
	}
}

/* give a model its frame's texture. kind: the animation. */
static void obj_anim( Sint32 *obj, Sint32 kind )
{
	STG_STRIP *p, *s ;
	Uint32 adr ;

	p = OBJ_STRIP( obj ) ;
	while( p->pcw ) {
		s = p ;
		p = s + 1 ;
		if( kind == ANIM_KIND_A ) adr = anim_a[anim_cnt / 2] ;
		else if( kind == ANIM_KIND_B ) adr = anim_b[anim_cnt2 / 4] ;
		else if( kind == ANIM_KIND_B2 ) adr = anim_b[anim_cnt3 / 4] ;
		STG_TEX_SET( s, adr ) ;
		STG_STRIP_SKIP( p, s ) ;
	}
}

/* which side of the gallery the fighters are on, and how far the camera is from its middle */
static void side_set( void )
{
	VECTOR v ;

	v.x = ( pl_info[0].x + pl_info[1].x ) * 0.5f - MID_X ;
	v.z = ( pl_info[0].z + pl_info[1].z ) * 0.5f ;
	if( 0.0f == v.x ) v.x = 0.000001f ;
	side_ang = fatan2( v.z, v.x ) & 0xFFFF ;
	if( game_state == GS_SELECT || ( game_state == GS_ATTRACT && attract_scene == SCENE_VIEW ) ) side = SIDE_DEMO ;
	else if( side_ang > 0x8800 ) side = SIDE_NZ ;
	else if( side_ang < 0x7800 ) side = SIDE_PZ ;
	else side = SIDE_MID ;
	v.x = cam_x - MID_X ;
	v.y = 0.0f ;
	v.z = cam_z ;
	cam_dist = nlScalor( &v ) ;
}

/* the bays that lie the way the camera looks */
static void bay_draw( void )
{
	Sint32 i ;
	Sint32 *no ;

	if( cam_ang_y < 0xCE00 && cam_ang_y > 0x6E00 ) {
		OBJ_LIST_PUT( ( *put_func ), stg20_obj, bay_no_a, 4 ) ;
	}
	if( cam_ang_y < 0xCE00 && cam_ang_y > 0x7800 ) {
		OBJ_LIST_PUT( ( *put_func ), stg20_obj, bay_no_b, 2 ) ;
	}
	if( cam_ang_y < 0xD000 && cam_ang_y > 0x8000 ) {
		OBJ_LIST_PUT( ( *put_func ), stg20_obj, bay_no_c, 2 ) ;
	}
	if( cam_ang_y < 0xD600 && cam_ang_y > 0x8D00 ) {
		OBJ_LIST_PUT( ( *put_func ), stg20_obj, bay_no_d, 2 ) ;
	}
	if( cam_ang_y < 0xDD00 && cam_ang_y > 0x9300 ) {
		OBJ_LIST_PUT( ( *put_func ), stg20_obj, bay_no_e, 2 ) ;
	}
	if( cam_ang_y < 0xE400 && cam_ang_y > 0x9C00 ) {
		OBJ_LIST_PUT( ( *put_func ), stg20_obj, bay_no_f, 2 ) ;
	}
	if( cam_ang_y < 0xEB00 && cam_ang_y > 0xA000 ) {
		OBJ_LIST_PUT( ( *put_func ), stg20_obj, bay_no_g, 2 ) ;
	}
	if( cam_ang_y < 0xF300 && cam_ang_y > 0xA800 ) {
		OBJ_LIST_PUT( ( *put_func ), stg20_obj, bay_no_h, 2 ) ;
	}
	if( cam_ang_y > 0xAE00 ) {
		OBJ_LIST_PUT( ( *put_func ), stg20_obj, bay_no_i, 2 ) ;
	}
	if( cam_ang_y < 0x500 || cam_ang_y > 0xB000 ) {
		OBJ_LIST_PUT( ( *put_func ), stg20_obj, bay_no_j, 2 ) ;
	}
	if( cam_ang_y < 0x1000 || cam_ang_y > 0xB000 ) {
		OBJ_LIST_PUT( ( *put_func ), stg20_obj, bay_no_k, 3 ) ;
	}
}

/* the light that runs around, and its tail */
static void run_draw( void )
{
	Sint32 n ;
	Sint32 *obj ;
	RUN *p ;
	Float scale ;

	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	n = run_cnt / 3 ;
	obj = stg20_obj[OBJ_RUN] ;
	p = &run_tbl[n] ;
	mtx_load_d( &stg20_mtx ) ;
	nlTranslateV( &p->pos ) ;
	mtx_rot_z( p->rz ) ;
	mtx_rot_y( p->ry ) ;
	mtx_rot_x( p->rx ) ;
	obj_put_lit_a( obj, 0.9f ) ;
	if( n >= RUN_TAIL ) {
		scale = 1.0f ;
		p -- ;
		n = RUN_TAIL ;
		while( n ) {
			scale -= 1.0f / 6 ;
			mtx_load_d( &stg20_mtx ) ;
			nlTranslateV( &p->pos ) ;
			mtx_rot_z( p->rz ) ;
			mtx_rot_y( p->ry ) ;
			mtx_rot_x( p->rx ) ;
			nlScale( scale, scale, scale ) ;
			obj_put_lit_a( obj, 0.9f ) ;
			p -- ;
			n -- ;
		}
	}
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
}

static void side_draw( void )
{
	Sint32 *no ;
	Sint32 i ;

	switch( side ) {
	case SIDE_NZ :
		no = side_no_a ;
		break ;
	case SIDE_MID :
		no = side_no_b ;
		break ;
	case SIDE_PZ :
		no = side_no_c ;
		break ;
	case SIDE_DEMO :
		no = side_no_d ;
		break ;
	}
	i = SIDE_OBJ_MAX ;
	while( i ) {
		( *put_func )( stg20_obj[*no] ) ;
		no ++ ;
		i -- ;
	}
}

/* the pillars that don't stand before the camera */
static void pillar_draw( void )
{
	Sint32 *no ;
	Uint8 *off ;
	Sint32 i ;

	switch( side ) {
	case SIDE_NZ :
		no = pillar_no_a ;
		break ;
	case SIDE_MID :
		no = pillar_no_b ;
		break ;
	case SIDE_PZ :
		no = pillar_no_c ;
		break ;
	case SIDE_DEMO :
		no = pillar_no_d ;
		break ;
	}
	off = pillar_off ;
	mtx_load_d( &stg20_mtx ) ;
	i = PILLAR_MAX ;
	while( i ) {
		if( *off == 0 ) ( *lit_func )( stg20_obj[*no] ) ;
		no ++ ;
		off ++ ;
		i -- ;
	}
}

/* the burst goes across the gallery from tube no */
#define BURST_ANG_SET( no ) \
	if( ( no ) < TUBE_MAX / 2 ) burst.ang = tube_tbl[no].ang + 0xC000 ; \
	else burst.ang = tube_tbl[no].ang + 0x4000

/* the burst is at player pl; and it begins, and blows what is near */
#define BURST_POS_SET( pl ) \
	burst.pos.x = BODY_POS( pl )->x ; \
	burst.pos.y = BODY_POS( pl )->y ; \
	burst.pos.z = BODY_POS( pl )->z

#define BURST_SET( pl ) \
	BURST_POS_SET( pl ) ; \
	blow_pos.x = burst.pos.x ; \
	blow_pos.y = burst.pos.y ; \
	blow_pos.z = burst.pos.z ; \
	blow_on = 1 ; \
	burst.state = BURST_NEW

/* the tubes as they were in the frame a replay shows */
static void tube_replay( void )
{
	Sint32 i, n ;
	VECTOR v ;

	blow_on = 0 ;
	if( replay_frame == ( rec_last + 1 ) % REC_MAX ) {
		if( rec_now->who == 1 ) {
			BURST_SET( 0 ) ;
		}
		else if( rec_now->who == 2 ) {
			BURST_SET( 1 ) ;
		}
	}
	if( rec_last == ( replay_frame + 1 ) % REC_MAX ) burst.state = BURST_NONE ;
	n = 0 ;
	for( i = 0 ; i < TUBE_MAX ; i ++ ) {
		tube_off[i] = rec_now->off[i] ;
		if( rec_now->off[i] ) n = i ;
	}
	BURST_ANG_SET( n ) ;
	burst_wait = rec_now->wait ;
	rec_last = replay_frame ;
}

/* break the tube a fighter is thrown at */
static void tube_ck( void )
{
	Sint32 i, n ;
	STAND *p ;
	Float min, len ;
	VECTOR d, v ;

	blow_on = 0 ;
	if( fight_stat == FS_RESULT && fight_stat_old != FS_RESULT && burst_wait == 0 ) burst.state = BURST_NONE ;
	if( fight_stat == FS_START && fight_stat_old != FS_START ) {
		burst.state = BURST_NONE ;
		burst.time = 0 ;
		burst_wait = 0 ;
		for( i = 0 ; i < TUBE_MAX ; i ++ ) tube_off[i] = 0 ;
	}
	if( pl_info[0].wall_touch == WT_BREAK || pl_info[0].slam == SLAM_WALL ) {
		v.x = pl_info[0].x ;
		v.y = pl_info[0].y ;
		v.z = pl_info[0].z ;
		BURST_POS_SET( 0 ) ;
		rec[rec_no].who = 1 ;
	}
	else if( pl_info[1].wall_touch == WT_BREAK || pl_info[1].slam == SLAM_WALL ) {
		v.x = pl_info[1].x ;
		v.y = pl_info[1].y ;
		v.z = pl_info[1].z ;
		BURST_POS_SET( 1 ) ;
		rec[rec_no].who = 2 ;
	}
	else {
		rec[rec_no].who = 0 ;
		return ;
	}
	for( i = 0 ; i < TUBE_MAX ; i ++ ) tube_off[i] = 0 ;
	min = 10000.0f ;
	n = 0 ;
	p = tube_tbl ;
	i = TUBE_MAX ;
	while( i ) {
		d.x = v.x - p->pos.x ;
		d.y = v.y - p->pos.y ;
		d.z = v.z - p->pos.z ;
		len = nlScalor2( &d ) ;
		if( min > len ) {
			n = TUBE_MAX - i ;
			min = len ;
		}
		p ++ ;
		i -- ;
	}
	tube_off[n] = 1 ;
	BURST_ANG_SET( n ) ;
	burst.state = BURST_NEW ;
	blow_pos.x = burst.pos.x ;
	blow_pos.y = burst.pos.y ;
	blow_pos.z = burst.pos.z ;
	blow_on = 1 ;
}

/* the burst at a tube, a step of burst.state at a time */
static void burst_main( void )
{
	VECTOR v ;

	switch( burst.state ) {
	case BURST_NONE :
		break ;
	case BURST_NEW :
		burst.time = 2 ;
		burst.state = BURST_WAIT ;
		burst_wait = BURST_WAIT_TIME ;
		stg_burst = STG_BURST_ON ;
		break ;
	case BURST_WAIT :
		if( !game_hold ) burst.time -- ;
		if( burst.time == 0 ) {
			burst.smoke = SMOKE_TIME ;
			burst.unk_0C = -0.15f ;
			burst.unk_10 = 0.99f ;
			burst.time = 90 ;
			burst.state = BURST_ON ;
			chip_init() ;
			spark_init() ;
			flash_time = FLASH_TIME ;
			snd_se( SE_BREAK ) ;
		}
		stg_burst = STG_BURST_ON ;
		break ;
	case BURST_ON :
		if( !game_hold ) {
			burst.time -- ;
			if( !burst.time ) burst.state = BURST_END ;
		}
		if( burst.time > 60 ) stg_burst = STG_BURST_ON ;
		break ;
	case BURST_END :
		break ;
	}
	if( burst.state == BURST_ON ) {
		if( burst.time ) {
			if( burst.time < 89 ) {
				if( burst.smoke ) smoke_draw() ;
			}
			flash_draw() ;
			chip_main() ;
			spark_main() ;
		}
	}
	if( fight_stat != FS_REPLAY && !game_hold ) {
		if( burst_wait ) burst_wait -- ;
	}
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
}

static void smoke_draw( void )
{
	register Uint16 t ;
	Float y, a, r, len ;
	VECTOR pos, v ;

	nlObjPutSetTrnslMode( BLEND_INV_COLOR, BLEND_ONE ) ;
	t = burst.smoke ;
	y = -1.5f + ( SMOKE_TIME - t ) * ( 0.3f / SMOKE_TIME ) ;
	if( t < 20 ) a = t * 0.05f ;
	else a = 0.99f ;
	pos.x = burst.pos.x ;
	pos.y = burst.pos.y + y ;
	pos.z = burst.pos.z ;
	v.x = pos.x - cam_x ;
	v.y = pos.y - cam_y ;
	v.z = pos.z - cam_z ;
	len = nlScalor( &v ) ;
	r = ( len - 0.5f ) / len ;
	pos.x = cam_x + v.x * r ;
	pos.y = cam_y + v.y * r ;
	pos.z = cam_z + v.z * r ;
	mtx_load_d( &view_mtx ) ;
	nlTranslate( pos.x, pos.y, pos.z ) ;
	mtx_rot_y( cam_ang_y ) ;
	mtx_rot_x( -cam_ang_x ) ;
	mtx_scale_xy( 0.65f, 0.65f ) ;
	obj_put_lit_a( stg20_obj[smoke_no[SMOKE_TIME - t]], a ) ;
	if( !game_hold ) {
		if( burst.smoke ) burst.smoke -- ;
	}
}

static void flash_draw( void )
{
	Sint32 t ;
	Float scale, a, r, len ;
	VECTOR pos, v ;

	if( !game_hold ) {
		if( flash_time ) flash_time -- ;
	}
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	if( flash_time ) {
		t = FLASH_TIME - flash_time ;
		scale = 0.2f + ( t - 1 ) * 0.4f ;
		if( t < 3 ) a = 0.99f ;
		else a = 0.99f - ( t - 3 ) * ( 0.99f * ( 1.0f / 12.0f ) ) ;
		v.x = burst.pos.x - cam_x ;
		v.y = burst.pos.y - cam_y + 0.3f ;
		v.z = burst.pos.z - cam_z ;
		len = nlScalor( &v ) ;
		r = 0.45f / len ;
		pos.x = cam_x + v.x * r ;
		pos.y = cam_y + v.y * r ;
		pos.z = cam_z + v.z * r ;
		mtx_load_d( &view_mtx ) ;
		nlTranslate( pos.x, pos.y, pos.z ) ;
		mtx_rot_y( cam_ang_y ) ;
		mtx_rot_x( -cam_ang_x ) ;
		mtx_scale_xy( scale, scale ) ;
		scale_set( 20.0f ) ;
		obj_put_lit_a( efc_obj[EFC_FLASH], a ) ;
	}
}

/* the chips of a burst tube: streaks out the way it faces, which grow to a length and fade */
static void chip_init( void )
{
	CHIP *p ;
	Sint32 i ;
	VECTOR d, dir ;
	Float s, c ;

	s = fsca_sin( burst.ang ) ;
	c = fsca_cos( burst.ang ) ;
	dir.x = s * 1.0f ;
	dir.z = c * 1.0f ;
	p = chip ;
	i = CHIP_MAX ;
	while( i ) {
		if( i < CHIP_MAX / 2 ) {
			d.x = -( dir.z * ( nlRandom() - 0.5f ) ) ;
			d.y = ( nlRandom() - 0.5f ) * 1.5f ;
			d.z = dir.x * ( nlRandom() - 0.5f ) ;
		}
		else {
			d.x = dir.z * ( nlRandom() - 0.5f ) ;
			d.y = ( nlRandom() - 0.5f ) * 1.5f ;
			d.z = -( dir.x * ( nlRandom() - 0.5f ) ) ;
		}
		p->pos.x = burst.pos.x + d.x * 0.5f ;
		p->pos.y = burst.pos.y + d.y * 0.6f + 0.15f ;
		p->pos.z = burst.pos.z + d.z * 0.5f ;
		p->end.x = burst.pos.x + dir.x * 4.0f + d.x ;
		p->end.y = burst.pos.y + d.y * 3.0f ;
		p->end.z = burst.pos.z + dir.z * 4.0f + d.z ;
		p->v.x = d.x * 0.3f ;
		p->v.y = d.y * 0.3f ;
		p->v.z = d.z * 0.3f ;
		p->len = nlRandom() * 0.8f ;
		p->alpha = 1.0f ;
		p->fade = 0.06f + nlRandom() * 0.03f ;
		p->time = 50 ;
		p ++ ;
		i -- ;
	}
}

static void chip_main( void )
{
	CHIP *p ;
	Sint32 i ;
	VECTOR n, v, dir ;
	MATRIX m ;

	if( !game_hold ) {
		p = chip ;
		i = CHIP_MAX ;
		while( i ) {
			if( p->time ) {
				p->end.x += p->v.x ;
				p->end.y += p->v.y ;
				p->end.z += p->v.z ;
				p->len += 0.5f ;
				if( p->len > 4.0f ) {
					p->len = 4.0f ;
					if( p->alpha > 0.0f ) p->alpha -= p->fade ;
				}
				p->time -- ;
			}
			p ++ ;
			i -- ;
		}
	}
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	p = chip ;
	i = CHIP_MAX ;
	while( i ) {
		if( p->time ) {
			v.x = cam_x - p->pos.x ;
			v.y = cam_y - p->pos.y ;
			v.z = cam_z - p->pos.z ;
			dir.x = p->end.x - p->pos.x ;
			dir.y = p->end.y - p->pos.y ;
			dir.z = p->end.z - p->pos.z ;
			vec_outer( &v, &dir, &n ) ;
			nlVoidUnitVector( &n ) ;
			nlVoidUnitVector( &dir ) ;
			nlUnitMatrix() ;
			mtx_store( &m ) ;
			m.m[0][0] = n.x ;
			m.m[0][1] = n.y ;
			m.m[0][2] = n.z ;
			m.m[2][0] = dir.x ;
			m.m[2][1] = dir.y ;
			m.m[2][2] = dir.z ;
			mtx_load_d( &view_mtx ) ;
			nlTranslate( p->pos.x, p->pos.y, p->pos.z ) ;
			mtx_mul_pref( &m ) ;
			nlScale( p->alpha * 0.3f, 1.0f, p->len ) ;
			scale_set( 3.0f ) ;
			obj_put_lit_a( stg20_obj[OBJ_CHIP], p->alpha ) ;
		}
		p ++ ;
		i -- ;
	}
}

/* its sparks, which fly out the way the tube faces and fall */
static void spark_init( void )
{
	SPARK *p ;
	Sint32 i ;
	VECTOR d, dir ;
	Float s, c ;

	s = fsca_sin( burst.ang ) ;
	c = fsca_cos( burst.ang ) ;
	dir.x = s * 1.0f ;
	dir.z = c * 1.0f ;
	p = spark ;
	i = SPARK_MAX ;
	while( i ) {
		if( i < SPARK_MAX / 2 ) {
			d.x = -( dir.z * ( nlRandom() - 0.5f ) ) ;
			d.y = ( nlRandom() - 0.5f ) * 1.3f ;
			d.z = dir.x * ( nlRandom() - 0.5f ) ;
		}
		else {
			d.x = dir.z * ( nlRandom() - 0.5f ) ;
			d.y = ( nlRandom() - 0.5f ) * 1.3f ;
			d.z = -( dir.x * ( nlRandom() - 0.5f ) ) ;
		}
		p->pos.x = burst.pos.x + d.x * 0.4f ;
		p->pos.y = burst.pos.y + d.y * 0.6f ;
		p->pos.z = burst.pos.z + d.z * 0.4f ;
		p->v.x = dir.x * ( 0.3f + nlRandom() * 0.7f ) * 0.3f + d.x * 0.15f ;
		p->v.y = d.y * 0.2f ;
		p->v.z = dir.z * ( 0.3f + nlRandom() * 0.7f ) * 0.3f + d.z * 0.15f ;
		p->w = 0.1f + nlRandom() * 0.15f ;
		p->h = 0.1f + nlRandom() * 0.15f ;
		p->alpha = 0.99999f ;
		p->no = spark_no[nlRand() % 8] ;
		p->max = SPARK_TIME ;
		p->time = 40 + nlRand() % 20 ;
		p ++ ;
		i -- ;
	}
}

static void spark_main( void )
{
	SPARK *p ;
	Sint32 i ;

	if( !game_hold ) {
		p = spark ;
		i = SPARK_MAX ;
		while( i ) {
			if( p->time ) {
				if( p->time < SPARK_TIME ) {
					p->pos.x += p->v.x ;
					p->pos.y += p->v.y ;
					p->pos.z += p->v.z ;
					p->v.x *= 0.995f ;
					p->v.y -= 0.001f ;
					p->v.z *= 0.995f ;
					p->alpha = ( Float )p->time / p->max - 0.00001f ;
				}
				p->time -- ;
			}
			p ++ ;
			i -- ;
		}
	}
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	p = spark ;
	i = SPARK_MAX ;
	while( i ) {
		if( p->time && p->time < SPARK_TIME ) {
			mtx_load_d( &view_mtx ) ;
			nlTranslate( p->pos.x, p->pos.y, p->pos.z ) ;
			mtx_rot_y( cam_ang_y ) ;
			mtx_rot_x( -cam_ang_x ) ;
			mtx_scale_xy( p->w, p->h ) ;
			obj_put_lit( stg20_obj[p->no] ) ;
		}
		p ++ ;
		i -- ;
	}
	fade_color_set( stg_fade.r, stg_fade.g, stg_fade.b ) ;
}

/* the posts' models, and which of them and the pillars stand before the camera or the fighters */
static void post_set( void )
{
	Uint8 *kind ;
	POST *q ;
	STAND *p ;
	VECTOR *r ;
	Sint32 i, j, n ;
	Float min, len ;
	VECTOR v, pos ;

	switch( side ) {
	case SIDE_NZ :
		kind = post_kind_a ;
		break ;
	case SIDE_MID :
		kind = post_kind_b ;
		break ;
	case SIDE_PZ :
		kind = post_kind_c ;
		break ;
	case SIDE_DEMO :
		kind = post_kind_d ;
		break ;
	}
	q = post ;
	for( i = 0 ; i < POST_MAX ; i ++ ) {
		if( *kind == 0 ) {
			if( i < POST_MAX / 2 ) q->obj = stg20_obj[OBJ_POST_A1] ;
			else q->obj = stg20_obj[OBJ_POST_A2] ;
		}
		else if( *kind == 1 ) {
			if( i < POST_MAX / 2 ) q->obj = stg20_obj[OBJ_POST_B1] ;
			else q->obj = stg20_obj[OBJ_POST_B2] ;
		}
		else {
			if( i < POST_MAX / 2 ) q->obj = stg20_obj[OBJ_POST_C1] ;
			else q->obj = stg20_obj[OBJ_POST_C2] ;
		}
		q->hide = 0 ;
		kind ++ ;
		q ++ ;
	}
	for( i = 0 ; i < PILLAR_MAX ; i ++ ) pillar_off[i] = 0 ;
	n = 0 ;
	if( cam_dist < 28.0f ) {
		j = 2 ;
		while( j ) {
			if( j == 2 ) {
				pos.x = cam_x ;
				pos.z = cam_z ;
			}
			else {
				pos.x = ( pl_info[0].x + pl_info[1].x ) * 0.5f ;
				pos.z = ( pl_info[0].z + pl_info[1].z ) * 0.5f ;
			}
			min = 1000000.0f ;
			p = &post_tbl[0] ;
			i = POST_MAX / 2 ;
			while( i ) {
				v.x = p->pos.x - pos.x ;
				v.y = 0.0f ;
				v.z = p->pos.z - pos.z ;
				len = nlScalor2( &v ) ;
				if( min > len ) {
					min = len ;
					n = POST_MAX / 2 - i ;
				}
				p ++ ;
				i -- ;
			}
			post[n].alpha = 1.0f ;
			post[n].hide = 1 ;
			j -- ;
		}
	}
	else if( cam_dist > 42.0f ) {
		j = 2 ;
		while( j ) {
			if( j == 2 ) {
				pos.x = cam_x ;
				pos.z = cam_z ;
			}
			else {
				pos.x = ( pl_info[0].x + pl_info[1].x ) * 0.5f ;
				pos.z = ( pl_info[0].z + pl_info[1].z ) * 0.5f ;
			}
			min = 1000000.0f ;
			p = &post_tbl[POST_MAX / 2] ;
			i = POST_MAX / 2 ;
			while( i ) {
				v.x = p->pos.x - pos.x ;
				v.y = 0.0f ;
				v.z = p->pos.z - pos.z ;
				len = nlScalor2( &v ) ;
				if( min > len ) {
					min = len ;
					n = POST_MAX - i ;
				}
				p ++ ;
				i -- ;
			}
			post[n].alpha = 1.0f ;
			post[n].hide = 1 ;
			j -- ;
		}
	}
	else return ;
	n = 0 ;
	min = 1000000.0f ;
	r = pillar_pos ;
	i = PILLAR_MAX ;
	while( i ) {
		v.x = r->x - cam_x ;
		v.y = r->y - cam_y ;
		v.z = r->z - cam_z ;
		len = nlScalor2( &v ) ;
		if( min > len ) {
			min = len ;
			n = PILLAR_MAX - i ;
		}
		r ++ ;
		i -- ;
	}
	pillar_off[n] = 1 ;
}

/* the town's lights */
static void light_draw( void )
{
	VECTOR *p ;
	Uint16 *ang ;
	Sint32 *obj ;
	Sint32 i ;
	Float scale ;

	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	ang = light_ang ;
	p = light_pos ;
	obj = stg20_obj[OBJ_LIGHT] ;
	i = LIGHT_MAX ;
	while( i ) {
		scale = 0.5f + fsca_sin( *ang ) * 0.5f ;
		mtx_load_d( &stg20_mtx ) ;
		nlTranslate( p->x, p->y, p->z ) ;
		mtx_rot_y( cam_ang_y + 0x8000 ) ;
		mtx_rot_x( -cam_ang_x ) ;
		nlScale( scale, scale, 1.0f ) ;
		obj_put_lit_a( obj, 0.7f ) ;
		p ++ ;
		ang ++ ;
		i -- ;
	}
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
}

/* a light of the stage's */
#define LIGHT_SET( no, k, px, py, pz, gray, red, green, blue, ax, ay ) \
	l = &ml_light[no] ; \
	l->kind = ( k ) ; \
	l->pos.x = ( px ) ; \
	l->pos.y = ( py ) ; \
	l->pos.z = ( pz ) ; \
	l->ambient[COL_A] = 0.0f ; \
	l->ambient[COL_R] = ( gray ) ; \
	l->ambient[COL_G] = ( gray ) ; \
	l->ambient[COL_B] = ( gray ) ; \
	l->color[COL_A] = 0.0f ; \
	l->color[COL_R] = ( red ) ; \
	l->color[COL_G] = ( green ) ; \
	l->color[COL_B] = ( blue ) ; \
	l->rx = ( ax ) ; \
	l->ry = ( ay )

static void stg_spot_init( void )
{
	SPOT_LIGHT *l ;
	Sint32 *no ;
	Sint32 i ;

	LIGHT_SET( 4, ML_DIR, 0.0f, 0.0f, 0.0f, 0.43f, 0.4f, 0.72f, 0.95f, 0x6A00, 0x3A00 ) ;
	LIGHT_SET( 5, ML_DIR, 0.0f, 0.0f, 0.0f, 0.16f, 0.84f, 0.62f, 0.27f, 0xEE00, 0x3800 ) ;
	LIGHT_SET( 6, ML_DIR, 0.0f, 0.0f, 0.0f, 0.0f, 1.22f, 0.52f, 0.0f, 0x600, 0x9600 ) ;
	LIGHT_SET( 7, ML_POS, -0.877f, 6.9f, -19.12f, 0.4f, 0.0f, 0.45f, 0.99f, 0, 0 ) ;
	ml_light_set( 1 ) ;
	mtx_load_d( &view_mtx ) ;
	nlTranslate( 0.0f, 1.0f, 0.0f ) ;
	no = light_no ;
	i = PRE_MAX ;
	while( i ) {
		nlObjPutMLPreCalcLight( stg20_obj[*no ++] ) ;
		i -- ;
	}
	ml_light_end( 1 ) ;
}

/* the walls the screens hang on, or from outside the two that don't stand in the way */
static void front_draw( void )
{
	Sint32 *no ;
	Sint32 i ;

	if( cam_dist < 42.0f ) {
		no = front_no ;
		i = 3 ;
		while( i ) {
			( *put_func )( stg20_obj[*no] ) ;
			no ++ ;
			i -- ;
		}
	}
	else if( side_ang > 0x8D00 ) {
		no = &front_no[1] ;
		i = 2 ;
		while( i ) {
			( *put_func )( stg20_obj[*no ++] ) ;
			i -- ;
		}
	}
	else if( side_ang > 0x7D00 ) {
		no = front_no ;
		i = 2 ;
		while( i ) {
			( *put_func )( stg20_obj[*no] ) ;
			no += 2 ;
			i -- ;
		}
	}
	else {
		no = front_no ;
		i = 2 ;
		while( i ) {
			( *put_func )( stg20_obj[*no ++] ) ;
			i -- ;
		}
	}
}
