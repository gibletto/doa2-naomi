/*
 * net_ask.c  Which servers a run may ask: a player's those of doa2.cfg, a script's only this machine and this network
 */

#include <stdlib.h>
#include <string.h>

#include "naomi_host.h"
#include "net_ask.h"

int ask_scripted(void) {
    static const char* const by[] = { "DOA2_FRAMES", "DOA2_HUNT", "DOA2_HIDDEN", "DOA2_KEYS", "DOA2_INPUT", "DOA2_SCRIPTED" };
    size_t i;
    for (i = 0; i < sizeof by / sizeof by[0]; i++) {
        if (getenv(by[i]) != NULL) {
            return 1;
        }
    }
    return 0;
}

/* the log has a server's name where it is the one every player asks, not one of a player's own */
static const char* server_words(const char* host) {
    static const char* const known[] = { "decomp-lobby.com", "stun.l.google.com", "api.github.com", "github.com" };
    size_t i;
    for (i = 0; i < sizeof known / sizeof known[0]; i++) {
        if (strcmp(host, known[i]) == 0) {
            return host;
        }
    }
    return "a server";
}

void ask_name(const char* host) {
    if (strcmp(host, "localhost") == 0 || strspn(host, "0123456789.") == strlen(host)) {
        return;         /* this machine, or an address: nothing is looked up */
    }
    if (ask_scripted()) {
        host_log("network: a script's run would ask %s: stopped", host);      /* the test's own name */
        exit(9);
    }
    host_log("network: asking %s", server_words(host));
}
