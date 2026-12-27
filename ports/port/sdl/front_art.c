/*
 * front_art.c  What the front end's own screens and borders are drawn with (front_art.h): a ground near black with thin
 * lines across, soft lamps, dark panels, and the title in the menus' letters, glowing blue
 */

#include <math.h>
#include <string.h>

#include "front_art.h"
#include "menu_font.h"

void front_ground(FRONT_PLOT plot, void* to, int x0, int y0, int w, int h, int tall) {
    /* each line's place in 480 and its strength */
    static const struct {
        int at, alpha;
    } lines[] = { { 22, 60 }, { 40, 24 }, { 128, 80 }, { 134, 28 }, { 206, 18 }, { 262, 40 }, { 330, 18 }, { 352, 64 }, { 358, 22 }, { 424, 24 }, { 432, 60 } };
    int thick = tall / 720 > 1 ? tall / 720 : 1, x, y;
    size_t i;
    for (y = y0; y < y0 + h; y++) {
        int a = 0;
        for (i = 0; i < sizeof lines / sizeof lines[0]; i++) {
            int at = lines[i].at * tall / 480;
            a = y >= at && y < at + thick ? lines[i].alpha : a;
        }
        for (x = x0; x < x0 + w; x++) {
            plot(to, x, y, FRONT_BACK, 255);
            if (a > 0) {
                plot(to, x, y, FRONT_LINE, a);
            }
        }
    }
}

void front_lamp(FRONT_PLOT plot, void* to, int cx, int cy, int r, int power, int x0, int x1) {
    int x, y;
    for (y = cy - r; y <= cy + r; y++) {
        for (x = cx - r > x0 ? cx - r : x0; x <= cx + r && x < x1; x++) {
            float d = ((float)(x - cx) * (float)(x - cx) + (float)(y - cy) * (float)(y - cy)) / ((float)r * (float)r);
            int a = d < 1 ? (int)((float)power * (1 - d) * (1 - d)) : 0;
            if (a > 0) {
                plot(to, x, y, FRONT_ELECTRIC, a);
            }
        }
    }
}

void front_shade(FRONT_PLOT plot, void* to, int x0, int y0, int w, int h) {
    int x, y;
    for (y = y0; y < y0 + h; y++) {
        for (x = x0; x < x0 + w; x++) {
            plot(to, x, y, 0, 200);
        }
    }
}

/* the title, its letters scale times the menus' own: a glow round them, blue at their edge, near white within */
void front_title(FRONT_PLOT plot, void* to, int x0, int y0, const char* s, int scale) {
    enum { W = 200, H = 9, GLOW = 3 };
    static uint32_t px[W * H];
    int x, y, i, j, reach = GLOW * scale;
    memset(px, 0, sizeof px);
    menu_text(px, W, H, 0, 0, s, 0xFFFFFFFFu, 1);
    for (y = -reach; y < H * scale + reach; y++) {
        for (x = -reach; x < W * scale; x++) {
            int cx = x >= 0 ? x / scale : -1, cy = y >= 0 ? y / scale : -1;
            float near = 1e9f;
            if (cx >= 0 && cy >= 0 && cx < W && cy < H && px[cy * W + cx] == 0xFFFFFFFFu) {
                /* how far down the letter: white at the top, electric at the foot */
                int t = y * 255 / (7 * scale);
                t = t > 255 ? 255 : t;
                plot(to, x0 + x, y0 + y, 0xF4FAFFu, 255);
                plot(to, x0 + x, y0 + y, FRONT_ELECTRIC, 40 + t * 170 / 255);
                continue;
            }
            for (j = -GLOW - 1; j <= GLOW + 1; j++) {
                for (i = -GLOW - 1; i <= GLOW + 1; i++) {
                    int qx = (x + reach) / scale - GLOW + i, qy = (y + reach) / scale - GLOW + j;
                    float dx, dy, d;
                    if (qx < 0 || qy < 0 || qx >= W || qy >= H || px[qy * W + qx] != 0xFFFFFFFFu) {
                        continue;
                    }
                    /* to the letter's square, not its middle */
                    dx = fmaxf(0, fmaxf((float)(qx * scale - x), (float)(x - (qx * scale + scale - 1))));
                    dy = fmaxf(0, fmaxf((float)(qy * scale - y), (float)(y - (qy * scale + scale - 1))));
                    d = dx * dx + dy * dy;
                    near = d < near ? d : near;
                }
            }
            if (near < (float)(reach * reach)) {
                float k = 1 - sqrtf(near) / (float)reach;
                plot(to, x0 + x, y0 + y, FRONT_ELECTRIC, (int)(190 * k * k));
            }
        }
    }
}
