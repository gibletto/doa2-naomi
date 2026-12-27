/*
 * nl_neon.c  The parameters' loops in NEON: see nl_neon.h. In single precision where nl_obj.c sums in double, so a last
 * bit may differ; what is made here is only drawn
 */

#include "nl_neon.h"
#include "rd_list.h"

#ifdef NL_NEON

#include <arm_neon.h>

int nl_neon = 1;

/* four rows of four turned to columns */
static inline float32x4x4_t turned(float32x4_t a, float32x4_t b, float32x4_t c, float32x4_t d) {
    float32x4x2_t x = vtrnq_f32(a, b), y = vtrnq_f32(c, d);
    float32x4x4_t o;
    o.val[0] = vcombine_f32(vget_low_f32(x.val[0]), vget_low_f32(y.val[0]));
    o.val[1] = vcombine_f32(vget_low_f32(x.val[1]), vget_low_f32(y.val[1]));
    o.val[2] = vcombine_f32(vget_high_f32(x.val[0]), vget_high_f32(y.val[0]));
    o.val[3] = vcombine_f32(vget_high_f32(x.val[1]), vget_high_f32(y.val[1]));
    return o;
}

static inline float32x4_t row4(const uint8_t* r) {
    return vreinterpretq_f32_u32(vld1q_u32((const uint32_t*)r));
}

void nl_neon_turn(const uint8_t* const* own, int n, const MTX* m, const float* box, NL_PLACE* o, uint8_t* past) {
    const float32x4_t m0 = vld1q_f32(m->m[0]), m1 = vld1q_f32(m->m[1]), m2 = vld1q_f32(m->m[2]), m3 = vld1q_f32(m->m[3]);
    const float32x4_t x0 = vdupq_n_f32(box[0]), y0 = vdupq_n_f32(box[1]), x1 = vdupq_n_f32(box[2]), y1 = vdupq_n_f32(box[3]);
    const uint32x4_t b0 = vdupq_n_u32(1), b1 = vdupq_n_u32(2), b2 = vdupq_n_u32(4), b3 = vdupq_n_u32(8);
    int i;
    for (i = 0; i < n; i += 4) {
        const uint8_t *ra = own[i], *rb = i + 1 < n ? own[i + 1] : ra, *rc = i + 2 < n ? own[i + 2] : ra,
                      *rd = i + 3 < n ? own[i + 3] : ra;
        float32x4x4_t r, q;
        float32x4_t w, z;
        uint32x4_t p;
        if (i + 8 < n) {
            __builtin_prefetch(own[i + 8]);
            __builtin_prefetch(own[i + 7]);
            __builtin_prefetch(own[i + 6]);
            __builtin_prefetch(own[i + 5]);
        }
        r = turned(row4(ra), row4(rb), row4(rc), row4(rd));
        w = vmlaq_lane_f32(vdupq_lane_f32(vget_low_f32(m3), 0), r.val[0], vget_low_f32(m0), 0);
        w = vmlaq_lane_f32(vmlaq_lane_f32(w, r.val[1], vget_low_f32(m1), 0), r.val[2], vget_low_f32(m2), 0);
        q.val[1] = vmlaq_lane_f32(vdupq_lane_f32(vget_low_f32(m3), 1), r.val[0], vget_low_f32(m0), 1);
        q.val[1] = vmlaq_lane_f32(vmlaq_lane_f32(q.val[1], r.val[1], vget_low_f32(m1), 1), r.val[2], vget_low_f32(m2), 1);
        q.val[2] = vmlaq_lane_f32(vdupq_lane_f32(vget_high_f32(m3), 0), r.val[0], vget_high_f32(m0), 0);
        q.val[2] = vmlaq_lane_f32(vmlaq_lane_f32(q.val[2], r.val[1], vget_high_f32(m1), 0), r.val[2], vget_high_f32(m2), 0);
        z = vrecpeq_f32(w);
        z = vmulq_f32(z, vrecpsq_f32(w, z));
        z = vmulq_f32(z, vrecpsq_f32(w, z));
        q.val[0] = w;
        q.val[1] = vmulq_f32(q.val[1], z);
        q.val[2] = vmulq_f32(q.val[2], z);
        q.val[3] = z;
        p = vandq_u32(vcltq_f32(q.val[1], x0), b0);
        p = vorrq_u32(p, vandq_u32(vcltq_f32(q.val[2], y0), b1));
        p = vorrq_u32(p, vandq_u32(vcgtq_f32(q.val[1], x1), b2));
        p = vorrq_u32(p, vandq_u32(vcgtq_f32(q.val[2], y1), b3));
        vst4q_f32(&o[i].w, q);
        {
            uint8x8_t s = vmovn_u16(vcombine_u16(vmovn_u32(p), vdup_n_u16(0)));
            vst1_lane_u32((uint32_t*)&past[i], vreinterpret_u32_u8(s), 0);
        }
    }
}

#define CORNERS 256

/* the areas of four: twice each, by its corners a, b and c */
static inline float32x4_t area4(float32x4x2_t a, float32x4x2_t next) {
    float32x4_t x = a.val[0], y = a.val[1];
    float32x4_t bx = vsubq_f32(vextq_f32(x, next.val[0], 1), x), by = vsubq_f32(vextq_f32(y, next.val[1], 1), y);
    float32x4_t cx = vsubq_f32(vextq_f32(x, next.val[0], 2), x), cy = vsubq_f32(vextq_f32(y, next.val[1], 2), y);
    return vmlsq_f32(vmulq_f32(bx, cy), by, cx);
}

/* no pixel's centre between them, up or down or across, a thirty-second of a pixel allowed; *few: at most two each way, so that
   nl_neon_no_centre can tell. Past the screen it says nothing of use */
static inline uint32x4_t between4(float32x4x2_t a, float32x4x2_t next, uint32x4_t* few) {
    const float32x4_t low = vdupq_n_f32(4096.0f - 0.5f - 1.0f / 32), high = vdupq_n_f32(4096.0f - 0.5f + 1.0f / 32);
    int32x4_t n[2];
    int k;
    for (k = 0; k < 2; k++) {
        float32x4_t v = a.val[k], b = vextq_f32(v, next.val[k], 1), c = vextq_f32(v, next.val[k], 2);
        float32x4_t lo = vminq_f32(vminq_f32(v, b), c), hi = vmaxq_f32(vmaxq_f32(v, b), c);
        n[k] = vsubq_s32(vcvtq_s32_f32(vaddq_f32(hi, high)), vcvtq_s32_f32(vaddq_f32(lo, low)));
    }
    *few = vcleq_s32(vmaxq_s32(n[0], n[1]), vdupq_n_s32(2));
    return vceqq_s32(vminq_s32(n[0], n[1]), vdupq_n_s32(0));
}

/* what a side adds up to at the four centres, and what is allowed for it */
static inline float32x4_t side4(float32x2_t from, float32x2_t a, float32x2_t b, float32x4_t* spare) {
    static const float right[4] = { 0, 1, 0, 1 }, down[4] = { 0, 0, 1, 1 };
    float32x2_t d = vsub_f32(b, a), r = vsub_f32(from, a), size = vabs_f32(d);
    float32x4_t x = vaddq_f32(vdupq_lane_f32(r, 0), vld1q_f32(right)), y = vaddq_f32(vdupq_lane_f32(r, 1), vld1q_f32(down));
    *spare = vdupq_lane_f32(vmul_n_f32(vpadd_f32(size, size), 1.0f / 32), 0);
    return vmlsq_lane_f32(vmulq_lane_f32(y, d, 0), x, d, 1);
}

int nl_neon_no_centre(const NL_PLACE* pa, const NL_PLACE* pb, const NL_PLACE* pc) {
    float32x2_t a = vld1_f32(&pa->x), b = vld1_f32(&pb->x), c = vld1_f32(&pc->x), lo = vmin_f32(vmin_f32(a, b), c), from;
    float32x4_t s[3], t[3], least, most;
    uint32x4_t in;
    uint32x2_t any;
    from = vcvt_f32_s32(vsub_s32(vcvt_s32_f32(vadd_f32(lo, vdup_n_f32(4096.0f - 0.5f - 1.0f / 32))), vdup_n_s32(4095)));
    from = vadd_f32(from, vdup_n_f32(0.5f));
    s[0] = side4(from, a, b, &t[0]), s[1] = side4(from, b, c, &t[1]), s[2] = side4(from, c, a, &t[2]);
    /* within all three, whichever way it turns */
    least = vminq_f32(vminq_f32(vaddq_f32(s[0], t[0]), vaddq_f32(s[1], t[1])), vaddq_f32(s[2], t[2]));
    most = vmaxq_f32(vmaxq_f32(vsubq_f32(s[0], t[0]), vsubq_f32(s[1], t[1])), vsubq_f32(s[2], t[2]));
    in = vorrq_u32(vcgeq_f32(least, vdupq_n_f32(0.0f)), vcleq_f32(most, vdupq_n_f32(0.0f)));
    any = vorr_u32(vget_low_u32(in), vget_high_u32(in));
    return vget_lane_u32(vpmax_u32(any, any), 0) == 0;
}

void nl_neon_corners(const NL_PLACE* p, const uint8_t* past, const uint16_t* idx, int n, uint8_t* code) {
    const float32x4_t least = vdupq_n_f32((float)RD_CULL_VAL), other = vdupq_n_f32(-(float)RD_CULL_VAL);
    const uint8x8_t c1 = vdup_n_u8(NL_LESS), c2 = vdup_n_u8(NL_MORE), c4 = vdup_n_u8(NL_PAST), c8 = vdup_n_u8(NL_FEW);
    float xy[2 * CORNERS + 32];
    uint8_t out[CORNERS + 16];
    int from, i;
    for (from = 0; from < n; from += CORNERS) {
        const uint16_t* k = idx + from;
        int m = n - from < CORNERS ? n - from : CORNERS, all = n - from < m + 8 ? n - from : m + 8;
        float32x4x2_t a;
        uint8x8_t o;
        for (i = 0; i < all; i++) {
            vst1_f32(&xy[2 * i], vld1_f32(&p[k[i]].x));
            out[i] = past[k[i]];
        }
        a = vld2q_f32(xy), o = vld1_u8(out);
        for (i = 0; i < m; i += 8) {
            float32x4x2_t b = vld2q_f32(xy + 2 * i + 8), c = vld2q_f32(xy + 2 * i + 16);
            uint8x8_t next = vld1_u8(out + i + 8);
            float32x4_t d0 = area4(a, b), d1 = area4(b, c);
            uint8x8_t less = vmovn_u16(vcombine_u16(vmovn_u32(vcltq_f32(d0, least)), vmovn_u32(vcltq_f32(d1, least))));
            uint8x8_t more = vmovn_u16(vcombine_u16(vmovn_u32(vcgtq_f32(d0, other)), vmovn_u32(vcgtq_f32(d1, other))));
            uint8x8_t o1 = vext_u8(o, next, 1), o2 = vext_u8(o, next, 2), any = vorr_u8(vorr_u8(o, o1), o2);
            uint8x8_t side = vand_u8(vand_u8(o, o1), o2);
            uint32x4_t f0, f1, n0 = between4(a, b, &f0), n1 = between4(b, c, &f1);
            uint8x8_t none = vmovn_u16(vcombine_u16(vmovn_u32(n0), vmovn_u32(n1)));
            uint8x8_t few = vbic_u8(vmovn_u16(vcombine_u16(vmovn_u32(f0), vmovn_u32(f1))), vtst_u8(any, any));
            none = vorr_u8(vbic_u8(none, vtst_u8(any, any)), vtst_u8(side, side));
            none = vorr_u8(vand_u8(none, c4), vand_u8(few, c8));
            vst1_u8(code + from + i, vorr_u8(vorr_u8(vand_u8(less, c1), vand_u8(more, c2)), none));
            a = c, o = next;
        }
    }
}

void nl_neon_put(NL_TV* o, const NL_TV* made, const uint16_t* at, int n) {
    int i;
    for (i = 0; i < n; i++) {
        const uint32_t* m = (const uint32_t*)&made[at[i]];
        uint32x4_t a = vld1q_u32(m), b = vld1q_u32(m + 4);
        vst1q_u32((uint32_t*)&o[i], a);
        vst1q_u32((uint32_t*)&o[i] + 4, b);
    }
}

/* 0 to 1 as a byte, cut off */
static inline uint32x4_t byte4(float32x4_t f) {
    f = vminq_f32(vmaxq_f32(f, vdupq_n_f32(0.0f)), vdupq_n_f32(1.0f));
    return vcvtq_u32_f32(vmulq_f32(f, vdupq_n_f32(255.0f)));
}

static inline uint32x4_t argb4(uint32x4_t a, float32x4_t r, float32x4_t g, float32x4_t b) {
    uint32x4_t c = byte4(b);
    c = vsliq_n_u32(c, byte4(g), 8);
    c = vsliq_n_u32(c, byte4(r), 16);
    return vsliq_n_u32(c, a, 24);
}

/* four vertices: their places with the parameter's word for the depth, their texels and colours */
static inline void put4(NL_TV* made, const NL_PLACE* p, const uint16_t* k, float32x4_t u, float32x4_t v, uint32x4_t base,
                        uint32x4_t offset) {
    static const uint32_t words[8] = { 0xFFFFFFFF, 0, 0, 0, 0xE0000000, 0, 0, 0 };
    const uint32x4_t mask = vld1q_u32(words), head = vld1q_u32(words + 4);
    float32x4x4_t t = turned(u, v, vreinterpretq_f32_u32(base), vreinterpretq_f32_u32(offset));
#define PUT1(i) \
    vst1q_u32(&made[k[i]].pcw, vbslq_u32(mask, head, vreinterpretq_u32_f32(vld1q_f32(&p[k[i]].w)))); \
    vst1q_u32((uint32_t*)&made[k[i]].u, vreinterpretq_u32_f32(t.val[i]));
    PUT1(0) PUT1(1) PUT1(2) PUT1(3)
#undef PUT1
}

#define STEP 64

/* the last four filled up with the first of them */
static inline const uint16_t* four(const uint16_t* want, int i, int n, uint16_t* k) {
    int j;
    if (i + 4 <= n) {
        return &want[i];
    }
    for (j = 0; j < 4; j++) {
        k[j] = want[i + j < n ? i + j : i];
    }
    return k;
}

static inline float32x4_t texel_v(const uint8_t* const* own, const uint16_t* k) {
    float32x4_t v = vdupq_n_f32(0.0f);
    v = vld1q_lane_f32((const float*)(own[k[0]] + 28), v, 0);
    v = vld1q_lane_f32((const float*)(own[k[1]] + 28), v, 1);
    v = vld1q_lane_f32((const float*)(own[k[2]] + 28), v, 2);
    return vld1q_lane_f32((const float*)(own[k[3]] + 28), v, 3);
}

void nl_neon_lit(const NL_LIGHT* l, const uint8_t* const* own, const uint16_t* want, int n, const NL_PLACE* p, NL_TV* made) {
    float bright[STEP], shine[STEP], u[STEP], v[STEP];
    int32_t at[STEP];
    const float32x4_t zero = vdupq_n_f32(0.0f);
    const uint32x4_t a = byte4(vdupq_n_f32(l->face[0])), oa = byte4(vdupq_n_f32(l->face_offset[0]));
    int from, i;
    for (from = 0; from < n; from += STEP) {
        int m = n - from < STEP ? n - from : STEP;
        uint16_t spare[4];
        for (i = 0; i < m; i += 4) {
            const uint16_t* k = four(want, from + i, n, spare);
            /* the normal and u */
            float32x4x4_t r = turned(row4(own[k[0]] + 12), row4(own[k[1]] + 12), row4(own[k[2]] + 12), row4(own[k[3]] + 12));
            vst1q_f32(&u[i], r.val[3]);
            vst1q_f32(&v[i], texel_v(own, k));
            if (!l->lit) {
                continue;
            }
            float32x4_t d = vmulq_n_f32(r.val[0], l->light[0]);
            d = vmlaq_n_f32(vmlaq_n_f32(d, r.val[1], l->light[1]), r.val[2], l->light[2]);
            vst1q_f32(&bright[i], vaddq_f32(vdupq_n_f32(l->ambient), vmaxq_f32(d, zero)));
            if (l->shine != NULL) {
                float32x4_t s = vmulq_n_f32(r.val[0], l->specular[0]);
                int32x4_t t;
                s = vmlaq_n_f32(vmlaq_n_f32(s, r.val[1], l->specular[1]), r.val[2], l->specular[2]);
                t = vminq_s32(vsubq_s32(vcvtq_s32_f32(s), vdupq_n_s32(309)), vdupq_n_s32(127));
                /* below 1: none */
                vst1q_s32(&at[i], vbslq_s32(vcgtq_f32(d, zero), t, vdupq_n_s32(0)));
            }
        }
        if (l->lit && l->shine != NULL) {
            const uint32_t* t = (const uint32_t*)l->shine;
            /* those that fill up the last four too: they are written over the first of them */
            for (i = 0; i < ((m + 3) & ~3); i++) {
                ((uint32_t*)shine)[i] = at[i] > 0 ? t[at[i]] : 0;
            }
        }
        for (i = 0; i < m; i += 4) {
            const uint16_t* k = four(want, from + i, n, spare);
            float32x4_t b = vdupq_n_f32(1.0f), o = zero;
            if (l->lit) {
                b = vld1q_f32(&bright[i]);
                if (l->shine != NULL) {
                    o = vld1q_f32(&shine[i]);
                }
                if (l->satu) {
                    o = vmlaq_n_f32(o, vaddq_f32(b, vdupq_n_f32(l->satu_from)), l->satu_scale);
                }
                b = vminq_f32(vmaxq_f32(b, zero), vdupq_n_f32(1.0f));
                o = vminq_f32(vmaxq_f32(o, zero), vdupq_n_f32(1.0f));
            }
            put4(made, p, k, vld1q_f32(&u[i]), vld1q_f32(&v[i]),
                 argb4(a, vmulq_n_f32(b, l->face[1]), vmulq_n_f32(b, l->face[2]), vmulq_n_f32(b, l->face[3])),
                 argb4(oa, vmulq_n_f32(o, l->face_offset[1]), vmulq_n_f32(o, l->face_offset[2]), vmulq_n_f32(o, l->face_offset[3])));
        }
    }
}

void nl_neon_colored(const NL_LIGHT* l, const uint8_t* const* own, const uint16_t* want, int n, const NL_PLACE* p, NL_TV* made) {
    const uint32x4_t low = vdupq_n_u32(255);
    const float k255 = 1.0f / 255.0f;
    int i;
    for (i = 0; i < n; i += 4) {
        uint16_t spare[4];
        const uint16_t* k = four(want, i, n, spare);
        /* the packed normal, the two colours, u */
        float32x4x4_t r = turned(row4(own[k[0]] + 12), row4(own[k[1]] + 12), row4(own[k[2]] + 12), row4(own[k[3]] + 12));
        uint32x4_t c = vreinterpretq_u32_f32(r.val[1]), offset = vdupq_n_u32(0);
        if (l->as_is) {
            if (l->offset) {
                offset = vreinterpretq_u32_f32(r.val[2]);
            }
        } else {
            int32x4_t t = vreinterpretq_s32_f32(r.val[0]);
            float32x4_t nx = vcvtq_f32_s32(vshrq_n_s32(vshlq_n_s32(t, 8), 24));
            float32x4_t ny = vcvtq_f32_s32(vshrq_n_s32(vshlq_n_s32(t, 16), 24));
            float32x4_t nz = vcvtq_f32_s32(vshrq_n_s32(vshlq_n_s32(t, 24), 24));
            uint32x4_t lit = vcgtq_s32(vshrq_n_s32(t, 24), vdupq_n_s32(0));
            float32x4_t d = vmulq_n_f32(nx, l->light[0]), f;
            uint32x4_t a;
            d = vmlaq_n_f32(vmlaq_n_f32(d, ny, l->light[1]), nz, l->light[2]);
            f = vmlaq_n_f32(vdupq_n_f32(l->ambient), vmaxq_f32(d, vdupq_n_f32(0.0f)), 0x1.020408p-7f);
            f = vbslq_f32(lit, f, vdupq_n_f32(1.0f));
            a = byte4(vmulq_n_f32(vmulq_n_f32(vcvtq_f32_u32(vshrq_n_u32(c, 24)), k255), l->trnsl));
#define CHANNEL(shift, i) \
    vmulq_f32(vmulq_n_f32(vmulq_n_f32(vcvtq_f32_u32(vandq_u32(vshrq_n_u32(c, shift), low)), k255), l->fade[i]), f)
            c = argb4(a, CHANNEL(16, 0), CHANNEL(8, 1), vmulq_f32(vmulq_n_f32(vmulq_n_f32(vcvtq_f32_u32(vandq_u32(c, low)), k255), l->fade[2]), f));
#undef CHANNEL
        }
        put4(made, p, k, r.val[3], texel_v(own, k), c, offset);
    }
}

#endif
