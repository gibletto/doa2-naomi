/* Characters by number, in the game's order (the name table, chr_name[]). Tables indexed by
   character have CHR_MAX entries: the eighteen fighters and five more. */
#ifndef CHR_ID_H
#define CHR_ID_H

enum {
	ZACK,			/* 0 */
	TINA,			/* 1 */
	JANNLEE,		/* 2 */
	EIN,			/* 3 */
	HAYABUSA,		/* 4 */
	KASUMI,			/* 5 */
	GENFU,			/* 6 */
	HELENA,			/* 7 */
	LEON,			/* 8 */
	BASS,			/* 9 */
	MAM,			/* 10: "HELENA MAM" */
	RAIDOU,			/* 11 */
	LEIFANG,		/* 12 */
	AYANE,			/* 13 */
	WAKABASS,		/* 14: "WAKA BASS" */
	INDIA,			/* 15 */
	ROLAND,			/* 16 */
	BANKOTSUBOU,	/* 17: the tengu */
	COTINA,			/* 18 */
	BERSERK,		/* 19 */
	RIVAL,			/* 20 */
	GENRA,			/* 21 */
	BOSS,			/* 22 */
	CHR_MAX
};

#define FIGHTER_MAX		18

#endif
