/* The maple bus driver's entries: starting and stopping it, a frame's requests and answers, and its
   settings. */
#include "mpdrv.h"

/* kdapi_.c */
extern const Sint32 kdgGunModeTimeout ;

/* libsh, sh4tmr_ */
extern Sint32 vsprintf( char *buf, const char *format, char *arg ) ;
extern Uint32 syTmrGetCount( void ) ;
extern Sint32 syTmrDiffCount( Uint32 from, Uint32 to ) ;

/* mpdrv_.c */
extern void mpdrv_init_globals( void ) ;
extern void mpdrv_insertnop( Sint32 n ) ;
extern Sint32 mpdrv_check_port( Sint32 port ) ;
extern void mpdrv_make_devicedata( Sint32 no, Sint32 port ) ;
extern Sint32 mpdrv_set_dreq_ns( Sint32 no ) ;
extern Sint32 mpdrv_set_allstatreq_ns( Sint32 no ) ;
extern Sint32 mpdrv_set_dreset_ns( Sint32 no ) ;
extern Sint32 mpdrv_set_dkill_ns( Sint32 no ) ;
extern Sint32 mpdrv_set_getcond_ns( Sint32 no, Uint32 function ) ;
extern Sint32 mpdrv_set_end_ns( void ) ;
extern Uint32 mpdrv_v2p( Uint32 adr ) ;

void mpdrv_dpf( const char *format, ... ) ;
MP_DEVICE *mpdrv_get_device( Sint32 no ) ;

#define EXIT_WAIT		100000		/* timer counts to wait for the last transfer, */
#define EXIT_WAIT2		17000		/* and for the registers to take */

static char	dpf_buf[256] ;
static void	( *dpf_out )( char * ) = 0 ;		/* where the debug text goes */

/* Starts the driver. */
Sint32 mpdrv_init( Uint32 send, Sint32 send_size, Uint32 recv, Sint32 recv_size )
{
	Sint32 i ;

	_mp = &_mp_Context ;
	_mp->send = send ;
	_mp->recv = recv ;
	if( _mp->send & ( MP_ALIGN - 1 ) ) {
		_mp->send += MP_ALIGN ;
		_mp->send &= ~( MP_ALIGN - 1 ) ;
	}
	if( _mp->recv & ( MP_ALIGN - 1 ) ) {
		_mp->recv += MP_ALIGN ;
		_mp->recv &= ~( MP_ALIGN - 1 ) ;
	}
	_mp->send |= MP_NOCACHE ;
	_mp->recv |= MP_NOCACHE ;
	mpdrv_init_globals() ;
	for( i = 0 ; i < MP_ROOT_MAX ; i ++ ) {
		if( _mp->use[_mp_RootDeviceNo[i]] ) mpdrv_set_dreq_ns( _mp_RootDeviceNo[i] ) ;
	}
	mpdrv_set_end_ns() ;
	_mp->ready = 1 ;
	_mp->reg[MP_REG_PROTECT] = MP_PROTECT_ALL ;
	_mp->reg[MP_REG_TRIGGER] = 0 ;
	_mp->reg[MP_REG_CONTROL] = _mp->timeout | _mp->speed ;
	_mp->reg[MP_REG_ENABLE] = 1 ;
	return MP_OK ;
}

/* Starts the driver with a buffer for each of the devices named, and no others. */
Sint32 mpdrv_init_ex( Sint32 *device, Uint32 *recv, Uint32 send, Sint32 n )
{
	Sint32 i, no, j ;
	Uint32 buf ;

	_mp = &_mp_Context ;
	_mp->send = send ;
	_mp->recv = ( Uint32 )recv ;
	if( _mp->send & ( MP_ALIGN - 1 ) ) {
		_mp->send += MP_ALIGN ;
		_mp->send &= ~( MP_ALIGN - 1 ) ;
	}
	if( _mp->recv & ( MP_ALIGN - 1 ) ) {
		_mp->recv += MP_ALIGN ;
		_mp->recv &= ~( MP_ALIGN - 1 ) ;
	}
	_mp->send |= MP_NOCACHE ;
	_mp->recv |= MP_NOCACHE ;
	mpdrv_init_globals() ;
	for( i = 0 ; i < MP_DEVICE_MAX ; i ++ ) {
		_mp->recv_buf[i] = 0 ;
		_mp->recv_buf2[i] = 0 ;
	}
	for( i = 0 ; i < n ; i ++ ) {
		buf = recv[i] ;
		if( buf & ( MP_ALIGN - 1 ) ) {
			buf += MP_ALIGN ;
			buf &= ~( MP_ALIGN - 1 ) ;
		}
		buf |= MP_NOCACHE ;
		no = device[i] ;
		_mp->recv_buf[no] = buf ;
		_mp->recv_buf2[no] = buf + MP_SEND_SIZE ;
	}
	_mp->send_buf[0] = _mp->send ;
	_mp->send_buf[1] = _mp->send + n * MP_SEND_SIZE ;
	_mp->send_now = _mp->send_buf[0] ;
	for( i = 0 ; i < MP_DEVICE_MAX ; i ++ ) _mp->use[i] = 0 ;
	for( i = 0 ; i < n ; i ++ ) {
		no = device[i] ;
		switch( no ) {
		case 0 :
		case 6 :
		case 12 :
		case 18 :
			_mp->use[no] = 'r' ;
			break ;
		default :
			_mp->use[no] = 'e' ;
			break ;
		}
	}
	for( j = 0 ; j < MP_ROOT_MAX ; j ++ ) {
		if( _mp->use[_mp_RootDeviceNo[j]] ) mpdrv_set_dreq_ns( _mp_RootDeviceNo[j] ) ;
	}
	mpdrv_set_end_ns() ;
	_mp->ready = 1 ;
	_mp->reg[MP_REG_PROTECT] = MP_PROTECT_ALL ;
	_mp->reg[MP_REG_TRIGGER] = 0 ;
	_mp->reg[MP_REG_CONTROL] = _mp->timeout | _mp->speed ;
	_mp->reg[MP_REG_ENABLE] = 1 ;
	return MP_OK ;
}

/* Asks each device nobody has asked anything what it is asked every frame. */
static Sint32 set_commands( void )
{
	Sint32 i ;
	MP_DEVICE *dev ;
	MP_DEVICE_INFO *info ;
	Uint32 function ;

	dev = _mp->device ;
	info = _mp->info ;
	if( _mp->optimize_now > 0 ) mpdrv_insertnop( _mp->optimize_now ) ;
	for( i = 0 ; i < MP_DEVICE_MAX ; i ++, dev ++, info ++ ) {
		if( _mp->use[i] == 0 ) continue ;
		if( dev->request == 0 ) {
			switch( dev->command ) {
			case MP_CMD_DEVICE :
				mpdrv_set_dreq_ns( i ) ;
				break ;
			case MP_CMD_ALLSTATUS :
				mpdrv_set_allstatreq_ns( i ) ;
				break ;
			case MP_CMD_RESET :
				mpdrv_set_dreset_ns( i ) ;
				break ;
			case MP_CMD_KILL :
				mpdrv_set_dkill_ns( i ) ;
				break ;
			case MP_CMD_GETCOND :
				function = info->function ;
				if( function & 1 ) function = 1 ;
				mpdrv_set_getcond_ns( i, function ) ;
				break ;
			case MP_CMD_GETMEDIA :
				break ;
			case MP_CMD_READ :
				break ;
			case MP_CMD_WRITE :
				break ;
			case MP_CMD_GETERROR :
				break ;
			case MP_CMD_NONE :
			case MP_CMD_END :
				break ;
			default :
				break ;
			}
		}
	}
	mpdrv_set_end_ns() ;
	return MP_OK ;
}

/* Sends a frame's requests. */
Sint32 mpdrv_frame_send( void )
{
	Sint32 i ;
	MP_DEVICE *dev ;

	if( _mp->ready != 1 ) return MP_ERR_NOINIT ;
	if( _mp->reg[MP_REG_START] & 1 ) return MP_ERR_BUSY ;
	if( !MP_LOCK() ) {
		mpdrv_dpf( "***FATAL ERROR:Cannot get semaphore!\n" ) ;
		return MP_ERR_SEMAPHORE ;
	}
	if( _mp->gun_mode_now != _mp->gun_mode ) {
		_mp->gun_mode_now = _mp->gun_mode ;
		if( _mp->gun_mode ) {
			_mp->timeout = ( kdgGunModeTimeout * 1000 / 20 ) << 16 ;
			_mp->reg[MP_REG_ENABLE] = 0 ;
			_mp->reg[MP_REG_CONTROL] = _mp->timeout | _mp->speed ;
			_mp->reg[MP_REG_ENABLE] = 1 ;
		}
		else {
			_mp->timeout = MP_TIMEOUT_MAX ;
			_mp->reg[MP_REG_ENABLE] = 0 ;
			_mp->reg[MP_REG_CONTROL] = _mp->timeout | _mp->speed ;
			_mp->reg[MP_REG_ENABLE] = 1 ;
		}
	}
	set_commands() ;
	_mp->send_last = _mp->send_buf[_mp->send_no] ;
	_mp->reg[MP_REG_TABLE] = mpdrv_v2p( _mp->send_buf[_mp->send_no] ) ;
	_mp->reg[MP_REG_START] = 1 ;
	_mp->unk_0FD8 = 0 ;
	_mp->send_no ^= 1 ;
	_mp->send_now = _mp->send_buf[_mp->send_no] ;
	_mp->unk_10B4 ^= 1 ;
	_mp->unk_0FDC = 0 ;
	dev = _mp->device ;
	for( i = 0 ; i < MP_DEVICE_MAX ; i ++, dev ++ ) {
		if( _mp->use[i] ) {
			dev->sent = dev->request ;
			dev->request = 0 ;
			dev->sent_id = dev->request_id ;
			dev->request_id = 0 ;
		}
	}
	_mp->ready = 0 ;
	MP_UNLOCK() ;
	return MP_OK ;
}

/* Before a frame's answers are read: 0 if they are all in. The driver is locked from here. */
Sint32 mpdrv_frame_recv_pre( void )
{
	Sint32 i ;			/* these two are not used */
	MP_DEVICE *dev ;

	if( _mp->ready != 0 ) return MP_ERR_NOINIT ;
	if( _mp->reg[MP_REG_START] & 1 ) return MP_ERR_BUSY ;
	if( !MP_LOCK() ) {
		mpdrv_dpf( "***FATAL ERROR:Cannot get semaphore!\n" ) ;
		return MP_ERR_SEMAPHORE ;
	}
	return MP_OK ;
}

/* After them: the next frame may be sent. */
Sint32 mpdrv_frame_recv_post( void )
{
	_mp->ready = 1 ;
	MP_UNLOCK() ;
	return MP_OK ;
}

/* Reads a frame's answers. */
Sint32 mpdrv_frame_recv_main( void )
{
	Sint32 i, j ;
	MP_DEVICE *dev ;	/* not used */

	for( i = 0 ; i < MP_ROOT_MAX ; i ++ ) {
		if( _mp->use[_mp_RootDeviceNo[i]] == 0 ) continue ;
		mpdrv_check_port( i ) ;
		for( j = 0 ; j < MP_UNIT_MAX ; j ++ ) {
			if( _mp->use[i * MP_UNIT_MAX + j] ) mpdrv_make_devicedata( i * MP_UNIT_MAX + j, i ) ;
		}
	}
	return MP_OK ;
}

/* Stops the driver, once the last transfer is done or has taken too long. */
Sint32 mpdrv_exit( void )
{
	Uint32 time ;

	time = syTmrGetCount() ;
	while( _mp->reg[MP_REG_START] & 1 ) {
		if( syTmrDiffCount( time, syTmrGetCount() ) > EXIT_WAIT ) break ;
	}
	_mp->reg[MP_REG_START] = 0 ;
	_mp->reg[MP_REG_ENABLE] = 0 ;
	_mp->reg[MP_REG_TRIGGER] = 0 ;
	_mp->reg[MP_REG_PROTECT] = MP_PROTECT_ALL ;
	_mp->reg[MP_REG_CONTROL] = MP_TIMEOUT_MAX ;
	_mp->reg[MP_REG_TABLE] = MP_TABLE_NONE ;
	time = syTmrGetCount() ;
	while( _mp->reg[MP_REG_START] & 1 ) {
		if( syTmrDiffCount( time, syTmrGetCount() ) > EXIT_WAIT2 ) break ;
	}
	return MP_OK ;
}

/* Debug text. */
void mpdrv_dpf( const char *format, ... )
{
	char *arg ;

	if( _mp->debug ) {
		arg = ( ( Uint32 )( ( char * )&format + 4 ) & 3 ) ? ( char * )&format + 8 : ( char * )&format + 4 ;
		vsprintf( dpf_buf, format, arg ) ;
		if( dpf_out ) dpf_out( dpf_buf ) ;
	}
}

MP_DEVICE *mpdrv_get_device( Sint32 no )
{
	return &_mp->device[no] ;
}

MP_DEVICE_INFO *mpdrv_get_deviceinfo( Sint32 no )
{
	return &_mp->info[no] ;
}

MP_PORT *mpdrv_get_portstatus( Sint32 port )
{
	return &_mp->port[port] ;
}

/* Whether a device has answered a request. */
Sint32 mpdrv_stat( Sint32 no, Sint32 id )
{
	MP_DEVICE *dev ;

	dev = mpdrv_get_device( no ) ;
	if( dev->done_id == id ) return 1 ;
	else return 0 ;
}

/* Whether a device was changed for another. */
Sint32 mpdrv_ischanged( Sint32 no )
{
	MP_DEVICE *dev ;

	dev = mpdrv_get_device( no ) ;
	return dev->changed ;
}

void mpdrv_recognize( Sint32 no )
{
	MP_DEVICE *dev ;

	dev = mpdrv_get_device( no ) ;
	dev->recognized = 1 ;
}

/* The settings, and how each stands. */
void mpdrv_timeout( Sint32 n )
{
	_mp->timeout = n << 16 ;
}

Sint32 mpdrv_get_timeout( void )
{
	return ( Uint16 )( _mp->timeout >> 16 ) ;
}

void mpdrv_swapmode( Uint32 mode )
{
	_mp->swap = mode & 1 ;
}

Sint32 mpdrv_get_swapmode( void )
{
	return _mp->swap ;
}

void mpdrv_nopcount( Sint32 n )
{
	_mp->nop_count = n ;
}

Sint32 mpdrv_get_nopcount( void )
{
	return _mp->nop_count ;
}

void mpdrv_speed( Uint32 speed )
{
	_mp->speed = speed ;
}

Uint32 mpdrv_get_speed( void )
{
	return _mp->speed ;
}

void mpdrv_get_version( Sint32 *major, Sint32 *minor )
{
	if( major ) *major = _mp_MajorVersion ;
	if( minor ) *minor = _mp_MinorVersion ;
}

void mpdrv_debugmode( Sint32 mode )
{
	_mp->debug = mode ;
}

Sint32 mpdrv_get_debugmode( void )
{
	return _mp->debug ;
}

void mpdrv_dreqcount( Sint32 n )
{
	_mp->dreq_count = n ;
}

Sint32 mpdrv_get_dreqcount( void )
{
	return _mp->dreq_count ;
}

void mpdrv_optimize( Sint32 n )
{
	_mp->optimize = n ;
	_mp->optimize_now = n ;
}

Sint32 mpdrv_get_optimize( void )
{
	return _mp->optimize_now ;
}

Uint32 mpdrv_get_lastsendaddr( void )
{
	return _mp->send_last ;
}

void mpdrv_rootplay( Sint32 mode )
{
	_mp->root_play = mode ;
}

Sint32 mpdrv_get_rootplay( void )
{
	return _mp->root_play ;
}

void mpdrv_gunmode( Sint32 mode )
{
	_mp->gun_mode = mode ;
}

/* The mode in use, not the one asked for. */
Sint32 mpdrv_get_gunmode( void )
{
	return _mp->gun_mode_now ;
}

void mpdrv_autoflash( Sint32 mode )
{
	_mp->autoflash = mode ;
}

Sint32 mpdrv_get_autoflash( void )
{
	return _mp->autoflash ;
}
