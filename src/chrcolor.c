/* The fighters' colours: what each costume changes in its models' materials once they are loaded. */
#include "types.h"
#include "chr_id.h"
#include "pldraw.h"
#include "screen.h"

#define COLOR_NUM	7		/* a strip's: its ambient light, its colour, and the colour added to it */

static Float tina0_color[3][COLOR_NUM] = {
	{ 0.7f, 1.0f, 0.9f, 0.75f, 0.22f, 0.22f, 0.22f },
	{ 0.54f, 1.0f, 1.0f, 1.0f, 0.6f, 0.7f, 0.75f },
	{ 0.4f, 1.0f, 1.0f, 1.0f, 0.418f, 0.395f, 0.435f },
};

static Float tina1_color[7][COLOR_NUM] = {
	{ 0.7f, 1.0f, 0.9f, 0.75f, 0.22f, 0.22f, 0.22f },
	{ 0.25f, 1.0f, 1.0f, 1.0f, 0.5f, 0.2f, 0.0f },
	{ 0.5f, 1.0f, 1.0f, 1.0f, 0.1f, 0.1f, 0.0f },
	{ 0.4f, 1.0f, 1.0f, 1.0f, 0.418f, 0.395f, 0.435f },
	{ 0.5f, 1.0f, 1.0f, 0.85f, 0.2f, 0.2f, 0.3f },
	{ 0.0f, 0.7f, 0.5f, 1.0f, 0.6f, 0.5f, 0.0f },
	{ 0.45f, 1.0f, 1.0f, 1.0f, 0.1f, 0.1f, 0.0f },		/* not used */
};

static Float tina2_color[4][COLOR_NUM] = {
	{ 0.55f, 1.0f, 1.0f, 1.0f, 0.586f, 0.596f, 0.565f },
	{ 0.7f, 1.0f, 0.9f, 0.75f, 0.22f, 0.22f, 0.22f },
	{ 0.4f, 1.0f, 1.0f, 1.0f, 0.418f, 0.395f, 0.435f },
	{ 0.75f, 1.0f, 1.0f, 1.0f, 0.23f, 0.258f, 0.224f },
};

static Float leifang2_color[4][COLOR_NUM] = {
	{ 0.45f, 0.97f, 1.0f, 0.91f, 0.13f, 0.14f, 0.0f },
	{ 0.7f, 1.0f, 0.98f, 0.9f, 0.15f, 0.13f, 0.11f },
	{ 0.7f, 1.0f, 0.92f, 0.89f, 0.4f, 0.2f, 0.2f },
	{ 0.85f, 1.0f, 0.65f, 0.0f, 0.23f, 0.1f, 0.0f },
};

static Float leifang0_color[6][COLOR_NUM] = {		/* and costume 1 */
	{ 0.7f, 1.0f, 0.98f, 0.9f, 0.15f, 0.13f, 0.11f },
	{ 0.204f, 1.0f, 1.0f, 1.0f, 0.5f, 0.41f, 0.28f },
	{ 0.85f, 1.0f, 0.65f, 0.0f, 0.23f, 0.1f, 0.0f },
	{ 0.9f, 1.0f, 1.0f, 1.0f, 0.3f, 0.3f, 0.3f },
	{ 0.75f, 1.0f, 1.0f, 1.0f, 0.3f, 0.35f, 0.7f },
	{ 0.75f, 1.0f, 1.0f, 1.0f, 0.25f, 0.55f, 0.55f },
};

static Float leifang3_color[3][COLOR_NUM] = {
	{ 0.8f, 1.0f, 1.0f, 1.0f, 0.25f, 0.25f, 0.2f },
	{ 0.7f, 1.0f, 0.98f, 0.9f, 0.15f, 0.13f, 0.11f },
	{ 0.85f, 1.0f, 0.65f, 0.0f, 0.23f, 0.1f, 0.0f },
};

static Float ayane0_color[3][COLOR_NUM] = {
	{ 0.4f, 1.0f, 1.0f, 1.0f, 0.293f, 0.327f, 0.559f },
	{ 0.7f, 1.0f, 0.92f, 0.84f, 0.15f, 0.15f, 0.15f },
	{ 0.75f, 1.0f, 1.0f, 1.0f, 0.5f, 0.5f, 0.5f },
};

static Float ayane1_color[2][COLOR_NUM] = {
	{ 0.7f, 1.0f, 0.9f, 0.8f, 0.15f, 0.15f, 0.15f },
	{ 0.75f, 1.0f, 1.0f, 1.0f, 0.5f, 0.5f, 0.5f },
};

static Float ayane2_color[4][COLOR_NUM] = {
	{ 0.75f, 1.0f, 1.0f, 1.0f, 0.1f, 0.2f, 0.2f },
	{ 0.7f, 1.0f, 0.92f, 0.84f, 0.15f, 0.15f, 0.15f },
	{ 0.7f, 1.0f, 1.0f, 1.0f, 0.4f, 0.3f, 0.2f },
	{ 0.75f, 1.0f, 1.0f, 1.0f, 0.5f, 0.5f, 0.5f },
};

static Float helena0_color[5][COLOR_NUM] = {
	{ 0.35f, 1.0f, 1.0f, 1.0f, 0.57f, 0.21f, 0.35f },
	{ 0.7f, 1.0f, 1.0f, 1.0f, 0.2f, 0.15f, 0.1f },
	{ 0.6f, 1.0f, 1.0f, 1.0f, 0.11f, 0.2f, 0.25f },
	{ 0.6f, 1.0f, 1.0f, 1.0f, 0.3f, 0.2f, 0.2f },
	{ 0.75f, 1.0f, 1.0f, 1.0f, 0.31f, 0.15f, 0.05f },
};

static Float helena1_color[3][COLOR_NUM] = {
	{ 0.69f, 1.0f, 0.6f, 0.44f, 0.6f, 0.45f, 0.48f },
	{ 0.7f, 1.0f, 1.0f, 1.0f, 0.2f, 0.25f, 0.5f },
	{ 0.7f, 1.0f, 1.0f, 1.0f, 0.2f, 0.15f, 0.1f },
};

static Float bass0_color[6][COLOR_NUM] = {
	{ 0.85f, 0.9f, 0.8f, 0.7f, 0.55f, 0.35f, 0.25f },
	{ 0.45f, 1.0f, 1.0f, 1.0f, 0.1f, 0.08f, 0.05f },
	{ 0.75f, 1.0f, 0.95f, 0.85f, 0.5f, 0.5f, 0.5f },
	{ 0.5f, 1.0f, 1.0f, 1.0f, 0.35f, 0.28f, 0.25f },
	{ 0.49f, 1.0f, 1.0f, 1.0f, 0.7f, 0.5f, 0.2f },
	{ 0.5f, 1.0f, 1.0f, 1.0f, 0.85f, 0.83f, 0.95f },
};

static Float bass1_color[1][COLOR_NUM] = {
	{ 0.85f, 0.9f, 0.8f, 0.8f, 0.55f, 0.35f, 0.25f },
};

static Float hayabusa0_color[4][COLOR_NUM] = {
	{ 0.7f, 1.0f, 1.0f, 1.0f, 0.16f, 0.16f, 0.16f },
	{ 0.65f, 0.9f, 0.9f, 0.85f, 0.4f, 0.35f, 0.35f },
	{ 0.75f, 0.9f, 0.8f, 0.75f, 0.7f, 0.7f, 0.5f },
	{ 0.7f, 0.95f, 0.95f, 0.95f, 0.21f, 0.16f, 0.15f },
};

static Float hayabusa1_color[3][COLOR_NUM] = {
	{ 0.75f, 1.0f, 1.0f, 1.0f, 0.45f, 0.45f, 0.45f },
	{ 0.75f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
	{ 0.7f, 0.95f, 0.95f, 0.95f, 0.21f, 0.16f, 0.15f },
};

static Float hayabusa2_color[1][COLOR_NUM] = {
	{ 0.5f, 1.0f, 1.0f, 1.0f, 0.1f, 0.1f, 0.1f },
};

static Float jannlee2_color[4][COLOR_NUM] = {
	{ 0.65f, 1.0f, 0.9f, 0.85f, 0.15f, 0.15f, 0.1f },
	{ 0.75f, 1.0f, 1.0f, 1.0f, 0.2f, 0.2f, 0.2f },
	{ 0.65f, 1.0f, 0.9f, 0.85f, 0.15f, 0.15f, 0.1f },
	{ 0.75f, 0.95f, 0.95f, 0.9f, 0.2f, 0.2f, 0.2f },
};

static Float jannlee0_color[7][COLOR_NUM] = {		/* and costume 1 */
	{ 0.65f, 1.0f, 0.9f, 0.85f, 0.15f, 0.15f, 0.1f },
	{ 0.55f, 1.0f, 1.0f, 1.0f, 0.2f, 0.2f, 0.2f },
	{ 0.6f, 0.9f, 0.9f, 1.0f, 0.1f, 0.15f, 0.2f },
	{ 0.75f, 0.3f, 0.2f, 0.35f, 0.05f, 0.3f, 0.5f },
	{ 0.75f, 1.0f, 0.6f, 0.0f, 0.65f, 0.5f, 0.4f },
	{ 0.55f, 1.0f, 1.0f, 1.0f, 0.15f, 0.15f, 0.15f },
	{ 0.65f, 1.0f, 0.9f, 0.85f, 0.15f, 0.15f, 0.15f },
};

static Float genfu1_color[2][COLOR_NUM] = {
	{ 0.75f, 1.0f, 0.95f, 0.95f, 0.3f, 0.15f, 0.1f },
	{ 0.75f, 1.0f, 0.85f, 0.95f, 0.2f, 0.1f, 0.3f },
};

static Float genfu0_color[3][COLOR_NUM] = {
	{ 1.0f, 1.0f, 0.95f, 0.95f, 0.3f, 0.15f, 0.1f },
	{ 0.6f, 1.0f, 1.0f, 1.0f, 0.3f, 0.3f, 0.25f },
	{ 0.75f, 1.0f, 1.0f, 1.0f, 0.2f, 0.2f, 0.2f },
};

static Float kasumi0_color[5][COLOR_NUM] = {
	{ 0.6f, 1.0f, 1.0f, 1.0f, 0.2f, 0.19f, 0.2f },
	{ 0.5f, 0.9f, 0.9f, 1.0f, 0.0f, 0.25f, 0.5f },
	{ 0.5f, 1.0f, 1.0f, 1.0f, 0.1f, 0.1f, 0.1f },
	{ 0.6f, 1.0f, 1.0f, 1.0f, 0.2f, 0.19f, 0.2f },
	{ 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.3f, 0.3f },
};

static Float kasumi1_color[4][COLOR_NUM] = {
	{ 0.65f, 1.0f, 1.0f, 1.0f, 0.4f, 0.4f, 0.4f },
	{ 0.6f, 1.0f, 1.0f, 1.0f, 0.2f, 0.19f, 0.2f },
	{ 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.3f, 0.3f },
	{ 1.0f, 1.0f, 1.0f, 1.0f, 0.4f, 0.4f, 0.4f },		/* not used */
};

static Float kasumi2_color[10][COLOR_NUM] = {	/* and costume 3 */
	{ 0.6f, 1.0f, 1.0f, 1.0f, 0.2f, 0.19f, 0.2f },
	{ 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.3f, 0.3f },
	{ 0.65f, 1.0f, 0.8f, 0.85f, 0.1f, 0.1f, 0.1f },
	{ 0.65f, 0.0f, 0.2f, 0.1f, 0.25f, 0.23f, 0.2f },
	{ 0.75f, 0.0f, 0.2f, 0.2f, 0.35f, 0.3f, 0.15f },
	{ 0.75f, 0.0f, 0.2f, 0.2f, 0.35f, 0.3f, 0.15f },
	{ 0.65f, 0.0f, 0.3f, 0.1f, 0.25f, 0.25f, 0.25f },
	{ 0.75f, 0.0f, 1.0f, 1.0f, 0.45f, 0.4f, 0.7f },
	{ 1.0f, 0.55f, 0.7f, 1.0f, 0.45f, 0.45f, 0.4f },
	{ 0.65f, 0.1f, 0.1f, 0.1f, 0.22f, 0.22f, 0.22f },
};

static Float kasumi4_color[2][COLOR_NUM] = {
	{ 0.6f, 1.0f, 1.0f, 1.0f, 0.2f, 0.19f, 0.2f },
	{ 0.75f, 1.0f, 1.0f, 1.0f, 0.1f, 0.0f, 0.15f },
};

static Float ein0_color[2][COLOR_NUM] = {
	{ 0.85f, 1.0f, 0.95f, 0.95f, 0.3f, 0.21f, 0.15f },
	{ 0.85f, 1.0f, 0.95f, 0.95f, 0.05f, 0.04f, 0.04f },
};

static Float ein1_color[3][COLOR_NUM] = {
	{ 0.7f, 1.0f, 0.905f, 0.805f, 0.1f, 0.1f, 0.1f },
	{ 0.85f, 1.0f, 0.95f, 0.95f, 0.3f, 0.21f, 0.15f },
	{ 0.85f, 1.0f, 0.95f, 0.95f, 0.05f, 0.04f, 0.04f },
};

static Float leon0_color[3][COLOR_NUM] = {
	{ 0.75f, 0.85f, 0.75f, 0.55f, 0.7f, 0.1f, 0.0f },
	{ 0.6f, 0.99f, 1.0f, 0.74f, 0.0f, 0.1f, 0.05f },
	{ 0.85f, 0.92f, 0.87f, 0.8f, 0.3f, 0.27f, 0.2f },
};

static Float leon1_color[4][COLOR_NUM] = {
	{ 0.85f, 0.92f, 0.87f, 0.8f, 0.3f, 0.27f, 0.2f },
	{ 0.75f, 1.0f, 1.0f, 1.0f, 0.5f, 0.5f, 0.5f },
	{ 0.7f, 1.0f, 0.95f, 0.85f, 0.0f, 0.0f, 0.0f },
	{ 0.55f, 1.0f, 1.0f, 1.0f, 0.35f, 0.17f, 0.15f },
};

static Float zack1_color[2][COLOR_NUM] = {
	{ 0.6f, 1.0f, 1.0f, 1.0f, 0.0f, 0.2f, 0.0f },
	{ 0.45f, 1.0f, 1.0f, 1.0f, 0.15f, 0.15f, 0.15f },
};

static Float zack0_color[2][COLOR_NUM] = {
	{ 0.7f, 1.0f, 1.0f, 1.0f, 0.8f, 0.8f, 0.8f },
	{ 0.55f, 0.75f, 0.7f, 0.7f, 0.6f, 0.55f, 0.5f },
};

static Float zack2_color[2][COLOR_NUM] = {
	{ 0.15f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f },
	{ 0.3f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.6f },
};

static Float bankotsubou0_color[3][COLOR_NUM] = {
	{ 0.45f, 0.9f, 0.75f, 0.5f, 0.2f, 0.24f, 0.15f },
	{ 0.5f, 0.7f, 0.5f, 0.35f, 0.15f, 0.13f, 0.15f },
	{ 0.65f, 1.0f, 0.95f, 0.9f, 0.25f, 0.25f, 0.25f },
};

/* the colours of a character just loaded. While everything is grey (mono_on) only KASUMI's costume 3 has any */
void chr_color_set( Sint32 slot, SLOT_DRAW *w )
{
	Sint32 chr, costume ;

	chr = w->chr ;
	costume = w->costume ;
	if( mono_on ) {
		if( chr == KASUMI && costume == 3 ) {
			model_color_set( slot, kasumi2_color[9], 0, 3, 1 ) ;
			model_color_set( slot, kasumi2_color[9], 0, 0, 1 ) ;
		}
		return ;
	}
	if( chr == TINA ) {
		if( costume == 0 ) {
			model_color_set( slot, tina0_color[0], 0, 0, 1 ) ;
			model_color_set( slot, tina0_color[1], 0, 3, 1 ) ;
			model_color_set( slot, tina0_color[2], 1, 5, 2 ) ;
		}
		if( costume == 1 ) {
			model_color_set( slot, tina1_color[0], 0, 0, 1 ) ;
			model_color_set( slot, tina1_color[1], 0, 2, 2 ) ;
			model_color_set( slot, tina1_color[2], 0, 3, 1 ) ;
			model_color_set( slot, tina1_color[3], 1, 2, 2 ) ;
			model_color_set( slot, tina1_color[4], 2, 0, 0 ) ;
			model_color_set( slot, tina1_color[5], 2, 6, 1 ) ;
		}
		if( costume == 2 ) {
			model_color_set( slot, tina2_color[0], 0, 0, 8 ) ;
			model_color_set( slot, tina2_color[1], 1, 1, 1 ) ;
			model_color_set( slot, tina2_color[2], 1, 6, 2 ) ;
			model_color_set( slot, tina2_color[3], 3, 0, 2 ) ;
		}
	}
	if( chr == LEIFANG ) {
		if( costume == 0 ) {
			model_color_set( slot, leifang0_color[0], 1, 0, 1 ) ;
			model_color_set( slot, leifang0_color[1], 0, 0, 1 ) ;
			model_color_set( slot, leifang0_color[2], 1, 2, 1 ) ;
			model_color_set( slot, leifang0_color[3], 2, 1, 2 ) ;
		}
		if( costume == 1 ) {
			model_color_set( slot, leifang0_color[0], 1, 0, 1 ) ;
			model_color_set( slot, leifang0_color[2], 1, 2, 1 ) ;
			model_color_set( slot, leifang0_color[3], 2, 1, 2 ) ;
			model_color_set( slot, leifang0_color[4], 0, 0, 1 ) ;
			model_color_set( slot, leifang0_color[5], 24, 1, 1 ) ;
		}
		if( costume == 2 ) {
			model_color_set( slot, leifang2_color[0], 0, 2, 2 ) ;
			model_color_set( slot, leifang2_color[1], 0, 3, 1 ) ;
			model_color_set( slot, leifang2_color[2], 4, 0, 3 ) ;
			model_color_set( slot, leifang2_color[3], 1, 3, 1 ) ;
		}
	}
	if( chr == LEIFANG && costume == 3 ) {
		model_color_set( slot, leifang3_color[0], 0, 0, 3 ) ;
		model_color_set( slot, leifang3_color[1], 1, 0, 1 ) ;
		model_color_set( slot, leifang3_color[2], 1, 2, 1 ) ;
	}
	if( chr == AYANE && costume == 0 ) {
		model_color_set( slot, ayane0_color[0], 0, 3, 1 ) ;
		model_color_set( slot, ayane0_color[1], 1, 0, 1 ) ;
		model_color_set( slot, ayane0_color[2], 31, 0, -1 ) ;
	}
	if( chr == AYANE && costume == 1 ) {
		model_color_set( slot, ayane1_color[0], 1, 0, 1 ) ;
		model_color_set( slot, ayane1_color[1], 33, 0, -1 ) ;
	}
	if( chr == AYANE && costume == 2 ) {
		model_color_set( slot, ayane2_color[0], 0, 0, 1 ) ;
		model_color_set( slot, ayane2_color[1], 1, 0, 1 ) ;
		model_color_set( slot, ayane2_color[2], 28, 0, 1 ) ;
		model_color_set( slot, ayane2_color[3], 31, 0, -1 ) ;
	}
	if( chr == HELENA && costume == 0 ) {
		model_color_set( slot, helena0_color[0], 1, 0, 1 ) ;
		model_color_set( slot, helena0_color[1], 3, 0, 2 ) ;
		model_color_set( slot, helena0_color[2], 5, 0, 1 ) ;
		model_color_set( slot, helena0_color[3], 18, 0, 1 ) ;
		model_color_set( slot, helena0_color[4], 1, 6, 1 ) ;
	}
	if( chr == HELENA && costume == 1 ) {
		model_color_set( slot, helena1_color[0], 0, 0, 5 ) ;
		model_color_set( slot, helena1_color[1], 1, 0, 1 ) ;
		model_color_set( slot, helena1_color[2], 3, 0, 1 ) ;
	}
	if( chr == BASS && costume == 0 ) {
		model_color_set( slot, bass0_color[0], 2, 1, 1 ) ;
		model_color_set( slot, bass0_color[1], 2, 3, 1 ) ;
		model_color_set( slot, bass0_color[2], 15, 0, 5 ) ;
		model_color_set( slot, bass0_color[3], 15, 2, 1 ) ;
		model_color_set( slot, bass0_color[4], 3, 13, 1 ) ;
		model_color_set( slot, bass0_color[5], 0, 0, 1 ) ;
		model_cull_off( slot, 2 ) ;
		model_cull_off( slot, 6 ) ;
		model_cull_off( slot, 16 ) ;
		model_cull_off( slot, 19 ) ;
		model_cull_off( slot, 29 ) ;
	}
	if( chr == BASS && costume == 1 ) {
		model_color_set( slot, bass1_color[0], 2, 0, 1 ) ;
	}
	if( chr == HAYABUSA && costume == 0 ) {
		model_color_set( slot, hayabusa0_color[0], 0, 0, 1 ) ;
		model_color_set( slot, hayabusa0_color[1], 4, 0, 1 ) ;
		model_color_set( slot, hayabusa0_color[2], 0, 9, 1 ) ;
		model_color_set( slot, hayabusa0_color[3], 1, 0, 1 ) ;
	}
	if( chr == HAYABUSA && costume == 1 ) {
		model_color_set( slot, hayabusa1_color[0], 0, 0, 2 ) ;
		model_color_set( slot, hayabusa1_color[1], 0, 9, 1 ) ;
		model_color_set( slot, hayabusa1_color[2], 1, 0, 1 ) ;
	}
	if( chr == HAYABUSA && costume == 2 ) {
		model_color_set( slot, hayabusa2_color[0], 0, 0, 3 ) ;
	}
	if( chr == JANNLEE && costume == 0 ) {
		model_color_set( slot, jannlee0_color[0], 0, 0, 1 ) ;
		model_color_set( slot, jannlee0_color[1], 2, 0, 1 ) ;
		model_color_set( slot, jannlee0_color[5], 2, 0, 3 ) ;
		model_color_set( slot, jannlee0_color[6], 1, 4, 3 ) ;
	}
	if( chr == JANNLEE && costume == 1 ) {
		model_color_set( slot, jannlee0_color[0], 0, 0, 1 ) ;
		model_color_set( slot, jannlee0_color[2], 5, 0, 2 ) ;
		model_color_set( slot, jannlee0_color[3], 14, 0, 2 ) ;
		model_color_set( slot, jannlee0_color[4], 0, 5, 1 ) ;
		model_color_set( slot, jannlee0_color[6], 1, 4, 3 ) ;
	}
	if( chr == JANNLEE && costume == 2 ) {
		model_color_set( slot, jannlee2_color[0], 1, 0, 1 ) ;
		model_color_set( slot, jannlee2_color[1], 0, 2, 1 ) ;
		model_color_set( slot, jannlee2_color[2], 0, 3, 1 ) ;
		model_color_set( slot, jannlee2_color[3], 4, 0, 5 ) ;
	}
	if( chr == GENFU && costume == 0 ) {
		model_color_set( slot, genfu0_color[0], 1, 5, 1 ) ;
		model_color_set( slot, genfu0_color[1], 4, 1, 1 ) ;
		model_color_set( slot, genfu0_color[2], 0, 0, 2 ) ;
	}
	if( chr == GENFU && costume == 1 ) {
		model_color_set( slot, genfu1_color[0], 2, 5, 1 ) ;
		model_color_set( slot, genfu1_color[1], 1, 0, 1 ) ;
	}
	if( chr == KASUMI && costume == 0 ) {
		model_color_set( slot, kasumi0_color[0], 0, 0, 1 ) ;
		model_color_set( slot, kasumi0_color[1], 1, 0, 1 ) ;
		model_color_set( slot, kasumi0_color[2], 1, 3, 1 ) ;
		model_color_set( slot, kasumi0_color[3], 6, 4, 1 ) ;
		model_color_set( slot, kasumi0_color[4], 2, 0, 1 ) ;
	}
	if( chr == KASUMI && costume == 1 ) {
		model_color_set( slot, kasumi1_color[0], 0, 0, 1 ) ;
		model_color_set( slot, kasumi1_color[1], 0, 3, 1 ) ;
		model_color_set( slot, kasumi1_color[2], 1, 0, 1 ) ;
	}
	if( chr == KASUMI && costume == 2 ) {
		model_color_set( slot, kasumi2_color[0], 4, 0, 1 ) ;
		model_color_set( slot, kasumi2_color[1], 1, 0, 1 ) ;
		model_color_set( slot, kasumi2_color[2], 5, 0, 1 ) ;
	}
	if( chr == KASUMI && costume == 3 ) {
		model_color_set( slot, kasumi2_color[0], 4, 0, 1 ) ;
		model_color_set( slot, kasumi2_color[1], 1, 0, 1 ) ;
		model_color_set( slot, kasumi2_color[3], 0, 3, 1 ) ;
		model_color_set( slot, kasumi2_color[4], 0, 0, 1 ) ;
		model_color_set( slot, kasumi2_color[5], 5, 3, 1 ) ;
		model_color_set( slot, kasumi2_color[6], 9, 1, 1 ) ;
		model_color_set( slot, kasumi2_color[7], 18, 1, 1 ) ;
		model_color_set( slot, kasumi2_color[8], 9, 0, 1 ) ;
	}
	if( chr == KASUMI && costume == 4 ) {
		model_color_set( slot, kasumi4_color[0], 0, 0, 1 ) ;
		model_color_set( slot, kasumi4_color[1], 7, 0, 1 ) ;
	}
	if( chr == EIN && costume == 0 ) {
		model_color_set( slot, ein0_color[0], 1, 1, 1 ) ;
		model_color_set_one( slot, ein0_color[1], 1, 1, 1 ) ;
		model_color_set_one( slot, ein0_color[1], 15, 0, 1 ) ;
	}
	if( chr == EIN && costume == 1 ) {
		model_color_set( slot, ein1_color[0], 0, 1, 0 ) ;
		model_color_set( slot, ein1_color[1], 1, 0, 1 ) ;
		model_color_set_one( slot, ein1_color[2], 1, 0, 1 ) ;
		model_color_set_one( slot, ein1_color[2], 15, 0, 1 ) ;
	}
	if( chr == LEON && costume == 0 ) {
		model_color_set( slot, leon0_color[0], 4, 0, 0 ) ;
		model_color_set( slot, leon0_color[1], 2, 0, 0 ) ;
		model_color_set( slot, leon0_color[2], 0, 0, 1 ) ;
	}
	if( chr == LEON && costume == 1 ) {
		model_color_set( slot, leon1_color[0], 0, 0, 1 ) ;
		model_color_set( slot, leon1_color[1], 2, 0, 0 ) ;
		model_color_set( slot, leon1_color[2], 4, 0, 2 ) ;
		model_color_set( slot, leon1_color[3], 1, 5, 1 ) ;
	}
	if( chr == ZACK && costume == 1 ) {
		model_color_set( slot, zack1_color[0], 1, 1, 1 ) ;
		model_color_set( slot, zack1_color[1], 3, 0, 1 ) ;
	}
	if( chr == ZACK && costume == 0 ) {
		model_color_set( slot, zack0_color[0], 0, 2, 1 ) ;
		model_color_set( slot, zack0_color[1], 2, 0, 2 ) ;
	}
	if( chr == ZACK && costume == 2 ) {
		model_strip_color_set( slot, zack2_color[0], 4, 6, 1 ) ;
		model_strip_color_set( slot, zack2_color[1], 4, 7, 1 ) ;
	}
	if( chr == BANKOTSUBOU && costume == 0 ) {
		model_color_set( slot, bankotsubou0_color[0], 2, 0, 2 ) ;
		model_color_set( slot, bankotsubou0_color[1], 3, 0, 1 ) ;
		model_color_set( slot, bankotsubou0_color[2], 1, 5, 1 ) ;
	}
}
