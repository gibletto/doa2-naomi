/* The camera: three cameras, each with what it follows and how it gets there. One of them is shown. */

#include "types.h"
#include "sega.h"
#include "gamenow.h"
#include "stg_id.h"
#include "announce.h"
#include "select.h"
#include "player.h"
#include "matrix.h"
#include "hitmap.h"
#include "task.h"
#include "key.h"
#include "plmain.h"
#include "command.h"
#include "camera.h"
#include "pllook.h"
#include "plpos.h"
#include "plwork.h"
#include "replay.h"
#include "chr_id.h"
#include "camwork.h"
#include "line.h"
#include "plmove.h"
#include "judge.h"
#include "movedata.h"
#include "stgnow.h"
#include "angle.h"

/* the clips of a way of coming in that has none of its own */
#define CLIP_APPEAR			0xED		/* main_pl is 1, */
#define CLIP_APPEAR2		0xEE		/* or 0 */
#define CLIP_APPEAR_TAG2	0xEF		/* in a tag fight, of the second player */
#define CLIP_APPEAR_TAG		0xF0		/* and of the first */

#define ASK_MAX		8			/* how many kinds one move may choose from */

TEST_KEY_TIME test_key_time ;
CAMERA_WORK camera_work ;

static void camera_test( CAMERA *cam ) ;
static void camera_shake( CAMERA *cam ) ;
static void camera_step( CAMERA *cam ) ;
static void camera_near( CAMERA *cam ) ;
static void view_lift_get( CAMERA *cam ) ;
static void view_lift_set( CAMERA *cam ) ;
static void view_lift_end( CAMERA *cam ) ;
static void view_calc( CAM_VIEW *v, Sint32 calc ) ;
static void camera_disp( CAMERA *cam ) ;
static void camera_side( CAMERA *cam ) ;
static void camera_end( CAMERA_WORK *work ) ;

static void camera_scene_step( CAMERA_WORK *work ) ;
static void camera_init( CAMERA *cam, CAMERA_WORK *work ) ;
static void camera_pl( CAMERA_WORK *work ) ;
static void view_ang_get( void ) ;
static void camera_ask( CAMERA *cam ) ;
static void camera_ask_move( CAMERA *cam ) ;
Float len_xyz( Float x0, Float y0, Float z0, Float x1, Float y1, Float z1 ) ;
static const APPEAR_CLIP *appear_clip_get( Sint16 chr, Sint16 move ) ;

static Sint32 none_arg( CAMERA *cam, CAM_ARG *arg ) ;
static Sint32 middle_arg( CAMERA *cam, CAM_ARG *arg ) ;
static Sint32 fight_arg( CAMERA *cam, CAM_ARG *arg ) ;
static Sint32 side_arg( CAMERA *cam, CAM_ARG *arg ) ;
static Sint32 stay_arg( CAMERA *cam, CAM_ARG *arg ) ;
static Sint32 pl_floor_arg( CAMERA *cam, CAM_ARG *arg ) ;
static Sint32 pl_head_arg( CAMERA *cam, CAM_ARG *arg ) ;
static Sint32 pl_chest_arg( CAMERA *cam, CAM_ARG *arg ) ;
static Sint32 pl_up_arg( CAMERA *cam, CAM_ARG *arg ) ;
static Sint32 pl_watch_arg( CAMERA *cam, CAM_ARG *arg ) ;
static Sint32 place_arg( CAMERA *cam, CAM_ARG *arg ) ;
static Sint32 turn_arg( CAMERA *cam, CAM_ARG *arg ) ;
static Sint32 near_arg( CAMERA *cam, CAM_ARG *arg ) ;
static Sint32 opp_arg( CAMERA *cam, CAM_ARG *arg ) ;
static Sint32 edge_arg( CAMERA *cam, CAM_ARG *arg ) ;
static Sint32 round_arg( CAMERA *cam, CAM_ARG *arg ) ;
static Sint32 hit_arg( CAMERA *cam, CAM_ARG *arg ) ;
static Sint32 replay_arg( CAMERA *cam, CAM_ARG *arg ) ;
static Sint32 win_arg( CAMERA *cam, CAM_ARG *arg ) ;
static Sint32 win_view_arg( CAMERA *cam, CAM_ARG *arg ) ;
static Sint32 win_key_arg( CAMERA *cam, CAM_ARG *arg ) ;
static Sint32 loser_arg( CAMERA *cam, CAM_ARG *arg ) ;
static Sint32 script_arg( CAMERA *cam, CAM_ARG *arg ) ;
static Sint32 clip_arg( CAMERA *cam, CAM_ARG *arg ) ;
static Sint32 path_arg( CAMERA *cam, CAM_ARG *arg ) ;

/* by kind; the last is no kind's */
static Sint32 ( *kind_arg_set[CK_MAX + 1] )( CAMERA *cam, CAM_ARG *arg ) = {
	none_arg,
	middle_arg,
	fight_arg,
	side_arg,
	stay_arg,
	pl_floor_arg,
	pl_head_arg,
	pl_chest_arg,
	pl_up_arg,
	pl_watch_arg,
	place_arg,
	turn_arg,
	near_arg,
	opp_arg,
	edge_arg,
	round_arg,
	hit_arg,
	replay_arg,
	win_arg,
	win_view_arg,
	win_key_arg,
	loser_arg,
	script_arg,
	clip_arg,
	path_arg,
	none_arg
} ;

#define MIN( a, b )	( ( a ) > ( b ) ? ( b ) : ( a ) )
#define ABS( x )	( ( x ) < 0 ? -( x ) : ( x ) )
#define MAX( a, b )	( ( a ) > ( b ) ? ( a ) : ( b ) )

/* a wall the camera doesn't pass through */
#define CAM_WALL_CK( k )	( ( k ) >= HIT_WALL && !HIT_LOW_CK( k ) )

/* goes on with the next unless the wall is where this one asks for it: CAM_ASK.wall */
#define WALL_ASK_CK( d, w ) \
	if( !( 0.0F > ( d ) ) ) { \
		if( ( w ) > 0.0F && !( ( d ) > ( w ) ) ) continue ; \
		if( ( w ) < 0.0F && ( d ) > 0.0F - ( w ) ) continue ; \
	}

/* the kinds a player's move asks for, out of a list */
#define ASK_FIND( tbl ) { \
	move = info->move ; \
	for( e = tbl ; e->hit < CAM_ASK_END ; e++ ) { \
		if( *hit_p != e->hit ) continue ; \
		if( move != e->move ) continue ; \
		WALL_ASK_CK( *dist_p, e->wall ) ; \
		*list_p++ = e ; \
		n++ ; \
		if( n >= ASK_MAX ) break ; \
	} \
}

#pragma inline( camera_shift_clear )

/* no look along the line between the players */
static void camera_shift_clear( CAMERA *cam )
{
	cam->look_shift = 0.0F ;
	return ;
}

/* the task: each camera that is on picks its kind, moves, shakes and makes its view; then the game gets the one shown */
void camera_task( void )
{
	CAMERA_WORK *work = &camera_work ;
	CAMERA *cam ;
	Sint32 i ;

	while( 1 ) {
loop :
		camera_scene_step( work ) ;
		if( game_hold ) work->hold = 1 ;
		else work->hold = 0 ;
		view_ang_get() ;
		camera_pl( work ) ;
		for( i = 0 ; i < CAMERA_MAX ; i++ ) {
			cam = &work->cam[i] ;
			if( cam->on ) {
				camera_shift_clear( cam ) ;
				if( cam->test ) {
					camera_test( cam ) ;
					if( work->hold == 0 ) camera_shake( cam ) ;
				}
				else {
					camera_ask( cam ) ;
					if( work->hold == 0 ) {
						camera_kind( cam ) ;
						camera_step( cam ) ;
						camera_near( cam ) ;
						camera_shake( cam ) ;
					}
				}
				camera_disp( cam ) ;
				camera_side( cam ) ;
			}
		}
		camera_end( work ) ;
		task_sleep( 1 ) ;
		goto loop ;		/* the while never comes round by itself */
	}
}

/* the scene's cues: what the first camera does, and when */
static void camera_scene_step( CAMERA_WORK *work )
{
	Sint32 late, hit ;
	CAM_ARG arg ;
	CAM_PATH_PLACE place ;

	if( !work->scene ) return ;
	late = work->scene_time - work->scene->frame ;
	hit = ( late >= 0 ) ;
	if( hit ) hit = hit & !( late > 0 ) ;		/* in the cue's own frame only */
	if( hit ) {
		work->cam[0].kind = work->scene->kind ;
		memset( &arg, 0, sizeof( CAM_ARG ) ) ;
		arg.on = 1 ;
		switch( work->scene->kind ) {
		case CK_NONE :
			camera_set( 0, CK_FIGHT, NULL ) ;
			work->scene = NULL ;
			break ;
		case CK_FIGHT :
			camera_set( 0, CK_FIGHT, NULL ) ;
			break ;
		case CK_CLIP :
			arg.arg = work->scene->no ;
			arg.flag = CA_NO ;
			camera_set( 0, CK_CLIP, &arg ) ;
			break ;
		case CK_PATH :
			if( work->scene->base == 0 ) {
				place.pos.x = 0.0F ;
				place.pos.y = 0.0F ;
				place.pos.z = 0.0F ;
				place.ang = 0xC000 ;
			}
			else if( work->scene->base == 1 ) {
				place.pos.x = pl_info[0].x ;
				place.pos.y = pl_info[0].y - 1.0F ;
				place.pos.z = pl_info[0].z ;
				place.ang = view_ang ;
			}
			else {
				place.pos.x = pl_info[1].x ;
				place.pos.y = pl_info[1].y - 1.0F ;
				place.pos.z = pl_info[1].z ;
				place.ang = view_ang + 0x8000 ;
			}
			arg.no = work->scene->no ;
			arg.arg = 0 ;
			arg.arg2 = PATH_TIME ;
			arg.place = &place ;
			arg.flag = CA_NO | CA_FRAME | CA_SPEED | CA_PLACE ;
			camera_set( 0, CK_PATH, &arg ) ;
			break ;
		case CK_PL_UP :
			arg.no = work->scene->no ;
			arg.flag = CA_PL ;
			camera_set( 0, CK_PL_UP, &arg ) ;
			break ;
		case CK_PL_WATCH :
			arg.no = work->scene->no ;
			arg.flag = CA_PL ;
			camera_set( 0, CK_PL_WATCH, &arg ) ;
			break ;
		default :
			camera_set( 0, CK_FIGHT, NULL ) ;
			work->scene = NULL ;
			break ;
		}
		if( work->scene ) work->scene++ ;
	}
	if( game_hold == 0 ) work->scene_time++ ;
}

/* no camera is on */
void camera_work_init( CAMERA_WORK *work )
{
	CAMERA *cam ;
	PL_INFO *p ;
	Sint32 i ;

	memset( work, 0, sizeof( CAMERA_WORK ) ) ;
	for( i = 0 ; i < CAMERA_MAX ; i++ ) camera_init( &work->cam[i], work ) ;
	for( i = 0, p = pl_info ; i < PL_MAX ; i++, p++ ) {
		work->old[i].entry = p->entry ;
		work->old[i].pos.x = p->x ;
		work->old[i].pos.y = p->y ;
		work->old[i].pos.z = p->z ;
	}
	work->now = -1 ;
	work->scene = NULL ;
}

/* a camera as it starts: off, in the middle of the stage, and with how fast each part of its view goes to its goal */
static void camera_init( CAMERA *cam, CAMERA_WORK *work )
{
	Sint32 i ;

	memset( cam, 0, sizeof( CAMERA ) ) ;
	cam->work = work ;
	for( i = 0 ; i < CAMERA_MAX ; i++ ) {
		if( &cam->work->cam[i] == cam ) {
			cam->no = i ;
			break ;
		}
	}
	nlPushMatrix( 0 ) ;
	{
		nlUnitMatrix() ;
		mtx_store( &cam->mtx ) ;
		mtx_store( &cam->clip.mtx ) ;
	}
	nlPopMatrix( 1 ) ;
	cam->shake_on = 1 ;
	cam->shake_kind = SHAKE_OFF ;
	cam->shake_next = SHAKE_OFF ;
	cam->side_set = 1 ;
	cam->test = 0 ;
	cam->stat_old = fight_stat ;
	cam->play_stat_old = play_stat ;
	cam->now_calc = VIEW_POS ;
	cam->to_calc = VIEW_POS ;
	cam->kind_now = CK_MIDDLE ;
	cam->kind = CK_MIDDLE ;
	cam->unk_22A = 0 ;
	cam->start = 1 ;
	cam->step_on = 1 ;
	cam->near_ck = 1 ;
	cam->floor_ck = 1 ;
	cam->wall_ck = 1 ;
	cam->look_ck = 0 ;
	cam->dist_to = 3.7F ;
	cam->rnd = nlRand() ;
	cam->clip.next = CK_FIGHT ;
	cam->clip.look.cam = cam ;
	cam->clip.pos.cam = cam ;
	cam->clip.roll.cam = cam ;
	cam->clip.fov.cam = cam ;
	cam->kind_ck = 1 ;
	cam->to.look.y = 1.975F ;
	cam->to.ang.y = 0 ;
	cam->to.ang.dist = cam->dist_to ;
	cam->now.look.y = 1.975F ;
	cam->now.ang.y = 0 ;
	cam->now.ang.dist = cam->dist_to ;
	cam->now.fov = cam->to.fov = cam->base.fov = CAM_FOV ;
	cam->now.roll = cam->to.roll = cam->base.roll = 0.0F ;
	cam->div.pos.x = cam->div.pos.y = cam->div.pos.z = 24.0F ;
	cam->div.look.x = 4.0F ;
	cam->div.look.y = 16.0F ;
	cam->div.look.z = 4.0F ;
	cam->div.ang.x = 16 ;
	cam->div.ang.y = 16 ;
	cam->div.ang.z = 16 ;
	cam->div.ang.dist = 4.0F ;
	cam->div.fov = 16.0F ;
	cam->div.roll = 16.0F ;
	cam->log_no = 0 ;
	cam->still = 0x7FFE ;
	cam->scale.x = cam->scale.y = cam->scale.z = 1.0F ;
}

/* what the players do that the cameras go by */
static void camera_pl( CAMERA_WORK *work )
{
	Sint32 i ;
	CAM_PL *p ;
	CAM_PL_OLD *old ;
	PL_INFO *info ;
	const CAM_LINE *l ;
	Sint32 keep ;

	if( work->now < 0 || work->now >= CAMERA_MAX ) work->now = -1 ;
	for( p = work->pl, old = work->old, info = pl_info, i = 0 ; i < PL_MAX ; i++, info++, p++, old++ ) {
		p->hit = ( info->act == ACT_GUARD || info->act == ACT_STUN || info->act == ACT_HIT || info->act == ACT_DOWN_HIT ) ? 1 : 0 ;
		p->move_new = ( p->hit == old->hit && info->move == old->move ) ? 0 : 1 ;
		if( p->move_new ) {
			if( p->tag ) {
				if( ( info->move != MOVE_TAG_CHANGE && info->move != MOVE_TAG_CHANGE2 && info->move != MOVE_TAG_IN ) || p->hit ) p->tag = 0 ;
			}
			else if( ( info->move == MOVE_TAG_CHANGE || info->move == MOVE_TAG_CHANGE2 ) && !p->hit ) {
				p->tag = 1 ;
				p->pos.x = info->x ;
				p->pos.y = info->y ;
				p->pos.z = info->z ;
			}
		}
	}
	p = work->pl ;
	info = pl_info ;
	for( i = PL_MAX ; i > 0 ; i--, info++, p++ ) {
		if( !p->move_new ) continue ;
		keep = p->line_keep ;
		p->line_keep = 0 ;
		for( l = camera_line ; l->chr >= 0 ; l++ ) {
			if( info->chr != l->chr ) continue ;
			if( p->hit != l->hit ) continue ;
			if( info->move != l->move ) continue ;
			p->line_keep = 1 ;
			if( !keep ) work->line = view_ang ;
			break ;
		}
	}
	if( !work->pl[0].line_keep && !work->pl[1].line_keep ) work->line = view_ang ;
}

/* the line between the players: its angle and length */
static void view_ang_get( void )
{
	Float x = pl_info[1].x - pl_info[0].x ;
	Float z = pl_info[1].z - pl_info[0].z ;

	view_ang = fatan2( -z, x ) ;
	view_ang &= 0xFFFF ;
	x = x * x ;
	z = z * z ;
	pl_dist = _builtin_sqrtf( x + z ) ;
}

/* the camera's kind follows the game: the round's start, the replay, the winner's buttons, a fall over the edge, the
   entrances, the players' moves, and the count to continue */
static void camera_ask( CAMERA *cam )
{
	CAM_ARG arg ;
	VECTOR p1, p2, right, left ;
	Float dist[2] ;
	Sint32 ang, kind, n ;
	Sint32 ok ;
	Sint32 diff ;
	const APPEAR_CLIP *clip ;

	if( cam->stat_old != fight_stat && fight_stat == FS_START ) {
		if( intro_done || game_state == GS_ATTRACT ) {
			camera_init( cam, cam->work ) ;
			cam->on = 1 ;
			cam->kind = CK_FIGHT ;
			cam->start = 1 ;
			cam->cut = 1 ;
			p1.x = pl_info[0].x ;
			p1.y = pl_info[0].y ;
			p1.z = pl_info[0].z ;
			p2.x = pl_info[1].x ;
			p2.y = pl_info[1].y ;
			p2.z = pl_info[1].z ;
			side_pos_get( &p1, &p2, &right, &left ) ;
			n = 0 ;
			kind = wall_near_xz( &ang, &dist[n], right.x, right.z ) ;
			n = 1 ;
			kind = wall_near_xz( &ang, &dist[n], left.x, left.z ) ;		/* the right's kind is lost */
			cam->side = 0 ;
			cam->side_far = 0 ;
			if( 1.0F > dist[0] && CAM_WALL_CK( kind ) ) {
				if( dist[1] > dist[0] ) {
					cam->side = 1 ;
					cam->side_far = 1 ;
				}
			}
		}
		else {
			cam->work->scene = 0 ;
			memset( &arg, 0, sizeof( CAM_ARG ) ) ;
			arg.on = 1 ;
			arg.no = 60 ;
			diff = cam->now.ang.y ;
			diff += 0x4000 ;
			diff -= view_ang ;
			if( ( diff & 0xFFFF ) <= 0x8000 ) arg.arg = 0 ;
			else arg.arg = 1 ;
			arg.arg2 = 1 ;
			arg.flag = CA_TIME | CA_SIDE | CA_SPEED ;
			camera_set( cam->no, CK_TURN, &arg ) ;
		}
	}
	if( ( cam->stat_old != fight_stat || ( cam->kind == CK_FIGHT && cam->kind_now != CK_EDGE ) ) && fight_stat == FS_REPLAY ) camera_set( cam->no, CK_REPLAY, NULL ) ;
	if( fight_stat == FS_RESULT && win_pl < PL_MAX && pl_info[win_pl].entry == 1 ) {
		Sint32 on = key[win_pl].on ;

		ok = on & KEY_UP ;
		ok = ok || ( on & KEY_LEFT ) ;
		ok = ok || ( on & KEY_DOWN ) ;
		ok = ok || ( on & KEY_RIGHT ) ;
		ok = ok || ( on & KEY_B1 ) ;
		ok = ok || ( on & KEY_B3 ) ;
		ok = ok && ( on & KEY_B2 ) ;
		ok = ok && ( cam->kind_now == CK_CLIP || cam->kind_now == CK_WIN || cam->kind_now == CK_WIN_VIEW ) ;
		ok = ok && mode_sel != MODE_TAG ;
		ok = ok && !cont_sel_on ;
		if( ok ) camera_set( cam->no, CK_WIN_KEY, NULL ) ;
	}
	if( cam->kind_ck ) {
		Uint8 mode = edge_drop_on ;

		if( cam->edge_drop_old != mode ) {
			if( mode ) camera_set( cam->no, CK_EDGE, NULL ) ;
			else if( !conte_on || STG_NOW != STG_DRAGON_HILLS || !stg_part ) camera_set( cam->no, CK_FIGHT, NULL ) ;
		}
	}
	if( cam->stat_old != fight_stat && fight_stat == FS_PLAY && !conte_on && game_state == GS_PLAY ) cam->work->scene = 0 ;
	if( cam->stat_old != fight_stat && ( cam->stat_old == FS_RESULT || cam->stat_old == FS_END ) ) {
		cam->shake_kind = SHAKE_OFF ;
		cam->shake_next = SHAKE_NONE ;
		cam->shake = NULL ;
		cam->shake_side = 0 ;
	}
	if( cam->intro_pl_old != intro_pl ) {
		memset( &arg, 0, sizeof( CAM_ARG ) ) ;
		arg.on = 1 ;
		cam->work->scene = 0 ;
		switch( intro_pl ) {
		case 0 :
			if( intro_done || mode_sel == MODE_TAG ) {
				cam->cut = 1 ;
				cam->side = 0 ;
				cam->side_far = 0 ;
				camera_set( cam->no, CK_FIGHT, NULL ) ;
			}
			else {
				arg.no = 60 ;
				arg.arg = 0 ;
				arg.arg2 = 0 ;
				arg.flag = CA_TIME | CA_SIDE | CA_SPEED ;
				camera_set( cam->no, CK_TURN, &arg ) ;
			}
			break ;
		case 1 :
			cam->pl = 0 ;
			arg.on = 1 ;
			clip = appear_clip_get( pl_info[0].chr, pl_info[0].move ) ;
			if( !clip ) {
				arg.arg = main_pl ? CLIP_APPEAR : CLIP_APPEAR2 ;
				if( mode_sel == MODE_TAG ) arg.arg = CLIP_APPEAR_TAG ;
			}
			else {
				arg.arg = main_pl ? clip->no[0] : clip->no[1] ;
				if( mode_sel == MODE_TAG ) arg.arg = clip->no[1] ;
			}
			arg.flag = CA_NO ;
			camera_set( cam->no, CK_CLIP, &arg ) ;
			break ;
		case 2 :
			cam->pl = 1 ;
			arg.on = 1 ;
			clip = appear_clip_get( pl_info[1].chr, pl_info[1].move ) ;
			if( !clip ) {
				arg.arg = main_pl ? CLIP_APPEAR : CLIP_APPEAR2 ;
				if( mode_sel == MODE_TAG ) arg.arg = CLIP_APPEAR_TAG2 ;
			}
			else {
				arg.arg = main_pl ? clip->no[0] : clip->no[1] ;
				if( mode_sel == MODE_TAG ) arg.arg = clip->no[0] ;
			}
			arg.flag = CA_NO ;
			camera_set( cam->no, CK_CLIP, &arg ) ;
			break ;
		}
	}
	/* move 0x3C isn't known; cam_ask_all has it too, for CK_FIGHT */
	if( cam->kind_ck && ( !conte_on || STG_NOW != STG_DRAGON_HILLS || !stg_part || pl_info[0].move != 0x3C ) ) camera_ask_move( cam ) ;
	if( cam->announce_old != announce_no && announce_no == ANNOUNCE_CONTINUE ) {
		cam->pl = win_pl ^ 1 ;
		if( edge_gone[cam->pl] ) cam->pl = cam->pl ^ 1 ;
		camera_set( cam->no, CK_LOSER, NULL ) ;
	}
	if( cam->kind_now != cam->kind ) {
		cam->kind_now = cam->kind ;
		cam->start = 1 ;
	}
}

/* the kinds the players' moves ask for: first the character's own list, then all's, then a second of each;
   then one hit against a wall, one just hit by a move of cam_ask_hit, and one held who now holds the other */
static void camera_ask_move( CAMERA *cam )
{
	const CAM_ASK *list[ASK_MAX] ;
	CAM_ARG arg ;
	Sint32 hit[2], move_new[2] ;
	Float dist[2] ;
	Sint32 ang[2] ;
	Sint32 i, k, n, no, found, move, *hit_p, *new_p, *ang_p ;
	Float *dist_p ;
	PL_INFO *info, *opp ;
	CAM_PL *pl ;
	CAM_PL_OLD *old ;
	const CAM_ASK *e, **list_p ;
	const CAM_ASK_HIT *h ;
	const Sint32 *m ;

	if( cam->kind_now == CK_LOSER ) return ;
	if( mode_sel == MODE_SURVIVAL && cam->kind_now == CK_WIN_VIEW ) return ;
	no = cam->no ;
	info = pl_info ;
	pl = cam->work->pl ;
	hit_p = hit ;
	new_p = move_new ;
	dist_p = dist ;
	ang_p = ang ;
	for( i = PL_MAX ; i > 0 ; i--, info++, pl++, hit_p++, new_p++, dist_p++, ang_p++ ) {
		*hit_p = pl->hit ;
		*new_p = pl->move_new ;
		k = wall_near_xz( ang_p, dist_p, info->x, info->z ) ;
		if( !CAM_WALL_CK( k ) ) *dist_p = 1000.0F ;		/* none: farther than any asked for */
		else *dist_p = MAX( 0.0F, *dist_p ) ;
		*ang_p &= 0xFFFF ;
	}
	move = info->move ;	/* forced */
	for( i = ASK_MAX, list_p = list ; i > 0 ; i--, list_p++ ) *list_p = NULL ;
	list_p = list ;
	n = 0 ;
	for( hit_p = hit, new_p = move_new, dist_p = dist, i = 0, info = pl_info, found = 0 ; i < PL_MAX ; i++, info++, hit_p++, new_p++, dist_p++ ) {
		if( !*new_p ) continue ;
		if( info->move_from ) continue ;
		ASK_FIND( cam_ask_chr[info->chr] ) ;
		if( n ) {
			cam->pl = i ;
			found = 1 ;
			break ;
		}
	}
	for( hit_p = hit, new_p = move_new, dist_p = dist, i = 0, info = pl_info ; i < PL_MAX ; i++, info++, hit_p++, new_p++, dist_p++ ) {
		if( found ) break ;
		if( !*new_p ) continue ;
		if( info->move_from ) continue ;
		ASK_FIND( cam_ask_all ) ;
		if( n ) {
			cam->pl = i ;
			found = 1 ;
			break ;
		}
	}
	move = cam->kind == cam->kind_now ? info->move : 0 ;	/* forced */
	for( hit_p = hit, new_p = move_new, dist_p = dist, i = 0, info = pl_info ; i < PL_MAX ; i++, info++, hit_p++, new_p++, dist_p++ ) {
		if( found ) break ;
		if( !*new_p ) continue ;
		if( info->move_from ) continue ;
		ASK_FIND( cam_ask_chr2[info->chr] ) ;
		if( n ) {
			cam->pl = i ;
			found = 1 ;
			break ;
		}
	}
	for( hit_p = hit, new_p = move_new, dist_p = dist, i = 0, info = pl_info ; i < PL_MAX ; i++, info++, hit_p++, new_p++, dist_p++ ) {
		if( found ) break ;
		if( !*new_p ) continue ;
		if( info->move_from ) continue ;
		ASK_FIND( cam_ask_all2 ) ;
		if( n ) {
			cam->pl = i ;
			found = 1 ;
			break ;
		}
	}
	if( n ) {
		e = list[cam->rnd % n] ;
		cam->rnd++ ;
		memset( &arg, 0, sizeof( CAM_ARG ) ) ;
		arg.on = 1 ;
		switch( e->kind ) {
		case CK_FIGHT :
			camera_set( no, CK_FIGHT, NULL ) ;
			break ;
		case CK_PLACE :
			arg.on = 1 ;
			arg.no = e->arg ;
			arg.flag = CA_TIME ;
			camera_set( no, CK_PLACE, &arg ) ;
			break ;
		case CK_NEAR :
			arg.on = 1 ;
			arg.arg = e->arg ;
			arg.flag = CA_TIME ;
			camera_set( no, CK_NEAR, &arg ) ;
			break ;
		case CK_ROUND :
			arg.on = 1 ;
			arg.flag = 0 ;
			camera_set( no, CK_ROUND, &arg ) ;
			break ;
		case CK_WIN :
			arg.on = 1 ;
			arg.no = e->arg ;
			arg.flag = CA_TIME ;
			camera_set( no, CK_WIN, &arg ) ;
			break ;
		case CK_WIN_VIEW :
			arg.on = 1 ;
			arg.no = cam->work->win_view_no ;
			arg.flag = CA_NO ;
			if( ( mode_sel == MODE_TAG && fight_stat == FS_RESULT ) || arg.no < 0 ) {
				arg.on = 1 ;
				arg.no = 120 ;
				arg.flag = CA_TIME ;
				camera_set( no, CK_WIN, &arg ) ;
			}
			else camera_set( no, CK_WIN_VIEW, &arg ) ;
			break ;
		case CK_SCRIPT :
			arg.on = 1 ;
			arg.no = e->no ;
			arg.arg2 = e->arg ;
			arg.flag = CA_NO | CA_TIME ;
			camera_set( no, CK_SCRIPT, &arg ) ;
			break ;
		case CK_CLIP :
			arg.on = 1 ;
			arg.arg = e->no ;
			arg.flag = CA_NO ;
			camera_set( no, CK_CLIP, &arg ) ;
			break ;
		default :
			camera_set( no, CK_FIGHT, NULL ) ;
		}
	}
	if( hit[0] != hit[1] ) {
		for( i = 0 ; i < PL_MAX ; i++ ) {
			if( !move_new[i] ) continue ;
			if( !hit[i] ) continue ;
			info = &pl_info[i] ;
			k = 0 ;
			for( m = cam_wall_react ; *m != MOVE_NONE ; m++ ) {
				if( info->move != *m ) continue ;
				k = 1 ;
				break ;
			}
			if( k ) k = lie_wall_ck( i, cam->side ) ;
			if( k ) {
				cam->pl = i ;
				memset( &arg, 0, sizeof( CAM_ARG ) ) ;
				arg.on = 1 ;
				arg.no = 2 ;
				arg.flag = CA_TIME ;
				camera_set( no, CK_OPP, &arg ) ;
			}
		}
	}
	found = 0 ;
	hit_p = &hit[1] ;
	info = &pl_info[0] ;
	old = cam->work->old ;
	opp = &pl_info[1] ;
	dist_p = &dist[1] ;
	for( i = PL_MAX ; i > 0 ; i--, info++, opp--, old++, dist_p--, hit_p-- ) {
		if( *hit_p ) continue ;
		move = opp->move ;
		if( ( info->act == ACT_HIT || info->act == ACT_STUN ) && old->hit_now ) {
			for( h = cam_ask_hit[opp->chr] ; h->move != MOVE_NONE ; h++ ) {
				if( move == h->move ) {
					WALL_ASK_CK( *dist_p, h->wall ) ;
					cam->pl = ( i == PL_MAX ) ? 1 : 0 ;		/* the one whose move it is */
					memset( &arg, 0, sizeof( CAM_ARG ) ) ;
					arg.on = 1 ;
					switch( h->kind ) {
					case CK_FIGHT :
						camera_set( no, CK_FIGHT, NULL ) ;
						break ;
					case CK_CLIP :
						arg.on = 1 ;
						arg.arg = h->no ;
						arg.flag = CA_NO ;
						camera_set( no, CK_CLIP, &arg ) ;
						break ;
					default :
						camera_set( no, CK_FIGHT, NULL ) ;
					}
					found = 1 ;
					break ;
				}
			}
			if( found ) break ;
		}
	}
	info = &pl_info[0] ;
	old = cam->work->old ;
	opp = &pl_info[1] ;
	new_p = move_new ;
	for( i = PL_MAX ; i > 0 ; i--, info++, old++, opp--, new_p++ ) {
		if( cam->kind != cam->kind_now ) break ;
		if( cam->start ) break ;
		if( !*new_p ) continue ;
		if( ( info->act == ACT_HOLD_HIT && opp->act == ACT_HELD && old->act == ACT_HELD ) || ( info->act == ACT_THROW && opp->act == ACT_THROWN && old->act == ACT_THROWN ) ) camera_set( no, CK_FIGHT, NULL ) ;
	}
	if( cam->unk_23C > 0 ) cam->unk_23C-- ;
}

#pragma inline( view_lift )
/* takes the lift out of the view, or puts it in, as lift_on changes: camera_disp adds it, and what is
   shown mustn't jump */
static void view_lift( CAMERA *cam )
{
	if( cam->lift_old != cam->lift_on ) {
		if( cam->lift_on ) view_lift_end( cam ) ;
		else view_lift_set( cam ) ;
		cam->lift_old = cam->lift_on ;
	}
	return ;
}

/* takes the view to where it goes: at once, or a part of the way */
static void camera_step( CAMERA *cam )
{
	VECTOR *pos, *look, *to_pos, *to_look, *div_pos, *div_look ;
	CAM_ANG *ang, *to_ang, *div_ang ;
	Float *fov, *to_fov, *div_fov, *roll, *to_roll, *div_roll, dist ;
	Sint32 way ;
	Float len ;

	if( cam->step_on == 0 ) return ;
	pos = &cam->now.pos ;
	look = &cam->now.look ;
	ang = &cam->now.ang ;
	fov = &cam->now.fov ;
	roll = &cam->now.roll ;
	to_pos = &cam->to.pos ;
	to_look = &cam->to.look ;
	to_ang = &cam->to.ang ;
	to_fov = &cam->to.fov ;
	to_roll = &cam->to.roll ;
	div_pos = &cam->div.pos ;
	div_look = &cam->div.look ;
	div_ang = &cam->div.ang ;
	div_fov = &cam->div.fov ;
	div_roll = &cam->div.roll ;
	ROLL_WRAP( *roll, dist ) ;
	ROLL_WRAP( *to_roll, dist ) ;
	view_calc( &cam->now, cam->to_calc ) ;
	view_calc( &cam->to, cam->to_calc ) ;
	if( cam->cut ) {
		switch( cam->now_calc ) {
		case VIEW_POS :
			look->x = to_look->x ;
			look->z = to_look->z ;
			ang->x = to_ang->x ;
			ang->y = to_ang->y ;
			ang->z = to_ang->z ;
			ang->dist = to_ang->dist ;
			*fov = *to_fov ;
			*roll = *to_roll ;
			if( cam->lift_on ) view_lift_get( cam ) ;
			view_lift( cam ) ;
			look->y = to_look->y ;
			break ;
		case VIEW_ANG :
			pos->x = to_pos->x ;
			pos->z = to_pos->z ;
			look->x = to_look->x ;
			look->z = to_look->z ;
			*fov = *to_fov ;
			*roll = *to_roll ;
			if( cam->lift_on ) view_lift_get( cam ) ;
			view_lift( cam ) ;
			look->y = to_look->y ;
			pos->y = to_pos->y ;
			break ;
		default :
			pos->x = to_pos->x ;
			pos->y = to_pos->y ;
			pos->z = to_pos->z ;
			ang->x = to_ang->x ;
			ang->y = to_ang->y ;
			ang->z = to_ang->z ;
			ang->dist = to_ang->dist ;
			*fov = *to_fov ;
			*roll = *to_roll ;
			break ;
		}
	}
	else {
		switch( cam->now_calc ) {
		case VIEW_POS :
			way = fatan2( to_look->z - look->z, look->x - to_look->x ) ;
			len = len_xz( to_look->x, to_look->z, look->x, look->z ) ;
			dist = len ;
			if( cam->kind_now == CK_WIN_VIEW ) ease_to( &dist, 0.0F, 0.0F, div_look->x, 0.4F ) ;
			else ease_to( &dist, 0.0F, 0.1F, div_look->x, 0.4F ) ;
			look->x = to_look->x + dist * fsca_cos( way ) ;
			look->z = to_look->z - dist * fsca_sin( way ) ;
			ease_ang( &ang->x, to_ang->x, DEG( 1 ), div_ang->x, DEG( 1 ) ) ;
			ease_ang( &ang->y, to_ang->y, DEG( 10 ), div_ang->y, DEG( 4 ) ) ;
			ease_ang( &ang->z, to_ang->z, 0, div_ang->z, 1 ) ;
			ease_to( &ang->dist, to_ang->dist, 0.0F, div_ang->dist, 0.5F ) ;
			if( cam->lift_on ) view_lift_get( cam ) ;
			view_lift( cam ) ;
			if( cam->kind_now == CK_WIN_VIEW ) ease_to( &look->y, to_look->y, 0.0F, div_look->y, 0.4F ) ;
			else ease_to( &look->y, to_look->y, 0.01F, div_look->y, 0.4F ) ;
			break ;
		case VIEW_ANG :
			way = fatan2( to_pos->z - pos->z, pos->x - to_pos->x ) ;
			len = len_xz( to_pos->x, to_pos->z, pos->x, pos->z ) ;
			dist = len ;
			ease_to( &dist, 0.0F, 0.1F, div_pos->x, 0.4F ) ;
			pos->x = to_pos->x + dist * fsca_cos( way ) ;
			pos->z = to_pos->z - dist * fsca_sin( way ) ;
			way = fatan2( to_look->z - look->z, look->x - to_look->x ) ;
			len = len_xz( to_look->x, to_look->z, look->x, look->z ) ;
			dist = len ;
			ease_to( &dist, 0.0F, 0.1F, div_look->x, 0.4F ) ;
			look->x = to_look->x + dist * fsca_cos( way ) ;
			look->z = to_look->z - dist * fsca_sin( way ) ;
			if( cam->lift_on ) view_lift_get( cam ) ;
			view_lift( cam ) ;
			ease_to( &pos->y, to_pos->y, 0.01F, div_pos->y, 0.4F ) ;
			ease_to( &look->y, to_look->y, 0.01F, div_look->y, 0.4F ) ;
			break ;
		default :
			pos->x = to_pos->x ;
			pos->y = to_pos->y ;
			pos->z = to_pos->z ;
			ang->x = to_ang->x ;
			ang->y = to_ang->y ;
			ang->z = to_ang->z ;
			ang->dist = to_ang->dist ;
		}
		ease_to( fov, *to_fov, 0.0F, *div_fov, 0.5F ) ;
		ease_to( roll, *to_roll, 0.0F, *div_roll, 1.6F ) ;
	}
	view_calc( &cam->now, cam->now_calc ) ;
}

/* as near as a camera may come */
#define NEAR_DIST	3.7F

/* keeps the view from coming too near */
static void camera_near( CAMERA *cam )
{
	CAM_VIEW *v = &cam->now ;
	Float dist = NEAR_DIST ;

	switch( cam->to_calc ) {
	case VIEW_POS :
		if( dist > v->ang.dist && cam->near_ck && cam->near ) v->ang.dist = dist ;
		break ;
	case VIEW_ANG :
		if( dist > v->ang.dist && cam->near_ck && cam->near ) {
			v->pos.x = ( v->pos.x - v->look.x ) * dist / v->ang.dist ;
			v->pos.x += v->look.x ;
			v->pos.y = ( v->pos.y - v->look.y ) * dist / v->ang.dist ;
			v->pos.y += v->look.y ;
			v->pos.z = ( v->pos.z - v->look.z ) * dist / v->ang.dist ;
			v->pos.z += v->look.z ;
			v->ang.dist = dist ;
		}
		break ;
	}
	cam->near = ( cam->near || NEAR_DIST <= v->ang.dist ) ;
}

/* how far to raise the view for the floor to be at the picture's lower edge */
static void view_lift_get( CAMERA *cam )
{
	CAM_VIEW *v = &cam->now ;
	VECTOR lift, a, b ;
	Sint32 ang ;

	lift.x = lift.y = lift.z = 0.0F ;
	if( cam->to_calc == VIEW_ANG ) {
		a.x = v->pos.x ;
		a.y = 0.0F ;
		a.z = v->pos.z ;
		b.x = v->look.x ;
		b.y = 0.0F ;
		b.z = v->look.z ;
		v->ang.dist = nlLength( &a, &b ) ;
	}
	ang = ( Sint32 )( DEG_F( v->fov * 0.5F ) + 0.5F ) & 0xFFFF ;
	lift.y = v->ang.dist * nlTan( nlArcTan( nlTan( ang ) * 0.66F ) ) - CAM_HIGH ;
	lift.y = MAX( lift.y, 0.0F ) ;
	cam->lift.y = lift.y ;
}

/* puts the lift into the view for good */
static void view_lift_set( CAMERA *cam )
{
	cam->now.pos.x += cam->lift.x ;
	cam->now.look.x += cam->lift.x ;
	cam->now.pos.y += cam->lift.y ;
	cam->now.look.y += cam->lift.y ;
	cam->now.pos.z += cam->lift.z ;
	cam->now.look.z += cam->lift.z ;
	cam->lift.x = 0.0F ;
	cam->lift.y = 0.0F ;
	cam->lift.z = 0.0F ;
}

/* takes the lift out of the view */
static void view_lift_end( CAMERA *cam )
{
	cam->now.pos.x -= cam->lift.x ;
	cam->now.look.x -= cam->lift.x ;
	cam->now.pos.y -= cam->lift.y ;
	cam->now.look.y -= cam->lift.y ;
	cam->now.pos.z -= cam->lift.z ;
	cam->now.look.z -= cam->lift.z ;
}

/* stops the shake */
#define SHAKE_END( cam ) { \
	( cam )->shake_kind = SHAKE_OFF ; \
	( cam )->shake_next = SHAKE_NONE ; \
	( cam )->shake_side = 0 ; \
	( cam )->shake = NULL ; \
}

/* starts the shake asked for, or goes on with the one that runs */
static void camera_shake( CAMERA *cam )
{
	Sint8 kind, side ;
	Sint32 no ;

	if( cam->shake ) cam->shake++ ;
	if( cam->shake_next != SHAKE_NONE ) if( cam->shake_next != cam->shake_kind ) {
		if( cam->shake_next == SHAKE_OFF ) {
			cam->shake_kind = SHAKE_OFF ;
			cam->shake_next = SHAKE_NONE ;
			cam->shake = NULL ;
			cam->shake_side = 0 ;
		}
		else {
			side = ( ( ( kind = cam->shake_next ) >= SHAKE_LONG_SIDE && kind <= SHAKE_LONG_SIDE + 3 ) || ( kind >= SHAKE_SHORT_SIDE && kind <= SHAKE_SHORT_SIDE + 3 ) ) ? 1 : 0 ;
			cam->shake_kind = kind ;
			cam->shake_next = SHAKE_NONE ;
			cam->shake_side = side ;
			/* cam_shake has the four long ones and the four short: those from side to side share them */
			if( cam->shake_kind <= SHAKE_LONG + 3 ) no = cam->shake_kind ;
			else if( cam->shake_kind <= SHAKE_LONG_SIDE + 3 ) no = cam->shake_kind - 4 ;
			else if( cam->shake_kind <= SHAKE_SHORT + 3 ) no = cam->shake_kind - 4 ;
			else if( cam->shake_kind <= SHAKE_SHORT_SIDE + 3 ) no = cam->shake_kind - 8 ;
			cam->shake = cam_shake[no] ;
			if( cam_shake_num <= no || no < 0 ) SHAKE_END( cam ) ;
		}
	}
	if( cam->shake_kind >= SHAKE_NONE || cam->shake_kind < 0 ) SHAKE_END( cam ) ;
	if( cam->shake ) if( *cam->shake == SHAKE_LIST_END ) {
		cam->shake = NULL ;
		cam->shake_side = 0 ;
		cam->shake_kind = SHAKE_OFF ;
	}
}

/* finds one part of a view from the others: VIEW_ */
static void view_calc( CAM_VIEW *v, Sint32 calc )
{
	Float x, y, z, d ;

	switch( calc ) {
	case VIEW_POS :
		x = v->ang.dist * fsca_cos( v->ang.x ) ;
		d = x ;
		x = x * fsca_sin( v->ang.y ) ;
		v->pos.x = v->look.x ;
		v->pos.x += x ;
		y = v->ang.dist * fsca_sin( v->ang.x ) ;
		v->pos.y = v->look.y + y ;
		z = d * fsca_cos( v->ang.y ) ;
		v->pos.z = v->look.z + z ;
		break ;
	case VIEW_ANG :
		v->ang.z = 0 ;
		x = v->pos.x - v->look.x ;
		z = v->look.z - v->pos.z ;
		v->ang.y = fatan2( x, -z ) ;
		d = x * x + z * z ;
		if( 0.0F == d ) d = 1.0F ;
		d = sqrt( d ) ;
		v->ang.x = fatan2( d, v->look.y - v->pos.y ) ;
		v->ang.x -= 0x4000 ;
		v->ang.x &= 0xFFFF ;
		v->ang.dist = nlLength( &v->look, &v->pos ) ;
		break ;
	case VIEW_LOOK :
		x = v->ang.dist * fsca_cos( v->ang.x ) ;
		d = x ;
		x = x * fsca_sin( v->ang.y ) ;
		v->look.x = v->pos.x ;
		v->look.x -= x ;
		y = v->ang.dist * fsca_sin( v->ang.x ) ;
		v->look.y = v->pos.y - y ;
		z = d * fsca_cos( v->ang.y ) ;
		v->look.z = v->pos.z - z ;
		break ;
	}
}

/* makes the view that is shown: shaken, raised, and kept over the floor and off the walls */
static void camera_disp( CAMERA *cam )
{
	CAM_VIEW *v = &cam->now, *disp = &cam->disp ;
	VECTOR shake, pos, look, d, a, b ;
	Float f, y, len, wall, look_wall, dist ;
	Sint32 ang, wall_ang, look_ang, kind ;

	shake.x = shake.y = shake.z = 0.0F ;
	view_calc( &cam->now, cam->to_calc ) ;
	f = ( cam->shake ? *cam->shake : 0 ) * 0.0001F ;
	if( cam->shake_on == 0 ) f = 0.0F ;
	if( 0 ) cam->shake_on = 0 ;		/* switched off, a guess; forced */
	if( 0.0F != f ) {
		if( cam->shake_side == 0 ) shake.y += f ;
		else {
			shake.x += f * fsca_cos( v->ang.y ) * 2.0F ;
			shake.z -= f * fsca_sin( v->ang.y ) * 2.0F ;
		}
	}
	nlPushMatrix( NULL ) ;
	nlUnitMatrix() ;
	pos.x = v->pos.x + shake.x ;
	pos.y = v->pos.y + shake.y ;
	pos.z = v->pos.z + shake.z ;
	look.x = v->look.x + shake.x ;
	look.y = v->look.y + shake.y ;
	look.z = v->look.z + shake.z ;
	pos.y += cam->lift.y ;
	look.y += cam->lift.y ;
	if( cam->floor_ck ) {
		y = floor_y( v->pos.x, v->pos.z ) ;
		/* in some stages the floor is taken for no lower than this */
		if( STG_NOW == STG_AERIAL_GARDEN ) {
			if( y < 1.0F ) y = 1.0F ;
		}
		else if( STG_NOW == STG_WHITE_STORM ) y += 0.1F ;
		else if( STG_NOW == STG_FIREFLY ) {
			if( y < 1.0F ) y = 1.0F ;
		}
		else if( STG_NOW == STG_WATER_FALL ) {
			if( y < 1.31F ) y = 1.31F ;
		}
		else if( STG_NOW == STG_WATER_FALL_NIGHT ) {
			if( y < 1.31F ) y = 1.31F ;
		}
		else if( STG_NOW == STG_BIO_LAB ) {
			if( y < 1.9513F ) y = 1.9513F ;
		}
		pos.y = MAX( pos.y, y + 0.3F ) ;
	}
	if( cam->wall_ck ) {
		d.x = pos.x ;
		d.x = d.x - look.x ;
		d.z = pos.z ;
		d.z -= look.z ;
		ang = fatan2( d.x, d.z ) ;
		a.x = pos.x ;
		a.y = 0.0F ;
		a.z = pos.z ;
		b.x = look.x ;
		b.y = 0.0F ;
		b.z = look.z ;
		len = nlLength( &a, &b ) ;
		kind = stage_hit( &wall_ang, &wall, look.x, look.z ) ;
		if( !CAM_WALL_CK( kind ) ) {
			kind = wall_dist_ang_get( &dist, look.x, look.z, ang ) ;
			if( len > dist && CAM_WALL_CK( kind ) ) {
				pos.x = look.x + dist * fsca_sin( ang ) ;
				pos.z = look.z + dist * fsca_cos( ang ) ;
			}
		}
	}
	if( cam->look_ck ) {
		kind = stage_hit( &look_ang, &look_wall, look.x, look.z ) ;
		if( kind >= HIT_WALL ) {
			look_ang += 0x4000 ;
			look.x += look_wall * fsca_cos( look_ang ) ;
			look.z -= look_wall * fsca_sin( look_ang ) ;
		}
	}
	nlLookAt( &pos, &look, ( 0x10000 - ( Sint32 )( DEG_F( v->roll ) ) ) & 0xFFFF ) ;
	disp->pos.x = pos.x ;
	disp->pos.y = pos.y ;
	disp->pos.z = pos.z ;
	disp->look.x = look.x ;
	disp->look.y = look.y ;
	disp->look.z = look.z ;
	disp->roll = v->roll ;
	disp->fov = v->fov ;
	view_calc( disp, VIEW_ANG ) ;
	mtx_store( &cam->mtx ) ;
	nlPopMatrix( 1 ) ;
}

/* finds which side of the players it is on, and turns it back when that changes */
static void camera_side( CAMERA *cam )
{
	Sint32 turn ;

	cam->side_old = cam->side ;
	if( ( ( cam->now.ang.y - view_ang + 0x4000 ) & 0xFFFF ) <= 0x8000 ) cam->side = 0 ;
	else cam->side = 1 ;
	if( ( ( cam->now.ang.y - cam->work->line + 0x4000 ) & 0xFFFF ) <= 0x8000 ) cam->side_far = 0 ;
	else cam->side_far = 1 ;
	if( cam->side_old != cam->side ) {
		cam->turn_fast = ( ABS( cam->turn ) > 0x2000 ) ;
		if( game_state == GS_ATTRACT || ( conte_on && conte_fight ) ) {
			if( 0.0F != ( Float )cam->turn ) {
				if( ( Float )cam->turn > 0.0F ) cam->turn = -0x2000 ;
				else cam->turn = 0x2000 ;
				cam->turn = cam->turn * 3 / 4 ;
			}
		}
	}
	if( cam->turn_fast ) {
		if( ABS( cam->turn ) < 0x2000 ) cam->turn_fast = 0 ;
	}
	if( game_hold == 0 ) {
		cam->log_no++ ;
		cam->still++ ;
	}
	if( cam->log_no >= CAM_LOG_MAX ) cam->log_no = 0 ;
	cam->log[cam->log_no] = 0 ;
	cam->still = MIN( cam->still, 0x7FFE ) ;
	cam->still = MAX( 0, cam->still ) ;
}

/* takes the view of the camera shown for the game, and keeps this frame for the next, for camera_ask to
   find what changed */
static void camera_end( CAMERA_WORK *work )
{
	CAMERA *cam ;
	CAM_VIEW *v ;
	CAM_PL *pl ;
	CAM_PL_OLD *old ;
	PL_INFO *info ;
	Sint32 *now, *from, *to, *old2 ;
	Sint32 i, j ;

	for( i = 0 ; i < CAMERA_MAX ; i++ ) {
		cam = &work->cam[i] ;
		if( cam->on == 0 ) continue ;
		cam->stat_old = fight_stat ;
		cam->intro_pl_old = intro_pl ;
		cam->edge_drop_old = edge_drop_on ;
		cam->play_stat_old = play_stat ;
		cam->announce_old = announce_no ;
		cam->pushed = ( wall_pushed[0] || wall_pushed[1] ) ;
		cam->kind_old = cam->kind_now ;
	}
	if( work->now >= 0 && work->now < CAMERA_MAX ) {
		cam = &work->cam[work->now] ;
		v = &cam->disp ;
		nlMatrixMode( 3 ) ;
		nlUnitMatrix() ;
		nlTranslate( cam->scroll.x, cam->scroll.y, cam->scroll.z ) ;
		nlScale( cam->scale.x, cam->scale.y, cam->scale.z ) ;
		nlPerspective( ( Sint32 )( DEG_F( v->fov ) + 0.5F ) & 0xFFFF, 4.0F / 3.0F, 0.3F, 300.0F ) ;
		nlMatrixMode( 1 ) ;
		cam_x = v->pos.x ;
		cam_y = v->pos.y ;
		cam_z = v->pos.z ;
		cam_look_x = v->look.x ;
		cam_look_y = v->look.y ;
		cam_look_z = v->look.z ;
		cam_ang_x = v->ang.x ;
		cam_ang_y = v->ang.y ;
		cam_ang_z = ( Sint32 )( DEG_F( v->roll ) ) ;
		cam_fov = v->fov ;
		if( cam->side_set ) cam_side_now = cam->side ;
		cam_kind_now = cam->kind_now ;
		cam_shake_now = cam->shake_kind ;
		mtx_load( &cam->mtx ) ;
		mtx_store( &view_mtx ) ;
		if( game_state != GS_SELECT && game_state != GS_ATTRACT ) {
			if( fight_stat == FS_START || fight_stat == FS_PLAY || fight_stat == FS_END ) replay_to->edge_pl = cam->edge.pl ;
		}
	}
	for( info = pl_info, pl = work->pl, old = work->old, i = PL_MAX ; i > 0 ; i--, info++, pl++, old++ ) {
		old->hit = pl->hit ;
		old->tag = pl->tag ;
		old->move = info->move ;
		old->att_hit = info->att_hit ;
		old->hit_now = info->hit ;
		old->life = info->life ;
		old->act = info->act ;
		old->combo_on = info->combo_on ;
		old->combo = info->combo ;
		old->pos.x = info->x ;
		old->pos.y = info->y ;
		old->pos.z = info->z ;
	}
	if( game_hold == 0 ) {
		for( i = 0 ; i < CAMERA_MAX ; i++ ) {
			cam = &work->cam[i] ;
			if( cam->on == 0 ) continue ;
			now = ( Sint32 * )&cam->now ;
			from = ( Sint32 * )&cam->old ;
			old2 = ( Sint32 * )&cam->old2 ;
			to = ( Sint32 * )&cam->old ;
			for( j = sizeof( CAM_VIEW ) / 4 ; j > 0 ; j-- ) {
				*old2++ = *from++ ;
				*to++ = *now++ ;
			}
		}
	}
}

/* a button of the test camera works faster the longer it is held */
#define TEST_KEY( k, t ) \
	if( key[0].on & ( k ) ) { \
		test_key_time.t += 1.0F / 48.0F ; \
		test_key_time.t = MIN( test_key_time.t, 1.0F ) ; \
	} \
	else test_key_time.t = 0.0F ;

/* a kind the test camera passes over, as it runs only when it is asked for */
#define TEST_KIND_SKIP( k, step ) \
	if( cam->kind == ( k ) && cam->kind_now != ( k ) ) cam->kind step ;

/* turns the test camera with the first player's buttons, or with B2 held moves it; and changes its
   kind, or with B2 held its field of view and roll, with the second's */
static void camera_test( CAMERA *cam )
{
	CAM_VIEW *v = &cam->now, *to = &cam->to ;
	Float speed ;
	Sint32 ang ;

	cam->start = 1 ;
	cam->near_ck = 0 ;
	cam->floor_ck = 0 ;
	cam->wall_ck = 0 ;
	cam->look_ck = 0 ;
	cam->to_calc = VIEW_POS ;
	cam->now_calc = VIEW_POS ;
	if( cam->test > 1 ) {
		cam->test-- ;
		if( cam->test > 30 ) cam->test = 30 ;
		return ;
	}
	TEST_KEY( KEY_UP, up ) ;
	TEST_KEY( KEY_DOWN, down ) ;
	TEST_KEY( KEY_RIGHT, right ) ;
	TEST_KEY( KEY_LEFT, left ) ;
	TEST_KEY( KEY_B1, b1 ) ;
	TEST_KEY( KEY_B3, b3 ) ;
	if( key[0].on & KEY_B2 ) {
		if( key[0].on & KEY_UP ) {
			speed = test_key_time.up * 0.1F ;
			v->look.y += speed ;
		}
		else if( key[0].on & KEY_DOWN ) {
			speed = test_key_time.down * 0.1F ;
			v->look.y -= speed ;
		}
		if( key[0].on & KEY_RIGHT ) {
			speed = test_key_time.right * 0.1F ;
			v->look.x += speed * fsca_cos( v->ang.y ) ;
			v->look.z -= speed * fsca_sin( v->ang.y ) ;
		}
		else if( key[0].on & KEY_LEFT ) {
			speed = test_key_time.left * 0.1F ;
			v->look.x -= speed * fsca_cos( v->ang.y ) ;
			v->look.z += speed * fsca_sin( v->ang.y ) ;
		}
		if( key[0].on & KEY_B1 ) {
			if( !( key[0].on & KEY_B3 ) ) {
				speed = test_key_time.b1 * 0.1F ;
				v->look.x -= speed * fsca_sin( v->ang.y ) ;
				v->look.z -= speed * fsca_cos( v->ang.y ) ;
			}
		}
		else if( key[0].on & KEY_B3 ) {
			speed = test_key_time.b3 * 0.1F ;
			v->look.x += speed * fsca_sin( v->ang.y ) ;
			v->look.z += speed * fsca_cos( v->ang.y ) ;
		}
	}
	else {
		if( key[0].on & KEY_UP ) {
			speed = test_key_time.up * 0.8F ;
			v->ang.x += ( Sint32 )( DEG_F( speed ) ) ;
			ang = v->ang.x & 0xFFFF ;
			if( ang > 0x8000 ) ang -= 0x10000 ;
			if( ang >= DEG( 85 ) ) v->ang.x = DEG( 85 ) ;
		}
		else if( key[0].on & KEY_DOWN ) {
			speed = test_key_time.down * 0.8F ;
			v->ang.x -= ( Sint32 )( DEG_F( speed ) ) ;
			ang = v->ang.x & 0xFFFF ;
			if( ang > 0x8000 ) ang -= 0x10000 ;
			if( v->ang.x <= -DEG( 85 ) ) v->ang.x = -DEG( 85 ) ;
		}
		if( key[0].on & KEY_RIGHT ) {
			speed = test_key_time.right * 0.8F ;
			v->ang.y += ( Sint32 )( DEG_F( speed ) ) ;
		}
		else if( key[0].on & KEY_LEFT ) {
			speed = test_key_time.left * 0.8F ;
			v->ang.y -= ( Sint32 )( DEG_F( speed ) ) ;
		}
		if( key[0].on & KEY_B1 ) {
			if( !( key[0].on & KEY_B3 ) ) {
				speed = test_key_time.b1 * 0.1F ;
				v->ang.dist -= speed ;
				if( v->ang.dist < 0.1F ) v->ang.dist = 0.1F ;
			}
		}
		else if( key[0].on & KEY_B3 ) {
			speed = test_key_time.b3 * 0.1F ;
			v->ang.dist += speed ;
		}
	}
	if( key[1].on & KEY_B2 ) {
		if( key[1].on & KEY_UP ) {
			speed = 0.1F ;
			v->fov -= speed ;
			to->fov -= speed ;
		}
		else if( key[1].on & KEY_DOWN ) {
			speed = 0.1F ;
			v->fov += speed ;
			to->fov += speed ;
		}
		if( key[1].on & KEY_LEFT ) {
			speed = 0.8F ;
			v->roll -= speed ;
			to->roll -= speed ;
		}
		else if( key[1].on & KEY_RIGHT ) {
			speed = 0.8F ;
			v->roll += speed ;
			to->roll += speed ;
		}
		if( key[0].trg & KEY_B2 ) {		/* the first player's B2, though the second's is held */
			v->fov = CAM_FOV ;
			to->fov = CAM_FOV ;
			v->roll = 0.0F ;
			to->roll = 0.0F ;
		}
	}
	else {
		if( key[1].trg & KEY_RIGHT ) {
			cam->kind++ ;
			TEST_KIND_SKIP( CK_SCRIPT, ++ ) ;
			TEST_KIND_SKIP( CK_CLIP, ++ ) ;
			TEST_KIND_SKIP( CK_PATH, ++ ) ;
			if( cam->kind >= CK_MAX ) cam->kind = CK_NONE ;
		}
		else if( key[1].trg & KEY_LEFT ) {
			if( cam->kind == CK_NONE ) cam->kind = CK_MAX ;
			cam->kind-- ;
			TEST_KIND_SKIP( CK_PATH, -- ) ;
			TEST_KIND_SKIP( CK_CLIP, -- ) ;
			TEST_KIND_SKIP( CK_SCRIPT, -- ) ;
		}
		if( cam->kind == CK_PLACE && cam->kind_now != CK_PLACE ) cam->place_time.left = 60 ;
		if( cam->kind == CK_TURN && cam->kind_now != CK_TURN ) {
			cam->turn_to.time = 120 ;
			cam->turn_to.back = !cam->side ;
		}
		if( cam->kind == CK_WIN && cam->kind_now != CK_WIN ) cam->win.time = 120 ;
	}
}

/* takes a value a part of the way to another: div is how small a part, max how far at most. Within
   min of it, it stays */
void ease_to( Float *v, Float goal, Float min, Float div, Float max )
{
	if( 0.0F == div ) return ;
	goal -= *v ;
	if( goal > min ) {
		goal = ( goal - min ) / div ;
		goal = MIN( goal, max ) ;
		goal = MAX( 0.0F, goal ) ;
		*v += goal ;
		return ;
	}
	else if( -min > goal ) {
		min += goal ;
		min /= div ;
		goal = -max ;
		min = MAX( goal, min ) ;
		min = MIN( min, 0.0F ) ;
		min = MIN( min, 0.0F ) ;
		goal = MAX( goal, min ) ;
		*v += goal ;
	}
}

/* takes an angle a part of the way to another, the shorter way round */
void ease_ang( Sint32 *v, Sint32 to, Sint32 min, Sint32 div, Sint32 max )
{
	Sint32 turn ;

	if( div == 0 ) return ;
	turn = ( to - *v ) & 0xFFFF ;
	if( turn == 0 ) return ;
	if( min >= turn || turn >= 0x10000 - min ) return ;
	if( turn <= 0x8000 ) {
		turn = ( turn - min ) / div ;
		turn = MIN( turn, max ) ;
		turn = MAX( 1, turn ) ;
		*v += turn ;
	}
	else {
		turn = ( 0x10000 - min - turn ) / div ;
		turn = MIN( turn, max ) ;
		turn = MAX( 1, turn ) ;
		*v -= turn ;
	}
	*v &= 0xFFFF ;
}

#pragma inline( len_xz )
#pragma inline( len_xyz )
/* the distance between two places, over the floor */
Float len_xz( Float x0, Float z0, Float x1, Float z1 )
{
	Float x, z ;

	x = x1 - x0 ;
	z = z1 - z0 ;
	x = x * x ;
	z = z * z ;
	x += z ;
	return sqrt( x ) ;
}

/* the distance between two places in space */
Float len_xyz( Float x0, Float y0, Float z0, Float x1, Float y1, Float z1 )
{
	VECTOR a, b ;

	a.x = x0 ;
	a.y = y0 ;
	a.z = z0 ;
	b.x = x1 ;
	b.y = y1 ;
	b.z = z1 ;
	return nlLength( &a, &b ) ;
}

/* the clips of a way of coming in, or NULL */
static const APPEAR_CLIP *appear_clip_get( Sint16 chr, Sint16 move )
{
	const APPEAR_CLIP *w ;

	for( w = appear_clip ; w->chr >= 0 ; w++ ) {
		if( chr != w->chr ) continue ;
		if( move != w->move ) continue ;
		break ;
	}
	if( w->chr < 0 || move != w->move || chr != w->chr || ( mode_sel == MODE_TAG && move == MOVE_APPEAR ) ) w = NULL ;
	return w ;
}

/* returns ret if a camera's number is wrong, or it isn't in use */
#define CAM_NO_CK( no, ret ) \
	if( ( no ) < 0 || ( no ) >= CAMERA_MAX ) return ret ; \
	if( work->cam[no].on == 0 ) return ret ;

void camera_reset( void )
{
	CAMERA_WORK *work = &camera_work ;

	if( work->now >= 0 && work->now < CAMERA_MAX ) work->cam[work->now].reset = 1 ;
}

/* starts the first camera on the fight, and shows it */
Sint32 camera_start( void )
{
	CAMERA_WORK *work = &camera_work ;

	camera_work_init( work ) ;
	work->cam[0].on = 1 ;
	work->cam[0].kind = CK_FIGHT ;
	work->cam[0].cut = 1 ;
	work->now = 0 ;
	return 1 ;
}

/* takes a camera that isn't in use: its number, or -1 */
Sint32 camera_open( void )
{
	CAMERA_WORK *work = &camera_work ;
	Sint32 i, no = -1 ;

	for( i = 0 ; i < CAMERA_MAX ; i++ ) {
		if( work->cam[i].on ) continue ;
		camera_init( &work->cam[i], work ) ;
		work->cam[i].on = 1 ;
		no = i ;
		break ;
	}
	if( work->now == -1 ) work->now = no ;
	return no ;
}

/* gives a camera back */
Sint32 camera_close( Sint32 no )
{
	CAMERA_WORK *work = &camera_work ;

	if( no < 0 || no >= CAMERA_MAX ) return -1 ;
	if( work->cam[no].on ) {
		work->cam[no].on = 0 ;
		if( work->now == no ) work->now = -1 ;
	}
	return no ;
}

/* turns the test camera on or off */
Sint32 camera_test_set( Sint32 no, Sint32 on )
{
	CAMERA_WORK *work = &camera_work ;

	CAM_NO_CK( no, 0 ) ;
	if( !work->cam[no].test && on ) {
		test_key_time.up = 0.0F ;
		test_key_time.down = 0.0F ;
		test_key_time.right = 0.0F ;
		test_key_time.left = 0.0F ;
		test_key_time.b1 = 0.0F ;
		test_key_time.b3 = 0.0F ;
	}
	if( on ) work->cam[no].test = 32 ;
	else work->cam[no].test = 0 ;
	return 1 ;
}

Sint32 camera_test_get( Sint32 no )
{
	CAMERA_WORK *work = &camera_work ;

	CAM_NO_CK( no, 0 ) ;
	return work->cam[no].test ;
}

Sint32 unk_0C08655C( void )
{
	return 0 ;
}

/* starts a camera on a kind, with what the kind takes */
Sint32 camera_set( Sint32 no, Sint32 kind, CAM_ARG *arg )
{
	CAMERA_WORK *work = &camera_work ;
	CAMERA *cam ;
	CAM_ARG none ;
	CAM_ARG *a = arg ;

	CAM_NO_CK( no, 0 ) ;
	cam = &work->cam[no] ;
	cam->kind = ( kind >= CK_MAX ) ? CK_NONE : kind ;
	if( a == NULL ) {
		memset( &none, 0, sizeof( none ) ) ;
		none.on = 0 ;
		a = &none ;
	}
	if( a->on ) kind_arg_set[cam->kind]( cam, a ) ;
	if( a->on == 1 ) cam->start = 1 ;
	return 1 ;
}

/* what each kind takes from a CAM_ARG */
static Sint32 none_arg( CAMERA *cam, CAM_ARG *arg )
{
	cam->start = 1 ;
	return 1 ;
}

static Sint32 middle_arg( CAMERA *cam, CAM_ARG *arg )
{
	cam->start = 1 ;
	return 1 ;
}

static Sint32 fight_arg( CAMERA *cam, CAM_ARG *arg )
{
	return 1 ;
}

static Sint32 side_arg( CAMERA *cam, CAM_ARG *arg )
{
	return 1 ;
}

static Sint32 stay_arg( CAMERA *cam, CAM_ARG *arg )
{
	return 1 ;
}

static Sint32 pl_floor_arg( CAMERA *cam, CAM_ARG *arg )
{
	if( arg->flag & CA_PL ) cam->pl = arg->no ;
	return 1 ;
}

static Sint32 pl_head_arg( CAMERA *cam, CAM_ARG *arg )
{
	if( arg->flag & CA_PL ) cam->pl = arg->no ;
	return 1 ;
}

static Sint32 pl_chest_arg( CAMERA *cam, CAM_ARG *arg )
{
	if( arg->flag & CA_PL ) cam->pl = arg->no ;
	return 1 ;
}

static Sint32 pl_up_arg( CAMERA *cam, CAM_ARG *arg )
{
	if( arg->flag & CA_PL ) cam->pl = arg->no ;
	return 1 ;
}

static Sint32 pl_watch_arg( CAMERA *cam, CAM_ARG *arg )
{
	if( arg->flag & CA_PL ) cam->pl = arg->no ;
	return 1 ;
}

static Sint32 place_arg( CAMERA *cam, CAM_ARG *arg )
{
	if( arg->flag & CA_TIME ) cam->place_time.left = arg->no ;
	return 1 ;
}

static Sint32 turn_arg( CAMERA *cam, CAM_ARG *arg )
{
	if( arg->flag & CA_TIME ) cam->turn_to.time = arg->no ;
	if( arg->flag & CA_SIDE ) cam->turn_to.back = arg->arg ;
	if( arg->flag & CA_SPEED ) cam->turn_to.by_ang = arg->arg2 ;
	return 1 ;
}

static Sint32 near_arg( CAMERA *cam, CAM_ARG *arg )
{
	if( arg->flag & CA_TIME ) cam->near_time.time = arg->arg ;
	if( arg->flag & CA_PL ) cam->pl = arg->no ;
}

static Sint32 opp_arg( CAMERA *cam, CAM_ARG *arg )
{
	if( arg->flag & CA_TIME ) cam->opp_time.time = arg->no ;
}

static Sint32 edge_arg( CAMERA *cam, CAM_ARG *arg )
{
}

static Sint32 round_arg( CAMERA *cam, CAM_ARG *arg )
{
	if( arg->flag & CA_PL ) cam->pl = arg->no ;
}

static Sint32 hit_arg( CAMERA *cam, CAM_ARG *arg )
{
}

static Sint32 replay_arg( CAMERA *cam, CAM_ARG *arg )
{
	return 1 ;
}

static Sint32 win_arg( CAMERA *cam, CAM_ARG *arg )
{
	if( arg->flag & CA_TIME ) cam->win.time = arg->no ;
	return 1 ;
}

static Sint32 win_view_arg( CAMERA *cam, CAM_ARG *arg )
{
	if( arg->flag & CA_NO ) cam->win_view.no = arg->no ;
	return 1 ;
}

static Sint32 win_key_arg( CAMERA *cam, CAM_ARG *arg )
{
	return 1 ;
}

static Sint32 loser_arg( CAMERA *cam, CAM_ARG *arg )
{
	if( arg->flag & CA_PL ) cam->pl = arg->no ;
	return 1 ;
}

static Sint32 script_arg( CAMERA *cam, CAM_ARG *arg )
{
	if( arg->flag & CA_PL ) cam->pl = arg->arg ;
	if( arg->flag & CA_NO ) cam->script.pc.op = cam_script[arg->no - 4] ;		/* the numbers begin at 4 */
	if( arg->flag & CA_TIME ) cam->script.left = arg->arg2 ;
	return 1 ;
}

static Sint32 clip_arg( CAMERA *cam, CAM_ARG *arg )
{
	if( arg->flag & CA_PL ) cam->pl = arg->no ;
	if( arg->flag & CA_NO ) {
		if( arg->arg >= 0 ) cam->clip.pc.op = cam_clip.clip.list[arg->arg] ;
	}
	return 1 ;
}

static Sint32 path_arg( CAMERA *cam, CAM_ARG *arg )
{
	CAM_PATH_WORK *w = &cam->path ;
	const CAM_PATH *path ;
	Sint32 frame ;

	if( arg->flag & CA_NO ) path = cam_path[arg->no] ;
	else path = cam_path[0] ;
	if( arg->flag & CA_FRAME ) {
		frame = arg->arg ;
		w->now.pos = &path->pos[frame] ;
		w->now.look = &path->look[frame] ;
		w->now.fov = &path->fov[frame] ;
		w->now.roll = &path->roll[frame] ;
		w->now.time = &path->time[frame] ;
		w->frame = frame ;
		w->time = *w->now.time ;
	}
	if( arg->flag & CA_SPEED ) w->step = arg->arg2 ;
	if( arg->flag & CA_PLACE ) {
		if( arg->place ) {
			w->place.pos.x = arg->place->pos.x ;
			w->place.pos.y = arg->place->pos.y ;
			w->place.pos.z = arg->place->pos.z ;
			w->place.ang = arg->place->ang ;
		}
	}
	return 1 ;
}

/* the kind a camera runs */
Sint32 camera_kind_get( Sint32 no )
{
	CAMERA_WORK *work = &camera_work ;
	CAMERA *cam ;
	Sint32 kind ;

	CAM_NO_CK( no, 0 ) ;
	cam = &work->cam[no] ;
	kind = cam->kind_now ;
	return kind ;
}

/* the kind a camera has been asked to run next */
Sint32 camera_kind_next( Sint32 no )
{
	CAMERA_WORK *work = &camera_work ;
	CAMERA *cam ;
	Sint32 kind ;

	CAM_NO_CK( no, 0 ) ;
	cam = &work->cam[no] ;
	kind = cam->kind ;
	return kind ;
}

/* puts a camera at pos, looking at look; either may be NULL to stay as it is */
Sint32 camera_pos_set( Sint32 no, VECTOR *look, VECTOR *pos )
{
	CAMERA_WORK *work = &camera_work ;
	CAMERA *cam ;
	CAM_VIEW *v ;
	Float x, y, z, d ;

	CAM_NO_CK( no, 0 ) ;
	cam = &work->cam[no] ;
	v = &cam->now ;
	if( look ) {
		v->look.x = look->x ;
		v->look.y = look->y ;
		v->look.z = look->z ;
	}
	if( pos ) {
		v->pos.x = pos->x ;
		v->pos.y = pos->y ;
		v->pos.z = pos->z ;
	}
	v->ang.z = 0 ;
	x = v->pos.x - v->look.x ;
	z = v->look.z - v->pos.z ;
	v->ang.y = fatan2( x, -z ) ;
	d = x * x + z * z ;
	if( 0.0F == d ) d = 1.0F ;
	d = sqrt( d ) ;
	y = v->look.y - v->pos.y ;
	v->ang.x = fatan2( d, y ) ;
	v->ang.x -= 0x4000 ;
	v->ang.x &= 0xFFFF ;
	v->ang.dist = len_xyz( v->look.x, v->look.y, v->look.z, v->pos.x, v->pos.y, v->pos.z ) ;
}

/* shows a camera, or none for -1 */
Sint32 camera_now_set( Sint32 no )
{
	CAMERA_WORK *work = &camera_work ;

	if( no != -1 ) {
		CAM_NO_CK( no, 0 ) ;
	}
	work->now = no ;
	return 1 ;
}

Sint32 camera_no( void )
{
	CAMERA_WORK *work = &camera_work ;

	return work->now ;
}

/* calls func for each camera in use, until it returns 0; 0 if there is none */
Sint32 camera_each( Sint32 ( *func )( Sint32 no, Sint32 arg ), Sint32 arg )
{
	CAMERA_WORK *work ;
	Sint32 i, next, ret ;

	for( work = &camera_work, i = 0, ret = 0 ; i < CAMERA_MAX ; i++ ) {
		if( work->cam[i].on == 0 ) continue ;
		ret = 1 ;
		next = func( i, arg ) ;
		if( next == 0 ) break ;
	}
	return ret ;
}

Sint32 camera_on_ck( Sint32 no )
{
	CAMERA_WORK *work = &camera_work ;

	CAM_NO_CK( no, 0 ) ;
	return 1 ;
}

/* gives the game a camera's view and matrices; or, for CAM_VIEW_FLAT, those of a picture drawn
   over the screen */
Sint32 cam_view_set( Sint32 no )
{
	CAMERA_WORK *work = &camera_work ;
	CAMERA *cam ;
	CAM_VIEW *v ;

	if( no != CAM_VIEW_FLAT ) {
		CAM_NO_CK( no, 0 ) ;
		cam = &work->cam[no] ;
		v = &cam->disp ;
		nlMatrixMode( 3 ) ;
		nlUnitMatrix() ;
		nlTranslate( cam->scroll.x, cam->scroll.y, cam->scroll.z ) ;
		nlScale( cam->scale.x, cam->scale.y, cam->scale.z ) ;
		nlPerspective( ( Sint32 )( DEG_F( v->fov ) + 0.5F ) & 0xFFFF, 4.0F / 3.0F, 0.3F, 300.0F ) ;
		nlMatrixMode( 1 ) ;
		cam_x = v->pos.x ;
		cam_y = v->pos.y ;
		cam_z = v->pos.z ;
		cam_look_x = v->look.x ;
		cam_look_y = v->look.y ;
		cam_look_z = v->look.z ;
		cam_ang_x = v->ang.x ;
		cam_ang_y = v->ang.y ;
		cam_ang_z = ( Sint32 )( DEG_F( v->roll ) ) ;
		cam_fov = v->fov ;
		if( cam->side_set ) cam_side_now = cam->side ;
		cam_kind_now = cam->kind_now ;
		cam_shake_now = cam->shake_kind ;
		mtx_load( &cam->mtx ) ;
		mtx_store( &view_mtx ) ;
	}
	else {
		nlMatrixMode( 3 ) ;
		nlUnitMatrix() ;
		nlPerspective( DEG( 45 ), 4.0F / 3.0F, 0.001F, 300.0F ) ;
		nlMatrixMode( 1 ) ;
		nlUnitMatrix() ;
		mtx_store( &view_mtx ) ;
	}
}

/* shakes a camera */
Sint32 camera_shake_set( Sint32 no, Sint32 kind )
{
	CAMERA_WORK *work = &camera_work ;
	CAMERA *cam ;

	CAM_NO_CK( no, 0 ) ;
	cam = &work->cam[no] ;
	if( kind >= SHAKE_NONE ) kind %= SHAKE_NONE ;
	cam->shake_next = kind ;
	return 1 ;
}

/* the shake it is in, SHAKE_NONE if there is no such camera */
Sint32 camera_shake_get( Sint32 no )
{
	CAMERA_WORK *work = &camera_work ;
	CAMERA *cam ;

	CAM_NO_CK( no, SHAKE_NONE ) ;
	cam = &work->cam[no] ;
	return cam->shake_kind ;
}

/* puts the middle of a camera's picture at a point of the screen, in dots */
Sint32 camera_scroll_set( Sint32 no, CAM_DOT *p )
{
	CAMERA_WORK *work = &camera_work ;
	CAMERA *cam ;
	Sint32 x, y ;

	CAM_NO_CK( no, 0 ) ;
	cam = &work->cam[no] ;
	x = p->x - 320 ;
	y = 240 - p->y ;
	cam->scroll.x = x * ( 1.0F / 320.0F ) ;
	cam->scroll.y = y * ( 1.0F / 240.0F ) ;
	return 1 ;
}

Sint32 camera_scroll_get( Sint32 no, CAM_DOT *p )
{
	CAMERA_WORK *work = &camera_work ;
	CAMERA *cam ;
	Sint32 x, y ;

	CAM_NO_CK( no, 0 ) ;
	cam = &work->cam[no] ;
	x = ( Sint32 )( cam->scroll.x * 320.0F ) ;
	y = ( Sint32 )( 0.0F - cam->scroll.y * 320.0F ) ;
	p->x = x + 320 ;
	p->y = y + 240 ;
	return 1 ;
}

Sint32 camera_scale_set( Sint32 no, Float scale )
{
	CAMERA_WORK *work = &camera_work ;
	CAMERA *cam ;

	CAM_NO_CK( no, 0 ) ;
	cam = &work->cam[no] ;
	cam->scale.x = cam->scale.y = cam->scale.z = scale ;
	return 1 ;
}

Sint32 view_ang_set( void )
{
	view_ang_get() ;
	return 1 ;
}

/* starts a scene, or ends it for -1 */
Sint32 camera_script_set( Sint32 no )
{
	CAMERA_WORK *work = &camera_work ;

	if( no >= 0 ) {
		work->scene = camera_scene[no] ;
		work->scene_time = 0 ;
	}
	else work->scene = NULL ;
	return 1 ;
}

/* where a character's move is seen from, or NULL */
const CAM_PLACE *cam_place_get( Sint32 chr, Sint32 move )
{
	const CAM_PLACE *p ;
	Sint32 found = 0 ;

	if( chr < 0 || chr >= CHR_MAX || move < 0 || move >= MOVE_NONE ) return NULL ;
	for( p = cam_place[chr] ; p->move != MOVE_NONE ; p++ ) {
		if( move != p->move ) continue ;
		found = 1 ;
		break ;
	}
	return found ? p : NULL ;
}

/* how a player lies, to see it from: its own angle, or that of the place its move has */
Sint32 lie_view_ang( PL_INFO *info )
{
	const CAM_PLACE *p ;
	Sint32 ck, move, ang, found = 0 ;
	Float y, z ;
	MATRIX m ;
	VECTOR pos ;

	if( info == NULL ) return 0 ;
	ck = ACT_HIT_CK( info->act ) ;
	if( ck == 0 ) return 0 ;
	move = info->move ;
	for( p = lie_place ; p->move != MOVE_NONE ; p++ ) {
		if( move != p->move ) continue ;
		found = 1 ;
		break ;
	}
	if( found ) {
		nlPushMatrix( NULL ) ;
		nlUnitMatrix() ;
		z = info->z ;
		nlTranslate( info->x, floor_y( info->x, z ), z ) ;
		mtx_rot_y( ( info->ang + 0x4000 ) & 0xFFFF ) ;
		if( info->foot ) nlScale( -1.0F, 1.0F, 1.0F ) ;
		vec_calc( &p->pos, &pos ) ;
		ang = fatan2( info->z - pos.z, pos.x - info->x ) ;
		nlPopMatrix( 1 ) ;
	}
	else if( !hit_kind_back_ck( info->hit_kind ) ) ang = info->ang + 0x8000 ;
	else ang = info->ang ;
	return ang ;
}

/* how many of the last n frames a camera has been moved in */
Sint32 camera_log_num( Sint32 no, Sint32 n )
{
	CAMERA_WORK *work = &camera_work ;
	CAMERA *cam ;
	Uint8 *p, *log ;
	Sint32 i, log_no, num = 0 ;

	CAM_NO_CK( no, 0 ) ;
	cam = &work->cam[no] ;
	log_no = cam->log_no ;
	p = &cam->log[log_no] ;
	log = &cam->log[0] ;
	for( i = n ; i >= 0 ; i--, p-- ) {
		if( *p ) num++ ;
		if( log >= p ) p = &cam->log[CAM_LOG_MAX] ;
	}
	return num ;
}

/* the frames a camera has not been moved for */
Sint32 camera_time( Sint32 no )
{
	CAMERA_WORK *work = &camera_work ;
	CAMERA *cam ;

	CAM_NO_CK( no, 0x7FFF ) ;
	cam = &work->cam[no] ;
	return cam->still ;
}

/* finds a view of a win pose that no wall is in the way of, and where the player looks to face it: the pose's views in
   turn, each in eight ways round the player, until its start, end and middle are all 0.5 or more off the walls */
Sint32 win_view_get( Sint32 pl, Sint32 move, VECTOR *pos )
{
	CAMERA_WORK *work = &camera_work ;
	PL_INFO *info, *opp ;
	const WIN_VIEW_CHR *const *view ;
	const WIN_VIEW *const *p ;
	Sint32 i, no, num, base, from, to, mid, ang, chr, rot, ck, wall_ang, hit ;
	Float ax, az, bx, bz, cx, cz, d, dist ;

	if( pl < 0 ) return 0 ;
	if( pl > 1 ) return 0 ;
	if( pos == NULL ) return 0 ;
	info = &pl_info[pl] ;
	opp = &pl_info[pl ^ 1] ;
	pos->x = opp->x ;
	pos->y = opp->y ;
	pos->z = opp->z ;
	base = ( pl == 0 ) ? view_ang : view_ang + 0x8000 ;
	chr = info->chr ;
	view = &win_view[chr] ;
	if( ( num = ( *view )->num ) <= 0 ) {
		work->win_view_no = -1 ;
		return 0 ;
	}
	if( move >= MOVE_POSE_OWN ) {
		no = move - MOVE_POSE_OWN ;
		no += WIN_VIEW_ALL ;
	}
	else no = move - MOVE_POSE ;
	if( num <= no || no < 0 ) {
		work->win_view_no = -1 ;
		return 0 ;
	}
	num = ( *view )->list[no]->num ;
	if( num <= 0 ) {
		work->win_view_no = -1 ;
		return 0 ;
	}
	p = ( *view )->list[no]->view ;
	for( i = num ; i > 0 ; i--, p++ ) {
		hit = 0 ;
		from = ( *p )->from.y ;
		from += base ;
		to = ( *p )->to.y ;
		to += base ;
		mid = to - from ;
		mid += 0x8000 ;
		mid &= 0xFFFF ;
		mid -= 0x8000 ;
		mid /= 2 ;
		mid += from ;
		for( ang = 0 ; ang < 0x10000 ; ang += DEG( 45 ) ) {
			rot = from + ang ;
			ax = ( *p )->from.dist * fsca_cos( rot ) ;
			az = ( *p )->from.dist * fsca_sin( rot ) ;
			ax = info->x + ax ;
			az = info->z - az ;
			rot = to + ang ;
			bx = ( *p )->to.dist * fsca_cos( rot ) ;
			bz = ( *p )->to.dist * fsca_sin( rot ) ;
			bx = info->x + bx ;
			bz = info->z - bz ;
			d = ( ( *p )->from.dist + ( *p )->to.dist ) * 0.5F ;
			rot = mid + ang ;
			cx = d * fsca_cos( rot ) ;
			cz = d * fsca_sin( rot ) ;
			cx = info->x + cx ;
			cz = info->z - cz ;
			ck = wall_near_xz( &wall_ang, &dist, ax, az ) ;
			if( ck < HIT_WALL ) {
				hit = 1 ;
				break ;
			}
			if( 0.5F > dist ) continue ;
			wall_near_xz( &wall_ang, &dist, bx, bz ) ;
			if( 0.5F > dist ) continue ;
			wall_near_xz( &wall_ang, &dist, cx, cz ) ;
			if( 0.5F > dist ) continue ;
			hit = 1 ;
			break ;
		}
		if( hit ) break ;
	}
	if( i <= 0 || !hit ) {
		work->win_view_no = -1 ;
		return 0 ;
	}
	work->win_view_no = num - i ;
	rot = base + ang ;
	pos->x = info->x + fsca_cos( rot ) * 10.0F ;
	pos->y = opp->y ;
	pos->z = info->z - fsca_sin( rot ) * 10.0F ;
	return 1 ;
}

/* the value at t of the curve through the four (Lagrange's) */
Float curve_val( CURVE_VAL *p )
{
	Float v[4], t[4], x, a, b, *q, *ti, *tj, *now ;
	Sint32 i, j ;

	q = t ;
	*q++ = 0.0F ;
	*q++ = p->t1 ;
	*q++ = p->t2 ;
	*q++ = 1.0F ;
	q = v ;
	*q++ = p->v[0] ;
	*q++ = p->v[1] ;
	*q++ = p->v[2] ;
	*q++ = p->v[3] ;
	x = 0.0F ;
	now = &p->t ;
	for( i = 0, q = v, ti = t ; i <= 3 ; i++, q++, ti++ ) {
		b = 1.0F ;
		a = 1.0F ;
		for( j = 0, tj = t ; j <= 3 ; j++, tj++ ) {
			if( i == j ) continue ;
			b *= *now - *tj ;
			a *= *ti - *tj ;
		}
		b *= *q ;
		if( 0.0F != a ) x += b / a ;
	}
	return x ;
}

void curve_val_draw( CURVE_GRAPH *p )
{
	Float a, b ;
	Sint32 i ;

	if( p->func == NULL ) return ;
	a = b = p->val.v[0] ;
	if( p->div == 0 ) p->div = 1 ;
	for( i = 1 ; i < p->div ; i++ ) {
		p->val.t = ( Float )i / ( Float )p->div ;
		b = curve_val( &p->val ) ;
		p->func( &a, &b, p->arg ) ;
		a = b ;
	}
	b = p->val.v[3] ;
	p->func( &a, &b, p->arg ) ;
}

void curve_pos( CURVE_POS *p )
{
	CURVE_VAL c ;
	Float *a, *b, *cc, *d, *now ;
	Sint32 i ;

	c.t1 = p->t1 ;
	c.t2 = p->t2 ;
	c.t = p->t ;
	a = &p->p0.x ;
	b = &p->p1.x ;
	cc = &p->p2.x ;
	d = &p->p3.x ;
	now = &p->now.x ;
	for( i = 0 ; i < 3 ; i++ ) {
		c.v[0] = *a ;
		c.v[1] = *b ;
		c.v[2] = *cc ;
		c.v[3] = *d ;
		*now = curve_val( &c ) ;
		a++ ;
		b++ ;
		cc++ ;
		d++ ;
		now++ ;
	}
}

void curve_draw( CURVE_LINE *p )
{
	VECTOR b, a ;
	Sint32 i ;

	if( p->func == NULL ) return ;
	b.x = p->pos.p0.x ;
	b.y = p->pos.p0.y ;
	b.z = p->pos.p0.z ;
	a.x = b.x ;
	a.y = b.y ;
	a.z = b.z ;
	if( p->div == 0 ) p->div = 1 ;
	for( i = 1 ; i < p->div ; i++ ) {
		p->pos.t = ( Float )i / ( Float )p->div ;
		curve_pos( &p->pos ) ;
		b.x = p->pos.now.x ;
		b.y = p->pos.now.y ;
		b.z = p->pos.now.z ;
		p->func( &a, &b, p->arg ) ;
		a.x = b.x ;
		a.y = b.y ;
		a.z = b.z ;
	}
	b.x = p->pos.p3.x ;
	b.y = p->pos.p3.y ;
	b.z = p->pos.p3.z ;
	p->func( &a, &b, p->arg ) ;
}

#pragma inline( bezier )
static Float bezier( Float *t, Float *a, Float *d, Float *c, Float *b )
{
	Float t1, t2, t3, x ;

	if( 0 ) *b = *b + *d ;	/* forced */
	t1 = *t ;
	t2 = t1 * t1 ;
	t3 = t2 * t1 ;
	x = ( t2 * 3.0F - t1 * 3.0F - t3 + 1.0F ) * *a ;
	x += ( t1 * 3.0F + t3 * 3.0F - t2 * 6.0F ) * *b ;
	x += ( t2 * 3.0F - t3 * 3.0F ) * *c ;
	x += t3 * *d ;
	return x ;
}

Float bezier_val( BEZIER_VAL *p )
{
	return bezier( &p->t, &p->v[0], &p->v[3], &p->v[2], &p->v[1] ) ;
}

void bezier_val_draw( BEZIER_GRAPH *p )
{
	Float a, b ;
	Sint32 i ;

	if( p->func == NULL ) return ;
	a = b = p->val.v[0] ;
	if( p->div == 0 ) p->div = 1 ;
	for( i = 1 ; i < p->div ; i++ ) {
		p->val.t = ( Float )i / ( Float )p->div ;
		b = bezier_val( &p->val ) ;
		p->func( &a, &b, p->arg ) ;
		a = b ;
	}
	b = p->val.v[3] ;
	p->func( &a, &b, p->arg ) ;
}

void bezier_pos( BEZIER_POS *p )
{
	BEZIER_VAL c ;
	Float *a, *b, *cc, *d, *now ;
	Sint32 i ;

	c.t = p->t ;
	a = &p->p0.x ;
	b = &p->p1.x ;
	cc = &p->p2.x ;
	d = &p->p3.x ;
	now = &p->now.x ;
	for( i = 3 ; i > 0 ; i--, a++, b++, cc++, d++, now++ ) {
		c.v[0] = *a ;
		c.v[1] = *b ;
		c.v[2] = *cc ;
		c.v[3] = *d ;
		*now = bezier_val( &c ) ;
	}
}

void bezier_draw( BEZIER_LINE *p )
{
	VECTOR b, a ;
	Sint32 i ;

	if( p->func == NULL ) return ;
	b.x = p->pos.p0.x ;
	b.y = p->pos.p0.y ;
	b.z = p->pos.p0.z ;
	a.x = b.x ;
	a.y = b.y ;
	a.z = b.z ;
	if( p->div == 0 ) p->div = 1 ;
	for( i = 1 ; i < p->div ; i++ ) {
		p->pos.t = ( Float )i / ( Float )p->div ;
		bezier_pos( &p->pos ) ;
		b.x = p->pos.now.x ;
		b.y = p->pos.now.y ;
		b.z = p->pos.now.z ;
		p->func( &a, &b, p->arg ) ;
		a.x = b.x ;
		a.y = b.y ;
		a.z = b.z ;
	}
	b.x = p->pos.p3.x ;
	b.y = p->pos.p3.y ;
	b.z = p->pos.p3.z ;
	p->func( &a, &b, p->arg ) ;
}

Float line_pos( VECTOR *dir, VECTOR *pos, VECTOR *p )
{
	Float l, m, n, x0, y0, z0, x, y, z, a, t ;
	VECTOR now ;

	l = dir->x ;
	x0 = pos->x ;
	m = dir->y ;
	y0 = pos->y ;
	n = dir->z ;
	z0 = pos->z ;
	x = p->x ;
	y = p->y ;
	z = p->z ;
	a = l * l + m * m + n * n ;
	if( a <= 0.0F ) return -1.0F ;
	x = ( x - x0 ) * l ;
	y = ( y - y0 ) * m ;
	z = ( z - z0 ) * n ;
	t = ( x + y + z ) / a ;
	now.x = x0 + t * l ;
	now.y = y0 + t * m ;
	now.z = z0 + t * n ;
	return nlLength( &now, p ) ;
}

/* how far two lines are from each other: the nearest point of each, then the distance between them */
Float line_cross( VECTOR *dir, VECTOR *pos, VECTOR *line, VECTOR *start )
{
	Float l1, m1, n1, x1, y1, z1, l2, m2, n2, x2, y2, z2, x, y, z, a, b, c, t ;
	VECTOR p1, p2 ;

	l1 = dir->x ;
	l2 = line->x ;
	m1 = dir->y ;
	m2 = line->y ;
	n1 = dir->z ;
	n2 = line->z ;
	x1 = pos->x ;
	x2 = start->x ;
	y1 = pos->y ;
	y2 = start->y ;
	z1 = pos->z ;
	z2 = start->z ;
	x = ( ( m1 * m2 + n1 * n2 ) * l2 - ( m2 * m2 + n2 * n2 ) * l1 ) * ( x1 - x2 ) ;
	y = ( ( l1 * l2 + n1 * n2 ) * m2 - ( l2 * l2 + n2 * n2 ) * m1 ) * ( y1 - y2 ) ;
	z = ( ( l1 * l2 + m1 * m2 ) * n2 - ( l2 * l2 + m2 * m2 ) * n1 ) * ( z1 - z2 ) ;
	a = m1 * l2 - l1 * m2 ;
	a *= a ;
	b = n1 * l2 - l1 * n2 ;
	b *= b ;
	c = n1 * m2 - m1 * n2 ;
	c *= c ;
	if( 0.0F == a + b + c ) return -1.0F ;
	t = ( x + y + z ) / ( a + b + c ) ;
	p1.x = pos->x + t * dir->x ;
	p1.y = pos->y + t * dir->y ;
	p1.z = pos->z + t * dir->z ;
	x = ( ( m1 * m2 + n1 * n2 ) * l1 - ( m1 * m1 + n1 * n1 ) * l2 ) * ( x2 - x1 ) ;
	y = ( ( l1 * l2 + n1 * n2 ) * m1 - ( l1 * l1 + n1 * n1 ) * m2 ) * ( y2 - y1 ) ;
	z = ( ( l1 * l2 + m1 * m2 ) * n1 - ( l1 * l1 + m1 * m1 ) * n2 ) * ( z2 - z1 ) ;
	a = l1 * m2 - m1 * l2 ;
	a *= a ;
	b = l1 * n2 - n1 * l2 ;
	b *= b ;
	c = m1 * n2 - n1 * m2 ;
	c *= c ;
	if( 0.0F == a + b + c ) return -1.0F ;
	t = ( x + y + z ) / ( a + b + c ) ;
	p2.x = start->x + t * line->x ;
	p2.y = start->y + t * line->y ;
	p2.z = start->z + t * line->z ;
	return nlLength( &p1, &p2 ) ;
}

Sint32 line_ck( POINT_XZ *a, POINT_XZ *b, const POINT_XZ *c, const POINT_XZ *d )
{
	Float ax, az, bx, cx, cz, dx, dz, det, abx, abz, cdx, cdz, t, x, x0, x1, x2, x3 ;
	Sint32 ret = 0 ;

	ax = a->x ;
	abx = ( bx = b->x ) - ax ;
	az = a->z ;
	abz = b->z - az ;
	dz = d->z ;
	cx = c->x ;
	dx = d->x ;
	cdx = dx - cx ;
	cz = c->z ;
	cdz = dz - cz ;
	det = abz * cdx - abx * cdz ;
	if( 0.0F == det ) return 0 ;
	t = ( ( cz - az ) * abx + abz * ( ax - cx ) ) / det ;
	x = cx + t * cdx ;
	x0 = MIN( bx, ax ) ;
	x1 = MAX( ax, bx ) ;
	x2 = MIN( dx, cx ) ;
	x3 = MAX( cx, dx ) ;
	if( x0 <= x && x <= x1 && x2 <= x && x <= x3 ) ret = 1 ;
	return ret ;
}

/* 1 if none of a stage's lines is between a and b */
Sint32 stg_line_ck( POINT_XZ *a, POINT_XZ *b, Sint32 stg )
{
	const FLOOR_LINE_TBL *tbl = &stg_line[stg] ;
	const FLOOR_LINE *p ;
	Sint32 i, ret = 1 ;

	if( tbl->num > 0 ) {
		for( p = tbl->line, i = tbl->num ; i > 0 ; i--, p++ ) {
			DPRINT( "%2d : ", i ) ;
			if( tbl->part_ck ) {
				if( p->part != stg_part ) {
					DPRINT( "-\n" ) ;
					continue ;
				}
			}
			if( line_ck( a, b, &p->a, &p->b ) ) {
				DPRINT( "checked !!\n" ) ;
				ret = 0 ;
				break ;
			}
			DPRINT( "checking\n" ) ;
		}
		DPRINT( "\n" ) ;
	}
	return ret ;
}

/* draws a stage's lines at three heights */
Sint32 stg_line_draw( Sint32 stg )
{
	const FLOOR_LINE_TBL *tbl = &stg_line[stg] ;
	const FLOOR_LINE *p ;
	VECTOR a, b ;
	Sint32 i ;

	if( tbl->num > 0 ) {
		for( p = tbl->line, i = tbl->num ; i > 0 ; i--, p++ ) {
			if( tbl->part_ck ) {
				if( p->part != stg_part ) continue ;
			}
			a.x = p->a.x ;
			a.z = p->a.z ;
			b.x = p->b.x ;
			b.z = p->b.z ;
			a.y = 1.0F ;
			b.y = 1.0F ;
			nlSingleLine( &a, &b, 0xFFCFCFFF ) ;
			a.y = 3.0F ;
			b.y = 3.0F ;
			nlSingleLine( &a, &b, 0xFFCFCFFF ) ;
			a.y = 5.0F ;
			b.y = 5.0F ;
			nlSingleLine( &a, &b, 0xFFCFCFFF ) ;
		}
	}
	return 1 ;
}

Sint32 checker_disp( void )
{
	nlLocate( 5, 35 ) ;
	nlPrintf( "checker...\n" ) ;
	return 1 ;
}
