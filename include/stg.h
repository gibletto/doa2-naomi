/* The stages: the light their routines set and draw with, and each stage's two routines, which
   the common stage code calls by the stage's number (stg_init_tbl, stg_main_tbl). */
#ifndef STG_H
#define STG_H

#include "types.h"
#include "sega.h"
#include "matrix.h"

/* a fog's colour, as one word or by its parts */
typedef union FOG_COLOR {
	Uint32	color ;
	struct {
		Uint8	b, g, r, a ;
	} c ;
} FOG_COLOR ;

typedef struct COLOR_F {
	Float	r, g, b;
} COLOR_F;

/* a light a stage's models are drawn in */
typedef struct STG_LIGHT {
	Float	ambient;		/* 0x00 */
	Sint32	rx, ry;			/* 0x04 */
	Float	r, g, b;		/* 0x0C */
} STG_LIGHT;

/* the plane a wall stands on, and the way it faces */
typedef struct STG_PLANE {
	VECTOR	pos;			/* 0x00 */
	VECTOR	n;				/* 0x0C */
} STG_PLANE;

/* a place and a turn */
typedef struct PLACE {
	VECTOR	pos;			/* 0x00 */
	Sint32	rx, ry, rz;		/* 0x0C */
} PLACE;

#define REC_MAX		300		/* the frames a stage keeps of what breaks in it, for the replay */

/* how far a texture has scrolled */
typedef struct STG_UV {
	Float	u, v;
} STG_UV;

/* a light of the models that have one each */
typedef struct MODEL_LIGHT {
	VECTOR	v;				/* 0x0 */
	Float	ambient;		/* 0xC */
} MODEL_LIGHT;

/* a model of a stage's drawing list */
typedef struct STG_DRAW {
	Sint32	no;				/* 0x00: in the stage's file */
	Sint32	light;			/* 0x04: in the stage's lights */
	STG_PLANE	*plane;		/* 0x08: not drawn from behind it */
	char	*name;			/* 0x0C */
	Sint32	disp;			/* 0x10: drawn; a wall that isn't fades by its plane instead */
} STG_DRAW;

/* what breaks in a stage, a window or a wall, as something to hit */
typedef struct WIN_HIT {
	VECTOR	pos;			/* 0x00 */
	Float	rx;				/* 0x0C: half as wide as it is along x, */
	Float	height;			/* 0x10: how high it goes from pos, */
	Float	rz;				/* 0x14: and along z */
	Sint32	broken;			/* 0x18 */
} WIN_HIT;

typedef void ( *STG_FUNC )( Sint32 slot ) ;

extern STG_FUNC stg_main_tbl[] ;		/* each stage's routine, by its number (stg.c) */

/* of the shared work (work.c) */
#define FOG_TBL_MAX	129
extern Float fog_table[FOG_TBL_MAX] ;		/* by depth: 1 is all fog, 0 none */
extern Float fog_density ;
extern Uint32 fog_color ;
extern VECTOR blow_pos ;			/* where a stage's burst is, which blows what the wind carries away */
extern Uint8 blow_on ;				/* 1 for the frame it starts */

/* the common code's work (stg.c) */
extern Sint32 stg_slot_now ;		/* the stage slot it last began, and its stage */
extern Sint32 stg_no_now ;
extern Uint32 mono_cnt ;			/* pixels made grey since the last wait */
extern Uint8 mono_wait ;			/* 0, without giving the CPU back */
extern Uint8 unk_0C26A97D[3] ;		/* never used */
extern Uint8 stg_conte_old ;
extern Uint8 fight_stat_old ;
extern Uint8 replay_off_now ;
extern Uint8 replay_off ;

/* the stage's light */
extern Float stg_ambient;
extern Sint32 stg_light_rx;		/* its height */
extern Sint32 stg_light_ry;		/* its heading */
extern COLOR_F stg_fade;		/* the colour the stage is drawn in */
extern VECTOR stg_light;		/* its direction, from the two angles */
extern MATRIX view_inv;			/* the view's matrix inverted */

extern void stg_light_set( VECTOR *light ) ;

extern void stg_light_put( void ) ;				/* the colour, the ambient and the light */

extern void fade_color_set( Float r, Float g, Float b ) ;	/* with the screen's fade in it */

#define MIN( a, b )	( ( a ) > ( b ) ? ( b ) : ( a ) )
#define MAX( a, b )	( ( a ) < ( b ) ? ( b ) : ( a ) )

/* how many a table has */
#define TBL_MAX( tbl )	( sizeof( tbl ) / sizeof( tbl[0] ) )

/* draw a list of a stage's models, obj, by put. Uses no and i. */
#define OBJ_LIST_PUT( put, obj, list, max ) \
	no = list ; \
	i = ( max ) ; \
	while( i ) { \
		put( obj[*no ++] ) ; \
		i -- ; \
	}

/* models of the effects' file (efc_obj) */
#define EFC_FLASH		45			/* for a flash or a lit lamp */
#define EFC_GHOST		139
/* the ghosts of a flare in the lens: a disc (EFC_GHOST), one that fades to its edge, */
#define EFC_GHOST_SOFT	( EFC_GHOST + 1 )
#define EFC_GHOST_RING	( EFC_GHOST + 2 )		/* a pale ring, */
#define EFC_GHOST_RAINBOW	( EFC_GHOST + 3 )	/* and one in the rainbow's colours */

/* the texture settings of a model's first strip */
#define STRIP_TSP( obj )	( ( STG_STRIP * )( obj ) )->tsp

/* where a fighter's waist is */
#define BODY_POS( pl )	BONE_POS( pl, BONE_WAIST )

/* set the light's values */
#define STG_LIGHT_INIT( ambient, rx, ry, red, green, blue ) \
	stg_ambient = ( ambient ) ; \
	stg_light_rx = ( rx ) ; \
	stg_light_ry = ( ry ) ; \
	stg_fade.r = ( red ) ; \
	stg_fade.g = ( green ) ; \
	stg_fade.b = ( blue )

/* keep the light's values in a STG_LIGHT, and set them from one */
#define STG_LIGHT_GET( l ) \
	( l ).ambient = stg_ambient ; \
	( l ).rx = stg_light_rx ; \
	( l ).ry = stg_light_ry ; \
	( l ).r = stg_fade.r ; \
	( l ).g = stg_fade.g ; \
	( l ).b = stg_fade.b

#define STG_LIGHT_PUT( l ) \
	stg_ambient = ( l ).ambient ; \
	stg_light_rx = ( l ).rx ; \
	stg_light_ry = ( l ).ry ; \
	stg_fade.r = ( l ).r ; \
	stg_fade.g = ( l ).g ; \
	stg_fade.b = ( l ).b ; \
	stg_light_put()

/* turn the light to its angles */
#define STG_LIGHT_TURN() \
	stg_light.x = nlSin( stg_light_ry ) * nlCos( stg_light_rx ) ; \
	stg_light.y = nlSin( stg_light_rx ) ; \
	stg_light.z = nlCos( stg_light_ry ) * nlCos( stg_light_rx ) ; \
	stg_light_set( &stg_light )

extern void stg_fog_set( Float density, Uint32 color ) ;	/* an even fog, 1 down to 0 */
extern void stg_fog_clear( void ) ;

/* fill the fog's table: 1 up to start, falling to 0 at end */
#define STG_FOG_TABLE( p, i, start, end ) \
	for( i = 0 ; i < ( start ) ; i ++, p ++ ) *p = 1.0f ; \
	for( i = ( start ) ; i < ( end ) ; i ++, p ++ ) *p = 1.0f - ( i - ( start ) ) * ( 1.0f / ( ( end ) - ( start ) ) ) ; \
	for( i = ( end ) ; i < FOG_TBL_MAX ; i ++, p ++ ) *p = 0.0f

extern Sint32 fog_busy ;		/* 1 while a stage sets the fog; nothing reads it */

extern void obj_fog_set( Sint32 *obj, Sint32 on ) ;		/* whether the fog covers a model */
extern void obj_blend_set( Sint32 *obj, Sint32 src, Sint32 dst ) ;	/* how a translucent model blends */
extern void obj_uv_scroll( Sint32 *obj, Float u, Float v, STG_UV *uv ) ;
extern void obj_repeat_set( Sint32 *obj ) ;				/* a model's textures repeat past their edges */
extern Sint32 obj_shadow_set( Sint32 *obj, Sint32 on ) ;	/* whether shadows fall on a model */
extern Sint32 obj_mipmap_set( Sint32 *obj, Sint32 d ) ;	/* a model's mip-map adjustment, 1..15 */

/* take the texture addresses of a model's strips: the frames of an animation. Uses obj, p, s and i. */
#define STG_TEX_GET( model, tbl ) \
	obj = ( model ) ; \
	i = 0 ; \
	p = ( STG_STRIP * )( obj + OBJ_HEAD ) ; \
	while( p->pcw ) { \
		s = p ; \
		p = s + 1 ; \
		tbl[i ++] = s->tcw & STG_TEX_ADR ; \
		STG_STRIP_SKIP( p, s ) ; \
	}

/* put the matrix on the line from the camera to the light, facing the camera */
#define FLARE_PLACE( rate ) \
	r = ( rate ) / len ; \
	pos.x = cam_x + v.x * r ; \
	pos.y = cam_y + v.y * r ; \
	pos.z = cam_z + v.z * r ; \
	mtx_load_d( &view_mtx ) ; \
	nlTranslateV( &pos ) ; \
	mtx_rot_y( cam_ang_y ) ; \
	mtx_rot_x( -cam_ang_x )

/* how far a ghost of the flare lies from the line, by the angle of the view */
#define FLARE_DIST( d, lo, width, k ) \
	d = ( lo ) + ( width ) * ( 1.0f - fsca_cos( ang ) ) ; \
	d *= ( k )

/* draw one of the flare's ghosts (EFC_GHOST..), along the line from the light through the middle of the picture */
#define FLARE_PUT( no, dist, scale, a ) \
	nlPushMatrix( NULL ) ; \
	nlTranslate( dist, dist, 0.0f ) ; \
	mtx_scale_xy( scale, scale ) ; \
	obj_put_lit_a( efc_obj[no], a ) ; \
	nlPopMatrix( 1 )

/* the bits of a strip's tsp that hold its texture at the edges, where it would repeat past them */
#define STRIP_CLAMP		0x18000

/* a floor under shallow water */
#define WATER_KIND_CK( kind )	( ( kind ) == 6 || ( kind ) == 5 )

/* the current stage's, by its number (stg.c) */
extern void stg_task( void ) ;
extern Sint32 stg_light_edit( void ) ;
extern Sint32 obj_blend_get( Sint32 *obj ) ;
extern Sint32 stg_wall_max( void ) ;
extern Sint32 stg_wall_get( Sint32 wall, WIN_HIT *p ) ;
extern Sint32 stg_wall_broken( Sint32 wall ) ;
extern Sint32 stg_wall_break( Sint32 wall ) ;
extern Sint32 stg_floor_kind( VECTOR *pos ) ;
extern Float stg_ground_y( void ) ;
extern void morph_off_clear( void ) ;
extern void morph_off_set( void ) ;

extern Sint32 stg00_init( Sint32 slot ) ;
extern void stg00_main( Sint32 slot ) ;
/* what another module sets in stage 0, or keeps of it */
#define SS_POS		1
#define SS_STATE	2

/* STG_SET.state: what the ground does */
#define ST_NONE			0
#define ST_SINK			1		/* sinks slowly, with puffs about the camera's target */
#define ST_FALL			2		/* falls */

typedef struct STG_SET {
	VECTOR	pos;			/* 0x00 */
	Sint32	state;			/* 0x0C */
	Sint32	flag;			/* 0x10: which of them is given (SS_) */
} STG_SET;

extern Sint32 stg_set( STG_SET *p ) ;			/* the current stage's (stg.c) */
extern Sint32 stg00_set( STG_SET *p ) ;
extern Sint32 stg00_get( STG_SET *p ) ;
extern Sint32 stg00_rec_count( void ) ;
extern Sint32 stg00_spot_ck( Float x, Float z ) ;
extern Float stg00_ground_y( void ) ;
extern Sint32 breath_main( void ) ;
extern void stg00_dat_fix( Sint32 slot ) ;		/* put the stage's own file right */
extern void stg01_init( Sint32 slot ) ;
extern void stg01_main( Sint32 slot ) ;
extern void stg02_init( Sint32 slot ) ;
extern void stg02_main( Sint32 slot ) ;
extern Sint32 stg02_room_ck( Float x, Float z ) ;	/* whether a place is in one of its four rooms */
extern void stg03_init( Sint32 slot ) ;
extern void stg03_main( Sint32 slot ) ;
extern Sint32 stg03_burst_init( void ) ;
extern Sint32 stg03_burst_main( Sint32 slot, Uint32 *color, Uint32 *put, Float *fog ) ;
extern void stg04_init( Sint32 slot ) ;
extern void stg04_main( Sint32 slot ) ;
extern void stg05_init( Sint32 slot ) ;
extern void stg05_main( Sint32 slot ) ;
extern void stg06_init( Sint32 slot ) ;
extern void stg06_main( Sint32 slot ) ;
extern void stg07_init( Sint32 slot ) ;
extern void stg07_main( Sint32 slot ) ;
extern void stg08_init( Sint32 slot ) ;
extern void stg08_main( Sint32 slot ) ;
extern void stg09_init( Sint32 slot ) ;
extern void stg09_main( Sint32 slot ) ;
extern void stg10_init( Sint32 slot ) ;
extern void stg10_main( Sint32 slot ) ;
extern void stg11_init( Sint32 slot ) ;
extern void stg11_main( Sint32 slot ) ;
extern Sint32 stg12_init( Sint32 slot ) ;
extern void stg12_main( Sint32 slot ) ;
extern void stg13_init( Sint32 slot ) ;
extern void stg13_main( Sint32 slot ) ;
extern Sint32 win_max( void ) ;					/* its windows */
extern Sint32 win_get( Sint32 no, WIN_HIT *p ) ;
extern Sint32 win_broken( Sint32 no ) ;
extern Sint32 win_broken_set( Sint32 no ) ;
extern void stg14_init( Sint32 slot ) ;
extern void stg14_main( Sint32 slot ) ;
extern void stg14_tex_draw( void ) ;
extern void stg15_init( Sint32 slot ) ;
extern void stg15_main( Sint32 slot ) ;
extern Sint32 stg15_wall_max( void ) ;
extern Sint32 stg15_wall_get( Sint32 no, WIN_HIT *p ) ;
extern Sint32 stg15_floor_kind( VECTOR *pos ) ;
extern void stg16_init( Sint32 slot ) ;
extern void stg16_main( Sint32 slot ) ;
extern Sint32 stg16_floor_kind( VECTOR *pos ) ;
extern void stg17_init( Sint32 slot ) ;
extern void stg17_main( Sint32 slot ) ;
extern void stg18_init( Sint32 slot ) ;
extern void stg18_main( Sint32 slot ) ;
extern void stg18_burst( void ) ;				/* a hit's burst; its streaks and its flare: */
extern void stg18_spark_init( void ) ;
extern void stg18_spark_main( void ) ;
extern void stg18_flare( void ) ;
extern void stg19_init( Sint32 slot ) ;
extern void stg19_main( Sint32 slot ) ;
extern void stg20_init( Sint32 slot ) ;
extern void stg20_main( Sint32 slot ) ;
extern void stg21_init( Sint32 slot ) ;
extern void stg21_main( Sint32 slot ) ;
extern void stg22_init( Sint32 slot ) ;
extern void stg22_main( Sint32 slot ) ;
extern void stg23_init( Sint32 slot ) ;
extern void stg23_main( Sint32 slot ) ;
extern void stg24_init( Sint32 slot ) ;
extern void stg24_main( Sint32 slot ) ;
extern void stg27_init( Sint32 slot ) ;
extern void stg27_main( Sint32 slot ) ;
extern void stg28_init( Sint32 slot ) ;
extern void stg28_main( Sint32 slot ) ;
extern void stg29_init( Sint32 slot ) ;
extern void stg29_main( Sint32 slot ) ;
extern void stg29_beam( void ) ;				/* its show, which texdraw.c draws for the television too */
extern void stg25_init( Sint32 slot ) ;
extern void stg25_main( Sint32 slot ) ;
extern void stg26_init( Sint32 slot ) ;
extern void stg26_main( Sint32 slot ) ;

/* the scenes set in the garden, by the module of stage 22: here and not in stg22.h, which stg22.c can't include
   (stg18.h says why) */
extern void stg22_burst( void ) ;				/* scene 23 */
extern void stg22_sky( void ) ;				/* scene 2 */
extern void stg22_flower( void ) ;				/* scene 42 */
extern void stg22_trunk( void ) ;				/* scene 31, */
extern void stg22_bit( void ) ;				/* and its pieces */
extern void stg22_fly( void ) ;				/* scene 24 */
extern Sint32 stg22_fly_init( void ) ;
extern Sint32 stg22_fly_start( Sint32 no ) ;			/* send it along a way, or the same again (-1) */
extern Sint32 stg22_fly_end( void ) ;
extern void stg22_sun( void ) ;				/* scene 26 */
extern void stg22_fan( void ) ;				/* the wind the tengu's fan raises */

#define COSTUME_SILVER	2		/* ZACK's suit that reflects, his third costume */

extern void chr_env_load( Sint32 slot, Sint32 chr, Sint32 costume ) ;
extern void chr_env_free( Sint32 slot ) ;
extern void stg_env_load( Sint32 slot ) ;
extern void stg_env_free( Sint32 slot ) ;
extern void stg_parts_load( Sint32 stg ) ;
extern void stg_dat_fix( Sint32 stg, Sint32 slot ) ;
extern void stg_mono( Sint32 slot ) ;
extern void chr_mono( Sint32 slot ) ;
extern void efc_mono( void ) ;

/* the largest scale in the matrix, which the clipper must know */
#pragma inline( scale_set )
static void scale_set( Float scale )
{
	nl_scale_factor = scale ;
}

/* a light of a stage's own; l points to it */
#define ML_LIGHT( no, k, gray, red, green, blue, ax, ay, px, py, pz ) \
	l = &ml_light[no] ; \
	l->kind = ( k ) ; \
	l->ambient[COL_A] = 0.0f ; \
	l->ambient[COL_R] = l->ambient[COL_G] = l->ambient[COL_B] = ( gray ) ; \
	l->color[COL_A] = 0.0f ; \
	l->color[COL_R] = ( red ) ; \
	l->color[COL_G] = ( green ) ; \
	l->color[COL_B] = ( blue ) ; \
	l->rx = ( ax ) ; \
	l->ry = ( ay ) ; \
	l->pos.x = ( px ) ; \
	l->pos.y = ( py ) ; \
	l->pos.z = ( pz )

#endif
