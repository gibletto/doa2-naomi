/*
 * prof.h  Where each frame's time goes: a time for each part, counts, the last two minutes' frames and the slowest of the run.
 * Off by default (doa2.cfg: profile = log or line; DOA2_PROF=1 or a file's name): then a test of prof_on each
 */

#ifndef PROF_H
#define PROF_H

#include <stdint.h>

/* a part is timed whole, those set in under it with it (prof.c's table has their names); each by one thread only */
enum {
    PZ_FRAME,               /* from one prof_frame to the next */
    PZ_GAME,                /* naomi_run_frame: the game's own code, the library's, and the picture's drawing */
        PZ_FIGHT,           /* the tasks before the drawing, but for the next */
        PZ_BONES,           /* the fighters' bones and their matrices (pl_bone_task) */
        PZ_DRAW_PL,         /* the tasks that draw the fighters, with their cloth and hair, */
        PZ_DRAW_STG,        /* the stage */
        PZ_DRAW_HUD,        /* and the gauges */
        PZ_NL_OBJ,          /* the library's models, in the tasks above; in some frames only, as its parts: */
            PZ_NLG_PRE,     /* a group's strips read */
            PZ_NLG_TURN,    /* its vertices turned to the screen */
            PZ_NLG_FIND,    /* what shows found */
            PZ_NLG_LIGHT,   /* the vertices that show lit */
            PZ_NLG_PUT,     /* and written as parameters */
        PZ_NL_TEX,          /* textures loaded */
        PZ_ROM_READ,        /* the cartridge */
        PZ_SND_PACK,        /* sounds put into the sound chip's memory, its driver answering */
        PZ_SND_SYNC,        /* the game's thread waiting for the frame of sound being made */
        PZ_READBACK,        /* a picture taken as a texture; on the MiSTer its copy, made with the drawing */
        PZ_PRESENT,         /* host_present: the renderer's work */
    PZ_GPU_WAIT,            /* the wait for the core, or the graphics card */
    PZ_VBLANK,              /* and for the next frame's time */
    PZ_LATE,                /* the drawing, where it has a thread of its own (nl_late.h), */
    PZ_LATE_WAIT,           /* and the game's waits for it */
    PZ_SND_FRAME,           /* the sound's making; on the MiSTer beside the rest, on a thread of its own */
    PZ_CORE,                /* the core: from the frame's end to the picture's, */
    PZ_CORE_DRAW,           /* and its own count of the drawing */
    PZ_DELAY,               /* from a frame's begin to the refresh now that shows it */
    PZ_PADS,                /* how old the pads are when the game reads them (DOA2_PAD_PROBE) */
    PZ_COUNT
};

enum {
    PC_GROUPS, PC_STRIPS_IN, PC_TRIS_IN, PC_VERTS_IN,       /* the models' groups in sight, before anything is left out */
    PC_STRIPS_OUT, PC_TRIS_OUT = PC_STRIPS_OUT + 3, PC_VERTS_OUT = PC_TRIS_OUT + 3,     /* as parameters: opaque, */
    PC_BYTES = PC_VERTS_OUT + 3,                                                        /* punch-through, translucent */
    PC_DRAWN = PC_BYTES + 3,                                /* the PC's renderers' triangles, by list too */
    PC_TEX_BYTES = PC_DRAWN + 3, PC_ROM_BYTES,              /* loaded in this frame */
    PC_VERTS_TURNED,            /* a group's own */
    PC_FAULTS, PC_PUSHED,       /* Linux: pages of the game's thread read from the disk again, times it was taken off its processor */
    PC_BEHIND, PC_HELD,         /* the MiSTer: frames that wait for the screen, a refresh given up for one less */
    PC_COUNT
};

#ifndef PROF_OFF
extern int prof_on;                     /* 0 nothing, 1 the log, 2 the line on the screen too */
extern int prof_detail;                 /* this frame's models are timed in their parts */
uint32_t prof_clock(void);              /* some nanoseconds a tick */
void prof_add(int part, uint32_t ticks);
extern uint32_t prof_counts[PC_COUNT];
void prof_task(int part);               /* the game's thread goes on with this part, -1: with none of the tasks' */
#define PROF_NOW() (prof_on ? prof_clock() : 0u)
#define PROF_START(v) uint32_t v = PROF_NOW()
#define PROF_STOP(part, v) ((void)(prof_on ? prof_add((part), prof_clock() - (v)) : (void)0))
#define PROF_ADD(part, ticks) ((void)(prof_on ? prof_add((part), (ticks)) : (void)0))
#define PROF_COUNT(what, n) ((void)(prof_on ? prof_counts[what] += (uint32_t)(n) : 0u))
/* the models' parts one after the other: a clock read for each end, none in a frame that isn't detailed */
#define PROF_DETAIL(v) uint32_t v = prof_detail ? prof_clock() : 0u
#define PROF_STEP(part, v) ((void)(prof_detail ? v = prof_step((part), (v)) : 0u))
uint32_t prof_step(int part, uint32_t from);
#define PROF_TASK(part) ((void)(prof_on ? prof_task(part) : (void)0))

void prof_init(void);                   /* DOA2_PROF, else doa2.cfg's profile; again after doa2.cfg changes */
void prof_set(int on);                  /* prof_on's value, from the next frame on */
void prof_frame(void);                  /* a frame's end, its wait with it; not for a frame run again */
void prof_break(void);                  /* the time to the next prof_frame is no frame: a pause, a menu */
void prof_board_frame(void);            /* naomi_board.c's, until a front end calls prof_init */
void prof_us(int part, double us);      /* a time measured elsewhere: the core's */
void prof_note(const char* key, const char* text);      /* for the log's head: the renderer, the core and its clock */
const char* prof_line(void);            /* the line on the screen, a new one each second; NULL: none */
void prof_write(void);                  /* the log, written anew: doa2-profile.txt beside doa2.cfg */
/* a part's times over the frames kept, for a bench; 0 where it has none */
double prof_median(int part, double* p95, double* worst);
void prof_forget(void);                 /* the frames so far */
double prof_read_us(void);              /* what a read of the clock takes */

/* program.c: the stage, and the fighters' numbers (-1: none) */
void host_scene(int* stage, int* p1, int* p2);
#else
#define PROF_NOW() 0u
#define PROF_START(v) ((void)0)
#define PROF_STOP(part, v) ((void)0)
#define PROF_ADD(part, ticks) ((void)0)
#define PROF_COUNT(what, n) ((void)0)
#endif

#endif
