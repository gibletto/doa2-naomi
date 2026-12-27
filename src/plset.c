/* Setting a data slot up for the character loaded in it: which of its models goes on each bone, and
   the tables of what else it needs. */
#include "types.h"
#include "player.h"
#include "partner.h"
#include "pldraw.h"
#include "plsway.h"
#include "skintone.h"
#include "poseeff.h"
#include "shadow.h"

/* what an entry of a character's part list is */
enum {
	KIND_LIST, KIND_ENV, KIND_MOVE, KIND_SWAP, KIND_SHINE
};

/* the list the parts go in: PART_FC's are passed over, PART_FD's kept but never read, and nothing picks the last */
enum {
	TO_BONE, TO_FC, TO_SHADOW, TO_FD, TO_EXTRA, TO_EYE, TO_NONE
};

static void part_set( Sint32 slot, Sint32 chr, Sint32 costume ) ;

/* no character in any slot */
void slot_draw_init( void )
{
	SLOT_DRAW *w ;
	Sint32 i ;

	for( i = 0 ; i < CHR_SLOT_MAX ; i ++ ) {
		w = &slot_draw[i] ;
		w->chr = 0xFF ;
		w->costume = 0xFF ;
		w->swap = 0 ;
		pl_shine[i] = 0 ;
	}
	draw_odd = 0 ;
	tone_init() ;
	partner_init() ;
	pose_eff_init() ;
}

/* what moves and shines on the characters, back to how it begins */
void slot_draw_reset( void )
{
	Sint32 i ;

	for( i = 0 ; i < CHR_SLOT_MAX ; i ++ ) {
		sway_reset( i ) ;
		pl_shine[i] = 0 ;
	}
	pose_eff_reset() ;
	shadow_init() ;
	tone_init() ;
	partner_init() ;
}

/* a new character in a slot */
void slot_draw_set( Sint32 pl, Sint32 slot )
{
	SLOT_DRAW *w ;
	Sint32 chr, costume ;

	w = &slot_draw[slot] ;
	chr = w->chr ;
	costume = w->costume ;
	w->swap = 0 ;
	w->swap_tbl = NULL ;
	w->light = 0 ;
	pose_eff_clear( pl ) ;
	part_set( slot, chr, costume ) ;
	chr_color_set( slot, w ) ;
	tone_chr_set( slot, chr, costume ) ;
}

/* share a character's models out by its part list */
static void part_set( Sint32 slot, Sint32 chr, Sint32 costume )
{
	Uint8 *bone, *shadow, *fd, *extra, *eye, *none ;
	Uint32 *list ;
	Uint8 *p, no ;
	Uint32 entry ;
	Sint32 kind, mode ;

	bone = &draw_bone[slot][0] ;
	*bone = PART_NONE ;
	shadow = &draw_shadow[slot][0] ;
	*shadow = PART_NONE ;
	fd = &unk_0C2C2C40[slot][0] ;
	*fd = PART_NONE ;
	extra = &draw_extra[slot][0] ;
	*extra = PART_NONE ;
	eye = &draw_eye[slot][0] ;
	*eye = PART_NONE ;
	env_part_clear( slot ) ;
	sway_clear( slot ) ;
	list = model_part_tbl[chr][costume] ;
	while( list ) {
		if( ( entry = *list ) == 0 ) break ;
		switch( PART_KIND( entry ) ) {
		case PART_LIST :
			entry = list[1] ;
			list += 2 ;
			kind = KIND_LIST ;
			break ;

		case PART_ENV :
			entry = list[1] ;
			list += 2 ;
			kind = KIND_ENV ;
			break ;

		case PART_MOVE :
			entry = list[1] ;
			list += 2 ;
			kind = KIND_MOVE ;
			break ;

		case PART_SWAP :
			entry = list[1] ;
			list += 2 ;
			kind = KIND_SWAP ;
			break ;

		case PART_SHINE :
			entry = list[1] ;
			list += 2 ;
			kind = KIND_SHINE ;
			break ;

		default :
			list ++ ;
			kind = KIND_LIST ;
		}
		if( kind == KIND_LIST ) {
			p = ( Uint8 * )entry ;
			mode = TO_BONE ;
			while( p ) {
				no = *p ;
				if( no == PART_NONE ) break ;
				if( no == PART_BONE ) {
					mode = TO_BONE ;
					p ++ ;
					continue ;
				}
				if( no == PART_FC ) {
					mode = TO_FC ;
					p ++ ;
					continue ;
				}
				if( no == PART_SHADOW ) {
					mode = TO_SHADOW ;
					p ++ ;
					continue ;
				}
				if( no == PART_FD ) {
					mode = TO_FD ;
					p ++ ;
					continue ;
				}
				if( no == PART_EXTRA ) {
					mode = TO_EXTRA ;
					p ++ ;
					continue ;
				}
				if( no == PART_EYE ) {
					mode = TO_EYE ;
					p ++ ;
					continue ;
				}
				switch( mode ) {
				case TO_BONE :
					*bone = no ;
					bone ++ ;
					p ++ ;
					break ;

				case TO_FC :
					p ++ ;
					break ;

				case TO_SHADOW :
					*shadow = no ;
					shadow ++ ;
					p ++ ;
					break ;

				case TO_FD :
					*fd = no ;
					fd ++ ;
					p ++ ;
					break ;

				case TO_EXTRA :
					*extra = no ;
					extra ++ ;
					p ++ ;
					break ;

				case TO_EYE :
					*eye = no ;
					eye ++ ;
					p ++ ;
					break ;

				case TO_NONE :
					*none = no ;
					none ++ ;
					p ++ ;
					break ;

				default :
					mode = TO_BONE ;
				}
			}
		}
		else if( kind == KIND_ENV ) env_part_set( slot, ( Uint32 * )entry ) ;
		else if( kind == KIND_MOVE ) sway_set( slot, ( void * )entry ) ;
		else if( kind == KIND_SWAP ) tex_swap_set( slot, ( TEX_SWAP * )entry ) ;
		else if( kind == KIND_SHINE ) chr_shine_set( slot, ( SHINE_TBL * )entry ) ;
	}
	if( env_part[slot][0].obj == NULL ) env_part_set( slot, NULL ) ;
}

/* called once slots have been set up; does nothing */
void slot_draw_end( void )
{
}
