/* libnlobj: loading, freeing and re-pointing the textures and palettes of a model's groups. */
#include "nlobj.h"
#include "nlobjtex.h"

/* a group's header words: 16-bit texture coordinates (which a group without a texture is given),
   the user clip bits, and the settings every group gets */
#define PCW_UV16	0x00000001
#define PCW_USER_CLIP	0x00030000
#define PCW_GROUP	0x008C0000
#define ISP_UV16	0x00400000

/* the texture control word: the pixel format, of which two have a palette, and the palette */
#define TEX_FORMAT( tex )	( ( ( tex ) >> 27 ) & 7 )
#define TEX_PALETTE4	5
#define TEX_PALETTE8	6
#define TEX_PALETTE_MASK	0x07E00000
#define TEX_PALETTE_SHIFT	21

NLPALETTE_SRC *NLobjput_palList;

void nlObjPutInitTexture( void )
{
	nl_txt_ofs = 0;
	NLobjput_palList = 0;
}

/* loads the textures of a model, from group cont (or the first), until it has loaded a new one;
   *next is where to go on from, or 0 when it has reached the end */
int nlObjPutLoadTextureOnce( NLOBJ *obj, NLthd *thd, NLMESH *cont, NLMESH **next )
{
	NLMESH *mesh;
	Uint8 *after;
	Sint32 texno, tex, slot, pal, fmt, size;
	NLTEXPARAM *param;
	NLthd *head;
	NLPALETTE_SRC *src;
	NLPALETTE *dst;
	Uint32 ctrl;
	int loaded = 0;
	int ret = 0;

	*next = 0;
	if( cont == 0 ){
		if( obj->flag < 0 || obj->mesh.pcw == 0 ){
			return 0;
		}
		after = ( Uint8 * )obj;
		after += 24;
	}else{
		after = ( Uint8 * )cont;
	}
again:
	mesh = ( NLMESH * )after;
	tex = mesh->texno;
	texno = tex;
	after = after + 80;	/* past its header */
	if( tex >= 0 ){
		tex += nl_txt_ofs;
		if( nl_texture_loadflag[tex].count == 0 ){
			nl_texture_loadflag[tex].index = nlCommonTextureGetNextTextureIndex();
		}
		nl_texture_loadflag[tex].count++;
		tex = nl_texture_loadflag[tex].index;
		param = &nl_texture_param[tex];
		if( param->use == 0 ){
			head = &thd[texno];
			ret |= nlLoadTextureMem( head, tex, head->address );
			nlCreateTextureParam( tex );
			param->index = tex;
			loaded = 1;
		}
		param->use++;
	}
	if( texno < 0 ){
		mesh->pcw |= PCW_UV16;
		mesh->isp |= ISP_UV16;
	}
	mesh->pcw = ( mesh->pcw & ~PCW_USER_CLIP ) | ( ( nl_UserTileClipMode << 16 ) | PCW_GROUP );
	if( tex >= 0 ){
		nlSetTextureParameter( mesh, tex );
	}else{
		nlSetDummyTextureParameter( mesh );
	}
	if( nl_palette_direct_mode == 0 ){
		fmt = TEX_FORMAT( mesh->tex );
		if( NLobjput_palList != 0 && ( fmt == TEX_PALETTE4 || fmt == TEX_PALETTE8 ) ){
			pal = mesh->palno;
			if( pal < NLSystemWork_.palettes ){
				dst = NLSystemWork_.palette;
				src = &NLobjput_palList[pal];
				dst += pal;
				if( dst->use != 0 ){
					dst->use++;
					slot = dst->slot;
				}else{
					dst->type = src->type;
					dst->size = ( src->size + 15 ) >> 4;
					if( 0 ) dst->use = 1;	/* never runs */
				if( 0 ) dst->use = 1;	/* nor does this */
				dst->use = 1;
					dst->palno = pal;
					size = src->size;
					slot = nlSearchPalette( src->type, src->size );
					if( slot >= 0 ){
						dst->slot = slot;
						nlSetPaletteMap( slot, size );
						nlSetPaletteData( slot * 16, src->data, size );
					}else{
						slot = 0;
					}
				}
				mesh->tex = ( mesh->tex & ~TEX_PALETTE_MASK ) | ( slot << TEX_PALETTE_SHIFT );
			}
		}
	}else{
		fmt = TEX_FORMAT( mesh->tex );
		if( fmt == TEX_PALETTE4 || fmt == TEX_PALETTE8 ){
			pal = mesh->palno;
			mesh->tex = ( mesh->tex & ~TEX_PALETTE_MASK ) | ( pal << TEX_PALETTE_SHIFT );
		}
	}
	nlObjPutLoadTextureCallBack( mesh );
	after += mesh->len;
	ctrl = ( ( NLMESH * )after )->pcw;
	if( ctrl == 0 ){
		*next = 0;
		return ret;
	}else if( !loaded ){
		goto again;
	}
	*next = ( NLMESH * )after;
	return ret;
}

/* loads all the textures of a model */
int nlObjPutLoadTexture( NLOBJ *obj, NLthd *thd )
{
	NLMESH *cont = 0;
	int ret = 0;

	do{
		ret |= nlObjPutLoadTextureOnce( obj, thd, cont, &cont );
	}while( cont != 0 );
	return ret;
}

/* points each group at its texture again, or at the dummy texture when its own is gone, and
   says if any was gone */
int nlObjPutSetGarbagedTexture( NLOBJ *obj )
{
	NLMESH *mesh;
	Uint8 *after;
	Sint32 tex;
	Uint32 keep, ctrl;
	int garbaged = 0;

	if( obj->flag < 0 || obj->mesh.pcw == 0 ){
		return 0;
	}
	after = ( Uint8 * )obj;
	after += 24;		/* past its flags */
	while( 1 ){
		mesh = ( NLMESH * )after;
		tex = mesh->texno;
		after = mesh->vtx;
		if( tex >= 0 ){
			tex += nl_txt_ofs;
			if( nl_texture_loadflag[tex].count == 0 ){
				garbaged = 1;
				tex = -1;
			}else{
				tex = nl_texture_loadflag[tex].index;
			}
		}
		keep = mesh->tex & TEX_PALETTE_MASK;
		if( tex >= 0 ){
			nlSetTextureParameter( mesh, tex );
		}else{
			nlSetDummyTextureParameter( mesh );
		}
		mesh->tex |= keep;
		after += mesh->len;
		ctrl = ( ( NLMESH * )after )->pcw;
		if( ctrl == 0 ) break;
	}
	return garbaged;
}

/* gives back the textures and palettes of a model, and says if a texture could not be freed */
int nlObjPutFreeTexture( NLOBJ *obj )
{
	NLMESH *mesh;
	Uint8 *after;
	Uint32 ctrl;
	Sint32 tex, err, fmt, idx;
	int ret = 0;

	if( obj->flag < 0 || obj->mesh.pcw == 0 ){
		return 0;
	}
	after = ( Uint8 * )obj;
	after += 24;		/* past its flags */
	while( 1 ){
		mesh = ( NLMESH * )after;
		tex = mesh->texno;
		after = mesh->vtx;
		if( tex >= 0 ){
			tex = nl_txt_ofs + tex;
			if( nl_texture_loadflag[tex].count > 0 ){
				nl_texture_loadflag[tex].count--;
				if( nl_texture_loadflag[tex].count == 0 ){
					idx = nl_texture_loadflag[tex].index;
					if( nl_texture_param[idx].status == 0 ){
						err = kmFreeTexture( &nl_texture_param[idx] );
						if( err ){
							ret = 1;
						}
					}
					nl_texture_param[idx].use = 0;
					nl_texture_param[idx].index = -1;
					nlCommonTextureClearTextureIndex( idx );
					nl_texture_loadflag[tex].index = -1;
				}
			}
		}
		if( nl_palette_direct_mode == 0 ){
			fmt = TEX_FORMAT( mesh->tex );
			if( NLobjput_palList != 0 && ( fmt == TEX_PALETTE4 || fmt == TEX_PALETTE8 ) ){
				nlFreePalette( mesh->palno );
			}
		}
		after += mesh->len;
		ctrl = ( ( NLMESH * )after )->pcw;
		if( ctrl == 0 ) break;
	}
	return ret;
}

/* sets the list of palettes the models' groups number into */
void nlObjPutSetPaletteHeaderAddress( NLPALETTE_SRC *list )
{
	NLobjput_palList = list;
}

/* in direct palette mode, moves the palette numbers of a model's groups by ofs */
void nlObjPutSetPaletteOffset( NLOBJ *obj, Sint32 ofs )
{
	NLMESH *mesh;
	Uint8 *p;
	Sint32 fmt;
	Uint32 ctrl;

	if( nl_palette_direct_mode == 1 && obj->flag >= 0 && obj->mesh.pcw != 0 ){
		p = ( Uint8 * )&obj->mesh;
		do{
			mesh = ( NLMESH * )p;
			p = mesh->vtx;
			fmt = TEX_FORMAT( mesh->tex );
			if( fmt == TEX_PALETTE4 || fmt == TEX_PALETTE8 ){
				fmt = mesh->palno + ofs;
				mesh->tex = ( mesh->tex & ~TEX_PALETTE_MASK ) | ( fmt << TEX_PALETTE_SHIFT );
			}
			p += mesh->len;
			ctrl = ( ( NLMESH * )p )->pcw;
		}while( ctrl != 0 );
	}
}
