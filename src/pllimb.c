/* The bones of a fighter's arms and legs: how each bends for its end to be where the motion has it. The hit
   test's task is here too. */

#include "types.h"
#include "sega.h"
#include "task.h"
#include "gamenow.h"
#include "matrix.h"
#include "model.h"
#include "hitmap.h"
#include "joint.h"
#include "motion.h"
#include "plhit.h"


/* a limb's bones, and the joint its end turns with */
#define LB_UPPER	0
#define LB_END		1
#define LB_JOINT	2
#define LB_LOWER	3

static Sint32 limb_bone[LIMB_MAX][4] = {
	{ BONE_ARM2, BONE_HAND2, 6, BONE_FOREARM2 },
	{ BONE_ARM, BONE_HAND, 4, BONE_FOREARM },
	{ BONE_THIGH2, BONE_FOOT2, 5, BONE_SHIN2 },
	{ BONE_THIGH, BONE_FOOT, 3, BONE_SHIN }
} ;

/* the bones of the four limbs. The upper and lower bone and the line from the root to the end make a triangle,
   whose angles bend the two */
void limb_bone_set( Sint32 pl )
{
	LIMB *l ;
	Sint32 i ;

	joint_mtx.axis.x.w = 0.0F ;
	joint_mtx.axis.y.w = 0.0F ;
	joint_mtx.axis.z.w = 0.0F ;
	joint_mtx.axis.pos.x = 0.0F ;
	joint_mtx.axis.pos.y = 0.0F ;
	joint_mtx.axis.pos.z = 0.0F ;
	joint_mtx.axis.pos.w = 1.0F ;
	l = limb[pl] ;
	for( i = 0 ; i < LIMB_MAX ; i++, l++ ) {
		VECTOR *root = &l->root ;
		VECTOR *to = &l->to ;
		Float x, y, z, d ;
		Sint32 up, low ;
		Sint32 *turn ;

		x = to->x - root->x ;
		y = to->y - root->y ;
		z = to->z - root->z ;
		l->dist_sq = x * x + y * y + z * z + 0.00097F ;
		l->dist = sqrt( l->dist_sq ) ;
		joint_mtx.axis.z.x = x ;
		joint_mtx.axis.z.y = y ;
		joint_mtx.axis.z.z = z ;
		nlVoidUnitVector( &joint_mtx.vec.z ) ;
		if( l->dist > l->len ) {
			Float rate = l->len / l->dist ;

			to->x = root->x + rate * ( to->x - root->x ) ;
			to->y = root->y + rate * ( to->y - root->y ) ;
			to->z = root->z + rate * ( to->z - root->z ) ;
			l->dist = l->len ;
			l->dist_sq = l->len_sq ;
			up = 0 ;
			low = 0 ;
		}
		else {
			up = nlArcCos( ( l->dist_sq + l->len_upper_sq - l->len_lower_sq ) / ( l->dist * l->len_upper * 2.0F ) ) ;
			low = nlArcCos( ( l->dist_sq + l->len_lower_sq - l->len_upper_sq ) / ( l->dist * l->len_lower * 2.0F ) ) ;
		}
		joint_mtx.axis.y.x = l->dir.x ;
		joint_mtx.axis.y.y = l->dir.y ;
		joint_mtx.axis.y.z = l->dir.z ;
		if( i == LIMB_ARM2 || i == LIMB_LEG2 ) {
			up = -up & 0xFFFF ;
			low = -low & 0xFFFF ;
		}

		/* the upper bone, and the lower one at its end */
		nlUnitMatrix() ;
		nlTranslate( root->x, root->y, root->z ) ;
		if( fade_on[pl] != 0 ) nlScale( fade_rate[pl], 1.0F, fade_rate[pl] ) ;
		d = joint_mtx.axis.y.x * joint_mtx.axis.z.x + joint_mtx.axis.y.y * joint_mtx.axis.z.y + joint_mtx.axis.y.z * joint_mtx.axis.z.z ;
		joint_mtx.axis.y.x -= d * joint_mtx.axis.z.x ;
		joint_mtx.axis.y.y -= d * joint_mtx.axis.z.y ;
		joint_mtx.axis.y.z -= d * joint_mtx.axis.z.z ;
		nlVoidUnitVector( &joint_mtx.vec.y ) ;
		joint_mtx.axis.x.x = joint_mtx.axis.y.y * joint_mtx.axis.z.z - joint_mtx.axis.y.z * joint_mtx.axis.z.y ;
		joint_mtx.axis.x.y = joint_mtx.axis.y.z * joint_mtx.axis.z.x - joint_mtx.axis.y.x * joint_mtx.axis.z.z ;
		joint_mtx.axis.x.z = joint_mtx.axis.y.x * joint_mtx.axis.z.y - joint_mtx.axis.y.y * joint_mtx.axis.z.x ;
		mtx_mul_d( &joint_mtx ) ;
		mtx_rot_y( up ) ;
		mtx_store_d( &bone_mtx[pl][limb_bone[i][LB_UPPER]] ) ;
		nlTranslate( 0.0F, 0.0F, l->len_upper ) ;
		up = 0x8000 - up - low ;
		mtx_rot_y( up ) ;
		mtx_store_d( &bone_mtx[pl][limb_bone[i][LB_LOWER]] ) ;

		/* the hand or foot, a foot on the slope of the ground */
		nlUnitMatrix() ;
		nlTranslate( root->x, root->y, root->z ) ;
		if( fade_on[pl] != 0 ) nlScale( fade_rate[pl], 1.0F, fade_rate[pl] ) ;
		nlTranslate( to->x - root->x, to->y - root->y, to->z - root->z ) ;
		if( i == LIMB_LEG2 || i == LIMB_LEG ) {
			VECTOR n ;

			floor_norm_get( to->x, to->z, &n ) ;
			if( n.x != 0.0F || n.z != 0.0F ) {
				Sint32 ang, tilt ;

				ang = fatan2( n.x, n.z ) ;
				tilt = fatan2( n.x * fsca_sin( ang ) + n.z * fsca_cos( ang ), n.y ) ;
				mtx_rot_y( ang ) ;
				mtx_rot_x( tilt ) ;
				mtx_rot_y( -ang ) ;
			}
		}
		mtx_rot_y( skel_ang[pl] ) ;
		turn = &joint[pl][limb_bone[i][LB_JOINT]].x ;
		mtx_rot_z( turn[2] ) ;
		mtx_rot_y( turn[1] ) ;
		mtx_rot_x( turn[0] ) ;
		mtx_store_d( &bone_mtx[pl][limb_bone[i][LB_END]] ) ;
	}
}

/* the task: tests both players each frame, but not in a replay or while a match is loaded */
void pl_hit_task( void )
{
	while( 1 ) {
		task_sleep( 1 ) ;
		if( fight_stat != FS_REPLAY && fight_stat != FS_LOAD ) pl_hit_main() ;
	}
}
