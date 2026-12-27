/*
 * restart.c  The game started again in the same process: the .data of the game, and of the layers under it that hold its
 * things (CMakeLists.txt's doa2_host), is copied before they first run and put back, and their .bss cleared. The board,
 * the cartridge, the renderers, the coroutines and the profile stay as they are
 */

#include <stdlib.h>
#include <string.h>

#include "naomi_host.h"

extern char host_span_data_begin[], host_span_data_end[], host_span_bss_begin[], host_span_bss_end[];

uint32_t host_tex_serials;      /* never the same twice: the renderers know a texture by it */

static const HOST_SPAN host_span = { host_span_data_begin, host_span_data_end, host_span_bss_begin, host_span_bss_end };
static struct {
    HOST_SPAN span;
    char* data;
} kept[2];

int host_restart_keep(const HOST_PROGRAM* program) {
    int i;
    kept[0].span = host_span, kept[1].span = program->span;
    for (i = 0; i < 2; i++) {
        const HOST_SPAN* s = &kept[i].span;
        kept[i].data = malloc((size_t)(s->data_end - s->data));
        if (kept[i].data == NULL) {
            return 0;
        }
        memcpy(kept[i].data, s->data, (size_t)(s->data_end - s->data));
    }
    return 1;
}

void host_restart_spans(void) {
    int i;
    for (i = 0; i < 2; i++) {
        const HOST_SPAN* s = &kept[i].span;
        memcpy(s->data, kept[i].data, (size_t)(s->data_end - s->data));
        memset(s->bss, 0, (size_t)(s->bss_end - s->bss));
    }
}
