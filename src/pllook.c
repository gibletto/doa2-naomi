/* Where a fighter looks: its head and eyes turned to the other player, or to what its file's script says, no
   further than its neck and eyelids let them. */

#include "types.h"
#include "sega.h"
#include "chr_id.h"
#include "gamenow.h"
#include "player.h"
#include "movedata.h"
#include "matrix.h"
#include "model.h"
#include "conte_data.h"
#include "joint.h"
#include "plwork.h"
#include "motion.h"
#include "pllook.h"
#include "conte.h"
#include "camera.h"
#include "stgnow.h"
#include "screen.h"

#pragma inline( look_end )

/* how far a head turns from the body, and how it leans as it does */
typedef struct HEAD_LIMIT {
	Uint16	x_min, x_max ;		/* up and down */
	Uint16	y_max, y_min ;		/* to the sides; the other way round for move_foot -1 */
	Sint16	x_ofs, y_ofs ;		/* added to the way to the target */
	Sint16	lean_x, lean_z ;	/* the part of its turn it leans by, in 256ths */
} HEAD_LIMIT ;

/* the sides of the edge an eye stays in. Its corners are pairs of angles, about y and x, the first again at the
   end */
#define EYE_EDGE_MAX	8

typedef struct HEAD_DATA {
	const HEAD_LIMIT	*limit ;	/* standing, in a crouch, and HELENA's low stance */
	const Sint16		*eye ;
	Sint32	unk_08 ;				/* not read */
	Float	height ;				/* of the eyes over the head's joint */
} HEAD_DATA ;

/* the scene in which the heads are held back more */
#define SCENE_HEAD_LIMIT	40
/* the scene of AYANE and EIN before their fight: in it and in SCENE_WARP, ZACK's and LEON's, only the eyes follow */
#define SCENE_AYANE_EIN		51

/* the codes of a gaze's script */
#define GAZE_END		0
#define GAZE_WAIT		1		/* the frames */
#define GAZE_SET		0x10	/* a target */
#define GAZE_MOVE		0x11	/* the frames, and the target to come to in them */

/* what a target's point is measured from */
#define GAZE_WORLD		0x80
#define GAZE_OWN		0x81
#define GAZE_CHEST		0x82
#define GAZE_HEAD		0x83
#define GAZE_WAIST		0x84
#define GAZE_VIEW		0x85

#define LOW16( x )		( ( x ) & 0xFFFF )

/* a script that only holds its target */
static Uint8 gaze_hold[] = { GAZE_END } ;

static HEAD_LIMIT head_limit[] = {
	{ 0xD556, 0x0AAA, 0x3555, 0xD556, 0, 0, 25, 25 },
	{ 0xD556, 0x0AAA, 0x3555, 0xD556, 0, 0, 25, 25 }
} ;

static HEAD_LIMIT head_limit_tina[] = {
	{ 0xD556, 0x0AAA, 0x3555, 0xD556, 546, 0, 25, 25 },
	{ 0xD556, 0x0AAA, 0x3555, 0xD556, 546, 0, 25, 25 }
} ;

static HEAD_LIMIT head_limit_jannlee[] = {
	{ 0xD556, 0x0AAA, 0x3555, 0xE000, 0, -3640, -51, -51 },
	{ 0xD556, 0x0AAA, 0x3555, 0xD556, 910, -3640, -38, -38 }
} ;

static HEAD_LIMIT head_limit_ein[] = {
	{ 0xD556, 0x0AAA, 0x3555, 0xD556, 546, 0, 25, 25 },
	{ 0xD556, 0x0AAA, 0x3555, 0xD556, 546, 0, 25, 25 }
} ;

static HEAD_LIMIT head_limit_hayabusa[] = {
	{ 0xD556, 0x0AAA, 0x3555, 0xD556, 910, 0, 25, 25 },
	{ 0xD556, 0x0AAA, 0x3555, 0xD556, 910, 0, 25, 25 }
} ;

static HEAD_LIMIT head_limit_kasumi[] = {
	{ 0xD556, 0x0AAA, 0x3555, 0xD556, 1820, -2730, 25, 25 },
	{ 0xD556, 0x0AAA, 0x3555, 0xD556, 2730, -1820, 25, 38 }
} ;

static HEAD_LIMIT head_limit_genfu[] = {
	{ 0xD556, 0x071C, 0x3555, 0xD556, 1820, -1820, 51, 76 },
	{ 0xD556, 0x071C, 0x3555, 0xD556, 1820, -1820, 51, 76 }
} ;

static HEAD_LIMIT head_limit_helena[] = {
	{ 0xD556, 0x0AAA, 0x3555, 0xD556, 1820, 0, 51, 51 },
	{ 0xDC72, 0x0AAA, 0x31C7, 0xCE39, 3640, -364, 51, 89 },
	{ 0xD556, 0x0012, 0x2AAA, 0xC71D, 1820, -1820, 51, 51 }
} ;

static HEAD_LIMIT head_limit_leon[] = {
	{ 0xD556, 0x0AAA, 0x3555, 0xD556, 546, 0, 25, 25 },
	{ 0xD556, 0x0AAA, 0x3555, 0xD556, 546, 0, 25, 25 }
} ;

static HEAD_LIMIT head_limit_bass[] = {
	{ 0xE000, 0x0012, 0x238E, 0xDC72, 910, 0, 51, 38 },
	{ 0xE000, 0x0AAA, 0x2000, 0xE000, 1820, 0, 64, 76 }
} ;

static HEAD_LIMIT head_limit_raidou[] = {
	{ 0xD556, 0x0AAA, 0x3555, 0xD556, 546, 0, 25, 25 },
	{ 0xD556, 0x0AAA, 0x3555, 0xD556, 546, 0, 25, 25 }
} ;

static HEAD_LIMIT head_limit_leifang[] = {
	{ 0xD556, 0x0AAA, 0x3555, 0xD556, 546, 0, 25, 25 },
	{ 0xD556, 0x0AAA, 0x3555, 0xD556, 546, 0, 25, 25 }
} ;

static HEAD_LIMIT head_limit_ayane[] = {
	{ 0xE000, 0x0AAA, 0x3555, 0xD556, 2730, -1820, 51, 38 },
	{ 0xD556, 0x0AAA, 0x3555, 0xD556, 2730, -1820, 51, 38 }
} ;

static HEAD_LIMIT head_limit_bankotsubou[] = {
	{ 0xE38F, 0x038E, 0x2AAA, 0xE000, -910, -4551, -12, 64 },
	{ 0xD556, 0x0AAA, 0x3555, 0xD556, 546, 0, 25, 25 }
} ;

static HEAD_LIMIT head_limit_scene[] = {
	{ 0xEAAB, 0x038E, 0x1C71, 0xE38F, 0, -3640, -12, 25 }
} ;

static Sint16 eye_edge_kasumi[( EYE_EDGE_MAX + 1 ) * 2] = {
	-2366, 0, -1274, 3458, 182, 3822, 2002, 3094, 2730, 182,
	2184, -2912, 728, -4004, -1092, -3276, -2366, 0
} ;

static Sint16 eye_edge_ayane[( EYE_EDGE_MAX + 1 ) * 2] = {
	-3094, 0, -2548, 3276, -546, 4369, 1456, 3458, 2366, 0,
	1638, -2730, -182, -4187, -2184, -3276, -3094, 0
} ;

static Sint16 eye_edge_tina[( EYE_EDGE_MAX + 1 ) * 2] = {
	-2002, 0, -1456, 3276, -364, 4369, 1456, 3458, 2548, 0,
	1638, -3276, -182, -4369, -1456, -3276, -2002, 0
} ;

static Sint16 eye_edge_leifang[( EYE_EDGE_MAX + 1 ) * 2] = {
	-2366, 0, -1820, 3276, -364, 4369, 1456, 3094, 2366, -182,
	1638, -3276, -182, -4369, -1638, -3276, -2366, 0
} ;

static Sint16 eye_edge_helena[( EYE_EDGE_MAX + 1 ) * 2] = {
	-2366, 0, -1638, 3549, -182, 4460, 1638, 3367, 2002, -182,
	1638, -3367, -182, -4460, -1638, -3367, -2366, 0
} ;

static Sint16 eye_edge_bass[( EYE_EDGE_MAX + 1 ) * 2] = {
	-1820, 0, -1456, 3822, 182, 4733, 2184, 3822, 2730, 0,
	2184, -3640, -182, -4733, -1456, -3640, -1820, 0
} ;

static Sint16 eye_edge[( EYE_EDGE_MAX + 1 ) * 2] = {
	-1820, 0, -1456, 4004, 0, 4551, 1456, 4004, 1820, 0,
	1456, -2730, 0, -3640, -1456, -2730, -1820, 0
} ;

static Sint16 eye_edge_ein[( EYE_EDGE_MAX + 1 ) * 2] = {
	-1456, 0, -1092, 4004, 0, 4551, 1092, 4004, 1456, 0,
	1092, -2730, 0, -3640, -1092, -2730, -1456, 0
} ;

static HEAD_DATA head_data[FIGHTER_MAX] = {
	{ head_limit, eye_edge, 0, 0.2F },	/* ZACK */
	{ head_limit_tina, eye_edge_tina, 0, 0.105F },	/* TINA */
	{ head_limit_jannlee, eye_edge, 0, 0.105F },	/* JANNLEE */
	{ head_limit_ein, eye_edge_ein, 0, 0.105F },	/* EIN */
	{ head_limit_hayabusa, eye_edge_ein, 0, 0.2F },	/* HAYABUSA */
	{ head_limit_kasumi, eye_edge_kasumi, 0, 0.2F },	/* KASUMI */
	{ head_limit_genfu, eye_edge, 0, 0.105F },	/* GENFU */
	{ head_limit_helena, eye_edge_helena, 0, 0.105F },	/* HELENA */
	{ head_limit_leon, eye_edge, 0, 0.105F },	/* LEON */
	{ head_limit_bass, eye_edge_bass, 0, 0.105F },	/* BASS */
	{ head_limit, eye_edge, 0, 0.105F },	/* MAM */
	{ head_limit, eye_edge, 0, 0.105F },	/* RAIDOU */
	{ head_limit_leifang, eye_edge_leifang, 0, 0.105F },	/* LEIFANG */
	{ head_limit_ayane, eye_edge_ayane, 0, 0.2F },	/* AYANE */
	{ head_limit, eye_edge, 0, 0.2F },	/* WAKABASS */
	{ head_limit, eye_edge, 0, 0.105F },	/* INDIA */
	{ head_limit, eye_edge, 0, 0.105F },	/* ROLAND */
	{ head_limit_bankotsubou, eye_edge, 0, 0.2F }	/* BANKOTSUBOU */
} ;

void look_init( Sint32 pl )
{
	LOOK *w = &look[pl] ;
	Sint32 y, z, x, i, chr ;
	Uint8 *d ;

	if( scene_keep ) {
		x = w->ang_x ;
		y = w->ang_y ;
		z = w->ang_z ;
	}
	for( i = sizeof( LOOK ), d = ( Uint8 * )w ; i > 0 ; d++, i-- ) *d = 0 ;
	if( scene_keep ) {
		w->ang_x = x ;
		w->ang_y = y ;
		w->ang_z = z ;
	}
	chr = chr_shown[pl].chr ;
	w->height = head_data[chr].height ;
	w->point = NULL ;
	w->mode = LOOK_NONE ;
	w->side = 0 ;
	w->held = 0 ;
	w->unk_49 = 0 ;
	look_mot[pl] = LOOK_MOT_NONE ;
	look_hold[pl] = 0 ;
}

void work_clear( Uint8 *p, Sint32 n )
{
	Sint32 i ;

	for( i = n ; i > 0 ; i-- ) *p++ = 0 ;
}

/* a frame of the head and the eyes; the current matrix is the body's */
void look_main( Sint32 pl )
{
	LOOK *w = &look[pl] ;
	VECTOR *bone = skeleton_tbl[pl_info[pl].chr] ;
	JOINT *j = joint[pl] ;
	Sint32 mode ;

	nlTranslateV( &bone[BONE_HEAD] ) ;
	if( ( mode = look_mode_get( pl ) ) != LOOK_NONE ) {
		w->mode = mode ;
		if( mode == LOOK_WAIT_TAG ) mode = LOOK_OWN ;
		if( mode == LOOK_WAIT ) mode = LOOK_HEAD | LOOK_EYES ;
		if( mode == LOOK_HEAD || mode == ( LOOK_HEAD | LOOK_EYES ) ) look_head_turn( pl, j ) ;
		else look_head_own( pl, j ) ;
		look_eyes( pl, mode ) ;
	}
	else {
		look_head_keep( pl ) ;
		look_eyes( pl, w->mode ) ;
	}
	look_end() ;
}

/* both look the other in the face */
void look_other( void )
{
	Sint32 i ;

	for( i = 0 ; i <= 1 ; i++ ) {
		LOOK *w = &look[i] ;
		MATRIX *m = &bone_mtx[i ^ 1][BONE_HEAD] ;

		if( !game_hold ) {
			mtx_load_d( m ) ;
			vec_calc_xyz( 0.0F, 0.1F, 0.0F, &w->pos ) ;
		}
	}
}

/* a mix starts from the head as it was turned, not as the motion has it */
void look_joint_set( Sint32 pl )
{
	MATRIX *head = &bone_mtx[pl][BONE_HEAD] ;
	MATRIX *body = &bone_mtx[pl][BONE_CHEST] ;
	JOINT *j = joint[pl] ;
	Sint32 mode = look[pl].mode ;
	MATRIX *m ;
	Float y, z, len ;

	if( look_mot[pl] != LOOK_MOT_KEEP && ( mode == LOOK_HEAD || mode == ( LOOK_HEAD | LOOK_EYES ) ) ) {
		mtx_load_turned( body ) ;
		mtx_mul_d( head ) ;
		m = &joint_mtx ;
		mtx_store_d( m ) ;
		j[1].z = fatan2( m->axis.x.y, m->axis.x.x ) ;
		j[1].x = fatan2( m->axis.y.z, m->axis.z.z ) ;
		y = m->axis.y.z ;
		z = m->axis.z.z ;
		len = sqrt( y * y + z * z ) ;
		j[1].y = fatan2( -m->axis.x.z, len ) ;
	}
}

/* what a fighter does with its head and eyes this frame (LOOK_) */
Sint32 look_mode_get( Sint32 pl )
{
	LOOK *w = &look[pl] ;
	PL_INFO *p = &pl_info[pl] ;
	Sint32 mode ;
	Uint16 move ;
	Sint32 scene ;

	if( fight_stat == FS_REPLAY ) return LOOK_NONE ;
	if( w->mode == LOOK_NONE ) return LOOK_OWN ;
	if( game_hold != 0 ) return LOOK_NONE ;
	if( 0 ) w->held = 0 ;	/* switched off, a guess; forced */
	if( game_state == GS_PLAY || game_state == GS_ATTRACT ) {
		move = p->move ;
		mode = LOOK_EYES ;
		if( conte_on && !conte_fight ) {
			scene = scene_now ;
			if( scene == SCENE_WARP || scene == SCENE_AYANE_EIN ) return LOOK_EYES ;
			w->held = 1 ;
		}
		else w->held = 0 ;
		if( bone_time <= 2 ) return LOOK_OWN ;
		if( fight_stat == FS_START && intro_pl > 0 ) {
			if( game_mode == MODE_TAG ) return LOOK_WAIT_TAG ;
			return LOOK_WAIT ;
		}
		if( w->mode == LOOK_WAIT_TAG ) return LOOK_OWN ;
		switch( p->act ) {
		case ACT_STAND :
			if( move == MOVE_STAND || move == MOVE_CROUCH ) {
				mode = LOOK_HEAD | LOOK_EYES ;
				break ;
			}
			if( move <= MOVE_CROUCH_DASH_BACK && move != MOVE_RUN && move != MOVE_RUN_END ) {
				if( fight_stat == FS_RESULT && move == MOVE_RISE ) break ;
				mode = LOOK_HEAD | LOOK_EYES ;
				break ;
			}
			if( move == MOVE_GUARD || move == MOVE_GUARD_LOW || move == MOVE_BACK_GUARD || move == MOVE_BACK_GUARD_LOW || move == MOVE_TURNED_FRONT ) {
				mode = LOOK_HEAD | LOOK_EYES ;
				break ;
			}
			if( p->chr == AYANE ) {
				if( move == AYANE_WALK ) {
					mode = LOOK_HEAD | LOOK_EYES ;
					break ;
				}
			}
			if( p->chr == HELENA ) {
				if( move == HELENA_WALK ) {
					mode = LOOK_HEAD | LOOK_EYES ;
					break ;
				}
				if( move >= HELENA_STANCE && move <= HELENA_EVADE_IN && move != HELENA_WALK_IN ) {
					mode = LOOK_HEAD | LOOK_EYES ;
					break ;
				}
				if( move == HELENA_STANCE_UP || move == HELENA_STANCE_UP2 ) {
					mode = LOOK_HEAD | LOOK_EYES ;
					break ;
				}
			}
			if( move >= MOVE_ROUND && move <= MOVE_ROUND_LAST ) {
				mode = LOOK_HEAD | LOOK_EYES ;
				w->held = 1 ;
			}
			break ;
		case ACT_OTHER :
			if( move == MOVE_TURNED_BACK || move == MOVE_TURNED_CROUCH_BACK ) {
				w->held = 1 ;
				mode = LOOK_HEAD | LOOK_EYES ;
				break ;
			}
			if( p->chr == HELENA ) {
				if( move == HELENA_EVADE ) {
					mode = LOOK_HEAD | LOOK_EYES ;
					break ;
				}
				if( fight_stat != FS_RESULT ) {
					if( move == HELENA_STANCE_END ) {
						mode = LOOK_HEAD | LOOK_EYES ;
						break ;
					}
					if( move == HELENA_STANCE_TURNED ) {
						w->held = 1 ;
						mode = LOOK_HEAD | LOOK_EYES ;
						break ;
					}
				}
			}
			if( fight_stat == FS_RESULT ) mode = LOOK_OWN ;
			break ;
		}
		if( look_mot[pl] ) {
			switch( look_mot[pl] ) {
			case LOOK_MOT_ON :
				mode = LOOK_HEAD | LOOK_EYES ;
				break ;
			case 2 :
			case LOOK_MOT_KEEP :
				break ;
			case LOOK_MOT_OWN :
				mode = LOOK_OWN ;
				break ;
			}
		}
		if( look_hold[pl] ) w->held = 1 ;
	}
	else mode = LOOK_OWN ;
	return mode ;
}

/* the head as it was turned last */
void look_head_keep( Sint32 pl )
{
	LOOK *w = &look[pl] ;
	MATRIX *head = &bone_mtx[pl][BONE_HEAD] ;

	nlUnitRotation() ;
	if( fade_on[pl] != 0 ) nlScale( fade_rate[pl], 1.0F, fade_rate[pl] ) ;
	mtx_rot_y( w->ang_y ) ;
	mtx_rot_x( w->ang_x ) ;
	mtx_rot_z( w->ang_z ) ;
	mtx_rot_x( w->ang_x2 ) ;
	mtx_store_d( head ) ;
}

/* the head as the motion has it */
void look_head_own( Sint32 pl, JOINT *j )
{
	LOOK *w = &look[pl] ;
	MATRIX *m ;
	Float a, b, len ;
	Sint32 x, y, z ;

	mtx_rot_z( j[1].z ) ;
	mtx_rot_y( j[1].y ) ;
	mtx_rot_x( j[1].x ) ;
	m = &bone_mtx[pl][BONE_HEAD] ;
	mtx_store_d( m ) ;
	z = fatan2( m->axis.x.y, m->axis.y.y ) ;
	y = fatan2( m->axis.z.x, m->axis.z.z ) ;
	a = m->axis.z.x ;
	b = m->axis.z.z ;
	len = sqrt( a * a + b * b ) ;
	x = fatan2( -m->axis.z.y, len ) ;
	if( m->axis.y.y < 0.0F ) {
		x = LOW16( 0x8000 - x ) ;
		y = LOW16( y + 0x8000 ) ;
		z = LOW16( z + 0x8000 ) ;
	}
	else {
		x = LOW16( x ) ;
		y = LOW16( y ) ;
		z = LOW16( z ) ;
	}
	w->ang_x = x ;
	w->ang_y = y ;
	w->ang_z = z ;
	w->ang_x2 = 0 ;
	m = &bone_mtx[pl][BONE_CHEST] ;
	w->body_x = fatan2( -m->axis.z.y, m->axis.y.y ) ;
	w->body_y = fatan2( -m->axis.x.z, m->axis.x.x ) ;
	y = LOW16( y - w->body_y ) ;
	w->side = 0 ;
	if( y >= 0x2AAA && y <= 0x6AAA ) w->side = 1 ;
	if( y >= 0x9555 && y <= 0xD555 ) w->side = 2 ;
	if( y >= 0x6AAA && y <= 0x9555 ) {
		if( pl_info[pl].foot == 0 ) w->side = 2 ;
		else w->side = 1 ;
	}
}

#define TURN_STEP( a, n, max ) { \
	if( ( a ) < 0x8000 ) { \
		( a ) /= ( n ) ; \
		if( ( a ) >= ( max ) ) ( a ) = ( max ) ; \
	} \
	else { \
		( a ) = ( ( a ) - 0x10000 ) / ( n ) ; \
		if( ( a ) <= -( max ) ) ( a ) = -( max ) ; \
	} \
}

/* the head turned to the target */
void look_head_turn( Sint32 pl, JOINT *j )
{
	LOOK *w = &look[pl] ;
	PL_INFO *p ;
	const HEAD_LIMIT *limit ;
	MATRIX *m ;
	VECTOR pos ;
	Float dx, dz, len ;
	Sint32 x, y, body_x, body_y, lean_x, lean_z, max ;

	do {
		p = &pl_info[pl] ;
		if( conte_on && !conte_fight ) {
			if( scene_now == SCENE_HEAD_LIMIT ) {
				limit = &head_limit_scene[0] ;
				break ;
			}
		}
		limit = head_data[p->chr].limit ;
		if( p->chr == HELENA ) {
			if( p->act == ACT_STAND && p->move >= HELENA_STANCE && p->move <= HELENA_EVADE_IN && p->move != HELENA_WALK_IN ) {
				limit = limit + 2 ;
				break ;
			}
			if( p->act == ACT_OTHER && p->move == HELENA_EVADE ) {
				limit = limit + 2 ;
				break ;
			}
		}
		if( p->crouch ) limit = limit + 1 ;
	} while( 0 ) ;
	vec_calc_xyz( 0.0F, w->height, 0.0F, &pos ) ;
	dx = w->pos.x - pos.x ;
	dz = w->pos.z - pos.z ;
	len = sqrt( dx * dx + dz * dz ) ;
	y = fatan2( dx, dz ) ;
	x = fatan2( -w->pos.y + pos.y, len ) ;
	m = &bone_mtx[pl][BONE_CHEST] ;
	body_x = LOW16( fatan2( -m->axis.z.y, m->axis.y.y ) ) ;
	body_y = LOW16( fatan2( -m->axis.x.z, m->axis.x.x ) ) ;
	x = LOW16( x - body_x ) ;
	y = LOW16( y - body_y ) ;
	if( 0 ) body_y = body_y + 1 ;	/* a guess; forced */

	/* one that is behind it stays on the side it was on */
	if( y >= 0x6AAA && y <= 0x9555 ) {
		if( w->side == 1 ) y = 0x6AAA ;
		else if( w->side == 2 ) y = 0x9555 ;
		else if( pl_info[pl].foot == 0 ) {
			y = 0x9555 ;
			w->side = 2 ;
		}
		else {
			y = 0x6AAA ;
			w->side = 1 ;
		}
	}
	else if( y >= 0x2AAA && y <= 0x6AAA ) {
		if( w->side == 2 ) {
			w->side = 0 ;
			y = 0 ;
		}
		else w->side = 1 ;
	}
	else if( y >= 0x9555 && y <= 0xD555 ) {
		if( w->side == 1 ) {
			w->side = 0 ;
			y = 0 ;
		}
		else w->side = 2 ;
	}
	else w->side = 0 ;

	if( move_foot[pl] == +1 ) {
		x = LOW16( x + limit->x_ofs ) ;
		y = LOW16( y + limit->y_ofs ) ;
	}
	else {
		x = LOW16( x + limit->x_ofs ) ;
		y = LOW16( y - limit->y_ofs ) ;
	}
	if( y < 0x8000 ) {
		if( move_foot[pl] == +1 ) max = limit->y_max ;
		else max = 0x10000 - limit->y_min ;
		if( max < y ) {
			y = max ;
			w->held = 1 ;
		}
	}
	else {
		if( move_foot[pl] == +1 ) max = limit->y_min ;
		else max = 0x10000 - limit->y_max ;
		if( max > y ) {
			y = max ;
			w->held = 1 ;
		}
	}
	if( x < 0x8000 ) {
		if( limit->x_max < x ) x = limit->x_max ;
	}
	else {
		if( limit->x_min > x ) x = limit->x_min ;
	}

	max = y > 0x8000 ? y - 0x10000 : y ;
	lean_z = max * limit->lean_z / 0x100 ;
	max = max > 0 ? max : -max ;
	lean_x = max * limit->lean_x / 0x100 ;

	/* how far there is to go, and the part of it for this frame */
	if( w->held == 0 ) {
		x = LOW16( x + body_x - w->ang_x ) ;
		y = LOW16( y + body_y - w->ang_y ) ;
	}
	else if( w->held == 1 ) {
		x = LOW16( x - w->ang_x + w->body_x ) ;
		y = LOW16( y - w->ang_y + w->body_y ) ;
	}
	TURN_STEP( x, 8, 0x2D8 ) ;
	if( LOW16( w->ang_y - w->body_y ) < 0x8000 ) {
		if( y < 0x8000 ) {
			y /= 8 ;
			max = 0x444 ;
			if( y >= max ) y = max ;
		}
		else {
			y = ( y - 0x10000 ) / 4 ;
			if( y <= -0x888 ) y = -0x888 ;
		}
	}
	else {
		if( y < 0x8000 ) {
			y /= 4 ;
			max = 0x888 ;
			if( y >= max ) y = max ;
		}
		else {
			y = ( y - 0x10000 ) / 8 ;
			if( y <= -0x444 ) y = -0x444 ;
		}
	}
	if( w->held == 0 ) {
		w->ang_x = x = LOW16( w->ang_x + x ) ;
		w->ang_y = y = LOW16( w->ang_y + y ) ;
	}
	else if( w->held == 1 ) {
		w->ang_x = x = LOW16( x + body_x + w->ang_x - w->body_x ) ;
		w->ang_y = y = LOW16( y + body_y + w->ang_y - w->body_y ) ;
	}
	lean_z = LOW16( lean_z - w->ang_z ) ;
	lean_x = LOW16( lean_x - w->ang_x2 ) ;
	TURN_STEP( lean_z, 4, 0x2D8 ) ;
	TURN_STEP( lean_x, 2, 0xB6 ) ;
	w->ang_z = lean_z = LOW16( w->ang_z + lean_z ) ;
	w->ang_x2 = lean_x = LOW16( w->ang_x2 + lean_x ) ;
	w->body_x = body_x ;
	w->body_y = body_y ;

	nlUnitRotation() ;
	mtx_rot_y( y ) ;
	mtx_rot_x( x ) ;
	mtx_rot_z( lean_z ) ;
	mtx_rot_x( lean_x ) ;
	mtx_store_d( &bone_mtx[pl][BONE_HEAD] ) ;
}

/* starts one of the gazes in the character's file, 0 for none */
void gaze_start( Sint32 pl, Sint32 no )
{
	LOOK *w = &look[pl] ;
	Uint32 *file ;

	w->point = NULL ;
	w->script = NULL ;
	w->count = 0 ;
	w->time = 0 ;
	if( no > 0 ) {
		w->motion = pl_info[pl].motion ;
		file = slot_get( pl, MD_GAZE ) ;
		if( file ) {
			w->point = ( VECTOR * )file[0] ;
			w->script = ( Uint8 * )file[no] ;
		}
	}
}

/* a fighter looks at a point about itself, at once or in a time */
void gaze_set( Sint32 pl, Sint32 no, Sint32 time )
{
	LOOK *w = &look[pl] ;
	Uint8 target[2] ;

	target[0] = GAZE_OWN ;
	target[1] = no ;
	w->count = 0 ;
	w->time = time ;
	w->motion = pl_info[pl].motion ;
	w->point = gaze_point ;
	w->script = gaze_hold ;
	w->next.mtx = 0 ;
	w->next.pos = 0 ;
	gaze_target_set( pl, &target[0], time > 0 ? 1 : 0 ) ;
}

/* a frame of a gaze, over with its motion */
void gaze_main( Sint32 pl )
{
	LOOK *w = &look[pl] ;

	if( w->motion != pl_info[pl].motion ) {
		w->point = NULL ;
		return ;
	}
	if( game_hold ) return ;
	gaze_script( pl ) ;
	gaze_move( pl ) ;
	if( w->script ) w->count++ ;
}

/* runs the script on when the time is up */
void gaze_script( Sint32 pl )
{
	LOOK *w = &look[pl] ;
	const Uint8 *s = w->script ;
	Uint8 code ;

	if( s == NULL || w->count < w->time ) return ;
	w->count = 0 ;
	w->time = 0 ;
	if( w->next.pos ) {
		w->now.mtx = w->next.mtx ;
		w->now.pos = w->next.pos ;
	}
	w->next.mtx = NULL ;
	w->next.pos = NULL ;
	while( w->time == 0 ) {
		code = *s ;
		switch( code ) {
		case GAZE_END :
			w->time = 1 ;
			s = NULL ;
			break ;
		case GAZE_WAIT :
			w->time = s[1] ;
			s += 2 ;
			break ;
		case GAZE_SET :
			s = gaze_target_set( pl, s + 1, 0 ) ;
			break ;
		case GAZE_MOVE :
			w->time = s[1] ;
			s = gaze_target_set( pl, s + 2, 1 ) ;
			break ;
		default :
			s = gaze_target_set( pl, s + 1, 0 ) ;
		}
		w->script = s ;
	}
}

/* a target from the script, the one looked at or the next; gives what comes after it */
const Uint8 *gaze_target_set( Sint32 pl, const Uint8 *s, Sint32 next )
{
	LOOK *w = &look[pl] ;
	GAZE *g ;
	Uint8 from, no ;
	MATRIX *m ;

	if( next == 0 ) g = &w->now ;
	else g = &w->next ;
	from = s[0] ;
	no = s[1] ;
	m = bone_mtx[pl] ;
	switch( from ) {
	case GAZE_WORLD : {
		g->mtx = NULL ;
		s += 2 ;
		break ;
	}
	case GAZE_OWN : {
		g->mtx = &pl_mtx[pl] ;
		s += 2 ;
		break ;
	}
	case GAZE_CHEST : {
		g->mtx = m ;
		s += 2 ;
		break ;
	}
	case GAZE_HEAD : {
		g->mtx = &m[BONE_HEAD] ;
		s += 2 ;
		break ;
	}
	case GAZE_WAIST : {
		g->mtx = &m[BONE_WAIST] ;
		s += 2 ;
		break ;
	}
	case GAZE_VIEW : {
		g->mtx = &view_mtx ;
		s += 2 ;
		break ;
	}
	}
	g->pos = &w->point[no] ;
	return s ;
}

#define VEC_MIX( v, a, b, t ) { \
	Float s = 1.0F - ( t ) ; \
	( v )->x = ( a )->x * s + ( b )->x * ( t ) ; \
	( v )->y = ( a )->y * s + ( b )->y * ( t ) ; \
	( v )->z = ( a )->z * s + ( b )->z * ( t ) ; \
}

/* the point looked at now, on its way from one target to the next */
void gaze_move( Sint32 pl )
{
	LOOK *w = &look[pl] ;
	VECTOR pos[2] ;
	Float t ;

	if( w->next.pos ) {
		gaze_pos_get( pl, &w->now, &pos[0] ) ;
		gaze_pos_get( pl, &w->next, &pos[1] ) ;
		t = ( Float )w->count / ( Float )( w->time + 1 ) ;
		VEC_MIX( &w->pos, &pos[0], &pos[1], t ) ;
	}
	else gaze_pos_get( pl, &w->now, &w->pos ) ;
}

/* a target's place in the world; its point is turned left to right for move_foot -1 */
void gaze_pos_get( Sint32 pl, GAZE *g, VECTOR *out )
{
	LOOK *w = &look[pl] ;
	VECTOR *pos = g->pos ;

	if( pos == NULL ) pos = &w->pos ;
	do {
		if( g->mtx == NULL ) {
			out->x = pos->x ;
			out->y = pos->y ;
			out->z = pos->z ;
			break ;
		}
		else if( g->mtx == &view_mtx ) {
			mtx_load_d( &view_mtx ) ;
			nlFastInvertMatrix() ;
		}
		else mtx_load_d( g->mtx ) ;
		if( move_foot[pl] == -1 ) out->x = -pos->x ;
		else out->x = pos->x ;
		out->y = pos->y ;
		out->z = pos->z ;
		vec_calc( out, out ) ;
	} while( 0 ) ;
}

void look_eyes_set( Sint32 pl, Sint32 mode )
{
	look_eyes( pl, mode ) ;
}

void look_end( void )
{
}

/* the eyes: put in the head, and turned to the target as far as they go */
void look_eyes( Sint32 pl, Sint32 mode )
{
	MATRIX *head, *eye ;
	LOOK *w ;
	VECTOR *bone, *pos ;
	const Sint16 *e ;
	VECTOR v ;
	Float len ;
	Sint32 i, k, x, y, t, ey, dx, dy, d, min, far ;

	head = &bone_mtx[pl][BONE_CHEST] ;
	w = &look[pl] ;
	eye = &head[BONE_EYE] ;
	head += BONE_HEAD ;
	bone = &skeleton_tbl[pl_info[pl].chr][BONE_EYE] ;
	pos = &w->pos ;
	v.x = pos->x - head->axis.pos.x ;
	v.y = pos->y - head->axis.pos.y ;
	v.z = pos->z - head->axis.pos.z ;
	len = nlScalor( &v ) ;
	do {
		if( len != 0.0F ) {
			if( len > 1.0F ) {
				w->dist = len ;
				break ;
			}
			else {
				w->dist = 1.0F ;
				len = 1.0F / len ;
			}
			pos->x = head->axis.pos.x + v.x * len ;
			pos->y = head->axis.pos.y + v.y * len ;
			pos->z = head->axis.pos.z + v.z * len ;
		}
	} while( 0 ) ;
	if( conte_on && !conte_fight ) {
		mode &= ~LOOK_EYES ;
		if( pl == 0 && ( look_set & 1 ) ) {
			pos = &look_pos[0] ;
			mode |= LOOK_EYES ;
		}
		if( pl == 1 && ( look_set & 2 ) ) {
			pos = &look_pos[1] ;
			mode |= LOOK_EYES ;
		}
		w->pos.x = pos->x ;
		w->pos.y = pos->y ;
		w->pos.z = pos->z ;
	}
	if( w->point ) {
		gaze_main( pl ) ;
		pos = &w->pos ;
		mode = LOOK_EYES | mode ;
	}
	for( e = head_data[pl_info[pl].chr].eye, far = 0xE38, i = 1 ; i >= 0 ; i-- ) {
		mtx_load_d( head ) ;
		nlTranslateV( bone ) ;
		mtx_store_d( eye ) ;
		if( mode == LOOK_EYES || mode == ( LOOK_HEAD | LOOK_EYES ) ) {
			v.x = pos->x - eye->axis.pos.x ;
			v.y = pos->y - eye->axis.pos.y ;
			v.z = pos->z - eye->axis.pos.z ;
			mtx_load_turned( head ) ;
			nlCalcVector( &v, &v ) ;
			y = LOW16( fatan2( v.x, v.z ) ) ;
			len = sqrt( v.x * v.x + v.z * v.z ) ;
			x = LOW16( fatan2( -v.y, len ) ) ;
			x = x > 0x8000 ? x - 0x10000 : x ;
			y = y > 0x8000 ? y - 0x10000 : y ;
			/* the second goes with the first when the two would turn far apart */
			if( i == 0 && w->eye[0].y < -0x71C && y > far ) y = w->eye[0].y ;
			min = 0x400 ;
			for( k = 0 ; k < EYE_EDGE_MAX ; e += 2, k++ ) {
				dx = e[0] - e[2] ;
				dy = e[1] - e[3] ;
				ey = e[1] ;
				if( i == 0 ) {
					ey = -ey ;
					dy = -dy ;
				}
				d = y * dx ;
				d -= x * dy ;
				if( d ) {
					t = dx * ey - e[0] * dy ;
					d = d / 0x400 ;
					d = t / d ;
					if( d > 0 && d < 0x400 && min > d ) min = d ;
				}
			}
			e -= EYE_EDGE_MAX * 2 ;
			if( min > 0 && min < 0x400 ) {
				x = x * min / 0x400 ;
				y = y * min / 0x400 ;
			}
			if( i ) {
				w->eye[0].x = x ;
				w->eye[0].y = y ;
			}
			else {
				w->eye[1].x = x ;
				w->eye[1].y = y ;
			}
			mtx_load_d( eye ) ;
			mtx_rot_y( y ) ;
			mtx_rot_x( x ) ;
			mtx_store_d( eye ) ;
		}
		eye++ ;
		bone++ ;
	}
}
