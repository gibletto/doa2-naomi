/*
 * save_later.c  What goes to the disk, written by a thread of its own at a low priority: a MiSTer's card is written straight
 * through, 9 to 35 ms a file, and the game's thread would stand for it. A file is written beside the old one and then put
 * in its place, so that a cut of the power leaves one or the other (save_mend on the MiSTer). None of it while a match is on (host_quiet). After
 * CvS2's port (mister_save.c). Not in the game's own layers, whose variables a restart clears
 */

#ifdef __linux__
#define _GNU_SOURCE
#include <sys/resource.h>
#include <sys/syscall.h>
#endif
#ifdef _WIN32
#include <io.h>
#include <windows.h>
#endif
#include <pthread.h>
#include <sched.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "naomi_host.h"

enum { JOBS = 4, WAIT_S = 3 };

static struct {
    void (*run)(void);
    int due;
} jobs[JOBS];
static int njobs, busy, hurry;
static enum { NO_THREAD, RUNS, NONE_TO_BE_HAD } state;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t wake = PTHREAD_COND_INITIALIZER, idle = PTHREAD_COND_INITIALIZER;

/* a job that is due, or -1 (lock held). The log's was the first asked for, and is the last to go: the player's files come before it */
static int due(void) {
    int i;
    for (i = njobs - 1; i >= 0; i--) {
        if (jobs[i].due) {
            return i;
        }
    }
    return -1;
}

/* every job that is due and may run now (lock held; let go while one runs) */
static void run_due(void) {
    int i;
    while ((!host_quiet || hurry) && (i = due()) >= 0) {
        jobs[i].due = 0;
        busy = 1;
        pthread_mutex_unlock(&lock);
        jobs[i].run();
        pthread_mutex_lock(&lock);
        busy = 0;
    }
}

static void* writer(void* arg) {
    (void)arg;
#ifdef __linux__
    setpriority(PRIO_PROCESS, (id_t)syscall(SYS_gettid), 10);
#endif
#ifdef CVS2_MISTER
    {
        cpu_set_t second;       /* the game is on the first */
        CPU_ZERO(&second);
        CPU_SET(1, &second);
        sched_setaffinity(0, sizeof second, &second);
    }
#endif
    pthread_mutex_lock(&lock);
    for (;;) {
        run_due();
        pthread_cond_broadcast(&idle);
        pthread_cond_wait(&wake, &lock);
    }
    return NULL;
}

/* an ordinary thread, though the one that asks may be SCHED_FIFO (lock held) */
static void start(void) {
    pthread_attr_t a;
    struct sched_param p = { 0 };
    pthread_t t;
    pthread_attr_init(&a);
    pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED);
    pthread_attr_setinheritsched(&a, PTHREAD_EXPLICIT_SCHED);
    pthread_attr_setschedpolicy(&a, SCHED_OTHER);
    pthread_attr_setschedparam(&a, &p);
    state = pthread_create(&t, &a, writer, NULL) == 0 ? RUNS : NONE_TO_BE_HAD;
    pthread_attr_destroy(&a);
}

/* job is run soon by the thread, once however often it was asked for before that */
void save_job(void (*job)(void)) {
    int i;
    pthread_mutex_lock(&lock);
    for (i = 0; i < njobs && jobs[i].run != job; i++) {
    }
    if (i == njobs && njobs < JOBS) {
        jobs[njobs++].run = job;
    }
    if (i < njobs) {
        jobs[i].due = 1;
    }
    if (state == NO_THREAD) {
        start();
    }
    pthread_mutex_unlock(&lock);
    save_go();
}

/* what is due is written, if nothing holds it back any more */
void save_go(void) {
    pthread_mutex_lock(&lock);
    if (state == NONE_TO_BE_HAD && !busy) {
        run_due();
    }
    pthread_cond_signal(&wake);
    pthread_mutex_unlock(&lock);
}

/* all of it, now, a match or not: before a file is read again, and at the end. A card that hangs holds it for 3 s at most */
void save_wait(void) {
    struct timespec t;
    int late = 0;
    clock_gettime(CLOCK_REALTIME, &t);
    t.tv_sec += WAIT_S;
    pthread_mutex_lock(&lock);
    hurry++;
    if (state == NONE_TO_BE_HAD && !busy) {
        run_due();
    }
    pthread_cond_signal(&wake);
    while (state == RUNS && (busy || due() >= 0) && !late) {
        late = pthread_cond_timedwait(&idle, &lock, &t) != 0;
    }
    hurry--;
    pthread_mutex_unlock(&lock);
}

/* the file name with these bytes, whole or as it was; 0 when that failed */
int save_file(const char* name, const void* data, size_t size) {
    char tmp[1110];
    FILE* f;
    int whole;
    snprintf(tmp, sizeof tmp, "%s.tmp", name);
    f = fopen(tmp, "wb");
    if (f == NULL) {
        return 0;
    }
    whole = fwrite(data, 1, size, f) == size && fflush(f) == 0;
#ifdef _WIN32
    whole = whole && _commit(_fileno(f)) == 0;
#else
    whole = whole && fsync(fileno(f)) == 0;
#endif
    whole = fclose(f) == 0 && whole;
#ifdef _WIN32
    whole = whole && MoveFileExA(tmp, name, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
#else
#ifdef CVS2_MISTER
    if (whole) {
        remove(name);       /* a rename over a file leaks space on the card's exFAT; cut off here, save_mend goes on */
        return rename(tmp, name) == 0;
    }
#endif
    whole = whole && rename(tmp, name) == 0;
#endif
    if (!whole) {
        remove(tmp);        /* a full disk: the old one kept */
    }
    return whole;
}

/* before the file is read: a save that was cut off between the old file's removal and the new one's name is finished. size: the
   file's, or 0 for a text, whose last line has its end */
void save_mend(const char* name, size_t size) {
#ifdef CVS2_MISTER
    char tmp[1110];
    long n;
    int end = 0;
    FILE* f = fopen(name, "rb");
    if (f != NULL) {
        fclose(f);
        return;
    }
    snprintf(tmp, sizeof tmp, "%s.tmp", name);
    if ((f = fopen(tmp, "rb")) == NULL) {
        return;
    }
    if (fseek(f, -1, SEEK_END) == 0) {
        end = fgetc(f);
    }
    n = ftell(f);
    fclose(f);
    if (size != 0 ? n == (long)size : n > 0 && end == '\n') {
        rename(tmp, name);
    }
#else
    (void)name, (void)size;
#endif
}

/* ---- the backup ---- */

static pthread_mutex_t bk_lock = PTHREAD_MUTEX_INITIALIZER;
static struct {
    char name[1100];
    uint8_t* data;          /* the bytes last asked for, or read from the file */
    size_t size;
    int known;              /* they are what the file has, or will have */
} bk;

static int backup_room(size_t size) {
    if (bk.size != size) {
        uint8_t* p = realloc(bk.data, size);
        if (p == NULL) {
            return 0;
        }
        bk.data = p, bk.size = size, bk.known = 0;
    }
    return 1;
}

static void backup_job(void) {
    char name[sizeof bk.name];
    size_t size;
    uint8_t* copy;
    pthread_mutex_lock(&bk_lock);
    size = bk.size;
    copy = malloc(size);
    if (copy != NULL) {
        memcpy(copy, bk.data, size);
    }
    memcpy(name, bk.name, sizeof name);
    pthread_mutex_unlock(&bk_lock);
    if (copy == NULL || !save_file(name, copy, size)) {
        host_log("%s couldn't be written", "backup.bin");
        pthread_mutex_lock(&bk_lock);
        bk.known = 0;
        pthread_mutex_unlock(&bk_lock);
    }
    free(copy);
}

/* the backup as the file has it (data), or that there is none (NULL) */
void save_backup_read(const void* data, size_t size) {
    pthread_mutex_lock(&bk_lock);
    bk.known = data != NULL && backup_room(size);
    if (bk.known) {
        memcpy(bk.data, data, size);
    }
    pthread_mutex_unlock(&bk_lock);
}

/* a copy of the backup, to be written if more of it changed than the bytes from skip to skip_end (the date of the save) */
void save_backup(const char* name, const void* data, size_t size, size_t skip, size_t skip_end) {
    const uint8_t* p = data;
    int changed;
    pthread_mutex_lock(&bk_lock);
    if (!backup_room(size)) {
        pthread_mutex_unlock(&bk_lock);
        return;
    }
    if (skip_end > size) {
        skip = skip_end = size;
    }
    changed = !bk.known || memcmp(p, bk.data, skip) != 0 || memcmp(p + skip_end, bk.data + skip_end, size - skip_end) != 0;
    if (changed) {
        memcpy(bk.data, p, size);
        snprintf(bk.name, sizeof bk.name, "%s", name);
        bk.known = 1;
    }
    pthread_mutex_unlock(&bk_lock);
    if (changed) {
        save_job(backup_job);
    }
}
