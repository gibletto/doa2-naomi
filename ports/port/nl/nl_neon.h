/*
 * nl_neon.h  The parameters' three loops, four vertices at a time (nl_neon.c; the C they stand for is in nl_obj.c)
 */

#ifndef NL_NEON_H
#define NL_NEON_H

#include "nl_param.h"

/* a group's light and colours, as lit_vertex and color_vertex take them */
typedef struct {
    float light[3], ambient;
    float specular[3];
    const float* shine;             /* the highlight's table, or NULL */
    int lit, satu;
    float satu_scale, satu_from;
    float face[4], face_offset[4];
    float trnsl, fade[3];
    int as_is, offset;              /* the record's colours go as they are, the second too */
} NL_LIGHT;

#ifdef __ARM_NEON
#define NL_NEON
extern int nl_neon;                 /* DOA2_NEON=0: the C ones */
/* own: the vertices' records; box: the pixels drawn. Writes up to three more than n */
void nl_neon_turn(const uint8_t* const* own, int n, const MTX* m, const float* box, NL_PLACE* o, uint8_t* past);
/* what each three corners in a row of idx show, code written up to seven further. NL_LESS, NL_MORE: the area is below the
   least that is drawn, above the least of the other way; NL_PAST: all three past one side of the screen, or
   no pixel's centre between them; NL_FEW: so small that it may still have none in it, which nl_neon_no_centre tells */
enum { NL_LESS = 1, NL_MORE = 2, NL_PAST = 4, NL_FEW = 8 };
void nl_neon_corners(const NL_PLACE* p, const uint8_t* past, const uint16_t* idx, int n, uint8_t* code);
int nl_neon_no_centre(const NL_PLACE* a, const NL_PLACE* b, const NL_PLACE* c);
/* made[at[]] in a row */
void nl_neon_put(NL_TV* o, const NL_TV* made, const uint16_t* at, int n);
/* made[want[]]; the two kinds: a record's normal lit, its own colour */
void nl_neon_lit(const NL_LIGHT* l, const uint8_t* const* own, const uint16_t* want, int n, const NL_PLACE* p, NL_TV* made);
void nl_neon_colored(const NL_LIGHT* l, const uint8_t* const* own, const uint16_t* want, int n, const NL_PLACE* p, NL_TV* made);
#endif

#endif
