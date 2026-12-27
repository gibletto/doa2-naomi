/* What swings about on a fighter: ropes (plaits, ribbons, belts), cloths (skirts, long hair) and what
   hangs from a bone, moved each frame after the bones and kept out of the body, and the parts that
   one character alone has. */
#include "types.h"
#include "angle.h"
#include "file_id.h"
#include "plsway.h"
#include "sega.h"
#include "matrix.h"
#include "chr_id.h"
#include "gamenow.h"
#include "stg_id.h"
#include "player.h"
#include "model.h"
#include "modelobj.h"
#include "motion.h"
#include "strip.h"
#include "pldraw.h"
#include "stg.h"
#include "wind.h"
#include "hitmap.h"
#include "command.h"
#include "plhit.h"
#include "conte.h"
#include "sound.h"
#include "camera.h"
#include "light.h"
#include "movedata.h"
#include "stgnow.h"

/* a vertex's x is marked as a whole vertex's */
#define FLAG_OF( x )	( *( Sint32 * )&( x ) )
#define VTX_MARK( v )	( FLAG_OF( ( v )->x ) |= VTX_WHOLE )
#define VTX_AT( obj, ofs )	( ( VECTOR * )( ( Uint8 * )( obj ) + ( ofs ) ) )
#define VTX_ADRS( obj, ofs )	( ( VECTOR * )( ( Sint32 )( obj ) + ( ofs ) ) )
/* a list of a model's vertices for one point: offsets, bit 0 set in all but the last */
#define OFS_MORE		1

#define LIMIT( x, lo, hi )	( ( x ) < ( lo ) ? ( lo ) : ( x ) > ( hi ) ? ( hi ) : ( x ) )

#define WING_BONE	17			/* the wings' matrices, after the bones' */
#define TRAIL_START	11			/* how long a trail takes to get to its size */
#define FLAG_SWING_TIME	60		/* the frames of a flag's swing there and back */
#define BONE_NEXT	4			/* from the bone a cloth is on to the one its second part is on */

#define VTX_PUT( d, p ) { \
	( d )->x = ( p )->x ; \
	( d )->y = ( p )->y ; \
	( d )->z = ( p )->z ; \
}

Uint8 unk_0C2A92F4[0x2C] ;		/* never used; could be puff.c's */
SWAY_WORK sway_work[CHR_SLOT_MAX] ;
Sint32 **sway_obj ;
MATRIX *sway_mtx ;
MATRIX *sway_inv ;
Sint32 unk_0C2BC84C ;
MATRIX flag_mtx[6] ;
MATRIX hang_mtx ;
MATRIX inv_mtx[PL_MAX][SWAY_BONE_MAX] ;
MATRIX hang_work[CHR_SLOT_MAX][SWAY_HANG_MAX] ;
MATRIX unk_0C2BD510[32] ;
MATRIX demo_mtx ;
MATRIX hang_hand[CHR_SLOT_MAX] ;
VECTOR sway_wind ;
Uint8 hang_on ;
Uint8 hang_off[CHR_SLOT_MAX] ;
Uint8 sway_pl, sway_slot ;
Uint8 wing_mode[CHR_SLOT_MAX] ;
Uint8 wing_time[CHR_SLOT_MAX] ;
FLAG_WORK flag_work[STG_SLOT_MAX][FLAG_MAX] ;
Uint8 flag_num[STG_SLOT_MAX] ;
VECTOR keep_pos[PL_MAX][500] ;
VECTOR *keep ;
Sint32 keep_on ;
Sint32 cloth_tight ;
void ( *sway_put )( Sint32 *obj ) ;
Uint16 flag_swing ;
Sint32 unk_0C2C2BA4 ;			/* never used; could be pldraw.c's */

static void alt_set( SWAY_WORK *w, Sint32 shine ) ;
static void sphere_set( SWAY_SPHERE *p ) ;
static void vtx_pos_set( SWAY_VTX *p ) ;
static void link_floor( VECTOR *v, Float y, Float floor, Float len ) ;
static Sint32 rope_set( SWAY_ROPE *r, ROPE_DATA *data, SWAY_NODE *node ) ;
static void rope_reset( SWAY_ROPE *r ) ;
static void rope_main( SWAY_ROPE *r, Sint32 num ) ;
static void link_hit( SWAY_HIT *hit, Float len, VECTOR *pos, VECTOR *v ) ;
static Sint32 hit_box( VECTOR *p, HIT_BOX *h ) ;
static Sint32 hit_round( VECTOR *p, HIT_BOX *h ) ;
static Sint32 hit_pole( VECTOR *p, HIT_POLE *h ) ;
static Sint32 hit_ball( VECTOR *p, HIT_BALL *h ) ;
static Sint32 hit_oval( VECTOR *p, HIT_OVAL *h ) ;
static void norm_calc( Sint32 *obj, SWAY_TRI *tri, Sint32 *norm, Sint32 *same ) ;
static void rope_put( SWAY_ROPE *r ) ;
static void rope_skin_put( SWAY_ROPE *r ) ;
static void cloth_vtx_set( SWAY_CLOTH *c, MATRIX *mtx, Sint32 *obj ) ;
void cloth_vtx_copy( SWAY_CLOTH *c, Sint32 *obj ) ;
static void vtx_list_set( VECTOR *v, Sint32 *ofs, Sint32 num, Sint32 *obj ) ;
static Sint32 cloth_set( SWAY_CLOTH *c, CLOTH_DATA *data, SWAY_NODE *node ) ;
static void cloth_reset( SWAY_CLOTH *c ) ;
static void cloth_main( SWAY_CLOTH *c, Sint32 num ) ;
static void link_hit2( SWAY_HIT *hit, Float len1, Float len2, VECTOR *p1, VECTOR *v1, VECTOR *p2, VECTOR *v2 ) ;
static Sint32 hit_pole2( VECTOR *p1, VECTOR *p2, HIT_POLE *h ) ;
static Sint32 hit_ball2( VECTOR *p1, VECTOR *p2, HIT_BALL *h ) ;
static Sint32 hit_oval2( VECTOR *p1, VECTOR *p2, HIT_OVAL *h ) ;
static void hang_set( SWAY_HANG *h, HANG_DATA *data ) ;
static void hang_reset( SWAY_HANG *h ) ;
static void hang_main( Uint8 pl, Uint8 slot, SWAY_HANG *h, Sint32 no ) ;
Float stg_water_y( Uint8 stg ) ;
static void stream_get( Float x, Float z, Float *vx, Float *vz ) ;
static void sp_set( Uint8 slot, SWAY_SP *p, Uint8 kind, void *data ) ;
static void sp_main( Uint8 slot, SWAY_SP *p, Sint32 reset ) ;
static void fit_set( Uint8 slot, SWAY_FIT *p, FIT_DATA *data ) ;
static void fit_main( Uint8 slot, SWAY_FIT *p ) ;
static void wing_set( Uint8 slot, SWAY_WING *w, WING_DATA *data ) ;
static void wing_main( Uint8 slot, SWAY_WING *w ) ;
void lid_set( Uint8 slot, SWAY_LID *p, LID_DATA *data ) ;
static void lid_main( Uint8 slot, SWAY_LID *p ) ;
void trail_set( Uint8 slot, SWAY_TRAIL *t, Uint16 *data ) ;
static void trail_reset( Uint8 slot, SWAY_TRAIL *t ) ;
static void trail_main( Uint8 slot, SWAY_TRAIL *t ) ;
void hold_set( Uint8 slot, SWAY_HOLD *p, HOLD_DATA *data ) ;
static void hold_main( Uint8 slot, SWAY_HOLD *p ) ;
void demo_set( Uint8 slot, SWAY_DEMO *p, DEMO_DATA *data ) ;
static void demo_main( Uint8 slot, SWAY_DEMO *p ) ;

/* a slot with no parts */
void sway_clear( Uint8 slot )
{
	SWAY_WORK *w ;

	w = &sway_work[slot] ;
	w->hang_num = 0 ;
	w->rope_num = 0 ;
	w->cloth_num = 0 ;
	w->sp_num = 0 ;
}

/* make a slot's parts from its character's list */
void sway_set( Uint8 slot, SWAY_LIST *list )
{
	SWAY_WORK *w ;
	SWAY_HANG *hang ;
	SWAY_ROPE *rope ;
	SWAY_NODE *node ;
	SWAY_CLOTH *cloth ;
	SWAY_SP *sp ;
	SWAY_ALT *a ;
	SWAY_LIST *last ;
	Sint32 no, n, i, j ;

	w = &sway_work[slot] ;
	hang = w->hang ;
	rope = w->rope ;
	cloth = w->cloth ;
	sp = w->sp ;
	node = w->node ;
	no = 0 ;
	n = 0 ;
	w->hang_num = 0 ;
	w->rope_num = 0 ;
	w->cloth_num = 0 ;
	w->sp_num = 0 ;
	w->sphere = NULL ;
	w->vtx = NULL ;
	for( i = 0 ; i < SWAY_ALT_MAX ; i ++ ) {
		for( j = 0 ; j < SWAY_SHINE_MAX ; j ++ ) w->alt[i].data[j] = ALT_NONE ;
	}
	while( list->kind != PART_END ) {
		if( list->kind == PART_ALT && no < SWAY_ALT_MAX ) {
			a = &w->alt[no] ;
			if( n == 0 ) {
				last = list - 1 ;
				a->kind = last->kind ;
				switch( a->kind ) {
				case PART_HANG :
					a->no = w->hang_num - 1 ;
					break ;
				case PART_ROPE :
					a->no = w->rope_num - 1 ;
					break ;
				case PART_CLOTH :
					a->no = w->cloth_num - 1 ;
					break ;
				default :
					a->no = w->sp_num - 1 ;
					break ;
				}
				a->data[0] = last->data ;
				n ++ ;
			}
			if( n < SWAY_SHINE_MAX ) {
				a->data[n] = list->data ;
				n ++ ;
			}
		}
		else {
			if( n ) {
				no ++ ;
				n = 0 ;
			}
			switch( list->kind ) {
			case PART_HANG :
				hang_set( hang, list->data ) ;
				w->hang_num ++ ;
				hang ++ ;
				break ;
			case PART_ROPE :
				node += rope_set( rope, list->data, node ) ;
				w->rope_num ++ ;
				rope ++ ;
				break ;
			case PART_CLOTH :
				node += cloth_set( cloth, list->data, node ) ;
				w->cloth_num ++ ;
				cloth ++ ;
				break ;
			case PART_SPHERE :
				w->sphere = list->data ;
				break ;
			case PART_VTX :
				w->vtx = list->data ;
				break ;
			default :
				sp_set( slot, sp, list->kind, list->data ) ;
				w->sp_num ++ ;
				sp ++ ;
				break ;
			}
		}
		list ++ ;
	}
	if( n ) no ++ ;
	w->alt_num = no ;
	w->reset = RESET_ALL ;
	w->shine = 0 ;
	hang_off[slot] = 0 ;
}

/* start a slot's parts afresh */
void sway_reset( Uint8 slot )
{
	sway_work[slot].reset = RESET_ALL ;
}

/* the same, but for what hangs */
void sway_reset_keep( Uint8 slot )
{
	sway_work[slot].reset = RESET_ALL & ~RESET_HANG ;
}

/* give the parts that have it the data for another shine */
static void alt_set( SWAY_WORK *w, Sint32 shine )
{
	SWAY_ALT *a ;
	SWAY_ROPE *r ;
	SWAY_CLOTH *c ;
	Sint32 i ;

	a = w->alt ;
	for( i = 0 ; i < w->alt_num ; i ++, a ++ ) {
		if( a->data[shine] != ALT_NONE ) {
			switch( a->kind ) {
			case PART_HANG :
				hang_set( &w->hang[a->no], a->data[shine] ) ;
				break ;
			case PART_ROPE :
				r = &w->rope[a->no] ;
				rope_set( r, a->data[shine], r->node ) ;
				break ;
			case PART_CLOTH :
				c = &w->cloth[a->no] ;
				cloth_set( c, a->data[shine], c->col[0].node ) ;
				break ;
			}
		}
	}
}

/* put the spheres of models and meshes back */
static void sphere_set( SWAY_SPHERE *p )
{
	Float *d ;
	Uint8 *obj ;
	Uint16 no ;

	no = 0xFFFF ;
	while( p->obj != OBJ_END ) {
		if( no != p->obj ) {
			no = p->obj ;
			obj = ( Uint8 * )sway_obj[no] ;
		}
		d = ( Float * )( obj + p->ofs ) ;
		*d ++ = p->f[0] ;
		*d ++ = p->f[1] ;
		*d ++ = p->f[2] ;
		*d ++ = p->f[3] ;
		p ++ ;
	}
}

/* put vertices back */
static void vtx_pos_set( SWAY_VTX *p )
{
	STG_VTX *d ;
	Uint8 *obj ;
	Uint16 no ;

	no = 0xFFFF ;
	while( p->obj != OBJ_END ) {
		if( no != p->obj ) {
			no = p->obj ;
			obj = ( Uint8 * )sway_obj[no] ;
		}
		d = ( STG_VTX * )( obj + p->ofs ) ;
		d->x.flag = FLAG_OF( ( &p->pos )->x ) | VTX_WHOLE ;
		d->y = p->pos.y ;
		d->z = p->pos.z ;
		p ++ ;
	}
}

/* move and draw a fighter's parts */
void sway_main( Uint8 pl, Uint8 slot, MATRIX *mtx )
{
	SWAY_WORK *w ;
	SWAY_HANG *hang ;
	SWAY_ROPE *rope ;
	SWAY_CLOTH *cloth ;
	SWAY_SP *sp ;
	MATRIX *m, *inv ;
	PL_INFO *p ;
	Sint32 i ;
	Uint8 shine ;
	Float fall ;

	w = &sway_work[slot] ;
	hang_on = 0 ;
	if( mlt_on ) sway_put = obj_put_ml ;
	else sway_put = obj_put_lit ;
	keep = keep_pos[pl] ;
	sway_pl = pl ;
	sway_slot = slot ;
	nlPushMatrix( NULL ) ;
	sway_obj = &chr_obj[slot][0] ;
	sway_mtx = mtx ;
	sway_inv = &inv_mtx[pl][0] ;
	inv = sway_inv ;
	m = sway_mtx ;
	if( fade_on[pl] ) {
		for( i = 0 ; i < BONE_MAX ; i ++ ) {
			nlCopyMatrix( inv, m ++ ) ;
			nlInvertMatrix( inv ++ ) ;
		}
	}
	else {
		for( i = 0 ; i < BONE_MAX ; i ++ ) {
			mtx_load_d( m ++ ) ;
			nlQuickInvertMatrix() ;
			mtx_store_d( inv ++ ) ;
		}
	}
	shine = pl_shine[slot] ;
	if( w->alt_num && shine != w->shine && shine < SWAY_SHINE_MAX ) alt_set( w, shine ) ;
	if( w->reset == RESET_ALL ) {
		if( w->sphere ) sphere_set( w->sphere ) ;
		if( w->vtx ) vtx_pos_set( w->vtx ) ;
	}
	/* a link that gets behind a pole is put back where it was the frame before */
	keep_on = 0 ;
	p = &pl_info[pl] ;
	if( p->chr == LEIFANG && ( p->costume == 0 || p->costume == 1 ) && p->act == ACT_OTHER && p->move == MOVE_LOSE ) keep_on = 1 ;
	sp = w->sp ;
	for( i = 0 ; i < w->sp_num ; i ++, sp ++ ) sp_main( slot, sp, w->reset ) ;
	hang = w->hang ;
	if( w->reset & RESET_HANG ) {
		for( i = 0 ; i < w->hang_num ; i ++, hang ++ ) hang_reset( hang ) ;
	}
	else {
		for( i = 0 ; i < w->hang_num ; i ++, hang ++ ) hang_main( pl, slot, hang, i ) ;
	}
	if( hang_on ) {
		if( fade_on[pl] ) {
			nlCopyMatrix( &sway_inv[BONE_HANG], &hang_mtx ) ;
			nlInvertMatrix( &sway_inv[BONE_HANG] ) ;
		}
		else {
			mtx_load_d( &hang_mtx ) ;
			nlFastInvertMatrix() ;
			mtx_store_d( &sway_inv[BONE_HANG] ) ;
		}
	}
	rope = w->rope ;
	if( w->reset & RESET_ROPE ) {
		for( i = w->rope_num ; i > 0 ; i --, rope ++ ) rope_reset( rope ) ;
	}
	else rope_main( rope, w->rope_num ) ;
	cloth = w->cloth ;
	if( w->reset & RESET_CLOTH ) {
		for( i = w->cloth_num ; i > 0 ; i --, cloth ++ ) {
			/* these start without their weight */
			if( pl_info[pl].chr == ROLAND || ( pl_info[pl].chr == LEIFANG && pl_info[pl].costume == 0 ) ) {
				fall = cloth->fall ;
				cloth->fall = 0.0F ;
				cloth_reset( cloth ) ;
				cloth->fall = fall ;
			}
			else cloth_reset( cloth ) ;
		}
	}
	else cloth_main( cloth, w->cloth_num ) ;
	w->reset = 0 ;
	w->shine = pl_shine[slot] ;
	nlPopMatrix( 1 ) ;
}

/* a partner that waits: only what has been knocked off, and the ropes on it; nothing sets state 3 */
void sway_main_wait( Uint8 pl, Uint8 slot, MATRIX *mtx )
{
	SWAY_WORK *w ;
	SWAY_HANG *hang ;
	SWAY_ROPE *rope ;
	MATRIX *m, *inv ;
	Sint32 i ;

	w = &sway_work[slot] ;
	hang_on = 0 ;
	if( mlt_on ) sway_put = obj_put_ml ;
	else sway_put = obj_put_lit ;
	sway_pl = pl ;
	sway_slot = slot ;
	nlPushMatrix( NULL ) ;
	sway_obj = &chr_obj[slot][0] ;
	sway_mtx = mtx ;
	sway_inv = &inv_mtx[pl][0] ;
	inv = sway_inv ;
	m = sway_mtx ;
	if( fade_on[pl] ) {
		for( i = 0 ; i < BONE_MAX ; i ++ ) {
			nlCopyMatrix( inv, m ++ ) ;
			nlInvertMatrix( inv ++ ) ;
		}
	}
	else {
		for( i = 0 ; i < BONE_MAX ; i ++ ) {
			mtx_load_d( m ++ ) ;
			nlFastInvertMatrix() ;
			mtx_store_d( inv ++ ) ;
		}
	}
	hang = w->hang ;
	for( i = 0 ; i < w->hang_num ; i ++, hang ++ ) {
		if( hang->state == HS_OFF || hang->state == 3 ) hang_main( pl, slot, hang, i ) ;
	}
	if( hang_on ) {
		if( fade_on[pl] ) {
			nlCopyMatrix( &sway_inv[BONE_HANG], &hang_mtx ) ;
			nlInvertMatrix( &sway_inv[BONE_HANG] ) ;
		}
		else {
			mtx_load_d( &hang_mtx ) ;
			nlFastInvertMatrix() ;
			mtx_store_d( &sway_inv[BONE_HANG] ) ;
		}
		rope = w->rope ;
		for( i = w->rope_num ; i > 0 ; i --, rope ++ ) {
			if( rope->bone == BONE_HANG ) rope_main( rope, 1 ) ;
		}
	}
	nlPopMatrix( 1 ) ;
}

/* a link that ends under the floor is turned up to it, at its length */
static void link_floor( VECTOR *v, Float y, Float floor, Float len )
{
	Float d ;

	if( floor > y + v->y ) {
		if( floor > y ) {
			d = floor - y ;
			if( d > len ) {
				v->x = 0.0F ;
				v->y = len ;
				v->z = 0.0F ;
			}
			else {
				v->y = 0.0F ;
				if( v->x == 0.0F && v->z == 0.0F ) v->x = 1.0F ;
				vec_set_length( v, sqrt( len * len - d * d ) ) ;
				v->y = d ;
			}
		}
		else {
			d = floor - y ;
			v->y = 0.0F ;
			if( v->x == 0.0F && v->z == 0.0F ) v->x = 1.0F ;
			vec_set_length( v, sqrt( len * len - d * d ) ) ;
			v->y = d ;
		}
	}
}

/* make a rope of its data; returns the nodes it takes */
static Sint32 rope_set( SWAY_ROPE *r, ROPE_DATA *data, SWAY_NODE *node )
{
	r->num = data->num ;
	r->bone = data->bone ;
	r->model = data->model ;
	r->kind = data->kind ;
	r->len = data->len ;
	r->fall = data->fall ;
	r->follow = data->follow ;
	r->damp = data->damp ;
	r->pos.x = data->pos.x ;
	r->pos.y = data->pos.y ;
	r->pos.z = data->pos.z ;
	r->dir.x = data->dir.x ;
	r->dir.y = data->dir.y ;
	r->dir.z = data->dir.z ;
	r->dir_rate = data->dir_rate ;
	r->node = node ;
	r->hit = data->hit ;
	r->obj = data->obj ;
	r->vtx = data->vtx ;
	r->vtx_ofs = data->vtx_ofs ;
	r->same = data->same ;
	r->tri = data->tri ;
	r->norm = data->norm ;
	r->norm_same = data->norm_same ;
	r->bend = data->bend ;
	r->wind = data->wind ;
	r->push_max = data->push_max ;
	r->ofs = data->ofs ;
	return r->num ;
}

/* a bone's matrix, or the one of a hung part that others hang from */
#pragma inline( part_mtx )
static MATRIX *part_mtx( Sint32 no )
{
	MATRIX *m ;

	if( no == BONE_HANG ) m = &hang_mtx ;
	else m = &sway_mtx[no] ;
	return m ;
}

#pragma inline( part_inv )
static MATRIX *part_inv( Sint32 no )
{
	return &sway_inv[no] ;
}

/* a rope at rest, hanging the way it is held */
static void rope_reset( SWAY_ROPE *r )
{
	SWAY_NODE *node ;
	SWAY_SAME *same ;
	Uint8 *obj ;
	VECTOR dir, v, pos ;
	Sint32 i ;
	Float len, floor ;

	mtx_load_d( part_mtx( r->bone ) ) ;
	nlCalcPoint( &r->pos, &pos ) ;
	nlCalcVector( &r->dir, &dir ) ;
	node = r->node ;
	len = r->len ;
	floor = floor_y_near( pos.x, pos.z ) + 0.001F ;
	for( i = r->num ; i > 0 ; i --, node ++ ) {
		v.x = dir.x ;
		v.y = dir.y - r->fall ;
		v.z = dir.z ;
		vec_set_length( &v, r->len ) ;
		vec_scale( &dir, r->dir_rate ) ;
		link_hit( r->hit, len, &pos, &v ) ;
		link_floor( &v, pos.y, floor, len ) ;
		node->dir.x = v.x ;
		node->dir.y = v.y ;
		node->dir.z = v.z ;
		node->pos.x = pos.x ;
		node->pos.y = pos.y ;
		node->pos.z = pos.z ;
		pos.x += v.x ;
		pos.y += v.y ;
		pos.z += v.z ;
		node->v.x = 0.0F ;
		node->v.y = 0.0F ;
		node->v.z = 0.0F ;
		node->push.x = 0.0F ;
		node->push.y = 0.0F ;
		node->push.z = 0.0F ;
	}
	if( r->obj[0] == OBJ_SKIN || r->obj[0] == OBJ_SKIN_PART ) {
		if( r->same ) {
			same = r->same ;
			obj = ( Uint8 * )sway_obj[r->obj[1]] ;
			while( same->to != LIST_END ) {
				( ( STG_VTX * )( obj + same->to ) )->nx = same->r ;
				same ++ ;
			}
		}
		rope_skin_put( r ) ;
	}
	else rope_put( r ) ;
}

/* move num ropes and draw them */
static void rope_main( SWAY_ROPE *r, Sint32 num )
{
	SWAY_NODE *node ;
	VECTOR *old ;
	STG_VTX *vtx, *at ;
	VECTOR dir, pos, v, push, d ;
	Sint32 dist, i ;
	Float floor, len, damp, bend, l ;

	dist = 0 ;
	for( ; num > 0 ; num --, r ++ ) {
		if( r->num == 0 ) continue ;
		if( r->bone == BONE_HANG && !hang_on ) continue ;
		if( r->kind != ROPE_AS_BONE ) {
			mtx_load_d( part_mtx( r->bone ) ) ;
			if( r->ofs ) {
				vtx = ( STG_VTX * )( ( Uint8 * )sway_obj[r->model] + r->ofs ) ;
				at = ( STG_VTX * )&r->pos ;
				at->x.flag = vtx->x.flag & ~VTX_WHOLE ;
				at->y = vtx->y ;
				at->z = vtx->z ;
			}
			nlCalcPoint( &r->pos, &pos ) ;
			wind_add( &sway_wind, dist, &pos ) ;
			dist = ( dist + 3 ) & 7 ;
			vec_scale( &sway_wind, r->wind ) ;
			nlCalcVector( &r->dir, &dir ) ;
			if( !game_hold ) {
				floor = floor_y_near( pos.x, pos.z ) + 0.001F ;
				node = r->node ;
				damp = r->damp ;
				old = &dir ;
				len = r->len ;
				bend = r->bend ;
				for( i = r->num ; i > 0 ; i -- ) {
					push.x = ( node->pos.x - pos.x ) * r->follow ;
					push.y = ( node->pos.y - pos.y ) * r->follow ;
					push.z = ( node->pos.z - pos.z ) * r->follow ;
					l = nlScalor( &push ) ;
					if( l > r->push_max ) {
						l = r->push_max / l ;
						push.x *= l ;
						push.y *= l ;
						push.z *= l ;
					}
					push.y -= r->fall ;
					push.x += sway_wind.x ;
					push.y += sway_wind.y ;
					push.z += sway_wind.z ;
					node->v.x = ( node->v.x + push.x - node->push.x ) * damp ;
					node->v.y = ( node->v.y + push.y - node->push.y ) * damp ;
					node->v.z = ( node->v.z + push.z - node->push.z ) * damp ;
					node->push.x = push.x ;
					node->push.y = push.y ;
					node->push.z = push.z ;
					v.x = node->dir.x + push.x + node->v.x + dir.x ;
					v.y = node->dir.y + push.y + node->v.y + dir.y ;
					v.z = node->dir.z + push.z + node->v.z + dir.z ;
					v.x += ( old->x - node->dir.x ) * bend ;
					v.y += ( old->y - node->dir.y ) * bend ;
					v.z += ( old->z - node->dir.z ) * bend ;
					vec_set_length( &v, len ) ;
					vec_scale( &dir, r->dir_rate ) ;
					link_hit( r->hit, len, &pos, &v ) ;
					link_floor( &v, pos.y, floor, len ) ;
					vec_step( &v, &node->pos, &pos ) ;
					old = &node->dir ;
					node ++ ;
				}
			}
		}
		if( r->obj[0] == OBJ_SKIN || r->obj[0] == OBJ_SKIN_PART ) rope_skin_put( r ) ;
		else rope_put( r ) ;
	}
}

/* push a link's end out of the shapes in its way */
static void link_hit( SWAY_HIT *hit, Float len, VECTOR *pos, VECTOR *v )
{
	VECTOR p, q ;
	Sint32 ret, on ;

	if( hit == NULL ) return ;
	on = 0 ;
	p.x = pos->x + v->x ;
	p.y = pos->y + v->y ;
	p.z = pos->z + v->z ;
	for( ; hit->kind != SHAPE_END ; hit ++ ) {
		mtx_load_d( part_inv( hit->bone ) ) ;
		vec_calc( &p, &q ) ;
		switch( hit->kind ) {
		case SHAPE_BOX :
			ret = hit_box( &q, &hit->u.box ) ;
			break ;
		case SHAPE_ROUND :
			ret = hit_round( &q, &hit->u.box ) ;
			break ;
		case SHAPE_POLE :
			ret = hit_pole( &q, &hit->u.pole ) ;
			break ;
		case SHAPE_BALL :
			ret = hit_ball( &q, &hit->u.ball ) ;
			break ;
		case SHAPE_OVAL :
			ret = hit_oval( &q, &hit->u.oval ) ;
			break ;
		}
		if( ret ) {
			mtx_load_d( part_mtx( hit->bone ) ) ;
			vec_calc( &q, &p ) ;
			on = 1 ;
		}
	}
	if( on ) {
		v->x = p.x - pos->x ;
		v->y = p.y - pos->y ;
		v->z = p.z - pos->z ;
		vec_set_length( v, len ) ;
	}
}

/* out of a box by its nearest side */
static Sint32 hit_box( VECTOR *p, HIT_BOX *h )
{
	Float d[6] ;
	Float *a, *b, *s ;
	Float min ;
	Sint32 i, no ;

	b = d ;
	s = &h->x0 ;
	a = &p->x ;
	*b = *a - *s ++ ;
	if( *b ++ < 0.0F ) return 0 ;
	*b = *s ++ - *a ++ ;
	if( *b ++ < 0.0F ) return 0 ;
	*b = *a - *s ++ ;
	if( *b ++ < 0.0F ) return 0 ;
	*b = *s ++ - *a ++ ;
	if( *b ++ < 0.0F ) return 0 ;
	*b = *a - *s ++ ;
	if( *b ++ < 0.0F ) return 0 ;
	*b = *s - *a ;
	if( *b < 0.0F ) return 0 ;
	b = d ;
	min = *b ++ ;
	no = 0 ;
	for( i = 1 ; i < 6 ; i ++, b ++ ) {
		if( min > *b ) {
			min = *b ;
			no = i ;
		}
	}
	switch( no ) {
	case 0 :
		p->x -= min ;
		break ;
	case 1 :
		p->x += min ;
		break ;
	case 2 :
		p->y -= min ;
		break ;
	case 3 :
		p->y += min ;
		break ;
	case 4 :
		p->z -= min ;
		break ;
	default :
		p->z += min ;
		break ;
	}
	return 1 ;
}

/* a box whose edges are rounded by half its depth */
static Sint32 hit_round( VECTOR *p, HIT_BOX *h )
{
	Float x, y, z, r, d, s ;

	if( p->x < h->x1 && p->x > h->x0 && p->y < h->y1 && p->y > h->y0 && p->z < h->z1 && p->z > h->z0 ) {
		r = ( h->z1 - h->z0 ) * 0.5F ;
		x = 0.0F ;
		if( p->x > h->x1 - r ) x = p->x - h->x1 + r ;
		else if( p->x < h->x0 + r ) x = p->x - h->x0 - r ;
		y = 0.0F ;
		if( p->y > h->y1 - r ) y = p->y - h->y1 + r ;
		else if( p->y < h->y0 + r ) y = p->y - h->y0 - r ;
		z = p->z - h->z0 - r ;
		d = sqrt( x * x + y * y + z * z ) ;
		if( d < r ) {
			s = 1.0F ;
			if( d ) s = ( r - d ) / d ;
			p->x += s * x ;
			p->y += s * y ;
			p->z += s * z ;
			return 1 ;
		}
	}
	return 0 ;
}

/* a pole with round ends along an axis */
static Sint32 hit_pole( VECTOR *p, HIT_POLE *h )
{
	Float *l, *a, *b ;
	Float x, y, z, r, from, to, d, s ;
	Sint32 ret ;

	ret = 0 ;
	switch( ( Sint32 )h->axis ) {
	case POLE_X :
		a = &p->z ;
		b = &p->y ;
		l = &p->x ;
		break ;
	case POLE_Y :
		a = &p->x ;
		b = &p->z ;
		l = &p->y ;
		break ;
	case POLE_Z :
		a = &p->x ;
		b = &p->y ;
		l = &p->z ;
		break ;
	}
	x = *a - h->a ;
	y = *b - h->b ;
	z = 0.0F ;
	to = h->to ;
	from = h->from ;
	if( *l > to ) z = *l - to ;
	else if( *l < from ) z = *l - from ;
	r = h->r ;
	d = sqrt( x * x + y * y + z * z ) ;
	if( d < r ) {
		s = 1.0F ;
		if( d ) {
			r -= d ;
			s = r / d ;
		}
		ret = 1 ;
		*a += s * x ;
		*b += s * y ;
		*l += s * z ;
	}
	return ret ;
}

/* a point pushed out of a ball; 1 if it was in it */
static Sint32 hit_ball( VECTOR *p, HIT_BALL *h )
{
	Float x, y, z, d, s ;
	Sint32 ret ;

	ret = 0 ;
	x = p->x - h->x ;
	y = p->y - h->y ;
	z = p->z - h->z ;
	d = sqrt( x * x + y * y + z * z ) ;
	if( d < h->r ) {
		s = 1.0F ;
		if( d ) s = ( h->r - d ) / d ;
		ret = 1 ;
		p->x += s * x ;
		p->y += s * y ;
		p->z += s * z ;
	}
	return ret ;
}

/* and out of an ellipsoid */
static Sint32 hit_oval( VECTOR *p, HIT_OVAL *h )
{
	Float x, y, z, rx, ry, rz ;
	Float d, s ;
	Sint32 ret ;

	ret = 0 ;
	rx = h->rx ;
	ry = h->ry ;
	rz = h->rz ;
	x = ( p->x - h->x ) / rx ;
	y = ( p->y - h->y ) / ry ;
	z = ( p->z - h->z ) / rz ;
	d = sqrt( x * x + y * y + z * z ) ;
	if( d < 1.0F ) {
		s = 1.0F ;
		if( d ) s = ( 1.0F - d ) / d ;
		p->x += s * ( x * rx ) ;
		p->y += s * ( y * ry ) ;
		p->z += s * ( z * rz ) ;
		ret = 1 ;
	}
	return ret ;
}

/* work out a model's normals from its triangles, and copy them to the vertices that share them */
static void norm_calc( Sint32 *obj, SWAY_TRI *tri, Sint32 *norm, Sint32 *same )
{
	VECTOR n ;
	VECTOR *a, *b, *c ;
	Sint32 *p ;
	Sint32 ofs, no ;
	Float x, y, z ;

	if( norm == NULL ) return ;
	p = norm ;
	while( *norm != LIST_END ) {
		no = *norm ;
		a = VTX_AT( obj, no ) ;
		norm ++ ;
		a->x = 0.0F ;
		a->y = 0.0F ;
		a->z = 0.0F ;
	}
	while( tri->a != 0xFFFF ) {
		a = VTX_AT( obj, tri->a ) ;
		b = VTX_AT( obj, tri->b ) ;
		c = VTX_AT( obj, tri->c ) ;
		vec_normal2( a ++, b ++, c ++, &n ) ;
		a->x += n.x ;
		b->x += n.x ;
		c->x += n.x ;
		a->y += n.y ;
		b->y += n.y ;
		c->y += n.y ;
		a->z += n.z ;
		b->z += n.z ;
		c->z += n.z ;
		tri ++ ;
	}
	norm = p ;
	while( *norm != LIST_END ) {
		no = *norm ++ ;
		a = VTX_AT( obj, no ) ;
		nlUnitVector( a ) ;
	}
	if( same ) {
		while( *same != LIST_END ) {
			no = *same ;
			a = VTX_AT( obj, no ) ;
			same ++ ;
			x = a->x ;
			y = a->y ;
			z = a->z ;
			no = *same ;
			while( no & OFS_MORE ) {
				ofs = no & ~OFS_MORE ;
				b = VTX_AT( obj, ofs ) ;
				same ++ ;
				b->x = x ;
				b->y = y ;
				b->z = z ;
				no = *same ;
			}
			b = VTX_AT( obj, no ) ;
			same ++ ;
			b->x = x ;
			b->y = y ;
			b->z = z ;
		}
	}
}

/* draw a rope a model a link, each turned the way its link goes */
static void rope_put( SWAY_ROPE *r )
{
	SWAY_NODE *node ;
	Float m[9] ;
	VECTOR dir[16] ;
	VECTOR *d ;
	Uint16 *list ;
	Sint32 *obj ;
	Float len ;
	Sint32 i ;
	Uint16 no ;

	mtx_load_d( part_inv( r->bone ) ) ;
	node = r->node ;
	d = dir ;
	for( i = r->num ; i > 0 ; i --, node ++ ) nlCalcVector( &node->dir, d ++ ) ;
	mtx_load_d( &view_mtx ) ;
	mtx_mul_d( part_mtx( r->bone ) ) ;
	mtx_store33( m ) ;
	nlTranslateV( &r->pos ) ;
	list = r->obj ;
	d = dir ;
	len = -r->len ;
	switch( r->kind ) {
	case ROPE_AS_BONE :
		mtx_load33( m ) ;
		for( i = r->num ; i > 0 ; i -- ) {
			no = *list ++ ;
			obj = sway_obj[no & OBJ_NO] ;
			if( no & OBJ_ENV ) nlObjPutCheapEnvMap( obj ) ;
			( *sway_put )( obj ) ;
			mtx_move_y( len ) ;
		}
		break ;
	case ROPE_TURN_XZ :
		for( i = r->num ; i > 0 ; i -- ) {
			mtx_load33( m ) ;
			mtx_rot_x( fatan2( d->z, d->y ) + DEG( 180 ) ) ;
			mtx_rot_z( fatan2( d->x, sqrt( d->y * d->y + d->z * d->z ) ) ) ;
			( *sway_put )( sway_obj[*list ++] ) ;
			mtx_move_y( len ) ;
			d ++ ;
		}
		break ;
	case ROPE_TURN_YX :
		for( i = r->num ; i > 0 ; i -- ) {
			mtx_load33( m ) ;
			mtx_rot_y( fatan2( d->x, d->z ) + DEG( 180 ) ) ;
			mtx_rot_x( fatan2( d->y, sqrt( d->x * d->x + d->z * d->z ) ) + DEG( 90 ) ) ;
			( *sway_put )( sway_obj[*list ++] ) ;
			mtx_move_y( len ) ;
			d ++ ;
		}
		break ;
	case ROPE_TURN_YZ :
		for( i = r->num ; i > 0 ; i -- ) {
			mtx_load33( m ) ;
			mtx_rot_y( fatan2( d->x, d->z ) - DEG( 90 ) ) ;
			mtx_rot_z( fatan2( d->y, sqrt( d->x * d->x + d->z * d->z ) ) + DEG( 90 ) ) ;
			( *sway_put )( sway_obj[*list ++] ) ;
			mtx_move_y( len ) ;
			d ++ ;
		}
		break ;
	case ROPE_BIG_ENV :
		mtx_load33( m ) ;
		for( i = r->num ; i > 0 ; i -- ) {
			no = *list ++ ;
			obj = sway_obj[no & OBJ_NO] ;
			if( no & OBJ_ENV ) {
				nlPushMatrix( NULL ) ;
				nlScale( 2.0F, 2.0F, 2.0F ) ;
				nlObjPutCheapEnvMap( obj ) ;
				nlPopMatrix( 1 ) ;
			}
			( *sway_put )( obj ) ;
			mtx_move_y( len ) ;
		}
		break ;
	}
}

/* bend one model along a rope and draw it */
static void rope_skin_put( SWAY_ROPE *r )
{
	SWAY_NODE *node ;
	SWAY_SAME *same ;
	VECTOR dir[16] ;
	VECTOR pos, p ;
	VECTOR *d, *next, *vtx, *from, *to ;
	Sint32 *obj, *list ;
	Sint32 i, no, ofs, env ;
	Float x, y, z ;

	mtx_load_d( part_inv( r->bone ) ) ;
	node = r->node ;
	d = dir ;
	for( i = r->num ; i > 0 ; i --, node ++ ) nlCalcVector( &node->dir, d ++ ) ;
	env = 0 ;
	no = r->obj[1] ;
	if( no & OBJ_ENV ) {
		env = 1 ;
		no &= OBJ_NO ;
	}
	obj = sway_obj[no] ;
	if( r->obj[0] == OBJ_SKIN_PART ) {
		pos.x = r->pos.x ;
		pos.y = r->pos.y ;
		pos.z = r->pos.z ;
	}
	else {
		pos.x = 0.0F ;
		pos.y = 0.0F ;
		pos.z = 0.0F ;
	}
	d = dir ;
	vtx = r->vtx ;
	list = r->vtx_ofs ;
	for( i = r->num ; i > 0 ; i -- ) {
		pos.x += d->x ;
		pos.y += d->y ;
		pos.z += d->z ;
		if( i != 1 ) {
			next = d + 1 ;
			x = d->x + next->x ;
			y = d->y + next->y ;
			z = d->z + next->z ;
			d = next ;
		}
		else {
			x = d->x ;
			y = d->y ;
			z = d->z ;
		}
		nlUnitMatrix() ;
		mtx_rot_x( fatan2( z, y ) + DEG( 180 ) ) ;
		mtx_rot_z( fatan2( x, sqrt( y * y + z * z ) ) ) ;
		while( vtx->x != VTX_END ) {
			ofs = *list ++ ;
			if( ofs != LIST_END ) {
				nlCalcVector( vtx, &p ) ;
				p.x += pos.x ;
				p.y += pos.y ;
				p.z += pos.z ;
				VTX_MARK( &p ) ;
				while( ofs & OFS_MORE ) {
					to = VTX_AT( obj, ofs & ~OFS_MORE ) ;
					VTX_PUT( to, &p ) ;
					ofs = *list ++ ;
				}
				to = VTX_AT( obj, ofs ) ;
				VTX_PUT( to, &p ) ;
			}
			vtx ++ ;
		}
		vtx ++ ;
	}
	if( r->tri ) norm_calc( obj, r->tri, r->norm, r->norm_same ) ;
	if( r->same ) {
		same = r->same ;
		while( same->to != LIST_END ) {
			from = VTX_AT( obj, same->from ) ;
			to = VTX_AT( obj, same->to ) ;
			VTX_PUT( to, from ) ;
			same ++ ;
		}
	}
	if( r->obj[0] == OBJ_SKIN ) {
		mtx_load_d( &view_mtx ) ;
		mtx_mul_d( part_mtx( r->bone ) ) ;
		nlTranslateV( &r->pos ) ;
		if( env ) nlObjPutCheapEnvMap( obj ) ;
		( *sway_put )( obj ) ;
	}
}

/* put a cloth's points in its model, by the bone it is on */
static void cloth_vtx_set( SWAY_CLOTH *c, MATRIX *mtx, Sint32 *obj )
{
	SWAY_NODE *node ;
	VECTOR p ;
	VECTOR *to ;
	Sint32 *list ;
	Sint32 i, j, ofs ;

	list = c->vtx_ofs ;
	if( list == NULL ) return ;
	mtx_load_d( part_inv( c->bone ) ) ;
	node = c->col[0].node ;
	for( i = c->col_num ; i > 0 ; i -- ) {
		node ++ ;
		for( j = c->row_num ; j > 0 ; j --, node ++ ) {
			ofs = *list ++ ;
			if( ofs != LIST_END ) {
				if( ofs & OFS_MORE ) {
					vec_calc( &node->pos, &p ) ;
					VTX_MARK( &p ) ;
					do {
						to = VTX_ADRS( obj, ofs & ~OFS_MORE ) ;
						VTX_PUT( to, &p ) ;
						ofs = *list ++ ;
					} while( ofs & OFS_MORE ) ;
					to = VTX_ADRS( obj, ofs ) ;
					VTX_PUT( to, &p ) ;
				}
				else {
					to = VTX_ADRS( obj, ofs ) ;
					vec_calc( &node->pos, to ) ;
					VTX_MARK( to ) ;
				}
			}
		}
	}
}

/* the same, for a model that is drawn where the points are; nothing calls it */
void cloth_vtx_copy( SWAY_CLOTH *c, Sint32 *obj )
{
	SWAY_NODE *node ;
	STG_VTX *to ;
	VECTOR p ;			/* not used */
	Float x ;
	Float y, z ;
	Sint32 *list ;
	Sint32 i, j, ofs ;

	list = c->vtx_ofs ;
	if( list == NULL ) return ;
	node = c->col[0].node ;
	for( i = c->col_num ; i > 0 ; i -- ) {
		node ++ ;
		for( j = c->row_num ; j > 0 ; j --, node ++ ) {
			ofs = *list ++ ;
			if( ofs != LIST_END ) {
				if( ofs & OFS_MORE ) {
					FLAG_OF( x ) = FLAG_OF( node->pos.x ) | VTX_WHOLE ;
					y = node->pos.y ;
					z = node->pos.z ;
					do {
						to = ( STG_VTX * )VTX_ADRS( obj, ofs & ~OFS_MORE ) ;
						to->x.f = x ;
						to->y = y ;
						to->z = z ;
						ofs = *list ++ ;
					} while( ofs & OFS_MORE ) ;
					to = ( STG_VTX * )VTX_ADRS( obj, ofs ) ;
					to->x.f = x ;
					to->y = y ;
					to->z = z ;
				}
				else {
					to = ( STG_VTX * )VTX_ADRS( obj, ofs ) ;
					to->x.flag = FLAG_OF( node->pos.x ) | VTX_WHOLE ;
					to->y = node->pos.y ;
					to->z = node->pos.z ;
				}
			}
		}
	}
}

/* put num points in a model by the matrix */
static void vtx_list_set( VECTOR *v, Sint32 *list, Sint32 num, Sint32 *obj )
{
	VECTOR p ;
	VECTOR *to ;
	Sint32 i, ofs ;

	if( list == NULL ) return ;
	for( i = num ; i > 0 ; i --, v ++ ) {
		ofs = *list ++ ;
		if( ofs != LIST_END ) {
			if( ofs & OFS_MORE ) {
				vec_calc( v, &p ) ;
				VTX_MARK( &p ) ;
				do {
					to = VTX_ADRS( obj, ofs & ~OFS_MORE ) ;
					VTX_PUT( to, &p ) ;
					ofs = *list ++ ;
				} while( ofs & OFS_MORE ) ;
				to = VTX_ADRS( obj, ofs ) ;
				VTX_PUT( to, &p ) ;
			}
			else {
				to = VTX_ADRS( obj, ofs ) ;
				vec_calc( v, to ) ;
				VTX_MARK( to ) ;
			}
		}
	}
}

/* make a cloth of its data; returns the nodes it takes */
static Sint32 cloth_set( SWAY_CLOTH *c, CLOTH_DATA *data, SWAY_NODE *node )
{
	CLOTH_COL *col ;
	VECTOR *pos ;
	Float len ;
	Sint32 num, i, ang ;

	c->open = data->open ;
	c->bone = data->bone ;
	c->disp = data->disp ;
	c->model = data->model ;
	c->col_num = data->col_num ;
	c->row_num = data->row_num ;
	if( data->mid == MID_HALF ) c->mid = c->col_num / 2 ;
	else c->mid = data->mid ;
	c->flag = data->flag ;
	c->len = data->len ;
	c->fall = data->fall ;
	c->follow = data->follow ;
	c->damp = data->damp ;
	c->out = data->out ;
	c->down = data->down ;
	c->dir_rate = data->dir_rate ;
	c->bend = data->bend ;
	c->wind = data->wind ;
	c->push_max = data->push_max ;
	c->pos = data->pos ;
	c->vtx_ofs = data->vtx_ofs ;
	c->hit = data->hit ;
	c->norm = data->norm ;
	c->tri = data->tri ;
	c->norm_same = data->norm_same ;
	c->pos_ofs = data->pos_ofs ;
	for( i = 0 ; i < c->row_num ; i ++ ) c->wide[i] = data->wide[i] ;
	col = c->col ;
	num = 0 ;
	pos = c->pos ;
	for( i = 0 ; i < c->col_num ; i ++, pos ++, col ++ ) {
		ang = data->ang[i] ;
		if( c->flag & CLOTH_X ) {
			if( ang == ANG_BY_POS ) ang = fatan2( pos->y, pos->z ) ;
			col->dir.x = -c->down ;
			col->dir.y = c->out * fsca_sin( ang ) ;
			col->dir.z = c->out * fsca_cos( ang ) ;
			col->ang = ang ;
		}
		else if( c->flag & CLOTH_Z ) {
			if( ang == ANG_BY_POS ) ang = fatan2( pos->y, pos->x ) ;
			else ang += DEG( 90 ) ;
			col->dir.x = c->out * fsca_cos( ang ) ;
			col->dir.y = c->out * fsca_sin( ang ) ;
			col->dir.z = -c->down ;
			col->ang = ang ;
		}
		else {
			if( ang == ANG_BY_POS ) ang = fatan2( pos->z, pos->x ) ;
			else ang += DEG( 90 ) ;
			col->dir.x = c->out * fsca_cos( ang ) ;
			col->dir.y = -c->down ;
			col->dir.z = c->out * fsca_sin( ang ) ;
			col->ang = ang ;
		}
		len = data->col_len[i] ;
		if( len == COL_DEFAULT ) col->len = data->len ;
		else col->len = len ;
		col->node = node ;
		node += c->row_num + 1 ;
		num += c->row_num + 1 ;
	}
	return num ;
}

/* two columns' links that end too far apart are drawn together, each by half; a tight cloth's always
   are */
#pragma inline( link_pull )
static void link_pull( VECTOR *pa, VECTOR *pb, VECTOR *va, VECTOR *vb, Float len )
{
	Float x, y, z, l, s ;

	x = pa->x + va->x - pb->x - vb->x ;
	y = pa->y + va->y - pb->y - vb->y ;
	z = pa->z + va->z - pb->z - vb->z ;
	l = sqrt( x * x + y * y + z * z ) ;
	if( ( l > len ) | cloth_tight ) {
		s = ( l - len ) * 0.5F / l ;
		x *= s ;
		y *= s ;
		z *= s ;
		va->x -= x ;
		vb->x += x ;
		va->y -= y ;
		vb->y += y ;
		va->z -= z ;
		vb->z += z ;
	}
}

/* a cloth at rest, hanging the way it is held */
static void cloth_reset( SWAY_CLOTH *c )
{
	CLOTH_COL *col, *next ;
	SWAY_NODE *node ;
	VECTOR cur[CLOTH_COL_MAX], nxt[CLOTH_COL_MAX], dir[CLOTH_COL_MAX] ;
	VECTOR base ;
	VECTOR tmp ;			/* not used */
	VECTOR at ;
	VECTOR *a, *b, *a2, *b2 ;
	VECTOR *p, *v, *pos, *p1, *v1, *p2, *v2 ;
	STG_VTX *vtx ;
	MATRIX *mtx ;
	Sint32 *obj, *list ;
	Sint32 row, i, n ;
	Float floor, len, wide ;
	Uint8 num ;

	cloth_tight = 0 ;
	if( c->flag & CLOTH_TIGHT ) cloth_tight = 1 ;
	mtx = part_mtx( c->bone ) ;
	obj = sway_obj[c->model] ;
	if( game_hold == 0 ) {
		if( c->row_num ) {
			mtx_load_d( mtx ) ;
			nlGetTranslate( &base ) ;
			pos = c->pos ;
			col = c->col ;
			v = &dir[0] ;
			p = &cur[0] ;
			if( c->flag & CLOTH_TWO_BONE ) {
				for( i = 0 ; i < c->col_num ; i ++ ) {
					if( pos->x == POS_NEXT_BONE ) {
						mtx_load_d( &sway_mtx[( Sint32 )c->bone + BONE_NEXT] ) ;
						pos ++ ;
					}
					nlCalcPoint( pos ++, p ++ ) ;
					nlCalcVector( &col->dir, v ++ ) ;
					col ++ ;
				}
				mtx_load_d( part_inv( c->bone ) ) ;
				list = c->pos_ofs ;
				vtx_list_set( &cur[6], list, 6, obj ) ;		/* the points on the second bone */
			}
			else if( c->flag & CLOTH_BY_VTX ) {
				list = c->pos_ofs ;
				for( i = c->col_num ; i > 0 ; i -- ) {
					vtx = ( STG_VTX * )VTX_AT( obj, *list ) ;
					FLAG_OF( at.x ) = vtx->x.flag & ~VTX_WHOLE ;
					at.y = vtx->y ;
					at.z = vtx->z ;
					nlCalcPoint( &at, p ++ ) ;
					nlCalcVector( &col->dir, v ++ ) ;
					col ++ ;
					list ++ ;
				}
			}
			else {
				for( i = c->col_num ; i > 0 ; i -- ) {
					nlCalcPoint( pos ++, p ++ ) ;
					nlCalcVector( &col->dir, v ++ ) ;
					col ++ ;
				}
			}
		}
		floor = floor_y_near( base.x, base.z ) + 0.002F ;
		for( row = 0 ; row < c->row_num ; row ++ ) {
			col = c->col ;
			p = &cur[0] ;
			v = &nxt[0] ;
			pos = &dir[0] ;
			if( c->flag & CLOTH_LOOP ) {
				if( row == 0 ) {
					num = c->col_num ;
					c->col_num = num - 1 ;
					c->open = 0 ;
				}
				else if( row == 1 ) {
					c->col_num = num ;
					c->open = 1 ;
				}
			}
			for( i = c->col_num ; i > 0 ; i -- ) {
				len = col->len ;
				node = col->node + row ;
				node->v.x = 0.0F ;
				node->v.y = 0.0F ;
				node->v.z = 0.0F ;
				node->push.x = 0.0F ;
				node->push.y = 0.0F ;
				node->push.z = 0.0F ;
				v->x = pos->x ;
				v->y = pos->y - c->fall ;
				v->z = pos->z ;
				vec_set_length( v, len ) ;
				vec_scale( pos, c->dir_rate ) ;
				link_floor( v, p->y, floor, len ) ;
				pos ++ ;
				v = v + 1 ;
				col ++ ;
				p ++ ;
			}
			if( c->open == 0 ) {
				n = c->col_num ;
				v1 = &nxt[n - 1] ;
				i = n ;
				p1 = &cur[n - 1] ;
				v2 = &nxt[0] ;
				p2 = &cur[0] ;
				col = &c->col[n - 1] ;
				next = c->col ;
			}
			else {
				v1 = &nxt[0] ;
				v2 = &nxt[1] ;
				p1 = &cur[0] ;
				p2 = &cur[1] ;
				i = c->col_num - 1 ;
				col = &c->col[0] ;
				next = &c->col[1] ;
			}
			for( ; i > 0 ; i -- ) {
				link_hit2( c->hit, col->len, next->len, p1, v1, p2, v2 ) ;
				p1 = p2 ;
				v1 = v2 ;
				col = next ;
				p2 ++ ;
				v2 ++ ;
				next ++ ;
			}
			wide = c->wide[row] ;
			if( c->open == 0 ) {
				p2 = &cur[0] ;
				v2 = &nxt[0] ;
				p1 = &cur[c->col_num - 1] ;
				v1 = &nxt[c->col_num - 1] ;
				for( i = c->col_num ; i > 0 ; i -- ) {
					link_pull( p2, p1, v2, v1, wide ) ;
					p1 = p2 ;
					v1 = v2 ;
					p2 = p1 + 1 ;
					v2 ++ ;
				}
			}
			else {
				n = c->mid ;
				p1 = &cur[0] ;
				v1 = &nxt[0] ;
				for( i = n ; i > 0 ; i -- ) {
					p2 = p1 + 1 ;
					v2 = v1 + 1 ;
					link_pull( p1, p2, v1, v2, wide ) ;
					p1 = p2 ;
					v1 = v2 ;
				}
				p1 = &cur[c->col_num - 1] ;
				v1 = &nxt[c->col_num - 1] ;
				for( i = c->col_num - n - 1 ; i > 0 ; i -- ) {
					p2 = p1 - 1 ;
					v2 = v1 - 1 ;
					link_pull( p1, p2, v1, v2, wide ) ;
					p1 = p2 ;
					v1 = v2 ;
				}
			}
			col = c->col ;
			p1 = &cur[0] ;
			v1 = &nxt[0] ;
			for( i = c->col_num ; i > 0 ; i --, col ++, p1 ++, v1 ++ ) {
				node = col->node + row ;
				a = &node->pos ;
				b = &node->dir ;
				if( 0 ) a->z = p1->z ;	/* forced */
				a->x = p1->x ;
				b->x = v1->x ;
				p1->x += v1->x ;
				a->y = p1->y ;
				b->y = v1->y ;
				p1->y += v1->y ;
				a->z = p1->z ;
				b->z = v1->z ;
				p1->z += v1->z ;
			}
			if( ( c->flag & CLOTH_LOOP ) && row == 0 ) {
				n = c->col_num ;
				next = c->col ;
				col = next ;
				a2 = &col->node->pos ;
				b2 = &col->node->dir ;
				next += n ;
				a = &next->node->pos ;
				b = &next->node->dir ;
				p1 = &cur[n] ;
				v1 = &nxt[n] ;
				p2 = &cur[0] ;
				v2 = &nxt[0] ;
				a->x = a2->x ;
				b->x = b2->x ;
				p1->x = p2->x ;
				v1->x = v2->x ;
				a->y = a2->y ;
				b->y = b2->y ;
				p1->y = p2->y ;
				v1->y = v2->y ;
				a->z = a2->z ;
				b->z = b2->z ;
				p1->z = p2->z ;
				v1->z = v2->z ;
				if( 0 ) p1->z = a2->z + b2->z ;	/* forced */
				if( 0 ) b->z = a2->z + b2->z ;	/* forced */
			}
		}
		col = c->col ;
		p = &cur[0] ;
		for( i = c->col_num ; i > 0 ; i --, col ++, p ++ ) {
			node = col->node + row ;
			node->pos.x = p->x ;
			node->pos.y = p->y ;
			node->pos.z = p->z ;
		}
		cloth_vtx_set( c, mtx, obj ) ;
	}
	if( c->disp ) {
		mtx_load_d( &view_mtx ) ;
		mtx_mul_d( mtx ) ;
		( *sway_put )( obj ) ;
	}
}

/* a vector's length, by its product with itself */
#pragma inline_asm( vec_length )
static Float vec_length( Float x, Float y, Float z )
{
	FLDI0	FR7
	FIPR	FV4,FV4
	FMOV	FR7,FR0
	FSQRT	FR0
}

/* move num cloths and draw them */
static void cloth_main( SWAY_CLOTH *c, Sint32 cloth_num )
{
	CLOTH_COL *col, *next ;
	SWAY_NODE *node ;
	VECTOR cur[CLOTH_COL_MAX], nxt[CLOTH_COL_MAX], dir[CLOTH_COL_MAX] ;
	VECTOR base, at ;
	VECTOR *a, *b, *a2, *b2 ;
	VECTOR *p, *v, *pos, *p1, *v1, *p2, *v2 ;
	STG_VTX *vtx ;
	MATRIX *mtx ;
	Sint32 *obj, *list ;
	Sint32 row, i, n, dist ;
	Float floor, wide, damp, bend, follow ;
	register Float l ;
	Float len ;
	register Float x, y, z ;
	Uint8 num ;
	VECTOR *old ;

	dist = 0 ;
	for( ; cloth_num > 0 ; cloth_num --, c ++ ) {
		if( c->bone == BONE_HANG && hang_on == 0 ) continue ;
		cloth_tight = 0 ;
		if( c->flag & CLOTH_TIGHT ) cloth_tight = 1 ;
		mtx = part_mtx( c->bone ) ;
		obj = sway_obj[c->model] ;
		if( game_hold == 0 ) {
			if( c->row_num ) {
				mtx_load_d( mtx ) ;
				nlGetTranslate( &base ) ;
				pos = c->pos ;
				col = c->col ;
				p = cur ;
				v = dir ;
				if( c->flag & CLOTH_TWO_BONE ) {
					for( i = 0 ; i < c->col_num ; i ++ ) {
						if( pos->x == POS_NEXT_BONE ) {
							mtx_load_d( &sway_mtx[( Sint32 )c->bone + BONE_NEXT] ) ;
							pos ++ ;
						}
						nlCalcPoint( pos ++, p ++ ) ;
						nlCalcVector( &col->dir, v ++ ) ;
						col ++ ;
					}
					mtx_load_d( part_inv( c->bone ) ) ;
					vtx_list_set( &cur[6], c->pos_ofs, 6, obj ) ;		/* the points on the second bone */
				}
				else if( c->flag & CLOTH_BY_VTX ) {
					list = c->pos_ofs ;
					for( i = c->col_num ; i > 0 ; i -- ) {
						vtx = ( STG_VTX * )VTX_AT( obj, *list ) ;
						FLAG_OF( at.x ) = vtx->x.flag & ~VTX_WHOLE ;
						at.y = vtx->y ;
						at.z = vtx->z ;
						nlCalcPoint( &at, p ++ ) ;
						nlCalcVector( &col->dir, v ++ ) ;
						col ++ ;
						list ++ ;
					}
				}
				else {
					for( i = c->col_num ; i > 0 ; i -- ) {
						nlCalcPoint( pos ++, p ++ ) ;
						nlCalcVector( &col->dir, v ++ ) ;
						col ++ ;
					}
				}
			}
			wind_add( &sway_wind, dist, &base ) ;
			dist = ( dist + 3 ) & 7 ;
			follow = c->wind ;
			sway_wind.x *= follow ;
			sway_wind.y *= follow ;
			sway_wind.z *= follow ;
			floor = floor_y_near( base.x, base.z ) + c->row_num * 0.001F + 0.002F ;
			damp = c->damp ;
			bend = c->bend ;
			for( row = 0 ; row < c->row_num ; row ++ ) {
				col = c->col ;
				p = &cur[0] ;
				v = &nxt[0] ;
				pos = &dir[0] ;
				if( c->flag & CLOTH_LOOP ) {
					if( row == 0 ) {
						num = c->col_num ;
						c->col_num = num - 1 ;
						c->open = 0 ;
					}
					else if( row == 1 ) {
						c->col_num = num ;
						c->open = 1 ;
					}
				}
				for( i = c->col_num ; i > 0 ; col ++, p ++, v ++, pos ++, i -- ) {
					len = col->len ;
					node = col->node + row ;
					x = ( node->pos.x - p->x ) * c->follow ;
					y = ( node->pos.y - p->y ) * c->follow ;
					z = ( node->pos.z - p->z ) * c->follow ;
					l = vec_length( x, y, z ) ;
					if( l > c->push_max ) {
						l = c->push_max / l ;
						x *= l ;
						y *= l ;
						z *= l ;
					}
					y -= c->fall ;
					x += sway_wind.x ;
					y += sway_wind.y ;
					z += sway_wind.z ;
					node->v.x = ( node->v.x + x - node->push.x ) * damp ;
					node->v.y = ( node->v.y + y - node->push.y ) * damp ;
					node->v.z = ( node->v.z + z - node->push.z ) * damp ;
					node->push.x = x ;
					node->push.y = y ;
					node->push.z = z ;
					v->x = node->dir.x + x + node->v.x + pos->x ;
					v->y = node->dir.y + y + node->v.y + pos->y ;
					v->z = node->dir.z + z + node->v.z + pos->z ;
					if( 0 ) mtx_load_d( mtx ) ;	/* forced */
					if( row == 0 ) old = pos ;
					else old = &node[-1].dir ;
					v->x += ( old->x - node->dir.x ) * bend ;
					v->y += ( old->y - node->dir.y ) * bend ;
					v->z += ( old->z - node->dir.z ) * bend ;
					vec_set_length( v, len ) ;
					vec_scale( pos, c->dir_rate ) ;
					link_floor( v, p->y, floor, len ) ;
				}
				wide = c->wide[row] ;
				if( 0 ) damp = bend ;	/* forced */
				if( 0 ) cloth_tight = 1 ;	/* forced */
				if( c->open == 0 ) {
					p1 = &cur[c->col_num - 1] ;
					p2 = &cur[0] ;
					v1 = &nxt[c->col_num - 1] ;
					v2 = &nxt[0] ;
					for( i = c->col_num ; i > 0 ; i -- ) {
						link_pull( p2, p1, v2, v1, wide ) ;
						p1 = p2 ;
						v1 = v2 ;
						p2 ++ ;
						v2 ++ ;
						if( 0 ) floor = p2->y - wide ;	/* forced */
						if( 0 ) floor = p2->y + wide ;	/* forced */
					}
				}
				else {
					n = c->mid ;
					p1 = &cur[0] ;
					v1 = &nxt[0] ;
					for( i = n ; i > 0 ; i -- ) {
						p2 = p1 + 1 ;
						v2 = v1 + 1 ;
						link_pull( p1, p2, v1, v2, wide ) ;
						p1 = p2 ;
						v1 = v2 ;
					}
					p1 = &cur[c->col_num - 1] ;
					v1 = &nxt[c->col_num - 1] ;
					for( i = c->col_num - n - 1 ; i > 0 ; i -- ) {
						p2 = p1 - 1 ;
						v2 = v1 - 1 ;
						link_pull( p1, p2, v1, v2, wide ) ;
						p1 = p2 ;
						v1 = v2 ;
					}
				}
				v2 = &nxt[0] ;
				p2 = &cur[0] ;
				if( c->open == 0 ) {
					n = c->col_num ;
					v1 = &nxt[n - 1] ;
					p1 = &cur[n - 1] ;
					i = n ;
					col = &c->col[n - 1] ;
					next = c->col ;
				}
				else {
					if( c->flag & CLOTH_HIT_END ) {
						link_hit( c->hit, len, p2, v2 ) ;
						link_hit( c->hit, len, &cur[c->col_num - 1], &nxt[c->col_num - 1] ) ;
					}
					v1 = &nxt[0] ;
					v2 = &nxt[1] ;
					p1 = &cur[0] ;
					p2 = &cur[1] ;
					i = c->col_num - 1 ;
					col = &c->col[0] ;
					next = &c->col[1] ;
				}
				for( ; i > 0 ; i -- ) {
					link_hit2( c->hit, col->len, next->len, p1, v1, p2, v2 ) ;
					col = next ;
					v1 = v2 ;
					p1 = p2 ;
					next ++ ;
					p2 ++ ;
					v2 ++ ;
				}
				col = c->col ;
				p1 = &cur[0] ;
				v1 = &nxt[0] ;
				for( i = c->col_num ; i > 0 ; i --, col = col + 1, p1 ++, v1 ++ ) {
					node = col->node + row ;
					a = &node->pos ;
					b = &node->dir ;
					a->x = p1->x ;
					b->x = v1->x ;
					p1->x += v1->x ;
					a->y = p1->y ;
					b->y = v1->y ;
					p1->y += v1->y ;
					a->z = p1->z ;
					b->z = v1->z ;
					p1->z += v1->z ;
				}
				if( ( c->flag & CLOTH_LOOP ) && row == 0 ) {
					v2 = &nxt[0] ;
					p2 = &cur[0] ;
					next = c->col ;
					col = next ;
					n = c->col_num ;
					a2 = &col->node->pos ;
					b2 = &col->node->dir ;
					next += n ;
					a = &next->node->pos ;
					b = &next->node->dir ;
					p1 = &cur[n] ;
					v1 = &nxt[n] ;
					a->x = a2->x ;
					b->x = b2->x ;
					p1->x = p2->x ;
					v1->x = v2->x ;
					a->y = a2->y ;
					b->y = b2->y ;
					p1->y = p2->y ;
					v1->y = v2->y ;
					a->z = a2->z ;
					b->z = b2->z ;
					p1->z = p2->z ;
					v1->z = v2->z ;
					if( 0 ) p2->z = a2->z * b2->z + a2->y * b2->y + a2->x ;	/* forced */
				}
				floor -= 0.001F ;
			}
			col = c->col ;
			p = &cur[0] ;
			for( i = c->col_num ; i > 0 ; col ++, p ++, i -- ) {
				node = col->node + row ;
				node->pos.x = p->x ;
				node->pos.y = p->y ;
				node->pos.z = p->z ;
			}
			cloth_vtx_set( c, mtx, obj ) ;
			if( c->tri ) norm_calc( obj, c->tri, c->norm, c->norm_same ) ;
		}
		if( c->disp ) {
			mtx_load_d( &view_mtx ) ;
			mtx_mul_d( mtx ) ;
			( *sway_put )( obj ) ;
		}
	}
}

/* keep two ends that are side by side out of the shapes in their way: the line between them is */
static void link_hit2( SWAY_HIT *hit, Float len1, Float len2, VECTOR *p1, VECTOR *v1, VECTOR *p2, VECTOR *v2 )
{
	VECTOR e1, e2, q1, q2 ;
	Sint32 ret, on ;

	if( hit == NULL ) return ;
	e1.x = p1->x + v1->x ;
	e2.x = p2->x + v2->x ;
	e1.y = p1->y + v1->y ;
	e2.y = p2->y + v2->y ;
	e1.z = p1->z + v1->z ;
	e2.z = p2->z + v2->z ;
	on = 0 ;
	for( ; hit->kind != SHAPE_END ; hit ++ ) {
		mtx_load_d( part_inv( hit->bone ) ) ;
		vec_calc( &e1, &q1 ) ;
		vec_calc( &e2, &q2 ) ;
		switch( hit->kind ) {
		case SHAPE_POLE :
			ret = hit_pole2( &q1, &q2, &hit->u.pole ) ;
			break ;
		case SHAPE_BALL :
			ret = hit_ball2( &q1, &q2, &hit->u.ball ) ;
			break ;
		case SHAPE_OVAL :
			ret = hit_oval2( &q1, &q2, &hit->u.oval ) ;
			break ;
		}
		if( ret ) {
			mtx_load_d( part_mtx( hit->bone ) ) ;
			vec_calc( &q1, &e1 ) ;
			vec_calc( &q2, &e2 ) ;
			on = 1 ;
		}
	}
	if( on ) {
		v1->x = e1.x - p1->x ;
		v2->x = e2.x - p2->x ;
		v1->y = e1.y - p1->y ;
		v2->y = e2.y - p2->y ;
		v1->z = e1.z - p1->z ;
		v2->z = e2.z - p2->z ;
		vec_set_length( v1, len1 ) ;
		vec_set_length( v2, len2 ) ;
	}
}

/* move a line out of a pole, by its nearest point to the axis */
static Sint32 hit_pole2( VECTOR *p1, VECTOR *p2, HIT_POLE *h )
{
	Float px, py, pz, dx, dy, dz, l, s, t, x, y, z ;
	Sint32 ret ;

	ret = 0 ;
	switch( ( Sint32 )h->axis ) {
	case POLE_X :
		pz = p1->z - h->a ;
		py = p1->y - h->b ;
		dz = p2->z - p1->z ;
		dy = p2->y - p1->y ;
		if( dz == 0.0F && dy == 0.0F ) break ;
		t = ( -( pz * dz ) - py * dy ) / ( dz * dz + dy * dy ) ;
		if( t < 0.0F ) t = 0.0F ;
		else if( t > 1.0F ) t = 1.0F ;
		z = pz + t * dz ;
		y = py + t * dy ;
		x = p1->x + t * ( p2->x - p1->x ) ;
		if( x > h->to ) x -= h->to ;
		else if( x < h->from ) x -= h->from ;
		else x = 0.0F ;
		l = sqrt( x * x + y * y + z * z ) ;
		if( l < h->r ) {
			s = 1.0F ;
			if( l ) s = ( h->r - l ) / l ;
			p1->x += s * x ;
			p2->x += s * x ;
			p1->y += s * y ;
			p2->y += s * y ;
			p1->z += s * z ;
			p2->z += s * z ;
			ret = 1 ;
		}
		break ;
	case POLE_Y :
		px = p1->x - h->a ;
		pz = p1->z - h->b ;
		dx = p2->x - p1->x ;
		dz = p2->z - p1->z ;
		if( dz == 0.0F && dy == 0.0F ) break ;		/* dy is not set: meant for dx */
		t = ( -( px * dx ) - pz * dz ) / ( dx * dx + dz * dz ) ;
		if( t < 0.0F ) t = 0.0F ;
		else if( t > 1.0F ) t = 1.0F ;
		x = px + t * dx ;
		z = pz + t * dz ;
		y = p1->y + t * ( p2->y - p1->y ) ;
		if( y > h->to ) y -= h->to ;
		else if( y < h->from ) y -= h->from ;
		else y = 0.0F ;
		l = sqrt( x * x + y * y + z * z ) ;
		if( l < h->r ) {
			s = 1.0F ;
			if( l ) s = ( h->r - l ) / l ;
			p1->x += s * x ;
			p2->x += s * x ;
			p1->y += s * y ;
			p2->y += s * y ;
			p1->z += s * z ;
			p2->z += s * z ;
			ret = 1 ;
		}
		break ;
	case POLE_Z :
		px = p1->x - h->a ;
		py = p1->y - h->b ;
		dx = p2->x - p1->x ;
		dy = p2->y - p1->y ;
		if( dx == 0.0F && dy == 0.0F ) break ;
		t = ( -( px * dx ) - py * dy ) / ( dx * dx + dy * dy ) ;
		if( t < 0.0F ) t = 0.0F ;
		else if( t > 1.0F ) t = 1.0F ;
		x = px + t * dx ;
		y = py + t * dy ;
		z = p1->z + t * ( p2->z - p1->z ) ;
		if( z > h->to ) z -= h->to ;
		else if( z < h->from ) z -= h->from ;
		else z = 0.0F ;
		l = sqrt( x * x + y * y + z * z ) ;
		if( l < h->r ) {
			if( keep_on && px * dy - py * dx > 0.0F ) {
				p1->x = keep[0].x ;
				p1->y = keep[0].y ;
				p2->x = keep[1].x ;
				p2->y = keep[1].y ;
			}
			else {
				s = 1.0F ;
				if( l ) s = ( h->r - l ) / l ;
				p1->x += s * x ;
				p2->x += s * x ;
				p1->y += s * y ;
				p2->y += s * y ;
				p1->z += s * z ;
				p2->z += s * z ;
			}
			ret = 1 ;
		}
		break ;
	}
	if( keep_on ) {
		keep->x = p1->x ;
		keep->y = p1->y ;
		keep->z = p1->z ;
		keep ++ ;
		keep->x = p2->x ;
		keep->y = p2->y ;
		keep->z = p2->z ;
		keep ++ ;
	}
	return ret ;
}

/* the line from p1 to p2 pushed out of a ball, both its ends alike; 1 if it was in it */
static Sint32 hit_ball2( VECTOR *p1, VECTOR *p2, HIT_BALL *h )
{
	Float px, py, pz, dx, dy, dz, x, y, z, t, l, s ;
	Sint32 ret ;

	ret = 0 ;
	px = p1->x - h->x ;
	dx = p2->x - p1->x ;
	py = p1->y - h->y ;
	dy = p2->y - p1->y ;
	pz = p1->z - h->z ;
	dz = p2->z - p1->z ;
	if( dx != 0.0F || dy != 0.0F || dz != 0.0F ) {
		t = ( -( px * dx ) - py * dy - pz * dz ) / ( dx * dx + dy * dy + dz * dz ) ;
		if( t < 0.0F ) t = 0.0F ;
		else if( t > 1.0F ) t = 1.0F ;
		x = px + t * dx ;
		y = py + t * dy ;
		z = pz + t * dz ;
		l = sqrt( x * x + y * y + z * z ) ;
		if( l < h->r ) {
			s = 1.0F ;
			if( l ) s = ( h->r - l ) / l ;
			p1->x += s * x ;
			p2->x += s * x ;
			p1->y += s * y ;
			p2->y += s * y ;
			p1->z += s * z ;
			p2->z += s * z ;
			ret = 1 ;
		}
	}
	return ret ;
}

/* the same for an ellipsoid; while keep_on is set, a line that passes it on the one side goes back to keep */
static Sint32 hit_oval2( VECTOR *p1, VECTOR *p2, HIT_OVAL *h )
{
	Float px, py, pz, dx, dy, dz, x, y, z, rx, ry, rz ;
	Float t, l, s ;
	Sint32 ret ;

	ret = 0 ;
	rx = h->rx ;
	ry = h->ry ;
	rz = h->rz ;
	px = ( p1->x - h->x ) / rx ;
	dx = ( p2->x - p1->x ) / rx ;
	py = ( p1->y - h->y ) / ry ;
	dy = ( p2->y - p1->y ) / ry ;
	pz = ( p1->z - h->z ) / rz ;
	dz = ( p2->z - p1->z ) / rz ;
	if( dx != 0.0F || dy != 0.0F || dz != 0.0F ) {
		t = ( -( px * dx ) - py * dy - pz * dz ) / ( dx * dx + dy * dy + dz * dz ) ;
		if( t < 0.0F ) t = 0.0F ;
		else if( t > 1.0F ) t = 1.0F ;
		x = px + t * dx ;
		y = py + t * dy ;
		z = pz + t * dz ;
		l = sqrt( x * x + y * y + z * z ) ;
		if( l < 1.0F ) {
			if( keep_on && px * dz - pz * dx > 0.0F ) {
				p1->x = keep[0].x ;
				p1->y = keep[0].y ;
				p1->z = keep[0].z ;
				p2->x = keep[1].x ;
				p2->y = keep[1].y ;
				p2->z = keep[1].z ;
			}
			else {
				s = 1.0F ;
				if( l ) s = ( 1.0F - l ) / l ;
				p1->x += s * ( x * rx ) ;
				p2->x += s * ( x * rx ) ;
				p1->y += s * ( y * ry ) ;
				p2->y += s * ( y * ry ) ;
				p1->z += s * ( z * rz ) ;
				p2->z += s * ( z * rz ) ;
			}
			ret = 1 ;
		}
	}
	if( keep_on ) {
		keep->x = p1->x ;
		keep->y = p1->y ;
		keep->z = p1->z ;
		keep ++ ;
		keep->x = p2->x ;
		keep->y = p2->y ;
		keep->z = p2->z ;
		keep ++ ;
	}
	return ret ;
}

/* the parts of a body that knock against what has come off, from bone to bone */
static HANG_BONE hang_bone[HANG_BONE_MAX] = {
	{ BONE_HEAD, BONE_WAIST, 0.15F },
	{ BONE_ARM, BONE_HAND, 0.05F },
	{ BONE_ARM2, BONE_HAND2, 0.05F },
	{ BONE_THIGH, BONE_FOOT, 0.1F },
	{ BONE_THIGH2, BONE_FOOT2, 0.1F },
};

static STREAM stream_a[] = {
	{ 17.102F, -27.198F, 6.254F, -14.507F, 0.0F },
	{ 21.192F, -23.427F, 23.76F, -11.908F, 0.0F },
	{ 24.011F, -11.365F, 14.761F, -1.052F, 0.0F },
	{ 10.926F, -6.124F, 12.84F, -0.905F, 0.0F },
	{ 9.61F, -8.834F, 4.392F, -14.972F, 0.0F },
	{ 3.299F, -15.097F, -9.031F, -13.95F, 0.0F },
	{ -9.357F, -13.748F, -14.782F, -12.424F, 0.05F },
	{ 13.778F, -0.175F, 7.9F, 11.785F, 0.0F },
	{ 5.774F, 12.876F, 8.108F, 17.224F, 0.0F },
	{ 8.457F, 17.592F, 11.647F, 22.121F, 0.05F },
	{ 4.068F, 13.902F, -14.351F, 10.149F, 0.0F },
	{ STREAM_END },
};

static STREAM stream_b[] = {
	{ 3.197F, -2.741F, -0.746F, -4.188F, 0.0F },
	{ -0.152F, -7.309F, -5.88F, -3.32F, 0.0F },
	{ 2.965F, 0.465F, -0.831F, 3.1F, 0.0F },
	{ 1.318F, 6.618F, -6.468F, 0.136F, 0.0F },
	{ -8.32F, -1.677F, -13.605F, -1.538F, 0.05F },
	{ -3.984F, 4.317F, -5.873F, 7.525F, 0.0F },
	{ STREAM_END },
};

/* stage 15's cloth: one model, whose copies differ in when the wind reaches them */
static VECTOR flag15_vtx[] = {
	{ 0.1875F, -0.0F, 0.0F }, { -0.1875F, -0.0F, 0.0F }, { VTX_END },
	{ 0.1875F, -0.0F, 0.0F }, { -0.1875F, -0.0F, 0.0F }, { VTX_END },
	{ 0.1875F, -0.0F, 0.0F }, { -0.1875F, -0.0F, 0.0F }, { VTX_END },
	{ 0.1875F, -0.0F, 0.0F }, { -0.1875F, -0.0F, 0.0F }, { VTX_END },
};

static Sint32 flag15_ofs[] = {
	0x130, 0x150, 0xF0, 0x110, 0xB0, 0xD0, 0x70, 0x90,
};

static SWAY_SAME flag15_same[] = {
	{ 0x8, 0xF0, 1.106824F },
	{ 0x28, 0xF0, 1.106824F },
	{ LIST_END },
};

static Uint16 flag15_obj[] = { 0x72 };

static FLAG_DATA flag15_a = {
	4, 0, 0.45F, 0.05F, 2.0F, 0.5F,
	{ 0.0F, 0.0F, 0.0F }, 0.7F, 1.0F,
	{ 0.0F, 0.0F, 0.0F },
	flag15_obj, flag15_vtx, flag15_ofs, flag15_same,
};

static FLAG_DATA flag15_b = {
	4, 10, 0.45F, 0.05F, 2.0F, 0.5F,
	{ 0.0F, 0.0F, 0.0F }, 0.7F, 1.0F,
	{ 0.0F, 0.0F, 0.0F },
	flag15_obj, flag15_vtx, flag15_ofs, flag15_same,
};

static FLAG_DATA flag15_c = {
	4, 20, 0.45F, 0.05F, 2.0F, 0.5F,
	{ 0.0F, 0.0F, 0.0F }, 0.7F, 1.0F,
	{ 0.0F, 0.0F, 0.0F },
	flag15_obj, flag15_vtx, flag15_ofs, flag15_same,
};

static FLAG_DATA *flag15[] = { &flag15_a, &flag15_b, &flag15_c, &flag15_c, &flag15_c, NULL };

/* stage 21's */
static Uint16 flag21_obj[] = { 0x19, 0x1A, 0x1B };

static VECTOR flag21_vtx[] = {
	{ 0.5F, -0.0F, 0.0F }, { -0.5F, -0.0F, 0.0F }, { VTX_END },
	{ 0.5F, -0.0F, 0.0F }, { -0.5F, -0.0F, 0.0F }, { VTX_END },
	{ 0.5F, -0.0F, 0.0F }, { -0.5F, -0.0F, 0.0F }, { VTX_END },
	{ 0.5F, -0.0F, 0.0F }, { -0.5F, -0.0F, 0.0F }, { VTX_END },
	{ 0.5F, -0.0F, 0.0F }, { -0.5F, -0.0F, 0.0F }, { VTX_END },
	{ 0.5F, -0.0F, 0.0F }, { -0.5F, -0.0F, 0.0F }, { VTX_END },
	{ 0.5F, -0.0F, 0.0F }, { -0.5F, -0.0F, 0.0F }, { VTX_END },
	{ 0.5F, -0.0F, 0.0F }, { -0.5F, -0.0F, 0.0F }, { VTX_END },
	{ 0.5F, -0.0F, 0.0F }, { -0.5F, -0.0F, 0.0F }, { VTX_END },
	{ 0.5F, -0.0F, 0.0F }, { -0.5F, -0.0F, 0.0F }, { VTX_END },
	{ 0.5F, -0.0F, 0.0F }, { -0.5F, -0.0F, 0.0F }, { VTX_END },
	{ 0.5F, -0.0F, 0.0F }, { -0.5F, -0.0F, 0.0F }, { VTX_END },
};

static Sint32 flag21_ofs[] = {
	0x778, 0x798, 0x7B8, 0x7D8, 0x7F8, 0x818, 0x838, 0x858,
	0x878, 0x898, 0x8B8, 0x8D8, 0x8F8, 0x918, 0x938, 0x958,
	0x978, 0x998, 0x9B8, 0x9D8, 0x9F8, 0xA18, 0xA38, 0xA58,
};

static SWAY_SAME flag21_same[] = {
	{ 0x8, 0x838, 4.531129F },
	{ 0x6F0, 0x8B8, 3.541381F },
	{ LIST_END },
};

static FLAG_DATA flag21_a = {
	12, 0, 0.5F, 0.03F, 2.4F, 0.3F,
	{ 0.0F, 0.0F, 0.0F }, 0.0F, 3.5F,
	{ 0.0F, 0.0F, 2.0F },
	flag21_obj, flag21_vtx, flag21_ofs, flag21_same,
};

static FLAG_DATA flag21_b = {
	12, 20, 0.5F, 0.03F, 2.4F + 0.1F, 0.3F,
	{ 0.0F, 0.0F, 0.0F }, 0.0F, 3.5F,
	{ 0.0F, 0.0F, 2.0F },
	&flag21_obj[1], flag21_vtx, flag21_ofs, flag21_same,
};

static FLAG_DATA flag21_c = {
	12, 10, 0.5F, 0.03F, 2.4F + 0.2F, 0.3F,
	{ 0.0F, 0.0F, 0.0F }, 0.0F, 3.5F,
	{ 0.0F, 0.0F, 2.0F },
	&flag21_obj[2], flag21_vtx, flag21_ofs, flag21_same,
};

static FLAG_DATA *flag21[] = { &flag21_a, &flag21_b, &flag21_c, &flag21_a, NULL };

/* by stage */
static FLAG_DATA **flag_list[STG_MAX] = {
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL, flag15, NULL, NULL, NULL, NULL,
	NULL, flag21, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	NULL,
};

/* the hat in the hand that puts it on, for each foot in front */
static MATRIX hang_put_on[2] = {
	{
		-0.737768F, -0.612383F, -0.284051F, 0.0F,
		-0.673562F, 0.695752F, 0.249484F, 0.0F,
		0.044849F, 0.375387F, -0.925782F, 0.0F,
		-0.263306F, -0.160114F, -0.008581F, 1.0F,
	},
	{
		-0.737768F, 0.612383F, 0.284051F, 0.0F,
		0.673562F, 0.695752F, 0.249484F, 0.0F,
		-0.044849F, 0.375387F, -0.925782F, 0.0F,
		0.263306F, -0.160114F, -0.008581F, 1.0F,
	},
};

/* not used */
static VECTOR flag_pos_a[] = {
	{ -26.6445F, -21.0926F, 23.7354F },
	{ -5.0596F, -22.8169F, 24.223F },
};

static VECTOR flag_pos_b[] = {
	{ 1.5F, 0.0F, 5.5F },
	{ 4.0F, 0.0F, 3.0F },
	{ -4.0F, 0.0F, 3.0F },
	{ -1.5F, 0.0F, 5.5F },
};

/* where stage 21's hang */
static VECTOR flag_pos[] = {
	{ -32.044F, -20.686F, 23.612F },
	{ -21.252F, -21.531F, 23.856F },
	{ -10.458F, -22.389F, 24.103F },
	{ 0.336F, -23.229F, 24.35F },
};

/* make what is worn of its data */
static void hang_set( SWAY_HANG *h, HANG_DATA *data )
{
	h->bone = data->bone ;
	h->state = HS_WORN ;
	h->kind = data->kind ;
	h->base = data->base ;
	h->obj = data->obj ;
	h->hold = data->hold ;
	h->stg = STG_NOW ;
	h->part = stg_part ;
	h->hit_len = data->hit_len ;
	h->hit_rate = data->hit_rate ;
	h->fall = data->fall ;
	h->bounce = data->bounce ;
	h->r = data->r ;
	h->deep = data->deep ;
	h->pos.x = data->pos.x ;
	h->pos.y = data->pos.y ;
	h->pos.z = data->pos.z ;
	if( h->pos.x == 0.0F && h->pos.y == 0.0F && h->pos.z == 0.0F ) h->pos_on = 0 ;
	else h->pos_on = 1 ;
	h->ang_x = data->ang_x ;
	h->ang_y = data->ang_y ;
	h->ang_z = data->ang_z ;
	if( h->ang_x == 0 && h->ang_y == 0 && h->ang_z == 0 ) h->ang_on = 0 ;
	else h->ang_on = 1 ;
}

/* what is worn put back on its bone, and drawn */
static void hang_reset( SWAY_HANG *h )
{
	VECTOR a, b ;			/* not used */
	Sint32 obj ;

	h->state = HS_WORN ;
	h->unk_12 = 0 ;
	h->unk_14 = 0 ;
	h->unk_16 = 0 ;
	h->turn_x = 0 ;
	h->turn_y = 0 ;
	h->turn_z = 0 ;
	h->v.x = 0.0F ;
	h->v.y = 0.0F ;
	h->v.z = 0.0F ;
	if( h->state != HS_NONE && h->kind != HANG_NONE ) {
		mtx_load_d( part_mtx( h->bone ) ) ;
		nlTranslateV( &h->pos ) ;
		nlGetTranslate( &h->old ) ;
		mtx_rot_z( h->ang_z ) ;
		mtx_rot_y( h->ang_y ) ;
		mtx_rot_x( h->ang_x ) ;
		if( h->base ) {
			mtx_store_d( &hang_mtx ) ;
			hang_on = 1 ;
		}
		nlMultiMatrixRevOrder8( &view_mtx ) ;
		obj = ( Sint32 )sway_obj[h->obj] ;	/* a Sint32 for the match */
		sway_put( ( Sint32 * )obj ) ;
	}
}

/* a speed goes down to 0 */
#pragma inline( slow_down )
static void slow_down( Float *v, Float d )
{
	Float f ;

	f = *v ;
	if( f < 0.0F ) {
		f += d ;
		if( f > 0.0F ) f = 0.0F ;
	}
	else {
		f -= d ;
		if( f < 0.0F ) f = 0.0F ;
	}
	*v = f ;
}

/* it turns to lie flat on w, by a part of the way */
#define HANG_TURN( h, w, s, rate ) { \
	Sint32 a ; \
	a = ( fatan2( w.y, w.x ) + DEG( 90 ) ) & 0xFFFF ; \
	if( a > 0x8000 ) a -= 0x10000 ; \
	h->turn_z = ( h->turn_z + a * s ) * ( rate ) ; \
	a = -fatan2( w.z, sqrt( w.y * w.y + w.x * w.x ) ) & 0xFFFF ; \
	if( a > 0x8000 ) a -= 0x10000 ; \
	h->turn_x = ( h->turn_x + a * s ) * ( rate ) ; \
}

extern Sint32 pose_stand_ck( Sint32 pl ) ;		/* plmove.c, whose own result is a Uint8 */

/* what is worn: on its bone, until a hit knocks it off; then it flies, bounces and swims */
static void hang_main( Uint8 pl, Uint8 slot, SWAY_HANG *h, Sint32 no )
{
	HANG_BONE *tbl ;
	Uint32 i ;
	VECTOR hit, down, w ;
	Sint32 ang, kind ;
	Float x, y, z, floor, r, water, dep, rate, len, s ;
	Float dist, vx, vz ;
	PL_INFO *p ;
	MATRIX *m ;
	VECTOR *pos, *a, *b, *bone, *end, *b0 ;
	Sint32 *obj ;
	HANG_BONE *c ;
	Uint8 stg, op ;
	Sint32 out, turn ;
	Float ox, oy, oz, dx, dy, dz, t, l ;

	if( h->kind == HANG_NONE ) return ;
	p = &pl_info[pl] ;
	m = &hang_work[slot][no] ;
	pos = &m->vec.pos ;
	obj = sway_obj[h->obj] ;
	stg = STG_NOW ;
	out = 0 ;
	switch( h->state ) {
	case HS_WORN : {
		hang_off[slot] = 0 ;
		mtx_load_d( part_mtx( h->bone ) ) ;
		if( h->pos_on ) nlTranslateV( &h->pos ) ;
		if( h->ang_on ) {
			mtx_rot_z( h->ang_z ) ;
			mtx_rot_y( h->ang_y ) ;
			mtx_rot_x( h->ang_x ) ;
		}
		if( !game_hold ) {
			switch( h->kind ) {
			case HANG_OWN :
				if( p->chr == GENFU && p->costume == 1 && p->move == GENFU_TAKE_OFF && p->act == ACT_OTHER && move_time[pl] == 15 ) {
					nlPushMatrix( NULL ) ;
					if( p->foot ) nlMultiMatrixRevOrder8( part_inv( BONE_HAND ) ) ;
					else nlMultiMatrixRevOrder8( part_inv( BONE_HAND2 ) ) ;
					mtx_store_d( &hang_hand[slot] ) ;
					nlPopMatrix( 1 ) ;
					h->state = HS_HAND ;
					break ;
				}
				if( p->act == ACT_HIT && ( p->fall == FALL_FLY || !pose_stand_ck( pl ) ) ) {
					if( p->hit == 1 ) {
						op = pl ^ 1 ;
						bone = bone_move[op][hit_att_part[op]] ;
						hit.x = bone[0].x - bone[1].x ;
						hit.y = bone[0].y - bone[1].y ;
						hit.z = bone[0].z - bone[1].z ;
						hit.x += pos->x - h->old.x ;
						hit.y += pos->y - h->old.y ;
						hit.z += pos->z - h->old.z ;
						len = ( nlScalor( &hit ) - h->hit_len ) * h->hit_rate ;
						len = LIMIT( len, 0.0001F, 0.075F ) ;
						h->old.x = pos->x ;
						h->old.y = pos->y ;
						h->old.z = pos->z ;
						vec_set_length_to( &h->v, &hit, len ) ;
						h->turn_x = DEG( 10 ) ;
						h->turn_y = DEG( 3 ) ;
						h->turn_z = DEG( 3 ) ;
					}
					else if( p->damage > 0 && p->damage + p->loss >= h->hold ) {
						h->stg = stg ;
						h->part = stg_part ;
						h->state = HS_OFF ;
					}
				}
				else nlGetTranslate( &h->old ) ;
				break ;
			case HANG_NEXT :
				if( ( h - 1 )->state != HS_WORN ) h->state = HS_NONE ;
				break ;
			}
		}
		break ;
	}
	case HS_THROWN :
	case HS_OFF : {
		hang_off[slot] = 1 ;
		if( game_hold == 0 ) {
			if( edge_drop_on || h->stg != stg || h->part != stg_part ) {
				h->state = HS_NONE ;
				break ;
			}
			x = pos->x + h->v.x ;
			y = pos->y + h->v.y ;
			z = pos->z + h->v.z ;
			bone = BONE_POS_VEC[0] ;
			if( 0 ) bone ++ ;	/* forced */
			end = BONE_POS_VEC[PL_MAX] ;
			tbl = hang_bone ;
			for( ; bone < end ; bone += BONE_POS_MAX ) {
				c = tbl ;
				b0 = bone ;
				for( i = HANG_BONE_MAX ; i ; c = c + 1, i -- ) {
					a = &b0[c->from] ;
					b = &b0[c->to] ;
					ox = a->x - x ;
					dx = b->x - a->x ;
					oy = a->y - y ;
					dy = b->y - a->y ;
					oz = a->z - z ;
					dz = b->z - a->z ;
					if( dx == 0.0F && dy == 0.0F && dz == 0.0F ) continue ;
					t = ( -( dx * ox ) - dy * oy - dz * oz ) / ( dx * dx + dy * dy + dz * dz ) ;
					t = LIMIT( t, 0.0F, 1.0F ) ;
					dx = ox + dx * t ;
					dy = oy + dy * t ;
					dz = oz + dz * t ;
					l = sqrt( dx * dx + dy * dy + dz * dz ) ;
					if( l < 0.00001F ) l = 0.00001F ;
					r = h->r + c->r ;
					if( l < r ) {
						t = ( r - l ) / l ;
						x = x - dx * t ;
						y = y - dy * t ;
						z = z - dz * t ;
					}
				}
			}
			mtx_load_d( m ) ;
			mtx_rot_z( h->turn_z ) ;
			mtx_rot_y( h->turn_y ) ;
			mtx_rot_x( h->turn_x ) ;
			mtx_store_d( m ) ;
			down.x = 0.0F ;
			down.y = -1.0F ;
			down.z = 0.0F ;
			nlCalcVector( &down, &down ) ;
			r = h->r * sqrt( down.x * down.x + down.z * down.z ) ;
			if( down.y >= 0.0F && r < h->deep ) r = h->deep ;
			kind = wall_near_get( &ang, &dist, x, z ) ;
			if( kind == STG_EDGE ) {
				if( dist < 0.0F ) out = 1 ;
			}
			else if( kind >= HIT_WALL && dist < h->r ) {
				vx = -h->v.x ;
				vz = -h->v.z ;
				if( vx != 0.0F || vz != 0.0F ) {
					turn = ( ang - fatan2( vx, vz ) ) * 2 ;
					h->v.z = vz * fsca_cos( turn ) - vx * fsca_sin( turn ) ;
					h->v.x = vz * fsca_sin( turn ) + vx * fsca_cos( turn ) ;
					slow_down( &h->v.x, 0.03F ) ;
					slow_down( &h->v.y, 0.03F ) ;
					slow_down( &h->v.z, 0.03F ) ;
				}
				x += ( -dist + h->r ) * fsca_sin( ang ) ;
				z += ( -dist + h->r ) * fsca_cos( ang ) ;
			}
			floor = floor_y_near( x - down.x * h->r, z - down.z * h->r ) ;
			water = stg_water_y( stg ) ;
			if( out ) {
				floor = floor - 3.0F ;
				if( floor > y ) h->state = HS_NONE ;
				h->v.y -= h->fall ;
			}
			else if( y - r <= floor ) {
				slow_down( &h->v.x, 0.01F ) ;
				slow_down( &h->v.z, 0.01F ) ;
				h->v.y = -( h->v.y * h->bounce ) ;
				y = floor + r + ( floor - y + r ) * h->bounce ;
				h->turn_y *= 0.01F ;
				len = h->r ;
				s = len * 0.5F ;
				if( down.y < 0.0F ) {
					w.x = floor_y_near( x + s, z ) - floor_y_near( x - s, z ) ;
					w.y = -len ;
					w.z = floor_y_near( x, z + s ) - floor_y_near( x, z - s ) ;
				}
				else {
					w.x = floor_y_near( x - s, z ) - floor_y_near( x + s, z ) ;
					w.y = len ;
					w.z = floor_y_near( x, z - s ) - floor_y_near( x, z + s ) ;
				}
				mtx_load_d( m ) ;
				nlFastInvertMatrix() ;
				nlCalcVector( &w, &w ) ;
				s = fabs( down.y ) * 0.5F ;
				if( s < 0.0001F ) s = 0.0001F ;
				HANG_TURN( h, w, s, 0.5F ) ;
				h->v.y -= h->fall ;
				if( y - r <= water ) {
					slow_down( &h->v.x, 0.01F ) ;
					slow_down( &h->v.z, 0.01F ) ;
					dep = r - y + water ;
					rate = dep / h->deep ;
					h->v.y += h->fall * rate * 2.0F ;
					slow_down( &h->v.y, dep * 0.05F ) ;
					stream_get( x, z, &vx, &vz ) ;
					h->v.x += rate * vx ;
					h->v.z += rate * vz ;
				}
			}
			else if( y - r <= water ) {
				slow_down( &h->v.x, 0.02F ) ;
				slow_down( &h->v.z, 0.02F ) ;
				dep = r - y + water ;
				s = -h->fall + h->fall * dep * 2.0F / h->deep ;
				s = LIMIT( s, -0.0001F, 0.0001F ) ;
				h->v.y += s ;
				h->v.y = LIMIT( h->v.y, -0.001F, 0.001F ) ;
				stream_get( x, z, &h->v.x, &h->v.z ) ;
				h->turn_y *= 0.2F ;
				w.x = w.z = 0.0F ;
				if( down.y < 0.0F ) w.y = -h->r ;
				else w.y = h->r ;
				mtx_load_d( m ) ;
				nlFastInvertMatrix() ;
				nlCalcVector( &w, &w ) ;
				s = fabs( down.y ) * 0.05F ;
				if( s < 0.0001F ) s = 0.0001F ;
				HANG_TURN( h, w, s, 0.85F ) ;
			}
			else h->v.y -= h->fall ;
			pos->x = x ;
			pos->y = y ;
			pos->z = z ;
		}
		mtx_load_d( m ) ;
		if( h->state == HS_THROWN ) {
			nlPushMatrix( NULL ) ;
			nlMultiMatrixRevOrder8( &view_mtx ) ;
			if( !nlObjPutCheckSideCulling( obj ) ) h->state = HS_NONE ;
			nlPopMatrix( 1 ) ;
		}
		break ;
	}
	case HS_HAND : {
		hang_off[slot] = 0 ;
		if( !game_hold ) {
			if( p->act != ACT_OTHER ) {
				mtx_load_d( m ) ;
				h->stg = stg ;
				h->part = stg_part ;
				h->state = HS_OFF ;
			}
			else {
				if( p->foot ) mtx_load_d( part_mtx( BONE_HAND ) ) ;
				else mtx_load_d( part_mtx( BONE_HAND2 ) ) ;
				mtx_mul_d( &hang_hand[slot] ) ;
				if( move_time[pl] >= 40 ) {
					h->stg = stg ;
					h->part = stg_part ;
					h->state = HS_THROWN ;
					h->v.x = ( pos->x - h->old.x ) * 0.5F ;
					h->v.y = ( pos->y - h->old.y ) * 0.5F ;
					h->v.z = ( pos->z - h->old.z ) * 0.5F ;
					h->turn_x = DEG( 5 ) ;
					h->turn_y = DEG( 10 ) ;
					h->turn_z = DEG( 2 ) ;
				}
			}
			h->old.x = pos->x ;
			h->old.y = pos->y ;
			h->old.z = pos->z ;
		}
		else mtx_load_d( m ) ;
		break ;
	}
	case HS_PUT_ON : {
		if( p->foot ) {
			mtx_load_d( part_mtx( BONE_HAND2 ) ) ;
			mtx_mul( &hang_put_on[0] ) ;
		}
		else {
			mtx_load_d( part_mtx( BONE_HAND ) ) ;
			mtx_mul( &hang_put_on[1] ) ;
		}
		if( move_time[pl] >= 93 ) h->state = HS_WORN ;
		break ;
	}
	case HS_NONE : {
		if( p->chr == GENFU && p->costume == 1 && h->kind == HANG_OWN && p->move == GENFU_PUT_ON && p->act == ACT_OTHER && move_time[pl] >= 15 ) h->state = HS_PUT_ON ;
		break ;
	}
	}
	if( h->state != HS_NONE ) {
		if( h->base ) {
			mtx_store_d( &hang_mtx ) ;
			hang_on = 1 ;
		}
		mtx_store_d( m ) ;
		nlMultiMatrixRevOrder8( &view_mtx ) ;
		sway_put( obj ) ;
	}
}

/* how high a stage's water is */
#pragma inline( stg_water_y )
Float stg_water_y( Uint8 stg )
{
	Float y ;

	if( stg == STG_AERIAL_GARDEN ) y = 1.0F ;
	else if( stg == STG_WATER_FALL ) y = 1.3F ;
	else if( stg == STG_FIREFLY ) y = 1.0F ;
	else if( stg == STG_WATER_FALL_NIGHT ) y = 1.3F ;
	else if( stg == STG_DEATH_VALLEY ) y = -2.1F ;
	else y = -9999.0F ;
	return y ;
}

/* what the water of a stage takes along: the way of the nearest line of it */
static void stream_get( Float x, Float z, Float *vx, Float *vz )
{
	STREAM *tbl, *p ;
	Sint32 i, no ;
	Float t, l, s, dx, dz, ox, oz, near, at ;
	Uint8 stg ;

	stg = STG_NOW ;
	if( stg == STG_AERIAL_GARDEN || stg == STG_FIREFLY ) tbl = stream_a ;
	else if( stg == STG_WATER_FALL || stg == STG_WATER_FALL_NIGHT ) tbl = stream_b ;
	else {
		*vx = 0.0F ;
		*vz = 0.0F ;
		return ;
	}
	near = STREAM_END ;
	no = -1 ;
	p = tbl ;
	for( i = 0 ; p->x0 != STREAM_END ; i ++, p ++ ) {
		ox = p->x0 - x ;
		dx = p->x1 - p->x0 ;
		oz = p->z0 - z ;
		dz = p->z1 - p->z0 ;
		if( dx != 0.0F || dz != 0.0F ) {
			t = ( -( dx * ox ) - dz * oz ) / ( dx * dx + dz * dz ) ;
			t = LIMIT( t, 0.0F, 1.0F ) ;
			dx = ox + dx * t ;
			dz = oz + dz * t ;
			l = sqrt( dx * dx + dz * dz ) ;
			if( l < near ) {
				near = l ;
				no = i ;
				at = t ;
			}
		}
	}
	if( no != -1 ) {
		p = &tbl[no] ;
		dx = p->x1 - p->x0 ;
		dz = p->z1 - p->z0 ;
		/* dz isn't squared: a slip */
		s = ( p->more * at + 0.005F ) / sqrt( dx * dx + dz + dz ) ;
		*vx = s * dx ;
		*vz = s * dz ;
	}
	else {
		*vx = 0.0F ;
		*vz = 0.0F ;
	}
}

/* make a part that one character alone has */
static void sp_set( Uint8 slot, SWAY_SP *p, Uint8 kind, void *data )
{
	p->kind = kind ;
	switch( kind ) {
	case PART_FIT :
		fit_set( slot, &p->u.fit, data ) ;
		break ;
	case PART_WING :
		wing_set( slot, &p->u.wing, data ) ;
		break ;
	case PART_LID :
		lid_set( slot, &p->u.lid, data ) ;
		break ;
	case PART_TRAIL :
		trail_set( slot, &p->u.trail, data ) ;
		break ;
	case PART_HOLD :
		hold_set( slot, &p->u.hold, data ) ;
		break ;
	case PART_DEMO :
		demo_set( slot, &p->u.demo, data ) ;
		break ;
	}
}

/* move and draw such a part */
static void sp_main( Uint8 slot, SWAY_SP *p, Sint32 reset )
{
	switch( p->kind ) {
	case PART_FIT :
		fit_main( slot, &p->u.fit ) ;
		break ;
	case PART_WING :
		wing_main( slot, &p->u.wing ) ;
		break ;
	case PART_LID :
		lid_main( slot, &p->u.lid ) ;
		break ;
	case PART_TRAIL :
		if( reset & RESET_SP ) trail_reset( slot, &p->u.trail ) ;
		trail_main( slot, &p->u.trail ) ;
		break ;
	case PART_HOLD :
		hold_main( slot, &p->u.hold ) ;
		break ;
	case PART_DEMO :
		demo_main( slot, &p->u.demo ) ;
		break ;
	}
}

/* make a part that eases to its place, at rest */
static void fit_set( Uint8 slot, SWAY_FIT *p, FIT_DATA *data )
{
	p->pos.x = p->rest_pos.x = data->pos.x ;
	p->pos.y = p->rest_pos.y = data->pos.y ;
	p->pos.z = p->rest_pos.z = data->pos.z ;
	p->ang.x = p->rest_ang.x = data->ang.x ;
	p->ang.y = p->rest_ang.y = data->ang.y ;
	p->ang.z = p->rest_ang.z = data->ang.z ;
	p->bone = data->bone ;
	p->obj = data->obj ;
	p->scale = 1.0F ;
}

/* a value goes a part of the way to another */
#pragma inline( ease )
static void ease( Float *p, Float to, Float rate )
{
	Float d ;

	if( *p != to ) {
		d = ( to - *p ) * rate ;
		if( fabs( d ) > 0.0001F ) *p += d ;
		else *p = to ;
	}
}

/* from one angle to another, the short way */
#pragma inline( ang_sub )
static Sint32 ang_sub( Sint32 from, Sint32 to )
{
	Sint32 d ;

	d = ( to - from ) & 0xFFFF ;
	if( d > 0x8000 ) d -= 0x10000 ;
	return d ;
}

/* the same for an angle, the short way round, */
#pragma inline( ease_ang )
static void ease_ang( Uint16 *p, Uint16 to, Float rate )
{
	Sint32 d ;

	if( *p != to ) {
		d = ang_sub( *p, to ) * rate ;
		if( d ) *p += d ;
		else *p = to ;
	}
}

/* and always up, or always down */
#pragma inline( ease_ang_up )
static void ease_ang_up( Uint16 *p, Uint16 to, Float rate )
{
	Sint32 d ;

	if( *p != to ) {
		d = ( ( to - *p ) & 0xFFFF ) * rate ;
		if( d ) *p += d ;
		else *p = to ;
	}
}

#pragma inline( ease_ang_down )
static void ease_ang_down( Uint16 *p, Uint16 to, Float rate )
{
	Sint32 d ;

	if( *p != to ) {
		d = ( ( ( to - *p ) & 0xFFFF ) - 0x10000 ) * rate ;
		if( d ) *p += d ;
		else *p = to ;
	}
}

/* the first cloth's links are made as long as len */
#define CLOTH_EASE( len2 ) { \
	ease( &c->len, len2, rate ) ; \
	col = c->col ; \
	for( i = c->col_num ; i > 0 ; i --, col ++ ) col->len = c->len ; \
}

/* ease a part to its place, size and cloth length for pl_shine, and draw it */
static void fit_main( Uint8 slot, SWAY_FIT *p )
{
	SWAY_WORK *w ;
	SWAY_CLOTH *c ;
	CLOTH_COL *col ;
	Sint32 i ;
	Uint8 shine ;
	Float rate ;

	w = &sway_work[slot] ;
	if( !game_hold ) {
		shine = pl_shine[slot] ;
		rate = 0.1F ;
		c = w->cloth ;
		switch( shine ) {
		case SHINE_NONE :
			ease( &p->scale, 1.0F, rate ) ;
			ease( &p->pos.x, p->rest_pos.x, rate ) ;
			ease( &p->pos.y, p->rest_pos.y, rate ) ;
			ease( &p->pos.z, p->rest_pos.z, rate ) ;
			ease_ang( &p->ang.x, p->rest_ang.x, rate ) ;
			ease_ang_up( &p->ang.y, p->rest_ang.y, rate ) ;
			ease_ang( &p->ang.z, p->rest_ang.z, rate ) ;
			CLOTH_EASE( 0.12F ) ;
			break ;
		case SHINE_SCENE :
			ease( &p->scale, 1.0F, rate ) ;
			ease( &p->pos.x, p->rest_pos.x, rate ) ;
			ease( &p->pos.y, p->rest_pos.y, rate ) ;
			ease( &p->pos.z, p->rest_pos.z, rate ) ;
			ease_ang( &p->ang.x, p->rest_ang.x - DEG( 20 ), rate ) ;
			ease_ang_up( &p->ang.y, p->rest_ang.y, rate ) ;
			ease_ang( &p->ang.z, p->rest_ang.z, rate ) ;
			CLOTH_EASE( 0.12F ) ;
			break ;
		case 3 :		/* no one with this part gets 3 or 4 */
			ease( &p->scale, 0.0F, rate ) ;
			ease( &p->pos.x, 0.038F, rate ) ;
			ease( &p->pos.y, -0.032F, rate ) ;
			ease( &p->pos.z, 0.002F, rate ) ;
			ease_ang( &p->ang.x, DEG( 92 ), rate ) ;
			ease_ang_down( &p->ang.y, DEG( 92 ), rate ) ;
			ease_ang( &p->ang.z, 0, rate ) ;
			CLOTH_EASE( 0.02F ) ;
			break ;
		case 4 :
			ease( &p->scale, 1.0F, rate ) ;
			CLOTH_EASE( 0.22F ) ;
			break ;
		}
	}
	if( p->scale != 0.0F ) {
		mtx_load_d( part_mtx( p->bone ) ) ;
		nlTranslateV( &p->pos ) ;
		mtx_rot_z( p->ang.z ) ;
		mtx_rot_y( p->ang.y ) ;
		mtx_rot_x( p->ang.x ) ;
		nlScale( p->scale, p->scale, p->scale ) ;
		mtx_store_d( &hang_mtx ) ;
		hang_on = 1 ;
		nlMultiMatrixRevOrder8( &view_mtx ) ;
		sway_put( sway_obj[p->obj] ) ;
	}
}

/* the same turn may be given by two sets of angles: take the one nearer to b. Not used. */
void ang_near( ANG3S *a, ANG3S *b )
{
	Sint32 d, d2, n ;

	n = ( b->x - a->x ) & 0xFFFF ;
	if( n > 0x8000 ) n = 0x10000 - n ;
	d = n ;
	n = ( b->y - a->y ) & 0xFFFF ;
	if( n > 0x8000 ) n = 0x10000 - n ;
	d += n ;
	n = ( b->z - a->z ) & 0xFFFF ;
	if( n > 0x8000 ) n = 0x10000 - n ;
	d += n ;
	n = ( b->x - a->x + 0x8000 ) & 0xFFFF ;
	if( n > 0x8000 ) n = 0x10000 - n ;
	d2 = n ;
	n = ( b->y - a->y + 0x8000 ) & 0xFFFF ;
	if( n > 0x8000 ) n = 0x10000 - n ;
	d2 += n ;
	n = ( b->z - a->z + 0x8000 ) & 0xFFFF ;
	if( n > 0x8000 ) n = 0x10000 - n ;
	d2 += n ;
	if( d2 < d ) {
		a->x += 0x8000 ;
		a->y += 0x8000 ;
		a->z += 0x8000 ;
	}
}

/* what a slot's wings are to do, and how fast */
void wing_mode_set( Sint32 slot, Sint32 mode, Sint32 time )
{
	wing_mode[slot] = mode ;
	wing_time[slot] = time ;
}

/* make a pair of wings, folded */
static void wing_set( Uint8 slot, SWAY_WING *w, WING_DATA *data )
{
	Uint32 i ;
	ANG3 *k ;

	w->mode = WING_FOLD ;
	w->speed = 0 ;
	w->step = WS_STAY ;
	w->beat = 0 ;
	w->time = 0 ;
	w->frame = 0 ;
	w->num = data->num ;
	w->obj = data->obj ;
	w->pos = data->pos ;
	w->rest = data->rest ;
	for( i = 0 ; i < WING_MAX ; i ++ ) {
		k = data->key[i] ;
		w->key[i] = k ;
		w->ang[i].x = k->x ;
		w->ang[i].y = k->y ;
		w->ang[i].z = k->z ;
		w->to[i] = &data->rest[i] ;
	}
	wing_mode[slot] = WING_FOLD ;
	wing_time[slot] = 0 ;
}

/* each joint is to go to its angles in the beat's frame, */
#define WING_TO_KEY( w ) { \
	Uint32 n ; \
	for( n = 0 ; n < WING_MAX ; n ++ ) w->to[n] = &w->key[n][w->frame] ; \
}

/* or to those it has folded */
#define WING_TO_REST( w ) { \
	Sint32 n ; \
	for( n = 0 ; n < WING_MAX ; n ++ ) w->to[n] = &w->rest[n] ; \
}

#define WING_TURN	DEG( 5 )

/* an angle's ease, by so much at the most */
#pragma inline( ease_ang_max )
static void ease_ang_max( Uint16 *p, Uint16 to, Float rate )
{
	Sint32 d ;

	if( *p != to ) {
		d = ang_sub( *p, to ) * rate ;
		if( d > WING_TURN ) d = WING_TURN ;
		else if( d < -WING_TURN ) d = -WING_TURN ;
		if( d ) *p += d ;
		else *p = to ;
	}
}

/* every joint goes a part of the way */
#define WING_EASE( rate ) \
	for( i = 0 ; i < WING_MAX ; i ++ ) { \
		a = &w->ang[i] ; \
		to = w->to[i] ; \
		ease_ang( &a->x, to->x, rate ) ; \
		ease_ang( &a->y, to->y, rate ) ; \
		ease_ang( &a->z, to->z, rate ) ; \
	}

#define WING_EASE_MAX( rate ) \
	for( i = 0 ; i < WING_MAX ; i ++ ) { \
		a = &w->ang[i] ; \
		to = w->to[i] ; \
		ease_ang_max( &a->x, to->x, rate ) ; \
		ease_ang_max( &a->y, to->y, rate ) ; \
		ease_ang_max( &a->z, to->z, rate ) ; \
	}

/* move the wings as wing_mode says, and draw both sides */
static void wing_main( Uint8 slot, SWAY_WING *w )
{
	MATRIX mtx[WING_MAX] ;		/* not used */
	VECTOR v ;
	MATRIX *m ;
	ANG3 *a, *to ;
	VECTOR *pos ;
	Uint16 *obj ;
	Float rate ;
	Sint32 n, i ;
	Uint32 k ;
	Uint8 mode ;

	if( !game_hold ) {
		mode = wing_mode[slot] ;
		if( mode != w->mode ) {
			w->mode = mode ;
			switch( mode ) {
			case WING_FOLD : {
				w->beat = 0 ;
				w->frame = 60 ;
				WING_TO_REST( w ) ;
				w->step = WS_EASE ;
				break ;
			}
			case WING_UP : {
				w->beat = 0 ;
				w->frame = 0 ;
				WING_TO_KEY( w ) ;
				w->step = WS_TIME ;
				w->time = wing_time[slot] ;
				break ;
			}
			case WING_HALF : {
				w->beat = 0 ;
				w->frame = 35 ;
				WING_TO_KEY( w ) ;
				w->step = WS_TIME ;
				w->time = wing_time[slot] ;
				break ;
			}
			case WING_DOWN : {
				w->beat = 0 ;
				w->frame = 60 ;
				WING_TO_KEY( w ) ;
				w->step = WS_TIME ;
				w->time = wing_time[slot] ;
				break ;
			}
			case WING_BEAT :
				w->beat = 1 ;
				w->speed = wing_time[slot] ;
				w->step = WS_TIME ;
				w->time = 15 ;
				break ;
			}
		}
		if( w->beat == 1 ) {
			if( w->speed != wing_time[slot] ) w->speed = wing_time[slot] ;
			n = 10 - w->speed ;
			if( n <= 0 ) n = 1 ;
			i = w->frame ;
			w->frame += n ;
			if( n && i < 15 && w->frame >= 15 ) snd_se( SE_WING ) ;
			if( w->frame >= w->num ) w->frame -= w->num ;
			WING_TO_KEY( w ) ;
		}
		switch( w->step ) {
		case WS_STAY :
			for( i = 0 ; i < WING_MAX ; i ++ ) {
				a = &w->ang[i] ;
				to = w->to[i] ;
				a->x = to->x ;
				a->y = to->y ;
				a->z = to->z ;
			}
			break ;
		case WS_TIME :
			rate = 1.0F / w->time ;
			WING_EASE( rate ) ;
			w->time -- ;
			if( w->time <= 0 ) w->step = WS_STAY ;
			break ;
		case WS_EASE :
			rate = 0.15F ;
			WING_EASE_MAX( rate ) ;
			break ;
		case WS_FOLD :
			for( k = 0 ; k < WING_MAX ; k ++ ) {
				w->ang[k].x = w->rest[k].x ;
				w->ang[k].y = w->rest[k].y ;
				w->ang[k].z = w->rest[k].z ;
			}
			rate = 1.0F / w->time ;
			WING_EASE( rate ) ;
			w->time -- ;
			if( w->time <= 0 ) {
				w->step = WS_STAY ;
				w->beat = 0 ;
				WING_TO_REST( w ) ;
			}
			break ;
		}
	}
	m = &sway_mtx[WING_BONE] ;
	a = w->ang ;
	pos = w->pos ;
	mtx_load_d( part_mtx( BONE_CHEST ) ) ;
	for( i = 0 ; i < WING_MAX ; i ++ ) {
		nlTranslateV( pos ) ;
		mtx_rot_z( a->z ) ;
		mtx_rot_y( a->y ) ;
		mtx_rot_x( a->x ) ;
		mtx_store_d( m ) ;
		a ++ ;
		m ++ ;
		pos ++ ;
	}
	a = w->ang ;
	pos = w->pos ;
	mtx_load_d( part_mtx( BONE_CHEST ) ) ;
	for( i = 0 ; i < WING_MAX ; i ++ ) {
		nlTranslate( -pos->x, pos->y, pos->z ) ;
		mtx_rot_z( -a->z ) ;
		mtx_rot_y( -a->y ) ;
		mtx_rot_x( a->x ) ;
		mtx_store_d( m ) ;
		a ++ ;
		m ++ ;
		pos ++ ;
	}
	m = &sway_mtx[WING_BONE] ;
	obj = w->obj ;
	for( i = 0 ; i < WING_MAX ; i ++ ) {
		mtx_load_d( &view_mtx ) ;
		mtx_mul_d( m ) ;
		sway_put( sway_obj[*obj] ) ;
		m ++ ;
		obj ++ ;
	}
	obj = w->obj ;
	for( i = 0 ; i < WING_MAX ; i ++ ) {
		mtx_load_d( &view_mtx ) ;
		mtx_mul_d( m ) ;
		sway_put( sway_obj[*obj] ) ;
		m ++ ;
		obj ++ ;
	}
}

#pragma inline( lid_set )
void lid_set( Uint8 slot, SWAY_LID *p, LID_DATA *data )
{
	p->data = data ;
	p->ang.x = data->lid_ang.x ;
	p->ang.y = data->lid_ang.y ;
	p->ang.z = data->lid_ang.z ;
}

/* an angle turns towards another, the short way */
#pragma inline( ang_turn )
static void ang_turn( Uint16 *p, Uint16 to, Uint16 max )
{
	Sint32 d ;

	if( *p != to ) {
		d = ang_sub( *p, to ) ;
		if( d > 0 && d > max ) *p += max ;
		else if( d < 0 && d < -max ) *p -= max ;
		else *p = to ;
	}
}

/* drawn while pl_shine is SHINE_OPEN or SHINE_SHUT: the lid eases to its first angle, or falls to 0 */
static void lid_main( Uint8 slot, SWAY_LID *p )
{
	LID_DATA *data ;
	Sint32 *obj ;
	Uint8 shine, old ;

	shine = pl_shine[slot] ;
	old = sway_work[slot].shine ;
	if( shine != SHINE_OPEN && shine != SHINE_SHUT ) return ;
	if( !game_hold ) {
		switch( shine ) {
		case SHINE_OPEN :
			ease_ang( &p->ang.x, DEG( -125 ), 0.5F ) ;
			break ;
		case SHINE_SHUT :
			if( shine != old ) {
				p->time = 0 ;
				p->turn = DEG( 5 ) ;
			}
			if( p->ang.x != 0 ) {
				ang_turn( &p->ang.x, 0, p->turn ) ;
				if( p->time > 15 ) p->turn += DEG( 3 ) ;
				p->time ++ ;
			}
			break ;
		}
	}
	data = p->data ;
	mtx_load_d( &view_mtx ) ;
	mtx_mul_d( part_mtx( data->bone ) ) ;
	nlTranslateV( &data->pos ) ;
	mtx_rot_z( data->ang.z ) ;
	mtx_rot_y( data->ang.y ) ;
	mtx_rot_x( data->ang.x ) ;
	obj = sway_obj[data->obj] ;
	nlObjPutCheapEnvMap( obj ) ;
	sway_put( obj ) ;
	nlTranslateV( &data->lid_pos ) ;
	mtx_rot_z( p->ang.z ) ;
	mtx_rot_y( p->ang.y ) ;
	mtx_rot_x( p->ang.x ) ;
	obj = sway_obj[data->lid_obj] ;
	nlObjPutCheapEnvMap( obj ) ;
	sway_put( obj ) ;
	mtx_load_d( part_mtx( data->bone ) ) ;
	nlTranslateV( &data->pos2 ) ;
	mtx_store_d( &hang_mtx ) ;
	hang_on = 1 ;
	nlMultiMatrixRevOrder8( &view_mtx ) ;
	obj = sway_obj[data->obj2] ;
	nlObjPutCheapEnvMap( obj ) ;
	sway_put( obj ) ;
}

#pragma inline( trail_set )
void trail_set( Uint8 slot, SWAY_TRAIL *t, Uint16 *data )
{
	TRAIL_NODE *n ;
	Sint32 i ;

	t->obj = *data ;
	t->on = 0 ;
	t->no = 0 ;
	t->unk_08 = 0.0F ;
	t->unk_0C = 0.0F ;
	n = t->node ;
	for( i = 0 ; i < TRAIL_MAX ; i ++ ) {
		n->a = 0.0F ;
		n->size = 0.0F ;
		n ++ ;
	}
}

/* the trail's lights out */
static void trail_reset( Uint8 slot, SWAY_TRAIL *t )
{
	TRAIL_NODE *n ;
	Sint32 i ;

	t->on = 0 ;
	t->no = 0 ;
	t->unk_08 = 0.0F ;
	t->unk_0C = 0.0F ;
	n = t->node ;
	for( i = 0 ; i < TRAIL_MAX ; i ++ ) {
		n->a = 0.0F ;
		n->size = 0.0F ;
		n ++ ;
	}
	obj_fog_set( sway_obj[t->obj], 0 ) ;
}

/* while pl_shine is SHINE_EFF the end of the first rope leaves a light each frame. They shrink and fade, the slower
   the more life the fighter has over the other, and are drawn with one more halfway between each two */
static void trail_main( Uint8 slot, SWAY_TRAIL *t )
{
	Float size[TRAIL_START] = { 1.0F, 2.0F, 3.0F, 2.3F, 2.0F, 1.8F, 1.7F, 1.65F, 1.61F, 1.58F, 1.55F } ;
	VECTOR pos ;
	TRAIL_NODE *n, *next, *tbl ;
	SWAY_NODE *node ;
	Sint32 *obj ;
	Sint32 i ;
	Float a, s, d ;
	Uint8 no ;

	if( pl_shine[slot] == SHINE_EFF ) {
		t->on = 1 ;
		if( pl_shine[slot] != sway_work[slot].shine ) t->time = 0 ;
	}
	else t->on = 0 ;
	tbl = t->node ;
	if( !game_hold ) {
		no = t->no ;
		n = &tbl[no] ;
		node = &sway_work[slot].rope[0].node[4] ;
		n->pos.x = node->pos.x + node->dir.x ;
		n->pos.y = node->pos.y + node->dir.y ;
		n->pos.z = node->pos.z + node->dir.z ;
		switch( t->on ) {
		case 0 : {
			next = &tbl[( no - 1 ) & ( TRAIL_MAX - 1 )] ;
			s = next->size ;
			if( s > 0.0F ) {
				s *= 0.8F ;
				if( s < 0.001F ) s = 0.0F ;
			}
			n->size = s ;
			s = next->a ;
			if( s > 0.0F ) {
				s *= 0.8F ;
				if( s < 0.001F ) s = 0.0F ;
			}
			n->a = s ;
			break ;
		}
		case 1 :
			if( t->time < sizeof( size ) / sizeof( size[0] ) ) {
				n->size = size[t->time] ;
				t->time ++ ;
			}
			else n->size = nlRandom() * 0.5F + 1.0F ;
			n->a = 0.999F ;
			break ;
		}
		t->no = ( no + 1 ) & ( TRAIL_MAX - 1 ) ;
		d = ( pl_info[sway_pl].life - pl_info[sway_pl ^ 1].life ) * 32 / 120 ;
		d = LIMIT( d, 1.0F, 32.0F ) ;
		d = 0.5F / d ;
		DPRINT( "redu : %f\n", d ) ;
		no = ( no - 1 ) & ( TRAIL_MAX - 1 ) ;
		n = &tbl[no] ;
		n->a *= 0.5F ;
		n->size *= 0.5F ;
		for( i = TRAIL_MAX - 1 ; i ; i -- ) {
			n->a -= d ;
			if( n->a < 0.0F ) n->a = 0.0F ;
			n->size -= d ;
			if( n->size < 0.0F ) n->size = 0.0F ;
			no = ( no - 1 ) & ( TRAIL_MAX - 1 ) ;
			n = &tbl[no] ;
		}
	}
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_ONE ) ;
	no = ( t->no - 1 ) & ( TRAIL_MAX - 1 ) ;
	obj = sway_obj[t->obj] ;
	for( i = TRAIL_MAX ; i > 0 ; i -- ) {
		n = &tbl[no] ;
		no = ( no - 1 ) & ( TRAIL_MAX - 1 ) ;
		next = &tbl[no] ;
		if( n->a > 0.0F && n->size > 0.0F ) {
			mtx_load_d( &view_mtx ) ;
			nlTranslateV( &n->pos ) ;
			nlUnitRotation() ;
			nlScale( n->size, n->size, n->size ) ;
			obj_put_lit_a( obj, n->a ) ;
			if( i != 1 ) {
				pos.x = ( n->pos.x + next->pos.x ) * 0.5F ;
				pos.y = ( n->pos.y + next->pos.y ) * 0.5F ;
				pos.z = ( n->pos.z + next->pos.z ) * 0.5F ;
				s = ( n->size + next->size ) * 0.5F ;
				a = ( n->a + next->a ) * 0.5F ;
				DPRINT( "rest : %f\n", a ) ;
				DPRINT( "eff  : %f\n", s ) ;
				mtx_load_d( &view_mtx ) ;
				nlTranslateV( &pos ) ;
				nlUnitRotation() ;
				nlScale( s, s, s ) ;
				obj_put_lit_a( obj, a ) ;
			}
		}
	}
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
}

#pragma inline( hold_set )
void hold_set( Uint8 slot, SWAY_HOLD *p, HOLD_DATA *data )
{
	p->data = data ;
}

/* draw it, if its stage is loaded and pl_shine is the one it is for */
static void hold_main( Uint8 slot, SWAY_HOLD *p )
{
	HOLD_DATA *data ;
	Sint32 no ;

	data = p->data ;
	no = -1 ;
	if( data->stg == stg_no[0] ) no = 0 ;
	else if( data->stg == stg_no[1] ) no = 1 ;
	if( no != -1 && data->shine == pl_shine[slot] ) {
		mtx_load_d( &view_mtx ) ;
		mtx_mul_d( part_mtx( data->bone ) ) ;
		nlTranslateV( &data->pos ) ;
		mtx_rot_z( data->ang.z ) ;
		mtx_rot_y( data->ang.y ) ;
		mtx_rot_x( data->ang.x ) ;
		sway_put( stg_obj[no][data->obj] ) ;
	}
}

#pragma inline( demo_set )
void demo_set( Uint8 slot, SWAY_DEMO *p, DEMO_DATA *data )
{
	p->data = data ;
	p->state = DEMO_NONE ;
}

/* in its storyboard (data->scene): in the hand from hold_time, in the air from throw_time */
static void demo_main( Uint8 slot, SWAY_DEMO *p )
{
	DEMO_DATA *data ;
	MATRIX *m ;
	VECTOR *pos, *to ;
	Uint16 time ;

	data = p->data ;
	if( !conte_on || scene_now != data->scene ) return ;
	m = &demo_mtx ;
	if( conte_cmd_time == 0 ) p->state = DEMO_NONE ;
	else if( data->hold_time == conte_cmd_time && p->state != DEMO_HELD ) p->state = DEMO_HELD ;
	else if( data->throw_time == conte_cmd_time && p->state != DEMO_THROWN ) {
		p->state = DEMO_THROWN ;
		pos = &m->vec.pos ;
		to = &data->to ;
		time = data->time ;
		p->v.x = ( to->x - pos->x ) / time ;
		p->v.y = ( to->y - pos->y ) / time + data->fall * time * 0.5F ;
		p->v.z = ( to->z - pos->z ) / time ;
	}
	switch( p->state ) {
	case DEMO_HELD :
		mtx_load_d( part_mtx( data->bone ) ) ;
		nlTranslateV( &data->pos ) ;
		mtx_rot_z( data->ang.z ) ;
		mtx_rot_y( data->ang.y ) ;
		mtx_rot_x( data->ang.x ) ;
		mtx_store_d( &demo_mtx ) ;
		nlMultiMatrixRevOrder8( &view_mtx ) ;
		sway_put( efc_obj[data->obj] ) ;
		sway_put( efc_obj[data->obj2] ) ;
		break ;
	case DEMO_THROWN :
		if( !game_hold ) {
			pos = &m->vec.pos ;
			pos->x += p->v.x ;
			pos->y += p->v.y ;
			pos->z += p->v.z ;
			mtx_load_d( &demo_mtx ) ;
			mtx_rot_z( DEG( 1 ) ) ;
			mtx_rot_y( DEG( 3 ) ) ;
			mtx_rot_x( DEG( 5 ) ) ;
			mtx_store_d( &demo_mtx ) ;
			p->v.y -= data->fall ;
		}
		else mtx_load_d( &demo_mtx ) ;
		nlMultiMatrixRevOrder8( &view_mtx ) ;
		sway_put( efc_obj[data->obj] ) ;
		sway_put( efc_obj[data->obj2] ) ;
		break ;
	}
}

/* draw a player's parts again as they are */
void sway_redraw( Uint8 pl )
{
	Uint8 hold ;

	hold = game_hold ;
	game_hold = 1 ;
	sway_main( pl, pl_info[pl].slot, bone_mtx[pl] ) ;
	game_hold = hold ;
}

/* make a stage's cloths; returns how many it has */
Sint32 flag_set( Sint32 slot, Sint32 stg )
{
	FLAG_WORK *w ;
	FLAG_DATA **list ;
	FLAG_DATA *data ;
	SWAY_NODE *node ;
	Sint32 i, k ;
	Float len, y ;

	list = flag_list[stg] ;
	w = flag_work[slot] ;
	if( list == NULL ) {
		for( i = 0 ; i < FLAG_MAX ; i ++ ) w->on = 0 ;
		flag_num[slot] = 0 ;
	}
	else {
		for( i = 0 ; *list && i < FLAG_MAX ; i ++ ) {
			data = *list ;
			w->on = 1 ;
			w->start = 1 ;
			w->data = data ;
			len = -data->len ;
			y = len ;
			node = w->node ;
			for( k = 0 ; k < FLAG_NODE_MAX ; k ++ ) {
				node->dir.x = 0.0F ;
				node->dir.y = len ;
				node->dir.z = 0.0F ;
				node->pos.x = 0.0F ;
				node->pos.y = y ;
				node->pos.z = 0.0F ;
				node->v.x = 0.0F ;
				node->v.y = 0.0F ;
				node->v.z = 0.0F ;
				node->push.x = 0.0F ;
				node->push.y = 0.0F ;
				node->push.z = 0.0F ;
				y += len ;
				node ++ ;
			}
			list ++ ;
			w ++ ;
		}
		flag_num[slot] = i ;
	}
	return flag_num[slot] ;
}

/* move a cloth that hangs at the current matrix; returns its model, or -1 */
Sint32 flag_move( Sint32 slot, Sint32 no )
{
	VECTOR dir, now, pos, p, v, push ;
	VECTOR way[FLAG_NODE_MAX - 4] ;
	FLAG_WORK *w ;
	FLAG_DATA *data ;
	SWAY_NODE *node ;
	SWAY_SAME *same ;
	VECTOR *a, *b, *vtx, *to, *from ;
	Sint32 *obj ;
	Sint32 *ofs ;
	Sint32 i, n ;
	Float damp, wind, x, y, z ;

	if( no >= flag_num[slot] ) return -1 ;
	w = &flag_work[slot][no] ;
	data = w->data ;
	if( data->num == 0 ) return -1 ;
	if( !game_hold ) {
		damp = data->damp ;
		node = w->node ;
		nlGetTranslate( &now ) ;
		wind_add( &sway_wind, data->dist, &now ) ;
		wind = data->wind ;
		sway_wind.x *= wind ;
		sway_wind.y *= wind ;
		sway_wind.z *= wind ;
		nlCalcVector( &data->push, &dir ) ;
		if( w->start ) {
			w->start = 0 ;
			for( i = data->num ; i > 0 ; node ++, i -- ) {
				v.x = dir.x ;
				v.y = dir.y - data->fall ;
				v.z = dir.z ;
				vec_set_length( &v, data->len ) ;
				vec_scale( &dir, data->push_rate ) ;
				node->pos.x = now.x ;
				node->pos.y = now.y ;
				node->pos.z = now.z ;
				node->dir.x = v.x ;
				node->dir.y = v.y ;
				node->dir.z = v.z ;
				now.x += v.x ;
				now.y += v.y ;
				now.z += v.z ;
				node->v.x = 0.0F ;
				node->v.y = 0.0F ;
				node->v.z = 0.0F ;
				node->push.x = 0.0F ;
				node->push.y = 0.0F ;
				node->push.z = 0.0F ;
			}
		}
		else {
			for( i = data->num ; i > 0 ; node ++, i -- ) {
				push.x = node->pos.x - now.x ;
				push.y = node->pos.y - now.y ;
				push.z = node->pos.z - now.z ;
				node->v.x = ( node->v.x + push.x - node->push.x ) * damp ;
				node->v.y = ( node->v.y + push.y - node->push.y ) * damp ;
				node->v.z = ( node->v.z + push.z - node->push.z ) * damp ;
				node->push.x = push.x ;
				node->push.y = push.y ;
				node->push.z = push.z ;
				push.x += sway_wind.x ;
				push.y += sway_wind.y ;
				push.z += sway_wind.z ;
				v.x = node->dir.x + push.x * data->follow + node->v.x + dir.x ;
				v.y = node->dir.y + push.y * data->follow + node->v.y + dir.y - data->fall ;
				v.z = node->dir.z + push.z * data->follow + node->v.z + dir.z ;
				vec_set_length( &v, data->len ) ;
				vec_scale( &dir, data->push_rate ) ;
				vec_step( &v, &node->pos, &now ) ;
			}
		}
	}
	obj = stg_obj[slot][data->obj[0]] ;
	nlPushMatrix( NULL ) ;
	nlQuickInvertMatrix() ;
	node = w->node ;
	a = &way[0] ;
	for( i = data->num ; i > 0 ; i --, node ++ ) nlCalcVector( &node->dir, a ++ ) ;
	pos.x = data->pos.x ;
	pos.y = data->pos.y ;
	pos.z = data->pos.z ;
	a = &way[0] ;
	vtx = data->vtx ;
	ofs = data->vtx_ofs ;
	for( i = data->num ; i > 0 ; i -- ) {
		pos.x += a->x ;
		pos.y += a->y ;
		pos.z += a->z ;
		if( i != 1 ) {
			b = a + 1 ;
			x = a->x + b->x ;
			y = a->y + b->y ;
			z = a->z + b->z ;
			a = b ;
		}
		else {
			x = a->x ;
			y = a->y ;
			z = a->z ;
		}
		nlUnitMatrix() ;
		mtx_rot_x( fatan2( z, y ) + DEG( 180 ) ) ;
		mtx_rot_z( fatan2( x, sqrt( y * y + z * z ) ) ) ;
		while( vtx->x != VTX_END ) {
			n = *ofs ++ ;
			if( n != LIST_END ) {
				nlCalcVector( vtx, &p ) ;
				p.x += pos.x ;
				p.y += pos.y ;
				p.z += pos.z ;
				VTX_MARK( &p ) ;
				while( n & OFS_MORE ) {
					to = VTX_AT( obj, n & ~OFS_MORE ) ;
					VTX_PUT( to, &p ) ;
					n = *ofs ++ ;
				}
				to = VTX_AT( obj, n ) ;
				VTX_PUT( to, &p ) ;
			}
			vtx ++ ;
		}
		vtx ++ ;
	}
	if( data->tri ) norm_calc( obj, data->tri, data->norm, data->norm_same ) ;
	if( data->same ) {
		same = data->same ;
		while( same->to != LIST_END ) {
			from = VTX_ADRS( obj, same->from ) ;
			to = VTX_ADRS( obj, same->to ) ;
			VTX_PUT( to, from ) ;
			same ++ ;
		}
	}
	nlPopMatrix( 1 ) ;
	return ( Sint32 )obj ;
}

/* stage 21's cloths: made, */
void flag_init( Sint32 slot )
{
	flag_set( slot, STG_NOW ) ;
	flag_swing = 0 ;
}

/* and moved and drawn */
void flag_main( Sint32 slot )
{
	Sint32 obj[FLAG_MAX] ;		/* the models' addresses, -1 for none */
	VECTOR *pos ;
	MATRIX *m, *mtx ;
	Sint32 i ;
	Uint16 ang ;

	nlPushMatrix( NULL ) ;
	ang = swing_get( 546.0F, flag_swing, FLAG_SWING_TIME ) ;		/* 3 degrees */
	if( game_hold == 0 ) {
		flag_swing ++ ;
		if( flag_swing >= FLAG_SWING_TIME ) flag_swing = 0 ;
	}
	pos = flag_pos ;
	m = flag_mtx ;		/* where a flag's matrix is kept, */
	mtx = flag_mtx ;	/* and drawn from: every flag uses the first */
	for( i = 0 ; i < FLAG_MAX ; i ++ ) {
		nlUnitMatrix() ;
		nlTranslateV( pos ++ ) ;
		mtx_rot_y( wind_work.ry ) ;
		mtx_rot_x( wind_work.rx + ang ) ;
		mtx_store_d( m ) ;
		obj[i] = flag_move( slot, i ) ;
		if( obj[i] != -1 ) {
			mtx_load_d( &view_mtx ) ;
			mtx_mul_d( mtx ) ;
			obj_put_lit( ( Sint32 * )obj[i] ) ;
		}
	}
	nlPopMatrix( 1 ) ;
}
