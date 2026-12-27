/* What is under the players and round them: the floor that hurts, the walls and edges a hit sends
   them at, and where one who goes over an edge lands. */

#include "types.h"
#include "sega.h"
#include "chr_id.h"
#include "gamenow.h"
#include "stg_id.h"
#include "game.h"
#include "player.h"
#include "movedata.h"
#include "throwmove.h"
#include "hitmap.h"
#include "model.h"
#include "camera.h"
#include "stg.h"
#include "ground.h"
#include "matrix.h"
#include "plfly.h"
#include "plmain.h"
#include "plpos.h"
#include "plcall.h"
#include "scroll.h"
#include "judge.h"
#include "motion.h"
#include "pllook.h"
#include "plwork.h"
#include "stgnow.h"
#include "angle.h"

/* the columns of fall_damage: what FLOOR_HURT and the walls that burst do, by fall_level */
enum {
	FD_RATE,		/* of a throw's damage */
	FD_BASE,		/* and added to it */
	FD_DOWN,		/* hit while down */
	FD_FALL,		/* sent there by a hit */
	FD_MAX
} ;

/* where a player lands from a stage's edge */
typedef struct EDGE_LAND {
	Float	x, y, z;
	Uint16	ang;
	Uint8	next;			/* 0e: 1 when the other stage loaded comes up */
	Sint8	kind;			/* 0f: EDGE_INFO.kind when it doesn't */
} EDGE_LAND;

/* a stage with an edge. EDGE_INFO.kind: */
#define EDGE_NONE		( -1 )	/* it has none */
#define EDGE_TO_MID		0		/* the landing becomes the middle */
#define EDGE_FROM_MID	1		/* the way back from that */
#define EDGE_STAY		2		/* nothing is moved */

#define EDGE_LIST_END	0xFF

typedef struct EDGE_INFO {
	Uint8	stg;			/* 00: EDGE_LIST_END ends the list */
	Sint8	kind;			/* 01: EDGE_ */
	EDGE_LAND	*pos;		/* 04: by stg_part */
	Float	y;				/* 08: how far below the ground it falls */
} EDGE_INFO;

/* a place on the ground */
typedef struct POS_XZ {
	Float	x, z;
} POS_XZ;

/* plmove.c's and plmain.c's, with the types they are called with here: plmove.h has others, and the match
   needs these */
extern Sint32 throw_fall_hit_get( Sint32 pl ) ;
extern Sint32 throw_fall_ck( Sint32 pl ) ;
extern Sint32 throw_edge_stay_get( Sint32 pl ) ;
extern Sint32 damage_get( Sint32 pl ) ;
extern Sint32 move_attack( Sint32 pl ) ;
extern Sint32 opp_away_ck( Sint32 pl ) ;
extern Uint8 move_act( Sint32 move, Sint32 pl ) ;
extern void move_time_get() ;
extern Sint32 pl_cond_ck( Sint32 pl, Sint32 no ) ;
extern void fall_move_set( Sint32 move, Sint32 pl ) ;
extern Uint8 react_act_get( Sint32 move, Sint32 pl ) ;
extern Sint32 react_side_get( Sint32 move, Sint32 pl ) ;
extern Sint32 throw_wall_get( Sint32 pl ) ;

Uint16 edge_react_get( PL_INFO *p, Sint32 kind ) ;
void edge_fall( Sint32 pl ) ;
void edge_hang( Sint32 pl ) ;
void floor_break_ck( Sint32 pl ) ;
void floor_break_main( Sint32 *over ) ;
Uint8 hurt_floor_ck( Float x, Float z ) ;
Uint8 away_now_ck( Sint32 pl ) ;
Uint8 wall_near_ck( Float x, Float z ) ;
void edge_pos_set( Sint32 pl ) ;
Uint8 push_ck( Sint32 pl ) ;
Uint8 fall_ck( Sint32 pl ) ;
void push_over( Sint32 *over ) ;
void push_hit( Sint32 *over ) ;
Uint8 edge_free_ck( Sint32 pl ) ;
Uint8 edge_stay_ck( Sint32 pl ) ;
Sint8 edge_land_get( EDGE_LAND *pos ) ;
Float edge_y_get( void ) ;
void stage_change( Sint32 pl ) ;

/* the reactions at a wall or an edge, for one hit from the front and from behind */
typedef struct EDGE_REACT {
	Sint16	front, back;
	Sint16	front2, back2;		/* with the head down (edge_react), or the face (edge_fall_react) */
} EDGE_REACT;

/* a throw that goes on over an edge: the thrower's moves, each one's other a number after it */
typedef struct THROW_NEXT {
	Uint8	chr;
	Uint16	move;			/* 02: the throw, MOVE_NONE for none */
	Uint16	wall;			/* 04: at the edge, or the wall before it */
	Uint16	over;			/* 06: over the edge */
	Uint16	land;			/* 08: as they land */
	Float	dist;			/* 0c: how near that must be */
	Uint8	back;			/* 10: it is behind the thrower */
	Float	y;				/* 14 */
} THROW_NEXT;

#define THROW_NEXT_MAX	7

#define STG_CK( no )	( ( STG_NOW == ( no ) ) ? 1 : 0 )

/* a stage with a wall that breaks and an edge behind it */
#define STG_BREAK_CK()	( ( STG_NOW == STG_OPERA || STG_NOW == STG_OPERA2 || STG_NOW == STG_CHURCH || STG_NOW == STG_AERIAL_GARDEN || \
	STG_NOW == STG_WATER_FALL || STG_NOW == STG_FIREFLY || STG_NOW == STG_WATER_FALL_NIGHT || \
	( STG_NOW == STG_DRAGON_HILLS && stg_part_now == 2 ) ) ? 1 : 0 )

/* a stage that ends in an edge all round */
#define STG_RIM_CK()	( ( STG_NOW == STG_AERIAL_GARDEN || STG_NOW == STG_WATER_FALL || STG_NOW == STG_FIREFLY || \
	STG_NOW == STG_WATER_FALL_NIGHT ) ? 1 : 0 )

/* hit from behind */
#define HIT_BACK_CK( p )	( p->hit_kind == HIT_BACK || p->hit_kind == HIT_COUNTER_BACK || p->hit_kind == HIT_LOW_BACK || \
	p->hit_kind == HIT_LOW_COUNTER_BACK || p->hit_kind == HIT_AIR_BACK )

#define FLOOR_SLIP_CK( k )	( ( ( k ) == FLOOR_WET2 || ( k ) == FLOOR_WET ) ? 1 : 0 )

/* against the wall: its back to it, or its front when it was hit from behind */
#define WALL_ANG_SET( p, pl ) { \
	p->ang = wall_ang[pl] - 0x4000 ; \
	if( !HIT_BACK_CK( p ) ) p->ang += 0x8000 ; \
}

/* where one who goes over an edge lands: the place, the way it faces, and which comes after it */
EDGE_LAND stg07_land[] = {
	{ 0.0F, -10.0F, 21.0F, 0x4000, 0, 0 },
	{ 0.0F, -10.0F, -21.0F, 0x4000, 0, 0 },
} ;

EDGE_LAND stg00_land[] = {
	{ 0.0F, -32.0F, 26.0F, 0x0000, 1, 0 },
	{ 0.0F, -16.0F, 26.0F, 0x0000, 1, 0 },
} ;

EDGE_LAND stg10_land[] = {
	{ 0.0F, -11.0F, 5.0F, 0x0000, 1, 0 },
	{ 11.25F, -11.0F, 5.0F, 0x0000, 1, 0 },
	{ -11.25F, -11.0F, 5.0F, 0x0000, 1, 0 },
	{ 0.0F, -11.0F, 15.0F, 0x0000, 0, 0 },
	{ 0.0F, -11.0F, 15.0F, 0x0000, 0, 1 },
} ;

EDGE_LAND stg12_land[] = {
	{ 0.0F, -15.6F, -25.0F, 0x0000, 1, 0 },
	{ 0.0F, -15.6F, 25.0F, 0x8000, 1, 0 },
	{ -25.0F, -15.6F, 0.0F, 0x4000, 1, 0 },
	{ 25.0F, -15.6F, 0.0F, 0xC000, 1, 0 },
} ;

EDGE_LAND stg15_land[] = {
	{ -26.454F, -15.7F, -12.914F, 0x0000, 1, 0 },
	{ 15.4643F, -15.7F, 33.057F, 0x4AE3, 1, 0 },
	{ -25.4175F, -15.7F, -5.0476F, 0xF156, 0, 0 },
	{ -25.4175F, -15.7F, -5.0476F, 0xF156, 0, 1 },
} ;

EDGE_LAND stg20_land[] = {
	{ 10.2513F, -8.96F, -24.748F, 0xE000, 0, 0 },
	{ 10.2513F, -11.52F, 24.748F, 0x2000, 0, 0 },
} ;

EDGE_INFO stg_edge[] = {
	{ STG_WHITE_STORM, EDGE_TO_MID, stg00_land, -3.0F },
	{ STG_BLUE_CAVE, EDGE_FROM_MID, stg00_land, 0.0F },
	{ STG_DEATH_VALLEY, EDGE_STAY, NULL, 0.0F },
	{ STG_OPERA, EDGE_TO_MID, stg10_land, 0.0F },
	{ STG_OPERA2, EDGE_FROM_MID, stg10_land, 0.0F },
	{ STG_CHURCH, EDGE_TO_MID, stg12_land, 0.0F },
	{ STG_CHURCH2, EDGE_FROM_MID, stg12_land, 0.0F },
	{ STG_AERIAL_GARDEN, EDGE_TO_MID, stg15_land, -1.0F },
	{ STG_WATER_FALL, EDGE_FROM_MID, stg15_land, -1.0F },
	{ STG_FIREFLY, EDGE_TO_MID, stg15_land, -1.0F },
	{ STG_WATER_FALL_NIGHT, EDGE_FROM_MID, stg15_land, -1.0F },
	{ STG_SPIRAL, EDGE_TO_MID, stg20_land, -1.0F },
	{ STG_DRAGON_HILLS, EDGE_STAY, NULL, 0.0F },
	{ STG_UNDULATION, EDGE_TO_MID, stg07_land, 0.0F },
	{ EDGE_LIST_END },
} ;

/* a part of a throw's damage, and a little more so that a whole number isn't cut to the one below */
#define FALL_RATE( r )	( ( r ) + 0.0001F )

/* what a fall or a slam does, by fall_level */
Float fall_damage[][FD_MAX] = {
	{ 0.0F, 0.0F, 0.0F, 0.0F },
	{ FALL_RATE( 0.08F ), 2.0F, 5.0F, 5.0F },
	{ FALL_RATE( 0.16F ), 4.0F, 10.0F, 10.0F },
	{ FALL_RATE( 0.32F ), 8.0F, 20.0F, 20.0F },
	{ FALL_RATE( 0.64F ), 16.0F, 40.0F, 40.0F },
} ;

/* the pieces of wall a player may be thrown at, by stage */
POS_XZ stg13_side[] = {
	{ 2.33577F, -37.645F }, { -2.33577F, -37.645F }, { -10.93458F, 14.2497F },
	{ -6.37337F, 14.2497F }, { 6.37337F, 14.2497F }, { 10.93458F, 14.2497F },
} ;

POS_XZ stg15_side[] = {
	{ 26.96288F, -21.42215F }, { 23.36651F, -21.26052F }, { 23.10295F, -21.50039F },
	{ 22.94128F, -25.09677F }, { 24.44405F, 2.71528F }, { 24.18046F, 2.47541F },
	{ 24.01885F, -1.12096F }, { 24.25872F, -1.38453F },
} ;

POS_XZ stg26_side[] = {
	{ 3.78041F, -4.86899F }, { 3.85887F, -3.24088F }, { 4.17119F, 3.2396F },
	{ 4.24975F, 4.86971F },
} ;

POS_XZ stg18_side[] = {
	{ -6.44F, 6.87F }, { -5.0F, 8.76F }, { -2.35F, 9.62F },
	{ -0.39F, 9.18F }, { 3.15F, 8.38F }, { 5.21F, 8.07F },
	{ 7.0F, 6.1F }, { 8.75F, 1.02F },
} ;

POS_XZ stg21_side[] = {
	{ -32.05287F, 23.45698F }, { -28.4538F, 23.53865F }, { -24.85473F, 23.62033F },
	{ -21.25566F, 23.702F }, { -17.65658F, 23.78367F }, { -14.05751F, 23.86535F },
	{ -10.45843F, 23.94702F }, { -6.85936F, 24.0287F }, { -3.26029F, 24.11037F },
	{ 0.33879F, 24.19205F }, { 3.93786F, 24.27372F },
} ;

POS_XZ stg24_side[] = {
	{ 3.0F, 0.0F }, { 3.0F, 4.25F },
} ;

/* the end of the ground for a throw in the air, then the sides of the ways over the edges, by stage: lines
   from x, z to x, z that a player is kept to the right of */
Float stg15_rim[][4] = {
	{ 31.5F, -18.0F, 31.5F, -12.5F },
	{ 31.5F, -12.5F, 26.5F, -5.5F },
	{ 32.5F, -13.5F, 30.5F, -11.5F },
} ;

Float stg00_line[][4] = {
	{ 5.0F, 26.0F, -15.0F, 22.5F },
	{ -15.0F, 22.5F, -20.0F, 10.5F },
} ;

Float stg10_line[][4] = {
	{ 16.5F, 3.5F, 17.5F, 6.0F },
	{ -17.5F, 6.0F, -16.5F, 3.5F },
} ;

Float stg15_line[][4] = {
	{ 11.75F, 19.5F, 14.25F, 22.0F },
	{ 10.75F, 25.0F, 8.5F, 21.5F },
	{ -16.5F, -15.0F, -12.0F, -16.5F },
} ;

Float stg15_line2[][4] = {
	{ -11.5F, -10.75F, -18.5F, -8.75F },
} ;

Float stg26_line[][4] = {
	{ -12.0F, 0.5F, -16.0F, 1.0F },
	{ -15.0F, -4.0F, -12.25F, -4.0F },
} ;

Float stg20_line[][4] = {
	{ 11.0F, 15.5F, 15.0F, 20.0F },
	{ 5.0F, 30.0F, 0.5F, 22.5F },
	{ 0.5F, -22.5F, 5.0F, -30.0F },
	{ 15.0F, -20.0F, 11.0F, -15.5F },
} ;

Float stg21_line0[][4] = {
	{ -19.0F, -5.5F, -6.0F, -5.5F },
	{ 7.0F, -0.25F, 30.0F, -0.25F },
} ;

Float stg21_line1[][4] = {
	{ -31.75F, 2.0F, -31.75F, -4.0F },
	{ -31.75F, -4.0F, -26.0F, -4.0F },
	{ -7.25F, 1.5F, -7.25F, 5.5F },
} ;

Float stg21_line2[][4] = {
	{ 7.75F, 12.0F, 7.75F, 15.5F },
} ;

/* the middles of the rails round stage 12, one to a side; */
VECTOR stg12_rail[] = {
	{ 0.0F, 2.89275F, 8.3725F },
	{ 8.5725F, 2.89275F, 0.0F },
	{ 0.0F, 2.78025F, -8.391F },
	{ -8.591F, 2.78025F, 0.0F },
} ;

/* how far in one reaches (z), by how far from its middle (x); */
VECTOR rail_shape[] = {
	{ 2.46164F, 0.0F, 0.0F },
	{ 2.53984F, 0.0F, 0.16953F },
	{ 2.72253F, 0.0F, 0.29584F },
} ;

/* and the same of a wall of stage 15, by the height */
Float wall_shape[][2] = {
	{ 3.5F, 0.3F },
	{ 2.5F, 0.2F },
	{ 1.2F, 0.6F },
} ;

EDGE_REACT edge_react[] = {
	{ MOVE_FLY_WALL, MOVE_FLY_WALL_BACK, MOVE_FLY_WALL_HEAD, MOVE_FLY_WALL_HEAD_BACK },		/* ER_WALL */
	{ MOVE_BREAK_FALL, MOVE_BREAK_FALL_BACK, MOVE_BREAK_FALL_HEAD, MOVE_BREAK_FALL_HEAD_BACK },		/* ER_BREAK_FALL */
	{ MOVE_BREAK, MOVE_BREAK_BACK, MOVE_HEAD_FALL_FAST, MOVE_HEAD_FALL_FAST_BACK },		/* ER_BREAK */
	{ MOVE_EDGE_OVER, MOVE_EDGE_OVER_BACK, MOVE_EDGE_OVER_HEAD, MOVE_EDGE_OVER_HEAD_BACK },		/* ER_EDGE */
	{ MOVE_EDGE_OVER_UP, MOVE_EDGE_OVER_BACK, MOVE_EDGE_OVER_HEAD, MOVE_EDGE_OVER_HEAD_BACK },		/* ER_EDGE_UP */
	{ MOVE_WALL_SIDE, MOVE_WALL_SIDE_BACK, MOVE_WALL_SIDE2, MOVE_WALL_SIDE2_BACK },		/* ER_SIDE */
} ;

EDGE_REACT edge_fall_react[] = {
	{ MOVE_EDGE_FALL, MOVE_EDGE_FALL_BACK, MOVE_EDGE_FALL_FACE, MOVE_EDGE_FALL_END },		/* edge_fall */
	{ MOVE_EDGE_HANG, MOVE_EDGE_HANG_BACK, MOVE_EDGE_HANG_FACE, MOVE_EDGE_HANG_FACE_BACK },		/* edge_hang */
} ;

THROW_NEXT throw_next[THROW_NEXT_MAX] = {
	{ HAYABUSA, HAYABUSA_IZUNA_NEXT, HAYABUSA_IZUNA_EDGE, HAYABUSA_IZUNA_EDGE_OVER, HAYABUSA_IZUNA_EDGE_LAND, 2.0F, 0, 0.0F },
	{ HAYABUSA, HAYABUSA_IZUNA_HIGH_NEXT, HAYABUSA_IZUNA_HIGH_EDGE, HAYABUSA_IZUNA_HIGH_EDGE_OVER, HAYABUSA_IZUNA_HIGH_EDGE_LAND, 2.0F, 1, 0.0F },
	{ HAYABUSA, HAYABUSA_IZUNA_MID_NEXT, HAYABUSA_IZUNA_MID_EDGE, HAYABUSA_IZUNA_MID_EDGE_OVER, HAYABUSA_IZUNA_MID_EDGE_LAND, 2.0F, 1, 0.0F },
	{ HAYABUSA, HAYABUSA_IZUNA_LOW_NEXT, HAYABUSA_IZUNA_LOW_EDGE, HAYABUSA_IZUNA_LOW_EDGE_OVER, HAYABUSA_IZUNA_LOW_EDGE_LAND, 2.0F, 0, 0.0F },
	{ HAYABUSA, MOVE_NONE, HAYABUSA_IZUNA_EDGE_NEXT, HAYABUSA_IZUNA_EDGE_NEXT_OVER, HAYABUSA_IZUNA_EDGE_NEXT_LAND, 2.0F, 0, 2.45972F },
	{ HAYABUSA, MOVE_NONE, HAYABUSA_IZUNA_BACK_EDGE_NEXT, HAYABUSA_IZUNA_BACK_EDGE_NEXT_OVER, HAYABUSA_IZUNA_BACK_EDGE_NEXT_LAND, 2.0F, 1, 2.45972F },
	{ BANKOTSUBOU, BANKOTSUBOU_THROW_DOWN_FRONT2, BANKOTSUBOU_THROW_DOWN_FRONT2_EDGE, BANKOTSUBOU_THROW_DOWN_FRONT2_EDGE_OVER, BANKOTSUBOU_THROW_DOWN_FRONT2_EDGE_LAND, 2.0F, 0, 0.0F },
} ;

/* the damage a floor that hurts does to one who falls on it, who is then let go of if thrown, and that of a slam
   against a wall (fall_damage) */
void ground_main( void )
{
	Sint32 pl ;

	for( pl = 0 ; pl < PL_MAX ; pl ++ ) {
		Uint8 on ;
		Sint16 damage = 0 ;
		PL_INFO *p = &pl_info[pl] ;
		Sint32 opl ;
		PL_INFO *op = ( opl = pl ^ 1 ) + pl_info ;
		VECTOR pos ;
		Float x, z ;

		x = bone_pos[pl][BONE_HEAD][VEC_X] + pos_moved[0] ;
		z = bone_pos[pl][BONE_HEAD][VEC_Z] + pos_moved[1] ;
		on = 0 ;
		slam_floor[pl] = 0 ;
		if( p->fall_done == 0 || p->slam == SLAM_FLOOR ) {
			if( ( p->act == ACT_HIT || p->act == ACT_DOWN_HIT || p->act == ACT_THROWN || p->act == ACT_HELD ) &&
				( ( p->fall == FALL_DOWN && p->wall_part != WALL_PART_ALL ) || p->slam == SLAM_FLOOR ) ) {
				if( p->slam != SLAM_FLOOR ) p->fall_done = 1 ;
				if( hurt_floor_ck( p->x, p->z ) == 1 ) {
					on = 1 ;
					pos.x = p->x ;
					pos.y = ground_y_get( pl ) ;
					pos.z = p->z ;
				} else if( hurt_floor_ck( x, z ) == 1 ) {
					on = 1 ;
					pos.x = x ;
					pos.y = ground_y_pos( pl, x, z ) ;
					pos.z = z ;
				}
				if( on == 1 ) {
					if( p->act == ACT_THROWN || p->act == ACT_HELD ) {
						if( throw_fall_hit_get( pl ) ) {
							if( p->hit_no ) damage_no[pl] = p->hit_no ;
							p->let_go = 1 ;
							if( !throw_fall_ck( pl ) || p->slam == SLAM_FLOOR || !( p->ukemi & UKEMI_ON ) ) {
								damage = damage_get( pl ) * fall_damage[fall_level][FD_RATE] + fall_damage[fall_level][FD_BASE] ;
							}
						}
					} else if( p->act == ACT_DOWN_HIT ) {
						if( op->act == ACT_DOWN_ATT ) {
							Sint32 no ;
							MD_DOWN_ATT_REC *rec = slot_get( pl ^ 1, MD_DOWN_ATT ) ;

							no = move_attack( opl ) ;
							if( rec[no].fall_hit == 1 ) {
								p->let_go = 1 ;
								damage = fall_damage[fall_level][FD_DOWN] ;
							}
						}
					} else {
						p->let_go = 1 ;
						if( !( p->ukemi & UKEMI_ON ) ) damage = fall_damage[fall_level][FD_FALL] ;
					}
					if( p->slam == SLAM_FLOOR ) slam_floor[pl] = 1 ;
					p->damage += damage ;
					p->combo_damage += damage ;
					if( p->life && p->life <= p->damage ) {
						if( p->act != ACT_THROWN && p->act != ACT_HELD ) last_hit_kind = LAST_HIT_OTHER ;
					}
				}
			}
		} else {
			if( !( p->act == ACT_HIT || p->act == ACT_DOWN_HIT || p->act == ACT_HELD || p->act == ACT_THROWN ) ||
				( ( p->act == ACT_HELD || p->act == ACT_THROWN ) && pl_old2[pl].move != p->move ) ) {
				p->fall_done = 0 ;
				p->ukemi = 0 ;
				fall_high[pl] = 1 ;
			}
		}
		if( on == 1 && p->let_go == 1 ) {
			fall_high[pl] = 0 ;
			air_rate_on[pl] = 1 ;
			air_rate[pl] = 0.5F ;
		}
		if( p->slam == SLAM_WALL ) {
			if( p->hit_no ) damage_no[pl] = p->hit_no ;
			damage = damage_get( pl ) * fall_damage[fall_level][FD_RATE] + fall_damage[fall_level][FD_BASE] ;
			p->damage += damage ;
			p->combo_damage += damage ;
		}
		if( p->slam ) p->slam = SLAM_NONE ;
	}
}

/* where the bodies are, and were */
void pos_save( void )
{
	Sint32 pl ;

	for( pl = 0 ; pl < PL_MAX ; pl ++ ) {
		PL_INFO *p = &pl_info[pl] ;

		if( p->act == ACT_STAND || getup_move[pl] == 1 ) wall_hit[pl] = 0 ;
		if( p->act != ACT_HIT ) tag_air_no[pl] = 0 ;
		body_pos[pl][1] = body_pos[pl][0] ;
		body_pos[pl][0].x = p->x ;
		body_pos[pl][0].y = bone_pos[pl][BONE_WAIST][VEC_Y] ;
		body_pos[pl][0].z = p->z ;
	}
}

/* whether a wall or an edge may take the player: edge_free for the push from it, edge_stay for
   a fall */
void push_set( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;

	edge_free[pl] = 0 ;
	edge_stay[pl] = 0 ;
	if( edge_over[pl] == EO_GOING ) edge_free[pl] = 1 ;
	if( away_now_ck( pl ) == 1 && edge_drop_on == 0 ) edge_free[pl] = 1 ;
	if( p->act == ACT_HIT && ground_hit[pl][1] == 0 && pl_air_ck( pl ) == 1 ) {
		edge_free[pl] = 1 ;
		if( damage_kind[pl] == DK_TO_WALL || damage_kind[pl] == DK_THROWN ) edge_stay[pl] = 1 ;
	}
	if( ( p->act == ACT_THROWN || p->act == ACT_HELD ) && thrown_land[pl] == 0 && thrown_free[pl] == 1 && p->lying == 0 &&
		( p->fall == FALL_FLY || p->fall == FALL_AIR ) ) {
		edge_free[pl] = 1 ;
		if( throw_edge_stay_get( pl ) == 1 ) edge_stay[pl] = 1 ;
	}
	if( ( p->act == ACT_THROWN || p->act == ACT_HELD ) && throw_over[pl] == 1 && thrown_land[pl] == 1 ) edge_stay[pl] = 1 ;
	if( wall_hit[pl] == 1 ) {
		edge_stay[pl] = 0 ;
		edge_free[pl] = 0 ;
	}
	if( damage_kind[pl] == DK_TO_WALL || damage_kind[pl] == DK_THROWN ) edge_free[pl] = 0 ;
	if( pl_old2[pl].fall == 1 ) {
		edge_free[pl] = 0 ;
		edge_stay[pl] = 0 ;
	}
	if( edge_drop_on == 1 ) {
		edge_free[pl] = 0 ;
		edge_stay[pl] = 0 ;
	}
	if( edge_over[pl ^ 1] ) edge_free[pl] = 0 ;
	if( tag_throw_on[pl] == TAG_THROW_WITH ) {
		edge_free[pl] = 0 ;
		edge_stay[pl] = 0 ;
	}
	if( fight_stat == FS_RESULT && pl == win_pl && edge_over[pl] == EO_NONE ) edge_free[pl] = 0 ;
}

/* a player as the other has gone over an edge: it follows, from where the other went, or is let go if it has lost.
   Until then it can start no move */
void edge_look( Sint32 pl )
{
	Sint32 opl = pl ^ 1 ;
	PL_INFO *p = &pl_info[pl] ;
	PL_INFO *op = &pl_info[opl] ;

	if( ( p->act != ACT_JUMP || p->move != MOVE_EDGE_FOLLOW ) && ( over_pl < 0 || over_pl >= OVER_CHANGE ) &&
		( fight_stat != FS_END || p->life ) && p->edge_drop == ED_NONE && edge_over[pl] != EO_DOWN &&
		( ( op->edge_drop == ED_DROP && air_now_ck( opl ) == 1 ) || edge_over[opl] == EO_DOWN ) ) {
		if( fight_stat == FS_RESULT && pl != win_pl && p->life == 0 ) {
			edge_over[pl] = EO_DOWN ;
			edge_gone[pl] = 1 ;
		} else {
			if( edge_pos_pl != -1 ) {
				Float dist ;

				DIST_SET( &dist, &edge_pos, p ) ;
				if( 0.0F <= dist ) {
					p->x = edge_pos.x ;
					p->y = edge_pos.y ;
					p->z = edge_pos.z ;
					ground_kept[pl] = edge_pos.y ;
					wall_pushed[pl] = 1 ;
				} else p->y = ground_kept[pl] ;
			}
			p->jump_part = JP_START ;
			att_row[pl] = 3 ;
			move_set( MOVE_EDGE_FOLLOW, pl, MV_PLAY ) ;
			p->ang = fatan2( -tag_pos[opl].z + p->z, tag_pos[opl].x - p->x ) ;
			edge_over[pl] = EO_GOING ;
		}
	} else {
		p->move_next = MOVE_NONE ;
		p->ukemi = 0 ;
	}
}

/* the players against the walls and the edges */
void push_main( void )
{
	Sint32 over = -1 ;

	push_over( &over ) ;
	push_hit( &over ) ;
	if( over >= 0 ) over_pl = over ;
	if( fight_stat == FS_RESULT && edge_drop_on == 0 && over_pl != win_pl ) {
		if( over_pl == 0 || over_pl == 1 ) edge_gone[over_pl] = 1 ;
		over_pl = OVER_NONE ;
	}
	if( floor_break == FB_GONE && over_pl >= 0 ) {
		Sint32 pl ;

		for( pl = 0 ; pl < PL_MAX ; pl ++ ) {
			PL_INFO *p = &pl_info[pl] ;
			PL_INFO *op = &pl_info[pl ^ 1] ;

			if( p->life ) {
				p->jump_part = JP_START ;
				att_row[pl] = 3 ;
				move_set( MOVE_FLOOR_FALL, pl, MV_PLAY ) ;
				p->ang = fatan2( -op->z + p->z, op->x - p->x ) ;
				edge_on[pl] = 1 ;
			} else edge_fall( pl ) ;
			p->edge_drop = ED_DROP ;
			edge_over[pl] = EO_GOING ;
		}
	}
	switch( over_pl ) {
	case 0:
	case 1:
		if( STG_CK( STG_CHURCH ) == 1 || floor_break == FB_GONE || ground_y_get( over_pl ) + edge_y_get() >= body_pos[over_pl][0].y ) {
			stage_change( over_pl ) ;
			over_pl = OVER_CHANGE ;
			edge_drop_on = 1 ;
		}
		break ;
	case OVER_CHANGE:
		over_pl = OVER_CHANGED ;
		break ;
	}
	if( edge_drop_on == 1 ) {
		if( over_pl == OVER_CHANGE ) {
			edge_drop_start( 0 ) ;
			edge_drop_start( 1 ) ;
		}
		edge_look( 0 ) ;
		edge_look( 1 ) ;
	}
}

/* a player that goes over an edge: it falls or hangs there; and the floor that breaks */
void push_over( Sint32 *over )
{
	Sint32 pl ;

	for( pl = 0 ; pl < PL_MAX ; pl ++ ) {
		PL_INFO *p = &pl_info[pl] ;

		if( edge_drop_on == 0 ) {
			if( p->wall_touch == WT_OVER || edge_over[pl] != EO_NONE ) {
				if( p->edge_drop == ED_NONE && edge_free_ck( pl ) == 1 ) {
					if( throw_wall_ck( pl, TW_WALL_CK ) == 1 ) {
						p->edge_drop = ED_DROP ;
						if( p->act == ACT_THROW || p->act == ACT_HOLD_HIT ) *over = pl ;
					} else if( ( p->fall == FALL_NONE && p->wall_part != WALL_PART_SIDES ) || ( ( p->fall == FALL_DOWN || p->fall == FALL_FLY || p->fall == FALL_AIR ) && p->wall_part != WALL_PART_ALL ) ) {
						if( edge_stay_ck( pl ) == 1 ) edge_hang( pl ) ;
					} else {
						p->edge_drop = ED_DROP ;
						edge_fall( pl ) ;
						*over = pl ;
					}
				}
				if( edge_over[pl] == EO_NONE ) {
					edge_over[pl] = EO_GOING ;
					edge_pos_set( pl ) ;
				}
			} else floor_break_ck( pl ) ;
		} else if( p->edge_drop == ED_NONE && edge_over[pl] == EO_GOING && edge_free_ck( pl ) == 1 ) {
			p->edge_drop = ED_DROP ;
			edge_fall( pl ) ;
		}
	}
	floor_break_main( over ) ;
}

/* a hit that has sent the player at a wall, or through it and over the edge */
void push_hit( Sint32 *over )
{
	Sint32 pl ;

	for( pl = 0 ; pl < PL_MAX ; pl ++ ) {
		PL_INFO *p = &pl_info[pl] ;
		Float x, z ;
		Sint32 ang ;

		if( ( p->wall_touch == WT_HIT || p->wall_touch == WT_BREAK ) && STG_CK( STG_CHURCH2 ) == 1 && ( p->act == ACT_THROWN || p->act == ACT_HELD ) ) {
			if( ( damage_kind[pl] == DK_TO_WALL || damage_kind[pl] == DK_THROWN ) && wall_on[pl] == 1 && wall_no[pl] >= 0 ) stg_wall_break( wall_no[pl] ) ;
		} else if( p->wall_touch == WT_HIT || p->wall_touch == WT_BREAK ) {
			if( body_up[pl].y - body_pos[pl][0].y >= 0.0F ) p->head_down = 0 ;
			else p->head_down = 1 ;
			x = body_front[pl].x - body_pos[pl][0].x ;
			z = body_front[pl].z - body_pos[pl][0].z ;
			p->dir = fatan2( -z, x ) & 0xFFFF ;
			if( p->head_down == 1 ) {
				p->dir += 0x8000 ;
				p->dir &= 0xFFFF ;
			}
			ang = p->dir - edge_ang[pl] ;
			side_ck( pl, ang, SIDE_WIDE ) ;
			if( damage_kind[pl] == DK_TO_WALL || damage_kind[pl] == DK_THROWN ) {
				if( p->wall_touch == WT_BREAK && STG_BREAK_CK() == 1 ) {
					edge_over[pl] = EO_GOING ;
					if( throw_over[pl] == 1 ) {
						wall_hit_kind_set( pl ) ;
						WALL_ANG_SET( p, pl ) ;
					}
					if( STG_CK( STG_CHURCH ) == 1 ) {
						*over = pl ;
						edge_pos_set( pl ) ;
						fall_move_set( edge_react_get( p, ER_BREAK_FALL ), pl ) ;
						edge_on[pl] = 1 ;
					} else if( STG_NOW == STG_OPERA2 ) {
						fall_move_set( edge_react_get( p, ER_BREAK_FALL ), pl ) ;
						edge_on[pl] = 1 ;
					} else fall_move_set( edge_react_get( p, ER_BREAK ), pl ) ;
				} else {
					if( wall_on[pl] == 1 && wall_side[pl] != 0 ) fall_move_set( edge_react_get( p, ER_SIDE ), pl ) ;
					else fall_move_set( edge_react_get( p, ER_WALL ), pl ) ;
					if( p->wall_touch == WT_BREAK ) {
						Sint16 damage = 0 ;

						if( damage_kind[pl] == DK_THROWN ) damage = wall_damage[pl] * fall_damage[fall_level][FD_RATE] + fall_damage[fall_level][FD_BASE] ;
						else if( damage_kind[pl] == DK_TO_WALL ) damage = fall_damage[fall_level][FD_FALL] ;
						p->damage += damage ;
						p->combo_damage += damage ;
						if( p->life && p->life <= p->damage ) last_hit_kind = LAST_HIT_OTHER ;
					}
				}
			} else fall_move_set( edge_react_get( p, ER_WALL ), pl ) ;
			if( edge_over[pl] == EO_NONE ) {
				if( ( damage_kind[pl] == DK_TO_WALL || damage_kind[pl] == DK_THROWN ) && wall_on[pl] == 1 ) {
					switch( wall_side[pl] ) {
					case 1: p->foot = 0 ; break ;
					case 2: p->foot = 1 ; break ;
					}
					WALL_ANG_SET( p, pl ) ;
					p->x = wall_pos[pl].x ;
					p->z = wall_pos[pl].z ;
				} else if( back_now_get( pl ) == 1 ) p->ang = edge_ang[pl] + 0x8000 ;
				else p->ang = edge_ang[pl] ;
				p->dir = p->ang ;
			}
			if( damage_kind[pl] != DK_THROWN ) wall_damage[pl] = 0 ;
			if( ( damage_kind[pl] == DK_TO_WALL || damage_kind[pl] == DK_THROWN ) && wall_on[pl] == 1 && wall_no[pl] >= 0 && wall_dist[pl] <= 3.0F ) {
				stg_wall_break( wall_no[pl] ) ;
			}
			damage_kind_next[pl] = DK_WALL ;
			wall_hit[pl] = 1 ;
		}
	}
}

/* whether one over an edge can fall from there: it is on the ground, or its jump, fall or throw has come down */
Uint8 edge_free_ck( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Uint8 ret = 0 ;

	switch( p->act ) {
	case ACT_THROW:
	case ACT_HOLD_HIT:
	case ACT_THROWN:
	case ACT_HELD:
		if( thrown_land[pl] == 1 || ( thrown_free[pl] == 1 && p->fall != FALL_FLY ) ) ret = 1 ;
		break ;
	case ACT_HIT:
		if( p->fly == FP_LAND ) ret = 1 ;
		else if( p->fly == 0 && p->fall != FALL_FLY ) ret = 1 ;
		else if( p->move_stat == MV_END && ( p->move == MOVE_EDGE_TIP || p->move == MOVE_EDGE_TIP2 ) ) ret = 1 ;
		break ;
	case ACT_JUMP:
	case ACT_DOWN_ATT:
		if( p->jump_part == JP_LAND ) ret = 1 ;
		break ;
	case ACT_AIR_ATT:
		if( p->jump_part == JP_START && p->fall != FALL_FLY ) ret = 1 ;
		else if( p->jump_part == JP_LAND ) ret = 1 ;
		break ;
	default:
		if( p->fall != FALL_FLY ) ret = 1 ;
		break ;
	}
	return ret ;
}

/* the same for one that keeps its place at it */
Uint8 edge_stay_ck( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Uint8 ret = 0 ;

	if( p->fall != FALL_FLY ) ret = 1 ;
	else {
		switch( p->act ) {
		case ACT_HIT:
			if( p->fly == FP_LAND ) ret = 1 ;
			break ;
		case ACT_AIR_ATT:
		case ACT_JUMP:
		case ACT_DOWN_ATT:
			if( p->jump_part == JP_LAND ) ret = 1 ;
			break ;
		}
	}
	return ret ;
}

/* push_set, and what it finds for the push */
Uint8 push_ck( Sint32 pl )
{
	push_set( pl ) ;
	return edge_free[pl] ;
}

/* and for a fall */
Uint8 fall_ck( Sint32 pl )
{
	push_set( pl ) ;
	return edge_stay[pl] ;
}

/* where one who goes over the stage's edge lands, and EDGE_INFO.kind */
Sint8 edge_land_get( EDGE_LAND *pos )
{
	Sint8 ret = EDGE_NONE ;
	Uint8 stg = STG_NOW ;
	EDGE_INFO *rec ;

	for( rec = stg_edge ; rec->stg != EDGE_LIST_END ; rec ++ ) {
		if( stg == rec->stg ) {
			ret = rec->kind ;
			if( ret != EDGE_STAY ) {
				*pos = rec->pos[stg_part] ;
				if( pos->next == 0 ) ret = pos->kind ;
			}
			break ;
		}
	}
	return ret ;
}

/* how far below the ground a player falls before it has gone */
Float edge_y_get( void )
{
	Float ret = 0.0F ;
	Uint8 stg = STG_NOW ;
	EDGE_INFO *rec ;

	for( rec = stg_edge ; rec->stg != EDGE_LIST_END ; rec ++ ) {
		if( stg == rec->stg ) {
			ret = rec->y ;
			break ;
		}
	}
	return ret ;
}

/* a stage that keeps the part it is played in */
void stg_start_set( void )
{
	switch( STG_NOW ) {
	case STG_DEATH_VALLEY:
		stg_part_now = stg_part ;
		break ;
	case STG_DRAGON_HILLS:
		stg_part_now = stg_part ;
		break ;
	default:
		stg_part_now = 0 ;
		break ;
	}
}

/* which part of the stage the player, or for 2 the view, is over: stg_part, what one who falls
   from there lands in */
void stg_part_set( Sint32 pl )
{
	Float x, z ;

	if( pl == 0 || pl == 1 ) {
		x = pl_info[pl].x ;
		z = pl_info[pl].z ;
	} else {
		x = cam_look_x ;
		z = cam_look_z ;
	}
	switch( STG_NOW ) {
	case STG_WHITE_STORM: {
		if( floor_break == FB_GONE ) stg_part = 1 ;
		else stg_part = 0 ;
		break ;
	}
	case STG_DEATH_VALLEY: {
		stg_part ^= 1 ;
		break ;
	}
	case STG_UNDULATION: {
		if( z > 0.0F ) stg_part = 0 ;
		else stg_part = 1 ;
		break ;
	}
	case STG_OPERA: {
		if( x > 5.625F ) stg_part = 1 ;
		else if( x < -5.625F ) stg_part = 2 ;
		else stg_part = 0 ;
		break ;
	}
	case STG_OPERA2: {
		if( z > 4.0F ) stg_part = 3 ;
		else if( stg_part == 3 ) stg_part = 4 ;
		else if( stg_part == 4 ) stg_part = 0 ;
		break ;
	}
	case STG_CHURCH: {
		if( x < -z ) {
			if( x > z ) stg_part = 0 ;
			else stg_part = 2 ;
		} else {
			if( x < z ) stg_part = 1 ;
			else stg_part = 3 ;
		}
		break ;
	}
	case STG_CHURCH2: {
		break ;
	}
	case STG_FIREFLY:
	case STG_AERIAL_GARDEN: {
		if( x < -z ) stg_part = 0 ;
		else stg_part = 1 ;
		break ;
	}
	case STG_WATER_FALL:
	case STG_WATER_FALL_NIGHT: {
		if( x < 0.0F ) stg_part = 2 ;
		else if( stg_part == 2 ) stg_part = 3 ;
		else if( stg_part == 3 ) stg_part = 0 ;
		break ;
	}
	case STG_SPIRAL: {
		if( z < 0.0F ) stg_part = 0 ;
		else stg_part = 1 ;
		break ;
	}
	case STG_DRAGON_HILLS: {
		stg_part ++ ;
		if( stg_part == 1 && x > -5.0F - z ) stg_part = 2 ;
		if( stg_part > 3 ) stg_part = 0 ;
		break ;
	}
	default: {
		stg_part = 0 ;
		break ;
	}
	}
	switch( STG_NOW ) {
	case STG_DEATH_VALLEY:
		stg_part_now = stg_part ;
		break ;
	case STG_DRAGON_HILLS:
		stg_part_now = stg_part ;
		break ;
	default:
		stg_part_now = 0 ;
		break ;
	}
}

#define VEC_ADD( v, a ) { \
	( v )->x += ( a )->x ; \
	( v )->y += ( a )->y ; \
	( v )->z += ( a )->z ; \
}
/* the stage's other part comes up round the player that went over its edge: everything is moved to
   where it lands */
void stage_change( Sint32 pl )
{
	EDGE_LAND land ;
	VECTOR pos, look ;
	Sint8 kind ;
	Sint32 i ;

	stg_part_set( pl ) ;
	floor_break = FB_NONE ;
	floor_break_time = 0 ;
	kind = edge_land_get( &land ) ;
	if( kind == EDGE_NONE ) return ;
	else if( kind == EDGE_STAY ) stg_hit_set() ;
	else {
		if( land.next == 1 ) stg_bank ^= 1 ;
		if( kind == EDGE_TO_MID ) {
			edge_land_y = -land.y ;
			for( i = 0 ; i < PL_MAX ; i ++ ) {
				PL_INFO *p = &pl_info[i] ;

				pos.x = p->x ;
				pos.y = p->y ;
				pos.z = p->z ;
				VEC_SUB( &pos, &land ) ;
				VEC_TURN( &pos, -land.ang ) ;
				p->ang -= land.ang ;
				p->ang &= 0xFFFF ;
				p->dir -= land.ang ;
				p->dir &= 0xFFFF ;
				p->move_ang -= land.ang ;
				p->move_ang &= 0xFFFF ;
				p->x = pos.x ;
				p->y = pos.y ;
				p->z = pos.z ;
				pos.x = air_spd_x[i] ;
				pos.y = 0.0F ;
				pos.z = air_spd_z[i] ;
				VEC_TURN( &pos, -land.ang ) ;
				air_spd_x[i] = pos.x ;
				air_spd_z[i] = pos.z ;
				ground_kept[i] += edge_land_y ;
				VEC_SUB( &body_pos[i][0], &land ) ;
				VEC_TURN( &body_pos[i][0], -land.ang ) ;
				VEC_SUB( &body_pos[i][1], &land ) ;
				VEC_TURN( &body_pos[i][1], -land.ang ) ;
				VEC_SUB( &pos_kept[i], &land ) ;
				VEC_TURN( &pos_kept[i], -land.ang ) ;
			}
			VEC_SUB( &edge_pos, &land ) ;
			VEC_TURN( &edge_pos, -land.ang ) ;
			pos.x = cam_x ;
			pos.y = cam_y ;
			pos.z = cam_z ;
			look.x = cam_look_x ;
			look.y = cam_look_y ;
			look.z = cam_look_z ;
			VEC_SUB( &look, &pos ) ;
			VEC_SUB( &pos, &land ) ;
			VEC_TURN( &pos, -land.ang ) ;
			VEC_TURN( &look, -land.ang ) ;
			VEC_ADD( &look, &pos ) ;
			camera_pos_set( camera_no(), &look, &pos ) ;
		} else {
			edge_land_y = land.y ;
			for( i = 0 ; i < PL_MAX ; i ++ ) {
				PL_INFO *p = &pl_info[i] ;

				pos.x = p->x ;
				pos.y = p->y ;
				pos.z = p->z ;
				VEC_TURN( &pos, land.ang ) ;
				p->ang += land.ang ;
				p->ang &= 0xFFFF ;
				p->dir += land.ang ;
				p->dir &= 0xFFFF ;
				p->move_ang += land.ang ;
				p->move_ang &= 0xFFFF ;
				VEC_ADD( &pos, &land ) ;
				p->x = pos.x ;
				p->y = pos.y ;
				p->z = pos.z ;
				pos.x = air_spd_x[i] ;
				pos.y = 0.0F ;
				pos.z = air_spd_z[i] ;
				VEC_TURN( &pos, land.ang ) ;
				air_spd_x[i] = pos.x ;
				air_spd_z[i] = pos.z ;
				ground_kept[i] += edge_land_y ;
				VEC_TURN( &body_pos[i][0], land.ang ) ;
				VEC_ADD( &body_pos[i][0], &land ) ;
				VEC_TURN( &body_pos[i][1], land.ang ) ;
				VEC_ADD( &body_pos[i][1], &land ) ;
				VEC_TURN( &pos_kept[i], land.ang ) ;
				VEC_ADD( &pos_kept[i], &land ) ;
			}
			VEC_TURN( &edge_pos, land.ang ) ;
			VEC_ADD( &edge_pos, &land ) ;
			pos.x = cam_x ;
			pos.y = cam_y ;
			pos.z = cam_z ;
			look.x = cam_look_x ;
			look.y = cam_look_y ;
			look.z = cam_look_z ;
			VEC_SUB( &look, &pos ) ;
			VEC_TURN( &pos, land.ang ) ;
			VEC_TURN( &look, land.ang ) ;
			VEC_ADD( &pos, &land ) ;
			VEC_ADD( &look, &pos ) ;
			camera_pos_set( camera_no(), &look, &pos ) ;
		}
		stg_hit_set() ;
	}
}

/* the place in a list nearest to the one at x, z */
void near_pos_get( Float *x, Float *z, POS_XZ *list, Sint32 max )
{
	Sint32 no = -1 ;
	Float len ;
	Sint32 i ;

	for( i = 0 ; i < max ; i ++ ) {
		Float dx = list[i].x - *x ;
		Float dz = list[i].z - *z ;
		Float dist = _builtin_sqrtf( dx * dx + dz * dz ) ;

		if( no == -1 || dist < len ) {
			no = i ;
			len = dist ;
		}
	}
	if( no != -1 ) {
		*x = list[no].x ;
		*z = list[no].z ;
	}
}

/* a stage whose walls burst and hurt, with no edge behind them */
#define STG_BURST_CK()	( ( STG_NOW == STG_DANGER_ZONE || STG_NOW == STG_DANGER_ZONE2 || STG_NOW == STG_CHURCH2 || STG_NOW == STG_SPIRAL || \
	STG_NOW == STG_BIO_LAB || ( STG_NOW == STG_DEATH_VALLEY && stg_part_now == 1 ) ) ? 1 : 0 )

/* the middle of the opera house's piece of balustrade at x; they are 3.75 wide */
#define RAIL_X_SET( x ) { \
	Float no = nlFloor( *( x ) * ( 1.0F / 3.75F ) ) ; \
 \
	*( x ) = ( no + 0.5F ) * 3.75F ; \
}

/* the middle of the piece of wall the player is thrown at */
void wall_pos_fit( Sint32 pl, Float *x, Float *z )
{
	switch( STG_NOW ) {
	case STG_OPERA:
		if( STG_WALL_CK( wall_kind[pl] ) == 1 ) RAIL_X_SET( x ) ;
		break ;
	case STG_OPERA2:
		if( STG_WALL_CK( wall_kind[pl] ) == 1 ) RAIL_X_SET( x ) ;
		break ;
	case STG_CHURCH2:
		if( STG_POST_CK( wall_kind[pl] ) == 1 ) near_pos_get( x, z, stg13_side, 6 ) ;
		break ;
	case STG_FIREFLY:
	case STG_AERIAL_GARDEN:
		if( STG_POST_CK( wall_kind[pl] ) == 1 ) near_pos_get( x, z, stg15_side, 8 ) ;
		break ;
	case STG_WATER_FALL:
	case STG_WATER_FALL_NIGHT:
		if( STG_POST_CK( wall_kind[pl] ) == 1 ) near_pos_get( x, z, stg26_side, 4 ) ;
		break ;
	case STG_MIYAMA:
		if( STG_WALL_CK( wall_kind[pl] ) == 1 ) near_pos_get( x, z, stg18_side, 8 ) ;
		break ;
	case STG_WHITE_SNOW:
		if( STG_STOP_CK( wall_kind[pl] ) == 1 ) near_pos_get( x, z, stg18_side, 8 ) ;
		break ;
	case STG_DRAGON_HILLS:
		switch( stg_part_now ) {
		case 2:
			if( STG_WALL_CK( wall_kind[pl] ) == 1 ) {
				Float no = nlFloor( ( *x - 1.47681F ) * ( 1.0F / 3.0F ) + 0.5F ) ;

				if( no < -9.0F ) no = -9.0F ;
				else if( no > 2.0F ) no = 2.0F ;
				*x = no * 3.0F + 1.47681F ;
			}
			break ;
		case 3:
			if( STG_WALL_CK( wall_kind[pl] ) == 1 ) near_pos_get( x, z, stg21_side, 11 ) ;
			break ;
		}
		break ;
	case STG_BIO_LAB:
		if( STG_POST_CK( wall_kind[pl] ) == 1 ) near_pos_get( x, z, stg24_side, 2 ) ;
		break ;
	}
}

/* takes back a slam or a break at a wall that is not one to burst or break */
void push_end_ck( void )
{
	Sint32 pl ;
	PL_INFO *p = pl_info ;

	for( pl = 0 ; pl < PL_MAX ; pl ++, p ++ ) {
		if( p->slam == SLAM_WALL ) {
			if( STG_BURST_CK() == 1 ) {
				Sint32 kind = stg_wall_near( p->x, p->z ) ;

				if( kind >= 0 ) {
					kind = STG_NOW == STG_CHURCH2 ? STG_BREAK_HIGH : STG_SOLID_HIGH ;
					if( STG_WALL_CK( kind ) == 0 ) p->slam = SLAM_NONE ;
				} else {
					if( wall_near_ck( p->x, p->z ) == 0 ) p->slam = SLAM_NONE ;
				}
			} else p->slam = SLAM_NONE ;
		}
		if( p->wall_touch == WT_BREAK ) {
			if( STG_CK( STG_CHURCH2 ) == 1 ) {
				if( p->act == ACT_THROWN || p->act == ACT_HELD ) p->wall_touch = WT_HIT ;
			} else if( STG_BURST_CK() == 1 ) continue ;
			else if( STG_BREAK_CK() == 1 ) {
				if( !( ( damage_kind[pl] == DK_TO_WALL || damage_kind[pl] == DK_THROWN ) && wall_on[pl] == 1 && wall_side[pl] == 0 && wall_dist[pl] <= 3.0F ) ||
					( fight_stat == FS_RESULT && ( pl == win_pl || STG_CK( STG_CHURCH ) == 1 ) ) ) p->wall_touch = WT_HIT ;
			} else p->wall_touch = WT_HIT ;
		}
	}
}

/* the winner is going over an edge */
Uint8 win_edge_ck( void )
{
	Uint8 ret = 0 ;

	if( win_pl != WIN_DRAW ) {
		if( edge_over[win_pl] == EO_GOING && edge_drop_on == 0 ) ret = 1 ;
	}
	return ret ;
}

/* what stands there does not stop one who goes over an edge; STG_RIM does all the same */
#pragma inline( edge_out_ck )
Uint8 edge_out_ck( Sint32 pl, Uint8 kind )
{
	Uint8 ret = 0 ;

	if( STG_RIM_KIND_CK( kind ) != 1 ) if( edge_drop_on == 0 && edge_over[pl] == EO_GOING ) ret = 1 ;
	return ret ;
}

/* the player goes through the walls: over an edge, or as partners change */
Uint8 wall_free_ck( Sint32 pl )
{
	Sint32 opl = pl ^ 1 ;
	PL_INFO *p = &pl_info[pl] ;
	Uint8 ret = 0 ;
	PL_INFO *op = &pl_info[opl] ;

	if( ( edge_drop_on == 1 && edge_over[pl] != EO_DOWN ) ) ret = 1 ;
	else if( edge_gone[pl] == 1 ) ret = 1 ;
	else if( ( p->act == ACT_OTHER && ( p->move == MOVE_TAG_CHANGE || p->move == MOVE_TAG_CHANGE2 ) ) ) ret = 1 ;
	else if( ( p->act == ACT_JUMP && p->move == MOVE_TAG_DROP ) ) ret = 1 ;
	else if( tag_throw_on[pl] == TAG_THROW_WITH && ( !( op->act == ACT_THROWN || op->act == ACT_HELD ) || thrown_free[pl ^ 1] == 1 ) ) ret = 1 ;
	return ret ;
}

/* the player has come up against something: wall_touch for what it does about it; 0 when it goes on */
Uint8 wall_touch( Sint32 pl, Uint8 kind )
{
	Uint8 ret = 0 ;
	PL_INFO *p = &pl_info[pl] ;

	if( edge_out_ck( pl, kind ) == 1 ) p->wall_touch = WT_OVER ;
	else if( STG_STOP_CK( kind ) == 1 ) {
		if( fall_ck( pl ) == 1 ) {
			Uint8 back = 0 ;

			if( edge_touch[pl] == 0 && air_now_ck( pl ) == 1 && ( air_spd_x[pl] != 0.0F || air_spd_z[pl] != 0.0F ) ) {
				Sint32 ang = wall_ang[pl] - edge_ang[pl] - 0x4000 ;

				back = side_ck( pl, ang, SIDE_NARROW ) ;
			}
			if( back == 1 ) p->wall_touch = WT_STOP ;
			else if( STG_WALL_CK( kind ) == 1 ) p->wall_touch = WT_BREAK ;
			else p->wall_touch = WT_HIT ;
		} else p->wall_touch = WT_STOP ;
		ret = 1 ;
	} else if( STG_EDGE_CK( kind ) == 1 ) {
		if( push_ck( pl ) == 1 ) p->wall_touch = WT_OVER ;
		else {
			p->wall_touch = WT_STOP ;
			ret = 1 ;
		}
	} else {
		ret = 1 ;
		p->wall_touch = WT_STOP ;
	}
	return ret ;
}

/* the way off the edge, from the nearest one */
#define EDGE_ANG_SET( pl, p ) { \
	Sint32 ang ; \
	Float dist ; \
	Sint32 kind ; \
 \
	if( STG_OPEN_CK( touch_kind[pl] ) == 1 ) { \
		kind = wall_near_get( &ang, &dist, p->x, p->z ) ; \
		if( STG_OPEN_CK( kind ) == 0 ) { \
			if( 0.0F < dist ) ang += 0x8000 ; \
			edge_ang[pl] = ang - 0x4000 ; \
		} \
	} \
}

/* sets the player falling from the edge */
void edge_fall_set( Sint32 pl, Sint32 kind )
{
	PL_INFO *p = &pl_info[pl] ;
	Sint32 ang ;
	Uint8 side ;
	Uint16 move ;

	EDGE_ANG_SET( pl, p ) ;
	p->ang = p->dir ;
	p->y = body_pos[pl][0].y ;
	ang = p->dir - edge_ang[pl] ;
	side = side_ck( pl, ang, SIDE_WIDE ) ;
	if( p->face_down == 1 ) {
		if( side == 1 ) {
			move = edge_fall_react[kind].front2 ;
			p->hit_kind = HIT_AIR ;
		} else {
			move = edge_fall_react[kind].back2 ;
			p->hit_kind = HIT_AIR_BACK ;
		}
	} else {
		if( side == 1 ) {
			move = edge_fall_react[kind].front ;
			p->hit_kind = HIT_AIR ;
		} else {
			move = edge_fall_react[kind].back ;
			p->hit_kind = HIT_AIR_BACK ;
		}
	}
	fall_move_set( move, pl ) ;
}

/* the player goes over the edge */
void edge_fall( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;

	if( p->act == ACT_JUMP && p->move == MOVE_EDGE_FOLLOW ) return ;
	if( throw_wall_ck( pl, TW_WALL_CK ) == 1 ) return ;
	if( p->act == ACT_THROWN || p->act == ACT_HELD ) wall_damage[pl] = next_damage_get( pl ) ;
	else wall_damage[pl] = 0 ;
	damage_kind_next[pl] = DK_EDGE ;
	if( edge_on[pl] == 1 ) {
		if( damage_kind_next[pl] ) damage_kind[pl] = damage_kind_next[pl] ;
		return ;
	}
	p->dir = lie_ang_get( pl ) ;
	edge_fall_set( pl, 0 ) ;
	edge_on[pl] = 1 ;
}

/* the player lies across the edge, and goes over along it or straight off */
void edge_hang( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Sint32 ang, opp ;

	if( p->act == ACT_THROWN || p->act == ACT_HELD ) wall_damage[pl] = next_damage_get( pl ) ;
	else wall_damage[pl] = 0 ;
	damage_kind_next[pl] = DK_HANG ;
	p->dir = lie_ang_get( pl ) ;
	if( STG_NOW == STG_AERIAL_GARDEN || STG_NOW == STG_FIREFLY ) {
		if( -p->z > p->x ) edge_ang[pl] = DEG( 195 ) ;
		else edge_ang[pl] = -0x2AAB ;		/* -60 degrees */
	} else if( STG_NOW == STG_WATER_FALL || STG_NOW == STG_WATER_FALL_NIGHT ) edge_ang[pl] = DEG( 185 ) ;
	else EDGE_ANG_SET( pl, p )
	ang = ( p->dir - edge_ang[pl] ) & 0xFFFF ;
	opp = ( opp_ang_get( pl ) - edge_ang[pl] ) & 0xFFFF ;
	if( ang > 0x2000 && ang < 0x6000 ) {
		if( opp >= 0x8000 ) p->dir = edge_ang[pl] + 0x2000 ;
		else p->dir = edge_ang[pl] + 0x6000 ;
	} else if( ang > 0xA000 && ang < 0xE000 ) {
		if( opp >= 0x8000 ) p->dir = edge_ang[pl] + 0xA000 ;
		else p->dir = edge_ang[pl] + 0xE000 ;
	}
	edge_fall_set( pl, 1 ) ;
	edge_on[pl] = 1 ;
}

/* which of a THROW_NEXT's moves to look for */
#define TN_MOVE		0
#define TN_WALL		1
#define TN_OVER		2
#define TN_LAND		3
#define TN_THROWN	4		/* added: by the move of the one who is thrown */

/* the list's throw the player is in, by which of its moves (TN_) */
THROW_NEXT *throw_next_get( Sint32 pl, Sint32 kind )
{
	THROW_NEXT *ret = NULL ;
	PL_INFO *p = &pl_info[pl] ;
	PL_INFO *op = &pl_info[pl ^ 1] ;
	THROW_NEXT *rec = throw_next ;
	Uint8 chr ;
	Uint16 move ;
	Sint32 n = THROW_NEXT_MAX ;

	if( kind < TN_THROWN ) {
		chr = p->chr ;
		move = p->move ;
	} else {
		kind = kind - TN_THROWN ;
		chr = op->chr ;
		move = p->move - 1 ;
	}
	switch( kind ) {
	case TN_MOVE:
		for( ; n > 0 ; n --, rec ++ ) {
			if( chr == rec->chr && move == rec->move ) {
				ret = rec ;
				break ;
			}
		}
		break ;
	case TN_WALL:
		for( ; n > 0 ; n --, rec ++ ) {
			if( chr == rec->chr && move == rec->wall ) {
				ret = rec ;
				break ;
			}
		}
		break ;
	case TN_OVER:
		for( ; n > 0 ; n --, rec ++ ) {
			if( chr == rec->chr && move == rec->over ) {
				ret = rec ;
				break ;
			}
		}
		break ;
	case TN_LAND:
		for( ; n > 0 ; n --, rec ++ ) {
			if( chr == rec->chr && move == rec->land ) {
				ret = rec ;
				break ;
			}
		}
		break ;
	}
	return ret ;
}

/* a throw that goes on over an edge: starts it, takes it a part further, or only looks (TW_) */
Uint8 throw_wall_ck( Sint32 pl, Sint32 kind )
{
	Uint16 ret = 0 ;
	Sint32 opl = pl ^ 1 ;
	PL_INFO *p = &pl_info[pl] ;
	PL_INFO *op = &pl_info[opl] ;
	THROW_NEXT *rec ;

	switch( kind ) {
	case TW_START:
		rec = throw_next_get( pl, TN_MOVE ) ;
		if( rec ) {
			Sint32 ang = p->ang + 0x4000 ;
			Sint32 wall ;
			Float dist ;

			if( rec->back == 1 ) ang += 0x8000 ;
			wall = wall_dist_get( &dist, op->x, op->z, ang ) ;
			if( STG_EDGE_CK( wall ) == 1 || ( STG_WALL_CK( wall ) == 1 && STG_RIM_CK() == 1 ) ) {
				if( rec->dist > dist ) {
					p->move = rec->wall ;
					op->move = rec->wall + 1 ;
					p->act = move_act( p->move, pl ) ;
					op->act = move_act( op->move, opl ) ;
					edge_over[pl] = EO_GOING ;
					edge_over[opl] = EO_GOING ;
					ret = 1 ;
				}
			}
		}
		break ;
	case TW_WALL_CK:
		if( p->act == ACT_THROW || p->act == ACT_HOLD_HIT ) {
			rec = throw_next_get( pl, TN_WALL ) ;
			if( rec ) ret = 1 ;
		} else if( p->act == ACT_THROWN || p->act == ACT_HELD ) {
			rec = throw_next_get( pl, TN_THROWN + TN_WALL ) ;
			if( rec ) ret = 1 ;
		}
		break ;
	case TW_OVER:
		if( p->act == ACT_THROW || p->act == ACT_HOLD_HIT ) {
			rec = throw_next_get( pl, TN_WALL ) ;
			if( rec ) {
				if( 0.0F != rec->y ) {
					p->y += rec->y ;
					op->y += rec->y ;
				}
				p->move_next = rec->over ;
				throw_set( pl ) ;
				ret = 1 ;
			}
		}
		break ;
	case TW_OVER_CK:
		if( p->act == ACT_THROWN || p->act == ACT_HELD ) {
			rec = throw_next_get( pl, TN_THROWN + TN_OVER ) ;
			if( rec ) ret = 1 ;
		}
		break ;
	case TW_LAND:
		if( p->act == ACT_THROW || p->act == ACT_HOLD_HIT ) {
			rec = throw_next_get( pl, TN_OVER ) ;
			if( rec ) {
				p->move_next = rec->land ;
				throw_set( pl ) ;
				ret = 1 ;
			}
		}
		break ;
	case TW_OVER_ANY_CK:
		if( p->act == ACT_THROW || p->act == ACT_HOLD_HIT ) {
			rec = throw_next_get( pl, TN_OVER ) ;
			if( rec ) ret = 1 ;
		} else if( p->act == ACT_THROWN || p->act == ACT_HELD ) {
			rec = throw_next_get( pl, TN_THROWN + TN_OVER ) ;
			if( rec ) ret = 1 ;
		}
		break ;
	case TW_LAND_CK:
		if( p->act == ACT_THROWN || p->act == ACT_HELD ) {
			rec = throw_next_get( pl, TN_THROWN + TN_LAND ) ;
			if( rec ) ret = 1 ;
		}
		break ;
	}
	return ret ;
}

/* STG_WHITE_STORM's floor gives way under one who falls on it */
void floor_break_ck( Sint32 pl )
{
	Sint32 opl = pl ^ 1 ;
	PL_INFO *p = &pl_info[pl] ;
	PL_INFO *op = &pl_info[opl] ;
	STG_SET set ;

	if( floor_break == FB_NONE ) {
		if( ( p->act == ACT_HIT || p->act == ACT_DOWN_HIT || p->act == ACT_THROWN || p->act == ACT_HELD ) &&
			p->fall == FALL_DOWN && p->wall_part != WALL_PART_ALL && floor_kind( p->x, p->z ) == FLOOR_WET && stg00_spot_ck( p->x, p->z ) ) {
			if( p->act == ACT_THROWN || p->act == ACT_HELD ) {
				if( throw_fall_hit_get( pl ) == 1 ) {
					if( !throw_fall_ck( pl ) || !( p->ukemi & UKEMI_ON ) ) floor_break = FB_BREAK ;
				}
			} else if( p->act == ACT_DOWN_HIT ) {
				if( op->act == ACT_DOWN_ATT ) {
					Sint32 no ;
					MD_DOWN_ATT_REC *rec = slot_get( opl, MD_DOWN_ATT ) ;

					no = move_attack( opl ) ;
					if( rec[no].fall_hit == 1 ) floor_break = FB_BREAK ;
				}
			} else if( !( p->ukemi & UKEMI_ON ) ) floor_break = FB_BREAK ;
		}
		if( floor_break == FB_BREAK ) {
			set.state = ST_SINK ;
			set.flag = SS_STATE ;
			stg_set( &set ) ;
			floor_break_time = 0 ;
		}
	}
}

/* the broken floor: it holds for two seconds, then goes with both players */
void floor_break_main( Sint32 *over )
{
	PL_INFO *p, *op ;
	STG_SET set ;

	if( floor_break != FB_NONE && fight_stat == FS_RESULT ) {
		set.state = ST_NONE ;
		set.flag = SS_STATE ;
		stg_set( &set ) ;
		floor_break = FB_NONE ;
		floor_break_time = 0 ;
	} else if( floor_break != FB_NONE && fight_stat == FS_END ) floor_break_time = 0 ;
	if( floor_break == FB_BREAK ) {
		p = &pl_info[0] ;
		op = &pl_info[1] ;
		if( floor_break_time >= 120 && p->act != ACT_THROWN && op->act != ACT_THROWN && p->act != ACT_HELD && op->act != ACT_HELD ) {
			set.pos.x = ( p->x + op->x ) * 0.5F ;
			set.pos.y = 0.0F ;
			set.pos.z = ( p->z + op->z ) * 0.5F ;
			set.state = ST_FALL ;
			set.flag = SS_POS | SS_STATE ;
			stg_set( &set ) ;
			floor_break = FB_GONE ;
			floor_break_time = 0 ;
		} else floor_break_time ++ ;
	} else if( floor_break == FB_GONE ) {
		p = &pl_info[0] ;
		op = &pl_info[1] ;
		p->move_next = MOVE_NONE ;
		op->move_next = MOVE_NONE ;
		if( floor_break_time >= 60 ) *over = 0 ;
		else floor_break_time ++ ;
	}
}

/* one of them is going over an edge */
Sint32 clash_ck( void )
{
	Sint32 ret = 0 ;

	if( edge_over[0] == EO_GOING || edge_over[1] == EO_GOING ) ret = 1 ;
	return ret ;
}

/* it is on its way from the other, or in a reel that takes it there */
#pragma inline( away_now_ck )
Uint8 away_now_ck( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Uint8 ret = 0 ;

	if( p->act == ACT_HIT && p->move >= MOVE_FALL && p->move <= MOVE_FALL_END ) ret = 1 ;
	else if( opp_away_ck( pl ) == 1 ) ret = 1 ;
	return ret ;
}

/* the way back to the middle of the world as the fight began, by scroll.c's count of how far it has moved. As that
   never runs, it is always the way to x 8, z -8 */
Sint32 turn_ang( Sint32 pl )
{
	Sint32 x = pl_info[( Uint8 )pl].x ;
	Sint32 z = pl_info[( Uint8 )pl].z ;
	Sint32 ang ;
	Sint32 cx, cz ;

	if( fabs( ( Float )scroll_x ) > 1.0F || fabs( ( Float )scroll_z ) > 1.0F ) {
		ang = fatan2( scroll_z, -scroll_x ) & 0xFFF ;
	} else {
		cx = scroll_x * 20 + scroll_cell % 5 * 4 - 8 ;
		cx += x ;
		cz = scroll_z * 20 - scroll_cell / 5 * 4 + 8 ;
		cz += z ;
		ang = fatan2( cz, -cx ) & 0xFFF ;
	}
	return ang ;
}

#pragma inline( hurt_floor_ck )
Uint8 hurt_floor_ck( Float x, Float z )
{
	Uint8 ret = 0 ;

	if( floor_kind( x, z ) == FLOOR_HURT ) ret = 1 ;
	return ret ;
}

/* the floor under the player is one to slip on */
Uint8 slip_ck( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	VECTOR pos ;
	Sint32 kind ;
	Uint8 ret = 0 ;

	pos.x = p->x ;
	pos.y = p->y + 0.1F ;
	pos.z = p->z ;
	kind = stg_floor_kind( &pos ) ;
	if( FLOOR_SLIP_CK( kind ) == 1 ) ret = 1 ;
	return ret ;
}

/* the player is stunned, or the hit it takes stuns it */
Uint8 stun_start_ck( Sint32 pl, PL_INFO *p )
{
	Uint8 ret = 0 ;
	Uint16 move ;
	Uint8 act ;

	if( p->act == ACT_HIT || p->act == ACT_STUN ) {
		if( p->act == ACT_STUN ) ret = 1 ;
		else {
			move = react_counter_get( pl, p ) ;
			act = react_act_get( move, pl ) ;
			if( act == ACT_STUN ) ret = 1 ;
		}
	}
	return ret ;
}

/* and the move for that */
Uint16 stun_start_get( Sint32 pl, PL_INFO *p )
{
	Uint16 ret = MOVE_NONE ;
	Uint16 move ;
	Uint8 act ;

	if( p->act == ACT_STUN ) ret = p->move ;
	else {
		move = react_counter_get( pl, p ) ;
		act = react_act_get( move, pl ) ;
		if( act == ACT_STUN ) ret = react_side_get( move, pl ) ;
	}
	return ret ;
}

/* the wall a throw may end at, 0 when it is too far: along the throw first, then a sixth of a turn round */
Float throw_wall_search( Sint32 pl )
{
	PL_INFO *p, *op ;
	MD_THROW_REC *rec ;
	Sint32 way, no ;
	Float ret = 0.0F ;

	wall_on[pl] = 0 ;
	throw_rim[pl] = 0 ;
	if( throw_wall_get( pl ) == 0 ) return 0.0F ;
	p = &pl_info[pl] ;
	op = &pl_info[pl ^ 1] ;
	rec = throw_rec_get( pl ) ;
	way = rec->wall_ang ;
	if( p->foot == 1 ) way = -way ;
	{
		Sint32 ang ;
		Float dist ;

		no = wall_search( &ang, &dist, p->x, p->z, op->move_ang + way + 0x4000, DEG( 30 ), rec->wall_dist ) ;
		if( no >= 0 ) {
			wall_pos[pl].x = p->x + dist * fsca_sin( ang ) ;
			wall_pos[pl].y = 0.0F ;
			wall_pos[pl].z = p->z + dist * fsca_cos( ang ) ;
			wall_ang[pl] = ang ;
			wall_dist[pl] = dist ;
			wall_kind[pl] = STG_NOW == STG_CHURCH2 ? STG_BREAK_HIGH : STG_SOLID_HIGH ;
			throw_wall_ang[pl] = way + ang ;
			wall_no[pl] = no ;
			wall_side[pl] = 0 ;
			wall_on[pl] = 1 ;
			ret = dist ;
		} else {
			STG_FIND find ;
			STG_RANGE range ;
			STG_LINE line ;
			Sint32 kind ;

			range.dist = rec->wall_dist ;
			range.ang_min = DEG( 30 ) ;
			range.ang_max = DEG( 30 ) ;
			line.x = p->x ;
			line.z = p->z ;
			line.ang = op->move_ang + way + 0x4000 ;
			line.mode = FIND_SIDE ;
			kind = stg_search( &find, &range, &line ) ;
			if( STG_STOP_CK( kind ) == 1 ) wall_side[pl] = 0 ;
			else if( STG_STOP_CK( kind ) == 0 ) {
				range.ang_max = DEG( 60 ) ;
				kind = stg_search( &find, &range, &line ) ;
				if( STG_STOP_CK( kind ) == 1 ) {
					if( ( find.side & 0xFFFF ) < 0x8000 ) wall_side[pl] = 1 ;
					else wall_side[pl] = 2 ;
				}
			}
			if( STG_STOP_CK( kind ) == 1 ) {
				wall_pos[pl].x = p->x + find.dist * fsca_sin( find.ang ) ;
				wall_pos[pl].y = 0.0F ;
				wall_pos[pl].z = p->z + find.dist * fsca_cos( find.ang ) ;
				wall_ang[pl] = ( find.ang - find.side ) & 0xFFFF ;
				wall_dist[pl] = find.dist ;
				wall_kind[pl] = kind ;
				throw_wall_ang[pl] = way + find.ang ;
				wall_no[pl] = -1 ;
				wall_on[pl] = 1 ;
				ret = find.dist ;
				if( STG_WALL_CK( kind ) == 1 && wall_side[pl] == 0 && STG_RIM_CK() == 1 ) throw_rim[pl] = 1 ;
			}
		}
	}
	return ret ;
}

#define VEC_SCALE( v, a ) { \
	( v )->x *= ( a ) ; \
	( v )->y *= ( a ) ; \
	( v )->z *= ( a ) ; \
}

#define ANG_ADD( ang, a ) { \
	( ang ) += ( a ) ; \
	( ang ) &= 0xFFFF ; \
}

/* turns the two of a throw about their middle, a frame at a time, to face the wall it ends at */
void throw_pos_set( Sint32 pl )
{
	Sint32 opl = pl ^ 1 ;
	PL_INFO *p = &pl_info[pl] ;
	PL_INFO *op = &pl_info[opl] ;
	MD_THROW_REC *rec ;
	VECTOR pos, mid ;
	VECTOR *wall ;
	Sint32 ang, way ;
	Sint32 time ;

	if( ( p->act == ACT_THROWN || p->act == ACT_HELD ) && wall_on[pl] ) {
		move_time_get( p->move, opl ) ;
		time = time_wall ;
		if( time && time >= move_frame[pl] ) {
			rec = throw_rec_get( pl ) ;
			wall = &wall_pos[pl] ;
			ang = rec->wall_ang ;
			if( p->foot == 1 ) ang = -ang ;
			pos.x = p->x ;
			pos.y = p->y ;
			pos.z = p->z ;
			mid.x = op->x ;
			mid.y = op->y ;
			mid.z = op->z ;
			VEC_ADD( &mid, &pos ) ;
			VEC_SCALE( &mid, 0.5F ) ;
			way = fatan2( wall->x - mid.x, wall->z - mid.z ) ;
			way -= op->ang ;
			way -= ang ;
			way = way - 0x4000 ;
			ang = ANG_SIGN( way ) ;
			ang /= ( time_wall - move_frame[pl] + 1 ) ;
			VEC_SUB( &pos, &mid ) ;
			VEC_TURN( &pos, ang ) ;
			VEC_ADD( &pos, &mid ) ;
			p->x = pos.x ;
			p->y = pos.y ;
			p->z = pos.z ;
			pos.x = op->x ;
			pos.y = op->y ;
			pos.z = op->z ;
			VEC_SUB( &pos, &mid ) ;
			VEC_TURN( &pos, ang ) ;
			VEC_ADD( &pos, &mid ) ;
			op->x = pos.x ;
			op->y = pos.y ;
			op->z = pos.z ;
			ANG_ADD( p->ang, ang ) ;
			ANG_ADD( p->dir, ang ) ;
			ANG_ADD( p->move_ang, ang ) ;
			ANG_ADD( op->ang, ang ) ;
			ANG_ADD( op->dir, ang ) ;
			ANG_ADD( op->move_ang, ang ) ;
		}
	}
}

/* the wall nearest a place is one to be thrown at */
#pragma inline( wall_near_ck )
Uint8 wall_near_ck( Float x, Float z )
{
	Sint32 ang ;
	Float dist ;
	Sint32 kind ;
	Uint8 ret = 0 ;

	kind = wall_near_get( &ang, &dist, x, z ) ;
	if( STG_WALL_CK( kind ) == 1 ) ret = 1 ;
	return ret ;
}

/* the reaction for a hit that sends the player at a wall or an edge */
Uint16 edge_react_get( PL_INFO *p, Sint32 kind )
{
	Sint32 move ;

	if( p->head_down == 1 ) {
		if( HIT_BACK_CK( p ) ) move = edge_react[kind].back2 ;
		else move = edge_react[kind].front2 ;
	} else {
		if( HIT_BACK_CK( p ) ) move = edge_react[kind].back ;
		else move = edge_react[kind].front ;
	}
	return move ;
}

/* whether a place is over the line (x, z and x, z), how far, and the way it went */
Uint8 edge_line_ck( Sint32 *ang, Float *dist, Float *line, VECTOR *pos )
{
	VECTOR way, v, at ;
	Sint32 dir ;
	Float len ;
	Uint8 ret = 0 ;

	way.x = line[2] - line[0] ;
	way.z = line[3] - line[1] ;
	dir = fatan2( way.x, way.z ) ;
	len = sqrt( way.x * way.x + way.z * way.z ) ;
	v.x = pos->x - line[0] ;
	v.z = pos->z - line[1] ;
	at.z = fsca_cos( dir ) * v.z + fsca_sin( dir ) * v.x ;
	if( at.z >= 0.0F && at.z <= len ) {
		at.x = -fsca_sin( dir ) * v.z + fsca_cos( dir ) * v.x ;
		if( 0.0F < at.x ) {
			ret = 1 ;
			*dist = at.x ;
			*ang = dir + 0x4000 ;
		}
	}
	return ret ;
}

/* the same for the player and the lines of an edge */
Uint8 edge_lines_ck( Sint32 *ang, Float *dist, PL_INFO *p, Float ( *line )[4], Sint32 max )
{
	VECTOR pos ;
	Sint32 i ;
	Sint32 ret = 0 ;

	pos.x = p->x ;
	pos.y = p->y ;
	pos.z = p->z ;
	for( i = 0 ; i < max ; i ++ ) {
		ret = edge_line_ck( ang, dist, line[i], &pos ) ;
		if( ret == 1 ) break ;
	}
	return ret ;
}

#define XZ_SUB( v, a, b ) { \
	( v )->x = ( a )->x - ( b )->x ; \
	( v )->z = ( a )->z - ( b )->z ; \
}

/* outside a round stage: its middle is at 0, z */
#define RING_CK( cz, r ) do { \
	Float len ; \
 \
	v.x = p->x ; \
	v.y = 0.0F ; \
	v.z = p->z - ( cz ) ; \
	len = sqrt( v.x * v.x + v.z * v.z ) ; \
	if( len > ( r ) ) { \
		kind = HIT_WALL_HIGH ; \
		*dist = len - ( r ) ; \
		*ang = fatan2( v.x, v.z ) ; \
	} \
} while( 0 )


/* what the player is up against by other means than the stage's own walls: the wall a hit or a throw sent it
   at; STG_RIM, the side of the way over an edge; HIT_WALL_HIGH, the end of the ground for a throw in the air */
Uint8 edge_find( Float *dist, Sint32 *ang, Sint32 pl )
{
	VECTOR v ;
	Uint8 kind = 0 ;
	Sint32 opl = pl ^ 1 ;
	PL_INFO *p = &pl_info[pl] ;
	Float dot ;
	VECTOR *q ;

	if( ( damage_kind[pl] == DK_TO_WALL || damage_kind[pl] == DK_THROWN ) && wall_on[pl] == 1 && air_now_ck( pl ) == 1 &&
		( air_spd_x[pl] != 0.0F || air_spd_z[pl] != 0.0F ) ) {
		q = &v ;
		XZ_SUB( q, &wall_pos[pl], p ) ;
		dot = air_spd_x[pl] * q->x + air_spd_z[pl] * q->z ;
		if( dot <= 0.0F ) {
			kind = wall_kind[pl] ;
			*dist = 0.0F ;
			*ang = wall_ang[pl] ;
		}
	} else if( throw_over[pl] == 1 && thrown_land[pl] == 1 ) {
		wall_on[pl] = 1 ;
		wall_side[pl] = 0 ;
		kind = wall_kind[pl] ;
		*dist = 0.0F ;
		*ang = wall_ang[pl] ;
		damage_kind[pl] = DK_THROWN ;
		p->damage_kind = DK_THROWN ;
		wall_damage[pl] = 0 ;
	} else if( edge_drop_on == 0 && edge_over[pl] == EO_GOING && clash_grab_ck( pl ) == 0 ) {
		switch( STG_NOW ) {
		case STG_WHITE_STORM:
			if( edge_lines_ck( ang, dist, p, stg00_line, 2 ) == 1 ) kind = STG_RIM ;
			break ;
		case STG_OPERA:
			if( edge_lines_ck( ang, dist, p, stg10_line, 2 ) == 1 ) kind = STG_RIM ;
			break ;
		case STG_AERIAL_GARDEN:
		case STG_FIREFLY:
			if( edge_lines_ck( ang, dist, p, stg15_line, 3 ) == 1 ) kind = STG_RIM ;
			else if( wall_hit[pl] == 0 ) {
				if( edge_lines_ck( ang, dist, p, stg15_line2, 1 ) == 1 ) kind = STG_RIM ;
			}
			break ;
		case STG_WATER_FALL:
		case STG_WATER_FALL_NIGHT:
			if( wall_hit[pl] == 0 ) {
				if( edge_lines_ck( ang, dist, p, stg26_line, 2 ) == 1 ) kind = STG_RIM ;
			}
			break ;
		case STG_SPIRAL:
			if( edge_lines_ck( ang, dist, p, stg20_line, 4 ) == 1 ) kind = STG_RIM ;
			break ;
		case STG_DRAGON_HILLS:
			switch( stg_part_now ) {
			case 0:
				if( edge_lines_ck( ang, dist, p, stg21_line0, 2 ) == 1 ) kind = STG_RIM ;
				break ;
			case 1:
				if( edge_lines_ck( ang, dist, p, stg21_line1, 3 ) == 1 ) kind = STG_RIM ;
				break ;
			case 2:
				if( edge_lines_ck( ang, dist, p, stg21_line2, 1 ) == 1 ) kind = STG_RIM ;
				break ;
			}
			break ;
		}
		if( STG_RIM_KIND_CK( kind ) == 1 && air_now_ck( pl ) == 1 ) {
			Float x, z, s, c ;

			v.x = air_spd_x[pl] ;
			v.y = 0.0F ;
			v.z = air_spd_z[pl] ;
			x = v.x ;
			z = v.z ;
			s = fsca_sin( -*ang ) ;
			c = fsca_cos( -*ang ) ;
			v.x = x * c + z * s ;
			v.z = z * c - x * s ;
			if( 0.0F < v.z ) {
				v.z = -( v.z * 0.5F ) ;
				VEC_TURN( &v, *ang ) ;
				air_spd_x[pl] = v.x ;
				air_spd_z[pl] = v.z ;
			} else if( 0 ) v.y = s ;	/* forced */
		}
	} else {
		switch( STG_NOW ) {
		case STG_OPERA:
			if( pl_cond_ck( pl, PC_IZUNA ) == 1 || pl_cond_ck( pl, PC_THROWN_AIR ) == 1 ) RING_CK( 4.0F, 17.0F ) ;
			break ;
		case STG_CHURCH:
			if( pl_cond_ck( pl, PC_IZUNA ) == 1 ) RING_CK( 0.0F, 7.0F ) ;
			break ;
		case STG_CHURCH2:
			if( pl_cond_ck( pl, PC_IZUNA ) == 1 ) {
				if( 14.5F < p->z ) {
					kind = HIT_WALL_HIGH ;
					*dist = p->z - 14.5F ;
					*ang = 0 ;
				}
			}
			break ;
		case STG_FIREFLY:
		case STG_AERIAL_GARDEN:
			if( pl_cond_ck( pl, PC_IZUNA ) == 1 || pl_cond_ck( pl, PC_THROWN_AIR ) == 1 ) {
				Float ( *line )[4] ;

				v.x = p->x ;
				v.y = p->y ;
				v.z = p->z ;
				for( line = stg15_rim ; line < stg15_rim + 3 ; line ++ ) {
					if( edge_line_ck( ang, dist, *line, &v ) == 1 ) {
						kind = HIT_WALL_HIGH ;
						break ;
					}
				}
			}
			break ;
		case STG_DRAGON_HILLS:
			if( stg_part_now == 0 && ( pl_cond_ck( pl, PC_IZUNA ) == 1 || pl_cond_ck( pl, PC_THROWN_AIR ) == 1 ) ) {
				if( p->z < -4.5F ) {
					kind = HIT_WALL_HIGH ;
					*dist = -4.5F - p->z ;
					*ang = 0x8000 ;
				}
			}
			break ;
		}
		if( kind >= HIT_WALL && move_new_save[pl] == 1 ) {
			wall_pushed[pl] = 1 ;
			wall_pushed[opl] = 1 ;
		}
	}
	return kind ;
}

/* the player is in a throw that takes it through the wall and over the edge */
Uint8 throw_over_ck( Sint32 pl )
{
	Uint8 ret = 0 ;

	if( STG_WALL_CK( wall_kind[pl] ) == 1 && ( STG_BREAK_CK() == 1 || STG_CK( STG_CHURCH2 ) == 1 ) && pl_cond_ck( pl, PC_THROWN_EDGE ) == 1 ) ret = 1 ;
	return ret ;
}

/* HAYABUSA's jump off a wall: turns him from the one he has come to, and goes on */
void jump_next( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;

	if( p->move_stat == MV_CANCEL && p->chr == HAYABUSA && p->move_next == HAYABUSA_WALL_JUMP ) {
		Sint32 ret = 0 ;
		Float len = 1.2F ;
		Sint32 no ;
		Sint32 ang ;
		Float dist ;

		if( STG_NOW == STG_AERIAL_GARDEN || STG_NOW == STG_FIREFLY ) len += wall_shape[2][1] - wall_shape[1][1] ;
		no = wall_search( &ang, &dist, p->x, p->z, p->dir + 0xC000, DEG( 60 ), len ) ;
		if( no >= 0 ) {
			WIN_HIT hit ;
			Float x, z ;

			stg_wall_get( no, &hit ) ;
			x = hit.pos.x - p->x ;
			z = hit.pos.z - p->z ;
			p->ang = ( fatan2( -z, x ) + 0x8000 ) & 0xFFFF ;
			ret = 1 ;
		}
		if( ret == 0 ) {
			STG_FIND find ;
			STG_RANGE range ;
			STG_LINE line ;
			Sint32 kind ;

			range.dist = 1.2F ;
			range.ang_min = DEG( 60 ) ;
			range.ang_max = 0x4000 ;
			line.x = p->x ;
			line.z = p->z ;
			line.ang = p->dir + 0xC000 ;
			line.mode = FIND_STOP ;
			kind = stg_search( &find, &range, &line ) ;
			if( STG_STOP_CK( kind ) == 1 ) {
				p->ang = ( find.ang + 0x4000 ) & 0xFFFF ;
				ret = 1 ;
			}
		}
		if( ret == 1 ) {
			att_row[pl] = 3 ;
			move_set( p->move_next, pl, MV_CUT ) ;
		}
	}
}

/* whether what is there stops one who goes along the ground: not a wall with an edge behind it */
Uint8 wall_stop_ck( Sint32 kind )
{
	Uint8 ret = 0 ;

	if( STG_WALL_CK( kind ) == 1 ) {
		if( STG_BREAK_CK() == 0 || STG_CK( STG_CHURCH ) == 1 ) ret = 1 ;
	} else if( STG_POST_CK( kind ) == 1 ) {
		if( STG_NOW != STG_BIO_LAB ) ret = 1 ;
	} else ret = 1 ;
	return ret ;
}

/* keeps where the first player goes over the edge, half a metre inside it */
void edge_pos_set( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;

	if( edge_pos_pl == -1 ) {
		Sint32 ang ;
		Float dist ;
		Sint32 kind ;

		edge_pos.x = p->x ;
		edge_pos.y = ground_y_get( pl ) ;
		edge_pos.z = p->z ;
		kind = wall_near_get( &ang, &dist, p->x, p->z ) ;
		if( kind >= HIT_WALL ) {
			dist -= 0.5F ;
			edge_pos.x -= dist * fsca_sin( ang ) ;
			edge_pos.z -= dist * fsca_cos( ang ) ;
		}
		edge_pos_pl = pl ;
	}
}

/* 0 when what lies over the stage's edge comes up at once and turned round, which turns the players too */
Uint8 edge_turn_ck( void )
{
	EDGE_LAND land ;
	Sint8 kind ;
	Uint8 ret = 1 ;

	kind = edge_land_get( &land ) ;
	if( kind != EDGE_NONE ) {
		if( kind != EDGE_STAY && land.ang != 0 ) {
			if( 0.0F == edge_y_get() ) ret = 0 ;
		}
	}
	return ret ;
}

/* once both are down from the edge and off their feet no more, all of it is over */
void clash_end( void )
{
	Sint32 pl ;

	if( edge_over[0] == EO_DOWN && edge_over[1] == EO_DOWN && pl_info[0].act != ACT_JUMP && pl_info[0].act != ACT_HIT &&
		pl_info[1].act != ACT_JUMP && pl_info[1].act != ACT_HIT ) {
		for( pl = 0 ; pl < PL_MAX ; pl ++ ) {
			PL_INFO *p = &pl_info[pl] ;

			edge_over[pl] = EO_NONE ;
			edge_on[pl] = 0 ;
			if( p->act == ACT_DOWN ) {
				if( p->move == MOVE_LIE_FACE ) p->face_down = 1 ;
				else p->face_down = 0 ;
				p->view_side = view_side_get( pl ) ;
			}
		}
		edge_drop_on = 0 ;
		over_pl = OVER_NONE ;
		floor_break = FB_NONE ;
		floor_break_time = 0 ;
		edge_pos_pl = -1 ;
	}
}

/* the move of a player who has gone over an edge */
void clash_main( Sint32 pl )
{
	Sint32 opl = pl ^ 1 ;
	PL_INFO *p = &pl_info[pl] ;
	PL_INFO *op = &pl_info[opl] ;

	if( p->move_stat == MV_END ) pl_move_next( pl ) ;
	else if( p->edge_drop == ED_LAND ) {
		if( throw_wall_ck( pl, TW_OVER_CK ) == 1 ) ;		/* thrown: the thrower's landing moves it */
		else {
			p->edge_drop = ED_NONE ;
			edge_over[pl] = EO_DOWN ;
			if( throw_wall_ck( pl, TW_LAND ) == 1 ) {
				op->edge_drop = ED_NONE ;
				edge_over[opl] = EO_DOWN ;
			} else if( p->act == ACT_JUMP && ( p->move == MOVE_EDGE_FOLLOW || p->move == MOVE_FLOOR_FALL ) && view_back_ck( pl ) == 1 ) move_set( MOVE_DROP_LAND_BACK, pl, MV_PLAY ) ;
			else pl_move_next( pl ) ;
			p->fly = 0 ;
		}
	} else if( thrown_land[pl] == 1 ) {
		if( throw_wall_ck( pl, TW_OVER ) == 1 ) ;		/* the call does it all */
	} else if( p->move_stat == MV_CANCEL ) {
		if( p->move_next != MOVE_NONE && throw_wall_ck( pl, TW_WALL_CK ) == 1 ) {
			Uint8 act ;

			p->move_stat = MV_CUT ;
			act = move_act( p->move_next, pl ) ;
			if( act == ACT_THROW || act == ACT_HOLD_HIT ) {
				if( op->act != ACT_THROWN && op->act != ACT_HELD ) ;
				else throw_set( pl ) ;
			}
		}
	}
	clash_end() ;
}

#define EDGE_COLOR	0xFF7F7F7F

/* draws an edge's lines, at four heights over the ground */
void edge_line_put( Float ( *line )[4], Sint32 max )
{
	VECTOR a, b ;
	Sint32 i ;
	Float y = nlRoundOff( hit_y ) ;

	nlPushMatrix( NULL ) ;
	mtx_load( &view_mtx ) ;
	nlLineSetThickness( 3.0F ) ;
	nlLineSetDiv( 48.0F ) ;
	for( i = 0 ; i < max ; i ++ ) {
		a.x = line[i][0] ;
		a.z = line[i][1] ;
		b.x = line[i][2] ;
		b.z = line[i][3] ;
		a.y = y + 1.0F ;
		b.y = y + 1.0F ;
		nlSingleLine( &a, &b, EDGE_COLOR ) ;
		a.y = y + 3.0F ;
		b.y = y + 3.0F ;
		nlSingleLine( &a, &b, EDGE_COLOR ) ;
		a.y = y + 6.0F ;
		b.y = y + 6.0F ;
		nlSingleLine( &a, &b, EDGE_COLOR ) ;
		a.y = y + 10.0F ;
		b.y = y + 10.0F ;
		nlSingleLine( &a, &b, EDGE_COLOR ) ;
	}
	nlPopMatrix( 1 ) ;
}

/* and those of the stage */
void edge_disp( void )
{
	switch( STG_NOW ) {
	case STG_WHITE_STORM:
		edge_line_put( stg00_line, 2 ) ;
		break ;
	case STG_OPERA:
		edge_line_put( stg10_line, 2 ) ;
		break ;
	case STG_AERIAL_GARDEN:
	case STG_FIREFLY:
		edge_line_put( stg15_line, 3 ) ;
		edge_line_put( stg15_line2, 1 ) ;
		break ;
	case STG_WATER_FALL:
	case STG_WATER_FALL_NIGHT:
		edge_line_put( stg26_line, 2 ) ;
		break ;
	case STG_SPIRAL:
		edge_line_put( stg20_line, 4 ) ;
		break ;
	case STG_DRAGON_HILLS:
		switch( stg_part_now ) {
		case 0:
			edge_line_put( stg21_line0, 2 ) ;
			break ;
		case 1:
			edge_line_put( stg21_line1, 3 ) ;
			break ;
		case 2:
			edge_line_put( stg21_line2, 1 ) ;
			break ;
		}
		break ;
	}
}

/* z at x on the line from x0, z0 to x1, z1 */
#define LINE_Z( x0, z0, x1, z1, x )	( ( ( z1 ) - ( z0 ) ) / ( ( x1 ) - ( x0 ) ) * ( ( x ) - ( x0 ) ) + ( z0 ) )

/* stage 12's four rails, one to a side: how far the player's place is in one, and the way in */
Uint8 rail_hit( Sint32 *ang, Float *dist, VECTOR *pos )
{
	VECTOR v ;
	Float len, z ;
	Uint8 ret = 0 ;

	if( pos->z > 8.0F ) {
		v.x = pos->x - stg12_rail[0].x ;
		v.y = pos->y - stg12_rail[0].y - 1.0F ;
		v.z = -pos->z + stg12_rail[0].z ;
		*ang = 0 ;
	} else if( pos->x > 8.0F ) {
		v.x = pos->z - stg12_rail[1].z ;
		v.y = pos->y - stg12_rail[1].y - 1.0F ;
		v.z = -pos->x + stg12_rail[1].x ;
		*ang = 0x4000 ;
	} else if( pos->z < -8.0F ) {
		v.x = pos->x - stg12_rail[2].x ;
		v.y = pos->y - stg12_rail[2].y - 1.0F ;
		v.z = pos->z - stg12_rail[2].z ;
		*ang = 0x8000 ;
	} else if( pos->x < -8.0F ) {
		v.x = pos->z - stg12_rail[3].z ;
		v.y = pos->y - stg12_rail[3].y - 1.0F ;
		v.z = pos->x - stg12_rail[3].x ;
		*ang = 0xC000 ;
	} else return 0 ;
	if( !( v.x > -rail_shape[2].x && v.x < rail_shape[2].x ) ) return 0 ;
	len = sqrt( v.x * v.x + v.y * v.y ) ;
	if( len < rail_shape[0].x ) {
		if( rail_shape[0].z > v.z ) {
			*dist = rail_shape[0].z - v.z ;
			ret = 1 ;
		}
	} else if( len < rail_shape[1].x ) {
		z = LINE_Z( rail_shape[0].x, rail_shape[0].z, rail_shape[1].x, rail_shape[1].z, len ) ;
		if( z > v.z ) {
			*dist = z - v.z ;
			ret = 1 ;
		}
	} else if( len < rail_shape[2].x ) {
		z = LINE_Z( rail_shape[1].x, rail_shape[1].z, rail_shape[2].x, rail_shape[2].z, len ) ;
		if( z > v.z ) {
			*dist = z - v.z ;
			ret = 1 ;
		}
	} else if( rail_shape[2].z > v.z ) {
		*dist = rail_shape[2].z - v.z ;
		ret = 1 ;
	}
	return ret ;
}

/* a player whose body is where it stands, not thrown about */
#define BODY_CK( p )	( ( p->fall == FALL_NONE || p->fall == FALL_DOWN || p->act == ACT_OTHER || p->act == ACT_JUMP ) && \
	p->act != ACT_THROW && p->act != ACT_HOLD_HIT && p->act != ACT_THROWN && p->act != ACT_HELD )

/* what of the stage a place of the player's is in, how far, and the way in */
Sint32 stage_hit_get( Sint32 *ang, Float *dist, VECTOR *pos, Sint32 pl )
{
	if( STG_NOW == STG_CHURCH ) {
		PL_INFO *p = &pl_info[pl] ;

		if( BODY_CK( p ) ) {
			if( rail_hit( ang, dist, pos ) == 1 ) return STG_BREAK ;
		} else {
			VECTOR v ;

			v = *pos ;
			v.y = body_pos[pl][0].y ;
			if( rail_hit( ang, dist, &v ) == 1 ) return STG_BREAK ;
		}
	}
	return stage_hit( ang, dist, pos->x, pos->z ) ;
}

/* the same for one of stage 15's walls, which stand out further at the foot */
Uint8 wall_foot_hit( Sint32 *ang, Float *dist, VECTOR *pos, Sint32 no )
{
	WIN_HIT hit ;
	VECTOR v ;
	Float len, z ;
	Uint8 ret = 0 ;

	*ang = 0 ;
	*dist = 0.0F ;
	if( stg_wall_broken( no ) == 0 ) {
		stg_wall_get( no, &hit ) ;
		v.y = pos->y - hit.pos.y ;
		if( v.y > hit.height ) return 0 ;
		v.x = hit.pos.x - pos->x ;
		v.z = hit.pos.z - pos->z ;
		len = sqrt( v.x * v.x + v.z * v.z ) ;
		if( wall_shape[1][0] < v.y ) z = LINE_Z( wall_shape[1][0], wall_shape[1][1], wall_shape[0][0], wall_shape[0][1], v.y ) ;
		else if( wall_shape[2][0] < v.y ) z = LINE_Z( wall_shape[2][0], wall_shape[2][1], wall_shape[1][0], wall_shape[1][1], v.y ) ;
		else z = wall_shape[2][1] ;
		if( z > len ) {
			*ang = fatan2( v.x, v.z ) ;
			*dist = z - len ;
			ret = 1 ;
		}
	}
	return ret ;
}

/* and for any wall that breaks */
Sint32 wall_hit_get( Sint32 *ang, Float *dist, VECTOR *pos, Sint32 no, Sint32 pl )
{
	if( STG_NOW == STG_AERIAL_GARDEN || STG_NOW == STG_FIREFLY ) {
		PL_INFO *p = &pl_info[pl] ;

		if( BODY_CK( p ) ) {
			if( wall_foot_hit( ang, dist, pos, no ) == 1 ) return STG_NOW == STG_CHURCH2 ? STG_BREAK_HIGH : STG_SOLID_HIGH ;
		} else {
			VECTOR v ;

			v = *pos ;
			v.y = body_pos[pl][0].y ;
			if( wall_foot_hit( ang, dist, &v, no ) == 1 ) return STG_NOW == STG_CHURCH2 ? STG_BREAK_HIGH : STG_SOLID_HIGH ;
		}
	}
	return stg_wall_push( ang, dist, pos, no ) ;
}

/* what the fall over an edge takes, by the stage one lands in */
Uint8 edge_damage_get( void )
{
	Uint8 ret = 20 ;

	switch( STG_NOW ) {
	case STG_BLUE_CAVE:
		ret = 50 ;
		break ;
	case STG_CHURCH2:
	case STG_WATER_FALL:
	case STG_WATER_FALL_NIGHT:
		ret = 40 ;
		break ;
	case STG_OPERA2:
	case STG_SPIRAL:
		ret = 30 ;
		break ;
	case STG_DEATH_VALLEY:
		ret = 20 ;
		break ;
	case STG_DRAGON_HILLS:
		switch( stg_part_now ) {
		case 2:
		case 3:
			ret = 40 ;
			break ;
		case 1:
			ret = 20 ;
			break ;
		}
		break ;
	}
	return ret ;
}
