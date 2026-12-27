/*
 * vr2_kit.c  What Pinedra's port kit wants from the program it is in, and the chip's memory at the console's addresses
 */

#define _GNU_SOURCE
#include <stdio.h>
#include <sys/mman.h>

#include "vr2.h"

unsigned long port_frames;

void hw_raise(int bit) {
    (void)bit;
}

uint32_t pnd_models_ta_limit(uint32_t off) {
    return off;
}

void pnd_ev(int what, int arg) {
    (void)what, (void)arg;
}

void pnd_lost_stats(void) {
}

static int map_at(uint8_t* at, uint32_t size) {
#ifndef MAP_FIXED_NOREPLACE
#define MAP_FIXED_NOREPLACE 0x100000
#endif
    /* a kernel from before the flag takes the address as a wish */
    void* p = mmap(at, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    if (p != (void*)at) {
        if (p != MAP_FAILED) {
            munmap(p, size);
        }
        fprintf(stderr, "vr2: the memory at %p is taken\n", (void*)at);
        return 0;
    }
    return 1;
}

int vr2_map(void) {
    return map_at(VR2_REGS, 0x2000) && map_at(VR2_VRAM64, VR2_VRAM_SIZE) && map_at(VR2_VRAM32, VR2_VRAM_SIZE);
}
