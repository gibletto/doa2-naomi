/*
 * net_ask.h  Which servers a run may ask (net_ask.c)
 */

#ifndef NET_ASK_H
#define NET_ASK_H

int ask_scripted(void);         /* 1 in a run by a script or a test: it asks no server but those its environment names */
void ask_name(const char* host);    /* before host is looked up. A script's run that is about to ask another machine's
                                       name stops there, with exit code 9 */

#endif
