/*
 * blur.h  The blur of the blow that ends a match, doa2.cfg's ko_blur. arcade: the game's own, the whole picture before over
 * each new one. clear: the picture before goes outward over the new one, faintly in the middle, more towards the edges
 */

#ifndef BLUR_H
#define BLUR_H

#include "rd.h"

enum { BLUR_ARCADE, BLUR_CLEAR, BLUR_STYLES };
extern const char* const blur_names[BLUR_STYLES];
int blur_style(void);
void blur_style_set(int style);         /* and into doa2.cfg */

/* the board the picture before is drawn on, in strips across the screen, for a blur's frame AGE (0 is its first), the picture
   BACK frames old, 1 or 2: the places on the screen and in the picture both in the screen's pixels, the alpha in base */
#define BLUR_STRIPS 12
#define BLUR_STRIP 34
#define BLUR_DEPTH 6.62f                /* 1/w, where the game has its own */
void blur_board(RD_VTX v[BLUR_STRIPS][BLUR_STRIP], int age, int back);

/* A front end that keeps the picture it shows, in place of a scene drawn once more for it: draw puts the board into this
   frame, off the texture NO, which the picture of two frames ago is in.
   NULL: the scene is drawn twice, as the game does it; and where a core draws, its own blur */
extern void (*blur_draw)(int no, int age);
/* once at a frame's end: the texture its picture goes into for the second frame after it, or 0 */
int blur_kept(void);

#endif
