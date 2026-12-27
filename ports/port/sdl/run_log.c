/*
 * run_log.c  The log of each run, always written unless doa2.cfg says log = off: what host_log says, on the console or not.
 * It is meant to be sent to someone else, so the folder of the player's own (its name is often theirs) is written as "~"
 */

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "config.h"
#include "naomi_host.h"
#include "run_log.h"
#include "view_sdl.h"

#ifndef DOA2_BUILD
#define DOA2_BUILD "unknown"
#endif

static FILE* log_file;
static SDL_Mutex* lock;         /* the sound's thread logs too */
static char home[512];

static char plain(char c) {
    return c == '\\' ? '/' : (char)tolower((unsigned char)c);
}

static int at_home(const char* p) {
    size_t i;
    for (i = 0; home[i] != '\0'; i++) {
        if (plain(p[i]) != plain(home[i])) {
            return 0;
        }
    }
    return i > 3;
}

static void put(const char* line) {
    const char* p = line;
    SDL_LockMutex(lock);
    while (log_file != NULL && *p != '\0') {
        if (at_home(p)) {
            fputc('~', log_file);
            p += strlen(home);
        } else {
            fputc(*p++, log_file);
        }
    }
    if (log_file != NULL) {
        fflush(log_file);
    }
    SDL_UnlockMutex(lock);
}

void run_log_open(void) {
    char name[1100], old[1110];
    const char* path;
#ifdef _WIN32
    const char* own = getenv("USERPROFILE");
#else
    const char* own = getenv("HOME");
#endif
    time_t now = time(NULL);
    char when[40];
    if (config_log_off() || (path = host_save_path("last-run.log")) == NULL) {      /* in this order: one buffer for all paths */
        return;
    }
    snprintf(home, sizeof home, "%s", own != NULL ? own : "");
    snprintf(name, sizeof name, "%s", path);
    snprintf(old, sizeof old, "%s.1", name);
    remove(old);
    rename(name, old);
    log_file = fopen(name, "w");
    if (log_file == NULL) {
        host_log("no log: last-run.log can't be written");
        return;
    }
    lock = SDL_CreateMutex();
    host_log_now();
    host_log_also = put;
    strftime(when, sizeof when, "%Y-%m-%d %H:%M", localtime(&now));
    host_log("Dead or Alive 2, %s, %s", DOA2_BUILD, when);
}

void run_log_close(void) {
    host_log_now();
    host_log_also = NULL;
    SDL_LockMutex(lock);
    if (log_file != NULL) {
        fclose(log_file);
        log_file = NULL;
    }
    SDL_UnlockMutex(lock);
}

static const char* known(const char* s) {
    return s != NULL && s[0] != '\0' ? s : "not known";
}

void run_log_head(void) {
    SDL_Window* w = view_window();
    SDL_DisplayID on = w != NULL ? SDL_GetDisplayForWindow(w) : 0, *all;
    SDL_GPUDevice* gpu = view_gpu();
    int i, n = 0, v = SDL_GetVersion(), ww = 0, wh = 0;
    char set[900];
    host_log("system: %s, %d processors, %d MB; SDL %d.%d.%d", SDL_GetPlatform(), SDL_GetNumLogicalCPUCores(), SDL_GetSystemRAM(),
             SDL_VERSIONNUM_MAJOR(v), SDL_VERSIONNUM_MINOR(v), SDL_VERSIONNUM_MICRO(v));
    if (gpu != NULL) {
        SDL_PropertiesID p = SDL_GetGPUDeviceProperties(gpu);
        const char* info = SDL_GetStringProperty(p, SDL_PROP_GPU_DEVICE_DRIVER_INFO_STRING, NULL);
        host_log("graphics: %s by %s, driver %s", known(SDL_GetStringProperty(p, SDL_PROP_GPU_DEVICE_NAME_STRING, NULL)),
                 SDL_GetGPUDeviceDriver(gpu),
                 known(info != NULL ? info : SDL_GetStringProperty(p, SDL_PROP_GPU_DEVICE_DRIVER_VERSION_STRING, NULL)));
    } else if (view_renderer() != NULL) {
        host_log("graphics: shown by %s", known(SDL_GetRendererName(view_renderer())));
    }
    all = SDL_GetDisplays(&n);
    for (i = 0; all != NULL && i < n; i++) {
        const SDL_DisplayMode* m = SDL_GetCurrentDisplayMode(all[i]);
        host_log("display %d: %s, %d by %d at %.2f Hz, scale %.2f%s", i + 1, known(SDL_GetDisplayName(all[i])), m != NULL ? m->w : 0,
                 m != NULL ? m->h : 0, m != NULL ? m->refresh_rate : 0.0f, SDL_GetDisplayContentScale(all[i]),
                 all[i] == on ? ", the window on it" : "");
    }
    SDL_free(all);
    if (w != NULL) {
        SDL_GetWindowSizeInPixels(w, &ww, &wh);
        host_log("window: %d by %d%s", ww, wh, SDL_GetWindowFlags(w) & SDL_WINDOW_FULLSCREEN ? ", full screen" : "");
    }
    config_changed(set, sizeof set);
    host_log("settings: %s", set[0] != '\0' ? set : "all as they come");
}

/* DOA2_PRIORITY, for a test: 0 as any program, 1 the game's thread (the default), 2 the whole process too: no better, measured */
void run_first(void) {
    const char* e = getenv("DOA2_PRIORITY");
    int how = e != NULL ? atoi(e) : 1;
    if (how >= 1) {
        SDL_SetCurrentThreadPriority(SDL_THREAD_PRIORITY_HIGH);
    }
#ifdef _WIN32
    if (how >= 2) {
        SetPriorityClass(GetCurrentProcess(), ABOVE_NORMAL_PRIORITY_CLASS);
    }
#endif
}

int cpu_busy(void) {
#ifdef _WIN32
    static ULONGLONG idle_was, all_was;
    FILETIME i, k, u;
    ULONGLONG idle, all;
    int busy;
    if (!GetSystemTimes(&i, &k, &u)) {
        return -1;
    }
    idle = (ULONGLONG)i.dwHighDateTime << 32 | i.dwLowDateTime;
    all = ((ULONGLONG)k.dwHighDateTime << 32 | k.dwLowDateTime) + ((ULONGLONG)u.dwHighDateTime << 32 | u.dwLowDateTime);
    busy = all_was == 0 || all == all_was ? -1 : (int)(100 - 100 * (idle - idle_was) / (all - all_was));
    idle_was = idle, all_was = all;
    return busy;
#else
    return -1;
#endif
}
