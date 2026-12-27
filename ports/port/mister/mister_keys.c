/*
 * mister_keys.c  A script for the pages (mister_pages.c) and what the OSD asks for: DOA2_KEYS=2.5s:lobby,3s:down,3.2s:b1,4s:shot
 * asks, or presses a button of player 1's, at so many seconds of the run; shot saves the page as page_N.bmp in DOA2_OUT
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mister_front.h"
#include "mister_joy.h"
#include "mister_net.h"

enum { HELD_US = 70000 };

static const struct {
    const char* name;
    uint32_t bit;
} names[] = { { "up", JVS_UP }, { "down", JVS_DOWN }, { "left", JVS_LEFT }, { "right", JVS_RIGHT }, { "b1", JVS_B1 },
              { "b2", JVS_B2 }, { "b3", JVS_B3 }, { "start", JVS_START } };
static const char* const asks[] = { "", "lobby", "host", "lan", "join", "cancel", "mode", "delay", "stats" };      /* ASK_* */
static int pause_due, shot_due, leave_due, ask_due;
static char code[24];

int mister_keys_on(void) {
    return getenv("DOA2_KEYS") != NULL;
}

static int taken(int* due) {
    int was = *due;
    *due = 0;
    return was;
}

int mister_keys_pause(void) {
    return taken(&pause_due);
}

int mister_keys_shot(void) {
    return taken(&shot_due);
}

int mister_keys_leave(void) {
    return taken(&leave_due);
}

int mister_keys_asked(int* value) {
    *value = 1;
    return taken(&ask_due);
}

const char* mister_keys_code(void) {
    return code;
}

void mister_keys_read(HOST_INPUT* in) {
    static const char* next;
    static uint64_t began, since;
    static uint32_t held;
    double s;
    int n = 0;
    size_t i;
    if (!mister_keys_on()) {
        return;
    }
    if (began == 0) {
        began = mister_us();
        next = getenv("DOA2_KEYS");
    }
    if (held != 0 && mister_us() - since > HELD_US) {
        held = 0;
    } else if (held == 0 && sscanf(next, "%lfs:%n", &s, &n) == 1 && n != 0 && (double)(mister_us() - began) >= s * 1e6) {
        char word[40];
        size_t len = strcspn(next + n, ",");
        snprintf(word, sizeof word, "%.*s", (int)len, next + n);
        next += (size_t)n + len + (next[(size_t)n + len] == ',');
        pause_due |= strcmp(word, "pause") == 0;
        shot_due |= strcmp(word, "shot") == 0;
        leave_due |= strcmp(word, "leave") == 0;
        if (strncmp(word, "join=", 5) == 0) {
            snprintf(code, sizeof code, "%.23s", word + 5);
            word[4] = 0;
        }
        for (i = 1; i < sizeof asks / sizeof asks[0]; i++) {
            ask_due = strcmp(word, asks[i]) == 0 ? (int)i : ask_due;
        }
        for (i = 0; i < sizeof names / sizeof names[0]; i++) {
            if (strcmp(word, names[i].name) == 0) {
                held = names[i].bit, since = mister_us();
            }
        }
    }
    in->player[0] |= held;
}
