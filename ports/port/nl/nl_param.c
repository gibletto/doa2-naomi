/*
 * nl_param.c  The frame's parameters for a PowerVR2: see nl_param.h
 */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "naomi_host.h"
#include "nl_late.h"
#include "nl_mip.h"
#include "nl_neon.h"
#include "nl_param.h"
#include "prof.h"
#include "rd_list.h"

int nl_send;
uint8_t* nl_vram;
void (*nl_vram_wait)(void);
void (*nl_vram_wrote)(void);
void (*nl_send_open)(void);
void (*nl_send_more)(uint32_t bytes);
int (*nl_send_capture)(uint8_t* to, int width, int height);

#define LIST_MAX 0x200000u
static uint8_t* list_at[NL_LISTS];
static uint32_t list_len[NL_LISTS];
static uint32_t heads[NL_LISTS], strips[NL_LISTS];      /* in them, for the profile */
static uint32_t last[NL_LISTS][8];      /* each list's last header */
static int lost;
static int open_now;                    /* nl_send_open called for this frame */
#define MORE 16384u
static uint32_t more_at;                /* the opaque list's length at which nl_send_more is called next */

void nl_param_init(void) {
    const char* e = getenv("DOA2_SEND");
    int i;
#ifdef NL_NEON
    if (getenv("DOA2_NEON") != NULL) {
        nl_neon = atoi(getenv("DOA2_NEON")) != 0;
    }
#endif
    if (e != NULL && atoi(e) != 0) {
        nl_send = NL_SEND_READ;
    }
    if (!nl_send || list_at[0] != NULL) {
        return;
    }
    for (i = 0; i < NL_LISTS; i++) {
        list_at[i] = malloc(LIST_MAX);
    }
    if (nl_vram == NULL) {
        nl_vram = calloc(1, NL_VRAM);
    }
    if (nl_vram == NULL || list_at[0] == NULL || list_at[1] == NULL || list_at[2] == NULL) {
        host_log("parameters: no memory");
        nl_send = NL_SEND_NONE;
    }
    nl_late_init();
}

/* ---- what a frame is drawn with, as it was when it was noted ---- */

static struct {
    RD_FOG fog;
    RD_VTX background[3];
    uint32_t palette[1024];
    int shadow;
} regs_now;
static int opened;                      /* the game's side: this frame's are noted */

static void run_regs(const void* d) {
    memcpy(&regs_now, d, sizeof regs_now);
}

void nl_param_regs_put(void) {
    __typeof__(regs_now)* r = nl_late_put(run_regs, sizeof regs_now);
    r->fog = rd_fog;
    memcpy(r->background, rd_frame->background, sizeof r->background);
    memcpy(r->palette, rd_palette, sizeof r->palette);
    r->shadow = rd_shadow;
    nl_late_go(NULL);
}

void nl_param_open_put(void) {
    if (!opened) {
        opened = 1;
        nl_param_regs_put();
    }
}

static void run_begin(const void* d) {
    (void)d;
    nl_param_begin();
}

void nl_param_begin_put(void) {
    opened = 0;
    nl_late_put(run_begin, 0);
    nl_late_go(NULL);
}

static void run_frame(const void* d) {
    (void)d;
    rd_begin_frame();
}

void nl_param_frame_put(void) {
    nl_late_put(run_frame, 0);
    nl_late_go(NULL);
}

typedef struct {
    int queue;
    uint32_t w[8];
} BLOCK;

static void run_block(const void* d) {
    const BLOCK* b = d;
    nl_param_block(b->queue, b->w);
}

void nl_param_block_put(int queue, const uint32_t* w) {
    BLOCK* b;
    nl_param_open_put();
    b = nl_late_put(run_block, sizeof *b);
    b->queue = queue;
    memcpy(b->w, w, 32);
    nl_late_go(NULL);
}

/* ---- the textures' places: what is in use, in the order of its address ---- */

typedef struct {
    uint32_t at, bytes;
    int no;
} PLACE;
static PLACE places[NL_MAX_TEX];
static int nplaces;
static uint32_t tex_at[NL_MAX_TEX];     /* 0: none */

static uint32_t place(int no, uint32_t bytes) {
    uint32_t at = NL_VRAM_FIRST;
    int i;
    bytes = (bytes + 31) & ~31u;
    for (i = 0; i < nplaces && places[i].at - at < bytes; i++) {
        at = places[i].at + places[i].bytes;
    }
    if (nplaces == NL_MAX_TEX || at + bytes > NL_VRAM - NL_OWN) {
        host_log("parameters: no room for a texture of %u bytes", (unsigned)bytes);
        return 0;
    }
    memmove(&places[i + 1], &places[i], (size_t)(nplaces++ - i) * sizeof places[0]);
    places[i] = (PLACE){ at, bytes, no };
    return at;
}

static void unplace(int no) {
    int i;
    for (i = 0; i < nplaces && places[i].no != no; i++) {
    }
    if (i < nplaces) {
        memmove(&places[i], &places[i + 1], (size_t)(--nplaces - i) * sizeof places[0]);
    }
}

/* ---- smaller levels, made for a texture once it is drawn small enough for them (nl_mip.h) ----

   The textures' loading takes no longer so. The one with levels is a second one, in a place of its own, which goes with
   the first; until it is ready the first is drawn */

enum { LEVELS_NOT, LEVELS_CAN, LEVELS_WANTED, LEVELS_MADE };
#define WITH_LEVELS 0x10000             /* to the number of its place */
#define SETTLED 8                       /* scenes sent until none on its way can read a place given back */
static uint8_t levels[NL_MAX_TEX];
static uint32_t levels_at[NL_MAX_TEX];
static uint16_t wanted[NL_MAX_TEX];     /* each once */
static int nwanted;
static float drawn[NL_MAX_TEX];         /* how much of the screen a wanted one has covered since */
static unsigned scenes, given_back;     /* the scene in which a place last was */
static unsigned levels_made, levels_bytes, levels_last;     /* last: the frame the last was made in */
static struct {
    int no;                             /* 0: none */
    int step;                           /* the copy in, the making, the copy out */
    uint8_t *book, *texels;
    uint32_t bytes, first, done, to;    /* first: a code book's bytes */
} making;

static void unwant(int no) {
    int i;
    for (i = 0; i < nwanted && wanted[i] != no; i++) {
    }
    if (i < nwanted) {
        wanted[i] = wanted[--nwanted];
    }
}

static void levels_drop(int no) {
    if (levels[no] == LEVELS_WANTED) {
        unwant(no);
    }
    if (levels[no] == LEVELS_MADE || making.no == no) {
        unplace(no | WITH_LEVELS);
        given_back = scenes;
    }
    making.no = making.no == no ? 0 : making.no;
    levels[no] = levels[no] != LEVELS_NOT ? LEVELS_CAN : LEVELS_NOT;
    levels_at[no] = 0;
}

/* a triangle drawn with it: does the larger step from pixel to pixel take the second level? How large it is, once it is wanted */
static void levels_look(int no, const NL_TV* a, const NL_TV* b, const NL_TV* c) {
    const RD_TEXTURE* t = &nl_tex[no].tex;
    float x1 = b->x - a->x, y1 = b->y - a->y, x2 = c->x - a->x, y2 = c->y - a->y;
    float u1 = (b->u - a->u) * t->width, v1 = (b->v - a->v) * t->height, u2 = (c->u - a->u) * t->width, v2 = (c->v - a->v) * t->height;
    float d = x1 * y2 - x2 * y1, ux = u1 * y2 - u2 * y1, vx = v1 * y2 - v2 * y1, uy = u2 * x1 - u1 * x2, vy = v2 * x1 - v1 * x2;
    float x = ux * ux + vx * vx, y = uy * uy + vy * vy;
    if (d * d >= 1.0f && (x > y ? x : y) > 8.0f * d * d) {      /* 2 to the power 1.5, squared */
        if (levels[no] == LEVELS_CAN) {
            levels[no] = LEVELS_WANTED;
            wanted[nwanted++] = (uint16_t)no;
            drawn[no] = 0;
        }
        d = d < 0 ? -d : d;
        drawn[no] += d < 640 * 480 ? d : 640 * 480;
    }
}

static void levels_begin(int no) {
    const NL_TEX* t = &nl_tex[no];
    int vq = t->bytes < t->tex.width * t->tex.width;
    if (levels[no] != LEVELS_WANTED || !t->used || tex_at[no] == 0) {
        return;
    }
    making.bytes = nl_mip_begin(vq, t->tex.format, t->tex.width, &making.book, &making.texels);
    making.to = place(no | WITH_LEVELS, making.bytes + 16);
    if (making.to == 0) {
        levels[no] = LEVELS_NOT;
        return;
    }
    making.no = no, making.step = 0, making.done = 0, making.first = vq ? 2048 : 0;
}

/* the one that has covered most */
static int levels_next(void) {
    int i, no = wanted[0];
    for (i = 1; i < nwanted; i++) {
        no = drawn[wanted[i]] > drawn[no] ? wanted[i] : no;
    }
    unwant(no);
    return no;
}

/* 2 KB at most each time: the core's memory is slow to read */
static void levels_step(void) {
    const NL_TEX* t = &nl_tex[making.no];
    uint32_t n = making.step == 0 ? (uint32_t)t->bytes - making.done : making.bytes - making.done;
    n = n > 2048 ? 2048 : n;
    if (making.step == 1) {
        making.step += nl_mip_step();
        return;
    }
    if (making.step == 0) {
        memcpy(making.done < making.first ? making.book : making.texels + making.done - making.first,
               nl_vram + tex_at[making.no] + making.done, n);
    } else {
        memcpy(nl_vram + making.to + making.done, making.book + making.done, n);
    }
    making.done += n;
    if (making.done == (making.step == 0 ? (uint32_t)t->bytes : making.bytes)) {
        making.done = 0;
        if (++making.step == 3) {
            levels[making.no] = LEVELS_MADE;
            levels_at[making.no] = making.to;
            making.no = 0;
            levels_made++, levels_bytes += making.bytes, levels_last = naomi_frames();
        }
    }
}

void nl_param_levels_work(uint32_t us, uint32_t least) {
    uint64_t from = host_clock_us();
    uint32_t spent = 0;
    while (spent < us && (spent < least || !nl_late_more()) &&
           (making.no != 0 || (nwanted != 0 && scenes - given_back >= SETTLED))) {
        if (making.no == 0) {
            levels_begin(levels_next());
        } else {
            levels_step();
        }
        spent = (uint32_t)(host_clock_us() - from);
    }
}

void nl_param_levels_said(const char* when) {
    if (levels_made != 0 || nwanted != 0) {
        host_detail("textures: %s: smaller levels made for %u, %u KB, the last in frame %u; %d still to make", when, levels_made,
                 levels_bytes >> 10, levels_last, nwanted + (making.no != 0));
    }
}

void nl_param_tex_make(int no, uint32_t bytes, int can) {
    tex_at[no] = place(no, bytes);
    levels[no] = can && tex_at[no] != 0 ? LEVELS_CAN : LEVELS_NOT;
}

void nl_param_tex_load(int no, const void* data, uint32_t bytes) {
    if (tex_at[no] != 0) {
        if (nl_vram_wait != NULL) {
            nl_vram_wait();
        }
        memcpy(nl_vram + tex_at[no], data, bytes);
        if (nl_vram_wrote != NULL) {
            nl_vram_wrote();
        }
    }
    levels_drop(no);
}

uint8_t* nl_param_tex_at(int no) {
    return tex_at[no] != 0 ? nl_vram + tex_at[no] : NULL;
}

void nl_param_tex_free(int no) {
    levels_drop(no);
    levels[no] = LEVELS_NOT;
    unplace(no);
    given_back = scenes;
    tex_at[no] = 0;
}

void nl_param_tex_none(void) {
    nplaces = 0;
    memset(tex_at, 0, sizeof tex_at);
    memset(levels, 0, sizeof levels);
    memset(levels_at, 0, sizeof levels_at);
    making.no = 0, nwanted = 0, given_back = scenes;
}

/* ---- headers ---- */

static int log2_up(int n) {
    int k = 0;
    while (1 << k < n) {
        k++;
    }
    return k;
}

void nl_param_head(NL_HEAD* h, uint32_t pcw, uint32_t isp, uint32_t tsp, uint32_t tcw) {
    static const int8_t to[8] = { NL_LIST_OP, -1, NL_LIST_TR, -1, NL_LIST_PT, -1, -1, -1 };
    const NL_TEX* t = pcw >> 3 & 1 ? (const NL_TEX*)nl_tex_find(tcw) : NULL;
    uint32_t keep = 0x82;       /* shadowed; gouraud */
    memset(h, 0, sizeof *h);
    h->list = to[pcw >> 24 & 7];
    if (t != NULL && tex_at[t - nl_tex] != 0) {
        keep |= 0x0D;           /* textured, offset colour, 16-bit texel places */
        tsp = (tsp & ~0x3Fu) | (uint32_t)(log2_up(t->tex.width) - 3) << 3 | (uint32_t)(log2_up(t->tex.height) - 3);
        h->w[3] = (tcw & 0xFFE00000u) | tex_at[t - nl_tex] >> 3;
        if (levels[t - nl_tex] == LEVELS_MADE) {
            h->w[3] = (tcw & 0xFFE00000u) | 1u << 31 | levels_at[t - nl_tex] >> 3;
            tsp = (tsp & ~(15u << 8)) | 2u << 8;        /* D adjust, in quarters: one level larger */
        }
        h->want = levels[t - nl_tex] == LEVELS_CAN || levels[t - nl_tex] == LEVELS_WANTED ? (int)(t - nl_tex) : 0;
        if (h->w[3] >> 26 & 1) {
            h->w[3] &= ~(1u << 25);     /* rows as long as its width: the game's are all powers of two */
        }
    }
    h->w[0] = (pcw & 0xE7000000u) | (pcw & keep);
    h->w[1] = (isp & 0xFC1FFFFFu) | (h->w[0] >> 3 & 1) << 25 | (h->w[0] >> 2 & 1) << 24 | (h->w[0] >> 1 & 1) << 23 |
              (h->w[0] & 1) << 22;
    h->w[2] = tsp;
}

uint32_t nl_param_smaller(const NL_HEAD* h, uint32_t tsp) {
    uint32_t d = tsp >> 8 & 15;
    return h->w[3] >> 31 ? (tsp & ~(15u << 8)) | (d < 8 ? 2 * d : 15) << 8 : tsp;
}

void nl_param_run(NL_HEAD* h, int cull, int flat) {
    h->cull = cull, h->flat = flat;
    h->w[0] = (h->w[0] & ~2u) | (uint32_t)!flat << 1;
    h->w[1] = (h->w[1] & ~(3u << 27 | 1u << 23)) | (uint32_t)cull << 27 | (uint32_t)!flat << 23;
}

void nl_param_look(const NL_HEAD* h, const NL_TV* a, const NL_TV* b, const NL_TV* c) {
    static unsigned n;
    if (++n % 8 == 0 && (levels[h->want] == LEVELS_CAN || levels[h->want] == LEVELS_WANTED)) {
        levels_look(h->want, a, b, c);
    }
}

/* ---- the lists ---- */

static uint8_t* room(int list, uint32_t bytes) {
    uint8_t* p;
    if (!open_now) {
        open_now = 1;
        if (nl_send_open != NULL) {
            nl_send_open();
        }
    }
    if (list == NL_LIST_OP && list_len[list] >= more_at) {      /* all of it is written by now */
        more_at = list_len[list] + MORE;
        if (nl_send_more != NULL) {
            nl_send_more(list_len[list]);
        }
    }
    if (list_len[list] + bytes > LIST_MAX) {
        if (!lost++) {
            host_log("parameters: a list is full");
        }
        return NULL;
    }
    p = list_at[list] + list_len[list];
    list_len[list] += bytes;
    return p;
}

static int send_head(int list, const uint32_t* w) {
    uint8_t* p;
    if (memcmp(last[list], w, 32) == 0) {
        return 1;
    }
    p = room(list, 32);
    if (p == NULL) {
        return 0;
    }
    heads[list]++;
    memcpy(p, w, 32);
    memcpy(last[list], w, 32);
    return 1;
}

NL_TV* nl_param_room(const NL_HEAD* h, int n) {
    if (h->list < 0) {
        return NULL;
    }
    strips[h->list]++;
    return send_head(h->list, h->w) ? (NL_TV*)room(h->list, (uint32_t)n * 32) : NULL;
}

void nl_param_picture(int list, uint32_t offset, int wide, int high, int x, int y, int w, int h) {
    NL_HEAD head;
    NL_TV* v;
    int i, clear = list == NL_LIST_TR;
    memset(&head, 0, sizeof head);
    head.list = list;
    head.w[0] = 0x80000008u | (clear ? 2u << 24 : 0);
    head.w[1] = 7u << 29 | 1u << 25;                            /* whatever is there; no culling */
    head.w[2] = (clear ? 4u << 29 | 5u << 26 | 1u << 20 : 1u << 29) | 2u << 22 | 3u << 15 | 4u << 8 |
                (uint32_t)(log2_up(wide) - 3) << 3 | (uint32_t)(log2_up(high) - 3);      /* no fog; its own colours */
    head.w[3] = (clear ? 2u : 1u) << 27 | 1u << 26 | (NL_VRAM - NL_OWN + offset) >> 3;
    v = nl_param_room(&head, 4);
    for (i = 0; v != NULL && i < 4; i++) {
        int right = i >> 1, down = !(i & 1);
        v[i] = (NL_TV){ i == 3 ? 0xF0000000u : 0xE0000000u, (float)(x + right * w), (float)(y + down * h), 1e6f,
                        (float)(right * w) / (float)wide, (float)(down * h) / (float)high, 0xFFFFFFFFu, 0 };
    }
}

void nl_param_into(int list, uint8_t* at) {
    list_at[list] = at;
}

void nl_param_begin(void) {
    int i;
    scenes += (unsigned)open_now;       /* a frame run again sends none, however many of them go by */
    open_now = 0;
    more_at = MORE;
    for (i = 0; i < NL_LISTS; i++) {
        list_len[i] = heads[i] = strips[i] = 0;
        memset(last[i], 0, 32);
    }
}

void nl_param_profile(void) {
    int i;
    for (i = 0; i < NL_LISTS; i++) {
        uint32_t vertices = list_len[i] / 32 - heads[i];
        PROF_COUNT(PC_STRIPS_OUT + i, strips[i]);
        PROF_COUNT(PC_VERTS_OUT + i, vertices);
        PROF_COUNT(PC_TRIS_OUT + i, vertices - 2 * strips[i]);
        PROF_COUNT(PC_BYTES + i, list_len[i]);
    }
}

const uint8_t* nl_param_list(int list, uint32_t* bytes) {
    *bytes = list_len[list];
    return list_at[list];
}

/* a header, then vertices, by each of the five queues */
void nl_param_block(int queue, const uint32_t* w) {
    static struct {
        NL_HEAD h;
        int sprite, half;
    } queues[5];
    NL_HEAD* h = &queues[queue].h;
    int para = w[0] >> 29, sprite = queues[queue].sprite, half = queues[queue].half;
    uint8_t* p;
    if (!half && (para == 4 || para == 5)) {
        nl_param_head(h, w[0], w[1], w[2], w[3]);
        if ((w[0] >> 16 & 3) >= 2) {
            static int said;
            if (!said++) {
                host_log("parameters: a block of the game's own wants a rectangle of tiles");     /* none does */
            }
        }
        queues[queue].sprite = para == 5;
        if (para == 5) {
            h->w[4] = w[4], h->w[5] = w[5];
        }
    } else if (half || para == 7) {
        if (h->w[0] != 0 && h->list >= 0 && send_head(h->list, h->w) && (p = room(h->list, 32)) != NULL) {
            memcpy(p, w, 32);
            strips[h->list] += w[0] >> 28 & 1;
        }
        queues[queue].half = sprite && !half;
    }
}

/* ---- what shows ---- */

/* no pixel's centre in a triangle, a thirty-second of a pixel allowed for the core's own rounding. Tried where at most two
   centres lie between its corners across, and two down: 0 for a larger one */
static int no_centre(const NL_PLACE* a, const NL_PLACE* b, const NL_PLACE* c, float area) {
    const float spare = 1.0f / 32, sign = area < 0.0f ? -1.0f : 1.0f;
    const float x[4] = { a->x, b->x, c->x, a->x }, y[4] = { a->y, b->y, c->y, a->y };
    float x0 = fminf(fminf(x[0], x[1]), x[2]), x1 = fmaxf(fmaxf(x[0], x[1]), x[2]);
    float y0 = fminf(fminf(y[0], y[1]), y[2]), y1 = fmaxf(fmaxf(y[0], y[1]), y[2]);
    int cx, cy, i, k;
    /* the last centre before it, and how many it may hold */
    cx = (int)(x0 + (4096.0f - 0.5f - spare)), cy = (int)(y0 + (4096.0f - 0.5f - spare));
    i = (int)(x1 + (4096.0f - 0.5f + spare)) - cx, k = (int)(y1 + (4096.0f - 0.5f + spare)) - cy;
    if (i == 0 || k == 0) {
        return 1;
    }
    if (i > 2 || k > 2) {
        return 0;
    }
    for (k = 0; k < 4; k++) {
        float px = (float)(cx - 4095 + (k & 1)) + 0.5f, py = (float)(cy - 4095 + (k >> 1)) + 0.5f;
        for (i = 0; i < 3; i++) {
            float dx = x[i + 1] - x[i], dy = y[i + 1] - y[i];
            if (sign * (dx * (py - y[i]) - dy * (px - x[i])) + spare * (fabsf(dx) + fabsf(dy)) < 0.0f) {
                break;
            }
        }
        if (i == 3) {
            return 0;
        }
    }
    return 1;
}

/* DOA2_CUT=0: up to two triangles that don't show stay between two that do, and a stretch begins at an even place. The core
   takes its time by the triangle, not by the strip, so that each one less counts */
static int cut_all(void) {
    static int on = -1;
    if (on < 0) {
        const char* s = getenv("DOA2_CUT");
        on = s == NULL || atoi(s) != 0;
    }
    return on;
}

int nl_param_shown(int cull, const NL_PLACE* p, const uint8_t* past, const uint16_t* idx, int n, int triangles,
                   uint16_t (*seg)[2]) {
    int i, nseg = 0, step = triangles ? 3 : 1;
    for (i = 0; i + 2 < n; i += step) {
        const NL_PLACE *a = &p[idx[i]], *b = &p[idx[i + 1]], *c = &p[idx[i + 2]];
        uint32_t pa = past[idx[i]], pb = past[idx[i + 1]], pc = past[idx[i + 2]];
        if (pa & pb & pc) {
            continue;
        }
        float turned;
        double d = ((double)b->x - a->x) * ((double)c->y - a->y) - ((double)b->y - a->y) * ((double)c->x - a->x);
        turned = (float)d;
        if (cull != 0) {
            if (!triangles && (i & 1)) {
                d = -d;
            }
            if ((cull == 2 && d < 0) || (cull == 3 && d > 0) || (d < RD_CULL_VAL && d > -RD_CULL_VAL)) {
                continue;
            }
        }
        /* past the screen its places may be too big for a sum of these, and it is not a small one there */
        if (!(pa | pb | pc) && no_centre(a, b, c, turned)) {
            continue;
        }
        if (!triangles && nseg > 0 && i - (seg[nseg - 1][1] - 2) <= (cut_all() ? 1 : 3)) {
            seg[nseg - 1][1] = (uint16_t)(i + 2);
            continue;
        }
        if (nseg == NL_SEGS) {
            seg[nseg - 1][1] = (uint16_t)(n - 1);
            break;
        }
        seg[nseg][0] = (uint16_t)(triangles || cut_all() ? i : i & ~1);
        seg[nseg++][1] = (uint16_t)(i + 2);
    }
    return nseg;
}

#ifdef NL_NEON
int nl_param_coded(int cull, const NL_PLACE* p, const uint16_t* idx, const uint8_t* code, int n, int triangles,
                   uint16_t (*seg)[2]) {
    /* a bit for each code (nl_neon.h) that is not drawn: small whichever way it turns, turned the one way, the other */
    static const uint8_t hides[2][4] = { { 0xF0, 0xF8, 0xFA, 0xFC }, { 0xF0, 0xF8, 0xFC, 0xFA } };
    uint32_t hide = hides[0][cull], other = hides[!triangles][cull];
    int i, nseg = 0, step = triangles ? 3 : 1;
    for (i = 0; i + 2 < n; i += step) {
        if ((i & 1 ? other : hide) >> (code[i] & 7) & 1) {
            continue;
        }
        if ((code[i] & NL_FEW) && nl_neon_no_centre(&p[idx[i]], &p[idx[i + 1]], &p[idx[i + 2]])) {
            continue;
        }
        if (!triangles && nseg > 0 && i - (seg[nseg - 1][1] - 2) <= (cut_all() ? 1 : 3)) {
            seg[nseg - 1][1] = (uint16_t)(i + 2);
            continue;
        }
        if (nseg == NL_SEGS) {
            seg[nseg - 1][1] = (uint16_t)(n - 1);
            break;
        }
        seg[nseg][0] = (uint16_t)(triangles || cut_all() ? i : i & ~1);
        seg[nseg++][1] = (uint16_t)(i + 2);
    }
    return nseg;
}
#endif

/* ---- the volumes, the registers ---- */

static uint32_t bits_of(float f) {
    uint32_t u;
    memcpy(&u, &f, 4);
    return u;
}

uint32_t nl_param_volumes(uint8_t* out, uint32_t size) {
    uint32_t h[8] = { 0 }, w[16] = { 0xF0000000u }, len = 0;
    int i, first = 0, k, at;
    if (regs_now.shadow >= 256) {
        return 0;
    }
    for (i = 0; i < rd_frame->nvols; i++) {
        if (!rd_frame->vols[i].end) {
            continue;
        }
        for (at = first; at < i && len + 96 <= size; at++) {
            const RD_VOL* t = &rd_frame->vols[at];
            if (at == first || at == i - 1) {
                /* the last triangle's: what the volume does, and bit 6 that it is the last; without that the core takes the
                   volume for an open one, and what lies behind the triangle for in it */
                h[0] = 0x81000000u | (at == i - 1 ? 0x40u : 0);
                h[1] = (uint32_t)(at == i - 1 ? rd_frame->vols[i].end : 0) << 29;
                memcpy(out + len, h, 32), len += 32;
            }
            for (k = 0; k < 3; k++) {
                w[1 + 3 * k] = bits_of(t->x[k]), w[2 + 3 * k] = bits_of(t->y[k]), w[3 + 3 * k] = bits_of(t->z[k]);
            }
            memcpy(out + len, w, 64), len += 64;
        }
        first = i + 1;
    }
    return len;
}

static void put32(uint8_t* at, uint32_t w) {
    memcpy(at, &w, 4);
}

void nl_param_registers(uint8_t* regs, uint8_t* low) {
    int i;
    for (i = 0; i < 128; i++) {
        int a = (int)lrintf(regs_now.fog.table[i] * 255.0f), b = (int)lrintf(regs_now.fog.table[i < 127 ? i + 1 : i] * 255.0f);
        put32(regs + 0x200 + 4 * i, (uint32_t)(a << 8 | b));
    }
    put32(regs + 0x02C, 0x100);                             /* the region array */
    put32(regs + 0x074, regs_now.shadow < 256 ? 0x100u | (uint32_t)regs_now.shadow : 0);
    put32(regs + 0x078, bits_of((float)RD_CULL_VAL));
    put32(regs + 0x07C, 1u << 21);
    put32(regs + 0x088, bits_of(regs_now.background[0].z));
    put32(regs + 0x08C, 1u << 24);
    put32(regs + 0x0B0, regs_now.fog.color & 0xFFFFFF);
    put32(regs + 0x0B4, regs_now.fog.color & 0xFFFFFF);
    if (regs_now.fog.density > 0) {
        int e;
        float m = frexpf(regs_now.fog.density, &e);
        put32(regs + 0x0B8, (uint32_t)(m * 256.0f) << 8 | (uint8_t)(e - 1));
    }
    put32(regs + 0x108, 3);                                 /* the palette's words are ARGB8888 */
    put32(regs + 0x11C, 128);
    memcpy(regs + 0x1000, regs_now.palette, sizeof regs_now.palette);
    put32(low, 7u << 29 | 1u << 23);
    put32(low + 4, 1u << 29 | 2u << 22);
    for (i = 0; i < 3; i++) {
        put32(low + 12 + 16 * i, bits_of(regs_now.background[i].x));
        put32(low + 16 + 16 * i, bits_of(regs_now.background[i].y));
        put32(low + 20 + 16 * i, bits_of(regs_now.background[i].z));
        put32(low + 24 + 16 * i, regs_now.background[i].base);
    }
    for (i = 0; i < 6; i++) {
        put32(low + 0x100 + 4 * i, i == 4 ? 0x80000004u : 0x80000000u);
    }
}

/* ---- read back ---- */

/* the texture's number for its place, in the header's other bits */
static uint32_t number(uint32_t tcw) {
    uint32_t at = (tcw & 0x1FFFFF) << 3;
    int i;
    for (i = 0; i < nplaces && places[i].at != at; i++) {
    }
    return (tcw & 0xFFE00000u) | (i < nplaces ? (uint32_t)places[i].no & (WITH_LEVELS - 1) : 0);
}

/* the volumes' too, into rd.h's again: each ends only where its last triangle's header has bit 6 */
static void volumes_read(void) {
    static uint8_t list[0x100000];
    uint32_t n = nl_param_volumes(list, sizeof list), at, w[16], end = 0;
    int k;
    if (n == 0) {
        return;
    }
    rd_frame->nvols = 0;
    for (at = 0; at < n; at += 64) {
        RD_VOL* v = &rd_frame->vols[rd_frame->nvols++];
        for (memcpy(w, list + at, 32); w[0] >> 29 == 4; memcpy(w, list + at, 32)) {
            end = w[0] >> 6 & 1 ? w[1] >> 29 : 0;
            at += 32;
        }
        memcpy(w, list + at, 64);
        for (k = 0; k < 3; k++) {
            memcpy(&v->x[k], &w[1 + 3 * k], 4), memcpy(&v->y[k], &w[2 + 3 * k], 4), memcpy(&v->z[k], &w[3 + 3 * k], 4);
        }
        v->end = 0;
        if (end != 0) {
            rd_frame->vols[rd_frame->nvols++].end = (int)end;
            end = 0;
        }
    }
}

void nl_param_read(void) {
    int i;
    uint32_t at;
    volumes_read();
    for (i = 0; i < NL_LISTS; i++) {
        int half = 0, sprite = 0;
        for (at = 0; at < list_len[i]; at += 32) {
            uint32_t w[8];
            memcpy(w, list_at[i] + at, 32);
            if (!half && (w[0] >> 29 == 4 || w[0] >> 29 == 5)) {
                sprite = w[0] >> 29 == 5;
                w[3] = w[0] >> 3 & 1 ? number(w[3]) : 0;
            } else {
                half = sprite && !half;
            }
            nl_ta_block(i, w);
        }
    }
}

#ifdef DOA2_COUNT
void nl_param_dump(int frame) {
    static uint8_t regs[0x2000], vols[0x100000], *low;
    static const uint8_t zero[32];
    static const int order[NL_LISTS] = { NL_LIST_OP, NL_LIST_PT, NL_LIST_TR };
    char name[300];
    const char* out = getenv("DOA2_OUT");
    uint32_t head[8] = { 0x44525650u, 2, (uint32_t)frame, 0, sizeof regs, NL_VRAM, 0, 0 }, n;
    FILE* f;
    int i;
    low = low != NULL ? low : calloc(1, NL_VRAM);
    snprintf(name, sizeof name, "%s/tadump_%d.bin", out != NULL ? out : ".", frame);
    f = fopen(name, "wb");
    if (f == NULL || low == NULL) {
        return;
    }
    fwrite(head, 32, 1, f);
    for (i = 0; i < NL_LISTS; i++) {
        if (i == 0 || list_len[order[i]] != 0) {
            fwrite(list_at[order[i]], list_len[order[i]], 1, f), fwrite(zero, 32, 1, f);
        }
        if (i == 0 && (n = nl_param_volumes(vols, sizeof vols)) != 0) {
            fwrite(vols, n, 1, f), fwrite(zero, 32, 1, f);
        }
    }
    head[3] = (uint32_t)ftell(f) - 32;
    memset(regs, 0, sizeof regs);
    nl_param_registers(regs, low);
    fwrite(regs, sizeof regs, 1, f);
    fwrite(nl_vram, NL_VRAM, 1, f);
    fwrite(low, NL_VRAM, 1, f);
    fseek(f, 0, SEEK_SET);
    fwrite(head, 32, 1, f);
    fclose(f);
}
#endif
