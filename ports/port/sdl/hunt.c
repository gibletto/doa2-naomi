/*
 * hunt.c  A scripted run for comparing a fight with an emulator, or with another host's build, or a replay to watch:
 * both players' input from a script that waits on the game's memory, and the game's work dumped each game frame
 *
 *   DOA2_HUNT=script  DOA2_HUNT_SYMS=name=addr,...  DOA2_HUNT_TRACE=file
 *   DOA2_HUNT_LIST=file: what each frame got, and the sum of what it left, for a session to play the same (port/net/net_list.c)
 *   DOA2_HUNT_LOG=0: no line where the script's trace lines turn tracing on or off, or where it ends
 *
 * A game frame is a new value at the symbol frame_cnt. "load FILE" writes a file's blocks into the game's memory: each
 * an address, a length and its bytes. "dump FILE" names the blocks each traced frame keeps, as addresses and lengths.
 *
 * "files on" holds the game's tasks but its loader, which loads what LOAD_WORK asks for; "files off" lets them go on.
 *
 * The script's "sym NAME ADDR" lines name addresses as DOA2_HUNT_SYMS does, before the lines that use them.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "naomi_host.h"
#include "naomi_input.h"
#include "state_pages.h"
#include "hunt.h"

#ifdef DOA2_COVERAGE
void __gcov_reset(void);
void __gcov_dump(void);
#endif

#define MAX_SYMS 32

enum { OP_WAIT, OP_WAITNE, OP_UNTIL, OP_FRAMES, OP_HOLD, OP_COIN, OP_POKE, OP_KEEP, OP_UNKEEP, OP_TIMER, OP_TRACE, OP_LOAD, OP_FILES, OP_QUIT };

/* the game's: chr_load.c, task.h */
void load_start(int32_t wait);
uint32_t task_state(uint32_t no);
void task_pause(uint8_t no);
void task_restart(uint8_t no);
enum { TASK_LOAD = 17, TASK_MAX };

typedef struct {
    int op, size, n, line;
    uint32_t addr, val, keys[2];
    char* name;
} OP;

static OP* ops;                     /* as many as the script has: a whole match's frames, or a few hundred */
static int nops, room, pc, left;
static uint32_t held[2];
static int coin_now;
static struct {
    char name[32];
    uint32_t addr;
} syms[MAX_SYMS];
static int nsyms;
typedef struct {
    uint32_t addr, len;
} BLOCK;
static BLOCK* dumps;
static int ndumps;
static FILE* trace;
static FILE* list;
static int tracing;
static int quiet;                   /* DOA2_HUNT_LOG=0 */
static int ended;                   /* its end logged */
static uint32_t timer_addr, last_timer = 0xFFFFFFFF;

static uint32_t sym(const char* name) {
    int i;
    for (i = 0; i < nsyms; i++) {
        if (strcmp(syms[i].name, name) == 0) {
            return syms[i].addr;
        }
    }
    fprintf(stderr, "hunt: no symbol %s\n", name);
    exit(2);
}

/* NAME, NAME+OFF or a number */
static uint32_t addr_of(const char* s) {
    char name[32];
    const char* plus = strchr(s, '+');
    size_t n = plus ? (size_t)(plus - s) : strlen(s);
    if (s[0] >= '0' && s[0] <= '9') {
        return (uint32_t)strtoul(s, NULL, 0);
    }
    if (n >= sizeof name) {
        n = sizeof name - 1;
    }
    memcpy(name, s, n);
    name[n] = 0;
    return sym(name) + (plus ? (uint32_t)strtoul(plus + 1, NULL, 0) : 0);
}

static uint32_t keys_of(const char* s) {
    static const struct {
        const char* name;
        uint32_t bit;
    } keys[] = {
        { "start", JVS_START }, { "service", JVS_SERVICE }, { "up", JVS_UP }, { "down", JVS_DOWN }, { "left", JVS_LEFT },
        { "right", JVS_RIGHT },
        { "b1", JVS_B1 }, { "b2", JVS_B2 }, { "b3", JVS_B3 }, { "b4", JVS_B4 }, { "b5", JVS_B5 },
        { "b6", JVS_B6 },
    };
    uint32_t bits = 0;
    char buf[128], *t;
    size_t i;
    snprintf(buf, sizeof buf, "%s", s);
    for (t = strtok(buf, "+"); t != NULL; t = strtok(NULL, "+")) {
        if (t[0] == '0' && t[1] == 'x') {       /* the board's own bits: buttons without a name */
            bits |= (uint32_t)strtoul(t, NULL, 16) & 0xFFFF;
        }
        for (i = 0; i < sizeof keys / sizeof keys[0]; i++) {
            if (strcmp(t, keys[i].name) == 0) {
                bits |= keys[i].bit;
            }
        }
    }
    return bits;
}

static FILE* block_file(const char* name) {
    FILE* f = fopen(name, "rb");
    if (f == NULL) {
        fprintf(stderr, "hunt: no file %s\n", name);
        exit(2);
    }
    return f;
}

void hunt_load_blocks(const char* name) {
    FILE* f = block_file(name);
    BLOCK b;
    pages_open();       /* the system reads straight into them */
    while (fread(&b, sizeof b, 1, f) == 1) {
        if (fread((void*)(uintptr_t)b.addr, 1, b.len, f) != b.len) {
            fprintf(stderr, "hunt: %s is cut short\n", name);
            exit(2);
        }
    }
    fclose(f);
}

static void dump_blocks(const char* name) {
    FILE* f = block_file(name);
    BLOCK b;
    while (fread(&b, sizeof b, 1, f) == 1) {
        if (ndumps % 256 == 0) {
            dumps = realloc(dumps, (size_t)(ndumps + 256) * sizeof *dumps);
        }
        dumps[ndumps++] = b;
    }
    fclose(f);
}

static void load(const char* path) {
    FILE* f = fopen(path, "r");
    char line[256];
    int no = 0;
    if (f == NULL) {
        fprintf(stderr, "hunt: no script %s\n", path);
        exit(2);
    }
    while (fgets(line, sizeof line, f) != NULL) {
        char w[6][64];
        int n = sscanf(line, "%63s %63s %63s %63s %63s %63s", w[0], w[1], w[2], w[3], w[4], w[5]);
        OP* o;
        if (nops == room) {
            void* q = realloc(ops, (size_t)(room = room * 2 + 256) * sizeof *ops);
            if (q == NULL) {
                fprintf(stderr, "hunt: no memory for %d lines\n", room);
                exit(2);
            }
            ops = q;
        }
        o = &ops[nops];
        memset(o, 0, sizeof *o);
        o->line = ++no;
        if (n < 1 || w[0][0] == '#') {
            continue;
        }
        if (strcmp(w[0], "sym") == 0 && n == 3) {
            if (nsyms < MAX_SYMS) {
                snprintf(syms[nsyms].name, sizeof syms[nsyms].name, "%.31s", w[1]);
                syms[nsyms++].addr = (uint32_t)strtoul(w[2], NULL, 0);
            }
            continue;
        }
        if ((strcmp(w[0], "wait") == 0 || strcmp(w[0], "waitne") == 0 || strcmp(w[0], "poke") == 0 ||
             strcmp(w[0], "keep") == 0) && n == 4) {
            /* keep ADDR SIZE VALUE: poked again each frame, till unkeep */
            o->op = w[0][0] == 'p' ? OP_POKE : w[0][0] == 'k' ? OP_KEEP : strcmp(w[0], "wait") == 0 ? OP_WAIT : OP_WAITNE;
            o->addr = addr_of(w[1]);
            o->size = atoi(w[2]);
            o->val = (uint32_t)strtoul(w[3], NULL, 0);
        } else if (strcmp(w[0], "until") == 0 && n >= 5) {
            /* until ADDR SIZE VALUE KEYS1 [KEYS2]: tap the keys every 16 frames until it holds */
            o->op = OP_UNTIL;
            o->addr = addr_of(w[1]);
            o->size = atoi(w[2]);
            o->val = (uint32_t)strtoul(w[3], NULL, 0);
            o->keys[0] = keys_of(w[4]);
            o->keys[1] = n >= 6 ? keys_of(w[5]) : 0;
        } else if (strcmp(w[0], "frames") == 0 && n == 2) {
            o->op = OP_FRAMES;
            o->n = atoi(w[1]);
        } else if (strcmp(w[0], "hold") == 0 && n >= 3) {
            /* hold FRAMES KEYS1 [KEYS2 [BLANKS]]: the frame's vertical blanks, W[,N...]: W at its start, and one after
               each Nth number drawn in it */
            o->op = OP_HOLD;
            o->n = atoi(w[1]);
            o->keys[0] = keys_of(w[2]);
            o->keys[1] = n >= 4 ? keys_of(w[3]) : 0;
            o->name = n >= 5 ? strdup(w[4]) : NULL;
        } else if (strcmp(w[0], "timer") == 0 && n == 2) {
            /* timer ADDR: a game frame is a new value there from now on */
            o->op = OP_TIMER;
            o->addr = addr_of(w[1]);
        } else if (strcmp(w[0], "unkeep") == 0) {
            o->op = OP_UNKEEP;
        } else if (strcmp(w[0], "coin") == 0) {
            o->op = OP_COIN;
        } else if (strcmp(w[0], "trace") == 0 && n == 2) {
            o->op = OP_TRACE;
            o->n = strcmp(w[1], "on") == 0;
        } else if (strcmp(w[0], "load") == 0 && n == 2) {
            o->op = OP_LOAD;
            o->name = strdup(w[1]);
        } else if (strcmp(w[0], "files") == 0 && n == 2) {
            o->op = OP_FILES;
            o->n = strcmp(w[1], "on") == 0;
        } else if (strcmp(w[0], "dump") == 0 && n == 2) {
            dump_blocks(w[1]);
            continue;
        } else if (strcmp(w[0], "quit") == 0) {
            o->op = OP_QUIT;
        } else {
            fprintf(stderr, "hunt: bad line: %s", line);
            exit(2);
        }
        nops++;
    }
    fclose(f);
}

void hunt_blanks(const char* s) {
    int at[NAOMI_BLANKS], n = 0, waited = s != NULL ? atoi(s) : 0;
    while (s != NULL && (s = strchr(s, ',')) != NULL && n < NAOMI_BLANKS) {
        at[n++] = atoi(++s);
    }
    naomi_blanks(waited, at, n);
}

static OP* kept[64];
static int nkept;
static void poke(const OP* o) {
    if (o->size == 1) {
        *(volatile uint8_t*)(uintptr_t)o->addr = (uint8_t)o->val;
    } else if (o->size == 2) {
        *(volatile uint16_t*)(uintptr_t)o->addr = (uint16_t)o->val;
    } else {
        *(volatile uint32_t*)(uintptr_t)o->addr = o->val;
    }
}

/* the loader started alone, or the tasks held for it let go */
void hunt_files(int on) {
    static uint8_t mine[TASK_MAX];
    int i;
    for (i = 0; i < TASK_LOAD; i++) {
        if (on && (mine[i] = !(task_state((uint32_t)i) & 0x8000)) != 0) {
            task_pause((uint8_t)i);
        } else if (!on && mine[i]) {
            task_restart((uint8_t)i);
        }
    }
    if (on) {
        load_start(0);
    }
}

static uint32_t peek(uint32_t a, int size) {
    return size == 1 ? *(volatile uint8_t*)(uintptr_t)a : size == 2 ? *(volatile uint16_t*)(uintptr_t)a
                                                                     : *(volatile uint32_t*)(uintptr_t)a;
}

int hunt_init(int no_log) {
    const char* script = getenv("DOA2_HUNT");
    const char* s;
    if (script == NULL) {
        return 0;
    }
    for (s = getenv("DOA2_HUNT_SYMS"); s != NULL && *s != 0 && nsyms < MAX_SYMS;) {
        unsigned long a;
        if (sscanf(s, "%31[^=]=%li", syms[nsyms].name, (long*)&a) == 2) {
            syms[nsyms++].addr = (uint32_t)a;
        }
        s = strchr(s, ',');
        s = s ? s + 1 : NULL;
    }
    load(script);   /* its sym lines too */
    quiet = no_log || (getenv("DOA2_HUNT_LOG") != NULL && strcmp(getenv("DOA2_HUNT_LOG"), "0") == 0);
    timer_addr = sym("frame_cnt");    /* till a timer op names another */
    if (getenv("DOA2_HUNT_TRACE") != NULL) {
        trace = fopen(getenv("DOA2_HUNT_TRACE"), "wb");
    }
    if (getenv("DOA2_HUNT_LIST") != NULL) {
        list = fopen(getenv("DOA2_HUNT_LIST"), "w");
    }
    return 1;
}

/* once a host frame, before the game's: this frame's input; nonzero to quit */
int hunt_frame(HOST_INPUT* in, unsigned frame) {
    uint32_t timer = peek(timer_addr, 4);
    const char* waits = "-";
    int i;
    if (list != NULL) {
        fprintf(list, "sum %u %08X\n", frame, (unsigned)host_game_sum());
    }
    in->coin = 0;
    if (timer == last_timer) {
        /* the game did not move: keep what is held */
        in->player[0] = held[0], in->player[1] = held[1];
        if (list != NULL) {
            fprintf(list, "in %u %X %X 0 =\n", frame + 1, (unsigned)held[0], (unsigned)held[1]);
        }
        return 0;
    }
    last_timer = timer;
    naomi_blanks_end();
    if (tracing && trace != NULL) {
        fwrite("HUNT", 4, 1, trace);
        fwrite(&frame, 4, 1, trace);
        for (i = 0; i < ndumps; i++) {
            fwrite((void*)(uintptr_t)dumps[i].addr, dumps[i].len, 1, trace);
        }
    }
    for (i = 0; i < nkept; i++) {
        poke(kept[i]);
    }
    held[0] = held[1] = 0;
    coin_now = 0;
    while (pc < nops) {
        OP* o = &ops[pc];
        if (o->op == OP_WAIT || o->op == OP_WAITNE) {
            if ((peek(o->addr, o->size) == o->val) != (o->op == OP_WAIT)) {
                break;
            }
            pc++;
        } else if (o->op == OP_UNTIL) {
            if (peek(o->addr, o->size) == o->val) {
                left = 0;
                pc++;
                continue;
            }
            if (left++ % 16 < 2) {
                held[0] = o->keys[0], held[1] = o->keys[1];
            }
            break;
        } else if (o->op == OP_POKE) {
            poke(o);
            pc++;
        } else if (o->op == OP_KEEP) {
            if (nkept < 64) {
                kept[nkept++] = o;
            }
            poke(o);
            pc++;
        } else if (o->op == OP_TIMER) {
            timer_addr = o->addr;
            last_timer = peek(timer_addr, 4);
            pc++;
        } else if (o->op == OP_UNKEEP) {
            nkept = 0;
            pc++;
        } else if (o->op == OP_LOAD) {
            hunt_load_blocks(o->name);
            if (list != NULL) {
                fprintf(list, "load %u %s\n", frame + 1, o->name);
            }
            pc++;
        } else if (o->op == OP_FILES) {
            hunt_files(o->n);
            if (list != NULL) {
                fprintf(list, "files %u %d\n", frame + 1, o->n);
            }
            pc++;
        } else if (o->op == OP_TRACE) {
            tracing = o->n;
            pc++;
#ifdef DOA2_COVERAGE
            (tracing ? __gcov_reset : __gcov_dump)();   /* only what the trace saw is counted */
#endif
            if (!quiet) {
                host_log("hunt: frame %u timer %u line %d", frame, (unsigned)timer, pc < nops ? ops[pc].line : -1);
            }
        } else if (o->op == OP_QUIT) {
            pc = nops;
            break;
        } else if (o->op == OP_COIN) {
            coin_now = 1;
            pc++;
            break;
        } else {
            if (left == 0) {
                left = o->n;
            }
            if (o->op == OP_HOLD) {
                held[0] = o->keys[0], held[1] = o->keys[1];
                hunt_blanks(o->name);
                waits = o->name != NULL ? o->name : "0";
            }
            if (--left == 0) {
                pc++;
            }
            break;
        }
    }
    if (pc >= nops && !ended && !quiet) {
        ended = 1;
        host_log("hunt: frame %u timer %u line -1", frame, (unsigned)timer);
    }
    in->player[0] = held[0], in->player[1] = held[1];
    in->coin = coin_now;
    if (list != NULL) {
        fprintf(list, "in %u %X %X %d %s\n", frame + 1, (unsigned)held[0], (unsigned)held[1], coin_now, waits);
        if (pc >= nops) {
            fclose(list);
            list = NULL;
        }
    }
    last_timer = peek(timer_addr, 4);   /* as the script's writes left it */
    if (pc >= nops && trace != NULL) {     /* the script done: the trace whole, however the host then stops */
        fclose(trace);
        trace = NULL;
    }
    return pc >= nops;
}

int hunt_tracing(void) {
    return tracing;
}
