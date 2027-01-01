// The page MiSTer_DOA2 shares with the game. joy_mask's bits are the game's
// buttons (the wrapper maps Pinedra's core's to them): 0 right, 1 left, 2 down,
// 3 up, 4 Free, 5 Punch, 6 Kick, 7 Start, 8 Coin, 9 Test, 10 Service, 11 Pause.
// The game puts its messages in note, and says in pause_state whether it is
// paused; the OSD's Pause adds one to pause_asked.
// A graphics core that stands still: where reset_can is 1 the game adds one to
// reset_asked, the wrapper puts the core alone into its reset and copies the
// count to reset_held, and lets it go once the game has copied it to reset_go.
// Netplay: the OSD's page asks through asked and the game does it (its own
// pages show who is waited for); net_* is what the page shows. The settings
// are the game's, in doa2.cfg.
// Game settings: the page asks through set_asked, the game does it, saves it and
// answers in set_taken; set_value has what stands now.
#ifndef DOA2_JOY_SHM_H
#define DOA2_JOY_SHM_H

#include <stdint.h>

#define DOA2_JOY_SHM_PATH    "/dev/shm/doa2-joy"
#define DOA2_JOY_SHM_MAGIC   0x32414F44u   /* "DOA2" */
#define DOA2_JOY_SHM_VERSION 1
#define DOA2_JOY_PLAYERS     2

typedef struct {
	uint32_t magic;
	uint32_t version;
	uint32_t joy_mask[DOA2_JOY_PLAYERS];
	uint32_t note_serial;
	char     note[96];
	uint32_t pause_asked;
	uint32_t pause_state;            // DOA2_PAUSE_*
	uint32_t reset_can, reset_asked, reset_held, reset_go;	// not in the first wrappers' page
	uint32_t asked;                  // a serial << 16, DOA2_ASK_* << 8, the value (signed); nor this and what follows
	char     ask_code[24];           // the code to join with
	uint32_t net_can;                // 1: the game has netplay and takes asks
	uint32_t net_state;              // DOA2_NET_*, DOA2_NETF_*, the delay << 16
	uint32_t net_way;                // DOA2_WAY_*: how this session was begun
	uint32_t net_ping;               // ms, ~0 unknown
	uint32_t net_port;               // the host's UDP port
	char     net_code[24];           // this side's code, or ""
	uint32_t net_mode, net_delay, net_stats;	// the settings: 1 delay-based; auto, its two leanings, 0 to 6; none to all
	uint32_t set_asked;              // a serial << 16, DOA2_SET_* << 8, the value (signed)
	uint32_t set_taken;              // the last ask done
	uint32_t set_state;              // DOA2_SETS_*, 0 until the game has read them
	int8_t   set_value[32];          // by DOA2_SET_*, as the arcade's backup has them
} DOA2_JOY_SHM;

// NET and PAGE: no pause now, in online play or on a page of the game's own
enum { DOA2_PAUSE_RUNNING, DOA2_PAUSE_PAUSED, DOA2_PAUSE_NET, DOA2_PAUSE_PAGE };
// the last three turn a setting by the value, 1 or -1
enum { DOA2_ASK_LOBBY = 1, DOA2_ASK_HOST, DOA2_ASK_LAN, DOA2_ASK_CODE, DOA2_ASK_LEAVE, DOA2_ASK_MODE, DOA2_ASK_DELAY,
	DOA2_ASK_STATS };
// the arcade's own settings up to SYS, then the port's, then two asks
enum { DOA2_SET_STORY_LEVEL, DOA2_SET_STORY_LIFE, DOA2_SET_TIME_LEVEL, DOA2_SET_TIME_POINT, DOA2_SET_TIME_LIFE,
	DOA2_SET_TIME_TIME, DOA2_SET_TAG_LEVEL, DOA2_SET_TAG_POINT, DOA2_SET_TAG_LIFE, DOA2_SET_SURV_LEVEL, DOA2_SET_SURV_LIFE,
	DOA2_SET_SURV_TIME, DOA2_SET_VS_POINT, DOA2_SET_VS_LIFE, DOA2_SET_VS_TIME, DOA2_SET_VS_STAGE, DOA2_SET_VS_FINISH,
	DOA2_SET_NATION, DOA2_SET_SPEAKER, DOA2_SET_BGM, DOA2_SET_SE, DOA2_SET_VOICE, DOA2_SET_SYS, DOA2_SET_VOLUME,
	DOA2_SET_TEXTURES, DOA2_SET_FREEPLAY, DOA2_SET_BLUR, DOA2_SET_VALUES, DOA2_SET_TEST = DOA2_SET_VALUES, DOA2_SET_DEFAULTS };
// no changes now, in online play or the test menu; a mode not open; a change that waits for a restart
enum { DOA2_SETS_READY = 1, DOA2_SETS_ONLINE = 2, DOA2_SETS_TEST = 4, DOA2_SETS_NO_TAG = 8, DOA2_SETS_NO_SURV = 0x10,
	DOA2_SETS_NEW_FINISH = 0x20, DOA2_SETS_NEW_TEXTURES = 0x40 };
enum { DOA2_NET_OFF, DOA2_NET_CONNECTING, DOA2_NET_PLAYING };
enum { DOA2_NETF_DELAY = 0x100, DOA2_NETF_OTHER = 0x200, DOA2_NETF_AUTO = 0x400 };	// delay-based; another version seen; auto delay
enum { DOA2_WAY_HOST, DOA2_WAY_LAN, DOA2_WAY_CODE, DOA2_WAY_LOBBY };

#endif
