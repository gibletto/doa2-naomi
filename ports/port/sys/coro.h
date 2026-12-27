/*
 * coro.h  Stackful coroutines for the game's task kernel (coro_win32.c, coro_i386.c, coro_arm.c)
 */

#ifndef CORO_H
#define CORO_H

#include <stddef.h>

typedef struct coro coro;

coro* coro_self(void);                                  /* the first call adopts the thread */
coro* coro_create(void (*fn)(void*), void* arg, unsigned stack_size);
void coro_restart(coro* c, void (*fn)(void*), void* arg);
void coro_delete(coro* c);
void coro_switch(coro* to);

/* for netplay's state (Windows, Linux, ARM): a coroutine that waits */
size_t coro_used(const coro* c, void** sp);             /* the bytes from its stack pointer to its stack's top */
void coro_set(coro* c, void* sp);                       /* where it waits, its stack's bytes put back by the caller */

#endif
