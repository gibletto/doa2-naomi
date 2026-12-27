/* SPDX-License-Identifier: MIT
 * sh4fpu.c  The SH-4's FIPR, FTRV, FSRRA and FSCA as its hardware computes them, to the bit
 *
 * From MAME's src/devices/cpu/sh/sh4fpu.cpp and sh4fpu.h (commit a245d2685179cf8fbefd2311db65e0c09960e553, 2026-10-15),
 * license:MIT, copyright-holders: Stefanos Kornilios Mitsis Poiitidis, R. Belmont; which says that it is derived from
 * https://gist.github.com/skmp/4bd7b38149fc455978b5104201573236
 * Changed here: C for C++, the exceptions it returns left out, the multiplier worked out as a whole product less what
 * its rows lose, and FIPR's and FTRV's sums made a quicker way where the FPU rounds to zero and has denormals as zeroes,
 * which gives the same bits (the second half of this file). Why the hardware does as
 * it does is told there.
 *
 * Copyright (c) Stefanos Kornilios Mitsis Poiitidis, R. Belmont
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated
 * documentation files (the "Software"), to deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit
 * persons to whom the Software is furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all copies or substantial portions of the
 * Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE
 * WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
 * COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR
 * OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */

#include "sh4fpu.h"

#ifdef SH4FPU_COUNT
/* A build to count with: each call by where it came from, written at the end to the file that
   DOA2_FPU_COUNT names; with DOA2_FPU_REC=prefix the inputs too, of every DOA2_FPU_EVERY-th call */
#include <stdio.h>
#include <stdlib.h>

enum { C_FIPR, C_FTRV, C_FSRRA, C_KINDS, C_SLOTS = 4096 };
static const char* const count_name[C_KINDS] = { "fipr", "ftrv", "fsrra" };
static struct {
    const void* from;
    int kind;
    unsigned long calls, sums;
} counted[C_SLOTS];
static FILE* rec_file[C_KINDS];
static unsigned long rec_every = 1, rec_at[C_KINDS];

static void count_end(void) {
    FILE* f = fopen(getenv("DOA2_FPU_COUNT"), "w");
    int i;
    for (i = 0; f != NULL && i < C_SLOTS; i++) {
        if (counted[i].calls) {
            fprintf(f, "%s %p %lu %lu\n", count_name[counted[i].kind], counted[i].from, counted[i].calls, counted[i].sums);
        }
    }
    if (f != NULL) {
        fclose(f);
    }
    for (i = 0; i < C_KINDS; i++) {
        if (rec_file[i] != NULL) {
            fclose(rec_file[i]);
        }
    }
}

static void count_begin(void) {
    const char* prefix = getenv("DOA2_FPU_REC");
    char path[512];
    int i;
    if (getenv("DOA2_FPU_EVERY") != NULL) {
        rec_every = strtoul(getenv("DOA2_FPU_EVERY"), NULL, 10);
    }
    for (i = 0; prefix != NULL && i < C_KINDS; i++) {
        snprintf(path, sizeof path, "%s.%s", prefix, count_name[i]);
        rec_file[i] = fopen(path, "wb");
    }
    atexit(count_end);
}

/* 1: its inputs are to be kept, in rec_file[kind] */
static int count(int kind, const void* from, int sums) {
    static int on = -1;
    unsigned i = ((unsigned)((uintptr_t)from >> 2) * 2654435761u >> 20) + (unsigned)kind;
    if (on < 0) {
        on = getenv("DOA2_FPU_COUNT") != NULL;
        if (on) {
            count_begin();
        }
    }
    if (!on) {
        return 0;
    }
    for (i %= C_SLOTS; counted[i].calls && (counted[i].from != from || counted[i].kind != kind); i = (i + 1) % C_SLOTS) {
    }
    counted[i].from = from;
    counted[i].kind = kind;
    counted[i].calls++;
    counted[i].sums += (unsigned long)sums;
    return rec_file[kind] != NULL && rec_at[kind]++ % rec_every == 0;
}
#define COUNT(kind, sums) count(kind, __builtin_return_address(0), sums)
#define KEEP(kind, p, words) fwrite(p, 4, words, rec_file[kind])
#else
#define COUNT(kind, sums) 0
#define KEEP(kind, p, words) ((void)0)
#endif

/* a test's count of the sums that needed the rows */
#ifndef SUMS_EXACT
#define SUMS_EXACT ((void)0)
#endif

#define SIGN 0x80000000u
#define QNAN 0x7FBFFFFFu
#define INFINITY_BITS 0x7F800000u
#define LARGEST_BITS 0x7F7FFFFFu

/* a product register adds this, then drops its low 20 bits */
#define ROUND ((int64_t)1 << 19)
/* a register p of FIPR's is worth p * 2^(the biased exponents' sum - this) */
#define PRODUCT_SCALE (2 * (127 + 23) - 20)
#define FSCA_KC 0x648340

/* word m, of sin(m * pi / 32): the sine; pi / 2 of it as 23 bits and an exponent; 2646 of it */
static const struct {
    uint32_t c0, l;
    uint8_t e;
    uint16_t q;
} fsca_rom[17] = {
    { 0, 0x000000, 0, 0x000 },
    { 6577819, 0x4ed47f, 3, 0x103 },
    { 13092290, 0x4e7352, 2, 0x204 },
    { 19480674, 0x74bafb, 2, 0x300 },
    { 25681450, 0x4cf16d, 1, 0x3f5 },
    { 31634899, 0x5ec7aa, 1, 0x4df },
    { 37283686, 0x6fb43b, 1, 0x5be },
    { 42573411, 0x7f8d66, 1, 0x68f },
    { 47453131, 0x47160c, 0, 0x74f },
    { 51875851, 0x4db624, 0, 0x7fd },
    { 55798982, 0x5396a4, 0, 0x898 },
    { 59184735, 0x58a910, 0, 0x91d },
    { 62000504, 0x5ce0e5, 0, 0x98c },
    { 64219180, 0x6033bf, 0, 0x9e4 },
    { 65819382, 0x62996b, 0, 0xa23 },
    { 66785715, 0x640c00, 0, 0xa49 },
    { 67108863, 0x6487ed, 0, 0xa56 },
};

/* the root's reciprocal at a node, and the three coefficients about it: 17 nodes for an even exponent, 17 for an odd */
static const struct {
    uint32_t c0, rec1;
    uint8_t e1;
    uint16_t c2, c3;
} fsrra_rom[34] = {
    { 67108864, 0x400000, 2, 12296, 320 },
    { 65105160, 0x74dfa6, 1, 10566, 260 },
    { 63270842, 0x6b454d, 1, 9159, 212 },
    { 61583317, 0x62ea16, 1, 8000, 176 },
    { 60023991, 0x5b96df, 1, 7037, 148 },
    { 58577421, 0x552032, 1, 6228, 124 },
    { 57230630, 0x4f6360, 1, 5545, 106 },
    { 55972662, 0x4a4474, 1, 4962, 90 },
    { 54794160, 0x45aca4, 1, 4460, 78 },
    { 53687088, 0x418937, 1, 4029, 68 },
    { 52644524, 0x7b9555, 0, 3651, 58 },
    { 51660427, 0x74c814, 0, 3323, 52 },
    { 50729532, 0x6e94e4, 0, 3035, 46 },
    { 49847212, 0x68e955, 0, 2779, 40 },
    { 49009384, 0x63b5b8, 0, 2553, 36 },
    { 48212432, 0x5eec9f, 0, 2352, 32 },
    { 47453132, 0x5a8279, 0, 2174, 28 },

    { 47453132, 0x5a8279, 1, 8695, 226 },
    { 46036301, 0x52a463, 1, 7471, 183 },
    { 44739243, 0x4bda13, 1, 6476, 151 },
    { 43545981, 0x45f16b, 1, 5658, 124 },
    { 42443371, 0x40c371, 1, 4976, 104 },
    { 41420491, 0x7862d1, 0, 4404, 87 },
    { 40468166, 0x704598, 0, 3921, 74 },
    { 39578650, 0x6907ab, 0, 3508, 63 },
    { 38745321, 0x6288d1, 0, 3154, 55 },
    { 37962507, 0x5cae91, 0, 2847, 47 },
    { 37225301, 0x5762f9, 0, 2581, 41 },
    { 36529438, 0x5293b8, 0, 2350, 36 },
    { 35871196, 0x4e3168, 0, 2146, 32 },
    { 35247303, 0x4a2f01, 0, 1965, 28 },
    { 34654868, 0x468169, 0, 1805, 25 },
    { 34091336, 0x431f22, 0, 1664, 22 },
    { 33554432, 0x400000, 0, 1537, 20 },
};

/* the multiplier: rec is Booth recoded in rows of two bits, mul is what they multiply. Rows 0 to 8 lose what they have
   below column 16, and a negative row of them is its complement without the 1; rows 0 to 2 add a carry when two of them
   have column 15, rows 6 to 8 lose the parity of column 16. row: what three bits put in a row (rows_of) */
static inline void rows_of(uint32_t row[8], int32_t mul) {
    const uint32_t m = (uint32_t)mul;
    row[0] = row[7] = 0;
    row[1] = row[2] = m;
    row[3] = m * 2;
    row[4] = ~(m * 2);
    row[5] = row[6] = ~m;
}

static inline int64_t multiply_rows(int32_t rec, int32_t mul, const uint32_t row[8]) {
    const uint32_t low = (uint32_t)rec & 0x3FFFF, negative = low >> 1 & ~(low & low << 1) & 0x15555;
    uint32_t lost = negative, carry, parity, r0, r1, r2;
#define ROW(k) (row[low >> (2 * (k) - 1) & 7] << 2 * (k))
    r0 = row[low << 1 & 7], r1 = ROW(1), r2 = ROW(2);
    lost += (r0 & 0xFFFF) + (r1 & 0xFFFF) + (r2 & 0xFFFF);
    carry = (r0 & r1) | (r0 & r2) | (r1 & r2);
    lost += (ROW(3) & 0xFFFF) + (ROW(4) & 0xFFFF) + (ROW(5) & 0xFFFF);
    r0 = ROW(6), r1 = ROW(7), r2 = ROW(8);
    lost += (r0 & 0xFFFF) + (r1 & 0xFFFF);
    parity = r0 ^ r1 ^ r2;
#undef ROW
    return (int64_t)rec * mul - (int32_t)(lost + (parity & 0x10000) - ((carry & 0x8000) << 1));
}

static int64_t multiply(int32_t rec, int32_t mul) {
    uint32_t row[8];
    rows_of(row, mul);
    return multiply_rows(rec, mul, row);
}

/* a product register that feeds a multiplier */
static int32_t latch(int32_t rec, int32_t mul) {
    return (int32_t)((multiply(rec, mul) + ROUND) >> 23);
}

/* a product through its aligner, which cuts it off; a negative one gets a 1 */
static int64_t align(int32_t rec, int32_t mul, int shift) {
    int64_t p = multiply(rec, mul) + ROUND;
    return (p >> shift) + (p < 0);
}

/* 24 bits of a value whose top bit is given */
static uint32_t round_mantissa(uint64_t value, int* top, int rz) {
    int shift = *top - 23;
    uint32_t r;
    if (shift <= 0) {
        return (uint32_t)(value << -shift);
    }
    r = (uint32_t)(value >> shift);
    if (!rz) {
        uint64_t rest = value & (((uint64_t)1 << shift) - 1), half = (uint64_t)1 << (shift - 1);
        if (rest > half || (rest == half && (r & 1))) {
            r++;
            if (r >> 24) {
                r >>= 1;
                ++*top;
            }
        }
    }
    return r;
}

static int top_bit(uint64_t v) {
    return 63 - __builtin_clzll(v);
}

/* FIPR with an infinity or a NaN in it */
static uint32_t not_finite(const uint32_t* fvm, const uint32_t* fvn, int dn) {
    int i, infinities[2] = { 0, 0 };
    for (i = 0; i < 4; i++) {
        uint32_t a = fvm[i] & 0x7FFFFFFF, b = fvn[i] & 0x7FFFFFFF;
        if (a > INFINITY_BITS || b > INFINITY_BITS) {
            return QNAN;
        }
        if (a == INFINITY_BITS || b == INFINITY_BITS) {
            if (a < (dn ? 0x800000 : 1) || b < (dn ? 0x800000 : 1)) {
                return QNAN;
            }
            infinities[(fvm[i] ^ fvn[i]) >> 31]++;
        }
    }
    if (infinities[0] && infinities[1]) {
        return QNAN;
    }
    if (infinities[0] + infinities[1] >= 2) {
        return ((fvm[0] ^ fvn[0]) & SIGN) | INFINITY_BITS;
    }
    return (infinities[1] ? SIGN : 0) | INFINITY_BITS;
}

/* a float taken apart: f is 0 for what counts as nothing */
typedef struct {
    int32_t f, e;
    uint32_t bits;
} PART;

/* 0: an infinity or a NaN */
static inline int take(PART* p, uint32_t x, int dn) {
    const int e = x >> 23 & 255;
    p->bits = x;
    p->f = (int32_t)(x & 0x7FFFFF);
    p->e = e;
    if (e) {
        p->f |= 0x800000;
    } else {
        p->f = dn ? 0 : p->f;
        p->e = 1;
    }
    return e != 255;
}

/* the sum of four products: step apart in b, which is recoded */
static inline uint32_t sum_of(const PART* a, const uint32_t row[4][8], const PART* b, int step, int rz, int dn) {
    int i, exponent[4], greatest = 0, top, e;
    int32_t product[4];
    int64_t sum = 0;
    uint64_t magnitude;
    uint32_t sign, r;
    for (i = 0; i < 4; i++) {
        const PART* n = &b[i * step];
        const int both = a[i].e + n->e;
        product[i] = 0;
        if (a[i].f && n->f && both > 75) {
            product[i] = (int32_t)((multiply_rows(n->f, a[i].f, row[i]) + ROUND) >> 20);
            exponent[i] = both;
            greatest = product[i] && both > greatest ? both : greatest;
        }
    }
    for (i = 0; i < 4; i++) {
        if (product[i]) {
            const int shift = greatest - exponent[i];
            const int32_t p = shift < 32 ? product[i] >> shift : 0;
            sum += (int32_t)(a[i].bits ^ b[i * step].bits) < 0 ? -p : p;
        }
    }
    if (!sum) {
        return 0;
    }
    sign = sum < 0 ? SIGN : 0;
    magnitude = (uint64_t)(sum < 0 ? -sum : sum);
    top = top_bit(magnitude);
    e = top + greatest - PRODUCT_SCALE + 127;
    if (e < 1 && !dn) {
        top += 1 - e;       /* a denormal is rounded where it ends */
        return sign | (top < 85 ? round_mantissa(magnitude, &top, rz) : 0);
    }
    r = round_mantissa(magnitude, &top, rz);
    e = top + greatest - PRODUCT_SCALE + 127;
    if (e < 1) {
        return sign;
    }
    if (e >= 255) {
        return sign | (rz ? LARGEST_BITS : INFINITY_BITS);
    }
    return sign | (uint32_t)e << 23 | (r & 0x7FFFFF);
}

/* FVn is what is recoded */
static uint32_t fipr_plain(const uint32_t* fvm, const uint32_t* fvn, int rz, int dn) {
    PART a[4], b[4];
    uint32_t row[4][8];
    int i, finite = 1;
    for (i = 0; i < 4; i++) {
        finite &= take(&a[i], fvm[i], dn) & take(&b[i], fvn[i], dn);
        rows_of(row[i], a[i].f);
    }
    return finite ? sum_of(a, row, b, 1, rz, dn) : not_finite(fvm, fvn, dn);
}

/* and so is the matrix */
static void ftrv_plain(const uint32_t* xmtrx, const uint32_t* fv, uint32_t* out, int n, int rz, int dn) {
    PART a[4], b[16];
    uint32_t row[4][8];
    int i, finite = 1;
    for (i = 0; i < 16; i++) {
        finite &= take(&b[i], xmtrx[i], dn);
    }
    for (; n > 0; n--, fv += 4, out += 4) {
        int all = finite;
        for (i = 0; i < 4; i++) {
            all &= take(&a[i], fv[i], dn);
            rows_of(row[i], a[i].f);
        }
        for (i = 0; i < 4; i++) {
            if (all) {
                out[i] = sum_of(a, row, &b[i], 4, rz, dn);
            } else {
                const uint32_t m[4] = { a[0].bits, a[1].bits, a[2].bits, a[3].bits };
                const uint32_t v[4] = { b[i].bits, b[i + 4].bits, b[i + 8].bits, b[i + 12].bits };
                out[i] = fipr_plain(m, v, rz, dn);
            }
        }
    }
}

/* ---- The same sums as the game has the FPU, rounding to zero and with denormals as zeroes, for finite numbers ----
   What a multiplier's rows lose is under 2^20, so a product's register is the top of the whole product, or 1 less; and
   the result is 24 bits cut from the sum of up to four of them. So the sum is made of the whole products, and the rows
   are worked out only where that 1 could reach the result: one sum in SUMS_EXACT, by trial.
   By 1.0 and the other powers of two, which the game multiplies by all the time, the rows lose 0x10000 for each
   of the nine that is negative, less 0x10000 where rows 0 to 2 carry, more where rows 6 to 8 have the parity; that is
   more than the 0x80000 under the register only if all nine are negative, which is the recoded number ending in the
   eighteen bits 0x2AAAA or 0x2AAAB. */

/* more than the rows lose, which is at most a 1 at its place for each of the nine that is negative (0x15555), 0xFFFF for
   each of the eight under column 16, and the parity's 0x10000 */
#define LOST_MOST 0xA6000

/* the float of a sum's register */
static inline uint32_t packed(int32_t sum, int greatest) {
    const uint32_t sign = (uint32_t)sum & SIGN, magnitude = sum < 0 ? 0u - (uint32_t)sum : (uint32_t)sum;
    int up, e;
    if (!sum) {
        return 0;
    }
    up = __builtin_clz(magnitude);
    e = greatest + 31 - PRODUCT_SCALE + 127 - up;
    if (e < 1) {
        return sign;
    }
    if (e >= 255) {
        return sign | LARGEST_BITS;
    }
    return sign | (uint32_t)e << 23 | ((up >= 8 ? magnitude << (up - 8) : magnitude >> (8 - up)) & 0x7FFFFF);
}

/* about a product: the exponents' sum, which of the four it is, whether the rows could take 1 off it, and its sign */
#define ABOUT_EXPONENT 0x1FF
#define ABOUT_WHICH(about) ((about) >> 9 & 3)
#define ABOUT_UNSURE 0x40000000u

#define FIELD 0x7F800000u       /* a float's exponent */
#define BITS24(x) ((int32_t)((x) & 0x7FFFFF) | 0x800000)
#define POWER_OF_TWO 0x800000   /* such a number's 24 bits */
#define ALL_NEGATIVE(rec) (((rec) & 0x3FFFE) == 0x2AAAA)

/* 1: one of n floats is an infinity or a NaN */
static inline int not_numbers(const uint32_t* x, int n) {
    uint32_t any = 0;
    int i;
    for (i = 0; i < n; i++) {
        any |= (x[i] & FIELD) + 0x800000;
    }
    return (int)(any >> 31);
}

/* a sum that the rows may change, with them: whole is each product's register if they lost nothing */
static __attribute__((noinline)) uint32_t sum_exact(int32_t sum, int greatest, const int32_t* whole, const uint32_t* about,
                                                    int count, const uint32_t* a, const uint32_t* b, int step) {
    int k;
    for (k = 0; k < count; k++) {
        const int far = greatest - (int)(about[k] & ABOUT_EXPONENT), shift = far > 31 ? 31 : far, j = ABOUT_WHICH(about[k]);
        if ((about[k] & ABOUT_UNSURE) && (whole[k] - 1) >> shift != whole[k] >> shift &&
            (int32_t)((multiply(BITS24(b[j * step]), BITS24(a[j])) + ROUND) >> 20) != whole[k]) {
            sum += about[k] & SIGN ? 1 : -1;
        }
    }
    SUMS_EXACT;
    return packed(sum, greatest);
}

/* x * y's register if the rows lose nothing, y being what is recoded: 0 for nothing. e: the exponents' sum; unsure: the
   rows may take 1 off it */
static inline int32_t whole_of(uint32_t x, uint32_t y, int* e, int* unsure) {
    const int both = (int)(x >> 23 & 255) + (int)(y >> 23 & 255);
    *e = 0, *unsure = 0;
    if ((x & FIELD) && (y & FIELD) && both > 75) {
        const int32_t f = BITS24(x), rec = BITS24(y);
        const int64_t p = (int64_t)rec * f + ROUND;
        const int power = f == POWER_OF_TWO;
        *e = both;
        *unsure = !power && ((uint32_t)p & 0xFFFFF) < LOST_MOST && (rec & 0x3FFFF);
        return (int32_t)(p >> 20) - (power & ALL_NEGATIVE(rec));
    }
    return 0;
}

/* what it adds to a sum whose greatest exponents' sum is given, with the rows where they could show */
static inline int32_t part_of(uint32_t x, uint32_t y, int32_t whole, int e, int unsure, int greatest) {
    const int far = greatest - e, shift = far > 31 ? 31 : far;
    if (unsure && (whole - 1) >> shift != whole >> shift) {
        whole = (int32_t)((multiply(BITS24(y), BITS24(x)) + ROUND) >> 20);
    }
    return (int32_t)(x ^ y) < 0 ? -(whole >> shift) : whole >> shift;
}

/* x0 * y0 + x1 * y1 where the rows may change the sum */
static __attribute__((noinline, unused)) uint32_t two_exact(uint32_t x0, uint32_t y0, uint32_t x1, uint32_t y1) {
    int e0, e1, unsure0, unsure1, greatest;
    const int32_t whole0 = whole_of(x0, y0, &e0, &unsure0), whole1 = whole_of(x1, y1, &e1, &unsure1);
    greatest = e0 > e1 ? e0 : e1;
    SUMS_EXACT;
    return packed(part_of(x0, y0, whole0, e0, unsure0, greatest) + part_of(x1, y1, whole1, e1, unsure1, greatest), greatest);
}

/* the sum of the products of a's numbers some[0] to some[n - 1], which have the 24 bits fa and the exponents ea, the
   others being nothing, by b's, step apart, which are what is recoded */
static inline __attribute__((always_inline)) uint32_t sum_quick(const uint32_t* a, const int32_t* fa, const int* ea,
                                                                const int* some, int n, const uint32_t* b, int step) {
    int32_t whole[4], sum = 0;
    uint32_t about[4], below = 0, above = 0;
    int k, count = 0, greatest = 0;
    for (k = 0; k < n; k++) {
        const int j = some[k];
        const uint32_t y = b[j * step];
        const int both = ea[j] + (int)(y >> 23 & 255);
        if ((y & FIELD) && both > 75) {
            const int32_t rec = BITS24(y);
            const int64_t p = (int64_t)rec * fa[j] + ROUND;
            const int power = fa[j] == POWER_OF_TWO;
            whole[count] = (int32_t)(p >> 20) - (power & ALL_NEGATIVE(rec));
            about[count++] = (uint32_t)both | (uint32_t)j << 9 | ((a[j] ^ y) & SIGN) |
                             (!power && ((uint32_t)p & 0xFFFFF) < LOST_MOST && (rec & 0x3FFFF) ? ABOUT_UNSURE : 0);
            greatest = both > greatest ? both : greatest;
        }
    }
    for (k = 0; k < count; k++) {
        const int far = greatest - (int)(about[k] & ABOUT_EXPONENT), shift = far > 31 ? 31 : far;
        const int32_t p = whole[k] >> shift, minus = (int32_t)about[k] >> 31;
        sum += (p ^ minus) - minus;
        if ((about[k] & ABOUT_UNSURE) && (whole[k] - 1) >> shift != p) {
            below += 1 + (uint32_t)minus;
            above -= (uint32_t)minus;
        }
    }
    if (below | above) {
        /* the sum is one from sum - below to sum + above: the same float, if the bits under its 24 neither run out nor
           carry */
        const uint32_t magnitude = sum < 0 ? 0u - (uint32_t)sum : (uint32_t)sum;
        const int cut = sum ? 8 - __builtin_clz(magnitude) : 0;
        const uint32_t most = cut > 0 ? (1u << cut) - 1 : 0, under = magnitude & most;
        if (under < (sum < 0 ? above : below) || most - under < (sum < 0 ? below : above)) {
            return sum_exact(sum, greatest, whole, about, count, a, b, step);
        }
    }
    return packed(sum, greatest);
}

/* the numbers of a that aren't nothing: how many */
static inline int some_of(const uint32_t* a, int32_t* fa, int* ea, int* some) {
    int j, n = 0;
    for (j = 0; j < 4; j++) {
        fa[j] = BITS24(a[j]);
        ea[j] = (int)(a[j] >> 23 & 255);
        some[n] = j;
        n += ea[j] != 0;
    }
    return n;
}

#ifdef __ARM_NEON
#include <arm_neon.h>

/* the exponents' sums of a row y of the matrix and a number that has the exponent e: 0 where the product is nothing */
static inline __attribute__((always_inline)) int32x4_t both_of(uint32x4_t y, int32x4_t e) {
    const uint32x4_t field = vandq_u32(vshrq_n_u32(y, 23), vdupq_n_u32(255));
    const int32x4_t sum = vaddq_s32(vreinterpretq_s32_u32(field), e);
    return vandq_s32(sum, vreinterpretq_s32_u32(vandq_u32(vtstq_u32(field, field), vcgtq_s32(sum, vdupq_n_s32(75)))));
}

/* Four products side by side, of the matrix's row y by a number of a, which is the bits x and the 24 bits f, both being
   both_of them: each one's register if the rows lost nothing, whether the rows could take 1 off it, its sign; all
   nothing where the product is. power: f is a power of two, and the product a shift */
static inline __attribute__((always_inline)) void products(uint32x4_t y, uint32x4_t x, uint32x2_t f, int32x4_t both, int power,
                                                           int32x4_t* whole, uint32x4_t* unsure, int32x4_t* minus) {
    const uint32x4_t some = vtstq_u32(vreinterpretq_u32_s32(both), vreinterpretq_u32_s32(both));
    const uint32x4_t rec = vorrq_u32(vandq_u32(y, vdupq_n_u32(0x7FFFFF)), vdupq_n_u32(0x800000));
    uint32x4_t r;
    if (power) {
        /* less 1 where all the rows are negative */
        r = vaddq_u32(vshlq_n_u32(rec, 3), vceqq_u32(vandq_u32(y, vdupq_n_u32(0x3FFFE)), vdupq_n_u32(0x2AAAA)));
        *unsure = vdupq_n_u32(0);
    } else {
        const uint64x2_t p0 = vmlal_u32(vdupq_n_u64(ROUND), vget_low_u32(rec), f);
        const uint64x2_t p1 = vmlal_u32(vdupq_n_u64(ROUND), vget_high_u32(rec), f);
        /* the products' low words and their high ones */
        const uint32x4x2_t p = vuzpq_u32(vreinterpretq_u32_u64(p0), vreinterpretq_u32_u64(p1));
        r = vsliq_n_u32(vshrq_n_u32(p.val[0], 20), p.val[1], 12);
        *unsure = vandq_u32(vandq_u32(some, vcltq_u32(vshlq_n_u32(p.val[0], 12), vdupq_n_u32((uint32_t)LOST_MOST << 12))),
                            vtstq_u32(y, vdupq_n_u32(0x3FFFF)));
    }
    *whole = vreinterpretq_s32_u32(vandq_u32(r, some));
    *minus = vshrq_n_s32(vreinterpretq_s32_u32(veorq_u32(y, x)), 31);
}

/* Four sums side by side, each with what the rows may take off it (below) or add to it (above); greatest: the greatest
   of the exponents' sums */
typedef struct {
    int32x4_t sum, greatest;
    uint32x4_t below, above;
} SUMS;

/* a product of products() added to them */
static inline __attribute__((always_inline)) void sums_add(SUMS* s, int32x4_t whole, int32x4_t both, uint32x4_t unsure,
                                                           int32x4_t minus) {
    const int32x4_t shift = vmaxq_s32(vsubq_s32(both, s->greatest), vdupq_n_s32(-31));
    const int32x4_t p = vshlq_s32(whole, shift), less = vshlq_s32(vsubq_s32(whole, vdupq_n_s32(1)), shift);
    const uint32x4_t differs = vbicq_u32(unsure, vceqq_s32(less, p));
    s->sum = vaddq_s32(s->sum, vsubq_s32(veorq_s32(p, minus), minus));
    s->below = vsubq_u32(s->below, vbicq_u32(differs, vreinterpretq_u32_s32(minus)));
    s->above = vsubq_u32(s->above, vandq_u32(differs, vreinterpretq_u32_s32(minus)));
}

/* their floats. What comes back is all ones for a sum that the rows may change: that one is to be made again */
static inline __attribute__((always_inline)) uint32x4_t sums_packed(const SUMS* s, uint32_t* out) {
    const int32x4_t sum = s->sum;
    const uint32x4_t below = s->below, above = s->above;
    const uint32x4_t negative = vcltq_s32(sum, vdupq_n_s32(0)), magnitude = vreinterpretq_u32_s32(vabsq_s32(sum));
    const int32x4_t up = vreinterpretq_s32_u32(vclzq_u32(magnitude)), cut = vsubq_s32(vdupq_n_s32(8), up);
    const uint32x4_t most = vqsubq_u32(vshlq_u32(vdupq_n_u32(1), cut), vdupq_n_u32(1)), under = vandq_u32(magnitude, most);
    const uint32x4_t again = vorrq_u32(vcltq_u32(under, vbslq_u32(negative, above, below)),
                                       vcltq_u32(vsubq_u32(most, under), vbslq_u32(negative, below, above)));
    const int32x4_t e = vsubq_s32(vaddq_s32(s->greatest, vdupq_n_s32(31 - PRODUCT_SCALE + 127)), up);
    uint32x4_t r = vandq_u32(vshlq_u32(magnitude, vnegq_s32(cut)), vdupq_n_u32(0x7FFFFF));
    r = vorrq_u32(r, vshlq_n_u32(vreinterpretq_u32_s32(e), 23));
    r = vbslq_u32(vcgeq_s32(e, vdupq_n_s32(255)), vdupq_n_u32(LARGEST_BITS), r);
    r = vandq_u32(r, vcgtq_s32(e, vdupq_n_s32(0)));
    r = vorrq_u32(r, vandq_u32(vreinterpretq_u32_s32(sum), vdupq_n_u32(SIGN)));
    vst1q_u32(out, vandq_u32(r, vtstq_u32(magnitude, magnitude)));
    return again;
}

/* both_of a row and the number x, which is nothing if it has no exponent */
static inline __attribute__((always_inline)) int32x4_t both_by(uint32x4_t y, uint32_t x) {
    const int e = (int)(x >> 23 & 255);
    return both_of(y, vdupq_n_s32(e ? e : -1024));
}

/* the products of a row and the number x added to the sums */
static inline __attribute__((always_inline)) void sums_add_by(SUMS* s, uint32x4_t y, uint32_t x, int32x4_t both) {
    const int32_t f = BITS24(x);
    int32x4_t whole, minus;
    uint32x4_t unsure;
    if (!(x & FIELD)) {
        return;
    }
    if (f == POWER_OF_TWO) {
        products(y, vdupq_n_u32(x), vdup_n_u32((uint32_t)f), both, 1, &whole, &unsure, &minus);
    } else {
        products(y, vdupq_n_u32(x), vdup_n_u32((uint32_t)f), both, 0, &whole, &unsure, &minus);
    }
    sums_add(s, whole, both, unsure, minus);
}

/* The four sums of the vector a by the matrix's rows side by side, the same way as sum_quick: first the greatest of
   the exponents' sums, then product after product. What comes back: sums_packed's */
static inline __attribute__((always_inline)) uint32x4_t sums_four(const uint32_t* xmtrx, const uint32_t* a, uint32_t* out) {
    const uint32x4_t y0 = vld1q_u32(xmtrx), y1 = vld1q_u32(xmtrx + 4), y2 = vld1q_u32(xmtrx + 8), y3 = vld1q_u32(xmtrx + 12);
    const int32x4_t both0 = both_by(y0, a[0]), both1 = both_by(y1, a[1]), both2 = both_by(y2, a[2]), both3 = both_by(y3, a[3]);
    SUMS s = { vdupq_n_s32(0), vmaxq_s32(vmaxq_s32(both0, both1), vmaxq_s32(both2, both3)), vdupq_n_u32(0), vdupq_n_u32(0) };
    sums_add_by(&s, y0, a[0], both0);
    sums_add_by(&s, y1, a[1], both1);
    sums_add_by(&s, y2, a[2], both2);
    sums_add_by(&s, y3, a[3], both3);
    return sums_packed(&s, out);
}

/* The four sums of a vector that has numbers at two places only, x[0] and x[1], by the matrix's rows there, ya and yb */
static inline __attribute__((always_inline)) uint32x4_t sums_two(uint32x4_t ya, uint32x4_t yb, const uint32_t* x,
                                                                 uint32_t* out) {
    const int32x4_t both0 = both_by(ya, x[0]), both1 = both_by(yb, x[1]);
    SUMS s = { vdupq_n_s32(0), vmaxq_s32(both0, both1), vdupq_n_u32(0), vdupq_n_u32(0) };
    sums_add_by(&s, ya, x[0], both0);
    sums_add_by(&s, yb, x[1], both1);
    return sums_packed(&s, out);
}

/* all ones in a number of the four where a column of the matrix has an infinity or a NaN */
static inline __attribute__((always_inline)) uint32x4_t matrix_others(const uint32_t* xmtrx) {
    const uint32x4_t field = vdupq_n_u32(FIELD);
    /* the greatest exponent of a column is all ones if one is */
    const uint32x4_t most = vmaxq_u32(vmaxq_u32(vandq_u32(vld1q_u32(xmtrx), field), vandq_u32(vld1q_u32(xmtrx + 4), field)),
                                      vmaxq_u32(vandq_u32(vld1q_u32(xmtrx + 8), field), vandq_u32(vld1q_u32(xmtrx + 12), field)));
    return vceqq_u32(most, field);
}

/* the same in all four numbers of a half as wide, if any column has */
static inline __attribute__((always_inline)) uint16x4_t matrix_any(const uint32_t* xmtrx) {
    const uint16x4_t others = vmovn_u32(matrix_others(xmtrx)), two = vpmax_u16(others, others);
    return vpmax_u16(two, two);
}
#endif

/* 1: the matrix has no infinity and no NaN */
static inline int matrix_numbers(const uint32_t* xmtrx) {
#ifdef __ARM_NEON
    return !vget_lane_u64(vreinterpret_u64_u16(vmovn_u32(matrix_others(xmtrx))), 0);
#else
    return !not_numbers(xmtrx, 16);
#endif
}

uint32_t sh4fpu_fipr(const uint32_t* fvm, const uint32_t* fvn, int rz, int dn) {
    int32_t fa[4];
    int ea[4], some[4], n;
    if (COUNT(C_FIPR, 1)) {
        KEEP(C_FIPR, fvm, 4);
        KEEP(C_FIPR, fvn, 4);
    }
    if (!(rz && dn) || not_numbers(fvm, 4) || not_numbers(fvn, 4)) {
        return fipr_plain(fvm, fvn, rz, dn);
    }
    n = some_of(fvm, fa, ea, some);
    return sum_quick(fvm, fa, ea, some, n, fvn, 1);
}

#ifdef __ARM_NEON
/* the sums of the vector a, which has numbers only, by the matrix that are still to be made: bit 16 * i of again for the
   sum i. All four: the matrix may have an infinity or a NaN */
static __attribute__((noinline)) void ftrv_again(const uint32_t* xmtrx, const uint32_t* a, uint64_t again, uint32_t* out) {
    int32_t fa[4];
    int ea[4], some[4], count, i;
    if (again == 0x0001000100010001ull && !matrix_numbers(xmtrx)) {
        ftrv_plain(xmtrx, a, out, 1, 1, 1);
        return;
    }
    count = some_of(a, fa, ea, some);
    for (i = 0; again; i++, again >>= 16) {
        if (again & 1) {
            out[i] = sum_quick(a, fa, ea, some, count, xmtrx + i, 4);
        }
    }
}

static void ftrv(const uint32_t* xmtrx, const uint32_t* fv, uint32_t* out, int n, int rz, int dn) {
    /* the sums first, as if the matrix had numbers only; then one look at all that may be wrong with them */
    const uint16x4_t any = matrix_any(xmtrx);
    if (!(rz && dn)) {
        ftrv_plain(xmtrx, fv, out, n, rz, dn);
        return;
    }
    for (; n > 0; n--, fv += 4, out += 4) {
        const uint32_t a[4] = { fv[0], fv[1], fv[2], fv[3] };
        uint64_t again;
        if (not_numbers(a, 4)) {
            ftrv_plain(xmtrx, a, out, 1, rz, dn);
            continue;
        }
        again = vget_lane_u64(vreinterpret_u64_u16(vorr_u16(vmovn_u32(sums_four(xmtrx, a, out)), any)), 0);
        if (again) {
            ftrv_again(xmtrx, a, again & 0x0001000100010001ull, out);
        }
    }
}
#else
static void ftrv(const uint32_t* xmtrx, const uint32_t* fv, uint32_t* out, int n, int rz, int dn) {
    int i;
    if (!(rz && dn) || !matrix_numbers(xmtrx)) {
        ftrv_plain(xmtrx, fv, out, n, rz, dn);
        return;
    }
    for (; n > 0; n--, fv += 4, out += 4) {
        const uint32_t a[4] = { fv[0], fv[1], fv[2], fv[3] };
        int32_t fa[4];
        int ea[4], some[4], count;
        if (not_numbers(a, 4)) {
            ftrv_plain(xmtrx, a, out, 1, rz, dn);
            continue;
        }
        count = some_of(a, fa, ea, some);
        for (i = 0; i < 4; i++) {
            out[i] = sum_quick(a, fa, ea, some, count, xmtrx + i, 4);
        }
    }
}
#endif

void sh4fpu_ftrv(const uint32_t* xmtrx, const uint32_t* fv, uint32_t* out, int n, int rz, int dn) {
    if (COUNT(C_FTRV, 4 * n)) {         /* a record for each vector */
        int i;
        for (i = 0; i < n; i++) {
            KEEP(C_FTRV, xmtrx, 16);
            KEEP(C_FTRV, fv + 4 * i, 4);
        }
    }
    ftrv(xmtrx, fv, out, n, rz, dn);
}

/* the two vectors that have x[0] and x[2] at ka, x[1] and x[3] at kb */
static inline void two_vectors(uint32_t* fv, int ka, int kb, const uint32_t* x) {
    int i;
    for (i = 0; i < 8; i++) {
        fv[i] = 0;
    }
    fv[ka] = x[0], fv[kb] = x[1], fv[4 + ka] = x[2], fv[4 + kb] = x[3];
}

void sh4fpu_ftrv_two(const uint32_t* xmtrx, int ka, int kb, const uint32_t* x, uint32_t* out, int rz, int dn) {
    uint32_t fv[8];
    if (COUNT(C_FTRV, 8)) {
        two_vectors(fv, ka, kb, x);
        KEEP(C_FTRV, xmtrx, 16);
        KEEP(C_FTRV, fv, 4);
        KEEP(C_FTRV, xmtrx, 16);
        KEEP(C_FTRV, fv + 4, 4);
    }
#ifdef __ARM_NEON
    if (rz && dn) {
        /* the sums first, as if all were numbers; then one look at all that may be wrong with them */
        const uint32x4_t field = vdupq_n_u32(FIELD);
        const uint16x4_t others = vmovn_u32(vorrq_u32(matrix_others(xmtrx), vceqq_u32(vandq_u32(vld1q_u32(x), field), field)));
        const uint16x4_t two = vpmax_u16(others, others);
        const uint32x4_t ya = vld1q_u32(xmtrx + 4 * ka), yb = vld1q_u32(xmtrx + 4 * kb);
        const uint16x4_t first = vmovn_u32(sums_two(ya, yb, x, out)), second = vmovn_u32(sums_two(ya, yb, x + 2, out + 4));
        /* a byte a sum, all of them ones if the matrix or the vectors have an infinity or a NaN */
        const uint64_t again = vget_lane_u64(vreinterpret_u64_u8(vorr_u8(vmovn_u16(vcombine_u16(first, second)),
                                                         vreinterpret_u8_u16(vpmax_u16(two, two)))), 0);
        if (!again) {
            return;
        }
        if (~again) {
            int i;
            for (i = 0; i < 8; i++) {
                if (again >> 8 * i & 1) {
                    out[i] = two_exact(x[i >> 2 << 1], xmtrx[4 * ka + (i & 3)], x[(i >> 2 << 1) + 1], xmtrx[4 * kb + (i & 3)]);
                }
            }
            return;
        }
        /* an infinity or a NaN, or every sum to be made again: the way for all */
    }
#endif
    two_vectors(fv, ka, kb, x);
    ftrv(xmtrx, fv, out, 2, rz, dn);
}

uint32_t sh4fpu_fsrra(uint32_t x, int rz, int dn) {
    const uint32_t mantissa = x & 0x7FFFFF;
    const int exponent = x >> 23 & 255;
    int parity, k, node, top;
    int32_t dx, sq;
    int64_t t1, t2, t3;
    uint64_t value;
    uint32_t r;
    if (COUNT(C_FSRRA, 1)) {
        KEEP(C_FSRRA, &x, 1);
    }
    if (exponent == 255) {
        return mantissa || x & SIGN ? QNAN : 0;
    }
    if (!exponent) {
        if (!mantissa || dn) {
            return (x & SIGN) | INFINITY_BITS;
        }
        return x & SIGN ? QNAN : x;         /* an FPU error, without a result */
    }
    if (x & SIGN) {
        return QNAN;
    }
    parity = (exponent - 127) & 1;          /* x = 1.m * 2^parity * 4^k */
    k = (exponent - 127 - parity) / 2;
    node = (int)((mantissa + (1 << 18)) >> 19);
    dx = ((int32_t)mantissa - (node << 19)) * 16;
    node += parity ? 17 : 0;
    sq = latch(dx, dx);
    t1 = align((int32_t)fsrra_rom[node].rec1, dx, 26 - fsrra_rom[node].e1);
    t2 = align(fsrra_rom[node].c2 << 9, sq, 29);
    t3 = align(dx, latch(fsrra_rom[node].c3 << 8, sq), 27);
    value = (uint64_t)((int64_t)fsrra_rom[node].c0 - t1 + t2 - t3);
    top = value >> 26 & 1 ? 26 : 25;
    r = round_mantissa(value, &top, rz);
    return (uint32_t)(top - 26 - k + 127) << 23 | (r & 0x7FFFFF);
}

int32_t sh4fpu_fsca(uint32_t angle) {
    const int node = (int)((angle + 512) >> 10 & 63), swap = node >> 4 & 1;
    const int m = swap ? 16 - (node & 15) : node & 15;
    const int32_t dx = ((int32_t)((angle + 512) & 1023) - 512) * 8192;
    int64_t t1 = align((int32_t)fsca_rom[16 - m].l, dx, 23 + fsca_rom[16 - m].e);
    int64_t t2 = align((int32_t)fsca_rom[m].l, latch(dx, latch(FSCA_KC, dx)), 27 + fsca_rom[m].e);
    int64_t t3 = align(fsca_rom[16 - m].q << 5, latch(latch(dx, dx), dx), 26);
    int64_t value = (int64_t)fsca_rom[m].c0 + (swap ? t3 - t1 : t1 - t3) - t2;
    return (int32_t)(node >> 5 ? -value : value);
}

uint32_t sh4fpu_fsca_round(int32_t value, int rz) {
    uint32_t magnitude = value < 0 ? 0u - (uint32_t)value : (uint32_t)value, r;
    int top;
    if (!value) {
        return 0;
    }
    top = top_bit(magnitude);
    r = round_mantissa(magnitude, &top, rz);
    return (value < 0 ? SIGN : 0) | (uint32_t)(127 - 26 + top) << 23 | (r & 0x7FFFFF);
}
