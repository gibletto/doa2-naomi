/*
 * nl_count.c  The counts of nl_count.h
 */

#ifdef DOA2_COUNT

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "naomi_host.h"
#include "nl_count.h"
#include "nl_bench.h"
#include "nl_param.h"
#include "rd_list.h"

double nl_count[C_ALL];
int nl_count_who = 2;

static const char* const by_who[C_BY_WHO] = {
    "put", "group", "group_out", "out_vtx", "run", "run_hid", "vtx", "vtx_hid", "vtx_shared", "vtx_lit", "vtx_spec",
    "vtx_ml", "vtx_col", "keep_data", "keep_lit", "keep_all", "again", "tri", "back", "tiny", "off", "shown", "both",
    "both_back", "speck",
};
static const char* const plain[C_ALL - C_STATE] = {
    "state", "state_kinds", "sprite", "ta_bytes", "tri_op", "tri_pt", "tri_tr", "px_op", "px_pt", "px_tr", "px_mip",
    "px_nomip", "px_shrunk", "px_big", "tex", "tex_kb", "load", "load_kb", "mem_kb", "pal", "capture", "vol", "vol_group",
    "fog_table", "fog_vertex", "clip", "bump", "two_vol", "accum", "clamp", "super", "trilinear", "shadowed", "offset",
    "f1555", "f565", "f4444", "fpal4", "fpal8", "fvq", "fmip", "fstride", "frect",
};

/* a group's last frame, by its address and how many times it has come this frame */
typedef struct {
    const uint8_t* g;
    int nth, frame;
    uint32_t data, light, mtx;
} SEEN;
#define SEENS 65536
static SEEN seen[SEENS];
static int frame_no = 1;

/* textures and states of this frame */
static const RD_TEXTURE* texs[4096];
static int ntex;
static uint32_t kinds[8192];
static int nkind;
static RD_STATE last;
static int have_last;

static uint32_t hash(const void* p, int n, uint32_t h) {
    const uint8_t* b = p;
    while (n-- > 0) {
        h = (h ^ *b++) * 16777619u;
    }
    return h;
}

void nl_count_group(const uint8_t* g, int len, const void* light, int light_len, const void* mtx, int mtx_len, int vertices) {
    uint32_t data = hash(g, len, 2166136261u), lit = hash(light, light_len, 2166136261u), m = hash(mtx, mtx_len, 2166136261u);
    int nth;
    for (nth = 0; nth < 64; nth++) {
        uint32_t at = ((uint32_t)(uintptr_t)g / 4 * 2654435761u + (uint32_t)nth * 40503u) % SEENS;
        SEEN* s;
        int k;
        for (k = 0; k < 256 && seen[at].g != NULL && (seen[at].g != g || seen[at].nth != nth); k++) {
            at = (at + 1) % SEENS;
        }
        s = &seen[at];
        if (s->g == g && s->nth == nth && s->frame == frame_no) {
            if (s->mtx == m) {
                NL_ADD(C_AGAIN, vertices);      /* the same model at the same place in one frame */
            }
            continue;
        }
        if (s->g == g && s->nth == nth && s->frame == frame_no - 1 && s->data == data) {
            NL_ADD(C_KEEP_DATA, vertices);
            if (s->light == lit) {
                NL_ADD(C_KEEP_LIT, vertices);
                if (s->mtx == m) {
                    NL_ADD(C_KEEP_ALL, vertices);
                }
            }
        }
        *s = (SEEN){ g, nth, frame_no, data, lit, m };
        return;
    }
}

static double area(const RD_VTX* a, const RD_VTX* b, const RD_VTX* c) {
    return ((double)b->x - a->x) * ((double)c->y - a->y) - ((double)b->y - a->y) * ((double)c->x - a->x);
}

/* the pixels of a triangle that are on the screen */
static double on_screen(const RD_VTX* const t[3]) {
    double p[2][16][2], s = 0;
    int n = 3, side, i, w = 0;
    for (i = 0; i < 3; i++) {
        p[0][i][0] = t[i]->x, p[0][i][1] = t[i]->y;
    }
    for (side = 0; side < 4 && n > 0; side++, w ^= 1) {
        int ax = side & 1, m = 0;
        double lim = side < 2 ? 0 : ax ? RD_HEIGHT : RD_WIDTH, sg = side < 2 ? 1 : -1;
        for (i = 0; i < n; i++) {
            const double *a = p[w][i], *b = p[w][(i + 1) % n];
            double da = (a[ax] - lim) * sg, db = (b[ax] - lim) * sg;
            if (da >= 0) {
                p[w ^ 1][m][0] = a[0], p[w ^ 1][m++][1] = a[1];
            }
            if ((da >= 0) != (db >= 0)) {
                double k = da / (da - db);
                p[w ^ 1][m][0] = a[0] + (b[0] - a[0]) * k, p[w ^ 1][m++][1] = a[1] + (b[1] - a[1]) * k;
            }
        }
        n = m;
    }
    for (i = 0; i < n; i++) {
        s += p[w][i][0] * p[w][(i + 1) % n][1] - p[w][(i + 1) % n][0] * p[w][i][1];
    }
    return fabs(s) / 2;
}

/* 0 it shows, 1 its back, 2 tiny, 3 off the screen */
static int hidden(const RD_STATE* s, const RD_VTX* const t[3], double d) {
    if (s->cull != 0 && s->cull == 2 ? d < 0 : s->cull == 3 && d > 0) {
        return 1;
    }
    if (s->cull != 0 && fabs(d) < 0.02) {
        return 2;
    }
    return on_screen(t) > 0 ? 0 : 3;
}

/* between the pixels' centres: it draws none */
static int speck(const RD_VTX* const t[3]) {
    float x0 = fminf(t[0]->x, fminf(t[1]->x, t[2]->x)), x1 = fmaxf(t[0]->x, fmaxf(t[1]->x, t[2]->x));
    float y0 = fminf(t[0]->y, fminf(t[1]->y, t[2]->y)), y1 = fmaxf(t[0]->y, fmaxf(t[1]->y, t[2]->y));
    return floorf(x0 - 0.5f) == floorf(x1 - 0.5f) || floorf(y0 - 0.5f) == floorf(y1 - 0.5f);
}

static int run_shows(const RD_STATE* s, const RD_VTX* v, int n, int triangles) {
    int i;
    for (i = 0; i + 2 < n; i += triangles ? 3 : 1) {
        const RD_VTX* t[3] = { &v[i], &v[i + 1], &v[i + 2] };
        if (hidden(s, t, !triangles && (i & 1) ? -area(t[0], t[1], t[2]) : area(t[0], t[1], t[2])) == 0) {
            return 1;
        }
    }
    return 0;
}

/* a model's run, turned; one that crosses the near limit is taken as one that shows */
void nl_count_run(const RD_STATE* s, const RD_VTX* v, int n, int triangles, int behind) {
    NL_ADD(C_RUN, 1);
    if (!behind && !run_shows(s, v, n, triangles)) {
        NL_ADD(C_RUN_HID, 1);
        NL_ADD(C_VTX_HID, n);
    }
}

/* the frames of DOA2_TADUMP, which want DOA2_SEND */
static int dumped(void) {
    static int at[64], n = -1;
    int i;
    if (n < 0) {
        const char* e = getenv("DOA2_TADUMP");
        for (n = 0; e != NULL && *e && n < 64; e = strchr(e, ',')) {
            e += *e == ',';
            at[n++] = atoi(e);
        }
    }
    for (i = 0; i < n; i++) {
        if (at[i] == frame_no && nl_send) {
            return 1;
        }
    }
    return 0;
}

static FILE* groups;
static int groups_frame;

FILE* nl_count_groups(void) {
    if (groups_frame != frame_no) {
        groups_frame = frame_no;
        if (dumped()) {
            char name[300];
            const uint32_t magic = NL_BENCH_MAGIC;
            snprintf(name, sizeof name, "%s/groups_%d.bin", getenv("DOA2_OUT") != NULL ? getenv("DOA2_OUT") : ".", frame_no);
            groups = fopen(name, "wb");
            if (groups != NULL) {
                fwrite(&magic, 4, 1, groups);
            }
        }
    }
    return groups;
}

void nl_count_dump(void) {
    if (dumped()) {
        nl_param_dump(frame_no);
    }
    if (groups != NULL) {
        nl_count_groups_end(groups);
        fclose(groups);
        groups = NULL;
    }
}

void nl_count_strip(const RD_STATE* s, const RD_VTX* v, int n) {
    int i;
    uint32_t h;
    static const int list_tri[3] = { C_TRI_OP, C_TRI_PT, C_TRI_TR }, list_px[3] = { C_PX_OP, C_PX_PT, C_PX_TR };
    if (!have_last || memcmp(&last, s, sizeof last) != 0) {
        last = *s;
        have_last = 1;
        NL_ADD1(C_STATE, 1);
        NL_ADD1(C_TA_BYTES, 32);
        h = hash(s, sizeof *s, 2166136261u);
        for (i = 0; i < nkind && kinds[i] != h; i++) {
        }
        if (i == nkind && nkind < 8192) {
            kinds[nkind++] = h;
            NL_ADD1(C_STATE_KINDS, 1);
        }
        if (s->tex != NULL) {
            for (i = 0; i < ntex && texs[i] != s->tex; i++) {
            }
            if (i == ntex && ntex < 4096) {
                const NL_TEX* t = (const NL_TEX*)s->tex;    /* its first member */
                texs[ntex++] = s->tex;
                NL_ADD1(C_TEX, 1);
                NL_ADD1(C_TEX_KB, t->bytes / 1024.0);
            }
        }
    }
    NL_ADD1(C_TA_BYTES, s->origin == RD_FRONT ? 64 : 32 * n);
    if (s->origin == RD_FRONT) {
        NL_ADD1(C_SPRITE, 1);
    }
    for (i = 0; i + 2 < n; i++) {
        const RD_VTX* t[3] = { &v[i], &v[i + 1], &v[i + 2] };
        double d = i & 1 ? -area(t[0], t[1], t[2]) : area(t[0], t[1], t[2]), px = on_screen(t);
        int hid = hidden(s, t, d);
        NL_ADD(C_TRI, 1);
        NL_ADD(hid == 0 ? C_SHOWN : hid == 1 ? C_BACK : hid == 2 ? C_TINY : C_OFF, 1);
        if (s->cull < 2) {
            NL_ADD(C_BOTH, 1);
            if (d < 0) {
                NL_ADD(C_BOTH_BACK, 1);
            }
        }
        if (hid == 0 && speck(t)) {
            NL_ADD(C_SPECK, 1);
        }
        if (hid == 0) {
            NL_ADD1(list_tri[s->list], 1);
            NL_ADD1(list_px[s->list], px);
            if (s->tex != NULL) {
                double uv = fabs(((double)t[1]->u - t[0]->u) * ((double)t[2]->v - t[0]->v) -
                                 ((double)t[1]->v - t[0]->v) * ((double)t[2]->u - t[0]->u)) * s->tex->width * s->tex->height;
                double texels = fabs(d) > 1e-6 ? uv / fabs(d) : 0;
                NL_ADD1(s->tex->levels ? C_PX_MIP : C_PX_NOMIP, px);
                if (!s->tex->levels && texels > 2.25 && s->origin == RD_SCENE) {
                    NL_ADD1(C_PX_SHRUNK, px);       /* more than one and a half texels a pixel each way, and no mip map */
                }
                if (texels < 0.25) {
                    NL_ADD1(C_PX_BIG, px);
                }
            }
        }
    }
}

void nl_count_header(uint32_t pcw, uint32_t isp, uint32_t tsp, uint32_t tcw) {
    int tex = pcw >> 3 & 1, fog = tsp >> 22 & 3;
    (void)isp;
    NL_ADD1(C_FOG_TABLE, fog == 0 || fog == 3);
    NL_ADD1(C_FOG_VERTEX, fog == 1);
    NL_ADD1(C_CLIP, (pcw >> 16 & 3) >= 2);
    NL_ADD1(C_BUMP, tex && (tcw >> 27 & 7) == 4);
    NL_ADD1(C_TWO_VOL, (pcw >> 7 & 1) && (pcw >> 6 & 1));
    NL_ADD1(C_ACCUM, tsp >> 24 & 3 ? 1 : 0);
    NL_ADD1(C_CLAMP, tsp >> 21 & 1);
    NL_ADD1(C_SUPER, tex && (tsp >> 12 & 1));
    NL_ADD1(C_TRILINEAR, tex && (tsp >> 13 & 3) >= 2);
    NL_ADD1(C_SHADOWED, pcw >> 7 & 1);
    NL_ADD1(C_OFFSET, tex && (pcw >> 2 & 1));
}

void nl_count_texture(int no) {
    int bytes = nl_tex[no].bytes;
    NL_ADD1(C_LOAD, 1);
    NL_ADD1(C_LOAD_KB, bytes / 1024.0);
}

/* what the textures take, the ones made and not yet freed, by format */
static void count_memory(void) {
    static const int f[8] = { C_F1555, C_F565, C_F4444, C_F1555, C_F1555, C_FPAL4, C_FPAL8, C_F1555 };
    int i;
    for (i = 0; i < NL_MAX_TEX; i++) {
        const NL_TEX* t = &nl_tex[i];
        double kb = t->bytes / 1024.0;
        int k = t->kind;
        if (t->used) {
            NL_ADD1(C_MEM_KB, kb);
            NL_ADD1(f[t->tex.format & 7], kb);
            NL_ADD1(C_FVQ, k == 3 || k == 4 ? kb : 0);
            NL_ADD1(C_FMIP, k == 2 || k == 4 || k == 6 || k == 8 ? kb : 0);
            NL_ADD1(C_FSTRIDE, k == 11 || k == 9 ? kb : 0);
            NL_ADD1(C_FRECT, k == 13 ? kb : 0);
        }
    }
}

void nl_count_frame(void) {
    static FILE* f;
    static int off;
    int i;
    if (f == NULL && !off) {
        const char* n = getenv("DOA2_COUNT");
        f = n != NULL ? fopen(n, "w") : NULL;
        off = f == NULL;
        if (f != NULL) {
            for (i = 0; i < 3 * C_BY_WHO; i++) {
                fprintf(f, "%s.%s,", i < C_BY_WHO ? "pl" : i < 2 * C_BY_WHO ? "stg" : "etc", by_who[i % C_BY_WHO]);
            }
            for (i = C_STATE; i < C_ALL; i++) {
                fprintf(f, "%s%s", plain[i - C_STATE], i + 1 < C_ALL ? "," : "\n");
            }
        }
    }
    if (f != NULL) {
        count_memory();
        for (i = 0; i < C_ALL; i++) {
            fprintf(f, "%.10g%s", floor(nl_count[i] * 10 + 0.5) / 10, i + 1 < C_ALL ? "," : "\n");
        }
        fflush(f);
    }
    memset(nl_count, 0, sizeof nl_count);
    ntex = nkind = have_last = 0;
    frame_no++;
}

#endif
