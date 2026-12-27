/*
 * nl_obj.c  The library's models: their groups of strips and triangles turned, lit, cut at the near limit and given to
 * the renderer, as nlobjasm and its kin send them to the tile accelerator
 *
 * A model is six words, then its groups: 20 words of header and its strips. A vertex is its place, its normal and its
 * texel, eight words, in the strip itself or, its first word's bit 0 clear, at an offset from there.
 */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "naomi_host.h"
#include "nl_bench.h"
#include "nl_count.h"
#include "nl_late.h"
#include "nl_mip.h"
#include "nl_neon.h"
#include "nl_param.h"
#include "state.h"
#include "nl_port.h"
#include "prof.h"
#include "sh4_vec.h"

typedef struct {
    int16_t num, max;
    MTX* base;
    MTX* matrix;
} STACK;

/* a light of nllight.c's */
typedef struct {
    int16_t sw, type;
    float ambient[4], diffuse[4], specular[4];
    float pos[3], dir[3];
    float atten[3];
    float cutoff_cos;
    float model_pos[3], model_dir[3];
    float view_pos[3], view_dir[3];
    float unk_8c, radius_inv;
    uint32_t unk_94;
    float radius_sq, cutoff_scale, radius, cutoff_sin;
    uint32_t unk_a8[2];
} NLLIGHT;

enum { LIGHT_PARALLEL = 2, LIGHT_POINT, LIGHT_SPOT };

extern STACK nlMatrixStack[4];
extern MTX nl_projectMatrix, nl_projConvMat;
extern float nl_objput_param[12];
extern float nl_scale_factor;
extern uint32_t nl_or_GP[2];
extern int32_t nl_trnsl_blend_mode;
extern float nl_focusX2, nl_focusY2, nl_projectMatrixWidth, nl_projectMatrixHeight;
extern float nl_fade_color[3], nl_fade_color_offset[3];
extern float nl_specular_tbl[32][128];
extern float nl_satu_threshold[2];
extern float nl_light_direction[4];
extern NLLIGHT nl_light[16];
extern float nl_global_ambient[4];
extern int32_t nl_lightOn;
extern uint8_t stg_no[2];       /* the game's: each stage slot's stage */
extern int32_t nl_light_mode;
extern void (*nl_objput_vtx_mode)(void);
float inv_camera_vec[3];                /* the way back to the camera, for the half vector */

void nlCalcPoint(const float* s, float* d);
void nlCalcVector(const float* s, float* d);
void nlLightModelTrans(void);
void nlPopMatrix(int n);

/* the parameters' words */
enum { P_SPECULAR = 0, P_NEAR = 3, P_LIGHT = 4, P_AMBIENT = 7, P_SCALE = 8 };

/* a vertex turned: its depth and its place times it */
typedef struct {
    float w, x, y, u, v;
    float base[4], offset[4];
} VTX;

typedef struct {
    uint32_t pcw, isp, tsp, tex;
    float centre[3], radius;
    int32_t texno, shade;
    float ambient;
    float face[4], face_offset[4];
    int32_t len;
} GROUP;

/* what lights a vertex, of a light */
typedef struct {
    int32_t type;
    float view_pos[3], view_dir[3];
    float radius, radius_sq, cutoff_cos, cutoff_scale;
    float atten[3], diffuse[3];
} LITE;

/* several lights as a model is lit by them, those that are on */
typedef struct {
    uint32_t on;
    float ambient[3];
    LITE l[16];
} LITES;

/* the settings the drawing takes, as they were when a model was noted (nl_late.h). They seldom change from one model to the
   next, so a note of theirs is made only when they do */
typedef struct {
    float near_w, ambient;
    float fade[3], fade_offset[3];
    uint32_t or_gp[2];
    int32_t blend, saturate;
    float focus[2], size[2];
    float satu[2];
    void (*vtx_mode)(void);
    uint8_t box[5][4];              /* nl_ta.c's rectangles */
} SET;

/* the nlObjPut call being drawn */
typedef struct {
    float near_w;
    float light[3], specular[3];
    float ambient, trnsl;
    int ml, satu;
    const LITES* lites;
    const GROUP* g;
    int shade;
    float lit_ambient;
    unsigned lights;        /* those that reach the group */
    int cut;                /* it may cross the near limit */
    RD_STATE state;
    NL_HEAD head;           /* the parameters' header (nl_param.h) */
    int stage;              /* of a stage whose textures are one level smaller, but for the ground's (nl_mip_stage) */
    uint32_t as_is;         /* the header's w[2] as the group has it */
    int flat, boxed;
    float box[4];           /* the pixels drawn: the screen, or the header's rectangle of tiles (boxed) */
    ptrdiff_t moved;        /* the model is a copy in its note, so far from its own place */
} PUT;

static int saturate;
/* the drawing's side */
static SET set;
static MTX cam;                         /* the model's matrix */
static LITES lites;
static float face[4], face_offset[4];   /* the last a group gave: the tile accelerator keeps them */

#define VTX_MAX 4096
static VTX vtx[VTX_MAX];
static RD_VTX out[VTX_MAX];

/* FIPR rounded once, not the hardware's: what a model is lit with is only drawn, and this is done for each vertex */
static inline float dot(const float* a, const float* b) {
    return (float)((double)a[0] * b[0] + (double)a[1] * b[1] + (double)a[2] * b[2]);
}

static inline uint32_t byte(float f) {
    return f > 0.0f ? f < 1.0f ? (uint32_t)(f * 255.0f) : 255 : 0;
}

static uint32_t argb(const float* c) {
    return byte(c[0]) << 24 | byte(c[1]) << 16 | byte(c[2]) << 8 | byte(c[3]);
}

static void unpack(uint32_t c, float* f) {
    f[0] = (float)(c >> 24) * (1.0f / 255.0f);
    f[1] = (float)(c >> 16 & 255) * (1.0f / 255.0f);
    f[2] = (float)(c >> 8 & 255) * (1.0f / 255.0f);
    f[3] = (float)(c & 255) * (1.0f / 255.0f);
}

/* ---- several lights ---- */

static void lite_of(const NLLIGHT* l, LITE* o) {
    o->type = l->type;
    memcpy(o->view_pos, l->view_pos, sizeof o->view_pos);
    memcpy(o->view_dir, l->view_dir, sizeof o->view_dir);
    o->radius = l->radius, o->radius_sq = l->radius_sq;
    o->cutoff_cos = l->cutoff_cos, o->cutoff_scale = l->cutoff_scale;
    memcpy(o->atten, l->atten, sizeof o->atten);
    memcpy(o->diffuse, &l->diffuse[1], sizeof o->diffuse);
}

static void lites_now(LITES* o) {
    int i;
    o->on = (uint32_t)nl_lightOn & 0xFFFF;
    memcpy(o->ambient, &nl_global_ambient[1], sizeof o->ambient);
    for (i = 0; o->on >> i; i++) {
        if (o->on >> i & 1) {
            lite_of(&nl_light[i], &o->l[i]);
        }
    }
}

static unsigned lights_reaching(const LITES* ls, const GROUP* g) {
    unsigned mask = 0, i;
    for (i = 0; i < 16; i++) {
        const LITE* l = &ls->l[i];
        float v[3], d;
        if (!(ls->on >> i & 1)) {
            continue;
        }
        if (l->type == LIGHT_PARALLEL) {
            mask |= 1u << i;
            continue;
        }
        if (l->type != LIGHT_POINT && l->type != LIGHT_SPOT) {
            continue;
        }
        v[0] = l->view_pos[0] - g->centre[0];
        v[1] = l->view_pos[1] - g->centre[1];
        v[2] = l->view_pos[2] - g->centre[2];
        d = sqrtf(dot(v, v));
        if (d > l->radius + g->radius) {
            continue;
        }
        if (l->type == LIGHT_SPOT && !(g->radius > d) && dot(v, l->view_dir) > 0.0f) {
            continue;
        }
        mask |= 1u << i;
    }
    return mask;
}

/* the light a vertex gets, by channel */
static void light_ml(const PUT* p, const float* pos, const float* n, float* rgb) {
    unsigned i;
    rgb[0] = p->lites->ambient[0] * p->g->ambient;
    rgb[1] = p->lites->ambient[1] * p->g->ambient;
    rgb[2] = p->lites->ambient[2] * p->g->ambient;
    for (i = 0; p->lights >> i; i++) {
        const LITE* l = &p->lites->l[i];
        float k;
        if (!(p->lights >> i & 1)) {
            continue;
        }
        if (l->type == LIGHT_PARALLEL) {
            k = dot(l->view_dir, n);
            if (!(k > 0.0f)) {
                continue;
            }
        } else {
            float v[3] = { l->view_pos[0] - pos[0], l->view_pos[1] - pos[1], l->view_pos[2] - pos[2] };
            float d2 = dot(v, v), s, d, a;
            k = dot(v, n);
            if (!(k > 0.0f) || !(l->radius_sq > d2)) {
                continue;
            }
            s = 1.0f / sqrtf(d2);
            d = d2 * s;
            k *= s;
            if (l->type == LIGHT_SPOT) {
                float c = -dot(v, l->view_dir) * s;
                if (l->cutoff_cos > c) {
                    continue;
                }
                k *= (c - l->cutoff_cos) * l->cutoff_scale;
            }
            a = l->atten[0] + d * l->atten[1] + d2 * l->atten[2];
            if (a > 1.0f) {
                k /= a;
            }
        }
        rgb[0] += k * l->diffuse[0];
        rgb[1] += k * l->diffuse[1];
        rgb[2] += k * l->diffuse[2];
    }
}

void nlLightViewTrans(void) {
    int i;
    if (nl_light_mode <= 0) {
        nlCalcVector(nl_light[0].dir, nl_light[0].model_dir);
        return;
    }
    for (i = 0; i < 16; i++) {
        if (*(int32_t*)&nl_light[i] > 0) {
            nlCalcVector(nl_light[i].dir, nl_light[i].model_dir);
            nlCalcPoint(nl_light[i].pos, nl_light[i].model_pos);
        }
    }
}

/* ---- a vertex ---- */

void nlObjPut_vtxcolbridge_spd_x(void) {
}

void nlObjPut_vtxcolbridge_spd_ofst_x(void) {
}

/* one whose record has its colour: packed, with a packed normal if its top byte says so */
static void color_vertex(const PUT* p, const uint8_t* r, VTX* v) {
    uint32_t base, offset;
    float f = 0.0f;
    int k;
    memcpy(&base, r + 16, 4);
    unpack(base, v->base);
    memset(v->offset, 0, sizeof v->offset);
    if (set.vtx_mode != NULL) {
        if (set.vtx_mode == nlObjPut_vtxcolbridge_spd_ofst_x) {
            memcpy(&offset, r + 20, 4);
            unpack(offset, v->offset);
        }
        return;
    }
    v->base[0] *= p->trnsl;
    for (k = 0; k < 3; k++) {
        v->base[k + 1] *= set.fade[k];
    }
    if ((int8_t)r[15] > 0) {
        float n[3] = { (float)(int8_t)r[14], (float)(int8_t)r[13], (float)(int8_t)r[12] };
        f = dot(n, p->light);
        f = p->ambient + (f > 0.0f ? f * 0x1.020408p-7f : 0.0f);
        for (k = 1; k < 4; k++) {
            v->base[k] *= f;
        }
    }
}

static void lit_vertex(const PUT* p, const float* pos, const float* n, VTX* v) {
    float i = 1.0f, o = 0.0f;
    int k;
    if (p->ml) {
        float rgb[3] = { 1.0f, 1.0f, 1.0f };
        if (p->shade >= 0) {
            light_ml(p, pos, n, rgb);
        }
        v->base[0] = face[0];
        for (k = 0; k < 3; k++) {
            v->base[k + 1] = face[k + 1] * rgb[k];
        }
        memset(v->offset, 0, sizeof v->offset);
        return;
    }
    if (p->shade >= 0) {
        float d = dot(n, p->light);
        i = p->lit_ambient;
        if (d > 0.0f) {
            i += d;
            if (p->shade > 0) {
                int at = (int)dot(n, p->specular);
                if (at > 309) {
                    at -= 309;
                    o = nl_specular_tbl[p->shade & 31][at < 128 ? at : 127];
                }
            }
        }
        if (p->satu) {
            o += set.satu[0] * (i + set.satu[1]);
        }
    }
    i = i < 0.0f ? 0.0f : i > 1.0f ? 1.0f : i;
    o = o < 0.0f ? 0.0f : o > 1.0f ? 1.0f : o;
    v->base[0] = face[0];
    v->offset[0] = face_offset[0];
    for (k = 1; k < 4; k++) {
        v->base[k] = face[k] * i;
        v->offset[k] = face_offset[k] * o;
    }
}

/* a record's place alone */
static const uint8_t* corner(const uint8_t* at, VTX* v) {
    const uint8_t *r = at, *next = at + 32;
    int32_t w[2];
    float pos[3];
    double x, y, z;
    memcpy(w, at, 8);
    if (!(w[0] & 1)) {
        next = at + 8;
        r = next + w[1];
    }
    memcpy(pos, r, 12);
    memset(v, 0, sizeof *v);
    x = pos[0], y = pos[1], z = pos[2];
    v->w = (float)(x * cam.m[0][0] + y * cam.m[1][0] + z * cam.m[2][0] + cam.m[3][0]);
    v->x = (float)(x * cam.m[0][1] + y * cam.m[1][1] + z * cam.m[2][1] + cam.m[3][1]);
    v->y = (float)(x * cam.m[0][2] + y * cam.m[1][2] + z * cam.m[2][2] + cam.m[3][2]);
    return next;
}

/* a record, and the next one's place */
static const uint8_t* vertex(const PUT* p, const uint8_t* at, VTX* v) {
    const uint8_t *r = at, *next = at + 32;
    int32_t w[2];
    float pos[3], n[3];
    double x, y, z;
    memcpy(w, at, 8);
    if (!(w[0] & 1)) {
        next = at + 8;
        r = next + w[1];
    }
    memcpy(pos, r, 12);
    memcpy(&v->u, r + 24, 8);
    x = pos[0], y = pos[1], z = pos[2];
    v->w = (float)(x * cam.m[0][0] + y * cam.m[1][0] + z * cam.m[2][0] + cam.m[3][0]);
    v->x = (float)(x * cam.m[0][1] + y * cam.m[1][1] + z * cam.m[2][1] + cam.m[3][1]);
    v->y = (float)(x * cam.m[0][2] + y * cam.m[1][2] + z * cam.m[2][2] + cam.m[3][2]);
    if (p->g->shade == -3) {
        color_vertex(p, r, v);
    } else {
        memcpy(n, r + 12, 12);
        lit_vertex(p, pos, n, v);
    }
    return next;
}

/* ---- strips and triangles ---- */

static void place(const VTX* v, RD_VTX* o) {
    float z = 1.0f / v->w;
    o->x = v->x * z;
    o->y = v->y * z;
    o->z = z;
    o->u = v->u;
    o->v = v->v;
    o->base = argb(v->base);
    o->offset = argb(v->offset);
}

static void part_way(const VTX* a, const VTX* b, float t, VTX* o) {
    const float *fa = (const float*)a, *fb = (const float*)b;
    float* fo = (float*)o;
    unsigned i;
    for (i = 0; i < sizeof *o / 4; i++) {
        fo[i] = fa[i] + (fb[i] - fa[i]) * t;
    }
}

static void between(const VTX* a, const VTX* b, float near_w, VTX* o) {
    part_way(a, b, (near_w - a->w) / (b->w - a->w), o);
    o->w = near_w;
}

/* the part of a triangle past the near limit: 0, 3 or 4 corners */
static int cut(const VTX* const t[3], float near_w, VTX* o) {
    int i, n = 0;
    for (i = 0; i < 3; i++) {
        const VTX *a = t[i], *b = t[(i + 1) % 3];
        if (!(a->w < near_w)) {
            o[n++] = *a;
        }
        if ((a->w < near_w) != (b->w < near_w)) {
            between(a, b, near_w, &o[n++]);
        }
    }
    return n;
}

/* a cut triangle's corners, in order around it, as a strip of the parameters; first cut at the rectangle, which the
   core doesn't know */
static void send_cut(const PUT* p, const VTX* v, int n) {
    VTX a[2][8];
    NL_TV* o;
    int side, i, w = 0;
    memcpy(a[0], v, (size_t)n * sizeof *v);
    for (side = 0; p->boxed && side < 4 && n >= 3; side++, w ^= 1) {
        float sign = side < 2 ? 1.0f : -1.0f, limit = p->box[side];
        int m = 0;
        for (i = 0; i < n; i++) {
            const VTX *s = &a[w][i], *t = &a[w][(i + 1) % n];
            float ds = ((side & 1 ? s->y : s->x) - limit * s->w) * sign, dt = ((side & 1 ? t->y : t->x) - limit * t->w) * sign;
            if (ds >= 0.0f) {
                a[w ^ 1][m++] = *s;
            }
            if ((ds >= 0.0f) != (dt >= 0.0f)) {
                part_way(s, t, ds / (ds - dt), &a[w ^ 1][m++]);
            }
        }
        n = m;
    }
    if (n < 3 || (o = nl_param_room(&p->head, n)) == NULL) {
        return;
    }
    for (i = 0; i < n; i++) {
        RD_VTX r;
        place(&a[w][i == 0 ? 0 : i & 1 ? (i + 1) / 2 : n - i / 2], &r);
        o[i] = (NL_TV){ 0xE0000000u | (uint32_t)(i == n - 1) << 28, r.x, r.y, r.z, r.u, r.v, r.base, r.offset };
    }
}

static void cut_triangle(const PUT* p, const VTX* a, const VTX* b, const VTX* c, const VTX* last) {
    const VTX* t[3] = { a, b, c };
    VTX o[4];
    RD_VTX r[4];
    int n = cut(t, p->near_w, o), i;
    if (n < 3) {
        return;
    }
    for (i = 0; i < n; i++) {
        if (p->flat) {
            memcpy(o[i].base, last->base, sizeof o[i].base);
            memcpy(o[i].offset, last->offset, sizeof o[i].offset);
        }
        place(&o[i], &r[i]);
    }
    if (nl_send) {
        send_cut(p, o, n);
        return;
    }
    if (n == 4) {
        RD_VTX s = r[2];
        r[2] = r[3];
        r[3] = s;
    }
    rd_strip(&p->state, r, n);
}

static void strip(const PUT* p, int n, int triangles) {
    int i, behind = 0;
    if (p->cut) {
        for (i = 0; i < n; i++) {
            behind |= vtx[i].w < p->near_w;
        }
    }
    NL_COUNT(
        for (i = 0; i < n; i++) {
            place(&vtx[i], &out[i]);
        }
        nl_count_run(&p->state, out, n, triangles, behind);
    )
    if (!behind) {
        for (i = 0; i < n; i++) {
            place(&vtx[i], &out[i]);
        }
        if (!triangles) {
            rd_strip(&p->state, out, n);
        } else {
            for (i = 0; i + 2 < n; i += 3) {
                rd_strip(&p->state, &out[i], 3);
            }
        }
        return;
    }
    for (i = 0; i + 2 < n; i += triangles ? 3 : 1) {
        const VTX* v = &vtx[i];
        if (!triangles && (i & 1)) {
            cut_triangle(p, &v[1], &v[0], &v[2], &v[2]);
        } else {
            cut_triangle(p, &v[0], &v[1], &v[2], &v[2]);
        }
    }
}

#ifdef DOA2_COUNT
static void count_vertex(const PUT* p, const uint8_t* at) {
    NL_ADD(C_VTX, 1);
    NL_ADD(C_VTX_SHARED, !(at[0] & 1));
    NL_ADD(p->g->shade == -3 ? C_VTX_COL : p->ml ? C_VTX_ML : C_VTX_LIT, 1);
    NL_ADD(C_VTX_SPEC, p->g->shade != -3 && !p->ml && p->shade > 0);
}

/* the vertices of a group's runs */
static int count_vertices(const uint8_t* at) {
    int32_t head[2];
    int sum = 0;
    for (;;) {
        int n;
        memcpy(head, at, 8);
        if (head[0] <= 0) {
            return sum;
        }
        at += 8;
        n = head[0] >> 3 & 1 ? head[1] * 3 : head[1];
        for (sum += n; n > 0; n--) {
            at += at[0] & 1 ? 32 : 8;
        }
    }
}

/* 1: a vertex with its own colour is lit too */
static int count_normals(const uint8_t* at) {
    int32_t head[2];
    int n;
    for (;;) {
        memcpy(head, at, 8);
        if (head[0] <= 0 || nl_objput_vtx_mode != NULL) {
            return 0;
        }
        at += 8;
        for (n = head[0] >> 3 & 1 ? head[1] * 3 : head[1]; n > 0; n--) {
            if ((at[0] & 1) && (int8_t)at[15] > 0) {
                return 1;
            }
            at += at[0] & 1 ? 32 : 8;
        }
    }
}

static void count_group(const PUT* p, const GROUP* g, int seen) {
    int n = (int8_t)g->shade == -2 ? 0 : count_vertices((const uint8_t*)g + 80);
    NL_ADD(C_GROUP, 1);
    if (!seen) {
        NL_ADD(C_GROUP_OUT, 1);
        NL_ADD(C_OUT_VTX, n);
        return;
    }
    if (p->ml) {
        struct { float l[4], a[4]; NLLIGHT li[16]; } v;
        memset(&v, 0, sizeof v);
        memcpy(v.a, nl_global_ambient, 16);
        memcpy(v.li, nl_light, sizeof v.li);
        nl_count_group((const uint8_t*)g, 80 + g->len, &v, sizeof v, &cam, sizeof cam, n);
    } else {
        float v[11] = { p->light[0], p->light[1], p->light[2], p->ambient, p->trnsl, nl_fade_color[0], nl_fade_color[1],
                        nl_fade_color[2], 0, 0, 0 };
        int k;
        if ((int8_t)g->shade > 0) {
            memcpy(v + 8, p->specular, 12);
        } else if ((int8_t)g->shade == -3 && !count_normals((const uint8_t*)g + 80)) {
            memset(v, 0, 16);
        }
        /* to less than a colour's step: the light goes through the camera's matrix and back, and its last bits move */
        for (k = 0; k < 11; k++) {
            v[k] = floorf(v[k] * (k < 8 ? 256.0f : 1.0f) + 0.5f);
        }
        nl_count_group((const uint8_t*)g, 80 + g->len, v, sizeof v, &cam, sizeof cam, n);
    }
}
#endif

/* a group's runs: a word of flags, a count, the vertices; a word not above 0 ends them */
static void runs(PUT* p, const uint8_t* at, uint32_t isp) {
    int32_t head[2];
    PROF_COUNT(PC_GROUPS, 1);
    for (;;) {
        int n, i, triangles;
        memcpy(head, at, 8);
        if (head[0] <= 0) {
            return;
        }
        at += 8;
        triangles = head[0] >> 3 & 1;
        n = triangles ? head[1] * 3 : head[1];
        if (n < 0 || n > VTX_MAX) {
            host_log("model: a run of %d vertices", n);
            return;
        }
        PROF_COUNT(PC_STRIPS_IN, 1);
        PROF_COUNT(PC_TRIS_IN, triangles ? n / 3 : n - 2);
        PROF_COUNT(PC_VERTS_IN, n);
        p->state.cull = (uint8_t)((head[0] & 3) ^ ((int32_t)set.or_gp[0] < 0));
        p->state.flat = !(head[0] >> 6 & 1);
        p->flat = p->state.flat;
        for (i = 0; i < n; i++) {
            NL_COUNT(count_vertex(p, at);)
            at = vertex(p, at, &vtx[i]);
        }
        strip(p, n, triangles);
    }
    (void)isp;
}

/* ---- a group's runs as parameters ---- */

#define OWN_MAX 16384           /* vertices turned at once: the group's own */
#define RUN_MAX 4096
#define AT_MAX 0x10000

typedef struct {
    uint16_t first, n;          /* its corners in idx */
    uint8_t triangles, cull, flat;
} RUN;

/* a group's runs gathered: own, its vertices' records, each once; idx, the runs' corners as numbers in own */
typedef struct {
    const uint8_t* const* own;
    const uint16_t* idx;
    const RUN* run;
    int nrun, nown, nidx;
    uint32_t triangles;
    int ground;                 /* flat_ground's answer, for a stage that needs it */
} RUNS;

static const uint8_t* own_to[OWN_MAX];
static uint16_t idx_to[4 * OWN_MAX];
static RUN run_to[RUN_MAX];
static NL_PLACE places[OWN_MAX + 3];
static uint8_t past[OWN_MAX + 3];       /* the sides of the screen they are beyond */
static NL_TV made[OWN_MAX];             /* lit and ready to send */
static uint16_t own_at[AT_MAX];         /* a record's number, by its offset in the group, by 8 */
static uint16_t want[OWN_MAX + 1];
static uint8_t wanted[OWN_MAX];         /* 1: in want, or lit already */
static const uint8_t* own_moved[OWN_MAX];   /* a copied model's records */
#ifdef NL_NEON
static uint8_t code[4 * OWN_MAX + 7];  /* what the three corners from each place of idx show */
#endif

static void turn(const PUT* p, const uint8_t* const* own, int n) {
    int i;
#ifdef NL_NEON
    if (nl_neon) {
        nl_neon_turn(own, n, &cam, p->box, places, past);
        return;
    }
#endif
    for (i = 0; i < n; i++) {
        float pos[3];
        NL_PLACE* o = &places[i];
        double x, y, z;
        float w, sx, sy;
        memcpy(pos, own[i], 12);
        x = pos[0], y = pos[1], z = pos[2];
        w = (float)(x * cam.m[0][0] + y * cam.m[1][0] + z * cam.m[2][0] + cam.m[3][0]);
        sx = (float)(x * cam.m[0][1] + y * cam.m[1][1] + z * cam.m[2][1] + cam.m[3][1]);
        sy = (float)(x * cam.m[0][2] + y * cam.m[1][2] + z * cam.m[2][2] + cam.m[3][2]);
        o->w = w;
        o->z = 1.0f / w;
        o->x = sx * o->z;
        o->y = sy * o->z;
        past[i] = (uint8_t)((o->x < p->box[0]) | (o->y < p->box[1]) << 1 | (o->x > p->box[2]) << 2 |
                  (o->y > p->box[3]) << 3);
    }
}

#ifdef NL_NEON
static int light_neon(const PUT* p, const uint8_t* const* own, int n) {
    NL_LIGHT l;
    if (p->g->shade != -3 && p->ml) {
        return 0;
    }
    memcpy(l.light, p->light, sizeof l.light);
    memcpy(l.fade, set.fade, sizeof l.fade);
    l.trnsl = p->trnsl;
    l.as_is = set.vtx_mode != NULL;
    l.offset = set.vtx_mode == nlObjPut_vtxcolbridge_spd_ofst_x;
    if (p->g->shade == -3) {
        l.ambient = p->ambient;
        nl_neon_colored(&l, own, want, n, places, made);
        return 1;
    }
    memcpy(l.specular, p->specular, sizeof l.specular);
    memcpy(l.face, face, sizeof l.face);
    memcpy(l.face_offset, face_offset, sizeof l.face_offset);
    l.ambient = p->lit_ambient;
    l.lit = p->shade >= 0;
    l.shine = p->shade > 0 ? nl_specular_tbl[p->shade & 31] : NULL;
    l.satu = p->satu;
    l.satu_scale = set.satu[0];
    l.satu_from = set.satu[1];
    nl_neon_lit(&l, own, want, n, places, made);
    return 1;
}
#endif

/* the colours and texels of the vertices wanted */
static void light(const PUT* p, const uint8_t* const* own, int n) {
    int i;
#ifdef NL_NEON
    if (nl_neon && light_neon(p, own, n)) {
        return;
    }
#endif
    for (i = 0; i < n; i++) {
        int k = want[i];
        const uint8_t* r = own[k];
        NL_TV* o = &made[k];
        VTX v;
        if (p->g->shade == -3) {
            color_vertex(p, r, &v);
        } else {
            float pos[3], normal[3];
            memcpy(pos, r, 12);
            memcpy(normal, r + 12, 12);
            lit_vertex(p, pos, normal, &v);
        }
        o->pcw = 0xE0000000u;
        o->x = places[k].x, o->y = places[k].y, o->z = places[k].z;
        memcpy(&o->u, r + 24, 8);
        o->base = argb(v.base);
        o->offset = argb(v.offset);
    }
}

/* 1: the triangle is before the near limit and past one side of the rectangle, each corner by a thousandth of the
   largest term of the three: send_cut would send none of it, as a corner it makes on an earlier side lies between two
   of these but for its sums' rounding, a millionth of that term */
static int outside(const PUT* p, const VTX* v) {
    int side, i;
    if (v[0].w < p->near_w || v[1].w < p->near_w || v[2].w < p->near_w) {
        return 0;
    }
    for (side = 0; side < 4; side++) {
        float sign = side < 2 ? 1.0f : -1.0f, limit = p->box[side], by[3], size = 0.0f;
        for (i = 0; i < 3; i++) {
            float at = side & 1 ? v[i].y : v[i].x, edge = limit * v[i].w;
            by[i] = (edge - at) * sign;
            size = fmaxf(size, fabsf(at) + fabsf(edge));
        }
        size *= 0.001f;
        if (by[0] > size && by[1] > size && by[2] > size) {
            return 1;
        }
    }
    return 0;
}

/* a run with a vertex nearer than the near limit, or past the rectangle. In a rectangle (the select screen's fighters,
   most of whom is below theirs) a vertex is lit only for a triangle that may show */
static void send_behind(PUT* p, const uint8_t* const* own, const uint16_t* at, int n, int triangles) {
    static uint8_t lit[VTX_MAX];
    int i, k;
    for (i = 0; i < n; i++) {
        if (p->boxed) {
            corner(own[at[i]], &vtx[i]);
        } else {
            vertex(p, own[at[i]], &vtx[i]);
        }
    }
    memset(lit, !p->boxed, (size_t)n);
    for (i = 0; i + 2 < n; i += triangles ? 3 : 1) {
        VTX* v = &vtx[i];
        if (p->boxed && outside(p, v)) {
            continue;
        }
        for (k = 0; k < 3; k++) {
            if (!lit[i + k]) {
                vertex(p, own[at[i + k]], &v[k]);
                lit[i + k] = 1;
            }
        }
        k = !triangles && (i & 1);
        cut_triangle(p, &v[k], &v[!k], &v[2], &v[2]);
    }
}

#ifdef DOA2_COUNT
static void save_group(const PUT* p, FILE* f) {
    NL_BENCH_GROUP b;
    memset(&b, 0, sizeof b);
    b.bytes = (uint32_t)(80 + p->g->len + 3 + 8) & ~3u;        /* the word after it, which ends its runs, too */
    memcpy(b.xm, &cam, sizeof b.xm);
    b.near_w = p->near_w, b.ambient = p->ambient, b.trnsl = p->trnsl, b.lit_ambient = p->lit_ambient;
    memcpy(b.light, p->light, 12), memcpy(b.specular, p->specular, 12), memcpy(b.box, p->box, 16);
    memcpy(b.face, face, 16), memcpy(b.face_offset, face_offset, 16);
    memcpy(b.fade, nl_fade_color, 12), memcpy(b.satu_threshold, nl_satu_threshold, 8);
    b.lights = p->lights, b.gp0 = nl_or_GP[0];
    b.ml = p->ml, b.satu = p->satu, b.shade = p->shade, b.cut = p->cut, b.boxed = p->boxed;
    b.mode = nl_objput_vtx_mode == NULL ? 0 : nl_objput_vtx_mode == nlObjPut_vtxcolbridge_spd_ofst_x ? 2 : 1;
    b.list = p->head.list;
    memcpy(b.head, p->head.w, 32);
    fwrite(&b, sizeof b, 1, f);
    fwrite(p->g, b.bytes, 1, f);
}

void nl_count_groups_end(FILE* f) {
    uint32_t none = 0;
    fwrite(&none, 4, 1, f);
    fwrite(nl_specular_tbl, sizeof nl_specular_tbl, 1, f);
    fwrite(nl_light, sizeof nl_light, 1, f);
    fwrite(nl_global_ambient, sizeof nl_global_ambient, 1, f);
}
#endif

/* a mirrored model's strips turn the other way */
static int turned_over(void) {
    return (int32_t)set.or_gp[0] < 0;
}

/* the runs' stretches that show, in their order; a run to be cut has one, with n 0 */
#define PIECES 8192
static struct {
    uint16_t run, from, n;
} piece[PIECES + NL_SEGS];

static void put_pieces(PUT* p, const RUNS* g, int npiece) {
    int i;
#ifndef NL_NEON
    int k;
#endif
    for (i = 0; i < npiece; i++) {
        int r = piece[i].run, n = piece[i].n;
        const RUN* run = &g->run[r];
        const int odd = !run->triangles && (piece[i].from & 1);
        const uint16_t* at = &g->idx[run->first + piece[i].from];
        NL_TV* o;
        nl_param_run(&p->head, run->cull ^ turned_over(), run->flat);
        if (n == 0) {
            p->flat = run->flat;
            send_behind(p, g->own, at, run->n, run->triangles);
            continue;
        }
        o = nl_param_room(&p->head, n + odd);
        if (o == NULL) {
            continue;
        }
        if (odd) {
            *o++ = made[at[0]];     /* nl_param_shown */
        }
        if (p->head.want != 0) {
            nl_param_look(&p->head, &made[at[0]], &made[at[1]], &made[at[2]]);
        }
#ifdef NL_NEON
        nl_neon_put(o, made, at, n);
#else
        for (k = 0; k < n; k++) {
            o[k] = made[at[k]];
        }
#endif
        o[n - 1].pcw = 0xF0000000u;
    }
}

static int keep_way = -1;               /* DOA2_GROUPS: 0 none kept, 2 each compared with its records every time */

/* the runs gathered: turned, tested, what shows lit and sent */
static void send_gathered(PUT* p, const RUNS* g) {
    static uint16_t segs[NL_SEGS][2];
    int r, i, k, nwant = 0, npiece = 0;
    const int over = turned_over();
    PROF_DETAIL(t);
    PROF_COUNT(PC_VERTS_TURNED, g->nown);
    turn(p, g->own, g->nown);
#ifdef NL_NEON
    if (nl_neon) {
        nl_neon_corners(places, past, g->idx, g->nidx, code);
    }
#endif
    PROF_STEP(PZ_NLG_TURN, t);
    memset(wanted, 0, (size_t)g->nown);
    for (r = 0; r < g->nrun; r++) {
        const RUN* run = &g->run[r];
        const uint16_t* at = &g->idx[run->first];
        int n = run->n, behind = 0, nseg;
        if (p->cut | p->boxed) {
            for (i = 0; i < n; i++) {
                behind |= places[at[i]].w < p->near_w || (p->boxed && past[at[i]]);
            }
        }
        if (behind) {
            piece[npiece].run = (uint16_t)r, piece[npiece].from = 0, piece[npiece++].n = 0;
            nseg = 0;
#ifdef NL_NEON
        } else if (nl_neon) {
            nseg = nl_param_coded(run->cull ^ over, places, at, code + run->first, n, run->triangles, segs);
#endif
        } else {
            nseg = nl_param_shown(run->cull ^ over, places, past, at, n, run->triangles, segs);
        }
        for (i = 0; i < nseg; i++) {
            piece[npiece].run = (uint16_t)r, piece[npiece].from = segs[i][0];
            piece[npiece++].n = (uint16_t)(segs[i][1] - segs[i][0] + 1);
            for (k = segs[i][0]; k <= segs[i][1]; k++) {
                want[nwant] = at[k];
                nwant += !wanted[at[k]];
                wanted[at[k]] = 1;
            }
        }
        if (npiece >= PIECES || r == g->nrun - 1) {
            PROF_STEP(PZ_NLG_FIND, t);
            light(p, g->own, nwant);
            PROF_STEP(PZ_NLG_LIGHT, t);
            put_pieces(p, g, npiece);
            PROF_STEP(PZ_NLG_PUT, t);
            nwant = npiece = 0;
        }
    }
}

/* the runs from *at on, up to their end or to what fits here: 1, and *at is the rest's */
static int gather(const uint8_t* group, const uint8_t** from, RUNS* g) {
    const uint8_t* at = *from;
    int32_t head[2];
    int nrun = 0, nown = 0, nidx = 0, more = 0;
    g->triangles = 0;
    for (;;) {
        int n, i, triangles;
        memcpy(head, at, 8);
        if (head[0] <= 0) {
            break;
        }
        triangles = head[0] >> 3 & 1;
        n = triangles ? head[1] * 3 : head[1];
        if (n < 0 || n > VTX_MAX) {
            host_log("model: a run of %d vertices", n);
            break;
        }
        if (nrun == RUN_MAX || nown + n > OWN_MAX || nidx + n > 4 * OWN_MAX) {
            more = 1;
            break;
        }
        at += 8;
        g->triangles += (uint32_t)(triangles ? n / 3 : n - 2);
        run_to[nrun].first = (uint16_t)nidx;
        run_to[nrun].n = (uint16_t)n;
        run_to[nrun].triangles = (uint8_t)triangles;
        run_to[nrun].cull = head[0] & 3;
        run_to[nrun++].flat = !(head[0] >> 6 & 1);
        for (i = 0; i < n; i++) {
            const uint8_t* r = at;
            int32_t w[2];
            uint32_t k;
            memcpy(w, at, 8);
            if (w[0] & 1) {
                at += 32;
            } else {
                at += 8;
                r = at + w[1];
            }
            k = (uint32_t)(r - group) / 8;
            if (k < AT_MAX && own_at[k] < nown && own_to[own_at[k]] == r) {
                idx_to[nidx++] = own_at[k];
                continue;
            }
            if (k < AT_MAX) {
                own_at[k] = (uint16_t)nown;
            }
            own_to[nown] = r;
            idx_to[nidx++] = (uint16_t)nown++;
        }
    }
    g->own = own_to, g->idx = idx_to, g->run = run_to;
    g->nrun = nrun, g->nown = nown, g->nidx = nidx;
    *from = at;
    return more;
}

/* Groups gathered once and kept, since the way through one's records takes as long as the turning of its vertices. Only those
   in the NAOMI's memory, where files are loaded: what the game writes into one afterwards are places, normals and
   colours, never what this is made of. A file that goes over any of them drops them all */
#define KEEP_SLOTS 4096
#define KEEP_BYTES 0x300000

static struct {
    const uint8_t* group;
    const RUNS* runs;
} kept[KEEP_SLOTS];
static int nkept;
static uint32_t kept_from, kept_to;     /* the memory they are in */
static union {
    uint8_t at[KEEP_BYTES];
    void* align;
} keep;
static uint32_t keep_used;
static int keep_any;                    /* vr2_bench.c: those elsewhere too */

static void forget_all(void) {
    if (nkept != 0) {
        memset(kept, 0, sizeof kept);
        nkept = 0, keep_used = 0;
    }
    kept_from = UINT32_MAX, kept_to = 0;
}

typedef struct {
    uint32_t to, n;
} LOADED;

static void run_loaded(const void* d) {
    uint32_t a = ((const LOADED*)d)->to, n = ((const LOADED*)d)->n;
    a = a - NAOMI_RAM_P2 < NAOMI_RAM_SIZE ? a - NAOMI_RAM_P2 + NAOMI_RAM_BASE : a;
    if (nkept != 0 && a < kept_to && a + n > kept_from) {
        forget_all();
    }
}

void nl_groups_loaded(const void* to, uint32_t n) {
    LOADED* l = nl_late_put(run_loaded, sizeof *l);
    l->to = (uint32_t)(uintptr_t)to, l->n = n;
    nl_late_go(NULL);
}

static unsigned slot_of(const uint8_t* group) {
    unsigned i = (uint32_t)(uintptr_t)group * 2654435761u >> 20;
    while (kept[i].group != NULL && kept[i].group != group) {
        i = (i + 1) % KEEP_SLOTS;
    }
    return i;
}

static void* keep_copy(const void* from, uint32_t n) {
    void* p = keep.at + keep_used;
    memcpy(p, from, n);
    keep_used += (n + 7) & ~7u;
    return p;
}

static const RUNS* keep_runs(const RUNS* g, const uint8_t* group, uint32_t len) {
    const uint32_t n = (uint32_t)sizeof *g + (uint32_t)g->nown * sizeof *g->own + (uint32_t)g->nrun * sizeof *g->run +
                       (uint32_t)g->nidx * sizeof *g->idx + 32, at = (uint32_t)(uintptr_t)group;
    unsigned i;
    RUNS k = *g;
    if (n > KEEP_BYTES) {
        return g;
    }
    if (nkept >= KEEP_SLOTS * 3 / 4 || keep_used + n > KEEP_BYTES) {
        forget_all();
    }
    k.own = keep_copy(g->own, (uint32_t)g->nown * sizeof *g->own);
    k.run = keep_copy(g->run, (uint32_t)g->nrun * sizeof *g->run);
    k.idx = keep_copy(g->idx, (uint32_t)g->nidx * sizeof *g->idx);
    i = slot_of(group);
    kept[i].group = group;
    kept[i].runs = keep_copy(&k, sizeof k);
    nkept++;
    kept_from = at < kept_from ? at : kept_from;
    kept_to = at + len > kept_to ? at + len : kept_to;
    return kept[i].runs;
}

/* DOA2_GROUPS=2: a group kept against its records as they are */
static void keep_check(const RUNS* k, const uint8_t* group, const uint8_t* at) {
    static unsigned bad;
    RUNS g;
    if ((gather(group, &at, &g) || g.nrun != k->nrun || g.nown != k->nown || g.nidx != k->nidx ||
         memcmp(g.own, k->own, (size_t)g.nown * sizeof *g.own) != 0 || memcmp(g.idx, k->idx, (size_t)g.nidx * sizeof *g.idx) != 0 ||
         memcmp(g.run, k->run, (size_t)g.nrun * sizeof *g.run) != 0) && bad++ < 20) {
        host_log("model: the group at %08X has changed since it was kept", (unsigned)(uintptr_t)group);
    }
}

/* the ground, or a ceiling: four fifths of its triangles' area lie flat, in the model's own space */
static int flat_ground(const RUNS* g) {
    double all = 0, flat = 0;
    int r, i, k;
    for (r = 0; r < g->nrun; r++) {
        const uint16_t* at = &g->idx[g->run[r].first];
        for (i = 0; i + 2 < g->run[r].n; i += g->run[r].triangles ? 3 : 1) {
            float a[3], b[3], c[3], u[3], v[3], x, y, z;
            memcpy(a, g->own[at[i]], 12), memcpy(b, g->own[at[i + 1]], 12), memcpy(c, g->own[at[i + 2]], 12);
            for (k = 0; k < 3; k++) {
                u[k] = b[k] - a[k], v[k] = c[k] - a[k];
            }
            x = u[1] * v[2] - u[2] * v[1], y = u[2] * v[0] - u[0] * v[2], z = u[0] * v[1] - u[1] * v[0];
            all += sqrtf(x * x + y * y + z * z), flat += fabsf(y);
        }
    }
    return flat > 0.8 * all;
}

/* runs()'s work, each of the group's own vertices turned and lit once however many strips refer to it */
static void send_runs(PUT* p, const uint8_t* at) {
    const uint8_t* group = at - p->moved;   /* a group is kept by its own place, a copy's records found from there */
    const RUNS* k = NULL;
    RUNS g, m;
    int more, i;
    PROF_DETAIL(t);
    NL_COUNT(if (nl_count_groups() != NULL) { save_group(p, nl_count_groups()); })
    PROF_COUNT(PC_GROUPS, 1);
    if (keep_way < 0) {
        keep_way = getenv("DOA2_GROUPS") != NULL ? atoi(getenv("DOA2_GROUPS")) : 1;
        forget_all();
    }
    if (keep_way != 0 && (k = kept[slot_of(group)].runs) != NULL && keep_way == 2 && p->moved == 0) {
        keep_check(k, group, at);
    }
    do {
        more = 0;
        if (k == NULL) {
            more = gather(group + p->moved, &at, &g);
            g.ground = p->stage && flat_ground(&g);
            for (i = 0; p->moved != 0 && i < g.nown; i++) {
                own_to[i] -= p->moved;
            }
            k = &g;
            if (keep_way != 0 && !more && at - p->moved - group <= p->g->len &&
                (keep_any || (uintptr_t)group - NAOMI_RAM_BASE < NAOMI_RAM_SIZE)) {
                k = keep_runs(&g, group, (uint32_t)p->g->len);
            }
        }
        if (p->moved != 0) {
            for (i = 0; i < k->nown; i++) {
                own_moved[i] = k->own[i] + p->moved;
            }
            m = *k;
            m.own = own_moved;
            k = &m;
        }
        PROF_STEP(PZ_NLG_PRE, t);
        if (p->stage) {
            p->head.w[2] = k->ground ? p->as_is : nl_param_smaller(&p->head, p->as_is);
        }
        PROF_COUNT(PC_STRIPS_IN, (uint32_t)k->nrun);
        PROF_COUNT(PC_TRIS_IN, k->triangles);
        PROF_COUNT(PC_VERTS_IN, (uint32_t)k->nidx);
        send_gathered(p, k);
        t = prof_detail ? prof_clock() : 0;
        k = NULL;
    } while (more);
}

/* 0 when the group's sphere is out of sight; *near: it reaches past the near limit */
static int in_sight(const float* centre, float radius, float near_w, int* near) {
    double x = centre[0], y = centre[1], z = centre[2];
    float w = (float)(x * cam.m[0][0] + y * cam.m[1][0] + z * cam.m[2][0] + cam.m[3][0]);
    float sx = (float)(x * cam.m[0][1] + y * cam.m[1][1] + z * cam.m[2][1] + cam.m[3][1]);
    float sy = (float)(x * cam.m[0][2] + y * cam.m[1][2] + z * cam.m[2][2] + cam.m[3][2]);
    float rx = radius * set.focus[0], ry = radius * set.focus[1];
    *near = 0;
    if (w - radius <= near_w) {
        if (w + radius <= near_w) {
            return 0;
        }
        *near = 1;
    }
    return sx > -rx && sy > -ry && sx <= set.size[0] * w + rx && sy <= set.size[1] * w + ry;
}

/* the model is a stage's, and that one's textures are to be smaller: the two stage slots, where the loader puts them
   (chr_load.c's stg_adr), the effects' models after them */
static int smaller_stage(const uint8_t* obj) {
    uintptr_t at = (uintptr_t)obj;
    return at >= 0x0C6A0000 && at < 0x0C9A0000 && nl_mip_stage(stg_no[at >= 0x0C820000]);
}

/* a model's note, the lights that are on after it where it is lit by several */
typedef struct {
    const uint8_t* obj;
    const uint8_t* own;     /* the model's own place, where obj is a copy of it in the note; else NULL */
    float trnsl, scale;
    float light[3], specular[3];
    int ml;
    int stage;              /* of a stage whose textures are smaller */
    MTX xm;                 /* the current matrix, in nl_load_turned_round's order */
    uint32_t on;
    float ambient[3];
    LITE lite[];
} MODEL;

static void model(const MODEL* m) {
    const uint8_t* at = m->obj + 24;
    PUT p;
    float scale = m->scale, inv = 1.0f / scale;
    const float trnsl = m->trnsl;
    int k;
    scale = fabsf(scale);
    memset(&p, 0, sizeof p);
    NL_ADD(C_PUT, 1);
    p.near_w = set.near_w;
    for (k = 0; k < 3; k++) {
        p.light[k] = m->light[k] * inv;
        p.specular[k] = m->specular[k];
    }
    p.ambient = set.ambient;
    p.trnsl = trnsl;
    p.ml = m->ml;
    p.stage = m->stage;
    p.lites = &lites;
    p.moved = m->own != NULL ? m->obj - m->own : 0;
    p.satu = set.saturate && !p.ml;
    for (;;) {
        const GROUP* g = (const GROUP*)at;
        uint32_t pcw = g->pcw, tsp;
        int seen;
        if (pcw == 0) {
            return;
        }
        __builtin_prefetch(at + 80 + g->len);
        __builtin_prefetch(at + 80 + g->len + 32);
        pcw |= set.or_gp[0];
        tsp = g->tsp | set.or_gp[1];
        if (trnsl < 1.0f) {
            pcw = (pcw | 0x02000000) & ~0x04000000u;
            tsp = ((tsp | 0x001000C0) & 0x03FFFFFF) | ((0xFCu ^ (uint32_t)set.blend) & 0xFC) << 24;
        }
        seen = in_sight(g->centre, g->radius * scale, p.near_w, &p.cut);
        NL_COUNT(count_group(&p, g, seen);)
        if (!(pcw & 0x10) && (seen || (pcw & 0x20))) {
            face[0] = g->face[0] * trnsl;
            face_offset[0] = g->face_offset[0];
            for (k = 0; k < 3; k++) {
                face[k + 1] = g->face[k + 1] * set.fade[k];
                face_offset[k + 1] = g->face_offset[k + 1] * set.fade_offset[k];
            }
        }
        if (seen && (int8_t)g->shade != -2) {
            p.g = g;
            p.shade = (int8_t)g->shade;
            p.lit_ambient = g->ambient * p.ambient;
            if (p.ml) {
                p.lights = lights_reaching(&lites, g);
            }
            if (nl_send) {
                const uint8_t* b = set.box[(pcw >> 24 & 7) % 5];
                p.boxed = (pcw >> 16 & 3) == 2 && (b[0] | b[1] || b[2] < 19 || b[3] < 14);
                p.box[0] = p.boxed ? 32.0f * b[0] : 0.0f, p.box[1] = p.boxed ? 32.0f * b[1] : 0.0f;
                p.box[2] = p.boxed ? 32.0f * (b[2] + 1) : 640.0f, p.box[3] = p.boxed ? 32.0f * (b[3] + 1) : 480.0f;
                nl_param_head(&p.head, pcw, g->isp, tsp, g->tex);
                p.as_is = p.head.w[2];
                send_runs(&p, at + 80);
            } else {
                nl_ta_state(&p.state, pcw, g->isp, tsp, g->tex);
                runs(&p, at + 80, g->isp);
            }
        }
        at += 80 + g->len;
    }
}

static void run_set(const void* d) {
    memcpy(&set, d, sizeof set);
}

static void run_model(const void* d) {
    const MODEL* m = d;
    int i, n = 0;
    PROF_DETAIL(t);
    cam = m->xm;
    if (m->ml) {
        lites.on = m->on;
        memcpy(lites.ambient, m->ambient, sizeof lites.ambient);
        for (i = 0; m->on >> i; i++) {
            if (m->on >> i & 1) {
                lites.l[i] = m->lite[n++];
            }
        }
    }
    model(m);
    PROF_STEP(PZ_NL_OBJ, t);
}

/* the settings noted, where they are others than at the last note */
static void note_set(void) {
    static SET last;
    SET s;
    memset(&s, 0, sizeof s);
    s.near_w = -nl_objput_param[P_NEAR];
    s.ambient = nl_objput_param[P_AMBIENT];
    memcpy(s.fade, nl_fade_color, sizeof s.fade);
    memcpy(s.fade_offset, nl_fade_color_offset, sizeof s.fade_offset);
    memcpy(s.or_gp, nl_or_GP, sizeof s.or_gp);
    s.blend = nl_trnsl_blend_mode;
    s.saturate = saturate;
    s.focus[0] = nl_focusX2, s.focus[1] = nl_focusY2;
    s.size[0] = nl_projectMatrixWidth, s.size[1] = nl_projectMatrixHeight;
    memcpy(s.satu, nl_satu_threshold, sizeof s.satu);
    s.vtx_mode = nl_objput_vtx_mode;
    memcpy(s.box, nl_ta_box(0), sizeof s.box);
    if (memcmp(&s, &last, sizeof s) != 0) {
        last = s;
        *(SET*)nl_late_put(run_set, sizeof s) = s;
        nl_late_go(NULL);
    }
}

static void put_model(const uint8_t* obj, float trnsl, int ml) {
    float scale = nl_scale_factor;
    MODEL* m;
    size_t size, copied;
    int i, n = 0;
    const int stage = smaller_stage(obj);   /* before a copy takes its place */
    nl_scale_factor = 1.0f;
    if (rd_discard) {
        return;
    }
    copied = nl_late_copied(obj);
    nl_param_open_put();
    note_set();
    size = sizeof *m + (ml ? (size_t)__builtin_popcount((uint32_t)nl_lightOn & 0xFFFF) : 0) * sizeof m->lite[0];
    m = nl_late_put(run_model, size + copied);
    m->own = NULL;
    if (copied != 0) {
        m->own = obj;
        obj = memcpy((uint8_t*)m + size, obj, copied);
    }
    m->obj = obj, m->trnsl = trnsl, m->scale = scale, m->ml = ml, m->stage = stage;
    memcpy(m->light, &nl_objput_param[P_LIGHT], sizeof m->light);
    memcpy(m->specular, &nl_objput_param[P_SPECULAR], sizeof m->specular);
    m->xm = nl_xm;
    if (ml) {
        m->on = (uint32_t)nl_lightOn & 0xFFFF;
        memcpy(m->ambient, &nl_global_ambient[1], sizeof m->ambient);
        for (i = 0; m->on >> i; i++) {
            if (m->on >> i & 1) {
                lite_of(&nl_light[i], &m->lite[n++]);
            }
        }
    }
    if (copied != 0) {
        nl_late_go_copy(m->own, copied);
    } else {
        nl_late_go(obj);
    }
}

/* ---- the light worked out into the model's vertices ---- */

void displaypolygondata_multilight_precalc(uint8_t* obj, void* param) {
    static float face[4], face_offset[4];
    uint8_t* at = obj + 24;
    LITES now;
    int k;
    (void)param;
    nl_scale_factor = 1.0f;
    nl_late_touch(obj, 1);
    lites_now(&now);
    for (;;) {
        GROUP* g = (GROUP*)at;
        uint8_t* r = at + 80;
        int32_t word, first;
        int shade = (int8_t)g->shade, packed = 0;
        PUT p;
        if (g->pcw == 0) {
            return;
        }
        at += 80 + g->len;
        memcpy(&word, r, 4);
        memcpy(&first, r + 20, 4);
        if (shade == -2 || (shade == -3 && first >= 0)) {
            continue;
        }
        if (shade == -3) {
            shade = (int8_t)(word >> 16);
            packed = 1;
        } else {
            word |= (int32_t)((uint32_t)(shade & 255) << 16);
            memcpy(r, &word, 4);
            g->shade = -3;
        }
        if (!(g->pcw & 0x10)) {
            memcpy(face, g->face, sizeof face);
            for (k = 0; k < 3; k++) {
                face[k + 1] *= nl_fade_color[k];
                face_offset[k + 1] = g->face_offset[k + 1] * nl_fade_color_offset[k];
            }
        }
        memset(&p, 0, sizeof p);
        p.g = g;
        p.lites = &now;
        p.lights = lights_reaching(&now, g);
        for (;;) {
            int32_t head[2];
            int n;
            memcpy(head, r, 8);
            if (head[0] <= 0) {
                break;
            }
            r += 8;
            for (n = head[0] >> 3 & 1 ? head[1] * 3 : head[1]; n > 0; n--) {
                float pos[3], v[3], rgb[3] = { 1.0f, 1.0f, 1.0f }, c[4], o[4] = { 0 };
                uint32_t u;
                memcpy(&u, r, 4);
                if (!(u & 1)) {
                    r += 8;
                    continue;
                }
                memcpy(pos, r, 12);
                if (packed) {
                    v[0] = (float)(int8_t)r[14] * 0x1.020408p-7f;
                    v[1] = (float)(int8_t)r[13] * 0x1.020408p-7f;
                    v[2] = (float)(int8_t)r[12] * 0x1.020408p-7f;
                } else {
                    memcpy(v, r + 12, 12);
                }
                if (shade >= 0) {
                    light_ml(&p, pos, v, rgb);
                }
                c[0] = face[0];
                for (k = 0; k < 3; k++) {
                    c[k + 1] = face[k + 1] * rgb[k];
                    o[k + 1] = rgb[k] > 1.0f ? face_offset[k + 1] * (rgb[k] - 1.0f) : 0.0f;
                }
                if (!packed) {
                    r[12] = (uint8_t)(int8_t)(v[2] * 127.0f);
                    r[13] = (uint8_t)(int8_t)(v[1] * 127.0f);
                    r[14] = (uint8_t)(int8_t)(v[0] * 127.0f);
                    r[15] = 0x80;
                }
                u = argb(c);
                memcpy(r + 16, &u, 4);
                u = argb(o) & 0xFFFFFF;
                memcpy(r + 20, &u, 4);
                r += 32;
            }
        }
    }
}

/* ---- the calls ---- */

void nlObjPutSetSaturate_asm(float threshold, float scale) {
    nl_satu_threshold[0] = scale;
    nl_satu_threshold[1] = -threshold;
    saturate = scale > 0.0f && !(0.0f > threshold);
}

void nlobjput_sub_trnsl_asm(const uint8_t* obj, float trnsl) {
    int32_t flag;
    memcpy(&flag, obj, 4);
    if (flag == 0 || flag == 1) {
        put_model(obj, trnsl, 0);
    }
    nlPopMatrix(1);
}

void nlobjput_sub_asm(const uint8_t* obj) {
    nlobjput_sub_trnsl_asm(obj, 1.0f);
}

/* matrix.src's: the current matrix is the model's in the view */
static void push(void) {
    STACK* s = &nlMatrixStack[0];
    *s->matrix = nl_xm;
    s->matrix++;
    s->num++;
}

static void put_sub(const uint8_t* obj, float trnsl, int ml) {
    nl_load_turned_round(&nl_projConvMat);
    {
        extern void mtx_mul(const MTX * m);
        mtx_mul(&nl_projectMatrix);
    }
    put_model(obj, trnsl, ml);
    nlPopMatrix(1);
}

static void light_to_model(void) {
    MTX keep = nl_xm;
    float l[3], s[3], h[3] = { nl_light_direction[0], nl_light_direction[1], nl_light_direction[3] }, k;
    int i;
    for (i = 0; i < 3; i++) {
        l[i] = dot(nl_light_direction, keep.m[i]);
        s[i] = dot(h, keep.m[i]);
    }
    k = 436.5f * sh_fsrra(dot(s, s));
    for (i = 0; i < 3; i++) {
        nl_objput_param[P_LIGHT + i] = l[i];
        nl_objput_param[P_SPECULAR + i] = s[i] * k;
    }
}

static void project(void) {
    extern void nlMultiMatrixRevOrder_asm(const MTX* m);
    push();
    nlMultiMatrixRevOrder_asm(nlMatrixStack[3].matrix);
    nl_projectMatrix = nl_xm;
}

void obj_put_lit_a(const uint8_t* obj, float trnsl) {
    if (state_unseen()) {
        nl_scale_factor = 1.0f;
        return;
    }
    light_to_model();
    project();
    put_sub(obj, trnsl, 0);
}

void obj_put_lit(const uint8_t* obj) {
    obj_put_lit_a(obj, 1.0f);
}

void obj_put_a(const uint8_t* obj, float trnsl) {
    if (state_unseen()) {
        nl_scale_factor = 1.0f;
        return;
    }
    push();
    put_sub(obj, trnsl, 0);
}

void obj_put(const uint8_t* obj) {
    obj_put_a(obj, 1.0f);
}

void obj_put_ml_a(const uint8_t* obj, float trnsl) {
    if (state_unseen()) {
        nl_scale_factor = 1.0f;
        return;
    }
    light_to_model();
    nlLightModelTrans();
    project();
    put_sub(obj, trnsl, 1);
}

void obj_put_ml(const uint8_t* obj) {
    obj_put_ml_a(obj, 1.0f);
}

/* the library's own, with the model's matrix current */
static void put_ml(const uint8_t* obj, float trnsl) {
    int32_t flag;
    memcpy(&flag, obj, 4);
    if (flag == 0 || flag == 1) {
        obj_put_ml_a(obj, trnsl);
    }
}

void nlObjPutML(const uint8_t* obj) {
    put_ml(obj, 1.0f);
}

/* a model's texels from its normals, as the matrix turns them: what a shining thing reflects */
void nlObjPutCheapEnvMap(uint8_t* obj) {
    uint8_t* at = obj + 24;
    int32_t flag, head[2];     /* a run's bit 8: it is one */
    memcpy(&flag, obj, 4);
    if (flag < 0 || state_unseen()) {
        return;
    }
    state_model((int32_t*)obj);
    for (;;) {
        GROUP* g = (GROUP*)at;
        uint8_t* r = at + 80;
        int shade = (int8_t)g->shade;
        if (g->pcw == 0) {
            return;
        }
        at += 80 + g->len;
        memcpy(head, r, 4);
        if (shade == -2 || !(head[0] & 0x100)) {
            continue;
        }
        for (;;) {
            int n;
            memcpy(head, r, 8);
            if (head[0] <= 0) {
                break;
            }
            r += 8;
            for (n = head[0] >> 3 & 1 ? head[1] * 3 : head[1]; n > 0; n--) {
                float v[3], k = 0.5f, u, w;
                uint32_t b;
                if (!(r[0] & 1)) {
                    r += 8;
                    continue;
                }
                if (shade > -2) {
                    memcpy(v, r + 12, 12);
                } else {
                    v[0] = (float)(int8_t)r[14], v[1] = (float)(int8_t)r[13], v[2] = (float)(int8_t)r[12];
                    k = 1.0f / 256.0f;
                }
                u = dot(v, (float[3]){ nl_xm.m[0][0], nl_xm.m[1][0], nl_xm.m[2][0] });
                w = dot(v, (float[3]){ nl_xm.m[0][1], nl_xm.m[1][1], nl_xm.m[2][1] });
                u = sh_fmac(k, u, 0.5f);
                w = sh_fmac(k, w, 0.5f);
                memcpy(r + 24, &u, 4);
                memcpy(&b, &w, 4);
                b = (b & ~1u) | (r[28] & 1);
                memcpy(r + 28, &b, 4);
                r += 32;
            }
        }
    }
}

/* ---- shadow volumes ---- */

typedef struct {
    const uint8_t* obj;
    float scale;
    int closing;            /* what it does, the last of its models; 0: not the last */
    MTX xm;
} VOLUME;

/* the model's groups in sight, all of them one volume */
static void run_volume(const void* d) {
    const VOLUME* v = d;
    const uint8_t* at = v->obj + 24;
    float scale = v->scale, near_w = set.near_w;
    int sent = 0;
    cam = v->xm;
    for (; ((const GROUP*)at)->pcw != 0; at += 80 + ((const GROUP*)at)->len) {
        const GROUP* g = (const GROUP*)at;
        const uint8_t* r = at + 80;
        int32_t head[2];
        int near;
        if (!in_sight(g->centre, g->radius * scale, near_w, &near)) {
            continue;
        }
        NL_ADD1(C_VOL_GROUP, 1);
        for (;;) {
            int i, n, triangles;
            memcpy(head, r, 8);
            if (head[0] <= 0) {
                break;
            }
            r += 8;
            triangles = head[0] >> 3 & 1;
            n = triangles ? head[1] * 3 : head[1];
            if (n < 0 || n > VTX_MAX) {
                host_log("volume: a run of %d vertices", n);
                break;
            }
            for (i = 0; i < n; i++) {
                r = corner(r, &vtx[i]);
            }
            for (i = 0; i + 2 < n; i += triangles ? 3 : 1) {
                const VTX* t[3] = { &vtx[i], &vtx[i + 1], &vtx[i + 2] };
                VTX o[4];
                RD_VTX v[4];
                int k, m = cut(t, near_w, o);
                for (k = 0; k < m; k++) {
                    place(&o[k], &v[k]);
                }
                for (k = 2; k < m; k++) {
                    rd_volume(&v[0], &v[k - 1], &v[k]);
                    sent = 1;
                }
            }
        }
    }
    if (sent && v->closing) {
        rd_volume_end(v->closing);
    }
}

void nlObjPutMVAsm(const uint8_t* obj, const uint32_t* param, int culling, int closing) {
    float scale = fabsf(nl_scale_factor);
    VOLUME* v;
    (void)culling;
    nl_scale_factor = 1.0f;
    if (rd_discard) {
        return;
    }
    nl_param_open_put();
    note_set();
    v = nl_late_put(run_volume, sizeof *v);
    v->obj = obj, v->scale = scale, v->xm = nl_xm;
    v->closing = closing ? (int)(param[2] >> 29) : 0;
    nl_late_go(obj);
}

/* what a shadow leaves of the colour, of 256; below 0: the volumes choose a second set of colours, which nothing here does */
int kmSetCheapShadowMode(int intensity) {
    rd_shadow = intensity < 0 || intensity > 255 ? 256 : intensity;
    return 0;
}

void nl_obj_state(STATE_ADD add) {
    add(inv_camera_vec, sizeof inv_camera_vec, "inv_camera_vec");
    add(&saturate, sizeof saturate, "saturate");
}
