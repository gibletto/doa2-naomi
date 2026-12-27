/*
 * screens_sdl.c  The front end's own screens, before the game or in its place: what data is missing, and why the game
 * stops. They are drawn in the window and work with a controller, the keyboard or the mouse, never a system dialog,
 * which Steam's Game Mode gives no controller
 */

#include <stdio.h>
#include <string.h>

#include "config.h"
#include "diag.h"
#include "front_art.h"
#include "input_sdl.h"
#include "menu_font.h"
#include "menu_words.h"
#include "naomi_host.h"
#include "page_look.h"
#include "rd.h"
#include "screens_sdl.h"
#include "view_sdl.h"

static uint32_t frame[RD_WIDTH * RD_HEIGHT];

static int screen_small;    /* text too long for the large letters: smaller ones */
#define SCREEN_SCALE (screen_small ? 1 : 2)
#define SCREEN_LINE (screen_small ? 14 : 22)

static int text_width(const char* s) {
    return menu_width(s, SCREEN_SCALE);
}

static void text_at(int x, int y, const char* s, uint32_t rgb) {
    menu_text(frame, RD_WIDTH, RD_HEIGHT, x, y + 1, s, 0xFF000000u | rgb, SCREEN_SCALE);
}

/* text broken into lines at most w wide, drawn from y when draw; the y below it */
static int wrapped(int x, int y, int w, const char* text, uint32_t rgb, int draw) {
    char para[1200], line[256];
    while (*text != 0) {
        size_t len = strcspn(text, "\n");
        const char* p = para;
        snprintf(para, sizeof para, "%.*s", (int)len, text);
        while (*p != 0) {
            int n = menu_fit(p, w, SCREEN_SCALE);
            n = n > 0 ? n : 1;
            snprintf(line, sizeof line, "%.*s", n, p);
            if (draw) {
                text_at(x, y, line, rgb);
            }
            y += SCREEN_LINE;
            for (p += n; *p == ' '; p++) {
            }
        }
        text += len;
        if (*text == '\n') {
            y += text[1] == '\n' ? SCREEN_LINE / 2 : 0;
            text += text[1] == '\n' ? 2 : 1;
        }
    }
    return y;
}

/* the ground and the logo, and text on a dark panel below it, over the hint; text too long for that is drawn
   without the logo, then smaller */
static void back(const char* text) {
    enum { TALL = 120 };
    int y = 150, bottom, limit = RD_HEIGHT - 52;
    page_ground(frame);
    screen_small = 0;
    bottom = wrapped(56, y, RD_WIDTH - 112, text, 0xFFFFFF, 0);
    if (bottom > limit) {
        bottom += 24 - y;
        y = 24;
        if (bottom > limit) {
            screen_small = 1;
            bottom = wrapped(56, y, RD_WIDTH - 112, text, 0xFFFFFF, 0);
        }
    } else {
        front_logo(page_plot, frame, (RD_WIDTH - front_logo_width(TALL)) / 2, 14, TALL);
    }
    front_shade(page_plot, frame, 40, y - 10, RD_WIDTH - 80, bottom - y + 12);
    wrapped(56, y, RD_WIDTH - 112, text, 0xFFFFFF, 1);
    screen_small = 0;
}

static void hint(const char* s) {
    int w = text_width(s);
    front_shade(page_plot, frame, (RD_WIDTH - w) / 2 - 10, RD_HEIGHT - 42, w + 20, SCREEN_LINE + 8);
    text_at((RD_WIDTH - w) / 2, RD_HEIGHT - 36, s, 0xC0C8D8);
}

enum { NAV_NONE, NAV_OK, NAV_BACK, NAV_OTHER, NAV_QUIT };

/* an event as a screen's answer: Enter, Space, A, Start or a click; Escape, B or Back */
static int answer(const SDL_Event* e) {
    if (view_key(e)) {
        return NAV_NONE;
    }
    switch (e->type) {
    case SDL_EVENT_QUIT:
        return NAV_QUIT;
    case SDL_EVENT_GAMEPAD_ADDED:
    case SDL_EVENT_GAMEPAD_REMOVED:
        input_event(e);     /* the controllers opened, as the game will use them */
        return NAV_NONE;
    case SDL_EVENT_KEY_DOWN:
        if (e->key.repeat) {
            return NAV_NONE;
        }
        return key_sym(e) == SDLK_RETURN || key_sym(e) == SDLK_KP_ENTER || key_sym(e) == SDLK_SPACE ? NAV_OK
               : key_sym(e) == SDLK_ESCAPE                                                        ? NAV_BACK
                                                                                                  : NAV_OTHER;
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
        return e->gbutton.button == SDL_GAMEPAD_BUTTON_SOUTH || e->gbutton.button == SDL_GAMEPAD_BUTTON_START ? NAV_OK
               : e->gbutton.button == SDL_GAMEPAD_BUTTON_EAST || e->gbutton.button == SDL_GAMEPAD_BUTTON_BACK ? NAV_BACK
                                                                                                              : NAV_OTHER;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        return e->button.button == SDL_BUTTON_LEFT ? NAV_OK : NAV_OTHER;
    default:
        return NAV_NONE;
    }
}

int screen_ask(const char* text, const char* keys, int (*again)(void)) {
    for (;;) {
        SDL_Event e;
        front_turn();
        back(text);
        hint(keys);
        view_show_page(frame);
        while (SDL_PollEvent(&e)) {
            int a = answer(&e);
            if (a == NAV_BACK || a == NAV_QUIT) {
                return 0;
            }
            if (again == NULL ? a != NAV_NONE : a == NAV_OK && again()) {
                return 1;
            }
        }
    }
}
