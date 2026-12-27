/*
 * script.h  A run that repeats (script.c)
 */

#ifndef SCRIPT_H
#define SCRIPT_H

#include <stddef.h>
#include <stdint.h>

#include "naomi_input.h"

void script_open(const char* name);                     /* DOA2_INPUT's file */
void script_read(unsigned frame, HOST_INPUT* in);       /* adds the frame's controls */
int shot_wanted(unsigned frame);                        /* DOA2_SHOTS names it */
void sums_open(void);                                   /* DOA2_SUMS, DOA2_STATE */
int sums_on(void);
void sums_picture(const uint32_t* argb, size_t size);   /* the frame's picture, before sums_frame */
void sums_frame(void);
void sums_close(void);

int skip_forced(void);                                  /* DOA2_SKIP: frames not drawn, whatever the time */

#endif
