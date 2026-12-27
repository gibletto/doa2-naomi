/* A woman's bust, which springs after her body's moves: a spring on a point before the chest. Its place, -1 to 1,
   goes to the model that is drawn between two shapes (plmorph.c). */
#include "types.h"
#include "sega.h"
#include "matrix.h"
#include "gamenow.h"
#include "player.h"
#include "model.h"
#include "partner.h"
#include "motion.h"
#include "winpose.h"
#include "bounce.h"
#include "movedata.h"

#define BOUNCE_Y	0.2f	/* the point, from the chest */
#define BOUNCE_Z	0.3f

static void bounce_move( BOUNCE *b ) ;
static void bounce_pos( BOUNCE *b ) ;

/* by costume, though bounce_init takes the first row whatever the costume */
static BOUNCE_PRM tina_prm[6] = {
	{ 0.128f, 0.85f, 20.0f, 0.25f },
	{ 0.128f, 0.85f, 20.0f, 0.25f },
	{ 0.128f, 0.85f, 20.0f, 0.25f },
	{ 0.064f, 0.9f, 20.0f, 0.25f },
	{ 0.064f, 0.9f, 20.0f, 0.25f },
	{ 0.064f, 0.9f, 20.0f, 0.25f },
};

static BOUNCE_PRM kasumi_prm[6] = {
	{ 0.128f, 0.85f, 20.0f, 0.25f },
	{ 0.128f, 0.85f, 20.0f, 0.25f },
	{ 0.128f, 0.85f, 20.0f, 0.25f },
	{ 0.128f, 0.85f, 20.0f, 0.25f },
	{ 0.128f, 0.85f, 20.0f, 0.25f },
	{ 0.128f, 0.85f, 20.0f, 0.25f },
};

static BOUNCE_PRM helena_prm[6] = {
	{ 0.128f, 0.85f, 20.0f, 0.25f },
	{ 0.128f, 0.85f, 20.0f, 0.25f },
	{ 0.128f, 0.85f, 20.0f, 0.25f },
	{ 0.064f, 0.9f, 20.0f, 0.25f },
	{ 0.064f, 0.9f, 20.0f, 0.25f },
	{ 0.064f, 0.9f, 20.0f, 0.25f },
};

static BOUNCE_PRM leifang_prm[6] = {
	{ 0.128f, 0.85f, 20.0f, 0.25f },
	{ 0.128f, 0.85f, 20.0f, 0.25f },
	{ 0.128f, 0.85f, 20.0f, 0.25f },
	{ 0.064f, 0.9f, 20.0f, 0.25f },
	{ 0.064f, 0.9f, 20.0f, 0.25f },
	{ 0.064f, 0.9f, 20.0f, 0.25f },
};

static BOUNCE_PRM ayane_prm[6] = {
	{ 0.128f, 0.85f, 20.0f, 0.25f },
	{ 0.128f, 0.85f, 20.0f, 0.25f },
	{ 0.128f, 0.85f, 20.0f, 0.25f },
	{ 0.128f, 0.85f, 20.0f, 0.25f },
	{ 0.064f, 0.9f, 20.0f, 0.25f },
	{ 0.064f, 0.9f, 20.0f, 0.25f },
};

/* by character */
static BOUNCE_PRM *bounce_prm[24] = {
	NULL,			/* ZACK */
	tina_prm,
	NULL,			/* JANNLEE */
	NULL,			/* EIN */
	NULL,			/* HAYABUSA */
	kasumi_prm,
	NULL,			/* GENFU */
	helena_prm,
	NULL,			/* LEON */
	NULL,			/* BASS */
	NULL,			/* MAM */
	NULL,			/* RAIDOU */
	leifang_prm,
	ayane_prm,
};

BOUNCE bounce[3] ;

#pragma inline( vec_copy )
static void vec_copy( VECTOR *v, VECTOR *a )
{
	v->x = a->x ;
	v->y = a->y ;
	v->z = a->z ;
}

#pragma inline( vec_diff )
static void vec_diff( VECTOR *v, VECTOR *from, VECTOR *to )
{
	v->x = to->x - from->x ;
	v->y = to->y - from->y ;
	v->z = to->z - from->z ;
}

void bounce_init( Sint32 pl )
{
	BOUNCE *b ;
	Sint32 chr ;
	Float y ;
	MATRIX m ;
	VECTOR p, a, c ;

	b = &bounce[pl] ;
	memset( b, 0, sizeof( BOUNCE ) ) ;
	b->pl = pl ;
	if( pl > 1 ) chr = tag_work.chr ;
	else chr = pl_info[pl].chr ;
	if( bounce_prm[chr] ) memcpy( &b->prm, bounce_prm[chr], sizeof( BOUNCE_PRM ) ) ;
	b->move.x = b->move.y = b->move.z = 0.0f ;
	b->move_old.x = b->move_old.y = b->move_old.z = 0.0f ;
	mtx_load( &bone_mtx[b->pl][BONE_CHEST] ) ;
	p.x = 0.0f ;
	p.y = BOUNCE_Y ;
	p.z = BOUNCE_Z ;
	nlCalcPoint( &p, &b->pos ) ;
	b->pos_old.x = b->pos.x ;
	b->pos_old.y = b->pos.y ;
	b->pos_old.z = b->pos.z ;
	p.x = 0.0f ;
	p.y = 0.0f ;
	p.z = 0.0f ;
	nlCalcPoint( &p, &a ) ;
	p.y = 1.0f ;
	nlCalcPoint( &p, &c ) ;
	b->tilt = a.y - c.y ;
	y = b->tilt * b->prm.lean * 0.5f ;
	y += b->prm.lean * 0.5f ;
	b->y = y ;
	b->wait = 2 ;
}

#pragma inline( bounce_step )
static void bounce_step( Sint32 pl, Float *out, BOUNCE *b )
{
	b->pl = pl ;
	if( pl > 1 ) {
		*out = 0.0f ;
		return ;
	}
	if( !bounce_ok[pl] ) {
		*out = 0.0f ;
		return ;
	}
	if( conte_on && nl_vwait_count > 1 ) {
		*out = 0.0f ;
		return ;
	}
	else {
		/* the chest moves on, below */
	}
	if( !game_hold ) {
		bounce_pos( b ) ;
		bounce_move( b ) ;
		*out = b->y ;
	}
}

void bounce_main( Sint32 pl, Float *out )
{
	BOUNCE *b ;

	b = &bounce[pl] ;
	bounce_step( pl, out, b ) ;
}

static void bounce_move( BOUNCE *b )
{
	PL_INFO *pl ;
	Float rest, acc, x, y, slow ;

	pl = &pl_info[b->pl] ;
	rest = b->tilt * b->prm.lean * 0.5f ;
	rest += b->prm.lean * 0.5f ;
	acc = b->acc.y ;
	if( win_pose_ck( b->pl ) ) {		/* there a push to the side counts too, where it is the larger */
		x = ( 0.0f > b->acc.x ) ? -b->acc.x : b->acc.x ;
		y = ( 0.0f > b->acc.y ) ? -b->acc.y : b->acc.y ;
		if( 0.0f != y ) {
			if( x > y ) acc = acc * x / y ;
		}
	}
	if( pl->move == MOVE_STAND || pl->move == MOVE_FRONT || pl->move == MOVE_BACK ||
		pl->move == MOVE_CROUCH || pl->move == MOVE_CROUCH_FRONT || pl->move == MOVE_CROUCH_BACK ) acc *= 0.5f ;
	if( pl->move == MOVE_ROUND + ROUND_FRONT || pl->move == MOVE_ROUND + ROUND_BACK ||
		pl->move == MOVE_ROUND + ROUND_UP || pl->move == MOVE_ROUND + ROUND_DOWN ||
		pl->move == MOVE_ROUND + ROUND_FRONT_DOWN || pl->move == MOVE_ROUND + ROUND_FRONT_UP ||
		pl->move == MOVE_ROUND + ROUND_BACK_DOWN || pl->move == MOVE_ROUND + ROUND_BACK_UP ) acc *= 0.25f ;
	switch( bounce_slow[b->pl] ) {
	case 1:
	case 2:
		slow = 0.5f ;
		break ;
	case 3:
		slow = 4.0f / 7.0f ;
		break ;
	case 4:
		slow = 1.0f / 3.0f ;
		break ;
	case 5:
		slow = 0.25f ;
		break ;
	default:
		slow = 1.0f ;
		break ;
	}
	b->speed *= slow * b->prm.keep ;
	b->speed -= ( b->y - rest ) * b->prm.spring ;
	b->speed -= acc * b->prm.push ;
	b->y += b->speed ;
	if( b->y > 1.0f ) {
		b->y = 1.0f ;
		if( 0.0f < b->speed ) b->speed = 0.0f ;
	}
	else if( b->y < -1.0f ) {
		b->y = -1.0f ;
		if( 0.0f > b->speed ) b->speed = 0.0f ;
	}
}

static void bounce_pos( BOUNCE *b )
{
	VECTOR *mv ;
	VECTOR *old ;
	VECTOR *pos ;
	Float y ;
	MATRIX m ;
	VECTOR p, a, c ;

	vec_copy( &b->move_old, &b->move ) ;
	pos = &b->pos ;
	vec_copy( &b->pos_old, pos ) ;
	nlPushMatrix( NULL ) ;
	if( !b->wait ) {
		mtx_load( &bone_mtx[b->pl][BONE_CHEST] ) ;
		p.x = 0.0f ;
		p.y = BOUNCE_Y ;
		p.z = BOUNCE_Z ;
		nlCalcPoint( &p, pos ) ;
		p.x = 0.0f ;
		p.y = 0.0f ;
		p.z = 0.0f ;
		nlCalcPoint( &p, &a ) ;
		p.y = 1.0f ;
		nlCalcPoint( &p, &c ) ;
		b->tilt = a.y - c.y ;
		old = &b->pos_old ;
		mtx_store( &m ) ;
		nlInvertMatrix( &m ) ;
		mtx_load( &m ) ;
		nlCalcPoint( old, &p ) ;
		mv = &b->move ;
		mv->x = -p.x + 0.0f ;
		mv->y = -p.y + BOUNCE_Y ;
		mv->z = -p.z + BOUNCE_Z ;
		vec_diff( &b->acc, &b->move_old, &b->move ) ;
	}
	else {
		b->move.x = b->move.y = b->move.z = 0.0f ;
		b->move_old.x = b->move_old.y = b->move_old.z = 0.0f ;
		mtx_load( &bone_mtx[b->pl][BONE_CHEST] ) ;
		p.x = 0.0f ;
		p.y = BOUNCE_Y ;
		p.z = BOUNCE_Z ;
		nlCalcPoint( &p, &b->pos ) ;
		b->pos_old.x = b->pos.x ;
		b->pos_old.y = b->pos.y ;
		b->pos_old.z = b->pos.z ;
		p.x = 0.0f ;
		p.y = 0.0f ;
		p.z = 0.0f ;
		nlCalcPoint( &p, &a ) ;
		p.y = 1.0f ;
		nlCalcPoint( &p, &c ) ;
		b->tilt = a.y - c.y ;
		y = b->tilt * b->prm.lean * 0.5f ;
		y += b->prm.lean * 0.5f ;
		b->y = y ;
	}
	nlPopMatrix( 1 ) ;
	if( b->wait ) b->wait -- ;
}

/* leftover: only the address is loaded */
void bounce_end( void )
{
	BOUNCE *b ;

	b = bounce ;
	b->pl ;
}
