/* port_prefix.h: included before every game file in a host build. It stands in for what SHC
   supplied: its built-in routines. */
#ifndef PORT_PREFIX_H
#define PORT_PREFIX_H

#define HOST_PORT 1

int host_get_imask( void ) ;
void host_set_imask( int mask ) ;
int host_poll( void ) ;		/* 1 from the second call in a frame; time passes: for a loop that waits for an interrupt */
void prefetch( void *p ) ;	/* sends a store queue */
#define LIBNAOMI_NLREG_H	/* the library's registers are port/data/nlreg.h's */
extern unsigned long host_qacr[2], host_fb_clip[2] ;
void state_model( int *obj ) ;	/* port/net/state.h, for netplay's state: these four change nothing */
void state_skin( int slot, int *obj ) ;
void state_ram( void *at, unsigned int n ) ;
int state_unseen( void ) ;		/* 1 in a frame run again that nobody sees */
void state_files( void ) ;
#define _builtin_get_imask()		host_get_imask()
#define _builtin_set_imask( m )		host_set_imask( m )
#define _builtin_sqrtf( x )		__builtin_sqrtf( x )
#define _builtin_fabsf( x )		__builtin_fabsf( x )
#define _builtin_strcpy( d, s )		__builtin_strcpy( d, s )
#define _builtin_strcmp( a, b )		__builtin_strcmp( a, b )
#define _builtin_prefetch( p )		prefetch( ( void * )( p ) )

/* c + a * b as one instruction, where SHC made it so (port/data/fmac.tsv). Its operands are taken in the order SHC's code
   takes them, as a call's arguments are in no set order */
#include "sh4_float.h"
#define FMAC( a, b, c )		__extension__ ( { float fmac_a = ( a ) ; float fmac_b = ( b ) ; sh_fmac( fmac_a, fmac_b, c ) ; } )

/* the names the host's C library has too */
#define fopen	host_fopen
#define fread	host_fread
#define fclose	host_fclose
#define rand		host_rand

/* a float made an unsigned integer goes through the SH-4's ftrc, which is signed: an angle under 0 keeps its low bits.
   ARM's own unsigned conversion gives 0 there, so the game's C takes the signed one */
#ifdef __arm__
__asm__(".macro vcvt.u32.f32 to, from\n"
        "\tvcvt.s32.f32 \\to, \\from\n"
        ".endm\n");
#endif

#endif
