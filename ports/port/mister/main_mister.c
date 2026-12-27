/*
 * main_mister.c  The MiSTer front end: the game on the DE10-Nano's Cortex-A9, drawn by the Pinedra GPU core
 * (mister_vr2.c), its sound to /dev/MrAudio
 *
 *   doa2 [the MAME set: doa2m.zip or doa2m.7z, or the folder it is in]
 *
 * DOA2_HIDDEN=1      no GPU: drawn by rd_soft, for tests
 * DOA2_SNDTHREAD=1   hidden: the sound made on its own thread all the same, as in a run with the core
 * DOA2_HUNT=file     a scene by a script that waits on the game: hunt.c
 * DOA2_STATS=n       a line with the frame's parts each n frames
 * DOA2_REFRESH=hz    hidden, paced as by a screen with so many refreshes a second
 * DOA2_SAVE=folder   where the backup and doa2.cfg are kept (""; they aren't; not set: the folder it starts in)
 * the runs that repeat: script.c; the pictures are saved as BMPs
 */

#define _GNU_SOURCE
#include <errno.h>
#include <sched.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <unistd.h>

#include "config.h"
#include "diag.h"
#include "menu_font.h"
#include "mister_front.h"
#include "mister_set.h"
#include "naomi_host.h"
#include "prof.h"
#include "rd.h"
#include "script.h"
#include "hunt.h"
#include "snd.h"
#include "state.h"
#ifdef DOA2_NETPLAY
#include "mister_net.h"
#include "lobby.h"
#include "net_play.h"
#define NETPLAY "netplay on"        /* package.sh looks for it */
#else
#define NETPLAY "netplay off"
#endif

/* the exit's status: what the wrapper tells the player (tools/mister/agpl/wrapper) */
enum { EXIT_DONE, EXIT_NO_SET = 11, EXIT_NO_GPU = 12, EXIT_ERROR = 13 };

void rd_end_frame(uint32_t* frame, int pitch);

#define DEV_BOARD 0x0D000000u       /* where the game looks for a development board, and then starts its test menu */

int mister_timed;

static HOST_INPUT input;
static uint32_t picture[RD_WIDTH * RD_HEIGHT];
static int gl_on, test_run, presented;
static volatile sig_atomic_t stopping;
static uint64_t draw_us, swap_us;
static unsigned skipped;
static int player;              /* not a test's run nor a script's */
static int test_mode;           /* the game runs its test menu */
enum { PLAYS, STOPS, STANDS };  /* the pause. STOPS: a last frame, with PAUSED over it */
static int pause_now, stopped_on;

const HOST_INPUT* host_input(void) {
    return &input;
}

uint64_t mister_us(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000u + (uint64_t)t.tv_nsec / 1000u;
}

const char* host_save_path(const char* name) {
    static char path[1100];
    const char* folder = getenv("DOA2_SAVE");
#ifdef DOA2_NETPLAY
    if (net_play() && strcmp(name, "backup.bin") == 0) {
        return NULL;            /* both sides from the game's defaults */
    }
#endif
    if (folder != NULL && folder[0] == '\0') {
        return NULL;
    }
    snprintf(path, sizeof path, "%s/%s", folder != NULL ? folder : ".", name);
    return path;
}

int config_on(const char* key) {
    const char* v = config_get(key);
    if (v == NULL) {
        return -1;
    }
    return !(strcasecmp(v, "off") == 0 || strcasecmp(v, "no") == 0 || strcasecmp(v, "false") == 0 || strcmp(v, "0") == 0);
}

int mister_test_run(void) {
    return test_run;
}

static double rate_held;        /* a session's, before the setting */

/* the game's frames a second: doa2.cfg's rate, the board's 59.79 where it has none. The screen's mode stays, 15 kHz or 31 */
double mister_rate(void) {
    static double rate;
    if (rate == 0) {
        rate = config_rate();
    }
    return rate_held != 0 ? rate_held : rate;
}

void mister_rate_hold(double hz) {
    rate_held = hz;
    if (gl_on) {
        mister_gl_rate();
    }
}

int mister_pin(int cpu) {
    const char* v = getenv("DOA2_PIN");
    cpu_set_t set;
    if (v == NULL || atoi(v) == 0) {
        return 0;
    }
    CPU_ZERO(&set);
    CPU_SET(cpu, &set);
    return sched_setaffinity(0, sizeof set, &set) == 0;
}

/* ahead of the ordinary tasks on its CPU; a thread it starts isn't, unless it asks */
static void game_priority(void) {
#ifndef SCHED_RESET_ON_FORK
#define SCHED_RESET_ON_FORK 0x40000000
#endif
    struct sched_param sp;
    sp.sched_priority = 10;
    if (sched_setscheduler(0, SCHED_FIFO | SCHED_RESET_ON_FORK, &sp) != 0) {
        host_log("the game's thread not SCHED_FIFO: %s", strerror(errno));
    }
    mister_pin(0);
}

int mister_stopping(void) {
    return stopping;
}

void mister_on_cpu1(void) {
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(1, &set);
    sched_setaffinity(0, sizeof set, &set);
}

static void on_signal(int sig) {
    (void)sig;
    stopping = 1;
}

/* ---- the picture ---- */

static void put16(uint8_t* p, unsigned v) {
    p[0] = (uint8_t)v, p[1] = (uint8_t)(v >> 8);
}

static void save_picture(const uint32_t* px, const char* kind, unsigned no) {
    char name[1100];
    const char* folder = getenv("DOA2_OUT");
    uint8_t h[54] = { 'B', 'M' };
    FILE* f;
    int y;
    snprintf(name, sizeof name, "%s/%s%06u.bmp", folder != NULL ? folder : ".", kind, no);
    f = fopen(name, "wb");
    if (f == NULL) {
        host_log("%s: %s", name, strerror(errno));
        return;
    }
    put16(h + 2, (54 + sizeof picture) & 0xFFFF), put16(h + 4, (54 + sizeof picture) >> 16);
    h[10] = 54, h[14] = 40, h[26] = 1, h[28] = 32;
    put16(h + 18, RD_WIDTH), put16(h + 22, RD_HEIGHT);
    fwrite(h, 1, sizeof h, f);
    for (y = RD_HEIGHT - 1; y >= 0; y--) {
        fwrite(&px[y * RD_WIDTH], 4, RD_WIDTH, f);
    }
    fclose(f);
}

#ifdef DOA2_NETPLAY
void mister_page_kept(const uint32_t* px) {
    static unsigned n;
    save_picture(px, "page_", ++n);
}
#endif

void host_present(void) {
    uint64_t t0;
    if (rd_discard) {
        return;
    }
    presented = 1;
    stopped_on = 1;
    if (!gl_on) {
        rd_end_frame(picture, RD_WIDTH);
        if (pause_now != PLAYS) {
            menu_paused(picture, RD_WIDTH, RD_HEIGHT);
        }
        if (sums_on()) {
            sums_picture(picture, sizeof picture);
        }
        if (shot_wanted(naomi_frames())) {
            save_picture(picture, "f", naomi_frames());
        }
        return;
    }
    t0 = mister_timed ? mister_us() : 0;
    mister_gl_draw();
    if (mister_timed) {
        uint64_t t1 = mister_us();
        draw_us += t1 - t0;
        t0 = t1;
    }
    PROF_START(t);
#ifdef DOA2_NETPLAY
    net_poll();         /* the other side's packets on either side of the wait for the refresh, not a frame later */
#endif
    mister_gl_swap();
#ifdef DOA2_NETPLAY
    net_poll();
#endif
    PROF_STOP(PZ_GPU_WAIT, t);
    if (mister_timed) {
        swap_us += mister_us() - t0;
    }
}

/* ---- the run ---- */

/* the next frame's start waited for, where the core's vblank doesn't pace it */
static void pace(void) {
    static uint64_t next;
    static double at;
    const char* fake = getenv("DOA2_REFRESH");
    uint64_t now = mister_us();
    double step = 1e6 / (fake != NULL ? atof(fake) : mister_rate());
    if ((test_run && fake == NULL) || mister_gl_vsynced()) {
        return;
    }
    at = at == 0 || (double)now > at + 100000 ? (double)now : at + step;
    if (fake != NULL && at < (double)now) {
        at += step * (int)(((double)now - at) / step);      /* late: at once, and the next at the refresh after */
    }
    next = (uint64_t)at;
    if (next > now) {
        struct timespec t;
        t.tv_sec = (time_t)(next / 1000000u), t.tv_nsec = (long)(next % 1000000u) * 1000;
        while (clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &t, NULL) == EINTR) {
        }
    }
}

static uint64_t due;        /* when the frame before was to be done */

/* rd_discard set for the next frame where the game is behind its rate: up to two in a row aren't drawn, so that it
   plays at its speed */
static void skip_frames(void) {
    static int in_row, on = -1;
    int64_t step = (int64_t)(1e6 / mister_rate()), behind;
    uint64_t now = mister_us();
    if (on < 0) {
        on = config_on("frameskip") != 0 && !test_run;
    }
    if (skip_forced() || !on) {
        return;
    }
    /* against one time due, not each frame's length added up: there a late frame counted, the few ms the next ones made
       up didn't, and frames went undrawn with nothing to make up. A little late is on time, as the screen's rate isn't
       quite the game's; after a pause or a load it begins again */
    due = due == 0 || (int64_t)(now - due) > 8 * step ? now : due + (uint64_t)step;
    behind = (int64_t)(now - due);
#ifdef DOA2_NETPLAY
    if (net_wait_free()) {
        behind = 0;     /* ahead of the other side: what it made up would put it further ahead */
    }
#endif
    if (behind < step / 8 || behind > 3 * step) {
        behind = behind < step / 8 ? 0 : 3 * step;
        due = now - (uint64_t)behind;
    }
    /* a whole refresh lost, or nearly: with less the next swap comes back at once, and an undrawn frame would be one too many */
    rd_discard = behind > step * 7 / 8 && in_row < 2;
    in_row = rd_discard ? in_row + 1 : 0;
    skipped += (unsigned)rd_discard;
}

void mister_not_late(uint64_t us) {
    due += due != 0 ? us : 0;
}

/* The swap waits for the refresh after the last one it saw. A wait by the clock lets one go by unseen, and the next
   swap comes back at once: the frame held would be made up. So the refresh is waited for as the swap does */
void mister_hold(void) {
    if (mister_gl_vsynced()) {
        mister_gl_left();
    } else {
        pace();
    }
    mister_not_late((uint64_t)(1e6 / mister_rate()));
}

/* a picture left out for the frames that wait for the screen (mister_screen.h): once a frame has run */
static void leave_out(void) {
    static int left;
    if (left) {
        mister_gl_left();
        rd_discard = rd_discard && config_on("frameskip") != 0 && !test_run;     /* skip_frames' word on the next */
        left = 0;
    }
    if (mister_gl_leave()) {
        rd_discard = left = 1;
    }
}

static void stats(uint64_t took, unsigned every) {
    static uint64_t sum, most;
    static unsigned n, late;
    sum += took;
    most = took > most ? took : most;
    late += took > FRAME_US + FRAME_US / 2;
    if (++n == every) {
        const RD_GL1_STATS* s = &rd_gl1_stats;
        host_log("%u frames: %.1f ms each, %.1f at most, %u late, %u not drawn; drawing %.1f, swap %.1f; the last %d triangles, %d "
                 "batches, %d uploads; sound %u us, %u bytes queued, %u dry", n, sum / 1e3 / n, most / 1e3, late, skipped,
                 draw_us / 1e3 / n, swap_us / 1e3 / n, s->tris, s->batches, s->uploads, mister_audio_make_us,
                 mister_audio_queued, mister_audio_dry);
        sum = most = draw_us = swap_us = 0;
        n = late = skipped = 0;
    }
}

/* ---- the pause ---- */

static void pause_picture(int on) {
    enum { OVER_W = 1024, OVER_H = 64, SCALE = 4, TALL = 14 * SCALE, WORD = (6 * 6 - 1) * SCALE };
    static uint32_t px[RD_WIDTH * TALL];
    static uint16_t out[OVER_W * OVER_H];
    int x, y;
    if (!on) {
        mister_gl_over(NULL, 0, 0, 0, 0);
        return;
    }
    memset(px, 0, sizeof px);
    menu_text(px, RD_WIDTH, TALL, (RD_WIDTH - WORD) / 2, (TALL - 7 * SCALE) / 2, "PAUSED", 0xFFFFFFFFu, SCALE);
    for (y = 0; y < TALL; y++) {
        for (x = 0; x < RD_WIDTH; x++) {
            out[y * OVER_W + x] = px[y * RD_WIDTH + x] != 0 ? 0xFFFF : 0xC000;
        }
    }
    mister_gl_over(out, OVER_W, OVER_H, 0, (RD_HEIGHT - TALL) / 2);
}

static void pause_end(void) {
    if (pause_now != PLAYS) {
        pause_now = PLAYS;
        pause_picture(0);
    }
}

/* the OSD's Pause and a pad's: the game stops with PAUSED over its picture and goes on at the next. 1: it stands */
static int paused(void) {
    if (mister_pause_asked()) {
        if (pause_now == PLAYS) {
            pause_now = STOPS, stopped_on = 0;
            pause_picture(1);
        } else {
            pause_end();
        }
    }
    if (pause_now == STOPS && stopped_on) {
        pause_now = STANDS;
    }
    mister_pause_state(pause_now != PLAYS ? MISTER_PAUSE_PAUSED : MISTER_PAUSE_RUNNING);
#ifdef DOA2_NETPLAY
    if (pause_now == STANDS && mister_keys_shot()) {
        mister_page_kept(picture);
    }
#endif
    return pause_now == STANDS;
}

#ifdef DOA2_NETPLAY
/* online, or on a page of the port's: none */
static void no_pause(int state) {
    mister_pause_asked();
    pause_end();
    mister_pause_state((unsigned)state);
}
#endif

/* the arcade's own start-up, with its half minute's check of the I/O board, is left out for a player unless doa2.cfg has
   startup = full; DOA2_STARTUP=full or skip decides for a test */
static int startup_skipped(int player) {
    const char* e = getenv("DOA2_STARTUP");
    const char* v = e != NULL ? e : config_get("startup");
    if (e == NULL && !player) {
        return 0;
    }
    return v == NULL || strcasecmp(v, "full") != 0;
}

static int online(void) {
#ifdef DOA2_NETPLAY
    return net_play();
#else
    return 0;
#endif
}

/* the start's own settings, which each restart puts back: a player's free play, and the test menu, for which the game ends
   where it asks for the board's */
static void begin_settings(int test) {
    host_freeplay = getenv("DOA2_FREEPLAY") != NULL || (player && config_freeplay());
    host_skip_startup = startup_skipped(player && !test);
    host_test_menu = player && !online();
}

/* the game from its beginning, or in its test menu */
static const char* game_again(int test) {
    const char* error;
    pause_end();
    error = naomi_board_restart();
    begin_settings(test);
    if (error == NULL && test) {
        strcpy((char*)(uintptr_t)DEV_BOARD, "TECMO,LTD.");
    }
    test_mode = test;
    host_log("the game starts again%s", test ? ", in its test menu" : "");
    return error;
}

#ifdef DOA2_NETPLAY
/* Start and Coin held in a player's session leaves that, not the program (mister_net_turn) */
static int quit_asked(void) {
    return mister_input_quit() && !(player && net_play());
}

/* The program ends, first of all: once MiSTer has loaded another core the kit gives it three seconds. The player's files, then
   why the match is over. Also when it ends from anywhere: a stopped core does that from mister_vr2.c or from the kit */
static void match_cut(void) {
    save_wait();
    lobby_meet_cut(!stopping && !quit_asked());
}

static void end_anywhere(void) {
    match_cut();
    net_goodbye();
}

static char own_country[8];     /* DOA2_COUNTRY as the run began, and a player's own again after a session */

const char* mister_game_again(void) {
    const char* error = game_again(0);
    if (net_play()) {
        mister_net_settings();
        return error;
    }
    if (own_country[0] != 0) {
        setenv("DOA2_COUNTRY", own_country, 1);
    } else {
        unsetenv("DOA2_COUNTRY");
    }
    return error;
}
#else
#define quit_asked mister_input_quit
#endif

/* the ARM's clock, for the profile */
static void note_clock(void) {
    char text[40] = "";
    FILE* f = fopen("/sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq", "r");
    int khz = 0;
    if (f != NULL) {
        if (fscanf(f, "%d", &khz) == 1) {
            snprintf(text, sizeof text, "%d MHz", khz / 1000);
            prof_note("ARM", text);
        }
        fclose(f);
    }
}

int main(int argc, char** argv) {
    int hidden = getenv("DOA2_HIDDEN") != NULL, scripted = getenv("DOA2_INPUT") != NULL, hunting;
    int sound = !hidden || (getenv("DOA2_SNDTHREAD") != NULL && atoi(getenv("DOA2_SNDTHREAD")) != 0);
    unsigned limit = getenv("DOA2_FRAMES") != NULL ? (unsigned)atoi(getenv("DOA2_FRAMES")) : 0;
    unsigned every = getenv("DOA2_STATS") != NULL ? (unsigned)atoi(getenv("DOA2_STATS")) : 0;
    const char* error;
#ifdef DOA2_NETPLAY
    mister_net_args(&argc, &argv);
#endif
    host_log("Dead or Alive 2, %s, %s", DOA2_BUILD, NETPLAY);
    test_run = limit != 0 || getenv("DOA2_HUNT") != NULL;
    mister_timed = every != 0;
    if (scripted) {
        script_open(getenv("DOA2_INPUT"));
    }
    sums_open();
    signal(SIGINT, on_signal);
    signal(SIGTERM, on_signal);
    diag_catch();
    player = !test_run && !scripted && !sums_on();
    begin_settings(0);
    if (!hidden && !mister_gl_map()) {
        return EXIT_NO_GPU;
    }
    /* the game's RAM is taken first, before the driver's library */
    error = naomi_board_start(&arc_program, argc > 1 ? argv[1] : ".");
    if (error != NULL) {
        host_log("%s", error);
        mister_note(error);
        return EXIT_NO_SET;
    }
    hunting = hunt_init(0);
    if (!hidden) {
        if (!mister_gl_init()) {
            return EXIT_NO_GPU;
        }
        gl_on = 1;
        game_priority();
    }
    if (sound) {
        mister_audio_open();
    }
#ifdef DOA2_NETPLAY
    atexit(end_anywhere);
    snprintf(own_country, sizeof own_country, "%s", getenv("DOA2_COUNTRY") != NULL ? getenv("DOA2_COUNTRY") : "");
    if (net_play()) {
        /* the other side found and the settings agreed, then the game from its beginning with those */
        int found = mister_net_connect();
        if (!found && player) {
            mister_net_end();
        }
        error = found || player ? mister_game_again() : "no netplay";
        if (error != NULL) {
            host_log("%s", error);
            stopping = 1;
        }
    }
#endif
    mister_sample_start();
    prof_init();
    prof_note("renderer", gl_on ? "Pinedra's core" : "soft");
    note_clock();
    while (!stopping && !quit_asked() && (limit == 0 || naomi_frames() < limit)) {
        uint64_t t0 = mister_us();
#ifdef DOA2_NETPLAY
        if (player) {
            int turn = mister_net_turn();
            if (turn != 0) {
                no_pause(MISTER_PAUSE_PAGE);
                mister_set_turn(1, 0);
                stopping |= turn < 0;
                continue;
            }
        }
        if (player && net_play()) {
            no_pause(MISTER_PAUSE_NET);
        } else
#endif
        if (player && mister_set_turn(0, test_mode)) {
            stopping |= game_again(1) != NULL;
            continue;
        } else
        if (player && paused()) {
            host_quiet_end();
            HOST_INPUT unused = { 0 };
            mister_input_read(&unused);         /* for Pause again, or to quit */
            usleep(FRAME_US);
            continue;
        }
        memset(&input, 0, sizeof input);
        mister_input_probe();
        if (hunting) {
            stopping |= hunt_frame(&input, naomi_frames());
        } else if (scripted) {
            script_read(naomi_frames() + 1, &input);
        } else if (!hidden || getenv("DOA2_KEYS") != NULL) {
            mister_input_read(&input);
        }
        if (state_test_on()) {
            state_test_frame(&input);
        }
#ifdef DOA2_NETPLAY
        if (net_play()) {
            if (!mister_net_frame(&input, scripted)) {
                if (net_over() && !player) {
                    break;
                }
                continue;
            }
        } else
#endif
        if (!naomi_run_frame()) {       /* the Test button, or the test menu's end */
            if (player && game_again(!test_mode) == NULL) {
                continue;
            }
            break;
        }
        if (state_test_on()) {
            state_test_ran();
        }
        host_quiet_turn();
        sums_frame();
        skip_frames();
        leave_out();
        if (!sound) {
            const int16_t* s;
            snd_frame(&s);
            pace();
        } else {
            mister_audio_frame();
            PROF_START(t);
            pace();
            PROF_STOP(PZ_VBLANK, t);
        }
        prof_frame();
        mister_sample_frame();
        if (every != 0) {
            stats(mister_us() - t0, every);
        }
    }
    host_quiet_end();
#ifdef DOA2_NETPLAY
    match_cut();
#endif
    state_test_report();
    mister_sample_end();
    prof_write();
    host_log("stopped%s", presented ? "" : " with nothing drawn");
    sums_close();
#ifdef DOA2_NETPLAY
    mister_net_end();
    lobby_meet_end();
#endif
    if (sound) {
        mister_audio_close();
    }
    if (!hidden) {
        mister_gl_exit();
    }
    snd_close();
    return EXIT_DONE;
}
