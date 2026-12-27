/* The shadows a fighter throws: a flat piece for each limb, and a lying one for each joint, drawn as
   volumes that darken what they are over. */

#include "types.h"
#include "sega.h"
#include "gamenow.h"
#include "stg_id.h"
#include "player.h"
#include "matrix.h"
#include "model.h"
#include "partner.h"
#include "motion.h"
#include "hitmap.h"
#include "conte.h"
#include "modelobj.h"
#include "stg.h"
#include "pldraw.h"
#include "view.h"
#include "system.h"
#include "camera.h"
#include "stgnow.h"
#include "angle.h"
#include "shadow.h"

#define SHADOW_MAX		250			/* over this there is none to see */
#define SHADOW_NONE		255
#define FLOOR_UP		0.2f		/* the shadow lies this much over the floor */
#define FLAT			0.4f		/* how thick a shadow is, by the light */

#define PLACE( mtx )	( &( mtx )->vec.pos )

static Float body_y ;				/* the height the shadow lies at, by the waist */
static Float shadow_y ;				/* and its own, a little lower */
static Float shadow_rate ;			/* how much of the fighter shows */
static Uint16 shadow_level ;		/* how light it is, or SHADOW_NONE */
static Sint16 shadow_wait ;			/* frames in which one held or thrown has none, after a frame that took too long to draw */
static VECTOR light_dir ;			/* how far a shadow moves for each unit of height */
#pragma aligndata8( shadow_mtx )
static MATRIX shadow_mtx ;

void shadow_init( void )
{
	shadow_level = 0 ;
	shadow_wait = 0 ;
}

/* how light a stage's shadows are: its own value, or one that follows the stage's light */
#pragma inline( shadow_level_get )
static Sint32 shadow_level_get( void )
{
	Sint32 level ;

	switch( STG_NOW ) {
	case STG_WHITE_STORM :
	case STG_WHITE_SNOW :
		level = 230 ;
		break ;
	case STG_AERIAL_GARDEN :
		level = shadow_light ;
		break ;
	default :
		level = ( shadow_level * 3 + ( Sint32 )( stg_ambient * 200.0f ) ) / 4 ;
		break ;
	}
	return level ;
}

/* set how light the shadows are; none in a fight while a partner comes in or leaves, or in a stage's burst */
void shadow_level_set( void )
{
	if( frame_over ) shadow_wait = 60 ;
	else shadow_wait = shadow_wait > 0 ? shadow_wait - 1 : 0 ;
	do {
		if( fight_stat == FS_PLAY || fight_stat == FS_END ) {
			TAG_WORK *t = &tag_work ;

			if( t->on ) {
				shadow_level = SHADOW_NONE ;
				break ;
			}
		}
		if( stg_burst == STG_BURST_ON ) {
			shadow_level = SHADOW_NONE ;
			break ;
		}
		if( !game_hold ) shadow_level = shadow_level_get() ;
		nlObjPutMvSetIntensity( shadow_level ) ;
	} while( 0 ) ;
}

void shadow_pos( VECTOR *pos, VECTOR *out ) ;
void shadow_pos_floor( VECTOR *pos, VECTOR *out ) ;
void shadow_joint_put( VECTOR *pos, VECTOR *dir, Sint32 *obj ) ;
void shadow_limb_put( VECTOR *a, VECTOR *b, Sint32 *obj ) ;

/* the shadow of player pl, or of its partner as it comes in or leaves (PL_MAX and on): the light's way first, never
   flatter than 45 degrees, then the body piece by piece: waist, chest, head, arms and legs */
void shadow_put( Sint32 pl )
{
	VECTOR a, b ;
	void ( *pos )( VECTOR *, VECTOR * ) ;
	MATRIX *bone, *m ;
	Sint32 **obj ;
	Uint8 *no ;
	Sint32 rx, ry ;
	Float s, y ;

	if( game_state == GS_SELECT || conte_shadow_off ) return ;
	if( shadow_level > SHADOW_MAX ) return ;
	shadow_rate = 1.0f ;
	if( pl < PL_MAX ) {
		PL_INFO *info = &pl_info[pl] ;

		if( shadow_wait ) {
			Sint32 act = info->act ;

			if( act == ACT_THROWN || act == ACT_HELD ) return ;
		}
		obj = chr_obj[info->slot] ;
		no = draw_shadow[info->slot] ;
		if( fade_on[pl] && fade_rate[pl] < 1.0f ) shadow_rate = fade_rate[pl] ;
	}
	else {
		obj = chr_obj[tag_work.slot] ;
		no = draw_shadow[tag_work.slot] ;
		if( tag_work.rate < 1.0f ) shadow_rate = tag_work.rate ;
	}
	if( shadow_rate < 0.1f ) return ;
	if( *no == PART_NONE ) return ;
	bone = bone_mtx[pl] ;
	pos = shadow_pos ;
	nlUnitMatrix() ;
	mtx_store_d( &shadow_mtx ) ;
	rx = ( Uint16 )stg_light_rx, ry = ( Uint16 )stg_light_ry ;
	if( rx < DEG( 45 ) || rx > DEG( 135 ) ) {
		if( rx >= DEG( 135 ) && rx <= DEG( 270 ) ) rx = DEG( 135 ) ;
		else rx = DEG( 45 ) ;
	}
	s = fsca_sin( rx ) ;
	if( stg_no[stg_bank] == STG_WHITE_STORM ) pos = shadow_pos_floor ;
	if( stg_no[stg_bank] == STG_FIREFLY ) return ;
	if( stg_no[stg_bank] == STG_DRAGON_HILLS ) ry = 0 ;
	mtx_rot_y( ry ) ;
	mtx_rot_x( rx ) ;
	a.x = 0.0f ;
	a.y = 0.0f ;
	a.z = 1 ? 1.0f / s : 1.0f / fsca_sin( rx ) ;	/* what the other arm was is a guess; forced */
	nlCalcVector( &a, &light_dir ) ;
	shadow_mtx.axis.z.x = light_dir.x * FLAT ;
	shadow_mtx.axis.z.y = -( light_dir.y * FLAT ) ;
	shadow_mtx.axis.z.z = light_dir.z * FLAT ;
	m = &bone[BONE_WAIST] ;
	body_y = floor_y_near( m->axis.pos.x, m->axis.pos.z ) + FLOOR_UP ;
	shadow_y = body_y + -0.01f ;
	y = m->axis.pos.y - body_y ;
	if( y > 3.0f || y < -0.5f ) return ;		/* the waist is too high over the floor, or under it */
	pos( PLACE( m ), &a ) ;
	b.x = m->axis.y.x ;
	b.y = m->axis.y.y ;
	b.z = m->axis.y.z ;
	shadow_joint_put( &a, &b, obj[no[BONE_WAIST]] ) ;
	m = &bone[BONE_HEAD] ;
	pos( PLACE( m ), &b ) ;
	shadow_limb_put( &a, &b, obj[no[BONE_CHEST]] ) ;
	a.x = m->axis.y.x ;
	a.y = m->axis.y.y ;
	a.z = m->axis.y.z ;
	shadow_joint_put( &b, &a, obj[no[BONE_HEAD]] ) ;
	pos( PLACE( &bone[BONE_ARM2] ), &a ) ;
	pos( PLACE( &bone[BONE_FOREARM2] ), &b ) ;
	shadow_limb_put( &a, &b, obj[no[BONE_ARM2]] ) ;
	m = &bone[BONE_HAND2] ;
	pos( PLACE( m ), &a ) ;
	shadow_limb_put( &b, &a, obj[no[BONE_FOREARM2]] ) ;
	b.x = -m->axis.x.x ;
	b.y = -m->axis.x.y ;
	b.z = -m->axis.x.z ;
	shadow_joint_put( &a, &b, obj[no[BONE_HAND2]] ) ;
	pos( PLACE( &bone[BONE_ARM] ), &a ) ;
	pos( PLACE( &bone[BONE_FOREARM] ), &b ) ;
	shadow_limb_put( &a, &b, obj[no[BONE_ARM]] ) ;
	m = &bone[BONE_HAND] ;
	pos( PLACE( m ), &a ) ;
	shadow_limb_put( &b, &a, obj[no[BONE_FOREARM]] ) ;
	b.x = m->axis.x.x ;
	b.y = m->axis.x.y ;
	b.z = m->axis.x.z ;
	shadow_joint_put( &a, &b, obj[no[BONE_HAND]] ) ;
	pos( PLACE( &bone[BONE_THIGH2] ), &a ) ;
	pos( PLACE( &bone[BONE_SHIN2] ), &b ) ;
	shadow_limb_put( &a, &b, obj[no[BONE_THIGH2]] ) ;
	m = &bone[BONE_FOOT2] ;
	pos( PLACE( m ), &a ) ;
	shadow_limb_put( &b, &a, obj[no[BONE_SHIN2]] ) ;
	b.x = m->axis.z.x ;
	b.y = m->axis.z.y ;
	b.z = m->axis.z.z ;
	shadow_joint_put( &a, &b, obj[no[BONE_FOOT2]] ) ;
	pos( PLACE( &bone[BONE_THIGH] ), &a ) ;
	pos( PLACE( &bone[BONE_SHIN] ), &b ) ;
	shadow_limb_put( &a, &b, obj[no[BONE_THIGH]] ) ;
	pos( PLACE( &bone[BONE_FOOT] ), &a ) ;
	shadow_limb_put( &b, &a, obj[no[BONE_SHIN]] ) ;
	b.x = -bone[BONE_FOOT].axis.z.x ;
	b.y = -bone[BONE_FOOT].axis.z.y ;
	b.z = -bone[BONE_FOOT].axis.z.z ;
	shadow_joint_put( &a, &b, obj[no[BONE_FOOT]] ) ;
}

/* where the shadow of a point falls, on the level the waist's does */
void shadow_pos( VECTOR *pos, VECTOR *out )
{
	Float h ;

	h = pos->y - body_y ;
	out->x = pos->x - light_dir.x * h ;
	out->z = pos->z - light_dir.z * h ;
	out->y = shadow_y ;
}

/* where the shadow of a point falls on the floor under it */
void shadow_pos_floor( VECTOR *pos, VECTOR *out )
{
	Float h ;

	h = pos->y - body_y ;
	out->x = pos->x - light_dir.x * h ;
	out->z = pos->z - light_dir.z * h ;
	out->y = floor_y_near( out->x, out->z ) + FLOOR_UP ;
}

/* where the shadow of a point falls up the wall it meets. Not used */
void shadow_pos_wall( VECTOR *pos, VECTOR *out )
{
	Float h, d ;
	Float dx, dz, len ;
	Sint32 n, ang ;

	h = pos->y - body_y ;
	out->x = pos->x - light_dir.x * h ;
	out->z = pos->z - light_dir.z * h ;
	out->y = shadow_y ;
	dx = pos->x - out->x ;
	dz = pos->z - out->z ;
	len = _builtin_sqrtf( dx * dx + dz * dz ) ;
	if( len > 0.0f ) {
		n = stage_hit( &ang, &d, out->x, out->z ) ;
		if( STG_HIT_CK( n ) ) {
			d = d / len ;
			out->y = shadow_y + d * h ;
			out->x = out->x + dx * d ;
			out->z = out->z + dz * d ;
		}
	}
}

/* the shadow of a joint: at pos, lying the way dir falls */
void shadow_joint_put( VECTOR *pos, VECTOR *dir, Sint32 *obj )
{
	Float x, z, len ;

	z = dir->y ;
	x = dir->x - light_dir.x * z ;
	z = dir->z - light_dir.z * z ;
	shadow_mtx.axis.pos.x = pos->x ;
	shadow_mtx.axis.y.x = x ;
	shadow_mtx.axis.x.z = x ;
	shadow_mtx.axis.pos.z = pos->z ;
	shadow_mtx.axis.y.z = z ;
	shadow_mtx.axis.x.x = -z ;
	shadow_mtx.axis.pos.y = pos->y ;
	shadow_mtx.axis.y.y = 0.0f ;
	len = nlUnitVector( &shadow_mtx.vec.x ) ;
	if( len > 1.0f ) nlSetScaleFactor( len ) ;
	mtx_load_d( &view_mtx ) ;
	mtx_mul_d( &shadow_mtx ) ;
	nlObjPutMvClosedVolume( obj ) ;
}

/* the shadow of a limb, from a to b */
void shadow_limb_put( VECTOR *a, VECTOR *b, Sint32 *obj )
{
	Float len, v ;

	v = a->x ;
	shadow_mtx.axis.pos.x = v ;
	v = b->x - v ;
	shadow_mtx.axis.y.x = v ;
	shadow_mtx.axis.x.z = v ;
	v = a->z ;
	shadow_mtx.axis.pos.z = v ;
	v = b->z - v ;
	shadow_mtx.axis.y.z = v ;
	shadow_mtx.axis.x.x = -v ;
	v = a->y ;
	shadow_mtx.axis.pos.y = v ;
	v = b->y - v ;
	shadow_mtx.axis.y.y = v ;
	len = nlUnitVector( &shadow_mtx.vec.x ) ;
	if( len > 1.0f ) nlSetScaleFactor( len ) ;
	mtx_load_d( &view_mtx ) ;
	mtx_mul_d( &shadow_mtx ) ;
	nlObjPutMvClosedVolume( obj ) ;
}
