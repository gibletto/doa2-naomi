/*
 * state.h  The game's state at a frame's end, saved and put back for rollback (state.c)
 */

#ifndef STATE_H
#define STATE_H

#include <stddef.h>
#include <stdint.h>

#include "coro.h"
#include "naomi_input.h"

typedef struct STATE STATE;

/* a piece of the host's data that the game's frames read or write, named by the layer that holds it */
typedef void (*STATE_ADD)(void* p, size_t n, const char* name);
void board_state(STATE_ADD add);        /* naomi_board.c */
void task_host_state(STATE_ADD add);    /* task.c */
void nl_sys_state(STATE_ADD add);       /* nl_sys.c */
void nl_tex_state(STATE_ADD add);       /* nl_tex.c */
void nl_obj_state(STATE_ADD add);       /* nl_obj.c */
void nl_ta_keep(STATE_ADD add);         /* nl_ta.c */
void nla_state(STATE_ADD add);          /* nl_am.c */
void snd_state(STATE_ADD add);          /* snd_nl.c */
void nl_vertices_state(STATE_ADD add);  /* nl_matrix.c */
void nl_vertices_put(void);             /* writes the vertices that the frames nobody saw left */
void nl_vertices_frame(void);           /* a frame begins: it does so if it is seen, or the first after a load */

/* the stacks in use: each coroutine that waits (task.c, naomi_board.c) */
int task_stacks(coro** out, int most);
coro* board_stack(void);

/* the game's variables that a state leaves out, by their places (port/tools/state_vars.py) */
typedef struct {
    char* at;
    size_t n;                   /* 0 ends the list */
    uint64_t stages;            /* the stages it is kept in after all, a bit each */
    int table;                  /* it starts with a value */
    const char* name;           /* the first variable there */
} STATE_OUT;
extern const STATE_OUT state_out[];
uint64_t state_stages(void);            /* the stages loaded, a bit each (state_sway_game.c) */

int state_on(void);                     /* 1 from state_init on: until then the journal keeps nothing */
void state_end(void);                   /* before a restart: the states kept are worth nothing after it */
void state_sure(int sure);              /* 1: the frame about to run and those before it are never gone back over, so the
                                           journal is let go and none is kept, till 0 */
int state_init(void);                   /* once the game runs; DOA2_STATE_LIST: the variables' list, or all of them */
STATE* state_new(void);
void state_save(STATE* s);
int state_load(const STATE* s);         /* 0, nothing changed, when the journal no longer goes back so far, or a file or a
                                           texture was loaded or freed since (the log says which) */
extern int state_over_loads;            /* 1: back over those too (state_test.c) */
size_t state_size(const STATE* s);
size_t state_stack_size(const STATE* s);

/* the journal: what a file or a texture goes over, before it does, for a load to put back */
void state_file(void* at, size_t n);     /* a file goes there */
void state_files(void);                 /* the files loaded since the last one are about to be made ready in place */
void state_ram(void* at, size_t n);     /* the game is about to change this, outside its variables */
void state_model(int32_t* obj);         /* the same for a model's vertices */
void state_skin(int slot, int32_t* obj); /* a slot's joint model, about to be worked out: every frame that draws it does that
                                           anew, so the journal has it only where env_draw reads the last frame's */
void state_vertices(const int32_t* ofs, uint8_t* model);    /* and for some of them, at the offsets of a list that -1 ends: those
                                           alone are kept */
void state_tex(int no);                 /* the texture's texels now belong to the journal: it needs new ones */
size_t state_journal_most(void);

/* frames run again after a load: neither drawn nor heard, nothing written to a file */
extern int state_again;
extern int state_loaded;                /* until a frame begins */

/* the fighters' cloth and hair, a slot each (state_sway.c, state_sway_game.c) */
extern int state_no_sway;
extern int state_sway_slots, state_sway_size;
extern char* state_sway_at;
int state_sway_needs(int slot);
int state_shines(int slot);             /* its costume shines (plput.c's env_draw) */

/* 1 in a frame run again that isn't drawn: what is only looked at, and worked out anew by each frame that draws it, may be left
   out (state_sway.c, nl_obj.c, the edits of plput.c). state_all_drawn: never */
extern int state_all_drawn;
int state_unseen(void);

/* the checks (DOA2_STATE_TEST): state_test.c */
int state_test_on(void);
void state_test_frame(HOST_INPUT* in);  /* before a frame, its input set */
void state_test_ran(void);              /* after it: rolled back and run again */
void state_test_report(void);

#endif
