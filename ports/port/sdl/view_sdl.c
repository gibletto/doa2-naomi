/*
 * view_sdl.c  The window and what draws the game's picture in it: SDL_GPU (rd_gpu, Vulkan or Direct3D 12), OpenGL's fixed
 * function (rd_gl1) where that can't start, and the CPU (rd_soft), which every test run draws with unless told; the
 * borders round the picture, the menus' layer over it, and full screen
 *
 * doa2.cfg: renderer (gpu, gl, soft), resolution (auto, 1 to 12), aa (1 to 4), sprites (arcade, sharp, pixel, smooth),
 * hud (sharp, smooth, arcade), scale (integer, fit, stretch), pillars (on, off), window (WxH), fullscreen (off, desktop,
 * exclusive), fullscreen_kind, refresh (auto, 60)
 * DOA2_RENDERER, DOA2_RESOLUTION, DOA2_WINDOW: the same for a test run, in place of doa2.cfg's
 * DOA2_DISPLAY=n: the window on the nth display
 * DOA2_BACK=1: the window minimised, for a test beside someone at work; 2: shown, but never the active one
 */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef _WIN32
#include <signal.h>
#endif

#include "config.h"
#include "diag.h"
#include "front_art.h"
#include "gl_sdl.h"
#include "menu_font.h"
#include "menu_sdl.h"
#include "naomi_host.h"
#ifdef DOA2_NETPLAY
#include "net_opts.h"
#include "net_play.h"
#include "net_stats.h"
#endif
#include "prof.h"
#include "rd.h"
#include "rd_gl1.h"
#include "rd_gpu.h"
#include "view_sdl.h"

void rd_end_frame(uint32_t* frame, int pitch);

enum { SCALE_FIT, SCALE_INTEGER, SCALE_STRETCH };

static const char* const scales[] = { "fit", "integer", "stretch", NULL };
static const char* const sprite_names[] = { "arcade", "sharp", "pixel", "smooth", NULL };
static const char* const hud_names[] = { "sharp", "smooth", "arcade", NULL };
static const char* const renderers[] = { "soft", "gl", "gpu", NULL };

static SDL_Window* window;
static const char* window_title;
static SDL_Rect placed;                 /* the window's place and size when it is neither full screen nor maximized */
static SDL_Renderer* renderer;
static SDL_GPUDevice* gpu;
static int gl, unseen, keep;
static SDL_Texture *screen, *shown;     /* rd_soft's picture, or a page; what is to be shown */
static SDL_Texture* layer;              /* a menu over the picture: 640 by 480, see-through */
static SDL_Texture* wrap;               /* rd_gpu's picture, as SDL's texture */
static SDL_GPUTexture* wrapped;
static int wrapped_w, wrapped_h;
static uint32_t picture[RD_WIDTH * RD_HEIGHT];
static int picture_read;                /* picture holds the frame last drawn */
static int scaling = SCALE_INTEGER, aa = 1, sprites = RD_SPRITES_SHARP, hud = RD_HUD_ARCADE;
static float resolution;                /* 0: auto */
static char shot_name[1100];

static const char* setting(const char* key, const char* env) {
    const char* v = getenv(env);
    return v != NULL && v[0] != '\0' ? v : config_get(key);
}

static int named(const char* v, const char* const* names, int other) {
    int i;
    for (i = 0; v != NULL && names[i] != NULL; i++) {
        if (strcmp(v, names[i]) == 0) {
            return i;
        }
    }
    return other;
}

SDL_Window* view_window(void) {
    return window;
}

SDL_Renderer* view_renderer(void) {
    return renderer;
}

SDL_GPUDevice* view_gpu(void) {
    return gpu;
}

const char* view_api(void) {
    const char* name = gpu != NULL ? SDL_GetGPUDeviceDriver(gpu) : gl ? "opengl" : NULL;
    return name != NULL ? name : "";
}

static void set_scaling(void);

/* the picture's settings, from doa2.cfg */
void view_settings(void) {
    const char *r = setting("resolution", "DOA2_RESOLUTION"), *a = config_get("aa");
    resolution = r != NULL && atof(r) >= 1 ? (float)atof(r) : unseen ? 1 : 0;
    aa = a != NULL && atoi(a) > 1 ? atoi(a) > 4 ? 4 : atoi(a) : 1;
    sprites = named(config_get("sprites"), sprite_names, RD_SPRITES_SHARP);
    hud = named(config_get("hud"), hud_names, RD_HUD_ARCADE);
    scaling = named(config_get("scale"), scales, SCALE_INTEGER);
    if (renderer != NULL) {
        set_scaling();
    }
}

static void set_scaling(void) {
    static const SDL_RendererLogicalPresentation mode[] = { SDL_LOGICAL_PRESENTATION_LETTERBOX,
                                                           SDL_LOGICAL_PRESENTATION_INTEGER_SCALE,
                                                           SDL_LOGICAL_PRESENTATION_STRETCH };
    int w = 0, h = 0;
    SDL_GetRenderOutputSize(renderer, &w, &h);
    SDL_SetRenderLogicalPresentation(renderer, RD_WIDTH, RD_HEIGHT,
                                     mode[scaling == SCALE_INTEGER && (w < RD_WIDTH || h < RD_HEIGHT) ? SCALE_FIT : scaling]);
}

int scale_mode(void) {
    return scaling;
}

/* F10 and F1's SCALE */
void scale_set(int mode) {
    scaling = mode;
    set_scaling();
    if (keep) {
        config_set("scale", scales[scaling]);
    }
}

/* the picture's size in the window, in pixels */
static void view_size(int* w, int* h) {
    SDL_FRect r;
    *w = *h = 0;
    if (renderer != NULL && SDL_GetRenderLogicalPresentationRect(renderer, &r) && r.w >= 1 && r.h >= 1) {
        *w = (int)(r.w + 0.5f), *h = (int)(r.h + 0.5f);
    }
}

/* the OpenGL renderer's: resolution times 640 by 480, or (auto) enough for h; no aa */
static void gl_size(int h, int* fw, int* fh) {
    float k = resolution > 0 ? resolution : h <= 0 ? 1 : (float)((h + RD_HEIGHT - 1) / RD_HEIGHT);
    k = k < 1 ? 1 : k > RD_GPU_MAX_SCALE ? RD_GPU_MAX_SCALE : k;
    *fh = 3 * (int)(RD_HEIGHT * k / 3 + 0.5f), *fw = *fh / 3 * 4;
}

void view_drawn(int* fw, int* fh) {
    int w, h;
    view_size(&w, &h);
    if (gl) {
        gl_size(h, fw, fh);
    } else {
        rd_gpu_view_size(resolution, aa, h, fw, fh);
    }
}

/* SDL_GPU, Vulkan first: Direct3D 12 makes each new texture and buffer on its own, and can stall a frame. A run with no
   window needs none here */
static int open_gpu(void) {
    static const char* const drivers[] = { "vulkan", NULL };
    const char* only = getenv("DOA2_GPUDRIVER");
    int i;
    for (i = 0; i < 2 && gpu == NULL; i++) {
        gpu = SDL_CreateGPUDevice(RD_GPU_SHADER_FORMATS | SDL_GPU_SHADERFORMAT_DXIL | SDL_GPU_SHADERFORMAT_MSL,
                                  getenv("DOA2_GPUDEBUG") != NULL, only != NULL ? only : drivers[i]);
        if (gpu == NULL) {
            continue;
        }
        if (rd_gpu_init(gpu) && (unseen || (renderer = SDL_CreateGPURenderer(gpu, window)) != NULL)) {
            host_log("renderer: gpu (%s)", SDL_GetGPUDeviceDriver(gpu));
            return 1;
        }
        rd_gpu_quit();
        SDL_DestroyGPUDevice(gpu);
        gpu = NULL;
    }
    host_log("renderer: no gpu (%s)", SDL_GetError());
    return 0;
}

static int open_gl(void) {
    renderer = gl_open(window);
    gl = renderer != NULL;
    if (gl) {
        host_log("renderer: gl (%s)", gl_name());
    } else {
        host_log("renderer: no gl (%s)", SDL_GetError());
    }
    return gl;
}

static int make_window(const char* title) {
    const char* size = setting("window", "DOA2_WINDOW");
    /* hidden till its renderer is there: a Vulkan driver divides by 0 for a window that starts minimised */
    SDL_WindowFlags flags = SDL_WINDOW_HIDDEN | (unseen ? 0 : SDL_WINDOW_RESIZABLE);
    SDL_Rect r;
    int w = 0, h = 0, k = 2;
    if (getenv("DOA2_BACK") != NULL && !unseen) {
        SDL_SetHint(SDL_HINT_WINDOW_ACTIVATE_WHEN_SHOWN, "0");
        flags |= SDL_WINDOW_NOT_FOCUSABLE;
    }
    if (size == NULL || sscanf(size, "%dx%d", &w, &h) != 2) {
        /* the largest whole multiple in nine tenths of the desktop */
        if (SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &r)) {
            k = SDL_min(r.w * 9 / 10 / RD_WIDTH, r.h * 9 / 10 / RD_HEIGHT);
            k = k < 1 ? 1 : k;
        }
        w = RD_WIDTH * k, h = RD_HEIGHT * k;
    }
    window = SDL_CreateWindow(title, SDL_max(w, RD_WIDTH / 2), SDL_max(h, RD_HEIGHT / 2), flags);
    if (window != NULL && getenv("DOA2_DISPLAY") != NULL) {
        int n = 0, i = atoi(getenv("DOA2_DISPLAY")) - 1;
        SDL_DisplayID* all = SDL_GetDisplays(&n);
        if (all != NULL && i >= 0 && i < n) {
            SDL_SetWindowPosition(window, (int)SDL_WINDOWPOS_CENTERED_DISPLAY(all[i]), (int)SDL_WINDOWPOS_CENTERED_DISPLAY(all[i]));
        }
        SDL_free(all);
    }
    if (window != NULL && !unseen) {
        SDL_SetWindowMinimumSize(window, RD_WIDTH / 2, RD_HEIGHT / 2);
    }
    return window != NULL;
}

/* want: RENDERER_GPU tries SDL_GPU, then OpenGL; RENDERER_GL OpenGL; and where those fail, or RENDERER_SOFT, rd_soft
   draws, shown by SDL's own renderer. only: want or none */
static int make_renderer(const char* title, int want, int only) {
    if (only) {
        if (want == RENDERER_GPU ? !open_gpu() : want == RENDERER_GL && !open_gl()) {
            return 0;
        }
        if (want == RENDERER_SOFT) {
            host_log("renderer: soft (as asked)");
        }
    } else if (!(want == RENDERER_GPU && open_gpu()) &&
        !(want != RENDERER_SOFT && (window != NULL || make_window(title)) && open_gl())) {
        host_log("renderer: soft%s", want == RENDERER_SOFT ? " (as asked)" : "");
    }
    if (unseen) {
        return 1;
    }
    if (renderer == NULL && (renderer = SDL_CreateRenderer(window, NULL)) == NULL) {
        return 0;
    }
    screen = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, RD_WIDTH, RD_HEIGHT);
    layer = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, RD_WIDTH, RD_HEIGHT);
    if (screen == NULL || layer == NULL) {
        return 0;
    }
    SDL_SetTextureScaleMode(screen, SDL_SCALEMODE_NEAREST);
    SDL_SetTextureBlendMode(layer, SDL_BLENDMODE_BLEND);
    SDL_SetTextureScaleMode(layer, SDL_SCALEMODE_NEAREST);
    return 1;
}

static SDL_Texture *border_tex, *times_tex, *profile_tex, *stats_tex;
static SDL_Texture** const own[] = { &screen, &layer, &wrap, &border_tex, &times_tex, &profile_tex, &stats_tex };
enum { OWN = sizeof own / sizeof own[0] };

/* a window with its renderer, put aside while the next is tried */
typedef struct {
    SDL_Window* window;
    SDL_Renderer* renderer;
    SDL_GPUDevice* gpu;
    SDL_Texture *own[OWN], *shown;
    int gl;
} OPEN;

static void put_aside(OPEN* o) {
    int i;
    o->window = window, o->renderer = renderer, o->gpu = gpu, o->shown = shown, o->gl = gl;
    window = NULL, renderer = NULL, gpu = NULL, shown = NULL, gl = 0;
    for (i = 0; i < OWN; i++) {
        o->own[i] = *own[i];
        *own[i] = NULL;
    }
}

static void take_back(const OPEN* o) {
    int i;
    window = o->window, renderer = o->renderer, gpu = o->gpu, shown = o->shown, gl = o->gl;
    for (i = 0; i < OWN; i++) {
        *own[i] = o->own[i];
    }
}

static void close_renderer(void) {
    int i;
    for (i = 0; i < OWN; i++) {
        if (*own[i] != NULL) {
            SDL_DestroyTexture(*own[i]);
            *own[i] = NULL;
        }
    }
    shown = NULL;
    if (gl) {
        gl_close(renderer);
        gl = 0;
    }
    if (renderer != NULL) {
        SDL_DestroyRenderer(renderer);
        renderer = NULL;
    }
    if (gpu != NULL) {
        rd_gpu_quit();
        SDL_DestroyGPUDevice(gpu);
        gpu = NULL;
    }
}

int renderer_gpu(void) {
    return gpu != NULL;
}

int renderer_kind(void) {
    return gpu != NULL ? RENDERER_GPU : gl ? RENDERER_GL : RENDERER_SOFT;
}

static void read_picture(void) {
    if (!picture_read && gpu != NULL) {
        rd_gpu_read(picture);
    } else if (!picture_read && gl) {
        gl_read(renderer, picture);
    }
    picture_read = 1;
}

static void window_placed(void) {
    if (window != NULL && !(SDL_GetWindowFlags(window) & (SDL_WINDOW_FULLSCREEN | SDL_WINDOW_MAXIMIZED | SDL_WINDOW_MINIMIZED))) {
        SDL_GetWindowPosition(window, &placed.x, &placed.y);
        SDL_GetWindowSize(window, &placed.w, &placed.h);
    }
}

/* Another renderer, in a window of its own in the old one's place: a window that OpenGL or a swapchain has had is refused
   to the next ("Access is denied"). The old one goes only once the new one works; if it doesn't, all stays as it was.
   The frame shown stays, at 640 by 480, till the next is drawn */
int renderer_set(int want) {
    OPEN was, now;
    SDL_WindowFlags flags = SDL_GetWindowFlags(window);
    const SDL_DisplayMode* mode = SDL_GetWindowFullscreenMode(window);
    SDL_DisplayMode full;
    if (want == renderer_kind()) {
        return want;
    }
    if (mode != NULL) {
        full = *mode;
    }
    window_placed();
    read_picture();
    put_aside(&was);
    if (!make_window(window_title) || !make_renderer(window_title, want, 1)) {
        host_log("renderer: %s not started (%s)", renderers[want], SDL_GetError());
        close_renderer();
        if (window != NULL) {
            SDL_DestroyWindow(window);
        }
        take_back(&was);
        return renderer_kind();
    }
    if (placed.w > 0) {
        SDL_SetWindowSize(window, placed.w, placed.h);
        SDL_SetWindowPosition(window, placed.x, placed.y);
    }
    if (flags & SDL_WINDOW_FULLSCREEN) {
        SDL_SetWindowFullscreenMode(window, mode != NULL ? &full : NULL);
        SDL_SetWindowFullscreen(window, true);
    } else if (flags & SDL_WINDOW_MAXIMIZED) {
        SDL_MaximizeWindow(window);
    }
    put_aside(&now);
    take_back(&was);
    if (mode != NULL) {
        SDL_SetWindowFullscreen(window, false);     /* one exclusive window at a time */
    }
    close_renderer();
    take_back(&now);
    SDL_ShowWindow(window);
    SDL_DestroyWindow(was.window);
    if (getenv("DOA2_BACK") == NULL) {
        SDL_RaiseWindow(window);
    }
    SDL_SyncWindow(window);
    SDL_UpdateTexture(screen, NULL, picture, RD_WIDTH * 4);
    shown = screen;
    pace_renderer();
    set_scaling();
    return renderer_kind();
}

/* full screen: FULL_DESKTOP a window over the whole display at the desktop's mode, FULL_EXCLUSIVE a display mode of
   its own (SDL3's; SDL restores the desktop's when the window goes, loses the focus or is minimized); full_kind is
   the one Alt+Enter goes to */
static int full_kind = FULL_DESKTOP;

static int full_named(const char* v) {
    return v == NULL                                                       ? -1
           : strcmp(v, "off") == 0 || strcmp(v, "no") == 0                 ? FULL_OFF
           : strcmp(v, "desktop") == 0 || strcmp(v, "yes") == 0 || strcmp(v, "on") == 0           ? FULL_DESKTOP
           : strcmp(v, "exclusive") == 0                                   ? FULL_EXCLUSIVE
                                                                           : -1;
}

int fullscreen_kind(void) {
    return !(SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) ? FULL_OFF
           : SDL_GetWindowFullscreenMode(window) != NULL ? FULL_EXCLUSIVE
                                                         : FULL_DESKTOP;
}

/* the exclusive mode: the desktop's size, at the most refreshes a frame of the game's 59.94 Hz that a whole number
   divides (240 or 120 Hz, nearest a multiple: 59.94 before 60), or at 60 alone with doa2.cfg's refresh = 60; the
   desktop's own mode when none is */
static int exclusive_mode(SDL_DisplayMode* out) {
    SDL_DisplayID d = SDL_GetDisplayForWindow(window);
    const SDL_DisplayMode* desk = SDL_GetDesktopDisplayMode(d);
    const char* r = config_get("refresh");
    int only60 = r != NULL && strcmp(r, "60") == 0, n = 0, i, best_k = 0;
    float best_off = 1;
    SDL_DisplayMode** modes;
    if (desk == NULL) {
        return 0;
    }
    *out = *desk;
    modes = SDL_GetFullscreenDisplayModes(d, &n);
    for (i = 0; modes != NULL && i < n; i++) {
        const SDL_DisplayMode* m = modes[i];
        float k = m->refresh_rate / (float)(27000000.0 / (858.0 * 525.0));
        int whole = (int)(k + 0.5f);
        float off = fabsf(k - (float)whole) / (float)(whole > 0 ? whole : 1);
        if (m->w != desk->w || m->h != desk->h || whole < 1 || off > 0.005f || (only60 && whole != 1)) {
            continue;
        }
        if (whole > best_k || (whole == best_k && off < best_off)) {
            *out = *m, best_k = whole, best_off = off;
        }
    }
    SDL_free(modes);
    return 1;
}

static const char* const full_names[] = { "off", "desktop", "exclusive" };

/* kind (FULL_OFF, _DESKTOP or _EXCLUSIVE), kept in doa2.cfg unless a test run's: fullscreen the state, and
   fullscreen_kind the kind last asked for, which Alt+Enter goes to from a window, at the next start too */
void fullscreen_set(int kind) {
    int asked = kind;
    SDL_DisplayMode m;
    if (kind == FULL_EXCLUSIVE && strcmp(SDL_GetCurrentVideoDriver(), "wayland") == 0) {
        host_log("fullscreen: Wayland has no exclusive mode; the desktop's");
        kind = FULL_DESKTOP;
    }
    if (kind == FULL_EXCLUSIVE && exclusive_mode(&m)) {
        if (!SDL_SetWindowFullscreenMode(window, &m)) {
            host_log("fullscreen: no exclusive mode (%s); the desktop's", SDL_GetError());
            kind = FULL_DESKTOP;
        } else {
            host_log("fullscreen: exclusive, %d by %d at %.2f Hz", m.w, m.h, m.refresh_rate);
        }
    }
    if (kind != FULL_EXCLUSIVE) {
        SDL_SetWindowFullscreenMode(window, NULL);
    }
    SDL_SetWindowFullscreen(window, kind != FULL_OFF);
    full_kind = asked != FULL_OFF ? asked : full_kind;
    pace_judge();
    if (keep) {
        const char* was = config_get("fullscreen_kind");
        config_set("fullscreen", full_names[asked]);     /* as asked: exclusive again where it can be */
        if (asked != FULL_OFF && (was == NULL || strcmp(was, full_names[asked]) != 0)) {
            config_set("fullscreen_kind", full_names[asked]);
        }
    }
}

/* the desktop's mode back however the game ends: at exit, and (where the system doesn't, as X11) on a crash */
static void full_restore(void) {
    if (window != NULL && SDL_WasInit(SDL_INIT_VIDEO) && (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN)) {
        SDL_SetWindowFullscreen(window, 0);
    }
}

int view_open(const char* title, int hidden) {
    const char *r = setting("renderer", "DOA2_RENDERER"), *back = getenv("DOA2_BACK");
    const char* full = getenv("DOA2_FULLSCREEN");
    int want, kind;
    unseen = hidden;
    window_title = title;
    /* a test run's window isn't the player's: nothing of it is kept */
    keep = !hidden && !config_test_run();
    want = hidden && getenv("DOA2_RENDERER") == NULL ? RENDERER_SOFT : named(r, renderers, RENDERER_GPU);
    view_settings();
    if ((!hidden || want == RENDERER_GL) && !make_window(title)) {
        return 0;
    }
    if (!make_renderer(title, want, 0)) {
        return 0;
    }
    if (hidden) {
        return 1;
    }
    if (full == NULL && keep) {
        /* Steam's Game Mode scales a window up to the screen: full screen unless doa2.cfg says */
        full = config_get("fullscreen") != NULL ? config_get("fullscreen")
               : getenv("GAMESCOPE_WAYLAND_DISPLAY") != NULL ? "desktop" : NULL;
    }
    kind = full_named(full) < 0 ? FULL_OFF : full_named(full);
    if (full_named(config_get("fullscreen_kind")) > FULL_OFF) {
        full_kind = full_named(config_get("fullscreen_kind"));
    }
    if (kind != FULL_OFF) {
        fullscreen_set(kind);       /* before it shows, so a window doesn't show first */
    }
    if (back != NULL && atoi(back) != 2) {
        SDL_MinimizeWindow(window);
    }
    SDL_ShowWindow(window);
    SDL_SyncWindow(window);
    atexit(full_restore);
    diag_dying = full_restore;
    pace_renderer();
    set_scaling();
    return 1;
}

static void draw_gpu(void) {
    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(gpu);
    SDL_GPUTexture* t;
    int w, h;
    if (cmd == NULL) {
        return;
    }
    view_size(&w, &h);
    rd_gpu_view(resolution, aa, w, h, sprites);
    rd_gpu_hud(hud);
    t = rd_gpu_end_frame(cmd);
    rd_gpu_submit(cmd);
    if (renderer == NULL) {
        return;
    }
    rd_gpu_frame_size(&w, &h);
    if (wrap != NULL && (t != wrapped || w != wrapped_w || h != wrapped_h)) {
        SDL_DestroyTexture(wrap);
        wrap = NULL;
    }
    if (wrap == NULL && t != NULL) {
        SDL_PropertiesID props = SDL_CreateProperties();
        SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_FORMAT_NUMBER, SDL_PIXELFORMAT_ABGR8888);
        SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_ACCESS_NUMBER, SDL_TEXTUREACCESS_STATIC);
        SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_WIDTH_NUMBER, w);
        SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_HEIGHT_NUMBER, h);
        SDL_SetPointerProperty(props, SDL_PROP_TEXTURE_CREATE_GPU_TEXTURE_POINTER, t);
        wrap = SDL_CreateTextureWithProperties(renderer, props);
        SDL_DestroyProperties(props);
        if (wrap != NULL) {
            SDL_SetTextureScaleMode(wrap, SDL_SCALEMODE_NEAREST);
            SDL_SetTextureBlendMode(wrap, SDL_BLENDMODE_NONE);     /* the frame's alpha isn't shown */
        }
        wrapped = t, wrapped_w = w, wrapped_h = h;
    }
    shown = wrap;
}

static void draw_gl(int frame) {
    int w, h, fw, fh, every = getenv("DOA2_STATS") != NULL ? atoi(getenv("DOA2_STATS")) : 0;
    view_size(&w, &h);
    gl_size(h, &fw, &fh);
    gl_hud(hud);
    shown = gl_frame(renderer, fw, fh);
    if (shown != NULL) {
        SDL_SetTextureScaleMode(shown, fh == h || h <= 0 ? SDL_SCALEMODE_NEAREST : SDL_SCALEMODE_LINEAR);
    }
    if (every > 0 && frame % every == 0) {
        host_log("gl: frame %d: %d batches, %d triangles, %d vertices, %d textures, %d uploads", frame,
                 rd_gl1_stats.batches, rd_gl1_stats.tris, rd_gl1_stats.verts, rd_gl1_stats.textures, rd_gl1_stats.uploads);
    }
}

void view_draw(int frame) {
    picture_read = gpu == NULL && !gl;
    if (gpu != NULL) {
        draw_gpu();
    } else if (gl) {
        draw_gl(frame);
    } else {
        rd_end_frame(picture, RD_WIDTH);
        if (screen != NULL) {
            SDL_UpdateTexture(screen, NULL, picture, RD_WIDTH * 4);
        }
        shown = screen;
    }
}

void view_read(uint32_t* argb) {
    read_picture();
    memcpy(argb, picture, sizeof picture);
}

int view_read_large(const char* name) {
    SDL_Surface* s;
    uint32_t* px;
    int w, h, ok = 0;
    if (gpu == NULL) {
        return 0;
    }
    rd_gpu_frame_size(&w, &h);
    px = malloc((size_t)w * h * 4);
    if (px != NULL && rd_gpu_read_view(px)) {
        s = SDL_CreateSurfaceFrom(w, h, SDL_PIXELFORMAT_XRGB8888, px, w * 4);
        ok = s != NULL && SDL_SavePNG(s, name);
        SDL_DestroySurface(s);
    }
    free(px);
    return ok;
}

/* the borders round a picture smaller than the window: a dark ground with thin lines, and soft lamps in the bars at its
   sides (front_art.c), at the window's own pixels; black with pillars = off in doa2.cfg */
static uint32_t* border_px;
static int border_w, border_h;
static SDL_Rect border_pic;     /* the picture's place they were drawn round */

static void border_plot(void* to, int x, int y, uint32_t rgb, int alpha) {
    uint32_t* p;
    (void)to;
    if (x < 0 || y < 0 || x >= border_w || y >= border_h) {
        return;
    }
    p = &border_px[(size_t)y * border_w + x];
    if (alpha < 255) {
        uint32_t out = 0;
        int k;
        for (k = 0; k < 24; k += 8) {
            int a = (int)(*p >> k & 255), b = (int)(rgb >> k & 255);
            out |= (uint32_t)(a + (b - a) * alpha / 255) << k;
        }
        rgb = out;
    }
    *p = 0xFF000000u | rgb;
}

/* a bar's lamps, laid out for a bar of 59 by 272 and scaled to this one, x0 to x0 + bw */
static void border_lamps(int x0, int bw, int h, int right) {
    static const struct {
        int x, y, r, power;
    } at[3] = { { 8, 60, 34, 70 }, { 34, 150, 22, 110 }, { 14, 214, 44, 60 } };
    double s = (double)bw / 59 < (double)h / 272 ? (double)bw / 59 : (double)h / 272;
    int i;
    for (i = 0; i < 3; i++) {
        int x = (int)((at[i].x - 29.5) * s);
        front_lamp(border_plot, NULL, x0 + bw / 2 + (right ? -x : x), at[i].y * h / 272, (int)(at[i].r * s), at[i].power, x0, x0 + bw);
    }
}

static void draw_borders(const SDL_FRect* r) {
    const char* v = config_get("pillars");
    SDL_Rect pic = { (int)(r->x + 0.5f), (int)(r->y + 0.5f), (int)(r->w + 0.5f), (int)(r->h + 0.5f) };
    int w, h;
    if ((v != NULL && strcmp(v, "off") == 0) || !SDL_GetRenderOutputSize(renderer, &w, &h) ||
        (pic.x <= 0 && pic.y <= 0) || pic.w < 1 || pic.h < 1) {
        return;
    }
    if (border_tex == NULL || w != border_w || h != border_h || memcmp(&pic, &border_pic, sizeof pic) != 0) {
        uint32_t* px = realloc(border_px, (size_t)w * h * 4);
        int right = pic.x + pic.w, below = pic.y + pic.h;
        if (px == NULL) {
            return;
        }
        border_px = px, border_w = w, border_h = h, border_pic = pic;
        memset(px, 0, (size_t)w * h * 4);
        front_ground(border_plot, NULL, 0, 0, pic.x, h, h);
        front_ground(border_plot, NULL, right, 0, w - right, h, h);
        front_ground(border_plot, NULL, pic.x, 0, pic.w, pic.y, h);
        front_ground(border_plot, NULL, pic.x, below, pic.w, h - below, h);
        if (pic.x >= 24) {
            border_lamps(0, pic.x, h, 0);
            border_lamps(right, w - right, h, 1);
        }
        if (border_tex != NULL && (border_tex->w != w || border_tex->h != h)) {
            SDL_DestroyTexture(border_tex);
            border_tex = NULL;
        }
        if (border_tex == NULL) {
            border_tex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, w, h);
            if (border_tex == NULL) {
                return;
            }
            SDL_SetTextureBlendMode(border_tex, SDL_BLENDMODE_NONE);
            SDL_SetTextureScaleMode(border_tex, SDL_SCALEMODE_NEAREST);
        }
        SDL_UpdateTexture(border_tex, NULL, px, w * 4);
    }
    SDL_SetRenderLogicalPresentation(renderer, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED);
    SDL_RenderTexture(renderer, border_tex, NULL, NULL);
    set_scaling();
}

/* F3: the game's and the drawing's time a frame, and the frame rate, averaged over half a second */
enum { TIMES_W = 240, TIMES_H = 12, PROFILE_W = 400 };
static int times_on;
static struct {
    uint64_t game, draw, start;
    unsigned frames;
} times;

void view_times(uint64_t game_us, uint64_t draw_us) {
    static uint32_t text[TIMES_W * TIMES_H];
    char line[64];
    uint64_t now = host_clock_us();
    int i;
    if (!times_on || renderer == NULL) {
        return;
    }
    if (times.start == 0) {
        memset(&times, 0, sizeof times);
        times.start = now;
        return;
    }
    times.game += game_us, times.draw += draw_us, times.frames++;
    if (now - times.start < 500000) {
        return;
    }
    snprintf(line, sizeof line, "GAME %5.1f MS  DRAW %5.1f MS  %5.1f FPS", times.game / 1000.0 / times.frames,
             times.draw / 1000.0 / times.frames, times.frames * 1e6 / (double)(now - times.start));
    memset(&times, 0, sizeof times);
    times.start = now;
    if (times_tex == NULL) {
        times_tex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, TIMES_W, TIMES_H);
        if (times_tex == NULL) {
            return;
        }
        SDL_SetTextureBlendMode(times_tex, SDL_BLENDMODE_BLEND);
        SDL_SetTextureScaleMode(times_tex, SDL_SCALEMODE_NEAREST);
    }
    for (i = 0; i < TIMES_W * TIMES_H; i++) {
        text[i] = 0xA0000000u;
    }
    menu_text(text, TIMES_W, TIMES_H, 3, 2, line, 0xFFFFFFFFu, 1);
    SDL_UpdateTexture(times_tex, NULL, text, TIMES_W * 4);
}

void view_shot(const char* name) {
    snprintf(shot_name, sizeof shot_name, "%s", name);
}

static void take_shot(void) {
    SDL_Surface *s, *read;
    SDL_SetRenderLogicalPresentation(renderer, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED);
    read = SDL_RenderReadPixels(renderer, NULL);
    set_scaling();
    s = read != NULL ? SDL_ConvertSurface(read, SDL_PIXELFORMAT_RGB24) : NULL;      /* the window's alpha means nothing */
    SDL_DestroySurface(read);
    if (s == NULL || !SDL_SavePNG(s, shot_name)) {
        host_log("%s: %s", shot_name, SDL_GetError());
    }
    SDL_DestroySurface(s);
    shot_name[0] = '\0';
}

static void wait_turn(void) {
    PROF_START(t);
    pace_wait();
    PROF_STOP(PZ_VBLANK, t);
}

/* the profile's line, a new one each second */
static void draw_profile(void) {
    static uint32_t px[PROFILE_W * TIMES_H];
    static char was[96];
    const char* line = prof_line();
    int i;
    if (line == NULL) {
        return;
    }
    if (profile_tex == NULL) {
        profile_tex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, PROFILE_W, TIMES_H);
        if (profile_tex == NULL) {
            return;
        }
        SDL_SetTextureBlendMode(profile_tex, SDL_BLENDMODE_BLEND);
        SDL_SetTextureScaleMode(profile_tex, SDL_SCALEMODE_NEAREST);
        was[0] = '\0';
    }
    if (strcmp(line, was) != 0) {
        snprintf(was, sizeof was, "%s", line);
        for (i = 0; i < PROFILE_W * TIMES_H; i++) {
            px[i] = 0xA0000000u;
        }
        menu_text(px, PROFILE_W, TIMES_H, 3, 2, was, 0xFFFFFFFFu, 1);
        SDL_UpdateTexture(profile_tex, NULL, px, PROFILE_W * 4);
    }
    render_at(renderer, profile_tex, 4, RD_HEIGHT - TIMES_H - 4, PROFILE_W, TIMES_H);
}

static int a_page;          /* what is shown is a page, not the game */

#ifdef DOA2_NETPLAY
/* a netplay match's names, ping, frames rolled back and delay (net_stats.c), drawn as large as the window needs, so the
   small letters stay sharp */
enum { STATS_MOST = 6 };

static void draw_stats(void) {
    static uint32_t px[STATS_W * STATS_H * STATS_MOST * STATS_MOST];
    static uint64_t next;       /* when the numbers are read again: twice a second, so that they can be read */
    static int made;
    SDL_FRect r = { 0, 0, RD_WIDTH, RD_HEIGHT };
    int k, fresh = 0;
    float by;
    if (!net_stats_shown()) {
        return;
    }
    SDL_GetRenderLogicalPresentationRect(renderer, &r);
    by = r.w / RD_WIDTH > r.h / RD_HEIGHT ? r.w / RD_WIDTH : r.h / RD_HEIGHT;
    k = (int)SDL_ceilf(by - 0.01f);
    k = k < 1 ? 1 : k > STATS_MOST ? STATS_MOST : k;
    if (stats_tex != NULL && k != made) {
        SDL_DestroyTexture(stats_tex);
        stats_tex = NULL;
    }
    if (stats_tex == NULL) {
        stats_tex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, STATS_W * k, STATS_H * k);
        if (stats_tex == NULL) {
            return;
        }
        SDL_SetTextureBlendMode(stats_tex, SDL_BLENDMODE_BLEND);
        made = k, fresh = 1;
    }
    if (fresh || host_clock_us() >= next) {
        next = host_clock_us() + 500000;
        if (net_stats_read() || fresh) {
            net_stats_paint(px, k);
            SDL_UpdateTexture(stats_tex, NULL, px, STATS_W * k * 4);
        }
    }
    render_at(renderer, stats_tex, STATS_X, net_stats_y(), STATS_W, STATS_H);
}
#endif

/* t, and over (a layer of 640 by 480, or NULL) on top of it in the same place, at the frame's time */
static void present(SDL_Texture* t, SDL_Texture* over) {
    SDL_FRect r = { 0, 0, 0, 0 };
    diag_at(DIAG_PRESENT);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    SDL_GetRenderLogicalPresentationRect(renderer, &r);
    draw_borders(&r);
    SDL_RenderTexture(renderer, t, NULL, NULL);
    if (over != NULL) {
        SDL_RenderTexture(renderer, over, NULL, NULL);
    }
    if (times_on && times_tex != NULL) {
        render_at(renderer, times_tex, 4, 4, TIMES_W, TIMES_H);
    }
    draw_profile();
#ifdef DOA2_NETPLAY
    if (over == NULL && !a_page) {
        draw_stats();
    }
#endif
    if (shot_name[0] != '\0') {
        take_shot();
    }
    wait_turn();
    {
        uint64_t began = host_clock_us();
        PROF_START(t);
        SDL_RenderPresent(renderer);
        PROF_STOP(PZ_GPU_WAIT, t);
        frame_took(TOOK_PRESENT, host_clock_us() - began);
    }
    pace_presented();
}

void view_show(void) {
    if (renderer == NULL || shown == NULL) {
        wait_turn();
        return;
    }
    present(shown, NULL);
}

/* with the GPU, a layer over the frame as it was shown, so that stays sharp; else over the frame read back at 640 by
   480. clear: the layer where paint darkened it to black (its alpha: how much of the frame is hidden) */
void view_show_over(VIEW_PAINT* paint, uint32_t clear) {
    static uint32_t px[RD_WIDTH * RD_HEIGHT];
    int i;
    if (renderer == NULL) {
        return;
    }
    if (gpu != NULL && wrap != NULL && shown == wrap) {
        memset(px, 0, sizeof px);
        paint(px, RD_WIDTH, RD_HEIGHT);
        for (i = 0; i < RD_WIDTH * RD_HEIGHT; i++) {
            px[i] = px[i] == 0xFF000000u ? clear : px[i];
        }
        SDL_UpdateTexture(layer, NULL, px, RD_WIDTH * 4);
        present(wrap, layer);
        return;
    }
    read_picture();
    for (i = 0; i < RD_WIDTH * RD_HEIGHT; i++) {
        px[i] = picture[i] | 0xFF000000u;       /* OpenGL's black reads back as 0 */
    }
    paint(px, RD_WIDTH, RD_HEIGHT);
    view_show_page(px);
}

void view_show_page(const uint32_t* argb) {
    if (renderer != NULL) {
        SDL_UpdateTexture(screen, NULL, argb, RD_WIDTH * 4);
        a_page = 1;
        present(screen, NULL);
        a_page = 0;
    }
}

void view_to_picture(SDL_Event* e) {
    SDL_ConvertEventToRenderCoordinates(renderer, e);
}

int view_key(const SDL_Event* e) {
    if (renderer == NULL) {
        return 0;
    }
    if (e->type == SDL_EVENT_WINDOW_MOVED || e->type == SDL_EVENT_WINDOW_RESIZED) {
        window_placed();
    }
    if (window_resized(e)) {
        set_scaling();
        if (e->type != SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED) {
            pace_judge();
        }
        return 0;
    }
    if (e->type == SDL_EVENT_WINDOW_DISPLAY_CHANGED || e->type == SDL_EVENT_DISPLAY_CURRENT_MODE_CHANGED) {
        pace_display();
        return 0;
    }
    if (e->type != SDL_EVENT_KEY_DOWN || e->key.repeat) {
        return 0;
    }
    if (key_sym(e) == SDLK_F11 || (key_sym(e) == SDLK_RETURN && key_alt(e))) {
        fullscreen_set(fullscreen_kind() == FULL_OFF ? full_kind : FULL_OFF);
        return 1;
    }
    if (key_sym(e) == SDLK_F3) {
#ifdef DOA2_NETPLAY
        if (net_play()) {
            net_opt_stats_turn(1);
            return 1;
        }
#endif
        times_on = !times_on;
        times.start = 0;
        return 1;
    }
    if (key_sym(e) == SDLK_F10) {
        scale_set(scaling == SCALE_INTEGER ? SCALE_FIT : scaling == SCALE_FIT ? SCALE_STRETCH : SCALE_INTEGER);
        return 1;
    }
    return 0;
}

static void save_window(void) {
    char size[32];
    const char* was = config_get("window");
    int w, h;
    if (!keep || window == NULL || (SDL_GetWindowFlags(window) & (SDL_WINDOW_FULLSCREEN | SDL_WINDOW_MAXIMIZED))) {
        return;
    }
    SDL_GetWindowSize(window, &w, &h);
    snprintf(size, sizeof size, "%dx%d", w, h);
    if (was == NULL || strcmp(was, size) != 0) {
        config_set("window", size);
    }
}

void view_close(void) {
    save_window();
    close_renderer();
}
