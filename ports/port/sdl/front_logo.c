/*
 * front_logo.c  The game's logo on the PC's own screens (front_art.h), from port/data/art by port/tools/art.py
 */

#include "front_art.h"
#include "front_logo.h"

int front_logo_width(int h) {
    return (FRONT_LOGO_W * h + FRONT_LOGO_H / 2) / FRONT_LOGO_H;
}

/* each pixel the mean of the logo's pixels it covers, 3 by 3 samples */
void front_logo(FRONT_PLOT plot, void* to, int x0, int y0, int h) {
    int w = front_logo_width(h), x, y, a, b;
    for (y = 0; y < h; y++) {
        for (x = 0; x < w; x++) {
            uint32_t sum[4] = { 0, 0, 0, 0 };
            for (b = 0; b < 3; b++) {
                int sy = (y * 3 + b) * FRONT_LOGO_H / (h * 3);
                for (a = 0; a < 3; a++) {
                    const uint8_t* p = front_logo_rgba + 4 * (sy * FRONT_LOGO_W + (x * 3 + a) * FRONT_LOGO_W / (w * 3));
                    sum[0] += p[0] * p[3];
                    sum[1] += p[1] * p[3];
                    sum[2] += p[2] * p[3];
                    sum[3] += p[3];
                }
            }
            if (sum[3] > 0) {
                plot(to, x0 + x, y0 + y, (sum[0] / sum[3]) << 16 | (sum[1] / sum[3]) << 8 | sum[2] / sum[3], (int)(sum[3] / 9));
            }
        }
    }
}
