/* nlcmnpal: the palettes of the NAOMI graphics library: their entries, the map of which 16-colour
   blocks of the palette memory are in use, and the palette mode passed on to Kamui2. */
#include "nlsystem.h"

/* a loaded palette: its first 16-colour block, how many blocks it takes and its users */
typedef struct NLPALETTE {
	Sint16	id;		/* 00 */
	Sint8	unk_02;		/* 02 */
	Uint8	size;		/* 03 */
	Sint16	users;		/* 04 */
	Sint16	unk_06;		/* 06 */
} NLPALETTE;

extern Uint32 PaletteBuffer_[];
extern void nlSetPaletteData( Sint32 entry, void *data, Sint32 count );
extern void kmSetPaletteData( Uint32 *buffer );
extern void kmSetPaletteMode( Sint32 mode );

static const Sint32 palette_mode_tbl[4] = { 0, 1, 2, 3 };

Sint32 nl_palette_direct_mode = 0;

static Sint16 palette_map[4];	/* a bit for each block of 16 colours */

void nlInitPalette( NLPALETTE *palette, Sint32 count )
{
	Sint32 i;

	NLSystemWork_.palette = palette;
	NLSystemWork_.palettes = count;
	for( i = count; i--; ){
		palette->unk_06 = -1;
		palette->id = -1;
		palette->unk_02 = -1;
		palette->users = 0;
		palette->size = 0;
		palette++;
	}
	for( i = 0; i < 4; i++ )
		palette_map[i] = 0;
}

void nlFreePaletteAll( void )
{
	nlInitPalette( NLSystemWork_.palette, NLSystemWork_.palettes );
}

void nlFreePalette( Sint32 no )
{
	NLPALETTE *p;
	Sint32 n, word;
	Uint32 bit;

	p = NLSystemWork_.palette;
	p += no;
	if( p->users > 1 )
		p->users--;
	else{
		n = p->size;
		no = p->id;
		p->unk_06 = -1;
		p->id = -1;
		p->unk_02 = -1;
		p->users = 0;
		bit = 1 << ( no & 15 );
		word = no >> 4;
		while( n-- > 0 ){
			palette_map[word] &= ~bit;
			bit += bit;
			if( bit == 0x10000 ){
				bit = 1;
				word++;
			}
		}
	}
}

Sint32 nlGetPaletteID( Sint32 no )
{
	return ( (NLPALETTE *)NLSystemWork_.palette )[no].id;
}

void nlReloadPalette( Sint32 no, void *data )
{
	NLPALETTE *p;
	Sint32 id, size;

	p = NLSystemWork_.palette;
	p += no;
	if( p->users ){
		id = p->id;
		size = p->size;
		nlSetPaletteData( id << 4, data, size << 4 );
	}
}

void nlReloadPalette8888( Sint32 no, void *data )
{
	nlReloadPalette( no, data );
}

/* the first colour of count free colours in a row, or -1: a 16-colour palette may start at any
   free block, a 256-colour one at the start of a word of the map */
Sint32 nlSearchPalette( Sint32 mode, Sint32 count )
{
	Sint32 i, j, run, found, bit;

	count = ( count + 15 ) >> 4;
	if( mode == 16 ){
		run = 0;
		found = -1;
		for( i = 0; i < 4; i++ ){
			bit = 1;
			for( j = 0; j < 16; j++ ){
				if( ( palette_map[i] & bit ) == 0 ){
					if( run == 0 )
						found = i * 16 + j;
					run++;
					if( run >= count )
						break;
				}else
					run = 0;
				bit += bit;
			}
		}
	}else{
		run = 0;
		found = -1;
		bit = ( 1 << count ) - 1;
		for( i = 0; i < 4; i++ ){
			if( ( palette_map[i] & bit ) == 0 ){
				found = i * 16;
				run = count;
				break;
			}
		}
	}
	if( run < count )
		found = -1;
	return found;
}

void nlSetPaletteMap( Sint32 id, Sint32 count )
{
	Sint32 word;
	Sint32 bit;

	word = id >> 4;
	bit = 1 << ( id & 15 );
	count = ( count + 15 ) >> 4;
	while( count-- > 0 ){
		palette_map[word] |= bit;
		bit += bit;
		if( bit >= 0x10000 ){
			word++;
			bit = 1;
		}
	}
}

void nlLoadCorePaletteData( void )
{
	if( NLSystemWork_.palette_changed != 0 ){
		NLSystemWork_.palette_changed = 0;
		kmSetPaletteData( PaletteBuffer_ );
	}
}

void nlSetPaletteMode( Sint32 mode )
{
	NLSystemWork_.palette_mode = mode;
	kmSetPaletteMode( palette_mode_tbl[mode] );
}

void nlPaletteDirectMode( Sint32 mode )
{
	nl_palette_direct_mode = mode;
}
