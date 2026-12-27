/*
 * page_look.h  The ground and the title of the front ends' own pages, 640 by 480 (page_look.c)
 */

#ifndef PAGE_LOOK_H
#define PAGE_LOOK_H

#include <stdint.h>

void page_plot(void* to, int x, int y, uint32_t rgb, int alpha);    /* front_art.h's, into such a page */
void page_ground(uint32_t* to);
void page_title(uint32_t* to, int x, int y, const char* s, int scale);      /* glowing */

#endif
