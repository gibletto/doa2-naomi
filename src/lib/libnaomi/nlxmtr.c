/* nlxmtr: libnaomi's matrices: the current one, kept in the FPU's back bank (XMTRX), and the four
   stacks it is pushed on. What works on XMTRX itself is in assembler (#pragma inline_asm). */
#include "types.h"

#define fabs( x )	_builtin_fabsf( x )

/* a 4x4 matrix: by column and row, or straight through */
typedef union NLMATRIX {
	Float	m[4][4];
	Float	v[16];
} NLMATRIX;

typedef struct NLVECTOR3 {
	Float	x, y, z;
} NLVECTOR3;

/* a plane: a point of it and its normal */
typedef struct NLPLANE {
	NLVECTOR3	pos;
	NLVECTOR3	n;	/* 0c */
} NLPLANE;

typedef struct NLMATRIXENTRY {
	Sint16	num;		/* 00: how many are pushed */
	Sint16	max;		/* 02 */
	NLMATRIX	*base;		/* 04 */
	NLMATRIX	*matrix;	/* 08: where the next goes */
} NLMATRIXENTRY;

#define MODE_CURRENT	0	/* the stack in use: a copy of one of the next */
#define MODE_MODEL	1
#define MODE_VIEW	2
#define MODE_PROJECTION	3

#define MATRIX_MAX	0x7FFF

extern Float nlSin( Sint32 ang );
extern Float nlCos( Sint32 ang );
extern Float nlSinf( Float ang );
extern Float nlCosf( Float ang );
extern Float nlInvertSqrt( Float x );
extern Float nlInnerProduct( NLVECTOR3 *a, NLVECTOR3 *b );
extern void nlOuterProduct( void *a, void *b, void *dst );
extern void nlSubVector3op( NLVECTOR3 *dst, NLVECTOR3 *a, NLVECTOR3 *b );
extern Float nlUnitVector( NLVECTOR3 *v );

void nlCalcPoint( NLVECTOR3 *src, NLVECTOR3 *dst );
void nlCalcVector( NLVECTOR3 *src, NLVECTOR3 *dst );
NLMATRIX *nlGetMatrix( NLMATRIX *m );
Float nlLUDecomp( NLMATRIX *m, Sint8 *pivot );
void nlLoadMatrix( NLMATRIX *m );
void nlLoadMatrix8( NLMATRIX *m );
void nlMultiMatrix( NLMATRIX *m );
NLMATRIX *nlPushMatrix( NLMATRIX *m );
void nlRotateAxe( NLVECTOR3 *axis, Sint32 ang );
void nlRotateAxeSC( NLVECTOR3 *axis, Float s, Float c );
void nlRotateXSC( Float s, Float c );
void nlRotateYSC( Float s, Float c );
void nlRotateAZ( Sint32 ang );
void nlTranslate( Float x, Float y, Float z );
void nlTranslateNV( NLVECTOR3 *v );
void nlTranslateV( NLVECTOR3 *v );
void nlUnitMatrix( void );

/* the unit matrix; nothing reads it */
NLMATRIX nl_unit_matrix_ = {
	{ 1.0f, 0.0f, 0.0f, 0.0f },
	{ 0.0f, 1.0f, 0.0f, 0.0f },
	{ 0.0f, 0.0f, 1.0f, 0.0f },
	{ 0.0f, 0.0f, 0.0f, 1.0f }
};

Sint8 nlCurrentMatrixMode;
NLMATRIXENTRY nlMatrixStack[4];
NLMATRIX nlViewMatrices[3];
NLMATRIX nlProjectionMatrices[3];

#pragma inline_asm(nlAddMatrix_asm)
static void nlAddMatrix_asm( NLMATRIX *m )
{
	FRCHG
	FLDS	FR15,FPUL
	FMOV.S	@R4+,FR15
	FADD	FR15,FR0
	FMOV.S	@R4+,FR15
	FADD	FR15,FR1
	FMOV.S	@R4+,FR15
	FADD	FR15,FR2
	FMOV.S	@R4+,FR15
	FADD	FR15,FR3
	FMOV.S	@R4+,FR15
	FADD	FR15,FR4
	FMOV.S	@R4+,FR15
	FADD	FR15,FR5
	FMOV.S	@R4+,FR15
	FADD	FR15,FR6
	FMOV.S	@R4+,FR15
	FADD	FR15,FR7
	FMOV.S	@R4+,FR15
	FADD	FR15,FR8
	FMOV.S	@R4+,FR15
	FADD	FR15,FR9
	FMOV.S	@R4+,FR15
	FADD	FR15,FR10
	FMOV.S	@R4+,FR15
	FADD	FR15,FR11
	FMOV.S	@R4+,FR15
	FADD	FR15,FR12
	FMOV.S	@R4+,FR15
	FADD	FR15,FR13
	FMOV.S	@R4+,FR15
	FADD	FR15,FR14
	FSTS	FPUL,FR15
	FLDS	FR0,FPUL
	FMOV.S	@R4+,FR0
	FADD	FR0,FR15
	FSTS	FPUL,FR0
	FRCHG
}

void nlAddMatrix( NLMATRIX *m )
{
	nlAddMatrix_asm( m );
}

#pragma inline_asm(nlCalcPoint4_asm)
static void nlCalcPoint4_asm( NLVECTOR3 *src, Float *dst )
{
	FMOV.S	@R4+,FR4
	FMOV.S	@R4+,FR5
	FMOV.S	@R4+,FR6
	FLDI1	FR7
	FTRV	XMTRX,FV4
	ADD	#16,R5
	FMOV.S	FR7,@-R5
	FMOV.S	FR6,@-R5
	FMOV.S	FR5,@-R5
	FMOV.S	FR4,@-R5
}

void nlCalcPoint4( NLVECTOR3 *src, Float *dst )
{
	nlCalcPoint4_asm( src, dst );
}

#pragma inline_asm(nlCalcPoint44_asm)
static void nlCalcPoint44_asm( Float *src, Float *dst )
{
	FMOV.S	@R4+,FR4
	FMOV.S	@R4+,FR5
	FMOV.S	@R4+,FR6
	FMOV.S	@R4+,FR7
	FTRV	XMTRX,FV4
	ADD	#16,R5
	FMOV.S	FR7,@-R5
	FMOV.S	FR6,@-R5
	FMOV.S	FR5,@-R5
	FMOV.S	FR4,@-R5
}

void nlCalcPoint44( Float *src, Float *dst )
{
	nlCalcPoint44_asm( src, dst );
}

#pragma inline_asm(nlCalcPoint_asm)
static void nlCalcPoint_asm( NLVECTOR3 *src, NLVECTOR3 *dst )
{
	FMOV.S	@R4+,FR4
	FMOV.S	@R4+,FR5
	FMOV.S	@R4+,FR6
	FLDI1	FR7
	FTRV	XMTRX,FV4
	ADD	#12,R5
	FMOV.S	FR6,@-R5
	FMOV.S	FR5,@-R5
	FMOV.S	FR4,@-R5
}

void nlCalcPoint( NLVECTOR3 *src, NLVECTOR3 *dst )
{
	nlCalcPoint_asm( src, dst );
}

void nlCalcPoints( NLVECTOR3 *src, NLVECTOR3 *dst, Sint32 num )
{
	while( --num >= 0 ){
		nlCalcPoint( src++, dst++ );
	}
}

#pragma inline_asm(nlCalcVector_asm)
static void nlCalcVector_asm( NLVECTOR3 *src, NLVECTOR3 *dst )
{
	FMOV.S	@R4+,FR4
	FMOV.S	@R4+,FR5
	FMOV.S	@R4+,FR6
	FLDI0	FR7
	FTRV	XMTRX,FV4
	ADD	#12,R5
	FMOV.S	FR6,@-R5
	FMOV.S	FR5,@-R5
	FMOV.S	FR4,@-R5
}

void nlCalcVector( NLVECTOR3 *src, NLVECTOR3 *dst )
{
	nlCalcVector_asm( src, dst );
}

void nlCalcVectors( NLVECTOR3 *src, NLVECTOR3 *dst, Sint32 num )
{
	while( --num >= 0 ){
		nlCalcVector( src++, dst++ );
	}
}

/* empties the stack; the current matrix becomes its first */
void nlClearMatrix( void )
{
	nlGetMatrix( 0 );
	nlMatrixStack[MODE_CURRENT].matrix = nlMatrixStack[MODE_CURRENT].base;
	nlMatrixStack[MODE_CURRENT].num = 0;
	nlLoadMatrix( 0 );
}

/* for either, 0 is the current matrix */
void nlCopyMatrix( NLMATRIX *dst, NLMATRIX *src )
{
	Float	*d, *s;
	Sint32	i;

	if( dst == 0 ){
		if( src == 0 ) return;
		nlLoadMatrix( src );
		return;
	}
	if( src == 0 ){
		nlGetMatrix( dst );
		return;
	}
	d = ( Float * )dst;
	s = ( Float * )src;
	for( i = 0; i < 16; i++ ){
		*d++ = *s++;
	}
}

Float nlDetMatrix( NLMATRIX *m )
{
	Sint8	pivot[4];
	NLMATRIX	work;

	nlCopyMatrix( &work, m );
	return nlLUDecomp( &work, pivot );
}

/* inverts the current matrix, whose axes are at right angles */
#pragma inline_asm(nlFastInvertMatrix_asm)
static void nlFastInvertMatrix_asm( void )
{
	FRCHG
	FIPR	FV12,FV0
	FIPR	FV12,FV4
	FIPR	FV12,FV8
	FMOV	FR3,FR12
	FSUB	FR3,FR3
	FMOV	FR7,FR13
	FSUB	FR7,FR7
	FMOV	FR11,FR14
	FSUB	FR11,FR11
	FIPR	FV0,FV0
	FNEG	FR12
	FIPR	FV4,FV4
	FNEG	FR13
	FIPR	FV8,FV8
	FNEG	FR14
	.DATA.W	H'F37D	; FSRRA FR3
	.DATA.W	H'F77D	; FSRRA FR7
	.DATA.W	H'FB7D	; FSRRA FR11
	FMUL	FR3,FR1
	FMUL	FR7,FR4
	FMUL	FR3,FR2
	FLDS	FR1,FPUL
	FMUL	FR11,FR8
	FMOV	FR4,FR1
	FMUL	FR7,FR6
	FSTS	FPUL,FR4
	FMUL	FR11,FR9
	FLDS	FR2,FPUL
	FMUL	FR3,FR0
	FMOV	FR8,FR2
	FMUL	FR7,FR5
	FSTS	FPUL,FR8
	FMUL	FR11,FR10
	FLDS	FR6,FPUL
	FMUL	FR3,FR12
	FMOV	FR9,FR6
	FMUL	FR7,FR13
	FSTS	FPUL,FR9
	FMUL	FR11,FR14
	FLDI0	FR3
	FSUB	FR7,FR7
	FLDI0	FR11
	FRCHG
}

void nlFastInvertMatrix( void )
{
	nlFastInvertMatrix_asm();
}

#pragma inline_asm(get_matrix(size=40))
static NLMATRIX *get_matrix( NLMATRIX *m )
{
	ADD	#64,R4
	FRCHG
	FMOV.S	FR15,@-R4
	FMOV.S	FR14,@-R4
	FMOV.S	FR13,@-R4
	FMOV.S	FR12,@-R4
	FMOV.S	FR11,@-R4
	FMOV.S	FR10,@-R4
	FMOV.S	FR9,@-R4
	FMOV.S	FR8,@-R4
	FMOV.S	FR7,@-R4
	FMOV.S	FR6,@-R4
	FMOV.S	FR5,@-R4
	FMOV.S	FR4,@-R4
	FMOV.S	FR3,@-R4
	FMOV.S	FR2,@-R4
	FMOV.S	FR1,@-R4
	FMOV.S	FR0,@-R4
	FRCHG
	MOV	R4,R0
}

NLMATRIX *nlGetMatrix( NLMATRIX *m )
{
	if( m == 0 ) m = nlMatrixStack[MODE_CURRENT].matrix;
	return get_matrix( m );
}

#pragma inline_asm(get_matrix33)
static Float *get_matrix33( Float *m )
{
	ADD	#36,R4
	FRCHG
	FMOV.S	FR10,@-R4
	FMOV.S	FR9,@-R4
	FMOV.S	FR8,@-R4
	FMOV.S	FR6,@-R4
	FMOV.S	FR5,@-R4
	FMOV.S	FR4,@-R4
	FMOV.S	FR2,@-R4
	FMOV.S	FR1,@-R4
	FMOV.S	FR0,@-R4
	FRCHG
	MOV	R4,R0
}

Float *nlGetMatrix33( Float *m )
{
	if( m == 0 ) return 0;
	return get_matrix33( m );
}

#pragma inline_asm(get_matrix33on44)
static Float *get_matrix33on44( Float *m )
{
	ADD	#44,R4
	FRCHG
	FMOV.S	FR10,@-R4
	FMOV.S	FR9,@-R4
	FMOV.S	FR8,@-R4
	ADD	#-4,R4
	FMOV.S	FR6,@-R4
	FMOV.S	FR5,@-R4
	FMOV.S	FR4,@-R4
	ADD	#-4,R4
	FMOV.S	FR2,@-R4
	FMOV.S	FR1,@-R4
	FMOV.S	FR0,@-R4
	FRCHG
	MOV	R4,R0
}

Float *nlGetMatrix33on44( Float *m )
{
	if( m == 0 ) return 0;
	return get_matrix33on44( m );
}

#pragma inline_asm(get_matrix34)
static Float *get_matrix34( Float *m )
{
	ADD	#48,R4
	FRCHG
	FMOV.S	FR14,@-R4
	FMOV.S	FR13,@-R4
	FMOV.S	FR12,@-R4
	FMOV.S	FR10,@-R4
	FMOV.S	FR9,@-R4
	FMOV.S	FR8,@-R4
	FMOV.S	FR6,@-R4
	FMOV.S	FR5,@-R4
	FMOV.S	FR4,@-R4
	FMOV.S	FR2,@-R4
	FMOV.S	FR1,@-R4
	FMOV.S	FR0,@-R4
	FRCHG
	MOV	R4,R0
}

Float *nlGetMatrix34( Float *m )
{
	if( m == 0 ) return 0;
	return get_matrix34( m );
}

#pragma inline_asm(get_matrix8)
static NLMATRIX *get_matrix8( NLMATRIX *m )
{
	ADD	#64,R4
	FSCHG
	FMOV	XD14,@-R4
	FMOV	XD12,@-R4
	FMOV	XD10,@-R4
	FMOV	XD8,@-R4
	FMOV	XD6,@-R4
	FMOV	XD4,@-R4
	FMOV	XD2,@-R4
	FMOV	XD0,@-R4
	FSCHG
	MOV	R4,R0
}

NLMATRIX *nlGetMatrix8( NLMATRIX *m )
{
	if( m == 0 ) m = nlMatrixStack[MODE_CURRENT].matrix;
	return get_matrix8( m );
}

/* the matrix that turns normals: each axis is the outer product of the other two */
void nlGetNormalCalcMatrix( NLMATRIX *m )
{
	NLMATRIX	work;
	NLMATRIX	*orig;

	orig = m;
	if( m == 0 ){
		m = nlGetMatrix( 0 );
		nlGetMatrix( &work );
	}else{
		nlCopyMatrix( &work, m );
	}
	nlOuterProduct( &m->v[4], &m->v[8], &work.v[0] );
	nlOuterProduct( &m->v[8], &m->v[0], &work.v[4] );
	nlOuterProduct( &m->v[0], &m->v[4], &work.v[8] );
	if( orig == 0 ){
		nlLoadMatrix( &work );
	}else{
		nlCopyMatrix( m, &work );
	}
}

/* the matrix last pushed, which stays there */
void nlGetPushedMatrix( NLMATRIX *m )
{
	NLMATRIX	*top = nlMatrixStack[MODE_CURRENT].matrix - 1;

	if( m == 0 ){
		nlLoadMatrix8( top );
	}else{
		nlCopyMatrix( m, top );
	}
}

#pragma inline_asm(nlGetTranslate_asm)
static void nlGetTranslate_asm( NLVECTOR3 *v )
{
	ADD	#12,R4
	FRCHG
	FMOV.S	FR14,@-R4
	FMOV.S	FR13,@-R4
	FMOV.S	FR12,@-R4
	FRCHG
}

void nlGetTranslate( NLVECTOR3 *v )
{
	nlGetTranslate_asm( v );
}

/* a stack in num matrices at mem, one fewer if mem isn't on a cache line */
static NLMATRIX *init_stack( NLMATRIXENTRY *stack, NLMATRIX *mem, Sint32 num )
{
	NLMATRIX	*p;

	p = ( NLMATRIX * )( ( ( Sint32 )mem + 31 ) & ~31 );
	if( mem != p ) num--;
	if( num > MATRIX_MAX ) num = MATRIX_MAX;
	stack->max = num;
	stack->num = 0;
	stack->base = stack->matrix = p;
	nlUnitMatrix();
	nlGetMatrix( stack->matrix );
	return stack->base;
}

NLMATRIX *nlInitMatrix( NLMATRIX *mem, Sint32 num )
{
	NLMATRIX	*base;

	init_stack( &nlMatrixStack[MODE_VIEW], nlViewMatrices, 3 );
	init_stack( &nlMatrixStack[MODE_PROJECTION], nlProjectionMatrices, 3 );
	base = init_stack( &nlMatrixStack[MODE_MODEL], mem, num + 1 );
	nlCurrentMatrixMode = MODE_MODEL;
	nlMatrixStack[MODE_CURRENT] = nlMatrixStack[MODE_MODEL];
	return base;
}

/* any matrix, by its LU parts; returns its determinant. At 0 it stops, and m may be partly split */
Float nlInvertMatrix( NLMATRIX *m )
{
	Sint8	pivot[4];
	NLMATRIX	inv;
	NLMATRIX	*orig;
	Sint8	i, j, k, p;
	Float	det, sum;

	orig = m;
	if( m == 0 ) m = nlGetMatrix( 0 );
	det = nlLUDecomp( m, pivot );
	if( det == 0.0f ) goto end;
	for( k = 0; ; ){
		for( i = 0; ; ){
			p = pivot[i];
			sum = ( Float )( p == k );
			for( j = 0; j < i; j++ ){
				sum -= m->m[p][j] * inv.m[j][k];
			}
			inv.m[i][k] = sum;
			i++;
			if( i >= 4 ) break;
		}
		i = 3;
		do{
			sum = inv.m[i][k];
			p = pivot[i];
			for( j = i + 1; j < 4; j++ ){
				sum -= m->m[p][j] * inv.m[j][k];
			}
			inv.m[i][k] = sum / m->m[p][i];
			i--;
		}while( i >= 0 );
		k++;
		if( k >= 4 ) break;
	}
	nlCopyMatrix( m, &inv );
	if( orig == 0 ) nlLoadMatrix( m );
end:
	return det;
}

#pragma inline_asm(load_matrix33)
static void load_matrix33( Float *m )
{
	FRCHG
	FMOV.S	@R4+,FR0
	FMOV.S	@R4+,FR1
	FMOV.S	@R4+,FR2
	FMOV.S	@R4+,FR4
	FMOV.S	@R4+,FR5
	FMOV.S	@R4+,FR6
	FMOV.S	@R4+,FR8
	FMOV.S	@R4+,FR9
	FMOV.S	@R4+,FR10
	FLDI0	FR3
	FLDI0	FR7
	FLDI0	FR11
	FRCHG
}

void nlLoadMatrix33( Float *m )
{
	if( m == 0 ) return;
	load_matrix33( m );
}

#pragma inline_asm(load_matrix33on44)
static void load_matrix33on44( Float *m )
{
	FRCHG
	FMOV.S	@R4+,FR0
	FMOV.S	@R4+,FR1
	FMOV.S	@R4,FR2
	ADD	#8,R4
	FMOV.S	@R4+,FR4
	FMOV.S	@R4+,FR5
	FMOV.S	@R4,FR6
	ADD	#8,R4
	FMOV.S	@R4+,FR8
	FMOV.S	@R4+,FR9
	FMOV.S	@R4,FR10
	FLDI0	FR3
	FLDI0	FR7
	FLDI0	FR11
	FRCHG
}

void nlLoadMatrix33on44( Float *m )
{
	if( m == 0 ) return;
	load_matrix33on44( m );
}

#pragma inline_asm(load_matrix34)
static void load_matrix34( Float *m )
{
	FRCHG
	FMOV.S	@R4+,FR0
	FMOV.S	@R4+,FR1
	FMOV.S	@R4+,FR2
	FMOV.S	@R4+,FR4
	FMOV.S	@R4+,FR5
	FMOV.S	@R4+,FR6
	FMOV.S	@R4+,FR8
	FMOV.S	@R4+,FR9
	FMOV.S	@R4+,FR10
	FMOV.S	@R4+,FR12
	FMOV.S	@R4+,FR13
	FMOV.S	@R4+,FR14
	FLDI0	FR3
	FLDI0	FR7
	FLDI0	FR11
	FLDI1	FR15
	FRCHG
}

void nlLoadMatrix34( Float *m )
{
	if( m == 0 ) return;
	load_matrix34( m );
}

/* looks from one point at another, turned round the line between them */
void nlLookAt( NLVECTOR3 *from, NLVECTOR3 *to, Uint32 roll )
{
	NLVECTOR3	v;
	Float	inv_xz, inv;

	roll &= 0xFFFF;
	if( roll != 0 ) nlRotateAZ( roll );
	v.x = to->x - from->x;
	v.y = to->y - from->y;
	v.z = to->z - from->z;
	inv = v.x * v.x + v.z * v.z;
	inv_xz = nlInvertSqrt( inv );
	inv = nlInvertSqrt( inv + v.y * v.y );
	nlRotateXSC( -( v.y * inv ), inv / inv_xz );
	nlRotateYSC( v.x * inv_xz, -( v.z * inv_xz ) );
	nlTranslateNV( from );
}

/* the same with the way up given, and z going away from the eye */
void nlLookAtUp_L( NLVECTOR3 *from, NLVECTOR3 *to, NLVECTOR3 *up )
{
	NLMATRIX	m;
	NLVECTOR3	x, y, z;

	nlSubVector3op( &z, to, from );
	nlOuterProduct( up, &z, &x );
	nlOuterProduct( &z, &x, &y );
	nlUnitVector( &x );
	nlUnitVector( &y );
	nlUnitVector( &z );
	m.v[0] = x.x;
	m.v[4] = x.y;
	m.v[8] = x.z;
	m.v[12] = 0.0f;
	m.v[1] = y.x;
	m.v[5] = y.y;
	m.v[9] = y.z;
	m.v[13] = 0.0f;
	m.v[2] = z.x;
	m.v[6] = z.y;
	m.v[10] = z.z;
	m.v[14] = 0.0f;
	m.v[3] = 0.0f;
	m.v[7] = 0.0f;
	m.v[11] = 0.0f;
	m.v[15] = 1.0f;
	nlMultiMatrix( &m );
	nlTranslateNV( from );
}

void nlLookAtUp( NLVECTOR3 *from, NLVECTOR3 *to, NLVECTOR3 *up )
{
	NLMATRIX	m;
	NLVECTOR3	x, y, z;

	z.x = from->x - to->x;
	z.y = from->y - to->y;
	z.z = from->z - to->z;
	nlOuterProduct( up, &z, &x );
	nlOuterProduct( &z, &x, &y );
	nlUnitVector( &x );
	nlUnitVector( &y );
	nlUnitVector( &z );
	m.v[0] = x.x;
	m.v[4] = x.y;
	m.v[8] = x.z;
	m.v[12] = 0.0f;
	m.v[1] = y.x;
	m.v[5] = y.y;
	m.v[9] = y.z;
	m.v[13] = 0.0f;
	m.v[2] = z.x;
	m.v[6] = z.y;
	m.v[10] = z.z;
	m.v[14] = 0.0f;
	m.v[3] = 0.0f;
	m.v[7] = 0.0f;
	m.v[11] = 0.0f;
	m.v[15] = 1.0f;
	nlMultiMatrix( &m );
	nlTranslateNV( from );
}

#pragma inline_asm(load_matrix)
static void load_matrix( NLMATRIX *m )
{
	FRCHG
	FMOV.S	@R4+,FR0
	FMOV.S	@R4+,FR1
	FMOV.S	@R4+,FR2
	FMOV.S	@R4+,FR3
	FMOV.S	@R4+,FR4
	FMOV.S	@R4+,FR5
	FMOV.S	@R4+,FR6
	FMOV.S	@R4+,FR7
	FMOV.S	@R4+,FR8
	FMOV.S	@R4+,FR9
	FMOV.S	@R4+,FR10
	FMOV.S	@R4+,FR11
	FMOV.S	@R4+,FR12
	FMOV.S	@R4+,FR13
	FMOV.S	@R4+,FR14
	FMOV.S	@R4+,FR15
	RTS
	FRCHG
}

void nlLoadMatrix( NLMATRIX *m )
{
	if( m == 0 ) m = nlMatrixStack[MODE_CURRENT].matrix;
	load_matrix( m );
}

#pragma inline_asm(load_matrix8)
static void load_matrix8( NLMATRIX *m )
{
	FSCHG
	FMOV	@R4+,XD0
	FMOV	@R4+,XD2
	FMOV	@R4+,XD4
	FMOV	@R4+,XD6
	FMOV	@R4+,XD8
	FMOV	@R4+,XD10
	FMOV	@R4+,XD12
	FMOV	@R4+,XD14
	FSCHG
}

void nlLoadMatrix8( NLMATRIX *m )
{
	if( m == 0 ) m = nlMatrixStack[MODE_CURRENT].matrix;
	load_matrix8( m );
}

/* splits a matrix in place into its lower and upper parts, rows picked by scaled pivots; returns
   its determinant, or stops at 0 */
Float nlLUDecomp( NLMATRIX *m, Sint8 *pivot )
{
	Float	scale[4];
	NLMATRIX	*orig;
	Sint32	i, j, k, p, q;
	Float	det, t, max;

	orig = m;
	if( m == 0 ) m = nlGetMatrix( 0 );
	det = 0.0f;
	for( k = 0; k < 4; k++ ){
		pivot[k] = k;
		max = 0.0f;
		for( j = 0; j < 4; j++ ){
			t = fabs( m->m[k][j] );
			if( t > max ) max = t;
		}
		if( max == 0.0f ) goto end;
		scale[k] = 1.0f / max;
	}
	det = 1.0f;
	for( k = 0; k < 4; k++ ){
		t = -1.0f;
		for( i = k; i < 4; i++ ){
			p = pivot[i];
			max = fabs( m->m[p][k] ) * scale[p];
			if( max > t ){
				t = max;
				j = i;
			}
		}
		q = pivot[j];
		if( j != k ){
			pivot[j] = pivot[k];
			pivot[k] = q;
			det = -det;
		}
		max = m->m[q][k];
		det *= max;
		if( max == 0.0f ) goto end;
		for( i = k + 1; i < 4; i++ ){
			p = pivot[i];
			t = m->m[p][k] /= max;
			for( j = k + 1; j < 4; j++ ){
				m->m[p][j] -= t * m->m[q][j];
			}
		}
	}
	if( orig == 0 ) nlLoadMatrix( m );
end:
	return det;
}

/* the reflection in a plane */
void nlMirrorDouble( NLPLANE *plane )
{
	NLMATRIX	m;
	Float	d;

	m.v[0] = 1.0f - plane->n.x * plane->n.x * 2.0f;
	m.v[5] = 1.0f - plane->n.y * plane->n.y * 2.0f;
	m.v[10] = 1.0f - plane->n.z * plane->n.z * 2.0f;
	m.v[1] = m.v[4] = -( plane->n.x * plane->n.y * 2.0f );
	m.v[2] = m.v[8] = -( plane->n.x * plane->n.z * 2.0f );
	m.v[6] = m.v[9] = -( plane->n.y * plane->n.z * 2.0f );
	d = nlInnerProduct( &plane->pos, &plane->n );
	d += d;
	m.v[12] = d * plane->n.x;
	m.v[13] = d * plane->n.y;
	m.v[14] = d * plane->n.z;
	m.v[3] = 0.0f;
	m.v[7] = 0.0f;
	m.v[11] = 0.0f;
	m.v[15] = 1.0f;
	nlMultiMatrix( &m );
}

/* changes stack: the one in use goes back to its place, with the current matrix */
void nlMatrixMode( Sint32 mode )
{
	nlGetMatrix( 0 );
	nlMatrixStack[nlCurrentMatrixMode] = nlMatrixStack[MODE_CURRENT];
	nlCurrentMatrixMode = mode;
	nlMatrixStack[MODE_CURRENT] = nlMatrixStack[nlCurrentMatrixMode];
	nlLoadMatrix( nlMatrixStack[MODE_CURRENT].matrix );
}

#pragma inline_asm(nlMultiMatrix_asm(size=60))
static void nlMultiMatrix_asm( NLMATRIX *m )
{
	FMOV.S	FR15,@-R15
	FMOV.S	FR14,@-R15
	FMOV.S	FR13,@-R15
	FLDS	FR12,FPUL
	FMOV.S	@R4+,FR0
	FMOV.S	@R4+,FR1
	FMOV.S	@R4+,FR2
	FMOV.S	@R4+,FR3
	FMOV.S	@R4+,FR4
	FMOV.S	@R4+,FR5
	FMOV.S	@R4+,FR6
	FTRV	XMTRX,FV0
	FMOV.S	@R4+,FR7
	FMOV.S	@R4+,FR8
	FMOV.S	@R4+,FR9
	FMOV.S	@R4+,FR10
	FTRV	XMTRX,FV4
	FMOV.S	@R4+,FR11
	FMOV.S	@R4+,FR12
	FMOV.S	@R4+,FR13
	FMOV.S	@R4+,FR14
	FTRV	XMTRX,FV8
	FMOV.S	@R4+,FR15
	FTRV	XMTRX,FV12
	FRCHG
	FSTS	FPUL,FR12
	FMOV.S	@R15+,FR13
	FMOV.S	@R15+,FR14
	RTS
	FMOV.S	@R15+,FR15
}

void nlMultiMatrix( NLMATRIX *m )
{
	nlMultiMatrix_asm( m );
}

#pragma inline_asm(nlMultiMatrix8_asm)
static void nlMultiMatrix8_asm( NLMATRIX *m )
{
	FMOV.S	FR15,@-R15
	FMOV.S	FR14,@-R15
	FMOV.S	FR13,@-R15
	FMOV.S	FR12,@-R15
	FSCHG
	FMOV	@R4+,DR0
	FMOV	@R4+,DR2
	FMOV	@R4+,DR4
	FMOV	@R4+,DR6
	FTRV	XMTRX,FV0
	FMOV	@R4+,DR8
	FMOV	@R4+,DR10
	FTRV	XMTRX,FV4
	FMOV	@R4+,DR12
	FMOV	@R4+,DR14
	FTRV	XMTRX,FV8
	FTRV	XMTRX,FV12
	FSCHG
	FRCHG
	FMOV.S	@R15+,FR12
	FMOV.S	@R15+,FR13
	FMOV.S	@R15+,FR14
	FMOV.S	@R15+,FR15
	NOP
}

void nlMultiMatrix8( NLMATRIX *m )
{
	nlMultiMatrix8_asm( m );
}

#pragma inline_asm(nlMultiMatrixRevOrder8_asm)
static void nlMultiMatrixRevOrder8_asm( NLMATRIX *m )
{
	FMOV.S	FR15,@-R15
	FMOV.S	FR14,@-R15
	FMOV.S	FR13,@-R15
	FMOV.S	FR12,@-R15
	FSCHG
	FMOV	@R4+,DR0
	FMOV	@R4+,DR2
	FMOV	@R4+,DR4
	FMOV	@R4+,DR6
	FMOV	@R4+,DR8
	FMOV	@R4+,DR10
	FMOV	@R4+,DR12
	FMOV	@R4+,DR14
	FRCHG
	FSCHG
	FTRV	XMTRX,FV0
	FTRV	XMTRX,FV4
	FTRV	XMTRX,FV8
	FTRV	XMTRX,FV12
	FRCHG
	FMOV.S	@R15+,FR12
	FMOV.S	@R15+,FR13
	FMOV.S	@R15+,FR14
	FMOV.S	@R15+,FR15
}

void nlMultiMatrixRevOrder8( NLMATRIX *m )
{
	nlMultiMatrixRevOrder8_asm( m );
}

#pragma inline_asm(nlMultiMatrixRevOrder_asm)
static void nlMultiMatrixRevOrder_asm( NLMATRIX *m )
{
	FMOV.S	FR15,@-R15
	FMOV.S	FR14,@-R15
	FMOV.S	FR13,@-R15
	FMOV.S	FR12,@-R15
	FMOV.S	@R4+,FR0
	FMOV.S	@R4+,FR1
	FMOV.S	@R4+,FR2
	FMOV.S	@R4+,FR3
	FMOV.S	@R4+,FR4
	FMOV.S	@R4+,FR5
	FMOV.S	@R4+,FR6
	FMOV.S	@R4+,FR7
	FMOV.S	@R4+,FR8
	FMOV.S	@R4+,FR9
	FMOV.S	@R4+,FR10
	FMOV.S	@R4+,FR11
	FMOV.S	@R4+,FR12
	FMOV.S	@R4+,FR13
	FMOV.S	@R4+,FR14
	FMOV.S	@R4+,FR15
	FRCHG
	FTRV	XMTRX,FV0
	FTRV	XMTRX,FV4
	FTRV	XMTRX,FV8
	FTRV	XMTRX,FV12
	FRCHG
	FMOV.S	@R15+,FR12
	FMOV.S	@R15+,FR13
	FMOV.S	@R15+,FR14
	FMOV.S	@R15+,FR15
}

void nlMultiMatrixRevOrder( NLMATRIX *m )
{
	nlMultiMatrixRevOrder_asm( m );
}

void nlMultiPushedMatrix( void )
{
	nlMultiMatrix8( nlMatrixStack[MODE_CURRENT].matrix - 1 );
}

void nlMultiViewMatrix( void )
{
	nlMultiMatrixRevOrder( nlMatrixStack[MODE_VIEW].matrix );
}

void nlPushMultiViewMatrix( void )
{
	nlPushMatrix( nlMatrixStack[MODE_VIEW].matrix );
	nlMultiPushedMatrix();
}

NLMATRIX *nlPushViewMatrix( void )
{
	return nlPushMatrix( nlMatrixStack[MODE_VIEW].matrix );
}

/* flattens on a plane along its normal */
void nlParallelProj( NLPLANE *plane )
{
	NLMATRIX	m;
	Float	d;

	m.v[0] = 1.0f - plane->n.x * plane->n.x;
	m.v[5] = 1.0f - plane->n.y * plane->n.y;
	m.v[10] = 1.0f - plane->n.z * plane->n.z;
	m.v[1] = m.v[4] = -( plane->n.x * plane->n.y );
	m.v[2] = m.v[8] = -( plane->n.x * plane->n.z );
	m.v[6] = m.v[9] = -( plane->n.y * plane->n.z );
	d = nlInnerProduct( &plane->pos, &plane->n );
	m.v[12] = d * plane->n.x;
	m.v[13] = d * plane->n.y;
	m.v[14] = d * plane->n.z;
	m.v[3] = 0.0f;
	m.v[7] = 0.0f;
	m.v[11] = 0.0f;
	m.v[15] = 1.0f;
	nlMultiMatrix( &m );
}

/* flattens on a plane along the line from one point to another */
void nlPerspectiveProj( NLPLANE *plane, NLVECTOR3 *from, NLVECTOR3 *to )
{
	NLMATRIX	m;
	NLVECTOR3	v;
	Float	t, n;

	v.x = to->x - from->x;
	v.y = to->y - from->y;
	v.z = to->z - from->z;
	t = 1.0f / ( plane->n.x * v.x + plane->n.y * v.y + plane->n.z * v.z );
	n = plane->n.x * t;
	m.v[0] = 1.0f - v.x * n;
	m.v[1] = -( v.y * n );
	m.v[2] = -( v.z * n );
	n = plane->n.y * t;
	m.v[4] = -( v.x * n );
	m.v[5] = 1.0f - v.y * n;
	m.v[6] = -( v.z * n );
	n = plane->n.z * t;
	m.v[8] = -( v.x * n );
	m.v[9] = -( v.y * n );
	m.v[10] = 1.0f - v.z * n;
	n = nlInnerProduct( &plane->pos, &plane->n ) * t;
	m.v[12] = v.x * n;
	m.v[13] = v.y * n;
	m.v[14] = v.z * n;
	m.v[3] = 0.0f;
	m.v[7] = 0.0f;
	m.v[11] = 0.0f;
	m.v[15] = 1.0f;
	nlMultiMatrix( &m );
	nlTranslateV( from );
}

/* drops num matrices off the stack (at least one); the current one stays */
#pragma inline_asm(dec_matrix)
static Sint32 dec_matrix( Sint32 num, NLMATRIXENTRY *stack )
{
	CMP/PL	R4
	MOV.W	@R5+,R6
	BT	?L1
	MOV	#1,R4
?L1:
	MOV.W	@R5,R2
	ADD	#-2,R5
	CMP/GE	R4,R6
	SUB	R4,R6
	BT	?L2
	MOV	#0,R6
?L2:
	MOVT	R0
	MOV.L	@(4,R5),R7
	MOV	R6,R4
	SHLL8	R4
	CMP/GE	R2,R6
	SHLR2	R4
	MOV.W	R6,@R5
	ADD	R4,R7
	BT	?L3
	MOV.L	R7,@(8,R5)
?L3:
}

Sint32 nlDecMatrixPtr( Sint32 num )
{
	return dec_matrix( num, nlMatrixStack );
}

/* the same, and the last one dropped becomes the current one */
#pragma inline_asm(nlPopMatrix_asm)
static Sint32 nlPopMatrix_asm( Sint32 num )
{
	MOV.L	?POOL,R3
	CMP/PL	R4
	BT	?L1
	MOV	#1,R4
?L1:
	MOV.W	@R3+,R6
	FSCHG
	MOV.W	@R3,R2
	ADD	#-2,R3
	CMP/GE	R4,R6
	SUB	R4,R6
	BT	?L2
	MOV	#0,R6
?L2:
	MOVT	R0
	MOV.L	@(4,R3),R7
	MOV	R6,R4
	SHLL8	R4
	CMP/GE	R2,R6
	SHLR2	R4
	MOV.W	R6,@R3
	ADD	R4,R7
	BT	?L3
	MOV.L	R7,@(8,R3)
?L3:
	FMOV	@R7+,XD0
	FMOV	@R7+,XD2
	FMOV	@R7+,XD4
	FMOV	@R7+,XD6
	FMOV	@R7+,XD8
	FMOV	@R7+,XD10
	FMOV	@R7+,XD12
	FMOV	@R7+,XD14
	RTS
	FSCHG
?POOL:	.DATA.L	_nlMatrixStack
}

Sint32 nlPopMatrix( Sint32 num )
{
	return nlPopMatrix_asm( num );
}

/* pushes the current matrix, and loads another unless it is 0 */
#pragma inline_asm(nlPushMatrix_asm)
static NLMATRIX *nlPushMatrix_asm( NLMATRIX *m )
{
	MOV.L	?POOL,R3
	FRCHG
	FSCHG
	MOV.L	@(8,R3),R1
	MOV.L	@R3,R2
	MOV	R1,R7
	ADD	#64,R1
	FMOV	DR14,@-R1
	EXTS.W	R2,R6
	FMOV	DR12,@-R1
	SWAP.W	R2,R2
	FMOV	DR10,@-R1
	EXTS.W	R2,R2
	FMOV	DR8,@-R1
	CMP/GT	R6,R2
	FMOV	DR6,@-R1
	MOVT	R0
	FMOV	DR4,@-R1
	ADD	#1,R6
	FMOV	DR2,@-R1
	ADD	#64,R7
	FMOV	DR0,@-R1
	BF/S	?L1
	MOV.L	R7,@(8,R3)
?L1:
	TST	R4,R4
	BF/S	?L2
	MOV.W	R6,@R3
	FSCHG
	RTS
	FRCHG
?POOL:	.DATA.L	_nlMatrixStack
?L2:
	MOV	#4,R1
	PREF	@R4
	TST	R1,R4
	BT	?L3
	FSCHG
	FMOV	@R4+,DR0
	FMOV	@R4+,XD0
	FMOV	@R4+,DR2
	FMOV	@R4+,XD2
	FMOV	@R4+,DR4
	FMOV	@R4+,XD4
	FMOV	@R4+,DR6
	FMOV	@R4+,XD6
	FMOV	@R4+,DR8
	FMOV	@R4+,XD8
	FMOV	@R4+,DR10
	FMOV	@R4+,XD10
	FMOV	@R4+,DR12
	FMOV	@R4+,XD12
	FMOV	@R4+,DR14
	FMOV	@R4+,XD14
	RTS
	FRCHG
?L3:
	FMOV	@R4+,DR0
	FMOV	@R4+,DR2
	FMOV	@R4+,DR4
	FMOV	@R4+,DR6
	FMOV	@R4+,DR8
	FMOV	@R4+,DR10
	FMOV	@R4+,DR12
	FMOV	@R4+,DR14
	FSCHG
	RTS
	FRCHG
}

NLMATRIX *nlPushMatrix( NLMATRIX *m )
{
	return nlPushMatrix_asm( m );
}

NLMATRIX *nlPushUnitMatrix( void )
{
	NLMATRIX	*ret;

	ret = nlPushMatrix( 0 );
	nlUnitMatrix();
	return ret;
}

/* inverts the current matrix, whose axes are at right angles and one long */
#pragma inline_asm(nlQuickInvertMatrix_asm)
static void nlQuickInvertMatrix_asm( void )
{
	FRCHG
	FLDI0	FR3
	FSUB	FR11,FR11
	FLDI0	FR7
	FLDI1	FR15
	FLDS	FR1,FPUL
	FIPR	FV12,FV0
	FMOV	FR4,FR1
	FIPR	FV12,FV4
	FSTS	FPUL,FR4
	FIPR	FV12,FV8
	FLDI0	FR12
	FSUB	FR14,FR14
	FSUB	FR3,FR12
	FLDI0	FR13
	FSUB	FR7,FR13
	FLDS	FR2,FPUL
	FSUB	FR11,FR14
	FMOV	FR8,FR2
	FSUB	FR3,FR3
	FSTS	FPUL,FR8
	FSUB	FR7,FR7
	FLDS	FR6,FPUL
	FSUB	FR11,FR11
	FMOV	FR9,FR6
	FSTS	FPUL,FR9
	FRCHG
}

void nlQuickInvertMatrix( void )
{
	nlQuickInvertMatrix_asm();
}

#pragma inline_asm(nlReverseX_asm)
static void nlReverseX_asm( void )
{
	FRCHG
	FNEG	FR4
	FNEG	FR5
	FNEG	FR6
	FNEG	FR7
	FNEG	FR8
	FNEG	FR9
	FNEG	FR10
	FNEG	FR11
	FRCHG
}

void nlReverseX( void )
{
	nlReverseX_asm();
}

#pragma inline_asm(nlReverseXY_asm)
static void nlReverseXY_asm( void )
{
	FRCHG
	FNEG	FR8
	FNEG	FR9
	FNEG	FR10
	FNEG	FR11
	FRCHG
}

void nlReverseXY( void )
{
	nlReverseXY_asm();
}

#pragma inline_asm(nlReverseY_asm)
static void nlReverseY_asm( void )
{
	FRCHG
	FNEG	FR0
	FNEG	FR1
	FNEG	FR2
	FNEG	FR3
	FNEG	FR8
	FNEG	FR9
	FNEG	FR10
	FNEG	FR11
	FRCHG
}

void nlReverseY( void )
{
	nlReverseY_asm();
}

#pragma inline_asm(nlReverseYZ_asm)
static void nlReverseYZ_asm( void )
{
	FRCHG
	FNEG	FR0
	FNEG	FR1
	FNEG	FR2
	FNEG	FR3
	FRCHG
}

void nlReverseYZ( void )
{
	nlReverseYZ_asm();
}

#pragma inline_asm(nlReverseZ_asm)
static void nlReverseZ_asm( void )
{
	FRCHG
	FNEG	FR0
	FNEG	FR1
	FNEG	FR2
	FNEG	FR3
	FNEG	FR4
	FNEG	FR5
	FNEG	FR6
	FNEG	FR7
	FRCHG
}

void nlReverseZ( void )
{
	nlReverseZ_asm();
}

#pragma inline_asm(nlReverseZX_asm)
static void nlReverseZX_asm( void )
{
	FRCHG
	FNEG	FR4
	FNEG	FR5
	FNEG	FR6
	FNEG	FR7
	FRCHG
}

void nlReverseZX( void )
{
	nlReverseZX_asm();
}

void nlRotate( NLVECTOR3 *axis, Sint32 ang )
{
	NLVECTOR3	v;

	v.x = axis->x;
	v.y = axis->y;
	v.z = axis->z;
	nlUnitVector( &v );
	nlRotateAxe( &v, ang );
}

#pragma inline_asm(nlRotateAX_asm)
static void nlRotateAX_asm( Sint32 ang )
{
	LDS	R4,FPUL
	.DATA.W	H'F4FD	; FSRRA FPUL,DR4
	FLDI0	FR0
	FLDI0	FR3
	FLDI0	FR7
	FMOV	FR5,FR1
	FMOV	FR4,FR2
	FMOV	FR2,FR5
	FNEG	FR5
	FMOV	FR1,FR6
	FTRV	XMTRX,FV0
	FLDI0	FR4
	FTRV	XMTRX,FV4
	FSCHG
	FMOV	DR0,XD4
	FMOV	DR2,XD6
	FMOV	DR4,XD8
	FMOV	DR6,XD10
	FSCHG
}

void nlRotateAX( Sint32 ang )
{
	nlRotateAX_asm( ang );
}

#pragma inline_asm(nlRotateXSC_asm)
static void nlRotateXSC_asm( Float s, Float c )
{
	FMOV	FR5,FR1
	FMOV	FR4,FR2
	FLDI0	FR0
	FLDI0	FR3
	FMOV	FR5,FR6
	FMOV	FR4,FR5
	FNEG	FR5
	FTRV	XMTRX,FV0
	FLDI0	FR4
	FLDI0	FR7
	FTRV	XMTRX,FV4
	FSCHG
	FMOV	DR0,XD4
	FMOV	DR2,XD6
	FMOV	DR4,XD8
	FMOV	DR6,XD10
	FSCHG
}

void nlRotateXSC( Float s, Float c )
{
	nlRotateXSC_asm( s, c );
}

void nlRotateAxe( NLVECTOR3 *axis, Sint32 ang )
{
	nlRotateAxeSC( axis, nlSin( ang ), nlCos( ang ) );
}

void nlRotateAxeSC( NLVECTOR3 *axis, Float s, Float c )
{
	NLMATRIX	m;
	Float	t, x, y, z, xs, ys, zs, xt, yt, xyt, yzt, zxt;

	t = 1.0f - c;
	x = axis->x;
	y = axis->y;
	z = axis->z;
	xyt = x * t * y;
	xs = x * s;
	yzt = y * t * z;
	zxt = x * t * z;
	ys = y * s;
	zs = z * s;
	x *= x;
	y *= y;
	z *= z;
	m.v[0] = x + c * ( 1.0f - x );
	m.v[1] = xyt + zs;
	m.v[2] = zxt - ys;
	m.v[4] = xyt - zs;
	m.v[5] = y + c * ( 1.0f - y );
	m.v[6] = yzt + xs;
	m.v[8] = zxt + ys;
	m.v[9] = yzt - xs;
	m.v[10] = z + c * ( 1.0f - z );
	m.v[3] = m.v[7] = m.v[11] = m.v[12] = m.v[13] = m.v[14] = 0.0f;
	m.v[15] = 1.0f;
	nlMultiMatrix( &m );
}

#pragma inline_asm(nlRotateAX_L_asm)
static void nlRotateAX_L_asm( Sint32 ang )
{
	LDS	R4,FPUL
	.DATA.W	H'F4FD	; FSRRA FPUL,DR4
	FLDI0	FR0
	FLDI0	FR3
	FLDI0	FR7
	FMOV	FR5,FR1
	FMOV	FR4,FR5
	FMOV	FR5,FR2
	FNEG	FR2
	FMOV	FR1,FR6
	FTRV	XMTRX,FV0
	FLDI0	FR4
	FTRV	XMTRX,FV4
	FSCHG
	FMOV	DR0,XD4
	FMOV	DR2,XD6
	FMOV	DR4,XD8
	FMOV	DR6,XD10
	FSCHG
}

void nlRotateAX_L( Sint32 ang )
{
	nlRotateAX_L_asm( ang );
}

#pragma inline_asm(nlRotateXSC_L_asm)
static void nlRotateXSC_L_asm( Float s, Float c )
{
	FMOV	FR5,FR1
	FMOV	FR4,FR2
	FLDI0	FR0
	FLDI0	FR3
	FMOV	FR5,FR6
	FMOV	FR4,FR5
	FTRV	XMTRX,FV0
	FLDI0	FR4
	FLDI0	FR7
	FTRV	XMTRX,FV4
	FSCHG
	FMOV	DR0,XD4
	FMOV	DR2,XD6
	FMOV	DR4,XD8
	FMOV	DR6,XD10
	FSCHG
}

void nlRotateXSC_L( Float s, Float c )
{
	nlRotateXSC_L_asm( s, c );
}

#pragma inline_asm(nlRotateAY_asm)
static void nlRotateAY_asm( Sint32 ang )
{
	LDS	R4,FPUL
	.DATA.W	H'F4FD	; FSRRA FPUL,DR4
	FLDI0	FR1
	FLDI0	FR3
	FLDI0	FR7
	FMOV	FR5,FR0
	FMOV	FR4,FR2
	FNEG	FR2
	FMOV	FR0,FR6
	FTRV	XMTRX,FV0
	FLDI0	FR5
	FTRV	XMTRX,FV4
	FSCHG
	FMOV	DR0,XD0
	FMOV	DR2,XD2
	FMOV	DR4,XD8
	FMOV	DR6,XD10
	FSCHG
}

void nlRotateAY( Sint32 ang )
{
	nlRotateAY_asm( ang );
}

#pragma inline_asm(nlRotateYSC_asm)
static void nlRotateYSC_asm( Float s, Float c )
{
	FMOV	FR5,FR0
	FMOV	FR4,FR2
	FNEG	FR2
	FMOV	FR0,FR6
	FLDI0	FR1
	FLDI0	FR3
	FTRV	XMTRX,FV0
	FLDI0	FR5
	FLDI0	FR7
	FTRV	XMTRX,FV4
	FSCHG
	FMOV	DR0,XD0
	FMOV	DR2,XD2
	FMOV	DR4,XD8
	FMOV	DR6,XD10
	FSCHG
}

void nlRotateYSC( Float s, Float c )
{
	nlRotateYSC_asm( s, c );
}

#pragma inline_asm(nlRotateAY_L_asm)
static void nlRotateAY_L_asm( Sint32 ang )
{
	LDS	R4,FPUL
	.DATA.W	H'F4FD	; FSRRA FPUL,DR4
	FLDI0	FR1
	FLDI0	FR3
	FLDI0	FR7
	FMOV	FR5,FR0
	FMOV	FR4,FR2
	FNEG	FR4
	FMOV	FR0,FR6
	FTRV	XMTRX,FV0
	FLDI0	FR5
	FTRV	XMTRX,FV4
	FSCHG
	FMOV	DR0,XD0
	FMOV	DR2,XD2
	FMOV	DR4,XD8
	FMOV	DR6,XD10
	FSCHG
}

void nlRotateAY_L( Sint32 ang )
{
	nlRotateAY_L_asm( ang );
}

#pragma inline_asm(nlRotateYSC_L_asm)
static void nlRotateYSC_L_asm( Float s, Float c )
{
	FMOV	FR5,FR0
	FMOV	FR4,FR2
	FNEG	FR4
	FMOV	FR0,FR6
	FLDI0	FR1
	FLDI0	FR3
	FTRV	XMTRX,FV0
	FLDI0	FR5
	FLDI0	FR7
	FTRV	XMTRX,FV4
	FSCHG
	FMOV	DR0,XD0
	FMOV	DR2,XD2
	FMOV	DR4,XD8
	FMOV	DR6,XD10
	FSCHG
}

void nlRotateYSC_L( Float s, Float c )
{
	nlRotateYSC_L_asm( s, c );
}

#pragma inline_asm(nlRotateAZ_asm)
static void nlRotateAZ_asm( Sint32 ang )
{
	LDS	R4,FPUL
	.DATA.W	H'F4FD	; FSRRA FPUL,DR4
	FLDI0	FR2
	FLDI0	FR3
	FLDI0	FR6
	FMOV	FR5,FR0
	FMOV	FR4,FR1
	FNEG	FR4
	FTRV	XMTRX,FV0
	FLDI0	FR7
	FTRV	XMTRX,FV4
	FSCHG
	FMOV	DR0,XD0
	FMOV	DR2,XD2
	FMOV	DR4,XD4
	FMOV	DR6,XD6
	FSCHG
}

void nlRotateAZ( Sint32 ang )
{
	nlRotateAZ_asm( ang );
}

#pragma inline_asm(nlRotateZSC_asm)
static void nlRotateZSC_asm( Float s, Float c )
{
	FMOV	FR4,FR1
	FNEG	FR4
	FMOV	FR5,FR0
	FLDI0	FR2
	FLDI0	FR3
	FTRV	XMTRX,FV0
	FLDI0	FR6
	FLDI0	FR7
	FTRV	XMTRX,FV4
	FSCHG
	FMOV	DR0,XD0
	FMOV	DR2,XD2
	FMOV	DR4,XD4
	FMOV	DR6,XD6
	FSCHG
}

void nlRotateZSC( Float s, Float c )
{
	nlRotateZSC_asm( s, c );
}

#pragma inline_asm(nlRotateAZ_L_asm)
static void nlRotateAZ_L_asm( Sint32 ang )
{
	LDS	R4,FPUL
	.DATA.W	H'F4FD	; FSRRA FPUL,DR4
	FLDI0	FR2
	FLDI0	FR3
	FLDI0	FR6
	FMOV	FR5,FR0
	FMOV	FR4,FR1
	FNEG	FR1
	FTRV	XMTRX,FV0
	FLDI0	FR7
	FTRV	XMTRX,FV4
	FSCHG
	FMOV	DR0,XD0
	FMOV	DR2,XD2
	FMOV	DR4,XD4
	FMOV	DR6,XD6
	FSCHG
}

void nlRotateAZ_L( Sint32 ang )
{
	nlRotateAZ_L_asm( ang );
}

#pragma inline_asm(nlRotateZSC_L_asm)
static void nlRotateZSC_L_asm( Float s, Float c )
{
	FMOV	FR4,FR1
	FNEG	FR1
	FMOV	FR5,FR0
	FLDI0	FR2
	FLDI0	FR3
	FTRV	XMTRX,FV0
	FLDI0	FR6
	FLDI0	FR7
	FTRV	XMTRX,FV4
	FSCHG
	FMOV	DR0,XD0
	FMOV	DR2,XD2
	FMOV	DR4,XD4
	FMOV	DR6,XD6
	FSCHG
}

void nlRotateZSC_L( Float s, Float c )
{
	nlRotateZSC_L_asm( s, c );
}

void nlRotateRX( Float ang )
{
	nlRotateXSC( nlSinf( ang ), nlCosf( ang ) );
}

void nlRotateRX_L( Float ang )
{
	nlRotateXSC_L( nlSinf( ang ), nlCosf( ang ) );
}

void nlRotateRY( Float ang )
{
	nlRotateYSC( nlSinf( ang ), nlCosf( ang ) );
}

void nlRotateRY_L( Float ang )
{
	nlRotateYSC_L( nlSinf( ang ), nlCosf( ang ) );
}

void nlRotateRZ( Float ang )
{
	nlRotateZSC( nlSinf( ang ), nlCosf( ang ) );
}

void nlRotateRZ_L( Float ang )
{
	nlRotateZSC_L( nlSinf( ang ), nlCosf( ang ) );
}

/* turns one unit vector onto another, round their outer product, or half a turn when they are opposite */
void nlRotateV( NLVECTOR3 *from, NLVECTOR3 *to )
{
	NLVECTOR3	axis;
	Float	s, c;

	nlOuterProduct( from, to, &axis );
	s = nlUnitVector( &axis );
	c = nlInnerProduct( from, to );
	if( s != 0.0f ){
		nlRotateAxeSC( &axis, s, c );
	}else if( c < 0.0f ){
		axis.x = from->y;
		axis.y = from->z;
		axis.z = from->x;
		nlRotateAxeSC( &axis, 0.0f, -1.0f );
	}
}

#pragma inline_asm(nlScale_asm)
static void nlScale_asm( Float x, Float y, Float z )
{
	FMOV.S	FR6,@-R15
	FMOV.S	FR5,@-R15
	FMOV.S	FR4,@-R15
	FRCHG
	FLDS	FR15,FPUL
	FMOV.S	@R15+,FR15
	FMUL	FR15,FR0
	FMUL	FR15,FR1
	FMUL	FR15,FR2
	FMUL	FR15,FR3
	FMOV.S	@R15+,FR15
	FMUL	FR15,FR4
	FMUL	FR15,FR5
	FMUL	FR15,FR6
	FMUL	FR15,FR7
	FMOV.S	@R15+,FR15
	FMUL	FR15,FR8
	FMUL	FR15,FR9
	FMUL	FR15,FR10
	FMUL	FR15,FR11
	FSTS	FPUL,FR15
	FRCHG
}

void nlScale( Float x, Float y, Float z )
{
	nlScale_asm( x, y, z );
}

#pragma inline_asm(nlScaleV_asm)
static void nlScaleV_asm( NLVECTOR3 *v )
{
	FRCHG
	FLDS	FR15,FPUL
	FMOV.S	@R4+,FR15
	FMUL	FR15,FR0
	FMUL	FR15,FR1
	FMUL	FR15,FR2
	FMUL	FR15,FR3
	FMOV.S	@R4+,FR15
	FMUL	FR15,FR4
	FMUL	FR15,FR5
	FMUL	FR15,FR6
	FMUL	FR15,FR7
	FMOV.S	@R4+,FR15
	FMUL	FR15,FR8
	FMUL	FR15,FR9
	FMUL	FR15,FR10
	FMUL	FR15,FR11
	FSTS	FPUL,FR15
	FRCHG
}

void nlScaleV( NLVECTOR3 *v )
{
	nlScaleV_asm( v );
}

#pragma inline_asm(nlSetTranslate_asm)
static void nlSetTranslate_asm( NLVECTOR3 *v )
{
	FRCHG
	FMOV.S	@R4+,FR12
	FMOV.S	@R4+,FR13
	FMOV.S	@R4+,FR14
	FRCHG
}

void nlSetTranslate( NLVECTOR3 *v )
{
	nlSetTranslate_asm( v );
}

#pragma inline_asm(nlSubMatrix_asm)
static void nlSubMatrix_asm( NLMATRIX *m )
{
	FRCHG
	FLDS	FR15,FPUL
	FMOV.S	@R4+,FR15
	FSUB	FR15,FR0
	FMOV.S	@R4+,FR15
	FSUB	FR15,FR1
	FMOV.S	@R4+,FR15
	FSUB	FR15,FR2
	FMOV.S	@R4+,FR15
	FSUB	FR15,FR3
	FMOV.S	@R4+,FR15
	FSUB	FR15,FR4
	FMOV.S	@R4+,FR15
	FSUB	FR15,FR5
	FMOV.S	@R4+,FR15
	FSUB	FR15,FR6
	FMOV.S	@R4+,FR15
	FSUB	FR15,FR7
	FMOV.S	@R4+,FR15
	FSUB	FR15,FR8
	FMOV.S	@R4+,FR15
	FSUB	FR15,FR9
	FMOV.S	@R4+,FR15
	FSUB	FR15,FR10
	FMOV.S	@R4+,FR15
	FSUB	FR15,FR11
	FMOV.S	@R4+,FR15
	FSUB	FR15,FR12
	FMOV.S	@R4+,FR15
	FSUB	FR15,FR13
	FMOV.S	@R4+,FR15
	FSUB	FR15,FR14
	FSTS	FPUL,FR15
	FLDS	FR0,FPUL
	FMOV.S	@R4+,FR0
	FSUB	FR0,FR15
	FSTS	FPUL,FR0
	FRCHG
}

void nlSubMatrix( NLMATRIX *m )
{
	nlSubMatrix_asm( m );
}

#pragma inline_asm(nlTransposeMatrix_asm)
static void nlTransposeMatrix_asm( void )
{
	FRCHG
	FLDS	FR1,FPUL
	FMOV	FR4,FR1
	FSTS	FPUL,FR4
	FLDS	FR2,FPUL
	FMOV	FR8,FR2
	FSTS	FPUL,FR8
	FLDS	FR3,FPUL
	FMOV	FR12,FR3
	FSTS	FPUL,FR12
	FLDS	FR6,FPUL
	FMOV	FR9,FR6
	FSTS	FPUL,FR9
	FLDS	FR7,FPUL
	FMOV	FR13,FR7
	FSTS	FPUL,FR13
	FLDS	FR11,FPUL
	FMOV	FR14,FR11
	FSTS	FPUL,FR14
	FRCHG
}

void nlTransposeMatrix( void )
{
	nlTransposeMatrix_asm();
}

#pragma inline_asm(nlTranslate_asm)
static void nlTranslate_asm( Float x, Float y, Float z )
{
	FLDI1	FR7
	FTRV	XMTRX,FV4
	FSCHG
	FMOV	DR4,XD12
	FMOV	DR6,XD14
	FSCHG
}

void nlTranslate( Float x, Float y, Float z )
{
	nlTranslate_asm( x, y, z );
}

void nlTranslateNV( NLVECTOR3 *v )
{
	nlTranslate( -v->x, -v->y, -v->z );
}

void nlTranslateV( NLVECTOR3 *v )
{
	nlTranslate( v->x, v->y, v->z );
}

#pragma inline_asm(nlUnitMatrix_asm)
static void nlUnitMatrix_asm( void )
{
	FSCHG
	FLDI0	FR0
	FLDI0	FR1
	FLDI0	FR2
	FLDI1	FR3
	FMOV	DR0,XD2
	FMOV	DR0,XD6
	FMOV	DR0,XD8
	FMOV	DR0,XD12
	FLDI1	FR0
	FMOV	DR0,XD0
	FMOV	DR0,XD10
	FMOV	DR2,XD4
	FMOV	DR2,XD14
	FSCHG
}

void nlUnitMatrix( void )
{
	nlUnitMatrix_asm();
}

/* no turn: the translation stays */
#pragma inline_asm(nlUnitRotation_asm)
static void nlUnitRotation_asm( void )
{
	FRCHG
	FLDI1	FR0
	FLDI0	FR1
	FLDI0	FR2
	FLDI0	FR4
	FLDI1	FR5
	FLDI0	FR6
	FLDI0	FR8
	FLDI0	FR9
	FLDI1	FR10
	FRCHG
}

void nlUnitRotation( void )
{
	nlUnitRotation_asm();
}
