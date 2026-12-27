/*
 * mister_pages.c  The MiSTer's own pages, worked with the pads: the online lobby (port/sdl/lobby_view.c), the ones while a
 * session is found or once it has ended, and the figures over a match. They stand in the game's place, at its 640 by 480, in
 * letters a 15 kHz screen can show. Netplay's choices are on the wrapper's OSD (mister_osd.c)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "code_field.h"
#include "lobby.h"
#include "lobby_view.h"
#include "menu_font.h"
#include "menu_look.h"
#include "menu_words.h"
#include "mister_front.h"
#include "mister_net.h"
#include "net_play.h"
#include "net_stats.h"
#include "page_look.h"
#include "rd.h"

enum { W = RD_WIDTH, H = RD_HEIGHT, SCALE = 2, CW = 6 * SCALE, LEFT = 32, STEP = 22, REPEAT_FROM_MS = 350, REPEAT_MS = 90,
       LOBBY_FRAMES = 10 };

static uint32_t page[W * H];

static double ms(void) {
    return (double)mister_us() / 1000.0;
}

static void show(void) {
    if (mister_keys_shot()) {
        mister_page_kept(page);
    }
    mister_gl_page(page);
}

/* no new picture: the last one stands */
static void rest(void) {
    if (mister_keys_shot()) {
        mister_page_kept(page);
    }
    usleep(16000);
}

/* ---- the pads as presses: what went down since the last call, a held direction again and again ---- */

static uint32_t last = ~0u;     /* the first call only notes what is held: a button from the game answers nothing */
static double again_at;

static uint32_t presses(int again) {
    const uint32_t ways = JVS_UP | JVS_DOWN | JVS_LEFT | JVS_RIGHT;
    HOST_INPUT in = { 0 };
    uint32_t held, down;
    mister_input_read(&in);
    held = in.player[0] | in.player[1];
    down = held & ~last;
    if (down & ways) {
        again_at = ms() + REPEAT_FROM_MS;
    } else if (again && (held & ways) != 0 && ms() >= again_at) {
        down |= held & ways;
        again_at = ms() + REPEAT_MS;
    }
    last = held;
    return down;
}

#define OK_BUTTONS (JVS_B1 | JVS_START)

/* ---- drawing ---- */

static void middle(int y, const char* s, uint32_t color) {
    look_middle(page, W, H, y, tr(s), color, SCALE);
}

static void foot(int up, const char* s) {
    look_hint(page, W, H, LEFT, H - 36 - up * 24, s, SCALE);
}

/* s, broken between words to the box's width; the y below it. shown 0: only measured */
static int wrapped(int y, const char* s, uint32_t color, int shown) {
    char buf[200];
    s = tr_said(s);
    while (*s != 0) {
        int n = menu_fit(s, W - 160, SCALE);
        snprintf(buf, sizeof buf, "%.*s", n, s);
        if (shown) {
            look_middle(page, W, H, y, buf, color, SCALE);
        }
        y += STEP;
        for (s += n; *s == ' '; s++) {
        }
    }
    return y;
}

static void begin(const char* title) {
    page_ground(page);
    page_title(page, LEFT, 24, tr(title), 3);
}

enum { BOX_X = 60, BOX_TOP = 120, BOX_END = 366 };

static void box(void) {
    begin("NETPLAY");
    look_panel(page, W, H, BOX_X, BOX_TOP, W - BOX_X, BOX_END, NULL);
}

/* ---- the lobby ---- */

static int on, due;
static FIELD_TEXT theirs;

void mister_pages_open(void) {
    on = 1, due = 0, last = ~0u;
    lobby_view_open();
}

void mister_pages_close(void) {
    on = 0;
}

int mister_pages_on(void) {
    return on;
}

static void field_press(FIELD_TEXT* f, uint32_t p) {
    if (p & (JVS_UP | JVS_DOWN)) {
        field_turn(f, p & JVS_UP ? 1 : -1);
    } else if (p & (JVS_LEFT | JVS_RIGHT)) {
        f->cursor = (f->cursor + (p & JVS_LEFT ? 17 : 1)) % 18;
    }
}

static int lobby_press(uint32_t p) {
    if (lobby_view_moves()) {
        lobby_view_move(p);
        return 1;
    }
    if (p & JVS_B3) {
        words_turn();
        return 1;
    }
    return lobby_view_act((p & JVS_UP) != 0, (p & JVS_DOWN) != 0, (p & JVS_LEFT) != 0, (p & JVS_RIGHT) != 0, (p & OK_BUTTONS) != 0,
                          (p & JVS_B2) != 0);
}

int mister_pages_turn(void) {
    uint32_t p = presses(!lobby_view_moves());
    if (p != 0 && !lobby_press(p)) {
        return 0;               /* hosting goes on over the game */
    }
    /* at once for a button, a few times a second for the list */
    if (p != 0 || --due < 0) {
        due = LOBBY_FRAMES - 1;
        lobby_view_draw(page, W, H, ms());
        show();
    } else {
        rest();
    }
    return 1;
}

/* ---- while a session is found ---- */

static const char* way_note = "";

static void connecting_draw(int slow) {
    box();
    if (lobby_meeting()) {
        middle(144, "PLAYING", LOOK_WORD);
        look_middle(page, W, H, 168, lobby_meet_name(), LOOK_PICK, 4);
        middle(214, "CONNECTING...", LOOK_VALUE);
        if (slow) {
            int y = wrapped(248, lobby_meet_direct() ? "STILL TRYING. SOME ROUTERS BLOCK DIRECT PLAY."
                                                     : "STILL TRYING. SOME ROUTERS BLOCK THIS.", LOOK_WORD, 1);
            if (lobby_meet_direct()) {
                wrapped(y, "THE RELAY CAN HELP: CANCEL, THEN PLAY BY RELAY.", LOOK_VALUE, 1);
            }
        }
    } else if (net_hosting()) {
        char here[32];
        int asked = net_code_asked();
        middle(138, net_doing(), LOOK_VALUE);
        middle(170, "YOUR CODE", LOOK_WORD);
        if (net_code()[0] != 0) {
            look_middle(page, W, H, 188, net_code(), LOOK_PICK, 3);
        } else {
            middle(192, asked > 0 ? "GETTING IT..." : asked < 0 ? "NONE: ITS SERVER DIDN'T ANSWER" : "NONE (NET_STUN IS OFF)", LOOK_LABEL);
        }
        if (net_here(here, sizeof here)) {
            middle(224, "ON YOUR OWN NETWORK", LOOK_WORD);
            look_middle(page, W, H, 244, here, LOOK_PICK, SCALE);
        }
        middle(278, "THEIR CODE, IF THEY CAN'T JOIN", LOOK_WORD);
        if (theirs.text[0] != 0) {
            field_draw(page, W, H, &theirs, (W - 20 * CW) / 2, 300, LOOK_PICK, 0);
        }
    } else {
        middle(170, net_doing(), LOOK_VALUE);
        if (net_code()[0] != 0) {
            middle(224, "YOUR CODE, IF THE HOST ASKS", LOOK_WORD);
            look_middle(page, W, H, 244, net_code(), LOOK_PICK, 3);
        }
    }
    if (way_note[0] != 0) {
        middle(334, way_note, LOOK_VALUE);
    }
    if (net_other_version()) {
        middle(382, "BOTH NEED THE SAME RELEASE.", LOOK_WARN);
    }
    if (theirs.editing) {
        foot(1, "UP/DOWN LETTER   LEFT/RIGHT MOVE");
        foot(0, "BUTTON-1 ENTER   BUTTON-2 DONE");
    } else {
        foot(0, net_hosting() && !lobby_meeting() ? "BUTTON-1 THEIR CODE   BUTTON-2 CANCEL" : "BUTTON-2 CANCEL");
    }
}

/* drawn only when something changed: a picture shown waits for the screen, which the ping would count */
int mister_pages_connecting(int fresh) {
    static double from, looked;
    static int was;
    uint32_t p;
    int now;
    if (fresh) {
        from = ms(), was = -1, last = ~0u, looked = 0;
        theirs.text[0] = 0, theirs.editing = 0, way_note = "";
    }
    if (ms() - looked < 16) {
        return 1;               /* the pads once a frame; this is called each few ms */
    }
    looked = ms();
    p = presses(1);
    if (lobby_meet_asks()) {
        if (p != 0 && !lobby_view_ask_act((p & (JVS_UP | JVS_DOWN)) != 0, (p & OK_BUTTONS) != 0, (p & JVS_B2) != 0)) {
            return 0;
        }
        if (p != 0 || was != 64 + lobby_meet_asks()) {
            was = 64 + lobby_meet_asks();
            lobby_view_ask_draw(page, W, H);
            show();
        }
        return 1;
    }
    if (theirs.editing && p != 0) {
        field_press(&theirs, p);
        if (p & OK_BUTTONS) {
            way_note = net_open_way(theirs.text) ? "LETTING THEM IN" : "NOT A CODE";
        }
        theirs.editing = !(p & (OK_BUTTONS | JVS_B2));
    } else if (p & JVS_B2) {
        return 0;
    } else if ((p & OK_BUTTONS) && net_hosting() && !lobby_meeting()) {
        field_edit(&theirs);
        way_note = "";
    }
    now = (lobby_meeting() && lobby_meet_slow(ms() - from)) | (net_code()[0] != 0) << 1 | (net_code_asked() + 1) << 2 |
          net_other_version() << 4;
    if (p != 0 || now != was) {
        was = now;
        connecting_draw(now & 1);
        show();
    } else if (mister_keys_shot()) {
        mister_page_kept(page);
    }
    return 1;
}

void mister_pages_said(const char* s) {
    s += strncmp(s, "Netplay: ", 9) == 0 ? 9 : 0;
    box();
    wrapped((BOX_TOP + BOX_END - wrapped(0, s, LOOK_VALUE, 0)) / 2 + 4, s, LOOK_VALUE, 1);
    foot(0, lobby_meeting() ? "BUTTON-1 BACK TO THE LOBBY" : "BUTTON-1 BACK TO THE GAME");
    show();
    last = ~0u;
    mister_osd_state(OSD_ALONE, 0);
    while (!(presses(0) & (OK_BUTTONS | JVS_B2)) && !mister_osd_asks() && !mister_input_quit() && !mister_stopping()) {
        rest();
    }
}

/* ---- over a match ---- */

void mister_stats_draw(void) {
    enum { OVER_W = 1024, OVER_H = 32, FRAMES = 30 };       /* sides the core takes */
    static uint32_t px[STATS_W * STATS_H];
    static uint16_t out[OVER_W * OVER_H];
    static int shown, y_was;
    static unsigned n;
    int x, y;
    if (!net_stats_shown()) {
        if (shown) {
            mister_gl_over(NULL, 0, 0, 0, 0);
        }
        shown = 0;
        return;
    }
    if (shown && ++n % FRAMES != 0 && y_was == net_stats_y()) {
        return;
    }
    if (net_stats_read() || !shown || y_was != net_stats_y()) {
        net_stats_paint(px, 1);
        for (y = 0; y < STATS_H; y++) {
            for (x = 0; x < STATS_W; x++) {
                uint32_t c = px[y * STATS_W + x];
                out[y * OVER_W + x] = (uint16_t)((c >> 16 & 0xF000) | (c >> 12 & 0xF00) | (c >> 8 & 0xF0) | (c >> 4 & 0xF));
            }
        }
        y_was = net_stats_y();
        mister_gl_over(out, OVER_W, OVER_H, STATS_X, y_was);
    }
    shown = 1;
}
