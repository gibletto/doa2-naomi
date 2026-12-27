/* The palettes and the places in the textures of the pictures over a fight. */

#include "types.h"
#include "hud.h"

/* a place in a texture of n by n, in its pixels */
#define PLACE( n, u, v, w, h )	{ ( u ) / n##.0f, ( v ) / n##.0f, ( w ) / n##.0f, ( h ) / n##.0f }

/* the text's: a letter's edge in front, then its shades */
Uint16 pal_text_white[16] = {
	0xFFFF, 0xDFFF, 0xBFFF, 0x9FFF, 0x6FFF, 0x4FFF, 0x2FFF, 0x0FFF,
	0xFDDD, 0xFBBB, 0xF999, 0xF666, 0xF444, 0xF222, 0xF000, 0x0000
} ;
Uint16 pal_text_red[16] = {
	0xFF26, 0xDF47, 0xBF69, 0x9F8A, 0x6FAB, 0x4FBC, 0x2FDE, 0x0FFF,
	0xFD24, 0xFB23, 0xF922, 0xF611, 0xF410, 0xF200, 0xF000, 0x0000
} ;
Uint16 pal_text_green[16] = {
	0xF3F1, 0xD5F3, 0xB6F5, 0x98F7, 0x6AF9, 0x4CFB, 0x2EFD, 0x0FFF,
	0xF3D1, 0xF3B1, 0xF291, 0xF160, 0xF140, 0xF020, 0xF000, 0x0000
} ;
Uint16 pal_text_blue[16] = {
	0xF1CF, 0xD2CF, 0xB4DF, 0x96DF, 0x68EF, 0x4AEF, 0x2DFF, 0x0FFF,
	0xF1AD, 0xF18B, 0xF169, 0xF046, 0xF024, 0xF012, 0xF000, 0x0000
} ;
/* from full to black */
Uint16 pal_ramp_white[16] = {
	0xFFFF, 0xFEEE, 0xFDDD, 0xFCCC, 0xFBBB, 0xFAAA, 0xF999, 0xF888,
	0xF777, 0xF666, 0xF555, 0xF444, 0xF333, 0xF222, 0xF111, 0xF000
} ;
Uint16 pal_ramp_red[16] = {
	0xFFFF, 0xFFCC, 0xFF99, 0xFF77, 0xFF44, 0xFF00, 0xFE00, 0xFD00,
	0xFC00, 0xFB00, 0xFA00, 0xF800, 0xF600, 0xF400, 0xF200, 0xF000
} ;
Uint16 pal_ramp_green[16] = {
	0xFFFF, 0xFAFA, 0xF4F4, 0xF0F0, 0xF0E0, 0xF0C0, 0xF0B0, 0xF0A0,
	0xF080, 0xF070, 0xF060, 0xF050, 0xF030, 0xF020, 0xF010, 0xF000
} ;
Uint16 pal_ramp_blue[16] = {
	0xFFFF, 0xFCDF, 0xF9BF, 0xF69F, 0xF47F, 0xF26F, 0xF14F, 0xF03F,
	0xF02E, 0xF01A, 0xF017, 0xF005, 0xF003, 0xF001, 0xF000, 0x0000
} ;
/* white, in three orders of how much shows */
Uint16 pal_glint[16] = {
	0x0FFF, 0x4FFF, 0x7FFF, 0xEFFF, 0xFFFF, 0x5FFF, 0x1FFF, 0x3FFF,
	0x8FFF, 0xBFFF, 0x2FFF, 0xAFFF, 0x6FFF, 0xDFFF, 0x9FFF, 0xCFFF
} ;
Uint16 pal_glint2[16] = {
	0x0FFF, 0x5FFF, 0x1FFF, 0x3FFF, 0x2FFF, 0x4FFF, 0xFFFF, 0xBFFF,
	0x6FFF, 0xEFFF, 0x9FFF, 0x8FFF, 0x7FFF, 0xAFFF, 0xDFFF, 0xCFFF
} ;
Uint16 pal_glint3[16] = {
	0x0FFF, 0x4FFF, 0xAFFF, 0xDFFF, 0xFFFF, 0xCFFF, 0x5FFF, 0x7FFF,
	0x9FFF, 0x1FFF, 0x2FFF, 0x6FFF, 0x3FFF, 0xEFFF, 0xBFFF, 0x8FFF
} ;
/* one colour, showing less and less */
Uint16 pal_fade_black[16] = {
	0xF000, 0xE000, 0xD000, 0xC000, 0xB000, 0xA000, 0x9000, 0x8000,
	0x7000, 0x6000, 0x5000, 0x4000, 0x3000, 0x2000, 0x1000, 0x0000
} ;
Uint16 pal_fade_blue[16] = {
	0xF09F, 0xE09F, 0xD09F, 0xC09F, 0xB09F, 0xA09F, 0x909F, 0x809F,
	0x709F, 0x609F, 0x509F, 0x409F, 0x309F, 0x209F, 0x109F, 0x009F
} ;
Uint16 pal_fade_orange[16] = {
	0xFF90, 0xEF90, 0xDF90, 0xCF90, 0xBF90, 0xAF90, 0x9F90, 0x8F90,
	0x7F90, 0x6F90, 0x5F90, 0x4F90, 0x3F90, 0x2F90, 0x1F90, 0x0F90
} ;
Uint16 pal_fade_red[16] = {
	0xFF00, 0xEF00, 0xDF00, 0xCF00, 0xBF00, 0xAF00, 0x9F00, 0x8F00,
	0x7F00, 0x6F00, 0x5F00, 0x4F00, 0x3F00, 0x2F00, 0x1F00, 0x0F00
} ;
Uint16 pal_fade_white[16] = {
	0xFFFF, 0xEFFF, 0xDFFF, 0xCFFF, 0xBFFF, 0xAFFF, 0x9FFF, 0x8FFF,
	0x7FFF, 0x6FFF, 0x5FFF, 0x4FFF, 0x3FFF, 0x2FFF, 0x1FFF, 0x0FFF
} ;
Uint16 pal_fade_yellow[16] = {
	0xFFD0, 0xEFD0, 0xDFD0, 0xCFD0, 0xBFD0, 0xAFD0, 0x9FD0, 0x8FD0,
	0x7FD0, 0x6FD0, 0x5FD0, 0x4FD0, 0x3FD0, 0x2FD0, 0x1FD0, 0x0FD0
} ;
Uint16 pal_fade_green[16] = {
	0xF0F0, 0xE0F0, 0xD0F0, 0xC0F0, 0xB0F0, 0xA0F0, 0x90F0, 0x80F0,
	0x70F0, 0x60F0, 0x50F0, 0x40F0, 0x30F0, 0x20F0, 0x10F0, 0x00F0
} ;
/* the figures': greys, then white's edges */
Uint16 pal_figure[16] = {
	0xF000, 0xFFFF, 0xF222, 0xF666, 0xFBBB, 0xFDDD, 0xF444, 0x0FFF,
	0xDFFF, 0x9FFF, 0x4FFF, 0x2FFF, 0xBFFF, 0x0000, 0x0000, 0x0000
} ;
Uint16 pal_fade_white2[16] = {
	0xFFFF, 0xEFFF, 0xDFFF, 0xCFFF, 0xBFFF, 0xAFFF, 0x9FFF, 0x8FFF,
	0x7FFF, 0x6FFF, 0x5FFF, 0x4FFF, 0x3FFF, 0x2FFF, 0x1FFF, 0x0FFF
} ;
Uint16 pal_fade_white3[16] = {
	0xFFFF, 0xEFFF, 0xDFFF, 0xCFFF, 0xBFFF, 0xAFFF, 0x9FFF, 0x8FFF,
	0x7FFF, 0x6FFF, 0x5FFF, 0x4FFF, 0x3FFF, 0x2FFF, 0x1FFF, 0x0FFF
} ;

/* the words over a fight, by AUV_, named as their pictures read; the first ten are figures */
SPR_UV announce_uv[] = {
	PLACE( 256, 0, 0, 25, 12 ),
	PLACE( 256, 25, 0, 25, 12 ),
	PLACE( 256, 50, 0, 25, 12 ),
	PLACE( 256, 75, 0, 25, 12 ),
	PLACE( 256, 100, 0, 25, 12 ),
	PLACE( 256, 125, 0, 25, 12 ),
	PLACE( 256, 150, 0, 25, 12 ),
	PLACE( 256, 175, 0, 25, 12 ),
	PLACE( 256, 200, 0, 25, 12 ),
	PLACE( 256, 225, 0, 25, 12 ),
	PLACE( 1024, 0, 49, 806, 49 ),	/* AUV_CONTINUE */
	PLACE( 1024, 0, 98, 772, 49 ),	/* AUV_GAME_OVER */
	PLACE( 1024, 0, 147, 786, 49 ),	/* AUV_GET_READY */
	PLACE( 1024, 0, 195, 536, 49 ),	/* AUV_TIME_UP */
	PLACE( 1024, 0, 245, 514, 49 ),	/* AUV_WINNER */
	PLACE( 1024, 0, 294, 696, 49 ),	/* AUV_YOU_LOSE */
	PLACE( 1024, 0, 343, 374, 49 ),	/* AUV_DRAW */
	PLACE( 1024, 0, 391, 854, 49 ),	/* AUV_DOUBLE_KO */
	PLACE( 1024, 0, 441, 710, 49 ),	/* AUV_FINAL_SET */
	PLACE( 1024, 0, 490, 250, 49 ),	/* AUV_1ST */
	PLACE( 1024, 250, 490, 250, 49 ),
	PLACE( 1024, 500, 490, 250, 49 ),
	PLACE( 1024, 750, 490, 250, 49 ),
	PLACE( 1024, 0, 540, 250, 49 ),
	PLACE( 1024, 250, 540, 250, 49 ),
	PLACE( 1024, 500, 540, 250, 49 ),
	PLACE( 1024, 750, 540, 250, 49 ),
	PLACE( 1024, 0, 588, 250, 49 ),
	PLACE( 1024, 250, 588, 292, 49 ),	/* AUV_SET */
	PLACE( 1024, 0, 637, 492, 49 ),	/* AUV_FIGHT */
	PLACE( 1024, 0, 686, 748, 49 ),	/* AUV_SEMI_FINAL */
	PLACE( 1024, 0, 735, 878, 49 )	/* AUV_FINAL_MATCH */
} ;

/* and those of other textures, by AUV2_ */
SPR_UV announce_uv2[] = {
	PLACE( 512, 0, 0, 197, 80 ),	/* AUV2_GREAT */
	PLACE( 512, 0, 81, 243, 59 ),	/* AUV2_GREATEST */
	PLACE( 512, 0, 139, 265, 49 ),	/* AUV2_SUDDEN_DEATH */
	PLACE( 512, 0, 188, 263, 41 ),	/* AUV2_CHALLENGER */
	PLACE( 512, 0, 229, 273, 41 ),	/* AUV2_CONGRATULATIONS */
	PLACE( 512, 0, 270, 199, 150 ),	/* AUV2_KO */
	PLACE( 1024, 0, 842, 279, 98 ),	/* AUV2_REPLAY */
	PLACE( 256, 0, 0, 185, 196 )	/* AUV2_PICTURE */
} ;

/* the messages' figures, 2 to 30, and words, by MUV_ */
SPR_UV msg_uv[] = {
	PLACE( 256, 0, 0, 19, 36 ),
	PLACE( 256, 19, 0, 19, 36 ),
	PLACE( 256, 38, 0, 19, 36 ),
	PLACE( 256, 57, 0, 19, 36 ),
	PLACE( 256, 76, 0, 19, 36 ),
	PLACE( 256, 95, 0, 19, 36 ),
	PLACE( 256, 114, 0, 19, 36 ),
	PLACE( 256, 133, 0, 19, 36 ),
	PLACE( 256, 0, 36, 25, 36 ),
	PLACE( 256, 25, 36, 25, 36 ),
	PLACE( 256, 50, 36, 25, 36 ),
	PLACE( 256, 75, 36, 25, 36 ),
	PLACE( 256, 100, 36, 25, 36 ),
	PLACE( 256, 125, 36, 25, 36 ),
	PLACE( 256, 150, 36, 25, 36 ),
	PLACE( 256, 175, 36, 25, 36 ),
	PLACE( 256, 200, 36, 25, 36 ),
	PLACE( 256, 225, 36, 25, 36 ),
	PLACE( 256, 0, 72, 30, 36 ),
	PLACE( 256, 30, 72, 30, 36 ),
	PLACE( 256, 60, 72, 30, 36 ),
	PLACE( 256, 90, 72, 30, 36 ),
	PLACE( 256, 120, 72, 30, 36 ),
	PLACE( 256, 150, 72, 30, 36 ),
	PLACE( 256, 180, 72, 30, 36 ),
	PLACE( 256, 210, 72, 30, 36 ),
	PLACE( 256, 0, 108, 30, 36 ),
	PLACE( 256, 30, 108, 30, 36 ),
	PLACE( 256, 60, 108, 30, 36 ),
	PLACE( 512, 0, 288, 153, 58 ),	/* MUV_HIT_COMBO */
	PLACE( 512, 82, 346, 127, 58 ),	/* MUV_COUNTER */
	PLACE( 512, 0, 404, 83, 58 ),	/* MUV_BLOW */
	PLACE( 512, 83, 404, 98, 58 ),	/* MUV_THROW */
	PLACE( 512, 181, 404, 80, 58 ),	/* MUV_HOLD */
	PLACE( 512, 181, 404, 80, 58 ),	/* MUV_HOLD2 */
	PLACE( 512, 181, 404, 80, 58 ),	/* MUV_HOLD3 */
	PLACE( 512, 153, 288, 121, 58 ),	/* MUV_CRITICAL */
	PLACE( 256, 137, 144, 48, 29 ),	/* MUV_CLOSE */
	PLACE( 512, 370, 288, 97, 58 ),	/* MUV_COMBO */
	PLACE( 256, 0, 173, 30, 29 ),	/* MUV_HIT */
	PLACE( 512, 209, 346, 37, 58 ),	/* MUV_HI */
	PLACE( 512, 249, 346, 69, 58 )	/* MUV_HIGH */
} ;

/* what is said of credits, by CUV_ */
SPR_UV credit_uv[] = {
	PLACE( 256, 0, 0, 112, 18 ),	/* CUV_CREDIT */
	PLACE( 256, 0, 18, 127, 18 ),	/* CUV_FREE_PLAY */
	PLACE( 256, 0, 36, 167, 18 ),	/* CUV_INSERT_COIN */
	PLACE( 256, 0, 54, 148, 18 ),	/* CUV_MORE_COIN */
	PLACE( 256, 0, 72, 155, 18 ),	/* CUV_START */
	PLACE( 256, 0, 90, 189, 18 ),	/* CUV_START_1P */
	PLACE( 256, 0, 108, 189, 18 ),	/* CUV_START_2P */
	PLACE( 256, 0, 126, 108, 18 ),	/* CUV_COME_ON */
	PLACE( 256, 0, 144, 133, 18 ),	/* CUV_CONTINUE */
	PLACE( 256, 0, 162, 150, 18 ),	/* CUV_WAIT */
	PLACE( 256, 0, 180, 18, 18 ),	/* CUV_NUM */
	PLACE( 256, 18, 180, 18, 18 ),
	PLACE( 256, 36, 180, 18, 18 ),
	PLACE( 256, 54, 180, 18, 18 ),
	PLACE( 256, 72, 180, 18, 18 ),
	PLACE( 256, 90, 180, 18, 18 ),
	PLACE( 256, 108, 180, 18, 18 ),
	PLACE( 256, 126, 180, 18, 18 ),
	PLACE( 256, 144, 180, 18, 18 ),
	PLACE( 256, 162, 180, 18, 18 ),
	PLACE( 256, 180, 180, 14, 18 )	/* CUV_SLASH */
} ;

/* the score's, the combo's and the points', by SUV_ */
SPR_UV score_uv[] = {
	PLACE( 256, 23, 16, 210, 216 ),	/* SUV_CHANCE */
	PLACE( 256, 0, 0, 216, 168 ),
	PLACE( 256, 0, 0, 21, 168 ),	/* SUV_DIGIT */
	PLACE( 256, 21, 0, 21, 168 ),
	PLACE( 256, 42, 0, 21, 168 ),
	PLACE( 256, 63, 0, 21, 168 ),
	PLACE( 256, 84, 0, 21, 168 ),
	PLACE( 256, 105, 0, 21, 168 ),
	PLACE( 256, 126, 0, 21, 168 ),
	PLACE( 256, 147, 0, 21, 168 ),
	PLACE( 256, 168, 0, 21, 168 ),
	PLACE( 256, 189, 0, 21, 168 ),
	PLACE( 256, 210, 0, 21, 168 ),	/* SUV_SIDE */
	PLACE( 256, 0, 0, 56, 52 ),
	PLACE( 256, 56, 0, 98, 52 ),
	PLACE( 256, 154, 0, 72, 52 ),	/* SUV_LIFE_NONE */
	PLACE( 256, 0, 52, 96, 52 ),
	PLACE( 256, 116, 52, 68, 52 ),	/* SUV_LIFE */
	PLACE( 256, 184, 52, 26, 52 ),
	PLACE( 256, 0, 104, 26, 52 ),	/* SUV_POINT_DIGIT */
	PLACE( 256, 26, 104, 26, 52 ),
	PLACE( 256, 52, 104, 26, 52 ),
	PLACE( 256, 78, 104, 26, 52 ),
	PLACE( 256, 104, 104, 26, 52 ),
	PLACE( 256, 130, 104, 26, 52 ),
	PLACE( 256, 156, 104, 26, 52 ),
	PLACE( 256, 182, 104, 26, 52 ),
	PLACE( 256, 208, 104, 26, 52 ),
	PLACE( 256, 0, 156, 26, 52 ),
	PLACE( 256, 26, 156, 26, 52 ),	/* SUV_POINT_SIGN */
	PLACE( 256, 52, 156, 26, 52 ),	/* SUV_LIFE_DIGIT */
	PLACE( 256, 78, 156, 26, 52 ),
	PLACE( 256, 104, 156, 26, 52 ),
	PLACE( 256, 130, 156, 26, 52 ),
	PLACE( 256, 156, 156, 26, 52 ),
	PLACE( 256, 182, 156, 26, 52 ),
	PLACE( 256, 208, 156, 26, 52 ),
	PLACE( 256, 0, 208, 26, 48 ),
	PLACE( 256, 26, 208, 26, 48 ),
	PLACE( 256, 52, 208, 26, 48 ),
	PLACE( 256, 78, 208, 26, 48 )	/* SUV_LIFE_SIGN */
} ;
