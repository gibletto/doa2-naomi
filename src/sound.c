/* The sound: the AICA's driver and banks, the queue of sounds that start at the next frames,
   the fighters' voices, and the music, with its stream from the cart. */
#include "types.h"
#include "sega.h"
#include "chr_id.h"
#include "key.h"
#include "task.h"
#include "system.h"
#include "file.h"
#include "sound.h"
#include "gamenow.h"

/* the fighters' voices, by character */
char *voice_file[FIGHTER_MAX] = {
	"c:/doa2/bin/voice_kl.bin",
	"c:/doa2/bin/voice_tn.bin",
	"c:/doa2/bin/voice_lu.bin",
	"c:/doa2/bin/voice_kt.bin",
	"c:/doa2/bin/voice_km.bin",
	"c:/doa2/bin/voice_ks.bin",
	"c:/doa2/bin/voice_fa.bin",
	"c:/doa2/bin/voice_hi.bin",
	"c:/doa2/bin/voice_gy.bin",
	"c:/doa2/bin/voice_ba.bin",
	"c:/doa2/bin/voice_kl.bin",
	"c:/doa2/bin/voice_ra.bin",
	"c:/doa2/bin/voice_le.bin",
	"c:/doa2/bin/voice_ay.bin",
	"c:/doa2/bin/voice_kl.bin",
	"c:/doa2/bin/voice_kl.bin",
	"c:/doa2/bin/voice_kl.bin",
	"c:/doa2/bin/voice_tg.bin",
} ;

/* each character's voice command (snd_chr_voice) */
Uint32 voice_cmd[FIGHTER_MAX] = {
	0x00270100, 0x00140500, 0x001F0400, 0x001F0B00, 0x002A0300, 0x001F0000,
	0x00230700, 0x00200C00, 0x00240600, 0x002B0900, 0x00000000, 0x00090800,
	0x00200200, 0x001E0A00, 0x00040100, 0x00070000, 0x00000000, 0x002C0D00,
} ;

/* the scenes' talk, by number (snd_talk_load) */
char *talk_file[38] = {
	"c:/doa2/bin/ay_c1.bin",
	"c:/doa2/bin/ay_c2.bin",
	"c:/doa2/bin/ay_c3.bin",
	"c:/doa2/bin/ay_end.bin",
	"c:/doa2/bin/ba_c1.bin",
	"c:/doa2/bin/ba_c2.bin",
	"c:/doa2/bin/ba_end.bin",
	"c:/doa2/bin/ba_end2.bin",
	"c:/doa2/bin/fa_c1.bin",
	"c:/doa2/bin/fa_end.bin",
	"c:/doa2/bin/gy_c1.bin",
	"c:/doa2/bin/gy_end.bin",
	"c:/doa2/bin/hi_c1.bin",
	"c:/doa2/bin/hi_c2.bin",
	"c:/doa2/bin/hi_c3.bin",
	"c:/doa2/bin/hi_c4.bin",
	"c:/doa2/bin/hi_c5.bin",
	"c:/doa2/bin/hi_end.bin",
	"c:/doa2/bin/kl_c1.bin",
	"c:/doa2/bin/kl_c2.bin",
	"c:/doa2/bin/kl_end.bin",
	"c:/doa2/bin/km_c1.bin",
	"c:/doa2/bin/km_c2.bin",
	"c:/doa2/bin/km_end.bin",
	"c:/doa2/bin/ks_c1.bin",
	"c:/doa2/bin/ks_c2.bin",
	"c:/doa2/bin/ks_c3.bin",
	"c:/doa2/bin/ks_c4.bin",
	"c:/doa2/bin/ks_end.bin",
	"c:/doa2/bin/kt_c1.bin",
	"c:/doa2/bin/kt_end.bin",
	"c:/doa2/bin/le_c2.bin",
	"c:/doa2/bin/lu_end.bin",
	"c:/doa2/bin/tg_c123.bin",
	"c:/doa2/bin/tn_c1.bin",
	"c:/doa2/bin/ay_vskt.bin",
	"c:/doa2/bin/km_vsks.bin",
	"c:/doa2/bin/km_vskt.bin",
} ;

/* the low byte of the driver's commands that start a sound: which of its banks it is in */
#define REQ_SE			0xA9
#define REQ_VOICE		0xAA		/* the fighters' voices: the first player's, */
#define REQ_VOICE2		0xAB		/* and snd_send's with the second player's button 2 down */
#define REQ_SYS			0x20A9		/* the system voice */

/* puts a command in the first free place of the queue; i is SND_REQ_MAX if there is none */
#define SND_REQ_ADD( no, time ) \
	for( i = 0 ; i < SND_REQ_MAX ; i ++ ) { \
		if( snd_req[i].wait == 0 ) { \
			snd_req[i].retry = 0 ; \
			snd_req[i].cmd = no ; \
			snd_req[i].wait = time ; \
			break ; \
		} \
	}

/* bytes of Zack's voice bank set to 2 when it is loaded */
Uint8 *voice_patch[7] = {
	( Uint8 * )0xADE011DB,
	( Uint8 * )0xADE0121B,
	( Uint8 * )0xADE0125B,
	( Uint8 * )0xADE0129B,
	( Uint8 * )0xADE012DB,
	( Uint8 * )0xADE0131B,
	( Uint8 * )0xADE0135B,
} ;

/* the music, by number */
char *bgm_file[37] = {
	"c:/doa2/bin/fa_sng.bin",
	"c:/doa2/bin/ks_sng.bin",
	"c:/doa2/bin/gy_sng.bin",
	"c:/doa2/bin/fa_sng.bin",
	"c:/doa2/bin/za_sng.bin",
	"c:/doa2/bin/tg_sng.bin",
	"c:/doa2/bin/le_sng.bin",
	"c:/doa2/bin/lu_sng.bin",
	"c:/doa2/bin/tn_sng.bin",
	"c:/doa2/bin/ba_sng.bin",
	"c:/doa2/bin/km_sng.bin",
	"c:/doa2/bin/ay_sng.bin",
	"c:/doa2/bin/kt_sng.bin",
	"c:/doa2/bin/hi_sng.bin",
	"c:/doa2/bin/jamma.bin",
	"c:/doa2/bin/sel_sng.bin",
	"c:/doa2/bin/end_sng.bin",
	"c:/doa2/bin/opn_sng.bin",
	"c:/doa2/bin/ne_sng.bin",
	"c:/doa2/bin/aou_sng.bin",
	"c:/doa2/bin/kl_clr.bin",
	"c:/doa2/bin/kl_clr.bin",
	"c:/doa2/bin/kl_clr.bin",
	"c:/doa2/bin/kl_clr.bin",
	"c:/doa2/bin/kl_clr.bin",
	"c:/doa2/bin/le_clr.bin",
	"c:/doa2/bin/lu_clr.bin",
	"c:/doa2/bin/kl_clr.bin",
	"c:/doa2/bin/kl_clr.bin",
	"c:/doa2/bin/kl_clr.bin",
	"c:/doa2/bin/kl_clr.bin",
	"c:/doa2/bin/kl_clr.bin",
	"c:/doa2/bin/kl_clr.bin",
	"c:/doa2/bin/bgm_01.bin",
	"c:/doa2/bin/hi_uta.bin",
	"c:/doa2/bin/tg_mai.bin",
	"c:/doa2/bin/ba_ms.bin",
} ;

/* the command that starts each */
Uint32 bgm_cmd[37] = {
	0x00A8, 0x10A8, 0x21A8, 0x19A8, 0x04A8, 0x23A8, 0x06A8, 0x03A8, 0x05A8, 0x00A8,
	0x07A8, 0x1CA8, 0x0EA8, 0x0BA8, 0x32A8, 0x08A8, 0x0AA8, 0x0DA8, 0x09A8, 0x33A8,
	0x0CA8, 0x0CA8, 0x0CA8, 0x0CA8, 0x0CA8, 0x16A8, 0x12A8, 0x0CA8, 0x0CA8, 0x0CA8,
	0x0CA8, 0x0CA8, 0x0CA8, 0x0FA8, 0x13A8, 0x11A8, 0x17A8,
} ;

/* and the value its bank's command 0xa4 gets */
Uint32 bgm_loop[37] = {
	0x2000, 0x0B00, 0x0C00, 0x0800, 0x0500, 0x0D00, 0x0900, 0x0400, 0x0600, 0x0300,
	0x0F00, 0x0A00, 0x0700, 0x0E00, 0x0000, 0x1000, 0x0200, 0x0100, 0x1100, 0x0100,
	0x1500, 0x2300, 0x2400, 0x1200, 0x2500, 0x1400, 0x1300, 0x2600, 0x2700, 0x2800,
	0x2900, 0x2A00, 0x2B00, 0x1600, 0x1900, 0x1800, 0x0000,
} ;

/* the sound each character's voice bank starts with (snd_voice_se); 0 none */
Uint16 voice_se[FIGHTER_MAX] = {
	0x1121, 0x1505, 0x140B, 0x1B1E, 0x1319, 0x100E, 0x171D, 0x1C10,
	0x1616, 0x1919, 0x0000, 0x0000, 0x121B, 0x1A15, 0x0000, 0x0000,
	0x0000, 0x1D19,
} ;

SND_REQ snd_req[SND_REQ_MAX] ;		/* the sounds to start */
Sint32 bgm_no ;					/* the music in its bank, BGM_NONE for none */
Sint32 unk_0C21A150 ;			/* not used */
Sint32 snd_error ;				/* the last bank's nlsndPackLoad: 0, or its error */
Sint32 unk_0C21A158 ;			/* cleared, never read */
Sint32 bgm_stream_no ;			/* the music streamed: > 0 being read, < 0 read. Nothing starts one */
Uint32 bgm_pos ;				/* bytes of it read */
Sint32 bgm_stream_file ;		/* its file in file_tbl */
Sint32 voice_num ;				/* voice banks sent */
Sint32 unk_0C21A16C ;			/* cleared, never read */
char *bgm_name ;				/* the music's file */
Uint32 snd_cmd ;				/* the last command snd_send sent */

/****************************************************************/
/*			Each frame											*/
/****************************************************************/
void snd_frame( void )
{
	if( bgm_stream_no ) bgm_stream() ;
	snd_req_exec() ;
}

/****************************************************************/
/*			The driver and the first banks						*/
/****************************************************************/
void snd_init( void )
{
	Uint32 i ;
	SND_REQ *req ;

	file_load( SND_BUF, "c:/doa2/bin/aicadrv.bin" ) ;
	nlsndInit( ( Uint32 )SND_BUF, 0x200 ) ;
	file_load( SND_BUF, "c:/doa2/bin/fight_se.bin" ) ;
	snd_error = nlsndPackLoad( SND_PACK, BANK_SE ) ;
	nlsndSystemControl( BANK_SE, SND_SE_VOLUME_BIAS, backup[0].se_vol ) ;
	file_load( SND_BUF, "c:/doa2/bin/sy_voice.bin" ) ;
	snd_error = nlsndPackLoad( SND_PACK, BANK_SYS ) ;
	nlsndSystemControl( BANK_SYS, SND_SE_VOLUME_BIAS, backup[0].sys_vol ) ;
	unk_0C21A158 = 0 ;
	bgm_stream_no = 0 ;
	unk_0C21A16C = 0 ;
	for( i = 0, req = snd_req ; i < SND_REQ_MAX ; i ++, req ++ ) {
		req->wait = 0 ;
		req->retry = 0 ;
		req->cmd = 0 ;
	}
	bgm_no = BGM_NONE ;
	bgm_name = NULL ;
	voice_num = 0 ;
}

/****************************************************************/
/*			A scene's own effects								*/
/****************************************************************/
void snd_ext_load( char *name )
{
	file_load( SND_BUF, name ) ;
	snd_error = nlsndPackLoad( SND_PACK, BANK_EXT ) ;
	nlsndSystemControl( BANK_EXT, SND_SE_VOLUME_BIAS, backup[0].se_vol ) ;
}

void snd_ext_free( void )
{
	nlsndPackFree( BANK_EXT ) ;
}

void snd_ext_stop( void )
{
	nlsndSystemControl( BANK_EXT, SND_PORT_SOUND_OFF, 0 ) ;
}

/****************************************************************/
/*			The voice banks										*/
/****************************************************************/
void snd_talk_load( Sint32 no )
{
	file_load( SND_BUF, talk_file[no] ) ;
	snd_error = nlsndPackLoad( SND_PACK, voice_num + BANK_VOICE ) ;
	nlsndSystemControl( voice_num + BANK_VOICE, SND_SE_VOLUME_BIAS, backup[0].voice_vol ) ;
	voice_num ++ ;
}

void snd_voice_load( Sint32 chr, Sint32 slot )
{
	Uint8 *adr ;
	Uint8 **p ;

	file_load( SND_BUF, voice_file[chr] ) ;
	if( chr == ZACK ) {
		for( p = voice_patch ; p < voice_patch + 7 ; ) {
			adr = *p ++ ;
			*adr = 2 ;
		}
	}
	snd_error = nlsndPackLoad( SND_PACK, voice_num + BANK_VOICE ) ;
	nlsndSystemControl( voice_num + BANK_VOICE, SND_SE_VOLUME_BIAS, backup[0].voice_vol ) ;
	voice_num ++ ;
}

/* a character's voice bank read, to be sent by snd_voice_send */
void snd_voice_read( Sint32 chr, Sint32 pl )
{
	file_load_start( SND_BUF, voice_file[chr] ) ;
}

void snd_voice_send( void )
{
	nlsndPackLoad_Open( SND_PACK, voice_num + BANK_VOICE, 0xC00 ) ;
	while( nlsndPackLoadStatus() == 1 ) task_sleep( 1 ) ;
	nlsndSystemControl( voice_num + BANK_VOICE, SND_SE_VOLUME_BIAS, backup[0].voice_vol ) ;
	voice_num ++ ;
}

void snd_voice_free_all( void )
{
	while( nlsndPackLoadStatus() == 1 ) task_sleep( 1 ) ;
	nlsndPackFree( BANK_VOICE + 3 ) ;
	nlsndPackFree( BANK_VOICE + 2 ) ;
	nlsndPackFree( BANK_VOICE + 1 ) ;
	nlsndPackFree( BANK_VOICE ) ;
	voice_num = 0 ;
}

void snd_voice_free( void )
{
	nlsndPackFree( -- voice_num + BANK_VOICE ) ;
}

/****************************************************************/
/*			A sound by number									*/
/****************************************************************/
Sint32 snd_se( Uint32 no )
{
	Uint32 i ;
	Uint32 cmd ;

	if( no > SND_VOICE - 1 ) return snd_voice( no, 0 ) ;
	no = no << 16 | REQ_SE ;
	for( i = 0 ; i < SND_REQ_MAX ; i ++ ) {
		if( snd_req[i].wait == 0 ) {
			snd_req[i].retry = 0 ;
			snd_req[i].cmd = no ;
			snd_req[i].wait = -1 ;
			if( no == SND_COIN ) snd_req[i].wait = -3 ;
			break ;
		}
	}
	return i == SND_REQ_MAX ? -1 : 0 ;
}

/* the same; a voice is the given side's */
Sint32 snd_se_ch( Uint32 ch, Uint32 no )
{
	Uint32 i ;

	if( no > SND_VOICE - 1 ) return snd_voice( no, ch ) ;
	no = no << 16 | REQ_SE ;
	SND_REQ_ADD( no, -1 )
	if( i == SND_REQ_MAX ) return -1 ;
	return 0 ;
}

/* a command to the queue */
Sint32 snd_req_set( Sint32 cmd )
{
	Uint32 i ;

	SND_REQ_ADD( cmd, -1 )
	if( i == SND_REQ_MAX ) return -1 ;
	return 0 ;
}

/* a voice, or by its number one of the system's or a scene's own */
Sint32 snd_voice( Uint32 no, Uint32 ch )
{
	Uint32 i ;
	Uint32 mid ;

	if( no >= SND_SYS ) {
		if( no >= SND_EXT ) return snd_ext( no ) ;
		return snd_sys( no ) ;
	}
	mid = no & 0xF00 ;
	no = ( no & 0xFF ) << 16 | ch | mid | REQ_VOICE ;
	SND_REQ_ADD( no, -1 )
	if( i == SND_REQ_MAX ) return -1 ;
	return 0 ;
}

/* a command sent at once */
void snd_send( Uint32 no )
{
	Uint32 mid ;

	if( no >= SND_SYS ) {
		if( no >= SND_EXT ) {
			no = ( ( no & 0xFF ) << 16 ) + ( no & 0xFF00 ) + REQ_SE ;
			snd_cmd = no ;
			nlsndSeqRequest( no ) ;
			return ;
		}
		mid = no & 0xF00 ;
		no = ( ( no & 0xFF ) << 16 ) + mid + ( REQ_SE | 0x100 ) ;
		snd_cmd = no ;
		nlsndSeqRequest( no ) ;
		return ;
	}
	mid = no & 0xF00 ;
	if( key[1].on & KEY_B2 ) no = ( ( no & 0xFF ) << 16 ) | mid | REQ_VOICE2 ;
	else no = ( ( no & 0xFF ) << 16 ) | mid | REQ_VOICE ;
	snd_cmd = no ;
	nlsndSeqRequest( no ) ;
}

/* the system voice, and the same in wait frames */
Sint32 snd_sys( Uint32 no )
{
	Uint32 i ;

	no = ( ( no & 0xFF ) << 16 ) + ( no & 0xF00 ) + REQ_SYS ;
	SND_REQ_ADD( no, -1 )
	if( i == SND_REQ_MAX ) return -1 ;
	return 0 ;
}

Sint32 snd_sys_wait( Uint32 no, Sint16 wait )
{
	Uint32 i ;

	wait = -1 - wait ;
	no = ( ( no & 0xFF ) << 16 ) + ( no & 0xF00 ) + REQ_SYS ;
	SND_REQ_ADD( no, wait )
	if( i == SND_REQ_MAX ) return -1 ;
	return 0 ;
}

/* a sound of a scene's or a stage's own */
Sint32 snd_ext( Uint32 no )
{
	Uint32 i ;

	no = ( ( no & 0xFF ) << 16 ) + ( no & 0xFF00 ) + REQ_SE ;
	SND_REQ_ADD( no, -1 )
	if( i == SND_REQ_MAX ) return -1 ;
	return 0 ;
}

/****************************************************************/
/*			The music											*/
/****************************************************************/
/* the music brought into its bank, and, by bgm_play, started */
Sint32 bgm_load( Sint32 no )
{
	file_load( SND_BUF, bgm_file[no] ) ;
	if( bgm_no != BGM_NONE ) nlsndPackFree( BANK_BGM ) ;
	bgm_name = bgm_file[no] ;
	snd_error = nlsndPackLoad( SND_PACK, BANK_BGM ) ;
	nlsndFxControl( 0, 0xA4, bgm_loop[no] ) ;
	nlsndSystemControl( BANK_BGM, SND_SONG_VOLUME_BIAS, backup[0].bgm_vol ) ;
	bgm_no = no ;
	return 0 ;
}

Sint32 bgm_play( Uint32 no )
{
	if( no != bgm_no ) {
		file_load( SND_BUF, bgm_file[no] ) ;
		if( bgm_no != BGM_NONE ) nlsndPackFree( BANK_BGM ) ;
		bgm_name = bgm_file[no] ;
		snd_error = nlsndPackLoad( SND_PACK, BANK_BGM ) ;
		nlsndFxControl( 0, 0xA4, bgm_loop[no] ) ;
		nlsndSystemControl( BANK_BGM, SND_SONG_VOLUME_BIAS, backup[0].bgm_vol ) ;
		if( snd_req_set( bgm_cmd[no] ) ) return -1 ;
		bgm_no = no ;
	}
	else snd_req_set( bgm_cmd[no] ) ;
	return 0 ;
}

#define BGM_READ_SIZE	0x4000		/* what bgm_stream reads a frame */

/* the music read from the cart a piece a frame, then sent. Tecmo's slip, which nothing shows as no music is
   streamed: the test for the last piece is the wrong way round */
void bgm_stream( void )
{
	if( bgm_stream_no < 0 ) {
		if( bgm_no != -bgm_stream_no ) {
			nlsndPackLoad_Open( SND_PACK, BANK_BGM, 0x800 ) ;
			bgm_no = -bgm_stream_no ;
		}
		else if( nlsndPackLoadStatus() == 0 ) {
			bgm_stream_no = -bgm_stream_no ;
			nlsndFxControl( 0, 0xA4, bgm_loop[bgm_stream_no] ) ;
			snd_req_set( bgm_cmd[bgm_stream_no] ) ;
			bgm_stream_no = 0 ;
		}
	}
	else if( bgm_pos + BGM_READ_SIZE >= file_tbl[bgm_stream_file].size ) {
		nlaROMTypeSet( 1, 0 ) ;
		nlaReadROMDMA( file_tbl[bgm_stream_file].ofs + bgm_pos, SND_BUF + bgm_pos, BGM_READ_SIZE, 1 ) ;
		bgm_pos += BGM_READ_SIZE ;
	}
	else {
		nlaROMTypeSet( 1, 0 ) ;
		nlaReadROMDMA( file_tbl[bgm_stream_file].ofs + bgm_pos, SND_BUF + bgm_pos,
			file_tbl[bgm_stream_file].size - bgm_pos, 1 ) ;
		if( bgm_no != BGM_NONE ) nlsndPackFree( BANK_BGM ) ;
		bgm_stream_no = -bgm_stream_no ;
	}
}

/****************************************************************/
/*			The queue: each sound starts when its wait ends		*/
/****************************************************************/
void snd_req_exec( void )
{
	Uint32 i ;

	for( i = 0 ; i < SND_REQ_MAX ; i ++ ) {
		if( snd_req[i].wait ) {
			snd_req[i].wait ++ ;
			if( snd_req[i].wait == 0 ) {
				if( game_state != GS_ATTRACT || snd_req[i].cmd == SND_COIN || sys_info->adv_sound == 1 ) {
					if( nlsndSeqRequest( snd_req[i].cmd ) ) {
						snd_req[i].wait -- ;
						snd_req[i].retry ++ ;
					}
				}
			}
		}
	}
}

/****************************************************************/
/*			The music's bank: its other commands (nothing calls them)		*/
/****************************************************************/
void bgm_pause( void )
{
	nlsndSystemControl( BANK_BGM, SND_SONG_PAUSE, 0 ) ;
}

void bgm_continue( void )
{
	nlsndSystemControl( BANK_BGM, SND_SONG_CONTINUE, 0 ) ;
}

void bgm_fade_out( Sint16 val )
{
	nlsndSystemControl( BANK_BGM, SND_FADE_OUT, val ) ;
}

void bgm_fade_in( Sint16 val )
{
	nlsndSystemControl( BANK_BGM, SND_FADE_IN, val ) ;
}

/****************************************************************/
/*			Stop: everything, the music or the effects			*/
/****************************************************************/
void snd_stop( Sint32 mode )
{
	Uint32 cmd ;
	Sint32 i ;

	cmd = SND_NULL ;
	switch( mode ) {
	case SND_STOP_ALL :
		cmd = SND_ALL_SOUND_OFF ;
		bgm_no = BGM_NONE ;
		for( i = 0 ; i < sizeof( snd_req ) / sizeof( snd_req[0] ) ; i ++ ) {
			if( snd_req[i].cmd != SND_COIN ) snd_req[i].wait = 0 ;
		}
		break ;
	case SND_STOP_BGM :
		cmd = SND_ALL_SONG_OFF ;
		bgm_no = BGM_NONE ;
		break ;
	case SND_STOP_SE :
		cmd = SND_ALL_SE_OFF ;
		for( i = 0 ; i < sizeof( snd_req ) / sizeof( snd_req[0] ) ; i ++ ) {
			if( snd_req[i].cmd != SND_COIN ) snd_req[i].wait = 0 ;
		}
		break ;
	}
	nlsndSystemControl( 0, cmd, 0 ) ;
	if( bgm_no == BGM_NONE ) nlsndPackFree( BANK_BGM ) ;
}

/****************************************************************/
/*			A character's voice									*/
/****************************************************************/
void snd_chr_voice( Sint32 no, Sint32 chr )
{
	Uint32 cmd ;

	cmd = voice_cmd[chr] + no + REQ_VOICE ;
	nlsndSeqRequest( cmd ) ;
}

/* the character's voice bank, and the sound it starts with */
void snd_voice_se( Sint32 chr )
{
	if( voice_se[chr] ) {
		file_load( SND_BUF, voice_file[chr] ) ;
		snd_error = nlsndPackLoad( SND_PACK, voice_num + BANK_VOICE ) ;
		nlsndSystemControl( voice_num + BANK_VOICE, SND_SE_VOLUME_BIAS, backup[0].voice_vol ) ;
		voice_num ++ ;
		snd_se( voice_se[chr] ) ;
	}
}
