/*
 * vr2_vary.c  See vr2_vary.h. A frame's parameters: headers (para 4, or 5 for sprites), vertices (7), 0 for a list's end;
 * 32 bytes each, but 64 for the vertices of sprites and volumes
 */

#include "vr2_vary.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

const char* const vary_name[VARY_KINDS] = {
    "whole", "away", "heads", "halves", "singles", "joined", "opaque", "punch", "trans", "no_punch", "no_trans", "no_volumes",
    "plain", "tex8", "point", "bilinear", "mips", "cull2", "cull3", "small",
    "seen", "near", "far", "no_backs",
    "vol faces", "vol small", "vol joined", "vol few", "level"
};

typedef struct {
    uint32_t w[8];
} PARA;

typedef struct {
    float x, y;
} AT;

static AT place(const PARA* v) {
    AT a;
    memcpy(&a, &v->w[1], 8);
    return a;
}

static double turn(AT a, AT b, AT c) {
    return ((double)b.x - a.x) * ((double)c.y - a.y) - ((double)b.y - a.y) * ((double)c.x - a.x);
}

/* a triangle's pixels on the screen: cut by its four sides in turn */
static double shown(AT a, AT b, AT c) {
    AT p[16] = { a, b, c }, q[16];
    int n = 3, side, i, m;
    double sum = 0;
    for (side = 0; side < 4 && n > 0; side++) {
        for (i = m = 0; i < n; i++) {
            AT u = p[i], v = p[(i + 1) % n];
            float du = side == 0 ? u.x : side == 1 ? 640 - u.x : side == 2 ? u.y : 480 - u.y;
            float dv = side == 0 ? v.x : side == 1 ? 640 - v.x : side == 2 ? v.y : 480 - v.y;
            if (du >= 0) {
                q[m++] = u;
            }
            if ((du >= 0) != (dv >= 0)) {
                float t = du / (du - dv);
                q[m].x = u.x + (v.x - u.x) * t, q[m++].y = u.y + (v.y - u.y) * t;
            }
        }
        memcpy(p, q, sizeof p);
        n = m;
    }
    for (i = 1; i + 1 < n; i++) {
        sum += turn(p[0], p[i], p[i + 1]);
    }
    return fabs(sum) / 2;
}

/* the strip's area on the screen, the triangles that its header's culling leaves */
static double strip_area(const PARA* v, int n, int cull) {
    double sum = 0;
    int i;
    for (i = 0; i + 2 < n; i++) {
        AT a = place(&v[i]), b = place(&v[i + 1]), c = place(&v[i + 2]);
        double d = turn(a, b, c);
        d = i & 1 ? -d : d;
        if (!((cull == 2 && d < 0) || (cull == 3 && d > 0))) {
            sum += shown(a, b, c);
        }
    }
    return sum;
}

static float least(float a, float b, float c) {
    return fminf(a, fminf(b, c));
}

static float most(float a, float b, float c) {
    return fmaxf(a, fmaxf(b, c));
}

/* no pixel's centre between them, in either direction */
static int speck(AT a, AT b, AT c) {
    float x0 = least(a.x, b.x, c.x), x1 = most(a.x, b.x, c.x), y0 = least(a.y, b.y, c.y), y1 = most(a.y, b.y, c.y);
    return floorf(x0 - 0.5f) == floorf(x1 - 0.5f) || floorf(y0 - 0.5f) == floorf(y1 - 0.5f);
}

static int backs(int cull, double d) {
    return (cull == 2 && d < 0) || (cull == 3 && d > 0);
}

static int tile(float v, int last) {
    int t = (int)floorf(v / 32);
    return t < 0 ? 0 : t > last ? last : t;
}

static void count_triangles(const PARA* v, int n, int cull, VARY_COUNT* c) {
    int i;
    for (i = 0; i + 2 < n; i++) {
        AT a = place(&v[i]), b = place(&v[i + 1]), e = place(&v[i + 2]);
        double d = turn(a, b, e);
        d = i & 1 ? -d : d;
        if (backs(cull, d)) {
            c->backs++;
        } else if (speck(a, b, e)) {
            c->specks++;
        } else {
            c->tiles += (uint32_t)((tile(most(a.x, b.x, e.x), 19) - tile(least(a.x, b.x, e.x), 19) + 1) *
                                   (tile(most(a.y, b.y, e.y), 14) - tile(least(a.y, b.y, e.y), 14) + 1));
        }
    }
}

static int strip_length(const uint8_t* at, const uint8_t* end) {
    const PARA* v = (const PARA*)at;
    int n = 0;
    while (at < end && v->w[0] >> 29 == 7) {
        n++, at += 32;
        if (v++->w[0] >> 28 & 1) {
            break;
        }
    }
    return n;
}

/* a texture that could have smaller levels: square and twiddled (formats 5 and 6 always are) */
static int could_mip(const PARA* h) {
    uint32_t format = h->w[3] >> 27 & 7;
    return (h->w[0] >> 3 & 1) && (h->w[2] >> 3 & 7) == (h->w[2] & 7) && (format == 5 || format == 6 || !(h->w[3] >> 26 & 1));
}

void vary_count(const uint8_t* in, uint32_t bytes, VARY_COUNT* c) {
    const uint8_t *at = in, *end = in + bytes;
    PARA h;
    int list = -1, wide = 0;
    memset(c, 0, sizeof *c);
    memset(&h, 0, sizeof h);
    c->bytes = bytes;
    while (at < end) {
        const PARA* p = (const PARA*)at;
        uint32_t kind = p->w[0] >> 29;
        if (kind == 0) {
            list = -1, at += 32;
        } else if (kind != 7) {
            h = *p, at += 32, c->heads++;
            list = list < 0 ? (int)(h.w[0] >> 24 & 7) : list;
            wide = kind == 5 || (list & 1);
            c->square += (uint32_t)could_mip(&h), c->mips += h.w[3] >> 31 & h.w[0] >> 3 & 1;
        } else if (wide) {
            c->volumes += (uint32_t)(list & 1);
            at += 64;
        } else {
            int n = strip_length(at, end), cull = h.w[1] >> 27 & 3;
            double area = strip_area(p, n, cull);
            c->strips++, c->vertices += (uint32_t)n, c->triangles += (uint32_t)(n > 2 ? n - 2 : 0);
            c->two_sided += cull < 2, c->big += area >= 76800;
            count_triangles(p, n, cull, c);
            c->area[list == 0 ? 0 : list == 4 ? 1 : 2] += area;
            at += 32 * n;
        }
    }
}

/* ---- the opaque list's strips on their own ---- */

typedef struct {
    const PARA* v;
    PARA head;
    int n, seen;
    float near;
} STRIP;
#define STRIPS 16384
static STRIP strips[STRIPS];
static float depths[480][640];
static uint16_t owners[480][640];

/* the opaque list's: its strips, and where it begins and ends */
static int opaque_strips(const uint8_t* in, uint32_t bytes, uint32_t* from, uint32_t* to) {
    const uint8_t *at = in, *end = in + bytes;
    PARA h;
    int n = 0, list = -1, i;
    memset(&h, 0, sizeof h);
    *from = *to = 0;
    while (at < end) {
        const PARA* p = (const PARA*)at;
        uint32_t kind = p->w[0] >> 29;
        if (kind == 0) {
            if (list == 0) {
                *to = (uint32_t)(at - in);
                return n;
            }
            list = -1, at += 32;
        } else if (kind != 7) {
            h = *p;
            if (list < 0) {
                list = (int)(h.w[0] >> 24 & 7);
                *from = list == 0 ? (uint32_t)(at - in) : 0;
            }
            at += 32;
        } else if (list == 0 && n < STRIPS) {
            STRIP* s = &strips[n++];
            s->v = p, s->head = h, s->n = strip_length(at, end), s->seen = 0, s->near = 0;
            for (i = 0; i < s->n; i++) {
                float z;
                memcpy(&z, &p[i].w[3], 4);
                s->near = fmaxf(s->near, z);
            }
            at += 32 * s->n;
        } else {
            at += 32;
        }
    }
    return 0;
}

static float depth_of(const PARA* v) {
    float z;
    memcpy(&z, &v->w[3], 4);
    return z;
}

/* a triangle into depths and owners: the nearest (the greatest 1/w) stays, the later of two alike */
static void own(const PARA* v0, const PARA* v1, const PARA* v2, int who) {
    AT a = place(v0), b = place(v1), c = place(v2);
    double d = turn(a, b, c), za = depth_of(v0), zb = depth_of(v1), zc = depth_of(v2);
    int x0 = (int)fmaxf(0, floorf(least(a.x, b.x, c.x))), x1 = (int)fminf(639, ceilf(most(a.x, b.x, c.x)));
    int y0 = (int)fmaxf(0, floorf(least(a.y, b.y, c.y))), y1 = (int)fminf(479, ceilf(most(a.y, b.y, c.y)));
    int x, y;
    if (d == 0) {
        return;
    }
    for (y = y0; y <= y1; y++) {
        for (x = x0; x <= x1; x++) {
            AT p = { x + 0.5f, y + 0.5f };
            double u = turn(b, c, p) / d, w = turn(c, a, p) / d, t = 1 - u - w;
            if (u >= 0 && w >= 0 && t >= 0) {
                float z = (float)(u * za + w * zb + t * zc);
                if (z >= depths[y][x]) {
                    depths[y][x] = z, owners[y][x] = (uint16_t)who;
                }
            }
        }
    }
}

static void find_seen(int n) {
    int i, k, x, y;
    memset(depths, 0, sizeof depths);
    memset(owners, 0xFF, sizeof owners);
    for (i = 0; i < n; i++) {
        const PARA* v = strips[i].v;
        int cull = strips[i].head.w[1] >> 27 & 3;
        for (k = 0; k + 2 < strips[i].n; k++) {
            double d = turn(place(&v[k]), place(&v[k + 1]), place(&v[k + 2]));
            if (!backs(cull, k & 1 ? -d : d)) {
                own(&v[k], &v[k + 1], &v[k + 2], i);
            }
        }
    }
    for (y = 0; y < 480; y++) {
        for (x = 0; x < 640; x++) {
            if (owners[y][x] != 0xFFFF) {
                strips[owners[y][x]].seen = 1;
            }
        }
    }
}

static int nearest_first(const void* a, const void* b) {
    const STRIP *s = a, *t = b;
    return s->near != t->near ? (s->near < t->near ? 1 : -1) : s->v < t->v ? -1 : 1;
}

static int farthest_first(const void* a, const void* b) {
    const STRIP *s = a, *t = b;
    return s->near != t->near ? (s->near > t->near ? 1 : -1) : s->v < t->v ? -1 : 1;
}

/* the frame with the strips kept, in their order now; first..last are left out */
static uint32_t put_strips(const uint8_t* in, uint32_t bytes, uint32_t from, uint32_t to, int n, int first, int last, uint8_t* out) {
    uint8_t* o = out;
    PARA had;
    int i, any = 0;
    memset(&had, 0, sizeof had);
    memcpy(o, in, from), o += from;
    for (i = 0; i < n; i++) {
        const STRIP* s = &strips[i];
        if (!s->seen || (i >= first && i < last)) {
            continue;
        }
        if (!any || memcmp(&had, &s->head, 32) != 0) {
            memcpy(o, &s->head, 32), o += 32;
            had = s->head, any = 1;
        }
        memcpy(o, s->v, 32 * (size_t)s->n), o += 32 * s->n;
    }
    memcpy(o, in + to, bytes - to), o += bytes - to;
    return (uint32_t)(o - out);
}

uint32_t vary_without(int part, const uint8_t* in, uint32_t bytes, uint8_t* out) {
    uint32_t from, to;
    int n = opaque_strips(in, bytes, &from, &to), i;
    for (i = 0; i < n; i++) {
        strips[i].seen = 1;
    }
    return put_strips(in, bytes, from, to, n, n * part / VARY_PARTS, n * (part + 1) / VARY_PARTS, out);
}

static uint32_t reordered(int kind, const uint8_t* in, uint32_t bytes, uint8_t* out) {
    uint32_t from, to;
    int n = opaque_strips(in, bytes, &from, &to), i;
    if (kind == VARY_SEEN) {
        find_seen(n);
    } else {
        for (i = 0; i < n; i++) {
            strips[i].seen = 1;
        }
        qsort(strips, (size_t)n, sizeof strips[0], kind == VARY_NEAR ? nearest_first : farthest_first);
    }
    return put_strips(in, bytes, from, to, n, 0, 0, out);
}

/* ---- quads of our own ---- */

static uint8_t* corner(uint8_t* o, float x, float y, float z, float u, float v, int last) {
    PARA p;
    float f[5] = { x, y, z, u, v };
    p.w[0] = last ? 0xF0000000u : 0xE0000000u;
    memcpy(&p.w[1], f, sizeof f);
    p.w[6] = 0x80C0A080u, p.w[7] = 0;
    memcpy(o, &p, 32);
    return o + 32;
}

uint32_t vary_quads(const VARY_QUADS* q, uint8_t* out) {
    uint8_t* o = out;
    PARA h;
    int l, x, y, size = 0;
    float t = q->texture > 0 ? q->scale / 4.0f / q->texture : 0;
    memset(&h, 0, sizeof h);
    while (q->texture >> size > 8) {
        size++;
    }
    h.w[0] = 0x80000002u | (q->trans ? 2u : 0u) << 24 | (q->texture ? 8u : 0u);
    h.w[1] = 6u << 29 | 1u << 23 | (q->texture ? 1u << 25 : 0u);
    h.w[2] = (q->trans ? 4u << 29 | 5u << 26 | 1u << 20 : 1u << 29) | 2u << 22 | 1u << 13 | 1u << 6 | 4u << 8 | (uint32_t)size << 3 | (uint32_t)size;
    h.w[3] = q->texture ? (uint32_t)q->mips << 31 | (uint32_t)q->vq << 30 | 1u << 27 | VARY_TEXTURE_AT >> 3 : 0;
    memcpy(o, &h, 32), o += 32;
    for (l = 0; l < q->layers; l++) {
        float z = 0.1f + 0.01f * l;
        for (y = -q->shift; y < 480; y += q->h) {
            for (x = -q->shift; x < 640; x += q->w) {
                float a = (float)x, b = (float)y, c = (float)(x + q->w), d = (float)(y + q->h);
                o = corner(o, a, b, z, a * t, b * t, 0), o = corner(o, c, b, z, c * t, b * t, 0);
                o = corner(o, a, d, z, a * t, d * t, 0), o = corner(o, c, d, z, c * t, d * t, 1);
            }
        }
    }
    memset(o, 0, 32), o += 32;
    return (uint32_t)(o - out);
}

/* a volume's polygons, one group's faces after the other: the header with bit 6 is its last */
static int volumes_in(const uint8_t* in, uint32_t bytes) {
    const uint8_t *at = in, *end = in + bytes;
    int list = -1, sprite = 0, n = 0;
    while (at < end) {
        uint32_t w = ((const PARA*)at)->w[0], para = w >> 29;
        if (para == 0) {
            list = -1;
        } else if (para != 7) {
            list = list < 0 ? (int)(w >> 24 & 7) : list, sprite = para == 5;
            n += (list & 1) && (w >> 6 & 1);
        }
        at += para == 7 && (sprite || (list & 1)) ? 64 : 32;
    }
    return n;
}

uint32_t vary(int kind, const uint8_t* in, uint32_t bytes, uint8_t* out) {
    const int nvol = kind >= VARY_VOL_FACES && kind <= VARY_VOL_FEW ? volumes_in(in, bytes) : 0;
    int vol = 0, face = 0, closing = 0, skip = 0;      /* the volume, its face, its last polygon, not this one */
    float from[2] = { 0, 0 };
    const uint8_t *at = in, *end = in + bytes;
    uint8_t* to = out;
    PARA *last = NULL, h;                       /* last: the end of a strip that may go on */
    int list = -1, wide = 0, first = 0, keep = 1, joined = 0, i;
    if (kind >= VARY_SEEN && kind <= VARY_FAR) {
        return reordered(kind, in, bytes, out);
    }
    memset(&h, 0, sizeof h);
#define PUT(p) (memcpy(to, (p), 32), to += 32)
    while (at < end) {
        const PARA* p = (const PARA*)at;
        uint32_t para = p->w[0] >> 29;
        if (para == 0) {
            PUT(p), at += 32, list = -1, last = NULL;
            continue;
        }
        if (para != 7) {
            h = *p, at += 32, last = NULL;
            if (list < 0) {
                list = (int)(h.w[0] >> 24 & 7), first = 1;
                keep = !((kind == VARY_OPAQUE && list != 0) || (kind == VARY_PUNCH && list != 4) || (kind == VARY_TRANS && list != 2) ||
                         (kind == VARY_NO_PUNCH && list == 4) || (kind == VARY_NO_TRANS && list == 2) ||
                         (kind == VARY_NO_VOLUMES && (list & 1)));
            }
            wide = para == 5 || (list & 1);
            if (nvol > 0 && (list & 1)) {
                if (closing) {
                    vol++, face = 0;
                }
                closing = h.w[0] >> 6 & 1;
                skip = (kind == VARY_VOL_JOINED && (closing ? vol != nvol - 1 : vol != 0)) || (kind == VARY_VOL_FEW && vol >= (nvol + 1) / 2);
                if (skip) {
                    continue;
                }
            }
            if (kind == VARY_LEVEL && !(list & 1) && (h.w[3] >> 31)) {
                uint32_t d = h.w[2] >> 8 & 15;
                h.w[2] = (h.w[2] & ~(15u << 8)) | (d < 8 ? 2 * d : 15) << 8;
            }
            if (!(list & 1)) {
                int textured = h.w[0] >> 3 & 1, cull = h.w[1] >> 27 & 3;
                if (kind == VARY_PLAIN) {
                    h.w[0] &= ~0xDu, h.w[1] &= ~(7u << 24 | 1u << 22);
                } else if (kind == VARY_TEX8 && textured) {
                    h.w[2] &= ~0x3Fu, h.w[3] = 1u << 27 | VARY_TEX8_AT >> 3;        /* RGB565, twiddled */
                } else if (kind == VARY_POINT) {
                    h.w[2] &= ~(3u << 13);
                } else if (kind == VARY_BILINEAR) {
                    h.w[2] = (h.w[2] & ~(3u << 13)) | 1u << 13;
                } else if (kind == VARY_MIPS && could_mip(&h)) {
                    h.w[3] |= 1u << 31;
                } else if ((kind == VARY_CULL2 || kind == VARY_CULL3) && cull < 2) {
                    h.w[1] |= (kind == VARY_CULL2 ? 2u : 3u) << 27, h.w[1] &= ~((kind == VARY_CULL2 ? 1u : 0u) << 27);
                }
            }
            if (keep || first) {
                PUT(&h);
            }
            continue;
        }
        if (wide) {                             /* a sprite, a volume's triangle: as it is, or away */
            uint32_t v[16];
            memcpy(v, at, 64), at += 64;
            if (nvol > 0 && (list & 1)) {
                float p[9];
                memcpy(p, &v[1], sizeof p);
                if (face == 0) {
                    from[0] = p[0], from[1] = p[1];
                }
                if ((skip && !(kind == VARY_VOL_JOINED && !closing)) || (kind == VARY_VOL_FACES && !closing && (face & 1))) {
                    face++;
                    continue;
                }
                face++;
                if (kind == VARY_VOL_SMALL) {
                    for (i = 0; i < 9; i += 3) {
                        p[i] = from[0] + (p[i] - from[0]) / 2, p[i + 1] = from[1] + (p[i + 1] - from[1]) / 2;
                    }
                    memcpy(&v[1], p, sizeof p);
                }
            }
            if (keep || first) {
                if (kind == VARY_AWAY || !keep) {
                    /* y and z of all; x at 1, 4, 7 and, for a sprite, 10 */
                    for (i = 1; i <= (list & 1 ? 7 : 10); i += 3) {
                        float x;
                        memcpy(&x, &v[i], 4), x = 4096.0f + fminf(fmaxf(x, 0.0f), 640.0f), memcpy(&v[i], &x, 4);
                    }
                }
                PUT(v), PUT(v + 8);
                first = 0;
            }
            continue;
        }
        {
            int n = strip_length(at, end);
            PARA* o = (PARA*)to;
            at += 32 * n;
            if (!keep && !first) {
                continue;
            }
            if (kind == VARY_SMALL && !first && strip_area(p, n, h.w[1] >> 27 & 3) >= 76800) {
                continue;
            }
            first = 0;
            if (kind == VARY_HEADS && last != NULL) {
                PUT(&h);
                o = (PARA*)to;
            }
            if (kind == VARY_HALVES && n >= 4) {
                int m = (n - 2) / 2;
                m = m & 1 ? m + 1 : m;                      /* an even number of triangles, so the rest turns the same */
                m = m >= n - 2 ? 0 : m;
                if (m > 0) {
                    memcpy(to, p, 32 * (size_t)(m + 2)), to += 32 * (m + 2);
                    ((PARA*)to)[-1].w[0] = 0xF0000000u;
                }
                memcpy(to, p + m, 32 * (size_t)(n - m)), to += 32 * (n - m);
            } else if (kind == VARY_SINGLES) {
                for (i = 0; i + 2 < n; i++) {
                    PARA t = p[i + 2];
                    PUT(&p[i + (i & 1)]), PUT(&p[i + !(i & 1)]);
                    t.w[0] = 0xF0000000u;
                    PUT(&t);
                }
            } else if (kind == VARY_NO_BACKS) {
                /* its stretches that show, each from an even place */
                int cull = h.w[1] >> 27 & 3, k, first_one = -1, last_one = 0;
                for (k = 0; k + 2 <= n; k++) {
                    int shows = 0;
                    if (k + 2 < n) {
                        AT a = place(&p[k]), b = place(&p[k + 1]), c = place(&p[k + 2]);
                        double d = turn(a, b, c);
                        shows = !backs(cull, k & 1 ? -d : d) && !speck(a, b, c);
                    }
                    if (shows) {
                        first_one = first_one < 0 ? k & ~1 : first_one, last_one = k;
                    } else if (first_one >= 0) {
                        int m = last_one + 3 - first_one;
                        memcpy(to, p + first_one, 32 * (size_t)m), to += 32 * m;
                        ((PARA*)to)[-1].w[0] = 0xF0000000u;
                        first_one = -1;
                    }
                }
                last = NULL;
                continue;
            } else if (kind == VARY_JOINED && last != NULL && n >= 3) {
                PARA t = *last;
                last->w[0] = t.w[0] = 0xE0000000u;
                PUT(&t), PUT(&p[0]);
                if (joined & 1) {                           /* from an even place, so that each triangle turns as it did */
                    PUT(&p[0]);
                }
                memcpy(to, p, 32 * (size_t)n), to += 32 * n;
                joined += 2 + (joined & 1) + n;
            } else {
                memcpy(to, p, 32 * (size_t)n), to += 32 * n;
                if (kind == VARY_AWAY || !keep) {
                    for (i = 0; i < n; i++) {
                        AT a = place(&o[i]);
                        a.x = 4096.0f + fminf(fmaxf(a.x, 0.0f), 640.0f);
                        memcpy(&o[i].w[1], &a, 8);
                    }
                }
                joined = n;
            }
            last = (PARA*)to - 1;
        }
    }
#undef PUT
    return (uint32_t)(to - out);
}
