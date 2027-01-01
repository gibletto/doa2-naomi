/*
 * nl_tex.c  Kamui2's textures and palettes: a surface's place in video memory is its number here, and its texels are
 * kept untwiddled
 */

#include <stdlib.h>
#include <string.h>

#include "naomi_host.h"
#include "nl_late.h"
#include "nl_mip.h"
#include "nl_param.h"
#include "nl_port.h"
#include "state.h"
#include "prof.h"
#include "snd.h"

/* the texture types: the kind in bits 8-15, the texel format in 0-7 */
enum {
    KM_TWIDDLED = 1, KM_TWIDDLED_MM, KM_VQ, KM_VQ_MM, KM_PAL4, KM_PAL4_MM, KM_PAL8, KM_PAL8_MM,
    KM_RECTANGLE, KM_STRIDE = 0x0B, KM_TWIDDLED_RECTANGLE = 0x0D,
};

typedef struct {
    uint32_t type, depth, format, u, v, size, flags;
    uint32_t surface;
} KMSURFACEDESC;

NL_TEX nl_tex[NL_MAX_TEX];
static int next_free = 1;

/* v's bits spread to the even bits */
static uint32_t spread(uint32_t v) {
    uint32_t i = 0, k;
    for (k = 0; v >> k; k++) {
        i |= (v >> k & 1) << (2 * k);
    }
    return i;
}

/* texel (x, y) of a twiddled texture is at col[x] + row[y] */
static uint32_t twiddle_col[1024], twiddle_row[1024];

static void twiddle_axes(uint32_t w, uint32_t h) {
    static uint32_t made_w, made_h;
    uint32_t n = w < h ? w : h, x, y;
    if (w == made_w && h == made_h) {
        return;
    }
    made_w = w;
    made_h = h;
    for (x = 0; x < w; x++) {
        twiddle_col[x] = (w > h ? x / n * n * n : 0) + (spread(x % n) << 1);
    }
    for (y = 0; y < h; y++) {
        twiddle_row[y] = (w > h ? 0 : y / n * n * n) + spread(y % n);
    }
}

/* the smaller levels come first, the 1x1 level after one texel of padding */
static uint32_t mip_offset(uint32_t n) {
    uint32_t t = 1, s;
    for (s = 1; s < n; s <<= 1) {
        t += s * s;
    }
    return t;
}

static int mipmapped(int kind) {
    return kind == KM_TWIDDLED_MM || kind == KM_VQ_MM || kind == KM_PAL4_MM || kind == KM_PAL8_MM;
}

static int paletted(int kind) {
    return kind >= KM_PAL4 && kind <= KM_PAL8_MM;
}

static void unpack_level(int kind, int w, int h, const uint8_t* b, void* out) {
    const uint16_t* p = (const uint16_t*)b;
    uint16_t* o = out;
    uint8_t* o8 = out;
    int x, y;
    if (kind == KM_VQ || kind == KM_VQ_MM) {
        const uint8_t* index = b + 2048;
        if (kind == KM_VQ_MM && w > 1) {
            int s;
            index += 1;
            for (s = 2; s < w; s <<= 1) {
                index += (s / 2) * (s / 2);
            }
        }
        if (w == 1) {
            o[0] = p[index[0] * 4];
            return;
        }
        twiddle_axes((uint32_t)w / 2, (uint32_t)h / 2);
        for (y = 0; y < h; y++) {
            for (x = 0; x < w; x++) {
                o[y * w + x] = p[index[twiddle_col[x / 2] + twiddle_row[y / 2]] * 4 + (x & 1) * 2 + (y & 1)];
            }
        }
        return;
    }
    if (kind == KM_RECTANGLE || kind == KM_STRIDE) {
        memcpy(out, b, (size_t)w * h * 2);
        return;
    }
    twiddle_axes((uint32_t)w, (uint32_t)h);
    if (kind == KM_PAL4 || kind == KM_PAL4_MM) {
        b += kind == KM_PAL4_MM ? (mip_offset((uint32_t)w) + 2) / 2 : 0;
        for (y = 0; y < h; y++) {
            for (x = 0; x < w; x++) {
                uint32_t i = twiddle_col[x] + twiddle_row[y];
                o8[y * w + x] = b[i >> 1] >> (i & 1) * 4 & 15;
            }
        }
        return;
    }
    if (kind == KM_PAL8 || kind == KM_PAL8_MM) {
        b += kind == KM_PAL8_MM ? mip_offset((uint32_t)w) + 2 : 0;
        for (y = 0; y < h; y++) {
            for (x = 0; x < w; x++) {
                o8[y * w + x] = b[twiddle_col[x] + twiddle_row[y]];
            }
        }
        return;
    }
    p += kind == KM_TWIDDLED_MM ? mip_offset((uint32_t)w) : 0;
    for (y = 0; y < h; y++) {
        for (x = 0; x < w; x++) {
            o[y * w + x] = p[twiddle_col[x] + twiddle_row[y]];
        }
    }
}

const RD_TEXTURE* nl_tex_find(uint32_t tcw) {
    uint32_t i = tcw & 0x1FFFFF;
    return i != 0 && i < NL_MAX_TEX && nl_tex[i].used ? &nl_tex[i].tex : NULL;
}

/* ---- for the state's journal (state.c): a texture as it was, in the core's memory too ---- */

void nl_tex_let_go(NL_TEX* t) {
    free(t->tex.texels);
    free(t->sent);
    t->tex.texels = t->sent = NULL;
}

/* where the chip reads it: with levels and no code book, a word further on than the file begins, as Kamui loads it */
static uint32_t skip_of(const NL_TEX* t) {
    return t->kind == KM_TWIDDLED_MM ? 4 : 0;
}

/* before it changes: what was sent of it */
void nl_tex_keep(int no) {
    NL_TEX* t = &nl_tex[no];
    const uint8_t* at = nl_send && t->used && t->sent == NULL ? nl_param_tex_at(no) : NULL;
    if (at != NULL && nl_vram_wait != NULL) {
        nl_vram_wait();             /* a picture on its way into it (capture) is there */
    }
    if (at != NULL && (t->sent = malloc((size_t)t->bytes + 16)) != NULL) {
        memcpy(t->sent, at + skip_of(t), (size_t)t->bytes + 16 - skip_of(t));
    }
}

static void send_tex(int no, const void* data) {
    uint32_t skip = skip_of(&nl_tex[no]);
    nl_param_tex_load(no, data, skip, (uint32_t)nl_tex[no].bytes + 16 - skip);
}

static int levels_can(int kind, int format, int width, int height) {
    return (kind == KM_TWIDDLED || kind == KM_VQ) && nl_mip_can(format, width, height);
}

/* once nl_tex has it back: sent again */
void nl_tex_back(int no) {
    const NL_TEX* t = &nl_tex[no];
    if (!nl_send) {
        return;
    }
    nl_late_wait();
    nl_param_tex_free(no);
    if (t->used) {
        nl_param_tex_make(no, (uint32_t)t->bytes + 16, levels_can(t->kind, t->tex.format, t->tex.width, t->tex.height));
        if (t->sent != NULL) {
            send_tex(no, t->sent);
        }
    }
}

int kmCreateTextureSurface(KMSURFACEDESC* d, int width, int height, uint32_t type) {
    int kind = type >> 8 & 0xff, i, n, k, can;
    size_t texel = paletted(kind) ? 1 : 2, bytes = (size_t)width * height * texel, own;
    NL_TEX* t;
    for (n = 0, i = next_free; n < NL_MAX_TEX && (i == 0 || nl_tex[i].used); n++) {
        i = (i + 1) % NL_MAX_TEX;
    }
    if (n == NL_MAX_TEX) {
        host_log("textures: none free");
        return 1;
    }
    next_free = (i + 1) % NL_MAX_TEX;
    t = &nl_tex[i];
    nl_late_wait();
    state_tex(i);
    memset(&t->tex, 0, sizeof t->tex);
    can = levels_can(kind, (int)(type & 0xff), width, height);
    t->made = can && !nl_send;                  /* sent, they are made when first wanted (nl_param.c) */
    t->kind = t->made ? kind + 1 : kind;        /* the same with levels */
    t->tex.width = width;
    t->tex.height = height;
    t->tex.format = paletted(kind) ? (kind <= KM_PAL4_MM ? RD_PAL4 : RD_PAL8) : (int)(type & 0xff);
    if (nl_send != NL_SEND_CORE) {      /* the core reads its own copy, as the game has it */
        t->tex.texels = calloc(1, bytes * 3 / 2 + 16);
        if (t->tex.texels == NULL) {
            return 1;
        }
    }
    own = bytes;
    if (mipmapped(t->kind) && width == height) {
        for (k = 1; width >> k; k++) {
            t->tex.mip[k] = t->tex.texels != NULL ? (uint8_t*)t->tex.texels + bytes : NULL;
            bytes += (size_t)(width >> k) * (height >> k) * texel;
            t->tex.levels = k;
        }
    }
    t->tex.serial = ++host_tex_serials;
    t->used = 1;
    d->u = (uint32_t)width;
    d->v = (uint32_t)height;
    d->depth = 16;
    d->size = (uint32_t)(t->made ? own : bytes);      /* the game's own reckoning */
    d->surface = (uint32_t)i * 8;
    d->format = (uint32_t)t->tex.format << 27;
    t->bytes = (int)(kind == KM_VQ || kind == KM_VQ_MM ? 2048 + bytes / 8 : t->tex.format == RD_PAL4 ? bytes / 2 : bytes);
    d->flags = (mipmapped(kind) ? 1u << 31 : 0) | (kind == KM_VQ || kind == KM_VQ_MM ? 1u << 30 : 0) |
               (kind == KM_RECTANGLE || kind == KM_STRIDE ? 1u << 26 : 0) | (kind == KM_STRIDE ? 1u << 25 : 0);
    if (nl_send) {
        nl_param_tex_make(i, (uint32_t)t->bytes + 16, can);        /* and the mip levels' first bytes */
    }
    return 0;
}

int kmLoadTexture(KMSURFACEDESC* d, const void* data) {
    uint32_t i = d->surface >> 3;
    NL_TEX* t = &nl_tex[i & (NL_MAX_TEX - 1)];
    int k;
    if (i == 0 || i >= NL_MAX_TEX || !t->used || data == NULL) {
        return 1;
    }
    PROF_START(t0);
    nl_late_wait();
    if (t->made) {
        data = nl_mip_make(t->kind == KM_VQ_MM, t->tex.format, t->tex.width, data);
    }
    if (nl_send && state_on()) {        /* a copy of its own, as below */
        state_tex((int)i);
        t->sent = malloc((size_t)t->bytes + 16);
        if (t->sent != NULL) {
            memcpy(t->sent, data, (size_t)t->bytes + 16);
        }
    }
    if (nl_send) {
        send_tex((int)i, data);
    }
    if (nl_send == NL_SEND_CORE) {
        PROF_STOP(PZ_NL_TEX, t0);
        PROF_COUNT(PC_TEX_BYTES, t->bytes);
        snd_keep();
        return 0;                   /* nothing here reads its texels */
    }
    if (state_on()) {   /* into texels of its own: the journal keeps what it had */
        size_t whole = (size_t)t->tex.width * t->tex.height * (paletted(t->kind) ? 1 : 2);
        if (!nl_send) {
            state_tex((int)i);
        }
        t->tex.texels = calloc(1, whole * 3 / 2 + 16);
        for (k = 1; k <= t->tex.levels; k++) {
            t->tex.mip[k] = (uint8_t*)t->tex.texels + whole;
            whole += (size_t)(t->tex.width >> k) * (t->tex.height >> k) * (paletted(t->kind) ? 1 : 2);
        }
    }
    unpack_level(t->kind, t->tex.width, t->tex.height, data, t->tex.texels);
    for (k = 1; k <= t->tex.levels; k++) {
        unpack_level(t->kind, t->tex.width >> k, t->tex.height >> k, data, (void*)t->tex.mip[k]);
    }
    t->tex.serial = ++host_tex_serials;
    PROF_STOP(PZ_NL_TEX, t0);
    PROF_COUNT(PC_TEX_BYTES, t->bytes);
    return 0;
}

/* Sega's: from the cartridge's side, or from RAM */
int kmLoadTextureRom(KMSURFACEDESC* d, const void* data) {
    return kmLoadTexture(d, data);
}

int kmFreeTexture(KMSURFACEDESC* d) {
    uint32_t i = d->surface >> 3;
    if (i != 0 && i < NL_MAX_TEX && nl_tex[i].used) {
        nl_late_wait();
        state_tex((int)i);
        nl_tex[i].used = 0;
        nl_param_tex_free((int)i);
    }
    return 0;
}

static uint32_t* frame;         /* a scene drawn by the CPU, on its way to a texture */

void nl_tex_free_all(void) {
    int i;
    nl_late_wait();
    free(frame);
    frame = NULL;
    for (i = 0; i < NL_MAX_TEX; i++) {
        nl_tex_let_go(&nl_tex[i]);
    }
    memset(nl_tex, 0, sizeof nl_tex);
    nl_param_tex_none();
}

void kmGarbageCollectTexture(void) {
}

void kmGetFreeTextureMem(uint32_t* total, uint32_t* largest) {
    *total = *largest = 0x400000;
}

int kmQueryFinishLastTextureDMA(void) {
    return 0;
}

void kmyEnableASyncCopy(int on) {
    (void)on;
}

static void capture(KMSURFACEDESC* d) {
    NL_TEX* t = &nl_tex[d->surface >> 3 & (NL_MAX_TEX - 1)];
    int x, y;
    if (rd_discard) {
        nl_param_frame_put();   /* a frame not shown: the texture as it was */
        return;
    }
    if (nl_send) {
        nl_param_regs_put();
    }
    free(t->sent);
    t->sent = NULL;
    if (nl_send == NL_SEND_READ) {
        nl_late_wait();
        nl_param_read();
        nl_param_profile();
        nl_param_begin_put();
    }
    if (nl_send == NL_SEND_CORE) {
        uint8_t* to = nl_param_tex_at((int)(t - nl_tex));     /* noted with the rest: nobody waits for the picture here */
        if (t->used && to != NULL && t->tex.format == RD_RGB565 && nl_send_capture != NULL) {
            nl_send_capture(to, t->tex.width, t->tex.height);
        }
        nl_param_begin_put();
        nl_param_frame_put();
        return;
    }
    if (rd_capture != NULL && t->used) {
        t->tex.serial = ++host_tex_serials;
        if (rd_capture(&t->tex)) {
            rd_begin_frame();
            return;
        }
    }
    if (frame == NULL) {
        frame = malloc(RD_WIDTH * RD_HEIGHT * 4);
    }
    rd_end_frame(frame, RD_WIDTH);
    if (t->used && t->tex.format == RD_RGB565) {
        uint16_t* o = t->tex.texels;
        for (y = 0; y < t->tex.height && y < RD_HEIGHT; y++) {
            for (x = 0; x < t->tex.width && x < RD_WIDTH; x++) {
                uint32_t c = frame[y * RD_WIDTH + x];
                o[y * t->tex.width + x] = (uint16_t)((c >> 8 & 0xF800) | (c >> 5 & 0x7E0) | (c >> 3 & 0x1F));
            }
        }
        t->tex.serial = ++host_tex_serials;
    }
    rd_begin_frame();
}

/* the scene so far, drawn into the surface; what follows is a new one */
void kmRenderTexture(KMSURFACEDESC* d, uint32_t flags) {
    PROF_START(t);
    (void)flags;
    capture(d);
    if (nl_send != NL_SEND_CORE) {      /* a core's front end times the copy itself, on the thread that makes it */
        PROF_STOP(PZ_READBACK, t);
    }
}

/* ---- the palette ---- */

uint32_t PaletteBuffer_[1024];
static int palette_mode;

void kmSetPaletteMode(int mode) {
    palette_mode = mode;
}

static uint32_t bits(uint32_t v, int n) {
    v &= (1u << n) - 1;
    return n == 5 ? v << 3 | v >> 2 : n == 6 ? v << 2 | v >> 4 : v * 17;
}

/* the game gives it anew at every vertical blank, mostly the same */
void kmSetPaletteData(const uint32_t* p) {
    static uint32_t last[1024];
    static int last_mode;
    int i;
    if (!rd_palette_old && palette_mode == last_mode && memcmp(last, p, sizeof last) == 0) {
        return;
    }
    memcpy(last, p, sizeof last);
    last_mode = palette_mode;
    rd_palette_old = 0;
    for (i = 0; i < 1024; i++) {
        uint32_t c = p[i];
        switch (palette_mode) {
        case 0: c = (c >> 15 & 1) * 0xFF000000u | bits(c >> 10, 5) << 16 | bits(c >> 5, 5) << 8 | bits(c, 5); break;
        case 1: c = 0xFF000000u | bits(c >> 11, 5) << 16 | bits(c >> 5, 6) << 8 | bits(c, 5); break;
        case 2: c = bits(c >> 12, 4) << 24 | bits(c >> 8, 4) << 16 | bits(c >> 4, 4) << 8 | bits(c, 4); break;
        default: break;
        }
        rd_palette[i] = c;
    }
    rd_palette_serial++;
}

void nl_tex_state(STATE_ADD add) {
    add(&next_free, sizeof next_free, "next_free");
    add(PaletteBuffer_, sizeof PaletteBuffer_, "PaletteBuffer_");
    add(&palette_mode, sizeof palette_mode, "palette_mode");
}
