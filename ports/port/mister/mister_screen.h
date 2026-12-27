/*
 * mister_screen.h  How many frames wait between the game and the screen, and the rates of the board's screens
 */

#ifndef MISTER_SCREEN_H
#define MISTER_SCREEN_H

#include <stdint.h>

#define SCREEN_31K (27e6 / (852 * 530))         /* the board's frames a second at 31 kHz: 59.79 */
#define SCREEN_15K (2 * 13.5e6 / (852 * 537))   /* and its fields at 15 kHz: 59.01 */

enum { SCREEN_480P, SCREEN_480I, SCREEN_240P, SCREEN_MODES };

/* the core's word for a mode's timing at hz: periods of 25 MHz added to a line, lines added to a field; *got: the rate
   it gives, *khz: its lines */
uint16_t screen_timing(int mode, double hz, double* got, double* khz);

/* the queue: asked at each frame's end, once the refresh after it has begun */
typedef struct {
    int deep, clear, shallow, slack, rest;      /* frames in a row; frames until the next try */
    int calm, need, given, since;               /* mister_screen.c: frames left; CLEAR now; the last given up, how long ago */
    int patient;                                /* set by the caller, whole frames only: 0, a frame too many costs a refresh once the
                                                   core has kept up; N, a picture where the view cuts, and elsewhere a refresh, but
                                                   only after N frames with one too many */
    unsigned drained, pushed, left, behind[5];  /* for the log: refreshes given up, waits and pictures left out, frames by the
                                                   number behind */
} SCREEN_QUEUE;

enum { SCREEN_GO, SCREEN_WAIT, SCREEN_PUSH, SCREEN_LEAVE };
enum { VIEW_GOES_ON, VIEW_CALM, VIEW_CUT };

/* BEHIND: the frames sent that the screen hasn't taken yet, the one just sent with them. WAITED: the refresh had to be
   waited for. EARLY: at this refresh the core
   had drawn the frame for the next one too, so one less can wait. MS: from the refresh before to the core's end of a frame like this one. FIELDS: each frame is one field,
   and has to come two refreshes after it was begun, on its own lines. CALM: a load, or a part of the fight begins or ends,
   when a picture that stays isn't seen; VIEW_CUT: the view jumps.
   SCREEN_WAIT: one more refresh now, so that a frame less waits. SCREEN_PUSH: the next frame begins at once, the
   refresh after it not waited for. SCREEN_LEAVE: the next frame isn't drawn, but has its refresh */
int screen_queue(SCREEN_QUEUE* q, int behind, int waited, int early, double ms, int fields, int calm);

#endif
