/* The maple library's calls: hooks the driver to the interrupts, sends a frame's requests at each
   vertical blank, reads the answers when they are in, and works the light guns. */
#include "mpdrv.h"

#define get_imask()			_builtin_get_imask()
#define set_imask( mask )	_builtin_set_imask( mask )

#define BUFFER_SIZE		0xC000		/* what mpdrv_init is told of its two memories */
#define PHYSICAL		0x1FFFFFE0	/* an address as the bus sees it, on 32 bytes */

/* the interrupt controller, and the video chip's sync and border */
#define INT_STATUS		( *( volatile Uint32 * )0xA05F6900 )
#define BUS_ERROR		( *( volatile Uint32 * )0xA05F6908 )
#define INT_LEVEL4		( *( volatile Uint32 * )0xA05F6920 )
#define BORDER_COLOR	( *( volatile Uint32 * )0xA05F8040 )
#define TRIGGER_POS		( *( volatile Sint32 * )0xA05F80C4 )	/* where the gun saw the beam */
#define VBLANK_LINES	( *( volatile Uint32 * )0xA05F80DC )
#define VIDEO_CONTROL	( *( volatile Uint32 * )0xA05F80E8 )
#define SYNC_STATUS		( *( volatile Uint32 * )0xA05F810C )

#define INT_MAPLE_DMA	0x1000		/* a transfer is done */
#define INT_MAPLE_OVER	0x2000		/* a vertical blank came before it was */
#define ERR_MAPLE		0xF00		/* the bus's four errors: */
#define ERR_COMMAND		0x800		/* a command it doesn't know, */
#define ERR_FIFO		0x400		/* data written too fast, */
#define ERR_OVERRUN		0x200		/* too much of it, */
#define ERR_ADDRESS		0x100		/* and a bad address */
#define LINE_MASK		0x3FF
#define BORDER_ONLY		8			/* shows the border's colour on all of the screen */

#define FUNC_CONTROLLER	0x001		/* what a device can do */
#define FUNC_STORAGE	0x002
#define FUNC_LCD		0x004
#define FUNC_TIMER		0x008
#define FUNC_SIP		0x010		/* sound input */
#define FUNC_GUN		0x080
#define FUNC_AR_GUN		0x020
#define FUNC_VIBRATION	0x100

#define GUN_TRIGGER		4			/* the button, 0 while it is down */

/* the driver's settings */
#define MODE_OPTIMIZE	0
#define MODE_NOPCOUNT	1
#define MODE_TIMEOUT	2
#define MODE_SPEED		3
#define MODE_DREQCOUNT	4
#define MODE_SWAP		5
#define MODE_DEBUG		6
#define MODE_ROOTPLAY	7
#define MODE_GUN		8
#define MODE_AUTOFLASH	9

#define HANDLER_MAX		32
#define CALLBACK_MAX	( MP_DEVICE_MAX * 2 )

/* where an error came up, and which: what the error routine is told */
#define AT_VBLANK		0
#define AT_SEND			1
#define AT_RECEIVE		2
#define KD_ERR_OVERLAP	( -1 )
#define KD_ERR_COMMAND	( -2 )
#define KD_ERR_FIFO		( -3 )
#define KD_ERR_OVERRUN	( -4 )
#define KD_ERR_ADDRESS	( -5 )
#define KD_ERR_RESEND	( -6 )
#define KD_ERR_SEND		( -7 )
#define KD_ERR_RECEIVE	( -8 )

/* a device, as programs see it */
typedef struct KD_DEVICE {
	Sint8	unk_00;
	Sint8	unk_01;
	Sint8	unk_02;
	Sint8	unk_03;
	Uint8	answer;			/* 4: the answer's head */
	Sint8	to;				/* 5 */
	Sint8	from;			/* 6 */
	Sint8	size;			/* 7 */
	Uint8	*data;			/* 8: the answer */
	Sint32	unk_0C;
	Sint32	unk_10[2];
} KD_DEVICE;

typedef void ( *KD_FUNC )( Sint32 no, Sint32 id, KD_DEVICE *dev, MP_DEVICE_INFO *info ) ;

/* a routine to call when a request is answered */
typedef struct KD_CALLBACK {
	Sint32	no;				/* 0: the device */
	Sint32	id;				/* 4: the request */
	KD_FUNC	func;			/* 8 */
} KD_CALLBACK;

/* what has happened since the start */
typedef struct KD_COUNTS {
	Sint32	sent;			/* 0 */
	Sint32	received;		/* 4 */
	Sint32	vblank;			/* 8 */
	Sint32	receive_int;	/* C */
	Sint32	send_error;		/* 10 */
	Sint32	overlap;		/* 14: vertical blanks while answers were being read */
	Sint32	over;			/* 18: and while the transfer ran */
	Sint32	bus_error[4];	/* 1C: bad commands, data too fast, too much of it, bad addresses */
	Uint16	send_line[2];	/* 2C: the line a transfer began on, */
	Uint16	receive_line[2];	/* 30: and that its answers were read on */
	Uint16	frame_over[2];	/* 34 */
	Sint32	blocked;		/* 38 */
	Sint32	unk_3C;
} KD_COUNTS;

/* what a device's description says of it, by kind */
typedef struct KD_CONTROLLER_INFO {
	Uint32	support;		/* 0: a bit for each button */
} KD_CONTROLLER_INFO;

typedef struct KD_STORAGE_INFO {
	Uint16	partitions;		/* 0 */
	Uint16	block_size;		/* 2: bytes */
	Uint16	write_count;	/* 4: writes for a block */
	Uint16	read_count;		/* 6 */
	Uint16	removable;		/* 8 */
} KD_STORAGE_INFO;

typedef struct KD_LCD_INFO {
	Uint16	partitions;		/* 0 */
	Uint16	block_size;		/* 2 */
	Uint16	write_count;	/* 4 */
	Uint8	direction;		/* 6 */
	Uint8	reverse;		/* 7 */
} KD_LCD_INFO;

typedef struct KD_TIMER_INFO {
	Uint8	support[4];		/* 0 */
} KD_TIMER_INFO;

typedef struct KD_VIBRATION_INFO {
	Sint32	units;			/* 0 */
	Sint32	at_once;		/* 4: that can run together */
} KD_VIBRATION_INFO;

/* libsh, syChain_ */
extern void *memset( void *to, Sint32 c, Uint32 n ) ;
extern Uint32 syChainAddHandler( Sint16 code, void ( *func )( void * ), Uint32 level, void *arg ) ;
extern void syChainDeleteHandler( Uint32 no ) ;

/* mpapi_.c */
extern Sint32 mpdrv_init( Uint32 send, Sint32 send_size, Uint32 recv, Sint32 recv_size ) ;
extern Sint32 mpdrv_init_ex( Sint32 *device, Uint32 *recv, Uint32 send, Sint32 n ) ;
extern Sint32 mpdrv_frame_send( void ) ;
extern Sint32 mpdrv_frame_recv_pre( void ) ;
extern Sint32 mpdrv_frame_recv_post( void ) ;
extern Sint32 mpdrv_frame_recv_main( void ) ;
extern Sint32 mpdrv_exit( void ) ;
extern void mpdrv_dpf( const char *format, ... ) ;
extern MP_DEVICE_INFO *mpdrv_get_deviceinfo( Sint32 no ) ;
extern MP_PORT *mpdrv_get_portstatus( Sint32 port ) ;
extern Sint32 mpdrv_stat( Sint32 no, Sint32 id ) ;
extern Sint32 mpdrv_ischanged( Sint32 no ) ;
extern void mpdrv_recognize( Sint32 no ) ;
extern void mpdrv_get_version( Sint32 *major, Sint32 *minor ) ;
extern void mpdrv_nopcount( Sint32 n ) ;
extern void mpdrv_timeout( Sint32 n ) ;
extern void mpdrv_dreqcount( Sint32 n ) ;
extern void mpdrv_speed( Sint32 speed ) ;
extern void mpdrv_debugmode( Sint32 mode ) ;
extern void mpdrv_swapmode( Uint32 mode ) ;
extern void mpdrv_optimize( Sint32 n ) ;
extern void mpdrv_rootplay( Sint32 mode ) ;
extern void mpdrv_gunmode( Sint32 mode ) ;
extern void mpdrv_autoflash( Sint32 mode ) ;
extern Sint32 mpdrv_get_nopcount( void ) ;
extern Sint32 mpdrv_get_timeout( void ) ;
extern Sint32 mpdrv_get_dreqcount( void ) ;
extern Sint32 mpdrv_get_speed( void ) ;
extern Sint32 mpdrv_get_debugmode( void ) ;
extern Sint32 mpdrv_get_swapmode( void ) ;
extern Sint32 mpdrv_get_optimize( void ) ;
extern Sint32 mpdrv_get_rootplay( void ) ;
extern Sint32 mpdrv_get_gunmode( void ) ;
extern Sint32 mpdrv_get_autoflash( void ) ;

/* mpdrv_.c: a request each, with a lock of its own or (_ns) without */
extern Sint32 mpdrv_setcmd_force( Sint32 no, Sint32 command, Sint32 *data, Sint32 n, Sint32 unk_4, Sint32 unk_5 ) ;
extern Sint32 mpdrv_set_dreq( Sint32 no ) ;
extern Sint32 mpdrv_set_dreq_ns( Sint32 no ) ;
extern Sint32 mpdrv_set_allstatreq( Sint32 no ) ;
extern Sint32 mpdrv_set_allstatreq_ns( Sint32 no ) ;
extern Sint32 mpdrv_set_dreset( Sint32 no ) ;
extern Sint32 mpdrv_set_dreset_ns( Sint32 no ) ;
extern Sint32 mpdrv_set_dkill( Sint32 no ) ;
extern Sint32 mpdrv_set_dkill_ns( Sint32 no ) ;
extern Sint32 mpdrv_set_getcond( Sint32 no, Uint32 function ) ;
extern Sint32 mpdrv_set_getcond_ns( Sint32 no, Uint32 function ) ;
extern Sint32 mpdrv_set_getminfo( Sint32 no, Uint32 function, Sint32 part ) ;
extern Sint32 mpdrv_set_getminfo_ns( Sint32 no, Uint32 function, Sint32 part ) ;
extern Sint32 mpdrv_set_bread( Sint32 no, Uint32 function, Sint32 part, Sint32 block, Sint32 phase ) ;
extern Sint32 mpdrv_set_bread_ns( Sint32 no, Uint32 function, Sint32 part, Sint32 block, Sint32 phase ) ;
extern Sint32 mpdrv_set_bwrite( Sint32 no, Uint32 function, Sint32 part, Sint32 block, Sint32 phase, void *data, Sint32 size ) ;
extern Sint32 mpdrv_set_bwrite_ns( Sint32 no, Uint32 function, Sint32 part, Sint32 block, Sint32 phase, void *data, Sint32 size ) ;
extern Sint32 mpdrv_set_getlerr( Sint32 no, Uint32 function, Sint32 part, Sint32 block, Sint32 phase ) ;
extern Sint32 mpdrv_set_getlerr_ns( Sint32 no, Uint32 function, Sint32 part, Sint32 block, Sint32 phase ) ;
extern Sint32 mpdrv_set_arctrl( Sint32 no, Uint32 data ) ;
extern Sint32 mpdrv_set_arctrl_ns( Sint32 no, Uint32 data ) ;
extern Sint32 mpdrv_set_ft4ctrl( Sint32 no, Uint32 data ) ;
extern Sint32 mpdrv_set_ft4ctrl_ns( Sint32 no, Uint32 data ) ;
extern Sint32 mpdrv_set_setcond( Sint32 no, Uint32 function, void *data, Sint32 size ) ;
extern Sint32 mpdrv_set_setcond_ns( Sint32 no, Uint32 function, void *data, Sint32 size ) ;
extern Sint32 mpdrv_set_transagain( Sint32 no ) ;
extern Sint32 mpdrv_set_hreset( Sint32 no ) ;

static Sint32 kdRecvFrame( void ) ;
static void kdExecGun( void ) ;
KD_DEVICE *kdGetDevice( Sint32 no ) ;
MP_DEVICE_INFO *kdGetDeviceInfo( Sint32 no ) ;
Sint32 kdGetStatus( Sint32 no, Sint32 id ) ;
Sint32 kdSendFrame( void ) ;
Sint32 kdSetCallback( Sint32 no, KD_FUNC func, Sint32 id ) ;

/* the interrupt handlers' places in their chains */
static const Uint32	level[4] = { 0x38, 1, 0x40, 1 } ;
const Sint32	kdgGunModeTimeout = 300 ;	/* microseconds */
static const Uint8	root_no[MP_ROOT_MAX] = { 0, 6, 12, 18 } ;
const char		*kdgBuild = "\nkd Ver 1.45_am_vm Build:Apr 29 1999 08:32:17\n" ;

static Uint32	chain[4] ;						/* the interrupt handlers */
static void		( *handler[HANDLER_MAX] )( void ) ;	/* called when answers are in */
static KD_DEVICE	device[MP_DEVICE_MAX] ;
static KD_COUNTS	counts ;
static Sint32	( *error_func )( Sint32 at, Sint32 error, Sint32 vblank, Sint32 result ) ;
static Sint32	( *gun_func )( void ) ;			/* says whether a gun may fire */
static void		( *app_vblank )( void ) ;
static KD_CALLBACK	callback[CALLBACK_MAX] ;
static Sint32	started ;
static Sint32	side ;							/* 0 and 1 in turn, frame by frame */
static Sint32	receiving ;
static Uint32	border_old ;					/* the border's colour before a flash */
static Sint32	flashing ;
static Sint32	gun_port ;						/* 1 to 4: the gun that fires next */
static Sint32	gun_latched ;					/* 0 to 3: the gun whose aim is known, or -1 */
static Sint32	gun_sent ;
static Sint32	gun_pos[2] ;					/* x and y */
static Sint32	unk_0C3741EC[2] ;
static Sint32	flash_count ;
static Sint32	gun_busy ;						/* the transfer that runs is a gun's */
static Sint32	gun_count ;
static Sint32	blocked ;
static Uint32	gun_table[16] ;					/* the command to watch a gun; 32 bytes of it are used */
static Uint8	trigger_old[MP_ROOT_MAX] ;
static Uint8	trigger_now[MP_ROOT_MAX] ;

/* Each vertical blank. */
static void kdVbInHandler( void *arg )
{
	counts.vblank ++ ;
	if( app_vblank ) app_vblank() ;
	if( blocked ) counts.blocked ++ ;
	else {
		if( receiving ) {
			counts.overlap ++ ;
			if( error_func ) error_func( AT_VBLANK, KD_ERR_OVERLAP, counts.vblank, 0 ) ;
			return ;
		}
		kdSendFrame() ;
	}
}

/* A transfer is done: reads the answers, then sends a gun's command if one is due. */
static void kdDmaEndHandler0( void *arg )
{
	Sint32 i ;
	void ( *func )( void ) ;

	set_imask( 15 ) ;
	if( gun_busy == 0 ) {
		counts.receive_int ++ ;
		kdRecvFrame() ;
		kdExecGun() ;
		for( i = 0 ; i < HANDLER_MAX ; i ++ ) {
			if( handler[i] ) {
				func = handler[i] ;
				func() ;
			}
		}
	}
	else {
		gun_busy = 0 ;
		gun_count ++ ;
	}
}

/* Has the bus watch for the beam at the gun whose trigger was pulled. */
static void kdExecGun( void )
{
	Uint32 adr ;
	Uint32 *table ;
	Sint32 unused ;
	Sint32 port ;
	Sint32 function ;

	if( gun_port == 0 ) return ;
	port = gun_port - 1 ;
	adr = ( ( Uint32 )gun_table & PHYSICAL ) + 32 ;
	table = ( Uint32 * )( adr | MP_NOCACHE ) ;
	*table = ( port << 16 ) | 0x80000200 ;		/* the last command, for a gun */
	gun_busy = 1 ;
	_mp->reg[MP_REG_TABLE] = adr ;
	_mp->reg[MP_REG_START] = 1 ;
	function = FUNC_CONTROLLER ;
	mpdrv_setcmd_force( port * MP_UNIT_MAX, MP_CMD_GETCOND, &function, 1, 0, 0 ) ;
	gun_sent = gun_port ;
}

/* These two take their interrupts off. */
void kdDmaEndHandler1( void *arg )
{
	INT_STATUS = INT_MAPLE_DMA ;
}

void kdVbOverHandler( void *arg )
{
	counts.over ++ ;
	counts.frame_over[side] ++ ;
	INT_STATUS = INT_MAPLE_OVER ;
}

/* Copies what programs may see of each device. */
static void copy_devices( void )
{
	Sint32 i ;
	KD_DEVICE *to ;
	MP_DEVICE *from ;

	to = device ;
	from = _mp->device ;
	for( i = 0 ; i < MP_DEVICE_MAX ; i ++, to ++, from ++ ) {
		to->unk_00 = from->unk_00 ;
		to->unk_01 = from->unk_01 ;
		to->unk_02 = from->unk_02 ;
		to->unk_03 = from->unk_03 ;
		to->data = from->data ;
		to->answer = from->answer ;
		to->to = from->to ;
		to->from = from->from ;
		to->size = from->size ;
		to->unk_0C = from->unk_14 ;
	}
}

/* Hooks the interrupts and clears everything. */
static void init_all( void )
{
	chain[0] = syChainAddHandler( 0x900, kdVbInHandler, level[0], 0 ) ;
	chain[1] = syChainAddHandler( 0xA00, kdDmaEndHandler0, level[1], 0 ) ;
	chain[2] = syChainAddHandler( 0xA00, kdDmaEndHandler1, level[2], 0 ) ;
	chain[3] = syChainAddHandler( 0xA20, kdVbOverHandler, level[3], 0 ) ;
	error_func = 0 ;
	side = 0 ;
	border_old = 0 ;
	flashing = 0 ;
	gun_port = 0 ;
	gun_sent = 0 ;
	gun_latched = -1 ;
	flash_count = 0 ;
	gun_busy = 0 ;
	gun_count = 0 ;
	app_vblank = 0 ;
	receiving = 0 ;
	blocked = 0 ;
	memset( &counts, 0, sizeof( counts ) ) ;
	memset( device, 0, sizeof( device ) ) ;
	memset( callback, 0, sizeof( callback ) ) ;
	memset( handler, 0, sizeof( handler ) ) ;
}

/* Starts the library with the memory for its answers and its requests. */
Sint32 kdInitSystem( Uint32 recv, Uint32 send )
{
	Sint32 ret, mask ;

	mask = get_imask() ;
	set_imask( 15 ) ;
	init_all() ;
	ret = mpdrv_init( send, BUFFER_SIZE, recv, BUFFER_SIZE ) ;
	copy_devices() ;
	started = 1 ;
	set_imask( mask ) ;
	return ret ;
}

/* The same for the devices named only, each with its own memory. */
Sint32 kdInitSystemEx( Sint32 *no, Uint32 *recv, Uint32 send, Sint32 n )
{
	Sint32 ret, mask ;

	mask = get_imask() ;
	set_imask( 15 ) ;
	init_all() ;
	ret = mpdrv_init_ex( no, recv, send, n ) ;
	copy_devices() ;
	started = 1 ;
	set_imask( mask ) ;
	return ret ;
}

/* Sends a frame's requests, after taking the aim of the gun that fired in the last. */
Sint32 kdSendFrame( void )
{
	Sint32 ret ;

	if( started == 0 ) return 0 ;
	gun_latched = gun_sent - 1 ;
	gun_sent = 0 ;
	if( gun_port ) {
		gun_pos[0] = TRIGGER_POS & LINE_MASK ;
		gun_pos[1] = ( TRIGGER_POS >> 16 ) & LINE_MASK ;
	}
	gun_port = 0 ;
	if( flashing ) {
		BORDER_COLOR = border_old ;
		VIDEO_CONTROL &= ~BORDER_ONLY ;
		flashing = 0 ;
	}
	if( BUS_ERROR & ERR_MAPLE ) {
		if( BUS_ERROR & ERR_COMMAND ) {
			counts.bus_error[0] ++ ;
			if( error_func ) error_func( AT_SEND, KD_ERR_COMMAND, counts.vblank, BUS_ERROR ) ;
		}
		if( BUS_ERROR & ERR_FIFO ) {
			counts.bus_error[1] ++ ;
			if( error_func ) error_func( AT_SEND, KD_ERR_FIFO, counts.vblank, BUS_ERROR ) ;
		}
		if( BUS_ERROR & ERR_OVERRUN ) {
			counts.bus_error[2] ++ ;
			if( error_func ) error_func( AT_SEND, KD_ERR_OVERRUN, counts.vblank, BUS_ERROR ) ;
		}
		if( BUS_ERROR & ERR_ADDRESS ) {
			counts.bus_error[3] ++ ;
			if( error_func ) error_func( AT_SEND, KD_ERR_ADDRESS, counts.vblank, BUS_ERROR ) ;
		}
		BUS_ERROR = ERR_MAPLE ;
		kdRecvFrame() ;
		ret = mpdrv_frame_send() ;
		if( ret >= 0 ) copy_devices() ;
		else if( error_func ) error_func( AT_SEND, KD_ERR_RESEND, counts.vblank, ret ) ;
	}
	else {
		ret = mpdrv_frame_send() ;
		if( ret >= 0 ) {
			gun_busy = 0 ;
			counts.frame_over[side] = 0 ;
			counts.send_line[side] = SYNC_STATUS & LINE_MASK ;
			copy_devices() ;
			counts.sent ++ ;
		}
		else {
			kdRecvFrame() ;
			counts.send_error ++ ;
			if( error_func ) error_func( AT_SEND, KD_ERR_SEND, counts.vblank, ret ) ;
		}
	}
	return ret ;
}

/* Which gun's trigger was pulled this frame, 1 to 4, or 0. */
static Sint32 gun_check( void )
{
	KD_DEVICE *dev ;
	MP_DEVICE_INFO *info ;
	Sint32 i ;
	Uint8 now, change ;
	Uint8 *data ;
	Uint8 mask ;

	mask = _mp->gun_mode_now ;
	for( i = 0 ; i < MP_ROOT_MAX ; i ++ ) {
		if( ( ( 1 << i ) & mask ) == 0 ) continue ;
		dev = kdGetDevice( root_no[i] ) ;
		info = kdGetDeviceInfo( root_no[i] ) ;
		trigger_old[i] = trigger_now[i] ;
		if( ( info->function & FUNC_GUN ) && dev->unk_02 == 0 && dev->answer == MP_ANS_DATA ) {
			data = dev->data ;
			data += 8 ;
			now = *data & GUN_TRIGGER ;
			trigger_now[i] = now ;
			change = trigger_old[i] ^ now ;
			if( now == 0 && change != 0 ) return i + 1 ;
		}
	}
	return 0 ;
}

/* Reads the answers that are in, and calls the routines that wait for them. */
static Sint32 kdRecvFrame( void )
{
	Sint32 i, ret ;
	KD_FUNC func ;
	Sint32 unused ;
	KD_CALLBACK *call ;

	receiving = 1 ;
	ret = mpdrv_frame_recv_pre() ;
	if( ret == MP_ERR_SEMAPHORE ) {
		_mp->retry = 1 ;
		return ret ;
	}
	if( ret >= 0 ) {
		mpdrv_frame_recv_main() ;
		counts.receive_line[side] = ( SYNC_STATUS & LINE_MASK ) + counts.frame_over[side] * ( VBLANK_LINES & LINE_MASK ) ;
		copy_devices() ;
		mpdrv_frame_recv_post() ;
		if( mpdrv_get_gunmode() ) {
			if( gun_func ) {
				if( gun_func() ) gun_port = gun_check() ;
			}
			else gun_port = gun_check() ;
			if( _mp->autoflash ) {
				if( gun_port ) {
					border_old = BORDER_COLOR ;
					BORDER_COLOR = _mp->autoflash ;
					VIDEO_CONTROL |= BORDER_ONLY ;
					flashing = 1 ;
					flash_count ++ ;
				}
			}
		}
		call = callback ;
		for( i = 0 ; i < CALLBACK_MAX ; i ++, call ++ ) {
			if( call->func ) {
				if( kdGetStatus( call->no, call->id ) ) {
					func = call->func ;
					call->func = 0 ;
					func( call->no, call->id, kdGetDevice( call->no ), kdGetDeviceInfo( call->no ) ) ;
				}
			}
		}
		_mp->retry = 0 ;
		side ^= 1 ;
		counts.received ++ ;
	}
	else if( error_func ) error_func( AT_RECEIVE, KD_ERR_RECEIVE, counts.vblank, ret ) ;
	receiving = 0 ;
	return ret ;
}

/* Stops the library. chain's numbers are one too high here: the vertical blank stays hooked. */
void kdExitSystem( void )
{
	Sint32 mask ;

	mask = get_imask() ;
	set_imask( 15 ) ;
	INT_LEVEL4 &= ~( INT_MAPLE_DMA | INT_MAPLE_OVER ) ;
	syChainDeleteHandler( chain[3] ) ;
	syChainDeleteHandler( chain[4] ) ;
	syChainDeleteHandler( chain[2] ) ;
	syChainDeleteHandler( chain[1] ) ;
	mpdrv_exit() ;
	memset( device, 0, sizeof( device ) ) ;
	set_imask( mask ) ;
}

KD_DEVICE *kdGetDevice( Sint32 no )
{
	return &device[no] ;
}

MP_DEVICE_INFO *kdGetDeviceInfo( Sint32 no )
{
	MP_DEVICE_INFO *info ;

	info = mpdrv_get_deviceinfo( no ) ;
	return info ;
}

MP_PORT *kdGetPortStatus( Sint32 port )
{
	MP_PORT *p ;

	p = mpdrv_get_portstatus( port ) ;
	return p ;
}

/* Whether a request has been answered. */
Sint32 kdGetStatus( Sint32 no, Sint32 id )
{
	return mpdrv_stat( no, id ) ;
}

/* Asks a device what it is. This and the next read any answers that came meanwhile; each returns the
   request's number, or an error. */
Sint32 kdSetDeviceRequest( Sint32 no )
{
	Sint32 ret ;

	ret = mpdrv_set_dreq( no ) ;
	if( _mp->retry ) kdRecvFrame() ;
	return ret ;
}

Sint32 kdSetAllStatusRequest( Sint32 no )
{
	Sint32 ret ;

	ret = mpdrv_set_allstatreq( no ) ;
	if( _mp->retry ) kdRecvFrame() ;
	return ret ;
}

Sint32 kdSetDeviceReset( Sint32 no )
{
	Sint32 ret ;

	ret = mpdrv_set_dreset( no ) ;
	if( _mp->retry ) kdRecvFrame() ;
	return ret ;
}

Sint32 kdSetDeviceKill( Sint32 no )
{
	Sint32 ret ;

	ret = mpdrv_set_dkill( no ) ;
	if( _mp->retry ) kdRecvFrame() ;
	return ret ;
}

Sint32 kdSetGetCondition( Sint32 no, Uint32 function )
{
	Sint32 ret ;

	ret = mpdrv_set_getcond( no, function ) ;
	if( _mp->retry ) kdRecvFrame() ;
	return ret ;
}

Sint32 kdSetGetMediaInfo( Sint32 no, Uint32 function, Sint32 part )
{
	Sint32 ret ;

	ret = mpdrv_set_getminfo( no, function, part ) ;
	if( _mp->retry ) kdRecvFrame() ;
	return ret ;
}

Sint32 kdSetBlockRead( Sint32 no, Uint32 function, Sint32 part, Sint32 block, Sint32 phase )
{
	Sint32 ret ;

	ret = mpdrv_set_bread( no, function, part, block, phase ) ;
	if( _mp->retry ) kdRecvFrame() ;
	return ret ;
}

Sint32 kdSetBlockWrite( Sint32 no, Uint32 function, Sint32 part, Sint32 block, Sint32 phase, void *data, Sint32 size )
{
	Sint32 ret ;

	ret = mpdrv_set_bwrite( no, function, part, block, phase, data, size ) ;
	if( _mp->retry ) kdRecvFrame() ;
	return ret ;
}

Sint32 kdSetGetLastError( Sint32 no, Uint32 function, Sint32 part, Sint32 block, Sint32 phase )
{
	Sint32 ret ;

	ret = mpdrv_set_getlerr( no, function, part, block, phase ) ;
	if( _mp->retry ) kdRecvFrame() ;
	return ret ;
}

Sint32 kdSetARControl( Sint32 no, Uint32 data )
{
	Sint32 ret ;

	ret = mpdrv_set_arctrl( no, data ) ;
	if( _mp->retry ) kdRecvFrame() ;
	return ret ;
}

Sint32 kdSetFT4Control( Sint32 no, Uint32 data )
{
	Sint32 ret ;

	ret = mpdrv_set_ft4ctrl( no, data ) ;
	if( _mp->retry ) kdRecvFrame() ;
	return ret ;
}

Sint32 kdSetSetCondition( Sint32 no, Uint32 function, void *data, Sint32 size )
{
	Sint32 ret ;

	ret = mpdrv_set_setcond( no, function, data, size ) ;
	if( _mp->retry ) kdRecvFrame() ;
	return ret ;
}

Sint32 kdSetTransmitAgain( Sint32 no )
{
	Sint32 ret ;

	ret = mpdrv_set_transagain( no ) ;
	if( _mp->retry ) kdRecvFrame() ;
	return ret ;
}

Sint32 kdSetResetPattern( Sint32 no )
{
	Sint32 ret ;

	ret = mpdrv_set_hreset( no ) ;
	if( _mp->retry ) kdRecvFrame() ;
	return ret ;
}

void kdGetVersion( Sint32 *major, Sint32 *minor )
{
	mpdrv_get_version( major, minor ) ;
}

Sint32 kdIsChanged( Sint32 no )
{
	return mpdrv_ischanged( no ) ;
}

void kdRecognizeChanged( Sint32 no )
{
	mpdrv_recognize( no ) ;
}

/* A device describes each thing it can do in a word of its own, in the order of the bits of function
   from the top. Finds the word for one of them. */
Uint8 *kdDevGetFD( MP_DEVICE_INFO *info, Uint32 function )
{
	Sint32 n ;
	Uint32 flag ;
	Uint32 all ;
	Sint32 i ;
	Uint8 *p ;

	n = 0 ;
	p = ( Uint8 * )&info->detail[n] ;
	all = info->function ;
	for( i = 0, flag = 0x80000000 ; i < 32 ; i ++, flag >>= 1 ) {
		if( all & flag ) {
			if( function == flag ) return p ;
			n ++ ;
			p = ( Uint8 * )&info->detail[n] ;
		}
	}
	return 0 ;
}

/* What it says there, for each kind: 0, or -1 if the device is not one. */
Sint32 kdDevGetControllerInfo( KD_CONTROLLER_INFO *to, MP_DEVICE_INFO *info )
{
	Uint8 *p ;

	p = kdDevGetFD( info, FUNC_CONTROLLER ) ;
	if( p == 0 ) return -1 ;
	to->support = ( p[0] << 24 ) | ( p[1] << 16 ) | ( p[2] << 8 ) | p[3] ;
	return 0 ;
}

Sint32 kdDevGetStorageInfo( KD_STORAGE_INFO *to, MP_DEVICE_INFO *info )
{
	Uint8 *p ;

	p = kdDevGetFD( info, FUNC_STORAGE ) ;
	if( p == 0 ) return -1 ;
	to->partitions = p[0] + 1 ;
	to->block_size = ( p[1] + 1 ) * 32 ;
	to->write_count = ( p[2] >> 4 ) & 15 ;
	to->read_count = p[2] & 15 ;
	to->removable = ( p[3] >> 7 ) & 1 ;
	return 0 ;
}

Sint32 kdDevGetSIPInfo( KD_CONTROLLER_INFO *to, MP_DEVICE_INFO *info )
{
	Uint8 *p ;

	p = kdDevGetFD( info, FUNC_SIP ) ;
	if( p == 0 ) return -1 ;
	to->support = ( p[0] << 24 ) | ( p[1] << 16 ) | ( p[2] << 8 ) | p[3] ;
	return 0 ;
}

Sint32 kdDevGetLCDInfo( KD_LCD_INFO *to, MP_DEVICE_INFO *info )
{
	Uint8 *p ;

	p = kdDevGetFD( info, FUNC_LCD ) ;
	if( p == 0 ) return -1 ;
	to->partitions = p[0] + 1 ;
	to->block_size = ( p[1] + 1 ) * 32 ;
	to->write_count = ( p[2] >> 4 ) & 15 ;
	to->direction = ( p[3] >> 6 ) & 3 ;
	to->reverse = ( p[3] >> 5 ) & 1 ;
	return 0 ;
}

Sint32 kdDevGetTimerInfo( KD_TIMER_INFO *to, MP_DEVICE_INFO *info )
{
	Uint8 *p ;

	p = kdDevGetFD( info, FUNC_TIMER ) ;
	if( p == 0 ) return -1 ;
	to->support[0] = p[0] ;
	to->support[1] = p[1] ;
	to->support[2] = p[2] ;
	to->support[3] = p[3] ;
	return 0 ;
}

Sint32 kdDevGetGunInfo( KD_CONTROLLER_INFO *to, MP_DEVICE_INFO *info )
{
	Uint8 *p ;

	p = kdDevGetFD( info, FUNC_AR_GUN ) ;
	if( p == 0 ) return -1 ;
	to->support = ( p[0] << 24 ) | ( p[1] << 16 ) | ( p[2] << 8 ) | p[3] ;
	return 0 ;
}

Sint32 kdDevGetVibrationInfo( KD_VIBRATION_INFO *to, MP_DEVICE_INFO *info )
{
	Uint8 *p ;

	p = kdDevGetFD( info, FUNC_VIBRATION ) ;
	if( p == 0 ) return -1 ;
	to->units = p[0] ;
	to->at_once = p[1] ;
	return 0 ;
}

/* The driver's settings, by number. */
Sint32 kdSetDriverMode( Uint32 mode, Sint32 value )
{
	switch( mode ) {
	case MODE_NOPCOUNT :
		mpdrv_nopcount( value ) ;
		break ;
	case MODE_TIMEOUT :
		mpdrv_timeout( value ) ;
		break ;
	case MODE_DREQCOUNT :
		mpdrv_dreqcount( value ) ;
		break ;
	case MODE_SPEED :
		mpdrv_speed( value ) ;
		break ;
	case MODE_DEBUG :
		mpdrv_debugmode( value ) ;
		break ;
	case MODE_SWAP :
		mpdrv_swapmode( value ) ;
		break ;
	case MODE_OPTIMIZE :
		mpdrv_optimize( value ) ;
		break ;
	case MODE_ROOTPLAY :
		mpdrv_rootplay( value ) ;
		break ;
	case MODE_GUN :
		mpdrv_gunmode( value ) ;
		break ;
	case MODE_AUTOFLASH :
		mpdrv_autoflash( value ) ;
		break ;
	default :
		return -1 ;
	}
	return 0 ;
}

Sint32 kdGetDriverMode( Uint32 mode )
{
	switch( mode ) {
	case MODE_NOPCOUNT :
		return mpdrv_get_nopcount() ;
	case MODE_TIMEOUT :
		return mpdrv_get_timeout() ;
	case MODE_DREQCOUNT :
		return mpdrv_get_dreqcount() ;
	case MODE_SPEED :
		return mpdrv_get_speed() ;
	case MODE_DEBUG :
		return mpdrv_get_debugmode() ;
	case MODE_SWAP :
		return mpdrv_get_swapmode() ;
	case MODE_OPTIMIZE :
		return mpdrv_get_optimize() ;
	case MODE_ROOTPLAY :
		return mpdrv_get_rootplay() ;
	case MODE_GUN :
		return mpdrv_get_gunmode() ;
	case MODE_AUTOFLASH :
		return mpdrv_get_autoflash() ;
	default :
		return -1 ;
	}
}

KD_COUNTS *kdGetSystemInfo( void )
{
	return &counts ;
}

/* Where the last gun that fired was aimed, */
void kdGetGunPosition( Sint32 *x, Sint32 *y )
{
	*x = gun_pos[0] ;
	*y = gun_pos[1] ;
}

/* and which it was: 0 to 3, or -1. */
Sint32 kdGetGunLatchedPort( void )
{
	return gun_latched ;
}

/* Fires a gun as if its trigger was pulled. */
void kdSetGunTrigger( Sint32 port )
{
	gun_port = port + 1 ;
}

void kdSetGunCallback( Sint32 ( *func )( void ) )
{
	gun_func = func ;
}

/* Sets a routine to call each time answers are in. */
void kdSetHandler( Uint32 no, void ( *func )( void ) )
{
	if( no > HANDLER_MAX - 1 ) return ;
	handler[no] = func ;
}

/* Sets the routine to call when a request is answered. */
Sint32 kdSetCallback( Sint32 no, KD_FUNC func, Sint32 id )
{
	KD_CALLBACK *call ;

	call = &callback[no * 2 + _mp->ready] ;
	call->func = func ;
	call->id = id ;
	call->no = no ;
	return 0 ;
}

/* Requests with a routine to call when they are answered. */
Sint32 kdSetDeviceRequestEx( Sint32 no, KD_FUNC func )
{
	Sint32 ret ;

	if( !MP_LOCK() ) {
		mpdrv_dpf( "***FATAL ERROR:Cannot get semaphore!\n" ) ;
		return MP_ERR_SEMAPHORE ;
	}
	ret = mpdrv_set_dreq_ns( no ) ;
	if( ret > 0 ) kdSetCallback( no, func, ret ) ;
	MP_UNLOCK() ;
	if( _mp->retry ) kdRecvFrame() ;
	return ret ;
}

Sint32 kdSetAllStatusRequestEx( Sint32 no, KD_FUNC func )
{
	Sint32 ret ;

	if( !MP_LOCK() ) {
		mpdrv_dpf( "***FATAL ERROR:Cannot get semaphore!\n" ) ;
		return MP_ERR_SEMAPHORE ;
	}
	ret = mpdrv_set_allstatreq_ns( no ) ;
	if( ret > 0 ) kdSetCallback( no, func, ret ) ;
	MP_UNLOCK() ;
	if( _mp->retry ) kdRecvFrame() ;
	return ret ;
}

Sint32 kdSetDeviceResetEx( Sint32 no, KD_FUNC func )
{
	Sint32 ret ;

	if( !MP_LOCK() ) {
		mpdrv_dpf( "***FATAL ERROR:Cannot get semaphore!\n" ) ;
		return MP_ERR_SEMAPHORE ;
	}
	ret = mpdrv_set_dreset_ns( no ) ;
	if( ret > 0 ) kdSetCallback( no, func, ret ) ;
	MP_UNLOCK() ;
	if( _mp->retry ) kdRecvFrame() ;
	return ret ;
}

Sint32 kdSetDeviceKillEx( Sint32 no, KD_FUNC func )
{
	Sint32 ret ;

	if( !MP_LOCK() ) {
		mpdrv_dpf( "***FATAL ERROR:Cannot get semaphore!\n" ) ;
		return MP_ERR_SEMAPHORE ;
	}
	ret = mpdrv_set_dkill_ns( no ) ;
	if( ret > 0 ) kdSetCallback( no, func, ret ) ;
	MP_UNLOCK() ;
	if( _mp->retry ) kdRecvFrame() ;
	return ret ;
}

Sint32 kdSetGetConditionEx( Sint32 no, Uint32 function, KD_FUNC func )
{
	Sint32 ret ;

	if( !MP_LOCK() ) {
		mpdrv_dpf( "***FATAL ERROR:Cannot get semaphore!\n" ) ;
		return MP_ERR_SEMAPHORE ;
	}
	ret = mpdrv_set_getcond_ns( no, function ) ;
	if( ret > 0 ) kdSetCallback( no, func, ret ) ;
	MP_UNLOCK() ;
	if( _mp->retry ) kdRecvFrame() ;
	return ret ;
}

Sint32 kdSetGetMediaInfoEx( Sint32 no, Uint32 function, Sint32 part, KD_FUNC func )
{
	Sint32 ret ;

	if( !MP_LOCK() ) {
		mpdrv_dpf( "***FATAL ERROR:Cannot get semaphore!\n" ) ;
		return MP_ERR_SEMAPHORE ;
	}
	ret = mpdrv_set_getminfo_ns( no, function, part ) ;
	if( ret > 0 ) kdSetCallback( no, func, ret ) ;
	MP_UNLOCK() ;
	if( _mp->retry ) kdRecvFrame() ;
	return ret ;
}

Sint32 kdSetBlockReadEx( Sint32 no, Uint32 function, Sint32 part, Sint32 block, Sint32 phase, KD_FUNC func )
{
	Sint32 ret ;

	if( !MP_LOCK() ) {
		mpdrv_dpf( "***FATAL ERROR:Cannot get semaphore!\n" ) ;
		return MP_ERR_SEMAPHORE ;
	}
	ret = mpdrv_set_bread_ns( no, function, part, block, phase ) ;
	if( ret > 0 ) kdSetCallback( no, func, ret ) ;
	MP_UNLOCK() ;
	if( _mp->retry ) kdRecvFrame() ;
	return ret ;
}

Sint32 kdSetBlockWriteEx( Sint32 no, Uint32 function, Sint32 part, Sint32 block, Sint32 phase, void *data, Sint32 size, KD_FUNC func )
{
	Sint32 ret ;

	if( !MP_LOCK() ) {
		mpdrv_dpf( "***FATAL ERROR:Cannot get semaphore!\n" ) ;
		return MP_ERR_SEMAPHORE ;
	}
	ret = mpdrv_set_bwrite_ns( no, function, part, block, phase, data, size ) ;
	if( ret > 0 ) kdSetCallback( no, func, ret ) ;
	MP_UNLOCK() ;
	if( _mp->retry ) kdRecvFrame() ;
	return ret ;
}

Sint32 kdSetGetLastErrorEx( Sint32 no, Uint32 function, Sint32 part, Sint32 block, Sint32 phase, KD_FUNC func )
{
	Sint32 ret ;

	if( !MP_LOCK() ) {
		mpdrv_dpf( "***FATAL ERROR:Cannot get semaphore!\n" ) ;
		return MP_ERR_SEMAPHORE ;
	}
	ret = mpdrv_set_getlerr_ns( no, function, part, block, phase ) ;
	if( ret > 0 ) kdSetCallback( no, func, ret ) ;
	MP_UNLOCK() ;
	if( _mp->retry ) kdRecvFrame() ;
	return ret ;
}

Sint32 kdSetARControlEx( Sint32 no, Uint32 data, KD_FUNC func )
{
	Sint32 ret ;

	if( !MP_LOCK() ) {
		mpdrv_dpf( "***FATAL ERROR:Cannot get semaphore!\n" ) ;
		return MP_ERR_SEMAPHORE ;
	}
	ret = mpdrv_set_arctrl_ns( no, data ) ;
	if( ret > 0 ) kdSetCallback( no, func, ret ) ;
	MP_UNLOCK() ;
	if( _mp->retry ) kdRecvFrame() ;
	return ret ;
}

Sint32 kdSetFT4ControlEx( Sint32 no, Uint32 data, KD_FUNC func )
{
	Sint32 ret ;

	if( !MP_LOCK() ) {
		mpdrv_dpf( "***FATAL ERROR:Cannot get semaphore!\n" ) ;
		return MP_ERR_SEMAPHORE ;
	}
	ret = mpdrv_set_ft4ctrl_ns( no, data ) ;
	if( ret > 0 ) kdSetCallback( no, func, ret ) ;
	MP_UNLOCK() ;
	if( _mp->retry ) kdRecvFrame() ;
	return ret ;
}

Sint32 kdSetSetConditionEx( Sint32 no, Uint32 function, void *data, Sint32 size, KD_FUNC func )
{
	Sint32 ret ;

	if( !MP_LOCK() ) {
		mpdrv_dpf( "***FATAL ERROR:Cannot get semaphore!\n" ) ;
		return MP_ERR_SEMAPHORE ;
	}
	ret = mpdrv_set_setcond_ns( no, function, data, size ) ;
	if( ret > 0 ) kdSetCallback( no, func, ret ) ;
	MP_UNLOCK() ;
	if( _mp->retry ) kdRecvFrame() ;
	return ret ;
}

/* 0 while a frame's answers are awaited. */
Sint32 kdGetDriverStatus( void )
{
	return _mp->ready ;
}

/* Stops the requests at each vertical blank (0), or lets them go on (1). */
void kdBlockKaedeJob( Sint32 mode )
{
	switch( mode ) {
	case 0 :
	default :
		blocked = 1 ;
		break ;
	case 1 :
		blocked = 0 ;
		break ;
	}
}

void kdSetAppVBFunction( void ( *func )( void ) )
{
	app_vblank = func ;
}
