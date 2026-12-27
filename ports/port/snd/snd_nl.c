/*
 * snd_nl.c  The NAOMI library's sound calls (libsnd, nlsnd*) over the emulated AICA, which runs the game's own sound
 * driver. Where the library waits on the driver, the sound CPU runs until it answers, with no time passing. What the
 * game is told never depends on the driver, so it plays the same with the sound off.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "aica.h"
#include "arm7.h"
#include "state.h"
#include "naomi_host.h"
#include "prof.h"
#include "snd.h"
#include "snd_drv.h"

#define NLSND_RAM 0xA0800000u
#define NLSND_G2_BASE 0x5F800000u
#define SND_PORTS 8

/* the mailbox words, at the bottom of the sound RAM */
#define MB_RAM_MODE 0x50
#define MB_READY 0x5C
#define MB_PORT_ID 0x60
#define MB_MEM_SIZE 0x88
#define MB_MOVE_TO 0x90
#define MB_MOVE_FROM 0x94
#define MB_MOVE_SIZE 0x98
#define MB_LOAD_GO 0xB0
#define MB_LOAD_ACK 0xB4
#define MB_RING 0x400
#define MB_RING_END 0x500

/* the driver's file */
#define DRIVER_SIZE 0x54
#define DRIVER_BASE 0x84
#define DRIVER_VERSION 0xC4
#define DRIVER_MIN 0x6A4

#define REQ_VALID 0x80
#define REQ_MOVE 0x2000A0
#define REQ_PACK 0x18A0
#define ERR_TIMEOUT -256

/* the sound CPU's time a wait may take: a block move of all the RAM is a few seconds of it */
#define WAIT_CYCLES (64 * AICA_RATE * 8)

typedef struct {
    int32_t id;         /* -1 when free */
    uint32_t start;     /* from the bottom of the RAM */
    int32_t size;
} SLOT;

#ifdef CVS2_MISTER
#define SOUND_LIMIT 1
#define SOUND_FAST 1    /* chip_start's ways to the same samples in less time, on unless set otherwise */
#else
#define SOUND_LIMIT 0
#define SOUND_FAST 0
#endif

static int sound_on = -1;
static int inited;
static uint32_t ring;           /* the next ring word */
static uint32_t base;           /* where the packs start */
static int32_t mem_size;        /* the room for packs */
static int32_t used;
static SLOT slot[SND_PORTS];

/* a load by slices: the pack goes in at the end of the calls the board would have taken */
static struct {
    const uint8_t* pack;
    int32_t port, calls;
} load;

int snd_enabled(void) {
    if (sound_on < 0) {
        const char* e = getenv("DOA2_SOUND");
        /* on unless DOA2_SOUND=0; a run with no window makes none unless it is saved (DOA2_WAV) */
        sound_on = e != NULL ? atoi(e) != 0 : getenv("DOA2_HIDDEN") == NULL || getenv("DOA2_WAV") != NULL;
    }
    return sound_on;
}

/* the player's volume: doa2.cfg's, 0 to 100, as a gain of (volume / 100) squared, Q15 */
static int volume = -1;
static int32_t volume_gain = 32768;

int snd_volume(void) {
    if (volume < 0) {
        const char* v = config_get("volume");
        snd_set_volume(v != NULL ? atoi(v) : 100);
    }
    return volume;
}

void snd_set_volume(int percent) {
    volume = percent < 0 ? 0 : percent > 100 ? 100 : percent;
    volume_gain = volume * volume * 32768 / 10000;
}

void snd_save_volume(int percent) {
    char text[8];
    snd_set_volume(percent);
    snprintf(text, sizeof text, "%d", volume);
    config_set("volume", text);
}

/* ---- DOA2_SNDREC=file: all that reaches the sound chip from the game, in its order, for snd_bench.c ---- */

/* The file: "SREC", 1, then a word and its own for each: SND_REC_INIT the limiter; SND_REC_RAM an offset, a length
   and that many bytes of the sound RAM (to a whole word); SND_REC_REG an address and a value for aica_sh4_write32;
   SND_REC_CPU cycles for aica_run_cpu; SND_REC_FRAME samples for aica_render_with, their sum, the game's frame */
#define REC_PAGE 4096u
static FILE* rec;
static uint8_t* rec_ram;            /* the sound RAM as the sound CPU left it */

static void rec_put(uint32_t what, uint32_t a, uint32_t b, uint32_t c, int n) {
    uint32_t w[4] = { what, a, b, c };
    fwrite(w, 4, (size_t)n + 1, rec);
}

/* the game's writes to the sound RAM since rec_kept */
static void rec_changes(void) {
    uint32_t page, size = aica_ram_size();
    for (page = 0; rec != NULL && page < size; page += REC_PAGE) {
        uint32_t from = 0, to = REC_PAGE;
        if (memcmp(aica_ram + page, rec_ram + page, REC_PAGE) == 0) {
            continue;
        }
        while (aica_ram[page + from] == rec_ram[page + from]) {
            from++;
        }
        while (aica_ram[page + to - 1] == rec_ram[page + to - 1]) {
            to--;
        }
        from &= ~3u;
        to = (to + 3) & ~3u;
        rec_put(SND_REC_RAM, page + from, to - from, 0, 2);
        fwrite(aica_ram + page + from, 1, to - from, rec);
        memcpy(rec_ram + page, aica_ram + page, REC_PAGE);
    }
}

/* after the sound CPU has run */
static void rec_kept(void) {
    uint32_t page, size = aica_ram_size();
    for (page = 0; rec != NULL && page < size; page += REC_PAGE) {
        if (memcmp(aica_ram + page, rec_ram + page, REC_PAGE) != 0) {
            memcpy(rec_ram + page, aica_ram + page, REC_PAGE);
        }
    }
}

static void rec_start(int limit) {
    const char* path = getenv("DOA2_SNDREC");
    if (rec == NULL && path != NULL && (rec_ram = malloc(aica_ram_size())) != NULL && (rec = fopen(path, "wb")) != NULL) {
        fwrite("SREC\1\0\0", 1, 8, rec);
    }
    if (rec != NULL) {
        memset(rec_ram, 0, aica_ram_size());
        rec_put(SND_REC_INIT, (uint32_t)limit, 0, 0, 1);
    }
}

static void rec_reg(uint32_t addr, uint32_t v) {
    if (rec != NULL) {
        rec_changes();
        rec_put(SND_REC_REG, addr, v, 0, 2);
    }
    aica_sh4_write32(addr, v);
}

static void rec_frame(const int16_t* s, uint32_t n) {
    uint32_t h = 2166136261u, i;
    for (i = 0; i < n * 2; i++) {
        h = (h ^ (uint16_t)s[i]) * 16777619u;
    }
    rec_put(SND_REC_FRAME, n, h, naomi_frames(), 3);
    rec_kept();
    fflush(rec);
}

/* ---- the sound RAM ---- */

static uint32_t mb(uint32_t off) {
    uint32_t v;
    memcpy(&v, aica_ram + off, 4);
    return v;
}

static void mb_set(uint32_t off, uint32_t v) {
    memcpy(aica_ram + off, &v, 4);
    arm7_code_written(off, 4);
}

/* runs the sound CPU until the mailbox word at off is (or, with want_zero 0, is not) zero */
static int wait_for(uint32_t off, int want_zero) {
    int n;
    for (n = 0; n < WAIT_CYCLES; n += 2048) {
        if ((mb(off) == 0) == want_zero) {
            return 0;
        }
        if (rec != NULL) {
            rec_changes();
            rec_put(SND_REC_CPU, 2048, 0, 0, 1);
        }
        aica_run_cpu(2048);
        rec_kept();
    }
    host_log("sound: the driver did not answer at %X", (unsigned)off);
    return ERR_TIMEOUT;
}

/* ---- the requests ---- */

/* into the driver's ring; while that is full the sound CPU runs */
static int request(uint32_t r) {
    int error = wait_for(ring, 1);
    if (error != 0) {
        return error;
    }
    if (getenv("DOA2_SNDLOG") != NULL) {
        host_log("sound: request %08X", (unsigned)r);
    }
    mb_set(ring, r);
    ring += 4;
    if (ring == MB_RING_END) {
        ring = MB_RING;
    }
    return 0;
}

/* a session's word on each request (netplay: a frame run again asks again for what was heard already) */
static int (*heard_fn)(uint32_t request);

void snd_set_heard(int (*fn)(uint32_t request)) {
    heard_fn = fn;
}

static void seq_work(int r, int unused) {
    (void)unused;
    request((uint32_t)r);
}

/* the game is told nothing of the driver, so where a frame's sound is being made on another thread the word is
   kept and put in after it (snd_defer), where the game's wait would have put it; with DOA2_SNDDEFER=0 it waits */
int32_t nlsndSeqRequest(uint32_t r) {
    if (!(r & REQ_VALID)) {
        return -2;
    }
    if (heard_fn != NULL && heard_fn(r)) {
        return 0;
    }
    if (snd_enabled() && inited && !snd_defer(seq_work, (int)r, 0)) {
        snd_sync();
        request(r);
    }
    return 0;
}

int32_t nlsndSystemControl(uint16_t pack, uint32_t command, int32_t param) {
    uint32_t r = ((pack & 15u) << 24) + command;
    switch (command) {
    case 0x01A0: case 0x04A0: case 0x09A0: case 0x0AA0: case 0x10A0:
        r += (uint32_t)(param & 127) << 16;
        break;
    case 0x05A0: case 0x06A0: case 0x07A0: case 0x11A0:
        r += (uint32_t)((param + 64) & 127) << 16;
        break;
    case 0x1BA0:
        r += (uint32_t)(param & 15) << 16;
        break;
    case 0x30A0:
        r += (uint32_t)((param - 1) & 15) << 16;
        break;
    }
    return nlsndSeqRequest(r);
}

int32_t nlsndFxControl(uint32_t pack, uint32_t command, int32_t param) {
    uint32_t r = ((pack & 15) << 8) + command;
    switch (command) {
    case 0x00A4:
        nlsndSeqRequest(((uint32_t)(param & 0x7F00) << 8) + 0x70A4);
        r = ((uint32_t)(param & 127) << 16) + 0x00A4;
        break;
    case 0x10A4:
        r += (uint32_t)(param & 15) << 16;
        break;
    case 0x20A4:
        r += (uint32_t)((param + 64) & 127) << 16;
        break;
    default:
        return -2;
    }
    return nlsndSeqRequest(r);
}

/* ---- the driver and the packs ---- */

static void chip_start(const uint8_t* driver, uint32_t size, uint32_t mode) {
    const char* limit;
    int i;
    if (!aica_init(1)) {
        host_log("sound: no memory for the sound RAM");
        sound_on = 0;
        return;
    }
    arm7_track(1);
    arm7_fiq_fast(0);
    snd_drv_set(0);
    aica_set_mix_fast(1);
    /* the board's own mix clips where hits meet the music; doa2.cfg's sound_limit = on keeps it in range */
    limit = config_get("sound_limit");
    aica_set_limit(limit != NULL ? strcmp(limit, "on") == 0 : SOUND_LIMIT);
    aica_set_timer_fast(1);
#ifdef CVS2_MISTER
    aica_set_mix_simd(2);           /* the plain chunks' mix in the ARM's 32x16 multiplies: the same samples */
#endif
    /* The MiSTer's ways to the same samples in less than half the time, each on there unless its setting is 0:
       DOA2_ARMJIT2=mode, the sound CPU's code translated (arm7_jit.h; DOA2_ARMJIT=1 is the first translator), and
       DOA2_SNDLAZY=bits, the channels made over many chunks at once, eight samples at a time, a sample's ADPCM
       decoded once (aica_set_lazy). Elsewhere they are off unless set */
    arm7_translate(getenv("DOA2_ARMJIT") != NULL && atoi(getenv("DOA2_ARMJIT")) != 0);
    arm7_translate2(getenv("DOA2_ARMJIT2") != NULL ? atoi(getenv("DOA2_ARMJIT2")) :
                    getenv("DOA2_ARMJIT") != NULL ? 0 : SOUND_FAST ? 15 : 0);
    aica_set_lazy(getenv("DOA2_SNDLAZY") != NULL ? atoi(getenv("DOA2_SNDLAZY")) : SOUND_FAST ? 31 : 0);
    rec_start(aica_limit());
    rec_reg(0x00702800, mode);
    memcpy(aica_ram, driver, size & ~3u);
    arm7_code_written(0, size);
    mb_set(MB_RAM_MODE, mode);
    for (i = 0; i < SND_PORTS; i++) {
        mb_set(MB_PORT_ID + (uint32_t)i * 4, 0xFFFFFFFFu);
    }
    rec_reg(0x00702C00, 0);                 /* out of reset */
    wait_for(MB_READY, 0);
    if ((int32_t)mb(MB_MEM_SIZE) != mem_size) {
        host_log("sound: the driver gives the packs %X, not %X", (unsigned)mb(MB_MEM_SIZE), (unsigned)mem_size);
    }
}

int32_t nlsndInit(uint32_t driver, int32_t mode) {
    const uint8_t* d = (const uint8_t*)(uintptr_t)driver;
    uint32_t size, version, i;
    memcpy(&version, d + DRIVER_VERSION, 4);
    if (version < DRIVER_MIN) {
        host_log("sound: no driver at %08X (%X)", (unsigned)driver, (unsigned)version);
        return -1;
    }
    if (mode != 0x200) {
        return -2;
    }
    memcpy(&size, d + DRIVER_SIZE, 4);
    memcpy(&base, d + DRIVER_BASE, 4);
    for (i = 0; i < SND_PORTS; i++) {
        slot[i].id = -1;
        slot[i].start = 0;
        slot[i].size = 0;
    }
    ring = MB_RING;
    used = 0;
    load.pack = NULL;
    /* the RAM above the driver's own work, less 16 KB */
    mem_size = 0x800000 - (int32_t)base - 0x4000;
    snd_volume();
    if (snd_enabled()) {
        uint32_t was = host_float_mode();
        snd_sync();
        chip_start(d, size, (uint32_t)mode);
        host_float_mode_back(was);
    }
    inited = 1;
    return 0;
}

static int32_t load_check(const uint8_t* pack, int32_t port, int32_t* size) {
    if (port < 0 || port >= SND_PORTS) {
        return -1;
    }
    if (memcmp(pack, "DTPK", 4) != 0) {
        return -2;
    }
    if (slot[port].id != -1) {
        return -3;
    }
    memcpy(size, pack + 8, 4);
    if (*size + used > mem_size) {
        return -4;
    }
    return load.pack != NULL ? -5 : 0;
}

static int move(uint32_t to, uint32_t from, int32_t size) {
    int error;
    mb_set(MB_MOVE_TO, to + NLSND_RAM + NLSND_G2_BASE);
    mb_set(MB_MOVE_FROM, from + NLSND_RAM + NLSND_G2_BASE);
    mb_set(MB_MOVE_SIZE, (uint32_t)size);
    error = request(REQ_MOVE);
    return error != 0 ? error : wait_for(MB_MOVE_SIZE, 1);
}

/* the driver told of a change to the packs: it stops what plays from them, then takes the new ones */
static void packs_open(void) {
    request(REQ_PACK);
    wait_for(MB_LOAD_ACK, 0);
}

static void packs_close(void) {
    mb_set(MB_LOAD_GO, 1);
    wait_for(MB_LOAD_ACK, 1);
    mb_set(MB_LOAD_GO, 0);
}

/* a pack goes after those of the ports before its own, and those behind it move up */
static void put(const uint8_t* pack, int32_t port, int32_t size) {
    int32_t i, behind = 0;
    uint32_t start = base;
    memcpy(&slot[port].id, pack + 4, 4);
    slot[port].size = size;
    used += size;
    for (i = 0; i < port; i++) {
        if (slot[i].id != -1) {
            start = slot[i].start + (uint32_t)slot[i].size;
        }
    }
    slot[port].start = start;
    for (i = port + 1; i < SND_PORTS; i++) {
        if (slot[i].id != -1) {
            behind += slot[i].size;
            slot[i].start += (uint32_t)size;
        }
    }
    if (snd_enabled() && inited) {
        PROF_START(t);
        snd_sync();
        mb_set(MB_PORT_ID + (uint32_t)port * 4, (uint32_t)slot[port].id);
        packs_open();
        if (behind != 0) {
            move(start + (uint32_t)size, start, behind);
        }
        memcpy(aica_ram + start, pack, (size_t)size & ~(size_t)3);
        arm7_code_written(start, (uint32_t)size);
        packs_close();
        PROF_STOP(PZ_SND_PACK, t);
    }
}

int32_t nlsndPackLoad(const void* pack, int32_t port) {
    int32_t size, error = load_check(pack, port, &size);
    if (error != 0) {
        host_log("sound: a pack for port %d refused: %d", (int)port, (int)error);
        return error;
    }
    put(pack, port, size);
    snd_keep();
    return 0;
}

/* chunk words go in at each nlsndPackLoadStatus. It is two calls before the first, the driver asked and its answer
   seen, and one after the last; a move of the packs behind, a frame or more on the board, takes none here */
int32_t nlsndPackLoad_Open(const void* pack, int32_t port, int32_t chunk) {
    int32_t size, error = load_check(pack, port, &size);
    if (error != 0) {
        host_log("sound: a pack for port %d refused: %d", (int)port, (int)error);
        return error;
    }
    load.pack = pack;
    load.port = port;
    load.calls = 2 + (size / 4 + chunk - 1) / chunk;
    return 0;
}

int32_t nlsndPackLoadStatus(void) {
    int32_t size;
    if (load.pack == NULL) {
        return -1;
    }
    if (load.calls-- > 0) {
        return 1;
    }
    memcpy(&size, load.pack + 8, 4);
    put(load.pack, load.port, size);
    snd_keep();
    load.pack = NULL;
    return 0;
}

int32_t nlsndPackFree(int32_t port) {
    int32_t i, size, behind = 0;
    uint32_t first = 0;
    if (port < 0 || port >= SND_PORTS) {
        return -1;
    }
    if (slot[port].id == -1) {
        return -2;
    }
    size = slot[port].size;
    used -= size;
    slot[port].id = -1;
    for (i = port + 1; i < SND_PORTS; i++) {
        if (slot[i].id != -1) {
            first = first != 0 ? first : slot[i].start;
            behind += slot[i].size;
            slot[i].start -= (uint32_t)size;
        }
    }
    if (snd_enabled() && inited) {
        PROF_START(t);
        snd_sync();
        mb_set(MB_PORT_ID + (uint32_t)port * 4, 0xFFFFFFFFu);
        packs_open();
        if (first != 0) {
            move(first - (uint32_t)size, first, behind);
        }
        packs_close();
        PROF_STOP(PZ_SND_PACK, t);
    }
    return 0;
}

/* ---- each frame's samples ---- */

static int16_t frame_buf[2 * 2048], silence[2 * 2048];
static uint32_t base_us = SND_FRAME_US, frame_us = SND_FRAME_US, frac;
static void (*sync_fn)(void);

void snd_set_sync(void (*fn)(void)) {
    sync_fn = fn;
}

void snd_sync(void) {
    if (sync_fn != NULL) {
        sync_fn();
    }
}

static void (*keep_fn)(void);

void snd_set_keep(void (*fn)(void)) {
    keep_fn = fn;
}

void snd_keep(void) {
    if (keep_fn != NULL) {
        keep_fn();
    }
}

void snd_prepare(void) {
}

void snd_set_frame_us(uint32_t us) {
    frame_us = us;
}

void snd_set_rate(double fps) {
    base_us = fps > 0 ? (uint32_t)(1e6 / fps + 0.5) : SND_FRAME_US;
}

uint32_t snd_base_us(void) {
    return base_us;
}

/* a call that the game needs no answer from, kept for after the frame being made, in its order among the others:
   every other call waits for that frame and for the calls kept (snd_sync). 0: not kept, the caller waits */
static int (*defer_fn)(SND_WORK work, int a, int b);

void snd_set_defer(int (*fn)(SND_WORK work, int a, int b)) {
    static int on = -1;
    if (on < 0) {
        on = getenv("DOA2_SNDDEFER") == NULL || atoi(getenv("DOA2_SNDDEFER")) != 0;
    }
    defer_fn = on ? fn : NULL;
}

int snd_defer(SND_WORK work, int a, int b) {
    return defer_fn != NULL && defer_fn(work, a, b);
}

int snd_frame(const int16_t** out) {
    uint32_t n, i;
    PROF_START(t);
    frac += AICA_RATE * frame_us;
    n = frac / 1000000u;
    frac -= n * 1000000u;
    if (snd_enabled() && inited) {
        if (getenv("DOA2_SNDDUMP") != NULL && (unsigned)atoi(getenv("DOA2_SNDDUMP")) == naomi_frames()) {
            aica_dump(host_log);
        }
        rec_changes();
        aica_render_with(frame_buf, (int)n, silence);
        if (rec != NULL) {
            rec_frame(frame_buf, n);
        }
        for (i = 0; volume_gain != 32768 && i < n * 2; i++) {
            frame_buf[i] = (int16_t)(frame_buf[i] * volume_gain >> 15);
        }
    } else {
        memset(frame_buf, 0, n * 4);
    }
    *out = frame_buf;
    PROF_STOP(PZ_SND_FRAME, t);
    return (int)n;
}

void snd_close(void) {
    snd_sync();
}

void snd_state(STATE_ADD add) {
    add(slot, sizeof slot, "packs");
    add(&used, sizeof used, "packs' room");
    add(&load, sizeof load, "a pack on its way");
}
