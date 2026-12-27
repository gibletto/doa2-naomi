/*
 * front_art.h  What the front end's own screens and borders are drawn with (front_art.c). Each pixel goes through the
 * caller's plot, which lays rgb on its picture with alpha 0 to 255.
 */
#ifndef FRONT_ART_H
#define FRONT_ART_H

#include <stdint.h>

typedef void (*FRONT_PLOT)(void* to, int x, int y, uint32_t rgb, int alpha);

#define FRONT_BACK      0x04060Cu   /* the screens' ground */
#define FRONT_LINE      0xDCE8FFu   /* its thin lines */
#define FRONT_ELECTRIC  0x1890FFu   /* the title's glow, and the lamps */

/* FRONT_BACK with thin lines across, for a picture tall high (the lines lie by it) */
void front_ground(FRONT_PLOT plot, void* to, int x, int y, int w, int h, int tall);
void front_shade(FRONT_PLOT plot, void* to, int x, int y, int w, int h);    /* a dark panel laid over it, for text */
/* a soft light, r to where it ends, power its middle's alpha; drawn in x0 to x1 only */
void front_lamp(FRONT_PLOT plot, void* to, int cx, int cy, int r, int power, int x0, int x1);
void front_title(FRONT_PLOT plot, void* to, int x, int y, const char* s, int scale);    /* 6 by 7 times scale a letter */
void front_logo(FRONT_PLOT plot, void* to, int x, int y, int h);    /* h high, front_logo_width(h) wide; the PC's (front_logo.c) */
int front_logo_width(int h);

#endif
