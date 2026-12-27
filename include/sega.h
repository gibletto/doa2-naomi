/* Sega's libraries as the game calls them: Shinobi, the NAOMI library (nl), its AM R&D library
   (nla, the JVS I/O boards, the cart's ROM and the backup) and the sound library, declared from
   the game's calls. Routines whose SDK name is not known yet keep their address. */
#ifndef SEGA_H
#define SEGA_H

#include "types.h"

/* Shinobi */
extern void syHwInit_NAOMI( void ) ;
extern void syHwInit2( void ) ;
extern void pdInitPeripheralEx( Sint32 logic, const void *info, void *buf, void *work, Sint32 ports ) ;
extern void pdExitPeripheral( void ) ;

/* the NAOMI library */
typedef struct VECTOR {
	Float	x, y, z;
} VECTOR;

typedef union MATRIX {
	Float	m[4][4];
	struct {
		struct {
			Float	x, y, z, w;
		} x, y, z, pos;
	} axis;				/* the same, by the axes it turns to and the place it moves to */
	struct {
		VECTOR	x;
		Float	xw;
		VECTOR	y;
		Float	yw;
		VECTOR	z;
		Float	zw;
		VECTOR	pos;
		Float	w;
	} vec;				/* and each of these as a VECTOR */
} MATRIX;

extern void nlSysSetTextureSize( Uint32 size ) ;
extern void nlSysUseLatency2V( void ) ;
extern void nlSysMetricsCpuPowerStart( void ) ;
extern Sint32 nlSysMetricsCpuPowerGet( void ) ;
extern void nlSetBackColor( Uint32 c0, Uint32 c1, Uint32 c2 ) ;
extern void nlSetBackColorZ( Uint32 c0, Uint32 c1, Uint32 c2, Float z ) ;
/* what each of the two colours of a blend is multiplied by: the new one's and the screen's.
   _COLOR is the other colour of the two */
enum {
	BLEND_ZERO,
	BLEND_ONE,
	BLEND_COLOR,
	BLEND_INV_COLOR,
	BLEND_SRC_ALPHA,
	BLEND_INV_SRC_ALPHA,
	BLEND_DST_ALPHA
};
extern void nlSetTrnslMode( Sint32 src, Sint32 dst ) ;
extern void nlSetGP_ColorClamp( Sint32 on ) ;
extern void nlSetGP_TileClip( Uint32 mode ) ;
extern void nlSetUserTileClip( Sint32 x0, Sint32 y0, Sint32 x1, Sint32 y1, Sint32 list ) ;
extern void nlFlushTileClip( Sint32 list, Sint32 mode ) ;
extern void nlSetColorClampValue( Uint32 high, Uint32 low ) ;
extern void nlLoadCorePaletteData( void ) ;
extern void nlFogTableSet( void *tbl ) ;
extern Sint32 nlFogDensityF( Float density ) ;
extern void nlFogTableColor( Uint32 color ) ;
extern void nlInitPrint( void ) ;
extern void *memset( void *dst, Sint32 c, Uint32 n ) ;
extern int strcmp( const char *s1, const char *s2 ) ;
extern char *strcpy( char *s1, const char *s2 ) ;
extern void *memcpy( void *dst, const void *src, Uint32 n ) ;
extern Sint32 abs( Sint32 x ) ;
extern Sint32 rand( void ) ;
extern Sint32 vsprintf( char *s, const char *fmt, void *arg ) ;
extern void nlLocate( Sint32 x, Sint32 y ) ;
extern void nlPrintf( const char *fmt, ... ) ;
#define DPRINT								/* a print for debugging, switched off: nlPrintf when on */
#define DEBUG_NOP	if( 1 ) { } else { }		/* something switched off: what it was is not known */
extern void nlPrnIndentOn( void ) ;
extern void nlObjPutML( void ) ;
extern void nlObjPutInit( void ) ;
extern void nlObjPutInitTexture( void ) ;
extern Float nlAbsSqrt( Float x ) ;
extern void nlSetVsyncCount( Sint32 n ) ;
extern MATRIX *nlInitMatrix( MATRIX *m, Sint32 n ) ;
extern void nlMatrixMode( Sint32 mode ) ;
extern void nlPerspective( Sint32 ang, Float aspect, Float near_z, Float far_z ) ;
extern void nlLookAt( VECTOR *from, VECTOR *to, Sint32 roll ) ;
extern void nlUnitMatrix( void ) ;
extern void nlPushMatrix( MATRIX *m ) ;		/* NULL: the current one again */
extern void nlPopMatrix( Uint32 n ) ;
extern void nlMakeModelProjectMatrix( Float x, Float y ) ;
extern void nlProjectScreen( VECTOR *v, void *out ) ;	/* to x, y */
extern void nlTranslate( Float x, Float y, Float z ) ;
extern void nlScale( Float x, Float y, Float z ) ;
extern Float nlSin( Sint32 ang ) ;
extern Float nlCos( Sint32 ang ) ;
extern Sint32 nlArcTan2( Float y, Float x ) ;
extern Float nlFloor( Float x ) ;
extern Float nlFraction( Float x ) ;
extern Float nlTan( Sint32 ang ) ;
extern Sint32 nlArcTan( Float x ) ;
extern Float nlRoundOff( Float x ) ;
extern Float nlInnerProduct( VECTOR *a, VECTOR *b ) ;
extern Float nlLength( VECTOR *a, VECTOR *b ) ;	/* between two points */
extern Float nlScalor( VECTOR *v ) ;				/* a vector's length */
extern Float nlScalor2( VECTOR *v ) ;			/* the square of it */
extern void nlTranslateV( VECTOR *v ) ;
extern void nlGetTranslate( VECTOR *v ) ;
extern void nlSetScaleFactor( Float scale ) ;
extern Float nl_scale_factor ;							/* what it sets */
extern void nlCalcPoint( VECTOR *p, VECTOR *out ) ;
extern void nlCalcVector( VECTOR *v, VECTOR *out ) ;
extern void nlUnitRotation( void ) ;
extern void nlFastInvertMatrix( void ) ;
extern void nlSetTranslate( VECTOR *v ) ;
extern void nlMultiLine( const void *list ) ;
extern void nlMultiMatrix( MATRIX *m ) ;
extern void nlMultiMatrixRevOrder8( MATRIX *m ) ;
extern void nlQuickInvertMatrix( void ) ;
extern void nlCopyMatrix( MATRIX *to, MATRIX *from ) ;
extern Float nlInvertMatrix( MATRIX *m ) ;	/* its determinant, 0 when it has no inverse */
extern Float nlUnitVector( VECTOR *v ) ;	/* its length before */
extern void nlVoidUnitVector( VECTOR *v ) ;
extern Sint32 nlArcCos( Float v ) ;			/* an angle */
extern void nlOuterProduct( VECTOR *a, VECTOR *b, VECTOR *out ) ;
extern void nlUnitNormalVectorCCW( VECTOR *a, VECTOR *b, VECTOR *c, VECTOR *n ) ;
extern void nlRotate( VECTOR *axis, Sint32 ang ) ;
extern void nlRotateV( VECTOR *from, VECTOR *to ) ;	/* turns the one onto the other */
extern void nlGetMatrix33on44( MATRIX *m ) ;
extern void nlScaleUnitVector( VECTOR *out, VECTOR *v, Float len ) ;
extern void nlScaleVector( VECTOR *out, VECTOR *v, Float s ) ;
extern void nlSingleLine( void *from, void *to, Uint32 color ) ;
extern void nlLineSetDiv( Float div ) ;
extern void nlLineSetThickness( Float thickness ) ;
extern Float nlPow( Float x, Float y ) ;
extern Float nlLog( Float x ) ;
extern Float nlRoundUp( Float x ) ;
extern Float nlRandom( void ) ;							/* 0 to 1 */
extern void nlInitCommonTexture( Sint32 *work, Sint32 nbLoadTex, Sint32 nbMaxTex ) ;
extern void nlInitSprite( Sint32 *work, Sint32 nbLoadTex, Sint32 nbMaxTex ) ;
extern void nlRenderTextureInit( Sint32 *work, Sint32 nbTex ) ;
extern void nlRenderTextureSet( Uint32 id, Sint32 num, Sint32 width, Sint32 height ) ;
extern void nlRenderTextureFree( Uint32 id ) ;
extern void nlRenderTextureBegin( Sint32 no ) ;
extern void nlRenderTextureEnd( void ) ;
extern void nlRenderTextureFreeAll( void ) ;
extern void nlObjPutSetLightDirectionV( VECTOR *v ) ;
extern void nlInitDrawModel( void *v, void *l ) ;			/* takes these two */
extern Float ScreenVertexBuffer[][4] ;
extern Float LightFragmentBuffer[][4] ;
extern void nlFreeCommonTextureAll( void ) ;
extern void nlSetCommonTextureOffset( Sint32 ofs ) ;

/* a texture's header, as Kamui's */
typedef struct NLthd {
	Uint16	width, height;
	Uint32	type;
	Uint32	address;
	Sint32	globl_index;
} NLthd;

/* models */
extern void nlObjPut( Sint32 *obj ) ;
extern void nlObjPutSetFadeColor( Float r, Float g, Float b ) ;
extern void nlObjPutSetFadeColorBase( Float r, Float g, Float b ) ;
extern void nlObjPutSetFadeColorOffset( Float r, Float g, Float b ) ;
extern void nlObjPutSetSaturate( Float a, Float b ) ;
extern void nlObjPutCheapEnvMap( Sint32 *obj ) ;
extern void nlObjPutTrnsl() ;		/* the model, and how much it shows; no prototype: stg00.c leaves that out */
extern void nlObjPutSetLightDirectionF( Float x, Float y, Float z ) ;
extern void nlObjPutSetGlobalAmbience( Float a ) ;
extern void nlObjPutSetTrnslMode( Sint32 src, Sint32 dst ) ;
extern void nlObjPutSetVtxColorMode( Sint32 mode ) ;
extern void nlObjPutMvSetIntensity( Sint32 a ) ;
extern void nlObjPutMvClosedVolume( Sint32 *obj ) ;
extern void nlObjPutMvOpenedVolume( Sint32 *obj ) ;
extern Sint32 nlObjPutCheckSideCulling( Sint32 *obj ) ;
extern Sint32 nlObjPutLoadTexture( Sint32 *obj, NLthd *thd ) ;
extern void nlObjPutFreeTexture( Sint32 *obj ) ;
extern Sint32 nlSpriteLoadTexture( NLthd *thd, void *pal ) ;
extern void nlSpriteFreeTexture( NLthd *thd, void *pal ) ;
extern void nlInitPalette( void *pb, Sint32 np ) ;
extern void nlPaletteDirectMode( Sint32 mode ) ;
extern void nlSetPaletteMode( Sint32 mode ) ;
extern void nlSetPaletteData( Sint32 offset, const Uint16 *colors, Sint32 size ) ;
extern void nlObjPutSetPaletteOffset( Sint32 *obj, Sint32 offset ) ;
extern void nlObjPutMLPreCalcLight( Sint32 *obj ) ;
extern void nlObjPutMLPreCalcLightRestore( Sint32 *obj ) ;
extern void nlSetCullingVal( Float val ) ;
extern void nlLightInit( void ) ;
extern void nlLightMode( Sint32 mode ) ;
extern void nlLightSwitch( Sint32 no, Sint32 sw ) ;
extern void nlLightType( Sint32 no, Sint32 type ) ;
extern void nlLightGlobalAmbient( Float *color ) ;
extern void nlLightDiffuse( Sint32 no, Float *color ) ;
extern void nlLightDir( Sint32 no, Float x, Float y, Float z ) ;
extern void nlLightPos( Sint32 no, Float x, Float y, Float z ) ;
extern void nlLightEffectiveRadius( Sint32 no, Float radius ) ;
extern void nlLightAttenuation( Sint32 no, Float a0, Float a1, Float a2 ) ;
extern void nlLightViewTrans( void ) ;

/* the clock, as nlaGetRTC reads it */
typedef struct RTC_TIME {
	Uint16	year;		/* 0 */
	Uint8	month;		/* 2 */
	Uint8	day;		/* 3 */
	Uint8	hour;		/* 4 */
	Uint8	min;		/* 5 */
	Uint8	sec;		/* 6 */
	Uint8	wday;		/* 7 */
	Uint8	unk_08[4];
} RTC_TIME;

extern void nlaGetBootFlag( void ) ;
extern void *nlaGetSystemFlag( void ) ;
extern void nlInitLibrary( Sint32 a, Sint32 b, Sint32 c ) ;
extern void nlSysMetricsInit( void ) ;
extern void nlInitInterrupt( void ) ;
extern void nlaInitSystem( void ) ;
extern void nlaJAMMAInit( void ) ;
extern void nlaJAMMACreditInit( void ) ;
extern void nlaJAMMASetPrimaryNode( Sint32 boards ) ;
extern void nlSysSetDirectListTypeLatency2V( Sint32 a ) ;
extern void nlUseSameModifier( void ) ;
extern void nlCreateVertexBuffer( Sint32 a, Sint32 b, Sint32 c, Sint32 d ) ;
extern void nlSetFatalErrorMode( Sint32 a ) ;
extern void nlObjPutMvInit( Sint32 a ) ;
extern void nlObjPutMvSetMode( Sint32 a ) ;
extern void nlObjPutMvSetClosingMode( Sint32 a ) ;
extern void nlaGetBackupData( Sint32 a ) ;
extern void nlaGetRTC( struct RTC_TIME *time ) ;
extern void nlRandomSeed( Sint32 seed ) ;
extern void nlVtxBufScanInit( void ) ;
extern void nlSetIntrFunction( Sint32 no, void *func ) ;
extern void nlSysMetricsStart( void ) ;
extern void nlaPutLED( Uint8 led ) ;
extern void nlSetBorderColor( Sint32 a ) ;
extern void nlWaitVSync( void ) ;
extern Sint32 nlSysMetricsGetLastRenderTime( void ) ;
extern Sint32 nlRand( void ) ;
extern void nlaGetCreditData( void *credit ) ;
extern void nlaChangeCreditSequence( Sint32 a, Sint32 b ) ;
extern Sint32 nlaCheckCreditEnough( Sint32 a, Sint32 n ) ;
extern Sint32 nlaGetCreditSound( void ) ;
extern void nlaJumpTestMode( void ) ;
extern void nlaInTestMode( void ) ;
extern Uint32 nlaGetTotalTime( void ) ;
extern void nlaVblankFunction( void ) ;
extern Sint32 nlaCheckReleaseBootROM( void ) ;
extern Sint32 nlaInitUserBackup( Uint32 size, void *buf ) ;
extern void nlaUpdateUserBackup( void ) ;
extern void nlaUpdateUserBackupPart( Uint32 ofs ) ;
extern void nlaUpdateTotalTime( void ) ;
extern Uint32 nlaCheckUserBackupArea( void ) ;

/* the cart's ROM: DMA to memory */
extern void nlaROMTypeSet( Sint32 a, Sint32 b ) ;
extern void nlaReadROMDMA( Uint32 ofs, void *buf, Uint32 size, Sint32 nowait ) ;
extern Sint32 nlaCheckWaitROMDMA( void ) ;	/* 1 once the DMA is done */
extern void nlaWaitROMDMA( void ) ;			/* waits for it */

/* the host PC's files, through the debugger (development boards) */
extern Sint32 fopen( char *name ) ;
extern void fclose( Sint32 fp ) ;
extern Sint32 fread( void *buf, Sint32 size, Sint32 n, Sint32 fp ) ;

/* the sound library (libsnd): the AICA's driver, its banks and commands. 0 returned
   is success, but for nlsndPackLoadStatus */
extern Sint32 nlsndInit( Uint32 driver, Sint32 mode ) ;		/* starts the driver */
extern Sint32 nlsndPackLoad( const Sint32 *pack, Sint32 port ) ;	/* sends a bank */
extern Sint32 nlsndPackLoad_Open( const Sint32 *pack, Sint32 port, Sint32 chunk ) ;	/* starts sending one */
extern Sint32 nlsndPackLoadStatus( void ) ;				/* 1 while a bank is being sent */
extern Sint32 nlsndPackFree( Sint32 port ) ;			/* frees a bank */
extern Sint32 nlsndSystemControl( Uint16 pack, Uint32 command, Sint32 param ) ;	/* a bank's command and its value (volume) */
extern Sint32 nlsndFxControl( Uint32 pack, Uint32 command, Sint32 param ) ;	/* sets a value of the driver's (the music's loop) */
extern Sint32 nlsndSeqRequest( Uint32 request ) ;		/* sends a command */

/* its commands: nlsnd's names. A BIAS is added to the volume the sound has */
#define SND_NULL				0x0000A0
#define SND_ALL_SOUND_OFF		0x0100A0
#define SND_ALL_SONG_OFF		0x0200A0
#define SND_ALL_SE_OFF			0x0300A0
#define SND_STEREO_SW			0x0800A0
#define SND_MONO_SW				0x0900A0
#define SND_PORT_SOUND_OFF		0x1100A0	/* the one bank's */
#define SND_SONG_PAUSE			0x02A0
#define SND_SONG_CONTINUE		0x03A0
#define SND_SONG_VOLUME_BIAS	0x05A0
#define SND_FADE_IN				0x09A0
#define SND_FADE_OUT			0x0AA0
#define SND_SE_VOLUME_BIAS		0x11A0

/* the NAOMI library's work the game reads */
/* Kamui2's state, as words */
#define KMI_EOR_TIME_OUT	( 0x78C / 4 )	/* how long to wait for a render to end */
extern Uint32 kmiExtension[] ;
extern Sint32 nl_vwait_count ;	/* the frames of CPU a frame may take */

extern Sint32 nlaCoinSwitch1 ;			/* the service switches, */
extern Sint32 nlaCoinSwitch2 ;			/* of the first I/O board and the second */
extern Sint32 nlaTestMode ;
extern Uint8 nlaInput6149[] ;			/* the 315-6149's inputs; [5] the DIP switches, active low */

/* the matrix and vector routines (0C10C8A0-0C10DEC0), hand-written and in no SDK: most likely
   Tecmo's own. Angles are 65536ths of a turn */

/* the compiler's own */
#define fabs( x )	_builtin_fabsf( x )
#define sqrt( x )	_builtin_sqrtf( x )

#endif
