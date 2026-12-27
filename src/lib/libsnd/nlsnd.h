/* libsnd's declarations: what the sound driver calls share. */
#ifndef NLSND_H
#define NLSND_H

#include "types.h"

/* the sound memory as the main CPU sees it, and as the G2 bus does */
#define NLSND_RAM	0xA0800000
#define NLSND_G2_BASE	0x5F800000

/* how many ports hold a pack, how many streams there are and how many handles of copies */
#define SND_PORTS	8
#define SND_STREAMS	8
#define SND_G2_HANDLES	16

/* the words of the head of a sound pack */
#define PACK_MAGIC	0	/* "DTPK" */
#define PACK_ID	1
#define PACK_SIZE	2

/* where the head of a stream has its values, and how long it is */
#define HD_MAGIC	0x00	/* "SPSD" */
#define HD_BUFSIZE	0x07	/* in units of 16 bytes */
#define HD_FORMAT	0x08	/* 0 is 16 bits, 1 is 8 bits and 2 or 3 is 4 bits */
#define HD_CHS	0x09	/* 0 is 1 channel, 1 is 2 and 2 is 4 */
#define HD_SIZE	0x0C	/* a word */
#define HD_LOOP	0x16	/* a halfword */
#define HD_UNK_1E	0x1E
#define HD_UNK_1F	0x1F
#define HD_OCTFNS	0x22	/* a halfword */
#define HD_FREQ	0x2A	/* a halfword */
#define HD_GAIN	0x30	/* from here on 4 bytes for each of the 4 channels */
#define HD_VOL	0x31
#define HD_PAN	0x32
#define HD_FX	0x33
#define HD_LENGTH	0x40

/* a handle of a copy into the sound memory */
typedef struct SNDG2HANDLE {
	Sint32	state;		/* 1 when open */
	Sint32	unk_04[3];
} SNDG2HANDLE;

/* where the sound CPU's program has its length and the places it names in the memory */
#define DRIVER_SIZE	0x54
#define DRIVER_FREE_TOP	0x80	/* where its word for the first free byte of sound memory is, less 0x10 */
#define DRIVER_BASE	0x84	/* where the packs start */
#define DRIVER_VERSION	0xC4

extern Sint32 nlsndBlockMove( Uint32 dst, Uint32 src, Uint32 size );
extern Sint32 nlsndBlockMoveStatus( void );
extern Sint32 nlsndCheckPackLoadError( const Sint32 *pack, Sint32 port );
extern Uint32 nlsndPackLoadInit( Sint32 port, Sint32 id, Sint32 size, Sint32 *after );
extern Sint32 nlsndCheckPackFreeError( Sint32 port );
extern Uint32 nlsndPackFreeInit( Sint32 port, Sint32 size, Sint32 *after );
extern Sint32 nlsndInit( Uint32 driver, Sint32 mode );
extern Sint32 nlsndPackLoad( const Sint32 *pack, Sint32 port );
extern Sint32 nlsndPackLoad_Open( const Sint32 *pack, Sint32 port, Sint32 chunk );
extern Sint32 nlsndPackLoadLock_Open( const Sint32 *pack, Sint32 port, Sint32 chunk );
extern Sint32 nlsndPackLoad_Write( const Uint32 *data );
extern Sint32 nlsndPackLoadStatus( void );
extern Sint32 nlsndPackFree( Sint32 port );
extern Sint32 nlsndPackFreeBG( Sint32 port );
extern Sint32 nlsndSystemControl( Uint16 pack, Uint32 command, Sint32 param );
extern Sint32 nlsndControlChange( Uint32 pack, Uint32 midich, Uint32 command, Sint32 param );
extern Sint32 nlsndIcsControl( Sint32 pack, Uint32 command, Sint32 param );
extern Sint32 nlsndFxControl( Uint32 pack, Uint32 command, Sint32 param );
extern Sint32 nlsndGdControl( Uint32 command, Sint32 param );
extern Sint32 nlsndSeqRequest( Uint32 request );
extern Sint32 nlsndDriverMidiReqNum( void );
extern Sint32 nlsndDriverStatus( void );
extern Sint32 nlsndRemainMem( void );
extern const char *nlsndVersion( void );
extern Sint32 nlsndStreamInit( Sint16 mono, Sint16 stereo, Sint16 mode );
extern Uint8 *nlsndStreamGetHdInfo( Uint8 *hd, Sint32 *size );
extern void nlsndStreamSetHdInfo( Sint16 stream, const Uint8 *hd );
extern Uint32 nlsndStreamGetBufInfo( Sint16 stream, Sint16 side, Sint32 *size );
extern Sint32 nlsndStreamGetFreq( Sint16 stream );
extern Sint32 nlsndStreamGetBitSize( Sint16 stream );
extern Uint32 nlsndStreamGetPlayPos( Sint16 stream );
extern Sint16 nlsndStreamOpen( Sint16 type );
extern void nlsndStreamClose( Sint16 stream );
extern void nlsndStreamStart( Sint16 stream );
extern void nlsndStreamStop( Sint16 stream );
extern void nlsndStreamPause( Sint16 stream );
extern void nlsndStreamContinue( Sint16 stream );
extern void nlsndStreamGenerateHdInfo( Uint8 *hd );
extern void nlsndStreamSetHdOctFns( Uint8 *hd, Sint16 oct, Sint16 fns );
extern void nlsndStreamSetHdChs( Uint8 *hd, Sint16 chs );
extern void nlsndStreamSetHdVol( Uint8 *hd, Sint16 ch, Sint16 vol );
extern void nlsndStreamSetHdPan( Uint8 *hd, Sint16 ch, Sint16 pan );
extern void nlsndStreamSetHdBitSize( Uint8 *hd, Sint16 bits );
extern void nlsndStreamSetHdFx( Uint8 *hd, Sint16 send, Sint16 level );
extern void nlsndStreamSetHdGain( Uint8 *hd, Sint16 gain );
extern Sint32 nlsndStreamGetParam( const Uint8 *hd, Sint32 command, Sint16 ch );
extern void nlsndStreamChgVol( Sint16 stream, Sint16 ch, Sint16 vol );
extern void nlsndStreamChgVolBias( Sint16 stream, Sint16 bias );
extern void nlsndStreamChgPan( Sint16 stream, Sint16 ch, Sint16 pan );
extern void nlsndStreamTranspose( Sint16 stream, Sint16 oct );
extern void nlsndStreamDetune( Sint16 stream, Sint16 fns );
extern void nlsndStreamChgFx( Sint16 stream, Sint16 send, Sint16 level );
extern void nlsndStreamChgFilter( Sint16 stream, Sint16 cutoff, Sint16 q );
extern void nlsndG2DmaInit( void );
extern void nlsndSetG2TransMode( Sint32 mode );
extern Sint32 nlsndGetG2TransMode( void );
extern SNDG2HANDLE *nlsndG2DmaHandleOpen( void );
extern Sint32 nlsndG2DmaHandleClose( SNDG2HANDLE *handle );
extern Sint32 nlsndG2DmaRequest( SNDG2HANDLE *handle, const Uint32 *src, Uint32 *dst, Uint32 size );
extern Sint32 nlsndG2DmaGetStatus( const SNDG2HANDLE *handle );

#endif
