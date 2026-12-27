/* The 2D drawing over the picture: its task, the sprites' palettes and the textures put
   together from patches, the credits, the attract mode's titles, and the sprites the scenes move. */
#include "hud.h"
#include "types.h"
#include "nlspr.h"
#include "sega.h"
#include "system.h"
#include "task.h"
#include "key.h"
#include "file.h"
#include "file_id.h"
#include "modelobj.h"
#include "chr_load.h"
#include "sprite.h"
#include "gamenow.h"
#include "stg_id.h"
#include "select.h"
#include "continue.h"
#include "dbgdisp.h"
#include "player.h"
#include "matrix.h"
#include "camera.h"
#include "stg.h"
#include "replay.h"
#include "attract.h"
#include "staff.h"
#include "fight.h"
#include "judge.h"
#include "stgnow.h"
#include "team.h"
#include "plwork.h"
#include "angle.h"
#include "strip.h"

#define FILE_NAME( no )		( *( ( no ) + file_name ) )		/* a file's name by its number */

/* the patches are read here, and copied from the same place through the cache */
#define PATCH_BUF		( ( void * )0xADF80000 )
#define PATCH_MEM		0x0DF80000
#define LOGO_BUF		( ( void * )0xADFC0000 )
#define LOGO_MEM		0x0DFC0000

#define PATCH_SIZE		0x2000

/* the attract mode's textures, by their place in spr_demo_tex */
#define TEX_START		2		/* "PRESS START", and "INSERT COIN(S)" */
#define TEX_MORE		3		/* "MORE", for "INSERT MORE COIN(S)" */
#define TEX_TITLE		5		/* the game's title */
#define TEX_GLOW		6		/* the light behind */
#define TEX_MILLENNIUM	7		/* "MILLENNIUM" */
#define TEX_YEAR		8		/* "2000" */
/* spr_movie_tg_tex's two or spr_movie_hi_tex's eleven, from here */
#define TEX_MOVIE		384
/* spr_font_tex's, which are always there */
#define TEX_BLACK		417
#define TEX_CREDIT		418
#define TEX_COPYRIGHT	419		/* "TECMO, LTD. 1996,1999" */
#define TEX_TM			420
#define TEX_WHITE		422

/* a box of the screen, by its middle */
typedef struct HUD_BOX {
	Float	x, y, z;
	Float	w, h;
} HUD_BOX;

/* a sprite the scenes can show, by its number in SPR_ANIM */
typedef struct SPR_TYPE {
	Sint32	tex;			/* 00 */
	Float	tex_w, tex_h;	/* 04 */
	Float	w, h;			/* 0c: its size on the screen */
	Float	u0, v0;			/* 14 */
	Float	u1, v1;			/* 1c */
} SPR_TYPE;

/* a number of a sprite moving to another */
typedef struct SPR_MOVE {
	Float	from, to;		/* 00 */
	Sint32	cnt;			/* 08: frames into the move */
	Sint32	time;			/* 0c: how many it takes, -1 when done */
} SPR_MOVE;

/* the credits as last drawn, and which of two things is shown in their place: they, or what a player can do */
typedef struct CREDIT_WORK {
	Uint32	credit[2];		/* 00 */
	Sint32	coin[2];		/* 08 */
	Sint32	time;			/* 10: the frames until the other is shown */
	Sint16	step;			/* 14: CREDIT_SHOW_ */
} CREDIT_WORK;

#define CREDIT_SHOW_COUNT	0		/* the credits */
#define CREDIT_SHOW_HELP	1		/* what a player can do */

typedef struct UNK_16 {
	Sint32	unk_0;			/* the whole of it is set and never read */
	Sint32	unk_4;
	Sint16	unk_8, unk_A, unk_C;
} UNK_16;

typedef struct UNK_5820 {
	Sint32	unk_00;			/* 00: set, not read */
	NLSPR	spr;			/* 04 */
	UNK_16	tbl[2];			/* 3c */
	Uint8	unk_5C[0x88 - 0x5C];
} UNK_5820;

/* the pieces the panel's 3D board is made of */
#define ITEM_NUM		24
#define ITEM_ROW		4

typedef struct HUD_ITEM {
	Sint16	tex, model;		/* 00: model is the piece's place in fix_obj */
	Sint16	unk_04, unk_06;	/* 04: only ever cleared */
	Uint8	unk_08[0x1C - 0x08];
} HUD_ITEM;

typedef struct UNK_5F20 {
	Sint16	no;
	Sint16	unk_2;			/* set, not read */
} UNK_5F20;

SPR_ANIM spr_anim[SPR_ANIM_MAX] ;
Sint32 unk_0C2C57CC[3] ;
HUD_WORK hud_work ;
Sint32 hud_disp ;
static NLSPR copyright_spr ;
static UNK_5820 unk_0C2C5820 ;	/* set, never read */
static NLSPR credit_spr ;
static CREDIT_WORK credit_work ;
static Sint32 title_cnt ;
static Sint32 title_scene ;
static SPR_MOVE spr_move[SPR_ANIM_MAX][SPR_MOVE_NUM] ;
static HUD_ITEM hud_item[ITEM_NUM] ;
static UNK_5F20 unk_0C2C5F20 ;
static Uint8 item_on[ITEM_ROW] ;
static Uint8 unk_0C2C5F28[16] ;
static Sint16 unk_0C2C5F38 ;		/* cleared, never read */

/* nothing reads it */
static char total_text[24] = "VSTotal       Play" ;

static Sint32 blink_cnt = 0 ;
static Sint32 unk_0C20D0D4 = 0 ;
static Sint32 unk_0C20D0D8 = 0 ;

/* the title over the opening: it adds its light to the picture */
#define SPR_TITLE		17

static SPR_TYPE spr_type[] = {
	/* spr_movie_tg_tex's, each cut in two */
	{ TEX_MOVIE, 512.0f, 512.0f, 512.0f, 256.0f, 0.0f, 0.0f, 1.0f, 0.5f },
	{ TEX_MOVIE, 512.0f, 512.0f, 512.0f, 256.0f, 0.0f, 0.5f, 1.0f, 1.0f },
	{ TEX_MOVIE + 1, 256.0f, 256.0f, 256.0f, 128.0f, 0.0f, 0.0f, 1.0f, 0.5f },
	{ TEX_MOVIE + 1, 256.0f, 256.0f, 256.0f, 128.0f, 0.0f, 0.5f, 1.0f, 1.0f },
	/* a black and a white one */
	{ TEX_BLACK, 8.0f, 8.0f, 8.0f, 8.0f, 0.0f, 0.0f, 1.0f, 1.0f },
	{ TEX_WHITE, 8.0f, 8.0f, 8.0f, 8.0f, 0.0f, 0.0f, 1.0f, 1.0f },
	/* spr_movie_hi_tex's */
	{ TEX_MOVIE + 10, 256.0f, 256.0f, 256.0f, 256.0f, 0.0f, 0.0f, 1.0f, 1.0f },
	{ TEX_MOVIE, 64.0f, 64.0f, 64.0f, 64.0f, 0.0f, 0.0f, 1.0f, 1.0f },
	{ TEX_MOVIE + 1, 64.0f, 64.0f, 64.0f, 64.0f, 0.0f, 0.0f, 1.0f, 1.0f },
	{ TEX_MOVIE + 2, 64.0f, 64.0f, 64.0f, 64.0f, 0.0f, 0.0f, 1.0f, 1.0f },
	{ TEX_MOVIE + 3, 64.0f, 64.0f, 64.0f, 64.0f, 0.0f, 0.0f, 1.0f, 1.0f },
	{ TEX_MOVIE + 4, 64.0f, 64.0f, 64.0f, 64.0f, 0.0f, 0.0f, 1.0f, 1.0f },
	{ TEX_MOVIE + 5, 64.0f, 64.0f, 64.0f, 64.0f, 0.0f, 0.0f, 1.0f, 1.0f },
	{ TEX_MOVIE + 6, 64.0f, 64.0f, 64.0f, 64.0f, 0.0f, 0.0f, 1.0f, 1.0f },
	{ TEX_MOVIE + 7, 64.0f, 64.0f, 64.0f, 64.0f, 0.0f, 0.0f, 1.0f, 1.0f },
	{ TEX_MOVIE + 8, 64.0f, 64.0f, 64.0f, 64.0f, 0.0f, 0.0f, 1.0f, 1.0f },
	{ TEX_MOVIE + 9, 64.0f, 64.0f, 64.0f, 64.0f, 0.0f, 0.0f, 1.0f, 1.0f },
	/* SPR_TITLE */
	{ TEX_TITLE, 512.0f, 256.0f, 1024.0f, 256.0f, 0.0f, 0.0f, 1.0f, 1.0f }
} ;

static Sint16 item_tex[ITEM_NUM] = {
	8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19,
	20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31
} ;

/* the models fix_obj_make adds behind the file's 93 */
static Sint16 item_model[ITEM_NUM] = {
	93, 94, 95, 96, 97, 98, 99, 100, 101, 102, 103, 104,
	105, 106, 107, 108, 109, 110, 111, 112, 113, 114, 115, 116
} ;

/* the screen cut in four, and in sixteen */
static HUD_BOX box_4[4] = {
	{ 160.0f, 120.0f, -0.3f, 320.0f, 240.0f },
	{ 480.0f, 120.0f, -0.3f, 320.0f, 240.0f },
	{ 160.0f, 360.0f, -0.3f, 320.0f, 240.0f },
	{ 480.0f, 360.0f, -0.3f, 320.0f, 240.0f }
} ;

static HUD_BOX box_16[16] = {
	{ 80.0f, 60.0f, -0.3f, 160.0f, 120.0f },
	{ 240.0f, 60.0f, -0.3f, 160.0f, 120.0f },
	{ 400.0f, 60.0f, -0.3f, 160.0f, 120.0f },
	{ 560.0f, 60.0f, -0.3f, 160.0f, 120.0f },
	{ 80.0f, 180.0f, -0.3f, 160.0f, 120.0f },
	{ 240.0f, 180.0f, -0.3f, 160.0f, 120.0f },
	{ 400.0f, 180.0f, -0.3f, 160.0f, 120.0f },
	{ 560.0f, 180.0f, -0.3f, 160.0f, 120.0f },
	{ 80.0f, 300.0f, -0.3f, 160.0f, 120.0f },
	{ 240.0f, 300.0f, -0.3f, 160.0f, 120.0f },
	{ 400.0f, 300.0f, -0.3f, 160.0f, 120.0f },
	{ 560.0f, 300.0f, -0.3f, 160.0f, 120.0f },
	{ 80.0f, 420.0f, -0.3f, 160.0f, 120.0f },
	{ 240.0f, 420.0f, -0.3f, 160.0f, 120.0f },
	{ 400.0f, 420.0f, -0.3f, 160.0f, 120.0f },
	{ 560.0f, 420.0f, -0.3f, 160.0f, 120.0f }
} ;

static void hud_init( void ) ;
static void copyright_init( void ) ;
static void copyright_draw( void ) ;
static void unk_0C0D7DB4() ;
static void credit_init( void ) ;
static void credit_draw( void ) ;
static void hud_draw( HUD_WORK *p ) ;
static void title_draw( HUD_WORK *p ) ;
static void replay_time_set( void ) ;

/* a piece of a texture on a sprite, at its own size */
#define SPR_UV( spr, uv ) { \
	( spr )->u0 = ( uv )->u ; \
	( spr )->v0 = ( uv )->v ; \
	( spr )->u1 = ( spr )->u0 + ( uv )->w ; \
	( spr )->v1 = ( spr )->v0 + ( uv )->h ; \
	( spr )->sx = ( uv )->w ; \
	( spr )->sy = ( uv )->h ; \
}

/* the task: draws all of it each frame */
void hud_task( void )
{
	HUD_WORK *p ;
	UNK_5820 *q ;

	p = &hud_work ;
	hud_init() ;
	while( 1 ) {
loop :
		p->disp = hud_disp ;
		nlSetGP_ColorClamp( 0 ) ;
		nlSetCommonTextureOffset( 0 ) ;
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
		replay_time_set() ;
		hud_draw( p ) ;
		q = &unk_0C2C5820 ;
		if( game_state == GS_ATTRACT ) unk_0C0D7DB4( q ) ;
		credit_draw() ;
		if( ltd_disp != 0 ) copyright_draw() ;
		p->state = game_state ;
		p->step = fight_stat ;
		p->stg = *( stg_bank + stg_no ) ;
		p->anim = conte_on ;
		nlSetGP_ColorClamp( 1 ) ;
		task_sleep( 1 ) ;
		goto loop ;		/* the while never comes round by itself */
	}
}

/* the palettes of the sprites of a game */
Sint32 spr_game_init( Sint32 a )
{
	nlSetCommonTextureOffset( 0 ) ;
	nlSpriteChangePalette( 0, 0, PALNO_RAMP_WHITE ) ;
	nlSpriteChangePalette( 0, 1, PALNO_TEXT_WHITE ) ;
	nlSpriteChangePalette( 0, 2, PALNO_TEXT_WHITE ) ;
	nlSpriteChangePalette( 0, 14, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 15, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 20, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 22, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 23, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 21, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 19, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 17, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 18, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 16, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 24, PALNO_RAMP_BLUE ) ;
	return 1 ;
}

/* the places of the faces in their texture, in squares of 64 */
enum {
	FACE_AYANE, FACE_KASUMI, FACE_LEIFANG, FACE_TINA, FACE_HAYABUSA, FACE_JANNLEE, FACE_BASS,
	FACE_GENFU, FACE_ZACK, FACE_EIN, FACE_HELENA, FACE_BANKOTSUBOU, FACE_LEON, FACE_MAM
};

/* the next face of the patches into the texture at base */
#define FACE_COPY( no ) { \
	dst = ( Uint32 * )( base + ( no ) * PATCH_SIZE ) ; \
	top = dst ; \
	for( i = 0 ; i < PATCH_SIZE / 4 ; i ++ ) *dst ++ = *src ++ ; \
	cache_purge( ( Uint32 )top, PATCH_SIZE ) ; \
}

/* puts what was changed late into a game's textures: a melon among the marks of a survival's wins, with
   noise in a square beside them, and nine of the faces */
Sint32 spr_game_make( Sint32 a )
{
	Uint32 *src, *dst ;
	Uint8 *src_b, *dst_b ;
	Uint16 *dst_w ;
	Uint32 base ;
	void * volatile top ;	/* the start of what was written, for the cache: kept in memory */
	Sint32 i ;
	Uint32 c ;

	dst_b = ( Uint8 * )spr_game_tex[13].address ;
	top = dst_b ;
	src_b = ( Uint8 * )PATCH_MEM ;
	file_load( PATCH_BUF, FILE_NAME( FILE_SPR_PATCH_WINNER ) ) ;
	for( i = 0x800 ; i > 0 ; i --, dst_b ++, src_b ++ ) *dst_b = *src_b ;
	cache_purge( ( Uint32 )top, 0x800 ) ;

	dst_w = ( Uint16 * )( spr_game_tex[13].address + 0x10000 ) ;
	dst_w += 0x2000 ;
	top = dst_w ;
	for( i = 0 ; i < 0x1000 ; i ++ ) {
		c = nlRand() ;
		c &= 31 ;
		c = ( c << 5 | c << 10 | c ) | 0x8000 ;	/* a grey */
		*dst_w = c ;
		dst_w ++ ;
	}
	cache_purge( ( Uint32 )top, 0x800 ) ;

	src = ( Uint32 * )PATCH_MEM ;
	file_load( PATCH_BUF, FILE_NAME( FILE_SPR_PATCH_GAME ) ) ;
	cache_invalidate( src, PATCH_SIZE * 9 ) ;
	base = spr_game_tex[4].address ;
	FACE_COPY( FACE_BASS ) ;
	FACE_COPY( FACE_LEON ) ;
	FACE_COPY( FACE_GENFU ) ;
	FACE_COPY( FACE_JANNLEE ) ;
	FACE_COPY( FACE_KASUMI ) ;
	FACE_COPY( FACE_EIN ) ;
	FACE_COPY( FACE_LEIFANG ) ;
	FACE_COPY( FACE_TINA ) ;
	FACE_COPY( FACE_ZACK ) ;
	return 1 ;
}

Sint32 spr_game_etc_init( Sint32 a )
{
	nlSetCommonTextureOffset( 0 ) ;
	nlSpriteChangePalette( 0, 256, PALNO_RAMP_RED ) ;
	return 1 ;
}

/* the palettes of the character select's */
Sint32 spr_select_init( Sint32 a )
{
	nlSetCommonTextureOffset( 0 ) ;
	nlSpriteChangePalette( 0, 0, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 29, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 30, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 31, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 32, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 33, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 40, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 41, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 42, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 43, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 44, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 45, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 46, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 47, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 48, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 49, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 50, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 51, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 52, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 53, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 54, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 68, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 17, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 71, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 72, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 74, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 75, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 73, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 20, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 18, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 21, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 19, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 15, PALNO_GLINT3 ) ;
	nlSpriteChangePalette( 0, 16, PALNO_GLINT3 ) ;
	nlSpriteChangePalette( 0, 76, PALNO_GLINT3 ) ;
	nlSpriteChangePalette( 0, 77, PALNO_GLINT3 ) ;
	nlSpriteChangePalette( 0, 256, PALNO_RAMP_WHITE ) ;
	nlSpriteChangePalette( 0, 257, PALNO_RAMP_WHITE ) ;
	nlSpriteChangePalette( 0, 258, PALNO_RAMP_WHITE ) ;
	nlSpriteChangePalette( 0, 259, PALNO_RAMP_WHITE ) ;
	nlSpriteChangePalette( 0, 260, PALNO_RAMP_WHITE ) ;
	nlSpriteChangePalette( 0, 261, PALNO_RAMP_WHITE ) ;
	nlSpriteChangePalette( 0, 262, PALNO_RAMP_WHITE ) ;
	nlSpriteChangePalette( 0, 263, PALNO_RAMP_WHITE ) ;
	nlSpriteChangePalette( 0, 264, PALNO_RAMP_WHITE ) ;
	nlSpriteChangePalette( 0, 265, PALNO_RAMP_WHITE ) ;
	nlSpriteChangePalette( 0, 266, PALNO_RAMP_WHITE ) ;
	nlSpriteChangePalette( 0, 267, PALNO_RAMP_WHITE ) ;
	nlSpriteChangePalette( 0, 1, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 2, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 3, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 4, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 5, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 6, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 7, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 8, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 9, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 10, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 11, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 12, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 13, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 14, PALNO_RAMP_BLUE ) ;
	nlSpriteChangePalette( 0, 78, PALNO_RAMP_BLUE ) ;
	return 1 ;
}

/* a texture of 565 made one of 4444: its blue becomes how much shows, and the new blue is full */
#define TO_4444( num ) { \
	for( i = ( num ) ; i > 0 ; i --, pix ++ ) { \
		o = 0xF | ( ( *pix >> 5 & 63 ) >> 2 << 4 ) ; \
		o |= ( ( *pix >> 11 & 31 ) >> 1 << 8 ) ; \
		o |= ( ( *pix & 31 ) >> 1 << 12 ) ; \
		*pix = o ; \
	} \
}

/* the same nine faces for the attract mode's, its title made 4444, and the light behind "MILLENNIUM"
   unpacked: in the file a 0 has the number of zeros behind it */
Sint32 spr_demo_make( Sint32 a )
{
	Uint32 *src, *dst ;
	Uint16 *pix, *logo, *out ;
	Uint32 adr, base ;
	void * volatile top ;	/* the start of what was written, for the cache: kept in memory */
	Sint32 i, n ;
	Uint16 o ;

	spr_demo_tex[TEX_TITLE].type = TEX_TWID_RECT | TEX_4444 ;
	pix = ( Uint16 * )spr_demo_tex[TEX_TITLE].address ;
	adr = ( Uint32 )pix ;
	TO_4444( 0x20000 ) ;
	cache_purge( adr, 0x40000 ) ;

	src = ( Uint32 * )PATCH_MEM ;
	file_load( PATCH_BUF, FILE_NAME( FILE_SPR_PATCH_GAME ) ) ;
	cache_invalidate( src, PATCH_SIZE * 9 ) ;
	base = spr_game_tex[0].address ;
	FACE_COPY( FACE_BASS ) ;
	FACE_COPY( FACE_LEON ) ;
	FACE_COPY( FACE_GENFU ) ;
	FACE_COPY( FACE_JANNLEE ) ;
	FACE_COPY( FACE_KASUMI ) ;
	FACE_COPY( FACE_EIN ) ;
	FACE_COPY( FACE_LEIFANG ) ;
	FACE_COPY( FACE_TINA ) ;
	FACE_COPY( FACE_ZACK ) ;

	spr_demo_tex[TEX_GLOW].type = TEX_TWID_RECT | TEX_4444 ;
	top = ( void * )LOGO_MEM ;
	file_load( LOGO_BUF, FILE_NAME( FILE_SPR_LOGO ) ) ;
	logo = top ;
	out = ( Uint16 * )PATCH_MEM ;
	while( 1 ) {
		if( *logo == 0 ) {
			n = logo[1] ;
			if( n == 0 ) break ;
			for( i = 0 ; i < n ; i ++ ) {
				*out = 0 ;
				out ++ ;
			}
			logo += 2 ;
		}
		else {
			*out = *logo ;
			out ++ ;
			logo ++ ;
		}
	}
	adr = PATCH_MEM ;
	cache_purge( adr, ( Uint32 )out - PATCH_MEM ) ;

	adr = spr_demo_tex[TEX_GLOW].address ;
	pix = ( Uint16 * )adr ;
	TO_4444( 0x4000 ) ;
	cache_purge( adr, 0x8000 ) ;

	spr_demo_tex[TEX_YEAR].address = ( Uint32 )demo_year_tex ;
	adr = ( Uint32 )&spr_demo_tex[TEX_YEAR] ;
	cache_purge( adr, 64 ) ;
	return 1 ;
}

Sint32 spr_demo_init( Sint32 a )
{
	nlSetCommonTextureOffset( 0 ) ;
	nlSpriteChangePalette( 0, 7, PALNO_FADE_WHITE2 ) ;
	return 1 ;
}

Sint32 spr_ending_init( Sint32 a )
{
	nlSetCommonTextureOffset( 0 ) ;
	nlSpriteChangePalette( 0, 4, PALNO_GLINT2 ) ;
	nlSpriteChangePalette( 0, 5, PALNO_GLINT2 ) ;
	nlSpriteChangePalette( 0, 6, PALNO_GLINT2 ) ;
	nlSpriteChangePalette( 0, 0, PALNO_GLINT2 ) ;
	nlSpriteChangePalette( 0, 1, PALNO_GLINT2 ) ;
	nlSpriteChangePalette( 0, 2, PALNO_GLINT2 ) ;
	nlSpriteChangePalette( 0, 3, PALNO_GLINT2 ) ;
	nlSpriteChangePalette( 0, 256, PALNO_GLINT2 ) ;
	nlSpriteChangePalette( 0, 257, PALNO_GLINT2 ) ;
	nlSpriteChangePalette( 0, 259, PALNO_FADE_WHITE3 ) ;
	nlSpriteChangePalette( 0, 258, PALNO_FADE_WHITE3 ) ;
	return 1 ;
}

Sint32 spr_font_init( Sint32 a )
{
	nlSetCommonTextureOffset( 0 ) ;
	return 1 ;
}

/* two of the effects' models lighten what is behind them */
Sint32 efc_blend_init( Sint32 a )
{
	obj_blend_set( fix_obj[92], BLEND_INV_COLOR, BLEND_SRC_ALPHA ) ;
	obj_blend_set( fix_obj[91], BLEND_INV_COLOR, BLEND_SRC_ALPHA ) ;
	return 1 ;
}

#define ITEM_RESET() { \
	item = hud_item ; \
	tex = item_tex ; \
	model = item_model ; \
	for( i = ITEM_NUM ; i > 0 ; i --, item ++, tex ++, model ++ ) { \
		item->model = *model ; \
		item->tex = *tex ; \
		item->unk_04 = 0 ; \
		item->unk_06 = 0 ; \
	} \
}

#define ITEM_ON_RESET() { \
	for( j = 0, on = item_on ; j < sizeof( item_on ) ; j ++, on ++ ) *on = 0 ; \
}

/* everything as it starts */
static void hud_init( void )
{
	HUD_WORK *p ;
	CAM_DOT dot ;
	HUD_ITEM *item ;
	Sint16 *tex, *model ;
	Uint8 *on ;
	Sint32 i ;
	Uint32 j ;

	p = &hud_work ;
	p->state = -1 ;
	p->step = -1 ;
	p->stg = -1 ;
	p->disp = 1 ;
	p->anim = 0 ;
	hud_disp = 1 ;
	PAL_LOAD( PALNO_TEXT_WHITE, pal_text_white ) ;
	PAL_LOAD( PALNO_TEXT_RED, pal_text_red ) ;
	PAL_LOAD( PALNO_TEXT_GREEN, pal_text_green ) ;
	PAL_LOAD( PALNO_TEXT_BLUE, pal_text_blue ) ;
	PAL_LOAD( PALNO_RAMP_WHITE, pal_ramp_white ) ;
	PAL_LOAD( PALNO_RAMP_RED, pal_ramp_red ) ;
	PAL_LOAD( PALNO_RAMP_GREEN, pal_ramp_green ) ;
	PAL_LOAD( PALNO_RAMP_BLUE, pal_ramp_blue ) ;
	PAL_LOAD( PALNO_GLINT3, pal_glint3 ) ;
	PAL_LOAD( PALNO_FADE_BLACK, pal_fade_black ) ;
	PAL_LOAD( PALNO_FADE_BLUE, pal_fade_blue ) ;
	PAL_LOAD( PALNO_FADE_ORANGE, pal_fade_orange ) ;
	PAL_LOAD( PALNO_FADE_RED, pal_fade_red ) ;
	PAL_LOAD( PALNO_FADE_WHITE, pal_fade_white ) ;
	PAL_LOAD( PALNO_FADE_YELLOW, pal_fade_yellow ) ;
	PAL_LOAD( PALNO_FADE_GREEN, pal_fade_green ) ;
	PAL_LOAD( PALNO_FIGURE, pal_figure ) ;
	PAL_LOAD( PALNO_FADE_WHITE2, pal_fade_white2 ) ;
	PAL_LOAD( PALNO_FADE_WHITE3, pal_fade_white3 ) ;
	copyright_init() ;
	unk_0C0D7DB4() ;
	credit_init() ;
	spr_anim_init() ;
	ITEM_ON_RESET() ;
	ITEM_RESET() ;
	unk_0C2C5F20.no = -1 ;
	unk_0C2C5F20.unk_2 = 0 ;
	ITEM_RESET() ;
	ITEM_ON_RESET() ;
	dot.x = 320 ;
	dot.y = 240 ;
	camera_scroll_set( camera_no(), &dot ) ;
	camera_scale_set( camera_no(), 1.0f ) ;
}

static void copyright_init( void )
{
	NLSPR *spr ;

	spr = &copyright_spr ;
	spr->sx = 1.0f ;
	spr->sy = 1.0f ;
	spr->u0 = 0.0f ;
	spr->v0 = 0.0f ;
	spr->u1 = 1.0f ;
	spr->v1 = 1.0f ;
	spr->ang = 0 ;
	spr->alpha = 1.0f ;
	spr->trans = NLSPR_TRNSL ;
	spr->attr = NLSPR_RIGHT_BOTTOM ;
}

/* the copyright in the bottom right corner, twice for its shadow */
static void copyright_draw( void )
{
	NLSPR *spr ;
	NLSPR *old ;		/* never set: the second one's texture is the word on top of the stack, the return address */

	spr = &copyright_spr ;
	spr->tex = TEX_COPYRIGHT ;
	spr->x = 620.0f ;
	spr->y = 460.0f ;
	spr->z = 0.225f ;
	nlSprPut( spr ) ;
	spr->tex = old->tex ;
	spr->x = 622.0f ;
	spr->y = 462.0f ;
	spr->z = 0.23f ;
	nlSprPut( spr ) ;
}

/* a sprite of the attract mode's set up each frame, and never drawn */
static void unk_0C0D7DB4( void )
{
	UNK_5820 *w ;
	NLSPR *spr ;
	UNK_16 *p ;
	Sint32 i ;

	w = &unk_0C2C5820 ;
	w->unk_00 = 0 ;
	for( i = 0 ; i < PL_MAX ; i ++ ) {
		p = &w->tbl[i] ;
		p->unk_0 = 0 ;
		p->unk_4 = 120 ;
		p->unk_8 = -1 ;
		p->unk_A = 0 ;
		p->unk_C = 0 ;
	}
	spr = &w->spr ;
	spr->y = 456.0f ;
	spr->sx = 1.0f ;
	spr->sy = 1.0f ;
	spr->u0 = spr->v0 = 0.0f ;
	spr->u1 = spr->v1 = 1.0f ;
	spr->ang = 0 ;
	spr->trans = NLSPR_TRNSL ;
	spr->attr = NLSPR_CENTER ;
}

/* writes a number of so many figures, with blanks for its leading zeros unless on is set */
char *num_str( char *buf, Sint32 val, Sint32 keta, Sint32 on )
{
	char *p ;
	Sint32 i, div, n, d ;

	p = buf ;
	div = 1 ;
	for( i = 1 ; i < keta ; i ++ ) div *= 10 ;
	for( i = 0 ; i < keta ; i ++ ) {
		n = val / div ;
		d = n % 10 ;
		if( d != 0 || n >= 10 || keta - 1 == i ) on = 1 ;
		if( on ) *p = d + '0' ;
		else *p = ' ' ;
		div /= 10 ;
		p ++ ;
	}
	return buf ;
}

#define CREDIT_TIME		64

static void credit_init( void )
{
	NLSPR *spr ;

	credit_work.credit[0] = credit.slot[0].credit ;
	credit_work.credit[1] = credit.slot[1].credit ;
	credit_work.coin[0] = credit.slot[0].coin ;
	credit_work.coin[1] = credit.slot[1].coin ;
	credit_work.step = CREDIT_SHOW_COUNT ;
	credit_work.time = CREDIT_TIME ;
	spr = &credit_spr ;
	spr->tex = TEX_CREDIT ;
	spr->y = 8.0f ;
	spr->z = 0.04f ;
	spr->ang = 0 ;
	spr->alpha = 1.0f ;
	spr->trans = NLSPR_TRNSL ;
	spr->attr = NLSPR_LEFT_TOP | NLSPR_BILINEAR ;
}

/* what credit_uv holds */
enum {
	CUV_CREDIT,
	CUV_FREE_PLAY,
	CUV_INSERT_COIN,		/* the next five by CREDIT_SLOT.status: CREDIT_NONE, */
	CUV_MORE_COIN,			/* CREDIT_SOME, */
	CUV_START,				/* CREDIT_READY, with one slot for both, */
	CUV_START_1P,			/* and with one each */
	CUV_START_2P,
	CUV_COME_ON,			/* not used */
	CUV_CONTINUE,
	CUV_WAIT,				/* "PLEASE WAIT": CREDIT_READY, while no one can start */
	CUV_NUM,				/* 0 to 9 */
	CUV_SLASH = CUV_NUM + 10
};

/* the distance from the side of the screen */
#define CREDIT_X()			( game_state == GS_PLAY ? 64 : 18 )
#define CREDIT_SIDE( r )	( side == 0 ? CREDIT_X() : ( r ) - CREDIT_X() )

#define CREDIT_PUT( no ) { \
	uv = &credit_uv[no] ; \
	SPR_UV( spr, uv ) ; \
	nlSprPut( spr ) ; \
}

#define ATTRACT_Y()			( attract_scene != SCENE_RANK ? 380.0f : 420.0f )

/* the credits, or what a player can do, at the top of the screen in a fight and at the bottom elsewhere;
   the figure of a continue in their place; and over the attract mode the words that ask for a start or a coin */
static void credit_draw( void )
{
	Sint16 cont ;
	NLSPR title ;
	Sint16 start ;
	SPR_UV *uv ;
	Sint32 step ;
	Sint32 page ;
	Sint32 i ;
	CREDIT_SLOT *slot ;
	CREDIT_WORK *w ;
	NLSPR *spr ;
	PL_INFO *pl ;
	Sint32 side ;
	Sint32 n ;
	Sint32 ready ;
	Sint32 any ;
	Uint32 rate ;

	cont = 1 ;
	cont = cont && play_stat != PLAY_CONTINUE ;
	cont = cont && play_stat != PLAY_OVER ;
	cont = cont && cont_count < 10 ;
	cont = cont && pl_info[0].entry != pl_info[1].entry ;
	cont = cont && cont_on ;
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;

	w = &credit_work ;
	w->time -= nl_vwait_count ;
	if( w->time < 0 ) {
		w->step ++ ;
		w->time = CREDIT_TIME ;
		if( w->step > CREDIT_SHOW_HELP ) w->step = CREDIT_SHOW_COUNT ;
	}
	if( w->credit[0] != credit.slot[0].credit || w->credit[1] != credit.slot[1].credit ||
		w->coin[0] != credit.slot[0].coin || w->coin[1] != credit.slot[1].coin ) {
		w->credit[0] = credit.slot[0].credit ;
		w->credit[1] = credit.slot[1].credit ;
		w->coin[0] = credit.slot[0].coin ;
		w->coin[1] = credit.slot[1].coin ;
		w->step = CREDIT_SHOW_COUNT ;
		w->time = CREDIT_TIME ;
	}

	start = play_stat == PLAY_OVER || play_stat == PLAY_CONTINUE || game_state == GS_RECORD || game_state == GS_ENTRY ||
		( join_off && ( fight_stat == FS_END || fight_stat == FS_REPLAY || fight_stat == FS_RESULT ) ) ;
	if( game_state == GS_SELECT && sel_step == SEL_STEP_MODE ) start = 1 ;

	spr = &credit_spr ;
	slot = credit.slot ;
	spr->y = game_state == GS_PLAY ? 4 : 447 ;
	for( i = 0 ; i < PL_MAX ; i ++, slot ++ ) {
		if( credit.chute_type != CHUTE_EACH && i != 0 ) continue ;
		side = i == 1 || credit.chute_type != CHUTE_EACH ;
		if( credit.chute_type != CHUTE_EACH ) {
			if( game_state == GS_PLAY ) {
				if( pl_info[1].entry == 1 && pl_info[0].entry == 0 ) side = 0 ;
				else if( pl_info[0].entry == 1 && pl_info[1].entry == 1 ) continue ;
				else side = 1 ;
			}
			else side = 1 ;
		}
		pl = &pl_info[i] ;
		if( credit.chute_type == CHUTE_EACH && game_state == GS_PLAY && play_stat != PLAY_CONTINUE && pl->entry == 1 ) continue ;
		page = step = w->step ;
		if( cont && ( credit.chute_type != CHUTE_EACH || ( credit.chute_type == CHUTE_EACH && pl->entry == 0 ) ) ) {
			spr->x = side == 0 ? 52 : 420 ;
			CREDIT_PUT( CUV_CONTINUE ) ;
			if( 0 ) uv->u = spr->u0 ;	/* forced */
			uv = &credit_uv[CUV_NUM + cont_count] ;
			spr->x += 151.0f ;
			SPR_UV( spr, uv ) ;
			nlSprPut( spr ) ;
			continue ;
		}
		if( step == CREDIT_SHOW_HELP ) {
			if( credit.chute_type == CHUTE_EACH ) {
				if( game_state != GS_ATTRACT && pl->entry == 1 ) page = CREDIT_SHOW_COUNT ;
				else if( game_state == GS_ATTRACT ) page = CREDIT_SHOW_COUNT ;
			}
			else {
				if( game_state != GS_ATTRACT && pl_info[0].entry == 1 && pl_info[1].entry == 1 ) page = CREDIT_SHOW_COUNT ;
				else if( game_state == GS_ATTRACT ) page = CREDIT_SHOW_COUNT ;
			}
		}
		if( page == CREDIT_SHOW_COUNT ) {
			if( credit.free_play == 1 ) {
				spr->x = CREDIT_SIDE( 513 ) ;
				CREDIT_PUT( CUV_FREE_PLAY ) ;
				continue ;
			}
			if( side == 0 ) spr->x = CREDIT_X() ;
			else {
				spr->x = 506 - CREDIT_X() ;
				spr->x -= 16.0f ;
				if( slot->rate > 1 ) spr->x -= 32.0f ;
			}
			CREDIT_PUT( CUV_CREDIT ) ;
			spr->x += 112.0f ;
			spr->x += 4.0f ;
			n = slot->credit * slot->rate ;
			n += slot->coin ;
			n = MIN( n, 99 ) ;
			if( 0 ) n = slot->rate ;	/* forced */
			if( n > 9 ) CREDIT_PUT( CUV_NUM + n / 10 % 10 ) ;
			spr->x += 16.0f ;
			CREDIT_PUT( CUV_NUM + n % 10 ) ;
			if( slot->rate > 1 ) {
				spr->x += 18.0f ;
				CREDIT_PUT( CUV_SLASH ) ;
				spr->x += 14.0f ;
				rate = slot->rate ;
				if( rate > 9 ) rate = 9 ;
				CREDIT_PUT( CUV_NUM + rate ) ;
			}
			continue ;
		}
		switch( slot->status ) {
		case CREDIT_NONE :
			spr->x = CREDIT_SIDE( 473 ) ;
			CREDIT_PUT( CUV_INSERT_COIN ) ;
			break ;
		case CREDIT_SOME :
			spr->x = CREDIT_SIDE( 492 ) ;
			CREDIT_PUT( CUV_MORE_COIN ) ;
			break ;
		case CREDIT_READY :
			if( credit.chute_type != CHUTE_EACH ) {
				if( start ) {
					spr->x = CREDIT_SIDE( 490 ) ;
					uv = &credit_uv[CUV_WAIT] ;
				}
				else {
					spr->x = CREDIT_SIDE( 485 ) ;
					uv = &credit_uv[CUV_START] ;
				}
			}
			else {
				if( start ) {
					spr->x = CREDIT_SIDE( 490 ) ;
					uv = &credit_uv[CUV_WAIT] ;
				}
				else {
					spr->x = CREDIT_SIDE( 451 ) ;
					if( i == 0 ) uv = &credit_uv[CUV_START_1P] ;
					else uv = &credit_uv[CUV_START_2P] ;
				}
			}
			SPR_UV( spr, uv ) ;
			nlSprPut( spr ) ;
			break ;
		}
	}
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;

	if( game_state == GS_ATTRACT ) {
		if( credit.chute_type != CHUTE_EACH ) {
			ready = credit.slot[0].status == CREDIT_READY ;
			any = credit.slot[0].status != CREDIT_NONE || credit.slot[0].coin != 0 ;
		}
		else {
			ready = credit.slot[0].status == CREDIT_READY || credit.slot[1].status == CREDIT_READY ;
			any = credit.slot[0].status != CREDIT_NONE || credit.slot[1].status != CREDIT_NONE ||
				credit.slot[0].coin != 0 || credit.slot[1].coin != 0 ;
		}
		spr = &title ;
		if( ready ) {
			spr->tex = TEX_START ;
			spr->x = 320.0f ;
			spr->y = ATTRACT_Y() ;
			spr->z = 0.05f ;
			spr->sx = 1.0f ;
			spr->sy = 0.5f ;
			spr->u0 = 0.0f ;	/* forced */
			spr->u0 = 0.0f ;
			spr->v0 = 0.0f ;	/* forced */
			spr->v0 = 0.5f ;
			if( 0 ) spr->y += blink_cnt / 32 * 0.5f + 1.0f ;	/* forced */
			if( 0 ) blink_cnt += blink_cnt / 32 ;	/* forced */
			spr->u1 = spr->u0 + spr->sx ;
			spr->v1 = spr->v0 + spr->sy ;
			spr->ang = 0 ;
			spr->alpha = 1.0f ;
			spr->trans = NLSPR_TRNSL ;
			spr->attr = NLSPR_CENTER ;
			if( blink_cnt / 32 & 1 ) nlSprPut( spr ) ;
		}
		else if( !any ) {
			spr->tex = TEX_START ;
			spr->x = 320.0f ;
			spr->y = ATTRACT_Y() ;
			spr->z = 0.05f ;
			spr->sx = 1.0f ;
			spr->sy = 0.5f ;
			spr->u0 = 0.0f ;	/* forced */
			spr->u0 = 0.0f ;
			spr->v0 = 0.0f ;
			spr->u1 = spr->u0 + spr->sx ;
			spr->v1 = spr->v0 + spr->sy ;
			spr->ang = 0 ;
			spr->alpha = 1.0f ;
			spr->trans = NLSPR_TRNSL ;
			spr->attr = NLSPR_CENTER ;
			if( blink_cnt / 32 & 1 ) nlSprPut( spr ) ;
		}
		else {
			/* "INSERT", "MORE" and "COIN(S)" */
			spr->tex = TEX_START ;
			spr->x = 320.0f ;
			spr->x = 142.0f ;
			spr->y = ATTRACT_Y() ;
			spr->z = 0.05f ;
			spr->sx = 1.0f ;
			spr->sx = 0.484375f ;
			spr->sy = 0.5f ;
			spr->u0 = 0.0f ;
			spr->v0 = 0.0f ;
			spr->u1 = spr->u0 + spr->sx ;
			spr->v1 = spr->v0 + spr->sy ;
			spr->ang = 0 ;
			spr->alpha = 1.0f ;
			spr->trans = NLSPR_TRNSL ;
			spr->attr = NLSPR_LEFT ;
			if( blink_cnt / 32 & 1 ) nlSprPut( spr ) ;
			spr->tex = TEX_MORE ;
			spr->x = 270.0f ;
			spr->sx = 0.71875f ;
			spr->sy = 1.0f ;
			spr->u0 = 0.0f ;
			spr->v0 = 0.0f ;
			spr->u1 = spr->u0 + spr->sx ;
			spr->v1 = spr->v0 + spr->sy ;
			if( blink_cnt / 32 & 1 ) nlSprPut( spr ) ;
			spr->x = 362.0f ;
			spr->tex = TEX_START ;
			spr->sx = 0.515625f ;
			spr->sy = 0.5f ;
			spr->u0 = 0.484375f ;
			spr->v0 = 0.0f ;
			spr->u1 = spr->u0 + spr->sx ;
			spr->v1 = spr->v0 + spr->sy ;
			if( blink_cnt / 32 & 1 ) nlSprPut( spr ) ;
		}
		blink_cnt += nl_vwait_count ;
	}
}

/* the attract mode's titles from their start */
#pragma inline( title_top_set )
static void title_top_set( void )
{
	title_cnt = 0 ;
	title_scene = -1 ;
	PAL_LOAD( PALNO_GLINT, pal_glint ) ;
	return ;
}

/* what each state of the game shows */
static void hud_draw( HUD_WORK *p )
{
	if( p->state != game_state ) {
		switch( game_state ) {
		case GS_ATTRACT :
			title_top_set() ;
			break ;
		case GS_PLAY :
		case GS_RECORD :
			hud_game_init( p ) ;
			break ;
		case GS_ENTRY :
			staff_init( p ) ;
			break ;
		}
	}
	switch( game_state ) {
	case GS_ATTRACT :
		title_draw( p ) ;
		break ;
	case GS_PLAY :
	case GS_RECORD :
		hud_game_draw( p ) ;
		break ;
	case GS_ENTRY :
		hud_game_draw( p ) ;
		staff_draw( p ) ;
		break ;
	}
	if( p->anim && !conte_on ) spr_anim_init() ;
	if( conte_on ) spr_anim_draw() ;
}

/* the title over the attract mode's scenes */
static void title_draw( HUD_WORK *p )
{
	NLSPR work ;
	Sint32 n ;
	NLSPR *spr ;

	spr = &work ;
	if( title_scene != attract_scene ) title_cnt = 0 ;
	switch( attract_scene ) {
	case SCENE_VIEW :
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
		spr->tex = TEX_TITLE ;
		spr->sx = 1.25f ;
		spr->sy = 1.0f ;
		spr->u0 = 0.0f ;
		spr->v0 = 0.0f ;
		spr->u1 = 1.0f ;
		spr->v1 = 1.0f ;
		spr->ang = 0 ;
		spr->alpha = 1.0f ;
		spr->trans = NLSPR_TRNSL ;
		spr->attr = NLSPR_CENTER | NLSPR_BILINEAR ;
		spr->x = 320.0f ;
		spr->y = 240.0f ;
		spr->z = 0.1f ;
		if( show_stg == STG_DEATH_VALLEY || show_stg == STG_DRAGON_HILLS ) nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
		spr->alpha = attract_time * ( 1.0f / 30.0f ) ;
		if( attract_time > 1 ) nlSprPut( spr ) ;
		spr->tex = TEX_GLOW ;
		spr->sx = 1.0f ;
		spr->z = 0.1f + 0.01f ;
		spr->attr = NLSPR_BILINEAR ;
		spr->x = 328.0f ;
		spr->y = 240.0f ;
		spr->x += 30.0f ;
		if( attract_time > 1 ) nlSprPut( spr ) ;
		spr->tex = TEX_MILLENNIUM ;
		spr->sx = 1.0f ;
		spr->z = 0.1f - 0.01f ;
		spr->y += 24.0f ;
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
		if( attract_time > 1 ) nlSprPut( spr ) ;

		spr->tex = TEX_TITLE ;
		spr->sx = 1.25f ;
		spr->sy = 1.0f ;
		spr->u0 = 0.0f ;
		spr->v0 = 0.0f ;
		spr->u1 = 1.0f ;
		spr->v1 = 1.0f ;
		spr->ang = 0 ;
		spr->trans = NLSPR_TRNSL ;
		spr->attr = NLSPR_CENTER | NLSPR_BILINEAR ;
		spr->x = 320.0f ;
		spr->y = 240.0f ;
		spr->z = 0.1f ;
		spr->alpha = attract_time * ( 1.0f / 30.0f ) ;
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
		spr->tex = TEX_TM ;
		spr->sx = 0.75f ;
		spr->sy = 0.75f ;
		spr->x = 609.0f ;
		spr->y = 260.0f ;
		if( attract_time > 1 ) nlSprPut( spr ) ;
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
		spr->tex = TEX_COPYRIGHT ;
		spr->x = 310.0f ;
		spr->y = 452.0f ;
		spr->sx = 0.75f ;
		spr->sy = 0.75f ;
		spr->x -= 16.0f ;
		if( attract_time > 1 ) nlSprPut( spr ) ;
		spr->tex = TEX_YEAR ;
		spr->x += 96.0f ;
		spr->x += 24.0f ;
		if( attract_time > 1 ) nlSprPut( spr ) ;

		spr->alpha = 1.0f ;
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
		spr->attr = NLSPR_LEFT_TOP | NLSPR_BILINEAR | NLSPR_FADE ;
		spr->x = 0.0f ;
		spr->y = 0.0f ;
		spr->z = 0.3f ;
		spr->sx = 1.25f ;
		spr->sy = 0.9375f ;
		spr->u0 = 0.0f ;
		spr->v0 = 0.0f ;
		spr->u1 = 1.0f ;
		spr->v1 = spr->sy ;
		spr->trans = NLSPR_OPAQUE ;

		spr->tex = TEX_WHITE ;
		spr->x = 0.0f ;
		spr->y = 0.0f ;
		spr->z = 0.1f ;
		spr->sx = 80.0f ;
		spr->sy = 60.0f ;
		spr->u0 = spr->v0 = 0.0f ;
		spr->u1 = spr->v1 = 1.0f ;
		spr->trans = NLSPR_TRNSL ;
		spr->attr = 0 ;
		spr->ang = 0 ;
		spr->alpha = ( 16 - title_cnt ) * ( 1.0f / 16.0f ) ;
		spr->alpha = MIN( spr->alpha, 1.0f ) ;
		spr->alpha = MAX( spr->alpha, 0.0f ) ;
		nlSprPut( spr ) ;
		break ;
	case SCENE_FIGHT :
	case SCENE_MOVIE :
		n = title_cnt - 120 ;
		n = MIN( n, 30 ) ;
		n = MAX( n, 0 ) ;
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
		spr->sy = 1.0f ;
		spr->u0 = 0.0f ;
		spr->v0 = 0.0f ;
		spr->u1 = 1.0f ;
		spr->v1 = 1.0f ;
		spr->ang = 0 ;
		spr->alpha = n * ( 1.0f / 30.0f ) ;
		spr->trans = NLSPR_TRNSL ;
		spr->tex = TEX_GLOW ;
		spr->sx = 1.0f ;
		spr->x = 364.0f ;
		spr->y = 392.0f ;
		spr->x += 30.0f ;
		spr->y += 10.0f ;
		spr->z = 0.3f + 0.0002f ;
		spr->attr = NLSPR_BILINEAR ;
		spr->tex = TEX_MILLENNIUM ;
		spr->sx = 1.0f ;
		spr->z = 0.3f + 0.0001f ;
		spr->y += 24.0f ;
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
		nlSprPut( spr ) ;
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
		break ;
	default :
		break ;
	}
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	title_scene = attract_scene ;
	title_cnt ++ ;
}

/* two counts put back by both players' first buttons while the game is held; nothing else reads or
   sets them, and nothing calls this */
void unk_0C0D9130( void )
{
	if( !game_hold || !( key[0].on & KEY_B1 ) || !( key[1].on & KEY_B1 ) ) return ;
	unk_0C20D0D4 = unk_0C20D0D8 = 0 ;
}

/* a sprite where it starts, with none of its numbers moving */
#define ANIM_RESET( p, m, on ) { \
	( p )->x = 320.0f ; \
	( p )->y = 240.0f ; \
	( p )->z = 0.3f ; \
	( p )->sx = 1.0f ; \
	( p )->sy = 1.0f ; \
	( p )->ang = 0.0f ; \
	( p )->alpha = 1.0f ; \
	( p )->attr = NLSPR_CENTER | NLSPR_BILINEAR ; \
	( p )->time = -1 ; \
	( p )->no = 0 ; \
	( p )->set = ( on ) ; \
	( m )[0].time = -1 ; \
	( m )[1].time = -1 ; \
	( m )[2].time = -1 ; \
	( m )[3].time = -1 ; \
	( m )[4].time = -1 ; \
	( m )[5].time = -1 ; \
	( m )[6].time = -1 ; \
}

/* every sprite of the scenes off */
void spr_anim_init( void )
{
	SPR_ANIM *p ;
	SPR_MOVE *m ;
	Sint32 i ;

	p = spr_anim ;
	m = spr_move[0] ;
	for( i = SPR_ANIM_MAX ; i > 0 ; i --, p ++, m += SPR_MOVE_NUM ) ANIM_RESET( p, m, 0 ) ;
}

/* moves them and draws them */
void spr_anim_draw( void )
{
	NLSPR spr ;
	SPR_ANIM *p ;
	SPR_MOVE *m, *mv ;
	SPR_TYPE *type ;
	Float *val ;
	Sint32 i, j ;

	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	p = spr_anim ;
	m = spr_move[0] ;
	for( i = SPR_ANIM_MAX ; i > 0 ; i --, p ++, m += SPR_MOVE_NUM ) {
		if( !p->set ) continue ;
		val = &p->x ;
		mv = m ;
		for( j = SPR_MOVE_NUM ; j > 0 ; j --, val ++, mv ++ ) {
			if( mv->time > 0 ) {
				mv->cnt ++ ;
				*val = mv->from + ( mv->to - mv->from ) * ( ( Float )mv->cnt / ( Float )mv->time ) ;
				if( mv->cnt >= mv->time ) mv->time = -1 ;
			}
		}
	}
	for( i = SPR_ANIM_MAX, p = spr_anim ; i > 0 ; i --, p ++ ) {
		if( p->set == 0 ) continue ;
		type = &spr_type[p->no] ;
		spr.tex = type->tex ;
		nlSetTrnslMode( BLEND_SRC_ALPHA, p->no == SPR_TITLE ? BLEND_ONE : BLEND_INV_SRC_ALPHA ) ;
		spr.x = p->x ;
		spr.y = p->y ;
		spr.z = p->z ;
		spr.sx = p->sx * type->w / type->tex_w ;
		spr.sy = p->sy * type->h / type->tex_h ;
		spr.u0 = type->u0 ;
		spr.u1 = type->u1 ;
		spr.v0 = type->v0 ;
		spr.v1 = type->v1 ;
		spr.ang = DEG_F( p->ang ) ;
		spr.alpha = p->alpha ;
		spr.trans = NLSPR_TRNSL ;
		spr.attr = p->attr ;
		nlSprPut( &spr ) ;
		if( p->time > 0 ) {
			p->time -- ;
			if( p->time <= 0 ) p->set = 0 ;
		}
	}
}

/* shows one, with what src sets of it */
Sint32 spr_anim_set( Sint32 no, SPR_ANIM *src )
{
	SPR_ANIM *p ;
	SPR_MOVE *m ;

	if( no < 0 || no >= SPR_ANIM_MAX ) return 0 ;
	p = &spr_anim[no] ;
	m = spr_move[no] ;
	ANIM_RESET( p, m, 1 ) ;
	if( src != NULL ) {
		if( src->set & SPR_SET_X ) p->x = src->x ;
		if( src->set & SPR_SET_Y ) p->y = src->y ;
		if( src->set & SPR_SET_Z ) p->z = src->z ;
		if( src->set & SPR_SET_SX ) p->sx = src->sx ;
		if( src->set & SPR_SET_SY ) p->sy = src->sy ;
		if( src->set & SPR_SET_ANG ) p->ang = src->ang ;
		if( src->set & SPR_SET_ALPHA ) p->alpha = src->alpha ;
		if( src->set & SPR_SET_ATTR ) p->attr = src->attr ;
		if( src->set & SPR_SET_TIME ) p->time = src->time ;
		if( src->set & SPR_SET_NO ) p->no = src->no ;
	}
	return 1 ;
}

Sint32 spr_anim_end( Sint32 no )
{
	SPR_ANIM *p ;

	if( no < 0 || no >= SPR_ANIM_MAX ) return 0 ;
	p = &spr_anim[no] ;
	p->set = 0 ;
	return 1 ;
}

/* starts moving those of its numbers that to names */
Sint32 spr_anim_move( Sint32 no, SPR_TO *to )
{
	SPR_ANIM *p ;
	Float *val ;
	SPR_MOVE *m ;
	Sint32 i ;
	Uint32 bit ;

	if( no < 0 || no >= SPR_ANIM_MAX ) return 0 ;
	if( to != NULL ) {
		p = &spr_anim[no] ;
		m = spr_move[no] ;
		val = &p->x ;
		for( i = 0 ; i < SPR_MOVE_NUM ; i ++, m ++, val ++ ) {
			bit = 1 << i ;
			if( bit & to->set ) {
				m->time = to->time ;
				m->cnt = 0 ;
				m->to = to->to ;
				m->from = *val ;
			}
		}
		return 1 ;
	}
}

Sint32 spr_anim_stop( Sint32 no )
{
	SPR_MOVE *m ;
	Sint32 i ;

	if( no < 0 || no >= SPR_ANIM_MAX ) return 0 ;
	m = spr_move[no] ;
	for( i = 0 ; i < SPR_MOVE_NUM ; i ++, m ++ ) {
		m->time = -1 ;
		m->cnt = 0 ;
	}
	return 1 ;
}

Sint32 hud_reset( void )
{
	CAM_DOT dot ;
	HUD_ITEM *item ;
	Sint16 *tex, *model ;
	Uint8 *on ;
	Sint32 i ;
	Uint32 j ;

	unk_0C2C5F20.no = -1 ;
	unk_0C2C5F20.unk_2 = 0 ;
	ITEM_RESET() ;
	ITEM_ON_RESET() ;
	dot.x = 320 ;
	dot.y = 240 ;
	camera_scroll_set( camera_no(), &dot ) ;
	camera_scale_set( camera_no(), 1.0f ) ;
	return 1 ;
}

/* left empty, like the ones at the end of the file */
Sint32 unk_0C0D9868( void )
{
	return 1 ;
}

Sint32 unk_0C0D986C( void )
{
	return 1 ;
}

Sint32 unk_0C0D9870( void )
{
	return 1 ;
}

/* the time shown is kept with a replay */
static void replay_time_set( void )
{
	Sint32 step ;
	Sint32 tm ;

	if( game_state != GS_PLAY ) return ;
	step = fight_stat ;
	if( step == FS_START || step == FS_PLAY || step == FS_END ) {
		tm = round_num << 24 ;
		tm |= time_no << 16 ;
		tm |= time_left << 8 ;
		tm |= time_frac ;
		replay_to->clock = tm ;
	}
}

/* half of what the camera sees from top to bottom */
#define ANGLE_VIEW		0x1000

/* the matrix that puts a model of one unit where a box of the screen is */
void box_mtx_set( HUD_BOX *p )
{
	Float x, y ;
	Float z, w, rate, asp ;

	x = p->x - 320.0f ;
	y = 240.0f - p->y ;
	z = p->z < 0.0f ? -p->z : p->z ;
	rate = nlTan( ANGLE_VIEW ) ;
	asp = 4.0f / 3.0f ;
	w = z * rate * asp * p->w * ( 1.0f / 320.0f ) ;
	mtx_load_d( &view_mtx ) ;
	nlTranslate( x * z * rate * asp * ( 1.0f / 320.0f ), y * z * rate * ( 1.0f / 240.0f ), p->z ) ;
	nlScale( w, z * rate * p->h * ( 1.0f / 240.0f ), 1.0f ) ;
	if( w > 1.0f ) nlSetScaleFactor( w ) ;
}

/* the model that is copied for each piece of the board, and where the copies go */
#define BOARD_MODEL		91
#define BOARD_MEM		( ( Sint32 * )0x0CA18000 )
#define FIX_MODEL		( ( MODEL_FILE * )0x0CA10000 )

#define TSP_FOG			0x00C00000	/* a strip's fog, */
#define TSP_FOG_NONE	0x00800000	/* or none */

/* the head of a strip's vertices */
typedef struct STRIP_RUN {
	Uint32	kind;			/* RUN_ */
	Sint32	num;
} STRIP_RUN;

/* makes the board's pieces from one model, each with a texture of its own, put on upside down.
   The count passed in is not used: the file's own is read into it. */
Sint32 fix_obj_make( Sint32 obj_num )
{
	Sint32 i, j, n ;
	Sint32 tex_num, len, tex ;
	Sint32 **obj ;
	Sint32 *model, *src, *dst ;
	STG_STRIP *strip ;
	NLthd *thd, *base ;

	obj_num = FIX_MODEL->obj_num ;
	len = STRIP_HEAD ;
	tex_num = FIX_MODEL->tex_num ;
	model = fix_obj[BOARD_MODEL] ;
	obj = &fix_obj[obj_num] ;
	dst = BOARD_MEM ;
	for( i = 0 ; i < ITEM_NUM ; i = i + 1, obj ++ ) {
		*obj = dst ;
		src = model ;
		for( j = 0 ; j < OBJ_HEAD ; j ++ ) *dst ++ = *src ++ ;
		tex = i + tex_num ;
		while( *src != 0 ) {
			if( *src < 0 ) {
				strip = ( STG_STRIP * )dst ;
				for( n = len ; n > 0 ; n -- ) *dst ++ = *src ++ ;
				strip->tex_no = tex ;
				strip->shade = STRIP_SHADE_FLAT ;
				strip->ambient = 1.0f ;
				n = ( strip->tsp & ~TSP_FOG ) | TSP_FOG_NONE ;
				strip->tsp = n ;
			}
			else {
				if( ( ( STRIP_RUN * )src )->kind & RUN_TRI ) n = ( ( STRIP_RUN * )src )->num * 3 ;
				else n = ( ( STRIP_RUN * )src )->num ;
				*dst ++ = *src ++ ;
				*dst ++ = *src ++ ;
				for( j = n ; j > 0 ; j -- ) {
					if( *src & VTX_WHOLE ) {
						*dst ++ = *src ++ ;
						*dst ++ = *src ++ ;
						*dst ++ = *src ++ ;
						*dst ++ = *src ++ ;
						*dst ++ = *src ++ ;
						*dst ++ = *src ++ ;
						*dst ++ = *src ++ ;
						*STRIP_F( dst ) = 0.0f - *STRIP_F( src ) ;	/* v, */
						src ++ ;
						*dst |= 1 ;					/* its lowest bit set */
						dst ++ ;
					}
					else {
						*dst ++ = *src ++ ;
						*dst ++ = *src ++ ;
					}
				}
			}
		}
		*dst ++ = *src ++ ;
		*dst ++ = *src ;
	}

	base = fix_thd + 1 ;
	thd = fix_thd + tex_num ;
	for( i = 0 ; i < ITEM_NUM ; i ++, thd ++ ) {
		thd->width = base->width ;
		thd->height = base->height ;
		thd->type = base->type ;
		thd->address = ( i + 1 ) * 0x80 + base->address ;
		thd->globl_index = 0 ;
	}
	return 1 ;
}

Sint32 hud_item_init( Sint32 a )
{
	HUD_ITEM *item ;
	Sint16 *tex, *model ;
	Uint8 *on ;
	Sint32 i ;
	Uint32 j ;

	unk_0C2C5F38 = 0 ;
	ITEM_RESET() ;
	ITEM_ON_RESET() ;
	return 1 ;
}

Sint32 unk_0C0D9C46( Sint32 a )
{
	return 1 ;
}

Sint32 unk_0C0D9C4A( Sint32 a )
{
	return 1 ;
}

/* empty, and nothing calls it */
void hud_dummy( void )
{
}
