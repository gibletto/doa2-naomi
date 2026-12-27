/* A model as the library draws it: a head, then strips of vertices, each after its parameters. What
   changes a model's colours, textures or vertices walks it by these. */
#ifndef STRIP_H
#define STRIP_H

#include "types.h"

/* a float that is also taken as a whole number: a vertex's x, whose low bit is a flag, or a colour
   copied as it is */
typedef union STG_FLAG_F {
	Float	f;
	Sint32	flag;
} STG_FLAG_F;

/* a strip of a model: its parameters as the hardware takes them, then size bytes of vertices. A model's
   strips follow its first six words, and a zero pcw ends them. */
typedef struct STG_STRIP {
	Uint32	pcw, isp, tsp, tcw;		/* 0x00 */
	Uint32	unk_10[4];
	Sint32	tex_no;			/* 0x20: the number its texture goes by */
	Sint32	shade;			/* 0x24: how it is lit: 0 plainly, above 0 with a highlight, a row of the library's table;
								   below 0 not by the light (STRIP_SHADE_) */
	Float	ambient;		/* 0x28: how much of its colour is there without the light */
	Float	alpha;			/* 0x2C */
	STG_FLAG_F	color[3];	/* 0x30: r, g, b */
	Float	offset_alpha;	/* 0x3C */
	STG_FLAG_F	offset[3];	/* 0x40 */
	Sint32	size;			/* 0x4C */
} STG_STRIP;

#define STRIP_SHADE_FLAT	( -1 )		/* shade: its colour as it is */
#define STRIP_SHADE_VTX	( -3 )		/* its vertices have colours of their own. -2 is a bump map; the game asks for none */

/* the word before a strip's vertices */
typedef struct STG_KIND {
	Uint8	unk_0:6 ;
	Uint8	cull:2 ;		/* CULL_ */
} STG_KIND;

/* which triangles the graphics chip leaves out */
#define CULL_NONE	0
#define CULL_SMALL	1		/* only the tiniest: both sides are seen */
#define CULL_NEG	2		/* and those that turn one way, */
#define CULL_POS	3		/* or the other */

/* a vertex of a model, as the stages change them. A strip's vertices are whole, or without the flag
   in x a reference of eight bytes to one before. */
typedef struct STG_VTX {
	STG_FLAG_F	x;			/* 0x00: 1, a whole vertex */
	Float	y, z;
	Float	nx, ny, nz;		/* 0x0C */
	Float	u;				/* 0x18 */
	STG_FLAG_F	v;			/* 0x1C */
} STG_VTX;

/* a model as words, for what walks one to its end: the head (its flag, below 0 for none, and its sphere),
   then strips' parameters (a word below 0) and runs of vertices (their kind, and how many), up to a 0 */
#define OBJ_HEAD	6
#define STRIP_HEAD	( sizeof( STG_STRIP ) / 4 )
#define RUN_HEAD	2
#define RUN_STRIP	0x10		/* kind: the number is of vertices, */
#define RUN_TRI		8			/* or of threes */
#define VTX_WHOLE	1			/* in a vertex's first word: it is a whole one, */
#define VTX_SIZE	( sizeof( STG_VTX ) / 4 )
#define VTX_REF		2			/* or a reference to one before */
#define VTX_U		6
#define VTX_V		7
#define VTX_WORD( obj, n )	( ( STG_FLAG_F * )( obj ) + ( n ) )
#define OBJ_POS( obj )		( ( VECTOR * )( ( obj ) + 2 ) )	/* its sphere's middle */
#define OBJ_OFF( obj )		( ( obj )[0] < 0 )			/* a model that is not to be drawn, */
#define OBJ_EMPTY( obj )	( ( obj )[OBJ_HEAD] == 0 )	/* or has no strip */

#define OBJ_STRIP( obj )	( ( STG_STRIP * )( ( obj ) + OBJ_HEAD ) )	/* its first strip */

/* from the end of strip s's parameters (NEXT: from s itself) to the next strip */
#define STG_STRIP_SKIP( p, s )	p = ( STG_STRIP * )( ( Uint8 * )p + s->size )
#define STG_STRIP_NEXT( p, s )	p = ( STG_STRIP * )( ( Uint8 * )( s + 1 ) + s->size )
/* strip s to the next, counted in words */
#define STG_STRIP_STEP( s )		s = ( STG_STRIP * )( ( s )->size / 4 + ( Sint32 * )( ( s ) + 1 ) )
#define STG_STRIP_KIND( s )		( ( STG_KIND * )( ( s ) + 1 ) )
/* a strip's parameters by word, where the model is walked as words, and the words that are floats */
#define STRIP_TCW		3
#define STRIP_TEX_NO	8
#define STRIP_SHADE		9
#define STRIP_AMBIENT	10
#define STRIP_COLOR		12
#define STRIP_OFFSET	16
#define STRIP_SIZE		19
#define STRIP_F( obj )		( ( Float * )( obj ) )
#define STRIP_NEXT( obj )	obj = obj + obj[STRIP_SIZE] / 4 + STRIP_HEAD
#define OBJ_STRIP_SKIP( obj, s )	obj = ( Sint32 * )( ( Uint8 * )obj + s->size )

#define STG_TEX_ADR		0x1FFFFF	/* in tcw: where the texture is */
#define STG_TEX_SET( s, adr )	( s )->tcw = ( ( s )->tcw & ~STG_TEX_ADR ) | ( ( adr ) & STG_TEX_ADR )

#endif
