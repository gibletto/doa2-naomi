/*
 * test_net_window.c  Rollback in a match and none outside it, in one GekkoNet session: two sessions in one process
 * over a made-up network on a made-up clock, with a made-up game of matches, which end by the players' inputs, and of
 * menus and loads between them. A side sets the prediction window to 0 as its game leaves a match, and back to 8 as
 * the next starts; a load takes each side its own time, in which it doesn't answer. A correction can show that the
 * match ended up to 8 frames ago, so the frames played since were outside it and guesses: the first SETTLE frames
 * outside may still be run again, and the load comes after them. It checks that
 *   - no frame after those is played on a guess or run again, so a load is started once and stands;
 *   - both sides' frames have the same inputs and come to the same state;
 *   - guesses come back with the next match, and nobody is dropped.
 * It counts the matches that ended on a wrong guess and were taken back, and the menus' rate, with the delay a match
 * has and with one raised to the latency. The same seed (the first argument) gives the same output. The
 * CMake target test_net_window of a build with DOA2_NETPLAY. Exit 1: a check failed.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gekkonet.h"

#define FRAME_US 16725          /* 59.79 Hz */
#define RETRY_US 1000           /* a frame waited for is tried again after */
#define WINDOW 8
#define FRAMES 20000
#define PACKETS 8192
#define MATCH_LEAST 120         /* frames before a match can end */
#ifndef SETTLE
#define SETTLE WINDOW           /* frames outside a match before anything that can't be taken back: with 7 it fails */
#endif
#define RATE_FROM 30            /* the menus' rate is taken from this frame after a load on */
#define END_KEY 7               /* it ends when both of the players' keys are this */

long long test_net_now_us;      /* the clock, for GekkoNet too (test_net_clock.h) */

typedef struct {
    const char* name;
    int lat_us, jitter_us, loss;        /* one way; loss in 1000 */
    int delay, delay_out;               /* in a match, outside one */
    int slowest_us;                     /* a load takes up to this */
} CASE;

typedef struct {
    int frame, out, left;       /* the next frame; how many frames outside a match, from 1; how many yet */
    int age;                    /* a match's frames so far */
    uint64_t hash;
} GAME;

typedef struct {
    GekkoSession* s;
    int me, local, started, delay, window;
    GAME g;
    long long turn_at;
    uint64_t hash[FRAMES + 1];
    unsigned char in[FRAMES + 1][2];
    char ran_out[FRAMES + 1];   /* what the frame was run as: 0 a match's, 1 while it settles, 2 past that */
    int shown, loads, taken_back, matches, again, guesses, waits, dropped, desyncs;
    long long out_us, shown_us; /* the menus' time, once both are back from the load */
    int out_frames;
} SIDE;

typedef struct {
    long long due;
    int to, n;
    char* data;
} PACKET;

static SIDE side[2];
static PACKET wire[PACKETS];
static GekkoNetResult* got[PACKETS];
static int nwire, cur, failed;
static uint64_t rng;
static const CASE* now_case;

static void fail(const char* what, int who, int frame) {
    if (failed++ < 10) {
        printf("  FAILED: side %c, frame %d: %s\n", 'A' + who, frame, what);
    }
}

static uint64_t mix(uint64_t h, uint64_t v) {
    h = (h ^ v) * 0xBF58476D1CE4E5B9ull;
    return h ^ h >> 29;
}

static unsigned rnd(unsigned below) {
    rng ^= rng >> 12;
    rng ^= rng << 25;
    rng ^= rng >> 27;
    return below ? (unsigned)((rng * 0x2545F4914F6CDD1Dull >> 33) % below) : 0;
}

/* ---- the network ---- */

static void net_send(GekkoNetAddress* to, const char* data, int n) {
    PACKET* p = &wire[nwire];
    if ((int)rnd(1000) < now_case->loss) {
        return;
    }
    if (nwire == PACKETS) {
        fail("the network is full", cur, 0);
        return;
    }
    nwire++;
    p->due = test_net_now_us + now_case->lat_us + rnd((unsigned)now_case->jitter_us + 1);
    p->to = *(const char*)to->data - 'A';
    p->n = n;
    p->data = malloc((size_t)n);
    memcpy(p->data, data, (size_t)n);
}

static GekkoNetResult** net_receive(int* length) {
    int i, left = 0, k = 0;
    for (i = 0; i < nwire; i++) {
        if (wire[i].to == cur && wire[i].due <= test_net_now_us) {
            GekkoNetResult* r = malloc(sizeof *r);
            r->addr.data = malloc(1);
            *(char*)r->addr.data = (char)('A' + !cur);
            r->addr.size = 1;
            r->data = wire[i].data;
            r->data_len = (unsigned)wire[i].n;
            got[k++] = r;
        } else {
            wire[left++] = wire[i];
        }
    }
    nwire = left;
    *length = k;
    return got;
}

static GekkoNetAdapter adapter = { net_send, net_receive, free };

/* ---- the made-up game ---- */

/* a player's key: held for some frames, now and then END_KEY */
static unsigned char key_of(int who, int frame) {
    uint64_t h = mix(mix(0x9E3779B97F4A7C15ull + (uint64_t)who, (uint64_t)(frame / 6)), 5);
    return (unsigned char)(h >> 40 & 7);
}

static void game_frame(GAME* g, const unsigned char* in) {
    g->hash = mix(mix(g->hash, (uint64_t)g->frame), (uint64_t)in[0] << 8 | in[1]);
    g->frame++;
    if (g->out) {
        g->out++;
        if (--g->left == 0) {
            g->out = 0;
            g->age = 0;
        }
    } else if (++g->age > MATCH_LEAST && in[0] == END_KEY && in[1] == END_KEY) {
        g->out = 1;
        g->left = 60 + (int)(g->hash >> 50 & 127);
    }
}

/* ---- a side ---- */

static void events(SIDE* sd) {
    int n, i;
    GekkoSessionEvent** e = gekko_session_events(sd->s, &n);
    for (i = 0; i < n; i++) {
        sd->started |= e[i]->type == GekkoSessionStarted;
        sd->dropped += e[i]->type == GekkoPlayerDisconnected;
        sd->desyncs += e[i]->type == GekkoDesyncDetected;
    }
}

static void turn(SIDE* sd) {
    int n, i, shown = 0, was_out = sd->g.out != 0;
    unsigned char in = key_of(sd->me, sd->shown);
    GekkoGameEvent** ev;
    cur = sd->me;
    gekko_add_local_input(sd->s, sd->local, &in);
    ev = gekko_update_session(sd->s, &n);
    for (i = 0; i < n; i++) {
        GekkoGameEvent* e = ev[i];
        if (e->type == GekkoAdvanceEvent) {
            int f = e->data.adv.frame, again = e->data.adv.rolling_back;
            int part = sd->g.out == 0 ? 0 : sd->g.out <= SETTLE ? 1 : 2;
            if (f >= FRAMES) {
                continue;       /* the other side's last frames are still to come */
            }
            if (f != sd->g.frame) {
                fail("a frame out of turn", sd->me, f);
            }
            if (part == 2 && e->data.adv.predicted) {
                fail("played on a guess outside a match", sd->me, f);
            }
            if (sd->ran_out[f] == 2 && again) {
                fail("run again outside a match", sd->me, f);
            }
            sd->ran_out[f] = (char)part;
            memcpy(sd->in[f], e->data.adv.inputs, 2);
            sd->hash[f] = sd->g.hash;
            game_frame(&sd->g, e->data.adv.inputs);
            sd->again += again;
            if (!again) {
                shown = 1;
                sd->shown = f + 1;
                sd->guesses += e->data.adv.predicted;
                if (part == 2 && sd->ran_out[f - 1] == 1) {
                    /* a load, in this side's own time, without an answer to the other */
                    sd->loads++;
                    sd->turn_at = test_net_now_us + rnd((unsigned)now_case->slowest_us + 1);
                    shown = 2;
                } else if (part == 2 && sd->g.out > SETTLE + RATE_FROM) {
                    sd->out_us += test_net_now_us - sd->shown_us;
                    sd->out_frames++;
                }
                sd->shown_us = test_net_now_us;
            }
        } else if (e->type == GekkoSaveEvent) {
            memcpy(e->data.save.state, &sd->g, sizeof sd->g);
            *e->data.save.state_len = sizeof sd->g;
            *e->data.save.checksum = (unsigned)(sd->g.hash >> 32);
        } else if (e->type == GekkoLoadEvent) {
            memcpy(&sd->g, e->data.load.state, sizeof sd->g);
        }
    }
    events(sd);
    /* the window and the delay follow the game's state as it stands, guessed or not */
    if (was_out && !sd->g.out) {
        if (shown) {
            sd->matches++;
        } else {
            sd->taken_back++;
        }
    }
    if (sd->window != (sd->g.out ? 0 : WINDOW)) {
        sd->window = sd->g.out ? 0 : WINDOW;
        gekko_set_input_prediction_window(sd->s, (unsigned char)sd->window);
    }
    if (sd->delay != (sd->g.out ? now_case->delay_out : now_case->delay)) {
        sd->delay = sd->g.out ? now_case->delay_out : now_case->delay;
        gekko_set_local_delay(sd->s, sd->local, (unsigned char)sd->delay);
    }
    sd->waits += !shown && sd->started;
    if (shown < 2 || sd->turn_at < test_net_now_us + FRAME_US) {
        float a = shown ? gekko_frames_ahead(sd->s) : 0;
        a = a > 4 ? 4 : a < -4 ? -4 : a;
        sd->turn_at = test_net_now_us + (shown ? (long long)(FRAME_US * (1 + 0.025 * a)) : RETRY_US);
    }
}

static void run(const CASE* c) {
    static const char* names[2] = { "A", "B" };
    GekkoConfig cfg = { .num_players = 2, .max_input_prediction_window = WINDOW, .input_size = 1,
                        .state_size = sizeof(GAME), .desync_detection = true };
    int i, f, before = failed;
    memset(side, 0, sizeof side);
    now_case = c;
    nwire = 0;
    test_net_now_us = 1000000;
    for (i = 0; i < 2; i++) {
        SIDE* sd = &side[i];
        GekkoNetAddress other = { (void*)names[!i], 1 };
        int p;
        sd->me = i;
        sd->window = WINDOW;
        sd->delay = c->delay;
        sd->turn_at = test_net_now_us + i * 7000;
        gekko_create(&sd->s, GekkoGameSession);
        gekko_start(sd->s, &cfg);
        gekko_net_adapter_set(sd->s, &adapter);
        for (p = 0; p < 2; p++) {
            int h = gekko_add_actor(sd->s, p == i ? GekkoLocalPlayer : GekkoRemotePlayer, p == i ? NULL : &other);
            sd->local = p == i ? h : sd->local;
        }
        gekko_set_local_delay(sd->s, sd->local, (unsigned char)c->delay);
    }
    while (side[0].shown < FRAMES || side[1].shown < FRAMES) {
        SIDE* sd = &side[side[1].turn_at < side[0].turn_at];
        test_net_now_us = sd->turn_at > test_net_now_us ? sd->turn_at : test_net_now_us;
        turn(sd);
        if (side[0].dropped || side[1].dropped || test_net_now_us > 4LL * FRAMES * FRAME_US) {
            fail(side[0].dropped || side[1].dropped ? "a side was dropped" : "it doesn't go on", sd->me, sd->shown);
            break;
        }
    }
    /* the last frames may still be guesses */
    for (f = 0; f < FRAMES - 64 && failed == before; f++) {
        if (memcmp(side[0].in[f], side[1].in[f], 2) != 0 || side[0].hash[f] != side[1].hash[f] ||
            side[0].ran_out[f] != side[1].ran_out[f]) {
            fail("the sides differ", 0, f);
        }
    }
    printf("%s\n", c->name);
    for (i = 0; i < 2; i++) {
        SIDE* sd = &side[i];
        if (sd->desyncs) {
            fail("GekkoNet saw the sums differ", i, sd->shown);
        }
        if (sd->loads < 10 || (c->lat_us > c->delay * FRAME_US && sd->guesses < 100)) {
            fail("too little happened to show anything", i, sd->shown);
        }
        printf("  %c: %3d matches, %3d loads, %3d ends taken back; %5d frames on a guess, %5d run again; outside: %5.1f"
               " frames a second\n", 'A' + i, sd->matches, sd->loads, sd->taken_back, sd->guesses, sd->again,
               sd->out_us ? sd->out_frames * 1e6 / (double)sd->out_us : 0);
        gekko_destroy(&sd->s);
    }
    for (i = 0; i < nwire; i++) {
        free(wire[i].data);
    }
}

int main(int argc, char** argv) {
    static const CASE cases[] = {
        { "no latency", 0, 0, 0, 2, 2, 100000 },
        { "50 ms one way, delay 2 throughout", 50000, 0, 0, 2, 2, 1500000 },
        { "50 ms one way, delay 2, 4 outside", 50000, 0, 0, 2, 4, 1500000 },
        { "100 ms one way, delay 2, 7 outside", 100000, 0, 0, 2, 7, 1500000 },
        { "50 ms, 20 ms jitter, 5% loss, delay 2, 6 outside", 50000, 20000, 50, 2, 6, 1500000 },
        { "80 ms, 40 ms jitter, 20% loss, delay 1, 9 outside", 80000, 40000, 200, 1, 9, 3000000 },
        { "50 ms one way, delay 0, 4 outside", 50000, 0, 0, 0, 4, 1500000 },
    };
    unsigned i;
    rng = mix(argc > 1 ? strtoull(argv[1], NULL, 0) : 1, 77) | 1;
    for (i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        run(&cases[i]);
    }
    printf(failed ? "%d checks failed\n" : "all as it should be\n", failed);
    return failed != 0;
}
