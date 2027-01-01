/*
 * blur.c  The blur of the blow that ends a match, the clear one: see blur.h. The game draws a blurred frame's scene twice,
 * first into a texture with the texture as it was over it, then to be shown with the new one over it. Here, on three of
 * its calls (CMakeLists.txt's wraps), both have the other board, off the picture before; where the front end keeps the
 * picture it shows, the first isn't drawn
 */

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "blur.h"
#include "config.h"
#include "naomi_host.h"
#include "nl_param.h"
#include "nl_port.h"

const char* const blur_names[BLUR_STYLES] = { "arcade", "clear" };
void (*blur_draw)(int no, int age);

#ifdef CVS2_MISTER
#define STYLE BLUR_CLEAR                /* one scene a frame, not two */
#else
#define STYLE BLUR_ARCADE
#endif

/* the game's */
extern uint8_t eff_scene, pic_keep;
extern uint32_t* efc_obj[];
extern float nl_scale_factor;
enum { EFF_BLUR = 2, OBJ_KEPT = 134, TEX_KEPT = 2 };

static int style = -1;

int blur_style(void) {
    if (style < 0) {
        const char *e = getenv("DOA2_BLUR"), *v = e != NULL ? e : config_get("ko_blur");
        int i;
        style = STYLE;
        for (i = 0; v != NULL && i < BLUR_STYLES; i++) {
            style = strcmp(v, blur_names[i]) == 0 ? i : style;
        }
    }
    return style;
}

void blur_style_set(int to) {
    style = to;
    config_set("ko_blur", blur_names[to]);
}

/* ---- the board ---- */

#define CENTRE_X 320.0f
#define CENTRE_Y 220.0f                 /* the fighters, a little over the middle */
#define ZOOM 1.045f
#define ZOOM_2 1.07f                    /* a picture two frames old: it goes further, and its alpha to the power 1.5 */
#define ALPHA_IN 0.25f
#define ALPHA_OUT 0.84f
#define NEAR 0.18f                      /* where it begins to grow from the one to the other, and where it has: of 400 pixels */
#define FAR 0.85f
#define FLASH_FRAMES 8                  /* the burst's flash comes up softer: more of the picture before in the middle */
#define FLASH_ALPHA 0.55f
#define FADE_FROM 18                    /* and from here to there it goes */
#define FADE_TO 32
#define FADE_LEFT 0.35f

void blur_board(RD_VTX v[BLUR_STRIPS][BLUR_STRIP], int age, int back) {
    const float zoom = back == 2 ? ZOOM_2 : ZOOM;
    float in = ALPHA_IN, fade = 1;
    int x, y, i;
    if (age < FLASH_FRAMES) {
        in += (FLASH_ALPHA - ALPHA_IN) * (float)(FLASH_FRAMES - age) / FLASH_FRAMES;
    }
    if (age > FADE_FROM) {
        fade = age >= FADE_TO ? FADE_LEFT : 1 - (1 - FADE_LEFT) * (float)(age - FADE_FROM) / (FADE_TO - FADE_FROM);
    }
    for (y = 0; y < BLUR_STRIPS; y++) {
        for (i = 0; i < BLUR_STRIP; i++) {
            RD_VTX* p = &v[y][i];
            float dx, dy, r, a;
            x = i / 2;
            p->x = (float)(x * RD_WIDTH) / (BLUR_STRIP / 2 - 1);
            p->y = (float)((y + (i & 1)) * RD_HEIGHT) / BLUR_STRIPS;
            p->z = BLUR_DEPTH;
            dx = p->x - CENTRE_X, dy = p->y - CENTRE_Y;
            r = (sqrtf(dx * dx + dy * dy) / 400 - NEAR) / (FAR - NEAR);
            r = r < 0 ? 0 : r > 1 ? 1 : r;
            r = r * r * (3 - 2 * r);
            p->u = CENTRE_X + dx / zoom, p->v = CENTRE_Y + dy / zoom;
            a = (in + (ALPHA_OUT - in) * r) * fade;
            a *= back == 2 ? sqrtf(a) : 1;
            p->base = (uint32_t)(a * 255 + 0.5f) << 24 | 0xFFFFFF;
            p->offset = 0;
        }
    }
}

/* ---- a blurred frame ---- */

static struct {
    unsigned frame;                 /* the frame that is one, by naomi_frames, plus 1 */
    int first;                      /* its first scene is on */
    int dropped;                    /* and isn't drawn */
    unsigned from, last;            /* the blur's first frame, and its last so far */
    int kept;                       /* so many of its pictures kept, by the front end */
    int no, keep;                   /* the game's texture; its picture is to be kept in it */
} now;

/* where the front end keeps none: the first scenes, the last two of them */
static struct {
    RD_TEXTURE tex;
    unsigned frame;                 /* plus 1; 0: none */
} kept[2];

static int age(void) {
    return (int)(now.last - now.from);
}

void __real_kmRenderTexture(const uint32_t* d, uint32_t flags);        /* d[7]: the surface (nl_tex.c) */
void __real_obj_put_lit_a(const uint8_t* obj, float trnsl);
void nlRenderTextureBegin(uint32_t id);  /* wrapped where the game is linked, so this is the real one */

void __wrap_nlRenderTextureBegin(uint32_t id) {
    unsigned frame = naomi_frames();
    nlRenderTextureBegin(id);
    now.first = id == TEX_KEPT && eff_scene == EFF_BLUR && !pic_keep && !rd_discard && (nl_send == NL_SEND_NONE || blur_draw != NULL) &&
                blur_style() == BLUR_CLEAR;
    if (!now.first) {
        return;
    }
    if (now.frame == 0 || frame - now.last > 6) {       /* some may not have been drawn */
        now.from = frame, now.kept = 0;
        kept[0].frame = kept[1].frame = 0;
    }
    now.last = frame, now.frame = frame + 1;
    now.dropped = blur_draw != NULL;
    if (now.dropped) {
        rd_discard = 1;
    }
}

static void keep(void) {
    static uint32_t* frame;
    const int to = kept[0].frame > kept[1].frame;       /* the older */
    RD_TEXTURE* t = &kept[to].tex;
    uint16_t* o;
    int x, y;
    if (t->texels == NULL) {
        t->width = t->height = 512, t->format = RD_RGB565;
        t->texels = calloc(512 * 512, 2);
    }
    if (frame == NULL) {
        frame = malloc(RD_WIDTH * RD_HEIGHT * 4);
    }
    if (t->texels == NULL || frame == NULL) {
        rd_begin_frame();
        return;
    }
    kept[to].frame = now.frame;
    t->serial = ++host_tex_serials;
    if (rd_capture == NULL || !rd_capture(t)) {
        rd_end_frame(frame, RD_WIDTH);
        for (o = t->texels, y = 0; y < RD_HEIGHT; y++) {
            for (x = 0; x < 512; x++) {
                uint32_t c = frame[y * RD_WIDTH + x];
                o[y * 512 + x] = (uint16_t)((c >> 8 & 0xF800) | (c >> 5 & 0x7E0) | (c >> 3 & 0x1F));
            }
        }
        t->serial = ++host_tex_serials;
    }
    rd_begin_frame();
}

void __wrap_kmRenderTexture(const uint32_t* d, uint32_t flags) {
    if (!now.first) {
        __real_kmRenderTexture(d, flags);
        return;
    }
    now.first = 0;
    if (now.dropped) {
        rd_discard = now.dropped = 0;
        now.no = (int)(d[7] >> 3 & (NL_MAX_TEX - 1));
        now.keep = 1;
    } else {
        keep();
    }
}

/* off the newest picture of a frame before this one */
static void board(void) {
    RD_VTX v[BLUR_STRIPS][BLUR_STRIP];
    RD_STATE s;
    const RD_TEXTURE* t = NULL;
    unsigned newest = 0;
    int i, k;
    for (i = 0; i < 2; i++) {
        if (kept[i].frame != now.frame && kept[i].frame > newest) {
            newest = kept[i].frame, t = &kept[i].tex;
        }
    }
    if (t == NULL) {
        return;
    }
    memset(&s, 0, sizeof s);
    s.list = RD_TRANS, s.depth = RD_GEQUAL;
    s.src = RD_SRC_ALPHA, s.dst = RD_INV_SRC_ALPHA;
    s.shading = RD_MODULATE_ALPHA, s.use_alpha = s.tex_alpha = 1;
    s.bilinear = 1, s.fog = RD_FOG_NONE, s.uv_mode = 3, s.mip_d = 4;
    s.origin = RD_SCENE, s.tex = t;
    blur_board(v, age(), 1);
    for (i = 0; i < BLUR_STRIPS; i++) {
        for (k = 0; k < BLUR_STRIP; k++) {
            RD_VTX* p = &v[i][k];
            p->x *= now.first ? 512.0f / RD_WIDTH : 1;  /* the first scene is as wide as its texture */
            p->u /= RD_WIDTH, p->v /= 512;
        }
        rd_strip(&s, v[i], BLUR_STRIP);
    }
}

void __wrap_obj_put_lit_a(const uint8_t* obj, float trnsl) {
    if (now.frame != naomi_frames() + 1 || rd_discard || obj != (const uint8_t*)efc_obj[OBJ_KEPT]) {
        __real_obj_put_lit_a(obj, trnsl);
        return;
    }
    nl_scale_factor = 1.0f;             /* as a model drawn leaves it */
    if (blur_draw == NULL) {
        board();
    } else if (now.kept >= 1) {
        blur_draw(now.no, age());
    }
}

int blur_kept(void) {
    int no = now.keep ? now.no : 0;
    if (now.dropped) {                  /* its first scene never ended */
        rd_discard = now.dropped = now.first = 0;
    }
    now.kept += now.keep;
    now.keep = 0;
    return no;
}
