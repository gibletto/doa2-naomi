/* nlobjput: libnlobj's drawing of a plain model: the light, colour and blend settings, the culling
   checks, and the calls that set the matrices up and give the model to the assembler. */
#include "nlobj.h"

#define SPECULAR_ROWS	32
#define SPECULAR_COLS	128

#define COS45	0.707107f

#define ATTR_NO_LIGHT	2		/* the model isn't lit: the light needn't be brought to it */

typedef Float NLMATRIX[16];

typedef struct NLPOINT3 {
	Float	x, y, z;
} NLPOINT3;

typedef struct NLPOINT4 {
	Float	x, y, z, w;
} NLPOINT4;

/* what the assembler takes besides the model */
typedef struct NLOBJPUTPARAM {
	NLPOINT3	specular;	/* 00: halfway between the light and the eye, in the model's space */
	Float	znear_neg;
	NLPOINT3	light;		/* 10: the light's direction, in the model's space */
	Float	ambient;		/* 1c */
	Float	unk_20;
	Float	znear;			/* 24 */
	Float	zfar;			/* 28 */
	Float	znear_inv;
} NLOBJPUTPARAM;

typedef struct NLMATRIXENTRY {
	Sint32	unk_0, unk_4;
	NLMATRIX	*matrix;	/* 08 */
} NLMATRIXENTRY;

extern NLOBJPUTPARAM nl_objput_param;
extern NLMATRIXENTRY nlMatrixStack[];
extern NLMATRIX nl_cnv_proj_pers;
extern NLMATRIX nl_cnv_proj_pers0;
extern Float nl_focusX2;
extern Float nl_projectMatrixWidth;
extern Float nl_projectMatrixHeight;
extern Float nl_scale_factor;
extern Uint32 nl_trnsl_blend_mode;
extern Uint32 *NLobjput_palList;
extern Uint32 *kmiCurrentVertexBuff;
extern Uint32 nlUseVtxBuffSizeWk[4];

extern void nlPushMatrix( NLMATRIX *m );
extern void nlPopMatrix( Sint32 n );
extern void nlGetMatrix8( NLMATRIX *m );
extern void nlLoadMatrix8( NLMATRIX *m );
extern void nlMultiMatrix( NLMATRIX *m );
extern void nlMultiMatrixRevOrder8( NLMATRIX *m );
extern void nlMultiPushedMatrix( void );
extern void nlTransposeMatrix( void );
extern void nlMatrixMode( Sint32 mode );
extern void nlCalcPoint( Float *src, NLPOINT3 *dst );
extern void nlCalcVector( void *src, NLPOINT3 *dst );
extern void nlScaleUnitVector( NLPOINT3 *src, NLPOINT3 *dst, Float scale );

extern void nlObjPut_vtxcolbridge_spd_x( void );
extern void nlObjPut_vtxcolbridge_spd_ofst_x( void );

extern void nlInvLightVector( void );
extern void nlInvLightVectorUseViewMatrix( void );
extern void nlobjput_sub( NLOBJ *obj );
extern void nlobjput_sub_trnsl( NLOBJ *obj, Float trnsl );
extern void nlMakeModelViewProjectMatrix_objput( void );
extern void nlObjPutSetLightDirectionF( Float x, Float y, Float z );
extern void nlObjPutSetSpecularEyeDirectionF( Float x, Float y, Float z );

#pragma aligndata8( nl_light_direction, nl_specular_direction, nl_specular_direction0, nl_fade_color, nl_fade_color_offset, nl_satu_threshold )
Float nl_light_ambient = 0.3f;
NLPOINT4 nl_light_direction = { 1.0f, 0.0f, 0.0f, 1.0f };
NLPOINT4 nl_specular_direction = { 0.0f, 0.0f, 1.0f, 0.0f };
NLPOINT4 nl_specular_direction0 = { 0.0f, 0.0f, 1.0f, 0.0f };
NLPOINT3 nl_fade_color = { 1.0f, 1.0f, 1.0f };
NLPOINT3 nl_fade_color_offset = { 1.0f, 1.0f, 1.0f };
Float nl_satu_threshold[2] = { 1.0f, -2.0f };
void (*nl_objput_vtx_mode)( void ) = 0;

Float nl_specular_tbl[SPECULAR_ROWS][SPECULAR_COLS];
static NLMATRIX world_matrix;

/* the specular curves: a row for each sharpness, by the cosine */
void nlObjPutInit( void )
{
	Sint32	i, j, k;
	Float	a, r;

	nl_objput_param.ambient = nl_light_ambient;
	NLobjput_palList = 0;
	for( i = 0; i < SPECULAR_ROWS; i++ ){
		for( j = 0; j < SPECULAR_COLS; j++ ){
			a = (Float)j * ( 1.0f - COS45 ) / 127.0f + COS45;
			r = 1.0f;
			nl_specular_tbl[i][j] = 0.0f;
			a *= a;
			a += a;
			a -= 1.0f;
			a *= a;
			if( i < 2 ){
				nl_specular_tbl[i][j] = a;
			}else{
				for( k = 0; k < i; k++ ){
					r *= a;
				}
				nl_specular_tbl[i][j] = r;
			}
		}
	}
}

/* the current matrix goes from a model to the world: the projection is multiplied in beforehand */
void nlObjPutWorldMatrixMode( void )
{
	NLMATRIX	*work = &world_matrix;

	nlGetMatrix8( work );
	nlMultiMatrixRevOrder8( &nl_cnv_proj_pers0 );
	nlGetMatrix8( &nl_cnv_proj_pers );
	nlLoadMatrix8( work );
}

void nlObjPut( NLOBJ *obj )
{
	Uint32	attr;

	attr = ( ( Uint32 * )obj )[1];
	if( ( attr & ATTR_NO_LIGHT ) == 0 ){
		nlInvLightVector();
	}
	nlPushMatrix( 0 );
	nlMultiMatrixRevOrder8( &nl_cnv_proj_pers );
	nlobjput_sub( obj );
}

void nlObjPutUseViewMatrix( NLOBJ *obj )
{
	if( !( ( ( Uint32 * )obj )[1] & ATTR_NO_LIGHT ) ){
		nlInvLightVectorUseViewMatrix();
	}
	nlMakeModelViewProjectMatrix_objput();
	nlobjput_sub( obj );
}

void nlObjPutTrnsl( NLOBJ *obj, Float trnsl )
{
	if( !( ( ( Uint32 * )obj )[1] & ATTR_NO_LIGHT ) ){
		nlInvLightVector();
	}
	nlPushMatrix( 0 );
	nlMultiMatrixRevOrder8( &nl_cnv_proj_pers );
	nlobjput_sub_trnsl( obj, trnsl );
}

void nlObjPutUseViewMatrixTrnsl( NLOBJ *obj, Float trnsl )
{
	if( !( ( ( Uint32 * )obj )[1] & ATTR_NO_LIGHT ) ){
		nlInvLightVectorUseViewMatrix();
	}
	nlMakeModelViewProjectMatrix_objput();
	nlobjput_sub_trnsl( obj, trnsl );
}

void nlObjPutSetGlobalAmbience( Float ambient )
{
	nl_light_ambient = ambient;
	nl_objput_param.ambient = ambient;
}

void nlObjPutSetSpecularEyeDirectionF( Float x, Float y, Float z )
{
	nl_specular_direction.x = nl_light_direction.x + x;
	nl_specular_direction.y = nl_light_direction.y + y;
	nl_specular_direction.z = nl_light_direction.z + z;
	nl_specular_direction0.x = x;
	nl_specular_direction0.y = y;
	nl_specular_direction0.z = z;
}

void nlObjPutSetSpecularEyeDirectionV( NLPOINT3 *v )
{
	nlObjPutSetSpecularEyeDirectionF( v->x, v->y, v->z );
}

void nlObjPutSetLightDirectionV( NLPOINT3 *v )
{
	nlObjPutSetLightDirectionF( v->x, v->y, v->z );
}

/* the eye is taken to look along z again */
void nlObjPutSetLightDirectionF( Float x, Float y, Float z )
{


	nl_light_direction.x = x;
	nl_light_direction.y = y;
	nl_light_direction.z = z;
	nl_light_direction.w = z + 1.0f;
	nl_specular_direction.x = x;
	nl_specular_direction.y = y;
	nl_specular_direction.z = z + 1.0f;
	nl_specular_direction0.x = 0.0f;
	nl_specular_direction0.y = 0.0f;
	nl_specular_direction0.z = 1.0f;
}

void nlObjPutSetFadeColor( Float r, Float g, Float b )
{
	nl_fade_color.x = r;
	nl_fade_color.y = g;
	nl_fade_color.z = b;
	nl_fade_color_offset = nl_fade_color;
}

void nlObjPutSetFadeColorBase( Float r, Float g, Float b )
{
	nl_fade_color.x = r;
	nl_fade_color.y = g;
	nl_fade_color.z = b;
}

void nlObjPutSetFadeColorOffset( Float r, Float g, Float b )
{
	nl_fade_color_offset.x = r;
	nl_fade_color_offset.y = g;
	nl_fade_color_offset.z = b;
}

/* the blending of a translucent draw, as it is xor-ed into a group's TSP word */
void nlObjPutSetTrnslMode( Uint32 src, Uint32 dst )
{
	nl_trnsl_blend_mode = ( ( ~src & 7 ) << 5 ) + ( ( ~dst & 7 ) << 2 );
}

/* the saturation term. It is on when scale is positive and threshold negative: the reader that
   nlobjput_sub and nlobjput_sub_trnsl call is changed in their own literals */
#pragma inline_asm(nlObjPutSetSaturate_asm)
static void nlObjPutSetSaturate_asm( Float threshold, Float scale )
{
	MOV.L	SATU_THRESHOLD,R1
	FNEG	FR4
	MOV	#0,R0
	FMOV.S	FR5,@(R0,R1)
	MOV	#4,R0
	FMOV.S	FR4,@(R0,R1)
	FLDI0	FR0
	FCMP/GT	FR0,FR5
	FNEG	FR4
	BF	SATU_OFF
	FCMP/GT	FR4,FR0
	BT	SATU_OFF
	BRA	SATU_ON
	NOP
SATU_OFF:
	MOV.L	SATU_SUB,R0
	MOV.L	SATU_READER,R1
	MOV.L	SATU_READER2,R2
	MOV.L	R1,@R0
	ADD	#4,R0
	MOV.L	R2,@R0
	MOV.L	SATU_SUB_TRNSL,R0
	MOV.L	SATU_READER_TRNSL,R1
	MOV.L	SATU_READER_TRNSL2,R2
	MOV.L	R1,@R0
	ADD	#4,R0
	RTS
	MOV.L	R2,@R0
SATU_ON:
	MOV.L	SATU_SUB,R0
	MOV.L	SATU_READER_SATU,R1
	MOV.L	R1,@R0
	ADD	#4,R0
	MOV.L	R1,@R0
	MOV.L	SATU_SUB_TRNSL,R0
	MOV.L	SATU_READER_TRNSL_SATU,R1
	MOV.L	R1,@R0
	ADD	#4,R0
	RTS
	MOV.L	R1,@R0
	.ALIGN	4
	.IMPORT	_displaypolygondata_sidx, _displaypolygondata_sidx_trnsl
	.IMPORT	_displaypolygondata_sidx_satu, _displaypolygondata_sidx_trnsl_satu
SATU_THRESHOLD:	.DATA.L	_nl_satu_threshold
SATU_SUB:	.DATA.L	SUB_READER
SATU_SUB_TRNSL:	.DATA.L	SUB_TRNSL_READER
SATU_READER:	.DATA.L	_displaypolygondata_sidx
SATU_READER2:	.DATA.L	_displaypolygondata_sidx
SATU_READER_SATU:	.DATA.L	_displaypolygondata_sidx_satu
SATU_READER_TRNSL:	.DATA.L	_displaypolygondata_sidx_trnsl
SATU_READER_TRNSL2:	.DATA.L	_displaypolygondata_sidx_trnsl
SATU_READER_TRNSL_SATU:	.DATA.L	_displaypolygondata_sidx_trnsl_satu
}

void nlObjPutSetSaturate( Float threshold, Float scale )
{
	nlObjPutSetSaturate_asm( threshold, scale );
}

/* the drawing of models with vertex colours: 0 the usual one, 1 the fast one, 2 with offset colours */
void nlObjPutSetVtxColorMode( Sint32 mode )
{
	if( mode == 0 ){
		nl_objput_vtx_mode = 0;
	}else if( mode == 1 ){
		nl_objput_vtx_mode = nlObjPut_vtxcolbridge_spd_x;
	}else if( mode == 2 ){
		nl_objput_vtx_mode = nlObjPut_vtxcolbridge_spd_ofst_x;
	}
}

void nlObjPutVtxBufScanInit( void )
{
	nlUseVtxBuffSizeWk[0] = kmiCurrentVertexBuff[0];
	nlUseVtxBuffSizeWk[1] = kmiCurrentVertexBuff[1];
	nlUseVtxBuffSizeWk[2] = kmiCurrentVertexBuff[2];
	nlUseVtxBuffSizeWk[3] = kmiCurrentVertexBuff[3];
}

/* how much of each vertex buffer was used since nlObjPutVtxBufScanInit */
void nlObjPutVtxBufScan( Uint32 *opaque, Uint32 *opaque_modifier, Uint32 *trans, Uint32 *trans_modifier )
{
	*opaque = kmiCurrentVertexBuff[0] - nlUseVtxBuffSizeWk[0];
	*opaque_modifier = kmiCurrentVertexBuff[1] - nlUseVtxBuffSizeWk[1];
	*trans = kmiCurrentVertexBuff[2] - nlUseVtxBuffSizeWk[2];
	*trans_modifier = kmiCurrentVertexBuff[3] - nlUseVtxBuffSizeWk[3];
}

/* is any of a model's sphere in the picture? The near limit, then each side in turn */
Sint32 nlObjPutCheckSideCulling( NLOBJ *obj )
{
	NLPOINT3	pos;
	Float	radius, w, h;

	radius = *( Float * )( ( Uint8 * )obj + 20 ) * nl_scale_factor;	/* the sphere's */
	nlPushMatrix( 0 );
	nlMultiMatrixRevOrder8( &nl_cnv_proj_pers );
	nlCalcPoint( obj->center, &pos );
	nlPopMatrix( 1 );
	if( pos.x + radius < nl_objput_param.znear ) return 0;
	w = nl_focusX2 * radius;
	if( pos.y <= -w ) return 0;
	h = nl_focusX2 * radius;
	if( pos.z <= -h ) return 0;
	w = nl_focusX2 * radius;
	if( pos.y >= nl_projectMatrixWidth * pos.x + w ) return 0;
	h = nl_focusX2 * radius;
	if( pos.z >= nl_projectMatrixHeight * pos.x + h ) return 0;
	return 1;
}

/* the same, with the far limit */
Sint32 nlObjPutCheckSideFarCulling( NLOBJ *obj )
{
	NLPOINT3	pos;
	Float	radius, w, h;

	radius = *( Float * )( ( Uint8 * )obj + 20 ) * nl_scale_factor;	/* the sphere's */
	nlPushMatrix( 0 );
	nlMultiMatrixRevOrder8( &nl_cnv_proj_pers );
	nlCalcPoint( obj->center, &pos );
	nlPopMatrix( 1 );
	if( pos.x + radius < nl_objput_param.znear ) return 0;
	if( pos.x - radius > nl_objput_param.zfar ) return 0;
	/* w and h are the same width: the old code keeps both, and copies one to the other between the tests */
	w = nl_focusX2 * radius;
	h = nl_focusX2 * radius;
	if( pos.y <= -w ) return 0;
	w = h;
	if( pos.z <= -w ) return 0;
	if( pos.y >= nl_projectMatrixWidth * pos.x + w ) return 0;
	w = h;
	if( pos.z >= nl_projectMatrixHeight * pos.x + w ) return 0;
	return 1;
}

/* the vertices of a model: the number is kept after its last group */
Sint32 nlObjPutGetNumOfVtx( NLOBJ *obj )
{
	NLMESH	*mesh;
	Uint8	*p;
	Sint32	flag;

	if( obj->flag < 0 || obj->mesh.pcw == 0 ) return 0;
	p = ( Uint8 * )obj;
	p += 24;	/* past its flags */
	while( 1 ){
		mesh = ( NLMESH * )p;
		p += 80;
		p += mesh->len;
		flag = *( Sint32 * )p;
		if( flag == 0 ) return ( ( Sint32 * )p )[1];
	}
}

/* the light and the halfway vector into the model's space */
void nlInvLightVector( void )
{
	nlTransposeMatrix();
	nlCalcVector( &nl_light_direction, &nl_objput_param.light );
	nlCalcVector( &nl_specular_direction, &nl_objput_param.specular );
	nlScaleUnitVector( &nl_objput_param.specular, &nl_objput_param.specular, 436.5f );
	nlTransposeMatrix();
}

/* the same when the eye's matrix is apart */
void nlInvLightVectorUseViewMatrix( void )
{
	nlMatrixMode( 2 );
	nlTransposeMatrix();
	nlCalcVector( &nl_specular_direction0, &nl_objput_param.specular );
	nlTransposeMatrix();
	nlMatrixMode( 1 );
	nlTransposeMatrix();
	nlCalcVector( &nl_light_direction, &nl_objput_param.light );
	nl_objput_param.specular.x += nl_light_direction.x;
	nl_objput_param.specular.y += nl_light_direction.y;
	nl_objput_param.specular.z += nl_light_direction.z;
	nlCalcVector( &nl_objput_param.specular, &nl_objput_param.specular );
	nlScaleUnitVector( &nl_objput_param.specular, &nl_objput_param.specular, 436.5f );
	nlTransposeMatrix();
}

/* loads a matrix, its last column (w) put first and the third turned round */
#pragma inline_asm(nlLoadRechangeMatrix_asm)
static void nlLoadRechangeMatrix_asm( NLMATRIX *m )
{
	FRCHG
	FMOV.S	@R4+,FR1
	FMOV.S	@R4,FR2
	ADD	#8,R4
	FMOV.S	@R4,FR3
	FMOV.S	@R4+,FR0
	FNEG	FR3
	FMOV.S	@R4+,FR5
	FMOV.S	@R4,FR6
	ADD	#8,R4
	FMOV.S	@R4,FR7
	FMOV.S	@R4+,FR4
	FNEG	FR7
	FMOV.S	@R4+,FR9
	FMOV.S	@R4,FR10
	ADD	#8,R4
	FMOV.S	@R4,FR11
	FMOV.S	@R4+,FR8
	FNEG	FR11
	FMOV.S	@R4+,FR13
	FMOV.S	@R4,FR14
	ADD	#8,R4
	FMOV.S	@R4,FR15
	FMOV.S	@R4+,FR12
	FNEG	FR15
	FRCHG
}

void nlLoadRechangeMatrix( NLMATRIX *m )
{
	nlLoadRechangeMatrix_asm( m );
}

/* gives the model to the reader (kept in SUB_READER, which nlObjPutSetSaturate changes) and pops
   the matrix; a model whose flag is neither 0 nor 1 isn't drawn */
#pragma inline_asm(nlobjput_sub_asm)
static void nlobjput_sub_asm( NLOBJ *obj )
{
	MOVA	SUB_TABLE,R0
	MOV.L	R14,@-R15
	MOV	R0,R14
	MOV.L	@R4,R0
	STS.L	PR,@-R15
	CMP/EQ	#0,R0
	MOV.L	@(20,R14),R5
	BF/S	SUB_1
	CMP/EQ	#1,R0
	MOV.L	@(24,R14),R3
	JSR	@R3
	MOV.L	@(32,R14),R14
	JSR	@R14
	MOV	#1,R4
	LDS.L	@R15+,PR
	RTS
	MOV.L	@R15+,R14
SUB_1:
	BF	SUB_2
	MOV.L	@(28,R14),R3
	JSR	@R3
	MOV.L	@(32,R14),R14
	JSR	@R14
	MOV	#1,R4
	LDS.L	@R15+,PR
	RTS
	MOV.L	@R15+,R14
SUB_2:
	MOV.L	@(32,R14),R14
	JSR	@R14
	MOV	#1,R4
	LDS.L	@R15+,PR
	RTS
	MOV.L	@R15+,R14
	.ALIGN	4
SUB_TABLE:	.DATA.L	0,0,0,0,0
	.DATA.L	_nl_objput_param
SUB_READER:	.DATA.L	_displaypolygondata_sidx
	.DATA.L	_displaypolygondata_sidx
	.DATA.L	_nlPopMatrix
}

void nlobjput_sub( NLOBJ *obj )
{
	nlobjput_sub_asm( obj );
}

#pragma inline_asm(nlobjput_sub_trnsl_asm)
static void nlobjput_sub_trnsl_asm( NLOBJ *obj, Float trnsl )
{
	MOVA	SUB_TRNSL_TABLE,R0
	MOV.L	R14,@-R15
	STS.L	PR,@-R15
	MOV	R0,R14
	MOV.L	@R4,R0
	CMP/EQ	#0,R0
	MOV.L	@(20,R14),R5
	BF/S	SUB_TRNSL_1
	CMP/EQ	#1,R0
	MOV.L	@(24,R14),R3
	JSR	@R3
	MOV.L	@(32,R14),R14
	JSR	@R14
	MOV	#1,R4
	LDS.L	@R15+,PR
	RTS
	MOV.L	@R15+,R14
SUB_TRNSL_1:
	BF	SUB_TRNSL_2
	MOV.L	@(28,R14),R3
	JSR	@R3
	MOV.L	@(32,R14),R14
	JSR	@R14
	MOV	#1,R4
	LDS.L	@R15+,PR
	RTS
	MOV.L	@R15+,R14
SUB_TRNSL_2:
	MOV.L	@(32,R14),R14
	JSR	@R14
	MOV	#1,R4
	LDS.L	@R15+,PR
	RTS
	MOV.L	@R15+,R14
	.ALIGN	4
SUB_TRNSL_TABLE:	.DATA.L	0,0,0,0,0
	.DATA.L	_nl_objput_param
SUB_TRNSL_READER:	.DATA.L	_displaypolygondata_sidx_trnsl
	.DATA.L	_displaypolygondata_sidx_trnsl
	.DATA.L	_nlPopMatrix
}

void nlobjput_sub_trnsl( NLOBJ *obj, Float trnsl )
{
	nlobjput_sub_trnsl_asm( obj, trnsl );
}

/* the current matrix, with the projection */
void nlMakeModelProjectMatrix_objput( void )
{
	nlPushMatrix( 0 );
	nlMultiMatrixRevOrder8( &nl_cnv_proj_pers );
}

/* the projection, the eye's matrix and the model's */
void nlMakeModelViewProjectMatrix_objput( void )
{
	nlPushMatrix( &nl_cnv_proj_pers );
	nlMultiMatrix( nlMatrixStack[2].matrix );
	nlMultiPushedMatrix();
}
