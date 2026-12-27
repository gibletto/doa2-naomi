/*
 * pace_sdl.c  When each frame is shown: a timer at the game's rate, vsync where the display keeps up, and in exclusive
 * full screen the display's own refreshes, or a variable refresh that follows the timer. Late frames go to the log
 *
 * doa2.cfg: rate, vsync, vrr
 */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"
#include "menu_sdl.h"
#include "naomi_host.h"
#include "snd.h"
#include "run_log.h"
#include "view_sdl.h"
#ifdef _WIN32
#include "display_win32.h"
#endif

/* 59.94 Hz: 858 by 525 at 27 MHz */
#define DC_RATE (27000000.0 / (858.0 * 525.0))      /* a run that repeats has it, and the lock to the refreshes */
static double frame_rate = DC_RATE;     /* 0: no waits */
static int fixed_rate;
static double woken_for;    /* the time a wait was for: what it slept past it */
static double next_at;      /* the next frame's time, in performance counter ticks */
static double sync_step;    /* exclusive full screen's (pace_judge): ticks a frame, 0 for frame_rate's */
static int sync_keep;       /* after a stall, the frames kept on the display's refreshes */
static void sync_snap(void);
static double sync_near(double at);

/* after doa2.cfg is read: its rate, and each frame's sound as long */
void pace_init(int free_run, int fixed) {
    fixed_rate = fixed;
    frame_rate = free_run ? 0 : fixed && getenv("DOA2_FPS") == NULL ? DC_RATE : config_rate();
    snd_set_rate(frame_rate);
}

/* a netplay's: called about each half millisecond of a wait, and how much longer (or shorter, below 0) its frames are */
static void (*wait_call)(void);
static double wait_longer;

void pace_net(void (*call)(void), double hz) {
    wait_call = call;
    wait_longer = 0;
    if (hz > 0) {
        frame_rate = hz;
        snd_set_rate(hz);
    }
}

void pace_longer(double part) {
    wait_longer = part;
}

double pace_part(void) {
    return frame_rate > 0 ? wait_longer : 0;
}

/* sleep most of the way, then spin the last 2 ms */
void pace_wait(void) {
    double freq = (double)SDL_GetPerformanceFrequency(), step, now, at;
    if (frame_rate <= 0) {
        return;
    }
    step = (sync_step > 0 ? sync_step : freq / frame_rate) * (1 + wait_longer);
    now = (double)SDL_GetPerformanceCounter();
    if (next_at == 0 || (now > next_at + step * 4 && !sync_keep)) {
        next_at = now;      /* after a stall, don't catch up */
    } else if (now > next_at + step * 4) {
        next_at += floor((now - next_at) / step) * step;
    } else if (now > next_at && wait_longer > 0) {
        next_at = now;      /* netplay, ahead of the other side: what is still owed is dropped */
    }
    sync_snap();
    at = sync_near(next_at);
    if (now < at) {
        woken_for = at;
    }
    while (now < at) {
        double left_ms = (at - now) * 1000 / freq;
        if (wait_call != NULL) {
            static double called;
            if (now - called > freq / 2000) {
                wait_call();
                called = now;
            }
            left_ms = left_ms > 3 ? 3 : left_ms;
        }
        if (left_ms > 2) {
            SDL_Delay((Uint32)(left_ms - 2));
        }
        now = (double)SDL_GetPerformanceCounter();
    }
    if (woken_for != 0) {
        frame_took(TOOK_WAKE, (uint64_t)((now - woken_for) * 1e6 / freq));
        woken_for = 0;
    }
    next_at += step;
}

/* The timer paces every renderer; vsync only times each present to a refresh. A display slower than the game's
   rate (a 50 Hz TV, or 60 Hz for rate = 61) would hold it back, so there vsync is off: from the display's mode, or
   measured, when the frames come late with it on and in time without (a GL driver waits in the next frame's drawing,
   not the present). doa2.cfg's vsync = on or off decides it instead */
enum { VSYNC_TRUSTED, VSYNC_TRIED_OFF, VSYNC_KEPT_OFF, VSYNC_NOT_THE_CAUSE };
static int vsync_on = -1, vsync_trial;
static Uint64 watch_last, watch_with;
static Uint64 watch_gaps[120];
static int watch_frames;

/* Exclusive full screen at the board's rate, with vsync. A display with variable refresh (VRR: G-Sync, FreeSync) on
   follows the timer's rate, each frame shown as it comes. One without shows each frame for a whole number N of
   its refreshes, and against the timer one frame in every few hundred for one more (at 240 Hz, every 3 s): there the
   frames are locked to N refreshes (60.02 Hz at 240.08, 60.00 at 60), each present 2 ms before its refresh by the
   compositor's clock, the sound stretched to match (sdl_audio.c). Locked frames on a VRR display come unevenly (the
   clock means nothing there), so they are only for a display known to be without. Which: doa2.cfg's vrr = on or off,
   else NVIDIA's driver, asked after a second of frames (it says so only for a program presenting), else not known,
   and the timer stays. At another rate the timer paces whichever, and the log says which. The presents themselves
   can't tell: SDL's swapchains queue them, not waiting a refresh each */
enum { SYNC_TIMER, SYNC_ASKING, SYNC_VRR, SYNC_LOCKED, SYNC_NEAR };
static int sync_mode, sync_n, sync_frames, window_frames;
static float sync_hz;
static double sync_lead;    /* ticks before the refresh */

static int vrr_wanted(void) {
    return config_on("vrr");
}

/* the last refresh's time and the period, in performance counter ticks */
static int sync_clock(Uint64* last, Uint64* period) {
#ifdef _WIN32
    return display_vblank(last, period);
#else
    (void)last, (void)period;
    return 0;
#endif
}

static void sync_say(const char* text) {
    static char said[320];
    if (strcmp(said, text) != 0) {
        snprintf(said, sizeof said, "%s", text);
        host_log("%s", text);
    }
}

/* the refreshes' clock is there, and is this display's */
static int near_can(void) {
    Uint64 last, period;
    return sync_hz > 0 && sync_clock(&last, &period) &&
           fabs((double)period * sync_hz / (double)SDL_GetPerformanceFrequency() - 1) <= 0.005;
}

/* In a window, or at a rate the display has no multiple of, the game keeps its own rate; but a present made just as a
   refresh begins is shown now at it, now at the next, a frame long and the next short, for as long as the two
   stay close: for a third of a second each second or three at 240 Hz. So each present goes to the middle of the
   refresh nearest its time, at most half a refresh off, and one frame at a time is shown a refresh longer */
static double sync_near(double at) {
    Uint64 last, period;
    double k;
    if (sync_mode != SYNC_NEAR || !sync_clock(&last, &period)) {
        return at;
    }
    k = floor((at - (double)last) / (double)period);
    return (double)last + (k + 0.5) * (double)period;
}

/* vrr: 1 on, 0 off, -1 not known; how: who says */
static void sync_set(int vrr, const char* how) {
    double freq = (double)SDL_GetPerformanceFrequency();
    char text[320];
    Uint64 last, period;
    sync_mode = SYNC_TIMER, sync_step = 0, sync_keep = 0;
    if (vrr == 1) {
        sync_mode = SYNC_VRR;
        snprintf(text, sizeof text, "pacing: VRR on (%s): the timer at %.2f Hz, the display (%.2f Hz at most) following",
                 how, frame_rate, sync_hz);
    } else if (vrr < 0) {
        snprintf(text, sizeof text, "pacing: VRR not known (%s): the timer at %.2f Hz%s", how, frame_rate,
                 fabs(frame_rate - DC_RATE) > 0.001 ? ""
                 : " (vrr = off locks the frames to the refreshes, for a display without)");
    } else if (fabs(frame_rate - DC_RATE) > 0.001) {
        sync_mode = near_can() ? SYNC_NEAR : SYNC_TIMER;
        snprintf(text, sizeof text, "pacing: no VRR (%s): the timer at %.2f Hz%s", how, frame_rate,
                 sync_mode == SYNC_NEAR ? ", each present in the middle of a refresh" : "");
    } else if (!sync_clock(&last, &period) || fabs(period * sync_hz / freq - 1) > 0.005) {
        snprintf(text, sizeof text, "pacing: no VRR (%s), and no clock of the refreshes: the timer at %.2f Hz", how,
                 frame_rate);
    } else {
        double now = (double)SDL_GetPerformanceCounter();
        sync_mode = SYNC_LOCKED, sync_keep = 1;
        sync_step = sync_n * (double)period;
        sync_lead = freq * 0.002 < period / 2.0 ? freq * 0.002 : period / 2.0;
        next_at = (double)last + ceil((now - (double)last) / (double)period) * (double)period - sync_lead;
        snprintf(text, sizeof text, "pacing: no VRR (%s): locked to %d refreshes of %.2f Hz a frame, %.3f Hz, each "
                 "present %.1f ms before its refresh; the sound stretched to match", how, sync_n,
                 freq / (double)period, freq / sync_step, sync_lead * 1000 / freq);
    }
    sync_say(text);
}

void pace_judge(void) {
    SDL_Window* w = view_window();
    const SDL_DisplayMode* m = w != NULL ? SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(w)) : NULL;
    int vrr = vrr_wanted();
    window_frames = 0;
    sync_hz = m != NULL ? m->refresh_rate : 0;
    sync_mode = SYNC_TIMER, sync_step = 0, sync_keep = 0, sync_frames = 0;
    if (frame_rate <= 0 || vsync_on != 1 || view_renderer() == NULL || fullscreen_kind() != FULL_EXCLUSIVE || sync_hz <= 0 ||
        (sync_n = (int)(sync_hz / DC_RATE + 0.5)) < 1) {
        char text[100];
        if (frame_rate > 0 && vsync_on == 1 && view_renderer() != NULL && vrr != 1 && near_can()) {
            sync_mode = SYNC_NEAR;
            window_frames = vrr < 0;
        }
        snprintf(text, sizeof text, "pacing: the timer at %.2f Hz%s", frame_rate,
                 sync_mode == SYNC_NEAR ? ", each present in the middle of a refresh" : "");
        sync_say(text);
        return;
    }
    if (vrr >= 0) {
        sync_set(vrr, "doa2.cfg's vrr");
        return;
    }
    sync_mode = SYNC_ASKING;    /* the timer meanwhile */
    sync_frames = 0;
}

/* after each present: NVIDIA's driver asked, a second into exclusive full screen, and if it didn't say yes, once more
   ten seconds in (a mode just switched to may not have its variable refresh yet); the log has its bits. Its "on" is
   for presents it sees as the program's own, Direct3D's: with Vulkan's or OpenGL's it said off on a display whose
   own readout showed its refresh following the game. So there its "off" is not known (the timer, unlocked), unless
   the display is in VRR mode, which in exclusive full screen only this program's presents can have made it */
static void sync_presented(void) {
#ifdef _WIN32
    /* in a window, for the log only: the driver says that the display is in its VRR mode while another program is in front
       too, so that isn't this game's rate followed. Once, a second in, as the question can take two frames */
    if (window_frames > 0 && ++window_frames == 60) {
        unsigned bits = 0;
        int vrr = display_vrr(SDL_GetPointerProperty(SDL_GetWindowProperties(view_window()), SDL_PROP_WINDOW_WIN32_HWND_POINTER,
                                                     NULL), &bits);
        window_frames = 0;
        host_log("pacing: in a window; the display's VRR mode: %s", vrr < 0 ? "not known (no NVIDIA driver to ask)" : bits & 16 ? "on"
                 : bits & 2 ? "off, though it can" : "off");
    }
#endif
    if (sync_mode == SYNC_ASKING ? ++sync_frames < 60 : sync_frames <= 0 || ++sync_frames != 600) {
        return;
    }
#ifdef _WIN32
    {
        const char* api = view_api();
        int seen = strcmp(api, "direct3d12") == 0;
        unsigned bits = 0;
        int vrr = display_vrr(SDL_GetPointerProperty(SDL_GetWindowProperties(view_window()), SDL_PROP_WINDOW_WIN32_HWND_POINTER,
                                                     NULL), &bits);
        int asked = vrr >= 0;
        char how[240];
        snprintf(how, sizeof how, "NVIDIA's driver: on %s, possible %s, requested %s, indicator %s, display in VRR %s%s%s%s",
                 bits & 1 ? "yes" : "no", bits & 2 ? "yes" : "no", bits & 4 ? "yes" : "no", bits & 8 ? "yes" : "no",
                 bits & 16 ? "yes" : "no", vrr == 0 && !(bits & 16) && !seen ? "; it may not see " : "",
                 vrr == 0 && !(bits & 16) && !seen ? api : "",
                 vrr == 0 && !(bits & 16) && !seen ? "'s presents: the display's own refresh readout tells" : "");
        if (vrr == 0 && (bits & 16)) {
            vrr = 1;
        } else if (vrr == 0 && !seen) {
            vrr = -1;
        }
        if (vrr == 1 && sync_mode == SYNC_VRR) {
            return;
        }
        sync_set(vrr, asked ? how : "no NVIDIA driver to ask");
        sync_frames = asked && vrr != 1 && sync_frames < 600 ? sync_frames : 0;
    }
#else
    sync_set(-1, "nothing to ask");
    sync_frames = 0;
#endif
}

/* the frame's time on the refreshes' clock: the refresh nearest it, less its lead */
static void sync_snap(void) {
    Uint64 last, period;
    if (sync_mode == SYNC_LOCKED && sync_clock(&last, &period)) {
        double k = floor((next_at + sync_lead - (double)last) / (double)period + 0.5);
        next_at = (double)last + k * (double)period - sync_lead;
    }
}

static void set_vsync(void) {
    const SDL_DisplayMode* m = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(view_window()));
    float hz = m != NULL ? m->refresh_rate : 0;
    int off = vsync_trial == VSYNC_TRIED_OFF || vsync_trial == VSYNC_KEPT_OFF;
    int on = config_on("vsync") >= 0 ? config_on("vsync")
                                      : !off && frame_rate > 0 && !(hz > 0 && hz < frame_rate - 0.05);
    if (on != vsync_on) {
        if (!SDL_SetRenderVSync(view_renderer(), on)) {
            host_log("pacing: vsync not set (%s)", SDL_GetError());
        }
        vsync_on = on;
        watch_frames = 0, watch_last = 0;
        host_log("pacing: a timer at %.2f Hz, vsync %s (the display at %.2f Hz%s)", frame_rate, on ? "on" : "off", hz,
                 vsync_trial == VSYNC_TRIED_OFF   ? "; frames late with it on: tried off"
                 : vsync_trial == VSYNC_KEPT_OFF  ? "; in time only with it off"
                 : vsync_trial == VSYNC_NOT_THE_CAUSE ? "; as late with it off" : "");
    }
    pace_judge();
}

static int by_size(const void* a, const void* b) {
    Uint64 x = *(const Uint64*)a, y = *(const Uint64*)b;
    return x < y ? -1 : x > y;
}

/* each frame: the middle interval of 120, late by 3% with vsync on, tries it off for 120 more; kept off when that
   is in time, and on again, not tried again, when not */
static void watch_vsync(void) {
    Uint64 now = SDL_GetPerformanceCounter(), step, mid;
    sync_presented();
    if (frame_rate <= 0 || vsync_trial == VSYNC_KEPT_OFF || vsync_trial == VSYNC_NOT_THE_CAUSE ||
        sync_mode == SYNC_LOCKED || config_on("vsync") >= 0) {
        watch_frames = 0, watch_last = 0;
        return;
    }
    if (watch_last != 0) {
        watch_gaps[watch_frames++] = now - watch_last;
    }
    watch_last = now;
    if (watch_frames < 120) {
        return;
    }
    watch_frames = 0;
    qsort(watch_gaps, 120, sizeof *watch_gaps, by_size);
    mid = watch_gaps[60];
    step = (Uint64)(SDL_GetPerformanceFrequency() / frame_rate);
    if (vsync_trial == VSYNC_TRUSTED && vsync_on == 1 && mid > step * 103 / 100 && sync_hz < 1.5 * frame_rate) {
        watch_with = mid;
        vsync_trial = VSYNC_TRIED_OFF;
        set_vsync();
    } else if (vsync_trial == VSYNC_TRIED_OFF) {
        vsync_trial = mid < watch_with * 97 / 100 ? VSYNC_KEPT_OFF : VSYNC_NOT_THE_CAUSE;
        if (vsync_trial == VSYNC_KEPT_OFF) {
            host_log("pacing: vsync kept off, the frames in time without it");
        }
        set_vsync();
    }
}

/* the menu's RATE, VSYNC and VRR, at once: doa2.cfg's rate (not a test run's), then vsync and the pacing judged again */
void pacing_changed(void) {
    if (frame_rate > 0 && !fixed_rate) {
        frame_rate = config_rate();
        snd_set_rate(frame_rate);
    }
    vsync_on = -1;
    pace_display();
}

void pace_display(void) {
    if (view_renderer() != NULL) {
        vsync_trial = VSYNC_TRUSTED;
        set_vsync();
    }
}

/* it has no vsync set yet */
void pace_renderer(void) {
    vsync_on = -1;
    set_vsync();
}

int vsync_now(void) {
    return vsync_on;
}

int vrr_now(void) {
    return sync_mode == SYNC_VRR ? 1 : sync_mode == SYNC_LOCKED ? 0 : -1;
}

/* Late frames: a gap from the last present over 1.5 of the game's frames. A line for each minute that had one,
   and the run's summary at the exit */
enum { HELD = 16 };
static struct {
    Uint64 last, minute_at, played;
    unsigned frames, late, worst_at, minute_late, minute_worst_at;
    double worst_ms, minute_worst_ms;
    Uint64 vblank;                  /* the refresh before the last present */
    unsigned undrawn, undrawn_all, held[HELD], uneven, off[5];       /* off: how far from a frame's time the presents were apart */
} run;

static uint64_t took[TOOK_COUNT];
static Uint64 said_at;
static unsigned unsaid;

void frame_took(int part, uint64_t us) {
    took[part] += us;
}

void frame_undrawn(void) {
    run.undrawn++, run.undrawn_all++;
}

/* a late frame's line, one a second at most */
static void say_late(Uint64 now, double ms) {
    double t[TOOK_COUNT], other = ms;
    char more[40] = "", left[60] = "";
    int i;
    if (said_at != 0 && (double)(now - said_at) < (double)SDL_GetPerformanceFrequency()) {
        unsaid++;
        return;
    }
    for (i = 0; i < TOOK_COUNT; i++) {
        t[i] = took[i] / 1000.0;
    }
    t[TOOK_GAME] -= t[TOOK_LOAD] + t[TOOK_DRAW];
    for (i = 0; i < TOOK_COUNT; i++) {
        other -= t[i];
    }
    if (unsaid != 0) {
        snprintf(more, sizeof more, " (%u more since the last line)", unsaid);
    }
    if (run.undrawn != 0) {
        snprintf(left, sizeof left, "; the game itself left %u out", run.undrawn);
    }
    /* what is left over is the wait for the frame's time, and whatever kept the program from running */
    host_detail("late: %.1f ms: game %.1f, load %.1f, draw %.1f, present %.1f, sound %.1f, woken late %.1f, the rest %.1f%s%s", ms,
             t[TOOK_GAME], t[TOOK_LOAD], t[TOOK_DRAW], t[TOOK_PRESENT], t[TOOK_SOUND], t[TOOK_WAKE], other, left, more);
    said_at = now, unsaid = 0;
}

/* how many refreshes the last frame was on the screen for, by the clock of the presents */
static void count_held(Uint64 now) {
    Uint64 last, period;
    if (!near_can() || !sync_clock(&last, &period)) {
        run.vblank = 0;
        return;
    }
    while (last > now) {
        last -= period;
    }
    last += (now - last) / period * period;
    if (run.vblank != 0 && run.last != 0) {
        unsigned n = (unsigned)((double)(last - run.vblank) / (double)period + 0.5);
        double fair = sync_hz / frame_rate;
        run.held[n < HELD ? n : HELD - 1]++;
        run.uneven += n + 0.001 < floor(fair) || n > ceil(fair);
    }
    run.vblank = last;
}

/* a menu, a pause or a restart: the gap after it isn't a late frame */
void pace_idle(void) {
    run.last = 0;
}

static void frames_mark(Uint64 now) {
    double freq = (double)SDL_GetPerformanceFrequency();
    if (frame_rate > 0) {
        count_held(now);
    }
    if (run.last != 0) {
        double ms = (double)(now - run.last) * 1000.0 / freq;
        run.played += now - run.last;
        run.frames++;
        if (frame_rate > 0) {
            double by = fabs(ms - 1000.0 / frame_rate);
            run.off[by <= 1 ? 0 : by <= 2 ? 1 : by <= 4 ? 2 : by <= 8 ? 3 : 4]++;
        }
        if (frame_rate > 0 && ms > 1.5 * 1000.0 / frame_rate && run.frames > 60) {     /* not the start's first second */
            run.late++, run.minute_late++;
            say_late(now, ms);
            if (ms > run.worst_ms) {
                run.worst_ms = ms, run.worst_at = naomi_frames();
            }
            if (ms > run.minute_worst_ms) {
                run.minute_worst_ms = ms, run.minute_worst_at = naomi_frames();
            }
        }
    }
    run.last = now;
    memset(took, 0, sizeof took);
    run.undrawn = 0;
    if (run.minute_at == 0) {
        run.minute_at = now;
        cpu_busy();
    } else if ((double)(now - run.minute_at) >= 60.0 * freq) {
        if (run.minute_late != 0) {
            host_detail("frames: %u late in the last minute, the worst %.1f ms at frame %u; the computer %d%% busy", run.minute_late,
                     run.minute_worst_ms, run.minute_worst_at, cpu_busy());
        } else {
            cpu_busy();
        }
        run.minute_late = 0, run.minute_worst_ms = 0, run.minute_at = now;
    }
}

void pace_report(void) {
    double s = (double)run.played / (double)SDL_GetPerformanceFrequency();
    char worst[80] = "", held[400] = "";
    size_t n = 0;
    int i;
    for (i = 0; i < HELD; i++) {
        if (run.held[i] != 0) {
            n += (size_t)snprintf(held + n, sizeof held - n, "%s%s%d: %u", n != 0 ? ", " : "", i == HELD - 1 ? "over " : "",
                                  i == HELD - 1 ? i - 1 : i, run.held[i]);
        }
    }
    host_detail("exit: presents apart, off a frame's time by up to 1 ms: %u, 2: %u, 4: %u, 8: %u, more: %u", run.off[0], run.off[1],
             run.off[2], run.off[3], run.off[4]);
    if (n != 0) {
        host_detail("exit: refreshes of %.2f Hz a frame was held for: %s; %u uneven", sync_hz, held, run.uneven);
    }
    if (run.undrawn_all != 0) {
        host_detail("exit: %u frames the game itself left undrawn", run.undrawn_all);
    }
    if (run.late != 0) {
        snprintf(worst, sizeof worst, " (the worst %.1f ms at frame %u)", run.worst_ms, run.worst_at);
    }
    host_log("exit: played %d:%02d, %u frames shown, %.2f a second, %u late%s", (int)s / 60, (int)s % 60, run.frames,
             s > 0 ? run.frames / s : 0.0, run.late, worst);
}

void pace_presented(void) {
    frames_mark(SDL_GetPerformanceCounter());
    watch_vsync();
}
