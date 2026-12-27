/*
 * mister_front.h  The MiSTer front end: the picture on the Pinedra GPU core (mister_vr2.c, or mister_pinedra.c for its GL core), the sound to
 * /dev/MrAudio (mister_audio.c), the controls (mister_input.c), the clock
 */

#ifndef MISTER_FRONT_H
#define MISTER_FRONT_H

#include <stdint.h>

#include "naomi_input.h"
#include "rd_gl1.h"

uint64_t mister_us(void);                   /* CLOCK_MONOTONIC */
extern int mister_timed;                    /* the frame's parts timed (DOA2_STATS) */

/* the lists drawn by the Pinedra core's OpenGL */
int mister_gl_map(void);                    /* before anything else: the memory it wants at fixed addresses; 0: taken */
int mister_gl_init(void);                   /* 0 without the core's library or context */
void mister_gl_draw(void);                  /* the frame's lists, before rd_begin_frame */
void mister_gl_swap(void);                  /* shown from the next vblank, waited for when vsynced */
int mister_gl_leave(void);                  /* 1: the next frame is not to be drawn, but to have a refresh of its own: */
void mister_gl_left(void);                  /* after it; that refresh waited for */
int mister_gl_vsynced(void);
/* pages outside a match: 640 by 480 of 0x00RRGGBB in rows, shown in place of a frame of the game's, and the refresh waited for */
void mister_gl_page(const uint32_t* rgb);
/* a small picture laid over each frame from now on, its sides powers of 2, 8 to 1024, at most 256 KB; NULL: none. It is copied:
   called again only when it changes */
void mister_gl_over(const uint16_t* argb4444, int width, int height, int x, int y);
int mister_gl_ordered(void);                /* the driver's thread orders the translucent list, on CPU 1 */
void mister_gl_exit(void);

/* the sound: 44.1 kHz from the AICA, stretched a little to keep about three frames queued, out at 48 kHz, made on
   a thread of its own */
void mister_audio_open(void);
void mister_audio_frame(void);
void mister_audio_close(void);
extern uint32_t mister_audio_queued;        /* bytes the FPGA had left before the last frame's */
extern uint32_t mister_audio_dry, mister_audio_dropped;     /* frames it ran dry at, frames dropped */
extern uint32_t mister_audio_make_us;       /* the last frame's sound's making, in its thread's CPU time */
extern uint32_t mister_audio_wait_us;       /* the game's waits for it, from the start */

/* the keyboard's and pads' controls added in; 1 once the player has asked to quit */
void mister_input_read(HOST_INPUT* in);
void mister_input_probe(void);          /* DOA2_PAD_PROBE: the pads' age as the game would read them now, for the profile */
int mister_input_quit(void);
void mister_input_stay(void);                /* that was for the match alone: not again till the buttons are let go */
/* a line for the player on the wrapper's OSD */
void mister_note(const char* text);
/* the wrapper's OSD: Pause chosen there or on a pad's Pause button (1: an odd number of times since the last call) */
enum { MISTER_PAUSE_RUNNING, MISTER_PAUSE_PAUSED, MISTER_PAUSE_NET, MISTER_PAUSE_PAGE };
int mister_pause_asked(void);
void mister_pause_state(unsigned state);
/* the wrapper's help with a core that stands still: it can; the core into its reset (0: no answer); out of it */
int mister_core_can(void);
int mister_core_hold(void);
void mister_core_let_go(void);

void mister_on_cpu1(void);                  /* the calling thread, away from the game's CPU */
int mister_pin(int cpu);                    /* the calling thread on that CPU alone, where DOA2_PIN=1; 1: pinned */
double mister_rate(void);                   /* the game's frames a second: a session's, else doa2.cfg's rate */
void mister_hold(void);                     /* a refresh given up: no frame for it, and none made up after */
void mister_not_late(uint64_t us);          /* a wait that isn't made up by frames left undrawn */
void mister_rate_hold(double hz);           /* a session's: the game's and the analog output's at once, in the mode it is in; 0: the setting's again */
void mister_gl_rate(void);                  /* mister_rate's to the core */
int mister_stopping(void);                  /* a signal asked the program to end */
int mister_test_run(void);                  /* DOA2_FRAMES: a run that must be the same every time */
int config_on(const char* key);             /* 1 on, 0 off, -1 not there */

/* mister_sample.c */
void mister_sample_start(void);
void mister_sample_frame(void);
void mister_sample_end(void);

#endif
