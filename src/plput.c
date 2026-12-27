/* Drawing one fighter: its bones' models and its eyes, with the light's play on a character that shines;
   and the textures and colours that change as it fights. */
#include "types.h"
#include "matrix.h"
#include "sega.h"
#include "chr_id.h"
#include "gamenow.h"
#include "model.h"
#include "modelobj.h"
#include "motion.h"
#include "plmorph.h"
#include "pldraw.h"
#include "plsway.h"
#include "conte.h"
#include "skintone.h"
#include "poseeff.h"
#include "camera.h"
#include "light.h"
#include "screen.h"
#include "strip.h"
#include "shadow.h"

void env_draw( Sint32 slot, MATRIX *mtx ) ;
static void env_put( Sint32 slot, Sint32 *obj, Sint32 shine ) ;
static void hand_shine_ck( Sint32 pl, Sint32 slot ) ;

void pl_put( Sint32 pl )
{
	MATRIX *mtx ;
	Sint32 slot ;

	if( pl_info[pl].disp ) {
		slot = pl_info[pl].slot ;
		mtx = bone_mtx[pl] ;
		if( slot_draw[slot].swap != 0 ) tex_swap_main( slot ) ;
		if( slot_draw[slot].light != SL_NONE ) env_draw( slot, mtx ) ;
		tone_put( slot ) ;
		if( !conte_on || conte_fight ) light_pl_put( pl ) ;
		hand_shine_ck( pl, slot ) ;
		sway_main( pl, slot, mtx ) ;
		env_part_put( slot, mtx ) ;
		bone_put( slot, mtx ) ;
		eye_put( slot, mtx ) ;
		shadow_put( pl ) ;
	}
}

void bone_put( Sint32 slot, MATRIX *mtx )
{
	void ( *put )( Sint32 *obj ) ;
	Sint32 **obj ;
	Uint8 *no ;
	Sint32 i ;

	no = draw_bone[slot] ;
	if( *no == PART_NONE ) return ;
	obj = chr_obj[slot] ;
	put = mlt_on ? obj_put_ml : obj_put_lit ;
	for( i = 0 ; i < BONE_MAX ; i ++ ) {
		mtx_load_d( &view_mtx ) ;
		mtx_mul_d( mtx ) ;
		( *put )( obj[*no] ) ;
		mtx ++ ;
		no ++ ;
	}
}

void eye_put( Sint32 slot, MATRIX *mtx )
{
	void ( *put )( Sint32 *obj ) ;
	Sint32 **obj ;
	Uint8 *no ;
	Sint32 i ;

	no = draw_eye[slot] ;
	if( *no == PART_NONE ) return ;
	obj = chr_obj[slot] ;
	mtx = mtx + BONE_EYE ;
	if( mlt_on != 0 ) put = obj_put_ml ;
	else put = obj_put_lit ;
	for( i = 0 ; i < 2 ; i ++ ) {
		mtx_load_d( &view_mtx ) ;
		nlMultiMatrix( mtx ) ;
		( *put )( obj[*no] ) ;
		mtx ++ ;
		no ++ ;
	}
}

/* give the models' textures the light's play, as they stand. now is which of SHINE_TBL's two colours they
   change to, from 1; 0 as long as the shine stays as it is */
void env_draw( Sint32 slot, MATRIX *mtx )
{
	Sint32 **obj ;
	ENV_PART *p ;
	Uint8 *no ;
	Sint32 i, now ;

	no = draw_bone[slot] ;
	obj = chr_obj[slot] ;
	now = 0 ;
	switch( slot_draw[slot].light ) {
	case SL_OFF :
		if( pl_shine[slot] == SHINE_EFF ) {
			now = 1 ;
			slot_draw[slot].light = SL_ON ;
		}
		break ;

	case SL_ON :
		if( pl_shine[slot] != SHINE_EFF ) {
			now = 2 ;
			slot_draw[slot].light = SL_OFF ;
		}
		break ;
	}
	mtx_load_d( &view_mtx ) ;
	nlQuickInvertMatrix() ;
	mtx_store_d( &env_mtx ) ;
	for( i = 0 ; i < BONE_MAX ; i ++ ) {
		mtx_load_d( &env_mtx ) ;
		mtx_mul_d( mtx ) ;
		env_put( slot, obj[*no], now ) ;
		mtx ++ ;
		no ++ ;
	}
	mtx -= BONE_MAX ;
	for( p = env_part[slot], i = ENV_MAX ; i > 0 && p->obj ; i --, p ++ ) {
		mtx_load_d( &env_mtx ) ;
		mtx_mul_d( &mtx[p->bone] ) ;
		env_put( slot, p->obj, now ) ;
	}
}

/* one model's, and the colour of the texture that shines */
static void env_put( Sint32 slot, Sint32 *obj, Sint32 shine )
{
	SHINE_TBL *tbl ;
	Float *color ;

	tbl = chr_shine[slot] ;
	nlObjPutCheapEnvMap( obj ) ;
	if( shine > 0 && !mono_on ) {
		color = tbl->color[shine - 1] ;
		obj += OBJ_HEAD ;
		while( *obj ) {
			if( obj[STRIP_TEX_NO] == tbl->tex ) {
				STRIP_F( obj )[STRIP_OFFSET] = color[0] ;
				STRIP_F( obj )[STRIP_OFFSET + 1] = color[1] ;
				STRIP_F( obj )[STRIP_OFFSET + 2] = color[2] ;
			}
			STRIP_NEXT( obj ) ;
		}
	}
}

/* a slot's character shines, in tbl's colours */
void chr_shine_set( Sint32 slot, SHINE_TBL *tbl )
{
	slot_draw[slot].light = SL_OFF ;
	chr_shine[slot] = tbl ;
}

/* change a slot's textures for the others, or back */
void tex_swap_main( Sint32 slot )
{
	TEX_SWAP *t ;
	Sint32 *obj ;
	STG_STRIP *s ;
	Sint32 i, k, back ;

	switch( slot_draw[slot].swap ) {
	case SWAP_SCENE :
		if( !conte_on || conte_fight ) return ;
		if( !conte_tex_swap ) return ;
		slot_draw[slot].swap |= SWAP_DONE ;
		back = 0 ;
		break ;

	case SWAP_SCENE | SWAP_DONE :
		if( !conte_tex_swap ) {
			slot_draw[slot].swap ^= SWAP_DONE ;
			back = 1 ;
			break ;
		}
		return ;

	case SWAP_ALWAYS :
		slot_draw[slot].swap |= SWAP_DONE ;
		back = 0 ;
		break ;

	case SWAP_ALWAYS | SWAP_DONE :
		return ;

	default :
		return ;
	}
	t = slot_draw[slot].swap_tbl ;
	for( i = 0 ; i < t[TEX_SWAP_OBJ_NUM] ; i ++ ) {
		if( t[TEX_SWAP_OBJ] + i == t[TEX_SWAP_SKIP] ) continue ;
		obj = chr_obj[slot][t[TEX_SWAP_OBJ] + i] + OBJ_HEAD ;
		while( *obj ) {
			s = ( STG_STRIP * )obj ;
			for( k = 0 ; k < t[TEX_SWAP_TEX_NUM] ; k ++ ) {
				if( obj[STRIP_TEX_NO] == TEX_SWAP_TEX( t, k )[0] ) {
					if( swap_tex_adr[slot][k][0] == -1 ) swap_tex_adr[slot][k][0] = s->tcw & STG_TEX_ADR ;
					if( back == 0 ) s->tcw = swap_tex_adr[slot][k][1] | ( s->tcw & ~STG_TEX_ADR ) ;
					else if( back == 1 ) s->tcw = swap_tex_adr[slot][k][0] | ( s->tcw & ~STG_TEX_ADR ) ;
					break ;
				}
			}
			STRIP_NEXT( obj ) ;
		}
	}
}

/* find where the textures are that a slot's character changes, in the model that has them all */
void tex_swap_set( Sint32 slot, TEX_SWAP *tbl )
{
	Sint32 *obj ;
	STG_STRIP *s ;
	Sint32 i ;

	slot_draw[slot].swap_tbl = tbl ;
	slot_draw[slot].swap = tbl[TEX_SWAP_STATE] ;
	obj = chr_obj[slot][tbl[TEX_SWAP_SKIP]] + OBJ_HEAD ;
	for( i = 0 ; i < TEX_SWAP_MAX ; i ++ ) {
		swap_tex_adr[slot][i][1] = -1 ;
		swap_tex_adr[slot][i][0] = -1 ;
	}
	while( *obj ) {
		s = ( STG_STRIP * )obj ;
		for( i = 0 ; i < tbl[TEX_SWAP_TEX_NUM] ; i ++ ) {
			if( obj[STRIP_TEX_NO] == TEX_SWAP_TEX( tbl, i )[0] ) {
				swap_tex_adr[slot][i][0] = s->tcw & STG_TEX_ADR ;
				break ;
			}
			if( obj[STRIP_TEX_NO] == TEX_SWAP_TEX( tbl, i )[1] ) {
				swap_tex_adr[slot][i][1] = s->tcw & STG_TEX_ADR ;
				break ;
			}
		}
		STRIP_NEXT( obj ) ;
	}
}

/* how a fighter shines: by the shapes of its hands, on the select screen, by a pose effect or a scene */
static void hand_shine_ck( Sint32 pl, Sint32 slot )
{
	Uint8 *shine ;
	Sint32 chr, hand, hand2 ;

	chr = pl_info[pl].chr ;
	hand = hand_shape[pl][0] ;
	hand2 = hand_shape[pl][1] ;
	shine = &pl_shine[slot] ;
	*shine = SHINE_NONE ;
	switch( chr ) {
	case HELENA :
		if( hand == HAND_HELENA_HOLD || hand2 == HAND_HELENA_HOLD ) pl_shine[slot] = SHINE_HOLD ;
		if( hand == HAND_HELENA_OPEN || hand2 == HAND_HELENA_OPEN ) pl_shine[slot] = SHINE_OPEN ;
		if( hand == HAND_HELENA_SHUT || hand2 == HAND_HELENA_SHUT ) pl_shine[slot] = SHINE_SHUT ;
		break ;

	case HAYABUSA :
		if( hand == HAND_HOLD ) pl_shine[slot] = SHINE_HOLD ;
		else if( hand == HAND_HOLD2 ) pl_shine[slot] = SHINE_HOLD ;
		break ;

	case KASUMI :
		if( hand == HAND_HOLD ) pl_shine[slot] = SHINE_HOLD ;
		else if( hand == HAND_HOLD2 ) pl_shine[slot] = SHINE_HOLD2 ;
		break ;

	case BANKOTSUBOU : {
		if( hand2 == HAND_BANKOTSUBOU_HOLD ) pl_shine[slot] = SHINE_HOLD ;
		if( conte_on && !conte_fight ) if( conte_tex_swap ) pl_shine[slot] = SHINE_SCENE ;
		break ;
	}

	case GENFU :
		if( game_state == GS_SELECT ) pl_shine[slot] = SHINE_SELECT ;
		break ;

	case BASS :
	case ZACK :
		if( pose_eff_shine_ck( pl, EFF_SHINE ) ) pl_shine[slot] = SHINE_EFF ;
		if( conte_on && !conte_fight ) if( conte_tex_swap ) pl_shine[slot] = SHINE_SCENE ;
		break ;
	}
}
