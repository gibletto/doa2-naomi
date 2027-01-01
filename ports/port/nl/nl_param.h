/*
 * nl_param.h  The frame as the PowerVR2's own parameters, written by the library itself for a core that takes them
 * (nl_send set): the models' strips without those that show nothing, the game's own blocks, the textures as the
 * cartridge has them at places in the chip's memory
 */

#ifndef NL_PARAM_H
#define NL_PARAM_H

#include <stdint.h>

#include "nl_port.h"

#define NL_VRAM 0x1000000u
#define NL_VRAM_FIRST 0x10000u      /* below it, the region array and the background's polygon */
enum { NL_LIST_OP, NL_LIST_PT, NL_LIST_TR, NL_LISTS };

/* set before the game starts, by a front end that sends them; DOA2_SEND=1: by the PC, which reads them back into
   rd.h's lists (nl_param_read), so that what they say can be compared with what the library draws without them */
enum { NL_SEND_NONE, NL_SEND_READ, NL_SEND_CORE };
extern int nl_send;
extern uint8_t* nl_vram;            /* the texture memory's 64-bit view */
extern void (*nl_vram_wait)(void);  /* before the texture memory changes: the core done with what it has; may be NULL */
extern void (*nl_vram_wrote)(void); /* after it: all of it there for the core, whichever processor sends the frame; may be NULL */
/* a sending front end's: a frame's first parameter comes; the opaque list has so many bytes by now, each 16 KB; the frame
   so far as a picture into 16-bit texels in rows, which it notes (nl_late.h): the picture is there before a later frame is
   drawn, and after nl_vram_wait. All may be NULL */
extern void (*nl_send_open)(void);
extern void (*nl_send_more)(uint32_t bytes);
extern int (*nl_send_capture)(uint8_t* to, int width, int height);
void nl_param_init(void);

/* a vertex as it is sent */
typedef struct {
    uint32_t pcw;
    float x, y, z, u, v;
    uint32_t base, offset;
} NL_TV;

/* a vertex turned: the depth, the place on the screen */
typedef struct {
    float w, x, y, z;
} NL_PLACE;

/* a header's words as the game or the model has them, the texture's number in tcw. No list: -1 */
typedef struct {
    int list;
    int cull, flat;
    int want;               /* a texture that could have smaller levels and has none yet; 0: none */
    uint32_t w[8];
} NL_HEAD;
void nl_param_head(NL_HEAD* h, uint32_t pcw, uint32_t isp, uint32_t tsp, uint32_t tcw);
void nl_param_whole(NL_HEAD* h, uint32_t tsp, uint32_t tcw);   /* the header of the same words, without the smaller levels made here */
uint32_t nl_param_smaller(const NL_HEAD* h, uint32_t tsp);     /* tsp, its w[2], for the texture one level smaller; the same where it has no levels */
void nl_param_run(NL_HEAD* h, int cull, int flat);  /* a strip's own way of culling and shading */

/* the stretches of a strip that show: first and last corner of each, in seg. Two corners a stretch are sent again, and the
   first twice where a strip's stretch begins at an odd place: a triangle without an area, so that the others turn the way
   they did. past: a bit for each side of the screen a vertex is beyond */
#define NL_SEGS 2048
int nl_param_shown(int cull, const NL_PLACE* p, const uint8_t* past, const uint16_t* idx, int n, int triangles,
                   uint16_t (*seg)[2]);
/* the same by NEON, from nl_neon_corners' codes for the run */
int nl_param_coded(int cull, const NL_PLACE* p, const uint16_t* idx, const uint8_t* code, int n, int triangles,
                   uint16_t (*seg)[2]);
NL_TV* nl_param_room(const NL_HEAD* h, int n);      /* for n vertices of a strip, the header sent if it is another */
void nl_param_block(int queue, const uint32_t* w);  /* 32 bytes the game sent itself */

/* what the game's thread notes (nl_late.h) */
void nl_param_open_put(void);                       /* before a frame's first drawing */
void nl_param_regs_put(void);                       /* the fog, the palette, the background and the shadows as they are now */
void nl_param_begin_put(void);
void nl_param_frame_put(void);                      /* rd_begin_frame */
void nl_param_block_put(int queue, const uint32_t* w);

void nl_param_begin(void);
void nl_param_profile(void);                        /* what the lists hold now into the profile's counts */
void nl_param_into(int list, uint8_t* at);          /* a list's 2 MB elsewhere: only written, in order */
const uint8_t* nl_param_list(int list, uint32_t* bytes);
uint32_t nl_param_volumes(uint8_t* out, uint32_t room);         /* the volumes' list, from rd.h's */
/* a front end's own picture: 16-bit texels in rows of WIDE (a power of 2, as HIGH), OFFSET bytes into the memory kept for these,
   its first W by H at X, Y in front of all; ARGB4444 in the translucent list, else RGB565 */
#define NL_OWN 0x100000u            /* bytes at the end of the texture memory, never the game's */
void nl_param_picture(int list, uint32_t offset, int wide, int high, int x, int y, int w, int h);
void nl_param_registers(uint8_t* regs, uint8_t* low);           /* 0x2000 bytes; 0x200 of the 32-bit view */
void nl_param_read(void);

/* textures */
void nl_param_tex_make(int no, uint32_t bytes, int can);      /* can: smaller levels could be made for it */
void nl_param_tex_load(int no, const void* data, uint32_t skip, uint32_t bytes);   /* skip: bytes of its place left before it */
void nl_param_tex_free(int no);
uint8_t* nl_param_tex_at(int no);                    /* its place, NULL: none */
void nl_param_tex_none(void);
void nl_param_look(const NL_HEAD* h, const NL_TV* a, const NL_TV* b, const NL_TV* c);  /* h->want's, in a triangle drawn */
/* between two frames: those wanted are made, for about so long; past LEAST only while no note waits (nl_late_more) */
void nl_param_levels_work(uint32_t us, uint32_t least);
void nl_param_levels_said(const char* when);        /* into the log */

#endif
