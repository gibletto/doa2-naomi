/* The relocation of a character's data once loaded: the offsets in its move data and its motions
   are made pointers, and those of the common motions. */
#include "types.h"
#include "movedata.h"
#include "reloc.h"
#include "com.h"

/* each slot's move data and motions */
Uint32 *md_adr[4] = { SLOT0, SLOT1, SLOT2, SLOT3 } ;
Uint32 *mot_adr[4] = { MOT_SLOT0, MOT_SLOT1, MOT_SLOT2, MOT_SLOT3 } ;

/* n offsets from p made pointers, unless they are already */
static void reloc_n( Uint32 *p, Uint32 base, Uint32 n ) ;
#pragma inline( reloc_n )
static void reloc_n( Uint32 *p, Uint32 base, Uint32 n )
{
	Uint32 i ;

	if( *p < base ) {
		for( i = 0 ; i < n ; i ++ ) {
			*p = *p + base ;
			p ++ ;
		}
	}
}

/* the 0-ended offsets from p made pointers, unless they are already */
static void reloc_list( Uint32 *p, Uint32 base ) ;
#pragma inline( reloc_list )
static void reloc_list( Uint32 *p, Uint32 base )
{
	if( *p < base ) {
		while( *p != 0 ) {
			*p = *p + base ;
			p ++ ;
		}
	}
}

/* the move data in a slot: each section's offset, and the offsets inside the sections */
void md_reloc( Sint8 slot )
{
	Uint32 base ;
	Uint32 *sec ;
	Uint32 *p, *q ;
	MD_DOWN_ATT_REC *th ;
	MD_LIST_REC *ls ;
	Sint32 no, i, n ;

	base = ( Uint32 )md_adr[slot] ;
	sec = ( Uint32 * )base ;
	for( no = 0 ; no < MD_SECTION_MAX ; no ++, sec ++ ) {
		if( *sec != 0 ) {
			*sec += base ;
			switch( no ) {
			case MD_COMMAND :
				for( p = ( Uint32 * )*sec ; *p != 0 ; p ++ ) {
					*p += base ;
					reloc_list( ( Uint32 * )*p, base ) ;
				}
				break ;
			case MD_DOWN_ATT :
				for( th = ( MD_DOWN_ATT_REC * )*sec ; th->damage != ( Uint8 * )-1 ; th ++ ) th->damage += base ;
				break ;
			case MD_THROW :
			case MD_HOLD :
				for( ls = ( MD_LIST_REC * )*sec ; ls->list != -1 ; ls ++ ) ls->list += base ;
				break ;
			case MD_COM :
				p = ( Uint32 * )*sec ;
				for( i = 0 ; i < 10 ; i ++, p ++ ) {		/* COM_DATA's words: its lists, move_list and script */
					*p += base ;
					if( i == 0 ) reloc_n( ( Uint32 * )*p, base, COM_LIST_MAX ) ;
					else if( i == 6 || i == 9 ) reloc_list( ( Uint32 * )*p, base ) ;
				}
				break ;
			case MD_SHAPE :
			case MD_BODY_CAPSULE :
			case 15 :				/* no code reads this section */
			case MD_BODY_BALL :
			case MD_TOUCH_CAPSULE :
			case MD_TOUCH_BALL :
			case MD_PART :
				reloc_list( ( Uint32 * )*sec, base ) ;
				break ;
			case MD_SCRIPT :
				reloc_n( ( Uint32 * )*sec, base, 0x400 ) ;
				break ;
			case MD_MOTION :
				p = ( Uint32 * )*sec ;
				if( *p < base ) {
					for( ; *p != 0 ; p ++ ) {
						*p += base ;
						reloc_n( ( Uint32 * )*p, base, 9 ) ;
					}
				}
				break ;
			case MD_GAZE :
				for( q = ( Uint32 * )*sec ; *q != 0 ; q ++ ) *q += base ;
				break ;
			case MD_FACE :
				p = ( Uint32 * )*sec ;
				n = *p ;
				p ++ ;
				*p += base ;
				p = ( Uint32 * )*p ;
				for( i = n ; i > 0 ; i --, p ++ ) {
					if( *p == 0 ) continue ;
					*p = *p + base ;
					q = ( Uint32 * )*p ;
					*q = *q == 0 ? 0 : *q + base ;
					q ++ ;
					*q = *q == 0 ? 0 : *q + base ;
				}
				break ;
			case MD_DAMAGE :
				for( q = ( Uint32 * )*sec ; *q != -1 ; q ++ ) *q += base ;
				break ;
			}
		}
	}
}

/* the motions in a slot, then its move data, which is given them */
void chr_reloc( Sint8 slot )
{
	Uint32 base ;
	Uint32 *p ;

	base = ( Uint32 )mot_adr[slot] ;
	for( p = ( Uint32 * )base ; *p != 0 ; p ++ ) {
		*p += base ;
		reloc_n( ( Uint32 * )*p, base, MOT_TRACK_MAX ) ;
	}
	md_reloc( slot ) ;
	p = md_adr[slot] ;
	p[MD_MOTION] = base ;
}

/* the common table and motions */
void common_reloc( void )
{
	Uint32 base ;
	Uint32 *p ;

	base = ( Uint32 )COMMON_TBL ;
	*COMMON_TBL += base ;
	reloc_n( ( Uint32 * )*COMMON_TBL, base, 0x400 ) ;
	base = ( Uint32 )COMMON_MOT ;
	p = COMMON_MOT ;
	if( *COMMON_MOT < base ) {
		for( ; *p != 0 ; p ++ ) {
			*p += base ;
			reloc_n( ( Uint32 * )*p, base, MOT_TRACK_MAX ) ;
		}
	}
	COMMON_MOT[1] = ( Uint32 )COMMON_MOT ;
}
