/*
 * nl_late.c  See nl_late.h
 */

#ifdef _WIN32
#include <windows.h>
#else
#define _GNU_SOURCE
#include <pthread.h>
#include <sched.h>
#include <semaphore.h>
#include <time.h>
#ifdef __linux__
#include <linux/futex.h>
#include <sys/syscall.h>
#include <unistd.h>
#endif
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "naomi_host.h"
#include "nl_late.h"
#include "nl_param.h"
#include "prof.h"
#include "who_runs.h"

#define RING 0x400000u          /* bytes: some frames', with the models copied into them */
#define MODELS 4096             /* noted and not drawn yet, at most */
#define WAKE 2048               /* so many bytes are worth waking the thread for */
#define SPIN 2000               /* looks at the drawing, some 15 us of them, before the game's thread sleeps for it */
#define LONG_US 100000u         /* a wait so long says where every thread is, */
#define LONG_TOLD 8             /* the first ones of a run */
#define STUCK_US 5000000u       /* the kit itself gives a core that hangs 3 seconds, and says so */
#define SHARE_MOST 85           /* % of a processor, for all of this program's threads there: at 95, Linux gives the
                                   ordinary tasks they keep off it 50 ms of the second in one piece */
#define SHARE_ROOM 20           /* % under that: the game's processor has room for the sound again */
#define GIVEN_UP 60             /* frames drawn by the game's thread after that */
#define ROOM_US 14000u          /* after a way back a frame's end waits for its drawing so long from the turn's begin, */
#define BEHIND_MOST 3           /* and so many frames in a row may end before theirs: the swap gives a refresh up at four */

enum { OFF, THREAD, LAZY };

typedef struct {
    void (*run)(const void* d);         /* NULL: the ring goes on at its beginning */
    uint32_t size;                      /* the whole note's */
    const uint8_t* obj;                 /* DOA2_LATE_SUM: its model, */
    uint32_t sum;                       /* and that one's sum when it was noted */
} NOTE;

static int way;
static int direct;                      /* frames left that the game's thread draws itself */
static uint8_t ring[RING] __attribute__((aligned(64)));
/* counted on and on; the noting thread moves head, the drawing one tail */
static uint32_t head __attribute__((aligned(64)));
static uint32_t tail __attribute__((aligned(64)));
static int sleeping __attribute__((aligned(64)));
/* the game's thread sleeps until the drawing is past this place: waiter is 1 from when it says so until the drawing has
   seen it there, and wakes it */
static uint32_t wanted;
static int waiter __attribute__((aligned(64)));
static int spin_only;                   /* DOA2_LATE_SPIN=1: it never sleeps, as before, to find what that starves */
static int share_most = SHARE_MOST;     /* DOA2_LATE_GUARD=N: so many % in its place; 0: no frame is given back */
int (*nl_late_sound)(int beside_game);
static int sound_wanted = 1;            /* DOA2_LATE_SOUND */
static int sound_beside;                /* it is on the game's processor */
static unsigned sound_there, sound_away;
static int ahead;                       /* DOA2_LATE_AHEAD=1: the game's thread goes on while the frame it has noted is being
                                           drawn, and waits at a frame's end for the one before. The core then gets a frame
                                           up to one refresh later than the game made it; as it comes, a frame's end waits
                                           for the frame itself, and only the drawing inside a frame is beside the game */
/* A way back: the game runs older frames again before the one it draws, on its own processor, and the drawing has
   nothing to do meanwhile. That frame's end then waits for its drawing only while the refresh is not near, and goes on;
   so do the next ones, each a frame ahead at most, until the drawing has caught up, which it does by what a frame's
   drawing is shorter than a refresh */
static unsigned room_us = ROOM_US;      /* DOA2_LATE_ROOM=N us; 0: a way back changes nothing */
static int went_back;                   /* in this turn */
static int marked;                      /* the turn's begin is known: */
static uint64_t turn_from;
static unsigned turn_closed;            /* the frame the last turn ended with */
static int behind;                      /* frames in a row whose end didn't wait for their drawing */
static unsigned ran_on_back, ran_on_row;
static const void* doing;               /* the routine of the note being carried out, for a wait that is long */
static struct {
    const uint8_t* obj;                 /* the model, */
    uint32_t at, end;                   /* its place, and the ring's place after its note */
    uint32_t size;                      /* its bytes; 0: nobody has asked yet */
    int copied;                         /* the note has a copy of it, and nobody waits for that */
} model[MODELS] __attribute__((aligned(64)));
static uint32_t model_head, model_tail;
static NOTE* now;                       /* the one being filled in */
static union {
    uint8_t at[0x4000];
    uint64_t align;
} one;                                  /* carried out at once */
static uint32_t frame_end;              /* the last whole frame's */
static int stopping, summing;

/* ---- the waits, by the place that asked ---- */

#define ASKERS 64
static struct {
    const void* who;
    uint32_t obj;                       /* the last model waited for */
    unsigned asked, waited;
    uint64_t us, bytes;                 /* bytes: of the models waited for */
} asker[ASKERS];
static unsigned frames_given_up, long_waits;

/* The models the game writes to while a note of theirs waits to be drawn: a cloth moved and drawn several times in a
   frame, a part of a body bent anew in each. Their next notes hold a copy, and nobody waits. A copy that was needed, not
   drawn yet when the game wrote to the model again, keeps the model among them */
#define WARM 1024                   /* places for them, by their address, */
#define WARM_TRIES 4                /* one of so many in a row */
#define WARM_FRAMES 8               /* no longer, when no copy was needed for so long */
#define WARM_MOST 0x40000u          /* bytes: a longer one is waited for (DOA2_LATE_COPY sets it, 0: none is copied) */
static struct {
    uint32_t at;
    unsigned frame;                     /* a copy of it was last needed, or a wait for it */
} warm[WARM];
static uint32_t warm_most = WARM_MOST;
static unsigned copies, spared, too_long;
static uint64_t copied;
static uint32_t copied_most, too_long_most;

static void count(const void* who, uint32_t obj, int waited, uint64_t us, uint32_t bytes) {
    int i;
    for (i = 0; i < ASKERS - 1 && asker[i].who != who && asker[i].who != NULL; i++) {
    }
    asker[i].who = who;
    asker[i].asked++;
    if (waited) {
        asker[i].obj = obj;
        asker[i].waited++, asker[i].us += us, asker[i].bytes += bytes;
    }
}

/* DOA2_WHO=1: the threads' shares of the processors into the log at the end, the drawing at once too; N above 1: and
   where each thread is, every N frames */
static int who_wanted(void) {
    static int n = -1;
    if (n < 0) {
        n = getenv("DOA2_WHO") != NULL ? atoi(getenv("DOA2_WHO")) : 0;
    }
    return n;
}

void nl_late_said(void) {
    int i;
    if (host_log_full() && (way != OFF || who_wanted())) {
        who_runs_said();
    }
    if (way == OFF) {
        return;
    }
    if (sound_there != 0) {
        host_detail("late drawing: the sound put on the game's processor %u times, and taken off it %u times for want of room there",
                 sound_there, sound_away);
    }
    host_detail("late drawing: %u frames given back to the game's thread; %u waits of more than %u ms", frames_given_up, long_waits,
             LONG_US / 1000);
    host_detail("late drawing: %u frames' ends went on before their drawing was done after a way back, %u more until it had caught "
             "up", ran_on_back, ran_on_row);
    host_detail("late drawing: %u models copied, %u KB, the longest %u bytes, which spared %u waits; %u times one was too long, "
             "the longest %u bytes", copies, (unsigned)(copied >> 10), (unsigned)copied_most, spared, too_long,
             (unsigned)too_long_most);
    for (i = 0; i < ASKERS && asker[i].who != NULL; i++) {
        host_detail("late drawing: %08X asked %u times, waited %u, %.1f ms, for %u KB of models, the last %08X",
                 (unsigned)(uintptr_t)asker[i].who, asker[i].asked, asker[i].waited, (double)asker[i].us / 1e3,
                 (unsigned)(asker[i].bytes >> 10), (unsigned)asker[i].obj);
    }
}

/* ---- a model's sum ---- */

static size_t size_of(const uint8_t* obj) {
    const uint8_t* at = obj + 24;
    uint32_t w;
    int32_t len;
    for (memcpy(&w, at, 4); w != 0; memcpy(&w, at, 4)) {
        memcpy(&len, at + 76, 4);
        at += 80 + len;
    }
    return (size_t)(at + 4 - obj);
}

static uint32_t sum_of(const uint8_t* obj) {
    const uint8_t *p = obj, *end = obj + size_of(obj);
    uint32_t sum = 0, w;
    for (; p < end; p += 4) {
        memcpy(&w, p, 4);
        sum = (sum << 1 | sum >> 31) + w;
    }
    return sum;
}

static void check(const NOTE* n, const char* when) {
    static unsigned bad;
    int stage, p1, p2;
    if (n->obj != NULL && sum_of(n->obj) != n->sum && bad++ < 40) {
        host_scene(&stage, &p1, &p2);
        host_log("late drawing: the model at %08X has changed %s, frame %u, stage %d", (unsigned)(uintptr_t)n->obj, when,
                 naomi_frames(), stage);
    }
}

/* ---- the two threads' sleeps: the drawing's for more notes, the game's for the drawing to be past a place ---- */

#ifdef _WIN32
static HANDLE thread, more, reached;
static void wake(void) { ReleaseSemaphore(more, 1, NULL); }
static void rest(void) { WaitForSingleObject(more, INFINITE); }
static void yield(void) { SwitchToThread(); }
static void there(void) { ReleaseSemaphore(reached, 1, NULL); }
static void sleep_for(unsigned us) { WaitForSingleObject(reached, (us + 999) / 1000); }
#else
static pthread_t thread;
static int threaded;
static sem_t more;
static void wake(void) { sem_post(&more); }
static void rest(void) { while (sem_wait(&more) != 0) { } }
#ifdef __arm__
static void yield(void) { __asm__ volatile("yield"); }
#else
static void yield(void) { sched_yield(); }
#endif
#ifdef __linux__
/* on waiter itself, while it is 1; the time as the call takes it on every Linux, two longs */
static void there(void) { syscall(SYS_futex, &waiter, FUTEX_WAKE_PRIVATE, 1, NULL, NULL, 0); }
static void sleep_for(unsigned us) {
    struct {
        long s, ns;
    } t = { (long)(us / 1000000), (long)(us % 1000000) * 1000 };
    syscall(SYS_futex, &waiter, FUTEX_WAIT_PRIVATE, 1, &t, NULL, 0);
}
#else
static void there(void) { }
static void sleep_for(unsigned us) { nanosleep(&(struct timespec){ 0, us < 1000 ? (long)us * 1000 : 1000000 }, NULL); }
#endif
#endif

/* ---- the drawing's side ---- */

/* the note at the tail; 0: there is none */
static int step(void) {
    uint32_t t = tail;
    const NOTE* n;
    if (t == __atomic_load_n(&head, __ATOMIC_ACQUIRE)) {
        return 0;
    }
    n = (const NOTE*)&ring[t % RING];
    if (n->run != NULL) {
        if (summing) {
            check(n, "before it was drawn");
        }
        __atomic_store_n(&doing, (const void*)n->run, __ATOMIC_RELAXED);
        n->run(n + 1);
        if (summing) {
            check(n, "while it was drawn");
        }
    }
    /* the game's thread sets waiter and then looks at tail; this sets tail and then looks at waiter: one of them sees */
    __atomic_store_n(&tail, t + n->size, __ATOMIC_SEQ_CST);
    if (__atomic_load_n(&waiter, __ATOMIC_RELAXED) && (int32_t)(t + n->size - __atomic_load_n(&wanted, __ATOMIC_RELAXED)) >= 0 &&
        __atomic_exchange_n(&waiter, 0, __ATOMIC_SEQ_CST)) {
        there();
    }
    return 1;
}

int nl_late_more(void) {
    const NOTE* n = (const NOTE*)&ring[tail % RING];
    return way != OFF && !direct && __atomic_load_n(&head, __ATOMIC_ACQUIRE) != tail + n->size;
}

static void work(void) {
    host_float_mode_game();
    while (!__atomic_load_n(&stopping, __ATOMIC_ACQUIRE)) {
        PROF_START(t);
        while (step()) {
        }
        PROF_STOP(PZ_LATE, t);
        __atomic_store_n(&sleeping, 1, __ATOMIC_SEQ_CST);
        if (__atomic_load_n(&head, __ATOMIC_SEQ_CST) == tail && !__atomic_load_n(&stopping, __ATOMIC_SEQ_CST)) {
            rest();
        }
        __atomic_store_n(&sleeping, 0, __ATOMIC_SEQ_CST);
    }
}

#ifdef _WIN32
static DWORD WINAPI entry(void* arg) {
    (void)arg;
    work();
    return 0;
}

static int begin(void) {
    more = CreateSemaphoreA(NULL, 0, 0x7FFFFFFF, NULL);
    reached = CreateSemaphoreA(NULL, 0, 0x7FFFFFFF, NULL);
    thread = more != NULL && reached != NULL ? CreateThread(NULL, 0, entry, NULL, 0, NULL) : NULL;
    return thread != NULL;
}

static void finish(void) {
    WaitForSingleObject(thread, INFINITE);
}
#else
static void* entry(void* arg) {
    (void)arg;
#ifdef __linux__
    pthread_setname_np(pthread_self(), "doa2-drawing");
#endif
#ifdef __arm__
    {   /* beside the game's thread, before the ordinary tasks and behind the sound */
        struct sched_param sp = { .sched_priority = 4 };
        cpu_set_t set;
        CPU_ZERO(&set);
        CPU_SET(1, &set);
        if (sched_setaffinity(0, sizeof set, &set) != 0 || sched_setscheduler(0, SCHED_FIFO, &sp) != 0) {
            host_log("late drawing: not on the second processor by itself");
        }
    }
#endif
    work();
    return NULL;
}

static int begin(void) {
    pthread_attr_t at;
    pthread_attr_init(&at);
#ifdef __arm__
    {   /* it starts on its processor: on the game's thread's own, which a new thread is given too, it would wait behind it */
        cpu_set_t set;
        CPU_ZERO(&set);
        CPU_SET(1, &set);
        pthread_attr_setaffinity_np(&at, sizeof set, &set);
    }
#endif
    threaded = sem_init(&more, 0, 0) == 0 &&
               (pthread_create(&thread, &at, entry, NULL) == 0 || pthread_create(&thread, NULL, entry, NULL) == 0);
    pthread_attr_destroy(&at);
    return threaded;
}

static void finish(void) {
    pthread_join(thread, NULL);
}
#endif

/* ---- the game's side ---- */

void nl_late_init(void) {
    const char *e = getenv("DOA2_LATE"), *s = getenv("DOA2_LATE_SUM"), *v = config_get("second_core");
    static int begun;
    int want = nl_send == NL_SEND_CORE ? THREAD : OFF;
    if (e != NULL) {
        want = atoi(e);
    } else if (v != NULL && nl_send == NL_SEND_CORE) {
        want = strcmp(v, "on") == 0 || atoi(v) != 0 ? THREAD : OFF;
    }
#ifdef DOA2_COUNT
    want = OFF;
#endif
    if (!begun && (want != OFF || who_wanted())) {
        begun = 1;
        who_runs_begin();
    }
    if (way != OFF || want == OFF || nl_send == NL_SEND_NONE) {
        return;
    }
    summing = s != NULL && atoi(s) != 0;
    if (getenv("DOA2_LATE_COPY") != NULL) {
        warm_most = (uint32_t)strtoul(getenv("DOA2_LATE_COPY"), NULL, 0);
    }
    spin_only = getenv("DOA2_LATE_SPIN") != NULL && atoi(getenv("DOA2_LATE_SPIN")) != 0;
    sound_wanted = getenv("DOA2_LATE_SOUND") == NULL || atoi(getenv("DOA2_LATE_SOUND")) != 0;
    if (getenv("DOA2_LATE_GUARD") != NULL) {
        share_most = atoi(getenv("DOA2_LATE_GUARD"));
    }
    ahead = getenv("DOA2_LATE_AHEAD") != NULL && atoi(getenv("DOA2_LATE_AHEAD")) != 0;
    if (getenv("DOA2_LATE_ROOM") != NULL) {
        room_us = (unsigned)atoi(getenv("DOA2_LATE_ROOM"));
    }
    way = want == LAZY || begin() ? want : OFF;
    host_log(way == THREAD ? "late drawing: by a thread" : way == LAZY ? "late drawing: as late as it may" : "late drawing: no thread");
}

void nl_late_end(void) {
    if (way == OFF) {
        return;
    }
    nl_late_wait();
    if (way == THREAD) {
        __atomic_store_n(&stopping, 1, __ATOMIC_SEQ_CST);
        wake();
        finish();
    }
    way = OFF;
}

static void wake_up(void) {
    __atomic_thread_fence(__ATOMIC_SEQ_CST);
    if (__atomic_load_n(&sleeping, __ATOMIC_RELAXED) && __atomic_exchange_n(&sleeping, 0, __ATOMIC_SEQ_CST)) {
        wake();
    }
}

static int past(uint32_t end) {
    return (int32_t)(__atomic_load_n(&tail, __ATOMIC_ACQUIRE) - end) >= 0;
}

static void long_said(uint32_t end, const char* why) {
    host_log("late drawing: the game's thread has waited %u ms for it; it has %u bytes of notes to go and is in the one of %08X",
             LONG_US / 1000, (unsigned)(end - __atomic_load_n(&tail, __ATOMIC_ACQUIRE)),
             (unsigned)(uintptr_t)__atomic_load_n(&doing, __ATOMIC_RELAXED));
    who_runs_now(why);
}

/* until the drawing is past END, or the clock is at UNTIL where that is not 0; what it took, 0: nothing. A few looks, for
   a note that is nearly done; then the game's thread sleeps and leaves its processor to whatever else is there, which the
   drawing may itself be waiting for */
static uint64_t wait_for(uint32_t end, uint64_t until) {
    uint64_t from, us, at = 0;
    unsigned n;
    int told = 0;
    if (past(end)) {
        return 0;
    }
    from = host_clock_us();
    PROF_START(t);
    if (way == LAZY) {
        uint32_t was = host_float_mode();
        host_float_mode_game();
        while (!past(end) && step()) {
        }
        host_float_mode_back(was);
    } else {
        wake_up();
        for (n = 0; n < SPIN && !past(end); n++) {
            yield();
        }
        while (!past(end)) {
            if (until != 0 && (at = host_clock_us()) >= until) {
                break;
            }
            if (spin_only) {
                for (n = 0; n < 0x4000 && !past(end); n++) {
                    yield();
                }
            } else {
                __atomic_store_n(&wanted, end, __ATOMIC_RELAXED);
                __atomic_store_n(&waiter, 1, __ATOMIC_SEQ_CST);
                if (!past(end)) {
                    sleep_for(until != 0 && until - at < LONG_US ? (unsigned)(until - at) : LONG_US);
                }
                __atomic_store_n(&waiter, 0, __ATOMIC_SEQ_CST);
            }
            us = host_clock_us() - from;
            if (us > STUCK_US) {
                host_log("late drawing: it stands still, and the program ends");
                who_runs_now("the drawing stands still");
                exit(13);               /* main_mister.c's EXIT_ERROR: the wrapper puts the menu back */
            }
            if (us > LONG_US && !told) {
                told = 1;
                long_waits++;
                if (long_waits <= LONG_TOLD && host_log_full()) {
                    long_said(end, "the game's thread waits for the drawing");
                }
            }
        }
    }
    PROF_STOP(PZ_LATE_WAIT, t);
    return host_clock_us() - from;
}

void nl_late_wait(void) {
    if (way != OFF && !past(head)) {
        count(__builtin_return_address(0), 0, 1, wait_for(head, 0), 0);
    }
}

/* a wait of the notes' own, for room or at a frame's end */
static void wait_own(const void* who, uint32_t end) {
    uint64_t us = wait_for(end, 0);
    count(who, 0, us != 0, us, 0);
}

/* the turn begins with its first note, or with the way back before it */
static void turn_begun(void) {
    marked = 1;
    turn_from = host_clock_us();
}

void nl_late_back(void) {
    if (way == THREAD && !ahead && room_us != 0) {
        went_back = 1;
        if (!marked) {
            turn_begun();
        }
    }
}

void* nl_late_put(void (*run)(const void* d), size_t n) {
    uint32_t size = (uint32_t)(sizeof(NOTE) + n + 15) & ~15u, left = RING - head % RING;
    if (way == OFF || direct) {
        now = (NOTE*)one.at;
        now->run = run;
        return now + 1;
    }
    if (!marked && naomi_frames() != turn_closed) {
        turn_begun();
    }
    if (left < size) {
        if (head + left + size - tail > RING) {
            wait_own((const void*)nl_late_put, head + left + size - RING);
        }
        *(NOTE*)&ring[head % RING] = (NOTE){ NULL, left, NULL, 0 };
        __atomic_store_n(&head, head + left, __ATOMIC_RELEASE);
    } else if (head + size - tail > RING) {
        wait_own((const void*)nl_late_put, head + size - RING);
    }
    now = (NOTE*)&ring[head % RING];
    now->run = run, now->size = size, now->obj = NULL;
    return now + 1;
}

/* one address for the NAOMI's memory, however it is seen */
static uint32_t place_of(const void* p) {
    uint32_t a = (uint32_t)(uintptr_t)p;
    return a - NAOMI_RAM_P2 < NAOMI_RAM_SIZE ? a - NAOMI_RAM_P2 + NAOMI_RAM_BASE : a;
}

/* the note being filled in reads the model, or has size bytes of it as a copy */
static void go(const void* obj, size_t size) {
    static uint32_t woken;
    if (way == OFF || direct) {
        now->run(now + 1);
        return;
    }
    if (obj != NULL) {
        while (model_tail != model_head && past(model[model_tail % MODELS].end)) {
            model_tail++;
        }
        if (model_head - model_tail == MODELS) {
            wait_own((const void*)nl_late_go, model[model_tail++ % MODELS].end);
        }
        model[model_head % MODELS].obj = obj;
        model[model_head % MODELS].at = place_of(obj);
        model[model_head % MODELS].size = (uint32_t)size;
        model[model_head % MODELS].copied = size != 0;
        model[model_head++ % MODELS].end = head + now->size;
        if (summing && size == 0) {
            now->obj = obj, now->sum = sum_of(obj);
        }
    }
    __atomic_store_n(&head, head + now->size, __ATOMIC_RELEASE);
    if (way == THREAD && head - woken >= WAKE && __atomic_load_n(&sleeping, __ATOMIC_RELAXED)) {
        woken = head;
        wake_up();
    }
}

void nl_late_go(const void* obj) {
    go(obj, 0);
}

void nl_late_go_copy(const void* own, size_t size) {
    go(own, size);
}

static unsigned warm_at(uint32_t at) {
    return (at >> 3) * 2654435761u >> 22;
}

static int is_warm(uint32_t at) {
    unsigned i = warm_at(at), k;
    for (k = 0; k < WARM_TRIES; k++) {
        if (warm[(i + k) % WARM].at == at) {
            return naomi_frames() - warm[(i + k) % WARM].frame < WARM_FRAMES;
        }
    }
    return 0;
}

static void warm_needed(uint32_t at) {
    unsigned i = warm_at(at), k, j;
    int to = -1;
    for (k = 0; k < WARM_TRIES; k++) {
        j = (i + k) % WARM;
        if (warm[j].at == at) {
            to = (int)j;
            break;
        }
        if (to < 0 && (warm[j].at == 0 || naomi_frames() - warm[j].frame >= WARM_FRAMES)) {
            to = (int)j;
        }
    }
    to = to < 0 ? (int)i : to;      /* all of them warm: the first gives way */
    warm[to].at = at, warm[to].frame = naomi_frames();
}

/* The notes not drawn yet that read the n bytes at AT are waited for. Of the models that begin in them, all, as a file or
   an older state is laid over them; of those that begin before, only the nearest can reach there, as models don't lie in
   one another, and it does if it is long enough: that one is written into, and warm from now on. A note with a copy of
   it is not waited for, and shows that the copy was needed */
void nl_late_touch_by(const void* at, size_t n, const void* who) {
    uint32_t a = place_of(at), i, found = 0, end = 0, below = 0, below_end = 0, bytes = 0, last = 0;
    int wait = 0, nearest = 0, reads = 0, kept = 0;
    if (way == OFF) {
        return;
    }
    while (model_tail != model_head && past(model[model_tail % MODELS].end)) {
        model_tail++;
    }
    for (i = model_tail; i != model_head; i++) {
        uint32_t m = model[i % MODELS].at;
        if (m > a) {
            if (m - a < n && !model[i % MODELS].copied) {
                wait = 1, found = m, end = model[i % MODELS].end;
            }
        } else if (!nearest || m >= below) {
            if (!nearest || m > below) {
                reads = kept = 0;
            }
            nearest = 1, below = m, last = i;
            if (model[i % MODELS].copied) {
                kept = 1;
            } else {
                reads = 1, below_end = model[i % MODELS].end;
            }
        }
    }
    if (nearest) {
        uint32_t* size = &model[last % MODELS].size;
        if (*size == 0) {
            *size = (uint32_t)size_of(model[last % MODELS].obj);
        }
        if (a - below < *size) {
            warm_needed(below);
            spared += kept && !reads;
            if (reads && (!wait || (int32_t)(below_end - end) > 0)) {
                found = below, end = below_end;
            }
            wait |= reads, bytes = reads ? *size : 0;
        }
    }
    if (wait) {
        count(who, found, 1, wait_for(end, 0), bytes);
    } else {
        count(who, 0, 0, 0, 0);
    }
}

size_t nl_late_copied(const void* obj) {
    uint32_t a = place_of(obj), size;
    if (way == OFF || direct || !is_warm(a)) {
        return 0;
    }
    size = (uint32_t)size_of(obj);
    if (size > warm_most) {
        too_long++;
        too_long_most = size > too_long_most ? size : too_long_most;
        return 0;
    }
    copies++, copied += size;
    copied_most = size > copied_most ? size : copied_most;
    return size;
}

/* ---- the frame's end ---- */

#ifdef __linux__
static uint64_t cpu_us(clockid_t which) {
    struct timespec t;
    clock_gettime(which, &t);
    return (uint64_t)t.tv_sec * 1000000u + (uint64_t)t.tv_nsec / 1000u;
}

/* what this program's other threads took over the last second or so, as parts of a processor. game: what the game's
   thread took, which calls this; own: the drawing's part of the others'. The rest of theirs is the sound's, nearly all */
static double others_share(double* game, double* own) {
    static struct {
        uint64_t at, all, played, drew;
    } was[64];
    static unsigned n;
    static clockid_t drawing;
    static int known;
    uint64_t at = cpu_us(CLOCK_MONOTONIC), all = cpu_us(CLOCK_PROCESS_CPUTIME_ID), played = cpu_us(CLOCK_THREAD_CPUTIME_ID), drew;
    unsigned old = n > 60 ? n - 60 : 0;
    double share = 0;
    if (!known) {
        known = pthread_getcpuclockid(thread, &drawing) == 0 ? 1 : -1;
    }
    drew = known > 0 ? cpu_us(drawing) : 0;
    *game = *own = 0;
    if (n >= 60 && at > was[old % 64].at) {      /* a whole second's, not the first frames' */
        double over = (double)(at - was[old % 64].at);
        *game = (double)(played - was[old % 64].played) / over;
        *own = (double)(drew - was[old % 64].drew) / over;
        share = (double)(all - was[old % 64].all) / over - *game;
    }
    was[n % 64].at = at, was[n % 64].all = all, was[n % 64].played = played, was[n % 64].drew = drew;
    n++;
    return share;
}
#else
static double others_share(double* game, double* own) {
    *game = *own = 0;
    return 0;
}
#endif

static int sound_to(int beside_game) {
    if (beside_game == sound_beside) {
        return 1;
    }
    if (nl_late_sound == NULL || !nl_late_sound(beside_game)) {
        sound_wanted = 0;           /* it is kept where it is: not asked again */
        return 0;
    }
    sound_beside = beside_game;
    sound_there += beside_game, sound_away += !beside_game;
    return 1;
}

/* The drawing's processor has the drawing and the sound, the game's the game's thread, which waits for the drawing a good
   part of a frame. So the sound goes beside the game's thread and the drawing has its processor to itself; back where
   the game's thread leaves it no room (a way back's frames); and where the drawing's processor is full all the same, the
   game's thread draws the next frames itself */
static void guard(void) {
    static unsigned told;
    double game, own, others = others_share(&game, &own), sound = others - own;
    double most = (share_most != 0 ? share_most : SHARE_MOST) / 100.0;
    double on_game = game + (sound_beside ? sound : 0), on_drawing = own + (sound_beside ? 0 : sound);
    const char* what = NULL;
    if (others == 0) {
        return;
    }
    if (sound_beside && on_game > most) {
        sound_to(0);
        what = "the sound goes back beside the drawing";
    } else if (on_drawing > most) {
        if (share_most != 0) {
            wait_for(head, 0);
            direct = GIVEN_UP;
            sound_to(0);
        }
        what = share_most != 0 ? "the game's thread draws the next frames itself" : "and nothing is done for it";
    } else if (!sound_beside && sound_wanted && game + sound < most - SHARE_ROOM / 100.0 && sound_to(1)) {
        what = "the sound is made beside the game's thread from here";
    }
    if (what != NULL && told++ < 12) {
        host_detail("late drawing: of a processor the game's thread took %.0f %%, the drawing %.0f, the sound and the rest %.0f: %s",
                 game * 100.0, own * 100.0, sound * 100.0, what);
    }
}

void nl_late_frame(void) {
    uint32_t last = frame_end;
    uint64_t us;
    if (who_wanted() > 1 && naomi_frames() % (unsigned)who_wanted() == 0) {
        who_runs_now("a look");
    }
    if (way == OFF) {
        return;
    }
    if (direct > 0) {
        direct--;
        frames_given_up++;
    } else {
        frame_end = head;
        if (way == THREAD) {
            wake_up();
        }
        /* never more than a frame ahead. As late as it may: no more than that, so that a model changed after its note
           is found out */
        us = wait_for(last, 0);
        if (!ahead && way == THREAD) {
            us += wait_for(head, (went_back || behind > 0) && behind < BEHIND_MOST ? turn_from + room_us : 0);
            if (past(head)) {
                behind = 0;
            } else {
                behind++;
                ran_on_back += went_back != 0, ran_on_row += went_back == 0;
            }
        }
        count((const void*)nl_late_frame, 0, us != 0, us, 0);
        if (way == THREAD) {
            guard();
        }
    }
    went_back = 0, marked = 0, turn_closed = naomi_frames();
}
