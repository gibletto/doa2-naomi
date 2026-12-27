/*
 * vr2_bench.c  What the MiSTer takes for a frame on Pinedra GPU SPEC VR2, measured on frames saved by a counting build:
 *
 *   vr2_bench cpu FILE...     groups_N.bin: the vertex loops, C and NEON, and the largest difference between them
 *   vr2_bench write FILE...   groups_N.bin: the same loops writing straight into the core's memory, or into the cache
 *                             and then copied; and the plain speed of both
 *   vr2_bench core FILE...    tadump_N.bin: the core's own time for the frame, and its picture beside the file (.raw)
 *   vr2_bench loop FILE...    groups_N.bin: where the NEON loop's time goes: its output thrown away, its sources only read,
 *                             the caches warm, and the processor's own counters
 *   vr2_bench two FILE...     groups_N.bin: the same loop on the ARM's second core, and shared between both
 *   vr2_bench vary FILE...    tadump_N.bin: the core's time for the frame with one thing changed at a time (vr2_vary.h),
 *                             each one's picture beside the file
 *   vr2_bench parts FILE...   tadump_N.bin: what each sixteenth of the opaque strips takes
 *   vr2_bench quads FILE...   the core's prices by quads of our own: by the layer, the tile, the triangle, the texture's size
 *   vr2_bench pair FILE...    tadump_N.bin: frames sent one behind the other; PND_VR2_STREAM=1: read while they are sent
 *   vr2_bench soak FILE...    tadump_N.bin: the frame thousands of times, to see whether the core ever stands still;
 *                             SOAK_SECONDS=N for each way it is sent (soak's own comments). A core that does has to be loaded again, or worse
 *   vr2_bench periods FILE... tadump_N.bin: the same for some of vary's changes: what each is worth in the game
 *   vr2_bench read            a picture read back from the core's memory, and written as a 16-bit texture
 *
 * cpu, loop and two need no core. The loops are nl_obj.c's own, which is included here.
 */

#define _GNU_SOURCE
#include <fcntl.h>
#include <math.h>
#include <pthread.h>
#include <sched.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include <linux/perf_event.h>

static double now_us(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1e6 + t.tv_nsec / 1e3;
}

#include "../nl/nl_obj.c"
#include "mister_joy.h"
#include "mister_reset.h"
#include "rd_list.h"
#include "vr2.h"
#include "vr2_vary.h"

/* what nl_obj.c's loops and nl_param.c read of the rest of the library */
MTX nl_xm;
uint8_t stg_no[2];
float nl_objput_param[12], nl_fade_color[3], nl_fade_color_offset[3], nl_specular_tbl[32][128], nl_satu_threshold[2];
float nl_global_ambient[4];
uint32_t nl_or_GP[2];
NLLIGHT nl_light[16];
void (*nl_objput_vtx_mode)(void);
NL_TEX nl_tex[NL_MAX_TEX];
static RD_FRAME frame0;
RD_FRAME* rd_frame = &frame0;
RD_FOG rd_fog;
uint32_t rd_palette[1024];
int rd_shadow = 256, rd_discard;

const RD_TEXTURE* nl_tex_find(uint32_t tcw) {
    (void)tcw;
    return NULL;
}

void rd_strip(const RD_STATE* s, const RD_VTX* v, int n) {
    (void)s, (void)v, (void)n;
}

void nl_ta_block(int list, const uint32_t* w) {
    (void)list, (void)w;
}

void host_log(const char* format, ...) {
    va_list a;
    va_start(a, format);
    vfprintf(stderr, format, a);
    va_end(a);
    fputc('\n', stderr);
}

/* and prof.c */
unsigned naomi_frames(void) {
    return 0;
}

uint64_t host_clock_us(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000 + (uint64_t)t.tv_nsec / 1000;
}

const char* config_get(const char* key) {
    (void)key;
    return NULL;
}

const char* host_save_path(const char* name) {
    (void)name;
    return NULL;
}

/* only the drawing's thread asks for it, which the bench doesn't start */
void host_float_mode_game(void) {
}

void host_scene(int* stage, int* p1, int* p2) {
    *stage = *p1 = *p2 = 0;
}

static uint8_t* load(const char* name, uint32_t* size) {
    FILE* f = fopen(name, "rb");
    uint8_t* d;
    long n;
    if (f == NULL) {
        perror(name);
        exit(1);
    }
    fseek(f, 0, SEEK_END), n = ftell(f), fseek(f, 0, SEEK_SET);
    d = aligned_alloc(64, ((size_t)n + 127) & ~(size_t)63);
    if (d == NULL || fread(d, 1, (size_t)n, f) != (size_t)n) {
        fprintf(stderr, "%s: not read\n", name);
        exit(1);
    }
    fclose(f);
    *size = (uint32_t)n;
    return d;
}

/* ---- a frame's groups ---- */

static uint8_t* groups;

static void load_groups(const char* name) {
    uint32_t size, at = 4, magic;
    keep_any = 1;
    forget_all();
    free(groups);
    groups = load(name, &size);
    memcpy(&magic, groups, 4);
    if (magic != NL_BENCH_MAGIC) {
        fprintf(stderr, "%s: not a frame's groups\n", name);
        exit(1);
    }
    for (;;) {
        uint32_t bytes;
        memcpy(&bytes, groups + at, 4);
        if (bytes == 0) {
            break;
        }
        at += (uint32_t)sizeof(NL_BENCH_GROUP) + bytes;
    }
    at += 4;
    memcpy(nl_specular_tbl, groups + at, sizeof nl_specular_tbl), at += sizeof nl_specular_tbl;
    memcpy(nl_light, groups + at, sizeof nl_light), at += sizeof nl_light;
    memcpy(nl_global_ambient, groups + at, sizeof nl_global_ambient);
    memcpy(lites.ambient, &nl_global_ambient[1], sizeof lites.ambient);
    for (at = 0; at < 16; at++) {
        lite_of(&nl_light[at], &lites.l[at]);
    }
}

/* the group at *at sent, *at at the next; 0 at the end */
static int send_group(uint32_t* at) {
    NL_BENCH_GROUP b;
    PUT p;
    memcpy(&b.bytes, groups + *at, 4);
    if (b.bytes == 0) {
        return 0;
    }
    memcpy(&b, groups + *at, sizeof b);
    memset(&p, 0, sizeof p);
    p.g = (const GROUP*)(groups + *at + sizeof b);
    memcpy(&cam, b.xm, sizeof b.xm);
    p.lites = &lites;
    p.near_w = b.near_w, p.ambient = b.ambient, p.trnsl = b.trnsl, p.lit_ambient = b.lit_ambient;
    memcpy(p.light, b.light, 12), memcpy(p.specular, b.specular, 12), memcpy(p.box, b.box, 16);
    memcpy(face, b.face, 16), memcpy(face_offset, b.face_offset, 16);
    memcpy(set.fade, b.fade, 12), memcpy(set.satu, b.satu_threshold, 8);
    p.lights = b.lights, set.or_gp[0] = b.gp0;
    p.ml = b.ml, p.satu = b.satu, p.shade = b.shade, p.cut = b.cut, p.boxed = b.boxed;
    set.vtx_mode = b.mode == 0 ? NULL : b.mode == 2 ? nlObjPut_vtxcolbridge_spd_ofst_x : nlObjPut_vtxcolbridge_spd_x;
    p.head.list = b.list;
    memcpy(p.head.w, b.head, 32);
    send_runs(&p, (const uint8_t*)p.g + 80);
    *at += (uint32_t)sizeof b + b.bytes;
    return 1;
}

static void send_frame(void) {
    uint32_t at = 4;
    nl_param_begin();
    while (send_group(&at)) {
    }
}

static int by_size(const void* a, const void* b) {
    double x = *(const double*)a, y = *(const double*)b;
    return (x > y) - (x < y);
}

#define TIMES 101
typedef struct {
    double mid, worst;
} TIME;

static TIME median(double* t) {
    TIME r;
    qsort(t, TIMES, sizeof *t, by_size);
    r.mid = t[TIMES / 2] / 1000.0, r.worst = t[TIMES - 1] / 1000.0;
    return r;
}

static TIME timed(void (*f)(void)) {
    double t[TIMES];
    int i;
    f();
    for (i = 0; i < TIMES; i++) {
        double t0 = now_us();
        f();
        t[i] = now_us() - t0;
    }
    return median(t);
}

static void neon(int on) {
#ifdef NL_NEON
    nl_neon = on;
#else
    (void)on;
#endif
}

static uint32_t sent(void) {
    uint32_t n, sum = 0;
    int i;
    for (i = 0; i < NL_LISTS; i++) {
        nl_param_list(i, &n);
        sum += n;
    }
    return sum;
}

/* group by group: C's parameters and NEON's */
static void compare(void) {
    static uint8_t keep[0x200000];
    uint32_t at = 4, n, i;
    int list, other = 0, ngroup = 0, k;
    double place_most = 0, depth_most = 0, texel_most = 0, count = 0, places_same = 0;
    int level_most = 0;
    uint32_t c_bytes = 0, neon_bytes = 0;
    for (;;) {
        uint32_t from = at, len[NL_LISTS], m = 0;
        neon(0), nl_param_begin();
        if (!send_group(&at)) {
            break;
        }
        c_bytes += sent();
        ngroup++;
        for (list = 0; list < NL_LISTS; list++) {
            const uint8_t* d = nl_param_list(list, &len[list]);
            memcpy(keep + m, d, len[list]), m += len[list];
        }
        at = from;
        neon(1), nl_param_begin(), send_group(&at);
        neon_bytes += sent();
        for (list = 0, m = 0; list < NL_LISTS; m += len[list++]) {
            const uint8_t* d = nl_param_list(list, &n);
            if (n != len[list]) {
                other++;
                continue;
            }
            for (i = 0; i < n; i += 32) {
                NL_TV a, b;
                memcpy(&a, keep + m + i, 32), memcpy(&b, d + i, 32);
                if (a.pcw >> 29 != 7) {
                    continue;
                }
                count++;
                places_same += memcmp(&a, &b, 32) == 0;
                place_most = fmax(place_most, fmax(fabs((double)a.x - b.x), fabs((double)a.y - b.y)));
                depth_most = fmax(depth_most, fabs((double)a.z - b.z) / fabs(a.z));
                texel_most = fmax(texel_most, fmax(fabs((double)a.u - b.u), fabs((double)a.v - b.v)));
                for (k = 0; k < 32; k += 8) {
                    level_most = (int)fmax(level_most, abs((int)(a.base >> k & 255) - (int)(b.base >> k & 255)));
                    level_most = (int)fmax(level_most, abs((int)(a.offset >> k & 255) - (int)(b.offset >> k & 255)));
                }
            }
        }
    }
    printf("  %d groups, %.0f vertices sent, %.0f the same to the bit; at most %.6f of a pixel, %.2g of a depth, %g of a "
           "texel's place and %d of a colour's 255 levels apart; %d groups with other strips left out; %u bytes sent by C, %u by NEON\n",
           ngroup, count, places_same, place_most, depth_most, texel_most, level_most, other, (unsigned)c_bytes, (unsigned)neon_bytes);
}

static void cpu(const char* name) {
    TIME c, v;
    int i;
    load_groups(name);
    printf("%s\n", name);
    neon(0), c = timed(send_frame);
    neon(1), v = timed(send_frame);
    printf("  C %.2f ms (worst %.2f), NEON %.2f ms (worst %.2f), %u KB\n", c.mid, c.worst, v.mid, v.worst, (unsigned)sent() / 1024);
    /* the game's own profile (prof.h), every frame in detail */
    prof_set(1);
    prof_frame();
    prof_forget();
    for (i = 0; i < 40; i++) {
        prof_detail = 1;
        send_frame();
        prof_frame();
    }
    printf("  by the profile, NEON, its clock reads of %.2f us in them: a frame %.2f ms, strips %.2f, turn "
           "%.2f, find %.2f, light %.2f, put %.2f\n", prof_read_us(),
           prof_median(PZ_FRAME, NULL, NULL), prof_median(PZ_NLG_PRE, NULL, NULL), prof_median(PZ_NLG_TURN, NULL, NULL),
           prof_median(PZ_NLG_FIND, NULL, NULL), prof_median(PZ_NLG_LIGHT, NULL, NULL), prof_median(PZ_NLG_PUT, NULL, NULL));
    prof_detail = 0;
    memset(prof_counts, 0, sizeof prof_counts);
    send_frame();
    printf("  %u strips; %u of the groups' own vertices turned\n", (unsigned)prof_counts[PC_STRIPS_IN],
           (unsigned)prof_counts[PC_VERTS_TURNED]);
    prof_frame();
    v = timed(send_frame);
    printf("  the profile on, no frame in detail: %.2f ms\n", v.mid);
    prof_set(0), prof_frame();
    compare();
}

/* ---- where the loop's time goes ---- */

static int times_over, thrown_away;

/* each group times_over times in a row; thrown away: always into the same few cache lines */
static void send_over(void) {
    uint32_t at = 4, from;
    int i, more = 1;
    nl_param_begin();
    while (more) {
        from = at;
        for (i = 0; i < times_over; i++) {
            at = from;
            if (thrown_away) {
                nl_param_begin();
            }
            more = send_group(&at);
        }
    }
}

static uint32_t groups_end;
static volatile uint32_t sum_out;

/* a word of each of the sources' cache lines, in their order */
static void read_lines(void) {
    uint32_t i, sum = 0;
    for (i = 0; i < groups_end; i += 32) {
        sum += *(const uint32_t*)(groups + i);
    }
    sum_out = sum;
}

static void read_lines_ahead(void) {
    uint32_t i, sum = 0;
    for (i = 0; i < groups_end; i += 32) {
        __builtin_prefetch(groups + i + 256);
        sum += *(const uint32_t*)(groups + i);
    }
    sum_out = sum;
}

/* the runs' heads and the vertices' flags, the way to the next */
static struct {
    unsigned groups, runs, own, again, triangles, lit_groups, colored_groups, cut_groups, two_sided;
} walked;

static void walk(void) {
    uint32_t at = 4;
    memset(&walked, 0, sizeof walked);
    for (;;) {
        NL_BENCH_GROUP b;
        const GROUP* g;
        const uint8_t* p;
        memcpy(&b.bytes, groups + at, 4);
        if (b.bytes == 0) {
            break;
        }
        memcpy(&b, groups + at, sizeof b);
        g = (const GROUP*)(groups + at + sizeof b);
        walked.groups++, walked.cut_groups += b.cut || b.boxed;
        walked.lit_groups += g->shade != -3, walked.colored_groups += g->shade == -3;
        for (p = (const uint8_t*)g + 80;;) {
            int32_t head[2], flag;
            int n;
            memcpy(head, p, 8);
            if (head[0] <= 0) {
                break;
            }
            p += 8;
            n = head[0] >> 3 & 1 ? head[1] * 3 : head[1];
            walked.runs++, walked.triangles += (unsigned)(head[0] >> 3 & 1 ? head[1] : n - 2), walked.two_sided += (head[0] & 3) < 2;
            for (; n > 0; n--) {
                memcpy(&flag, p, 4);
                walked.own += flag & 1, walked.again += !(flag & 1);
                p += flag & 1 ? 32 : 8;
            }
        }
        at += (uint32_t)sizeof b + b.bytes;
    }
}

/* the Cortex-A9's events, four at a time with its cycles */
static const struct {
    uint32_t event;
    const char* name;
} events[] = {
    { 0x68, "instructions" }, { 0x04, "data accesses" }, { 0x03, "data lines not in L1" }, { 0x61, "cycles waiting for data" },
    { 0x05, "data pages not in the TLB" }, { 0x01, "code lines not in L1" }, { 0x60, "cycles waiting for code" },
    { 0x10, "branches guessed wrong" }, { 0x12, "branches" }, { 0x66, "cycles with nothing issued" }, { 0x73, "VFP instructions" },
    { 0x74, "NEON instructions" }, { 0x81, "cycles waiting at a prefetch" }, { 0x82, "cycles waiting at a full store buffer" },
    { 0x62, "cycles waiting for a page" }, { 0x65, "lines from the other core" },
};
#define EVENTS (int)(sizeof events / sizeof events[0])

static int counter(uint32_t type, uint64_t config, int group) {
    struct perf_event_attr a;
    memset(&a, 0, sizeof a);
    a.size = sizeof a, a.type = type, a.config = config, a.disabled = group < 0;
    return (int)syscall(SYS_perf_event_open, &a, 0, -1, group, 0);
}

static void counted(const char* what, void (*f)(void), int per) {
    int i, k, n;
    printf("  %s, by the processor's counters, thousands a frame:", what);
    for (i = 0; i < EVENTS; i += 4) {
        int fd[5];
        uint64_t v;
        fd[0] = counter(PERF_TYPE_HARDWARE, PERF_COUNT_HW_CPU_CYCLES, -1);
        if (fd[0] < 0) {
            printf(" none here\n");
            return;
        }
        for (k = 0; k < 4; k++) {
            fd[k + 1] = i + k < EVENTS ? counter(PERF_TYPE_RAW, events[i + k].event, fd[0]) : -1;
        }
        f();
        ioctl(fd[0], PERF_EVENT_IOC_RESET, PERF_IOC_FLAG_GROUP);
        ioctl(fd[0], PERF_EVENT_IOC_ENABLE, PERF_IOC_FLAG_GROUP);
        for (n = 0; n < 10; n++) {
            f();
        }
        ioctl(fd[0], PERF_EVENT_IOC_DISABLE, PERF_IOC_FLAG_GROUP);
        for (k = i == 0 ? 0 : 1; k < 5; k++) {
            if (fd[k] >= 0 && read(fd[k], &v, 8) == 8) {
                printf("%s %.0f %s", k + i > 0 ? "," : "", (double)v / 1e4 / per, k == 0 ? "cycles" : events[i + k - 1].name);
            }
        }
        for (k = 0; k < 5; k++) {
            if (fd[k] >= 0) {
                close(fd[k]);
            }
        }
    }
    printf("\n");
}

/* denormals as 0 and default NaNs, for the scalar sums */
static void run_fast(int on) {
#ifdef __arm__
    uint32_t c;
    __asm__ volatile("vmrs %0, fpscr" : "=r"(c));
    c = on ? c | 3u << 24 : c & ~(3u << 24);
    __asm__ volatile("vmsr fpscr, %0" : : "r"(c));
#else
    (void)on;
#endif
}

static void loop(const char* name) {
    TIME t1, t8, a;
    uint32_t at = 4;
    load_groups(name);
    while (memcpy(&groups_end, groups + at, 4), groups_end != 0) {
        at += (uint32_t)sizeof(NL_BENCH_GROUP) + groups_end;
    }
    groups_end = at;
    neon(1);
    walk(), send_frame();
    printf("%s: %u KB, %u groups (%u lit, %u with their own colours, %u that may cross the near limit), %u runs (%u two-sided), "
           "%u vertices and %u of them used again, %u triangles; %u KB sent\n",
           name, groups_end / 1024, walked.groups, walked.lit_groups, walked.colored_groups, walked.cut_groups, walked.runs,
           walked.two_sided, walked.own, walked.again, walked.triangles, (unsigned)sent() / 1024);
#define SAY(what, t) (a = (t), printf("  %-46s %6.2f ms, worst %.2f\n", what, a.mid, a.worst))
    SAY("the loop", timed(send_frame));
    times_over = 1, thrown_away = 1;
    SAY("its output thrown away", t1 = timed(send_over));
    times_over = 5;
    t8 = timed(send_over);
    printf("  %-46s %6.2f ms\n", "the same, sources and tables in the caches", (t8.mid - t1.mid) / 4);
    times_over = 1;
    run_fast(1);
    SAY("denormals as 0", timed(send_frame));
    run_fast(0);
    SAY("the way through the runs only", timed(walk));
    SAY("a word of each of the sources' lines", timed(read_lines));
    SAY("the same with prefetches 8 lines ahead", timed(read_lines_ahead));
    neon(0);
    SAY("the loop in C", timed(send_frame));
    times_over = 5;
    t1 = timed(send_over);
    printf("  %-46s %6.2f ms\n", "in C, five times over, a time", t1.mid / 5);
    neon(1);
#undef SAY
    counted("the loop", send_frame, 1);
    counted("five times over, a time", send_over, 5);
}

/* ---- the core ---- */

static double core_mhz;                /* as the core tells it (clocks); 0: it doesn't */

#define TA_AT 0x36000000u               /* the kit's area for a frame's parameters */
#define FB_AT 0x30000000u

static uint8_t* cached[NL_LISTS];
static uint8_t* straight;

static void send_copied(void) {
    uint32_t n, i;
    int list;
    uint8_t* to = straight;
    send_frame();
    for (list = 0; list < NL_LISTS; list++) {
        const uint8_t* d = nl_param_list(list, &n);
        for (i = 0; i < n; i += 16384, to += 16384) {
            memcpy(to, d + i, n - i < 16384 ? n - i : 16384);
        }
    }
    dev_direct_sync(pnd_vr2_dev());
}

static void send_straight(void) {
    send_frame();
    dev_direct_sync(pnd_vr2_dev());
}

static uint8_t megabyte[0x100000] __attribute__((aligned(64)));
static void one_megabyte(void) {
    memcpy(straight, megabyte, sizeof megabyte);
    dev_direct_sync(pnd_vr2_dev());
}

static void say(const char* name, const char* what, TIME t) {
    if (name != NULL) {
        printf("%s\n", name);
    }
    printf("  %s: %.2f ms, worst %.2f\n", what, t.mid, t.worst);
}

static void write_speed(const char* name) {
    uint32_t n;
    int i;
    load_groups(name);
    neon(1);
    straight = dev_direct(pnd_vr2_dev(), TA_AT);
    if (straight == NULL) {
        printf("no write-combined mapping\n");
        return;
    }
    say(name, "into the cache", timed(send_frame));
    say(NULL, "into the cache, then copied", timed(send_copied));
    for (i = 0; i < NL_LISTS; i++) {
        cached[i] = (uint8_t*)(uintptr_t)nl_param_list(i, &n);
        nl_param_into(i, straight + (uint32_t)i * 0x140000);
    }
    say(NULL, "straight", timed(send_straight));
    say(NULL, "one megabyte copied, nothing else", timed(one_megabyte));
    for (i = 0; i < NL_LISTS; i++) {
        nl_param_into(i, cached[i]);
    }
}

static uint32_t picture[640 * 480];

/* a saved frame into the core's memory; its parameters, which stay in *file */
static const uint8_t* load_frame(const char* name, uint8_t** file, uint32_t* bytes) {
    uint32_t size, head[8], at;
    uint8_t* d = load(name, &size);
    memcpy(head, d, 32);
    at = 32 + head[3];
    if (head[0] != 0x44525650u || head[1] != 2 || head[5] != VR2_VRAM_SIZE || at + 0x2000 + 2 * VR2_VRAM_SIZE > size) {
        fprintf(stderr, "%s: not a frame\n", name);
        exit(1);
    }
    pnd_vr2_wait();
    memcpy(VR2_REGS, d + at, 0x2000);
    memcpy(VR2_VRAM64 + 0x10000, d + at + 0x2000 + 0x10000, VR2_VRAM_SIZE - 0x10000);
    memcpy(VR2_VRAM32, d + at + 0x2000 + VR2_VRAM_SIZE, VR2_VRAM_SIZE);
    *file = d, *bytes = head[3];
    return d + 32;
}

static void core(const char* name) {
    uint32_t bytes, seen = 0;
    uint8_t* d;
    const uint8_t* ta = load_frame(name, &d, &bytes);
    double t[TIMES], whole[TIMES], draw[TIMES];
    uint32_t done, cycles = 0;
    char out[400];
    FILE* f;
    int i;
    for (i = -3; i < TIMES; i++) {
        double t0 = now_us();
        pnd_vr2_list_init(i & 7);
        pnd_vr2_ta(ta, bytes);
        pnd_vr2_render(i & 7, 0);
        pnd_vr2_wait();
        pnd_vr2_tick();
        if (i >= 0) {
            t[i] = pnd_vr2_core_ms() * 1000.0;
            whole[i] = now_us() - t0;
            dev_status(pnd_vr2_dev(), &done, &cycles);
            draw[i] = core_mhz > 0 ? cycles / core_mhz : 0;
        }
        seen = dev_screen_wait(pnd_vr2_dev(), seen, 1);
        pnd_vr2_watch();
    }
    printf("%s: %u KB\n", name, (unsigned)bytes / 1024);
    say(NULL, "from the frame's end to the core's", median(t));
    say(NULL, "with the parameters' writing", median(whole));
    say(NULL, core_mhz > 0 ? "the core's own count of its drawing" : "(the core's own count: its clock isn't known)", median(draw));
    /* the kit's frames go round three pictures, 640 words a row: the last one is one of them */
    for (i = 0; i < 3; i++) {
        static const uint32_t fb[3] = { 0x30000000u, 0x30800000u, 0x33800000u };
        dev_read(pnd_vr2_dev(), fb[i], picture, sizeof picture);
        snprintf(out, sizeof out, "%s.%d.raw", name, i);
        f = fopen(out, "wb");
        if (f != NULL) {
            fwrite(picture, sizeof picture, 1, f);
            fclose(f);
        }
    }
    free(d);
}

/* the last frame drawn, as the kit places them */
static void save_last(const char* name) {
    static const uint32_t fb[3] = { PND_FB0, PND_FB1, PND_FB2 };
    FILE* f = fopen(name, "wb");
    dev_read(pnd_vr2_dev(), fb[dev_fence_read(pnd_vr2_dev()) % 3], picture, sizeof picture);
    if (f != NULL) {
        fwrite(picture, sizeof picture, 1, f);
        fclose(f);
    }
}

#define FEW 21
/* the core's time for these parameters, frame after frame, each waited for: to its end, and its own count; ms */
static void time_ta(const uint8_t* ta, uint32_t n, double* whole, double* own) {
    double t[FEW], draw[FEW];
    uint32_t done, cycles = 0;
    int i;
    for (i = -2; i < FEW; i++) {
        pnd_vr2_list_init(i & 7);
        pnd_vr2_ta(ta, n);
        pnd_vr2_render(i & 7, 0);
        pnd_vr2_wait();
        pnd_vr2_tick();
        if (i >= 0) {
            t[i] = pnd_vr2_core_ms();
            dev_status(pnd_vr2_dev(), &done, &cycles);
            draw[i] = core_mhz > 0 ? cycles / core_mhz / 1000 : 0;
        }
    }
    pnd_vr2_watch();
    qsort(t, FEW, sizeof *t, by_size), qsort(draw, FEW, sizeof *draw, by_size);
    *whole = t[FEW / 2], *own = draw[FEW / 2];
}

static uint8_t made_ta[0x1000000];

/* without one sixteenth of the opaque strips after the other: what each part of the scene costs */
static void parts_core(const char* name) {
    uint32_t bytes, n;
    uint8_t* d;
    const uint8_t* ta = load_frame(name, &d, &bytes);
    double t, own, t0, own0;
    VARY_COUNT all, c;
    char out[400];
    int i;
    time_ta(ta, bytes, &t0, &own0);
    time_ta(ta, bytes, &t0, &own0);
    vary_count(ta, bytes, &all);
    printf("%s: %.2f and %.2f ms; what each sixteenth of the opaque strips takes of that, and what is in it\n", name, t0, own0);
    for (i = 0; i < VARY_PARTS; i++) {
        n = vary_without(i, ta, bytes, made_ta);
        time_ta(made_ta, n, &t, &own);
        vary_count(made_ta, n, &c);
        printf("  %2d: %5.2f %5.2f ms; %5u triangles, %6u tiles, %5.2f screens, %3u headers\n", i, t0 - t, own0 - own,
               all.triangles - c.triangles, all.tiles - c.tiles, (all.area[0] - c.area[0]) / 307200, all.heads - c.heads);
        snprintf(out, sizeof out, "%s.part%02d.raw", name, i);
        save_last(out);
    }
    free(d);
}

/* the core's prices, by quads of our own; the frame is only for its registers */
static void quads_core(const char* name) {
    static const struct {
        VARY_QUADS q;
        const char* what;
    } list[] = {
        { { 640, 480, 1, 0, 0, 0, 0, 0, 0 }, "one quad" },
        { { 640, 480, 2, 0, 0, 0, 0, 0, 0 }, "2 layers" },
        { { 640, 480, 4, 0, 0, 0, 0, 0, 0 }, "4 layers" },
        { { 640, 480, 8, 0, 0, 0, 0, 0, 0 }, "8 layers" },
        { { 128, 96, 4, 0, 0, 0, 0, 0, 0 }, "4 layers of 128 by 96" },
        { { 64, 64, 4, 0, 0, 0, 0, 0, 0 }, "4 layers of 64 by 64" },
        { { 32, 32, 4, 0, 0, 0, 0, 0, 0 }, "4 layers of 32 by 32" },
        { { 32, 32, 4, 16, 0, 0, 0, 0, 0 }, "the same across the tiles' edges" },
        { { 16, 16, 4, 0, 0, 0, 0, 0, 0 }, "4 layers of 16 by 16" },
        { { 8, 8, 1, 0, 0, 0, 0, 0, 0 }, "one layer of 8 by 8" },
        { { 640, 2, 4, 0, 0, 0, 0, 0, 0 }, "4 layers of rows 2 high" },
        { { 4, 480, 4, 0, 0, 0, 0, 0, 0 }, "4 layers of columns 4 wide" },
        { { 640, 480, 4, 0, 8, 4, 0, 0, 0 }, "4 layers, texture 8" },
        { { 640, 480, 4, 0, 64, 4, 0, 0, 0 }, "4 layers, texture 64" },
        { { 640, 480, 4, 0, 256, 4, 0, 0, 0 }, "4 layers, texture 256" },
        { { 640, 480, 4, 0, 1024, 4, 0, 0, 0 }, "4 layers, texture 1024" },
        { { 640, 480, 4, 0, 1024, 1, 0, 0, 0 }, "the same, 4 pixels a texel" },
        { { 640, 480, 4, 0, 1024, 8, 0, 0, 0 }, "the same, 2 texels a pixel" },
        { { 640, 480, 4, 0, 1024, 16, 0, 0, 0 }, "the same, 4 texels a pixel" },
        { { 640, 480, 4, 0, 1024, 16, 1, 0, 0 }, "the same, with levels" },
        { { 640, 480, 4, 0, 1024, 4, 0, 1, 0 }, "4 layers, texture 1024, VQ" },
        { { 640, 480, 4, 0, 1024, 16, 0, 1, 0 }, "the same, 4 texels a pixel" },
        { { 640, 480, 1, 0, 0, 0, 0, 0, 1 }, "translucent, one quad" },
        { { 640, 480, 2, 0, 0, 0, 0, 0, 1 }, "translucent, 2 layers" },
        { { 640, 480, 4, 0, 0, 0, 0, 0, 1 }, "translucent, 4 layers" },
        { { 640, 480, 6, 0, 0, 0, 0, 0, 1 }, "translucent, 6 layers" },
        { { 640, 480, 4, 0, 256, 4, 0, 0, 1 }, "translucent, 4 layers, texture 256" },
    };
    uint32_t bytes, n, i;
    uint8_t* d;
    double t, own;
    load_frame(name, &d, &bytes);
    for (i = 0; i < 0x700000; i += 4) {             /* any texels, and any codes for VQ */
        *(volatile uint32_t*)(VR2_VRAM64 + VARY_TEXTURE_AT + i) = i * 0x9E3779B1u;
    }
    printf("quads of our own: from the frame's end to the core's, the core's own count, what is left; ms\n");
    for (i = 0; i < sizeof list / sizeof list[0]; i++) {
        VARY_COUNT c;
        n = vary_quads(&list[i].q, made_ta);
        if (n > 0x400000) {
            continue;
        }
        time_ta(made_ta, n, &t, &own);
        vary_count(made_ta, n, &c);
        printf("  %-38s %6.2f %6.2f %6.2f; %5u triangles, %6u tiles\n", list[i].what, t, own, t - own, c.triangles, c.tiles);
    }
    free(d);
}

static void vary_core(const char* name) {
    uint32_t bytes, n;
    uint8_t* d;
    const uint8_t* ta = load_frame(name, &d, &bytes);
    uint8_t* kept = malloc(128);
    VARY_COUNT c;
    int kind, i;
    char out[400];
    printf("%s\n%-11s %6s %6s %5s %6s %6s %6s %5s %4s | %7s %7s %7s of the screen | %6s %6s %6s\n", name, "", "end-to", "own", "KB",
           "heads", "strips", "vert.", "tri.", "big", "opaque", "punch", "trans.", "2sided", "square", "mips");
    memcpy(kept, VR2_VRAM64 + VARY_TEX8_AT, 128);
    for (kind = -1; kind < VARY_KINDS; kind++) {            /* the whole frame twice: the first is thrown away */
        double t, own;
        n = vary(kind < 0 ? 0 : kind, ta, bytes, made_ta);
        if (n > 0x400000) {
            printf("%-11s too long\n", vary_name[kind]);
            continue;
        }
        pnd_vr2_wait();
        if (kind == VARY_TEX8) {
            uint16_t* x = (uint16_t*)(VR2_VRAM64 + VARY_TEX8_AT);
            for (i = 0; i < 64; i++) {
                x[i] = (uint16_t)(0x8410 + (i & 15) * 0x0841);
            }
        }
        time_ta(made_ta, n, &t, &own);
        if (kind == VARY_TEX8) {
            memcpy(VR2_VRAM64 + VARY_TEX8_AT, kept, 128);
        }
        if (kind < 0) {
            continue;
        }
        vary_count(made_ta, n, &c);
        printf("%-11s %6.2f %6.2f %5u %6u %6u %6u %5u %4u | %7.2f %7.2f %7.2f               | %6u %6u %6u\n", vary_name[kind], t, own, n / 1024, c.heads, c.strips, c.vertices, c.triangles, c.big, c.area[0] / 307200, c.area[1] / 307200,
               c.area[2] / 307200, c.two_sided, c.square, c.mips);
        if (kind == 0 || kind >= VARY_SEEN) {
            printf("            %u triangles face away, %u cover no pixel's centre; the others touch %u tiles; volumes %u\n", c.backs,
                   c.specks, c.tiles, c.volumes);
        }
        snprintf(out, sizeof out, "%s.%s.raw", name, vary_name[kind]);
        save_last(out);
    }
    free(kept), free(d);
}

/* a frame's parameters over some time, as a game's drawing sends them; returns when they are all sent */
static void send_slowly(const uint8_t* ta, uint32_t bytes, double us) {
    double t0 = now_us();
    uint32_t at, step = 8192;
    for (at = 0; at < bytes; at += step) {
        while (now_us() - t0 < us * at / bytes) {
        }
        pnd_vr2_ta(ta + at, bytes - at < step ? bytes - at : step);
    }
}

#define ROW 90
/* a frame every so many ms, sent one behind the other, no more than AHEAD of them with the core */
static double every(const uint8_t* ta, uint32_t bytes, int ahead) {
    double from = 0, t;
    uint32_t base;
    int i;
    pnd_vr2_wait();
    base = dev_fence_read(pnd_vr2_dev());
    for (i = 0; i < ROW; i++) {
        if (i == 10) {
            from = now_us();
        }
        while ((int32_t)(dev_fence_read(pnd_vr2_dev()) - (base + (uint32_t)(i + 1 - ahead))) < 0) {
            usleep(50);
        }
        pnd_vr2_list_init(i & 7);
        pnd_vr2_ta(ta, bytes);
        pnd_vr2_render(i & 7, 0);
        pnd_vr2_tick();
    }
    t = now_us() - from;
    pnd_vr2_wait();
    pnd_vr2_tick();
    return t / 1000 / (ROW - 10);
}

/* what a change is worth where frames follow each other: the core sets one up while it draws the one before */
static void periods(const char* name) {
    static const int kinds[] = { VARY_NONE, VARY_MIPS, VARY_POINT, VARY_NO_TRANS, VARY_NO_VOLUMES, VARY_CULL3, VARY_NO_BACKS, VARY_SEEN, VARY_PLAIN, VARY_AWAY };
    uint32_t bytes;
    uint8_t* d;
    const uint8_t* ta = load_frame(name, &d, &bytes);
    int i;
    printf("%s, a frame every so many ms with two of them with the core\n", name);
    every(ta, bytes, 2);
    for (i = 0; i < (int)(sizeof kinds / sizeof kinds[0]); i++) {
        uint32_t n = vary(kinds[i], ta, bytes, made_ta);
        VARY_COUNT c;
        vary_count(made_ta, n, &c);
        printf("  %-11s %6.2f, %5u triangles\n", vary_name[kinds[i]], every(made_ta, n, 2), (unsigned)c.triangles);
    }
    pnd_vr2_watch();
    free(d);
}

static void pair(const char* name) {
    uint32_t bytes;
    uint8_t* d;
    const uint8_t* ta = load_frame(name, &d, &bytes);
    static const int slow[] = { 0, 8, 12, 16, 20 };
    int ahead, i, k;
    printf("%s, %s\n", name, atoi(getenv("PND_VR2_STREAM")) ? "read while it is sent" : "sent whole");
    for (ahead = 1; ahead <= 3; ahead++) {
        printf("  %d with the core at most: a frame every %.2f ms\n", ahead, every(ta, bytes, ahead));
    }
    for (k = 0; k < (int)(sizeof slow / sizeof slow[0]); k++) {
        double lag[FEW];
        for (i = -2; i < FEW; i++) {
            pnd_vr2_list_init(i & 7);
            send_slowly(ta, bytes, slow[k] * 1000.0);
            pnd_vr2_render(i & 7, 0);
            pnd_vr2_wait();
            pnd_vr2_tick();
            if (i >= 0) {
                lag[i] = pnd_vr2_core_ms();
            }
        }
        qsort(lag, FEW, sizeof *lag, by_size);
        printf("  its parameters over %2d ms: done %.2f ms after its end, worst %.2f\n", slow[k], lag[FEW / 2], lag[FEW - 1]);
    }
    pnd_vr2_watch();
    free(d);
}

/* where the first list ends; a volume's triangle and a sprite take two pieces of 32 bytes */
static uint32_t opaque_end(const uint8_t* ta, uint32_t bytes) {
    uint32_t at, w, kind = 0;
    for (at = 0; at < bytes; at += 32) {
        memcpy(&w, ta + at, 4);
        if (w >> 29 == 0) {
            return at + 32;
        }
        if (w >> 29 == 4 || w >> 29 == 5) {
            kind = w >> 29 == 5 || (w >> 24 & 7) == 1 || (w >> 24 & 7) == 3;
        } else if (w >> 29 == 7 && kind) {
            at += 32;
        }
    }
    return bytes;
}

/* The same frame over and over, some thousands of times and each way it may meet the core, to see whether it ever stands
   still: then it is reset, or the kit ends the program, with the core's words. "busy": the second processor reads and writes memory
   beside it, as the game's other thread does, or one of soak_load's by SOAK_LOADS */
static volatile int soak_busy;              /* a load of these, 0: none, -1: the end */
static const char* const soak_load[] = {
    "nothing", "a set and words to textures", "ordinary memory set", "ordinary memory read", "ordinary memory copied",
    "ordinary memory copied by NEON", "words to texture memory's end", "words to its middle", "texture memory read",
};
#define SOAK_LOADS (int)(sizeof soak_load / sizeof soak_load[0])

static void* soak_beside(void* arg) {
    static uint8_t mine[1 << 23] __attribute__((aligned(64)));
    static uint8_t kept[0x10000];
    cpu_set_t set;
    unsigned n = 0;
    uint32_t i;
    (void)arg;
    CPU_ZERO(&set);
    CPU_SET(1, &set);
    sched_setaffinity(0, sizeof set, &set);
    memcpy(kept, VR2_VRAM64 + 0x800000, sizeof kept);           /* written back as it is: the picture stays the same */
    while (soak_busy >= 0) {
        uint8_t* half = mine + ((n & 3) << 21);                 /* 8 MB in turn, sixteen times the cache */
        uint8_t* other = mine + (((n + 1) & 3) << 21);
        switch (soak_busy) {
        case 0:
            usleep(1000);
            break;
        case 1:
            memset(mine + ((n & 1) << 20), (int)n, 1 << 20);
            memcpy(VR2_VRAM64 + 0xFE0000, mine + ((n & 1) << 20), 0x10000);     /* past the textures: our own words' place */
            dev_direct_sync(pnd_vr2_dev());
            break;
        case 2:
            memset(half, (int)n, 1 << 20);
            break;
        case 3:
            for (i = 0; i < 1 << 20; i += 32) {
                (void)*(volatile uint32_t*)(half + i);
            }
            break;
        case 4:
            memcpy(other, half, 1 << 20);
            break;
        case 5:
            for (i = 0; i < 1 << 20; i += 64) {
                const uint8_t* from = half + i;
                uint8_t* to = other + i;
                __asm__ volatile(".fpu neon\n vld1.8 {d0-d3}, [%0]!\n vld1.8 {d4-d7}, [%0]\n"
                                 " vst1.8 {d0-d3}, [%1]!\n vst1.8 {d4-d7}, [%1]\n"
                                 : "+r"(from), "+r"(to) : : "d0", "d1", "d2", "d3", "d4", "d5", "d6", "d7", "memory");
            }
            break;
        case 6:
            memcpy(VR2_VRAM64 + 0xFE0000, half, 0x10000);
            dev_direct_sync(pnd_vr2_dev());
            break;
        case 7:
            memcpy(VR2_VRAM64 + 0x800000, kept, sizeof kept);
            dev_direct_sync(pnd_vr2_dev());
            break;
        default:
            memcpy(mine, VR2_VRAM64 + 0x800000, 0x10000);
            break;
        }
        n++;
    }
    return NULL;
}

/* started by the wrapper (DOA2_JOY_SHM) a core that stands still is reset, as in the game (mister_vr2.c), and the soak goes on */
static volatile JOY_SHM* page;
static uint32_t soak_sent, soak_stops;
static char soak_way[96];
static double soak_from;

static int page_hold(void) {
    double from = now_us();
    uint32_t asked = page->reset_asked + 1;
    page->reset_asked = asked;
    while (page->reset_held != asked) {
        if (now_us() - from > 500000) {
            return 0;
        }
        usleep(200);
    }
    __sync_synchronize();
    return 1;
}

static void page_let_go(void) {
    __sync_synchronize();
    page->reset_go = page->reset_asked;
}

static void page_beat(void) {
    dev_submit(pnd_vr2_dev(), NULL, 0);
}

static uint64_t page_us(void) {
    return (uint64_t)now_us();
}

static void page_nap(unsigned us) {
    usleep(us);
}

static CORE_WAYS page_ways = { NULL, NULL, NULL, page_hold, page_let_go, page_beat, page_us, page_nap };

static void page_open(void) {
    const char* path = getenv("DOA2_JOY_SHM");
    int fd = path != NULL ? open(path, O_RDWR) : -1;
    void* p = fd >= 0 ? mmap(NULL, sizeof *page, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0) : MAP_FAILED;
    page_ways.ctrl = dev_ptr(pnd_vr2_dev(), PND_CTRL);
    page_ways.ring = dev_ptr(pnd_vr2_dev(), PND_RING), page_ways.fence = dev_ptr(pnd_vr2_dev(), PND_FENCE);
    page = p != MAP_FAILED ? p : NULL;
    if (page != NULL && (page->magic != JOY_MAGIC || !page->reset_can)) {
        page = NULL;
    }
    printf("soak: a core that stands still is %s\n", page != NULL ? "reset" : "the end");
}

static void page_reset(const uint32_t* w, const char* why) {
    time_t t = time(NULL);
    char at[32];
    double from = now_us();
    int ok;
    strftime(at, sizeof at, "%F %T", localtime(&t));
    printf("  %s: %s, %s, frame %u of %u sent, %.1f s in, refresh %u; the core's words %08x%08x %08x%08x %08x%08x\n", at, why, soak_way,
           *page_ways.fence + 1, soak_sent, (from - soak_from) / 1e6, page_ways.ctrl[0x2008 / 4] & 0xFFFF, w[1], w[0], w[3], w[2], w[5], w[4]);
    ok = core_reset(&page_ways, soak_sent);
    printf("  the core %s after its reset, %.0f ms\n", ok ? "is back" : "DOESN'T COME BACK", (now_us() - from) / 1000);
    if (!ok) {
        exit(6);
    }
}

/* the analog output's mode, said where it changes: a frame of 480 lines is interlaced at 15 kHz */
static void soak_mode(void) {
    static int told = -1;
    volatile uint32_t* c = page_ways.ctrl;
    int m = c[0x2038 / 4] >> 16 & 1 ? 2 : (c[0x2010 / 4] >> 1 & 3) == 2;
    if (m != told) {
        printf("  the analog output: %s\n", m == 2 ? "15 kHz, 480 lines interlaced" : m ? "15 kHz, 240 lines" : "not interlaced (31 kHz, or 240 lines)");
        told = m;
    }
}

/* until that frame is done */
static void soak_wait(uint32_t frame) {
    static CORE_LOOK look;
    uint32_t looks = 0;
    while ((int32_t)(dev_fence_read(pnd_vr2_dev()) - frame) < 0) {
        if (page != NULL && core_stuck(&look, &page_ways, 15)) {
            soak_stops++;
            page_reset(look.words, "THE CORE STANDS STILL");
        }
        usleep(50);
        if (++looks % 1000 == 0) {
            pnd_vr2_tick();
            pnd_vr2_watch();
        }
    }
}

/* SOAK_GATE=1: the frame alone for four seconds before any load, and the end unless the analog output is as it is meant to be
   on this screen: 480 lines interlaced at 15 kHz, 59 to 60 fields a second */
static uint32_t soak_gate(const uint8_t* ta, uint32_t bytes) {
    volatile uint32_t* c = page_ways.ctrl;
    double from = now_us(), at = 0, rate;
    uint32_t sent = 0, was = 0;
    while (now_us() - from < 4e6) {
        soak_wait(sent);
        pnd_vr2_list_init((int)(sent & 7));
        pnd_vr2_ta(ta, bytes);
        pnd_vr2_render((int)(sent & 7), 0);
        pnd_vr2_tick();
        pnd_vr2_watch();
        soak_sent = ++sent;
        usleep(5000);
        if (at == 0 && now_us() - from > 1e6) {
            at = now_us(), was = c[0x2008 / 4] & 0xFFFF;
        }
    }
    rate = (((c[0x2008 / 4] & 0xFFFF) - was) & 0xFFFF) / ((now_us() - at) / 1e6);
    soak_mode();
    printf("  before the loads: %.2f refreshes a second\n", rate);
    if (!(c[0x2038 / 4] >> 16 & 1) || (c[0x2010 / 4] >> 1 & 3) == 1 || rate < 58.5 || rate > 60.5) {
        printf("  not the screen's usual mode: the end\n");
        soak_wait(sent);
        exit(7);
    }
    return sent;
}

static void soak(const char* name) {
    static const struct { const char* what; int ahead, slow, few, busy; } WAYS[] = {
        { "each waited for", 1, 0, 0, 0 },      { "two on their way", 2, 0, 0, 0 },
        { "three on their way", 3, 0, 0, 0 },   { "three, every other one a part", 3, 0, 1, 0 },
        { "sent over 9 ms", 2, 9, 0, 0 },       { "two, busy", 2, 0, 0, 1 },
        { "three, a part, busy", 3, 0, 1, 1 },  { "sent over 9 ms, busy", 2, 9, 0, 1 },
    };
    const char *v = getenv("SOAK_SECONDS"), *w = getenv("SOAK_WAYS");
    unsigned ways = w != NULL ? (unsigned)strtoul(w, NULL, 0) : 0xFF;           /* a bit each */
    const char *l = getenv("SOAK_LOADS"), *c = getenv("SOAK_VARY");             /* a digit each, for the busy ways; a name of vr2_vary.h's */
    double most = (v != NULL ? atof(v) : 20) * 1e6;
    uint32_t bytes, part, sent = 0;
    uint8_t* d;
    const uint8_t* ta = load_frame(name, &d, &bytes);
    pthread_t beside;
    unsigned k;
    int load;
    const char* r = getenv("SOAK_RESET");       /* a sound core reset at that frame, to try the way back first */
    uint32_t reset_at = r != NULL ? (uint32_t)atoi(r) : 0;
    setvbuf(stdout, NULL, _IOLBF, 0);
    for (k = 1; c != NULL && k < VARY_KINDS; k++) {
        if (strcmp(c, vary_name[k]) == 0) {
            bytes = vary((int)k, ta, bytes, made_ta);
            ta = made_ta;
            break;
        }
    }
    printf("soak: the frame %s\n", ta == made_ta ? vary_name[k] : "as it is");
    part = opaque_end(ta, bytes);
    page_open();
    soak_from = now_us();
    pthread_create(&beside, NULL, soak_beside, NULL);
    if (getenv("SOAK_GATE") != NULL) {
        sent = soak_gate(ta, bytes);
    }
    l = l != NULL ? l : "1";
    for (k = 0, load = 0; k < sizeof WAYS / sizeof WAYS[0]; load++) {
        double from;
        uint32_t n = 0, stops = soak_stops;
        if (!(ways >> k & 1) || (WAYS[k].busy ? l[load] < '0' || l[load] >= '0' + SOAK_LOADS : load > 0)) {
            k++, load = -1;
            continue;
        }
        soak_busy = WAYS[k].busy ? l[load] - '0' : 0;
        snprintf(soak_way, sizeof soak_way, "%s: %s", WAYS[k].what, soak_load[soak_busy]);
        from = now_us();
        while (now_us() - from < most) {
            uint32_t len = WAYS[k].few && (n & 1) ? part : bytes;
            soak_wait(sent + 1 - (uint32_t)WAYS[k].ahead);
            if (page != NULL && reset_at != 0 && sent >= reset_at) {
                static const uint32_t none[CORE_WORDS];
                reset_at = 0;
                page_reset(none, "a reset to try it");
            }
            pnd_vr2_list_init((int)(sent & 7));
            if (WAYS[k].slow) {
                send_slowly(ta, len, WAYS[k].slow * 1000.0);
            } else {
                pnd_vr2_ta(ta, len);
            }
            pnd_vr2_render((int)(sent & 7), 0);
            pnd_vr2_tick();
            pnd_vr2_watch();
            soak_sent = ++sent, n++;
            if (n % 64 == 0) {
                soak_mode();
            }
        }
        soak_wait(sent);
        pnd_vr2_wait();
        pnd_vr2_tick();
        printf("  %-56s %6u frames, one every %.2f ms, %u stood still\n", soak_way, n, (now_us() - from) / 1000 / n, soak_stops - stops);
    }
    soak_busy = -1;
    pthread_join(beside, NULL);
    printf("%s: %u frames, the core stood still %u times\n", name, sent, soak_stops);
    free(d);
}

static void read_back(void) {
    dev_read(pnd_vr2_dev(), FB_AT, picture, sizeof picture);
}

static void read_quarter(void) {
    int y;
    for (y = 0; y < 480; y += 2) {
        dev_read(pnd_vr2_dev(), FB_AT + (uint32_t)y * 2560, picture + 640 * y, 2560);
    }
}

static void to_texture(void) {
    static uint16_t row[1024] __attribute__((aligned(64)));
    int x, y;
    for (y = 0; y < 480; y++) {
        for (x = 0; x < 640; x++) {
            uint32_t c = picture[y * 640 + x];
            row[x] = (uint16_t)((c >> 8 & 0xF800) | (c >> 5 & 0x7E0) | (c >> 3 & 0x1F));
        }
        memcpy(VR2_VRAM64 + 0xF00000 + y * 2048, row, 1280);
    }
    dev_direct_sync(pnd_vr2_dev());
}

/* the ARM's clock, by a chain of additions of one cycle each */
static double arm_mhz(void) {
    double best = 0;
#ifdef __arm__
    int i, k;
    for (k = 0; k < 5; k++) {
        double t = now_us();
        uint32_t x = 0;
        for (i = 0; i < 100000; i++) {
#define A4 "add %0, %0, #1\n add %0, %0, #1\n add %0, %0, #1\n add %0, %0, #1\n"
            __asm__ volatile(A4 A4 A4 A4 A4 A4 A4 A4 A4 A4 A4 A4 A4 A4 A4 A4 A4 A4 A4 A4 A4 A4 A4 A4 A4 : "+r"(x));
        }
        t = 100000 * 100.0 / (now_us() - t);
        best = t > best ? t : best;
    }
#endif
    return best;
}

#ifdef __arm__
#include <setjmp.h>
#include <signal.h>
static sigjmp_buf refused;
static void on_refused(int sig) {
    siglongjmp(refused, sig);
}
#endif

/* whether a program may read the processor's cycle counter here */
static int cycles_read(void) {
#ifdef __arm__
    void (*was)(int) = signal(SIGILL, on_refused);
    volatile int may = 0;
    if (sigsetjmp(refused, 1) == 0) {
        uint32_t a, b;
        __asm__ volatile("mrc p15, 0, %0, c9, c13, 0" : "=r"(a));
        (void)arm_mhz();
        __asm__ volatile("mrc p15, 0, %0, c9, c13, 0" : "=r"(b));
        may = a != b;
    }
    signal(SIGILL, was);
    return may;
#else
    return 0;
#endif
}

/* the clocks the core and the kernel tell, read only */
static void clocks(void) {
    char mhz[64];
    FILE* f = fopen("/sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq", "r");
    printf("a read of the clock %.2f us, the cycle counter %s; ", prof_read_us(), cycles_read() ? "readable" : "not for programs");
    printf("the ARM's clock, measured: about %.0f MHz", arm_mhz());
    if (f != NULL) {
        if (fgets(mhz, sizeof mhz, f) != NULL) {
            printf("; the kernel says %d MHz", atoi(mhz) / 1000);
        }
        fclose(f);
    }
    if (pnd_vr2_dev() != NULL) {
        volatile uint32_t* c = dev_ptr(pnd_vr2_dev(), PND_CTRL);
        printf("; the core's level %u, version %u.%u.%u", (unsigned)dev_vr2_level(pnd_vr2_dev()), (unsigned)(c[0x5C / 4] & 0xFFFF),
               (unsigned)(c[0x58 / 4] >> 16), (unsigned)(c[0x58 / 4] & 0xFFFF));
        if (c[0x8C / 4] == 0x4B4C4343u && (c[0x88 / 4] & 0xFFFFFu) != 0) {
            core_mhz = (c[0x88 / 4] & 0xFFFFFu) * 50.0 / 65536.0;
            printf(", its clock %.1f MHz", core_mhz);
        } else {
            printf(", its clock not told");
        }
    }
    printf("\n");
}

/* ---- both of the ARM's cores ----
   A process on each, so that each has nl_obj.c's variables to itself; they start each round together */

enum { JOB_NONE, JOB_FRAME, JOB_SHARED, JOB_COPY };

#define GROUPS_MAX 1024
#define AT_ONCE 8                       /* groups taken at a time from a shared frame */
#define COPY_BYTES 0x200000u            /* the copying's: past the second-level cache, as a state's save is */

static struct {
    volatile int round[2], done[2], next, end;
    double us[2][TIMES];
    double copied[TIMES];               /* bytes, in the other's time */
} *both;
static uint32_t group_at[GROUPS_MAX];
static int ngroups;

static void on_core(int cpu) {
    struct sched_param sp;
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(cpu, &set);
    sp.sched_priority = 4;              /* behind the game's sound */
    if (sched_setaffinity(0, sizeof set, &set) != 0 || sched_setscheduler(0, SCHED_FIFO, &sp) != 0) {
        perror("a core to itself");
    }
}

/* before a fork: a child on the core of a parent that spins there would never run */
static void on_any_core(void) {
    struct sched_param sp;
    cpu_set_t set;
    int i;
    CPU_ZERO(&set);
    for (i = 0; i < 2; i++) {
        CPU_SET(i, &set);
    }
    sp.sched_priority = 0;
    sched_setscheduler(0, SCHED_OTHER, &sp), sched_setaffinity(0, sizeof set, &set);
}

static void find_groups(void) {
    uint32_t at = 4, bytes;
    for (ngroups = 0; ngroups < GROUPS_MAX; at += (uint32_t)sizeof(NL_BENCH_GROUP) + bytes) {
        memcpy(&bytes, groups + at, 4);
        if (bytes == 0) {
            break;
        }
        group_at[ngroups++] = at;
    }
}

static double job(int what, int who, const uint8_t* from, uint8_t* to) {
    double n = 0;
    int i, k;
    switch (what) {
    case JOB_FRAME:
        send_frame();
        break;
    case JOB_SHARED:
        nl_param_begin();
        while ((i = __sync_fetch_and_add(&both->next, AT_ONCE)) < ngroups) {
            for (k = i; k < i + AT_ONCE && k < ngroups; k++) {
                uint32_t at = group_at[k];
                send_group(&at);
            }
        }
        break;
    case JOB_COPY:
        for (i = 0; !both->done[!who] || i == 0; i = (i + 4096) % (int)COPY_BYTES) {
            memcpy(to + i, from + i, 4096);
            n += 4096;
        }
        break;
    default:
        break;
    }
    return n;
}

/* TIMES rounds of a job for each core */
static void rounds(int who, int what, const uint8_t* from, uint8_t* to) {
    int i;
    on_core(who);
    job(what == JOB_SHARED ? JOB_FRAME : what == JOB_COPY ? JOB_NONE : what, who, from, to);
    for (i = 0; i < TIMES; i++) {
        double t0, n;
        if (who == 0) {
            both->next = 0, both->done[0] = both->done[1] = 0;
        }
        __sync_synchronize();
        both->round[who] = i + 1;
        while (both->round[!who] < i + 1) {
        }
        t0 = now_us();
        n = job(what, who, from, to);
        both->us[who][i] = now_us() - t0;
        if (what == JOB_COPY) {
            both->copied[i] = n;
        }
        __sync_synchronize();
        both->done[who] = 1;
        while (!both->done[!who]) {
        }
        if (who == 1) {
            both->end = i + 1;          /* what the first core sets again is no longer read here */
        } else {
            while (both->end < i + 1) {
            }
        }
    }
}

static void two(const char* name) {
    static const struct {
        int job[2];
        const char* name;
    } runs_of[] = {
        { { JOB_FRAME, JOB_NONE }, "the frame on core 0, core 1 free" },
        { { JOB_NONE, JOB_FRAME }, "the frame on core 1, core 0 free" },
        { { JOB_FRAME, JOB_FRAME }, "a frame on each at the same time" },
        { { JOB_COPY, JOB_FRAME }, "the frame on core 1, core 0 copying" },
        { { JOB_SHARED, JOB_SHARED }, "one frame shared by both" },
    };
    uint8_t* from = aligned_alloc(64, COPY_BYTES);
    uint8_t* to = aligned_alloc(64, COPY_BYTES);
    unsigned r;
    both = mmap(NULL, sizeof *both, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (both == MAP_FAILED || from == NULL || to == NULL) {
        perror("two");
        exit(1);
    }
    memset(from, 1, COPY_BYTES), memset(to, 1, COPY_BYTES);
    load_groups(name);
    find_groups();
    neon(1);
    printf("%s, %d groups; ms, median and worst of %d\n", name, ngroups, TIMES);
    for (r = 0; r < sizeof runs_of / sizeof runs_of[0]; r++) {
        const int* j = runs_of[r].job;
        double sum = 0;
        pid_t child;
        TIME t[2];
        int i;
        memset(both, 0, sizeof *both);
        fflush(stdout);
        on_any_core();
        child = fork();
        if (child == 0) {
            alarm(30);
            rounds(1, j[1], from, to);
            _exit(0);
        }
        rounds(0, j[0], from, to);
        waitpid(child, NULL, 0);
        for (i = 0; i < TIMES; i++) {
            sum += both->copied[i] / (both->us[0][i] + 1);
        }
        t[0] = median(both->us[0]), t[1] = median(both->us[1]);
        printf("  %-36s core 0 %5.2f %5.2f, core 1 %5.2f %5.2f", runs_of[r].name, t[0].mid, t[0].worst, t[1].mid, t[1].worst);
        if (j[0] == JOB_COPY) {
            printf(", copied %.0f MB/s", sum / TIMES);
        }
        printf("\n");
    }
    {
        double t0 = now_us();
        for (r = 0; r < 32; r++) {
            memcpy(to, from, COPY_BYTES);
        }
        printf("  copying alone %.0f MB/s\n", 32.0 * COPY_BYTES / (now_us() - t0));
    }
    free(from), free(to);
    munmap(both, sizeof *both);
}

int main(int argc, char** argv) {
    const char* what = argc > 1 ? argv[1] : "";
    int i, is_loop = strcmp(what, "loop") == 0,
        is_two = strcmp(what, "two") == 0, is_cpu = is_loop || is_two || strcmp(what, "cpu") == 0, is_read = strcmp(what, "read") == 0;
    if (!is_cpu && !is_read && strcmp(what, "write") != 0 && strcmp(what, "core") != 0 && strcmp(what, "vary") != 0 &&
        strcmp(what, "pair") != 0 && strcmp(what, "parts") != 0 && strcmp(what, "quads") != 0 && strcmp(what, "periods") != 0 &&
        strcmp(what, "soak") != 0) {
        fprintf(stderr, "usage: vr2_bench cpu|loop|two|write|core|vary|parts|quads|pair|soak FILE... or vr2_bench read\n");
        return 2;
    }
    setvbuf(stdout, NULL, _IOLBF, 0);
    if (is_cpu && !is_two) {
        clocks();
    }
    if (!is_cpu) {
        setenv("PND_VR2", "1", 1);
        setenv("PND_VR2_STREAM", strcmp(what, "soak") == 0 ? "1" : "0", strcmp(what, "pair") != 0);   /* the core's time by itself */
        setenv("PND_VR2_SHOW", "whole", 1);
        if (!vr2_map() || !pnd_vr2_on()) {
            return 1;
        }
        clocks();
    }
    nl_send = NL_SEND_CORE;
    nl_vram = is_cpu ? NULL : VR2_VRAM64;
    nl_param_init();
    for (i = 2; i < argc; i++) {
        if (is_loop) {
            loop(argv[i]);
        } else if (is_two) {
            two(argv[i]);
        } else if (is_cpu) {
            cpu(argv[i]);
        } else if (strcmp(what, "write") == 0) {
            write_speed(argv[i]);
        } else if (strcmp(what, "vary") == 0) {
            vary_core(argv[i]);
        } else if (strcmp(what, "parts") == 0) {
            parts_core(argv[i]);
        } else if (strcmp(what, "quads") == 0) {
            quads_core(argv[i]);
        } else if (strcmp(what, "periods") == 0) {
            periods(argv[i]);
        } else if (strcmp(what, "soak") == 0) {
            soak(argv[i]);
        } else if (strcmp(what, "pair") == 0) {
            pair(argv[i]);
        } else {
            core(argv[i]);
        }
    }
    if (is_read) {
        say(NULL, "a picture read", timed(read_back));
        say(NULL, "every other row", timed(read_quarter));
        say(NULL, "written as a texture", timed(to_texture));
    }
    return 0;
}
