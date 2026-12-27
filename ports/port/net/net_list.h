/*
 * net_list.h  A recorded match played through a session, for tests (net_list.c)
 */

#ifndef NET_LIST_H
#define NET_LIST_H

#include "naomi_input.h"

int net_list_on(void);          /* DOA2_NET_LIST is set; the list read at the first call */
int net_list_swap(void);        /* DOA2_NET_LIST_SWAP=1, on both sides: the host plays player 2, and the other player 1 */
int net_list_waits(void);       /* 1 until its last file is in: no frame is played on a guess before that */
/* a side's input for the frame that comes after so many more, and the coin with it */
uint32_t net_list_own(int side, int more, int* coin);
/* before a frame of the game: the files that go in there, its vertical blanks, and whether its input is the list's. sure: no guess */
void net_list_before(HOST_INPUT* in, int sure);
void net_list_after(void);
void net_list_report(void);

#endif
