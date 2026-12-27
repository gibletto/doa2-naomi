/* nlintr: the NAOMI library's interrupt layer: the functions an application hangs on Kamui2's and
   Shinobi's callbacks or puts in the vector table, and the interrupt priorities.
   The interrupts are numbered: 0 the end of a render, 1 the V-blank, 2 the H-blank, 3 the external
   interrupt, 4 to 10 the timers and the serial port, 11 a texture overflow. */
#include "types.h"

#define set_imask( mask )	_builtin_set_imask( mask )
#define get_imask()	_builtin_get_imask()
#define set_cr( cr )	_builtin_set_cr( cr )
#define get_cr()	_builtin_get_cr()
#define get_vbr()	_builtin_get_vbr()

/* the status register's bit that blocks interrupts */
#define SR_BL		0x10000000
#define NLI_INTR_MAX	12

/* the first of the SH-4's priority registers, and the vector base */
#define REG_IPR		0xFFD00004
#define VBR_BASE	0x0C000000
#define VBR_VECTOR	0x000001C0

/* the events of Shinobi's interrupt chain */
#define EVENT_VBLANK	0x900
#define EVENT_HBLANK	0x920
#define EVENT_EXTERNAL	0xB00

typedef Sint32 ( *NLINTRFUNC )( void );

/* where an interrupt's priority lives: its register, its shift and the bits it takes */
typedef struct NLINTRPRIORITY {
	Sint8	reg;
	Sint8	shift;
	Sint16	mask;
} NLINTRPRIORITY;

/* the block at the vector base: the exception entries, then a handler for each 0x20 of event code */
typedef struct NLVBR {
	Sint8		entry[VBR_VECTOR];
	NLINTRFUNC	vector[0x80];
} NLVBR;

extern void kmSetEORCallback( NLINTRFUNC func, void *arg );
extern void kmSetTexOverflowCallback( NLINTRFUNC func, void *arg );
extern void kmSetWaitVsyncCallback( NLINTRFUNC func, void *arg );
extern void kmSetHSyncLine( Sint32 line );
extern Sint32 syChainAddHandler( Sint32 event, NLINTRFUNC func, Uint32 priority, void *arg );
extern void syChainDeleteHandler( Sint32 handle );
extern Uint32 sygIntMode;
extern Uint32 sygIntStack;

Sint32 nlSetIntrFunction( Sint32 num, NLINTRFUNC func );
Sint32 nlSetIntrPriority( Sint32 num, Sint32 priority );
Sint32 nlSynchFunction( NLINTRFUNC func );

/* the event codes of interrupts 4 to 10: the three timers, and the serial port's four */
static const Sint16 nli_vector[7] = { 0x0400, 0x0420, 0x0440, 0x0700, 0x0720, 0x0740, 0x0760 };
/* the priorities at the start: all off */
static const Sint16 nli_priority_init[12][2] = {
	{ 0, 0 }, { 1, 0 }, { 2, 0 }, { 3, 0 }, { 4, 0 }, { 5, 0 },
	{ 6, 0 }, { 7, 0 }, { 8, 0 }, { 9, 0 }, { 10, 0 }, { 11, 0 }
};
const char * const libintrBuild = "\nlibintr Ver 1.03 Build:" "Apr  5 1999" " " "17:01:52" "\n";

static NLINTRFUNC nli_func[NLI_INTR_MAX];
static Sint32 nli_handle[NLI_INTR_MAX];

/* Clears the functions and the priorities. */
void nlInitInterrupt( void )
{
	Sint32 i;
	Uint32 sr;
	const Sint16 *init;

	set_cr( ( sr = get_cr() ) | SR_BL );
	for( i = 0; i < NLI_INTR_MAX; i++ ){
		nli_func[i] = 0;
		nli_handle[i] = -1;
	}
	init = &nli_priority_init[0][0];
	for( i = 0; i < 12; i++, init += 2 )
		nlSetIntrPriority( init[0], init[1] );
	for( i = 0; i < NLI_INTR_MAX; i++ )
		nlSetIntrFunction( i, 0 );
	nlSynchFunction( 0 );
	set_cr( sr );
}

/* How each interrupt's function is set: by Kamui2's callback, on Shinobi's interrupt chain (the
   function there before is taken off first), or straight in the vector table. */
static Sint32 nli_set_eor( Sint32 num, NLINTRFUNC func )
{
	kmSetEORCallback( func, 0 );
	nli_func[0] = func;
	return 1;
}

static Sint32 nli_set_vblank( Sint32 num, NLINTRFUNC func )
{
	if( nli_func[1] != 0 ){
		nli_func[1] = 0;
		syChainDeleteHandler( nli_handle[1] );
		nli_handle[1] = -1;
	}
	if( func != 0 ){
		nli_func[1] = func;
		nli_handle[1] = syChainAddHandler( EVENT_VBLANK, func, 0x58, 0 );
	}
	return 1;
}

static Sint32 nli_set_hblank( Sint32 num, NLINTRFUNC func )
{
	if( nli_func[2] != 0 ){
		nli_func[2] = 0;
		syChainDeleteHandler( nli_handle[2] );
		nli_handle[2] = -1;
	}
	if( func != 0 ){
		nli_func[2] = func;
		nli_handle[2] = syChainAddHandler( EVENT_HBLANK, func, 0, 0 );
	}
	return 1;
}

static Sint32 nli_set_external( Sint32 num, NLINTRFUNC func )
{
	if( nli_func[3] != 0 ){
		nli_func[3] = 0;
		syChainDeleteHandler( nli_handle[3] );
		nli_handle[3] = -1;
	}
	if( func != 0 ){
		nli_func[3] = func;
		nli_handle[3] = syChainAddHandler( EVENT_EXTERNAL, func, 0, 0 );
	}
	return 1;
}

/* an event code is eight times its handler's offset in the table */
static Sint32 nli_set_vector( Sint32 num, NLINTRFUNC func )
{
	Uint32 code;

	code = nli_vector[num - 4];
	*(NLINTRFUNC *)( (Uint32)( (NLVBR *)get_vbr() )->vector + ( code >> 3 ) ) = func;
	return 1;
}

static Sint32 nli_set_overflow( Sint32 num, NLINTRFUNC func )
{
	kmSetTexOverflowCallback( func, 0 );
	nli_func[11] = func;
	return 1;
}

static Sint32 nli_set_none( Sint32 num, NLINTRFUNC func )
{
	return 0;
}

static Sint32 ( *nli_set_table[NLI_INTR_MAX] )( Sint32 num, NLINTRFUNC func ) = {
	nli_set_eor, nli_set_vblank, nli_set_hblank, nli_set_external,
	nli_set_vector, nli_set_vector, nli_set_vector, nli_set_vector, nli_set_vector, nli_set_vector, nli_set_vector,
	nli_set_overflow
};

/* Sets the function of an interrupt; 0 when there is no such interrupt. */
Sint32 nlSetIntrFunction( Sint32 num, NLINTRFUNC func )
{
	Sint32 imask;
	Sint32 ret;

	imask = get_imask();
	set_imask( 14 );
	if( num < NLI_INTR_MAX )
		ret = nli_set_table[num]( num, func );
	else
		ret = nli_set_none( num, func );
	set_imask( imask );
	return ret;
}

/* How each interrupt's function is read back. */
static Sint32 nli_get_func( Sint32 num, NLINTRFUNC *func )
{
	*func = nli_func[num];
	return 1;
}

static Sint32 nli_get_vector( Sint32 num, NLINTRFUNC *func )
{
	Sint32 code;

	code = nli_vector[num - 4];
	*func = *(NLINTRFUNC *)( (Uint32)( (NLVBR *)VBR_BASE )->vector + code / 8 );
	return 1;
}

static Sint32 nli_get_none( Sint32 num, NLINTRFUNC *func )
{
	*func = 0;
	return 0;
}

static Sint32 ( *nli_get_table[NLI_INTR_MAX] )( Sint32 num, NLINTRFUNC *func ) = {
	nli_get_func, nli_get_func, nli_get_func, nli_get_func,
	nli_get_vector, nli_get_vector, nli_get_vector, nli_get_vector, nli_get_vector, nli_get_vector, nli_get_vector,
	nli_get_func
};

/* Gets the function of an interrupt; 0 when there is no such interrupt. */
Sint32 nlGetIntrFunction( Sint32 num, NLINTRFUNC *func )
{
	Sint32 ret;

	if( num < NLI_INTR_MAX )
		ret = nli_get_table[num]( num, func );
	else
		ret = nli_get_none( 0, func );
	return ret;
}

/* each priority's place in the three priority registers */
static NLINTRPRIORITY nli_priority[12] = {
	{ 8, 0, 0x000F }, { 8, 12, 0xF000 }, { 8, 8, 0x0F00 }, { 0, 12, 0xF000 }, { 0, 8, 0x0F00 }, { 0, 4, 0x00F0 },
	{ 0, 0, 0x000F }, { 4, 4, 0x00F0 }, { 8, 4, 0x00F0 }, { 4, 12, 0xF000 }, { 4, 8, 0x0F00 }, { 0, 0, 0 }
};

/* Sets one of the SH-4's interrupt priorities, 0 to 15. */
Sint32 nlSetIntrPriority( Sint32 num, Sint32 priority )
{
	Uint32 sr;
	Sint32 mask;
	volatile Uint16 *reg;

	if( num > 12 )
		return 0;
	if( priority < 0 || priority > 15 )
		return 0;
	set_cr( ( sr = get_cr() ) | SR_BL );
	reg = (volatile Uint16 *)( REG_IPR + nli_priority[num].reg );
	mask = nli_priority[num].mask;
	*reg = ( *reg & ~mask ) | ( priority << nli_priority[num].shift );
	*reg;
	set_cr( sr );
	return 1;
}

Sint32 nlGetIntrPriority( Sint32 num, Sint32 *priority )
{
	volatile Uint16 *reg;

	if( num > 12 )
		return 0;
	reg = (volatile Uint16 *)( REG_IPR + nli_priority[num].reg );
	*priority = ( *reg >> nli_priority[num].shift ) & 15;
	return 1;
}

/* Sets the function Kamui2 calls while it waits for the V-blank. */
Sint32 nlSynchFunction( NLINTRFUNC func )
{
	Uint32 sr;

	set_cr( ( sr = get_cr() ) | SR_BL );
	kmSetWaitVsyncCallback( func, 0 );
	set_cr( sr );
	return 0;
}

/* Not there: it stops. */
void nlSetHSynchMode( void )
{
	for( ;; )
		;
}

void nlIntrSetHSynchLine( Sint32 line )
{
	kmSetHSyncLine( line );
}

/* Gives the interrupts a stack of their own. */
void nlSetIntrStack( Uint32 top )
{
	sygIntMode = 0x80000000;
	sygIntStack = top;
}
