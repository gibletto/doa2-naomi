/*
 * prof.c  See prof.h. Fixed arrays, nothing written inside a frame, nothing asked of the system but the clock and,
 * once a frame, what it took from the thread. Only reads the game's stage and fighters; the log has no paths, names or
 * addresses in it
 */

#ifdef __linux__
#define _GNU_SOURCE             /* RUSAGE_THREAD */
#include <sys/resource.h>
#endif

#include "prof.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "naomi_host.h"

#if defined(__i386__) || defined(__x86_64__)
#include <x86intrin.h>
#endif

#define KEPT 7200               /* frames: two minutes */
#define SLOWEST 16
#define FRAME_MS 16.683
#define LATE_MS (FRAME_MS * 1.5)
#define DETAIL_US 20.0          /* what the detail's clock reads may take, over the frames between */
#define LOAD_BYTES 0x40000      /* a frame that read this much off the cartridge is a load */

/* the parts' names, and how far they are set in */
static const struct {
    const char* name;
    int in, detail;
} parts[PZ_COUNT] = {
    [PZ_FRAME] = { "frame", 0, 0 },         [PZ_GAME] = { "game", 1, 0 },
    [PZ_FIGHT] = { "fight", 2, 0 },         [PZ_BONES] = { "bones", 2, 0 },
    [PZ_DRAW_PL] = { "draw_pl", 2, 0 },     [PZ_DRAW_STG] = { "draw_stg", 2, 0 },
    [PZ_DRAW_HUD] = { "draw_hud", 2, 0 },   [PZ_NL_OBJ] = { "models", 2, 1 },
    [PZ_NLG_PRE] = { "strips", 3, 1 },      [PZ_NLG_TURN] = { "turn", 3, 1 },
    [PZ_NLG_FIND] = { "find", 3, 1 },       [PZ_NLG_LIGHT] = { "light", 3, 1 },
    [PZ_NLG_PUT] = { "put", 3, 1 },         [PZ_NL_TEX] = { "textures", 2, 0 },
    [PZ_ROM_READ] = { "cartridge", 2, 0 },  [PZ_SND_PACK] = { "sound_packs", 2, 0 },
    [PZ_SND_SYNC] = { "sound_wait", 2, 0 },
    [PZ_READBACK] = { "readback", 2, 0 },
    [PZ_PRESENT] = { "present", 2, 0 },     [PZ_GPU_WAIT] = { "gpu_wait", 1, 0 },
    [PZ_VBLANK] = { "vblank", 1, 0 },       [PZ_SND_FRAME] = { "sound", 1, 0 },
    [PZ_LATE] = { "drawing", 1, 0 },        [PZ_LATE_WAIT] = { "drawing_wait", 1, 0 },
    [PZ_CORE] = { "core", 1, 0 },           [PZ_CORE_DRAW] = { "core_draw", 1, 0 },
    [PZ_DELAY] = { "delay", 1, 0 },          [PZ_PADS] = { "pads_age", 1, 0 },
};

static const char* const counts[PC_COUNT] = {
    "groups", "strips_in", "tris_in", "verts_in", "strips_op", "strips_pt", "strips_tr", "tris_op", "tris_pt", "tris_tr",
    "verts_op", "verts_pt", "verts_tr", "bytes_op", "bytes_pt", "bytes_tr", "drawn_op", "drawn_pt", "drawn_tr", "tex_bytes",
    "rom_bytes", "verts_turned", "faults", "pushed_off",
    "behind", "held",
};

typedef struct {
    uint32_t frame;
    uint32_t ticks[PZ_COUNT];
    uint32_t count[PC_COUNT];
    int8_t stage, p1, p2;
    uint8_t detail;
} FRAME;

int prof_on, prof_detail;
uint32_t prof_counts[PC_COUNT];

static uint32_t sums[PZ_COUNT], sums_last[PZ_COUNT];
static uint32_t reads;                  /* of the clock, by the game's thread in this frame */
static FRAME kept[KEPT], slow[SLOWEST], loaded[SLOWEST];    /* the slowest; the same of those with a load */
static unsigned nkept, nslow, nloaded;           /* kept[nkept % KEPT] is the next */
static uint32_t frame_from;
static int wanted, begun;               /* prof_on's next value; frame_from is a frame's end */
static unsigned total, late, over, loads;
static double reads_all;                /* the clock's reads over total frames */
static double tick_us = 0.001, read_us;
static int every = 1;                   /* the detailed frames: one in so many */
static int task_part = -1;
static uint32_t task_from;
static char line[160];
static struct {
    char key[24], text[120];
} notes[8];

static uint64_t now_ns(void) {
#ifdef _WIN32
    return host_clock_us() * 1000;
#else
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000u + (uint64_t)t.tv_nsec;
#endif
}

uint32_t prof_clock(void) {
#if defined(__i386__) || defined(__x86_64__)
    return (uint32_t)(__rdtsc() >> 4);
#else
    return (uint32_t)now_ns();
#endif
}

/* a tick's length and a read's, once */
static void calibrate(void) {
    static int done;
    uint32_t a, b = 0;
    uint64_t t0;
    int i;
    if (done) {
        return;
    }
    done = 1;
#if defined(__i386__) || defined(__x86_64__)
    t0 = now_ns();
    a = prof_clock();
    while (now_ns() - t0 < 5000000) {
    }
    b = prof_clock();
    tick_us = (double)(now_ns() - t0) / 1000.0 / (double)(b - a);
#endif
    (void)t0;
    a = prof_clock();
    for (i = 0; i < 1000; i++) {
        b = prof_clock();
    }
    read_us = (double)(b - a) * tick_us / 1000.0;
}

void prof_add(int part, uint32_t ticks) {
    sums[part] += ticks;
    reads += 2;                         /* the sound's thread may take one of these away: it is only a guide */
}

uint32_t prof_step(int part, uint32_t from) {
    uint32_t now = prof_clock();
    sums[part] += now - from;
    reads++;
    return now;
}

void prof_task(int part) {
    uint32_t now;
    if (part == task_part) {
        return;
    }
    now = prof_clock();
    reads++;
    if (task_part >= 0) {
        sums[task_part] += now - task_from;
    }
    task_part = part, task_from = now;
}

void prof_us(int part, double us) {
    if (prof_on && us > 0) {
        sums[part] += (uint32_t)(us / tick_us);
    }
}

void prof_set(int on) {
    wanted = on < 0 ? 0 : on > 2 ? 2 : on;
    if (wanted) {
        calibrate();
    }
    if (!begun) {
        prof_on = wanted;
    }
}

static int fronted;                     /* a front end has begun it, and ends its frames */

/* for a front end that doesn't know of it yet: with DOA2_PROF set, from the board's frame, the log at the exit */
void prof_board_frame(void) {
    static int asked;
    if (fronted) {
        return;
    }
    if (!asked) {
        asked = 1;
        if (getenv("DOA2_PROF") != NULL) {
            prof_init();
            atexit(prof_write);
        }
        fronted = 0;
    }
    prof_frame();
}

void prof_init(void) {
    const char *e = getenv("DOA2_PROF"), *c = config_get("profile");
    fronted = 1;
    prof_set(e != NULL && *e != '\0' ? strcmp(e, "0") == 0 ? 0 : strcmp(e, "2") == 0 ? 2 : 1
             : c == NULL ? 0 : strcmp(c, "line") == 0 ? 2 : strcmp(c, "log") == 0 ? 1 : 0);
}

void prof_note(const char* key, const char* text) {
    int i;
    for (i = 0; i < 8 && notes[i].key[0] != '\0' && strcmp(notes[i].key, key) != 0; i++) {
    }
    if (i < 8) {
        snprintf(notes[i].key, sizeof notes[i].key, "%s", key);
        snprintf(notes[i].text, sizeof notes[i].text, "%s", text);
    }
}

static double us(const FRAME* f, int part) {
    return f->ticks[part] * tick_us;
}

/* without its waits */
static double work(const FRAME* f) {
    double t = us(f, PZ_FRAME) - us(f, PZ_VBLANK) - us(f, PZ_GPU_WAIT);
    return t > 0 ? t : 0;
}

/* ---- the numbers of some frames ---- */

static int by_size(const void* a, const void* b) {
    double x = *(const double*)a, y = *(const double*)b;
    return (x > y) - (x < y);
}

typedef struct {
    double mid, p95, worst;
    int n;
} NUMBERS;

static NUMBERS numbers(double* v, int n) {
    NUMBERS r = { 0, 0, 0, n };
    if (n > 0) {
        qsort(v, (size_t)n, sizeof *v, by_size);
        r.mid = v[n / 2], r.p95 = v[n * 95 / 100], r.worst = v[n - 1];
    }
    return r;
}

/* a part's, in ms, over the frames kept from FROM, N of them; part -1: the work */
static NUMBERS over_frames(int part, unsigned from, unsigned n) {
    static double v[KEPT];
    unsigned i;
    int m = 0;
    for (i = from; i < from + n; i++) {
        const FRAME* f = &kept[i % KEPT];
        if (part < 0 || !parts[part].detail || f->detail) {
            v[m++] = (part < 0 ? work(f) : us(f, part)) / 1000.0;
        }
    }
    return numbers(v, m);
}

static unsigned first_kept(void) {
    return nkept > KEPT ? nkept - KEPT : 0;
}

double prof_median(int part, double* p95, double* worst) {
    NUMBERS r = over_frames(part, first_kept(), nkept - first_kept());
    if (p95 != NULL) {
        *p95 = r.p95;
    }
    if (worst != NULL) {
        *worst = r.worst;
    }
    return r.mid;
}

void prof_forget(void) {
    nkept = nslow = nloaded = total = late = over = loads = 0, reads_all = 0;
}

double prof_read_us(void) {
    calibrate();
    return read_us;
}

const char* prof_line(void) {
    return prof_on == 2 && line[0] != '\0' ? line : NULL;
}

static void make_line(void) {
    unsigned from = nkept - 60;
    NUMBERS f = over_frames(PZ_FRAME, from, 60), w = over_frames(-1, from, 60), p = over_frames(PZ_PRESENT, from, 60);
    NUMBERS c = over_frames(PZ_CORE, from, 60);
    char core[40] = "";
    if (c.worst > 0) {
        snprintf(core, sizeof core, "  core %.1f", c.mid);
    }
    snprintf(line, sizeof line, "%.1f fps  work %.1f (%.1f)  present %.1f%s  late %u", f.mid > 0 ? 1000.0 / f.mid : 0, w.mid,
             w.worst, p.mid, core, late);
}

/* ---- a frame's end ---- */

/* f among the slowest by its work */
static void rank(FRAME* list, unsigned* n, const FRAME* f) {
    double w = work(f);
    int i;
    if (*n == SLOWEST && w <= work(&list[SLOWEST - 1])) {
        return;
    }
    for (i = (int)(*n < SLOWEST ? (*n)++ : SLOWEST - 1); i > 0 && w > work(&list[i - 1]); i--) {
        list[i] = list[i - 1];
    }
    list[i] = *f;
}

void prof_break(void) {
    begun = 0;
}

/* what the system took from the game's thread since the last call */
static void system_counts(void) {
#ifdef __linux__
    static struct rusage last;
    struct rusage r;
    if (getrusage(RUSAGE_THREAD, &r) == 0) {
        prof_counts[PC_FAULTS] = (uint32_t)(r.ru_majflt - last.ru_majflt);
        prof_counts[PC_PUSHED] = (uint32_t)(r.ru_nivcsw - last.ru_nivcsw);
        last = r;
    }
#endif
}

void prof_frame(void) {
    uint32_t now;
    FRAME* f;
    int i, stage, p1, p2;
    if (!prof_on) {
        prof_on = wanted;
        begun = 0;
        if (!prof_on) {
            return;
        }
    }
    now = prof_clock();
    system_counts();
    prof_task(-1);
    if (!begun) {                       /* the first: only the start of the next */
        begun = 1;
        memcpy(sums_last, sums, sizeof sums);
        memset(prof_counts, 0, sizeof prof_counts);
        frame_from = now, reads = 0;
        return;
    }
    f = &kept[nkept % KEPT];
    f->frame = naomi_frames();
    for (i = 0; i < PZ_COUNT; i++) {
        uint32_t s = sums[i];
        f->ticks[i] = s - sums_last[i];
        sums_last[i] = s;
    }
    f->ticks[PZ_FRAME] = now - frame_from;
    frame_from = now;
    memcpy(f->count, prof_counts, sizeof f->count);
    memset(prof_counts, 0, sizeof prof_counts);
    host_scene(&stage, &p1, &p2);
    if (f->ticks[PZ_DRAW_PL] == 0) {
        p1 = p2 = -1;                   /* no fighters drawn */
    }
    f->stage = (int8_t)stage, f->p1 = (int8_t)p1, f->p2 = (int8_t)p2;
    f->detail = (uint8_t)prof_detail;
    if (prof_detail) {
        every = (int)(reads * read_us / DETAIL_US) + 1;
    }
    reads_all += reads, reads = 0;
    nkept++, total++;
    prof_detail = nkept % (unsigned)every == 0;
    if (f->count[PC_ROM_BYTES] >= LOAD_BYTES) {
        loads++;
        rank(loaded, &nloaded, f);
    } else {
        late += us(f, PZ_FRAME) > LATE_MS * 1000;
        over += work(f) > FRAME_MS * 1000;
        rank(slow, &nslow, f);
    }
    if (prof_on == 2 && nkept >= 60 && nkept % 60 == 0) {
        make_line();
    }
    if (wanted != prof_on) {
        prof_on = wanted;
        prof_detail = prof_detail && prof_on;
        begun = begun && prof_on;
    }
}

/* ---- the log ---- */

static const char* fighter(int n) {
    static const char* const names[] = {
        "Zack", "Tina", "Jann Lee", "Ein", "Hayabusa", "Kasumi", "Gen Fu", "Helena", "Leon", "Bass", "Helena's mother", "Raidou",
        "Leifang", "Ayane", "young Bass", "India", "Roland", "Tengu", "18", "19", "20", "21", "22"
    };
    return n >= 0 && n < (int)(sizeof names / sizeof names[0]) ? names[n] : "-";
}

static void frame_row(FILE* o, const FRAME* f) {
    int i;
    fprintf(o, "%u %d %d %d", (unsigned)f->frame, f->stage, f->p1, f->p2);
    for (i = 0; i < PZ_COUNT; i++) {
        if (parts[i].detail && !f->detail) {
            fprintf(o, " -");
        } else {
            fprintf(o, " %.0f", us(f, i));
        }
    }
    for (i = 0; i < PC_COUNT; i++) {
        fprintf(o, " %u", (unsigned)f->count[i]);
    }
    fprintf(o, "\n");
}

static void head_row(FILE* o) {
    int i;
    fprintf(o, "n stage p1 p2");
    for (i = 0; i < PZ_COUNT; i++) {
        fprintf(o, " %s", parts[i].name);
    }
    for (i = 0; i < PC_COUNT; i++) {
        fprintf(o, " %s", counts[i]);
    }
    fprintf(o, "\n");
}

static void number_row(FILE* o, const char* name, int in, NUMBERS r) {
    char s[40];
    snprintf(s, sizeof s, "%*s%s", in * 2, "", name);
    fprintf(o, "%-18s %8.2f %8.2f %8.2f %8d\n", s, r.mid, r.p95, r.worst, r.n);
}

static void write_scenes(FILE* o, unsigned from, unsigned n) {
    unsigned i, k, a = from, much, slow;
    fprintf(o, "\nScenes, in their order: frames; the work's median, 95th percentile and worst, ms; with more than 16.5 ms; late\n");
    for (i = from + 1; i <= from + n; i++) {
        const FRAME *f = &kept[a % KEPT], *g = &kept[i % KEPT];
        NUMBERS r;
        if (i < from + n && g->stage == f->stage && g->p1 == f->p1 && g->p2 == f->p2) {
            continue;
        }
        r = over_frames(-1, a, i - a);
        for (k = a, much = slow = 0; k < i; k++) {
            much += work(&kept[k % KEPT]) > 16500;
            slow += us(&kept[k % KEPT], PZ_FRAME) > LATE_MS * 1000;
        }
        fprintf(o, "stage %d, %s, %s: %u; %.2f %.2f %.2f; %u; %u\n", f->stage, fighter(f->p1), fighter(f->p2), i - a, r.mid, r.p95, r.worst,
                much, slow);
        a = i;
    }
}

void prof_write(void) {
    const char* e = getenv("DOA2_PROF");
    const char* name = e != NULL && strcmp(e, "0") != 0 && strcmp(e, "1") != 0 && strcmp(e, "2") != 0 && *e != '\0'
                           ? e : host_save_path("doa2-profile.txt");
    unsigned from = first_kept(), n = nkept - from, i;
    FILE* o;
    int k;
    if (n == 0 || name == NULL || (o = fopen(name, "w")) == NULL) {
        return;
    }
    fprintf(o, "Dead or Alive 2, a profile, %s, %s\n",
#ifdef DOA2_BUILD
            DOA2_BUILD,
#else
            "?",
#endif
#if defined(CVS2_MISTER)
            "MiSTer"
#elif defined(_WIN32)
            "Windows"
#else
            "Linux"
#endif
    );
    for (k = 0; k < 8 && notes[k].key[0] != '\0'; k++) {
        fprintf(o, "%s: %s\n", notes[k].key, notes[k].text);
    }
    fprintf(o, "%u frames: %u late (over %.1f ms), %u with more than %.2f ms of work; %u with a load, not among these\n", total, late,
            LATE_MS, over, FRAME_MS, loads);
    fprintf(o, "a read of the clock takes %.3f us, %.0f a frame, %.3f ms; one frame in %d has the models' parts\n", read_us,
            reads_all / total, reads_all / total * read_us / 1000, every);
    fprintf(o, "\nThe last %u frames, ms. A part is set in under the one it is in; work is the frame less gpu_wait and vblank.\n", n);
    fprintf(o, "%-18s %8s %8s %8s %8s\n", "", "median", "95 %", "worst", "frames");
    number_row(o, "work", 0, over_frames(-1, from, n));
    for (k = 0; k < PZ_COUNT; k++) {
        NUMBERS r = over_frames(k, from, n);
        if (r.worst > 0) {
            number_row(o, parts[k].name, parts[k].in, r);
        }
    }
    fprintf(o, "\n%-18s %8s %8s %8s\n", "a frame's", "median", "95 %", "worst");
    for (k = 0; k < PC_COUNT; k++) {
        static double v[KEPT];
        NUMBERS r;
        for (i = 0; i < n; i++) {
            v[i] = kept[(from + i) % KEPT].count[k];
        }
        r = numbers(v, (int)n);
        if (r.worst > 0) {
            fprintf(o, "%-18s %8.0f %8.0f %8.0f\n", counts[k], r.mid, r.p95, r.worst);
        }
    }
    write_scenes(o, from, n);
    fprintf(o, "\nBy the second, ms: the first frame; the frame's median, 95th percentile and worst; the work's; the core's; late\n");
    for (i = 0; i + 60 <= n; i += 60) {
        NUMBERS f = over_frames(PZ_FRAME, from + i, 60), w = over_frames(-1, from + i, 60), c = over_frames(PZ_CORE, from + i, 60);
        unsigned j, l = 0;
        for (j = 0; j < 60; j++) {
            l += us(&kept[(from + i + j) % KEPT], PZ_FRAME) > LATE_MS * 1000;
        }
        fprintf(o, "%u  %.2f %.2f %.2f  %.2f %.2f %.2f  %.2f %.2f %.2f  %u\n", (unsigned)kept[(from + i) % KEPT].frame, f.mid, f.p95,
                f.worst, w.mid, w.p95, w.worst, c.mid, c.p95, c.worst, l);
    }
    fprintf(o, "\nThe %u with the most work, us\n", nslow);
    head_row(o);
    for (i = 0; i < nslow; i++) {
        frame_row(o, &slow[i]);
    }
    fprintf(o, "\nThe %u longest loads, us\n", nloaded);
    head_row(o);
    for (i = 0; i < nloaded; i++) {
        frame_row(o, &loaded[i]);
    }
    if (getenv("DOA2_PROF_ALL") != NULL) {
        fprintf(o, "\nAll %u frames, us\n", n);
        head_row(o);
        for (i = from; i < from + n; i++) {
            frame_row(o, &kept[i % KEPT]);
        }
    }
    fprintf(o, "\nThe last frames, us\n");
    head_row(o);
    for (i = n > 600 ? n - 600 : 0; i < n; i++) {
        frame_row(o, &kept[(from + i) % KEPT]);
    }
    fclose(o);
    host_log("profile: %u frames written", n);
}
