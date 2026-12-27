/*
 * aica.c  The AICA, the NAOMI's and the Dreamcast's sound chip: 64 channels, the DSP, the timers and the interrupts.
 * Written from its register map and the SCSP's documented behaviour; it runs 16 samples at a time.
 */

#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__ARM_FEATURE_SAT) || defined(__ARM_FEATURE_DSP)
#include <arm_acle.h>
#ifdef __ARM_NEON
#include <arm_neon.h>
#endif
#endif

#include "naomi_host.h"
#include "aica.h"
#include "aica_dsp.h"
#include "arm7.h"
#include "prof.h"
#include "snd_drv.h"

#ifdef CVS2_PROF
static int game_side;               /* aica_run_cpu: the game's thread runs the CPU, the sound's waiting */
#define IO_COUNT() do { if (!game_side) PROF_COUNT(PZ_SND_IO, 1); } while (0)
#else
#define IO_COUNT() ((void)0)
#endif
#ifdef AICA_PERF
void (*aica_perf)(int at);
int aica_perf_path;                 /* how the channel before AICA_PERF_CHANNEL was made */
#define PERF(at) do { if (aica_perf) aica_perf(at); } while (0)
#define PERF_PATH(k) (aica_perf_path = (k))
unsigned aica_perf_lazy[AICA_LAZY_COUNTS];
void (*aica_perf_store)(uint32_t addr, uint32_t from, uint32_t size);
unsigned long aica_perf_src[AICA_SRC_COUNTS];
static uint8_t perf_looped[64];
unsigned long aica_perf_kept[AICA_KEPT_COUNTS];
#define PERF_COUNT(k) (aica_perf_lazy[k]++)
#define PERF_KEPT(k, n) (aica_perf_kept[k] += (n))
#else
#define PERF_COUNT(k) ((void)0)
#define PERF_KEPT(k, n) ((void)0)
#define PERF(at) ((void)0)
#define PERF_PATH(k) ((void)0)
#endif

#define CHUNK 256                   /* the most samples mixed at once */
#define CPU_CYCLES_PER_SAMPLE 64    /* 2.8224 MHz: the ARM7's 45 MHz with the sound RAM's waits */
static int cpu_cycles = CPU_CYCLES_PER_SAMPLE;

static uint8_t* ram;
uint8_t* aica_ram;
uint32_t aica_ram_mask;

static uint8_t reg[0x8000];         /* as written; 0x800000-0x807FFF to the sound CPU */
static int cpu_reset = 1;
static int cpu_debt;                /* cycles the CPU ran past its share */
static int dsp_on = 1, filter_on = 1;
static int chunk = 16;              /* CVS2_SNDCHUNK: the samples mixed at once, the registers as they are */
static int half;                    /* CVS2_SNDHALF: the plain chunks' samples made at half the rate, each held */

static inline uint32_t reg16(uint32_t off) {
    return (uint32_t)reg[off] | (uint32_t)reg[off + 1] << 8;
}

/* ---- tables ---- */

/* the envelope rates' times, in ms, from silence to full (attack) and full to silence (the rest) */
static const float attack_ms[64] = {
    0, 0, 8100, 6900, 6000, 4800, 4000, 3400, 3000, 2400, 2000, 1700, 1500, 1200, 1000, 860, 760, 600, 500, 430,
    380, 300, 250, 220, 190, 150, 130, 110, 95, 76, 63, 55, 47, 38, 31, 27, 24, 19, 15, 13, 12, 9.4f, 7.9f, 6.8f,
    6.0f, 4.7f, 3.8f, 3.4f, 3.0f, 2.4f, 2.0f, 1.8f, 1.6f, 1.3f, 1.1f, 0.93f, 0.85f, 0.65f, 0.53f, 0.44f, 0.40f,
    0.35f, 0, 0,
};
static const float decay_ms[64] = {
    0, 0, 118200, 101300, 88600, 70900, 59100, 50700, 44300, 35500, 29600, 25300, 22200, 17700, 14800, 12700,
    11100, 8900, 7400, 6300, 5500, 4400, 3700, 3200, 2800, 2200, 1800, 1600, 1400, 1100, 920, 790, 690, 550, 460,
    390, 340, 270, 230, 200, 170, 140, 110, 98, 85, 68, 57, 49, 43, 34, 28, 25, 22, 18, 14, 12, 11, 8.5f, 7.1f,
    6.1f, 5.4f, 4.3f, 3.6f, 3.1f,
};
/* the LFO's frequencies, Hz */
static const float lfo_hz[32] = {
    0.17f, 0.19f, 0.23f, 0.27f, 0.34f, 0.39f, 0.45f, 0.55f, 0.68f, 0.78f, 0.92f, 1.10f, 1.39f, 1.60f, 1.87f, 2.27f,
    2.87f, 3.31f, 3.92f, 4.79f, 6.15f, 7.18f, 8.60f, 10.8f, 14.4f, 17.2f, 21.5f, 28.7f, 43.1f, 57.4f, 86.1f, 172.3f,
};
static const float plfo_cents[8] = { 0, 3.378f, 6.755f, 13.51f, 27.02f, 54.04f, 108.1f, 216.2f };
static const float alfo_db[8] = { 0, 0.4f, 0.8f, 1.5f, 3, 6, 12, 24 };

static uint32_t attack_step[64], decay_step[64];    /* envelope units (0x3FF full) << 16, a sample */
static uint32_t lfo_step[32];                       /* the phase (256 a period) << 16, a sample */
static int32_t att_gain[1024];                      /* 2^(-a/64), Q15: an attenuation of a/1024 of 96 dB */
static int32_t level_gain[16];                      /* a send level: 0 off, then 3 dB steps to 15 = 0 dB */
static int32_t pan_gain[16];                        /* the side a pan turns down: 3 dB a step, 15 off */
static int32_t plfo_tab[8][256];                    /* pitch: Q16 factors */
static int32_t alfo_tab[8][256];                    /* attenuation units */

static const int adpcm_scale[8] = { 230, 230, 230, 230, 307, 409, 512, 614 };

static int tables_made;

static void make_tables(void) {
    int i, j;
    for (i = 0; i < 64; i++) {
        attack_step[i] = attack_ms[i] > 0 ? (uint32_t)(1024.0 * 65536 / (attack_ms[i] * 44.1) + 0.5) : i < 2 ? 0 : 1024u << 16;
        decay_step[i] = decay_ms[i] > 0 ? (uint32_t)(1024.0 * 65536 / (decay_ms[i] * 44.1) + 0.5) : 0;
    }
    for (i = 0; i < 32; i++) {
        lfo_step[i] = (uint32_t)(lfo_hz[i] * 256.0 * 65536 / AICA_RATE + 0.5);
    }
    for (i = 0; i < 1024; i++) {
        att_gain[i] = (int32_t)(32768.0 * pow(2.0, -i / 64.0) + 0.5);
    }
    for (i = 0; i < 16; i++) {
        level_gain[i] = i == 0 ? 0 : (int32_t)(32768.0 * pow(2.0, -(15 - i) / 2.0) + 0.5);
        pan_gain[i] = i == 15 ? 0 : (int32_t)(32768.0 * pow(2.0, -i / 2.0) + 0.5);
    }
    for (i = 0; i < 8; i++) {
        for (j = 0; j < 256; j++) {
            double w = (j - 128) / 128.0;
            plfo_tab[i][j] = (int32_t)(65536.0 * pow(2.0, plfo_cents[i] * w / 1200.0) + 0.5);
            alfo_tab[i][j] = (int32_t)(alfo_db[i] * (j / 255.0) / (96.0 / 1024) + 0.5);
        }
    }
}

/* ---- the channels ---- */

enum { EG_ATTACK, EG_DECAY1, EG_DECAY2, EG_RELEASE };

typedef struct {
    uint32_t pos;           /* the sample s0 is, from SA */
    uint32_t frac;          /* between s0 and s1, 16 bits */
    int32_t s0, s1;
    int32_t ad_prev, ad_step;       /* the ADPCM decoder after s1 */
    int32_t ad_loop_prev, ad_loop_step;
    int32_t eg;             /* attenuation << 16, 0 loudest */
    int32_t flv;            /* the filter's cutoff << 16 */
    int32_t y1, y2;
    uint32_t lfo;           /* phase << 16 */
    uint32_t noise;
    uint8_t ad_loop_saved;
    uint8_t eg_state;
    uint8_t feg_state;
    uint8_t lp;             /* passed the loop end since read */
} CHANNEL;                  /* two cache lines */

static _Alignas(32) CHANNEL ch[64];
static uint8_t ch_on[64];           /* sounding: keyed on, or releasing */
static int lazy;                    /* aica_set_lazy */
static int ep_at;
static uint16_t ep_done[64];
/* the lowest and the highest start of the sounding channels' samples, as watched; a channel keyed on outside them */
static uint32_t ep_sa[2] = { ~0u, 0 };
static int ep_rewatch;
static int dsp_last;                /* the DSP's steps up to the last that does something */
static int dsp_mem;                 /* its program reads or writes the RAM: 1 its ring, 2 as a table as well */

#define CR(c, r) reg16((uint32_t)(c) * 0x80 + (r))

static int oct_of(int c) {
    int oct = (CR(c, 0x18) >> 11) & 15;
    return oct >= 8 ? oct - 16 : oct;
}

/* an envelope rate as the channel's key scaling makes it, from its registers 0x14 and 0x18 */
static int rate_of(uint32_t r14, uint32_t r18, int r) {
    int krs = (r14 >> 10) & 15, oct = (r18 >> 11) & 15, rate;
    if (r == 0) {
        return 0;
    }
    rate = 2 * r;
    if (krs != 15) {
        rate += (oct >= 8 ? oct - 16 : oct) + 2 * krs + ((r18 >> 9) & 1);
    }
    return rate < 0 ? 0 : rate > 63 ? 63 : rate;
}

static int eff_rate(int c, int r) {
    return rate_of(CR(c, 0x14), CR(c, 0x18), r);
}

/* the source of a channel's samples, read once a chunk */
typedef struct {
    const uint8_t* ram;
    uint32_t mask, sa, lsa, lea;
    int loop;
} SOURCE;

/* the sample at index i, when it comes after the one before (as the ADPCM decoder needs) */
static inline int32_t source_at(const SOURCE* src, int pcms, CHANNEL* v, uint32_t i, int looped) {
    int n;
    int32_t d, s;
    if (pcms == 0) {
        uint32_t a = (src->sa + i * 2) & src->mask & ~1u;
        return (int16_t)(src->ram[a] | src->ram[a + 1] << 8);
    }
    if (pcms == 1) {
        return (int8_t)src->ram[(src->sa + i) & src->mask] << 8;
    }
    if (i == src->lsa) {
        if (looped && pcms == 2 && v->ad_loop_saved) {
            v->ad_prev = v->ad_loop_prev;
            v->ad_step = v->ad_loop_step;
        } else if (!v->ad_loop_saved) {
            v->ad_loop_prev = v->ad_prev;
            v->ad_loop_step = v->ad_step;
            v->ad_loop_saved = 1;
        }
    }
    n = src->ram[(src->sa + (i >> 1)) & src->mask] >> ((i & 1) * 4) & 15;
    d = v->ad_step * ((n & 7) * 2 + 1) >> 3;
    d = d > 32767 ? 32767 : d;
    s = n & 8 ? v->ad_prev - d : v->ad_prev + d;
    s = s > 32767 ? 32767 : s < -32768 ? -32768 : s;
    v->ad_prev = s;
    v->ad_step = v->ad_step * adpcm_scale[n & 7] >> 8;
    v->ad_step = v->ad_step < 127 ? 127 : v->ad_step > 24576 ? 24576 : v->ad_step;
    return s;
}

static void source_of(int c, SOURCE* src) {
    src->ram = ram;
    src->mask = aica_ram_mask;
    src->sa = (CR(c, 0x00) & 0x7F) << 16 | CR(c, 0x04);
    src->lsa = CR(c, 0x08);
    src->lea = CR(c, 0x0C);
    src->loop = CR(c, 0x00) & 0x200;
}

static int32_t sample_at(int c, uint32_t i, int looped) {
    SOURCE src;
    source_of(c, &src);
    return source_at(&src, (CR(c, 0x00) >> 7) & 3, &ch[c], i, looped);
}

/* the sample after i, and whether the channel goes on: a loop goes back to LSA, else it ends at LEA */
static int next_index(int c, uint32_t i, uint32_t* next, int* looped) {
    uint32_t lea = CR(c, 0x0C);
    *looped = 0;
    if (i + 1 >= lea) {
        if (!(CR(c, 0x00) & 0x200)) {
            return 0;
        }
        *next = CR(c, 0x08);
        *looped = 1;
        return 1;
    }
    *next = i + 1;
    return 1;
}

/* a channel that has ended: its KYONB goes too, so the next KYONEX does not start it again. It reads back as
   released, silent and at address 0, which is how the driver tells that a slot is free again */
static void channel_stop(int c) {
    ch_on[c] = 0;
    ch[c].pos = 0;
    ch[c].frac = 0;
    ch[c].eg_state = ch[c].feg_state = EG_RELEASE;
    ch[c].eg = 0x3FF << 16;
    reg[c * 0x80 + 1] &= (uint8_t)~0x40;
}

static void key_on(int c) {
    CHANNEL* h = &ch[c];
    uint32_t nx;
    int looped;
    if (ch_on[c] && h->eg_state != EG_RELEASE) {
        return;
    }
    memset(h, 0, sizeof *h);
    ch_on[c] = 1;
    ep_done[c] = (uint16_t)ep_at;
    {
        uint32_t sa = (CR(c, 0x00) & 0x7F) << 16 | CR(c, 0x04);
        ep_rewatch |= sa < ep_sa[0] || sa > ep_sa[1];
    }
#ifdef AICA_PERF
    perf_looped[c] = 0;
#endif
    h->ad_step = 127;
    h->eg_state = EG_ATTACK;
    h->eg = 0x3FF << 16;
    if (eff_rate(c, CR(c, 0x10) & 31) >= 62) {
        h->eg = 0;
    }
    h->feg_state = EG_ATTACK;
    h->flv = (int32_t)(CR(c, 0x2C) & 0x1FFF) << 16;
    h->s0 = sample_at(c, 0, 0);
    h->s1 = next_index(c, 0, &nx, &looped) ? sample_at(c, nx, looped) : 0;
}

static void key_off(int c) {
    if (ch_on[c]) {
        ch[c].eg_state = EG_RELEASE;
        ch[c].feg_state = EG_RELEASE;
    }
}

static void key_execute(void) {
    int c;
    for (c = 0; c < 64; c++) {
        if (CR(c, 0x00) & 0x4000) {
            key_on(c);
        } else {
            key_off(c);
        }
    }
}

/* one sample's envelope: the attenuation (0 to 0x3FF), or -1 when the channel has gone quiet */
static int eg_step(int c, CHANNEL* h) {
    uint32_t r1 = CR(c, 0x10), r2 = CR(c, 0x14);
    switch (h->eg_state) {
    case EG_ATTACK:
        h->eg -= (int32_t)attack_step[eff_rate(c, r1 & 31)];
        if (h->eg <= 0) {
            h->eg = 0;
            if (!(r2 & 0x4000)) {
                h->eg_state = EG_DECAY1;
            }
        }
        break;
    case EG_DECAY1:
        h->eg += (int32_t)decay_step[eff_rate(c, (r1 >> 6) & 31)];
        if (h->eg >= (int32_t)(((r2 >> 5) & 31) << 5) << 16) {
            h->eg_state = EG_DECAY2;
        }
        break;
    case EG_DECAY2:
        h->eg += (int32_t)decay_step[eff_rate(c, (r1 >> 11) & 31)];
        break;
    default:
        h->eg += (int32_t)decay_step[eff_rate(c, r2 & 31)];
        break;
    }
    if (h->eg >= 0x3FF << 16) {
        h->eg = 0x3FF << 16;
        if (h->eg_state == EG_RELEASE) {
            return -1;
        }
    }
    return h->eg >> 16;
}

/* the filter's envelope: FLV0 to FLV1 (FAR), to FLV2 (FD1R), to FLV3 (FD2R); FLV4 on release (FRR) */
static void feg_step(int c, CHANNEL* h, int n) {
    static const int target_reg[4] = { 0x30, 0x34, 0x38, 0x3C };
    int rate, step;
    int32_t target = (int32_t)(CR(c, target_reg[h->feg_state]) & 0x1FFF) << 16;
    switch (h->feg_state) {
    case EG_ATTACK: rate = (CR(c, 0x40) >> 8) & 31; break;
    case EG_DECAY1: rate = CR(c, 0x40) & 31; break;
    case EG_DECAY2: rate = (CR(c, 0x44) >> 8) & 31; break;
    default: rate = CR(c, 0x44) & 31; break;
    }
    step = (int)(decay_step[eff_rate(c, rate)] * 8) * n;   /* 0x1FFF full, against the envelope's 0x3FF */
    if (h->flv < target) {
        h->flv = h->flv + step >= target ? target : h->flv + step;
    } else if (h->flv > target) {
        h->flv = h->flv - step <= target ? target : h->flv - step;
    }
    if (h->flv == target && h->feg_state < EG_DECAY2) {
        h->feg_state++;
    }
}

/* ---- the mix of one chunk ---- */

static int32_t mix_l[CHUNK], mix_r[CHUNK];
/* the DSP's inputs, 20 bits: each input's samples in a row; then 16 rows for its translated program's outputs */
static int32_t lane[32][CHUNK];
_Static_assert(CHUNK == DSP_SPAN, "the rows are the translator's");
static int lanes;                   /* the inputs sent to since they were last cleared, a bit each */
static int32_t sends[CHUNK];        /* all the inputs' sum, 16 bits, for the reverb in the DSP's place */
static int mix_at;                  /* where in them the samples being made start */
static int sends_on, sent;          /* sends is wanted; something was sent in this chunk */
static int mixs_on = 1;             /* mixs is wanted: the DSP runs (or CVS2_MIXFAST=0) */
static int mix_fast = 1;            /* CVS2_MIXFAST: no work the output doesn't use */

/* the LFO's waves, 0 to 255: saw, square, triangle, noise */
static int lfo_wave(int ws, int ph, uint32_t noise) {
    switch (ws) {
    case 0: return ph;
    case 1: return ph < 128 ? 255 : 0;
    case 2: return ph < 128 ? ph * 2 : 511 - ph * 2;
    default: return (int)(noise >> 24);
    }
}

/* the envelope's change a sample in a state */
static int32_t eg_rate(int c, int state) {
    uint32_t r1 = CR(c, 0x10), r2 = CR(c, 0x14);
    switch (state) {
    case EG_ATTACK: return -(int32_t)attack_step[eff_rate(c, r1 & 31)];
    case EG_DECAY1: return (int32_t)decay_step[eff_rate(c, (r1 >> 6) & 31)];
    case EG_DECAY2: return (int32_t)decay_step[eff_rate(c, (r1 >> 11) & 31)];
    default: return (int32_t)decay_step[eff_rate(c, r2 & 31)];
    }
}

static inline int32_t clamp16(int32_t v) {
#ifdef __ARM_FEATURE_SAT
    return __ssat(v, 16);
#else
    return v > 32767 ? 32767 : v < -32768 ? -32768 : v;
#endif
}

/* the chunk's samples, before the envelope: source_at's work with the source and the decoder in locals; flat,
   from a source that doesn't wrap at the end of the RAM */
static inline __attribute__((always_inline)) void quick_samples(const SOURCE* src, int pcms, int flat, int halved,
                                                                CHANNEL* v, int32_t* smp, int n, uint32_t step) {
    const uint8_t* ram = flat ? src->ram + src->sa : src->ram;
    uint32_t mask = flat ? ~0u : src->mask, sa = flat ? 0 : src->sa, lsa = src->lsa, lea = src->lea;
    uint32_t frac = v->frac, pos = v->pos;
    int32_t s0 = v->s0, s1 = v->s1, prev = v->ad_prev, ad = v->ad_step;
    int loop = src->loop, i;
    if (halved) {
        step *= 2;
    }
    for (i = 0; i < n; i += 1 + halved) {
        smp[i] = s0 + ((s1 - s0) * (int32_t)(frac >> 1) >> 15);
        frac += step;
        while (frac >= 0x10000) {
            uint32_t at;
            int k, looped = 0;
            int32_t d;
            frac -= 0x10000;
            pos++;
            if (pos >= lea) {
                pos = lsa;
                v->lp = 1;
            }
            s0 = s1;
            at = pos + 1;
            if (at >= lea) {
                if (!loop) {
                    s1 = 0;
                    continue;
                }
                at = lsa;
                looped = 1;
            }
            if (pcms == 0) {
                uint32_t a = (sa + at * 2) & mask & ~1u;
                s1 = (int16_t)(ram[a] | ram[a + 1] << 8);
                continue;
            }
            if (pcms == 1) {
                s1 = (int8_t)ram[(sa + at) & mask] << 8;
                continue;
            }
            if (at == lsa) {
                if (looped && pcms == 2 && v->ad_loop_saved) {
                    prev = v->ad_loop_prev;
                    ad = v->ad_loop_step;
                } else if (!v->ad_loop_saved) {
                    v->ad_loop_prev = prev;
                    v->ad_loop_step = ad;
                    v->ad_loop_saved = 1;
                }
            }
            k = ram[(sa + (at >> 1)) & mask] >> ((at & 1) * 4) & 15;
            d = ad * ((k & 7) * 2 + 1) >> 3;
#ifdef __ARM_FEATURE_SAT
            d = __usat(d, 15);
#else
            d = d > 32767 ? 32767 : d;
#endif
            prev = clamp16(k & 8 ? prev - d : prev + d);
            s1 = prev;
            ad = ad * adpcm_scale[k & 7] >> 8;
            ad = ad < 127 ? 127 : ad > 24576 ? 24576 : ad;
        }
    }
    v->frac = frac;
    v->pos = pos;
    v->s0 = s0;
    v->s1 = s1;
    v->ad_prev = prev;
    v->ad_step = ad;
}

/* each kind its own copy, apart from the rest of the mix, so its state stays in registers */
#define QUICK(name, pcms, flat, halved)                                                                  \
    static __attribute__((noinline)) void name(const SOURCE* src, CHANNEL* v, int32_t* smp, int n,       \
                                               uint32_t step) {                                         \
        quick_samples(src, pcms, flat, halved, v, smp, n, step);                                         \
    }
QUICK(quick_pcm16, 0, 0, 0)
QUICK(quick_pcm8, 1, 0, 0)
QUICK(quick_adpcm, 2, 0, 0)
QUICK(quick_adpcm_long, 3, 0, 0)
QUICK(flat_pcm16, 0, 1, 0)
QUICK(flat_pcm8, 1, 1, 0)
QUICK(flat_adpcm, 2, 1, 0)
QUICK(flat_adpcm_long, 3, 1, 0)
QUICK(half_pcm16, 0, 0, 1)
QUICK(half_pcm8, 1, 0, 1)
QUICK(half_adpcm, 2, 0, 1)
QUICK(half_adpcm_long, 3, 0, 1)
QUICK(half_flat_pcm16, 0, 1, 1)
QUICK(half_flat_pcm8, 1, 1, 1)
QUICK(half_flat_adpcm, 2, 1, 1)
QUICK(half_flat_adpcm_long, 3, 1, 1)

/* a chunk that reaches no loop end or start: its source samples, s0 and s1 then one a step on, apart from the
   mix; quick_samples without the checks that can't pass */
static inline __attribute__((always_inline)) void plain_source(const SOURCE* src, int pcms, int flat, CHANNEL* v,
                                                               int32_t* buf, uint32_t m) {
    const uint8_t* ram = flat ? src->ram + src->sa : src->ram;
    uint32_t mask = flat ? ~0u : src->mask, sa = flat ? 0 : src->sa;
    uint32_t at = v->pos + 2, end = at + m;
    int32_t prev = v->ad_prev, ad = v->ad_step;
    buf[0] = v->s0;
    buf[1] = v->s1;
    buf += 2;
#ifdef __ARM_NEON
    /* PCM that doesn't wrap in the RAM, eight samples at a time */
    if (flat && pcms < 2) {
        for (; end - at >= 8; at += 8, buf += 8) {
            int16x8_t s = pcms == 0 ? vreinterpretq_s16_u8(vld1q_u8(ram + at * 2)) :
                                      vshll_n_s8(vreinterpret_s8_u8(vld1_u8(ram + at)), 8);
            vst1q_s32(buf, vmovl_s16(vget_low_s16(s)));
            vst1q_s32(buf + 4, vmovl_s16(vget_high_s16(s)));
        }
    }
#endif
    for (; at != end; at++) {
        if (pcms == 0) {
            uint32_t a = (sa + at * 2) & mask & ~1u;
            *buf++ = (int16_t)(ram[a] | ram[a + 1] << 8);
        } else if (pcms == 1) {
            *buf++ = (int8_t)ram[(sa + at) & mask] << 8;
        } else {
            int k = ram[(sa + (at >> 1)) & mask] >> ((at & 1) * 4) & 15;
            int32_t d = ad * ((k & 7) * 2 + 1) >> 3;
#ifdef __ARM_FEATURE_SAT
            d = __usat(d, 15);
#else
            d = d > 32767 ? 32767 : d;
#endif
            prev = clamp16(k & 8 ? prev - d : prev + d);
            *buf++ = prev;
            ad = ad * adpcm_scale[k & 7] >> 8;
            ad = ad < 127 ? 127 : ad > 24576 ? 24576 : ad;
        }
    }
    v->ad_prev = prev;
    v->ad_step = ad;
}

/* CVS2_MIXSIMD: plain_source's ADPCM a byte at a time, its two samples in turn: the same samples */
static inline int32_t adpcm_next(int k, int32_t* prev, int32_t* ad) {
    int32_t d = *ad * ((k & 7) * 2 + 1) >> 3;
#ifdef __ARM_FEATURE_SAT
    d = __usat(d, 15);
#else
    d = d > 32767 ? 32767 : d;
#endif
    *prev = clamp16(k & 8 ? *prev - d : *prev + d);
    *ad = *ad * adpcm_scale[k & 7] >> 8;
    *ad = *ad < 127 ? 127 : *ad > 24576 ? 24576 : *ad;
    return *prev;
}

static inline __attribute__((always_inline)) void pair_adpcm(const SOURCE* src, int flat, CHANNEL* v, int32_t* buf,
                                                             uint32_t m) {
    const uint8_t* ram = flat ? src->ram + src->sa : src->ram;
    uint32_t mask = flat ? ~0u : src->mask, sa = flat ? 0 : src->sa;
    uint32_t at = v->pos + 2, end = at + m;
    int32_t prev = v->ad_prev, ad = v->ad_step;
    buf[0] = v->s0;
    buf[1] = v->s1;
    buf += 2;
    if (at != end && (at & 1)) {
        *buf++ = adpcm_next(ram[(sa + (at >> 1)) & mask] >> 4, &prev, &ad);
        at++;
    }
    for (; end - at >= 2; at += 2) {
        int b = ram[(sa + (at >> 1)) & mask];
        *buf++ = adpcm_next(b & 15, &prev, &ad);
        *buf++ = adpcm_next(b >> 4, &prev, &ad);
    }
    if (at != end) {
        *buf++ = adpcm_next(ram[(sa + (at >> 1)) & mask] & 15, &prev, &ad);
    }
    v->ad_prev = prev;
    v->ad_step = ad;
}

static __attribute__((noinline)) void pair_adpcm_wrap(const SOURCE* src, CHANNEL* v, int32_t* buf, uint32_t m) {
    pair_adpcm(src, 0, v, buf, m);
}

/* ---- ADPCM kept decoded (aica_set_lazy's 16) ----
   A sample's ADPCM is decoded the first time it sounds and kept, with the decoder's step before each sample and the
   RAM's bytes it was made from. A channel whose decoder stands as the kept one stood there, over bytes that are still
   the same, takes its samples from there. Nothing else is relied on, so no store into the RAM has to be seen, and
   what is kept is no part of a state */
#define KEPT_SLOTS 1024
#define KEPT_PROBES 8
#ifndef KEPT_WORDS
#define KEPT_WORDS (4u << 20)       /* 8 MB; when full, all of it is let go */
#endif
#define KEPT_GAP 4096               /* the most samples decoded only to get on */

typedef struct {
    uint32_t key;                   /* the sample's start in the RAM, and 1; 0 for none */
    uint32_t base, cap;             /* room for the samples base to cap */
    uint32_t from, have;            /* held: from `from`, up to have */
    int32_t prev;                   /* the decoder's sample before `from` */
    int16_t* dec;                   /* sample i at [i - base] */
    uint16_t* step;                 /* the decoder's step before sample i at [i - base]; also the one at `have` */
    uint8_t* bytes;                 /* the RAM's byte of sample i at [(i >> 1) - (base >> 1)] */
} KEPT;

static KEPT kept[KEPT_SLOTS];
static uint16_t kept_mem[KEPT_WORDS];
static uint32_t kept_used;

static void kept_clear(void) {
    memset(kept, 0, sizeof kept);
    kept_used = 0;
    PERF_KEPT(AICA_KEPT_CLEARS, 1);
#ifdef AICA_PERF
    aica_perf_kept[AICA_KEPT_WORDS] = 0;
#endif
}

static KEPT* kept_slot(uint32_t key) {
    uint32_t h = key * 2654435761u >> 22, i;
    for (i = 0; i < KEPT_PROBES; i++) {
        KEPT* e = &kept[(h + i) & (KEPT_SLOTS - 1)];
        if (e->key == key || e->key == 0) {
            return e;
        }
    }
    return NULL;
}

/* room for the samples from..cap, what is held from there carried over; 0 when there is none */
static int kept_room(KEPT* e, uint32_t from, uint32_t cap) {
    uint32_t n = cap - from, words = n + (n + 1) + (n / 2 + 3) / 2;
    int16_t* dec = (int16_t*)&kept_mem[kept_used];
    uint16_t* step = &kept_mem[kept_used + n];
    uint8_t* bytes = (uint8_t*)&kept_mem[kept_used + n + n + 1];
    if (words > KEPT_WORDS - kept_used) {
        return 0;
    }
    kept_used += words;
    PERF_KEPT(AICA_KEPT_WORDS, words);
    if (e->have > e->from) {
        memcpy(dec, e->dec + (e->from - e->base), (e->have - e->from) * sizeof *dec);
        memcpy(step, e->step + (e->from - e->base), (e->have - e->from + 1) * sizeof *step);
        memcpy(bytes, e->bytes + (e->from >> 1) - (e->base >> 1), ((e->have - 1) >> 1) - (e->from >> 1) + 1);
    }
    e->dec = dec;
    e->step = step;
    e->bytes = bytes;
    e->base = from;
    e->cap = cap;
    return 1;
}

/* e holds nothing, and from sample `at` on what a channel's decoder makes there; 0 when there is no room */
static int kept_begin(KEPT* e, uint32_t key, uint32_t at, uint32_t cap, const CHANNEL* v) {
    e->from = e->have = at;
    if (e->key != key || at < e->base || cap > e->cap) {
        if (!kept_room(e, at, cap)) {
            return 0;
        }
        e->key = key;
    }
    e->prev = v->ad_prev;
    e->step[at - e->base] = (uint16_t)v->ad_step;
    PERF_KEPT(AICA_KEPT_ANEW, 1);
    return 1;
}

/* decoded on from what is held, up to sample `to`, and into buf if there is one */
static inline __attribute__((always_inline)) void kept_more(KEPT* e, const uint8_t* ram, uint32_t to, int32_t* buf) {
    uint32_t i = e->have, base = e->base, half = e->base >> 1;
    int32_t prev = i == e->from ? e->prev : e->dec[i - 1 - base], ad = e->step[i - base];
    PERF_KEPT(AICA_KEPT_MADE, to - i);
    for (; i < to; i++) {
        int b = ram[i >> 1];
        int32_t s = adpcm_next(i & 1 ? b >> 4 : b & 15, &prev, &ad);
        if (buf != NULL) {
            *buf++ = s;
        }
        e->dec[i - base] = (int16_t)s;
        e->step[i + 1 - base] = (uint16_t)ad;
        e->bytes[(i >> 1) - half] = (uint8_t)b;
    }
    e->have = to;
}

static __attribute__((noinline)) void kept_fill(KEPT* e, const uint8_t* ram, uint32_t to) {
    kept_more(e, ram, to, NULL);
}

/* pair_adpcm's m samples from what is kept, or decoded and kept; 0 when neither can be */
static int kept_span(const SOURCE* src, CHANNEL* v, int32_t* buf, uint32_t m) {
    const uint8_t* ram = src->ram + src->sa;
    uint32_t key = src->sa + 1, at = v->pos + 2, k = 0, i;
    int anew;
    KEPT* e;
    if (m == 0 || at + m > src->lea) {
        return 0;
    }
    if ((e = kept_slot(key)) == NULL) {
        kept_clear();
        e = kept_slot(key);
    }
    anew = e->key != key || at < e->from;
    if (!anew && at + m > e->cap) {     /* the sample is longer than it was */
        anew = !kept_room(e, e->from, src->lea);
    }
    if (!anew && at > e->have) {
        /* another way than this took a channel on from where this ends: what lies between is decoded as well */
        if (at - e->have > KEPT_GAP) {
            PERF_KEPT(AICA_KEPT_NOT, m);
            return 0;
        }
        if ((e->have & 1) && e->have > e->from && ram[e->have >> 1] != e->bytes[(e->have >> 1) - (e->base >> 1)]) {
            anew = 1;
        } else {
            kept_fill(e, ram, at);
        }
    }
    if (!anew) {
        if (v->ad_step != e->step[at - e->base] ||
            v->ad_prev != (at == e->from ? e->prev : e->dec[at - 1 - e->base])) {
            /* the channel's decoder stands otherwise: it came here another way, unless the RAM has changed under
               what is held */
            if (e->have != e->from && memcmp(ram + (e->from >> 1), e->bytes + (e->from >> 1) - (e->base >> 1),
                                             ((e->have - 1) >> 1) - (e->from >> 1) + 1) == 0) {
                PERF_KEPT(AICA_KEPT_NOT, m);
                return 0;
            }
            anew = 1;
        } else {
            /* the bytes of those taken, and the byte whose other half comes next */
            k = e->have - at < m ? e->have - at : m;
            if (k != 0 || ((at & 1) && at > e->from)) {
                uint32_t b0 = at >> 1, b1 = (at + k - (k != 0)) >> 1;
                if (memcmp(ram + b0, e->bytes + b0 - (e->base >> 1), b1 - b0 + 1) != 0) {
                    k = 0;
                    anew = 1;           /* the RAM has changed */
                }
            }
        }
    }
    if (anew && !kept_begin(e, key, at, src->lea, v)) {
        kept_clear();
        e = kept_slot(key);
        if (!kept_begin(e, key, at, src->lea, v)) {
            PERF_KEPT(AICA_KEPT_NOT, m);
            return 0;
        }
    }
    buf[0] = v->s0;
    buf[1] = v->s1;
    buf += 2;
    {
        const int16_t* dec = e->dec + (at - e->base);
        i = 0;
#ifdef __ARM_NEON
        for (; i + 8 <= k; i += 8) {
            int16x8_t s = vld1q_s16(dec + i);
            vst1q_s32(buf + i, vmovl_s16(vget_low_s16(s)));
            vst1q_s32(buf + i + 4, vmovl_s16(vget_high_s16(s)));
        }
#endif
        for (; i < k; i++) {
            buf[i] = dec[i];
        }
    }
    PERF_KEPT(AICA_KEPT_TAKEN, k);
    if (k < m) {
        kept_more(e, ram, at + m, buf + k);
    }
    v->ad_prev = e->dec[at + m - 1 - e->base];
    v->ad_step = e->step[at + m - e->base];
    return 1;
}

static __attribute__((noinline)) void pair_adpcm_flat(const SOURCE* src, CHANNEL* v, int32_t* buf, uint32_t m) {
    if ((lazy & 16) && kept_span(src, v, buf, m)) {
        return;
    }
    pair_adpcm(src, 1, v, buf, m);
}

#define PLAIN(name, pcms, flat)                                                                          \
    static __attribute__((noinline)) void name(const SOURCE* src, CHANNEL* v, int32_t* buf, uint32_t m) { \
        plain_source(src, pcms, flat, v, buf, m);                                                        \
    }
PLAIN(plain_pcm16, 0, 0)
PLAIN(plain_pcm8, 1, 0)
PLAIN(plain_adpcm, 2, 0)
PLAIN(flat_plain_pcm16, 0, 1)
PLAIN(flat_plain_pcm8, 1, 1)
PLAIN(flat_plain_adpcm, 2, 1)

/* the plain chunk's samples from its source samples, at frac (16 bits) a step on, mixed at one gain or each its own */
static inline __attribute__((always_inline)) void plain_mix(const int32_t* buf, uint32_t frac, uint32_t step, int n,
                                                            int32_t g, const uint16_t* gain, int32_t gl, int32_t gr) {
    int32_t *const ml = mix_l + mix_at, *const mr = mix_r + mix_at;
    int i;
    for (i = 0; i < n; i++, frac += step) {
        const int32_t* b = &buf[frac >> 16];
        int32_t s = b[0] + ((b[1] - b[0]) * (int32_t)((frac & 0xFFFF) >> 1) >> 15);
        s = s * (gain ? (int32_t)gain[i] : g) >> 15;
        ml[i] += s * gl >> 15;
        mr[i] += s * gr >> 15;
    }
}

static __attribute__((noinline)) void plain_one(const int32_t* buf, uint32_t frac, uint32_t step, int n, int32_t g,
                                                int32_t gl, int32_t gr) {
    plain_mix(buf, frac, step, n, g, NULL, gl, gr);
}

static __attribute__((noinline)) void plain_each(const int32_t* buf, uint32_t frac, uint32_t step, int n,
                                                 const uint16_t* gain, int32_t gl, int32_t gr) {
    plain_mix(buf, frac, step, n, 0, gain, gl, gr);
}

/* CVS2_MIXSIMD=1: the plain chunk's two gains made one before the mix, and its math in ARMv6's 32x16 multiplies:
   close to the exact mix, not the same; these give the same results where there are no such instructions */
static int mix_simd;

static inline int32_t mul_wb(int32_t a, int32_t b) {
#ifdef __ARM_FEATURE_DSP
    int32_t r;
    __asm__("smulwb %0, %1, %2" : "=r"(r) : "r"(a), "r"(b));
    return r;
#else
    return (int32_t)(((int64_t)a * (int16_t)b) >> 16);
#endif
}

static inline int32_t mul_wt(int32_t a, int32_t b) {
#ifdef __ARM_FEATURE_DSP
    int32_t r;
    __asm__("smulwt %0, %1, %2" : "=r"(r) : "r"(a), "r"(b));
    return r;
#else
    return (int32_t)(((int64_t)a * (int16_t)(b >> 16)) >> 16);
#endif
}

static inline int32_t mla_wb(int32_t a, int32_t b, int32_t acc) {
#ifdef __ARM_FEATURE_DSP
    return __smlawb(a, b, acc);
#else
    return acc + mul_wb(a, b);
#endif
}

/* the source sample at frac, doubled: b[0] + (b[1] - b[0]) * f / 32768 as plain_mix has it */
static inline int32_t simd_at(const int32_t* buf, uint32_t frac) {
    const int32_t* b = &buf[frac >> 16];
    return mla_wb((b[1] - b[0]) * 2, (int32_t)((frac & 0xFFFF) >> 1), b[0]) * 2;
}

static __attribute__((noinline)) void simd_one(const int32_t* buf, uint32_t frac, uint32_t step, int n, int32_t g,
                                               int32_t gl, int32_t gr) {
    int32_t *const ml = mix_l + mix_at, *const mr = mix_r + mix_at;
    int32_t l = g * gl >> 15, r = g * gr >> 15, i;
    uint32_t lr;
    l = l > 32767 ? 32767 : l;
    r = r > 32767 ? 32767 : r;
    lr = ((uint32_t)l & 0xFFFF) | (uint32_t)r << 16;
    for (i = 0; i < n; i++, frac += step) {
        int32_t s = simd_at(buf, frac);
        ml[i] += mul_wb(s, (int32_t)lr);
        mr[i] += mul_wt(s, (int32_t)lr);
    }
}

/* the same with each sample's own gain (an envelope moving) */
static __attribute__((noinline)) void simd_each(const int32_t* buf, uint32_t frac, uint32_t step, int n,
                                                const uint16_t* gain, int32_t gl, int32_t gr) {
    int32_t *const ml = mix_l + mix_at, *const mr = mix_r + mix_at;
    uint32_t lr;
    int i;
    gl = gl > 32767 ? 32767 : gl;
    gr = gr > 32767 ? 32767 : gr;
    lr = ((uint32_t)gl & 0xFFFF) | (uint32_t)gr << 16;
    for (i = 0; i < n; i++, frac += step) {
        int32_t g = gain[i] > 32767 ? 32767 : gain[i];
        int32_t s = mul_wb(simd_at(buf, frac), g) * 2;
        ml[i] += mul_wb(s, (int32_t)lr);
        mr[i] += mul_wt(s, (int32_t)lr);
    }
}

/* CVS2_MIXSIMD=2: plain_one's own math in the 32x16 multiplies, so the same results: a gain of 0x8000 (one) is
   left out, the others are below it and fit the multiply's 16 bits */
static inline __attribute__((always_inline)) void exact_mix(const int32_t* buf, uint32_t frac, uint32_t step, int n,
                                                            int32_t g, int32_t gl, int32_t gr, int one_g,
                                                            int one_l, int one_r) {
    int32_t *const ml = mix_l + mix_at, *const mr = mix_r + mix_at;
    uint32_t lr = (one_l ? 0 : (uint32_t)gl & 0xFFFF) | (one_r ? 0 : (uint32_t)gr << 16);
    int i;
    for (i = 0; i < n; i++, frac += step) {
        int32_t s = simd_at(buf, frac), t = one_g ? s >> 1 : mul_wb(s, g);
        ml[i] += one_l ? t : mul_wb(t * 2, (int32_t)lr);
        mr[i] += one_r ? t : mul_wt(t * 2, (int32_t)lr);
    }
}

#define EXACT(k)                                                                                               static __attribute__((noinline)) void exact_##k(const int32_t* buf, uint32_t frac, uint32_t step, int n,                                                     int32_t g, int32_t gl, int32_t gr) {                           exact_mix(buf, frac, step, n, g, gl, gr, (k) & 1, (k) >> 1 & 1, (k) >> 2);                           }
EXACT(0)
EXACT(1)
EXACT(2)
EXACT(3)
EXACT(4)
EXACT(5)
EXACT(6)
EXACT(7)

static void (*const exact_kind[8])(const int32_t*, uint32_t, uint32_t, int, int32_t, int32_t, int32_t) = {
    exact_0, exact_1, exact_2, exact_3, exact_4, exact_5, exact_6, exact_7,
};

/* the exact_ copy for these gains, or NULL if one is past 0x8000 */
static int exact_one(const int32_t* buf, uint32_t frac, uint32_t step, int n, int32_t g, int32_t gl, int32_t gr) {
    if ((uint32_t)g > 0x8000 || (uint32_t)gl > 0x8000 || (uint32_t)gr > 0x8000) {
        return 0;
    }
    exact_kind[(g == 0x8000) | (gl == 0x8000) << 1 | (gr == 0x8000) << 2](buf, frac, step, n, g, gl, gr);
    return 1;
}

#define PLAIN_STEP 0x20000          /* the plain path's most source samples a sample */
static int32_t plain_buf[CHUNK * (PLAIN_STEP >> 16) + 2];

/* what a channel's registers say, made again after one of them is written */
typedef struct {
    SOURCE src;
    uint32_t step;
    int32_t gl, gr, gs, tl, qf, d1;
    int32_t eg_add[4];              /* the envelope's change a sample in each state */
    uint32_t r1c;
    uint8_t pcms, voff, lpoff, isel, plfos, alfos, plfows, alfows, hold;
    uint8_t flat;                   /* the source can't wrap at the end of the RAM */
} PARAMS;

static PARAMS par[64];
static uint8_t par_ok[64];

static const PARAMS* params(int c) {
    PARAMS* p = &par[c];
    uint32_t r18, r20, r24, r28, r2;
    int oct, disdl, dipan, i;
    uint32_t base;
    if (par_ok[c]) {
        return p;
    }
    r18 = CR(c, 0x18);
    r20 = CR(c, 0x20);
    r24 = CR(c, 0x24);
    r28 = CR(c, 0x28);
    r2 = CR(c, 0x14);
    p->r1c = CR(c, 0x1C);
    oct = oct_of(c);
    base = 0x400 | (r18 & 0x3FF);
    p->step = oct + 6 >= 0 ? base << (oct + 6) : base >> -(oct + 6);
    disdl = (r24 >> 8) & 15;
    dipan = r24 & 31;
    p->gl = p->gr = level_gain[disdl];
    if (dipan & 0x10) {
        p->gr = p->gr * pan_gain[dipan & 15] >> 15;
    } else {
        p->gl = p->gl * pan_gain[dipan & 15] >> 15;
    }
    p->gs = level_gain[(r20 >> 4) & 15];
    p->isel = r20 & 15;
    p->tl = (int32_t)((r28 >> 8) & 0xFF) << 2;
    p->voff = (r28 & 0x40) != 0;
    p->lpoff = (r28 & 0x20) != 0;
    p->qf = (int32_t)(r28 & 31) * 1024 / 32 * 7 / 8;    /* resonance, Q12 */
    p->plfos = (p->r1c >> 5) & 7;
    p->alfos = p->r1c & 7;
    p->plfows = (p->r1c >> 8) & 3;
    p->alfows = (p->r1c >> 3) & 3;
    p->pcms = (CR(c, 0x00) >> 7) & 3;
    p->hold = (r2 & 0x4000) != 0;
    p->d1 = (int32_t)(((r2 >> 5) & 31) << 5) << 16;
    for (i = 0; i < 4; i++) {
        p->eg_add[i] = eg_rate(c, i);
    }
    source_of(c, &p->src);
    {
        uint32_t last = p->src.lsa > p->src.lea ? p->src.lsa : p->src.lea;     /* no index read is past it */
        uint32_t end = p->pcms == 0 ? last * 2 + 1 : p->pcms == 1 ? last : last >> 1;
        p->flat = !(p->src.sa & 1) && p->src.sa + end <= p->src.mask;
    }
    par_ok[c] = 1;
    return p;
}

/* a chunk's samples after the envelope, sent on to the DSP's input, and to the reverb in its place */
static void send_chunk(const int32_t* smp, int n, const PARAMS* p) {
    int32_t gs = p->gs;
    int i;
    if (mixs_on) {
        int32_t* const ln = lane[p->isel] + mix_at;
        lanes |= 1 << p->isel;
        for (i = 0; i < n; i++) {
            ln[i] += (smp[i] * gs >> 15) << 4;
        }
    }
    if (sends_on) {
        int32_t* const sd = sends + mix_at;
        for (i = 0; i < n; i++) {
            sd[i] += smp[i] * gs >> 15;
        }
    }
}

/* n samples a step apart in buf from frac on, each between its two: plain_mix's, four at a time with NEON */
static void span_lerp(const int32_t* buf, uint32_t frac, uint32_t step, int n, int32_t* smp) {
    int i = 0;
#ifdef __ARM_NEON
    const uint32x4_t low = vdupq_n_u32(0xFFFF), step4 = vdupq_n_u32(step * 4);
    uint32x4_t f = vmlaq_n_u32(vdupq_n_u32(frac), (uint32x4_t){ 0, 1, 2, 3 }, step);
    for (; i + 4 <= n; i += 4, frac += step * 4, f = vaddq_u32(f, step4)) {
        uint32_t f1 = frac + step, f2 = f1 + step, f3 = f2 + step;
        int32x4x2_t s = vuzpq_s32(vcombine_s32(vld1_s32(buf + (frac >> 16)), vld1_s32(buf + (f1 >> 16))),
                                  vcombine_s32(vld1_s32(buf + (f2 >> 16)), vld1_s32(buf + (f3 >> 16))));
        int32x4_t w = vreinterpretq_s32_u32(vshrq_n_u32(vandq_u32(f, low), 1));
        vst1q_s32(smp + i, vaddq_s32(s.val[0], vshrq_n_s32(vmulq_s32(vsubq_s32(s.val[1], s.val[0]), w), 15)));
    }
#endif
    for (; i < n; i++, frac += step) {
        const int32_t* b = &buf[frac >> 16];
        smp[i] = b[0] + ((b[1] - b[0]) * (int32_t)((frac & 0xFFFF) >> 1) >> 15);
    }
}

/* a span's samples through the envelope's gain (g, or each its own where g < 0), then by the two pans into the mix
   and on to the DSP's input: four at a time where the host has NEON, the same sums */
static void span_mix(int32_t* smp, int n, int32_t g, const uint16_t* gain, const PARAMS* p) {
    int32_t *const ml = mix_l + mix_at, *const mr = mix_r + mix_at;
    int32_t* const ln = p->gs && mixs_on ? lane[p->isel] + mix_at : NULL;
    int32_t gl = p->gl, gr = p->gr, gs = p->gs;
    int i = 0;
    if (ln != NULL) {
        lanes |= 1 << p->isel;
    }
#ifdef __ARM_NEON
#define GAIN4(a) vreinterpretq_s32_u32(vmovl_u16(vld1_u16(a)))
    {
        const int32x4_t vg = vdupq_n_s32(g), vl = vdupq_n_s32(gl), vr = vdupq_n_s32(gr), vs = vdupq_n_s32(gs);
        if (ln != NULL) {
            for (; i + 4 <= n; i += 4) {
                int32x4_t s = vshrq_n_s32(vmulq_s32(vld1q_s32(smp + i), g >= 0 ? vg : GAIN4(gain + i)), 15);
                vst1q_s32(ml + i, vaddq_s32(vld1q_s32(ml + i), vshrq_n_s32(vmulq_s32(s, vl), 15)));
                vst1q_s32(mr + i, vaddq_s32(vld1q_s32(mr + i), vshrq_n_s32(vmulq_s32(s, vr), 15)));
                vst1q_s32(ln + i, vaddq_s32(vld1q_s32(ln + i), vshlq_n_s32(vshrq_n_s32(vmulq_s32(s, vs), 15), 4)));
                vst1q_s32(smp + i, s);
            }
        } else {
            for (; i + 4 <= n; i += 4) {
                int32x4_t s = vshrq_n_s32(vmulq_s32(vld1q_s32(smp + i), g >= 0 ? vg : GAIN4(gain + i)), 15);
                vst1q_s32(ml + i, vaddq_s32(vld1q_s32(ml + i), vshrq_n_s32(vmulq_s32(s, vl), 15)));
                vst1q_s32(mr + i, vaddq_s32(vld1q_s32(mr + i), vshrq_n_s32(vmulq_s32(s, vr), 15)));
                vst1q_s32(smp + i, s);
            }
        }
    }
#endif
    if (ln != NULL) {
        for (; i < n; i++) {
            int32_t s = smp[i] * (g >= 0 ? g : (int32_t)gain[i]) >> 15;
            ml[i] += s * gl >> 15;
            mr[i] += s * gr >> 15;
            ln[i] += (s * gs >> 15) << 4;
            smp[i] = s;
        }
    } else {
        for (; i < n; i++) {
            int32_t s = smp[i] * (g >= 0 ? g : (int32_t)gain[i]) >> 15;
            ml[i] += s * gl >> 15;
            mr[i] += s * gr >> 15;
            smp[i] = s;
        }
    }
    if (gs && sends_on) {
        int32_t* const sd = sends + mix_at;
        for (i = 0; i < n; i++) {
            sd[i] += smp[i] * gs >> 15;
        }
    }
}

#ifdef __ARM_NEON
/* ---- the same in 16-bit lanes, eight samples at a time (aica_set_lazy's 8): a sample fits 16 bits after each step, and
   so does every gain but 0x8000 (one), whose lanes keep the sample ---- */

/* span_lerp, its samples 16 bits each */
static void span_lerp16(const int32_t* buf, uint32_t frac, uint32_t step, int n, int16_t* smp) {
    const uint32x4_t low = vdupq_n_u32(0xFFFF), step4 = vdupq_n_u32(step * 4);
    uint32x4_t f = vmlaq_n_u32(vdupq_n_u32(frac), (uint32x4_t){ 0, 1, 2, 3 }, step);
    int i = 0;
    for (; i + 4 <= n; i += 4, frac += step * 4, f = vaddq_u32(f, step4)) {
        uint32_t f1 = frac + step, f2 = f1 + step, f3 = f2 + step;
        int32x4x2_t s = vuzpq_s32(vcombine_s32(vld1_s32(buf + (frac >> 16)), vld1_s32(buf + (f1 >> 16))),
                                  vcombine_s32(vld1_s32(buf + (f2 >> 16)), vld1_s32(buf + (f3 >> 16))));
        int32x4_t w = vreinterpretq_s32_u32(vshrq_n_u32(vandq_u32(f, low), 1));
        vst1_s16(smp + i, vmovn_s32(vaddq_s32(s.val[0], vshrq_n_s32(vmulq_s32(vsubq_s32(s.val[1], s.val[0]), w), 15))));
    }
    for (; i < n; i++, frac += step) {
        const int32_t* b = &buf[frac >> 16];
        smp[i] = (int16_t)(b[0] + ((b[1] - b[0]) * (int32_t)((frac & 0xFFFF) >> 1) >> 15));
    }
}

static void span_narrow(const int32_t* smp, int n, int16_t* out) {
    int i = 0;
    for (; i + 4 <= n; i += 4) {
        vst1_s16(out + i, vmovn_s32(vld1q_s32(smp + i)));
    }
    for (; i < n; i++) {
        out[i] = (int16_t)smp[i];
    }
}

/* s * g >> 15 in each lane */
static inline __attribute__((always_inline)) int16x8_t lanes_gain(int16x8_t s, int16x8_t g, uint16x8_t one, int ones) {
    int16x8_t t = vqdmulhq_s16(s, g);
    return ones ? vbslq_s16(one, s, t) : t;
}

/* span_mix's sums: each: every sample its own gain; ones: some gain may be one; ln: the DSP's input, or NULL */
static inline __attribute__((always_inline)) void lanes_mix(const int16_t* smp, int n, int32_t g, const uint16_t* gain,
                                                            const PARAMS* p, int32_t* ln, int each, int ones) {
    int32_t *const ml = mix_l + mix_at, *const mr = mix_r + mix_at;
    const int32_t gl = p->gl, gr = p->gr, gs = p->gs;
    const uint16x8_t top = vdupq_n_u16(0x8000);
    const uint16x8_t one_g = vdupq_n_u16(g == 0x8000 ? 0xFFFF : 0), one_l = vdupq_n_u16(gl == 0x8000 ? 0xFFFF : 0);
    const uint16x8_t one_r = vdupq_n_u16(gr == 0x8000 ? 0xFFFF : 0), one_s = vdupq_n_u16(gs == 0x8000 ? 0xFFFF : 0);
    const int16x8_t vg = vdupq_n_s16((int16_t)g), vl = vdupq_n_s16((int16_t)gl), vr = vdupq_n_s16((int16_t)gr);
    const int16x8_t vs = vdupq_n_s16((int16_t)gs);
    int i = 0;
    for (; i + 8 <= n; i += 8) {
        int16x8_t s = vld1q_s16(smp + i), x;
        if (each) {
            uint16x8_t gv = vld1q_u16(gain + i);
            s = vbslq_s16(vceqq_u16(gv, top), s, vqdmulhq_s16(s, vreinterpretq_s16_u16(gv)));
        } else {
            s = lanes_gain(s, vg, one_g, ones);
        }
        x = lanes_gain(s, vl, one_l, ones);
        vst1q_s32(ml + i, vaddw_s16(vld1q_s32(ml + i), vget_low_s16(x)));
        vst1q_s32(ml + i + 4, vaddw_s16(vld1q_s32(ml + i + 4), vget_high_s16(x)));
        x = lanes_gain(s, vr, one_r, ones);
        vst1q_s32(mr + i, vaddw_s16(vld1q_s32(mr + i), vget_low_s16(x)));
        vst1q_s32(mr + i + 4, vaddw_s16(vld1q_s32(mr + i + 4), vget_high_s16(x)));
        if (ln != NULL) {
            x = lanes_gain(s, vs, one_s, ones);
            vst1q_s32(ln + i, vaddq_s32(vld1q_s32(ln + i), vshll_n_s16(vget_low_s16(x), 4)));
            vst1q_s32(ln + i + 4, vaddq_s32(vld1q_s32(ln + i + 4), vshll_n_s16(vget_high_s16(x), 4)));
        }
    }
    for (; i < n; i++) {
        int32_t s = smp[i] * (each ? (int32_t)gain[i] : g) >> 15;
        ml[i] += s * gl >> 15;
        mr[i] += s * gr >> 15;
        if (ln != NULL) {
            ln[i] += (s * gs >> 15) << 4;
        }
    }
}

#define LANES(name, sent, each, ones)                                                                    \
    static __attribute__((noinline)) void name(const int16_t* smp, int n, int32_t g, const uint16_t* gain, \
                                               const PARAMS* p, int32_t* ln) {                           \
        lanes_mix(smp, n, g, gain, p, (sent) ? ln : NULL, each, ones);                                   \
    }
LANES(lanes_plain, 0, 0, 0)
LANES(lanes_ones, 0, 0, 1)
LANES(lanes_each, 0, 1, 1)
LANES(lanes_sent, 1, 0, 0)
LANES(lanes_sent_ones, 1, 0, 1)
LANES(lanes_sent_each, 1, 1, 1)

/* span_mix for samples of 16 bits, where nothing goes to the reverb in the DSP's place (sends_on) */
static void span_mix16(const int16_t* smp, int n, int32_t g, const uint16_t* gain, const PARAMS* p) {
    int32_t* const ln = p->gs && mixs_on ? lane[p->isel] + mix_at : NULL;
    int ones = g == 0x8000 || p->gl == 0x8000 || p->gr == 0x8000 || p->gs == 0x8000;
    if (ln != NULL) {
        lanes |= 1 << p->isel;
        (g < 0 ? lanes_sent_each : ones ? lanes_sent_ones : lanes_sent)(smp, n, g, gain, p, ln);
    } else {
        (g < 0 ? lanes_each : ones ? lanes_ones : lanes_plain)(smp, n, g, gain, p, ln);
    }
}
#endif

/* a chunk's samples through the channel's low-pass filter, at the cutoff its envelope has now: render_channel's */
static void span_filter(CHANNEL* h, int32_t* smp, int n, int32_t qf) {
    int32_t f = (h->flv >> 16) >> 1, y1 = h->y1, y2 = h->y2;
    int i;
    for (i = 0; i < n; i++) {
        int32_t y = (int32_t)(((int64_t)f * smp[i] + (int64_t)(4096 - f + qf) * y1 - (int64_t)qf * y2) >> 12);
        y = y > 32767 ? 32767 : y < -32768 ? -32768 : y;
        y2 = y1;
        y1 = y;
        smp[i] = y;
    }
    h->y1 = y1;
    h->y2 = y2;
}

/* render_quick's chunk of one gain at half the rate, each sample held for two: the channel's state the same */
static int quick_half(int c, int n, const PARAMS* p, int32_t g) {
    CHANNEL* v = &ch[c];
    int32_t smp[CHUNK], gl = p->gl, gr = p->gr, gs = p->gs;
    int32_t *const ml = mix_l + mix_at, *const mr = mix_r + mix_at;
    int i;
    switch (p->pcms | p->flat << 2) {
    case 0: half_pcm16(&p->src, v, smp, n, p->step); break;
    case 1: half_pcm8(&p->src, v, smp, n, p->step); break;
    case 2: half_adpcm(&p->src, v, smp, n, p->step); break;
    case 3: half_adpcm_long(&p->src, v, smp, n, p->step); break;
    case 4: half_flat_pcm16(&p->src, v, smp, n, p->step); break;
    case 5: half_flat_pcm8(&p->src, v, smp, n, p->step); break;
    case 6: half_flat_adpcm(&p->src, v, smp, n, p->step); break;
    default: half_flat_adpcm_long(&p->src, v, smp, n, p->step); break;
    }
    for (i = 0; i < n; i += 2) {
        int32_t s = smp[i] * g >> 15, l = s * gl >> 15, r = s * gr >> 15;
        ml[i] += l;
        ml[i + 1] += l;
        mr[i] += r;
        mr[i + 1] += r;
        smp[i] = smp[i + 1] = s;
    }
    if (gs && (mixs_on || sends_on)) {
        send_chunk(smp, n, p);
    }
    return 1;
}

/* a chunk with no LFO and no filter in which the channel can't end: the envelope, the samples and the mix done
   apart, or 0 when the chunk is not like that */
static int render_quick(int c, int n, const PARAMS* p) {
    CHANNEL* v = &ch[c];
    int32_t add, smp[CHUNK], gl = p->gl, gr = p->gr, gs = p->gs, g = -1;
    uint16_t gain[CHUNK + 8];
    int i, flt = !(p->lpoff || !filter_on);     /* through the filter: render_channel has stepped its envelope */
    if (v->eg_state == EG_ATTACK && p->hold) {
        return 0;   /* the attack may end at the loop's start */
    }
    if (!p->src.loop && v->pos + ((v->frac + n * p->step) >> 16) >= p->src.lea) {
        return 0;
    }
    add = p->eg_add[v->eg_state];
    if (v->eg_state == EG_RELEASE && (int64_t)v->eg + (int64_t)add * n >= 0x3FF << 16) {
        return 0;
    }
#ifdef AICA_PERF
    {   /* the source's samples read, by kind; ADPCM's also those read again after a loop's end */
        uint32_t m = (v->frac + (uint32_t)n * p->step) >> 16;
        aica_perf_src[p->pcms == 2 ? (perf_looped[c] ? AICA_SRC_ADPCM_AGAIN : AICA_SRC_ADPCM) :
                      p->pcms == 3 ? AICA_SRC_ADPCM_LONG : AICA_SRC_PCM] += m;
        aica_perf_src[AICA_SRC_OUT] += (unsigned long)n;
        aica_perf_src[AICA_SRC_DSP_ONLY] += p->gl == 0 && p->gr == 0 ? (unsigned long)n : 0;
        aica_perf_src[AICA_SRC_MIX_ONLY] += p->gs == 0 || !mixs_on ? (unsigned long)n : 0;
        aica_perf_src[AICA_SRC_CENTRE] += p->gl == p->gr && p->gl != 0 ? (unsigned long)n : 0;
        aica_perf_src[AICA_SRC_WHOLE] += !(p->step & 0xFFFF) && !v->frac ? (unsigned long)n : 0;
        if (p->src.loop && v->pos + m >= p->src.lea) {
            perf_looped[c] = 1;
        }
    }
#endif

    if (add == 0 && (v->eg_state >= EG_DECAY2 || (v->eg_state == EG_DECAY1 ? v->eg < p->d1 : v->eg > 0))) {
        int att = (v->eg >> 16) + p->tl;
        g = p->voff ? 0x8000 : att >= 1024 ? 0 : att_gain[att];
    } else {
        /* each sample's step of the envelope, a state at a time: in the attack down to 0, then up past d1, then up */
        const int32_t top = 0x3FF << 16, tl = p->tl, d1 = p->d1;
        int32_t eg = v->eg;
        int state = v->eg_state, voff = p->voff;
#define GAIN_AT(i) (gain[i] = (uint16_t)(voff ? 0x8000 : (eg >> 16) + tl >= 1024 ? 0 : att_gain[(eg >> 16) + tl]))
        for (i = 0; i < n;) {
            const int32_t a = p->eg_add[state];
            if (state == EG_ATTACK) {
                for (; i < n; i++) {
                    eg += a;
                    if (eg <= 0) {
                        eg = 0;
                        state = EG_DECAY1;
                        GAIN_AT(i);
                        i++;
                        break;
                    }
                    eg = eg >= top ? top : eg;
                    GAIN_AT(i);
                }
            } else if (state == EG_DECAY1) {
                for (; i < n; i++) {
                    eg += a;
                    if (eg >= d1) {
                        state = EG_DECAY2;
                        eg = eg >= top ? top : eg;
                        GAIN_AT(i);
                        i++;
                        break;
                    }
                    eg = eg >= top ? top : eg;
                    GAIN_AT(i);
                }
            } else {
                for (; i < n; i++) {
                    eg += a;
                    eg = eg >= top ? top : eg;
                    GAIN_AT(i);
                }
            }
        }
#undef GAIN_AT
        v->eg = eg;
        v->eg_state = (uint8_t)state;
    }

#ifdef AICA_PERF
    aica_perf_src[g == 0 ? AICA_SRC_G0 : g == 0x8000 ? AICA_SRC_G1 : g < 0 ? AICA_SRC_EACH : AICA_SRC_COUNTS - 1] +=
        g == 0 || g == 0x8000 || g < 0 ? (unsigned long)n : 0;
#endif
    if (half && g >= 0 && !(n & 1) && !flt) {
        PERF_PATH(AICA_PATH_QUICK);
        return quick_half(c, n, p, g);
    }
    if (mix_fast && (!(gs && (mixs_on || sends_on)) || (lazy & 2)) && p->step <= PLAIN_STEP && v->frac < 0x10000) {
        uint32_t m = (v->frac + (uint32_t)n * p->step) >> 16;     /* the steps on in the source */
        uint32_t last = v->pos + m + 1;                         /* the last index read */
        if (last < p->src.lea && (p->pcms < 2 || p->src.lsa < v->pos + 2 || p->src.lsa > last)) {
            switch ((p->pcms < 2 ? p->pcms : 2) | p->flat << 2) {
            case 0: plain_pcm16(&p->src, v, plain_buf, m); break;
            case 1: plain_pcm8(&p->src, v, plain_buf, m); break;
            case 2: (mix_simd ? pair_adpcm_wrap : plain_adpcm)(&p->src, v, plain_buf, m); break;
            case 4: flat_plain_pcm16(&p->src, v, plain_buf, m); break;
            case 5: flat_plain_pcm8(&p->src, v, plain_buf, m); break;
            default: (mix_simd ? pair_adpcm_flat : flat_plain_adpcm)(&p->src, v, plain_buf, m); break;
            }
#ifdef __ARM_NEON
            if ((lazy & 8) && !sends_on) {                  /* in 16-bit lanes */
                int16_t s16[CHUNK + 8];
                if (flt) {
                    span_lerp(plain_buf, v->frac, p->step, n, smp);
                    span_filter(v, smp, n, p->qf);
                    span_narrow(smp, n, s16);
                } else {
                    span_lerp16(plain_buf, v->frac, p->step, n, s16);
                }
                span_mix16(s16, n, g, gain, p);
            } else
#endif
            if (flt || (gs && (mixs_on || sends_on))) {     /* through the filter, or on to the DSP too */
                span_lerp(plain_buf, v->frac, p->step, n, smp);
                if (flt) {
                    span_filter(v, smp, n, p->qf);
                }
                span_mix(smp, n, g, gain, p);
            } else if (g >= 0 && mix_simd == 1) {
                simd_one(plain_buf, v->frac, p->step, n, g, gl, gr);
            } else if (g >= 0) {
                if (mix_simd != 2 || !exact_one(plain_buf, v->frac, p->step, n, g, gl, gr)) {
                    plain_one(plain_buf, v->frac, p->step, n, g, gl, gr);
                }
            } else if (mix_simd == 1) {
                simd_each(plain_buf, v->frac, p->step, n, gain, gl, gr);
            } else {
                plain_each(plain_buf, v->frac, p->step, n, gain, gl, gr);
            }
            v->frac = (v->frac + (uint32_t)n * p->step) & 0xFFFF;
            v->pos += m;
            v->s0 = plain_buf[m];
            v->s1 = plain_buf[m + 1];
            PERF_PATH(g >= 0 ? AICA_PATH_PLAIN : AICA_PATH_PLAIN_EG);
            return 1;
        }
    }
    PERF_PATH(g >= 0 ? AICA_PATH_QUICK : AICA_PATH_QUICK_EG);
    switch (p->pcms | p->flat << 2) {
    case 0: quick_pcm16(&p->src, v, smp, n, p->step); break;
    case 1: quick_pcm8(&p->src, v, smp, n, p->step); break;
    case 2: quick_adpcm(&p->src, v, smp, n, p->step); break;
    case 3: quick_adpcm_long(&p->src, v, smp, n, p->step); break;
    case 4: flat_pcm16(&p->src, v, smp, n, p->step); break;
    case 5: flat_pcm8(&p->src, v, smp, n, p->step); break;
    case 6: flat_adpcm(&p->src, v, smp, n, p->step); break;
    default: flat_adpcm_long(&p->src, v, smp, n, p->step); break;
    }

    if (flt) {
        span_filter(v, smp, n, p->qf);
    }
#ifdef __ARM_NEON
    if ((lazy & 8) && !sends_on) {
        int16_t s16[CHUNK + 8];
        span_narrow(smp, n, s16);
        span_mix16(s16, n, g, gain, p);
        return 1;
    }
#endif
    span_mix(smp, n, g, gain, p);
    return 1;
}

static void render_channel(int c, int n) {
    CHANNEL* h = &ch[c];
    const PARAMS* p = params(c);
    uint32_t step = p->step, r1c = p->r1c;
    int32_t gl = p->gl, gr = p->gr, gs = p->gs, tl = p->tl, qf = p->qf;
    int voff = p->voff, lpoff = p->lpoff || !filter_on, isel = p->isel;
    int plfos = p->plfos, alfos = p->alfos, plfows = p->plfows, alfows = p->alfows;
    int32_t *const ml = mix_l + mix_at, *const mr = mix_r + mix_at, *const ln = lane[isel] + mix_at;
    int32_t* const sd = sends + mix_at;
    int i;
    sent |= gs != 0;
    if (r1c & 0x8000) {
        h->lfo = 0;
    }
    if (!lpoff) {
        feg_step(c, h, n);
    }
    if (!plfos && !alfos && (lpoff || (lazy & 4)) && render_quick(c, n, p)) {
        PERF_PATH(lpoff ? aica_perf_path : AICA_PATH_SLOW);    /* counted with the filter's */
        return;
    }
    PERF_PATH(AICA_PATH_SLOW);
    if (gs && mixs_on) {
        lanes |= 1 << isel;
    }
    for (i = 0; i < n; i++) {
        int32_t s, att, g;
        uint32_t st = step;
        int lfo_ph = (h->lfo >> 16) & 255;
        att = eg_step(c, h);
        if (att < 0) {
            channel_stop(c);
            break;
        }
        if (plfos || alfos) {
            if (plfos) {
                st = (uint32_t)((uint64_t)st * (uint32_t)plfo_tab[plfos][lfo_wave(plfows, lfo_ph, h->noise)] >> 16);
            }
            if (alfos) {
                att += alfo_tab[alfos][lfo_wave(alfows, lfo_ph, h->noise)];
            }
            h->lfo += lfo_step[(r1c >> 10) & 31];
            h->noise = h->noise * 1103515245u + 12345u;
        }
        s = h->s0 + (int32_t)(((int64_t)(h->s1 - h->s0) * (int32_t)(h->frac >> 1)) >> 15);
        if (!lpoff) {
            /* two-pole low-pass: y = f x + (1 - f + q) y1 - q y2, f the cutoff */
            int32_t f = (h->flv >> 16) >> 1;    /* Q12 */
            int32_t y = (int32_t)(((int64_t)f * s + (int64_t)(4096 - f + qf) * h->y1 - (int64_t)qf * h->y2) >> 12);
            y = y > 32767 ? 32767 : y < -32768 ? -32768 : y;
            h->y2 = h->y1;
            h->y1 = y;
            s = y;
        }
        if (!voff) {
            att += tl;
            g = att >= 1024 ? 0 : att_gain[att];
            s = s * g >> 15;
        }
        ml[i] += s * gl >> 15;
        mr[i] += s * gr >> 15;
        if (gs && mixs_on) {
            ln[i] += (s * gs >> 15) << 4;
        }
        if (gs) {
            if (sends_on) {
                sd[i] += s * gs >> 15;
            }
        }
        h->frac += st;
        while (h->frac >= 0x10000) {
            uint32_t nx, nx2;
            int looped;
            h->frac -= 0x10000;
            if (!next_index(c, h->pos, &nx, &looped)) {
                channel_stop(c);
                h->lp = 1;
                break;
            }
            h->lp |= looped;
            h->pos = nx;
            h->s0 = h->s1;
            if (h->eg_state == EG_ATTACK && (CR(c, 0x14) & 0x4000) && h->pos >= CR(c, 0x08)) {
                h->eg_state = EG_DECAY1;
            }
            h->s1 = next_index(c, nx, &nx2, &looped) ? sample_at(c, nx2, looped) : 0;
        }
        if (!ch_on[c]) {
            break;
        }
    }
}

/* ---- a stretch of chunks: the channels made late (aica_set_lazy) ---- */

/* A channel's samples depend on the sound CPU only through the channel's registers and the sound RAM, and the CPU sees
   of a channel only what it reads of it. So the CPU runs chunk by chunk as ever, but a channel is made only when the
   CPU reads or writes something of it, and all of them when the mix's own registers or the RAM they read are written,
   or CHUNK samples are full: up to CHUNK samples of a channel at once in place of `chunk`. What the old way did chunk
   by chunk (the filter's envelope, an LFO's reset, a channel's end) is still done in those chunks.
   One thing is not watched: the DSP writes its ring in the RAM late too, and a sound CPU that read the ring would see
   the words of up to CHUNK samples before. No driver has a reason to (snd_bench's `stores` counts such loads). */
static int ep_on;                   /* the sound CPU runs a chunk of a stretch: its accesses are watched */
/* ep_at: the stretch's samples before that chunk: the channels can be made up to here */
static int ep_short;                /* the stretch ends with this chunk */
#ifdef AICA_PERF
static uint32_t ep_watch[2];
#endif
/* ep_done: each channel's samples made */
static unsigned last_active;

#ifdef AICA_PERF
#define PERF_LAZY(work) do { PERF(AICA_PERF_LAZY); work; PERF(AICA_PERF_LAZY_END); } while (0)
#else
#define PERF_LAZY(work) work
#endif

/* of the n samples a channel is to make, as many as read its source straight on: up to a loop's end, or for ADPCM
   its start (render_quick's plain way then). Where that is near, a chunk across it; a short loop, all of them */
static int span_len(const CHANNEL* v, const PARAMS* p, int n) {
    uint32_t lim = p->src.lea, k;
    if (p->step > PLAIN_STEP || p->step == 0 || v->frac >= 0x10000) {
        return n;
    }
    if (p->pcms >= 2 && p->src.lsa >= v->pos + 2 && p->src.lsa < lim) {
        lim = p->src.lsa;
    }
    /* the last sample read, pos + ((frac + k * step) >> 16) + 1, is to stay below lim */
    k = lim >= v->pos + 2 ? (((lim - v->pos - 1) << 16) - v->frac - 1) / p->step : 0;
    if (k >= (uint32_t)n) {
        return n;
    }
    if (k >= 32) {
        return (int)k;
    }
    if (p->src.loop && (uint64_t)(p->src.lea - p->src.lsa) << 16 < (uint64_t)p->step * 64) {
        return n;
    }
    return n < chunk ? n : chunk;
}

/* channel c made up to sample `to` of the stretch */
static void channel_to(int c, int to) {
    int from = ep_done[c];
    const PARAMS* p;
    if (from >= to) {
        return;
    }
    ep_done[c] = (uint16_t)to;
    if (!ch_on[c]) {
        return;
    }
    p = params(c);
    mix_at = from;
    PERF_COUNT(to < ep_at + chunk && ep_on ? AICA_LAZY_EARLY : AICA_LAZY_SPAN);
    if (to - from > chunk && !p->plfos && !p->alfos && (p->lpoff || !filter_on) && p->step <= 0x800000 && !half) {
        /* render_channel's own start, and its quick way for all the chunks at once: where that can't be, nothing
           is changed. (The step's bound: render_quick's products with the samples' number stay in 32 bits.) */
        if (p->r1c & 0x8000) {
            ch[c].lfo = 0;
        }
        while (from < to) {
            int n = lazy & 2 ? span_len(&ch[c], p, to - from) : to - from;
            mix_at = from;
            if (!render_quick(c, n, p)) {
                PERF_COUNT(AICA_LAZY_PIECES);
                break;
            }
            sent |= p->gs != 0;
            from += n;
        }
    }
    while (from < to && ch_on[c]) {
        int end = from - from % chunk + chunk;      /* the chunk's end */
        end = end < to ? end : to;
        mix_at = from;
        render_channel(c, end - from);
        from = end;
    }
    mix_at = 0;
    PERF(AICA_PERF_CHANNEL + c);
}

static void channels_to(int to) {
    int c;
    for (c = 0; c < 64; c++) {
        if (ch_on[c]) {
            channel_to(c, to);
        }
    }
}

static void stretch_end(void);

/* before something the whole mix reads is changed: the stretch so far is finished as it was */
static void stretch_cut(void) {
    PERF_COUNT(ep_at > 0 ? AICA_LAZY_CUT : AICA_LAZY_CUT_0);
    ep_short = 1;
    arm7_watch_ram(0, 0);           /* the rest of this chunk is made after it, as ever */
    if (ep_at > 0) {
        PERF_LAZY(stretch_end());
    }
}

/* the sound RAM the channels and the DSP read, from the lowest sample's start to the highest's end at most: a store
   of the sound CPU's into it ends the stretch first. Where the CPU can't watch it, the stretch ends here */
static void watch_ram(void) {
    uint32_t low = ~0u, high = 0;
    int c;
    for (c = 0; c < 64; c++) {
        if (ch_on[c]) {
            uint32_t sa = (CR(c, 0x00) & 0x7F) << 16 | CR(c, 0x04);
            low = sa < low ? sa : low;
            high = sa > high ? sa : high;
        }
    }
    ep_sa[0] = low;
    ep_sa[1] = high;
    ep_rewatch = 0;
    high += 0x20004;                /* 65536 samples of 16 bits, and the word an ADPCM sample is read in */
    if (dsp_on && dsp_last && dsp_mem) {    /* the DSP's memory: its ring, or as a table 65536 words from its start */
        uint32_t ring = (reg16(0x2804) & 0xFFF) << 11;
        uint32_t size = dsp_mem & 2 ? 0x20000 : 16384u << ((reg16(0x2804) >> 13) & 3);
        low = ring < low ? ring : low;
        high = ring + size > high ? ring + size : high;
    }
    if (high > aica_ram_mask + 1) {         /* past the RAM's end, where the addresses start again: all of it */
        low = 0;
        high = aica_ram_mask + 1;
    }
    if (low >= high) {
        arm7_watch_ram(0, 0);       /* nothing sounds */
        return;
    }
#ifdef AICA_PERF
    if (aica_perf_store) {          /* every store counted, with what is watched */
        ep_watch[0] = low;
        ep_watch[1] = high - low;
        arm7_watch_ram(0, aica_ram_mask + 1);
        return;
    }
#endif
    if (!arm7_watch_ram(low, high - low)) {
        PERF_COUNT(AICA_LAZY_UNWATCHED);
        stretch_cut();
    }
}

void aica_arm_ram_write(uint32_t addr) {
#ifdef AICA_PERF
    if (aica_perf_store) {
        aica_perf_store(addr, ep_watch[0], ep_watch[1]);
        if (addr - ep_watch[0] >= ep_watch[1]) {
            return;
        }
    }
#endif
    (void)addr;
    if (ep_on) {
        stretch_cut();
    } else {
        arm7_watch_ram(0, 0);
    }
}

/* ---- the DSP ---- */

static DSP_REGS dsp;
static int dsp_dirty = 1;
static int dsp_jit = 1;             /* CVS2_DSPJIT */
#ifdef AICA_DSP_JIT
static int dsp_made;                /* the program translated */
static unsigned dsp_makes, dsp_words;
static int dsp_fast;                /* the translated program runs this chunk */
static int dsp_table;               /* the program reads or writes the RAM as a table */
static uint16_t dsp_written;        /* the effect outputs it writes */
static struct {
    uint8_t e, right;
    int32_t lv, pan;
} dsp_outs[16];                     /* those written and not silent: the chunk's output mix */
static int dsp_outs_n;
#endif

static int32_t sx24(int32_t v) {
    return (int32_t)((uint32_t)v << 8) >> 8;
}

static uint16_t dsp_pack(int32_t val) {
    int sign = (val >> 23) & 1, e = 0;
    uint32_t t = (uint32_t)(val ^ (val << 1)) & 0xFFFFFF;
    while (e < 12 && !(t & 0x800000)) {
        t <<= 1;
        e++;
    }
    val = e < 12 ? (val << e) & 0x3FFFFF : val << 11;
    val >>= 11;
    return (uint16_t)((val & 0x7FF) | sign << 15 | e << 11);
}

static int32_t dsp_unpack(uint16_t v) {
    int sign = v >> 15 & 1, e = v >> 11 & 15;
    int32_t m = (int32_t)(v & 0x7FF) << 11;
    if (e > 11) {
        e = 11;
        m |= sign << 22;
    } else {
        m |= (sign ^ 1) << 22;
    }
    m |= sign << 23;
    return sx24(m) >> e;
}

static DSP_STEP prog[128];

static void dsp_scan(void) {
    int s;
    dsp_last = 0;
    for (s = 0; s < 128; s++) {
        uint32_t o = 0x3400 + s * 16, i0 = reg16(o), i1 = reg16(o + 4), i2 = reg16(o + 8), i3 = reg16(o + 12);
        DSP_STEP* p = &prog[s];
        if (i0 | i1 | i2 | i3) {
            dsp_last = s + 1;
        }
        p->tra = (i0 >> 9) & 0x7F;
        p->twa = (i0 >> 1) & 0x7F;
        p->ysel = (i1 >> 13) & 3;
        p->ira = (i1 >> 7) & 0x3F;
        p->iwa = (i1 >> 1) & 0x1F;
        p->ewa = (i2 >> 8) & 15;
        p->shift = (i2 >> 4) & 3;
        p->masa = (i3 >> 9) & 0x1F;
        p->f = (uint16_t)((i0 >> 8 & 1) * DF_TWT | (i1 >> 15 & 1) * DF_XSEL | (i1 >> 6 & 1) * DF_IWT |
                          (i2 >> 15 & 1) * DF_TABLE | (i2 >> 14 & 1) * DF_MWT | (i2 >> 13 & 1) * DF_MRD |
                          (i2 >> 12 & 1) * DF_EWT | (i2 >> 7 & 1) * DF_ADRL | (i2 >> 6 & 1) * DF_FRCL |
                          (i2 >> 3 & 1) * DF_YRL | (i2 >> 2 & 1) * DF_NEGB | (i2 >> 1 & 1) * DF_ZERO |
                          (i2 & 1) * DF_BSEL | (i3 >> 15 & 1) * DF_NOFL | (i3 >> 8 & 1) * DF_ADREB |
                          (i3 >> 7 & 1) * DF_NXADR);
        if (!(s & 1)) {
            p->f &= (uint16_t)~(DF_MRD | DF_MWT);       /* the memory is read and written on odd steps only */
        }
        p->coef = (int16_t)((int16_t)reg16(0x3000 + s * 4) >> 3);   /* each step has its own coefficient */
        p->madrs = (uint16_t)reg16(0x3200 + p->masa * 4);
    }
    dsp_mem = 0;
    for (s = 0; s < dsp_last; s++) {
        if (prog[s].f & (DF_MRD | DF_MWT)) {
            dsp_mem |= prog[s].f & DF_TABLE ? 2 : 1;
        }
    }
    dsp_dirty = 0;
#ifdef AICA_DSP_JIT
    dsp_made = 0;
    if (dsp_jit && dsp_last) {
        dsp.rbl_mask = (8192u << ((reg16(0x2804) >> 13) & 3)) - 1;
        dsp_words = (unsigned)aica_dsp_jit_make(prog, dsp_last, &dsp);
        dsp_made = dsp_words > 0;
        memset(dsp.efreg, 0, sizeof dsp.efreg);     /* those the program doesn't write stay 0 */
        dsp_makes++;
        dsp_table = 0;
        dsp_written = 0;
        for (s = 0; s < dsp_last; s++) {
            dsp_table |= (prog[s].f & (DF_MRD | DF_MWT)) && (prog[s].f & DF_TABLE);
            if (prog[s].f & DF_EWT) {
                dsp_written |= (uint16_t)(1u << prog[s].ewa);
            }
        }
    }
#endif
}

#ifdef AICA_DSP_JIT
/* CVS2_DSPJIT=2: each sample made by both, from the same state; the C's kept */
static struct {
    uint32_t addr;
    uint16_t old, now;
} dsp_log[128];
static int dsp_log_n = -1;

static void dsp_logged(uint32_t addr) {
    if (dsp_log_n >= 0 && dsp_log_n < 128) {
        dsp_log[dsp_log_n].addr = addr;
        dsp_log[dsp_log_n++].old = (uint16_t)(ram[addr] | ram[addr + 1] << 8);
    }
}

static void dsp_sample(const int32_t* mix);

/* mix: the sample's inputs; at: its place in the lanes */
static void dsp_check(const int32_t* mix, int at) {
    static DSP_REGS before, c;
    static unsigned long checked, wrong;
    int k, bad = 0;
    before = dsp;
    dsp_log_n = 0;
    dsp_sample(mix);
    c = dsp;
    for (k = 0; k < dsp_log_n; k++) {
        dsp_log[k].now = (uint16_t)(ram[dsp_log[k].addr] | ram[dsp_log[k].addr + 1] << 8);
    }
    for (k = dsp_log_n; k-- > 0;) {
        ram[dsp_log[k].addr] = (uint8_t)dsp_log[k].old;
        ram[dsp_log[k].addr + 1] = (uint8_t)(dsp_log[k].old >> 8);
    }
    dsp = before;
    aica_dsp_jit_run(&dsp, &lane[0][at], 1);
    /* the temp registers' two copies that count, and the rest */
    if (memcmp(dsp.temp + DSP_TEMP, c.temp + DSP_TEMP, 2 * DSP_TEMP * sizeof dsp.temp[0]) != 0 ||
        memcmp(dsp.mems, c.mems, offsetof(DSP_REGS, ring) - offsetof(DSP_REGS, mems)) != 0) {
        bad = 1;
    }
    for (k = 0; k < dsp_log_n; k++) {
        uint32_t a = dsp_log[k].addr;
        if ((uint16_t)(ram[a] | ram[a + 1] << 8) != dsp_log[k].now) {
            bad = 1;
        }
    }
    checked++;
    if (bad && wrong++ < 8) {
        int i;
        host_log("sound DSP check: sample %lu wrong (mdec %u)", checked, (unsigned)c.mdec);
        for (i = 0; i < (int)(offsetof(DSP_REGS, ring) / 4); i++) {
            if (((const int32_t*)&dsp)[i] != ((const int32_t*)&c)[i]) {
                host_log("  word %d: %08lx, C %08lx", i, (unsigned long)((const int32_t*)&dsp)[i],
                         (unsigned long)((const int32_t*)&c)[i]);
            }
        }
    }
    if (checked % 441000 == 0) {
        host_log("sound DSP check: %lu samples, %lu wrong", checked, wrong);
    }
    dsp = c;
    for (k = 0; k < dsp_log_n; k++) {
        ram[dsp_log[k].addr] = (uint8_t)dsp_log[k].now;
        ram[dsp_log[k].addr + 1] = (uint8_t)(dsp_log[k].now >> 8);
    }
    dsp_log_n = -1;
}
#endif

static void dsp_sample(const int32_t* mix) {
    uint32_t rbl = 8192u << ((reg16(0x2804) >> 13) & 3), rbp = reg16(0x2804) & 0xFFF;
    int32_t acc = 0, inputs = 0;
    int s;
    memset(dsp.efreg, 0, sizeof dsp.efreg);
    for (s = 0; s < dsp_last; s++) {
        const DSP_STEP* p = &prog[s];
        uint32_t f = p->f;
        int32_t b, x, y, shifted, t;
        if (p->ira <= 0x1F) {
            inputs = sx24(dsp.mems[p->ira]);
        } else if (p->ira <= 0x2F) {
            inputs = sx24(mix[p->ira - 0x20] << 4);
        } else {
            inputs = 0;
        }
        if (f & DF_IWT) {
            dsp.mems[p->iwa] = dsp.memval;
            if (p->ira == p->iwa) {
                inputs = dsp.memval;
            }
        }
        t = sx24(dsp.temp[DSP_TEMP + ((p->tra + dsp.mdec) & 0x7F)]);
        b = f & DF_ZERO ? 0 : f & DF_BSEL ? acc : t;
        if ((f & (DF_NEGB | DF_ZERO)) == DF_NEGB) {
            b = -b;
        }
        x = f & DF_XSEL ? inputs : t;
        switch (p->ysel) {
        case 0: y = dsp.frc; break;
        case 1: y = p->coef; break;
        case 2: y = (dsp.y >> 11) & 0x1FFF; break;
        default: y = (dsp.y >> 4) & 0x0FFF; break;
        }
        if (f & DF_YRL) {
            dsp.y = inputs;
        }
        switch (p->shift) {
        case 0: shifted = acc > 0x7FFFFF ? 0x7FFFFF : acc < -0x800000 ? -0x800000 : acc; break;
        case 1: shifted = acc * 2; shifted = shifted > 0x7FFFFF ? 0x7FFFFF : shifted < -0x800000 ? -0x800000 : shifted; break;
        case 2: shifted = sx24(acc * 2); break;
        default: shifted = sx24(acc); break;
        }
        y = (int32_t)((uint32_t)y << 19) >> 19;
        acc = (int32_t)(((int64_t)x * y) >> 12) + b;
        if (f & DF_TWT) {
            int32_t* reg = &dsp.temp[(p->twa + dsp.mdec) & 0x7F];      /* all its copies */
            reg[0] = reg[DSP_TEMP] = reg[2 * DSP_TEMP] = reg[3 * DSP_TEMP] = shifted;
        }
        if (f & DF_FRCL) {
            dsp.frc = p->shift == 3 ? shifted & 0xFFF : (shifted >> 11) & 0x1FFF;
        }
        if (f & (DF_MRD | DF_MWT)) {
            uint32_t addr = p->madrs;
            if (!(f & DF_TABLE)) {
                addr += dsp.mdec;
            }
            if (f & DF_ADREB) {
                addr += dsp.adrs & 0xFFF;
            }
            if (f & DF_NXADR) {
                addr++;
            }
            addr &= f & DF_TABLE ? 0xFFFF : rbl - 1;
            addr = ((addr + (rbp << 10)) * 2) & aica_ram_mask;
            if (f & DF_MRD) {
                uint16_t w = (uint16_t)(ram[addr] | ram[addr + 1] << 8);
                dsp.memval = f & DF_NOFL ? sx24((int32_t)(int16_t)w << 8) : dsp_unpack(w);
            }
            if (f & DF_MWT) {
                uint16_t w = f & DF_NOFL ? (uint16_t)(shifted >> 8) : dsp_pack(shifted);
#ifdef AICA_DSP_JIT
                dsp_logged(addr);
#endif
                ram[addr] = (uint8_t)w;
                ram[addr + 1] = (uint8_t)(w >> 8);
                arm7_code_written(addr, 2);
            }
        }
        if (f & DF_ADRL) {
            dsp.adrs = p->shift == 3 ? (shifted >> 12) & 0xFFF : inputs >> 16;
        }
        if (f & DF_EWT) {
            dsp.efreg[p->ewa] += shifted >> 8;
        }
    }
    dsp.mdec--;
}

#ifdef AICA_DSP_JIT
/* the chunk's ring and outputs for the translated program, or 0 where the ring wraps or the code is in it */
static int dsp_chunk(void) {
    uint32_t r = reg16(0x2804), rbl = 8192u << ((r >> 13) & 3), start = (r & 0xFFF) << 11;
    uint32_t span = (dsp_table && rbl < 0x10000 ? 0x10000 : rbl) * 2;
    int e;
    if (dsp_made && dsp.rbl_mask != rbl - 1) {      /* the ring has another size: the program for it */
        dsp.rbl_mask = rbl - 1;
        dsp_words = (unsigned)aica_dsp_jit_make(prog, dsp_last, &dsp);
        dsp_made = dsp_words > 0;
        dsp_makes++;
    }
    if (!dsp_made || start < arm7_code_limit() || start + span > aica_ram_mask + 1) {
        return 0;
    }
    dsp.ring = ram + start;
    dsp_outs_n = 0;
    for (e = 0; e < 16; e++) {
        uint32_t ef = reg16(0x2000 + e * 4);
        int32_t lv = level_gain[(ef >> 8) & 15];
        if ((dsp_written >> e & 1) && lv) {
            dsp_outs[dsp_outs_n].e = (uint8_t)e;
            dsp_outs[dsp_outs_n].right = (ef & 0x10) != 0;
            dsp_outs[dsp_outs_n].lv = lv;
            dsp_outs[dsp_outs_n++].pan = pan_gain[ef & 15];
        }
    }
    return 1;
}

/* a sample of the translated program, added to l and r as aica_render's loop adds the outputs */
/* the translated program's outputs of n samples, from their rows into the mix: each clamped to the chip's 16 bits,
   by its level, and by its pan on one side */
static void dsp_outs_mix(int n) {
    int k, i;
    for (k = 0; k < dsp_outs_n; k++) {
        const int32_t* ef = lane[16 + dsp_outs[k].e];
        int32_t* const one = dsp_outs[k].right ? mix_l : mix_r;     /* the side with the level alone */
        int32_t* const two = dsp_outs[k].right ? mix_r : mix_l;
        int32_t lv = dsp_outs[k].lv, pan = dsp_outs[k].pan;
        i = 0;
#ifdef __ARM_NEON
        {
            const int32x4_t vlv = vdupq_n_s32(lv), vpan = vdupq_n_s32(pan);
            for (; i + 4 <= n; i += 4) {
                int32x4_t s = vshrq_n_s32(vmulq_s32(vmovl_s16(vqmovn_s32(vld1q_s32(ef + i))), vlv), 15);
                vst1q_s32(one + i, vaddq_s32(vld1q_s32(one + i), s));
                vst1q_s32(two + i, vaddq_s32(vld1q_s32(two + i), vshrq_n_s32(vmulq_s32(s, vpan), 15)));
            }
        }
#endif
        for (; i < n; i++) {
            int32_t s = clamp16(ef[i]) * lv >> 15;
            one[i] += s;
            two[i] += s * pan >> 15;
        }
    }
}

/* the translated program checked for the sample at `at` of the lanes, and its outputs into l and r */
static void dsp_fast_sample(const int32_t* mix, int at, int32_t* l, int32_t* r) {
    int k;
    dsp_check(mix, at);
    for (k = 0; k < dsp_outs_n; k++) {
        int32_t v = clamp16(dsp.efreg[dsp_outs[k].e]), sl, sr;    /* the chip's 16 bits, so the gains can't overflow */
        if (!v) {
            continue;
        }
        sl = sr = v * dsp_outs[k].lv >> 15;
        if (dsp_outs[k].right) {
            sr = sr * dsp_outs[k].pan >> 15;
        } else {
            sl = sl * dsp_outs[k].pan >> 15;
        }
        *l += sl;
        *r += sr;
    }
}
#endif

/* ---- the timers and the interrupts ---- */

static uint32_t scipd, mcipd, intreq;
static int timer_count[3], timer_sub[3];
static int timer_load[3] = { -1, -1, -1 };  /* written by the CPU in its run: set once the timers reach that time */
static int in_cpu;
static int timer_fast = 1;          /* CVS2_TIMERFAST=0: the timers counted a step at a time */

static void update_irq(void) {
    uint32_t p = reg16(0x289C) & scipd & 0x7FF;
    intreq = 0;
    if (p) {
        int i = __builtin_ctz(p);   /* the lowest raised */
        if (i > 7) {
            i = 7;
        }
        intreq = (reg16(0x28A8) >> i & 1) | (reg16(0x28AC) >> i & 1) << 1 | (reg16(0x28B0) >> i & 1) << 2;
    }
    arm7_set_fiq(intreq != 0);
}

static FILE* trace;                 /* CVS2_SNDTRACE: each register write, with the sample it came at */
static uint32_t trace_time;

static int timers_tick(int n) {
    int t, raised = 0;
    trace_time += (uint32_t)n;
    for (t = 0; t < 3; t++) {
        int shift = (reg16(0x2890 + t * 4) >> 8) & 7, prescale = 1 << shift;
        timer_sub[t] += n;
        if (timer_fast) {
            timer_count[t] += timer_sub[t] >> shift;   /* from at most 0xFF, each overflow back to 0 */
            timer_sub[t] &= prescale - 1;
            if (timer_count[t] > 0xFF) {
                timer_count[t] &= 0xFF;
                scipd |= 0x40u << t;
                mcipd |= 0x40u << t;
                raised = 1;
            }
            continue;
        }
        while (timer_sub[t] >= prescale) {
            timer_sub[t] -= prescale;
            if (++timer_count[t] > 0xFF) {
                timer_count[t] = 0;
                scipd |= 0x40u << t;
                mcipd |= 0x40u << t;
                raised = 1;
            }
        }
    }
    scipd |= 0x400;                 /* a sample has passed */
    if (raised || (reg16(0x289C) & 0x400)) {
        update_irq();
    }
    return raised;
}

/* the samples until a timer next overflows, up to n */
static int timers_next(int n) {
    int t;
    for (t = 0; t < 3; t++) {
        int prescale = 1 << ((reg16(0x2890 + t * 4) >> 8) & 7);
        int left = (0x100 - timer_count[t]) * prescale - timer_sub[t];
        n = left < n ? left : n;
    }
    return n > 0 ? n : 1;
}

/* the CPU for len samples, stopped at each timer's overflow. The handler runs at once, outside the samples' cycles:
   it reloads the tempo timer, so a tick lasts the timer's count whatever the CPU's rate. */
#define HANDLER_MAX 1024            /* cycles the handler may take at once */
static void run_cpu(int len) {
    int done = 0, cycles = cpu_debt, t;
    while (done < len) {
        int seg = timers_next(len - done), reached;
        if (!cpu_reset && cycles < (done + seg) * cpu_cycles) {
            in_cpu = 1;
            int ran = snd_drv_main((done + seg) * cpu_cycles - cycles, cpu_cycles);
            if (ran < 0) {
                ran = arm7_run((done + seg) * cpu_cycles - cycles);
            }
            cycles += ran;
            PROF_COUNT(PZ_SND_ARM, (uint32_t)ran);
            in_cpu = 0;
        }
        reached = cpu_reset ? done + seg : cycles / cpu_cycles;
        reached = reached < done + seg ? reached : done + seg;
        if (reached > done) {
            int raised = timers_tick(reached - done);
            done = reached;
            if (raised && !cpu_reset) {
                PROF_START(f);
                PERF(AICA_PERF_FIQ);
                if (!snd_drv_fiq()) {
                    arm7_run_fiq(HANDLER_MAX);
                }
                PERF(AICA_PERF_FIQ_END);
                PROF_STOP(PZ_SND_FIQ, f);
                PROF_COUNT(PZ_SND_FIQ, 1);
            }
        }
        for (t = 0; t < 3; t++) {
            if (timer_load[t] >= 0) {
                timer_count[t] = timer_load[t];
                timer_load[t] = -1;
            }
        }
    }
    cpu_debt = cpu_reset ? 0 : cycles - len * cpu_cycles;
}

/* ---- the registers ---- */

static uint32_t read_reg16(uint32_t off) {
    off &= 0x7FFE;
    if (ep_on) {                    /* what it reads of a channel is as the channel is now: its key bit, which goes
                                       when it ends, and its envelope and place by 280C */
        int c = off < 0x2000 ? ((off & 0x7F) == 0 ? (int)(off >> 7) : -1) :
                off == 0x2810 || off == 0x2814 ? (int)((reg16(0x280C) >> 8) & 63) : -1;
        if (c >= 0 && ep_done[c] < ep_at) {
            PERF_LAZY(channel_to(c, ep_at));
        }
    }
    if (off < 0x2000) {
        if ((off & 0x7F) == 0) {
            return reg16(off) & 0x7FFF;     /* KYONEX reads 0 */
        }
        return reg16(off);
    }
    switch (off) {
    case 0x2808: return 0x0900;             /* MIDI: nothing in, nothing out */
    case 0x2810: {
        int c = (reg16(0x280C) >> 8) & 63;
        CHANNEL* h = &ch[c];
        uint32_t v = (uint32_t)h->lp << 15 | (uint32_t)(h->eg_state & 3) << 13 | (uint32_t)(h->eg >> 16) << 3;
        if (reg16(0x280C) & 0x4000) {
            v = (v & 0xE000) | (uint32_t)(h->flv >> 16);
        }
        h->lp = 0;
        return v;
    }
    case 0x2814: return ch[(reg16(0x280C) >> 8) & 63].pos & 0xFFFF;
    case 0x2890: case 0x2894: case 0x2898:
        return (reg16(off) & 0x0700) | (uint32_t)timer_count[(off - 0x2890) / 4];
    case 0x28A0: return scipd;
    case 0x28B8: return mcipd;
    case 0x2D00: return intreq;
    default: return reg16(off);
    }
}

void (*aica_write_log)(uint32_t off, uint32_t v, uint32_t mask);
uint32_t aica_watch_gen;

static void write_reg16(uint32_t off, uint32_t v, uint32_t mask) {
    uint32_t old;
    off &= 0x7FFE;
    if (aica_write_log != NULL) {
        aica_write_log(off, v, mask);
    }
    if (trace != NULL) {
        uint32_t w[3] = { trace_time, off | mask << 16, v & mask };
        fwrite(w, sizeof w, 1, trace);
    }
    if (ep_on) {
        if (off < 0x2000) {         /* a channel's: the channel first as it was; a key on or off, all of them */
            if ((off & 0x7F) == 0 && (v & mask & 0x8000)) {
                PERF_LAZY(channels_to(ep_at));
            } else if (ep_done[off >> 7] < ep_at) {
                PERF_LAZY(channel_to((int)(off >> 7), ep_at));
            }
        } else if (off <= 0x2804 || off >= 0x3000) {    /* the outputs' levels, the volume, the DSP: the mix first */
            stretch_cut();
        }
    }
    old = reg16(off);
    v = (old & ~mask) | (v & mask);
    if (off < 0x2000 ? (off & 0x7F) == 0 || (off & 0x7F) == 0x08 : off == 0x280C) {
        aica_watch_gen++;
    }
    if (off == 0x28A0) {                    /* SCIPD: only the SH4's interrupt can be raised */
        scipd |= v & 0x20 & mask;
        update_irq();
        return;
    }
    if (off == 0x28A4) {                    /* SCIRE: clears what it names */
        scipd &= ~(v & mask);
        update_irq();
        return;
    }
    if (off == 0x28B8) {
        mcipd |= v & 0x20 & mask;
        return;
    }
    if (off == 0x28BC) {
        mcipd &= ~(v & mask);
        return;
    }
    reg[off] = (uint8_t)v;
    reg[off + 1] = (uint8_t)(v >> 8);
    if (off < 0x2000) {
        par_ok[off >> 7] = 0;
        if ((off & 0x7F) == 0 && (v & 0x8000)) {
            reg[off + 1] &= 0x7F;
            key_execute();
        }
        if (ep_on && (off & 0x7F) <= 0x04 && !ep_short) {
            /* where a channel's samples start: watched again when one keyed on starts outside what is watched,
               or this one's start has left it */
            int c = (int)(off >> 7);
            uint32_t sa = (CR(c, 0x00) & 0x7F) << 16 | CR(c, 0x04);
            if (ep_rewatch || (ch_on[c] && (sa < ep_sa[0] || sa > ep_sa[1]))) {
                watch_ram();
            }
        }
        return;
    }
    if (off >= 0x3000 && off < 0x3C00) {
        dsp_dirty = 1;
        return;
    }
    switch (off) {
    case 0x2890: case 0x2894: case 0x2898:
        if (!(mask & 0xFF)) {
            break;                          /* the prescale alone */
        }
        if (in_cpu) {
            timer_load[(off - 0x2890) / 4] = (int)(v & 0xFF);
            arm7_stop();
        } else {
            timer_count[(off - 0x2890) / 4] = (int)(v & 0xFF);
        }
        break;
    case 0x289C: case 0x28A8: case 0x28AC: case 0x28B0: case 0x2D04:
        update_irq();
        break;
    case 0x2C00:
        if ((v & 1) && !cpu_reset) {
            cpu_reset = 1;
        } else if (!(v & 1) && cpu_reset) {
            cpu_reset = 0;
            cpu_debt = 0;
            arm7_reset();
        }
        break;
    default:
        break;
    }
}

/* the sound CPU's side: the RAM in arm7.c, the registers from 0x800000 */
uint32_t aica_arm_read32(uint32_t a) {
    IO_COUNT();
    if ((a & 0xFFFF8000u) == 0x800000u) {
        return read_reg16(a & 0x7FFF);
    }
    return 0;
}

uint32_t aica_arm_read16(uint32_t a) {
    return aica_arm_read32(a & ~3u) >> (a & 2) * 8 & 0xFFFF;
}

uint32_t aica_arm_read8(uint32_t a) {
    IO_COUNT();
    if (a == 0x802D00u) {
        return intreq & 0xFF;       /* INTREQ, which the FIQ reads first */
    }
    if ((a & 0xFFFF8000u) == 0x800000u) {
        return read_reg16(a & 0x7FFE) >> (a & 1) * 8 & 0xFF;
    }
    return 0;
}

void aica_arm_write32(uint32_t a, uint32_t v) {
    IO_COUNT();
    if (aica_write_log == NULL && trace == NULL) {
        /* the two words the FIQ writes, each twice: as write_reg16 makes them */
        if (a == 0x8028A4u) {       /* SCIRE: clears what it names */
            scipd &= ~(v & 0xFFFF);
            update_irq();
            return;
        }
        if (a == 0x802894u) {       /* TIMER_B: its prescale and count */
            reg[0x2894] = (uint8_t)v;
            reg[0x2895] = (uint8_t)(v >> 8);
            if (in_cpu) {
                timer_load[1] = (int)(v & 0xFF);
                arm7_stop();
            } else {
                timer_count[1] = (int)(v & 0xFF);
            }
            return;
        }
    }
    if ((a & 0xFFFF8000u) == 0x800000u) {
        write_reg16(a & 0x7FFF, v, 0xFFFF);
    }
}

void aica_arm_write16(uint32_t a, uint32_t v) {
    IO_COUNT();
    if ((a & 0xFFFF8000u) == 0x800000u && !(a & 2)) {
        write_reg16(a & 0x7FFF, v, 0xFFFF);
    }
}

void aica_arm_write8(uint32_t a, uint32_t v) {
    IO_COUNT();
    if (a == 0x802D04u && aica_write_log == NULL && trace == NULL) {
        /* INTCLEAR, which the driver writes four times in each FIQ. Every change to what update_irq reads calls it,
           so it would find the line as it is, unless a reset of the CPU has dropped the line since */
        reg[0x2D04] = (uint8_t)v;
        if (arm7_fiq_line() != (intreq != 0)) {
            update_irq();
        }
        return;
    }
    if ((a & 0xFFFF8000u) == 0x800000u) {
        write_reg16(a & 0x7FFE, v << (a & 1) * 8, 0xFFu << (a & 1) * 8);
    }
}

void aica_arm_intclear(uint32_t v, int n) {
    int i;
    if (aica_write_log == NULL && trace == NULL) {
        for (i = 1; i < n; i++) {
            IO_COUNT();
        }
        n = 1;                      /* the same value again leaves all as the first left it */
    }
    for (i = 0; i < n; i++) {
        aica_arm_write8(0x802D04u, v);
    }
}

/* what the sound CPU's writes to the registers can change, kept and put back around a check */
struct AICA_STATE {
    uint8_t reg[sizeof reg];
    CHANNEL ch[64];
    uint8_t ch_on[64], par_ok[64];
    uint32_t scipd, mcipd, intreq;
    int timer_count[3], timer_sub[3], timer_load[3];
    int dsp_dirty, cpu_reset, cpu_debt;
};

AICA_STATE* aica_state_new(void) {
    return malloc(sizeof(AICA_STATE));
}

void aica_state_save(AICA_STATE* s) {
    if (ep_on) {
        stretch_cut();
    }
    memcpy(s->reg, reg, sizeof reg);
    memcpy(s->ch, ch, sizeof ch);
    memcpy(s->ch_on, ch_on, sizeof ch_on);
    memcpy(s->par_ok, par_ok, sizeof par_ok);
    s->scipd = scipd;
    s->mcipd = mcipd;
    s->intreq = intreq;
    memcpy(s->timer_count, timer_count, sizeof timer_count);
    memcpy(s->timer_sub, timer_sub, sizeof timer_sub);
    memcpy(s->timer_load, timer_load, sizeof timer_load);
    s->dsp_dirty = dsp_dirty;
    s->cpu_reset = cpu_reset;
    s->cpu_debt = cpu_debt;
}

void aica_state_load(const AICA_STATE* s) {
    if (ep_on) {
        stretch_cut();
    }
    aica_watch_gen++;
    memcpy(reg, s->reg, sizeof reg);
    memcpy(ch, s->ch, sizeof ch);
    memcpy(ch_on, s->ch_on, sizeof ch_on);
    memcpy(par_ok, s->par_ok, sizeof par_ok);
    scipd = s->scipd;
    mcipd = s->mcipd;
    intreq = s->intreq;
    memcpy(timer_count, s->timer_count, sizeof timer_count);
    memcpy(timer_sub, s->timer_sub, sizeof timer_sub);
    memcpy(timer_load, s->timer_load, sizeof timer_load);
    dsp_dirty = s->dsp_dirty;
    cpu_reset = s->cpu_reset;
    cpu_debt = s->cpu_debt;
}

/* the SH4's side */
uint8_t* aica_sh4_ptr(uint32_t addr) {
    return ram + (addr & 0x00FFFFFFu & aica_ram_mask);
}

uint32_t aica_ram_size(void) {
    return ram != NULL ? aica_ram_mask + 1 : 0;
}

uint32_t aica_sh4_read32(uint32_t addr) {
    addr &= 0x00FFFFFFu;
    if (addr >= 0x800000u) {
        uint32_t v;
        memcpy(&v, ram + ((addr - 0x800000u) & aica_ram_mask & ~3u), 4);
        return v;
    }
    if ((addr & 0xFF8000u) == 0x700000u) {
        return read_reg16(addr & 0x7FFF);
    }
    return 0;
}

void aica_sh4_write32(uint32_t addr, uint32_t v) {
    addr &= 0x00FFFFFFu;
    if (addr >= 0x800000u) {
        memcpy(ram + ((addr - 0x800000u) & aica_ram_mask & ~3u), &v, 4);
        arm7_code_written((addr - 0x800000u) & aica_ram_mask & ~3u, 4);
    } else if ((addr & 0xFF8000u) == 0x700000u) {
        write_reg16(addr & 0x7FFF, v, 0xFFFF);
    }
}

/* ---- the whole ---- */

int aica_init(int ram_8mb) {
    uint32_t size = ram_8mb ? 8u << 20 : 2u << 20;
    if (!tables_made) {
        make_tables();
        tables_made = 1;
    }
    /* the NAOMI's size for both, so that a switch either way finds it whole (a build with the Dreamcast's RAM alone
       has no switch) */
    /* with cache lines of its own, for a second CPU to make the sound (psp_audio.c) */
    if ((ram = host_keep_block((host_ram_size < SH4_RAM_SIZE ? size : 8u << 20) + 128)) == NULL) {
        return 0;
    }
    ram = (uint8_t*)(((uintptr_t)ram + 63) & ~(uintptr_t)63);
    aica_ram = ram;
    memset(ram, 0, size);
    memset(reg, 0, sizeof reg);
    memset(ch, 0, sizeof ch);
    memset(ch_on, 0, sizeof ch_on);
    memset(par_ok, 0, sizeof par_ok);
    memset(dsp.temp, 0, sizeof dsp.temp);
    memset(dsp.mems, 0, sizeof dsp.mems);
    dsp.frc = dsp.y = dsp.adrs = dsp.memval = 0;
    dsp.mdec = 0;
    dsp_dirty = 1;
    scipd = mcipd = intreq = 0;
    memset(timer_count, 0, sizeof timer_count);
    memset(timer_sub, 0, sizeof timer_sub);
    aica_ram_mask = size - 1;
    cpu_reset = 1;
    reg[0x2C00] = 1;
    arm7_reset();
    /* aica_set_lazy's: no stretch begun, nothing watched or kept */
    ep_at = ep_rewatch = 0;
    memset(ep_done, 0, sizeof ep_done);
    ep_sa[0] = ~0u;
    ep_sa[1] = 0;
    arm7_watch_ram(0, 0);
    kept_clear();
    return 1;
}

void aica_free(void) {
    ram = aica_ram = NULL;      /* host_keep_block's */
    aica_ram_mask = 0;
}

int aica_tracing(void) {
    return trace != NULL;
}

int aica_cpu_running(void) {
    return !cpu_reset;
}

void aica_run_cpu(int cycles) {
    if (!cpu_reset) {
#ifdef CVS2_PROF
        game_side = 1;
#endif
        arm7_run_interpreted(cycles);   /* the translated code is for the sound's own thread */
#ifdef CVS2_PROF
        game_side = 0;
#endif
    }
}

void aica_set_dsp_jit(int mode) {
    dsp_jit = mode;
    dsp_dirty = 1;
}

void aica_set_dsp(int on) {
    dsp_on = on;
}

/* the sound CPU's cycles a sample: the driver's main loop only polls between ticks */
void aica_set_cpu_rate(int cycles) {
    cpu_cycles = cycles > 0 ? cycles : CPU_CYCLES_PER_SAMPLE;
}

void aica_set_filter(int on) {
    filter_on = on;
}

void aica_set_half(int on) {
    half = on;
}

void aica_set_mix_fast(int on) {
    mix_fast = on;
}

void aica_set_mix_simd(int on) {
    mix_simd = on;
}

void aica_set_lazy(int on) {
    lazy = on;
    kept_clear();
}

void aica_set_timer_fast(int on) {
    timer_fast = on;
}

void aica_trace(const char* path) {
    trace = fopen(path, "wb");
}

void aica_set_chunk(int n) {
    chunk = n >= 1 && n <= CHUNK ? n : 16;
}

void aica_stats(AICA_STATS* s) {
    s->cpu_cycles = arm7_cycles();
    s->active_channels = last_active;
    s->dsp_steps = (unsigned)dsp_last;
}

/* the channels sounding and the DSP, for DOA2_SNDDBG */
void aica_dump(void (*log)(const char* fmt, ...)) {
    int c;
#ifdef AICA_DSP_JIT
    log("aica: dsp translated %d (%u times, %u words), running %d, %d outputs", dsp_made, dsp_makes, dsp_words,
        dsp_fast, dsp_outs_n);
#endif
    log("aica: mvol %u, dsp %d steps, rbp %X rbl %u, scieb %X scipd %X timers %X %X %X, pc %08X", reg16(0x2800) & 15,
        dsp_last, reg16(0x2804) & 0xFFF, (reg16(0x2804) >> 13) & 3, reg16(0x289C), scipd, reg16(0x2890),
        reg16(0x2894), reg16(0x2898), arm7_pc());
    {
        uint32_t rb = (reg16(0x2804) & 0xFFF) << 11, i, nz = 0, z6 = 0;
        for (i = 0; i < (8192u << ((reg16(0x2804) >> 13) & 3)) * 2; i += 2) {
            uint16_t w = (uint16_t)(ram[(rb + i) & aica_ram_mask] | ram[(rb + i + 1) & aica_ram_mask] << 8);
            nz += w != 0;
            z6 += (w & 0x7800) >= 0x5800;
        }
        log("  ring at %X: %u words not 0, %u with exponent >= 11; efreg %d %d %d %d", rb, nz, z6, dsp.efreg[0], dsp.efreg[1],
            dsp.efreg[2], dsp.efreg[3]);
        if (getenv("DOA2_DSPDUMP")) {
            for (i = 0; i < (uint32_t)dsp_last; i++) {
                uint32_t o = 0x3400 + i * 16;
                log("  step %3u: %04X %04X %04X %04X", i, reg16(o), reg16(o + 4), reg16(o + 8), reg16(o + 12));
            }
            for (i = 0; i < 64; i += 8) {
                log("  coef %2u: %04X %04X %04X %04X %04X %04X %04X %04X", i, reg16(0x3000 + i * 4),
                    reg16(0x3004 + i * 4), reg16(0x3008 + i * 4), reg16(0x300C + i * 4), reg16(0x3010 + i * 4),
                    reg16(0x3014 + i * 4), reg16(0x3018 + i * 4), reg16(0x301C + i * 4));
            }
            for (i = 0; i < 32; i += 8) {
                log("  madrs %2u: %04X %04X %04X %04X %04X %04X %04X %04X", i, reg16(0x3200 + i * 4),
                    reg16(0x3204 + i * 4), reg16(0x3208 + i * 4), reg16(0x320C + i * 4), reg16(0x3210 + i * 4),
                    reg16(0x3214 + i * 4), reg16(0x3218 + i * 4), reg16(0x321C + i * 4));
            }
        }
    }
    for (c = 0; c < 64; c++) {
        CHANNEL* h = &ch[c];
        if (!ch_on[c]) {
            continue;
        }
        log("  ch%02d pcms %u sa %06X lsa %04X lea %04X lp %u oct %d fns %03X tl %02X disdl %u pan %02X imxl %u isel %u "
            "eg %d/%03X ar %u d1 %u d2 %u rr %u dl %u pos %04X lpoff %u q %u flv %04X",
            c, (CR(c, 0) >> 7) & 3, (CR(c, 0) & 0x7F) << 16 | CR(c, 4), CR(c, 8), CR(c, 12), (CR(c, 0) >> 9) & 1,
            oct_of(c), CR(c, 0x18) & 0x3FF, CR(c, 0x28) >> 8, (CR(c, 0x24) >> 8) & 15, CR(c, 0x24) & 31,
            (CR(c, 0x20) >> 4) & 15, CR(c, 0x20) & 15, h->eg_state, h->eg >> 16, CR(c, 0x10) & 31,
            (CR(c, 0x10) >> 6) & 31, (CR(c, 0x10) >> 11) & 31, CR(c, 0x14) & 31, (CR(c, 0x14) >> 5) & 31, h->pos,
            (CR(c, 0x28) >> 5) & 1, CR(c, 0x28) & 31, h->flv >> 16);
    }
}

/* ---- a cheap reverb in the DSP's place, when it is off (CVS2_REVERB) ---- */

/* set to the arcade program's response, at half the rate; the Dreamcast loads no program, so it has none */

#define RV_SIZE 8192                /* one buffer for every delay, moving a word a step */
#define RV_HOLD (4 * 44100)         /* samples it runs after the last send */
enum {
    /* the delays, in steps of two samples */
    RV_PRE = 47, RV_AP1 = 71, RV_AP2 = 53, RV_AP3 = 189, RV_AP4 = 139,
    RV_C1 = 558, RV_C2 = 638, RV_C3 = 711, RV_C4 = 778, RV_OUTL = 112, RV_OUTR = 124,
    /* each one's newest word: after the one before, a word between */
    RV_E_PRE = RV_PRE + 1, RV_E_AP1 = RV_E_PRE + RV_AP1 + 1, RV_E_AP2 = RV_E_AP1 + RV_AP2 + 1,
    RV_E_AP3 = RV_E_AP2 + RV_AP3 + 1, RV_E_AP4 = RV_E_AP3 + RV_AP4 + 1, RV_E_C1 = RV_E_AP4 + RV_C1 + 1,
    RV_E_C2 = RV_E_C1 + RV_C2 + 1, RV_E_C3 = RV_E_C2 + RV_C3 + 1, RV_E_C4 = RV_E_C3 + RV_C4 + 1,
    RV_E_OUTL = RV_E_C4 + RV_OUTL + 1, RV_E_OUTR = RV_E_OUTL + RV_OUTR + 1
};
_Static_assert(RV_E_OUTR < RV_SIZE / 2, "the reverb's delays fit its buffer");
static int32_t rv_ring[RV_SIZE];
static int32_t rv_fb[4], rv_damp[4];
static int32_t rv_in[2], rv_l[2], rv_r[2];  /* the send's last odd and even samples; the last two steps' out */
static uint32_t rv_pos;
static int rv_on, rv_odd, rv_idle = RV_HOLD;

void aica_set_reverb(int on) {
    static const int len[4] = { RV_C1, RV_C2, RV_C3, RV_C4 };
    int k;
    rv_on = on;
    for (k = 0; k < 4; k++) {       /* the combs' gain for a decay of 1.5 s, Q12 */
        rv_fb[k] = (int32_t)(4096.0 * pow(10.0, -3.0 * len[k] / (1.5 * 22050)) + 0.5);
    }
}

/* an allpass of gain 5/8 whose delay ends at `end` from w; gives its output */
static inline int32_t rv_allpass(int32_t* w, int end, int len, int32_t s) {
    int32_t b = w[end - len];
    w[end] = s + (b >> 1) + (b >> 3);
    return b - s;
}

/* a comb of gain fb (Q12), a low-pass in its loop */
static inline int32_t rv_comb(int32_t* w, int end, int len, int32_t s, int32_t* damp, int32_t fb) {
    int32_t y = w[end - len];
    *damp = y + ((*damp - y) >> 4);
    w[end] = s + (*damp * fb >> 12);
    return y;
}

/* one step: the send (16 bits) in, the reverb's two sides out */
static void reverb_step(int32_t in, int32_t* l, int32_t* r) {
    int32_t* w = &rv_ring[rv_pos];
    int32_t d, s, c1, c2, c3, c4, sl, sr;
    in = in > 32767 ? 32767 : in < -32768 ? -32768 : in;     /* every sum below stays in 32 bits */
    d = w[RV_E_PRE - RV_PRE];
    w[RV_E_PRE] = in;
    s = rv_allpass(w, RV_E_AP1, RV_AP1, d);
    s = rv_allpass(w, RV_E_AP2, RV_AP2, s);
    s = rv_allpass(w, RV_E_AP3, RV_AP3, s);
    s = rv_allpass(w, RV_E_AP4, RV_AP4, s) >> 5;
    c1 = rv_comb(w, RV_E_C1, RV_C1, s, &rv_damp[0], rv_fb[0]);
    c2 = rv_comb(w, RV_E_C2, RV_C2, s, &rv_damp[1], rv_fb[1]);
    c3 = rv_comb(w, RV_E_C3, RV_C3, s, &rv_damp[2], rv_fb[2]);
    c4 = rv_comb(w, RV_E_C4, RV_C4, s, &rv_damp[3], rv_fb[3]);
    sl = rv_allpass(w, RV_E_OUTL, RV_OUTL, (c1 - c2 + c3 - c4) >> 2);   /* the sides */
    sr = rv_allpass(w, RV_E_OUTR, RV_OUTR, (c1 + c2 - c3 - c4) >> 2);
    d = (d >> 1) + (d >> 3);                                /* the echo, 5/8 */
    *l = d + sl + (sl >> 2) + (sl >> 3);                    /* the tail, 11/8 */
    *r = d + sr + (sr >> 2) + (sr >> 3);
    if (++rv_pos + RV_E_OUTR >= RV_SIZE) {
        memmove(rv_ring, &rv_ring[rv_pos], (RV_E_OUTR + 1) * sizeof rv_ring[0]);
        rv_pos = 0;
    }
}

/* the chunk's sends in, the reverb added to mix_l and mix_r */
static void reverb(int len) {
    int i;
    for (i = 0; i < len; i++) {
        int32_t in = sends[i];
        if (!rv_odd) {
            rv_in[1] = in;
            mix_l[i] += (rv_l[0] + rv_l[1]) >> 1;
            mix_r[i] += (rv_r[0] + rv_r[1]) >> 1;
        } else {
            mix_l[i] += rv_l[1];
            mix_r[i] += rv_r[1];
            rv_l[0] = rv_l[1];
            rv_r[0] = rv_r[1];
            reverb_step((rv_in[0] + 2 * rv_in[1] + in) >> 2, &rv_l[1], &rv_r[1]);
            rv_in[0] = in;
        }
        rv_odd ^= 1;
    }
}

static int32_t out_level(int32_t s) {
    return s > 32767 ? 32767 : s < -32768 ? -32768 : s;
}

/* the limiter (doa2.cfg's sound_limit, CVS2_SNDLIMIT; start.c), the Dreamcast's music in it (aica_render_with): the
   mix kept within 16 bits in place of the clamp, whose clipping is harsh where the game's loud voices overlap its
   music: the gain cut at once to what a sample needs, then let back up over about 0.1 s. A sample that needs no cut,
   with the gain back at one, is left as it is */
#define LIMIT_TOP 32767.0f
#define LIMIT_BACK (1.0f / 4410.0f)
static int limit_on;
static float limit_gain = 1.0f;

void aica_set_limit(int on) {
    limit_on = on;
    limit_gain = 1.0f;
}

int aica_limit(void) {
    return limit_on;
}

static void limit(int32_t* l, int32_t* r) {
    int32_t m = *l < 0 ? -*l : *l, mr = *r < 0 ? -*r : *r;
    m = mr > m ? mr : m;
    if (limit_gain >= 1.0f && m <= 32767) {
        return;
    }
    if ((float)m * limit_gain > LIMIT_TOP) {
        limit_gain = LIMIT_TOP / (float)m;
    }
    *l = (int32_t)((float)*l * limit_gain);
    *r = (int32_t)((float)*r * limit_gain);
    limit_gain += (1.0f - limit_gain) * LIMIT_BACK;
    if (limit_gain > 0.99999f) {
        limit_gain = 1.0f;
    }
}

/* the gain of a channel held as aica_held found it, i samples after its key off: its release as eg_step runs it */
int32_t aica_held_release(const AICA_HELD* h, int i) {
    int64_t eg = (int64_t)h->eg + (int64_t)h->rel * (i + 1);
    int32_t att;
    if (h->direct || eg >= 0x3FF << 16) {
        return 0;
    }
    att = (int32_t)(eg >> 16) + h->tl;
    return att >= 1024 ? 0 : att_gain[att];
}

/* a channel's gains once its envelope holds, from its registers: its key on, the attack, and decay 1 run as
   eg_step runs them until the level stops moving (decay 2 at rate 0, or decay 1 at rate 0). A host's own stream
   played as two of the channels would play it */
void aica_held(uint32_t r10, uint32_t r14, uint32_t r18, uint32_t r24, uint32_t r28, AICA_HELD* h) {
    int32_t eg = rate_of(r14, r18, r10 & 31) >= 62 ? 0 : 0x3FF << 16, att;
    int state = EG_ATTACK, i, disdl = (r24 >> 8) & 15, dipan = r24 & 31;
    if (!tables_made) {
        make_tables();
        tables_made = 1;
    }
    for (i = 0; i < AICA_RATE; i++) {
        if (state == EG_ATTACK) {
            eg -= (int32_t)attack_step[rate_of(r14, r18, r10 & 31)];
            if (eg <= 0) {
                eg = 0;
                state = EG_DECAY1;
            }
        } else if (state == EG_DECAY1) {
            uint32_t d = decay_step[rate_of(r14, r18, (r10 >> 6) & 31)];
            if (d == 0) {
                break;
            }
            eg += (int32_t)d;
            if (eg >= (int32_t)(((r14 >> 5) & 31) << 5) << 16) {
                state = EG_DECAY2;
            }
        } else if (decay_step[rate_of(r14, r18, (r10 >> 11) & 31)] == 0) {
            break;
        } else {
            eg += (int32_t)decay_step[rate_of(r14, r18, (r10 >> 11) & 31)];
        }
        if (eg >= 0x3FF << 16) {
            eg = 0x3FF << 16;
            break;
        }
    }
    att = (eg >> 16) + (int32_t)(((r28 >> 8) & 0xFF) << 2);
    h->g = (r28 & 0x40) ? 0x8000 : att >= 1024 ? 0 : att_gain[att];
    h->eg = eg;
    h->rel = (int32_t)decay_step[rate_of(r14, r18, r14 & 31)];
    h->tl = (int32_t)(((r28 >> 8) & 0xFF) << 2);
    h->direct = (r28 & 0x40) != 0;
    h->gl = h->gr = level_gain[disdl];
    if (dipan & 0x10) {
        h->gr = h->gr * pan_gain[dipan & 15] >> 15;
    } else {
        h->gl = h->gl * pan_gain[dipan & 15] >> 15;
    }
}

static int16_t* ep_out;
static const int16_t* ep_add;
static int32_t ep_mvol;

/* the mix's n samples put out: with the host's own stream, by the master volume g, through the limiter, clamped */
static void last_mix(int16_t* out, int n, const int16_t* add, int32_t g) {
    int i = 0;
#ifdef __ARM_NEON
    /* eight at a time, where the limiter has nothing to do with them (it changes nothing then, itself included) */
    const int32x2_t vg = vdup_n_s32(g);
    for (; i + 8 <= n; i += 8) {
        int32x4_t l0 = vld1q_s32(mix_l + i), l1 = vld1q_s32(mix_l + i + 4);
        int32x4_t r0 = vld1q_s32(mix_r + i), r1 = vld1q_s32(mix_r + i + 4);
        int16x8x2_t o;
        if (add != NULL) {
            int16x8x2_t a = vld2q_s16(add + i * 2);
            l0 = vaddq_s32(l0, vmovl_s16(vget_low_s16(a.val[0])));
            l1 = vaddq_s32(l1, vmovl_s16(vget_high_s16(a.val[0])));
            r0 = vaddq_s32(r0, vmovl_s16(vget_low_s16(a.val[1])));
            r1 = vaddq_s32(r1, vmovl_s16(vget_high_s16(a.val[1])));
        }
        if (g != 0x8000) {          /* a gain of one changes nothing */
            l0 = vcombine_s32(vshrn_n_s64(vmull_s32(vget_low_s32(l0), vg), 15), vshrn_n_s64(vmull_s32(vget_high_s32(l0), vg), 15));
            l1 = vcombine_s32(vshrn_n_s64(vmull_s32(vget_low_s32(l1), vg), 15), vshrn_n_s64(vmull_s32(vget_high_s32(l1), vg), 15));
            r0 = vcombine_s32(vshrn_n_s64(vmull_s32(vget_low_s32(r0), vg), 15), vshrn_n_s64(vmull_s32(vget_high_s32(r0), vg), 15));
            r1 = vcombine_s32(vshrn_n_s64(vmull_s32(vget_low_s32(r1), vg), 15), vshrn_n_s64(vmull_s32(vget_high_s32(r1), vg), 15));
        }
        if (limit_on) {
            int32x4_t m = vmaxq_s32(vmaxq_s32(vabsq_s32(l0), vabsq_s32(l1)), vmaxq_s32(vabsq_s32(r0), vabsq_s32(r1)));
            int32x2_t m2 = vmax_s32(vget_low_s32(m), vget_high_s32(m));
            if (!(limit_gain >= 1.0f) || vget_lane_s32(vpmax_s32(m2, m2), 0) > 32767) {
                int32_t l[8], r[8];
                int k;
                vst1q_s32(l, l0);
                vst1q_s32(l + 4, l1);
                vst1q_s32(r, r0);
                vst1q_s32(r + 4, r1);
                for (k = 0; k < 8; k++) {
                    limit(&l[k], &r[k]);
                    out[(i + k) * 2] = (int16_t)out_level(l[k]);
                    out[(i + k) * 2 + 1] = (int16_t)out_level(r[k]);
                }
                continue;
            }
        }
        o.val[0] = vcombine_s16(vqmovn_s32(l0), vqmovn_s32(l1));
        o.val[1] = vcombine_s16(vqmovn_s32(r0), vqmovn_s32(r1));
        vst2q_s16(out + i * 2, o);
    }
#endif
    for (; i < n; i++) {
        int32_t l = mix_l[i], r = mix_r[i];
        if (add != NULL) {
            l += add[i * 2];
            r += add[i * 2 + 1];
        }
        /* the master volume in 64 bits: the channels' sum can pass 16 bits many times over, and in 32 its product
           with a gain of one (0x8000) wrapped past 65535, a loud moment turned into full-scale clicks */
        l = (int32_t)((int64_t)l * g >> 15);
        r = (int32_t)((int64_t)r * g >> 15);
        if (limit_on) {
            limit(&l, &r);
        }
        out[i * 2] = (int16_t)out_level(l);
        out[i * 2 + 1] = (int16_t)out_level(r);
    }
}

/* the stretch's channels made to its end, and its samples put out: the DSP, the host's own stream, the master
   volume, the limiter and the clamp */
static void stretch_end(void) {
    int len = ep_at, i, c, k, used[16], nu = 0;
    int32_t in[16];
    int16_t* out = ep_out;
    const int16_t* add = ep_add;
    unsigned active = 0;
    PROF_START(t);
    if (len == 0) {
        return;
    }
    for (c = 0; c < 64; c++) {
        if (ch_on[c]) {
            channel_to(c, len);
            active++;
        }
    }
    last_active = active;
    PERF(AICA_PERF_MIX_END);
    PROF_STOP(PZ_SND_CHANNELS, t);
    PROF_COUNT(PZ_SND_CHANNELS, active);
    if (dsp_dirty) {
        dsp_scan();
    }
    if (sends_on && (sent || rv_idle < RV_HOLD)) {
        reverb(len);
        rv_idle = sent ? 0 : rv_idle + len;
        if (rv_idle >= RV_HOLD) {
            memset(rv_ring, 0, sizeof rv_ring);
            memset(rv_damp, 0, sizeof rv_damp);
            rv_l[0] = rv_l[1] = rv_r[0] = rv_r[1] = 0;
        }
    }
#ifdef AICA_DSP_JIT
    dsp_fast = dsp_on && dsp_last && dsp_chunk();
#endif
    memset(in, 0, sizeof in);
    for (k = 0; k < 16; k++) {
        if (lanes >> k & 1) {
            used[nu++] = k;
        }
    }
    i = 0;
#ifdef AICA_DSP_JIT
    if (dsp_fast && dsp_jit != 2) {     /* the translated program over all the samples, then its outputs */
        aica_dsp_jit_run(&dsp, lane[0], len);
        dsp_outs_mix(len);
        i = len;
    }
#endif
    /* else the DSP's outputs into the mix, a sample at a time */
    for (; i < len && dsp_on && dsp_last; i++) {
        int32_t l = 0, r = 0;
        for (k = 0; k < nu; k++) {
            in[used[k]] = lane[used[k]][i];
        }
#ifdef AICA_DSP_JIT
        if (dsp_fast) {
            dsp_fast_sample(in, i, &l, &r);
        } else
#endif
        {
            int e;
            dsp_sample(in);
            for (e = 0; e < 16; e++) {
                uint32_t ef = reg16(0x2000 + e * 4);
                int32_t lv = level_gain[(ef >> 8) & 15], sl, sr;
                if (!lv || !dsp.efreg[e]) {
                    continue;
                }
                sl = sr = clamp16(dsp.efreg[e]) * lv >> 15;     /* as dsp_fast_sample */
                if (ef & 0x10) {
                    sr = sr * pan_gain[ef & 15] >> 15;
                } else {
                    sl = sl * pan_gain[ef & 15] >> 15;
                }
                l += sl;
                r += sr;
            }
        }
        mix_l[i] += l;
        mix_r[i] += r;
    }
    last_mix(out, len, add, level_gain[ep_mvol]);
    ep_out = out + len * 2;
    ep_add = add != NULL ? add + len * 2 : NULL;
    /* empty for the next */
    memset(mix_l, 0, (size_t)len * sizeof mix_l[0]);
    memset(mix_r, 0, (size_t)len * sizeof mix_r[0]);
    for (k = 0; k < nu; k++) {
        memset(lane[used[k]], 0, (size_t)len * sizeof lane[0][0]);
    }
    lanes = 0;
    if (sends_on) {
        memset(sends, 0, (size_t)len * sizeof sends[0]);
    }
    sent = 0;
    memset(ep_done, 0, sizeof ep_done);
    ep_at = 0;
}

/* add: the host's own stream (the Dreamcast's ADX music, as its two AICA channels play it), or NULL: mixed among
   the channels, before the master volume, the limiter and the clamp */
void aica_render_with(int16_t* out, int n, const int16_t* add) {
    ep_out = out;
    ep_add = add;
    while (n > 0) {
        int len = n < chunk ? n : chunk;
        PROF_START(a);
        PERF(AICA_PERF_CHUNK);
        if (ep_at == 0) {           /* a stretch begins: what holds for all of it */
            ep_mvol = reg16(0x2800) & 15;
            mixs_on = dsp_on || !mix_fast;
            sends_on = rv_on && !dsp_on && dsp_last;
            ep_short = !(lazy & 1) || rv_on;
        }
        aica_watch_gen++;           /* the channels move on in each chunk's mix */
        if (!ep_short) {
            ep_on = 1;
            watch_ram();
        }
        run_cpu(len);
        ep_on = 0;
        arm7_watch_ram(0, 0);
        PERF(AICA_PERF_ARM_END);
        PROF_STOP(PZ_SND_ARM, a);
        ep_at += len;
        n -= len;
        if (ep_short || dsp_dirty || n == 0 || ep_at + chunk > CHUNK) {
            stretch_end();
        }
    }
}

void aica_render(int16_t* out, int n) {
    aica_render_with(out, n, NULL);
}
