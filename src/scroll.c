/* Keeps the fight near the middle of the world: when the players have wandered off, everything is moved
   back by a cell of the ground, and the cell they are in is kept count of. Nothing calls any of it. */
#include "types.h"
#include "scroll.h"
#include "gamenow.h"
#include "player.h"
#include "model.h"
#include "camera.h"
#include "judge.h"
#include "plwork.h"

void scroll_init( void )
{
	scroll_cell = SCROLL_CELL * SCROLL_CELL / 2 ;
	scroll_x = 0 ;
	scroll_z = 0 ;
}

/* finds how far to move everything this frame, by where the winner is, or the middle of the two players */
void scroll_main( void )
{
	Sint32 x, z ;

	pos_moved[0] = 0.0F ;
	pos_moved[1] = 0.0F ;
	if( fight_stat == FS_RESULT && win_pl < PL_MAX ) {
		x = pl_info[win_pl].x ;
		z = pl_info[win_pl].z ;
	}
	else {
		x = ( pl_info[0].x + pl_info[1].x ) * 0.5F ;
		z = ( pl_info[0].z + pl_info[1].z ) * 0.5F ;
	}
	if( x < -SCROLL_LIMIT || x >= SCROLL_LIMIT || z < -SCROLL_LIMIT || z >= SCROLL_LIMIT ) {
		if( x < -SCROLL_LIMIT ) {
			if( scroll_cell % SCROLL_CELL == 0 ) {
				scroll_cell += SCROLL_CELL ;
				scroll_x-- ;
			}
			scroll_cell-- ;
			pos_moved[0] += SCROLL_SIZE ;
		}
		else if( x >= SCROLL_LIMIT ) {
			scroll_cell++ ;
			if( scroll_cell % SCROLL_CELL == 0 ) {
				scroll_cell -= SCROLL_CELL ;
				scroll_x++ ;
			}
			pos_moved[0] -= SCROLL_SIZE ;
		}
		if( z < -SCROLL_LIMIT ) {
			scroll_cell += SCROLL_CELL ;
			if( scroll_cell >= SCROLL_CELL * SCROLL_CELL ) {
				scroll_cell -= SCROLL_CELL * SCROLL_CELL ;
				scroll_z-- ;
			}
			pos_moved[1] += SCROLL_SIZE ;
		}
		else if( z >= SCROLL_LIMIT ) {
			cam_z -= SCROLL_SIZE ;		/* scroll_move does this again */
			if( scroll_cell < SCROLL_CELL ) {
				scroll_cell += SCROLL_CELL * SCROLL_CELL ;
				scroll_z++ ;
			}
			scroll_cell -= SCROLL_CELL ;
			pos_moved[1] -= SCROLL_SIZE ;
		}
	}
}

/* moves the players, the camera and the bones by what scroll_main found */
void scroll_move( void )
{
	Uint32 i ;

	if( 0.0F != pos_moved[0] ) {
		pl_info[0].x += pos_moved[0] ;
		pl_info[1].x += pos_moved[0] ;
		cam_x += pos_moved[0] ;
		for( i = 0 ; i < BONE_MAX ; i++ ) {
			bone_move[0][i][0].x += pos_moved[0] ;
			bone_move[1][i][0].x += pos_moved[0] ;
			bone_move[0][i][1].x += pos_moved[0] ;
			bone_move[1][i][1].x += pos_moved[0] ;
		}
	}
	if( 0.0F != pos_moved[1] ) {
		pl_info[0].z += pos_moved[1] ;
		pl_info[1].z += pos_moved[1] ;
		cam_z += pos_moved[1] ;
		for( i = 0 ; i < BONE_MAX ; i++ ) {
			bone_move[0][i][0].z += pos_moved[1] ;
			bone_move[1][i][0].z += pos_moved[1] ;
			bone_move[0][i][1].z += pos_moved[1] ;
			bone_move[1][i][1].z += pos_moved[1] ;
		}
	}
}

Uint8 scroll_cell_get( void )
{
	return scroll_cell ;
}
