/*
 * program.c  What the host takes from the game: its main(), the relocations of its image's data, its data's span
 */

#include "naomi_host.h"

extern void naomi_main(void);       /* the program's main(), renamed */
extern uint8_t pl_info[2][0x68];    /* the two players: no pointers in it, so it is the same in every build */
extern char span_data_begin[], span_data_end[], span_bss_begin[], span_bss_end[];

const HOST_PROGRAM arc_program = { naomi_main, host_reloc,
                                   { span_data_begin, span_data_end, span_bss_begin, span_bss_end }, host_place };

extern int32_t stg_no_now;

void host_scene(int* stage, int* p1, int* p2) {
    *stage = stg_no_now;
    *p1 = pl_info[0][1], *p2 = pl_info[1][1];       /* PL_INFO's chr */
}

/* the fight as the frame's end finds it, and the random numbers' seed */
uint32_t host_game_sum(void) {
    uint32_t seed = naomi_rand_seed();
    uint32_t c = host_crc32(0xFFFFFFFFu, &pl_info[0][0], sizeof pl_info);
    return ~host_crc32(c, (const uint8_t*)&seed, sizeof seed);
}

void host_game_state(FILE* f) {
    int pl, i;
    for (pl = 0; pl < 2; pl++) {
        for (i = 0; i < 0x68; i++) {
            fprintf(f, i % 4 == 3 ? "%02X " : "%02X", pl_info[pl][i]);
        }
    }
    fprintf(f, "%08X\n", (unsigned)naomi_rand_seed());
}
