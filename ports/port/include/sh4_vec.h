/*
 * sh4_vec.h  FIPR, FTRV's sums and FSRRA, by sh4_float.h's profile
 */

#ifndef SH4_VEC_H
#define SH4_VEC_H

#include <string.h>

#include "sh4_float.h"
#include "../ext/sh4fpu/sh4fpu.h"

/* set while a task runs that only draws (task.c): there the sums are the host's, computed exactly and rounded once, which
   is a tenth of the work of the hardware's */
extern int sh4_drawing;

#if defined(DOA2_FLOAT_DOJO)
#define SH4_EXACT 1
#elif defined(DOA2_FLOAT_FULL)
#define SH4_EXACT 0
#else
#define SH4_EXACT sh4_drawing
#endif
#ifdef DOA2_FLOAT_FULL
#define FSRRA_EXACT 0
#else
#define FSRRA_EXACT sh4_drawing
#endif

/* a . b, of four; the hardware's product isn't the same both ways: b is FVn */
static __inline__ float sh_fipr(float x, float y, float z, float w, float a, float b, float c, float d) {
    if (SH4_EXACT) {
        return (float)((double)x * a + (double)y * b + (double)z * c + (double)w * d);
    } else {
        float m[4] = { x, y, z, w }, n[4] = { a, b, c, d }, f;
        uint32_t fvm[4], fvn[4], r;
        memcpy(fvm, m, sizeof fvm);
        memcpy(fvn, n, sizeof fvn);
        r = sh4fpu_fipr(fvm, fvn, 1, 1);
        memcpy(&f, &r, sizeof f);
        return f;
    }
}

/* the same with w = 0 */
static __inline__ float sh_fipr3(float x, float y, float z, float a, float b, float c) {
    return SH4_EXACT ? (float)((double)x * a + (double)y * b + (double)z * c) : sh_fipr(x, y, z, 0.0f, a, b, c, 0.0f);
}

/* FTRV: n rows (4 at most) of v by the matrix m; out may be v or m */
static __inline__ void sh_ftrv(const float* m, const float* v, float* out, int n) {
    if (SH4_EXACT) {
        float r[16];
        int i;
        for (i = 0; i < 4 * n; i++) {
            const float *p = &v[i & ~3], *q = &m[i & 3];
            r[i] = (float)((double)p[0] * q[0] + (double)p[1] * q[4] + (double)p[2] * q[8] + (double)p[3] * q[12]);
        }
        memcpy(out, r, 16 * (size_t)n);
    } else {
        uint32_t xmtrx[16], fv[16];
        memcpy(xmtrx, m, sizeof xmtrx);
        memcpy(fv, v, 16 * (size_t)n);
        sh4fpu_ftrv(xmtrx, fv, fv, n, 1, 1);
        memcpy(out, fv, 16 * (size_t)n);
    }
}

/* FTRV of two rows that have numbers at a and b only, which differ: v[0] and v[2] at a, v[1] and v[3] at b; out: the two
   results, not v */
static __inline__ void sh_ftrv_two(const float* m, int a, int b, const float* v, float* out) {
    if (SH4_EXACT) {
        float r[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
        r[a] = v[0], r[b] = v[1], r[4 + a] = v[2], r[4 + b] = v[3];
        sh_ftrv(m, r, out, 2);
    } else {
        uint32_t xmtrx[16], x[4], r[8];
        memcpy(xmtrx, m, sizeof xmtrx);
        memcpy(x, v, sizeof x);
        sh4fpu_ftrv_two(xmtrx, a, b, x, r, 1, 1);
        memcpy(out, r, sizeof r);
    }
}

/* one over the square root */
static __inline__ float sh_fsrra(float x) {
#ifdef FSRRA_TWICE
    float r = __builtin_sqrtf(x);
    return 1.0f / r;
#else
    if (FSRRA_EXACT) {
        return (float)(1.0 / __builtin_sqrt((double)x));
    } else {
        float f;
        uint32_t r;
        memcpy(&r, &x, sizeof r);
        r = sh4fpu_fsrra(r, 1, 1);
        memcpy(&f, &r, sizeof f);
        return f;
    }
#endif
}

#endif
