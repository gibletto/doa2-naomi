/*
 * net_sound.c  The sound in rollback. The sound chip isn't put back with the game, so a frame run again would start its
 * sounds a second time. Each request is noted with its frame, and those of frames put back are free until the frames run
 * again ask for them:
 * - an effect or a voice asked for again at its frame, or NEAR it (a hit that the right input moves a little), was heard
 *   and isn't sent; twice in a frame is two. One that only the corrected frames have is sent up to LATE frames late;
 * - music, stops, fades and volumes count by their order: as long as they come as they were sent, they aren't sent again;
 *   from the first that differs on, all are.
 * One heard that the corrected frames don't have rings on, and is counted. But some of a stage's own go on until they are
 * stopped (the water, the blizzard): such a one is stopped. The driver can only stop all of the stage's own at once, so
 * those that belong are then started again. None of this is in the game's state, and the game isn't told
 */

#include <stdlib.h>

#include "naomi_host.h"
#include "net_game.h"
#include "net_sound.h"

int32_t nlsndSeqRequest(uint32_t request);

enum { NOTES = 256, NEAR = 2, LATE = 4, LOOPS = 16 };

#define STAGE_OFF 0x021100A0u       /* off: the stage's own, all effects, all sounds */
#define EFFECTS_OFF 0x000300A0u
#define ALL_OFF 0x000100A0u

typedef struct {
    uint32_t request;
    unsigned frame;
    int free;           /* sent in a frame since put back, and not asked for again yet */
} NOTE;

static NOTE note[NOTES];
static unsigned notes, live;
static struct {
    uint32_t request;
    unsigned frame;
    int free;               /* as in NOTE */
} loop[LOOPS];              /* those that go on until stopped */
static int loops;
static int own;             /* a request of this file's, not the game's */
static struct {
    unsigned sent, again, late, left, gone, gone_order, stopped;
} count;

/* an effect or a voice; else the driver's own commands and the music */
static int effect(uint32_t request) {
    return (request & 0xFF) >= 0xA9 && (request & 0xFF) <= 0xAB;
}

/* a stage's own that goes on until it's stopped, as measured with the driver: all of the water's (stages 1 and 15), two of
   the blizzard's (0) */
static int goes_on(uint32_t request) {
    unsigned no = (request >> 16) & 127;
    int stage;
    if ((request & 0xF0FF) != 0x40A9) {
        return 0;
    }
    stage = net_stage();
    return stage == 1 || stage == 15 ? no <= 8 && no % 2 == 0 : stage == 0 && (no == 0 || no == 2);
}

static unsigned oldest(void) {
    return notes > NOTES ? notes - NOTES : 0;
}

static void gone(NOTE* n) {
    n->free = 0;
    if (effect(n->request)) {
        count.gone++;
    } else {
        count.gone_order++;
    }
    if (getenv("DOA2_SNDLOG") != NULL) {
        host_detail("sound: %08X of frame %u isn't in the frames run again", (unsigned)n->request, n->frame);
    }
}

static void send(uint32_t request) {
    own = 1;
    nlsndSeqRequest(request);
    own = 0;
}

/* the loops of frames put back that weren't asked for again by frame now: stopped */
static void loops_check(unsigned now) {
    int i, kept = 0, wrong = 0;
    for (i = 0; i < loops; i++) {
        wrong += loop[i].free && loop[i].frame + NEAR < now;
    }
    if (wrong == 0) {
        return;
    }
    count.stopped += (unsigned)wrong;
    send(STAGE_OFF);
    for (i = 0; i < loops; i++) {
        if (!loop[i].free) {
            loop[kept++] = loop[i];
            send(loop[i].request);
        }
    }
    loops = kept;
}

/* 1: such a one sounds already */
static int loop_heard(uint32_t request, unsigned now) {
    int i;
    for (i = 0; i < loops; i++) {
        if (loop[i].free && loop[i].request == request && loop[i].frame + NEAR >= now && now + NEAR >= loop[i].frame) {
            loop[i].free = 0;
            loop[i].frame = now;
            count.again++;
            return 1;
        }
    }
    if (loops < LOOPS) {
        loop[loops].request = request, loop[loops].frame = now, loop[loops].free = 0;
        loops++;
    }
    count.sent++;
    return 0;
}

void net_sound_begin(void) {
    notes = live = 0;
    loops = 0;
    count.sent = count.again = count.late = count.left = count.gone = count.gone_order = count.stopped = 0;
}

void net_sound_back(unsigned from) {
    unsigned i, now = naomi_frames();
    live = from;
    for (i = 0; i < (unsigned)loops; i++) {
        loop[i].free |= loop[i].frame > now;
    }
    for (i = oldest(); i < notes; i++) {
        NOTE* n = &note[i % NOTES];
        if (n->frame > now) {       /* as state_load undoes them */
            n->free = 1;
        } else if (n->free && n->frame + NEAR < now) {
            gone(n);
        }
    }
}

void net_sound_shown(void) {
    loops_check(naomi_frames());
}

int net_sound_heard(uint32_t request) {
    unsigned i, now = naomi_frames();
    NOTE* n;
    if (own) {
        return 0;
    }
    if (goes_on(request)) {
        return loop_heard(request, now);
    }
    for (i = oldest(); i < notes; i++) {
        n = &note[i % NOTES];
        if (!n->free || effect(n->request) != effect(request)) {
            continue;
        }
        if (!effect(request) && n->request != request) {
            for (; i < notes; i++) {
                n = &note[i % NOTES];
                if (n->free && !effect(n->request)) {
                    gone(n);
                }
            }
            break;
        }
        if (n->request == request && (!effect(request) || (n->frame + NEAR >= now && now + NEAR >= n->frame))) {
            n->free = 0;
            n->frame = now;
            count.again++;
            return 1;
        }
    }
    n = &note[notes++ % NOTES];
    n->request = request, n->frame = now, n->free = 0;
    if (effect(request) && live > now + LATE) {
        count.left++;
        return 1;
    }
    count.late += live > now;
    count.sent++;
    if (request == STAGE_OFF || request == EFFECTS_OFF || request == ALL_OFF) {
        loops = 0;
    }
    return 0;
}

void net_sound_report(void) {
    unsigned i;
    for (i = oldest(); i < notes; i++) {
        if (note[i % NOTES].free) {
            gone(&note[i % NOTES]);
        }
    }
    loops_check((unsigned)-1);
    host_detail("netplay: sounds: %u sent (%u of them late), %u of frames run again heard before, %u too late to send; heard "
             "but not in the corrected frames: %u, %u that go on, stopped, and %u of the music and commands", count.sent, count.late, count.again,
             count.left, count.gone, count.stopped, count.gone_order);
}
