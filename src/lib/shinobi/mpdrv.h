/* The maple bus: the driver's state, and its lower routines. Shared by mpapi_.c (the driver's
   entries) and kdapi_.c (the library's calls on top of them). */
#ifndef MPDRV_H
#define MPDRV_H

#include "types.h"

#define MP_ROOT_MAX		4		/* the bus's ports */
#define MP_UNIT_MAX		6		/* on each: the peripheral itself and five expansion units */
#define MP_DEVICE_MAX	( MP_ROOT_MAX * MP_UNIT_MAX )

/* what a device can be asked, as the bus has it */
#define MP_CMD_NONE			0
#define MP_CMD_DEVICE		1		/* what it is */
#define MP_CMD_ALLSTATUS	2		/* the same with more */
#define MP_CMD_RESET		3
#define MP_CMD_KILL			4
#define MP_CMD_GETCOND		9		/* what is pressed */
#define MP_CMD_GETMEDIA		10
#define MP_CMD_READ			11
#define MP_CMD_WRITE		12
#define MP_CMD_GETERROR		13
#define MP_CMD_END			0xFF
#define MP_ANS_DATA			8		/* a device's answer: data */

/* results */
#define MP_OK				0
#define MP_ERR_BUSY			( -1 )	/* a transfer is running */
#define MP_ERR_SEMAPHORE	( -2 )
#define MP_ERR_NOINIT		( -3 )

#define MP_NOCACHE			0xA0000000	/* the same memory, past the cache */
#define MP_ALIGN			32			/* the transfer's blocks */
#define MP_SEND_SIZE		0x400		/* bytes to send for each device */

/* the bus's registers, by words from 005F6C00 */
#define MP_REG_TABLE		( 0x04 / 4 )	/* the command table's address */
#define MP_REG_TRIGGER		( 0x10 / 4 )	/* starts by hand (0) or at each vertical blank (1) */
#define MP_REG_ENABLE		( 0x14 / 4 )
#define MP_REG_START		( 0x18 / 4 )	/* 1 starts a transfer, and reads 1 until it is done */
#define MP_REG_CONTROL		( 0x80 / 4 )	/* the timeout (high half) and the speed */
#define MP_REG_PROTECT		( 0x8C / 4 )	/* the memory it may reach */

#define MP_TIMEOUT_MAX		0xC3500000
#define MP_PROTECT_ALL		0x6155404F	/* the key and all of the main memory */
#define MP_TABLE_NONE		0x0CFF0000

/* a port */
typedef struct MP_PORT {
	Sint32	unk_0[2];
} MP_PORT;

/* a device */
typedef struct MP_DEVICE {
	Sint8	unk_00;
	Sint8	unk_01;
	Sint8	unk_02;
	Sint8	unk_03;
	Uint8	command;		/* 4: what it is asked each frame when nothing else is */
	Sint8	unk_05;
	Sint8	request;		/* 6: what it is asked in the next frame */
	Sint8	sent;			/* 7: what it was asked in the last */
	Sint8	answer;			/* 8: the answer's head: its code, */
	Sint8	to;				/* 9 */
	Sint8	from;			/* A */
	Sint8	size;			/* B: and size */
	Uint8	changed;		/* C */
	Sint8	recognized;		/* D */
	Uint8	*data;			/* 10: the answer */
	Sint32	unk_14;
	Sint32	request_id;		/* 18 */
	Sint32	sent_id;		/* 1C */
	Sint32	done_id;		/* 20 */
	Sint32	unk_24[2];
} MP_DEVICE;

/* what a device said it is */
typedef struct MP_DEVICE_INFO {
	Uint32	function;		/* 0: a bit for each thing it can do */
	Uint32	detail[3];		/* 4: more on the first three of them, from the top bit down */
	Sint32	unk_10[( 0x78 - 0x10 ) / 4];
} MP_DEVICE_INFO;

/* the driver */
typedef struct MP_CONTEXT {
	Sint32	unk_0000;
	MP_PORT	port[MP_ROOT_MAX];		/* 4 */
	Sint32	unk_0024;
	MP_DEVICE	device[MP_DEVICE_MAX];	/* 28 */
	Sint32	unk_0448;
	MP_DEVICE_INFO	info[MP_DEVICE_MAX];	/* 44C */
	Sint32	unk_0F8C;
	Sint8	use[MP_DEVICE_MAX];		/* F90: 'r' for a peripheral, 'e' for a unit in one, or 0 */
	Sint32	unk_0FA8;
	Sint32	gun_mode;				/* FAC: asked for */
	Sint32	gun_mode_now;			/* FB0 */
	Sint32	unk_0FB4[2];
	Sint32	autoflash;				/* FBC */
	Sint32	ready;					/* FC0 */
	Uint32	send;					/* FC4: the memory for what is sent */
	Uint32	recv;					/* FC8: and for the answers */
	Uint32	send_now;				/* FCC */
	Sint32	unk_0FD0[2];
	Sint32	unk_0FD8;
	Sint32	unk_0FDC;
	Sint32	unk_0FE0[2];
	Uint32	recv_buf[MP_DEVICE_MAX];	/* FE8 */
	Uint32	recv_buf2[MP_DEVICE_MAX];	/* 1048 */
	Uint32	send_buf[2];			/* 10A8 */
	Uint32	send_last;				/* 10B0 */
	Sint32	unk_10B4;
	Sint32	send_no;				/* 10B8: which of the two is being filled */
	Sint32	unk_10BC;
	Sint32	timeout;				/* 10C0: in the high half */
	Sint32	swap;					/* 10C4 */
	Sint32	debug;					/* 10C8 */
	Sint32	nop_count;				/* 10CC */
	Sint32	speed;					/* 10D0 */
	Sint32	unk_10D4;
	Sint32	dreq_count;				/* 10D8 */
	Sint32	root_play;				/* 10DC */
	Sint32	optimize;				/* 10E0 */
	Sint32	optimize_now;			/* 10E4 */
	Sint32	retry;					/* 10E8: answers came while the driver was in use */
	Sint32	unk_10EC[2];
	volatile Uint32	*reg;			/* 10F4: the bus's registers */
	Sint32	unk_10F8;
} MP_CONTEXT;

/* mpgbl_.c */
extern MP_CONTEXT _mp_Context ;
extern MP_CONTEXT *_mp ;
extern const Sint32 _mp_RootDeviceNo[MP_ROOT_MAX] ;
extern const Sint32 _mp_MajorVersion ;
extern const Sint32 _mp_MinorVersion ;

/* mpsmp_.c */
extern char * const _mp_SemaphoreAddress ;

#define MP_LOCK()		tas( _mp_SemaphoreAddress )
#define MP_UNLOCK()		( *_mp_SemaphoreAddress = 0 )

#define tas( p )		_builtin_tas( p )

#endif
