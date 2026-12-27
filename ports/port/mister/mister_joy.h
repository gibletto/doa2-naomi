/*
 * mister_joy.h  The wrapper's page (tools/mister/agpl/wrapper/doa2_joy_shm.h): the pads' masks, a line for the player, the pause,
 * the netplay and the game's settings its OSD asks for, and the core's reset
 */

#ifndef MISTER_JOY_H
#define MISTER_JOY_H

#include <stdint.h>

#include "mister_set.h"

#define JOY_MAGIC 0x32414F44u        /* "DOA2" */
typedef struct {
    uint32_t magic, version;
    uint32_t joy_mask[2];
    uint32_t note_serial;
    char note[96];
    uint32_t pause_asked, pause_state;      /* the OSD's Pause chosen, a count; MISTER_PAUSE_* */
    uint32_t reset_can, reset_asked, reset_held, reset_go;  /* 0 in the page of a wrapper without them, which is shorter */
    uint32_t asked;                         /* a serial << 16, ASK_* << 8, the value (signed); 0 as above, from here on */
    char ask_code[24];
    uint32_t net_can, net_state, net_way, net_ping, net_port;
    char net_code[24];
    uint32_t net_mode, net_delay, net_stats;
    uint32_t set_asked, set_taken, set_state;   /* a serial << 16, OPT_* << 8, the value (signed); the last one done; SETS_* */
    int8_t set_value[32];                   /* by OPT_* */
} JOY_SHM;

enum { ASK_LOBBY = 1, ASK_HOST, ASK_LAN, ASK_CODE, ASK_LEAVE, ASK_MODE, ASK_DELAY, ASK_STATS };
/* ONLINE, TEST: no changes now; NO_: a mode a secret name has yet to open; NEW_: changed, and taken at the next start */
enum { SETS_READY = 1, SETS_ONLINE = 2, SETS_TEST = 4, SETS_NO_TAG = 8, SETS_NO_SURV = 0x10, SETS_NEW_FINISH = 0x20, SETS_NEW_TEXTURES = 0x40 };
enum { NET_OFF, NET_CONNECTING, NET_PLAYING, NETF_DELAY = 0x100, NETF_OTHER = 0x200, NETF_AUTO = 0x400 };
enum { WAY_HOST, WAY_LAN, WAY_CODE, WAY_LOBBY };

volatile JOY_SHM* mister_joy(void);         /* NULL without the wrapper */

#endif
