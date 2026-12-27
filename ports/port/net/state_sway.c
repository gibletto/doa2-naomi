/*
 * state_sway.c  What a frame run again leaves out, as nobody sees it. The game's own routines are called NAME_game here.
 * Cloth and hair (plsway.c), but for what the fight reads: they stay as the frame first run left them, and aren't in the
 * state, so that each frame moves them once. After a way back they may hang a little otherwise than without one.
 * The skin over the joints, the shadows and the sprites, besides the models (nl_obj.c): each frame that draws them works them
 * out from the bones, which nothing else reads them for
 */

#include <stdint.h>

#include "rd.h"
#include "state.h"

int state_no_sway;      /* set for the whole run: the state goes by it */

#ifdef DOA2_NETPROF
#include <x86intrin.h>
extern uint64_t net_us[2][19];
#define PROF(x) { uint64_t t = __rdtsc(); x; net_us[state_again][18] += __rdtsc() - t; }
#else
#define PROF(x) x
#endif

void sway_main_game(uint8_t pl, uint8_t slot, void* mtx);
void sway_main_wait_game(uint8_t pl, uint8_t slot, void* mtx);

static int left_out(int slot) {
    return state_no_sway && state_again && !state_sway_needs(slot);
}

void sway_main(uint8_t pl, uint8_t slot, void* mtx) {
    if (!left_out(slot)) {
        PROF(sway_main_game(pl, slot, mtx));
    }
}

void sway_main_wait(uint8_t pl, uint8_t slot, void* mtx) {
    if (!left_out(slot)) {
        PROF(sway_main_wait_game(pl, slot, mtx));
    }
}

int state_all_drawn;

int state_unseen(void) {
    return state_again && rd_discard && !state_all_drawn;
}

void env_part_put_game(int32_t slot, void* mtx);
void shadow_put_game(int32_t pl);
void nlSprPut_game(void* spr);

/* a slot that shines: the next frame's env_draw goes by the skin's normals before it is worked out again */
void env_part_put(int32_t slot, void* mtx) {
    if (!state_unseen() || state_shines(slot)) {
        env_part_put_game(slot, mtx);
    }
}

void shadow_put(int32_t pl) {
    if (!state_unseen()) {
        shadow_put_game(pl);
    }
}

void nlSprPut(void* spr) {
    if (!state_unseen()) {
        nlSprPut_game(spr);
    }
}
