/* libnlobj's drawing: the words its assembler takes, and what it uses of the rest of the library. */
#ifndef NLOBJPUT_H
#define NLOBJPUT_H

#include "nlobj.h"

typedef float NLMATRIX[4][4];

/* the header words of the polygons being drawn: PCW, ISP, TSP, texture */
typedef struct {
	Uint32	w[4];
} NLOBJ_PARAM;

extern volatile NLOBJ_PARAM nl_objput_param;
#define NL_OBJPUT_PARAM	( ( Uint32 * )&nl_objput_param )	/* as the C writes it */
extern Uint32 nl_or_GP;
extern NLMATRIX nl_projectMatrix;
extern NLMATRIX nl_projConvMat;

extern void nlPushMatrix( NLMATRIX *m );
extern void nlPopMatrix( Sint32 n );
extern void nlMultiMatrix( NLMATRIX *m );
extern void nlLoadRechangeMatrix( NLMATRIX *m );
extern void nlMakeModelProjectMatrix( float x, float y );
extern void nlMakeModelViewProjectMatrix( float x, float y );
extern void nlLightModelTrans( void );
extern float nlUnitVector( float *v );
extern Sint32 kmSetCheapShadowMode( Sint32 intensity );

extern void nlObjPutMVAsm( NLOBJ *obj, Uint32 *param, Sint32 culling, Sint32 closing );
extern void displaypolygondata_multilight_precalc( NLOBJ *obj, Uint32 *param );

#endif
