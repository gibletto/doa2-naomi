/*
 * nl_ta.c  The tile accelerator's input: the 32-byte blocks the game's C and its library's (sprites, text, lines) write
 * to a store queue and send with a prefetch. The queues are memory here, a list to each 2 MB of them
 */

#include <string.h>

#include "naomi_host.h"
#include "nl_count.h"
#include "nl_param.h"
#include "nl_port.h"
#include "state.h"

enum { PARA_END, PARA_CLIP, PARA_POLYGON = 4, PARA_SPRITE, PARA_VERTEX = 7 };

#define STRIP_MAX 4096

typedef struct {
    RD_STATE state;
    int sprite;             /* the last header's kind */
    int half;               /* a sprite's vertex is 64 bytes: its first half is in */
    uint32_t color, offset;
    uint32_t first[8];
    RD_VTX v[STRIP_MAX];
    int n;
} TA_LIST;

static TA_LIST lists[5];
static uint8_t boxes[5][4];

void nl_ta_state(RD_STATE* s, uint32_t pcw, uint32_t isp, uint32_t tsp, uint32_t tcw) {
    int list = pcw >> 24 & 7, tex = pcw >> 3 & 1;
    NL_COUNT(nl_count_header(pcw, isp, tsp, tcw);)
    memset(s, 0, sizeof *s);
    s->list = list == 2 ? RD_TRANS : list == 4 ? RD_PUNCH : RD_OPAQUE;
    s->depth = (uint8_t)(isp >> 29);
    s->zwrite = !(isp >> 26 & 1);
    s->cull = (uint8_t)(isp >> 27 & 3);
    s->src = (uint8_t)(tsp >> 29);
    s->dst = (uint8_t)(tsp >> 26 & 7);
    s->shading = (uint8_t)(tsp >> 6 & 3);
    s->use_alpha = (uint8_t)(tsp >> 20 & 1);
    s->tex_alpha = !(tsp >> 19 & 1);
    s->bilinear = (tsp >> 13 & 3) != 0;
    s->offset = (uint8_t)(pcw >> 2 & 1);
    s->flat = !(pcw >> 1 & 1);
    s->fog = (uint8_t)(tsp >> 22 & 3);
    s->uv_mode = (uint8_t)(tsp >> 15 & 15);
    s->mip_d = (uint8_t)(tsp >> 8 & 15);
    s->origin = RD_SCENE;
    s->shadow = (uint8_t)(pcw >> 7 & 1);
    if ((pcw >> 16 & 3) >= 2 && list < 5) {
        s->clip = (uint8_t)(pcw >> 16 & 3);
        memcpy(s->box, boxes[list], 4);
    }
    if (tex) {
        s->tex = nl_tex_find(tcw);
        if (s->tex != NULL && ((const NL_TEX*)s->tex)->made) {
            s->mip_d = 3;       /* rd.h's: a level larger */
        }
        if (s->tex != NULL && s->tex->format == RD_PAL4) {
            s->palette = (uint16_t)((tcw >> 21 & 63) * 16);
        } else if (s->tex != NULL && s->tex->format == RD_PAL8) {
            s->palette = (uint16_t)((tcw >> 25 & 3) * 256);
        }
    }
}

void nl_ta_begin(void) {
    int i;
    for (i = 0; i < 5; i++) {
        lists[i].half = lists[i].n = 0;
        nl_ta_clip(i, 0, 0, 19, 14);
    }
    nl_param_begin_put();
}

void nl_ta_clip(int list, int x0, int y0, int x1, int y1) {
    boxes[list][0] = (uint8_t)x0, boxes[list][1] = (uint8_t)y0;
    boxes[list][2] = (uint8_t)x1, boxes[list][3] = (uint8_t)y1;
}

const uint8_t* nl_ta_box(int list) {
    return boxes[list];
}

static float f32(uint32_t v) {
    float f;
    memcpy(&f, &v, 4);
    return f;
}

/* two halves of floats in a word */
static void uv16(uint32_t w, RD_VTX* v) {
    v->u = f32(w & 0xFFFF0000u);
    v->v = f32(w << 16);
}

static void vertex(TA_LIST* l, const uint32_t* w) {
    RD_VTX* v = &l->v[l->n < STRIP_MAX ? l->n++ : STRIP_MAX - 1];
    v->x = f32(w[1]);
    v->y = f32(w[2]);
    v->z = f32(w[3]);
    v->u = f32(w[4]);
    v->v = f32(w[5]);
    v->base = w[6];
    v->offset = w[7];
    if (w[0] >> 28 & 1) {
        rd_strip(&l->state, l->v, l->n);
        l->n = 0;
    }
}

/* four corners, the last without its depth and its texel, which the first three's plane gives */
static void sprite(TA_LIST* l, const uint32_t* a, const uint32_t* b) {
    RD_VTX v[4];
    int i;
    v[0].x = f32(a[1]), v[0].y = f32(a[2]), v[0].z = f32(a[3]);
    v[1].x = f32(a[4]), v[1].y = f32(a[5]), v[1].z = f32(a[6]);
    v[2].x = f32(a[7]), v[2].y = f32(b[0]), v[2].z = f32(b[1]);
    v[3].x = f32(b[2]), v[3].y = f32(b[3]);
    v[3].z = v[0].z + v[2].z - v[1].z;
    uv16(b[5], &v[0]);
    uv16(b[6], &v[1]);
    uv16(b[7], &v[2]);
    v[3].u = v[0].u + v[2].u - v[1].u;
    v[3].v = v[0].v + v[2].v - v[1].v;
    for (i = 0; i < 4; i++) {
        v[i].base = l->color;
        v[i].offset = l->offset;
    }
    rd_quad(&l->state, v);
}

void nl_ta_block(int list, const uint32_t* w) {
    TA_LIST* l = &lists[list];
    if (l->half) {
        l->half = 0;
        sprite(l, l->first, w);
        return;
    }
    switch (w[0] >> 29) {
    case PARA_POLYGON:
    case PARA_SPRITE:
        nl_ta_state(&l->state, w[0], w[1], w[2], w[3]);
        l->state.origin = RD_FRONT;     /* the chip's sprites too: gauges, words and menus, never a fighter */
        l->sprite = w[0] >> 29 == PARA_SPRITE;
        l->color = w[4];
        l->offset = w[5];
        l->n = 0;
        break;
    case PARA_VERTEX:
        if (l->sprite) {
            memcpy(l->first, w, 32);
            l->half = 1;
        } else {
            vertex(l, w);
        }
        break;
    default:
        break;
    }
}

/* a block for the parameters: in a frame not drawn only a queue's header is kept, which the next frame's vertices may take */
static void block(int queue, const uint32_t* w) {
    static struct {
        uint32_t head[8];
        int due, sprite, half;
    } queues[5];
    const int para = w[0] >> 29, i = queue;
    if (queues[i].half) {
        queues[i].half = 0;
    } else if (para == PARA_POLYGON || para == PARA_SPRITE) {
        queues[i].sprite = para == PARA_SPRITE;
        queues[i].due = rd_discard;
        memcpy(queues[i].head, w, 32);
    } else {
        queues[i].half = para == PARA_VERTEX && queues[i].sprite;
    }
    if (rd_discard) {
        return;
    }
    if (queues[i].due) {
        queues[i].due = 0;
        nl_param_block_put(queue, queues[i].head);
    }
    nl_param_block_put(queue, w);
}

/* SH-4's pref: a store queue's address sends the block it is in; any other only warms the cache */
void prefetch(void* p) {
    uint32_t at = (uint32_t)(uintptr_t)p - NL_SQ_BASE;
    if (at < NL_SQ_SIZE) {
        const uint32_t* w = (const uint32_t*)(uintptr_t)((uint32_t)(uintptr_t)p & ~31u);
        if (nl_send) {
            block((int)(at / NL_SQ_LIST), w);
        } else {
            nl_ta_block((int)(at / NL_SQ_LIST), w);
        }
    }
}

/* a list keeps its last header from frame to frame */
void nl_ta_keep(STATE_ADD add) {
    int i;
    for (i = 0; i < 5; i++) {
        add(&lists[i], offsetof(TA_LIST, v), "list");
        add(&lists[i].n, sizeof lists[i].n, "list's vertices");
    }
    add(boxes, sizeof boxes, "boxes");
}
