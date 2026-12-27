/*
 * naomi_host.h  What the port supplies in place of the NAOMI board and Sega's libraries
 */

#ifndef NAOMI_HOST_H
#define NAOMI_HOST_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* main RAM, mapped at its arcade address, where the game keeps buffers; and a second time where the SH-4 sees it
   uncached, which the game's loader writes through */
#define NAOMI_RAM_BASE  0x0C000000u
#define NAOMI_RAM_SIZE  0x02000000u
#define NAOMI_RAM_P2    0xAC000000u
#define PROGRAM_BASE    0x0C020000u
#define PROGRAM_END     0x0C217E00u
#define FRAME_US        16683       /* 858 by 525 at 27 MHz: 59.94 Hz */
#define GAME_STACK_SIZE 0x100000

/* a word of the program's data that points at what the host defines (port/tools/gen_host.py) */
typedef struct {
    char* at;
    char* to;
} HOST_RELOC;

extern const HOST_RELOC host_reloc[];

/* the C's data the host finds by its address in the program */
typedef struct {
    uint32_t address;
    char* at;
} HOST_PLACE;

extern const HOST_PLACE host_place[];

/* .data and .bss, between port/game/span_begin.c and span_end.c */
typedef struct {
    char* data;
    char* data_end;
    char* bss;
    char* bss_end;
} HOST_SPAN;

typedef struct {
    void (*main)(void);
    const HOST_RELOC* reloc;
    HOST_SPAN span;
    const HOST_PLACE* place;
} HOST_PROGRAM;

extern const HOST_PROGRAM arc_program;

/* naomi_board.c */
const char* naomi_board_start(const HOST_PROGRAM* p, const char* rom);    /* NULL, or what is wrong */
const char* naomi_board_restart(void);      /* the game as at power on, its cartridge and backup kept: NULL, or what is wrong */
int naomi_run_frame(void);                  /* to the next nlWaitVSync; 0 when the game has ended */
/* the next frame's vertical blanks as they fell elsewhere, in place of nl_vwait_count at its start: so many there, and n
   more, NAOMI_BLANKS at most, each once so many numbers were drawn in the frame (vblank_func draws one too) */
#define NAOMI_BLANKS 8
void naomi_blanks(int waited, const int* drawn, int n);
void naomi_blanks_end(void);                /* those the frame just run didn't come to */
unsigned naomi_frames(void);
uint32_t naomi_rand_seed(void);
uint32_t host_game_sum(void);               /* program.c: a checksum of the fight, the same in every build */
void host_game_state(FILE* f);
uint64_t host_time_us(void);                /* the board's clock: the frames' lengths so far */
uint64_t host_clock_us(void);               /* the host's */
void host_present(void);                    /* the front end's: the frame the game has drawn */

/* the game's thread at the host's float mode, and back at its own */
uint32_t host_float_mode(void);
void host_float_mode_back(uint32_t was);
void host_float_mode_game(void);                /* the game's, for a thread that does its work */

/* a block kept to the end: the sound RAM */
#define SH4_RAM_SIZE NAOMI_RAM_SIZE
#define host_ram_size NAOMI_RAM_SIZE
void* host_keep_block(size_t size);

/* naomi_rom.c, naomi_7z.c, naomi_zip.c, naomi_5881.c */
typedef struct NAOMI_ZIP NAOMI_ZIP;
const char* naomi_rom_open(const char* path);
int naomi_rom_read(uint32_t at, void* to, uint32_t n);
uint32_t naomi_rom_program(uint8_t* p, uint32_t room);
int naomi_7z_read(const char* path, uint8_t* (*want)(const char* name, uint32_t size));
NAOMI_ZIP* naomi_zip_open(const char* path);
void naomi_zip_close(NAOMI_ZIP* z);
int naomi_zip_has(const NAOMI_ZIP* z, const char* name, uint32_t size);
uint32_t naomi_zip_crc(const NAOMI_ZIP* z, const char* name);
int naomi_zip_read(NAOMI_ZIP* z, const char* name, uint8_t* dst, uint32_t size, void (*on_step)(uint32_t done));
void naomi_5881_read(const uint8_t* rom, uint32_t rom_size, uint32_t at, uint32_t game_key, uint32_t sequence_key,
                     uint8_t* out, uint32_t n);
uint32_t host_crc32(uint32_t c, const uint8_t* p, size_t n);    /* from 0xFFFFFFFF; its complement is the CRC */

/* restart.c */
int host_restart_keep(const HOST_PROGRAM* program);     /* before anything of it runs; 0: no memory */
void host_restart_spans(void);
extern uint32_t host_tex_serials;

void host_divzero_install(void);            /* a division by 0 gives 0, as on the board (port/sys) */
int host_poll(void);                        /* a loop waits: 1 once it may wait no longer */

/* the log, each line stamped with its frame (port/sys/host_log.c). Never in it: an address, a code, a sign-in, a name */
void host_log(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
int host_log_full(void);                    /* a test's run: DOA2_LOG=full, or one that is timed (DOA2_PROF) */
#define host_detail(...) (host_log_full() ? host_log(__VA_ARGS__) : (void)0)    /* what a player's log has no room for */
void host_log_now(void);                    /* what waits for the match's end is written: something is wrong */
void host_log_broken(void);                 /* a crash: the same, and every line after it at once */
/* while a match is on nothing is written to the disk */
extern int host_quiet;                      /* it is on: what is to be written waits */
void host_quiet_turn(void);                 /* each turn of the main loop */
void host_quiet_end(void);                  /* a menu, a restart, the end: all that waits is written */
/* what is written, by a thread of its own (port/sys/save_later.c) */
void save_job(void (*job)(void));
void save_go(void);
void save_wait(void);                       /* till all of it is written, 3 s at most */
int save_file(const char* name, const void* data, size_t size);     /* never half written; 0: not written */
void save_mend(const char* name, size_t size);
void save_backup_read(const void* data, size_t size);
void save_backup(const char* name, const void* data, size_t size, size_t skip, size_t skip_end);
extern void (*host_log_also)(const char* line);     /* a front end's: each line, with its time and newline */
extern uint64_t host_load_us;    /* spent reading the cartridge so far */
void host_stub(const char* name);           /* a routine the port doesn't have was called: said once */

/* the front end's folder for the backup */
const char* host_save_path(const char* name);

/* the settings file, doa2.cfg (config.c) */
const char* config_get(const char* key);     /* or NULL */
void config_set(const char* key, const char* value);

/* nl_am.c */
void nla_frame_input(void);                 /* each vertical blank: the I/O board's report from host_input() */
extern int host_freeplay;
extern int64_t host_shared_clock;      /* netplay: the host's clock, from which both sides' run; 0 for this machine's own */
extern int host_test_menu;      /* a front end that can start the game again sets it: the game ends where it asks for the test menu */
void task_end(void);            /* task.c, for a restart */
void board_end(void);           /* naomi_board.c: the frame is the last, and never returns */
extern int host_skip_startup;   /* set before the start: no half minute's I/O check, the game begins at once */

#endif
