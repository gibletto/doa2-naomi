/* Puffs of dust, or of the second kind: 16 at most, each a model of 16 steps turned to the view. A fighter's
   feet, hands, waist and head throw them up where they come near the floor or leave it, and so does a wall it
   hits. The second kind is a third of the size, lightens what is behind it, and comes from no wall; only the
   two stages in the snow (0 and 27) ask for it, so it is likely snow. */
#include "types.h"
#include "matrix.h"
#include "angle.h"
#include "sega.h"
#include "gamenow.h"
#include "player.h"
#include "model.h"
#include "hitmap.h"
#include "plmain.h"
#include "modelobj.h"
#include "stg.h"
#include "puff.h"
#include "camera.h"
#include "plwork.h"

#define PUFF_MAX		16
/* the step of its models: two in three frames */
#define PUFF_STEP( p )	( ( p )->time * 2 / 3 )
#define PUFF_BONE_MAX	6
#define PUFF_WAIT		6
#define PUFF_HEIGHT		0.2f	/* how near the floor a bone throws one up */
#define PUFF_SPEED		0.016f

typedef struct PUFF {
	VECTOR	pos;			/* 0x00 */
	VECTOR	v;				/* 0x0C */
	Uint8	kind;			/* 0x18 */
	Uint8	on;				/* 0x19 */
	Sint16	time;			/* 0x1A */
	Sint32	no;				/* 0x1C: where it is in the list */
	Float	scale;			/* 0x20 */
} PUFF;

typedef struct PUFF_WORK {
	PUFF	puff[PUFF_MAX];	/* 0x000 */
	PUFF	*list[PUFF_MAX];	/* 0x240: the ones in use */
	Sint32	last;			/* 0x280: the list's last, -1 for none */
} PUFF_WORK;

static PUFF_WORK puff_work ;
static Sint32 puff_wait[PL_MAX][PUFF_BONE_MAX] ;	/* frames until the bone may throw up another */
Sint32 unk_0C2A92A4 ;
static MATRIX puff_mtx ;
static Sint16 puff_kind ;
static Sint8 blend_src, blend_dst ;
static Uint8 wall_old[PL_MAX] ;						/* wall_hit a frame before */
static Sint32 ( *puff_ck )( VECTOR *pos ) ;

static Sint16 puff_bone[PUFF_BONE_MAX] = { BONE_WAIST, BONE_HEAD, BONE_FOOT, BONE_FOOT2, BONE_HAND, BONE_HAND2 } ;

/* the models of each kind's steps */
static Sint32 puff_no[PUFF_MAX] = {
	0x5B, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x5C, 0x5D, 0x5E, 0x5F, 0x60, 0x61, 0x62,
} ;
static Sint32 puff_no2[PUFF_MAX] = {
	0x6B, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x7B, 0x6C, 0x6D, 0x6E, 0x6F, 0x70, 0x71, 0x72,
} ;

static PUFF *puff_get( PUFF_WORK *w ) ;
static Sint32 puff_free( PUFF *p, PUFF_WORK *w ) ;
static Sint32 puff_floor_ck( VECTOR *pos ) ;

#pragma inline( puff_reset )
static void puff_reset( void )
{
	PUFF *p ;
	Sint32 i ;

	puff_work.last = -1 ;
	p = puff_work.puff ;
	for( i = PUFF_MAX ; i > 0 ; i --, p ++ ) p->on = 0 ;
	for( i = PUFF_BONE_MAX - 1 ; i >= 0 ; i -- ) puff_wait[0][i] = puff_wait[1][i] = 0 ;
}

Sint32 puff_init( Sint16 kind )
{
	Sint32 *no ;
	Sint32 *obj ;
	Sint32 i ;

	puff_reset() ;
	no = puff_no ;
	for( i = TBL_MAX( puff_no ) ; i > 0 ; i --, no ++ ) {
		obj = efc_obj[*no] ;
		obj_shadow_set( obj, 0 ) ;
		obj_blend_set( obj, BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
		obj_fog_set( obj, 0 ) ;
	}
	no = puff_no2 ;
	for( i = TBL_MAX( puff_no2 ) ; i > 0 ; i --, no ++ ) {
		obj = efc_obj[*no] ;
		obj_shadow_set( obj, 0 ) ;
		obj_blend_set( obj, BLEND_INV_COLOR, BLEND_ONE ) ;
		obj_fog_set( obj, 0 ) ;
	}
	puff_kind = kind ;
	puff_ck = puff_floor_ck ;
	blend_src = kind == 0 ? BLEND_SRC_ALPHA : BLEND_INV_COLOR ;
	blend_dst = kind == 0 ? BLEND_INV_SRC_ALPHA : BLEND_ONE ;
	wall_old[0] = wall_hit[0] ;
	wall_old[1] = wall_hit[1] ;
	return 1 ;
}

Sint32 puff_clear( void )
{
	puff_reset() ;
	return 1 ;
}

/* a free puff, put on the list */
static PUFF *puff_get( PUFF_WORK *w )
{
	PUFF *p ;
	Sint32 i ;

	for( p = w->puff, i = PUFF_MAX ; i > 0 ; i --, p ++ ) {
		if( !p->on ) break ;
	}
	if( i > 0 ) {
		w->last ++ ;
		w->list[w->last] = p ;
		p->no = w->last ;
		p->on = 1 ;
	}
	else p = NULL ;
	return p ;
}

/* free a puff; the list's last takes its place */
static Sint32 puff_free( PUFF *p, PUFF_WORK *w )
{
	Sint32 ret, ok ;

	ret = 0 ;
	ok = 0 ;
	if( p ) {
		ok = p->no >= 0 ;
		ok = ok && p->no < PUFF_MAX ;
		ok = ok && w->last >= 0 ;
		ok = ok && w->last < PUFF_MAX ;
	}
	if( ok ) {
		p->on = 0 ;
		w->list[w->last]->no = p->no ;
		w->list[p->no] = w->list[w->last] ;
		ret = 1 ;
		w->last -- ;
	}
	return ret ;
}

/* puts a new puff at pos, moving by v each frame */
Sint32 puff_set( VECTOR *pos, VECTOR *v, Float scale )
{
	PUFF *p ;

	p = puff_get( &puff_work ) ;
	if( p == NULL ) return 0 ;
	p->kind = puff_kind ;
	p->pos.x = pos->x ;
	p->pos.y = pos->y ;
	p->pos.z = pos->z ;
	p->v.x = v->x ;
	p->v.y = v->y ;
	p->v.z = v->z ;
	p->scale = scale ;
	p->time = 0 ;
	return 1 ;
}

/* moves the puffs a frame, and frees those whose models have run out */
Sint32 puff_move( void )
{
	PUFF_WORK *w ;
	PUFF **q ;
	PUFF *p ;
	Sint32 i ;

	w = &puff_work ;
	for( q = w->list, i = w->last ; i >= 0 ; i --, q ++ ) {
		p = *q ;
		p->pos.x += p->v.x ;
		p->pos.y += p->v.y ;
		p->pos.z += p->v.z ;
		p->time ++ ;
		if( PUFF_STEP( p ) >= TBL_MAX( puff_no ) ) puff_free( p, w ) ;
	}
	return 1 ;
}

/* draws the puffs, turned to the camera and each brought 0.2 nearer to it */
Sint32 puff_draw( void )
{
	PUFF_WORK *w ;
	PUFF **q ;
	PUFF *p ;
	Sint32 *no ;
	VECTOR d, pos ;
	Float base, scale ;
	Sint32 i ;

	if( game_state == GS_SELECT ) return ;
	base = puff_kind == 0 ? 1.0f : 0.33f ;
	no = puff_kind == 0 ? puff_no : puff_no2 ;
	nlObjPutSetTrnslMode( blend_src, blend_dst ) ;
	nlUnitMatrix() ;
	mtx_rot_y( cam_ang_y ) ;
	mtx_rot_x( -cam_ang_x ) ;
	mtx_store_d( &puff_mtx ) ;
	w = &puff_work ;
	for( q = w->list, i = w->last ; i >= 0 ; i --, q ++ ) {
		p = *q ;
		mtx_load_d( &puff_mtx ) ;
		pos.x = p->pos.x ;
		pos.y = p->pos.y ;
		pos.z = p->pos.z ;
		d.x = cam_x - pos.x ;
		d.y = cam_y - pos.y ;
		d.z = cam_z - pos.z ;
		vec_set_length( &d, 0.2f ) ;
		pos.x += d.x ;
		pos.y += d.y ;
		pos.z += d.z ;
		nlSetTranslate( &pos ) ;
		nlMultiMatrixRevOrder8( &view_mtx ) ;
		scale = p->scale * 2.0f ;
		scale *= base ;
		nlScale( scale, scale, scale ) ;
		scale_set( scale ) ;
		obj_put_lit_a( efc_obj[no[PUFF_STEP( p )]], 0.25f ) ;
	}
	if( w->last >= 0 ) ;		/* tested for nothing: whatever was done here is gone */
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	return 1 ;
}

/* throws up puffs where a fighter's bones come near the floor or leave it, and where it hits a wall */
Sint32 puff_pl_set( void )
{
	VECTOR pos, v, c, put ;
	VECTOR *now, *old ;
	Sint16 *bone ;
	Sint32 *wait ;
	Sint32 pl, i, ang, wall ;
	Float y, floor, dist, len ;

	v.x = 0.0f ;
	v.y = 0.002f ;
	v.z = 0.0f ;
	for( pl = 0 ; pl < PL_MAX ; pl ++ ) {
		bone = puff_bone ;
		if( pl_info[pl].disp == 0 ) continue ;
		for( i = PUFF_BONE_MAX ; i > 0 ; i --, bone ++ ) {
			now = &bone_move[pl][*bone][0] ;
			old = &bone_move[pl][*bone][1] ;
			wait = &puff_wait[pl][i - 1] ;
			y = floor_y( now->x, now->z ) ;
			if( puff_ck( now ) == 0 ) continue ;
			floor = y + 0.05f ;
			if( ( now->y - y < PUFF_HEIGHT && old->y - y > PUFF_HEIGHT )
				|| ( now->y - y > PUFF_HEIGHT && old->y - y < PUFF_HEIGHT ) ) {
				pos.x = now->x ;
				pos.y = now->y ;
				pos.z = now->z ;
				if( *wait <= 0 ) {
					pos.x = now->x ;
					pos.z = now->z ;
					pos.y = floor ;
					puff_set( &pos, &v, 0.75f ) ;
					*wait = PUFF_WAIT ;
				}
			}
			if( now->y - y < PUFF_HEIGHT ) {
				pos.x = now->x ;
				pos.y = now->y ;
				pos.z = now->z ;
				if( *wait <= 0 ) {
					len = nlLength( now, old ) ;
					if( len > 0.3f ) {
						pos.x = now->x ;
						pos.z = now->z ;
						pos.y = floor ;
						puff_set( &pos, &v, 0.75f ) ;
						*wait = PUFF_WAIT ;
					}
				}
			}
			if( *wait > 0 ) ( *wait ) -- ;
		}
		if( puff_kind == 0 && fight_stat != FS_REPLAY ) {
			if( wall_hit[pl] && !wall_old[pl] ) {
				wall = wall_near_get( &ang, &dist, pl_info[pl].x, pl_info[pl].z ) ;
				/* eight from where it hits: two up, and three to either side, level, up and down */
				if( STG_OPEN_CK( wall ) == 0 ) {
					ang += DEG( 90 ) ;
					c.x = pl_info[pl].x + dist * fsca_cos( ang ) ;
					c.y = bone_move[pl][BONE_WAIST][0].y ;
					c.z = pl_info[pl].z - dist * fsca_sin( ang ) ;
					put.x = c.x - fsca_cos( ang ) * 0.1f ;
					put.y = c.y ;
					put.z = c.z + fsca_sin( ang ) * 0.1f ;
					v.x = 0.0f ;
					v.y = PUFF_SPEED ;
					v.z = 0.0f ;
					puff_set( &put, &v, 0.75f ) ;
					v.x = 0.0f ;
					v.z = 0.0f ;
					puff_set( &put, &v, 0.75f ) ;
					v.x = fsca_sin( ang ) * PUFF_SPEED ;
					v.y = 0.0f ;
					v.z = fsca_cos( ang ) * PUFF_SPEED ;
					puff_set( &put, &v, 0.75f ) ;
					v.x *= 0.7f ;
					v.y = PUFF_SPEED * 0.7f ;
					v.z *= 0.7f ;
					puff_set( &put, &v, 0.75f ) ;
					v.y = 0.0f - v.y ;
					puff_set( &put, &v, 0.75f ) ;
					v.x = fsca_sin( ang ) * PUFF_SPEED ;
					v.y = 0.0f ;
					v.z = fsca_cos( ang ) * PUFF_SPEED ;
					v.x = 0.0f - v.x ;
					v.z = 0.0f - v.z ;
					puff_set( &put, &v, 0.75f ) ;
					v.x *= 0.7f ;
					v.y = PUFF_SPEED * 0.7f ;
					v.z *= 0.7f ;
					puff_set( &put, &v, 0.75f ) ;
					v.y = 0.0f - v.y ;
					puff_set( &put, &v, 0.75f ) ;
				}
			}
			wall_old[pl] = wall_hit[pl] ;
		}
	}
	return 1 ;
}

/* sets the routine that says whether a puff may rise from a place */
Sint32 puff_ck_set( Sint32 ( *func )( VECTOR *pos ) )
{
	puff_ck = func ;
	return 1 ;
}

/* no puffs from water, or where a wall is */
static Sint32 puff_floor_ck( VECTOR *pos )
{
	Sint32 ok, kind ;

	ok = 1 ;
	kind = stg_floor_kind( pos ) ;
	if( WATER_KIND_CK( kind ) ) ok = 0 ;
	if( kind >= HIT_WALL ) ok = 0 ;
	return ok ;
}

Sint32 puff_blend_set( Sint8 src, Sint8 dst )
{
	blend_src = src ;
	blend_dst = dst ;
	return 1 ;
}
