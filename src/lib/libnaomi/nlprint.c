/* nlprint: the NAOMI graphics library's debug print: text in the 8-dot font, drawn as sprites
   straight to the store queues, on a level or an upright monitor. */
#include "nlsystem.h"
#include "nlreg.h"

/* the strip header the text is drawn with, its colour and whether it is opaque */
typedef struct NLPRINTCONTEXT {
	Uint32	pcw;		/* 00: the parameter control word */
	Uint32	isp;		/* 04 */
	Uint32	tsp;		/* 08 */
	Uint32	tcw;		/* 0c: the texture control word */
	Uint32	color;		/* 10 */
	Sint32	opaque;		/* 14 */
} NLPRINTCONTEXT;

typedef char *va_list;
#define va_start( ap, last )	( ( ap ) = ( ( (long)&( last ) + 4 ) & 3 ) ? (char *)&( last ) + 8 : (char *)&( last ) + 4 )
#define va_end( ap )

#define QACR0	( *(Uint32 *)CCN_QACR0 )
#define QACR1	( *(Uint32 *)CCN_QACR1 )

extern Uint32 nl_debug_1x1_font[];
extern Uint32 *kmiCurrentVertexBuff;
extern Float nl_projectMatrixWidth, nl_projectMatrixLeft, nl_projectMatrixTop;
extern int vsprintf( char *buf, const char *fmt, va_list ap );
/* SHC's built-in, as its smachine.h names it */
#define prefetch( p )	_builtin_prefetch( p )

void nlPrintSetGarbagedTexture( void );

Sint32 nl_mon_mode = 0;			/* 1 on an upright monitor */
static Float nl_print_z = 1000.0001f;	/* the text's 1/z */
Uint32 *nl_debug_1x1_font_data = nl_debug_1x1_font;

static Sint32 unk_b28[4];
char nlPrintBuf[512];
Sint32 nl_print_sts;			/* bit 0: new lines start at nl_llx */
Sint32 nl_lx, nl_ly;			/* where the next character goes */
Sint32 nl_sx, nl_sy;			/* a character's size */
Sint32 nl_llx;				/* where a line starts */
static Sint32 unk_d50[12];
static Sint16 unk_d80;
static Sint32 unk_d84;
static Float unk_d88, unk_d8c;
static Float uv_step;			/* a font row's height in v */
static NLPRINTCONTEXT print_context;
static KMSURFACEDESC font_surface;
static Sint16 uv_tbl[257];		/* the top half of each row's v */

void nlInitFont( Uint32 *font )
{
	nl_debug_1x1_font_data = font;
}

void nlPrintSetZ( Float z )
{
	nl_print_z = 1.0f / z;
}

void nlPrintTileClipMode( Sint32 mode )
{
	print_context.pcw &= 0xFFFCFFFF;
	print_context.pcw |= mode << 16;
}

static void init_print_context( void );

void nlInitPrint( void )
{
	Sint32 i;
	Float f;

	nl_lx = 0;
	nl_ly = 0;
	nl_llx = 0;
	unk_d84 = -1;
	unk_d80 = 8;
	nl_sx = 8;
	nl_sy = 8;
	nl_print_sts = 0;
	unk_d88 = 0.0f;
	unk_d8c = 1.0f;
	uv_step = 1.0f / 128.0f;
	for( i = 0; i < 257; i++ ){
		f = i * uv_step;
		uv_tbl[i] = ( (Sint16 *)&f )[1];	/* the float's top half */
	}
	kmCreateTextureSurface( &font_surface, 8, 1024, 0x902 );
	kmLoadTexture( &font_surface, nl_debug_1x1_font_data );
	init_print_context();
}

void nlPrintMonitorMode( Sint32 mode )
{
	nl_mon_mode = mode;
}

void nlPrintSetOpaqueMode( Sint32 mode )
{
	print_context.opaque = mode;
	print_context.pcw &= 0xF8FFFFFF;
	print_context.tsp &= 0x03FFFFFF;
	if( mode )
		print_context.tsp |= 0x20000000;
	else{
		print_context.pcw |= 0x02000000;
		print_context.tsp |= 0x94000000;
	}
}

void nlPrintSetGarbagedTexture( void )
{
	NLPRINTCONTEXT *ctx = &print_context;

	ctx->tcw = ( ( font_surface.fSurfaceFlags | font_surface.PixelFormat ) & 0xFF800000 )
		| ( (Uint32)font_surface.pSurface >> 3 );
}

static void init_print_context( void )
{
	print_context.pcw = 0xA2000009;
	print_context.isp = 0x80000000;
	print_context.tsp = 0x949004C7;
	nlPrintSetGarbagedTexture();
	print_context.color = 0xFFFFFFFF;
	print_context.opaque = 0;
}

/* one character at x, y: its sprite in the store queue at sq, two queues' worth, and where the next one goes */
Uint32 *nlCharacter( Sint32 x, Sint32 y, Sint8 c, Uint32 *sq )
{
	Float z;
	Float x0, y0, x1, y1;
	Uint32 u0, u1;
	Sint32 t;

	z = nl_print_z;
	if( nl_mon_mode == 0 ){
		x1 = ( x0 = x ) + nl_sx;
		y1 = ( y0 = y ) + nl_sy;
		u0 = uv_tbl[c];
		u1 = uv_tbl[c + 1];
		sq[0] = 0xFFFFFFFF;
		( (Float *)sq )[1] = x0;
		( (Float *)sq )[2] = y0;
		( (Float *)sq )[3] = z;
		( (Float *)sq )[4] = x1;
		( (Float *)sq )[5] = y0;
		( (Float *)sq )[6] = z;
		( (Float *)sq )[7] = x1;
		prefetch( sq );
		sq += 8;
		( (Float *)sq )[0] = y1;
		( (Float *)sq )[1] = z;
		( (Float *)sq )[2] = x0;
		( (Float *)sq )[3] = y1;
		sq[4] = ( c << 24 ) | ( c << 16 ) | ( c << 8 ) | c;
		sq[5] = u0;
		sq[6] = u0 | 0x3F800000;
		sq[7] = u1 | 0x3F800000;
	}else{
		t = x;		/* the screen stands on its side */
		x = -y - nl_sy + nl_scr.width;
		y = t;
		x1 = ( x0 = x ) + nl_sy;
		y1 = ( y0 = y ) + nl_sx;
		u0 = uv_tbl[c];
		u1 = uv_tbl[c + 1];
		sq[0] = 0xFFFFFFFF;
		( (Float *)sq )[1] = x0;
		( (Float *)sq )[2] = y0;
		( (Float *)sq )[3] = z;
		( (Float *)sq )[4] = x1;
		( (Float *)sq )[5] = y0;
		( (Float *)sq )[6] = z;
		( (Float *)sq )[7] = x1;
		prefetch( sq );
		sq += 8;
		( (Float *)sq )[0] = y1;
		( (Float *)sq )[1] = z;
		( (Float *)sq )[2] = x0;
		( (Float *)sq )[3] = y1;
		sq[4] = ( c << 24 ) | ( c << 16 ) | ( c << 8 ) | c;
		sq[5] = u1;
		sq[6] = u0;
		sq[7] = u0 | 0x3F800000;
	}
	prefetch( sq );
	sq += 8;
	return sq;
}

void nlPrnIndentOn( void )
{
	nl_print_sts |= 1;
}

void nlPrnIndentOff( void )
{
	nl_print_sts &= ~1;
}

void nlSetFontSize( Sint32 w, Sint32 h )
{
	nl_sx = w;
	nl_sy = h;
}

/* the string s at the cursor: a strip of sprites in the opaque or the translucent list */
void nlPuts( char *s )
{
	Sint32 list, indent, x, y;
	Uint32 buf;
	Uint32 *sq;

	list = print_context.opaque ? 0 : 2;
	buf = kmiCurrentVertexBuff[list];
	x = nl_lx;
	y = nl_ly;
	indent = nl_print_sts & 1;
	QACR1 = QACR0 = buf >> 24;
	sq = (Uint32 *)( ( buf & SQ_MASK ) | SQ_AREA );
	sq[0] = print_context.pcw;
	sq[1] = print_context.isp;
	sq[2] = print_context.tsp;
	sq[3] = print_context.tcw;
	sq[4] = print_context.color;
	prefetch( sq );
	sq += 8;
	for( ; *s; s++ ){
		if( *s == ' ' )
			x += nl_sx;
		else if( *s == '\n' ){
			x = 0;
			if( indent )
				x = nl_llx;
			y += nl_sy;
		}else if( *s == '\r' ){
			x = 0;
			if( indent )
				x = nl_llx;
			continue;
		}else{
			sq = nlCharacter( x, y, *s, sq );
			x += nl_sx;
		}
	}
	nl_lx = x;
	nl_ly = y;
	kmiCurrentVertexBuff[list] = ( kmiCurrentVertexBuff[list] & ~SQ_MASK ) | ( (Uint32)sq & SQ_MASK );
}

/* the cursor to column x, row y */
void nlLocate( Sint32 x, Sint32 y )
{
	if( nl_mon_mode == 0 ){
		nl_llx = nl_lx = (Float)( x * nl_sx ) + nl_projectMatrixLeft;
		nl_ly = (Float)( y * nl_sy ) + nl_projectMatrixTop;
	}else{
		nl_llx = nl_lx = (Float)( x * nl_sx ) + nl_projectMatrixTop;
		nl_ly = (Float)( y * nl_sy + nl_scr.width ) - nl_projectMatrixLeft - nl_projectMatrixWidth;
	}
}

void nlPrintColor( Uint32 color )
{
	print_context.color = color;
}

Sint32 nlPrintf( char *fmt, ... )
{
	va_list ap;

	va_start( ap, fmt );
	vsprintf( nlPrintBuf, fmt, ap );
	va_end( ap );
	nlPuts( nlPrintBuf );
	return 0;
}
