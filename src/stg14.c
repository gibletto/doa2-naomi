/* Stage 14: a hall with a shape of liquid metal in it, whose vertices move between the keys in the
   stage's own file and swell in waves, and whose colour and shine come and go. */
#include "types.h"
#include "matrix.h"
#include "sega.h"
#include "gamenow.h"
#include "modelobj.h"
#include "stg.h"
#include "chr_load.h"
#include "task.h"
#include "conte.h"
#include "stgnow.h"
#include "strip.h"
#include "angle.h"

#define VTX_MAX		1000
#define TRI_MAX		980
#define KEY_POS_MAX	91
#define KEY_MAX		69
#define ANIM_MAX	32
#define ANIM_TIME	10		/* a frame of the two screens */
#define LIGHT_MAX	8
#define MODE_MAX	4
#define WAVE_MAX	8

/* the models of the stage's file that are drawn by name; L and R are the sides at -x and +x */
enum {
	OBJ_BACK,				/* the machines at the back, */
	OBJ_FLOOR,				/* the floor with its lamps, */
	OBJ_COIL_L1,			/* and what stands along the sides: ribbed blocks */
	OBJ_COIL_L2,
	OBJ_PIPE_L,				/* and thick pipes */
	OBJ_COIL_R1 = 71,
	OBJ_COIL_R2,
	OBJ_PIPE_R,
	OBJ_SHAPE_KEY,			/* the one the shape's keys are put in, and its own */
	OBJ_SHAPE
} ;

/* where each side's stage file sNN_dat.bin is loaded */
#define STG_DAT_ADR0	0x0C7A0000
#define STG_DAT_ADR1	0x0C920000

/* a motion's steps */
#define SEQ_KEY		0		/* key, time: go to a key */
#define SEQ_HOLD	1		/* key: stay on it */
#define SEQ_END		-1

/* the motion the shape is in */
typedef struct SEQ {
	Sint32	loop;			/* 0x00: past how its part begins */
	Sint32	key;			/* 0x04: the key it goes to */
	Sint32	time, cnt;		/* 0x08: in which time, and how far it is */
	Sint32	end;			/* 0x10: -1, over */
} SEQ;

/* a key in the stage's file: the vertices it moves, up to -1, and where to */
typedef struct MORPH_KEY {
	Uint32	ofs, pos;
} MORPH_KEY;

/* and a vertex's place in the model */
typedef struct MORPH_VTX {
	STG_FLAG_F	x, y, z;
} MORPH_VTX;

static VECTOR unk_0C27F43C ;			/* these two: set, never read */
static VECTOR unk_0C27F448 ;
static VECTOR shape_pos ;				/* moved by key_pos, but nothing is drawn by it */
static VECTOR shape_vtx[VTX_MAX] ;
static VECTOR shape_vtx0[VTX_MAX] ;		/* as the model has them at first */
static VECTOR tri_n[TRI_MAX] ;
static STG_VTX shape_put[VTX_MAX] ;
static Uint16 tri[TRI_MAX][3] ;
static Sint32 vtx_num ;
static Sint32 swell_ang ;
static SEQ seq ;
static Sint16 *seq_p ;
static Sint32 shape_blend[2] ;
static MODEL_LIGHT model_light[LIGHT_MAX] ;
static Sint32 stg14_time ;
static Sint32 anim_cnt[2] ;
static Sint32 seq_mode ;
static Sint32 seq_first ;
static Sint32 wave[WAVE_MAX] ;
static Float shape_base[4] ;
static Float shape_shine[4] ;
static Sint32 **stg14_obj ;

/* the stage's time at which each part of the shape's motion starts */
static Sint32 mode_time[MODE_MAX] = { 0, 835, 1433, 1085 } ;

/* the shape's motions: first how each part begins, then what it goes on with */
static Sint16 seq_start0[] = {
	SEQ_HOLD, 0,
} ;
static Sint16 seq_start1[] = {
	SEQ_HOLD, 60,
} ;
static Sint16 seq_start2[] = {
	SEQ_HOLD, 60,
} ;
static Sint16 seq_start3[] = {
	SEQ_HOLD, 23,
} ;
static Sint16 seq_loop0[] = {
	SEQ_KEY, 0, 1000,
} ;
static Sint16 seq_loop1[] = {
	SEQ_KEY, 61, 75,
	SEQ_KEY, 62, 75,
	SEQ_KEY, 63, 75,
	SEQ_KEY, 64, 75,
	SEQ_KEY, 65, 75,
	SEQ_KEY, 66, 75,
	SEQ_KEY, 67, 75,
	SEQ_KEY, 68, 75,
	SEQ_END,
} ;
static Sint16 seq_loop2[] = {
	SEQ_KEY, 61, 75,
	SEQ_KEY, 62, 75,
	SEQ_KEY, 63, 75,
	SEQ_KEY, 64, 75,
	SEQ_KEY, 65, 75,
	SEQ_KEY, 66, 75,
	SEQ_KEY, 67, 75,
	SEQ_KEY, 68, 75,
	SEQ_END,
} ;
static Sint16 seq_loop3[] = {
	SEQ_KEY, 24, 11,
	SEQ_KEY, 25, 11,
	SEQ_KEY, 26, 11,
	SEQ_KEY, 27, 11,
	SEQ_KEY, 28, 11,
	SEQ_KEY, 29, 11,
	SEQ_KEY, 30, 11,
	SEQ_KEY, 31, 11,
	SEQ_KEY, 32, 11,
	SEQ_KEY, 33, 11,
	SEQ_KEY, 34, 11,
	SEQ_KEY, 35, 11,
	SEQ_KEY, 36, 11,
	SEQ_KEY, 37, 11,
	SEQ_KEY, 38, 11,
	SEQ_KEY, 39, 11,
	SEQ_KEY, 40, 11,
	SEQ_KEY, 41, 11,
	SEQ_KEY, 42, 11,
	SEQ_KEY, 43, 11,
	SEQ_KEY, 44, 11,
	SEQ_KEY, 45, 11,
	SEQ_KEY, 46, 11,
	SEQ_KEY, 47, 11,
	SEQ_KEY, 48, 11,
	SEQ_KEY, 49, 11,
	SEQ_KEY, 50, 11,
	SEQ_KEY, 51, 11,
	SEQ_KEY, 52, 11,
	SEQ_KEY, 53, 11,
	SEQ_KEY, 54, 11,
	SEQ_KEY, 55, 11,
	SEQ_KEY, 56, 11,
	SEQ_KEY, 57, 11,
	SEQ_KEY, 58, 11,
	SEQ_KEY, 59, 100,
	SEQ_END,
} ;

/* where the shape is in each of its keys; there are more here than key_tbl has */
static VECTOR key_pos[KEY_POS_MAX] = {
	{ 0.385f, -0.125f, 0.55f },
	{ 0.351f, -0.125f, 0.345f },
	{ 0.26f, -0.165f, 0.25f },
	{ 0.025f, 0.033f, 0.42f },
	{ 0.0f, 0.15f, 0.6f },
	{ -0.05f, 0.125f, 0.575f },
	{ -0.1f, 0.125f, 0.45f },
	{ -0.1f, 0.125f, 0.4f },
	{ -0.05f, 0.175f, 0.2f },
	{ -0.05f, 0.1f, 0.2f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
	{ -0.15f, 0.02f, 0.16f },
} ;

/* where the stage's file has each key */
static MORPH_KEY key_tbl[KEY_MAX] = {
	{ 0x57E78, 0x00000 },
	{ 0x58684, 0x01818 },
	{ 0x58E90, 0x03030 },
	{ 0x5969C, 0x04848 },
	{ 0x59EA8, 0x06060 },
	{ 0x5A6B4, 0x07878 },
	{ 0x5AEC0, 0x09090 },
	{ 0x5B6CC, 0x0A8A8 },
	{ 0x5BED8, 0x0C0C0 },
	{ 0x5C6E4, 0x0D8D8 },
	{ 0x5CEF0, 0x0F0F0 },
	{ 0x5D6FC, 0x00908 },
	{ 0x5DF08, 0x02120 },
	{ 0x5E714, 0x03938 },
	{ 0x5EF20, 0x05150 },
	{ 0x5F72C, 0x06968 },
	{ 0x5FF38, 0x08180 },
	{ 0x60744, 0x09998 },
	{ 0x60F50, 0x0B1B0 },
	{ 0x6175C, 0x0C9C8 },
	{ 0x61F68, 0x0E1E0 },
	{ 0x62774, 0x0F9F8 },
	{ 0x62F80, 0x11210 },
	{ 0x6378C, 0x12A28 },
	{ 0x63F98, 0x14240 },
	{ 0x647A4, 0x15A58 },
	{ 0x64FB0, 0x17270 },
	{ 0x657BC, 0x18A88 },
	{ 0x65FC8, 0x1A2A0 },
	{ 0x667D4, 0x1BAB8 },
	{ 0x66FE0, 0x1D2D0 },
	{ 0x677EC, 0x1EAE8 },
	{ 0x67FF8, 0x20300 },
	{ 0x68804, 0x21B18 },
	{ 0x69010, 0x23330 },
	{ 0x6981C, 0x24B48 },
	{ 0x6A028, 0x26360 },
	{ 0x6A834, 0x27B78 },
	{ 0x6B040, 0x29390 },
	{ 0x6B84C, 0x2ABA8 },
	{ 0x6C058, 0x2C3C0 },
	{ 0x6C864, 0x2DBD8 },
	{ 0x6D070, 0x2F3F0 },
	{ 0x6D87C, 0x30C08 },
	{ 0x6E088, 0x32420 },
	{ 0x6E894, 0x33C38 },
	{ 0x6F0A0, 0x35450 },
	{ 0x6F8AC, 0x36C68 },
	{ 0x700B8, 0x38480 },
	{ 0x708C4, 0x39C98 },
	{ 0x710D0, 0x3B4B0 },
	{ 0x718DC, 0x3CCC8 },
	{ 0x720E8, 0x3E4E0 },
	{ 0x728F4, 0x3FCF8 },
	{ 0x73100, 0x41510 },
	{ 0x7390C, 0x42D28 },
	{ 0x74118, 0x44540 },
	{ 0x74924, 0x45D58 },
	{ 0x75130, 0x47570 },
	{ 0x7593C, 0x48D88 },
	{ 0x76148, 0x4A5A0 },
	{ 0x76954, 0x4BDB8 },
	{ 0x77160, 0x4D5D0 },
	{ 0x7796C, 0x4EDE8 },
	{ 0x78178, 0x50600 },
	{ 0x78984, 0x51E18 },
	{ 0x79190, 0x53630 },
	{ 0x7999C, 0x54E48 },
	{ 0x7A1A8, 0x56660 },
} ;

/* the shape's triangles, by its vertices */
static Uint16 morph_tri[TRI_MAX][3] = {
	{ 0, 1, 2 }, { 3, 2, 1 }, { 2, 3, 4 }, { 5, 4, 3 },
	{ 4, 5, 6 }, { 7, 6, 5 }, { 6, 7, 8 }, { 11, 10, 9 },
	{ 10, 11, 12 }, { 13, 12, 11 }, { 12, 13, 14 }, { 15, 14, 13 },
	{ 16, 15, 14 }, { 15, 16, 17 }, { 18, 17, 16 }, { 17, 18, 19 },
	{ 20, 19, 18 }, { 19, 20, 21 }, { 22, 21, 20 }, { 21, 22, 23 },
	{ 24, 23, 22 }, { 26, 9, 25 }, { 9, 26, 11 }, { 27, 11, 26 },
	{ 11, 27, 13 }, { 28, 13, 27 }, { 13, 28, 15 }, { 29, 15, 28 },
	{ 17, 29, 15 }, { 29, 17, 30 }, { 19, 30, 17 }, { 30, 19, 31 },
	{ 21, 31, 19 }, { 31, 21, 32 }, { 23, 32, 21 }, { 34, 25, 33 },
	{ 25, 34, 26 }, { 35, 26, 34 }, { 26, 35, 27 }, { 36, 27, 35 },
	{ 27, 36, 28 }, { 37, 28, 36 }, { 28, 37, 29 }, { 38, 29, 37 },
	{ 30, 38, 29 }, { 38, 30, 39 }, { 31, 39, 30 }, { 39, 31, 40 },
	{ 32, 40, 31 }, { 42, 33, 41 }, { 33, 42, 34 }, { 43, 34, 42 },
	{ 34, 43, 35 }, { 44, 35, 43 }, { 35, 44, 36 }, { 45, 36, 44 },
	{ 36, 45, 37 }, { 46, 37, 45 }, { 37, 46, 38 }, { 47, 38, 46 },
	{ 39, 47, 38 }, { 47, 39, 48 }, { 40, 48, 39 }, { 50, 41, 49 },
	{ 41, 50, 42 }, { 51, 42, 50 }, { 42, 51, 43 }, { 52, 43, 51 },
	{ 43, 52, 44 }, { 53, 44, 52 }, { 44, 53, 45 }, { 54, 45, 53 },
	{ 45, 54, 46 }, { 55, 46, 54 }, { 46, 55, 47 }, { 56, 47, 55 },
	{ 48, 56, 47 }, { 58, 49, 57 }, { 49, 58, 50 }, { 59, 50, 58 },
	{ 50, 59, 51 }, { 60, 51, 59 }, { 51, 60, 52 }, { 61, 52, 60 },
	{ 52, 61, 53 }, { 62, 53, 61 }, { 53, 62, 54 }, { 63, 54, 62 },
	{ 54, 63, 55 }, { 64, 55, 63 }, { 55, 64, 56 }, { 66, 57, 65 },
	{ 57, 66, 58 }, { 67, 58, 66 }, { 58, 67, 59 }, { 68, 59, 67 },
	{ 59, 68, 60 }, { 69, 60, 68 }, { 60, 69, 61 }, { 70, 61, 69 },
	{ 61, 70, 62 }, { 71, 62, 70 }, { 62, 71, 63 }, { 72, 63, 71 },
	{ 63, 72, 64 }, { 75, 74, 73 }, { 74, 75, 76 }, { 77, 76, 75 },
	{ 76, 77, 78 }, { 79, 78, 77 }, { 78, 79, 80 }, { 81, 80, 79 },
	{ 80, 81, 82 }, { 83, 82, 81 }, { 82, 83, 84 }, { 85, 84, 83 },
	{ 84, 85, 86 }, { 87, 86, 85 }, { 86, 87, 88 }, { 90, 73, 89 },
	{ 73, 90, 75 }, { 91, 75, 90 }, { 75, 91, 77 }, { 92, 77, 91 },
	{ 77, 92, 79 }, { 93, 79, 92 }, { 79, 93, 81 }, { 94, 81, 93 },
	{ 81, 94, 83 }, { 95, 83, 94 }, { 83, 95, 85 }, { 96, 85, 95 },
	{ 85, 96, 87 }, { 97, 89, 98 }, { 89, 98, 90 }, { 98, 90, 99 },
	{ 90, 99, 91 }, { 100, 91, 99 }, { 91, 100, 92 }, { 101, 92, 100 },
	{ 92, 101, 93 }, { 102, 93, 101 }, { 93, 102, 94 }, { 103, 94, 102 },
	{ 94, 103, 95 }, { 104, 95, 103 }, { 95, 104, 96 }, { 105, 97, 106 },
	{ 98, 106, 97 }, { 106, 98, 107 }, { 99, 107, 98 }, { 107, 99, 108 },
	{ 99, 108, 100 }, { 109, 100, 108 }, { 100, 109, 101 }, { 110, 101, 109 },
	{ 101, 110, 102 }, { 111, 102, 110 }, { 102, 111, 103 }, { 112, 103, 111 },
	{ 103, 112, 104 }, { 113, 105, 114 }, { 106, 114, 105 }, { 114, 106, 115 },
	{ 107, 115, 106 }, { 115, 107, 116 }, { 108, 116, 107 }, { 116, 108, 117 },
	{ 108, 117, 109 }, { 118, 109, 117 }, { 109, 118, 110 }, { 119, 110, 118 },
	{ 110, 119, 111 }, { 120, 111, 119 }, { 111, 120, 112 }, { 121, 113, 122 },
	{ 114, 122, 113 }, { 122, 114, 123 }, { 115, 123, 114 }, { 123, 115, 124 },
	{ 116, 124, 115 }, { 124, 116, 125 }, { 117, 125, 116 }, { 125, 117, 126 },
	{ 117, 126, 118 }, { 127, 118, 126 }, { 118, 127, 119 }, { 128, 119, 127 },
	{ 119, 128, 120 }, { 129, 121, 130 }, { 122, 130, 121 }, { 130, 122, 131 },
	{ 123, 131, 122 }, { 131, 123, 132 }, { 124, 132, 123 }, { 132, 124, 133 },
	{ 125, 133, 124 }, { 133, 125, 134 }, { 126, 134, 125 }, { 135, 126, 134 },
	{ 126, 135, 127 }, { 136, 127, 135 }, { 127, 136, 128 }, { 139, 138, 137 },
	{ 138, 139, 140 }, { 141, 140, 139 }, { 140, 141, 142 }, { 143, 142, 141 },
	{ 142, 143, 144 }, { 145, 144, 143 }, { 144, 145, 146 }, { 147, 146, 145 },
	{ 146, 147, 148 }, { 149, 148, 147 }, { 148, 149, 150 }, { 151, 150, 149 },
	{ 150, 151, 152 }, { 153, 152, 151 }, { 156, 155, 154 }, { 155, 156, 157 },
	{ 158, 157, 156 }, { 157, 158, 159 }, { 160, 159, 158 }, { 159, 160, 161 },
	{ 162, 161, 160 }, { 161, 162, 163 }, { 164, 163, 162 }, { 163, 164, 165 },
	{ 166, 165, 164 }, { 165, 166, 167 }, { 168, 167, 166 }, { 167, 168, 169 },
	{ 170, 169, 168 }, { 172, 137, 171 }, { 137, 172, 139 }, { 173, 139, 172 },
	{ 139, 173, 141 }, { 174, 141, 173 }, { 141, 174, 143 }, { 175, 143, 174 },
	{ 143, 175, 145 }, { 176, 145, 175 }, { 145, 176, 147 }, { 177, 147, 176 },
	{ 147, 177, 149 }, { 178, 149, 177 }, { 149, 178, 151 }, { 179, 151, 178 },
	{ 151, 179, 153 }, { 180, 153, 179 }, { 182, 154, 181 }, { 154, 182, 156 },
	{ 183, 156, 182 }, { 156, 183, 158 }, { 184, 158, 183 }, { 158, 184, 160 },
	{ 185, 160, 184 }, { 160, 185, 162 }, { 186, 162, 185 }, { 162, 186, 164 },
	{ 187, 164, 186 }, { 164, 187, 166 }, { 188, 166, 187 }, { 166, 188, 168 },
	{ 189, 168, 188 }, { 168, 189, 170 }, { 190, 170, 189 }, { 192, 171, 191 },
	{ 171, 192, 172 }, { 193, 172, 192 }, { 172, 193, 173 }, { 194, 173, 193 },
	{ 173, 194, 174 }, { 195, 174, 194 }, { 174, 195, 175 }, { 196, 175, 195 },
	{ 175, 196, 176 }, { 197, 176, 196 }, { 176, 197, 177 }, { 198, 177, 197 },
	{ 177, 198, 178 }, { 199, 178, 198 }, { 178, 199, 179 }, { 200, 179, 199 },
	{ 179, 200, 180 }, { 200, 180, 201 }, { 202, 181, 203 }, { 181, 203, 182 },
	{ 203, 182, 204 }, { 182, 204, 183 }, { 205, 183, 204 }, { 183, 205, 184 },
	{ 206, 184, 205 }, { 184, 206, 185 }, { 207, 185, 206 }, { 185, 207, 186 },
	{ 208, 186, 207 }, { 186, 208, 187 }, { 209, 187, 208 }, { 187, 209, 188 },
	{ 210, 188, 209 }, { 188, 210, 189 }, { 211, 189, 210 }, { 189, 211, 190 },
	{ 212, 190, 211 }, { 214, 191, 213 }, { 191, 214, 192 }, { 215, 192, 214 },
	{ 192, 215, 193 }, { 216, 193, 215 }, { 193, 216, 194 }, { 217, 194, 216 },
	{ 194, 217, 195 }, { 218, 195, 217 }, { 195, 218, 196 }, { 219, 196, 218 },
	{ 196, 219, 197 }, { 220, 197, 219 }, { 197, 220, 198 }, { 221, 198, 220 },
	{ 198, 221, 199 }, { 222, 199, 221 }, { 199, 222, 200 }, { 222, 200, 223 },
	{ 201, 223, 200 }, { 223, 201, 224 }, { 225, 202, 226 }, { 203, 226, 202 },
	{ 226, 203, 227 }, { 204, 227, 203 }, { 227, 204, 228 }, { 204, 228, 205 },
	{ 229, 205, 228 }, { 205, 229, 206 }, { 230, 206, 229 }, { 206, 230, 207 },
	{ 231, 207, 230 }, { 207, 231, 208 }, { 232, 208, 231 }, { 208, 232, 209 },
	{ 233, 209, 232 }, { 209, 233, 210 }, { 234, 210, 233 }, { 210, 234, 211 },
	{ 235, 211, 234 }, { 211, 235, 212 }, { 236, 212, 235 }, { 238, 213, 237 },
	{ 213, 238, 214 }, { 239, 214, 238 }, { 214, 239, 215 }, { 240, 215, 239 },
	{ 215, 240, 216 }, { 241, 216, 240 }, { 216, 241, 217 }, { 242, 217, 241 },
	{ 217, 242, 218 }, { 243, 218, 242 }, { 218, 243, 219 }, { 244, 219, 243 },
	{ 219, 244, 220 }, { 245, 220, 244 }, { 220, 245, 221 }, { 246, 221, 245 },
	{ 221, 246, 222 }, { 246, 222, 247 }, { 223, 247, 222 }, { 247, 223, 248 },
	{ 224, 248, 223 }, { 248, 224, 249 }, { 250, 225, 251 }, { 226, 251, 225 },
	{ 251, 226, 252 }, { 227, 252, 226 }, { 252, 227, 253 }, { 228, 253, 227 },
	{ 253, 228, 254 }, { 228, 254, 229 }, { 255, 229, 254 }, { 229, 255, 230 },
	{ 256, 230, 255 }, { 230, 256, 231 }, { 257, 231, 256 }, { 231, 257, 232 },
	{ 258, 232, 257 }, { 232, 258, 233 }, { 259, 233, 258 }, { 233, 259, 234 },
	{ 260, 234, 259 }, { 234, 260, 235 }, { 261, 235, 260 }, { 235, 261, 236 },
	{ 262, 236, 261 }, { 264, 237, 263 }, { 237, 264, 238 }, { 265, 238, 264 },
	{ 238, 265, 239 }, { 266, 239, 265 }, { 239, 266, 240 }, { 267, 240, 266 },
	{ 240, 267, 241 }, { 268, 241, 267 }, { 241, 268, 242 }, { 269, 242, 268 },
	{ 242, 269, 243 }, { 270, 243, 269 }, { 243, 270, 244 }, { 271, 244, 270 },
	{ 244, 271, 245 }, { 272, 245, 271 }, { 245, 272, 246 }, { 272, 246, 273 },
	{ 247, 273, 246 }, { 273, 247, 274 }, { 248, 274, 247 }, { 274, 248, 275 },
	{ 249, 275, 248 }, { 275, 249, 276 }, { 277, 250, 278 }, { 251, 278, 250 },
	{ 278, 251, 279 }, { 252, 279, 251 }, { 279, 252, 280 }, { 253, 280, 252 },
	{ 280, 253, 281 }, { 254, 281, 253 }, { 281, 254, 282 }, { 254, 282, 255 },
	{ 283, 255, 282 }, { 255, 283, 256 }, { 284, 256, 283 }, { 256, 284, 257 },
	{ 285, 257, 284 }, { 257, 285, 258 }, { 286, 258, 285 }, { 258, 286, 259 },
	{ 287, 259, 286 }, { 259, 287, 260 }, { 288, 260, 287 }, { 260, 288, 261 },
	{ 289, 261, 288 }, { 261, 289, 262 }, { 290, 262, 289 }, { 57, 263, 65 },
	{ 263, 57, 264 }, { 49, 264, 57 }, { 264, 49, 265 }, { 41, 265, 49 },
	{ 265, 41, 266 }, { 33, 266, 41 }, { 266, 33, 267 }, { 25, 267, 33 },
	{ 267, 25, 268 }, { 9, 268, 25 }, { 268, 9, 269 }, { 10, 269, 9 },
	{ 269, 10, 270 }, { 12, 270, 10 }, { 270, 12, 271 }, { 14, 271, 12 },
	{ 271, 14, 272 }, { 14, 272, 16 }, { 273, 16, 272 }, { 16, 273, 18 },
	{ 274, 18, 273 }, { 18, 274, 20 }, { 275, 20, 274 }, { 20, 275, 22 },
	{ 276, 22, 275 }, { 22, 276, 24 }, { 129, 277, 121 }, { 278, 121, 277 },
	{ 121, 278, 113 }, { 279, 113, 278 }, { 113, 279, 105 }, { 280, 105, 279 },
	{ 105, 280, 97 }, { 281, 97, 280 }, { 97, 281, 89 }, { 282, 89, 281 },
	{ 73, 282, 89 }, { 282, 73, 283 }, { 74, 283, 73 }, { 283, 74, 284 },
	{ 76, 284, 74 }, { 284, 76, 285 }, { 78, 285, 76 }, { 285, 78, 286 },
	{ 80, 286, 78 }, { 286, 80, 287 }, { 82, 287, 80 }, { 287, 82, 288 },
	{ 84, 288, 82 }, { 288, 84, 289 }, { 86, 289, 84 }, { 289, 86, 290 },
	{ 88, 290, 86 }, { 40, 291, 48 }, { 292, 48, 291 }, { 48, 292, 56 },
	{ 293, 56, 292 }, { 64, 293, 56 }, { 293, 64, 294 }, { 72, 294, 64 },
	{ 294, 72, 295 }, { 71, 295, 72 }, { 295, 71, 296 }, { 70, 296, 71 },
	{ 296, 70, 297 }, { 69, 297, 70 }, { 297, 69, 298 }, { 68, 298, 69 },
	{ 298, 68, 299 }, { 67, 299, 68 }, { 299, 67, 300 }, { 66, 300, 67 },
	{ 300, 66, 301 }, { 65, 301, 66 }, { 301, 65, 302 }, { 263, 302, 65 },
	{ 302, 263, 303 }, { 237, 303, 263 }, { 303, 237, 304 }, { 213, 304, 237 },
	{ 304, 213, 305 }, { 191, 305, 213 }, { 305, 191, 306 }, { 171, 306, 191 },
	{ 306, 171, 307 }, { 137, 307, 171 }, { 307, 137, 308 }, { 138, 308, 137 },
	{ 308, 138, 309 }, { 140, 309, 138 }, { 309, 140, 310 }, { 142, 310, 140 },
	{ 310, 142, 311 }, { 144, 311, 142 }, { 311, 144, 312 }, { 146, 312, 144 },
	{ 312, 146, 313 }, { 148, 313, 146 }, { 313, 148, 314 }, { 150, 314, 148 },
	{ 314, 150, 315 }, { 152, 315, 150 }, { 315, 152, 316 }, { 153, 316, 152 },
	{ 316, 153, 317 }, { 180, 317, 153 }, { 317, 180, 318 }, { 180, 318, 201 },
	{ 319, 201, 318 }, { 201, 319, 224 }, { 320, 224, 319 }, { 224, 320, 249 },
	{ 321, 249, 320 }, { 249, 321, 276 }, { 8, 276, 321 }, { 276, 8, 24 },
	{ 324, 323, 322 }, { 323, 324, 325 }, { 326, 325, 324 }, { 325, 326, 327 },
	{ 328, 327, 326 }, { 0, 328, 327 }, { 328, 0, 329 }, { 2, 329, 0 },
	{ 329, 2, 330 }, { 4, 330, 2 }, { 330, 4, 331 }, { 6, 331, 4 },
	{ 331, 6, 332 }, { 8, 332, 6 }, { 332, 8, 333 }, { 321, 333, 8 },
	{ 333, 321, 334 }, { 320, 334, 321 }, { 334, 320, 335 }, { 319, 335, 320 },
	{ 335, 319, 336 }, { 318, 336, 319 }, { 336, 318, 337 }, { 317, 337, 318 },
	{ 338, 317, 337 }, { 317, 338, 316 }, { 339, 316, 338 }, { 316, 339, 315 },
	{ 340, 315, 339 }, { 315, 340, 314 }, { 341, 314, 340 }, { 314, 341, 313 },
	{ 342, 313, 341 }, { 313, 342, 312 }, { 343, 312, 342 }, { 312, 343, 311 },
	{ 344, 311, 343 }, { 311, 344, 310 }, { 345, 310, 344 }, { 310, 345, 309 },
	{ 346, 309, 345 }, { 309, 346, 308 }, { 347, 308, 346 }, { 308, 347, 307 },
	{ 348, 307, 347 }, { 307, 348, 306 }, { 348, 306, 349 }, { 306, 349, 305 },
	{ 349, 305, 350 }, { 305, 350, 304 }, { 350, 304, 351 }, { 304, 351, 303 },
	{ 351, 303, 352 }, { 303, 352, 302 }, { 353, 302, 352 }, { 302, 353, 301 },
	{ 354, 301, 353 }, { 301, 354, 300 }, { 355, 300, 354 }, { 300, 355, 299 },
	{ 356, 299, 355 }, { 299, 356, 298 }, { 357, 298, 356 }, { 298, 357, 297 },
	{ 358, 297, 357 }, { 297, 358, 296 }, { 359, 296, 358 }, { 296, 359, 295 },
	{ 360, 295, 359 }, { 295, 360, 294 }, { 358, 361, 359 }, { 361, 358, 362 },
	{ 357, 362, 358 }, { 362, 357, 363 }, { 356, 363, 357 }, { 363, 356, 364 },
	{ 355, 364, 356 }, { 364, 355, 365 }, { 354, 365, 355 }, { 365, 354, 366 },
	{ 353, 366, 354 }, { 366, 353, 367 }, { 352, 367, 353 }, { 368, 352, 367 },
	{ 352, 368, 351 }, { 369, 351, 368 }, { 351, 369, 350 }, { 370, 350, 369 },
	{ 350, 370, 349 }, { 371, 349, 370 }, { 349, 371, 348 }, { 372, 348, 371 },
	{ 348, 372, 347 }, { 373, 347, 372 }, { 346, 373, 347 }, { 374, 346, 373 },
	{ 345, 374, 346 }, { 374, 345, 375 }, { 344, 375, 345 }, { 375, 344, 376 },
	{ 343, 376, 344 }, { 376, 343, 377 }, { 342, 377, 343 }, { 377, 342, 378 },
	{ 341, 378, 342 }, { 378, 341, 379 }, { 340, 379, 341 }, { 379, 340, 380 },
	{ 339, 380, 340 }, { 380, 339, 381 }, { 338, 381, 339 }, { 381, 338, 382 },
	{ 337, 382, 338 }, { 382, 337, 383 }, { 336, 383, 337 }, { 383, 336, 384 },
	{ 336, 384, 335 }, { 385, 335, 384 }, { 335, 385, 334 }, { 386, 334, 385 },
	{ 334, 386, 333 }, { 387, 333, 386 }, { 333, 387, 332 }, { 388, 332, 387 },
	{ 332, 388, 331 }, { 389, 331, 388 }, { 331, 389, 330 }, { 390, 330, 389 },
	{ 330, 390, 329 }, { 391, 329, 390 }, { 329, 391, 328 }, { 392, 328, 391 },
	{ 328, 392, 326 }, { 392, 326, 393 }, { 324, 393, 326 }, { 393, 324, 394 },
	{ 322, 394, 324 }, { 394, 322, 395 }, { 396, 395, 322 }, { 395, 396, 397 },
	{ 363, 398, 362 }, { 398, 363, 399 }, { 364, 399, 363 }, { 399, 364, 400 },
	{ 365, 400, 364 }, { 400, 365, 401 }, { 366, 401, 365 }, { 401, 366, 402 },
	{ 367, 402, 366 }, { 403, 367, 402 }, { 367, 403, 368 }, { 404, 368, 403 },
	{ 368, 404, 369 }, { 405, 369, 404 }, { 369, 405, 370 }, { 406, 370, 405 },
	{ 370, 406, 371 }, { 407, 371, 406 }, { 371, 407, 372 }, { 408, 372, 407 },
	{ 372, 408, 373 }, { 409, 373, 408 }, { 373, 409, 374 }, { 410, 374, 409 },
	{ 375, 410, 374 }, { 410, 375, 411 }, { 376, 411, 375 }, { 411, 376, 412 },
	{ 377, 412, 376 }, { 412, 377, 413 }, { 378, 413, 377 }, { 413, 378, 414 },
	{ 379, 414, 378 }, { 414, 379, 415 }, { 380, 415, 379 }, { 415, 380, 416 },
	{ 381, 416, 380 }, { 416, 381, 417 }, { 382, 417, 381 }, { 417, 382, 418 },
	{ 383, 418, 382 }, { 418, 383, 419 }, { 384, 419, 383 }, { 419, 384, 420 },
	{ 384, 420, 385 }, { 421, 385, 420 }, { 385, 421, 386 }, { 422, 386, 421 },
	{ 386, 422, 387 }, { 423, 387, 422 }, { 387, 423, 388 }, { 424, 388, 423 },
	{ 388, 424, 389 }, { 425, 389, 424 }, { 389, 425, 390 }, { 426, 390, 425 },
	{ 390, 426, 391 }, { 427, 391, 426 }, { 391, 427, 392 }, { 427, 392, 428 },
	{ 393, 428, 392 }, { 428, 393, 429 }, { 394, 429, 393 }, { 429, 394, 430 },
	{ 395, 430, 394 }, { 430, 395, 431 }, { 397, 431, 395 }, { 431, 397, 432 },
	{ 433, 432, 397 }, { 432, 433, 434 }, { 400, 435, 399 }, { 435, 400, 436 },
	{ 401, 436, 400 }, { 436, 401, 437 }, { 402, 437, 401 }, { 438, 402, 437 },
	{ 402, 438, 403 }, { 439, 403, 438 }, { 403, 439, 404 }, { 440, 404, 439 },
	{ 404, 440, 405 }, { 441, 405, 440 }, { 405, 441, 406 }, { 442, 406, 441 },
	{ 406, 442, 407 }, { 443, 407, 442 }, { 407, 443, 408 }, { 444, 408, 443 },
	{ 408, 444, 409 }, { 445, 409, 444 }, { 409, 445, 410 }, { 446, 410, 445 },
	{ 411, 446, 410 }, { 446, 411, 447 }, { 412, 447, 411 }, { 447, 412, 448 },
	{ 413, 448, 412 }, { 448, 413, 449 }, { 414, 449, 413 }, { 449, 414, 450 },
	{ 415, 450, 414 }, { 450, 415, 451 }, { 416, 451, 415 }, { 451, 416, 452 },
	{ 417, 452, 416 }, { 452, 417, 453 }, { 418, 453, 417 }, { 453, 418, 454 },
	{ 419, 454, 418 }, { 454, 419, 455 }, { 420, 455, 419 }, { 455, 420, 456 },
	{ 420, 456, 421 }, { 457, 421, 456 }, { 421, 457, 422 }, { 458, 422, 457 },
	{ 422, 458, 423 }, { 459, 423, 458 }, { 423, 459, 424 }, { 460, 424, 459 },
	{ 424, 460, 425 }, { 461, 425, 460 }, { 425, 461, 426 }, { 461, 426, 462 },
	{ 426, 462, 427 }, { 462, 427, 463 }, { 428, 463, 427 }, { 463, 428, 464 },
	{ 429, 464, 428 }, { 464, 429, 465 }, { 430, 465, 429 }, { 465, 430, 466 },
	{ 431, 466, 430 }, { 466, 431, 467 }, { 432, 467, 431 }, { 467, 432, 468 },
	{ 434, 468, 432 }, { 468, 434, 469 }, { 470, 469, 434 }, { 469, 470, 471 },
	{ 472, 473, 474 }, { 475, 474, 473 }, { 474, 475, 476 }, { 477, 476, 475 },
	{ 476, 477, 478 }, { 477, 478, 471 }, { 479, 471, 478 }, { 471, 479, 469 },
	{ 480, 469, 479 }, { 469, 480, 468 }, { 481, 468, 480 }, { 468, 481, 467 },
	{ 482, 467, 481 }, { 467, 482, 466 }, { 483, 466, 482 }, { 466, 483, 465 },
	{ 484, 465, 483 }, { 465, 484, 464 }, { 485, 464, 484 }, { 464, 485, 463 },
	{ 486, 463, 485 }, { 463, 486, 462 }, { 487, 462, 486 }, { 462, 487, 461 },
	{ 488, 461, 487 }, { 461, 488, 460 }, { 489, 460, 488 }, { 459, 489, 460 },
	{ 490, 459, 489 }, { 458, 490, 459 }, { 491, 458, 490 }, { 457, 491, 458 },
	{ 492, 457, 491 }, { 456, 492, 457 }, { 493, 456, 492 }, { 456, 493, 455 },
	{ 494, 455, 493 }, { 455, 494, 454 }, { 495, 454, 494 }, { 454, 495, 453 },
	{ 496, 453, 495 }, { 453, 496, 452 }, { 497, 452, 496 }, { 452, 497, 451 },
	{ 498, 451, 497 }, { 451, 498, 450 }, { 499, 450, 498 }, { 450, 499, 449 },
	{ 500, 449, 499 }, { 449, 500, 448 }, { 501, 448, 500 }, { 448, 501, 447 },
	{ 502, 447, 501 }, { 447, 502, 446 }, { 503, 446, 502 }, { 446, 503, 445 },
	{ 503, 445, 504 }, { 444, 504, 445 }, { 504, 444, 505 }, { 443, 505, 444 },
	{ 505, 443, 506 }, { 442, 506, 443 }, { 506, 442, 507 }, { 441, 507, 442 },
	{ 507, 441, 508 }, { 440, 508, 441 }, { 508, 440, 509 }, { 439, 509, 440 },
	{ 509, 439, 510 }, { 438, 510, 439 }, { 129, 511, 277 }, { 512, 277, 511 },
	{ 277, 512, 250 }, { 472, 250, 512 }, { 250, 472, 225 }, { 474, 225, 472 },
	{ 225, 474, 202 }, { 476, 202, 474 }, { 202, 476, 181 }, { 478, 181, 476 },
	{ 154, 478, 181 }, { 478, 154, 479 }, { 155, 479, 154 }, { 479, 155, 480 },
	{ 157, 480, 155 }, { 480, 157, 481 }, { 159, 481, 157 }, { 481, 159, 482 },
	{ 161, 482, 159 }, { 482, 161, 483 }, { 163, 483, 161 }, { 483, 163, 484 },
	{ 165, 484, 163 }, { 484, 165, 485 }, { 167, 485, 165 }, { 485, 167, 486 },
	{ 169, 486, 167 }, { 486, 169, 487 }, { 170, 487, 169 }, { 487, 170, 488 },
	{ 190, 488, 170 }, { 488, 190, 489 }, { 212, 489, 190 }, { 489, 212, 490 },
	{ 236, 490, 212 }, { 490, 236, 491 }, { 262, 491, 236 }, { 491, 262, 492 },
	{ 290, 492, 262 }, { 492, 290, 493 }, { 88, 493, 290 }, { 493, 88, 494 },
	{ 87, 494, 88 }, { 494, 87, 495 }, { 96, 495, 87 }, { 495, 96, 496 },
	{ 104, 496, 96 }, { 496, 104, 497 }, { 112, 497, 104 }, { 497, 112, 498 },
	{ 120, 498, 112 }, { 498, 120, 499 }, { 128, 499, 120 }, { 499, 128, 500 },
	{ 136, 500, 128 }, { 500, 136, 501 }, { 135, 501, 136 }, { 501, 135, 502 },
	{ 134, 502, 135 }, { 502, 134, 503 }, { 134, 503, 133 }, { 504, 133, 503 },
	{ 133, 504, 132 }, { 505, 132, 504 }, { 132, 505, 131 }, { 506, 131, 505 },
	{ 131, 506, 130 }, { 507, 130, 506 }, { 130, 507, 513 }, { 508, 513, 507 },
} ;

/* the two animated models' frames. The first never shows models 12, 13, 18 and 22: others are there again */
static Sint32 anim_no1[ANIM_MAX] = {
	5, 16, 27, 31, 32, 33, 34, 35, 36, 6, 7, 8, 9, 10, 11, 8,
	16, 14, 15, 17, 14, 19, 20, 21, 9, 23, 24, 25, 26, 28, 29, 30,
} ;

static Sint32 anim_no2[ANIM_MAX] = {
	37, 48, 59, 63, 64, 65, 66, 67, 68, 38, 39, 40, 41, 42, 43, 44,
	45, 46, 47, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 60, 61, 62,
} ;

/* the lights of the hall's models */
static MODEL_LIGHT light_tbl[LIGHT_MAX] = {
	{ { 0.0f, -0.514f, 0.858f }, 0.16f },
	{ { 0.544f, -0.514f, 0.663f }, 0.16f },
	{ { -0.544f, -0.514f, 0.663f }, 0.16f },
	{ { 0.855f, -0.514f, 0.063f }, 0.16f },
	{ { -0.855f, -0.514f, 0.063f }, 0.16f },
	{ { 0.607f, -0.514f, -0.607f }, 0.16f },
	{ { -0.607f, -0.514f, -0.607f }, 0.16f },
	{ { 0.0f, 0.989f, -0.146f }, 0.1f },
} ;

/* the shape's colour, and what it shines with */
static Float base_tbl[4] = { 1.4f, 0.65f, 0.8f, 0.5f } ;
static Float shine_tbl[4] = { 1.3f, 0.7f, 0.6f, 0.6f } ;

static void shape_color( void ) ;
static void shape_get( Sint32 *obj, VECTOR *v ) ;
static void shape_set( Sint32 *obj, STG_VTX *v ) ;
static Sint32 vtx_set( Sint32 *p, STG_VTX *v ) ;
static void seq_main( void ) ;
static void shape_morph( Sint32 *obj ) ;
static void shape_swell( void ) ;

void stg14_init( Sint32 slot )
{
	Sint32 i, j ;
	Sint32 n ;

	stg14_obj = &stg_obj[slot][0] ;
	for( i = 0 ; i < WAVE_MAX ; i ++ ) wave[i] = 0 ;
	anim_cnt[0] = 0 ;
	anim_cnt[1] = 100 ;
	unk_0C27F43C.x = 0.148155f ;
	unk_0C27F43C.y = 4.424745f ;
	unk_0C27F43C.z = -0.205865f ;
	unk_0C27F448.x = 0.14729f ;
	unk_0C27F448.y = 1.725f ;
	unk_0C27F448.z = -0.242371f ;
	seq_first = 1 ;
	stg14_seq = 3 ;
	seq_mode = 3 ;
	stg14_time = mode_time[3] ;
	STG_LIGHT_INIT( 0.7f, 0, 0x1000, 1.0f, 1.0f, 1.0f ) ;
	for( i = 0 ; i < LIGHT_MAX ; i ++ ) model_light[i] = light_tbl[i] ;
	shape_base[0] = base_tbl[0] ;
	shape_base[1] = base_tbl[1] ;
	shape_base[2] = base_tbl[2] ;
	shape_base[3] = base_tbl[3] ;
	shape_shine[0] = shine_tbl[0] ;
	shape_shine[1] = shine_tbl[1] ;
	shape_shine[2] = shine_tbl[2] ;
	shape_shine[3] = shine_tbl[3] ;
	/* too large for obj_blend_set: the two together come out as BLEND_DST_ALPHA and BLEND_ONE */
	shape_blend[0] = 13 ;
	shape_blend[1] = 9 ;
	shape_get( stg14_obj[OBJ_SHAPE], shape_vtx ) ;
	for( i = 0 ; i < vtx_num ; i ++ ) shape_vtx0[i] = shape_vtx[i] ;
	for( i = 0 ; i < TRI_MAX ; i ++ ) {
		for( j = 0 ; j < 3 ; j ++ ) tri[i][j] = morph_tri[i][j] ;
	}

	/* turn the triangles that face in */
	for( i = 0 ; i < TRI_MAX ; i ++ ) {
		nlUnitNormalVectorCCW( &shape_vtx[tri[i][0]], &shape_vtx[tri[i][1]], &shape_vtx[tri[i][2]], &tri_n[i] ) ;
		if( nlInnerProduct( &tri_n[i], &shape_vtx[tri[i][0]] ) < 0.0f ) {
			n = tri[i][0] ;
			tri[i][0] = tri[i][2] ;
			tri[i][2] = n ;
		}
	}
	shape_pos.x = 0.0f ;
	shape_pos.y = 0.0f ;
	shape_pos.z = 0.0f ;
	seq.loop = 0 ;
	seq.key = 0 ;
	seq.time = 0 ;
	seq.cnt = 0 ;
	seq.end = -1 ;
}

/* set the light a model has of its own */
#define LIGHT_SET( l ) \
	nlObjPutSetGlobalAmbience( ( l ).ambient ) ; \
	stg_light_set( &( l ).v )

void stg14_main( Sint32 slot )
{
	Sint32 n ;
	VECTOR v ;			/* not used */

	stg14_obj = &stg_obj[slot][0] ;
	if( !game_hold ) {
		/* its light by the part it is in: mode_time's 835 and 1433 */
		if( stg14_time < 836 ) {
			stg_ambient = 0.5f ;
			stg_light_ry = 0xB600 ;
			stg_light_rx = 0x4C00 ;
			stg_fade.r = 1.0f ;
			stg_fade.g = 1.0f ;
			stg_fade.b = 0.9f ;
		}
		else if( stg14_time < 1433 ) {
			stg_ambient = 0.669995f ;
			stg_light_ry = 0x600 ;
			stg_light_rx = 0xDC00 ;
			stg_fade.r = 1.0f ;
			stg_fade.g = 0.9f ;
			stg_fade.b = 0.4f ;
		}
		else {
			stg_ambient = 0.609996f ;
			stg_light_ry = 0x6800 ;
			stg_light_rx = 0xDA00 ;
			stg_fade.r = 0.8f ;
			stg_fade.g = 1.0f ;
			stg_fade.b = 0.9f ;
		}
	}
	fade_color_set( stg_fade.r, stg_fade.g, stg_fade.b ) ;
	nlTranslate( 0.0f, 1.0f, 0.0f ) ;
	nlPushMatrix( NULL ) ;
	nlScale( 0.75f, 0.75f, 0.75f ) ;
	nlSetScaleFactor( 0.75f ) ;
	LIGHT_SET( model_light[0] ) ;
	obj_put_lit( stg14_obj[OBJ_BACK] ) ;
	LIGHT_SET( model_light[1] ) ;
	if( !game_hold ) {
		anim_cnt[0] ++ ;
		anim_cnt[1] ++ ;
		/* Tecmo's slip, > for >=: for one frame n is ANIM_MAX, past the end of anim_no1 and of anim_no2 */
		if( anim_cnt[0] > ANIM_MAX * ANIM_TIME ) anim_cnt[0] = 0 ;
		if( anim_cnt[1] > ANIM_MAX * ANIM_TIME ) anim_cnt[1] = 0 ;
	}
	n = anim_cnt[0] / ANIM_TIME ;
	obj_put_lit( stg14_obj[anim_no1[n]] ) ;
	n = anim_cnt[1] / ANIM_TIME ;
	obj_put( stg14_obj[anim_no2[n]] ) ;
	obj_put( stg14_obj[OBJ_PIPE_L] ) ;
	LIGHT_SET( model_light[2] ) ;
	obj_put_lit( stg14_obj[OBJ_PIPE_R] ) ;
	LIGHT_SET( model_light[3] ) ;
	obj_put_lit( stg14_obj[OBJ_COIL_L1] ) ;
	LIGHT_SET( model_light[4] ) ;
	obj_put_lit( stg14_obj[OBJ_COIL_R1] ) ;
	LIGHT_SET( model_light[5] ) ;
	obj_put_lit( stg14_obj[OBJ_COIL_L2] ) ;
	LIGHT_SET( model_light[6] ) ;
	obj_put_lit( stg14_obj[OBJ_COIL_R2] ) ;
	LIGHT_SET( model_light[7] ) ;
	obj_put_lit( stg14_obj[OBJ_FLOOR] ) ;
	nlObjPutSetGlobalAmbience( stg_ambient ) ;
	STG_LIGHT_TURN() ;
	nlPopMatrix( 1 ) ;

	obj_blend_set( stg14_obj[OBJ_SHAPE], shape_blend[0], shape_blend[1] ) ;
	if( !game_hold ) {
		seq_main() ;
		shape_morph( stg14_obj[OBJ_SHAPE_KEY] ) ;
		shape_swell() ;
		shape_set( stg14_obj[OBJ_SHAPE], shape_put ) ;
	}
	nlPushMatrix( NULL ) ;
	if( stg14_seq == 1 ) nlTranslate( -0.04000001f, 1.06f, 0.07f ) ;
	else nlTranslate( 0.2f, 1.0f, 0.0f ) ;
	shape_color() ;
	nlSetScaleFactor( 10.0f ) ;
	nlObjPutCheapEnvMap( stg14_obj[OBJ_SHAPE] ) ;
	obj_put_lit( stg14_obj[OBJ_SHAPE] ) ;
	nlObjPutSetFadeColorBase( 0.0f, 0.0f, 0.0f ) ;
	nlObjPutSetFadeColorOffset( 0.0f, 0.0f, 0.0f ) ;
	nlObjPutSetSaturate( 0.0f, 0.0f ) ;
	nlPopMatrix( 1 ) ;
	nlObjPutSetGlobalAmbience( stg_ambient ) ;
	stg_light_set( &stg_light ) ;
	fade_color_set( stg_fade.r, stg_fade.g, stg_fade.b ) ;
}

/* the waves go on */
#define WAVE_STEP() \
	wave[0] += 0x100 ; \
	wave[1] += 0x100 ; \
	wave[2] += 0x100 ; \
	wave[3] += 0x60 ; \
	wave[4] += 0x100 ; \
	wave[5] += 0x80 ; \
	wave[6] += 0x100 ; \
	wave[7] += 0x50

/* the shape's light and colours */
static void shape_color( void )
{
	VECTOR v ;

	if( !game_hold ) {
		WAVE_STEP() ;
	}
	v.x = nlSin( 0xDE00 ) * nlCos( DEG( 270 ) ) ;
	v.y = nlSin( DEG( 270 ) ) ;
	v.z = nlCos( 0xDE00 ) * nlCos( DEG( 270 ) ) ;
	stg_light_set( &v ) ;
	shape_base[0] = base_tbl[0] + 0.15f * nlSin( wave[0] ) ;
	shape_base[1] = base_tbl[1] + 0.1f * nlSin( wave[1] ) ;
	shape_base[2] = base_tbl[2] + 0.2f * nlSin( wave[2] + DEG( 90 ) ) ;
	shape_base[3] = base_tbl[3] + 0.1f * nlSin( wave[3] ) ;
	/* from base_tbl as well: shine_tbl is only what it starts from */
	shape_shine[0] = base_tbl[0] + 0.2f * nlCos( wave[4] + DEG( 45 ) ) ;
	shape_shine[1] = base_tbl[1] + 0.1f * nlCos( wave[5] ) ;
	shape_shine[2] = base_tbl[2] + 0.2f * nlCos( wave[6] + DEG( 90 ) ) ;
	shape_shine[3] = base_tbl[3] + 0.1f * nlCos( wave[7] + DEG( 45 ) ) ;
	nlObjPutSetFadeColorBase( shape_base[1], shape_base[2], shape_base[3] ) ;
	nlObjPutSetFadeColorOffset( shape_shine[1], shape_shine[2], shape_shine[3] ) ;
	nlObjPutSetGlobalAmbience( shape_base[0] ) ;
	nlObjPutSetSaturate( shape_base[0], shape_shine[0] ) ;
}

/* take a vertex's place, if it is a whole one */
#pragma inline( vtx_get )
static Sint32 vtx_get( Sint32 *p, VECTOR *v )
{
	STG_FLAG_F f ;

	if( p[0] & VTX_WHOLE ) {
		f.flag = p[0] ;
		v->x = f.f ;
		f.flag = p[1] ;
		v->y = f.f ;
		f.flag = p[2] ;
		v->z = f.f ;
		return 1 ;
	}
	return 0 ;
}

/* take a model's vertices */
static void shape_get( Sint32 *obj, VECTOR *v )
{
	Sint32 *p ;
	Sint32 n, i ;

	n = 0 ;
	p = obj + OBJ_HEAD ;
	while( *p ) {
		if( *p < 0 ) p += STRIP_HEAD ;
		if( *p & RUN_STRIP ) {
			i = p[1] ;
			p += RUN_HEAD ;
			while( i > 0 ) {
				if( vtx_get( p, &v[n] ) ) {
					p += VTX_SIZE ;
					n ++ ;
				}
				else p += VTX_REF ;
				i -- ;
			}
		}
		else if( *p & RUN_TRI ) {
			i = p[1] ;
			p += RUN_HEAD ;
			while( i > 0 ) {
				if( vtx_get( p, &v[n] ) ) {
					p += VTX_SIZE ;
					n ++ ;
				}
				else p += VTX_REF ;
				if( vtx_get( p, &v[n] ) ) {
					p += VTX_SIZE ;
					n ++ ;
				}
				else p += VTX_REF ;
				if( vtx_get( p, &v[n] ) ) {
					p += VTX_SIZE ;
					n ++ ;
				}
				else p += VTX_REF ;
				i -- ;
			}
		}
		else break ;
	}
	vtx_num = n ;
}

/* put the vertices in its model */
static void shape_set( Sint32 *obj, STG_VTX *v )
{
	Sint32 *p, *q ;
	Sint32 n, i ;

	n = 0 ;
	p = obj + OBJ_HEAD ;
	while( *p ) {
		if( *p < 0 ) p += STRIP_HEAD ;
		q = p + 1 ;
		if( *p & RUN_STRIP ) {
			i = *q ;
			p += RUN_HEAD ;
			while( i > 0 ) {
				if( vtx_set( p, &v[n] ) ) {
					p += VTX_SIZE ;
					n ++ ;
				}
				else p += VTX_REF ;
				i -- ;
			}
		}
		else if( *p & RUN_TRI ) {
			i = *q ;
			p += RUN_HEAD ;
			while( i > 0 ) {
				if( vtx_set( p, &v[n] ) ) {
					p += VTX_SIZE ;
					n ++ ;
				}
				else p += VTX_REF ;
				if( vtx_set( p, &v[n] ) ) {
					p += VTX_SIZE ;
					n ++ ;
				}
				else p += VTX_REF ;
				if( vtx_set( p, &v[n] ) ) {
					p += VTX_SIZE ;
					n ++ ;
				}
				else p += VTX_REF ;
				i -- ;
			}
		}
		else break ;
	}
}

/* put a vertex's place and normal, if it is a whole one */
static Sint32 vtx_set( Sint32 *p, STG_VTX *v )
{
	STG_FLAG_F f ;

	if( p[0] & VTX_WHOLE ) {
		f.f = v->x.f ;
		p[0] = f.flag | 1 ;
		f.f = v->y ;
		p[1] = f.flag ;
		f.f = v->z ;
		p[2] = f.flag ;
		f.f = v->nx ;
		p[3] = f.flag ;
		f.f = v->ny ;
		p[4] = f.flag ;
		f.f = v->nz ;
		p[5] = f.flag ;
		return 1 ;
	}
	return 0 ;
}

/* go to a step's end at once, so that the next is read */
#define SEQ_NEXT()	seq.time = seq.cnt + 2

/* set the motion a part begins with, and the one it goes on with */
#define SEQ_START( tbl ) \
	seq.loop = 0 ; \
	seq_p = ( tbl ) ; \
	seq.end = 0 ; \
	SEQ_NEXT()

#define SEQ_LOOP( tbl ) \
	seq.loop = 1 ; \
	seq_p = ( tbl ) ; \
	seq.end = 0 ; \
	SEQ_NEXT()

/* step the shape's motion */
static void seq_main( void )
{
	Sint32 i ;
	Sint32 n ;

	if( seq_first ) {
		seq_first = 0 ;
		if( ( n = seq_mode ) == 0 ) seq_p = seq_start0 ;
		else if( n == 1 ) seq_p = seq_start1 ;
		else if( n == 2 ) seq_p = seq_start2 ;
		else seq_p = seq_start3 ;
		seq.loop = 0 ;
		seq.end = 0 ;
		SEQ_NEXT() ;
		for( i = 0 ; i < mode_time[seq_mode] ; i ++ ) {
			swell_ang = swell_ang + 0x100 & 0xFFFF ;
			WAVE_STEP() ;
		}
	}
	else {
		stg14_time ++ ;
		if( seq.end == -1 ) {
			if( !stg14_seq ) {
				if( seq.loop == 0 ) { SEQ_LOOP( seq_loop0 ) ; }
				else if( seq.loop == 1 ) { SEQ_START( seq_start0 ) ; }
			}
			else if( stg14_seq == 1 ) {
				if( seq.loop == 0 ) { SEQ_LOOP( seq_loop1 ) ; }
				else if( seq.loop == 1 ) { SEQ_START( seq_start1 ) ; }
			}
			else if( stg14_seq == 2 ) {
				if( seq.loop == 0 ) { SEQ_LOOP( seq_loop2 ) ; }
				else if( seq.loop == 1 ) { SEQ_START( seq_start2 ) ; }
			}
			else {
				if( seq.loop == 0 ) { SEQ_LOOP( seq_loop3 ) ; }
				else if( seq.loop == 1 ) { SEQ_START( seq_start3 ) ; }
			}
		}
	}
	if( seq.cnt + 2 == seq.time ) {
		switch( *seq_p ) {
		case SEQ_KEY :
			seq_p ++ ;
			seq.key = *seq_p ++ ;
			seq.time = *seq_p ++ ;
			seq.cnt = 0 ;
			break ;
		case SEQ_HOLD :
			seq_p ++ ;
			seq.key = *seq_p ++ ;
			seq.end = -1 ;
			seq.cnt = seq.time - 1 ;
			break ;
		case SEQ_END :
			seq.end = -1 ;
			seq.cnt = seq.time - 1 ;
			break ;
		default :		/* no such step: stop here */
			while( 1 ) task_sleep( 1 ) ;		/* no such step: the stage stops here */
			break ;
		}
	}
	else seq.cnt ++ ;
}

/* move the vertices of a model towards the key's, to be there when its time is over */
static void shape_morph( Sint32 *obj )
{
	MORPH_VTX *v ;
	Sint32 *ofs ;
	STG_FLAG_F f ;
	Float rest ;
	MORPH_KEY *key ;
	VECTOR *to ;
	Uint32 *p ;
	Uint32 adr ;

	key = &key_tbl[seq.key] ;
	if( stg_bank == 0 ) adr = STG_DAT_ADR0 ;
	else adr = STG_DAT_ADR1 ;
	p = ( Uint32 * )key ;		/* read as two words: key->ofs and key->pos make other code */
	ofs = ( Sint32 * )( p[0] + adr ) ;
	to = ( VECTOR * )( p[1] + adr ) ;
	rest = seq.time - seq.cnt ;
	while( *ofs != -1 ) {
		v = ( MORPH_VTX * )( ( Uint32 )obj + *ofs ) ;
		ofs ++ ;
		f.f = v->x.f + ( to->x - v->x.f ) / rest ;
		v->x.flag = f.flag | 1 ;
		f.f = v->y.f + ( to->y - v->y.f ) / rest ;
		v->y.flag = f.flag ;
		f.f = v->z.f + ( to->z - v->z.f ) / rest ;
		v->z.flag = f.flag ;
		to ++ ;
	}
	shape_pos.x += ( key_pos[seq.key].x - shape_pos.x ) / rest ;
	shape_pos.y += ( key_pos[seq.key].y - shape_pos.y ) / rest ;
	shape_pos.z += ( key_pos[seq.key].z - shape_pos.z ) / rest ;
	shape_get( obj, shape_vtx ) ;
}

/* swell the shape in waves by its height, five to a metre, and make its normals from its triangles */
static void shape_swell( void )
{
	Sint32 i, j, ang ;
	Float d ;
	VECTOR v ;

	swell_ang = swell_ang + 0x100 & 0xFFFF ;
	for( i = 0 ; i < vtx_num ; i ++ ) {
		ang = swell_ang + ( Sint32 )( shape_vtx0[i].y * ( 5 * 65536.0f ) ) ;
		d = 0.001f * nlSin( ang ) ;
		v.x = shape_vtx[i].x ;
		v.y = shape_vtx[i].y + 0.15f ;
		v.z = shape_vtx[i].z + 0.16f ;
		if( 0.0f == v.x + v.y + v.z ) {
			v.x = 0.000001f ;
			v.y = 0.000001f ;
			v.z = 0.000001f ;
		}
		nlVoidUnitVector( &v ) ;
		shape_put[i].x.f = shape_vtx[i].x + v.x * d ;
		shape_put[i].y = shape_vtx[i].y + v.y * d ;
		shape_put[i].z = shape_vtx[i].z + v.z * d ;
		shape_put[i].nx = 0.0f ;
		shape_put[i].ny = 0.0f ;
		shape_put[i].nz = 0.0f ;
	}
	for( i = 0 ; i < TRI_MAX ; i ++ ) {
		nlUnitNormalVectorCCW( ( VECTOR * )&shape_put[tri[i][0]], ( VECTOR * )&shape_put[tri[i][1]], ( VECTOR * )&shape_put[tri[i][2]], &tri_n[i] ) ;
		for( j = 0 ; j < 3 ; j ++ ) {
			shape_put[tri[i][j]].nx += tri_n[i].x ;
			shape_put[tri[i][j]].ny += tri_n[i].y ;
			shape_put[tri[i][j]].nz += tri_n[i].z ;
		}
	}
	for( i = 0 ; i < vtx_num ; i ++ ) nlVoidUnitVector( ( VECTOR * )&shape_put[i].nx ) ;
}

/* the stage's place in texdraw.c's stg_tex_tbl; nothing is left in it */
void stg14_tex_draw( void )
{
}
