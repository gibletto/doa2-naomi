/*
 * mister_net.c  The MiSTer front end's side of the netplay (port/net/net_play.c): its clock and its rate, how the other
 * side is found, and a session's begin, frames and end
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "config.h"
#include "lobby.h"
#include "mister_front.h"
#include "mister_joy.h"
#include "mister_net.h"
#include "naomi_host.h"
#include "net_code.h"
#include "net_opts.h"
#include "net_play.h"
#include "net_report.h"

static int pages;           /* a player's run: the pages are shown */

static double now(void) {
    return (double)mister_us() / 1000.0;
}

static void wait_ms(int ms) {
    usleep((useconds_t)ms * 1000u);
}

/* ---- finding the other side ---- */

/* a lobby's match: this side's code told, and the host's way opened to the joiner's. Their code comes only once, so it's
   kept: 1, or below 0 when the meeting failed */
static char their_code[24];
static int their_port, their_got;
static int again;           /* the lobby gave another way to connect: from the start */
static int starting;        /* in net_start */

static int meet(void) {
    int got = lobby_meet_tick(now(), net_code(), net_port(), their_code, &their_port);
    if (got > 0 && lobby_meet_host() && strcmp(their_code, "NONE") != 0) {
        net_open_way(their_code);
    }
    their_got = got != 0 ? got : their_got;
    if (lobby_meet_moved()) {
        again = 1;
        their_got = got < 0 ? got : 0;
    }
    return got;
}

static int begun_as = -1;   /* a WAY_*: how the session was; -1 by the command line */

static int way_now(void) {
    return begun_as >= 0 ? begun_as : net_hosting() ? WAY_HOST : WAY_CODE;
}

static int waiting(void) {
    int value;
    if (lobby_meeting() && ((meet() < 0 && lobby_meet_host()) || (again && starting))) {
        return 0;
    }
    if (pages) {
        mister_osd_state(OSD_CONNECTING, way_now());
        if (mister_osd_asked(&value) == ASK_LEAVE || !mister_pages_connecting(0)) {
            return 0;
        }
    }
    return !mister_input_quit() && !mister_stopping();
}

/* why it couldn't start, till the player has read it */
static void tell(const char* text) {
    if (pages) {
        lobby_meet_leave();
        lobby_meet_cut(0);      /* into the file before it's read */
        mister_pages_said(text);
    }
}

/* rate 0: this side's can be set, so both play at the slower side's and neither leaves frames out for it */
static NET_FRONT front = { .now_ms = now, .sleep_ms = wait_ms, .waiting = waiting, .tell = tell, .set_rate = mister_rate_hold };

/* one try: 1 it runs, 0 it's given up, -1 another way is to be tried */
static int try_connect(void) {
    int ok;
    their_got = again = 0;
    if (lobby_meeting()) {
        const char *relay, *ticket;
        int way;
        while ((way = lobby_meet_way(&relay, &ticket)) == 0) {
            if (!waiting()) {
                return 0;
            }
            wait_ms(5);
        }
        again = 0;
        if (way < 0 || (way == 2 && !net_lane(relay, ticket))) {
            tell(lobby_note());
            return 0;
        }
    }
    if (lobby_meeting() && !lobby_meet_host()) {
        /* the joiner has nothing to join till the host's code comes; a host with none can still be found on this network */
        char to[32], *args[4] = { "", "--join", to, NULL };
        int n = 3;
        while (their_got == 0) {
            if (!waiting()) {
                return 0;
            }
            if (again) {
                return -1;
            }
            wait_ms(5);
        }
        if (their_got < 0) {
            tell(lobby_note());
            return 0;
        }
        if (strcmp(their_code, "NONE") == 0) {
            snprintf(to, sizeof to, "lan:%d", their_port);
        } else {
            snprintf(to, sizeof to, "%s/%d", their_code, their_port);
        }
        net_args(&n, args);
    }
    starting = 1;
    ok = net_start(&front);
    starting = 0;
    if (ok) {
        return 1;
    }
    if (again || (net_way_lost() && lobby_meet_fall())) {
        return -1;
    }
    if (net_way_lost()) {
        tell("Netplay: the relay didn't answer.");
    }
    return 0;
}

/* DOA2_NET="--host PORT", "--join CODE" or "--join IP:PORT" (env.txt's, or a test's), as the command line has them */
void mister_net_args(int* argc, char*** argv) {
    static char line[128], *args[16];
    const char* e = getenv("DOA2_NET");
    int n;
    char* w;
    if (e != NULL && strlen(e) < sizeof line && *argc < 12) {
        for (n = 0; n < *argc; n++) {
            args[n] = (*argv)[n];
        }
        strcpy(line, e);
        for (w = strtok(line, " "); w != NULL && n < 15; w = strtok(NULL, " ")) {
            args[n++] = w;
        }
        args[n] = NULL;
        *argc = n, *argv = args;
    }
    net_args(argc, *argv);
}

int mister_net_connect(void) {
    int r;
    pages = !mister_test_run();
    if (pages) {
        mister_pages_connecting(1);
    }
    while ((r = try_connect()) < 0) {
        char* host[] = { "", "--host", NULL };
        int two = 2;
        net_close();
        if (lobby_meet_host()) {
            net_args(&two, host);       /* the joiner's place is set in try_connect */
        }
    }
    if (r && !lobby_meeting()) {
        lobby_close();
    }
    return r;
}

void mister_net_settings(void) {
    int country = 1;
    char n[8];
    net_settings(&host_freeplay, &country);
    snprintf(n, sizeof n, "%d", country);
    setenv("DOA2_COUNTRY", n, 1);       /* nl_am.c's */
    host_skip_startup = 1;
}

/* Two clocks are never quite the same. The side whose frames can take any time (a PC) follows from a quarter of a frame
   apart; this one, whose frames are the screen's refreshes, holds one only when it is further ahead than that takes up. */
static double debt;
static unsigned held, waits;

int mister_net_frame(HOST_INPUT* in, int test_run) {
    static int waited;
    uint64_t from;
    if (!waited) {
        double step = net_slow();
        debt = step != 0 ? debt + step : 0;
    }
    waited = 0;
    if (debt >= 1) {
        uint64_t until = mister_us() + (uint64_t)(1e6 / mister_rate()) - 3000;
        debt -= 1;
        held++;
        if (!test_run) {
            net_keep_presses(in);
        }
        while (mister_us() < until) {
            net_poll();
            usleep(500);
        }
        mister_hold();
        net_poll();
        return 0;
    }
    if (net_frame(in, test_run)) {
        return 1;
    }
    waited = 1;
    waits++;
    from = mister_us();
    net_poll();
    usleep(500);
    if (net_wait_free()) {
        mister_not_late(mister_us() - from);    /* ahead of the other side, it would only wait again */
    }
    return 0;
}

void mister_net_end(void) {
    if (net_play()) {
        host_detail("netplay: %u frames held to let the other side come up, %u looks for its input", held, waits);
        host_log("netplay: over: %s", net_over() ? net_over_text() : "left");
    }
    net_report();
    net_close();
    mister_rate_hold(0);
    debt = 0, held = waits = 0;
}

/* ---- sessions a page asks for, while the program runs ---- */

static int asked;
static char ask_flag[8], ask_value[64];

void mister_net_ask(const char* flag, const char* value) {
    asked = 1;
    snprintf(ask_flag, sizeof ask_flag, "%s", flag);
    snprintf(ask_value, sizeof ask_value, "%s", value);
}

static int lost(const char* error) {
    if (error != NULL) {
        host_log("%s", error);
        mister_note(error);
        return -1;
    }
    return 1;
}

/* over, left or not begun: the game alone again, with the lobby over it when the match was the lobby's */
static int session_end(void) {
    char left[40] = "", why[320] = "";
    int lobby = lobby_meeting(), r;
    lobby_meet_cut(0);      /* why, into the file before the goodbye, which takes a moment */
    if (lobby && net_over() && strncmp(net_over_text(), NET_LEFT, strlen(NET_LEFT)) == 0) {
        snprintf(left, sizeof left, "%s left the match", lobby_meet_name());
    } else if (net_over()) {
        snprintf(why, sizeof why, "%s", net_over_text());
    }
    mister_net_end();       /* let go first, or the other side waits till this one has read it */
    if (why[0] != 0) {
        host_quiet_end();
        mister_pages_said(why);
    }
    lobby_meet_end();
    if (!lobby) {
        lobby_close();
    }
    mister_input_stay();
    mister_stats_draw();
    r = lost(mister_game_again());
    if (lobby) {
        mister_pages_open();
        lobby_say(left);
    }
    return r;
}

static int session_begin(void) {
    char *args[] = { "", ask_flag, ask_value, NULL }, *host[] = { "", "--host", NULL, NULL }, *lan[] = { "", "--join", "lan", NULL };
    int n = 3, two = 2;
    mister_pages_close();
    begun_as = ask_flag[0] == 0                 ? WAY_LOBBY
               : strcmp(ask_flag, "--host") == 0 ? WAY_HOST
               : strcmp(ask_value, "lan") == 0   ? WAY_LAN
                                                 : WAY_CODE;
    if (ask_flag[0] != 0) {
        lobby_close();
        net_args(&n, args);
    } else if (lobby_meet_host()) {
        net_args(&two, host);
    } else {
        net_args(&n, lan);      /* the joiner's place is set in try_connect */
    }
    return mister_net_connect() ? lost(mister_game_again()) : session_end();
}

/* what the OSD's page asks for; 1: out of the session */
static int osd_turn(void) {
    int value, what = mister_osd_asked(&value);
    uint32_t ip;
    uint16_t port;
    if (what == ASK_STATS) {
        net_opt_stats_turn(value);
    }
    if (net_play()) {
        return what == ASK_LEAVE;
    }
    switch (what) {
    case ASK_LOBBY:
        if (!mister_pages_on()) {
            mister_pages_open();
        }
        break;
    case ASK_HOST:
        mister_net_ask("--host", config_get("net_port") != NULL ? config_get("net_port") : "7000");
        break;
    case ASK_LAN:
        mister_net_ask("--join", "lan");
        break;
    case ASK_CODE:
        if (code_read(mister_osd_code(), &ip, &port, NULL)) {
            mister_net_ask("--join", mister_osd_code());
        } else {
            mister_pages_said("NOT A CODE");
        }
        break;
    case ASK_MODE:
        net_opt_mode_turn();
        break;
    case ASK_DELAY:
        net_opt_delay_turn(value);
        break;
    }
    return 0;
}

int mister_net_turn(void) {
    int leave = osd_turn();
    mister_osd_state(net_play() ? OSD_PLAYING : OSD_ALONE, way_now());
    if (net_play()) {
        if (lobby_state() == LOBBY_MATCHED) {
            lobby_tick(now());          /* what the others do, for the lobby afterwards */
        }
        mister_stats_draw();
        /* Start and Coin held: out of the match, not of the game */
        return leave || net_over() || (mister_input_quit() && !mister_stopping()) ? session_end() : 0;
    }
    if (lobby_state() != LOBBY_OFF) {
        lobby_tick(now());
        if (lobby_asked() != NULL && !mister_pages_on()) {
            mister_pages_open();
        }
        if (lobby_state() == LOBBY_MATCHED) {
            mister_net_ask("", "");
        }
    }
    if (asked) {
        asked = 0;
        return session_begin();
    }
    if (mister_pages_on()) {
        if (!mister_pages_turn()) {
            mister_pages_close();
        }
        return 1;
    }
    return 0;
}
