/*
 * nl_sys.c  The NAOMI library's system (nlsystem) and Kamui2's scene, as far as the game asks for them
 */

#include <string.h>

#include "naomi_host.h"
#include "nl_count.h"
#include "nl_param.h"
#include "nl_port.h"
#include "state.h"

typedef struct {
    int16_t unk_0, unk_2, width, height, interlace, vga;
} NLSCREEN;

typedef struct {
    uint8_t palette_changed, palette_mode;
    int16_t unk_02, palettes, vertex_depth;
    int32_t unk_08[4];
    void* palette;
    float znear, zfar, znear_inv;
    float scale_factor;                 /* 28: nl_scale_factor too */
    void* work[6];
    int32_t unk_44;
} NLSYSWORK;

typedef struct {
    uint32_t* buffer;
    uint32_t* ctrl;
} KMVERTEXBUFFDESC;

NLSCREEN nl_scr;
NLSYSWORK NLSystemWork_ = { 0 };
#if defined(_WIN32)
__asm__(".globl _nl_scale_factor\n.set _nl_scale_factor, _NLSystemWork_+0x28\n");
#else
__asm__(".globl nl_scale_factor\n.set nl_scale_factor, NLSystemWork_+0x28\n");
#endif

float nl_objput_param[12];              /* what the model readers take (nl_obj.c) */
int32_t nl_trnsl_blend_mode = 0x68;
int32_t nl_multi_pass, nl_in_scene, nl_UserTileClipMode;
int32_t nl_vwait_count = 1;
int32_t nl_system_config[256];
int32_t nl_texture_max;
void* nl_texture_param;
int32_t nl_txt_count, nl_txt_ofs;
uint32_t nlUseVtxBuffSizeWk[5];
float ScreenVertexBuffer[4];
float LightFragmentBuffer[4];
int32_t kmiExtension[1024];
static uint32_t buffers[5], ctrl;
uint32_t* kmiCurrentVertexBuff = buffers;
KMVERTEXBUFFDESC nl_vertex_buffer = { buffers, &ctrl };

void nlSetWindowSize(float left, float top, float width, float height);
int nlLoadDummyTexture(void);

void nl_sys_reset(void) {
    int i;
    NL_COUNT(nl_count_frame();)
    for (i = 0; i < 5; i++) {
        buffers[i] = NL_SQ_BASE + (uint32_t)i * NL_SQ_LIST;
    }
    nl_ta_begin();
}

void nlInitLibrary(int mode, uint32_t flags, int vsync) {
    (void)mode;
    nl_param_init();
    nl_scr.interlace = flags >> 7 & 1;
    nl_scr.vga = flags >> 15 & 1;
    nl_scr.width = 640;
    nl_scr.height = 480;
    NLSystemWork_.scale_factor = 1.0f;
    nl_vwait_count = vsync;
}

/* the depth is last, as the game has it: the SH-4 passes it apart from the others */
void nlSetBackColorZ(uint32_t r, uint32_t g, uint32_t b, float z) {
    RD_VTX v[3];
    memset(v, 0, sizeof v);
    v[0].z = v[1].z = v[2].z = 1.0f / z;
    v[1].x = nl_scr.width;
    v[2].y = nl_scr.height;
    /* the library's context for it leaves its alpha unused, which is 1 to what blends by it */
    v[0].base = r | 0xFF000000u;
    v[1].base = g | 0xFF000000u;
    v[2].base = b | 0xFF000000u;
    rd_background_plane(v);
}

void nlSetBackColor(uint32_t r, uint32_t g, uint32_t b) {
    nlSetBackColorZ(r, g, b, 100000.0f);
}

int nlCreateVertexBuffer(int op, int om, int tr, int tm) {
    (void)op, (void)om, (void)tr, (void)tm;
    nlLoadDummyTexture();
    nlSetWindowSize(0.0f, 0.0f, 640.0f, 480.0f);
    nl_sys_reset();
    return 0;
}

void nlSetVsyncCount(int n) {
    nl_vwait_count = n;
}

void nlSetTrnslMode(int src, int dst) {
    nl_trnsl_blend_mode = ((~src & 7) << 5) + ((~dst & 7) << 2);
}

void nlVtxBufScanInit(void) {
    memcpy(nlUseVtxBuffSizeWk, buffers, sizeof nlUseVtxBuffSizeWk);
}

/* the user's clip: a rectangle of tiles for each list, and whether what is inside or outside it is drawn */
void nlSetUserTileClip(int x0, int y0, int x1, int y1, int mask) {
    int i;
    for (i = 0; i < 5; i++) {
        if (mask >> i & 1) {
            nl_ta_clip(i, x0, y0, x1, y1);
        }
    }
}

void nlFlushTileClip(int list, int mode) {
    (void)list;
    ctrl = 0x800000u | (uint32_t)mode << 16;
}

/* 16-bit colours, or 32-bit ones in the palette's mode for them */
extern uint32_t PaletteBuffer_[1024];
void nlSetPaletteData(int entry, const void* data, int count) {
    int i;
    for (i = 0; i < count && entry + i < 1024; i++) {
        if (NLSystemWork_.palette_mode == 3) {
            PaletteBuffer_[entry + i] = ((const uint32_t*)data)[i];
        } else {
            ((uint16_t*)&PaletteBuffer_[entry + i])[0] = ((const uint16_t*)data)[i];
        }
    }
    NLSystemWork_.palette_changed = 1;
}

/* ---- fog ---- */

void kmSetFogTable(const float* t) {
    rd_fog_table(t);
}

void kmSetFogTableColor(uint32_t argb) {
    rd_fog_color(argb);
}

void kmSetFogDensity(uint32_t v) {
    rd_fog_density(v);
}

/* ---- nothing to do here ---- */

void kmBeginScene(void* c) { (void)c; }
void kmEndScene(void* c) { (void)c; }
void kmBeginPass(void* b) { (void)b; nl_sys_reset(); }
void kmEndPass(void* b) { (void)b; }
void kmSetPixelClipping(int l, int t, int w, int h) { (void)l, (void)t, (void)w, (void)h; }
void nlInitDrawModel(void* a, void* b) { (void)a, (void)b; }
void nlSetBorderColor(uint32_t c) { (void)c; }
void nlSetColorClampValue(uint32_t lo, uint32_t hi) { (void)lo, (void)hi; }
void nlSetCullingVal(float v) { (void)v; }
void nlSetFatalErrorMode(int m) { (void)m; }
void nlSysMetricsInit(void) { }
void nlSysMetricsStart(void) { }
int nlSysMetricsGetLastRenderTime(void) { return 1000; }
void nlSysSetTextureSize(int n) { (void)n; }
void nlSysUseLatency2V(void) { }
void nlSysSetDirectListTypeLatency2V(int t) { (void)t; }
void nlUseSameModifier(void) { }

/* the time a frame's work took: always the same here, so that a run repeats */
void nlSysMetricsCpuPowerStart(void) { }
int nlSysMetricsCpuPowerGet(void) { host_poll(); return 4000; }
int nlSysMetricsCpuPowerEnd(void) { return 4000; }

void nl_sys_state(STATE_ADD add) {
    add(&nl_scr, sizeof nl_scr, "nl_scr");
    add(&NLSystemWork_, sizeof NLSystemWork_, "NLSystemWork_");
    add(nl_objput_param, sizeof nl_objput_param, "nl_objput_param");
    add(&nl_trnsl_blend_mode, sizeof nl_trnsl_blend_mode, "nl_trnsl_blend_mode");
    add(&nl_multi_pass, sizeof nl_multi_pass, "nl_multi_pass");
    add(&nl_in_scene, sizeof nl_in_scene, "nl_in_scene");
    add(&nl_UserTileClipMode, sizeof nl_UserTileClipMode, "nl_UserTileClipMode");
    add(&nl_txt_count, sizeof nl_txt_count, "nl_txt_count");
    add(&nl_txt_ofs, sizeof nl_txt_ofs, "nl_txt_ofs");
    add(nlUseVtxBuffSizeWk, sizeof nlUseVtxBuffSizeWk, "nlUseVtxBuffSizeWk");
    add(ScreenVertexBuffer, sizeof ScreenVertexBuffer, "ScreenVertexBuffer");
    add(LightFragmentBuffer, sizeof LightFragmentBuffer, "LightFragmentBuffer");
    add(buffers, sizeof buffers, "buffers");
    add(&nl_xm, sizeof nl_xm, "nl_xm");
}
