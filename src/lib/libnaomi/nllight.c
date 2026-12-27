/* nllight: the NAOMI library's lights: where they are, their colours and how far they reach. */
#include "types.h"

#define NL_LIGHTS	16
#define sqrt( x )	_builtin_sqrtf( x )

typedef struct NLPOINT3 {
	Float	x, y, z;
} NLPOINT3;

/* one light */
typedef struct NLLIGHT {
	Sint16	sw;		/* 00: 1 when it is on */
	Sint16	type;		/* 02 */
	Float	ambient[4];	/* 04: alpha, red, green, blue */
	Float	diffuse[4];	/* 14 */
	Float	specular[4];	/* 24 */
	NLPOINT3	pos;	/* 34 */
	Float	dir[3];		/* 40 */
	NLPOINT3	atten;	/* 4c: constant, by the distance and by its square */
	Float	cutoff_cos;	/* 58: the cone of a spot light */
	NLPOINT3	model_pos;	/* 5c: in the model's space */
	NLPOINT3	model_dir;	/* 68 */
	NLPOINT3	view_pos;	/* 74: in the camera's space */
	NLPOINT3	view_dir;	/* 80 */
	Float	unk_8c;
	Float	radius_inv;	/* 90: 1 / radius */
	Uint32	unk_94;
	Float	radius_sq;	/* 98 */
	Float	cutoff_scale;	/* 9c: 1 / ( 1 - cutoff_cos ) */
	Float	radius;		/* a0: how far it reaches */
	Float	cutoff_sin;	/* a4 */
	Uint32	unk_a8[2];
} NLLIGHT;

Sint32 nl_lightOn = 0;
Sint32 nl_light_mode = 0;

static NLLIGHT nl_light_default = {
	0, 0,
	{ 1.0f, 1.0f, 1.0f, 1.0f },
	{ 1.0f, 1.0f, 1.0f, 1.0f },
	{ 1.0f, 1.0f, 1.0f, 1.0f },
	{ 0.0f, 0.0f, 1.0f },
	{ 0.0f, 0.0f, 1.0f },
	{ 1.0f, 0.0f, 0.0f },
	0.0f,
	{ 0.0f, 0.0f, 1.0f },
	{ 0.0f, 0.0f, 1.0f },
	{ 0.0f, 0.0f, 1.0f },
	{ 0.0f, 0.0f, 1.0f },
	0.0f, 1.0f / 65536.0f, 0xff0f0f0f, 65536.0f * 65536.0f, 1.0f, 65536.0f, 0.0f
};

static NLPOINT3 nl_light_camera = { 0.0f, 0.0f, 1.0f };

Float diffuseOff[4] = { 0.0f, 0.0f, 0.0f, 0.0f };

NLLIGHT nl_light[NL_LIGHTS];
Float nl_global_ambient[4];
Sint32 nl_light_sw_buf[NL_LIGHTS];
Float nl_light_diffuse_buf[NL_LIGHTS][4];

extern NLPOINT3 inv_camera_vec;

extern Float nlSin( Sint32 ang );
extern Float nlCos( Sint32 ang );
extern Float nlSinf( Float rad );
extern Float nlCosf( Float rad );
extern Float nlUnitVector( Float *v );
extern void nlCalcPoint( NLPOINT3 *src, NLPOINT3 *dst );
extern void nlCalcVector( NLPOINT3 *src, NLPOINT3 *dst );
extern void nlFastInvertMatrix( void );
extern void nlTransposeMatrix( void );
extern void nlPushMatrix( void *m );
extern void nlPopMatrix( Sint32 n );

void nlLightCutoffSinCos( Sint32 no, Float sin, Float cos );

void nlLightInit( void )
{
	Sint32 i;

	for( i = 0; i < NL_LIGHTS; i++ )
		nl_light[i] = nl_light_default;
	nl_lightOn = 0;
}

void nlLightMode( Sint32 mode )
{
	nl_light_mode = mode;
}

void nlLightDir( Sint32 no, Float x, Float y, Float z )
{
	NLLIGHT *light = &nl_light[no];

	light->dir[0] = x;
	light->dir[1] = y;
	light->dir[2] = z;
	nlUnitVector( light->dir );
}

void nlLightPos( Sint32 no, Float x, Float y, Float z )
{
	NLLIGHT *light = &nl_light[no];

	light->pos.x = x;
	light->pos.y = y;
	light->pos.z = z;
}

void nlLightAttenuation( Sint32 no, Float a0, Float a1, Float a2 )
{
	NLLIGHT *light = &nl_light[no];

	light->atten.x = a0;
	light->atten.y = a1;
	light->atten.z = a2;
}

void nlLightEffectiveRadius( Sint32 no, Float radius )
{
	NLLIGHT *light = &nl_light[no];

	light->radius = radius;
	light->radius_sq = radius * radius;
	light->radius_inv = 1.0f / radius;
}

void nlLightCutoffCos( Sint32 no, Float cos )
{
	nlLightCutoffSinCos( no, sqrt( 1.0f - cos * cos ), cos );
}

void nlLightCutoffSinCos( Sint32 no, Float sin, Float cos )
{
	NLLIGHT *light = &nl_light[no];

	light->cutoff_sin = sin;
	light->cutoff_cos = cos;
	light->cutoff_scale = 1.0f / ( 1.0f - cos );
}

void nlLightCutoffAng( Sint32 no, Sint32 ang )
{
	nlLightCutoffSinCos( no, nlSin( ang ), nlCos( ang ) );
}

void nlLightCutoffRad( Sint32 no, Float rad )
{
	nlLightCutoffSinCos( no, nlSinf( rad ), nlCosf( rad ) );
}

void nlLightType( Sint32 no, Sint32 type )
{
	NLLIGHT *light = &nl_light[no];

	light->type = type;
}

/* the light there is everywhere; its alpha is how bright the colour is */
void nlLightGlobalAmbient( Float *color )
{
	nl_global_ambient[0] = *color++;
	nl_global_ambient[1] = *color++;
	nl_global_ambient[2] = *color++;
	nl_global_ambient[3] = *color;
	nl_global_ambient[0] = nl_global_ambient[1] * 0.3f + nl_global_ambient[2] * 0.59f
		+ nl_global_ambient[3] * 0.11f;
}

void nlLightDiffuse( Sint32 no, Float *color )
{
	NLLIGHT *light = &nl_light[no];

	light->diffuse[0] = *color++;
	light->diffuse[1] = *color++;
	light->diffuse[2] = *color++;
	light->diffuse[3] = *color;
}

/* takes the lights into the space of the current matrix's model */
void nlLightModelTrans( void )
{
	NLLIGHT *light;
	Sint32 i;

	nlPushMatrix( 0 );
	nlFastInvertMatrix();
	i = 0;
	light = nl_light;
	while( i < NL_LIGHTS ){
		if( light->sw ){
			nlCalcVector( &light->model_dir, &light->view_dir );
			nlCalcPoint( &light->model_pos, &light->view_pos );
		}
		light++;
		i++;
	}
	nlPopMatrix( 1 );
}

/* the same for the first light alone, with the direction the camera looks in */
void nlLightModelTransOne( void )
{
	nlTransposeMatrix();
	nlCalcVector( &nl_light[0].model_dir, &nl_light[0].view_dir );
	nlCalcVector( &nl_light_camera, &inv_camera_vec );
	nlTransposeMatrix();
}

void nlLightSwitch( Sint32 no, Sint32 sw )
{
	nl_light[no].sw = sw;
	no = 1 << no;
	nl_lightOn |= no;
	if( sw == 0 )
		nl_lightOn ^= no;
}

/* turns every light off, and keeps what nlReturnLightAll needs */
void nlLightAllOff( void )
{
	NLLIGHT *light;
	Sint32 i;

	for( i = 0; i < NL_LIGHTS; i++ ){
		nl_light_sw_buf[i] = nl_light[i].sw;
		light = &nl_light[i];
		nl_light_diffuse_buf[i][0] = light->diffuse[0];
		nl_light_diffuse_buf[i][1] = light->diffuse[1];
		nl_light_diffuse_buf[i][2] = light->diffuse[2];
		nl_light_diffuse_buf[i][3] = light->diffuse[3];
		nlLightDiffuse( i, diffuseOff );
		light->sw = 0;
	}
	nl_lightOn = 0;
}

void nlReturnLightAll( void )
{
	NLLIGHT *light;
	Sint32 i;
	Sint32 bit;

	nl_lightOn = 0;
	bit = 1;
	for( i = 0; i < NL_LIGHTS; i++, bit <<= 1 ){
		nl_light[i].diffuse[0] = nl_light_diffuse_buf[i][0];
		nl_light[i].diffuse[1] = nl_light_diffuse_buf[i][1];
		nl_light[i].diffuse[2] = nl_light_diffuse_buf[i][2];
		nl_light[i].diffuse[3] = nl_light_diffuse_buf[i][3];
		nl_light[i].sw = nl_light_sw_buf[i];
		if( nl_light[i].sw == 1 )
			nl_lightOn |= bit;
	}
}

void nlGetLightGlobalAmbient( Float *color )
{
	*color++ = nl_global_ambient[0];
	*color++ = nl_global_ambient[1];
	*color++ = nl_global_ambient[2];
	*color = nl_global_ambient[3];
}

void nlReloadLightGlobalAmbient( Float *color )
{
	nl_global_ambient[0] = *color++;
	nl_global_ambient[1] = *color++;
	nl_global_ambient[2] = *color++;
	nl_global_ambient[3] = *color;
}
