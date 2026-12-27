/* The sound (sound.c): the driver and banks in the AICA, the queue of sounds to start, the
   fighters' voices and the music streamed from the cart. */
#ifndef SOUND_H
#define SOUND_H

#include "types.h"
#include "player.h"

/* the sound buffer in the AICA's memory, through the uncached area */
#define SND_BUF		( ( Uint8 * )0xADE00000 )
#define SND_PACK	( ( Sint32 * )SND_BUF )		/* a bank loaded there */

/* the banks */
#define BANK_SE		0		/* the effects (fight_se.bin) */
#define BANK_SYS	1		/* the system voice (sy_voice.bin) */
#define BANK_EXT	2		/* a scene's own effects */
#define BANK_BGM	3		/* the music */
#define BANK_VOICE	4		/* the fighters' voices from here */

/* a sound number: below 0x1000 an effect, then the voices, the system voice, and the rest */
#define SND_VOICE	0x1000
#define SND_SYS		0x2000
#define SND_EXT		0x3000
#define SND_STG		0x4000		/* from here a stage's own, by its place in the bank */

/* the effects */
#define SE_BREAK	6		/* a piece of a stage breaks */
#define SE_CURSOR	35
#define SE_DECIDE	36
#define SE_DELETE	41
#define SE_COUNT	45		/* a second of the continue's count */
#define SE_ITEM		45		/* the same, for an item picked up */
#define SE_COIN		46
#define SE_WING		55		/* a beat of the wings */

/* the system voice's words */
#define VOICE_GET_READY	0x2000
#define VOICE_START		0x2001
#define VOICE_KO		0x2002
#define VOICE_DOUBLE_KO	0x2003
#define VOICE_TIME_UP	0x2004
#define VOICE_DRAW		0x2006
#define VOICE_GREAT		0x2007
#define VOICE_GREATEST	0x2008
#define VOICE_CHALLENGER	0x2009	/* another player joins */
#define VOICE_WINNER	0x200A
#define VOICE_YOU_LOSE	0x200B
#define VOICE_GAME_OVER	0x200C

#define SND_COIN	0x002E00A9	/* the coin's sound: it plays in every mode */

#define SND_REQ_MAX	32

#define BGM_NONE	0xFFFF

/* a sound to start */
typedef struct SND_REQ {
	Sint16	wait;			/* 0: counts up to 0, then the command goes; 0 the slot is free */
	Sint16	retry;			/* 2: times the driver refused it */
	Uint32	cmd;			/* 4 */
} SND_REQ;

/* of the shared work (work.c) */
extern Uint16 voice_off[PL_MAX];

extern SND_REQ snd_req[SND_REQ_MAX] ;	/* the sounds to start */
extern Sint32 bgm_no ;			/* the music in its bank, BGM_NONE for none */

extern void snd_frame( void ) ;
extern void snd_init( void ) ;
extern void snd_ext_load( char *name ) ;
extern void snd_ext_free( void ) ;
extern void snd_ext_stop( void ) ;
extern void snd_talk_load( Sint32 no ) ;
extern void snd_voice_load( Sint32 chr, Sint32 slot ) ;
extern void snd_voice_read( Sint32 chr, Sint32 pl ) ;
extern void snd_voice_send() ;		/* no prototype: the callers pass the character and side, unconverted */
extern void snd_voice_free_all( void ) ;
extern void snd_voice_free( void ) ;
extern Sint32 snd_se( Uint32 no ) ;
extern Sint32 snd_se_ch( Uint32 ch, Uint32 no ) ;
extern Sint32 snd_req_set( Sint32 cmd ) ;
extern Sint32 snd_voice( Uint32 no, Uint32 ch ) ;
extern void snd_send( Uint32 no ) ;
extern Sint32 snd_sys( Uint32 no ) ;
extern Sint32 snd_sys_wait( Uint32 no, Sint16 wait ) ;
extern Sint32 snd_ext( Uint32 no ) ;
extern Sint32 bgm_load( Sint32 no ) ;
extern Sint32 bgm_play( Uint32 no ) ;
extern void bgm_stream( void ) ;
extern void snd_req_exec( void ) ;
extern void bgm_pause( void ) ;	/* nothing calls it */
extern void bgm_continue( void ) ;	/* nothing calls it */
extern void bgm_fade_out( Sint16 val ) ;	/* nothing calls it */
extern void bgm_fade_in( Sint16 val ) ;	/* nothing calls it */
/* snd_stop's mode */
#define SND_STOP_ALL	0
#define SND_STOP_BGM	1
#define SND_STOP_SE		2
extern void snd_stop( Sint32 mode ) ;
extern void snd_chr_voice( Sint32 no, Sint32 chr ) ;
extern void snd_voice_se( Sint32 chr ) ;

#endif
