/* mister_reset.c  mister_reset.h */

#include "mister_reset.h"

#define AT(x) ((x) / 4)
#define NO_REFRESH_US 2000000u
#define GAP_US 50000u               /* between two looks: another wait */
#define BACK_US 1000000u            /* the core has so long to come back */
#define TAG 0x32525650u             /* "PVR2" */
#define BEAT 999u                   /* the kit takes a count that jumps by 1000 for another core's */

int core_stuck(CORE_LOOK* l, const CORE_WAYS* w, unsigned refreshes) {
    volatile uint32_t* c = w->ctrl;
    uint64_t now = w->us();
    uint32_t done = *w->fence, refresh = c[AT(0x2008)] & 0xFFFF, cp, renderer, fb_hold;
    int i;
    if (l->at == 0 || now - l->at > GAP_US || done != l->done) {
        l->done = done, l->refresh = refresh, l->same = 0, l->moved = now;
    }
    l->at = now;
    for (i = 0; i < CORE_WORDS; i++) {
        l->words[i] = c[AT(0x2020) + i];
    }
    if (refresh == l->refresh) {
        return now - l->moved > NO_REFRESH_US;
    }
    l->refresh = refresh, l->moved = now;
    cp = l->words[1] >> 26;         /* the command processor's state */
    renderer = l->words[3] >> 5;    /* the renderer's, and its units' */
    fb_hold = l->words[2] >> 28 & 1;        /* the frame waits until its picture has left the screen */
    l->same = !fb_hold && l->same != 0 && cp == l->cp && renderer == l->renderer ? l->same + 1 : !fb_hold;
    l->cp = cp, l->renderer = renderer;
    return l->same > refreshes;
}

static int until(const CORE_WAYS* w, uint64_t from, int at, uint32_t value) {
    while (w->ctrl[at] != value) {
        if (w->us() - from > BACK_US) {
            return 0;
        }
        w->nap(100);
    }
    return 1;
}

int core_reset(const CORE_WAYS* w, uint32_t sent) {
    /* what a program or the launcher has set and the core clears when it starts, each with its tag in the second word: the
       picture's place, the OSD's lines hidden and held; the refresh's timing is two of them with the tag in the last */
    static const uint16_t kept[] = { 0x48, 0x60, 0x68, 0x70, 0x78 };
    volatile uint32_t* c = w->ctrl;
    uint32_t was[5][2], session, tail, screen, count, i;
    uint64_t from = w->us();
    if (!w->hold()) {
        return 0;
    }
    session = c[AT(0x30)], tail = session & 0xFFFFF;
    for (i = 0; i < 5; i++) {
        was[i][0] = c[AT(kept[i])], was[i][1] = c[AT(kept[i]) + 1];
    }
    /* the core counts its refreshes from 0 again: the kit led there in steps that it doesn't take for another core */
    screen = c[AT(0x2008)] & 0xFFFF0000u, count = c[AT(0x2008)] & 0xFFFF;
    w->beat();                      /* its last look was some refreshes ago */
    while (count != 0) {
        count = count + BEAT > 0xFFFF ? 0 : count + BEAT;
        c[AT(0x2008)] = screen | count;
        w->beat();
    }
    for (i = 0; i < tail; i++) {
        w->ring[i] = 0;             /* no operation: the new session runs up to where the kit goes on */
    }
    /* what stands here when the core starts is not acted on; another number after it begins a session */
    c[AT(0x30)] = ((session >> 20) == 1 ? 2u : 1u) << 20;
    c[AT(0x3C)] = 0;
    c[AT(0x10)] = 0;
    __sync_synchronize();
    w->let_go();
    if (!until(w, from, AT(0x10), TAG)) {
        return 0;
    }
    w->nap(2000);                   /* its other words, and its first look at ours */
    for (i = 0; i < 5; i++) {
        c[AT(kept[i])] = was[i][0];
        __sync_synchronize();
        c[AT(kept[i]) + 1] = was[i][1];
        __sync_synchronize();
    }
    *w->fence = sent;
    __sync_synchronize();
    c[AT(0x30)] = session;
    __sync_synchronize();
    return until(w, from, AT(0x3C), session >> 20) && until(w, from, AT(0x38), tail);
}
