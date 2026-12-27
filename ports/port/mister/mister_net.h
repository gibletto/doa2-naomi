/*
 * mister_net.h  The MiSTer front end's netplay: its sessions (mister_net.c), its pages (mister_pages.c), what the OSD's
 * page asks for and shows (mister_osd.c), and a script for them (mister_keys.c)
 */

#ifndef MISTER_NET_H
#define MISTER_NET_H

#include <stdint.h>

#include "naomi_input.h"

void mister_net_args(int* argc, char*** argv);
int mister_net_connect(void);                       /* the other side found: 1, else 0 and the player told why */
void mister_net_settings(void);                     /* before the game starts for a session: what both sides have */
int mister_net_frame(HOST_INPUT* in, int test_run); /* 1: a new frame was run; 0: a wait or a frame held */
void mister_net_end(void);                          /* also when none began */
/* a player's run, before each frame: the pages, the lobby, and the sessions they ask for. 0: the game's next frame; 1: a
   page was shown, or the game started again; -1: it couldn't be */
int mister_net_turn(void);
void mister_net_ask(const char* flag, const char* value);       /* a session as the command line has it */

void mister_pages_open(void);                       /* the lobby, over the game */
void mister_pages_close(void);
int mister_pages_on(void);
int mister_pages_turn(void);                        /* one picture's time on the page: 0 once the player is done with it */
int mister_pages_connecting(int fresh);             /* while a session is found: 0, given up */
void mister_pages_said(const char* text);           /* a message, till it's answered */
void mister_stats_draw(void);                       /* the names, ping and delay over a match */

int mister_osd_asked(int* value);                   /* once for each: an ASK_* (mister_joy.h), or 0 */
int mister_osd_asks(void);                          /* one is there */
const char* mister_osd_code(void);                  /* ASK_CODE's */
enum { OSD_ALONE, OSD_CONNECTING, OSD_PLAYING };
void mister_osd_state(int doing, int way);          /* for the OSD's page; way: a WAY_* */

int mister_keys_on(void);
void mister_keys_read(HOST_INPUT* in);
int mister_keys_pause(void);                        /* once for each: "pause", "shot" and "leave", Start and Coin held */
int mister_keys_shot(void);
int mister_keys_leave(void);
int mister_keys_asked(int* value);                  /* what the OSD would have asked: "lobby", "host", "lan", "join=CODE",
                                                       "cancel", "mode", "delay" and "stats" */
const char* mister_keys_code(void);

/* main_mister.c's */
const char* mister_game_again(void);                /* the game from its beginning, for a session or alone: NULL, or what is wrong */
void mister_page_kept(const uint32_t* px);          /* page_N.bmp in DOA2_OUT */

#endif
