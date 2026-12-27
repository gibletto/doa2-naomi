/* The lights: the one each fighter is drawn in, the light and the four lights of a storyboard's scene, which
   its instructions set and move, and the lights a fighter shines in as it is shown before a match and in the
   winner's pose. And the developers' two editors of them. */
#include "types.h"
#include "player.h"
#include "nlspr.h"

extern NLSPR edit_back ;		/* the board under the editors' numbers: the first of the work */

#include "light.h"
#include "lightedit.h"
#include "sega.h"
#include "matrix.h"
#include "stg.h"
#include "hitmap.h"
#include "partner.h"
#include "view.h"
#include "gamenow.h"
#include "continue.h"
#include "key.h"
#include "fight.h"
#include "camera.h"
#include "judge.h"
#include "plwork.h"
#include "screen.h"
#include "stgnow.h"
#include "winpose.h"
#include "angle.h"
#include "select.h"

#define SCENE_SHINE		102		/* the scene whose fighter has its own light, or shines */
#define TEX_BACK		0x1A1

#define FADE_TIME		20		/* the frames the lights take to go back, */
#define FADE_START		27		/* after the seven in which the shine's lights go out */

/* the moves a fighter shines in: poses 1 to 5, and 6 on */
#define SHINE_MOVE		167
#define SHINE_MOVE_END	171
#define SHINE_MOVE2		210
#define SHINE_MOVE2_END	216

/* a list of lines: how many, their colour, the points, and a zero */
#define LINE_WORDS	( 2 + ( CIRCLE + 1 ) * 3 + 1 )

/* a circle's points, and the zero that ends its list. Uses p and i. */
#define CIRCLE_SET( list ) \
	p = &list[2] ; \
	for( i = CIRCLE ; i >= 0 ; i -- ) { \
		p->f = fsca_sin( ( Sint32 )( i * RAD( PI * 2.0f / CIRCLE ) ) ) ; \
		p ++ ; \
		p->f = 0.0f ; \
		p ++ ; \
		p->f = fsca_cos( ( Sint32 )( i * RAD( PI * 2.0f / CIRCLE ) ) ) ; \
		p ++ ; \
	} \
	p->i = 0

#define MOVE_STEP	0.1f

NLSPR edit_back ;
NML_CMD nml_cmd ;				/* what the scene's light does, */
MLT_CMD mlt_cmd[ML_PL] ;		/* and its models' four */
NML_LIGHT scene_light ;
SPOT_LIGHT ml_light[ML_FADE + PL_MAX] ;
NML_LIGHT pl_light[PL_MAX + 1] ;			/* the players', and the partner's */
Sint8 mlt_menu ;				/* the editor's light, 0 to pick one */
Sint8 mlt_menu_no ;
Sint8 nml_menu ;
Sint8 nml_menu_no ;
Uint8 light_end_old ;			/* win_pose, intro_pl and fight_stat last frame */
Uint8 light_intro_old ;
Uint8 light_step_old ;
Uint8 light_chr_old[PL_MAX] ;
Uint16 light_fade ;				/* frames until the lights are back */
Uint8 light_move_old ;			/* scene_fight last frame */
Float unk_0C2438E8 ;			/* cleared, never used */

/* a light's direction, from its two angles */
#define LIGHT_VEC( v, rx, ry ) \
	( v ).x = nlSin( ry ) * nlCos( rx ) ; \
	( v ).y = nlSin( rx ) ; \
	( v ).z = nlCos( ry ) * nlCos( rx )

/* draw in a light, from the heading given */
#define LIGHT_PUT( v, l, ry ) \
	fade_color_set( ( l )->r, ( l )->g, ( l )->b ) ; \
	nlObjPutSetGlobalAmbience( ( l )->ambient ) ; \
	LIGHT_VEC( v, ( l )->rx, ry ) ; \
	stg_light_set( &( v ) )

/* the lights a fighter shines in. Uses i. */
#define SHINE_SET( p, l ) \
	for( i = 0 ; i < SHINE_MAX ; i ++ ) { \
		l->ambient[COL_A] = 0.0f ; \
		l->ambient[COL_R] = p->gray ; \
		l->ambient[COL_G] = p->gray ; \
		l->ambient[COL_B] = p->gray ; \
		l->color[COL_A] = 0.0f ; \
		l->color[COL_R] = p->r ; \
		l->color[COL_G] = p->g ; \
		l->color[COL_B] = p->b ; \
		l->rx = p->rx ; \
		l->ry = p->ry + cam_ang_y ; \
		l->kind = ML_DIR ; \
		l ++ ; \
		p ++ ; \
	} \
	ml_light[2].kind = ML_OFF ; \
	ml_light[3].kind = ML_OFF

static void scene_draw( void ) ;
static void nml_move( void ) ;
static void mlt_move( void ) ;
static void scene_shine( void ) ;
static void nml_edit_scene( void ) ;
static void mlt_edit_pos( Sint32 no ) ;
static void mlt_edit_dir( Sint32 no ) ;
static void pos_draw( Sint32 no ) ;
static void ml_put( Sint32 no ) ;
static void chr_light_turn( Sint32 pl ) ;
static void nml_edit_chr( Sint32 pl ) ;
static void ml_fade( void ) ;
static void ml_fade_set( void ) ;
static void shine_ck( void ) ;
static void shine_move( Sint32 pl ) ;
static void shine_intro( Sint32 pl ) ;

#pragma inline( light_reset )
#pragma inline( light_chr_set )
#pragma inline( light_conte_end )
#pragma inline( light_edit_back )

void light_init( void )
{
	light_intro_old = 0 ;
	light_end_old = 0 ;
	light_step_old = FS_LOAD ;
	light_chr_old[0] = pl_info[0].chr ;
	light_chr_old[1] = pl_info[1].chr ;
	light_reset() ;

	edit_back.tex = TEX_BACK ;
	edit_back.z = 0.1f ;
	edit_back.u0 = 0.0f ;
	edit_back.v0 = 0.0f ;
	edit_back.u1 = 1.0f ;
	edit_back.v1 = 1.0f ;
	edit_back.ang = 0 ;
	edit_back.alpha = 0.5f ;
	edit_back.trans = NLSPR_TRNSL ;
	edit_back.attr = 0 ;
}

void light_main( void )
{
	if( light_step_old != FS_START && fight_stat == FS_START ) {
		light_conte_end() ;
		light_chr_set() ;
	}
	if( scene_fight && !light_move_old ) {
		Sint32 scene = scene_old ;

		if( scene == SCENE_WARP || scene == SCENE_WARP2 ) ;	/* after these two the lights change at once */
		else {
			light_fade = FADE_START ;
			ml_fade_set() ;
			mlt_on = 1 ;
		}
	}
	if( !intro_pl && light_intro_old && game_mode != MODE_TAG ) {
		if( shine_chr[pl_info[main_pl].chr] ) {
			light_fade = FADE_START ;
			ml_fade_set() ;
			mlt_on = 1 ;
		}
	}
	if( light_chr_old[0] != pl_info[0].chr || light_chr_old[1] != pl_info[1].chr ) light_chr_set() ;
	if( game_mode != MODE_TAG ) shine_ck() ;
	scene_draw() ;

	light_end_old = win_pose ;
	light_intro_old = intro_pl ;
	light_step_old = fight_stat ;
	light_chr_old[0] = pl_info[0].chr ;
	light_chr_old[1] = pl_info[1].chr ;
	light_move_old = scene_fight ;
}

/* move a scene's lights and the ones that go back, and set those of the fighters' models */
static void scene_draw( void )
{
	if( conte_on ) {
		if( !game_hold ) {
			nml_move() ;
			mlt_move() ;
		}
		scene_light_put() ;
		scene_shine() ;
	}
	if( game_hold ) ;		/* they wait */
	else if( light_fade ) {
		chr_light_turn( 0 ) ;
		chr_light_turn( 1 ) ;
		ml_fade() ;
		light_fade -- ;
		if( light_fade == FADE_TIME ) {
			light_conte_init() ;
			light_chr_set() ;
		}
		if( light_fade == 0 ) {
			light_conte_init() ;
			light_chr_set() ;
		}
	}
	if( mlt_on == 1 ) ml_light_set( 0 ) ;
	else ml_light_end( 0 ) ;
}

void scene_light_put( void )
{
	NML_LIGHT *l = &scene_light ;
	VECTOR v ;

	LIGHT_PUT( v, l, l->ry ) ;
}

/* what the instruction has the scene's light do */
static void nml_move( void )
{
	NML_CMD *c = &nml_cmd ;
	NML_LIGHT *l = &scene_light ;

	switch( c->cmd ) {
	case NML_SET:
		l->ambient = c->to.ambient ;
		l->r = c->to.r ;
		l->g = c->to.g ;
		l->b = c->to.b ;
		l->rx = c->to.rx ;
		l->ry = c->to.ry ;
		c->cmd = NML_STAY ;
		c->time = 0 ;
		break ;
	case NML_MOVE:
		l->ambient += ( c->to.ambient - l->ambient ) / c->time ;
		l->r += ( c->to.r - l->r ) / c->time ;
		l->g += ( c->to.g - l->g ) / c->time ;
		l->b += ( c->to.b - l->b ) / c->time ;
		l->rx += ( c->to.rx - l->rx ) / c->time ;
		l->ry += ( c->to.ry - l->ry ) / c->time ;
		c->time -- ;
		if( c->time == 0 ) c->cmd = NML_STAY ;
		break ;
	case NML_STAY:
		c->time = 0 ;
		break ;
	default:
		nlLocate( 30, 31 ) ;
		nlPrintf( "CONTE NML LIGHT COMMAND ERROR!\n" ) ;
		break ;
	}
}

/* and its models' */
static void mlt_move( void )
{
	MLT_CMD *c ;
	SPOT_LIGHT *l ;
	Sint32 i ;

	for( i = 0 ; i < ML_PL ; i ++ ) {
		c = &mlt_cmd[i] ;
		l = &ml_light[i] ;
		switch( c->cmd ) {
		case MLT_SET:
			l->pos.x = c->pos.x ;
			l->pos.y = c->pos.y ;
			l->pos.z = c->pos.z ;
			l->ambient[COL_A] = c->ambient[COL_A] ;
			l->ambient[COL_R] = c->ambient[COL_R] ;
			l->ambient[COL_G] = c->ambient[COL_G] ;
			l->ambient[COL_B] = c->ambient[COL_B] ;
			l->color[COL_A] = c->color[COL_A] ;
			l->color[COL_R] = c->color[COL_R] ;
			l->color[COL_G] = c->color[COL_G] ;
			l->color[COL_B] = c->color[COL_B] ;
			l->rx = c->rx ;
			l->ry = c->ry ;
			if( c->no > MLT_DIR_LAST ) l->kind = ML_POS ;
			else l->kind = ML_DIR ;
			c->cmd = MLT_STAY ;
			c->time = 0 ;
			break ;
		case MLT_MOVE:
			l->pos.x += ( c->pos.x - l->pos.x ) / c->time ;
			l->pos.y += ( c->pos.y - l->pos.y ) / c->time ;
			l->pos.z += ( c->pos.z - l->pos.z ) / c->time ;
			l->ambient[COL_A] += ( c->ambient[COL_A] - l->ambient[COL_A] ) / c->time ;
			l->ambient[COL_R] += ( c->ambient[COL_R] - l->ambient[COL_R] ) / c->time ;
			l->ambient[COL_G] += ( c->ambient[COL_G] - l->ambient[COL_G] ) / c->time ;
			l->ambient[COL_B] += ( c->ambient[COL_B] - l->ambient[COL_B] ) / c->time ;
			l->color[COL_A] += ( c->color[COL_A] - l->color[COL_A] ) / c->time ;
			l->color[COL_R] += ( c->color[COL_R] - l->color[COL_R] ) / c->time ;
			l->color[COL_G] += ( c->color[COL_G] - l->color[COL_G] ) / c->time ;
			l->color[COL_B] += ( c->color[COL_B] - l->color[COL_B] ) / c->time ;
			l->rx += ( c->rx - l->rx ) / c->time ;
			l->ry += ( c->ry - l->ry ) / c->time ;
			if( c->no > MLT_DIR_LAST ) l->kind = ML_POS ;
			else l->kind = ML_DIR ;
			c->time -- ;
			if( c->time == 0 ) c->cmd = MLT_STAY ;
			break ;
		case MLT_OFF:
			c->time = 0 ;
			l->kind = ML_OFF ;
			break ;
		case MLT_STAY:
			c->time = 0 ;
			break ;
		default:
			nlLocate( 30, 30 ) ;
			nlPrintf( "CONTE MLT LIGHT COMMAND ERROR!\n" ) ;
			break ;
		}
	}
}

/* in one scene the fighter has its own light, or shines by its move */
static void scene_shine( void )
{
	PL_INFO *pl ;
	SHINE_LIGHT *p ;
	NML_LIGHT *l ;
	SPOT_LIGHT *ml ;
	Sint32 i ;
	Uint16 no ;
	VECTOR v ;

	if( scene_now != SCENE_SHINE ) return ;
	pl = &pl_info[0] ;
	if( !shine_chr[pl->chr] ) {
		scene_light = chr_light_tbl[pl->chr] ;
		l = &scene_light ;
		LIGHT_PUT( v, l, cam_ang_y ) ;
		mlt_on = 0 ;
	}
	else {
		if( pl->move >= SHINE_MOVE && pl->move <= SHINE_MOVE_END ) no = ( pl->move - ( SHINE_MOVE - 1 ) ) * SHINE_MAX ;
		else if( pl->move >= SHINE_MOVE2 && pl->move <= SHINE_MOVE2_END ) no = ( pl->move - ( SHINE_MOVE2 - 6 ) ) * SHINE_MAX ;
		else return ;
		mlt_on = 1 ;
		ml = ml_light ;
		p = shine_pose_tbl[pl_info[0].chr] ;
		p += no ;
		SHINE_SET( p, ml ) ;
	}
}

void light_conte_init( void )
{
	mlt_on = 0 ;
	nml_cmd = nml_cmd_tbl[0] ;
	mlt_cmd[0] = mlt_cmd_tbl[0] ;
	mlt_cmd[1] = mlt_cmd_tbl[1] ;
	mlt_cmd[2] = mlt_cmd_tbl[2] ;
	mlt_cmd[3] = mlt_cmd_tbl[3] ;
	nml_move() ;
	mlt_move() ;
	ml_light[2].kind = ML_OFF ;
	ml_light[3].kind = ML_OFF ;
	mlt_menu = 0 ;
	mlt_menu_no = 0 ;
}

void light_conte_end( void )
{
	if( !scene_fight ) mlt_on = 0 ;
	mlt_menu = 0 ;
	mlt_menu_no = 0 ;
}

void light_nml_set( Sint32 no )
{
	nml_cmd = nml_cmd_tbl[no] ;
	mlt_on = 0 ;
}

void light_mlt_set( Sint32 no )
{
	mlt_cmd[mlt_slot[mlt_cmd_tbl[no].no]] = mlt_cmd_tbl[no] ;
	mlt_on = 1 ;
}

/* the items of the editor of a scene's lights */
enum {
	MLT_SWITCH, MLT_NML, MLT_LIGHT1, MLT_LIGHT2, MLT_LIGHT3, MLT_LIGHT4, MLT_EXIT
};

#define KEY_OK		1
#define KEY_BACK	-1

/* off, a direction, a place, by button 3 */
#define KIND_NEXT( no ) \
	if( key[0].trg & KEY_B3 ) { \
		if( ml_light[no].kind == ML_OFF ) ml_light[no].kind = ML_DIR ; \
		else if( ml_light[no].kind == ML_DIR ) ml_light[no].kind = ML_POS ; \
		else ml_light[no].kind = ML_OFF ; \
	}

#define KIND_PRINT( no, name ) \
	if( ml_light[no].kind == ML_OFF ) nlPrintf( name " (NULL)\n" ) ; \
	else if( ml_light[no].kind == ML_DIR ) nlPrintf( name " (DIR )\n" ) ; \
	else nlPrintf( name " (POS )\n" )

#define MLT_EDIT( no ) \
	if( ml_light[no].kind == ML_DIR ) mlt_edit_dir( no ) ; \
	else if( ml_light[no].kind == ML_POS ) mlt_edit_pos( no ) ; \
	else { \
		light_edit_back() ; \
		nlLocate( 60, 38 ) ; \
		nlPrintf( "NULL LIGHT!" ) ; \
	}

Sint32 light_mlt_edit( void )
{
	Sint8 in ;

	in = 0 ;
	if( key[0].trg & KEY_B1 ) in = KEY_OK ;
	if( key[0].trg & KEY_B2 ) in = KEY_BACK ;
	nlLocate( 8, 7 ) ;
	if( mlt_menu == 0 ) {
		if( mlt_menu_no == MLT_SWITCH ) {
			if( in == KEY_OK ) {
				if( mlt_on == 0 ) mlt_on = 1 ;
				else mlt_on = 0 ;
			}
		}
		else if( mlt_menu_no == MLT_NML ) {
			if( in == KEY_OK ) mlt_menu = MLT_NML ;
		}
		else if( mlt_menu_no == MLT_LIGHT1 ) {
			if( in == KEY_OK ) mlt_menu = MLT_LIGHT1 ;
			KIND_NEXT( 0 )
		}
		else if( mlt_menu_no == MLT_LIGHT2 ) {
			if( in == KEY_OK ) mlt_menu = MLT_LIGHT2 ;
			KIND_NEXT( 1 )
		}
		else if( mlt_menu_no == MLT_LIGHT3 ) {
			if( in == KEY_OK ) mlt_menu = MLT_LIGHT3 ;
			KIND_NEXT( 2 )
		}
		else if( mlt_menu_no == MLT_LIGHT4 ) {
			if( in == KEY_OK ) mlt_menu = MLT_LIGHT4 ;
			KIND_NEXT( 3 )
		}
		else if( mlt_menu_no == MLT_EXIT ) {
			if( in == KEY_OK ) return 0 ;
		}
		else {
			nlLocate( 30, 30 ) ;
			nlPrintf( "MLT_LIGHT ERROR!!\n" ) ;
		}
		nlPrintf( "- MLT LIGHT -\n" ) ;
		if( mlt_on == 1 ) nlPrintf( "SW   ON \n" ) ;
		else nlPrintf( "SW   OFF\n" ) ;
		nlPrintf( "NML_LIGHT\n" ) ;
		KIND_PRINT( 0, "LIGHT1" ) ;
		KIND_PRINT( 1, "LIGHT2" ) ;
		KIND_PRINT( 2, "LIGHT3" ) ;
		KIND_PRINT( 3, "LIGHT4" ) ;
		nlPrintf( "EXIT  \n" ) ;
		if( in == KEY_BACK ) return 0 ;
		if( key[0].trg & KEY_DOWN ) {
			mlt_menu_no ++ ;
			if( mlt_menu_no > MLT_EXIT ) mlt_menu_no = MLT_SWITCH ;
		}
		if( key[0].trg & KEY_UP ) {
			mlt_menu_no -- ;
			if( mlt_menu_no < MLT_SWITCH ) mlt_menu_no = MLT_EXIT ;
		}
		nlLocate( 5, mlt_menu_no + 8 ) ;
		nlPrintf( "-> " ) ;
		nlLocate( 5, 17 ) ;
	}
	else if( mlt_menu == MLT_NML ) {
		nlPrintf( "NML LIGHT EDIT!!\n" ) ;
		nml_edit_scene() ;
		if( in == KEY_OK ) return 0 ;
		if( in == KEY_BACK ) mlt_menu = 0 ;
	}
	else if( mlt_menu == MLT_LIGHT1 ) {
		nlPrintf( "LIGHT1 EDIT!!\n" ) ;
		MLT_EDIT( 0 )
		if( in == KEY_OK ) return 0 ;
		if( in == KEY_BACK ) mlt_menu = 0 ;
	}
	else if( mlt_menu == MLT_LIGHT2 ) {
		nlPrintf( "LIGHT2 EDIT!!\n" ) ;
		MLT_EDIT( 1 )
		if( in == KEY_OK ) return 0 ;
		if( in == KEY_BACK ) mlt_menu = 0 ;
	}
	else if( mlt_menu == MLT_LIGHT3 ) {
		nlPrintf( "LIGHT3 EDIT!!\n" ) ;
		MLT_EDIT( 2 )
		if( in == KEY_OK ) return 0 ;
		if( in == KEY_BACK ) mlt_menu = 0 ;
	}
	else if( mlt_menu == MLT_LIGHT4 ) {
		nlPrintf( "LIGHT4 EDIT!!\n" ) ;
		MLT_EDIT( 3 )
		if( in == KEY_OK ) return 0 ;
		if( in == KEY_BACK ) mlt_menu = 0 ;
	}
	else {
		nlLocate( 30, 30 ) ;
		nlPrintf( "MLT_LIGHT ERROR!!\n" ) ;
	}
	return 1 ;
}

/* the colour, or the ambient and the angles, by the lever */
#define NML_EDIT( l ) \
	if( key[1].on & KEY_B3 ) { \
		if( key[1].on & KEY_UP ) EDIT_UP( l->r ) \
		if( key[1].on & KEY_DOWN ) EDIT_DOWN( l->r ) \
		if( key[1].on & KEY_RIGHT ) EDIT_UP( l->g ) \
		if( key[1].on & KEY_LEFT ) EDIT_DOWN( l->g ) \
		if( key[1].on & KEY_B1 ) EDIT_DOWN( l->b ) \
		if( key[1].on & KEY_B2 ) EDIT_UP( l->b ) \
	} \
	else { \
		if( key[1].on & KEY_B1 ) EDIT_DOWN( l->ambient ) \
		if( key[1].on & KEY_B2 ) EDIT_UP( l->ambient ) \
		if( key[1].on & KEY_UP ) l->rx += ANG_STEP ; \
		if( key[1].on & KEY_DOWN ) l->rx -= ANG_STEP ; \
		if( key[1].on & KEY_LEFT ) l->ry += ANG_STEP ; \
		if( key[1].on & KEY_RIGHT ) l->ry -= ANG_STEP ; \
	}

/* a circle where the camera looks, and one where the light comes from, with the lines between. Uses p, i and y. */
#define DIR_DRAW( l ) \
	nlPushMatrix( NULL ) ; \
	mtx_load_d( &view_mtx ) ; \
	LIGHT_VEC( from, l->rx, l->ry ) ; \
	from.x += cam_look_x ; \
	from.y += cam_look_y ; \
	from.z += cam_look_z ; \
	to.x = cam_look_x ; \
	to.y = cam_look_y ; \
	to.z = cam_look_z ; \
	nlLineSetThickness( 1.0f ) ; \
	nlLineSetDiv( 32.0f ) ; \
	nlSingleLine( &from, &to, COL_LIGHT ) ; \
	to.x = from.x ; \
	to.z = from.z ; \
	nlSingleLine( &from, &to, COL_LINE ) ; \
	to.x = cam_look_x ; \
	to.z = cam_look_z ; \
	y = from.y ; \
	from.y = cam_look_y ; \
	nlSingleLine( &from, &to, COL_LINE ) ; \
	list[0].i = CIRCLE ; \
	list[1].c = COL_LINE ; \
	CIRCLE_SET( list ) ; \
	nlTranslate( cam_look_x, cam_look_y, cam_look_z ) ; \
	nlMultiLine( list ) ; \
	from.y = y ; \
	mtx_load_d( &view_mtx ) ; \
	nlTranslate( from.x, from.y, from.z ) ; \
	nlScale( 0.1f, 0.1f, 0.1f ) ; \
	mtx_rot_y( l->ry ) ; \
	mtx_rot_x( DEG( 90 ) - l->rx ) ; \
	list[1].c = COL_LIGHT ; \
	nlMultiLine( list ) ; \
	nlPopMatrix( 1 )

static void nml_edit_scene( void )
{
	NML_LIGHT *l = &scene_light ;
	VECTOR from, to ;
	LINE_WORD list[LINE_WORDS] ;
	LINE_WORD *p ;
	Sint32 i ;
	Float y ;

	NML_EDIT( l )
	DIR_DRAW( l ) ;
	light_edit_back() ;
	nlLocate( 60, 38 ) ;
	nlPrintf( "amb    = %f\n", l->ambient ) ;
	nlPrintf( "fade_r = %f\n", l->r ) ;
	nlPrintf( "fade_g = %f\n", l->g ) ;
	nlPrintf( "fade_b = %f\n", l->b ) ;
	nlPrintf( "xang   = %08lX\n", l->rx ) ;
	nlPrintf( "yang   = %08lX\n", l->ry ) ;
}

/* one of the four's colour, which may be brighter than white */
#define ML_COLOR_EDIT( l ) \
		if( key[1].on & KEY_UP ) l->color[COL_R] += EDIT_STEP ; \
		if( key[1].on & KEY_DOWN ) EDIT_DOWN( l->color[COL_R] ) \
		if( key[1].on & KEY_RIGHT ) l->color[COL_G] += EDIT_STEP ; \
		if( key[1].on & KEY_LEFT ) EDIT_DOWN( l->color[COL_G] ) \
		if( key[1].on & KEY_B1 ) EDIT_DOWN( l->color[COL_B] ) \
		if( key[1].on & KEY_B2 ) l->color[COL_B] += EDIT_STEP ;

/* and its ambient */
#define ML_AMBIENT_EDIT( l ) \
		if( key[1].on & KEY_B1 ) { \
			EDIT_DOWN( l->ambient[COL_R] ) \
			l->ambient[COL_G] = l->ambient[COL_B] = l->ambient[COL_R] ; \
		} \
		if( key[1].on & KEY_B2 ) { \
			EDIT_UP( l->ambient[COL_R] ) \
			l->ambient[COL_G] = l->ambient[COL_B] = l->ambient[COL_R] ; \
		}

/* the light is moved as the camera sees it: by player 2's lever, and player 1's */
static void mlt_edit_pos( Sint32 no )
{
	SPOT_LIGHT *l = &ml_light[no] ;

	if( key[1].on & KEY_B3 ) {
		ML_COLOR_EDIT( l )
	}
	else {
		ML_AMBIENT_EDIT( l )
		if( key[1].on & KEY_UP ) l->pos.y += MOVE_STEP ;
		if( key[1].on & KEY_DOWN ) l->pos.y -= MOVE_STEP ;
		if( key[1].on & KEY_LEFT ) {
			l->pos.x -= fsca_cos( cam_ang_y ) * MOVE_STEP ;
			l->pos.z += fsca_sin( cam_ang_y ) * MOVE_STEP ;
		}
		if( key[1].on & KEY_RIGHT ) {
			l->pos.x += fsca_cos( cam_ang_y ) * MOVE_STEP ;
			l->pos.z -= fsca_sin( cam_ang_y ) * MOVE_STEP ;
		}
	}
	if( key[0].on & KEY_UP ) {
		l->pos.x -= fsca_sin( cam_ang_y ) * MOVE_STEP ;
		l->pos.z -= fsca_cos( cam_ang_y ) * MOVE_STEP ;
	}
	if( key[0].on & KEY_DOWN ) {
		l->pos.x += fsca_sin( cam_ang_y ) * MOVE_STEP ;
		l->pos.z += fsca_cos( cam_ang_y ) * MOVE_STEP ;
	}
	pos_draw( no ) ;
	light_edit_back() ;
	nlLocate( 60, 38 ) ;
	nlPrintf( "amb_r = %f\n", l->ambient[COL_R] ) ;
	nlPrintf( "amb_g = %f\n", l->ambient[COL_G] ) ;
	nlPrintf( "amb_b = %f\n", l->ambient[COL_B] ) ;
	nlPrintf( "dif_r = %f\n", l->color[COL_R] ) ;
	nlPrintf( "dif_g = %f\n", l->color[COL_G] ) ;
	nlPrintf( "dif_b = %f\n", l->color[COL_B] ) ;
	nlPrintf( "pos_x = %f\n", l->pos.x ) ;
	nlPrintf( "pos_y = %f\n", l->pos.y ) ;
	nlPrintf( "pos_z = %f\n", l->pos.z ) ;
}

static void mlt_edit_dir( Sint32 no )
{
	SPOT_LIGHT *l = &ml_light[no] ;
	VECTOR from, to ;
	LINE_WORD list[LINE_WORDS] ;
	LINE_WORD *p ;
	Sint32 i ;
	Float y ;

	if( key[1].on & KEY_B3 ) {
		ML_COLOR_EDIT( l )
	}
	else {
		ML_AMBIENT_EDIT( l )
		if( key[1].on & KEY_UP ) l->rx += ANG_STEP ;
		if( key[1].on & KEY_DOWN ) l->rx -= ANG_STEP ;
		if( key[1].on & KEY_LEFT ) l->ry += ANG_STEP ;
		if( key[1].on & KEY_RIGHT ) l->ry -= ANG_STEP ;
	}
	DIR_DRAW( l ) ;
	light_edit_back() ;
	nlLocate( 60, 38 ) ;
	nlPrintf( "amb_r = %f\n", l->ambient[COL_R] ) ;
	nlPrintf( "amb_g = %f\n", l->ambient[COL_G] ) ;
	nlPrintf( "amb_b = %f\n", l->ambient[COL_B] ) ;
	nlPrintf( "dif_r = %f\n", l->color[COL_R] ) ;
	nlPrintf( "dif_g = %f\n", l->color[COL_G] ) ;
	nlPrintf( "dif_b = %f\n", l->color[COL_B] ) ;
	nlPrintf( "xang  = %08lX\n", l->rx ) ;
	nlPrintf( "yang  = %08lX\n", l->ry ) ;
}

void light_mlt_menu_init( void )
{
	mlt_menu = 0 ;
	mlt_menu_no = 0 ;
}

void light_nml_menu_init( void )
{
	nml_menu = 0 ;
	nml_menu_no = 0 ;
}

void light_edit_back( void )
{
	edit_back.x = 470.0f ;
	edit_back.y = 260.0f ;
	edit_back.sx = 20.0f ;
	edit_back.sy = 20.0f ;
	nlSprPut( &edit_back ) ;
}

/* three circles in the light's colour where it is, and one on the floor below */
static void pos_draw( Sint32 no )
{
	SPOT_LIGHT *l = &ml_light[no] ;
	LINE_WORD list[LINE_WORDS] ;
	LINE_WORD *p ;
	Sint32 i ;
	Float y ;
	Uint32 c ;

	nlPushMatrix( NULL ) ;
	list[0].i = CIRCLE ;
	if( l->color[COL_R] > 1.0f ) c = 255 ;
	else if( l->color[COL_R] <= 0.0f ) c = 0 ;
	else c = l->color[COL_R] * 255.0f ;
	list[1].c = 0xFF000000 | ( Uint8 )c << 16 ;
	if( l->color[COL_G] > 1.0f ) c = 255 ;
	else if( l->color[COL_G] <= 0.0f ) c = 0 ;
	else c = l->color[COL_G] * 255.0f ;
	list[1].c |= ( Uint8 )c << 8 ;
	if( l->color[COL_B] > 1.0f ) c = 255 ;
	else if( l->color[COL_B] <= 0.0f ) c = 0 ;
	else c = l->color[COL_B] * 255.0f ;
	list[1].c |= ( Uint8 )c ;
	CIRCLE_SET( list ) ;
	mtx_load_d( &view_mtx ) ;
	nlPushMatrix( NULL ) ;
	nlTranslate( l->pos.x, l->pos.y, l->pos.z ) ;
	nlScale( 0.1f, 0.1f, 0.1f ) ;
	nlMultiLine( list ) ;
	mtx_rot_x( DEG( 90 ) ) ;
	nlMultiLine( list ) ;
	mtx_rot_z( DEG( 90 ) ) ;
	nlMultiLine( list ) ;
	nlPopMatrix( 1 ) ;
	list[1].c = 0xFFFFFF00 ;
	y = floor_y( l->pos.x, l->pos.z ) ;
	nlTranslate( l->pos.x, y + 0.05f, l->pos.z ) ;
	nlScale( 0.2f, 0.2f, 0.2f ) ;
	nlMultiLine( list ) ;
	nlPopMatrix( 1 ) ;
}

/* switch one of the library's lights on or off, and set its type, which is SPOT_LIGHT's kind. Light 0 is the
   stage's own, and ml_light's go from 1 on. */
#define LIGHT_TYPE( id, on, type ) \
	nlLightSwitch( id, on ) ; \
	nlLightType( id, type )

/* hand the library one of ml_light, as its light no + 1 */
static void ml_put( Sint32 no )
{
	SPOT_LIGHT *l = &ml_light[no] ;
	Sint32 id = no + 1 ;
	VECTOR v ;
	Float gray[4] ;

	if( no == 0 || no == ML_PL ) nlLightGlobalAmbient( l->ambient ) ;
	if( mono_on ) {
		gray[COL_A] = 0.0f ;
		gray[COL_R] = gray[COL_G] = gray[COL_B] = ( l->color[COL_R] + l->color[COL_G] + l->color[COL_B] ) * ( 1.0f / 3.0f ) ;
		nlLightDiffuse( id, gray ) ;
	}
	else nlLightDiffuse( id, l->color ) ;
	LIGHT_VEC( v, l->rx, l->ry ) ;
	nlLightDir( id, v.x, v.y, v.z ) ;
	nlLightEffectiveRadius( id, 100.0f ) ;
	nlLightAttenuation( id, 1.0f, 0.05f, 0.001f ) ;
	nlLightPos( id, l->pos.x, l->pos.y, l->pos.z ) ;
	if( l->kind == ML_OFF ) {
		LIGHT_TYPE( id, 0, ML_OFF ) ;
	}
	else if( l->kind == ML_DIR ) {
		LIGHT_TYPE( id, 1, ML_DIR ) ;
	}
	else {
		LIGHT_TYPE( id, 1, ML_POS ) ;
	}
}

/* light the models that have their own lights by the fighters' four, or the stage's */
void ml_light_set( Sint32 stg )
{
	nlPushMatrix( NULL ) ;
	mtx_load_d( &view_mtx ) ;
	nlLightMode( 1 ) ;
	LIGHT_TYPE( 0, 0, ML_OFF ) ;
	if( stg == 0 ) {
		ml_put( 0 ) ;
		ml_put( 1 ) ;
		ml_put( 2 ) ;
		ml_put( 3 ) ;
		if( light_fade ) {
			ml_put( ML_FADE ) ;
			ml_put( ML_FADE + 1 ) ;
		}
	}
	else {
		ml_put( ML_PL ) ;
		ml_put( ML_PL + 1 ) ;
		ml_put( ML_PL + 2 ) ;
		ml_put( ML_PL + 3 ) ;
	}
	nlLightViewTrans() ;
	nlPopMatrix( 1 ) ;
}

/* and by the stage's own light alone */
void ml_light_end( Sint32 stg )
{
	nlLightMode( 0 ) ;
	nlLightDir( 0, stg_light.x, stg_light.y, stg_light.z ) ;
	LIGHT_TYPE( 0, 1, ML_DIR ) ;
	if( stg == 0 ) {
		LIGHT_TYPE( 1, 0, ML_OFF ) ;
		LIGHT_TYPE( 2, 0, ML_OFF ) ;
		LIGHT_TYPE( 3, 0, ML_OFF ) ;
		LIGHT_TYPE( 4, 0, ML_OFF ) ;
		LIGHT_TYPE( 9, 0, ML_OFF ) ;
		LIGHT_TYPE( 10, 0, ML_OFF ) ;
	}
	else {
		LIGHT_TYPE( 5, 0, ML_OFF ) ;
		LIGHT_TYPE( 6, 0, ML_OFF ) ;
		LIGHT_TYPE( 7, 0, ML_OFF ) ;
		LIGHT_TYPE( 8, 0, ML_OFF ) ;
	}
}

void light_pl_put( Sint32 pl )
{
	NML_LIGHT *l ;
	Float f ;
	VECTOR v ;

	if( !game_hold ) chr_light_turn( pl ) ;
	l = &pl_light[pl] ;
	nlObjPutSetGlobalAmbience( l->ambient ) ;
	if( light_fade == 0 ) fade_color_set( l->r, l->g, l->b ) ;
	else {
		if( light_fade > FADE_TIME ) f = 1.0f ;
		else f = 1.0f - light_fade * ( 1.0f / FADE_TIME ) ;
		nlObjPutSetFadeColorBase( l->r, l->g, l->b ) ;
		nlObjPutSetFadeColorOffset( f, f, f ) ;
		nlObjPutSetSaturate( l->ambient, 1.0f ) ;
	}
	LIGHT_VEC( v, l->rx, l->ry ) ;
	stg_light_set( &v ) ;
}

/* turn a fighter's light with the camera: from behind the fighter it goes to the same angle in front */
static void chr_light_turn( Sint32 pl )
{
	NML_LIGHT *l = &pl_light[pl] ;
	NML_LIGHT *t ;
	Sint32 ang ;
	Sint32 d ;
	Sint32 a, b ;

	if( game_mode == MODE_TAG && ( fight_stat == FS_LOAD || fight_stat == FS_RESULT || intro_pl ) ) {
		l->ry = cam_ang_y ;
		return ;
	}
	if( pl < PL_MAX ) ang = chr_light_tbl[pl_info[pl].chr].ry ;
	else ang = chr_light_tbl[tag_work.chr].ry ;
	d = ( ang - cam_ang_y ) & 0xFFFF ;
	if( d > DEG( 90 ) && d < DEG( 270 ) ) {
		ang -= ( d - DEG( 90 ) ) * 2 ;
		l->ry = ang & 0xFFFF ;
	}
	else l->ry = ang ;
	if( light_fade ) {
		if( light_fade > FADE_TIME ) l->ry = cam_ang_y ;
		else {
			a = ANG_SIGN_SHIFT( l->ry ) ;
			b = ANG_SIGN_SHIFT( cam_ang_y ) ;
			l->ry = ( a * ( FADE_TIME - light_fade ) + b * light_fade ) / FADE_TIME ;
		}
	}
	if( game_state == GS_SELECT ) {
		t = &chr_select_light[pl_info[pl].chr] ;
		if( pl_info[pl].motion == SEL_MOT_STAND ) {
			l->ambient = t->ambient ;
			l->r = t->r ;
			l->g = t->g ;
			l->b = t->b ;
			if( t->rx != RX_KEEP ) l->rx = t->rx + cam_ang_x ;
			if( move_foot[pl] == 1 ) l->ry = cam_ang_y + t->ry ;
			else l->ry = cam_ang_y - t->ry ;
		}
		else {
			l->ambient = t->ambient ;
			l->r = t->r ;
			l->g = t->g ;
			l->b = t->b ;
			l->ry = cam_ang_y ;
		}
	}
}

void light_chr_set( void )
{
	Sint32 i ;

	for( i = 0 ; i < PL_MAX ; i ++ ) pl_light[i] = chr_light_tbl[pl_info[i].chr] ;
	unk_0C2438E8 = 0.0f ;
}

void light_partner_set( void )
{
	pl_light[PL_MAX] = chr_light_tbl[tag_work.chr] ;
}

/* the items of the editor of the fighters' lights and the stage's */
enum {
	NML_1P, NML_2P, NML_STAGE, NML_EXIT
};

Sint32 light_nml_edit( void )
{
	Sint8 in ;

	in = 0 ;
	if( key[0].trg & KEY_B1 ) in = KEY_OK ;
	if( key[0].trg & KEY_B2 ) in = KEY_BACK ;
	nlLocate( 8, 7 ) ;
	if( nml_menu == 0 ) {
		if( nml_menu_no == NML_1P ) {
			if( in == KEY_OK ) nml_menu = NML_1P + 1 ;
		}
		else if( nml_menu_no == NML_2P ) {
			if( in == KEY_OK ) nml_menu = NML_2P + 1 ;
		}
		else if( nml_menu_no == NML_STAGE ) {
			if( in == KEY_OK ) nml_menu = NML_STAGE + 1 ;
		}
		else if( nml_menu_no == NML_EXIT ) {
			if( in == KEY_OK ) return 0 ;
		}
		else {
			nlLocate( 30, 30 ) ;
			nlPrintf( "MLT_LIGHT ERROR!!\n" ) ;
		}
		nlPrintf( "- NML LIGHT -\n" ) ;
		nlPrintf( "CHAR 1P\n" ) ;
		nlPrintf( "CHAR 2P\n" ) ;
		nlPrintf( "STAGE\n" ) ;
		nlPrintf( "EXIT  \n" ) ;
		if( in == KEY_BACK ) return 0 ;
		if( key[0].trg & KEY_DOWN ) {
			nml_menu_no ++ ;
			if( nml_menu_no > NML_EXIT ) nml_menu_no = NML_1P ;
		}
		if( key[0].trg & KEY_UP ) {
			nml_menu_no -- ;
			if( nml_menu_no < NML_1P ) nml_menu_no = NML_EXIT ;
		}
		nlLocate( 5, nml_menu_no + 8 ) ;
		nlPrintf( "-> " ) ;
		nlLocate( 5, 17 ) ;
	}
	else if( nml_menu == NML_1P + 1 ) {
		nlPrintf( "[ 1P ]  LIGHT EDIT!!\n" ) ;
		nml_edit_chr( 0 ) ;
		if( in == KEY_OK ) return 0 ;
		if( in == KEY_BACK ) nml_menu = 0 ;
	}
	else if( nml_menu == NML_2P + 1 ) {
		nlPrintf( "[ 2P ]  LIGHT EDIT!!\n" ) ;
		nml_edit_chr( 1 ) ;
		if( in == KEY_OK ) return 0 ;
		if( in == KEY_BACK ) nml_menu = 0 ;
	}
	else if( nml_menu == NML_STAGE + 1 ) {
		nlPrintf( "[STAGE] LIGHT EDIT!!\n" ) ;
		if( stg_light_edit() == 0 ) nml_menu = 0 ;
		if( in == KEY_OK ) return 0 ;
	}
	else {
		nlLocate( 30, 30 ) ;
		nlPrintf( "MLT_LIGHT ERROR!!\n" ) ;
	}
	return 1 ;
}

static void nml_edit_chr( Sint32 pl )
{
	NML_LIGHT *l = &pl_light[pl] ;
	VECTOR from, to ;
	LINE_WORD list[LINE_WORDS] ;
	LINE_WORD *p ;
	Sint32 i ;
	Float y ;

	NML_EDIT( l )
	DIR_DRAW( l ) ;
	light_edit_back() ;
	nlLocate( 60, 38 ) ;
	nlPrintf( "amb   = %f\n", l->ambient ) ;
	nlPrintf( "fr    = %f\n", l->r ) ;
	nlPrintf( "fg    = %f\n", l->g ) ;
	nlPrintf( "fb    = %f\n", l->b ) ;
	nlPrintf( "xang  = %08lX\n", l->rx ) ;
	nlPrintf( "yang  = %08lX\n", l->ry ) ;
}

#define FADE_TO( x, to )	x += ( ( to ) - x ) * f

/* the shine goes, and a light for each player comes in its place */
static void ml_fade( void )
{
	SPOT_LIGHT *l ;
	NML_LIGHT *c ;
	Float f ;
	Sint32 i ;

	if( light_fade > FADE_TIME ) {
		f = 1.0f / ( light_fade - FADE_TIME ) ;
		l = ml_light ;
		for( i = ML_PL ; i ; i -- ) {
			l->ambient[COL_A] = 0.0f ;
			FADE_TO( l->ambient[COL_R], 0.7f ) ;
			FADE_TO( l->ambient[COL_G], 0.7f ) ;
			FADE_TO( l->ambient[COL_B], 0.7f ) ;
			l->color[COL_A] = 0.0f ;
			FADE_TO( l->color[COL_R], 0.0f ) ;
			FADE_TO( l->color[COL_G], 0.0f ) ;
			FADE_TO( l->color[COL_B], 0.0f ) ;
			l ++ ;
		}
		l = &ml_light[ML_FADE] ;
		c = pl_light ;
		for( i = 0 ; i < PL_MAX ; i ++ ) {
			l->color[COL_A] = 0.0f ;
			FADE_TO( l->color[COL_R], 0.3f ) ;
			FADE_TO( l->color[COL_G], 0.3f ) ;
			FADE_TO( l->color[COL_B], 0.3f ) ;
			l->rx = c->rx ;
			l->ry = c->ry ;
			l ++ ;
			c ++ ;
		}
	}
}

/* start the two that come */
static void ml_fade_set( void )
{
	SPOT_LIGHT *l ;
	NML_LIGHT *c ;
	Sint32 i ;

	l = &ml_light[ML_FADE] ;
	c = pl_light ;
	for( i = 0 ; i < PL_MAX ; i ++ ) {
		l->color[COL_A] = 0.0f ;
		l->color[COL_R] = 0.0f ;
		l->color[COL_G] = 0.0f ;
		l->color[COL_B] = 0.0f ;
		l->rx = c->rx ;
		l->ry = c->ry ;
		l->kind = ML_DIR ;
		c ++ ;
		l ++ ;
	}
}

/* the fighter to shine: as it is shown before the first round, and in the winner's pose */
static void shine_ck( void )
{
	if( intro_pl == 1 ) shine_intro( 0 ) ;
	else if( intro_pl == 2 ) shine_intro( 1 ) ;
	else if( fight_stat == FS_START ) ;	/* nothing is done */
	if( fight_stat == FS_RESULT && win_pl != WIN_DRAW ) {
		if( win_pose ) shine_move( win_pl ) ;
		else if( play_stat == PLAY_CONTINUE && cont_on ) mlt_on = 0 ;
	}
}

/* the lights of the pose the winner is in */
static void shine_move( Sint32 pl )
{
	SHINE_LIGHT *p ;
	SPOT_LIGHT *l ;
	Sint32 i ;
	Uint16 no ;

	if( !shine_chr[pl_info[pl].chr] ) {
		mlt_on = 0 ;
		return ;
	}
	if( !game_hold && pl_info[pl].act == ACT_OTHER ) {
		if( pl_info[pl].move >= SHINE_MOVE && pl_info[pl].move <= SHINE_MOVE_END ) no = ( pl_info[pl].move - ( SHINE_MOVE - 1 ) ) * SHINE_MAX ;
		else if( pl_info[pl].move >= SHINE_MOVE2 && pl_info[pl].move <= SHINE_MOVE2_END ) no = ( pl_info[pl].move - ( SHINE_MOVE2 - 6 ) ) * SHINE_MAX ;
		else return ;
		mlt_on = 1 ;
		l = ml_light ;
		p = shine_pose_tbl[pl_info[pl].chr] ;
		p += no ;
		SHINE_SET( p, l ) ;
	}
}

/* and the first two, before the first round */
static void shine_intro( Sint32 pl )
{
	SHINE_LIGHT *p ;
	SPOT_LIGHT *l ;
	Sint32 i ;

	if( !shine_chr[pl_info[pl].chr] ) {
		mlt_on = 0 ;
		return ;
	}
	if( !game_hold && pl_info[pl].act == ACT_OTHER ) {
		mlt_on = 1 ;
		l = ml_light ;
		p = shine_pose_tbl[pl_info[pl].chr] ;
		SHINE_SET( p, l ) ;
	}
}

void light_reset( void )
{
	light_conte_init() ;
	light_chr_set() ;
	light_fade = 0 ;
	light_move_old = 0 ;
}

void light_scene_put( void )
{
	PL_INFO *pl ;
	NML_LIGHT *l ;
	VECTOR v ;

	l = &scene_light ;
	LIGHT_PUT( v, l, l->ry ) ;
	if( scene_now != SCENE_SHINE ) return ;
	pl = &pl_info[0] ;
	if( !shine_chr[pl->chr] ) {
		scene_light = chr_light_tbl[pl->chr] ;
		l = &scene_light ;
		LIGHT_PUT( v, l, cam_ang_y ) ;
	}
}
