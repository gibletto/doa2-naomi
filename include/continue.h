/* The continue after a lost fight: its count, and how many there have been (work.c has the variables). */
#ifndef CONTINUE_H
#define CONTINUE_H

#include "types.h"

extern Uint8 cont_on;
extern Uint8 cont_count;			/* the continue count's figure */
extern Uint8 cont_ok;
extern Uint8 continue_num;		/* the continues so far */
extern Uint8 continue_old;		/* and as the stage began */
extern Uint8 start_cont;		/* the start paid for last was a continue's */
extern Uint8 join_off;

#endif
