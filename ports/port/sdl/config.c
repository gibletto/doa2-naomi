/*
 * config.c  The settings file, doa2.cfg: "key = value" lines, each setting shown in it commented out with its default and
 * a note; and what the settings mean
 */

#include <ctype.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"
#include "naomi_host.h"

#define CONFIG "doa2.cfg"
#define CONFIG_KEYS 64

static struct {
    char key[32];
    char value[1024];
    int due;            /* changed, and not in the file yet */
} config[CONFIG_KEYS];
static int config_n = -1;       /* -1: not read yet */
static pthread_mutex_t config_lock = PTHREAD_MUTEX_INITIALIZER;     /* a change, and the thread that writes it */
static char config_path[1100];  /* "": no file, as a test run without a folder has none */

static char* parse_line(char* line, char** value) {
    char* eq = strchr(line, '=');
    char *k, *v, *end;
    if (line[0] == '#' || eq == NULL) {
        return NULL;
    }
    *eq = 0;
    for (k = line; *k == ' ' || *k == '\t'; k++) {
    }
    for (end = eq; end > k && (end[-1] == ' ' || end[-1] == '\t'); end--) {
    }
    *end = 0;
    for (v = eq + 1; *v == ' ' || *v == '\t'; v++) {
    }
    for (end = v + strcspn(v, "\r\n"); end > v && (end[-1] == ' ' || end[-1] == '\t'); end--) {
    }
    *end = 0;
    *value = v;
    return k;
}

static void keep(const char* key, const char* value) {
    int i;
    for (i = 0; i < config_n && strcmp(config[i].key, key) != 0; i++) {
    }
    if (i == CONFIG_KEYS) {
        return;
    }
    if (i == config_n) {
        config_n++;
        snprintf(config[i].key, sizeof config[i].key, "%s", key);
    }
    snprintf(config[i].value, sizeof config[i].value, "%s", value);
}

/* the settings on this build, each shown in the file commented out, with its default and a note */
enum { ON_PC = 1, ON_WIN = 2, ON_MISTER = 4 };
#if defined(CVS2_MISTER)
#define ON_HERE ON_MISTER
#elif defined(_WIN32)
#define ON_HERE (ON_PC | ON_WIN)
#else
#define ON_HERE ON_PC
#endif

static const struct {
    const char* key;
    const char* value;
    int where;
    const char* note;   /* lines, each written after "# " */
} settings[] = {
    { "rom", "roms", ON_PC,
      "Where the game's data is (MAME's set, doa2m.zip or doa2m.7z): the file, or its folder, in this folder or a full path" },
    { "country", "usa", ON_PC,
      "The board's country: usa, japan or export (F1's REGION sets it too, from the next start)" },
    { "freeplay", "off", ON_PC,
      "Free play: on (START starts a game, no coins) or off (F1's FREE PLAY sets it too)" },
    { "freeplay", "off", ON_MISTER,
      "Free play: on (Start starts a game, no coins) or off; the OSD's Game settings sets it too" },
    { "startup", "skip", ON_PC,
      "The arcade's start-up, half a minute's check of its boards: skip, or full (F1's BOARD CHECK sets it too, from\n"
      "the next start)" },
    { "sound_limit", "off", ON_PC, "The sound kept within range where loud voices meet the music: on, or off for the board's own mix, which clips\n"
      "there (F1's SOUND LIMIT sets it too)" },
    { "audio_device", "default", ON_PC, "The sound's output: default (the system's, followed as it changes), or an output by its name, or a part of it\n"
      "only one output's name has (any case). Not found, not opened or unplugged, the default plays (F1's SOUND\n"
      "OUTPUT lists the outputs, and sets it too)" },
    { "audio_exclusive", "off", ON_WIN, "The sound's output to itself (WASAPI's exclusive mode), for the least delay: on, or off to share it. Other\n"
      "programs on that output are silent while the game holds it, back while it is paused or not in front. Where\n"
      "it's refused (another program holds the output exclusively, or the output can't take the game's rate beside\n"
      "what it already plays) or fails, the output is shared, and the log says why (F1's SOUND MODE sets it too)" },
    { "volume", "100", ON_PC, "The game's volume, 0 (off) to 100 (the arcade's own level). In exclusive mode some sound cards ignore\n"
      "Windows' volume, so turn the game down here (F1's SOUND VOLUME sets it too)" },
    { "volume", "100", ON_MISTER, "The game's volume, 0 (off) to 100 (the arcade's own level); the OSD's Game settings sets it too" },
    { "rate", "arcade", ON_PC, "The game's frames a second, the sound kept in time with them: arcade (59.79, the default), arcade15 (59.01),\n"
      "dc (59.94) or a number from 57 to 61 (F1's RATE sets it too)" },
    { "rate", "arcade", ON_MISTER, "The game's frames a second, the sound kept in time with them: arcade (59.79, the default), arcade15 (59.01),\n"
      "dc (59.94) or a number from 57 to 61. Only the frames: the screen's mode and its line rate, 15 or 31 kHz, stay\n"
      "as they are set on the MiSTer" },
    { "scale", "integer", ON_PC, "Scaling: integer (the largest whole multiple of 640 by 480 that fits, so every pixel of the game's art is the\n"
      "same size), fit (as large as fits, at 4:3) or stretch (the whole window)" },
    { "pillars", "on", ON_PC, "Round a picture smaller than the window: on (thin lines and soft lamps) or off (black)" },
    { "fullscreen", "off", ON_PC, "Full screen: off, desktop (the whole screen at the desktop's mode) or exclusive (a display mode of its own:\n"
      "the desktop's size at 240 or 120 Hz where the display has them, else 60)" },
    { "fullscreen_kind", "desktop", ON_PC, "The full screen Alt+Enter goes to from a window: desktop or exclusive (the last chosen)" },
    { "refresh", "auto", ON_PC, "Exclusive full screen's refresh: auto, or 60 for 60 Hz" },
    { "vrr", "auto", ON_PC, "In a window, on: each frame shown at the game's own time, for a display and driver that follow it there\n"
      "too; else in the middle of the refresh nearest it. Exclusive full screen's pacing: a display with variable refresh (G-Sync, FreeSync) on follows\n"
      "the game's rate; without, each frame is held to a whole number of refreshes (60.02 Hz at 240 Hz, at the\n"
      "rate dc only). auto (NVIDIA's driver says; with no NVIDIA driver, the game's rate as in a window), on, or\n"
      "off for a display without (F1's VRR sets it too)" },
    { "vsync", "auto", ON_PC, "Each picture shown at a refresh: auto (off only where the display is slower than the game's rate and would\n"
      "hold it back), on, or off (no wait for the display; the picture may tear) (F1's VSYNC sets it too)" },
    { "renderer", "gpu", ON_PC, "What draws the picture: gpu (the graphics card; OpenGL where it has neither Vulkan nor Direct3D 12),\n"
      "gl (OpenGL) or soft (the CPU, at the arcade's 640 by 480)" },
    { "render", "exact", ON_PC, "soft's picture: exact, fast, lite, lite+fast, half, fast+half, nofog or nosort" },
    { "resolution", "auto", ON_PC, "The GPU's and GL's: drawn at auto (the size it is shown at, a whole multiple of 640 by 480) or 1 to 12 times\n"
      "640 by 480" },
    { "aa", "1", ON_PC, "The GPU's: 1 to 4, auto drawn that many times larger again, filtered down" },
    { "sprites", "sharp", ON_PC, "The GPU's sprites: sharp, smooth, pixel (the nearest texel) or arcade, each from the arcade's 640 by 480" },
    { "hud", "arcade", ON_PC, "The gauges, words and menus, by the GPU or GL: arcade (the arcade's own pixels), smooth or sharp" },
    { "ko_blur", "arcade", ON_PC, "The blur of the blow that ends a match: arcade (the arcade's own) or clear (the fighters stay sharp and the picture\n"
      "streaks outward) (F1's K.O. BLUR)" },
    { "profile", "off", ON_MISTER, "Where each frame's time goes, for finding out why it is slow: off, or log (doa2-profile.txt, written at the end)" },
    { "update_check", "on", ON_PC, "Whether a newer release is out: on or off. At each start it asks GitHub for the latest release's version\n"
      "(GitHub sees your IP address). A newer one shows in F1. It's downloaded and installed only when you pick UPDATE NOW" },
    { "update_remind", "on", ON_PC, "The note at the start when a newer release is out: on or off. F1 shows a newer one either way (F1's REMIND\n"
      "ME sets it too)" },
    { "profile", "off", ON_PC, "Where each frame's time goes: off, log (doa2-profile.txt, written at the end and at F4) or line (the log, and a\n"
      "line on the screen) (F1's PROFILE sets it too)" },
    { "console", "no", ON_WIN, "A console beside the game with what it reports, yes or no (started from a terminal, it writes there)" },
    { "log", "on", ON_PC, "The log of each run, last-run.log, for a bug report (the one before it: last-run.log.1): on or off. Off writes\n"
      "no log, and leaves the old ones as they are. Saves and settings are still saved" },
    { "log", "on", ON_MISTER, "The logs of each run, logs/last-run.log and logs/wrapper.log, for a bug report: on or off. Off writes no logs\n"
      "and leaves the old ones as they are. Saves and settings are still saved" },
    { "stage_textures", "smaller", ON_MISTER, "The stage's textures: smaller (one level, but not the ground's, on the five stages the core draws slowest), all\n"
      "(the same on every stage) or arcade (the arcade's own size)" },
    { "ko_blur", "clear", ON_MISTER, "The blur of the blow that ends a match: clear (the fighters stay sharp and the picture streaks outward; the scene is\n"
      "drawn once a frame, not twice) or arcade (the arcade's own)" },
    { "second_core", "on", ON_MISTER, "The drawing's work on the MiSTer's second processor, beside the game's: on (fewer late frames), or off (all on one,\n"
      "as before)" },
    { "catch_up", "leave", ON_MISTER, "When finished frames wait in a row for the screen, which makes the buttons answer later, the row is made shorter by:\n"
      "leave (one picture isn't shown, where the view changes anyway; the game itself goes on) or hold (the game stands still\n"
      "for one refresh of the screen, sooner and more often)" },
    { "menu_language", "auto", ON_PC | ON_MISTER, "The menus' language: en, ja or auto (the computer's). F5, or Y on a pad, changes it\n"
      "in the menus. The game's own language isn't this one" },
#ifdef DOA2_NETPLAY
    { "net_mode", "rollback", ON_MISTER, "Netplay: rollback (a frame goes on with a guess at the other player's buttons, put right when they come) or delay\n"
      "(each frame waits for both players'). If one side has delay, both play it" },
    { "net_mode", "rollback", ON_PC, "Netplay: rollback, or delay (no corrections: for a wired LAN). If one side has delay, both play it (F1's MODE)" },
    { "net_delay", "auto", ON_MISTER, "Netplay's frames of input delay in rollback: auto (from the ping, up to 2), auto_delay (up to 6: fewer and shorter\n"
      "corrections, for a long or uneven ping), auto_rollback (1) or 0 to 6" },
    { "net_delay", "auto", ON_PC, "Netplay's frames of input delay: auto (from the ping), auto_delay (more), auto_rollback (less) or 0 to 6\n"
      "(F1's INPUT DELAY)" },
    { "net_prediction", "8", ON_PC | ON_MISTER, "Netplay's most frames of rollback, 1 to 16 (0: none, as net_mode's delay): how far a side goes on without the other's\n"
      "buttons before it waits. Both sides play with the lower one of the two" },
    { "net_stats", "all", ON_PC | ON_MISTER, "In a netplay match, over the life bars: off, names, ping (names and ping), or all: the frames rolled back (R) and\n"
      "the input delay (D) too. F3 changes it in a match" },
    { "net_challenges", "on", ON_PC | ON_MISTER, "In the lobby without hosting: other players can challenge you (on), or you show as busy (off)" },
    { "net_direct", "off", ON_PC | ON_MISTER, "The lobby's matches go through its relay, which keeps your IP address from the other player (off). On: straight\n"
      "to the other player, when they have it on too. The ping can be lower, and you can see each other's IP address" },
    { "net_lobby", "https://decomp-lobby.com", ON_PC | ON_MISTER, "The online lobby's server (PLAY ONLINE on the netplay page). It's only contacted once you open the lobby.\n"
      "off: none" },
    { "net_stun", "stun.l.google.com:19302", ON_PC | ON_MISTER, "A STUN server (NAME:PORT) that tells a host its own address, for its code: asked only when you host or join by a\n"
      "code. off: none, and no code" },
#endif
};
#define SETTINGS ((int)(sizeof settings / sizeof settings[0]))

/* how the file starts, or the part added to an older one */
#define TEMPLATE_HOW "To change a setting, remove the # at the start of its line and set its value"
#ifndef CVS2_MISTER
#define TEMPLATE_MORE "# The game keeps the controls (F1) and the window's size here too.\n"
#else
#define TEMPLATE_MORE ""
#endif

static int setting_here(int i) {
    return (settings[i].where & ON_HERE) != 0;
}

/* the line names the key, commented out or not */
static int mentions(const char* line, const char* key) {
    size_t n = strlen(key);
    line += strspn(line, " \t#");
    if (strncmp(line, key, n) != 0) {
        return 0;
    }
    line += n;
    line += strspn(line, " \t");
    return *line == '=';
}

/* doa2.cfg made from the settings, or each setting the file doesn't name added at its end, commented out: the
   player's own lines are kept as they are */
static void config_template(void) {
    char line[1100];
    char seen[SETTINGS];
    int marked = 0, missing = 0, ended = 1, exists, i;
    FILE* f = fopen(config_path, "r");
    memset(seen, 0, sizeof seen);
    exists = f != NULL;
    while (f != NULL && fgets(line, sizeof line, f) != NULL) {
        size_t n = strlen(line);
        marked |= strstr(line, TEMPLATE_HOW) != NULL;
        for (i = 0; i < SETTINGS; i++) {
            seen[i] |= mentions(line, settings[i].key);
        }
        ended = n > 0 && line[n - 1] == '\n';
    }
    if (f != NULL) {
        fclose(f);
    }
    for (i = 0; i < SETTINGS; i++) {
        missing += setting_here(i) && !seen[i];
    }
    if (missing == 0 || (f = fopen(config_path, exists ? "a" : "w")) == NULL) {
        return;
    }
    if (!ended) {
        fputs("\n", f);
    }
    if (!exists) {
        fputs("# doa2.cfg: the game's settings, one \"key = value\" a line; a line that starts with # is a note.\n"
              "# " TEMPLATE_HOW ". Each is shown with its default.\n" TEMPLATE_MORE,
              f);
    } else if (!marked) {
        fputs("\n# The settings this version reads, each with its default.\n# " TEMPLATE_HOW ".\n", f);
    }
    for (i = 0; i < SETTINGS; i++) {
        if (setting_here(i) && !seen[i]) {
            const char* s = settings[i].note;
            fputs("#\n", f);
            while (*s != 0) {
                size_t n = strcspn(s, "\n");
                fprintf(f, "# %.*s\n", (int)n, s);
                s += n + (s[n] == '\n');
            }
            fprintf(f, "# %s = %s\n", settings[i].key, settings[i].value);
        }
    }
    fclose(f);
    host_log(exists ? CONFIG ": %d settings it didn't name added, commented out" : CONFIG ": made, its %d settings commented out",
             missing);
}

/* a yes or no setting, as players write it: its own words (all and earned, on and off), on, yes, true or 1, and off,
   no, false or 0, in any case; anything else is said in the log and taken as def */
static int word_is(const char* v, const char* w) {
    for (; *v != 0 && *w != 0; v++, w++) {
        if (tolower((unsigned char)*v) != *w) {
            return 0;
        }
    }
    return *v == 0 && *w == 0;
}

static int config_flag(const char* key, const char* yes, const char* no, int def) {
    const char* v = config_get(key);
    if (v == NULL) {
        return def;
    }
    if (word_is(v, yes) || word_is(v, "on") || word_is(v, "yes") || word_is(v, "true") || word_is(v, "1")) {
        return 1;
    }
    if (word_is(v, no) || word_is(v, "off") || word_is(v, "no") || word_is(v, "false") || word_is(v, "0")) {
        return 0;
    }
    host_log("%s: \"%s\" is neither %s nor %s; %s", key, v, yes, no, def ? yes : no);
    return def;
}

/* the settings taken in, and the file made or the ones it lacks added; a run that keeps nothing has no file */
void config_read(void) {
    char line[1100];
    const char* name = host_save_path(CONFIG);
    FILE* f;
    config_n = 0;
    snprintf(config_path, sizeof config_path, "%s", name != NULL ? name : "");
    save_mend(config_path, 0);
    f = fopen(config_path, "r");
    while (f != NULL && fgets(line, sizeof line, f) != NULL) {
        char* v;
        char* k = parse_line(line, &v);
        if (k != NULL) {
            keep(k, v);
        }
    }
    if (f != NULL) {
        fclose(f);
    }
#ifndef CVS2_MISTER
    if (config_path[0] != 0 && !config_test_run()) {
        config_template();
    }
#endif
}

/* a test's run, or a scripted one: nothing of the player's is changed */
int config_test_run(void) {
    return getenv("DOA2_FRAMES") != NULL || getenv("DOA2_HUNT") != NULL || getenv("DOA2_HIDDEN") != NULL;
}

/* a setting that can say who or where the player is: the log has only that it was changed */
static int config_private(const char* key) {
    return strcmp(key, "audio_device") == 0 || strcmp(key, "net_lobby") == 0 || strcmp(key, "net_stun") == 0;
}

/* the settings that aren't their defaults, for the log: "key = value, ..."; not where the data is, nor the controls */
void config_changed(char* out, size_t size) {
    size_t n = 0;
    int i;
    out[0] = '\0';
    for (i = 0; i < SETTINGS; i++) {
        const char* v = config_get(settings[i].key);
        if (setting_here(i) && v != NULL && strcmp(v, settings[i].value) != 0 && strcmp(settings[i].key, "rom") != 0 && n < size) {
            n += (size_t)snprintf(out + n, size - n, "%s%s = %s", n != 0 ? ", " : "", settings[i].key,
                                   config_private(settings[i].key) && !word_is(v, "off") ? "(the player's own)" : v);
        }
    }
}

/* log = off in doa2.cfg, or DOA2_LOG=off (or 0) for a run: no log written */
int config_log_off(void) {
    const char* e = getenv("DOA2_LOG");
    if (e != NULL) {
        return word_is(e, "off") || word_is(e, "0");
    }
    return !config_flag("log", "on", "off", 1);
}

/* the board's countries, as doa2.cfg names them, by the board's own numbers */
const char* const host_country_names[HOST_COUNTRIES] = { "japan", "usa", "export" };

/* for the menus' REGION */
int config_country(void) {
    const char* v = config_get("country");
    int i;
    for (i = 0; v != NULL && i < HOST_COUNTRIES; i++) {
        if (word_is(v, host_country_names[i])) {
            return i;
        }
    }
    return HOST_COUNTRY_USA;
}

int config_freeplay(void) {
    return config_flag("freeplay", "on", "off", 0);
}

int config_startup_full(void) {
    const char* v = config_get("startup");
    return v != NULL && strcmp(v, "full") == 0;
}

const char* config_get(const char* key) {
    int i;
    if (config_n < 0) {
        config_read();
    }
    for (i = 0; i < config_n; i++) {
        if (strcmp(config[i].key, key) == 0) {
            return config[i].value[0] != 0 ? config[i].value : NULL;
        }
    }
    return NULL;
}

/* a server's address: def when the file doesn't name the key; "off" for off, and for a line with nothing after the = */
const char* config_server(const char* key, const char* def) {
    const char* v = config_get(key);
    int i;
    for (i = 0; v == NULL && i < config_n; i++) {
        if (strcmp(config[i].key, key) == 0) {
            return "off";
        }
    }
    return v == NULL ? def : word_is(v, "off") ? "off" : v;
}

int config_delay_only(void) {
    const char* v = config_get("net_mode");
    return v != NULL && strcmp(v, "delay") == 0;
}

const char* config_net_delay(void) {
    const char* v = config_get("net_delay");
    return v == NULL ? "auto" : v;
}

/* rate: arcade (the board at 31 kHz, Kamui's JAMMA 31 kHz mode: 852 by 530 at 27 MHz), arcade15 (at 15 kHz: 852 by
   537 interlaced at 13.5 MHz, a frame each field), both as its library sets the board; dc (858 by 525 at 27 MHz) or 57
   to 61; DOA2_FPS, for a test, any (0 as fast as it goes) */
const char* config_rate_word(void) {
    return config_get("rate");
}

void config_rate_set(const char* word) {
    config_set("rate", word);
}

double config_rate(void) {
    const char* fps = getenv("DOA2_FPS");
    const char* r = config_rate_word();
    double hz;
    if (fps != NULL) {
        return atof(fps);
    }
    if (r != NULL && strcmp(r, "dc") == 0) {
        return 27000000.0 / (858.0 * 525.0);
    }
    if (r != NULL && strcmp(r, "arcade15") == 0) {
        return 2 * 13500000.0 / (852.0 * 537.0);
    }
    hz = r != NULL ? atof(r) : 0;
    return hz >= 57 && hz <= 61 ? hz : 27000000.0 / (852.0 * 530.0);
}

#ifndef CVS2_MISTER
int config_on(const char* key) {
    const char* v = config_get(key);
    return v != NULL && strcmp(v, "on") == 0 ? 1 : v != NULL && strcmp(v, "off") == 0 ? 0 : -1;
}
#endif

/* the line added to text, with its newline */
static int add_line(char** text, size_t* len, const char* line) {
    size_t n = strlen(line);
    char* grown = realloc(*text, *len + n + 2);
    if (grown == NULL) {
        return 0;
    }
    *text = grown;
    memcpy(*text + *len, line, n + 1);
    *len += n;
    if ((*text)[*len - 1] != '\n') {
        (*text)[(*len)++] = '\n';
        (*text)[*len] = 0;
    }
    return 1;
}

static void config_write(const char* key, const char* value);

/* the settings changed since, into the file: by save_later.c's thread */
static void config_job(void) {
    char key[sizeof config[0].key], value[sizeof config[0].value];
    int i;
    for (i = 0; i < CONFIG_KEYS; i++) {
        int due;
        pthread_mutex_lock(&config_lock);
        due = i < config_n && config[i].due;
        if (due) {
            config[i].due = 0;
            memcpy(key, config[i].key, sizeof key);
            memcpy(value, config[i].value, sizeof value);
        }
        pthread_mutex_unlock(&config_lock);
        if (due) {
            config_write(key, value);
        }
    }
}

void config_set(const char* key, const char* value) {
    int i;
    config_get(key);        /* read first */
    pthread_mutex_lock(&config_lock);
    keep(key, value);
    for (i = 0; i < config_n && strcmp(config[i].key, key) != 0; i++) {
    }
    if (i < config_n) {
        config[i].due = 1;
    }
    pthread_mutex_unlock(&config_lock);
    save_job(config_job);
}

/* the file's text put in its place, on Windows with that system's line ends */
static int config_put(const char* text, size_t len) {
#ifdef _WIN32
    char* wide = malloc(2 * len + 1);
    size_t i, n = 0;
    int ok;
    if (wide == NULL) {
        return 0;
    }
    for (i = 0; i < len; i++) {
        if (text[i] == '\n') {
            wide[n++] = '\r';
        }
        wide[n++] = text[i];
    }
    ok = save_file(config_path, wide, n);
    free(wide);
    return ok;
#else
    return save_file(config_path, text, len);
#endif
}

/* the key's line is changed in place; else it goes after its line commented out (the template's), or at the end. A
   missing file starts as the template */
static void config_write(const char* key, const char* value) {
    char* text = NULL;
    size_t len = 0;
    char line[1100], copy[1100], set[1100];
    int done = 0, noted = -1, short_of = 0, i;
    FILE* f;
    snprintf(set, sizeof set, "%s = %s\n", key, value);
    if (config_path[0] == 0) {
        return;
    }
    if ((f = fopen(config_path, "r")) == NULL) {
        config_template();
    } else {
        fclose(f);
    }
    f = fopen(config_path, "r");
    for (i = 0; f != NULL && fgets(line, sizeof line, f) != NULL; i++) {
        char* v;
        snprintf(copy, sizeof copy, "%s", line);
        if (parse_line(copy, &v) == NULL && noted < 0 && line[strspn(line, " \t")] == '#' && mentions(line, key)) {
            noted = i;
        }
    }
    if (f != NULL) {
        fclose(f);
    }
    f = fopen(config_path, "r");
    for (i = 0; f != NULL && fgets(line, sizeof line, f) != NULL; i++) {
        char* v;
        char* k;
        snprintf(copy, sizeof copy, "%s", line);
        k = parse_line(copy, &v);
        if (k != NULL && strcmp(k, key) == 0) {
            if (done) {
                continue;
            }
            snprintf(line, sizeof line, "%s", set);
            done = 1;
        }
        if (!add_line(&text, &len, line)) {
            short_of = 1;
            break;
        }
    }
    if (f != NULL) {
        fclose(f);
    }
    if (!done && noted >= 0) {
        /* again, the new line after the commented one, if the key had no line of its own */
        free(text);
        text = NULL;
        len = 0;
        f = fopen(config_path, "r");
        for (i = 0; f != NULL && fgets(line, sizeof line, f) != NULL; i++) {
            if (!add_line(&text, &len, line) || (i == noted && !add_line(&text, &len, set))) {
                short_of = 1;
                break;
            }
        }
        if (f != NULL) {
            fclose(f);
        }
        done = 1;
    }
    if (!short_of && (done || add_line(&text, &len, set))) {        /* no memory for it all: the file left as it is */
        if (!config_put(text, len)) {
            host_log("%s couldn't be written", CONFIG);
        }
    }
    free(text);
}

