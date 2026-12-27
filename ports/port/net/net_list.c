/*
 * net_list.c  A match recorded on one machine (hunt.c's DOA2_HUNT_LIST), played again by the two sides of a session, for tests.
 * Each gives its own player's input alone. What each frame leaves, once nothing goes back over it, must have the record's sum
 * (host_game_sum: both fighters and the random numbers' seed), and so be the match that was played there. The frames before the
 * match's state is in aren't compared: a session has a clock of its own, which seeds other numbers.
 *
 *   DOA2_NET_LIST_SWAP=1  the host plays player 2, on both sides
 *   DOA2_NET_LIST=FILE   the record. Each side's delay is its own, a number or auto (DOA2_NET_DELAY)
 *
 * Its lines, FRAME being naomi_frames() after it:
 *   in FRAME KEYS1 KEYS2 COIN BLANKS     BLANKS: W[,N...] as hunt.c's hold has them; -: the port's own; =: as the frame before
 *   load FRAME FILE                      a file's blocks written into the game's memory before it
 *   files FRAME ON                       the game's loader alone, or the others again
 *   sum FRAME SUM                        what it leaves
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hunt.h"
#include "naomi_host.h"
#include "net_list.h"

typedef struct {
    uint32_t keys[2];
    int coin, has_sum;
    char* blanks;
    uint32_t sum, mine;
    int played;
} ROW;

typedef struct {
    unsigned frame;
    char* file;         /* or NULL: files on or off */
    int on;
} ACT;

static ROW* row;
static ACT act[16];
static int nacts, on = -1;
static unsigned rows, last_act, wrong_input;

static ROW* at(unsigned frame) {
    if (frame >= rows) {
        unsigned n = frame * 2 + 4096;
        ROW* q = realloc(row, n * sizeof *row);
        if (q == NULL) {
            host_log("list: no memory");
            exit(2);
        }
        memset(q + rows, 0, (n - rows) * sizeof *row);
        row = q, rows = n;
    }
    return &row[frame];
}

static void read_list(const char* path) {
    FILE* f = fopen(path, "r");
    char line[256], text[128];
    unsigned frame, a, b;
    int c;
    if (f == NULL) {
        host_log("list: no file %s", path);
        exit(2);
    }
    while (fgets(line, sizeof line, f) != NULL) {
        if (sscanf(line, "in %u %x %x %d %127s", &frame, &a, &b, &c, text) == 5) {
            ROW* r = at(frame);
            r->keys[0] = a, r->keys[1] = b, r->coin = c;
            r->blanks = strcmp(text, "-") != 0 ? strdup(text) : NULL;
        } else if (sscanf(line, "sum %u %x", &frame, &a) == 2) {
            at(frame)->sum = a, at(frame)->has_sum = 1;
        } else if (nacts < 16 && sscanf(line, "load %u %127s", &frame, text) == 2) {
            act[nacts].frame = frame, act[nacts++].file = strdup(text);
            last_act = frame;
        } else if (nacts < 16 && sscanf(line, "files %u %d", &frame, &c) == 2) {
            act[nacts].frame = frame, act[nacts++].on = c;
            last_act = frame;
        } else {
            host_log("list: bad line: %s", line);
            exit(2);
        }
    }
    fclose(f);
}

int net_list_on(void) {
    if (on < 0) {
        on = getenv("DOA2_NET_LIST") != NULL;
        if (on) {
            read_list(getenv("DOA2_NET_LIST"));
        }
    }
    return on;
}

int net_list_swap(void) {
    static int swap = -1;
    if (swap < 0) {
        swap = net_list_on() && getenv("DOA2_NET_LIST_SWAP") != NULL;
    }
    return swap;
}

int net_list_waits(void) {
    return naomi_frames() < last_act;
}

uint32_t net_list_own(int side, int more, int* coin) {
    const ROW* r = at(naomi_frames() + 1 + (unsigned)more);
    *coin = side == 0 && r->coin;
    return r->keys[side];
}

void net_list_before(HOST_INPUT* in, int sure) {
    unsigned f = naomi_frames() + 1;
    const ROW* r = at(f);
    int i;
    for (i = 0; i < nacts; i++) {
        if (act[i].frame == f) {
            if (act[i].file != NULL) {
                hunt_load_blocks(act[i].file);
            } else {
                hunt_files(act[i].on);
            }
        }
    }
    if (r->blanks == NULL || r->blanks[0] != '=') {
        naomi_blanks_end();
    }
    if (r->blanks != NULL && r->blanks[0] != '=') {
        hunt_blanks(r->blanks);
    }
    if (sure && (in->player[0] != r->keys[0] || in->player[1] != r->keys[1] || in->coin != r->coin) && wrong_input++ < 8) {
        host_log("list: frame %u's input is %X %X %d, not %X %X %d", f, (unsigned)in->player[0], (unsigned)in->player[1], in->coin,
                 (unsigned)r->keys[0], (unsigned)r->keys[1], r->coin);
    }
}

void net_list_after(void) {
    ROW* r = at(naomi_frames());
    r->mine = host_game_sum();
    r->played++;
}

void net_list_report(void) {
    unsigned f, end = 0, n = 0, bad = 0, first = 0, again = 0, most = 0, missing = 0;
    if (on != 1) {
        return;
    }
    for (f = last_act; f < rows; f++) {
        const ROW* r = &row[f];
        if (!r->has_sum) {
            continue;
        }
        end = f;
        if (!r->played) {
            missing++;
            continue;
        }
        n++;
        again += (unsigned)r->played - 1;
        most = (unsigned)r->played > most ? (unsigned)r->played : most;
        if (r->mine != r->sum && bad++ == 0) {
            first = f;
        }
    }
    host_log("list: frames %u to %u: %u as recorded, %u not (the first %u), %u never played, %u with another input; %u played again, one %u times at most",
             last_act, end, n - bad, bad, first, missing, wrong_input, again, most == 0 ? 0 : most - 1);
}
