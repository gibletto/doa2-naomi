/*
 * nl_bench.h  A frame's groups as send_runs takes them, saved by a counting build (DOA2_TADUMP's frames, groups_N.bin)
 * for port/mister/vr2_bench.c. Such a file holds the game's models: it is never put in a package or the repository
 */

#ifndef NL_BENCH_H
#define NL_BENCH_H

#include <stdint.h>

#define NL_BENCH_MAGIC 0x31424C4Eu      /* "NLB1", then the highlight's table and the lights as they were at the end */

typedef struct {
    uint32_t bytes;                     /* the group after this, its header with it, up to a multiple of 4 */
    float xm[16];
    float near_w, light[3], specular[3], ambient, trnsl, lit_ambient;
    float box[4], face[4], face_offset[4], fade[3], satu_threshold[2];
    uint32_t lights, gp0;
    int32_t ml, satu, shade, cut, boxed, mode;      /* mode: 0 the colours turned by the light, 1 as they are, 2 both of them */
    int32_t list;
    uint32_t head[8];
} NL_BENCH_GROUP;

#endif
