/*
 * naomi_board.c  The NAOMI board as the game sees it: main RAM at its own address and again at the uncached one, the
 * program's image in it, the game as a coroutine that yields in nlWaitVSync, the vertical blank, the cartridge's reads
 */

#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <unistd.h>
#endif

#include "coro.h"
#include "naomi_host.h"
#include "nl_count.h"
#include "nl_late.h"
#include "nl_param.h"
#include "nl_port.h"
#include "state.h"
#include "prof.h"
#include "snd.h"
#include "rd_list.h"

typedef void (*INTR_FUNC)(void);

static const HOST_PROGRAM* program;
static coro *host_co, *game_co;
static INTR_FUNC intr[8];
static int render_done, ended;
static unsigned frames;
static uint64_t frames_us;
extern int32_t nl_vwait_count;

unsigned naomi_frames(void) {
    return frames;
}

uint64_t host_time_us(void) {
    return frames_us;
}

uint64_t host_clock_us(void) {
#ifdef _WIN32
    static LARGE_INTEGER hz;
    LARGE_INTEGER now;
    if (hz.QuadPart == 0) {
        QueryPerformanceFrequency(&hz);
    }
    QueryPerformanceCounter(&now);
    return (uint64_t)(now.QuadPart / hz.QuadPart) * 1000000u +
           (uint64_t)(now.QuadPart % hz.QuadPart) * 1000000u / (uint64_t)hz.QuadPart;
#else
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000u + (uint64_t)t.tv_nsec / 1000u;
#endif
}

void host_stub(const char* name) {
    static const char* seen[512];
    static int n;
    int i;
    for (i = 0; i < n; i++) {
        if (seen[i] == name) {
            return;
        }
    }
    if (n < 512) {
        seen[n++] = name;
    }
    host_log("stub: %s", name);
}

/* ---- memory ---- */

#ifdef _WIN32
static int map_ram(void) {
    HANDLE m = CreateFileMappingA(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, NAOMI_RAM_SIZE, NULL);
    void* sq;
    if (m == NULL ||
        MapViewOfFileEx(m, FILE_MAP_WRITE, 0, 0, NAOMI_RAM_SIZE, (void*)(uintptr_t)NAOMI_RAM_BASE) == NULL ||
        MapViewOfFileEx(m, FILE_MAP_WRITE, 0, 0, NAOMI_RAM_SIZE, (void*)(uintptr_t)NAOMI_RAM_P2) == NULL) {
        host_log("main RAM: error %lu", GetLastError());
        return 0;
    }
    sq = VirtualAlloc((void*)(uintptr_t)NL_SQ_BASE, NL_SQ_SIZE, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    return sq == (void*)(uintptr_t)NL_SQ_BASE;
}
#else
#ifndef MAP_FIXED_NOREPLACE
#define MAP_FIXED_NOREPLACE 0x100000
#endif
static int map_at(uint32_t at, uint32_t size, int flags, int fd) {
    void* want = (void*)(uintptr_t)at;
    void* p = mmap(want, size, PROT_READ | PROT_WRITE, flags | MAP_FIXED_NOREPLACE, fd, 0);
    if (p != want) {
        host_log("memory at %08X: got %p", at, p);
        return 0;
    }
    return 1;
}

static int map_ram(void) {
    int fd = (int)syscall(SYS_memfd_create, "ram", 0);
    return fd >= 0 && ftruncate(fd, NAOMI_RAM_SIZE) == 0 && map_at(NAOMI_RAM_BASE, NAOMI_RAM_SIZE, MAP_SHARED, fd) &&
           map_at(NAOMI_RAM_P2, NAOMI_RAM_SIZE, MAP_SHARED, fd) &&
           map_at(NL_SQ_BASE, NL_SQ_SIZE, MAP_PRIVATE | MAP_ANONYMOUS, -1);
}
#endif

void* host_keep_block(size_t size) {
    static void* block;
    static size_t had;
    if (size > had) {
        free(block);
        block = calloc(1, size);
        had = block != NULL ? size : 0;
    }
    return block;
}

/* ---- the game's floats: rounded toward zero, denormals zero, as the SH-4 has them ---- */

static uint32_t float_mode_set(uint32_t mode) {
    uint32_t was = 0;
#if defined(__i386__)
    __asm__ volatile("stmxcsr %0" : "=m"(was));
    __asm__ volatile("ldmxcsr %0" : : "m"(mode));
#elif defined(__arm__)
    __asm__ volatile("vmrs %0, fpscr" : "=r"(was));
    __asm__ volatile("vmsr fpscr, %0" : : "r"(mode));
#endif
    return was;
}

uint32_t host_float_mode(void) {
    return float_mode_set(0x1F80);
}

void host_float_mode_back(uint32_t was) {
    float_mode_set(was);
}

static uint32_t game_mode(uint32_t was);

void host_float_mode_game(void) {
    float_mode_set(game_mode(float_mode_set(0x1F80)));
}

static uint32_t game_mode(uint32_t was) {
#if defined(__i386__)
    return (was & ~0x603Fu) | 0x6000u | 0x8040u;
#elif defined(__arm__)
    return was | 0x00C00000u | 0x03000000u;
#else
    return was;
#endif
}

/* a call through a wrong declaration leaves its float on the x87's stack, which gives NaNs once it is full */
static void x87_check(void) {
#if defined(__i386__)
    static int said;
    uint16_t env[14];
    __asm__ volatile("fnstenv %0\n\tfldenv %0" : "+m"(env));
    if (env[4] != 0xFFFF) {
        if (!said) {
            said = 1;
            host_log("floats left on the x87's stack (%04X): a wrong declaration", env[4]);
        }
        __asm__ volatile("emms");
    }
#endif
}

/* ---- the frame ---- */

static void game_entry(void* arg) {
    (void)arg;
    program->main();
    ended = 1;
    for (;;) {
        coro_switch(host_co);
    }
}

void board_end(void) {
    ended = 1;
    for (;;) {
        coro_switch(host_co);
    }
}

/* the program put into RAM, about to start */
static const char* begin(void) {
    const HOST_RELOC* r;
    if (naomi_rom_program((uint8_t*)(uintptr_t)PROGRAM_BASE, PROGRAM_END - PROGRAM_BASE) == 0) {
        return "the program can't be decrypted";
    }
    for (r = program->reloc; r->at != NULL; r++) {
        uint32_t v = (uint32_t)(uintptr_t)r->to;
        memcpy(r->at, &v, 4);
    }
    nl_trig_init();
    rd_begin_frame();
    game_co = coro_create(game_entry, NULL, GAME_STACK_SIZE);
    return NULL;
}

const char* naomi_board_start(const HOST_PROGRAM* p, const char* rom) {
    const char* error;
    program = p;
    if (!host_restart_keep(p)) {
        return "there is no memory for the program";
    }
    if (!map_ram()) {
        return "the memory the game's addresses need is taken";
    }
    error = naomi_rom_open(rom);
    if (error != NULL) {
        return error;
    }
    host_divzero_install();
    host_co = coro_self();
    return begin();
}

static void dma_frame(void);

static int blanks_waited;           /* naomi_blanks */

int naomi_run_frame(void) {
    uint32_t was;
    int i;
    if (game_co == NULL) {
        return 0;
    }
    prof_board_frame();
    PROF_START(t);
    dma_frame();
    frames++;
    render_done = 0;
    nla_frame_input();
    was = float_mode_set(0x1F80);
    float_mode_set(game_mode(was));
    nl_vertices_frame();
    for (i = 0; i < (blanks_waited > 0 ? blanks_waited : nl_vwait_count > 0 ? nl_vwait_count : 1); i++) {
        frames_us += FRAME_US;
        if (intr[1] != NULL) {
            intr[1]();
        }
    }
    coro_switch(game_co);
    x87_check();
    float_mode_set(was);
    PROF_STOP(PZ_GAME, t);
    return !ended;
}

/* the frame's further vertical blanks: nlRand counts host_rand_left down, and calls rand_blank at 0 */
int host_rand_left;
static int blanks_at[NAOMI_BLANKS], nblanks, blank_no;

static void next_blank(void) {
    host_rand_left = blank_no < nblanks ? blanks_at[blank_no] - (blank_no > 0 ? blanks_at[blank_no - 1] : 0) + 1 : 0;
}

/* a vertical blank before the number about to be drawn */
void host_rand_blank(void) {
    uint32_t was = float_mode_set(0x1F80);
    float_mode_set(game_mode(was));
    blank_no++;
    next_blank();
    if (intr[1] != NULL) {
        intr[1]();
    }
    float_mode_set(was);
    if (host_rand_left > 0 && --host_rand_left == 0) {      /* the number itself */
        host_rand_blank();
    }
}

void naomi_blanks(int waited, const int* drawn, int n) {
    blanks_waited = waited;
    for (nblanks = 0; nblanks < n && nblanks < NAOMI_BLANKS; nblanks++) {
        blanks_at[nblanks] = drawn[nblanks];
    }
    blank_no = 0;
    next_blank();
}

void naomi_blanks_get(int* waited, int* drawn, int* n) {
    *waited = blanks_waited;
    *n = nblanks;
    memcpy(drawn, blanks_at, sizeof blanks_at);
}

void naomi_blanks_end(void) {
    while (blank_no < nblanks) {
        host_rand_left = 0;
        blank_no++;
        intr[1]();
    }
    blanks_waited = nblanks = blank_no = host_rand_left = 0;
}

/* a loop that waits: the last render ends; past that, time only comes with the next frame */
int host_poll(void) {
    static unsigned at, polls;
    if (!render_done) {
        render_done = 1;
        if (intr[0] != NULL) {
            intr[0]();
        }
    }
    if (at != frames) {
        at = frames;
        polls = 0;
    }
    return ++polls > 1;
}

void nlWaitVSync(void) {
    int i;
    uint32_t mode = float_mode_set(0x1F80);
    PROF_TASK(-1);
    if (nl_send == NL_SEND_READ) {
        if (!rd_discard) {
            nl_param_regs_put();
            nl_late_wait();
            nl_param_read();
            nl_param_levels_work(2000, 0);
        }
        nl_late_wait();
        nl_param_profile();
    }
    NL_COUNT(nl_count_dump();)
    for (i = 0; i < RD_LISTS && !rd_discard; i++) {
        PROF_COUNT(PC_DRAWN + i, rd_frame->ntris[i]);
    }
    PROF_START(t);
    host_present();
    PROF_STOP(PZ_PRESENT, t);
    nl_param_frame_put();
    nl_sys_reset();
    float_mode_set(mode);
    coro_switch(host_co);
    host_poll();
}

void nlInitInterrupt(void) {
}

void nlSetIntrFunction(int no, INTR_FUNC f) {
    if (no >= 0 && no < 8) {
        intr[no] = f;
    }
}

unsigned long host_qacr[2], host_fb_clip[2];
static int imask;

int host_get_imask(void) {
    return imask;
}

void host_set_imask(int mask) {
    imask = mask;
}

void syHwInit_NAOMI(void) {
}

void syHwInit2(void) {
}

/* ---- the cartridge ---- */

void nlaROMTypeSet(int a, int b) {
    (void)a, (void)b;
}

/* a read the game doesn't wait for lands after the frames the cartridge would take: until then what it goes over may
   still be drawn, and the attract scenes' loads are timed by it */
static void dma_end(void);
#define ROM_FRAME 0x40000           /* what the cartridge gives a frame: a guess, 15 MB a second */
static struct {
    uint32_t at, n;
    void* to;
    unsigned polls, left;
} dma;

static uint32_t rom_frame(void) {
    static uint32_t n;
    if (n == 0) {
        n = getenv("DOA2_ROM_FRAME") != NULL ? (uint32_t)strtoul(getenv("DOA2_ROM_FRAME"), NULL, 0) : ROM_FRAME;
    }
    return n;
}

static void dma_frame(void) {
    if (dma.n != 0 && --dma.left == 0) {
        dma_end();
    }
}

uint64_t host_load_us;

static void dma_end(void) {
    if (dma.n != 0) {
        uint64_t began = host_clock_us();
        PROF_START(t);
        state_file(dma.to, dma.n);
        if (!naomi_rom_read(dma.at, dma.to, dma.n)) {
            host_log("a read past the cartridge's end: %08X, %X", (unsigned)dma.at, (unsigned)dma.n);
        }
        nl_groups_loaded(dma.to, dma.n);
        PROF_STOP(PZ_ROM_READ, t);
        PROF_COUNT(PC_ROM_BYTES, dma.n);
        host_load_us += host_clock_us() - began;
        dma.n = 0;
        snd_keep();
    }
}

void nlaReadROMDMA(uint32_t at, void* to, uint32_t n, int nowait) {
    if (getenv("DOA2_TRACE_ROM") != NULL) {
        host_log("rom %08X -> %p, %X", (unsigned)at, to, (unsigned)n);
    }
    dma_end();
    dma.at = at;
    dma.to = to;
    dma.n = n;
    dma.polls = 0;
    dma.left = 1 + n / rom_frame();
    if (!nowait) {
        dma_end();
    }
}

/* 1 when it is in; to a loop that asks without a frame's end, soon */
int nlaCheckWaitROMDMA(void) {
    if (dma.n != 0 && ++dma.polls > 100) {
        dma_end();
    }
    return dma.n == 0;
}

void nlaWaitROMDMA(void) {
    dma_end();
}

/* a development board's host PC: there is none */
int host_fopen(const char* name) {
    (void)name;
    return 0;
}

int host_fread(void* p, int size, int n, int f) {
    (void)p, (void)size, (void)n, (void)f;
    return 0;
}

void host_fclose(int f) {
    (void)f;
}

/* Hitachi's rand(), its seed in the image */
#define RAND_SEED 0x0C217C40u
uint32_t naomi_rand_seed(void) {
    return *(uint32_t*)(uintptr_t)RAND_SEED;
}

int host_rand(void) {
    uint32_t seed = *(uint32_t*)(uintptr_t)RAND_SEED;
    seed = seed * 0x41C64E6Du + 0x3039u;
    *(uint32_t*)(uintptr_t)RAND_SEED = seed;
    return (int)(seed >> 16 & 0x7FFF);
}

void board_state(STATE_ADD add) {
    add(intr, sizeof intr, "intr");
    add(&render_done, sizeof render_done, "render_done");
    add(&ended, sizeof ended, "ended");
    add(&frames, sizeof frames, "frames");
    add(&frames_us, sizeof frames_us, "frames_us");
    add(&nl_vwait_count, sizeof nl_vwait_count, "nl_vwait_count");
    add(&host_rand_left, sizeof host_rand_left, "host_rand_left");
    add(blanks_at, sizeof blanks_at, "blanks_at");
    add(&nblanks, sizeof nblanks, "nblanks");
    add(&blank_no, sizeof blank_no, "blank_no");
    add(&blanks_waited, sizeof blanks_waited, "blanks_waited");
    add(&imask, sizeof imask, "imask");
    add(&dma, sizeof dma, "dma");
    add((void*)(uintptr_t)RAND_SEED, 4, "rand seed");
}

coro* board_stack(void) {
    return game_co;
}

const char* naomi_board_restart(void) {
    host_quiet_end();
    nl_late_wait();
    state_end();
    task_end();
    coro_delete(game_co);
    game_co = NULL;
    nl_tex_free_all();
    host_restart_spans();
    memset((void*)(uintptr_t)NAOMI_RAM_BASE, 0, NAOMI_RAM_SIZE);
    memset((void*)(uintptr_t)NL_SQ_BASE, 0, NL_SQ_SIZE);
    memset(intr, 0, sizeof intr);
    memset(&dma, 0, sizeof dma);
    render_done = ended = 0;
    frames = 0, frames_us = 0;
    imask = 0;
    blanks_waited = nblanks = blank_no = host_rand_left = 0;
    /* the frame's own things in rd.c, whose hooks are the renderer's */
    memset(rd_frame->background, 0, sizeof rd_frame->background);
    memset(&rd_fog, 0, sizeof rd_fog);
    memset(rd_palette, 0, sizeof rd_palette);
    rd_palette_serial++;
    rd_palette_old = rd_fog_old = 1;
    rd_shadow = 256;
    return begin();
}
