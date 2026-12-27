/*
 * net_stats.c  A match's names, ping, frames rolled back and input delay, as text and drawn (net_stats.h)
 */

#include <stdio.h>
#include <string.h>

#include "lobby.h"
#include "net_game.h"
#include "net_opts.h"
#include "net_play.h"
#include "net_stats.h"
#include "../sdl/menu_font.h"

typedef struct {
    char name[2][13], ping[16], tail[2][32];
    int ms;
} STATS;

static STATS shown;

int net_stats_shown(void) {
    return net_play() && net_opt_stats() != STATS_NONE;
}

int net_stats_y(void) {
    return (net_bars_top() - STATS_TALL) / 2 - 1;
}

int net_stats_read(void) {
    STATS s;
    int pl, changed;
    memset(&s, 0, sizeof s);
    s.ms = net_ping();
    if (s.ms >= 0 && net_opt_stats() >= STATS_PING) {
        snprintf(s.ping, sizeof s.ping, "%3dMS", s.ms > 999 ? 999 : s.ms);
    }
    for (pl = 0; pl < 2; pl++) {
        int delay, back, own = pl == (net_hosting() ? 0 : 1);
        net_side(pl, &delay, &back);
        snprintf(s.name[pl], sizeof s.name[pl], "%.12s", !lobby_meeting() ? (pl == 0 ? "P1" : "P2")
                                                         : own            ? lobby_name()
                                                                          : lobby_meet_name());
        if (delay < 0 || net_opt_stats() < STATS_ALL) {
            continue;
        }
        if (net_lockstep()) {
            snprintf(s.tail[pl], sizeof s.tail[pl], "D%d", delay > 99 ? 99 : delay);
        } else {
            snprintf(s.tail[pl], sizeof s.tail[pl], "R%d D%d", back > 9 ? 9 : back, delay > 99 ? 99 : delay);
        }
    }
    changed = memcmp(&s, &shown, sizeof s) != 0;
    shown = s;
    return changed;
}

/* x and y in the picture's pixels, each k of px's */
static void part(uint32_t* px, int k, int x, int y, const char* s, uint32_t color) {
    int i, n;
    for (n = 0; n < 2; n++) {       /* the outline, then the letters */
        for (i = n == 0 ? 0 : 4; i < (n == 0 ? 9 : 5); i++) {
            menu_text(px, STATS_W * k, STATS_H * k, (x + (n == 0 ? i % 3 - 1 : 0)) * k,
                      (y + (n == 0 ? i / 3 - 1 : 0)) * k, s, n == 0 ? 0xFF000000u : color, k);
        }
    }
}

void net_stats_paint(uint32_t* px, int k) {
    int pl;
    memset(px, 0, (size_t)(STATS_W * STATS_H * k * k) * sizeof *px);
    for (pl = 0; pl < 2; pl++) {
        const char* const text[3] = { shown.ping, shown.tail[pl], shown.name[pl] };
        int i;
        for (i = 0; i < 3; i++) {
            int in = i < 2 ? 0 : (STATS_COLS + 1) * 6;      /* how far in from the bar's end */
            int width = (int)strlen(text[i]) * 6 - 1;
            part(px, k, pl == 0 ? in + 1 : STATS_W - 1 - in - width, i == 1 ? 10 : 1, text[i],
                 i == 0 ? net_ping_color(shown.ms) : 0xFFFFFFFFu);
        }
    }
}
