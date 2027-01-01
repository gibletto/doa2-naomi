/*
 * mister_set.h  The Game settings page of the wrapper's OSD: what it can change (the page both have in memory names them
 * by these numbers: tools/mister/agpl/wrapper/doa2_joy_shm.h's DOA2_SET_*)
 */

#ifndef MISTER_SET_H
#define MISTER_SET_H

enum {
    OPT_STORY_LEVEL, OPT_STORY_LIFE, OPT_TIME_LEVEL, OPT_TIME_POINT, OPT_TIME_LIFE, OPT_TIME_TIME, OPT_TAG_LEVEL,
    OPT_TAG_POINT, OPT_TAG_LIFE, OPT_SURV_LEVEL, OPT_SURV_LIFE, OPT_SURV_TIME, OPT_VS_POINT, OPT_VS_LIFE, OPT_VS_TIME,
    OPT_VS_STAGE, OPT_VS_FINISH, OPT_NATION, OPT_SPEAKER, OPT_BGM, OPT_SE, OPT_VOICE, OPT_SYS,
    OPT_GAME,                                   /* those before it are the arcade's own, in its backup */
    OPT_VOLUME = OPT_GAME, OPT_TEXTURES, OPT_FREEPLAY, OPT_BLUR,
    OPT_VALUES,
    OPT_TEST = OPT_VALUES, OPT_DEFAULTS         /* asks, with no value */
};

/* mister_set_game.c, the game's side: one of the arcade's settings as the backup has it; one changed as the test menu does,
   heard at once if it is a sound's, and saved; all of them as they come */
int game_set_ready(void);                       /* 1 once the backup is read */
int game_set_get(int which);
int game_set_put(int which, int value);         /* 0: not a value the arcade has */
void game_set_defaults(void);
int game_set_open(int tag);                     /* tag battle, or survival, is open: the test menu sets no other */
int game_set_finish(void);                      /* the VS FINISH the game runs with: it takes it at its start */

/* mister_set.c: each turn of the front end's loop. online: in a session or on a page of the port's; 1: the test menu is
   asked for */
int mister_set_turn(int online, int test_mode);

#endif
