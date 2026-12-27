/*
 * screens_sdl.h  The front end's own screens (screens_sdl.c)
 */

#ifndef SCREENS_SDL_H
#define SCREENS_SDL_H

#include <stdint.h>

/* text over the title's ground, and keys at the foot, till it is answered: 1 for yes, 0 for no. again (or NULL, and any
   button answers): called at each yes, which only counts once it gives 1 */
int screen_ask(const char* text, const char* keys, int (*again)(void));

int front_turn(void);       /* main_sdl.c: a turn of any loop, for the watchdog and the tests' keys. 1: they want a picture of the
                               next page shown, so one that isn't drawn each turn is to be */

#endif
