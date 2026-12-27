/* SPDX-License-Identifier: MIT
 * sh4fpu.h  The SH-4's FIPR, FTRV, FSRRA and FSCA as its hardware computes them: see sh4fpu.c
 * Values are the bits of single floats. rz: FPSCR.RM is round to zero; dn: FPSCR.DN, denormals are zeroes.
 */

#ifndef SH4FPU_H
#define SH4FPU_H

#include <stdint.h>

uint32_t sh4fpu_fipr(const uint32_t* fvm, const uint32_t* fvn, int rz, int dn);     /* what FVn's last becomes */
/* n vectors, one after the other, by one matrix; out may be fv, not xmtrx */
void sh4fpu_ftrv(const uint32_t* xmtrx, const uint32_t* fv, uint32_t* out, int n, int rz, int dn);
/* the same for two vectors that have numbers at two places only, ka and kb, which differ, and 0.0 at the others: x[0] and
   x[2] at ka, x[1] and x[3] at kb; out: the two results, 8 numbers, not of xmtrx or x */
void sh4fpu_ftrv_two(const uint32_t* xmtrx, int ka, int kb, const uint32_t* x, uint32_t* out, int rz, int dn);
uint32_t sh4fpu_fsrra(uint32_t x, int rz, int dn);
int32_t sh4fpu_fsca(uint32_t angle);                    /* the sine, in units of 2^-26 */
uint32_t sh4fpu_fsca_round(int32_t value, int rz);      /* the float FSCA makes of it */

#endif
