/*
 * coro_win32.c  Coroutines for 32-bit Windows: coro_i386_swap saves ebp, ebx, esi and edi and swaps stacks, as in
 * coro_i386.c. Not fibers: netplay's state holds the stacks in use, and a fiber's can't be read or put back. The float
 * modes are the thread's, the same in every coroutine, as they were with fibers
 */

#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "coro.h"

/* what Windows keeps of a thread's stack, at fs:0, the way to its exception handlers with it */
enum { TIB_HANDLERS = 0, TIB_TOP = 4, TIB_LIMIT = 8, TIB_BLOCK = 0xE0C };

struct coro {
    void* sp;
    void* stack;                /* its lowest page can't be touched: a stack too deep ends there, not in other memory */
    unsigned stack_size;
    void (*fn)(void*);
    void* arg;
    uint32_t tib[4];
};

static coro main_coro;
static coro* current;

static inline uint32_t tib_get(uint32_t at) {
    uint32_t v;
    __asm__ volatile("movl %%fs:(%1), %0" : "=r"(v) : "r"(at));
    return v;
}

static inline void tib_set(uint32_t at, uint32_t v) {
    __asm__ volatile("movl %0, %%fs:(%1)" : : "r"(v), "r"(at) : "memory");
}

/* outside any C function, so that gcc takes it as an ordinary call, which may change eax, ecx and edx */
void coro_i386_swap(void** save_sp, void* load_sp);
__asm__(".text\n"
        ".globl _coro_i386_swap\n"
        "_coro_i386_swap:\n"
        "    movl 4(%esp), %eax\n"
        "    movl 8(%esp), %edx\n"
        "    pushl %ebp\n"
        "    pushl %ebx\n"
        "    pushl %esi\n"
        "    pushl %edi\n"
        "    movl %esp, (%eax)\n"
        "    movl %edx, %esp\n"
        "    popl %edi\n"
        "    popl %esi\n"
        "    popl %ebx\n"
        "    popl %ebp\n"
        "    ret\n");

/* the last handler on a coroutine's stack: what Windows does at a thread's end of them, so that a crash is still noted */
static int __cdecl last_handler(EXCEPTION_RECORD* record, void* frame, CONTEXT* context, void* dispatch) {
    EXCEPTION_POINTERS p = { record, context };
    LONG said;
    (void)frame, (void)dispatch;
    if (record->ExceptionFlags & (EXCEPTION_UNWINDING | EXCEPTION_EXIT_UNWIND)) {
        return 1;                                       /* on to the next: there is none */
    }
    said = UnhandledExceptionFilter(&p);
    if (said == EXCEPTION_EXECUTE_HANDLER) {
        TerminateProcess(GetCurrentProcess(), record->ExceptionCode);
    }
    return said == EXCEPTION_CONTINUE_EXECUTION ? 0 : 1;
}

static void coro_start(void) {
    current->fn(current->arg);
    abort();                                            /* a coroutine never returns */
}

coro* coro_self(void) {
    if (current == NULL) {
        current = &main_coro;
    }
    return current;
}

/* as if it had switched away at the start of coro_start, entered with the stack 16-byte aligned */
static void start_on_stack(coro* c, void (*fn)(void*), void* arg) {
    uint32_t* top = (uint32_t*)((char*)c->stack + c->stack_size);
    c->fn = fn;
    c->arg = arg;
    top -= 4;
    top[0] = 0xFFFFFFFFu;                               /* the one handler: no next */
    top[1] = (uint32_t)(uintptr_t)last_handler;
    c->tib[0] = (uint32_t)(uintptr_t)top;
    c->tib[1] = (uint32_t)(uintptr_t)c->stack + c->stack_size;
    c->tib[2] = c->tib[3] = (uint32_t)(uintptr_t)c->stack;
    /* what coro_i386_swap pops: edi, esi, ebx, ebp, then coro_start, whose return address is never used */
    top -= 1;
    *top = 0;
    top -= 1;
    *top = (uint32_t)(uintptr_t)coro_start;
    top -= 4;
    memset(top, 0, 4 * 4);
    c->sp = top;
}

coro* coro_create(void (*fn)(void*), void* arg, unsigned stack_size) {
    coro* c = calloc(1, sizeof(coro));
    DWORD was;
    coro_self();
    stack_size = ((stack_size + 0xFFFu) & ~0xFFFu) + 0x1000;
    if (c != NULL) {
        c->stack = VirtualAlloc(NULL, stack_size, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    }
    if (c == NULL || c->stack == NULL || !VirtualProtect(c->stack, 0x1000, PAGE_NOACCESS, &was)) {
        fprintf(stderr, "coro_create: no memory for a %u byte stack\n", stack_size);
        abort();
    }
    c->stack_size = stack_size;
    start_on_stack(c, fn, arg);
    return c;
}

void coro_restart(coro* c, void (*fn)(void*), void* arg) {
    if (c != current && c != &main_coro) {
        start_on_stack(c, fn, arg);
    }
}

void coro_delete(coro* c) {
    if (c != NULL && c != current && c != &main_coro) {
        VirtualFree(c->stack, 0, MEM_RELEASE);
        free(c);
    }
}

void coro_switch(coro* to) {
    static const uint32_t at[4] = { TIB_HANDLERS, TIB_TOP, TIB_LIMIT, TIB_BLOCK };
    coro* from = coro_self();
    int i;
    if (to != from) {
        current = to;
        for (i = 0; i < 4; i++) {
            from->tib[i] = tib_get(at[i]);
            tib_set(at[i], to->tib[i]);
        }
        coro_i386_swap(&from->sp, to->sp);
    }
}

size_t coro_used(const coro* c, void** sp) {
    *sp = c->sp;
    return (size_t)((char*)c->stack + c->stack_size - (char*)c->sp);
}

void coro_set(coro* c, void* sp) {
    c->sp = sp;
}
