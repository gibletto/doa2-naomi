/*
 * snd_bench.c  What a frame's sound takes, on a record of what the game did to the sound chip (DOA2_SNDREC, snd_nl.c):
 *
 *   snd_bench REC FROM TO [NAME=VALUE...] MODE[:NAME=VALUE...]...
 *
 * The record is played from its start, and the game's frames FROM to TO are made once for each MODE, each from the
 * same state (a fork; where there is none, the first mode only):
 *   total      a frame's time, and the processor's own counters where they can be read
 *   parts      the sound CPU, its FIQ handler, the channels, and the last mix with the DSP
 *   kinds      the channels by how they are made
 *   resample   mister_audio.c's step from 44.1 to 48 kHz alone, on those frames
 *   pcs        the sound CPU's instructions by their place, an instruction at a time: what of the driver runs
 *   writes     the sound CPU's writes to the registers, and how many chunks on end have none to a channel
 *   stores     the sound CPU's stores into the RAM by where they go, against what the channels read (lazy on);
 *              built with ARM7_CENSUS, its loads too, and those from the DSP's memory
 *   dsp        the DSP's program at the end, step by step
 *   loops      at FROM everything is stopped, and each effect and voice (requests A9 to AB) of the banks that the record
 *              asks from is asked for with nothing else going on: those that still sound after 90 s, and what stops them
 * The settings, for the whole run or for a mode: chunk simd lazy dsp dspjit dspplain limit fiqfast drv fast mixfast
 * timerfast half
 * jit jit2 (the sound CPU's translators, in a build with ARM7_JIT) cpurate,
 * add=0 (no host's stream beside the channels), cpu=N (the core it runs on), fifo=N (SCHED_FIFO), out=FILE (the
 * frames' samples, raw), ram=FILE (the sound RAM's first 64 KB at the end, the driver as it runs), v=1 (the host's log), cold=KB (so much other memory written between two frames, as the game
 * does to the caches), pace=US (on Linux: a frame every US microseconds, asleep between them as in the game, so the
 * times are those of a thread that wakes and no kernel limit on a FIFO thread cuts in), where=US (on Linux: where the processor is, looked at every US microseconds while the frames
 * are made: addresses, and how often each was seen). Each mode says whether its samples are the record's.
 */

#define AICA_PERF
#ifndef PROF_OFF
#define PROF_OFF
#endif
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <stdint.h>
#include "arm7.h"

/* aica.c's runs of the sound CPU, for the mode pcs */
static int counted_run(int cycles);
static int (*const whole_run)(int cycles) = arm7_run;
static int (*const whole_fiq)(int cycles) = arm7_run_fiq;
static int counted_fiq(int cycles);
#define arm7_run counted_run
#define arm7_run_fiq counted_fiq
#include "aica.c"
#undef arm7_run
#undef arm7_run_fiq

#include <stdarg.h>
#include <time.h>
#ifdef __linux__
#include <sched.h>
#include <sys/ioctl.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <unistd.h>
#include <sys/mman.h>
#include <linux/perf_event.h>
#endif

#include "snd.h"
#if defined(ARM7_JIT) && defined(CVS2_PROF)
#include "arm7_jit.h"
#endif

/* ---- what the sound's files have of the host ---- */

static int verbose;

void* host_keep_block(size_t size) {
    return calloc(1, size);
}

void host_log(const char* fmt, ...) {
    va_list ap;
    if (!verbose) {
        return;
    }
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    printf("\n");
}

#if defined(__linux__) && defined(__arm__)
/* for the sound CPU's translators (arm7_jit.h): memory to write code into and run */
void* host_code(uint32_t* size) {
    void* m = mmap(NULL, 2 << 20, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    *size = 2 << 20;
    return m == MAP_FAILED ? NULL : m;
}

void host_code_flush(void* p, uint32_t size) {
    __builtin___clear_cache((char*)p, (char*)p + size);
}
#endif

static void say(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    printf("\n");
}

/* ---- the record ---- */

static uint8_t* rec;
static size_t rec_size, rec_at;
static int with_add = 1;
static int16_t frame_buf[2 * 2048], silence[2 * 2048];

static uint32_t word(size_t at) {
    uint32_t v;
    memcpy(&v, rec + at, 4);
    return v;
}

static int set(const char* name, int v) {
    if (!strcmp(name, "chunk")) aica_set_chunk(v);
    else if (!strcmp(name, "simd")) aica_set_mix_simd(v);
    else if (!strcmp(name, "lazy")) aica_set_lazy(v);
    else if (!strcmp(name, "floor")) arm7_watch_floor((uint32_t)v);
    else if (!strcmp(name, "dsp")) aica_set_dsp(v);
    else if (!strcmp(name, "dspjit")) aica_set_dsp_jit(v);
#ifdef AICA_DSP_JIT
    else if (!strcmp(name, "dspplain")) aica_dsp_jit_plain(v), dsp_dirty = 1;
#endif
    else if (!strcmp(name, "limit")) aica_set_limit(v);
    else if (!strcmp(name, "fiqfast")) arm7_fiq_fast(v);
    else if (!strcmp(name, "drv")) snd_drv_set(v);
    else if (!strcmp(name, "fast")) arm7_fast(v);
    else if (!strcmp(name, "jit")) arm7_translate(v);
    else if (!strcmp(name, "jit2")) arm7_translate2(v);
    else if (!strcmp(name, "cpurate")) aica_set_cpu_rate(v);
    else if (!strcmp(name, "mixfast")) aica_set_mix_fast(v);
    else if (!strcmp(name, "timerfast")) aica_set_timer_fast(v);
    else if (!strcmp(name, "half")) aica_set_half(v);
    else if (!strcmp(name, "add")) with_add = v;
    else if (!strcmp(name, "v")) verbose = v;
    else return 0;
    return 1;
}

static char* whole[32];             /* the run's settings: at each start of the chip */
static int whole_n;
static const char* out_path;
static const char* ram_path;
static int pin_cpu = -1, fifo, cold_kb, where_us, pace_us;

static int setting(char* text) {
    char* eq = strchr(text, '=');
    int ok;
    if (eq == NULL) {
        return 0;
    }
    if (!strncmp(text, "out=", 4)) {
        out_path = eq + 1;
        return 1;
    }
    if (!strncmp(text, "ram=", 4)) {
        ram_path = eq + 1;
        return 1;
    }
    if (!strncmp(text, "cpu=", 4)) {
        pin_cpu = atoi(eq + 1);
        return 1;
    }
    if (!strncmp(text, "fifo=", 5)) {
        fifo = atoi(eq + 1);
        return 1;
    }
    if (!strncmp(text, "cold=", 5)) {
        cold_kb = atoi(eq + 1);
        return 1;
    }
    if (!strncmp(text, "where=", 6)) {
        where_us = atoi(eq + 1);
        return 1;
    }
    if (!strncmp(text, "pace=", 5)) {
        pace_us = atoi(eq + 1);
        return 1;
    }
    *eq = 0;
    ok = set(text, atoi(eq + 1));
    *eq = '=';
    return ok;
}

/* ---- the game's requests in the record: the driver's ring of words at 0x400 to 0x500 (snd_nl.c) ---- */

#define RING 0x400u
#define RING_END 0x500u
#define FAMILIES 64
static uint32_t ring_next = RING;           /* where the game writes its next request */
static struct {
    uint32_t request;                       /* less its number, bits 16 to 22 */
    uint8_t used[128];                      /* numbers that the record asks for */
    uint32_t first, last;                   /* the game's frames of its first and its last */
} family[FAMILIES];
static int families;
static uint32_t ring_frame;                 /* the game's frame last passed */

static uint32_t ram_word(uint32_t at) {
    uint32_t v;
    memcpy(&v, aica_ram + at, 4);
    return v;
}

/* an effect or a voice that the record asks for */
static void ring_note(uint32_t r) {
    int i;
    if ((r & 0xFF) < 0xA9 || (r & 0xFF) > 0xAB) {
        return;
    }
    for (i = 0; i < families && family[i].request != (r & 0xFF80FFFFu); i++) {
    }
    if (i < FAMILIES) {
        family[i].request = r & 0xFF80FFFFu;
        family[i].used[(r >> 16) & 127] = 1;
        if (i == families) {
            family[i].first = ring_frame;
            families++;
        }
        family[i].last = ring_frame;
    }
}

/* a write of the game's to the sound RAM: the requests in it, in their order, from the place *next on. A place is 0
   when the game writes to it (the driver has taken its word), so a word there is new */
static void ring_seen(uint32_t* next, uint32_t at, uint32_t size, const uint8_t* bytes, int live) {
    while (*next >= at && *next + 4 <= at + size) {
        uint32_t r;
        memcpy(&r, bytes + (*next - at), 4);
        if (r == 0 || (live && r == ram_word(*next))) {
            return;
        }
        *next = *next + 4 == RING_END ? RING : *next + 4;
        ring_note(r);
    }
}

/* the next of the record done; a frame, and its number for the game, only with frames: 0 at one, -1 at the end */
static int step(int frames, uint32_t* n, uint32_t* sum, uint32_t* game) {
    uint32_t what, a, b;
    int i;
    if (rec_at + 8 > rec_size) {
        return -1;
    }
    what = word(rec_at), a = word(rec_at + 4);
    switch (what) {
    case SND_REC_INIT:
        if (!aica_init(1)) {
            say("no memory");
            exit(1);
        }
        arm7_track(1);              /* snd_nl.c's chip_start */
        arm7_fiq_fast(0);
        snd_drv_set(0);
        aica_set_mix_fast(1);
        aica_set_limit((int)a);
        aica_set_timer_fast(1);
        for (i = 0; i < whole_n; i++) {
            setting(whole[i]);
        }
        rec_at += 8;
        return 1;
    case SND_REC_RAM:
        b = word(rec_at + 8);
        ring_seen(&ring_next, a, b, rec + rec_at + 12, 1);
        memcpy(aica_ram + a, rec + rec_at + 12, b);
        arm7_code_written(a, b);
        rec_at += 12 + b;
        return 1;
    case SND_REC_REG:
        aica_sh4_write32(a, word(rec_at + 8));
        rec_at += 12;
        return 1;
    case SND_REC_CPU:
        aica_run_cpu((int)a);
        rec_at += 8;
        return 1;
    case SND_REC_FRAME:
        if (!frames) {
            return 0;
        }
        *n = a, *sum = word(rec_at + 8), *game = word(rec_at + 12);
        ring_frame = *game;
        rec_at += 16;
        return 2;
    default:
        say("the record is broken at %lu", (unsigned long)rec_at);
        exit(1);
    }
}

static uint32_t sum_of(const int16_t* s, uint32_t n, uint32_t h) {
    uint32_t i;
    for (i = 0; i < n * 2; i++) {
        h = (h ^ (uint16_t)s[i]) * 16777619u;
    }
    return h;
}

/* ---- the times ---- */

static inline uint64_t now_ns(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000u + (uint64_t)t.tv_nsec;
}

static double clock_ns;             /* what a reading of the clock takes */

static void clock_cost(void) {
    uint64_t t0 = now_ns(), t = t0;
    int i;
    for (i = 0; i < 100000; i++) {
        t = now_ns();
    }
    clock_ns = (double)(t - t0) / 100000;
}

enum { P_ARM, P_FIQ, P_CHANNELS, P_LAST, P_N };
enum { FMT_PCM16, FMT_PCM8, FMT_ADPCM, FMTS };
/* a channel's kind: its path (AICA_PATH_SLOW with the filter, an LFO, both, or neither), its samples */
#define KINDS ((AICA_PATHS + 3) * FMTS)
static const char* const path_name[AICA_PATHS + 3] = {
    "plain, one gain", "plain, envelope", "quick, one gain", "quick, envelope",
    "a sample at a time", "the filter", "an LFO", "the filter and an LFO"
};
static const char* const fmt_name[FMTS] = { "PCM16", "PCM8", "ADPCM" };

static int timing;                  /* 1 the parts, 2 the channels too */
static int at_last;
static uint64_t t_last, readings;
static uint64_t part_ns[P_N], kind_ns[KINDS], kind_n[KINDS], sends_n, fiqs, chunks, mixes, actives, active_most;

static void perf(int at) {
    uint64_t t;
    int part;
    if (at >= AICA_PERF_CHANNEL) {
        const PARAMS* p = &par[at - AICA_PERF_CHANNEL];
        int path = aica_perf_path, k;
        if (timing < 2) {
            return;
        }
        if (path == AICA_PATH_SLOW) {
            path += (!(p->lpoff || !filter_on) ? 1 : 0) + (p->plfos || p->alfos ? 2 : 0);
        }
        k = path * FMTS + (p->pcms < 2 ? p->pcms : FMT_ADPCM);
        t = now_ns();
        readings++;
        kind_ns[k] += t - t_last;
        kind_n[k]++;
        sends_n += p->gs != 0 && mixs_on;
        part_ns[P_CHANNELS] += t - t_last;
        t_last = t;
        return;
    }
    t = now_ns();
    readings++;
    part = at_last == AICA_PERF_FIQ ? P_FIQ : at_last == AICA_PERF_ARM_END || at_last == AICA_PERF_LAZY ? P_CHANNELS :
           at_last == AICA_PERF_MIX_END ? P_LAST : P_ARM;
    if (at_last >= 0) {
        part_ns[part] += t - t_last;
    }
    chunks += at == AICA_PERF_CHUNK;
    if (at == AICA_PERF_MIX_END) {
        mixes++;
        actives += last_active;
        active_most = last_active > active_most ? last_active : active_most;
    }
    fiqs += at == AICA_PERF_FIQ;
    t_last = t;
    at_last = at;
}

static int by_size(const void* a, const void* b) {
    double x = *(const double*)a, y = *(const double*)b;
    return x < y ? -1 : x > y;
}

/* the median, the value 95 % stay under, the largest and the mean of n values, in ms from ns */
static void spread(double* v, int n, char* text, size_t size) {
    double sum = 0;
    int i;
    for (i = 0; i < n; i++) {
        sum += v[i];
    }
    qsort(v, (size_t)n, sizeof v[0], by_size);
    snprintf(text, size, "median %.3f, 95 %% %.3f, most %.3f, mean %.3f ms", v[n / 2] / 1e6, v[n * 95 / 100] / 1e6,
             v[n - 1] / 1e6, sum / n / 1e6);
}

/* ---- the sound CPU's instructions by place ---- */

#define PCS 0x4000                  /* words of the driver's code */
static int counting;
static uint32_t pc_n[2][PCS];       /* in the main loop, in the FIQ's handler */
static uint64_t pc_all[2];

static int counted_run(int cycles) {
    int n = 0;
    if (!counting) {
        return whole_run(cycles);
    }
    while (n < cycles) {
        uint32_t pc = arm7_pc() >> 2;
        int fiq = arm7_fiq_line() != 0;
        int ran = whole_run(1);
        pc_n[fiq][pc < PCS ? pc : PCS - 1]++;
        pc_all[fiq]++;
        n += ran;
        if (ran <= 0) {
            break;
        }
    }
    return n;
}

static int counted_fiq(int cycles) {
    return whole_fiq(cycles);       /* the handler as a whole: its instructions aren't seen */
}

static void pcs_say(int frames) {
    int k, a, b;
    for (k = 0; k < 2; k++) {
        int places = 0;
        for (a = 0; a < PCS; a++) {
            places += pc_n[k][a] != 0;
        }
        say("  %s: %.0f instructions a frame at %d places", k ? "with the FIQ's line up" : "the main loop",
            (double)pc_all[k] / frames, places);
        for (a = 0; a < PCS; a = b) {
            uint64_t sum = 0;
            for (b = a; b < PCS && pc_n[k][b]; b++) {
                sum += pc_n[k][b];
            }
            if (b > a && (double)sum / frames >= 20) {
                say("    %05X-%05X %8.0f a frame", a * 4, b * 4, (double)sum / frames);
            }
            b += b == a;
        }
    }
}

/* ---- the sound CPU's writes to the registers ---- */

static uint64_t wr_reg[0x80 / 4], wr_other[4], wr_runs[9], wr_chunks[2];
static int wr_now, wr_run;

static void wrote(uint32_t off, uint32_t v, uint32_t mask) {
    (void)v, (void)mask;
    if (off < 0x2000) {
        wr_reg[(off & 0x7F) >> 2]++;
        wr_now++;
    } else {
        wr_other[off < 0x2800 ? 0 : off < 0x3000 ? (off == 0x280C ? 1 : 2) : 3]++;
        wr_now += off < 0x2800 || off >= 0x3000 || off == 0x2800;
    }
}

static void wrote_chunk(int at) {
    if (at != AICA_PERF_ARM_END) {
        return;
    }
    wr_chunks[wr_now != 0]++;
    if (wr_now) {
        wr_runs[wr_run < 8 ? wr_run : 8]++;
        wr_run = 0;
    } else {
        wr_run++;
    }
    wr_now = 0;
}

static void writes_say(int frames) {
    char text[512];
    int i, n = 0;
    for (i = 0; i < 0x80 / 4; i++) {
        if (wr_reg[i]) {
            n += snprintf(text + n, sizeof text - (size_t)n, " %02X: %.1f", i * 4, (double)wr_reg[i] / frames);
        }
    }
    say("  a frame, to the channels' registers:%s", text);
    say("  to the DSP's outputs %.1f, to 280C %.1f, to the rest of 28xx and 2Dxx %.1f, to the DSP %.1f",
        (double)wr_other[0] / frames, (double)wr_other[1] / frames, (double)wr_other[2] / frames,
        (double)wr_other[3] / frames);
    say("  chunks with a write that changes the mix %.1f a frame, without %.1f; the chunks without before one, 0 to 8 "
        "and more: %.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f", (double)wr_chunks[1] / frames,
        (double)wr_chunks[0] / frames, (double)wr_runs[0] / frames, (double)wr_runs[1] / frames,
        (double)wr_runs[2] / frames, (double)wr_runs[3] / frames, (double)wr_runs[4] / frames,
        (double)wr_runs[5] / frames, (double)wr_runs[6] / frames, (double)wr_runs[7] / frames,
        (double)wr_runs[8] / frames);
}

/* ---- the sound CPU's stores into the RAM, against what the channels and the DSP read of it ---- */

static uint64_t st_page[0x800], st_all, st_over;
static uint32_t st_low = ~0u, st_high;

#ifdef ARM7_CENSUS
static uint64_t ld_page[0x800], ld_ring;
static uint32_t ring_low = ~0u, ring_high;
extern void (*arm7_census_load)(uint32_t a);

/* a load from the RAM: counted by its page, and whether it reads the DSP's memory */
static void loaded(uint32_t a) {
    uint32_t ring = (reg16(0x2804) & 0xFFF) << 11;
    ld_page[a >> 12 & 0x7FF]++;
    if (dsp_on && dsp_last && dsp_mem) {
        ld_ring += a - ring < (dsp_mem & 2 ? 0x20000 : 16384u << ((reg16(0x2804) >> 13) & 3));
        ring_low = ring < ring_low ? ring : ring_low;
        ring_high = ring > ring_high ? ring : ring_high;
    }
}
#endif

static void stored(uint32_t a, uint32_t from, uint32_t size) {
    st_page[a >> 12 & 0x7FF]++;
    st_all++;
    st_over += a - from < size;
    st_low = from < st_low ? from : st_low;
    st_high = a > st_high ? a : st_high;
}

static void stores_say(int frames) {
    int i, j;
    say("  %.0f stores a frame, the highest at %06lX; the lowest address the channels or the DSP read: %06lX; "
        "stores into what was read then: %.3f a frame", (double)st_all / frames, (unsigned long)st_high,
        (unsigned long)st_low, (double)st_over / frames);
    for (i = 0; i < 0x800; i = j) {
        uint64_t n = 0;
        for (j = i; j < 0x800 && (st_page[j] != 0) == (st_page[i] != 0); j++) {
            n += st_page[j];
        }
        if (n) {
            say("    %06X-%06X %8.1f a frame", i << 12, (j << 12) - 1, (double)n / frames);
        }
    }
#ifdef ARM7_CENSUS
    say("  loads from the DSP's memory (rings from %06lX to %06lX): %lu in all; loads by where they read:",
        (unsigned long)ring_low, (unsigned long)ring_high, (unsigned long)ld_ring);
    for (i = 0; i < 0x800; i = j) {
        uint64_t n = 0;
        for (j = i; j < 0x800 && (ld_page[j] != 0) == (ld_page[i] != 0); j++) {
            n += ld_page[j];
        }
        if (n) {
            say("    %06X-%06X %8.1f a frame", i << 12, (j << 12) - 1, (double)n / frames);
        }
    }
#endif
}

/* ---- the DSP's program as it stands ---- */

static void dsp_say(void) {
    static const char* const flag[16] = { "TWT", "XSEL", "IWT", "TABLE", "MWT", "MRD", "EWT", "ADRL", "FRCL", "YRL",
                                          "NEGB", "ZERO", "BSEL", "NOFL", "ADREB", "NXADR" };
    int s, k;
    say("  the DSP: %d steps, ring at %06lX, %u words", dsp_last, (unsigned long)(reg16(0x2804) & 0xFFF) << 11,
        8192u << ((reg16(0x2804) >> 13) & 3));
    for (s = 0; s < dsp_last; s++) {
        const DSP_STEP* p = &prog[s];
        char text[160];
        int n = 0;
        for (k = 0; k < 16; k++) {
            if (p->f >> k & 1) {
                n += snprintf(text + n, sizeof text - (size_t)n, " %s", flag[k]);
            }
        }
        text[n] = 0;
        say("    %2d: tra %02X twa %02X ira %02X iwa %02X ewa %X shift %d ysel %d coef %5d madrs %04X%s", s, p->tra,
            p->twa, p->ira, p->iwa, p->ewa, p->shift, p->ysel, p->coef, p->madrs, text);
    }
}

/* ---- the processor's counters ---- */

#ifdef __linux__
#define COUNTERS 4
static const struct {
    const char* name;
    uint32_t type;
    uint64_t config;
} counter[COUNTERS] = {
    { "cycles", PERF_TYPE_HARDWARE, PERF_COUNT_HW_CPU_CYCLES },
    { "instructions", PERF_TYPE_HARDWARE, PERF_COUNT_HW_INSTRUCTIONS },
    { "data cache misses", PERF_TYPE_HW_CACHE,
      PERF_COUNT_HW_CACHE_L1D | PERF_COUNT_HW_CACHE_OP_READ << 8 | PERF_COUNT_HW_CACHE_RESULT_MISS << 16 },
    { "branches missed", PERF_TYPE_HARDWARE, PERF_COUNT_HW_BRANCH_MISSES },
};
static int counter_fd[COUNTERS];

static void counters_open(void) {
    int i;
    for (i = 0; i < COUNTERS; i++) {
        struct perf_event_attr a;
        memset(&a, 0, sizeof a);
        a.type = counter[i].type;
        a.size = sizeof a;
        a.config = counter[i].config;
        a.disabled = 1;
        a.exclude_kernel = 1;
        a.exclude_hv = 1;
        counter_fd[i] = (int)syscall(SYS_perf_event_open, &a, 0, -1, -1, 0);
    }
}

static void counters_run(int on) {
    int i;
    for (i = 0; i < COUNTERS; i++) {
        if (counter_fd[i] >= 0) {
            ioctl(counter_fd[i], on ? PERF_EVENT_IOC_ENABLE : PERF_EVENT_IOC_DISABLE, 0);
        }
    }
}

static void counters_say(int frames) {
    char text[256];
    int i, n = 0;
    for (i = 0; i < COUNTERS; i++) {
        uint64_t v = 0;
        if (counter_fd[i] >= 0 && read(counter_fd[i], &v, 8) == 8) {
            n += snprintf(text + n, sizeof text - (size_t)n, "%s%s %.0f", n ? ", " : "", counter[i].name,
                          (double)v / frames);
        }
    }
    say("  a frame: %s", n ? text : "the processor's counters can't be read");
}
#else
static void counters_open(void) {
}

static void counters_run(int on) {
    (void)on;
}

static void counters_say(int frames) {
    (void)frames;
}
#endif

/* ---- mister_audio.c's queue: a frame's samples at the output's rate ---- */

#define OUT_RATE 48000
static int64_t rs_pos;
static int16_t rs_last[2];

static int resample(const int16_t* in, int n, double stretch, int16_t* out) {
    int64_t step = (int64_t)(4294967296.0 * SND_RATE / (OUT_RATE * (1.0 + stretch)));
    int o = 0;
    while (o < 2048) {
        int i = (int)(rs_pos >> 32), c;
        int32_t f = (int32_t)((uint32_t)rs_pos >> 17);
        if (i >= n) {
            break;
        }
        for (c = 0; c < 2; c++) {
            int32_t a = i == 0 ? rs_last[c] : in[(i - 1) * 2 + c], b = in[i * 2 + c];
            out[o * 2 + c] = (int16_t)(a + (((b - a) * f + 16384) >> 15));
        }
        o++;
        rs_pos += step;
    }
    rs_pos -= (int64_t)n << 32;
    rs_last[0] = in[(n - 1) * 2];
    rs_last[1] = in[(n - 1) * 2 + 1];
    return o;
}

/* ---- where=US: the place the processor is at, by a timer's signal ---- */

#if defined(__linux__) && defined(__arm__)
#include <signal.h>
#include <sys/time.h>
#include <ucontext.h>
#define WHERE_MAX (1 << 18)
static uint32_t* where_pc;
static volatile int where_n;
int main(int argc, char** argv);

static void where_tick(int sig, siginfo_t* info, void* context) {
    (void)sig, (void)info;
    if (where_n < WHERE_MAX) {
        where_pc[where_n++] = (uint32_t)((ucontext_t*)context)->uc_mcontext.arm_pc;
    }
}

static void where_run(int on) {
    struct itimerval t = { { 0, 0 }, { 0, 0 } };
    if (!where_us) {
        return;
    }
    if (on && where_pc == NULL) {
        struct sigaction a;
        where_pc = malloc(WHERE_MAX * sizeof where_pc[0]);
        memset(where_pc, 0, WHERE_MAX * sizeof where_pc[0]);
        memset(&a, 0, sizeof a);
        a.sa_sigaction = where_tick;
        a.sa_flags = SA_SIGINFO | SA_RESTART;
        sigaction(SIGALRM, &a, NULL);
    }
    if (on) {
        t.it_value.tv_usec = t.it_interval.tv_usec = where_us;
    }
    setitimer(ITIMER_REAL, &t, NULL);
}

static int by_pc(const void* a, const void* b) {
    uint32_t x = *(const uint32_t*)a, y = *(const uint32_t*)b;
    return x < y ? -1 : x > y;
}

/* the places with how often each was seen, and the program's own maps to tell them by */
static void where_say(void) {
    char line[256];
    FILE* maps;
    int i, k;
    if (!where_us || where_pc == NULL) {
        return;
    }
    say("  where: %d looks, %d us apart; main at %p, the translated code %s", where_n, where_us, (void*)(uintptr_t)main,
        "in the maps' nameless rwx lines");
    qsort(where_pc, (size_t)where_n, sizeof where_pc[0], by_pc);
    for (i = 0; i < where_n; i = k) {
        for (k = i; k < where_n && where_pc[k] == where_pc[i]; k++) {
        }
        say("  W %08lX %d", (unsigned long)where_pc[i], k - i);
    }
    if ((maps = fopen("/proc/self/maps", "r")) != NULL) {
        while (fgets(line, sizeof line, maps) != NULL) {
            if (strstr(line, "r-xp") != NULL || strstr(line, "rwxp") != NULL) {
                line[strcspn(line, "\n")] = 0;
                say("  M %s", line);
            }
        }
        fclose(maps);
    }
}
#else
static void where_run(int on) {
    (void)on;
}

static void where_say(void) {
}
#endif

/* ---- a mode: the frames up to `to` ---- */

/* the caches filled with something else */
static void cold(void) {
    static uint8_t* other;
    static int size;
    int i;
    if (size != cold_kb * 1024) {
        size = cold_kb * 1024;
        other = realloc(other, (size_t)size);
        memset(other, 0, (size_t)size);
    }
    for (i = 0; i < size; i += 32) {
        other[i]++;
    }
}

/* the frames in the record from here to the game's frame `to`, not made */
static int frames_to(uint32_t to) {
    size_t at = rec_at;
    int n = 0;
    while (at + 8 <= rec_size) {
        uint32_t what = word(at);
        if (what == SND_REC_FRAME) {
            if (word(at + 12) >= to) {
                break;
            }
            n++;
            at += 16;
        } else {
            at += what == SND_REC_RAM ? 12 + word(at + 8) : what == SND_REC_REG ? 12 : 8;
        }
    }
    return n;
}

static void run_mode(char* mode, uint32_t to) {
    static int16_t out48[2 * 2048];
    char* opt = strchr(mode, ':');
    char text[160];
    uint32_t n, sum, game, all = 2166136261u;
    uint64_t cycles0, was[P_N];
    double* frame_ns;
    double* part[P_N];
    int frames = 0, max, wrong = 0, r, i, k, resampling;
    FILE* out = NULL;
    while (opt != NULL) {           /* its own settings */
        char* next = strchr(opt + 1, ':');
        if (next != NULL) {
            *next = 0;
        }
        if (!setting(opt + 1)) {
            say("%s: no setting %s", mode, opt + 1);
            return;
        }
        if (next != NULL) {
            *next = ':';
        }
        opt = next;
    }
    timing = !strncmp(mode, "parts", 5) ? 1 : !strncmp(mode, "kinds", 5) ? 2 : 0;
    resampling = !strncmp(mode, "resample", 8);
    counting = !strncmp(mode, "pcs", 3);
    if (!strncmp(mode, "writes", 6)) {
        aica_write_log = wrote;
    }
    if (!strncmp(mode, "stores", 6)) {
        aica_perf_store = stored;
        aica_set_lazy(1);
#ifdef ARM7_CENSUS
        arm7_census_load = loaded;
#endif
    }
    max = frames_to(to);
    if (max < 2) {
        say("%s: no frames", mode);
        return;
    }
    frame_ns = malloc((size_t)max * sizeof frame_ns[0]);
    for (i = 0; i < P_N; i++) {
        part[i] = malloc((size_t)max * sizeof part[i][0]);
    }
    if (out_path != NULL) {
        out = fopen(out_path, "wb");
    }
    aica_perf = timing ? perf : aica_write_log != NULL ? wrote_chunk : NULL;
    memset(aica_perf_src, 0, sizeof aica_perf_src);
    memset(aica_perf_kept, 0, sizeof aica_perf_kept);
    memset(aica_perf_lazy, 0, sizeof aica_perf_lazy);
    cycles0 = arm7_cycles();
    if (!timing && !resampling) {
        counters_open();
        counters_run(1);
    }
    where_run(1);
    while (frames < max && (r = step(1, &n, &sum, &game)) >= 0) {
        uint64_t t0, t1, reads = readings;
        if (r != 2) {
            continue;
        }
        memcpy(was, part_ns, sizeof was);
        at_last = -1;
        if (cold_kb) {
            cold();
        }
#ifdef __linux__
        if (pace_us) {                  /* asleep until the frame's turn, as the game's thread is */
            static struct timespec due;
            if (due.tv_sec == 0) {
                clock_gettime(CLOCK_MONOTONIC, &due);
            }
            due.tv_nsec += pace_us * 1000L;
            due.tv_sec += due.tv_nsec / 1000000000L;
            due.tv_nsec %= 1000000000L;
            clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &due, NULL);
        }
#endif
        t0 = now_ns();
        aica_render_with(frame_buf, (int)n, with_add ? silence : NULL);
        t1 = now_ns();
        if (timing) {
            part_ns[P_LAST] += t1 - t_last;
        }
        all = sum_of(frame_buf, n, all);
        wrong += sum_of(frame_buf, n, 2166136261u) != sum;
        if (resampling) {
            int o;
            t0 = now_ns();
            o = resample(frame_buf, (int)n, 0.001, out48);
            t1 = now_ns();
            all = sum_of(out48, (uint32_t)o, all);
        } else if (out != NULL) {
            fwrite(frame_buf, 4, n, out);
        }
        frame_ns[frames] = (double)(t1 - t0) - (double)(readings - reads) * clock_ns;
        for (i = 0; i < P_N; i++) {
            part[i][frames] = (double)(part_ns[i] - was[i]);
        }
        frames++;
    }
    counters_run(0);
    where_run(0);
    spread(frame_ns, frames, text, sizeof text);
    say("%s: %d frames, %s; samples %08lX, %s", mode, frames, text, (unsigned long)all,
        wrong ? "NOT the record's" : "the record's");
    if (wrong) {
        say("  %d frames differ from the record", wrong);
    }
    where_say();
#if defined(ARM7_JIT) && defined(CVS2_PROF)
    say("  the translators, a frame: %.1f entries from C (%.1f refused), %.1f instructions left to the interpreter; in all "
        "%lu blocks made, %lu made again, %lu links, %lu compactions, %lu resets",
        (double)arm7_jit_stats.entries / frames, (double)arm7_jit_stats.refused / frames,
        (double)arm7_jit_stats.steps / frames, (unsigned long)arm7_jit_stats.made, (unsigned long)arm7_jit_stats.remade,
        (unsigned long)arm7_jit_stats.links, (unsigned long)arm7_jit_stats.compactions,
        (unsigned long)arm7_jit_stats.resets);
    {   /* the places most often left to the interpreter */
        extern uint32_t arm7_jit_step_at[0x4000];
        int k, a;
        for (k = 0; k < 24; k++) {
            int best = 0;
            uint32_t op;
            for (a = 1; a < 0x4000; a++) {
                best = arm7_jit_step_at[a] > arm7_jit_step_at[best] ? a : best;
            }
            if (arm7_jit_step_at[best] == 0) {
                break;
            }
            memcpy(&op, aica_ram + best * 4, 4);
            say("    %05X %08lX %7.1f a frame", best * 4, (unsigned long)op, (double)arm7_jit_step_at[best] / frames);
            arm7_jit_step_at[best] = 0;
        }
    }
#endif
    if (counting) {
        pcs_say(frames);
    }
    if (aica_write_log != NULL) {
        writes_say(frames);
    }
    if (aica_perf_store != NULL) {
        stores_say(frames);
    }
    if (!strncmp(mode, "dsp", 3)) {
        dsp_say();
    }
    if (!timing && !resampling) {
#ifdef AICA_DSP_JIT
        say("  a frame: %.0f cycles of the sound CPU; the DSP %d steps, %s (%u words)",
            (double)(arm7_cycles() - cycles0) / frames, dsp_on ? dsp_last : 0,
            dsp_fast ? "translated" : "not translated", dsp_words);
#else
        say("  a frame: %.0f cycles of the sound CPU; the DSP %d steps, no translator in this build",
            (double)(arm7_cycles() - cycles0) / frames, dsp_on ? dsp_last : 0);
#endif
        counters_say(frames);
    }
    if (timing) {
        static const char* const name[P_N] = { "sound CPU", "its FIQ", "channels", "DSP and last mix" };
        say("  a frame: %.1f chunks, %.1f FIQs, %.1f channels sounding (%d at most); a reading of the clock %.0f ns, "
            "%.0f a frame, taken off the frame but not off the parts",
            (double)chunks / frames, (double)fiqs / frames, mixes ? (double)actives / mixes : 0, (int)active_most,
            clock_ns, (double)readings / frames);
        if (lazy) {
            say("  lazy, a frame: %.1f stretches, %.1f cut short and %.1f at their first chunk (%.2f unwatched), %.1f "
                "channels made early, %.1f other spans, %.1f chunk by chunk", (double)mixes / frames,
                (double)aica_perf_lazy[AICA_LAZY_CUT] / frames, (double)aica_perf_lazy[AICA_LAZY_CUT_0] / frames,
                (double)aica_perf_lazy[AICA_LAZY_UNWATCHED] / frames,
                (double)aica_perf_lazy[AICA_LAZY_EARLY] / frames, (double)aica_perf_lazy[AICA_LAZY_SPAN] / frames,
                (double)aica_perf_lazy[AICA_LAZY_PIECES] / frames);
        }
        for (i = 0; i < P_N; i++) {
            spread(part[i], frames, text, sizeof text);
            say("  %-17s %s", name[i], text);
        }
    }
    for (k = 0; timing == 2 && k < KINDS; k++) {
        if (kind_n[k]) {
            say("  %-22s %-5s %7.1f spans a frame, %7.1f us a frame, %5.0f ns a span less the clock", path_name[k / FMTS],
                fmt_name[k % FMTS], (double)kind_n[k] / frames, (double)kind_ns[k] / frames / 1e3,
                (double)kind_ns[k] / kind_n[k] - clock_ns);
        }
    }
    if (timing == 2) {
        say("  a frame, the quick ways: %.0f samples out; read of the sources: %.0f PCM, %.0f ADPCM for the first time "
            "and %.0f again after a loop's end, %.0f ADPCM of the long kind",
            (double)aica_perf_src[AICA_SRC_OUT] / frames, (double)aica_perf_src[AICA_SRC_PCM] / frames,
            (double)aica_perf_src[AICA_SRC_ADPCM] / frames, (double)aica_perf_src[AICA_SRC_ADPCM_AGAIN] / frames,
            (double)aica_perf_src[AICA_SRC_ADPCM_LONG] / frames);
        say("  of those out: %.0f silent (gain 0), %.0f at full gain, %.0f each its own gain; %.0f to the DSP only, %.0f to "
            "the mix only, %.0f with both pans the same; %.0f at a whole step",
            (double)aica_perf_src[AICA_SRC_G0] / frames, (double)aica_perf_src[AICA_SRC_G1] / frames,
            (double)aica_perf_src[AICA_SRC_EACH] / frames, (double)aica_perf_src[AICA_SRC_DSP_ONLY] / frames,
            (double)aica_perf_src[AICA_SRC_MIX_ONLY] / frames, (double)aica_perf_src[AICA_SRC_CENTRE] / frames,
            (double)aica_perf_src[AICA_SRC_WHOLE] / frames);
        say("  %.1f spans a frame of channels sent to the DSP", (double)sends_n / frames);
        say("  ADPCM kept: %.0f samples a frame taken, %.0f decoded and kept, %.0f decoded without; begun anew %lu "
            "times, all let go %lu times; %lu KB in use",
            (double)aica_perf_kept[AICA_KEPT_TAKEN] / frames, (double)aica_perf_kept[AICA_KEPT_MADE] / frames,
            (double)aica_perf_kept[AICA_KEPT_NOT] / frames, aica_perf_kept[AICA_KEPT_ANEW],
            aica_perf_kept[AICA_KEPT_CLEARS], aica_perf_kept[AICA_KEPT_WORDS] / 512);
    }
    if (out != NULL) {
        fclose(out);
    }
    if (ram_path != NULL && (out = fopen(ram_path, "wb")) != NULL) {
        fwrite(aica_ram, 1, 0x10000, out);
        fclose(out);
    }
    fflush(stdout);
}

/* ---- loops: which effects and voices sound until they are stopped ---- */

static void ask(uint32_t r) {
    int i;
    for (i = 0; i < 4096 && ram_word(ring_next) != 0; i++) {
        aica_run_cpu(2048);
    }
    memcpy(aica_ram + ring_next, &r, 4);
    ring_next = ring_next + 4 == RING_END ? RING : ring_next + 4;
}

/* so many frames made; the channels that sounded in any of them, a bit each */
static uint64_t hear(int frames) {
    uint64_t on = 0;
    int i, c;
    for (i = 0; i < frames; i++) {
        aica_render_with(frame_buf, 735 + (i & 1), with_add ? silence : NULL);
        for (c = 0; c < 64; c++) {
            on |= (uint64_t)(ch_on[c] != 0) << c;
        }
    }
    return on;
}

static void loops_mode(void) {
    enum { SECOND = 60, LONG = 90 * SECOND, ALL_OFF = 0x0100A0, SE_OFF = 0x0300A0, PORT_OFF = 0x1100A0 };
    uint64_t base;
    uint32_t scan = ring_next;
    size_t at;
    int f, no, c;
    /* the rest of the record only for its requests */
    for (at = rec_at; at + 8 <= rec_size;) {
        uint32_t what = word(at);
        if (what == SND_REC_RAM) {
            ring_seen(&scan, word(at + 4), word(at + 8), rec + at + 12, 0);
            at += 12 + word(at + 8);
        } else {
            if (what == SND_REC_FRAME) {
                ring_frame = word(at + 12);
            }
            at += what == SND_REC_FRAME ? 16 : what == SND_REC_REG ? 12 : 8;
        }
    }
    /* a scene's and a stage's own are tried whether the record asks for one or not */
    for (c = 0x30A9; c <= 0x40A9; c += 0x1000) {
        for (f = 0; f < families && family[f].request != (uint32_t)c; f++) {
        }
        if (f == families && families < FAMILIES) {
            family[families++].request = (uint32_t)c;
        }
    }
    {   /* the packs' ids as the game left them for the driver, a port each (snd_nl.c's MB_PORT_ID) */
        char line[160];
        int len = 0;
        for (c = 0; c < 10; c++) {
            len += snprintf(line + len, sizeof line - (size_t)len, " %lX", (unsigned long)ram_word(0x60 + (uint32_t)c * 4));
        }
        say("loops: the ports' packs by id:%s", line);
    }
    ask(ALL_OFF);
    hear(3 * SECOND);
    base = hear(SECOND);
    say("loops: %d kinds of request in the record; after 'all sound off' %d channels still sound", families,
        __builtin_popcountll(base));
    for (f = 0; f < families; f++) {
        int sounded = 0, looped = 0, longest = 0, longest_no = 0, loop_no = -1;
        for (no = 0; no < 128; no++) {
            uint32_t r = family[f].request + ((uint32_t)no << 16);
            uint64_t on;
            int t = 0, quiet = 0;
            ask(r);
            if ((hear(SECOND / 2) & ~base) == 0) {
                continue;               /* no such sound */
            }
            sounded++;
            for (t = SECOND / 2; t < LONG && quiet < 2 * SECOND; t += 10) {
                quiet = hear(10) & ~base ? 0 : quiet + 10;
            }
            if (quiet >= 2 * SECOND) {
                if (t - quiet > longest) {
                    longest = t - quiet, longest_no = no;
                }
                continue;
            }
            looped++;
            loop_no = loop_no < 0 ? no : loop_no;
            on = hear(1) & ~base;
            say("  %08lX sounds on after %d s%s:", (unsigned long)r, LONG / SECOND,
                family[f].used[no] ? " (asked for in this record)" : "");
            for (c = 0; c < 64; c++) {
                if (on >> c & 1) {
                    uint32_t w0 = reg[c * 0x80] | (uint32_t)reg[c * 0x80 + 1] << 8;
                    say("    channel %d: %s, %s, envelope %d", c, w0 & 0x200 ? "its sample loops" : "no loop in the sample",
                        (w0 >> 7 & 3) == 0 ? "PCM16" : (w0 >> 7 & 3) == 1 ? "PCM8" : "ADPCM", ch[c].eg_state);
                }
            }
            ask(r);                     /* asked for again: more channels? */
            say("    asked for again: %d channels, %d before", __builtin_popcountll(hear(SECOND / 2) & ~base),
                __builtin_popcountll(on));
            for (c = 0; c < 8 && on; c++) {     /* 'port sound off' for each bank in turn, 10 s each */
                ask(PORT_OFF + ((uint32_t)c << 24));
                for (t = 0; t < 10 * SECOND && on; t += 10) {
                    on = hear(10) & ~base;
                }
                if (!on) {
                    say("    'port sound off' of bank %d (%08lX) stops it, in %.1f s", c,
                        (unsigned long)(PORT_OFF + ((uint32_t)c << 24)), t / (double)SECOND);
                }
            }
            if (on) {
                ask(SE_OFF);
                on = (hear(2 * SECOND), hear(SECOND / 2)) & ~base;
                say("    'all effects off': %s", on ? "still sounds" : "stops it");
            }
            if (on) {
                ask(ALL_OFF);
                on = (hear(2 * SECOND), hear(SECOND / 2)) & ~base;
                say("    'all sound off': %s", on ? "still sounds" : "stops it");
            }
        }
        if (sounded) {      /* which bank's 'port sound off' cuts this kind: its longest sound, each bank in turn */
            uint32_t r = family[f].request + ((uint32_t)(loop_no >= 0 ? loop_no : longest_no) << 16);
            char line[256];
            int len = 0;
            for (c = 0; c < 8; c++) {
                int t;
                ask(ALL_OFF);
                hear(2 * SECOND);
                ask(r);
                hear(SECOND / 4);
                ask(PORT_OFF + ((uint32_t)c << 24));
                for (t = 0; t < 12 * SECOND && (hear(5) & ~base); t += 5) {
                }
                len += snprintf(line + len, sizeof line - (size_t)len, " %d: %.1f", c, t / (double)SECOND);
            }
            ask(ALL_OFF);
            hear(2 * SECOND);
            say("  %08lX, quiet so many seconds after 'port sound off' of bank%s (12.0: not)", (unsigned long)r, line);
        }
        for (no = c = 0; no < 128; no++) {
            c += family[f].used[no];
        }
        say("  %08lX: %d of 128 numbers sound, %d until stopped; the longest of the others %.1f s (number %d); the record "
            "asks for %d of them, in the game's frames %lu to %lu", (unsigned long)family[f].request, sounded, looped,
            longest / (double)SECOND, longest_no, c, (unsigned long)family[f].first, (unsigned long)family[f].last);
    }
    fflush(stdout);
}

static int is_mode(const char* a) {
    static const char* const name[] = { "total", "parts", "kinds", "resample", "pcs", "writes", "stores", "dsp", "loops" };
    size_t i;
    for (i = 0; i < sizeof name / sizeof name[0]; i++) {
        size_t n = strlen(name[i]);
        if (!strncmp(a, name[i], n) && (a[n] == 0 || a[n] == ':')) {
            return 1;
        }
    }
    return 0;
}

int main(int argc, char** argv) {
    uint32_t from, to, n, sum, game, version, size;
    uint64_t t0;
    int i, frames = 0, modes = 0;
    FILE* f;
    if (argc < 5 || (f = fopen(argv[1], "rb")) == NULL) {
        say("usage: snd_bench REC FROM TO [NAME=VALUE...] MODE[:NAME=VALUE...]...");
        return 2;
    }
    setvbuf(stdout, NULL, _IOLBF, 0);
    fseek(f, 0, SEEK_END);
    rec_size = (size_t)ftell(f);
    fseek(f, 0, SEEK_SET);
    rec = malloc(rec_size);
    if (rec == NULL || fread(rec, 1, rec_size, f) != rec_size || rec_size < 8 || memcmp(rec, "SREC\1\0\0", 8)) {
        say("%s: no record", argv[1]);
        return 1;
    }
    fclose(f);
    rec_at = 8;
    from = (uint32_t)strtoul(argv[2], NULL, 0);
    to = (uint32_t)strtoul(argv[3], NULL, 0);
    for (i = 4; i < argc; i++) {
        if (is_mode(argv[i])) {
            modes++;
        } else if (!setting(argv[i]) || whole_n == 32) {
            say("no setting or mode %s", argv[i]);
            return 2;
        } else {
            whole[whole_n++] = argv[i];
        }
    }
#ifdef __linux__
    if (pin_cpu >= 0) {
        cpu_set_t set;
        CPU_ZERO(&set);
        CPU_SET(pin_cpu, &set);
        if (sched_setaffinity(0, sizeof set, &set)) {
            say("core %d: not set", pin_cpu);
        }
    }
    if (fifo > 0) {
        struct sched_param sp = { .sched_priority = fifo };
        if (sched_setscheduler(0, SCHED_FIFO, &sp)) {
            say("SCHED_FIFO %d: not set", fifo);
        }
    }
#endif
    clock_cost();
    t0 = now_ns();
    for (;;) {                      /* up to the first frame to measure */
        int r;
        if (rec_at + 16 <= rec_size && word(rec_at) == SND_REC_FRAME && word(rec_at + 12) >= from) {
            break;
        }
        if ((r = step(1, &n, &sum, &game)) < 0) {
            say("the record ends at the game's frame %lu", (unsigned long)game);
            return 1;
        }
        if (r == 2) {
            aica_render_with(frame_buf, (int)n, with_add ? silence : NULL);
            frames++;
        }
    }
    memcpy(&size, aica_ram + 0x54, 4);
    memcpy(&version, aica_ram + 0xC4, 4);
    say("%d frames before in %.1f s; the driver: version %lX, %lu bytes", frames, (double)(now_ns() - t0) / 1e9,
        (unsigned long)version, (unsigned long)size);
    for (i = 4; i < argc; i++) {
        if (!is_mode(argv[i])) {
            continue;
        }
#ifdef __linux__
        {
            pid_t pid;
            fflush(stdout);
            if ((pid = fork()) == 0) {
                if (!strncmp(argv[i], "loops", 5)) {
                    loops_mode();
                    _exit(0);
                }
                run_mode(argv[i], to);
                _exit(0);
            }
            waitpid(pid, NULL, 0);
        }
#else
        if (!strncmp(argv[i], "loops", 5)) {
            loops_mode();
            break;
        }
        run_mode(argv[i], to);
        if (modes > 1) {
            say("no fork here: the first mode only");
        }
        break;
#endif
    }
    return 0;
}
