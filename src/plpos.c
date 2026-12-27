/* Where the players are: the task that moves them after their acts are settled, the way a hit pushes
   one back, and which of the falls and jumps of plfly.c moves a player that has left the ground. */

#include "types.h"
#include "matrix.h"
#include "sega.h"
#include "chr_id.h"
#include "gamenow.h"
#include "player.h"
#include "movedata.h"
#include "task.h"
#include "plmain.h"
#include "pldata.h"
#include "plfly.h"
#include "reacttbl.h"
#include "plcall.h"
#include "plwork.h"
#include "stgnow.h"

/* where the bodies are. plpos.h comes after it: the variables are laid out in the order the compiler first sees them */
Uint8 unk_0C257FB8[PL_MAX], unk_0C257FBA[PL_MAX] ;		/* cleared, never read */
Float air_spd_x[PL_MAX] ;
Float air_spd_y[PL_MAX] ;
Float air_spd_z[PL_MAX] ;
Float throw_vec_x, throw_vec_y, throw_vec_z ;
Sint32 air_mode[PL_MAX] ;
Sint32 hit_fly_time[PL_MAX] ;		/* frames since a hit threw it up */
Uint8 unk_0C257FF0[PL_MAX] ;		/* cleared, never read */
Uint16 unk_0C257FF2 ;		/* cleared, never read */
Uint8 unk_0C257FF4[4] ;		/* never used */
Float unk_0C257FF8[PL_MAX], unk_0C258000[PL_MAX], unk_0C258008[PL_MAX] ;		/* cleared, never read */
Sint32 unk_0C258010 ;		/* cleared, never read */
VECTOR body_pos[PL_MAX][2] ;
VECTOR unk_0C258044[PL_MAX][2] ;		/* set, never read */
VECTOR tag_pos[PL_MAX] ;
Float ground_kept[PL_MAX] ;
Uint8 unk_0C258094 ;		/* 0 and 1 by turns; nothing else reads it */
Sint32 hit_fly_wait[PL_MAX] ;		/* frames it still hangs before it flies */
Uint8 stat_old ;
Float fall_add[PL_MAX] ;
Float fall_add2[PL_MAX] ;
Float air_rate_xz[PL_MAX] ;
Float air_brake_x[PL_MAX], air_brake_z[PL_MAX] ;
Sint32 push_ang[PL_MAX] ;		/* the way a hit pushes it */
Float push_spd[PL_MAX] ;
Sint32 push_new[PL_MAX] ;		/* it has just been hit */
PUSH_REC *push_rec[PL_MAX] ;
Float body_push[PL_MAX][2] ;
PL_POS pos_kept[PL_MAX] ;
PL_POS fly_moved[PL_MAX] ;
Uint8 round_far[PL_MAX] ;
Uint8 unk_0C25812E[6] ;		/* never used */

#include "plpos.h"

/* plmove.c's. att_hold_get takes a Uint8 there, so plmove.h isn't included */
extern Uint16 att_hold_get( Sint32 no, Sint32 pl ) ;
extern Uint8 opp_away_ck( Sint32 pl ) ;
extern Uint8 pl_cond_ck( Sint32 pl, Sint32 no ) ;

#define BANKOTSU_FLY_DOWN	0x119	/* flies down at one who lies */

/* the players' places, after their moves */
void pl_pos_task( void )
{
	Sint32 i ;

	pos_init() ;
	stat_old = 0xFF ;
	while( 1 ) {
		task_sleep( 1 ) ;
		switch( fight_stat ) {
		case FS_END:
		case FS_PLAY:
		case FS_RESULT:
			ground_keep() ;
			for( i = 0 ; i < PL_MAX ; i ++ ) round_step( i ) ;
			hit_push() ;
			off_ground_main() ;
			tag_move_main() ;
			break ;
		case FS_START:
			ground_keep() ;
			if( fight_stat != stat_old ) pos_init() ;
			else {
				for( i = 0 ; i < PL_MAX ; i ++ ) round_step( i ) ;
				off_ground_main() ;
				tag_move_main() ;
			}
			break ;
		case FS_REPLAY:
		case FS_LOAD:
			break ;
		}
		unk_0C258094 ^= 1 ;
		stat_old = fight_stat ;
	}
}

/* a player's work of this file and the next */
void pl_pos_init( Sint32 pl )
{
	PL_POS zero ;

	unk_0C257FB8[pl] = 0 ;
	unk_0C257FBA[pl] = 0 ;
	air_mode[pl] = AIR_NONE ;
	air_spd_x[pl] = 0.0F ;
	air_spd_y[pl] = 0.0F ;
	air_spd_z[pl] = 0.0F ;
	unk_0C257FF8[pl] = 0.0F ;
	unk_0C258000[pl] = 0.0F ;
	unk_0C258008[pl] = 0.0F ;
	hit_fly_time[pl] = 0 ;
	ground_kept[pl] = 0.0F ;
	push_ang[pl] = 0 ;
	push_spd[pl] = 0.0F ;
	push_new[pl] = 0 ;
	push_rec[pl] = push_data[0] ;
	body_push[pl][PUSH_X] = 0.0F ;
	body_push[pl][PUSH_Z] = 0.0F ;
	round_far[pl] = 0 ;
	zero.x = 0.0F ;
	zero.y = 0.0F ;
	zero.z = 0.0F ;
	pos_kept[pl] = zero ;
	fly_moved[pl] = zero ;
	body_pos[pl][0] = zero ;
	body_pos[pl][1] = zero ;
	unk_0C258044[pl][0] = zero ;
	unk_0C258044[pl][1] = zero ;
	tag_pos[pl] = zero ;
}

void pos_init( void )
{
	Sint32 i ;

	body_rate = 1.0F ;
	for( i = 0 ; i < PL_MAX ; i ++ ) pl_pos_init( i ) ;
	throw_vec_x = 0.0F ;
	throw_vec_y = 0.0F ;
	throw_vec_z = 0.0F ;
	unk_0C258010 = 0 ;
	unk_0C257FF2 = 0 ;
	unk_0C257FF0[0] = 0 ;
	unk_0C257FF0[1] = 0 ;
	unk_0C258094 = 0 ;
}

/* are the two in moves in which their bodies don't push each other away? */
Sint32 body_push_off_ck( void )
{
	Sint32 i ;
	Sint32 ret = 0 ;

	for( i = 0 ; i < PL_MAX ; i ++ ) {
		PL_INFO *p = &pl_info[i] ;
		PL_INFO *opp = &pl_info[i ^ 1] ;

		if( ( p->act == ACT_ATT || p->act == ACT_AIR_ATT ) && p->att_height == 0 && p->part == PT_HIT ) {
			ret = 1 ;
			break ;
		} else if( ( p->act == ACT_THROW || p->act == ACT_HOLD_HIT ) && ( opp->act == ACT_THROWN || opp->act == ACT_HELD ) ) {
			ret = 1 ;
			break ;
		} else if( p->act == ACT_DOWN_ATT && opp->act == ACT_DOWN && air_now_ck( i ) == 1 ) {
			ret = 1 ;
			break ;
		} else if( down_att_hit[i] == 1 ) {
			ret = 1 ;
			break ;
		} else if( opp_away_ck( i ) == 1 ) {
			ret = 1 ;
			break ;
		} else if( opp->act == ACT_HIT && opp->fall == FALL_FLY && pl_cond_ck( i, PC_OPP_TAKEN ) == 1 ) {
			ret = 1 ;
			break ;
		} else if( p->act == ACT_OTHER && p->move == MOVE_TAG_IN && move_frame[i] == 1 ) {
			ret = 1 ;
			break ;
		}
	}
	return ret ;
}

/* the player reels, or guards, on the ground */
#define PUSHED_CK( p, pl )	( ( ( p->act == ACT_GUARD || p->act == ACT_HIT || p->act == ACT_STUN ) && \
	p->fly == 0 && p->fall == FALL_NONE && wall_hit[pl] == 0 ) ? 1 : 0 )

/* a hit, or a guarded one, pushes the player back */
void hit_push( void )
{
	Sint32 i ;

	for( i = 0 ; i < PL_MAX ; i ++ ) {
		PL_INFO *p = &pl_info[i] ;

		if( p->move_new == 1 && PUSHED_CK( p, i ) == 1 ) {
			Sint32 opl = i ^ 1 ;
			MD_ATTACK_REC *att, *rec ;
			MD_MOVE_REC *move ;
			Uint8 no ;
			Sint32 way, row, n, ang ;
			Float dist, len, spd ;

			att = ATTACK_TBL( opl ) ;
			rec = ( no = att_no[opl] ) + att ;
			way = rec->kind / 4 ;
			row = rec->kind % 4 ;
			n = hold_odd_ck( att_hold_get( no, opl ) ) ;
			if( row > 0 ) row -- ;
			if( att_foot[opl] != 1 ) way = way == ATT_SIDE( ATT_SIDE1 ) ? ATT_SIDE( ATT_SIDE2 ) : way == ATT_SIDE( ATT_SIDE2 ) ? ATT_SIDE( ATT_SIDE1 ) : 0 ;
			row = ( way ? 1 : 0 ) * 6 + row * 2 + n ;		/* push_data's */
			move = MOVE_TBL( opl ) ;
			n = move[( Uint16 )att_move[opl]].push ;
			if( n == 0 ) {
				push_new[i] = 0 ;
				push_spd[i] = 0.0F ;
				continue ;
			}
			n -- ;
			if( way == 0 ) if( n >= 4 ) if( n < PUSH_ROW ) n = n - 4 ;	/* the last three of a row are for the sides */
			push_rec[i] = n < PUSH_ROW ? &push_data[row][n] : &push_data2[n - PUSH_ROW] ;
			ang = att_ang[opl] + 0x4000 ;
			switch( way ) {
			case ATT_SIDE( ATT_SIDE1 ): ang -= push_rec[i]->ang ; break ;
			case ATT_SIDE( ATT_SIDE2 ): ang += push_rec[i]->ang ; break ;
			}
			DIST_SET( &dist, &pl_info[1], &pl_info[0] ) ;
			len = push_rec[i]->dist ;
			spd = p->fly || p->fall ? 0.0F : len ;	/* forced */
			if( len > dist ) spd = push_rec[i]->spd * ( len - dist ) * 2.0F / len ;
			else spd = 0.0F ;
			push_ang[i] = ang ;
			push_spd[i] = spd ;
			push_new[i] = 1 ;
			if( p->act == ACT_STUN || ( p->act == ACT_HIT && p->move >= MOVE_FALL ) ) push_spd[i] *= 0.5F ;
		}
	}
	for( i = 0 ; i < PL_MAX ; i ++ ) {
		PL_INFO *p = &pl_info[i] ;

		if( PUSHED_CK( p, i ) == 1 ) {
			if( push_new[i] ) {
				push_new[i] -- ;
				p->x += push_spd[i] * fsca_sin( push_ang[i] ) * push_first ;
				p->z += push_spd[i] * fsca_cos( push_ang[i] ) * push_first ;
			} else if( 0.0F < push_spd[i] ) {
				p->x += push_spd[i] * fsca_sin( push_ang[i] ) ;
				p->z += push_spd[i] * fsca_cos( push_ang[i] ) ;
				push_spd[i] -= push_rec[i]->brake ;
				if( 0.0F > push_spd[i] ) push_spd[i] = 0.0F ;
			}
		}
	}
}

/* empty, and not used */
void pos_nop( void )
{
}

/* what a jump has to do as its parts go by: started once, then moved until it has landed */
#define JUMP_PART_SET( p, pl, mode, start ) \
	if( p->jump_part == JP_START ) air_mode[pl] = AIR_NONE ; \
	else if( p->jump_part == JP_UP ) { \
		if( air_mode[pl] != mode ) { \
			start( pl ) ; \
			air_mode[pl] = mode ; \
		} \
	} else if( air_mode[pl] != mode ) air_mode[pl] = AIR_NONE

/* the players that are off the ground */
void off_ground_main( void )
{
	Sint32 i ;

	for( i = 0 ; i < PL_MAX ; i ++ ) {
		PL_INFO *p = &pl_info[i] ;

		if( p->act != ACT_HIT || slot_fly_get( i ) == FLY_NONE ) hit_fly_time[i] = 0 ;
		if( p->edge_drop ) {
			if( p->edge_drop == ED_DROP ) {
				if( air_mode[i] != AIR_EDGE ) {
					edge_drop_set( i ) ;
					air_mode[i] = AIR_EDGE ;
					if( over_pl == OVER_CHANGED ) edge_drop_calc( i ) ;
				}
				drop_main( i ) ;
				if( p->edge_drop == ED_LAND ) air_mode[i] = AIR_NONE ;
			}
		} else if( ( edge_drop_on == 1 && p->act == ACT_JUMP && p->move == MOVE_EDGE_FOLLOW ) ||
			( p->act == ACT_JUMP && p->move == MOVE_TAG_DROP ) ) {
			JUMP_PART_SET( p, i, AIR_JUMP, drop_start ) ;
			if( p->jump_part == JP_UP || p->jump_part == JP_DOWN ) {
				drop_main( i ) ;
				if( p->jump_part == JP_LAND ) air_mode[i] = AIR_NONE ;
			}
		} else if( p->act == ACT_JUMP || p->act == ACT_AIR_ATT ) {
			if( ( p->move >= MOVE_AIR_ATT && p->move <= MOVE_AIR_ATT_END ) || ( p->move >= MOVE_JUMP_FRONT && p->move <= MOVE_JUMP_BACK ) ) {
				JUMP_PART_SET( p, i, AIR_JUMP, jump_start ) ;
				if( p->jump_part == JP_UP || p->jump_part == JP_DOWN ) {
					jump_main( i ) ;
					if( p->jump_part == JP_LAND ) air_mode[i] = AIR_NONE ;
				}
			}
		} else if( p->act == ACT_HIT ) {
			if( slot_fly_get( i ) != FLY_NONE ) {
				if( p->fly == FP_START ) {
					fly_start( i ) ;
					if( p->damage_kind == DK_THROWN ) hit_fly_wait[i] = 0 ;
					else if( hit_fly_time[i] == 0 ) hit_fly_wait[i] = 3 ;
					else hit_fly_wait[i] = 0 ;
					hit_fly_time[i] = 0 ;
				}
				if( hit_fly_wait[i] == 0 ) fly_main( i ) ;
				else hit_fly_wait[i] -- ;
				hit_fly_time[i] ++ ;
			}
			air_mode[i] = AIR_NONE ;
		} else if( p->act == ACT_DOWN_ATT ) {
			JUMP_PART_SET( p, i, AIR_DOWN_ATT, down_att_start ) ;
			if( p->jump_part == JP_UP || p->jump_part == JP_DOWN ) {
				down_att_main( i ) ;
				if( p->jump_part == JP_LAND ) air_mode[i] = AIR_NONE ;
			} else if( p->chr == BANKOTSUBOU && p->move == BANKOTSU_FLY_DOWN ) bankotsu_down_move( i ) ;
		} else air_mode[i] = AIR_NONE ;
	}
}

/* a player that has just been pushed over an edge */
void edge_drop_start( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;

	if( p->edge_drop == ED_DROP ) {
		if( air_mode[pl] != AIR_EDGE ) {
			edge_drop_set( pl ) ;
			air_mode[pl] = AIR_EDGE ;
		}
		edge_drop_calc( pl ) ;
	}
}

/* both players' step round the other (not used) */
void round_step_all( void )
{
	Sint32 i ;

	for( i = 0 ; i < PL_MAX ; i ++ ) round_step( i ) ;
}
