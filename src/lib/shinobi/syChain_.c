/* Interrupt handlers in chains: any number of routines on one interrupt, called in order of their
   level. The video chip's own interrupts all come in on three of the CPU's, and are told apart here. */
#include "types.h"

#define get_imask()			_builtin_get_imask()
#define set_imask( mask )	_builtin_set_imask( mask )
#define get_vbr()			_builtin_get_vbr()

#define INTEVT			( *( volatile Uint32 * )0xFF000028 )	/* the interrupt that came */
#define INT_STATUS		( *( Uint32 * )0xA05F6900 )	/* the video chip's, that came */
#define EXT_STATUS		( *( Uint32 * )0xA05F6904 )
#define INT_LEVEL4		( *( Uint32 * )0xA05F6920 )	/* and those let through at level 4 */
#define EXT_LEVEL4		( *( Uint32 * )0xA05F6924 )

#define NODE_MAX		256
#define CHAIN_MAX		0xC0		/* by an interrupt's code / 16 */
#define NODE_USED		0x80000000

/* the codes: the CPU's own up to 0x8FF, then the video chip's */
#define CODE_CPU_FIRST	0x200
#define CODE_VSYNC		0x900
#define CODE_HSYNC		0x920
#define CODE_NORMAL		0xA00		/* and up by 0x20: INT_STATUS's bits from 12 */
#define CODE_EXTERNAL	0xB00		/* the same: EXT_STATUS's bits from 0 */
#define NORMAL_BIT		12
#define NORMAL_MAX		7
#define EXTERNAL_MAX	4

typedef void ( *SY_FUNC )( void *arg ) ;

/* a routine in a chain */
typedef struct SY_NODE {
	SY_FUNC	func;				/* 0 */
	struct SY_NODE	*next;		/* 4 */
	void	*arg;				/* 8 */
	Uint32	level;				/* C: the lowest is called first; NODE_USED while it is in a chain */
} SY_NODE;

/* the CPU's handlers: a pointer for each of its codes */
#define VECTOR( code )	( *( Uint32 * )( ( Uint32 )get_vbr() + ( ( ( code ) - CODE_CPU_FIRST ) >> 3 ) + 0x200 ) )
#define VECTOR_VIDEO	0x360

/* Kamui2, syIntCtrl_.c */
extern void kmSetVSyncCallback( void ( *func )( void ), void *arg ) ;
extern void kmSetHSyncCallback( void ( *func )( void ), void *arg ) ;
extern void syIntBrkRteRte( void ) ;

void syChainMasterHandler( Sint16 code ) ;
void syChainMasterHandlerPVR_V( void ) ;
void syChainMasterHandlerPVR_H( void ) ;
Sint32 syChainClx1Handler( void ) ;

const char * const	sygChainBuild = "\nsyChain Ver 1.35am Build:Apr  7 1999 01:21:34\n" ;
const Uint8		sygChainVer[4] = { 1, 3, 5, 0 } ;

static SY_NODE	node[NODE_MAX] ;		/* 0 isn't used */
static SY_NODE	*chain[CHAIN_MAX] ;

/* Empties all chains. */
void syChainInit( void )
{
	Uint32 i ;
	Uint16 mask ;

	mask = get_imask() ;
	set_imask( 15 ) ;
	for( i = 0 ; i < NODE_MAX ; i ++ ) node[i].level = 0 ;
	for( i = 0 ; i < CHAIN_MAX ; i ++ ) chain[i] = 0 ;
	set_imask( mask ) ;
}

/* Adds a routine to an interrupt's chain; the first one hooks and lets through the interrupt.
   Returns the routine's number, or 0 if there is no room. */
Uint32 syChainAddHandler( Sint16 code, SY_FUNC func, Uint32 level, void *arg )
{
	Uint16 mask ;
	Uint32 i, ret ;
	SY_NODE *next, *prev ;

	mask = get_imask() ;
	set_imask( 15 ) ;
	prev = next = chain[code >> 4] ;
	while( next && next->level < ( level | NODE_USED ) ) {
		prev = next ;
		next = next->next ;
	}
	for( i = 1 ; i < NODE_MAX ; i ++ ) {
		if( ( node[i].level & NODE_USED ) == 0 ) break ;
	}
	if( i < NODE_MAX ) {
		if( next == 0 && prev == 0 ) {
			if( code < CODE_VSYNC ) VECTOR( code ) = ( Uint32 )syChainMasterHandler ;
			else if( code == CODE_VSYNC ) kmSetVSyncCallback( syChainMasterHandlerPVR_V, 0 ) ;
			else if( code == CODE_HSYNC ) kmSetHSyncCallback( syChainMasterHandlerPVR_H, 0 ) ;
			else VECTOR( VECTOR_VIDEO ) = ( Uint32 )syChainClx1Handler ;
			chain[code >> 4] = &node[i] ;
			node[i].next = 0 ;
			node[i].func = func ;
			node[i].arg = arg ;
			node[i].level = level | NODE_USED ;
			if( ( code >> 8 ) == ( CODE_NORMAL >> 8 ) ) INT_LEVEL4 |= 1 << ( ( ( Uint8 )code >> 5 ) + NORMAL_BIT ) ;
			else if( ( code >> 8 ) == ( CODE_EXTERNAL >> 8 ) ) EXT_LEVEL4 |= 1 << ( ( Uint8 )code >> 5 ) ;
		}
		else {
			if( next == chain[code >> 4] ) {
				node[i].next = next ;
				chain[code >> 4] = &node[i] ;
				node[i].func = func ;
				node[i].arg = arg ;
				node[i].level = level | NODE_USED ;
			}
			else {
				prev->next = &node[i] ;
				node[i].next = next ;
				node[i].func = func ;
				node[i].arg = arg ;
				node[i].level = level | NODE_USED ;
			}
		}
		ret = i ;
	}
	else ret = 0 ;
	set_imask( mask ) ;
	return ret ;
}

/* Calls the routines of an interrupt's chain. */
void syChainMasterHandler( Sint16 code )
{
	SY_NODE *p ;

	p = chain[code >> 4] ;
	while( p ) {
		p->func( p->arg ) ;
		p = p->next ;
	}
}

/* The same for the two blanks, which come through Kamui2. */
void syChainMasterHandlerPVR_V( void )
{
	SY_NODE *p ;

	set_imask( 6 ) ;
	p = chain[CODE_VSYNC >> 4] ;
	while( p ) {
		p->func( p->arg ) ;
		p = p->next ;
	}
}

void syChainMasterHandlerPVR_H( void )
{
	SY_NODE *p ;

	set_imask( 6 ) ;
	p = chain[CODE_HSYNC >> 4] ;
	while( p ) {
		p->func( p->arg ) ;
		p = p->next ;
	}
}

/* The video chip's interrupt: finds which of its own came, and calls their chains. */
Sint32 syChainClx1Handler( void )
{
	Uint32 i, normal, external ;
	Sint16 code ;

	code = INTEVT ;
	switch( code >> 4 ) {
	case 0x32 :
		break ;
	case VECTOR_VIDEO >> 4 :
		set_imask( 4 ) ;
		normal = INT_STATUS & INT_LEVEL4 ;
		normal >>= NORMAL_BIT ;
		if( normal ) {
			for( i = 0 ; ( 1 << i ) != ( 1 << NORMAL_MAX ) ; i ++ ) {
				if( ( 1 << i ) & normal ) syChainMasterHandler( ( i << 5 ) + CODE_NORMAL ) ;
			}
		}
		else {
			external = EXT_STATUS & EXT_LEVEL4 ;
			for( i = 0 ; ( 1 << i ) != ( 1 << EXTERNAL_MAX ) ; i ++ ) {
				if( ( 1 << i ) & external ) syChainMasterHandler( ( i << 5 ) + CODE_EXTERNAL ) ;
			}
		}
		break ;
	case 0x3A :
		break ;
	}
	return 0 ;
}

/* Takes a routine out of its chain; the last one unhooks and stops the interrupt. */
void syChainDeleteHandler( Uint32 no )
{
	Uint16 mask ;
	Uint32 i ;
	Sint32 code ;

	mask = get_imask() ;
	set_imask( 15 ) ;
	for( i = 1 ; i < NODE_MAX ; i ++ ) {
		if( node[i].next == &node[no] && ( node[i].level & NODE_USED ) ) break ;
	}
	if( i != NODE_MAX ) {
		node[i].next = node[no].next ;
		node[no].level = 0 ;
	}
	else {
		for( i = 1 ; i < CHAIN_MAX ; i ++ ) {
			if( chain[i] == &node[no] ) {
				chain[i] = node[no].next ;
				node[no].level = 0 ;
				if( chain[i] == 0 ) {
					if( i == ( CODE_VSYNC >> 4 ) ) kmSetVSyncCallback( 0, 0 ) ;
					else if( i == ( CODE_HSYNC >> 4 ) ) kmSetHSyncCallback( 0, 0 ) ;
					else {
						code = i << 4 ;
						if( ( ( Sint16 )code >> 8 ) == ( CODE_NORMAL >> 8 ) ) INT_LEVEL4 &= ~( 1 << ( ( ( Uint8 )code >> 5 ) + NORMAL_BIT ) ) ;
						else if( ( ( Sint16 )code >> 8 ) == ( CODE_EXTERNAL >> 8 ) ) EXT_LEVEL4 &= ~( 1 << ( ( Uint8 )code >> 5 ) ) ;
						VECTOR( i << 4 ) = ( Uint32 )syIntBrkRteRte ;
					}
				}
				break ;
			}
		}
		if( i == CHAIN_MAX ) ;		/* no such routine: nothing is done */
	}
	set_imask( mask ) ;
}
