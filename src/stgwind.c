/* The wind: each stage's strength and heading, moved each frame and kept for the frames before, so that
   what is farther gets it later, and the air a burst throws out. */
#include "types.h"
#include "sega.h"
#include "matrix.h"
#include "gamenow.h"
#include "stg_id.h"
#include "stg.h"
#include "wind.h"
#include "stgnow.h"
#include "angle.h"

/* wave_get's shapes */
#define WAVE_NONE		0
#define WAVE_COS		1
#define WAVE_LINE		2		/* up and down in straight lines */
#define WAVE_SIN_ABS	3
#define WAVE_COS_ABS	4
#define WAVE_COS_HALF	5		/* up to the whole in the first half, nothing for the second */
#define WAVE_SQUARE		6

/* a stage's wind: what WIND_WORK starts from */
typedef struct WIND_SET {
	Float	base;				/* 0x00 */
	Uint8	kind;				/* 0x04: the gusts' shape (WAVE_) */
	Float	amp;				/* 0x08 */
	Sint16	time;				/* 0x0C */
	Float	amp_rnd;			/* 0x10 */
	Sint16	time_rnd;			/* 0x14 */
	Uint8	kind2;				/* 0x16 */
	Float	amp2;				/* 0x18 */
	Sint16	time2;				/* 0x1C */
	Uint16	rx, ry;				/* 0x1E */
	Uint16	rx_amp;				/* 0x22 */
	Sint16	rx_time;			/* 0x24 */
	Uint16	ry_amp;				/* 0x26 */
	Sint16	ry_time;			/* 0x28 */
	Sint16	stop, stop_rnd;		/* 0x2A */
} WIND_SET;

static WIND_SET wind_set[] = {
	{ 0.0f, WAVE_NONE, 0.0f, 0, 0.0f, 0, WAVE_NONE, 0.0f, 0, 0, 0, 0, 0, 0, 0, 0, 0 },	/* none */
	{ 0.0f, WAVE_COS, 0.03f, 15, 0.01f, 5, WAVE_COS_ABS, 0.02f, 3, 0, DEG( 270 ), 0, 0, 0, 0, 0, 0 },	/* the blizzard */
	{ 0.0f, WAVE_COS, 0.02f, 30, 0.01f, 100, WAVE_NONE, 0.0f, 0, 0, DEG( 30 ), 0, 0, 0, 0, 0, 0 },	/* the aerial garden */
	{ 0.01f, WAVE_COS, 0.0f, 0, 0.005f, 10, WAVE_COS, 0.01f, 180, 0, 0, DEG( 60 ), 17, 0, 0, 0, 0 },	/* the hills */
	{ -0.03f, WAVE_SQUARE, 0.05f, 200, 0.02f, 100, WAVE_COS, 0.01f, 10, DEG( 90 ), 0, DEG( 90 ), 8, DEG( 180 ), 10, 0, 0 },	/* the danger zones */
	{ 0.005f, WAVE_COS, 0.005f, 200, 0.005f, 60, WAVE_COS, 0.005f, 20, DEG( 180 ), 0, DEG( 50 ), 50, DEG( 40 ), 120, 0, 0 },	/* the operas */
} ;

/* WIND_WORK.state */
#define WIND_STOP	0			/* a calm; nothing sets it */
#define WIND_BLOW	1

#define BLOW_MAX	0.3f		/* the strongest a burst's air gets */
#define BLOW_TIME	30			/* the frames it lasts: it grows, in quick gusts, */
#define BLOW_END	10			/* and dies down in the last of them */

#define WIND_REC	32		/* the wind of the frames before: what is farther gets it later */

WIND_WORK wind_work ;
static VECTOR wind_rec[WIND_REC] ;
static Sint32 wind_no ;
static Sint32 blow_time ;
static Float blow ;
static Sint32 wind_room ;
static Sint32 unk_0C26ABB8 ;		/* never used */
static Float unk_0C26ABBC ;			/* read, never set */

static Float wave_get( Uint8 kind, Float amp, Sint16 cnt, Sint16 max ) ;
static void blow_main( void ) ;
static void blow_get( VECTOR *pos, VECTOR *v ) ;

/* begin the stage's wind: its row of wind_set, and none in the frames before */
void wind_init( void )
{
	WIND_SET *p ;
	WIND_WORK *w ;
	VECTOR *v ;
	Sint32 i, stg ;

	stg = stg_no[stg_bank] ;
	if( stg == STG_BLIZZARD ) p = &wind_set[1] ;
	else if( stg == STG_AERIAL_GARDEN ) p = &wind_set[2] ;
	else if( stg == STG_DRAGON_HILLS ) p = &wind_set[3] ;
	else if( stg == STG_DANGER_ZONE2 || stg == STG_DANGER_ZONE ) p = &wind_set[4] ;
	else if( stg == STG_OPERA || stg == STG_OPERA2 ) p = &wind_set[5] ;
	else p = &wind_set[0] ;
	if( stg == STG_DANGER_ZONE2 || stg == STG_DANGER_ZONE ) wind_room = 1 ;
	else wind_room = 0 ;

	w = &wind_work ;
	w->state = WIND_BLOW ;
	w->base = p->base ;
	w->kind = p->kind ;
	w->time = p->time ;
	w->time_rnd = p->time_rnd ;
	w->max = w->time + nlRand() % w->time_rnd ;
	w->cnt = 0 ;
	w->amp_lo = p->amp ;
	w->amp_rnd = p->amp_rnd ;
	w->amp = w->amp_lo + w->amp_rnd * nlRandom() ;
	w->kind2 = p->kind2 ;
	w->max2 = p->time2 ;
	w->cnt2 = 0 ;
	w->amp2 = p->amp2 ;
	w->rx = p->rx ;
	w->ry = p->ry ;
	w->rx_amp = p->rx_amp ;
	w->rx_cnt = 0 ;
	w->rx_max = p->rx_time ;
	w->ry_amp = p->ry_amp ;
	w->ry_cnt = 0 ;
	w->ry_max = p->ry_time ;
	w->stop_cnt = 0 ;
	w->stop = p->stop ;
	w->stop_rnd = p->stop_rnd ;
	w->stop_max = w->stop + nlRand() % w->stop_rnd ;
	v = wind_rec ;
	for( i = 0 ; i < WIND_REC ; i ++ ) {
		v->x = 0.0f ;
		v->y = 0.0f ;
		v->z = 0.0f ;
		v ++ ;
	}
	wind_no = 0 ;
	blow_time = 0 ;
	blow = 0.0f ;
}

#pragma inline( swing_get )

/* the wind of a frame: its strength from the two waves, its way from the two swings, put in wind_rec */
void wind_main( void )
{
	WIND_WORK *w ;
	VECTOR *v ;
	Float len ;
	Sint32 rx, ry ;

	w = &wind_work ;
	if( game_hold == 1 ) return ;
	switch( w->state ) {
	case WIND_STOP:
		w->stop_cnt ++ ;
		if( w->stop_cnt >= w->stop_max ) {
			w->stop_cnt = 0 ;
			w->stop_max = w->stop + nlRand() % w->stop_rnd ;
		}
		v = &wind_rec[wind_no] ;
		v->x = 0.0f ;
		v->y = 0.0f ;
		v->z = 0.0f ;
		wind_no = ( wind_no + 1 ) & ( WIND_REC - 1 ) ;
		break ;
	case WIND_BLOW:
		len = w->base + wave_get( w->kind, w->amp, w->cnt, w->max ) + wave_get( w->kind2, w->amp2, w->cnt2, w->max2 ) ;
		if( len < 0.0f ) len = 0.0f ;
		w->cnt ++ ;
		if( w->cnt >= w->max ) {
			w->cnt = 0 ;
			w->max = w->time + nlRand() % w->time_rnd ;
			w->amp = w->amp_lo + w->amp_rnd * nlRandom() ;
		}
		w->cnt2 ++ ;
		if( w->cnt2 >= w->max2 ) w->cnt2 = 0 ;
		rx = w->rx + swing_get( w->rx_amp, w->rx_cnt, w->rx_max ) ;
		ry = w->ry + swing_get( w->ry_amp, w->ry_cnt, w->ry_max ) ;
		w->rx_cnt ++ ;
		if( w->rx_cnt >= w->rx_max ) w->rx_cnt = 0 ;
		w->ry_cnt ++ ;
		if( w->ry_cnt >= w->ry_max ) w->ry_cnt = 0 ;
		v = &wind_rec[wind_no] ;
		v->x = len * nlSin( ry ) * nlCos( rx ) ;
		v->y = len * nlSin( rx ) ;
		v->z = len * nlCos( ry ) * nlCos( rx ) ;
		wind_no = ( wind_no + 1 ) & ( WIND_REC - 1 ) ;
		break ;
	}
	blow_main() ;
	if( wind_room ) ;		/* nothing left of what the four rooms had here */
}

/* a gust's strength cnt frames into its max, by its shape */
static Float wave_get( Uint8 kind, Float amp, Sint16 cnt, Sint16 max )
{
	Uint32 ang ;
	Sint16 half ;

	if( max == 0 ) return 0.0f ;
	switch( kind ) {
	case WAVE_NONE:
		amp = 0.0f ;		/* and on through the next, which leaves it 0 */
	case WAVE_COS:
		amp *= ( fsca_cos( 0x10000 / max * cnt + 0x8000 ) + 1.0f ) * 0.5f ;
		break ;
	case WAVE_COS_HALF:
		ang = ( Uint16 )( 0x10000 / max * cnt + 0x8000 ) ;
		if( ( Sint32 )ang < 0x8000 ) amp = 0.0f ;
		else amp *= ( fsca_cos( ang ) + 1.0f ) * 0.5f ;
		break ;
	case WAVE_LINE:
		half = max / 2 ;
		if( half ) {
			if( cnt >= half ) cnt = max - cnt - 1 ;
			amp *= ( Float )cnt / half ;
		}
		break ;
	case WAVE_SIN_ABS:
		amp *= _builtin_fabsf( fsca_sin( 0x10000 / max * cnt ) ) ;
		break ;
	case WAVE_COS_ABS:
		amp *= 1.0f - _builtin_fabsf( fsca_cos( 0x10000 / max * cnt ) ) ;
		break ;
	case WAVE_SQUARE:
		if( cnt > max / 2 ) amp = 0.0f ;
		break ;
	}
	return amp ;
}

/* a swing from half of amp below 0 to half over it and back, in max frames; it goes by a
   Uint32, which the match needs, and which gives the same value back */
Sint32 swing_get( Float amp, Sint32 cnt, Sint32 max )
{
	Sint32 half ;
	Uint32 n ;

	n = 0 ;
	half = max / 2 ;
	if( half ) {
		if( cnt >= half ) cnt = max - cnt - 1 ;
		n = ( ( Float )cnt / half - 0.5f ) * amp ;
	}
	return n ;
}

/* the air at pos: what a burst throws out, and the wind as it was dist frames ago */
void wind_add( VECTOR *v, Sint32 dist, VECTOR *pos )
{
	VECTOR b ;
	VECTOR *p ;

	blow_get( pos, v ) ;
	if( wind_room == 0 || stg02_room_ck( pos->x, pos->z ) ) {
		p = &wind_rec[( wind_no - dist - 1 ) & ( WIND_REC - 1 )] ;
		v->x += p->x ;
		v->y += p->y ;
		v->z += p->z ;
	}
}

/* the air a burst throws out */
static void blow_main( void )
{
	if( blow_on ) blow_time = BLOW_TIME ;
	if( blow_time ) {
		if( blow_time > BLOW_END ) {
			blow = ( 1.0f - ( blow_time - BLOW_END ) * 0.05f ) * BLOW_MAX ;
			blow = wave_get( WAVE_COS, blow, blow_time & 3, 3 ) + 0.05f ;
		}
		else blow = BLOW_MAX * 0.1f * blow_time ;
		blow_time -- ;
	}
	else blow = 0.0f ;
	blow_on = 0 ;
}

/* the speed of a burst's air at pos, away from the burst */
static void blow_get( VECTOR *pos, VECTOR *v )
{
	Float x, y, z, len ;

	if( blow != 0.0f ) {
		x = pos->x - blow_pos.x ;
		y = pos->y - blow_pos.y ;
		z = pos->z - blow_pos.z ;
		len = _builtin_sqrtf( x * x + y * y + z * z ) ;
		if( len == 0.0f ) len = blow ;
		else len = blow / len ;
		v->x = x * len ;
		v->y = y * len ;
		v->z = z * len ;
	}
	else {
		v->x = 0.0f ;
		v->y = 0.0f ;
		v->z = 0.0f ;
	}
}

/* an empty routine; nothing calls it */
void unk_0C097A8C( void )
{
}

/* no wind at pos when it is outside the four rooms; as unk_0C26ABBC stays 0, none in them either. Nothing calls
   it */
void wind_room_cut( VECTOR *pos, VECTOR *v )
{
	if( unk_0C26ABBC == 0.0f || !stg02_room_ck( pos->x, pos->z ) ) {
		v->x = 0.0f ;
		v->y = 0.0f ;
		v->z = 0.0f ;
	}
}
