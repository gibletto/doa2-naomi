/* A fighter's skeleton for the frame: where it stands after its motion's step, and from there the place of its
   bones, and of its hands and feet. */

#include "types.h"
#include "sega.h"
#include "gamenow.h"
#include "player.h"
#include "matrix.h"
#include "model.h"
#include "hitmap.h"
#include "joint.h"
#include "plmain.h"
#include "plbody.h"
#include "winpose.h"
#include "motion.h"
#include "pllook.h"
#include "scroll.h"
#include "stgnow.h"

/* the step of the motion's waist moves the player */
void waist_step( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	VECTOR *w ;
	Sint32 ang ;
	Float s, c ;

	if( ( skel_ang_hold[pl] == 0 || mot_ended[pl] == 0 ) && !game_hold && fight_stat != FS_REPLAY ) {
		skel_ang[pl] = ( p->ang + 0x4000 ) & 0xFFFF ;
		skel_ang_keep[pl] = skel_ang[pl] ;
	}
	else skel_ang[pl] = skel_ang_keep[pl] ;
	w = &waist_pos[pl] ;
	if( fight_stat != FS_REPLAY ) {
		ang = ( waist_ang[pl] + 0x4000 ) & 0xFFFF ;
		s = -fsca_sin( ang ) ;
		c = fsca_cos( ang ) ;
		if( !game_hold ) {
			Float dx = w->x * c - w->z * s ;
			Float dz = w->z * c + w->x * s ;

			p->x += dx ;
			p->z += dz ;
		}
		if( kasumi_put[pl] && !game_hold ) {
			Sint32 ang = ( Uint16 )kasumi_put_ang[pl] ;
			PL_INFO *opp = &pl_info[pl ^ 1] ;

			p->x = opp->x - fsca_cos( ang ) * 1.3F ;
			p->z = opp->z + fsca_sin( ang ) * 1.3F ;
		}
	}
}

/* sets the player's matrix, and with it everything of its body. A jump to another place (pos_ease) is made in steps
   that grow with the count, each a larger part of what is left */
void skel_set( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	VECTOR *w = &waist_pos[pl] ;

	if( fight_stat != FS_REPLAY ) {
		if( game_state != GS_SELECT ) {
			if( !game_hold ) {
				POS_EASE *e = &pos_ease[pl] ;

				if( e->on && e->time > 0 ) {
					Float dx, dz ;

					if( e->on == 1 ) {
						if( pos_moved[0] ) e->x += pos_moved[0] ;
						if( pos_moved[1] ) e->z += pos_moved[1] ;
						e->left_x = p->x - e->x ;
						e->left_z = p->z - e->z ;
						e->x = p->x ;
						e->z = p->z ;
						p->x -= e->left_x ;
						p->z -= e->left_z ;
						e->count = 1 ;
					}
					e->on++ ;
					dx = e->left_x * e->count / e->time ;
					dz = e->left_z * e->count / e->time ;
					p->x += dx ;
					p->z += dz ;
					e->left_x -= dx ;
					e->left_z -= dz ;
					e->dx = dx ;
					e->dz = dz ;
					if( e->time <= e->count ) e->on = 0 ;
					else e->count++ ;
				}
				else {
					e->x = p->x ;
					e->z = p->z ;
					e->dx = 0.0F ;
					e->dz = 0.0F ;
				}
			}
			if( waist_carry[pl].mode == WC_ASK ) waist_carry[pl].mode = WC_ON ;
			else if( waist_carry[pl].mode == WC_ON ) {
				waist_carry[pl].x -= w->x ;
				waist_carry[pl].z -= w->z ;
				waist_carry[pl].time++ ;
			}
		}
		w->x = 0.0F ;
		w->z = 0.0F ;
		waist_ofs[pl].y = w->y ;
	}
	nlUnitMatrix() ;
	nlTranslate( pl_info[pl].x, pl_info[pl].y + waist_pos[pl].y, pl_info[pl].z ) ;
	mtx_rot_y( skel_ang[pl] ) ;
	if( fight_stat != FS_REPLAY ) limb_to_set( pl ) ;
	else limb_dir_set( pl ) ;
	if( fade_on[pl] ) {
		nlScale( fade_rate[pl], 1.0F, fade_rate[pl] ) ;
		if( !game_hold ) {
			fade_rate[pl] += fade_add[pl] ;
			if( fade_rate[pl] > 1.0F ) {
				fade_on[pl] = 0 ;
				fade_rate[pl] = 1.0F ;
				fade_add[pl] = 0.0F ;
			}
			if( fade_rate[pl] < 0.0F ) {
				fade_on[pl] = 1 ;
				fade_rate[pl] = 0.0F ;
				fade_add[pl] = 0.0F ;
			}
		}
	}
	mtx_store_d( &pl_mtx[pl] ) ;
	trunk_set( pl ) ;
	if( game_state != GS_SELECT ) {
		mtx_load_d( &pl_mtx[pl] ) ;
		if( tilt_on[pl] ) {
			if( body_front[pl].y - bone_pos[pl][BONE_WAIST][VEC_Y] > 0.0F ) mtx_rot_x( body_tilt[pl][0] ) ;
			else mtx_rot_x( -body_tilt[pl][0] ) ;
		}
		body_shape_set( pl, 15, 15 ) ;
	}
}

/* a player's hands and feet in the world, raised or lowered with the ground under them */
void limb_to_set( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Float y = p->y ;
	LIMB *l = limb[pl] ;
	VECTOR v ;
	Sint32 i ;

	for( i = 0 ; i < LIMB_MAX ; l++, i++ ) {
		VECTOR *to = &l->to ;
		Sint32 x, z ;
		Float c ;

		vec_calc_xyz( l->pos.x, 0.0F, l->pos.z, to ) ;
		to->y = l->pos.y + y ;
		x = l->ang_x ;
		z = l->ang_y ;
		c = fsca_cos( x ) ;
		v.x = c * fsca_sin( z ) ;
		v.y = -fsca_sin( x ) ;
		v.z = c * fsca_cos( z ) ;
		nlCalcVector( &v, &l->dir ) ;
	}
	if( edge_over[pl] != EO_GOING && !( edge_drop_on == 1 && edge_over[pl] == EO_NONE ) ) {
		VECTOR *to ;
		Float x, z, y0, y1, y2, len ;

		y0 = floor_y( p->x, p->z ) ;
		l = limb[pl] ;
		to = &l[LIMB_LEG2].to ;
		v.x = to->x ;
		v.z = to->z ;
		y1 = floor_y( to->x, to->z ) - y0 ;
		to = &l[LIMB_LEG].to ;
		x = to->x ;
		z = to->z ;
		y2 = floor_y( x, z ) - y0 ;
		v.x -= x ;
		v.z -= z ;
		len = v.x * v.x + v.z * v.z ;
		v.x /= len ;
		v.z /= len ;
		y1 -= y2 ;
		if( fight_stat == FS_RESULT && win_pose_ck( pl ) ) {
			l = &limb[pl][LIMB_LEG2] ;		/* the feet alone */
			i = 2 ;
		}
		else {
			l = limb[pl] ;
			i = LIMB_MAX ;
		}
		for( ; i > 0 ; l++, i-- ) {
			Float t ;

			to = &l->to ;
			t = v.x * ( to->x - x ) + v.z * ( to->z - z ) ;
			to->y += t * y1 + y2 ;
		}
	}
	if( p->act == ACT_HIT && p->fall != FALL_NONE && p->fly != 0 ) if( edge_over[pl] != EO_GOING ) {
		l = limb[pl] ;
		for( i = 0 ; i < LIMB_MAX ; l++, i++ ) {
			VECTOR *to = &l->to ;

			y = floor_y( to->x, to->z ) + 0.1F ;
			if( y > to->y ) to->y = y ;
		}
	}
}

/* the ways a player's hands and feet turn, as its motion has them */
void limb_dir_set( Sint32 pl )
{
	LIMB *l = limb[pl] ;
	Sint32 i, x, y ;
	Float c ;

	for( i = 0 ; i < LIMB_MAX ; l++, i++ ) {
		x = l->ang_x ;
		y = l->ang_y ;
		c = fsca_cos( x ) ;
		l->dir.x = c * fsca_sin( y ) ;
		l->dir.y = -fsca_sin( x ) ;
		l->dir.z = c * fsca_cos( y ) ;
	}
}

/* where a limb hangs from; with a body of other lengths than the standard one's, its end moves as much as that */
#define LIMB_ROOT_SET( l, bone, no ) { \
	vec_calc( &( bone )[no], &( l )->root ) ; \
	if( on ) { \
		Float dx, dz ; \
 \
		vec_calc( &skeleton_std[no], &( l )->root_std ) ; \
		dx = ( l )->root.x - ( l )->root_std.x ; \
		dz = ( l )->root.z - ( l )->root_std.z ; \
		( l )->to.x += dx ; \
		( l )->to.z += dz ; \
		( l )->pos.x += c * dx - s * dz ; \
		( l )->pos.z += c * dz + s * dx ; \
	} \
}

/* the trunk's bones, with the slope under one who lies, and where the limbs hang from it. With the head more
   than 0.1 higher or lower than the waist the slope is taken the other way, from none to all of it at 0.3 */
void trunk_set( Sint32 pl )
{
	register JOINT *j = joint[pl] ;
	JOINT *jw = &j[2] ;
	register MATRIX *m = bone_mtx[pl] ;
	PL_INFO *p = &pl_info[pl] ;
	register VECTOR *bone = skeleton_tbl[p->chr] ;
	LIMB *l ;
	Sint32 on, lie ;
	Sint32 ang, tilt, i ;
	Float s, c ;

	mtx_rot_z( jw->z ) ;
	mtx_rot_y( jw->y ) ;
	mtx_rot_x( jw->x ) ;
	mtx_store_d( &m[BONE_WAIST] ) ;
	pl_pos_calc( pl ) ;
	nlTranslate( bone->x, bone->y, bone->z ) ;
	mtx_rot_z( j->z ) ;
	mtx_rot_y( j->y ) ;
	mtx_rot_x( j->x ) ;
	mtx_store_d( m ) ;
	look_main( pl ) ;
	lie = 0 ;
	if( fight_stat != FS_REPLAY ) {
		if( p->fall == FALL_DOWN && ( p->act != ACT_THROWN || thrown_free[pl] == 1 ) ) lie = 1 ;
		tilt_on[pl] = lie ;
	}
	else lie = tilt_on[pl] ;
	if( lie ) {
		Float y1, y2 ;

		y1 = floor_y( m[BONE_HEAD].axis.pos.x, m[BONE_HEAD].axis.pos.z ) ;
		y2 = floor_y( m[BONE_WAIST].axis.pos.x, m[BONE_WAIST].axis.pos.z ) ;
		if( y1 != y2 ) {
			Float dx = m[BONE_HEAD].axis.pos.x - m[BONE_WAIST].axis.pos.x ;
			Float dz = m[BONE_HEAD].axis.pos.z - m[BONE_WAIST].axis.pos.z ;
			Float len, h ;

			ang = fatan2( dx, dz ) ;
			len = dx * fsca_sin( ang ) + dz * fsca_cos( ang ) ;
			tilt = fatan2( y1 - y2, len ) & 0xFFFF ;
			if( tilt >= 0x8000 ) tilt -= 0x10000 ;
			h = m[BONE_HEAD].axis.pos.y - m[BONE_WAIST].axis.pos.y ;
			if( h > +0.3F || h < -0.3F ) {
				tilt = 0 ;
				ang = 0 ;
			}
			else if( h > +0.1F ) {
				h = ( +0.1F - h ) / ( +0.3F - +0.1F ) ;
				tilt = tilt * h ;
			}
			else if( h < -0.1F ) {
				h = -( ( -0.1F - h ) * 5.0F ) ;
				tilt = tilt * h ;
			}
		}
		else {
			tilt = 0 ;
			ang = 0 ;
		}
		body_tilt[pl][0] = tilt ;
		body_tilt[pl][1] = ang ;
		if( tilt != 0 ) {
			nlUnitMatrix() ;
			nlTranslate( +m[BONE_WAIST].axis.pos.x, +y2, +m[BONE_WAIST].axis.pos.z ) ;
			mtx_rot_y( ang ) ;
			mtx_rot_x( -tilt ) ;
			mtx_rot_y( -ang ) ;
			nlTranslate( -m[BONE_WAIST].axis.pos.x, -y2, -m[BONE_WAIST].axis.pos.z ) ;
			mtx_store_d( &joint_mtx ) ;
			for( i = 0 ; i <= BONE_WAIST ; i++ ) {
				mtx_mul_d( &m[i] ) ;
				mtx_store_d( &m[i] ) ;
				mtx_load_d( &joint_mtx ) ;
			}
			mtx_mul_d( &m[BONE_EYE] ) ;
			mtx_store_d( &m[BONE_EYE] ) ;
			mtx_load_d( &joint_mtx ) ;
			mtx_mul_d( &m[BONE_EYE + 1] ) ;
			mtx_store_d( &m[BONE_EYE + 1] ) ;
		}
	}
	on = 0 ;
	if( fight_stat != FS_REPLAY && !game_hold ) {
		if( limb_fit[pl] == LF_READY && mix_time[pl] == 0 ) {
			ang = skel_ang[pl] & 0xFFFF ;
			s = fsca_sin( ang ) ;
			c = fsca_cos( ang ) ;
			limb_fit[pl] = LF_ON ;
			on = 1 ;
		}
	}
	l = limb[pl] ;
	mtx_load_d( m ) ;
	LIMB_ROOT_SET( l, bone, BONE_ARM2 ) ;
	l++ ;
	LIMB_ROOT_SET( l, bone, BONE_ARM ) ;
	l++ ;
	mtx_load_d( &m[BONE_WAIST] ) ;
	LIMB_ROOT_SET( l, bone, BONE_THIGH2 ) ;
	l++ ;
	LIMB_ROOT_SET( l, bone, BONE_THIGH ) ;
	limb_bone_set( pl ) ;
}
