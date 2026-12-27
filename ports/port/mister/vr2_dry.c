/*
 * vr2_dry.c  The kit's calls with no core, for a run on another machine (qemu; cmake -DDOA2_VR2_DRY=ON): a frame's
 * parameters are gathered, and saved with the chip's registers and texture memory where PND_TADUMP_DIR says, for
 * Pinedra's model. DOA2_TA_SUMS=FILE: a line for each frame sent, with the sums of its
 * parameters and registers, and every 60th time of the texture memory; two ways of drawing must give the same file
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "vr2.h"

extern unsigned long port_frames;
static uint8_t ta[0x400000];
static uint32_t len, frame;
static uint32_t picture[640 * 480];

int pnd_vr2_on(void) {
    return 1;
}

void pnd_vr2_list_init(int slot) {
    (void)slot;
    len = 0;
}

void pnd_vr2_ta(const void* data, uint32_t bytes) {
    if (len + bytes <= sizeof ta) {
        memcpy(ta + len, data, bytes);
        len += bytes;
    }
}

static uint32_t sum_of(const volatile void* data, uint32_t bytes) {
    const volatile uint32_t* p = data;
    uint32_t sum = 0, n;
    for (n = bytes / 4; n > 0; n--) {
        sum = (sum << 1 | sum >> 31) + *p++;
    }
    return sum;
}

static void sums(void) {
    static FILE* f;
    static int asked;
    if (!asked) {
        asked = 1;
        f = getenv("DOA2_TA_SUMS") != NULL ? fopen(getenv("DOA2_TA_SUMS"), "w") : NULL;
    }
    if (f != NULL) {
        fprintf(f, "%u %u %08X %08X", frame, len, sum_of(ta, len), sum_of(VR2_REGS, 0x2000));
        if (frame % 60 == 0) {
            fprintf(f, " %08X %08X", sum_of(VR2_VRAM64, VR2_VRAM_SIZE), sum_of(VR2_VRAM32, VR2_VRAM_SIZE));
        }
        fputc('\n', f);
        fflush(f);
    }
}

int pnd_vr2_render(int slot, int to_texture) {
    const char* out = getenv("PND_TADUMP_DIR");
    const uint32_t head[8] = { 0x44525650u, 2, ++frame, len, 0x2000, VR2_VRAM_SIZE, 0, 0 };
    char name[300];
    FILE* f;
    (void)slot, (void)to_texture;
    sums();
    const char* q = getenv("PND_VR2_SHOT");
    while (q != NULL && (unsigned long)atol(q) != port_frames) {
        q = strchr(q, ',') != NULL ? strchr(q, ',') + 1 : NULL;
    }
    if (out == NULL || q == NULL) {
        return 2;
    }
    snprintf(name, sizeof name, "%s/tadump_%u.bin", out, (unsigned)port_frames);
    f = fopen(name, "wb");
    if (f != NULL) {
        fwrite(head, 32, 1, f);
        fwrite(ta, len, 1, f);
        fwrite(VR2_REGS, 0x2000, 1, f);
        fwrite(VR2_VRAM64, VR2_VRAM_SIZE, 1, f);
        fwrite(VR2_VRAM32, VR2_VRAM_SIZE, 1, f);
        fclose(f);
    }
    return 2;
}

void pnd_vr2_tick(void) {
}

void pnd_vr2_wait(void) {
}

/* PND_VR2_STOP_TEST=N as the kit has it: from the frame N on, the end of a core that stopped */
void pnd_vr2_watch(void) {
    const char* n = getenv("PND_VR2_STOP_TEST");
    if (n != NULL && frame >= (uint32_t)atoi(n)) {
        fputs("The graphics core stopped answering (not so: PND_VR2_STOP_TEST).\n", stderr);
        exit(6);
    }
}

int pnd_vr2_vblank_take(void) {
    return -1;
}

double pnd_vr2_core_ms(void) {
    return 0;
}

pnd_dev* pnd_vr2_dev(void) {
    return NULL;
}

uint8_t* dev_direct(pnd_dev* d, uint32_t addr) {
    (void)d, (void)addr;
    return ta;
}

void dev_submit(pnd_dev* d, const uint32_t* words, unsigned n) {
    (void)d, (void)words, (void)n;
}

void dev_direct_sync(pnd_dev* d) {
    (void)d;
}

void dev_read(pnd_dev* d, uint32_t addr, void* dst, size_t n) {
    (void)d, (void)addr;
    memcpy(dst, picture, n <= sizeof picture ? n : sizeof picture);
}

uint32_t dev_fence_read(pnd_dev* d) {
    (void)d;
    return frame;
}

uint32_t dev_screen_wait(pnd_dev* d, uint32_t since, unsigned n) {
    (void)d;
    return since + n;
}

uint32_t dev_vr2_level(const pnd_dev* d) {
    (void)d;
    return 0;
}

void dev_in_order(pnd_dev* d, int on) {
    (void)d, (void)on;
}

volatile void* dev_ptr(pnd_dev* d, uint32_t addr) {
    static uint32_t none[0x1000];
    (void)d, (void)addr;
    return none;
}

void dev_status(pnd_dev* d, uint32_t* done, uint32_t* cycles) {
    (void)d;
    *done = *cycles = 0;
}

int dev_scan(pnd_dev* d, const uint16_t e[5]) {
    (void)d, (void)e;
    return 0;
}

void dev_fence_wait(pnd_dev* d, uint32_t value) {
    (void)d, (void)value;
}

void pnd_vr2_stats(unsigned long n) {
    (void)n;
}

uint8_t* pnd_vr2_ta_next(uint32_t* room) {
    *room = (uint32_t)(sizeof ta - len) / 32;
    return ta + len;
}

uint8_t* pnd_vr2_ta_reserve(uint32_t bytes, int* dropped, uint32_t* at) {
    *at = len, *dropped = len + bytes > sizeof ta;
    if (*dropped) {
        return NULL;
    }
    len += bytes;
    return ta + *at;
}

unsigned dev_core_version(const pnd_dev* d) {
    (void)d;
    return 0;
}

int dev_display(pnd_dev* d, uint32_t* count) {
    (void)d;
    *count = 0;
    return 0;
}
