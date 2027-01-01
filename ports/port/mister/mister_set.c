/*
 * mister_set.c  The Game settings page of the wrapper's OSD, the game's side of it: each ask done and the values shown,
 * through the page both have in memory (mister_joy.h). The page itself is tools/mister/agpl/wrapper/doa2_wrapper.cpp's
 */

#include <string.h>

#include "blur.h"
#include "config.h"
#include "mister_joy.h"
#include "mister_set.h"
#include "naomi_host.h"
#include "snd.h"

static const char* const textures[] = { "smaller", "all", "arcade" };      /* nl_mip.c takes it at the program's start */
enum { TEXTURES = sizeof textures / sizeof textures[0] };

static int textures_now(void) {
    const char* v = config_get("stage_textures");
    int i;
    for (i = 0; v != NULL && i < TEXTURES; i++) {
        if (strcmp(v, textures[i]) == 0) {
            return i;
        }
    }
    return v == NULL ? 0 : TEXTURES - 1;
}

static void change(int which, int value) {
    if (which < OPT_GAME) {
        game_set_put(which, value);
    } else if (which == OPT_VOLUME) {
        snd_save_volume(value);
    } else if (which == OPT_TEXTURES && value >= 0 && value < TEXTURES) {
        config_set("stage_textures", textures[value]);
    } else if (which == OPT_FREEPLAY) {
        host_freeplay = value != 0;
        config_set("freeplay", value ? "on" : "off");
    } else if (which == OPT_BLUR && value >= 0 && value < BLUR_STYLES) {
        blur_style_set(value);
    } else if (which == OPT_DEFAULTS) {
        game_set_defaults();
    }
}

int mister_set_turn(int online, int test_mode) {
    static int looked, textures_begun;
    static uint32_t seen;
    volatile JOY_SHM* joy = mister_joy();
    uint32_t state, asked;
    int i, test = 0;
    if (joy == NULL) {
        return 0;
    }
    if (!looked) {
        looked = 1;
        seen = joy->set_asked;      /* asks from an earlier run are done with */
        textures_begun = textures_now();
    }
    if (!game_set_ready()) {        /* the game is still beginning; an ask waits for it */
        joy->set_state = 0;
        return 0;
    }
    asked = joy->set_asked;
    if (asked != seen) {
        int which = asked >> 8 & 0xFF, value = (int8_t)(asked & 0xFF);
        seen = asked;
        /* the sound's volume alone is the player's own at any time */
        if (which == OPT_VOLUME || (!online && !test_mode)) {
            test = which == OPT_TEST;
            change(which, value);
        }
    }
    state = SETS_READY | (online ? SETS_ONLINE : 0) | (test_mode ? SETS_TEST : 0) | (game_set_open(1) ? 0 : SETS_NO_TAG) |
            (game_set_open(0) ? 0 : SETS_NO_SURV);
    for (i = 0; i < OPT_GAME; i++) {
        joy->set_value[i] = (int8_t)game_set_get(i);
    }
    joy->set_value[OPT_VOLUME] = (int8_t)snd_volume();
    joy->set_value[OPT_TEXTURES] = (int8_t)textures_now();
    joy->set_value[OPT_FREEPLAY] = host_freeplay != 0;
    joy->set_value[OPT_BLUR] = (int8_t)blur_style();
    state |= game_set_get(OPT_VS_FINISH) != game_set_finish() ? SETS_NEW_FINISH : 0;
    state |= textures_now() != textures_begun ? SETS_NEW_TEXTURES : 0;
    __sync_synchronize();
    joy->set_taken = seen;
    joy->set_state = state;
    return test;
}
