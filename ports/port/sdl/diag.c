/*
 * diag.c  Notes in the log for when something goes wrong, at no cost while nothing does. A crash logs its place and
 * its stack (on Windows with DOA2_LOG=full, also a small minidump beside the log: it has the threads' stacks, and so may
 * have what a player typed). A watchdog thread logs when the main loop has made no
 * turn for 5 seconds, which part of the turn it is stuck in, and (on Windows) the game thread's stack, and again
 * when the frames come back.
 */

#ifndef _GNU_SOURCE
#define _GNU_SOURCE     /* dladdr, the registers' names */
#endif
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <pthread.h>

#include "naomi_host.h"
#include "config.h"
#include "diag.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <signal.h>
#else
#include <time.h>
#include <signal.h>
#include <unistd.h>
#include <dlfcn.h>
#include <execinfo.h>
#include <ucontext.h>
#endif

volatile int diag_stage;
volatile unsigned diag_turns;
void (*diag_dying)(void);

static const char* const stages[] = { "the start", "the events", "the game", "the sound", "the picture's present",
                                      "the menu", "netplay", "the exit" };

static pthread_t watcher;
static volatile int watching;

static const char* stage_name(void) {
    int s = diag_stage;
    return s >= 0 && s < (int)(sizeof stages / sizeof *stages) ? stages[s] : "?";
}

static void sleep_ms(int ms) {
#ifdef _WIN32
    Sleep((DWORD)ms);
#else
    struct timespec t = { ms / 1000, (long)(ms % 1000) * 1000000L };
    nanosleep(&t, NULL);
#endif
}

#ifdef _WIN32
/* ---- Windows: places as module+offset, and the code addresses found on a stack ---- */

static HANDLE game_thread;
static char dump_path[1100];
static uintptr_t stack_words[4096];

static int is_code(uintptr_t a) {
    MEMORY_BASIC_INFORMATION m;
    if (a < 0x10000 || VirtualQuery((LPCVOID)a, &m, sizeof m) == 0) {
        return 0;
    }
    return m.State == MEM_COMMIT && m.Type == MEM_IMAGE &&
           (m.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) != 0;
}

/* a return address: the instruction before it is a call (E8 rel32, or FF /2 through a register or memory) */
static int after_call(uintptr_t a) {
    unsigned char b[8];
    SIZE_T got = 0;
    int i;
    if (!ReadProcessMemory(GetCurrentProcess(), (LPCVOID)(a - 8), b, 8, &got) || got != 8) {
        return 0;
    }
    if (b[3] == 0xE8) {
        return 1;
    }
    for (i = 1; i <= 6; i++) {
        if (b[8 - i - 1] == 0xFF && (b[8 - i] & 0x38) == 0x10) {
            return 1;
        }
    }
    return 0;
}

static const char* place(uintptr_t a, char* buf, size_t size) {
    HMODULE m = NULL;
    char path[MAX_PATH];
    const char* name = "?";
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           (LPCSTR)a, &m) &&
        GetModuleFileNameA(m, path, sizeof path) > 0) {
        name = strrchr(path, '\\') != NULL ? strrchr(path, '\\') + 1 : path;
    }
    snprintf(buf, size, "%s+%lx", name, (unsigned long)(a - (uintptr_t)m));
    return buf;
}

/* the stack from SP, as far as it reads (copied while its thread may be held: no heap, no locks) */
static int copy_stack(uintptr_t sp) {
    int n = 0;
    while (n < 4096) {
        SIZE_T got = 0;
        if (!ReadProcessMemory(GetCurrentProcess(), (LPCVOID)(sp + n * sizeof(uintptr_t)), &stack_words[n],
                               256 * sizeof(uintptr_t), &got) ||
            got == 0) {
            break;
        }
        n += (int)(got / sizeof(uintptr_t));
    }
    return n;
}

/* the place it was at, then the stack's words that point into code: its callers among them */
static void log_stack(uintptr_t pc, int words) {
    char at[300];
    int i, shown = 0;
    uintptr_t last = 0;
    host_log("  at %s", place(pc, at, sizeof at));
    for (i = 0; i < words && shown < 32; i++) {
        uintptr_t w = stack_words[i];
        if (w != last && is_code(w) && after_call(w)) {
            host_log("  stack %s", place(w, at, sizeof at));
            last = w, shown++;
        }
    }
}

static void context_pc_sp(const CONTEXT* c, uintptr_t* pc, uintptr_t* sp) {
#if defined(_M_X64) || defined(__x86_64__)
    *pc = (uintptr_t)c->Rip, *sp = (uintptr_t)c->Rsp;
#elif defined(_M_ARM64) || defined(__aarch64__)
    *pc = (uintptr_t)c->Pc, *sp = (uintptr_t)c->Sp;
#else
    *pc = (uintptr_t)c->Eip, *sp = (uintptr_t)c->Esp;
#endif
}

/* the game thread held for a moment, its registers and stack copied, then let go before anything is looked up */
static void game_stack(void) {
    CONTEXT c;
    uintptr_t pc, sp;
    int n;
    if (game_thread == NULL || SuspendThread(game_thread) == (DWORD)-1) {
        return;
    }
    memset(&c, 0, sizeof c);
    c.ContextFlags = CONTEXT_CONTROL;
    if (!GetThreadContext(game_thread, &c)) {
        ResumeThread(game_thread);
        return;
    }
    context_pc_sp(&c, &pc, &sp);
    n = copy_stack(sp);
    ResumeThread(game_thread);
    log_stack(pc, n);
}

typedef BOOL(WINAPI* DUMP_FN)(HANDLE, DWORD, HANDLE, int, const void*, const void*, const void*);

/* MINIDUMP_EXCEPTION_INFORMATION, as dbghelp.h has it */
typedef struct {
    DWORD thread;
    EXCEPTION_POINTERS* pointers;
    BOOL client;
} DUMP_EXCEPTION;

static void write_dump(EXCEPTION_POINTERS* ep) {
    HMODULE dbghelp = LoadLibraryA("dbghelp.dll");
    DUMP_FN dump = dbghelp != NULL ? (DUMP_FN)(void*)GetProcAddress(dbghelp, "MiniDumpWriteDump") : NULL;
    HANDLE f;
    DUMP_EXCEPTION e = { GetCurrentThreadId(), ep, FALSE };
    if (dump == NULL || dump_path[0] == 0) {
        return;
    }
    f = CreateFileA(dump_path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) {
        return;
    }
    /* MiniDumpNormal | MiniDumpWithThreadInfo: each thread's stack and registers, no heap; tens of KB */
    if (dump(GetCurrentProcess(), GetCurrentProcessId(), f, 0x1000, ep != NULL ? &e : NULL, NULL, NULL)) {
        host_log("crash: a minidump for the developers in doa2-crash.dmp");
    }
    CloseHandle(f);
}

static LONG WINAPI on_crash(EXCEPTION_POINTERS* ep) {
    static LONG once;
    const EXCEPTION_RECORD* r = ep->ExceptionRecord;
    uintptr_t pc, sp;
    char at[300];
    if (InterlockedExchange(&once, 1) != 0) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    host_log_broken();
    host_log("crash: exception %08lX at %s, in thread %lu%s (the game's thread was in %s, turn %u)",
             (unsigned long)r->ExceptionCode, place((uintptr_t)r->ExceptionAddress, at, sizeof at),
             (unsigned long)GetCurrentThreadId(),
             game_thread != NULL && GetThreadId(game_thread) == GetCurrentThreadId() ? ", the game's" : "",
             stage_name(), diag_turns);
    if (r->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && r->NumberParameters >= 2) {
        host_log("crash: %s address %p", r->ExceptionInformation[0] == 0 ? "reading" : r->ExceptionInformation[0] == 8
                 ? "running" : "writing", (void*)r->ExceptionInformation[1]);
    }
    context_pc_sp(ep->ContextRecord, &pc, &sp);
    log_stack(pc, copy_stack(sp));
    write_dump(ep);
    return EXCEPTION_CONTINUE_SEARCH;
}

static void on_abort(int sig) {
    CONTEXT c;
    uintptr_t pc, sp;
    (void)sig;
    host_log_broken();
    host_log("crash: the C library's abort (the game's thread was in %s, turn %u)", stage_name(), diag_turns);
    RtlCaptureContext(&c);
    context_pc_sp(&c, &pc, &sp);
    log_stack(pc, copy_stack(sp));
    write_dump(NULL);
    signal(SIGABRT, SIG_DFL);
}

#else
/* ---- Linux and the MiSTer: places as module+offset, by glibc's unwinder ---- */

static void place_said(const char* what, uintptr_t a) {
    Dl_info i;
    if (dladdr((void*)a, &i) != 0 && i.dli_fname != NULL) {
        const char* name = strrchr(i.dli_fname, '/');
        host_log("  %s %s+%lx", what, name != NULL ? name + 1 : i.dli_fname, (unsigned long)(a - (uintptr_t)i.dli_fbase));
    }
}

static void on_fatal(int sig, siginfo_t* info, void* context) {
    const ucontext_t* c = context;
    void* at[32];
    int i, n;
    host_log_broken();
    host_log("crash: signal %d, address %p (the game's thread was in %s, turn %u)", sig, info->si_addr, stage_name(), diag_turns);
#if defined(__arm__)
    place_said("at", c->uc_mcontext.arm_pc);
    place_said("from", c->uc_mcontext.arm_lr);
#elif defined(__i386__)
    place_said("at", (uintptr_t)c->uc_mcontext.gregs[REG_EIP]);
#else
    (void)c;
#endif
    n = backtrace(at, 32);
    for (i = 0; i < n; i++) {
        place_said("stack", (uintptr_t)at[i]);
    }
    if (diag_dying != NULL) {
        diag_dying();
    }
    raise(sig);         /* once this returns, as it is held off till then: one sent by another program too */
}

/* the signals nothing else here has taken; each then does what it would have */
void diag_catch(void) {
    static const int sigs[] = { SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT };
    struct sigaction a, was;
    void* one[1];
    size_t i;
    backtrace(one, 1);          /* loads what it needs, which a crash can't */
    for (i = 0; i < sizeof sigs / sizeof sigs[0]; i++) {
        if (sigaction(sigs[i], NULL, &was) == 0 && !(was.sa_flags & SA_SIGINFO) && was.sa_handler == SIG_DFL) {
            memset(&a, 0, sizeof a);
            a.sa_sigaction = on_fatal;
            a.sa_flags = SA_SIGINFO | (int)SA_RESETHAND;
            sigemptyset(&a.sa_mask);
            sigaction(sigs[i], &a, NULL);
        }
    }
}
#endif

/* ---- the watchdog: no turn of the main loop for 5 s, and again at 30 s ---- */

static void* watch(void* arg) {
    unsigned last = diag_turns;
    int quiet = 0, told = 0;
    (void)arg;
    while (watching) {
        sleep_ms(250);
        if (diag_turns != last) {
            if (told) {
                host_log("watchdog: frames again after %.1f s", quiet / 1000.0);
            }
            last = diag_turns, quiet = 0, told = 0;
            continue;
        }
        quiet += 250;   /* counted in sleeps, so a PC's own sleep or hibernation doesn't count */
        if ((told == 0 && quiet >= 5000) || (told == 1 && quiet >= 30000)) {
            told++;
            host_log("watchdog: no frame for %d s (turn %u); the game's thread is in %s", quiet / 1000, last,
                     stage_name());
#ifdef _WIN32
            game_stack();
#endif
            host_log_now();     /* the player may end it by force */
        }
    }
    return NULL;
}

void diag_start(void) {
#ifdef _WIN32
    DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &game_thread,
                    THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, 0);
    if (host_log_full() && host_save_path("") != NULL) {
        snprintf(dump_path, sizeof dump_path, "%s", host_save_path("doa2-crash.dmp"));
    }
    SetUnhandledExceptionFilter(on_crash);
    signal(SIGABRT, on_abort);
#else
    diag_catch();
#endif
    watching = 1;
    if (pthread_create(&watcher, NULL, watch, NULL) != 0) {
        watching = 0;
    }
}

void diag_stop(void) {
    if (watching) {
        watching = 0;
        pthread_join(watcher, NULL);
    }
}
