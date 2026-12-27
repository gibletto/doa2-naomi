/*
 * mister_sample.c  DOA2_SAMPLE=file: where the game's thread is, about once a millisecond:
 * addresses, a word each, to be counted by routine. For the bench
 */

#define _GNU_SOURCE
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/syscall.h>
#include <time.h>
#include <ucontext.h>
#include <unistd.h>

#include "hunt.h"
#include "mister_front.h"
#include "naomi_host.h"

#ifndef sigev_notify_thread_id
#define sigev_notify_thread_id _sigev_un._tid
#endif

#define MOST 0x40000
static uint32_t* at;
static volatile unsigned n;

static void tick(int sig, siginfo_t* info, void* context) {
    const ucontext_t* c = context;
    (void)sig, (void)info;
    if (n + 2 <= MOST) {
        at[n] = (uint32_t)c->uc_mcontext.arm_pc;
        at[n + 1] = (uint32_t)c->uc_mcontext.arm_lr;    /* who called, for a library's routine */
        n += 2;
    }
}

void mister_sample_start(void) {
    struct sigaction a = { 0 };
    struct sigevent e = { 0 };
    struct itimerspec t = { { 0, 997000 }, { 0, 997000 } };
    int timer = 0;              /* the kernel's own calls: the C library has its own in -lrt */
    if (getenv("DOA2_SAMPLE") == NULL || (at = malloc(MOST * sizeof *at)) == NULL) {
        return;
    }
    a.sa_sigaction = tick;
    a.sa_flags = SA_SIGINFO | SA_RESTART;
    sigaction(SIGRTMIN + 4, &a, NULL);
    e.sigev_notify = SIGEV_THREAD_ID;
    e.sigev_signo = SIGRTMIN + 4;
    e.sigev_notify_thread_id = (pid_t)syscall(SYS_gettid);
    if (syscall(SYS_timer_create, CLOCK_MONOTONIC, &e, &timer) != 0 || syscall(SYS_timer_settime, timer, 0, &t, NULL) != 0) {
        host_log("sample: no timer");
    }
}

/* once a frame: a scene's way to its fight is not kept */
void mister_sample_frame(void) {
    static int begun;
    begun |= getenv("DOA2_HUNT") == NULL || hunt_tracing();
    if (!begun) {
        n = 0;
    }
}

void mister_sample_end(void) {
    FILE* f;
    if (at != NULL && (f = fopen(getenv("DOA2_SAMPLE"), "wb")) != NULL) {
        fwrite(at, sizeof *at, n, f);
        fclose(f);
        host_log("sample: %u places", n / 2);
    }
}
