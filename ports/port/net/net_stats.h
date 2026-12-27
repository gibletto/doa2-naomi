/*
 * net_stats.h  A match's names, ping, frames rolled back and input delay, as the front ends show them at the top of the
 * picture (net_stats.c)
 */

#ifndef NET_STATS_H
#define NET_STATS_H

#include <stdint.h>

/* over the life bars, from the left bar's left end to the right bar's right end. Each side has two rows at its end, the
   ping over the frames rolled back and the delay (6 letters at most), and its name next to them. The letters' own rows
   are STATS_TALL high from the texture's second on, with as much room over them as under them (net_stats_y) */
enum { STATS_X = 6, STATS_W = 628, STATS_H = 18, STATS_TALL = 16, STATS_COLS = 6 };

int net_stats_y(void);
int net_stats_read(void);       /* 1: something to show has changed since the last call */
int net_stats_shown(void);      /* 0: no match, or net_stats is off */
void net_stats_paint(uint32_t* px, int k);     /* into STATS_W by STATS_H ARGB pixels, each k by k */

#endif
