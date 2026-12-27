/*
 * net_report.c  Notes each round of a netplay game as it is decided, and the finished game as one line of whole numbers.
 * A frame played on a guess can be taken back, so a frame is only read once it's too old for that: both sides then read
 * the same frames, and write the same line:
 *   1 WINNER SECONDS TAG STAGE, for each side COUNT FIGHTER..., ROUNDS, and for each round
 *   WHO1 WHO2 WINNER END TIME LIFE1 LIFE2 COMBO1 COMBO2
 * The first 1 is the format. WINNER is the side, 0 or 1, or 2 for a draw; WHO the side's fighter that ended the round; END 0 K.O.,
 * 1 GREAT, 2 a double K.O., 3 time up; TIME and LIFE what was left; COMBO the side's longest in the round
 */

#include <stdio.h>
#include <string.h>

#include "naomi_host.h"
#include "net_game.h"
#include "net_report.h"

enum { KEPT = 32, SURE = 20, ROUNDS = 9, WAITING = 4, FORMAT = 1 };     /* SURE: past the longest prediction window, 16 */

typedef struct {
    int who[2], winner, end, time, life[2], combo[2];
} ROUND;

static NET_FIGHT kept[KEPT];
static unsigned next;           /* the next frame to read */
static NET_FIGHT first, last;   /* the game's first frame, and the frame read before this one */
static ROUND rounds[ROUNDS];
static int nrounds;             /* -1: no game, or one not seen from its first round */
static unsigned frames;         /* the game's, while its rounds were played */
static int combo[2];            /* each side's longest in the round so far */
static char done[WAITING][REPORT_TEXT];
static int ndone;

void net_report_begin(void) {
    memset(&last, 0, sizeof last);
    next = frames = 0;
    ndone = 0;
    nrounds = -1;
}

static void put(char* to, int* at, int v) {
    if (*at < REPORT_TEXT - 12) {
        *at += snprintf(to + *at, (size_t)(REPORT_TEXT - *at), *at > 0 ? " %d" : "%d", v);
    }
}

static void finished(int winner) {
    char* to = done[ndone];
    int at = 0, i, k;
    if (ndone == WAITING) {
        return;
    }
    put(to, &at, FORMAT);
    put(to, &at, winner);
    put(to, &at, frames >= 60 ? (int)(frames / 60) : 1);
    put(to, &at, first.tag);
    put(to, &at, first.stage);
    for (i = 0; i < 2; i++) {
        put(to, &at, 1 + first.tag);
        for (k = 0; k <= first.tag; k++) {
            put(to, &at, first.side[i].team[k]);
        }
    }
    put(to, &at, nrounds);
    for (i = 0; i < nrounds; i++) {
        const ROUND* r = &rounds[i];
        const int v[] = { r->who[0], r->who[1], r->winner, r->end, r->time, r->life[0], r->life[1], r->combo[0], r->combo[1] };
        for (k = 0; k < (int)(sizeof v / sizeof v[0]); k++) {
            put(to, &at, v[k]);
        }
    }
    ndone++;
    host_detail("netplay: a finished game: %s", to);
}

/* a frame nothing can take back */
static void sure(const NET_FIGHT* f) {
    int i;
    if (!f->two) {
        nrounds = -1;
    } else if (f->fighting && f->round_no == 0 && !last.fighting && f->side[0].wins + f->side[1].wins == 0) {
        nrounds = 0, frames = 0;
        first = *f;
    }
    frames += f->two && f->fighting;
    for (i = 0; i < 2; i++) {
        if (f->fighting && !last.fighting) {
            combo[i] = 0;
        }
        if (f->side[i].combo > combo[i]) {
            combo[i] = f->side[i].combo;
        }
    }
    if (nrounds >= 0 && last.fighting && !f->fighting && f->decided) {
        ROUND* r = &rounds[nrounds];
        if (nrounds == ROUNDS) {
            nrounds = -1;
            last = *f;
            return;
        }
        nrounds++;
        for (i = 0; i < 2; i++) {
            r->who[i] = first.tag && f->side[i].chr != first.side[i].team[0];
            r->life[i] = f->side[i].life;
            r->combo[i] = combo[i];
        }
        r->winner = f->winner, r->end = f->end, r->time = f->time;
        if (f->side[0].wins >= f->need || f->side[1].wins >= f->need) {
            finished(f->side[0].wins > f->side[1].wins ? 0 : f->side[1].wins > f->side[0].wins ? 1 : 2);
            nrounds = -1;
        }
    }
    last = *f;
}

void net_report_frame(unsigned frame) {
    net_fight(&kept[frame % KEPT]);
    for (; frame >= SURE && next <= frame - SURE; next++) {
        sure(&kept[next % KEPT]);
    }
}

int net_report_take(char text[REPORT_TEXT]) {
    if (ndone == 0) {
        return 0;
    }
    memcpy(text, done[0], REPORT_TEXT);
    memmove(done[0], done[1], (size_t)(--ndone) * sizeof done[0]);
    return 1;
}
