/* The JVS I/O boards: finds them, asks each what it has, and once a frame takes in their answers
   and asks for the next. */
#include "nlajamma.h"

#define WAIT_COUNT	1000000

#define WAIT()		{ volatile int cnt ; cnt = WAIT_COUNT ; while( cnt -- ) ; }

#define AUTO_COMMAND( node )	( auto_command[0] + ( ( node ) << 5 ) )	/* a board's 32 bytes */

#define COIN_TROUBLE	0xC000		/* a slot's count has these set when it is jammed or not there */
#define COIN_FULL		0x1000		/* a slot's coins past which they are taken from the board */
#define SWITCH_SERVICE	0x40
#define SERVICE_ON		0x10		/* the first player's service switch; the next bits, the others' */

int		nlaJAMMANodes ;
int		nlaJAMMAPrimaryNode ;
JVS_BOARD	nlaJAMMAInfo[JVS_NODE_MAX] ;
Sint8		nlaJAMMAInput[JVS_NODE_MAX][0x200] ;			/* the reports of each board */
int		nlaJAMMAAcknowledgeIndex[JVS_NODE_MAX][256] ;	/* where in them each command's is, or -1 */
int		nlaJAMMAErrorAcknowledge ;
int		nlaJAMMAErrorReport ;
int		nlaJAMMAAcknowError[JVS_NODE_MAX][8] ;			/* errors counted by their codes */
int		nlaJAMMAStatusError[JVS_NODE_MAX][8] ;
static int	auto_bytes[JVS_NODE_MAX] ;					/* the commands sent to a board each frame */
static Sint8	auto_command[JVS_NODE_MAX][32] ;
int		nlaJAMMAAddCommandBytes[JVS_NODE_MAX] ;			/* those to send with them once */
Sint8		nlaJAMMAAddCommand[JVS_NODE_MAX][32] ;
Sint8		nlaJAMMARecentAutoCommand[JVS_NODE_MAX][64] ;	/* all that was sent last */
int		nlaJAMMACoinOld[JVS_NODE_MAX][JVS_COIN_MAX] ;
int		nlaJAMMACoinFlg[JVS_NODE_MAX][JVS_COIN_MAX] ;	/* set while a full slot is emptied */
int		nlaSystemBackupUpdateFlag ;
static Sint8	double_command[16] ;						/* the added commands of two boards */

/****************************************************************/
/*		Where each command's report is, from what was sent		*/
/****************************************************************/
int nlaJAMMAMakeAcknowledgeIndex( int node, int bytes, Sint8 *report, Sint8 *command )
{
	JVS_WALK w ;
	int no, ofs, ret ;

	if( *command == 0 ) return 0 ;
	w.report_bytes = bytes ;
	w.report = ( Uint8 * )report ;
	w.command = ( Uint8 * )command ;
	while( w.report_bytes > 0 ) {
		no = *w.command ;
		ofs = w.report - ( Uint8 * )report ;
		nlaJAMMAAcknowledgeIndex[node][no] = -1 ;
		ret = nlaJAMMAAckFunctionTable[no]( &w ) ;
		if( ret != JVS_OK ) {
			nlaJAMMAErrorReport ++ ;
			return 0 ;
		}
		nlaJAMMAAcknowledgeIndex[node][no] = ofs ;
	}
	return 1 ;
}

/****************************************************************/
/*		Keeps what is sent: the added commands last				*/
/****************************************************************/
void nlaJAMMAKeepCommandTail( int node, int bytes, Sint8 *command )
{
	int i ;
	Sint8 *to, *from ;

	to = nlaJAMMARecentAutoCommand[node] ;
	from = auto_command[node] ;
	for( i = 0 ; i < auto_bytes[node] ; i ++ ) *to ++ = *from ++ ;
	for( i = 0 ; i < bytes ; i ++ ) *to ++ = *command ++ ;
}

/****************************************************************/
/*		Keeps what is sent: the added commands first			*/
/****************************************************************/
void nlaJAMMAKeepCommandHead( int node, int bytes, Sint8 *command )
{
	int i ;
	Sint8 *to, *from ;

	to = nlaJAMMARecentAutoCommand[node] ;
	from = command ;
	for( i = 0 ; i < bytes ; i ++ ) *to ++ = *from ++ ;
	from = auto_command[node] ;
	for( i = 0 ; i < auto_bytes[node] ; i ++ ) *to ++ = *from ++ ;
}

/****************************************************************/
/*		Takes in a board's answer; returns 1 if it was good		*/
/****************************************************************/
int nlaJAMMAAcknowledgeCheckSub( int node, JVS_BOARD *board, JVS_ACK *ack )
{
	int i, ret ;
	Sint8 *to, *from ;

	if( ack == 0 ) {
		board->ack_error = 1 ;
		board->report_error = 1 ;
		nlaJAMMAErrorAcknowledge ++ ;
		return 0 ;
	}
	if( ack->error != 0 || ack->status != JVS_OK || ack->bytes == 0 ) {
		board->ack_error = 1 ;
		board->report_error = 1 ;
		nlaJAMMAErrorAcknowledge ++ ;
		if( ack->error != 0 ) nlaJAMMAAcknowError[node][ack->error] ++ ;
		if( ack->status != JVS_OK ) nlaJAMMAStatusError[node][ack->status] ++ ;
		return 0 ;
	}
	if( node != ack->node ) return 0 ;
	from = ack->report ;
	to = nlaJAMMAInput[node] ;
	for( i = 0 ; i < ack->bytes ; i ++ ) *to ++ = *from ++ ;
	ret = nlaJAMMAMakeAcknowledgeIndex( node, ack->length - 4, nlaJAMMAInput[node], nlaJAMMARecentAutoCommand[node] ) ;
	if( ret != 1 ) {
		board->report_error = 1 ;
		return 0 ;
	}
	return 1 ;
}

/****************************************************************/
/*		The same check, with nothing taken in					*/
/****************************************************************/
int nlaJAMMAAcknowledgeCheckSub2( int node, JVS_BOARD *board, JVS_ACK *ack )
{
	if( ack == 0 ) {
		board->ack_error = 1 ;
		board->report_error = 1 ;
		nlaJAMMAErrorAcknowledge ++ ;
		return 0 ;
	}
	if( ack->error != 0 || ack->status != JVS_OK || ack->bytes == 0 ) {
		board->ack_error = 1 ;
		board->report_error = 1 ;
		nlaJAMMAErrorAcknowledge ++ ;
		if( ack->error != 0 ) nlaJAMMAAcknowError[node][ack->error] ++ ;
		if( ack->status != JVS_OK ) nlaJAMMAStatusError[node][ack->status] ++ ;
		return 0 ;
	}
	if( node != ack->node ) return 0 ;
	return 1 ;
}

/****************************************************************/
/*		The coins put in since the last frame, by slot			*/
/****************************************************************/
int nlaJAMMACheckCoinCount( int node, JVS_BOARD *board, Uint32 *coin )
{
	int ofs, slots, i, now, trouble, bytes ;
	Sint8 *p ;

	ofs = nlaJAMMAAcknowledgeIndex[node][JVS_READ_COIN] ;
	p = nlaJAMMAInput[node] + ofs ;
	if( ofs == -1 || ( Uint8 )*p != JVS_OK ) return 0 ;
	p ++ ;
	slots = board->coins ;
	if( slots > JVS_COIN_MAX ) slots = JVS_COIN_MAX ;
	for( i = 0 ; i < slots ; i ++ ) {
		now = ( ( Uint8 )p[0] << 8 ) | ( Uint8 )p[1] ;
		p += 2 ;
		trouble = now & COIN_TROUBLE ;
		if( trouble ) {
			board->coin_error |= trouble ;
			continue ;
		}
		if( now == 0 ) nlaJAMMACoinFlg[node][i] = 0 ;
		else if( now > COIN_FULL ) {
			/* counts the coins once, and has the board take them off until it says 0 */
			if( nlaJAMMACoinFlg[node][i] == 0 ) {
				coin[i] = now - nlaJAMMACoinOld[node][i] ;
				nlaJAMMACoinOld[node][i] = 0 ;
			}
			bytes = nlaJAMMAAddCommandBytes[node] ;
			nlaJAMMAAddCommand[node][bytes] = JVS_COIN_SUB ;
			nlaJAMMAAddCommand[node][bytes + 1] = i + 1 ;
			nlaJAMMAAddCommand[node][bytes + 2] = now >> 8 ;
			nlaJAMMAAddCommand[node][bytes + 3] = now ;
			nlaJAMMAAddCommandBytes[node] += 4 ;
			nlaJAMMACoinFlg[node][i] = 1 ;
		}
		else if( nlaJAMMACoinOld[node][i] != now ) {
			coin[i] = now - nlaJAMMACoinOld[node][i] ;
			nlaJAMMACoinOld[node][i] = now ;
		}
	}
	return 1 ;
}

/****************************************************************/
/*		The service switches, a bit for each player				*/
/****************************************************************/
void nlaJAMMACheckServiceButton( int node, JVS_BOARD *board, int *service )
{
	int ofs, players, size, i ;
	Sint8 *p ;
	JVS_SWITCH *sw ;

	ofs = nlaJAMMAAcknowledgeIndex[node][JVS_READ_SWITCH] ;
	p = nlaJAMMAInput[node] + ofs ;
	if( ofs != -1 ) {
		if( *p == JVS_OK ) {
			*service = 0 ;
			sw = &board->sw ;
			players = sw->players ;
			size = sw->bytes ;
			if( players > 4 ) players = 4 ;
			if( 0 ) size ++ ;	/* does nothing */
			p += 2 ;		/* past the report's code and the cabinet's own switches */
			for( i = 0 ; i < players ; i ++ ) {
				if( *p & SWITCH_SERVICE ) {
					if( i < 4 ) *service |= SERVICE_ON << i ;
				}
				p += size ;
			}
		}
	}
}

/****************************************************************/
/*		Reads one board, and asks for its next answer			*/
/****************************************************************/
void nlaJAMMARead( int node, int *service, Uint32 *coin )
{
	JVS_ACK *ack ;
	JVS_BOARD *board ;
	int ret ;

	ack = nlaJAMMAAcknowledge( 0 ) ;
	board = &nlaJAMMAInfo[node] ;
	ret = nlaJAMMAAcknowledgeCheckSub( node, board, ack ) ;
	if( ret == 0 ) {
		nlaJAMMAKeepCommandHead( node, nlaJAMMAAddCommandBytes[node], nlaJAMMAAddCommand[node] ) ;
		nlaJAMMAAutoCommandHeadRequest( 0, node, nlaJAMMAAddCommandBytes[node], nlaJAMMAAddCommand[node] ) ;
		nlaJAMMAAddCommandBytes[node] = 0 ;
		return ;
	}
	nlaJAMMACheckCoinCount( node, board, coin ) ;
	nlaJAMMACheckServiceButton( node, board, service ) ;
	nlaJAMMAKeepCommandHead( node, nlaJAMMAAddCommandBytes[node], nlaJAMMAAddCommand[node] ) ;
	nlaJAMMAAutoCommandHeadRequest( 0, node, nlaJAMMAAddCommandBytes[node], nlaJAMMAAddCommand[node] ) ;
	nlaJAMMAAddCommandBytes[node] = 0 ;
}

/****************************************************************/
/*		Puts two boards' added commands together: each board's	*/
/*		number, its bytes and the bytes; returns the length		*/
/****************************************************************/
int nlaJAMMAMakeDoubleCommand( int first, int second )
{
	int i ;
	Sint8 *p ;

	p = double_command ;
	nlaJAMMAKeepCommandHead( first, nlaJAMMAAddCommandBytes[first], nlaJAMMAAddCommand[first] ) ;
	*p ++ = first ;
	*p ++ = nlaJAMMAAddCommandBytes[first] ;
	for( i = 0 ; i < nlaJAMMAAddCommandBytes[first] ; i ++ ) *p ++ = nlaJAMMAAddCommand[first][i] ;
	nlaJAMMAKeepCommandHead( second, nlaJAMMAAddCommandBytes[second], nlaJAMMAAddCommand[second] ) ;
	*p ++ = second ;
	*p ++ = nlaJAMMAAddCommandBytes[second] ;
	for( i = 0 ; i < nlaJAMMAAddCommandBytes[second] ; i ++ ) *p ++ = nlaJAMMAAddCommand[second][i] ;
	return p - double_command ;
}

/****************************************************************/
/*		Reads two boards, which answer in one packet			*/
/****************************************************************/
void nlaJAMMAReadDouble( int first, int *service1, Uint32 *coin1, int second, int *service2, Uint32 *coin2 )
{
	JVS_ACK *ack ;
	JVS_BOARD *board ;
	int ret, bytes ;

	ack = nlaJAMMAAcknowledge( 0 ) ;
	board = &nlaJAMMAInfo[first] ;
	ret = nlaJAMMAAcknowledgeCheckSub( first, board, ack ) ;
	if( ret == 0 ) {
		bytes = nlaJAMMAMakeDoubleCommand( first, second ) ;
		nlaJAMMARequestDoubleAuto( 0, 2, bytes, double_command ) ;
		nlaJAMMAAddCommandBytes[first] = 0 ;
		nlaJAMMAAddCommandBytes[second] = 0 ;
		return ;
	}
	nlaJAMMACheckCoinCount( first, board, coin1 ) ;
	nlaJAMMACheckServiceButton( first, board, service1 ) ;
	ack = ( JVS_ACK * )( ( Sint8 * )ack + ack->bytes + JVS_ACK_HEAD ) ;
	board = &nlaJAMMAInfo[second] ;
	ret = nlaJAMMAAcknowledgeCheckSub( second, board, ack ) ;
	if( ret == 0 ) {
		bytes = nlaJAMMAMakeDoubleCommand( first, second ) ;
		nlaJAMMARequestDoubleAuto( 0, 2, bytes, double_command ) ;
		nlaJAMMAAddCommandBytes[first] = 0 ;
		nlaJAMMAAddCommandBytes[second] = 0 ;
		return ;
	}
	nlaJAMMACheckCoinCount( second, board, coin2 ) ;
	nlaJAMMACheckServiceButton( second, board, service2 ) ;
	bytes = nlaJAMMAMakeDoubleCommand( first, second ) ;
	nlaJAMMARequestDoubleAuto( 0, 2, bytes, double_command ) ;
	nlaJAMMAAddCommandBytes[first] = 0 ;
	nlaJAMMAAddCommandBytes[second] = 0 ;
}

/****************************************************************/
/*		The board nlaVblankFunction reads when there are many	*/
/****************************************************************/
void nlaJAMMASetPrimaryNode( int node )
{
	nlaJAMMAPrimaryNode = node ;
}

/****************************************************************/
/*		Numbers the boards. Returns how many there are, -1 if	*/
/*		one answered badly or -2 if the bus gave no answer		*/
/****************************************************************/
int nlaJAMMASearchNodes( void )
{
	Sint8 command[4] ;
	int node, i ;
	JVS_ACK *ack ;

	WAIT() ;
	nlaJAMMAResetRequest() ;
	WAIT() ;
	nlaJAMMAResetRequest() ;
	for( i = 0 ; i < 10 ; i ++ ) {
		WAIT() ;
		WAIT() ;
		WAIT() ;
		WAIT() ;
		WAIT() ;
		WAIT() ;
		WAIT() ;
		WAIT() ;
	}
	for( node = 1 ; node <= JVS_NODE_MAX ; node ++ ) {
		command[0] = JVS_SET_ADDRESS ;
		command[1] = node ;
		WAIT() ;
		nlaJAMMARequest( 0, JVS_NODE_ALL, 2, command ) ;
		WAIT() ;
		ack = nlaJAMMAAcknowledge( 0 ) ;
		if( ack == 0 ) return -2 ;
		if( ack->error != 0 || ack->status != JVS_OK || ack->bytes == 0 ) return -1 ;
		if( ack->sense == JVS_SENSE_END ) break ;
	}
	if( node == JVS_NODE_MAX + 1 ) return 0 ;
	return node ;
}

/****************************************************************/
/*		Asks a board who it is and what it has, and makes the	*/
/*		commands to send it each frame. Returns 1 if it could	*/
/****************************************************************/
int nlaJAMMAFunctionCheck( int node )
{
	Sint8 command[16] ;
	int ret, i ;
	JVS_ACK *ack ;
	JVS_BOARD *board ;
	Sint8 *p, *to ;
	int func, a, b, c ;

	board = &nlaJAMMAInfo[node] ;

	command[0] = JVS_READ_ID ;
	WAIT() ;
	nlaJAMMARequest( 0, node, 1, command ) ;
	WAIT() ;
	ack = nlaJAMMAAcknowledge( 0 ) ;
	ret = nlaJAMMAAcknowledgeCheckSub2( node, board, ack ) ;
	if( ret == 0 ) return ret ;
	p = &ack->report[1] ;
	for( i = 0 ; i < ack->length - 3 ; i ++ ) nlaJAMMAInfo[node].name[i] = *p ++ ;

	command[0] = JVS_COMMAND_REV ;
	WAIT() ;
	nlaJAMMARequest( 0, node, 1, command ) ;
	WAIT() ;
	ack = nlaJAMMAAcknowledge( 0 ) ;
	ret = nlaJAMMAAcknowledgeCheckSub2( node, board, ack ) ;
	if( ret == 0 ) return ret ;
	else {
		p = &ack->report[1] ;
		nlaJAMMAInfo[node].command_rev = *p ;
	}

	command[0] = JVS_STANDARD_REV ;
	WAIT() ;
	nlaJAMMARequest( 0, node, 1, command ) ;
	WAIT() ;
	ack = nlaJAMMAAcknowledge( 0 ) ;
	ret = nlaJAMMAAcknowledgeCheckSub2( node, board, ack ) ;
	if( ret == 0 ) return ret ;
	else {
		p = &ack->report[1] ;
		nlaJAMMAInfo[node].standard_rev = *p ;
	}

	command[0] = JVS_COMM_REV ;
	WAIT() ;
	nlaJAMMARequest( 0, node, 1, command ) ;
	WAIT() ;
	ack = nlaJAMMAAcknowledge( 0 ) ;
	ret = nlaJAMMAAcknowledgeCheckSub2( node, board, ack ) ;
	if( ret == 0 ) return ret ;
	else {
		p = &ack->report[1] ;
		nlaJAMMAInfo[node].comm_rev = *p ;
	}

	command[0] = JVS_FUNCTIONS ;
	WAIT() ;
	nlaJAMMARequest( 0, node, 1, command ) ;
	WAIT() ;
	ack = nlaJAMMAAcknowledge( 0 ) ;
	ret = nlaJAMMAAcknowledgeCheckSub2( node, board, ack ) ;
	if( ret == 0 ) return ret ;

	to = AUTO_COMMAND( node ) ;
	for( i = 0 ; i < 32 ; i ++ ) *to ++ = 0 ;
	to = AUTO_COMMAND( node ) ;
	p = &ack->report[1] ;
	while( *p != BOARD_END ) {
		func = *p ++ ;
		a = *p ++ ;
		b = *p ++ ;
		c = *p ++ ;
		switch( func ) {
		case BOARD_END :
			break ;
		case BOARD_SWITCH :
			nlaJAMMAInfo[node].sw.players = a ;
			nlaJAMMAInfo[node].sw.switches = b ;
			if( b == 0 ) c = 0 ;
			else c = ( b - 1 ) / 8 + 1 ;
			nlaJAMMAInfo[node].sw.bytes = c ;
			if( a ) {
				*to ++ = JVS_READ_SWITCH ;
				*to ++ = a ;
				*to ++ = c ;
			}
			else {
				*to ++ = JVS_READ_SWITCH ;
				*to ++ = 0 ;
				*to ++ = 0 ;
			}
			break ;
		case BOARD_COIN :
			nlaJAMMAInfo[node].coins = a ;
			if( a ) {
				*to ++ = JVS_READ_COIN ;
				*to ++ = a ;
			}
			break ;
		case BOARD_ANALOG :
			nlaJAMMAInfo[node].analogs = a ;
			if( a ) {
				*to ++ = JVS_READ_ANALOG ;
				*to ++ = a ;
			}
			break ;
		case BOARD_ROTARY :
			nlaJAMMAInfo[node].rotaries = a ;
			if( a ) {
				*to ++ = JVS_READ_ROTARY ;
				*to ++ = a ;
			}
			break ;
		case BOARD_KEYCODE :
			nlaJAMMAInfo[node].keycode = 1 ;
			*to ++ = JVS_READ_KEYCODE ;
			break ;
		case BOARD_SCREEN :
			nlaJAMMAInfo[node].screen_x = a ;
			nlaJAMMAInfo[node].screen_y = b ;
			nlaJAMMAInfo[node].screens = c ;
			if( a && b && c ) {
				*to ++ = JVS_READ_SCREEN ;
				*to ++ = 1 ;
			}
			break ;
		case BOARD_CARD :
			nlaJAMMAInfo[node].cards = a ;
			break ;
		case BOARD_HOPPER :
			nlaJAMMAInfo[node].hoppers = a ;
			if( a ) {
				*to ++ = JVS_READ_HOPPER ;
				*to ++ = a ;
			}
			break ;
		case BOARD_DRIVER :
			nlaJAMMAInfo[node].drivers = a ;
			break ;
		case BOARD_CHARACTER :
			nlaJAMMAInfo[node].columns = a ;
			nlaJAMMAInfo[node].lines = b ;
			break ;
		case BOARD_BACKUP :
			nlaJAMMAInfo[node].backup = 1 ;
			break ;
		default :
			break ;
		}
	}
	auto_bytes[node] = to - auto_command[node] ;
	return 1 ;
}

/****************************************************************/
/*		Clears all, finds the boards and starts reading them	*/
/****************************************************************/
void nlaJAMMAInit( void )
{
	int unused[64] ;
	Uint32 coin[JVS_COIN_MAX] ;
	int service ;
	int node, nodes, i, n ;
	Sint8 *p ;

	nlaSystemBackupUpdateFlag = 0 ;
	nlaJAMMAErrorAcknowledge = 0 ;
	nlaJAMMAErrorReport = 0 ;
	for( node = 0 ; node < JVS_NODE_MAX ; node ++ ) {
		for( i = 0 ; i < 8 ; i ++ ) {
			nlaJAMMAAcknowError[node][i] = 0 ;
			nlaJAMMAStatusError[node][i] = 0 ;
		}
	}
	for( node = 0 ; node < JVS_NODE_MAX ; node ++ ) {
		for( i = 0 ; i < JVS_COIN_MAX ; i ++ ) {
			nlaJAMMACoinOld[node][i] = 0 ;
			nlaJAMMACoinFlg[node][i] = -1 ;
		}
	}
	nlaJAMMAPrimaryNode = 0 ;
	for( node = 0 ; node < JVS_NODE_MAX ; node ++ ) {
		n = sizeof( JVS_BOARD ) ;
		p = ( Sint8 * )&nlaJAMMAInfo[node] ;
		while( n -- ) *p ++ = 0 ;
		nlaJAMMAInfo[node].node = node ;
		auto_bytes[node] = 0 ;
		nlaJAMMAAddCommandBytes[node] = 0 ;
		for( i = 0 ; i < 256 ; i ++ ) nlaJAMMAAcknowledgeIndex[node][i] = -1 ;
	}
	for( node = 0 ; node < JVS_NODE_MAX ; node ++ ) {
		n = sizeof( nlaJAMMAInput[node] ) ;
		p = &nlaJAMMAInput[node][0] ;
		while( n -- ) *p ++ = 0 ;
	}

	for( i = 0 ; i < 3 ; i ++ ) {
		nodes = nlaJAMMASearchNodes() ;
		if( nodes < 1 ) break ;
	}
	if( nodes < 1 ) nlaJAMMANodes = 0 ;
	else nlaJAMMANodes = nodes ;

	for( node = 1 ; node <= nodes ; node ++ ) {
		for( i = 0 ; i < 10 ; i ++ ) {
			n = nlaJAMMAFunctionCheck( node ) ;
			if( n == 1 ) break ;
		}
	}
	for( node = 1 ; node <= nodes ; node ++ ) {
		if( auto_bytes[node] ) {
			WAIT() ;
			nlaJAMMAAutoCommandEntry( node, auto_bytes[node], auto_command[node] ) ;
			WAIT() ;
			nlaJAMMAKeepCommandHead( node, 0, 0 ) ;
			nlaJAMMAAutoCommandHeadRequest( 0, node, 0, 0 ) ;
		}
	}
	nlaInitOldJAMMA() ;
	WAIT() ;
	nlaJAMMAOldRead( 0, &service, coin ) ;
}
