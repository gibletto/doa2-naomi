/*
 * mister_vr2.c  The picture on Pinedra GPU SPEC VR2: the library's parameters (nl_param.c) sent as the frame is built, so
 * that the core reads the fighters while the ARM works on the stage. The opaque list goes straight into the core's
 * memory; the volumes, punch-through and translucent lists follow at the frame's end. In place of mister_pinedra.c
 */

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>

#include "blur.h"
#include "config.h"
#include "mister_front.h"
#include "mister_reset.h"
#include "mister_screen.h"
#include "naomi_host.h"
#include "nl_late.h"
#include "nl_mip.h"
#include "nl_param.h"
#include "prof.h"
#include "rd.h"
#include "rd_gl1.h"
#include "vr2.h"
#ifdef __ARM_NEON
#include <arm_neon.h>
#endif

RD_GL1_STATS rd_gl1_stats;

static int opened;
static pnd_dev* dv;
static double core_mhz;
static uint32_t seen;               /* the refresh count at the last swap */
static uint32_t begun, ended;       /* the kit's numbers of the frame begun last, and of the last one all sent */
static uint32_t closed;             /* and of the last one all noted (nl_late.h): the game's thread goes by this */
static uint32_t ended_us;           /* when ended's was sent, by mister_us */
static uint32_t opaque;             /* bytes of the opaque list the kit knows of */
static uint8_t volumes[0x100000] __attribute__((aligned(64)));

/* ---- the wait for the core ---- */

/* DOA2_CORE_NAP=N: a wait for the core begins with one sleep, to N % of the shortest of the last frames' drawing after the
   frame's start; then the kit's short looks, as without it (0, the default). The core has no interrupt for a frame's end */
#define NAP_FRAMES 8
#define FRAMES_SENT 3               /* the kit's V_REGS_N: a frame is begun once the third before it is done */
static struct {
    int part;                       /* N; -1: not read yet */
    uint32_t done, from, at;        /* the last frame seen done; a time it was not done yet; the last look's */
    uint32_t took[NAP_FRAMES], n;   /* us */
    uint32_t naps, late;            /* the sleeps, and those the frame ended in */
    uint64_t slept;
} nap = { .part = -1 };

static void nap_look(void) {
    uint32_t done = dev_fence_read(dv), now = (uint32_t)mister_us(), no, cycles;
    if (done != nap.done) {
        dev_status(dv, &no, &cycles);
        nap.took[nap.n++ % NAP_FRAMES] = core_mhz > 0 ? (uint32_t)(cycles / core_mhz) : 0;
        nap.from = nap.at;          /* the next frame can't have been started before */
        nap.done = done;
    }
    nap.at = now;
}

/* before the kit's own wait for that frame */
static void nap_until(uint32_t frame) {
    uint32_t least, i;
    int32_t left;
    if (nap.part < 0) {
        nap.part = getenv("DOA2_CORE_NAP") != NULL ? atoi(getenv("DOA2_CORE_NAP")) : 0;
        nap.part = nap.part < 0 ? 0 : nap.part > 100 ? 100 : nap.part;
    }
    if (nap.part == 0) {
        return;
    }
    nap_look();
    if ((int32_t)(nap.done - frame) >= 0 || nap.n < NAP_FRAMES) {
        return;
    }
    for (least = nap.took[0], i = 1; i < NAP_FRAMES; i++) {
        least = nap.took[i] < least ? nap.took[i] : least;
    }
    least = least < 50000 ? least : 50000;
    left = (int32_t)(nap.from + least * (uint32_t)nap.part / 100 - nap.at);
    if (left > 200) {
        usleep((useconds_t)left);
        nap.naps++, nap.slept += (uint32_t)left;
        nap.late += (int32_t)(dev_fence_read(dv) - frame) >= 0;
    }
    /* the short looks are made here, so that the time the frame ends is known; a core that hangs is the kit's to find */
    for (i = 0; i < 2000 && (int32_t)(nap.done - frame) < 0; i++) {
        nap_look();
        if ((int32_t)(nap.done - frame) < 0) {
            usleep(50);
        }
    }
}

/* ---- a core that stands still ---- */

/* A frame that never ends (mister_reset.h) isn't the game's end: the wrapper resets the core, and the
   game goes on without the frames that were on their way. DOA2_CORE_RESET=N,M,... above 1: a sound core reset at those frames, to try it. 0,
   a start without a wrapper that can, or when it stands still again soon after: the program ends, and the wrapper says why
   (PND_TADUMP_DIR set: the kit ends it after three seconds, and saves the frame).
   Whichever thread waits for the core does all of it, as only that one speaks to the kit then: the drawing's, where there
   is one, else the game's */
static int came_back;                   /* for the game's thread: the screen's refreshes are counted from 0 again */
#ifndef DOA2_VR2_DRY
static int back_on;                     /* DOA2_CORE_RESET */
static const char* back_at;             /* the frames to try it at that are still to come */
#define STILL_BACK 15u                  /* refreshes: 250 ms */
#define STILL_END 60u
#define AGAIN_US 10000000u
#define EXIT_CORE_STOPPED 6             /* the kit's: the wrapper has a line for the player */

static volatile uint32_t* control(void);

static void kit_beat(void) {
    dev_submit(dv, NULL, 0);
}

static void nap_us(unsigned us) {
    usleep(us);
}

static CORE_WAYS ways = { NULL, NULL, NULL, mister_core_hold, mister_core_let_go, kit_beat, mister_us, nap_us };

static void back_init(void) {
    back_at = getenv("DOA2_CORE_RESET");
    back_on = back_at == NULL || atoi(back_at) != 0;
    if (back_at != NULL && atoi(back_at) <= 1) {
        back_at = NULL;
    }
    if (back_on != 0 && !mister_core_can()) {
        if (getenv("DOA2_CORE_RESET") != NULL) {
            host_log("vr2: DOA2_CORE_RESET: this start of the game has no wrapper that resets the core");
        }
        back_on = 0;
    }
    ways.ctrl = control();
    ways.ring = dev_ptr(dv, PND_RING), ways.fence = dev_ptr(dv, PND_FENCE);
}

static void core_said(const uint32_t* w, const char* why) {
    uint32_t done = dev_fence_read(dv);
    host_log("vr2: %s: frame %u of %u sent, refresh %u; the core's words %08x%08x %08x%08x %08x%08x", why, done + 1, ended,
             control()[0x2008 / 4] & 0xFFFF, w[1], w[0], w[3], w[2], w[5], w[4]);
}

static void bring_back(const uint32_t* w, const char* why) {
    static uint64_t last;
    uint64_t from = mister_us();
    int ok;
    core_said(w, why);
    if (last != 0 && from - last < AGAIN_US) {
        host_log("vr2: so soon after a reset: the program ends");
        exit(EXIT_CORE_STOPPED);
    }
    last = from;
    ok = core_reset(&ways, ended);
    host_log("vr2: the core %s after its reset, %u ms", ok ? "is back" : "DOESN'T COME BACK, and the program ends",
             (unsigned)((mister_us() - from) / 1000));
    host_log_now();         /* the next may need the power switch */
    if (!ok) {
        exit(EXIT_CORE_STOPPED);
    }
    __atomic_store_n(&came_back, 1, __ATOMIC_RELEASE);
}

/* before a wait of the kit's for that frame, which has been sent whole. One that is still being sent (a texture that comes
   in the middle of it) is lost with the others: its end draws an empty picture */
static void until_done(uint32_t frame) {
    static CORE_LOOK look;
    static uint32_t told;
    uint64_t from;
    if (back_on != 0 && back_at != NULL && ended >= (uint32_t)atoi(back_at)) {
        static const uint32_t none[CORE_WORDS];
        back_at = strchr(back_at, ',');
        back_at = back_at != NULL ? back_at + 1 : NULL;
        bring_back(none, "a reset to try it");
    }
    from = mister_us();
    while ((int32_t)(dev_fence_read(dv) - frame) < 0 && mister_us() - from < 3000000) {     /* then the kit's own end */
        if (core_stuck(&look, &ways, back_on != 0 ? STILL_BACK : STILL_END)) {
            if (back_on == 0 && getenv("PND_TADUMP_DIR") != NULL) {
                if (told != frame) {
                    core_said(look.words, "the core stands still, and the kit will save the frame");
                }
                told = frame;
                usleep(50);
                continue;
            }
            if (back_on == 0) {
                core_said(look.words, "the core stands still, and the program ends");
                exit(EXIT_CORE_STOPPED);
            }
            bring_back(look.words, "the core stands still");
        } else {
            usleep(50);
        }
    }
}
#else
static void back_init(void) {
}
static void until_done(uint32_t frame) {
    (void)frame;
}
#endif

/* ---- a picture kept as a texture ---- */

/* The frame so far is drawn into the framebuffer that is never shown, and copied from there into the texture: 16-bit
   texels in rows. The core has no way of its own (its framebuffers have 32 bits a pixel, its textures 16: its
   doc/SPEC_VR2.md, section 7), so the ARM copies. Nobody stands still for it: the picture's end is noted like any other,
   the frame after it is sent while the core draws, and the copy is made before that frame's end, the first that can read
   the texture. Whoever else reads or writes texture memory before then has the copy made first (wait_core) */
static struct {
    uint8_t* to;
    int width, height;
    uint32_t frame;                 /* the kit's number of the frame that draws it; 0: none is on its way */
    unsigned n;                     /* for the log: so many, */
    uint64_t waited, copied;        /* their waits for the core and their copies, us */
} kept;

/* texture memory written by the game's thread: its processor's write buffers emptied, as the drawing's thread, which tells
   the core how far to read, can only empty its own */
static void wrote(void) {
    dev_direct_sync(dv);
}

/* n of the framebuffer's pixels as RGB565 */
static void texels(uint16_t* to, const uint32_t* from, int n) {
    int x = 0;
#ifdef __ARM_NEON
    for (; x + 16 <= n; x += 16) {
        uint8x16x4_t c = vld4q_u8((const uint8_t*)(from + x));      /* blue, green, red */
        uint16x8_t a = vshll_n_u8(vget_low_u8(c.val[2]), 8), b = vshll_n_u8(vget_high_u8(c.val[2]), 8);
        a = vsriq_n_u16(a, vshll_n_u8(vget_low_u8(c.val[1]), 8), 5);
        b = vsriq_n_u16(b, vshll_n_u8(vget_high_u8(c.val[1]), 8), 5);
        a = vsriq_n_u16(a, vshll_n_u8(vget_low_u8(c.val[0]), 8), 11);
        b = vsriq_n_u16(b, vshll_n_u8(vget_high_u8(c.val[0]), 8), 11);
        vst1q_u16(to + x, a);
        vst1q_u16(to + x + 8, b);
    }
#endif
    for (; x < n; x++) {
        uint32_t c = from[x];
        to[x] = (uint16_t)((c >> 8 & 0xF800) | (c >> 5 & 0x7E0) | (c >> 3 & 0x1F));
    }
}

/* The blur's picture (blur.h) is one that was shown, at half its size: every other line, and two pixels of a line made one.
   What stands on the screen in front of the scene (words, gauges) would leave a trail, and is taken out. It is taken at the
   next frame but one's start, when the core has long done it and the drawing's thread has nothing else yet; two places in
   the game's texture by turns, as the core may still read the last one's */
#define HALF_WIDTH (RD_WIDTH / 2)
#define HALF_HEIGHT (RD_HEIGHT / 2)
#define MARKS 96
typedef struct {
    int x0, y0, x1, y1;             /* the half picture's pixels, the ends in it */
} MARK;
static struct {
    uint32_t frame;                 /* the kit's number of it; 0: none */
    MARK box[MARKS];
    int n;
} shown[2];                         /* by its frame's number */
static uint32_t shown_taken;        /* the last taken, */
static int shown_in;                /* into this texture */
#define SHOWN_PLACE 256             /* the second's first line in the texture */

/* n pixels of the framebuffer's, an even number, as half as many */
static void texels_half(uint16_t* to, const uint32_t* from, int n) {
    int x = 0;
#ifdef __ARM_NEON
    for (; x + 16 <= n; x += 16) {
        uint8x16x4_t c = vld4q_u8((const uint8_t*)(from + x));
        uint16x8_t a = vshlq_n_u16(vpaddlq_u8(c.val[2]), 7);
        a = vsriq_n_u16(a, vshlq_n_u16(vpaddlq_u8(c.val[1]), 7), 5);
        a = vsriq_n_u16(a, vshlq_n_u16(vpaddlq_u8(c.val[0]), 7), 11);
        vst1q_u16(to + x / 2, a);
    }
#endif
    for (; x < n; x += 2) {
        uint32_t a = from[x], b = from[x + 1];
        uint32_t rb = (a & 0xFF00FF) + (b & 0xFF00FF), g = (a >> 8 & 0xFF) + (b >> 8 & 0xFF);
        to[x / 2] = (uint16_t)((rb >> 9 & 0xF800) | (g << 2 & 0x7E0) | (rb >> 4 & 0x1F));
    }
}

/* the marks' pixels go: each stretch of them down a column is what is above it, going over into what is below */
static void marks_fill(uint16_t (*p)[HALF_WIDTH], const MARK* box, int n) {
    static uint8_t in[HALF_HEIGHT][HALF_WIDTH];
    int i, x, y;
    memset(in, 0, sizeof in);
    for (i = 0; i < n; i++) {
        const MARK* m = &box[i];
        for (y = m->y0; y <= m->y1; y++) {
            memset(&in[y][m->x0], 1, (size_t)(m->x1 - m->x0 + 1));
        }
    }
    for (i = 0; i < n; i++) {
        const MARK* m = &box[i];
        for (x = m->x0; x <= m->x1; x++) {
            int from = m->y0, to = m->y0, above, below;
            uint32_t s, t;
            if (!in[from][x]) {
                continue;           /* another's too, and done with it */
            }
            while (from > 0 && in[from - 1][x]) {
                from--;
            }
            while (to < HALF_HEIGHT - 1 && in[to + 1][x]) {
                to++;
            }
            above = from > 0 ? from - 1 : to + 1, below = to < HALF_HEIGHT - 1 ? to + 1 : from - 1;
            if (above >= HALF_HEIGHT || below < 0) {
                continue;
            }
            s = p[above][x], t = p[below][x];
            s = (s | s << 16) & 0x7E0F81F, t = (t | t << 16) & 0x7E0F81F;       /* room between the colours */
            for (y = from; y <= to; y++) {
                uint32_t k = (uint32_t)((y - from + 1) * 32 / (to - from + 2)), c = (s * (32 - k) + t * k) >> 5 & 0x7E0F81F;
                p[y][x] = (uint16_t)(c | c >> 16);
                in[y][x] = 0;
            }
        }
    }
}

static int mark_add(MARK* box, int n, float x0, float y0, float x1, float y1) {
    MARK m;
    if (!(x1 > 0 && y1 > 0 && x0 < RD_WIDTH && y0 < RD_HEIGHT && x1 > x0 && y1 > y0) || n == MARKS) {
        return n;
    }
    m.x0 = x0 < 2 ? 0 : (int)x0 / 2 - 1, m.y0 = y0 < 2 ? 0 : (int)y0 / 2 - 1;
    m.x1 = x1 > RD_WIDTH - 4 ? HALF_WIDTH - 1 : (int)x1 / 2 + 1, m.y1 = y1 > RD_HEIGHT - 4 ? HALF_HEIGHT - 1 : (int)y1 / 2 + 1;
    if ((m.x1 - m.x0 + 1) * (m.y1 - m.y0 + 1) <= HALF_WIDTH * HALF_HEIGHT / 4) {        /* else a fade or a flash: the picture's own */
        box[n++] = m;
    }
    return n;
}

/* the marks in a list: flat, facing the screen, nearer than anything of the scene's; the chip's sprites */
static int marks_find(int list, MARK* box, int found) {
    enum { MARK_DEPTH = 3, POLYGON = 4, SPRITE = 5, VERTEX = 7 };
    uint32_t n, i;
    const uint8_t* p = nl_param_list(list, &n);
    float x0 = 0, y0 = 0, x1 = 0, y1 = 0, z = 0;
    int sprite = 0, corners = 0, flat = 1;
    for (i = 0; i + 32 <= n; i += 32) {
        float v[16];
        uint32_t w;
        int k, last, count;
        memcpy(&w, p + i, 4);
        if (w >> 29 == POLYGON || w >> 29 == SPRITE) {
            sprite = w >> 29 == SPRITE;
            continue;
        }
        if (w >> 29 != VERTEX || (sprite && i + 64 > n)) {
            continue;
        }
        memcpy(v, p + i, sprite ? 64 : 32);
        count = sprite ? 4 : 1, last = sprite || (w >> 28 & 1);
        for (k = 0; k < count; k++) {
            float x = v[1 + 3 * k], y = v[2 + 3 * k];
            if (corners++ == 0) {
                x0 = x1 = x, y0 = y1 = y, z = v[3], flat = 1;
            }
            x0 = x < x0 ? x : x0, x1 = x > x1 ? x : x1, y0 = y < y0 ? y : y0, y1 = y > y1 ? y : y1;
            flat = flat && (k == 3 || v[3 + 3 * k] == z);
        }
        if (last) {
            if (flat && z > MARK_DEPTH && z != BLUR_DEPTH) {
                found = mark_add(box, found, x0, y0, x1, y1);
            }
            corners = 0;
        }
        i += sprite ? 32 : 0;
    }
    return found;
}

/* for the frame that begins: the one before the last sent */
static void run_shown(const void* d) {
    static uint16_t half[HALF_HEIGHT][HALF_WIDTH] __attribute__((aligned(64)));
    static uint32_t row[RD_WIDTH] __attribute__((aligned(64)));
    const uint32_t frame = begun - 1, at = pnd_fb(frame % 3);
    const uint8_t* fb = NULL;
    const __typeof__(shown[0])* s = &shown[frame & 1];
    const int no = *(const int*)d, pitch = nl_tex[no].tex.width * 2;
    uint8_t* to = nl_param_tex_at(no);
    uint64_t from;
    int y;
    if (to == NULL || s->frame != frame || frame == 0 || shown_taken == frame) {
        return;
    }
    to += (frame & 1) * SHOWN_PLACE * pitch;
    PROF_START(t);
    from = mister_us();
    until_done(frame);
    dev_fence_wait(dv, frame);
    kept.waited += mister_us() - from, from = mister_us();
#ifndef DOA2_VR2_DRY
    fb = dev_direct(dv, at);
#endif
    for (y = 0; y < HALF_HEIGHT; y++) {
        const uint32_t line = (uint32_t)y * 2 * RD_WIDTH * 4;
        if (fb == NULL) {
            dev_read(dv, at + line, row, sizeof row);
        }
        texels_half(half[y], fb != NULL ? (const uint32_t*)(fb + line) : row, RD_WIDTH);
    }
    marks_fill(half, s->box, s->n);
    for (y = 0; y < HALF_HEIGHT; y++) {
        memcpy(to + y * pitch, half[y], sizeof half[y]);
    }
    wrote();
    shown_taken = frame, shown_in = no;
    kept.n++, kept.copied += mister_us() - from;
    PROF_STOP(PZ_READBACK, t);
}

/* the picture on its way, if there is one, is in its texture. Only the pixels the texture takes are read, straight from
   the core's memory where that reads in bursts (the kit's write-combined mapping) */
static void kept_take(void) {
    static uint32_t row[RD_WIDTH] __attribute__((aligned(64)));
    const uint8_t* fb = NULL;
    uint64_t from, drawn;
    int w = kept.width < RD_WIDTH ? kept.width : RD_WIDTH, y;
    if (kept.frame == 0) {
        return;
    }
    PROF_START(t);
    from = mister_us();
    nap_until(kept.frame);
    until_done(kept.frame);
    dev_fence_wait(dv, kept.frame);
    drawn = mister_us();
#ifndef DOA2_VR2_DRY
    fb = dev_direct(dv, PND_FB3);
#endif
    for (y = 0; y < kept.height && y < RD_HEIGHT; y++) {
        uint16_t* to = (uint16_t*)(kept.to + (size_t)y * (size_t)kept.width * 2);
        if (fb != NULL) {
            texels(to, (const uint32_t*)(fb + (size_t)y * RD_WIDTH * 4), w);
        } else {
            dev_read(dv, PND_FB3 + (uint32_t)y * RD_WIDTH * 4, row, (size_t)w * 4);
            texels(to, row, w);
        }
    }
    wrote();
    kept.frame = 0;
    kept.n++, kept.waited += drawn - from, kept.copied += mister_us() - drawn;
    PROF_STOP(PZ_READBACK, t);
}

/* ---- a frame ---- */

/* the frame's first parameter is on its way: the core told of it, with the fog as it is now */
static void frame_open(void) {
    uint32_t room;
    uint8_t* at;
    PROF_START(t);
    nl_param_registers(VR2_REGS, VR2_VRAM32);
    port_frames = naomi_frames();
    if (begun >= FRAMES_SENT) {
        nap_until(begun + 1 - FRAMES_SENT);
        until_done(begun + 1 - FRAMES_SENT);
    }
    pnd_vr2_list_init((int)(begun & 7));
    PROF_STOP(PZ_GPU_WAIT, t);      /* until the core has a place for it */
    begun++;
    opaque = 0;
    at = pnd_vr2_ta_next(&room);
    nl_param_into(NL_LIST_OP, at);
}

/* the opaque list has BYTES written: the core may read up to there */
static void frame_more(uint32_t bytes) {
    int dropped;
    uint32_t at;
    pnd_vr2_ta_reserve(bytes - opaque, &dropped, &at);
    opaque = bytes;
}

static void send_cached(const uint8_t* list, uint32_t bytes) {
    static const uint8_t end[32];
    uint32_t i;
    if (bytes == 0) {
        return;
    }
    for (i = 0; i < bytes; i += 16384) {
        pnd_vr2_ta(list + i, bytes - i < 16384 ? bytes - i : 16384);
    }
    pnd_vr2_ta(end, 32);
}

static void frame_close(int to_texture) {
    static const uint8_t end[32];
    uint32_t n;
    const uint8_t* list;
    if (begun == ended) {
        frame_open();
    }
    nl_param_list(NL_LIST_OP, &n);
    frame_more(n);
    pnd_vr2_ta(end, 32);
    send_cached(volumes, nl_param_volumes(volumes, sizeof volumes));
    list = nl_param_list(NL_LIST_PT, &n);
    send_cached(list, n);
    list = nl_param_list(NL_LIST_TR, &n);
    send_cached(list, n);
    kept_take();                    /* before the core draws this one */
    nl_param_registers(VR2_REGS, VR2_VRAM32);
    pnd_vr2_render((int)((begun - 1) & 7), to_texture);
    ended_us = (uint32_t)mister_us();
    __atomic_store_n(&ended, begun, __ATOMIC_RELEASE);
}

/* the frame's last lists, at the rounding a front end has */
static void run_close(const void* d) {
    uint32_t bytes, mode = host_float_mode();
    const int noted = *(const int*)d;       /* the blur may want its picture, or that of the frame before its first */
    int k, n = 0;
    nl_param_profile();
    frame_close(0);
    if (noted) {
        __typeof__(shown[0])* s = &shown[begun & 1];
        s->frame = begun;
        s->n = marks_find(NL_LIST_TR, s->box, marks_find(NL_LIST_PT, s->box, 0));
    }
    for (k = 0; k < NL_LISTS; k++) {
        nl_param_list(k, &bytes);
        n += (int)(bytes / 32);
    }
    rd_gl1_stats.tris = n;
    host_float_mode_back(mode);
}

typedef struct {
    uint32_t us, least;
    int fight;                      /* one begins with this frame */
} LEVELS;

static void run_levels(const void* d) {
    const LEVELS* l = d;
    if (l->fight) {
        nl_param_levels_said("a fight begins");
    }
    nl_param_levels_work(l->us, l->least);
}

/* the core is done with every frame that has been sent whole, and a picture it drew is in its texture */
static void wait_core(void) {
    nl_late_wait();
    kept_take();
    if (ended != 0) {
        nap_until(ended);
        until_done(ended);
        dev_fence_wait(dv, ended);
    }
}

typedef struct {
    uint8_t* to;
    int width, height;
} KEEP;

/* the frame so far ends as a picture for a texture, at the game's rounding, as it is made in the middle of the game's frame */
static void run_keep(const void* d) {
    const KEEP* k = d;
    nl_param_profile();
    frame_close(1);
    kept.to = k->to, kept.width = k->width, kept.height = k->height;
    kept.frame = begun;
}

static int capture(uint8_t* to, int width, int height) {
    KEEP* k = nl_late_put(run_keep, sizeof *k);
    *k = (KEEP){ to, width, height };
    nl_late_go(NULL);
    closed++;
    return 1;
}

/* ---- the blur's board (blur.h) ---- */

typedef struct {
    int no, age;
} BOARD;

static void run_board(const void* d) {
    const BOARD* b = d;
    const uint8_t* at = nl_param_tex_at(b->no);
    const uint32_t frame = begun + (begun == ended);            /* this one's number, begun yet or not */
    RD_VTX v[BLUR_STRIPS][BLUR_STRIP];
    NL_HEAD head;
    int i, k;
    if (at == NULL || shown_taken != frame - 2 || shown_in != b->no) {
        return;                     /* no picture of two frames ago */
    }
    memset(&head, 0, sizeof head);
    head.list = NL_LIST_TR;
    head.w[0] = 4u << 29 | 2u << 24 | 8u | 2u;                  /* a polygon, textured, gouraud */
    head.w[1] = (uint32_t)RD_GEQUAL << 29 | 1u << 26 | 1u << 25 | 1u << 23;     /* no depth written, no culling */
    head.w[2] = (uint32_t)RD_SRC_ALPHA << 29 | (uint32_t)RD_INV_SRC_ALPHA << 26 | (uint32_t)RD_FOG_NONE << 22 | 1u << 20 | 3u << 15 |
                1u << 13 | 4u << 8 | (uint32_t)RD_MODULATE_ALPHA << 6 | 6u << 3 | 6u;       /* filtered; 512 by 512 */
    head.w[3] = 1u << 27 | 1u << 26 | (uint32_t)(at - nl_vram) >> 3;
    blur_board(v, b->age, 2);
    for (i = 0; i < BLUR_STRIPS; i++) {
        NL_TV* t = nl_param_room(&head, BLUR_STRIP);
        for (k = 0; t != NULL && k < BLUR_STRIP; k++) {
            const RD_VTX* p = &v[i][k];
            t[k] = (NL_TV){ k == BLUR_STRIP - 1 ? 0xF0000000u : 0xE0000000u, p->x, p->y, p->z, p->u / (2 * 512),
                            (p->v / 2 + (frame & 1) * SHOWN_PLACE) / 512, p->base, 0 };
        }
    }
}

static void board_put(int no, int age) {
    BOARD* b;
    nl_param_open_put();
    b = nl_late_put(run_board, sizeof *b);
    *b = (BOARD){ no, age };
    nl_late_go(NULL);
}

/* ---- the screen ---- */

/* The control block (the core's doc/CORE.md, section 6): the refreshes of the screen followed and what it shows (0x2008),
   the analog output's fields (0x2038), the OSD's options (0x2010) and those a program holds (0x68) */
#ifndef DOA2_VR2_DRY
static volatile uint32_t* control(void) {
    return dev_ptr(dv, PND_CTRL);
}
#else
static volatile uint32_t* control(void) {
    static uint32_t none[0x2040 / 4];
    return none;
}
#endif

#define HOLD_TAG 0x444C4F48u
#define OPT_ANALOG (1u << 6)        /* "VSync follows": analog video */

static int follows_own;             /* the OSD's option held by us: what it was, plus 1 */

/* doa2.cfg's screen: whose refreshes the game keeps to. analog (the default) is the core's own output, which runs at the
   board's rate; hdmi, HDMI's; osd, as the OSD has it. Another program's hold stays */
static void follow(void) {
    volatile uint32_t* c = control();
    const char* v = config_get("screen");
    uint32_t want = v != NULL && strcasecmp(v, "hdmi") == 0 ? 0 : OPT_ANALOG;
    if ((v != NULL && strcasecmp(v, "osd") == 0) || c[0x6C / 4] == HOLD_TAG || dev_core_version(dv) < 16) {
        return;
    }
    follows_own = (int)(c[0x2010 / 4] & OPT_ANALOG) + 1;
    c[0x68 / 4] = OPT_ANALOG << 16 | want;
    __sync_synchronize();
    c[0x6C / 4] = HOLD_TAG;
    __sync_synchronize();
}

static void follow_end(void) {
    if (follows_own != 0) {
        volatile uint32_t* c = control();
        c[0x68 / 4] = OPT_ANALOG << 16 | (uint32_t)(follows_own - 1);
        __sync_synchronize();
        usleep(20000);              /* the core asks for it, and its framework answers */
        c[0x6C / 4] = 0;
        __sync_synchronize();
        follows_own = 0;
    }
}

static double shown_rate[SCREEN_MODES], shown_khz[SCREEN_MODES];
static int mode_now = -1;           /* the analog output's, once it shows a frame */

/* the analog output's timing for the game's rate in each of its modes, of which none is chosen here. HDMI follows where
   MiSTer.ini's vsync_adjust says so */
static void scan_rates(void) {
    uint16_t e[5] = { 0, 0, 0, 0, 0 };
    double rate = mister_rate();
    int m;
    for (m = 0; m < SCREEN_MODES; m++) {
        e[m] = screen_timing(m, rate, &shown_rate[m], &shown_khz[m]);
    }
    if (!dev_scan(dv, e)) {
        host_log("vr2: this core keeps its own refresh rate");
    }
}

static int measuring;               /* the refreshes looked at so far; 0: from now on */

/* the rate the screen really has, over 600 refreshes by the ARM's clock, and the timing the core was given */
static void measure(uint64_t at) {
    static uint64_t from;
    static uint32_t first;
    volatile uint32_t* c = control();
    if (measuring == 0) {
        from = at, first = seen, measuring = 1;
    } else if (measuring == 1 && ((seen - first) & 0xFFFF) >= 600) {
        double rate = ((seen - first) & 0xFFFF) * 1e6 / (double)(at - from);
        int word = c[0x70 / 4] >> 16, taken = c[0x7C / 4] == 0x4E414353;
        measuring = 2;
        if (mode_now == SCREEN_480I) {
            host_detail("vr2: measured: %.4f fields a second, lines at %.4f kHz where a frame has 525; the core's word for 480i %04X%s", rate,
                     rate * 262.5 / 1e3, word, taken ? "" : ", not taken");
        } else {
            host_detail("vr2: measured: %.4f refreshes a second", rate);
        }
    }
}

void mister_gl_rate(void) {
    nl_late_wait();                 /* one thread at a time writes the control words */
    scan_rates();
    measuring = 0;
    if (mode_now >= 0) {
        host_log("vr2: the analog output now at %.4f a second (lines at %.3f kHz)", shown_rate[mode_now], shown_khz[mode_now]);
    }
}

/* the analog output's mode, looked at now and then: the OSD may change it */
static void screen_mode(void) {
    static const char* const names[SCREEN_MODES] = { "31 kHz, 480 lines", "15 kHz, 480 lines interlaced", "15 kHz, 240 lines" };
    volatile uint32_t* c = control();
    uint32_t w = c[0x2038 / 4], o = c[0x2010 / 4];
    int m = w >> 16 & 1 ? SCREEN_480I : (o >> 1 & 3) == 2 ? SCREEN_240P : SCREEN_480P;
    int analog = !(c[0x2008 / 4] >> 16 & 1);
    static int told = -1;
    if (m * 2 + analog != told) {
        char text[100];
        told = m * 2 + analog;
        mode_now = m;
        snprintf(text, sizeof text, "%s at %.4f a second (lines at %.3f kHz)", names[m], shown_rate[m], shown_khz[m]);
        host_log("vr2: the analog output: %s; the game keeps to %s", text, analog ? "it" : "HDMI");
        prof_note("analog output", text);
        prof_note("the game keeps to", analog ? "the analog output" : "HDMI");
    }
}

/* the core's version and clock, for the log and the profile */
static void core_words(void) {
    char text[80], clock[24] = "";
#ifndef DOA2_VR2_DRY
    volatile uint32_t* c = dev_ptr(dv, PND_CTRL);
    if (c[0x8C / 4] == 0x4B4C4343u && (c[0x88 / 4] & 0xFFFFFu) != 0) {
        core_mhz = (c[0x88 / 4] & 0xFFFFFu) * 50.0 / 65536.0;
        snprintf(clock, sizeof clock, ", %.1f MHz", core_mhz);
    }
    snprintf(text, sizeof text, "SPEC VR2 %u.%u.%u, level %u%s", (unsigned)(c[0x5C / 4] & 0xFFFF), (unsigned)(c[0x58 / 4] >> 16),
             (unsigned)(c[0x58 / 4] & 0xFFFF), (unsigned)dev_vr2_level(dv), clock);
#else
    snprintf(text, sizeof text, "none (a dry run)%s", clock);
#endif
    host_log("vr2: the core: %s", text);
    prof_note("core", text);
}

/* before the game's memory is taken: the chip's, at the console's addresses */
int mister_gl_map(void) {
    return vr2_map();
}

int mister_gl_init(void) {
    setenv("PND_VR2", "1", 1);
    if (!pnd_vr2_on()) {            /* without the core the kit ends the program, with a line for the player */
        return 0;
    }
    opened = 1;
    dv = pnd_vr2_dev();
    nl_send = NL_SEND_CORE;
    nl_vram = VR2_VRAM64;
    nl_vram_wait = wait_core, nl_vram_wrote = wrote;
    nl_send_open = frame_open, nl_send_more = frame_more, nl_send_capture = capture;
    dev_in_order(dv, 1);            /* each frame shown, in order */
    scan_rates();
    follow();
    core_words();
    back_init();
    return 1;
}

/* ---- the front end's own pictures (nl_param_picture), a page's or up to four small ones in the same memory ---- */

#define OVERS 4                         /* one drawn, three frames on their way */
#define OVER_ROOM (NL_OWN / OVERS)
static struct {
    int on, no, width, height, x, y;
    uint32_t since[OVERS];              /* the frame before which each was last written */
} over;

void mister_gl_over(const uint16_t* argb4444, int width, int height, int x, int y) {
    over.on = 0;
    if (!opened || argb4444 == NULL || width < 8 || width > 1024 || height < 8 || height > 1024 || width & (width - 1) ||
        height & (height - 1) || (uint32_t)(width * height) * 2 > OVER_ROOM) {
        return;
    }
    over.no = (over.no + 1) % OVERS;
    if (over.since[over.no] + OVERS > __atomic_load_n(&ended, __ATOMIC_ACQUIRE)) {
        wait_core();                    /* changed oftener than frames go by */
    }
    over.since[over.no] = closed;
    memcpy(nl_vram + NL_VRAM - NL_OWN + (uint32_t)over.no * OVER_ROOM, argb4444, (size_t)(width * height) * 2);
    wrote();
    over.on = 1, over.width = width, over.height = height, over.x = x, over.y = y;
}

typedef struct {
    int no, width, height, x, y;
} OVER;

static void run_over(const void* d) {
    const OVER* o = d;
    nl_param_picture(NL_LIST_TR, (uint32_t)o->no * OVER_ROOM, o->width, o->height, o->x, o->y, o->width, o->height);
}

static int field_shown(void);

static void over_draw(void) {
    if (over.on) {
        OVER* o;
        over.since[over.no] = closed + 1;
        nl_param_open_put();
        o = nl_late_put(run_over, sizeof *o);
        *o = (OVER){ over.no, over.width, over.height, over.x, over.y };
        nl_late_go(NULL);
    }
}

/* between two of the game's frames, when its lists are empty; the small picture goes */
void mister_gl_page(const uint32_t* rgb) {
    static uint16_t line[RD_WIDTH] __attribute__((aligned(64)));
    int x, y, discard = rd_discard;
    if (!opened) {
        return;
    }
    nl_param_init();
    wait_core();
    over.on = 0;
    for (y = 0; y < RD_HEIGHT; y++) {
        for (x = 0; x < RD_WIDTH; x++) {
            uint32_t c = rgb[y * RD_WIDTH + x];
            line[x] = (uint16_t)((c >> 8 & 0xF800) | (c >> 5 & 0x7E0) | (c >> 3 & 0x1F));
        }
        memcpy(nl_vram + NL_VRAM - NL_OWN + (uint32_t)y * 2048, line, sizeof line);
    }
    wrote();
    rd_discard = 0;
    rd_begin_frame();
    nl_param_begin_put();
    nl_param_open_put();
    nl_late_wait();
    nl_param_picture(NL_LIST_OP, 0, 1024, 512, 0, 0, RD_WIDTH, RD_HEIGHT);
    mister_gl_draw();
    mister_gl_swap();
    nl_param_begin_put();
    for (x = 0; x < OVERS; x++) {
        over.since[x] = closed;
    }
    rd_discard = discard;
}

static uint32_t kept_at;                /* the last frame of the blur, */
static int kept_in;                     /* and the texture its pictures go into */

void mister_gl_draw(void) {
    static unsigned n;
    static int every = -1;
    uint32_t done, cycles;
    int *noted, blurred = blur_kept();
    over_draw();
    nl_param_regs_put();
    noted = nl_late_put(run_close, sizeof *noted);
    *noted = blur_style() == BLUR_CLEAR && !field_shown();
    if (blurred != 0) {
        kept_at = closed + 1, kept_in = blurred;
        nl_late_back();             /* the game goes on while a long one is drawn, as after a way back */
    }
    blur_draw = field_shown() ? NULL : board_put;       /* a field has half the picture's lines */
    nl_late_go(NULL);
    closed++;
    nl_late_frame();
    dev_status(dv, &done, &cycles);
    prof_us(PZ_CORE_DRAW, core_mhz > 0 ? cycles / core_mhz : 0);
    if (every < 0) {
        every = getenv("PND_STATS") != NULL ? atoi(getenv("PND_STATS")) : 0;
    }
    if (every > 0 && ++n % (unsigned)every == 0) {
        pnd_vr2_stats((unsigned long)every);
    }
}

/* PND_VR2_SHOW: whether an interlaced screen gets fields, each on its own lines */
static int field_shown(void) {
    const char* v = getenv("PND_VR2_SHOW");
    return (v == NULL || strcmp(v, "auto") == 0 || strcmp(v, "field") == 0) && !(control()[0x2008 / 4] >> 16 & 1);
}

/* the frames sent that the screen has not taken yet; -1: not known */
static int frames_behind(void) {
    volatile uint32_t* c = control();
    uint32_t fb = c[0x200C / 4] & ~0x1003u, done = dev_fence_read(dv), k;
    for (k = closed; k + 4 > closed && k > 0; k--) {
        /* a framebuffer comes round every third frame: the one of a frame not done yet shows the frame three before */
        if (fb == pnd_fb(k % 3) && (int32_t)(done - k) >= 0) {
            return (int)(closed - k);
        }
    }
    return -1;
}

static SCREEN_QUEUE queue;
extern uint8_t fight_stat;              /* the game's */

/* a load, or a new part of the fight (its start, its end, the replay); or a cut: the view's place jumps, by more than a
   man's half height and far more than in the frame before */
static int calm_moment(void) {
    extern float cam_x, cam_y, cam_z;       /* the game's */
    static uint8_t part;
    static uint64_t loads;
    static float x, y, z, step;
    float dx = cam_x - x, dy = cam_y - y, dz = cam_z - z, d = dx * dx + dy * dy + dz * dz;
    int cut = d > 1.0f && d > 16 * step, calm = fight_stat != part || host_load_us != loads;
    part = fight_stat;
    loads = host_load_us;
    x = cam_x, y = cam_y, z = cam_z, step = d;
    return calm ? VIEW_CALM : cut ? VIEW_CUT : VIEW_GOES_ON;
}

/* The textures' smaller levels, in the time until the refresh where there is some. In a frame that has none they get a
   little all the same: a scene whose frames take longer than a refresh would never get them, and stay slow. Before a
   fight's first frame it is more, so that few are left then */
#define LEVELS_LEAST 300                /* us */
#define LEVELS_BEFORE 2000
#define LEVELS_MOST 2000
#define LEVELS_MOST_BEFORE 6000
static void levels_put(double room) {
    enum { START = 0, PLAY = 1, LOAD = 5 };     /* the game's FS_ */
    static int last = LOAD;
    int before = fight_stat == START || fight_stat >= LOAD;
    double most = before ? LEVELS_MOST_BEFORE : LEVELS_MOST;
    LEVELS* l;
#ifdef DOA2_VR2_DRY                     /* they come by the clock, and two dry runs are to send the same: only if asked for */
    if (getenv("DOA2_LEVELS") == NULL) {
        return;
    }
#endif
    l = nl_late_put(run_levels, sizeof *l);
    l->least = before ? LEVELS_BEFORE : LEVELS_LEAST;
    room = room < most ? room : most;
    l->us = room > l->least ? (uint32_t)room : l->least;
    l->fight = last == START && fight_stat == PLAY;
    last = fight_stat;
    nl_late_go(NULL);
}

static uint32_t begun_at[8];            /* the refresh a frame was begun after, by its number */
static uint64_t blank_at;               /* the last refresh waited for */
static int leaving;                     /* the next frame is not to be drawn */

int mister_gl_leave(void) {
    int is = leaving;
    leaving = 0;
    return is;
}

void mister_gl_left(void) {
    seen = dev_screen_wait(dv, seen, 1);
    blank_at = mister_us();
    begun_at[(closed + 1) & 7] = seen;
}

/* for the profile: the frames that wait, and how old the picture on the screen is, from its frame's begin */
static void queue_measured(int behind) {
    uint32_t on = closed - (uint32_t)behind;
    PROF_COUNT(PC_BEHIND, behind);
    prof_us(PZ_DELAY, (seen - begun_at[on & 7]) * 1e6 / mister_rate());
}

/* the next refresh of the screen, or at once where the frame took longer than one */
static void swap(void) {
    static unsigned n;
    static uint32_t sent;
    static int push, off = -1;
    uint64_t from = mister_us();
    double ms;
    uint32_t now, done, cycles;
    int waited, behind, act;
    pnd_vr2_tick();
    ms = pnd_vr2_core_ms();
    prof_us(PZ_CORE, ms > 0 ? ms * 1000.0 : 0);
    if (off < 0) {
        /* doa2.cfg's catch_up: leave, mister_screen.h's patient of three seconds, or hold, the rule without it (1).
           DOA2_QUEUE=N before it: that patient; 0: no refresh is ever given up */
        const char *e = getenv("DOA2_QUEUE"), *v = config_get("catch_up");
        int n = e != NULL ? atoi(e) : v != NULL && strcasecmp(v, "hold") == 0 ? 1 : 180;
        off = n == 0;
        queue.patient = n > 1 ? n : 0;
    }
    if (++n % 60 == 0) {
        screen_mode();
    }
    if (n % 300 == 0) {
        pnd_vr2_watch();
    }
    if (__atomic_exchange_n(&came_back, 0, __ATOMIC_ACQUIRE)) {
        dev_display(dv, &seen);
        measuring = 0, blank_at = 0, sent = closed;
    }
    if (push) {
        push = 0;
        return;
    }
    if (nl_mip_on()) {
        levels_put(blank_at != 0 ? 1e6 / mister_rate() - (double)(from - blank_at) - 1500 : 0);
    }
    waited = dev_display(dv, &now) && now == seen;
    dev_status(dv, &done, &cycles);
    seen = dev_screen_wait(dv, seen, 1);
    ms = 99;
    if (blank_at != 0 && core_mhz > 0 && __atomic_load_n(&ended, __ATOMIC_ACQUIRE) == closed) {
        ms = (double)(int32_t)(ended_us - (uint32_t)blank_at) / 1e3 + cycles / core_mhz / 1e3;
    }
    blank_at = waited ? mister_us() : 0;
    if (blank_at != 0 && n > 120) {
        measure(blank_at);
    }
    pnd_vr2_vblank_take();
    behind = sent != closed ? frames_behind() : -1;
    if (behind < 0 && sent != closed && closed > 4) {
        queue_measured(4);              /* or more: none of the last four is on the screen */
        queue.behind[4] += off || !queue.patient;
        behind = queue.patient ? 4 : -1;
    } else if (behind >= 0) {
        queue_measured(behind);
    }
    sent = closed;
    if (!off && behind >= 0) {
        act = screen_queue(&queue, behind, waited, (int32_t)(dev_fence_read(dv) - (behind > 1 ? closed - (uint32_t)behind + 1 : closed)) >= 0,
                           ms, mode_now == SCREEN_480I && field_shown(), calm_moment());
        PROF_COUNT(PC_HELD, act == SCREEN_WAIT);
        switch (act) {
        case SCREEN_WAIT:
            seen = dev_screen_wait(dv, seen, 1);
            blank_at = mister_us();
            break;
        case SCREEN_PUSH:
            push = 1;
            break;
        case SCREEN_LEAVE:
            leaving = 1;
            break;
        }
    }
    begun_at[(closed + 1) & 7] = seen;
}

void mister_gl_swap(void) {
    swap();
    if (kept_at != 0 && closed - kept_at < 2) {
        *(int*)nl_late_put(run_shown, sizeof(int)) = kept_in;
        nl_late_go(NULL);
    }
}

int mister_gl_vsynced(void) {
    return opened;
}

int mister_gl_ordered(void) {
    return 0;
}

void mister_gl_exit(void) {
    if (opened) {
        static const uint16_t own[5];
        wait_core();
        nl_late_said();
        nl_late_end();
        dev_in_order(dv, 0);
        dev_scan(dv, own);
        follow_end();
        host_detail("vr2: frames with 0, 1, 2, 3 and more waiting for the screen: %u, %u, %u, %u, %u; %u refreshes given to it, %u "
                 "left out, %u pictures left out", queue.behind[0], queue.behind[1], queue.behind[2], queue.behind[3], queue.behind[4],
                 queue.drained, queue.pushed, queue.left);
        nl_param_levels_said("the end");
        if (kept.n != 0) {
            host_detail("vr2: %u pictures kept as textures: the core's drawing waited for %.1f ms each, the copy %.1f ms", kept.n,
                     (double)kept.waited / kept.n / 1e3, (double)kept.copied / kept.n / 1e3);
        }
        if (nap.naps != 0) {
            host_detail("vr2: %u sleeps until the core is nearly done, %.1f ms each; the frame ended in %u of them", nap.naps,
                     (double)nap.slept / nap.naps / 1e3, nap.late);
        }
        opened = 0;
    }
}
