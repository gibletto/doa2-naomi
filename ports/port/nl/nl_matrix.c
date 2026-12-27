/*
 * nl_matrix.c  What the game and the NAOMI library do on the SH-4's back bank of registers: the current matrix
 * (XMTRX), the vector routines, and matrix.src, vecouter.src and nlxmtr.c's assembler in C
 *
 * A matrix is four rows of four, a point a row: p' = p * M. FTRV, FIPR, FMAC and FSRRA are sh4_vec.h's and sh4_float.h's.
 */

#include <math.h>
#include <string.h>

#include "naomi_host.h"
#include "nl_port.h"
#include "sh4_vec.h"
#include "state.h"

typedef struct {
    float x, y, z;
} VEC;

/* nlxmtr.c's stacks: the current one's copy, the model's, the view's and the projection's */
typedef struct {
    int16_t num, max;
    MTX* base;
    MTX* matrix;
} STACK;

extern STACK nlMatrixStack[4];

MTX nl_xm;      /* the current matrix */
int sh4_drawing;

/* sin of each of the 0x10000 angles as FSCA gives it, and a quarter turn more for cos */
static float sin_tbl[0x14000];

void nl_trig_init(void) {
#ifdef DOA2_FLOAT_DOJO
    const int rz = 0;       /* Flycast's table is rounded to nearest */
#else
    const int rz = 1;
#endif
    uint32_t i, r;
    for (i = 0; i < 0x14000; i++) {
        r = sh4fpu_fsca_round(sh4fpu_fsca(i & 0xFFFF), rz);
#ifdef DOA2_FLOAT_DOJO
        r = (i & 0xFFFF) == 0x8000 ? 0x80000000 : r;    /* and its half a turn's is -0 */
#endif
        memcpy(&sin_tbl[i], &r, 4);
    }
}

#define SIN(a) sin_tbl[(a) & 0xFFFF]
#define COS(a) sin_tbl[((a) & 0xFFFF) + 0x4000]

/* a row by a matrix; out may be of the matrix */
static inline void row(float* out, float x, float y, float z, float w, const MTX* m) {
    const float v[4] = { x, y, z, w };
    sh_ftrv(m->m[0], v, out, 1);
}

/* out = a * b; out may be either */
static void mul(MTX* out, const MTX* a, const MTX* b) {
    sh_ftrv(b->m[0], a->m[0], out->m[0], 4);
}

/* a row of the current matrix, from a row by it */
static void set_row(int i, float x, float y, float z, float w) {
    row(nl_xm.m[i], x, y, z, w, &nl_xm);
}

/* rows a and b of the current matrix, from two rows by it that have numbers at a and b only: aa and ab the one's, ba
   and bb the other's */
static void turn(int a, int b, float aa, float ab, float ba, float bb) {
    const float v[4] = { aa, ab, ba, bb };
    float r[2][4];
    sh_ftrv_two(nl_xm.m[0], a, b, v, r[0]);
    memcpy(nl_xm.m[a], r[0], 16);
    memcpy(nl_xm.m[b], r[1], 16);
}

static void rot_x(float s, float c) {
    turn(1, 2, c, s, -s, c);
}

static void rot_y(float s, float c) {
    turn(0, 2, c, -s, s, c);
}

static void rot_z(float s, float c) {
    turn(0, 1, c, s, -s, c);
}

static void scale_row(int i, float s) {
    int k;
    for (k = 0; k < 4; k++) {
        nl_xm.m[i][k] *= s;
    }
}

static void negate_row(int i) {
    int k;
    for (k = 0; k < 4; k++) {
        nl_xm.m[i][k] = -nl_xm.m[i][k];
    }
}

static void transpose(MTX* m) {
    int i, j;
    for (i = 0; i < 4; i++) {
        for (j = i + 1; j < 4; j++) {
            float t = m->m[i][j];
            m->m[i][j] = m->m[j][i];
            m->m[j][i] = t;
        }
    }
}

/* the matrix that gives a point's w, x * w and y * w, in the order the model readers take them */
void nl_load_turned_round(const MTX* m) {
    int i;
    for (i = 0; i < 4; i++) {
        const float* r = m->m[i];
        float x = r[0], y = r[1], w = r[3];
        nl_xm.m[i][0] = w;
        nl_xm.m[i][1] = x;
        nl_xm.m[i][2] = y;
        nl_xm.m[i][3] = -w;
    }
}

/* ---- nlxmtr.c's, nlproj.c's and nlobjput.c's assembler ---- */

void nlAddMatrix_asm(const float* m) {
    int i;
    for (i = 0; i < 16; i++) {
        nl_xm.m[i >> 2][i & 3] += m[i];
    }
}

void nlSubMatrix_asm(const float* m) {
    int i;
    for (i = 0; i < 16; i++) {
        nl_xm.m[i >> 2][i & 3] -= m[i];
    }
}

void nlCalcPoint4_asm(const VEC* s, float* d) {
    row(d, s->x, s->y, s->z, 1.0f, &nl_xm);
}

void nlCalcPoint44_asm(const float* s, float* d) {
    row(d, s[0], s[1], s[2], s[3], &nl_xm);
}

static void calc3(const float* s, float w, float* d) {
    float r[4];
    row(r, s[0], s[1], s[2], w, &nl_xm);
    memcpy(d, r, 12);
}

void nlCalcPoint_asm(const float* s, float* d) {
    calc3(s, 1.0f, d);
}

void nlCalcVector_asm(const float* s, float* d) {
    calc3(s, 0.0f, d);
}

/* of a matrix whose axes are at right angles */
void nlFastInvertMatrix_asm(void) {
    float t[3], s[3];
    float (*m)[4] = nl_xm.m;
    int i, j;
    for (i = 0; i < 3; i++) {
        t[i] = -sh_fipr3(m[3][0], m[3][1], m[3][2], m[i][0], m[i][1], m[i][2]);
        s[i] = sh_fsrra(sh_fipr3(m[i][0], m[i][1], m[i][2], m[i][0], m[i][1], m[i][2]));
    }
    {
        /* the axes scaled as the board has them: some by one axis' factor before the turn, some after */
        float a[3][3];
        for (i = 0; i < 3; i++) {
            for (j = 0; j < 3; j++) {
                a[i][j] = m[i][j] * s[i];
            }
        }
        for (i = 0; i < 3; i++) {
            for (j = 0; j < 3; j++) {
                m[i][j] = a[j][i];
            }
            m[3][i] = t[i] * s[i];
            m[i][3] = 0.0f;
        }
    }
}

/* and one long */
void nlQuickInvertMatrix_asm(void) {
    float t[3];
    float (*m)[4] = nl_xm.m;
    int i, j;
    for (i = 0; i < 3; i++) {
        t[i] = sh_fipr3(m[3][0], m[3][1], m[3][2], m[i][0], m[i][1], m[i][2]);
        m[i][3] = 0.0f;
    }
    for (i = 0; i < 3; i++) {
        for (j = i + 1; j < 3; j++) {
            float v = m[i][j];
            m[i][j] = m[j][i];
            m[j][i] = v;
        }
        m[3][i] = 0.0f - t[i];
    }
    m[3][3] = 1.0f;
}

MTX* get_matrix(MTX* m) {
    *m = nl_xm;
    return m;
}

MTX* get_matrix8(MTX* m) {
    *m = nl_xm;
    return m;
}

float* get_matrix33(float* m) {
    int i;
    for (i = 0; i < 9; i++) {
        m[i] = nl_xm.m[i / 3][i % 3];
    }
    return m;
}

float* get_matrix33on44(float* m) {
    int i;
    for (i = 0; i < 3; i++) {
        memcpy(m + 4 * i, nl_xm.m[i], 12);
    }
    return m;
}

float* get_matrix34(float* m) {
    int i;
    for (i = 0; i < 4; i++) {
        memcpy(m + 3 * i, nl_xm.m[i], 12);
    }
    return m;
}

void nlGetTranslate_asm(float* v) {
    memcpy(v, nl_xm.m[3], 12);
}

void nlSetTranslate_asm(const float* v) {
    memcpy(nl_xm.m[3], v, 12);
}

static void unit_place(void) {
    nl_xm.m[0][3] = nl_xm.m[1][3] = nl_xm.m[2][3] = 0.0f;
    nl_xm.m[3][0] = nl_xm.m[3][1] = nl_xm.m[3][2] = 0.0f;
    nl_xm.m[3][3] = 1.0f;
}

void load_matrix33(const float* m) {
    int i;
    unit_place();
    for (i = 0; i < 9; i++) {
        nl_xm.m[i / 3][i % 3] = m[i];
    }
}

void load_matrix33on44(const float* m) {
    int i;
    unit_place();
    for (i = 0; i < 3; i++) {
        memcpy(nl_xm.m[i], m + 4 * i, 12);
    }
}

void load_matrix34(const float* m) {
    int i;
    unit_place();
    for (i = 0; i < 4; i++) {
        memcpy(nl_xm.m[i], m + 3 * i, 12);
    }
}

void load_matrix(const MTX* m) {
    nl_xm = *m;
}

void load_matrix8(const MTX* m) {
    nl_xm = *m;
}

void nlMultiMatrix_asm(const MTX* m) {
    mul(&nl_xm, m, &nl_xm);
}

void nlMultiMatrix8_asm(const MTX* m) {
    mul(&nl_xm, m, &nl_xm);
}

void nlMultiMatrixRevOrder_asm(const MTX* m) {
    mul(&nl_xm, &nl_xm, m);
}

void nlMultiMatrixRevOrder8_asm(const MTX* m) {
    mul(&nl_xm, &nl_xm, m);
}

/* num (at least one) off the stack: 1 if there were that many */
static int drop(int num, STACK* s) {
    int left, ok;
    num = num > 0 ? num : 1;
    ok = s->num >= num;
    left = ok ? s->num - num : 0;
    s->num = (int16_t)left;
    if (left < s->max) {
        s->matrix = s->base + left;
    }
    return ok;
}

int dec_matrix(int num, STACK* s) {
    return drop(num, s);
}

int nlPopMatrix_asm(int num) {
    STACK* s = &nlMatrixStack[0];
    int ok = drop(num, s);
    nl_xm = s->base[s->num];
    return ok;
}

int nlPushMatrix_asm(const MTX* m) {
    STACK* s = &nlMatrixStack[0];
    int room = s->max > s->num;
    *s->matrix = nl_xm;
    if (room) {
        s->matrix++;
    }
    s->num++;
    if (m != NULL) {
        nl_xm = *m;
    }
    return room;
}

void nlReverseX_asm(void) {
    negate_row(1), negate_row(2);
}

void nlReverseXY_asm(void) {
    negate_row(2);
}

void nlReverseY_asm(void) {
    negate_row(0), negate_row(2);
}

void nlReverseYZ_asm(void) {
    negate_row(0);
}

void nlReverseZ_asm(void) {
    negate_row(0), negate_row(1);
}

void nlReverseZX_asm(void) {
    negate_row(1);
}

void nlRotateAX_asm(int a) {
    rot_x(SIN(a), COS(a));
}

void nlRotateAY_asm(int a) {
    rot_y(SIN(a), COS(a));
}

void nlRotateAZ_asm(int a) {
    rot_z(SIN(a), COS(a));
}

void nlRotateXSC_asm(float s, float c) {
    rot_x(s, c);
}

void nlRotateYSC_asm(float s, float c) {
    rot_y(s, c);
}

void nlRotateZSC_asm(float s, float c) {
    rot_z(s, c);
}

void nlRotateAX_L_asm(int a) {
    rot_x(-SIN(a), COS(a));
}

void nlRotateAY_L_asm(int a) {
    rot_y(-SIN(a), COS(a));
}

void nlRotateAZ_L_asm(int a) {
    rot_z(-SIN(a), COS(a));
}

/* the sine's sign is the same in both rows: so the library has it */
void nlRotateXSC_L_asm(float s, float c) {
    turn(1, 2, c, s, s, c);
}

void nlRotateYSC_L_asm(float s, float c) {
    rot_y(-s, c);
}

void nlRotateZSC_L_asm(float s, float c) {
    rot_z(-s, c);
}

void nlScale_asm(float x, float y, float z) {
    scale_row(0, x);
    scale_row(1, y);
    scale_row(2, z);
}

void nlScaleV_asm(const VEC* v) {
    nlScale_asm(v->x, v->y, v->z);
}

void nlTransposeMatrix_asm(void) {
    transpose(&nl_xm);
}

void nlTranslate_asm(float x, float y, float z) {
    set_row(3, x, y, z, 1.0f);
}

void nlUnitMatrix_asm(void) {
    int i;
    memset(&nl_xm, 0, sizeof nl_xm);
    for (i = 0; i < 4; i++) {
        nl_xm.m[i][i] = 1.0f;
    }
}

void nlUnitRotation_asm(void) {
    int i, j;
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            nl_xm.m[i][j] = i == j;
        }
    }
}

void mul_matrix_ftrv(const MTX* a, const MTX* b) {
    mul(&nl_xm, &nl_xm, a);
    mul(&nl_xm, &nl_xm, b);
}

void load_matrix_ftrv_asm(const MTX* m) {
    nl_load_turned_round(m);
}

void nlLoadRechangeMatrix_asm(const MTX* m) {
    nl_load_turned_round(m);
}

/* ---- libnaomi's vectors ---- */

float nlInnerProduct(const VEC* a, const VEC* b) {
    return sh_fipr3(a->x, a->y, a->z, b->x, b->y, b->z);
}

float nlScalor2(const VEC* v) {
    return nlInnerProduct(v, v);
}

float nlScalor(const VEC* v) {
    return sqrtf(nlScalor2(v));
}

float nlLength(const VEC* a, const VEC* b) {
    VEC d = { a->x - b->x, a->y - b->y, a->z - b->z };
    return nlScalor(&d);
}

void nlOuterProduct(const VEC* a, const VEC* b, VEC* out) {
    VEC p = *a, q = *b;
    out->z = sh_fmac(p.x, q.y, -(p.y * q.x));
    out->y = sh_fmac(p.z, q.x, -(p.x * q.z));
    out->x = sh_fmac(p.y, q.z, -(p.z * q.y));
}

void nlScaleVector(VEC* out, const VEC* v, float s) {
    VEC p = *v;
    out->x = p.x * s;
    out->y = p.y * s;
    out->z = p.z * s;
}

void nlScaleUnitVector(VEC* out, const VEC* v, float len) {
    nlScaleVector(out, v, len / nlScalor(v));
}

int nlUnitNormalVectorCCW(const VEC* a, const VEC* b, const VEC* c, VEC* n) {
    VEC p = { b->x - a->x, b->y - a->y, b->z - a->z }, q = { c->x - b->x, c->y - b->y, c->z - b->z };
    float d;
    nlOuterProduct(&p, &q, n);
    d = nlScalor2(n);
    if (d == 0.0f) {
        return 0;
    }
    nlScaleVector(n, n, sh_fsrra(d));
    return 1;
}

float nlUnitVector(VEC* v) {
    float d = nlScalor2(v);
    nlScaleVector(v, v, sh_fsrra(d));
    return sqrtf(d);
}

void nlVoidUnitVector(VEC* v) {
    nlScaleVector(v, v, sh_fsrra(nlScalor2(v)));
}

/* ---- the game's (matrix.src, vecouter.src) ---- */

float fsca_sin(int a) {
    return SIN(a);
}

float fsca_cos(int a) {
    return COS(a);
}

void mtx_load(const MTX* m) {
    nl_xm = *m;
}

void mtx_load_d(const MTX* m) {
    nl_xm = *m;
}

void mtx_load_pref(const MTX* m) {
    nl_xm = *m;
}

void mtx_store(MTX* m) {
    *m = nl_xm;
}

void mtx_store_d(MTX* m) {
    *m = nl_xm;
}

void mtx_load_turned(const MTX* m) {
    nl_xm = *m;
    transpose(&nl_xm);
}

void mtx_mul(const MTX* m) {
    mul(&nl_xm, m, &nl_xm);
}

void mtx_mul_pref(const MTX* m) {
    mul(&nl_xm, m, &nl_xm);
}

void mtx_mul_d(const MTX* m) {
    mul(&nl_xm, m, &nl_xm);
}

void mtx_load33(const float* m) {
    int i;
    for (i = 0; i < 3; i++) {
        memcpy(nl_xm.m[i], m + 3 * i, 12);
        nl_xm.m[i][3] = 0.0f;
    }
}

void mtx_store33(float* m) {
    get_matrix33(m);
}

void mtx_rot_x(int a) {
    rot_x(SIN(a), COS(a));
}

void mtx_rot_y(int a) {
    rot_y(SIN(a), COS(a));
}

void mtx_rot_z(int a) {
    rot_z(SIN(a), COS(a));
}

void mtx_move_y(float y) {
    set_row(3, 0.0f, y, 0.0f, 1.0f);
}

void mtx_scale_xy(float x, float y) {
    scale_row(0, x);
    scale_row(1, y);
}

void mtx_load_calc(const MTX* m, const float* v, float* dst) {
    nl_xm = *m;
    calc3(v, 0.0f, dst);
}

void vec_calc_xyz(float x, float y, float z, float* dst) {
    float v[3] = { x, y, z };
    calc3(v, 1.0f, dst);
}

void vec_calc_self(float* v) {
    calc3(v, 1.0f, v);
}

void vec_calc(float* src, float* dst) {
    calc3(src, 1.0f, dst != NULL ? dst : src);
}

void vec_scale(VEC* v, float s) {
    nlScaleVector(v, v, s);
}

void vec_set_length_to(VEC* dst, const VEC* v, float len) {
    nlScaleVector(dst, v, len / sqrtf(nlScalor2(v)));
}

void vec_set_length(VEC* v, float len) {
    vec_set_length_to(v, v, len);
}

/* a triangle's normal: (c - b) by (b - a) */
void vec_normal2(const VEC* a, const VEC* b, const VEC* c, VEC* n) {
    VEC p = { c->x - b->x, c->y - b->y, c->z - b->z }, q = { b->x - a->x, b->y - a->y, b->z - a->z }, r;
    r.z = sh_fmac(q.x, p.y, -(q.y * p.x));
    r.y = sh_fmac(q.z, p.x, -(q.x * p.z));
    r.x = sh_fmac(q.y, p.z, -(q.z * p.y));
    nlScaleVector(n, &r, sh_fsrra(nlScalor2(&r)));
}

void vec_outer(const VEC* a, const VEC* b, VEC* dst) {
    nlOuterProduct(a, b, dst);
}

void nlSubVector3op(VEC* dst, const VEC* a, const VEC* b) {
    dst->x = a->x - b->x;
    dst->y = a->y - b->y;
    dst->z = a->z - b->z;
}

void vec_step(const VEC* v, VEC* p, VEC* now) {
    p[1] = *v;
    p[0] = *now;
    now->x += v->x;
    now->y += v->y;
    now->z += v->z;
}

typedef struct {
    VEC pos;
    float amp1, amp2, unk;
    int32_t ang1, ang2;
} SWING;

void swing_pos_set(VEC* out, SWING* s, int32_t* unused) {
    VEC p = s->pos;
    (void)unused;
    p.z = sh_fmac(SIN(s->ang1), s->amp1, p.z);
    p.x = sh_fmac(COS(s->ang1), s->amp1, p.x);
    p.y = sh_fmac(SIN(s->ang2), s->amp2, p.y);
    *out = p;
    set_row(3, p.x, p.y, p.z, 1.0f);
    s->ang1 += 32;
    s->ang2 += 48;
}

/* a model's vertices, each at an offset of a list that -1 ends; an x's lowest bit says that the vertex is there. The game
   writes a fighter's face and hands only when they change, so an older state has to put them back */
static void put_vertex(uint8_t* model, int32_t ofs, float x, float y, float z) {
    float* d = (float*)(model + ofs);
    uint32_t b;
    memcpy(&b, &x, 4);
    b |= 1;
    memcpy(d, &b, 4);
    d[1] = y;
    d[2] = z;
}

/* a frame that nobody sees leaves them for the next one that is seen, which begins with them: the list is in the state. So does
   the first frame after a load: what that state left is settled, and would be done anew by each drawn frame while one way back
   follows another */
enum { MIX, MIX2, ADD, COPY };
typedef struct {
    int how;
    const int32_t* ofs;
    const VEC *a, *b, *c;
    uint8_t* model;
    float t;
} PUTS;
#define PUTS_MOST 64
static struct {
    int n;
    PUTS put[PUTS_MOST];
} left;

void nl_vertices_state(STATE_ADD add) {
    add(&left, sizeof left, "vertices left");
}

static void put_vertices(const PUTS* p) {
    const VEC *a = p->a, *b = p->b, *c = p->c;
    const int32_t* ofs = p->ofs;
    float t = p->t, s = 1.0f - t;
    state_vertices(ofs, p->model);
    switch (p->how) {
    case MIX:
        for (; *ofs != -1; ofs++, a++, b++) {
            put_vertex(p->model, *ofs, sh_fmac(t, b->x, a->x), sh_fmac(t, b->y, a->y), sh_fmac(t, b->z, a->z));
        }
        break;
    case MIX2:
        for (; *ofs != -1; ofs++, a++, b++, c++) {
            put_vertex(p->model, *ofs, sh_fmac(s, b->x, c->x * t) + a->x, sh_fmac(s, b->y, c->y * t) + a->y,
                       sh_fmac(s, b->z, c->z * t) + a->z);
        }
        break;
    case ADD:
        for (; *ofs != -1; ofs++, a++) {
            const VEC* v = (const VEC*)(p->model + *ofs);
            put_vertex(p->model, *ofs, sh_fmac(t, a->x, v->x), sh_fmac(t, a->y, v->y), sh_fmac(t, a->z, v->z));
        }
        break;
    default:
        for (; *ofs != -1; ofs++, a++) {
            put_vertex(p->model, *ofs, a->x, a->y, a->z);
        }
    }
}

void nl_vertices_frame(void) {
    if (state_loaded || !state_unseen()) {
        nl_vertices_put();
    }
    state_loaded = 0;
}

void nl_vertices_put(void) {
    int i;
    for (i = 0; i < left.n; i++) {
        put_vertices(&left.put[i]);
    }
    left.n = 0;
}

static void vertices(PUTS p) {
    int i, k;
    if (!state_unseen()) {
        put_vertices(&p);
        return;
    }
    if (p.how != ADD) {         /* all of them anew: what was left for them goes */
        for (i = k = 0; i < left.n; i++) {
            if (left.put[i].ofs != p.ofs || left.put[i].model != p.model) {
                left.put[k++] = left.put[i];
            }
        }
        left.n = k;
    }
    if (left.n == PUTS_MOST) {
        nl_vertices_put();
    }
    left.put[left.n++] = p;
}

void vtx_mix(const int32_t* ofs, const VEC* a, const VEC* b, uint8_t* model, float t) {
    vertices((PUTS){ MIX, ofs, a, b, NULL, model, t });
}

void vtx_mix2(const int32_t* ofs, const VEC* a, const VEC* b, const VEC* c, uint8_t* model, float t) {
    vertices((PUTS){ MIX2, ofs, a, b, c, model, t });
}

void vtx_add(const int32_t* ofs, const VEC* a, uint8_t* model, float t) {
    vertices((PUTS){ ADD, ofs, a, NULL, NULL, model, t });
}

void vtx_copy(const int32_t* ofs, const VEC* a, uint8_t* model) {
    vertices((PUTS){ COPY, ofs, a, NULL, NULL, model, 0.0f });
}

/* an arc tangent by a continued fraction of five terms, as an angle */
static int fatan(float x) {
    float u = x > 1.0f || x < -1.0f ? 1.0f / x : x, prev = 0.0f, num, den, r, t;
    int i, a;
    for (i = 5; i >= 1; i--) {
        float f = (float)i;
        num = f * f * u * u;
        den = (float)(2 * i) + prev + 1.0f;
        prev = num / den;
    }
    prev += 1.0f;
    r = u / prev;
    t = (r + 0x1.921fb6p2f) * 65536.0f / 0x1.921fb6p2f + 0.5f;
    a = (int)t & 0xFFFF;
    if (x > 1.0f) {
        return (0x4000 - a) & 0xFFFF;
    }
    if (x < -1.0f) {
        return (0xC000 - a) & 0xFFFF;
    }
    return a;
}

int fatan2(float y, float x) {
    if (y > x) {
        if (-y > x) {
            return x == 0.0f ? 0x8000 : (0x8000 + fatan(y / x)) & 0xFFFF;
        }
        return y == 0.0f ? 0x4000 : (0x4000 - fatan(x / y)) & 0xFFFF;
    }
    if (-y > x) {
        return y == 0.0f ? 0xC000 : (0xC000 - fatan(x / y)) & 0xFFFF;
    }
    return x == 0.0f ? 0 : fatan(y / x);
}

void cache_invalidate(void* p, int size) {
    (void)p, (void)size;
}

void cache_purge(uint32_t p, uint32_t size) {
    (void)p, (void)size;
}

void cache_write_back(void* p) {
    (void)p;
}

/* plsway.c's */
float vec_length(float x, float y, float z) {
    return sqrtf(sh_fipr3(x, y, z, x, y, z));
}
