/* A sprite as Sega's library draws it (nlSprPut), and what its fields can hold. */
#ifndef NLSPR_H
#define NLSPR_H

#include "types.h"
#include "sega.h"

typedef struct NLSPR {
	Sint32	tex;			/* 00: its texture's number */
	Float	x, y, z;		/* 04 */
	Float	sx, sy;			/* 10: its scale */
	Float	u0, v0;			/* 18 */
	Float	u1, v1;			/* 20 */
	Sint32	ang;			/* 28 */
	Float	alpha;			/* 2c */
	Sint32	trans;			/* 30: the list it goes in */
	Sint32	attr;			/* 34: what x and y are the place of, and how it is drawn */
} NLSPR;

/* trans */
#define NLSPR_OPAQUE	0
#define NLSPR_TRNSL		2		/* translucent */

/* attr: the point of the sprite that x and y are, left to right in bits 0-1 and top to bottom in 2-3 (0: as
   NLSPR_LEFT_TOP), */
#define NLSPR_LEFT_TOP	0x0005
#define NLSPR_TOP		0x0006	/* the middle of its top edge */
#define NLSPR_RIGHT_TOP	0x0007
#define NLSPR_LEFT		0x0009	/* the middle of its left edge */
#define NLSPR_CENTER	0x000A
#define NLSPR_RIGHT		0x000B	/* the middle of its right edge */
#define NLSPR_LEFT_BOTTOM	0x000D
#define NLSPR_RIGHT_BOTTOM	0x000F
/* and how it is drawn */
#define NLSPR_BILINEAR	0x1000
#define NLSPR_FADE		0x2000	/* nlObjPutSetFadeColor's colour is on it */

extern void nlSprPut( NLSPR *spr ) ;
extern void nlSpriteFreeTextureOnce( NLthd *thd, void *pal, Sint32 n ) ;
extern Sint32 nlSpriteChangePalette( Sint32 bank, Sint32 tex, Sint32 no ) ;

#endif
