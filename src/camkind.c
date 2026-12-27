/* The kinds of camera: how each one follows the players. camera_kind runs the one a camera has. */

#include "types.h"
#include "sega.h"
#include "gamenow.h"
#include "stg_id.h"
#include "player.h"
#include "matrix.h"
#include "hitmap.h"
#include "partner.h"
#include "plpos.h"
#include "plmain.h"
#include "command.h"
#include "chr_id.h"
#include "model.h"
#include "motion.h"
#include "pllook.h"
#include "camwork.h"
#include "replay.h"
#include "line.h"
#include "key.h"
#include "stg.h"
#include "judge.h"
#include "movedata.h"
#include "tagmove.h"
#include "throwmove.h"
#include "stgnow.h"
#include "angle.h"

#define ABS( x )	( ( x ) < 0 ? -( x ) : ( x ) )

/* x squared, and x or 0 if it is below; t is a local to hold x */
#define SQ( t, x )		( ( ( t ) = ( x ) ) * ( t ) )
#define OVER_0( t, x )	( ( ( t ) = ( x ) ) > 0 ? ( t ) : 0 )

/* between a path's point and the next, by the time left */
#define PATH_MIX( a, b )	( ( ( a ) - ( b ) ) * ( w->time - 1 ) / *w->now.time + ( b ) )

/* how far out to the side a clip looks for a wall */
#define CLIP_SIDE_DIST	3.7F

/* a wall the camera doesn't pass through */
#define CAM_WALL_CK( k )	( ( ( k ) >= HIT_WALL && !HIT_LOW_CK( k ) ) ? 1 : 0 )

/* a clip's player 2 is the one the camera is on, 3 the other */
#define TRACK_PL( pl ) { \
	if( pl > CW_2P ) { \
		if( pl == CW_PL ) pl = ( t->cam->clip.pl == 0 ) ? 0 : 1 ; \
		else pl = ( t->cam->clip.pl == 0 ) ? 1 : 0 ; \
	} \
}

/* moves a point by its track, from the space the track is in */
#define TRACK_MAIN( t ) { \
	t->now.x = t->val->x ; \
	t->now.y = t->val->y ; \
	t->now.z = t->val->z ; \
	moved = track_run( t ) ; \
	if( moved ) { \
		if( w->flip == 1 ) t->now.x = 0.0F - t->now.x ; \
		nlPushMatrix( NULL ) ; \
		if( t->mtx != NULL ) mtx_load( t->mtx ) ; \
		else nlUnitMatrix() ; \
		vec_calc( &t->now, t->val ) ; \
		nlPopMatrix( 1 ) ; \
	} \
}

/* sets ok if the camera's place is off the walls, with no line of the stage before a player */
#define VIEW_CLEAR_CK( ok ) { \
	if( dist > 1.25F ) { \
		a.x = to->pos.x ; \
		a.z = to->pos.z ; \
		clear = 1 ; \
		for( i = 0 ; i < PL_MAX ; i++ ) { \
			b.x = pl_info[i].x ; \
			b.z = pl_info[i].z ; \
			off = stg_line_ck( &a, &b, STG_NOW ) ; \
			clear = ( clear && off ) ; \
		} \
		if( clear ) ok = 1 ; \
	} \
}

/* CK_SCRIPT's instructions (CAM_OP); _R takes a register for the number */
#define CS_SET		0		/* one of the work's own (CSS_) */
#define CS_VAL		1		/* a value: number b.no is the word's */
#define CS_VAL_R	2		/* or a register's */
#define CS_MOVE		3		/* goes to one: it and the frames in the next two words, */
#define CS_MOVE_R	4		/* the one a register, */
#define CS_MOVE_T	5		/* the other, */
#define CS_MOVE_RT	6		/* or both */
#define CS_JUMP		7		/* to another program */
#define CS_JUMP_R	8
#define CS_WAIT		9		/* for so many frames */
#define CS_WAIT_R	10
#define CS_LET		11		/* a register is a number, */
#define CS_RAND		12		/* any number, */
#define CS_ADD		13		/* another and a number, or */
#define CS_ADD_R	14		/* another and a third */
#define CS_SUB		15
#define CS_SUB_R	16
#define CS_MOD		17
#define CS_MOD_R	18
#define CS_MUL		19
#define CS_MUL_R	20
#define CS_DIV		21
#define CS_DIV_R	22
#define CS_TIME		23		/* the time it was given */
#define CS_GET		24		/* one of the values as it is */
#define CS_SHIFT	25		/* looks off the middle */
#define CS_SHIFT_R	26
#define CS_FLIP		27		/* left and right as the player stands */
#define CS_SIDE		28		/* side_set */

/* what CS_SET sets */
#define CSS_CUT		0
#define CSS_LEFT	1		/* the time left */
#define CSS_UNK_2	2		/* unk_40 */

/* a value's number */
#define CSV_X		0		/* the angles */
#define CSV_Y		1
#define CSV_DIST	2		/* thousandths */
#define CSV_HIGH	3		/* look_high, the same */

/* and how a value goes to its end: evenly, slow at first or slow at last */
#define CSM_STAY	0
#define CSM_EVEN	1
#define CSM_IN		2
#define CSM_OUT		3

/* a clip, or a track, by its number */
#define CLIP_GET( cam, no )			cam_clip.clip.list[no]
#define CLIP_LOOK_GET( cam, no )	cam_clip.look.list[no]
#define CLIP_POS_GET( cam, no )		cam_clip.pos.list[no]
#define CLIP_ROLL_GET( cam, no )	cam_clip.roll.list[no]
#define CLIP_FOV_GET( cam, no )		cam_clip.fov.list[no]

extern Sint32 len_xyz( Float x0, Float y0, Float z0, Float x1, Float y1, Float z1 ) ;	/* wrong: it gives a Float (camera.c) */

static void middle_main( CAMERA *cam ) ;
static void fight_main( CAMERA *cam ) ;
static Sint32 fight_view_set( CAMERA *cam, VECTOR *a, VECTOR *b ) ;
static void fight_to_set( CAMERA *cam ) ;
static Sint32 fight_ang_get( CAMERA *cam, Sint32 ang, Sint32 turn, Uint8 side ) ;
static void fight_div_set( CAMERA *cam ) ;
static Float fight_dist_get( VECTOR *a, VECTOR *b, Float dist, Float fov, Sint32 turn ) ;
static void demo_main( CAMERA *cam ) ;
static void place_main( CAMERA *cam ) ;
static void loser_main( CAMERA *cam ) ;
static void script_main( CAMERA *cam ) ;
static void path_main( CAMERA *cam ) ;
static void stay_main( CAMERA *cam ) ;
static void pl_floor_main( CAMERA *cam ) ;
static void pl_watch_main( CAMERA *cam ) ;
static void pl_up_main( CAMERA *cam ) ;
static void pl_head_main( CAMERA *cam ) ;
static void pl_chest_main( CAMERA *cam ) ;
static void side_main( CAMERA *cam ) ;
static void turn_main( CAMERA *cam ) ;

/* CK_NEAR: the places round the player, in the order they are tried */
#define NEAR_ROUND_MAX	7
static CAM_ROUND near_round[NEAR_ROUND_MAX] = {
	{ -DEG( 30 ), 3.0F },
	{ -DEG( 60 ), 3.0F },
	{ 0, 3.5F },
	{ DEG( 30 ), 5.0F },
	{ DEG( 60 ), 7.0F },
	{ -DEG( 80 ), 3.0F },
	{ -DEG( 120 ), 3.0F }
} ;

static void near_main( CAMERA *cam ) ;
static void opp_main( CAMERA *cam ) ;
static void edge_main( CAMERA *cam ) ;
static void edge_church_main( CAMERA *cam ) ;
static void edge_opera_main( CAMERA *cam ) ;
static void edge_hills_main( CAMERA *cam ) ;
static void edge_cave_main( CAMERA *cam ) ;
static void edge_water_main( CAMERA *cam ) ;
static void edge_spiral_main( CAMERA *cam ) ;
static void edge_valley_main( CAMERA *cam ) ;
static void round_main( CAMERA *cam ) ;
static void hit_view_main( CAMERA *cam ) ;
static void replay_view_main( CAMERA *cam ) ;
static void win_round_main( CAMERA *cam ) ;
static void win_view_main( CAMERA *cam ) ;
static void win_key_main( CAMERA *cam ) ;
static void view_pos_set( CAMERA *cam ) ;
static void pushed_view_set( CAMERA *cam ) ;
static void clip_main( CAMERA *cam ) ;
static Sint32 clip_mtx_set( CAMERA *cam ) ;
static void clip_origin( CAMERA *cam ) ;
static void clip_place( CAMERA *cam ) ;
static void clip_turn( CAMERA *cam ) ;
static void clip_turn_at( CAMERA *cam ) ;
static void clip_pl( CAMERA *cam ) ;
static void clip_flip( CAMERA *cam ) ;
static void clip_who( CAMERA *cam ) ;
static void clip_nop( CAMERA *cam ) ;
static void clip_cut( CAMERA *cam ) ;
static void clip_keep( CAMERA *cam ) ;
static void clip_jump( CAMERA *cam ) ;
static void clip_jump_if( CAMERA *cam ) ;
static void clip_track( CAMERA *cam ) ;
static void clip_track_at( CAMERA *cam ) ;
static void clip_wait( CAMERA *cam ) ;
static void clip_track_main( CAMERA *cam ) ;
static Sint32 track_run( CAM_TRACK *t ) ;
static void track_none( CAM_TRACK *t ) ;
static void track_still( CAM_TRACK *t ) ;
static void track_line( CAM_TRACK *t ) ;
static void track_curve( CAM_TRACK *t ) ;
static void track_bone( CAM_TRACK *t ) ;
static void track_line_on( CAM_TRACK *t ) ;
static void track_curve_on( CAM_TRACK *t ) ;
static void track_mtx( CAM_TRACK *t ) ;
static void track_wait( CAM_TRACK *t ) ;
static Sint32 track_val_run( CAM_TRACK_VAL *t ) ;
static void track_val_none( CAM_TRACK_VAL *t ) ;
static void track_val_still( CAM_TRACK_VAL *t ) ;
static void track_val_line( CAM_TRACK_VAL *t ) ;
static void track_val_curve( CAM_TRACK_VAL *t ) ;
static void track_val_bone( CAM_TRACK_VAL *t ) ;
static void track_val_line_on( CAM_TRACK_VAL *t ) ;
static void track_val_curve_on( CAM_TRACK_VAL *t ) ;
static void track_val_mtx( CAM_TRACK_VAL *t ) ;
static void track_val_wait( CAM_TRACK_VAL *t ) ;
static Float track_ratio( Sint32 count, Sint32 time, Sint32 ease ) ;
static void track_line_get( CAM_TRACK *t, VECTOR *v, Float k ) ;
static void track_curve_get( CAM_TRACK *t, VECTOR *v, Float k ) ;
static void track_bezier_get( CAM_TRACK *t, VECTOR *v, Float k ) ;
static void track_val_line_get( CAM_TRACK_VAL *t, Float *v, Float k ) ;
#pragma inline( track_val_line_get )
static void track_val_curve_get( CAM_TRACK_VAL *t, Float *v, Float k ) ;

/* what does each instruction of a clip, */
static void ( *clip_op[] )( CAMERA *cam ) = {
	clip_origin,
	clip_place,
	clip_turn,
	clip_turn_at,
	clip_pl,
	clip_flip,
	clip_who,
	clip_nop,
	clip_cut,
	clip_keep,
	clip_jump,
	clip_jump_if,
	clip_track,
	clip_track_at,
	clip_wait
} ;

/* of its tracks, */
static void ( *track_op[] )( CAM_TRACK *t ) = {
	track_none,
	track_still,
	track_line,
	track_curve,
	track_bone,
	track_line_on,
	track_curve_on,
	track_mtx,
	track_wait
} ;

/* and of those of one value */
static void ( *track_val_op[] )( CAM_TRACK_VAL *t ) = {
	track_val_none,
	track_val_still,
	track_val_line,
	track_val_curve,
	track_val_bone,
	track_val_line_on,
	track_val_curve_on,
	track_val_mtx,
	track_val_wait
} ;

/* moves a camera as its kind does */
void camera_kind( CAMERA *cam )
{
	void ( *fight )( CAMERA *cam ) ;
	Sint16 pushed ;

	if( conte_on && conte_fight ) {
		fight = demo_main ;
		if( STG_NOW == STG_BLUE_CAVE ) fight = fight_main ;
	}
	else if( game_state == GS_ATTRACT ) fight = demo_main ;
	else fight = fight_main ;
	pushed = ( wall_pushed[0] || wall_pushed[1] ) ;
	pushed = ( pushed && !cam->pushed ) ;
	if( pushed && cam->kind_old == CK_FIGHT ) pushed_view_set( cam ) ;
	switch( cam->kind_now ) {
	case CK_MIDDLE :
		middle_main( cam ) ;
		break ;
	case CK_FIGHT :
		fight( cam ) ;
		break ;
	case CK_SIDE :
		side_main( cam ) ;
		break ;
	case CK_STAY :
		stay_main( cam ) ;
		break ;
	case CK_PL_FLOOR :
		pl_floor_main( cam ) ;
		break ;
	case CK_PL_HEAD :
		pl_head_main( cam ) ;
		break ;
	case CK_PL_CHEST :
		pl_chest_main( cam ) ;
		break ;
	case CK_PL_UP :
		pl_up_main( cam ) ;
		break ;
	case CK_PL_WATCH :
		pl_watch_main( cam ) ;
		break ;
	case CK_PLACE :
		place_main( cam ) ;
		break ;
	case CK_TURN :
		turn_main( cam ) ;
		break ;
	case CK_NEAR :
		near_main( cam ) ;
		break ;
	case CK_OPP :
		opp_main( cam ) ;
		break ;
	case CK_EDGE :
		edge_main( cam ) ;
		break ;
	case CK_ROUND :
		round_main( cam ) ;
		break ;
	case CK_HIT :
		hit_view_main( cam ) ;
		break ;
	case CK_REPLAY :
		replay_view_main( cam ) ;
		break ;
	case CK_WIN :
		win_round_main( cam ) ;
		break ;
	case CK_WIN_VIEW :
		win_view_main( cam ) ;
		break ;
	case CK_WIN_KEY :
		win_key_main( cam ) ;
		break ;
	case CK_LOSER :
		loser_main( cam ) ;
		break ;
	case CK_SCRIPT :
		script_main( cam ) ;
		break ;
	case CK_CLIP :
		clip_main( cam ) ;
		break ;
	case CK_PATH :
		path_main( cam ) ;
		break ;
	default :
		middle_main( cam ) ;
		break ;
	}
	cam->start = 0 ;
	cam->reset = 0 ;
}

/* the middle of the stage, from the front; then the fight's */
static void middle_main( CAMERA *cam )
{
	cam->now.look.x = 0.0F ;
	cam->now.look.y = CAM_HIGH + 1.0F ;
	cam->now.look.z = 0.0F ;
	cam->now.ang.x = 0 ;
	cam->now.ang.y = 0 ;
	cam->now.ang.z = 0 ;
	cam->now.ang.dist = cam->dist_to ;
	cam->to.look.x = 0.0F ;
	cam->to.look.y = CAM_HIGH + 1.0F ;
	cam->to.look.z = 0.0F ;
	cam->to.ang.x = 0 ;
	cam->to.ang.y = 0 ;
	cam->to.ang.z = 0 ;
	cam->to.ang.dist = cam->dist_to ;
	cam->now_calc = VIEW_POS ;
	cam->to_calc = VIEW_POS ;
	cam->kind = CK_FIGHT ;
}

/* follows the fight from the side, and leans to one player while it is sent along a wall */
static void fight_main( CAMERA *cam )
{
	PL_INFO *info ;
	Sint16 down[PL_MAX] ;
	Sint32 i ;
	Float x, z ;

	if( cam->start ) {
		cam->kind_ck = 1 ;
		cam->to_calc = VIEW_ANG ;
		cam->now_calc = VIEW_ANG ;
		cam->side_set = 1 ;
		cam->step_on = 1 ;
		cam->lift_on = 0 ;
		if( cam->wall_ck ) {
			cam->now.pos.x = cam->disp.pos.x ;
			cam->now.pos.z = cam->disp.pos.z ;
		}
		cam->near_ck = 1 ;
		cam->near = 0 ;
		cam->floor_ck = 1 ;
		cam->wall_ck = 0 ;
		cam->look_ck = 0 ;
		cam->shake_on = 1 ;
		cam->turn = 0 ;
		cam->unk_22A = 0 ;
		if( game_state == GS_ATTRACT ) {
			cam->wall_ck = 1 ;
			if( cam->kind_old == CK_CLIP ) cam->cut = 1 ;
			if( conte_on ) cam->near_ck = 0 ;
		}
		cam->lean = 0.0F ;
	}
	else cam->cut = 0 ;
	cam->to.ang.y = cam->now.ang.y ;
	fight_to_set( cam ) ;
	fight_div_set( cam ) ;
	for( i = 0 ; i < PL_MAX ; i++ ) {
		info = &pl_info[i] ;
		if( info->disp == 0 ) {
			down[i] = 0 ;
			continue ;
		}
		down[i] = ACT_HIT_CK( info->act ) ;
		if( !down[i] ) continue ;
		down[i] = ( info->move == MOVE_WALL_SIDE || info->move == MOVE_WALL_SIDE_BACK ||
			info->move == MOVE_WALL_SIDE2 || info->move == MOVE_WALL_SIDE2_BACK ) ;
	}
	if( down[0] ) cam->lean -= 0.02F ;
	if( down[1] ) cam->lean += 0.02F ;
	if( !down[0] && !down[1] ) {
		if( cam->lean > 0.01F ) cam->lean -= 0.01F ;
		else if( -0.01F > cam->lean ) cam->lean += 0.01F ;
		else cam->lean = 0.0F ;
	}
	cam->lean = MIN( cam->lean, 0.1F ) ;
	cam->lean = MAX( cam->lean, -0.1F ) ;
	x = pl_info[1].x - pl_info[0].x ;
	z = pl_info[1].z - pl_info[0].z ;
	cam->to.look.x += x * cam->lean ;
	cam->to.look.z += z * cam->lean ;
}

/* the view of two players from the side, turned round them by cam->turn */
static Sint32 fight_view_set( CAMERA *cam, VECTOR *a, VECTOR *b )
{
	VECTOR p0, p1, d ;
	Float t[2] ;
	Float *p ;
	CAM_VIEW *to = &cam->to ;
	Float dist = cam->dist_to ;
	Sint32 keep, side, turn, ang, i, half ;
	Float fov, d2, w, neg, wide, h, k ;

	keep = ( cam->work->pl[0].line_keep || cam->work->pl[1].line_keep ) ;
	side = keep ? cam->side_far : cam->side ;
	fov = cam->now.fov ;
	turn = cam->turn ;
	to->look.x = ( a->x + b->x ) * 0.5F ;
	to->look.z = ( a->z + b->z ) * 0.5F ;
	ang = fight_ang_get( cam, to->ang.y, turn, side ) ;
	p0.x = a->x ;
	p0.z = a->z ;
	p1.x = b->x ;
	p1.z = b->z ;
	p0.y = a->y ;
	p1.y = b->y ;
	dist = fight_dist_get( &p0, &p1, dist, fov, turn ) ;
	if( game_state == GS_ATTRACT && conte_on ) {
		dist *= 0.97F ;
		if( STG_NOW == STG_SPIRAL ) dist *= 0.875F ;
		if( STG_NOW == STG_DRAGON_HILLS && stg_part != 0 ) dist *= 0.875F ;
	}
	to->pos.x = to->look.x + fsca_sin( ang ) * dist ;
	to->pos.z = to->look.z + fsca_cos( ang ) * dist ;
	if( turn ) {
		d2 = pl_dist ;
		if( ( Uint16 )( ( ABS( turn ) - 0x2000 ) % 0x8000 ) >= 0x4000 ) {
			d2 *= fsca_sin( turn ) ;
			w = d2 * 0.5F ;
			h = pl_dist * fsca_cos( turn ) * 0.5F ;
		}
		else {
			d2 *= fsca_cos( turn ) ;
			w = d2 * 0.5F ;
			h = pl_dist * fsca_sin( turn ) * 0.5F ;
		}
		neg = -w ;
		half = fov * 0.5F ;
		for( p = t, i = 2 ; i > 0 ; i-- ) {
			*p = ( ( i ? w : neg ) + dist ) * nlTan( half ) ;		/* Tecmo's slip: i is never 0 here, so neg isn't used */
			*p = ( 0.0F != *p ) ? h / *p : h ;
			p++ ;
		}
		wide = ( 0.0F > w ) ? 0.0F - w : w ;
		k = ( t[0] + t[1] ) * 0.5F / t[0] * wide ;
		k *= 0.25F ;
		if( turn > 0 ) {
			to->look.x += fsca_cos( ang ) * k ;
			to->look.z -= k * fsca_sin( ang ) ;
			to->pos.x += fsca_cos( ang ) * k ;
			to->pos.z -= k * fsca_sin( ang ) ;
		}
		else {
			to->look.x -= k * fsca_cos( ang ) ;
			to->look.z += fsca_sin( ang ) * k ;
			to->pos.x -= k * fsca_cos( ang ) ;
			to->pos.z += fsca_sin( ang ) * k ;
		}
	}
	to->ang.y = ang ;
	d.x = b->x - a->x ;
	d.z = b->z - a->z ;
	to->look.x += d.x * cam->look_shift ;
	to->look.z += d.z * cam->look_shift ;
	return 1 ;
}

/* where CK_FIGHT goes: the side view, turned round the players until neither a wall nor a line of
   the stage is in its way */
static void fight_to_set( CAMERA *cam )
{
	Float side_dist[2] ;
	VECTOR old_pos, old_look ;
	VECTOR p0, p1 ;
	POINT_XZ a, b ;
	Sint32 ang ;
	Float dist, far, y, h, h2 ;
	CAM_VIEW *to = &cam->to ;
	VECTOR *p ;
	PL_INFO *info ;
	Uint8 *side ;
	Sint32 i, turn, add, wall, near ;
	Uint8 keep, turned, combo, hit, off, clear, way, open, up, done ;

	for( i = 0 ; i < PL_MAX ; i++ ) {
		p = ( i == 0 ) ? &p0 : &p1 ;
		if( cam->work->pl[i].tag ) {
			p->x = cam->work->pl[i].pos.x ;
			p->z = cam->work->pl[i].pos.z ;
		}
		else {
			p->x = pl_info[i].x ;
			p->z = pl_info[i].z ;
		}
	}
	keep = ( cam->work->pl[0].line_keep || cam->work->pl[1].line_keep ) ;
	p0.y = bone_move[0][0][0].y ;
	p1.y = bone_move[1][0][0].y ;
	side = keep ? &cam->side_far : &cam->side ;
	turn = cam->turn ;
	add = 0 ;
	turned = 0 ;
	to->fov = CAM_FOV ;
	to->roll = 0.0F ;
	combo = ( cam->work->old[0].combo_on && cam->work->old[0].combo >= 2 && !pl_info[0].combo_on ) ;
	combo = ( combo || ( cam->work->old[1].combo_on && cam->work->old[1].combo >= 2 && !pl_info[1].combo_on ) ) ;
	if( ABS( turn ) > 0x2000 ) {
		hit = 0 ;
		turn = cam->turn ;
		*side = ( *side == 0 ) ? 1 : 0 ;
		cam->turn = 0 ;
		fight_view_set( cam, &p0, &p1 ) ;
		wall = wall_near_xz( &ang, &dist, to->pos.x, to->pos.z ) ;
		if( !( wall < HIT_WALL || hit != 0 ) ) {
			VIEW_CLEAR_CK( hit ) ;
			if( !hit ) {
				cam->turn = 0x2000 ;
				fight_view_set( cam, &p0, &p1 ) ;
				wall_near_xz( &ang, &dist, to->pos.x, to->pos.z ) ;
				VIEW_CLEAR_CK( hit ) ;
			}
			if( !hit ) {
				cam->turn = -0x2000 ;
				fight_view_set( cam, &p0, &p1 ) ;
				wall_near_xz( &ang, &dist, to->pos.x, to->pos.z ) ;
				VIEW_CLEAR_CK( hit ) ;
			}
		}
		else hit = 1 ;
		cam->turn = turn ;
		*side = ( *side == 0 ) ? 1 : 0 ;
		if( hit ) {
			cam->turn = 0 ;
			turn = 0 ;
			cam->cut = 1 ;
			*side = !*side ? 1 : 0 ;
			cam->log[cam->log_no] = 1 ;
			cam->still = 0 ;
		}
	}
	fight_view_set( cam, &p0, &p1 ) ;
	wall = wall_near_xz( &ang, &dist, to->pos.x, to->pos.z ) ;
	far = dist ;
	if( !CAM_WALL_CK( wall ) || 1.25F < dist ) near = 0 ;
	else if( dist > 0.25F ) near = 1 ;		/* near either way */
	else near = 1 ;
	a.x = to->pos.x ;
	a.z = to->pos.z ;
	for( i = 0 ; i < PL_MAX ; i++ ) {
		b.x = pl_info[i].x ;
		b.z = pl_info[i].z ;
		clear = stg_line_ck( &a, &b, STG_NOW ) ;
		if( !clear ) near = 1 ;
	}
	if( near ) {
		done = 0 ;
		if( turn == 0 ) {
			cam->turn = 0x2000 ;
			fight_view_set( cam, &p0, &p1 ) ;
			wall_near_xz( &ang, &dist, to->pos.x, to->pos.z ) ;
			side_dist[0] = dist ;
			cam->turn = -0x2000 ;
			fight_view_set( cam, &p0, &p1 ) ;
			wall_near_xz( &ang, &dist, to->pos.x, to->pos.z ) ;
			side_dist[1] = dist ;
			way = side_dist[0] > side_dist[1] ;
			up = way ;
			if( far > side_dist[0] && far > side_dist[1] ) done = 1 ;
			open = ( way ? side_dist[0] : side_dist[1] ) > 0.25F ;
		}
		else {
			way = turn > 0 ;
			cam->turn = way ? 0x2000 : -0x2000 ;
			fight_view_set( cam, &p0, &p1 ) ;
			wall_near_xz( &ang, &dist, to->pos.x, to->pos.z ) ;
			open = dist > 0.25F ;
			if( combo ) open = 0 ;
			side_dist[0] = dist ;
			cam->turn = 0 ;
			fight_view_set( cam, &p0, &p1 ) ;
			wall_near_xz( &ang, &dist, to->pos.x, to->pos.z ) ;
			side_dist[1] = dist ;
			up = side_dist[0] >= side_dist[1] ;
			up = way ? up : !up ;
		}
		if( side_dist[0] < 0.25F && side_dist[1] < 0.25F ) {
			cam->turn = way ? DEG( 60 ) : -DEG( 60 ) ;
			open = 0 ;
			turned = 1 ;
			fight_view_set( cam, &p0, &p1 ) ;
			done = 1 ;
		}
		dist = -1.25F ;
		clear = 1 ;
		while( 1.25F > dist || !clear ) {
			if( turned ) break ;
			add += up ? 0x88 : -0x88 ;
			cam->turn = turn + add ;
			fight_view_set( cam, &p0, &p1 ) ;
			wall_near_xz( &ang, &dist, to->pos.x, to->pos.z ) ;
			a.x = to->pos.x ;
			a.z = to->pos.z ;
			clear = 1 ;
			for( i = 0 ; i < PL_MAX ; i++ ) {
				b.x = pl_info[i].x ;
				b.z = pl_info[i].z ;
				clear = stg_line_ck( &a, &b, STG_NOW ) ;
				if( !clear ) break ;
			}
			if( !clear ) {
				if( ABS( cam->turn ) > 0x2000 ) done = 1 ;
			}
			if( open && clear && 4.0F > pl_dist ) {
				if( ABS( cam->turn ) > 0x2000 ) {
					cam->turn = way ? 0x2000 : -0x2000 ;
					fight_view_set( cam, &p0, &p1 ) ;
					done = 1 ;
				}
			}
			if( ABS( cam->turn ) > 0x2000 ) done = 1 ;
			if( way ? cam->turn < 0 : cam->turn > 0 ) {
				cam->turn = 0 ;
				fight_view_set( cam, &p0, &p1 ) ;
				done = 1 ;
			}
			if( done ) break ;
		}
	}
	else if( turn ) {
		/* back towards the plain side view, unless a wall would be within 1.5 of it */
		if( turn > 0 ) {
			cam->turn = turn - 0x88 ;
			if( cam->turn < 0 ) cam->turn = 0 ;
		}
		else {
			cam->turn = turn + 0x88 ;
			if( cam->turn > 0 ) cam->turn = 0 ;
		}
		fight_view_set( cam, &p0, &p1 ) ;
		wall_near_xz( &ang, &dist, to->pos.x, to->pos.z ) ;
		if( 1.5F > dist ) cam->turn = turn ;
		if( turn == cam->turn ) fight_view_set( cam, &p0, &p1 ) ;
	}
	p = &to->look ;
	y = floor_y( p->x, p->z ) ;
	h = ( bone_pos[0][BONE_WAIST][VEC_Y] > bone_pos[1][BONE_WAIST][VEC_Y] ) ? bone_pos[0][BONE_WAIST][VEC_Y] : bone_pos[1][BONE_WAIST][VEC_Y] ;
	h = ( h > y + 1.8F ) ? h - y - 1.8F : 0 ;
	h *= 0.6F ;
	h += y ;
	h += CAM_HIGH ;
	to->look.y = h ;
	p = &to->pos ;
	h2 = floor_y( p->x, p->z ) ;
	h = MAX( h2, y ) ;
	to->pos.y = h + CAM_HIGH ;
	to->pos.y += stg_ground_y() ;
}

/* the angle a side view is from: along the line between the players or against it, by the side */
static Sint32 fight_ang_get( CAMERA *cam, Sint32 ang, Sint32 turn, Uint8 side )
{
	Sint32 keep, line, ret ;

	keep = ( cam->work->pl[0].line_keep || cam->work->pl[1].line_keep ) ;
	line = keep ? cam->work->line : view_ang ;
	if( !( 0.45F > pl_dist ) || keep ) {
		if( !side ) ret = ( Uint16 )line + turn ;
		else ret = ( Uint16 )( line + 0x8000 ) + turn ;
	}
	else ret = ang ;
	return ret ;
}

/* how fast CK_FIGHT follows */
static void fight_div_set( CAMERA *cam )
{
	CAM_VIEW *now = &cam->now ;
	CAM_VIEW *to = &cam->to ;
	CAM_VIEW *div = &cam->div ;
	Float len_to, len_now, len, y, val, goal ;
	Sint32 ck, ang, ang2, off ;

	len_to = len_xz( to->look.x, to->look.z, to->pos.x, to->pos.z ) ;
	len_now = len_xz( now->look.x, now->look.z, now->pos.x, now->pos.z ) ;
	len = len_xz( to->pos.x, to->pos.z, now->pos.x, now->pos.z ) ;
	ck = ( ABS( len_to - len_now ) > 0.5F ) ;
	ck |= ( cam->dist_to > len_now ) ;
	ck |= ( len > 2.6F ) ;
	if( ck ) goal = 24.0F ;
	else goal = 48.0F ;
	ang = ANG_DEG( ( Uint16 )view_ang ) ;
	ang2 = ANG_DEG( ( Uint16 )cam->now.ang.y ) ;
	ang = abs( ang - ang2 ) ;
	ang %= 180 ;
	off = abs( ang - 90 ) ;
	if( off < 50 ) goal = 8.0F ;
	if( cam->turn_fast ) goal = 48.0F ;
	if( 0.0F != cam->lean ) goal = 8.0F ;
	val = div->pos.x ;
	ease_to( &val, goal, 0.0F, 12.0F, 8.0F ) ;
	div->pos.x = div->pos.z = val ;
	div->pos.y = 24.0F ;
	div->look.x = div->look.z = 4.0F ;
	div->ang.x = 16 ;
	div->ang.y = 16 ;
	div->ang.z = 16 ;
	div->ang.dist = 4.0F ;
	div->fov = 16.0F ;
	div->roll = 16.0F ;
	y = floor_y( to->look.x, to->look.z ) ;
	goal = ( to->look.y - y - CAM_HIGH > 0.2F ) ? 4.0F : 16.0F ;
	val = div->look.y ;
	ease_to( &val, goal, 0.0F, 12.0F, 8.0F ) ;
	div->look.y = val ;
}

/* how far off two players a side view of them is taken from, to have both in it */
static Float fight_dist_get( VECTOR *a, VECTOR *b, Float dist, Float fov, Sint32 turn )
{
	VECTOR mid ;
	Float len, c, c2, w, wide, y, v ;

	mid.x = ( a->x + b->x ) * 0.5F ;
	mid.z = ( a->z + b->z ) * 0.5F ;
	len = len_xz( a->x, a->z, b->x, b->z ) ;
	c = fsca_cos( turn ) ;
	c2 = fsca_cos( 0x2000 ) ;
	w = MAX( c, c2 ) * len ;
	w += 0.75F ;
	w *= 0.47F ;
	wide = w / nlTan( ( Sint32 )( fov * DEG_F( 0.5F ) ) ) ;
	y = ( a->y > b->y ) ? a->y : b->y ;
	y -= floor_y( mid.x, mid.z ) ;
	if( y > 1.8F ) v = y - 1.8F ;
	else v = 0.0F ;
	v *= 2.0F ;
	v += 1.8F ;
	if( wide > v ) v = wide ;
	if( dist > v ) v = dist ;
	if( v > 12.0F ) v = 12.0F ;
	return v ;
}

/* CK_FIGHT in the attract mode and in a scene: the side view, turning slowly round the players */
static void demo_main( CAMERA *cam )
{
	VECTOR p0, p1 ;
	CAM_VIEW *to = &cam->to ;
	CAM_VIEW *div = &cam->div ;
	Sint32 ang, i, wall ;
	Float dist, y, h, h2 ;

	p0.x = pl_info[0].x ;
	p0.z = pl_info[0].z ;
	p0.y = BONE_MOVE_VEC[0][BONE_CHEST][0].y ;
	p1.x = pl_info[1].x ;
	p1.z = pl_info[1].z ;
	p1.y = BONE_MOVE_VEC[1][BONE_CHEST][0].y ;
	if( cam->start ) {
		cam->kind_ck = 1 ;
		cam->to_calc = VIEW_ANG ;
		cam->now_calc = VIEW_ANG ;
		cam->side_set = 1 ;
		cam->step_on = 1 ;
		cam->lift_on = 0 ;
		cam->near_ck = 1 ;
		cam->near = 0 ;
		cam->floor_ck = 1 ;
		cam->wall_ck = 0 ;
		cam->look_ck = 0 ;
		cam->shake_on = 1 ;
		cam->unk_22A = 0 ;
		cam->cut = 1 ;
		cam->turn = 0x2000 ;
		if( STG_NOW == STG_OPERA ) {
			cam->cut = 0 ;
			cam->side = 1 ;
			cam->turn -= 0x4000 ;
			cam->turn -= 0x1000 ;
		}
		if( conte_on ) {
			if( STG_NOW == STG_DRAGON_HILLS ) {
				if( stg_part == 0 ) {
					cam->side = 1 ;
					cam->turn -= 0x4000 ;
				}
				else {
					cam->cut = 0 ;
					cam->turn += DEG( 140 ) ;
				}
			}
		}
	}
	else cam->cut = 0 ;
	/* the turn of a frame; some stages turn slower, or the other way */
	cam->turn += 0x48 ;
	if( STG_NOW == STG_WHITE_STORM ) cam->turn -= 0xDA ;
	if( STG_NOW == STG_DANGER_ZONE2 ) cam->turn -= 0x24 ;
	if( STG_NOW == STG_OPERA ) cam->turn -= 0x12 ;
	if( STG_NOW == STG_SPIRAL ) cam->turn -= 0x6D ;
	if( STG_NOW == STG_DRAGON_HILLS ) {
		if( stg_part ) cam->turn -= 0x91 ;
	}
	to->fov = CAM_FOV ;
	to->roll = 0.0F ;
	fight_view_set( cam, &p0, &p1 ) ;
	wall = wall_near_xz( &ang, &dist, to->pos.x, to->pos.z ) ;
	if( CAM_WALL_CK( wall ) ) {
		if( 0.5F > dist ) {
			for( i = 0 ; i < 4 ; i++ ) {
				cam->turn += 0x2000 ;
				fight_view_set( cam, &p0, &p1 ) ;
				wall_near_xz( &ang, &dist, to->pos.x, to->pos.z ) ;
				if( dist > 0.5F ) break ;
			}
		}
	}
	y = floor_y( to->look.x, to->look.z ) ;
	h = BONE_POS_VEC[0][BONE_WAIST].y ;
	h2 = BONE_POS_VEC[1][BONE_WAIST].y ;
	h = MAX( h2, h ) ;
	h = ( h > y + 1.8F ) ? h - y - 1.8F : 0 ;
	h *= 0.8F ;
	to->look.y = y + h + CAM_HIGH ;
	h = floor_y( to->pos.x, to->pos.z ) ;
	if( y > h ) h = y ;
	y = h + CAM_HIGH ;
	to->pos.y = y ;
	if( STG_NOW == STG_DANGER_ZONE2 ) to->pos.y -= 0.5F ;
	if( STG_NOW == STG_WHITE_STORM ) to->pos.y -= 0.75F ;
	if( STG_NOW == STG_FIREFLY ) to->pos.y += 1.0F ;
	if( STG_NOW == STG_DEATH_VALLEY && stg_part_now ) to->pos.y -= 0.75F ;
	if( STG_NOW == STG_SPIRAL ) to->pos.y -= 0.5F ;
	if( STG_NOW == STG_OPERA ) to->pos.y -= 0.5F ;
	if( STG_NOW == STG_OPERA2 ) to->pos.y -= 0.5F ;
	div->pos.x = div->pos.z = div->pos.y = 24.0F ;
	div->look.x = div->look.z = 4.0F ;
	div->look.y = 16.0F ;
	div->ang.x = 16 ;
	div->ang.y = 16 ;
	div->ang.z = 16 ;
	div->ang.dist = 4.0F ;
	div->fov = 16.0F ;
	div->roll = 16.0F ;
}

/* goes round to the side view that a move will leave the players in (cam_place), a little from
   below at first; then CK_FIGHT */
static void place_main( CAMERA *cam )
{
	VECTOR p0, p1, side0, side1, mid, d, right, left ;
	VECTOR pos[PL_MAX] ;
	Float off[2] ;
	Sint32 wall_ang ;
	CAM_VIEW *now = &cam->now ;
	CAM_VIEW *base = &cam->base ;
	CAM_VIEW *to = &cam->to ;
	CAM_VIEW *disp = &cam->disp ;
	PL_INFO *info, *pl0, *pl1 ;
	const CAM_PLACE *place ;
	VECTOR *near ;
	CAM_TIME *time = &cam->place_time ;
	Sint32 i, ang, wall, pl ;
	Float dist, h, y, rate ;
	Uint8 pushed ;

	pl0 = &pl_info[0] ;
	pl1 = &pl_info[1] ;
	pl = cam->pl ;
	pushed = ( wall_pushed[0] || wall_pushed[1] ) ;
	if( cam->start ) {
		cam->kind_ck = 1 ;
		cam->side_set = 1 ;
		cam->step_on = 0 ;
		cam->cut = 0 ;
		cam->near_ck = 0 ;
		cam->floor_ck = 1 ;
		cam->wall_ck = 0 ;
		cam->look_ck = 0 ;
		cam->to_calc = cam->now_calc = VIEW_POS ;
		cam->turn = 0 ;
		base->look.x = now->look.x ;
		base->look.y = now->look.y ;
		base->look.z = now->look.z ;
		base->ang.x = now->ang.x ;
		base->ang.y = disp->ang.y ;
		base->ang.dist = now->ang.dist ;
		base->fov = now->fov ;
		base->roll = now->roll ;
		base->ang.x -= DEG( 20 ) ;
		time->total = time->left ;
		info = &pl_info[cam->pl] ;
		place = cam_place_get( info->chr, info->move ) ;
		if( place == NULL ) {
			p0.x = pl0->x ;
			p0.y = pl0->y ;
			p0.z = pl0->z ;
			p1.x = pl1->x ;
			p1.y = pl1->y ;
			p1.z = pl1->z ;
		}
		else {
			nlPushMatrix( NULL ) ;
			nlUnitMatrix() ;
			if( ( pos_ease[0].on || pos_ease[1].on ) && !pushed ) {
				for( i = 0 ; i < PL_MAX ; i++ ) {
					if( pos_ease[i].on ) {
						pos[i].x = pos_ease[i].x ;
						pos[i].z = pos_ease[i].z ;
					}
					else {
						pos[i].x = pl_info[i].x ;
						pos[i].z = pl_info[i].z ;
					}
					pos[i].y = pl_info[i].y ;
				}
				ang = fatan2( pos[0].z - pos[1].z, pos[1].x - pos[0].x ) ;
			}
			else {
				for( i = 0 ; i < PL_MAX ; i++ ) {
					pos[i].x = pl_info[i].x ;
					pos[i].y = pl_info[i].y ;
					pos[i].z = pl_info[i].z ;
				}
				ang = view_ang ;
			}
			nlTranslate( pos[pl].x, floor_y( pos[pl].x, pos[pl].z ), pos[pl].z ) ;
			mtx_rot_y( ( Uint16 )( ang + ( cam->pl ? 0xC000 : 0x4000 ) ) ) ;
			if( info->foot ) nlScale( -1.0F, 1.0F, 1.0F ) ;
			if( cam->pl == 0 ) {
				vec_calc( &place->pos, &p0 ) ;
				vec_calc( &place->opp, &p1 ) ;
			}
			else {
				vec_calc( &place->pos, &p1 ) ;
				vec_calc( &place->opp, &p0 ) ;
			}
			nlPopMatrix( 1 ) ;
		}
		mid.x = ( p0.x + p1.x ) * 0.5F ;
		mid.y = ( p0.y + p1.y ) * 0.5F ;
		mid.z = ( p0.z + p1.z ) * 0.5F ;
		dist = fight_dist_get( &p0, &p1, cam->dist_to, now->fov, 0 ) ;
		ang = fatan2( -( p1.z - p0.z ), p1.x - p0.x ) ;
		ang -= 0x4000 ;
		ang &= 0xFFFF ;
		d.x = 0.0F + dist * fsca_cos( ang ) ;
		d.y = 0.0F ;
		d.z = 0.0F - dist * fsca_sin( ang ) ;
		side0.x = mid.x + d.x ;
		side0.y = mid.y ;
		side0.z = mid.z + d.z ;
		wall_near_xz( &wall_ang, &off[0], side0.x, side0.z ) ;
		side1.x = mid.x - d.x ;
		side1.y = mid.y ;
		side1.z = mid.z - d.z ;
		wall = wall_near_xz( &wall_ang, &off[1], side1.x, side1.z ) ;
		if( !CAM_WALL_CK( wall ) || off[0] >= off[1] ) near = &side0 ;
		else {
			near = &side1 ;
			ang += 0x8000 ;
		}
		if( CAM_WALL_CK( wall ) ) {
			if( 0.0F > off[0] && 0.0F > off[1] ) {
				d.x = 0.0F + dist * fsca_cos( ang + DEG( 30 ) ) ;
				d.y = 0.0F ;
				d.z = 0.0F - dist * fsca_sin( ang + DEG( 30 ) ) ;
				right.x = mid.x + d.x ;
				right.y = mid.y ;
				right.z = mid.z + d.z ;
				wall_near_xz( &wall_ang, &off[0], right.x, right.z ) ;
				d.x = 0.0F + dist * fsca_cos( ang - DEG( 30 ) ) ;
				d.y = 0.0F ;
				d.z = 0.0F - dist * fsca_sin( ang - DEG( 30 ) ) ;
				left.x = mid.x + d.x ;
				left.y = mid.y ;
				left.z = mid.z + d.z ;
				wall_near_xz( &wall_ang, &off[1], left.x, left.z ) ;
				if( off[0] >= off[1] ) near = &right ;
				else near = &left ;
			}
		}
		to->look.x = mid.x ;
		to->look.z = mid.z ;
		to->look.y = floor_y( to->look.x, to->look.z ) + CAM_HIGH ;
		to->ang.x = 0 ;
		to->ang.y = fatan2( near->x - mid.x, near->z - mid.z ) ;
		to->ang.dist = dist ;
		to->fov = CAM_FOV ;
		to->roll = 0.0F ;
		ang = to->ang.y - base->ang.y ;
		ANG_SIGN_SET( ang ) ;
		to->ang.y = base->ang.y + ang ;
		if( ABS( ang ) > 0x6000 ) {
			/* over 135 degrees from the base's way: the place and way set above stand */
		}
		else if( ABS( ang ) < 0x2000 ) {
			mid.x = ( pl0->x + pl1->x ) * 0.5F ;
			mid.y = ( pl0->y + pl1->y ) * 0.5F ;
			mid.z = ( pl0->z + pl1->z ) * 0.5F ;
			d.x = 0.0F + dist * fsca_sin( to->ang.y + 0x2000 ) ;
			d.y = 0.0F ;
			d.z = 0.0F + dist * fsca_cos( to->ang.y + 0x2000 ) ;
			right.x = mid.x + d.x ;
			right.y = mid.y ;
			right.z = mid.z + d.z ;
			wall_near_xz( &wall_ang, &off[0], right.x, right.z ) ;
			d.x = 0.0F + dist * fsca_sin( to->ang.y - 0x2000 ) ;
			d.y = 0.0F ;
			d.z = 0.0F + dist * fsca_cos( to->ang.y - 0x2000 ) ;
			left.x = mid.x + d.x ;
			left.y = mid.y ;
			left.z = mid.z + d.z ;
			wall_near_xz( &wall_ang, &off[1], left.x, left.z ) ;
			if( off[0] >= off[1] ) base->ang.y = to->ang.y + 0x2000 ;
			else base->ang.y = to->ang.y - 0x2000 ;
		}
	}
	now->look.x = ( pl0->x + pl1->x ) * 0.5F ;
	now->look.z = ( pl0->z + pl1->z ) * 0.5F ;
	y = floor_y( now->look.x, now->look.z ) ;
	h = bone_pos[0][BONE_CHEST][VEC_Y] + bone_pos[1][BONE_CHEST][VEC_Y] ;
	h *= 0.5F ;
	h += 0.2F ;
	if( h > y + 0.8F ) h = y + CAM_HIGH ;
	now->look.y += ( h - now->look.y ) * 0.25F ;
	time->total = ( time->total <= 0 ) ? 1 : time->total ;
	rate = ( Float )( time->left * time->left ) / ( Float )( time->total * time->total ) ;
	rate = MAX( rate, 0.0F ) ;
	rate = MIN( rate, 1.0F ) ;
	if( 0.25F > rate ) {
		ANG_SIGN_SET( base->ang.x ) ;
		now->ang.x = base->ang.x * rate * 4.0F ;
	}
	else now->ang.x = base->ang.x ;
	rate = 1.0F - rate ;
	now->ang.y = base->ang.y + rate * ( to->ang.y - base->ang.y ) ;
	p0.x = pl0->x ;
	p0.y = pl0->y ;
	p0.z = pl0->z ;
	p1.x = pl1->x ;
	p1.y = pl1->y ;
	p1.z = pl1->z ;
	now->ang.dist = fight_dist_get( &p0, &p1, cam->dist_to, now->fov, 0 ) ;
	now->ang.dist = MAX( now->ang.dist, base->ang.dist ) ;
	now->ang.dist = now->ang.dist * 0.5F + now->ang.dist * rate * 0.5F ;
	time->left -- ;
	if( time->left <= 0 ) {
		time->left = 0 ;
		cam->kind = CK_FIGHT ;
		cam->cut = 0 ;
	}
	now->ang.dist = MIN( now->ang.dist, 12.0F ) ;
	now->ang.dist = MAX( now->ang.dist, 2.5F ) ;
}

/* the loser as the match ends, or the winner if the loser is out of sight: from near its head, down
   and away for fifteen seconds */
static void loser_main( CAMERA *cam )
{
	Float dist ;
	Sint32 wall_ang, i, side, ang, top, wall ;
	VECTOR look, p ;
	CAM_VIEW *now = &cam->now ;
	CAM_VIEW *base = &cam->base ;
	CAM_VIEW *to = &cam->to ;
	Sint32 *time = &cam->loser_time ;
	Float t ;
	Sint32 d, cam_side ;

	if( edge_gone[cam->pl] ) {
		look.x = bone_pos[cam->pl ^ 1][BONE_HEAD][VEC_X] ;
		look.y = bone_pos[cam->pl ^ 1][BONE_HEAD][VEC_Y] ;
		look.z = bone_pos[cam->pl ^ 1][BONE_HEAD][VEC_Z] ;
	}
	else {
		look.x = bone_pos[cam->pl][BONE_HEAD][VEC_X] ;
		look.y = bone_pos[cam->pl][BONE_HEAD][VEC_Y] ;
		look.z = bone_pos[cam->pl][BONE_HEAD][VEC_Z] ;
	}
	if( cam->start ) {
		cam->kind_ck = 1 ;
		cam->side_set = 1 ;
		cam->step_on = 0 ;
		cam->cut = 0 ;
		cam->near_ck = 0 ;
		cam->floor_ck = 1 ;
		cam->wall_ck = 1 ;
		cam->look_ck = 0 ;
		cam->to_calc = cam->now_calc = VIEW_POS ;
		cam->turn = 0 ;
		base->ang.x = DEG( 10 ) ;
		base->ang.dist = 3.0F ;
		to->ang.x = DEG( 30 ) ;
		to->ang.dist = 6.0F ;
		cam_side = cam->side ;
		side = !( cam_side ^ cam->pl ) ;
		top = ( cam->pl == 0 ) ? view_ang : view_ang + 0x8000 ;
		ang = top ;
		ang += side ? -0x6000 : 0x6000 ;
		for( i = 0 ; i < 8 ; i++ ) {
			p.x = look.x + fsca_cos( ang ) * 3.0F ;
			p.z = look.z - fsca_sin( ang ) * 3.0F ;
			wall = wall_near_xz( &wall_ang, &dist, p.x, p.z ) ;
			if( !CAM_WALL_CK( wall ) ) break ;
			if( dist > 1.0F ) break ;
			ang += side ? -0x2000 : 0x2000 ;
		}
		base->ang.y = ang + 0x4000 ;
		ang = top ;
		ang += side ? -0x2000 : 0x2000 ;
		for( i = 0 ; i < 8 ; i++ ) {
			p.x = look.x + fsca_cos( ang ) * 6.0F ;
			p.z = look.z - fsca_sin( ang ) * 6.0F ;
			wall = wall_near_xz( &wall_ang, &dist, p.x, p.z ) ;
			if( !CAM_WALL_CK( wall ) ) break ;
			if( dist > 1.0F ) break ;
			ang += side ? -0x2000 : 0x2000 ;
		}
		to->ang.y = ang + 0x4000 ;
		*time = 0 ;
	}
	t = *time * ( 1.0F / 900.0F ) ;
	t = MIN( t, 1.0F ) ;
	t = MAX( t, 0.0F ) ;
	now->ang.dist = ( to->ang.dist - base->ang.dist ) * t ;
	now->ang.dist += base->ang.dist ;
	now->ang.x = ( to->ang.x - base->ang.x ) * t ;
	now->ang.x += base->ang.dist ;		/* ang.x is meant: it goes from 0 to 20 degrees, not from 10 to 30 */
	d = to->ang.y - base->ang.y ;
	ANG_SIGN_SET( d ) ;
	d *= t ;
	now->ang.y = base->ang.y + d ;
	now->look.x = look.x ;
	now->look.y = look.y ;
	now->look.z = look.z ;
	*time += 1 ;
}

/* CK_SCRIPT: a program that sets the view's angles, distance and height, at once or in so many
   frames, round the middle of the players */
static void script_main( CAMERA *cam )
{
	CAM_VIEW *now = &cam->now ;
	CAM_SCRIPT_WORK *w = &cam->script ;
	CAM_VIEW *base = &cam->base ;
	CAM_VIEW *to = &cam->to ;
	Sint32 arg[2] ;
	Sint32 n[2] ;
	Float f[2] ;
	Sint32 i, d, no, k, *from_l, *to_l, *now_l ;
	Float *from_f, *to_f, *now_f, x, z, g ;
	VECTOR *look ;

	if( cam->start ) {
		cam->kind_ck = 1 ;
		cam->side_set = 1 ;
		w->time = w->left ;
		cam->step_on = 0 ;
		cam->cut = 0 ;
		cam->near_ck = 0 ;
		cam->floor_ck = 1 ;
		cam->wall_ck = 1 ;
		cam->look_ck = 0 ;
		cam->now_calc = VIEW_POS ;
		cam->to_calc = VIEW_POS ;
		cam->turn = 0 ;
		base->ang.z = view_ang - 0x4000 ;
		base->ang.z += ( cam->pl == 0 ) ? 0x8000 : 0 ;
		base->ang.z &= 0xFFFF ;
		now->look_high = 0.0F ;
		w->wait = 0 ;
		w->unk_40 = 0 ;
		w->shift = 0 ;
		for( i = 0 ; i < CAM_SCRIPT_VAL ; i++ ) w->mode[i] = 0 ;
		w->flip = !( cam->pl ^ cam->side ) ;
		cam->lift_on = 0 ;
		w->next = CK_FIGHT ;
	}
	while( w->wait == 0 && w->pc.op != NULL ) {
		switch( w->pc.b[CO_OP] ) {
		case CS_SET :
			switch( w->pc.b[CO_NO] ) {
			case CSS_CUT :
				cam->cut = w->pc.num->n ;
				break ;
			case CSS_LEFT :
				w->left = ( Uint16 )w->pc.num->n ;
				break ;
			case CSS_UNK_2 :
				w->unk_40 = w->pc.num->n ;
				break ;
			}
			break ;
		case CS_VAL :
		case CS_VAL_R :
			arg[0] = ( w->pc.b[CO_OP] == CS_VAL ) ? w->pc.num->n : w->reg[( Uint16 )w->pc.num->n] ;
			switch( w->pc.b[CO_NO] ) {
			case CSV_X :
				now->ang.x = arg[0] ;
				w->mode[CSV_X] = 0 ;
				break ;
			case CSV_Y :
				arg[0] = w->flip ? -arg[0] : arg[0] ;
				now->ang.y = arg[0] + base->ang.z ;
				w->mode[CSV_Y] = 0 ;
				break ;
			case CSV_DIST :
				now->ang.dist = arg[0] * 0.001F ;
				w->mode[CSV_DIST] = 0 ;
				break ;
			case CSV_HIGH :
				now->look_high = arg[0] * 0.001F ;
				w->mode[CSV_HIGH] = 0 ;
				break ;
			}
			break ;
		case CS_MOVE :
		case CS_MOVE_R :
		case CS_MOVE_T :
		case CS_MOVE_RT :
			switch( w->pc.b[CO_OP] ) {
			case CS_MOVE :
				arg[0] = w->pc.l->n[0] ;
				arg[1] = w->pc.l->n[1] ;
				break ;
			case CS_MOVE_R :
				arg[0] = w->reg[w->pc.b[CO_B]] ;
				arg[1] = w->pc.l->n[0] ;
				break ;
			case CS_MOVE_T :
				arg[0] = w->pc.l->n[0] ;
				arg[1] = w->reg[w->pc.b[CO_B]] ;
				break ;
			case CS_MOVE_RT :
				arg[0] = w->reg[w->pc.b[CO_VAL]] ;
				arg[1] = w->reg[w->pc.b[CO_TIME]] ;
				break ;
			}
			no = w->pc.b[CO_NO] ;
			switch( no ) {
			case CSV_X :
				base->ang.x = now->ang.x & 0xFFFF ;
				to->ang.x = arg[0] & 0xFFFF ;
				d = to->ang.x - base->ang.x ;
				if( d > 0x8000 ) base->ang.x += 0x10000 ;
				else if( d < -0x8000 ) to->ang.x += 0x10000 ;
				break ;
			case CSV_Y :
				arg[0] = w->flip ? -arg[0] : arg[0] ;
				base->ang.y = now->ang.y & 0xFFFF ;
				to->ang.y = arg[0] + base->ang.z ;
				to->ang.y &= 0xFFFF ;
				d = to->ang.y - base->ang.y ;
				if( d > 0x8000 ) base->ang.y += 0x10000 ;
				else if( d < -0x8000 ) to->ang.y += 0x10000 ;
				break ;
			case CSV_DIST :
				base->ang.dist = now->ang.dist ;
				to->ang.dist = arg[0] * 0.001F ;
				break ;
			case CSV_HIGH :
				base->look_high = now->look_high ;
				to->look_high = arg[0] * 0.001F ;
				break ;
			}
			w->total[no] = arg[1] ;
			w->mode[no] = w->pc.b[CO_C] ;
			w->frame[no] = 0 ;
			w->pc.op ++ ;
			w->pc.op ++ ;
			break ;
		case CS_JUMP :
		case CS_JUMP_R :
			switch( w->pc.b[CO_OP] ) {
			case CS_JUMP :
				arg[0] = ( Uint16 )w->pc.num->n ;
				break ;
			case CS_JUMP_R :
				arg[0] = w->reg[( Uint16 )w->pc.num->n] ;
				break ;
			}
			w->pc.op = cam_script[arg[0]] ;
			w->pc.op -- ;
			break ;
		case CS_WAIT :
		case CS_WAIT_R :
			switch( w->pc.b[CO_OP] ) {
			case CS_WAIT :
				arg[0] = ( Uint16 )w->pc.num->n ;
				break ;
			case CS_WAIT_R :
				arg[0] = w->reg[( Uint16 )w->pc.num->n] ;
				break ;
			}
			w->wait = arg[0] ;
			break ;
		case CS_LET :
			w->reg[w->pc.b[CO_NO]] = ( Uint16 )w->pc.num->n ;
			break ;
		case CS_RAND :
			w->reg[w->pc.b[CO_NO]] = rand() ;
			break ;
		case CS_ADD :
			w->reg[w->pc.b[CO_NO]] = w->reg[w->pc.b[CO_B]] + w->pc.l->n[0] ;
			w->pc.op ++ ;
			break ;
		case CS_ADD_R :
			w->reg[w->pc.b[CO_NO]] = w->reg[w->pc.b[CO_B]] + w->reg[w->pc.b[CO_C]] ;
			break ;
		case CS_SUB :
			w->reg[w->pc.b[CO_NO]] = w->reg[w->pc.b[CO_B]] - w->pc.l->n[0] ;
			w->pc.op ++ ;
			break ;
		case CS_SUB_R :
			w->reg[w->pc.b[CO_NO]] = w->reg[w->pc.b[CO_B]] - w->reg[w->pc.b[CO_C]] ;
			break ;
		case CS_MOD :
			w->reg[w->pc.b[CO_NO]] = w->reg[w->pc.b[CO_B]] % w->pc.l->n[0] ;
			w->pc.op ++ ;
			break ;
		case CS_MOD_R :
			w->reg[w->pc.b[CO_NO]] = w->reg[w->pc.b[CO_B]] % w->reg[w->pc.b[CO_C]] ;
			break ;
		case CS_MUL :
			w->reg[w->pc.b[CO_NO]] = w->reg[w->pc.b[CO_B]] * w->pc.l->n[0] ;
			w->pc.op ++ ;
			break ;
		case CS_MUL_R :
			w->reg[w->pc.b[CO_NO]] = w->reg[w->pc.b[CO_B]] * w->reg[w->pc.b[CO_C]] ;
			break ;
		case CS_DIV :
			w->reg[w->pc.b[CO_NO]] = w->reg[w->pc.b[CO_B]] / w->pc.l->n[0] ;
			w->pc.op ++ ;
			break ;
		case CS_DIV_R :
			w->reg[w->pc.b[CO_NO]] = w->reg[w->pc.b[CO_B]] / w->reg[w->pc.b[CO_C]] ;
			break ;
		case CS_TIME :
			w->reg[w->pc.b[CO_NO]] = w->time ;
			break ;
		case CS_GET :
			switch( w->pc.b[CO_B] ) {
			case CSV_X :
				w->reg[w->pc.b[CO_NO]] = now->ang.x ;
				w->reg[w->pc.b[CO_NO]] &= 0xFFFF ;
				break ;
			case CSV_Y :
				w->reg[w->pc.b[CO_NO]] = now->ang.x ;		/* not ang.y */
				w->reg[w->pc.b[CO_NO]] -= base->ang.z ;
				w->reg[w->pc.b[CO_NO]] = w->flip ? -w->reg[w->pc.b[CO_NO]] : w->reg[w->pc.b[CO_NO]] ;
				w->reg[w->pc.b[CO_NO]] &= 0xFFFF ;
				break ;
			case CSV_DIST :
				w->reg[w->pc.b[CO_NO]] = now->ang.dist * 1000.0F ;
				break ;
			case CSV_HIGH :
				w->reg[w->pc.b[CO_NO]] = now->look_high * 1000.0F ;
				break ;
			}
			break ;
		case CS_SHIFT :
			w->shift = w->pc.num->n ;
			break ;
		case CS_SHIFT_R :
			w->shift = w->reg[w->pc.num->n] ;
			break ;
		case CS_FLIP :
			w->flip = pl_info[cam->pl].foot ;
			break ;
		case CS_SIDE :
			cam->side_set = w->pc.num->n ;
			break ;
		default :
			w->pc.op = NULL ;
		}
		if( w->pc.op != NULL ) w->pc.op ++ ;
	}
	now->look.x = ( pl_info[0].x + pl_info[1].x ) * 0.5F ;
	now->look.z = ( pl_info[0].z + pl_info[1].z ) * 0.5F ;
	if( w->shift ) {
		x = pl_info[cam->pl].x - pl_info[cam->pl ^ 1].x ;
		z = pl_info[cam->pl].z - pl_info[cam->pl ^ 1].z ;
		x = x * w->shift * ( 1.0F / 0x2000 ) ;
		z = z * w->shift * ( 1.0F / 0x2000 ) ;
		now->look.x += x ;
		now->look.z += z ;
	}
	look = &now->look ;
	now->look.y = floor_y( look->x, look->z ) + now->look_high + CAM_HIGH ;
	for( i = 0 ; i < CAM_SCRIPT_VAL ; i++ ) {
		if( w->mode[i] ) {
			switch( i ) {
			case CSV_X :
				from_l = &base->ang.x ;
				to_l = &to->ang.x ;
				now_l = &now->ang.x ;
				break ;
			case CSV_Y :
				from_l = &base->ang.y ;
				to_l = &to->ang.y ;
				now_l = &now->ang.y ;
				break ;
			case CSV_DIST :
				from_f = &base->ang.dist ;
				to_f = &to->ang.dist ;
				now_f = &now->ang.dist ;
				break ;
			case CSV_HIGH :
				from_f = &base->look_high ;
				to_f = &to->look_high ;
				now_f = &now->look_high ;
				break ;
			}
			if( i < CSV_DIST ) {
				switch( w->mode[i] ) {
				case CSM_STAY :
					break ;
				case CSM_EVEN :
					*now_l = ( *to_l - *from_l ) * w->frame[i] ;
					*now_l /= w->total[i] ;
					*now_l += *from_l ;
					break ;
				case CSM_IN :
					n[0] = SQ( k, w->frame[i] ) ;
					*now_l = ( *to_l - *from_l ) * n[0] ;
					*now_l /= SQ( k, w->total[i] ) ;
					*now_l += *from_l ;
					break ;
				case CSM_OUT :
					n[0] = w->total[i] - w->frame[i] - 1 ;
					n[0] = OVER_0( k, n[0] ) ;
					n[0] = SQ( k, n[0] ) ;
					n[1] = ( *to_l - *from_l ) * n[0] ;
					n[1] /= SQ( k, w->total[i] ) ;
					*now_l = *to_l - n[1] ;
					break ;
				}
			}
			else {
				switch( w->mode[i] ) {
				case CSM_STAY :
					break ;
				case CSM_EVEN :
					*now_f = ( *to_f - *from_f ) * w->frame[i] ;
					*now_f /= w->total[i] ;
					*now_f += *from_f ;
					break ;
				case CSM_IN :
					n[0] = SQ( k, w->frame[i] ) ;
					*now_f = ( *to_f - *from_f ) * n[0] ;
					*now_f /= SQ( k, w->total[i] ) ;
					*now_f += *from_f ;
					break ;
				case CSM_OUT :
					f[0] = w->total[i] - w->frame[i] - 1 ;
					f[0] = OVER_0( g, f[0] ) ;
					f[0] = SQ( g, f[0] ) ;
					f[1] = ( *to_f - *from_f ) * f[0] ;
					f[1] /= SQ( k, w->total[i] ) ;
					*now_f = *to_f - f[1] ;
					break ;
				}
			}
			w->frame[i] ++ ;
			if( w->total[i] < w->frame[i] ) w->mode[i] = 0 ;
		}
	}
	if( w->wait ) w->wait -- ;
	if( w->left > 0 ) w->left -- ;
	if( w->left == 0 ) cam->kind = w->next ;
}

/* CK_PATH: goes along a path, laid at its place */
static void path_main( CAMERA *cam )
{
	VECTOR pos, look ;
	CAM_VIEW *now = &cam->now ;
	CAM_PATH_WORK *w = &cam->path ;
	Sint32 ang ;

	if( w->step == 0 ) return ;
	if( w->now.pos == NULL ) return ;
	if( w->now.look == NULL ) return ;
	if( cam->start ) {
		cam->kind_ck = 1 ;
		cam->side_set = 1 ;
		cam->now_calc = VIEW_ANG ;
		cam->to_calc = VIEW_ANG ;
		cam->step_on = 0 ;
		cam->cut = 0 ;
		cam->near_ck = 0 ;
		cam->floor_ck = 0 ;
		cam->wall_ck = 0 ;
		cam->look_ck = 0 ;
		cam->shake_on = 0 ;
		cam->side_set = 1 ;
		cam->lift_on = 0 ;
		cam->turn = 0 ;
	}
	switch( w->step ) {
	case PATH_ON :
		pos.x = w->now.pos->x ;
		pos.y = w->now.pos->y ;
		pos.z = w->now.pos->z ;
		look.x = w->now.look->x ;
		look.y = w->now.look->y ;
		look.z = w->now.look->z ;
		now->fov = *w->now.fov ;
		now->roll = *w->now.roll ;
		w->now.pos ++ ;
		w->now.look ++ ;
		w->now.fov ++ ;
		w->now.roll ++ ;
		w->frame ++ ;
		break ;
	case PATH_STAY :
		pos.x = w->now.pos->x ;
		pos.y = w->now.pos->y ;
		pos.z = w->now.pos->z ;
		look.x = w->now.look->x ;
		look.y = w->now.look->y ;
		look.z = w->now.look->z ;
		now->fov = *w->now.fov ;
		now->roll = *w->now.roll ;
		break ;
	case PATH_BACK :
		pos.x = w->now.pos->x ;
		pos.y = w->now.pos->y ;
		pos.z = w->now.pos->z ;
		look.x = w->now.look->x ;
		look.y = w->now.look->y ;
		look.z = w->now.look->z ;
		now->fov = *w->now.fov ;
		now->roll = *w->now.roll ;
		if( w->frame > 0 ) {
			w->now.pos -- ;
			w->now.look -- ;
			w->now.fov -- ;
			w->now.roll -- ;
			w->frame -- ;
		}
		break ;
	case PATH_HALF :
		if( w->now.pos[1].x < PATH_END ) {
			pos.x = w->now.pos->x ;
			pos.y = w->now.pos->y ;
			pos.z = w->now.pos->z ;
			look.x = w->now.look->x ;
			look.y = w->now.look->y ;
			look.z = w->now.look->z ;
			now->fov = *w->now.fov ;
			now->roll = *w->now.roll ;
			if( w->frame % 2 ) {
				pos.x += w->now.pos[1].x ;
				pos.y += w->now.pos[1].y ;
				pos.z += w->now.pos[1].z ;
				look.x += w->now.look[1].x ;
				look.y += w->now.look[1].y ;
				look.z += w->now.look[1].z ;
				now->fov += w->now.fov[1] ;
				now->roll += w->now.roll[1] ;
				pos.x *= 0.5F ;
				pos.y *= 0.5F ;
				pos.z *= 0.5F ;
				look.x *= 0.5F ;
				look.y *= 0.5F ;
				look.z *= 0.5F ;
				now->fov *= 0.5F ;
				now->roll *= 0.5F ;
			}
		}
		else {
			pos.x = w->now.pos->x ;
			pos.y = w->now.pos->y ;
			pos.z = w->now.pos->z ;
			look.x = w->now.look->x ;
			look.y = w->now.look->y ;
			look.z = w->now.look->z ;
			now->fov = *w->now.fov ;
			now->roll = *w->now.roll ;
		}
		w->frame ++ ;
		if( w->frame % 2 == 0 && w->frame != 0 ) {
			w->now.pos ++ ;
			w->now.look ++ ;
			w->now.roll ++ ;
			w->now.fov ++ ;
		}
		break ;
	case PATH_TIME :
		if( w->now.pos[1].x < PATH_END ) {
			pos.x = PATH_MIX( w->now.pos[0].x, w->now.pos[1].x ) ;
			pos.y = PATH_MIX( w->now.pos[0].y, w->now.pos[1].y ) ;
			pos.z = PATH_MIX( w->now.pos[0].z, w->now.pos[1].z ) ;
			look.x = PATH_MIX( w->now.look[0].x, w->now.look[1].x ) ;
			look.y = PATH_MIX( w->now.look[0].y, w->now.look[1].y ) ;
			look.z = PATH_MIX( w->now.look[0].z, w->now.look[1].z ) ;
			now->fov = PATH_MIX( w->now.fov[0], w->now.fov[1] ) ;
			now->roll = PATH_MIX( w->now.roll[0], w->now.roll[1] ) ;
		}
		else {
			pos.x = w->now.pos->x ;
			pos.y = w->now.pos->y ;
			pos.z = w->now.pos->z ;
			look.x = w->now.look->x ;
			look.y = w->now.look->y ;
			look.z = w->now.look->z ;
			now->fov = *w->now.fov ;
			now->roll = *w->now.roll ;
		}
		w->time -- ;
		w->time = ( w->time >= 0 ) ? w->time : 0 ;
		if( w->time == 0 ) {
			w->now.pos ++ ;
			w->now.look ++ ;
			w->now.roll ++ ;
			w->now.fov ++ ;
			w->now.time ++ ;
			w->frame ++ ;
			w->time = *w->now.time ;
		}
		break ;
	}
	ang = w->place.ang ;
	now->pos.x = pos.x * fsca_sin( ang ) + pos.z * fsca_cos( ang ) ;
	now->pos.y = pos.y ;
	now->pos.z = pos.x * fsca_cos( ang ) - pos.z * fsca_sin( ang ) ;
	now->look.x = look.x * fsca_sin( ang ) + look.z * fsca_cos( ang ) ;
	now->look.y = look.y ;
	now->look.z = look.x * fsca_cos( ang ) - look.z * fsca_sin( ang ) ;
	now->pos.x += w->place.pos.x ;
	now->pos.y += w->place.pos.y ;
	now->pos.z += w->place.pos.z ;
	now->look.x += w->place.pos.x ;
	now->look.y += w->place.pos.y ;
	now->look.z += w->place.pos.z ;
	if( !( w->now.pos->x < PATH_END ) ) {
		w->step = 0 ;
		cam->kind = CK_FIGHT ;
	}
}

/* CK_STAY: stays as it is */
static void stay_main( CAMERA *cam )
{
	if( cam->start ) {
		cam->kind_ck = 0 ;
		cam->now_calc = VIEW_ANG ;
		cam->to_calc = VIEW_ANG ;
		cam->step_on = 0 ;
		cam->cut = 0 ;
		cam->near_ck = 0 ;
		cam->floor_ck = 0 ;
		cam->wall_ck = 0 ;
		cam->look_ck = 0 ;
		cam->side_set = 1 ;
		cam->shake_on = 1 ;
		cam->lift_on = 0 ;
		cam->turn = 0 ;
	}
}

/* CK_PL_FLOOR: looks at a player, CAM_HIGH over the floor, from before it as it stood; farther off as
   the player goes up */
static void pl_floor_main( CAMERA *cam )
{
	CAM_VIEW *now = &cam->now ;
	VECTOR pos ;
	Float y, h ;

	if( cam->start ) {
		cam->kind_ck = 0 ;
		cam->now_calc = VIEW_POS ;
		cam->to_calc = VIEW_POS ;
		cam->step_on = 0 ;
		cam->cut = 0 ;
		cam->near_ck = 0 ;
		cam->floor_ck = 0 ;
		cam->wall_ck = 0 ;
		cam->look_ck = 0 ;
		cam->side_set = 1 ;
		cam->pl = 0 ;
		cam->shake_on = 1 ;
		cam->lift_on = 0 ;
		cam->turn = 0 ;
	}
	if( cam->reset ) {
		pos.x = pl_info[cam->pl].x ;		/* never read */
		pos.z = pl_info[cam->pl].z ;
		now->ang.y = pl_info[cam->pl].ang ;
		now->ang.dist = cam->dist_to ;
	}
	now->ang.x = 0 ;
	now->look.x = pl_info[cam->pl].x ;
	now->look.z = pl_info[cam->pl].z ;
	now->roll = 0.0F ;
	y = floor_y( now->look.x, now->look.z ) + CAM_HIGH ;
	h = bone_pos[cam->pl][BONE_WAIST][VEC_Y] ;
	now->look.y = y ;
	if( y > h ) h = y ;
	now->ang.dist = cam->dist_to + ( h - y ) * 2.0F ;
}

/* CK_PL_WATCH: stays where it is but looks at a player */
static void pl_watch_main( CAMERA *cam )
{
	CAM_VIEW *now = &cam->now ;
	CAM_VIEW *to = &cam->to ;
	CAM_VIEW *div = &cam->div ;

	if( cam->start ) {
		cam->kind_ck = 0 ;
		cam->side_set = 1 ;
		cam->now_calc = VIEW_ANG ;
		cam->to_calc = VIEW_ANG ;
		cam->step_on = 1 ;
		cam->now.fov = CAM_FOV ;
		cam->now.roll = 0.0F ;
		cam->lift_on = 0 ;
		cam->cut = 0 ;
		cam->near_ck = 0 ;
		cam->floor_ck = 1 ;
		cam->wall_ck = 1 ;
		cam->look_ck = 0 ;
		cam->side_set = 1 ;
		cam->shake_on = 1 ;
		cam->lift_on = 0 ;
		cam->turn = 0 ;
	}
	to->pos.x = now->pos.x ;
	to->pos.y = now->pos.y ;
	to->pos.z = now->pos.z ;
	to->look.x = bone_pos[cam->pl][BONE_CHEST][VEC_X] ;
	to->look.y = bone_pos[cam->pl][BONE_CHEST][VEC_Y] ;
	to->look.z = bone_pos[cam->pl][BONE_CHEST][VEC_Z] ;
	div->look.x = 4.0F ;
	div->look.y = 4.0F ;
	div->look.z = 4.0F ;
}

/* CK_PL_UP: looks at a player, up and down with it */
static void pl_up_main( CAMERA *cam )
{
	CAM_VIEW *now = &cam->now ;
	VECTOR pos ;
	Float y ;

	if( cam->start ) {
		cam->kind_ck = 0 ;
		cam->now_calc = VIEW_POS ;
		cam->to_calc = VIEW_POS ;
		cam->step_on = 0 ;
		cam->cut = 0 ;
		cam->near_ck = 0 ;
		cam->floor_ck = 0 ;
		cam->wall_ck = 0 ;
		cam->look_ck = 0 ;
		cam->side_set = 1 ;
		cam->shake_on = 1 ;
		cam->lift_on = 0 ;
		cam->turn = 0 ;
	}
	if( cam->reset ) {
		pos.x = pl_info[cam->pl].x ;		/* never read */
		pos.z = pl_info[cam->pl].z ;
		now->ang.x = 0 ;
		now->ang.y = pl_info[cam->pl].ang ;
		now->ang.dist = cam->dist_to ;
		cam->pl = 0 ;
	}
	now->look.x = pl_info[cam->pl].x ;
	now->look.z = pl_info[cam->pl].z ;
	now->roll = 0.0F ;
	y = floor_y( now->look.x, now->look.z ) ;
	y = bone_pos[cam->pl][BONE_CHEST][VEC_Y] ;
	now->look.y = y ;
}

/* CK_PL_HEAD: from before a player's head, turning with it */
static void pl_head_main( CAMERA *cam )
{
	VECTOR up, v, at, eye ;
	CAM_VIEW *now = &cam->now ;

	if( cam->start ) {
		cam->kind_ck = 0 ;
		cam->to_calc = cam->now_calc = VIEW_ANG ;
		cam->step_on = 0 ;
		cam->cut = 0 ;
		cam->near_ck = 0 ;
		cam->floor_ck = 0 ;
		cam->wall_ck = 0 ;
		cam->look_ck = 0 ;
		cam->side_set = 0 ;
		cam->pl = 0 ;
		cam->shake_on = 0 ;
		cam->lift_on = 0 ;
		cam->turn = 0 ;
	}
	cam->side = cam->pl ;
	nlPushMatrix( NULL ) ;
	mtx_load( &bone_mtx[cam->pl][BONE_HEAD] ) ;
	vec_calc_xyz( 0.0F, 0.2F, 0.0F, &v ) ;
	at.x = now->look.x = v.x ;
	at.y = now->look.y = v.y ;
	at.z = now->look.z = v.z ;
	vec_calc_xyz( 0.0F, 0.2F, 0.6F, &up ) ;
	eye.x = now->pos.x = up.x ;
	eye.y = now->pos.y = up.y ;
	eye.z = now->pos.z = up.z ;
	vec_calc_xyz( 0.0F, 3.2F, 0.0F, &up ) ;
	nlMatrixMode( 3 ) ;
	nlUnitMatrix() ;
	nlMatrixMode( 1 ) ;
	nlUnitMatrix() ;
	nlLookAt( &eye, &at, 0 ) ;
	vec_calc_xyz( up.x, up.y, up.z, &v ) ;
	now->roll = 0.0F - ANG_DEG( fatan2( v.x, v.y ) ) ;
	nlPopMatrix( 1 ) ;
}

/* CK_PL_CHEST: from before a player's chest, turning with it */
static void pl_chest_main( CAMERA *cam )
{
	VECTOR up, v, at, eye ;
	CAM_VIEW *now = &cam->now ;

	if( cam->start ) {
		cam->kind_ck = 0 ;
		cam->to_calc = cam->now_calc = VIEW_ANG ;
		cam->step_on = 0 ;
		cam->cut = 0 ;
		cam->near_ck = 0 ;
		cam->floor_ck = 0 ;
		cam->wall_ck = 0 ;
		cam->look_ck = 0 ;
		cam->side_set = 0 ;
		cam->pl = 0 ;
		cam->shake_on = 0 ;
		cam->lift_on = 0 ;
		cam->turn = 0 ;
	}
	cam->side = cam->pl ;
	nlPushMatrix( NULL ) ;
	mtx_load( &bone_mtx[cam->pl][BONE_CHEST] ) ;
	vec_calc_xyz( 0.0F, 0.15F, 0.0F, &v ) ;
	at.x = now->look.x = v.x ;
	at.y = now->look.y = v.y ;
	at.z = now->look.z = v.z ;
	vec_calc_xyz( 0.0F, 0.15F, 0.75F, &up ) ;
	eye.x = now->pos.x = up.x ;
	eye.y = now->pos.y = up.y ;
	eye.z = now->pos.z = up.z ;
	vec_calc_xyz( 0.0F, 2.4F, 0.0F, &up ) ;
	nlMatrixMode( 3 ) ;
	nlUnitMatrix() ;
	nlMatrixMode( 1 ) ;
	nlUnitMatrix() ;
	nlLookAt( &eye, &at, 0 ) ;
	vec_calc_xyz( up.x, up.y, up.z, &v ) ;
	now->roll = 0.0F - ANG_DEG( fatan2( v.x, v.y ) ) ;
	nlPopMatrix( 1 ) ;
}

/* CK_SIDE: the middle of the players from the side, as far off as shows them both */
static void side_main( CAMERA *cam )
{
	CAM_VIEW *to ;
	Float x ;
	Float y, h, h2, d ;

	if( cam->start ) {
		cam->kind_ck = 0 ;
		cam->now_calc = VIEW_POS ;
		cam->to_calc = VIEW_POS ;
		cam->step_on = 1 ;
		cam->cut = 0 ;
		cam->near_ck = 0 ;
		cam->floor_ck = 1 ;
		cam->wall_ck = 0 ;
		cam->look_ck = 0 ;
		cam->side_set = 1 ;
		cam->pl = 0 ;
		cam->shake_on = 1 ;
		cam->lift_on = 0 ;
		cam->turn = 0 ;
		cam->kind_ck = 0 ;
	}
	to = &cam->to ;
	to->ang.x = 0 ;
	if( pl_dist > 0.5F ) to->ang.y = fight_ang_get( cam, view_ang, 0, cam->side ) ;
	to->look.x = ( pl_info[0].x + pl_info[1].x ) * 0.5F ;
	to->look.z = ( pl_info[0].z + pl_info[1].z ) * 0.5F ;
	to->roll = 0.0F ;
	y = floor_y( to->look.x, to->look.z ) + CAM_HIGH ;
	h2 = bone_pos[0][BONE_WAIST][VEC_Y] ;
	h = bone_pos[1][BONE_WAIST][VEC_Y] ;
	if( h2 > h ) h = h2 ;
	to->look.y = y ;
	h = MAX( h, y ) ;
	h -= y ;
	to->ang.dist = cam->dist_to + h * 2.0F ;
	to->look.y += h * 0.5F ;
	x = pl_dist + 0.75F ;
	x *= 0.375F ;
	d = x / nlTan( ( Sint32 )( cam->now.fov * DEG_F( 0.5F ) ) ) ;
	d *= 1.25F ;
	to->ang.dist = MAX( d, to->ang.dist ) ;
}

/* CK_TURN: goes round to the side of the players it is asked for, by the angles or straight there */
static void turn_main( CAMERA *cam )
{
	VECTOR p0, p1, old_pos, old_look ;
	Float dist, y, h, rate, rest ;
	CAM_VIEW *now = &cam->now ;
	CAM_VIEW *to = &cam->to ;
	CAM_VIEW *base = &cam->base ;
	CAM_TURN *w = &cam->turn_to ;
	Sint32 ang ;
	Float total ;

	if( w->by_ang ) {
		if( cam->start ) {
			cam->kind_ck = 1 ;
			cam->now_calc = VIEW_POS ;
			cam->to_calc = VIEW_POS ;
			cam->step_on = 0 ;
			cam->cut = 0 ;
			cam->near_ck = 0 ;
			cam->floor_ck = 1 ;
			cam->wall_ck = 1 ;
			cam->look_ck = 0 ;
			cam->side_set = 1 ;
			cam->shake_on = 1 ;
			cam->lift_on = 0 ;
			cam->turn = 0 ;
			base->look.x = now->look.x ;
			base->look.y = now->look.y ;
			base->look.z = now->look.z ;
			base->ang.x = now->ang.x ;
			base->ang.y = now->ang.y ;
			base->ang.dist = now->ang.dist ;
			ANG_SIGN_SET( base->ang.x ) ;
			base->roll = now->roll ;
			base->fov = now->fov ;
			ROLL_WRAP( base->roll, rate ) ;
			if( w->back == 0 ) w->far = ( ( Uint16 )( view_ang - base->ang.y ) < 0x8000 ) ;
			else w->far = ( ( Uint16 )( view_ang - base->ang.y + 0x8000 ) < 0x8000 ) ;
			w->count = 0 ;
		}
		w->count ++ ;
		w->time = ( w->time <= 0 ) ? 1 : w->time ;
		p0.x = pl_info[0].x ;
		p0.y = pl_info[0].y ;
		p0.z = pl_info[0].z ;
		p1.x = pl_info[1].x ;
		p1.y = pl_info[1].y ;
		p1.z = pl_info[1].z ;
		dist = fight_dist_get( &p0, &p1, cam->dist_to, CAM_FOV, 0 ) ;
		to->ang.dist = dist ;
		if( w->back == 0 ) to->ang.y = view_ang ;
		else to->ang.y = view_ang + 0x8000 ;
		to->look.x = ( p0.x + p1.x ) * 0.5F ;
		to->look.z = ( p0.z + p1.z ) * 0.5F ;
		y = floor_y( to->look.x, to->look.z ) ;
		h = ( p0.y <= p1.y ) ? p1.y : p0.y ;
		h = ( h > y + 1.8F ) ? h - y - 1.8F : 0.0F ;
		h *= 0.5F ;
		to->look.y = y + h + CAM_HIGH ;
		if( w->far == 0 ) {
			to->pos.x = to->look.x + dist * fsca_sin( view_ang ) ;
			to->pos.z = to->look.z + dist * fsca_cos( view_ang ) ;
		}
		else {
			to->pos.x = to->look.x - dist * fsca_sin( view_ang ) ;
			to->pos.z = to->look.z - dist * fsca_cos( view_ang ) ;
		}
		h = floor_y( to->pos.x, to->pos.z ) ;
		if( y > h ) h = y ;
		y = h + CAM_HIGH ;
		to->pos.y = y ;
		total = w->time ;
		total *= 0.75F ;
		rate = w->count / total ;
		rate = MIN( rate, 1.0F ) ;
		rate = MAX( rate, 0.0F ) ;
		ang = ( Sint32 )( rate * DEG_F( 180.0F ) ) + 0x8000 ;
		rate = fsca_cos( ang ) * 0.5F + 0.5F ;
		rest = 1.0F - rate ;
		now->ang.dist = base->ang.dist * rest + to->ang.dist * rate ;
		now->look.y = base->look.y * rest + to->look.y * rate ;
		now->roll = base->roll * rest ;
		now->fov = base->fov * rest + CAM_FOV * rate ;
		total = w->time ;
		rest = total * 0.25F ;
		total *= 0.75F ;
		rate = ( w->count - rest ) / total ;
		rate = MIN( rate, 1.0F ) ;
		rate = MAX( rate, 0.0F ) ;
		ang = ( Sint32 )( rate * DEG_F( 180.0F ) ) + 0x8000 ;
		rate = fsca_cos( ang ) * 0.5F + 0.5F ;
		rest = 1.0F ;
		rest -= rate ;
		now->look.x = base->look.x * rest + to->look.x * rate ;
		now->look.z = base->look.z * rest + to->look.z * rate ;
		to->ang.y &= 0xFFFF ;
		base->ang.y &= 0xFFFF ;
		ang = to->ang.y - base->ang.y ;
		ANG_SIGN_SET( ang ) ;
		now->ang.x = base->ang.x * rest ;
		now->ang.y = ang * rate ;
		now->ang.y += base->ang.y ;
		if( w->time <= w->count ) cam->kind = CK_FIGHT ;
	}
	else {
		if( cam->start ) {
			cam->kind_ck = 1 ;
			cam->now_calc = VIEW_ANG ;
			cam->to_calc = VIEW_ANG ;
			cam->step_on = 0 ;
			cam->cut = 0 ;
			cam->near_ck = 0 ;
			cam->floor_ck = 1 ;
			cam->look_ck = 0 ;
			cam->side_set = 1 ;
			cam->shake_on = 1 ;
			cam->lift_on = 0 ;
			cam->turn = 0 ;
			base->look.x = now->look.x ;
			base->look.y = now->look.y ;
			base->look.z = now->look.z ;
			base->pos.x = now->pos.x ;
			base->pos.y = now->pos.y ;
			base->pos.z = now->pos.z ;
			base->roll = now->roll ;
			base->fov = now->fov ;
			ROLL_WRAP( base->roll, rate ) ;
			w->count = 0 ;
		}
		w->count ++ ;
		w->time = ( w->time <= 0 ) ? 1 : w->time ;
		p0.x = pl_info[0].x ;
		p0.y = pl_info[0].y ;
		p0.z = pl_info[0].z ;
		p1.x = pl_info[1].x ;
		p1.y = pl_info[1].y ;
		p1.z = pl_info[1].z ;
		dist = fight_dist_get( &p0, &p1, cam->dist_to, CAM_FOV, 0 ) ;
		to->look.x = ( p0.x + p1.x ) * 0.5F ;
		to->look.z = ( p0.z + p1.z ) * 0.5F ;
		y = floor_y( to->look.x, to->look.z ) ;
		h = ( p0.y > p1.y ) ? p0.y : p1.y ;
		h = ( h > y + 1.8F ) ? h - y - 1.8F : 0.0F ;
		h *= 0.5F ;
		to->look.y = y + h + CAM_HIGH ;
		if( w->back == 0 ) {
			to->pos.x = to->look.x + dist * fsca_sin( view_ang ) ;
			to->pos.z = to->look.z + dist * fsca_cos( view_ang ) ;
		}
		else {
			to->pos.x = to->look.x - dist * fsca_sin( view_ang ) ;
			to->pos.z = to->look.z - dist * fsca_cos( view_ang ) ;
		}
		h = floor_y( to->pos.x, to->pos.z ) ;
		if( y > h ) h = y ;
		y = h + CAM_HIGH ;
		to->pos.y = y ;
		total = w->time ;
		total *= 0.75F ;
		rate = w->count / total ;
		rate = MIN( rate, 1.0F ) ;
		rate = MAX( rate, 0.0F ) ;
		ang = ( Sint32 )( rate * DEG_F( 180.0F ) ) + 0x8000 ;
		rate = fsca_cos( ang ) * 0.5F + 0.5F ;
		rest = 1.0F - rate ;
		now->pos.x = base->pos.x * rest + to->pos.x * rate ;
		now->pos.y = base->pos.y * rest + to->pos.y * rate ;
		now->pos.z = base->pos.z * rest + to->pos.z * rate ;
		now->roll = base->roll * rest ;
		now->fov = base->fov * rest + CAM_FOV * rate ;
		total = w->time ;
		rest = total * 0.25F ;
		total *= 0.75F ;
		rate = ( w->count - rest ) / total ;
		rate = MIN( rate, 1.0F ) ;
		rate = MAX( rate, 0.0F ) ;
		ang = ( Sint32 )( rate * DEG_F( 180.0F ) ) + 0x8000 ;
		rate = fsca_cos( ang ) * 0.5F + 0.5F ;
		rest = 1.0F ;
		rest -= rate ;
		now->look.x = base->look.x * rest + to->look.x * rate ;
		now->look.y = base->look.y * rest + to->look.y * rate ;
		now->look.z = base->look.z * rest + to->look.z * rate ;
		if( w->time <= w->count ) cam->kind = CK_FIGHT ;
	}
}

/* CK_NEAR: between the two players, from the first place round one of them with no wall in the way */
static void near_main( CAMERA *cam )
{
	CAM_COUNT *w = &cam->near_time ;
	CAM_VIEW *to = &cam->to ;
	CAM_VIEW *div = &cam->div ;
	const CAM_ROUND *p ;
	Sint32 i, ang, dir, wall, wall_ang, side ;
	Float x, z, px, pz, dist, y, h, h2 ;

	cam->cut = 0 ;
	if( cam->start ) {
		cam->kind_ck = 1 ;
		cam->to_calc = cam->now_calc = VIEW_ANG ;
		cam->step_on = 1 ;
		cam->near_ck = 0 ;
		cam->floor_ck = 1 ;
		cam->wall_ck = 1 ;
		cam->look_ck = 0 ;
		cam->side_set = 1 ;
		cam->shake_on = 0 ;
		cam->lift_on = 0 ;
		cam->turn = 0 ;
		div->pos.x = div->pos.z = div->pos.y = 24.0F ;
		div->look.x = div->look.z = 4.0F ;
		div->look.y = 16.0F ;
		div->ang.x = 16 ;
		div->ang.y = 16 ;
		div->ang.z = 16 ;
		div->ang.dist = 4.0F ;
		div->fov = 16.0F ;
		div->roll = 16.0F ;
		side = cam->side ^ cam->pl ;
		side = !side ;
		px = pl_info[cam->pl].x ;
		pz = pl_info[cam->pl].z ;
		ang = ( cam->pl == 0 ) ? view_ang : view_ang + 0x8000 ;
		ang += side ? -0x4000 : 0x4000 ;
		p = near_round ;
		for( i = NEAR_ROUND_MAX ; i > 0 ; i-- ) {
			cam->cut = ( ABS( p->ang ) > 0x2000 ) ;
			dir = ( side ? p->ang : -p->ang ) + ang ;
			x = p->dist * fsca_cos( dir ) ;
			z = 0.0F - p->dist * fsca_sin( dir ) ;
			x += px ;
			z = z + pz ;
			wall = wall_near_xz( &wall_ang, &dist, x, z ) ;
			if( dist > 1.0F || !CAM_WALL_CK( wall ) ) break ;
			p++ ;
		}
		to->pos.x = x ;
		to->pos.z = z ;
		to->pos.y = floor_y( x, z ) + 0.3F ;
		to->roll = 0.0F ;
		to->fov = CAM_FOV ;
		w->count = 0 ;
	}
	to->look.x = ( pl_info[0].x + pl_info[1].x ) * 0.5F ;
	to->look.z = ( pl_info[0].z + pl_info[1].z ) * 0.5F ;
	y = floor_y( to->look.x, to->look.z ) ;
	h2 = BONE_POS_VEC[0][BONE_WAIST].y ;
	h = BONE_POS_VEC[1][BONE_WAIST].y ;
	if( h2 > h ) h = h2 ;
	h = ( h > y + 1.8F ) ? h - y - 1.8F : 0.0F ;
	h *= 0.66F ;
	to->look.y = y + h + CAM_HIGH ;
	w->count ++ ;
	if( w->count > w->time ) cam->kind = CK_FIGHT ;
}

/* CK_OPP: a player, from beside the other */
static void opp_main( CAMERA *cam )
{
	CAM_COUNT *w = &cam->opp_time ;
	CAM_VIEW *now = &cam->now ;
	VECTOR p0, p1, right, left, pos ;
	VECTOR *info, *opp, *look ;
	PL_INFO *pl0, *pl1 ;
	Sint32 ang, side, wall, wall_ang ;
	Float dist[2], y ;

	pl0 = pl_info ;
	p0.x = pl0->x ;
	p0.y = pl0->y ;
	p0.z = pl0->z ;
	pl1 = &pl_info[1] ;
	p1.x = pl1->x ;
	p1.y = pl1->y ;
	p1.z = pl1->z ;
	if( cam->pl == 0 ) {
		info = &p0 ;
		opp = &p1 ;
	}
	else {
		info = &p1 ;
		opp = &p0 ;
	}
	look = &pos ;
	look->x = info->x ;
	look->y = info->y ;
	look->z = info->z ;
	if( cam->start ) {
		cam->kind_ck = 1 ;
		cam->to_calc = cam->now_calc = VIEW_ANG ;
		cam->step_on = 0 ;
		cam->cut = 0 ;
		cam->near_ck = 0 ;
		cam->floor_ck = 1 ;
		cam->wall_ck = 0 ;
		cam->look_ck = 0 ;
		cam->side_set = 1 ;
		cam->shake_on = 1 ;
		cam->lift_on = 0 ;
		cam->turn = 0 ;
		side = ( cam->side == 0 ) ? 1 : 0 ;
		ang = fatan2( opp->z - info->z, info->x - opp->x ) ;
		if( side == cam->pl ) ang = ang + 0x4000 ;
		else ang -= 0x4000 ;
		now->pos.x = opp->x + fsca_cos( ang ) * 5.0F ;
		now->pos.z = opp->z - fsca_sin( ang ) * 5.0F ;
		now->pos.y = floor_y( now->pos.x, now->pos.z ) ;
		now->pos.y += CAM_HIGH ;
		wall = wall_near_xz( &wall_ang, &dist[0], now->pos.x, now->pos.z ) ;
		if( 0.0F > dist[0] && CAM_WALL_CK( wall ) ) {
			if( side == cam->pl ) ang += DEG( 50 ) ;
			else ang -= DEG( 50 ) ;
			now->pos.x = opp->x + fsca_cos( ang ) * 5.0F ;
			now->pos.z = opp->z - fsca_sin( ang ) * 5.0F ;
			now->pos.y = floor_y( now->pos.x, now->pos.z ) ;
			now->pos.y += CAM_HIGH ;
		}
		now->look.x = look->x ;
		now->look.z = look->z ;
		now->look.y = floor_y( now->look.x, now->look.z ) ;
		now->look.y += CAM_HIGH ;
		now->fov = CAM_FOV ;
		now->roll = 0.0F ;
		w->count = 0 ;
	}
	w->count = w->count + 1 ;
	if( w->count > w->time ) cam->kind = CK_FIGHT ;
}

/* the wall is too near beside a player to look at it from this side as it lies, and there is more room
   on the other */
Sint32 lie_wall_ck( Sint32 pl, Sint32 side )
{
	VECTOR p0, p1, right, left, *a, *b ;
	Sint32 ang, wall, wall_ang, ret ;
	Float dist[2] ;

	ret = 0 ;
	p0.x = pl_info[0].x ;
	p0.y = pl_info[0].y ;
	p0.z = pl_info[0].z ;
	p1.x = pl_info[1].x ;
	p1.y = pl_info[1].y ;
	p1.z = pl_info[1].z ;
	ang = lie_view_ang( &pl_info[pl] ) ;
	if( pl == 0 ) {
		p0.x += fsca_cos( ang ) * 5.0F ;
		p0.z -= fsca_sin( ang ) * 5.0F ;
	}
	else {
		p1.x += fsca_cos( ang ) * 5.0F ;
		p1.z -= fsca_sin( ang ) * 5.0F ;
	}
	side_pos_get( &p0, &p1, &right, &left ) ;
	if( side == 0 ) {
		a = &right ;
		b = &left ;
	}
	else {
		a = &left ;
		b = &right ;
	}
	wall = wall_near_xz( &wall_ang, &dist[0], a->x, a->z ) ;
	if( CAM_WALL_CK( wall ) ) {
		wall_near_xz( &wall_ang, &dist[1], b->x, b->z ) ;
		if( 0.0F > dist[0] && dist[1] - dist[0] > 1.5F ) ret = 1 ;
	}
	return ret ;
}

/* CK_EDGE: a fall over the stage's edge, each stage's in its own way */
static void edge_main( CAMERA *cam )
{
	if( cam->start ) {
		if( pl_info[0].edge_drop != 0 && pl_info[1].edge_drop != 0 ) cam->edge.pl = PL_MAX ;
		else if( pl_info[0].edge_drop != 0 ) cam->edge.pl = 0 ;
		else cam->edge.pl = 1 ;
		if( fight_stat == FS_REPLAY ) cam->edge.pl = replay_now->edge_pl ;
		cam->edge.step = 0 ;
		cam->edge.step_old = -1 ;
		switch( STG_NOW ) {
		case STG_BLUE_CAVE :
			cam->edge.kind = EK_CAVE ;
			break ;
		case STG_DEATH_VALLEY :
			cam->edge.kind = EK_VALLEY ;
			break ;
		case STG_OPERA2 :
			cam->edge.kind = EK_OPERA ;
			break ;
		case STG_CHURCH2 :
			cam->edge.kind = EK_CHURCH ;
			if( ACT_STRUCK_CK( pl_info[0].act ) && ACT_STRUCK_CK( pl_info[1].act ) ) cam->edge.pl = PL_MAX ;
			else if( ACT_STRUCK_CK( pl_info[0].act ) ) cam->edge.pl = 0 ;
			else cam->edge.pl = 1 ;
			break ;
		case STG_WATER_FALL :
		case STG_WATER_FALL_NIGHT :
			cam->edge.kind = EK_WATER ;
			break ;
		case STG_SPIRAL :
			cam->edge.kind = EK_SPIRAL ;
			break ;
		case STG_DRAGON_HILLS :
			cam->edge.kind = EK_HILLS ;
			break ;
		default :
			cam->edge.kind = EK_NONE ;
			break ;
		}
	}
	switch( cam->edge.kind ) {
	case EK_CHURCH :
		edge_church_main( cam ) ;
		break ;
	case EK_OPERA :
		edge_opera_main( cam ) ;
		break ;
	case EK_HILLS :
		edge_hills_main( cam ) ;
		break ;
	case EK_CAVE :
		edge_cave_main( cam ) ;
		break ;
	case EK_WATER :
		edge_water_main( cam ) ;
		break ;
	case EK_SPIRAL :
		edge_spiral_main( cam ) ;
		break ;
	case EK_VALLEY :
		edge_valley_main( cam ) ;
		break ;
	default :
		cam->kind = CK_FIGHT ;
		break ;
	}
	if( cam->kind == CK_FIGHT ) if( fight_stat == FS_REPLAY ) if( STG_NOW != STG_DRAGON_HILLS ) cam->kind = CK_REPLAY ;
}

enum {
	CHURCH_OTHER,		/* the other, from where the next partner stands, until the first is down */
	CHURCH_FALLEN,		/* the one who fell */
	CHURCH_AFTER,		/* the other coming after, as at first */
	CHURCH_END
} ;

/* how high over the floor it is seen from, and how wide */
#define CHURCH_HIGH		0.2F
#define CHURCH_FOV		60.0F

/* STG_CHURCH2's: from where the next partner stands, then at where the one who fell comes down, from the
   floor there, then from the partner's place again */
static void edge_church_main( CAMERA *cam )
{
	CAM_EDGE *w = &cam->edge ;
	Sint32 ang, off ;
	PL_INFO *p ;
	Sint16 pl, opp ;

	pl = w->pl & 1 ;
	opp = pl ^ 1 ;
	ang = ( pl == 0 ) ? view_ang + 0x8000 : view_ang ;
	if( cam->start ) {
		cam->kind_ck = 1 ;
		cam->to_calc = cam->now_calc = VIEW_ANG ;
		cam->step_on = 0 ;
		cam->cut = 1 ;
		cam->near_ck = 0 ;
		cam->floor_ck = 1 ;
		cam->wall_ck = 0 ;
		cam->look_ck = 0 ;
		cam->side_set = 1 ;
		cam->shake_on = 1 ;
		cam->lift_on = 0 ;
		cam->turn = 0 ;
	}
	if( w->step != w->step_old ) {
		w->work = 0 ;
		switch( w->step ) {
		case CHURCH_OTHER :
			cam->now.pos.x = tag_pos[pl].x ;
			cam->now.pos.z = tag_pos[pl].z ;
			cam->now.pos.y = floor_y( cam->now.pos.x, cam->now.pos.z ) + CHURCH_HIGH ;
			cam->now.look.x = pl_info[opp].x ;
			cam->now.look.x += fsca_cos( ang ) * 3.25F ;
			cam->now.look.z = pl_info[opp].z ;
			cam->now.look.z -= fsca_sin( ang ) * 3.25F ;
			cam->now.look.y = pl_info[opp].y ;
			cam->now.roll = ( 0.0F < cam->now.pos.x ) ? 15.0F : -15.0F ;
			cam->base.roll = ( 0.0F < cam->now.pos.x ) ? -0.3F : 0.3F ;
			cam->now.fov = CHURCH_FOV ;
			break ;
		case CHURCH_FALLEN :
			cam->now.look.x = pl_info[pl].x ;
			cam->now.look.x -= fsca_cos( ang ) * 2.0F ;
			cam->now.look.z = pl_info[pl].z ;
			cam->now.look.z += fsca_sin( ang ) * 2.0F ;
			cam->now.look.y = 1.75F ;
			cam->now.fov = CAM_FOV ;
			cam->now.roll = 0.0F ;
			off = ( cam->now.look.x > 0.0F ) ? DEG( 15 ) : -DEG( 15 ) ;
			cam->now.pos.x = cam->now.look.x + fsca_cos( ang + off ) * 5.0F ;
			cam->now.pos.z = cam->now.look.z - fsca_sin( ang + off ) * 5.0F ;
			cam->now.pos.y = 1.75F ;
			cam->cut = 0 ;
			break ;
		case CHURCH_AFTER :
			cam->now.pos.x = tag_pos[pl].x ;
			cam->now.pos.z = tag_pos[pl].z ;
			cam->now.pos.y = floor_y( cam->now.pos.x, cam->now.pos.z ) + CHURCH_HIGH ;
			cam->now.look.x = pl_info[opp].x ;
			cam->now.look.z = pl_info[opp].z ;
			cam->now.look.y = pl_info[opp].y ;
			cam->now.fov = CHURCH_FOV ;
			cam->now.roll = 0.0F ;
			cam->cut = 1 ;
			break ;
		}
		w->step_old = w->step ;
	}
	p = pl_info ;
	switch( w->step ) {
	case CHURCH_OTHER :
		cam->now.roll += cam->base.roll ;
		cam->now.roll = MIN( cam->now.roll, 20.0F ) ;
		cam->now.roll = MAX( cam->now.roll, -20.0F ) ;
		if( 3.5F > pl_info[pl].y ) w->step ++ ;
		break ;
	case CHURCH_FALLEN :
		if( w->work > 32 && p[opp].life > 0 ) {
			w->step ++ ;
			if( 12.5F > pl_info[opp].y ) w->step ++ ;
		}
		break ;
	case CHURCH_AFTER :
		if( 3.5F > p[opp].y ) w->step ++ ;
		break ;
	case CHURCH_END :
		cam->kind = CK_FIGHT ;
		break ;
	}
	w->work ++ ;
}

enum {
	OPERA_START,
	OPERA_ROUND
} ;

/* STG_OPERA2's: goes round between the two */
static void edge_opera_main( CAMERA *cam )
{
	CAM_VIEW *now = &cam->now ;
	CAM_VIEW *base = &cam->base ;
	CAM_EDGE *w = &cam->edge ;
	PL_INFO *info, *opp ;
	Sint32 ang ;
	Sint16 pl, opp_pl ;

	pl = w->pl & 1 ;
	opp_pl = pl ^ 1 ;
	ang = ( pl == 0 ) ? view_ang + 0x8000 : view_ang ;
	info = &pl_info[pl] ;
	opp = &pl_info[opp_pl] ;
	if( cam->start ) {
		cam->kind_ck = 1 ;
		cam->to_calc = cam->now_calc = VIEW_POS ;
		cam->step_on = 0 ;
		cam->cut = 1 ;
		cam->near_ck = 0 ;
		cam->floor_ck = 1 ;
		cam->wall_ck = 0 ;
		cam->look_ck = 0 ;
		cam->side_set = 1 ;
		cam->shake_on = 1 ;
		cam->lift_on = 0 ;
		cam->turn = 0 ;
	}
	now->look.x = ( opp->x - info->x ) * 0.25F ;
	now->look.x += info->x ;
	now->look.z = ( opp->z - info->z ) * 0.25F ;
	now->look.z += info->z ;
	if( w->step_old != w->step ) {
		switch( w->step ) {
		case OPERA_START :
			now->look.y = floor_y( now->look.x, now->look.z ) ;
			now->look.y += 1.5F ;
			now->roll = 0.0F ;
			now->fov = 45.0F ;
			now->ang.dist = 5.0F ;
			now->ang.x = -DEG( 15 ) ;
			now->ang.y = 0x4000 + ang ;
			base->ang.y = ( 0.0F < info->x ) ? -91 : 91 ;		/* half a degree a frame */
			break ;
		case OPERA_ROUND :
			now->look.y = floor_y( now->look.x, now->look.z ) ;
			now->look.y += 1.5F ;
			now->ang.y = 0x4000 + ang ;
			break ;
		}
		w->step_old = w->step ;
	}
	now->ang.y += base->ang.y ;
	if( w->step == OPERA_START ) w->step ++ ;
	if( floor_y( opp->x, opp->z ) - 1.0F > opp->y ) cam->kind = CK_FIGHT ;
}

enum {
	HILLS_PARTNER,		/* from where the next partner stands */
	HILLS_OTHER,		/* the other, from the side with no wall near, then from above */
	HILLS_FALLEN		/* from the ground beside the one who fell */
} ;

/* STG_DRAGON_HILLS's: from where the next partner stands, or from the ground beside the one who fell.
   HILLS_OTHER is never come to */
static void edge_hills_main( CAMERA *cam )
{
	CAM_VIEW *now = &cam->now ;
	CAM_EDGE *w = &cam->edge ;
	PL_INFO *info, *opp ;
	Sint32 ang, ck, side, wall, wall_ang ;
	Sint16 pl, opp_pl ;
	Float dist[2], y, len ;

	pl = w->pl & 1 ;
	opp_pl = pl ^ 1 ;
	ang = ( pl == 0 ) ? view_ang + 0x8000 : view_ang ;
	info = &pl_info[pl] ;
	opp = &pl_info[opp_pl] ;
	if( cam->start ) {
		cam->kind_ck = 1 ;
		cam->to_calc = cam->now_calc = VIEW_POS ;
		cam->step_on = 0 ;
		cam->cut = 0 ;
		cam->near_ck = 0 ;
		cam->floor_ck = 0 ;
		cam->wall_ck = 0 ;
		cam->look_ck = 0 ;
		cam->side_set = 1 ;
		cam->shake_on = 1 ;
		cam->lift_on = 0 ;
		cam->turn = 0 ;
		now->roll = 0.0F ;
		now->fov = CAM_FOV ;
		ck = 0 ;
		if( w->pl >= PL_MAX ) ck = 1 ;
		else {
			len = len_xz( info->x, info->z, tag_pos[pl].x, tag_pos[pl].z ) ;
			if( 0.5F > len ) ck = 1 ;
		}
		if( ck ) w->step = HILLS_FALLEN ;
		else w->step = HILLS_PARTNER ;
		w->work = 0 ;
	}
	if( w->step_old != w->step ) {
		switch( w->step ) {
		case HILLS_PARTNER :
			cam->to_calc = cam->now_calc = VIEW_ANG ;
			now->look.x = info->x ;
			now->look.y = info->y ;
			now->look.z = info->z ;
			now->pos.x = tag_pos[pl].x ;
			now->pos.z = tag_pos[pl].z ;
			now->pos.y = floor_y( now->pos.x, now->pos.z ) ;
			now->pos.y += 0.3F ;
			now->fov = 45.0F ;
			now->pos.x += -2.0F ;
			now->pos.z += 6.0F ;
			break ;
		case HILLS_OTHER :
			now->look.x = info->x ;
			now->look.y = info->y ;
			now->look.z = info->z ;
			now->ang.x = -DEG( 10 ) ;
			now->ang.y = side = ang + 0x4000 ;
			now->ang.dist = 10.0F ;
			now->ang.y += 0x2000 ;
			view_pos_set( cam ) ;
			wall = wall_near_xz( &wall_ang, &dist[0], cam->now.pos.x, cam->now.pos.z ) ;
			if( CAM_WALL_CK( wall ) ) {
				now->ang.y -= 0x4000 ;
				view_pos_set( cam ) ;
				wall_near_xz( &wall_ang, &dist[1], cam->now.pos.x, cam->now.pos.z ) ;
				if( dist[0] > dist[1] ) now->ang.y += 0x4000 ;
			}
			else now->ang.y += ( nlRand() & 1 ) ? 0 : -0x2000 ;
			cam->to_calc = cam->now_calc = VIEW_POS ;
			cam->step_on = 0 ;
			now->ang.y = now->ang.y - ang - 0x4000 ;
			ANG_SIGN_SET( now->ang.y ) ;
			if( now->ang.y > 0 ) now->ang.y = DEG( 30 ) ;
			else now->ang.y = -DEG( 30 ) ;
			now->ang.y += side ;
			break ;
		case HILLS_FALLEN :
			cam->to_calc = cam->now_calc = VIEW_ANG ;
			cam->step_on = 0 ;
			now->fov = 45.0F ;
			now->look.x = info->x ;
			now->look.y = info->y ;
			now->look.z = info->z ;
			now->pos.x = info->x + -2.0F ;
			now->pos.z = info->z + 5.0F ;
			now->pos.y = floor_y( info->x, info->z ) ;
			now->pos.y += 0.3F ;
			break ;
		}
		w->step_old = w->step ;
	}
	switch( w->step ) {
	case HILLS_PARTNER :
		w->work ++ ;
		if( !ACT_HIT_CK( opp->act ) && opp->move == MOVE_EDGE_FOLLOW && w->work > 30 ) {
			cam->kind = CK_FIGHT ;
			cam->cut = 0 ;
		}
		if( floor_y( opp->x, opp->z ) + 1.5F > opp->y ) cam->kind = CK_FIGHT ;
		break ;
	case HILLS_OTHER :
		now->look.x = opp->x ;
		now->look.y = opp->y ;
		now->look.z = opp->z ;
		now->ang.x = 0x2000 ;
		now->ang.dist = 6.0F ;
		if( floor_y( opp->x, opp->z ) + 1.5F > opp->y ) cam->kind = CK_FIGHT ;
		view_pos_set( cam ) ;
		wall = wall_near_xz( &wall_ang, &dist[0], cam->now.pos.x, cam->now.pos.z ) ;
		if( CAM_WALL_CK( wall ) ) {
			if( 0.0F > dist[0] ) cam->kind = CK_FIGHT ;
		}
		break ;
	case HILLS_FALLEN :
		now->look.y = opp->y ;
		if( floor_y( opp->x, opp->z ) + 1.5F > opp->y ) cam->kind = CK_FIGHT ;
		break ;
	}
}

enum {
	CAVE_CORNER,		/* from towards the corner */
	CAVE_MIDDLE = 2		/* from towards the middle */
} ;

/* STG_BLUE_CAVE's: the middle of the two, from towards one corner of the stage, or in its second part
   from towards the middle */
static void edge_cave_main( CAMERA *cam )
{
	CAM_EDGE *w = &cam->edge ;
	PL_INFO *opp ;
	Sint16 pl, opp_pl ;
	VECTOR mid, v ;
	Float h, y ;

	pl = w->pl & 1 ;
	opp_pl = pl ^ 1 ;
	opp = &pl_info[opp_pl] ;
	w = &cam->edge ;
	mid.x = pl_info[0].x + pl_info[1].x ;
	mid.y = pl_info[0].y + pl_info[1].y ;
	mid.z = pl_info[0].z + pl_info[1].z ;
	mid.x *= 0.5F ;
	mid.y *= 0.5F ;
	mid.z *= 0.5F ;
	h = MAX( pl_info[0].y, pl_info[1].y ) ;
	if( cam->start ) {
		cam->kind_ck = 1 ;
		cam->to_calc = cam->now_calc = VIEW_ANG ;
		cam->step_on = 0 ;
		cam->cut = 1 ;
		cam->near_ck = 0 ;
		cam->floor_ck = 1 ;
		cam->wall_ck = 0 ;
		cam->look_ck = 0 ;
		cam->side_set = 1 ;
		cam->shake_on = 1 ;
		cam->lift_on = 0 ;
		cam->turn = 0 ;
		if( stg_part ) w->step = CAVE_MIDDLE ;
		else w->step = CAVE_CORNER ;
	}
	if( w->step_old != w->step ) {
		switch( w->step ) {
		case CAVE_CORNER :
			cam->now.look.x = mid.x ;
			cam->now.look.z = mid.z ;
			cam->now.look.y = h ;
			v.x = -mid.x + 5.0F ;
			v.y = 0.0F ;
			v.z = -mid.z + 5.0F ;
			nlScaleUnitVector( &v, &v, 7.5F ) ;
			cam->now.pos.x = cam->now.look.x + v.x ;
			cam->now.pos.z = cam->now.look.z + v.z ;
			y = floor_y( mid.x, mid.z ) ;
			cam->now.pos.y = y + 0.5F ;
			cam->now.roll = 0.0F ;
			cam->now.fov = 45.0F ;
			cam->cut = 1 ;
			break ;
		case CAVE_MIDDLE :
			break ;
		}
		w->step_old = w->step ;
	}
	switch( w->step ) {
	case CAVE_CORNER :
		cam->now.look.x = mid.x ;
		cam->now.look.z = mid.z ;
		cam->now.look.y = mid.y ;
		cam->now.look.y = h ;
		v.x = -mid.x + 5.0F ;
		v.y = 0.0F ;
		v.z = -mid.z + 5.0F ;
		nlScaleUnitVector( &v, &v, 7.5F ) ;
		cam->now.pos.x = cam->now.look.x + v.x ;
		cam->now.pos.z = cam->now.look.z + v.z ;
		y = floor_y( mid.x, mid.z ) ;
		cam->now.pos.y = y + 0.5F ;
		cam->now.roll = 0.0F ;
		cam->now.fov = 45.0F ;
		cam->cut = 0 ;
		if( 1.5F > opp->y - floor_y( opp->x, opp->z ) ) cam->kind = CK_FIGHT ;
		break ;
	case CAVE_MIDDLE :
		cam->now.look.x = mid.x ;
		cam->now.look.y = mid.y ;
		cam->now.look.z = mid.z ;
		v.x = -mid.x + 0.0F ;
		v.y = 0.0F ;
		v.z = -mid.z + 0.0F ;
		nlScaleUnitVector( &v, &v, 7.5F ) ;
		cam->now.pos.x = cam->now.look.x + v.x ;
		cam->now.pos.z = cam->now.look.z + v.z ;
		y = floor_y( mid.x, mid.z ) ;
		cam->now.pos.y = y + 0.3F ;
		cam->now.roll = 0.0F ;
		cam->now.fov = 45.0F ;
		cam->cut = 1 ;
		if( 3.0F > mid.y - floor_y( mid.x, mid.z ) ) cam->kind = CK_FIGHT ;
		break ;
	}
}

enum {
	WATER_PARTNER,		/* from where the next partner stands */
	WATER_OTHER,		/* the other, from the ground further in */
	WATER_FALLEN,		/* the one who fell, from above */
	WATER_BEHIND		/* the other, from behind the one who fell */
} ;

/* STG_WATER_FALL's, by day and by night: from where the next partner stands, or from above the one who falls, then
   from the ground */
static void edge_water_main( CAMERA *cam )
{

	CAM_VIEW *div = &cam->div ;
	CAM_EDGE *w = &cam->edge ;
	PL_INFO *info, *opp ;
	VECTOR v ;
	Sint16 pl, opp_pl ;
	Float y, len ;

	pl = w->pl & 1 ;
	opp_pl = pl ^ 1 ;
	info = &pl_info[pl] ;
	opp = &pl_info[opp_pl] ;
	if( cam->start ) {
		cam->kind_ck = 1 ;
		cam->to_calc = cam->now_calc = VIEW_ANG ;
		cam->step_on = 0 ;
		cam->cut = 0 ;
		cam->near_ck = 0 ;
		cam->floor_ck = 1 ;
		cam->wall_ck = 0 ;
		cam->look_ck = 0 ;
		cam->side_set = 1 ;
		cam->shake_on = 1 ;
		cam->lift_on = 0 ;
		cam->turn = 0 ;
		w->step = WATER_PARTNER ;
		if( w->pl == PL_MAX ) w->step = WATER_OTHER ;
		else {
			len = len_xz( info->x, info->z, tag_pos[pl].x, tag_pos[pl].z ) ;
			if( 0.5F > len ) w->step = WATER_FALLEN ;
		}
		w->work = 0 ;
	}
	cam->cut = 0 ;
	if( w->step_old != w->step ) {
		switch( w->step ) {
		case WATER_PARTNER :
			cam->to_calc = cam->now_calc = VIEW_ANG ;
			cam->step_on = 0 ;
			v.x = tag_pos[pl].x - opp->x ;
			v.z = tag_pos[pl].z - opp->z ;
			v.y = 0.0F ;
			nlScaleUnitVector( &v, &v, 10.0F ) ;
			cam->now.pos.x = tag_pos[pl].x ;
			cam->now.pos.z = tag_pos[pl].z ;
			cam->now.pos.x += v.x * 0.66F ;
			cam->now.pos.z += v.z * 0.66F ;
			y = floor_y( cam->now.pos.x, cam->now.pos.z ) ;
			cam->now.pos.y = floor_y( cam->now.pos.x, cam->now.pos.z ) + 0.2F ;
			cam->now.look.x = opp->x ;
			cam->now.look.y = opp->y ;
			cam->now.look.z = opp->z ;
			cam->now.roll = 0.0F ;
			cam->base.roll = 0.0F ;
			cam->now.fov = 60.0F ;
			cam->now.look.x -= v.x * 0.33F ;
			cam->now.look.z -= v.z * 0.33F ;
			cam->now.look.y = y + ( opp->y - y ) * 0.66F ;
			break ;
		case WATER_OTHER :
			cam->step_on = 1 ;
			div->look.x = div->look.z = 4.0F ;
			div->look.y = 0.0F ;
			div->pos.x = div->pos.z = div->pos.y = 0.0F ;
			div->fov = 0.0F ;
			div->roll = 0.0F ;
			cam->now.roll = 0.0F ;
			cam->cut = 1 ;
			break ;
		case WATER_FALLEN :
			cam->to_calc = cam->now_calc = VIEW_POS ;
			cam->step_on = 0 ;
			cam->now.roll = 0.0F ;
			cam->now.fov = 60.0F ;
			cam->now.ang.x = DEG( 70 ) ;
			cam->now.ang.y = -0x38E4 ;		/* -80 degrees */
			cam->now.ang.dist = 3.5F ;
			break ;
		case WATER_BEHIND :
			cam->to_calc = cam->now_calc = VIEW_ANG ;
			cam->step_on = 0 ;
			v.x = info->x - opp->x ;
			v.z = info->z - opp->z ;
			v.y = 0.0F ;
			nlScaleUnitVector( &v, &v, 10.0F ) ;
			cam->now.pos.x = info->x ;
			cam->now.pos.z = info->z ;
			cam->now.pos.x += v.x ;
			cam->now.pos.z += v.z ;
			cam->now.pos.y = floor_y( cam->now.pos.x, cam->now.pos.z ) + 0.2F ;
			cam->now.look.x = opp->x ;
			cam->now.look.y = opp->y ;
			cam->now.look.z = opp->z ;
			cam->now.roll = 0.0F ;
			cam->base.roll = 0.0F ;
			cam->now.fov = 60.0F ;
			break ;
		}
		w->step_old = w->step ;
	}
	switch( w->step ) {
	case WATER_PARTNER :
		cam->cut = 1 ;
		break ;
	case WATER_OTHER :
		cam->to.look.x = opp->x ;
		cam->to.look.y = cam->now.look.y = opp->y ;
		cam->to.look.z = opp->z ;
		v.x = opp->x ;
		v.y = 0.0F ;
		v.z = opp->z ;
		nlScaleUnitVector( &v, &v, 8.0F ) ;
		cam->to.pos.x = cam->now.pos.x = opp->x - v.x ;
		cam->to.pos.z = cam->now.pos.z = opp->z - v.z ;
		cam->to.pos.y = cam->now.pos.y = floor_y( cam->now.pos.x, cam->now.pos.z ) + 0.2F ;
		break ;
	case WATER_FALLEN :
		cam->now.look.x = info->x ;
		cam->now.look.y = info->y ;
		cam->now.look.z = info->z ;
		cam->now.ang.y += -91 ;
		v.x = info->x ;
		v.z = info->z ;
		v.y = info->y ;
		if( 3.0F > v.y - floor_y( v.x, v.z ) ) w->step = WATER_BEHIND ;
		break ;
	case WATER_BEHIND :
		v.x = opp->x ;
		v.z = opp->z ;
		v.y = opp->y ;
		if( 4.0F > v.y - floor_y( v.x, v.z ) ) {
			cam->kind = CK_FIGHT ;
			cam->cut = 1 ;
		}
		break ;
	}
	v.x = opp->x ;
	v.z = opp->z ;
	v.y = ( pl_info[0].y + pl_info[1].y ) * 0.5F ;
	if( 2.0F > v.y - floor_y( v.x, v.z ) ) cam->kind = CK_FIGHT ;
}

/* STG_SPIRAL's: the one it follows, from the side of the stage's middle, slantwise */
static void edge_spiral_main( CAMERA *cam )
{
	CAM_EDGE *w = &cam->edge ;
	CAM_VIEW *now = &cam->now ;
	CAM_VIEW *div = &cam->div ;
	PL_INFO *opp ;
	Sint16 pl, opp_pl ;
	Sint32 ang ;
	Float h ;

	pl = w->pl & 1 ;
	opp_pl = pl ^ 1 ;
	opp = &pl_info[opp_pl] ;
	if( cam->start ) {
		cam->kind_ck = 1 ;
		cam->to_calc = cam->now_calc = VIEW_ANG ;
		cam->step_on = 1 ;
		cam->cut = 0 ;
		cam->near_ck = 0 ;
		cam->floor_ck = 1 ;
		cam->wall_ck = 1 ;
		cam->look_ck = 0 ;
		cam->side_set = 1 ;
		cam->shake_on = 1 ;
		cam->lift_on = 0 ;
		cam->turn = 0 ;
		div->look.x = div->look.z = 4.0F ;
		div->look.y = 0.0F ;
		div->pos.x = div->pos.z = div->pos.y = 0.0F ;
		div->fov = 0.0F ;
		div->roll = 0.0F ;
		now->roll = 0.0F ;
		now->fov = CAM_FOV ;
		if( 0.0F < opp->z ) {
			if( 0.0F < opp->x ) ang = 0x6000 ;
			else ang = 0x2000 ;
		}
		else {
			if( 0.0F < opp->x ) ang = 0xA000 ;
			else ang = 0xE000 ;
		}
		ang -= 0xC000 ;
		w->work = ang ;
	}
	cam->to.look.x = opp->x ;
	cam->to.look.y = cam->now.look.y = opp->y ;
	cam->to.look.z = opp->z ;
	ang = w->work + 0xC000 ;
	h = opp->y - floor_y( opp->x, opp->z ) ;
	h *= 0.75F ;
	h += 3.0F ;
	now->pos.x = opp->x + h * fsca_cos( ang ) ;
	now->pos.z = opp->z - h * fsca_sin( ang ) ;
	now->pos.y = floor_y( now->pos.x, now->pos.z ) ;
	now->pos.y += 1.25F ;
	cam->to.pos.x = now->pos.x ;
	cam->to.pos.y = now->pos.y ;
	cam->to.pos.z = now->pos.z ;
	if( 2.0F > opp->y - floor_y( opp->x, opp->z ) ) cam->kind = CK_FIGHT ;
}

/* STG_DEATH_VALLEY's: the one it follows, from further out than it is */
static void edge_valley_main( CAMERA *cam )
{
	CAM_EDGE *w = &cam->edge ;
	CAM_VIEW *now = &cam->now ;
	CAM_VIEW *div = &cam->div ;
	PL_INFO *opp ;
	Sint32 view, ang, diff ;
	Sint16 pl, opp_pl ;
	Float h ;

	pl = w->pl & 1 ;
	opp_pl = pl ^ 1 ;
	opp = &pl_info[opp_pl] ;
	view = ( opp_pl == 0 ) ? view_ang : view_ang + 0x8000 ;
	if( cam->start ) {
		cam->kind_ck = 1 ;
		cam->now_calc = VIEW_ANG ;
		cam->to_calc = VIEW_ANG ;
		cam->step_on = 1 ;
		cam->cut = 0 ;
		cam->near_ck = 0 ;
		cam->floor_ck = 1 ;
		cam->wall_ck = 1 ;
		cam->look_ck = 0 ;
		cam->side_set = 1 ;
		cam->shake_on = 1 ;
		cam->lift_on = 0 ;
		cam->turn = 0 ;
		div->look.x = div->look.z = 4.0F ;
		div->look.y = 0.0F ;
		div->pos.x = div->pos.z = div->pos.y = 0.0F ;
		div->fov = 0.0F ;
		div->roll = 0.0F ;
		now->roll = 0.0F ;
		now->fov = CAM_FOV ;
		ang = fatan2( 0.0F - opp->z, opp->x ) ;
		diff = view - ang ;
		ANG_SIGN_SET( diff ) ;
		ang += ( diff > 0 ) ? -DEG( 30 ) : DEG( 30 ) ;
		ang += 0x4000 ;
		w->work = ang ;
		cam->cut = 1 ;
	}
	else cam->cut = 0 ;
	cam->to.look.x = opp->x ;
	cam->to.look.y = opp->y ;
	cam->to.look.z = opp->z ;
	cam->now.look.y = opp->y ;
	ang = w->work + 0xC000 ;
	h = opp->y - floor_y( opp->x, opp->z ) ;
	h *= 0.75F ;
	h += 3.0F ;
	now->pos.x = opp->x + h * fsca_cos( ang ) ;
	now->pos.z = opp->z - h * fsca_sin( ang ) ;
	now->pos.y = floor_y( now->pos.x, now->pos.z ) ;
	now->pos.y += 1.25F ;
	cam->to.pos.x = now->pos.x ;
	cam->to.pos.y = now->pos.y ;
	cam->to.pos.z = now->pos.z ;
	if( 1.5F > opp->y - floor_y( opp->x, opp->z ) ) cam->kind = CK_FIGHT ;
}

/* CK_ROUND: goes round a player, from the side of the stage's middle, until it has come down */
static void round_main( CAMERA *cam )
{
	CAM_VIEW *now, *base ;
	PL_INFO *info ;
	Sint32 one, ang ;

	cam->cut = 0 ;
	now = &cam->now ;
	base = &cam->base ;
	info = &pl_info[cam->pl] ;
	if( cam->start ) {
		cam->kind_ck = 1 ;
		cam->to_calc = cam->now_calc = VIEW_POS ;
		cam->step_on = 0 ;
		cam->cut = 1 ;
		cam->near_ck = 0 ;
		cam->floor_ck = 1 ;
		cam->wall_ck = 0 ;
		cam->look_ck = 0 ;
		cam->side_set = 1 ;
		cam->shake_on = 1 ;
		cam->lift_on = 0 ;
		cam->turn = 0 ;
		ang = fatan2( info->x, info->z ) ;
		now->ang.y = ang + 0x8000 ;
		now->ang.x = -DEG( 15 ) ;
		now->ang.dist = 6.0F ;
		one = ( cam->pl == 0 ) ;
		now->ang.y += one ? -DEG( 60 ) : DEG( 60 ) ;
		base->ang.y = one ? 72 : -72 ;
	}
	now->look.x = info->x ;
	now->look.y = info->y ;
	now->look.z = info->z ;
	now->ang.y += base->ang.y ;
	ease_ang( &cam->now.ang.x, 0, 0, 32, 182 ) ;
	if( 3.0F > info->y ) cam->kind = CK_FIGHT ;
}

/* CK_HIT: as the picture was, until both players are hit at once, though neither was surely meant. Nothing
   asks for it */
static void hit_view_main( CAMERA *cam )
{
	PL_INFO *info ;
	Sint8 free[PL_MAX], *p ;
	Sint32 i, on ;

	info = pl_info ;
	p = free ;
	for( i = PL_MAX ; i > 0 ; i--, info++, p++ ) {
		*p = ACT_HIT_CK( info->act ) ? 0 : 1 ;
	}
	on = ( free[0] || free[1] ) ;
	if( cam->start ) {
		cam->kind_ck = 1 ;
		cam->to_calc = VIEW_ANG ;
		cam->now_calc = VIEW_ANG ;
		cam->side_set = 1 ;
		cam->step_on = 1 ;
		cam->lift_on = 0 ;
		if( cam->wall_ck ) {
			cam->now.pos.x = cam->disp.pos.x ;
			cam->now.pos.z = cam->disp.pos.z ;
		}
		cam->near_ck = 1 ;
		cam->near = 0 ;
		cam->floor_ck = 1 ;
		cam->wall_ck = 0 ;
		cam->look_ck = 0 ;
		cam->shake_on = 1 ;
		cam->turn = 0 ;
		cam->unk_22A = 0 ;
	}
	else cam->cut = 0 ;
	if( on == 0 ) cam->kind = CK_FIGHT ;
}

/* CK_REPLAY: goes round the two, a new way each time, and off to another side when a wall comes near */
static void replay_view_main( CAMERA *cam )
{
	CAM_VIEW *now, *to, *base, *div, *old ;
	PL_INFO *info, *opp ;
	Sint32 i, j, no, pl, view, off, ang, line, wall, wall_ang, tmp ;
	Float len[PL_MAX], dist, near, least, best ;
	Sint16 pushed ;

	cam->cut = 0 ;
	pushed = ( wall_pushed[0] || wall_pushed[1] ) ;
	pushed = ( pushed && !cam->pushed ) ;
	now = &cam->now ;
	to = &cam->to ;
	base = &cam->base ;
	div = &cam->div ;
	old = &cam->old ;
	if( win_pl > 1 ) return ;
	if( fight_stat == FS_RESULT && cam->stat_old != FS_RESULT ) cam->cut = 1 ;
	if( pl_info[0].entry == pl_info[1].entry ) pl = win_pl ;
	else if( pl_info[0].entry == 0 ) pl = 1 ;
	else pl = 0 ;
	info = &pl_info[pl] ;
	opp = &pl_info[pl ^ 1] ;
	tmp = ( pl == 0 ) ? view_ang : view_ang + 0x8000 ;
	view = tmp ;		/* the copy does nothing; forced */
	base->ang.x += 0x8000 ;
	base->ang.y += 0x8000 ;
	to->ang.x += 0x8000 ;
	to->ang.y += 0x8000 ;
	base->ang.x &= 0xFFFF ;
	base->ang.y &= 0xFFFF ;
	to->ang.x &= 0xFFFF ;
	to->ang.y &= 0xFFFF ;
	base->ang.x -= 0x8000 ;
	base->ang.y -= 0x8000 ;
	to->ang.x -= 0x8000 ;
	to->ang.y -= 0x8000 ;
	if( cam->start ) {
		cam->kind_ck = 1 ;
		cam->to_calc = cam->now_calc = VIEW_POS ;
		cam->step_on = 1 ;
		cam->cut = 1 ;
		cam->near_ck = 0 ;
		cam->floor_ck = 1 ;
		cam->wall_ck = 1 ;
		cam->look_ck = 0 ;
		cam->side_set = 1 ;
		cam->shake_on = 1 ;
		cam->lift_on = 0 ;
		cam->turn = 0 ;
		div->look.x = div->look.z = 4.0F ;
		div->look.y = 16.0F ;
		div->ang.x = 16 ;
		div->ang.y = 16 ;
		div->ang.z = 16 ;
		div->ang.dist = 4.0F ;
		div->fov = 16.0F ;
		div->roll = 16.0F ;
		to->ang.x = ( nlRand() & 1 ) ? DEG( 15 ) : -DEG( 5 ) ;
		to->ang.dist = 3.0F ;
		to->ang.y = ( pl == 0 ) ? view_ang : view_ang + 0x8000 ;
		to->ang.y -= 0x4000 ;
		to->ang.y += ( nlRand() & 1 ) ? 0x2000 : -0x2000 ;
		base->ang.x = ( to->ang.x > 0 ) ? 18 : -18 ;
		base->ang.y = ( nlRand() & 1 ) ? 109 : -109 ;
	}
	to->look.x = ( opp->x - info->x ) * 0.25F ;
	to->look.z = ( opp->z - info->z ) * 0.25F ;
	to->look.x += info->x ;
	to->look.z += info->z ;
	to->look.y = floor_y( to->look.x, to->look.z ) + CAM_HIGH ;
	to->ang.x += base->ang.x ;
	if( to->ang.x > DEG( 20 ) ) base->ang.x = -18 ;
	if( to->ang.x < -DEG( 5 ) ) base->ang.x = 18 ;
	to->ang.y += base->ang.y ;
	line = ( Uint16 )view ;
	ang = to->ang.y ;
	ang += 0x4000 ;
	ang &= 0xFFFF ;
	off = ( Uint16 )( ang - line + 0x8000 ) ;
	off -= 0x8000 ;
	if( ABS( off ) >= DEG( 150 ) ) base->ang.x = 72 ;
	to->ang.x = MIN( to->ang.x, DEG( 20 ) ) ;
	to->ang.x = MAX( to->ang.x, -DEG( 5 ) ) ;
	now->look.x = to->look.x ;
	now->look.y = to->look.y ;
	now->look.z = to->look.z ;
	now->ang.x = to->ang.x ;
	now->ang.y = to->ang.y ;
	now->ang.dist = to->ang.dist ;
	least = 1.0F ;
	for( i = 0 ; i < 4 ; i++ ) {
		view_pos_set( cam ) ;
		/* Tecmo's slip: len_xyz's Float is taken for a whole number, whatever r0 holds */
		for( j = 0 ; j < PL_MAX ; j++ ) len[j] = len_xyz( now->pos.x, now->pos.y, now->pos.z, pl_info[j].x, bone_move[j][0][0].y, pl_info[j].z ) ;
		near = MIN( len[0], len[1] ) ;
		if( near > least ) break ;
		now->ang.y += base->ang.y ;
		now->ang.y += base->ang.y ;
		now->ang.y += base->ang.y ;
		now->ang.y += base->ang.y ;
		now->ang.y += base->ang.y ;
		now->ang.y += base->ang.y ;
		now->ang.y += base->ang.y ;
		now->ang.y += base->ang.y ;
		cam->cut = 1 ;
		least = 1.5F ;
	}
	to->ang.y = now->ang.y ;
	view_pos_set( cam ) ;
	wall = wall_near_xz( &wall_ang, &dist, now->pos.x, now->pos.z ) ;
	if( pushed || ( CAM_WALL_CK( wall ) && 0.5F > dist ) ) {
		no = 0 ;
		best = 0.0F ;
		for( i = 0 ; i < 8 ; i++ ) {
			now->ang.y = view_ang + i * 0x2000 + 0x2000 ;
			view_pos_set( cam ) ;
			wall_near_xz( &wall_ang, &dist, now->pos.x, now->pos.z ) ;
			if( dist > best ) {
				best = dist ;
				no = i ;
			}
		}
		to->ang.y = view_ang + no * 0x2000 + 0x2000 ;
		to->ang.x = -DEG( 5 ) ;
		cam->cut = 1 ;
		base->ang.y /= 2 ;
	}
	now->look.x = old->look.x ;
	now->look.y = old->look.y ;
	now->look.z = old->look.z ;
	now->pos.x = old->pos.x ;
	now->pos.y = old->pos.y ;
	now->pos.z = old->pos.z ;
	now->ang.x = old->ang.x ;
	now->ang.y = old->ang.y ;
	now->ang.dist = old->ang.dist ;
	now->fov = old->fov ;
	now->roll = old->roll ;
}

/* CK_WIN: goes round the winner, from one place to another, each partly by chance */
static void win_round_main( CAMERA *cam )
{
	CAM_VIEW *now = &cam->now ;
	CAM_VIEW *to = &cam->to ;
	CAM_VIEW *base = &cam->base ;
	CAM_VIEW *old = &cam->old ;
	CAM_WIN *w = &cam->win ;
	PL_INFO *info ;
	VECTOR v, a, b ;
	Sint32 i, wall_ang, side, ang, wall, tag_ang ;
	Float dist, len, rate, rest, way ;

	if( win_pl > 1 ) return ;
	cam->cut = 0 ;
	if( cam->start ) w->tag = 0.4F ;
	info = &pl_info[win_pl] ;
	v.x = info->x ;
	v.z = pl_info[win_pl].z ;
	v.y = bone_move[win_pl][1][0].y ;
	if( SEL_TAG_CK( mode_sel ) ) if( tag_work.state ) {
		a.x = info->x ;
		a.y = info->y ;
		a.z = info->z ;
		b.x = tag_work.pos.x ;
		b.y = tag_work.pos.y ;
		b.z = tag_work.pos.z ;
		len = nlLength( &a, &b ) ;
		if( 0.3F < w->tag ) {
			if( len > 2.5F ) {
				w->tag -= 0.01F ;
				w->tag = MAX( w->tag, 0.0F ) ;
			}
			else {
				w->tag += 0.01F ;
				w->tag = MIN( w->tag, 0.4F ) ;
			}
		}
		else {
			w->tag -= 0.01F ;
			w->tag = MAX( w->tag, 0.0F ) ;
		}
		v.x += ( tag_work.pos.x - pl_info[win_pl].x ) * w->tag ;
		v.z += ( tag_work.pos.z - pl_info[win_pl].z ) * w->tag ;
	}
	if( cam->start ) {
		cam->kind_ck = 1 ;
		cam->to_calc = cam->now_calc = VIEW_POS ;
		cam->step_on = 0 ;
		cam->cut = 1 ;
		cam->near_ck = 0 ;
		cam->floor_ck = 1 ;
		cam->look_ck = 0 ;
		cam->side_set = 1 ;
		cam->shake_on = 1 ;
		cam->lift_on = 0 ;
		cam->turn = 0 ;
		to->ang.x = -DEG( 5 ) ;
		if( !SEL_TAG_CK( mode_sel ) ) {
			side = nlRand() & 1 ;
			to->ang.y = side ? DEG( 30 ) : -DEG( 30 ) ;
			to->ang.y += ( Uint16 )nlRand() % DEG( 30 ) - DEG( 15 ) ;
			to->ang.dist = 2.0F ;
			base->ang.x = ( Uint16 )nlRand() % DEG( 20 ) - DEG( 10 ) ;
			base->ang.x += DEG( 10 ) ;
			base->ang.y = ( Uint16 )nlRand() % DEG( 30 ) ;
			base->ang.y += DEG( 30 ) ;
			base->ang.y *= ( to->ang.y > 0 ) ? -1 : 1 ;
			base->ang.dist = 4.0F ;
			cam->wall_ck = 1 ;
			ang = view_ang ;
		}
		else {
			tag_ang = fatan2( info->z - tag_work.pos.z, tag_work.pos.x - info->x ) ;
			ang = tag_ang - pl_info[win_pl].ang ;
			ANG_SIGN_SET( ang ) ;
			side = ( ang > 0 ) ;
			to->ang.y = side ? DEG( 30 ) : -DEG( 30 ) ;
			to->ang.y += ( Uint16 )nlRand() % DEG( 30 ) - DEG( 15 ) ;
			to->ang.dist = 3.4F ;
			base->ang.x = ( Uint16 )nlRand() % DEG( 20 ) - DEG( 10 ) ;
			base->ang.x += DEG( 10 ) ;
			base->ang.y = ( Uint16 )nlRand() % DEG( 30 ) ;
			base->ang.y += DEG( 30 ) ;
			base->ang.y *= ( to->ang.y > 0 ) ? -1 : 1 ;
			base->ang.dist = 5.0F ;
			if( info->chr == TINA && info->move == TINA_TAG_WIN_BASS ) {
				to->ang.y += DEG( 50 ) ;
				base->ang.y -= DEG( 120 ) ;
			}
			if( info->chr == BASS && info->move == BASS_TAG_WIN_TINA ) {
				to->ang.y += DEG( 120 ) ;
				base->ang.y -= DEG( 40 ) ;
			}
			cam->wall_ck = 0 ;
			ang = pl_info[win_pl].ang ;
			if( win_pl == 1 ) ang += 0x8000 ;
		}
		base->ang.y += ang ;
		to->ang.y += ang ;
		if( win_pl == 1 ) {
			base->ang.y += 0x8000 ;
			to->ang.y += 0x8000 ;
		}
		base->ang.y += 0x4000 ;
		to->ang.y += 0x4000 ;
		now->look.x = v.x ;
		now->look.z = v.z ;
		now->look.y = v.y ;
		now->ang.x = base->ang.x ;
		now->ang.y = base->ang.y ;
		now->ang.dist = base->ang.dist ;
		if( !SEL_TAG_CK( mode_sel ) ) {
			view_pos_set( cam ) ;
			wall = wall_near_xz( &wall_ang, &dist, now->pos.x, now->pos.z ) ;
		}
		else wall = 0 ;
		if( CAM_WALL_CK( wall ) ) {
			if( 0.5F > dist ) {
				for( i = 0 ; i < 8 ; i++ ) {
					now->ang.y += side ? -0x2000 : 0x2000 ;
					view_pos_set( cam ) ;
					wall_near_xz( &wall_ang, &dist, now->pos.x, now->pos.z ) ;
					if( dist > 0.5F ) break ;
				}
			}
			base->ang.y = ( Uint16 )now->ang.y ;
			now->ang.y = to->ang.y ;
			now->ang.dist = to->ang.dist ;
			for( i = 0 ; i < 45 ; i++ ) {
				view_pos_set( cam ) ;
				wall_near_xz( &wall_ang, &dist, now->pos.x, now->pos.z ) ;
				if( dist > 0.5F ) break ;
				now->ang.y += side ? -0x2000 : 0x2000 ;
			}
			to->ang.y = ( Uint16 )now->ang.y ;
			wall_ang = to->ang.y - base->ang.y ;
			ANG_SIGN_SET( wall_ang ) ;
			to->ang.y = base->ang.y + wall_ang ;
			now->ang.x = base->ang.x ;
			now->ang.y = base->ang.y ;
			now->ang.dist = base->ang.dist ;
		}
		now->ang.x = old->ang.x ;
		now->ang.y = old->ang.y ;
		now->ang.dist = old->ang.dist ;
		w->count = 0 ;
	}
	w->count ++ ;
	w->time = ( w->time <= 0 ) ? 1 : w->time ;
	now->look.x = v.x ;
	now->look.z = v.z ;
	now->look.y = v.y ;
	now->fov = CAM_FOV ;
	now->roll = 0.0F ;
	rate = ( Float )w->count / w->time ;
	rate = MIN( rate, 1.0F ) ;
	rate = MAX( rate, 0.0F ) ;
	rest = fsca_cos( ( Sint32 )( rate * DEG_F( 90.0F ) ) + 0x4000 ) + 1.0F ;
	way = 1.0F - rest ;
	now->ang.x = base->ang.x * rest + to->ang.x * way ;
	now->ang.y = base->ang.y * rest + to->ang.y * way ;
	rate = MIN( rate, 1.0F ) ;
	rate = MAX( rate, 0.4F ) ;
	rate = ( rate - 0.4F ) * ( 1.0F / 0.6F ) ;
	way = fsca_cos( ( Sint32 )( rate * DEG_F( 180.0F ) ) + 0x8000 ) + 1.0F ;
	way *= 0.5F ;
	now->ang.dist = base->ang.dist * ( 1.0F - way ) + to->ang.dist * way ;
}

/* CK_WIN_VIEW: the winner's pose, by the view win_view_get chose for it */
static void win_view_main( CAMERA *cam )
{
	CAM_VIEW *now = &cam->now ;
	CAM_VIEW *to = &cam->to ;
	CAM_VIEW *div = &cam->div ;
	CAM_WIN_VIEW *w = &cam->win_view ;
	PL_INFO *info ;
	const WIN_VIEW *v ;
	Sint32 n, ang, pose ;
	Float rate, val ;

	info = &pl_info[cam->pl] ;
	cam->cut = 0 ;
	to->look.x = info->x ;
	to->look.z = info->z ;
	to->look.y = bone_move[cam->pl][1][0].y ;
	to->look.y -= 0.05F ;
	if( cam->start ) {
		cam->kind_ck = 1 ;
		cam->to_calc = cam->now_calc = VIEW_POS ;
		cam->step_on = 1 ;
		cam->cut = 1 ;
		cam->near_ck = 0 ;
		cam->floor_ck = 1 ;
		cam->wall_ck = 1 ;
		cam->look_ck = 0 ;
		cam->side_set = 1 ;
		cam->shake_on = 1 ;
		cam->lift_on = 0 ;
		cam->turn = 0 ;
		div->look.x = div->look.z = 16.0F ;
		div->look.y = 16.0F ;
		div->fov = 0.0F ;
		div->roll = 0.0F ;
		div->ang.x = 0 ;
		div->ang.y = 0 ;
		div->ang.z = 0 ;
		div->ang.dist = 0.0F ;
		w->chr = info->chr ;
		w->costume = info->costume ;
		w->count = 0 ;
		w->ang = info->ang ;
		w->foot = info->foot ;
		if( info->move >= MOVE_POSE_OWN ) {
			w->pose = info->move - MOVE_POSE_OWN ;
			w->pose += WIN_VIEW_ALL ;
		}
		else w->pose = info->move - MOVE_POSE ;
		n = win_view[w->chr]->num ;
		w->pose = ( n <= w->pose ) ? 0 : w->pose ;
		w->pose = ( w->pose < 0 ) ? 0 : w->pose ;
		pose = w->pose ;
		n = win_view[w->chr]->list[pose]->num ;
		w->no = ( n <= w->no ) ? 0 : w->no ;
	}
	w->count ++ ;
	pose = w->pose ;
	v = win_view[w->chr]->list[pose]->view[w->no] ;
	ang = w->count ;
	n = MIN( ang, v->time ) ;
	rate = ( Float )n / v->time ;
	rate = ( 1.0F - rate ) * 10.0F ;
	rate = rate * rate ;
	rate = 100.0F - rate ;
	rate *= 0.01F ;
	ang = v->to.x - v->from.x ;
	ANG_SIGN_SET( ang ) ;
	ang *= rate ;
	ang += v->from.x ;
	now->ang.x = ang ;
	ang = v->to.y - v->from.y ;
	ANG_SIGN_SET( ang ) ;
	ang *= rate ;
	ang += v->from.y ;
	if( w->foot ) {
		ang = -ang ;
	}
	else {
		/* the other foot: the angle isn't mirrored */
	}
	ang += w->ang ;
	ang += 0x4000 ;
	now->ang.y = ang ;
	val = v->to.roll - v->from.roll ;
	val *= rate ;
	val += v->from.roll ;
	val = w->foot ? 0.0F - val : val ;
	now->roll = val ;
	val = v->to.fov - v->from.fov ;
	val *= rate ;
	val = val + v->from.fov ;
	now->fov = val ;
	val = v->to.dist - v->from.dist ;
	val *= rate ;
	val += v->from.dist ;
	now->ang.dist = val ;
}

/* CK_WIN_KEY: the winner, moved with its stick and the other two buttons while the second is held */
static void win_key_main( CAMERA *cam )
{
	CAM_VIEW *now = &cam->now ;
	CAM_VIEW *to = &cam->to ;
	CAM_VIEW *div = &cam->div ;
	CAM_VIEW *base = &cam->base ;
	Sint32 i, ang, wall, wall_ang ;
	Float dist[2] ;

	if( cam->start ) {
		cam->kind_ck = 0 ;
		cam->to_calc = cam->now_calc = VIEW_POS ;
		cam->step_on = 1 ;
		cam->cut = 0 ;
		cam->near_ck = 0 ;
		cam->floor_ck = 1 ;
		cam->wall_ck = 0 ;
		cam->look_ck = 0 ;
		cam->side_set = 1 ;
		cam->shake_on = 1 ;
		cam->lift_on = 0 ;
		cam->turn = 0 ;
		cam->unk_554 = 0 ;
		div->look.x = div->look.z = 16.0F ;
		div->look.y = 64.0F ;
		div->fov = 16.0F ;
		div->roll = 16.0F ;
		div->ang.x = 0 ;
		div->ang.y = 0 ;
		div->ang.z = 0 ;
		div->ang.dist = 0.0F ;
		base->ang.x = 0 ;
		base->ang.y = 0 ;
		base->ang.dist = 0.0F ;
		to->fov = CAM_FOV ;
		to->roll = 0.0F ;
	}
	if( win_pl > 1 ) return ;
	to->look.x = pl_info[win_pl].x ;
	to->look.z = pl_info[win_pl].z ;
	to->look.y = bone_move[win_pl][1][0].y ;
	base->ang.x += 0x8000 ;
	base->ang.y += 0x8000 ;
	now->ang.x += 0x8000 ;
	base->ang.x &= 0xFFFF ;
	base->ang.y &= 0xFFFF ;
	now->ang.x &= 0xFFFF ;
	base->ang.x -= 0x8000 ;
	base->ang.y -= 0x8000 ;
	now->ang.x -= 0x8000 ;
	if( key[win_pl].on & KEY_UP ) {
		base->ang.x += 9.1F ;
		if( base->ang.x > DEG( 1 ) ) base->ang.x = DEG( 1 ) ;
	}
	else if( key[win_pl].on & KEY_DOWN ) {
		base->ang.x -= 9.1F ;
		if( base->ang.x < -DEG( 1 ) ) base->ang.x = -DEG( 1 ) ;
	}
	else base->ang.x = 0 ;
	if( key[win_pl].on & KEY_RIGHT ) {
		base->ang.y += 9.1F ;
		if( base->ang.y > DEG( 1 ) ) base->ang.y = DEG( 1 ) ;
	}
	else if( key[win_pl].on & KEY_LEFT ) {
		base->ang.y -= 9.1F ;
		if( base->ang.y < -DEG( 1 ) ) base->ang.y = -DEG( 1 ) ;
	}
	else base->ang.y = 0 ;
	if( key[win_pl].on & KEY_B1 ) {
		base->ang.dist -= 0.05F ;
		if( -1.0F > base->ang.dist ) base->ang.dist = -1.0F ;
	}
	else if( key[win_pl].on & KEY_B3 ) {
		base->ang.dist += 0.05F ;
		if( base->ang.dist > 1.0F ) base->ang.dist = 1.0F ;
	}
	else base->ang.dist = 0.0F ;
	if( key[win_pl].on & KEY_B2 ) {
		now->ang.x += base->ang.x ;
		now->ang.y += base->ang.y ;
		now->ang.dist += base->ang.dist * 0.1F ;
		now->ang.x = MIN( now->ang.x, DEG( 30 ) ) ;
		now->ang.x = MAX( now->ang.x, -DEG( 20 ) ) ;
		if( !SEL_TAG_CK( mode_sel ) ) {
			now->ang.dist = MIN( now->ang.dist, 5.0F ) ;
			now->ang.dist = MAX( now->ang.dist, 1.25F ) ;
		}
		else {
			now->ang.dist = MIN( now->ang.dist, 5.0F ) ;
			now->ang.dist = MAX( now->ang.dist, 3.0F ) ;
		}
	}
	base->look.x = now->look.x ;
	base->look.y = now->look.y ;
	base->look.z = now->look.z ;
	now->look.x = to->look.x ;
	now->look.y = to->look.y ;
	now->look.z = to->look.z ;
	view_pos_set( cam ) ;
	wall = wall_near_xz( &wall_ang, &dist[0], now->pos.x, now->pos.z ) ;
	if( CAM_WALL_CK( wall ) && 0.5F > dist[0] ) {
		dist[1] = 0.0F ;
		ang = now->ang.y ;
		for( i = 0 ; i < 8 ; i++ ) {
			view_pos_set( cam ) ;
			wall_near_xz( &wall_ang, &dist[0], now->pos.x, now->pos.z ) ;
			if( dist[0] > dist[1] ) {
				ang = now->ang.y ;
				dist[1] = dist[0] ;
			}
			now->ang.y += 0x2000 ;
		}
		now->ang.y = ang ;
		base->ang.x = 0 ;
		base->ang.y = 0 ;
		base->ang.dist = 0.0F ;
	}
	else cam->unk_554 = 0 ;
	now->look.x = base->look.x ;
	now->look.y = base->look.y ;
	now->look.z = base->look.z ;
}

/* a camera's place, from what it looks at, the angles and the distance */
static void view_pos_set( CAMERA *cam )
{
	Float x, y, z, d ;

	x = cam->now.ang.dist * fsca_cos( cam->now.ang.x ) ;
	d = x ;
	x *= fsca_sin( cam->now.ang.y ) ;
	cam->now.pos.x = cam->now.look.x + x ;
	y = cam->now.ang.dist * fsca_sin( cam->now.ang.x ) ;
	cam->now.pos.y = cam->now.look.y + y ;
	z = d * fsca_cos( cam->now.ang.y ) ;
	cam->now.pos.z = cam->now.look.z + z ;
}

/* a player is pushed off a wall: closer, from lower down and one side or the other */
static void pushed_view_set( CAMERA *cam )
{
	cam->now.ang.x = -DEG( 5 ) ;
	cam->now.ang.y += ( nlRand() & 1 ) ? DEG( 30 ) : -DEG( 30 ) ;
	cam->now.ang.dist -= 0.3F ;
	view_pos_set( cam ) ;
	cam->cut = 1 ;
}

/* CK_CLIP: runs a clip of camera_data.c until it waits, then moves by its tracks */
static void clip_main( CAMERA *cam )
{
	CAM_CLIP_WORK *w = &cam->clip ;

	if( cam->start ) {
		cam->kind_ck = 1 ;
		cam->step_on = 0 ;
		cam->cut = 0 ;
		cam->near_ck = 0 ;
		cam->floor_ck = 1 ;
		cam->wall_ck = 0 ;
		cam->look_ck = 0 ;
		cam->to_calc = cam->now_calc = VIEW_ANG ;
		cam->side_set = 1 ;
		cam->shake_on = 1 ;
		cam->lift_on = 0 ;
		cam->turn = 0 ;
		w->pl = cam->pl ;
		w->side = cam->side ;
		w->wait = -1 ;
		w->look.pc.op = NULL ;
		w->look.at = 0 ;
		w->look.wait = -1 ;
		w->look.kind = TK_NONE ;
		w->pos.pc.op = NULL ;
		w->pos.at = 0 ;
		w->pos.wait = -1 ;
		w->pos.kind = TK_NONE ;
		w->look.kind_old = TK_NONE ;
		w->pos.kind_old = TK_NONE ;
		w->roll.pc.op = NULL ;
		w->roll.at = 0 ;
		w->roll.wait = -1 ;
		w->roll.kind = TK_NONE ;
		w->fov.pc.op = NULL ;
		w->fov.at = 0 ;
		w->fov.wait = -1 ;
		w->fov.kind = TK_NONE ;
		w->next = CK_FIGHT ;
	}
	clip_mtx_set( cam ) ;
	while( 1 ) {
		if( w->pc.op == NULL || w->pc.op->op >= CO_MAX ) break ;
		if( w->wait > 0 ) break ;
		clip_op[w->pc.op->op]( cam ) ;
	}
	if( w->wait >= 0 ) {
		clip_track_main( cam ) ;
		w->wait-- ;
	}
	if( w->wait < 0 ) cam->kind = w->next ;
}

/* where each player stands and which way it looks, and the clip's own space moved with its player */
static Sint32 clip_mtx_set( CAMERA *cam )
{
	Sint32 i, pl, ang ;
	VECTOR pos, v ;
	MATRIX *m ;
	PL_INFO *info ;

	nlPushMatrix( NULL ) ;
	i = 0 ;
	m = cam->clip.pl_mtx ;
	for( info = pl_info ; i < PL_MAX ; i++, info++, m++ ) {
		nlUnitMatrix() ;
		nlTranslate( info->x, info->y, info->z ) ;
		ang = ( i == 0 ) ? view_ang + 0x4000 : view_ang + 0xC000 ;
		mtx_rot_y( ang ) ;
		mtx_store( m ) ;
	}
	if( cam->clip.follow[0] ) {
		pl = cam->clip.pl ;
		if( game_hold || ( conte_on && !conte_fight ) || fight_stat == FS_REPLAY || edge_drop_on || intro_pl || game_state == GS_SELECT ) {
			v.z = 0.0F ;
			v.y = 0.0F ;
			v.x = 0.0F ;
		}
		else {
			v.x = pl_info[pl].x ;
			v.x -= pos_kept[pl].x ;
			v.z = pl_info[pl].z ;
			v.z -= pos_kept[pl].z ;
			v.y = 0.0F ;
			if( tag_work.state ) {
				v.x -= tag_work.move.x ;
				v.z -= tag_work.move.z ;
			}
			if( pos_ease[pl].on ) {
				if( pos_ease[pl].count == 2 ) {
					v.x -= pl_info[pl].x - pos_ease[pl].x ;
					v.z -= pl_info[pl].z - pos_ease[pl].z ;
				}
				else {
					v.x -= pos_ease[pl].dx ;
					v.z -= pos_ease[pl].dz ;
				}
			}
		}
		m = &cam->clip.mtx ;
		mtx_load( m ) ;
		nlGetTranslate( &pos ) ;
		pos.x += v.x ;
		pos.z += v.z ;
		nlSetTranslate( &pos ) ;
		mtx_store( m ) ;
	}
	nlPopMatrix( 1 ) ;
	return 1 ;
}

/* CO_ORIGIN */
static void clip_origin( CAMERA *cam )
{
	CAM_CLIP_WORK *w = &cam->clip ;
	const CLIP_OP *op = w->pc.op ;

	nlPushMatrix( NULL ) ;
	nlUnitMatrix() ;
	mtx_store( &w->mtx ) ;
	w->look.mtx = &w->mtx ;
	w->pos.mtx = &w->mtx ;
	nlPopMatrix( 1 ) ;
	cam->wall_ck = 0 ;
	cam->look_ck = 0 ;
	w->follow[0] = 0 ;
	w->flip = 0 ;
	w->side = cam->side ;
	w->pc.l += op->len ;
}

/* CO_PLACE */
static void clip_place( CAMERA *cam )
{
	CAM_CLIP_WORK *w = &cam->clip ;
	const CLIP_PLACE *op = w->pc.place ;

	nlPushMatrix( NULL ) ;
	nlUnitMatrix() ;
	nlTranslate( op->pos.x, op->pos.y, op->pos.z ) ;
	mtx_rot_y( op->ang ) ;
	mtx_store( &w->mtx ) ;
	w->look.mtx = &w->mtx ;
	w->pos.mtx = &w->mtx ;
	nlPopMatrix( 1 ) ;
	w->follow[0] = 0 ;
	w->pc.l += op->len ;
}

/* CO_TURN: moved by shift, and turned about pos */
static void clip_turn( CAMERA *cam )
{
	CAM_CLIP_WORK *w = &cam->clip ;
	const CLIP_PLACE *op = w->pc.place ;
	VECTOR v ;

	nlPushMatrix( NULL ) ;
	v.x = 0.0F - op->pos.x ;
	v.y = 0.0F - op->pos.y ;
	v.z = 0.0F - op->pos.z ;
	nlUnitMatrix() ;
	nlTranslate( op->shift.x, op->shift.y, op->shift.z ) ;
	nlTranslate( op->pos.x, op->pos.y, op->pos.z ) ;
	mtx_rot_y( op->ang ) ;
	nlTranslate( v.x, v.y, v.z ) ;
	mtx_store( &w->mtx ) ;
	w->look.mtx = &w->mtx ;
	w->pos.mtx = &w->mtx ;
	nlPopMatrix( 1 ) ;
	cam->wall_ck = 0 ;
	cam->look_ck = 0 ;
	w->follow[0] = 0 ;
	w->pc.l += op->len ;
}

/* CO_TURN_AT: turned about pos, then moved by shift the way it is turned */
static void clip_turn_at( CAMERA *cam )
{
	CAM_CLIP_WORK *w = &cam->clip ;
	const CLIP_PLACE *op = w->pc.place ;
	VECTOR v ;

	nlPushMatrix( NULL ) ;
	v.x = 0.0F - op->pos.x ;
	v.y = 0.0F - op->pos.y ;
	v.z = 0.0F - op->pos.z ;
	nlUnitMatrix() ;
	nlTranslate( op->pos.x, op->pos.y, op->pos.z ) ;
	mtx_rot_y( op->ang ) ;
	nlTranslate( v.x, v.y, v.z ) ;
	nlTranslate( op->shift.x, op->shift.y, op->shift.z ) ;
	mtx_store( &w->mtx ) ;
	w->look.mtx = &w->mtx ;
	w->pos.mtx = &w->mtx ;
	nlPopMatrix( 1 ) ;
	cam->wall_ck = 0 ;
	cam->look_ck = 0 ;
	w->follow[0] = 0 ;
	w->pc.l += op->len ;
}

/* CO_PL: at a player, turned to the other, along the wall behind it or the way it moves */
static void clip_pl( CAMERA *cam )
{
	CAM_CLIP_WORK *w ;
	const CLIP_ARG *op ;
	Sint32 ang, pl, turn, pushed, kind ;
	Float dist ;
	VECTOR pos, a, b ;

	pushed = ( wall_pushed[0] || wall_pushed[1] ) ;
	w = &cam->clip ;
	op = w->pc.arg ;
	pl = op->arg[0] ;
	w->pc.l += op->len ;
	turn = 0 ;
	if( pl > CP_2P ) {
		if( pl == CP_PL ) pl = ( w->pl == 0 ) ? 0 : 1 ;
		else if( pl == CP_OPP ) pl = ( w->pl == 0 ) ? 1 : 0 ;
		else if( pl == CP_PL_WALL ) {
			pl = ( w->pl == 0 ) ? 0 : 1 ;
			turn = 1 ;
		}
		else if( pl == CP_OPP_WALL ) {
			pl = ( w->pl == 0 ) ? 1 : 0 ;
			turn = 1 ;
		}
		else {
			pl = ( w->pl == 0 ) ? 0 : 1 ;
			turn = 2 ;
			if( turn > 2 ) turn = 2 ;	/* no way past the last */
		}
	}
	if( pos_ease[pl].on && !pushed ) {
		pos.x = pos_ease[pl].x ;
		pos.z = pos_ease[pl].z ;
	}
	else {
		pos.x = pl_info[pl].x ;
		pos.z = pl_info[pl].z ;
	}
	pos.y = floor_y( pos.x, pos.z ) ;
	if( turn == 1 ) {
		kind = stage_hit( &ang, &dist, pos.x, pos.z ) ;
		if( STG_OPEN_CK( kind ) ) {
			kind = wall_near( &ang, &dist, pos.x, pos.z ) ;
			if( STG_OPEN_CK( kind ) ) ang = ( Uint16 )( ( pl == 0 ) ? view_ang + 0x4000 : view_ang + 0xC000 ) ;
			else {
				ang += 0x8000 ;
				ang = ( Uint16 )ang ;
			}
		}
		else {
			ang += 0x8000 ;
			ang = ( Uint16 )ang ;
		}
	}
	else if( turn == 2 ) {
		ang = pl_info[pl].ang + 0x4000 ;
	}
	else {
		if( pos_ease[0].on || pos_ease[1].on ) {
			a.y = b.y = 0.0F ;
			if( pos_ease[0].on ) {
				a.x = pos_ease[0].x ;
				a.z = pos_ease[0].z ;
			}
			else {
				a.x = pl_info[0].x ;
				a.z = pl_info[0].z ;
			}
			if( pos_ease[1].on ) {
				b.x = pos_ease[1].x ;
				b.z = pos_ease[1].z ;
			}
			else {
				b.x = pl_info[1].x ;
				b.z = pl_info[1].z ;
			}
			ang = fatan2( a.z - b.z, b.x - a.x ) ;
			ang = ( pl == 0 ) ? ang + 0x4000 : ang + 0xC000 ;
		}
		else ang = ( pl == 0 ) ? view_ang + 0x4000 : view_ang + 0xC000 ;
		ang = ( Uint16 )ang ;
	}
	cam->wall_ck = 1 ;
	cam->look_ck = ( game_mode == MODE_TAG ) ;
	nlPushMatrix( NULL ) ;
	nlUnitMatrix() ;
	nlTranslate( pos.x, pos.y, pos.z ) ;
	mtx_rot_y( ang ) ;
	mtx_store( &w->mtx ) ;
	w->look.mtx = &w->mtx ;
	w->pos.mtx = &w->mtx ;
	nlPopMatrix( 1 ) ;
	w->follow[0] = 1 ;
}

/* CO_FLIP */
static void clip_flip( CAMERA *cam )
{
	CAM_CLIP_WORK *w = &cam->clip ;
	const CLIP_ARG *op = w->pc.arg ;
	VECTOR mid, p ;
	Sint32 n, view, ang, wall_ang, kind ;
	Float d1, d0 ;

	n = op->arg[0] ;
	w->pc.l += op->len ;
	switch( n ) {
	case CF_OFF :
	case CF_ON :
		w->flip = n ;
		break ;
	case CF_SIDE :
		w->flip = w->pl ^ w->side ;
		break ;
	case CF_SIDE_NOT :
		w->flip = !( w->pl ^ w->side ) ;
		break ;
	case CF_FOOT :
		w->flip = pl_info[w->pl].foot ;
		break ;
	case CF_WALL :
		mid.x = ( pl_info[0].x + pl_info[1].x ) * 0.5F ;
		mid.y = 1.0F ;
		mid.z = ( pl_info[0].z + pl_info[1].z ) * 0.5F ;
		view = ( w->pl == 0 ) ? view_ang : view_ang + 0x8000 ;
		p.x = mid.x ;
		p.z = mid.z ;
		p.x = p.x + CLIP_SIDE_DIST * fsca_cos( ang = view - 0x4000 ) ;
		p.z -= CLIP_SIDE_DIST * fsca_sin( ang ) ;
		kind = stage_hit( &wall_ang, &d1, p.x, p.z ) ;
		if( kind < HIT_WALL ) {
			kind = wall_near( &wall_ang, &d1, p.x, p.z ) ;
			if( kind < HIT_WALL ) d1 = -100.0F ;
		}
		else d1 = 0.0F - d1 ;
		p.x = mid.x ;
		p.z = mid.z ;
		p.x += CLIP_SIDE_DIST * fsca_cos( ang = view + 0x4000 ) ;
		p.z -= CLIP_SIDE_DIST * fsca_sin( ang ) ;
		kind = stage_hit( &wall_ang, &d0, p.x, p.z ) ;
		if( kind < HIT_WALL ) {
			kind = wall_near( &wall_ang, &d0, p.x, p.z ) ;
			if( kind < HIT_WALL ) d0 = -100.0F ;
		}
		else d0 = 0.0F - d0 ;
		if( d1 == d0 ) w->flip = w->pl ^ w->side ;
		else w->flip = ( d1 < d0 ) ;
		break ;
	case CF_NOT :
		w->flip = !w->flip ;
		break ;
	}
	return ;
}

/* CO_WHO */
static void clip_who( CAMERA *cam )
{
	CAM_CLIP_WORK *w = &cam->clip ;
	const CLIP_ARG *op = w->pc.arg ;

	w->pl = op->arg[0] ;
	if( w->pl > CW_2P ) {
		if( w->pl == CW_PL ) w->pl = ( cam->pl == 0 ) ? 0 : 1 ;
		else w->pl = ( cam->pl == 0 ) ? 1 : 0 ;
	}
	w->pc.l += op->len ;
}

/* CO_NOP */
static void clip_nop( CAMERA *cam )
{
	CAM_CLIP_WORK *w = &cam->clip ;
	const CLIP_OP *op = w->pc.op ;

	w->pc.l += op->len ;
}

/* CO_CUT */
static void clip_cut( CAMERA *cam )
{
	CAM_CLIP_WORK *w = &cam->clip ;
	const CLIP_ARG *op = w->pc.arg ;

	cam->cut = op->arg[0] ;
	w->pc.l += op->len ;
}

/* CO_KEEP */
static void clip_keep( CAMERA *cam )
{
	CAM_CLIP_WORK *w = &cam->clip ;
	const CLIP_ARG *op = w->pc.arg ;

	if( op->arg[0] == CLIP_FLOOR ) cam->floor_ck = op->arg[1] ;
	else cam->wall_ck = op->arg[1] ;
	w->pc.l += op->len ;
}

/* CO_JUMP */
static void clip_jump( CAMERA *cam )
{
	CAM_CLIP_WORK *w = &cam->clip ;
	const CLIP_ARG *op = w->pc.arg ;

	if( op->arg[0] >= 0 ) w->pc.op = CLIP_GET( cam, op->arg[0] ) ;
}

/* CO_JUMP_IF */
static void clip_jump_if( CAMERA *cam )
{
	CAM_CLIP_WORK *w ;
	const CLIP_ARG *op ;
	PL_INFO *info ;
	const CAM_PLACE *place ;
	Sint32 ok, kind, wall_ang, view, clear ;
	Float d0, d1, z ;
	MATRIX m ;
	VECTOR a, b, right, left ;

	nlPushMatrix( NULL ) ;
	w = &cam->clip ;
	ok = 0 ;
	op = w->pc.arg ;
	switch( op->arg[0] ) {
	case CJ_FOOT :
		ok = pl_info[w->pl].foot ;
		break ;
	case CJ_WALL :
		info = &pl_info[w->pl] ;
		place = cam_place_get( info->chr, info->move ) ;
		if( place == NULL ) {
			a.x = pl_info[0].x ;
			a.y = pl_info[0].y ;
			a.z = pl_info[0].z ;
			b.x = pl_info[1].x ;
			b.y = pl_info[1].y ;
			b.z = pl_info[1].z ;
		}
		else {
			nlUnitMatrix() ;
			z = info->z ;
			nlTranslate( info->x, floor_y( info->x, z ), z ) ;
			mtx_rot_y( ( Uint16 )( ( w->pl ? 0xC000 : 0x4000 ) + ( Uint16 )view_ang ) ) ;
			if( info->foot ) nlScale( -1.0F, 1.0F, 1.0F ) ;
			if( w->pl == 0 ) {
				vec_calc( &place->pos, &a ) ;
				vec_calc( &place->opp, &b ) ;
			}
			else {
				vec_calc( &place->pos, &b ) ;
				vec_calc( &place->opp, &a ) ;
			}
		}
		side_pos_get( &a, &b, &right, &left ) ;
		kind = wall_near_xz( &wall_ang, &d0, right.x, right.z ) ;
		if( CAM_WALL_CK( kind ) ) {
			wall_near_xz( &wall_ang, &d1, left.x, left.z ) ;
			if( ( d0 < d1 && w->side == 0 ) || ( d1 < d0 && w->side == 1 ) ) ok = 1 ;
		}
		break ;
	case CJ_SIDE :
		ok = w->pl ^ w->side ;
		break ;
	case CJ_NEVER :
		break ;
	case CJ_SIDE_FOOT :
		ok = ( w->pl ^ w->side ) ? 1 : 0 ;
		ok ^= pl_info[w->pl].foot ;
		break ;
	case CJ_OPEN :
		right.x = pl_info[0].x + pl_info[1].x ;
		right.y = pl_info[0].y + pl_info[1].y ;
		right.z = pl_info[0].z + pl_info[1].z ;
		right.x *= 0.5F ;
		right.y *= 0.5F ;
		right.z *= 0.5F ;
		kind = wall_near_xz( &wall_ang, &d0, right.x, right.z ) ;
		view = view_ang ;
		view += ( w->pl == 0 ) ? 0 : 0x8000 ;
		wall_ang += 0xC000 ;
		wall_ang -= view ;
		wall_ang &= 0xFFFF ;
		clear = !( wall_ang > 0x4000 && wall_ang < 0xC000 ) ;
		ok = ( clear && CAM_WALL_CK( kind ) ) ? 1 : 0 ;
		break ;
	}
	if( ok ) {
		if( op->arg[1] >= 0 ) w->pc.op = CLIP_GET( cam, op->arg[1] ) ;
		else w->pc.l += op->len ;
	}
	else w->pc.l += op->len ;
	nlPopMatrix( 1 ) ;
}

/* CO_TRACK: starts one of the tracks on a list of its table */
static void clip_track( CAMERA *cam )
{
	CAM_CLIP_WORK *w = &cam->clip ;
	const CLIP_TRACK *op = w->pc.track ;
	Sint32 track = op->track ;
	Sint32 no = op->no ;

	w->pc.l += op->len ;
	switch( track ) {
	case CT_LOOK :
		w->look.at = 0 ;
		w->look.pc.op = CLIP_LOOK_GET( cam, no ) ;
		w->look.wait = 0 ;
		break ;
	case CT_POS :
		w->pos.at = 0 ;
		w->pos.pc.op = CLIP_POS_GET( cam, no ) ;
		w->pos.wait = 0 ;
		break ;
	case CT_ROLL :
		w->roll.at = 0 ;
		w->roll.pc.op = CLIP_ROLL_GET( cam, no ) ;
		w->roll.wait = 0 ;
		break ;
	case CT_FOV :
		w->fov.at = 0 ;
		w->fov.pc.op = CLIP_FOV_GET( cam, no ) ;
		w->fov.wait = 0 ;
		break ;
	default :
		return ;
	}
}

/* CO_TRACK_AT: the same, by its address */
static void clip_track_at( CAMERA *cam )
{
	CAM_CLIP_WORK *w = &cam->clip ;
	const CLIP_TRACK_AT *op = w->pc.track_at ;
	Sint32 time = op->time ;
	Sint32 track = op->track ;
	const CLIP_OP *list = op->list ;

	w->pc.l += op->len ;
	switch( track ) {
	case CT_LOOK :
		w->look.at = 1 ;
		w->look.time = time ;
		w->look.count = 0 ;
		w->look.pc.op = list ;
		break ;
	case CT_POS :
		w->pos.at = 1 ;
		w->pos.time = time ;
		w->pos.count = 0 ;
		w->pos.pc.op = list ;
		break ;
	case CT_ROLL :
		w->roll.at = 1 ;
		w->roll.time = time ;
		w->roll.count = 0 ;
		w->roll.pc.op = list ;
		break ;
	case CT_FOV :
		w->fov.at = 1 ;
		w->fov.time = time ;
		w->fov.count = 0 ;
		w->fov.pc.op = list ;
		break ;
	default :
		return ;
	}
}

/* CO_WAIT */
static void clip_wait( CAMERA *cam )
{
	CAM_CLIP_WORK *w = &cam->clip ;
	const CLIP_ARG *op = w->pc.arg ;

	w->wait = op->arg[0] ;
	w->pc.l += op->len ;
}

/* moves the camera by the clip's tracks */
static void clip_track_main( CAMERA *cam )
{
	CAM_CLIP_WORK *w = &cam->clip ;
	CAM_TRACK *t ;
	CAM_TRACK_VAL *v ;
	Sint32 moved ;
	MATRIX m ;
	VECTOR p ;

	t = &w->look ;
	t->val = &cam->now.look ;
	t->old = &cam->old2.look ;
	TRACK_MAIN( t ) ;
	t = &w->pos ;
	t->val = &cam->now.pos ;
	t->old = &cam->old2.pos ;
	TRACK_MAIN( t ) ;
	v = &w->roll ;
	v->val = &cam->now.roll ;
	v->old = &cam->old2.roll ;
	v->now = *v->val ;
	moved = track_val_run( v ) ;
	if( moved ) {
		if( w->flip == 1 ) *v->val = 0.0F - v->now ;
		else *v->val = v->now ;
	}
	v = &w->fov ;
	v->val = &cam->now.fov ;
	v->old = &cam->old2.fov ;
	v->now = *v->val ;
	track_val_run( v ) ;
	*v->val = v->now ;
}

/* runs a track of points for a frame; 0 when it has nothing to move */
static Sint32 track_run( CAM_TRACK *t )
{
	Sint32 moved ;
	MATRIX m ;
	Float k ;

	moved = 0 ;
	while( 1 ) {
		if( t->pc.op == NULL || t->pc.op->op >= TO_MAX ) break ;
		if( t->wait > 0 ) break ;
		track_op[t->pc.op->op]( t ) ;
	}
	switch( t->kind ) {
	case TK_NONE :
		break ;
	case TK_STILL :
		t->now.x = t->from->x ;
		t->now.y = t->from->y ;
		t->now.z = t->from->z ;
		moved = 1 ;
		break ;
	case TK_LINE :
		k = track_ratio( t->count, t->time, t->ease ) ;
		track_line_get( t, &t->now, k ) ;
		moved = 1 ;
		break ;
	case TK_CURVE :
		k = track_ratio( t->count, t->time, t->ease ) ;
		track_curve_get( t, &t->now, k ) ;
		moved = 1 ;
		break ;
	case TK_BEZIER :
		k = track_ratio( t->count, t->time, t->ease ) ;
		track_bezier_get( t, &t->now, k ) ;
		moved = 1 ;
		break ;
	case TK_BONE :
		if( t->mtx == NULL ) {
			t->now.x = t->bone->x ;
			t->now.y = t->bone->y ;
			t->now.z = t->bone->z ;
		}
		else {
			nlPushMatrix( NULL ) ;
			mtx_load( t->mtx ) ;
			mtx_store( &m ) ;
			nlInvertMatrix( &m ) ;
			mtx_load( &m ) ;
			vec_calc( t->bone, &t->now ) ;
			if( t->cam->clip.flip ) t->now.x = 0.0F - t->now.x ;
			nlPopMatrix( 1 ) ;
		}
		moved = 1 ;
		break ;
	}
	if( t->wait > 0 ) t->wait-- ;
	if( t->count <= t->time ) t->count ++ ;
	if( t->count > t->time ) {
		t->kind_old = t->kind ;
		t->kind = TK_NONE ;
	}
	return moved ;
}

/* TO_NONE */
static void track_none( CAM_TRACK *t )
{
	const CLIP_OP *op = t->pc.op ;

	t->kind = TK_NONE ;
	t->time = 0 ;
	t->count = 0 ;
	t->pc.l += op->len ;
}

/* TO_STILL */
static void track_still( CAM_TRACK *t )
{
	const TRACK_STILL *op = t->pc.still ;

	t->kind = TK_STILL ;
	t->time = 0 ;
	t->count = 0 ;
	t->from = &op->pos ;
	t->pc.l += op->len ;
}

/* TO_LINE */
static void track_line( CAM_TRACK *t )
{
	const TRACK_LINE *op = t->pc.line ;
	Sint32 ease ;

	t->kind = TK_LINE ;
	t->time = op->time ;
	t->count = 0 ;
	ease = op->ease ;
	t->ease = ease ;
	t->from = &op->from ;
	t->to = &op->to ;
	t->pc.l += op->len ;
}

/* TO_CURVE */
static void track_curve( CAM_TRACK *t )
{
	const TRACK_CURVE *op = t->pc.curve ;
	Sint32 ease ;

	t->kind = TK_CURVE ;
	t->time = op->time ;
	t->count = 0 ;
	ease = op->ease ;
	t->ease = ease ;
	t->from = &op->from ;
	t->a = &op->a ;
	t->b = &op->b ;
	t->to = &op->to ;
	t->pc.l += op->len ;
}

/* TO_BONE */
static void track_bone( CAM_TRACK *t )
{
	const CLIP_ARG *op = t->pc.arg ;
	Sint32 pl ;

	t->kind = TK_BONE ;
	t->time = op->arg[0] ;
	t->count = 0 ;
	pl = op->arg[1] ;
	TRACK_PL( pl ) ;
	t->bone = &bone_move[pl][op->arg[2]][0] ;
	t->pc.l += op->len ;
}

/* TO_LINE_ON */
static void track_line_on( CAM_TRACK *t )
{
	const TRACK_LINE_ON *op = t->pc.line_on ;
	MATRIX m ;
	Sint32 ease ;

	t->kind = TK_LINE ;
	t->time = op->time + 1 ;
	t->count = 1 ;
	ease = op->ease ;
	t->ease = ease ;
	t->from = &t->start ;
	if( t->mtx == NULL ) {
		t->start.x = t->val->x ;
		t->start.y = t->val->y ;
		t->start.z = t->val->z ;
		if( t->cam->clip.flip ) t->start.x = 0.0F - t->start.x ;
	}
	else {
		nlPushMatrix( NULL ) ;
		mtx_load( t->mtx ) ;
		mtx_store( &m ) ;
		nlInvertMatrix( &m ) ;
		mtx_load( &m ) ;
		vec_calc( t->val, &t->start ) ;
		if( t->cam->clip.flip ) t->start.x = 0.0F - t->start.x ;
		nlPopMatrix( 1 ) ;
	}
	if( wall_pushed[0] || wall_pushed[1] ) t->from = &op->to ;
	t->to = &op->to ;
	t->pc.l += op->len ;
}

/* TO_CURVE_ON */
static void track_curve_on( CAM_TRACK *t )
{
	const TRACK_CURVE_ON *op = t->pc.curve_on ;
	MATRIX m ;
	Float len ;
	Sint32 ease ;

	t->kind = TK_BEZIER ;
	t->time = op->time + 1 ;
	t->count = 1 ;
	ease = op->ease ;
	t->ease = ease ;
	t->from = &t->start ;
	t->a = &t->start_a ;
	t->start.x = t->val->x ;
	t->start.y = t->val->y ;
	t->start.z = t->val->z ;
	t->start_a.x = ( t->val->x - t->old->x ) * 10000.0F ;
	t->start_a.y = ( t->val->y - t->old->y ) * 10000.0F ;
	t->start_a.z = ( t->val->z - t->old->z ) * 10000.0F ;
	len = nlLength( &op->b, &op->to ) ;
	if( 0.0F != nlScalor( &t->start_a ) ) nlScaleUnitVector( &t->start_a, &t->start_a, len ) ;
	t->start_a.x += t->val->x ;
	t->start_a.y += t->val->y ;
	t->start_a.z += t->val->z ;
	if( t->mtx == NULL ) {
		if( t->cam->clip.flip ) {
			t->start.x = 0.0F - t->start.x ;
			t->start_a.x = 0.0F - t->start_a.x ;
		}
	}
	else {
		nlPushMatrix( NULL ) ;
		mtx_load( t->mtx ) ;
		mtx_store( &m ) ;
		nlInvertMatrix( &m ) ;
		mtx_load( &m ) ;
		vec_calc_self( &t->start ) ;
		vec_calc_self( &t->start_a ) ;
		if( t->cam->clip.flip ) {
			t->start.x = 0.0F - t->start.x ;
			t->start_a.x = 0.0F - t->start_a.x ;
		}
		nlPopMatrix( 1 ) ;
	}
	t->b = &op->b ;
	t->to = &op->to ;
	t->pc.l += op->len ;
}

/* TO_MTX: the clip's space, or a player's or its bone's */
static void track_mtx( CAM_TRACK *t )
{
	const CLIP_ARG *op = t->pc.arg ;
	Sint32 pl, bone ;

	if( op->arg[0] ) {
		pl = op->arg[1] ;
		TRACK_PL( pl ) ;
		bone = MAX( op->arg[2], 0 ) ;
		if( bone < BONE_MAX ) t->mtx = &bone_mtx[pl][bone] ;
		else t->mtx = &t->cam->clip.pl_mtx[pl] ;
	}
	else t->mtx = &t->cam->clip.mtx ;
	t->pc.l += op->len ;
}

/* TO_WAIT */
static void track_wait( CAM_TRACK *t )
{
	const CLIP_ARG *op = t->pc.arg ;

	t->wait = op->arg[0] ;
	t->pc.l += op->len ;
}

/* the same for a track of one value */
static Sint32 track_val_run( CAM_TRACK_VAL *t )
{
	Sint32 moved ;
	Float k ;

	moved = 0 ;
	while( 1 ) {
		if( t->pc.op == NULL || t->pc.op->op >= TO_MAX ) break ;
		if( t->wait > 0 ) break ;
		track_val_op[t->pc.op->op]( t ) ;
	}
	switch( t->kind ) {
	case TK_NONE :
		break ;
	case TK_STILL :
		t->now = *t->from ;
		moved = 1 ;
		break ;
	case TK_LINE :
		k = track_ratio( t->count, t->time, t->ease ) ;
		track_val_line_get( t, &t->now, k ) ;
		moved = 1 ;
		break ;
	case TK_CURVE :
		track_val_curve_get( t, &t->now, track_ratio( t->count, t->time, t->ease ) ) ;
		moved = 1 ;
		break ;
	default :
		break ;
	}
	if( t->wait > 0 ) t->wait-- ;
	if( t->count <= t->time ) t->count ++ ;
	if( t->count > t->time ) t->kind = TK_NONE ;
	return moved ;
}

/* TO_NONE */
static void track_val_none( CAM_TRACK_VAL *t )
{
	const CLIP_OP *op = t->pc.op ;

	t->kind = TK_NONE ;
	t->time = 0 ;
	t->count = 0 ;
	t->pc.l += op->len ;
}

/* TO_STILL */
static void track_val_still( CAM_TRACK_VAL *t )
{
	const TRACK_STILL_VAL *op = t->pc.still ;

	t->kind = TK_STILL ;
	t->time = 0 ;
	t->count = 0 ;
	t->from = &op->v ;
	t->pc.l += op->len ;
}

/* TO_LINE */
static void track_val_line( CAM_TRACK_VAL *t )
{
	const TRACK_MOVE_VAL *op = t->pc.move ;

	t->kind = TK_LINE ;
	t->time = op->time ;
	t->count = 0 ;
	t->ease = op->ease ;
	t->from = &op->v[0] ;
	t->to = &op->v[1] ;
	t->pc.l += op->len ;
}

/* TO_CURVE */
static void track_val_curve( CAM_TRACK_VAL *t )
{
	const TRACK_MOVE_VAL *op = t->pc.move ;

	t->kind = TK_CURVE ;
	t->time = op->time ;
	t->count = 0 ;
	t->ease = op->ease ;
	t->from = &op->v[0] ;
	t->a = &op->v[1] ;
	t->b = &op->v[2] ;
	t->to = &op->v[3] ;
	t->pc.l += op->len ;
}

/* TO_BONE: nothing for one value */
static void track_val_bone( CAM_TRACK_VAL *t )
{
	const CLIP_OP *op = t->pc.op ;

	t->pc.l += op->len ;
}

/* TO_LINE_ON */
static void track_val_line_on( CAM_TRACK_VAL *t )
{
	const TRACK_MOVE_VAL *op = t->pc.move ;

	t->kind = TK_LINE ;
	t->time = op->time + 1 ;
	t->count = 1 ;
	t->ease = op->ease ;
	t->from = &t->start ;
	t->start = *t->val ;
	if( t->cam->clip.flip && &t->cam->now.roll == t->val ) t->start = 0.0F - t->start ;
	t->to = &op->v[0] ;
	t->pc.l += op->len ;
}

/* TO_CURVE_ON: nothing */
static void track_val_curve_on( CAM_TRACK_VAL *t )
{
	const CLIP_OP *op = t->pc.op ;

	t->pc.l += op->len ;
}

/* TO_MTX: nothing */
static void track_val_mtx( CAM_TRACK_VAL *t )
{
	const CLIP_OP *op = t->pc.op ;

	t->pc.l += op->len ;
}

/* TO_WAIT */
static void track_val_wait( CAM_TRACK_VAL *t )
{
	const CLIP_ARG *op = t->pc.arg ;

	t->wait = op->arg[0] ;
	t->pc.l += op->len ;
}

/* how far a track is on its way, 0 to 1 */
static Float track_ratio( Sint32 count, Sint32 time, Sint32 ease )
{
	Float ratio, part, whole ;

	ratio = 1.0F ;
	if( time <= 0 ) time = 1 ;
	if( count > time ) count = time ;
	if( count < 0 ) count = 0 ;
	part = count ;
	whole = time ;
	switch( ease ) {
	case TE_EVEN :
		ratio = ( Float )count / time ;
		break ;
	case TE_IN :
		ratio = part ;
		ratio *= part ;
		ratio /= whole * whole ;
		break ;
	case TE_OUT :
		count = time - count ;
		ratio = ( Float )count * ( Float )count ;
		ratio /= ( Float )time * ( Float )time ;
		ratio = 1.0F - ratio ;
		break ;
	}
	return ratio ;
}

/* a point on the straight way from one place to another, */
static void track_line_get( CAM_TRACK *t, VECTOR *v, Float k )
{
	v->x = t->from->x + ( t->to->x - t->from->x ) * k ;
	v->y = t->from->y + ( t->to->y - t->from->y ) * k ;
	v->z = t->from->z + ( t->to->z - t->from->z ) * k ;
}

/* on a curve through the two on the way, */
static void track_curve_get( CAM_TRACK *t, VECTOR *v, Float k )
{
	CURVE_POS c ;
	CURVE_POS *p = &c ;

	p->t1 = 1.0F / 3.0F ;
	p->t2 = 2.0F / 3.0F ;
	p->t = k ;
	p->p0.x = t->from->x ;
	p->p0.y = t->from->y ;
	p->p0.z = t->from->z ;
	p->p1.x = t->a->x ;
	p->p1.y = t->a->y ;
	p->p1.z = t->a->z ;
	p->p2.x = t->b->x ;
	p->p2.y = t->b->y ;
	p->p2.z = t->b->z ;
	p->p3.x = t->to->x ;
	p->p3.y = t->to->y ;
	p->p3.z = t->to->z ;
	curve_pos( p ) ;
	v->x = p->now.x ;
	v->y = p->now.y ;
	v->z = p->now.z ;
}

/* and on a Bezier curve */
static void track_bezier_get( CAM_TRACK *t, VECTOR *v, Float k )
{
	BEZIER_POS c ;
	BEZIER_POS *p = &c ;

	p->t = k ;
	p->p0.x = t->from->x ;
	p->p0.y = t->from->y ;
	p->p0.z = t->from->z ;
	p->p1.x = t->a->x ;
	p->p1.y = t->a->y ;
	p->p1.z = t->a->z ;
	p->p2.x = t->b->x ;
	p->p2.y = t->b->y ;
	p->p2.z = t->b->z ;
	p->p3.x = t->to->x ;
	p->p3.y = t->to->y ;
	p->p3.z = t->to->z ;
	bezier_pos( p ) ;
	v->x = p->now.x ;
	v->y = p->now.y ;
	v->z = p->now.z ;
}

/* a value on the straight way, and */
static void track_val_line_get( CAM_TRACK_VAL *t, Float *v, Float k )
{
	*v = *t->from + ( *t->to - *t->from ) * k ;
}

/* on a curve through the two on the way */
static void track_val_curve_get( CAM_TRACK_VAL *t, Float *v, Float k )
{
	CURVE_VAL c ;
	CURVE_VAL *p = &c ;

	p->t1 = 1.0F / 3.0F ;
	p->t2 = 2.0F / 3.0F ;
	p->v[0] = *t->from ;
	p->v[1] = *t->a ;
	p->v[2] = *t->b ;
	p->v[3] = *t->to ;
	p->t = k ;
	*v = curve_val( p ) ;
}

/* the places to look at two points from, on either side of the line between them */
Sint32 side_pos_get( VECTOR *a, VECTOR *b, VECTOR *right, VECTOR *left )
{
	VECTOR mid, v ;
	Float dx, dz, dist ;
	Sint32 ang ;

	if( a == NULL || b == NULL || right == NULL || left == NULL ) return 0 ;
	mid.x = ( a->x + b->x ) * 0.5F ;
	mid.y = ( a->y + b->y ) * 0.5F ;
	mid.z = ( a->z + b->z ) * 0.5F ;
	dx = b->x - a->x ;
	dz = b->z - a->z ;
	ang = fatan2( -dz, dx ) ;
	ang -= 0x4000 ;
	ang = ( Uint16 )ang ;
	dist = fight_dist_get( a, b, CLIP_SIDE_DIST, CAM_FOV, 0 ) ;
	v.x = 0.0F + dist * fsca_cos( ang ) ;
	v.y = 0.0F ;
	v.z = 0.0F - dist * fsca_sin( ang ) ;
	right->x = mid.x + v.x ;
	right->y = mid.y ;
	right->z = mid.z + v.z ;
	left->x = mid.x - v.x ;
	left->y = mid.y ;
	left->z = mid.z - v.z ;
	return 1 ;
}
