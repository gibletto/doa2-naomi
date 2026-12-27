/* The stages to stand on and run into: which floor and walls the current one has, how high its floor is
   and what of, the wall nearest to a place or along a line from it, and lines that show them all. */
#include "types.h"
#include "hitmap.h"
#include "sega.h"
#include "matrix.h"
#include "stg_id.h"
#include "gamenow.h"
#include "ground.h"
#include "stg.h"
#include "camera.h"
#include "plwork.h"
#include "stgnow.h"
#include "angle.h"

HIT_FILE *hit_file ;
Float hit_size ;
Float hit_y ;
Float hit_x0, hit_z0 ;
Float hit_x1, hit_z1 ;
Sint32 hit_nx, hit_nz ;
Sint32 hit_line_num ;
Uint16 *hit_cell ;
HIT_POINT *hit_point ;
HIT_LINE *hit_line ;

/* where each side's sNN_dat.bin is loaded */
static Uint32 dat_adr[2] = { 0x0C7A0000, 0x0C920000 } ;

/* the parts of stage 21 below the first: where each one's cells, points and lines are */
#include "stg21_hit.h"

#define HIT_GRID_SET( y, x0, z0, x1, z1, nx, nz ) { \
	hit_size = 0.25F ; \
	hit_y = y ; \
	hit_x0 = x0 ; \
	hit_z0 = z0 ; \
	hit_x1 = x1 ; \
	hit_z1 = z1 ; \
	hit_nx = nx ; \
	hit_nz = nz ; \
}

/* the lists of the stage's file */
#define HIT_FILE_SET( num ) { \
	hit_file = ( HIT_FILE * )dat_adr[stg_bank] ; \
	hit_cell = ( Uint16 * )( hit_file->cell + dat_adr[stg_bank] ) ; \
	hit_line_num = num ; \
	hit_point = ( HIT_POINT * )( hit_file->point + dat_adr[stg_bank] ) ; \
	hit_line = ( HIT_LINE * )( hit_file->line + dat_adr[stg_bank] ) ; \
}

/* the lists of a file with parts, which begins with where each part's are */
#define HIT_PART_SET( part, num ) { \
	Uint32 dat = dat_adr[stg_bank] ; \
	Sint32 *top = ( Sint32 * )dat ; \
	Uint32 adr = top[part] ; \
 \
	adr += dat ; \
	hit_file = ( HIT_FILE * )adr ; \
	hit_cell = ( Uint16 * )( hit_file->cell + adr ) ; \
	hit_line_num = num ; \
	hit_point = ( HIT_POINT * )( hit_file->point + adr ) ; \
	hit_line = ( HIT_LINE * )( hit_file->line + adr ) ; \
}

static void stg00_hit_set( void )
{
	HIT_GRID_SET( -0.517F, -20.25F, -20.25F, 20.75F, 24.0F, 165, 178 ) ;
	HIT_FILE_SET( 64 ) ;
}

static void stg02_hit_set( void )
{
	HIT_GRID_SET( -0.001F, -15.0F, -15.0F, 15.25F, 15.25F, 122, 122 ) ;
	HIT_FILE_SET( 8 ) ;
}

static void stg03_hit_set( void )
{
	HIT_GRID_SET( 0.067F, -33.0F, -33.0F, 33.25F, 33.25F, 266, 266 ) ;
	HIT_FILE_SET( 80 ) ;
}

static void stg05_hit_set( void )
{
	HIT_GRID_SET( -0.04F, -21.5F, -21.5F, 21.75F, 21.75F, 174, 174 ) ;
	HIT_PART_SET( 0, 52 ) ;
}

static void stg05_hit_set2( void )
{
	HIT_GRID_SET( -3.56F, -26.75F, -26.5F, 27.0F, 26.75F, 216, 214 ) ;
	HIT_PART_SET( 1, 72 ) ;
}

static void stg07_hit_set( void )
{
	HIT_GRID_SET( 0.0F, -12.0F, -12.0F, 12.25F, 12.25F, 98, 98 ) ;
	HIT_FILE_SET( 34 ) ;
}

static void stg09_hit_set( void )
{
	HIT_GRID_SET( -0.101F, -15.0F, -15.0F, 15.25F, 15.25F, 122, 122 ) ;
	HIT_FILE_SET( 8 ) ;
}

static void stg10_hit_set( void )
{
	HIT_GRID_SET( 0.0F, -20.0F, -16.0F, 20.25F, 12.0F, 162, 113 ) ;
	HIT_FILE_SET( 114 ) ;
}

static void stg11_hit_set( void )
{
	HIT_GRID_SET( 1.0F, -10.0F, -16.0F, 10.25F, 10.25F, 82, 106 ) ;
	HIT_FILE_SET( 156 ) ;
}

static void stg12_hit_set( void )
{
	HIT_GRID_SET( -0.029F, -13.0F, -13.0F, 13.25F, 13.25F, 106, 106 ) ;
	HIT_FILE_SET( 120 ) ;
}

static void stg13_hit_set( void )
{
	HIT_GRID_SET( -0.1F, -15.0F, -48.0F, 15.25F, 18.25F, 122, 266 ) ;
	HIT_FILE_SET( 161 ) ;
}

static void stg15_hit_set( void )
{
	HIT_GRID_SET( -0.383F, -29.25F, -35.25F, 35.5F, 35.25F, 260, 283 ) ;
	HIT_FILE_SET( 139 ) ;
}

static void stg16_hit_set( void )
{
	HIT_GRID_SET( -0.188F, -19.25F, -16.0F, 16.25F, 16.75F, 143, 132 ) ;
	HIT_FILE_SET( 66 ) ;
}

static void stg18_hit_set( void )
{
	HIT_GRID_SET( -0.299F, -14.25F, -33.75F, 13.0F, 12.75F, 110, 187 ) ;
	HIT_FILE_SET( 70 ) ;
}

static void stg20_hit_set( void )
{
	HIT_GRID_SET( -1.53F, -13.75F, -36.75F, 21.25F, 37.0F, 141, 296 ) ;
	HIT_FILE_SET( 98 ) ;
}

static void stg21_hit_set( void )
{
	HIT_GRID_SET( -0.028F, -8.75F, -15.0F, 10.75F, 7.75F, 79, 92 ) ;
	HIT_FILE_SET( 32 ) ;
}

static void stg24_hit_set( void )
{
	HIT_GRID_SET( 0.0F, -22.75F, -12.25F, 6.5F, 20.25F, 118, 131 ) ;
	HIT_FILE_SET( 95 ) ;
}

static void stg27_hit_set( void )
{
	HIT_GRID_SET( -0.319F, -10.25F, -14.5F, 11.0F, 11.5F, 86, 105 ) ;
	HIT_FILE_SET( 59 ) ;
}

/* stage 21's other parts: the floor, then the walls */
#pragma inline( stg21_floor_set1, stg21_wall_set1, stg21_floor_set2, stg21_wall_set2, stg21_floor_set3, stg21_wall_set3 )
void stg21_floor_set1( void )
{
	HIT_GRID_SET( -4.53F, -30.0F, -14.75F, -3.5F, 5.75F, 107, 83 ) ;
	hit_cell = stg21_hit1[0] ;
}

void stg21_wall_set1( void )
{
	hit_line_num = 31 ;
	hit_point = stg21_hit1[1] ;
	hit_line = stg21_hit1[2] ;
}

void stg21_floor_set2( void )
{
	HIT_GRID_SET( -16.882998F, -27.25F, 1.25F, 11.75F, 16.5F, 157, 62 ) ;
	hit_cell = stg21_hit2[0] ;
}

void stg21_wall_set2( void )
{
	hit_line_num = 75 ;
	hit_point = stg21_hit2[1] ;
	hit_line = stg21_hit2[2] ;
}

void stg21_floor_set3( void )
{
	HIT_GRID_SET( -29.083F, -38.25F, 12.25F, 9.5F, 27.25F, 192, 61 ) ;
	hit_cell = stg21_hit3[0] ;
}

void stg21_wall_set3( void )
{
	hit_line_num = 68 ;
	hit_point = stg21_hit3[1] ;
	hit_line = stg21_hit3[2] ;
}

/* the current stage's floor and walls */
void stg_hit_set( void )
{
	hit_size = 0.1875F ;
	hit_y = -2.0F ;
	switch( STG_NOW ) {
	case STG_WHITE_STORM:
	case STG_SUNSET:
		stg00_hit_set() ;
		break ;
	case STG_DANGER_ZONE2:
		stg02_hit_set() ;
		break ;
	case STG_BLUE_CAVE:
		stg03_hit_set() ;
		stg03_hit_open() ;
		break ;
	case STG_DEATH_VALLEY:
		switch( stg_part ) {
		case 0:
			stg05_hit_set() ;
			break ;
		case 1:
			stg05_hit_set2() ;
			break ;
		}
		break ;
	case STG_UNDULATION:
		stg07_hit_set() ;
		break ;
	case STG_DANGER_ZONE:
		stg09_hit_set() ;
		break ;
	case STG_OPERA:
		stg10_hit_set() ;
		break ;
	case STG_OPERA2:
		stg11_hit_set() ;
		break ;
	case STG_CHURCH:
		stg12_hit_set() ;
		break ;
	case STG_CHURCH2:
		stg13_hit_set() ;
		stg13_hit_change() ;
		break ;
	case STG_FIREFLY:
	case STG_AERIAL_GARDEN:
		stg15_hit_set() ;
		stg15_hit_fix() ;
		break ;
	case STG_WATER_FALL:
	case STG_WATER_FALL_NIGHT:
		stg16_hit_set() ;
		break ;
	case STG_MIYAMA:
		stg18_hit_set() ;
		break ;
	case STG_SPIRAL:
		stg20_hit_set() ;
		break ;
	case STG_DRAGON_HILLS:
		switch( stg_part ) {
		case 0:
			stg21_hit_set() ;
			break ;
		case 1:
			stg21_floor_set1() ;
			stg21_wall_set1() ;
			break ;
		case 2:
			stg21_floor_set2() ;
			stg21_wall_set2() ;
			break ;
		case 3:
			stg21_floor_set3() ;
			stg21_wall_set3() ;
			break ;
		}
		break ;
	case STG_BIO_LAB:
		stg24_hit_set() ;
		break ;
	case STG_WHITE_SNOW:
		stg27_hit_set() ;
		break ;
	default:
		hit_cell = NULL ;
		hit_line = NULL ;
		hit_point = NULL ;
		break ;
	}
}

void stg_hit_end( void )
{
}

/* seen from above: the way from b to a, how far one goes along another, and the square of a length */
#define XZ_SUB( v, a, b ) { \
	( v )->x = ( a )->x - ( b )->x ; \
	( v )->z = ( a )->z - ( b )->z ; \
}
#define XZ_DOT( a, b )	( ( a )->z * ( b )->z + ( a )->x * ( b )->x )
#define XZ_LEN2( v )	XZ_DOT( v, v )

#define HIT_OUT_CK( x, z )	( x < hit_x0 || x > hit_x1 || z < hit_z0 || z > hit_z1 )

/* the height of the floor at a place, between the four corners of its cell */
Float floor_y( Float x, Float z )
{
	Uint16 *c ;
	Sint32 ix, iz ;
	Float fx, u, fz, w ;
	Float y, y00, y01, y10, y11 ;

	if( hit_cell == NULL ) return ( STG_NOW == STG_BIO_LAB2 ) ? 1.95F : 1.0F ;
	if( STG_NOW == STG_DANGER_ZONE2 ) return hit_y + 1.0F ;
	if( HIT_OUT_CK( x, z ) ) return hit_y + 1.0F ;
	if( conte_on == 1 && STG_NOW == STG_MIYAMA && z < -18.0F ) return 1.207F ;
	ix = ( x - hit_x0 ) / hit_size ;
	iz = ( z - hit_z0 ) / hit_size ;
	c = hit_cell + ix * hit_nz + iz ;
	y00 = *c & CELL_HIGH ;
	c++ ;
	y01 = *c & CELL_HIGH ;
	c += hit_nz - 1 ;
	y10 = c[0] & CELL_HIGH ;
	y11 = c[1] & CELL_HIGH ;
	fx = ( x - ix * hit_size - hit_x0 ) / hit_size ;
	u = 1.0F - fx ;
	fz = ( z - iz * hit_size - hit_z0 ) / hit_size ;
	w = 1.0F - fz ;
	y = hit_y + ( u * w * y00 + u * fz * y01 + fx * w * y10 + fx * fz * y11 ) * HIT_UNIT + 1.0F ;
	return y ;
}

Float floor_y_near( Float x, Float z )
{
	Uint16 *c = hit_cell ;
	Sint32 ix, iz ;
	Float y ;

	if( c == NULL ) return 1.0F ;
	if( HIT_OUT_CK( x, z ) ) return hit_y + 1.0F ;
	ix = ( x - hit_x0 ) / hit_size + 0.5F ;
	iz = ( z - hit_z0 ) / hit_size + 0.5F ;
	y = hit_y + ( c[ix * hit_nz + iz] & CELL_HIGH ) * HIT_UNIT + 1.0F ;
	return y ;
}

/* whether a place is inside the three sides of a triangle, by a corner of each and the way it faces */
Sint32 tri_in_ck( Float x, Float z, VECTOR *p, HIT_POINT *n )
{
	Sint32 i ;

	for( i = 3 ; i > 0 ; i-- ) {
		Float dx = x - p->x ;
		Float dz = z - p->z ;

		if( dx * n->x + dz * n->z < 0.0F ) return 0 ;
		p++ ;
		n++ ;
	}
	return 1 ;
}

/* whether a cell's kind is a floor's */
#define FLOOR_CK( kind )	( ( kind ) < HIT_WALL ? 1 : 0 )

/* the way up, for a floor that is level */
#define NORM_UP_SET( p ) { \
	*p++ = 0.0F ; \
	*p++ = 1.0F ; \
	*p = 0.0F ; \
}

#define CELL_Y( c )		( hit_y + ( ( c ) & CELL_HIGH ) * HIT_UNIT )

/* the height, and how the floor slopes there: the cell's own slopes, or evened out with those round it */
Float floor_norm_get( Float x, Float z, VECTOR *n )
{
	Float *p = &n->x ;
	Uint16 *c ;
	Uint16 kind ;
	Sint32 ix, iz ;
	Float fx, u, fz, w ;
	Float y, y00, y01, y10, y11 ;

	if( hit_cell == NULL ) {
		NORM_UP_SET( p ) ;
		if( STG_NOW == STG_BIO_LAB2 ) return 1.95F ;
		return 1.0F ;
	}
	if( STG_NOW == STG_DANGER_ZONE2 ) {
		NORM_UP_SET( p ) ;
		return hit_y + 1.0F ;
	}
	if( HIT_OUT_CK( x, z ) ) {
		NORM_UP_SET( p ) ;
		return hit_y + 1.0F ;
	}
	ix = ( x - hit_x0 ) / hit_size ;
	iz = ( z - hit_z0 ) / hit_size ;
	c = hit_cell + ix * hit_nz + iz ;
	y00 = CELL_Y( *c ) + 1.0F ;
	y01 = CELL_Y( *++c ) + 1.0F ;
	c += hit_nz - 1 ;
	y10 = CELL_Y( c[0] ) + 1.0F ;
	y11 = CELL_Y( c[1] ) + 1.0F ;
	fx = ( x - ix * hit_size - hit_x0 ) / hit_size ;
	u = 1.0F - fx ;
	fz = ( z - iz * hit_size - hit_z0 ) / hit_size ;
	w = 1.0F - fz ;
	kind = HIT_KIND( hit_cell[ix * hit_nz + iz] ) ;
	if( HIT_FLOOR & kind == FLOOR_LEVEL ) {
		NORM_UP_SET( p ) ;
		goto end ;
	}

	if( ix > 0 && hit_nx > ix + 2 && iz > 0 && hit_nz > iz + 2 && FLOOR_CK( kind ) == 1 ) {
		Float a0, a1, b0, b1 ;

		a0 = CELL_Y( hit_cell[( ix - 1 ) * hit_nz + iz] ) - y00 + 1.0F ;
		a1 = CELL_Y( hit_cell[( ix - 1 ) * hit_nz + iz + 1] ) - y01 + 1.0F ;
		b0 = y10 - ( hit_cell[( ix + 2 ) * hit_nz + iz] & CELL_HIGH ) * HIT_UNIT - hit_y - 1.0F ;
		b1 = y11 - ( hit_cell[( ix + 2 ) * hit_nz + iz + 1] & CELL_HIGH ) * HIT_UNIT - hit_y - 1.0F ;
		a0 = ( y00 - y10 + a0 ) * 0.5F ;
		a1 = ( y01 - y11 + a1 ) * 0.5F ;
		b0 = ( y00 - y10 + b0 ) * 0.5F ;
		b1 = ( y01 - y11 + b1 ) * 0.5F ;
		n->x = ( u * a0 + fx * b0 ) * w + ( u * a1 + fx * b1 ) * fz ;

		a0 = CELL_Y( hit_cell[ix * hit_nz + iz - 1] ) - y00 + 1.0F ;
		a1 = CELL_Y( hit_cell[( ix + 1 ) * hit_nz + iz - 1] ) - y10 + 1.0F ;
		b0 = y01 - ( hit_cell[ix * hit_nz + iz + 2] & CELL_HIGH ) * HIT_UNIT - hit_y - 1.0F ;
		b1 = y11 - ( hit_cell[( ix + 1 ) * hit_nz + iz + 2] & CELL_HIGH ) * HIT_UNIT - hit_y - 1.0F ;
		a0 = ( y00 - y01 + a0 ) * 0.5F ;
		b0 = ( y00 - y01 + b0 ) * 0.5F ;
		a1 = ( y10 - y11 + a1 ) * 0.5F ;
		b1 = ( y10 - y11 + b1 ) * 0.5F ;
		n->z = ( w * a0 + fz * b0 ) * u + ( w * a1 + fz * b1 ) * fx ;
		n->y = hit_size ;
	}
	else {
		n->x = ( y00 - y10 ) * w + ( y01 - y11 ) * fz ;
		n->y = hit_size ;
		n->z = ( y00 - y01 ) * u + ( y10 - y11 ) * fx ;
	}
end:
	y = u * w * y00 + u * fz * y01 + fx * w * y10 + fx * fz * y11 ;
	return y ;
}

/* what is looked for when a wall is asked for: STG_LINE.mode */
#define ASK_OUT			0	/* from behind the walls */
#define ASK_IN			1	/* from within them */
#define ASK_CAMERA		2	/* the same, but for the low ones, and less than 0 from behind */
#define ASK_NEAR		3	/* and with them */

static Sint32 wall_near_search( Sint32 *ang, Float *dist, STG_LINE *ask ) ;
static Float wall_line_dist( STG_LINE *ask ) ;
static Sint32 wall_line_get( Sint32 *ang, Float *dist, STG_LINE *ask ) ;

#define CELL_KIND( cell, x, z ) \
	HIT_KIND( cell[( Sint32 )( ( x - hit_x0 ) / hit_size ) * hit_nz + ( Sint32 )( ( z - hit_z0 ) / hit_size )] )

/* the floor at a place, or the wall one who is behind the walls has gone through, how far and which way */
Sint32 stage_hit( Sint32 *ang, Float *dist, Float x, Float z )
{
	STG_LINE ask ;
	Uint16 *cell ;
	Sint32 kind, n ;

	*ang = 0 ;
	*dist = 0.0F ;
	cell = hit_cell ;
	if( cell == NULL ) return 0 ;
	if( x < hit_x0 ) kind = HIT_WALL ;
	else if( x > hit_x1 || z < hit_z0 || z > hit_z1 ) kind = HIT_WALL ;
	else {
		kind = CELL_KIND( cell, x, z ) ;
		if( kind < HIT_WALL ) return kind & HIT_FLOOR ;
	}
	ask.x = x ;
	ask.z = z ;
	ask.mode = ASK_OUT ;
	n = wall_near_search( ang, dist, &ask ) ;
	if( n ) kind = n ;
	else kind &= HIT_FLOOR ;
	return kind ;
}

Sint32 floor_kind( Float x, Float z )
{
	Uint16 *cell = hit_cell ;
	Sint32 kind ;

	if( cell == NULL ) return 0 ;
	if( HIT_OUT_CK( x, z ) ) kind = HIT_WALL ;
	else kind = CELL_KIND( cell, x, z ) ;
	return kind & HIT_FLOOR ;
}

/* the nearest wall to one who is within them, and the way from it */
Sint32 wall_near( Sint32 *ang, Float *dist, Float x, Float z )
{
	STG_LINE ask ;

	*ang = 0 ;
	*dist = 0.0F ;
	ask.x = x ;
	ask.z = z ;
	ask.mode = ASK_IN ;
	return wall_near_search( ang, dist, &ask ) ;
}

static Sint32 wall_near_search( Sint32 *ang, Float *dist, STG_LINE *ask )
{
	HIT_LINE *line, *near ;
	Sint32 i ;
	Float d, min ;

	if( hit_point == NULL || hit_line == NULL ) return 0 ;
	line = hit_line ;
	i = hit_line_num ;
	near = NULL ;
	if( i <= 0 ) return 0 ;
	for( ; i-- ; line++ ) {
		Sint32 mode = ask->mode ;

		if( ( mode == ASK_OUT || mode == ASK_IN ) && ( line->kind < HIT_WALL || line->kind == HIT_NONE ) ) continue ;
		if( mode == ASK_CAMERA && ( line->kind < HIT_WALL || HIT_LOW_CK( line->kind ) ) ) continue ;
		if( mode == ASK_NEAR && ( line->kind < HIT_WALL || line->kind == HIT_NONE ) ) continue ;
		ask->line = line ;
		d = wall_line_dist( ask ) ;
		if( near == NULL || d < min ) {
			min = d ;
			near = line ;
		}
		else if( min == d ) {
			if( near->kind < line->kind ) near = line ;
		}
	}
	if( near == NULL ) return 0 ;
	ask->line = near ;
	return wall_line_get( ang, dist, ask ) ;
}

/* the square of how far it is to a wall. One seen past its end is a little further than one that faces */
static Float wall_line_dist( STG_LINE *ask )
{
	HIT_LINE *volatile line = ask->line ;	/* not read */
	HIT_POINT *p0 = &hit_point[ask->line->from] ;
	HIT_POINT *p1 = &hit_point[ask->line->to] ;
	VECTOR v, d ;
	Float dot, r ;
	Sint32 ang ;

	XZ_SUB( &v, ask, p0 ) ;
	XZ_SUB( &d, p1, p0 ) ;
	dot = XZ_DOT( &v, &d ) ;
	if( dot <= 0.0F ) return XZ_LEN2( &v ) - dot * 0.0001F ;
	XZ_SUB( &v, ask, p1 ) ;
	dot = XZ_DOT( &v, &d ) ;
	if( dot >= 0.0F ) return XZ_LEN2( &v ) + dot * 0.0001F ;
	ang = fatan2( d.x, d.z ) ;
	r = -( fsca_sin( ang ) * v.z ) + fsca_cos( ang ) * v.x ;
	return r * r ;
}

/* the way across a wall, on the side n is on */
#define WALL_SIDE( out, d, n ) { \
	VECTOR t ; \
 \
	t.z = ( d )->x ; \
	t.x = -( d )->z ; \
	if( XZ_DOT( &t, n ) < 0.0F ) { \
		t.z = -t.z ; \
		t.x = -t.x ; \
	} \
	( out )->x = t.x ; \
	( out )->y = 0.0F ; \
	( out )->z = t.z ; \
}

/* the way from a wall to the place, and how far; from ASK_CAMERA on, the way in and less than 0 behind it */
static Sint32 wall_line_get( Sint32 *ang, Float *dist, STG_LINE *ask )
{
	HIT_LINE *volatile line = ask->line ;	/* not read */
	HIT_POINT *p0 = &hit_point[ask->line->from] ;
	HIT_POINT *p1 = &hit_point[ask->line->to] ;
	VECTOR v, d, n, side ;
	Float x, z ;

	XZ_SUB( &v, ask, p0 ) ;
	XZ_SUB( &d, p1, p0 ) ;
	n.x = fsca_sin( ask->line->ang ) ;
	n.y = 0.0F ;
	n.z = fsca_cos( ask->line->ang ) ;
	if( ask->mode ) {
		n.z = -n.z ;
		n.x = -n.x ;
	}
	WALL_SIDE( &side, &d, &n ) ;
	z = v.z ;
	x = v.x ;
	if( ask->mode < ASK_CAMERA && z * side.z + x * side.x <= 0.0F ) return 0 ;
	if( z * d.z + x * d.x <= 0.0F ) {
		*ang = fatan2( x, z ) ;
		z = v.z ;
		x = v.x ;
		*dist = sqrt( z * z + x * x ) ;
		if( ask->mode >= ASK_CAMERA ) {
			if( XZ_DOT( &v, &side ) <= 0.0F ) {
				*dist = -*dist ;
				*ang = ( *ang + 0x8000 ) & 0xFFFF ;
			}
		}
		return ask->line->kind ;
	}
	XZ_SUB( &v, ask, p1 ) ;
	if( XZ_DOT( &v, &d ) >= 0.0F ) {
		*ang = fatan2( v.x, v.z ) ;
		z = v.z ;
		x = v.x ;
		*dist = sqrt( z * z + x * x ) ;
		if( ask->mode >= ASK_CAMERA ) {
			if( XZ_DOT( &v, &side ) <= 0.0F ) {
				*dist = -*dist ;
				*ang = ( *ang + 0x8000 ) & 0xFFFF ;
			}
		}
		return ask->line->kind ;
	}
	{
		VECTOR way ;

		WALL_SIDE( &way, &d, &n ) ;
		*ang = fatan2( way.x, way.z ) ;
		*dist = fsca_cos( *ang ) * v.z + fsca_sin( *ang ) * v.x ;
	}
	return ask->line->kind ;
}

#define ANG_ABS( a )	fabs( ( Float )ANG_SIGN( a ) )

/* the breakable wall nearest to the angle dir from (x, z), within range of dir and no further off than len; -1 for none */
Sint32 wall_search( Sint32 *ang, Float *dist, Float x, Float z, Sint32 dir, Sint32 range, Float len )
{
	Sint32 no = -1 ;
	Sint32 near_ang = 0 ;
	Float near_dist = 0.0F ;
	Sint32 num = stg_wall_max() ;
	Sint32 i, way ;
	Float d ;
	WIN_HIT win ;
	VECTOR v, r ;

	for( i = 0 ; i < num ; i++ ) {
		if( stg_wall_broken( i ) ) continue ;
		stg_wall_get( i, &win ) ;
		v.x = win.pos.x - x ;
		v.z = win.pos.z - z ;
		way = fatan2( v.x, v.z ) ;
		d = sqrt( XZ_LEN2( &v ) ) ;
		r.x = fsca_sin( way ) * win.rx * 0.5F ;
		r.z = fsca_cos( way ) * win.rz * 0.5F ;
		d -= sqrt( XZ_LEN2( &r ) ) ;
		if( d > len ) continue ;
		if( ANG_ABS( way - dir ) > range + 4368.6F / d ) continue ;		/* 24 degrees more at 1 */
		if( no == -1 || ANG_ABS( near_ang - dir ) > ANG_ABS( way - dir ) ) {
			no = i ;
			near_ang = way ;
			near_dist = d ;
		}
	}
	*ang = near_ang & 0xFFFF ;
	*dist = near_dist ;
	return no ;
}

/* the first breakable wall whose middle is within 2 of (x, z); -1 for none */
Sint32 stg_wall_near( Float x, Float z )
{
	Sint32 no = -1 ;
	Sint32 num = stg_wall_max() ;
	Sint32 i ;
	WIN_HIT win ;
	VECTOR v ;
	Float d ;
	Float near = 4.0F ;		/* the square of 2 */

	for( i = 0 ; i < num ; i++ ) {
		if( stg_wall_broken( i ) ) continue ;
		stg_wall_get( i, &win ) ;
		v.x = win.pos.x - x ;
		v.z = win.pos.z - z ;
		d = XZ_LEN2( &v ) ;
		if( d < near ) {
			no = i ;
			break ;
		}
	}
	return no ;
}

/* how far a player at pos has come into the breakable wall no, and the way to its middle. The wall is taken for an oval
   that gets smaller the lower the player is */
Sint32 stg_wall_push( Sint32 *ang, Float *dist, VECTOR *pos, Sint32 no )
{
	Sint32 kind = 0 ;
	WIN_HIT win ;
	VECTOR v, r ;
	Float rate, len ;

	*ang = 0 ;
	*dist = 0.0F ;
	if( stg_wall_broken( no ) == 0 ) {
		stg_wall_get( no, &win ) ;
		v.y = pos->y - win.pos.y ;
		if( v.y > win.height ) return 0 ;
		rate = ( pos->y - 2.0F ) * 0.125F ;
		if( 0.0F < win.pos.x ) win.pos.x -= rate ;
		else win.pos.x += rate ;
		rate = ( pos->y + 6.0F ) * 0.125F ;
		win.rx *= rate ;
		win.rz *= rate ;
		v.x = win.pos.x - pos->x ;
		v.z = win.pos.z - pos->z ;
		r.x = v.x / win.rx ;
		r.z = v.z / win.rz ;
		len = XZ_LEN2( &r ) ;
		if( len < 1.0F ) {
			len = sqrt( len ) ;
			r.x = v.x * ( 1.0F - len ) / len ;
			r.z = v.z * ( 1.0F - len ) / len ;
			*dist = sqrt( XZ_LEN2( &r ) ) ;
			*ang = fatan2( r.x, r.z ) ;
			kind = ( STG_NOW == STG_CHURCH2 ) ? STG_BREAK_HIGH : STG_SOLID_HIGH ;
		}
	}
	return kind ;
}

/* the breakable wall nearest to (x, z) along the angle ang, and in dist how far it is; -1 for none */
Sint32 stg_wall_dist_get( Float *dist, Float x, Float z, Sint32 ang )
{
	Sint32 no = -1 ;
	Sint32 num, i, way ;
	Float rate, s, c, d ;
	WIN_HIT win ;
	VECTOR v, r, w ;

	*dist = 0.0F ;
	num = stg_wall_max() ;
	for( i = 0 ; i < num ; i++ ) {
		if( stg_wall_broken( i ) ) continue ;
		stg_wall_get( i, &win ) ;
		v.x = win.pos.x - x ;
		v.z = win.pos.z - z ;
		if( win.rx != win.rz ) rate = win.rx / win.rz ;
		else rate = 1.0F ;
		if( 1.0F != rate ) {
			v.z *= rate ;
			w.x = fsca_sin( ang ) ;
			w.z = fsca_cos( ang ) * rate ;
			way = fatan2( w.x, w.z ) ;
		}
		else way = ang ;
		s = fsca_sin( way ) ;
		c = fsca_cos( way ) ;
		r.z = c * v.z + s * v.x ;
		r.x = -( s * v.z ) + c * v.x ;
		if( 0.0F < r.z && ( r.x < 0.0F ? -r.x : r.x ) <= win.rx ) {
			Float rx = win.rx ;
			Float side = r.x ;

			d = r.z - sqrt( rx * rx - side * side ) ;
			if( 1.0F != rate ) {
				Float dx = fsca_sin( way ) * d ;
				Float dz = fsca_cos( way ) * d / rate ;

				d = sqrt( dx * dx + dz * dz ) ;
			}
			if( no == -1 || d < *dist ) {
				*dist = d ;
				no = i ;
			}
		}
	}
	return no ;
}

/* STG_LINE.mode of the next three */
#define ASK_ALL			0
#define ASK_HIGH		1	/* not the low ones */

static Sint32 wall_line_search( Float *dist, Sint32 *ang, STG_LINE *ask ) ;
static Sint32 wall_line_cross( Float *dist, Sint32 *ang, STG_LINE *ask ) ;
static Sint32 wall_line_range( STG_FIND *find, STG_RANGE *range, STG_LINE *ask ) ;

/* how far the nearest wall along a way is */
Sint32 wall_dist_get( Float *dist, Float x, Float z, Sint32 ang )
{
	STG_LINE ask ;
	Sint32 dmy ;

	ask.x = x ;
	ask.z = z ;
	ask.ang = ang ;
	ask.mode = ASK_ALL ;
	return wall_line_search( dist, &dmy, &ask ) ;
}

/* the same without the low walls, which the camera sees over, but with those that stop nothing (HIT_NONE) */
Sint32 wall_dist_ang_get( Float *dist, Float x, Float z, Sint32 ang )
{
	STG_LINE ask ;
	Sint32 dmy ;

	ask.x = x ;
	ask.z = z ;
	ask.ang = ang ;
	ask.mode = ASK_HIGH ;
	return wall_line_search( dist, &dmy, &ask ) ;
}

/* how far the nearest wall along a way is, and how far that way is from straight across it */
Sint32 wall_dist_side_get( Float *dist, Sint32 *side, Float x, Float z, Sint32 ang )
{
	STG_LINE ask ;

	ask.x = x ;
	ask.z = z ;
	ask.ang = ang ;
	ask.mode = ASK_ALL ;
	return wall_line_search( dist, side, &ask ) ;
}

/* the nearest wall that the line of ask meets: its kind, 0 for none */
static Sint32 wall_line_search( Float *dist, Sint32 *ang, STG_LINE *ask )
{
	HIT_LINE *line, *near ;
	Sint32 i ;
	Float d, min ;
	Sint32 a, near_ang ;

	*dist = 0.0F ;
	if( hit_point == NULL || hit_line == NULL ) return 0 ;
	line = hit_line ;
	i = hit_line_num ;
	near = NULL ;
	if( i <= 0 ) return 0 ;
	for( ; i-- ; line++ ) {
		Sint32 mode = ask->mode ;

		if( mode == ASK_ALL && ( line->kind < HIT_WALL || line->kind == HIT_NONE ) ) continue ;
		if( mode == ASK_HIGH && ( line->kind < HIT_WALL || HIT_LOW_CK( line->kind ) ) ) continue ;
		ask->line = line ;
		if( wall_line_cross( &d, &a, ask ) == 1 && 0.0F < d && ( near == NULL || d < min ) ) {
			min = d ;
			near = line ;
			near_ang = a ;
		}
	}
	if( near == NULL ) return 0 ;
	*dist = min ;
	*ang = near_ang ;
	return near->kind ;
}

/* where a line from a place meets a wall */
static Sint32 wall_line_cross( Float *dist, Sint32 *ang, STG_LINE *ask )
{
	HIT_LINE *volatile line = ask->line ;	/* not read */
	HIT_POINT *p0 = &hit_point[ask->line->from] ;
	HIT_POINT *p1 = &hit_point[ask->line->to] ;
	VECTOR v0, v1, r0, r1, d ;
	Float s, c ;
	Sint32 way ;

	v0.x = p0->x - ask->x ;
	v0.z = p0->z - ask->z ;
	v1.x = p1->x - ask->x ;
	v1.z = p1->z - ask->z ;
	way = ask->ang ;		/* used once; forced */
	c = fsca_cos( way ) ;
	s = fsca_sin( ask->ang ) ;
	r0.x = -( s * v0.z ) + c * v0.x ;
	r1.x = -( s * v1.z ) + c * v1.x ;
	if( !( ( 0.0F <= r0.x ) ^ ( 0.0F <= r1.x ) ) ) return 0 ;
	r0.z = c * v0.z + s * v0.x ;
	r1.z = c * v1.z + s * v1.x ;
	*dist = ( r0.z * r1.x - r1.z * r0.x ) / ( r1.x - r0.x ) ;
	d.x = r1.z - r0.z ;
	d.z = -r1.x + r0.x ;
	if( 0.0F > d.z ) {
		d.x = -d.x ;
		d.z = -d.z ;
	}
	*ang = fatan2( d.x, d.z ) ;
	return 1 ;
}

/* the walls within a distance and an angle of a line: the nearest place, or the one that is nearest to
   the line, or that faces it best, by line->mode; and nothing may be before it */
Sint32 stg_search( STG_FIND *find, STG_RANGE *range, STG_LINE *line )
{
	HIT_LINE *l, *near ;
	Sint32 i, kind ;
	STG_FIND best, now ;

	find->dist = 0.0F ;
	find->ang = 0 ;
	find->side = 0 ;
	if( hit_point == NULL || hit_line == NULL ) return 0 ;
	if( 0.0F >= range->dist || range->ang_min < 0 || range->ang_max < 0 ) return 0 ;
	l = hit_line ;
	i = hit_line_num ;
	near = NULL ;
	if( i <= 0 ) return 0 ;
	switch( line->mode ) {
	case FIND_NEAR:
		for( ; i-- ; l++ ) {
			kind = l->kind ;
			if( kind < HIT_WALL || kind == HIT_NONE ) continue ;
			line->line = l ;
			if( wall_line_range( &now, range, line ) != 1 ) continue ;
			if( near == NULL || best.dist > now.dist ) {
				near = l ;
				best = now ;
			}
		}
		break ;
	case FIND_ANG:
		for( ; i-- ; l++ ) {
			kind = l->kind ;
			if( kind < HIT_WALL || kind == HIT_NONE ) continue ;
			line->line = l ;
			if( wall_line_range( &now, range, line ) != 1 ) continue ;
			if( near == NULL || ANG_ABS( best.ang - line->ang ) > ANG_ABS( now.ang - line->ang ) ) {
				near = l ;
				best = now ;
			}
		}
		break ;
	case FIND_SIDE:
		for( ; i-- ; l++ ) {
			kind = l->kind ;
			if( kind < HIT_WALL || kind == HIT_NONE ) continue ;
			line->line = l ;
			if( wall_line_range( &now, range, line ) != 1 ) continue ;
			if( near == NULL || ANG_ABS( best.side ) > ANG_ABS( now.side ) ) {
				near = l ;
				best = now ;
			}
		}
		break ;
	case FIND_STOP:
		for( ; i-- ; l++ ) {
			if( wall_stop_ck( l->kind ) != 1 ) continue ;
			line->line = l ;
			if( wall_line_range( &now, range, line ) != 1 ) continue ;
			if( near == NULL || ANG_ABS( best.ang - line->ang ) > ANG_ABS( now.ang - line->ang ) ) {
				near = l ;
				best = now ;
			}
		}
		break ;
	}
	if( near == NULL ) return 0 ;
	if( line->mode < FIND_STOP ) {
		HIT_LINE *first ;
		Float min, d ;
		Sint32 a ;

		l = hit_line ;
		first = near ;
		min = best.dist - 0.001F ;
		for( i = hit_line_num ; i-- ; l++ ) {
			kind = l->kind ;
			if( kind >= HIT_WALL && kind != HIT_NONE ) {
				line->ang = best.ang ;
				line->line = l ;
				if( wall_line_cross( &d, &a, line ) == 1 && 0.0F < d && d < min ) {
					min = d ;
					first = l ;
				}
			}
		}
		if( first != near ) return 0 ;
	}
	*find = best ;
	find->ang &= 0xFFFF ;
	return near->kind ;
}

/* the place on a wall that is within the range, nearest to the line (FIND_ANG) or to the asker: the wall is cut to the
   circle of range->dist, then to ang_max either side of straight on, then to ang_min either side of the line, which may
   leave a hole in its middle; 0 if nothing of it is left */
static Sint32 wall_line_range( STG_FIND *find, STG_RANGE *range, STG_LINE *ask )
{
	Sint32 hole = 0 ;
	HIT_LINE *volatile line ;	/* not read */
	HIT_POINT *p0 = &hit_point[( line = ask->line )->from] ;
	HIT_POINT *p1 = &hit_point[ask->line->to] ;
	Float dx, dz, s, c, x, z, pz ;
	Float high, r, at ;
	Float lo, hi ;			/* the part of the wall that is left, along it */
	Float hole_lo, hole_hi ;	/* and what is cut out of its middle */
	Sint32 ang, a ;

	dx = p1->x - p0->x ;
	dz = p1->z ;
	dz -= p0->z ;
	ang = fatan2( dx, dz ) ;
	lo = 0.0F ;
	hi = sqrt( dx * dx + dz * dz ) ;
	a = ( ang - ask->line->ang ) & 0xFFFF ;
	if( a >= 0x8000 ) {
		ang = ( ang + 0x8000 ) & 0xFFFF ;
		lo = -hi ;
		hi = 0.0F ;
	}
	c = fsca_cos( ang ) ;
	s = fsca_sin( ang ) ;
	x = ask->x - p0->x ;
	pz = ask->z ;
	z = pz - p0->z ;
	high = c * x - s * z ;
	if( high <= 0.0F || high > range->dist ) return 0 ;
	at = z * c + s * x ;
	lo -= at ;
	hi -= at ;
	r = sqrt( range->dist * range->dist - high * high ) ;
	if( hi > r ) hi = r ;
	if( lo < -r ) lo = -r ;
	if( lo > hi ) return 0 ;
	if( range->ang_max < 0x4000 ) {
		r = high * nlTan( range->ang_max ) ;
		if( hi > r ) hi = r ;
		if( lo < -r ) lo = -r ;
		if( lo > hi ) return 0 ;
	}
	if( range->ang_min < 0x8000 ) {
		a = ( ask->ang - ang ) & 0xFFFF ;
		if( a > 0x8000 ) {
			Sint32 b ;

			b = ( range->ang_min + a ) & 0xFFFF ;
			if( b > 0x8000 ) {
				if( hi > ( r = high * nlTan( b + 0x4000 ) ) ) hi = r ;
			}
			b = ( a - range->ang_min ) & 0xFFFF ;
			if( b > 0x8000 ) {
				if( lo < ( r = high * nlTan( b + 0x4000 ) ) ) lo = r ;
			}
			if( lo > hi ) return 0 ;
		}
		else {
			Sint32 hi_out = 0 ;
			Sint32 lo_out = 0 ;
			Sint32 b0, b1 ;

			b0 = ( range->ang_min + a ) & 0xFFFF ;
			b1 = ( a - range->ang_min ) & 0xFFFF ;
			if( b0 > 0x8000 ) {
				hole_lo = high * nlTan( b0 - 0x4000 ) ;
				if( lo > hole_lo ) lo_out = 1 ;
			}
			else lo_out = 1 ;
			if( b1 > 0x8000 ) {
				hole_hi = high * nlTan( b1 - 0x4000 ) ;
				if( hole_hi > hi ) hi_out = 1 ;
			}
			else hi_out = 1 ;
			if( lo_out == 1 && hi_out == 1 ) return 0 ;
			if( lo_out == 0 && hi_out == 0 ) hole = 1 ;
			else if( lo_out == 1 ) lo = hole_hi ;
			else hi = hole_lo ;
		}
	}
	if( ask->mode == FIND_ANG ) {
		a = ( ask->ang - ang ) & 0xFFFF ;
		if( a > 0x8000 ) {
			r = high * nlTan( a - 0x4000 ) ;
			if( hole == 1 ) {
				if( ( lo <= r && r <= hole_lo ) || ( hole_hi <= r && r <= hi ) ) at = r ;
				else if( r > hole_lo && hole_hi > r ) {
					at = ( r - hole_lo < hole_hi - r ) ? hole_lo : hole_hi ;
				}
				else if( lo > r ) at = lo ;
				else at = hi ;
			}
			else {
				if( lo <= r && r <= hi ) at = r ;
				else if( lo > r ) at = lo ;
				else at = hi ;
			}
		}
		else if( a < 0x4000 ) at = hi ;
		else at = lo ;
	}
	else {
		if( 0.0F >= lo && 0.0F <= hi ) at = 0.0F ;
		else if( ( lo < 0.0F ? -lo : lo ) < ( hi < 0.0F ? -hi : hi ) ) at = lo ;
		else at = hi ;
	}
	find->dist = sqrt( at * at + high * high ) ;
	find->side = fatan2( at, high ) ;
	ang += find->side ;
	find->ang = ang - 0x4000 ;
	return 1 ;
}

/* the nearest wall to the camera */
Sint32 wall_near_xz( Sint32 *ang, Float *dist, Float x, Float z )
{
	STG_LINE ask ;

	*ang = 0 ;
	*dist = 0.0F ;
	ask.x = x ;
	ask.z = z ;
	ask.mode = ASK_CAMERA ;
	return wall_near_search( ang, dist, &ask ) ;
}

Sint32 wall_near_get( Sint32 *ang, Float *dist, Float x, Float z )
{
	STG_LINE ask ;

	*ang = 0 ;
	*dist = 0.0F ;
	ask.x = x ;
	ask.z = z ;
	ask.mode = ASK_NEAR ;
	return wall_near_search( ang, dist, &ask ) ;
}

/* the colour a kind of wall is shown in */
#define HIT_COLOR_SET( color, kind ) { \
	switch( kind ) { \
	case FLOOR_LEVEL: \
		*( color ) = 0xFF3F9FFF ; \
		break ; \
	case FLOOR_WET: \
		*( color ) = 0xFFFF3FFF ; \
		break ; \
	case FLOOR_WET2: \
		*( color ) = 0xFF3FFFFF ; \
		break ; \
	case FLOOR_HURT: \
		*( color ) = 0xFFFF9F3F ; \
		break ; \
	case HIT_WALL: \
		*( color ) = 0xFF9FFF3F ; \
		break ; \
	case HIT_WALL_HIGH: \
		*( color ) = 0xFF3FFF3F ; \
		break ; \
	case STG_SOLID: \
		*( color ) = 0xFFFF9F9F ; \
		break ; \
	case STG_SOLID_HIGH: \
		*( color ) = 0xFFFF3F3F ; \
		break ; \
	case STG_BREAK: \
		*( color ) = 0xFFFFFF9F ; \
		break ; \
	case STG_BREAK_HIGH: \
		*( color ) = 0xFFFFFF3F ; \
		break ; \
	case STG_EDGE: \
		*( color ) = 0xFF3F3FFF ; \
		break ; \
	case STG_POST: \
		*( color ) = 0xFFFF9FFF ; \
		break ; \
	case STG_POST_HIGH: \
		*( color ) = 0xFFFF3FFF ; \
		break ; \
	default: \
		*( color ) = 0xFFFFFFFF ; \
		break ; \
	} \
}

#define PI		3.14159265F
#define RAD( a )	( ( a ) * ( 32768.0F / PI ) )	/* an angle in radians, as the library's */

#define RING_NUM	36		/* the sides of the rings round what breaks */

/* a list of lines as nlMultiLine takes it: the count, the colour, the points and a zero. It is filled
   as words: with a struct for it wall_disp loses its match */
#define RING_SIZE	( 2 + ( RING_NUM + 1 ) * 3 + 1 )
#define LIST_INT( p )	( *( Sint32 * )( p ) )

/* moves the ring to a height */
#define RING_Y_SET( y0 ) { \
	for( j = RING_NUM ; j >= 0 ; j-- ) { \
		*++p = y0 ; \
		p += 2 ; \
	} \
}

#define WALL_LINE_PUT( y0 ) { \
	from.y = y0 ; \
	to.y = y0 ; \
	nlSingleLine( &from, &to, color ) ; \
}

/* shows the walls, by lines at four heights, and rings round what breaks */
void wall_disp( void )
{
	HIT_LINE *line ;
	Sint32 num, i, j ;
	Uint32 color ;
	Float y, y0, y1, y2, y3 ;

	edge_disp() ;
	if( hit_point == NULL ) return ;
	if( hit_line == NULL ) return ;
	y = nlRoundOff( hit_y ) ;
	line = hit_line ;
	num = hit_line_num ;
	nlPushMatrix( 0 ) ;
	nlUnitMatrix() ;
	nlScale( 0.8F, 0.8F, 0.8F ) ;
	mtx_mul( &view_mtx ) ;
	nlLineSetThickness( 3.0F ) ;
	nlLineSetDiv( 48.0F ) ;
	y0 = y + 1.0F ;
	y1 = y + 3.0F ;
	y2 = y + 6.0F ;
	y3 = y + 10.0F ;
	for( ; num-- ; line++ ) {
		VECTOR from, to ;

		from.x = hit_point[line->from].x ;
		from.y = y0 ;
		from.z = hit_point[line->from].z ;
		to.x = hit_point[line->to].x ;
		to.y = y0 ;
		to.z = hit_point[line->to].z ;
		HIT_COLOR_SET( &color, line->kind )
		nlSingleLine( &from, &to, color ) ;
		WALL_LINE_PUT( y1 ) ;
		WALL_LINE_PUT( y2 ) ;
		WALL_LINE_PUT( y3 ) ;
	}
	nlPopMatrix( 1 ) ;

	num = stg_wall_max() ;
	if( num != 0 ) {
		WIN_HIT win ;
		Sint32 ring[RING_SIZE] ;
		Float *p ;
		Float top ;
		Uint32 broken_color ;		/* of what breaks */

		HIT_COLOR_SET( &broken_color, STG_SOLID )
		nlPushMatrix( 0 ) ;
		mtx_load( &view_mtx ) ;
		nlLineSetThickness( 3.0F ) ;
		nlLineSetDiv( 48.0F ) ;
		for( i = 0 ; i < num ; i++ ) {
			if( stg_wall_broken( i ) ) continue ;
			stg_wall_get( i, &win ) ;
			top = win.height + win.pos.y ;
			ring[0] = RING_NUM ;
			ring[1] = broken_color ;
			p = ( Float * )&ring[2] ;
			for( j = RING_NUM ; j >= 0 ; j-- ) {
				*p = fsca_sin( j * RAD( PI * 2.0F / RING_NUM ) ) * win.rx + win.pos.x ;
				p++ ;
				*p = y0 ;
				p++ ;
				*p = fsca_cos( j * RAD( PI * 2.0F / RING_NUM ) ) * win.rz + win.pos.z ;
				p++ ;
			}
			LIST_INT( p ) = 0 ;
			nlMultiLine( ring ) ;
			if( top < y1 ) {
				ring[1] = 0xFFFFFFFF ;
				p = ( Float * )&ring[2] ;
				RING_Y_SET( top ) ;
				LIST_INT( p ) = 0 ;
				nlMultiLine( ring ) ;
				continue ;
			}
			p = ( Float * )&ring[2] ;
			RING_Y_SET( y1 ) ;
			LIST_INT( p ) = 0 ;
			nlMultiLine( ring ) ;
			if( top < y2 ) {
				ring[1] = 0xFFFFFFFF ;
				p = ( Float * )&ring[2] ;
				RING_Y_SET( top ) ;
				LIST_INT( p ) = 0 ;
				nlMultiLine( ring ) ;
				continue ;
			}
			p = ( Float * )&ring[2] ;
			RING_Y_SET( y2 ) ;
			LIST_INT( p ) = 0 ;
			nlMultiLine( ring ) ;
			if( top < y3 ) {
				ring[1] = 0xFFFFFFFF ;
				p = ( Float * )&ring[2] ;
				RING_Y_SET( top ) ;
				LIST_INT( p ) = 0 ;
				nlMultiLine( ring ) ;
				continue ;
			}
			p = ( Float * )&ring[2] ;
			RING_Y_SET( y3 ) ;
			LIST_INT( p ) = 0 ;
			nlMultiLine( ring ) ;
		}
		nlPopMatrix( 1 ) ;
	}
}

#define CELL_LINE_PUT() { \
	kind = HIT_KIND( hit_cell[ix * hit_nz + iz] ) ; \
	if( FLOOR_CK( kind ) == 1 ) HIT_COLOR_SET( &color, kind ) \
	else HIT_COLOR_SET( &color, HIT_WALL ) \
	nlSingleLine( &from, &to, color ) ; \
}

/* shows the floor's grid round where the camera looks, without the stage and the players */
void floor_disp( void )
{
	Sint32 ix, iz, near, kind ;
	Uint32 color ;
	VECTOR from, to ;
	Float dx, dz ;

	if( hit_cell == NULL ) return ;
	stg_disp.on = 0 ;
	pl_info[0].disp = 0 ;
	pl_info[1].disp = 0 ;
	nlPushMatrix( NULL ) ;
	mtx_load( &view_mtx ) ;
	nlLineSetThickness( 1.0F ) ;
	nlLineSetDiv( 64.0F ) ;
	for( ix = 0 ; ix < hit_nx - 1 ; ix++ ) {
		for( iz = 0 ; iz < hit_nz - 1 ; iz++ ) {
			near = 0 ;
			from.x = hit_x0 + hit_size * ix ;
			from.z = hit_z0 + hit_size * iz ;
			from.y = CELL_Y( hit_cell[ix * hit_nz + iz] ) + 1.0F ;
			dx = cam_look_x - from.x ;
			dz = cam_look_z - from.z ;
			if( hit_size * hit_size * 1000.0F > dx * dx + dz * dz ) near = 1 ;
			to.x = from.x + hit_size ;
			to.z = from.z ;
			to.y = CELL_Y( hit_cell[( ix + 1 ) * hit_nz + iz] ) + 1.0F ;
			if( near ) CELL_LINE_PUT() ;
			to.x = from.x ;
			to.z = from.z + hit_size ;
			to.y = CELL_Y( hit_cell[ix * hit_nz + iz + 1] ) + 1.0F ;
			if( near ) CELL_LINE_PUT() ;
		}
	}
	nlPopMatrix( 1 ) ;
	nlLocate( 64, 0 ) ;
	nlPrintf( "ANGU ERR = %d\n", 0 ) ;
}

void floor_disp_end( void )
{
	stg_disp.on = 1 ;
	pl_info[0].disp = 1 ;
	pl_info[1].disp = 1 ;
}

/* the cell a place is in */
void floor_cell_get( Sint32 *ix, Sint32 *iz, Float x, Float z )
{
	*ix = ( x - hit_x0 ) / hit_size ;
	*iz = ( z - hit_z0 ) / hit_size ;
}

/* cells of the grid from one to another */
typedef struct CELL_BOX {
	Sint32	x0, z0;
	Sint32	x1, z1;
} CELL_BOX;

/* the ways through stage 3's walls: the cells of each, as x0, z0, x1, z1 */
static Sint32 stg03_gate[4][4] = {
	{ 61, 63, 176, 181 },
	{ 177, 95, 208, 181 },
	{ 209, 95, 217, 158 },
	{ 218, 95, 228, 137 }
} ;

void stg03_hit_open( void )
{
	Sint32 *p ;
	Sint32 i, nx, nz ;
	Uint16 *line, *cell ;

	for( i = 0 ; i < 4 ; i ++ ) {
		p = stg03_gate[i] ;
		cell = &hit_cell[p[0] * hit_nz + p[1]] ;
		nx = p[2] - p[0] + 1 ;
		while( nx -- ) {
			line = cell ;
			nz = stg03_gate[i][3] - stg03_gate[i][1] + 1 ;
			while( nz -- ) *cell ++ &= ~HIT_OUT ;
			cell = line + hit_nz ;
		}
	}
}

/* stage 13's walls that break have kinds of their own */
#pragma inline( stg13_hit_change )
void stg13_hit_change( void )
{
	HIT_LINE *line = hit_line ;
	Sint32 i = hit_line_num ;

	for( ; i-- ; line++ ) {
		if( line->kind == STG_BREAK_HIGH ) line->kind = STG_POST_HIGH ;
		else if( line->kind == STG_BREAK ) line->kind = STG_POST ;
	}
}

/* the cells under a wall of stage 15 that is moved: the first three along it, the others along its end */
static CELL_BOX stg15_edge[5] = {
	{ 224, 116, 251, 89 },
	{ 224, 117, 251, 90 },
	{ 224, 118, 251, 91 },
	{ 249, 90, 242, 68 },
	{ 250, 90, 243, 68 }
} ;

void stg15_hit_fix( void )
{
	CELL_BOX *p, *b ;
	Uint16 *c ;
	Sint32 i, n ;

	hit_point[87].x = 33.3F ;
	hit_point[87].z = -12.5F ;
	hit_point[89].x = 27.0F ;
	hit_point[89].z = -5.9F ;
	for( p = stg15_edge ; p < &stg15_edge[3] ; ) {
		c = hit_cell + ( ( b = p++ )->x0 * hit_nz + b->z0 ) ;
		for( n = b->z0 - b->z1 + 1 ; n-- ; ) {
			*c |= HIT_OUT ;
			c-- ;
			c += hit_nz ;
		}
	}
	for( p = &stg15_edge[3] ; p < &stg15_edge[5] ; ) {
		c = hit_cell + ( ( b = p++ )->x0 * hit_nz + b->z0 ) ;
		for( n = b->z0 - b->z1 + 1 ; n-- ; ) {
			*c-- |= HIT_OUT ;
			if( n % 3 == 2 ) c = c + -hit_nz ;
		}
	}
}
