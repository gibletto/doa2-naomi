/* The whole picture: the colours it is drawn in, fades to and from black and white, its negative, the
   blur of the frames before, and what the storyboards do to it in their scenes. */
#include "types.h"
#include "sega.h"
#include "matrix.h"
#include "strip.h"
#include "stg.h"
#include "modelobj.h"
#include "key.h"
#include "gamenow.h"
#include "stg_id.h"
#include "conte.h"
#include "screen.h"
#include "camera.h"
#include "stgnow.h"

/* models of efc_obj */
#define OBJ_KEPT		134			/* a board with the picture kept as its texture, */
#define OBJ_KEPT2		135			/* the same in triangles, */
#define OBJ_FADE		136			/* a plain one, */
#define OBJ_KEPT_SHARD	138			/* and the kept picture's one, to break in pieces */
#define OBJ_SMOKE		143
#define OBJ_WARP		146
#define OBJ_NEGA		147
#define OBJ_BEAM		155

#define KEPT_VTX		350			/* the vertices of OBJ_WARP */
#define SHARD_MAX		110
#define SHARD_VTX		( SHARD_MAX * 3 )
#define SHARD_TURN		1			/* the pieces turn as they fall; 0, they are not there */
#define SHARD_OBJ_SIZE	2700		/* OBJ_KEPT_SHARD in words */

#define FADE_TIME		30			/* the usual time of a fade, */
#define CROSS_TIME		30
#define KEEP_TIME		60			/* and for the picture kept to go half dark */

#define SMOKE_START		155			/* the scenes' smoke */
#define SMOKE_TIME		55

#define BACK_Z			1000000.0f	/* how far off the plain colour behind everything is */
#define KEPT_V			0.9375f		/* the picture is 480 lines high, in a texture of 512 */

/* a colour by its parts */
typedef union COLOR_B {
	Uint32	color;
	struct {
		Uint8	b, g, r, a;
	} c;
} COLOR_B;

/* a vertex's place and the way it faces, as words */
typedef struct BEAM_VTX {
	STG_FLAG_F	x, y, z;
	Sint32	normal;
} BEAM_VTX;

/* a piece of the broken picture */
typedef struct SHARD {
	VECTOR	pos;			/* 00 */
	VECTOR	speed;			/* 0c */
	Uint16	rx, rz;			/* 18 */
	Sint16	rot_x, rot_z;	/* 1c */
	Uint16	time;			/* 20 */
} SHARD;

/* colours set by hand, with the levers */
typedef struct HAND_COLOR {
	COLOR_F	rgb;			/* 00 */
	Sint32	color[2];		/* 0c */
	Uint8	unk_14[0x24];
} HAND_COLOR;

typedef struct UV {
	STG_FLAG_F	u, v;
} UV;

#pragma inline( view_color_init, screen_clear, screen_nega_ck, shard_draw )

/****************************************************************/
/*			Data												*/
/****************************************************************/
/* the beam of light the stages use: the place of each of its vertices, and the way it faces */
static BEAM_VTX beam_vtx[] = {
	{ 0.7427612f, 0.37235725f, 0.037160051f, 0x00552A54 },
	{ 0.49013755f, 0.32442457f, 0.33554847f, 0x00593A46 },
	{ 0.5437276f, 0.6282557f, 0.037160051f, 0x003F4854 },
	{ 0.32867572f, 0.4872958f, 0.3355485f, 0x003B5846 },
	{ 0.26191494f, 0.7885083f, 0.037160051f, 0x001E5A54 },
	{ 0.117176541f, 0.57598162f, 0.3355485f, 0x00156846 },
	{ -0.05977103f, 0.82871593f, 0.037160051f, 0x00FA5F54 },
	{ -0.1121618f, 0.5769798f, 0.3355485f, 0x00EC6846 },
	{ -0.37235746f, 0.7427612f, 0.037160051f, 0x00D65554 },
	{ -0.32442466f, 0.4901374f, 0.3355485f, 0x00C65946 },
	{ -0.6282557f, 0.54372752f, 0.037160051f, 0x00B83F54 },
	{ -0.4872958f, 0.32867557f, 0.3355485f, 0x00A83B46 },
	{ -0.7885084f, 0.26191485f, 0.037160051f, 0x00A61E54 },
	{ -0.5759816f, 0.11717647f, 0.33554847f, 0x00981546 },
	{ -0.828716f, -0.059771203f, 0.037160051f, 0x00A1FA54 },
	{ -0.57697982f, -0.112161913f, 0.33554847f, 0x0098EC46 },
	{ -0.74276132f, -0.37235761f, 0.037160021f, 0x00ABD654 },
	{ -0.49013731f, -0.32442472f, 0.33554847f, 0x00A7C646 },
	{ -0.54372722f, -0.628256f, 0.037160021f, 0x00C1B854 },
	{ -0.3286755f, -0.48729593f, 0.33554847f, 0x00C5A846 },
	{ -0.26191476f, -0.7885082f, 0.037160021f, 0x00E2A654 },
	{ -0.117176421f, -0.5759816f, 0.33554847f, 0x00EB9846 },
	{ 0.05977135f, -0.82871593f, 0.037160021f, 0x0006A154 },
	{ 0.11216202f, -0.5769798f, 0.33554847f, 0x00149846 },
	{ 0.37235752f, -0.7427609f, 0.037160021f, 0x002AAB54 },
	{ 0.32442472f, -0.4901372f, 0.33554847f, 0x003AA746 },
	{ 0.6282562f, -0.5437272f, 0.037160021f, 0x0048C154 },
	{ 0.48729602f, -0.32867542f, 0.33554847f, 0x0058C546 },
	{ 0.7885084f, -0.26191456f, 0.037160021f, 0x005AE254 },
	{ 0.5759816f, -0.1171764f, 0.33554847f, 0x0068EB46 },
	{ 0.828716f, 0.059770875f, 0.037160051f, 0x005F0654 },
	{ 0.57697982f, 0.112161711f, 0.33554847f, 0x00681446 },
	{ 0.7427612f, 0.37235725f, 0.037160051f, 0x00552A54 },
	{ 0.49013755f, 0.32442457f, 0.33554847f, 0x00593A46 },
	{ 0.31973073f, 0.26642097f, 0.63806743f, 0x0056493A },
	{ 0.3973476f, 0.12378531f, 0.63806743f, 0x006C223A },
	{ 0.41447202f, -0.037695356f, 0.6380674f, 0x0071F73A },
	{ 0.36849687f, -0.19343754f, 0.6380674f, 0x0065CC3A },
	{ 0.26642111f, -0.3197305f, 0.6380674f, 0x0049AA3A },
	{ 0.12378552f, -0.39734751f, 0.6380674f, 0x0022943A },
	{ -0.03769539f, -0.41447202f, 0.6380674f, 0x00F78F3A },
	{ -0.19343754f, -0.36849681f, 0.6380674f, 0x00CC9B3A },
	{ -0.31973061f, -0.2664211f, 0.6380674f, 0x00AAB73A },
	{ -0.39734754f, -0.1237855f, 0.63806743f, 0x0094DE3A },
	{ -0.41447202f, 0.03769542f, 0.63806743f, 0x008F093A },
	{ -0.36849675f, 0.19343761f, 0.63806743f, 0x009B343A },
	{ -0.26642111f, 0.3197306f, 0.63806743f, 0x00B7563A },
	{ -0.12378537f, 0.39734751f, 0.63806743f, 0x00DE6C3A },
	{ 0.037695524f, 0.41447202f, 0.63806743f, 0x0009713A },
	{ 0.19343775f, 0.36849681f, 0.63806743f, 0x0034653A },
	{ 0.31973073f, 0.26642097f, 0.63806743f, 0x0056493A },
	{ 1.1123144f, 0.35226077f, -0.28893036f, 0x00521A5D },
	{ 0.89284f, 0.75111074f, -0.28893036f, 0x0042385D },
	{ 0.5374392f, 1.0356112f, -0.28893033f, 0x00274D5D },
	{ 0.10021755f, 1.1624482f, -0.28893033f, 0x0007565D },
	{ -0.35226092f, 1.112314f, -0.28893033f, 0x00E6525D },
	{ -0.751111f, 0.89283973f, -0.28893036f, 0x00C8425D },
	{ -1.0356113f, 0.53743881f, -0.28893036f, 0x00B3275D },
	{ -1.1624483f, 0.10021731f, -0.2889304f, 0x00AA075D },
	{ -1.1123139f, -0.3522611f, -0.28893042f, 0x00AEE65D },
	{ -0.89283962f, -0.751111f, -0.28893042f, 0x00BEC85D },
	{ -0.5374386f, -1.0356112f, -0.28893042f, 0x00D9B35D },
	{ -0.100217112f, -1.1624481f, -0.28893042f, 0x00F9AA5D },
	{ 0.3522613f, -1.1123137f, -0.28893042f, 0x001AAE5D },
	{ 0.7511111f, -0.8928396f, -0.28893042f, 0x0038BE5D },
	{ 1.0356113f, -0.5374384f, -0.28893042f, 0x004DD95D },
	{ 1.1624483f, -0.100217701f, -0.2889304f, 0x0056F95D },
	{ 1.1123144f, 0.35226077f, -0.28893036f, 0x00521A5D },
	{ 0.16181617f, 0.18520652f, 0.9749687f, 0x004D5A2E },
	{ 0.22037413f, 0.10918422f, 0.9749687f, 0x006A352E },
	{ 0.24538227f, 0.016539561f, 0.9749687f, 0x0076082E },
	{ 0.23303326f, -0.07862326f, 0.9749687f, 0x0071DB2E },
	{ 0.18520667f, -0.16181613f, 0.9749687f, 0x005AB32E },
	{ 0.10918428f, -0.22037407f, 0.9749687f, 0x0035962E },
	{ 0.016539524f, -0.24538224f, 0.9749687f, 0x00088A2E },
	{ -0.07862326f, -0.23303324f, 0.9749687f, 0x00DB8F2E },
	{ -0.16181614f, -0.18520666f, 0.9749687f, 0x00B3A62E },
	{ -0.2203741f, -0.10918427f, 0.9749687f, 0x0096CB2E },
	{ -0.24538224f, -0.016539503f, 0.9749687f, 0x008AF82E },
	{ -0.23303326f, 0.07862333f, 0.9749687f, 0x008F252E },
	{ -0.18520652f, 0.16181617f, 0.9749687f, 0x00A64D2E },
	{ -0.10918426f, 0.2203741f, 0.9749687f, 0x00CB6A2E },
	{ -0.016539461f, 0.24538224f, 0.9749687f, 0x00F8762E },
	{ 0.078623392f, 0.23303324f, 0.9749687f, 0x0025712E },
	{ 0.16181617f, 0.18520652f, 0.9749687f, 0x004D5A2E },
	{ 1.5578336f, 0.24612903f, -0.62588954f, 0x004F0C63 },
	{ 1.3450603f, 0.82355071f, -0.62588954f, 0x00442963 },
	{ 0.9275145f, 1.2755939f, -0.62588954f, 0x002F4063 },
	{ 0.36876354f, 1.5334394f, -0.62588954f, 0x00134E63 },
	{ -0.2461292f, 1.5578335f, -0.62588954f, 0x00F44F63 },
	{ -0.8235508f, 1.3450602f, -0.62588954f, 0x00D74463 },
	{ -1.2755942f, 0.92751432f, -0.62588954f, 0x00C02F63 },
	{ -1.533441f, 0.3687632f, -0.62588954f, 0x00B21363 },
	{ -1.5578338f, -0.24612928f, -0.6258897f, 0x00B1F463 },
	{ -1.3450598f, -0.823551f, -0.6258897f, 0x00BCD763 },
	{ -0.92751414f, -1.275594f, -0.6258897f, 0x00D1C063 },
	{ -0.36876277f, -1.5334408f, -0.6258897f, 0x00EDB263 },
	{ 0.2461298f, -1.5578335f, -0.6258897f, 0x000CB163 },
	{ 0.82355112f, -1.3450598f, -0.6258897f, 0x0029BC63 },
	{ 1.2755942f, -0.927514f, -0.6258897f, 0x0040D163 },
	{ 1.5334393f, -0.36876366f, -0.62588954f, 0x004EED63 },
	{ 1.5578336f, 0.24612903f, -0.62588954f, 0x004F0C63 },
	{ 0.06996782f, 0.121609271f, 1.3183679f, 0x00406727 },
	{ 0.111179762f, 0.08557681f, 1.3183679f, 0x00624727 },
	{ 0.13546552f, 0.036516011f, 1.3183679f, 0x00761B27 },
	{ 0.13912787f, -0.018103973f, 1.3183679f, 0x0078ED27 },
	{ 0.121609353f, -0.06996779f, 1.3183679f, 0x0067C027 },
	{ 0.08557687f, -0.111179732f, 1.3183679f, 0x00479E27 },
	{ 0.036516015f, -0.13546554f, 1.3183679f, 0x001B8A27 },
	{ -0.018103974f, -0.13912786f, 1.3183679f, 0x00ED8827 },
	{ -0.06996779f, -0.1216093f, 1.3183679f, 0x00C09927 },
	{ -0.111179762f, -0.085576833f, 1.3183679f, 0x009EB927 },
	{ -0.13546552f, -0.036515985f, 1.3183679f, 0x008AE527 },
	{ -0.13912787f, 0.018104036f, 1.3183679f, 0x00881327 },
	{ -0.12160928f, 0.0699678f, 1.3183679f, 0x00994027 },
	{ -0.08557683f, 0.111179762f, 1.3183679f, 0x00B96227 },
	{ -0.03651598f, 0.13546555f, 1.3183679f, 0x00E57627 },
	{ 0.018104086f, 0.13912789f, 1.3183679f, 0x00137827 },
	{ 0.06996782f, 0.121609271f, 1.3183679f, 0x00406727 },
	{ 0.0054966291f, 0.009553551f, 1.6753173f, 0x00356C2A },
	{ 0.008734205f, 0.0067228512f, 1.6753173f, 0x005A4F2A },
	{ 0.010642075f, 0.0028686752f, 1.6753173f, 0x0072272A },
	{ 0.0109297941f, -0.0014222395f, 1.6753173f, 0x0078F92A },
	{ 0.009553553f, -0.005496624f, 1.6753173f, 0x006CCB2A },
	{ 0.006722855f, -0.008734202f, 1.6753173f, 0x004FA62A },
	{ 0.0028686754f, -0.0106420741f, 1.6753173f, 0x00278E2A },
	{ -0.0014222436f, -0.010929789f, 1.6753173f, 0x00F9882A },
	{ -0.0054966263f, -0.009553552f, 1.6753173f, 0x00CB942A },
	{ -0.008734203f, -0.006722854f, 1.6753173f, 0x00A6B12A },
	{ -0.010642075f, -0.0028686747f, 1.6753173f, 0x008ED92A },
	{ -0.010929791f, 0.0014222438f, 1.6753173f, 0x0088072A },
	{ -0.009553553f, 0.005496626f, 1.6753173f, 0x0094352A },
	{ -0.0067228531f, 0.008734204f, 1.6753173f, 0x00B15A2A },
	{ -0.0028686722f, 0.010642081f, 1.6753173f, 0x00D9722A },
	{ 0.0014222438f, 0.010929791f, 1.6753173f, 0x0007782A },
	{ 0.0054966291f, 0.009553551f, 1.6753173f, 0x00356C2A },
	{ 2.0996082f, -0.040529345f, -1.0099999f, 0x004EFE64 },
	{ 1.9242758f, -0.84092963f, -1.01f, 0x0047E064 },
	{ 1.45599f, -1.5133051f, -1.01f, 0x0036C764 },
	{ 0.76604194f, -1.9552945f, -1.0100002f, 0x001CB764 },
	{ -0.040528287f, -2.099608f, -1.0100002f, 0x00FEB264 },
	{ -0.84092862f, -1.9242759f, -1.0100002f, 0x00E0B964 },
	{ -1.5133054f, -1.4559896f, -1.0100002f, 0x00C7CA64 },
	{ -1.9552945f, -0.7660419f, -1.0100002f, 0x00B7E464 },
	{ -2.0996082f, 0.0405288f, -1.01f, 0x00B20264 },
	{ -1.924276f, 0.840929f, -1.01f, 0x00B92064 },
	{ -1.4559898f, 1.5133056f, -1.0099999f, 0x00CA3964 },
	{ -0.7660417f, 1.9552947f, -1.0099999f, 0x00E44964 },
	{ 0.040529047f, 2.0996082f, -1.0099999f, 0x00024E64 },
	{ 0.8409295f, 1.9242758f, -1.0099999f, 0x00204764 },
	{ 1.5133058f, 1.4559894f, -1.0099999f, 0x00393664 },
	{ 1.955295f, 0.76604122f, -1.0099999f, 0x00491C64 },
	{ 2.0996082f, -0.040529345f, -1.0099999f, 0x004EFE64 },
} ;

/* the colours of the whole picture, by the storyboards' number */
static VIEW_COLOR view_color_tbl[] = {
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0xFF000000, 0x00000000 },
	{ 0.0f, 0.0f, 0.0f, 0xFF000000, 0x00000000, 0xFF000000, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00FFFFFF, 0xFFFFFFFF, 0xFFFFFFFF },
	{ 0.0f, 0.88f, 0.77f, 0xFFFFFFFF, 0x00000000, 0xFF000000, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0xFF000000, 0x00000000 },
	{ 0.0f, 0.0f, 0.0f, 0xFF000000, 0x00000000, 0xFF000000, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00FFFFFF, 0xFFFFFFFF, 0xFFFFFFFF },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0x005C8EA5, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0xFF000000, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0xFF000000, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0x0000306E, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0xFF000000, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0xFF000000, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0xFF000000, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0xFF000000, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0xFF000000, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0xFF000000, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0xFF000000, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0xFF000000, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0xFF000000, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0xFF000000, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0xFF000000, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0x00FFFFFF, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0x00FFFFFF, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0xFF000000, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0x00F0FFFD, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0xFFC6EDEA, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0xFF000000, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0xFF000000, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0xFF000000, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0xFF000000, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0xFF000000, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0xFF000000, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0xFF000000, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0xFF000000, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0xFF000000, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0xFF000000, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0xFF000000, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0xFF000000, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0xFF000000, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0xFF000000, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0xFF000000, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0xFF000000, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0xFF000000, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0xFF000000, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0xFF000000, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0xFF000000, 0x00000000 },
	{ 1.0f, 1.0f, 1.0f, 0xFFFFFFFF, 0x00000000, 0xFF000000, 0x00000000 },
} ;

/* the smoke's models, by the frame. Tecmo's slip: SMOKE_TIME goes four past the end, to the zeros that start texdraw.c's stg_tex_tbl */
static Sint32 smoke_no[] = {
	107, 107, 107, 116, 116, 116, 117, 117, 117, 118, 118, 118,
	119, 119, 119, 120, 120, 120, 121, 121, 121, 122, 122, 122,
	123, 123, 123, 108, 108, 108, 109, 109, 109, 110, 110, 110,
	111, 111, 111, 112, 112, 112, 113, 113, 113, 114, 114, 114,
	115, 115, 115,
} ;

/****************************************************************/
/*			Work												*/
/****************************************************************/
Sint32 unk_0C2438EC ;			/* nothing uses it */
Sint32 fade_time_req ;				/* how long a fade that starts takes, 0 for FADE_TIME */
Sint32 back_stg ;					/* the stage of the frame before */
Uint8 unk_0C2438F8[0x38] ;			/* nothing uses it */
Sint32 cross_cnt ;					/* the frames left of the picture kept over the new ones */
Sint32 keep_cnt ;					/* and of its going dark */
Sint32 fade_cnt ;					/* the frames left of a fade */
Sint32 fade_time ;					/* of so many */
STG_VTX kept_vtx[KEPT_VTX * 2] ;	/* OBJ_WARP's vertices, for warp_uv; then OBJ_KEPT2's, not read */
Sint32 kept_vtx_num ;				/* how many; not read */
Float blur_alpha ;					/* how much of the frame before EFF_BLUR_OUT leaves */
STG_VTX shard_vtx[SHARD_VTX] ;		/* the pieces' vertices, from each one's middle, */
STG_VTX shard_vtx_now[SHARD_VTX] ;	/* and as they are now */
VECTOR shard_pos[SHARD_MAX] ;		/* their middles in the whole picture */
static SHARD shard[SHARD_MAX] ;
Sint32 shard_obj[SHARD_OBJ_SIZE] ;
UV warp_uv[KEPT_VTX] ;				/* where OBJ_WARP's vertices are in its texture at first */
Uint8 fade_kind ;					/* SCREEN_TO_BLACK to SCREEN_FROM_WHITE */
VIEW_COLOR view_color_next ;		/* view_color is on its way to it, */
Sint16 view_color_cnt ;				/* in so many frames: -1, it has just come there */
HAND_COLOR hand_color ;				/* only its two editors read it, and nothing calls them */
Uint8 unk_0C252D64 ;				/* these two are only cleared */
Uint8 unk_0C252D65 ;

/****************************************************************/
/*			Prototypes											*/
/****************************************************************/
void screen_keep( void ) ;
void screen_nega_ck( void ) ;
void screen_cross( void ) ;
void obj_v_fit( Sint32 *obj ) ;
void obj_v_fit2( Sint32 *obj ) ;
Sint32 obj_vtx_get( Sint32 *obj, STG_VTX *vtx ) ;
static Sint32 vtx_get( Sint32 *p, STG_VTX *vtx ) ;
void obj_vtx_set( Sint32 *obj, STG_VTX *vtx ) ;
static Sint32 vtx_set( Sint32 *p, STG_VTX *vtx ) ;
void view_color_init( void ) ;
void view_color_step( void ) ;
Uint32 color_step( Uint32 from, Uint32 to, Sint16 n ) ;
void view_color_put( void ) ;
static void shard_init( void ) ;
static void shard_main( void ) ;
void screen_scene( void ) ;
void obj_flip_off( Sint32 *obj ) ;
void warp_init( void ) ;
void warp_main( void ) ;
void screen_fade( void ) ;
void beam_init( void ) ;
void screen_smoke( void ) ;

/* a camera of its own where the view's is, then the matrix at dist before it, facing it */
#define MTX_FRONT( dist, fov ) \
	from.x = cam_x ; \
	from.y = cam_y ; \
	from.z = cam_z ; \
	to.x = cam_look_x ; \
	to.y = cam_look_y ; \
	to.z = cam_look_z ; \
	nlUnitMatrix() ; \
	nlLookAt( &from, &to, 0 ) ; \
	mtx_store( &m ) ; \
	nlMatrixMode( 3 ) ; \
	nlUnitMatrix() ; \
	nlPerspective( fov, 4.0f / 3.0f, 0.1f, 300.0f ) ; \
	nlMatrixMode( 1 ) ; \
	mtx_load( &m ) ; \
	from.x -= to.x ; \
	from.y -= to.y ; \
	from.z -= to.z ; \
	len = nlScalor( &from ) ; \
	rate = ( len - ( dist ) ) / len ; \
	from.x = to.x + from.x * rate ; \
	from.y = to.y + from.y * rate ; \
	from.z = to.z + from.z * rate ; \
	nlTranslate( from.x, from.y, from.z ) ; \
	mtx_rot_y( cam_ang_y ) ; \
	mtx_rot_x( -cam_ang_x )

/****************************************************************/
/*			The picture											*/
/****************************************************************/
/* makes the models it draws ready, and cuts the picture kept in its pieces */
void screen_init( void )
{
	Sint32 i, j, k ;
	Sint32 *p, *q ;
	STG_VTX *v ;
	UV *uv ;

	fade_kind = 0 ;
	unk_0C252D64 = 0 ;
	unk_0C252D65 = 0 ;
	hand_color.rgb.r = 1.0f ;
	hand_color.rgb.g = 1.0f ;
	hand_color.rgb.b = 1.0f ;
	hand_color.color[0] = 0xFFFFFFFF ;
	hand_color.color[1] = 0 ;
	screen_clear() ;
	obj_v_fit( efc_obj[OBJ_KEPT] ) ;
	obj_v_fit( efc_obj[OBJ_KEPT2] ) ;
	obj_v_fit2( efc_obj[OBJ_KEPT_SHARD] ) ;
	obj_flip_off( efc_obj[OBJ_WARP] ) ;
	obj_fog_set( efc_obj[OBJ_SMOKE], 0 ) ;
	kept_vtx_num = obj_vtx_get( efc_obj[OBJ_WARP], kept_vtx ) ;
	v = kept_vtx ;
	uv = warp_uv ;
	i = KEPT_VTX ;
	do {
		uv->u.f = v->u ;
		uv->v.f = v->v.f * KEPT_V ;
		v ++ ;
		uv ++ ;
	} while( -- i ) ;
	kept_vtx_num = obj_vtx_get( efc_obj[OBJ_KEPT2], kept_vtx ) ;
	p = efc_obj[OBJ_KEPT_SHARD] ;
	q = shard_obj ;
	for( i = SHARD_OBJ_SIZE ; i ; i -- ) {
		*q = *p ;
		p = p + 1 ;
		q ++ ;
	}
	obj_vtx_get( shard_obj, shard_vtx ) ;
	for( i = 0, k = 0 ; i < SHARD_VTX ; i = i + 3, k ++ ) {
		shard_pos[k].x = ( ( &shard_vtx[i] )->x.f + ( &shard_vtx[i] + 1 )->x.f + ( &shard_vtx[i] + 2 )->x.f ) * ( 1.0f / 3.0f ) ;
		shard_pos[k].y = ( ( &shard_vtx[i] )->y + ( &shard_vtx[i] + 1 )->y + ( &shard_vtx[i] + 2 )->y ) * ( 1.0f / 3.0f ) ;
		shard_pos[k].z = ( ( &shard_vtx[i] )->z + ( &shard_vtx[i] + 1 )->z + ( &shard_vtx[i] + 2 )->z ) * ( 1.0f / 3.0f ) ;
		for( j = 0 ; j < 3 ; j ++ ) {
			shard_vtx[i + j].x.f -= shard_pos[k].x ;
			shard_vtx[i + j].y -= shard_pos[k].y ;
			shard_vtx[i + j].z -= shard_pos[k].z ;
		}
	}
	beam_init() ;
	obj_blend_set( efc_obj[OBJ_NEGA], BLEND_INV_COLOR, BLEND_ZERO ) ;
}

/* everything done to the whole picture, each frame */
void screen_draw( void )
{
	view_color_put() ;
	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	screen_blur( 1.0f, 0.7f ) ;
	screen_nega_ck() ;
	screen_cross() ;
	screen_fade() ;
	screen_keep() ;
	screen_scene() ;
	fade_time_req = 0 ;
}

/* draws the picture kept, going down to half its brightness, where it stays until keep_cnt is cleared */
void screen_keep( void )
{
	Float f ;

	if( screen_req == SCREEN_KEEP ) keep_cnt = KEEP_TIME ;
	if( keep_cnt ) {
		f = keep_cnt * ( 0.5f / KEEP_TIME ) + 0.5f ;
		fade_color_set( f, f, f ) ;
		mtx_front_set2( 0.28f ) ;
		mtx_scale_xy( 0.186787f, 0.186787f ) ;
		obj_put_lit( efc_obj[OBJ_KEPT] ) ;
		if( keep_cnt > 1 ) keep_cnt -- ;
		cam_view_set( 0 ) ;
		fade_color_set( 1.0f, 1.0f, 1.0f ) ;
	}
}

/* the angle of view is 35 of 0x10000, 0.2 degrees; 35 degrees may have been meant, as mtx_front_set2 has 35.5 */
void mtx_front_set( Float dist )
{
	VECTOR from, to ;
	MATRIX m ;
	Float len, rate ;

	MTX_FRONT( dist, 35 ) ;
}

void mtx_front_set2( Float dist )
{
	VECTOR from, to ;
	MATRIX m ;
	Float len, rate ;

	MTX_FRONT( dist, 0x193F ) ;
}

/* draws the frame before over this one, scale times as large */
void screen_blur( Float scale, Float alpha )
{
	Float s ;

	if( screen_req == SCREEN_BLUR || eff_scene == EFF_BLUR || eff_scene == EFF_NEGA_BLUR
		|| eff_scene == EFF_BLUR_OUT ) {
		fade_color_set( 1.0f, 1.0f, 1.0f ) ;
		mtx_front_set2( 0.151f ) ;
		s = scale * 0.1006f ;
		mtx_scale_xy( s, s ) ;
		nlSetScaleFactor( s ) ;
		if( eff_scene == EFF_BLUR_OUT && 0.7f == alpha ) obj_put_lit_a( efc_obj[OBJ_KEPT], blur_alpha ) ;
		else obj_put_lit_a( efc_obj[OBJ_KEPT], alpha ) ;
		cam_view_set( 0 ) ;
	}
}

void screen_nega_ck( void )
{
	if( eff_scene == EFF_NEGA || eff_scene == EFF_NEGA_BLUR || eff_scene == EFF_NEGA_CROSS ) {
		mtx_front_set( 0.131f ) ;
		nlObjPut( efc_obj[OBJ_NEGA] ) ;
		cam_view_set( 0 ) ;
	}
}

void screen_nega( void )
{
	mtx_front_set( 0.129f ) ;
	nlObjPut( efc_obj[OBJ_NEGA] ) ;
	cam_view_set( 0 ) ;
}

/* draws the picture kept over the new ones, growing as it goes out */
void screen_cross( void )
{
	Float scale, alpha ;

	if( ( !eff_scene || eff_scene == EFF_NEGA_CROSS ) && eff_scene2 == EFF_CROSS ) {
		cross_cnt = cross_time ;
		eff_scene2 = 0 ;
	}
	if( screen_req == SCREEN_CROSS ) {
		cross_cnt = cross_time = CROSS_TIME ;
		eff_scene2 = 0 ;
	}
	if( cross_cnt ) {
		mtx_front_set2( 0.13f ) ;
		if( cross_cnt > cross_time ) {
			alpha = 1.0f ;
			scale = 0.0867f ;
		}
		else {
			alpha = 1.0f / cross_time * cross_cnt ;
			scale = 0.005f / cross_time * ( cross_time - cross_cnt ) + 0.0867f ;
		}
		mtx_scale_xy( scale, scale ) ;
		obj_put_lit_a( efc_obj[OBJ_KEPT], alpha ) ;
		cross_cnt -- ;
		cam_view_set( 0 ) ;
	}
}

/****************************************************************/
/*			The vertices of its models							*/
/****************************************************************/
#define VTX( obj )		( ( STG_VTX * )( obj ) )

/* fits a model's v to the part of the texture the picture takes (KEPT_V), where the picture runs from the
   bottom up */
void obj_v_fit( Sint32 *obj )
{
	Sint32 i, num ;

	if( OBJ_OFF( obj ) || OBJ_EMPTY( obj ) ) return ;
	obj += OBJ_HEAD ;
	while( *obj ) {
		if( *obj < 0 ) obj += STRIP_HEAD ;
		else {
			num = obj[1] ;
			if( *obj & RUN_TRI ) num *= 3 ;
			obj += RUN_HEAD ;
			for( i = 0 ; i < num ; i ++ ) {
				if( *obj & VTX_WHOLE ) {
					if( 0.0f > VTX( obj )->v.f ) VTX( obj )->v.f = -( VTX( obj )->v.f * KEPT_V ) ;
					obj += VTX_SIZE ;
				}
				else obj += VTX_REF ;
			}
		}
	}
}

/* obj_v_fit for a model whose picture runs from the top down */
void obj_v_fit2( Sint32 *obj )
{
	Sint32 i, num ;

	if( OBJ_OFF( obj ) || OBJ_EMPTY( obj ) ) return ;
	obj += OBJ_HEAD ;
	while( *obj ) {
		if( *obj < 0 ) obj += STRIP_HEAD ;
		else {
			num = obj[1] ;
			if( *obj & RUN_TRI ) num *= 3 ;
			obj += RUN_HEAD ;
			for( i = 0 ; i < num ; i ++ ) {
				if( *obj & VTX_WHOLE ) {
					VTX( obj )->v.f = VTX( obj )->v.f * KEPT_V - 0.0625f ;
					VTX( obj )->v.flag |= 1 ;
					obj += VTX_SIZE ;
				}
				else obj += VTX_REF ;
			}
		}
	}
}

#define VTX_COPY( func ) \
	v = &vtx[no] ; \
	if( func( obj, v ) ) { \
		obj += VTX_SIZE ; \
		no ++ ; \
	} \
	else obj += VTX_REF

/* a routine's body: walks a model's vertices beside vtx's, and returns how many there are */
#define OBJ_VTX_COPY( func, end ) \
	no = 0 ; \
	obj += OBJ_HEAD ; \
	while( *obj ) { \
		if( *obj < 0 ) obj += STRIP_HEAD ; \
		if( *obj & RUN_STRIP ) { \
			num = obj[1] ; \
			obj += RUN_HEAD ; \
			while( num > 0 ) { \
				VTX_COPY( func ) ; \
				num -- ; \
			} \
		} \
		else { \
			if( !( *obj & RUN_TRI ) ) end ; \
			num = obj[1] ; \
			obj += RUN_HEAD ; \
			while( num > 0 ) { \
				VTX_COPY( func ) ; \
				VTX_COPY( func ) ; \
				VTX_COPY( func ) ; \
				num -- ; \
			} \
		} \
	}

/* a model's whole vertices to vtx; returns how many */
Sint32 obj_vtx_get( Sint32 *obj, STG_VTX *vtx )
{
	Sint32 num, no ;
	STG_VTX *v ;

	OBJ_VTX_COPY( vtx_get, return no ) ;
	return no ;
}

/* copies one vertex to vtx; returns 0 if it is only a reference */
static Sint32 vtx_get( Sint32 *p, STG_VTX *vtx )
{
	STG_FLAG_F d ;

	if( *p & VTX_WHOLE ) {
		d.flag = p[0] ;
		vtx->x.f = d.f ;
		d.flag = p[1] ;
		vtx->y = d.f ;
		d.flag = p[2] ;
		vtx->z = d.f ;
		d.flag = p[3] ;
		vtx->nx = d.f ;
		d.flag = p[4] ;
		vtx->ny = d.f ;
		d.flag = p[5] ;
		vtx->nz = d.f ;
		d.flag = p[6] ;
		vtx->u = d.f ;
		d.flag = p[7] ;
		vtx->v.f = d.f ;
		return 1 ;
	}
	return 0 ;
}

/* puts vtx's vertices back into the model, all but their places in the texture */
void obj_vtx_set( Sint32 *obj, STG_VTX *vtx )
{
	Sint32 num, no ;
	STG_VTX *v ;

	OBJ_VTX_COPY( vtx_set, return ) ;
}

static Sint32 vtx_set( Sint32 *p, STG_VTX *vtx )
{
	STG_FLAG_F d ;

	if( *p & VTX_WHOLE ) {
		d.f = vtx->x.f ;
		p[0] = d.flag | VTX_WHOLE ;
		d.f = vtx->y ;
		p[1] = d.flag ;
		d.f = vtx->z ;
		p[2] = d.flag ;
		d.f = vtx->nx ;
		p[3] = d.flag ;
		d.f = vtx->ny ;
		p[4] = d.flag ;
		d.f = vtx->nz ;
		p[5] = d.flag ;
		return 1 ;
	}
	return 0 ;
}

/****************************************************************/
/*			The colours											*/
/****************************************************************/
void view_color_init( void )
{
	view_color_next = view_color_tbl[VIEW_COLOR_STD] ;
	view_color_cnt = VIEW_COLOR_NOW ;
	view_color_step() ;
}

void view_color_step( void )
{
	if( view_color_cnt == -1 ) view_color_cnt = 0 ;
	if( view_color_cnt ) {
		if( view_color_cnt == VIEW_COLOR_NOW ) {
			view_color = view_color_next ;
			view_color_cnt = 0 ;
		}
		else {
			view_color.r += ( view_color_next.r - view_color.r ) / view_color_cnt ;
			view_color.g += ( view_color_next.g - view_color.g ) / view_color_cnt ;
			view_color.b += ( view_color_next.b - view_color.b ) / view_color_cnt ;
			view_color.high = color_step( view_color.high, view_color_next.high, view_color_cnt ) ;
			view_color.low = color_step( view_color.low, view_color_next.low, view_color_cnt ) ;
			view_color.fog = color_step( view_color.fog, view_color_next.fog, view_color_cnt ) ;
			view_color.back = color_step( view_color.back, view_color_next.back, view_color_cnt ) ;
			view_color_cnt -- ;
			if( !view_color_cnt ) view_color_cnt = -1 ;
		}
	}
}

/* sends the picture's colours to p's in time frames; nothing calls it */
void view_color_to( VIEW_COLOR *p, Sint16 time )
{
	view_color_next = *p ;
	view_color_cnt = time ;
}

/* moves the picture's colours on a frame, and with them the colour clamp and the backdrop: all of one colour at
   a fade's last frame */
void view_color_put( void )
{
	VIEW_COLOR c ;

	if( game_hold == 0 ) view_color_step() ;
	if( 0 ) {		/* the colours' editor, switched off: its texts are in the program, the values are a guess */
		nlPrintf( "--- COL EDIT --- \n" ) ;
		nlPrintf( " FADE  COL\n" ) ;
		nlPrintf( " CLAMP MAX\n" ) ;
		nlPrintf( " CLAMP MIN\n" ) ;
		nlPrintf( "->" ) ;
		nlPrintf( "fr   = %f\n", c.r ) ;
		nlPrintf( "fg   = %f\n", c.g ) ;
		nlPrintf( "fb   = %f\n", c.b ) ;
		nlPrintf( "cmax = %08lX\n", c.high ) ;
		nlPrintf( "cmin = %08lX\n", c.low ) ;
	}
	nlSetGP_ColorClamp( 1 ) ;
	nlSetColorClampValue( view_color.high, view_color.low ) ;
	if( STG_NOW == STG_EDITOR ) nlSetBackColorZ( 0x4000, 0x4000, 0x2000, BACK_Z ) ;
	else if( STG_NOW == STG_MIYAMA ) nlSetBackColorZ( 0, 0, 0, BACK_Z ) ;
	else {
		if( back_stg == STG_DANGER_ZONE && STG_NOW != STG_DANGER_ZONE ) view_color.back = 0 ;
		nlSetBackColorZ( view_color.back, view_color.back, view_color.back, BACK_Z ) ;
	}
	back_stg = STG_NOW ;
	if( fade_cnt == 1 ) {
		if( fade_kind == SCREEN_TO_BLACK ) nlSetBackColorZ( 0, 0, 0, BACK_Z ) ;
		else if( fade_kind == SCREEN_TO_WHITE ) nlSetBackColorZ( 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, BACK_Z ) ;
	}
}

/* the colour from, moved one of n steps towards to */
Uint32 color_step( Uint32 from, Uint32 to, Sint16 n )
{
	COLOR_B a, b ;
	Sint16 d ;

	a.color = from ;
	b.color = to ;
	d = ( Sint16 )( b.c.a - a.c.a ) / n ;
	b.c.a = a.c.a + d ;
	d = ( Sint16 )( b.c.r - a.c.r ) / n ;
	b.c.r = a.c.r + d ;
	d = ( Sint16 )( b.c.g - a.c.g ) / n ;
	b.c.g = a.c.g + d ;
	d = ( Sint16 )( b.c.b - a.c.b ) / n ;
	b.c.b = a.c.b + d ;
	return b.color ;
}

/* the fog takes the view's colour while that moves, else gives it its own; with mono_on both are
   grey. The test for -1 adds nothing to the one before it */
void view_fog_set( void )
{
	COLOR_B c ;
	Uint16 sum, gray ;

	if( !conte_on && game_state != GS_RECORD && ( view_color_cnt != 0 || view_color_cnt == -1 ) ) {
		fog_color = view_color.fog ;
	}
	else view_color.fog = fog_color ;
	if( mono_on ) {
		c.color = fog_color ;
		sum = c.c.r + c.c.g + c.c.b ;
		gray = ( Uint8 )( sum / 3 ) ;
		c.c.r = gray ;
		c.c.g = gray ;
		c.c.b = gray ;
		fog_color = c.color ;
		c.color = view_color.back ;
		sum = c.c.r + c.c.g + c.c.b ;
		gray = ( Uint8 )( sum / 3 ) ;
		c.c.r = gray ;
		c.c.g = gray ;
		c.c.b = gray ;
		view_color.back = c.color ;
		nlSetBackColorZ( view_color.back, view_color.back, view_color.back, BACK_Z ) ;
	}
}

/* the same as screen_clear; conte.c calls this one */
void screen_reset( void )
{
	eff_scene2 = 0 ;
	eff_scene = EFF_NONE ;
	view_color_init() ;
	cross_cnt = 0 ;
	fade_cnt = 0 ;
	keep_cnt = 0 ;
}

void view_color_no( Sint32 no, Sint16 time )
{
	view_color_next = view_color_tbl[no] ;
	view_color_cnt = time ;
}

/****************************************************************/
/*			The storyboards' effects							*/
/****************************************************************/
/* break the picture kept in pieces */
static void shard_init( void )
{
	Sint32 i ;
	SHARD *p ;
	VECTOR *pos ;

	p = shard ;
	pos = shard_pos ;
	for( i = 0 ; i < SHARD_MAX ; pos ++, p ++, i ++ ) {
		p->pos.x = pos->x ;
		p->pos.y = pos->y - nlRandom() * 0.03f ;
		p->pos.z = pos->z ;
		p->speed.x = 0.0f ;
		p->speed.y = -0.003f - nlRandom() * 0.007f ;
		p->speed.z = 0.0f ;
		p->rx = nlRand() % 0x200 ;
		p->rz = nlRand() % 0x200 ;
		p->rot_x = nlRand() % 0x400 ;
		p->rot_z = nlRand() % 0x400 ;
		p->time = nlRand() % 20 + 290 ;
	}
}

static void shard_main( void )
{
	Sint32 i, j ;
	SHARD *p ;
	STG_VTX *src, *dst ;
	VECTOR v ;

	if( game_hold == 0 ) {
		p = shard ;
		for( i = 0 ; i < SHARD_MAX ; i ++ ) {
			if( p->time ) {
				if( p->time < 270 ) {
					p->pos.x += p->speed.x ;
					p->pos.y += p->speed.y ;
					p->pos.z += p->speed.z ;
					p->rx += p->rot_x ;
					p->rz += p->rot_z ;
				}
				if( p->time < 255 ) p->speed.y -= 0.008f ;
				p->time -- ;
			}
			p ++ ;
		}
	}
	p = shard ;
	src = shard_vtx ;
	dst = shard_vtx_now ;
	for( i = 0 ; i < SHARD_MAX ; i ++ ) {
		if( SHARD_TURN ) {
			nlUnitMatrix() ;
			mtx_rot_z( p->rz ) ;
			mtx_rot_x( p->rx ) ;
			for( j = 0 ; j < 3 ; j ++ ) {
				nlCalcPoint( ( VECTOR * )src, &v ) ;
				dst->x.f = v.x + p->pos.x ;
				dst->y = v.y + p->pos.y ;
				dst->z = v.z + p->pos.z ;
				dst->nx = src->nx ;
				dst->ny = src->ny ;
				dst->nz = src->nz ;
				dst ++ ;
				src ++ ;
			}
		}
		else {
			j = 3 ;
			do {
				dst->x.f = 0.0f ;
				dst->y = 0.0f ;
				dst->z = 0.0f ;
				dst->nx = src->nx ;
				dst->ny = src->ny ;
				dst->nz = src->nz ;
				dst ++ ;
				src ++ ;
			} while( -- j ) ;
		}
		p ++ ;
	}
}

/* draws the picture kept, in pieces */
static void shard_draw( void )
{
	if( !game_hold ) shard_main() ;
	obj_vtx_set( shard_obj, shard_vtx_now ) ;
	mtx_front_set2( 0.131f ) ;
	mtx_scale_xy( 0.0876f, 0.0876f ) ;
	nlSetScaleFactor( 1000.0f ) ;
	obj_put_lit( shard_obj ) ;
	cam_view_set( 0 ) ;
}

/* the storyboard scenes with an effect of the whole picture: these two have smoke, SCENE_WARP and SCENE_WARP2
   the picture drawn out and broken */
#define SCENE_SMOKE			27
#define SCENE_SMOKE2		41

/* a frame of the effect of a scene that has one */
void screen_scene( void )
{
	if( conte_on && conte_fight == 0 ) switch( scene_now ) {
		case SCENE_SMOKE :
		case SCENE_SMOKE2 : {
			screen_smoke() ;
			break ;
		}
		case SCENE_WARP : {
			if( conte_time == 239 ) warp_init() ;
			if( !game_hold && conte_time > 267 && conte_time < 310 ) warp_main() ;
			if( conte_time == 328 ) shard_init() ;
			if( conte_time >= 328 ) shard_draw() ;
			break ;
		}
		case SCENE_WARP2 : {
			if( conte_time == 175 ) warp_init() ;
			if( !game_hold && conte_time > 200 && conte_time < 240 ) warp_main() ;
			if( conte_time == 264 ) shard_init() ;
			if( conte_time >= 264 ) shard_draw() ;
			break ;
		}
	}
}

#define TSP_FLIP		0x60000		/* a texture is mirrored where it repeats */

void obj_flip_off( Sint32 *obj )
{
	STG_STRIP *s ;
	Sint32 n ;

	if( OBJ_OFF( obj ) || OBJ_EMPTY( obj ) ) return ;
	obj += OBJ_HEAD ;
	do {
		s = ( STG_STRIP * )obj ;
		obj += STRIP_HEAD ;
		s->tsp &= ~TSP_FLIP ;
		OBJ_STRIP_SKIP( obj, s ) ;
		n = *obj ;
	} while( n ) ;
}

/* one of the two colours set by hand, by the second player while the game is held: a button picks the
   part (none, its alpha), the lever moves it. Nothing calls it */
void hand_color_edit( Sint32 no )
{
	COLOR_B c, d ;
	Sint32 *p ;

	if( no == 0 ) p = &hand_color.color[0] ;
	else p = &hand_color.color[1] ;
	c.color = *p ;
	if( game_hold ) {
		if( key[1].on & KEY_B1 ) {
			if( key[1].on & KEY_UP ) if( c.c.r < 255 ) c.c.r ++ ;
			if( key[1].on & KEY_DOWN ) if( c.c.r > 0 ) c.c.r -- ;
		}
		if( key[1].on & KEY_B2 ) {
			if( key[1].on & KEY_UP ) if( c.c.g < 255 ) c.c.g ++ ;
			if( key[1].on & KEY_DOWN ) if( c.c.g > 0 ) c.c.g -- ;
		}
		if( key[1].on & KEY_B3 ) {
			if( key[1].on & KEY_UP ) if( c.c.b < 255 ) c.c.b ++ ;
			if( key[1].on & KEY_DOWN ) if( c.c.b > 0 ) c.c.b -- ;
		}
		if( !( key[1].on & KEY_B1 ) && !( key[1].on & KEY_B2 ) && !( key[1].on & KEY_B3 ) ) {
			if( key[1].on & KEY_UP ) if( c.c.a < 255 ) c.c.a ++ ;
			if( key[1].on & KEY_DOWN ) if( c.c.a > 0 ) c.c.a -- ;
		}
	}
	d.c.a = c.c.a ;
	d.c.r = c.c.r ;
	d.c.g = c.c.g ;
	d.c.b = c.c.b ;
	*p = d.color ;
}

/* the light's colour set by hand, with B3 held: red by the lever's up and down, green by its sides, blue down
   by B1 and up by B2. Nothing calls it */
void hand_rgb_edit( void )
{
	if( game_hold == 0 ) return ;
	if( key[1].on & KEY_B3 ) {
		if( key[1].on & KEY_UP ) {
			hand_color.rgb.r += 0.01f ;
			if( hand_color.rgb.r > 1.0f ) hand_color.rgb.r = 1.0f ;
		}
		if( key[1].on & KEY_DOWN ) {
			hand_color.rgb.r -= 0.01f ;
			if( hand_color.rgb.r < 0.0f ) hand_color.rgb.r = 0.0f ;
		}
		if( key[1].on & KEY_RIGHT ) {
			hand_color.rgb.g += 0.01f ;
			if( hand_color.rgb.g > 1.0f ) hand_color.rgb.g = 1.0f ;
		}
		if( key[1].on & KEY_LEFT ) {
			hand_color.rgb.g -= 0.01f ;
			if( hand_color.rgb.g < 0.0f ) hand_color.rgb.g = 0.0f ;
		}
		if( key[1].on & KEY_B1 ) {
			hand_color.rgb.b -= 0.01f ;
			if( hand_color.rgb.b < 0.0f ) hand_color.rgb.b = 0.0f ;
		}
		if( key[1].on & KEY_B2 ) {
			hand_color.rgb.b += 0.01f ;
			if( hand_color.rgb.b > 1.0f ) hand_color.rgb.b = 1.0f ;
		}
	}
}

/* puts OBJ_WARP's texture back as it was at first */
void warp_init( void )
{
	UV *uv ;
	Sint32 *obj ;
	Sint32 num ;
	STG_FLAG_F d ;

	uv = warp_uv ;
	obj = efc_obj[OBJ_WARP] ;
	obj += OBJ_HEAD ;
	while( *obj ) {
		if( *obj < 0 ) obj += STRIP_HEAD ;
		if( !( *obj & RUN_STRIP ) ) return ;
		num = obj[1] ;
		obj += RUN_HEAD ;
		while( num > 0 ) {
			if( *obj & VTX_WHOLE ) {
				d.f = uv->u.f ;
				obj[VTX_U] = d.flag ;
				d.f = uv->v.f ;
				obj[VTX_V] = d.flag | 1 ;
				uv ++ ;
				obj += VTX_SIZE ;
			}
			else obj += VTX_REF ;
			num -- ;
		}
	}
}

/* draws OBJ_WARP's texture out sideways, more each frame */
void warp_main( void )
{
	Uint32 *p, pcw ;
	STG_FLAG_F *q ;
	Sint32 n ;

	p = ( Uint32 * )( efc_obj[OBJ_WARP] + OBJ_HEAD ) ;
	while( ( pcw = *p ) ) {
		if( ( Sint32 )pcw < 0 ) p += STRIP_HEAD ;
		else {
			n = p[1] ;
			p += RUN_HEAD ;
			for( ; n ; n -- ) {
				if( *p & VTX_WHOLE ) {
					q = VTX_WORD( p, VTX_U ) ;
					q->f *= 0.94f ;
					q ++ ;
					q->flag |= 1 ;
					p += VTX_SIZE ;
				}
				else p += VTX_REF ;
			}
		}
	}
}

/****************************************************************/
/*			Fades												*/
/****************************************************************/
#define FADE_START( k ) \
	fade_kind = ( k ) ; \
	if( fade_time_req == 0 ) fade_time = FADE_TIME ; \
	else fade_time = fade_time_req ; \
	fade_cnt = fade_time

/* a fade to black or white stays on at its last frame, until fade_cnt is cleared or another starts */
void screen_fade( void )
{
	Float alpha ;
	Uint32 cnt, time ;

	nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
	switch( screen_req ) {
		case SCREEN_FROM_BLACK : {
			FADE_START( SCREEN_FROM_BLACK ) ;
			break ;
		}
		case SCREEN_FROM_WHITE : {
			FADE_START( SCREEN_FROM_WHITE ) ;
			break ;
		}
		case SCREEN_TO_BLACK : {
			FADE_START( SCREEN_TO_BLACK ) ;
			break ;
		}
		case SCREEN_TO_WHITE : {
			FADE_START( SCREEN_TO_WHITE ) ;
			break ;
		}
	}
	if( fade_cnt ) {
		switch( fade_kind ) {
			case SCREEN_FROM_BLACK :
				fade_color_set( 0.0f, 0.0f, 0.0f ) ;
				alpha = ( Float )fade_cnt / fade_time ;
				break ;
			case SCREEN_FROM_WHITE :
				fade_color_set( 1.0f, 1.0f, 1.0f ) ;
				alpha = ( Float )fade_cnt / fade_time ;
				break ;
			case SCREEN_TO_BLACK :
				fade_color_set( 0.0f, 0.0f, 0.0f ) ;
				cnt = fade_cnt * fade_cnt * fade_cnt ;
				time = fade_time * fade_time * fade_time ;
				alpha = 1.0f - ( Float )cnt / time ;
				break ;
			case SCREEN_TO_WHITE :
				fade_color_set( 1.0f, 1.0f, 1.0f ) ;
				cnt = fade_cnt * fade_cnt * fade_cnt ;
				time = fade_time * fade_time * fade_time ;
				alpha = 1.0f - ( Float )cnt / time ;
				break ;
		}
		mtx_front_set2( 0.129f ) ;
		mtx_scale_xy( 1.1f, 1.1f ) ;
		obj_put_lit_a( efc_obj[OBJ_FADE], alpha ) ;
		cam_view_set( 0 ) ;
		if( fade_kind == SCREEN_FROM_BLACK || fade_kind == SCREEN_FROM_WHITE ) fade_cnt -- ;
		else if( fade_cnt > 1 ) fade_cnt -- ;
	}
	fade_color_set( 1.0f, 1.0f, 1.0f ) ;
}

/* gives the stages' beam of light its shape */
void beam_init( void )
{
	Sint32 *obj ;
	BEAM_VTX *v ;
	Sint32 num ;

	v = beam_vtx ;
	obj = efc_obj[OBJ_BEAM] ;
	obj += OBJ_HEAD ;
	while( *obj ) {
		if( *obj < 0 ) obj += STRIP_HEAD ;
		if( !( *obj & RUN_STRIP ) ) return ;
		num = obj[1] ;
		obj += RUN_HEAD ;
		while( num > 0 ) {
			if( *obj & VTX_WHOLE ) {
				obj[0] = v->x.flag ;
				obj[1] = v->y.flag ;
				obj[2] = v->z.flag ;
				obj[3] = v->normal ;
				obj += VTX_SIZE ;
				v ++ ;
			}
			else obj += VTX_REF ;
			num -- ;
		}
	}
}

void screen_clear( void )
{
	view_color_init() ;
	cross_cnt = 0 ;
	fade_cnt = 0 ;
	keep_cnt = 0 ;
	eff_scene2 = 0 ;
	eff_scene = EFF_NONE ;
}

/* screen_clear, but the picture kept stays */
void screen_clear2( void )
{
	view_color_init() ;
	fade_cnt = 0 ;
	eff_scene2 = 0 ;
	eff_scene = EFF_NONE ;
}

/* two puffs of the scenes' smoke, side by side: growing fast, then slowly as they go out */
void screen_smoke( void )
{
	Sint32 time ;
	Float scale, alpha, x, y ;

	if( conte_time > SMOKE_START && conte_time < SMOKE_START + SMOKE_TIME ) {
		fade_color_set( 1.0f, 1.0f, 1.0f ) ;
		nlObjPutSetTrnslMode( BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA ) ;
		time = conte_time - SMOKE_START ;
		x = time * ( 0.7f / SMOKE_TIME ) - 0.4f ;
		y = time * ( 0.02f / SMOKE_TIME ) - 0.4f ;
		if( time < 10 ) {
			alpha = 0.99f ;
			scale = time * 0.02f + 0.2f ;
		}
		else {
			alpha = -( time * ( 0.99f / 45.0f ) ) + 0.99f ;
			scale = time * 0.01f + 0.38f ;
		}
		mtx_front_set2( 0.25f ) ;
		nlTranslate( x, y, 0.0f ) ;
		mtx_scale_xy( scale, scale ) ;
		obj_put_lit_a( efc_obj[smoke_no[time]], alpha ) ;
		x = time * ( 0.8f / SMOKE_TIME ) - 0.2f ;
		y = time * ( 0.01f / SMOKE_TIME ) - 0.2f ;
		if( time < 10 ) {
			alpha = 0.99f ;
			scale = time * 0.02f + 0.2f ;
		}
		else {
			alpha = -( time * ( 0.99f / 45.0f ) ) + 0.99f ;
			scale = time * 0.01f + 0.38f ;
		}
		mtx_front_set2( 0.25f ) ;
		nlTranslate( x, y, 0.0f ) ;
		mtx_scale_xy( scale, scale ) ;
		obj_put_lit_a( efc_obj[smoke_no[time]], alpha ) ;
		cam_view_set( 0 ) ;
	}
}
