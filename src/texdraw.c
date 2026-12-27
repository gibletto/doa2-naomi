/* What is drawn into textures before the picture itself: the fighters and the stage, kept for the
   screen's effects (screen.c); the stage around ZACK, for his silver suit to reflect; and the picture
   on the television of one of the story's scenes. */
#include "types.h"
#include "sega.h"
#include "matrix.h"
#include "chr_id.h"
#include "stg.h"
#include "stg22.h"
#include "player.h"
#include "partner.h"
#include "plwork.h"
#include "gamenow.h"
#include "conte.h"
#include "fight.h"
#include "pldraw.h"
#include "view.h"
#include "light.h"
#include "screen.h"
#include "camera.h"
#include "file_id.h"
#include "judge.h"
#include "stgnow.h"
#include "team.h"
#include "angle.h"
#include "shadow.h"

#define TEX_OFS			0x80	/* where in their memory the television's picture and the one kept go, */
#define TEX_ENV_OFS		0x200	/* and the others, TEX_OFS each */

#define KEPT_NONE	( -1 )

/* storyboards with something of their own here */
#define SCENE_NEGA		19		/* its picture turns negative */
#define SCENE_ROOM		50		/* stage 29's living room, with the television on. SCENE_TRUNK is in stg22.h */

#define SCENE_BLUR		100		/* a blow in it blurs the picture, */
#define SCENE_NO_BLUR	101		/* and none in it does */

typedef struct TV_KEY {		/* the camera of the television's picture */
	VECTOR	to;
	VECTOR	from;
	Float	roll;
	Float	fov;
} TV_KEY;

extern Float blur_alpha ;		/* screen.c's; in its header it would move that file's variables */
extern void sway_redraw( Uint8 pl ) ;	/* these two: plsway.c's; tv_draw was built with */
extern void sway_main( Sint32 pl, Sint32 slot, MATRIX *mtx ) ;	/* Sint32 here, not the header's Uint8 */

/* a stage's own textures */
static void ( *stg_tex_tbl[STG_MAX] )( void ) = {
	NULL,			/* 0 */
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,			/* 5 */
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,			/* 10 */
	NULL,
	NULL,
	NULL,
	stg14_tex_draw,
	NULL,			/* 15 */
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,			/* 20 */
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,			/* 25 */
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,			/* 30 */
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,			/* 35 */
	NULL,
	NULL,
	NULL,
	NULL,
	NULL			/* 40 */
} ;

static TV_KEY tv_key[] = {
	{ { -0.43500001f, 1.917f, -1.358f }, { 1.768f, 1.869f, 0.057f }, 12.0f, 45.0f },
	{ { -0.294f, 2.243f, -1.932f }, { 0.226f, 2.064f, 0.398f }, 5.5f, 40.0f },
	{ { -0.252f, 1.531f, -0.68f }, { -1.436f, 1.215f, 0.375f }, -4.0f, 40.0f },
	{ { -0.446f, 2.469f, 1.042f }, { -0.988f, 2.379f, 1.585f }, -4.0f, 40.0f },
	{ { -0.402f, 2.529f, -0.179f }, { -0.777f, 2.451f, 0.703f }, -3.2f, 30.0f },
	{ { -0.68999994f, 2.488f, -0.42f }, { -0.576f, 2.556f, 0.283f }, -3.2f, 30.0f },
	{ { -0.48399997f, 2.5399998f, -0.776f }, { -0.44f, 2.5269998f, -1.294f }, -3.2f, 30.0f },
	{ { -0.53399992f, 2.529f, -0.884f }, { -0.71f, 2.616f, -1.3209999f }, -3.2f, 30.0f },
} ;

Uint8 blur_on ;					/* the picture kept holds one to blur */
Uint8 eff_old ;					/* eff_scene, */
Uint8 fight_start_old ;			/* that fight_stat was FS_START, */
Uint8 conte_on_old ;			/* conte_on */
Uint8 stg_reload_old ;			/* and stg_reload as they were a frame before */
Uint8 pic_keep ;				/* this frame's picture is kept */
MATRIX refl_mtx ;				/* the view the reflections were drawn in, */
Sint32 refl_ang ;				/* turned by a chance angle */
Sint8 kept_chr[2] ;				/* what the picture kept shows, KEPT_NONE for nothing: the characters, */
Sint8 kept_slot[2] ;			/* their slots, */
Sint8 kept_stg ;				/* the stage */
Sint8 kept_stg_slot ;			/* and its slot. Nothing reads them */

static void env_tex_draw( void ) ;
static void env_tex_put( Uint8 chr, Uint8 costume, Uint8 slot ) ;
static void finish_blur_set( void ) ;
static void scene_tex_set( void ) ;
static void tv_draw( void ) ;
static void tv_view_set( void ) ;

void tex_draw_init( void )
{
	blur_on = 0 ;
	eff_old = 0 ;
	fight_start_old = 0 ;
	conte_on_old = 0 ;
	stg_reload_old = 0 ;
	pic_keep = 0 ;
}

/* each frame, before the picture. The picture is kept (TEX_KEPT) when pic_keep or eff_scene2 asks for it, and in every
   frame of a blur, which lays the one kept before over it. What it shows is noted in kept_, KEPT_NONE
   in any other frame. */
void tex_draw( void )
{
	Sint32 i, hold ;

	if( stg_tex_tbl[STG_NOW] ) ( *stg_tex_tbl[STG_NOW] )() ;
	scene_tex_set() ;
	finish_blur_set() ;
	nlSetCommonTextureOffset( TEX_OFS ) ;
	if( pic_keep || eff_scene2 == EFF_KEEP || eff_scene == EFF_BLUR
		|| eff_scene == EFF_NEGA_BLUR || eff_scene == EFF_BLUR_OUT ) {
		eff_scene2 = 0 ;
		nlRenderTextureBegin( TEX_KEPT ) ;
		hold = game_hold ;
		game_hold = 1 ;
		nlPushMatrix( NULL ) ;
		mtx_load_d( &view_mtx ) ;
		for( i = 0 ; i < PL_MAX ; i ++ ) {
			if( pl_info[i].disp ) {
				if( conte_fight || !conte_on ) light_pl_put( i ) ;
				env_part_put( pl_info[i].slot, bone_mtx[i] ) ;
				bone_put( pl_info[i].slot, bone_mtx[i] ) ;
				eye_put( pl_info[i].slot, bone_mtx[i] ) ;
				sway_redraw( i ) ;
				if( !conte_shadow_off ) shadow_put( i ) ;
			}
		}
		if( tag_work.on ) partner_draw() ;
		mtx_load_d( &view_mtx ) ;
		if( stg_disp.on ) ( *stg_main_tbl[STG_NOW] )( stg_bank ) ;
		if( conte_on && stg_bits && scene_now == SCENE_NEGA ) screen_nega() ;
		if( screen_req == SCREEN_BLUR || eff_old == EFF_BLUR || eff_scene == EFF_BLUR
			|| eff_scene == EFF_NEGA_BLUR || eff_scene == EFF_BLUR_OUT ) {
			if( blur_on ) {
				if( eff_scene == EFF_BLUR_OUT ) screen_blur( 1.3f, 0.7f ) ;
				else screen_blur( 1.02f, 0.9f ) ;
			}
			blur_on = 1 ;
			finish_blur = 1 ;
		}
		else blur_on = 0 ;
		if( conte_on && !conte_fight ) scene_light_put() ;
		nlPopMatrix( 1 ) ;
		game_hold = hold ;
		for( i = 0 ; i < PL_MAX ; i ++ ) {
			kept_chr[i] = pl_info[i].chr ;
			kept_slot[i] = pl_info[i].slot ;
		}
		kept_stg = STG_NOW ;
		kept_stg_slot = stg_bank ;
		nlRenderTextureEnd() ;
	}
	else {
		for( i = 0 ; i < PL_MAX ; i ++ ) {
			kept_chr[i] = KEPT_NONE ;
			kept_slot[i] = KEPT_NONE ;
		}
		kept_stg = KEPT_NONE ;
		kept_stg_slot = KEPT_NONE ;
		blur_on = 0 ;
	}
	conte_on_old = conte_on ;
	stg_reload_old = stg_reload ;
	eff_old = eff_scene ;
}

/****************************************************************/
/*			What ZACK's silver suit reflects						*/
/****************************************************************/
static void env_tex_draw( void )
{
	Sint32 slot[4] = { 0, 2, 1, 3 } ;		/* a tag battle's: each side's two characters */
	Sint32 i, j, n ;
	PL_INFO *p ;

	if( game_mode != MODE_TAG ) {
		p = pl_info ;
		i = PL_MAX ;
		do {
			env_tex_put( p->chr, p->costume, p->slot ) ;
			p ++ ;
		} while( -- i ) ;
	}
	else {
		n = 0 ;
		for( i = 0 ; i < PL_MAX ; i ++ ) {
			for( j = 0 ; j < 2 ; j ++ ) {
				env_tex_put( team_chr[i][j], team_costume[i][j], slot[n] ) ;
				n ++ ;
			}
		}
	}
	if( fight_stat ) fight_start_old = 0 ;
	else fight_start_old = 1 ;
}

/* the stage from the camera, turned some way or other: as the round is set up, or a scene comes back */
static void env_tex_put( Uint8 chr, Uint8 costume, Uint8 slot )
{
	Sint32 same, ang ;
	VECTOR from, to ;
	MATRIX m, old ;

	if( chr != ZACK || costume != COSTUME_SILVER ) return ;
	if( ( fight_stat == FS_START && !fight_start_old ) || ( conte_on && stg_reload_old && !stg_reload ) ) {
		if( ( scene_old == SCENE_WARP || scene_old == SCENE_WARP2 ) && scene_fight ) same = 1 ;
		else same = 0 ;
		nlSetCommonTextureOffset( slot * TEX_OFS + TEX_ENV_OFS ) ;
		nlRenderTextureBegin( slot + TEX_ENV ) ;
		mtx_store( &old ) ;
		if( !same ) {
			from.x = cam_x ;
			from.y = cam_y ;
			from.z = cam_z ;
			to.x = cam_look_x ;
			to.y = cam_look_y ;
			to.z = cam_look_z ;
		}
		nlUnitMatrix() ;
		nlLookAt( &from, &to, 0x8000 ) ;
		mtx_store( &m ) ;
		nlMatrixMode( 3 ) ;
		nlUnitMatrix() ;
		nlPerspective( 0x193F, 4.0f / 3.0f, 0.3f, 300.0f ) ;
		nlMatrixMode( 1 ) ;
		if( same ) {
			mtx_load( &refl_mtx ) ;
			ang = refl_ang ;
		}
		else {
			ang = nlRand() ;
			mtx_load( &m ) ;
		}
		refl_ang = ang ;
		mtx_store( &refl_mtx ) ;
		nlPushMatrix( NULL ) ;
		mtx_rot_y( ang + 0x8000 ) ;
		mtx_store_d( &view_mtx ) ;
		( *stg_main_tbl[STG_NOW] )( stg_bank ) ;
		nlPopMatrix( 1 ) ;
		cam_view_set( 0 ) ;
		mtx_load_pref( &old ) ;
		mtx_store_d( &view_mtx ) ;
		nlRenderTextureEnd() ;
	}
}

/****************************************************************/
/*			The effects that need the picture kept					*/
/****************************************************************/
/* the blur of the blow that ends the match */
static void finish_blur_set( void )
{
	Uint8 on, other ;

	if( !conte_on ) {
		on = 0 ;
		if( game_state == GS_PLAY && fight_step == FS_END ) {
			if( stg_burst == STG_BURST_ON ) {
				if( game_mode != MODE_TAG ) on = 1 ;
				else {
					if( !pl_info[0].life ) {
						other = pl_info[0].slot >> 1 ;
						other ^= 1 ;
						if( !tag_life[0][other] ) on = 1 ;
					}
					else if( !pl_info[1].life ) {
						other = pl_info[1].slot >> 1 ;
						other ^= 1 ;
						if( !tag_life[1][other] ) on = 1 ;
					}
				}
			}
			else if( game_mode == MODE_SURVIVAL && play_stat == PLAY_ONE && ( time_left || time_frac ) ) on = 1 ;
		}
		if( !on ) {
			eff_scene = EFF_NONE ;
			finish_blur = 0 ;
		}
		else {
			eff_scene = EFF_BLUR ;
			finish_blur = 1 ;
		}
	}
	else if( scene_now == SCENE_BLUR ) {
		if( stg_burst == STG_BURST_ON ) {
			eff_scene = EFF_BLUR ;
			finish_blur = 1 ;
		}
		else {
			eff_scene = EFF_NONE ;
			finish_blur = 0 ;
		}
	}
	else if( scene_now == SCENE_NO_BLUR ) {
		eff_scene = EFF_NONE ;
		finish_blur = 0 ;
	}
	else finish_blur = 0 ;
}

/* the scenes' own */
static void scene_tex_set( void )
{
	pic_keep = 0 ;
	if( conte_on && !conte_fight && !game_hold ) {
		switch( scene_now ) {
			case SCENE_TRUNK : {		/* once the trunk has broken, the picture fades out over itself */
				if( conte_time > 310 && conte_time < 350 ) {
					pic_keep = 1 ;
					eff_scene = EFF_BLUR_OUT ;
					blur_alpha = 0.6f - ( conte_time - 310 ) * ( 0.6f * 0.025f ) ;
				}
				if( conte_time == 350 ) eff_scene = EFF_NONE ;
				break ;
			}
			case SCENE_WARP : {
				if( conte_time == 240 ) pic_keep = 1 ;
				if( conte_time == 328 ) pic_keep = 1 ;
				break ;
			}
			case SCENE_WARP2 : {
				if( conte_time == 176 ) pic_keep = 1 ;
				if( conte_time == 264 ) pic_keep = 1 ;
				break ;
			}
			case SCENE_ROOM : {
				tv_draw() ;
			}
		}
	}
	if( screen_req == SCREEN_CROSS || screen_req == SCREEN_BLUR || screen_req == SCREEN_KEEP ) {
		eff_scene2 = 0 ;
		eff_scene = EFF_NONE ;
		pic_keep = 1 ;
	}
	env_tex_draw() ;
}

/****************************************************************/
/*			The television's picture								*/
/****************************************************************/
/* the show in the hall of stage 29, with the second fighter in it, who is not in the living room itself. It goes into
   the stage slot's own texture, for the television there (stg29.c's OBJ_TV_PICTURE) */
static void tv_draw( void )
{
	MATRIX old ;

	if( conte_time == 1 ) {
		pl_info[1].x = 0.663f ;
		pl_info[1].y = 1.0f ;
		pl_info[1].z = -1.51f ;
		pl_info[1].ang = 0xC2D8 ;
	}
	if( conte_time < 3 ) return ;
	nlSetCommonTextureOffset( TEX_OFS ) ;
	nlRenderTextureBegin( stg_bank ) ;
	nlPushMatrix( NULL ) ;
	mtx_load_d( &view_mtx ) ;
	mtx_store( &old ) ;
	tv_view_set() ;
	mtx_store_d( &view_mtx ) ;
	pl_info[1].disp = 1 ;
	sway_main( 1, pl_info[1].slot, bone_mtx[1] ) ;
	env_part_put( pl_info[1].slot, bone_mtx[1] ) ;
	bone_put( pl_info[1].slot, bone_mtx[1] ) ;
	eye_put( pl_info[1].slot, bone_mtx[1] ) ;
	shadow_put( 1 ) ;
	pl_info[1].disp = 0 ;
	mtx_load_d( &view_mtx ) ;
	stg29_beam() ;
	mtx_load_pref( &old ) ;
	mtx_store_d( &view_mtx ) ;
	cam_view_set( 0 ) ;
	nlPopMatrix( 1 ) ;
	nlRenderTextureEnd() ;
}

#define KEY_PART( part, rate ) \
	key.part = a->part + n * ( p->part - a->part ) * ( rate )

/* the camera goes from the key a to b in len frames, from start on, */
#define KEY_MOVE( n0, n1, start, len ) \
	n = conte_time - ( start ) ; \
	a = &tv_key[n0] ; \
	p = &tv_key[n1] ; \
	KEY_PART( to.x, 1.0f / ( len ) ) ; \
	KEY_PART( to.y, 1.0f / ( len ) ) ; \
	KEY_PART( to.z, 1.0f / ( len ) ) ; \
	KEY_PART( from.x, 1.0f / ( len ) ) ; \
	KEY_PART( from.y, 1.0f / ( len ) ) ; \
	KEY_PART( from.z, 1.0f / ( len ) ) ; \
	KEY_PART( fov, 1.0f / ( len ) ) ; \
	KEY_PART( roll, 1.0f / ( len ) )

/* or stays at one */
#define KEY_STAY( n0 ) \
	p = &tv_key[n0] ; \
	key.to.x = p->to.x ; \
	key.to.y = p->to.y ; \
	key.to.z = p->to.z ; \
	key.from.x = p->from.x ; \
	key.from.y = p->from.y ; \
	key.from.z = p->from.z ; \
	key.fov = p->fov ; \
	key.roll = p->roll

/* the camera that films the show, by the frame of the scene */
static void tv_view_set( void )
{
	VECTOR from, to ;
	MATRIX m ;
	TV_KEY key ;
	Sint32 n ;
	TV_KEY *p, *a ;

	if( conte_time < 60 ) {
		KEY_MOVE( 0, 1, 0, 60.0f ) ;
	}
	else if( conte_time < 90 ) {
		KEY_STAY( 1 ) ;
	}
	else if( conte_time < 150 ) {
		KEY_MOVE( 2, 3, 90, 60.0f ) ;
	}
	else if( conte_time < 270 ) {
		KEY_STAY( 3 ) ;
	}
	else if( conte_time < 300 ) {
		KEY_MOVE( 4, 5, 270, 30.0f ) ;
	}
	else if( conte_time < 315 ) {
		KEY_STAY( 5 ) ;
	}
	else if( conte_time < 325 ) {
		KEY_MOVE( 6, 7, 315, 10.0f ) ;
	}
	else {
		KEY_STAY( 7 ) ;
	}
	from.x = key.from.x ;
	from.y = key.from.y ;
	from.z = key.from.z ;
	to.x = key.to.x ;
	to.y = key.to.y ;
	to.z = key.to.z ;
	nlUnitMatrix() ;
	nlLookAt( &from, &to, 0 ) ;
	mtx_store( &m ) ;
	nlMatrixMode( 3 ) ;
	nlUnitMatrix() ;
	nlPerspective( ( Sint32 )( DEG_F( key.fov ) + 0.5f ) & 0xFFFF, 4.0f / 3.0f, 0.1f, 300.0f ) ;
	nlMatrixMode( 1 ) ;
	mtx_load( &m ) ;
	mtx_rot_z( DEG_F( key.roll ) ) ;
}
