/*
 * lobby_report.c  Finished games on their way to the server (lobby_report.h): each is kept till the server has it, in a
 * file too, so leaving the match or closing the game loses none. They go over a connection of its own that's only open
 * while there is one to send. The server keeps a game only when both players' reports are the same. Why a match ended
 * goes the same way, for the server's log.
 */

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lobby_link.h"
#include "lobby_report.h"
#include "naomi_host.h"

enum { WAITING = 8, TRIES = 5, AGAIN_MS = 5000, ANSWER_MS = 20000 };

typedef struct {
    char id[24], text[LINK_LINE];       /* the match, and what's said: REPORT n key numbers, or END key why seconds */
} REPORT;

static char match_id[24], match_key[36];
static int games;               /* the match's so far */
static int playing;             /* it hasn't been told as over */
static REPORT list[WAITING];
static int nlist, said, tries;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;     /* the program can end from another thread than the game's */
static LINK* sock;
static double retry_at, said_at;
static char path[512], at[160];         /* the file, and the server its games are for */
static void (*log_line)(const char* fmt, ...);

/* the game's number in its match, which the server answers with; 0 for the match's end */
static int number(const REPORT* r) {
    return strncmp(r->text, "REPORT ", 7) == 0 ? atoi(r->text + 7) : 0;
}

/* the file: a line each, the server, the match and what's said. It's gone once they all are */
static int owed;                /* the list changed in a match: the file is written after it */

static void keep(int now) {
    static char text[WAITING * (sizeof at + sizeof list[0] + 4)];
    char tmp[sizeof path + 4];
    FILE* f;
    size_t n = 0;
    int i;
    owed = host_quiet && !now;
    if (owed) {
        return;
    }
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    if (nlist == 0) {
        remove(tmp);
        remove(path);
        return;
    }
    for (i = 0; i < nlist; i++) {
        n += (size_t)snprintf(text + n, sizeof text - n, "%s %s %s\n", at, list[i].id, list[i].text);
    }
    f = link_secret_file(tmp);      /* made so that only this user can read it, which it stays */
    if (f == NULL || fclose(f) != 0 || !save_file(path, text, n)) {
        log_line("lobby: finished games not sent yet couldn't be saved");
    }
}

void report_start(const char* file, const char* server, void (*log)(const char* fmt, ...)) {
    char line[LINK_LINE + 200], to[160];
    FILE* f;
    if (log_line != NULL) {
        return;
    }
    log_line = log;
    snprintf(path, sizeof path, "%s", file);
    snprintf(at, sizeof at, "%s", server);
    save_mend(path, 0);
    if ((f = fopen(path, "r")) == NULL) {
        return;
    }
    while (nlist < WAITING && fgets(line, sizeof line, f) != NULL) {
        REPORT* r = &list[nlist];
        if (sscanf(line, "%159s %23[a-z0-9] %511[^\r\n]", to, r->id, r->text) == 3 && strcmp(to, at) == 0 &&
            (strncmp(r->text, "REPORT ", 7) == 0 || strncmp(r->text, "END ", 4) == 0)) {
            nlist++;
        }
    }
    fclose(f);
}

void report_match(const char* id, const char* key) {
    pthread_mutex_lock(&lock);
    snprintf(match_id, sizeof match_id, "%s", id);
    snprintf(match_key, sizeof match_key, "%s", key);
    games = 0;
    playing = key[0] != 0;
    pthread_mutex_unlock(&lock);
}

void report_game(const char* numbers) {
    REPORT* r;
    pthread_mutex_lock(&lock);
    r = &list[nlist];
    games++;
    if (match_key[0] != 0 && nlist < WAITING) {
        memcpy(r->id, match_id, sizeof r->id);
        if (snprintf(r->text, sizeof r->text, "REPORT %d %s %s", games, match_key, numbers) < (int)sizeof r->text) {
            nlist++;
            keep(0);
        }
    }
    pthread_mutex_unlock(&lock);
}

void report_end(const char* why, int seconds) {
    REPORT* r;
    pthread_mutex_lock(&lock);
    r = &list[nlist];
    if (playing) {
        playing = 0;
        if (nlist < WAITING) {
            memcpy(r->id, match_id, sizeof r->id);
            nlist += snprintf(r->text, sizeof r->text, "END %s %s %d", match_key, why, seconds) < (int)sizeof r->text;
        }
        keep(1);        /* the program may have no time left */
        log_line("lobby: the match ended: %s, after %d s", why, seconds);
    }
    pthread_mutex_unlock(&lock);
}

static void hang_up(void) {
    link_close(sock);
    sock = NULL;
    said = 0;
}

static void drop_first(void) {
    memmove(list, list + 1, (size_t)(--nlist) * sizeof list[0]);
    memset(&list[nlist], 0, sizeof list[0]);
    said = tries = 0;
    keep(0);
}

static void tick(double now_ms, const char* game, const char* token) {
    char line[LINK_LINE];
    if (owed && !host_quiet) {
        keep(0);
    }
    if (nlist == 0) {
        return;
    }
    if (sock == NULL) {
        if (now_ms < retry_at) {
            return;
        }
        snprintf(line, sizeof line, "/api/report?game=%s&id=%s", game, list[0].id);
        sock = link_open(at, line, token);
        said_at = now_ms;
    }
    while (sock != NULL && said && link_read(sock, line)) {
        if (strncmp(line, "OK ", 3) == 0 && atoi(line + 3) == number(&list[0])) {
            char id[sizeof list[0].id];
            memcpy(id, list[0].id, sizeof id);
            if (number(&list[0]) > 0) {
                log_line("lobby: the server has the match's game %d", number(&list[0]));
            }
            drop_first();
            if (nlist == 0 || strcmp(list[0].id, id) != 0) {
                hang_up();
                return;
            }
        }
    }
    if (sock != NULL && !said && link_state(sock) == LINK_OPEN) {
        link_say(sock, list[0].text);
        said = 1, said_at = now_ms;
    }
    if (sock == NULL || link_state(sock) == LINK_OVER || now_ms - said_at > ANSWER_MS) {
        int status = sock != NULL ? link_status(sock) : 0, heard = said;
        int refused = status >= 400 && status < 500 && status != 429;
        log_line("lobby: %s not sent (%s, %d, after %.1f s)",
                 number(&list[0]) > 0 ? "a finished game" : "why the match ended",
                 heard ? "no answer" : "no connection", status, (now_ms - said_at) / 1000);
        hang_up();
        retry_at = now_ms + AGAIN_MS;
        /* one the server won't have is let go: only a count is lost. With no way to the server, it waits */
        if (refused || (heard && ++tries == TRIES)) {
            drop_first();
        }
    }
}

void report_tick(double now_ms, const char* game, const char* token) {
    pthread_mutex_lock(&lock);
    tick(now_ms, game, token);
    pthread_mutex_unlock(&lock);
}
