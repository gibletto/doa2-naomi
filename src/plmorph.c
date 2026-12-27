/* The parts of a fighter's model that change shape: the faces it makes, and its blinking; the hands as
   they open and close; the upper arms as the elbows bend; and what springs (bounce.c). Each is drawn into the
   model's vertices, between shapes that the character's file has. */
#include "types.h"
#include "sega.h"
#include "matrix.h"
#include "chr_id.h"
#include "gamenow.h"
#include "player.h"
#include "model.h"
#include "partner.h"
#include "plwork.h"
#include "replay.h"
#include "modelobj.h"
#include "chr_load.h"
#include "movedata.h"
#include "pldraw.h"
#include "winpose.h"
#include "bounce.h"
#include "plmorph.h"
#include "stgnow.h"

MORPH morph[MORPH_PL_MAX] ;
FACE_ASK face_ask[MORPH_PL_MAX] ;
HAND_ASK hand_ask[MORPH_PL_MAX][2] ;
FACE_ONE face_one[MORPH_PL_MAX] ;
Sint32 blink_wait[2] ;
FACE_WORK face_work[MORPH_PL_MAX] ;
FACE_MOVE mouth_work[MORPH_PL_MAX] ;
BUST_WORK bust_work[MORPH_PL_MAX] ;
HAND_WORK hand_work[MORPH_PL_MAX][2] ;
Float elbow_bend[MORPH_PL_MAX][2] ;

/* no scene shows, but for one that the players fight in */
#define SCENE_OFF	( !conte_on || conte_fight )
/* a scene shows that they do not fight in */
#define SCENE_ON	( conte_on && conte_fight == 0 )

static Sint32 morph_chr_ck( MORPH *w ) ;
static void face_move_ck( MORPH *w, Sint32 pl ) ;
static void face_next( MORPH *w, Sint32 pl ) ;
static void hand_next( Sint32 pl ) ;
static void hand_put( MORPH *w, HAND_WORK *h ) ;
static void wrist_put( MORPH *w, HAND_WORK *h ) ;

/* a costume with no parts: for each of FACE_SHAPE_MAX shapes of the face, and of the mouth, the one in the
   file or -1; the hands, by hand_shape_set's number; and how many shapes of each the file has */
static Sint16 none_face[FACE_SHAPE_MAX] = {
	0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 none_mouth[FACE_SHAPE_MAX] = {
	0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static HAND_SHAPE none_hand2[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static HAND_SHAPE none_hand[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 *none_face_map[COSTUME_MAX] = { none_face, none_face, none_face, none_face, none_face, none_face } ;
static Sint16 *none_mouth_map[COSTUME_MAX] = { none_mouth, none_mouth, none_mouth, none_mouth, none_mouth, none_mouth } ;
static HAND_SHAPE *none_hand2_tbl[COSTUME_MAX] = { none_hand2, none_hand2, none_hand2, none_hand2, none_hand2, none_hand2 } ;
static HAND_SHAPE *none_hand_tbl[COSTUME_MAX] = { none_hand, none_hand, none_hand, none_hand, none_hand, none_hand } ;
static Sint16 none_face_num[COSTUME_MAX] = { 0, 0, 0, 0, 0, 0 } ;
static Sint16 none_mouth_num[COSTUME_MAX] = { 0, 0, 0, 0, 0, 0 } ;
static Sint16 none_hand2_num[COSTUME_MAX] = { 0, 0, 0, 0, 0, 0 } ;
static Sint16 none_hand_num[COSTUME_MAX] = { 0, 0, 0, 0, 0, 0 } ;

/* ZACK */
static Sint16 zack_face_1[FACE_SHAPE_MAX] = {
	1, 0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 zack_mouth_1[FACE_SHAPE_MAX] = {
	5, -1, 0, 1, -1, 3, -1, 2, 4, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 zack_key_1_1[] = { 0, 1, 2 } ;
static Sint16 zack_key_1_2[] = { 3, 4, 5 } ;
static Sint16 zack_key_1_3[] = { 6 } ;
static Sint16 zack_key_1_4[] = { 7, 8, 9 } ;
static HAND_SHAPE zack_hand2_1[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, zack_key_1_1 }, { 0, NULL }, { 0, NULL },
	{ 3, zack_key_1_2 }, { 0, NULL }, { 3, zack_key_1_2 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, zack_key_1_3 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 3, zack_key_1_4 }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 zack_key_1_5[] = { 0, 1, 2 } ;
static Sint16 zack_key_1_6[] = { 3, 4, 5 } ;
static Sint16 zack_key_1_7[] = { 6 } ;
static Sint16 zack_key_1_8[] = { 7, 8, 9 } ;
static HAND_SHAPE zack_hand_1[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, zack_key_1_5 }, { 0, NULL }, { 0, NULL },
	{ 3, zack_key_1_6 }, { 0, NULL }, { 3, zack_key_1_6 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, zack_key_1_7 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 3, zack_key_1_8 }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 zack_face_2[FACE_SHAPE_MAX] = {
	1, 0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 zack_mouth_2[FACE_SHAPE_MAX] = {
	5, -1, 0, 1, -1, 3, -1, 2, 4, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 zack_key_2_1[] = { 0, 1, 2 } ;
static Sint16 zack_key_2_2[] = { 3, 4, 5 } ;
static Sint16 zack_key_2_3[] = { 6 } ;
static Sint16 zack_key_2_4[] = { 7, 8, 9 } ;
static HAND_SHAPE zack_hand2_2[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, zack_key_2_1 }, { 0, NULL }, { 0, NULL },
	{ 3, zack_key_2_2 }, { 0, NULL }, { 3, zack_key_2_2 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, zack_key_2_3 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 3, zack_key_2_4 }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 zack_key_2_5[] = { 0, 1, 2 } ;
static Sint16 zack_key_2_6[] = { 3, 4, 5 } ;
static Sint16 zack_key_2_7[] = { 6 } ;
static Sint16 zack_key_2_8[] = { 7, 8, 9 } ;
static HAND_SHAPE zack_hand_2[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, zack_key_2_5 }, { 0, NULL }, { 0, NULL },
	{ 3, zack_key_2_6 }, { 0, NULL }, { 3, zack_key_2_6 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, zack_key_2_7 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 3, zack_key_2_8 }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 zack_face_3[FACE_SHAPE_MAX] = {
	1, 0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 zack_mouth_3[FACE_SHAPE_MAX] = {
	5, -1, 0, 1, -1, 3, -1, 2, 4, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 zack_key_3_1[] = { 0, 1, 2 } ;
static Sint16 zack_key_3_2[] = { 3, 4, 5 } ;
static Sint16 zack_key_3_3[] = { 6 } ;
static Sint16 zack_key_3_4[] = { 7, 8, 9 } ;
static HAND_SHAPE zack_hand2_3[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, zack_key_3_1 }, { 0, NULL }, { 0, NULL },
	{ 3, zack_key_3_2 }, { 0, NULL }, { 3, zack_key_3_2 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, zack_key_3_3 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 3, zack_key_3_4 }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 zack_key_3_5[] = { 0, 1, 2 } ;
static Sint16 zack_key_3_6[] = { 3, 4, 5 } ;
static Sint16 zack_key_3_7[] = { 6 } ;
static Sint16 zack_key_3_8[] = { 7, 8, 9 } ;
static HAND_SHAPE zack_hand_3[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, zack_key_3_5 }, { 0, NULL }, { 0, NULL },
	{ 3, zack_key_3_6 }, { 0, NULL }, { 3, zack_key_3_6 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, zack_key_3_7 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 3, zack_key_3_8 }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 *zack_face_map[COSTUME_MAX] = { zack_face_1, zack_face_2, zack_face_3, none_face, none_face, none_face } ;
static Sint16 *zack_mouth_map[COSTUME_MAX] = { zack_mouth_1, zack_mouth_2, zack_mouth_3, none_mouth, none_mouth, none_mouth } ;
static HAND_SHAPE *zack_hand2_tbl[COSTUME_MAX] = { zack_hand2_1, zack_hand2_2, zack_hand2_3, none_hand2, none_hand2, none_hand2 } ;
static HAND_SHAPE *zack_hand_tbl[COSTUME_MAX] = { zack_hand_1, zack_hand_2, zack_hand_3, none_hand, none_hand, none_hand } ;
static Sint16 zack_face_num[COSTUME_MAX] = { 1, 1, 1, 0, 0, 0 } ;
static Sint16 zack_mouth_num[COSTUME_MAX] = { 5, 5, 5, 0, 0, 0 } ;
static Sint16 zack_hand2_num[COSTUME_MAX] = { 10, 10, 10, 0, 0, 0 } ;
static Sint16 zack_hand_num[COSTUME_MAX] = { 10, 10, 10, 0, 0, 0 } ;

/* TINA */
static Sint16 tina_face_1[FACE_SHAPE_MAX] = {
	3, 0, -1, -1, -1, -1, -1, -1, 1, 2, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 tina_mouth_1[FACE_SHAPE_MAX] = {
	11, 7, 0, 3, -1, 4, -1, 5, 1, 2, 6, 8,
	10, -1, -1, 9, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 tina_key_1_1[] = { 0, 1, 2 } ;
static Sint16 tina_key_1_2[] = { 3, 4, 5 } ;
static Sint16 tina_key_1_3[] = { 6, 7, 8 } ;
static Sint16 tina_key_1_4[] = { 9 } ;
static Sint16 tina_key_1_5[] = { 10, 11, 12, 0 } ;
static HAND_SHAPE tina_hand2_1[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, tina_key_1_1 }, { 0, NULL }, { 3, tina_key_1_2 },
	{ 3, tina_key_1_3 }, { 0, NULL }, { 3, tina_key_1_3 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, tina_key_1_4 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 3, tina_key_1_5 }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 tina_key_1_6[] = { 0, 1, 2 } ;
static Sint16 tina_key_1_7[] = { 3, 4, 5 } ;
static Sint16 tina_key_1_8[] = { 6, 7, 8 } ;
static Sint16 tina_key_1_9[] = { 9 } ;
static Sint16 tina_key_1_10[] = { 10, 11, 12, 0 } ;
static HAND_SHAPE tina_hand_1[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, tina_key_1_6 }, { 0, NULL }, { 3, tina_key_1_7 },
	{ 3, tina_key_1_8 }, { 0, NULL }, { 3, tina_key_1_8 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, tina_key_1_9 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 3, tina_key_1_10 }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 tina_face_2[FACE_SHAPE_MAX] = {
	3, 0, -1, -1, -1, -1, -1, -1, 1, 2, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 tina_mouth_2[FACE_SHAPE_MAX] = {
	11, 7, 0, 3, -1, 4, -1, 5, 1, 2, 6, 8,
	10, -1, -1, 9, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 tina_key_2_1[] = { 0, 1, 2 } ;
static Sint16 tina_key_2_2[] = { 3, 4, 5 } ;
static Sint16 tina_key_2_3[] = { 6, 7, 8 } ;
static Sint16 tina_key_2_4[] = { 9 } ;
static Sint16 tina_key_2_5[] = { 10, 11, 12, 0 } ;
static HAND_SHAPE tina_hand2_2[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, tina_key_2_1 }, { 0, NULL }, { 3, tina_key_2_2 },
	{ 3, tina_key_2_3 }, { 0, NULL }, { 3, tina_key_2_3 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, tina_key_2_4 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 3, tina_key_2_5 }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 tina_key_2_6[] = { 0, 1, 2 } ;
static Sint16 tina_key_2_7[] = { 3, 4, 5 } ;
static Sint16 tina_key_2_8[] = { 6, 7, 8 } ;
static Sint16 tina_key_2_9[] = { 9 } ;
static Sint16 tina_key_2_10[] = { 10, 11, 12, 0 } ;
static HAND_SHAPE tina_hand_2[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, tina_key_2_6 }, { 0, NULL }, { 3, tina_key_2_7 },
	{ 3, tina_key_2_8 }, { 0, NULL }, { 3, tina_key_2_8 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, tina_key_2_9 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 3, tina_key_2_10 }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 tina_face_3[FACE_SHAPE_MAX] = {
	3, 0, -1, -1, -1, -1, -1, -1, 1, 2, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 tina_mouth_3[FACE_SHAPE_MAX] = {
	11, 7, 0, 3, -1, 4, -1, 5, 1, 2, 6, 8,
	10, -1, -1, 9, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 tina_key_3_1[] = { 0, 1, 2 } ;
static Sint16 tina_key_3_2[] = { 3, 4, 5 } ;
static Sint16 tina_key_3_3[] = { 6, 7, 8 } ;
static Sint16 tina_key_3_4[] = { 9 } ;
static Sint16 tina_key_3_5[] = { 10, 11, 12, 0 } ;
static HAND_SHAPE tina_hand2_3[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, tina_key_3_1 }, { 0, NULL }, { 3, tina_key_3_2 },
	{ 3, tina_key_3_3 }, { 0, NULL }, { 3, tina_key_3_3 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, tina_key_3_4 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 3, tina_key_3_5 }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 tina_key_3_6[] = { 0, 1, 2 } ;
static Sint16 tina_key_3_7[] = { 3, 4, 5 } ;
static Sint16 tina_key_3_8[] = { 6, 7, 8 } ;
static Sint16 tina_key_3_9[] = { 9 } ;
static Sint16 tina_key_3_10[] = { 10, 11, 12, 0 } ;
static HAND_SHAPE tina_hand_3[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, tina_key_3_6 }, { 0, NULL }, { 3, tina_key_3_7 },
	{ 3, tina_key_3_8 }, { 0, NULL }, { 3, tina_key_3_8 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, tina_key_3_9 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 3, tina_key_3_10 }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 *tina_face_map[COSTUME_MAX] = { tina_face_1, tina_face_2, tina_face_3, none_face, none_face, none_face } ;
static Sint16 *tina_mouth_map[COSTUME_MAX] = { tina_mouth_1, tina_mouth_2, tina_mouth_3, none_mouth, none_mouth, none_mouth } ;
static HAND_SHAPE *tina_hand2_tbl[COSTUME_MAX] = { tina_hand2_1, tina_hand2_2, tina_hand2_3, none_hand2, none_hand2, none_hand2 } ;
static HAND_SHAPE *tina_hand_tbl[COSTUME_MAX] = { tina_hand_1, tina_hand_2, tina_hand_3, none_hand, none_hand, none_hand } ;
static Sint16 tina_face_num[COSTUME_MAX] = { 3, 3, 3, 0, 0, 0 } ;
static Sint16 tina_mouth_num[COSTUME_MAX] = { 11, 11, 11, 0, 0, 0 } ;
static Sint16 tina_hand2_num[COSTUME_MAX] = { 13, 13, 13, 0, 0, 0 } ;
static Sint16 tina_hand_num[COSTUME_MAX] = { 13, 13, 13, 0, 0, 0 } ;

/* JANNLEE */
static Sint16 jannlee_face_1[FACE_SHAPE_MAX] = {
	2, 0, -1, -1, -1, -1, -1, -1, 1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 jannlee_mouth_1[FACE_SHAPE_MAX] = {
	4, -1, 0, -1, -1, 2, -1, 3, 1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 jannlee_key_1_1[] = { 0, 1, 2 } ;
static Sint16 jannlee_key_1_2[] = { 3, 4, 5 } ;
static Sint16 jannlee_key_1_3[] = { 6, 7, 8 } ;
static Sint16 jannlee_key_1_4[] = { 9 } ;
static Sint16 jannlee_key_1_5[] = { 10, 11, 12, 0 } ;
static HAND_SHAPE jannlee_hand2_1[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, jannlee_key_1_1 }, { 0, NULL }, { 3, jannlee_key_1_2 },
	{ 3, jannlee_key_1_3 }, { 0, NULL }, { 3, jannlee_key_1_3 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, jannlee_key_1_4 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 3, jannlee_key_1_5 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 jannlee_key_1_6[] = { 0, 1, 2 } ;
static Sint16 jannlee_key_1_7[] = { 3, 4, 5 } ;
static Sint16 jannlee_key_1_8[] = { 6, 7, 8 } ;
static Sint16 jannlee_key_1_9[] = { 9 } ;
static Sint16 jannlee_key_1_10[] = { 10, 11, 12, 0 } ;
static HAND_SHAPE jannlee_hand_1[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, jannlee_key_1_6 }, { 0, NULL }, { 3, jannlee_key_1_7 },
	{ 3, jannlee_key_1_8 }, { 0, NULL }, { 3, jannlee_key_1_8 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, jannlee_key_1_9 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 3, jannlee_key_1_10 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 jannlee_face_3[FACE_SHAPE_MAX] = {
	2, 0, -1, -1, -1, -1, -1, -1, 1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 jannlee_mouth_3[FACE_SHAPE_MAX] = {
	4, -1, 0, -1, -1, 2, -1, 3, 1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 jannlee_key_3_1[] = { 0, 1, 2 } ;
static Sint16 jannlee_key_3_2[] = { 3, 4, 5 } ;
static Sint16 jannlee_key_3_3[] = { 6, 7, 8 } ;
static Sint16 jannlee_key_3_4[] = { 9 } ;
static Sint16 jannlee_key_3_5[] = { 10, 11, 12, 0 } ;
static HAND_SHAPE jannlee_hand2_3[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, jannlee_key_3_1 }, { 0, NULL }, { 3, jannlee_key_3_2 },
	{ 3, jannlee_key_3_3 }, { 0, NULL }, { 3, jannlee_key_3_3 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, jannlee_key_3_4 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 3, jannlee_key_3_5 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 jannlee_key_3_6[] = { 0, 1, 2 } ;
static Sint16 jannlee_key_3_7[] = { 3, 4, 5 } ;
static Sint16 jannlee_key_3_8[] = { 6, 7, 8 } ;
static Sint16 jannlee_key_3_9[] = { 9 } ;
static Sint16 jannlee_key_3_10[] = { 10, 11, 12, 0 } ;
static HAND_SHAPE jannlee_hand_3[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, jannlee_key_3_6 }, { 0, NULL }, { 3, jannlee_key_3_7 },
	{ 3, jannlee_key_3_8 }, { 0, NULL }, { 3, jannlee_key_3_8 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, jannlee_key_3_9 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 3, jannlee_key_3_10 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 *jannlee_face_map[COSTUME_MAX] = { jannlee_face_1, jannlee_face_1, jannlee_face_3, none_face, none_face, none_face } ;
static Sint16 *jannlee_mouth_map[COSTUME_MAX] = { jannlee_mouth_1, jannlee_mouth_1, jannlee_mouth_3, none_mouth, none_mouth, none_mouth } ;
static HAND_SHAPE *jannlee_hand2_tbl[COSTUME_MAX] = { jannlee_hand2_1, jannlee_hand2_1, jannlee_hand2_3, none_hand2, none_hand2, none_hand2 } ;
static HAND_SHAPE *jannlee_hand_tbl[COSTUME_MAX] = { jannlee_hand_1, jannlee_hand_1, jannlee_hand_3, none_hand, none_hand, none_hand } ;
static Sint16 jannlee_face_num[COSTUME_MAX] = { 2, 2, 2, 0, 0, 0 } ;
static Sint16 jannlee_mouth_num[COSTUME_MAX] = { 4, 4, 4, 0, 0, 0 } ;
static Sint16 jannlee_hand2_num[COSTUME_MAX] = { 13, 13, 13, 0, 0, 0 } ;
static Sint16 jannlee_hand_num[COSTUME_MAX] = { 13, 13, 13, 0, 0, 0 } ;

/* EIN */
static Sint16 ein_face_1[FACE_SHAPE_MAX] = {
	4, 0, -1, -1, -1, -1, -1, -1, 1, 2, 3, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 ein_mouth_1[FACE_SHAPE_MAX] = {
	10, 8, 0, -1, -1, 2, -1, 1, -1, -1, 5, 3,
	4, 6, 7, 9, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 ein_key_1_1[] = { 0, 1, 2 } ;
static Sint16 ein_key_1_2[] = { 3, 4, 5 } ;
static Sint16 ein_key_1_3[] = { 6, 7, 8 } ;
static Sint16 ein_key_1_4[] = { 9 } ;
static Sint16 ein_key_1_5[] = { 10, 11, 12, 0 } ;
static HAND_SHAPE ein_hand2_1[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, ein_key_1_1 }, { 0, NULL }, { 3, ein_key_1_2 },
	{ 3, ein_key_1_3 }, { 0, NULL }, { 3, ein_key_1_3 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, ein_key_1_4 }, { 0, NULL },
	{ 0, NULL }, { 3, ein_key_1_5 }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 ein_key_1_6[] = { 0, 1, 2 } ;
static Sint16 ein_key_1_7[] = { 3, 4, 5 } ;
static Sint16 ein_key_1_8[] = { 6, 7, 8 } ;
static Sint16 ein_key_1_9[] = { 9 } ;
static Sint16 ein_key_1_10[] = { 10, 11, 12, 0 } ;
static HAND_SHAPE ein_hand_1[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, ein_key_1_6 }, { 0, NULL }, { 3, ein_key_1_7 },
	{ 3, ein_key_1_8 }, { 0, NULL }, { 3, ein_key_1_8 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, ein_key_1_9 }, { 0, NULL },
	{ 0, NULL }, { 3, ein_key_1_10 }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 ein_face_2[FACE_SHAPE_MAX] = {
	4, 0, -1, -1, -1, -1, -1, -1, 1, 2, 3, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 ein_mouth_2[FACE_SHAPE_MAX] = {
	10, 8, 0, -1, -1, 2, -1, 1, -1, -1, 5, 3,
	4, 6, 7, 9, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 ein_key_2_1[] = { 0, 1, 2 } ;
static Sint16 ein_key_2_2[] = { 3, 4, 5 } ;
static Sint16 ein_key_2_3[] = { 6, 7, 8 } ;
static Sint16 ein_key_2_4[] = { 9 } ;
static Sint16 ein_key_2_5[] = { 10, 11, 12, 0 } ;
static HAND_SHAPE ein_hand2_2[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, ein_key_2_1 }, { 0, NULL }, { 3, ein_key_2_2 },
	{ 3, ein_key_2_3 }, { 0, NULL }, { 3, ein_key_2_3 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, ein_key_2_4 }, { 0, NULL },
	{ 0, NULL }, { 3, ein_key_2_5 }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 ein_key_2_6[] = { 0, 1, 2 } ;
static Sint16 ein_key_2_7[] = { 3, 4, 5 } ;
static Sint16 ein_key_2_8[] = { 6, 7, 8 } ;
static Sint16 ein_key_2_9[] = { 9 } ;
static Sint16 ein_key_2_10[] = { 10, 11, 12, 0 } ;
static HAND_SHAPE ein_hand_2[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, ein_key_2_6 }, { 0, NULL }, { 3, ein_key_2_7 },
	{ 3, ein_key_2_8 }, { 0, NULL }, { 3, ein_key_2_8 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, ein_key_2_9 }, { 0, NULL },
	{ 0, NULL }, { 3, ein_key_2_10 }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 *ein_face_map[COSTUME_MAX] = { ein_face_1, ein_face_2, none_face, none_face, none_face, none_face } ;
static Sint16 *ein_mouth_map[COSTUME_MAX] = { ein_mouth_1, ein_mouth_2, none_mouth, none_mouth, none_mouth, none_mouth } ;
static HAND_SHAPE *ein_hand2_tbl[COSTUME_MAX] = { ein_hand2_1, ein_hand2_2, none_hand2, none_hand2, none_hand2, none_hand2 } ;
static HAND_SHAPE *ein_hand_tbl[COSTUME_MAX] = { ein_hand_1, ein_hand_2, none_hand, none_hand, none_hand, none_hand } ;
static Sint16 ein_face_num[COSTUME_MAX] = { 4, 4, 0, 0, 0, 0 } ;
static Sint16 ein_mouth_num[COSTUME_MAX] = { 10, 10, 0, 0, 0, 0 } ;
static Sint16 ein_hand2_num[COSTUME_MAX] = { 13, 13, 0, 0, 0, 0 } ;
static Sint16 ein_hand_num[COSTUME_MAX] = { 13, 13, 0, 0, 0, 0 } ;

/* HAYABUSA */
static Sint16 hayabusa_face_1[FACE_SHAPE_MAX] = {
	2, 0, -1, -1, -1, -1, -1, -1, 1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 hayabusa_mouth_1[FACE_SHAPE_MAX] = {
	5, -1, 0, -1, -1, -1, -1, 2, 1, 3, 4, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 hayabusa_key_1_1[] = { 0, 1, 2 } ;
static Sint16 hayabusa_key_1_2[] = { 3, 4, 5 } ;
static Sint16 hayabusa_key_1_3[] = { 6, 7, 8 } ;
static Sint16 hayabusa_key_1_4[] = { 10 } ;
static Sint16 hayabusa_key_1_5[] = { 0, 1, 9 } ;
static Sint16 hayabusa_key_1_6[] = { 11, 12, 13 } ;
static HAND_SHAPE hayabusa_hand2_1[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, hayabusa_key_1_1 }, { 0, NULL }, { 3, hayabusa_key_1_2 },
	{ 3, hayabusa_key_1_3 }, { 0, NULL }, { 3, hayabusa_key_1_3 }, { 0, NULL },
	{ 3, hayabusa_key_1_5 }, { 3, hayabusa_key_1_5 }, { 1, hayabusa_key_1_4 }, { 0, NULL },
	{ 0, NULL }, { 3, hayabusa_key_1_6 }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 hayabusa_key_1_7[] = { 0, 1, 2 } ;
static Sint16 hayabusa_key_1_8[] = { 3, 4, 5 } ;
static Sint16 hayabusa_key_1_9[] = { 6, 7, 8 } ;
static Sint16 hayabusa_key_1_10[] = { 9 } ;
static Sint16 hayabusa_key_1_11[] = { 10, 11, 12, 0 } ;
static HAND_SHAPE hayabusa_hand_1[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, hayabusa_key_1_7 }, { 0, NULL }, { 3, hayabusa_key_1_8 },
	{ 3, hayabusa_key_1_9 }, { 0, NULL }, { 3, hayabusa_key_1_9 }, { 0, NULL },
	{ 3, hayabusa_key_1_7 }, { 3, hayabusa_key_1_7 }, { 1, hayabusa_key_1_10 }, { 0, NULL },
	{ 0, NULL }, { 3, hayabusa_key_1_11 }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 hayabusa_face_2[FACE_SHAPE_MAX] = {
	2, 0, -1, -1, -1, -1, -1, -1, 1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 hayabusa_mouth_2[FACE_SHAPE_MAX] = {
	5, -1, 0, -1, -1, -1, -1, 2, 1, 3, 4, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 hayabusa_key_2_1[] = { 0, 1, 2 } ;
static Sint16 hayabusa_key_2_2[] = { 3, 4, 5 } ;
static Sint16 hayabusa_key_2_3[] = { 6, 7, 8 } ;
static Sint16 hayabusa_key_2_4[] = { 10 } ;
static Sint16 hayabusa_key_2_5[] = { 0, 1, 9 } ;
static Sint16 hayabusa_key_2_6[] = { 11, 12, 13 } ;
static HAND_SHAPE hayabusa_hand2_2[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, hayabusa_key_2_1 }, { 0, NULL }, { 3, hayabusa_key_2_2 },
	{ 3, hayabusa_key_2_3 }, { 0, NULL }, { 3, hayabusa_key_2_3 }, { 0, NULL },
	{ 3, hayabusa_key_2_5 }, { 3, hayabusa_key_2_5 }, { 1, hayabusa_key_2_4 }, { 0, NULL },
	{ 0, NULL }, { 3, hayabusa_key_2_6 }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 hayabusa_key_2_7[] = { 0, 1, 2 } ;
static Sint16 hayabusa_key_2_8[] = { 3, 4, 5 } ;
static Sint16 hayabusa_key_2_9[] = { 6, 7, 8 } ;
static Sint16 hayabusa_key_2_10[] = { 9 } ;
static Sint16 hayabusa_key_2_11[] = { 10, 11, 12, 0 } ;
static HAND_SHAPE hayabusa_hand_2[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, hayabusa_key_2_7 }, { 0, NULL }, { 3, hayabusa_key_2_8 },
	{ 3, hayabusa_key_2_9 }, { 0, NULL }, { 3, hayabusa_key_2_9 }, { 0, NULL },
	{ 3, hayabusa_key_2_7 }, { 3, hayabusa_key_2_7 }, { 1, hayabusa_key_2_10 }, { 0, NULL },
	{ 0, NULL }, { 3, hayabusa_key_2_11 }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 hayabusa_face_3[FACE_SHAPE_MAX] = {
	2, 0, -1, -1, -1, -1, -1, -1, 1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 hayabusa_mouth_3[FACE_SHAPE_MAX] = {
	3, -1, 1, -1, -1, -1, -1, 2, 1, 1, 0, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 hayabusa_key_3_1[] = { 0, 1, 2 } ;
static Sint16 hayabusa_key_3_2[] = { 3, 4, 5 } ;
static Sint16 hayabusa_key_3_3[] = { 6, 7, 8 } ;
static Sint16 hayabusa_key_3_4[] = { 10 } ;
static Sint16 hayabusa_key_3_5[] = { 0, 1, 9 } ;
static Sint16 hayabusa_key_3_6[] = { 11, 12, 13 } ;
static HAND_SHAPE hayabusa_hand2_3[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, hayabusa_key_3_1 }, { 0, NULL }, { 3, hayabusa_key_3_2 },
	{ 3, hayabusa_key_3_3 }, { 0, NULL }, { 3, hayabusa_key_3_3 }, { 0, NULL },
	{ 3, hayabusa_key_3_5 }, { 3, hayabusa_key_3_5 }, { 1, hayabusa_key_3_4 }, { 0, NULL },
	{ 0, NULL }, { 3, hayabusa_key_3_6 }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 hayabusa_key_3_7[] = { 0, 1, 2 } ;
static Sint16 hayabusa_key_3_8[] = { 3, 4, 5 } ;
static Sint16 hayabusa_key_3_9[] = { 6, 7, 8 } ;
static Sint16 hayabusa_key_3_10[] = { 9 } ;
static Sint16 hayabusa_key_3_11[] = { 10, 11, 12, 0 } ;
static HAND_SHAPE hayabusa_hand_3[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, hayabusa_key_3_7 }, { 0, NULL }, { 3, hayabusa_key_3_8 },
	{ 3, hayabusa_key_3_9 }, { 0, NULL }, { 3, hayabusa_key_3_9 }, { 0, NULL },
	{ 3, hayabusa_key_3_7 }, { 3, hayabusa_key_3_7 }, { 1, hayabusa_key_3_10 }, { 0, NULL },
	{ 0, NULL }, { 3, hayabusa_key_3_11 }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 *hayabusa_face_map[COSTUME_MAX] = { hayabusa_face_1, hayabusa_face_2, hayabusa_face_3, none_face, none_face, none_face } ;
static Sint16 *hayabusa_mouth_map[COSTUME_MAX] = { hayabusa_mouth_1, hayabusa_mouth_2, hayabusa_mouth_3, none_mouth, none_mouth, none_mouth } ;
static HAND_SHAPE *hayabusa_hand2_tbl[COSTUME_MAX] = { hayabusa_hand2_1, hayabusa_hand2_2, hayabusa_hand2_3, none_hand2, none_hand2, none_hand2 } ;
static HAND_SHAPE *hayabusa_hand_tbl[COSTUME_MAX] = { hayabusa_hand_1, hayabusa_hand_2, hayabusa_hand_3, none_hand, none_hand, none_hand } ;
static Sint16 hayabusa_face_num[COSTUME_MAX] = { 2, 2, 2, 0, 0, 0 } ;
static Sint16 hayabusa_mouth_num[COSTUME_MAX] = { 5, 5, 3, 0, 0, 0 } ;
static Sint16 hayabusa_hand2_num[COSTUME_MAX] = { 14, 14, 14, 0, 0, 0 } ;
static Sint16 hayabusa_hand_num[COSTUME_MAX] = { 13, 13, 13, 0, 0, 0 } ;

/* KASUMI */
static Sint16 kasumi_face_1[FACE_SHAPE_MAX] = {
	5, 0, -1, -1, -1, -1, -1, -1, 1, 2, 3, -1,
	4, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 kasumi_mouth_1[FACE_SHAPE_MAX] = {
	19, 11, 0, 6, 7, 8, 9, 10, 1, 2, -1, 3,
	4, 5, 12, 13, 14, 15, 16, 17, 18, -1, -1, -1
} ;
static Sint16 kasumi_key_1_1[] = { 0, 1, 2 } ;
static Sint16 kasumi_key_1_2[] = { 3, 4, 5 } ;
static Sint16 kasumi_key_1_3[] = { 6, 7, 8 } ;
static Sint16 kasumi_key_1_4[] = { 10 } ;
static Sint16 kasumi_key_1_5[] = { 0, 1, 9 } ;
static Sint16 kasumi_key_1_6[] = { 11, 12, 13 } ;
static HAND_SHAPE kasumi_hand2_1[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, kasumi_key_1_1 }, { 0, NULL }, { 3, kasumi_key_1_2 },
	{ 3, kasumi_key_1_3 }, { 0, NULL }, { 3, kasumi_key_1_3 }, { 0, NULL },
	{ 3, kasumi_key_1_5 }, { 3, kasumi_key_1_5 }, { 1, kasumi_key_1_4 }, { 0, NULL },
	{ 0, NULL }, { 3, kasumi_key_1_6 }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 kasumi_key_1_7[] = { 0, 1, 2 } ;
static Sint16 kasumi_key_1_8[] = { 3, 4, 5 } ;
static Sint16 kasumi_key_1_9[] = { 6, 7, 8 } ;
static Sint16 kasumi_key_1_10[] = { 9 } ;
static Sint16 kasumi_key_1_11[] = { 10, 11, 12, 0 } ;
static HAND_SHAPE kasumi_hand_1[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, kasumi_key_1_7 }, { 0, NULL }, { 3, kasumi_key_1_8 },
	{ 3, kasumi_key_1_9 }, { 0, NULL }, { 3, kasumi_key_1_9 }, { 0, NULL },
	{ 3, kasumi_key_1_7 }, { 3, kasumi_key_1_7 }, { 1, kasumi_key_1_10 }, { 0, NULL },
	{ 0, NULL }, { 3, kasumi_key_1_11 }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 kasumi_face_2[FACE_SHAPE_MAX] = {
	5, 0, -1, -1, -1, -1, -1, -1, 1, 2, 3, -1,
	4, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 kasumi_mouth_2[FACE_SHAPE_MAX] = {
	19, 11, 0, 6, 7, 8, 9, 10, 1, 2, -1, 3,
	4, 5, 12, 13, 14, 15, 16, 17, 18, -1, -1, -1
} ;
static Sint16 kasumi_key_2_1[] = { 0, 1, 2 } ;
static Sint16 kasumi_key_2_2[] = { 3, 4, 5 } ;
static Sint16 kasumi_key_2_3[] = { 6, 7, 8 } ;
static Sint16 kasumi_key_2_4[] = { 10 } ;
static Sint16 kasumi_key_2_5[] = { 0, 1, 9 } ;
static Sint16 kasumi_key_2_6[] = { 11, 12, 13 } ;
static HAND_SHAPE kasumi_hand2_2[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, kasumi_key_2_1 }, { 0, NULL }, { 3, kasumi_key_2_2 },
	{ 3, kasumi_key_2_3 }, { 0, NULL }, { 3, kasumi_key_2_3 }, { 0, NULL },
	{ 3, kasumi_key_2_5 }, { 3, kasumi_key_2_5 }, { 1, kasumi_key_2_4 }, { 0, NULL },
	{ 0, NULL }, { 3, kasumi_key_2_6 }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 kasumi_key_2_7[] = { 0, 1, 2 } ;
static Sint16 kasumi_key_2_8[] = { 3, 4, 5 } ;
static Sint16 kasumi_key_2_9[] = { 6, 7, 8 } ;
static Sint16 kasumi_key_2_10[] = { 9 } ;
static Sint16 kasumi_key_2_11[] = { 10, 11, 12, 0 } ;
static HAND_SHAPE kasumi_hand_2[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, kasumi_key_2_7 }, { 0, NULL }, { 3, kasumi_key_2_8 },
	{ 3, kasumi_key_2_9 }, { 0, NULL }, { 3, kasumi_key_2_9 }, { 0, NULL },
	{ 3, kasumi_key_2_7 }, { 3, kasumi_key_2_7 }, { 1, kasumi_key_2_10 }, { 0, NULL },
	{ 0, NULL }, { 3, kasumi_key_2_11 }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 kasumi_face_3[FACE_SHAPE_MAX] = {
	5, 0, -1, -1, -1, -1, -1, -1, 1, 2, -1, 3,
	4, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 kasumi_mouth_3[FACE_SHAPE_MAX] = {
	19, 11, 0, 6, 7, 8, 9, 10, 1, -1, 2, 3,
	4, 5, 12, 13, 14, 15, 16, 17, 18, -1, -1, -1
} ;
static Sint16 kasumi_key_3_1[] = { 0, 1, 2 } ;
static Sint16 kasumi_key_3_2[] = { 3, 4, 5 } ;
static Sint16 kasumi_key_3_3[] = { 6, 7, 8 } ;
static Sint16 kasumi_key_3_4[] = { 10 } ;
static Sint16 kasumi_key_3_5[] = { 0, 1, 9 } ;
static Sint16 kasumi_key_3_6[] = { 11, 12, 13 } ;
static HAND_SHAPE kasumi_hand2_3[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, kasumi_key_3_1 }, { 0, NULL }, { 3, kasumi_key_3_2 },
	{ 3, kasumi_key_3_3 }, { 0, NULL }, { 3, kasumi_key_3_3 }, { 0, NULL },
	{ 3, kasumi_key_3_5 }, { 3, kasumi_key_3_5 }, { 1, kasumi_key_3_4 }, { 0, NULL },
	{ 0, NULL }, { 3, kasumi_key_3_6 }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 kasumi_key_3_7[] = { 0, 1, 2 } ;
static Sint16 kasumi_key_3_8[] = { 3, 4, 5 } ;
static Sint16 kasumi_key_3_9[] = { 6, 7, 8 } ;
static Sint16 kasumi_key_3_10[] = { 9 } ;
static Sint16 kasumi_key_3_11[] = { 10, 11, 12, 0 } ;
static HAND_SHAPE kasumi_hand_3[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, kasumi_key_3_7 }, { 0, NULL }, { 3, kasumi_key_3_8 },
	{ 3, kasumi_key_3_9 }, { 0, NULL }, { 3, kasumi_key_3_9 }, { 0, NULL },
	{ 3, kasumi_key_3_7 }, { 3, kasumi_key_3_7 }, { 1, kasumi_key_3_10 }, { 0, NULL },
	{ 0, NULL }, { 3, kasumi_key_3_11 }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 kasumi_face_5[FACE_SHAPE_MAX] = {
	5, 0, -1, -1, -1, -1, -1, -1, 1, 2, 3, -1,
	4, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 kasumi_mouth_5[FACE_SHAPE_MAX] = {
	19, 11, 0, 6, 7, 8, 9, 10, 1, 2, -1, 3,
	4, 5, 12, 13, 14, 15, 16, 17, 18, -1, -1, -1
} ;
static Sint16 kasumi_key_5_1[] = { 0, 1, 2 } ;
static Sint16 kasumi_key_5_2[] = { 3, 4, 5 } ;
static Sint16 kasumi_key_5_3[] = { 6, 7, 8 } ;
static Sint16 kasumi_key_5_4[] = { 10 } ;
static Sint16 kasumi_key_5_5[] = { 0, 1, 9 } ;
static Sint16 kasumi_key_5_6[] = { 11, 12, 13 } ;
static HAND_SHAPE kasumi_hand2_5[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, kasumi_key_5_1 }, { 0, NULL }, { 3, kasumi_key_5_2 },
	{ 3, kasumi_key_5_3 }, { 0, NULL }, { 3, kasumi_key_5_3 }, { 0, NULL },
	{ 3, kasumi_key_5_5 }, { 3, kasumi_key_5_5 }, { 1, kasumi_key_5_4 }, { 0, NULL },
	{ 0, NULL }, { 3, kasumi_key_5_6 }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 kasumi_key_5_7[] = { 0, 1, 2 } ;
static Sint16 kasumi_key_5_8[] = { 3, 4, 5 } ;
static Sint16 kasumi_key_5_9[] = { 6, 7, 8 } ;
static Sint16 kasumi_key_5_10[] = { 9 } ;
static Sint16 kasumi_key_5_11[] = { 10, 11, 12, 0 } ;
static HAND_SHAPE kasumi_hand_5[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, kasumi_key_5_7 }, { 0, NULL }, { 3, kasumi_key_5_8 },
	{ 3, kasumi_key_5_9 }, { 0, NULL }, { 3, kasumi_key_5_9 }, { 0, NULL },
	{ 3, kasumi_key_5_7 }, { 3, kasumi_key_5_7 }, { 1, kasumi_key_5_10 }, { 0, NULL },
	{ 0, NULL }, { 3, kasumi_key_5_11 }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 kasumi_face_6[FACE_SHAPE_MAX] = {
	3, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 kasumi_mouth_6[FACE_SHAPE_MAX] = {
	3, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 kasumi_key_6_1[] = { 0, 1, 2 } ;
static Sint16 kasumi_key_6_2[] = { 3, 4, 5 } ;
static Sint16 kasumi_key_6_3[] = { 6, 7, 8 } ;
static Sint16 kasumi_key_6_4[] = { 9, 10, 11 } ;
static HAND_SHAPE kasumi_hand2_6[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, kasumi_key_6_1 }, { 0, NULL }, { 3, kasumi_key_6_2 },
	{ 3, kasumi_key_6_3 }, { 0, NULL }, { 3, kasumi_key_6_3 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 3, kasumi_key_6_4 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 kasumi_key_6_5[] = { 0, 1, 2 } ;
static Sint16 kasumi_key_6_6[] = { 3, 4, 5 } ;
static Sint16 kasumi_key_6_7[] = { 6, 7, 8 } ;
static Sint16 kasumi_key_6_8[] = { 9, 10, 11 } ;
static HAND_SHAPE kasumi_hand_6[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, kasumi_key_6_5 }, { 0, NULL }, { 3, kasumi_key_6_6 },
	{ 3, kasumi_key_6_7 }, { 0, NULL }, { 3, kasumi_key_6_7 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 3, kasumi_key_6_8 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 *kasumi_face_map[COSTUME_MAX] = { kasumi_face_1, kasumi_face_2, kasumi_face_3, kasumi_face_3, kasumi_face_5, kasumi_face_2 } ;
static Sint16 *kasumi_mouth_map[COSTUME_MAX] = { kasumi_mouth_1, kasumi_mouth_2, kasumi_mouth_3, kasumi_mouth_3, kasumi_mouth_5, kasumi_mouth_2 } ;
static HAND_SHAPE *kasumi_hand2_tbl[COSTUME_MAX] = { kasumi_hand2_1, kasumi_hand2_2, kasumi_hand2_3, kasumi_hand2_3, kasumi_hand2_5, kasumi_hand2_6 } ;
static HAND_SHAPE *kasumi_hand_tbl[COSTUME_MAX] = { kasumi_hand_1, kasumi_hand_2, kasumi_hand_3, kasumi_hand_3, kasumi_hand_5, kasumi_hand_6 } ;
static Sint16 kasumi_face_num[COSTUME_MAX] = { 5, 5, 5, 5, 5, 5 } ;
static Sint16 kasumi_mouth_num[COSTUME_MAX] = { 19, 19, 19, 19, 19, 19 } ;
static Sint16 kasumi_hand2_num[COSTUME_MAX] = { 14, 14, 14, 14, 14, 12 } ;
static Sint16 kasumi_hand_num[COSTUME_MAX] = { 13, 13, 13, 13, 13, 12 } ;

/* GENFU */
static Sint16 genfu_face_1[FACE_SHAPE_MAX] = {
	2, 0, -1, -1, -1, -1, -1, -1, 1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 genfu_mouth_1[FACE_SHAPE_MAX] = {
	1, -1, 0, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 genfu_key_1_1[] = { 0, 1, 2 } ;
static Sint16 genfu_key_1_2[] = { 3, 4, 5 } ;
static Sint16 genfu_key_1_3[] = { 6, 7, 8 } ;
static Sint16 genfu_key_1_4[] = { 9 } ;
static HAND_SHAPE genfu_hand2_1[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, genfu_key_1_1 }, { 0, NULL }, { 3, genfu_key_1_2 },
	{ 3, genfu_key_1_3 }, { 0, NULL }, { 3, genfu_key_1_3 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, genfu_key_1_4 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 genfu_key_1_5[] = { 0, 1, 2 } ;
static Sint16 genfu_key_1_6[] = { 3, 4, 5 } ;
static Sint16 genfu_key_1_7[] = { 6, 7, 8 } ;
static Sint16 genfu_key_1_8[] = { 9 } ;
static HAND_SHAPE genfu_hand_1[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, genfu_key_1_5 }, { 0, NULL }, { 3, genfu_key_1_6 },
	{ 3, genfu_key_1_7 }, { 0, NULL }, { 3, genfu_key_1_7 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, genfu_key_1_8 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 genfu_face_2[FACE_SHAPE_MAX] = {
	2, 0, -1, -1, -1, -1, -1, -1, 1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 genfu_mouth_2[FACE_SHAPE_MAX] = {
	1, -1, 0, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 genfu_key_2_1[] = { 0, 1, 2 } ;
static Sint16 genfu_key_2_2[] = { 3, 4, 5 } ;
static Sint16 genfu_key_2_3[] = { 6, 7, 8 } ;
static Sint16 genfu_key_2_4[] = { 9 } ;
static HAND_SHAPE genfu_hand2_2[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, genfu_key_2_1 }, { 0, NULL }, { 3, genfu_key_2_2 },
	{ 3, genfu_key_2_3 }, { 0, NULL }, { 3, genfu_key_2_3 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, genfu_key_2_4 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 genfu_key_2_5[] = { 0, 1, 2 } ;
static Sint16 genfu_key_2_6[] = { 3, 4, 5 } ;
static Sint16 genfu_key_2_7[] = { 6, 7, 8 } ;
static Sint16 genfu_key_2_8[] = { 9 } ;
static HAND_SHAPE genfu_hand_2[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, genfu_key_2_5 }, { 0, NULL }, { 3, genfu_key_2_6 },
	{ 3, genfu_key_2_7 }, { 0, NULL }, { 3, genfu_key_2_7 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, genfu_key_2_8 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 *genfu_face_map[COSTUME_MAX] = { genfu_face_1, genfu_face_2, none_face, none_face, none_face, none_face } ;
static Sint16 *genfu_mouth_map[COSTUME_MAX] = { genfu_mouth_1, genfu_mouth_2, none_mouth, none_mouth, none_mouth, none_mouth } ;
static HAND_SHAPE *genfu_hand2_tbl[COSTUME_MAX] = { genfu_hand2_1, genfu_hand2_2, none_hand2, none_hand2, none_hand2, none_hand2 } ;
static HAND_SHAPE *genfu_hand_tbl[COSTUME_MAX] = { genfu_hand_1, genfu_hand_2, none_hand, none_hand, none_hand, none_hand } ;
static Sint16 genfu_face_num[COSTUME_MAX] = { 2, 2, 0, 0, 0, 0 } ;
static Sint16 genfu_mouth_num[COSTUME_MAX] = { 1, 1, 0, 0, 0, 0 } ;
static Sint16 genfu_hand2_num[COSTUME_MAX] = { 10, 10, 0, 0, 0, 0 } ;
static Sint16 genfu_hand_num[COSTUME_MAX] = { 10, 10, 0, 0, 0, 0 } ;

/* HELENA */
static Sint16 helena_face_1[FACE_SHAPE_MAX] = {
	3, 0, -1, -1, -1, -1, -1, -1, 1, 2, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 helena_mouth_1[FACE_SHAPE_MAX] = {
	11, 6, 0, 3, 7, 5, -1, 4, 1, 2, 8, 9,
	10, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 helena_key_1_1[] = { 0, 1, 2 } ;
static Sint16 helena_key_1_2[] = { 3, 4, 5 } ;
static Sint16 helena_key_1_3[] = { 6, 7, 8 } ;
static Sint16 helena_key_1_4[] = { 9 } ;
static Sint16 helena_key_1_5[] = { 10, 11, 12, 0 } ;
static HAND_SHAPE helena_hand2_1[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, helena_key_1_1 }, { 0, NULL }, { 3, helena_key_1_2 },
	{ 3, helena_key_1_3 }, { 0, NULL }, { 3, helena_key_1_3 }, { 3, helena_key_1_5 },
	{ 0, NULL }, { 0, NULL }, { 1, helena_key_1_4 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 3, helena_key_1_1 }, { 3, helena_key_1_1 },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 helena_key_1_6[] = { 0, 1, 2 } ;
static Sint16 helena_key_1_7[] = { 3, 4, 5 } ;
static Sint16 helena_key_1_8[] = { 6, 7, 8 } ;
static Sint16 helena_key_1_9[] = { 9 } ;
static Sint16 helena_key_1_10[] = { 10, 11, 12, 0 } ;
static HAND_SHAPE helena_hand_1[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, helena_key_1_6 }, { 0, NULL }, { 3, helena_key_1_7 },
	{ 3, helena_key_1_8 }, { 0, NULL }, { 3, helena_key_1_8 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, helena_key_1_9 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 3, helena_key_1_10 },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 helena_face_2[FACE_SHAPE_MAX] = {
	3, 0, -1, -1, -1, -1, -1, -1, 1, 2, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 helena_mouth_2[FACE_SHAPE_MAX] = {
	11, 6, 0, 3, 7, 5, -1, 4, 1, 2, 8, 9,
	10, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 helena_key_2_1[] = { 0, 1, 2 } ;
static Sint16 helena_key_2_2[] = { 3, 4, 5 } ;
static Sint16 helena_key_2_3[] = { 6, 7, 8 } ;
static Sint16 helena_key_2_4[] = { 9 } ;
static Sint16 helena_key_2_5[] = { 10, 11, 12, 0 } ;
static HAND_SHAPE helena_hand2_2[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, helena_key_2_1 }, { 0, NULL }, { 3, helena_key_2_2 },
	{ 3, helena_key_2_3 }, { 0, NULL }, { 3, helena_key_2_3 }, { 3, helena_key_2_5 },
	{ 0, NULL }, { 0, NULL }, { 1, helena_key_2_4 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 3, helena_key_2_1 }, { 3, helena_key_2_1 },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 helena_key_2_6[] = { 0, 1, 2 } ;
static Sint16 helena_key_2_7[] = { 3, 4, 5 } ;
static Sint16 helena_key_2_8[] = { 6, 7, 8 } ;
static Sint16 helena_key_2_9[] = { 9 } ;
static Sint16 helena_key_2_10[] = { 10, 11, 12, 0 } ;
static HAND_SHAPE helena_hand_2[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, helena_key_2_6 }, { 0, NULL }, { 3, helena_key_2_7 },
	{ 3, helena_key_2_8 }, { 0, NULL }, { 3, helena_key_2_8 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, helena_key_2_9 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 3, helena_key_2_10 },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 helena_face_3[FACE_SHAPE_MAX] = {
	3, 0, -1, -1, -1, -1, -1, -1, 1, 2, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 helena_mouth_3[FACE_SHAPE_MAX] = {
	11, 6, 0, 3, 7, 5, -1, 4, 1, 2, 8, 9,
	10, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 helena_key_3_1[] = { 0, 1, 2 } ;
static Sint16 helena_key_3_2[] = { 3, 4, 5 } ;
static Sint16 helena_key_3_3[] = { 6, 7, 8 } ;
static Sint16 helena_key_3_4[] = { 9 } ;
static Sint16 helena_key_3_5[] = { 10, 11, 12, 0 } ;
static HAND_SHAPE helena_hand2_3[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, helena_key_3_1 }, { 0, NULL }, { 3, helena_key_3_2 },
	{ 3, helena_key_3_3 }, { 0, NULL }, { 3, helena_key_3_3 }, { 3, helena_key_3_5 },
	{ 0, NULL }, { 0, NULL }, { 1, helena_key_3_4 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 3, helena_key_3_1 }, { 3, helena_key_3_1 },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 helena_key_3_6[] = { 0, 1, 2 } ;
static Sint16 helena_key_3_7[] = { 3, 4, 5 } ;
static Sint16 helena_key_3_8[] = { 6, 7, 8 } ;
static Sint16 helena_key_3_9[] = { 9 } ;
static Sint16 helena_key_3_10[] = { 10, 11, 12, 0 } ;
static HAND_SHAPE helena_hand_3[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, helena_key_3_6 }, { 0, NULL }, { 3, helena_key_3_7 },
	{ 3, helena_key_3_8 }, { 0, NULL }, { 3, helena_key_3_8 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, helena_key_3_9 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 3, helena_key_3_10 },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 *helena_face_map[COSTUME_MAX] = { helena_face_1, helena_face_2, helena_face_3, none_face, none_face, none_face } ;
static Sint16 *helena_mouth_map[COSTUME_MAX] = { helena_mouth_1, helena_mouth_2, helena_mouth_3, none_mouth, none_mouth, none_mouth } ;
static HAND_SHAPE *helena_hand2_tbl[COSTUME_MAX] = { helena_hand2_1, helena_hand2_2, helena_hand2_3, none_hand2, none_hand2, none_hand2 } ;
static HAND_SHAPE *helena_hand_tbl[COSTUME_MAX] = { helena_hand_1, helena_hand_2, helena_hand_3, none_hand, none_hand, none_hand } ;
static Sint16 helena_face_num[COSTUME_MAX] = { 3, 3, 3, 0, 0, 0 } ;
static Sint16 helena_mouth_num[COSTUME_MAX] = { 11, 11, 11, 0, 0, 0 } ;
static Sint16 helena_hand2_num[COSTUME_MAX] = { 13, 13, 13, 0, 0, 0 } ;
static Sint16 helena_hand_num[COSTUME_MAX] = { 13, 13, 13, 0, 0, 0 } ;

/* LEON */
static Sint16 leon_face_1[FACE_SHAPE_MAX] = {
	1, 0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 leon_mouth_1[FACE_SHAPE_MAX] = {
	3, -1, 0, -1, -1, 1, -1, 2, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 leon_key_1_1[] = { 0, 1, 2 } ;
static Sint16 leon_key_1_2[] = { 3, 4, 5 } ;
static Sint16 leon_key_1_3[] = { 6, 7, 8 } ;
static Sint16 leon_key_1_4[] = { 9 } ;
static Sint16 leon_key_1_5[] = { 10, 11, 12, 0 } ;
static HAND_SHAPE leon_hand2_1[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, leon_key_1_1 }, { 0, NULL }, { 3, leon_key_1_2 },
	{ 3, leon_key_1_3 }, { 0, NULL }, { 3, leon_key_1_3 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, leon_key_1_4 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 3, leon_key_1_5 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 leon_key_1_6[] = { 0, 1, 2 } ;
static Sint16 leon_key_1_7[] = { 3, 4, 5 } ;
static Sint16 leon_key_1_8[] = { 6, 7, 8 } ;
static Sint16 leon_key_1_9[] = { 9 } ;
static Sint16 leon_key_1_10[] = { 10, 11, 12, 0 } ;
static HAND_SHAPE leon_hand_1[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, leon_key_1_6 }, { 0, NULL }, { 3, leon_key_1_7 },
	{ 3, leon_key_1_8 }, { 0, NULL }, { 3, leon_key_1_8 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, leon_key_1_9 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 3, leon_key_1_10 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 leon_face_2[FACE_SHAPE_MAX] = {
	1, 0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 leon_mouth_2[FACE_SHAPE_MAX] = {
	3, -1, 0, -1, -1, 1, -1, 2, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 leon_key_2_1[] = { 0, 1, 2 } ;
static Sint16 leon_key_2_2[] = { 3, 4, 5 } ;
static Sint16 leon_key_2_3[] = { 6, 7, 8 } ;
static Sint16 leon_key_2_4[] = { 9 } ;
static Sint16 leon_key_2_5[] = { 10, 11, 12, 0 } ;
static HAND_SHAPE leon_hand2_2[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, leon_key_2_1 }, { 0, NULL }, { 3, leon_key_2_2 },
	{ 3, leon_key_2_3 }, { 0, NULL }, { 3, leon_key_2_3 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, leon_key_2_4 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 3, leon_key_2_5 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 leon_key_2_6[] = { 0, 1, 2 } ;
static Sint16 leon_key_2_7[] = { 3, 4, 5 } ;
static Sint16 leon_key_2_8[] = { 6, 7, 8 } ;
static Sint16 leon_key_2_9[] = { 9 } ;
static Sint16 leon_key_2_10[] = { 10, 11, 12, 0 } ;
static HAND_SHAPE leon_hand_2[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, leon_key_2_6 }, { 0, NULL }, { 3, leon_key_2_7 },
	{ 3, leon_key_2_8 }, { 0, NULL }, { 3, leon_key_2_8 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, leon_key_2_9 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 3, leon_key_2_10 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 *leon_face_map[COSTUME_MAX] = { leon_face_1, leon_face_2, none_face, none_face, none_face, none_face } ;
static Sint16 *leon_mouth_map[COSTUME_MAX] = { leon_mouth_1, leon_mouth_2, none_mouth, none_mouth, none_mouth, none_mouth } ;
static HAND_SHAPE *leon_hand2_tbl[COSTUME_MAX] = { leon_hand2_1, leon_hand2_2, none_hand2, none_hand2, none_hand2, none_hand2 } ;
static HAND_SHAPE *leon_hand_tbl[COSTUME_MAX] = { leon_hand_1, leon_hand_2, none_hand, none_hand, none_hand, none_hand } ;
static Sint16 leon_face_num[COSTUME_MAX] = { 1, 1, 0, 0, 0, 0 } ;
static Sint16 leon_mouth_num[COSTUME_MAX] = { 3, 3, 0, 0, 0, 0 } ;
static Sint16 leon_hand2_num[COSTUME_MAX] = { 13, 13, 0, 0, 0, 0 } ;
static Sint16 leon_hand_num[COSTUME_MAX] = { 13, 13, 0, 0, 0, 0 } ;

/* BASS */
static Sint16 bass_face_1[FACE_SHAPE_MAX] = {
	1, 0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 bass_mouth_1[FACE_SHAPE_MAX] = {
	4, -1, 0, -1, -1, 3, -1, 2, 1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 bass_key_1_1[] = { 0, 1, 2 } ;
static Sint16 bass_key_1_2[] = { 3, 4, 5 } ;
static Sint16 bass_key_1_3[] = { 6, 7, 8 } ;
static Sint16 bass_key_1_4[] = { 9 } ;
static Sint16 bass_key_1_5[] = { 10, 11, 12 } ;
static Sint16 bass_key_1_6[] = { 13, 14, 15 } ;
static HAND_SHAPE bass_hand2_1[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, bass_key_1_1 }, { 0, NULL }, { 3, bass_key_1_2 },
	{ 3, bass_key_1_3 }, { 0, NULL }, { 3, bass_key_1_3 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, bass_key_1_4 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 3, bass_key_1_6 }, { 0, NULL },
	{ 3, bass_key_1_5 }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 bass_key_1_7[] = { 0, 1, 2 } ;
static Sint16 bass_key_1_8[] = { 3, 4, 5 } ;
static Sint16 bass_key_1_9[] = { 6, 7, 8 } ;
static Sint16 bass_key_1_10[] = { 9 } ;
static Sint16 bass_key_1_11[] = { 10, 11, 12 } ;
static Sint16 bass_key_1_12[] = { 13, 14, 15 } ;
static HAND_SHAPE bass_hand_1[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, bass_key_1_7 }, { 0, NULL }, { 3, bass_key_1_8 },
	{ 3, bass_key_1_9 }, { 0, NULL }, { 3, bass_key_1_9 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, bass_key_1_10 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 3, bass_key_1_12 }, { 0, NULL },
	{ 3, bass_key_1_11 }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 bass_face_2[FACE_SHAPE_MAX] = {
	1, 0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 bass_mouth_2[FACE_SHAPE_MAX] = {
	4, -1, 0, -1, -1, 3, -1, 2, 1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 bass_key_2_1[] = { 0, 1, 2 } ;
static Sint16 bass_key_2_2[] = { 3, 4, 5 } ;
static Sint16 bass_key_2_3[] = { 6, 7, 8 } ;
static Sint16 bass_key_2_4[] = { 9 } ;
static Sint16 bass_key_2_5[] = { 10, 11, 12 } ;
static Sint16 bass_key_2_6[] = { 13, 14, 15 } ;
static HAND_SHAPE bass_hand2_2[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, bass_key_2_1 }, { 0, NULL }, { 3, bass_key_2_2 },
	{ 3, bass_key_2_3 }, { 0, NULL }, { 3, bass_key_2_3 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, bass_key_2_4 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 3, bass_key_2_6 }, { 0, NULL },
	{ 3, bass_key_2_5 }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 bass_key_2_7[] = { 0, 1, 2 } ;
static Sint16 bass_key_2_8[] = { 3, 4, 5 } ;
static Sint16 bass_key_2_9[] = { 6, 7, 8 } ;
static Sint16 bass_key_2_10[] = { 9 } ;
static Sint16 bass_key_2_11[] = { 10, 11, 12 } ;
static Sint16 bass_key_2_12[] = { 13, 14, 15 } ;
static HAND_SHAPE bass_hand_2[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, bass_key_2_7 }, { 0, NULL }, { 3, bass_key_2_8 },
	{ 3, bass_key_2_9 }, { 0, NULL }, { 3, bass_key_2_9 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, bass_key_2_10 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 3, bass_key_2_12 }, { 0, NULL },
	{ 3, bass_key_2_11 }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 *bass_face_map[COSTUME_MAX] = { bass_face_1, bass_face_2, none_face, none_face, none_face, none_face } ;
static Sint16 *bass_mouth_map[COSTUME_MAX] = { bass_mouth_1, bass_mouth_2, none_mouth, none_mouth, none_mouth, none_mouth } ;
static HAND_SHAPE *bass_hand2_tbl[COSTUME_MAX] = { bass_hand2_1, bass_hand2_2, none_hand2, none_hand2, none_hand2, none_hand2 } ;
static HAND_SHAPE *bass_hand_tbl[COSTUME_MAX] = { bass_hand_1, bass_hand_2, none_hand, none_hand, none_hand, none_hand } ;
static Sint16 bass_face_num[COSTUME_MAX] = { 1, 1, 0, 0, 0, 0 } ;
static Sint16 bass_mouth_num[COSTUME_MAX] = { 4, 4, 0, 0, 0, 0 } ;
static Sint16 bass_hand2_num[COSTUME_MAX] = { 16, 16, 0, 0, 0, 0 } ;
static Sint16 bass_hand_num[COSTUME_MAX] = { 16, 16, 0, 0, 0, 0 } ;

/* MAM */
static Sint16 mam_face_1[FACE_SHAPE_MAX] = {
	0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 mam_mouth_1[FACE_SHAPE_MAX] = {
	0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 mam_key_1_1[] = { 0, 1, 2 } ;
static Sint16 mam_key_1_2[] = { 3, 4, 5 } ;
static Sint16 mam_key_1_3[] = { 9, 10, 11 } ;
static Sint16 mam_key_1_4[] = { 12, 13, 14 } ;
static HAND_SHAPE mam_hand2_1[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, mam_key_1_1 }, { 0, NULL }, { 3, mam_key_1_2 },
	{ 3, mam_key_1_3 }, { 0, NULL }, { 3, mam_key_1_3 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 3, mam_key_1_4 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 mam_key_1_5[] = { 0, 1, 2 } ;
static Sint16 mam_key_1_6[] = { 3, 4, 5 } ;
static Sint16 mam_key_1_7[] = { 9, 10, 11 } ;
static Sint16 mam_key_1_8[] = { 12, 13, 14 } ;
static HAND_SHAPE mam_hand_1[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, mam_key_1_5 }, { 0, NULL }, { 3, mam_key_1_6 },
	{ 3, mam_key_1_7 }, { 0, NULL }, { 3, mam_key_1_7 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 3, mam_key_1_8 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 *mam_face_map[COSTUME_MAX] = { mam_face_1, none_face, none_face, none_face, none_face, none_face } ;
static Sint16 *mam_mouth_map[COSTUME_MAX] = { mam_mouth_1, none_mouth, none_mouth, none_mouth, none_mouth, none_mouth } ;
static HAND_SHAPE *mam_hand2_tbl[COSTUME_MAX] = { mam_hand2_1, none_hand2, none_hand2, none_hand2, none_hand2, none_hand2 } ;
static HAND_SHAPE *mam_hand_tbl[COSTUME_MAX] = { mam_hand_1, none_hand, none_hand, none_hand, none_hand, none_hand } ;
static Sint16 mam_face_num[COSTUME_MAX] = { 0, 0, 0, 0, 0, 0 } ;
static Sint16 mam_mouth_num[COSTUME_MAX] = { 0, 0, 0, 0, 0, 0 } ;
static Sint16 mam_hand2_num[COSTUME_MAX] = { 15, 0, 0, 0, 0, 0 } ;
static Sint16 mam_hand_num[COSTUME_MAX] = { 15, 0, 0, 0, 0, 0 } ;

/* LEIFANG */
static Sint16 leifang_face_1[FACE_SHAPE_MAX] = {
	8, 0, -1, -1, -1, -1, -1, -1, 1, 2, 3, 4,
	5, 6, 7, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 leifang_mouth_1[FACE_SHAPE_MAX] = {
	16, 11, 0, 3, -1, 5, -1, 4, 1, 2, 6, 7,
	8, 9, 10, 12, 13, 14, 15, -1, -1, -1, -1, -1
} ;
static Sint16 leifang_key_1_1[] = { 0, 1, 2 } ;
static Sint16 leifang_key_1_2[] = { 3, 4, 5 } ;
static Sint16 leifang_key_1_3[] = { 6, 7, 8 } ;
static Sint16 leifang_key_1_4[] = { 9 } ;
static HAND_SHAPE leifang_hand2_1[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, leifang_key_1_1 }, { 0, NULL }, { 3, leifang_key_1_2 },
	{ 3, leifang_key_1_3 }, { 0, NULL }, { 3, leifang_key_1_3 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, leifang_key_1_4 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 leifang_key_1_5[] = { 0, 1, 2 } ;
static Sint16 leifang_key_1_6[] = { 3, 4, 5 } ;
static Sint16 leifang_key_1_7[] = { 6, 7, 8 } ;
static Sint16 leifang_key_1_8[] = { 9 } ;
static HAND_SHAPE leifang_hand_1[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, leifang_key_1_5 }, { 0, NULL }, { 3, leifang_key_1_6 },
	{ 3, leifang_key_1_7 }, { 0, NULL }, { 3, leifang_key_1_7 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, leifang_key_1_8 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 leifang_face_3[FACE_SHAPE_MAX] = {
	8, 0, -1, -1, -1, -1, -1, -1, 1, 2, 3, 4,
	5, 6, 7, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 leifang_mouth_3[FACE_SHAPE_MAX] = {
	16, 11, 0, 3, -1, 5, -1, 4, 1, 2, 6, 7,
	8, 9, 10, 12, 13, 14, 15, -1, -1, -1, -1, -1
} ;
static Sint16 leifang_key_3_1[] = { 0, 1, 2 } ;
static Sint16 leifang_key_3_2[] = { 3, 4, 5 } ;
static Sint16 leifang_key_3_3[] = { 6, 7, 8 } ;
static Sint16 leifang_key_3_4[] = { 9 } ;
static HAND_SHAPE leifang_hand2_3[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, leifang_key_3_1 }, { 0, NULL }, { 3, leifang_key_3_2 },
	{ 3, leifang_key_3_3 }, { 0, NULL }, { 3, leifang_key_3_3 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, leifang_key_3_4 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 leifang_key_3_5[] = { 0, 1, 2 } ;
static Sint16 leifang_key_3_6[] = { 3, 4, 5 } ;
static Sint16 leifang_key_3_7[] = { 6, 7, 8 } ;
static Sint16 leifang_key_3_8[] = { 9 } ;
static HAND_SHAPE leifang_hand_3[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, leifang_key_3_5 }, { 0, NULL }, { 3, leifang_key_3_6 },
	{ 3, leifang_key_3_7 }, { 0, NULL }, { 3, leifang_key_3_7 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, leifang_key_3_8 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 leifang_face_4[FACE_SHAPE_MAX] = {
	8, 0, -1, -1, -1, -1, -1, -1, 1, 2, 3, 4,
	5, 6, 7, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 leifang_mouth_4[FACE_SHAPE_MAX] = {
	16, 11, 0, 3, -1, 5, -1, 4, 1, 2, 6, 7,
	8, 9, 10, 12, 13, 14, 15, -1, -1, -1, -1, -1
} ;
static Sint16 leifang_key_4_1[] = { 0, 1, 2 } ;
static Sint16 leifang_key_4_2[] = { 3, 4, 5 } ;
static Sint16 leifang_key_4_3[] = { 6, 7, 8 } ;
static Sint16 leifang_key_4_4[] = { 9 } ;
static HAND_SHAPE leifang_hand2_4[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, leifang_key_4_1 }, { 0, NULL }, { 3, leifang_key_4_2 },
	{ 3, leifang_key_4_3 }, { 0, NULL }, { 3, leifang_key_4_3 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, leifang_key_4_4 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 leifang_key_4_5[] = { 0, 1, 2 } ;
static Sint16 leifang_key_4_6[] = { 3, 4, 5 } ;
static Sint16 leifang_key_4_7[] = { 6, 7, 8 } ;
static Sint16 leifang_key_4_8[] = { 9 } ;
static HAND_SHAPE leifang_hand_4[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, leifang_key_4_5 }, { 0, NULL }, { 3, leifang_key_4_6 },
	{ 3, leifang_key_4_7 }, { 0, NULL }, { 3, leifang_key_4_7 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, leifang_key_4_8 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 *leifang_face_map[COSTUME_MAX] = { leifang_face_1, leifang_face_1, leifang_face_3, leifang_face_4, none_face, none_face } ;
static Sint16 *leifang_mouth_map[COSTUME_MAX] = { leifang_mouth_1, leifang_mouth_1, leifang_mouth_3, leifang_mouth_4, none_mouth, none_mouth } ;
static HAND_SHAPE *leifang_hand2_tbl[COSTUME_MAX] = { leifang_hand2_1, leifang_hand2_1, leifang_hand2_3, leifang_hand2_4, none_hand2, none_hand2 } ;
static HAND_SHAPE *leifang_hand_tbl[COSTUME_MAX] = { leifang_hand_1, leifang_hand_1, leifang_hand_3, leifang_hand_4, none_hand, none_hand } ;
static Sint16 leifang_face_num[COSTUME_MAX] = { 8, 8, 8, 8, 0, 0 } ;
static Sint16 leifang_mouth_num[COSTUME_MAX] = { 16, 16, 16, 16, 0, 0 } ;
static Sint16 leifang_hand2_num[COSTUME_MAX] = { 10, 10, 10, 10, 0, 0 } ;
static Sint16 leifang_hand_num[COSTUME_MAX] = { 10, 10, 10, 10, 0, 0 } ;

/* AYANE */
static Sint16 ayane_face_1[FACE_SHAPE_MAX] = {
	9, 0, -1, -1, -1, -1, -1, -1, 1, 2, 3, 4,
	5, 6, 7, 8, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 ayane_mouth_1[FACE_SHAPE_MAX] = {
	15, 10, 8, 8, -1, 12, 11, 9, 1, 2, 3, 4,
	5, 6, 7, 10, 13, 14, -1, -1, -1, -1, -1, -1
} ;
static Sint16 ayane_key_1_1[] = { 0, 1, 2 } ;
static Sint16 ayane_key_1_2[] = { 3, 4, 5 } ;
static Sint16 ayane_key_1_3[] = { 6 } ;
static Sint16 ayane_key_1_4[] = { 9, 7, 8 } ;
static Sint16 ayane_key_1_5[] = { 9, 10, 11, 0 } ;
static HAND_SHAPE ayane_hand2_1[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, ayane_key_1_1 }, { 0, NULL }, { 0, NULL },
	{ 3, ayane_key_1_2 }, { 0, NULL }, { 3, ayane_key_1_2 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, ayane_key_1_3 }, { 3, ayane_key_1_5 },
	{ 0, NULL }, { 3, ayane_key_1_4 }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 ayane_key_1_6[] = { 0, 1, 2 } ;
static Sint16 ayane_key_1_7[] = { 3, 4, 5 } ;
static Sint16 ayane_key_1_8[] = { 6 } ;
static Sint16 ayane_key_1_9[] = { 9, 7, 8 } ;
static Sint16 ayane_key_1_10[] = { 9, 10, 11, 0 } ;
static HAND_SHAPE ayane_hand_1[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, ayane_key_1_6 }, { 0, NULL }, { 0, NULL },
	{ 3, ayane_key_1_7 }, { 0, NULL }, { 3, ayane_key_1_7 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, ayane_key_1_8 }, { 3, ayane_key_1_10 },
	{ 0, NULL }, { 3, ayane_key_1_9 }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 ayane_face_2[FACE_SHAPE_MAX] = {
	9, 0, -1, -1, -1, -1, -1, -1, 1, 2, 3, 4,
	5, 6, 7, 8, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 ayane_mouth_2[FACE_SHAPE_MAX] = {
	15, 10, 8, 8, -1, 12, 11, 9, 1, 2, 3, 4,
	5, 6, 7, 10, 13, 14, -1, -1, -1, -1, -1, -1
} ;
static Sint16 ayane_key_2_1[] = { 0, 1, 2 } ;
static Sint16 ayane_key_2_2[] = { 3, 4, 5 } ;
static Sint16 ayane_key_2_3[] = { 6 } ;
static Sint16 ayane_key_2_4[] = { 9, 7, 8 } ;
static Sint16 ayane_key_2_5[] = { 9, 10, 11, 0 } ;
static HAND_SHAPE ayane_hand2_2[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, ayane_key_2_1 }, { 0, NULL }, { 0, NULL },
	{ 3, ayane_key_2_2 }, { 0, NULL }, { 3, ayane_key_2_2 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, ayane_key_2_3 }, { 3, ayane_key_2_5 },
	{ 0, NULL }, { 3, ayane_key_2_4 }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 ayane_key_2_6[] = { 0, 1, 2 } ;
static Sint16 ayane_key_2_7[] = { 3, 4, 5 } ;
static Sint16 ayane_key_2_8[] = { 6 } ;
static Sint16 ayane_key_2_9[] = { 9, 7, 8 } ;
static Sint16 ayane_key_2_10[] = { 9, 10, 11, 0 } ;
static HAND_SHAPE ayane_hand_2[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, ayane_key_2_6 }, { 0, NULL }, { 0, NULL },
	{ 3, ayane_key_2_7 }, { 0, NULL }, { 3, ayane_key_2_7 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, ayane_key_2_8 }, { 3, ayane_key_2_10 },
	{ 0, NULL }, { 3, ayane_key_2_9 }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 ayane_face_3[FACE_SHAPE_MAX] = {
	9, 0, -1, -1, -1, -1, -1, -1, 1, 2, 3, 4,
	5, 6, 7, 8, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 ayane_mouth_3[FACE_SHAPE_MAX] = {
	15, 10, 8, 8, -1, 12, 11, 9, 1, 2, 3, 4,
	5, 6, 7, 10, 13, 14, -1, -1, -1, -1, -1, -1
} ;
static Sint16 ayane_key_3_1[] = { 0, 1, 2 } ;
static Sint16 ayane_key_3_2[] = { 3, 4, 5 } ;
static Sint16 ayane_key_3_3[] = { 6 } ;
static Sint16 ayane_key_3_4[] = { 9, 7, 8 } ;
static Sint16 ayane_key_3_5[] = { 9, 10, 11, 0 } ;
static HAND_SHAPE ayane_hand2_3[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, ayane_key_3_1 }, { 0, NULL }, { 0, NULL },
	{ 3, ayane_key_3_2 }, { 0, NULL }, { 3, ayane_key_3_2 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, ayane_key_3_3 }, { 3, ayane_key_3_5 },
	{ 0, NULL }, { 3, ayane_key_3_4 }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 ayane_key_3_6[] = { 0, 1, 2 } ;
static Sint16 ayane_key_3_7[] = { 3, 4, 5 } ;
static Sint16 ayane_key_3_8[] = { 6 } ;
static Sint16 ayane_key_3_9[] = { 9, 7, 8 } ;
static Sint16 ayane_key_3_10[] = { 9, 10, 11, 0 } ;
static HAND_SHAPE ayane_hand_3[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, ayane_key_3_6 }, { 0, NULL }, { 0, NULL },
	{ 3, ayane_key_3_7 }, { 0, NULL }, { 3, ayane_key_3_7 }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 1, ayane_key_3_8 }, { 3, ayane_key_3_10 },
	{ 0, NULL }, { 3, ayane_key_3_9 }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 *ayane_face_map[COSTUME_MAX] = { ayane_face_1, ayane_face_2, ayane_face_3, none_face, none_face, none_face } ;
static Sint16 *ayane_mouth_map[COSTUME_MAX] = { ayane_mouth_1, ayane_mouth_2, ayane_mouth_3, none_mouth, none_mouth, none_mouth } ;
static HAND_SHAPE *ayane_hand2_tbl[COSTUME_MAX] = { ayane_hand2_1, ayane_hand2_2, ayane_hand2_3, none_hand2, none_hand2, none_hand2 } ;
static HAND_SHAPE *ayane_hand_tbl[COSTUME_MAX] = { ayane_hand_1, ayane_hand_2, ayane_hand_3, none_hand, none_hand, none_hand } ;
static Sint16 ayane_face_num[COSTUME_MAX] = { 9, 9, 9, 0, 0, 0 } ;
static Sint16 ayane_mouth_num[COSTUME_MAX] = { 15, 15, 15, 0, 0, 0 } ;
static Sint16 ayane_hand2_num[COSTUME_MAX] = { 12, 12, 12, 0, 0, 0 } ;
static Sint16 ayane_hand_num[COSTUME_MAX] = { 12, 12, 12, 0, 0, 0 } ;

/* ROLAND */
static Sint16 roland_face_1[FACE_SHAPE_MAX] = {
	3, 0, -1, -1, -1, -1, -1, -1, 1, 2, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 roland_mouth_1[FACE_SHAPE_MAX] = {
	3, -1, 0, -1, -1, -1, -1, 2, 1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static HAND_SHAPE roland_hand2_1[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static HAND_SHAPE roland_hand_1[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }
} ;
static Sint16 *roland_face_map[COSTUME_MAX] = { roland_face_1, none_face, none_face, none_face, none_face, none_face } ;
static Sint16 *roland_mouth_map[COSTUME_MAX] = { roland_mouth_1, none_mouth, none_mouth, none_mouth, none_mouth, none_mouth } ;
static HAND_SHAPE *roland_hand2_tbl[COSTUME_MAX] = { roland_hand2_1, none_hand2, none_hand2, none_hand2, none_hand2, none_hand2 } ;
static HAND_SHAPE *roland_hand_tbl[COSTUME_MAX] = { roland_hand_1, none_hand, none_hand, none_hand, none_hand, none_hand } ;
static Sint16 roland_face_num[COSTUME_MAX] = { 3, 0, 0, 0, 0, 0 } ;
static Sint16 roland_mouth_num[COSTUME_MAX] = { 3, 0, 0, 0, 0, 0 } ;
static Sint16 roland_hand2_num[COSTUME_MAX] = { 0, 0, 0, 0, 0, 0 } ;
static Sint16 roland_hand_num[COSTUME_MAX] = { 0, 0, 0, 0, 0, 0 } ;

/* BANKOTSUBOU */
static Sint16 bankotsubou_face_1[FACE_SHAPE_MAX] = {
	2, 0, -1, -1, -1, -1, -1, -1, 1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 bankotsubou_mouth_1[FACE_SHAPE_MAX] = {
	4, 1, 0, 3, -1, 2, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
} ;
static Sint16 bankotsubou_key_1_1[] = { 0, 1, 2 } ;
static Sint16 bankotsubou_key_1_2[] = { 3, 4, 5 } ;
static Sint16 bankotsubou_key_1_3[] = { 6, 7, 8 } ;
static Sint16 bankotsubou_key_1_4[] = { 9, 10, 11 } ;
static Sint16 bankotsubou_key_1_5[] = { 12, 13, 14, 0 } ;
static HAND_SHAPE bankotsubou_hand2_1[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, bankotsubou_key_1_1 }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 3, bankotsubou_key_1_2 }, { 0, NULL }, { 0, NULL },
	{ 3, bankotsubou_key_1_3 }, { 3, bankotsubou_key_1_4 }, { 3, bankotsubou_key_1_5 }
} ;
static Sint16 bankotsubou_key_1_0[] = { 0, 1, 2 } ;		/* Tecmo's slip: not used, the first below is the other hand's */
static Sint16 bankotsubou_key_1_6[] = { 3, 4, 5 } ;
static Sint16 bankotsubou_key_1_7[] = { 6, 7, 8 } ;
static Sint16 bankotsubou_key_1_8[] = { 9, 10, 11 } ;
static Sint16 bankotsubou_key_1_9[] = { 12, 13, 14, 0 } ;
static HAND_SHAPE bankotsubou_hand_1[HAND_SHAPE_MAX] = {
	{ 0, NULL }, { 3, bankotsubou_key_1_1 }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 0, NULL }, { 0, NULL }, { 0, NULL },
	{ 0, NULL }, { 3, bankotsubou_key_1_6 }, { 0, NULL }, { 0, NULL },
	{ 3, bankotsubou_key_1_7 }, { 3, bankotsubou_key_1_8 }, { 3, bankotsubou_key_1_9 }
} ;
static Sint16 *bankotsubou_face_map[COSTUME_MAX] = { bankotsubou_face_1, none_face, none_face, none_face, none_face, none_face } ;
static Sint16 *bankotsubou_mouth_map[COSTUME_MAX] = { bankotsubou_mouth_1, none_mouth, none_mouth, none_mouth, none_mouth, none_mouth } ;
static HAND_SHAPE *bankotsubou_hand2_tbl[COSTUME_MAX] = { bankotsubou_hand2_1, none_hand2, none_hand2, none_hand2, none_hand2, none_hand2 } ;
static HAND_SHAPE *bankotsubou_hand_tbl[COSTUME_MAX] = { bankotsubou_hand_1, none_hand, none_hand, none_hand, none_hand, none_hand } ;
static Sint16 bankotsubou_face_num[COSTUME_MAX] = { 2, 0, 0, 0, 0, 0 } ;
static Sint16 bankotsubou_mouth_num[COSTUME_MAX] = { 4, 0, 0, 0, 0, 0 } ;
static Sint16 bankotsubou_hand2_num[COSTUME_MAX] = { 15, 0, 0, 0, 0, 0 } ;
static Sint16 bankotsubou_hand_num[COSTUME_MAX] = { 15, 0, 0, 0, 0, 0 } ;

/* the faces by number, in four lists: the keys of the face, and of the mouth */
static FACE_KEY face_key_0[] = {
	{ 0, 8, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face_mouth_0[] = {
	{ 0, 8, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face_set_0 = { face_key_0, face_mouth_0 } ;
static FACE_KEY face_key_1[] = {
	{ 1, 8, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face_mouth_1[] = {
	{ 2, 8, 0.4f }, { 0, 0, 0.0f }
} ;
static FACE_SET face_set_1 = { face_key_1, face_mouth_1 } ;
static FACE_KEY face_key_7[] = {
	{ 0, 6, 1.0f }, { 1, 6, 1.0f }, { 0, 6, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face_set_7 = { face_key_7, NULL } ;
static FACE_KEY face_test_key[] = {
	{ 1, 30, 1.0f }, { 8, 30, 1.0f }, { 9, 30, 1.0f }, { 10, 30, 1.0f },
	{ 11, 30, 1.0f }, { 12, 30, 1.0f }, { 13, 30, 1.0f }, { 14, 30, 1.0f },
	{ 15, 30, 1.0f }, { 16, 30, 1.0f }, { 17, 30, 1.0f }, { 18, 30, 1.0f },
	{ 19, 30, 1.0f }, { 20, 30, 1.0f }, { 21, 30, 1.0f }, { 22, 30, 1.0f },
	{ 23, 30, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face_test_mouth[] = {
	{ 2, 30, 1.0f }, { 1, 30, 1.0f }, { 3, 30, 1.0f }, { 5, 30, 1.0f },
	{ 6, 30, 1.0f }, { 4, 30, 1.0f }, { 7, 30, 1.0f }, { 0, 30, 1.0f },
	{ 8, 30, 1.0f }, { 9, 30, 1.0f }, { 10, 30, 1.0f }, { 11, 30, 1.0f },
	{ 12, 30, 1.0f }, { 13, 30, 1.0f }, { 14, 30, 1.0f }, { 15, 30, 1.0f },
	{ 16, 30, 1.0f }, { 17, 30, 1.0f }, { 18, 30, 1.0f }, { 19, 30, 1.0f },
	{ 20, 30, 1.0f }, { 21, 30, 1.0f }, { 22, 30, 1.0f }, { 23, 30, 1.0f },
	{ 0, 0, 0.0f }
} ;
static FACE_SET face_set_test = { face_test_key, face_test_mouth } ;
static FACE_SET *face_list_tbl[] = {
	&face_set_0, &face_set_1, &face_set_0, &face_set_0, &face_set_0, &face_set_0,
	&face_set_0, &face_set_7
} ;
static FACE_LIST face_list = { 8, face_list_tbl } ;
static FACE_KEY face2_mouth_0[] = {
	{ 2, 4, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face2_set_0 = { NULL, face2_mouth_0 } ;
static FACE_KEY face2_mouth_1[] = {
	{ 2, 4, 0.5f }, { 0, 0, 0.0f }
} ;
static FACE_SET face2_set_1 = { NULL, face2_mouth_1 } ;
static FACE_KEY face2_mouth_3[] = {
	{ 0, 4, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face2_set_3 = { NULL, face2_mouth_3 } ;
static FACE_KEY face2_mouth_4[] = {
	{ 2, 8, 1.0f }, { 2, 24, 1.0f }, { 0, 8, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face2_set_4 = { NULL, face2_mouth_4 } ;
static FACE_KEY face2_mouth_5[] = {
	{ 2, 8, 1.0f }, { 2, 4, 1.0f }, { 0, 8, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face2_set_5 = { NULL, face2_mouth_5 } ;
static FACE_KEY face2_mouth_6[] = {
	{ 2, 8, 1.0f }, { 2, 8, 0.4f }, { 2, 8, 1.0f }, { 2, 8, 0.4f },
	{ 0, 8, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face2_set_6 = { NULL, face2_mouth_6 } ;
static FACE_KEY face2_mouth_7[] = {
	{ 2, 4, 1.0f }, { 2, 4, 0.4f }, { 2, 4, 1.0f }, { 2, 4, 0.4f },
	{ 0, 4, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face2_set_7 = { NULL, face2_mouth_7 } ;
static FACE_KEY face2_mouth_8[] = {
	{ 2, 8, 0.4f }, { 2, 24, 0.4f }, { 0, 8, 0.4f }, { 0, 0, 0.0f }
} ;
static FACE_SET face2_set_8 = { NULL, face2_mouth_8 } ;
static FACE_KEY face2_mouth_9[] = {
	{ 2, 8, 0.4f }, { 2, 4, 0.4f }, { 0, 8, 0.4f }, { 0, 0, 0.0f }
} ;
static FACE_SET face2_set_9 = { NULL, face2_mouth_9 } ;
static FACE_SET *face_list2_tbl[] = {
	&face2_set_0, &face2_set_1, &face_set_0, &face2_set_3, &face2_set_4, &face2_set_5,
	&face2_set_6, &face2_set_7, &face2_set_8, &face2_set_9
} ;
static FACE_LIST face_list2 = { 10, face_list2_tbl } ;
static FACE_KEY face4_key_0[] = {
	{ 0, 10, 1.0f }, { 11, 40, 0.4f }, { 1, 5, 1.0f }, { 11, 5, 0.6f },
	{ 8, 80, 0.5f }, { 1, 5, 1.0f }, { 11, 5, 0.4f }, { 11, 40, 0.5f },
	{ 0, 5, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_0[] = {
	{ 3, 4, 1.0f }, { 6, 3, 0.7f }, { 0, 4, 0.7f }, { 3, 4, 0.7f },
	{ 6, 4, 0.6f }, { 3, 3, 0.6f }, { 3, 3, 0.5f }, { 3, 3, 0.6f },
	{ 0, 4, 0.4f }, { 3, 4, 0.8f }, { 0, 3, 0.5f }, { 13, 3, 0.6f },
	{ 13, 2, 0.2f }, { 3, 4, 0.6f }, { 6, 3, 0.7f }, { 0, 4, 0.7f },
	{ 3, 4, 0.7f }, { 6, 4, 0.6f }, { 3, 3, 0.6f }, { 3, 3, 0.5f },
	{ 3, 3, 0.6f }, { 0, 4, 0.4f }, { 3, 4, 0.8f }, { 0, 3, 0.5f },
	{ 13, 3, 0.6f }, { 13, 2, 0.2f }, { 3, 4, 0.6f }, { 6, 3, 0.7f },
	{ 0, 4, 0.7f }, { 3, 4, 0.7f }, { 6, 4, 0.6f }, { 3, 4, 0.6f },
	{ 3, 4, 0.5f }, { 3, 4, 0.6f }, { 0, 4, 0.4f }, { 3, 4, 0.8f },
	{ 0, 3, 0.2f }, { 13, 3, 0.6f }, { 0, 3, 1.0f }, { 7, 4, 0.5f },
	{ 0, 3, 0.8f }, { 3, 3, 0.7f }, { 5, 3, 0.4f }, { 3, 4, 0.5f },
	{ 6, 3, 0.6f }, { 0, 3, 0.9f }, { 13, 3, 0.6f }, { 0, 4, 1.0f },
	{ 7, 4, 0.5f }, { 0, 3, 0.8f }, { 3, 3, 0.6f }, { 3, 3, 0.7f },
	{ 13, 3, 0.7f }, { 12, 3, 0.6f }, { 3, 3, 0.5f }, { 0, 4, 1.0f },
	{ 7, 4, 0.5f }, { 0, 3, 0.8f }, { 3, 3, 0.6f }, { 3, 3, 0.5f },
	{ 13, 3, 0.5f }, { 12, 3, 0.4f }, { 3, 3, 0.5f }, { 0, 4, 1.0f },
	{ 7, 4, 1.0f }, { 7, 6, 0.5f }, { 0, 3, 1.0f }, { 0, 2, 1.0f },
	{ 14, 4, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_0 = { face4_key_0, face4_mouth_0 } ;
static FACE_KEY face4_key_1[] = {
	{ 1, 1, 1.0f }, { 1, 70, 1.0f }, { 8, 5, 1.0f }, { 0, 30, 1.0f },
	{ 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_1[] = {
	{ 0, 0, 0.0f }
} ;
static FACE_SET face4_set_1 = { face4_key_1, face4_mouth_1 } ;
static FACE_KEY face4_key_2[] = {
	{ 1, 1, 0.3f }, { 1, 150, 0.3f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_2[] = {
	{ 0, 0, 0.0f }
} ;
static FACE_SET face4_set_2 = { face4_key_2, face4_mouth_2 } ;
static FACE_KEY face4_key_3[] = {
	{ 8, 1, 1.0f }, { 8, 150, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_3[] = {
	{ 13, 3, 0.7f }, { 13, 1, 0.6f }, { 13, 2, 0.8f }, { 13, 2, 0.7f },
	{ 13, 4, 0.3f }, { 14, 3, 0.2f }, { 14, 1, 0.2f }, { 6, 2, 0.6f },
	{ 13, 3, 0.7f }, { 13, 3, 0.5f }, { 5, 4, 0.2f }, { 14, 4, 0.4f },
	{ 13, 3, 0.8f }, { 13, 1, 0.7f }, { 15, 3, 0.4f }, { 15, 1, 0.4f },
	{ 4, 4, 0.5f }, { 13, 3, 0.4f }, { 13, 2, 0.4f }, { 14, 3, 0.1f },
	{ 0, 12, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_3 = { face4_key_3, face4_mouth_3 } ;
static FACE_KEY face4_key_4[] = {
	{ 10, 1, 1.0f }, { 10, 64, 1.0f }, { 16, 20, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_4[] = {
	{ 10, 1, 1.0f }, { 10, 14, 1.0f }, { 10, 15, 0.3f }, { 10, 15, 1.0f },
	{ 10, 15, 0.4f }, { 10, 5, 0.5f }, { 12, 10, 1.0f }, { 12, 10, 1.0f },
	{ 0, 0, 0.0f }
} ;
static FACE_SET face4_set_4 = { face4_key_4, face4_mouth_4 } ;
static FACE_KEY face4_key_5[] = {
	{ 1, 15, 0.4f }, { 1, 155, 0.4f }, { 0, 15, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_5[] = {
	{ 0, 0, 0.0f }
} ;
static FACE_SET face4_set_5 = { face4_key_5, face4_mouth_5 } ;
static FACE_KEY face4_key_6[] = {
	{ 1, 60, 0.1f }, { 1, 30, 0.2f }, { 1, 60, 0.3f }, { 8, 10, 1.0f },
	{ 0, 20, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_6[] = {
	{ 2, 10, 0.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_6 = { face4_key_6, face4_mouth_6 } ;
static FACE_KEY face4_key_7[] = {
	{ 8, 1, 1.0f }, { 8, 190, 1.0f }, { 0, 15, 1.0f }, { 0, 35, 1.0f },
	{ 8, 1, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_7[] = {
	{ 8, 1, 1.0f }, { 8, 39, 0.6f }, { 8, 10, 1.0f }, { 8, 20, 1.0f },
	{ 8, 20, 0.6f }, { 8, 20, 1.0f }, { 8, 20, 0.6f }, { 8, 40, 0.3f },
	{ 8, 20, 1.0f }, { 8, 20, 0.8f }, { 8, 20, 0.5f }, { 8, 40, 1.0f },
	{ 8, 10, 0.4f }, { 8, 60, 0.4f }, { 8, 40, 1.0f }, { 8, 20, 0.6f },
	{ 8, 20, 0.8f }, { 8, 30, 1.0f }, { 0, 10, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_7 = { face4_key_7, face4_mouth_7 } ;
static FACE_KEY face4_key_8[] = {
	{ 1, 1, 0.4f }, { 1, 8, 0.7f }, { 1, 2, 1.0f }, { 1, 26, 1.0f },
	{ 0, 5, 0.6f }, { 1, 15, 0.8f }, { 1, 5, 0.8f }, { 0, 40, 1.0f },
	{ 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_8[] = {
	{ 0, 4, 1.0f }, { 3, 4, 1.0f }, { 5, 4, 1.0f }, { 5, 20, 0.5f },
	{ 3, 10, 0.7f }, { 7, 10, 0.6f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_8 = { face4_key_8, face4_mouth_8 } ;
static FACE_KEY face4_key_9[] = {
	{ 10, 30, 1.0f }, { 10, 20, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_9[] = {
	{ 9, 30, 1.0f }, { 9, 20, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_9 = { face4_key_9, face4_mouth_9 } ;
static FACE_KEY face4_key_10[] = {
	{ 1, 1, 0.8f }, { 11, 30, 1.0f }, { 11, 52, 1.0f }, { 1, 3, 1.0f },
	{ 11, 5, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_10[] = {
	{ 0, 1, 1.0f }, { 0, 29, 1.0f }, { 10, 20, 0.6f }, { 10, 16, 0.3f },
	{ 10, 18, 0.7f }, { 10, 6, 0.3f }, { 10, 14, 1.0f }, { 10, 6, 1.0f },
	{ 0, 0, 0.0f }
} ;
static FACE_SET face4_set_10 = { face4_key_10, face4_mouth_10 } ;
static FACE_KEY face4_key_11[] = {
	{ 1, 1, 1.0f }, { 1, 300, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_11[] = {
	{ 0, 0, 0.0f }
} ;
static FACE_SET face4_set_11 = { face4_key_11, face4_mouth_11 } ;
static FACE_KEY face4_key_12[] = {
	{ 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_12[] = {
	{ 0, 1, 0.0f }, { 0, 15, 1.0f }, { 2, 5, 1.0f }, { 2, 1, 1.0f },
	{ 0, 5, 1.0f }, { 10, 5, 1.0f }, { 10, 1, 1.0f }, { 0, 5, 1.0f },
	{ 12, 5, 1.0f }, { 12, 1, 1.0f }, { 0, 5, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_12 = { face4_key_12, face4_mouth_12 } ;
static FACE_KEY face4_key_13[] = {
	{ 8, 6, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_13[] = {
	{ 7, 3, 0.5f }, { 8, 2, 0.2f }, { 8, 1, 0.3f }, { 0, 5, 1.0f },
	{ 0, 0, 0.0f }
} ;
static FACE_SET face4_set_13 = { face4_key_13, face4_mouth_13 } ;
static FACE_KEY face4_key_14[] = {
	{ 8, 1, 0.3f }, { 8, 72, 0.8f }, { 1, 3, 1.0f }, { 8, 5, 1.0f },
	{ 8, 10, 0.4f }, { 1, 10, 0.3f }, { 1, 8, 0.7f }, { 1, 8, 1.0f },
	{ 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_14[] = {
	{ 0, 1, 0.0f }, { 0, 20, 0.0f }, { 8, 5, 0.5f }, { 0, 20, 0.0f },
	{ 8, 7, 0.5f }, { 0, 23, 0.0f }, { 8, 5, 1.0f }, { 8, 10, 1.0f },
	{ 0, 25, 0.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_14 = { face4_key_14, face4_mouth_14 } ;
static FACE_KEY face4_key_15[] = {
	{ 0, 1, 0.0f }, { 0, 65, 0.0f }, { 9, 2, 1.0f }, { 0, 8, 0.0f },
	{ 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_15[] = {
	{ 9, 0, 0.0f }, { 9, 30, 0.0f }, { 9, 8, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_15 = { face4_key_15, face4_mouth_15 } ;
static FACE_KEY face4_key_16[] = {
	{ 9, 1, 1.0f }, { 9, 30, 1.0f }, { 10, 5, 1.0f }, { 9, 10, 1.0f },
	{ 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_16[] = {
	{ 16, 2, 0.5f }, { 16, 1, 0.5f }, { 0, 4, 1.0f }, { 13, 2, 0.25f },
	{ 13, 2, 0.25f }, { 13, 3, 0.6f }, { 13, 2, 0.6f }, { 16, 2, 0.3f },
	{ 16, 1, 0.3f }, { 0, 2, 1.0f }, { 0, 1, 1.0f }, { 10, 3, 0.4f },
	{ 10, 2, 0.3f }, { 17, 4, 0.6f }, { 17, 3, 0.6f }, { 0, 20, 1.0f },
	{ 0, 0, 0.0f }
} ;
static FACE_SET face4_set_16 = { face4_key_16, face4_mouth_16 } ;
static FACE_KEY face4_key_17[] = {
	{ 8, 1, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_17[] = {
	{ 8, 10, 1.0f }, { 8, 40, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_17 = { face4_key_17, face4_mouth_17 } ;
static FACE_KEY face4_key_18[] = {
	{ 1, 10, 0.15f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_18[] = {
	{ 0, 20, 1.0f }, { 2, 2, 1.0f }, { 2, 2, 0.6f }, { 2, 2, 1.0f },
	{ 2, 2, 0.8f }, { 8, 2, 1.0f }, { 8, 10, 1.0f }, { 8, 10, 0.5f },
	{ 0, 10, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_18 = { face4_key_18, face4_mouth_18 } ;
static FACE_KEY face4_key_19[] = {
	{ 9, 1, 0.8f }, { 9, 100, 0.8f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_19[] = {
	{ 13, 4, 1.0f }, { 13, 2, 0.2f }, { 3, 4, 0.8f }, { 5, 4, 1.0f },
	{ 13, 2, 0.1f }, { 3, 2, 1.0f }, { 5, 4, 0.6f }, { 0, 6, 1.0f },
	{ 0, 1, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_19 = { face4_key_19, face4_mouth_19 } ;
static FACE_KEY face4_key_22[] = {
	{ 9, 1, 1.0f }, { 9, 100, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_22[] = {
	{ 12, 2, 1.0f }, { 12, 4, 0.9f }, { 5, 4, 1.0f }, { 11, 4, 0.7f },
	{ 11, 2, 0.5f }, { 5, 3, 1.0f }, { 12, 6, 1.0f }, { 12, 2, 0.7f },
	{ 12, 3, 0.5f }, { 0, 5, 1.0f }, { 11, 2, 0.4f }, { 11, 2, 0.4f },
	{ 4, 2, 0.8f }, { 4, 1, 0.8f }, { 6, 2, 0.7f }, { 6, 1, 0.7f },
	{ 12, 2, 0.7f }, { 12, 1, 0.6f }, { 12, 2, 0.2f }, { 11, 3, 0.6f },
	{ 11, 2, 0.5f }, { 5, 3, 0.6f }, { 4, 2, 0.3f }, { 12, 7, 0.3f },
	{ 12, 3, 0.3f }, { 12, 2, 0.6f }, { 4, 2, 0.7f }, { 6, 2, 0.2f },
	{ 6, 2, 0.5f }, { 12, 2, 0.5f }, { 3, 2, 0.4f }, { 12, 3, 0.8f },
	{ 3, 3, 1.0f }, { 4, 4, 0.2f }, { 0, 8, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_22 = { face4_key_22, face4_mouth_22 } ;
static FACE_KEY face4_key_20[] = {
	{ 1, 1, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_20[] = {
	{ 0, 0, 0.0f }
} ;
static FACE_SET face4_set_20 = { face4_key_20, face4_mouth_20 } ;
static FACE_KEY face4_key_21[] = {
	{ 1, 1, 1.0f }, { 0, 13, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_21[] = {
	{ 0, 0, 0.0f }
} ;
static FACE_SET face4_set_21 = { face4_key_21, face4_mouth_21 } ;
static FACE_KEY face4_key_23[] = {
	{ 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_23[] = {
	{ 10, 2, 0.4f }, { 10, 1, 0.4f }, { 0, 2, 0.5f }, { 10, 3, 0.3f },
	{ 5, 2, 0.5f }, { 5, 1, 0.4f }, { 2, 3, 0.6f }, { 2, 2, 0.3f },
	{ 2, 3, 0.6f }, { 2, 2, 0.6f }, { 0, 10, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_23 = { face4_key_23, face4_mouth_23 } ;
static FACE_KEY face4_key_24[] = {
	{ 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_24[] = {
	{ 2, 2, 1.0f }, { 2, 2, 0.9f }, { 2, 2, 0.7f }, { 2, 2, 0.9f },
	{ 2, 2, 0.7f }, { 2, 2, 0.7f }, { 2, 2, 0.5f }, { 2, 4, 0.8f },
	{ 11, 5, 1.0f }, { 11, 3, 0.2f }, { 14, 2, 1.0f }, { 14, 3, 0.2f },
	{ 11, 2, 0.6f }, { 0, 6, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_24 = { face4_key_24, face4_mouth_24 } ;
static FACE_KEY face4_key_25[] = {
	{ 0, 1, 1.0f }, { 0, 100, 1.0f }, { 9, 1, 0.8f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_25[] = {
	{ 0, 10, 1.0f }, { 4, 1, 1.0f }, { 4, 2, 0.8f }, { 5, 4, 0.6f },
	{ 11, 2, 0.5f }, { 11, 6, 0.6f }, { 11, 8, 0.3f }, { 11, 6, 0.3f },
	{ 3, 2, 0.7f }, { 3, 2, 0.7f }, { 3, 2, 0.9f }, { 3, 3, 1.0f },
	{ 4, 2, 1.0f }, { 4, 3, 0.2f }, { 4, 2, 1.0f }, { 4, 2, 0.8f },
	{ 5, 6, 0.8f }, { 11, 4, 0.7f }, { 11, 6, 0.6f }, { 11, 20, 0.3f },
	{ 0, 1, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_25 = { face4_key_25, face4_mouth_25 } ;
static FACE_KEY face4_key_26[] = {
	{ 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_26[] = {
	{ 2, 2, 0.8f }, { 2, 4, 1.0f }, { 2, 2, 0.1f }, { 2, 6, 0.1f },
	{ 2, 2, 0.5f }, { 2, 4, 0.5f }, { 2, 2, 1.0f }, { 2, 4, 1.0f },
	{ 0, 6, 0.8f }, { 0, 8, 0.8f }, { 2, 2, 0.4f }, { 2, 6, 0.7f },
	{ 2, 2, 0.5f }, { 2, 5, 0.2f }, { 0, 2, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_26 = { face4_key_26, face4_mouth_26 } ;
static FACE_KEY face4_key_27[] = {
	{ 9, 1, 0.8f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_27[] = {
	{ 11, 4, 0.7f }, { 11, 2, 0.2f }, { 4, 4, 0.6f }, { 11, 6, 0.4f },
	{ 11, 6, 0.2f }, { 11, 5, 0.2f }, { 5, 6, 0.6f }, { 5, 4, 0.3f },
	{ 11, 6, 0.6f }, { 11, 4, 0.2f }, { 11, 2, 0.5f }, { 17, 4, 0.5f },
	{ 17, 12, 0.2f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_27 = { face4_key_27, face4_mouth_27 } ;
static FACE_KEY face4_key_28[] = {
	{ 8, 1, 0.4f }, { 8, 70, 0.4f }, { 0, 1, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_28[] = {
	{ 5, 2, 0.9f }, { 5, 2, 0.9f }, { 4, 2, 0.8f }, { 4, 2, 0.8f },
	{ 11, 2, 0.8f }, { 11, 3, 0.8f }, { 11, 2, 0.2f }, { 11, 2, 0.8f },
	{ 11, 4, 0.6f }, { 5, 4, 0.5f }, { 5, 9, 0.5f }, { 15, 3, 0.9f },
	{ 15, 2, 0.8f }, { 6, 3, 0.6f }, { 6, 2, 0.7f }, { 12, 6, 0.8f },
	{ 12, 2, 0.6f }, { 11, 20, 0.4f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_28 = { face4_key_28, face4_mouth_28 } ;
static FACE_KEY face4_key_29[] = {
	{ 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_29[] = {
	{ 1, 1, 1.0f }, { 5, 2, 0.6f }, { 0, 2, 0.8f }, { 3, 3, 0.4f },
	{ 5, 2, 0.5f }, { 8, 2, 0.6f }, { 8, 2, 0.2f }, { 8, 2, 0.4f },
	{ 7, 3, 0.7f }, { 2, 2, 0.4f }, { 5, 4, 0.6f }, { 3, 2, 0.6f },
	{ 3, 1, 0.6f }, { 0, 2, 1.0f }, { 3, 3, 0.7f }, { 3, 3, 0.7f },
	{ 0, 10, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_29 = { face4_key_29, face4_mouth_29 } ;
static FACE_KEY face4_key_30[] = {
	{ 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_30[] = {
	{ 7, 2, 1.0f }, { 7, 1, 0.8f }, { 0, 2, 0.8f }, { 2, 2, 0.8f },
	{ 2, 1, 0.8f }, { 10, 2, 0.6f }, { 10, 4, 0.6f }, { 0, 20, 0.8f },
	{ 0, 2, 0.8f }, { 13, 2, 0.6f }, { 13, 2, 0.5f }, { 5, 3, 0.4f },
	{ 7, 3, 1.0f }, { 5, 2, 0.4f }, { 5, 2, 0.4f }, { 10, 2, 0.5f },
	{ 5, 2, 0.6f }, { 7, 3, 0.3f }, { 0, 12, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_30 = { face4_key_30, face4_mouth_30 } ;
static FACE_KEY face4_key_31[] = {
	{ 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_31[] = {
	{ 5, 2, 0.6f }, { 5, 2, 0.4f }, { 7, 2, 0.5f }, { 7, 1, 0.4f },
	{ 5, 2, 0.5f }, { 5, 1, 0.4f }, { 7, 2, 1.0f }, { 7, 1, 0.9f },
	{ 0, 2, 0.8f }, { 0, 1, 1.0f }, { 10, 2, 0.7f }, { 11, 2, 0.5f },
	{ 12, 2, 0.45f }, { 10, 2, 0.2f }, { 10, 3, 0.6f }, { 7, 3, 0.5f },
	{ 10, 2, 0.4f }, { 3, 2, 0.6f }, { 13, 4, 0.5f }, { 0, 16, 1.0f },
	{ 0, 0, 0.0f }
} ;
static FACE_SET face4_set_31 = { face4_key_31, face4_mouth_31 } ;
static FACE_KEY face4_key_32[] = {
	{ 0, 1, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_32[] = {
	{ 11, 3, 0.5f }, { 0, 3, 0.8f }, { 11, 2, 0.3f }, { 11, 2, 0.3f },
	{ 11, 3, 0.3f }, { 5, 4, 0.2f }, { 4, 2, 0.5f }, { 11, 2, 0.5f },
	{ 11, 2, 0.5f }, { 4, 2, 0.5f }, { 5, 2, 0.2f }, { 4, 2, 0.5f },
	{ 10, 2, 0.2f }, { 10, 1, 0.2f }, { 11, 3, 0.2f }, { 11, 2, 0.15f },
	{ 11, 1, 0.15f }, { 4, 3, 0.7f }, { 4, 1, 0.7f }, { 0, 20, 1.0f },
	{ 0, 8, 1.0f }, { 5, 3, 0.4f }, { 7, 3, 0.2f }, { 8, 2, 1.0f },
	{ 8, 1, 0.8f }, { 7, 2, 0.6f }, { 7, 4, 0.5f }, { 0, 20, 1.0f },
	{ 0, 0, 0.0f }
} ;
static FACE_SET face4_set_32 = { face4_key_32, face4_mouth_32 } ;
static FACE_KEY face4_key_33[] = {
	{ 0, 1, 1.0f }, { 0, 40, 1.0f }, { 0, 14, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_33[] = {
	{ 2, 4, 0.3f }, { 2, 2, 0.3f }, { 2, 3, 0.2f }, { 2, 4, 0.2f },
	{ 2, 4, 0.22f }, { 2, 2, 0.1f }, { 2, 2, 0.1f }, { 2, 2, 0.25f },
	{ 2, 1, 0.25f }, { 8, 2, 0.2f }, { 8, 1, 0.2f }, { 2, 3, 0.1f },
	{ 2, 5, 0.1f }, { 0, 10, 1.0f }, { 0, 4, 1.0f }, { 7, 3, 0.6f },
	{ 7, 2, 0.1f }, { 2, 2, 0.5f }, { 2, 2, 0.3f }, { 2, 3, 0.5f },
	{ 2, 4, 0.3f }, { 2, 2, 0.4f }, { 8, 3, 0.3f }, { 8, 3, 0.3f },
	{ 2, 2, 0.15f }, { 0, 8, 1.0f }, { 0, 32, 1.0f }, { 10, 2, 0.2f },
	{ 2, 2, 0.3f }, { 2, 2, 0.3f }, { 7, 2, 0.1f }, { 7, 3, 0.3f },
	{ 2, 3, 0.3f }, { 2, 3, 0.2f }, { 2, 3, 0.3f }, { 10, 2, 0.2f },
	{ 2, 3, 0.4f }, { 2, 4, 0.1f }, { 0, 10, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_33 = { face4_key_33, face4_mouth_33 } ;
static FACE_KEY face4_key_34[] = {
	{ 0, 1, 1.0f }, { 0, 64, 1.0f }, { 1, 18, 0.15f }, { 1, 12, 0.15f },
	{ 0, 16, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_34[] = {
	{ 9, 3, 0.6f }, { 9, 3, 0.4f }, { 9, 6, 0.2f }, { 9, 5, 0.6f },
	{ 9, 8, 0.5f }, { 9, 3, 0.2f }, { 9, 3, 0.1f }, { 9, 2, 0.4f },
	{ 9, 4, 0.3f }, { 9, 3, 0.1f }, { 9, 5, 0.3f }, { 9, 5, 0.1f },
	{ 0, 10, 1.0f }, { 0, 29, 1.0f }, { 2, 3, 0.5f }, { 2, 5, 0.5f },
	{ 2, 3, 0.4f }, { 2, 2, 0.4f }, { 8, 4, 0.4f }, { 8, 3, 0.3f },
	{ 1, 3, 0.9f }, { 2, 3, 0.1f }, { 7, 4, 0.6f }, { 2, 5, 0.5f },
	{ 0, 10, 1.0f }, { 0, 5, 1.0f }, { 2, 6, 0.6f }, { 2, 4, 0.2f },
	{ 2, 4, 0.6f }, { 2, 8, 0.4f }, { 2, 3, 0.1f }, { 7, 2, 0.7f },
	{ 7, 3, 0.5f }, { 7, 5, 0.4f }, { 7, 4, 0.6f }, { 2, 5, 0.3f },
	{ 8, 2, 0.5f }, { 8, 2, 0.5f }, { 0, 20, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_34 = { face4_key_34, face4_mouth_34 } ;
static FACE_KEY face4_key_35[] = {
	{ 1, 1, 1.0f }, { 1, 100, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_35[] = {
	{ 0, 1, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_35 = { face4_key_35, face4_mouth_35 } ;
static FACE_KEY face4_key_36[] = {
	{ 9, 1, 1.0f }, { 9, 100, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_36[] = {
	{ 5, 5, 0.8f }, { 3, 3, 0.8f }, { 3, 2, 1.0f }, { 3, 10, 0.2f },
	{ 4, 15, 0.4f }, { 4, 15, 0.1f }, { 11, 4, 0.6f }, { 11, 2, 0.2f },
	{ 3, 4, 0.6f }, { 5, 6, 0.6f }, { 5, 2, 0.5f }, { 4, 10, 0.4f },
	{ 4, 30, 0.2f }, { 11, 4, 0.7f }, { 11, 2, 0.3f }, { 3, 4, 0.8f },
	{ 5, 6, 0.6f }, { 5, 4, 0.5f }, { 4, 14, 0.4f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_36 = { face4_key_36, face4_mouth_36 } ;
static FACE_KEY face4_key_37[] = {
	{ 0, 1, 1.0f }, { 0, 43, 1.0f }, { 1, 3, 1.0f }, { 1, 6, 1.0f },
	{ 0, 4, 0.6f }, { 1, 2, 1.0f }, { 0, 6, 0.3f }, { 0, 100, 0.5f },
	{ 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_37[] = {
	{ 5, 3, 0.4f }, { 0, 2, 1.0f }, { 11, 3, 0.4f }, { 10, 3, 0.3f },
	{ 11, 2, 0.2f }, { 0, 20, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_37 = { face4_key_37, face4_mouth_37 } ;
static FACE_KEY face4_key_38[] = {
	{ 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_38[] = {
	{ 2, 2, 1.0f }, { 2, 3, 1.0f }, { 2, 5, 0.3f }, { 2, 2, 1.0f },
	{ 2, 3, 1.0f }, { 2, 3, 0.2f }, { 2, 7, 0.7f }, { 2, 6, 0.3f },
	{ 2, 4, 0.1f }, { 0, 5, 1.0f }, { 0, 5, 1.0f }, { 2, 3, 1.0f },
	{ 2, 3, 0.5f }, { 2, 2, 0.1f }, { 2, 4, 0.3f }, { 2, 4, 0.6f },
	{ 2, 2, 0.1f }, { 2, 5, 0.6f }, { 2, 2, 0.8f }, { 2, 2, 1.0f },
	{ 2, 2, 0.1f }, { 2, 3, 0.6f }, { 2, 2, 0.2f }, { 2, 6, 0.6f },
	{ 0, 10, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_38 = { face4_key_38, face4_mouth_38 } ;
static FACE_KEY face4_key_39[] = {
	{ 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_39[] = {
	{ 2, 6, 0.8f }, { 2, 4, 0.2f }, { 2, 8, 0.7f }, { 2, 4, 0.2f },
	{ 2, 6, 0.5f }, { 2, 8, 1.0f }, { 2, 4, 0.5f }, { 2, 6, 1.0f },
	{ 2, 4, 0.2f }, { 2, 4, 0.4f }, { 2, 2, 1.0f }, { 2, 8, 0.8f },
	{ 2, 6, 0.3f }, { 2, 4, 1.0f }, { 2, 6, 0.5f }, { 2, 6, 1.0f },
	{ 2, 4, 0.1f }, { 2, 6, 1.0f }, { 2, 10, 0.8f }, { 2, 4, 0.5f },
	{ 2, 4, 0.2f }, { 2, 4, 0.4f }, { 2, 6, 0.9f }, { 2, 16, 0.5f },
	{ 0, 10, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_39 = { face4_key_39, face4_mouth_39 } ;
static FACE_KEY face4_key_40[] = {
	{ 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_40[] = {
	{ 2, 4, 1.0f }, { 2, 4, 0.1f }, { 2, 4, 1.0f }, { 2, 5, 0.5f },
	{ 2, 3, 1.0f }, { 2, 3, 0.7f }, { 0, 10, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_40 = { face4_key_40, face4_mouth_40 } ;
static FACE_KEY face4_key_41[] = {
	{ 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_41[] = {
	{ 2, 2, 1.0f }, { 2, 6, 0.5f }, { 0, 10, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_41 = { face4_key_41, face4_mouth_41 } ;
static FACE_KEY face4_key_42[] = {
	{ 8, 1, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_42[] = {
	{ 2, 3, 0.6f }, { 8, 5, 0.6f }, { 8, 5, 0.6f }, { 2, 3, 0.3f },
	{ 8, 4, 1.0f }, { 8, 10, 1.0f }, { 8, 100, 0.2f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_42 = { face4_key_42, face4_mouth_42 } ;
static FACE_KEY face4_key_43[] = {
	{ 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_43[] = {
	{ 10, 4, 0.8f }, { 10, 6, 0.5f }, { 10, 4, 1.0f }, { 10, 20, 0.6f },
	{ 0, 30, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_43 = { face4_key_43, face4_mouth_43 } ;
static FACE_KEY face4_key_44[] = {
	{ 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_44[] = {
	{ 2, 4, 0.4f }, { 2, 6, 0.3f }, { 8, 6, 1.0f }, { 8, 14, 0.8f },
	{ 0, 30, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_44 = { face4_key_44, face4_mouth_44 } ;
static FACE_KEY face4_key_45[] = {
	{ 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_45[] = {
	{ 8, 1, 1.0f }, { 8, 200, 0.5f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_45 = { face4_key_45, face4_mouth_45 } ;
static FACE_KEY face4_key_46[] = {
	{ 0, 1, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_46[] = {
	{ 7, 1, 0.8f }, { 7, 9, 0.8f }, { 11, 20, 0.5f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_46 = { face4_key_46, face4_mouth_46 } ;
static FACE_KEY face4_key_47[] = {
	{ 0, 1, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_47[] = {
	{ 16, 2, 1.0f }, { 16, 1, 1.0f }, { 16, 2, 0.6f }, { 16, 2, 0.9f },
	{ 16, 2, 0.7f }, { 16, 3, 0.8f }, { 7, 3, 0.4f }, { 12, 4, 0.4f },
	{ 3, 3, 0.7f }, { 5, 3, 0.3f }, { 12, 2, 0.6f }, { 12, 2, 0.6f },
	{ 0, 10, 1.0f }, { 0, 10, 1.0f }, { 5, 2, 0.3f }, { 7, 1, 0.2f },
	{ 5, 2, 0.3f }, { 7, 1, 0.3f }, { 7, 2, 0.6f }, { 7, 1, 0.6f },
	{ 10, 2, 0.8f }, { 0, 2, 0.8f }, { 10, 2, 0.6f }, { 10, 2, 0.6f },
	{ 5, 2, 0.4f }, { 5, 2, 0.3f }, { 0, 16, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_47 = { face4_key_47, face4_mouth_47 } ;
static FACE_KEY face4_key_48[] = {
	{ 0, 1, 1.0f }, { 0, 49, 1.0f }, { 1, 5, 1.0f }, { 12, 15, 0.1f },
	{ 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_48[] = {
	{ 0, 1, 1.0f }, { 0, 59, 1.0f }, { 9, 2, 0.4f }, { 9, 2, 0.3f },
	{ 10, 2, 0.6f }, { 10, 3, 0.6f }, { 5, 3, 0.7f }, { 0, 4, 1.0f },
	{ 3, 3, 0.8f }, { 3, 2, 0.8f }, { 0, 24, 0.8f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_48 = { face4_key_48, face4_mouth_48 } ;
static FACE_KEY face4_key_49[] = {
	{ 0, 1, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_49[] = {
	{ 3, 1, 1.0f }, { 3, 10, 1.0f }, { 3, 20, 0.1f }, { 5, 1, 1.0f },
	{ 5, 10, 1.0f }, { 5, 20, 0.1f }, { 7, 1, 1.0f }, { 7, 10, 1.0f },
	{ 7, 20, 0.1f }, { 2, 1, 1.0f }, { 2, 10, 1.0f }, { 2, 20, 0.1f },
	{ 0, 0, 0.0f }
} ;
static FACE_SET face4_set_49 = { face4_key_49, face4_mouth_49 } ;
static FACE_KEY face4_key_50[] = {
	{ 0, 1, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_50[] = {
	{ 10, 5, 0.7f }, { 8, 5, 0.4f }, { 10, 4, 0.5f }, { 10, 6, 0.3f },
	{ 2, 3, 0.8f }, { 2, 1, 0.6f }, { 2, 2, 0.4f }, { 0, 2, 0.8f },
	{ 2, 2, 0.7f }, { 2, 2, 0.4f }, { 7, 4, 0.5f }, { 7, 4, 0.3f },
	{ 0, 12, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_50 = { face4_key_50, face4_mouth_50 } ;
static FACE_KEY face4_key_51[] = {
	{ 0, 1, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_51[] = {
	{ 2, 7, 0.6f }, { 2, 8, 0.3f }, { 2, 7, 0.5f }, { 2, 8, 0.3f },
	{ 3, 4, 0.8f }, { 3, 6, 0.6f }, { 2, 4, 0.5f }, { 2, 6, 0.4f },
	{ 2, 4, 0.6f }, { 2, 6, 0.4f }, { 2, 4, 0.6f }, { 2, 6, 0.4f },
	{ 0, 16, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_51 = { face4_key_51, face4_mouth_51 } ;
static FACE_KEY face4_key_52[] = {
	{ 0, 1, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_52[] = {
	{ 2, 3, 0.4f }, { 2, 2, 0.5f }, { 0, 10, 1.0f }, { 0, 35, 1.0f },
	{ 8, 4, 0.6f }, { 8, 2, 0.6f }, { 2, 4, 0.4f }, { 2, 4, 0.4f },
	{ 8, 4, 0.6f }, { 8, 4, 0.6f }, { 0, 4, 1.0f }, { 0, 2, 1.0f },
	{ 2, 4, 0.3f }, { 2, 2, 0.3f }, { 0, 4, 1.0f }, { 0, 2, 1.0f },
	{ 2, 4, 0.5f }, { 2, 16, 0.4f }, { 0, 20, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_52 = { face4_key_52, face4_mouth_52 } ;
static FACE_KEY face4_key_53[] = {
	{ 0, 1, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_53[] = {
	{ 15, 1, 1.0f }, { 11, 2, 0.6f }, { 11, 2, 0.4f }, { 11, 3, 0.7f },
	{ 11, 2, 0.4f }, { 11, 5, 0.6f }, { 7, 5, 0.3f }, { 0, 8, 1.0f },
	{ 0, 6, 1.0f }, { 15, 1, 1.0f }, { 5, 5, 0.5f }, { 7, 4, 0.8f },
	{ 0, 20, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_53 = { face4_key_53, face4_mouth_53 } ;
static FACE_KEY face4_key_54[] = {
	{ 8, 61, 0.3f }, { 8, 1, 0.3f }, { 8, 72, 0.3f }, { 1, 3, 1.0f },
	{ 8, 5, 1.0f }, { 8, 10, 0.4f }, { 1, 10, 0.3f }, { 1, 8, 0.7f },
	{ 1, 8, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_54[] = {
	{ 0, 1, 1.0f }, { 0, 99, 1.0f }, { 2, 4, 0.8f }, { 2, 6, 1.0f },
	{ 8, 4, 1.0f }, { 8, 2, 1.0f }, { 2, 4, 0.4f }, { 2, 2, 0.4f },
	{ 2, 5, 0.3f }, { 8, 6, 0.8f }, { 2, 4, 0.6f }, { 2, 2, 0.6f },
	{ 2, 4, 0.2f }, { 7, 2, 0.2f }, { 7, 2, 0.4f }, { 7, 1, 0.4f },
	{ 7, 2, 0.2f }, { 7, 2, 0.2f }, { 7, 3, 0.4f }, { 7, 8, 0.3f },
	{ 0, 20, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_54 = { face4_key_54, face4_mouth_54 } ;
static FACE_KEY face4_key_55[] = {
	{ 0, 1, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_55[] = {
	{ 0, 1, 1.0f }, { 0, 58, 1.0f }, { 11, 2, 0.5f }, { 3, 3, 0.5f },
	{ 3, 2, 0.5f }, { 3, 2, 0.2f }, { 3, 2, 0.5f }, { 5, 3, 0.5f },
	{ 6, 2, 0.6f }, { 6, 2, 0.4f }, { 6, 2, 1.0f }, { 7, 2, 0.6f },
	{ 2, 2, 0.3f }, { 2, 1, 0.3f }, { 7, 3, 0.6f }, { 5, 2, 0.4f },
	{ 5, 1, 0.4f }, { 0, 3, 0.8f }, { 11, 3, 0.5f }, { 11, 1, 0.5f },
	{ 10, 3, 0.2f }, { 2, 4, 0.6f }, { 0, 20, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_55 = { face4_key_55, face4_mouth_55 } ;
static FACE_KEY face4_key_56[] = {
	{ 9, 1, 0.4f }, { 9, 36, 0.8f }, { 9, 300, 0.8f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_56[] = {
	{ 9, 1, 0.5f }, { 9, 10, 0.9f }, { 9, 300, 0.9f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_56 = { face4_key_56, face4_mouth_56 } ;
static FACE_KEY face4_key_57[] = {
	{ 0, 1, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_57[] = {
	{ 6, 3, 0.7f }, { 6, 2, 0.7f }, { 7, 2, 0.9f }, { 7, 2, 0.8f },
	{ 3, 3, 0.4f }, { 3, 2, 0.2f }, { 14, 3, 0.6f }, { 14, 2, 0.6f },
	{ 13, 2, 0.4f }, { 13, 6, 0.4f }, { 0, 15, 1.0f }, { 0, 8, 1.0f },
	{ 6, 2, 0.8f }, { 7, 2, 0.6f }, { 0, 2, 0.5f }, { 3, 2, 0.75f },
	{ 3, 2, 0.75f }, { 13, 2, 0.4f }, { 13, 2, 0.3f }, { 6, 3, 0.7f },
	{ 6, 3, 0.6f }, { 3, 3, 0.7f }, { 0, 4, 0.8f }, { 13, 3, 0.4f },
	{ 13, 2, 0.4f }, { 0, 16, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_57 = { face4_key_57, face4_mouth_57 } ;
static FACE_KEY face4_key_58[] = {
	{ 0, 1, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_58[] = {
	{ 3, 3, 0.8f }, { 3, 2, 0.4f }, { 3, 3, 0.6f }, { 3, 2, 0.5f },
	{ 3, 2, 0.6f }, { 3, 2, 0.2f }, { 4, 3, 0.5f }, { 10, 5, 0.4f },
	{ 0, 16, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_58 = { face4_key_58, face4_mouth_58 } ;
static FACE_KEY face4_key_59[] = {
	{ 0, 1, 1.0f }, { 0, 39, 1.0f }, { 8, 20, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_59[] = {
	{ 2, 4, 1.0f }, { 2, 4, 1.0f }, { 2, 10, 0.2f }, { 13, 4, 0.4f },
	{ 13, 2, 0.2f }, { 13, 4, 0.5f }, { 8, 20, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_59 = { face4_key_59, face4_mouth_59 } ;
static FACE_KEY face4_key_60[] = {
	{ 0, 1, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_60[] = {
	{ 7, 2, 0.5f }, { 7, 2, 0.4f }, { 3, 2, 0.8f }, { 3, 3, 0.8f },
	{ 8, 2, 0.3f }, { 8, 3, 0.3f }, { 3, 2, 0.8f }, { 3, 2, 0.8f },
	{ 0, 20, 0.8f }, { 7, 3, 0.5f }, { 7, 2, 0.5f }, { 3, 2, 0.6f },
	{ 3, 2, 0.6f }, { 3, 3, 0.7f }, { 0, 3, 0.5f }, { 3, 2, 0.8f },
	{ 0, 2, 1.0f }, { 3, 3, 0.7f }, { 3, 1, 0.7f }, { 7, 4, 0.4f },
	{ 7, 2, 0.4f }, { 0, 16, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_60 = { face4_key_60, face4_mouth_60 } ;
static FACE_KEY face4_key_61[] = {
	{ 0, 1, 1.0f }, { 0, 64, 1.0f }, { 1, 4, 1.0f }, { 10, 6, 0.1f },
	{ 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_61[] = {
	{ 0, 19, 1.0f }, { 3, 5, 0.4f }, { 6, 4, 0.8f }, { 3, 5, 1.0f },
	{ 3, 5, 0.4f }, { 3, 6, 0.3f }, { 0, 10, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_61 = { face4_key_61, face4_mouth_61 } ;
static FACE_KEY face4_key_62[] = {
	{ 10, 10, 0.1f }, { 11, 50, 0.3f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_62[] = {
	{ 14, 3, 0.5f }, { 7, 2, 0.4f }, { 14, 2, 0.5f }, { 5, 3, 0.8f },
	{ 5, 2, 0.6f }, { 7, 3, 0.4f }, { 7, 3, 0.3f }, { 14, 2, 0.4f },
	{ 0, 25, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_62 = { face4_key_62, face4_mouth_62 } ;
static FACE_KEY face4_key_63[] = {
	{ 12, 6, 0.4f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_63[] = {
	{ 5, 3, 0.8f }, { 5, 3, 0.5f }, { 3, 4, 1.0f }, { 0, 2, 0.7f },
	{ 14, 3, 0.4f }, { 7, 3, 0.3f }, { 7, 2, 0.3f }, { 7, 3, 0.8f },
	{ 7, 3, 0.7f }, { 14, 3, 0.3f }, { 14, 2, 0.2f }, { 0, 4, 0.7f },
	{ 6, 3, 1.0f }, { 6, 2, 0.8f }, { 0, 20, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_63 = { face4_key_63, face4_mouth_63 } ;
static FACE_KEY face4_key_64[] = {
	{ 8, 6, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_64[] = {
	{ 7, 4, 0.1f }, { 0, 11, 1.0f }, { 7, 3, 0.2f }, { 7, 1, 0.2f },
	{ 0, 2, 1.0f }, { 2, 2, 0.3f }, { 2, 3, 0.17f }, { 2, 1, 0.1f },
	{ 2, 3, 0.3f }, { 2, 2, 0.3f }, { 0, 40, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_64 = { face4_key_64, face4_mouth_64 } ;
static FACE_KEY face4_key_65[] = {
	{ 8, 30, 0.5f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_65[] = {
	{ 6, 30, 0.8f }, { 6, 45, 0.4f }, { 7, 3, 0.4f }, { 5, 3, 0.5f },
	{ 14, 3, 0.4f }, { 14, 1, 0.4f }, { 3, 2, 0.8f }, { 3, 2, 0.7f },
	{ 3, 2, 0.5f }, { 3, 2, 0.5f }, { 3, 2, 0.3f }, { 3, 2, 0.2f },
	{ 14, 4, 0.3f }, { 0, 2, 1.0f }, { 3, 3, 0.4f }, { 11, 4, 0.5f },
	{ 11, 12, 0.35f }, { 0, 20, 0.8f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_65 = { face4_key_65, face4_mouth_65 } ;
static FACE_KEY face4_key_66[] = {
	{ 0, 1, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_66[] = {
	{ 10, 3, 0.3f }, { 0, 4, 1.0f }, { 2, 2, 0.2f }, { 10, 4, 0.3f },
	{ 7, 3, 0.3f }, { 7, 4, 0.2f }, { 2, 4, 0.3f }, { 0, 10, 1.0f },
	{ 0, 15, 1.0f }, { 2, 4, 0.2f }, { 7, 4, 0.2f }, { 0, 2, 0.8f },
	{ 2, 2, 0.2f }, { 2, 1, 0.2f }, { 0, 14, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_66 = { face4_key_66, face4_mouth_66 } ;
static FACE_KEY face4_key_67[] = {
	{ 0, 1, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_67[] = {
	{ 5, 12, 0.8f }, { 8, 3, 1.0f }, { 8, 20, 1.0f }, { 5, 10, 0.5f },
	{ 0, 10, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_67 = { face4_key_67, face4_mouth_67 } ;
static FACE_KEY face4_key_68[] = {
	{ 0, 1, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_68[] = {
	{ 7, 2, 0.3f }, { 7, 2, 0.3f }, { 12, 3, 0.4f }, { 12, 1, 0.4f },
	{ 3, 4, 0.4f }, { 10, 4, 0.2f }, { 0, 3, 0.8f }, { 3, 3, 0.4f },
	{ 0, 20, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_68 = { face4_key_68, face4_mouth_68 } ;
static FACE_KEY face4_key_69[] = {
	{ 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_69[] = {
	{ 9, 2, 0.2f }, { 9, 2, 0.2f }, { 9, 3, 0.4f }, { 9, 2, 0.4f },
	{ 7, 3, 0.2f }, { 9, 3, 0.3f }, { 9, 1, 0.3f }, { 10, 3, 0.2f },
	{ 10, 3, 0.1f }, { 8, 3, 0.2f }, { 8, 3, 0.2f }, { 9, 3, 0.4f },
	{ 0, 16, 1.0f }, { 0, 22, 1.0f }, { 9, 4, 0.4f }, { 9, 1, 0.4f },
	{ 9, 4, 0.6f }, { 10, 3, 0.4f }, { 9, 4, 0.5f }, { 0, 3, 1.0f },
	{ 7, 3, 0.4f }, { 7, 4, 0.7f }, { 7, 4, 0.4f }, { 0, 15, 1.0f },
	{ 0, 0, 0.0f }
} ;
static FACE_SET face4_set_69 = { face4_key_69, face4_mouth_69 } ;
static FACE_KEY face4_key_70[] = {
	{ 0, 1, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_70[] = {
	{ 2, 5, 0.2f }, { 0, 5, 0.35f }, { 7, 4, 0.16f }, { 2, 6, 0.2f },
	{ 0, 4, 0.65f }, { 7, 4, 0.17f }, { 5, 6, 0.14f }, { 2, 5, 0.23f },
	{ 0, 12, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_70 = { face4_key_70, face4_mouth_70 } ;
static FACE_KEY face4_key_71[] = {
	{ 1, 4, 1.0f }, { 8, 6, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_71[] = {
	{ 0, 1, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_71 = { face4_key_71, face4_mouth_71 } ;
static FACE_KEY face4_key_72[] = {
	{ 0, 1, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_72[] = {
	{ 2, 3, 0.1f }, { 2, 3, 0.1f }, { 5, 3, 0.3f }, { 5, 3, 0.2f },
	{ 2, 4, 0.3f }, { 2, 2, 0.3f }, { 5, 2, 0.4f }, { 5, 3, 0.3f },
	{ 2, 3, 0.2f }, { 2, 3, 0.2f }, { 2, 4, 0.2f }, { 2, 2, 0.2f },
	{ 0, 10, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_72 = { face4_key_72, face4_mouth_72 } ;
static FACE_KEY face4_key_73[] = {
	{ 0, 1, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_73[] = {
	{ 3, 3, 0.4f }, { 3, 2, 0.4f }, { 0, 5, 0.8f }, { 3, 3, 0.3f },
	{ 3, 2, 0.3f }, { 3, 3, 0.5f }, { 3, 2, 0.5f }, { 2, 3, 0.3f },
	{ 2, 2, 0.3f }, { 7, 5, 0.5f }, { 0, 14, 1.0f }, { 0, 2, 1.0f },
	{ 2, 2, 0.3f }, { 5, 3, 0.3f }, { 3, 2, 0.6f }, { 3, 1, 0.6f },
	{ 2, 3, 0.4f }, { 2, 1, 0.4f }, { 3, 3, 0.3f }, { 0, 15, 1.0f },
	{ 0, 0, 0.0f }
} ;
static FACE_SET face4_set_73 = { face4_key_73, face4_mouth_73 } ;
static FACE_KEY face4_key_74[] = {
	{ 0, 1, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_74[] = {
	{ 3, 5, 0.6f }, { 3, 4, 0.7f }, { 5, 4, 0.7f }, { 7, 4, 0.7f },
	{ 5, 5, 0.6f }, { 2, 4, 0.7f }, { 5, 4, 0.8f }, { 7, 5, 1.0f },
	{ 2, 5, 1.0f }, { 0, 16, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_74 = { face4_key_74, face4_mouth_74 } ;
static FACE_KEY face4_key_75[] = {
	{ 0, 1, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_75[] = {
	{ 7, 3, 0.4f }, { 7, 1, 0.4f }, { 3, 3, 0.5f }, { 3, 1, 0.5f },
	{ 5, 3, 0.4f }, { 2, 4, 0.4f }, { 7, 3, 0.4f }, { 7, 1, 0.4f },
	{ 7, 3, 0.3f }, { 3, 4, 0.7f }, { 3, 6, 0.7f }, { 0, 12, 1.0f },
	{ 0, 6, 1.0f }, { 5, 2, 0.5f }, { 5, 2, 0.5f }, { 2, 2, 0.3f },
	{ 2, 2, 0.3f }, { 7, 2, 0.6f }, { 7, 2, 0.6f }, { 3, 2, 0.6f },
	{ 3, 1, 0.6f }, { 2, 3, 0.2f }, { 7, 3, 0.3f }, { 3, 5, 0.6f },
	{ 3, 15, 0.8f }, { 0, 20, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_75 = { face4_key_75, face4_mouth_75 } ;
static FACE_KEY face4_key_76[] = {
	{ 0, 1, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_76[] = {
	{ 2, 3, 0.3f }, { 5, 2, 0.3f }, { 7, 4, 0.4f }, { 0, 4, 1.0f },
	{ 7, 4, 0.7f }, { 3, 3, 0.7f }, { 3, 2, 0.7f }, { 7, 4, 1.0f },
	{ 7, 4, 0.8f }, { 0, 15, 1.0f }, { 0, 10, 1.0f }, { 7, 4, 0.8f },
	{ 7, 3, 0.3f }, { 7, 2, 0.3f }, { 5, 6, 0.6f }, { 2, 5, 0.5f },
	{ 7, 3, 1.0f }, { 7, 2, 1.0f }, { 0, 20, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_76 = { face4_key_76, face4_mouth_76 } ;
static FACE_KEY face4_key_77[] = {
	{ 0, 1, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_77[] = {
	{ 3, 4, 0.6f }, { 2, 6, 0.4f }, { 0, 6, 1.0f }, { 0, 4, 1.0f },
	{ 3, 4, 0.8f }, { 3, 6, 0.5f }, { 3, 6, 0.7f }, { 3, 4, 0.5f },
	{ 2, 5, 0.4f }, { 5, 10, 0.5f }, { 2, 8, 0.4f }, { 2, 2, 0.4f },
	{ 5, 10, 0.4f }, { 5, 10, 0.3f }, { 2, 6, 0.5f }, { 2, 6, 0.5f },
	{ 2, 5, 0.3f }, { 2, 8, 0.2f }, { 0, 16, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_77 = { face4_key_77, face4_mouth_77 } ;
static FACE_KEY face4_key_78[] = {
	{ 0, 1, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_78[] = {
	{ 7, 1, 1.0f }, { 7, 12, 1.0f }, { 8, 6, 1.0f }, { 3, 10, 1.0f },
	{ 0, 0, 0.0f }
} ;
static FACE_SET face4_set_78 = { face4_key_78, face4_mouth_78 } ;
static FACE_KEY face4_key_79[] = {
	{ 0, 1, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_79[] = {
	{ 2, 45, 0.5f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_79 = { face4_key_79, face4_mouth_79 } ;
static FACE_KEY face4_key_80[] = {
	{ 11, 1, 1.0f }, { 11, 79, 0.8f }, { 0, 10, 0.6f }, { 0, 10, 0.8f },
	{ 0, 44, 0.9f }, { 0, 20, 1.0f }, { 0, 20, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_80[] = {
	{ 13, 1, 0.7f }, { 10, 8, 0.4f }, { 13, 22, 0.7f }, { 10, 16, 0.4f },
	{ 13, 14, 0.7f }, { 13, 26, 0.2f }, { 1, 1, 0.8f }, { 16, 16, 0.3f },
	{ 0, 14, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_80 = { face4_key_80, face4_mouth_80 } ;
static FACE_KEY face4_key_81[] = {
	{ 9, 1, 1.0f }, { 9, 84, 1.0f }, { 0, 75, 1.0f }, { 1, 10, 1.0f },
	{ 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_81[] = {
	{ 19, 1, 1.0f }, { 19, 84, 1.0f }, { 19, 30, 0.4f }, { 19, 20, 1.0f },
	{ 19, 20, 0.2f }, { 19, 30, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_81 = { face4_key_81, face4_mouth_81 } ;
static FACE_KEY face4_key_82[] = {
	{ 0, 1, 1.0f }, { 0, 115, 1.0f }, { 1, 4, 1.0f }, { 0, 6, 1.0f },
	{ 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_82[] = {
	{ 0, 1, 1.0f }, { 0, 275, 1.0f }, { 9, 10, 1.0f }, { 9, 30, 1.0f },
	{ 0, 1, 1.0f }, { 0, 58, 1.0f }, { 9, 10, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_82 = { face4_key_82, face4_mouth_82 } ;
static FACE_KEY face4_key_83[] = {
	{ 1, 3, 1.0f }, { 0, 7, 1.0f }, { 0, 14, 1.0f }, { 1, 4, 1.0f },
	{ 0, 8, 1.0f }, { 0, 42, 1.0f }, { 1, 5, 1.0f }, { 1, 9, 0.15f },
	{ 9, 30, 0.3f }, { 9, 30, 0.3f }, { 0, 10, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_83[] = {
	{ 0, 0, 0.0f }
} ;
static FACE_SET face4_set_83 = { face4_key_83, face4_mouth_83 } ;
static FACE_KEY face4_key_84[] = {
	{ 0, 1, 1.0f }, { 0, 39, 1.0f }, { 1, 4, 1.0f }, { 14, 8, 0.2f },
	{ 14, 30, 0.5f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_84[] = {
	{ 0, 1, 1.0f }, { 0, 29, 1.0f }, { 9, 50, 0.6f }, { 9, 16, 0.6f },
	{ 0, 23, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face4_set_84 = { face4_key_84, face4_mouth_84 } ;
static FACE_KEY face4_key_85[] = {
	{ 0, 1, 1.0f }, { 0, 54, 1.0f }, { 1, 6, 1.0f }, { 1, 12, 0.2f },
	{ 1, 150, 0.2f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_85[] = {
	{ 0, 0, 0.0f }
} ;
static FACE_SET face4_set_85 = { face4_key_85, face4_mouth_85 } ;
static FACE_KEY face4_key_86[] = {
	{ 8, 50, 0.6f }, { 1, 5, 1.0f }, { 11, 5, 1.0f }, { 11, 40, 1.0f },
	{ 0, 5, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face4_mouth_86[] = {
	{ 3, 4, 0.7f }, { 6, 4, 0.6f }, { 3, 4, 0.6f }, { 3, 4, 0.5f },
	{ 3, 4, 0.6f }, { 0, 4, 0.4f }, { 3, 4, 0.8f }, { 0, 3, 0.2f },
	{ 13, 3, 0.6f }, { 0, 3, 1.0f }, { 7, 4, 0.5f }, { 0, 3, 0.8f },
	{ 3, 3, 0.7f }, { 5, 3, 0.4f }, { 3, 4, 0.5f }, { 6, 3, 0.6f },
	{ 0, 3, 0.9f }, { 13, 3, 0.6f }, { 0, 4, 1.0f }, { 7, 4, 0.5f },
	{ 0, 3, 0.8f }, { 3, 3, 0.6f }, { 3, 3, 0.7f }, { 13, 3, 0.7f },
	{ 12, 3, 0.6f }, { 3, 3, 0.5f }, { 0, 4, 1.0f }, { 7, 4, 0.5f },
	{ 0, 3, 0.8f }, { 3, 3, 0.6f }, { 3, 3, 0.5f }, { 13, 3, 0.5f },
	{ 12, 3, 0.4f }, { 3, 3, 0.5f }, { 0, 4, 1.0f }, { 7, 4, 1.0f },
	{ 7, 6, 0.5f }, { 0, 3, 1.0f }, { 0, 2, 1.0f }, { 14, 4, 1.0f },
	{ 0, 0, 0.0f }
} ;
static FACE_SET face4_set_86 = { face4_key_86, face4_mouth_86 } ;
static FACE_SET *face_list4_tbl[] = {
	&face4_set_0, &face4_set_1, &face4_set_2, &face4_set_3, &face4_set_4, &face4_set_5,
	&face4_set_6, &face4_set_7, &face4_set_8, &face4_set_9, &face4_set_10, &face4_set_11,
	&face4_set_12, &face4_set_13, &face4_set_14, &face4_set_15, &face4_set_16, &face4_set_17,
	&face4_set_18, &face4_set_19, &face4_set_20, &face4_set_21, &face4_set_22, &face4_set_23,
	&face4_set_24, &face4_set_25, &face4_set_26, &face4_set_27, &face4_set_28, &face4_set_29,
	&face4_set_30, &face4_set_31, &face4_set_32, &face4_set_33, &face4_set_34, &face4_set_35,
	&face4_set_36, &face4_set_37, &face4_set_38, &face4_set_39, &face4_set_40, &face4_set_41,
	&face4_set_42, &face4_set_43, &face4_set_44, &face4_set_45, &face4_set_46, &face4_set_47,
	&face4_set_48, &face4_set_49, &face4_set_50, &face4_set_51, &face4_set_52, &face4_set_53,
	&face4_set_54, &face4_set_55, &face4_set_56, &face4_set_57, &face4_set_58, &face4_set_59,
	&face4_set_60, &face4_set_61, &face4_set_62, &face4_set_63, &face4_set_64, &face4_set_65,
	&face4_set_66, &face4_set_67, &face4_set_68, &face4_set_69, &face4_set_70, &face4_set_71,
	&face4_set_72, &face4_set_73, &face4_set_74, &face4_set_75, &face4_set_76, &face4_set_77,
	&face4_set_78, &face4_set_79, &face4_set_80, &face4_set_81, &face4_set_82, &face4_set_83,
	&face4_set_84, &face4_set_85, &face4_set_86
} ;
static FACE_LIST face_list4 = { 87, face_list4_tbl } ;
static FACE_KEY face3_key_0[] = {
	{ 1, 30, 1.0f }, { 1, 30, 1.0f }, { 8, 30, 1.0f }, { 8, 30, 1.0f },
	{ 9, 30, 1.0f }, { 9, 30, 1.0f }, { 10, 30, 1.0f }, { 10, 30, 1.0f },
	{ 11, 30, 1.0f }, { 11, 30, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_KEY face3_mouth_0[] = {
	{ 1, 30, 1.0f }, { 1, 30, 1.0f }, { 2, 30, 1.0f }, { 2, 30, 1.0f },
	{ 8, 30, 1.0f }, { 8, 30, 1.0f }, { 9, 30, 1.0f }, { 9, 30, 1.0f },
	{ 10, 30, 1.0f }, { 10, 30, 1.0f }, { 11, 30, 1.0f }, { 11, 30, 1.0f },
	{ 12, 30, 1.0f }, { 12, 30, 1.0f }, { 0, 0, 0.0f }
} ;
static FACE_SET face3_set_0 = { face3_key_0, face3_mouth_0 } ;
static FACE_SET *face_list3_tbl[] = {
	&face3_set_0
} ;
static FACE_LIST face_list3 = { 1, face_list3_tbl } ;

/* the face each move is made with, by character */
static FACE_MOVE_TBL face_of_all[] = {
	{ 0xFFFF, FACE_LIST3 }
} ;
static FACE_MOVE_TBL *face_of_move[CHR_MAX + 1] = {
	face_of_all, face_of_all, face_of_all, face_of_all,
	face_of_all, face_of_all, face_of_all, face_of_all,
	face_of_all, face_of_all, face_of_all, face_of_all,
	face_of_all, face_of_all, face_of_all, face_of_all,
	face_of_all, face_of_all, face_of_all, face_of_all,
	face_of_all, face_of_all, face_of_all, face_of_all
} ;

/* the above by character */
static Sint16 *face_num[CHR_MAX + 1] = {
	zack_face_num, tina_face_num, jannlee_face_num, ein_face_num,
	hayabusa_face_num, kasumi_face_num, genfu_face_num, helena_face_num,
	leon_face_num, bass_face_num, mam_face_num, none_face_num,
	leifang_face_num, ayane_face_num, none_face_num, none_face_num,
	roland_face_num, bankotsubou_face_num, none_face_num, none_face_num,
	none_face_num, none_face_num, none_face_num, none_face_num
} ;
static Sint16 *mouth_num[CHR_MAX + 1] = {
	zack_mouth_num, tina_mouth_num, jannlee_mouth_num, ein_mouth_num,
	hayabusa_mouth_num, kasumi_mouth_num, genfu_mouth_num, helena_mouth_num,
	leon_mouth_num, bass_mouth_num, mam_mouth_num, none_mouth_num,
	leifang_mouth_num, ayane_mouth_num, none_mouth_num, none_mouth_num,
	roland_mouth_num, bankotsubou_mouth_num, none_mouth_num, none_mouth_num,
	none_mouth_num, none_mouth_num, none_mouth_num, none_mouth_num
} ;
static Sint16 *hand2_num[CHR_MAX + 1] = {
	zack_hand2_num, tina_hand2_num, jannlee_hand2_num, ein_hand2_num,
	hayabusa_hand2_num, kasumi_hand2_num, genfu_hand2_num, helena_hand2_num,
	leon_hand2_num, bass_hand2_num, mam_hand2_num, none_hand2_num,
	leifang_hand2_num, ayane_hand2_num, none_hand2_num, none_hand2_num,
	roland_hand2_num, bankotsubou_hand2_num, none_hand2_num, none_hand2_num,
	none_hand2_num, none_hand2_num, none_hand2_num, none_hand2_num
} ;
static Sint16 *hand_num[CHR_MAX + 1] = {
	zack_hand_num, tina_hand_num, jannlee_hand_num, ein_hand_num,
	hayabusa_hand_num, kasumi_hand_num, genfu_hand_num, helena_hand_num,
	leon_hand_num, bass_hand_num, mam_hand_num, none_hand_num,
	leifang_hand_num, ayane_hand_num, none_hand_num, none_hand_num,
	roland_hand_num, bankotsubou_hand_num, none_hand_num, none_hand_num,
	none_hand_num, none_hand_num, none_hand_num, none_hand_num
} ;
static Sint16 **face_map[CHR_MAX + 1] = {
	zack_face_map, tina_face_map, jannlee_face_map, ein_face_map,
	hayabusa_face_map, kasumi_face_map, genfu_face_map, helena_face_map,
	leon_face_map, bass_face_map, mam_face_map, none_face_map,
	leifang_face_map, ayane_face_map, none_face_map, none_face_map,
	roland_face_map, bankotsubou_face_map, none_face_map, none_face_map,
	none_face_map, none_face_map, none_face_map, none_face_map
} ;
static Sint16 **mouth_map[CHR_MAX + 1] = {
	zack_mouth_map, tina_mouth_map, jannlee_mouth_map, ein_mouth_map,
	hayabusa_mouth_map, kasumi_mouth_map, genfu_mouth_map, helena_mouth_map,
	leon_mouth_map, bass_mouth_map, mam_mouth_map, none_mouth_map,
	leifang_mouth_map, ayane_mouth_map, none_mouth_map, none_mouth_map,
	roland_mouth_map, bankotsubou_mouth_map, none_mouth_map, none_mouth_map,
	none_mouth_map, none_mouth_map, none_mouth_map, none_mouth_map
} ;
static HAND_SHAPE **hand2_tbl[CHR_MAX + 1] = {
	zack_hand2_tbl, tina_hand2_tbl, jannlee_hand2_tbl, ein_hand2_tbl,
	hayabusa_hand2_tbl, kasumi_hand2_tbl, genfu_hand2_tbl, helena_hand2_tbl,
	leon_hand2_tbl, bass_hand2_tbl, mam_hand2_tbl, none_hand2_tbl,
	leifang_hand2_tbl, ayane_hand2_tbl, none_hand2_tbl, none_hand2_tbl,
	roland_hand2_tbl, bankotsubou_hand2_tbl, none_hand2_tbl, none_hand2_tbl,
	none_hand2_tbl, none_hand2_tbl, none_hand2_tbl, none_hand2_tbl
} ;
static HAND_SHAPE **hand_tbl[CHR_MAX + 1] = {
	zack_hand_tbl, tina_hand_tbl, jannlee_hand_tbl, ein_hand_tbl,
	hayabusa_hand_tbl, kasumi_hand_tbl, genfu_hand_tbl, helena_hand_tbl,
	leon_hand_tbl, bass_hand_tbl, mam_hand_tbl, none_hand_tbl,
	leifang_hand_tbl, ayane_hand_tbl, none_hand_tbl, none_hand_tbl,
	roland_hand_tbl, bankotsubou_hand_tbl, none_hand_tbl, none_hand_tbl,
	none_hand_tbl, none_hand_tbl, none_hand_tbl, none_hand_tbl
} ;

static MORPH_FILE *morph_file[4] = {
	( MORPH_FILE * )0x0DB80000, ( MORPH_FILE * )0x0DC20000, ( MORPH_FILE * )0x0DCC0000, ( MORPH_FILE * )0x0DD60000
} ;

static MORPH_PART morph_part[MORPH_MAX] = {
	{ face_part_init, face_main, face_draw, 1 },
	{ face_part_init, face_main, face_draw, 1 },
	{ mouth_init, mouth_main, mouth_draw, 1 },
	{ bounce_init, bust_main, bust_draw, 0 },
	{ morph_none_init, morph_none_main, morph_none_draw, 0 },
	{ hand_init, hand_main, hand_draw, 5 },
	{ hand2_init, hand2_main, hand2_draw, 11 },
	{ morph_none_init, morph_none_main, wrist_draw, 5 },
	{ morph_none_init, morph_none_main, wrist2_draw, 11 },
	{ morph_none_init, elbow_main, elbow_draw, 8 },
	{ morph_none_init, elbow2_main, elbow2_draw, 14 }
} ;

/* whose parts player pl's are */
#define CHR_GET( pl, c, cos ) \
	if( ( pl ) > 1 ) { \
		c = tag_work.chr ; \
		cos = tag_work.costume ; \
	} \
	else { \
		c = pl_info[pl].chr ; \
		cos = pl_info[pl].costume ; \
	}

#define CHR_SLOT_GET( pl, c, cos, s ) \
	if( ( pl ) > 1 ) { \
		c = tag_work.chr ; \
		cos = tag_work.costume ; \
		s = tag_work.slot ; \
	} \
	else { \
		c = pl_info[pl].chr ; \
		cos = pl_info[pl].costume ; \
		s = pl_info[pl].slot ; \
	}

#define PART_ON_SET( w ) \
	for( i = 0 ; i < MORPH_MAX ; i ++ ) { \
		( w )->on[i] = i < ( w )->file->num && ( w )->file->ofs[i] >= 0 ; \
	}

#define PART_INIT( w ) \
	for( i = 0 ; i < MORPH_MAX ; i ++ ) { \
		if( ( w )->on[i] ) { \
			part = &morph_part[i] ; \
			( *part->init )( ( w )->pl ) ; \
		} \
	}

void morph_init( void )
{
	Sint32 i, j ;
	MORPH *w ;

	w = morph ;
	for( i = 0 ; i < MORPH_PL_MAX ; i ++, w ++ ) {
		w->pl = i ;
		w->chr = -1 ;
		w->costume = -1 ;
		w->move = -1 ;
		w->stg = -1 ;
		w->win = 0 ;
		w->disp = 0 ;
		w->fighting = 0 ;
		w->slot = -1 ;
		w->file = NULL ;
		w->face = 0 ;
		for( j = 0 ; j < MORPH_MAX ; j ++ ) {
			w->on[j] = 0 ;
			w->wait[j] = 0 ;
		}
		w->redraw = 1 ;
		w->unk_2C = 0 ;
		w->cut_hand = 0 ;
		w->cut_mouth = 0 ;
		w->cut_face = 0 ;
		w->cut_bust = 0 ;
		face_ask[i].on = 0 ;
		hand_ask[i][0].on = 0 ;
		hand_ask[i][1].on = 0 ;
		face_one[i].on = 0 ;
	}
	for( w = morph, i = MORPH_PL_MAX ; i > 0 ; i --, w ++ ) morph_chr_ck( w ) ;
}

void morph_file_clear( void )
{
	MORPH_FILE *f ;
	Sint32 *ofs ;
	MORPH *w ;
	Sint32 i, j ;

	for( i = 0 ; i < 4 ; i ++ ) {
		f = morph_file[i] ;
		f->num = 0 ;
		for( ofs = f->ofs, j = MORPH_MAX ; j > 0 ; j --, ofs ++ ) *ofs = -1 ;
	}
	w = morph ;
	for( i = 2 ; i > 0 ; i --, w ++ ) {
		for( j = 0 ; j < MORPH_MAX ; j ++ ) w->on[j] = 0 ;
	}
}

void morph_file_set( Sint32 pl )
{
	MORPH *w ;
	PL_INFO *p ;
	MORPH_PART *part ;
	Sint32 i ;

	w = &morph[pl] ;
	p = &pl_info[pl] ;
	w->file = morph_file[p->slot] ;
	PART_ON_SET( w ) ;
	PART_INIT( w ) ;
}

/* starts a player's parts again when its character, costume, slot or stage is another, when it comes to be
   seen, and when a round, a replay or its winner's pose begins: 1 if so */
static Sint32 morph_chr_ck( MORPH *w )
{
	Sint32 chr, costume, slot, disp ;
	Sint32 step ;
	Sint32 start, change, win ;
	Sint32 show ;
	Sint32 new ;
	MORPH_PART *part ;
	Sint32 i ;

	if( w->pl > 1 ) {
		chr = tag_work.chr ;
		costume = tag_work.costume ;
		slot = tag_work.slot ;
		disp = tag_work.state ;
	}
	else {
		chr = pl_info[w->pl].chr ;
		costume = pl_info[w->pl].costume ;
		slot = pl_info[w->pl].slot ;
		disp = pl_info[w->pl].disp ;
	}
	new = 0 ;
	if( ( game_mode != MODE_TAG || game_state == GS_SELECT ) && w->pl > 1 ) {
		w->disp = 0 ;
		return 0 ;
	}
	step = fight_stat ;
	start = step != w->step && step == FS_START ;
	change = step == FS_REPLAY && step != w->step ;
	change = ( step == FS_REPLAY && replay_skipped ) || change ;
	show = disp && !w->disp && play_stat != PLAY_CONTINUE ;
	win = w->pl > 1 ? 0 : win_pose_ck( w->pl ) ;
	change = change || ( win && !w->win ) ;
	w->disp = disp ;
	w->win = win ;
	if( w->chr != chr || w->costume != costume || w->slot != slot || w->stg != STG_NOW || show || change || start ) {
		new = 1 ;
		w->chr = chr ;
		w->costume = costume ;
		w->stg = STG_NOW ;
		w->slot = slot ;
		w->file = morph_file[slot] ;
		w->face = 0 ;
		w->blink = 1 ;
		w->redraw = 1 ;
		PART_ON_SET( w ) ;
		PART_INIT( w ) ;
	}
	return new ;
}

#pragma inline( face_ask_count )
static void face_ask_count( MORPH *w )
{
	FACE_ASK *ask ;

	ask = &face_ask[w->pl] ;
	if( ask->on ) ask->time ++ ;
}

/* draws a part of a player */
#define PART_DRAW( w, no ) \
	part = &morph_part[no] ; \
	( *part->draw )( w )

/* a frame of the faces, chests and hands: works out what shows of the players and the partner, then draws the shapes
   into the models. Only the hand that has waited longest is drawn, but all that wait are drawn in a result's scene,
   when a frame has been missed, and when a fighter has to be drawn afresh */
void morph_main( void )
{
	Sint32 hold ;
	Sint32 i, j ;
	MORPH *w ;
	MORPH_PART *part ;
	Sint32 fighting ;
	Sint32 longest ;
	Sint32 longer ;

	hold = game_hold ;
	for( i = 0, w = morph ; i < MORPH_PL_MAX ; i ++, w ++ ) {
		fighting = fight_stat == FS_PLAY || fight_stat == FS_END ;
		if( w->fighting && !fighting ) w->redraw = 1 ;
		w->fighting = fighting ;
	}
	for( i = 0, w = morph ; i < MORPH_PL_MAX ; i ++, w ++ ) {
		morph_chr_ck( w ) ;
		face_ask_count( w ) ;
		if( hold ) goto next ;
		if( w->disp == 0 ) goto next ;
		face_move_ck( w, i ) ;
		face_next( w, i ) ;
		hand_next( i ) ;
		if( w->morph_off_old && !morph_off ) w->redraw = 1 ;
		if( w->burst_old && !stg_burst ) w->redraw = 1 ;
		if( w->cut_bust && !poly_cut.bust ) w->redraw = 1 ;
		if( w->cut_face && !poly_cut.face ) w->redraw = 1 ;
		if( w->cut_mouth && !poly_cut.mouth ) w->redraw = 1 ;
		if( w->cut_hand && !poly_cut.hand ) w->redraw = 1 ;
		for( j = 0 ; j < MORPH_MAX ; j ++ ) {
			if( w->on[j] ) {
				part = &morph_part[j] ;
				( *part->main )( w->pl, w ) ;
			}
		}
		next: ;
	}
	for( i = 0, w = morph ; i < MORPH_PL_MAX ; i ++, w ++ ) {
		if( hold ) continue ;
		if( w->disp == 0 ) continue ;
		for( j = 0 ; j < MORPH_MAX ; j ++ ) {
			if( j == MORPH_HAND || j == MORPH_HAND2 || j == MORPH_WRIST || j == MORPH_WRIST2 ) continue ;
			if( w->on[j] ) { PART_DRAW( w, j ) ; }
		}
		if( w->on[MORPH_BUST] ) {
			for( j = 1 ; j < nl_vwait_count ; j ++ ) { PART_DRAW( w, MORPH_BUST ) ; }
		}
	}
	longest = 1 ;
	for( i = 0, w = morph ; i < MORPH_PL_MAX ; i ++, w ++ ) {
		if( hold ) break ;
		if( w->disp == 0 ) continue ;
		longer = longest < w->wait[MORPH_HAND] ? w->wait[MORPH_HAND] : longest ;
		longest = longer < w->wait[MORPH_HAND2] ? w->wait[MORPH_HAND2] : longer ;
	}
	if( ( fight_stat == FS_RESULT && game_mode != MODE_TAG ) || nl_vwait_count > 1 ) {
		for( i = 0, w = morph ; i < MORPH_PL_MAX ; i ++, w ++ ) {
			if( hold ) break ;
			if( w->disp == 0 ) continue ;
			if( w->wait[MORPH_HAND] > 0 ) {
				if( w->on[MORPH_HAND] ) { PART_DRAW( w, MORPH_HAND ) ; }
				if( w->on[MORPH_WRIST] ) { PART_DRAW( w, MORPH_WRIST ) ; }
				w->wait[MORPH_HAND] = 0 ;
			}
			if( w->wait[MORPH_HAND2] > 0 ) {
				if( w->on[MORPH_HAND2] ) { PART_DRAW( w, MORPH_HAND2 ) ; }
				if( w->on[MORPH_WRIST2] ) { PART_DRAW( w, MORPH_WRIST2 ) ; }
				w->wait[MORPH_HAND2] = 0 ;
			}
		}
	}
	else {
		for( i = 0, w = morph ; i < MORPH_PL_MAX ; i ++, w ++ ) {
			if( hold ) break ;
			if( w->disp == 0 ) continue ;
			if( longest == w->wait[MORPH_HAND] || ( w->wait[MORPH_HAND] > 0 && w->redraw ) ) {
				if( w->on[MORPH_HAND] ) { PART_DRAW( w, MORPH_HAND ) ; }
				if( w->on[MORPH_WRIST] ) { PART_DRAW( w, MORPH_WRIST ) ; }
				w->wait[MORPH_HAND] = 0 ;
				if( !w->redraw ) break ;
			}
			if( longest == w->wait[MORPH_HAND2] || ( w->wait[MORPH_HAND2] > 0 && w->redraw ) ) {
				if( w->on[MORPH_HAND2] ) { PART_DRAW( w, MORPH_HAND2 ) ; }
				if( w->on[MORPH_WRIST2] ) { PART_DRAW( w, MORPH_WRIST2 ) ; }
				w->wait[MORPH_HAND2] = 0 ;
				if( !w->redraw ) break ;
			}
		}
	}
	for( i = 0, w = morph ; i < 2 ; i ++, w ++ ) {
		if( w->disp == 0 ) continue ;
		if( i > 1 ) continue ;
		if( w->blink && !SCENE_ON ) {
			if( pl_info[i].act != ACT_STAND ) continue ;
			if( w->face ) continue ;
			if( hold ) continue ;
			if( blink_wait[i] <= 0 ) {
				face_set( i, FACE_BLINK ) ;
				/* Tecmo's slip for !( nlRand() & 3 ), a second blink soon after one time in four: as written, only when nlRand() gives 0 */
				if( !nlRand() & 3 ) blink_wait[i] = 16 ;
				else blink_wait[i] = nlRand() % 180 + 60 ;
			}
			else if( blink_wait[i] > 600 ) blink_wait[i] = 600 ;
			blink_wait[i] -- ;
		}
	}
	for( i = 0, w = morph ; i < MORPH_PL_MAX ; i ++, w ++ ) {
		if( hold ) break ;
		if( w->disp == 0 ) continue ;
		w->move = i > 1 ? -1 : pl_info[i].move ;
		w->morph_off_old = morph_off ;
		w->burst_old = stg_burst ;
		w->step = fight_stat ;
		w->redraw = 0 ;
		w->cut_bust = poly_cut.bust ;
		w->cut_face = poly_cut.face ;
		w->cut_mouth = poly_cut.mouth ;
		w->cut_hand = poly_cut.hand ;
	}
	for( i = 0, w = morph ; i < MORPH_PL_MAX ; i ++, w ++ ) {
		if( hold ) break ;
		w->disp = i > 1 ? tag_work.state : pl_info[i].disp ;
	}
}

void morph_none_init( Sint32 pl )
{
}

void morph_none_main( Sint32 pl, MORPH *w )
{
}

void morph_none_draw( MORPH *w )
{
}

/* the face at rest */
#define FACE_RESET( f, no0 ) \
	f->key = NULL ; \
	f->old = f->no = no0 ; \
	f->count = 0 ; \
	f->time = 1

#define FACE_RATE_RESET( f ) \
	for( i = 0 ; i < FACE_SHAPE_MAX ; i ++ ) { \
		f->from[i] = 0.0f ; \
		f->to[i] = 0.0f ; \
		f->rate[i] = 0.0f ; \
	} \
	f->rate[0] = 1.0f ; \
	f->from[0] = 1.0f ; \
	f->to[0] = 1.0f

/* goes to the next key */
#define FACE_NO_SET( f ) \
	f->no = f->key->no ; \
	if( f->no >= FACE_SHAPE_MAX ) f->no = 0 ; \
	if( f->no < 0 ) f->no = 0

#define FACE_FROM_SET( f ) \
	for( i = 0 ; i < FACE_SHAPE_MAX ; i ++ ) { \
		f->from[i] = f->rate[i] ; \
		f->to[i] = f->no == i ? f->key->rate : 0.0f ; \
	}

/* the shape that shows this frame, between the key before and the next */
#define FACE_STEP( f, none, end ) \
	if( f->key != NULL ) { \
		Float t, u ; \
		f->count ++ ; \
		f->time = none ? 1 : f->time ; \
		t = ( Float )f->count / ( Float )f->time ; \
		u = 1.0f - t ; \
		for( i = 0 ; i < FACE_SHAPE_MAX ; i ++ ) f->rate[i] = f->from[i] * u + f->to[i] * t ; \
		if( f->count >= f->time ) { \
			if( f->key->time == 0 ) { \
				f->key = NULL ; \
				f->count = f->time ; \
				end ; \
			} \
			else { \
				f->time = f->key->time ; \
				f->old = f->no ; \
				FACE_NO_SET( f ) ; \
				FACE_FROM_SET( f ) ; \
				f->count = 0 ; \
				f->key ++ ; \
			} \
		} \
	}

/* whether it is to be drawn */
#define FACE_DRAW_CK( f, w ) \
	f->draw = 0 ; \
	for( i = 0 ; i < FACE_SHAPE_MAX ; i ++ ) { \
		if( old[i] != f->rate[i] ) { \
			f->draw = 1 ; \
			break ; \
		} \
	} \
	if( SCENE_OFF ) { \
		if( morph_off ) f->draw = 0 ; \
		if( stg_burst && w->fighting ) f->draw = 0 ; \
	} \
	if( w->pl > 1 && w->fighting ) f->draw = 0 ; \
	if( w->redraw ) f->draw = 1

/* an offset of a file, then the address it is of */
#define MORPH_ADR_SET( type, p, top, ofs ) \
	p = ( type * )( ofs ) ; \
	p = MORPH_ADR( type, top, ( Sint32 )p )

/* the shapes that show, one on another */
#define FACE_PUT( w, f, num, map, part, no0 ) \
	if( num[chr][costume] < f->old ) f->old = num[chr][costume] ; \
	if( f->old < 0 ) f->old = num[chr][costume] ; \
	if( f->draw ) { \
		no = draw_bone[slot][no0] ; \
		obj = ( Uint8 * )chr_obj[slot][no] ; \
		MORPH_ADR_SET( MORPH_SHAPE, data, w->file, w->file->ofs[part] ) ; \
		MORPH_ADR_SET( Sint32, vtx, data, data->vtx ) ; \
		MORPH_ADR_SET( VECTOR, base, data, data->base ) ; \
		vtx_copy( vtx, base, obj ) ; \
		for( i = 0 ; i < FACE_SHAPE_MAX ; i ++ ) { \
			if( i == 0 ) continue ; \
			no = map[chr][costume][i] ; \
			if( no < 0 ) continue ; \
			if( num[chr][costume] <= no ) continue ; \
			shape = MORPH_ADR( VECTOR, data, data->shape[no] ) ; \
			t = f->rate[i] ; \
			if( t <= 0.0f ) continue ; \
			if( t > 1.0f ) continue ; \
			vtx_add( vtx, shape, obj, t ) ; \
		} \
	}

void face_part_init( Sint32 pl )
{
	Sint16 chr, costume ;
	FACE_WORK *f ;
	Sint32 i ;

	CHR_GET( pl, chr, costume ) ;
	f = &face_work[pl] ;
	FACE_RESET( f, face_num[chr][costume] ) ;
	f->unk_12E = 0 ;
	f->one_on = 0 ;
	FACE_RATE_RESET( f ) ;
	f->draw = 0 ;
	for( i = 0 ; i < 3 ; i ++ ) {
		f->one[i].no = 0 ;
		f->one[i].time = 1 ;
		f->one[i].rate = 1.0f ;
	}
	f->one[0].no = 1 ;
	f->one[2].time = 0 ;
}

void face_main( Sint32 pl, MORPH *w )
{
	Sint16 chr, costume ;
	FACE_WORK *f ;
	Sint32 i ;
	Float old[FACE_SHAPE_MAX] ;

	CHR_GET( pl, chr, costume ) ;
	f = &face_work[pl] ;
	for( i = 0 ; i < FACE_SHAPE_MAX ; i ++ ) old[i] = f->rate[i] ;
	FACE_STEP( f, f->time <= 0, f->one_on = 0 ) ;
	if( poly_cut.face && w->fighting && SCENE_OFF ) {
		FACE_RESET( f, face_num[chr][costume] ) ;
		f->one_on = 0 ;
		FACE_RATE_RESET( f ) ;
	}
	FACE_DRAW_CK( f, w ) ;
}

void face_draw( MORPH *w )
{
	Sint16 chr, costume, slot ;
	FACE_WORK *f ;
	MORPH_SHAPE *data ;
	Uint8 *obj ;
	Sint32 *vtx ;
	VECTOR *shape ;
	VECTOR *base ;
	Sint32 i, no ;
	Float t ;

	CHR_SLOT_GET( w->pl, chr, costume, slot ) ;
	f = &face_work[w->pl] ;
	FACE_PUT( w, f, face_num, face_map, MORPH_FACE, 1 ) ;
}

void mouth_init( Sint32 pl )
{
	Sint16 chr, costume ;
	FACE_MOVE *f ;
	Sint32 i ;

	CHR_GET( pl, chr, costume ) ;
	f = &mouth_work[pl] ;
	FACE_RESET( f, mouth_num[chr][costume] ) ;
	f->unk_12E = 0 ;
	FACE_RATE_RESET( f ) ;
	f->draw = 0 ;
}

void mouth_main( Sint32 pl, MORPH *w )
{
	Sint16 chr, costume ;
	FACE_MOVE *f ;
	Sint32 i ;
	Float old[FACE_SHAPE_MAX] ;

	CHR_GET( pl, chr, costume ) ;
	f = &mouth_work[pl] ;
	for( i = 0 ; i < FACE_SHAPE_MAX ; i ++ ) old[i] = f->rate[i] ;
	FACE_STEP( f, f->time == 0, ; ) ;
	if( poly_cut.mouth && w->fighting && SCENE_OFF ) {
		FACE_RESET( f, mouth_num[chr][costume] ) ;
		FACE_RATE_RESET( f ) ;
	}
	FACE_DRAW_CK( f, w ) ;
}

void mouth_draw( MORPH *w )
{
	Sint16 chr, costume, slot ;
	FACE_MOVE *f ;
	MORPH_SHAPE *data ;
	Uint8 *obj ;
	Sint32 *vtx ;
	VECTOR *shape ;
	VECTOR *base ;
	Sint32 i, no ;
	Float t ;

	CHR_SLOT_GET( w->pl, chr, costume, slot ) ;
	f = &mouth_work[w->pl] ;
	FACE_PUT( w, f, mouth_num, mouth_map, MORPH_MOUTH, 1 ) ;
}

void bust_main( Sint32 pl, MORPH *w )
{
	bounce_main( pl, &bust_work[pl].y ) ;
	return ;
}

void bust_draw( MORPH *w )
{
	Sint16 chr, costume, slot ;
	Sint32 no ;
	MORPH_SHAPE *data ;
	Uint8 *obj ;
	Sint32 *vtx ;
	VECTOR *base, *shape ;
	BUST_WORK *b ;
	Float t ;

	b = bust_work + w->pl ;
	CHR_SLOT_GET( w->pl, chr, costume, slot ) ;
	no = draw_bone[slot][0] ;
	obj = ( Uint8 * )chr_obj[slot][no] ;
	MORPH_ADR_SET( MORPH_SHAPE, data, w->file, w->file->ofs[MORPH_BUST] ) ;
	MORPH_ADR_SET( Sint32, vtx, data, data->vtx ) ;
	MORPH_ADR_SET( VECTOR, base, data, data->base ) ;
	t = 0.0f > b->y ? 0.0f - b->y : b->y ;
	if( poly_cut.bust && SCENE_OFF ) t = 0.0f ;
	no = 0.0f > b->y ? 1 : 0 ;
	shape = MORPH_ADR( VECTOR, data, data->shape[no] ) ;
	if( ( ( w->pl > 1 && w->fighting ) || morph_off || ( stg_burst != 0 && w->fighting ) ||
		( poly_cut.bust && w->fighting && SCENE_OFF ) ) && SCENE_OFF ) return ;
	vtx_mix( vtx, base, shape, obj, t ) ;
}

/* the hand open */
#pragma inline( hand_clear )
static void hand_clear( HAND_WORK *h )
{
	h->shape = 1 ;
	h->next = 0 ;
	h->shape_old = 0 ;
	h->rate = 0.0f ;
	h->step = 0.0f ;
}

#define HAND_RESET( h ) \
	hand_clear( h ) ; \
	if( chr == ZACK || chr == EIN ) { \
		h->step = 1.0f ; \
		h->rate = 1.0f ; \
	}

#define HAND_RESET_TENGU( h ) \
	if( chr == BANKOTSUBOU ) { \
		h->shape = 20 ; \
		h->step = 1.0f ; \
		h->rate = 1.0f ; \
	}

/* a frame of the hand's opening or closing: once back it takes its next shape */
#pragma inline( hand_step )
static void hand_step( HAND_WORK *h )
{
	h->rate += h->step ;
	if( 0.0f > h->rate && 0.0f > h->step && h->next != 0 ) {
		h->step = 0.0f - h->step ;
		h->rate = 0.0f - h->rate ;
		h->shape = h->next ;
		h->next = 0 ;
	}
	h->rate = h->rate > 1.0f ? 1.0f : h->rate ;
	h->rate = 0.0f > h->rate ? 0.0f : h->rate ;
}

/* whether it is to be drawn */
#define HAND_DRAW_CK( h, w, no ) \
	if( rate != h->rate || h->shape != h->shape_old ) draw = 1 ; \
	else draw = 0 ; \
	if( SCENE_OFF ) { \
		if( morph_off ) draw = 0 ; \
		if( stg_burst && w->fighting ) draw = 0 ; \
	} \
	if( w->pl > 1 && w->fighting ) draw = 0 ; \
	if( w->redraw ) draw = 1 ; \
	if( draw ) w->wait[no] ++ ; \
	else if( w->wait[no] ) w->wait[no] ++ ; \
	h->shape_old = h->shape

void hand_init( Sint32 pl )
{
	Sint32 chr, costume ;
	HAND_SHAPE *tbl ;
	HAND_WORK *h ;

	CHR_GET( pl, chr, costume ) ;
	tbl = hand_tbl[chr][costume] ;
	h = &hand_work[pl][0] ;
	h->bone = 5 ;
	h->num = hand_num[chr][costume] ;
	h->tbl = tbl ;
	HAND_RESET( h ) ;
}

void hand2_init( Sint32 pl )
{
	Sint32 chr, costume ;
	HAND_SHAPE *tbl ;
	HAND_WORK *h ;

	CHR_GET( pl, chr, costume ) ;
	tbl = hand2_tbl[chr][costume] ;
	h = &hand_work[pl][1] ;
	h->bone = 11 ;
	h->num = hand2_num[chr][costume] ;
	h->tbl = tbl ;
	HAND_RESET( h ) ;
	HAND_RESET_TENGU( h ) ;
}

void hand_main( Sint32 pl, MORPH *w )
{
	Sint16 chr, costume, slot ;
	HAND_WORK *h ;
	Float rate ;
	Sint32 draw ;

	CHR_SLOT_GET( pl, chr, costume, slot ) ;
	h = &hand_work[pl][0] ;
	rate = hand_work[pl][0].rate ;
	hand_step( h ) ;
	if( poly_cut.hand && w->fighting && SCENE_OFF ) {
		HAND_RESET( h ) ;
	}
	HAND_DRAW_CK( h, w, MORPH_HAND ) ;
}

void hand2_main( Sint32 pl, MORPH *w )
{
	Sint16 chr, costume, slot ;
	HAND_WORK *h ;
	Float rate ;
	Sint32 draw ;

	CHR_SLOT_GET( pl, chr, costume, slot ) ;
	h = &hand_work[pl][1] ;
	rate = hand_work[pl][1].rate ;
	hand_step( h ) ;
	if( poly_cut.hand && w->fighting && SCENE_OFF ) {
		HAND_RESET( h ) ;
		HAND_RESET_TENGU( h ) ;
	}
	HAND_DRAW_CK( h, w, MORPH_HAND2 ) ;
}

#define HAND_PUT( w, h, part ) \
	CHR_SLOT_GET( w->pl, chr, costume, slot ) ; \
	obj = ( Uint8 * )chr_obj[slot][draw_bone[slot][h->bone]] ; \
	data = h->part ; \
	vtx = MORPH_ADR( Sint32, data, data->vtx ) ; \
	base = MORPH_ADR( VECTOR, data, data->base ) ; \
	if( h->shape < 0 ) h->shape = 0 ; \
	if( h->shape >= HAND_SHAPE_MAX ) h->shape = 0 ; \
	if( h->tbl[h->shape].key != NULL ) { \
		if( h->key == 0 ) { \
			a = h->tbl[h->shape].key[h->key] ; \
			ok = a >= 0 && a < h->num ; \
		} \
		else { \
			a = h->tbl[h->shape].key[h->key] ; \
			b = h->tbl[h->shape].key[h->key - 1] ; \
			ok2 = a >= 0 && a < h->num ; \
			ok = ok2 && b >= 0 && b < h->num ; \
		} \
	} \
	else ok = 0 ; \
	if( ok ) { \
		if( h->key == 0 ) { \
			shape = MORPH_ADR( VECTOR, data, data->shape[a] ) ; \
			vtx_mix( vtx, base, shape, obj, h->frac ) ; \
		} \
		else { \
			shape = MORPH_ADR( VECTOR, data, data->shape[b] ) ; \
			shape2 = MORPH_ADR( VECTOR, data, data->shape[a] ) ; \
			vtx_mix2( vtx, base, shape, shape2, obj, h->frac ) ; \
		} \
	} \
	else vtx_copy( vtx, base, obj )

static void hand_put( MORPH *w, HAND_WORK *h )
{
	Sint32 chr, costume, slot ;
	MORPH_SHAPE *data ;
	Uint8 *obj ;
	Sint32 *vtx ;
	VECTOR *base, *shape, *shape2 ;
	Sint32 a, b, ok, ok2 ;

	HAND_PUT( w, h, data ) ;
}

#define HAND_KEY_SET( h ) \
	num = h->tbl[h->shape].num ; \
	n = ( Float )num ; \
	h->frac = nlFraction( h->rate * n ) ; \
	h->key = ( Sint32 )nlRoundOff( h->rate * n ) ; \
	if( num <= h->key ) { \
		h->key = num - 1 ; \
		h->frac = 1.0f ; \
	}

void hand_draw( MORPH *w )
{
	Sint16 chr, costume, slot ;
	HAND_WORK *h ;
	Sint32 num ;
	Float n ;

	h = &hand_work[w->pl][0] ;
	CHR_SLOT_GET( w->pl, chr, costume, slot ) ;
	HAND_KEY_SET( h ) ;
	MORPH_ADR_SET( MORPH_SHAPE, h->data, w->file, w->file->ofs[MORPH_HAND] ) ;
	hand_put( w, h ) ;
}

void hand2_draw( MORPH *w )
{
	Sint16 chr, costume, slot ;
	HAND_WORK *h ;
	Sint32 num ;
	Float n ;

	h = &hand_work[w->pl][1] ;
	CHR_SLOT_GET( w->pl, chr, costume, slot ) ;
	HAND_KEY_SET( h ) ;
	MORPH_ADR_SET( MORPH_SHAPE, h->data, w->file, w->file->ofs[MORPH_HAND2] ) ;
	hand_put( w, h ) ;
}

static void wrist_put( MORPH *w, HAND_WORK *h )
{
	Sint32 chr, costume, slot ;
	MORPH_SHAPE *data ;
	Uint8 *obj ;
	Sint32 *vtx ;
	VECTOR *base, *shape, *shape2 ;
	Sint32 a, b, ok, ok2 ;

	HAND_PUT( w, h, wrist ) ;
}

void wrist_draw( MORPH *w )
{
	HAND_WORK *h ;

	h = &hand_work[w->pl][0] ;
	MORPH_ADR_SET( MORPH_SHAPE, h->wrist, w->file, w->file->ofs[MORPH_WRIST] ) ;
	wrist_put( w, h ) ;
}

void wrist2_draw( MORPH *w )
{
	HAND_WORK *h ;

	h = &hand_work[w->pl][1] ;
	MORPH_ADR_SET( MORPH_SHAPE, h->wrist, w->file, w->file->ofs[MORPH_WRIST2] ) ;
	wrist_put( w, h ) ;
}

/* the way a bone points */
#define BONE_DIR_GET( mtx, v ) \
	mtx_load_d( mtx ) ; \
	top.x = 0.0f ; \
	top.y = 0.0f ; \
	top.z = 0.0f ; \
	end.x = 0.0f ; \
	end.y = 0.0f ; \
	end.z = -1.0f ; \
	vec_calc_self( &top ) ; \
	vec_calc_self( &end ) ; \
	v.x = end.x - top.x ; \
	v.y = end.y - top.y ; \
	v.z = end.z - top.z

/* how nearly two bones point the same way: 1 the same, 0 opposite */
#define ELBOW_BEND_GET( bend, a, b ) \
	nlPushMatrix( NULL ) ; \
	BONE_DIR_GET( &bone_mtx[pl][a], v ) ; \
	len = nlScalor( &v ) ; \
	BONE_DIR_GET( &bone_mtx[pl][b], v2 ) ; \
	len2 = nlScalor( &v2 ) ; \
	c = nlInnerProduct( &v, &v2 ) ; \
	total = len * len2 ; \
	if( 0.0f != total ) { \
		*bend = c / total ; \
		*bend *= 0.5f ; \
		*bend += 0.5f ; \
		*bend = *bend > 1.0f ? 1.0f : *bend ; \
		*bend = 0.0f > *bend ? 0.0f : *bend ; \
	} \
	else *bend = 0.0f ; \
	nlPopMatrix( 1 )

void elbow_main( Sint32 pl, MORPH *w )
{
	VECTOR top, end, v, v2 ;
	Float *bend ;
	Float len, len2, c, total ;

	bend = elbow_bend[w->pl] ;
	ELBOW_BEND_GET( bend, BONE_ARM, BONE_FOREARM ) ;
}

void elbow2_main( Sint32 pl, MORPH *w )
{
	VECTOR top, end, v, v2 ;
	Float *bend ;
	Float len, len2, c, total ;

	bend = elbow_bend[w->pl] + 1 ;
	ELBOW_BEND_GET( bend, BONE_ARM2, BONE_FOREARM2 ) ;
}

/* an upper arm's model, between its own shape and the file's, by elbow_bend */
#define ELBOW_PUT( w, bend, bone, part ) \
	if( w->pl > 1 ) slot = tag_work.slot ; \
	else slot = pl_info[w->pl].slot ; \
	no = draw_bone[slot][bone] ; \
	obj = ( Uint8 * )chr_obj[slot][no] ; \
	data = MORPH_ADR( MORPH_SHAPE, w->file, w->file->ofs[part] ) ; \
	vtx = MORPH_ADR( Sint32, data, data->vtx ) ; \
	base = MORPH_ADR( VECTOR, data, data->base ) ; \
	shape = MORPH_ADR( VECTOR, data, data->shape[0] ) ; \
	vtx_mix( vtx, base, shape, obj, *bend )

void elbow_draw( MORPH *w )
{
	Sint32 slot, no ;
	MORPH_SHAPE *data ;
	Uint8 *obj ;
	Sint32 *vtx ;
	VECTOR *base, *shape ;
	Float *bend ;

	bend = &elbow_bend[w->pl][0] ;
	ELBOW_PUT( w, bend, BONE_ARM, MORPH_ELBOW ) ;
}

void elbow2_draw( MORPH *w )
{
	Sint32 slot, no ;
	MORPH_SHAPE *data ;
	Uint8 *obj ;
	Sint32 *vtx ;
	VECTOR *base, *shape ;
	Float *bend ;

	bend = elbow_bend[w->pl] + 1 ;
	ELBOW_PUT( w, bend, BONE_ARM2, MORPH_ELBOW2 ) ;
}

/* asks for a face; one asked for this frame isn't put back to its own */
Sint32 face_set( Sint32 pl, Sint32 no )
{
	Sint32 chr, costume ;
	FACE_ASK *p ;

	if( pl > 1 ) {
		chr = tag_work.chr ;
		costume = tag_work.costume ;
	}
	else {
		chr = pl_info[pl].chr ;
		costume = pl_info[pl].costume ;
	}
	p = &face_ask[pl] ;
	if( p->on && p->time == 0 && no == 0 ) return 0 ;
	p->on = 1 ;
	p->time = 0 ;
	p->chr = chr ;
	p->costume = costume ;
	p->pl = pl ;
	p->no = no ;
	p->step = fight_stat ;
	return 1 ;
}

/* the face that goes with a move just begun */
static void face_move_ck( MORPH *w, Sint32 pl )
{
	PL_INFO *p ;
	FACE_MOVE_TBL *tbl ;
	Sint32 hurt ;

	if( w->pl > 1 ) return ;
	if( pl > 1 ) return ;
	p = &pl_info[pl] ;
	hurt = p->act == ACT_GUARD || p->act == ACT_STUN || p->act == ACT_HIT || p->act == ACT_DOWN_HIT ;
	if( hurt ) return ;
	if( p->move == w->move ) return ;
	for( tbl = face_of_move[p->chr] ; tbl->move != MOVE_NONE ; tbl ++ ) {
		if( tbl->move == p->move ) {
			face_set( pl, tbl->face ) ;
			break ;
		}
	}
}

/* starts the first key */
#define FACE_KEY_SET( f ) \
	f->old = f->no ; \
	FACE_NO_SET( f ) ; \
	f->time = f->key->time ; \
	f->count = 0 ; \
	FACE_FROM_SET( f )

/* takes up the faces asked for */
static void face_next( MORPH *w, Sint32 pl )
{
	Sint32 chr, costume, slot ;
	FACE_ASK *p ;
	FACE_ONE *one ;
	FACE_LIST *list, *own ;
	Sint32 no, num ;
	Sint32 i ;

	if( pl <= 1 ) {
		chr = pl_info[pl].chr ;
		costume = pl_info[pl].costume ;
		slot = pl_info[pl].slot ;
	}
	else {
		chr = tag_work.chr ;
		costume = tag_work.costume ;
		slot = tag_work.slot ;
	}
	p = &face_ask[pl] ;
	one = &face_one[pl] ;
	if( p->on ) {
		if( p->chr != chr ) p->on = 0 ;
		if( p->costume != costume ) p->on = 0 ;
	}
	if( one->on ) {
		if( one->chr != chr ) one->on = 0 ;
		if( one->costume != costume ) one->on = 0 ;
	}
	list = &face_list ;
	no = p->no ;
	num = list->num ;
	if( no >= FACE_LIST4 ) {
		no -= FACE_LIST4 ;
		list = &face_list4 ;
		num = list->num ;
	}
	else if( no >= FACE_LIST3 ) {
		no -= FACE_LIST3 ;
		list = &face_list3 ;
		num = list->num ;
	}
	else if( no >= FACE_LIST2 ) {
		no -= FACE_LIST2 ;
		list = &face_list2 ;
		num = list->num ;
	}
	else if( no >= num ) {
		own = slot_data( slot, MD_FACE ) ;
		if( own != NULL ) {
			no -= num ;
			list = own ;
			num = list->num ;
		}
	}
	if( p->on && no < num ) {
		if( list->tbl[no]->face != NULL && !face_work[pl].one_on ) {
			FACE_WORK *f = &face_work[pl] ;
			f->key = list->tbl[no]->face ;
			FACE_KEY_SET( f ) ;
			if( f->key->time == 0 ) {
				f->key = NULL ;
				f->count = f->time ;
				f->one_on = 0 ;
			}
			else f->key ++ ;
		}
		if( list->tbl[no]->mouth != NULL ) {
			FACE_MOVE *f = &mouth_work[pl] ;
			f->key = list->tbl[no]->mouth ;
			FACE_KEY_SET( f ) ;
			if( f->key->time == 0 ) {
				f->key = NULL ;
				f->count = f->time ;
			}
			else f->key ++ ;
		}
		if( p->no == FACE_BLINK ) w->face = 0 ;
		else w->face = p->no ;
		p->on = 0 ;
	}
	if( one->on ) {
		FACE_WORK *f = &face_work[pl] ;
		f->one[0].time = one->time ;
		f->one[1].time = one->time2 ;
		f->key = f->one ;
		FACE_KEY_SET( f ) ;
		f->one_on = 1 ;
		f->key ++ ;
		one->on = 0 ;
	}
}

/* asks for a shape of a player's hands: hand 0 one, 1 the other, 2 both */
Sint32 hand_shape_set( Sint32 pl, Sint32 hand, Sint32 shape, Sint32 time )
{
	Sint32 chr, costume ;
	HAND_ASK *p ;
	Sint32 i ;

	CHR_GET( pl, chr, costume ) ;
	for( i = 0 ; i < 2 ; i ++ ) {
		p = &hand_ask[pl][i ^ 1] ;
		if( ( i + 1 ) & ( hand + 1 ) ) {
			p->on = 1 ;
			p->chr = chr ;
			p->costume = costume ;
			p->shape = shape ;
			p->time = time ;
			if( ( chr == ZACK || chr == EIN ) && p->shape == 0 ) p->shape = 1 ;
			if( chr == BANKOTSUBOU && i == 0 && p->shape == 0 ) p->shape = 20 ;
		}
	}
	return 1 ;
}

/* takes up the shapes asked for: a closed hand opens before it closes to another */
static void hand_next( Sint32 pl )
{
	Sint32 chr, costume ;
	HAND_ASK *p ;
	HAND_WORK *h ;
	Sint32 shape ;
	Sint32 i ;

	CHR_GET( pl, chr, costume ) ;
	for( i = 0 ; i < 2 ; i ++ ) {
		p = &hand_ask[pl][i] ;
		h = &hand_work[pl][i] ;
		if( p->on ) {
			if( p->chr != chr ) p->on = 0 ;
			if( p->costume != costume ) p->on = 0 ;
		}
		if( p->on ) {
			shape = h->shape ;
			h->shape = p->shape ;
			if( h->shape == 2 ) h->shape = 0 ;
			if( p->time < 0 ) {
				if( h->shape == 0 ) p->time = 25 ;
				else p->time = 10 ;
			}
			p->time ++ ;
			if( 0.0f < h->rate && h->shape != 0 && h->shape != shape ) {
				h->next = h->shape ;
				h->shape = 0 ;
				h->step = 0.0f - ( h->rate + 1.0f ) / ( Float )p->time ;
			}
			else {
				h->next = 0 ;
				if( h->shape == 0 ) h->step = ( 0.0f - h->rate ) / ( Float )p->time ;
				else h->step = ( 1.0f - h->rate ) / ( Float )p->time ;
			}
			if( h->shape == 0 ) {
				if( shape == 0 ) h->shape = 1 ;
				else h->shape = shape ;
			}
		}
		p->on = 0 ;
	}
}

Sint32 blink_set( Sint32 pl, Sint32 on )
{
	MORPH *w ;

	w = &morph[pl] ;
	w->blink = on ;
	return 1 ;
}

/* asks for the first shape of the face, for time frames and back in time2 */
Sint32 face_one_set( Sint32 pl, Sint32 time, Sint32 time2 )
{
	FACE_ONE *p ;

	p = &face_one[pl] ;
	p->on = 1 ;
	p->pl = pl ;
	if( pl > 1 ) {
		p->chr = tag_work.chr ;
		p->costume = tag_work.costume ;
	}
	else {
		p->chr = pl_info[pl].chr ;
		p->costume = pl_info[pl].costume ;
	}
	p->time = time ;
	p->time2 = time2 ;
	return 1 ;
}
