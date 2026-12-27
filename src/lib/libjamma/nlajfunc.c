/* What each JVS command looks like: a routine for each kind steps over one command and the report
   that answers it, so that nlaJAMMAMakeAcknowledgeIndex can find every report in a packet. */
#include "nlajamma.h"

#define NEXT_COMMAND( w )	( ( w )->command ++, ( w )->command_bytes -- )
#define NEXT_REPORT( w )	( ( w )->report ++, ( w )->report_bytes -- )

/* Each returns the report's code, JVS_OK if the command was carried out. */

/* Reset: two bytes, and no report. */
int walk_reset( JVS_WALK *w )
{
	NEXT_COMMAND( w ) ;
	NEXT_COMMAND( w ) ;
	return JVS_OK ;
}

/* The main board's name: a string sent. */
int walk_main_id( JVS_WALK *w )
{
	if( *w->report != JVS_OK ) return *w->report ;
	NEXT_REPORT( w ) ;
	NEXT_COMMAND( w ) ;
	while( *w->command != 0 ) NEXT_COMMAND( w ) ;
	return JVS_OK ;
}

/* One byte, and no report. */
int walk_no_report( JVS_WALK *w )
{
	NEXT_COMMAND( w ) ;
	return JVS_OK ;
}

/* One byte; the report is its code alone. */
int walk_code_only( JVS_WALK *w )
{
	if( *w->report != JVS_OK ) return *w->report ;
	NEXT_REPORT( w ) ;
	NEXT_COMMAND( w ) ;
	return JVS_OK ;
}

/* A count and that many bytes; the report is its code alone. */
int walk_bytes_sent( JVS_WALK *w )
{
	int i, n ;

	if( *w->report != JVS_OK ) return *w->report ;
	NEXT_REPORT( w ) ;
	NEXT_COMMAND( w ) ;
	n = *w->command ;
	NEXT_COMMAND( w ) ;
	for( i = 0 ; i < n ; i ++ ) NEXT_COMMAND( w ) ;
	return JVS_OK ;
}

/* One byte; one byte of report. */
int walk_one_byte( JVS_WALK *w )
{
	if( *w->report != JVS_OK ) return *w->report ;
	NEXT_REPORT( w ) ;
	NEXT_COMMAND( w ) ;
	NEXT_REPORT( w ) ;
	return JVS_OK ;
}

/* One byte; the report is a string. */
int walk_string( JVS_WALK *w )
{
	if( *w->report != JVS_OK ) return *w->report ;
	NEXT_REPORT( w ) ;
	NEXT_COMMAND( w ) ;
	while( *w->report != 0 ) NEXT_REPORT( w ) ;
	return JVS_OK ;
}

/* The switches: a byte of the cabinet's, then each player's. */
int walk_switches( JVS_WALK *w )
{
	int i, j, players, bytes ;

	if( *w->report != JVS_OK ) return *w->report ;
	NEXT_REPORT( w ) ;
	NEXT_COMMAND( w ) ;
	players = *w->command ;
	NEXT_COMMAND( w ) ;
	bytes = *w->command ;
	NEXT_COMMAND( w ) ;
	NEXT_REPORT( w ) ;
	for( i = 0 ; i < players ; i ++ ) {
		for( j = 0 ; j < bytes ; j ++ ) w->report ++ ;
	}
	w->report_bytes -= players * bytes ;
	return JVS_OK ;
}

/* Coins, analogs and rotaries: two bytes for each channel. */
int walk_channels( JVS_WALK *w )
{
	int i, n ;

	if( *w->report != JVS_OK ) return *w->report ;
	NEXT_REPORT( w ) ;
	NEXT_COMMAND( w ) ;
	n = *w->command ;
	NEXT_COMMAND( w ) ;
	for( i = 0 ; i < n * 2 ; i ++ ) w->report ++ ;
	w->report_bytes -= n * 2 ;
	return JVS_OK ;
}

/* A screen position: which screen; four bytes of report. */
int walk_screen( JVS_WALK *w )
{
	int i ;

	if( *w->report != JVS_OK ) return *w->report ;
	NEXT_REPORT( w ) ;
	NEXT_COMMAND( w ) ;
	NEXT_COMMAND( w ) ;
	for( i = 0 ; i < 4 ; i ++ ) w->report ++ ;
	w->report_bytes -= 4 ;
	return JVS_OK ;
}

/* A hopper: which one; four bytes of report. */
int walk_hopper( JVS_WALK *w )
{
	int i ;

	if( *w->report != JVS_OK ) return *w->report ;
	NEXT_REPORT( w ) ;
	NEXT_COMMAND( w ) ;
	NEXT_COMMAND( w ) ;
	for( i = 0 ; i < 4 ; i ++ ) w->report ++ ;
	w->report_bytes -= 4 ;
	return JVS_OK ;
}

/* Coins or medals added or taken: the slot and a count of two bytes. */
int walk_coin_change( JVS_WALK *w )
{
	if( *w->report != JVS_OK ) return *w->report ;
	NEXT_REPORT( w ) ;
	NEXT_COMMAND( w ) ;
	w->command += 3 ;
	w->command_bytes -= 3 ;
	return JVS_OK ;
}

/* Analog outputs: two bytes for each. The count's own byte isn't stepped over. */
int walk_analog_out( JVS_WALK *w )
{
	Uint8 n ;

	if( *w->report != JVS_OK ) return *w->report ;
	NEXT_REPORT( w ) ;
	NEXT_COMMAND( w ) ;
	n = *w->command ;
	w->command += n * 2 ;
	w->command_bytes -= n * 2 ;
	return JVS_OK ;
}

/* by command; 0 for one that isn't known */
JVS_STEP nlaJAMMAAckFunctionTable[256] = {
	/* 00 */
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	/* 10 */
	walk_string,
	walk_one_byte,
	walk_one_byte,
	walk_one_byte,
	/* 14 */
	walk_string,
	walk_main_id,
	0,
	0,
	/* 18 */
	0, 0, 0, 0,
	/* 1C */
	0, 0, 0, 0,
	/* 20 */
	walk_switches,
	walk_channels,
	walk_channels,
	walk_channels,
	/* 24 */
	walk_one_byte,
	walk_screen,
	0,
	0,
	/* 28 */
	0, 0, 0, 0,
	/* 2C */
	0,
	0,
	walk_hopper,
	0,
	/* 30 */
	walk_coin_change,
	walk_coin_change,
	walk_bytes_sent,
	walk_analog_out,
	/* 34 */
	walk_bytes_sent,
	walk_coin_change,
	walk_coin_change,
	0,
	/* 38 */
	0, 0, 0, 0,
	/* 3C */
	0, 0, 0, 0,
	/* 40 */
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	/* 50 */
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	/* 60 */
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	/* 70 */
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	/* 80 */
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	/* 90 */
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	/* A0 */
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	/* B0 */
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	/* C0 */
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	/* D0 */
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	/* E0 */
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	/* F0 */
	walk_reset,
	walk_code_only,
	walk_no_report,
	0,
	/* F4 */
	0, 0, 0, 0,
	/* F8 */
	0, 0, 0, 0,
	/* FC */
	0, 0, 0, 0,
};
