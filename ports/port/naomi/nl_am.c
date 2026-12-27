/*
 * nl_am.c  The NAOMI's amusement library (libam) and I/O board (libjamma): the settings, the controls' report, the
 * credits, the backup as a file, the clock
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "state.h"
#include "naomi_host.h"
#include "naomi_input.h"
#include "state_pages.h"

enum { COUNTRY_JAPAN, COUNTRY_USA, COUNTRY_EXPORT };
enum { CREDIT_NONE, CREDIT_SOME, CREDIT_READY };
enum { JVS_READ_SWITCH = 0x20, JVS_READ_ANALOG = 0x22 };
#define MAX_CREDIT 24

typedef struct {
    int32_t node;
    char name[0x80];
    uint8_t rev[3];
    int32_t error[3];
    uint8_t players, switches, bytes, coins, analogs;
    uint8_t rest[0xAC - 0x99];
} JVS_BOARD;

typedef struct {
    struct { uint32_t credit; int32_t coin; uint32_t rate; int32_t status; } slot[4];
    int32_t free_play, chute_type, chutes;
    uint32_t cost[8];
} CREDIT;

/* the system's settings, a word each */
typedef struct {
    int32_t country, adv_sound, turned, display;
    int32_t rest[4];
} FLAG;

int32_t nlaJAMMANodes, nlaJAMMAPrimaryNode;
JVS_BOARD nlaJAMMAInfo[31];
int8_t nlaJAMMAInput[31][0x200];
int32_t nlaJAMMAAcknowledgeIndex[31][256];
int32_t nlaJAMMAErrorAcknowledge, nlaJAMMAErrorReport;
int32_t nlaCoinSwitch1, nlaCoinSwitch2, nlaTestMode;
uint8_t nlaInput6149[16];

int host_freeplay;
int64_t host_shared_clock;
static CREDIT board = { .cost = { 1, 1, 1, 1, 1, 1, 1, 1 } };
static int coins_heard;

void nlaGetBootFlag(void) {
}

void nlaInitSystem(void) {
}

void nlaVblankFunction(void) {
}

void nlaInTestMode(void) {
}

void nlaPutLED(uint8_t led) {
    (void)led;
}

int nlaCheckReleaseBootROM(void) {
    return 1;
}

/* the boot ROM's menu, which this board does without. The game asks for it at the TEST button, and its own test mode at its
   end: the front end starts the game again */
int host_test_menu;

void nlaJumpTestMode(void) {
    if (host_test_menu) {
        board_end();
    }
    host_log("the test menu isn't here");
}

void nlaJAMMAInit(void) {
    nlaJAMMANodes = 1;
    nlaJAMMAInfo[1].node = 1;
    nlaJAMMAInfo[1].players = 2;
    nlaJAMMAInfo[1].switches = 13;
    nlaJAMMAInfo[1].bytes = 2;
    nlaJAMMAInfo[1].coins = 2;
    nlaJAMMAAcknowledgeIndex[1][JVS_READ_SWITCH] = 0;
    nlaJAMMAAcknowledgeIndex[1][JVS_READ_ANALOG] = 8;
    nlaInput6149[5] = 0xFF;
}

void nlaJAMMACreditInit(void) {
}

void nlaJAMMASetPrimaryNode(int node) {
    nlaJAMMAPrimaryNode = node;
}

/* a code of 1, the system's byte (bit 7 test), then two bytes a player: start, service, up, down, left, right, the
   first two buttons; the third button */
void nla_frame_input(void) {
    const HOST_INPUT* in = host_input();
    int8_t* r = nlaJAMMAInput[1];
    int i;
    r[0] = 1;
    r[1] = (int8_t)(in->test ? 0x80 : 0);
    for (i = 0; i < 2; i++) {
        r[2 + 2 * i] = (int8_t)(in->player[i] >> 8);
        r[3 + 2 * i] = (int8_t)in->player[i];
    }
    r[8] = 0;
    if (in->coin && !host_freeplay) {
        coins_heard++;
        board.slot[0].credit += board.slot[0].credit < MAX_CREDIT;
    }
}

/* ---- credits: one chute's, for both players ---- */

static void status(void) {
    uint32_t n = board.slot[0].credit;
    int i;
    for (i = 0; i < 2; i++) {
        board.slot[i].credit = n;
        board.slot[i].rate = 1;
        board.slot[i].status = n >= board.cost[0] ? CREDIT_READY : n != 0 ? CREDIT_SOME : CREDIT_NONE;
    }
}

void nlaGetCreditData(void* out) {
    board.free_play = host_freeplay;
    board.chute_type = 0;
    board.chutes = 2;
    status();
    memcpy(out, &board, sizeof board);
}

int nlaGetCreditSound(void) {
    int n = coins_heard;
    coins_heard = 0;
    return n;
}

int nlaCheckCreditEnough(int player, int sequence) {
    uint32_t cost = board.cost[sequence & 7];
    (void)player;
    if (host_freeplay) {
        return 1;
    }
    if (board.slot[0].credit < cost) {
        return 0;
    }
    board.slot[0].credit -= cost;
    status();
    return 1;
}

int nlaChangeCreditSequence(int player, int sequence) {
    (void)player, (void)sequence;
    return 0;
}

/* ---- settings, backup, clock ---- */

void* nlaGetSystemFlag(void) {
    static FLAG flag = { COUNTRY_USA, 1, 0, 1, { 0 } };
    const char* e = getenv("DOA2_COUNTRY");
    if (e != NULL) {
        flag.country = atoi(e);
    }
    return &flag;
}

static void* backup;
static uint32_t backup_size;

uint32_t nlaCheckUserBackupArea(void) {
    return 0x8000;
}

/* 3 when there is none yet */
int nlaInitUserBackup(uint32_t size, void* p) {
    const char* name = host_save_path("backup.bin");
    FILE* f;
    int ok = 0;
    backup = p;
    backup_size = size;
    save_wait();            /* a restart's: the last one written first */
    if (name != NULL) {
        save_mend(name, size);
    }
    f = name != NULL ? fopen(name, "rb") : NULL;
    if (f != NULL) {
        pages_ready(p, size);
        ok = fread(p, 1, size, f) == size;
        fclose(f);
    }
    if (name != NULL) {
        save_backup_read(ok ? p : NULL, size);
    }
    return ok ? 0 : 3;
}

/* the game asks at the end of each select screen and fight, with a new date (BACKUP's date_save) each time: that alone isn't
   worth a write */
enum { DATE_SAVE = 0x16D4, DATE_SAVE_END = 0x16DC };

void nlaUpdateUserBackup(void) {
    const char* name = host_save_path("backup.bin");
    if (name != NULL && backup != NULL && !state_again) {
        save_backup(name, backup, backup_size, DATE_SAVE, DATE_SAVE_END);
    }
}

void nlaUpdateUserBackupPart(uint32_t at) {
    (void)at;
    nlaUpdateUserBackup();
}

void nlaGetBackupData(void* p) {
    (void)p;
}

uint32_t nlaGetTotalTime(void) {
    return (uint32_t)(host_time_us() / 1000000u);
}

void nlaUpdateTotalTime(void) {
}

/* it moves with the frames; from DOA2_CLOCK (seconds from 1970) if that is set, for a run that repeats */
void nlaGetRTC(void* out) {
    struct { uint16_t year; uint8_t month, day, hour, min, sec, wday; } d;
    const char* e = getenv("DOA2_CLOCK");
    int fixed = e != NULL || host_shared_clock != 0;
    time_t start = host_shared_clock != 0 ? (time_t)host_shared_clock : e != NULL ? (time_t)strtoll(e, NULL, 10) : time(NULL);
    time_t t = start + (time_t)(host_time_us() / 1000000u);
    struct tm* tm = fixed ? gmtime(&t) : localtime(&t);
    d.year = (uint16_t)(tm->tm_year + 1900);
    d.month = (uint8_t)(tm->tm_mon + 1);
    d.day = (uint8_t)tm->tm_mday;
    d.hour = (uint8_t)tm->tm_hour;
    d.min = (uint8_t)tm->tm_min;
    d.sec = (uint8_t)tm->tm_sec;
    d.wday = (uint8_t)tm->tm_wday;
    memcpy(out, &d, sizeof d);
}

/* ---- the serial port and the maple bus: nothing is on them ---- */

void pdInitPeripheralEx(void) {
}

void pdExitPeripheral(void) {
}

void nla_state(STATE_ADD add) {
    add(&nlaCoinSwitch1, sizeof nlaCoinSwitch1, "nlaCoinSwitch1");
    add(&nlaCoinSwitch2, sizeof nlaCoinSwitch2, "nlaCoinSwitch2");
    add(&nlaTestMode, sizeof nlaTestMode, "nlaTestMode");
    add(nlaInput6149, sizeof nlaInput6149, "nlaInput6149");
    add(&board, sizeof board, "credits");
    add(&coins_heard, sizeof coins_heard, "coins_heard");
    if (nlaJAMMAPrimaryNode >= 0 && nlaJAMMAPrimaryNode < 31) {
        add(nlaJAMMAInput[nlaJAMMAPrimaryNode], sizeof nlaJAMMAInput[0], "nlaJAMMAInput");
        add(nlaJAMMAAcknowledgeIndex[nlaJAMMAPrimaryNode], sizeof nlaJAMMAAcknowledgeIndex[0], "nlaJAMMAAcknowledgeIndex");
    }
}
