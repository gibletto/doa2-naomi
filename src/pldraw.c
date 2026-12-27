/* The task that draws the fighters: it sets a slot up when another character is loaded in it, and
   draws both fighters and a tag battle's partners each frame. Then the tools that look for a colour
   in a character's models and change it. */
#include "types.h"
#include "pldraw.h"
#include "sega.h"
#include "chr_id.h"
#include "task.h"
#include "gamenow.h"
#include "player.h"
#include "model.h"
#include "partner.h"
#include "plmorph.h"
#include "plwork.h"
#include "modelobj.h"
#include "chr_load.h"
#include "poseeff.h"
#include "strip.h"
#include "shadow.h"
#include "plsway.h"

SLOT_DRAW slot_draw[CHR_SLOT_MAX] ;
Uint8 draw_bone[CHR_SLOT_MAX][BONE_MAX] ;
Uint8 draw_shadow[CHR_SLOT_MAX][BONE_MAX] ;
Uint8 unk_0C2C2C40[CHR_SLOT_MAX][BONE_MAX] ;
Uint8 draw_extra[CHR_SLOT_MAX][EXTRA_MAX] ;
Uint8 draw_eye[CHR_SLOT_MAX][2] ;
Uint8 draw_odd ;
#pragma aligndata8( env_mtx )
MATRIX env_mtx ;
SHINE_TBL *chr_shine[CHR_SLOT_MAX] ;
Uint32 swap_tex_adr[CHR_SLOT_MAX][TEX_SWAP_MAX][2] ;
#define DRAW_STAT_NONE	0xFF
static Uint8 draw_stat_old ;		/* fight_stat a frame before, DRAW_STAT_NONE at the start */
static Uint8 mode_reset ;			/* the slots were cleared as fight_stat last changed */

Uint32 **model_part_tbl[COTINA + 1] = {
	part_zack, part_tina, part_jannlee, part_ein, part_hayabusa, part_kasumi, part_genfu, part_helena,
	part_leon, part_bass, part_mam, NULL, part_leifang, part_ayane, part_wakabass, NULL, part_roland,
	part_bankotsubou, NULL,
} ;

/* where each slot's models are loaded */
static MODEL_FILE *model_file[CHR_SLOT_MAX] = {
	( MODEL_FILE * )0xD800000, ( MODEL_FILE * )0xD8E0000, ( MODEL_FILE * )0xD9C0000, ( MODEL_FILE * )0xDAA0000,
} ;

static void slot_ck( void ) ;
static void waiter_draw( void ) ;

void pl_draw_task( void )
{
	slot_draw_init() ;
	morph_init() ;
	draw_stat_old = DRAW_STAT_NONE ;
	while( 1 ) {
		task_sleep( 1 ) ;
		slot_ck() ;
		shadow_level_set() ;
		morph_main() ;
		pl_put( 0 ) ;
		pl_put( 1 ) ;
		waiter_draw() ;
		if( tag_work.on != 0 ) partner_draw() ;
		pose_eff_main( 0 ) ;
		pose_eff_main( 1 ) ;
		pose_eff_main( TAG_MODEL ) ;
		if( game_hold == 0 ) draw_odd ^= 1 ;
	}
}

/* set up the slots that hold another character, or another costume, than they did */
static void slot_ck( void )
{
	SLOT_DRAW *w ;
	PL_INFO *p ;
	Sint32 pl, slot, no, set ;

	set = 0 ;
	for( pl = 0 ; pl <= 1 ; pl ++ ) {
		p = &pl_info[pl] ;
		slot = p->slot ;
		no = slot >> 1 ;
		w = &slot_draw[slot] ;
		if( chr_ready[pl][no] || w->chr != p->chr || w->costume != p->costume ) {
			w->chr = p->chr ;
			w->costume = p->costume ;
			chr_ready[pl][no] = 0 ;
			slot_draw_set( pl, slot ) ;
			set = 1 ;
		}
	}
	if( fight_stat == FS_LOAD ) partner_init() ;
	if( tag_work.on ) {
		slot = tag_work.slot ;
		no = slot >> 1 ;
		w = &slot_draw[slot] ;
		if( chr_ready[tag_work.pl][no] || w->chr != tag_work.chr || w->costume != tag_work.costume ) {
			w->chr = tag_work.chr ;
			w->costume = tag_work.costume ;
			chr_ready[tag_work.pl][no] = 0 ;
			slot_draw_set( TAG_MODEL, slot ) ;
			set = 1 ;
		}
	}
	if( set ) slot_draw_end() ;
	if( draw_stat_old != fight_stat ) {
		if( fight_stat == FS_LOAD || draw_stat_old == DRAW_STAT_NONE || ( fight_stat == FS_START && mode_reset == 0 ) ) {
			slot_draw_reset() ;
			mode_reset = 1 ;
		}
		else mode_reset = 0 ;
		if( fight_stat == FS_PLAY && ( draw_stat_old == FS_REPLAY || draw_stat_old == FS_END ) ) pose_eff_init() ;
		draw_stat_old = fight_stat ;
	}
}

/* what a fighter's partner needs while it waits: all but the one that comes in */
static void waiter_draw( void )
{
	PL_INFO *p ;
	Sint32 pl, in ;

	if( game_mode == MODE_TAG ) {
		if( tag_work.state ) in = tag_work.pl ;
		else in = -1 ;
		for( p = pl_info, pl = 0 ; pl <= 1 ; pl ++, p ++ ) {
			if( pl != in && p->disp ) sway_main_wait( pl, p->slot ^ 2, bone_mtx[pl] ) ;
		}
	}
}

void tag_draw_ck( void )
{
	if( tag_work.on != 0 ) partner_draw() ;
}

#pragma inline( model_num_get )
Sint32 model_num_get( Sint32 slot )
{
	return model_file[slot]->obj_num ;
}

Uint32 model_tex_get( Sint32 slot )
{
	return model_file[slot]->tex ;
}

/* the added colour of a model's strip no */
static void strip_color_get( Sint32 *obj, Sint32 no, Sint32 *color )
{
	Sint32 i ;

	obj += OBJ_HEAD ;
	for( i = 0 ; i <= no && *obj ; i ++ ) {
		color[0] = obj[STRIP_OFFSET] ;
		color[1] = obj[STRIP_OFFSET + 1] ;
		color[2] = obj[STRIP_OFFSET + 2] ;
		STRIP_NEXT( obj ) ;
	}
}

/* new colours and shading for the strips of a model whose added colour is key */
static void strip_color_set( Sint32 *obj, Sint32 no, Float *color, Sint32 *key, Sint32 shade )
{
	obj += OBJ_HEAD ;
	while( *obj ) {
		if( obj[STRIP_OFFSET] == key[0] && obj[STRIP_OFFSET + 1] == key[1] && obj[STRIP_OFFSET + 2] == key[2] ) {
			STRIP_F( obj )[STRIP_AMBIENT] = color[0] ;
			STRIP_F( obj )[STRIP_COLOR] = color[1] ;
			STRIP_F( obj )[STRIP_COLOR + 1] = color[2] ;
			STRIP_F( obj )[STRIP_COLOR + 2] = color[3] ;
			STRIP_F( obj )[STRIP_OFFSET] = color[4] ;
			STRIP_F( obj )[STRIP_OFFSET + 1] = color[5] ;
			STRIP_F( obj )[STRIP_OFFSET + 2] = color[6] ;
			obj[STRIP_SHADE] = shade ;
		}
		STRIP_NEXT( obj ) ;
	}
}

/* new colours in all of a character's models but the last, for the strips that are like strip no of model
   obj_no */
void model_color_set( Sint32 slot, Float *color, Sint32 obj_no, Sint32 no, Sint32 shade )
{
	Sint32 key[3] ;
	Sint32 *obj ;
	Sint32 i, max ;

	max = model_num_get( slot ) - 1 ;
	if( obj_no > max ) obj_no = max ;
	obj = chr_obj[slot][obj_no] ;
	strip_color_get( obj, no, key ) ;
	for( i = 0 ; i < max ; i ++ ) {
		obj = chr_obj[slot][i] ;
		strip_color_set( obj, no, color, key, shade ) ;
	}
}

/* new colours for the strips like strip no in model obj_no alone */
void model_color_set_one( Sint32 slot, Float *color, Sint32 obj_no, Sint32 no, Sint32 shade )
{
	Sint32 key[3] ;
	Sint32 *obj ;
	Sint32 max ;

	max = model_num_get( slot ) - 1 ;
	if( obj_no > max ) obj_no = max ;
	obj = chr_obj[slot][obj_no] ;
	strip_color_get( obj, no, key ) ;
	strip_color_set( obj, no, color, key, shade ) ;
}

/* new colours for strip no of model obj_no alone */
void model_strip_color_set( Sint32 slot, Float *color, Sint32 obj_no, Sint32 no, Sint32 shade )
{
	Sint32 *obj ;
	Sint32 i, max ;

	max = model_num_get( slot ) ;
	if( obj_no < max ) {
		obj = chr_obj[slot][obj_no] + OBJ_HEAD ;
		for( i = 0 ; i <= no && *obj ; i ++ ) {
			if( i == no ) {
				STRIP_F( obj )[STRIP_AMBIENT] = color[0] ;
				STRIP_F( obj )[STRIP_COLOR] = color[1] ;
				STRIP_F( obj )[STRIP_COLOR + 1] = color[2] ;
				STRIP_F( obj )[STRIP_COLOR + 2] = color[3] ;
				STRIP_F( obj )[STRIP_OFFSET] = color[4] ;
				STRIP_F( obj )[STRIP_OFFSET + 1] = color[5] ;
				STRIP_F( obj )[STRIP_OFFSET + 2] = color[6] ;
				obj[STRIP_SHADE] = shade ;
				break ;
			}
			STRIP_NEXT( obj ) ;
		}
	}
}

/* let both sides of a model's triangles be seen */
void model_cull_off( Sint32 slot, Sint32 obj_no )
{
	Sint32 *p ;
	Sint32 n ;

	if( obj_no < model_num_get( slot ) ) {
		p = chr_obj[slot][obj_no] ;
		p += OBJ_HEAD ;
		while( *p ) {
			if( *p < 0 ) {
				p += STRIP_HEAD ;
				continue ;
			}
			*p = ( *p & ~3 ) | CULL_SMALL ;
			n = p[1] ;
			if( *p & RUN_TRI ) n *= 3 ;
			p += RUN_HEAD ;
			while( n > 0 ) {
				if( *p & VTX_WHOLE ) p += VTX_SIZE ;
				else p += VTX_REF ;
				n -- ;
			}
		}
	}
}
