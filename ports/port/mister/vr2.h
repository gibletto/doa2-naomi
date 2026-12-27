/*
 * vr2.h  The calls of Pinedra's port kit (vr2/pnd_vr2.c) that we use, and the chip's memory as it wants it: at the
 * console's addresses
 */

#ifndef VR2_H
#define VR2_H

#include <stdint.h>

#include "vr2/dev.h"

int pnd_vr2_on(void);                           /* opens the core; ends the program where there is none */
void pnd_vr2_list_init(int slot);               /* a frame begins; its parameters' area, 0 to 7 */
void pnd_vr2_ta(const void* data, uint32_t bytes);
int pnd_vr2_render(int slot, int to_texture);   /* the frame's end */
void pnd_vr2_tick(void);                        /* looks which frames are done */
void pnd_vr2_wait(void);                        /* until all are */
void pnd_vr2_watch(void);                       /* ends the program when the core is gone or hangs */
double pnd_vr2_core_ms(void);                   /* the last frame done: from its end here to the core's */
pnd_dev* pnd_vr2_dev(void);
uint8_t* pnd_vr2_ta_next(uint32_t* room);       /* where the frame's next parameter goes, and how many fit */
/* so many bytes from there counted in, to be written; the core may read all before them */
uint8_t* pnd_vr2_ta_reserve(uint32_t bytes, int* dropped, uint32_t* at);
int pnd_vr2_vblank_take(void);                  /* counts what the analog output took, for the lines on the fields */
void pnd_vr2_stats(unsigned long n);            /* a few lines on the last n frames */
extern unsigned long port_frames;               /* the frame's number, for PND_VR2_SHOT */

#define VR2_VRAM_SIZE 0x01000000u
#define VR2_REGS ((uint8_t*)0xA05F8000u)
#define VR2_VRAM64 ((uint8_t*)0xA4000000u)
#define VR2_VRAM32 ((uint8_t*)0xA5000000u)

int vr2_map(void);                              /* those three, before anything else is mapped; 0: taken */

#endif
