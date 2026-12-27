/*
 * state_pages.h  The pages of the game's variables that a state needn't copy: those nothing writes to (state_pages.c)
 */

#ifndef STATE_PAGES_H
#define STATE_PAGES_H

#include <stddef.h>
#include <stdint.h>

#define PAGE_SIZE_ 4096
#define PAGES_MOST 1024

/* the pages a state holds, a bit each; the others are as they were, or their copies are kept */
typedef struct {
    unsigned turn, id;
    uint32_t held[PAGES_MOST / 32];
} PAGES;

int pages_begin(char* lo, char* hi);        /* the whole pages from lo to hi may be added; 0: none are ever closed */
void pages_add(char* at, size_t n);         /* there are n bytes of state at at */
int pages_find(const char* at);             /* the page's number, or -1: always copied */
void pages_save(PAGES* p);                  /* a state begins here: its held pages are to be copied */
/* the pages written since go back by put, the newest copy first; those p holds are open then, for the state's own bytes.
   0: too long ago, or
   one from before a load of an older state: those are worth nothing until saved again */
int pages_load(const PAGES* p, void (*put)(char* page, const char* was));
void pages_sure(int sure);                  /* 1: nothing goes back to before now, and no copy is made till 0 */
void pages_trim(unsigned frame);            /* nor to before this frame */
void pages_open(void);                      /* all pages can be written to, by the system too; no state before now loads */
void pages_ready(void* at, size_t n);       /* the system is about to write there: those pages can be written to, as if the game had */
unsigned pages_caught(unsigned* most);      /* first writes to a closed page; the most between two states */

static inline int pages_held(const PAGES* p, int i) {
    return i < 0 || (p->held[i / 32] >> i % 32 & 1);
}

#endif
