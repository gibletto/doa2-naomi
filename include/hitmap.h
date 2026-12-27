/* What a stage is to stand on and run into: its floor as a grid of heights, and its walls as lines
   seen from above. */
#ifndef HITMAP_H
#define HITMAP_H

#include "types.h"
#include "matrix.h"

/* a cell of the floor's grid: how high its corner is, and what is there */
#define CELL_HIGH		0x0FFF			/* in HIT_UNIT, from the stage's lowest */
#define HIT_UNIT		( 1.0F / 1024.0F )
#define HIT_KIND( c )	( ( Sint32 )( c ) >> 12 )
#define HIT_OUT			0x8000			/* no floor: behind a wall */

/* what a floor or a wall is. A floor's is 0-7 */
#define HIT_FLOOR		7				/* the bits of a floor's kind */
#define FLOOR_LEVEL		4				/* its slope isn't looked at */
#define FLOOR_WET		5				/* one slips on it, and it splashes. Only STG_WHITE_STORM has it */
#define FLOOR_WET2		6				/* the same, in the other stages too */
#define FLOOR_HURT		7				/* hurts one who falls on it; no stage has it */

/* a wall's (wall_kind); most have a low one and a high one */
#define HIT_WALL		8				/* the first of the walls': it only stops a player */
#define HIT_WALL_HIGH	9
#define STG_SOLID		10				/* one a player may be thrown against */
#define STG_SOLID_HIGH	11
#define STG_BREAK		12				/* the same, and in some stages it breaks */
#define STG_BREAK_HIGH	13
#define STG_EDGE		14				/* an edge to fall from */
#define STG_POST		16				/* in a row of posts or panes */
#define STG_POST_HIGH	17
#define STG_RIM			18				/* the rim before an edge, by lines of its own */
#define HIT_NONE		0xFE			/* a wall that stops nothing */

/* what a search has found */
#define STG_HIT_CK( k )	( ( ( k ) >= HIT_WALL ) ? 1 : 0 )	/* anything that stops a player */
#define STG_WALL_CK( k )	( ( ( k ) == STG_BREAK_HIGH || ( k ) == STG_BREAK ) ? 1 : 0 )
#define STG_EDGE_CK( k )	( ( ( k ) == STG_EDGE ) ? 1 : 0 )
#define STG_OPEN_CK( k )	( ( ( k ) < HIT_WALL ) ? 1 : 0 )	/* only the floor goes on */
#define STG_RIM_KIND_CK( k )	( ( ( k ) == STG_RIM ) ? 1 : 0 )

/* a pillar or a post, not a flat wall */
#define STG_POST_CK( k )	( ( ( k ) == STG_POST_HIGH || ( k ) == STG_POST ) ? 1 : 0 )

/* anything a player may be thrown against */
#define STG_STOP_CK( k )	( ( ( k ) == STG_SOLID_HIGH || ( k ) == STG_BREAK_HIGH || ( k ) == STG_SOLID || ( k ) == STG_BREAK || \
	( k ) == STG_POST_HIGH || ( k ) == STG_POST ) ? 1 : 0 )

/* a wall that the camera sees over */
#define HIT_LOW_CK( kind )	( ( kind ) == HIT_WALL || ( kind ) == STG_SOLID || ( kind ) == STG_BREAK || ( kind ) == STG_EDGE || \
	( kind ) == STG_POST )

typedef struct HIT_POINT {
	Float	x, z;
} HIT_POINT;

/* a wall, from one of the points to another */
typedef struct HIT_LINE {
	Uint16	from, to;		/* 0x0 */
	Uint16	ang;			/* 0x4: the way out through it */
	Uint8	kind;			/* 0x6 */
} HIT_LINE;

/* a line from a place, how far and at what slopes to look along it, and what is there */
typedef struct STG_LINE {
	Float	x, z;
	Sint32	ang;
	Sint32	mode;				/* what is looked for: FIND_ for stg_search(), else ASK_ in hitmap.c */
	HIT_LINE	*line;		/* the wall it is at */
} STG_LINE;

/* which of the walls within the range stg_search() takes */
#define FIND_NEAR		0		/* the nearest, */
#define FIND_ANG		1		/* the one nearest to the line, */
#define FIND_SIDE		2		/* or the one met most nearly straight on */
#define FIND_STOP		3		/* as FIND_ANG, of those that stop one on the ground, whatever is before it */

typedef struct STG_RANGE {
	Float	dist;
	Sint32	ang_min, ang_max;
} STG_RANGE;

typedef struct STG_FIND {
	Float	dist;
	Sint32	ang;
	Sint32	side;
} STG_FIND;

/* where they are in the stage's file, from its start */
typedef struct HIT_FILE {
	Sint32	cell, point, line;
} HIT_FILE;

extern HIT_FILE *hit_file;
extern Float hit_size;					/* a cell's side */
extern Float hit_y;						/* the lowest floor, less 1 */
extern Float hit_x0, hit_z0;			/* the grid's corners */
extern Float hit_x1, hit_z1;
extern Sint32 hit_nx, hit_nz;			/* its corners each way */
extern Sint32 hit_line_num;
extern Uint16 *hit_cell;				/* NULL, all of it is a floor at 1 */
extern HIT_POINT *hit_point;
extern HIT_LINE *hit_line;

extern void stg_hit_set( void ) ;		/* the current stage's */
extern void stg_hit_end( void ) ;
extern Float floor_y( Float x, Float z ) ;		/* the floor's height */
extern Float floor_y_near( Float x, Float z ) ;	/* the nearest corner's height */
extern Sint32 floor_kind( Float x, Float z ) ;	/* what the floor is made of */
extern Float floor_norm_get( Float x, Float z, VECTOR *n ) ;	/* the height, and how the floor slopes */
extern Sint32 wall_near( Sint32 *ang, Float *dist, Float x, Float z ) ;
extern Sint32 stage_hit( Sint32 *ang, Float *dist, Float x, Float z ) ;	/* the floor's kind there, or the wall one has gone through */
extern Sint32 wall_near_xz( Sint32 *ang, Float *dist, Float x, Float z ) ;	/* the nearest the camera minds */
extern Sint32 wall_near_get( Sint32 *ang, Float *dist, Float x, Float z ) ;	/* the nearest a player does */
extern Sint32 wall_search( Sint32 *ang, Float *dist, Float x, Float z, Sint32 dir, Sint32 range, Float len ) ;
extern Sint32 wall_dist_get( Float *dist, Float x, Float z, Sint32 ang ) ;	/* the one at an angle */
extern Sint32 wall_dist_ang_get( Float *dist, Float x, Float z, Sint32 ang ) ;	/* the same, for the camera */
extern Sint32 stg_search( STG_FIND *find, STG_RANGE *range, STG_LINE *line ) ;
extern Sint32 stg_wall_near( Float x, Float z ) ;	/* what breaks, within 2 of a place, or -1 */
extern Sint32 stg_wall_push( Sint32 *ang, Float *dist, VECTOR *pos, Sint32 no ) ;	/* and the way one has come into it */
extern void stg03_hit_open( void ) ;
extern void stg13_hit_change( void ) ;
extern void stg15_hit_fix( void ) ;

/* the stage is shown, and its task has run a frame since it began */
typedef struct STG_DISP {
	Uint8	on, ready;
} STG_DISP;

/* the edges of the box a fight is in, about the middle (stg_side_set) */
typedef struct STG_SIDE {
	Sint16	right, left ;
	Sint16	unk_04[2] ;
	Sint16	front, back ;
} STG_SIDE ;

#endif
