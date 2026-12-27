/*
 * page_look.c  The ground and the title of the front ends' own pages (page_look.h)
 */

#include <string.h>

#include "front_art.h"
#include "page_look.h"
#include "rd.h"

void page_plot(void* to, int x, int y, uint32_t rgb, int alpha) {
    uint32_t* p;
    if (x < 0 || y < 0 || x >= RD_WIDTH || y >= RD_HEIGHT) {
        return;
    }
    p = &((uint32_t*)to)[y * RD_WIDTH + x];
    if (alpha < 255) {
        uint32_t out = 0;
        int k;
        for (k = 0; k < 24; k += 8) {
            int a = (int)(*p >> k & 255), b = (int)(rgb >> k & 255);
            out |= (uint32_t)(a + (b - a) * alpha / 255) << k;
        }
        rgb = out;
    }
    *p = 0xFF000000u | rgb;
}

/* drawn once, as every other page has it too */
void page_ground(uint32_t* to) {
    static uint32_t ground[RD_WIDTH * RD_HEIGHT];
    if (ground[0] == 0) {
        front_ground(page_plot, ground, 0, 0, RD_WIDTH, RD_HEIGHT, RD_HEIGHT);
        front_lamp(page_plot, ground, 548, 96, 150, 60, 0, RD_WIDTH);
        front_lamp(page_plot, ground, 96, 372, 110, 46, 0, RD_WIDTH);
        front_lamp(page_plot, ground, 190, 400, 46, 60, 0, RD_WIDTH);
    }
    memcpy(to, ground, sizeof ground);
}

void page_title(uint32_t* to, int x, int y, const char* s, int scale) {
    front_title(page_plot, to, x, y, s, scale);
}
