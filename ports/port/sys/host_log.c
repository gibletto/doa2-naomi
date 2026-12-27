/*
 * host_log.c  The run's log, and the rest of what goes to the disk: none of it while a match is on, as a write can hold a
 * frame up (a MiSTer's card is written straight through, tens of milliseconds a time). It waits in memory till the match is
 * decided, a menu opens or something goes wrong. A player is asked to send the log, so nothing in it says who they or the
 * other side are: no address, code, sign-in or name
 */

#include <pthread.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "naomi_host.h"
#include "net_game.h"

#define HELD (32 << 10)
#define MOST (256 << 10)        /* a run's log grows no longer, but for what goes wrong */

int host_quiet;
void (*host_log_also)(const char* line);

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t writing = PTHREAD_MUTEX_INITIALIZER;     /* one writer at a time, in order */
static char held[HELD], going[HELD];                            /* the lines that wait, and those being written */
static size_t nheld, written;
static volatile size_t ngoing;
static unsigned lost;
static int broken;              /* a crash's own lines: no lock, and at once */
static int ending;              /* the exit: at once */

int host_log_full(void) {
    static int full = -1;
    if (full < 0) {
        const char *log = getenv("DOA2_LOG"), *prof = getenv("DOA2_PROF");
        full = (log != NULL && strcmp(log, "full") == 0) || (prof != NULL && *prof != '\0' && strcmp(prof, "0") != 0);
    }
    return full;
}

static void out(const char* text) {
    fputs(text, stderr);
    fflush(stderr);
    if (host_log_also != NULL) {
        host_log_also(text);
    }
}

static void out_lost(unsigned n) {
    char text[80];
    if (n != 0) {
        snprintf(text, sizeof text, "log: %u more lines not written, as it was full\n", n);
        out(text);
    }
}

/* all that waits is written: by save_later.c's thread, or by who can't wait for that */
void host_log_now(void) {
    unsigned n;
    pthread_mutex_lock(&writing);
    pthread_mutex_lock(&lock);
    memcpy(going, held, nheld);
    going[nheld] = '\0';
    ngoing = nheld;
    nheld = 0;
    n = lost;
    lost = 0;
    pthread_mutex_unlock(&lock);
    if (ngoing != 0) {
        out(going);
    }
    out_lost(n);
    ngoing = 0;
    pthread_mutex_unlock(&writing);
}

/* the lines the thread is at get a moment to be done */
void host_log_broken(void) {
    int i;
    for (i = 0; i < 30 && ngoing != 0; i++) {
        usleep(10000);
    }
    broken = 1;
    if (nheld != 0) {
        held[nheld] = '\0';
        nheld = 0;
        out(held);
    }
    out_lost(lost);
}

/* the exit, from wherever it comes: all that waits, the saves too */
static void last(void) {
    host_quiet = 0;
    ending = 1;
    save_wait();
    host_log_now();
}

void host_log(const char* fmt, ...) {
    static uint64_t from;
    static int begun;
    char line[2048];
    uint64_t t = host_clock_us();
    size_t n;
    int now;
    va_list ap;
    if (!broken) {
        pthread_mutex_lock(&lock);
    }
    if (!begun) {
        begun = 1, from = t;
        atexit(last);
    }
    t -= from;
    n = (size_t)snprintf(line, sizeof line, "%5u.%03u f%-6u ", (unsigned)(t / 1000000u), (unsigned)(t / 1000u % 1000u), naomi_frames());
    va_start(ap, fmt);
    vsnprintf(line + n, sizeof line - n - 1, fmt, ap);
    va_end(ap);
    strcat(line, "\n");
    n = strlen(line);
    if (broken) {
        out(line);
        return;
    }
    now = ending || host_log_full();
    if (nheld + n >= sizeof held || (!now && written + n > MOST)) {
        lost++;
    } else {
        written += n;
        memcpy(held + nheld, line, n);
        nheld += n;
    }
    pthread_mutex_unlock(&lock);
    if (now) {
        host_log_now();
    } else {
        save_job(host_log_now);
    }
}

void host_quiet_end(void) {
    if (host_quiet) {
        host_quiet = 0;
        save_go();
    }
}

void host_quiet_turn(void) {
    if (host_playing()) {
        host_quiet = 1;
    } else {
        host_quiet_end();
    }
}
