/*
 * naomi_rom.c  The cartridge, from the player's own MAME set (doa2m.zip or .7z): its ROMs in one image, as the board
 * addresses them, and the program, which the cartridge's loader reads through the security chip
 */

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "naomi_host.h"

#define IC22_SIZE   0x400000
#define ROM_SIZE    0x800000
#define ROMS        21                      /* ic1 to ic21, from ROM_SIZE on */
#define CART_SIZE   ((ROMS + 1) * ROM_SIZE)
#define GAME_KEY    0x0008AD01              /* the cartridge's, which its PIC holds */
#define LOADER_AT   0x360                   /* the header's first load: the loader */
#define LOADER_ADR  0x0DE00000
#define TABLE_AT    0x10460                 /* in the loader: the program's blocks */
#define BLOCKS      16

static uint8_t* cart;
static uint8_t got[ROMS + 1];

uint32_t host_crc32(uint32_t c, const uint8_t* p, size_t n) {
    static uint32_t t[8][256];
    uint32_t i, k;
    if (t[0][1] == 0) {
        for (i = 0; i < 256; i++) {
            uint32_t v = i;
            for (k = 0; k < 8; k++) {
                v = v & 1 ? 0xEDB88320u ^ (v >> 1) : v >> 1;
            }
            t[0][i] = v;
        }
        for (k = 1; k < 8; k++) {
            for (i = 0; i < 256; i++) {
                t[k][i] = t[k - 1][i] >> 8 ^ t[0][t[k - 1][i] & 255];
            }
        }
    }
    for (; n >= 8; n -= 8, p += 8) {
        uint32_t a, b;
        memcpy(&a, p, 4);
        memcpy(&b, p + 4, 4);
        a ^= c;
        c = t[7][a & 255] ^ t[6][a >> 8 & 255] ^ t[5][a >> 16 & 255] ^ t[4][a >> 24] ^
            t[3][b & 255] ^ t[2][b >> 8 & 255] ^ t[1][b >> 16 & 255] ^ t[0][b >> 24];
    }
    while (n-- > 0) {
        c = t[0][(c ^ *p++) & 255] ^ c >> 8;
    }
    return c;
}

static uint32_t word(const uint8_t* p) {
    uint32_t v;
    memcpy(&v, p, 4);
    return v;
}

/* the ROM a set's file is: 0 the program's, 1 to 21 the data's (mpr-22100.ic1 to mpr-22120.ic21); -1 none */
static int rom_index(const char* name, uint32_t size) {
    int n;
    if (strcmp(name, "doa2verm.ic22") == 0 && size == IC22_SIZE) {
        return 0;
    }
    if (strncmp(name, "mpr-221", 7) == 0 && size == ROM_SIZE) {
        n = atoi(name + 7);
        if (n >= 0 && n < ROMS && name[7] >= '0' && name[8] >= '0' && name[9] == '.') {
            return n + 1;
        }
    }
    return -1;
}

static uint8_t* want(const char* name, uint32_t size) {
    int i = rom_index(name, size);
    if (i < 0 || got[i]) {
        return NULL;
    }
    got[i] = 1;
    return cart + i * ROM_SIZE;
}

/* for the log, which has no folder of the player's */
static const char* file_name(const char* path) {
    const char *a = strrchr(path, '/'), *b = strrchr(path, '\\');
    a = b > a ? b : a;
    return a != NULL ? a + 1 : path;
}

static int read_zip(const char* path) {
    NAOMI_ZIP* z = naomi_zip_open(path);
    char name[32];
    int i, ok = z != NULL;
    for (i = 0; ok && i <= ROMS; i++) {
        uint32_t size = i == 0 ? IC22_SIZE : ROM_SIZE;
        if (i == 0) {
            strcpy(name, "doa2verm.ic22");
        } else {
            snprintf(name, sizeof name, "mpr-%d.ic%d%s", 22099 + i, i, i >= 12 ? "s" : "");
        }
        ok = got[i] = naomi_zip_has(z, name, size) && naomi_zip_read(z, name, cart + i * ROM_SIZE, size, NULL);
        if (!ok) {
            host_log("%s: no good %s", file_name(path), name);
        }
    }
    naomi_zip_close(z);
    return ok;
}

/* the set in a folder, whatever the case of its name: 0 where there is none */
static int find_set(const char* folder, char* out, size_t size) {
    DIR* d = opendir(folder);
    struct dirent* e;
    int found = 0;
    while (d != NULL && !found && (e = readdir(d)) != NULL) {
        if (strcasecmp(e->d_name, "doa2m.zip") == 0 || strcasecmp(e->d_name, "doa2m.7z") == 0) {
            found = snprintf(out, size, "%s/%s", folder, e->d_name) < (int)size;
        }
    }
    if (d != NULL) {
        closedir(d);
    }
    return found;
}

/* the set taken into memory, path its file, or the folder it is in (or in a folder "roms" there): NULL, or what is
   wrong with it */
const char* naomi_rom_open(const char* path) {
    static char file[1200], roms[1100];
    DIR* folder = opendir(path);
    const char* dot;
    int i, ok;
    if (folder != NULL) {
        closedir(folder);
        snprintf(roms, sizeof roms, "%s/roms", path);
        if (!find_set(path, file, sizeof file) && !find_set(roms, file, sizeof file)) {
            host_log("the set: no doa2m.zip or doa2m.7z where it was looked for");
            return "no game data found: MAME's set doa2m.zip (or doa2m.7z) is needed";
        }
        path = file;
    }
    host_log("the set: %s", file_name(path));
    dot = strrchr(path, '.');
    if (cart == NULL && (cart = calloc(1, CART_SIZE)) == NULL) {
        return "there is no memory for the cartridge (190 MB)";
    }
    memset(got, 0, sizeof got);
    if (dot != NULL && strcasecmp(dot, ".7z") == 0) {
        ok = naomi_7z_read(path, want);
    } else {
        ok = read_zip(path);
    }
    if (!ok) {
        return "the set could not be read, or is damaged";
    }
    for (i = 0; i <= ROMS; i++) {
        if (!got[i]) {
            return i == 0 ? "the set has no doa2verm.ic22: it must be MAME's doa2m (Millennium)"
                          : "the set lacks one of the mpr-221xx ROMs: a split set needs its parent's too";
        }
    }
    return NULL;
}

int naomi_rom_read(uint32_t at, void* to, uint32_t n) {
    if (cart == NULL || at >= CART_SIZE || n > CART_SIZE - at) {
        return 0;
    }
    memcpy(to, cart + at, n);
    return 1;
}

/* the program into p, as the loader puts it at 0C020000; its size, or 0 */
uint32_t naomi_rom_program(uint8_t* p, uint32_t room) {
    uint32_t at = word(cart + LOADER_AT), size = word(cart + LOADER_AT + 8), out = 0;
    int i;
    if (word(cart + LOADER_AT + 4) != LOADER_ADR || at > IC22_SIZE || size > IC22_SIZE - at || size < TABLE_AT + BLOCKS * 16) {
        return 0;
    }
    for (i = 0; i < BLOCKS; i++) {
        const uint8_t* e = cart + at + TABLE_AT + 16 * i;       /* encrypted length, place, length, sub-key */
        uint32_t from = word(e + 4), n = word(e + 8);
        if (from >= IC22_SIZE || n > room - out) {
            return 0;
        }
        naomi_5881_read(cart, IC22_SIZE, from, GAME_KEY, word(e + 12) & 0xFFFF, p + out, n);
        out += n;
    }
    return out;
}
