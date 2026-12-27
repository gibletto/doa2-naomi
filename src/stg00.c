/* Stage 0, a roof in the snow, and stage 25, the same at sunset. The fighters' feet and breath raise
   puffs, and the ground can slide away: it then falls with the camera, and the 14 models around it
   lean away from the fighters. A replay does it again at the same time. */
#include "types.h"
#include "matrix.h"
#include "sega.h"
#include "gamenow.h"
#include "stg_id.h"
#include "player.h"
#include "model.h"
#include "modelobj.h"
#include "chr_load.h"
#include "camera.h"
#include "attract.h"
#include "stg.h"
#include "puff.h"
#include "system.h"
#include "hitmap.h"
#include "judge.h"
#include "light.h"
#include "plwork.h"
#include "stgnow.h"
#include "angle.h"

#define DRAW_MAX		32
#define TRNSL_MAX		47
#define TRNSL2_MAX		48
#define SHADOW_MAX		105
#define LEAN_MAX		14
#define PUFF_MAX		12
#define PUFF_FOOT		0		/* from a step */
#define PUFF_SLIDE		1		/* from a sliding foot */
#define FOOT_MAX		5
#define FOOT_H			0.15f	/* a bone lower than this raises a puff */
#define PUFF_WAIT		120		/* frames of a fight before the first */
#define STATE_REC_MAX	4
#define REC_TIME		300		/* the frames a replay goes back */
#define FIX_MAX			455
#define DAT_SIZE		0x80000

#define FOG_DAY			0x5C8EA5
#define FOG_SUNSET		0xFFC578

#define BREATH_TIME		45		/* frames between two breaths: with no life left, and twice as many with all of it */
#define BREATH_REST		22		/* before the first, once the fighter stands still */

#define ABS( a )		( ( a ) < 0.0f ? -( a ) : ( a ) )

#define SCENE_LOW		29		/* a storyboard at sunset whose ground lies a little lower */

typedef struct XZ {
	Float	x, z;
} XZ;

/* the ground's fall */
typedef struct FALL {
	VECTOR	pos;			/* 0x00: where it broke */
	Sint32	cnt;			/* 0x0C: frames gone, 0 before it falls */
	Float	v;				/* 0x10 */
	Float	y;				/* 0x14: how deep it was */
	Float	lean;			/* 0x18: how far the models sink, */
	Float	ang;			/* 0x1C: and lean, next to the fighters */
} FALL;

typedef struct PUFF {
	VECTOR	pos;			/* 0x00 */
	VECTOR	v;				/* 0x0C */
	Sint32	*obj;			/* 0x18 */
	Sint16	time;			/* 0x1C */
	Sint16	no;				/* 0x1E: in puff_list */
	Sint16	kind;			/* 0x20: PUFF_ */
	Sint16	on;				/* 0x22 */
} PUFF;

/* the puffs in use */
typedef struct PUFF_LIST {
	PUFF	*p[PUFF_MAX];	/* 0x00 */
	Sint32	last;			/* 0x30 */
} PUFF_LIST;

/* what the stage does, as other modules set and read it */
typedef struct STG00_WORK {
	VECTOR	pos;			/* 0x00 */
	Sint32	state;			/* 0x0C */
	Sint32	old;			/* 0x10: the frame before's */
} STG00_WORK;

typedef struct STATE_REC {
	Sint32	state;			/* 0x0 */
	Sint32	time;			/* 0x4: frames since, below 0 for none */
} STATE_REC;

typedef struct DAT_FIX {
	Uint16	ofs, val;
} DAT_FIX;

static FOG_COLOR fog_put_color ;
static FOG_COLOR fog_now ;
static Float fog_min ;
static Sint32 stat_old ;
static Float ground_y ;
static Sint32 unk_0C26ABD4 ;				/* 0 as the stage begins and after a result, 1 from the next frame; nothing else reads it */
static Sint32 stg_time ;			/* frames since the fight began */
static Sint32 unk_0C26ABDC ;		/* never used */
#pragma aligndata8( ground_mtx )
static MATRIX ground_mtx ;
static VECTOR lean_pos[LEAN_MAX] ;
static FALL fall ;
static PUFF puff[PUFF_MAX] ;
static PUFF_LIST puff_list ;
static Sint32 foot_wait[PL_MAX][FOOT_MAX] ;
static STG00_WORK work ;
static Sint32 unk_0C26AF08 ;		/* never used */
static STATE_REC state_rec[STATE_REC_MAX] ;
static Sint32 rec_time ;
static VECTOR unk_0C26AF30 ;				/* these three: set, never read */
static Float unk_0C26AF3C ;
static Float unk_0C26AF40 ;
static Sint32 breath_wait[PL_MAX] ;
static Sint32 unk_0C26AF4C ;		/* never used */

/* what is always drawn */
static Sint32 draw_no[DRAW_MAX] = {
	0, 1, 2, 3, 8, 9, 10, 11, 16, 17, 18, 44, 45, 46, 47, 48,
	49, 50, 55, 56, 57, 58, 59, 60, 61, 62, 69, 73, 74, 75, 76, 77,
} ;

/* what is drawn over it, by day and at sunset */
static Sint32 trnsl_no[TRNSL_MAX] = {
	4, 5, 6, 7, 12, 13, 14, 15, 33, 34, 35, 36, 37, 38, 39, 40,
	41, 42, 43, 51, 52, 53, 54, 63, 64, 65, 66, 67, 68, 70, 71, 72,
	78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92,
} ;

static Sint32 trnsl2_no[TRNSL2_MAX] = {
	93, 94, 95, 96, 97, 98, 99, 100, 115, 116, 117, 118, 119, 120, 121, 122,
	123, 124, 125, 126, 127, 128, 129, 130, 131, 132, 133, 134, 135, 136, 137, 138,
	139, 140, 141, 142, 143, 144, 145, 146, 147, 148, 149, 150, 151, 152, 153, 154,
} ;

/* what no shadow falls on */
static Sint16 shadow_no[SHADOW_MAX] = {
	0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
	16, 17, 18, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56,
	57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72,
	73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88,
	89, 90, 91, 92,
	93, 94, 95, 96, 97, 98, 99, 100, 126, 127, 128, 129,
	130, 131, 132, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143, 144, 145,
	146, 147, 148, 149, 150, 151, 152, 153, 154,
} ;

static Float unk_0C1DD43C = 0.02f ;		/* never used */

/* the models that lean */
static Sint32 lean_no[LEAN_MAX] = {
	19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32,
} ;

static Sint32 lean2_no[LEAN_MAX] = {
	101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114,
} ;

static XZ lean_xz[LEAN_MAX] = {
	{ 0.25f, 17.75f },
	{ -7.0f, 14.0f },
	{ -11.5f, 10.0f },
	{ 6.5f, 17.0f },
	{ -1.5f, 12.25f },
	{ -4.75f, 6.0f },
	{ -10.0f, 1.0f },
	{ 9.5f, 14.0f },
	{ 4.5f, 9.0f },
	{ 0.5f, 3.5f },
	{ -5.0f, -1.0f },
	{ 6.5f, 5.0f },
	{ 3.0f, 0.5f },
	{ -2.5f, -2.5f },
} ;

/* a puff's models, by its age: a sliding foot's and a step's */
static Sint32 slide_no[15] = {
	160, 161, 162, 163, 164, 165, 166, 167, 168, 169, 170, 171, 172, 173, 174,
} ;

static Sint32 step_no[18] = {
	193, 194, 195, 196, 197, 198, 199, 200, 201, 202, 203, 204, 205, 206, 207, 208,
	209, 210,
} ;

/* never used */
static Sint32 unk_0C1DD5A4[3] = {
	155, 156, 157,
} ;

/* the bones that raise them: the feet, the hands and the head */
static Sint32 foot_no[FOOT_MAX] = {
	BONE_HEAD, BONE_FOOT, BONE_HAND, BONE_FOOT2, BONE_HAND2,
} ;

/* a place the computer's side knows */
static VECTOR spot_pos = { -2.0f, 0.0f, 10.0f } ;

/* halfwords of the stage's own file to put right */
static DAT_FIX dat_fix[FIX_MAX] = {
	{ 0x5346, 0x5359 }, { 0x5348, 0x5354 }, { 0x534A, 0x534F }, { 0x54AA, 0x535F }, { 0x54AC, 0x535A }, { 0x54AE, 0x5355 },
	{ 0x54B0, 0x5350 }, { 0x54B2, 0x534B }, { 0x54B4, 0x5346 }, { 0x54B6, 0x5341 }, { 0x560E, 0x5364 }, { 0x5610, 0x535F },
	{ 0x5612, 0x535A }, { 0x5614, 0x5355 }, { 0x5616, 0x5350 }, { 0x5618, 0x534B }, { 0x561A, 0x5346 }, { 0x561C, 0xD341 },
	{ 0x5772, 0x536A }, { 0x5774, 0x5365 }, { 0x5776, 0x5360 }, { 0x5778, 0x535B }, { 0x577A, 0x5356 }, { 0x577C, 0x5351 },
	{ 0x577E, 0x534C }, { 0x5780, 0x533A }, { 0x5782, 0xD30A }, { 0x58D6, 0x536F }, { 0x58D8, 0x536A }, { 0x58DA, 0x5365 },
	{ 0x58DC, 0x5360 }, { 0x58DE, 0x535B }, { 0x58E0, 0x5356 }, { 0x58E2, 0x5351 }, { 0x58E4, 0x532E }, { 0x58E6, 0xD2FF },
	{ 0x5A3A, 0x5375 }, { 0x5A3C, 0x5370 }, { 0x5A3E, 0x536B }, { 0x5A40, 0x5366 }, { 0x5A42, 0x5360 }, { 0x5A44, 0x535B },
	{ 0x5A46, 0x5353 }, { 0x5A48, 0x5323 }, { 0x5A4A, 0xD2F3 }, { 0x5B9E, 0x537B }, { 0x5BA0, 0x5375 }, { 0x5BA2, 0x5370 },
	{ 0x5BA4, 0x536B }, { 0x5BA6, 0x5366 }, { 0x5BA8, 0x5360 }, { 0x5BAA, 0x5347 }, { 0x5BAC, 0x5317 }, { 0x5BAE, 0x52E8 },
	{ 0x5BB0, 0xD2B8 }, { 0x5D04, 0x537B }, { 0x5D06, 0x5375 }, { 0x5D08, 0x5370 }, { 0x5D0A, 0x536B }, { 0x5D0C, 0x5366 },
	{ 0x5D0E, 0x533C }, { 0x5D10, 0x530C }, { 0x5D12, 0x52DC }, { 0x5D14, 0xD2AC }, { 0x5E6A, 0x537B }, { 0x5E6C, 0x5375 },
	{ 0x5E6E, 0x5370 }, { 0x5E70, 0x5360 }, { 0x5E72, 0x5330 }, { 0x5E74, 0x5300 }, { 0x5E76, 0x52D1 }, { 0x5E78, 0xD2A1 },
	{ 0x5FD0, 0x537B }, { 0x5FD2, 0x5375 }, { 0x5FD4, 0x5354 }, { 0x5FD6, 0x5325 }, { 0x5FD8, 0x52F5 }, { 0x5FDA, 0x52C5 },
	{ 0x5FDC, 0x5295 }, { 0x5FDE, 0xD266 }, { 0x6136, 0x5379 }, { 0x6138, 0x5349 }, { 0x613A, 0x5319 }, { 0x613C, 0x52E9 },
	{ 0x613E, 0x52BA }, { 0x6140, 0x528A }, { 0x6142, 0xD25A }, { 0x629A, 0x536D }, { 0x629C, 0x533D }, { 0x629E, 0x530E },
	{ 0x62A0, 0x52DE }, { 0x62A2, 0x52AE }, { 0x62A4, 0x527F }, { 0x62A6, 0x524F }, { 0x62A8, 0xD21F }, { 0x6400, 0x5332 },
	{ 0x6402, 0x5302 }, { 0x6404, 0x52D3 }, { 0x6406, 0x52A3 }, { 0x6408, 0x5273 }, { 0x640A, 0x5243 }, { 0x640C, 0xD214 },
	{ 0x6566, 0x52F7 }, { 0x6568, 0x52C7 }, { 0x656A, 0x5297 }, { 0x656C, 0x5268 }, { 0x656E, 0x5238 }, { 0x6570, 0xD208 },
	{ 0x66CC, 0x52BC }, { 0x66CE, 0x528C }, { 0x66D0, 0x525C }, { 0x66D2, 0x522C }, { 0x66D4, 0x51FD }, { 0x66D6, 0xD1CD },
	{ 0x6830, 0x52B0 }, { 0x6832, 0x5280 }, { 0x6834, 0x5251 }, { 0x6836, 0x5221 }, { 0x6838, 0x51F1 }, { 0x683A, 0xD1C2 },
	{ 0x6996, 0x5275 }, { 0x6998, 0x5245 }, { 0x699A, 0x5216 }, { 0x699C, 0x51E6 }, { 0x699E, 0xD1B6 }, { 0x6AFC, 0x523A },
	{ 0x6AFE, 0x520A }, { 0x6B00, 0x51DA }, { 0x6B02, 0x51AB }, { 0x6B04, 0xD17B }, { 0x6C60, 0x522E }, { 0x6C62, 0x51FF },
	{ 0x6C64, 0x51CF }, { 0x6C66, 0x519F }, { 0x6C68, 0xD16F }, { 0x6DC6, 0x51F3 }, { 0x6DC8, 0x51C3 }, { 0x6DCA, 0x5194 },
	{ 0x6DCC, 0x5164 }, { 0x6DCE, 0xD134 }, { 0x6F2C, 0x51B8 }, { 0x6F2E, 0x5188 }, { 0x6F30, 0x5159 }, { 0x6F32, 0xD129 },
	{ 0x7090, 0x51AC }, { 0x7092, 0x517D }, { 0x7094, 0x514D }, { 0x7096, 0xD11D }, { 0x71F6, 0x5171 }, { 0x71F8, 0x5142 },
	{ 0x71FA, 0x5112 }, { 0x71FC, 0xD0E2 }, { 0x735C, 0x5136 }, { 0x735E, 0x5106 }, { 0x7360, 0xD0D7 }, { 0x74C0, 0x512A },
	{ 0x74C2, 0x50FB }, { 0x74C4, 0xD0CB }, { 0x7626, 0x50EF }, { 0x7628, 0x50C0 }, { 0x762A, 0xD090 }, { 0x778C, 0x50B4 },
	{ 0x778E, 0xD085 }, { 0x78F0, 0xD0A9 }, { 0x78F2, 0xD079 }, { 0xE624, 0x5604 }, { 0xE626, 0xC122 }, { 0xE628, 0x851F },
	{ 0xE62A, 0x4179 }, { 0xE62C, 0xC8B4 }, { 0xE62E, 0x418B }, { 0xE630, 0x0625 }, { 0xE632, 0xC125 }, { 0xE634, 0x1893 },
	{ 0xE636, 0x417A }, { 0xE638, 0xC8B4 }, { 0xE63A, 0xC166 }, { 0xE63C, 0xE560 }, { 0xE63E, 0x4187 }, { 0xE640, 0x3958 },
	{ 0xE642, 0xC034 }, { 0xE644, 0x4189 }, { 0xE646, 0x418F }, { 0xE648, 0xDF3B }, { 0xE64A, 0xC093 }, { 0xE64C, 0xA7F0 },
	{ 0xE64E, 0x4185 }, { 0xE650, 0x7EFA }, { 0xE652, 0xBF6A }, { 0xE654, 0xD4FE }, { 0xE656, 0x4184 }, { 0xE658, 0xC083 },
	{ 0xE65A, 0xC10C }, { 0xE65C, 0x872B }, { 0xE65E, 0x4192 }, { 0xE660, 0x3127 }, { 0xE662, 0x4038 }, { 0xE664, 0x6042 },
	{ 0xE666, 0x4190 }, { 0xE668, 0x6873 }, { 0xE66A, 0x40B5 }, { 0xE66C, 0x72B0 }, { 0xE66E, 0x4195 }, { 0xE670, 0xB646 },
	{ 0xE672, 0x408F }, { 0xE674, 0x1893 }, { 0xE676, 0x4172 }, { 0xE678, 0x9375 }, { 0xE67A, 0x4158 }, { 0xE67C, 0xD0E5 },
	{ 0xE67E, 0x417E }, { 0xE680, 0x9FBE }, { 0xE682, 0x4136 }, { 0xE684, 0xC6A8 }, { 0xE686, 0x4185 }, { 0xE688, 0xDB23 },
	{ 0xE68A, 0x4111 }, { 0xE68C, 0x5810 }, { 0xE68E, 0x418B }, { 0xE692, 0x40E5 }, { 0xE694, 0x45A2 }, { 0xE696, 0x410C },
	{ 0xE698, 0xC49C }, { 0xE69A, 0x4195 }, { 0xE69C, 0xD2F2 }, { 0xE69E, 0x411F }, { 0xE6A0, 0x2D0E }, { 0xE6A2, 0x4193 },
	{ 0xE6A4, 0x6A7F }, { 0xE6A6, 0x4166 }, { 0xE6A8, 0x0419 }, { 0xE6AA, 0x4170 }, { 0xE6AC, 0xA3D7 }, { 0xE6AE, 0x4158 },
	{ 0xE6B0, 0x8D50 }, { 0xE6B2, 0x4180 }, { 0xE6B4, 0x0419 }, { 0xE6B6, 0x4146 }, { 0xE6B8, 0x9168 }, { 0xE6BA, 0x4188 },
	{ 0xE6BC, 0xFBE7 }, { 0xE6BE, 0x4131 }, { 0xE6C0, 0x2B02 }, { 0xE6C2, 0x418F }, { 0xE6C4, 0x4396 }, { 0xE6C6, 0x40E7 },
	{ 0xE6C8, 0x6C8B }, { 0xE6CA, 0x4198 }, { 0xE6CC, 0x126F }, { 0xE6CE, 0x406B }, { 0xE6D0, 0xED91 }, { 0xE6D2, 0x419E },
	{ 0xE6D4, 0xF1AA }, { 0xE6D6, 0x40AE }, { 0xE6D8, 0x6C8B }, { 0xE6DA, 0x419B }, { 0xE6DC, 0x6042 }, { 0xE6DE, 0x3F85 },
	{ 0xE6E0, 0x978D }, { 0xE6E2, 0x41A9 }, { 0xE6E4, 0x22D1 }, { 0xE6E6, 0x4169 }, { 0xE6E8, 0xC28F }, { 0xE6EA, 0xC177 },
	{ 0xE6EC, 0x1CAC }, { 0xE6EE, 0x40EA }, { 0xE6F0, 0x3958 }, { 0xE6F2, 0xC19A }, { 0xE6F4, 0x51EC }, { 0xE6F6, 0x4010 },
	{ 0xE6F8, 0x4396 }, { 0xE6FA, 0xC18E }, { 0xE6FC, 0x9581 }, { 0xE6FE, 0xC0C3 }, { 0xE700, 0x0A3D }, { 0xE702, 0xC192 },
	{ 0xE704, 0xBC6A }, { 0xE706, 0xC0F8 }, { 0xE708, 0xA5E3 }, { 0xE70A, 0xC18E }, { 0xE70C, 0x0000 }, { 0xE70E, 0xC118 },
	{ 0xE710, 0xE76D }, { 0xE712, 0xC187 }, { 0xE714, 0x1687 }, { 0xE716, 0xC169 }, { 0xE718, 0x4DD3 }, { 0xE71A, 0xC181 },
	{ 0xE71C, 0xC083 }, { 0xE71E, 0xC174 }, { 0xE720, 0x26E9 }, { 0xE722, 0xC16B }, { 0xE724, 0x45A2 }, { 0xE726, 0xC181 },
	{ 0xE728, 0x1062 }, { 0xE72A, 0xC15A }, { 0xE72C, 0x9375 }, { 0xE72E, 0xC18A }, { 0xE730, 0x0831 }, { 0xE732, 0xC14A },
	{ 0xE734, 0x999A }, { 0xE736, 0xC194 }, { 0xE738, 0xD4FE }, { 0xE73A, 0xC13C }, { 0xE73C, 0xB439 }, { 0xE73E, 0xC17E },
	{ 0xE740, 0x51EC }, { 0xE742, 0xC100 }, { 0xE744, 0xF9DB }, { 0xE746, 0xC181 }, { 0xE748, 0x020C }, { 0xE74A, 0xC0CF },
	{ 0xE74C, 0x7CEE }, { 0xE74E, 0xC186 }, { 0xE750, 0xC6A8 }, { 0xE752, 0xC09F }, { 0xE754, 0xA9FC }, { 0xE758, 0x9581 },
	{ 0xE75A, 0xBF23 }, { 0xE75C, 0xBE77 }, { 0xE75E, 0xC187 }, { 0xE760, 0xB22D }, { 0xE762, 0x3F5D }, { 0xE764, 0x74BC },
	{ 0xE766, 0xC173 }, { 0xE768, 0xA1CB }, { 0xE76A, 0x40B1 }, { 0xE76C, 0x374C }, { 0xE76E, 0xC16F }, { 0xE770, 0xC28F },
	{ 0xE772, 0x40F1 }, { 0xE774, 0x3D71 }, { 0xE776, 0xC164 }, { 0xE778, 0x8106 }, { 0xE77A, 0x411D }, { 0xE7CC, 0x0008 },
	{ 0xE7CE, 0x000C }, { 0xE7D0, 0xB6A0 }, { 0xE7D4, 0x0012 }, { 0xE7D6, 0x0013 }, { 0xE7D8, 0x0035 }, { 0xE7DC, 0x0007 },
	{ 0xE7DE, 0x0012 }, { 0xE7E0, 0xF899 }, { 0xE7E2, 0x00FE }, { 0xE7E4, 0x0009 }, { 0xE7E6, 0x0014 }, { 0xE7E8, 0xE000 },
	{ 0xE7EA, 0x000E }, { 0xE7EC, 0x0014 }, { 0xE7EE, 0x0002 }, { 0xE7F0, 0xEB11 }, { 0xE7F6, 0x0016 }, { 0xE7F8, 0x512A },
	{ 0xE7FA, 0x000B }, { 0xE7FC, 0x0017 }, { 0xE7FE, 0x0018 }, { 0xE800, 0x2CCB }, { 0xE804, 0x0019 }, { 0xE806, 0x0017 },
	{ 0xE808, 0x3A09 }, { 0xE80C, 0x0018 }, { 0xE80E, 0x001A }, { 0xE810, 0x4C52 }, { 0xE814, 0x001A }, { 0xE816, 0x0015 },
	{ 0xE818, 0x2ACE }, { 0xE81E, 0x0019 }, { 0xE820, 0x5057 }, { 0xE826, 0x001D }, { 0xE828, 0x2BE2 }, { 0xE82C, 0x001E },
	{ 0xE82E, 0x001F }, { 0xE830, 0x3165 }, { 0xE838, 0x3269 }, { 0xE840, 0x31EB }, { 0xE846, 0x001C }, { 0xE848, 0x2FF4 },
	{ 0xE84C, 0x001D }, { 0xE84E, 0x001B }, { 0xE850, 0x4911 }, { 0xE854, 0x0022 }, { 0xE856, 0x0023 }, { 0xE858, 0x0A8F },
	{ 0xE85C, 0x0024 }, { 0xE85E, 0x001E }, { 0xE860, 0x2D2A }, { 0xE866, 0x0024 }, { 0xE868, 0x245B }, { 0xE870, 0x1CF5 },
	{ 0xE878, 0x17BD }, { 0xE87C, 0x0023 }, { 0xE880, 0x10EF }, { 0xE884, 0x0028 }, { 0xE886, 0x0022 }, { 0xE888, 0x08A6 },
	{ 0xE88C, 0x0004 }, { 0xE88E, 0x0029 }, { 0xE890, 0x0E82 }, { 0xE894, 0x0029 }, { 0xE898, 0x09C1 }, { 0xE89E, 0x0028 },
	{ 0xE8A0, 0x088D }, { 0xE8A4, 0x0013 }, { 0xE8A6, 0x002B }, { 0xE8A8, 0x12D8 }, { 0xE8AA, 0x00FE }, { 0xE8AC, 0x002B },
	{ 0xE8AE, 0x0003 }, { 0xE8B0, 0xF156 }, { 0xE8B2, 0x000E }, { 0xE8B4, 0x002B }, { 0xE8B6, 0x0005 }, { 0xE8B8, 0x1A52 },
	{ 0xE8BA, 0x000B }, { 0xE8BC, 0x0010 }, { 0xE8BE, 0x0001 }, { 0xE8C0, 0x8A55 }, { 0xE8C4, 0x0016 }, { 0xE8C6, 0x002C },
	{ 0xE8CC, 0x002C }, { 0xE8D6, 0x002D }, { 0xE8DC, 0x002D }, { 0xE8E4, 0x002E }, { 0xE8EC, 0x002E }, { 0xE8EE, 0x000E },
	{ 0xE8F0, 0x9708 }, { 0xE8F4, 0x000F }, { 0xE8F6, 0x002F }, { 0xE8F8, 0x7620 }, { 0xE8FC, 0x002F }, { 0xE900, 0x8A2F },
	{ 0xE904, 0x0031 }, { 0xE906, 0x0032 }, { 0xE908, 0x8694 }, { 0xE90C, 0x0030 }, { 0xE90E, 0x0031 }, { 0xE910, 0x9281 },
	{ 0xE914, 0x0032 }, { 0xE916, 0x0033 }, { 0xE918, 0xAD33 }, { 0xE920, 0xA456 }, { 0xE928, 0x9CFA }, { 0xE930, 0x97BA },
	{ 0xE938, 0xD8F3 }, { 0xE940, 0xB783 }, { 0xE948, 0xB121 }, { 0xE950, 0xBFCC }, { 0xE958, 0xBC5B }, { 0xE960, 0xCE95 },
	{ 0xE968, 0xC55C }, { 0xE970, 0xCBDE }, { 0xE974, 0x0008 }, { 0xE976, 0x003E }, { 0xE978, 0xAB2C },
} ;

static void fog_init( void ) ;
static Sint32 lean_init( void ) ;
static Sint32 lean_main( Sint32 slot ) ;
static Sint32 puff_all_init( Sint32 slot ) ;
static Sint32 puff_main( Sint32 slot ) ;
static PUFF *puff_get( void ) ;
static Sint32 puff_free( PUFF *p ) ;
static Sint32 state_main( void ) ;
static Sint32 state_get( STG00_WORK *w ) ;
Sint32 breath_main( void ) ;
static void breath_set( Uint8 pl ) ;

#pragma inline( rec_init )
static void rec_init( void )
{
	STATE_REC *p ;
	Sint32 i ;

	for( p = state_rec, i = STATE_REC_MAX ; i > 0 ; i --, p ++ ) {
		p->state = ST_NONE ;
		p->time = -1 ;
	}
	return ;
}

/* a direction by chance; nothing uses it */
#pragma inline( dir_init )
static void dir_init( void )
{
	unk_0C26AF30.x = nlRandom() ;
	unk_0C26AF30.y = nlRandom() ;
	unk_0C26AF30.z = nlRandom() ;
	nlUnitVector( &unk_0C26AF30 ) ;
	unk_0C26AF3C = 3.0f ;
	unk_0C26AF40 = 3.0f ;
	return ;
}

Sint32 stg00_init( Sint32 slot )
{
	Sint32 **obj ;
	Sint32 *p ;
	Sint16 *q ;
	Sint32 i ;

	STG_LIGHT_INIT( 0.7f, -0x400, 0x1000, 0.679996f, 0.699996f, 0.779995f ) ;
	unk_0C26ABD4 = 0 ;
	fog_min = 0.0f ;
	if( stg_no[stg_bank] == STG_SUNSET ) fog_put_color.color = fog_now.color = FOG_SUNSET ;
	else fog_put_color.color = fog_now.color = FOG_DAY ;
	fog_init() ;
	obj = stg_obj[slot] ;
	if( 0 ) {		/* switched off: the loop is in the program, the routine it called is a guess */
		for( p = draw_no, i = DRAW_MAX ; i > 0 ; i --, p ++ ) nlObjPutTrnsl( obj[*p] ) ;
	}
	for( p = draw_no, i = DRAW_MAX ; i > 0 ; i --, p ++ ) obj_repeat_set( obj[*p] ) ;
	for( q = shadow_no, i = SHADOW_MAX ; i > 0 ; i --, q ++ ) obj_shadow_set( obj[*q], 0 ) ;
	work.state = ST_NONE ;
	work.old = -1 ;
	puff_all_init( slot ) ;
	lean_init() ;
	dir_init() ;
	stat_old = fight_stat ;
	ground_y = 0.0f ;
	stg_time = 0x7FFF ;
	puff_init( 1 ) ;
	if( fight_stat != FS_REPLAY ) rec_init() ;
	return stg03_burst_init() ;
}

#pragma inline( breath_init )
static void breath_init( void )
{
	breath_wait[0] = nlRand() % ( BREATH_TIME * 2 ) ;
	breath_wait[1] = nlRand() % ( BREATH_TIME * 2 ) ;
	return ;
}

#pragma inline( fog_table_set )
static void fog_table_set( void )
{
	Float *p ;
	Sint32 i ;

	for( p = fog_table, i = 0 ; i < FOG_TBL_MAX ; i ++, p ++ ) {
		*p = 1.0f - i * ( 1.0f / 127.0f ) ;
		*p = MAX( *p, fog_min ) ;
	}
	fog_color = fog_put_color.color ;
	return ;
}

void stg00_main( Sint32 slot )
{
	void ( *put_lit )( Sint32 *obj ) ;
	void ( *put )( Sint32 *obj ) ;
	void ( *func )( Sint32 *obj ) ;
	Sint32 **obj ;
	Sint32 *o ;
	Sint32 *n ;
	Float *p ;
	Sint32 i ;

	if( stat_old != fight_stat && stat_old == FS_RESULT ) unk_0C26ABD4 = 0 ;
	if( fight_stat_old != fight_stat && fight_stat == FS_START ) rec_init() ;
	if( fight_stat_old != fight_stat && ( fight_stat == FS_START || fight_stat == FS_REPLAY || fight_stat == FS_RESULT ) ) {
		puff_all_init( slot ) ;
		breath_init() ;
	}
	if( unk_0C26ABD4 == 0 ) unk_0C26ABD4 = 1 ;
	mtx_load_d( &view_mtx ) ;
	if( stg_no[stg_bank] == STG_SUNSET && scene_now == SCENE_LOW ) mtx_move_y( -0.1f ) ;
	else mtx_move_y( ground_y ) ;
	mtx_store_d( &ground_mtx ) ;
	fog_init() ;
	nlObjPutSetVtxColorMode( 1 ) ;
	stg_light_put() ;
	if( mlt_on && conte_on ) {		/* the same either way */
		put_lit = obj_put_lit ;
		put = obj_put ;
	}
	else {
		put_lit = obj_put_lit ;
		put = obj_put ;
	}
	mtx_load_d( &ground_mtx ) ;
	mtx_move_y( 1.0f ) ;
	obj = stg_obj[slot] ;
	func = put_lit ;
	n = draw_no ;
	if( stg_no[stg_bank] == STG_SUNSET ) {
		nlObjPutSetVtxColorMode( 0 ) ;
		fade_color_set( 1.0f, 0.53f, 0.2f ) ;
	}
	else nlObjPutSetVtxColorMode( 1 ) ;
	if( stg_no[stg_bank] != STG_SUNSET ) {
		for( i = DRAW_MAX ; i > 0 ; i --, n ++ ) {
			o = obj[*n] ;
			if( !nlObjPutCheckSideCulling( o ) ) continue ;
			( *func )( o ) ;
			func = put ;
		}
	}
	func = put_lit ;
	if( stg_no[stg_bank] == STG_SUNSET ) {
		for( n = trnsl2_no, i = TRNSL2_MAX ; i > 0 ; i --, n ++ ) {
			o = obj[*n] ;
			if( !nlObjPutCheckSideCulling( o ) ) continue ;
			( *func )( o ) ;
			func = put ;
		}
	}
	else {
		/* one more than there are: the first of trnsl2_no */
		for( n = trnsl_no, i = TRNSL_MAX + 1 ; i > 0 ; i --, n ++ ) {
			o = obj[*n] ;
			if( !nlObjPutCheckSideCulling( o ) ) continue ;
			( *func )( o ) ;
			func = put ;
		}
	}
	state_main() ;
	lean_main( slot ) ;
	if( stg_time < 0x7FFF ) stg_time ++ ;
	if( frame_over ) {
		puff_all_init( slot ) ;
		puff_clear() ;
		stg_time = 0 ;
	}
	if( ( !conte_on || conte_fight ) && game_state != GS_SELECT && ( attract_scene != SCENE_VIEW || game_state != GS_ATTRACT ) ) {
		if( game_hold == 0 ) {
			breath_main() ;
			puff_move() ;
		}
		puff_draw() ;
		puff_main( slot ) ;
	}
	fog_min = 0.0f ;
	fog_put_color.color = fog_now.color ;
	stg03_burst_main( slot ^ 1, &fog_now.color, &fog_put_color.color, &fog_min ) ;
	fog_table_set() ;
	stat_old = fight_stat ;
	stg_light_put() ;
}

/* the fog; at sunset it starts further off */
static void fog_init( void )
{
	Float *p ;
	Sint32 i ;

	stg_fog_set( 350.0f, FOG_DAY ) ;
	if( stg_no[stg_bank] == STG_SUNSET ) {
		stg_fog_set( 400.0f, FOG_SUNSET ) ;
		p = fog_table ;
		STG_FOG_TABLE( p, i, 18, 128 ) ;
	}
}

/* the ground breaks at pos */
#pragma inline( fall_start )
static void fall_start( VECTOR *pos )
{
	fall.pos.x = pos->x ;
	fall.pos.y = pos->y ;
	fall.pos.z = pos->z ;
	fall.v = 0.0f ;
	fall.y = 0.0f ;
	fall.lean = 0.0f - ground_y * 2.0f ;
	fall.ang = 0.0f ;
	fall.cnt = 1 ;
}

/* no fall, at the ground's height y */
#pragma inline( fall_reset )
static void fall_reset( Float y )
{
	fall.pos.x = 0.0f ;
	fall.pos.y = y ;
	fall.pos.z = 0.0f ;
	fall.v = 0.0f ;
	fall.y = 0.0f ;
	fall.lean = 0.0f - ground_y * 2.0f ;
	fall.ang = 0.0f ;
	fall.cnt = 0 ;
}

static Sint32 lean_init( void )
{
	XZ *p ;
	VECTOR *q ;
	Uint32 i ;

	for( i = 0, p = lean_xz, q = lean_pos ; i < TBL_MAX( lean_xz ) ; i ++, p ++, q ++ ) {
		q->x = p->x ;
		q->y = 1.0f ;
		q->z = p->z ;
	}
	ground_y = 0.0f ;
	fall_reset( 1.0f ) ;
	return 1 ;
}

/* the ground's fall, and the models that lean: about the line across the way from the fighters */
static Sint32 lean_main( Sint32 slot )
{
	void ( *put_lit )( Sint32 *obj ) ;
	void ( *put )( Sint32 *obj ) ;
	VECTOR *pos ;
	Sint32 *n ;
	Sint32 i ;
	VECTOR d, axis, up ;
	Float len ;
	Sint32 ang ;
	Sint32 **obj ;

	if( fall.cnt != 0 && game_hold == 0 ) {
		fall.cnt ++ ;
		fall.v -= 0.01f ;
		ground_y -= fall.v ;
		fall.lean = fall.y - ground_y * 2.0f ;
		fall.ang = -( fall.lean - 0.0f ) * 15.0f ;
		fog_density = 400.0f - fall.cnt * 12.0f ;
		fog_density = MIN( fog_density, 3000.0f ) ;
		fog_density = MAX( fog_density, 0.0f ) ;
	}
	else {
		fall.lean = fall.y - ground_y * 2.0f ;
		fall.ang = -( fall.lean - 0.0f ) * 15.0f ;
	}
	if( mlt_on && conte_on ) {		/* the same either way */
		put_lit = obj_put_lit ;
		put = obj_put ;
	}
	else {
		put_lit = obj_put_lit ;
		put = obj_put ;
	}
	nlObjPutSetVtxColorMode( 1 ) ;
	if( stg_no[stg_bank] == STG_SUNSET ) {
		nlObjPutSetVtxColorMode( 0 ) ;
		fade_color_set( 1.0f, 0.53f, 0.2f ) ;
	}
	if( stg_no[stg_bank] == STG_SUNSET ) n = lean2_no ;
	else n = lean_no ;
	pos = lean_pos ;
	obj = stg_obj[slot] ;
	for( i = LEAN_MAX ; i > 0 ; i --, n ++, pos ++ ) {
		mtx_load_d( &ground_mtx ) ;
		nlTranslate( pos->x, pos->y, pos->z ) ;
		up.x = up.z = 0.0f ;
		up.y = 1.0f ;
		d.x = pos->x - ( pl_info[0].x + pl_info[1].x ) * 0.5f ;
		d.y = pos->y - 0.0f ;
		d.z = pos->z - ( pl_info[0].z + pl_info[1].z ) * 0.5f ;
		len = nlScalor( &d ) ;
		nlOuterProduct( &d, &up, &axis ) ;
		mtx_move_y( fall.lean / ( len + 1.0f ) ) ;
		nlRotate( &axis, ( Sint32 )DEG_F( fall.ang / ( len + 1.0f ) ) ) ;
		( *put_lit )( obj[*n] ) ;
	}
	return 1 ;
}

/* free every puff */
static Sint32 puff_all_init( Sint32 slot )
{
	Sint32 **obj ;
	PUFF *p ;
	Sint32 *a, *b ;
	Sint32 i ;
	Sint32 *o ;
	Sint32 no ;

	obj = stg_obj[slot] ;
	for( p = puff, i = PUFF_MAX ; i > 0 ; i --, p ++ ) p->on = 0 ;
	puff_list.last = -1 ;
	b = foot_wait[0] ;
	a = b ;
	b = foot_wait[1] ;
	for( i = FOOT_MAX ; i > 0 ; i --, a ++, b ++ ) {
		*b = 0 ;
		*a = 0 ;
	}
	for( a = slide_no, i = TBL_MAX( slide_no ) ; i > 0 ; i --, a ++ ) {
		no = *a ;
		o = obj[no] ;
		obj_shadow_set( o, 0 ) ;
	}
	for( a = step_no, i = TBL_MAX( step_no ) ; i > 0 ; i --, a ++ ) {
		no = *a ;
		o = obj[no] ;
		obj_shadow_set( o, 0 ) ;
	}
	return 1 ;
}

/* the puffs: set by the feet once the fight is PUFF_WAIT frames old, then drawn and moved */
static Sint32 puff_main( Sint32 slot )
{
	void ( *put_lit )( Sint32 *obj ) ;
	void ( *put )( Sint32 *obj ) ;
	PUFF_LIST *w ;
	PUFF **list ;
	PUFF *p ;
	VECTOR *bone, *next ;		/* now, and a frame before */
	Sint32 *foot ;
	Sint32 **obj ;
	Sint32 i ;
	Uint32 j ;
	Float y, h, h2, dy, len ;
	Sint32 no ;
	Sint32 no2 ;
	Sint32 hit ;
	Sint32 *wait ;
	VECTOR v ;
	Sint32 ang ;
	Float dist ;

	w = &puff_list ;
	if( mlt_on && conte_on ){
		put_lit = obj_put_lit ;
		put = obj_put ;
	}
	else {
		put_lit = obj_put_lit ;
		put = obj_put ;
	}
	if( game_hold == 0 && stg_time > PUFF_WAIT ) {
		for( i = 0 ; i < PL_MAX ; i ++ ) {
			for( foot = foot_no, j = 0 ; j < TBL_MAX( foot_no ) ; j ++, foot ++ ) {
				foot_wait[i][j] = foot_wait[i][j] > 0 ? foot_wait[i][j] - 1 : 0 ;
				wait = &foot_wait[i][j] ;
				bone = bone_move[i][*foot] ;
				next = bone + 1 ;
				hit = stage_hit( &ang, &dist, bone->x, bone->z ) ;
				DPRINT( "dist   : %f\n", dist ) ;
				if( hit >= HIT_WALL ) continue ;
				dy = ABS( bone->y - next->y ) ;
				y = floor_y( bone->x, bone->z ) ;
				h = bone->y - y ;
				h2 = next->y - floor_y( next->x, next->z ) ;
				/* it has passed that height, up or down */
				if( ( h - FOOT_H ) * ( h2 - FOOT_H ) < 0.0f && 0.00125f < dy ) {
					p = puff_get() ;
					if( !p ) break ;
					p->kind = PUFF_FOOT ;
					p->pos.x = bone->x ;
					p->pos.y = y + 0.05f ;
					p->pos.z = bone->z ;
					p->v.x = p->v.y = p->v.z = 0.0f ;
				}
				/* it moves along the ground */
				len = nlLength( bone, next ) ;
				DPRINT( "length : %f\n", len ) ;
				if( h < FOOT_H && !( len < 0.005f ) && *wait <= 0 ) {
					p = puff_get() ;
					if( !p ) break ;
					p->kind = PUFF_SLIDE ;
					p->pos.x = bone->x ;
					p->pos.y = y + 0.15f ;
					p->pos.z = bone->z ;
					p->v.x = p->v.z = 0.0f ;
					p->v.y = 0.004f ;
					*wait = 4 ;
				}
			}
		}
	}
	obj = stg_obj[slot] ;
	for( list = w->p, i = w->last ; i >= 0 ; i --, list ++ ) {
		p = *list ;
		if( p->kind == PUFF_FOOT ) p->obj = obj[step_no[p->time]] ;
		else p->obj = obj[slide_no[p->time / 3]] ;
	}
	fade_color_set( 1.0f, 1.0f, 1.0f ) ;
	for( list = w->p, i = w->last ; i >= 0 ; i --, list ++ ) {
		p = *list ;
		mtx_load_d( &ground_mtx ) ;
		v.x = cam_x - p->pos.x ;
		v.y = cam_y - p->pos.y ;
		v.z = cam_z - p->pos.z ;
		vec_set_length( &v, 0.2f ) ;
		nlTranslate( p->pos.x + v.x, p->pos.y + v.y, p->pos.z + v.z ) ;
		mtx_rot_y( cam_ang_y ) ;
		if( p->kind == PUFF_FOOT ) {
			nlScale( 0.75f, 0.5f, 0.75f ) ;
			obj_put_lit_a( p->obj, 0.75f ) ;
		}
		else {
			nlScale( 0.75f, 0.5f, 0.75f ) ;
			obj_put_lit_a( p->obj, 0.75f ) ;
		}
	}
	fade_color_set( stg_fade.r, stg_fade.g, stg_fade.b ) ;
	if( !game_hold ) {
		for( list = w->p, i = w->last ; i >= 0 ; i --, list ++ ) {
			p = *list ;
			p->time ++ ;
			p->pos.x += p->v.x ;
			p->pos.y += p->v.y ;
			p->pos.z += p->v.z ;
			if( p->kind == PUFF_FOOT ) {
				if( p->time >= TBL_MAX( step_no ) ) puff_free( p ) ;
			}
			else {
				if( p->time / 3 >= TBL_MAX( slide_no ) ) puff_free( p ) ;
			}
		}
	}
	return 1 ;
}

/* a free puff, put on the list */
static PUFF *puff_get( void )
{
	PUFF_LIST *w ;
	PUFF *p ;
	Sint32 i ;

	w = &puff_list ;
	for( p = puff, i = PUFF_MAX ; i > 0 ; i --, p ++ ) {
		if( !p->on ) break ;
	}
	if( i > 0 ) {
		w->last ++ ;
		w->p[w->last] = p ;
		p->no = w->last ;
		p->on = 1 ;
		p->time = 0 ;
	}
	else p = NULL ;
	return p ;
}

/* free a puff; the list's last takes its place */
static Sint32 puff_free( PUFF *p )
{
	PUFF_LIST *w ;
	Sint32 ret, ok ;

	w = &puff_list ;
	ret = 0 ;
	ok = 0 ;
	if( p ) {
		ok = p->no >= 0 ;
		ok = ok && p->no < TBL_MAX( puff ) ;
		ok = ok && w->last >= 0 ;
		ok = ok && w->last < TBL_MAX( puff ) ;
	}
	if( ok ) {
		p->on = 0 ;
		w->p[w->last]->no = p->no ;
		w->p[p->no] = w->p[w->last] ;
		ret = 1 ;
		w->last -- ;
	}
	return ret ;
}

/* what the ground does */
static Sint32 state_main( void )
{
	STG00_WORK *w ;
	PUFF *p ;
	Float y ;

	w = &work ;
	state_get( w ) ;
	if( w->old != w->state ) {
		switch( w->state ) {
		case ST_NONE :
		case ST_SINK :
			lean_init() ;
			break ;

		case ST_FALL :
			fall_start( &w->pos ) ;
			break ;
		}
	}
	switch( w->state ) {
	case ST_NONE :
		ground_y = 0.0f ;
		break ;

	case ST_SINK :
		if( !game_hold ) ground_y += 0.01f ;
		ground_y = MIN( ground_y, 1.5f ) ;
		ground_y = MAX( ground_y, 0.0f ) ;
		if( !camera_shake_get( camera_no() ) ) camera_shake_set( camera_no(), SHAKE_SHORT + 1 ) ;
		if( !game_hold && ( nlRand() & 3 ) == 0 ) {
			y = floor_y( w->pos.x, w->pos.z ) ;
			p = puff_get() ;
			if( p ) {
				p->kind = PUFF_SLIDE ;
				p->pos.x = cam_look_x + 4.0f * ( nlRandom() - 0.5f ) ;
				p->pos.y = y + 0.15f ;
				p->pos.z = cam_look_z + 4.0f * ( nlRandom() - 0.5f ) ;
				p->v.x = p->v.z = 0.0f ;
				p->v.y = 0.015f ;
			}
		}
		break ;

	case ST_FALL :
		break ;
	}
	w->old = w->state ;
	return 1 ;
}

/* set what the stage does; without a place, between the fighters */
Sint32 stg00_set( STG_SET *p )
{
	if( p->flag & SS_POS ) {
		work.pos.x = p->pos.x ;
		work.pos.y = p->pos.y ;
		work.pos.z = p->pos.z ;
	}
	else {
		work.pos.x = ( pl_info[0].x + pl_info[1].x ) * 0.5f ;
		work.pos.y = 0.0f ;
		work.pos.z = ( pl_info[0].z + pl_info[1].z ) * 0.5f ;
	}
	if( p->flag & SS_STATE ) {
		work.state = p->state ;
		if( p->state ) replay_off = 1 ;
	}
	return 1 ;
}

Sint32 stg00_get( STG_SET *p )
{
	p->flag = SS_POS | SS_STATE ;
	p->pos.x = work.pos.x ;
	p->pos.y = work.pos.y ;
	p->pos.z = work.pos.z ;
	p->state = work.state ;
	return 1 ;
}

/* count the frames since each change */
#pragma inline( rec_count )
static void rec_count( void )
{
	STATE_REC *p ;
	Sint32 i ;

	for( p = state_rec, i = STATE_REC_MAX ; i > 0 ; i --, p ++ ) {
		if( p->time >= 0 && p->time <= REC_TIME ) p->time ++ ;
	}
}

/* keep each change of the state for a replay, and take it from there in one */
static Sint32 state_get( STG00_WORK *w )
{
	STATE_REC *p ;
	Sint32 i ;

	if( game_hold ) return 0 ;
	if( fight_stat == FS_REPLAY ) {
		if( fight_stat_old != fight_stat ) {
			w->state = ST_NONE ;
			p = state_rec ;
			rec_time = 0 ;
			for( i = STATE_REC_MAX ; i > 0 ; i --, p ++ ) {
				if( p->time < 0 ) continue ;
				if( p->time >= REC_TIME ) w->state = p->state ;
			}
		}
		if( rec_time < replay_frame ) {
			for( p = state_rec, i = STATE_REC_MAX ; i > 0 ; i --, p ++ ) {
				if( p->time < 0 ) continue ;
				if( REC_TIME - p->time == replay_frame ) w->state = p->state ;
			}
		}
		rec_time = replay_frame ;
	}
	else if( fight_stat == FS_RESULT ) {
		if( fight_stat_old != fight_stat ) w->state = ST_NONE ;
	}
	else {
		if( w->old != w->state ) {
			for( p = state_rec, i = STATE_REC_MAX ; i > 0 ; i --, p ++ ) {
				if( p->time >= 0 ) continue ;
				p->state = w->state ;
				p->time = 0 ;
				break ;
			}
		}
		rec_count() ;
	}
	return 1 ;
}

Sint32 stg00_rec_count( void )
{
	if( game_hold ) return 0 ;
	rec_count() ;
	return 1 ;
}

/* whether a place is near spot_pos, while neither fighter is under half its life */
Sint32 stg00_spot_ck( Float x, Float z )
{
	VECTOR v ;
	Float len ;

	if( stg_no[stg_bank] != STG_WHITE_STORM ) return 0 ;
	if( conte_on || game_state != GS_PLAY ) return 0 ;
	if( life_max[0] / 2 > pl_info[0].life || life_max[1] / 2 > pl_info[1].life ) return 0 ;
	v.x = x ;
	v.y = 0.0f ;
	v.z = z ;
	len = nlLength( &spot_pos, &v ) ;
	return len < 2.0f ;
}

/* how far the ground has sunk since it broke */
Float stg00_ground_y( void )
{
	return ground_y - fall.y ;
}

/* the fighters' breath, when they stand free or lie down */
Sint32 breath_main( void )
{
	PL_INFO *p ;
	Sint32 i ;

	if( game_hold ) return 0 ;
	if( work.state ) return 0 ;
	for( i = 0 ; i < PL_MAX ; i ++ ) {
		p = &pl_info[i] ;
		if( !p->disp || ( fight_stat != FS_PLAY && fight_stat != FS_END ) ) continue ;
		if( p->act == ACT_STAND || p->act == ACT_DOWN ) {
			if( breath_wait[i] == 0 ) breath_set( i ) ;
			else if( breath_wait[i] > 0 ) breath_wait[i] -- ;
		}
		else breath_wait[i] = BREATH_REST ;
	}
	return 1 ;
}

/* a breath from the head, the next sooner the less life is left */
static void breath_set( Uint8 pl )
{
	MATRIX m ;
	VECTOR out, pos, v ;

	nlPushMatrix( NULL ) ;
	nlUnitMatrix() ;
	mtx_store( &m ) ;
	mtx_load( &bone_mtx[pl][BONE_HEAD] ) ;
	vec_calc_xyz( 0.0f, 0.1f, 0.1f, &out ) ;
	pos.x = out.x ;
	pos.y = out.y ;
	pos.z = out.z ;
	nlGetMatrix33on44( &m ) ;
	mtx_load( &m ) ;
	vec_calc_xyz( 0.0f, 0.0005f, 0.003f, &out ) ;
	v.x = out.x ;
	v.y = out.y ;
	v.z = out.z ;
	puff_set( &pos, &v, 0.25f ) ;
	nlPopMatrix( 1 ) ;
	breath_wait[pl] = BREATH_TIME ;
	breath_wait[pl] += pl_info[pl].life * BREATH_TIME / life_max[pl] ;
	if( breath_wait[pl] < 0 ) breath_wait[pl] = BREATH_TIME * 2 ;
}

/* put the stage's own file right once it is loaded */
void stg00_dat_fix( Sint32 slot )
{
	DAT_FIX *p ;
	Uint32 adr ;
	Sint32 i ;

	adr = stg_adr[slot].dat ;
	cache_invalidate( ( void * )adr, DAT_SIZE ) ;
	for( p = dat_fix, i = FIX_MAX ; i > 0 ; i --, p ++ ) *( Uint16 * )( adr + p->ofs ) = p->val ;
}
