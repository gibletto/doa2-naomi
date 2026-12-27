/* The JVS (JAMMA Video Standard) I/O boards: the packets they answer with, what is known of
   each board, and the routines that read them. */
#ifndef NLAJAMMA_H
#define NLAJAMMA_H

#include "types.h"

#define JVS_NODE_MAX		31		/* boards are numbered from 1; 0 stands for the old JAMMA edge */
#define JVS_NODE_ALL		0xFF	/* a request to every board */
#define JVS_COIN_MAX		4		/* coin slots looked at on a board */

/* the commands a board is sent */
#define JVS_READ_ID			0x10	/* its maker's and its own name */
#define JVS_COMMAND_REV		0x11
#define JVS_STANDARD_REV	0x12
#define JVS_COMM_REV		0x13
#define JVS_FUNCTIONS		0x14	/* what it has: a list of BOARD_ codes */
#define JVS_MAIN_ID			0x15	/* tells it the game's name */
#define JVS_READ_SWITCH		0x20
#define JVS_READ_COIN		0x21
#define JVS_READ_ANALOG		0x22
#define JVS_READ_ROTARY		0x23
#define JVS_READ_KEYCODE	0x24
#define JVS_READ_SCREEN		0x25
#define JVS_READ_HOPPER		0x2E
#define JVS_COIN_SUB		0x30	/* takes from a slot's coins */
#define JVS_SET_ADDRESS		0xF1

/* what a board says it has, each with three bytes of detail */
#define BOARD_END			0x00
#define BOARD_SWITCH		0x01	/* players, switches of each */
#define BOARD_COIN			0x02	/* slots */
#define BOARD_ANALOG		0x03	/* channels */
#define BOARD_ROTARY		0x04	/* channels */
#define BOARD_KEYCODE		0x05
#define BOARD_SCREEN		0x06	/* bits of x, bits of y, channels */
#define BOARD_CARD			0x10	/* slots */
#define BOARD_HOPPER		0x11	/* channels */
#define BOARD_DRIVER		0x12	/* outputs */
#define BOARD_CHARACTER		0x14	/* columns, lines */
#define BOARD_BACKUP		0x15

#define JVS_OK				1		/* the status of a good packet, and of a good report */

/* a board's answer, as the maple bus hands it over */
typedef struct JVS_ACK {
	Sint8	unk_00;
	Sint8	sense;			/* 1: the sense line */
	Sint8	node;			/* 2: the board that answers */
	Sint8	error;			/* 3: an error of the bus, or 0 */
	Sint8	bytes;			/* 4: bytes from here on */
	Sint8	sync;			/* 5 */
	Sint8	to;				/* 6 */
	Sint8	length;			/* 7: the packet's own count: status, reports and sum */
	Sint8	status;			/* 8 */
	Sint8	report[1];		/* 9: each command's report: JVS_OK, then its data */
} JVS_ACK;

#define JVS_ACK_HEAD		3		/* node, error and bytes: what comes before each board's packet */
#define JVS_SENSE_END		( ( Sint8 )0x8E )	/* the sense line once the last board has its number */

/* a board's switches */
typedef struct JVS_SWITCH {
	Uint8	players;		/* 0 */
	Uint8	switches;		/* 1: of each player */
	Uint8	bytes;			/* 2: that they take */
} JVS_SWITCH;

/* a board */
typedef struct JVS_BOARD {
	int	node;			/* 0 */
	Sint8	name[0x80];		/* 4 */
	Uint8	command_rev;	/* 84 */
	Uint8	standard_rev;	/* 85 */
	Uint8	comm_rev;		/* 86 */
	int	ack_error;		/* 88: set once an answer was bad */
	int	report_error;	/* 8C: set once a report was bad */
	int	coin_error;		/* 90: the coin slots' trouble bits seen */
	JVS_SWITCH	sw;			/* 94 */
	Uint8	coins;			/* 97: slots */
	Uint8	analogs;		/* 98 */
	Uint8	rotaries;		/* 99 */
	Uint8	keycode;		/* 9A */
	Uint8	screen_x;		/* 9B: bits */
	Uint8	screen_y;		/* 9C: bits */
	Uint8	screens;		/* 9D */
	Uint8	cards;			/* 9E */
	Uint8	hoppers;		/* 9F */
	Uint8	drivers;		/* A0 */
	Uint8	unk_A1;
	Uint8	columns;		/* A2 */
	Uint8	lines;			/* A3 */
	Uint8	backup;			/* A4 */
	Uint8	unk_A5[0xAC - 0xA5];
} JVS_BOARD;

/* the commands sent and their reports, walked together */
typedef struct JVS_WALK {
	int	report_bytes;	/* 0: left */
	int	command_bytes;	/* 4: left; nobody sets or tests it */
	Uint8	*command;		/* 8 */
	Uint8	*report;		/* C */
} JVS_WALK;

/* steps over one command and its report; returns the report's code */
typedef int ( *JVS_STEP )( JVS_WALK *w ) ;

/* nlajfunc.c */
extern JVS_STEP nlaJAMMAAckFunctionTable[256] ;

/* nlajamma.c */
extern int nlaJAMMANodes ;
extern int nlaJAMMAPrimaryNode ;
extern JVS_BOARD nlaJAMMAInfo[JVS_NODE_MAX] ;
extern Sint8 nlaJAMMAInput[JVS_NODE_MAX][0x200] ;
extern int nlaJAMMAAcknowledgeIndex[JVS_NODE_MAX][256] ;
extern int nlaJAMMAErrorAcknowledge ;
extern int nlaJAMMAErrorReport ;
extern void nlaJAMMARead( int node, int *service, Uint32 *coin ) ;
extern void nlaJAMMAReadDouble( int first, int *service1, Uint32 *coin1, int second, int *service2, Uint32 *coin2 ) ;

/* libam: the requests to the boards, through the 315-6149 */
extern int nlaJAMMAResetRequest( void ) ;
extern int nlaJAMMARequest( int port, int node, int bytes, Sint8 *command ) ;
extern int nlaJAMMARequestDoubleAuto( int port, int nodes, int bytes, Sint8 *command ) ;
extern JVS_ACK *nlaJAMMAAcknowledge( int port ) ;
extern int nlaJAMMAAutoCommandEntry( int node, int bytes, Sint8 *command ) ;
extern int nlaJAMMAAutoCommandHeadRequest( int port, int node, int bytes, Sint8 *command ) ;

/* the old JAMMA edge */
extern void nlaInitOldJAMMA( void ) ;
extern void nlaJAMMAOldRead( int node, int *service, Uint32 *coin ) ;

#endif
