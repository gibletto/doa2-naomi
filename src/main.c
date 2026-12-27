/* The system: main() and its frame loop, the start-up's messages and I/O check, the vertical
   blank, the controls read from the JAMMA I/O boards, and the backup's load. */
#include "types.h"
#include "nlspr.h"
#include "player.h"
#include "sega.h"
#include "nlajamma.h"
#include "matrix.h"
#include "task.h"
#include "key.h"
#include "system.h"
#include "sound.h"
#include "file.h"
#include "game.h"
#include "devmenu.h"
#include "stg.h"

/* SHC's built-ins, as its machine.h and string.h name them */
#define set_imask( mask )	_builtin_set_imask( mask )
#define strcmp( s1, s2 )	_builtin_strcmp( s1, s2 )

static void boot_task( void ) ;
static void boot_disp_task( void ) ;
static void io_check_task( void ) ;
static Sint32 vblank_func( void ) ;
static void draw_skip_swap( void ) ;
static void ccr_set( Uint32 *reg, Uint32 mask, Uint32 bits ) ;
static void vblank_func2( void ) ;
static void backup_load( void ) ;
void led_set( Uint32 cnt ) ;
Sint32 str_head_cmp( char *s, char *head ) ;
void boot_mes_set( char *mes ) ;
#pragma inline( boot_mes_set, led_set, str_head_cmp )

/* the start-up's tasks, before the game's */
#define TASK_BOOT		14
#define TASK_BOOT_DISP	15

/* the SH4's cache control register */
#define CCR		( ( Uint32 * )0xFF00001C )
#define CCR_KEEP	0x89AF			/* its bits kept, */
#define CCR_ICI		0x800			/* and the one that empties the instruction cache */

#define PROGRAM_ADR		0x0C020000		/* where the program is loaded */
#define DEV_BOARD_ADR	0x0D000000		/* and where a development board has Tecmo's name */

#define CPU_FRAME		16000			/* a frame in nlSysMetrics's microseconds */

/* the I/O check: the errors that are too many in its time */
#define IO_CHECK_TIME	( 30 * 60 )
#define IO_ERROR_MAX	360

/* the NAOMI board's own switches (nlaInput6149[5]): 0 when pressed */
#define BOARD_SW_TEST		0x10
#define BOARD_SW_SERVICE	0x20

/* backup_stat (nlaInitUserBackup) */
#define BACKUP_NG		-1
#define BACKUP_NEW		3				/* nothing of this size was kept there */

#define BOOT_LINE_MAX	10
#define BOOT_WAIT		3				/* the frames a letter of a message takes */
#define BG_LV_MAX		128				/* back_color_cycle's brightest */

/* the start-up's messages (boot_mes) */
enum {
	BOOT_MES_NAOMI,
	BOOT_MES_IO_BOARD,					/* and on: by how many there are, none to two */
	BOOT_MES_TEST = 4,
	BOOT_MES_LOAD,
	BOOT_MES_ERROR
} ;

/* a routine's first two instructions swapped with two others */
#define CODE_SWAP( func, code ) {					\
	Uint16 *p = ( Uint16 * )( func ) ;				\
	Uint16 *q = ( code ) ;							\
	Uint16 t ;										\
	Sint32 n ;										\
	for( n = 2 ; n ; n -- ) {						\
		t = *p ;									\
		*p ++ = *q ;								\
		*q ++ = t ;									\
	}												\
}


/****************************************************************/
/*			Work												*/
/****************************************************************/
KEY key[KEY_MAX + 1] ;
KEY sys_key ;
Sint16 analog[8] ;
CREDIT credit ;
Sint32 cpu_wait ;
SYS_INFO *sys_info ;
Uint32 frame_cnt ;
Uint32 sec_vsync ;
Uint32 play_sec ;
Sint32 key_num ;			/* players read */
Sint32 coin_num ;
Sint32 analog_num ;
Sint32 key_board ;			/* the I/O board read */
Sint32 key_bytes ;
Sint32 jvs_ofs ;
Sint32 frame_over ;
Sint32 unk_0C217E88 ;
Uint32 backup_size ;
Sint32 backup_stat ;
Sint32 rand_seed ;
volatile Uint32 vsync_cnt ;
volatile Sint32 vsync_cnt2 ;
volatile Sint32 vsync_fog ;
Uint8 pad_recv[0x820] ;
Uint8 pad_send[0x820] ;
Uint8 pad_work[0x1020] ;
char *boot_line_buf[BOOT_LINE_MAX] ;	/* the start-up's message lines */
char *boot_msg ;			/* the message being typed out */
char **boot_line ;			/* the next line */
Sint32 boot_pos ;			/* its letters shown; -1 when all are */
Sint32 boot_wait ;			/* frames to the next letter */
Sint32 io_check_end ;
Sint32 io_error ;
char boot_buf[128] ;
Uint8 bg_lv0, bg_lv1, bg_lv2 ;		/* the background's three colours' levels */
Uint32 bg_unit0, bg_unit1, bg_unit2 ;	/* each colour's channel: 0x10000 red, 0x100 green, 1 blue */
Uint8 bg_up0, bg_up1, bg_up2 ;		/* each level rising */
RTC_TIME rtc ;
Uint8 unk_0C219FE4[0x14] ;	/* never used */
Sint32 io_err_frame ;
Sint32 io_err_ack_old ;
Sint32 io_err_report_old ;
Sint32 io_err_ack ;
Sint32 io_err_report ;
Uint8 unk_0C21A00C[0x40] ;	/* never used */

/****************************************************************/
/*			Data												*/
/****************************************************************/
const Sint32 pad_info[2] = { 0, 6 } ;

/* set by the stages while they write the palette, or the fog's table; nothing reads them */
Sint32 palette_busy = 0 ;
Sint32 fog_busy = 0 ;

/* "rts ; nop", swapped into the start of nlPrintf and of the library's drawing routines to stop
   them, and swapped back out to start them again */
Uint16 rts_print[2] = { OP_RTS, OP_NOP } ;
Uint16 rts_draw0[2] = { OP_RTS, OP_NOP } ;
Uint16 rts_draw1[2] = { OP_RTS, OP_NOP } ;
Uint16 rts_draw2[2] = { OP_RTS, OP_NOP } ;
Uint16 rts_draw3[2] = { OP_RTS, OP_NOP } ;
Uint16 rts_draw4[2] = { OP_RTS, OP_NOP } ;
Uint16 rts_draw5[2] = { OP_RTS, OP_NOP } ;
Uint16 rts_draw6[2] = { OP_RTS, OP_NOP } ;
Uint16 rts_draw7[2] = { OP_RTS, OP_NOP } ;
Uint16 rts_draw8[2] = { OP_RTS, OP_NOP } ;
Uint16 rts_draw9[2] = { OP_RTS, OP_NOP } ;
Sint32 unk_flag = 1 ;			/* never read */
Sint32 backup_error = 0 ;
void *pad_buf[2] = { pad_recv, pad_send } ;
char *boot_mes[] = {
	"OK NOW LOADED NAOMI SYSTEM\n",
	"THIS CABINET HAS NO NEW-JAMMA I/O BOARD\n",
	"THIS CABINET HAS ONE NEW-JAMMA I/O BOARD\n",
	"THIS CABINET HAS TWO NEW-JAMMA I/O BOARD\n",
	"TESTING I/O. WAIT SEVERAL MINUTES..........\n",
	"OK NOW LOADING DEAD OR ALIVE 2 SYSTEM\nENJOY!!\n",
	"TOO MANY ERROR TO PLAY DEAD OR ALIVE 2\nCHECK THIS CABINET I/O SYSTEM!\nPLEASE PRESS SW1 ON NAOMI BOARD\nTHEN REBOOT TEST MODE\n",
} ;
/* the cabinet's lamp, by the frame count's bits 2 to 8 */
Uint8 led_tbl[128] = {
	0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01,
	0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01,
	0x18, 0x18, 0x24, 0x24, 0x42, 0x42, 0x80, 0x80, 0x18, 0x24, 0x42, 0x80, 0x18, 0x24, 0x42, 0x80,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01,
	0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01,
	0x18, 0x18, 0x24, 0x24, 0x42, 0x42, 0x80, 0x80, 0x18, 0x18, 0x24, 0x24, 0x42, 0x42, 0x80, 0x80,
	0x18, 0x24, 0x42, 0x80, 0x18, 0x24, 0x42, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
} ;

/****************************************************************/
/*			The start-up: the messages, the I/O check, then the	*/
/*			game													*/
/****************************************************************/
static void boot_task( void )
{
	Sint32 i ;

	task_create( boot_disp_task, TASK_BOOT_DISP ) ;
	task_create( io_check_task, TASK_IO_CHECK ) ;
	task_sleep( 1 ) ;

	boot_mes_set( boot_mes[BOOT_MES_NAOMI] ) ;
	while( boot_pos != -1 ) task_sleep( 1 ) ;
	*boot_line ++ = boot_mes[BOOT_MES_NAOMI] ;
	boot_msg = NULL ;
	task_sleep( 10 ) ;

	boot_mes_set( ( boot_mes + BOOT_MES_IO_BOARD )[nlaJAMMANodes] ) ;
	while( boot_pos != -1 ) task_sleep( 1 ) ;
	*boot_line ++ = ( boot_mes + BOOT_MES_IO_BOARD )[nlaJAMMANodes] ;
	boot_msg = NULL ;
	task_sleep( 10 ) ;

	boot_mes_set( boot_mes[BOOT_MES_TEST] ) ;
	while( io_check_end == 0 || boot_msg != NULL ) {
		task_sleep( 1 ) ;
		if( boot_pos == -1 ) {
			*boot_line ++ = boot_mes[BOOT_MES_TEST] ;
			boot_msg = NULL ;
			boot_pos = 0 ;
		}
	}
	if( io_error ) {
		boot_mes_set( boot_mes[BOOT_MES_ERROR] ) ;
		for( ;; ) {
			task_sleep( 1 ) ;
			if( boot_pos == -1 ) {
				*boot_line ++ = boot_mes[BOOT_MES_ERROR] ;
				boot_msg = NULL ;
				boot_pos = 0 ;
			}
		}
	}
	boot_mes_set( boot_mes[BOOT_MES_LOAD] ) ;
	while( boot_pos != -1 ) task_sleep( 1 ) ;
	*boot_line ++ = boot_mes[BOOT_MES_LOAD] ;
	boot_msg = NULL ;

	for( i = 300 ; i -- ; ) {
		task_sleep( 1 ) ;
		if( key[PL_MAX].trg & KEY_BUTTON ) break ;
	}
	task_kill( TASK_BOOT_DISP ) ;
	task_create( game_task, TASK_GAME ) ;
	task_exit() ;
}

/****************************************************************/
/*			Type a message out									*/
/****************************************************************/
void boot_mes_set( char *mes )
{
	boot_msg = mes ;
	boot_wait = BOOT_WAIT ;
	boot_pos = 0 ;
}

/****************************************************************/
/*			The background's colours rise and fall, each through	*/
/*			red, green and blue									*/
/****************************************************************/
void back_color_cycle( void )
{
	if( bg_lv0 == 0 ) {
		bg_unit0 = ( bg_unit0 << 8 ) & 0xFFFFFF ;
		if( bg_unit0 == 0 ) bg_unit0 = 1 ;
		bg_up0 = 1 ;
	}
	if( bg_lv1 == 0 ) {
		bg_unit1 = ( bg_unit1 << 8 ) & 0xFFFFFF ;
		if( bg_unit1 == 0 ) bg_unit1 = 1 ;
		bg_up1 = 1 ;
	}
	if( bg_lv2 == 0 ) {
		bg_unit2 = ( bg_unit2 << 8 ) & 0xFFFFFF ;
		if( bg_unit2 == 0 ) bg_unit2 = 1 ;
		bg_up2 = 1 ;
	}
	if( bg_up0 == 0 ) bg_lv0 -- ;
	else {
		bg_lv0 ++ ;
		if( bg_lv0 >= BG_LV_MAX ) bg_up0 = 0 ;
	}
	if( bg_up1 == 0 ) bg_lv1 -- ;
	else {
		bg_lv1 ++ ;
		if( bg_lv1 >= BG_LV_MAX ) bg_up1 = 0 ;
	}
	if( bg_up2 == 0 ) bg_lv2 -- ;
	else {
		bg_lv2 ++ ;
		if( bg_lv2 >= BG_LV_MAX ) bg_up2 = 0 ;
	}
	nlSetBackColor( bg_lv0 * bg_unit0, bg_lv1 * bg_unit1, bg_lv2 * bg_unit2 ) ;
}

/****************************************************************/
/*			The start-up's screen: the lines so far, the message	*/
/*			being typed and a blinking cursor					*/
/****************************************************************/
static void boot_disp_task( void )
{
	Uint32 blink ;
	char **p ;
	Sint32 i ;

	blink = 0 ;
	bg_lv0 = 0 ;
	bg_unit0 = 0x10000 ;
	bg_up0 = 0 ;
	bg_lv1 = 0x55 ;
	bg_unit1 = 0x100 ;
	bg_up1 = 0 ;
	bg_lv2 = 0xAA ;
	bg_unit2 = 1 ;
	bg_up2 = 0 ;
	for( i = 0 ; i < BOOT_LINE_MAX ; i ++ ) boot_line_buf[i] = NULL ;
	boot_line = &boot_line_buf[0] ;
	for( ;; ) {
		nlLocate( 4, 10 ) ;
		nlPrnIndentOn() ;
		for( i = 0 ; boot_line_buf[i] ; i ++ ) nlPrintf( "%s", boot_line_buf[i] ) ;
		if( boot_msg ) {
			for( i = 0 ; i < boot_pos ; i ++ ) {
				boot_buf[i] = boot_msg[i] ;
				if( !boot_buf[i] ) {
					boot_pos = -1 ;
					break ;
				}
			}
			boot_buf[i] = 0 ;
			boot_wait -- ;
			if( boot_wait == 0 && boot_pos >= 0 ) {
				boot_pos ++ ;
				boot_wait = BOOT_WAIT ;
			}
			nlPrintf( "%s", boot_buf ) ;
		}
		if( blink & 2 ) nlPrintf( "_" ) ;
		blink = ( blink + 1 ) & 3 ;
		back_color_cycle() ;
		task_sleep( 1 ) ;
	}
}

/****************************************************************/
/*			Count the I/O's errors for thirty seconds			*/
/****************************************************************/
static void io_check_task( void )
{
	Sint32 time ;
	Sint32 report, ack ;
	Sint32 report_err, ack_err ;

	io_check_end = 0 ;
	io_error = 0 ;
	if( nlaJAMMANodes ) {
		ack_err = 0 ;
		report_err = 0 ;
		report = nlaJAMMAErrorReport ;
		ack = nlaJAMMAErrorAcknowledge ;
		for( time = IO_CHECK_TIME ; time > 0 ; time = time - 1 ) {
			task_sleep( 1 ) ;
			if( report != nlaJAMMAErrorReport ) report_err ++ ;
			if( ack != nlaJAMMAErrorAcknowledge ) ack_err ++ ;
			report = nlaJAMMAErrorReport ;
			ack = nlaJAMMAErrorAcknowledge ;
			nlLocate( 4, 58 ) ;
			nlPrintf( "%d", time / 60 ) ;
		}
		if( ack_err > IO_ERROR_MAX || report_err > IO_ERROR_MAX ) io_error = 1 ;
	}
	else io_error = 1 ;
	io_check_end = 1 ;
	task_exit() ;
}

/****************************************************************/
/*			main												*/
/****************************************************************/
void main( void )
{
	Sint32 t ;
	Uint8 *id ;
	BACKUP *bk ;

	set_imask( 14 ) ;
	syHwInit_NAOMI() ;
	nlaGetBootFlag() ;
	sys_info = nlaGetSystemFlag() ;
	if( sys_info->display ) t = 0 ;
	else t = 9 ;
	nlInitLibrary( t, 0x80, 1 ) ;		/* 0x80: interlaced */
	nlSysMetricsInit() ;
	set_imask( 14 ) ;
	syHwInit2() ;
	nlInitInterrupt() ;
	pdInitPeripheralEx( 0, pad_info, pad_buf, pad_work, 2 ) ;
	nlaInitSystem() ;
	nlaJAMMAInit() ;
	nlaJAMMACreditInit() ;
	if( nlaJAMMANodes ) nlaJAMMASetPrimaryNode( nlaJAMMANodes ) ;
	set_imask( 0 ) ;
	nlSysSetTextureSize( 0x2A0000 ) ;
	nlSysUseLatency2V() ;
	nlSysSetDirectListTypeLatency2V( 0 ) ;
	nlUseSameModifier() ;
	nlCreateVertexBuffer( 0, 0x10000, 0x40000, 0x10000 ) ;
	nlSetFatalErrorMode( 1 ) ;
	kmiExtension[KMI_EOR_TIME_OUT] = 3 ;
	nlInitPrint() ;
	nlSetBackColor( 0x808080, 0x800000, 0x80 ) ;
	nlObjPutMvInit( 0x80 ) ;
	nlObjPutMvSetMode( 1 ) ;
	nlObjPutMvSetClosingMode( 1 ) ;
	cpu_wait = 0 ;
	snd_init() ;
	key_init() ;
	backup_load() ;
	nlaGetBackupData( unk_0C217E88 ) ;
	nlaGetRTC( &rtc ) ;
	rand_seed = rtc.day + ( rtc.hour << 3 ) * ( rtc.min << 6 ) + rtc.sec * rtc.wday ;
	/* past the end of backup, which has one element: the date isn't kept */
	backup[1].date_boot.year = rtc.year ;
	backup[1].date_boot.month = rtc.month ;
	backup[1].date_boot.day = rtc.day ;
	backup[1].date_boot.hour = rtc.hour ;
	backup[1].date_boot.min = rtc.min ;
	backup[1].date_boot.sec = rtc.sec ;
	nlRandomSeed( rand_seed ) ;
	frame_cnt = 0 ;
	sec_vsync = 0 ;
	play_sec = 0 ;
	frame_over = 0 ;
	nlVtxBufScanInit() ;
	nlSetIntrFunction( 1, vblank_func ) ;
	nlSetIntrFunction( 0, vblank_func2 ) ;
	task_init() ;
	id = ( Uint8 * )DEV_BOARD_ADR ;
	/* a board with Tecmo's name starts the development menu */
	t = str_head_cmp( ( char * )id, "TECMO,LTD." ) ;
	if( t ) task_create( dev_task, TASK_GAME ) ;
	else task_create( boot_task, TASK_BOOT ) ;
	bk = &backup[0] ;
	for( ;; ) {
		nlSysMetricsStart() ;
		nlSysMetricsCpuPowerStart() ;
		task_exec() ;
		led_set( frame_cnt ) ;
		frame_cnt ++ ;
		if( cpu_wait ) {
			while( nlSysMetricsCpuPowerGet() < CPU_FRAME ) ;
		}
		nlSetBorderColor( 0 ) ;
		/* a frame whose drawing takes longer than its time is followed by one that isn't drawn */
		if( frame_over == 0 ) {
			t = nlSysMetricsCpuPowerGet() / ( nl_vwait_count * CPU_FRAME ) ;
			if( vsync_cnt2 ) {
				nlLoadCorePaletteData() ;
				nlFogTableSet( fog_table ) ;
				nlFogDensityF( fog_density ) ;
				nlFogTableColor( fog_color ) ;
			}
			else vsync_fog = 1 ;
			nlWaitVSync() ;
			vsync_fog = 0 ;
			vsync_cnt2 = 0 ;
			if( ( nl_vwait_count + t ) * CPU_FRAME < nlSysMetricsGetLastRenderTime() ) {
				frame_over = 1 ;
				draw_skip_swap() ;
			}
			vsync_cnt = 0 ;
		}
		else {
			draw_skip_swap() ;
			vsync_cnt = 0 ;
			while( vsync_cnt == 0 ) ;
			frame_over = 0 ;
			vsync_cnt = 0 ;
		}
		if( sec_vsync > 60 ) {
			sec_vsync -= 60 ;
			play_sec ++ ;
		}
		nlRand() ;
		nlVtxBufScanInit() ;
		nlaGetCreditData( &credit ) ;
		if( nlaGetCreditSound() ) {
			snd_se( SE_COIN ) ;
			if( !( nlaCoinSwitch1 | nlaCoinSwitch2 ) ) bk->cnt_service ++ ;
		}
		snd_frame() ;
		key_read() ;
		if( sys_key.trg & SYS_TEST && nlaTestMode == 0 ) {
			pdExitPeripheral() ;
			nlaJumpTestMode() ;
		}
	}
}

/****************************************************************/
/*			Clear the controls; the I/O board's players, coins	*/
/*			and analog inputs									*/
/****************************************************************/
void key_init( void )
{
	KEY clr ;
	KEY *k ;

	clr.rep_cnt = clr.rep_rate = clr.rep_wait = clr.old = clr.off = clr.trg = clr.on = 0 ;
	for( k = key ; k < &key[KEY_MAX + 1] ; k ++ ) *k = clr ;
	sys_key = clr ;
	key_board = nlaJAMMANodes ;
	key_num = nlaJAMMAInfo[key_board].sw.players ;
	key_bytes = nlaJAMMAInfo[key_board].sw.bytes ;
	coin_num = nlaJAMMAInfo[key_board].coins ;
	analog_num = nlaJAMMAInfo[key_board].analogs ;
	if( key_num < PL_MAX ) key_num = PL_MAX ;
	if( nlaJAMMANodes ) {
		io_err_ack_old = nlaJAMMAErrorAcknowledge ;
		io_err_report_old = nlaJAMMAErrorReport ;
		io_err_frame = 0 ;
		io_err_ack = 0 ;
		io_err_report = 0 ;
	}
}

/****************************************************************/
/*			Read the controls from the I/O boards' replies. A	*/
/*			switch held for rep_wait frames counts as pressed	*/
/*			again, and then every rep_rate frames				*/
/****************************************************************/
void key_read( void )
{
	Sint32 i ;
	char *p ;

	if( nlaJAMMANodes == 2 ) {
		key_board = 2 ;
		key[key_num].on = 0 ;
		key[key_num].trg = 0 ;
		key[key_num].off = 0 ;
		for( i = 0 ; i < key_num ; i ++ ) {
			p = &nlaJAMMAInput[key_board][0] ;
			jvs_ofs = nlaJAMMAAcknowledgeIndex[key_board][JVS_READ_SWITCH] ;
			p += jvs_ofs ;
			if( *p == 1 ) {
				p ++ ;
				if( i == 0 ) {
					sys_key.old = sys_key.on ;
					sys_key.on = *p ++ ;
					if( !( nlaInput6149[5] & BOARD_SW_TEST ) ) sys_key.on |= SYS_TEST ;
					sys_key.trg = ~sys_key.old & sys_key.on ;
					sys_key.off = sys_key.old & ~sys_key.on ;
				}
				else p ++ ;
				key[i].old = key[i].on ;
				key[i].on = ( p[1] << 8 ) | ( Uint8 )p[0] ;
				if( i == 0 && nlaTestMode && !( nlaInput6149[5] & BOARD_SW_SERVICE ) ) key[i].on |= KEY_SERVICE ;
				key[i].trg = ~key[i].old & key[i].on ;
				key[i].off = key[i].old & ~key[i].on ;
				if( key[i].rep_wait ) {
					if( key[i].old != key[i].on ) key[i].rep_cnt = 0 ;
					else {
						key[i].rep_cnt ++ ;
						if( key[i].rep_cnt & KEY_REPEAT ) {
							key[i].rep_cnt ++ ;
							if( ( key[i].rep_cnt & ( KEY_REPEAT - 1 ) ) == key[i].rep_rate ) {
								key[i].trg = key[i].on ;
								key[i].rep_cnt = KEY_REPEAT ;
							}
						}
						else if( key[i].rep_cnt == key[i].rep_wait ) {
							key[i].trg = key[i].on ;
							key[i].rep_cnt = KEY_REPEAT ;
						}
					}
					key[key_num].on |= key[i].on ;
					key[key_num].trg |= key[i].trg ;
					key[key_num].off |= key[i].off ;
				}
			}
			key_board = 1 ;
		}
	}
	else {
		key_board = nlaJAMMANodes ? 1 : 0 ;
		key[key_num].on = 0 ;
		key[key_num].trg = 0 ;
		key[key_num].off = 0 ;
		p = &nlaJAMMAInput[key_board][0] ;
		jvs_ofs = nlaJAMMAAcknowledgeIndex[key_board][JVS_READ_SWITCH] ;
		p += jvs_ofs ;
		if( *p == 1 ) {
			p ++ ;
			sys_key.old = sys_key.on ;
			sys_key.on = *p ++ ;
			if( !( nlaInput6149[5] & BOARD_SW_TEST ) ) sys_key.on |= SYS_TEST ;
			sys_key.trg = ~sys_key.old & sys_key.on ;
			sys_key.off = sys_key.old & ~sys_key.on ;
			for( i = 0 ; i < key_num ; i ++ ) {
				key[i].old = key[i].on ;
				key[i].on = ( p[1] << 8 ) | ( Uint8 )p[0] ;
				if( i == 0 && nlaTestMode && !( nlaInput6149[5] & BOARD_SW_SERVICE ) ) key[i].on |= KEY_SERVICE ;
				p += 2 ;
				key[i].trg = ~key[i].old & key[i].on ;
				key[i].off = key[i].old & ~key[i].on ;
				if( key[i].rep_wait ) {
					if( key[i].old != key[i].on ) key[i].rep_cnt = 0 ;
					else {
						key[i].rep_cnt ++ ;
						if( key[i].rep_cnt & KEY_REPEAT ) {
							key[i].rep_cnt ++ ;
							if( ( key[i].rep_cnt & ( KEY_REPEAT - 1 ) ) == key[i].rep_rate ) {
								key[i].trg = key[i].on ;
								key[i].rep_cnt = KEY_REPEAT ;
							}
						}
						else if( key[i].rep_cnt == key[i].rep_wait ) {
							key[i].trg = key[i].on ;
							key[i].rep_cnt = KEY_REPEAT ;
						}
					}
				}
				key[key_num].on |= key[i].on ;
				key[key_num].trg |= key[i].trg ;
				key[key_num].off |= key[i].off ;
			}
		}
		p = &nlaJAMMAInput[key_board][0] ;
		jvs_ofs = nlaJAMMAAcknowledgeIndex[key_board][JVS_READ_ANALOG] ;
		p += jvs_ofs ;
		if( *p == 1 ) {
			p ++ ;
			for( i = 0 ; i < analog_num ; i ++ ) {
				analog[i] = ( *p ++ << 8 ) + *p ++ ;
			}
		}
		if( nlaJAMMANodes && io_check_end ) {
			if( io_err_ack_old != nlaJAMMAErrorAcknowledge ) io_err_ack += nlaJAMMAErrorAcknowledge - io_err_ack_old ;
			if( io_err_report_old != nlaJAMMAErrorReport ) io_err_report += nlaJAMMAErrorReport - io_err_report_old ;
			io_err_frame ++ ;
			if( io_err_frame == IO_CHECK_TIME ) {
				if( io_err_report > IO_ERROR_MAX || io_err_ack > IO_ERROR_MAX ) {
					if( frame_over ) draw_skip_swap() ;
					key_init() ;
					for( ;; ) {
						nlLocate( 20, 10 ) ;
						nlPrintf( "JAMMA ERROR!!!\n" ) ;
						nlPrintf( "PLEASE PRESS SW1 ON NAOMI BORAD\nTHEN REBOOT TEST MODE\n" ) ;
						nlWaitVSync() ;
						key_read() ;
						if( sys_key.trg & SYS_TEST ) nlaJumpTestMode() ;
					}
				}
				io_err_report = io_err_ack = io_err_frame = 0 ;
			}
			io_err_ack_old = nlaJAMMAErrorAcknowledge ;
			io_err_report_old = nlaJAMMAErrorReport ;
		}
	}
}

/****************************************************************/
/*			The cabinet's lamp, blinking to the frame count		*/
/****************************************************************/
void led_set( Uint32 cnt )
{
	nlaPutLED( led_tbl[( cnt >> 2 ) & 127] ) ;
}

/****************************************************************/
/*			nlPrintf off, or on again							*/
/****************************************************************/
void print_swap( void )
{
	CODE_SWAP( nlPrintf, rts_print ) ;
}

/****************************************************************/
/*			The vertical blank									*/
/****************************************************************/
static Sint32 vblank_func( void )
{
	Uint32 n ;
	Sint32 adr ;

	vsync_cnt ++ ;
	sec_vsync ++ ;
	nlaVblankFunction() ;

	/* on a board without the release boot ROM, the program is spoilt a word at a time */
	n = nlRand() ;
	if( n & 31 ) return 0 ;
	if( nlaCheckReleaseBootROM() ) return 0 ;
	n = nlRand() * 2 ;
	adr = PROGRAM_ADR ;
	adr = adr + n ;
	n = *( Sint16 * )adr ;
	n ++ ;
	*( Sint16 * )adr = n ;
	return 0 ;
}

/****************************************************************/
/*			The library's drawing off for a frame, or on again	*/
/****************************************************************/
static void draw_skip_swap( void )
{
	void ( *func )( Uint32 *, Uint32, Uint32 ) ;

	/* the cache is set from the uncached area */
	func = ccr_set ;
	func = ( void ( * )( Uint32 *, Uint32, Uint32 ) )( ( Uint32 )func & 0x0FFFFFFF | 0xA0000000 ) ;
	func( CCR, CCR_KEEP, CCR_ICI ) ;
	CODE_SWAP( obj_put_lit, rts_draw0 ) ;
	cache_write_back( obj_put_lit ) ;
	CODE_SWAP( obj_put, rts_draw1 ) ;
	cache_write_back( obj_put ) ;
	CODE_SWAP( obj_put_lit_a, rts_draw2 ) ;
	cache_write_back( obj_put_lit_a ) ;
	CODE_SWAP( obj_put_a, rts_draw3 ) ;
	cache_write_back( obj_put_a ) ;
	CODE_SWAP( nlObjPut, rts_draw4 ) ;
	cache_write_back( nlObjPut ) ;
	CODE_SWAP( nlObjPutTrnsl, rts_draw5 ) ;
	cache_write_back( nlObjPutTrnsl ) ;
	CODE_SWAP( nlObjPutML, rts_draw6 ) ;
	cache_write_back( nlObjPutML ) ;
	CODE_SWAP( nlSprPut, rts_draw7 ) ;
	cache_write_back( nlSprPut ) ;
	CODE_SWAP( nlObjPutMvClosedVolume, rts_draw8 ) ;
	cache_write_back( nlObjPutMvClosedVolume ) ;
	CODE_SWAP( nlObjPutMvOpenedVolume, rts_draw9 ) ;
	cache_write_back( nlObjPutMvOpenedVolume ) ;
	CODE_SWAP( nlPrintf, rts_print ) ;
	cache_write_back( nlPrintf ) ;
}

/* run from the uncached area: a register's bits replaced */
static void ccr_set( Uint32 *reg, Uint32 mask, Uint32 bits )
{
	Uint32 r ;

	r = *reg ;
	r &= mask ;
	r |= bits ;
	*reg = r ;
}

/****************************************************************/
/*			The second vertical blank: the fog and palette		*/
/****************************************************************/
static void vblank_func2( void )
{
	vsync_cnt2 ++ ;
	if( vsync_fog ) {
		nlLoadCorePaletteData() ;
		nlFogTableSet( fog_table ) ;
		nlFogDensityF( fog_density ) ;
		nlFogTableColor( fog_color ) ;
	}
}

/****************************************************************/
/*			Read the backup; made again if it can't be read or	*/
/*			isn't this game's									*/
/****************************************************************/
static void backup_load( void )
{
	backup_size = nlaCheckUserBackupArea() ;
	if( backup_size < sizeof( BACKUP ) ) {
		backup_stat = nlaInitUserBackup( sizeof( BACKUP ), &backup[0] ) ;
		switch( backup_stat ) {
		case BACKUP_NG :
			backup_error = -1 ;
			backup_init() ;
			break ;
		case BACKUP_NEW :
			backup_init() ;
			backup_size = nlaCheckUserBackupArea() ;
			if( backup_size < sizeof( BACKUP ) ) backup_error = -1 ;
			backup_date_save() ;
			break ;
		}
	}
	else {
		backup_stat = nlaInitUserBackup( sizeof( BACKUP ), &backup[0] ) ;
		switch( backup_stat ) {
		case BACKUP_NG :
			backup_init() ;
			backup_error = -1 ;
			break ;
		case BACKUP_NEW :
			backup_init() ;
			backup_date_save() ;
			break ;
		}
	}
	if( strcmp( backup[0].title, "DEAD OR ALIVE 2.1" ) ) {
		backup_init() ;
		backup_date_save() ;
	}
}

/****************************************************************/
/*			Write the backup, with the date it is done			*/
/****************************************************************/
void backup_date_save( void )
{
	if( backup_error == 0 ) {
		nlaGetRTC( &rtc ) ;
		backup[0].date_save.year = rtc.year ;
		backup[0].date_save.month = rtc.month ;
		backup[0].date_save.day = rtc.day ;
		backup[0].date_save.hour = rtc.hour ;
		backup[0].date_save.min = rtc.min ;
		backup[0].date_save.sec = rtc.sec ;
		nlaUpdateUserBackup() ;
	}
}

/****************************************************************/
/*			Write the backup from p on							*/
/****************************************************************/
void backup_write( void *p )
{
	if( backup_error == 0 ) nlaUpdateUserBackupPart( ( Uint8 * )p - ( Uint8 * )&backup[0] ) ;
}

/****************************************************************/
/*			Does s start with head?								*/
/****************************************************************/
Sint32 str_head_cmp( char *s, char *head )
{
	while( *head ) {
		if( *s ++ != *head ++ ) return 0 ;
	}
	return 1 ;
}
