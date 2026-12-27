/*
 * mister_osd.c  Netplay's page on the wrapper's OSD, the game's side of it: what it asks for, and what it shows, through
 * the page both have in memory (mister_joy.h). The page itself is tools/mister/agpl/wrapper/doa2_wrapper.cpp's
 */

#include <stdio.h>
#include <string.h>

#include "config.h"
#include "mister_joy.h"
#include "mister_net.h"
#include "mister_set.h"
#include "net_opts.h"
#include "net_play.h"

static uint32_t seen;
static int looked;
static char code[24];

int mister_osd_asks(void) {
    volatile JOY_SHM* joy = mister_joy();
    if (joy != NULL && !looked) {
        looked = 1;
        seen = joy->asked;          /* asks from an earlier run are done with */
    }
    return joy != NULL && joy->asked != seen;
}

int mister_osd_asked(int* value) {
    volatile JOY_SHM* joy = mister_joy();
    int i, what = mister_keys_asked(value);
    if (what != 0) {
        snprintf(code, sizeof code, "%s", mister_keys_code());
        return what;
    }
    if (!mister_osd_asks()) {
        return 0;
    }
    seen = joy->asked;
    __sync_synchronize();
    for (i = 0; i + 1 < (int)sizeof code; i++) {
        code[i] = joy->ask_code[i];
    }
    *value = (int8_t)(seen & 0xFF);
    return seen >> 8 & 0xFF;
}

const char* mister_osd_code(void) {
    return code;
}

/* as net_opts.c turns it round */
static uint32_t delay_no(void) {
    static const char* const delays[] = { "auto", "auto_delay", "auto_rollback", "0", "1", "2", "3", "4", "5", "6" };
    const char* set = config_net_delay();
    uint32_t i;
    for (i = 0; i < sizeof delays / sizeof delays[0]; i++) {
        if (strcmp(set, delays[i]) == 0) {
            return i;
        }
    }
    return 0;
}

void mister_osd_state(int doing, int way) {
    volatile JOY_SHM* joy = mister_joy();
    const char* mine = net_code();
    uint32_t state = NET_OFF, i;
    if (joy == NULL) {
        return;
    }
    if (doing != OSD_ALONE) {
        mister_set_turn(1, 0);      /* the other page says so too: the settings are the session's */
    }
    if (doing == OSD_CONNECTING) {
        state = NET_CONNECTING | (net_other_version() ? NETF_OTHER : 0);
    } else if (doing == OSD_PLAYING) {
        state = NET_PLAYING | (net_lockstep() ? NETF_DELAY : net_delay_auto() ? NETF_AUTO : 0) | (uint32_t)net_delay() << 16;
    }
    for (i = 0; i + 1 < sizeof joy->net_code; i++) {
        joy->net_code[i] = doing != OSD_ALONE ? *mine : 0;
        mine += *mine != 0;
    }
    joy->net_way = (uint32_t)way;
    joy->net_ping = doing == OSD_PLAYING && net_ping() >= 0 ? (uint32_t)net_ping() : ~0u;
    joy->net_port = doing != OSD_ALONE ? (uint32_t)net_port() : 0;
    joy->net_mode = (uint32_t)net_opt_delay_only();
    joy->net_delay = delay_no();
    joy->net_stats = (uint32_t)net_opt_stats();
    joy->net_state = state;
    joy->net_can = 1;
}
