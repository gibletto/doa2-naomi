/*
 * nl_port.h  What the port's part of the NAOMI library shares: the current matrix, the polygon headers, the textures
 */

#ifndef NL_PORT_H
#define NL_PORT_H

#include <stddef.h>
#include <stdint.h>

#include "rd.h"

/* four rows of four */
typedef struct {
    float m[4][4];
} MTX;

/* nl_obj.c: the memory at to has been written over */
void nl_groups_loaded(const void* to, uint32_t n);

/* nl_matrix.c */
extern MTX nl_xm;
void nl_trig_init(void);
void nl_load_turned_round(const MTX* m);
int nlPushMatrix_asm(const MTX* m);
int nlPopMatrix_asm(int num);

/* nl_ta.c: what the game and its library send through the store queues, to five lists */
#define NL_SQ_BASE 0xB0000000u
#define NL_SQ_LIST 0x00200000u      /* a list's room */
#define NL_SQ_SIZE (5 * NL_SQ_LIST)
void nl_ta_state(RD_STATE* s, uint32_t pcw, uint32_t isp, uint32_t tsp, uint32_t tcw);
void nl_ta_clip(int list, int x0, int y0, int x1, int y1);     /* the rectangle a header's clip bits mean, in tiles */
const uint8_t* nl_ta_box(int list);
void nl_ta_begin(void);             /* a new scene: the lists empty */
void nl_ta_block(int list, const uint32_t* w);  /* 32 bytes, as a queue sends them, given to the renderer */
void prefetch(void* p);

/* nl_tex.c */
typedef struct {
    RD_TEXTURE tex;
    int used, kind;
    int bytes;              /* the chip's size of it */
    int made;               /* its smaller levels are ours (nl_mip.h) */
    void* sent;             /* what the core's memory has of it, for the journal (state.c); NULL: only there */
} NL_TEX;

#define NL_MAX_TEX 0x1000
extern NL_TEX nl_tex[NL_MAX_TEX];
const RD_TEXTURE* nl_tex_find(uint32_t tcw);
void nl_tex_let_go(NL_TEX* t);      /* its texels freed */
void nl_tex_keep(int no);           /* the state's journal (state.c): before it changes */
void nl_tex_back(int no);           /* and once nl_tex has it as it was: into the core's memory too */
void nl_tex_free_all(void);

/* nl_sys.c */
void nl_sys_reset(void);

#endif
