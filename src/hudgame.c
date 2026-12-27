/* What a fight shows over the picture: the life, the time, the wins and the messages. */

#include "types.h"
#include "chr_id.h"
#include "nlspr.h"
#include "sega.h"
#include "gamenow.h"
#include "announce.h"
#include "select.h"
#include "continue.h"
#include "player.h"
#include "matrix.h"
#include "modelobj.h"
#include "camera.h"
#include "judge.h"
#include "fight.h"
#include "conte.h"
#include "stg.h"
#include "hud.h"
#include "font.h"
#include "plwork.h"
#include "screen.h"
#include "team.h"

#define LIFE_MAX		2		/* a side's bars: its characters */
#define MSG_ROW_MAX	9
#define SPR_ROW_MAX		18
#define SCORE_MAX		10		/* its digits */
#define POINT_MAX		8
#define BREAK_MAX		( sizeof( break_pos ) / sizeof( break_pos[0] ) )	/* 91 */
#define BREAK_STEP		( BREAK_MAX / 15 )		/* those that come off in a frame */
#define ALWAYS			0x40000000

/* the messages, as msg_row has them */
enum {
	ROW_FREE,
	ROW_COMBO,
	ROW_HIT,
	ROW_GRIP = 4,
	ROW_STUN,
	ROW_NEAR,
	ROW_HOLD = 8
};

#define MSG_TIME		64
#define MSG_END			8		/* it folds up in its last frames */

/* a message's sprite, and its height as it opens and folds up */
#define MSG_SPR_INIT( spr ) { \
	( spr )->tex = 0 ; \
	( spr )->z = 0.11f ; \
	( spr )->ang = 0 ; \
	( spr )->alpha = 1.0f ; \
	( spr )->trans = NLSPR_TRNSL ; \
	( spr )->attr = NLSPR_LEFT_BOTTOM | NLSPR_BILINEAR ; \
}
#define MSG_RATE( t )	( ( t ) >= MSG_END ? 1.0f : ( t ) * ( 1.0f / MSG_END ) )
#define MSG_Y( spr, no ) { \
	( spr )->y = ( no ) * 32 + 108 ; \
	( spr )->y += 15.0f ; \
	( spr )->y -= ( 1.0f - rate ) * 13.5f ; \
}

/* a piece of a texture, at its own size */
#define UV_SET( spr, uv ) { \
	( spr )->u0 = ( uv )->u ; \
	( spr )->v0 = ( uv )->v ; \
	( spr )->u1 = ( uv )->u + ( uv )->w ; \
	( spr )->v1 = ( uv )->v + ( uv )->h ; \
	( spr )->sx = ( uv )->w ; \
	( spr )->sy = ( uv )->h ; \
}

/* a piece of the messages' texture */
#define MSG_PUT( spr, no ) { \
	uv = &msg_uv[no] ; \
	( spr )->u0 = uv->u ; \
	( spr )->v0 = uv->v ; \
	( spr )->u1 = uv->u + uv->w ; \
	( spr )->v1 = uv->v + uv->h ; \
	( spr )->sx = uv->w ; \
	( spr )->sy = uv->h ; \
	( spr )->sy *= rate ; \
	nlSprPut( spr ) ; \
}
#define MSG_PUT_UV( spr, uv ) { \
	( spr )->u0 = ( uv )->u ; \
	( spr )->v0 = ( uv )->v ; \
	( spr )->u1 = ( uv )->u + ( uv )->w ; \
	( spr )->v1 = ( uv )->v + ( uv )->h ; \
	( spr )->sx = ( uv )->w ; \
	( spr )->sy = ( uv )->h ; \
	( spr )->sy *= rate ; \
	nlSprPut( spr ) ; \
}

/* what a life bar is doing (LIFE_BAR's state) */
#define LB_START		0
#define LB_STAY			1
#define LB_WAIT			2		/* before a tag team's come in */
#define LB_STOP			3		/* in, and still one over the other */
#define LB_IN			4
#define LB_SLIDE		5
#define LB_PART			6		/* the partner's goes behind */
#define LB_TAG			7		/* the two change places */
#define LB_BREAK		8		/* the same, as one is beaten */

/* where a life bar is */
typedef struct LIFE_BAR {
	Float	x, y;			/* 00 */
	Sint8	state;			/* 08 */
	Uint8	who;			/* 09 */
	Sint16	cnt;			/* 0a */
} LIFE_BAR;

/* the part of the life a stun has taken */
typedef struct STUN_BAR {
	Sint16	x, w;			/* 0 */
	Sint16	old;			/* 4 */
	Sint16	cnt;			/* 6 */
} STUN_BAR;

typedef struct MSG_ROW {
	Sint32	no[MSG_ROW_MAX];
} MSG_ROW;

/* the words across the middle: READY, K.O. and the rest */
typedef struct ANNOUNCE {
	Sint32	no;				/* 0: which (ANNOUNCE_) */
	Sint32	time;			/* 4: the frames it has left */
	Sint32	cnt;			/* 8: and those it has been up */
	Sint32	unk_C;			/* not read */
} ANNOUNCE;

/* the points a blow made, going up from where it landed */
typedef struct POINT {
	Sint16	kind;			/* 00 */
	Sint16	time;			/* 02: -1 for one not in use */
	Sint32	num;			/* 04 */
	VECTOR	pos;			/* 08 */
	VECTOR	add;			/* 14 */
} POINT;

/* the wins in a row: a row of marks, and "12 WINS" */
typedef struct WIN_ROW {
	Sint32	num;				/* 0 */
	NLSPR	spr[SPR_ROW_MAX];	/* 4 */
} WIN_ROW;

/* a corner of a piece of a texture */
typedef struct UV {
	Float	u, v;
} UV;

/* the time since the first match */
typedef struct CLOCK {
	Sint32	on;				/* 0 */
	NLSPR	spr[8];			/* 4 */
} CLOCK;

/* the score */
typedef struct SCORE {
	Sint32	on;					/* 0 */
	NLSPR	spr[SCORE_MAX + 2];	/* 4: its digits, then whose it is */
} SCORE;

typedef struct CHANCE {
	Sint32	cnt;			/* 0 */
	Sint32	on;				/* 4 */
} CHANCE;

typedef struct STAGE_NO {
	Sint32	on;				/* 0 */
	NLSPR	spr[3];			/* 4 */
} STAGE_NO;

/* a piece of a life bar that breaks */
typedef struct BREAK_PART {
	VECTOR	pos;			/* 00 */
	Sint32	rx, ry;			/* 0c */
	VECTOR	add;			/* 14 */
	Sint32	add_rx, add_ry;	/* 20 */
} BREAK_PART;

/* where a piece starts, and its model */
typedef struct BREAK_POS {
	Float	x, y;			/* 0 */
	Sint32	no;				/* 8 */
} BREAK_POS;

/* a message at a side, in one of the rows under its life */
typedef struct MSG {
	Sint32	row;			/* 0 */
	Sint32	time;			/* 4: the frames it has left */
} MSG;

/* and one of several kinds */
typedef struct MSG_KIND {
	Sint32	kind;			/* 0 */
	Sint32	row;			/* 4 */
	Sint32	time;			/* 8 */
} MSG_KIND;

/* the hits of a combo */
typedef struct MSG_COMBO {
	Sint32	num;			/* 0 */
	Sint32	on;				/* 4: it goes on */
	Sint32	row;			/* 8 */
	Sint32	time;			/* c */
} MSG_COMBO;

/* the marks of the rounds won */
typedef struct WIN_MARK {
	Sint32	need;			/* 0: how many win the match */
	Sint32	win;			/* 4: those shown as won */
	Sint32	now;			/* 8: and the last, which blinks */
	Sint32	cnt;			/* c */
} WIN_MARK;

/* in 256ths of a texture */
#define PIX( n )	( ( n ) / 256.0f )

/* the names by the life bars, by character: where each is, and its width */
Float bar_name_u[] = {
	PIX( 0 ), PIX( 128 ), PIX( 0 ), PIX( 78 ), PIX( 0 ), PIX( 96 ),
	PIX( 152 ), PIX( 0 ), PIX( 0 ), PIX( 142 ), PIX( 76 ), PIX( 76 ),
	PIX( 0 ), PIX( 0 ), PIX( 76 ), PIX( 76 ), PIX( 76 ), PIX( 0 ),
	PIX( 76 ), PIX( 76 ), PIX( 76 ), PIX( 76 ), PIX( 76 ), PIX( 76 )
} ;
Float bar_name_v[] = {
	PIX( 88 ), PIX( 22 ), PIX( 66 ), PIX( 88 ), PIX( 44 ), PIX( 0 ),
	PIX( 44 ), PIX( 110 ), PIX( 132 ), PIX( 66 ), PIX( 132 ), PIX( 132 ),
	PIX( 22 ), PIX( 0 ), PIX( 132 ), PIX( 132 ), PIX( 132 ), PIX( 220 ),
	PIX( 132 ), PIX( 132 ), PIX( 132 ), PIX( 132 ), PIX( 132 ), PIX( 132 )
} ;
Float bar_name_w[] = {
	PIX( 78 ), PIX( 66 ), PIX( 142 ), PIX( 46 ), PIX( 152 ), PIX( 102 ),
	PIX( 104 ), PIX( 116 ), PIX( 76 ), PIX( 78 ), PIX( 58 ), PIX( 58 ),
	PIX( 128 ), PIX( 96 ), PIX( 58 ), PIX( 58 ), PIX( 58 ), PIX( 76 ),
	PIX( 58 ), PIX( 58 ), PIX( 58 ), PIX( 58 ), PIX( 58 ), PIX( 58 )
} ;

/* and the faces */
Float face_uv[CHR_MAX][2] = {
	{ PIX( 128 ), PIX( 0 ) },	/* ZACK */
	{ PIX( 48 ), PIX( 0 ) },	/* TINA */
	{ PIX( 80 ), PIX( 0 ) },	/* JANNLEE */
	{ PIX( 144 ), PIX( 0 ) },	/* EIN */
	{ PIX( 64 ), PIX( 0 ) },	/* HAYABUSA */
	{ PIX( 16 ), PIX( 0 ) },	/* KASUMI */
	{ PIX( 112 ), PIX( 0 ) },	/* GENFU */
	{ PIX( 160 ), PIX( 0 ) },	/* HELENA */
	{ PIX( 192 ), PIX( 0 ) },	/* LEON */
	{ PIX( 96 ), PIX( 0 ) },	/* BASS */
	{ PIX( 208 ), PIX( 0 ) },	/* MAM */
	{ PIX( 144 ), PIX( 0 ) },	/* RAIDOU */
	{ PIX( 32 ), PIX( 0 ) },	/* LEIFANG */
	{ PIX( 0 ), PIX( 0 ) },	/* AYANE */
	{ PIX( 96 ), PIX( 0 ) },	/* WAKABASS */
	{ PIX( 32 ), PIX( 0 ) },	/* INDIA */
	{ PIX( 32 ), PIX( 0 ) },	/* ROLAND */
	{ PIX( 176 ), PIX( 0 ) },	/* BANKOTSUBOU */
	{ PIX( 48 ), PIX( 0 ) },	/* COTINA */
	{ PIX( 144 ), PIX( 0 ) },	/* BERSERK */
	{ PIX( 144 ), PIX( 0 ) },	/* RIVAL */
	{ PIX( 176 ), PIX( 0 ) },	/* GENRA */
	{ PIX( 176 ), PIX( 0 ) }	/* BOSS */
} ;

/* the marks of a survival's wins, by character: its own three, and one they all share */
static UV zack_mark[] = { { PIX( 157 ), PIX( 69 ) }, { PIX( 183 ), PIX( 69 ) }, { PIX( 209 ), PIX( 69 ) }, { PIX( 79 ), PIX( 137 ) } } ;
static UV tina_mark[] = { { PIX( 1 ), PIX( 35 ) }, { PIX( 27 ), PIX( 35 ) }, { PIX( 53 ), PIX( 35 ) }, { PIX( 79 ), PIX( 137 ) } } ;
static UV jannlee_mark[] = { { PIX( 157 ), PIX( 35 ) }, { PIX( 183 ), PIX( 35 ) }, { PIX( 209 ), PIX( 35 ) }, { PIX( 79 ), PIX( 137 ) } } ;
static UV ein_mark[] = { { PIX( 79 ), PIX( 103 ) }, { PIX( 105 ), PIX( 103 ) }, { PIX( 131 ), PIX( 103 ) }, { PIX( 79 ), PIX( 137 ) } } ;
static UV hayabusa_mark[] = { { PIX( 79 ), PIX( 35 ) }, { PIX( 105 ), PIX( 35 ) }, { PIX( 131 ), PIX( 35 ) }, { PIX( 79 ), PIX( 137 ) } } ;
static UV kasumi_mark[] = { { PIX( 79 ), PIX( 1 ) }, { PIX( 105 ), PIX( 1 ) }, { PIX( 0 ), PIX( 222 ) }, { PIX( 79 ), PIX( 137 ) } } ;
static UV genfu_mark[] = { { PIX( 79 ), PIX( 69 ) }, { PIX( 105 ), PIX( 69 ) }, { PIX( 131 ), PIX( 69 ) }, { PIX( 79 ), PIX( 137 ) } } ;
static UV helena_mark[] = { { PIX( 1 ), PIX( 103 ) }, { PIX( 27 ), PIX( 103 ) }, { PIX( 53 ), PIX( 103 ) }, { PIX( 79 ), PIX( 137 ) } } ;
static UV leon_mark[] = { { PIX( 1 ), PIX( 137 ) }, { PIX( 27 ), PIX( 137 ) }, { PIX( 53 ), PIX( 137 ) }, { PIX( 79 ), PIX( 137 ) } } ;
static UV bass_mark[] = { { PIX( 1 ), PIX( 69 ) }, { PIX( 27 ), PIX( 69 ) }, { PIX( 53 ), PIX( 69 ) }, { PIX( 79 ), PIX( 137 ) } } ;
static UV leifang_mark[] = { { PIX( 157 ), PIX( 1 ) }, { PIX( 183 ), PIX( 1 ) }, { PIX( 209 ), PIX( 1 ) }, { PIX( 79 ), PIX( 137 ) } } ;
static UV ayane_mark[] = { { PIX( 1 ), PIX( 1 ) }, { PIX( 27 ), PIX( 1 ) }, { PIX( 53 ), PIX( 1 ) }, { PIX( 79 ), PIX( 137 ) } } ;
static UV bankotsubou_mark[] = { { PIX( 157 ), PIX( 103 ) }, { PIX( 183 ), PIX( 103 ) }, { PIX( 209 ), PIX( 103 ) }, { PIX( 79 ), PIX( 137 ) } } ;

UV *row_mark_uv[] = {
	zack_mark, tina_mark, jannlee_mark, ein_mark,
	hayabusa_mark, kasumi_mark, genfu_mark, helena_mark,
	leon_mark, bass_mark, helena_mark, ein_mark,
	leifang_mark, ayane_mark, bass_mark, leifang_mark,
	leon_mark, bankotsubou_mark, tina_mark, ein_mark,
	ein_mark, genfu_mark, bankotsubou_mark, genfu_mark,
	0
} ;

static LIFE_BAR life_bar[PL_MAX][LIFE_MAX] ;
static NLSPR name_spr ;
static NLSPR life_spr ;
static NLSPR face_spr ;
static STUN_BAR stun_bar[PL_MAX] ;
/* plmain.c's, taken as 16 bits here: life_disp needs it so */
extern Uint16 stun_damage_get( Sint32 pl ) ;
extern Uint16 stun_max_get( Sint32 pl ) ;
extern Uint16 stun_life_get( Sint32 pl ) ;
static Sint8 try_num[PL_MAX] ;
static NLSPR time_spr ;
static MSG_COMBO combo_msg[PL_MAX] ;
static MSG near_msg[PL_MAX] ;
static MSG stun_msg[PL_MAX] ;
static MSG_KIND hit_msg[PL_MAX] ;
static MSG_KIND grip_msg[PL_MAX] ;
static MSG hold_msg[PL_MAX] ;

/* a round's numbers from the start */
#define ROUND_RESET() { \
	row_clear() ; \
	win_row_init() ; \
	announce_clear() ; \
	time_init() ; \
	win_mark_init() ; \
	for( i = 0, cm = combo_msg ; i < PL_MAX ; i ++, cm ++ ) { \
		cm->num = 0 ; \
		cm->on = 0 ; \
		cm->row = 0 ; \
		cm->time = 0 ; \
	} \
	for( i = 0, mk = hit_msg ; i < PL_MAX ; i ++, mk ++ ) { \
		mk->kind = 0 ; \
		mk->row = 0 ; \
		mk->time = 0 ; \
	} \
	for( i = 0, m = near_msg ; i < PL_MAX ; i ++, m ++ ) { \
		m->row = 0 ; \
		m->time = 0 ; \
	} \
	for( i = 0, m = stun_msg ; i < PL_MAX ; i ++, m ++ ) { \
		m->row = 0 ; \
		m->time = 0 ; \
	} \
	for( i = 0, mk = grip_msg ; i < PL_MAX ; i ++, mk ++ ) { \
		mk->kind = 0 ; \
		mk->row = 0 ; \
		mk->time = 0 ; \
	} \
	for( i = 0, m = hold_msg ; i < PL_MAX ; i ++, m ++ ) { \
		m->row = 0 ; \
		m->time = 0 ; \
	} \
	for( i = 8, t = point ; i > 0 ; i --, t ++ ) t->time = -1 ; \
	chance.on = chance.cnt = 0 ; \
	bar_break_init() ; \
}

static WIN_MARK win_mark[PL_MAX] ;
static NLSPR win_off_spr ;
static NLSPR win_on_spr ;
static WIN_ROW win_row_spr ;
static CLOCK clock ;
static SCORE score ;
static POINT point[POINT_MAX] ;
static CHANCE chance ;
static STAGE_NO stage_no ;
static ANNOUNCE announce ;
static MSG_ROW msg_row[PL_MAX] ;		/* which message is in each row (ROW_) */
#pragma aligndata8( break_mtx_1p, break_mtx_2p )
static MATRIX break_mtx_1p ;
static MATRIX break_mtx_2p ;

/* a side's life bar as it breaks */
typedef struct BAR_BREAK {
	BREAK_PART	part[91];		/* 000 */
	MATRIX	*mtx;				/* e38 */
	Sint16	cnt;				/* e3c */
	Uint8	on;					/* e3e */
	Uint8	side;				/* e3f */
} BAR_BREAK;

static BAR_BREAK bar_break[PL_MAX] ;

void life_disp( void ) ;
void time_init( void ) ;
void time_disp( void ) ;
Sint32 msg_row_get( Sint32 pl, Sint32 no ) ;
void combo_msg_disp( void ) ;
void near_msg_disp( void ) ;
void stun_msg_disp( void ) ;
void hit_msg_disp( void ) ;
void grip_msg_disp( void ) ;
void hold_msg_disp( void ) ;
void win_mark_init( void ) ;
void win_mark_disp( void ) ;
void win_row_init( void ) ;
void clock_init( void ) ;
void clock_disp( void ) ;
void score_init( void ) ;
void score_disp( void ) ;
void point_disp( void ) ;
void chance_disp( void ) ;
void stage_no_init( void ) ;
void announce_disp( void ) ;
Sint32 bar_break_set( Sint32 pl ) ;
Sint32 bar_break_init( void ) ;
Sint32 bar_break_disp( void ) ;
void hud_game_reset( void ) ;
void life_init( void ) ;
void try_num_set( void ) ;

#pragma inline( announce_clear )
static void announce_clear( void )
{
	ANNOUNCE *a ;

	a = &announce ;
	if( announce_no == a->no ) announce_no = result_no = ANNOUNCE_NONE ;
	a->no = ANNOUNCE_NONE ;
	a->time = -1 ;
	a->cnt = 0 ;
	a->unk_C = 1 ;
	return ;
}

#pragma inline( row_clear )
static void row_clear( void )
{
	Sint32 i, j ;
	MSG_ROW *p ;
	Sint32 *q ;

	for( i = 0, p = msg_row ; i < PL_MAX ; i ++, p ++ ) {
		for( j = 0, q = p->no ; j < MSG_ROW_MAX ; j ++, q ++ ) *q = 0 ;
	}
	return ;
}

/* leaves the row a message was in */
#pragma inline( msg_row_free )
static void msg_row_free( Sint32 pl, Sint32 no )
{
	Sint32 i ;

	for( i = 0 ; i < MSG_ROW_MAX ; i ++ ) {
		if( no == msg_row[pl].no[i] ) msg_row[pl].no[i] = ROW_FREE ;
	}
	return ;
}

#pragma inline( near_end )
static void near_end( Uint8 pl )
{
	MSG *m = &near_msg[pl ^ 1] ;

	if( m->time > MSG_END ) if( m->time != MSG_TIME ) m->time = MSG_END ;
}

#pragma inline( stun_end )
static void stun_end( Uint8 pl )
{
	MSG *m = &stun_msg[pl ^ 1] ;

	if( m->time > MSG_END ) if( m->time != MSG_TIME ) m->time = MSG_END ;
}

#pragma inline( hit_end )
static void hit_end( Uint8 pl )
{
	MSG_KIND *m = &hit_msg[pl ^ 1] ;

	if( m->time > MSG_END ) if( m->time != MSG_TIME ) m->time = MSG_END ;
}

#pragma inline( hold_end )
static void hold_end( Uint8 pl )
{
	MSG *m = &hold_msg[pl] ;

	if( m->time > MSG_END ) if( m->time != MSG_TIME ) m->time = MSG_END ;
}

#pragma inline( msg_cut )
static void msg_cut( Uint8 pl )
{
	near_end( pl ) ;
	stun_end( pl ) ;
	hit_end( pl ) ;
	hold_end( pl ) ;
}

/* the row of wins, made again when a survival's round is over */
#pragma inline( win_row_disp )
static void win_row_disp( void )
{
	Sint32 i ;
	NLSPR *spr ;
	WIN_ROW *w = &win_row_spr ;

	if( fight_stat == FS_END ) {
		if( mode_sel == MODE_SURVIVAL ) {
			if( play_stat == PLAY_ONE ) win_row_init() ;
		}
	}
	spr = w->spr ;
	for( i = w->num ; i > 0 ; i --, spr ++ ) nlSprPut( spr ) ;
	return ;
}

/* the stage's number */
#pragma inline( stage_no_disp )
static void stage_no_disp( void )
{
	Sint32 i ;
	NLSPR *spr ;
	STAGE_NO *s = &stage_no ;

	if( s->on ) {
		spr = s->spr ;
		for( i = 3 ; i > 0 ; i --, spr ++ ) nlSprPut( spr ) ;
	}
	return ;
}

Sint32 hud_game_draw( HUD_WORK *p )
{
	Sint32 i, j, show ;
	MSG *m ;
	MSG_KIND *mk ;
	MSG_COMBO *cm ;
	POINT *t ;

	show = p->disp && ( !conte_hud_off || !conte_on ) ;
	if( p->anim != conte_on || ( fight_stat == FS_LOAD && p->step != fight_stat ) ) {
		hud_game_reset() ;
		try_num_set() ;
	}
	if( fight_stat == FS_START && p->step != fight_stat ) {
		ROUND_RESET() ;
		try_num_set() ;
	}
	p->on = fight_stat != FS_REPLAY && fight_stat != FS_RESULT && fight_stat != FS_LOAD ;
	p->on = !scene_on && p->on ;
	p->on = game_state != GS_ENTRY && p->on ;
	p->on = game_state != GS_RECORD && p->on ;
	p->on = cont_sel_on == 0 && p->on ;
	if( show && p->on ) {
		time_disp() ;
		life_disp() ;
		win_mark_disp() ;
		win_row_disp() ;
		stage_no_disp() ;
		clock_disp() ;
		score_disp() ;
		combo_msg_disp() ;
		hit_msg_disp() ;
		near_msg_disp() ;
		stun_msg_disp() ;
		grip_msg_disp() ;
		hold_msg_disp() ;
		point_disp() ;
		chance_disp() ;
		bar_break_disp() ;
	}
	announce_disp() ;
	return 1 ;
}

Sint32 hud_game_init( HUD_WORK *p )
{
	hud_game_reset() ;
	return 1 ;
}

void hud_game_reset( void )
{
	Sint32 i, j ;
	MSG *m ;
	MSG_KIND *mk ;
	MSG_COMBO *cm ;
	POINT *t ;

	time_init() ;
	life_init() ;
	stage_no_init() ;
	clock_init() ;
	score_init() ;
	ROUND_RESET() ;
}

void life_init( void )
{
	Sint32 i, j ;
	LIFE_BAR *b ;
	NLSPR *spr ;

	for( i = 0 ; i < PL_MAX ; i ++ ) {
		for( j = 0 ; j < LIFE_MAX ; j ++ ) {
			b = &life_bar[i][j] ;
			b->state = 0 ;
			if( i == 0 ) b->x = j * 4 + 6 ;
			else b->x = 370.0f - j * 4 ;
			b->y = 28 - j * 8 ;
			b->cnt = 0 ;
		}
		stun_bar[i].old = 0 ;
		stun_bar[i].w = 0 ;
		stun_bar[i].x = 0 ;
		stun_bar[i].cnt = 0 ;
	}
	spr = &life_spr ;
	spr->sy = 1.0f ;
	spr->u0 = 0.0f ;
	spr->v0 = 0.0f ;
	spr->u1 = 1.0f ;
	spr->v1 = 1.0f ;
	spr->ang = 0 ;
	spr->alpha = 1.0f ;
	spr->trans = NLSPR_TRNSL ;
	spr = &name_spr ;
	spr->tex = 3 ;
	spr->sy = 0.0859375f ;
	spr->ang = 0 ;
	spr->alpha = 1.0f ;
	spr->trans = NLSPR_TRNSL ;
	spr->attr = NLSPR_LEFT_TOP ;
	spr = &face_spr ;
	spr->sx = spr->sy = 1.0f ;
	spr->u0 = spr->v0 = 0.0f ;
	spr->u1 = spr->v1 = 1.0f ;
	spr->ang = 0 ;
	spr->alpha = 1.0f ;
	spr->trans = NLSPR_TRNSL ;
}

void try_num_set( void )
{
	Sint32 i ;

	for( i = 0 ; i < PL_MAX ; i ++ ) {
		try_num[i] = pl_info[i].entry == 1 ? ( Sint8 )story_life[i] : 0 ;
		try_num[i] = try_num[i] > 9 ? 9 : try_num[i] ;
		try_num[i] = try_num[i] < 0 ? 0 : try_num[i] ;
	}
	if( pl_info[0].entry == pl_info[1].entry ) try_num[0] = try_num[1] = 0 ;
}

#define LIFE_LEN		260.0f		/* a full bar, in dots */
#define LIFE_OUT		-999.0f		/* x of a bar that isn't shown */

/* The life bars. A tag side has two, the partner's behind, and they change places at a tag. */
void life_disp( void )
{
	LIFE_BAR *b ;
	STUN_BAR *st ;
	PL_INFO *pl ;
	NLSPR *spr ;
	Float x, y, z, fade, len, scale, u, *uv ;
	Sint32 i, j, cnt, life, chr, lit ;

	for( j = mode_sel == MODE_TAG ? 1 : 0 ; j >= 0 ; j -- ) {
		for( pl = &pl_info[0], i = 0 ; i < PL_MAX ; i ++, pl ++ ) {
			b = &life_bar[i][j] ;
			if( mode_sel == MODE_TAG ) if( j == 0 ) if( b->state && b->who != pl->slot ) {
				b[0].who = pl->slot ;
				b[0].state = LB_TAG ;
				b[1].state = LB_TAG ;
				b[0].cnt = 8 ;
				b[1].cnt = 8 ;
				if( pl->life <= 0 || tag_life[i][PARTNER_NO( pl->slot )] <= 0 ) {
					b[1].state = b[0].state = LB_BREAK ;
					b[1].cnt = b[0].cnt = 24 ;
					bar_break_set( i ) ;
				}
			}
			if( game_hold == 0 ) cnt = b->cnt - 1 ;
			else cnt = b->cnt ;
			lit = 0 ;
			fade = j == 0 ? 0.0f : 1.0f ;
			switch( b->state ) {
			case LB_START :
				if( mode_sel == MODE_TAG ) {
					b->state = LB_WAIT ;
					cnt = j * 13 + i * 5 + 2 ;
					x = LIFE_OUT ;
				}
				else {
					b->state = LB_STAY ;
					cnt = 0 ;
					x = b->x ;
					y = b->y ;
				}
				b->who = pl->slot ;
				break ;
			case LB_WAIT :
				if( cnt <= 0 ) {
					b->state = LB_IN ;
					cnt = 16 ;
				}
				x = LIFE_OUT ;
				break ;
			case LB_STOP :
				if( cnt <= 0 ) {
					b->state = LB_PART ;
					cnt = 32 ;
				}
				x = b->x ;
				y = j * 24 + 16 ;
				break ;
			case LB_IN :
				if( cnt <= 0 ) {
					b->state = LB_STOP ;
					cnt = 30 - i * 5 - j * 13 ;
				}
				x = i == 0 ? b->x - cnt * 26.0f : b->x + cnt * 26.0f ;
				y = j * 24 + 16 ;
				break ;
			case LB_SLIDE :
				if( cnt <= 0 ) {
					b->state = LB_STAY ;
					cnt = 0 ;
				}
				if( i == 0 ) x = b->x - cnt * 26.0f ;
				else x = b->x + cnt * 26.0f ;
				y = b->y ;
				break ;
			case LB_PART :
				if( cnt <= 0 ) {
					b->state = LB_STAY ;
					cnt = 0 ;
				}
				if( j == 0 ) {
					if( i == 0 ) x = b->x + cnt / 8 ;
					else x = b->x - cnt / 8 ;
					y = b->y + fsca_sin( cnt << 11 ) * 12.0f ;
				}
				else {
					if( i == 0 ) x = b->x - cnt / 8 ;
					else x = b->x + cnt / 8 ;
					y = b->y - fsca_sin( cnt << 11 ) * 12.0f ;
				}
				lit = 0 ;
				break ;
			case LB_TAG :
				if( cnt <= 0 ) {
					b->state = LB_STAY ;
					cnt = 0 ;
				}
				if( j == 0 ) {
					if( i == 0 ) x = b->x + cnt / 2 ;
					else x = b->x - cnt / 2 ;
					y = b->y + fsca_sin( cnt << 12 ) * 20.0f ;
					fade = cnt * 0.125f ;
				}
				else {
					if( i == 0 ) x = b->x - cnt / 2 ;
					else x = b->x + cnt / 2 ;
					y = b->y - fsca_sin( cnt << 12 ) * 20.0f ;
					fade = 1.0f - cnt * 0.125f ;
				}
				break ;
			case LB_BREAK :
				if( cnt <= 0 ) {
					b->state = LB_STAY ;
					cnt = 0 ;
				}
				if( j == 1 ) {
					NLSPR w ;

					w.tex = 0x1A6 ;
					w.z = 0.075f ;
					w.u0 = w.v0 = 0.0f ;
					w.v1 = 1.0f ;
					w.u1 = 1.0f ;
					w.ang = 0 ;
					w.trans = NLSPR_TRNSL ;
					w.attr = 0 ;
					x = b->x ;
					y = b->y ;
					if( cnt <= 16 ) x = LIFE_OUT ;
					if( cnt > 8 ) {
						w.y = 46.0f ;
						if( i == 0 ) {
							w.x = 74.0f ;
							w.attr = NLSPR_LEFT ;
						}
						else {
							w.x = 566.0f ;
							w.attr = NLSPR_RIGHT ;
						}
						w.sy = 1.375f ;
						w.sx = 10.0f ;
						if( cnt > 16 ) {
							w.alpha = ( cnt - 16.0f ) * 0.125f ;
							w.alpha = 1.0f - w.alpha ;
						}
						else {
							w.alpha = 1.0f ;
							w.sy *= ( cnt - 8.0f ) * 0.125f ;
							if( cnt < 4 ) w.sx *= cnt * 0.25f ;
						}
						nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
						nlSprPut( &w ) ;
						w.sx = 8.0f ;
						w.sy = 6.375f ;
						w.x = 6.0f ;
						w.y = 66.5f ;
						if( i == 0 ) w.attr = NLSPR_LEFT ;
						else {
							w.x = 640.0f - w.x ;
							w.attr = NLSPR_RIGHT ;
						}
						if( cnt > 16 ) {
							w.alpha = ( cnt - 16.0f ) * 0.125f ;
							w.alpha = 1.0f - w.alpha ;
						}
						else {
							w.alpha = 1.0f ;
							w.sy *= ( cnt - 8.0f ) * 0.125f ;
							if( cnt < 4 ) w.sx *= cnt * 0.25f ;
						}
						nlSprPut( &w ) ;
						nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
					}
				}
				else {
					if( cnt < 8 ) {
						if( i == 0 ) x = b->x + cnt / 2 ;
						else x = b->x - cnt / 2 ;
						y = b->y + fsca_sin( cnt << 12 ) * 10.0f ;
						fade = cnt * 0.125f ;
					}
					else {
						if( i == 0 ) x = b->x + 4.0f ;
						else x = b->x - 4.0f ;
						y = b->y + fsca_sin( 0x8000 ) * 10.0f ;
						fade = 1.0f ;
					}
				}
				break ;
			case LB_STAY :
			default :
				x = b->x ;
				y = b->y ;
				lit = 1 ;
				cnt = 0 ;
				if( j == 1 && tag_life[i][PARTNER_NO( pl->slot )] <= 0 ) x = LIFE_OUT ;
				break ;
			}
			b->cnt = cnt ;
			if( !lit || j == 0 ) nlObjPutSetFadeColor( 1.0f, 1.0f, 1.0f ) ;
			else nlObjPutSetFadeColor( 0.5f, 0.5f, 0.5f ) ;
			if( j == 0 ) {
				life = pl->life ;
				if( life_dec[i] ) {
					if( life_max[i] < life + pl->loss ) life = life_max[i] - pl->loss ;
				}
				chr = pl->chr ;
			}
			else {
				life = tag_life[i][PARTNER_NO( pl->slot )] ;
				chr = team_chr[i][PARTNER_NO( pl->slot )] ;
			}
			z = j == 0 ? 0.245f : 0.255f ;
			name_spr.z = z ;
			life_spr.z = z ;
			len = life * LIFE_LEN ;
			if( LIFE_OUT != x ) {
				spr = &life_spr ;
				spr->tex = 6 ;
				spr->x = x ;
				spr->y = y ;
				spr->z = z + 0.001f ;
				spr->sx = 1.0f ;
				spr->attr = NLSPR_LEFT_TOP | NLSPR_FADE ;
				nlSprPut( spr ) ;
				spr->tex = 7 ;
				spr->z = z ;
				if( i == 0 ) {
					spr->x = x + 262.0f ;
					spr->attr = NLSPR_RIGHT_TOP | NLSPR_FADE ;
				}
				else {
					spr->x = x + 2.0f ;
					spr->attr = NLSPR_LEFT_TOP | NLSPR_FADE ;
				}
				spr->sx = len / ( life_max[i] * 8.0f ) ;
				nlSprPut( spr ) ;
			}
			if( life_dec[i] && j == 0 && LIFE_OUT != x ) {
				spr = &life_spr ;
				spr->tex = 8 ;
				if( i == 0 ) {
					spr->x = x - len / life_max[0] + 262.0f ;
					spr->attr = NLSPR_RIGHT_TOP | NLSPR_FADE ;
				}
				else {
					spr->x = x + len / life_max[1] + 2.0f ;
					spr->attr = NLSPR_LEFT_TOP | NLSPR_FADE ;
				}
				spr->sx = pl->loss * LIFE_LEN / ( life_max[i] * 8.0f ) ;
				nlSprPut( spr ) ;
			}
			st = &stun_bar[i ^ 1] ;
			if( LIFE_OUT != x && pl_info[i].life > 0 && j == 0 ) {
				Sint32 damage, a, c, left ;

				damage = stun_damage_get( i ) ;
				if( st->old == 0 ) {
					a = stun_max_get( i ) * LIFE_LEN / life_max[i] ;
					st->w = ( c = len / life_max[i] ) < a ? c : a ;
					left = stun_life_get( i ) ;
					left = left > 0 ? left : 0 ;
					st->x = i == 0 ? x - left * LIFE_LEN / life_max[i] + 262.0f : x + left * LIFE_LEN / life_max[i] - st->w + 2.0f ;
					st->cnt = 0 ;
				}
				if( damage ) {
					NLSPR w ;
					Float r, dx, dy ;

					nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
					if( st->cnt >= 4 ) r = 0.0f ;
					else {
						r = 4 - st->cnt ;
						r *= 0.25f ;
					}
					w.tex = 0x1A6 ;
					w.x = st->x ;
					dx = r * 8.0f ;
					w.x -= dx ;
					w.y = y + 2.0f ;
					w.y -= ( dy = r * 16.0f ) ;
					w.z = 0.095f ;
					w.sx = st->w * 0.125f ;
					w.sx += dx * 0.25f ;
					w.sy = 1.125f ;
					w.sy += dy * 0.25f ;
					w.u0 = w.v0 = 0.0f ;
					w.u1 = w.v1 = 1.0f ;
					w.ang = 0 ;
					w.alpha = 0.5f - r * 0.4f ;
					w.trans = NLSPR_TRNSL ;
					w.attr = NLSPR_FADE ;
					if( st->cnt & 1 || 0.0f != r ) nlObjPutSetFadeColor( 0.75f, 0.125f, 0.125f ) ;
					else nlObjPutSetFadeColor( 1.0f, 0.5f, 0.5f ) ;
					nlSprPut( &w ) ;
					if( st->cnt < 32000 ) st->cnt ++ ;
				}
				st->old = damage ;
			}
			if( !lit || j == 0 ) nlObjPutSetFadeColor( 1.0f, 1.0f, 1.0f ) ;
			else nlObjPutSetFadeColor( 0.7f, 0.7f, 0.7f ) ;
			if( i == 0 ) {
				name_spr.x = fade * 46.0f + 76.0f ;
				name_spr.attr = NLSPR_LEFT_TOP | NLSPR_BILINEAR | NLSPR_FADE ;
			}
			else {
				name_spr.x = 564.0f - fade * 46.0f ;
				name_spr.attr = NLSPR_RIGHT_TOP | NLSPR_BILINEAR | NLSPR_FADE ;
			}
			if( LIFE_OUT != x ) {
				spr = &name_spr ;
				spr->y = fade * 11.0f + 40.0f ;
				spr->sx = bar_name_w[chr] ;
				spr->u0 = bar_name_u[chr] ;
				spr->u1 = bar_name_w[chr] + spr->u0 ;
				spr->v0 = bar_name_v[chr] ;
				if( chr == BANKOTSUBOU ) {
					spr->sy = 0.109375f ;
					spr->v1 = spr->sy + spr->v0 ;
				}
				else {
					spr->v1 = spr->v0 + 0.0859375f ;
					spr->sy = 0.0859375f ;
				}
				nlSprPut( spr ) ;
			}
			if( LIFE_OUT != x ) {
				spr = &face_spr ;
				spr->tex = 5 ;
				spr->v0 = 0.0f ;
				spr->u0 = 0.0f ;
				spr->v1 = 1.0f ;
				spr->u1 = 1.0f ;
				scale = 1.0f - fade * 0.25f ;
				spr->sx = spr->sy = scale ;
				spr->x = fade * 62.0f + 6.0f ;
				spr->y = fade * 9.0f + 41.0f ;
				spr->z = j == 0 ? 0.225f : 0.23f ;
				if( i == 0 ) spr->attr = NLSPR_LEFT_TOP | NLSPR_FADE ;
				else {
					spr->x = 640.0f - spr->x ;
					spr->attr = NLSPR_RIGHT_TOP | NLSPR_FADE ;
				}
				nlSprPut( spr ) ;
				spr->tex = 4 ;
				uv = face_uv[chr] ;
				spr->u0 = uv[0] ;
				spr->u1 = spr->u0 + 0.0625f ;
				spr->v0 = uv[1] ;
				spr->v1 = spr->v0 + 0.796875f ;
				spr->sx = 0.0625f ;
				spr->sy = 0.796875f ;
				spr->sx *= scale ;
				spr->sy *= scale ;
				spr->z = j == 0 ? 0.225f : 0.23f ;
				if( i == 1 ) {
					u = spr->u0 ;
					spr->u0 = spr->u1 ;
					spr->u1 = u ;
				}
				nlSprPut( spr ) ;
				if( mode_sel == MODE_STORY && pl_info[i].entry == 1 && try_num[i] > 1 ) {	/* the tries left after this one: "x2" */
					char str[20] ;
					char *p ;
					Sint32 n ;

					p = str ;
					n = try_num[i] - 1 ;
					n = n > 9 ? 9 : n ;
					n = n < 0 ? 0 : n ;
					text_size_set( 18, 18 ) ;
					text_color_set( 0 ) ;
					text_z_set( 0.225f ) ;
					if( i == 0 ) {
						text_pos_set( 70, 74 ) ;
						*p ++ = 'x' ;
						*p ++ = n + '0' ;
					}
					else {
						text_pos_set( 534, 74 ) ;
						*p ++ = n + '0' ;
						*p ++ = 'x' ;
					}
					*p = 0 ;
					text_put( str ) ;
					text_z_set( 0.095f ) ;
				}
			}
		}
	}
	nlObjPutSetFadeColor( 1.0f, 1.0f, 1.0f ) ;
}

void time_init( void )
{
	time_spr.tex = 9 ;
	time_spr.z = 0.25f ;
	time_spr.sy = 1.0f ;
	time_spr.v0 = 0.0f ;
	time_spr.v1 = 1.0f ;
	time_spr.ang = 0 ;
	time_spr.alpha = 1.0f ;
	time_spr.trans = NLSPR_TRNSL ;
	time_spr.attr = NLSPR_LEFT_TOP ;
}

/* the round's time: seconds and hundredths */
void time_disp( void )
{
	NLSPR *spr ;
	Sint32 n1, n2, n3, n4 ;

	spr = &time_spr ;
	n1 = time_left / 10 % 10 ;
	n2 = time_left % 10 ;
	n3 = time_frac / 10 % 10 ;
	n4 = time_frac % 10 ;
	if( time_no == TIME_NONE ) n1 = n2 = n3 = n4 = 9 ;

	spr->x = 276.0f ;
	spr->y = 22.0f ;
	spr->sx = 0.0546875f ;
	spr->u0 = n1 * 0.0546875f ;
	spr->u1 = spr->u0 + 0.0546875f ;
	nlSprPut( spr ) ;
	spr->x = 304.0f ;
	spr->u0 = n2 * 0.0546875f ;
	spr->u1 = spr->u0 + 0.0546875f ;
	nlSprPut( spr ) ;
	spr->x = 332.0f ;
	spr->y = 34.0f ;
	spr->sx = 0.03125f ;
	spr->u0 = 0.546875f + n3 * 0.03125f ;
	spr->u1 = spr->u0 + 0.03125f ;
	nlSprPut( spr ) ;
	spr->x = 348.0f ;
	spr->u0 = 0.546875f + n4 * 0.03125f ;
	spr->u1 = spr->u0 + 0.03125f ;
	nlSprPut( spr ) ;

	spr->x = 332.0f ;
	spr->y = 26.0f ;
	spr->u0 = 0.859375f ;
	spr->u1 = spr->u0 + 0.015625f ;
	spr->sx = 0.015625f ;
	nlSprPut( spr ) ;
	spr->x = 356.0f ;
	spr->y = 26.0f ;
	spr->u0 = 0.875f ;
	spr->u1 = spr->u0 + 0.015625f ;
	spr->sx = 0.015625f ;
	nlSprPut( spr ) ;
}

void combo_msg_disp( void )
{
	NLSPR w ;
	NLSPR *spr = &w ;
	SPR_UV *uv ;
	PL_INFO *pl ;
	MSG_COMBO *m ;
	Float rate ;
	Sint32 i ;

	MSG_SPR_INIT( spr ) ;
	nlSetCommonTextureOffset( 0 ) ;
	nlSpriteChangePalette( 0, 0, PALNO_RAMP_BLUE ) ;
	for( i = 0, m = combo_msg, pl = pl_info ; i < PL_MAX ; i ++, m ++, pl ++ ) {
		if( pl->combo_on == 1 && pl->combo > 1 ) if( m->num < pl->combo ) {
			m->num = pl->combo ;
			m->on = pl->combo_on ;
			m->time = MSG_TIME ;
			m->row = msg_row_get( i, ROW_COMBO ) ;
		}
		if( ( pl->combo_on == 0 || pl->combo_new ) && m->on == 1 && m->num > 1 ) {
			m->time = MSG_TIME ;
			m->row = msg_row_get( i, ROW_COMBO ) ;
		}
		if( m->time > 0 ) {
			if( m->on ) if( m->time < MSG_END ) m->time = MSG_END ;
			rate = MSG_RATE( m->time ) ;
			m->num = m->num > 30 ? 30 : m->num ;
			m->num = m->num < 2 ? 2 : m->num ;
			nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
			MSG_Y( spr, m->row ) ;
			if( i == 0 ) spr->x = 20.0f ;
			else {
				spr->x = 558.0f ;
				if( m->num < 10 ) spr->x -= 36.0f ;
				else if( m->num < 20 ) spr->x -= 49.0f ;
				else spr->x -= 60.0f ;
				if( !m->on ) spr->x -= 101.0f ;
			}
			MSG_PUT( spr, m->num - 2 ) ;
			spr->x += 4.0f ;
			if( m->num < 10 ) spr->x += 36.0f ;
			else if( m->num < 20 ) spr->x += 49.0f ;
			else spr->x += 60.0f ;
			if( !m->on ) uv = &msg_uv[MUV_HIT_COMBO] ;
			else uv = &msg_uv[MUV_HIT] ;
			MSG_PUT_UV( spr, uv ) ;
			nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
			if( game_hold == 0 ) m->time -- ;
		}
		if( m->time == 0 ) {
			m->num = 0 ;
			msg_row_free( i, ROW_COMBO ) ;
		}
		m->on = m->on && pl->combo_on && !pl->combo_new ;
	}
	nlSpriteChangePalette( 0, 0, PALNO_RAMP_WHITE ) ;
}

void near_msg_disp( void )
{
	NLSPR w ;
	NLSPR *spr = &w ;
	SPR_UV *uv ;
	MSG *m ;
	Float rate, x ;
	Sint32 i ;

	MSG_SPR_INIT( spr ) ;
	nlSetCommonTextureOffset( 0 ) ;
	nlSpriteChangePalette( 0, 0, PALNO_RAMP_RED ) ;
	for( i = 0, m = near_msg ; i < PL_MAX ; i ++, m ++ ) {
		if( m->time == 0 ) continue ;
		rate = MSG_RATE( m->time ) ;
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
		MSG_Y( spr, m->row ) ;
		if( i == 0 ) spr->x = 20.0f ;
		else spr->x = 462.0f ;
		MSG_PUT( spr, MUV_CLOSE ) ;
		spr->x += 100.0f ;
		MSG_PUT( spr, MUV_HIT ) ;
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
		if( !game_hold ) {
			if( m->time == MSG_END ) {
				if( pl_info[i].combo_on == 0 || pl_info[i].combo < 2 ) m->time -- ;
			}
			else m->time -- ;
			if( m->time <= 0 ) msg_row_free( i, ROW_NEAR ) ;
		}
	}
	nlSpriteChangePalette( 0, 0, PALNO_RAMP_WHITE ) ;
}

void disp_near_hit( Uint8 pl )
{
	MSG *m ;

	m = &near_msg[pl ^ 1] ;
	m->time = MSG_TIME ;
	m->row = msg_row_get( pl ^ 1, ROW_NEAR ) ;
	near_end( pl ^ 1 ) ;
	stun_end( pl ^ 1 ) ;
	hit_end( pl ^ 1 ) ;
	hold_end( pl ^ 1 ) ;
}

void stun_msg_disp( void )
{
	NLSPR w ;
	NLSPR *spr = &w ;
	SPR_UV *uv ;
	MSG *m ;
	Float rate, x ;
	Sint32 i ;

	MSG_SPR_INIT( spr ) ;
	nlSetCommonTextureOffset( 0 ) ;
	nlSpriteChangePalette( 0, 0, PALNO_RAMP_RED ) ;
	for( i = 0, m = stun_msg ; i < PL_MAX ; i ++, m ++ ) {
		if( m->time == 0 ) continue ;
		rate = MSG_RATE( m->time ) ;
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
		MSG_Y( spr, m->row ) ;
		if( i == 0 ) spr->x = 20.0f ;
		else spr->x = 439.0f ;
		MSG_PUT( spr, MUV_CRITICAL ) ;
		spr->x += 123.0f ;
		MSG_PUT( spr, MUV_HIT ) ;
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
		if( !game_hold ) {
			if( m->time == MSG_END ) {
				if( pl_info[i].combo_on == 0 || pl_info[i].combo < 2 ) m->time -- ;
			}
			else m->time -- ;
			if( m->time <= 0 ) msg_row_free( i, ROW_STUN ) ;
		}
	}
	nlSpriteChangePalette( 0, 0, PALNO_RAMP_WHITE ) ;
}

void disp_stun( Uint8 pl )
{
	MSG *m ;

	m = &stun_msg[pl ^ 1] ;
	m->time = MSG_TIME ;
	m->row = msg_row_get( pl ^ 1, ROW_STUN ) ;
	msg_cut( pl ^ 1 ) ;
}

void hit_msg_disp( void )
{
	NLSPR w ;
	NLSPR *spr = &w ;
	SPR_UV *uv ;
	MSG_KIND *m ;
	Float rate ;
	Sint32 i ;

	MSG_SPR_INIT( spr ) ;
	nlSetCommonTextureOffset( 0 ) ;
	for( i = 0, m = hit_msg ; i < PL_MAX ; i ++, m ++ ) {
		if( m->time == 0 ) continue ;
		rate = MSG_RATE( m->time ) ;
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
		MSG_Y( spr, m->row ) ;
		switch( m->kind ) {
		case HM_COUNTER :
			nlSpriteChangePalette( 0, 0, PALNO_RAMP_RED ) ;
			spr->x = i == 0 ? 20 : 406 ;
			MSG_PUT( spr, MUV_COUNTER ) ;
			spr->x += 129.0f ;
			MSG_PUT( spr, MUV_BLOW ) ;
			break ;
		case HM_COUNTER_THROW :
			nlSpriteChangePalette( 0, 0, PALNO_RAMP_BLUE ) ;
			spr->x = i == 0 ? 20 : 391 ;
			MSG_PUT( spr, MUV_COUNTER ) ;
			spr->x += 129.0f ;
			MSG_PUT( spr, MUV_THROW ) ;
			break ;
		case HM_COUNTER_HOLD :
			nlSpriteChangePalette( 0, 0, PALNO_RAMP_GREEN ) ;
			spr->x = i == 0 ? 20 : 409 ;
			MSG_PUT( spr, MUV_COUNTER ) ;
			spr->x += 129.0f ;
			MSG_PUT( spr, MUV_HOLD ) ;
			break ;
		case HM_HI_COUNTER :
			nlSpriteChangePalette( 0, 0, PALNO_RAMP_RED ) ;
			spr->x = i == 0 ? 20 : 373 ;
			MSG_PUT( spr, MUV_HI ) ;
			spr->x += 41.0f ;
			MSG_PUT( spr, MUV_COUNTER ) ;
			spr->x += 129.0f ;
			MSG_PUT( spr, MUV_BLOW ) ;
			break ;
		case HM_HI_THROW :
			nlSpriteChangePalette( 0, 0, PALNO_RAMP_BLUE ) ;
			spr->x = i == 0 ? 20 : 358 ;
			MSG_PUT( spr, MUV_HI ) ;
			spr->x += 41.0f ;
			MSG_PUT( spr, MUV_COUNTER ) ;
			spr->x += 129.0f ;
			MSG_PUT( spr, MUV_THROW ) ;
			break ;
		case HM_HI_HOLD :
			nlSpriteChangePalette( 0, 0, PALNO_RAMP_GREEN ) ;
			spr->x = i == 0 ? 20 : 376 ;
			MSG_PUT( spr, MUV_HI ) ;
			spr->x += 41.0f ;
			MSG_PUT( spr, MUV_COUNTER ) ;
			spr->x += 129.0f ;
			MSG_PUT( spr, MUV_HOLD ) ;
			break ;
		default :
			nlSpriteChangePalette( 0, 0, PALNO_RAMP_WHITE ) ;
			break ;
		}
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
		nlSpriteChangePalette( 0, 0, PALNO_RAMP_WHITE ) ;
		if( !game_hold ) {
			if( m->time == MSG_END ) {
				if( pl_info[i].combo_on == 0 || pl_info[i].combo < 2 ) m->time -- ;
			}
			else m->time -- ;
			if( m->time <= 0 ) msg_row_free( i, ROW_HIT ) ;
		}
	}
}

void disp_hit( Uint8 pl, Uint8 kind )
{
	static char *hit_name[] = {	/* what the kinds are called */
		"NOTHING",
		"COMBO",
		"COUNTER",
		"PINPOINT-DH",
		"COMBO-SUB",
		"CRITICAL",
		"CLOSE",
		"CLCONUTER",
		"CRITICAL DH"
	} ;
	MSG_KIND *m ;

	m = &hit_msg[pl ^ 1] ;
	score_hit( pl, kind ) ;
	m->kind = kind ;
	m->time = MSG_TIME ;
	m->row = msg_row_get( pl ^ 1, ROW_HIT ) ;
	DPRINT( "%s\n", hit_name[m->kind] ) ;
	msg_cut( pl ^ 1 ) ;
}

void grip_msg_disp( void )
{
	NLSPR w ;
	NLSPR *spr = &w ;
	SPR_UV *uv ;
	MSG_KIND *m ;
	Float rate ;
	Sint32 i ;

	MSG_SPR_INIT( spr ) ;
	nlSetCommonTextureOffset( 0 ) ;
	for( i = 0, m = grip_msg ; i < PL_MAX ; i ++, m ++ ) {
		if( m->time == 0 ) continue ;
		rate = MSG_RATE( m->time ) ;
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
		MSG_Y( spr, m->row ) ;
		switch( m->kind ) {
		case GRIP_THROW :
			nlSpriteChangePalette( 0, 0, PALNO_RAMP_BLUE ) ;
			spr->x = i == 0 ? 20 : 425 ;
			MSG_PUT( spr, MUV_COMBO ) ;
			spr->x += 99.0f ;
			MSG_PUT( spr, MUV_THROW ) ;
			break ;
		case GRIP_HOLD :
			nlSpriteChangePalette( 0, 0, PALNO_RAMP_GREEN ) ;
			spr->x = i == 0 ? 20 : 443 ;
			MSG_PUT( spr, MUV_COMBO ) ;
			spr->x += 99.0f ;
			MSG_PUT( spr, MUV_HOLD ) ;
			break ;
		}
		nlSpriteChangePalette( 0, 0, PALNO_RAMP_WHITE ) ;
		if( game_hold == 0 ) {
			m->time -- ;
			if( m->time <= 0 ) msg_row_free( i, ROW_GRIP ) ;
		}
	}
}

void hud_hold_set( Uint8 pl, Uint8 kind, Uint8 on )
{
	MSG_KIND *m ;

	m = &grip_msg[pl] ;
	if( on == 1 ) {
		m->kind = kind ;
		m->time = 240 ;
		m->row = msg_row_get( pl, ROW_GRIP ) ;
		return ;
	}
	else {
		if( m->time > 0 ) m->time = MSG_END ;
	}
}

void hold_msg_disp( void )
{
	NLSPR w ;
	NLSPR *spr = &w ;
	SPR_UV *uv ;
	MSG *m ;
	Float rate, x ;
	Sint32 i ;

	MSG_SPR_INIT( spr ) ;
	nlSetCommonTextureOffset( 0 ) ;
	for( i = 0, m = hold_msg ; i < PL_MAX ; i ++, m ++ ) {
		if( m->time == 0 ) continue ;
		rate = MSG_RATE( m->time ) ;
		nlSpriteChangePalette( 0, 0, PALNO_RAMP_GREEN ) ;
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
		MSG_Y( spr, m->row ) ;
		if( i == 0 ) spr->x = 20.0f ;
		else spr->x = 419.0f ;
		MSG_PUT( spr, MUV_CRITICAL ) ;
		spr->x += 123.0f ;
		MSG_PUT( spr, MUV_HOLD ) ;
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
		nlSpriteChangePalette( 0, 0, PALNO_RAMP_WHITE ) ;
		if( game_hold == 0 ) {
			m->time -- ;
			if( m->time <= 0 ) msg_row_free( i, ROW_HOLD ) ;
		}
	}
}

void disp_hold( Uint8 pl )
{
	register MSG *m ;

	m = &hold_msg[pl] ;
	m->time = MSG_TIME ;
	m->row = msg_row_get( pl, ROW_HOLD ) ;
	msg_cut( pl ^ 1 ) ;
}

void unk_0C0DCA84( void )
{
}

void win_mark_init( void )
{
	Sint32 i ;
	WIN_MARK *m ;
	PL_INFO *pl ;
	NLSPR *spr ;

	for( i = 0, m = win_mark ; i < PL_MAX ; m ++, i ++ ) m->cnt = 0 ;
	for( m = win_mark, i = 0 ; i < PL_MAX ; i ++, m ++ ) m->need = win_need ;
	for( m = win_mark, pl = pl_info, i = 0 ; i < PL_MAX ; i ++, pl ++, m ++ ) {
		m->win = pl->win ;
		m->now = m->win ;
	}
	spr = &win_off_spr ;
	spr->tex = 11 ;
	spr->z = 0.25f ;
	spr->sx = 1.0f ;
	spr->sy = 1.0f ;
	spr->u0 = 0.0f ;
	spr->v0 = 0.0f ;
	spr->u1 = 1.0f ;
	spr->v1 = 1.0f ;
	spr->ang = 0 ;
	spr->alpha = 1.0f ;
	spr->trans = NLSPR_TRNSL ;
	spr->attr = NLSPR_CENTER ;
	spr = &win_on_spr ;
	spr->tex = 12 ;
	spr->z = 0.245f ;
	spr->sx = 1.0f ;
	spr->sy = 1.0f ;
	spr->u0 = 0.0f ;
	spr->v0 = 0.0f ;
	spr->u1 = 1.0f ;
	spr->v1 = 1.0f ;
	spr->ang = 0 ;
	spr->alpha = 1.0f ;
	spr->trans = NLSPR_TRNSL ;
	spr->attr = NLSPR_CENTER ;
}

void win_mark_disp( void )
{
	NLSPR *spr ;
	WIN_MARK *m ;
	PL_INFO *pl ;
	Sint32 i, j, x, add ;

	for( i = 0, m = win_mark, pl = pl_info ; i < PL_MAX ; i ++, m ++, pl ++ ) {
		if( m->need <= 1 ) continue ;
		if( pl->win != m->now ) {
			m->now = pl->win ;
			m->cnt = 8 ;
		}
		if( m->cnt > 0 && m->cnt < 40 ) m->cnt ++ ;
		x = i == 0 ? 245 : 379 ;
		add = i == 0 ? -20 : 20 ;
		for( j = 0 ; j < m->need ; j ++ ) {
			spr = &win_off_spr ;
			spr->x = x + j * add + 8.0f ;
			spr->y = 51.0f ;
			if( mode_sel == MODE_TAG ) if( j > 2 ) {		/* the second row */
				spr->x -= add * 3 ;
				spr->y += 16.0f ;
			}
			nlSprPut( spr ) ;
			if( j < m->win || ( m->cnt / 8 & 1 ) && j + 1 == m->now ) {
				spr = &win_on_spr ;
				spr->x = x + j * add + 8.0f ;
				spr->y = 51.0f ;
				if( mode_sel == MODE_TAG ) if( j > 2 ) {
					spr->x -= add * 3 ;
					spr->y += 16.0f ;
				}
				nlSprPut( spr ) ;
			}
		}
	}
}

void win_row_init( void )
{
	NLSPR *spr ;
	UV *uv ;
	Sint32 i, n, num, x, add, attr, ten ;
	WIN_ROW *w = &win_row_spr ;

	w->num = 0 ;
	ten = 0 ;
	n = win_row ;
	if( n > 99 ) n = 99 ;
	DEBUG_NOP	/* forced */
	x = main_pl == 0 ? 16 : 624 ;
	add = main_pl == 0 ? 32.0f : -32.0f ;
	attr = main_pl == 0 ? NLSPR_LEFT_TOP : NLSPR_RIGHT_TOP ;
	if( mode_sel == MODE_SURVIVAL ) if( play_stat == PLAY_ONE ) {
		n = stage_cnt > 99 ? 99 : stage_cnt ;
		attr = pl_info[0].entry == 1 ? NLSPR_LEFT_TOP : NLSPR_RIGHT_TOP ;
	}
	attr |= NLSPR_BILINEAR ;
	uv = row_mark_uv[pl_info[main_pl].chr] ;
	num = n ;
	while( n > 0 ) {
		spr = &w->spr[w->num] ;
		w->num ++ ;
		spr->tex = 13 ;
		spr->x = x ;
		spr->y = 408.0f ;
		spr->z = 0.25f ;
		spr->ang = 0 ;
		spr->alpha = 1.0f ;
		spr->trans = NLSPR_TRNSL ;
		spr->attr = attr ;
		spr->sx = 0.125f ;
		spr->sy = 0.125f ;
		x += add ;
		if( n >= 50 ) {
			spr->u0 = uv[3].u ;
			spr->v0 = uv[3].v ;
			n -= 50 ;
		}
		else if( ( ten ? 20 : 10 ) <= n ) {
			ten = 1 ;
			spr->u0 = uv[2].u ;
			spr->v0 = uv[2].v ;
			n -= 10 ;
		}
		else if( n >= 5 ) {
			spr->u0 = uv[1].u ;
			spr->v0 = uv[1].v ;
			n -= 5 ;
		}
		else {
			spr->u0 = uv[0].u ;
			spr->v0 = uv[0].v ;
			n -- ;
		}
		spr->u1 = spr->u0 + 0.09375f ;
		spr->v1 = spr->v0 + 0.125f ;
		if( w->num >= SPR_ROW_MAX ) break ;
	}

	x = main_pl == 0 ? 16 : 624 ;
	if( main_pl == 0 ) x = x - ( num < 10 ? 18 : 0 ) ;
	else {
		x = x - 108 ;
		x = x + ( num < 2 ? 18 : 0 ) ;
	}
	i = 0 ;
	switch( num / 10 % 10 ) {		/* the ten's digit: no case is left */
	}
	for( ; i < 6 && w->num < SPR_ROW_MAX ; i ++ ) {		/* "12 WINS" */
		if( num == 0 ) break ;
		if( num >= 10 || i != 0 ) {		/* no ten: its place is left empty */
			if( num < 2 && i == 5 ) continue ;
			spr = &w->spr[w->num] ;
			w->num ++ ;
			spr->tex = 0x1A0 ;
			spr->z = 0.25f ;
			spr->ang = 0 ;
			spr->alpha = 1.0f ;
			spr->trans = NLSPR_TRNSL ;
			spr->attr = NLSPR_LEFT_TOP ;
			spr->x = x ;
			spr->y = 444.0f ;
			spr->sx = 18.0f / 512.0f ;
			spr->sy = 0.28125f ;
			switch( i ) {
			case 0 :				/* the tens, */
				spr->v0 = 0.5625f ;
				spr->v1 = spr->v0 + 0.28125f ;
				n = num / 10 % 10 ;
				spr->u0 = n * 18 * ( 1.0f / 512.0f ) ;
				spr->u1 = spr->u0 + 18.0f / 512.0f ;
				break ;
			case 1 :				/* the ones, */
				spr->v0 = 0.5625f ;
				spr->v1 = spr->v0 + 0.28125f ;
				n = num % 10 ;
				spr->u0 = n * 18 * ( 1.0f / 512.0f ) ;
				spr->u1 = spr->u0 + 18.0f / 512.0f ;
				break ;
			case 2 :				/* W, */
				spr->v0 = 0.0f ;
				spr->v1 = 0.28125f ;
				spr->u0 = 396.0f / 512.0f ;
				spr->u1 = spr->u0 + 18.0f / 512.0f ;
				break ;
			case 3 :				/* I, */
				spr->v0 = 0.0f ;
				spr->v1 = 0.28125f ;
				spr->u0 = 144.0f / 512.0f ;
				spr->u1 = spr->u0 + 18.0f / 512.0f ;
				break ;
			case 4 :				/* N, */
				spr->v0 = 0.0f ;
				spr->v1 = 0.28125f ;
				spr->u0 = 234.0f / 512.0f ;
				spr->u1 = spr->u0 + 18.0f / 512.0f ;
				break ;
			case 5 :				/* and S: not for a single win */
				spr->v0 = 0.0f ;
				spr->v1 = 0.28125f ;
				spr->u0 = 324.0f / 512.0f ;
				spr->u1 = spr->u0 + 18.0f / 512.0f ;
				break ;
			}
		}
		x = x + 18 ;
	}
}

void clock_init( void )
{
	NLSPR *spr ;
	Float x ;
	Sint32 i ;

	clock.on = play_stat == PLAY_ONE && mode_sel != MODE_STORY ;
	if( !clock.on ) return ;
	x = 290.0f ;
	for( spr = clock.spr, i = 8 ; i > 0 ; i --, spr ++ ) {
		spr->tex = 10 ;
		spr->x = x ;
		spr->y = 53.0f ;
		spr->z = 0.25f ;
		spr->ang = 0 ;
		spr->alpha = 1.0f ;
		spr->sx = 0.0625f ;
		spr->sy = 1.0f ;
		spr->v0 = 0.0f ;
		spr->v1 = spr->v0 + spr->sy ;
		spr->trans = NLSPR_TRNSL ;
		spr->attr = NLSPR_LEFT_TOP | NLSPR_BILINEAR ;
		x += 8.0f ;
	}
	/* the marks between the numbers */
	spr = &clock.spr[2] ;
	spr->tex = 3 ;
	spr->sx = 0.0859375f ;
	spr->sy = 0.0859375f ;
	spr->u0 = 0.0f ;
	spr->u1 = spr->u0 + spr->sx ;
	spr->v0 = 0.7734375f ;
	spr->v1 = spr->v0 + spr->sy ;
	spr = &clock.spr[5] ;
	spr->tex = 3 ;
	spr->sx = 0.0859375f ;
	spr->sy = 0.0859375f ;
	spr->u0 = 0.0859375f ;
	spr->u1 = spr->u0 + spr->sx ;
	spr->v0 = 0.7734375f ;
	spr->v1 = spr->v0 + spr->sy ;
}

#define CLOCK_NUM( spr, n ) { \
	( spr )->u0 = 0.0f + ( n ) * 8.0f ; \
	( spr )->u0 = ( spr )->u0 * ( 1.0f / 128.0f ) ; \
	( spr )->u1 = ( spr )->u0 + ( spr )->sx ; \
}

void clock_disp( void )
{
	NLSPR *spr ;
	Float cs ;
	Sint32 i ;

	if( !clock.on ) return ;
	spr = clock.spr ;
	CLOCK_NUM( spr, clock_min / 10 % 10 ) ;
	spr ++ ;
	CLOCK_NUM( spr, clock_min % 10 ) ;
	spr += 2 ;
	CLOCK_NUM( spr, clock_sec / 10 % 10 ) ;
	spr ++ ;
	CLOCK_NUM( spr, clock_sec % 10 ) ;
	spr += 2 ;
	cs = clock_frm * ( 100.0f * ( 1.0f / 60.0f ) ) ;
	CLOCK_NUM( spr, ( Sint32 )nlRoundUp( cs ) / 10 % 10 ) ;
	spr ++ ;
	CLOCK_NUM( spr, ( Sint32 )nlRoundUp( cs ) % 10 ) ;
	for( i = 8, spr = clock.spr ; i > 0 ; i --, spr ++ ) nlSprPut( spr ) ;
}

void score_init( void )
{
	NLSPR *spr ;
	SPR_UV *uv ;
	Float x ;
	Sint32 i ;

	score.on = play_stat == PLAY_ONE && mode_sel == MODE_SURVIVAL ;
	if( !score.on ) return ;
	spr = score.spr ;
	x = main_pl ? 432 : 70 ;
	uv = &score_uv[SUV_DIGIT] ;
	for( i = SCORE_MAX ; i > 0 ; i --, spr ++ ) {
		spr->tex = 0x102 ;
		spr->x = x ;
		spr->y = 4.0f ;
		spr->z = 0.25f ;
		spr->sx = uv->w ;
		spr->sy = uv->h ;
		spr->ang = 0 ;
		spr->alpha = 1.0f ;
		spr->trans = NLSPR_TRNSL ;
		spr->attr = NLSPR_LEFT_TOP ;
		x += 18.0f ;
	}
	x = main_pl ? 390 : 28 ;
	for( i = 2 ; i > 0 ; i --, spr ++ ) {
		spr->tex = 0x102 ;
		spr->x = x ;
		spr->y = 4.0f ;
		spr->z = 0.25f ;
		spr->sx = uv->w ;
		spr->sy = uv->h ;
		spr->ang = 0 ;
		spr->alpha = 1.0f ;
		spr->trans = NLSPR_TRNSL ;
		spr->attr = NLSPR_LEFT_TOP ;
		if( i == 1 ) {
			uv = &score_uv[SUV_DIGIT] ;
			uv += main_pl ? 2 : 1 ;
			spr->u0 = uv->u ;
			spr->u1 = spr->u0 + uv->w ;
			spr->v0 = uv->v ;
			spr->v1 = spr->v0 + uv->h ;
			uv = &score_uv[SUV_DIGIT] ;		/* back to the digits' size */
		}
		else {
			uv = &score_uv[SUV_SIDE] ;
			spr->u0 = uv->u ;
			spr->u1 = spr->u0 + uv->w ;
			spr->v0 = uv->v ;
			spr->v1 = spr->v0 + uv->h ;
			uv = &score_uv[SUV_DIGIT] ;
		}
		x += 18.0f ;
	}
}

/* the survival game's score, without the zeros before it, and whose it is */
void score_disp( void )
{
	NLSPR *spr ;
	SPR_UV *uv ;
	Sint32 i, n, num, div, on, top ;

	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	if( !score.on ) return ;
	spr = score.spr ;
	div = 1000000000 ;
	on = 0 ;
	top = 3 ;
	num = surv_score ;
	num = num > div - 1 ? div - 1 : num ;
	num = num < 0 ? 0 : num ;
	for( i = SCORE_MAX ; i > 0 ; i --, spr ++, div /= 10 ) {
		n = num / div % 10 ;
		if( n && !on ) top = i + 2 ;
		on = n ? on || 1 : on ;
		uv = &score_uv[n + SUV_DIGIT] ;
		spr->u0 = uv->u ;
		spr->u1 = spr->u0 + uv->w ;
		spr->v0 = uv->v ;
		spr->v1 = spr->v0 + uv->h ;
	}
	for( spr = score.spr, i = SCORE_MAX + 2 ; i > 0 ; i --, spr ++ ) {
		if( top < i ) continue ;
		nlSprPut( spr ) ;
	}
}

#define UV_PUT( spr, uv ) { \
	( spr )->sx = ( uv )->w ; \
	( spr )->sy = ( uv )->h ; \
	( spr )->u0 = ( uv )->u ; \
	( spr )->v0 = ( uv )->v ; \
	( spr )->u1 = ( uv )->u + ( uv )->w ; \
	( spr )->v1 = ( uv )->v + ( uv )->h ; \
	nlSprPut( spr ) ; \
}

void point_disp( void )
{
	VECTOR pos ;
	struct { Float x, y ; } scr_p ;
	NLSPR w ;
	NLSPR *spr = &w ;
	POINT *p ;
	SPR_UV *uv, *num_uv ;
	Sint32 i, n, num, len, div ;

	for( n = 0, p = point, i = POINT_MAX ; i > 0 ; i --, p ++ ) {
		if( p->time < 0 ) continue ;
		n ++ ;
		p->pos.x += p->add.x ;
		p->pos.y += p->add.y ;
		p->pos.z += p->add.z ;
		p->add.y -= 0.002f ;
		p->add.y = p->add.y > 1.0f ? 1.0f : p->add.y ;
		p->add.y = p->add.y < 0.0f ? 0.0f : p->add.y ;
		if( !game_hold ) {
			p->time -- ;
			if( p->time < 0 ) n -- ;
		}
	}
	if( n <= 0 ) return ;
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	spr->tex = 0x103 ;
	spr->x = 320.0f ;
	spr->y = 240.0f ;
	spr->z = 0.2f ;
	spr->sx = 1.0f ;
	spr->sy = 1.0f ;
	spr->u0 = spr->v0 = 0.0f ;
	spr->u1 = spr->v1 = 1.0f ;
	spr->ang = 0 ;
	spr->alpha = 1.0f ;
	spr->trans = NLSPR_TRNSL ;
	spr->attr = NLSPR_LEFT ;
	nlPushMatrix( NULL ) ;
	for( i = POINT_MAX, p = point ; i > 0 ; i --, p ++ ) {
		if( p->time < 0 ) continue ;
		mtx_load_d( &view_mtx ) ;
		vec_calc( &p->pos, &pos ) ;
		if( !( 0.0f > pos.z ) ) continue ;
		nlUnitMatrix() ;
		nlMakeModelProjectMatrix( 640.0f, 480.0f ) ;
		nlProjectScreen( &pos, &scr_p ) ;
		for( len = 0, n = p->num ; n ; len ++ ) n /= 10 ;
		if( len == 0 ) len ++ ;
		spr->alpha = p->time * 0.1125f ;
		spr->alpha = spr->alpha > 1.0f ? 1.0f : spr->alpha ;
		spr->alpha = spr->alpha < 0.0f ? 0.0f : spr->alpha ;
		if( p->time & 1 ) spr->alpha *= 0.5f ;
		spr->x = scr_p.x ;
		spr->y = scr_p.y ;
		spr->y = spr->y < 64.0f ? 64.0f : spr->y ;
		if( p->kind == POINT_LIFE && p->num == 0 ) spr->x -= 18.0f ;
		else spr->x -= ( len + 1 ) * 5 ;
		if( p->kind == POINT_LIFE ) {
			spr->x -= 20.0f ;
			uv = &score_uv[SUV_LIFE] ;
			UV_PUT( spr, uv ) ;
			spr->x += 40.0f ;
			if( p->num == 0 ) uv = &score_uv[SUV_LIFE_NONE] ;
			else uv = &score_uv[SUV_LIFE_SIGN] ;
			num_uv = &score_uv[SUV_LIFE_DIGIT] ;
		}
		else {
			uv = &score_uv[SUV_POINT_SIGN] ;
			num_uv = &score_uv[SUV_POINT_DIGIT] ;
		}
		UV_PUT( spr, uv ) ;
		if( p->kind == POINT_LIFE && p->num == 0 ) continue ;
		spr->x += 10.0f ;
		for( n = len, div = 1 ; n > 1 ; n --, div *= 10 ) ;
		num = p->num ;
		for( n = len ; n > 0 ; n --, div /= 10 ) {
			uv = &num_uv[num / div % 10] ;
			UV_PUT( spr, uv ) ;
			spr->x += 10.0f ;
		}
	}
	nlPopMatrix( 1 ) ;
}

Sint32 point_set( VECTOR *pos, Sint32 kind, Sint32 num )
{
	Sint32 i ;
	POINT *p ;

	for( i = POINT_MAX, p = point ; i > 0 ; i --, p ++ ) {
		if( p->time < 0 ) break ;
	}
	if( i == 0 ) return 0 ;
	p->pos.x = pos->x ;
	p->pos.y = pos->y ;
	p->pos.z = pos->z ;
	p->kind = kind & POINT_SCORE ;
	p->num = num ;
	p->add.x = 0.0f ;
	p->add.y = kind & POINT_SMALL ? 0.04f : 0.08f ;
	p->add.z = 0.0f ;
	p->time = 60 ;
	return 1 ;
}

void chance_disp( void )
{
	NLSPR w ;
	NLSPR *spr = &w ;
	SPR_UV *uv ;
	Float rate ;
	Sint32 on, time ;

	on = play_stat == PLAY_ONE && mode_sel == MODE_SURVIVAL ;
	if( !on ) return ;
	time = 8 ;
	if( chain_time ) {
		if( !chance.on ) chance.cnt = chance.on = 1 ;
	}
	else if( chance.on ) {
		chance.on = 0 ;
		chance.cnt = time ;
	}
	uv = score_uv ;
	spr->tex = 0x100 ;
	spr->x = 320.0f ;
	spr->y = 80.0f ;
	spr->z = 0.25f ;
	spr->ang = 0 ;
	spr->alpha = 1.0f ;
	spr->sx = uv->w ;
	spr->sy = uv->h ;
	spr->u0 = uv->u ;
	spr->u1 = spr->u0 + spr->sx ;
	spr->v0 = uv->v ;
	spr->v1 = spr->v0 + spr->sy ;
	spr->trans = NLSPR_TRNSL ;
	spr->attr = NLSPR_CENTER | NLSPR_BILINEAR ;
	if( chance.on || chance.cnt > 0 ) {
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
		if( chance.on ) {
			rate = ( 8.0f + -( Float )chance.cnt ) * 0.125f ;
			rate += 1.0f ;
			rate = rate > 10.0f ? 10.0f : rate ;
			rate = rate < 1.0f ? 1.0f : rate ;
			spr->sx *= rate ;
			spr->sy *= rate ;
			spr->alpha = chance.cnt & 1 ? 1.0f : 0.75f ;
			chance.cnt ++ ;
		}
		else {
			spr->sy = ( Float )chance.cnt * 0.125f ;
			spr->alpha = chance.cnt & 1 ? 1.0f : 0.75f ;
			chance.cnt -- ;
		}
		spr->sx *= 1.25f ;
		spr->sy *= 1.25f ;
		nlSprPut( spr ) ;
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	}
}

Sint32 chance_set( Sint32 on )
{
	if( on ) {
		chance.on = 1 ;
		chance.cnt = 1 ;
	}
	else if( chance.on ) {
		chance.on = 0 ;
		chance.cnt = 8 ;
	}
	return 1 ;
}

void stage_no_init( void )
{
	NLSPR *spr ;
	Sint32 n ;

	stage_no.on = play_stat == PLAY_ONE ;
	stage_no.on = stage_no.on && mode_sel != MODE_SURVIVAL ;
	n = stage_cnt + 1 ;
	if( stage_no.on ) {
		spr = stage_no.spr ;
		spr->tex = 3 ;
		spr->x = 288.0f ;
		spr->y = 9.0f ;
		spr->z = 0.25f ;
		spr->ang = 0 ;
		spr->alpha = 1.0f ;
		spr->sx = 0.359375f ;
		spr->sy = 0.0859375f ;
		spr->trans = NLSPR_TRNSL ;
		spr->attr = NLSPR_LEFT_TOP | NLSPR_BILINEAR ;
		spr->u0 = 0.609375f ;
		spr->v0 = 0.6015625f ;
		spr->u1 = spr->u0 + spr->sx ;
		spr->v1 = spr->v0 + spr->sy ;
		spr ++ ;
		spr->tex = 3 ;
		spr->x = 333.0f ;
		spr->y = 9.0f ;
		spr->z = 0.25f ;
		spr->ang = 0 ;
		spr->alpha = 1.0f ;
		spr->sx = 0.0859375f ;
		spr->sy = 0.0859375f ;
		spr->trans = NLSPR_TRNSL ;
		spr->attr = NLSPR_LEFT_TOP | NLSPR_BILINEAR ;
		spr->u0 = ( 0.0f + n / 10 % 10 * 11 ) * ( 1.0f / 128.0f ) ;
		spr->v0 = 0.6875f ;
		spr->u1 = spr->u0 + spr->sx ;
		spr->v1 = spr->v0 + spr->sy ;
		spr ++ ;
		spr->tex = 3 ;
		spr->x = 343.0f ;
		spr->y = 9.0f ;
		spr->z = 0.25f ;
		spr->ang = 0 ;
		spr->alpha = 1.0f ;
		spr->sx = 0.0859375f ;
		spr->sy = 0.0859375f ;
		spr->trans = NLSPR_TRNSL ;
		spr->attr = NLSPR_LEFT_TOP | NLSPR_BILINEAR ;
		spr->u0 = ( 0.0f + n % 10 * 11 ) * ( 1.0f / 128.0f ) ;
		spr->v0 = 0.6875f ;
		spr->u1 = spr->u0 + spr->sx ;
		spr->v1 = spr->v0 + spr->sy ;
	}
}

/* it folds up as its time runs out */
#define ANNOUNCE_PUT( spr ) { \
	( spr )->sy = a->time < MSG_END ? ( spr )->sy * a->time * ( 1.0f / MSG_END ) : ( spr )->sy ; \
	nlSprPut( spr ) ; \
}

void announce_disp( void )
{
	NLSPR w ;
	NLSPR *spr = &w ;
	SPR_UV *uv ;
	ANNOUNCE *a = &announce ;

	nlSetCommonTextureOffset( 0 ) ;
	PAL_LOAD( PALNO_TEXT_WHITE, pal_text_white ) ;
	nlSpriteChangePalette( 0, 1, PALNO_TEXT_WHITE ) ;
	nlSpriteChangePalette( 0, 2, PALNO_TEXT_WHITE ) ;
	spr->x = 320.0f ;
	spr->y = 240.0f ;
	spr->z = 0.11f ;
	spr->ang = 0 ;
	spr->alpha = 1.0f ;
	spr->trans = NLSPR_TRNSL ;
	spr->attr = NLSPR_CENTER | NLSPR_BILINEAR ;
	if( finish_blur == 1 ) a->unk_C = 0 ;
	if( announce_no != a->no ) {
		a->no = announce_no ;
		a->cnt = 0 ;
		switch( a->no ) {
		case ANNOUNCE_BLANK :
			a->time = ALWAYS ;
			break ;
		case ANNOUNCE_CHALLENGER_1P :
		case ANNOUNCE_CHALLENGER_2P :
		case ANNOUNCE_CHALLENGER_17 :
		case ANNOUNCE_CHALLENGER_18 :
			a->time = ALWAYS ;
			break ;
		case ANNOUNCE_CONTINUE :
			a->time = ALWAYS ;
			break ;
		case ANNOUNCE_GAME_OVER :
			a->time = 240 ;
			break ;
		case ANNOUNCE_GET_READY :
			a->time = 45 ;
			break ;
		case ANNOUNCE_KO :
			a->time = 60 ;
			break ;
		case ANNOUNCE_UNK_6 :
			a->time = 60 ;
			break ;
		case ANNOUNCE_TIME_UP :
			a->time = 60 ;
			break ;
		case ANNOUNCE_WINNER :
			a->time = ALWAYS ;
			break ;
		case ANNOUNCE_YOU_LOSE :
			a->time = ALWAYS ;
			break ;
		case ANNOUNCE_REPLAY :
			a->time = ALWAYS ;
			break ;
		case ANNOUNCE_DRAW :
			a->time = 60 ;
			break ;
		case ANNOUNCE_DOUBLE_KO :
			a->time = 60 ;
			break ;
		case ANNOUNCE_SET :
			a->time = 45 ;
			break ;
		case ANNOUNCE_GREAT :
			a->time = 60 ;
			break ;
		case ANNOUNCE_GREATEST :
			a->time = 60 ;
			break ;
		case ANNOUNCE_TIME_UP_16 :
			a->time = 60 ;
			break ;
		case ANNOUNCE_FIGHT :
			a->time = 23 ;
			break ;
		case ANNOUNCE_SEMI_FINAL :
			a->time = 60 ;
			break ;
		case ANNOUNCE_FINAL_MATCH :
			a->time = 60 ;
			break ;
		case ANNOUNCE_REPLAY_SMALL :
			a->time = ALWAYS ;
			break ;
		case ANNOUNCE_NONE :
			break ;
		default :
			a->time = ALWAYS ;
		}
	}
	if( 0 < a->time ) {
		switch( a->no ) {
		case ANNOUNCE_BLANK :
			break ;
		case ANNOUNCE_CHALLENGER_1P :
		case ANNOUNCE_CHALLENGER_2P :
		case ANNOUNCE_CHALLENGER_17 :
		case ANNOUNCE_CHALLENGER_18 :
			nlSetTrnslMode( BLEND_INV_COLOR, BLEND_SRC_ALPHA ) ;
			spr->tex = 2 ;
			spr->attr = NLSPR_LEFT | NLSPR_BILINEAR ;
			uv = &announce_uv2[AUV2_CHALLENGER] ;
			spr->x = 57.0f ;
			UV_SET( spr, uv ) ;
			ANNOUNCE_PUT( spr ) ;
			break ;
		case ANNOUNCE_CONTINUE :
			nlSetTrnslMode( BLEND_INV_COLOR, BLEND_SRC_ALPHA ) ;
			spr->tex = 1 ;
			spr->y = 336.0f ;
			uv = &announce_uv[AUV_CONTINUE] ;
			UV_SET( spr, uv ) ;
			ANNOUNCE_PUT( spr ) ;
			if( cont_count <= 9 ) if( cont_count >= 0 ) {
				spr->y = 400.0f ;
				uv = &announce_uv[cont_count] ;
				UV_SET( spr, uv ) ;
				nlSprPut( spr ) ;
			}
			break ;
		case ANNOUNCE_GAME_OVER :
			nlSetTrnslMode( BLEND_INV_COLOR, BLEND_SRC_ALPHA ) ;
			spr->tex = 1 ;
			spr->y = 368.0f ;
			uv = &announce_uv[AUV_GAME_OVER] ;
			UV_SET( spr, uv ) ;
			ANNOUNCE_PUT( spr ) ;
			break ;
		case ANNOUNCE_GET_READY :
			nlSetTrnslMode( BLEND_INV_COLOR, BLEND_SRC_ALPHA ) ;
			spr->tex = 1 ;
			uv = &announce_uv[AUV_GET_READY] ;
			UV_SET( spr, uv ) ;
			ANNOUNCE_PUT( spr ) ;
			break ;
		case ANNOUNCE_KO :
			nlSetTrnslMode( BLEND_INV_COLOR, BLEND_SRC_ALPHA ) ;
			spr->tex = 2 ;
			uv = &announce_uv2[AUV2_KO] ;
			UV_SET( spr, uv ) ;
			ANNOUNCE_PUT( spr ) ;
			break ;
		case ANNOUNCE_UNK_6 :
			break ;
		case ANNOUNCE_TIME_UP :
			nlSetTrnslMode( BLEND_INV_COLOR, BLEND_SRC_ALPHA ) ;
			spr->tex = 1 ;
			uv = &announce_uv[AUV_TIME_UP] ;
			UV_SET( spr, uv ) ;
			ANNOUNCE_PUT( spr ) ;
			break ;
		case ANNOUNCE_WINNER :
			nlSetTrnslMode( BLEND_INV_COLOR, BLEND_SRC_ALPHA ) ;
			spr->tex = 1 ;
			spr->y = 360.0f ;
			uv = &announce_uv[AUV_WINNER] ;
			UV_SET( spr, uv ) ;
			ANNOUNCE_PUT( spr ) ;
			break ;
		case ANNOUNCE_YOU_LOSE :
			nlSetTrnslMode( BLEND_INV_COLOR, BLEND_SRC_ALPHA ) ;
			spr->tex = 1 ;
			spr->y = 360.0f ;
			uv = &announce_uv[AUV_YOU_LOSE] ;
			UV_SET( spr, uv ) ;
			ANNOUNCE_PUT( spr ) ;
			break ;
		case ANNOUNCE_REPLAY :
			nlSetTrnslMode( BLEND_INV_COLOR, BLEND_SRC_ALPHA ) ;
			spr->tex = 2 ;
			spr->x = 576.0f ;
			spr->y = 416.0f ;
			spr->z = 0.11f ;
			uv = &announce_uv2[AUV2_REPLAY] ;
			UV_SET( spr, uv ) ;
			spr->ang = 0 ;
			spr->alpha = 1.0f ;
			spr->trans = NLSPR_TRNSL ;
			spr->attr = NLSPR_RIGHT_BOTTOM | NLSPR_BILINEAR ;
			if( a->cnt < 60 ) {
				if( a->cnt / 6 & 1 ) nlSprPut( spr ) ;
			}
			else nlSprPut( spr ) ;
			break ;
		case ANNOUNCE_DRAW :
			nlSetTrnslMode( BLEND_INV_COLOR, BLEND_SRC_ALPHA ) ;
			spr->tex = 1 ;
			uv = &announce_uv[AUV_DRAW] ;
			UV_SET( spr, uv ) ;
			ANNOUNCE_PUT( spr ) ;
			break ;
		case ANNOUNCE_DOUBLE_KO :
			nlSetTrnslMode( BLEND_INV_COLOR, BLEND_SRC_ALPHA ) ;
			spr->tex = 1 ;
			uv = &announce_uv[AUV_DOUBLE_KO] ;
			UV_SET( spr, uv ) ;
			ANNOUNCE_PUT( spr ) ;
			break ;
		case ANNOUNCE_SET :
			if( round_num > 8 || win_need * 2 - 2 == round_no ) {
				nlSetTrnslMode( BLEND_INV_COLOR, BLEND_SRC_ALPHA ) ;
				spr->tex = 1 ;
				uv = &announce_uv[AUV_FINAL_SET] ;
				UV_SET( spr, uv ) ;
				ANNOUNCE_PUT( spr ) ;
			}
			else if( win_need * 2 - 1 == round_no ) {
				nlSetTrnslMode( BLEND_INV_COLOR, BLEND_SRC_ALPHA ) ;
				spr->tex = 2 ;
				uv = &announce_uv2[AUV2_SUDDEN_DEATH] ;
				UV_SET( spr, uv ) ;
				ANNOUNCE_PUT( spr ) ;
			}
			else {		/* the number, and SET */
				nlSetTrnslMode( BLEND_INV_COLOR, BLEND_SRC_ALPHA ) ;
				spr->tex = 1 ;
				spr->attr = NLSPR_LEFT | NLSPR_BILINEAR ;
				uv = &announce_uv[round_num + AUV_1ST] ;
				spr->x = 186.5f ;
				UV_SET( spr, uv ) ;
				ANNOUNCE_PUT( spr ) ;
				spr->x += 125.0f ;
				uv = &announce_uv[AUV_SET] ;
				UV_SET( spr, uv ) ;
				ANNOUNCE_PUT( spr ) ;
			}
			break ;
		case ANNOUNCE_GREAT :
			nlSetTrnslMode( BLEND_INV_COLOR, BLEND_SRC_ALPHA ) ;
			spr->tex = 2 ;
			uv = &announce_uv2[AUV2_GREAT] ;
			UV_SET( spr, uv ) ;
			ANNOUNCE_PUT( spr ) ;
			break ;
		case ANNOUNCE_GREATEST :
			nlSetTrnslMode( BLEND_INV_COLOR, BLEND_SRC_ALPHA ) ;
			spr->tex = 2 ;
			uv = &announce_uv2[AUV2_GREATEST] ;
			UV_SET( spr, uv ) ;
			ANNOUNCE_PUT( spr ) ;
			break ;
		case ANNOUNCE_TIME_UP_16 :
			spr->tex = 1 ;
			nlSetTrnslMode( BLEND_INV_COLOR, BLEND_SRC_ALPHA ) ;
			uv = &announce_uv[AUV_TIME_UP] ;
			UV_SET( spr, uv ) ;
			ANNOUNCE_PUT( spr ) ;
			break ;
		case ANNOUNCE_FIGHT :
			spr->tex = 1 ;
			nlSetTrnslMode( BLEND_INV_COLOR, BLEND_SRC_ALPHA ) ;
			uv = &announce_uv[AUV_FIGHT] ;
			UV_SET( spr, uv ) ;
			ANNOUNCE_PUT( spr ) ;
			break ;
		case ANNOUNCE_SEMI_FINAL :
			nlSetTrnslMode( BLEND_INV_COLOR, BLEND_SRC_ALPHA ) ;
			spr->tex = 1 ;
			uv = &announce_uv[AUV_SEMI_FINAL] ;
			UV_SET( spr, uv ) ;
			ANNOUNCE_PUT( spr ) ;
			break ;
		case ANNOUNCE_FINAL_MATCH :
			nlSetTrnslMode( BLEND_INV_COLOR, BLEND_SRC_ALPHA ) ;
			spr->tex = 1 ;
			uv = &announce_uv[AUV_FINAL_MATCH] ;
			UV_SET( spr, uv ) ;
			ANNOUNCE_PUT( spr ) ;
			break ;
		case ANNOUNCE_REPLAY_SMALL :
			nlSetTrnslMode( BLEND_INV_COLOR, BLEND_SRC_ALPHA ) ;
			spr->tex = 0x140 ;
			uv = &announce_uv2[AUV2_PICTURE] ;
			UV_SET( spr, uv ) ;
			spr->sx *= 0.6f ;
			spr->sy *= 0.6f ;
			spr->attr = NLSPR_LEFT_TOP | NLSPR_BILINEAR ;
			spr->x = 125.3f ;
			spr->y = 48.0f ;
			spr->y = 256.0f ;
			spr->x -= 4.0f ;
			if( a->cnt / 12 & 1 ) nlSprPut( spr ) ;
			spr->tex = 2 ;
			uv = &announce_uv2[AUV2_REPLAY] ;
			spr->x += 222.0f ;
			spr->x += 8.0f ;
			UV_SET( spr, uv ) ;
			spr->sx *= 0.6f ;
			spr->sy *= 0.6f ;
			if( a->cnt / 12 & 1 ) nlSprPut( spr ) ;
			break ;
		case ANNOUNCE_NONE :
			break ;
		}
	}
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	if( a->time > 0 && a->time < ALWAYS ) a->time -- ;
	if( a->time > 0 ) a->cnt ++ ;
	if( a->time <= 0 ) {
		a->time = -1 ;
		a->cnt = 0 ;
	}
}

void announce_time_set( Sint32 no, Sint32 time )
{
	if( no == announce.no && announce.time > 0 ) announce.time = time ;
}

/* the row a side's message goes in: its own, or the first free one */
Sint32 msg_row_get( Sint32 pl, Sint32 no )
{
	Sint32 i, row ;

	row = 0 ;
	for( i = 0 ; i < MSG_ROW_MAX ; i ++ ) {
		if( no == msg_row[pl].no[i] ) return i ;
	}
	for( i = 0 ; i < MSG_ROW_MAX ; i ++ ) {
		if( msg_row[pl].no[i] == ROW_FREE ) {
			msg_row[pl].no[i] = no ;
			return i ;
		}
	}
	if( row >= MSG_ROW_MAX ) row = 0 ;		/* none is free: the top one, kept inside the table */
	return row ;
}

/* the pieces of a life bar, as it breaks */
BREAK_POS break_pos[91] = {
	{ -0.4725f, 0.0155f, 0 }, { -0.4975f, -0.007f, 1 }, { -0.47f, -0.002f, 2 },
	{ -0.49f, -0.017f, 3 }, { -0.4425f, -0.002f, 4 }, { -0.455f, -0.02f, 5 },
	{ -0.4125f, 0.015f, 6 }, { -0.415f, -0.002f, 7 }, { -0.4125f, -0.015f, 8 },
	{ -0.375f, 0.007f, 9 }, { -0.3825f, -0.017f, 10 }, { -0.3375f, 0.018f, 11 },
	{ -0.3425f, -0.005f, 12 }, { -0.34f, -0.022f, 13 }, { -0.305f, 0.015f, 14 },
	{ -0.3225f, -0.002f, 15 }, { -0.28f, 0.007f, 16 }, { -0.295f, -0.005f, 17 },
	{ -0.295f, -0.015f, 18 }, { -0.27f, -0.015f, 19 }, { -0.255f, 0.017f, 20 },
	{ -0.25f, 0.0f, 21 }, { -0.225f, -0.01f, 22 }, { -0.2275f, -0.02f, 23 },
	{ -0.2175f, 0.02f, 24 }, { -0.205f, 0.0f, 25 }, { -0.185f, -0.013f, 26 },
	{ -0.195f, -0.022f, 27 }, { -0.1775f, 0.02f, 28 }, { -0.1875f, 0.012f, 29 },
	{ -0.1675f, 0.0f, 30 }, { -0.1525f, -0.013f, 31 }, { -0.15f, 0.018f, 32 },
	{ -0.14f, 0.007f, 33 }, { -0.13f, -0.012f, 34 }, { -0.12f, 0.015f, 35 },
	{ -0.1075f, -0.001f, 36 }, { -0.1025f, -0.018f, 37 }, { -0.0675f, 0.022f, 38 },
	{ -0.08f, 0.012f, 39 }, { -0.0825f, -0.001f, 40 }, { -0.05f, 0.0f, 41 },
	{ -0.0625f, -0.02f, 42 }, { -0.04f, 0.02f, 43 }, { -0.03f, 0.012f, 44 },
	{ -0.035f, -0.02f, 45 }, { -0.01f, 0.015f, 46 }, { 0.0f, -0.002f, 47 },
	{ -0.01f, -0.02f, 48 }, { 0.04f, 0.015f, 49 }, { 0.045f, 0.002f, 50 },
	{ 0.03f, -0.01f, 51 }, { 0.035f, -0.02f, 52 }, { 0.0725f, 0.017f, 53 },
	{ 0.09f, -0.007f, 54 }, { 0.0675f, -0.012f, 55 }, { 0.1025f, 0.005f, 56 },
	{ 0.125f, 0.013f, 57 }, { 0.12f, -0.01f, 58 }, { 0.115f, -0.02f, 59 },
	{ 0.155f, 0.015f, 60 }, { 0.1475f, -0.007f, 61 }, { 0.145f, -0.02f, 62 },
	{ 0.1875f, 0.01f, 63 }, { 0.185f, -0.013f, 64 }, { 0.2225f, 0.018f, 65 },
	{ 0.2275f, 0.0f, 66 }, { 0.2275f, -0.012f, 67 }, { 0.215f, -0.02f, 68 },
	{ 0.26f, 0.008f, 69 }, { 0.2575f, -0.02f, 70 }, { 0.295f, 0.015f, 71 },
	{ 0.3225f, 0.01f, 72 }, { 0.2925f, -0.012f, 73 }, { 0.325f, -0.023f, 74 },
	{ 0.38f, 0.02f, 75 }, { 0.3675f, 0.007f, 76 }, { 0.3425f, -0.01f, 77 },
	{ 0.38f, -0.008f, 78 }, { 0.3675f, -0.02f, 79 }, { 0.4075f, 0.02f, 80 },
	{ 0.41f, -0.012f, 81 }, { 0.3975f, -0.02f, 82 }, { 0.4225f, -0.002f, 83 },
	{ 0.435f, 0.018f, 84 }, { 0.4475f, 0.002f, 85 }, { 0.45f, -0.016f, 86 },
	{ 0.4725f, 0.01f, 87 }, { 0.4925f, 0.018f, 88 }, { 0.4875f, -0.012f, 89 },
	{ 0.49f, -0.02f, 90 }
} ;

/* The two bars' matrices: the view's height and width at a depth of 0.2, and from them a bar's size and place. */
Sint32 bar_break_init( void )
{
	Float w, h, x, size, wx ;
	BREAK_PART *p, *q ;
	Sint32 i, a ;

	x = nlTan( 0x1000 ) ;
	h = x ;
	h *= 0.4f ;
	x *= 640.0f / 480.0f ;
	a = nlArcTan( x ) ;
	x = nlTan( a ) ;
	x *= 0.2f ;
	w = x * 2.0f ;
	size = w * ( 264.0f * ( 1.0f / 640.0f ) ) ;
	nlPushMatrix( NULL ) ;
	nlUnitMatrix() ;
	/* the bar's middle, left of the screen's: worked out in the call, and kept for the other side */
	nlTranslate( -( wx = w * 182.0f, x = wx * ( 1.0f / 640.0f ) ), h * ( 204.5f * ( 1.0f / 480.0f ) ), 0.0f ) ;
	nlTranslate( 0.0f, 0.0f, -0.2f ) ;
	nlScale( size, size, size ) ;
	mtx_store_d( &break_mtx_1p ) ;
	nlUnitMatrix() ;
	nlTranslate( x, h * ( 204.5f * ( 1.0f / 480.0f ) ), 0.0f ) ;
	nlTranslate( 0.0f, 0.0f, -0.2f ) ;
	nlScale( size, size, size ) ;
	mtx_store_d( &break_mtx_2p ) ;
	nlPopMatrix( 1 ) ;
	bar_break[0].mtx = &break_mtx_1p ;
	bar_break[1].mtx = &break_mtx_2p ;
	p = bar_break[0].part ;
	q = bar_break[1].part ;
	for( i = BREAK_MAX ; i > 0 ; i --, p ++, q ++ ) {
		p->pos.x = q->pos.x = 0.0f ;
		p->pos.y = q->pos.y = 0.0f ;
		p->pos.z = q->pos.z = 0.0f ;
		p->rx = q->rx = 0 ;
		p->ry = q->ry = 0 ;
		p->add.x = q->add.x = 0.0f ;
		p->add.y = q->add.y = 0.0f ;
		p->add.z = q->add.z = 0.0f ;
		p->add_rx = q->add_rx = 0 ;
		p->add_ry = q->add_ry = 0 ;
	}
	bar_break[0].on = 0 ;
	bar_break[0].side = 0 ;
	bar_break[1].on = 0 ;
	bar_break[1].side = 1 ;
	return 1 ;
}

Sint32 bar_break_set( Sint32 pl )
{
	BAR_BREAK *b ;
	BREAK_PART *p ;
	Sint32 i ;

	b = &bar_break[pl & 1] ;
	b->on = 1 ;
	b->cnt = 0 ;
	p = b->part ;
	for( i = BREAK_MAX ; i > 0 ; i --, p ++ ) {
		p->pos.x = p->pos.y = p->pos.z = 0.0f ;
		p->rx = p->ry = 0 ;
		p->add.x = p->add.y = p->add.z = 0.0f ;
		p->add_rx = p->add_ry = 0 ;
	}
	return 1 ;
}

#define BREAK_MOVE( p ) { \
	( p )->pos.x += ( p )->add.x ; \
	( p )->pos.y += ( p )->add.y ; \
	( p )->pos.z += ( p )->add.z ; \
	( p )->rx += ( p )->add_rx ; \
	( p )->ry += ( p )->add_ry ; \
	( p )->add.y += -0.0005f ; \
}

Sint32 bar_break_disp( void )
{
	VECTOR dir ;
	BAR_BREAK *b ;
	BREAK_PART *p ;
	const BREAK_POS *pos ;
	MATRIX *mtx ;
	Float alpha ;
	Sint32 i, j, n ;

	if( !bar_break[0].on && !bar_break[1].on ) return 0 ;
	dir.x = nlSin( 0 ) * nlCos( 0 ) ;
	dir.y = nlSin( 0 ) ;
	dir.z = nlCos( 0 ) * nlCos( 0 ) ;
	nlObjPutSetFadeColor( 1.0f, 1.0f, 1.0f ) ;
	nlObjPutSetGlobalAmbience( 0.7f ) ;
	nlObjPutSetLightDirectionF( dir.x, dir.y, dir.z ) ;
	nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	cam_view_set( 0x7FFFFFFF ) ;
	if( !game_hold ) {
		for( i = 0, b = bar_break ; i < PL_MAX ; i ++, b ++ ) {
			if( !b->on ) continue ;
			if( b->cnt <= 15 ) {
				if( b->side ) n = b->cnt * BREAK_STEP ;
				else n = 15 * BREAK_STEP - b->cnt * BREAK_STEP ;
				for( p = &b->part[n], j = 0 ; j < BREAK_STEP ; j ++, p ++ ) {
					if( n + j >= BREAK_MAX ) break ;
					if( n + j < 0 ) continue ;
					p->add.x = nlRandom() * 0.01f + -0.005f ;
					p->add.y = nlRandom() * 0.01f ;
					p->add.z = 0.0f ;
					p->add_rx = nlRand() % 3640 - 1820 ;
					p->add_ry = nlRand() % 3640 - 1820 ;
				}
			}
			b->cnt ++ ;
			if( b->cnt > 60 ) b->on = 0 ;
		}
		for( i = 0, b = bar_break ; i < PL_MAX ; i ++, b ++ ) {
			if( !b->on ) continue ;
			if( b->side ) {
				p = b->part ;
				n = ( b->cnt + 1 ) * BREAK_STEP ;
				n = n > BREAK_MAX ? BREAK_MAX : n ;
				for( j = n ; j > 0 ; j --, p ++ ) BREAK_MOVE( p ) ;
			}
			else {
				n = ( b->cnt + 1 ) * BREAK_STEP ;
				n = n > BREAK_MAX ? BREAK_MAX : n ;
				for( j = n, p = &b->part[BREAK_MAX - n] ; j > 0 ; j --, p ++ ) BREAK_MOVE( p ) ;
			}
		}
	}
	for( i = 0, b = bar_break ; i < PL_MAX ; i ++, b ++ ) {
		if( !b->on ) continue ;
		if( b->cnt < 30 ) alpha = 1.0f ;
		else if( b->cnt >= 60 ) alpha = 0.0f ;
		else {
			alpha = ( b->cnt - 30 ) * ( 1.0f / 30.0f ) ;
			alpha = 1.0f - alpha ;
		}
		mtx = b->mtx ;
		for( p = b->part, pos = break_pos, j = BREAK_MAX ; j > 0 ; j --, pos ++, p ++ ) {
			mtx_load_d( mtx ) ;
			nlTranslate( pos->x + p->pos.x, pos->y + p->pos.y, p->pos.z ) ;
			mtx_rot_x( p->rx ) ;
			mtx_rot_y( p->ry ) ;
			obj_put_lit_a( fix_obj[pos->no], alpha ) ;
		}
	}
	cam_view_set( camera_no() ) ;
	return 1 ;
}
