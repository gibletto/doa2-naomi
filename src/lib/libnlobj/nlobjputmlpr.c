/* libnlobj: a model's multiple lights worked out ahead (into its vertices), and undone. */
#include "nlobjput.h"

#define PREFETCH( p )	_builtin_prefetch( ( void * )( p ) )

#define ATTR_PRECALC	0x20		/* the model's vertices hold colours in place of normals */
#define SHADE_PRECALC	( -3 )		/* a group whose light is worked out; its own shade is in its first strip */
#define SHADE_MASK	0xFF00FFFF	/* a strip's flags without the group's shade */

/* a run of vertices: its flags, its count, then the vertices */
typedef struct NLSTRIP {
	union {
		Sint32	all;
		struct {
			Uint32	unk_4 : 28;
			Uint32	tri : 1;	/* separate triangles: the count is theirs */
			Uint32	unk_0 : 3;
		} bit;
	} flag;
	Sint32	num;
} NLSTRIP;

/* a vertex; with bit 0 of its flags clear only the first two words, an earlier one used again */
typedef struct NLVERTEX {
	Uint32	flag;
	Sint32	unk_4, unk_8;
	union {
		float	f[3];
		Uint32	pack;	/* three signed bytes, once a colour is worked out */
		Sint32	top;	/* negative when packed */
	} n;			/* 0c */
	float	u, v;
} NLVERTEX;

/* a polygon group with its first strip */
typedef struct NLGROUP {
	Sint32	unk_0[9];
	Sint32	shade;		/* 24 */
	Sint32	unk_28[9];
	Sint32	len;		/* 4c */
	NLSTRIP	strip;		/* 50 */
	NLVERTEX	v;	/* 58 */
} NLGROUP;

void nlObjPutMLPreCalcLight( NLOBJ *obj )
{
	nlMakeModelProjectMatrix( 0.0f, 0.0f );
	nlLightModelTrans();
	nlPushMatrix( 0 );
	nlLoadRechangeMatrix( &nl_projConvMat );
	nlMultiMatrix( &nl_projectMatrix );
	displaypolygondata_multilight_precalc( obj, NL_OBJPUT_PARAM );
	nlPopMatrix( 1 );
	obj->attr |= ATTR_PRECALC;
}

/* puts the normals back: each vertex keeps its own, packed, in the word the colour doesn't use */
void nlObjPutMLPreCalcLightRestore( NLOBJ *obj )
{
	NLGROUP *group;
	NLSTRIP *strip;
	NLVERTEX *v, *top;
	Uint8 *p, *data;
	Uint32 *attr, pack;
	Sint32 *word;
	Sint32 num, i, shade, flag;

	if( obj->flag < 0 || obj->mesh.pcw == 0 ) return;
	attr = &obj->attr;
	if( !( *attr & ATTR_PRECALC ) ) return;
	*attr &= ~ATTR_PRECALC;
	p = ( Uint8 * )obj;
	p += 24;	/* past its flags */
	do{
		group = ( NLGROUP * )p;
		p += 80;
		num = group->shade;
		data = p;
		word = ( Sint32 * )group;
		word += 25;	/* its first normal */
		flag = *word;
		if( num == SHADE_PRECALC && flag < 0 ){
			group->shade = ( Sint8 )( group->strip.flag.all >> 16 );
			group->strip.flag.all &= SHADE_MASK;
			while( 1 ){
				flag = ( ( NLSTRIP * )p )->flag.all;
				shade = group->shade;
				if( flag <= 0 ) break;
				num = ( ( NLSTRIP * )p )->num;
				strip = ( NLSTRIP * )p;
				v = ( NLVERTEX * )( p + 8 );
				if( strip->flag.bit.tri ) num *= 3;
				for( i = 0; i < num; i++ ){
					PREFETCH( v + 1 );
					if( v->flag & 1 ){
						if( shade >= 0 ){
							top = v;
							pack = top->n.pack;
							v->n.f[0] = ( Sint8 )( pack >> 16 );
							v->n.f[1] = ( Sint8 )( pack >> 8 );
							v->n.f[2] = ( Sint8 )pack;
							nlUnitVector( v->n.f );
						}else{
							v->n.f[0] = 1.0f;
							v->n.f[1] = 0.0f;
							v->n.f[2] = 0.0f;
						}
						v++;
					}else{
						v = ( NLVERTEX * )&v->unk_8;
					}
				}
				p = ( Uint8 * )v;
			}
		}
		p = group->len + data;
		flag = *( Sint32 * )p;
	}while( flag != 0 );
}
