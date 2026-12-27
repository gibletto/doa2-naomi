/*
 * hunt.h  A scripted run for comparing a fight with an emulator (hunt.c)
 */

#ifndef HUNT_H
#define HUNT_H

#include "naomi_input.h"

int hunt_init(int no_log);     /* DOA2_HUNT's script, if set; no_log: no lines of its own */
int hunt_frame(HOST_INPUT* in, unsigned frame);      /* before a host frame; nonzero when it is over */
/* its steps, for net_list.c */
void hunt_load_blocks(const char* name);
void hunt_files(int on);
void hunt_blanks(const char* s);
int hunt_tracing(void);        /* the script's trace is on */

#endif
