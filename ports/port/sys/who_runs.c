/*
 * who_runs.c  See who_runs.h
 */

#ifdef __linux__
#define _GNU_SOURCE
#include <ctype.h>
#include <dirent.h>
#include <sched.h>
#include <sys/uio.h>
#include <unistd.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "naomi_host.h"
#include "who_runs.h"

#ifdef __linux__

#define TASKS 768
#define CORES 4

typedef struct {
    int pid, tid;
    char name[20], state;
    int core, policy, rt, nice;
    unsigned long faults;               /* that read from the card */
    uint64_t ticks;                     /* at work, the clock's */
    uint64_t run_ns, ready_ns;          /* on a processor, and ready without one: where the kernel counts them */
} TASK;

typedef struct {
    uint64_t user, system, idle, card, irq;     /* ticks; card: idle with a read or write of the card under way */
} CORE;

static TASK before[TASKS];
static int nbefore;
static CORE core_before[CORES];
static uint64_t began_us;

static int text_of(const char* path, char* to, size_t room) {
    FILE* f = fopen(path, "r");
    size_t n = 0;
    if (f != NULL) {
        n = fread(to, 1, room - 1, f);
        fclose(f);
    }
    to[n] = 0;
    while (n > 0 && (to[n - 1] == '\n' || to[n - 1] == ' ')) {
        to[--n] = 0;
    }
    return n > 0;
}

/* stat: the number, the name in brackets (it may hold blanks), then the fields from the third on */
static int task_of(int pid, int tid, TASK* t) {
    char path[64], line[768];
    char *f[40], *p, *end, *more;
    int n = 0;
    unsigned long long a = 0, b = 0;
    memset(t, 0, sizeof *t);
    t->pid = pid, t->tid = tid;
    snprintf(path, sizeof path, "/proc/%d/task/%d/stat", pid, tid);
    if (!text_of(path, line, sizeof line) || (p = strchr(line, '(')) == NULL || (end = strrchr(line, ')')) == NULL) {
        return 0;
    }
    *end = 0;
    snprintf(t->name, sizeof t->name, "%s", p + 1);
    for (p = strtok_r(end + 1, " ", &more); p != NULL && n < 40; p = strtok_r(NULL, " ", &more)) {
        f[n++] = p;
    }
    if (n < 39) {
        return 0;
    }
    t->state = f[0][0];
    t->faults = strtoul(f[9], NULL, 10);
    t->ticks = strtoull(f[11], NULL, 10) + strtoull(f[12], NULL, 10);
    t->nice = atoi(f[16]);
    t->core = atoi(f[36]), t->rt = atoi(f[37]), t->policy = atoi(f[38]);
    snprintf(path, sizeof path, "/proc/%d/task/%d/schedstat", pid, tid);
    if (text_of(path, line, sizeof line) && sscanf(line, "%llu %llu", &a, &b) == 2) {
        t->run_ns = a, t->ready_ns = b;
    }
    return 1;
}

static int number(const char* s) {
    return isdigit((unsigned char)s[0]) ? atoi(s) : -1;
}

/* every task, or this program's alone */
static int tasks(TASK* to, int room, int ours) {
    DIR *all = ours ? NULL : opendir("/proc"), *one;
    struct dirent *p, *t;
    char path[64];
    int n = 0, pid = (int)getpid();
    for (;;) {
        if (!ours) {
            if (all == NULL || (p = readdir(all)) == NULL) {
                break;
            }
            if ((pid = number(p->d_name)) < 0) {
                continue;
            }
        }
        snprintf(path, sizeof path, "/proc/%d/task", pid);
        if ((one = opendir(path)) != NULL) {
            while ((t = readdir(one)) != NULL && n < room) {
                if (number(t->d_name) >= 0 && task_of(pid, number(t->d_name), &to[n])) {
                    n++;
                }
            }
            closedir(one);
        }
        if (ours) {
            break;
        }
    }
    if (all != NULL) {
        closedir(all);
    }
    return n;
}

static void cores(CORE* c) {
    FILE* f = fopen("/proc/stat", "r");
    char line[256];
    memset(c, 0, CORES * sizeof *c);
    while (f != NULL && fgets(line, sizeof line, f) != NULL) {
        unsigned long long v[8] = { 0 };
        int no;
        if (sscanf(line, "cpu%d %llu %llu %llu %llu %llu %llu %llu", &no, &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6]) >= 5 &&
            no >= 0 && no < CORES) {
            c[no] = (CORE){ v[0] + v[1], v[2], v[3], v[4], v[5] + v[6] };
        }
    }
    if (f != NULL) {
        fclose(f);
    }
}

static const char* way_of(const TASK* t, char* to, size_t room) {
    if (t->policy == SCHED_FIFO || t->policy == SCHED_RR) {
        snprintf(to, room, "%s %d", t->policy == SCHED_FIFO ? "FIFO" : "RR", t->rt);
    } else {
        snprintf(to, room, "nice %d", t->nice);
    }
    return to;
}

/* the processors it may be on, as bits */
static unsigned may_of(int tid) {
    cpu_set_t set;
    unsigned m = 0;
    int i;
    CPU_ZERO(&set);
    if (sched_getaffinity(tid, sizeof set, &set) == 0) {
        for (i = 0; i < CORES; i++) {
            m |= CPU_ISSET(i, &set) ? 1u << i : 0;
        }
    }
    return m;
}

void who_runs_begin(void) {
    nbefore = tasks(before, TASKS, 0);
    cores(core_before);
    began_us = host_clock_us();
}

/* the program's own code the thread's stack leads back through: the words there that point into it */
static void stack_said(int tid, unsigned long sp) {
    extern char __executable_start[], etext[];
    static uintptr_t word[1024];
    struct iovec to = { word, sizeof word }, from = { (void*)(uintptr_t)sp, sizeof word };
    ssize_t got = process_vm_readv(getpid(), &to, 1, &from, 1, 0);
    char line[256];
    int i, n = 0, len = 0;
    for (i = 0; i < (int)(got / (ssize_t)sizeof word[0]) && n < 20; i++) {
        if (word[i] - (uintptr_t)__executable_start < (uintptr_t)(etext - __executable_start)) {
            len += snprintf(line + len, sizeof line - (size_t)len, " %08lX", (unsigned long)word[i]);
            n++;
        }
    }
    if (n > 0) {
        host_log("who runs:   %d's stack leads through%s", tid, line);
    }
}

void who_runs_now(const char* why) {
    static TASK now[TASKS];
    static TASK last[64];
    static int nlast;
    static uint64_t last_us;
    uint64_t at = host_clock_us();
    int n = tasks(now, TASKS, 0), i, k, pid = (int)getpid();
    char way[24], path[64], line[256];
    host_log("who runs, %s:", why);
    for (i = 0; i < n; i++) {
        const TASK* t = &now[i];
        if (t->pid != pid) {
            continue;
        }
        for (k = 0; k < nlast && last[k].tid != t->tid; k++) {
        }
        host_log("who runs: thread %d %s, %c on processor %d (may: %X), %s, %.1f ms at work and %.1f ready in the last %.0f ms, "
                 "%lu reads of the card",
                 t->tid, t->name, t->state, t->core, may_of(t->tid), way_of(t, way, sizeof way),
                 k < nlast ? (double)(t->run_ns - last[k].run_ns) / 1e6 : 0.0, k < nlast ? (double)(t->ready_ns - last[k].ready_ns) / 1e6 : 0.0,
                 k < nlast ? (double)(at - last_us) / 1e3 : 0.0, t->faults);
        snprintf(path, sizeof path, "/proc/%d/task/%d/syscall", pid, t->tid);
        if (text_of(path, line, sizeof line)) {
            unsigned long sp = 0;
            char* p = strrchr(line, ' ');
            host_log("who runs:   %d's system call: %s", t->tid, line);
            if (p != NULL && p > line) {
                *p = 0;
                p = strrchr(line, ' ');
                sp = p != NULL ? strtoul(p + 1, NULL, 16) : 0;
            }
            if (sp != 0) {
                stack_said(t->tid, sp);
            }
        }
        snprintf(path, sizeof path, "/proc/%d/task/%d/wchan", pid, t->tid);
        if (text_of(path, line, sizeof line) && strcmp(line, "0") != 0) {
            host_log("who runs:   %d waits in %s", t->tid, line);
        }
    }
    for (i = 0; i < n; i++) {
        const TASK* t = &now[i];
        if (t->pid != pid && (t->state == 'R' || t->state == 'D')) {
            snprintf(path, sizeof path, "/proc/%d/task/%d/wchan", t->pid, t->tid);
            if (!text_of(path, line, sizeof line)) {
                line[0] = 0;
            }
            host_log("who runs: beside it %d %s, %c on processor %d (may: %X), %s%s%s", t->tid, t->name, t->state, t->core,
                     may_of(t->tid), way_of(t, way, sizeof way), line[0] != 0 && strcmp(line, "0") != 0 ? ", waits in " : "",
                     line[0] != 0 && strcmp(line, "0") != 0 ? line : "");
        }
    }
    nlast = 0;
    for (i = 0; i < n && nlast < 64; i++) {
        if (now[i].pid == pid) {
            last[nlast++] = now[i];
        }
    }
    last_us = at;
}

void who_runs_said(void) {
    static TASK now[TASKS];
    CORE c[CORES];
    double ticks = (double)sysconf(_SC_CLK_TCK), s = (double)(host_clock_us() - began_us) / 1e6;
    int n, i, k, pid = (int)getpid();
    char way[24];
    if (began_us == 0 || s <= 0) {
        return;
    }
    n = tasks(now, TASKS, 0);
    cores(c);
    for (i = 0; i < CORES; i++) {
        double all = (double)(c[i].user + c[i].system + c[i].idle + c[i].card + c[i].irq) -
                     (double)(core_before[i].user + core_before[i].system + core_before[i].idle + core_before[i].card + core_before[i].irq);
        if (all > 0) {
            host_log("who runs: processor %d %.1f %% programs, %.1f %% the system for them, %.1f %% interrupts, %.1f %% idle, "
                     "%.1f %% idle for the card",
                     i, 100.0 * (double)(c[i].user - core_before[i].user) / all, 100.0 * (double)(c[i].system - core_before[i].system) / all,
                     100.0 * (double)(c[i].irq - core_before[i].irq) / all, 100.0 * (double)(c[i].idle - core_before[i].idle) / all,
                     100.0 * (double)(c[i].card - core_before[i].card) / all);
        }
    }
    for (i = 0; i < n; i++) {
        const TASK* t = &now[i];
        TASK was;
        double share;
        memset(&was, 0, sizeof was);
        for (k = 0; k < nbefore; k++) {
            if (before[k].pid == t->pid && before[k].tid == t->tid) {
                was = before[k];
            }
        }
        share = 100.0 * (double)(t->ticks - was.ticks) / ticks / s;
        if (t->pid == pid) {
            host_log("who runs: thread %d %s, %s, may be on %X and was last on %d: %.1f %% of a processor, ready without one "
                     "%.1f ms a second, %lu reads of the card",
                     t->tid, t->name, way_of(t, way, sizeof way), may_of(t->tid), t->core, share,
                     (double)(t->ready_ns - was.ready_ns) / 1e6 / s, t->faults - was.faults);
        } else if (share >= 1.0) {
            host_log("who runs: beside it %d %s, %s, may be on %X and was last on %d: %.1f %% of a processor", t->tid, t->name,
                     way_of(t, way, sizeof way), may_of(t->tid), t->core, share);
        }
    }
}

#else

void who_runs_begin(void) {
}

void who_runs_now(const char* why) {
    (void)why;
}

void who_runs_said(void) {
}

#endif
