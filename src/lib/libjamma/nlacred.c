/* The credits' side of the I/O boards: reads the coins once a frame, works the coin meters, and
   saves the credit data when it has changed. */
#define get_imask()		_builtin_get_imask()
#define set_imask( n )	_builtin_set_imask( n )

#include "nlajamma.h"

#define METER_MAX		4		/* the cabinet's coin meters */
#define METER_FRAMES	12		/* a meter's pulse, on and off */
#define METER_OFF		6		/* the frames of it that are off */

#define SWITCH_SERVICE	0x10

extern int nlaSystemBackupUpdateFlag ;	/* nlajamma.c: set while the credit data is unsaved */

/* libam */
extern int nlaTestMode ;
extern Uint8 nlaOutput6149PortD ;
extern int *nlaGetCoinMeterCount( void ) ;
extern int nlaCreditServiceRoutine( int service, Uint32 *coin ) ;
extern int nlaCheckPerStatus( void ) ;
extern void nlaVblankFunctionEnd( void ) ;
extern void nlaUpdateCreditData( void ) ;
extern void nlaUpdateTotalTime( void ) ;
extern void nlaWaitROMDMA( void ) ;

static int	meter_wait[METER_MAX] ;		/* the frames left of each meter's pulse */
int			nlaCoinSwitch1 ;			/* the service switches of the first board, */
int			nlaCoinSwitch2 ;			/* and of the second */
static int	update_count ;

/****************************************************************/
/*		Clears the switches and the meters						*/
/****************************************************************/
void nlaJAMMACreditInit( void )
{
	int i ;

	nlaCoinSwitch1 = 0 ;
	nlaCoinSwitch2 = 0 ;
	for( i = 0 ; i < METER_MAX ; i ++ ) meter_wait[i] = 0 ;
}

/****************************************************************/
/*		Works the coin meters: a pulse for each count			*/
/****************************************************************/
void nlaOldJAMMACoinCounter( void )
{
	int i ;
	int *count ;

	count = nlaGetCoinMeterCount() ;
	nlaOutput6149PortD = 0 ;
	for( i = 0 ; i < METER_MAX ; i ++ ) {
		if( meter_wait[i] > METER_OFF ) {
			nlaOutput6149PortD |= 1 << i ;
			meter_wait[i] -- ;
		}
		else if( meter_wait[i] > 0 ) {
			meter_wait[i] -- ;
			count[i] = 0 ;
		}
		else if( count[i] ) meter_wait[i] = METER_FRAMES ;
	}
}

/****************************************************************/
/*		Once a frame: reads the boards and counts the coins		*/
/****************************************************************/
void nlaVblankFunction( void )
{
	Uint32 coin1[JVS_COIN_MAX], coin2[JVS_COIN_MAX] ;
	int i ;

	if( nlaCheckPerStatus() == 1 ) return ;
	for( i = 0 ; i < JVS_COIN_MAX ; i ++ ) {
		coin1[i] = 0 ;
		coin2[i] = 0 ;
	}
	if( nlaJAMMANodes == 0 ) nlaJAMMAOldRead( 0, &nlaCoinSwitch1, coin1 ) ;
	else if( nlaJAMMANodes == 1 ) nlaJAMMARead( 1, &nlaCoinSwitch1, coin1 ) ;
	else if( nlaJAMMANodes == 2 ) {
		/* two boards, one for each player: the second's become the first's second player's */
		nlaJAMMAReadDouble( 2, &nlaCoinSwitch1, coin1, 1, &nlaCoinSwitch2, coin2 ) ;
		nlaCoinSwitch1 &= SWITCH_SERVICE ;
		nlaCoinSwitch2 &= SWITCH_SERVICE ;
		nlaCoinSwitch1 |= nlaCoinSwitch2 << 1 ;
		coin1[1] = coin2[0] ;
		coin1[2] = 0 ;
		coin1[3] = 0 ;
	}
	else nlaJAMMARead( nlaJAMMAPrimaryNode, &nlaCoinSwitch1, coin1 ) ;
	if( nlaTestMode == 0 ) {
		nlaSystemBackupUpdateFlag += nlaCreditServiceRoutine( nlaCoinSwitch1, coin1 ) ;
		nlaOldJAMMACoinCounter() ;
	}
	nlaVblankFunctionEnd() ;
}

/****************************************************************/
/*		Saves the credit data if it changed, and the time the	*/
/*		machine has run every sixteenth call					*/
/****************************************************************/
void nlaUpdateSystemBackup( void )
{
	int mask ;

	if( nlaTestMode ) return ;
	if( nlaSystemBackupUpdateFlag ) {
		nlaWaitROMDMA() ;
		mask = get_imask() ;
		set_imask( 15 ) ;
		nlaUpdateCreditData() ;
		nlaSystemBackupUpdateFlag = 0 ;
		set_imask( mask ) ;
	}
	update_count ++ ;
	if( ( update_count & 15 ) == 0 ) {
		nlaWaitROMDMA() ;
		nlaUpdateTotalTime() ;
	}
}
