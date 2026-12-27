/*
 * nl_count.h  What a frame sends, counted (a build with -DDOA2_COUNT; else nothing): DOA2_COUNT=file, a line a frame;
 * DOA2_TADUMP=N,... those frames as the chip would get it, a file for the model of Pinedra's SPEC VR2
 */

#ifndef NL_COUNT_H
#define NL_COUNT_H

#ifdef DOA2_COUNT
#include <stdio.h>

#include "nl_port.h"

/* in the order of nl_count.c's names */
enum {
    C_PUT, C_GROUP, C_GROUP_OUT, C_OUT_VTX, C_RUN, C_RUN_HID, C_VTX, C_VTX_HID, C_VTX_SHARED, C_VTX_LIT, C_VTX_SPEC,
    C_VTX_ML, C_VTX_COL, C_KEEP_DATA, C_KEEP_LIT, C_KEEP_ALL, C_AGAIN,
    C_TRI, C_BACK, C_TINY, C_OFF, C_SHOWN, C_BOTH, C_BOTH_BACK, C_SPECK, C_BY_WHO
};
enum {
    C_STATE = C_BY_WHO * 3, C_STATE_KINDS, C_SPRITE, C_TA_BYTES, C_TRI_OP, C_TRI_PT, C_TRI_TR, C_PX_OP, C_PX_PT, C_PX_TR,
    C_PX_MIP, C_PX_NOMIP, C_PX_SHRUNK, C_PX_BIG, C_TEX, C_TEX_KB, C_LOAD, C_LOAD_KB, C_MEM_KB, C_PAL, C_CAPTURE, C_VOL, C_VOL_GROUP,
    C_FOG_TABLE, C_FOG_VERTEX, C_CLIP, C_BUMP, C_TWO_VOL, C_ACCUM, C_CLAMP, C_SUPER, C_TRILINEAR, C_SHADOWED, C_OFFSET,
    C_F1555, C_F565, C_F4444, C_FPAL4, C_FPAL8, C_FVQ, C_FMIP, C_FSTRIDE, C_FRECT, C_ALL
};
extern double nl_count[C_ALL];
extern int nl_count_who;            /* 0 the fighters' drawing, 1 the stage's, 2 the rest */
void nl_count_frame(void);
void nl_count_group(const uint8_t* g, int len, const void* light, int light_len, const void* mtx, int mtx_len, int vertices);
void nl_count_strip(const RD_STATE* s, const RD_VTX* v, int n);
void nl_count_header(uint32_t pcw, uint32_t isp, uint32_t tsp, uint32_t tcw);
void nl_count_run(const RD_STATE* s, const RD_VTX* v, int n, int triangles, int behind);
void nl_count_texture(int no);
void nl_count_dump(void);           /* the frame as the chip gets it, DOA2_TADUMP's, in DOA2_OUT */
FILE* nl_count_groups(void);        /* one of those frames' groups are saved to it (nl_bench.h), or NULL */
void nl_count_groups_end(FILE* f);  /* nl_obj.c */
#define NL_COUNT(...) __VA_ARGS__
#define NL_ADD(what, n) (nl_count[(what) + C_BY_WHO * nl_count_who] += (n))
#define NL_ADD1(what, n) (nl_count[what] += (n))
#else
#define NL_COUNT(...)
#define NL_ADD(what, n)
#define NL_ADD1(what, n)
#endif

#endif
