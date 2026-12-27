/*
 * mister_reset.h  Pinedra's core brought back when a frame never ends: the wrapper resets the core alone, and the kit's session
 * goes on where it was. The core's words are those of its doc/CORE.md, section 6
 */

#ifndef MISTER_RESET_H
#define MISTER_RESET_H

#include <stdint.h>

typedef struct {
    volatile uint32_t* ctrl;        /* the control block */
    volatile uint32_t* ring;        /* the command ring's first word */
    volatile uint32_t* fence;       /* the last frame done */
    int (*hold)(void);              /* the core into its reset, where it writes nothing; 0: not done */
    void (*let_go)(void);
    void (*beat)(void);             /* the kit looks at the count of refreshes */
    uint64_t (*us)(void);
    void (*nap)(unsigned us);
} CORE_WAYS;

#define CORE_WORDS 6                /* +0x2020 to +0x2034, what the core says of its own state */
typedef struct {
    uint64_t at, moved;             /* the last look, the last refresh seen */
    uint32_t done, refresh, same;   /* refreshes in a row at which nothing had moved */
    uint32_t cp, renderer;
    uint32_t words[CORE_WORDS];
} CORE_LOOK;

/* A frame that has been sent whole isn't done: looked at as often as one likes. 1: it never will be. That takes so many
   refreshes of the screen in a row at which the core stood in the same state and not for the screen's sake; a screen without
   refreshes (its mode changes) and a wait that has only begun count for nothing, unless two seconds pass without one: the core
   writes the count itself, so its way to the memory may be what stands still */
int core_stuck(CORE_LOOK* l, const CORE_WAYS* w, unsigned refreshes);

/* The core reset and its session taken up again with every frame up to SENT counted as done. 0: it doesn't come back */
int core_reset(const CORE_WAYS* w, uint32_t sent);

#endif
