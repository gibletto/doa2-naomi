/* libjamma's reading of a board that talks no JAMMA protocol: the switches and analog channels the
   315-6149 reads itself, laid out as a node's reports so that the rest reads them the same way. */
#include "nlajamma.h"

/* libam: the 315-6149's ports, as it last read them and as it sets them */
extern Uint8 nlaInput6149[16];
extern Uint8 nlaOutput6149PortD;
extern Uint8 nlaOutput6149PortE;
extern Uint8 nlaOutput6149PortF;
extern Uint8 nlaOutput6149DirC;
extern Sint8 nlaMapleID[];		/* the name the I/O board gave when the maple bus started */
extern void nlaOldJAMMAAccess( void );

/* bit FROM of a switch byte, moved to bit TO of a report's */
#define SWITCH_BIT( sw, from, to )	( ( ( ( sw ) & ( 1 << ( from ) ) ) >> ( from ) ) << ( to ) )

/* Reads the board, and gives the service switches in *sw. */
void nlaJAMMAOldRead( int node, int *sw, Uint32 *coin )
{
	unsigned char player1, player2;
	unsigned char system;

	nlaOldJAMMAAccess();
	player1 = nlaInput6149[0];
	player2 = nlaInput6149[1];
	system = nlaInput6149[2];
	player1 = ~player1;	/* a switch pressed reads 0 */
	player2 = ~player2;
	system = ~system;

	nlaJAMMAAcknowledgeIndex[0][JVS_READ_SWITCH] = 0;
	nlaJAMMAAcknowledgeIndex[0][JVS_READ_COIN] = 6;
	nlaJAMMAAcknowledgeIndex[0][JVS_READ_ANALOG] = 11;

	/* the switches: the test switch, then two bytes for each player */
	nlaJAMMAInput[0][0] = JVS_OK;
	nlaJAMMAInput[0][1] = SWITCH_BIT( system, 2, 7 );
	nlaJAMMAInput[0][2] = SWITCH_BIT( system, 4, 7 ) | SWITCH_BIT( system, 3, 6 ) |
			      SWITCH_BIT( player1, 5, 5 ) | SWITCH_BIT( player1, 4, 4 ) |
			      SWITCH_BIT( player1, 7, 3 ) | SWITCH_BIT( player1, 6, 2 ) |
			      SWITCH_BIT( player1, 0, 1 ) | SWITCH_BIT( player1, 1, 0 );
	nlaJAMMAInput[0][3] = SWITCH_BIT( player1, 2, 7 ) | SWITCH_BIT( player1, 3, 6 ) |
			      SWITCH_BIT( system, 6, 5 );
	nlaJAMMAInput[0][4] = SWITCH_BIT( system, 5, 7 ) | SWITCH_BIT( system, 3, 6 ) |
			      SWITCH_BIT( player2, 5, 5 ) | SWITCH_BIT( player2, 4, 4 ) |
			      SWITCH_BIT( player2, 7, 3 ) | SWITCH_BIT( player2, 6, 2 ) |
			      SWITCH_BIT( player2, 0, 1 ) | SWITCH_BIT( player2, 1, 0 );
	nlaJAMMAInput[0][5] = SWITCH_BIT( player2, 2, 7 ) | SWITCH_BIT( player2, 3, 6 ) |
			      SWITCH_BIT( system, 7, 5 );

	/* the two coin switches */
	nlaJAMMAInput[0][6] = JVS_OK;
	nlaJAMMAInput[0][7] = 0;
	nlaJAMMAInput[0][8] = SWITCH_BIT( system, 0, 0 );
	nlaJAMMAInput[0][9] = 0;
	nlaJAMMAInput[0][10] = SWITCH_BIT( system, 1, 0 );

	/* the eight analog channels */
	nlaJAMMAInput[0][11] = JVS_OK;
	nlaJAMMAInput[0][12] = nlaInput6149[8];
	nlaJAMMAInput[0][13] = 0;
	nlaJAMMAInput[0][14] = nlaInput6149[9];
	nlaJAMMAInput[0][15] = 0;
	nlaJAMMAInput[0][16] = nlaInput6149[10];
	nlaJAMMAInput[0][17] = 0;
	nlaJAMMAInput[0][18] = nlaInput6149[11];
	nlaJAMMAInput[0][19] = 0;
	nlaJAMMAInput[0][20] = nlaInput6149[12];
	nlaJAMMAInput[0][21] = 0;
	nlaJAMMAInput[0][22] = nlaInput6149[13];
	nlaJAMMAInput[0][23] = 0;
	nlaJAMMAInput[0][24] = nlaInput6149[14];
	nlaJAMMAInput[0][25] = 0;
	nlaJAMMAInput[0][26] = nlaInput6149[15];
	nlaJAMMAInput[0][27] = 0;

	*sw = SWITCH_BIT( system, 3, 4 ) | ( system & 3 );
}

/* Sets the 315-6149's ports for the board, and describes it as node 0. */
void nlaInitOldJAMMA( void )
{
	Sint8 *src, *dst;
	int i;

	nlaOutput6149PortD = 0;
	nlaOutput6149PortE = 0;
	nlaOutput6149PortF = 0;
	nlaOutput6149DirC = 0x77;

	src = nlaMapleID;
	dst = nlaJAMMAInfo[0].name;
	for( i = 0; i < 128; i++ ){
		*dst = *src;
		if( *src == 0 )
			break;
		src++;
		dst++;
	}
	nlaJAMMAInfo[0].sw.players = 2;
	nlaJAMMAInfo[0].sw.switches = 11;
	nlaJAMMAInfo[0].sw.bytes = 2;
	nlaJAMMAInfo[0].coins = 2;
	nlaJAMMAInfo[0].analogs = 8;
	nlaJAMMAInfo[0].command_rev = 0;
}
