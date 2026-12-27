/*
 * run_log.h  The log of each run, for a report (run_log.c)
 */

#ifndef RUN_LOG_H
#define RUN_LOG_H

#include <stdint.h>

void run_log_open(void);        /* last-run.log beside doa2.cfg, the one before it kept as last-run.log.1 */
void run_log_head(void);        /* the machine, once the window and the sound are open */
void run_log_close(void);
void run_first(void);           /* the game before a busy computer's other work; it sleeps most of each frame */
int cpu_busy(void);             /* the whole machine's processors, 0 to 100, since the last call; -1 not known */

#endif
