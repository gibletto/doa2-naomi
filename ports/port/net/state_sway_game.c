/*
 * state_sway_game.c  What the state asks of a fighter's cloth and hair (plsway.c), compiled with the game's headers
 */

#include "types.h"
#include "chr_load.h"
#include "plsway.h"
#include "pldraw.h"
#include "stgnow.h"

int state_sway_slots = CHR_SLOT_MAX;
int state_sway_size = sizeof( SWAY_WORK );
char *state_sway_at = ( char * )sway_work;

/* a slot whose parts matter to the fight: a thing that can come off (GEN-FU's hat, hang_off), or ZACK's trail, which draws
   random numbers. The rest is only looked at */
int state_sway_needs( int slot )
{
	SWAY_WORK *w = &sway_work[slot] ;
	int i ;

	if( w->hang_num ) return 1 ;
	for( i = 0 ; i < w->sp_num ; i ++ ) {
		if( w->sp[i].kind == PART_TRAIL ) return 1 ;
	}
	return 0 ;
}

unsigned long long state_stages( void )
{
	return 1ull << stg_no[0] | 1ull << stg_no[1] ;
}

int state_shines( int slot )
{
	return slot_draw[slot].light != SL_NONE ;
}
