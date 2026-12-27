/*
 * state_pages.c  The pages of the game's variables that a state needn't copy
 *
 * Of the 350 KB a state is made of, a frame changes some 25. So a page that nothing has written to for a while is closed:
 * the system stops the first write to it, the page is copied as it was, and opened. States hold the open pages only. On the
 * way back to a state the pages opened since get their copies back. A page that is written to again and again soon stays
 * open for long, so few writes are stopped.
 * The system itself (a file read straight into a page) isn't stopped but fails: pages_ready first.
 * A write costs some 40 us then on the MiSTer, so only a few pages are closed at a time: a frame that writes to all of those
 * just closed isn't long. Nothing is closed but by pages_save, so a session that takes no state pays nothing.
 */

#ifdef _WIN32
#include <windows.h>
#else
#include <signal.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>
#endif
#include <stdlib.h>
#include <string.h>

#include "naomi_host.h"
#include "naomi_input.h"
#include "state_pages.h"

#define SPACE_MOST 4096         /* pages from lo to hi */
#define COPIES_MORE 256         /* copies there is room for, besides one of each page */
#define TURNS 256
#define STATE_LEAST 1024        /* a page with fewer bytes of state isn't worth it */
#define CLOSE_MOST 4            /* pages closed by one save */
#define SPIN 1000               /* looks at the lock before a sleep */
#define SPAN_LEAST 8            /* saves a page stays open after a write */
#define SPAN_MOST 512

typedef struct {
    char* at;
    int closed;
    unsigned span, due;         /* saves it stays open, and the save that closes it */
    unsigned since;             /* the save that closed it */
} PAGE;

typedef struct {
    int page;
    unsigned turn, frame;       /* the last state before the write */
    char* bytes;
} COPY;

static PAGE page[PAGES_MOST];
static int npages, nclosed;
static char *space_lo, *space_hi;
static unsigned short in_space[SPACE_MOST], number[SPACE_MOST];     /* bytes of state; the page's number + 1 */
static COPY* copy;              /* the oldest first; past ncopies, the free ones */
static int ncopies, copies_most;
static unsigned turn, saves, first_turn, caught, caught_before, caught_most;
static int next_page;           /* where the next save looks for pages to close */
static unsigned ids[TURNS], last_id;     /* the state saved last at each turn: a load goes back to its own */
static int sure, on;
static volatile int busy;

/* a write may be stopped on any thread. One that the system prefers must sleep, or the one that has the lock never runs */
static void take(void) {
    int n = 0;
    while (__sync_lock_test_and_set(&busy, 1)) {
        if (++n >= SPIN) {
#ifdef _WIN32
            Sleep(1);
#else
            nanosleep(&(struct timespec){ 0, 50000 }, NULL);
#endif
            n = 0;
        }
    }
}

static void give(void) {
    __sync_lock_release(&busy);
}

static int protect(char* at, size_t n, int closed) {
#ifdef _WIN32
    DWORD was;
    return VirtualProtect(at, n, closed ? PAGE_READONLY : PAGE_READWRITE, &was) != 0;
#else
    return mprotect(at, n, closed ? PROT_READ : PROT_READ | PROT_WRITE) == 0;
#endif
}

static void open_page(PAGE* p) {
    if (p->closed && protect(p->at, PAGE_SIZE_, 0)) {
        p->closed = 0;
        p->due = saves + p->span;
        nclosed--;
    }
}

int pages_find(const char* at) {
    return at >= space_lo && at < space_hi ? number[(at - space_lo) / PAGE_SIZE_] - 1 : -1;
}

/* a write was stopped at at: 1, it may go on */
static int stopped(const char* at) {
    int i = pages_find(at), open;
    PAGE* p;
    if (i < 0) {
        return 0;
    }
    p = &page[i];
    take();
    if (p->closed) {
        if (!sure) {
            COPY* c = &copy[ncopies++];     /* there is one for each closed page */
            c->page = i, c->turn = turn, c->frame = naomi_frames();
            memcpy(c->bytes, p->at, PAGE_SIZE_);
        }
        p->span = saves - p->since >= 2 * p->span ? SPAN_LEAST : p->span * 2 < SPAN_MOST ? p->span * 2 : SPAN_MOST;
        open_page(p);
        caught++;
    }
    open = !p->closed;
    give();
    return open;
}

#ifdef _WIN32
static LONG CALLBACK on_fault(EXCEPTION_POINTERS* e) {
    const EXCEPTION_RECORD* r = e->ExceptionRecord;
    return r->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && r->ExceptionInformation[0] == 1 &&
           stopped((const char*)r->ExceptionInformation[1]) ? EXCEPTION_CONTINUE_EXECUTION : EXCEPTION_CONTINUE_SEARCH;
}

static int catch_faults(void) {
    static void* handler;
    handler = handler != NULL ? handler : AddVectoredExceptionHandler(1, on_fault);
    return handler != NULL;
}
#else
static struct sigaction before;

static void on_fault(int sig, siginfo_t* info, void* context) {
    (void)context;
    if (!stopped(info->si_addr)) {
        sigaction(sig, &before, NULL);      /* not ours: it happens again, and goes where it would have */
    }
}

static int catch_faults(void) {
    struct sigaction a = { 0 }, now;
    if (sysconf(_SC_PAGESIZE) != PAGE_SIZE_ || sigaction(SIGSEGV, NULL, &now) != 0) {
        return 0;
    }
    if ((now.sa_flags & SA_SIGINFO) && now.sa_sigaction == on_fault) {
        return 1;
    }
    before = now;
    a.sa_sigaction = on_fault;
    a.sa_flags = SA_SIGINFO | SA_RESTART;
    sigemptyset(&a.sa_mask);
    return sigaction(SIGSEGV, &a, NULL) == 0;
}
#endif

int pages_begin(char* lo, char* hi) {
    const char* e = getenv("DOA2_STATE_PAGES");
    pages_open();
    npages = 0;
    space_lo = (char*)(((uintptr_t)lo + PAGE_SIZE_ - 1) & ~(uintptr_t)(PAGE_SIZE_ - 1));
    space_hi = (char*)((uintptr_t)hi & ~(uintptr_t)(PAGE_SIZE_ - 1));
    memset(in_space, 0, sizeof in_space);
    memset(number, 0, sizeof number);
    on = (e == NULL || atoi(e) != 0) && space_hi > space_lo && space_hi - space_lo <= (ptrdiff_t)SPACE_MOST * PAGE_SIZE_ && catch_faults();
    if (!on) {
        space_hi = space_lo;
    }
    return on;
}

void pages_add(char* at, size_t n) {
    char* end = at + n;
    while (at < end) {
        char* next = (char*)(((uintptr_t)at / PAGE_SIZE_ + 1) * PAGE_SIZE_);
        size_t k = (size_t)((next < end ? next : end) - at);
        if (at >= space_lo && at < space_hi) {
            size_t i = (size_t)(at - space_lo) / PAGE_SIZE_;
            int had = in_space[i];
            in_space[i] = (unsigned short)(had + (int)k);
            if (had < STATE_LEAST && in_space[i] >= STATE_LEAST && npages < PAGES_MOST) {
                PAGE* p = &page[npages++];
                memset(p, 0, sizeof *p);
                p->at = space_lo + i * PAGE_SIZE_;
                p->span = SPAN_LEAST;
                p->due = saves;
                number[i] = (unsigned short)npages;
            }
        }
        at += k;
    }
}

static int make_room(void) {
    int i, want = npages + COPIES_MORE;
    char* bytes;
    if (copies_most >= want) {
        return 1;
    }
    copy = realloc(copy, (size_t)want * sizeof *copy);
    bytes = malloc((size_t)(want - copies_most) * PAGE_SIZE_);
    if (copy == NULL || bytes == NULL) {
        host_log("state: no memory for the pages");
        exit(2);
    }
    for (i = copies_most; i < want; i++) {
        copy[i].bytes = bytes + (size_t)(i - copies_most) * PAGE_SIZE_;
    }
    copies_most = want;
    return 1;
}

void pages_save(PAGES* s) {
    int i, k, n, left = CLOSE_MOST;
    saves++;
    caught_most = caught - caught_before > caught_most ? caught - caught_before : caught_most;
    caught_before = caught;
    turn++;
    s->turn = turn;
    s->id = ids[turn % TURNS] = ++last_id;
    if (!on || !make_room()) {
        return;
    }
    take();
    for (n = 0; n < npages && left > 0; n += k > 0 ? k : 1) {
        /* those due, side by side, are closed at once */
        i = next_page < npages ? next_page : 0;
        for (k = 0; i + k < npages && k < left && !page[i + k].closed && (int)(saves - page[i + k].due) >= 0 &&
                    page[i + k].at == page[i].at + k * PAGE_SIZE_ && nclosed + k + 1 <= copies_most - ncopies; k++) {
        }
        next_page = i + (k > 0 ? k : 1);
        /* the handler again, as something else may have taken its place */
        if (k > 0 && catch_faults() && protect(page[i].at, (size_t)k * PAGE_SIZE_, 1)) {
            left -= k;
            nclosed += k;
            for (; k > 0; k--, i++) {
                page[i].closed = 1;
                page[i].since = saves;
            }
        }
    }
    memset(s->held, 0, sizeof s->held);
    for (i = 0; i < npages; i++) {
        s->held[i / 32] |= (uint32_t)!page[i].closed << i % 32;
    }
    give();
}

int pages_load(const PAGES* s, void (*put)(char* page, const char* was)) {
    uint32_t seen[PAGES_MOST / 32] = { 0 };
    int i, from, to;
    if (!on) {
        return 1;
    }
    if ((int)(s->turn - first_turn) < 0 || turn - s->turn >= TURNS || ids[s->turn % TURNS] != s->id) {
        return 0;
    }
    take();
    for (i = 0; i < npages; i++) {
        if (pages_held(s, i)) {
            open_page(&page[i]);
        }
    }
    for (from = ncopies; from > 0 && (int)(copy[from - 1].turn - s->turn) >= 0; from--) {
        PAGE* p = &page[copy[from - 1].page];
        open_page(p);
        put(p->at, copy[from - 1].bytes);
    }
    /* a page that this state doesn't hold is open now, and an older state may be loaded yet: its oldest copy stays */
    for (i = to = from; i < ncopies; i++) {
        int k = copy[i].page;
        if (!pages_held(s, k) && !(seen[k / 32] >> k % 32 & 1)) {
            COPY c = copy[i];
            seen[k / 32] |= 1u << k % 32;
            copy[i] = copy[to];
            copy[to] = c;
            copy[to++].turn = s->turn;
        }
    }
    ncopies = to;
    turn = s->turn;
    give();
    return 1;
}

static void forget(int n) {
    int i;
    for (i = 0; n > 0 && i + n < ncopies; i++) {
        COPY c = copy[i];
        copy[i] = copy[i + n];
        copy[i + n] = c;
    }
    ncopies -= n;
}

void pages_sure(int now) {
    take();
    sure = now;
    if (sure) {
        ncopies = 0;
    }
    give();
}

void pages_trim(unsigned frame) {
    int n;
    take();
    for (n = 0; n < ncopies && (int)(copy[n].frame - frame) < 0; n++) {
    }
    if (n > 0) {
        forget(n);
    }
    give();
}

void pages_open(void) {
    int i;
    take();
    for (i = 0; i < npages; i++) {
        open_page(&page[i]);
    }
    ncopies = 0;
    first_turn = turn + 1;
    give();
}

void pages_ready(void* at, size_t n) {
    volatile char *p = at, *end = p + n;
    while (p < end) {
        *p = *p;
        p = (volatile char*)(((uintptr_t)p / PAGE_SIZE_ + 1) * PAGE_SIZE_);
    }
}

unsigned pages_caught(unsigned* most) {
    *most = caught_most;
    return caught;
}
