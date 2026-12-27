/*
 * who_runs.h  Which thread is on which processor, and what else wants one: Linux's own account of every task, into the
 * log. For a wait that takes too long, and for the shares of a whole run. Elsewhere it says nothing
 */

#ifndef WHO_RUNS_H
#define WHO_RUNS_H

void who_runs_begin(void);              /* the run's shares count from here */
/* now: each thread of the program with its processor, its state, the system call it is in and the places that call
   led through, and every other task that runs, is ready to, or waits for the card */
void who_runs_now(const char* why);
/* since who_runs_begin: how busy each processor was, what each thread of the program took and how long it stood
   ready without one, and the other tasks that took a hundredth of a processor or more */
void who_runs_said(void);

#endif
