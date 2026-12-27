/*
 * main_sdl.c  The PC front end: the loop, the F1 menu, the pause, a restart and the cartridge's test mode over the
 * game, and the runs that repeat (their controls from a file, their pictures and checksums kept)
 *
 *   doa2 [the MAME set: doa2m.zip or doa2m.7z, or the folder it is in]
 *
 * DOA2_FRAMES=n      stop after n frames
 * DOA2_TURBO=1       don't wait for the display's time
 * DOA2_HIDDEN=1      no window
 * DOA2_INPUT, DOA2_SHOTS, DOA2_SUMS, DOA2_STATE, DOA2_OUT: script.c; the pictures are PNGs
 * DOA2_HUNT          a run by a script that waits on the game, and what it traces: hunt.c
 * DOA2_RENDERER=...  gpu, gl or soft, in place of doa2.cfg's (view_sdl.c); a hidden run draws with soft if it isn't set
 * DOA2_LARGE=1       the pictures as large as gpu draws them, not at 640 by 480
 * DOA2_STATS=n       each n frames, the time a frame's work takes
 * DOA2_SOUND=0/1     without sound, or with it in a hidden run; DOA2_WAV=file keeps it
 * DOA2_SAVE=folder   where the settings and the backup are kept ("": they aren't)
 * DOA2_TESTMODE=1    the cartridge's test mode from the start
 * DOA2_FREEPLAY=1, DOA2_COUNTRY=n, DOA2_ROM=set, DOA2_STARTUP=full/skip: in place of doa2.cfg's
 * DOA2_STATE_TEST=n  each frame gone back over by n and run again, first with wrong inputs: state_test.c
 * DOA2_RESTART=n     the game started again after frame n, once: the sums and pictures are of the second start
 * DOA2_KEYS=n:KEY,...  keys pressed at the loop's turns, or n.ns:KEY at seconds, for a test of the menus (SDL's names, "+" first
 *                      with Shift; "pad.NAME" a button of a made-up pad by SDL's name, "pad.on" just plugs it in;
 *                      "shot": the window as keys_N.png in DOA2_OUT)
 */

#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include <SDL3/SDL_main.h>

#include "config.h"
#include "diag.h"
#include "hunt.h"
#include "input_sdl.h"
#include "menu_font.h"
#include "menu_look.h"
#include "menu_sdl.h"
#include "menu_words.h"
#include "naomi_host.h"
#ifdef DOA2_NETPLAY
#include "lobby.h"
#include "net_play.h"
#include "netmenu_sdl.h"
#include "netplay.h"
#endif
#include "pad_fix.h"
#include "prof.h"
#include "rd.h"
#include "screens_sdl.h"
#include "script.h"
#include "sdl_front.h"
#include "snd.h"
#include "state.h"
#include "update_check.h"
#include "run_log.h"
#include "view_sdl.h"
#ifdef _WIN32
#include "console_win32.h"
#endif

#define TITLE "Dead or Alive 2"
#define DEV_BOARD 0x0D000000u       /* where the game looks for a development board, and then starts its test mode */

static uint32_t picture[RD_WIDTH * RD_HEIGHT];
static HOST_INPUT input;
static int drawn, hidden;
static uint64_t draw_us;
int host_country, host_startup_full;

const HOST_INPUT* host_input(void) {
    return &input;
}

/* ---- the files: beside the program (an AppImage's: beside that), or in the player's own folder where that can't be
   written to ---- */

static int exists(const char* name) {
    struct stat st;
    return stat(name, &st) == 0;
}

/* one of the files an older build kept in the player's own folder, taken along once */
static void bring(const char* to, const char* from, const char* name) {
    char a[1100], b[1100];
    snprintf(a, sizeof a, "%s%s", from, name);
    snprintf(b, sizeof b, "%s%s", to, name);
    if (exists(a) && !exists(b) && SDL_CopyFile(a, b)) {
        host_log("%s brought from the player's own folder", name);
    }
}

static const char* home(void) {
    static char folder[1000];
    const char* image = getenv("APPIMAGE");
    const char* base = SDL_GetBasePath();
    char* pref;
    char test[1100];
    FILE* f;
    if (folder[0] != '\0') {
        return folder;
    }
    pref = SDL_GetPrefPath(NULL, "doa2");
    if (image != NULL && strrchr(image, '/') != NULL) {
        snprintf(folder, sizeof folder, "%.*s", (int)(strrchr(image, '/') + 1 - image), image);
    } else {
        snprintf(folder, sizeof folder, "%s", base != NULL ? base : "./");
    }
    snprintf(test, sizeof test, "%sdoa2.new", folder);
    f = fopen(test, "w");
    if (f != NULL) {
        fclose(f);
        remove(test);
        if (pref != NULL) {
            bring(folder, pref, "doa2.cfg");
            bring(folder, pref, "backup.bin");
        }
    } else if (pref != NULL) {
        snprintf(folder, sizeof folder, "%s", pref);
    }
    SDL_free(pref);
    return folder;
}

const char* host_save_path(const char* name) {
    static char path[1100];
    const char* folder = getenv("DOA2_SAVE");
#ifdef DOA2_NETPLAY
    if (net_play() && strcmp(name, "backup.bin") == 0) {
        return NULL;    /* both sides from the game's defaults */
    }
#endif
    if (folder == NULL) {
        snprintf(path, sizeof path, "%s%s", home(), name);
        return path;
    }
    if (folder[0] == '\0') {
        return NULL;
    }
    snprintf(path, sizeof path, "%s/%s", folder, name);
    return path;
}

/* the set named to the program or by doa2.cfg, else beside the program, else where it was started */
/* a file by the set that isn't one it can be read from: what is wrong with it, in out; 0 when there is none */
static int other_set(char* out, size_t size) {
    static const char* const folders[] = { "roms", "" };
    size_t f;
    for (f = 0; f < 2; f++) {
        char path[1100];
        char** all;
        const char *found = NULL, *split = NULL;
        int i, n = 0;
        snprintf(path, sizeof path, "%s%s", home(), folders[f]);
        all = SDL_GlobDirectory(path, NULL, SDL_GLOB_CASEINSENSITIVE, &n);
        for (i = 0; all != NULL && i < n; i++) {
            const char *name = all[i], *dot = strrchr(name, '.');
            if (strpbrk(name, "/\\") != NULL || dot == NULL) {
                continue;
            }
            if (SDL_strcasestr(name, ".7z.") != NULL || SDL_strcasestr(name, ".zip.") != NULL || SDL_strcasecmp(dot, ".z01") == 0 ||
                (SDL_strcasestr(name, ".part") != NULL && SDL_strcasestr(name, "doa2") != NULL)) {
                split = split != NULL ? split : name;
            } else if (SDL_strcasecmp(dot, ".7z") == 0 || SDL_strcasecmp(dot, ".zip") == 0 || SDL_strcasecmp(dot, ".rar") == 0) {
                found = found == NULL || SDL_strcasestr(name, "doa2") != NULL ? name : found;
            }
        }
        if (split != NULL) {
            snprintf(out, size, tr("%s is one part of a split archive.\n\nJoin them into one file, doa2m.7z or doa2m.zip."), split);
        } else if (found != NULL) {
            snprintf(out, size, tr("%s is here, but it isn't the set this game reads.\n\nThat is MAME's doa2m, the Millennium "
                                   "version: doa2m.zip or doa2m.7z."), found);
        }
        SDL_free(all);
        if (split != NULL || found != NULL) {
            return 1;
        }
    }
    return 0;
}

static const char* find_set(int argc, char** argv) {
    static char path[1100];
    const char* v = argc > 1 ? argv[1] : getenv("DOA2_ROM");
    const char* const names[] = { "roms/doa2m.zip", "roms/doa2m.7z", "doa2m.zip", "doa2m.7z" };
    const char* base = home();
    size_t i;
    if (v != NULL) {
        return v;
    }
    if ((v = config_get("rom")) != NULL) {
        if (exists(v)) {
            return v;
        }
        snprintf(path, sizeof path, "%s%s", base, v);
        if (exists(path)) {
            return path;
        }
    }
    for (i = 0; i < 2 * sizeof names / sizeof names[0]; i++) {
        snprintf(path, sizeof path, "%s%s", i < 4 ? base : "", names[i % 4]);
        if (exists(path)) {
            return path;
        }
    }
    return base;
}

/* ---- the frame ---- */

static void shot(unsigned frame) {
    char name[1100];
    const char* folder = getenv("DOA2_OUT");
    SDL_Surface* s;
    snprintf(name, sizeof name, "%s/f%06u.png", folder != NULL ? folder : ".", frame);
    if (getenv("DOA2_LARGE") != NULL && view_read_large(name)) {
        return;
    }
    s = SDL_CreateSurfaceFrom(RD_WIDTH, RD_HEIGHT, SDL_PIXELFORMAT_XRGB8888, picture, RD_WIDTH * 4);
    if (s == NULL || !SDL_SavePNG(s, name)) {
        host_log("%s: %s", name, SDL_GetError());
    }
    SDL_DestroySurface(s);
}

void host_present(void) {
    unsigned frame = naomi_frames();
    uint64_t began = host_clock_us();
    if (rd_discard) {
        return;
    }
    view_draw((int)frame);
    drawn = 1;
    if (shot_wanted(frame) || sums_on()) {
        view_read(picture);
    }
    if (shot_wanted(frame)) {
        shot(frame);
    }
    if (sums_on()) {
        sums_picture(picture, sizeof picture);
    }
    draw_us += host_clock_us() - began;
}

/* DOA2_STATS=n: each n frames, the milliseconds a frame's work took, without the wait for the next */
static void frame_time(uint64_t us) {
    static uint64_t sum, most;
    static unsigned count, every, asked;
    if (!asked) {
        asked = 1;
        every = getenv("DOA2_STATS") != NULL ? (unsigned)atoi(getenv("DOA2_STATS")) : 0;
    }
    if (every == 0) {
        return;
    }
    sum += us;
    most = us > most ? us : most;
    if (++count == every) {
        host_log("frame time: %.1f ms, at most %.1f", (double)sum / count / 1000.0, (double)most / 1000.0);
        sum = most = count = 0;
    }
}

/* ---- the tests' keys ---- */

/* a pad of the tests' own, made at its first button: a press goes the way a real one's does, and is let go 50 ms on */
static SDL_Joystick* test_pad;
static int test_down = -1;
static Uint64 test_until;

static void test_press(const char* name) {
    if (test_pad == NULL) {
        SDL_VirtualJoystickDesc d;
        SDL_INIT_INTERFACE(&d);
        d.type = SDL_JOYSTICK_TYPE_GAMEPAD;
        d.naxes = SDL_GAMEPAD_AXIS_COUNT, d.nbuttons = SDL_GAMEPAD_BUTTON_DPAD_RIGHT + 1;
        d.axis_mask = (1u << d.naxes) - 1, d.button_mask = (1u << d.nbuttons) - 1;
        d.name = "The tests' pad";
        SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
        test_pad = SDL_OpenJoystick(SDL_AttachVirtualJoystick(&d));
        if (test_pad == NULL) {
            host_log("keys: no pad: %s", SDL_GetError());
            return;
        }
    }
    if (strcmp(name, "on") != 0) {
        test_down = SDL_GetGamepadButtonFromString(name);
        SDL_SetJoystickVirtualButton(test_pad, test_down, true);
        test_until = SDL_GetTicks() + 50;
    }
}

static void test_let_go(void) {
    if (test_down >= 0 && SDL_GetTicks() >= test_until) {
        SDL_SetJoystickVirtualButton(test_pad, test_down, false);
        test_down = -1;
    }
}

int front_turn(void) {
    static unsigned turn;
    static double at_ms;        /* since the first turn, and as the last one was */
    const char* p = getenv("DOA2_KEYS");
    double was = at_ms;
    int wanted = 0;
    diag_turn();
    test_let_go();
    turn++;
    at_ms = (double)SDL_GetTicks();
    while (p != NULL && *p != '\0') {
        char name[32];
        unsigned at;
        double sec;
        if ((sscanf(p, "%u:%31[^,]", &at, name) == 2 && at == turn) ||
            (sscanf(p, "%lfs:%31[^,]", &sec, name) == 2 && sec * 1000 > was && sec * 1000 <= at_ms)) {
            if (strcmp(name, "shot") == 0) {
                char file[1100];
                const char* folder = getenv("DOA2_OUT");
                snprintf(file, sizeof file, "%s/keys_%05u.png", folder != NULL ? folder : ".", turn);
                view_shot(file);
                wanted = 1;
            } else if (strncmp(name, "pad.", 4) == 0) {
                test_press(name + 4);
            } else if (name[0] == '@') {
                SDL_Event e;
                float x = (float)atoi(name + 1), y = strchr(name, '/') != NULL ? (float)atoi(strchr(name, '/') + 1) : 0;
                memset(&e, 0, sizeof e);
                SDL_RenderCoordinatesToWindow(view_renderer(), x, y, &x, &y);
                e.type = SDL_EVENT_MOUSE_MOTION;
                e.motion.windowID = SDL_GetWindowID(view_window());
                e.motion.x = x, e.motion.y = y;
                SDL_PushEvent(&e);
                memset(&e, 0, sizeof e);
                e.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
                e.button.windowID = SDL_GetWindowID(view_window());
                e.button.button = SDL_BUTTON_LEFT;
                e.button.down = true;
                e.button.x = x, e.button.y = y;
                SDL_PushEvent(&e);
            } else {
                SDL_Event e;
                memset(&e, 0, sizeof e);
                e.type = SDL_EVENT_KEY_DOWN;
                e.key.scancode = SDL_GetScancodeFromName(name[0] == '+' ? name + 1 : name);
                e.key.key = SDL_GetKeyFromScancode(e.key.scancode, SDL_KMOD_NONE, false);
                e.key.mod = name[0] == '+' ? SDL_KMOD_LSHIFT : SDL_KMOD_NONE;
                e.key.down = true;
                SDL_PushEvent(&e);
                e.type = SDL_EVENT_KEY_UP;
                e.key.down = false;
                SDL_PushEvent(&e);
            }
        }
        p = strchr(p, ',') != NULL ? strchr(p, ',') + 1 : NULL;
    }
    return wanted;
}

/* ---- the pause: P (when no control has it) or Pause ---- */

static int paused;

static int pause_key(const SDL_Event* e) {
    int pl, a, k;
    if (e->type != SDL_EVENT_KEY_DOWN || e->key.repeat) {
        return 0;
    }
    if (key_scancode(e) == SDL_SCANCODE_PAUSE) {
        return 1;
    }
    if (key_scancode(e) != SDL_SCANCODE_P) {
        return 0;
    }
    for (pl = 0; pl < 2; pl++) {
        for (a = 0; a < ACTIONS; a++) {
            for (k = 0; k < MAX_BINDINGS && bindings[pl][a][k].type != BIND_NONE; k++) {
                if (bindings[pl][a][k].type == BIND_KEY && bindings[pl][a][k].code == SDL_SCANCODE_P) {
                    return 0;
                }
            }
        }
    }
    return 1;
}

/* ---- the start, the end, and a start again ---- */

/* the program again, once this one has closed: for the game's data, found by now */
static void start_again(char** argv) {
    SDL_Environment* env = SDL_CreateEnvironment(true);
    SDL_PropertiesID props = SDL_CreateProperties();
    SDL_Process* p;
    if (getenv("DOA2_KEYS") != NULL) {
        SDL_SetEnvironmentVariable(env, "DOA2_SCRIPTED", "1", true);       /* net_ask.c */
        SDL_UnsetEnvironmentVariable(env, "DOA2_KEYS");
    }
    SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, (void*)argv);
    SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ENVIRONMENT_POINTER, env);
    SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER, SDL_PROCESS_STDIO_INHERITED);
    p = SDL_CreateProcessWithProperties(props);
    if (p == NULL) {
        host_log("not started again: %s", SDL_GetError());
    }
    SDL_DestroyProcess(p);
    SDL_DestroyProperties(props);
    SDL_DestroyEnvironment(env);
}

static int fail(const char* text) {
    host_log("%s", text);
    if (!config_test_run()) {
        if (view_renderer() != NULL) {
            screen_ask(text, tr("PRESS ANY BUTTON TO QUIT"), NULL);
        } else if (!SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, TITLE, text, view_window())) {
#ifdef _WIN32
            console_message(TITLE, text);
#endif
        }
    }
    return 1;
}

static int set_argc;
static char** set_argv;

static int set_there(void) {
    struct stat st;
    return stat(find_set(set_argc, set_argv), &st) == 0 && !S_ISDIR(st.st_mode);
}

static int system_japanese(void) {
    SDL_Locale** l = SDL_GetPreferredLocales(NULL);
    int ja = l != NULL && l[0] != NULL && strcmp(l[0]->language, "ja") == 0;
    SDL_free(l);
    return ja;
}

/* what the player set, before the game's first read of it; a test's run has the board's own */
static void game_settings(void) {
    static int asked, given;
    char n[8];
    int test = config_test_run();
    if (!asked) {
        asked = 1, given = getenv("DOA2_COUNTRY") != NULL;
    }
    host_startup_full = config_startup_full();
    host_freeplay = getenv("DOA2_FREEPLAY") != NULL || (!test && config_freeplay());
    host_country = given ? atoi(getenv("DOA2_COUNTRY")) : test ? HOST_COUNTRY_USA : config_country();
#ifdef DOA2_NETPLAY
    if (net_play()) {
        net_settings(&host_freeplay, &host_country);
        host_startup_full = 0;
    }
#endif
    snprintf(n, sizeof n, "%d", host_country);
    SDL_setenv_unsafe("DOA2_COUNTRY", n, 1);        /* nl_am.c's */
}

#ifdef DOA2_NETPLAY
void net_set_rate(double hz) {
    pace_net(net_poll, hz);
}

/* a frame of the session's: 1 once one was shown. 0: it waits for the other side's input, or the session is over */
static int net_turn(int test_run) {
    int shown = net_frame(&input, test_run);
    pace_longer(net_pace());
    if (net_over()) {
        host_log("netplay: over: %s", net_over_text());
        return 0;
    }
    if (!shown) {
        net_poll();
        SDL_Delay(1);
    }
    return shown;
}
#endif

/* the arcade's own start-up, half a minute's check of its boards, is left out for a player unless doa2.cfg has startup =
   full, and kept in the runs that repeat */
static int startup_skipped(int player) {
    const char* e = getenv("DOA2_STARTUP");
#ifdef DOA2_NETPLAY
    if (net_play()) {
        return 1;
    }
#endif
    return e != NULL ? strcmp(e, "full") != 0 : player && !host_startup_full;
}

/* the game from its beginning, in rom's set, or again in the one it has (NULL); test: in the cartridge's test mode */
static const char* begin(const char* rom, int test, int player) {
    const char* error;
    if (rom != NULL) {
        game_settings();
        host_skip_startup = startup_skipped(player && !test);
        host_test_menu = 1;
        error = naomi_board_start(&arc_program, rom);
    } else {
        error = naomi_board_restart();
        game_settings();        /* the restart put the layers' own back */
        host_skip_startup = startup_skipped(player && !test);
        host_test_menu = 1;
        host_log("the game starts again%s", test ? ", in its test mode" : "");
    }
    if (error == NULL && test) {
        strcpy((char*)(uintptr_t)DEV_BOARD, "TECMO,LTD.");
    }
    return error;
}

#ifdef DOA2_NETPLAY
/* the match over, left or not begun: the game alone again, with the lobby over it when the match was the lobby's */
static const char* session_end(int player) {
    char left[40] = "";
    const char* error;
    int lobby;
    lobby_meet_cut(0);      /* why, into the file before the goodbye, which takes a moment */
    if (net_left_lobby()) {
        snprintf(left, sizeof left, "%s left the match", lobby_meet_name());
    }
    net_report();
    lobby = net_end();
    pace_net(NULL, 0);
    SDL_SetWindowTitle(view_window(), TITLE);
    error = begin(NULL, 0, player);
    if (error == NULL && lobby) {
        menu_open_lobby();
        lobby_say(left);
    }
    return error;
}

/* the match a screen asked for: the other side found, and the game from its beginning with it, all in this window */
static const char* session_begin(int player) {
    menu_shut();
    sdl_audio_turn(1);
    if (net_begin(view_window())) {
        return begin(NULL, 0, player);
    }
    return net_quit_asked() ? "closed" : session_end(player);
}

/* the lobby kept going: what a player there asks comes up over the game, and a match both want begins */
static void lobby_turn(void) {
    if (!net_play() && lobby_state() != LOBBY_OFF) {
        lobby_tick((double)SDL_GetTicks());
        if (lobby_asked() != NULL && menu_lobby_ready()) {
            menu_open_lobby();
        }
        if (lobby_state() == LOBBY_MATCHED) {
            net_ask(NULL, NULL);
        }
    } else if (net_play() && lobby_state() == LOBBY_MATCHED) {
        lobby_tick((double)SDL_GetTicks());     /* what the others do, for the lobby afterwards */
    }
}
#endif

static int netting(void) {
#ifdef DOA2_NETPLAY
    return net_play();
#else
    return 0;
#endif
}

static void read_controls(int hunting, int scripted, int* running) {
    memset(&input, 0, sizeof input);
    if (hunting) {
        *running &= !hunt_frame(&input, naomi_frames());
    } else if (scripted) {
        script_read(naomi_frames() + 1, &input);
    } else if (!hidden) {
        input_read(&input);
        if (key_held(SDL_SCANCODE_9)) {
            input.player[0] |= JVS_SERVICE;
        }
    }
}

int main(int argc, char** argv) {
    int turbo = getenv("DOA2_TURBO") != NULL, scripted = 0, hunting, running = 1, again = MENU_ASK_NONE, starts = 1;
    int test_mode = getenv("DOA2_TESTMODE") != NULL, player;
    unsigned restart_at = getenv("DOA2_RESTART") != NULL ? (unsigned)atoi(getenv("DOA2_RESTART")) : 0;
    unsigned limit = getenv("DOA2_FRAMES") != NULL ? (unsigned)atoi(getenv("DOA2_FRAMES")) : 0;
    const char* error;
#ifdef DOA2_NETPLAY
    int leave = 0;          /* the session is to end, and the game goes on alone */
#endif
    hidden = getenv("DOA2_HIDDEN") != NULL;
#ifdef DOA2_NETPLAY
    net_args(&argc, argv);
#endif
#ifdef _WIN32
    if (!console_start() && !config_test_run()) {
        freopen("NUL", "w", stderr);
    }
#endif
    if (!config_test_run()) {
        run_log_open();
        run_first();
    }
    config_read();
    if (getenv("DOA2_INPUT") != NULL) {
        script_open(getenv("DOA2_INPUT"));
        scripted = 1;
    }
    sums_open();
    player = !config_test_run() && (!scripted || getenv("DOA2_KEYS") != NULL) && !sums_on();
    set_argc = argc, set_argv = argv;
    /* the game's RAM is taken first, before SDL's libraries */
    error = begin(find_set(argc, argv), test_mode, player);
    if (!config_test_run()) {
        diag_start();
    }
#ifdef _WIN32
    if (!hidden) {
        pad_fix();
    }
#endif
    if (!SDL_Init(hidden ? (getenv("DOA2_RENDERER") != NULL ? SDL_INIT_VIDEO : 0) : SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        return fail(SDL_GetError());
    }
    words_system(system_japanese());
#ifdef _WIN32
    if (!config_test_run() && config_get("console") != NULL && strcmp(config_get("console"), "yes") == 0) {
        console_open();
    }
#endif
    if (hidden && error != NULL) {
        return fail(error);
    }
    if (config_get("render") != NULL && !config_test_run()) {
        rd_quality(config_get("render"));
    }
    pace_init(turbo, config_test_run());
    prof_init();
    if (!view_open(TITLE, hidden)) {
        return fail(SDL_GetError());
    }
    if (!hidden) {
        input_init();
    }
    if (error != NULL) {
        char text[900];
        if (config_test_run() && getenv("DOA2_KEYS") == NULL) {
            return fail(error);
        }
        host_log("%s", error);
        /* a set that is there and can't be used: why */
        if (set_there()) {
            snprintf(text, sizeof text, tr("The game's data can't be used: %s."), error);
        } else if (!other_set(text, sizeof text)) {
            snprintf(text, sizeof text, tr("The game's data is not here.\n\nPut MAME's set, doa2m.zip or doa2m.7z, in this "
                                           "folder's \"roms\":\n%s"), home());
        }
        if (screen_ask(text, tr("A or ENTER: LOOK AGAIN      B or ESC: QUIT"), set_there)) {
            again = MENU_ASK_RESTART;
        }
        view_close();
        diag_stop();
        SDL_Quit();
        if (again != MENU_ASK_NONE) {
            save_wait();        /* the next one reads the settings */
            start_again(argv);
        }
        return again == MENU_ASK_NONE;
    }
    if (!hidden) {
        sdl_audio_open();
        update_tidy();
        update_start();
    }
    if (!hidden) {
        run_log_head();
    }
    hunting = hunt_init(0);
#ifdef DOA2_NETPLAY
    if (net_play()) {
        /* the other side found and the settings agreed, then the game from its beginning with those */
        if (net_connect(hidden ? NULL : view_window(), player)) {
            error = begin(NULL, 0, player);
        } else {
            error = !player ? "no netplay" : net_quit_asked() ? "closed" : session_end(player);
        }
        if (error != NULL) {
            host_log("%s", error);
            running = 0;
        }
    } else if (net_link()[0] != 0 && player) {
        menu_open_join(net_link());     /* a doa2://join/CODE link: the player chooses to join */
    }
#endif
    while (running && (limit == 0 || naomi_frames() < limit)) {
        uint64_t began, load_us;
        SDL_Event e;
        front_turn();
        diag_at(DIAG_EVENTS);
        while (!hidden && SDL_PollEvent(&e)) {
            sdl_audio_event(&e);
            input_event(&e);
            if (view_key(&e) || (!netting() && menu_event(&e))) {      /* netplay: no menu, which would stop this side */
                continue;
            }
#ifdef DOA2_NETPLAY
            if (e.type == SDL_EVENT_KEY_DOWN && key_sym(&e) == SDLK_ESCAPE && player && net_play()) {
                leave = 1;      /* the match, for the game */
                continue;
            }
#endif
            if (e.type == SDL_EVENT_QUIT || (e.type == SDL_EVENT_KEY_DOWN && key_sym(&e) == SDLK_ESCAPE)) {
                running = 0;
            }
            if (e.type == SDL_EVENT_KEY_DOWN && key_sym(&e) == SDLK_F2 && !e.key.repeat && !netting()) {
                again = test_mode ? MENU_ASK_RESTART : MENU_ASK_TEST;
            }
            if (e.type == SDL_EVENT_KEY_DOWN && key_sym(&e) == SDLK_F4 && !e.key.repeat) {
                prof_write();       /* the profile so far */
            }
            if (pause_key(&e) && !hunting && !netting()) {
                paused = !paused;
                host_detail(paused ? "pause: at frame %u" : "pause: on again at frame %u", naomi_frames());
            }
        }
        if (!hidden && !menu_active() && !netting() && update_note_due()) {
            menu_open_update(0);
        }
        menu_turn();
        if (update_status(NULL, NULL) == UPDATE_READY) {
            break;      /* the new one is in: this one closes as ever, saves and all, then starts it */
        }
        again = again == MENU_ASK_NONE ? menu_take_ask() : again;
        if (restart_at != 0 && naomi_frames() == restart_at) {
            restart_at = 0;
            again = MENU_ASK_RESTART;
            sums_close();
            sums_open();
        }
        if (!running) {
            break;
        }
#ifdef DOA2_NETPLAY
        if (player && !leave) {
            lobby_turn();
        }
        if (leave || net_asked()) {
            error = leave ? session_end(player) : session_begin(player);
            leave = 0, paused = 0, drawn = 0, test_mode = 0;
            if (error != NULL) {
                host_log("%s", error);
                break;
            }
            if (!net_play()) {
                pace_init(turbo, config_test_run());    /* the player's own rate again */
            }
            pace_idle();
            prof_break();
            continue;
        }
#endif
        if (again != MENU_ASK_NONE) {
            running = ++starts < 100 || !config_test_run();     /* a script that goes round for ever */
            test_mode = again == MENU_ASK_TEST;
            again = MENU_ASK_NONE;
            paused = 0, drawn = 0;
            error = begin(NULL, test_mode, player);
            if (error != NULL) {
                running = 0;
                fail(error);
                continue;
            }
            pace_init(turbo, config_test_run());        /* the sound's rate */
            pace_idle();
            prof_break();
        }
        if (!hidden) {
            sdl_audio_turn(menu_active() || paused);
        }
        if (menu_active() || paused) {
            host_quiet_end();
            diag_at(DIAG_MENU);
            if (menu_active()) {
                view_show_over(menu_draw, LOOK_CLEAR);      /* a sixteenth shows, as menu_draw darkens and tints it */
            } else {
                view_show_over(menu_paused, 0xC0000000u);   /* a quarter shows */
            }
            pace_idle();
            prof_break();
            continue;
        }
        read_controls(hunting, scripted, &running);
        began = host_clock_us();
        load_us = host_load_us;
        draw_us = 0;
        diag_at(DIAG_GAME);
        if (state_test_on()) {
            state_test_frame(&input);
        }
#ifdef DOA2_NETPLAY
        if (net_play()) {
            if (!net_turn(scripted)) {
                if (net_over() && player) {
                    if (!net_left_lobby()) {
                        /* let go first, or the other side waits till this one has read it */
                        char why[320];
                        snprintf(why, sizeof why, "%s", net_over_text());
                        lobby_meet_cut(0);      /* and all of it on the disk, should the program be closed at the message */
                        net_close();
                        host_quiet_end();
                        net_said(why, 1);
                    }
                    leave = 1;
                    running = !net_quit_asked();
                } else if (net_over()) {
                    running = 0;
                }
                continue;
            }
        } else
#endif
        if (!naomi_run_frame()) {       /* the TEST button, or the test menu's EXIT & SAVE */
            again = test_mode ? MENU_ASK_RESTART : MENU_ASK_TEST;
            continue;
        }
        if (state_test_on()) {
            state_test_ran();
        }
        host_quiet_turn();
        sums_frame();
        skip_forced();
        frame_time(host_clock_us() - began);
        frame_took(TOOK_GAME, host_clock_us() - began);
        frame_took(TOOK_LOAD, host_load_us - load_us);
        frame_took(TOOK_DRAW, draw_us);
        view_times(host_clock_us() - began - draw_us, draw_us);
        if (drawn) {
            view_show();
            drawn = 0;
        } else {
            PROF_START(t);
            pace_wait();
            PROF_STOP(PZ_VBLANK, t);
            frame_undrawn();
        }
        diag_at(DIAG_SOUND);
        began = host_clock_us();
        sdl_audio_frame();
        frame_took(TOOK_SOUND, host_clock_us() - began);
        prof_frame();
    }
    diag_at(DIAG_EXIT);
    host_quiet_end();
    host_log("stopped");
#ifdef DOA2_NETPLAY
    save_wait();
    lobby_meet_cut(0);      /* closed in a match: into the file before the goodbye, which takes a moment */
    net_report();
    net_close();
    lobby_meet_end();
#endif
    state_test_report();
    prof_write();
    if (!hidden) {
        pace_report();
    }
    sdl_audio_close();
    snd_close();
    sums_close();
    view_close();
    if (!config_test_run()) {
        diag_stop();
    }
    run_log_close();
    SDL_Quit();
    update_relaunch(argv);
    return 0;
}
