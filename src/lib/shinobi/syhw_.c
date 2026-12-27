/* Starts and stops the machine's hardware for the library: the interrupts, the cache, the timers and
   the DMA channels. */
#include "types.h"

#define get_imask()			_builtin_get_imask()
#define set_imask( mask )	_builtin_set_imask( mask )

#define NOCACHE			0xA0000000	/* the same memory, past the cache */
#define UNCACHED( func )	( ( Uint32 )( func ) | NOCACHE )

#define CCR				( *( volatile Uint32 * )0xFF00001C )	/* the cache's control */
#define CCR_CLEAR_CODE	0x800			/* empties the instruction cache */
#define OC_ADDRESS		0xF4000000		/* the data cache's tags, 32 bytes apart */
#define OC_SIZE			0x4000
#define CACHE_LINE		32

#define ICR				( *( volatile Uint16 * )0xFFD00000 )	/* the CPU's interrupt control */
#define IPRA			( *( volatile Uint16 * )0xFFD00004 )	/* and priorities */
#define IPRB			( *( volatile Uint16 * )0xFFD00008 )
#define IPRC			( *( volatile Uint16 * )0xFFD0000C )

/* syIntCtrl_, sySq_, syCache_, sh4tmr_, syChain_ and the G2 bus's module */
extern void syIntInit( Uint32 mode, void *stack ) ;
extern void sySqInit( void ) ;
extern void sySqFinish( void ) ;
extern void syCacheInit_P2_( Uint32 mode ) ;
extern void syTmrInit( void ) ;
extern void syChainInit( void ) ;
extern void syG2SysInit( Sint32 mode ) ;

static void clear_cache( void ) ;
static void set_registers( void ) ;
void syHwCacheFinish( void ) ;

#define HW_REG_MAX		91		/* six more than are used: the list ends at address 0 */

/* a register and what it starts with */
typedef struct HW_REG {
	Uint32	address;
	Uint32	data;
} HW_REG;

const char		sygHwBuild[] = "\nsyHw Ver 1.06am Build:Apr 24 1999 20:07:24\n" ;
const Uint32	sygCacheForm = 0x105 ;	/* both caches on */
const Uint32	sygIntMode = 0 ;		/* nlSetIntrStack writes 0x80000000 here: a stack of their own for interrupts, */
void			*sygIntStack = 0 ;	/* and here where it is */

static const HW_REG	sygHwRegs[HW_REG_MAX] = {
	/* Channel 2 DMA, and the sort DMA */
	{ 0xA05F6800, 0x11FF0000 },
	{ 0xA05F6804, 0x00000020 },
	{ 0xA05F6810, 0x0CFF0000 },
	{ 0xA05F6814, 0x0CFF0000 },
	{ 0xA05F6818, 0x00000000 },
	{ 0xA05F681C, 0x00000000 },
	{ 0xA05F6840, 0x00000000 },
	{ 0xA05F6844, 0x00000000 },
	{ 0xA05F6848, 0x00000000 },
	{ 0xA05F684C, 0x00000000 },
	{ 0xA05F6884, 0x00000000 },
	{ 0xA05F6888, 0x00000000 },
	{ 0xA05F68A0, 0x80000000 },
	{ 0xA05F68A4, 0x00000000 },
	{ 0xA05F68AC, 0x00000000 },
	/* the interrupt controller: nothing let through */
	{ 0xA05F6910, 0x00000000 },
	{ 0xA05F6914, 0x00000000 },
	{ 0xA05F6918, 0x00000000 },
	{ 0xA05F6920, 0x00000000 },
	{ 0xA05F6924, 0x00000000 },
	{ 0xA05F6928, 0x00000000 },
	{ 0xA05F6930, 0x00000000 },
	{ 0xA05F6934, 0x00000000 },
	{ 0xA05F6938, 0x00000000 },
	{ 0xA05F6940, 0x00000000 },
	{ 0xA05F6944, 0x00000000 },
	{ 0xA05F6950, 0x00000000 },
	{ 0xA05F6954, 0x00000000 },
	/* the maple bus */
	{ 0xA05F6C04, 0x0CFF0000 },
	{ 0xA05F6C10, 0x00000000 },
	{ 0xA05F6C14, 0x00000000 },
	{ 0xA05F6C80, 0xC3500000 },
	{ 0xA05F6C8C, 0x61557F00 },
	{ 0xA05F6CE8, 0x00000001 },
	/* the G2 bus and its four channels */
	{ 0xA05F7800, 0x009F0000 },
	{ 0xA05F7804, 0x0CFF0000 },
	{ 0xA05F7808, 0x00000020 },
	{ 0xA05F780C, 0x00000000 },
	{ 0xA05F7810, 0x00000005 },
	{ 0xA05F7814, 0x00000000 },
	{ 0xA05F781C, 0x00000000 },
	{ 0xA05F7820, 0x009F0000 },
	{ 0xA05F7824, 0x0CFF0000 },
	{ 0xA05F7828, 0x00000020 },
	{ 0xA05F782C, 0x00000000 },
	{ 0xA05F7830, 0x00000005 },
	{ 0xA05F7834, 0x00000000 },
	{ 0xA05F783C, 0x00000000 },
	{ 0xA05F7840, 0x009F0000 },
	{ 0xA05F7844, 0x0CFF0000 },
	{ 0xA05F7848, 0x00000020 },
	{ 0xA05F784C, 0x00000000 },
	{ 0xA05F7850, 0x00000005 },
	{ 0xA05F7854, 0x00000000 },
	{ 0xA05F785C, 0x00000000 },
	{ 0xA05F7890, 0x0000001B },
	{ 0xA05F7894, 0x00000271 },
	{ 0xA05F7898, 0x00000000 },
	{ 0xA05F789C, 0x00000001 },
	{ 0xA05F78A0, 0x00000000 },
	{ 0xA05F78A4, 0x00000000 },
	{ 0xA05F78A8, 0x00000000 },
	{ 0xA05F78AC, 0x00000000 },
	{ 0xA05F78B0, 0x00000000 },
	{ 0xA05F78B4, 0x00000000 },
	{ 0xA05F78B8, 0x00000000 },
	{ 0xA05F78BC, 0x46597F00 },
	/* the video chip's DMA */
	{ 0xA05F7C00, 0x04FF0000 },
	{ 0xA05F7C04, 0x0CFF0000 },
	{ 0xA05F7C08, 0x00000020 },
	{ 0xA05F7C0C, 0x00000000 },
	{ 0xA05F7C10, 0x00000000 },
	{ 0xA05F7C14, 0x00000000 },
	{ 0xA05F7C80, 0x67027F00 },
	/* Channel 2 DMA, and the sort DMA */
	{ 0xA05F6808, 0x00000000 },
	{ 0xA05F6820, 0x00000000 },
	/* the maple bus */
	{ 0xA05F6C18, 0x00000000 },
	{ 0xA05F7418, 0x00000000 },
	/* the G2 bus and its four channels */
	{ 0xA05F7818, 0x00000000 },
	{ 0xA05F7838, 0x00000000 },
	{ 0xA05F7858, 0x00000000 },
	/* the video chip's DMA */
	{ 0xA05F7C18, 0x00000000 },
	/* the interrupt controller: nothing let through */
	{ 0xA05F6900, 0xFFFFFFFF },
	{ 0xA05F6908, 0xFFFFFFFF },
	{ 0, 0 }
};

void syHwInit( void )
{
	set_registers() ;
	syIntInit( sygIntMode, sygIntStack ) ;
	sySqInit() ;
	( ( void ( * )( Uint32 ) )UNCACHED( syCacheInit_P2_ ) )( sygCacheForm ) ;
	syTmrInit() ;
}

/* On the NAOMI the board's own program has done the rest. */
void syHwInit_NAOMI( void )
{
	syIntInit( sygIntMode, sygIntStack ) ;
	syTmrInit() ;
}

void syHwInit2( void )
{
	syChainInit() ;
	syG2SysInit( 0 ) ;
}

void syHwFinish( void )
{
	Sint32 mask ;

	mask = get_imask() ;
	set_imask( 15 ) ;
	sySqFinish() ;
	syHwCacheFinish() ;
	set_imask( mask ) ;
}

/* Turns the caches off, from a routine that runs outside them. */
void syHwCacheFinish( void )
{
	void ( *func )( void ), ( *cached )( void ) ;

	cached = clear_cache ;
	func = ( void ( * )( void ) )UNCACHED( cached ) ;
	func() ;
}

static void clear_cache( void )
{
	Sint32 tag ;

	CCR = 0 ;
	for( tag = OC_ADDRESS ; tag < ( Sint32 )( OC_ADDRESS + OC_SIZE ) ; tag += CACHE_LINE ) *( Uint32 * )tag = 0 ;
	CCR = CCR_CLEAR_CODE ;
	CCR = 0 ;
}

static void set_registers( void )
{
	const HW_REG *reg ;

	ICR = 0 ;
	IPRA = 0 ;
	IPRB = 0 ;
	IPRC = 0 ;
	for( reg = sygHwRegs ; ; reg ++ ) {
		if( reg->address == 0 ) break ;
		*( Uint32 * )reg->address = reg->data ;
	}
}
