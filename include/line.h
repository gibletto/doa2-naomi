/* Lines and curves in space, and the lines a stage's walls are drawn from. In camera.c. */
#ifndef LINE_H
#define LINE_H

#include "types.h"
#include "matrix.h"

/* a value on a curve through four, t of the way from the first to the last */
typedef struct CURVE_VAL {
	Float	v[4];			/* 00 */
	Float	t1, t2;			/* 10: where along it the two in the middle are */
	Float	t;				/* 18: 0..1 */
} CURVE_VAL;

/* how it goes, drawn as straight pieces */
typedef struct CURVE_GRAPH {
	CURVE_VAL	val;		/* 00 */
	Sint32	div;			/* 1C: how many pieces */
	void	( *func )( Float *a, Float *b, void *arg );	/* 20: draws a piece, from a to b */
	void	*arg;			/* 24 */
} CURVE_GRAPH;

/* the same for a point */
typedef struct CURVE_POS {
	VECTOR	p0, p1, p2, p3;	/* 00 */
	VECTOR	now;			/* 30: the point at t */
	Float	t1, t2;			/* 3C */
	Float	t;				/* 44 */
} CURVE_POS;

typedef struct CURVE_LINE {
	CURVE_POS	pos;		/* 00 */
	Sint32	div;			/* 48 */
	void	( *func )( VECTOR *a, VECTOR *b, void *arg );	/* 4C */
	void	*arg;			/* 50 */
} CURVE_LINE;

/* a value on a Bezier curve, which goes from the first to the last and is only drawn towards the
   two in the middle */
typedef struct BEZIER_VAL {
	Float	v[4];			/* 00 */
	Float	t;				/* 10 */
} BEZIER_VAL;

typedef struct BEZIER_GRAPH {
	BEZIER_VAL	val;		/* 00 */
	Sint32	div;			/* 14 */
	void	( *func )( Float *a, Float *b, void *arg );	/* 18 */
	void	*arg;			/* 1C */
} BEZIER_GRAPH;

typedef struct BEZIER_POS {
	VECTOR	p0, p1, p2, p3;	/* 00 */
	VECTOR	now;			/* 30 */
	Float	t;				/* 3C */
} BEZIER_POS;

typedef struct BEZIER_LINE {
	BEZIER_POS	pos;		/* 00 */
	Sint32	div;			/* 40 */
	void	( *func )( VECTOR *a, VECTOR *b, void *arg );	/* 44 */
	void	*arg;			/* 48 */
} BEZIER_LINE;

/* a point on the floor */
typedef struct POINT_XZ {
	Float	x;
	Float	z;
} POINT_XZ;

/* a line on the floor of a stage */
typedef struct FLOOR_LINE {
	POINT_XZ	a, b;		/* 00 */
	Sint32	part;			/* 10: the part of the stage it is in */
} FLOOR_LINE;

/* a stage's lines */
typedef struct FLOOR_LINE_TBL {
	const FLOOR_LINE	*line;	/* 0 */
	Sint16	num;			/* 4 */
	Sint16	part_ck;		/* 6: only those of the part the fight is in count */
} FLOOR_LINE_TBL;

extern FLOOR_LINE_TBL stg_line[] ;

extern Float curve_val( CURVE_VAL *p ) ;
extern void curve_val_draw( CURVE_GRAPH *p ) ;
extern void curve_pos( CURVE_POS *p ) ;
extern void curve_draw( CURVE_LINE *p ) ;
extern Float bezier_val( BEZIER_VAL *p ) ;
extern void bezier_val_draw( BEZIER_GRAPH *p ) ;
extern void bezier_pos( BEZIER_POS *p ) ;
extern void bezier_draw( BEZIER_LINE *p ) ;

/* how far a point is from the line from pos by dir, or -1 if dir is nothing */
extern Float line_pos( VECTOR *dir, VECTOR *pos, VECTOR *p ) ;
/* how far the line from pos by dir is from the one from start by line, or -1 if they are parallel */
extern Float line_cross( VECTOR *dir, VECTOR *pos, VECTOR *line, VECTOR *start ) ;
/* the lines a-b and c-d cross */
extern Sint32 line_ck( POINT_XZ *a, POINT_XZ *b, const POINT_XZ *c, const POINT_XZ *d ) ;
extern Sint32 stg_line_ck( POINT_XZ *a, POINT_XZ *b, Sint32 stg ) ;	/* none of a stage's is crossed */
extern Sint32 stg_line_draw( Sint32 stg ) ;
extern Sint32 checker_disp( void ) ;		/* only prints its name; nothing calls it */

#endif
