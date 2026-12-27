/* kmpalette: the palette calls. They change the copy of the palette RAM that the driver keeps,
   and say which of it to write out at the next frame. */
#include "kmy.h"

KMSTATUS kmSetPaletteMode( KMPALETTEMODE mode )
{
	if( !( mode & ~3 ) ) {
		kmyPaletteExtension.update &= ~KMY_PALETTE_MODE;
		kmyPaletteExtension.mode = mode;
		kmyPaletteExtension.update |= KMY_PALETTE_MODE;
	}
	return KMSTATUS_SUCCESS;
}

KMSTATUS kmSetPaletteData( KMPALETTEDATA *colors )
{
	kmyPaletteExtension.update &= ~KMY_PALETTE_ALL;
	kmyMemCopy( (void *)kmyPaletteExtension.color, colors, KM_PALETTE_ENTRY * sizeof( KMDWORD ) );
	kmyPaletteExtension.update |= KMY_PALETTE_ALL;
	return KMSTATUS_SUCCESS;
}

/* the colours from entry on, count of them, from a table of the whole palette */
KMSTATUS kmSetPaletteBankData( Sint32 entry, Sint32 count, KMPALETTEDATA *colors )
{
	KMSTATUS	status = KMSTATUS_SUCCESS;
	Sint32	i;
	Sint32	first;
	Sint32	last;
	Sint32	start;
	Sint32	banks;

	kmyPaletteExtension.update &= ~KMY_PALETTE_BANKS;
	start = entry & ( KM_PALETTE_ENTRY - 1 );
	if( start + count > KM_PALETTE_ENTRY ) {
		count = KM_PALETTE_ENTRY - start;
	}
	kmyMemCopy( (void *)( kmyPaletteExtension.color + start ), &colors->dwPaletteData[start], count * sizeof( KMDWORD ) );

	first = start >> 4;
	last = ( start + count - 1 ) >> 4;
	banks = last - first + 1;
	for( i = 0; i < banks; i++ ) {
		if( i + first >= 32 ) {
			kmyPaletteExtension.bank_mask_high |= 1 << ( i + first - 32 );
		} else {
			kmyPaletteExtension.bank_mask_low |= 1 << ( i + first );
		}
	}
	kmyPaletteExtension.update |= KMY_PALETTE_BANKS;
	return status;
}

/* a bank of 16 colours, or four banks of 256 */
KMSTATUS kmSetPaletteBank( Sint32 bank, Sint32 size, KMDWORD *colors )
{
	KMSTATUS	status = KMSTATUS_SUCCESS;
	Sint32	i;
	Sint32	first;
	Sint32	start;

	kmyPaletteExtension.update &= ~KMY_PALETTE_BANKS;
	if( size == 256 ) {
		first = bank & 0x30;
	} else {
		first = bank & 0x3F;
	}
	start = first * 16;
	kmyMemCopy( (void *)&kmyPaletteExtension.color[start], colors, size * sizeof( KMDWORD ) );

	for( i = 0; i < size / 16; i++ ) {
		if( i + first >= 32 ) {
			kmyPaletteExtension.bank_mask_high |= 1 << ( i + first - 32 );
		} else {
			kmyPaletteExtension.bank_mask_low |= 1 << ( i + first );
		}
	}
	kmyPaletteExtension.update |= KMY_PALETTE_BANKS;
	return status;
}

/* copies each of the 32 banks of 16 colours to the first bank, and sets no mask: it does nothing
   useful, but this is what the library does */
KMSTATUS kmSetPaletteEntry4bppMode( KMDWORD mask_low, Sint32 mask_high, KMDWORD *colors )
{
	KMSTATUS	status = KMSTATUS_SUCCESS;
	Sint32	i;

	kmyPaletteExtension.update &= ~KMY_PALETTE_BANKS;
	for( i = 0; i < 32; i++ ) {
		kmyMemCopy( (void *)kmyPaletteExtension.color, (void *)( (Uint32)colors + i * 16 * 4 ), 16 * sizeof( KMDWORD ) );
	}
	kmyPaletteExtension.update |= KMY_PALETTE_BANKS;
	return status;
}
