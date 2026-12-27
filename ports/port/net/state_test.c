/*
 * state_test.c  The rollback's check on one machine: after each frame it goes back some, plays them with other inputs,
 * goes back again and plays them right. What the frame leaves must be what it left the first time.
 * Each frame run again is saved too, as a session does: a load leaves the states after its own worth nothing.
 *
 *   DOA2_STATE_TEST=N       go back N frames (hunt.c's traced frames only, if a script runs)
 *   DOA2_STATE_FROM=N       from frame N on
 *   DOA2_STATE_CHECK=N      each Nth frame compare all of the game's memory, not only what the game then does
 *   DOA2_STATE_LEAKS=FILE   the bytes found different: address and how many times
 *   DOA2_STATE_MEND=0       a byte found different stays so: what it does later is seen. Without it each is put right, so that
 *                           the next one is found where it starts
 *   DOA2_STATE_DIFFS=FILE   a line for each check that finds some: the frame, and the places; in main RAM the first and last of each 4 KB
 *   DOA2_STATE_HOST=FILE    after going back, the program's own data, the port's too, and main RAM, that isn't as it was: address and times
 *   DOA2_STATE_HOST_FROM=N  from frame N on
 *   DOA2_STATE_WRONG=0      without the other inputs
 *   DOA2_STATE_DRAW=1       only the frame run again is drawn: for the gates that compare pictures; 2: none is, for the times
 *   DOA2_STATE_PAGES=0      a state has the pages that nothing writes to as well (state_pages.c)
 *   DOA2_STATE_UNSEEN=0     the frames run again work out what nobody sees too (state_sway.c)
 *   DOA2_STATE_ALL=1        the state holds all the game's variables, those of state_out.tsv too (state.c), and any frame is gone
 *                           back over, loads too. Without it only those of a match of two players, as in a session (net_match)
 *   DOA2_STATE_LOADS=0      with that: a way back over a load or a free is refused, as without it; the program then stops
 *   DOA2_STATE_NOSWAY=1     the frames run again leave out the cloth and hair that is only looked at (state_sway.c)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hunt.h"
#include "naomi_host.h"
#include "naomi_input.h"
#include "net_game.h"
#include "state.h"
#include "state_pages.h"
#include "rd.h"
#ifdef DOA2_NETPROF
#include <x86intrin.h>
#endif

#define MOST 32
#define RAM_LO 0x0C020000u
#define RAM_HI 0x0E000000u

void naomi_blanks_get(int* waited, int* drawn, int* n);

typedef struct {
    HOST_INPUT in;
    int waited, drawn[NAOMI_BLANKS], blanks;
    STATE* s;
} FRAME;

static FRAME fr[MOST];
static unsigned from = 2;
static int back = -1, wrong = 1, check, begun, draw, mend = 1;
static int in_match;            /* it goes back only where a session may: in a match of two players */
static FILE* diffs;
static unsigned count, frames, checked, leaks;
static uint64_t began;
static size_t size_most, stack_most;
static double size_sum;
static HOST_INPUT* state_test_in;       /* the front end's */

/* each kind's times, for the middle one and the slowest: past TIMES the oldest give way */
#define TIMES 32768
typedef struct {
    const char* name;
    unsigned n;
    double sum;
    uint32_t us[TIMES];
} TIMED;
static TIMED save_t = { "save" }, load_t = { "load" }, first_t = { "frame" }, again_t = { "frame run again" };
static TIMED resave_t = { "save of a frame run again" }, back_t = { "whole way back" };

static void timed(TIMED* t, uint64_t from) {
    uint32_t us = (uint32_t)(host_clock_us() - from);
    t->us[t->n++ % TIMES] = us;
    t->sum += us;
}

static int by_size(const void* a, const void* b) {
    uint32_t x = *(const uint32_t*)a, y = *(const uint32_t*)b;
    return (x > y) - (x < y);
}

static void timed_report(TIMED* t) {
    unsigned n = t->n < TIMES ? t->n : TIMES;
    if (n != 0) {
        qsort(t->us, n, sizeof t->us[0], by_size);
        host_log("state: %u %s: %.1f us on average, half below %u, 95 %% below %u, 99 %% below %u, at most %u", t->n, t->name, t->sum / t->n,
                 t->us[n / 2], t->us[n * 95 / 100], t->us[n * 99 / 100], t->us[n - 1]);
    }
}

typedef struct {
    char *at, *truth;
    size_t n;
    uint16_t* times;
} AREA;
static AREA area[3];

#ifdef _WIN32
/* all of the program's data, as each frame that may be gone back to found it */
extern char _data_start__[], _data_end__[], _bss_start__[], _bss_end__[];
static struct {
    char *at, *was[MOST];
    size_t n;
    uint16_t* times;
} host[3];

static void host_keep(unsigned i) {
    int k;
    if (getenv("DOA2_STATE_HOST") == NULL || (getenv("DOA2_STATE_HOST_FROM") != NULL && naomi_frames() < (unsigned)atoi(getenv("DOA2_STATE_HOST_FROM")))) {
        return;
    }
    host[0].at = _data_start__, host[0].n = (size_t)(_data_end__ - _data_start__);
    host[1].at = _bss_start__, host[1].n = (size_t)(_bss_end__ - _bss_start__);
    host[2].at = (char*)(uintptr_t)NAOMI_RAM_BASE, host[2].n = NAOMI_RAM_SIZE;
    for (k = 0; k < 3; k++) {
        if (host[k].was[i] == NULL) {
            host[k].was[i] = malloc(host[k].n);
        }
        if (host[k].times == NULL) {
            host[k].times = calloc(host[k].n, 2);
        }
        memcpy(host[k].was[i], host[k].at, host[k].n);
    }
}

static void host_compare(unsigned i) {
    size_t j;
    int k;
    for (k = 0; k < 3 && host[k].was[i] != NULL; k++) {
        for (j = 0; j < host[k].n; j++) {
            if (j % 4096 == 0 && j + 4096 <= host[k].n && memcmp(host[k].at + j, host[k].was[i] + j, 4096) == 0) {
                j += 4095;
                continue;
            }
            host[k].times[j] += host[k].at[j] != host[k].was[i][j] && host[k].times[j] < 65535;
        }
    }
}

static void host_report(void) {
    FILE* f = getenv("DOA2_STATE_HOST") != NULL ? fopen(getenv("DOA2_STATE_HOST"), "w") : NULL;
    size_t j;
    int k;
    for (k = 0; f != NULL && k < 3; k++) {
        for (j = 0; j < host[k].n; j++) {
            if (host[k].times != NULL && host[k].times[j] != 0) {
                fprintf(f, "%08lX %u\n", (unsigned long)(uintptr_t)(host[k].at + j), host[k].times[j]);
            }
        }
    }
    if (f != NULL) {
        fclose(f);
    }
}
#else
#define host_keep(i)
#define host_compare(i)
#define host_report()
#endif

int state_test_on(void) {
    if (back < 0) {
        const char* e = getenv("DOA2_STATE_TEST");
        back = e != NULL ? atoi(e) : 0;
        back = back < MOST ? back : MOST - 1;
        from = getenv("DOA2_STATE_FROM") != NULL ? (unsigned)atoi(getenv("DOA2_STATE_FROM")) : 2;
        e = getenv("DOA2_STATE_CHECK");
        check = e != NULL ? atoi(e) : 0;
        e = getenv("DOA2_STATE_WRONG");
        wrong = e == NULL || atoi(e) != 0;
        state_no_sway = getenv("DOA2_STATE_NOSWAY") != NULL;
        e = getenv("DOA2_STATE_DRAW");
        draw = e != NULL ? atoi(e) : 0;
        e = getenv("DOA2_STATE_UNSEEN");
        state_all_drawn = e != NULL && atoi(e) == 0;
        e = getenv("DOA2_STATE_MEND");
        mend = e == NULL || atoi(e) != 0;
        e = getenv("DOA2_STATE_LOADS");
        in_match = getenv("DOA2_STATE_ALL") == NULL || atoi(getenv("DOA2_STATE_ALL")) == 0;
        state_over_loads = !in_match && (e == NULL || atoi(e) != 0);
        e = getenv("DOA2_STATE_DIFFS");
        diffs = e != NULL ? fopen(e, "w") : NULL;
    }
    return back > 0;
}

/* the tables that no state holds, as they are when the check begins: none may be written to */
static char* tables;

static void tables_check(int first) {
    const STATE_OUT* o;
    size_t n = 0;
    for (o = state_out; o->n != 0; o++) {
        n += o->table && o->stages == 0 ? o->n : 0;
    }
    if (first) {
        tables = malloc(n);
    }
    for (o = state_out, n = 0; tables != NULL && o->n != 0; o++) {
        if (o->table && o->stages == 0) {
            if (!first && memcmp(tables + n, o->at, o->n) != 0) {
                host_log("state: a table was written to, at or after %s", o->name);
                exit(2);
            }
            memcpy(tables + n, o->at, o->n);
            n += o->n;
        }
    }
}

static void begin(void) {
    const HOST_SPAN* s = &arc_program.span;
    int i;
    begun = 1;
    if (!state_init()) {
        exit(2);
    }
    tables_check(1);
    for (i = 0; i <= back; i++) {
        fr[i].s = state_new();
    }
    area[0].at = s->data, area[0].n = (size_t)(s->data_end - s->data);
    area[1].at = s->bss, area[1].n = (size_t)(s->bss_end - s->bss);
    area[2].at = (char*)(uintptr_t)RAM_LO, area[2].n = RAM_HI - RAM_LO;
    for (i = 0; check && i < 3; i++) {
        area[i].truth = malloc(area[i].n);
        area[i].times = calloc(area[i].n, sizeof(uint16_t));
        if (area[i].truth == NULL || area[i].times == NULL) {
            host_log("state: no memory for the check");
            exit(2);
        }
    }
}

/* a wrong guess: the other player's buttons, or some of its own */
static uint32_t guess(uint32_t keys, unsigned n) {
    static uint32_t seed = 1;
    seed = seed * 0x41C64E6Du + 0x3039u;
    return n % 3 == 0 ? 0 : n % 3 == 1 ? (seed >> 8 & 0x3F80) : keys ^ (seed >> 16 & 0x0F80);
}

/* first: the frame the state was kept for, whose vertical blanks are in it */
static void run(FRAME* f, int other, int first) {
    if (other) {
        state_test_in->player[0] = guess(f->in.player[0], count + frames);
        state_test_in->player[1] = guess(f->in.player[1], count / 7);
    } else {
        *state_test_in = f->in;
    }
    if (!first) {
        naomi_blanks_end();
        naomi_blanks(f->waited, f->drawn, f->blanks);
    }
    naomi_run_frame();
}

static void load(const STATE* s) {
    uint64_t t = host_clock_us();
    if (!state_load(s)) {
        host_log("state: it doesn't go back so far");
        exit(2);
    }
    timed(&load_t, t);
}

static void again(int other) {
    uint64_t t, t0 = host_clock_us();
    int k, was = rd_discard;
    load(fr[(count - (unsigned)back + 1) % (unsigned)(back + 1)].s);
    host_compare((count - (unsigned)back + 1) % (unsigned)(back + 1));
    state_again = 1;
    rd_discard = 1;
    for (k = back - 1; k >= 0; k--) {
        FRAME* f = &fr[(count - (unsigned)k) % (unsigned)(back + 1)];
        rd_discard = draw != 1 || k > 0 || other;
        if (k < back - 1) {
            t = host_clock_us();
            state_save(f->s);
            timed(&resave_t, t);
        }
        t = host_clock_us();
        run(f, other, k == back - 1);
        timed(&again_t, t);
    }
    state_again = 0;
    rd_discard = was;
    timed(&back_t, t0);
}

void state_test_frame(HOST_INPUT* in) {
    FRAME* f;
    uint64_t t;
    state_test_in = in;
    if ((getenv("DOA2_HUNT") != NULL ? hunt_tracing() == 0 : naomi_frames() < from) || (in_match && !net_match())) {
        if (begun) {
            frames = 0;
            rd_discard = draw == 1 ? 0 : rd_discard;    /* drawn as ever between the checked parts */
        }
        rd_discard = draw == 2 ? 1 : rd_discard;
        return;
    }
    if (!begun) {
        begin();
    }
    count++;
    frames++;
    f = &fr[count % (unsigned)(back + 1)];
    f->in = *state_test_in;
    naomi_blanks_get(&f->waited, f->drawn, &f->blanks);
    t = host_clock_us();
    host_keep(count % (unsigned)(back + 1));
    state_save(f->s);
    timed(&save_t, t);
    size_sum += (double)state_size(f->s);
    size_most = state_size(f->s) > size_most ? state_size(f->s) : size_most;
    stack_most = state_stack_size(f->s) > stack_most ? state_stack_size(f->s) : stack_most;
    began = host_clock_us();
    if (draw == 1) {
        rd_discard = frames >= (unsigned)back;
    } else if (draw == 2) {
        rd_discard = 1;
    }
}

static void compare(void) {
    const char *lo = NULL, *hi = NULL;
    int i, any = 0;
    size_t k, b;
    for (i = 0; i < 3; i++) {
        for (b = 0; b < area[i].n; b += 4096) {
            size_t n = area[i].n - b < 4096 ? area[i].n - b : 4096;
            if (memcmp(area[i].at + b, area[i].truth + b, n) == 0) {
                continue;
            }
            const char *first = NULL, *end = NULL;
            for (k = b; k < b + n; k++) {
                if (area[i].at[k] != area[i].truth[k]) {
                    area[i].times[k] += area[i].times[k] < 65535;
                    if (diffs != NULL && any == 0) {
                        fprintf(diffs, "%u", naomi_frames());
                    }
                    if (diffs != NULL && i < 2) {
                        fprintf(diffs, " %lX", (unsigned long)(uintptr_t)(area[i].at + k));
                    }
                    first = first == NULL ? area[i].at + k : first;
                    end = area[i].at + k;
                    if (mend) {
                        area[i].at[k] = area[i].truth[k];
                    }
                    any++;
                    lo = lo == NULL ? area[i].at + k : lo;
                    hi = area[i].at + k;
                }
            }
            if (diffs != NULL && i == 2) {
                fprintf(diffs, " %lX-%lX", (unsigned long)(uintptr_t)first, (unsigned long)(uintptr_t)end);
            }
        }
    }
    checked++;
    if (diffs != NULL && any != 0) {
        fprintf(diffs, "\n");
    }
    if (any != 0 && leaks++ < 40) {
        host_log("state: %d bytes differ after going back, %08lX to %08lX", any, (unsigned long)(uintptr_t)lo, (unsigned long)(uintptr_t)hi);
    }
}

void state_test_ran(void) {
    int i, look;
    if (!begun || frames == 0) {
        return;
    }
    timed(&first_t, began);
    if (frames < (unsigned)back) {
        return;
    }
    look = check && count % (unsigned)check == 0;
    for (i = 0; look && i < 3; i++) {
        memcpy(area[i].truth, area[i].at, area[i].n);
    }
    if (wrong) {
        again(1);
    }
    again(0);
    if (look) {
        compare();
    }
}

void state_test_report(void) {
    const char* name = getenv("DOA2_STATE_LEAKS");
    unsigned pages, pages_most;
    FILE* f;
    int i;
    size_t k;
    if (!begun || save_t.n == 0) {
        return;
    }
    tables_check(0);
    pages = pages_caught(&pages_most);
    host_log("state: %u bytes at most, %.0f on average (stacks %u); %u pages opened by a write, %u at most between two states; the journal %u at most; %u checks, %u with leaks", (unsigned)size_most,
             size_sum / save_t.n, (unsigned)stack_most, pages, pages_most,
             (unsigned)state_journal_most(), checked, leaks);
    timed_report(&save_t);
    timed_report(&load_t);
    timed_report(&first_t);
    timed_report(&again_t);
    timed_report(&resave_t);
    timed_report(&back_t);
#ifdef DOA2_NETPROF
    {
        extern uint64_t net_us[2][19];
        uint64_t hz = host_clock_us(), t = __rdtsc();
        double tick;
        while (host_clock_us() - hz < 50000) {
        }
        tick = (double)(__rdtsc() - t) / 50000.0;
        for (i = 0; i < 19; i++) {
            if (net_us[1][i] != 0) {
                host_log("task %2d%s: a frame %.2f us, one run again %.2f", i, i == 18 ? " (cloth, in 13)" : "",
                         (double)net_us[0][i] / tick / naomi_frames(), (double)net_us[1][i] / tick / (again_t.n ? again_t.n : 1));
            }
        }
    }
#endif
    host_report();
    if (diffs != NULL) {
        fclose(diffs);
    }
    f = name != NULL && check ? fopen(name, "w") : NULL;
    for (i = 0; f != NULL && i < 3; i++) {
        for (k = 0; k < area[i].n; k++) {
            if (area[i].times[k] != 0) {
                fprintf(f, "%08lX %u\n", (unsigned long)(uintptr_t)(area[i].at + k), area[i].times[k]);
            }
        }
    }
    if (f != NULL) {
        fclose(f);
    }
}
