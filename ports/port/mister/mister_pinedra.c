/*
 * mister_pinedra.c  The picture on the Pinedra GPU core: the frame's lists drawn by its OpenGL 1.4 (rd_gl1), from the
 * driver's libGL.so.1, loaded at run time; shown at the core's vblank
 */

#define _GNU_SOURCE
#include <dlfcn.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/mman.h>

#include "mister_front.h"
#include "mister_screen.h"
#include "naomi_host.h"
#include "rd.h"
#include "rd_gl1.h"

#define PND_LIB "/media/fat/pinedra/lib/libGL.so.1"

static void* lib;
static int (*pnd_open)(int width, int height);
static void (*pnd_swap_interval)(int interval);
static void (*pnd_swap)(void);
static void (*pnd_close)(void);
static void* (*pnd_get_proc)(const char* name);
static int opened, vsynced;

static void* gl_proc(const char* name) {
    void* p = pnd_get_proc(name);
    return p != NULL ? p : dlsym(lib, name);
}

static void close_gl(void) {
    if (opened) {
        rd_gl1_quit();
        pnd_close();
        opened = 0;
    }
    if (lib != NULL) {
        dlclose(lib);
        lib = NULL;
    }
}

/* The CRT visible area picked on the OSD's Video page (core 1.5.0, identity level 19, on): bits 24:20 of the option
   word in the core's control block, 100 less the percent, read as the driver reads them. 0: none, or an older core */
static int osd_area(void) {
    enum { CTRL = 0x31000000, SPAN = 0x3000, IDENTITY = 0x10, LEVEL = 0x14, OPTIONS = 0x2010 };
    int fd = open("/dev/mem", O_RDONLY | O_SYNC | O_CLOEXEC), area = 0;
    const volatile uint32_t* c;
    if (fd < 0) {
        return 0;
    }
    c = mmap(NULL, SPAN, PROT_READ, MAP_SHARED, fd, CTRL);
    close(fd);
    if (c == MAP_FAILED) {
        return 0;
    }
    if (c[IDENTITY / 4] == 0x52444E50 && c[LEVEL / 4] >= 19) {
        unsigned v = c[OPTIONS / 4] >> 20 & 31;
        area = v >= 1 && v <= 20 ? 100 - (int)v : 0;
    }
    munmap((void*)c, SPAN);
    return area;
}

static int open_gl(void) {
    const char* path = getenv("DOA2_LIBGL");
    const char* vsync = getenv("DOA2_VSYNC");
    const char* size = getenv("DOA2_PND_SIZE");     /* the CRT's visible area, WxH, from the wrapper */
    const char* cut = getenv("DOA2_CROP") != NULL ? getenv("DOA2_CROP") : config_get("crop");
    int w = RD_WIDTH, h = RD_HEIGHT, crop = cut != NULL ? atoi(cut) : 0, area;
    lib = dlopen(path != NULL ? path : PND_LIB, RTLD_NOW | RTLD_GLOBAL);
    if (lib == NULL) {
        host_log("gl: %s", dlerror());
        return 0;
    }
    *(void**)&pnd_open = dlsym(lib, "pnd_gl_open");
    *(void**)&pnd_swap_interval = dlsym(lib, "pnd_gl_swap_interval");
    *(void**)&pnd_swap = dlsym(lib, "pnd_gl_swap");
    *(void**)&pnd_close = dlsym(lib, "pnd_gl_close");
    *(void**)&pnd_get_proc = dlsym(lib, "pnd_gl_get_proc");
    if (pnd_open == NULL || pnd_swap == NULL || pnd_close == NULL || pnd_get_proc == NULL) {
        host_log("gl: not the Pinedra library");
        close_gl();
        return 0;
    }
    if (size != NULL && (sscanf(size, "%dx%d", &w, &h) != 2 || w < 64 || h < 48 || w > RD_WIDTH || h > RD_HEIGHT)) {
        w = RD_WIDTH, h = RD_HEIGHT;
    }
    if (size == NULL && getenv("PND_SAFE") == NULL && (area = osd_area()) != 0) {
        /* the OSD's area, with none from Pinedra Collection: the driver would shrink a 640x480 window itself, texel
           rows left out. Opened at the area's size instead, as for Pinedra Collection's, it is ours to shrink */
        char percent[16];
        snprintf(percent, sizeof percent, "%d", area);
        setenv("PND_SAFE", percent, 1);
        w = (RD_WIDTH * area + 50) / 100 & ~1, h = (RD_HEIGHT * area + 50) / 100 & ~1;
        host_log("gl: the OSD's visible area, %d%%: %dx%d", area, w, h);
    }
    /* crop= in doa2.cfg cuts lines off the top and bottom, so HDMI shows the rest bigger */
    crop = crop < 0 ? 0 : crop > RD_HEIGHT / 4 ? RD_HEIGHT / 4 : crop;
    h = h * (RD_HEIGHT - 2 * crop) / RD_HEIGHT & ~1;
    {
        /* doa2.cfg's rate as the analog scan's (HDMI follows it with vsync_adjust), and its vrr; env.txt's PND_
           settings go first */
        char hz[16];
        snprintf(hz, sizeof hz, "%.4f", mister_rate());
        setenv("PND_SCAN_HZ", hz, 0);
        if (config_on("vrr") == 1) {
            setenv("PND_VRR", "1", 0);
        }
    }
    if (!pnd_open(w, h)) {
        host_log("gl: no %dx%d context", w, h);
        close_gl();
        return 0;
    }
    opened = 1;
    /* DOA2_VSYNC=0 or 1 for a test; else vsync = off, or vrr = on, paces the game by its own clock */
    vsynced = pnd_swap_interval != NULL &&
              (vsync != NULL ? atoi(vsync) != 0 : config_on("vsync") != 0 && config_on("vrr") != 1);
    if (pnd_swap_interval != NULL) {
        pnd_swap_interval(vsynced);
    }
    /* RGBA8 (the driver's 16-bit path costs its thread more), sprite tiles pooled, the opaque list nearest first; and
       where the driver has it, the palettes expanded by it on its own thread on the second core. The translucent list
       is sorted here (DOA2_GL1=order: by the driver). A window made smaller for a CRT's visible area: DOA2_AREA=sfilter (the default)
       draws straight into it, corners placed and the small art filtered; smooth draws the whole picture off screen
       and shrinks it, a second pass; straight does neither */
    {
        const char* area = getenv("DOA2_AREA");
        char words[64];
        snprintf(words, sizeof words, "less pool clut %s",
                 area == NULL || strcmp(area, "sfilter") == 0 ? "sfilter" : strcmp(area, "smooth") == 0 ? "smooth" : "");
        rd_gl1_options(getenv("DOA2_GL1") != NULL ? getenv("DOA2_GL1") : words);
    }
    rd_gl1_size(w, h);
    rd_gl1_crop(crop);
    if (crop != 0) {
        host_log("gl: %d lines cut at the top and the bottom, %dx%d", crop, w, h);
    }
    if (!rd_gl1_init(gl_proc)) {
        close_gl();
        return 0;
    }
    return 1;
}

int mister_gl_map(void) {
    return 1;
}

int mister_gl_init(void) {
    return open_gl();
}

int mister_gl_ordered(void) {
    return opened && rd_gl1_ordered();
}

void mister_gl_draw(void) {
    rd_gl1_end_frame();
}

void mister_gl_swap(void) {
    pnd_swap();
}

/* the driver takes a rate only when it is opened */
void mister_gl_rate(void) {
}

void mister_gl_page(const uint32_t* rgb) {
    (void)rgb;          /* not with this core */
}

void mister_gl_over(const uint16_t* argb4444, int width, int height, int x, int y) {
    (void)argb4444, (void)width, (void)height, (void)x, (void)y;
}

int mister_gl_leave(void) {
    return 0;
}

void mister_gl_left(void) {
}

int mister_gl_vsynced(void) {
    return opened && vsynced;
}

void mister_gl_exit(void) {
    close_gl();
}
