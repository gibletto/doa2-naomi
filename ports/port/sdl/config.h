/*
 * config.h  What doa2.cfg's settings mean (config.c)
 */

#ifndef CONFIG_H
#define CONFIG_H

enum { HOST_COUNTRY_JAPAN, HOST_COUNTRY_USA, HOST_COUNTRY_EXPORT, HOST_COUNTRIES };     /* the board's own numbers */
extern const char* const host_country_names[HOST_COUNTRIES];
extern int host_country;                    /* the one this run started with (main_sdl.c) */

void config_read(void);                     /* at the start; config_get does it when nothing has */
int config_test_run(void);                  /* 1 in a test's or a script's run */
void config_changed(char* out, size_t size);     /* the settings not at their defaults, for the log */
int config_log_off(void);
int config_country(void);
int config_freeplay(void);
int config_startup_full(void);              /* startup = full: the arcade's own check of its boards first */
extern int host_startup_full;               /* as this run started (main_sdl.c) */
const char* config_server(const char* key, const char* def);      /* "off": none */
int config_delay_only(void);                /* net_mode = delay: no rollback */
const char* config_net_delay(void);     /* net_delay, or what it is without a line in the file */
int config_on(const char* key);             /* 1 on, 0 off, -1 neither */
double config_rate(void);                   /* the game's frames a second */
const char* config_rate_word(void);         /* as doa2.cfg has it, or NULL */
void config_rate_set(const char* word);

#endif
