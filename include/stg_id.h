/* The stages by number. */
#ifndef STG_ID_H
#define STG_ID_H

/* the stages, by the names the stage select has for them (select.c's stg_name); 23, 28 and 29 have none */
enum {
	STG_WHITE_STORM,		/* 0 */
	STG_FIREFLY,			/* 15 at night */
	STG_DANGER_ZONE2,
	STG_BLUE_CAVE,
	STG_OPERA3,
	STG_DEATH_VALLEY,		/* 5 */
	STG_EDITOR,
	STG_UNDULATION,
	STG_DUMMY,
	STG_DANGER_ZONE,
	STG_OPERA,				/* 10 */
	STG_OPERA2,
	STG_CHURCH,
	STG_CHURCH2,
	STG_BIO_LAB2,
	STG_AERIAL_GARDEN,		/* 15 */
	STG_WATER_FALL,
	STG_ELEVATOR,
	STG_MIYAMA,
	STG_BLIZZARD,
	STG_SPIRAL,				/* 20 */
	STG_DRAGON_HILLS,
	STG_MIYAMA2,
	STG_BIO_LAB = 24,
	STG_SUNSET,				/* 25: 0 at sunset */
	STG_WATER_FALL_NIGHT,	/* 16 at night */
	STG_WHITE_SNOW,
	STG_MOVIE = 30			/* and on to 40 */
} ;

#endif
