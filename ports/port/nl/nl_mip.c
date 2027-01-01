/*
 * nl_mip.c  See nl_mip.h. Texels are in the chip's twiddled order, in which a texel of the next level is made of four that
 * follow each other
 */

#include <stdlib.h>
#include <string.h>
#ifdef __ARM_NEON
#include <arm_neon.h>
#endif

#include "naomi_host.h"
#include "nl_mip.h"
#include "nl_param.h"
#include "rd.h"

#define MOST 1024               /* a side */
#define BOOK 2048               /* a code book's bytes: 256 words of 2 by 2 texels */

int nl_mip_on(void) {
    static int on = -1;
    if (on < 0) {
        const char* e = getenv("DOA2_MIPS");
        const char* v = e != NULL ? e : config_get("mipmaps");
        on = v == NULL ? nl_send == NL_SEND_CORE : strcmp(v, "on") == 0 || strcmp(v, "sharp") == 0 || atoi(v) != 0;
    }
    return on;
}

int nl_mip_stage(int stage) {
    static const uint8_t heavy[] = { 1, 2, 9, 12, 20 }; /* the core's drawing over a refresh in a fight there */
    static int way = -1;
    size_t i;
    if (way < 0) {
        const char *e = getenv("DOA2_STAGE_TEXTURES"), *v = e != NULL ? e : config_get("stage_textures");
        way = v == NULL ? nl_send == NL_SEND_CORE : strcmp(v, "smaller") == 0 ? 1 : strcmp(v, "all") == 0 ? 2 : 0;
    }
    for (i = 0; way == 1 && i < sizeof heavy; i++) {
        if (heavy[i] == stage) {
            return 1;
        }
    }
    return way == 2;
}

int nl_mip_can(int format, int width, int height) {
    return nl_mip_on() && width == height && width >= 16 && width <= MOST && (width & (width - 1)) == 0 && format <= RD_ARGB4444;
}

/* a colour's parts, 0 to 63 each: red, green, blue, alpha */
typedef struct {
    uint8_t c[4];
} PARTS;

static PARTS parts(int format, uint16_t t) {
    PARTS p;
    if (format == RD_RGB565) {
        p = (PARTS){ { (uint8_t)(t >> 11 << 1), (uint8_t)(t >> 5 & 63), (uint8_t)((t & 31) << 1), 63 } };
    } else if (format == RD_ARGB1555) {
        p = (PARTS){ { (uint8_t)((t >> 10 & 31) << 1), (uint8_t)((t >> 5 & 31) << 1), (uint8_t)((t & 31) << 1), t >> 15 ? 63 : 0 } };
    } else {
        p = (PARTS){ { (uint8_t)((t >> 8 & 15) << 2), (uint8_t)((t >> 4 & 15) << 2), (uint8_t)((t & 15) << 2),
                       (uint8_t)((t >> 12) * 21 / 5) } };
    }
    return p;
}

/* four texels as one: what can't be seen gives no colour */
static uint16_t mean(int format, const uint16_t* t) {
    int r = 0, g = 0, b = 0, a = 0, i, n = 4;
    if (t[0] == t[1] && t[0] == t[2] && t[0] == t[3]) {
        return t[0];
    }
    if (format == RD_RGB565) {
        for (i = 0; i < 4; i++) {
            r += t[i] >> 11, g += t[i] >> 5 & 63, b += t[i] & 31;
        }
        return (uint16_t)((r + 2) >> 2 << 11 | (g + 2) >> 2 << 5 | (b + 2) >> 2);
    }
    if (format == RD_ARGB1555) {
        for (i = 0; i < 4; i++) {
            if (t[i] >> 15) {
                r += t[i] >> 10 & 31, g += t[i] >> 5 & 31, b += t[i] & 31, a++;
            }
        }
        if (a == 0) {
            return (uint16_t)(t[0] & 0x7FFF);
        }
        n = a;
        return (uint16_t)((a >= 2) << 15 | (r + n / 2) / n << 10 | (g + n / 2) / n << 5 | (b + n / 2) / n);
    }
    for (i = 0; i < 4; i++) {
        int w = t[i] >> 12;
        r += (t[i] >> 8 & 15) * w, g += (t[i] >> 4 & 15) * w, b += (t[i] & 15) * w, a += w;
    }
    if (a == 0) {
        return (uint16_t)(t[0] & 0x0FFF);
    }
    return (uint16_t)((a + 2) >> 2 << 12 | (r + a / 2) / a << 8 | (g + a / 2) / a << 4 | (b + a / 2) / a);
}

/* where a level of N by N begins, the smaller ones first: a VQ texture's words after one, as the chip reads them */
static uint32_t offset(uint32_t n) {
    uint32_t t = 1, s;
    for (s = 1; s < n; s <<= 1) {
        t += s * s;
    }
    return t;
}

/* the same in texels: the chip has three before the first. A file has one, and Kamui loads it a word further on */
#define LOADED 2
static uint32_t plain_offset(uint32_t n) {
    return LOADED + offset(n);
}

static uint8_t made[(1 + MOST * MOST * 4 / 3 + 16) * 2];

/* the texture being made: a piece at a time (nl_mip_step) */
#define PIECE 64                /* texels */
static struct {
    int vq, format;
    int n, at;                  /* the level's side, the texel that comes next */
} job;

static int plain_step(void) {
    uint16_t* o = (uint16_t*)made;
    const uint16_t* from = o + plain_offset((uint32_t)job.n * 2);
    uint16_t* to = o + plain_offset((uint32_t)job.n);
    int i;
    for (i = 0; i < PIECE && job.at < job.n * job.n; i++, job.at++) {
        to[job.at] = mean(job.format, from + 4 * job.at);
    }
    if (job.at == job.n * job.n) {
        job.n /= 2, job.at = 0;
    }
    return job.n == 0;
}

/* ---- VQ: a smaller level is made of the words the texture has ---- */

static uint8_t words[256][16];  /* four texels' parts, in the order of their sums: */
static int sums[256];
static uint8_t numbers[256];

static int sum_of(const uint8_t* p) {
    int k, n = 0;
    for (k = 0; k < 16; k++) {
        n += p[k];
    }
    return n;
}

/* the squares of P's differences from four words, added up for each */
static void apart(const uint8_t* p, const uint8_t (*w)[16], int32_t d[4]) {
#ifdef __ARM_NEON
    uint8x16_t a = vld1q_u8(p);
    uint32x4_t s[4];
    int i;
    for (i = 0; i < 4; i++) {
        uint8x16_t e = vabdq_u8(a, vld1q_u8(w[i]));
        uint16x8_t q = vmull_u8(vget_low_u8(e), vget_low_u8(e));        /* two of 63 * 63 at most: no overflow */
        s[i] = vpaddlq_u16(vmlal_u8(q, vget_high_u8(e), vget_high_u8(e)));
    }
    {
        uint32x2_t x = vpadd_u32(vget_low_u32(s[0]), vget_high_u32(s[0])), y = vpadd_u32(vget_low_u32(s[1]), vget_high_u32(s[1]));
        uint32x2_t z = vpadd_u32(vget_low_u32(s[2]), vget_high_u32(s[2])), t = vpadd_u32(vget_low_u32(s[3]), vget_high_u32(s[3]));
        vst1q_s32(d, vreinterpretq_s32_u32(vcombine_u32(vpadd_u32(x, y), vpadd_u32(z, t))));
    }
#else
    int i, k;
    for (i = 0; i < 4; i++) {
        d[i] = 0;
        for (k = 0; k < 16; k++) {
            int e = p[k] - w[i][k];
            d[i] += e * e;
        }
    }
#endif
}

/* words FROM on, up to TO, in among those before */
static void order_words(int format, const uint16_t* book, int from, int to) {
    uint8_t p[16];
    int i, k;
    for (i = from; i < to; i++) {
        int n;
        for (k = 0; k < 4; k++) {
            PARTS q = parts(format, book[4 * i + k]);
            memcpy(p + 4 * k, q.c, 4);
        }
        n = sum_of(p);
        for (k = i; k > 0 && sums[k - 1] > n; k--) {
            sums[k] = sums[k - 1], numbers[k] = numbers[k - 1];
            memcpy(words[k], words[k - 1], 16);
        }
        sums[k] = n, numbers[k] = (uint8_t)i;
        memcpy(words[k], p, 16);
    }
}

/* the word with the least squares of its 16 differences, the first of those alike: four at a time from the nearest sums
   outwards, as those squares are never less than the square of the sums' difference over 16 */
static int nearest(const uint8_t* p) {
    int n = sum_of(p), lo = 0, hi = 64, best = 0, least = 1 << 26;
    while (lo < hi) {
        int m = (lo + hi) / 2;
        if (sums[4 * m + 3] < n) {
            lo = m + 1;
        } else {
            hi = m;
        }
    }
    lo--;
    while (lo >= 0 || hi < 64) {
        int below = lo >= 0 ? n - sums[4 * lo + 3] : 1 << 14, above = hi < 64 ? sums[4 * hi] - n : 1 << 14, at, i, gap;
        int32_t d[4];
        gap = below < above ? below : above;
        at = 4 * (below < above ? lo-- : hi++);
        if (gap > 0 && gap * gap > least * 16) {
            break;
        }
        apart(p, &words[at], d);
        for (i = 0; i < 4; i++) {
            if (d[i] < least || (d[i] == least && at + i < best)) {
                least = d[i], best = at + i;
            }
        }
    }
    return numbers[best];
}

/* the words found last, by their four texels */
#define FOUND 4096
static struct {
    uint16_t t[4];
    int16_t word;               /* -1: none */
} found[FOUND];

static uint8_t word_of(int format, const uint16_t* t) {
    uint32_t h = ((t[0] | (uint32_t)t[1] << 16) * 2654435761u ^ (t[2] | (uint32_t)t[3] << 16) * 2246822519u) >> 20;
    uint8_t p[16];
    int i;
    if (found[h].word >= 0 && memcmp(found[h].t, t, 8) == 0) {
        return (uint8_t)found[h].word;
    }
    for (i = 0; i < 4; i++) {
        PARTS q = parts(format, t[i]);
        memcpy(p + 4 * i, q.c, 4);
    }
    memcpy(found[h].t, t, 8);
    found[h].word = (int16_t)nearest(p);
    return (uint8_t)found[h].word;
}

static uint16_t level[MOST * MOST / 4];     /* the level before: job.n by job.n texels */
static uint16_t of[256];                    /* a word as one texel */
static int nwords, nlevel;                  /* how many of them are ready, and of the first level's texels */

static int coded_step(void) {
    const uint16_t* book = (const uint16_t*)made;
    uint8_t *index = made + BOOK, *to;
    int n = job.n, i;
    if (nwords < 256) {
        order_words(job.format, book, nwords, nwords + 32);
        for (i = 0; i < 32; i++, nwords++) {
            of[nwords] = mean(job.format, book + 4 * nwords);
        }
        return 0;
    }
    if (nlevel < n * n) {
        const uint8_t* from = index + offset((uint32_t)n);
        for (i = 0; i < 4 * PIECE && nlevel < n * n; i++, nlevel++) {
            level[nlevel] = of[from[nlevel]];
        }
        return 0;
    }
    if (n == 1) {
        uint16_t one[4] = { level[0], level[0], level[0], level[0] };
        index[0] = word_of(job.format, one);
        return 1;
    }
    to = index + offset((uint32_t)n / 2);
    for (i = 0; i < PIECE / 4 && job.at < n * n / 4; i++, job.at++) {
        to[job.at] = word_of(job.format, level + 4 * job.at);
        level[job.at] = mean(job.format, level + 4 * job.at);
    }
    if (job.at == n * n / 4) {
        job.n /= 2, job.at = 0, nlevel = job.n * job.n;
    }
    return 0;
}

uint32_t nl_mip_begin(int vq, int format, int width, uint8_t** book, uint8_t** texels) {
    job.vq = vq, job.format = format, job.n = width / 2, job.at = 0;
    nwords = nlevel = 0;
    *book = made;
    if (vq) {
        memset(found, 0xFF, sizeof found);
        *texels = made + BOOK + offset((uint32_t)width / 2);        /* words: as offset has it for texels */
        return BOOK + offset((uint32_t)width);
    }
    memset(made, 0, 2 * plain_offset(1));
    *texels = made + 2 * plain_offset((uint32_t)width);
    return 2 * plain_offset((uint32_t)width * 2);
}

int nl_mip_step(void) {
    return job.vq ? coded_step() : plain_step();
}

const uint8_t* nl_mip_make(int vq, int format, int width, const uint8_t* data) {
    uint8_t *book, *texels;
    nl_mip_begin(vq, format, width, &book, &texels);
    if (vq) {
        memcpy(book, data, BOOK);
        memcpy(texels, data + BOOK, (size_t)width * width / 4);
    } else {
        memcpy(texels, data, (size_t)width * width * 2);
    }
    while (!nl_mip_step()) {
    }
    return vq ? made : made + 2 * LOADED;
}
