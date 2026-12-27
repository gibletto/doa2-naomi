/* libsnd: the NAOMI library's sound driver calls, in its version 0.87 of June 1999. Loads the sound
   CPU's program and the sound packs into the AICA's memory, and sends it requests through a mailbox
   in that memory. Built without optimisation. */
#include "nlsnd.h"

/* the uncached view of memory */
#define P2_AREA		0xA0000000

/* the AICA's registers: the memory mode and the sound CPU's reset */
#define SND_MODE	( *( volatile Uint32 * )0xA0702800 )
#define SND_CTRL	( *( volatile Uint32 * )0xA0702C00 )

/* the mailbox words */
#define SND_RAM_MODE	( *( volatile Uint32 * )0xA0800050 )
#define SND_READY	( *( volatile Uint32 * )0xA080005C )
#define SND_PORT_ID	( ( volatile Sint32 * )0xA0800060 )
#define SND_MEM_SIZE	( *( volatile Sint32 * )0xA0800088 )
#define SND_STREAM_MEM	( *( volatile Uint32 * )0xA080008C )
#define SND_MOVE_DST	( *( volatile Uint32 * )0xA0800090 )
#define SND_MOVE_SRC	( *( volatile Uint32 * )0xA0800094 )
#define SND_MOVE_SIZE	( *( volatile Uint32 * )0xA0800098 )
#define SND_STREAM_MONO	( *( volatile Uint32 * )0xA08000A0 )
#define SND_STREAM_STEREO	( *( volatile Uint32 * )0xA08000A4 )
#define SND_STREAM_UNIT	( *( volatile Uint32 * )0xA08000A8 )
#define SND_LOAD_GO	( *( volatile Uint32 * )0xA08000B0 )
#define SND_LOAD_ACK	( *( volatile Uint32 * )0xA08000B4 )
#define SND_STATUS	( *( volatile Sint32 * )0xA08000E8 )
#define SND_REQ_COUNT	( *( volatile Sint32 * )0xA08000EC )
#define SND_RING_BASE	( ( volatile Uint32 * )0xA0800400 )
#define SND_RING_END	( ( volatile Uint32 * )0xA0800500 )

/* what the main CPU shares with the driver of a stream: the addresses of the registers of its
   channels, where its buffers are in the sound memory, where it is playing and its head */
#define SND_BOX( stream )	( 0xA0800100 + ( stream ) * BOX_LENGTH )
#define SND_BOX_WORD( stream, ofs )	( 0xA0800100 + ( ofs ) + ( stream ) * BOX_LENGTH )
#define BOX_CH		0x04
#define BOX_BUF0	0x0C
#define BOX_BUF1	0x10
#define BOX_POS		0x14
#define BOX_HD		0x20
#define BOX_LENGTH	0x60

/* a word at an address */
#define WORD( addr )	( *( volatile Uint32 * )( addr ) )

/* a word of the sound CPU's program */
#define DRIVER_WORD( driver, ofs )	( *( const Uint32 * )( ( driver ) + ( ofs ) ) )

/* how many polls of the driver before giving up, and what a call gives back then */
#define SND_TIMEOUT	0x400000
#define SND_ERR_TIMEOUT	-256

/* the states of a load or free by slices: the step in the low byte, what is done in the next */
#define SND_STATE_LOAD		0x0001
#define SND_STATE_FREE		0x0101
#define SND_STATE_LOCK		0x1001
#define SND_STATE_WRITE		0x1004
#define SND_MODE_LOAD		0x0000
#define SND_MODE_FREE		0x0100

/* the smallest driver the library takes, and the biggest buffer of a stream */
#define SND_DRIVER_MIN		0x6A4
#define SND_STREAM_MAX_SIZE	0x4000

/* the requests: the bit that marks one, the block move, the pack's and the streams' */
#define SND_REQ_VALID		0x80
#define SND_REQ_MOVE		0x2000A0
#define SND_REQ_PACK		0x18A0
#define SND_REQ_STREAM_INIT	0x00A1
#define SND_REQ_STREAM_START	0x01A1
#define SND_REQ_STREAM_STOP	0x02A1
#define SND_REQ_STREAM_OCT	0x08A1
#define SND_REQ_STREAM_FNS	0x09A1
#define SND_REQ_STREAM_CUTOFF	0x0AA1
#define SND_REQ_STREAM_Q	0x0BA1
#define SND_REQ_STREAM_BIAS	0x0CA1
#define SND_REQ_STREAM_VOL	0x00A2
#define SND_REQ_STREAM_PAN	0x01A2
#define SND_REQ_STREAM_FXLEVEL	0x02A2
#define SND_REQ_STREAM_FXSEND	0x03A2
#define SND_REQ_SIDE		0x0800	/* the stream's second channel */

/* a port's pack in the sound memory: its id, where it starts and how long it is */
typedef struct SNDSLOT {
	Sint32	id;		/* -1 when free */
	Sint32	start;
	Sint32	size;
} SNDSLOT;

/* a stream the driver plays: its state, its format and where its buffers and registers are */
typedef struct SNDSTREAM {
	Sint8	state;		/* -1 when there is none, 1 when open */
	Sint8	playing;
	Sint16	bits;
	Uint32	buf[2];		/* the buffers as the main CPU sees them */
	Uint32	freq;
	volatile Uint32 *pos;	/* where the driver writes how far it is */
	Uint32	ch;		/* where the addresses of its channels' registers are */
} SNDSTREAM;

static Sint32 snd_busy;
static volatile Uint32 *snd_ring;
static Uint32 snd_base;
static Sint32 *snd_free_top;	/* the driver's word for the first byte of sound memory it leaves free */
static Sint32 snd_ram_size;
static Sint32 snd_used;
static Sint32 snd_stream_size;
static Sint32 snd_state;
static Sint32 snd_load_chunk;
static Sint32 snd_load_left;
static Sint32 snd_load_after;
static const Uint32 *snd_load_src;
static Uint32 *snd_load_dst;
static Sint32 snd_g2_mode;
static Uint32 snd_driver_size;
static SNDSTREAM snd_stream[SND_STREAMS];
static SNDSLOT snd_slot[SND_PORTS];
static SNDG2HANDLE snd_g2_handle[SND_G2_HANDLES];

const char nlsnd_version[] = "libsnd0.87-19990608";

/* Has the driver move a block of the sound memory. */
Sint32 nlsndBlockMove( Uint32 dst, Uint32 src, Uint32 size )
{
	register Sint32 i;

	SND_MOVE_DST = dst + NLSND_G2_BASE;
	SND_MOVE_SRC = src + NLSND_G2_BASE;
	SND_MOVE_SIZE = size;
	for( i = 0; i < SND_TIMEOUT; i++ )
		if( nlsndSeqRequest( SND_REQ_MOVE ) == 0 )
			goto done;
	return SND_ERR_TIMEOUT;
done:
	return 0;
}

/* Whether the driver is still moving the block. */
Sint32 nlsndBlockMoveStatus( void )
{
	if( SND_MOVE_SIZE )
		return 1;
	return 0;
}

/* Checks a pack and its port before it is loaded: the port's number, the pack's tag, the port's use,
   the room in the sound memory and a load in progress. */
Sint32 nlsndCheckPackLoadError( const Sint32 *pack, Sint32 port )
{
	Sint32 mem;
	Sint32 size;
	Sint32 i;
	Sint32 error;	/* not used */
	const char *magic;
	const char *tag;

	if( port < 0 || port >= SND_PORTS )
		return -1;
	magic = (const char *)&pack[PACK_MAGIC];
	tag = "DTPK";
	for( i = 0; i < 4; i++ )
		if( *magic++ != *tag++ )
			return -2;
	if( snd_slot[port].id != -1 )
		return -3;
	size = pack[PACK_SIZE];
	mem = SND_MEM_SIZE;
	if( size + snd_used > mem )
		return -4;
	if( snd_state )
		return -5;
	return 0;
}

/* Puts a pack into its port's slot: after the packs before it, and moves the packs behind it up
   by its length. Gives back where it starts and, in *after, how long the packs behind it are. */
Uint32 nlsndPackLoadInit( Sint32 port, Sint32 id, Sint32 size, Sint32 *after )
{
	Sint32 behind;
	Sint32 i;
	Sint32 start;

	snd_used += size;
	snd_slot[port].id = id;
	snd_slot[port].size = size;
	SND_PORT_ID[port] = id;
	start = behind = 0;
	for( i = port - 1; i >= 0; i-- ){
		if( snd_slot[i].id != -1 ){
			start = snd_slot[i].start + snd_slot[i].size;
			break;
		}
	}
	if( start == 0 )
		start = snd_base;
	snd_slot[port].start = start;
	for( i = port + 1; i < SND_PORTS; i++ ){
		if( snd_slot[i].id != -1 ){
			behind += snd_slot[i].size;
			snd_slot[i].start += size;
		}
	}
	*after = behind;
	return start;
}

/* Checks a port before its pack is freed: the port's number and that it holds a pack. */
Sint32 nlsndCheckPackFreeError( Sint32 port )
{
	if( port < 0 || port >= SND_PORTS )
		return -1;
	if( snd_slot[port].id == -1 )
		return -2;
	return 0;
}

/* Takes a pack out of its port's slot and moves the packs behind it down by its length. Gives
   back where the first of them started and, in *after, how long they are. */
Uint32 nlsndPackFreeInit( Sint32 port, Sint32 size, Sint32 *after )
{
	Sint32 behind;
	Sint32 i;
	Sint32 first;

	snd_used -= size;
	snd_slot[port].id = -1;
	SND_PORT_ID[port] = -1;
	first = behind = 0;
	for( i = port + 1; i < SND_PORTS; i++ ){
		if( snd_slot[i].id != -1 ){
			if( first == 0 )
				first = snd_slot[i].start;
			behind += snd_slot[i].size;
			snd_slot[i].start -= size;
		}
	}
	*after = behind;
	return first;
}

/* Starts the sound CPU with its program and the memory mode (0 for 2M, 0x200 for 8M). */
Sint32 nlsndInit( Uint32 driver, Sint32 mode )
{
	register Uint32 i;
	register Uint32 val;
	register const Uint32 *src;
	register volatile Uint32 *dst;
	Sint32 error, n;	/* not used */

	snd_driver_size = ( (const Uint32 *)driver )[DRIVER_VERSION / 4];
	if( snd_driver_size < SND_DRIVER_MIN )
		return -1;
	if( mode == 0 )
		snd_ram_size = 0x200000;
	else if( mode == 0x200 )
		snd_ram_size = 0x800000;
	else
		return -2;
	SND_MODE = mode;
	val = SND_CTRL;
	val = ( val & 0xFFFE ) | 1;
	SND_CTRL = val;
	src = (const Uint32 *)driver;
	dst = (volatile Uint32 *)NLSND_RAM;
	val = DRIVER_WORD( driver, DRIVER_SIZE );
	for( i = 0; i < val >> 2; i++ )
		*dst++ = *src++;
	SND_RAM_MODE = mode;
	dst = (volatile Uint32 *)SND_PORT_ID;
	for( i = 0; i < SND_PORTS; i++ ){
		do {
			*dst = -1;
		} while( *dst != -1 );
		dst++;
	}
	val = SND_CTRL;
	val &= 0xFFFE;
	SND_CTRL = val;
	for( i = 0; i < SND_PORTS; i++ ){
		snd_slot[i].id = -1;
		snd_slot[i].start = 0;
		snd_slot[i].size = 0;
	}
	for( i = 0; i < SND_STREAMS; i++ ){
		snd_stream[i].state = -1;
		snd_stream[i].playing = 0;
		snd_stream[i].buf[0] = snd_stream[i].buf[1] = -1;
	}
	snd_base = NLSND_RAM + DRIVER_WORD( driver, DRIVER_BASE );
	snd_free_top = (Sint32 *)( NLSND_RAM + 0x10 + DRIVER_WORD( driver, DRIVER_FREE_TOP ) );
	snd_ring = SND_RING_BASE;
	snd_used = 0;
	snd_state = 0;
	snd_busy = 0;
	while( SND_READY == 0 )
		;
	return 0;
}

/* Puts the pack whole into the sound memory, and waits for the driver to take it. */
Sint32 nlsndPackLoad( const Sint32 *pack, Sint32 port )
{
	register Sint32 i;
	register const Uint32 *src;
	register volatile Uint32 *dst;
	Uint32 start;
	Uint32 size;
	Sint32 id;
	Sint32 error;
	Sint32 after;

	if( ( error = nlsndCheckPackLoadError( pack, port ) ) != 0 )
		return error;
	size = pack[PACK_SIZE];
	id = pack[PACK_ID];
	start = nlsndPackLoadInit( port, id, size, &after );
	for( i = 0; i < SND_TIMEOUT; i++ )
		if( nlsndSeqRequest( SND_REQ_PACK ) == 0 )
			goto requested;
	return SND_ERR_TIMEOUT;
requested:
	for( i = 0; i < SND_TIMEOUT; i++ )
		if( SND_LOAD_ACK )
			goto ready;
	return SND_ERR_TIMEOUT;
ready:
	if( after ){
		if( ( error = nlsndBlockMove( start, start + size, after ) ) != 0 )
			return error;
		while( nlsndBlockMoveStatus() )
			;
	}
	src = (const Uint32 *)pack;
	dst = (volatile Uint32 *)start;
	for( i = 0; i < size >> 2; i++ )
		*dst++ = *src++;
	SND_LOAD_GO = 1;
	for( i = 0; i < SND_TIMEOUT; i++ )
		if( SND_LOAD_ACK == 0 )
			goto loaded;
	return SND_ERR_TIMEOUT;
loaded:
	SND_LOAD_GO = 0;
	return 0;
}

/* Starts a load by slices: nlsndPackLoadStatus moves the pack, chunk words each call. */
Sint32 nlsndPackLoad_Open( const Sint32 *pack, Sint32 port, Sint32 chunk )
{
	Sint32 size;
	Sint32 id;
	Sint32 error;
	Sint32 after;

	if( ( error = nlsndCheckPackLoadError( pack, port ) ) != 0 )
		return error;
	size = pack[PACK_SIZE];
	id = pack[PACK_ID];
	snd_load_dst = (Uint32 *)nlsndPackLoadInit( port, id, size, &after );
	snd_load_src = (const Uint32 *)pack;
	snd_state = SND_STATE_LOAD;
	snd_load_chunk = chunk;
	snd_load_left = size;
	snd_load_after = after;
	return 0;
}

/* The same for a pack that the caller sends with nlsndPackLoad_Write. */
Sint32 nlsndPackLoadLock_Open( const Sint32 *pack, Sint32 port, Sint32 chunk )
{
	Sint32 size;
	Sint32 id;
	Sint32 error;
	Sint32 after;

	if( ( error = nlsndCheckPackLoadError( pack, port ) ) != 0 )
		return error;
	size = pack[PACK_SIZE];
	id = pack[PACK_ID];
	snd_load_dst = (Uint32 *)nlsndPackLoadInit( port, id, size, &after );
	snd_state = SND_STATE_LOCK;
	snd_load_chunk = chunk;
	snd_load_left = size;
	snd_load_after = after;
	return 0;
}

/* Takes a slice of the pack. Gives back 1 while more is due, 0 when the pack is whole. */
Sint32 nlsndPackLoad_Write( const Uint32 *data )
{
	Sint32 i;
	const Uint32 *src;

	if( snd_state != SND_STATE_WRITE )
		return -1;
	src = data;
	for( i = 0; i < snd_load_chunk; i++ ){
		*snd_load_dst++ = *src++;
		if( ( snd_load_left -= 4 ) == 0 ){
			SND_LOAD_GO = 1;
			snd_state++;
			return 0;
		}
	}
	return 1;
}

/* Goes on with the load or free that was opened. Gives back -1 when there is none, 1 while it
   is going on and 0 when it is done. */
Sint32 nlsndPackLoadStatus( void )
{
	Sint32 i;
	Sint32 mode;

	switch( snd_state & 0xFF ){
	case 0:
		return -1;
	case 1:
		while( nlsndSeqRequest( SND_REQ_PACK ) == -1 )
			;
		snd_state++;
		return 1;
	case 2:
		if( SND_LOAD_ACK == 0 )
			return 1;
		if( snd_load_after )
			nlsndBlockMove( (Uint32)snd_load_dst, (Uint32)snd_load_dst + snd_load_left, snd_load_after );
		snd_state++;
		return 1;
	case 3:
		if( nlsndBlockMoveStatus() )
			return 1;
		snd_state++;
	case 4:
		if( ( mode = snd_state & 0xFF00 ) == SND_MODE_LOAD ){
			for( i = 0; i < snd_load_chunk; i++ ){
				*snd_load_dst++ = *snd_load_src++;
				if( ( snd_load_left -= 4 ) == 0 ){
					SND_LOAD_GO = 1;
					snd_state++;
					return 1;
				}
			}
		} else if( mode == SND_MODE_FREE ){
			SND_LOAD_GO = 1;
			snd_state++;
		} else
			return 0;
		return 1;
	case 5:
		if( SND_LOAD_ACK )
			return 1;
		SND_LOAD_GO = 0;
		snd_state = 0;
		return 0;
	}
}

/* Takes the pack of a port out of the sound memory and waits for the driver. */
Sint32 nlsndPackFree( Sint32 port )
{
	Uint32 first;
	Sint32 i;
	Sint32 after;
	Sint32 size;
	Sint32 error;

	if( ( error = nlsndCheckPackFreeError( port ) ) != 0 )
		return error;
	size = snd_slot[port].size;
	first = nlsndPackFreeInit( port, size, &after );
	for( i = 0; i < SND_TIMEOUT; i++ )
		if( nlsndSeqRequest( SND_REQ_PACK ) == 0 )
			goto requested;
	return SND_ERR_TIMEOUT;
requested:
	for( i = 0; i < SND_TIMEOUT; i++ )
		if( SND_LOAD_ACK )
			goto ready;
	return SND_ERR_TIMEOUT;
ready:
	if( first ){
		if( ( error = nlsndBlockMove( first, first - size, after ) ) != 0 )
			return error;
		while( nlsndBlockMoveStatus() )
			;
	}
	SND_LOAD_GO = 1;
	for( i = 0; i < SND_TIMEOUT; i++ )
		if( SND_LOAD_ACK == 0 )
			goto freed;
	return SND_ERR_TIMEOUT;
freed:
	SND_LOAD_GO = 0;
	return 0;
}

/* Starts a free that nlsndPackLoadStatus goes on with. */
Sint32 nlsndPackFreeBG( Sint32 port )
{
	Sint32 size;
	Sint32 error;
	Sint32 after;

	if( ( error = nlsndCheckPackFreeError( port ) ) != 0 )
		return error;
	size = snd_slot[port].size;
	snd_load_dst = (Uint32 *)nlsndPackFreeInit( port, size, &after );
	snd_state = SND_STATE_FREE;
	snd_load_left = -size;
	snd_load_after = after;
	return 0;
}

/* Sends one of the system's commands for a pack. The parameter is added to the request in the
   place the command wants it. */
Sint32 nlsndSystemControl( Uint16 pack, Uint32 command, Sint32 param )
{
	register Uint32 request;

	request = ( ( pack & 15 ) << 24 ) + command;
	if( command & 0xFF00 ){
		switch( command ){
		case 0x01A0:
		case 0x04A0:
		case 0x09A0:
		case 0x0AA0:
		case 0x10A0:
			request += ( param & 127 ) << 16;
			break;
		case 0x05A0:
		case 0x06A0:
		case 0x07A0:
		case 0x11A0:
			request += ( ( param + 64 ) & 127 ) << 16;
			break;
		case 0x1BA0:
			request += ( param & 15 ) << 16;
			break;
		case 0x30A0:
			request += ( ( param - 1 ) & 15 ) << 16;
			break;
		}
	}
	return nlsndSeqRequest( request );
}

/* The same for a MIDI channel of the pack. */
Sint32 nlsndControlChange( Uint32 pack, Uint32 midich, Uint32 command, Sint32 param )
{
	register Uint32 request;

	request = ( ( midich - 1 ) & 15 ) + ( ( pack & 15 ) << 24 ) + command;
	switch( command ){
	case 0x01B0:
	case 0x02B0:
	case 0x07B0:
	case 0x27B0:
		request += ( param & 127 ) << 16;
		break;
	case 0x0AB0:
	case 0x2AB0:
		request += ( ( param + 64 ) & 127 ) << 16;
		break;
	default:
		return -2;
	}
	return nlsndSeqRequest( request );
}

/* The same for the pack's ICS. */
Sint32 nlsndIcsControl( Sint32 pack, Uint32 command, Sint32 param )
{
	register Uint32 request;
	register Sint32 error;

	request = ( ( pack & 15 ) << 8 ) + command;
	switch( command ){
	case 0x00A5:
		request = ( ( pack & 15 ) << 8 ) + ( ( param & 0x7F00 ) << 8 ) + 0x70A5;
		if( ( error = nlsndSeqRequest( request ) ) != 0 )
			return error;
		request = ( ( pack & 15 ) << 8 ) + ( ( param & 127 ) << 16 ) + 0x00A5;
		break;
	case 0x10A5:
		request += ( param & 127 ) << 16;
		break;
	case 0x20A5:
	case 0x30A5:
	case 0x40A5:
	case 0x00A7:
	case 0x10A7:
		request += ( ( param + 64 ) & 127 ) << 16;
		break;
	case 0x50A5:
		request += ( param & 15 ) << 16;
		break;
	case 0x00A6:
		request += ( ( param & 127 ) << 16 ) + ( ( param & 0x80 ) << 5 );
		break;
	default:
		return -2;
	}
	return nlsndSeqRequest( request );
}

/* The same for the pack's FX. */
Sint32 nlsndFxControl( Uint32 pack, Uint32 command, Sint32 param )
{
	register Uint32 request;
	register Sint32 error;

	request = ( ( pack & 15 ) << 8 ) + command;
	switch( command ){
	case 0x00A4:
		request = ( ( param & 0x7F00 ) << 8 ) + 0x70A4;
		if( ( error = nlsndSeqRequest( request ) ) != 0 )
			return error;
		request = ( ( param & 127 ) << 16 ) + 0x00A4;
		break;
	case 0x10A4:
		request += ( param & 15 ) << 16;
		break;
	case 0x20A4:
		request += ( ( param + 64 ) & 127 ) << 16;
		break;
	default:
		return -2;
	}
	return nlsndSeqRequest( request );
}

/* The same for the GD-ROM's volume: sends the request and then its second half. */
Sint32 nlsndGdControl( Uint32 command, Sint32 param )
{
	register Uint32 request;
	register Sint32 error;

	request = command;
	switch( request ){
	case 0x00A3:
		request += ( param & 15 ) << 16;
		if( ( error = nlsndSeqRequest( request ) ) != 0 )
			return error;
		request += 0x100;
		return nlsndSeqRequest( request );
	default:
		return -2;
	}
}

/* Puts a request in the driver's ring of requests. Gives back -1 when the ring is full, -2 when
   it isn't a request and -3 while another call is in the ring. */
Sint32 nlsndSeqRequest( Uint32 request )
{
	Sint32 result;

	result = 0;
	if( snd_busy )
		return -3;
	snd_busy = -1;
	if( !( request & SND_REQ_VALID ) ){
		result = -2;
		goto done;
	}
	if( *snd_ring ){
		result = -1;
		goto done;
	}
	*snd_ring++ = request;
	if( snd_ring == SND_RING_END )
		snd_ring = SND_RING_BASE;
done:
	snd_busy = 0;
	return result;
}

/* How many requests the driver has got. */
Sint32 nlsndDriverMidiReqNum( void )
{
	return SND_REQ_COUNT;
}

/* The driver's status word. */
Sint32 nlsndDriverStatus( void )
{
	return SND_STATUS;
}

/* How much of the sound memory is left. */
Sint32 nlsndRemainMem( void )
{
	return SND_MEM_SIZE - snd_used;
}

/* The library's version, as a text. */
const char *nlsndVersion( void )
{
	return nlsnd_version;
}

/* Sets up the streams: how many of one buffer and of two, and how the sound memory left over is
   shared out between their buffers. */
Sint32 nlsndStreamInit( Sint16 mono, Sint16 stereo, Sint16 mode )
{
	Uint32 size;
	Sint32 unit;
	Sint32 mem;
	Uint32 box;
	Sint32 start;
	Sint16 i;
	Sint16 count;

	if( mode )
		return -2;
	count = mono + stereo * 2;
	if( count > SND_STREAMS )
		return -1;
	for( i = 0; i < SND_STREAMS; i++ )
		if( snd_stream[i].state == 1 )
			return -3;
	SND_STREAM_MONO = mono;
	SND_STREAM_STEREO = stereo;
	size = SND_STREAM_MEM;
	if( count ){
		if( ( snd_stream_size = ( size - count * 64 ) / count & 0x7FFFFFE0 ) > SND_STREAM_MAX_SIZE )
			snd_stream_size = SND_STREAM_MAX_SIZE;
		unit = snd_stream_size + 64;
		if( ( start = *snd_free_top ) & 31 )
			start = ( start & -32 ) + 32;
		mem = snd_ram_size - unit - start;
		box = SND_BOX( 0 );
	} else {
		unit = 0;
		snd_stream_size = 0;
	}
	SND_STREAM_UNIT = unit;
	for( i = 0; i < mono; i++ ){
		snd_stream[i].state = snd_stream[i].playing = 0;
		snd_stream[i].buf[0] = NLSND_RAM + mem;
		WORD( box + BOX_BUF0 ) = mem;
		mem -= unit;
		snd_stream[i].buf[1] = 0;
		WORD( box + BOX_BUF1 ) = 0;
		snd_stream[i].pos = (volatile Uint32 *)( box + BOX_POS );
		snd_stream[i].ch = box + BOX_CH;
		box += BOX_LENGTH;
	}
	for( ; i < mono + stereo; i++ ){
		snd_stream[i].state = snd_stream[i].playing = 0;
		snd_stream[i].buf[1] = NLSND_RAM + mem;
		WORD( box + BOX_BUF1 ) = mem;
		mem -= unit;
		snd_stream[i].buf[0] = NLSND_RAM + mem;
		WORD( box + BOX_BUF0 ) = mem;
		mem -= unit;
		snd_stream[i].pos = (volatile Uint32 *)( box + BOX_POS );
		snd_stream[i].ch = box + BOX_CH;
		box += BOX_LENGTH;
	}
	for( ; i < SND_STREAMS; i++ ){
		snd_stream[i].state = -1;
		snd_stream[i].playing = 0;
		snd_stream[i].buf[0] = snd_stream[i].buf[1] = -1;
	}
	nlsndSeqRequest( SND_REQ_STREAM_INIT );
	return 0;
}

/* Gives back the head of a stream and, in *size, how big its buffers are. */
Uint8 *nlsndStreamGetHdInfo( Uint8 *hd, Sint32 *size )
{
	Uint8 *p;

	p = hd;
	*size = p[HD_BUFSIZE] << 4;
	return p;
}

/* Gives the stream its head: the format of its data and what to play on each channel. */
void nlsndStreamSetHdInfo( Sint16 stream, const Uint8 *hd )
{
	Sint16 i;
	Sint16 format;
	const Uint32 *src;
	volatile Uint32 *dst;

	if( snd_stream[stream].state != 1 )
		return;
	if( snd_stream[stream].playing )
		return;
	src = (const Uint32 *)hd;
	dst = (volatile Uint32 *)SND_BOX( stream ) + BOX_HD / 4;
	for( i = 0; i < HD_LENGTH / sizeof( Uint32 ); i++ )
		*dst++ = *src++;
	snd_stream[stream].freq = ( (const Uint16 *)hd )[HD_FREQ / 2];
	format = hd[HD_FORMAT];
	switch( format ){
	case 0:
		snd_stream[stream].bits = 16;
		break;
	case 1:
		snd_stream[stream].bits = 8;
		break;
	case 2:
	case 3:
		snd_stream[stream].bits = 4;
		break;
	}
	return;
}

/* Gives back the start of the stream's buffer on one side and, in *size, how big it is. */
Uint32 nlsndStreamGetBufInfo( Sint16 stream, Sint16 side, Sint32 *size )
{
	if( snd_stream[stream].state != 1 )
		return 0;
	*size = snd_stream_size;
	return snd_stream[stream].buf[side];
}

/* The frequency the stream plays at. */
Sint32 nlsndStreamGetFreq( Sint16 stream )
{
	if( snd_stream[stream].state != 1 )
		return 0;
	return snd_stream[stream].freq;
}

/* How many bits each sample of the stream has. */
Sint32 nlsndStreamGetBitSize( Sint16 stream )
{
	if( snd_stream[stream].state != 1 )
		return 0;
	return snd_stream[stream].bits;
}

/* Where the driver is in the stream's buffer. */
Uint32 nlsndStreamGetPlayPos( Sint16 stream )
{
	Uint32 pos;

	if( snd_stream[stream].state != 1 )
		return 0;
	if( !snd_stream[stream].playing )
		return 0;
	pos = *snd_stream[stream].pos;
	return pos;
}

/* Takes a stream that is free: type 1 is one with a buffer, type 2 one with two. Gives back its
   number, or -1 when there is none. */
Sint16 nlsndStreamOpen( Sint16 type )
{
	Sint32 n;	/* not used */
	Sint16 i;
	Sint16 found;

	found = 0;
	if( type == 1 ){
		for( i = 0; i < SND_STREAMS; i++ ){
			if( snd_stream[i].state == 0 && snd_stream[i].buf[1] == 0 ){
				found = 1;
				break;
			}
		}
		if( !found )
			return -1;
	} else if( type == 2 ){
		for( i = 0; i < SND_STREAMS; i++ ){
			if( snd_stream[i].state == 0 && snd_stream[i].buf[1] ){
				found = 1;
				break;
			}
		}
		if( !found )
			return -1;
	} else
		return -1;
	snd_stream[i].state = 1;
	return i;
}

/* Gives the stream back. */
void nlsndStreamClose( Sint16 stream )
{
	if( snd_stream[stream].state != 1 )
		return;
	if( snd_stream[stream].playing )
		return;
	snd_stream[stream].state = 0;
	return;
}

/* Starts the stream playing. */
void nlsndStreamStart( Sint16 stream )
{
	Uint32 request;

	if( snd_stream[stream].state != 1 )
		return;
	if( snd_stream[stream].playing )
		return;
	request = ( stream << 12 ) + SND_REQ_STREAM_START;
	nlsndSeqRequest( request );
	snd_stream[stream].playing = 1;
	return;
}

/* Stops the stream: waits for the driver to give its channels, and has them keyed off. */
void nlsndStreamStop( Sint16 stream )
{
	register Uint32 reg;
	register Uint32 reg2;
	register Uint32 val;
	register Uint32 val2;
	Uint32 request;
	volatile Uint32 *format;

	if( snd_stream[stream].state != 1 )
		return;
	if( !snd_stream[stream].playing )
		return;
	format = (volatile Uint32 *)SND_BOX_WORD( stream, BOX_HD + HD_FORMAT );	/* its format and, above it, its channels */
	request = ( stream << 12 ) + SND_REQ_STREAM_STOP;
	while( ( reg = WORD( snd_stream[stream].ch ) ) == 0 )
		;
	reg |= P2_AREA;
	val = WORD( reg );
	val &= 0x7FF;
	WORD( reg ) = val;
	if( ( *format & 0x300 ) == 0x100 ){	/* two channels */
		while( ( reg2 = WORD( snd_stream[stream].ch + 4 ) ) == 0 )
			;
		reg2 |= P2_AREA;
		val2 = WORD( reg2 );
		val2 &= 0x7FF;
		WORD( reg2 ) = val2;
	}
	val |= 0x8000;
	WORD( reg ) = val;
	nlsndSeqRequest( request );
	snd_stream[stream].playing = 0;
	return;
}

void nlsndStreamPause( Sint16 stream )
{
	return;
}

void nlsndStreamContinue( Sint16 stream )
{
	return;
}

/* A head as a stream starts out: 8 bits, one channel, 22050 Hz and full volume. */
static const Uint8 snd_hd_default[64] = {
	'S', 'P', 'S', 'D', 0x00, 0x01, 0x00, 0x04, 0x01, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0x00,
	0xF7, 0x1F, 0xF7, 0x1F, 0xF7, 0x1F, 0xF7, 0x1F, 0xF7, 0x1F, 0x00, 0x00, 0x00, 0x00, 0x04, 0x01,
	0x00, 0x00, 0x00, 0x78, 0xDF, 0x07, 0x1F, 0x3C, 0x00, 0x00, 0x22, 0x56, 0x00, 0x00, 0x00, 0x00,
	0x0F, 0x7F, 0x00, 0x00, 0x0F, 0x7F, 0x00, 0x00, 0x0F, 0x7F, 0x00, 0x00, 0x0F, 0x7F, 0x00, 0x00
};

/* Fills in a head with the default one. */
void nlsndStreamGenerateHdInfo( Uint8 *hd )
{
	Uint8 *dst;
	const Uint8 *src;
	Sint32 i;

	src = snd_hd_default;
	dst = (Uint8 *)hd;
	for( i = 0; i < 64; i++ )
		*dst++ = *src++;
	return;
}

/* Sets the octave and the frequency number the stream is played at. */
void nlsndStreamSetHdOctFns( Uint8 *hd, Sint16 oct, Sint16 fns )
{
	Uint8 *p;

	p = hd;
	( (Uint16 *)p )[HD_OCTFNS / 2] = ( oct << 11 ) | fns;
	return;
}

/* Sets how many channels the stream has: 1, 2 or 4. */
void nlsndStreamSetHdChs( Uint8 *hd, Sint16 chs )
{
	Sint8 *p;

	p = (Sint8 *)&hd[HD_CHS];
	switch( chs ){
	case 1:
		*p = *p & 0x80;
		break;
	case 2:
		*p = ( *p & 0x80 ) | 1;
		break;
	case 4:
		*p = ( *p & 0x80 ) | 2;
		break;
	}
	return;
}

void nlsndStreamSetHdVol( Uint8 *hd, Sint16 ch, Sint16 vol )
{
	Uint8 *p;

	p = hd;
	p[ch * 4 + HD_VOL] = vol;
	return;
}

void nlsndStreamSetHdPan( Uint8 *hd, Sint16 ch, Sint16 pan )
{
	Uint8 *p;

	p = hd;
	p[ch * 4 + HD_PAN] = pan;
	return;
}

/* Sets how many bits each sample has: 4, 8 or 16. */
void nlsndStreamSetHdBitSize( Uint8 *hd, Sint16 bits )
{
	Uint8 *p;

	p = hd;
	switch( bits ){
	case 4:
		p[HD_FORMAT] = 3;
		break;
	case 8:
		p[HD_FORMAT] = 1;
		break;
	case 16:
		p[HD_FORMAT] = 0;
		break;
	}
	return;
}

void nlsndStreamSetHdFx( Uint8 *hd, Sint16 send, Sint16 level )
{
	Uint8 *p;
	Sint32 i;
	Sint32 fx;

	p = &hd[HD_FX];
	fx = ( send << 4 ) | level;
	for( i = 0; i < 4; i++ ){
		*p = fx;
		p += 4;
	}
	return;
}

void nlsndStreamSetHdGain( Uint8 *hd, Sint16 gain )
{
	Uint8 *p;
	Sint32 i;

	p = &hd[HD_GAIN];
	for( i = 0; i < 4; i++ ){
		*p = gain;
		p += 4;
	}
	return;
}

/* Reads one of a stream head's values: 0 the frequency, 1 the bits of a sample, 2 the samples in
   a channel, 3 the size, 4 the channels, 5 and 6 the volume and pan of a channel, 7 and 8 the fx
   level and send, 9 and 10 the loop. */
Sint32 nlsndStreamGetParam( const Uint8 *hd, Sint32 command, Sint16 ch )
{
	register Sint32 size;
	register Sint32 chs;
	register Sint32 bits;

	size = ( (const Sint32 *)hd )[HD_SIZE / 4];
	switch( (Sint8)hd[HD_CHS] & 3 ){
	case 0:
		chs = 1;
		break;
	case 1:
		chs = 2;
		break;
	case 2:
		chs = 4;
		break;
	}
	switch( (Sint8)hd[HD_FORMAT] ){
	case 0:
		bits = 16;
		break;
	case 1:
		bits = 8;
		break;
	case 2:
	case 3:
		bits = 4;
		break;
	}
	switch( command ){
	case 0:
		return ( (const Uint16 *)hd )[HD_FREQ / 2];
	case 1:
		return bits;
	case 2:
		return size * 8 / bits / chs;
	case 3:
		return size;
	case 4:
		return chs;
	case 5:
		return hd[ch * 4 + HD_VOL];
	case 6:
		return hd[ch * 4 + HD_PAN];
	case 7:
		return hd[HD_FX] & 15;
	case 8:
		return ( hd[HD_FX] & 0xF0 ) >> 4;
	case 9:
		if( hd[HD_UNK_1F] )
			return 0;
		else if( ( size = ( (const Uint16 *)hd )[HD_LOOP / 2] >> 6 ) == 0 )
			return 1;
		else
			return size;
	case 10:
		return hd[HD_UNK_1E];
	default:
		return -1;
	}
}

/* Changes the volume of a channel of the playing stream. */
void nlsndStreamChgVol( Sint16 stream, Sint16 ch, Sint16 vol )
{
	register Uint32 request;

	if( snd_stream[stream].state != 1 )
		return;
	request = ( ( stream << 12 ) | ( vol << 16 ) | SND_REQ_STREAM_VOL ) + ( ch << 11 );
	nlsndSeqRequest( request );
	return;
}

void nlsndStreamChgVolBias( Sint16 stream, Sint16 bias )
{
	register Uint32 request;

	if( snd_stream[stream].state != 1 )
		return;
	request = ( ( bias + 64 ) << 16 ) | ( stream << 12 ) | SND_REQ_STREAM_BIAS;
	nlsndSeqRequest( request );
	return;
}

void nlsndStreamChgPan( Sint16 stream, Sint16 ch, Sint16 pan )
{
	register Uint32 request;

	if( snd_stream[stream].state != 1 )
		return;
	request = ( ( stream << 12 ) | ( pan << 16 ) | SND_REQ_STREAM_PAN ) + ( ch << 11 );
	nlsndSeqRequest( request );
	return;
}

void nlsndStreamTranspose( Sint16 stream, Sint16 oct )
{
	register Uint32 request;

	if( snd_stream[stream].state != 1 )
		return;
	request = ( ( oct + 64 ) << 16 ) | ( stream << 12 ) | SND_REQ_STREAM_OCT;
	nlsndSeqRequest( request );
	return;
}

void nlsndStreamDetune( Sint16 stream, Sint16 fns )
{
	register Uint32 request;

	if( snd_stream[stream].state != 1 )
		return;
	request = ( ( fns + 64 ) << 16 ) | ( stream << 12 ) | SND_REQ_STREAM_FNS;
	nlsndSeqRequest( request );
	return;
}

/* Changes the fx send and level of the playing stream, on both its channels if it has two. */
void nlsndStreamChgFx( Sint16 stream, Sint16 send, Sint16 level )
{
	register Uint32 request;
	register Uint32 request2;

	if( snd_stream[stream].state != 1 )
		return;
	request = ( stream << 12 ) | ( level << 16 ) | SND_REQ_STREAM_FXLEVEL;
	nlsndSeqRequest( request );
	request2 = ( stream << 12 ) | ( send << 16 ) | SND_REQ_STREAM_FXSEND;
	nlsndSeqRequest( request2 );
	if( snd_stream[stream].buf[1] ){
		request += SND_REQ_SIDE;
		nlsndSeqRequest( request );
		request2 += SND_REQ_SIDE;
		nlsndSeqRequest( request2 );
	}
	return;
}

void nlsndStreamChgFilter( Sint16 stream, Sint16 cutoff, Sint16 q )
{
	register Uint32 request;

	if( snd_stream[stream].state != 1 )
		return;
	request = ( stream << 12 ) | ( cutoff << 16 ) | SND_REQ_STREAM_CUTOFF;
	nlsndSeqRequest( request );
	request = ( stream << 12 ) | ( q << 16 ) | SND_REQ_STREAM_Q;
	nlsndSeqRequest( request );
	return;
}

/* Clears the handles of the copies into the sound memory. */
void nlsndG2DmaInit( void )
{
	register Sint32 i;
	SNDG2HANDLE *handle;

	handle = snd_g2_handle;
	for( i = 0; i < SND_G2_HANDLES; i++ ){
		handle->state = 0;
		handle++;
	}
	snd_g2_mode = 0;
	return;
}

/* Sets how a copy is made: only 0, by the CPU, is there. */
void nlsndSetG2TransMode( Sint32 mode )
{
	if( mode )
		return;
	snd_g2_mode = mode;
	return;
}

Sint32 nlsndGetG2TransMode( void )
{
	return snd_g2_mode;
}

/* Takes a handle that is free, or gives back 0. */
SNDG2HANDLE *nlsndG2DmaHandleOpen( void )
{
	register Sint32 i;
	SNDG2HANDLE *handle;

	handle = snd_g2_handle;
	for( i = 0; i < SND_G2_HANDLES; i++ ){
		if( handle->state == 0 ){
			handle->state = 1;
			return handle;
		}
		handle++;
	}
	return 0;
}

Sint32 nlsndG2DmaHandleClose( SNDG2HANDLE *handle )
{
	if( handle->state == 1 ){
		handle->state = 0;
		return 0;
	}
	return -1;
}

/* Copies size bytes into the sound memory; the addresses and the size must be on 32 bytes. */
Sint32 nlsndG2DmaRequest( SNDG2HANDLE *handle, const Uint32 *src, Uint32 *dst, Uint32 size )
{
	register Sint32 i;
	register Uint32 *d;
	register const Uint32 *s;

	if( handle->state != 1 )
		return -1;
	if( (Uint32)src & 31 )
		return -2;
	if( (Uint32)dst & 31 )
		return -3;
	if( size & 31 )
		return -4;
	if( snd_g2_mode == 0 ){
		s = src;
		d = dst;
		for( i = 0; i < size >> 2; i++ )
			*d++ = *s++;
	} else if( snd_g2_mode == 1 ){
		;
	} else
		return -5;
	return 0;
}

/* The state of a copy: 0x100 when it is done. */
Sint32 nlsndG2DmaGetStatus( const SNDG2HANDLE *handle )
{
	if( handle->state != 1 )
		return -1;
	if( snd_g2_mode == 0 )
		return 0x100;
	else if( snd_g2_mode == 1 ){
		;
	} else
		return -5;
	return 0;
}
