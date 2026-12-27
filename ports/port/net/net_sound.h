/*
 * net_sound.h  The game's sound requests in frames run again: see net_sound.c
 */

#ifndef NET_SOUND_H
#define NET_SOUND_H

#include <stdint.h>

void net_sound_begin(void);             /* a session's start */
void net_sound_back(unsigned live);     /* the game's state put back; live: naomi_frames before that */
void net_sound_shown(void);             /* a frame shown, any way back before it done */
int net_sound_heard(uint32_t request);  /* before a request goes to the driver. 1: it is left out */
void net_sound_report(void);            /* the session's counts, in the log */

#endif
