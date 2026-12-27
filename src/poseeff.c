/* What flies about a fighter in a pose or a motion: its file's extra models, sent round it, in to it
   and out from it, the bubbles of one stage, and the shine of Zack's hands. A motion asks for one by
   number. There is one set for each side, and one for a tag battle's partner. */
#include "types.h"
#include "chr_id.h"
#include "sega.h"
#include "gamenow.h"
#include "stg_id.h"
#include "player.h"
#include "partner.h"
#include "plwork.h"
#include "matrix.h"
#include "file.h"
#include "modelobj.h"
#include "pldraw.h"
#include "poseeff.h"
#include "camera.h"
#include "stgnow.h"
#include "angle.h"

#define BIT_MAX			16
#define RING_BIT_MAX	8		/* in the kinds from 5 to 8 */
#define SWING_MAX		36
#define BUBBLE_OBJ		208		/* the stage's model for one */

/* EFF.step */
#define EFF_OFF		0
#define EFF_NEW		1
#define EFF_RUN		2
#define EFF_AGAIN	3

/* BIT.mode. A kind that goes round the fighter: */
#define BIT_OFF		0		/* not in use, for every kind */
#define BIT_ROUND	1		/* goes round */
#define BIT_AWAY	2		/* let go; old is what cuts its speed */
#define BIT_WIDEN	3		/* goes round, farther and farther out */
#define BIT_DRIFT	4		/* let go, and turns back: once, for EFF_TRAIL twice */
#define BIT_CLOSE	5		/* goes round again, closing in: EFF_CLOSE */

#define BIT_ON		1		/* a bubble, drawn */

/* a kind that comes in: */
#define IN_ROUND	1		/* goes round at its height */
#define IN_COME		2		/* comes in as it goes round */
#define IN_AWAY		3		/* flies straight off */
#define IN_ROUND2	5		/* round once more */
#define IN_RISE		6		/* round and up */
#define IN_HIGH		7		/* high over the fighter, round and up */
#define IN_SPREAD	8		/* and then outwards */
#define IN_LAST		9		/* round for a few last frames */

/* BIT.step of a bubble */
#define BUBBLE_NEW		0
#define BUBBLE_GROW		1
#define BUBBLE_FLOAT	2		/* up, round the fighter */
#define BUBBLE_FADE		3
#define BUBBLE_END		-1

/* one of the things that fly */
typedef struct BIT {
	Sint8	mode;			/* 0x00: how it moves (BIT_, IN_) */
	Sint8	time;			/* 0x01: frames left of that */
	Sint8	wait;			/* 0x02: frames before it starts */
	Sint8	step;			/* 0x03: BUBBLE_; how often BIT_DRIFT has turned back */
	Sint8	swing;			/* 0x04: its place in swing_tbl */
	Sint32	*obj;			/* 0x08 */
	struct TURN	*turn;		/* 0x0C */
	VECTOR	pos;			/* 0x10: from the fighter's place */
	VECTOR	v;				/* 0x1C: z is how far out it is while it goes round */
	VECTOR	old;			/* 0x28: where it was; once let go, what x and z of v are cut by */
	Float	fall;			/* 0x34 */
	Float	add;			/* 0x38 */
	Sint16	ang_x, ang_y, ang_z;	/* 0x3C */
	Sint16	ang_add;		/* 0x42 */
} BIT;

/* how fast one goes round */
typedef struct TURN {
	Sint32	speed;			/* 0x0 */
	Sint32	add;			/* 0x4 */
	Sint32	max;			/* 0x8 */
} TURN;

#define EFF_ASKED	2		/* EFF.on: asked for, and not begun */

typedef struct EFF {
	Uint8	on;				/* 0x00: 1, or EFF_ASKED */
	Uint8	chr;			/* 0x01 */
	Uint8	slot;			/* 0x02 */
	Sint8	side;			/* 0x03: 1 with the other foot */
	BIT		*bit;			/* 0x04 */
	VECTOR	pos;			/* 0x08: where the fighter was then */
	Float	*x, *z;			/* 0x14: and where it is */
	Sint16	time;			/* 0x1C */
	Sint16	ang;			/* 0x1E */
	Sint8	kind;			/* 0x20: EFF_ */
	Sint8	step;			/* 0x21: EFF_NEW and on */
} EFF;

static EFF eff[EFF_WORK_MAX] ;
static BIT eff_bit[EFF_WORK_MAX][BIT_MAX] ;
static TURN eff_turn[EFF_WORK_MAX][BIT_MAX] ;
static Uint8 eff_keep ;			/* one just asked for is kept if its fighter is the same */

/* the tilt of one as it turns over */
static Sint16 swing_tbl[SWING_MAX] = {
	0x3000, 0x2F00, 0x2E00, 0x2A00, 0x2600, 0x2000, 0x1A00, 0x1200, 0x0900, 0x0000, 0xF700, 0xEE00,
	0xE600, 0xE000, 0xDA00, 0xD600, 0xD200, 0xD100, 0xD000, 0xD100, 0xD200, 0xD600, 0xDA00, 0xE000,
	0xE600, 0xEE00, 0xF700, 0x0000, 0x0900, 0x1200, 0x1A00, 0x2000, 0x2600, 0x2A00, 0x2E00, 0x2F00,
} ;

/* which of the fighter's extra models each thing that flies is */
static Uint8 rise_obj[] = {
	0, 1, 2, 0, 1, 2, 0, 1, 2, 0, 1, 2,
	0, 1, 2, 0, 1, 2, 0, 1, 2, 0, 1, 2,
} ;
static Uint8 in_obj[] = {
	2, 1, 0, 2, 1, 0, 2, 1, 0, 2, 1, 0,
	2, 1, 0, 2, 1, 0, 2, 1, 0, 2, 1, 0,
} ;
static Uint8 trail_obj[] = {
	2, 1, 2, 0, 2, 1, 2, 0, 2, 1, 2, 0,
	2, 1, 2, 0, 2, 1, 2, 0, 2, 1, 2, 0,
} ;

static Uint8 trail_wait[BIT_MAX] = {
	4, 7, 8, 10, 11, 12, 15, 19, 25, 28, 31, 34, 37, 40, 43, 46,
} ;
static Float follow_rate[RING_BIT_MAX] = {
	0.035f * 0, 0.035f * 1, 0.035f * 3, 0.035f * 6, 0.035f * 10, 0.035f * 15, 0.035f * 21, 0.035f * 28,
} ;

/* by the fighter, or the side it stands */
static Sint16 in_ang[] = { 0x4500, 0x2400 } ;
static Sint16 near_turn_z[] = { 0xE000, 0x2000 } ;
static Sint16 near_turn[] = { 0x0200, 0xFE00 } ;
static Sint16 near_turn2[] = { 0x0800, 0xF800 } ;
static Sint16 near_turn3[] = { 0x1800, 0xE800 } ;
static Sint16 follow_turn[] = { 0x2000, 0xE000 } ;
static Sint16 spread_turn[] = { 0x0200, 0xFE00 } ;
static Sint16 rise_ang[] = { 0x9200, 0x4200 } ;

/* by whether it is an odd one */
static Float out_y[] = { -0.015f, 0.015f } ;
static Float out_fall[] = { 0.0005f, 0.0f } ;
static Float out_cut[] = { 0.97f, 1.01f } ;

static Sint16 turn_speed[] = { 0xFF00, 0x0100 } ;
static Sint16 turn_max[] = { 0xF000, 0x1000 } ;
static Sint16 away_speed[][2] = { { 0xFF00, 0x0100 }, { 0xFF00, 0x0100 } } ;
static Float away_add[][2] = { { -128.0f, 128.0f }, { -64.0f, 64.0f } } ;
static Sint16 away_max[][2] = { { 0x1000, 0x1000 }, { 0x0555, 0x0555 } } ;
static Float last_v[] = { 0.025f, -0.025f } ;
static Float last_cut[] = { 0.001f, -0.001f } ;
static Float away_y[] = { 0.0f, 0.0016f, 0.0032f, 0.0048f, 0.0064f, 0.008f, 0.0096f, 0.0112f } ;
static Float away_y2[] = { 0.0f, 0.0008f, 0.00126f, 0.0024f, 0.0032f, 0.004f, 0.0048f, 0.0056f } ;
static Sint16 trail_speed[] = { 0xFA00, 0x0600 } ;
static Sint16 again_speed[] = { 0x8000, 0x8000 } ;
static Uint8 trail_time[] = { 10, 2 } ;
static Uint8 trail_step[] = { 0, 2 } ;

/* the four ways the things of EFF_TRAIL go */
static Float trail_vx[] = { 0.0f, 0.0f, -0.0f, -0.0f } ;
static Float trail_vz[] = { 0.0f, -0.0f, -0.0f, 0.0f } ;
static Float trail_ax[] = { 0.001f, 0.001f, -0.001f, -0.001f } ;
static Float trail_az[] = { 0.001f, -0.001f, -0.001f, 0.001f } ;

#pragma inline( eff_shine_ck )

static void eff_clear( Sint32 no ) ;
void eff_draw( EFF *p ) ;
void eff_in_draw( EFF *p ) ;
void eff_shine_draw( EFF *p ) ;
void eff_in_set( Sint32 no, EFF *p ) ;
void eff_in_move( EFF *p ) ;
void eff_in_step( EFF *p ) ;
void eff_bit_set( Sint32 no, EFF *p ) ;
void eff_move( EFF *p ) ;
void eff_step( EFF *p ) ;
Sint32 eff_shine_ck( EFF *p ) ;
void eff_bubble( Sint32 no, EFF *p ) ;

/* every set off */
void pose_eff_init( void )
{
	Sint32 i ;

	eff_keep = 0 ;
	for( i = 0 ; i <= EFF_WORK_MAX - 1 ; i ++ ) eff_clear( i ) ;
}

/* the same, but a set just asked for stays if its fighter is still the one it was asked for */
void pose_eff_reset( void )
{
	Sint32 i ;

	eff_keep = 1 ;
	for( i = 0 ; i <= EFF_WORK_MAX - 1 ; i ++ ) eff_clear( i ) ;
	eff_keep = 0 ;
}

/* one set off */
void pose_eff_clear( Sint32 no )
{
	eff_keep = 0 ;
	eff_clear( no ) ;
}

/* nothing calls it */
void eff_clear_all( void )
{
	Sint32 i ;

	for( i = 0 ; i <= EFF_WORK_MAX - 1 ; i ++ ) eff_clear( i ) ;
}

/* a set off, and its things given their turns; with eff_keep, one just asked for stays */
static void eff_clear( Sint32 no )
{
	EFF *p ;
	BIT *q ;
	TURN *t ;
	Sint32 i, chr, slot ;

	p = &eff[no] ;
	q = eff_bit[no] ;
	p->bit = q ;
	for( i = 0, t = eff_turn[no] ; i < BIT_MAX ; i ++, q ++, t = t + 1 ) q->turn = t ;
	if( eff_keep == 1 && p->on == EFF_ASKED ) {
		if( no < PL_MAX ) {
			chr = pl_info[no].chr ;
			slot = pl_info[no].slot ;
		}
		else {
			chr = tag_work.chr ;
			slot = tag_work.slot ;
		}
		if( p->chr == chr && p->slot == slot ) {
			p->on = 1 ;
			return ;
		}
	}
	p->on = 0 ;
	p->chr = 0xFF ;
	p->slot = 0xFF ;
	p->kind = 0 ;
	p->step = EFF_OFF ;
}

/* whether the hand shines, for a kind that is a shine's; 0 for the others */
Sint32 pose_eff_shine_ck( Sint32 no, Sint32 kind )
{
	EFF *p ;
	Sint32 ret = 0 ;

	p = &eff[no] ;
	if( p->on ) {
		switch( kind ) {
		case EFF_SHINE:
		case EFF_SHINE_OFF:
			ret = eff_shine_ck( p ) ;
			break ;
		}
	}
	return ret ;
}
/* asks for a set at the fighter's place; a shine that is on is turned off, and on the
   firefly stage EFF_IN_FOLLOW becomes EFF_BUBBLE */
Sint32 pose_eff_set( Sint32 no, Sint32 kind )
{
	EFF *p ;
	PL_INFO *pl ;

	p = &eff[no] ;
	p->on = EFF_ASKED ;
	switch( kind ) {
	case EFF_SHINE:
		if( p->kind == EFF_SHINE ) kind = EFF_SHINE_OFF ;
		break ;
	case EFF_IN_FOLLOW:
		if( STG_NOW == STG_FIREFLY ) kind = EFF_BUBBLE ;
		break ;
	}
	p->kind = kind ;
	p->step = EFF_NEW ;
	if( no < PL_MAX ) {
		pl = &pl_info[no] ;
		if( move_foot[no] == +1 ) p->side = 1 ;
		else p->side = 0 ;
		p->pos.x = pl->x ;
		p->pos.y = pl->y ;
		p->pos.z = pl->z ;
		p->x = &pl->x ;
		p->z = &pl->z ;
		p->chr = pl->chr ;
		p->slot = pl->slot ;
	}
	else {
		if( tag_work.flip ) p->side = 1 ;
		else p->side = 0 ;
		p->pos.x = tag_work.pos.x ;
		p->pos.y = tag_work.pos.y ;
		p->pos.z = tag_work.pos.z ;
		p->x = &tag_work.pos.x ;
		p->z = &tag_work.pos.z ;
		p->chr = tag_work.chr ;
		p->slot = tag_work.slot ;
	}
	return kind ;
}

/* turns a shine on or off */
#pragma inline( eff_shine_set )
static void eff_shine_set( EFF *p )
{
	if( p->step == EFF_NEW ) {
		if( p->kind == EFF_SHINE ) p->step = EFF_RUN ;
		else if( p->kind == EFF_SHINE_OFF ) p->step = EFF_OFF ;
	}
}

/* a shine doesn't move: only the hand's model changes (hand_shine_ck) */
#pragma inline( eff_shine_move )
static void eff_shine_move( EFF *p )
{
}

#pragma inline( eff_shine_step )
static void eff_shine_step( EFF *p )
{
}

/* a set's frame: begins it if it was just asked for, moves and draws what flies, and goes on to its next step */
void pose_eff_main( Sint32 no )
{
	EFF *p ;

	p = &eff[no] ;
	if( p->on <= 0 || p->on >= 3 ) return ;
	p->on = 1 ;
	switch( p->kind ) {
	case EFF_IN:
	case EFF_IN_NEAR:
	case EFF_IN_FOLLOW:
	case EFF_IN_HIGH:
		eff_in_set( no, p ) ;
		if( p->step != EFF_OFF ) {
			if( game_hold == 0 ) eff_in_move( p ) ;
			eff_in_draw( p ) ;
			if( game_hold == 0 ) eff_in_step( p ) ;
		}
		break ;
	case EFF_RISE:
	case EFF_CLOSE:
	case EFF_TRAIL:
	case EFF_TRAIL_FAST:
		eff_bit_set( no, p ) ;
		if( p->step != EFF_OFF ) {
			if( game_hold == 0 ) eff_move( p ) ;
			eff_draw( p ) ;
			if( game_hold == 0 ) eff_step( p ) ;
		}
		break ;
	case EFF_SHINE:
	case EFF_SHINE_OFF:
		eff_shine_set( p ) ;
		if( p->step != EFF_OFF ) {
			if( game_hold == 0 ) eff_shine_move( p ) ;
			if( game_hold == 0 ) eff_shine_step( p ) ;
		}
		break ;
	case EFF_BUBBLE:
		eff_bubble( no, p ) ;
		break ;
	}
}

/* draws the kinds that start round the fighter (EFF_RISE to EFF_TRAIL_FAST) */
void eff_draw( EFF *p )
{
	BIT *q ;
	Sint32 i, follow ;
	Float x, z ;

	mtx_load_d( &view_mtx ) ;
	nlTranslateV( &p->pos ) ;
	mtx_store_d( &env_mtx ) ;
	if( p->kind == EFF_CLOSE ) {
		x = *p->x - p->pos.x ;
		z = *p->z - p->pos.z ;
		follow = 1 ;
	}
	else follow = 0 ;
	nlObjPutSetTrnslMode( BLEND_ONE, BLEND_ONE ) ;
	for( i = BIT_MAX, q = p->bit ; i > 0 ; q ++, i -- ) {
		if( q->mode && q->wait == 0 ) {
			mtx_load_d( &env_mtx ) ;
			nlTranslateV( &q->pos ) ;
			if( follow ) nlTranslate( x, 0.0f, z ) ;
			if( q->mode == BIT_DRIFT ) {
				mtx_rot_x( swing_tbl[q->swing] ) ;
				mtx_rot_y( q->ang_y ) ;
				mtx_rot_z( q->ang_z ) ;
				if( game_hold == 0 ) {
					q->ang_y += 0x800 ;
					q->ang_z += 0x800 ;
					q->swing ++ ;
					if( q->swing >= SWING_MAX ) q->swing = 0 ;
				}
			}
			else {
				mtx_rot_x( q->ang_x ) ;
				mtx_rot_y( swing_tbl[q->swing] ) ;
				mtx_rot_z( q->ang_z ) ;
				if( game_hold == 0 ) {
					if( q->ang_x < DEG( 45 ) ) q->ang_x += 0x800 ;
					q->swing ++ ;
					if( q->swing >= SWING_MAX ) q->swing = 0 ;
				}
			}
			obj_put_lit( q->obj ) ;
		}
	}
}

/* draws the kinds that come in (EFF_IN to EFF_IN_HIGH) */
void eff_in_draw( EFF *p )
{
	BIT *q ;
	Sint32 i, follow ;
	Float r ;
	Float x, z ;

	mtx_load_d( &view_mtx ) ;
	nlTranslateV( &p->pos ) ;
	mtx_store_d( &env_mtx ) ;
	if( p->kind == EFF_IN_FOLLOW ) {
		x = *p->x - p->pos.x ;
		z = *p->z - p->pos.z ;
		follow = 1 ;
	}
	else follow = 0 ;
	q = p->bit ;
	for( i = 0 ; i < RING_BIT_MAX ; i ++ ) {
		if( q->mode && q->wait == 0 ) {
			mtx_load_d( &env_mtx ) ;
			nlTranslateV( &q->pos ) ;
			if( follow ) {
				r = follow_rate[i] ;
				nlTranslate( x * r, 0.0f, z * r ) ;
			}
			mtx_rot_x( swing_tbl[q->swing] ) ;
			mtx_rot_y( q->ang_y ) ;
			mtx_rot_z( q->ang_z ) ;
			if( !game_hold ) {
				q->ang_z += 0x800 ;
				q->swing = q->swing + 1 ;
				if( q->swing >= SWING_MAX ) q->swing = 0 ;
			}
			obj_put_lit( q->obj ) ;
		}
		q ++ ;
	}
}

/* draws nothing: the hand's own model shows the shine */
void eff_shine_draw( EFF *p )
{
}

/* the kinds that come in: puts the eight in their places, when the set is new */
void eff_in_set( Sint32 no, EFF *p )
{
	BIT *q ;
	const Uint8 *obj ;
	Sint32 i, side, mode, time, wait_add, turn, turn_z, wait, ang, ang_z ;
	Float add, up, r ;

	if( p->step == EFF_NEW ) {
		p->step = EFF_RUN ;
		mode = IN_COME ;
		if( p->kind == EFF_IN ) {
			time = 40 ;
			wait_add = 3 ;
			obj = in_obj ;
			add = 0.1f ;
			up = 0.0f ;
			r = 0.1f * 40.0f + 0.4f ;
			turn = DEG( 45 ) ;
			turn_z = DEG( 45 ) ;
		}
		else if( p->kind == EFF_IN_NEAR ) {
			obj = in_obj ;
			time = 20 ;
			wait_add = 3 ;
			add = 0.1f ;
			up = 0.0f ;
			r = 0.1f * 20.0f + 0.4f ;
			turn = -DEG( 45 ) ;
			turn_z = near_turn_z[side] ;		/* side is never set, here or below, though HAYABUSA's scripts ask for EFF_IN_NEAR and EFF_IN_FOLLOW */
		}
		else if( p->kind == EFF_IN_FOLLOW ) {
			obj = rise_obj ;
			time = 15 ;
			wait_add = 0 ;
			add = 0.1f ;
			up = 0.0f ;
			r = 0.1f * 15.0f + 0.2f ;
			turn = DEG( 45 ) ;
			turn_z = DEG( 45 ) ;
		}
		else if( p->kind == EFF_IN_HIGH ) {
			obj = rise_obj ;
			mode = IN_HIGH ;
			time = 20 ;
			wait_add = 1 ;
			add = 0.0f ;
			up = 0.089f ;
			r = 0.3f ;
			turn = DEG( 45 ) ;
			turn_z = DEG( 45 ) ;
		}
		wait = 0 ;
		ang = 0 ;
		ang_z = 0 ;
		q = p->bit ;
		for( i = 0 ; i < RING_BIT_MAX ; q = q + 1, obj ++, i ++ ) {
			q->mode = mode ;
			q->wait = wait ;
			q->time = time ;
			q->obj = chr_obj[p->slot][draw_extra[p->slot][*obj]] ;
			q->step = 0 ;
			q->fall = 0.0f ;
			q->add = add ;
			q->v.x = 0.0f ;
			q->v.y = up ;
			q->v.z = r ;
			q->old.x = 0.0f ;
			q->old.y = 0.0f ;
			q->old.z = 0.0f ;
			q->swing = nlRand() & 31 ;
			q->ang_x = 0 ;
			q->ang_z = ang_z ;
			if( p->kind == EFF_IN_HIGH ) {
				q->ang_y = ang ;
				q->ang_add = follow_turn[side] ;
				q->pos.x = 0.0f ;
				q->pos.y = i * 0.2f + 4.5f ;
				q->pos.z = 0.0f ;
			}
			else {
				if( p->kind == EFF_IN ) {
					q->ang_y = in_ang[no] + ang ;
					q->ang_add = -0x200 ;
				}
				else if( p->kind == EFF_IN_NEAR ) {
					q->ang_add = near_turn[side] ;
					if( side == 0 ) q->ang_y = 0x2800 + ang ;
					else q->ang_y = -DEG( 180 ) - ang ;
				}
				else if( p->kind == EFF_IN_FOLLOW ) {
					q->ang_y = ang ;
					q->ang_add = follow_turn[side] ;
				}
				q->pos.x = fsca_cos( q->ang_y ) * q->v.z ;
				q->pos.z = fsca_sin( q->ang_y ) * q->v.z ;
				q->pos.y = 0.0f ;
			}
			wait += wait_add ;
			ang += turn ;
			ang_z += turn_z ;
		}
	}
	else if( p->step == EFF_AGAIN ) p->on = 0 ;
}

/* the kinds that come in: moves each by its mode (IN_) */
void eff_in_move( EFF *p )
{
	BIT *q ;
	Sint32 i ;

	q = p->bit ;
	for( i = 0 ; i < RING_BIT_MAX ; i ++, q ++ ) {
		if( !q->wait ) switch( q->mode ) {
		case IN_COME:
			q->v.z -= q->add ;
			q->ang_y += q->ang_add ;
			q->pos.x = fsca_cos( q->ang_y ) * q->v.z ;
			q->pos.z = fsca_sin( q->ang_y ) * q->v.z ;
			break ;
		case IN_HIGH:
		case IN_SPREAD:
		case IN_RISE:
		case IN_LAST:
		case IN_ROUND:
		case IN_ROUND2:
			q->old.x = q->pos.x ;
			q->old.y = q->pos.y ;
			q->old.z = q->pos.z ;
			q->ang_y += q->ang_add ;
			q->v.z += q->add ;
			q->pos.x = fsca_cos( q->ang_y ) * q->v.z ;
			q->pos.y += q->v.y ;
			if( 0.0f >= q->pos.y ) {
				q->pos.y = 0.0f ;
				q->v.y = 0.0f ;
			}
			q->pos.z = fsca_sin( q->ang_y ) * q->v.z ;
			break ;
		case IN_AWAY:
			q->pos.x += q->v.x ;
			q->pos.y += q->v.y ;
			q->pos.z += q->v.z ;
			if( 0.0f >= q->pos.y ) {
				q->pos.y = 0.0f ;
				q->v.y = 0.0f ;
			}
			break ;
		}
	}
}

/* the kinds that come in: counts each one's time, and gives it its next mode */
void eff_in_step( EFF *p )
{
	BIT *q ;
	Sint16 side, time2 ;
	Sint32 i, end, next, time ;
	Float up ;

	q = p->bit ;
	end = 1 ;
	side = p->side ;
	if( p->kind == EFF_IN ) {
		next = IN_RISE ;
		time = 20 ;
		up = 0.015f ;
		time2 = 100 ;
	}
	else if( p->kind == EFF_IN_NEAR ) {
		next = IN_RISE ;
		time = 15 ;
		up = 0.015f ;
		time2 = 25 ;
	}
	else if( p->kind == EFF_IN_FOLLOW ) {
		next = IN_ROUND2 ;
		time = 35 ;
		up = 0.021f ;
	}
	else if( p->kind == EFF_IN_HIGH ) {
		next = IN_SPREAD ;
		time = 20 ;
		up = 0.0f ;
	}
	for( i = 0 ; i < RING_BIT_MAX ; i ++, q ++ ) {
		switch( q->mode ) {
		case IN_HIGH:
		case IN_COME:
			end = 0 ;
			if( q->wait > 0 ) q->wait -- ;
			else {
				q->time -- ;
				if( q->time <= 0 ) {
					q->mode = next ;
					q->time = time ;
					q->v.y = i * up ;
					q->add = 0.0f ;
					if( p->kind == EFF_IN ) q->ang_add = -0x1000 ;
					else if( p->kind == EFF_IN_NEAR ) q->ang_add = near_turn2[side] ;
					else if( p->kind == EFF_IN_FOLLOW ) ;		/* its turn stays as it is */
					else if( p->kind == EFF_IN_HIGH ) {
						q->add = follow_rate[i] * 0.15f ;
						q->ang_add = spread_turn[side] ;
					}
				}
			}
			break ;
		case IN_RISE:
			end = 0 ;
			q->time -- ;
			if( q->time <= 0 ) {
				q->mode = IN_ROUND ;
				q->time = time2 ;
				q->v.y = 0.0f ;
			}
			break ;
		case IN_ROUND:
			q->time -- ;
			if( q->time <= 0 ) {
				if( p->kind == EFF_IN ) {
					q->mode = IN_AWAY ;
					q->time = i + 30 ;
					q->v.x = q->pos.x - q->old.x ;
					q->v.z = q->pos.z - q->old.z ;
				}
				else if( p->kind == EFF_IN_NEAR ) {
					q->mode = IN_ROUND2 ;
					q->time = 90 ;
					q->ang_add = near_turn3[side] ;
				}
			}
		case IN_ROUND2:
			end = 0 ;
			q->time -- ;
			if( q->time <= 0 ) {
				if( p->kind == EFF_IN_NEAR ) {
					q->mode = IN_AWAY ;
					q->time = 30 ;
					q->v.x = ( q->pos.x - q->old.x ) * ( 0.1f * 15.0f ) ;
					q->v.z = ( q->pos.x - q->old.z ) * ( 0.1f * 15.0f ) ;		/* pos.x where pos.z is meant */
					q->v.x += q->v.x * 0.5f ;
					q->v.z += q->v.z * 0.5f ;
				}
				else if( p->kind == EFF_IN_FOLLOW ) {
					q->mode = IN_LAST ;
					q->time = i * 2 ;
					q->v.y = 0.0f ;
				}
			}
			break ;
		case IN_AWAY:
			q->time -- ;
			if( q->time > 0 ) end = 0 ;
			break ;
		case IN_LAST:
		case IN_SPREAD:
			q->time -- ;
			if( q->time <= 0 ) q->mode = BIT_OFF ;
			else end = 0 ;
			break ;
		}
	}
	if( end == 1 ) {
		if( p->kind == EFF_IN_FOLLOW ) {
			p->kind = EFF_IN_HIGH ;
			p->step = EFF_NEW ;
			p->pos.x = *p->x ;
			p->pos.z = *p->z ;
		}
		else p->on = 0 ;
	}
}

/* the kinds that start round the fighter: puts each in its place, when the set is new */
void eff_bit_set( Sint32 no, EFF *p )
{
	BIT *q ;
	const Uint8 *obj ;
	Sint16 side, mode ;
	Sint32 i, speed, turn, turn_z, ang, ang0, ang_z ;
	Float add, up_add, y_add, y0, up, y, x, z ;

	if( p->step == EFF_NEW ) {
		p->step = EFF_RUN ;
		p->time = 0 ;
		q = p->bit ;
		side = p->side ;
		if( p->kind == EFF_RISE ) {
			mode = BIT_ROUND ;
			obj = rise_obj ;
			add = 0.0034f ;
			up_add = 0.001f ;
			y0 = 0.0f ;
			y_add = 0.0f ;
			turn = 0x1000 ;
			turn_z = 0x1000 ;
		}
		else if( p->kind == EFF_CLOSE ) {
			mode = BIT_WIDEN ;
			obj = in_obj ;
			add = 0.0034f ;
			up_add = 0.0f ;
			y0 = 0.7f ;
			y_add = 0.03f ;
			turn = 0x1000 ;
			turn_z = 0 ;
		}
		else if( p->kind == EFF_TRAIL ) {
			mode = BIT_WIDEN ;
			obj = trail_obj ;
			add = 0.0034f ;
			up_add = 0.0f ;
			y0 = 0.8f ;
			y_add = 0.03f ;
			turn = 0x1000 ;
			turn_z = 0 ;
			ang0 = pl_info[no].ang ;
		}
		else if( p->kind == EFF_TRAIL_FAST ) {
			mode = BIT_WIDEN ;
			obj = trail_obj ;
			add = 0.0034f ;
			up_add = 0.0f ;
			y0 = 0.8f ;
			y_add = 0.03f ;
			turn = 0x1000 ;
			turn_z = 0 ;
			ang0 = pl_info[no].ang ;
		}
		ang = 0 ;
		ang_z = 0 ;
		y = 0.0f ;
		up = 0.0f ;
		i = 0 ;
		for(  ; i < BIT_MAX ; i = i + 1, q = q + 1, obj ++ ) {
			q->mode = mode ;
			q->obj = chr_obj[p->slot][draw_extra[p->slot][*obj]] ;
			q->step = 0 ;
			q->old.x = 0.0f ;
			q->old.y = 0.0f ;
			q->old.z = 0.0f ;
			q->ang_add = 0 ;
			q->fall = 0.0f ;
			q->add = add ;
			q->pos.x = 0.0f ;
			q->pos.y = y0 + y ;
			q->pos.z = 0.0f ;
			q->v.x = 0.0f ;
			q->v.y = up ;
			if( p->kind == EFF_RISE ) {
				q->time = 100 ;
				q->wait = nlRand() & 15 ;
				q->ang_x = ( nlRand() & 0xF ) * 0x100 ;
				q->ang_z = ang_z ;
				q->ang_y = rise_ang[no] + ang ;
				q->v.z = ( ( nlRand() & 3 ) + 1 ) * 0.08f ;
			}
			else if( p->kind == EFF_CLOSE ) {
				q->time = ( BIT_MAX - i ) * 5 + 15 ;
				q->wait = i * 3 ;
				q->ang_x = nlRand() & 31 ;
				q->ang_z = ( nlRand() & 0xF ) * 0x100 ;
				q->turn->speed = turn_speed[side] ;
				q->turn->add = 0 ;
				q->turn->max = turn_max[side] ;
				if( side == 0 ) {
					q->ang_y = -ang ;
					q->v.z = 0.5f ;
				}
				else {
					q->ang_y = ang + 0x800 ;
					q->v.z = 0.5f ;
				}
			}
			else if( p->kind == EFF_TRAIL ) {
				q->time = ( BIT_MAX - i ) * 2 ;
				q->wait = trail_wait[i] ;
				q->ang_x = nlRand() & 31 ;
				q->ang_z = ( nlRand() & 0xF ) * 0x100 ;
				q->turn->speed = turn_speed[side] ;
				q->turn->add = 0 ;
				q->turn->max = turn_max[side] ;
				if( side == 0 ) q->ang_y = ang0 - ang ;
				else q->ang_y = ang0 + ang ;
				q->v.z = 0.5f ;
				q->fall = q->v.y ;
			}
			else if( p->kind == EFF_TRAIL_FAST ) {
				p->kind = EFF_TRAIL ;
				q->time = i + 2 ;
				q->wait = i / 2 ;
				q->ang_x = nlRand() & 31 ;
				q->ang_z = ( nlRand() & 0xF ) * 0x100 ;
				q->turn->speed = turn_speed[side] ;
				q->turn->add = 0 ;
				q->turn->max = turn_max[side] ;
				if( side == 0 ) q->ang_y = ang0 - ang ;
				else q->ang_y = ang0 + ang ;
				q->v.z = 0.5f ;
				q->fall = q->v.y ;
			}
			y += y_add ;
			up += up_add ;
			ang = ang + turn ;
			ang_z += turn_z ;
		}
	}
	else if( p->step == EFF_AGAIN ) {
		if( p->time < 30 && p->kind == EFF_TRAIL ) {
			p->step = EFF_RUN ;
			q = p->bit ;
			x = q->pos.x ;
			z = q->pos.z ;
			speed = trail_speed[side] ;		/* overwritten at once, a guess; forced */
			speed = again_speed[side] ;
			for( i = 0 ; i < BIT_MAX ; i = i + 1, q ++ ) {
				if( q->wait <= 0 ) {
					x = q->pos.x ;
					z = q->pos.z ;
				}
				else if( q->wait > 0 ) {
					q->mode = BIT_ROUND ;
					q->wait = 0 ;
					q->time = 20 ;
					q->old.x = x ;
					q->old.z = z ;
					q->v.z = 0.1f ;
					q->v.y = i * 0.001f ;
					q->turn->speed = speed ;
				}
			}
		}
	}
}

/* the kinds that start round the fighter: moves each by its mode (BIT_) */
void eff_move( EFF *p )
{
	BIT *q ;
	TURN *t ;
	Sint32 i, speed ;

	q = p->bit ;
	t = q->turn ;
	for( i = 0 ; i < BIT_MAX ; i ++, q ++, t ++ ) {
		if( !q->wait ) switch( q->mode ) {
		case BIT_CLOSE:
		case BIT_ROUND:
			if( p->kind != EFF_TRAIL ) q->old = q->pos ;
			if( p->kind == EFF_RISE ) {
				if( q->v.z < 0.3f ) q->v.z += q->add ;
				q->ang_y += -0x800 ;
				q->pos.x = fsca_cos( q->ang_y ) * q->v.z ;
				q->pos.z = fsca_sin( q->ang_y ) * q->v.z ;
			}
			else if( p->kind == EFF_CLOSE ) {
				if( q->v.z >= 0.3f ) q->v.z -= q->add ;
				q->ang_y += t->speed ;
				speed = t->speed > 0 ? t->speed : -t->speed ;
				if( t->max > speed ) t->speed += t->add ;
				q->pos.x = fsca_cos( q->ang_y ) * q->v.z ;
				q->pos.z = fsca_sin( q->ang_y ) * q->v.z ;
			}
			else if( p->kind == EFF_TRAIL ) {
				q->v.z += q->add ;
				q->ang_y += t->speed ;
				q->pos.x = fsca_cos( q->ang_y ) * q->v.z + q->old.x ;
				q->pos.z = fsca_sin( q->ang_y ) * q->v.z + q->old.z ;
			}
			q->pos.y += q->v.y ;
			if( 0.0f >= q->pos.y ) {
				q->pos.y = 0.0f ;
				q->v.y = 0.0f ;
			}
			break ;
		case BIT_AWAY:
			q->v.x = q->v.x * q->old.x ;
			q->pos.x += q->v.x ;
			if( p->kind == EFF_RISE ) {
				if( !( i & 1 ) ) if( q->v.y < 0.01f ) q->v.y += q->fall ;
			}
			else if( p->kind == EFF_CLOSE ) ;		/* it goes on at the same speed */
			q->pos.y += q->v.y ;
			if( 0.0f >= q->pos.y ) {
				q->pos.y = 0.0f ;
				q->v.y = 0.0f ;
			}
			q->v.z = q->v.z * q->old.z ;
			q->pos.z += q->v.z ;
			break ;
		case BIT_WIDEN:
			q->old = q->pos ;
			q->v.z += q->add ;
			q->ang_y += t->speed ;
			q->pos.x = fsca_cos( q->ang_y ) * q->v.z ;
			q->pos.y += q->v.y ;
			if( 0.0f >= q->pos.y ) {
				q->pos.y = 0.0f ;
				q->v.y = 0.0f ;
			}
			q->pos.z = fsca_sin( q->ang_y ) * q->v.z ;
			break ;
		case BIT_DRIFT:
			q->v.x = q->v.x - q->old.x ;
			q->pos.x += q->v.x ;
			if( q->v.y < 0.015f ) q->v.y += q->fall ;
			q->pos.y -= q->v.y ;
			if( 0.0f >= q->pos.y ) {
				q->pos.y = 0.0f ;
				q->v.y = 0.0f ;
			}
			q->v.z = q->v.z - q->old.z ;
			q->pos.z -= q->v.z ;
			break ;
		}
	}
}

/* the kinds that start round the fighter: counts each one's time, and gives it its next mode */
void eff_step( EFF *p )
{
	BIT *q ;
	Sint16 side, next ;
	Sint32 i, end ;
	Sint32 work[7] ;		/* not used */

	side = p->side ;
	end = 1 ;
	q = p->bit ;
	if( p->kind == EFF_RISE ) next = BIT_AWAY ;
	else if( p->kind == EFF_CLOSE ) next = BIT_CLOSE ;
	else if( p->kind == EFF_TRAIL ) next = BIT_DRIFT ;
	for( i = 0 ; i < BIT_MAX ; i ++, q ++ ) {
		switch( q->mode ) {
		case BIT_WIDEN:
		case BIT_ROUND:
			end = 0 ;
			if( q->wait > 0 ) q->wait -- ;
			else {
				q->time -- ;
				if( q->time <= 0 ) {
					q->mode = next ;
					if( p->kind == EFF_RISE ) {
						q->time = 40 ;
						q->v.x = ( q->pos.x - q->old.x ) * 1.0f ;
						q->v.z = ( q->pos.z - q->old.z ) * 1.0f ;
						q->v.y = out_y[i & 1] ;
						q->fall = out_fall[i & 1] ;
						q->old.x = out_cut[i & 1] ;
						q->old.z = out_cut[i & 1] ;
					}
					else if( p->kind == EFF_CLOSE ) {
						q->time = i * 2 + 55 ;
						q->v.z = dist2( 0.0f, 0.0f, q->pos.x, q->pos.z ) ;
						q->v.z = q->v.z > 0.0f ? q->v.z : -q->v.z ;
						if( i < 8 ) q->v.y = away_y[i] ;
						else q->v.y = away_y2[i - 8] ;
						q->add = 0.007f ;
						q->turn->speed = away_speed[i & 1][side] ;
						q->turn->add = away_add[i & 1][side] ;
						q->turn->max = away_max[i & 1][side] ;
					}
					else if( p->kind == EFF_TRAIL ) {
						q->time = trail_time[i & 1] + i ;
						q->step = trail_step[i & 1] ;
						q->v.y = -( i * 0.001f ) ;
						q->fall = 0.001f ;
						q->v.x = trail_vx[i & 3] ;
						q->v.z = trail_vz[i & 3] ;
						q->old.x = trail_ax[i & 3] ;
						q->old.z = trail_az[i & 3] ;
						q->ang_x = 0x400 ;
						q->ang_y = 0 ;
					}
				}
			}
			break ;
		case BIT_CLOSE:
			end = 0 ;
			q->time -- ;
			if( q->time <= 0 ) {
				q->mode = BIT_AWAY ;
				if( i != BIT_MAX - 1 ) {
					if( i & 1 ) {
						q->v.x = ( q->old.x - q->pos.x ) * 3.0f ;
						q->v.z = ( q->old.z - q->pos.z ) * 3.0f ;
						q->time = 20 - i ;
					}
					else {
						q->v.x = q->old.x - q->pos.x ;
						q->v.z = q->old.z - q->pos.z ;
						q->time = i + 20 ;
					}
					q->v.y = -0.0035f ;
					q->old.x = 0.93f ;
					q->old.z = 0.93f ;
					q->fall = 0.0f ;
				}
				else {
					q->mode = BIT_DRIFT ;
					q->time = 50 ;
					q->step = 0 ;
					q->v.y = -0.01f ;
					q->fall = 0.001f ;
					q->v.x = last_v[side] ;
					q->v.z = last_v[side] ;
					q->old.x = last_cut[side] ;
					q->old.z = last_cut[side] ;
					q->ang_x = 0x400 ;
					q->ang_y = 0 ;
				}
			}
			break ;
		case BIT_AWAY:
			q->time -- ;
			if( q->time <= 0 ) q->mode = BIT_OFF ;
			else end = 0 ;
			break ;
		case BIT_DRIFT:
			q->time -- ;
			if( q->time <= 0 ) {
				if( q->step == 0 ) {
					q->step = 1 ;
					q->old.x = -q->old.x ;
					q->old.z = -q->old.z ;
					if( p->kind == EFF_CLOSE ) q->time = 40 ;
					else if( p->kind == EFF_TRAIL ) q->time = i * 2 + 10 ;
					end = 0 ;
				}
				else if( q->step == 1 ) {
					if( p->kind == EFF_TRAIL ) {
						q->step = 2 ;
						q->time = i ;
						q->old.x = -q->old.x ;
						q->old.z = -q->old.x ;		/* old.x where old.z is meant */
						end = 0 ;
					}
				}
				else {
					if( p->kind == EFF_TRAIL ) q->mode = BIT_OFF ;
				}
			}
			else end = 0 ;
			break ;
		}
	}
	if( end == 1 ) p->on = 0 ;
	if( p->kind == EFF_TRAIL ) p->time ++ ;
}

/* whether a set is a shine that is on */
Sint32 eff_shine_ck( EFF *p )
{
	Sint32 ret ;

	ret = 0 ;
	if( p->kind == EFF_SHINE && p->step == EFF_RUN ) ret = 1 ;
	return ret ;
}

/* a player's shine, on or off (EFF_), for the replay; 0 for all but Zack */
Sint32 pose_eff_shine_get( Sint32 pl )
{
	EFF *p ;
	Sint32 kind ;

	p = &eff[pl] ;
	switch( pl_info[pl].chr ) {
	case ZACK:
		if( p->kind == EFF_SHINE && p->step == EFF_RUN ) kind = EFF_SHINE ;
		else kind = EFF_SHINE_OFF ;
		break ;
	default:
		kind = 0 ;
		break ;
	}
	return kind ;
}

/* and put back as the replay has it */
Sint32 pose_eff_shine_put( Sint32 pl, Sint32 kind )
{
	EFF *p ;

	p = &eff[pl] ;
	switch( pl_info[pl].chr ) {
	case ZACK:
		if( kind == EFF_SHINE ) {
			p->kind = EFF_SHINE ;
			p->step = EFF_RUN ;
			p->on = 1 ;
		}
		else if( kind == EFF_SHINE_OFF ) {
			p->kind = EFF_SHINE_OFF ;
			p->step = EFF_OFF ;
			p->on = 0 ;
		}
		break ;
	}
	return kind ;
}

/* bubbles that grow, float up round the fighter and fade */
void eff_bubble( Sint32 no, EFF *p )
{
	BIT *q ;
	Sint32 *obj ;
	Sint32 i, ang, n, rx, ry ;
	Float x, z, r, c, s, f, u, a, sx, sy, tx, tz ;

	if( STG_NOW != STG_FIREFLY ) {
		p->step = EFF_OFF ;
		p->on = 0 ;
		return ;
	}
	if( p->step == EFF_NEW ) {
		p->step = EFF_RUN ;
		p->time = 0 ;
		p->ang = nlRand() ;
		for( q = p->bit, i = 0 ; i < BIT_MAX ; i ++, q ++ ) {
			q->mode = BIT_OFF ;
			q->step = BUBBLE_NEW ;
			q->wait = i * 2 ;
		}
	}
	else if( game_hold == 0 ) {
		x = *p->x ;
		z = *p->z ;
		ang = p->ang ;
		if( 0 ) x = p->pos.x ;	/* forced */
		for( q = p->bit, i = 0 ; i < BIT_MAX ; i ++, q ++ ) {
			if( q->wait > 0 ) {
				q->wait -- ;
				continue ;
			}
			if( q->step == BUBBLE_NEW ) {
				q->mode = BIT_ON ;
				q->step = BUBBLE_GROW ;
				q->add = 0.2f ;
				q->time = 0 ;
				r = nlRandom() + 0.1f ;
				ang += nlRand() % 32 * DEG( 4 ) + DEG( 22 ) ;
				q->ang_y = ang ;
				q->ang_add = DEG( 1 ) ;
				c = fsca_cos( ang ) * r ;
				s = fsca_sin( ang ) * r ;
				q->pos.x = p->pos.x + c ;
				q->pos.y = p->pos.y ;
				q->pos.z = p->pos.z + s ;
				q->v.x = 0.0f ;
				q->v.y = i * 0.001f + 0.1f ;
				q->v.z = 0.0f ;
			}
			else if( q->step == BUBBLE_GROW ) {
				q->add = q->add < 0.9f ? q->add + 0.1f : 1.0f ;
				q->time ++ ;
				if( q->time >= 10 ) {
					q->time = -( i * 2 ) + nlRand() % 4 + 50 ;
					q->step = BUBBLE_FLOAT ;
					q->add = 1.0f ;
					q->fall = 0.1f ;
				}
			}
			else if( q->step == BUBBLE_FLOAT ) {
				q->add -= 0.01f ;
				n = q->ang_y + q->ang_add ;
				q->ang_y = n ;
				q->ang_add = q->ang_add >= DEG( 18 ) ? DEG( 18 ) : q->ang_add + DEG( 1 ) ;
				tx = x + fsca_cos( n ) * 0.3f ;
				tz = z + fsca_sin( n ) * 0.3f ;
				f = q->fall ;
				if( f < 0.6f ) f += 0.01f ;
				else f = 0.6f ;
				q->fall = f ;
				u = 1.0f - f ;
				tx = q->pos.x - tx ;
				tz = q->pos.z - tz ;
				q->v.x = q->v.x * u - f * tx ;
				q->v.z = q->v.z * u - f * tz ;
				q->v.y += 0.001f ;
				q->time -- ;
				if( q->time <= 0 ) {
					q->step = BUBBLE_FADE ;
					q->time = 20 ;
					q->v.x *= 0.6f ;
					q->v.z *= 0.6f ;
				}
			}
			else if( q->step == BUBBLE_FADE ) {
				q->add = q->add > 0.01f ? q->add + -0.01f : 0.0f ;
				q->v.y -= 0.01f ;
				q->time -- ;
				if( q->time == 0 ) {
					q->mode = BIT_OFF ;
					q->step = BUBBLE_END ;
				}
			}
			q->pos.x += q->v.x ;
			q->pos.y += q->v.y ;
			q->pos.z += q->v.z ;
		}
		p->ang = ang ;
		if( 0 ) p->on = 1 ;	/* forced */
	}
	obj = stg_obj[stg_bank][BUBBLE_OBJ] ;
	rx = -cam_ang_x ;
	ry = cam_ang_y ;
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	for( q = p->bit, i = 0 ; i < BIT_MAX ; i ++, q ++ ) {
		if( q->mode == BIT_OFF ) continue ;
		mtx_load_d( &view_mtx ) ;
		nlTranslateV( &q->pos ) ;
		mtx_rot_y( ry ) ;
		mtx_rot_x( rx ) ;
		sx = sy = q->add ;
		nlScale( sx, sy, 1.0f ) ;
		if( 0 ) obj_put_lit_a( &obj[i + rx], i * 0.05f ) ;	/* forced */
		if( q->step == BUBBLE_FADE ) a = q->time * 0.05f ;
		else a = 1.0f ;
		obj_put_lit_a( obj, a ) ;
	}
	if( !game_hold ) {
		p->time ++ ;
		if( p->time > 130 ) {
			p->step = EFF_OFF ;
			p->on = 0 ;
		}
	}
}
