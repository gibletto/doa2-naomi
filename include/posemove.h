/* The fighters' own poses and entrances, and what they do for show, by character: the numbers are each character's
   own, from MOVE_POSE_OWN (movedata.h). A name says what the move is for, and a number tells apart those for the
   same: what it looks like is in its motion. Those of a pair are in tagmove.h. */
#ifndef POSEMOVE_H
#define POSEMOVE_H

/* CHR_WIN: what the winner does (winpose.c's lists by the one it beat, and the cameras of camask.c) */
#define ZACK_WIN				0xD2
#define ZACK_WIN2				0xD3
#define ZACK_WIN3				0xD4
#define ZACK_WIN4				0xD5
#define TINA_WIN				0xD2
#define JANNLEE_WIN				0xD2
#define JANNLEE_WIN2			0xD3
#define JANNLEE_WIN3			0xD4
#define JANNLEE_WIN4			0xD5
#define JANNLEE_WIN5			0xD6
#define JANNLEE_WIN6			0xD7
#define EIN_WIN					0xD2
#define EIN_WIN2				0xD3
#define EIN_WIN3				0xD4
#define HAYABUSA_WIN			0xD2
#define HAYABUSA_WIN2			0xD3
#define HAYABUSA_WIN3			0xD4
#define KASUMI_WIN				0xD2
#define KASUMI_WIN2				0xD5
#define GENFU_WIN				0xD2
#define GENFU_WIN2				0xD3
#define HELENA_WIN				0xD2
#define HELENA_WIN2				0xD3
#define HELENA_WIN3				0xD4
#define HELENA_WIN4				0xD5
#define HELENA_WIN5				0xD6
#define HELENA_WIN6				0xD7
#define LEON_WIN				0xD2
#define BASS_WIN				0xD2
#define BASS_WIN2				0xD3
#define BASS_WIN3				0xD4
#define BASS_WIN4				0xD5
#define BASS_WIN5				0xD6
#define BASS_WIN6				0xD7
#define LEIFANG_WIN				0xD2
#define LEIFANG_WIN2			0xD3
#define LEIFANG_WIN3			0xD4
#define LEIFANG_WIN4			0xD5
#define LEIFANG_WIN5			0xD6
#define LEIFANG_WIN6			0xD7
#define AYANE_WIN				0xD2
#define AYANE_WIN2				0xD3
#define AYANE_WIN3				0xD4
#define AYANE_WIN4				0xD5
#define AYANE_WIN5				0xD6
#define AYANE_WIN6				0xD7
#define BANKOTSUBOU_WIN			0xD2
#define BANKOTSUBOU_WIN2		0xD3
#define BANKOTSUBOU_WIN3		0xD4
#define BANKOTSUBOU_WIN4		0xD5
#define KASUMI_WIN_VANISH		0xD3	/* she turns among petals and is gone */
#define KASUMI_WIN_VANISH2		0xD4
#define KASUMI_COM_WIN			0xD6	/* the computer's KASUMI, winning and losing */
#define KASUMI_COM_LOSE			0xD7

/* CHR_APPEAR: how one comes in, by its wins in a row or the story's stage; _WOMAN, _TINA and the like against that one */
#define ZACK_APPEAR				0xD6
#define ZACK_APPEAR2			0xD7
#define ZACK_APPEAR3			0xD8
#define TINA_APPEAR				0xD3
#define TINA_APPEAR2			0xD4
#define JANNLEE_APPEAR			0xD8
#define JANNLEE_APPEAR2			0xD9
#define JANNLEE_APPEAR3			0xDA
#define EIN_APPEAR				0xD5
#define EIN_APPEAR2				0xD6
#define EIN_APPEAR3				0xD7
#define HAYABUSA_APPEAR			0xD5
#define HAYABUSA_APPEAR2		0xD6
#define HAYABUSA_APPEAR3		0xD7
#define HAYABUSA_APPEAR4		0xD8
#define KASUMI_APPEAR			0xD8
#define KASUMI_APPEAR2			0xD9
#define KASUMI_APPEAR3			0xDA
#define KASUMI_APPEAR4			0xDB
#define KASUMI_APPEAR5			0xDC
#define GENFU_APPEAR			0xD6
#define GENFU_APPEAR2			0xD7
#define GENFU_APPEAR3			0xD8
#define HELENA_APPEAR			0xD8
#define HELENA_APPEAR2			0xD9
#define HELENA_APPEAR3			0xDA
#define HELENA_APPEAR4			0xDB
#define HELENA_APPEAR5			0xDC
#define LEON_APPEAR				0xD4
#define LEON_APPEAR2			0xD5
#define LEON_APPEAR3			0xD6
#define BASS_APPEAR				0xDB
#define BASS_APPEAR2			0xDC
#define BASS_APPEAR3			0xDD
#define BASS_APPEAR4			0xDE
#define LEIFANG_APPEAR			0xD9
#define LEIFANG_APPEAR2			0xDA
#define AYANE_APPEAR			0xD8
#define AYANE_APPEAR2			0xD9
#define AYANE_APPEAR3			0xDA
#define BOSS_APPEAR				0xD6
#define BASS_APPEAR_WOMAN		0xD9
#define BASS_APPEAR_TINA		0xDF
#define TINA_APPEAR_BASS		0xD5	/* also one of her three by the wins in a row */
#define HAYABUSA_APPEAR_KASUMI	0xD9	/* also on the story's third stage */

/* CHR_FREE: what one can do for show before the round, and still in it (cmdmain.c) */
#define ZACK_FREE				0xD9
#define ZACK_FREE2				0xDA
#define TINA_FREE				0xD6
#define TINA_FREE2				0xD7
#define JANNLEE_FREE			0xDB
#define EIN_FREE				0xD8
#define EIN_FREE2				0xD9
#define HAYABUSA_FREE			0xDA
#define HAYABUSA_FREE2			0xDB
#define HAYABUSA_FREE3			0xDC
#define KASUMI_FREE				0xDD
#define GENFU_FREE				0xD9
#define HELENA_FREE				0xDD
#define HELENA_FREE2			0xDE
#define HELENA_FREE3			0xE5
#define HELENA_FREE4			0xE7
#define LEON_FREE				0xD7
#define LEON_FREE2				0xD8
#define BASS_FREE				0xE2
#define RAIDOU_FREE				0xD2
#define LEIFANG_FREE			0xDB
#define LEIFANG_FREE2			0xDC
#define LEIFANG_FREE3			0xDD
#define LEIFANG_FREE4			0xDE
#define AYANE_FREE				0xDB
#define AYANE_FREE2				0xDC
#define AYANE_FREE3				0xDD
#define AYANE_FREE4				0xE0
#define AYANE_FREE5				0xE2
#define AYANE_FREE6				0xE4
#define BANKOTSUBOU_FREE		0xD7
#define BANKOTSUBOU_FREE2		0xD8
#define BASS_APPEAL				0xE0	/* BASS_APPEAL_TINA when the other is TINA */
#define BASS_APPEAL_TINA		0xE1

#endif
