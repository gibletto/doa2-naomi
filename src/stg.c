/* What the stages share: the task that runs the current one by its number, their light and fog, the
   settings of their models, the walls that break, and the black and white picture's textures. */
#include "types.h"
#include "chr_id.h"
#include "file_id.h"
#include "stg.h"
#include "wind.h"
#include "hitmap.h"
#include "sega.h"
#include "matrix.h"
#include "gamenow.h"
#include "stg_id.h"
#include "key.h"
#include "task.h"
#include "player.h"
#include "file.h"
#include "modelobj.h"
#include "chr_load.h"
#include "partner.h"
#include "camera.h"
#include "light.h"
#include "lightedit.h"
#include "movedata.h"
#include "plmorph.h"
#include "plwork.h"
#include "screen.h"
#include "stgnow.h"
#include "strip.h"
#include "angle.h"

/* what the screen drawn into a texture needs, by the stage */
typedef struct STG_ENV {
	Sint32	no;				/* 0x0: ENV_NONE, the stage has none */
	Sint32	width, height;	/* 0x4 */
} STG_ENV;

#define ENV_NONE	( -1 )

/* a texture's type, its high byte; _MM with its smaller copies */
#define TYPE_TWID		1
#define TYPE_TWID_MM	2
#define TYPE_VQ			3
#define TYPE_VQ_MM		4
#define TYPE_PAL4		5		/* with a palette of 16, */
#define TYPE_PAL4_MM	6
#define TYPE_PAL8		7		/* and of 256 */
#define TYPE_PAL8_MM	8
#define TYPE_RECT		9
#define TYPE_RECT_MM	10
#define TYPE_STRIDE		11
#define TYPE_STRIDE_MM	12
#define TYPE_TWID_RECT	13

/* the common textures' numbers the screens drawn into are given */
#define ENV_OFS( slot )			( 0x400 + ( slot ) * 0x100 )
#define ENV_OFS_CHR( slot )		( 0x200 + ( slot ) * 0x80 )
#define ENV_OFS_EFC				0x80

static STG_ENV stg_env[STG_MAX] = {
	{ ENV_NONE, 0x100, 0x100 },
	{ ENV_NONE, 0x100, 0x100 },
	{ ENV_NONE, 0x100, 0x100 },
	{ ENV_NONE, 0x100, 0x100 },
	{ ENV_NONE, 0x100, 0x100 },
	{ ENV_NONE, 0x100, 0x100 },
	{ ENV_NONE, 0x100, 0x100 },
	{ ENV_NONE, 0x200, 0x200 },
	{ ENV_NONE, 0x100, 0x100 },
	{ ENV_NONE, 0x100, 0x100 },
	{ ENV_NONE, 0x100, 0x100 },
	{ ENV_NONE, 0x100, 0x100 },
	{ ENV_NONE, 0x100, 0x100 },
	{ ENV_NONE, 0x100, 0x100 },
	{ ENV_NONE, 0x200, 0x200 },
	{ ENV_NONE, 0x100, 0x100 },
	{ ENV_NONE, 0x100, 0x100 },
	{ ENV_NONE, 0x100, 0x100 },
	{ ENV_NONE, 0x100, 0x100 },
	{ ENV_NONE, 0x100, 0x100 },
	{ ENV_NONE, 0x100, 0x100 },
	{ ENV_NONE, 0x100, 0x100 },
	{ ENV_NONE, 0x100, 0x100 },
	{ ENV_NONE, 0x100, 0x100 },
	{ ENV_NONE, 0x100, 0x100 },
	{ ENV_NONE, 0x100, 0x100 },
	{ ENV_NONE, 0x100, 0x100 },
	{ ENV_NONE, 0x100, 0x100 },
	{ ENV_NONE, 0x100, 0x100 },
	{ 21, 0x100, 0x100 },
	{ ENV_NONE, 0x100, 0x100 },
	{ ENV_NONE, 0x100, 0x100 },
	{ ENV_NONE, 0x100, 0x100 },
	{ ENV_NONE, 0x100, 0x100 },
	{ ENV_NONE, 0x100, 0x100 },
	{ ENV_NONE, 0x100, 0x100 },
	{ ENV_NONE, 0x100, 0x100 },
	{ ENV_NONE, 0x100, 0x100 },
	{ ENV_NONE, 0x100, 0x100 },
	{ ENV_NONE, 0x100, 0x100 },
	{ ENV_NONE, 0x100, 0x100 },
} ;

STG_FUNC stg_main_tbl[STG_MAX] = {
	stg00_main, stg15_main, stg02_main, stg03_main, stg04_main, stg05_main,
	stg06_main, stg07_main, stg08_main, stg09_main, stg10_main, stg11_main,
	stg12_main, stg13_main, stg14_main, stg15_main, stg16_main, stg17_main,
	stg18_main, stg19_main, stg20_main, stg21_main, stg22_main, stg23_main,
	stg24_main, stg00_main, stg16_main, stg27_main, stg28_main, stg29_main,
	stg06_main, stg06_main, stg06_main, stg06_main, stg06_main, stg06_main,
	stg06_main, stg06_main, stg06_main, stg06_main, stg06_main,
} ;

static STG_FUNC stg_init_tbl[STG_MAX] = {
	( STG_FUNC )stg00_init, stg15_init, stg02_init, stg03_init, stg04_init, stg05_init,
	stg06_init, stg07_init, stg08_init, stg09_init, stg10_init, stg11_init,
	( STG_FUNC )stg12_init, stg13_init, stg14_init, stg15_init, stg16_init, stg17_init,
	stg18_init, stg19_init, stg20_init, stg21_init, stg22_init, stg23_init,
	stg24_init, ( STG_FUNC )stg00_init, stg16_init, stg27_init, stg28_init, stg29_init,
	stg06_init, stg06_init, stg06_init, stg06_init, stg06_init, stg06_init,
	stg06_init, stg06_init, stg06_init, stg06_init, stg06_init,
} ;

/* the walls that break: how many, one to hit, whether it is broken, and breaking it */
static Sint32 ( *wall_max_tbl[STG_MAX] )( void ) = {
	NULL, stg15_wall_max, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, win_max, NULL, stg15_wall_max, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL,
} ;

static Sint32 ( *wall_get_tbl[STG_MAX] )( Sint32 no, WIN_HIT *p ) = {
	NULL, stg15_wall_get, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, win_get, NULL, stg15_wall_get, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL,
} ;

static Sint32 ( *wall_broken_tbl[STG_MAX] )( Sint32 no ) = {
	NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, win_broken, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL,
} ;

static Sint32 ( *wall_break_tbl[STG_MAX] )( Sint32 no ) = {
	NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, win_broken_set, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL,
} ;

static Sint32 floor_kind_get( VECTOR *pos ) ;

static Sint32 ( *floor_kind_tbl[STG_MAX] )( VECTOR *pos ) = {
	floor_kind_get, stg15_floor_kind, floor_kind_get, floor_kind_get, floor_kind_get, floor_kind_get,
	floor_kind_get, floor_kind_get, floor_kind_get, floor_kind_get, floor_kind_get, floor_kind_get,
	floor_kind_get, floor_kind_get, floor_kind_get, stg15_floor_kind, stg16_floor_kind, floor_kind_get,
	floor_kind_get, floor_kind_get, floor_kind_get, floor_kind_get, floor_kind_get, floor_kind_get,
	floor_kind_get, floor_kind_get, stg16_floor_kind, floor_kind_get, floor_kind_get, floor_kind_get,
	floor_kind_get, floor_kind_get, floor_kind_get, floor_kind_get, floor_kind_get, floor_kind_get,
	floor_kind_get, floor_kind_get, floor_kind_get, floor_kind_get, floor_kind_get,
} ;

static Sint32 ( *stg_set_tbl[STG_MAX] )( STG_SET *p ) = {
	stg00_set, NULL, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL,
} ;

static Sint32 ( *stg_get_tbl[STG_MAX] )( STG_SET *p ) = {
	stg00_get, NULL, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL,
} ;

Sint32 stg_slot_now ;
Sint32 stg_no_now ;
Uint32 mono_cnt ;			/* pixels done since the last wait */
Uint8 mono_wait ;			/* 0: don't give the CPU back between them */
Uint8 unk_0C26A97D[3] ;		/* never used */
Uint8 stg_conte_old ;
Uint8 fight_stat_old ;
Uint8 replay_off_now ;
Uint8 replay_off ;
Float stg_ambient ;
Sint32 stg_light_rx ;
Sint32 stg_light_ry ;
COLOR_F stg_fade ;
VECTOR stg_light ;
MATRIX view_inv ;

static void stg_start( void ) ;
static void mono_twiddle( Uint32 adr, Sint16 w, Sint16 h, Uint8 type ) ;
static void mono_vq( Uint32 adr, Sint16 w, Sint16 h, Uint8 type ) ;
static void mono_mipmap( Uint32 adr, Sint16 w, Sint16 h, Uint8 type ) ;
static void obj_mono( Sint32 *obj ) ;
static Sint32 vtx_mono( Sint32 *p ) ;
static void tex_mono( NLthd *thd, MODEL_FILE *file ) ;

/* the current stage's task */
void stg_task( void )
{
	stg_start() ;
	fight_stat_old = FS_LOAD ;
	stg_conte_old = 0 ;
	replay_off = 0 ;
	while( 1 ) {
		nlSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
		stg_burst = 0 ;
		replay_off_now = 0 ;
		if( ( fight_stat == FS_START && fight_stat_old != fight_stat ) || ( conte_on && stg_conte_old == 0 ) ) replay_off = 0 ;
		if( stg_no_now != stg_no[stg_bank] || stg_slot_now != stg_bank || stg_reload ) stg_start() ;
		mtx_load_d( &view_mtx ) ;
		nlQuickInvertMatrix() ;
		mtx_store_d( &view_inv ) ;
		mtx_load_d( &view_mtx ) ;
		if( stg_disp.on ) {
			( *stg_main_tbl[stg_no[stg_bank]] )( stg_bank ) ;
			wind_main() ;
		}
		view_fog_set() ;
		stg_conte_old = conte_on ;
		fight_stat_old = fight_stat ;
		stg_disp.ready = 1 ;
		task_sleep( 1 ) ;
	}
}

/* the textures the screen is drawn into: a slot's stage's, or with slot -1 the effects'. The first test is
   made with -1 too, on the byte before stg_no: nothing sets it, and stage 0 has no such screen. */
void stg_env_load( Sint32 slot )
{
	if( stg_env[stg_no[slot]].no != ENV_NONE ) {
		nlSetCommonTextureOffset( ENV_OFS( slot ) ) ;
		nlRenderTextureSet( slot, stg_env[stg_no[slot]].no, stg_env[stg_no[slot]].width, stg_env[stg_no[slot]].height ) ;
	}
	if( slot == -1 ) {
		nlSetCommonTextureOffset( ENV_OFS_EFC ) ;
		nlRenderTextureSet( TEX_KEPT, 103, 512, 512 ) ;
	}
}

void stg_env_free( Sint32 slot )
{
	if( stg_env[stg_no[slot]].no != ENV_NONE ) {
		nlSetCommonTextureOffset( ENV_OFS( slot ) ) ;
		nlRenderTextureFree( slot ) ;
	}
	if( slot == -1 ) {
		nlSetCommonTextureOffset( ENV_OFS_EFC ) ;
		nlRenderTextureFree( TEX_KEPT ) ;
	}
}

/* and a fighter's: only ZACK's third costume has one, the silver suit */
void chr_env_load( Sint32 slot, Sint32 chr, Sint32 costume )
{
	if( ( Uint8 )chr == ZACK && ( Uint8 )costume == COSTUME_SILVER ) {
		nlSetCommonTextureOffset( ENV_OFS_CHR( slot ) ) ;
		nlRenderTextureSet( slot + TEX_ENV, 0, 128, 128 ) ;
	}
}

void chr_env_free( Sint32 slot )
{
	nlSetCommonTextureOffset( ENV_OFS_CHR( slot ) ) ;
	nlRenderTextureFree( slot + TEX_ENV ) ;
}

/* the circle that shows the light's way, as nlMultiLine takes it */
typedef struct LINE_LIST {
	Sint32	num;			/* 0x0 */
	Uint32	color;			/* 0x4 */
	LINE_WORD	pos[( CIRCLE + 1 ) * 3 + 1];	/* 0x8: then a zero */
} LINE_LIST;

/* change the stage's light by the second player's lever, for whoever made the stages: with button 3 its
   colour, else its height, its heading and its ambient. Draws where it comes from, and returns 0 when the
   first player presses button 2. */
Sint32 stg_light_edit( void )
{
	VECTOR from, to ;
	LINE_LIST list ;
	Uint32 *color ;
	Float y ;
	LINE_WORD *p ;
	Sint32 i ;

	if( key[1].on & KEY_B3 ) {
		if( key[1].on & KEY_UP ) EDIT_UP( stg_fade.r )
		if( key[1].on & KEY_DOWN ) EDIT_DOWN( stg_fade.r )
		if( key[1].on & KEY_RIGHT ) EDIT_UP( stg_fade.g )
		if( key[1].on & KEY_LEFT ) EDIT_DOWN( stg_fade.g )
		if( key[1].on & KEY_B1 ) EDIT_DOWN( stg_fade.b )
		if( key[1].on & KEY_B2 ) EDIT_UP( stg_fade.b )
	}
	else {
		if( key[1].on & KEY_B1 ) EDIT_DOWN( stg_ambient )
		if( key[1].on & KEY_B2 ) EDIT_UP( stg_ambient )
		if( key[1].on & KEY_UP ) stg_light_rx += ANG_STEP ;
		if( key[1].on & KEY_DOWN ) stg_light_rx -= ANG_STEP ;
		if( key[1].on & KEY_LEFT ) stg_light_ry += ANG_STEP ;
		if( key[1].on & KEY_RIGHT ) stg_light_ry -= ANG_STEP ;
	}

	nlPushMatrix( NULL ) ;
	mtx_load_d( &view_mtx ) ;
	from.x = fsca_sin( stg_light_ry ) * fsca_cos( stg_light_rx ) ;
	from.y = fsca_sin( stg_light_rx ) ;
	from.z = fsca_cos( stg_light_ry ) * fsca_cos( stg_light_rx ) ;
	from.x += cam_look_x ;
	from.y += cam_look_y ;
	from.z += cam_look_z ;
	to.x = cam_look_x ;
	to.y = cam_look_y ;
	to.z = cam_look_z ;
	nlLineSetThickness( 1.0f ) ;
	nlLineSetDiv( 32.0f ) ;
	nlSingleLine( &from, &to, COL_LIGHT ) ;
	to.x = from.x ;
	to.z = from.z ;
	nlSingleLine( &from, &to, COL_LINE ) ;
	to.x = cam_look_x ;
	to.z = cam_look_z ;
	y = from.y ;
	from.y = cam_look_y ;
	nlSingleLine( &from, &to, COL_LINE ) ;

	list.num = CIRCLE ;
	color = &list.color ;
	p = list.pos ;
	*color = COL_LINE ;
	for( i = CIRCLE ; i >= 0 ; i -- ) {		/* the circle's points, and the zero that ends the list */
		p->f = fsca_sin( ( Sint32 )( i * RAD( PI * 2.0f / CIRCLE ) ) ) ;
		( ++ p )->f = 0.0f ;
		p ++ ;
		p->f = fsca_cos( ( Sint32 )( i * RAD( PI * 2.0f / CIRCLE ) ) ) ;
		p ++ ;
	}
	p->i = 0 ;
	nlTranslate( cam_look_x, cam_look_y, cam_look_z ) ;
	nlMultiLine( &list ) ;

	from.y = y ;
	mtx_load_d( &view_mtx ) ;
	nlTranslate( from.x, from.y, from.z ) ;
	nlScale( 0.1f, 0.1f, 0.1f ) ;
	mtx_rot_y( stg_light_ry ) ;
	mtx_rot_x( DEG( 90 ) - stg_light_rx ) ;
	*color = COL_LIGHT ;
	nlMultiLine( &list ) ;
	nlPopMatrix( 1 ) ;

	if( 0 ) ;	/* forced */
	light_edit_back() ;
	nlLocate( 60, 38 ) ;
	nlPrintf( "amb    = %f\n", stg_ambient ) ;
	nlPrintf( "lxang  = %08lX\n", stg_light_rx ) ;
	nlPrintf( "lyang  = %08lX\n", stg_light_ry ) ;
	nlPrintf( "fade_r = %f\n", stg_fade.r ) ;
	nlPrintf( "fade_g = %f\n", stg_fade.g ) ;
	nlPrintf( "fade_b = %f\n", stg_fade.b ) ;
	if( key[0].trg & KEY_B2 ) return 0 ;
	return 1 ;
}

#pragma inline( stg_fog_clear, fade_color_set, stg_light_set )

void stg_fog_clear( void )
{
	Sint32 i ;

	for( i = 0 ; i < FOG_TBL_MAX ; ) fog_table[i ++] = 0.0f ;
	fog_color = 0x808080 ;
}

/* begin a stage */
static void stg_start( void )
{
	STG_LIGHT_INIT( 0.7f, 0, 0x1000, 1.0f, 1.0f, 1.0f ) ;
	stg_fog_clear() ;
	if( game_state != GS_SELECT ) stg_hit_set() ;
	( *stg_init_tbl[stg_no[stg_bank]] )( stg_bank ) ;
	stg_slot_now = stg_bank ;
	stg_no_now = stg_no[stg_bank] ;
	stg_disp.ready = 0 ;
	wind_init() ;
}

/* give the library the stage's light */
void stg_light_put( void )
{
	fade_color_set( stg_fade.r, stg_fade.g, stg_fade.b ) ;
	nlObjPutSetGlobalAmbience( stg_ambient ) ;
	stg_light.x = fsca_sin( stg_light_ry ) * fsca_cos( stg_light_rx ) ;
	stg_light.y = fsca_sin( stg_light_rx ) ;
	stg_light.z = fsca_cos( stg_light_ry ) * fsca_cos( stg_light_rx ) ;
	stg_light_set( &stg_light ) ;
}

/* the bits of a strip's parameters that the routines below set */
#define PCW_LIST( pcw )	( ( ( pcw ) >> 24 ) & 7 )	/* the list it is drawn in */
#define LIST_TRNSL		2			/* the translucent one */
#define PCW_VOLUME		0x40		/* volumes change it, */
#define PCW_SHADOW		0x80		/* and only as shadows */
#define TSP_SRC			29			/* where its blend's two halves are */
#define TSP_DST			26
#define TSP_BLEND		( ( 7 << TSP_SRC ) | ( 7 << TSP_DST ) )
#define TSP_FOG			( 3 << 22 )
#define TSP_FOG_TBL		( 0 << 22 )		/* the fog's table covers it, */
#define TSP_FOG_NONE	( 2 << 22 )		/* or no fog */
#define TSP_MIP_D		8			/* where its mip-maps' adjustment is */

/* how a model's translucent strips blend with what is behind them */
void obj_blend_set( Sint32 *obj, Sint32 src, Sint32 dst )
{
	STG_STRIP *p, *s ;
	Uint32 pcw ;

	if( OBJ_OFF( obj ) || OBJ_EMPTY( obj ) ) return ;
	p = OBJ_STRIP( obj ) ;
	do {
		s = p ;
		p = s + 1 ;
		if( PCW_LIST( s->pcw ) == LIST_TRNSL ) {
			s->tsp &= ~TSP_BLEND ;
			s->tsp |= ( src << TSP_SRC ) + ( dst << TSP_DST ) ;
		}
		STG_STRIP_SKIP( p, s ) ;
		pcw = p->pcw ;
	} while( pcw ) ;
}

/* how its first strip blends: src in the low half, dst in the high. Nothing calls it. */
Sint32 obj_blend_get( Sint32 *obj )
{
	STG_STRIP *p ;
	Uint32 tsp, src, dst ;

	if( OBJ_OFF( obj ) || OBJ_EMPTY( obj ) ) return ;		/* no value */
	p = OBJ_STRIP( obj ) ;
	tsp = p->tsp ;
	src = ( tsp >> TSP_SRC ) & 7 ;
	dst = ( ( tsp >> TSP_DST ) & 7 ) << 16 ;
	src |= dst ;
	return src ;
}

/* turn the light by the view, and give it to the library */
void stg_light_set( VECTOR *light )
{
	VECTOR v ;

	nlPushMatrix( NULL ) ;
	mtx_load( &view_mtx ) ;
	nlCalcVector( light, &v ) ;
	nlObjPutSetLightDirectionV( &v ) ;
	nlPopMatrix( 1 ) ;
}

/* whether the fog covers a model */
void obj_fog_set( Sint32 *obj, Sint32 on )
{
	STG_STRIP *p, *s ;
	Uint32 fog, pcw ;

	if( OBJ_OFF( obj ) || OBJ_EMPTY( obj ) ) return ;
	p = OBJ_STRIP( obj ) ;
	if( on == 0 ) fog = TSP_FOG_NONE ;
	else fog = TSP_FOG_TBL ;
	do {
		s = p ;
		p = s + 1 ;
		s->tsp = ( s->tsp & ~TSP_FOG ) | fog ;
		STG_STRIP_SKIP( p, s ) ;
		pcw = p->pcw ;
	} while( pcw ) ;
}

/* a fog that falls evenly along its table; the last entry comes out just below 0 */
void stg_fog_set( Float density, Uint32 color )
{
	Sint32 i ;

	fog_busy = 1 ;
	for( i = 0 ; i < FOG_TBL_MAX ; i ++ ) fog_table[i] = 1.0f - i * ( 1.0f / 127.0f ) ;
	fog_density = density ;
	fog_color = color ;
	fog_busy = 0 ;
}

/* empty, and nothing calls it */
void unk_0C0961B2( void )
{
}

/* move a model's textures, and keep how far they have gone within a turn */
void obj_uv_scroll( Sint32 *obj, Float u, Float v, STG_UV *uv )
{
	Uint32 *p, pcw ;
	STG_FLAG_F *q ;
	Sint32 n ;
	Float au, av, du, dv ;

	uv->u += u ;
	uv->v += v ;
	au = uv->u > 0.0f ? uv->u : 0.0f - uv->u ;
	av = uv->v > 0.0f ? uv->v : 0.0f - uv->v ;
	if( au > 2.0f ) {
		du = -( Sint32 )uv->u ;
		uv->u = nlFraction( uv->u ) ;
		du += u ;
	}
	else du = u ;
	if( av > 2.0f ) {
		dv = -( Sint32 )uv->v ;
		uv->v = nlFraction( uv->v ) ;
		dv += v ;
	}
	else dv = v ;
	p = ( Uint32 * )( obj + OBJ_HEAD ) ;
	while( ( pcw = *p ) ) {
		if( ( Sint32 )pcw < 0 ) p += STRIP_HEAD ;
		else {
			n = p[1] ;
			if( pcw & RUN_TRI ) n = n * 3 ;
			p += RUN_HEAD ;
			for( ; n ; n -- ) {
				if( *p & VTX_WHOLE ) {
					q = VTX_WORD( p, VTX_U ) ;
					q->f += du ;
					q ++ ;
					q->f += dv ;
					q->flag |= 1 ;
					p += VTX_SIZE ;
				}
				else p += VTX_REF ;
			}
		}
	}
}

/* a stage's number that the tables don't have */
#define STG_NO_BAD( no )	( ( no ) > STG_MAX - 1 || ( no ) < 0 )

/* how many walls can break */
Sint32 stg_wall_max( void )
{
	Sint32 no, n ;
	Sint32 ( *func )( void ) ;

	no = stg_no[stg_bank] ;
	n = 0 ;
	if( STG_NO_BAD( no ) ) return 0 ;
	func = wall_max_tbl[no] ;
	if( func ) n = ( *func )() ;
	return n ;
}

/* one of them as something to hit; returns 0 if there is none */
Sint32 stg_wall_get( Sint32 wall, WIN_HIT *p )
{
	Sint32 no ;

	no = stg_no[stg_bank] ;
	if( STG_NO_BAD( no ) ) return 0 ;
	if( p == NULL ) return 0 ;
	if( wall_get_tbl[no] == NULL ) return 0 ;
	return ( *wall_get_tbl[no] )( wall, p ) ;
}

/* whether one is broken */
Sint32 stg_wall_broken( Sint32 wall )
{
	Sint32 no ;

	no = stg_no[stg_bank] ;
	if( STG_NO_BAD( no ) ) return 0 ;
	if( wall_broken_tbl[no] == NULL ) return 0 ;
	return ( *wall_broken_tbl[no] )( wall ) ;
}

/* break one; returns 0 if it can't be */
Sint32 stg_wall_break( Sint32 wall )
{
	Sint32 no ;

	no = stg_no[stg_bank] ;
	if( STG_NO_BAD( no ) ) return 0 ;
	if( wall_broken_tbl[no] == NULL ) return 0 ;		/* not wall_break_tbl, but both are empty for the same stages */
	return ( *wall_break_tbl[no] )( wall ) ;
}

static Sint32 floor_kind_get( VECTOR *pos )
{
	return floor_kind( pos->x, pos->z ) ;
}

/* what the floor is made of at a place */
Sint32 stg_floor_kind( VECTOR *pos )
{
	Sint32 no ;

	no = stg_no[stg_bank] ;
	if( STG_NO_BAD( no ) ) return 0 ;
	return ( *floor_kind_tbl[no] )( pos ) ;
}

/* tell the stage something, and ask it: only stage 0 listens (STG_SET) */
Sint32 stg_set( STG_SET *p )
{
	Sint32 no ;

	no = stg_no[stg_bank] ;
	if( STG_NO_BAD( no ) ) return 0 ;
	if( stg_set_tbl[no] == NULL ) return 0 ;
	return ( *stg_set_tbl[no] )( p ) ;
}

Sint32 stg_get( STG_SET *p )
{
	Sint32 no ;

	no = stg_no[stg_bank] ;
	if( STG_NO_BAD( no ) ) return 0 ;
	if( stg_get_tbl[no] == NULL ) return 0 ;
	return ( *stg_get_tbl[no] )( p ) ;
}

/* how far the ground has fallen: stage 0's */
Float stg_ground_y( void )
{
	if( stg_no[stg_bank] != STG_WHITE_STORM ) return 0.0f ;
	return stg00_ground_y() ;
}

/* set the colour models are drawn in */
void fade_color_set( Float r, Float g, Float b )
{
	COLOR_F c ;

	if( mono_on ) {
		c.r = c.g = c.b = ( r + g + b ) * 0.33333333f ;
	}
	else {
		c.r = r * view_color.r ;
		c.g = g * view_color.g ;
		c.b = b * view_color.b ;
	}
	nlObjPutSetFadeColor( c.r, c.g, c.b ) ;
}

/* whether shadows fall on a model; returns 0 if it has no strips */
Sint32 obj_shadow_set( Sint32 *obj, Sint32 on )
{
	Uint32 *p, pcw ;
	Sint32 n, num ;

	if( OBJ_OFF( obj ) || OBJ_EMPTY( obj ) ) return 0 ;
	p = ( Uint32 * )( obj + OBJ_HEAD ) ;
	while( *p ) {
		if( ( Sint32 )*p < 0 ) {
			pcw = *p & ~( PCW_SHADOW | PCW_VOLUME ) ;
			if( on ) pcw |= PCW_SHADOW ;
			*p = pcw ;
			p += STRIP_HEAD ;
		}
		else {
			num = ( *p & RUN_TRI ) ? p[1] * 3 : p[1] ;
			p += RUN_HEAD ;
			for( n = num ; n > 0 ; n -- ) {
				if( *p & VTX_WHOLE ) p += VTX_SIZE ;
				else p += VTX_REF ;
			}
		}
	}
	return 1 ;
}

/* when a model's textures give way to their smaller copies: d is the hardware's 1 to 15, 0 the same as 1.
   Returns 0 if it has no strips. */
Sint32 obj_mipmap_set( Sint32 *obj, Sint32 d )
{
	Sint32 *p ;
	STG_STRIP *s ;
	Sint32 n, num ;

	d = d & 15 ;
	d = d ? d : 1 ;
	d = d << TSP_MIP_D ;
	if( OBJ_OFF( obj ) || OBJ_EMPTY( obj ) ) return 0 ;
	p = obj + OBJ_HEAD ;
	while( *p ) {
		if( *p < 0 ) {
			s = ( STG_STRIP * )p ;
			s->tsp &= ~( 15 << TSP_MIP_D ) ;
			s->tsp |= d ;
			p = ( Sint32 * )( s + 1 ) ;
			OBJ_STRIP_SKIP( p, s ) ;
		}
		else {
			num = ( *p & RUN_TRI ) ? p[1] * 3 : p[1] ;
			p += RUN_HEAD ;
			for( n = num ; n > 0 ; n -- ) {
				if( *p & VTX_WHOLE ) p += VTX_SIZE ;
				else p += VTX_REF ;
			}
		}
	}
	return 1 ;
}

void morph_off_clear( void )
{
	morph_off = 0 ;
}

/* morph_off is set in a tag battle's fight while tag_work is on, unless one of the two is dropping in
   for its partner */
void morph_off_set( void )
{
	if( game_mode == MODE_TAG ) {
		if( fight_stat == FS_PLAY || fight_stat == FS_END ) {
			if( tag_work.on ) {
				if( ( pl_info[0].act == ACT_JUMP && pl_info[0].move == MOVE_TAG_DROP ) || ( pl_info[1].act == ACT_JUMP && pl_info[1].move == MOVE_TAG_DROP ) ) morph_off = 0 ;
				else morph_off = 1 ;
			}
			else morph_off = 0 ;
		}
		else morph_off = 0 ;
	}
	else morph_off = 0 ;
}

/* the file a stage needs besides its own three, and where it goes */
#define PLUG_ADR	( ( void * )0xADE6ED40 )
#define IWA_ADR		( ( void * )0xADF21D00 )

void stg_parts_load( Sint32 stg )
{
	if( stg == STG_DANGER_ZONE ) file_load_start( PLUG_ADR, file_name[FILE_PLUG] ) ;
	else if( stg == STG_MIYAMA ) file_load_start( IWA_ADR, file_name[FILE_IWA] ) ;
}

#define MONO_WAIT	0x4000		/* pixels a frame */
#define MONO_CHR	1
#define MONO_STG	2
#define MONO_EFC	0
#define MONO_NONE	0xFF

#pragma inline( stg_obj_mono )
static void stg_obj_mono( Sint32 slot, MODEL_FILE *f )
{
	Sint32 **obj ;
	Sint32 i ;

	obj = stg_obj[slot] ;
	for( i = f->obj_num ; i ; i -- ) {
		obj_mono( *obj ) ;
		obj ++ ;
	}
}

/* make a stage's models and textures black and white. The addresses are where chr_load.c puts each slot's
   file, here and in the two routines like this one below. */
void stg_mono( Sint32 slot )
{
	MODEL_FILE *file[STG_SLOT_MAX] = { ( MODEL_FILE * )0x0C6A0000, ( MODEL_FILE * )0x0C820000 } ;
	MODEL_FILE *f ;

	if( !mono_on ) return ;
	mono_cnt = 0 ;
	mono_wait = MONO_STG ;
	f = file[slot] ;
	stg_obj_mono( slot, f ) ;
	tex_mono( &stg_thd[slot][0], f ) ;
	mono_wait = MONO_NONE ;
}

/* a texture's pixels made grey: three formats */
#pragma inline( mono_1555 )
static Uint16 mono_1555( Uint16 c )
{
	Uint16 r, g, b, y ;

	r = ( c >> 10 ) & 31 ;
	g = ( c >> 5 ) & 31 ;
	b = c & 31 ;
	y = ( r + g + b ) / 3 ;
	c = ( c & 0x8000 ) | ( y << 10 ) | ( y << 5 ) | y ;
	return c ;
}

#pragma inline( mono_565 )
static Uint16 mono_565( Uint16 c )
{
	Uint32 r, g, b, y, d ;

	r = ( c >> 10 ) & 62 ;
	g = ( c >> 5 ) & 63 ;
	b = ( c << 1 ) & 63 ;
	y = ( r + g + b ) / 3 ;
	d = ( ( y & 62 ) << 10 ) | ( y << 5 ) | ( y >> 1 ) ;
	return d ;
}

#pragma inline( mono_4444 )
static Uint16 mono_4444( Uint16 c )
{
	Uint16 r, g, b, y ;

	r = ( c >> 8 ) & 15 ;
	g = ( c >> 4 ) & 15 ;
	b = c & 15 ;
	y = ( r + g + b ) / 3 ;
	c = ( c & 0xF000 ) | ( y << 8 ) | ( y << 4 ) | y ;
	return c ;
}

/* the count of pixels since the last wait starts again */
#define MONO_CLEAR()	do { mono_cnt = 0 ; } while( 0 )

/* all of a texture by one of them, giving the CPU back every MONO_WAIT pixels. clear starts the count again. */
#define MONO_LOOP( func, clear ) \
	while( n ) { \
		if( n < MONO_WAIT ) { \
			for( i = n ; i ; i -- ) { \
				*p = func( *p ) ; \
				p ++ ; \
			} \
			mono_cnt += n ; \
			n = 0 ; \
		} \
		else { \
			for( i = MONO_WAIT ; i ; i -- ) { \
				*p = func( *p ) ; \
				p ++ ; \
			} \
			clear ; \
			if( load.no_sleep != 1 && mono_wait ) task_sleep( 1 ) ; \
			n -= MONO_WAIT ; \
		} \
	}

#define TEX_1555	0
#define TEX_565		1
#define TEX_4444	2

static void mono_twiddle( Uint32 adr, Sint16 w, Sint16 h, Uint8 type )
{
	Uint16 *p ;
	Uint32 n, i ;
	Uint32 kind ;

	kind = type ;
	n = w * h ;
	p = ( Uint16 * )adr ;
	cache_invalidate( ( void * )adr, n * 2 ) ;
	switch( kind ) {
	case TEX_1555:
		MONO_LOOP( mono_1555, mono_cnt = 0 )
		break ;
	case TEX_565:
		MONO_LOOP( mono_565, mono_cnt = 0 )
		break ;
	case TEX_4444:
		MONO_LOOP( mono_4444, mono_cnt = 0 )
		break ;
	}
	n = w * h ;
	cache_purge( adr, n * 2 ) ;
}

/* a compressed texture: only its book of 256 blocks of four pixels */
static void mono_vq( Uint32 adr, Sint16 w, Sint16 h, Uint8 type )
{
	Uint16 *p ;
	Uint32 i, n ;
	Uint32 kind ;

	kind = type ;
	n = 256 * 4 ;
	cache_invalidate( ( void * )adr, n * 2 ) ;
	p = ( Uint16 * )adr ;
	switch( kind ) {
	case TEX_1555:
		for( i = 256 * 4 ; i ; i -- ) {
			*p = mono_1555( *p ) ;
			p ++ ;
		}
		mono_cnt += n ;
		break ;
	case TEX_565:
		for( i = 256 * 4 ; i ; i -- ) {
			*p = mono_565( *p ) ;
			p ++ ;
		}
		mono_cnt += n ;
		break ;
	case TEX_4444:
		for( i = 256 * 4 ; i ; i -- ) {
			*p = mono_4444( *p ) ;
			p ++ ;
		}
		mono_cnt += n ;
		break ;
	}
	cache_purge( adr, 256 * 4 * 2 ) ;
}

/* a texture and its smaller copies. The cache is written back for the first w * h pixels only. */
static void mono_mipmap( Uint32 adr, Sint16 w, Sint16 h, Uint8 type )
{
	Uint16 *p ;
	Uint32 n, i ;
	Uint32 kind ;
	Sint32 x, y ;

	kind = type ;
	x = w ;
	y = h ;
	n = 0 ;
	while( x != 1 && y != 1 ) {
		n += x * y ;
		x /= 2 ;
		y /= 2 ;
	}
	n = n + 4 ;
	cache_invalidate( ( void * )adr, n * 2 ) ;
	p = ( Uint16 * )adr ;
	switch( kind ) {
	case TEX_1555:
		MONO_LOOP( mono_1555, MONO_CLEAR() )
		break ;
	case TEX_565:
		MONO_LOOP( mono_565, MONO_CLEAR() )
		break ;
	case TEX_4444:
		MONO_LOOP( mono_4444, MONO_CLEAR() )
		break ;
	}
	n = w * h ;
	cache_purge( adr, n * 2 ) ;
}

#pragma inline( chr_obj_mono )
static void chr_obj_mono( Sint32 slot, MODEL_FILE *f )
{
	Sint32 **obj ;
	Sint32 i ;

	obj = chr_obj[slot] ;
	for( i = f->obj_num ; i ; i -- ) {
		obj_mono( *obj ) ;
		obj ++ ;
	}
}

/* make a fighter's black and white */
void chr_mono( Sint32 slot )
{
	MODEL_FILE *file[CHR_SLOT_MAX] = { ( MODEL_FILE * )0x0D800000, ( MODEL_FILE * )0x0D8E0000, ( MODEL_FILE * )0x0D9C0000, ( MODEL_FILE * )0x0DAA0000 } ;
	MODEL_FILE *f ;

	if( !mono_on ) return ;
	mono_cnt = 0 ;
	mono_wait = MONO_CHR ;
	f = file[slot] ;
	chr_obj_mono( slot, f ) ;
	tex_mono( &chr_thd[slot][0], f ) ;
	mono_wait = MONO_NONE ;
}

/* put a stage's own file right once loaded */
void stg_dat_fix( Sint32 stg, Sint32 slot )
{
	if( stg == STG_WHITE_STORM ) stg00_dat_fix( slot ) ;
}

/* a model's colours */
static void obj_mono( Sint32 *obj )
{
	STG_STRIP *s ;
	Sint32 *p, *v ;
	Uint32 n ;
	STG_FLAG_F c[3] ;

	p = obj + OBJ_HEAD ;
	while( *p ) {
		s = ( STG_STRIP * )p ;
		c[0] = s->color[0] ;
		c[1] = s->color[1] ;
		c[2] = s->color[2] ;
		c[0].f = ( c[0].f + c[1].f + c[2].f ) * 0.33333333f ;
		s->color[0] = c[0] ;
		s->color[1] = c[0] ;
		s->color[2] = c[0] ;
		c[0] = s->offset[0] ;
		c[1] = s->offset[1] ;
		c[2] = s->offset[2] ;
		c[0].f = ( c[0].f + c[1].f + c[2].f ) * 0.33333333f ;
		s->offset[0] = c[0] ;
		s->offset[1] = c[0] ;
		s->offset[2] = c[0] ;
		if( s->shade == STRIP_SHADE_VTX ) {
			v = p + STRIP_HEAD ;
			while( *v ) {
				if( *v & RUN_STRIP ) {
					n = v[1] ;
					v += RUN_HEAD ;
					for( ; n ; n -- ) {
						if( vtx_mono( v ) ) v += VTX_SIZE ;
						else v += VTX_REF ;
					}
				}
				else if( *v & RUN_TRI ) {
					n = v[1] ;
					v += RUN_HEAD ;
					for( ; n ; n -- ) {
						if( vtx_mono( v ) ) v += VTX_SIZE ;
						else v += VTX_REF ;
						if( vtx_mono( v ) ) v += VTX_SIZE ;
						else v += VTX_REF ;
						if( vtx_mono( v ) ) v += VTX_SIZE ;
						else v += VTX_REF ;
					}
				}
				else break ;
				if( *v < 0 ) break ;
			}
		}
		p = ( Sint32 * )( s + 1 ) ;
		OBJ_STRIP_SKIP( p, s ) ;
	}
}

/* a colour as the hardware takes it */
typedef struct COLOR_B {
	Uint8	b, g, r, a;
} COLOR_B;

/* a vertex's colour; returns 0 for a reference to one before */
static Sint32 vtx_mono( Sint32 *p )
{
	COLOR_B *c ;
	Uint32 y ;

	if( *p & VTX_WHOLE ) {
		c = ( COLOR_B * )( p + 4 ) ;
		y = ( Uint8 )( ( Uint32 )( c->r + c->g + c->b ) / 3 ) ;
		c->r = y ;
		c->g = y ;
		c->b = y ;
		return 1 ;
	}
	return 0 ;
}

#pragma inline( efc_obj_mono )
static void efc_obj_mono( MODEL_FILE *f )
{
	Sint32 **obj ;
	Sint32 i ;

	obj = efc_obj ;
	for( i = f->obj_num ; i ; i -- ) {
		obj_mono( *obj ) ;
		obj ++ ;
	}
}

/* make the effects' black and white, at once */
void efc_mono( void )
{
	MODEL_FILE *f ;

	if( !mono_on ) return ;
	mono_wait = MONO_EFC ;
	f = ( MODEL_FILE * )0x0C9A0000 ;
	efc_obj_mono( f ) ;
	tex_mono( efc_thd, f ) ;
	mono_wait = MONO_NONE ;
}

/* a file's textures. Those with a palette are left as they are. */
static void tex_mono( NLthd *thd, MODEL_FILE *file )
{
	Sint32 i, kind ;

	for( i = file->tex_num ; i ; i -- ) {
		kind = ( Sint32 )thd->type >> 8 ;
		switch( kind ) {
		case TYPE_TWID:
			mono_twiddle( thd->address, thd->width, thd->height, thd->type ) ;
			break ;
		case TYPE_TWID_MM:
			mono_mipmap( thd->address, thd->width, thd->height, thd->type ) ;
			break ;
		case TYPE_VQ:
		case TYPE_VQ_MM:
			mono_vq( thd->address, thd->width, thd->height, thd->type ) ;
			break ;
		case TYPE_PAL4:
			break ;
		case TYPE_PAL4_MM:
			break ;
		case TYPE_PAL8:
			break ;
		case TYPE_PAL8_MM:
			break ;
		case TYPE_RECT:
			mono_twiddle( thd->address, thd->width, thd->height, thd->type ) ;
			break ;
		case TYPE_RECT_MM:
			mono_mipmap( thd->address, thd->width, thd->height, thd->type ) ;
			break ;
		case TYPE_STRIDE:
			mono_twiddle( thd->address, thd->width, thd->height, thd->type ) ;
			break ;
		case TYPE_STRIDE_MM:
			mono_mipmap( thd->address, thd->width, thd->height, thd->type ) ;
			break ;
		case TYPE_TWID_RECT:
			mono_twiddle( thd->address, thd->width, thd->height, thd->type ) ;
		}
		if( mono_cnt >= MONO_WAIT ) {
			mono_cnt = 0 ;
			if( load.no_sleep != 1 && mono_wait ) task_sleep( 1 ) ;
		}
		thd ++ ;
	}
}
