/* The camera's shakes: how far the picture is moved at each frame, in 1/10000. Four go on for long, each
   half as strong as the one before it, and four are short. camera.c uses each up and down or from side to side. */

#include "types.h"
#include "camwork.h"

static Sint32 shake_none[] = { SHAKE_LIST_END } ;

static Sint32 shake_long1[] = {
	999, 499, 0, -499, -999, -499, 0, 499,
	499, 249, 0, -249, -499, -249, 0, 249,
	249, 124, 0, -124, -249, -124, 0, 124,
	SHAKE_LIST_END
} ;

static Sint32 shake_long2[] = {
	499, 249, 0, -249, -499, -249, 0, 249,
	249, 124, 0, -124, -249, -124, 0, 124,
	124, 62, 0, -62, -124, -62, 0, 62,
	SHAKE_LIST_END
} ;

static Sint32 shake_long3[] = {
	249, 124, 0, -124, -249, -124, 0, 124,
	124, 62, 0, -62, -124, -62, 0, 62,
	SHAKE_LIST_END
} ;

static Sint32 shake_long4[] = {
	124, 62, 0, -62, -124, -62, 0, 62,
	SHAKE_LIST_END
} ;

static Sint32 shake_short1[] = {
	999, 499, 0, -499, -999, -499, 0,
	SHAKE_LIST_END
} ;

static Sint32 shake_short2[] = {
	499, 249, 0, -249, -499, -249, 0,
	SHAKE_LIST_END
} ;

static Sint32 shake_short3[] = {
	249, 124, 0, -124, -249, -124, 0,
	SHAKE_LIST_END
} ;

static Sint32 shake_short4[] = {
	124, 62, 0, -62, -124, -62, 0,
	SHAKE_LIST_END
} ;

const Sint32 *cam_shake[] = {
	shake_none,
	shake_long1,
	shake_long2,
	shake_long3,
	shake_long4,
	shake_short1,
	shake_short2,
	shake_short3,
	shake_short4
} ;

Sint32 cam_shake_num = sizeof( cam_shake ) / sizeof( cam_shake[0] ) ;
