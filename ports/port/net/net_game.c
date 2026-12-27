/*
 * net_game.c  What a session asks of the game: its data's id, its sum, and its variables for a difference to be named
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "naomi_host.h"
#include "net_game.h"

#define KEPT 8                  /* sums: at one each 16 frames, more than the two sides are ever apart */

uint64_t net_data_id(void) {
    static uint64_t id;
    static uint8_t piece[0x10000];
    uint32_t at, a = 0xFFFFFFFFu, b = 0;
    if (id != 0) {
        return id;
    }
    for (at = 0; naomi_rom_read(at, piece, sizeof piece); at += sizeof piece) {
        a = host_crc32(a, piece, sizeof piece);
        b = (b << 5 | b >> 27) ^ a;
    }
    id = at != 0 ? (uint64_t)b << 32 | a : 0;
    return id;
}

uint32_t net_sum(int all) {
    const HOST_SPAN* s = &arc_program.span;
    uint32_t c;
    if (!all) {
        return host_game_sum();
    }
    c = host_crc32(0xFFFFFFFFu, (const uint8_t*)s->data, (size_t)(s->data_end - s->data));
    return ~host_crc32(c, (const uint8_t*)s->bss, (size_t)(s->bss_end - s->bss));
}

static struct {
    int frame;
    char* bytes;
} kept[KEPT];
static int next_kept;

void net_dump_keep(int frame) {
    const HOST_SPAN* s = &arc_program.span;
    size_t n = (size_t)(s->data_end - s->data), m = (size_t)(s->bss_end - s->bss);
    char** p = &kept[next_kept].bytes;
    int i;
    for (i = 0; i < KEPT; i++) {        /* a frame run again takes its own place */
        if (kept[i].bytes != NULL && kept[i].frame == frame) {
            p = &kept[i].bytes;
            break;
        }
    }
    if (*p == NULL && (*p = malloc(n + m)) == NULL) {
        return;
    }
    memcpy(*p, s->data, n);
    memcpy(*p + n, s->bss, m);
    if (i == KEPT) {
        kept[next_kept].frame = frame;
        next_kept = (next_kept + 1) % KEPT;
    }
}

void net_dump(const char* path) {
    const HOST_SPAN* s = &arc_program.span;
    uint32_t head[5] = { 0, (uint32_t)(uintptr_t)s->data, (uint32_t)(s->data_end - s->data),
                         (uint32_t)(uintptr_t)s->bss, (uint32_t)(s->bss_end - s->bss) };
    FILE* f = path != NULL ? fopen(path, "wb") : NULL;
    int i, n = 0;
    for (i = 0; i < KEPT; i++) {
        if (f != NULL && kept[i].bytes != NULL) {
            head[0] = (uint32_t)kept[i].frame;
            fwrite(head, sizeof head, 1, f);
            fwrite(kept[i].bytes, 1, head[2] + head[4], f);
            n++;
        }
        free(kept[i].bytes);
        kept[i].bytes = NULL;
    }
    if (f != NULL) {
        fclose(f);
        host_log("netplay: the game's variables at its last %d sums are in %s", n, path);
    }
}
