/*
 * net_game.h  What a session asks of the game (net_game.c, net_match_game.c)
 */

#ifndef NET_GAME_H
#define NET_GAME_H

#include <stdint.h>

int host_playing(void);                 /* 1 in any match, one player's too, till it is decided: nothing is written to the disk (host_log.c) */
int net_match(void);                    /* 1 in a two-player match, till it is decided: rollback is for this */
int net_stage(void);                    /* the stage, in a match or not */
int net_bars_top(void);                 /* where the life bars begin in the picture, from the top */
/* the fight as it stands, for the report of a finished game */
enum { END_KO, END_GREAT, END_DOUBLE_KO, END_TIME_UP };     /* GREAT: the winner lost no life */
typedef struct {
    int two;                            /* two players' match, in play */
    int fighting, decided;              /* a round goes on; it has just been decided */
    int round_no, need;                 /* the rounds before it, and the wins that end the match */
    int tag, stage;
    int winner, end, time;              /* the round's: 0, 1 or 2 for neither; END_*; the seconds left */
    struct {
        int chr, team[2], wins, life;   /* the fighter in play, the side's two (a tag match's), and the life left, 0 to 100 */
        int combo;                      /* its hits in a row so far, 0 for a single one, as the screen counts them */
    } side[2];
} NET_FIGHT;
void net_fight(NET_FIGHT* f);
uint64_t net_data_id(void);             /* the ROM set's data: the same on both sides, or they don't play */
uint32_t net_sum(int all);              /* the fight's sum, the same in every build; all: of every variable of the game,
                                           the same in one program only */
/* the game's variables as each of the last sums found them, to compare after a difference */
void net_dump_keep(int frame);
void net_dump(const char* path);        /* all of them into a file (NULL: none), at the session's end */

#endif
