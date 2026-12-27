/*
 * mister_screen.c  The frames between the game and the screen: no more than the picture needs, as each is a refresh more
 * from the pad to the picture. A pause leaves one or two too many behind it, which nothing else takes away: the core
 * shows every frame, in order, one a refresh, and the game makes one a refresh
 */

#include <math.h>
#include <stdlib.h>

#include "mister_screen.h"

#define SLACK_MS 15.5           /* a frame drawn by then is safely done at the next refresh */
#define CLEAR 8                 /* frames in a row the core has to keep up with before a refresh is given up, at a calm moment */
#define CALM 60                 /* and for how many frames one lasts */
#define NEED 30                 /* the same in a fight, at first: a picture stays twice as long, which shows */
#define NEED_MOST 240
#define CUT 4                   /* frames after a cut of the view in which a picture may be left out */
#define LASTS 600               /* a refresh given up was worth it if no more wait again for so many frames */

uint16_t screen_timing(int mode, double hz, double* got, double* khz) {
    static const int periods[SCREEN_MODES] = { 794, 1588, 1592 }, lines[SCREEN_MODES] = { 525, 263, 262 };
    int nd, ld, inter = mode == SCREEN_480I;
    double best = 1e9, lo = mode == SCREEN_480P ? 31.0e3 : 15.3e3, hi = mode == SCREEN_480P ? 31.8e3 : 16.0e3;
    uint16_t word = 0;
    for (nd = mode == SCREEN_480P ? -7 : 0; nd <= 40; nd++) {
        for (ld = -8; ld <= 64; ld++) {
            double line = 25e6 / (periods[mode] + ld), r, off;
            if (line < lo || line > hi) {
                continue;
            }
            r = inter ? 2 * line / (2 * (lines[mode] + nd) - 1) : line / (lines[mode] + nd);
            off = fabs(r - hz) + 1e-9 * (abs(nd) + abs(ld));
            if (off < best) {
                best = off;
                word = (uint16_t)((ld & 0x1FF) | (nd & 0x7F) << 9);
                *got = r;
                *khz = line / 1e3;
            }
        }
    }
    return word;
}

/* whether the frames given up lasted: twice as sure the next time, or half */
static void judge(SCREEN_QUEUE* q, int behind) {
    if (q->need == 0) {
        q->need = NEED;
    }
    if (q->given == 0) {
        return;
    }
    q->since++;
    if (q->since > 3 && behind >= q->given) {
        q->need = q->need * 2 > NEED_MOST ? NEED_MOST : q->need * 2;
        q->given = 0;
    } else if (q->since >= LASTS) {
        q->need = q->need / 2 < NEED ? NEED : q->need / 2;
        q->given = 0;
    }
}

int screen_queue(SCREEN_QUEUE* q, int behind, int waited, int early, double ms, int fields, int calm) {
    q->behind[behind < 0 ? 0 : behind > 4 ? 4 : behind]++;
    if (q->rest > 0) {
        q->rest--;
    }
    /* a frame too many, with time to spare: where the game or the core runs late the same frames keep the picture going */
    judge(q, behind);
    q->calm = calm == VIEW_CALM ? CALM : calm == VIEW_CUT && q->calm < CUT ? CUT : q->calm > 0 ? q->calm - 1 : 0;
    q->clear = early ? q->clear + 1 : 0;        /* a field waits no longer than it must: a frame too many has it on the other lines */
    q->deep = behind >= 2 && (waited || behind >= 3) ? q->deep + 1 : 0;
    if (q->patient && !fields) {
        if (q->deep >= 4 && q->clear >= CLEAR && q->calm > 0) {
            q->deep = 0;
            q->given = behind, q->since = 0;
            q->left++;
            return SCREEN_LEAVE;
        }
        if (q->deep < q->patient) {
            goto light;
        }
    }
    if (q->deep >= 4 && q->clear >= (fields || q->calm > 0 ? CLEAR : q->need)) {
        q->deep = 0;
        q->given = behind, q->since = 0;
        q->drained++;
        return SCREEN_WAIT;
    }
    if (fields) {
        q->shallow = behind == 0 ? q->shallow + 1 : 0;
        if (q->shallow >= 4) {
            q->shallow = 0;
            q->pushed++;
            return SCREEN_PUSH;
        }
        return SCREEN_GO;
    }
light:
    /* light scenes: each frame is on the screen at the next refresh */
    q->slack = behind == 1 && waited && ms < SLACK_MS ? q->slack + 1 : 0;
    if (q->slack >= 60 && q->rest == 0) {
        q->slack = 0;
        q->rest = 1800;
        q->drained++;
        return SCREEN_WAIT;
    }
    return SCREEN_GO;
}
