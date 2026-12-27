/*
 * task.c  The game's tasks (task.src) on the host's coroutines: eighteen of them, each run in turn by task_exec up to its
 * next task_sleep
 */

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "coro.h"
#include "naomi_host.h"
#include "nl_count.h"
#include "state.h"
#include "prof.h"

#define TASK_MAX 18
#define TASK_STACK 0x40000

enum { TASK_FREE, TASK_SLEEP, TASK_START };
enum { TASK_GAME, TASK_PL_BONE = 9, TASK_PL_DRAW = 13, TASK_STG, TASK_HUD };   /* task.h's numbers */

#define TASK_BOOT 14            /* main.c's own number for its start-up task */
void game_task(void);           /* game.c: what that task starts at its end */
#define BOOT_FRAMES 2244        /* the frames it takes, each with two random numbers drawn */
int nlRand(void);
extern uint32_t frame_cnt;      /* main.c's */
int host_skip_startup;

extern int sh4_drawing;     /* sh4_vec.h */

typedef struct {
    uint16_t state;         /* bit 15: held */
    uint16_t count;         /* frames left to sleep */
    void (*func)(void);
    coro* co;
} TASK;

static TASK tasks[TASK_MAX];
static int task_no;
static coro* exec_co;

/* the current task's turn: those of the fighters' drawing, the stage and the marks on the screen only draw */
static void turn(coro* co) {
    sh4_drawing = task_no >= TASK_PL_DRAW && task_no <= TASK_HUD;
    NL_COUNT(nl_count_who = task_no == TASK_PL_DRAW ? 0 : task_no == TASK_PL_DRAW + 1 ? 1 : 2;)
    PROF_TASK(task_no == TASK_PL_BONE ? PZ_BONES : task_no == TASK_PL_DRAW ? PZ_DRAW_PL : task_no == TASK_STG ? PZ_DRAW_STG :
              task_no == TASK_HUD ? PZ_DRAW_HUD : PZ_FIGHT);
    coro_switch(co);
    sh4_drawing = 0;
}

static void entry(void* arg) {
    int no = (int)(intptr_t)arg;
    tasks[no].func();
    host_log("task %d returned", no);
    for (;;) {
        tasks[no].state = TASK_FREE;
        coro_switch(exec_co);
    }
}

void task_init(void) {
    int i;
    for (i = 0; i < TASK_MAX; i++) {
        tasks[i].state = TASK_FREE;
        tasks[i].count = 0;
    }
    task_no = 0;
}

void task_exec(void) {
    exec_co = coro_self();
    for (task_no = 0; task_no < TASK_MAX; task_no++) {
        TASK* t = &tasks[task_no];
        if (t->state == TASK_START) {
            if (t->co == NULL) {
                t->co = coro_create(entry, (void*)(intptr_t)task_no, TASK_STACK);
            } else {
                coro_restart(t->co, entry, (void*)(intptr_t)task_no);
            }
            turn(t->co);
        } else if (t->state == TASK_SLEEP && --t->count == 0) {
            turn(t->co);
        }
    }
    PROF_TASK(-1);
}

/* DOA2_STARTUP=skip, for a test whatever the front end wants */
static int startup_test(void) {
    const char* e = getenv("DOA2_STARTUP");
    return e != NULL && strcmp(e, "skip") == 0;
}

void task_create(void (*func)(void), uint32_t no) {
    static int begun;               /* once the game's task is there, 14 is the stage's */
    if (!begun && no == TASK_BOOT && (host_skip_startup || startup_test())) {
        /* its two helpers are never made; the rest of what they leave (the text's indent, the back colour) the game
           sets itself. With the random numbers drawn and the frames counted
           that they take, all is as after them */
        int i;
        for (i = 0; i < 2 * BOOT_FRAMES; i++) {
            nlRand();
        }
        frame_cnt = BOOT_FRAMES;
        func = game_task, no = TASK_GAME;
    }
    if (!begun && no == TASK_GAME) {
        begun = 1;
        host_log("the game begins");
    }
    tasks[no].func = func;
    tasks[no].count = 0;
    tasks[no].state = TASK_START;
}

void task_sleep(uint32_t count) {
    tasks[task_no].state = TASK_SLEEP;
    tasks[task_no].count = (uint16_t)(count != 0 ? count : 1);
    coro_switch(exec_co);
}

void task_kill(uint8_t no) {
    tasks[no].state = TASK_FREE;
    tasks[no].count = 0;
}

void task_exit(void) {
    task_kill((uint8_t)task_no);
    coro_switch(exec_co);
}

void task_pause(uint8_t no) {
    tasks[no].state |= 0x8000;
}

void task_restart(uint8_t no) {
    tasks[no].state &= 0x7FFF;
}

uint32_t task_state(uint32_t no) {
    return tasks[no].state;
}

/* the coroutines are kept, once made: only where they wait is state */
void task_host_state(STATE_ADD add) {
    int i;
    for (i = 0; i < TASK_MAX; i++) {
        add(&tasks[i], offsetof(TASK, co), "task");
    }
    add(&task_no, sizeof task_no, "task_no");
}

int task_stacks(coro** out, int most) {
    int i, n = 0;
    for (i = 0; i < TASK_MAX && n < most; i++) {
        if ((tasks[i].state & 0x7FFF) == TASK_SLEEP) {
            out[n++] = tasks[i].co;
        }
    }
    return n;
}

/* their coroutines let go, before a restart clears the table */
void task_end(void) {
    int i;
    for (i = 0; i < TASK_MAX; i++) {
        coro_delete(tasks[i].co);
        tasks[i].co = NULL;
    }
}
