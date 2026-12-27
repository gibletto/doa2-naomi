/*
 * test_pages.c  The closed pages (state_pages.c) against what a game hardly ever does: several threads that write to the same
 * pages at once, among them one that the system prefers; the system's own write into a closed page; and a write that is a real
 * error, which must end the program as it would without the pages. Linux, and in a MiSTer's qemu:
 *
 *   gcc -O2 -pthread -Iport/net -Iport/include -Iport/sys -o test_pages port/net/test_pages.c port/net/state_pages.c && ./test_pages
 */
#define _GNU_SOURCE
#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

#include "state_pages.h"

#define N 64
#define THREADS 4
#define ROUNDS 3000

static unsigned frame;
static char *space, *was;
static pthread_barrier_t begin, end;
static int bad;

unsigned naomi_frames(void) {
    return frame;
}

void host_log(const char* format, ...) {
    va_list a;
    va_start(a, format);
    vprintf(format, a);
    va_end(a);
    printf("\n");
}

static void expect(int ok, const char* what) {
    printf("%s: %s\n", ok ? "ok" : "WRONG", what);
    bad += !ok;
}

static void* writer(void* arg) {
    int me = (int)(intptr_t)arg, r, i;
    if (me == 0) {
        struct sched_param p = { .sched_priority = 5 };
        printf("a thread that the system prefers: %s\n", pthread_setschedparam(pthread_self(), SCHED_FIFO, &p) == 0 ? "yes" : "not allowed here");
    }
    for (r = 0; r < ROUNDS; r++) {
        pthread_barrier_wait(&begin);
        for (i = 0; i < N; i++) {
            ((volatile char*)space)[i * PAGE_SIZE_ + me] = (char)(r + i + me);
        }
        pthread_barrier_wait(&end);
    }
    return NULL;
}

static void put(char* page, const char* from) {
    memcpy(page, from, PAGE_SIZE_);
}

static void threads(void) {
    pthread_t t[THREADS];
    PAGES s;
    int r, i, wrong = 0;
    unsigned most, before = pages_caught(&most);
    pthread_barrier_init(&begin, NULL, THREADS + 1);
    pthread_barrier_init(&end, NULL, THREADS + 1);
    for (i = 0; i < THREADS; i++) {
        pthread_create(&t[i], NULL, writer, (void*)(intptr_t)i);
    }
    for (r = 0; r < ROUNDS; r++) {
        frame++;
        for (i = 0; i < 40; i++) {      /* till a good part of them is closed */
            pages_save(&s);
        }
        memcpy(was, space, N * PAGE_SIZE_);
        pthread_barrier_wait(&begin);
        pthread_barrier_wait(&end);
        for (i = 0; i < N * THREADS; i++) {
            wrong += space[i / THREADS * PAGE_SIZE_ + i % THREADS] != (char)(r + i / THREADS + i % THREADS);
        }
        wrong += !pages_load(&s, put);
        for (i = 0; i < N; i++) {       /* those held are the state's own to put back */
            wrong += !pages_held(&s, i) && memcmp(space + i * PAGE_SIZE_, was + i * PAGE_SIZE_, PAGE_SIZE_) != 0;
        }
        pages_trim(frame);
    }
    for (i = 0; i < THREADS; i++) {
        pthread_join(t[i], NULL);
    }
    printf("%u writes stopped\n", pages_caught(&most) - before);
    expect(wrong == 0, "threads that write to the same pages at once: all written, and all put back");
}

static void close_all(void) {
    PAGES s;
    int i;
    for (i = 0; i < 1200; i++) {
        pages_save(&s);
    }
    expect(!pages_held(&s, 5), "a page is closed");
}

static void the_system(void) {
    int p[2], n;
    char* at = space + 5 * PAGE_SIZE_;
    if (pipe(p) != 0 || write(p[1], "abcd", 4) != 4) {
        exit(2);
    }
    close_all();
    n = (int)read(p[0], at, 4);
    expect(n == -1 && errno == EFAULT, "the system's write into a closed page fails");
    pages_ready(at, 4);
    n = (int)read(p[0], at, 4);
    expect(n == 4 && memcmp(at, "abcd", 4) == 0, "and is done after pages_ready");
}

static void own(int sig) {
    _exit(sig == SIGSEGV ? 77 : 1);
}

static void real_errors(void) {
    int k;
    for (k = 0; k < 4; k++) {
        int status;
        pid_t child;
        fflush(stdout);
        child = fork();
        if (child == 0) {
            char* readable = mmap(NULL, PAGE_SIZE_, PROT_READ, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
            if (k == 1) {       /* a crash handler that was there first */
                signal(SIGSEGV, own);
                pages_begin(space, space + N * PAGE_SIZE_);
            }
            if (k == 3) {       /* one that takes ours' place: the next page closed has ours back, and it goes on to theirs */
                PAGES s;
                signal(SIGSEGV, own);
                pages_begin(space, space + N * PAGE_SIZE_);
                pages_add(space, N * PAGE_SIZE_);
                signal(SIGSEGV, own);
                pages_save(&s);
                space[0] = 1, space[PAGE_SIZE_] = 1;
            }
            *(volatile char*)(k == 2 ? readable : (char*)16) = 1;
            _exit(0);
        }
        waitpid(child, &status, 0);
        if (k == 1 || k == 3) {
            expect(WIFEXITED(status) && WEXITSTATUS(status) == 77, k == 1 ? "a wild write goes to the crash handler" :
                   "the same where a crash handler took this one's place");
        } else {
            expect(WIFSIGNALED(status) && WTERMSIG(status) == SIGSEGV, k == 0 ? "a wild write ends the program" :
                   "so does a write to a page that is read only for another reason");
        }
    }
}

int main(void) {
    space = mmap(NULL, N * PAGE_SIZE_, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    was = malloc(N * PAGE_SIZE_);
    expect(pages_begin(space, space + N * PAGE_SIZE_), "the pages are on");
    pages_add(space, N * PAGE_SIZE_);
    threads();
    the_system();
    real_errors();
    return bad != 0;
}
