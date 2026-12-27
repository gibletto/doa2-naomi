/*
 * mister_input.c  The controls: from the wrapper's pads (DOA2_JOY_SHM, its shared page: a mask a player), else from
 * Linux's input devices (/dev/input/event*), looked for again every two seconds: a keyboard as the PC's keys, and pads
 * by place (the first player 1's, the second player 2's): West free, North punch, East or a right shoulder kick, Start,
 * Select a coin
 */

#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <pthread.h>
#include <sched.h>
#include <stdint.h>
#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include "mister_front.h"
#include "mister_joy.h"
#ifdef DOA2_NETPLAY
#include "mister_net.h"
#endif
#include "naomi_host.h"
#include "naomi_input.h"
#include "prof.h"

#define MAX_DEVS 8

typedef struct {
    int fd;
    char path[64];
    int pad;                        /* 0 a keyboard */
    int player;
    uint32_t held;                  /* JVS bits from its buttons */
    uint32_t axes;                  /* and from its stick and hat */
    int coin, select;
    uint64_t quit_since;            /* Start and Select held since (mister_us) */
    int abs_lo[ABS_HAT0Y + 1], abs_hi[ABS_HAT0Y + 1];
} DEV;

static DEV devs[MAX_DEVS];
static int ndevs;
static uint64_t next_scan;
static int quit_req;

static int bit(const unsigned long* bits, int n) {
    return (bits[n / (8 * sizeof(long))] >> (n % (8 * sizeof(long)))) & 1;
}

static void add(const char* path) {
    unsigned long keys[KEY_MAX / (8 * sizeof(long)) + 1], abs[ABS_MAX / (8 * sizeof(long)) + 1];
    char name[128] = "";
    DEV* d;
    int fd, i, pads = 0;
    for (i = 0; i < ndevs; i++) {
        if (strcmp(devs[i].path, path) == 0) {
            return;
        }
    }
    if (ndevs == MAX_DEVS || (fd = open(path, O_RDONLY | O_NONBLOCK)) < 0) {
        return;
    }
    memset(keys, 0, sizeof keys);
    memset(abs, 0, sizeof abs);
    ioctl(fd, EVIOCGBIT(EV_KEY, sizeof keys), keys);
    ioctl(fd, EVIOCGBIT(EV_ABS, sizeof abs), abs);
    ioctl(fd, EVIOCGNAME(sizeof name), name);
    d = &devs[ndevs];
    memset(d, 0, sizeof *d);
    d->fd = fd;
    snprintf(d->path, sizeof d->path, "%s", path);
    if (bit(keys, BTN_SOUTH) || bit(keys, BTN_JOYSTICK) || bit(keys, BTN_TRIGGER_HAPPY1)) {
        d->pad = 1;
    } else if (!bit(keys, KEY_A) || !bit(keys, KEY_ENTER)) {
        close(fd);      /* neither a pad nor a keyboard (a mouse, the power button) */
        return;
    }
    for (i = 0; i <= ABS_HAT0Y; i++) {
        struct input_absinfo a;
        if (bit(abs, i) && ioctl(fd, EVIOCGABS(i), &a) == 0) {
            int third = (a.maximum - a.minimum) / 3;
            d->abs_lo[i] = a.minimum + third, d->abs_hi[i] = a.maximum - third;
        }
    }
    for (i = 0; i < ndevs; i++) {
        pads += devs[i].pad;
    }
    d->player = d->pad ? pads % 2 : 0;
    ndevs++;
    host_log("input: %s (%s), %s", path, name, d->pad ? (d->player ? "player 2's pad" : "player 1's pad") : "keyboard");
}

static void scan(void) {
    DIR* dir = opendir("/dev/input");
    struct dirent* e;
    char path[64];
    if (dir == NULL) {
        return;
    }
    while ((e = readdir(dir)) != NULL) {
        if (strncmp(e->d_name, "event", 5) == 0) {
            snprintf(path, sizeof path, "/dev/input/%.40s", e->d_name);
            add(path);
        }
    }
    closedir(dir);
}

static void drop(int i) {
    host_log("input: %s gone", devs[i].path);
    close(devs[i].fd);
    devs[i] = devs[--ndevs];
}

/* a key's JVS bit for player side (0, 1), or 0 */
static uint32_t key_bit(int code, int* side) {
    static const struct {
        int code, side;
        uint32_t bit;
    } keys[] = {
        { KEY_UP, 0, JVS_UP }, { KEY_DOWN, 0, JVS_DOWN }, { KEY_LEFT, 0, JVS_LEFT }, { KEY_RIGHT, 0, JVS_RIGHT },
        { KEY_A, 0, JVS_B1 }, { KEY_S, 0, JVS_B2 }, { KEY_D, 0, JVS_B3 },
        { KEY_1, 0, JVS_START }, { KEY_9, 0, JVS_SERVICE },
        { KEY_I, 1, JVS_UP }, { KEY_K, 1, JVS_DOWN }, { KEY_J, 1, JVS_LEFT }, { KEY_L, 1, JVS_RIGHT },
        { KEY_R, 1, JVS_B1 }, { KEY_T, 1, JVS_B2 }, { KEY_Y, 1, JVS_B3 },
        { KEY_2, 1, JVS_START },
    };
    size_t i;
    for (i = 0; i < sizeof keys / sizeof keys[0]; i++) {
        if (keys[i].code == code) {
            *side = keys[i].side;
            return keys[i].bit;
        }
    }
    return 0;
}

/* a pad's button: by place where it says (BTN_SOUTH...), else a generic stick's first eight in order */
static uint32_t pad_bit(int code) {
    switch (code) {
    case BTN_WEST: return JVS_B1;
    case BTN_NORTH: return JVS_B2;
    case BTN_EAST: case BTN_TR: return JVS_B3;
    case BTN_START: return JVS_START;
    case BTN_DPAD_UP: return JVS_UP;
    case BTN_DPAD_DOWN: return JVS_DOWN;
    case BTN_DPAD_LEFT: return JVS_LEFT;
    case BTN_DPAD_RIGHT: return JVS_RIGHT;
    case BTN_TRIGGER: return JVS_B1;
    case BTN_THUMB: return JVS_B2;
    case BTN_THUMB2: return JVS_B3;
    case BTN_BASE4: return JVS_START;
    default: return 0;
    }
}

static void axis(DEV* d, int code, int value) {
    uint32_t lo, hi;
    if (code == ABS_X || code == ABS_HAT0X) {
        lo = JVS_LEFT, hi = JVS_RIGHT;
    } else if (code == ABS_Y || code == ABS_HAT0Y) {
        lo = JVS_UP, hi = JVS_DOWN;
    } else {
        return;
    }
    d->axes &= ~(lo | hi);
    d->axes |= value <= d->abs_lo[code] ? lo : value >= d->abs_hi[code] ? hi : 0;
}

/* a pad's bits are its player's; a keyboard's player 2 keys go in the high half */
static void read_dev(int i) {
    DEV* d = &devs[i];
    struct input_event ev[32];
    for (;;) {
        ssize_t n = read(d->fd, ev, sizeof ev);
        int k;
        if (n <= 0) {
            if (n < 0 && errno == ENODEV) {
                drop(i);
            }
            return;
        }
        for (k = 0; k < (int)(n / sizeof ev[0]); k++) {
            const struct input_event* e = &ev[k];
            int side = 0;
            uint32_t b;
            if (e->type == EV_ABS && d->pad) {
                axis(d, e->code, e->value);
                continue;
            }
            if (e->type != EV_KEY || e->value == 2) {
                continue;
            }
            if (e->code == (d->pad ? BTN_SELECT : KEY_5)) {
                d->coin |= e->value == 1;
                d->select = e->value;
            }
            if (!d->pad && e->code == KEY_ESC && e->value == 1) {
                quit_req = 1;
            }
            b = d->pad ? pad_bit(e->code) : key_bit(e->code, &side);
            b <<= side ? 16 : 0;
            d->held = e->value ? d->held | b : d->held & ~b;
        }
    }
}

static volatile JOY_SHM* joy;
static int joy_tried;
static uint32_t pause_seen;
static int pause_pressed;
static uint32_t joy_last[2];
static uint64_t joy_held[2];         /* Start and Coin held since */

static int joy_open(void) {
    const char* path = getenv("DOA2_JOY_SHM");
    struct stat st;
    void* p;
    int fd;
    if (joy_tried) {
        return joy != NULL;
    }
    joy_tried = 1;
    if (path == NULL || (fd = open(path, O_RDWR)) < 0) {
        return 0;
    }
    p = fstat(fd, &st) == 0 && st.st_size >= (off_t)offsetof(JOY_SHM, reset_can)
            ? mmap(NULL, sizeof *joy, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0) : MAP_FAILED;
    close(fd);
    joy = p != MAP_FAILED ? p : NULL;
    if (joy == NULL || joy->magic != JOY_MAGIC || joy->version != 1) {
        host_log("input: %s is not the wrapper's pads", path);
        joy = NULL;
        return 0;
    }
    host_log("input: the wrapper's pads, from %s", path);
    pause_seen = joy->pause_asked;      /* asks from an earlier run are done with */
    return 1;
}

volatile JOY_SHM* mister_joy(void) {
    return joy_open() ? joy : NULL;
}

void mister_note(const char* text) {
    size_t i;
    if (!joy_open()) {
        return;
    }
    for (i = 0; i + 1 < sizeof joy->note && text[i] != 0; i++) {
        joy->note[i] = text[i];
    }
    joy->note[i] = 0;
    __sync_synchronize();
    joy->note_serial++;
}

int mister_core_can(void) {
    return joy_open() && joy->reset_can != 0;
}

int mister_core_hold(void) {
    uint64_t from = mister_us();
    uint32_t asked = joy->reset_asked + 1;
    joy->reset_asked = asked;
    while (joy->reset_held != asked) {
        if (mister_us() - from > 500000) {
            return 0;
        }
        usleep(200);
    }
    __sync_synchronize();
    return 1;
}

void mister_core_let_go(void) {
    __sync_synchronize();
    joy->reset_go = joy->reset_asked;
}

/* a quit's buttons held since (mister_us), or 0: two seconds by the clock, whatever the frame rate */
#define QUIT_US 2000000u
#define QUIT_TAKEN ~0ull        /* taken already: not again till they're let go */

static int quit_held(uint64_t* since, int down) {
    uint64_t now = mister_us();
    if (!down) {
        *since = 0;
        return 0;
    }
    if (*since == 0) {
        *since = now;
    }
    return *since != QUIT_TAKEN && now - *since >= QUIT_US;
}

/* the page's order: right, left, down, up, free, punch, kick, Start, Coin, Test, Service, Pause */
static void joy_read(HOST_INPUT* in) {
    static const uint32_t bits[] = { JVS_RIGHT, JVS_LEFT, JVS_DOWN, JVS_UP, JVS_B1, JVS_B2, JVS_B3, JVS_START, 0, 0,
                                     JVS_SERVICE };
    int p, i;
    for (p = 0; p < 2; p++) {
        uint32_t m = joy->joy_mask[p];
        /* Start and Coin held together for two seconds: quit */
        if (quit_held(&joy_held[p], (m & 0x180) == 0x180)) {
            quit_req = 1;
        }
        for (i = 0; i < (int)(sizeof bits / sizeof bits[0]); i++) {
            if (m >> i & 1) {
                in->player[p] |= bits[i];
            }
        }
        in->coin |= (m & ~joy_last[p]) >> 8 & 1;
        in->test |= m >> 9 & 1;
        pause_pressed |= (m & ~joy_last[p]) >> 11 & 1;
        joy_last[p] = m;
    }
}

/* DOA2_PAD_PROBE=1, for a measurement: a thread that polls as the wrapper does (every 8 ms on the second processor, before
   the drawing and the sound; 2: an ordinary task, as the first wrappers' was) and leaves the time instead of pads, which
   the profile then has the age of. It doesn't touch the real pads */
static uint32_t probe_at;

static void* probe(void* arg) {
    int plain = atoi(getenv("DOA2_PAD_PROBE")) == 2;
    struct sched_param sp = { .sched_priority = plain ? 0 : 6 };
    cpu_set_t set;
    (void)arg;
    CPU_ZERO(&set);
    CPU_SET(1, &set);
    if (sched_setscheduler(0, plain ? SCHED_OTHER : SCHED_FIFO, &sp) != 0 || sched_setaffinity(0, sizeof set, &set) != 0) {
        host_log("pads' age: not on the second processor at that priority");
    }
    for (;;) {
        __atomic_store_n(&probe_at, (uint32_t)mister_us(), __ATOMIC_RELEASE);
        usleep(8000);
    }
    return NULL;
}

void mister_input_probe(void) {
    static int on = -1;
    pthread_t t;
    uint32_t at;
    if (on < 0) {
        const char* e = getenv("DOA2_PAD_PROBE");
        on = e != NULL && atoi(e) != 0 && pthread_create(&t, NULL, probe, NULL) == 0;
    }
    at = on ? __atomic_load_n(&probe_at, __ATOMIC_ACQUIRE) : 0;
    if (at != 0) {
        prof_us(PZ_PADS, (double)(int32_t)((uint32_t)mister_us() - at));
    }
}

void mister_input_read(HOST_INPUT* in) {
    int i;
    uint64_t now = mister_us();
#ifdef DOA2_NETPLAY
    if (mister_keys_on()) {
        mister_keys_read(in);
        quit_req |= mister_keys_leave();
        return;
    }
#endif
    if (joy_open()) {
        joy_read(in);
        input_opposites(in);
        return;
    }
    if (now >= next_scan) {
        scan();
        next_scan = now + 2000000;
    }
    for (i = ndevs - 1; i >= 0; i--) {
        read_dev(i);
    }
    for (i = 0; i < ndevs; i++) {
        DEV* d = &devs[i];
        if (d->pad) {
            in->player[d->player] |= d->held | d->axes;
            /* Start and Select held together for two seconds: quit */
            if (quit_held(&d->quit_since, (d->held & JVS_START) && d->select)) {
                quit_req = 1;
            }
        } else {
            in->player[0] |= d->held & 0xFFFF;
            in->player[1] |= d->held >> 16;
        }
        in->coin |= d->coin;
        d->coin = 0;
    }
    input_opposites(in);
}

int mister_input_quit(void) {
    return quit_req;
}

void mister_input_stay(void) {
    int i;
    quit_req = 0;
    for (i = 0; i < 2; i++) {
        joy_held[i] = joy_held[i] != 0 ? QUIT_TAKEN : 0;
    }
    for (i = 0; i < ndevs; i++) {
        devs[i].quit_since = devs[i].quit_since != 0 ? QUIT_TAKEN : 0;
    }
}

int mister_pause_asked(void) {
    int n = pause_pressed;
    pause_pressed = 0;
#ifdef DOA2_NETPLAY
    n += mister_keys_pause();
#endif
    if (joy_open()) {
        uint32_t asked = joy->pause_asked;
        n += (int)(asked - pause_seen);
        pause_seen = asked;
    }
    return n & 1;
}

void mister_pause_state(unsigned state) {
    if (joy_open() && joy->pause_state != state) {
        joy->pause_state = state;
    }
}
