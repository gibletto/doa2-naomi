/*
 * netmenu_sdl.c  Netplay's screens: its tab in the F1 menu (host, join on the LAN, join with a code or an address),
 * the screen while connecting (this side's code, and the host's way to the other side's), and why a session ended
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "code_field.h"
#include "config.h"
#include "sdl_front.h"
#include "input_sdl.h"

#include "naomi_host.h"
#include "net_play.h"
#include "net_code.h"
#include "menu_font.h"
#include "menu_look.h"
#include "menu_words.h"
#include "netmenu_sdl.h"
#include "page_look.h"
#include "screens_sdl.h"
#include "lobby.h"
#include "lobby_view.h"
#include "net_opts.h"

enum { SCALE = 2, CW = 6 * SCALE, LEFT = 32, TOP = 16 };     /* the F1 menu's lines */

#define key_mods(e) ((e)->key.mod)

#define WHITE 0xFFFFFFFFu

static uint32_t* dst;
static int dst_w, dst_h, line_h;

static int line_top(int line) {
    return TOP + line * line_h;
}

static void text_at(int col, int line, const char* s, uint32_t color) {
    char buf[200];
    int x = LEFT + col * CW;
    s = tr(s);
    snprintf(buf, sizeof buf, "%.*s", menu_clip(s, dst_w - LEFT / 2 - x, SCALE), s);
    menu_text(dst, dst_w, dst_h, x, line_top(line), buf, color, SCALE);
}

/* the connecting pages: the start screen's ground, the title, and a box in the middle */
enum { BOX_X = 60, BOX_TOP = 120, BOX_END = 366, STEP = 22 };

static void middle(int y, const char* s, uint32_t color) {
    look_middle(dst, dst_w, dst_h, y, tr(s), color, SCALE);
}

/* s, broken between words to the box's width, each line in the middle; the y below it. shown 0: only measured */
static int wrapped(int y, const char* s, uint32_t color, int shown) {
    char buf[200];
    s = tr_said(s);
    while (*s != 0) {
        int n = menu_fit(s, dst_w - 2 * BOX_X - 40, SCALE);
        snprintf(buf, sizeof buf, "%.*s", n, s);
        if (shown) {
            look_middle(dst, dst_w, dst_h, y, buf, color, SCALE);
        }
        y += STEP;
        s += n;
        while (*s == ' ') {
            s++;
        }
    }
    return y;
}

static void begin(uint32_t* frame, int w, int h) {
    dst = frame, dst_w = w, dst_h = h;
    page_ground(frame);
    page_title(frame, LEFT, TOP - 4, tr("NETPLAY"), 3);
    look_panel(dst, w, h, BOX_X, BOX_TOP, w - BOX_X, BOX_END, NULL);
}

/* the keys at the foot, from the last line up */
static void keys_at(int up, const char* s) {
    look_hint(dst, dst_w, dst_h, LEFT, dst_h - 28 - up * 24, s, SCALE);
}

/* ---- the code's field (code_field.c), with a keyboard and a clipboard ---- */

static void field_paste(FIELD_TEXT* f) {
    char* clip = SDL_HasClipboardText() ? SDL_GetClipboardText() : NULL;
    if (clip != NULL) {
        f->text[0] = 0;
        field_add(f, clip);
        SDL_free(clip);
    }
}

/* a key on the field's line: 1 when it took it */
static int field_key(FIELD_TEXT* f, const SDL_Event* e) {
    SDL_Keycode k = key_sym(e);
    size_t n = strlen(f->text);
    if ((key_mods(e) & SDL_KMOD_CTRL) != 0) {
        if (k == SDLK_V) {
            field_paste(f);
            f->editing = 0;
            return 1;
        }
        return 0;
    }
    if (k == SDLK_BACKSPACE) {
        if (n > 0) {
            f->text[n - 1] = 0;
        }
        f->editing = 0;
        return 1;
    }
    if (k == SDLK_DELETE) {
        f->text[0] = 0;
        f->editing = 0;
        return 1;
    }
    if ((k >= SDLK_A && k <= SDLK_Z) || (k >= SDLK_0 && k <= SDLK_9) || k == SDLK_MINUS || k == SDLK_PERIOD ||
        k == SDLK_SEMICOLON || (k >= SDLK_KP_1 && k <= SDLK_KP_0) || k == SDLK_KP_PERIOD || k == SDLK_KP_MINUS) {
        char c[2] = { 0, 0 };
        c[0] = k >= SDLK_KP_1 && k <= SDLK_KP_9 ? (char)('1' + (k - SDLK_KP_1))
               : k == SDLK_KP_0                ? '0'
               : k == SDLK_KP_PERIOD           ? '.'
               : k == SDLK_KP_MINUS            ? '-'
               : k == SDLK_SEMICOLON           ? ((key_mods(e) & SDL_KMOD_SHIFT) != 0 ? ':' : 0)
                                               : (char)k;
        if (c[0] != 0) {
            field_add(f, c);
        }
        f->editing = 0;
        return 1;
    }
    return 0;
}

/* ---- the F1 menu's NETPLAY tab ---- */

enum { ROW_LOBBY, ROW_HOST, ROW_LAN, ROW_JOIN, ROW_MODE, ROW_DELAY, ROW_STATS, ROWS };

static const int lines[ROWS] = { 3, 4, 5, 6, 10, 11, 12 };     /* each row's line; the code's field on the line after JOIN's */
static int row;
static FIELD_TEXT join;
static char note[40];
static int nav_axis[2];

int netmenu_editing(void) {
    return row == ROW_JOIN && join.editing;
}

static int joinable(const char* text) {
    uint32_t ip;
    uint16_t port;
    return code_read(text, &ip, &port, NULL) || strchr(text, ':') != NULL;
}

/* from the news down: the top row */
void netmenu_top(void) {
    row = 0;
}

void netmenu_open(void) {
    char* clip;
    row = 0, join.editing = 0, note[0] = 0;
    /* a code waiting on the clipboard, sent by the host */
    clip = join.text[0] == 0 && SDL_HasClipboardText() ? SDL_GetClipboardText() : NULL;
    if (clip != NULL) {
        FIELD_TEXT f = { "", 0, 0 };
        uint32_t ip;
        uint16_t port;
        field_add(&f, clip);
        if (code_read(f.text, &ip, &port, NULL)) {
            join = f;
        }
        SDL_free(clip);
    }
}

void netmenu_open_code(const char* code) {
    netmenu_open();
    join.text[0] = 0;
    field_add(&join, code);
    row = ROW_JOIN;
}

static void start_join(void) {
    join.editing = 0;
    if (join.text[0] == 0) {
        snprintf(note, sizeof note, "PASTE OR TYPE A CODE");
    } else if (joinable(join.text)) {
        net_ask("--join", join.text);
    } else {
        snprintf(note, sizeof note, "NOT A CODE OR IP:PORT");
    }
}

static void start_host(void) {
    char port[8];
    int p = 0;
    if (config_get("net_port") != NULL) {
        sscanf(config_get("net_port"), "%d", &p);
    }
    snprintf(port, sizeof port, "%d", p > 0 && p < 65536 ? p : 7000);
    net_ask("--host", port);
}

static void act(int up, int down, int left, int right, int enter, int back) {
    if (netmenu_editing()) {
        if (up || down) {
            field_turn(&join, up ? 1 : -1);
        } else if (left || right) {
            join.cursor = (join.cursor + (left ? 17 : 1)) % 18;
        } else if (enter) {
            start_join();
        } else if (back) {
            join.editing = 0;
        }
        return;
    }
    if (up && row == 0 && menu_news_take()) {
        note[0] = 0;    /* up from the top: the news of a release, when there is one */
    } else if (up || down) {
        row = (row + (up ? ROWS - 1 : 1)) % ROWS;
        note[0] = 0;
    } else if (enter && row == ROW_LOBBY) {
        netmenu_open_lobby(LOBBY_FROM_TAB);
    } else if (enter && row == ROW_HOST) {
        start_host();
    } else if (enter && row == ROW_LAN) {
        net_ask("--join", "lan");
    } else if (enter && row == ROW_JOIN) {
        start_join();
    } else if ((left || right || enter) && row == ROW_MODE) {
        net_opt_mode_turn();
    } else if ((left || right || enter) && row == ROW_DELAY) {
        net_opt_delay_turn(left ? -1 : 1);
    } else if ((left || right || enter) && row == ROW_STATS) {
        net_opt_stats_turn(left ? -1 : 1);
    }
}

static int line_mid(int line) {
    return line_top(line) + line_h / 2 - 4;
}

/* a value between its arrows, as the menu's other tabs have them */
static void value_at(int line, const char* v, int chosen) {
    text_at(14, line, "<", LOOK_ARROW);
    text_at(16, line, v, chosen ? LOOK_PICK : LOOK_VALUE);
    menu_text(dst, dst_w, dst_h, LEFT + 17 * CW + menu_width(tr(v), SCALE), line_top(line), ">", LOOK_ARROW, SCALE);
}

/* under the F1 menu's tab bar, on its backing, with lh its line height; foot: the help's last line */
void netmenu_draw(uint32_t* frame, int w, int h, int lh, int foot) {
    static const char* const names[ROWS] = { "PLAY ONLINE", "HOST", "JOIN ON THIS NETWORK", "JOIN WITH CODE OR IP", "MODE",
                                             "INPUT DELAY", "SHOW STATS" };
    int i;
    dst = frame, dst_w = w, dst_h = h, line_h = lh;
    look_box(dst, w, h, LEFT - 10, line_mid(2), w - 10, line_mid(lines[ROW_JOIN] + 2), LOOK_ONLINE, "PLAY");
    look_box(dst, w, h, LEFT - 10, line_mid(9), w - 10, line_mid(lines[ROW_STATS] + 1), LOOK_ONLINE, "OPTIONS");
    for (i = 0; i < ROWS; i++) {
        if (i == row && !menu_news_chosen()) {
            look_fill(dst, w, h, LEFT - 6, line_top(lines[i]) - 2, w - 14,
                      line_top(lines[i] + (i == ROW_JOIN ? 2 : 1)) - 3, LOOK_ONLINE & 0xFFFFFFu, 96);
            look_fill(dst, w, h, LEFT - 6, line_top(lines[i]) - 2, LEFT - 4,
                      line_top(lines[i] + (i == ROW_JOIN ? 2 : 1)) - 3, LOOK_ONLINE & 0xFFFFFFu, 255);
        }
        text_at(1, lines[i], names[i], i == row && !menu_news_chosen() ? LOOK_VALUE : LOOK_LABEL);
    }
    field_draw(dst, dst_w, dst_h, &join, LEFT + 2 * CW, line_top(lines[ROW_JOIN] + 1), row == ROW_JOIN ? LOOK_PICK : LOOK_WORD, row == ROW_JOIN);
    value_at(lines[ROW_MODE], net_opt_mode(), row == ROW_MODE);
    value_at(lines[ROW_DELAY], net_opt_delay(), row == ROW_DELAY);
    value_at(lines[ROW_STATS], net_opt_stats_name(), row == ROW_STATS);
    if (note[0] != 0) {
        text_at(1, 14, note, LOOK_WARN);
    }
    if (netmenu_editing()) {
        look_hint(dst, w, h, LEFT, TOP + (foot - 1) * line_h, "UP/DOWN LETTER   LEFT/RIGHT MOVE", SCALE);
        look_hint(dst, w, h, LEFT, TOP + foot * line_h, "A JOIN   B DONE", SCALE);
        return;
    }
    if (row == ROW_LOBBY) {
        text_at(0, foot - 4, "FIND SOMEONE TO PLAY", LOOK_WORD);
    } else if (row == ROW_JOIN) {
        text_at(0, foot - 4, "TYPE OR CTRL+V   A ON A PAD EDITS", LOOK_WORD);
    } else if (row == ROW_MODE) {
        text_at(0, foot - 4, net_opt_mode_help(), LOOK_WORD);
    } else if (row == ROW_DELAY) {
        text_at(0, foot - 4, net_opt_delay_help(), LOOK_WORD);
    } else if (row == ROW_STATS) {
        text_at(0, foot - 4, "NAMES, PING, ROLLBACK (R) AND DELAY (D)", LOOK_WORD);
        text_at(0, foot - 3, "AT THE TOP OF THE SCREEN IN A MATCH", LOOK_WORD);
    }
    look_hint(dst, w, h, LEFT, TOP + (foot - 1) * line_h, "UP/DOWN CHOOSE  LEFT/RIGHT CHANGE  TAB/LB/RB PAGE", SCALE);
    look_hint(dst, w, h, LEFT, TOP + foot * line_h,
              row == ROW_JOIN ? "ENTER/A JOIN   ESC/B DONE" : "ENTER/A SELECT   ESC/B DONE", SCALE);
}

/* the mouse on the tab (the menu's): the row on line chosen; a click does it, or turns a setting (on its "<",
   back), the right button back */
void netmenu_mouse(int click, int line, int col) {
    int i, back = col >= 14 && col <= 15;
    if (netmenu_editing()) {
        return;
    }
    for (i = 0; i < ROWS && lines[i] != line && !(i == ROW_JOIN && line == lines[i] + 1); i++) {
    }
    if (i == ROWS) {
        return;
    }
    if (row != i) {
        note[0] = 0;
    }
    row = i;
    if (click == SDL_BUTTON_LEFT && i >= ROW_MODE) {
        act(0, 0, back, !back, 0, 0);
    } else if (click == SDL_BUTTON_LEFT) {
        act(0, 0, 0, 0, 1, 0);
    } else if (click == SDL_BUTTON_RIGHT && i >= ROW_MODE) {
        act(0, 0, 1, 0, 0, 0);
    }
}

/* ---- the online lobby (lobby_view.c), over the whole menu ---- */

static int in_lobby, left_lobby, opened_from;
static char join_note[40];      /* the connecting screen's */

void netmenu_open_lobby(int from) {
    in_lobby = 1, opened_from = from;
    lobby_view_open();
}

void netmenu_close(void) {
    in_lobby = left_lobby = 0, join.editing = 0, note[0] = 0;
    join_note[0] = 0;
}

int netmenu_in_lobby(void) {
    return in_lobby;
}

int netmenu_left(void) {
    int left = left_lobby;
    left_lobby = 0;
    return left;
}

static void lobby_do(int up, int down, int left, int right, int ok, int back) {
    if (ok && lobby_state() == LOBBY_CODE && lobby_asked() == NULL) {
        SDL_OpenURL(lobby_link(0));
        return;
    }
    if (!lobby_view_act(up, down, left, right, ok, back)) {
        in_lobby = 0;
        left_lobby = opened_from == LOBBY_FROM_GAME || (opened_from == LOBBY_FROM_TAB && lobby_hosting());
    }
}

/* the players' own buttons that this event presses, for a private lobby's combo */
static uint32_t pressed(const SDL_Event* e) {
    static uint32_t axes[2];
    uint32_t bits = 0, held;
    int pl, a, i;
    for (pl = 0; pl < 2; pl++) {
        for (a = held = 0; a < ACTIONS; a++) {
            for (i = 0; i < MAX_BINDINGS && bindings[pl][a][i].type != BIND_NONE; i++) {
                const BINDING* b = &bindings[pl][a][i];
                if ((b->type == BIND_KEY && e->type == SDL_EVENT_KEY_DOWN && !e->key.repeat && b->code == (int)key_scancode(e)) ||
                    (b->type == BIND_BUTTON && e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && b->code == (int)e->gbutton.button &&
                     input_pad_player(e->gbutton.which) == pl)) {
                    bits |= input_actions[a].bit;
                } else if (b->type == BIND_AXIS && input_held(pl, b)) {
                    held |= input_actions[a].bit;
                }
            }
        }
        if (e->type == SDL_EVENT_GAMEPAD_AXIS_MOTION) {
            bits |= held & ~axes[pl];
            axes[pl] = held;
        }
    }
    return bits;
}

static void lobby_event(const SDL_Event* e) {
    uint32_t p = pressed(e);
    if (e->type == SDL_EVENT_KEY_DOWN && !e->key.repeat && key_sym(e) == SDLK_V && (key_mods(e) & SDL_KMOD_CTRL) != 0) {
        char* text = SDL_GetClipboardText();
        lobby_view_paste(text != NULL ? text : "");
        SDL_free(text);
        return;
    }
    if (lobby_view_moves()) {
        SDL_Scancode k = e->type == SDL_EVENT_KEY_DOWN && !e->key.repeat ? key_scancode(e) : SDL_SCANCODE_UNKNOWN;
        if (k == SDL_SCANCODE_ESCAPE || k == SDL_SCANCODE_F1) {
            lobby_do(0, 0, 0, 0, 0, 1);
        } else if (k == SDL_SCANCODE_BACKSPACE || p != 0) {
            lobby_view_move(k == SDL_SCANCODE_BACKSPACE ? JVS_START : p);
        }
        return;
    }
    if (e->type == SDL_EVENT_KEY_DOWN) {
        SDL_Scancode k = key_scancode(e);
        int fresh = !e->key.repeat, ctrl = (key_mods(e) & SDL_KMOD_CTRL) != 0;
        SDL_Keycode c = key_sym(e);
        if (ctrl && c == SDLK_C && lobby_room()[0] != 0) {
            SDL_SetClipboardText(lobby_view_copy());
            lobby_say("Code and combo copied");
            return;
        }
        if (lobby_view_typing() && !ctrl && ((c >= SDLK_A && c <= SDLK_Z) || c == SDLK_BACKSPACE)) {
            lobby_view_type(c == SDLK_BACKSPACE ? 8 : (int)c);
            return;
        }
        lobby_do(k == SDL_SCANCODE_UP, k == SDL_SCANCODE_DOWN, k == SDL_SCANCODE_LEFT, k == SDL_SCANCODE_RIGHT,
                 (k == SDL_SCANCODE_RETURN || k == SDL_SCANCODE_KP_ENTER) && fresh,
                 (k == SDL_SCANCODE_ESCAPE || k == SDL_SCANCODE_F1) && fresh);
    } else if (e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
        int b = e->gbutton.button;
        lobby_do(b == SDL_GAMEPAD_BUTTON_DPAD_UP, b == SDL_GAMEPAD_BUTTON_DPAD_DOWN, b == SDL_GAMEPAD_BUTTON_DPAD_LEFT,
                 b == SDL_GAMEPAD_BUTTON_DPAD_RIGHT, b == SDL_GAMEPAD_BUTTON_SOUTH, b == SDL_GAMEPAD_BUTTON_EAST);
    } else if (e->type == SDL_EVENT_GAMEPAD_AXIS_MOTION &&
               (e->gaxis.axis == SDL_GAMEPAD_AXIS_LEFTX || e->gaxis.axis == SDL_GAMEPAD_AXIS_LEFTY)) {
        int way = e->gaxis.value > 24000 ? 1 : e->gaxis.value < -24000 ? -1 : 0;
        int y = e->gaxis.axis == SDL_GAMEPAD_AXIS_LEFTY;
        if (way != nav_axis[y] && way != 0) {
            lobby_do(y && way < 0, y && way > 0, !y && way < 0, !y && way > 0, 0, 0);
        }
        nav_axis[y] = way;
    }
}

void netmenu_lobby_mouse(int click, int x, int y) {
    if (click == SDL_BUTTON_RIGHT) {
        lobby_do(0, 0, 0, 0, 0, 1);
    } else if (click == SDL_BUTTON_LEFT && look_language_at(x, y)) {
        words_turn();
    } else if (lobby_view_point(x, y) && click == SDL_BUTTON_LEFT) {
        lobby_do(0, 0, 0, 0, 1, 0);
    }
}

/* the tab's keys and buttons: the menu keeps its page keys and ESC/B, but while netmenu_editing() */
int netmenu_event(const SDL_Event* e) {
    if (in_lobby) {
        lobby_event(e);
        return e->type != SDL_EVENT_QUIT;
    }
    if (e->type == SDL_EVENT_KEY_DOWN) {
        SDL_Scancode k = key_scancode(e);
        int enter = (k == SDL_SCANCODE_RETURN || k == SDL_SCANCODE_KP_ENTER) && !e->key.repeat;
        int back = (k == SDL_SCANCODE_ESCAPE || k == SDL_SCANCODE_F1) && !e->key.repeat;
        int arrows = k == SDL_SCANCODE_UP || k == SDL_SCANCODE_DOWN || k == SDL_SCANCODE_LEFT ||
                     k == SDL_SCANCODE_RIGHT;
        if (row == ROW_JOIN && !arrows && !enter && !back && field_key(&join, e)) {
            note[0] = 0;
            return 1;
        }
        act(k == SDL_SCANCODE_UP, k == SDL_SCANCODE_DOWN, k == SDL_SCANCODE_LEFT, k == SDL_SCANCODE_RIGHT, enter,
            back);
    } else if (e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
        int b = e->gbutton.button;
        if (b == SDL_GAMEPAD_BUTTON_SOUTH && row == ROW_JOIN && !join.editing && !joinable(join.text)) {
            field_edit(&join);      /* a code put together on the pad */
            note[0] = 0;
            return 1;
        }
        act(b == SDL_GAMEPAD_BUTTON_DPAD_UP, b == SDL_GAMEPAD_BUTTON_DPAD_DOWN, b == SDL_GAMEPAD_BUTTON_DPAD_LEFT,
            b == SDL_GAMEPAD_BUTTON_DPAD_RIGHT, b == SDL_GAMEPAD_BUTTON_SOUTH, b == SDL_GAMEPAD_BUTTON_EAST);
    } else if (e->type == SDL_EVENT_GAMEPAD_AXIS_MOTION &&
               (e->gaxis.axis == SDL_GAMEPAD_AXIS_LEFTX || e->gaxis.axis == SDL_GAMEPAD_AXIS_LEFTY)) {
        int way = e->gaxis.value > 24000 ? 1 : e->gaxis.value < -24000 ? -1 : 0;
        int y = e->gaxis.axis == SDL_GAMEPAD_AXIS_LEFTY;
        if (way != nav_axis[y] && way != 0) {
            act(y && way < 0, y && way > 0, !y && way < 0, !y && way > 0, 0, 0);
        }
        nav_axis[y] = way;
    }
    return e->type != SDL_EVENT_QUIT;
}

/* ---- while connecting ---- */

static FIELD_TEXT theirs;      /* the host's: the other side's code, when its router keeps their hello out */

void netmenu_lobby_draw(uint32_t* frame, int w, int h) {
    if (lobby_meet_asks()) {
        lobby_view_ask_draw(frame, w, h);
        return;
    }
    begin(frame, w, h);
    if (lobby_meeting()) {
        int y = 236;
        middle(144, "PLAYING", LOOK_WORD);
        look_middle(dst, w, h, 168, lobby_meet_name(), LOOK_PICK, 4);
        middle(y - STEP, "CONNECTING...", WHITE);
        if (net_waited()) {
            y = wrapped(y + 12, lobby_meet_direct() ? "STILL TRYING. SOME ROUTERS BLOCK DIRECT PLAY."
                                                    : "STILL TRYING. SOME ROUTERS BLOCK THIS.", LOOK_WORD, 1);
            if (lobby_meet_direct()) {
                y = wrapped(y, "THE RELAY CAN HELP: CANCEL, THEN PLAY BY RELAY.", LOOK_VALUE, 1);
            }
        }
        if (net_other_version()) {
            middle(338, "BOTH NEED THE SAME RELEASE.", LOOK_WARN);
        }
        keys_at(0, "ESC/B CANCEL");
        return;
    }
    if (net_hosting()) {
        static char here[32];
        int asked = net_code_asked();
        middle(138, net_doing(), LOOK_VALUE);
        middle(170, "YOUR CODE", LOOK_WORD);
        if (net_code()[0] != 0) {
            look_middle(dst, w, h, 188, net_code(), LOOK_PICK, 3);
        } else {
            middle(192, asked > 0 ? "GETTING IT..." : asked < 0 ? "NONE: ITS SERVER DIDN'T ANSWER" : "NONE (NET_STUN IS OFF)", LOOK_LABEL);
        }
        if (!net_relayed()) {
            if (net_here(here, sizeof here)) {
                middle(224, "ON YOUR OWN NETWORK", LOOK_WORD);
                look_middle(dst, w, h, 244, here, LOOK_PICK, SCALE);
            }
            middle(278, "THEIR CODE, IF THEY CAN'T JOIN", LOOK_WORD);
            look_fill(dst, w, h, (w - 21 * CW) / 2 - 6, 296, (w + 21 * CW) / 2 + 4, 319, LOOK_ONLINE & 0xFFFFFFu, 48);
            field_draw(dst, dst_w, dst_h, &theirs, (w - 21 * CW) / 2, 300, LOOK_PICK, 1);
        }
    } else {
        middle(170, net_doing(), LOOK_VALUE);
        if (net_code()[0] != 0) {
            middle(224, "YOUR CODE, IF THE HOST ASKS", LOOK_WORD);
            look_middle(dst, w, h, 244, net_code(), LOOK_PICK, 3);
        }
    }
    if (join_note[0] != 0) {
        middle(334, join_note, LOOK_VALUE);
    }
    if (net_other_version()) {
        middle(382, net_hosting() ? "A PLAYER HERE HAS ANOTHER VERSION." : "A GAME HERE RUNS ANOTHER VERSION.", LOOK_WARN);
        middle(382 + STEP, "BOTH NEED THE SAME RELEASE.", LOOK_WARN);
    }
    if (theirs.editing) {
        keys_at(1, "UP/DOWN LETTER   LEFT/RIGHT MOVE");
        keys_at(0, "A ENTER   B DONE");
    } else if (net_hosting() && !net_relayed()) {
        keys_at(1, net_code()[0] != 0 ? "CTRL+C/Y COPY   CTRL+V PASTE" : "CTRL+V PASTE");
        keys_at(0, "ESC/B CANCEL");
    } else {
        keys_at(0, net_code()[0] != 0 ? "CTRL+C/Y COPY   ESC/B CANCEL" : "ESC/B CANCEL");
    }
}

static void copy_code(void) {
    if (net_code()[0] != 0) {
        SDL_SetClipboardText(net_code());
        snprintf(join_note, sizeof join_note, "COPIED");
    }
}

static void open_way(void) {
    theirs.editing = 0;
    snprintf(join_note, sizeof join_note, "%s", net_open_way(theirs.text) ? "LETTING THEM IN" : "NOT A CODE");
}

int netmenu_lobby_event(const SDL_Event* e) {
    int theirs_too = net_hosting() && !net_relayed();
    if (lobby_meet_asks()) {
        if (e->type == SDL_EVENT_KEY_DOWN && !e->key.repeat) {
            SDL_Keycode k = key_sym(e);
            return lobby_view_ask_act(k == SDLK_UP || k == SDLK_DOWN, k == SDLK_RETURN || k == SDLK_KP_ENTER, k == SDLK_ESCAPE);
        }
        if (e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
            int b = e->gbutton.button;
            return lobby_view_ask_act(b == SDL_GAMEPAD_BUTTON_DPAD_UP || b == SDL_GAMEPAD_BUTTON_DPAD_DOWN,
                                      b == SDL_GAMEPAD_BUTTON_SOUTH, b == SDL_GAMEPAD_BUTTON_EAST);
        }
        return 1;
    }
    if (lobby_meeting()) {
        return !(e->type == SDL_EVENT_KEY_DOWN && !e->key.repeat && key_sym(e) == SDLK_ESCAPE) &&
               !(e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && e->gbutton.button == SDL_GAMEPAD_BUTTON_EAST);
    }
    if (e->type == SDL_EVENT_KEY_DOWN && !e->key.repeat) {
        SDL_Keycode k = key_sym(e);
        if (k == SDLK_ESCAPE) {
            return 0;
        }
        if (k == SDLK_C && (key_mods(e) & SDL_KMOD_CTRL) != 0) {
            copy_code();
        } else if (theirs_too && (k == SDLK_RETURN || k == SDLK_KP_ENTER)) {
            open_way();
        } else if (theirs_too && theirs.editing &&
                   (k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_UP || k == SDLK_DOWN)) {
            if (k == SDLK_UP || k == SDLK_DOWN) {
                field_turn(&theirs, k == SDLK_UP ? 1 : -1);
            } else {
                theirs.cursor = (theirs.cursor + (k == SDLK_LEFT ? 17 : 1)) % 18;
            }
        } else if (theirs_too && field_key(&theirs, e)) {
            join_note[0] = 0;
            if (k == SDLK_V && (key_mods(e) & SDL_KMOD_CTRL) != 0 && theirs.text[0] != 0) {
                open_way();     /* pasted: let them in at once */
            }
        }
    } else if (e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
        int b = e->gbutton.button;
        if (b == SDL_GAMEPAD_BUTTON_EAST) {
            if (!theirs.editing) {
                return 0;
            }
            theirs.editing = 0;
        } else if (b == SDL_GAMEPAD_BUTTON_NORTH) {
            copy_code();
        } else if (theirs_too && b == SDL_GAMEPAD_BUTTON_SOUTH) {
            if (theirs.editing) {
                open_way();
            } else {
                field_edit(&theirs);
            }
        } else if (theirs.editing && (b == SDL_GAMEPAD_BUTTON_DPAD_UP || b == SDL_GAMEPAD_BUTTON_DPAD_DOWN)) {
            field_turn(&theirs, b == SDL_GAMEPAD_BUTTON_DPAD_UP ? 1 : -1);
        } else if (theirs.editing && (b == SDL_GAMEPAD_BUTTON_DPAD_LEFT || b == SDL_GAMEPAD_BUTTON_DPAD_RIGHT)) {
            theirs.cursor = (theirs.cursor + (b == SDL_GAMEPAD_BUTTON_DPAD_LEFT ? 17 : 1)) % 18;
        }
    }
    return 1;
}

/* ---- why it ended, or couldn't start ---- */

void netmenu_said_draw(uint32_t* frame, int w, int h, const char* text, int back) {
    begin(frame, w, h);
    text += strncmp(text, "Netplay: ", 9) == 0 ? 9 : 0;     /* the page's title says it */
    wrapped((BOX_TOP + BOX_END - wrapped(0, text, WHITE, 0)) / 2 + 4, text, LOOK_VALUE, 1);
    keys_at(0, lobby_meeting() ? "ENTER/A BACK TO THE LOBBY" : back ? "ENTER/A BACK TO THE GAME" : "ENTER/A OK");
}

int netmenu_said_event(const SDL_Event* e) {
    if (e->type == SDL_EVENT_KEY_DOWN && !e->key.repeat) {
        SDL_Keycode k = key_sym(e);
        return k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_ESCAPE || k == SDLK_SPACE;
    }
    return e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN &&
           (e->gbutton.button == SDL_GAMEPAD_BUTTON_SOUTH || e->gbutton.button == SDL_GAMEPAD_BUTTON_EAST);
}
