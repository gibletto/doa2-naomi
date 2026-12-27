/*
 * script.c  A run that repeats: its controls from a file, the frames whose pictures are kept, and each frame's sums
 *
 * DOA2_FRAMES=n      stop after n frames
 * DOA2_INPUT=file    the controls: lines of FRAME COUNT NAMES (coin, test, p1.start, p2.up, p1.b1...)
 * DOA2_SHOTS=list    frames to save in DOA2_OUT: 600,700-800/10
 * DOA2_SUMS=file     a line a frame: its picture's CRC (0 when none was drawn), and the players' and random seed's
 * DOA2_STATE=file    what the second is of, as it is
 * DOA2_SKIP=n        n frames not drawn after each that is (a test: the fight must be the same)
 */

#include <stdlib.h>
#include <string.h>

#include "naomi_host.h"
#include "rd.h"
#include "script.h"

static FILE *sums, *state;
static uint32_t picture_sum;

/* ---- the scripted controls ---- */

typedef struct {
    unsigned at, count;
    HOST_INPUT in;
} STEP;

static STEP* steps;
static int step_count;

static void word(HOST_INPUT* in, const char* w) {
    static const struct { const char* name; uint32_t bit; } names[] = {
        { "start", JVS_START }, { "service", JVS_SERVICE }, { "up", JVS_UP }, { "down", JVS_DOWN },
        { "left", JVS_LEFT }, { "right", JVS_RIGHT }, { "b1", JVS_B1 }, { "b2", JVS_B2 }, { "b3", JVS_B3 },
    };
    unsigned i;
    if (strcmp(w, "coin") == 0) {
        in->coin = 1;
    } else if (strcmp(w, "test") == 0) {
        in->test = 1;
    } else if ((w[0] == 'p') && (w[1] == '1' || w[1] == '2') && w[2] == '.') {
        for (i = 0; i < sizeof names / sizeof names[0]; i++) {
            if (strcmp(w + 3, names[i].name) == 0) {
                in->player[w[1] - '1'] |= names[i].bit;
                return;
            }
        }
        host_log("input: %s?", w);
    } else {
        host_log("input: %s?", w);
    }
}

void script_open(const char* name) {
    char line[256];
    FILE* f = fopen(name, "r");
    if (f == NULL) {
        host_log("no file %s", name);
        exit(2);
    }
    while (fgets(line, sizeof line, f) != NULL) {
        char* w = strtok(line, " \t\r\n");
        STEP s = { 0 };
        if (w == NULL || w[0] == '#') {
            continue;
        }
        s.at = (unsigned)strtoul(w, NULL, 10);
        w = strtok(NULL, " \t\r\n");
        s.count = w != NULL ? (unsigned)strtoul(w, NULL, 10) : 0;
        while ((w = strtok(NULL, " \t\r\n")) != NULL && w[0] != '#') {
            word(&s.in, w);
        }
        steps = realloc(steps, (size_t)(step_count + 1) * sizeof *steps);
        steps[step_count++] = s;
    }
    fclose(f);
}

void script_read(unsigned frame, HOST_INPUT* in) {
    int i;
    for (i = 0; i < step_count; i++) {
        const STEP* s = &steps[i];
        if (frame >= s->at && frame - s->at < s->count) {
            in->player[0] |= s->in.player[0];
            in->player[1] |= s->in.player[1];
            in->coin |= s->in.coin && frame == s->at;
            in->test |= s->in.test;
        }
    }
}

/* ---- the pictures and the sums ---- */

int shot_wanted(unsigned frame) {
    const char* p = getenv("DOA2_SHOTS");
    while (p != NULL && *p != '\0') {
        char* e;
        unsigned lo = (unsigned)strtoul(p, &e, 10), hi = lo, step = 1;
        if (*e == '-') {
            hi = (unsigned)strtoul(e + 1, &e, 10);
        }
        if (*e == '/') {
            step = (unsigned)strtoul(e + 1, &e, 10);
        }
        if (frame >= lo && frame <= hi && (frame - lo) % (step != 0 ? step : 1) == 0) {
            return 1;
        }
        p = *e == ',' ? e + 1 : NULL;
    }
    return 0;
}

void sums_open(void) {
    if (getenv("DOA2_SUMS") != NULL) {
        sums = fopen(getenv("DOA2_SUMS"), "wb");
    }
    if (getenv("DOA2_STATE") != NULL) {
        state = fopen(getenv("DOA2_STATE"), "wb");
    }
}

int sums_on(void) {
    return sums != NULL;
}

void sums_picture(const uint32_t* argb, size_t size) {
    picture_sum = ~host_crc32(0xFFFFFFFFu, (const uint8_t*)argb, size);
}

void sums_frame(void) {
    if (sums != NULL) {
        fprintf(sums, "%u %08X %08X\n", naomi_frames(), (unsigned)picture_sum, (unsigned)host_game_sum());
        picture_sum = 0;
    }
    if (state != NULL) {
        fprintf(state, "%u ", naomi_frames());
        host_game_state(state);
    }
}

void sums_close(void) {
    if (sums != NULL) {
        fclose(sums);
    }
    if (state != NULL) {
        fclose(state);
    }
}

/* DOA2_SKIP=n: n frames not drawn after each that is (rd_discard for the next one). 0 when it isn't set */
int skip_forced(void) {
    static int n = -1, in_row;
    if (n < 0) {
        n = getenv("DOA2_SKIP") != NULL ? atoi(getenv("DOA2_SKIP")) : 0;
    }
    if (n > 0) {
        rd_discard = in_row < n;
        in_row = rd_discard ? in_row + 1 : 0;
    }
    return n > 0;
}
