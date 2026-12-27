/*
 * vr2_vary.h  A saved frame's parameters made into others for vr2_bench.c, each with one thing changed, so that the
 * difference in the core's time is that thing's
 */

#ifndef VR2_VARY_H
#define VR2_VARY_H

#include <stdint.h>

enum {
    VARY_NONE,
    VARY_AWAY,              /* every strip off the screen */
    VARY_HEADS,             /* a header before each strip */
    VARY_HALVES,            /* each strip cut in two */
    VARY_SINGLES,           /* each triangle a strip */
    VARY_JOINED,            /* strips with one header made one, by triangles without an area */
    VARY_OPAQUE, VARY_PUNCH, VARY_TRANS,        /* that list only */
    VARY_NO_PUNCH, VARY_NO_TRANS, VARY_NO_VOLUMES,
    VARY_PLAIN,             /* no textures */
    VARY_TEX8,              /* one texture of 8 by 8 (VARY_TEX8_AT) */
    VARY_POINT, VARY_BILINEAR,                  /* every texture's filter */
    VARY_MIPS,              /* square twiddled textures read as if they had smaller levels: wrong pictures, right places */
    VARY_CULL2, VARY_CULL3, /* the two-sided strips one-sided, either way */
    VARY_SMALL,             /* no strip of a quarter of the screen or more */
    VARY_SEEN,              /* no opaque strip that others hide wholly */
    VARY_NEAR, VARY_FAR,    /* the opaque strips from the nearest on, from the farthest on */
    VARY_NO_BACKS,          /* the triangles that face away or cover no pixel's centre taken out (more strips) */
    /* the shadow volumes: every second face left out; each half as large; all of them one volume; the first half of them.
       Wrong shadows, but the difference in time is the faces', the places', the volumes' */
    VARY_VOL_FACES, VARY_VOL_SMALL, VARY_VOL_JOINED, VARY_VOL_FEW,
    VARY_LEVEL,             /* where a texture has smaller levels, one smaller than asked for */
    VARY_KINDS
};

#define VARY_PARTS 16       /* vary_without's: the opaque strips in their order, without one part of them */
uint32_t vary_without(int part, const uint8_t* in, uint32_t bytes, uint8_t* out);

#define VARY_TEX8_AT 0xFFF000u

typedef struct {
    uint32_t bytes, heads, strips, vertices, triangles, two_sided, big, mips, square;
    uint32_t backs, specks;         /* triangles that face away from their header's culling; that cover no pixel's centre */
    uint32_t tiles, volumes;        /* tiles the others' boxes touch, summed; the volumes' triangles */
    double area[3];         /* triangles' pixels on the screen, less those that face away: opaque, punch-through, translucent */
} VARY_COUNT;

extern const char* const vary_name[VARY_KINDS];
/* out has room for four times bytes; the new length */
uint32_t vary(int kind, const uint8_t* in, uint32_t bytes, uint8_t* out);
/* a frame of our own: quads of W by H pixels over the whole screen, LAYERS deep, moved by SHIFT pixels each way */
typedef struct {
    int w, h, layers, shift;
    int texture, scale;             /* its side (0: none), and texels a pixel, by 4 */
    int mips, vq, trans;
} VARY_QUADS;
uint32_t vary_quads(const VARY_QUADS* q, uint8_t* out);
#define VARY_TEXTURE_AT 0x800000u
void vary_count(const uint8_t* in, uint32_t bytes, VARY_COUNT* c);

#endif
