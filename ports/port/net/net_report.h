/*
 * net_report.h  A finished netplay game as one line of whole numbers (net_report.c), for the lobby's records
 */

#ifndef NET_REPORT_H
#define NET_REPORT_H

enum { REPORT_TEXT = 420 };

void net_report_begin(void);                /* a session or a match of the lobby's begins */
void net_report_frame(unsigned frame);      /* each frame as it has run, one run again too */
int net_report_take(char text[REPORT_TEXT]);    /* 1 when a game has finished: its line */

#endif
