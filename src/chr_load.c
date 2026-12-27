/* The loader: the game's files by number, the fighters' and stages' files and where they go, the
   common data, and the task that loads a fighter or a stage behind the game, a step each frame. */
#include "types.h"
#include "matrix.h"
#include "sega.h"
#include "chr_id.h"
#include "file_id.h"
#include "task.h"
#include "key.h"
#include "player.h"
#include "sound.h"
#include "file.h"
#include "sprite.h"
#include "gamenow.h"
#include "stg_id.h"
#include "hud.h"
#include "game.h"
#include "modelobj.h"
#include "stg.h"
#include "chr_load.h"
#include "reloc.h"
#include "judge.h"
#include "plwork.h"
#include "stgnow.h"
#include "team.h"

#define FILE_NAME( no )		( *( ( no ) + file_name ) )		/* a file's name by its number */

/* where files are loaded: uncached, as the cart's DMA writes the memory behind the cache */
#define LOAD_ADDR( adr )	( ( void * )( ( adr ) | 0xA0000000 ) )

#define TEX_BUF			( ( void * )0xADE00000 )	/* textures, on their way to the texture memory */
#define TEX_BUF_MEM		( ( Uint32 * )0x0DE00000 )	/* the same through the cache */

#define EFC_ADR			0x0C9A0000		/* the effects' models */
#define FIX_ADR			0x0CA10000
#define EFC_TEX_OFS		0x80
#define FIX_TEX_OFS		0x1C0
#define SPR_ETC_TEX_OFS	0x100
#define SPR_MOVIE_TEX_OFS	0x180
#define FONT_TEX_OFS	0x1A0

#define EP_CM_MOT_OFS	0x14BEF0		/* and the common entrance motions in the common ones */
#define EP_ADT_OFS		0xC80			/* where the entrance's table goes in the motions */

/* the addresses the model files are made for: the effects' and the stages', and the fighters' */
#define MODEL_OBJ_ORG	0x0C400000
#define CHR_OBJ_ORG		0x0C300000

#define TEX_STEP		4		/* a slot's textures are loaded or freed in four frames */

/* load_task's steps */
enum {
	LS_REQ,				/* 0: look for a request */
	LS_FREE,			/* 1: free the slot's textures */
	LS_FILE1,			/* 2: move data; a stage's model */
	LS_FILE2,			/* 3: motions; a stage's data */
	LS_MODEL,			/* 4: model; a stage's textures */
	LS_APV,				/* 5 */
	LS_SUP,				/* 6 */
	LS_TEX,				/* 7: textures */
	LS_RELOC,			/* 8 */
	LS_TEX_LOAD,		/* 9: send the textures */
	LS_EP,				/* 10: entrance motions */
	LS_STG,				/* 11: a stage's own changes */
	LS_MAX
};

static void font_tex_make( void ) ;
#pragma inline( font_tex_make )
#pragma inline( load_start, load_wait, dma_wait, spr_movie_free )


/****************************************************************/
/*			Data												*/
/****************************************************************/
/* the files, by number (file_id.h) */
char *file_name[FILE_MAX] = {
	"c:/doa2/dat/efc/efc0/efc0.bin",
	"c:/doa2/dat/efc/fix/fix.bin",
	"c:/doa2/dat/sprite/game/sprite.bin",
	"c:/doa2/dat/sprite/select/sel_spr.bin",
	"c:/doa2/dat/efc/efc0/efc0.chr",
	"c:/doa2/dat/efc/fix/fix.chr",
	"c:/doa2/dat/sprite/demo/sprite.bin",
	"c:/doa2/dat/sprite/test/test_spr.bin",
	"c:/doa2/dat/sprite/base/sprite.bin",
	"c:/doa2/dat/sprite/ending/sprite.bin",
	"c:/doa2/dat/sprite/movie_tg/sprite.bin",
	"c:/doa2/dat/sprite/movie_hi/sprite.bin",
	"c:/doa2/bin/comon.mot",
	"c:/doa2/bin/anime_cm.bin",
	"c:/doa2/bin/zack.bin",
	"c:/doa2/bin/tina.bin",
	"c:/doa2/bin/janlee.bin",
	"c:/doa2/bin/ryu.bin",
	"c:/doa2/bin/kasumi.bin",
	"c:/doa2/bin/genfu.bin",
	"c:/doa2/bin/bayman.bin",
	"c:/doa2/bin/bass.bin",
	"c:/doa2/bin/leifang.bin",
	"c:/doa2/bin/ayane.bin",
	"c:/doa2/bin/hika.bin",
	"c:/doa2/bin/karate.bin",
	"c:/doa2/bin/ind.bin",
	"c:/doa2/bin/raido.bin",
	"c:/doa2/bin/tengu.bin",
	"c:/doa2/bin/zack.mot",
	"c:/doa2/bin/tina.mot",
	"c:/doa2/bin/janlee.mot",
	"c:/doa2/bin/ryu.mot",
	"c:/doa2/bin/kasumi.mot",
	"c:/doa2/bin/genfu.mot",
	"c:/doa2/bin/bayman.mot",
	"c:/doa2/bin/bass.mot",
	"c:/doa2/bin/leifan.mot",
	"c:/doa2/bin/ayane.mot",
	"c:/doa2/bin/hika.mot",
	"c:/doa2/bin/karate.mot",
	"c:/doa2/bin/ind.mot",
	"c:/doa2/bin/raido.mot",
	"c:/doa2/bin/tengu.mot",
	"c:/doa2/dat/char/zac01/zac01.bin",
	"c:/doa2/dat/char/zac00/zac00.bin",
	"c:/doa2/dat/char/zac02/zac02.bin",
	"c:/doa2/dat/char/tin00/tin00.bin",
	"c:/doa2/dat/char/tin01/tin01.bin",
	"c:/doa2/dat/char/tin02/tin02.bin",
	"c:/doa2/dat/char/jan01/jan01.bin",
	"c:/doa2/dat/char/jan00/jan00.bin",
	"c:/doa2/dat/char/ryu00/ryu00.bin",
	"c:/doa2/dat/char/ryu01/ryu01.bin",
	"c:/doa2/dat/char/ryu02/ryu02.bin",
	"c:/doa2/dat/char/kas00/kas00.bin",
	"c:/doa2/dat/char/kas01/kas01.bin",
	"c:/doa2/dat/char/kas02/kas02.bin",
	"c:/doa2/dat/char/kas03/kas03.bin",
	"c:/doa2/dat/char/kas04/kas04.bin",
	"c:/doa2/dat/char/gen01/gen01.bin",
	"c:/doa2/dat/char/gen00/gen00.bin",
	"c:/doa2/dat/char/bay01/bay01.bin",
	"c:/doa2/dat/char/bay00/bay00.bin",
	"c:/doa2/dat/char/bay02/bay02.bin",
	"c:/doa2/dat/char/bas00/bas00.bin",
	"c:/doa2/dat/char/bas01/bas01.bin",
	"c:/doa2/dat/char/rai00/rai00.bin",
	"c:/doa2/dat/char/rai01/rai01.bin",
	"c:/doa2/dat/char/lei01/lei01.bin",
	"c:/doa2/dat/char/lei00/lei00.bin",
	"c:/doa2/dat/char/lei02/lei02.bin",
	"c:/doa2/dat/char/aya00/aya00.bin",
	"c:/doa2/dat/char/aya01/aya01.bin",
	"c:/doa2/dat/char/aya02/aya02.bin",
	"c:/doa2/dat/char/hik00/hik00.bin",
	"c:/doa2/dat/char/hik01/hik01.bin",
	"c:/doa2/dat/char/hik02/hik02.bin",
	"c:/doa2/dat/char/kte01/kte01.bin",
	"c:/doa2/dat/char/kte00/kte00.bin",
	"c:/doa2/dat/char/ind00/ind00.bin",
	"c:/doa2/dat/char/ind01/ind01.bin",
	"c:/doa2/dat/char/tng00/tng00.bin",
	"c:/doa2/dat/char/tng01/tng01.bin",
	"c:/doa2/dat/char/mam00/mam00.bin",
	"c:/doa2/dat/char/lor00/lor00.bin",
	"c:/doa2/dat/char/wba00/wba00.bin",
	"c:/doa2/dat/char/yti00/yti00.bin",
	"c:/doa2/dat/char/zac01/zac01.chr",
	"c:/doa2/dat/char/zac00/zac00.chr",
	"c:/doa2/dat/char/zac02/zac02.chr",
	"c:/doa2/dat/char/tin00/tin00.chr",
	"c:/doa2/dat/char/tin01/tin01.chr",
	"c:/doa2/dat/char/tin02/tin02.chr",
	"c:/doa2/dat/char/jan01/jan01.chr",
	"c:/doa2/dat/char/jan00/jan00.chr",
	"c:/doa2/dat/char/ryu00/ryu00.chr",
	"c:/doa2/dat/char/ryu01/ryu01.chr",
	"c:/doa2/dat/char/ryu02/ryu02.chr",
	"c:/doa2/dat/char/kas00/kas00.chr",
	"c:/doa2/dat/char/kas01/kas01.chr",
	"c:/doa2/dat/char/kas02/kas02.chr",
	"c:/doa2/dat/char/kas03/kas03.chr",
	"c:/doa2/dat/char/kas04/kas04.chr",
	"c:/doa2/dat/char/gen01/gen01.chr",
	"c:/doa2/dat/char/gen00/gen00.chr",
	"c:/doa2/dat/char/bay01/bay01.chr",
	"c:/doa2/dat/char/bay00/bay00.chr",
	"c:/doa2/dat/char/bay02/bay02.chr",
	"c:/doa2/dat/char/bas00/bas00.chr",
	"c:/doa2/dat/char/bas01/bas01.chr",
	"c:/doa2/dat/char/rai00/rai00.chr",
	"c:/doa2/dat/char/rai01/rai01.chr",
	"c:/doa2/dat/char/lei01/lei01.chr",
	"c:/doa2/dat/char/lei00/lei00.chr",
	"c:/doa2/dat/char/lei02/lei02.chr",
	"c:/doa2/dat/char/aya00/aya00.chr",
	"c:/doa2/dat/char/aya01/aya01.chr",
	"c:/doa2/dat/char/aya02/aya02.chr",
	"c:/doa2/dat/char/hik00/hik00.chr",
	"c:/doa2/dat/char/hik01/hik01.chr",
	"c:/doa2/dat/char/hik02/hik02.chr",
	"c:/doa2/dat/char/kte01/kte01.chr",
	"c:/doa2/dat/char/kte00/kte00.chr",
	"c:/doa2/dat/char/ind00/ind00.chr",
	"c:/doa2/dat/char/ind01/ind01.chr",
	"c:/doa2/dat/char/tng00/tng00.chr",
	"c:/doa2/dat/char/tng01/tng01.chr",
	"c:/doa2/dat/char/mam00/mam00.chr",
	"c:/doa2/dat/char/lor00/lor00.chr",
	"c:/doa2/dat/char/wba00/wba00.chr",
	"c:/doa2/dat/char/yti00/yti00.chr",
	"c:/doa2/dat/char/zac01/zac01.apv",
	"c:/doa2/dat/char/zac00/zac00.apv",
	"c:/doa2/dat/char/zac02/zac02.apv",
	"c:/doa2/dat/char/tin00/tin00.apv",
	"c:/doa2/dat/char/tin01/tin01.apv",
	"c:/doa2/dat/char/tin02/tin02.apv",
	"c:/doa2/dat/char/jan01/jan01.apv",
	"c:/doa2/dat/char/jan00/jan00.apv",
	"c:/doa2/dat/char/kte01/kte01.apv",
	"c:/doa2/dat/char/kte00/kte00.apv",
	"c:/doa2/dat/char/ryu00/ryu00.apv",
	"c:/doa2/dat/char/ryu01/ryu01.apv",
	"c:/doa2/dat/char/ryu02/ryu02.apv",
	"c:/doa2/dat/char/kas00/kas00.apv",
	"c:/doa2/dat/char/kas01/kas01.apv",
	"c:/doa2/dat/char/kas02/kas02.apv",
	"c:/doa2/dat/char/kas03/kas03.apv",
	"c:/doa2/dat/char/kas04/kas04.apv",
	"c:/doa2/dat/char/gen01/gen01.apv",
	"c:/doa2/dat/char/gen00/gen00.apv",
	"c:/doa2/dat/char/hik00/hik00.apv",
	"c:/doa2/dat/char/hik01/hik01.apv",
	"c:/doa2/dat/char/hik02/hik02.apv",
	"c:/doa2/dat/char/bay01/bay01.apv",
	"c:/doa2/dat/char/bay00/bay00.apv",
	"c:/doa2/dat/char/bay02/bay02.apv",
	"c:/doa2/dat/char/bas00/bas00.apv",
	"c:/doa2/dat/char/bas01/bas01.apv",
	"c:/doa2/dat/char/rai00/rai00.apv",
	"c:/doa2/dat/char/rai01/rai01.apv",
	"c:/doa2/dat/char/lei01/lei01.apv",
	"c:/doa2/dat/char/lei00/lei00.apv",
	"c:/doa2/dat/char/lei02/lei02.apv",
	"c:/doa2/dat/char/aya00/aya00.apv",
	"c:/doa2/dat/char/aya01/aya01.apv",
	"c:/doa2/dat/char/aya02/aya02.apv",
	"c:/doa2/dat/char/ind00/ind00.apv",
	"c:/doa2/dat/char/ind01/ind01.apv",
	"c:/doa2/dat/char/tng00/tng00.apv",
	"c:/doa2/dat/char/tng01/tng01.apv",
	"c:/doa2/dat/char/mam00/mam00.apv",
	"c:/doa2/dat/char/lor00/lor00.apv",
	"c:/doa2/dat/char/wba00/wba00.apv",
	"c:/doa2/dat/char/yti00/yti00.apv",
	"c:/doa2/dat/char/zac01/zac01.sup",
	"c:/doa2/dat/char/zac00/zac00.sup",
	"c:/doa2/dat/char/zac02/zac02.sup",
	"c:/doa2/dat/char/tin00/tin00.sup",
	"c:/doa2/dat/char/tin01/tin01.sup",
	"c:/doa2/dat/char/tin02/tin02.sup",
	"c:/doa2/dat/char/jan01/jan01.sup",
	"c:/doa2/dat/char/jan00/jan00.sup",
	"c:/doa2/dat/char/kte01/kte01.sup",
	"c:/doa2/dat/char/kte00/kte00.sup",
	"c:/doa2/dat/char/ryu00/ryu00.sup",
	"c:/doa2/dat/char/ryu01/ryu01.sup",
	"c:/doa2/dat/char/ryu02/ryu02.sup",
	"c:/doa2/dat/char/kas00/kas00.sup",
	"c:/doa2/dat/char/kas01/kas01.sup",
	"c:/doa2/dat/char/kas02/kas02.sup",
	"c:/doa2/dat/char/kas03/kas03.sup",
	"c:/doa2/dat/char/kas04/kas04.sup",
	"c:/doa2/dat/char/gen01/gen01.sup",
	"c:/doa2/dat/char/gen00/gen00.sup",
	"c:/doa2/dat/char/hik00/hik00.sup",
	"c:/doa2/dat/char/hik01/hik01.sup",
	"c:/doa2/dat/char/hik02/hik02.sup",
	"c:/doa2/dat/char/bay01/bay01.sup",
	"c:/doa2/dat/char/bay00/bay00.sup",
	"c:/doa2/dat/char/bay02/bay02.sup",
	"c:/doa2/dat/char/bas00/bas00.sup",
	"c:/doa2/dat/char/bas01/bas01.sup",
	"c:/doa2/dat/char/rai00/rai00.sup",
	"c:/doa2/dat/char/rai01/rai01.sup",
	"c:/doa2/dat/char/lei01/lei01.sup",
	"c:/doa2/dat/char/lei00/lei00.sup",
	"c:/doa2/dat/char/lei02/lei02.sup",
	"c:/doa2/dat/char/aya00/aya00.sup",
	"c:/doa2/dat/char/aya01/aya01.sup",
	"c:/doa2/dat/char/aya02/aya02.sup",
	"c:/doa2/dat/char/ind00/ind00.sup",
	"c:/doa2/dat/char/ind01/ind01.sup",
	"c:/doa2/dat/char/tng00/tng00.sup",
	"c:/doa2/dat/char/tng01/tng01.sup",
	"c:/doa2/dat/char/mam00/mam00.sup",
	"c:/doa2/dat/char/lor00/lor00.sup",
	"c:/doa2/dat/char/wba00/wba00.sup",
	"c:/doa2/dat/char/yti00/yti00.sup",
	"c:/doa2/dat/stage/stage00/stage00.bin",
	"c:/doa2/dat/stage/stage15/stage15.bin",
	"c:/doa2/dat/stage/stage02/stage02.bin",
	"c:/doa2/dat/stage/stage03/stage03.bin",
	"c:/doa2/dat/stage/stage04/stage04.bin",
	"c:/doa2/dat/stage/stage05/stage05.bin",
	"c:/doa2/dat/stage/stage06/stage06.bin",
	"c:/doa2/dat/stage/stage07/stage07.bin",
	"c:/doa2/dat/stage/stage08/stage08.bin",
	"c:/doa2/dat/stage/stage09/stage09.bin",
	"c:/doa2/dat/stage/stage10/stage10.bin",
	"c:/doa2/dat/stage/stage11/stage11.bin",
	"c:/doa2/dat/stage/stage12/stage12.bin",
	"c:/doa2/dat/stage/stage13/stage13.bin",
	"c:/doa2/dat/stage/stage14/stage14.bin",
	"c:/doa2/dat/stage/stage15/stage15.bin",
	"c:/doa2/dat/stage/stage16/stage16.bin",
	"c:/doa2/dat/stage/stage17/stage17.bin",
	"c:/doa2/dat/stage/stage18/stage18.bin",
	"c:/doa2/dat/stage/stage19/stage19.bin",
	"c:/doa2/dat/stage/stage20/stage20.bin",
	"c:/doa2/dat/stage/stage21/stage21.bin",
	"c:/doa2/dat/stage/stage22/stage22.bin",
	"c:/doa2/dat/stage/stage23/stage23.bin",
	"c:/doa2/dat/stage/stage24/stage24.bin",
	"c:/doa2/dat/stage/stage00/stage00.bin",
	"c:/doa2/dat/stage/stage16/stage16.bin",
	"c:/doa2/dat/stage/stage27/stage27.bin",
	"c:/doa2/dat/stage/stage28/stage28.bin",
	"c:/doa2/dat/stage/stage29/stage29.bin",
	"c:/doa2/dat/stage/stage30/stage30.bin",
	"c:/doa2/dat/stage/stage31/stage31.bin",
	"c:/doa2/dat/stage/stage32/stage32.bin",
	"c:/doa2/dat/stage/stage33/stage33.bin",
	"c:/doa2/dat/stage/stage34/stage34.bin",
	"c:/doa2/dat/stage/stage35/stage35.bin",
	"c:/doa2/dat/stage/stage36/stage36.bin",
	"c:/doa2/dat/stage/stage37/stage37.bin",
	"c:/doa2/dat/stage/stage38/stage38.bin",
	"c:/doa2/dat/stage/stage39/stage39.bin",
	"c:/doa2/dat/stage/stage40/stage40.bin",
	"c:/doa2/dat/stage/stage00/stage00.chr",
	"c:/doa2/dat/stage/stage15/stage15.chr",
	"c:/doa2/dat/stage/stage02/stage02.chr",
	"c:/doa2/dat/stage/stage03/stage03.chr",
	"c:/doa2/dat/stage/stage04/stage04.chr",
	"c:/doa2/dat/stage/stage05/stage05.chr",
	"c:/doa2/dat/stage/stage06/stage06.chr",
	"c:/doa2/dat/stage/stage07/stage07.chr",
	"c:/doa2/dat/stage/stage08/stage08.chr",
	"c:/doa2/dat/stage/stage09/stage09.chr",
	"c:/doa2/dat/stage/stage10/stage10.chr",
	"c:/doa2/dat/stage/stage11/stage11.chr",
	"c:/doa2/dat/stage/stage12/stage12.chr",
	"c:/doa2/dat/stage/stage13/stage13.chr",
	"c:/doa2/dat/stage/stage14/stage14.chr",
	"c:/doa2/dat/stage/stage15/stage15.chr",
	"c:/doa2/dat/stage/stage16/stage16.chr",
	"c:/doa2/dat/stage/stage17/stage17.chr",
	"c:/doa2/dat/stage/stage18/stage18.chr",
	"c:/doa2/dat/stage/stage19/stage19.chr",
	"c:/doa2/dat/stage/stage20/stage20.chr",
	"c:/doa2/dat/stage/stage21/stage21.chr",
	"c:/doa2/dat/stage/stage22/stage22.chr",
	"c:/doa2/dat/stage/stage23/stage23.chr",
	"c:/doa2/dat/stage/stage24/stage24.chr",
	"c:/doa2/dat/stage/stage00/stage00.chr",
	"c:/doa2/dat/stage/stage16/stage16.chr",
	"c:/doa2/dat/stage/stage27/stage27.chr",
	"c:/doa2/dat/stage/stage28/stage28.chr",
	"c:/doa2/dat/stage/stage29/stage29.chr",
	"c:/doa2/dat/stage/stage30/stage30.chr",
	"c:/doa2/dat/stage/stage31/stage31.chr",
	"c:/doa2/dat/stage/stage32/stage32.chr",
	"c:/doa2/dat/stage/stage33/stage33.chr",
	"c:/doa2/dat/stage/stage34/stage34.chr",
	"c:/doa2/dat/stage/stage35/stage35.chr",
	"c:/doa2/dat/stage/stage36/stage36.chr",
	"c:/doa2/dat/stage/stage37/stage37.chr",
	"c:/doa2/dat/stage/stage38/stage38.chr",
	"c:/doa2/dat/stage/stage39/stage39.chr",
	"c:/doa2/dat/stage/stage40/stage40.chr",
	"c:/doa2/dat/stage/stage00/s00_dat.bin",
	"c:/doa2/dat/stage/stage15/s15_dat.bin",
	"c:/doa2/dat/stage/stage02/s02_dat.bin",
	"c:/doa2/dat/stage/stage03/s03_dat.bin",
	"c:/doa2/dat/stage/stage04/s04_dat.bin",
	"c:/doa2/dat/stage/stage05/s05_dat.bin",
	"c:/doa2/dat/stage/stage06/s06_dat.bin",
	"c:/doa2/dat/stage/stage07/s07_dat.bin",
	"c:/doa2/dat/stage/stage08/s08_dat.bin",
	"c:/doa2/dat/stage/stage09/s09_dat.bin",
	"c:/doa2/dat/stage/stage10/s10_dat.bin",
	"c:/doa2/dat/stage/stage11/s11_dat.bin",
	"c:/doa2/dat/stage/stage12/s12_dat.bin",
	"c:/doa2/dat/stage/stage13/s13_dat.bin",
	"c:/doa2/dat/stage/stage14/s14_dat.bin",
	"c:/doa2/dat/stage/stage15/s15_dat.bin",
	"c:/doa2/dat/stage/stage16/s16_dat.bin",
	"c:/doa2/dat/stage/stage17/s17_dat.bin",
	"c:/doa2/dat/stage/stage18/s18_dat.bin",
	"c:/doa2/dat/stage/stage19/s19_dat.bin",
	"c:/doa2/dat/stage/stage20/s20_dat.bin",
	"c:/doa2/dat/stage/stage21/s21_dat.bin",
	"c:/doa2/dat/stage/stage22/s22_dat.bin",
	"c:/doa2/dat/stage/stage23/s23_dat.bin",
	"c:/doa2/dat/stage/stage24/s24_dat.bin",
	"c:/doa2/dat/stage/stage00/s00_dat.bin",
	"c:/doa2/dat/stage/stage16/s16_dat.bin",
	"c:/doa2/dat/stage/stage27/s27_dat.bin",
	"c:/doa2/dat/stage/stage28/s28_dat.bin",
	"c:/doa2/dat/stage/stage29/s29_dat.bin",
	"c:/doa2/dat/stage/stage30/s30_dat.bin",
	"c:/doa2/dat/stage/stage31/s31_dat.bin",
	"c:/doa2/dat/stage/stage32/s32_dat.bin",
	"c:/doa2/dat/stage/stage33/s33_dat.bin",
	"c:/doa2/dat/stage/stage34/s34_dat.bin",
	"c:/doa2/dat/stage/stage35/s35_dat.bin",
	"c:/doa2/dat/stage/stage36/s36_dat.bin",
	"c:/doa2/dat/stage/stage37/s37_dat.bin",
	"c:/doa2/dat/stage/stage38/s38_dat.bin",
	"c:/doa2/dat/stage/stage39/s39_dat.bin",
	"c:/doa2/dat/stage/stage40/s40_dat.bin",
	"c:/doa2/bin/m_zack.mot",
	"c:/doa2/bin/m_tina.mot",
	"c:/doa2/bin/m_janlee.mot",
	"c:/doa2/bin/m_ryu.mot",
	"c:/doa2/bin/m_kasumi.mot",
	"c:/doa2/bin/m_genfu.mot",
	"c:/doa2/bin/m_bayman.mot",
	"c:/doa2/bin/m_bass.mot",
	"c:/doa2/bin/m_leifan.mot",
	"c:/doa2/bin/m_ayane.mot",
	"c:/doa2/bin/m_hika.mot",
	"c:/doa2/bin/m_karate.mot",
	"c:/doa2/bin/m_ind.mot",
	"c:/doa2/bin/m_tengu.mot",
	"c:/doa2/bin/m_mama.mot",
	"c:/doa2/bin/mama.bin",
	"c:/doa2/bin/m_loran.mot",
	"c:/doa2/bin/loran.bin",
	"c:/doa2/bin/m_wakabs.mot",
	"c:/doa2/bin/wakabs.bin",
	"c:/doa2/bin/c_zack.mot",
	"c:/doa2/bin/c_tina.mot",
	"c:/doa2/bin/c_janlee.mot",
	"c:/doa2/bin/c_ryu.mot",
	"c:/doa2/bin/c_kasumi.mot",
	"c:/doa2/bin/c_genfu.mot",
	"c:/doa2/bin/c_bayman.mot",
	"c:/doa2/bin/c_bass.mot",
	"c:/doa2/bin/c_leifan.mot",
	"c:/doa2/bin/c_ayane.mot",
	"c:/doa2/bin/c_hika.mot",
	"c:/doa2/bin/c_karate.mot",
	"c:/doa2/bin/c_ind.mot",
	"c:/doa2/bin/c_tengu.mot",
	"c:/doa2/bin/c_mama.mot",
	"c:/doa2/bin/c_loran.mot",
	"c:/doa2/bin/c_wakabs.mot",
	"c:/doa2/dat/sprite/prof_j/sprite.bin",
	"c:/doa2/dat/sprite/prof_e/sprite.bin",
	"c:/doa2/bin/ep_cm.adt",
	"c:/doa2/bin/ep_kl.adt",
	"c:/doa2/bin/ep_tn.adt",
	"c:/doa2/bin/ep_lu.adt",
	"c:/doa2/bin/ep_kt.adt",
	"c:/doa2/bin/ep_km.adt",
	"c:/doa2/bin/ep_ks.adt",
	"c:/doa2/bin/ep_fa.adt",
	"c:/doa2/bin/ep_hi.adt",
	"c:/doa2/bin/ep_gy.adt",
	"c:/doa2/bin/ep_ba.adt",
	"c:/doa2/bin/ep_le.adt",
	"c:/doa2/bin/ep_ay.adt",
	"c:/doa2/bin/ep_tg.adt",
	"c:/doa2/bin/ep_cm.mot",
	"c:/doa2/bin/ep_kl.mot",
	"c:/doa2/bin/ep_tn.mot",
	"c:/doa2/bin/ep_lu.mot",
	"c:/doa2/bin/ep_kt.mot",
	"c:/doa2/bin/ep_km.mot",
	"c:/doa2/bin/ep_ks.mot",
	"c:/doa2/bin/ep_fa.mot",
	"c:/doa2/bin/ep_hi.mot",
	"c:/doa2/bin/ep_gy.mot",
	"c:/doa2/bin/ep_ba.mot",
	"c:/doa2/bin/ep_le.mot",
	"c:/doa2/bin/ep_ay.mot",
	"c:/doa2/bin/ep_tg.mot",
	"c:/doa2/bin/epm_kl.adt",
	"c:/doa2/bin/epm_tn.adt",
	"c:/doa2/bin/epm_lu.adt",
	"c:/doa2/bin/epm_kt.adt",
	"c:/doa2/bin/epm_km.adt",
	"c:/doa2/bin/epm_ks.adt",
	"c:/doa2/bin/epm_fa.adt",
	"c:/doa2/bin/epm_hi.adt",
	"c:/doa2/bin/epm_gy.adt",
	"c:/doa2/bin/epm_ba.adt",
	"c:/doa2/bin/epm_mm.adt",
	"c:/doa2/bin/epm_le.adt",
	"c:/doa2/bin/epm_ay.adt",
	"c:/doa2/bin/epm_wb.adt",
	"c:/doa2/bin/epm_lo.adt",
	"c:/doa2/bin/epm_tg.adt",
	"c:/doa2/bin/epm_kl.mot",
	"c:/doa2/bin/epm_tn.mot",
	"c:/doa2/bin/epm_lu.mot",
	"c:/doa2/bin/epm_kt.mot",
	"c:/doa2/bin/epm_km.mot",
	"c:/doa2/bin/epm_ks.mot",
	"c:/doa2/bin/epm_fa.mot",
	"c:/doa2/bin/epm_hi.mot",
	"c:/doa2/bin/epm_gy.mot",
	"c:/doa2/bin/epm_ba.mot",
	"c:/doa2/bin/epm_mm.mot",
	"c:/doa2/bin/epm_le.mot",
	"c:/doa2/bin/epm_ay.mot",
	"c:/doa2/bin/epm_wb.mot",
	"c:/doa2/bin/epm_lo.mot",
	"c:/doa2/bin/epm_tg.mot",
	"c:/doa2/dat/stage/stage18/iwa.bin",
	"c:/doa2/dat/stage/stage09/plug.bin",
	"c:/doa2/dat/sprite/end_etc/sprite.bin",
	"c:/doa2/dat/sprite/game_etc/sprite.bin",
	"c:/doa2/bin/epc_gy.adt",
	"c:/doa2/bin/epc_gy.mot",
	"c:/doa2/dat/sprite/patch/select/sprite.bin",
	"c:/doa2/dat/sprite/patch/game/sprite.bin",
	"c:/doa2/dat/sprite/ranking/sprite.bin",
	"c:/doa2/dat/sprite/patch/test/sprite.bin",
	"c:/doa2/dat/sprite/patch/winner/sprite.bin",
	"c:/doa2/dat/sprite/sel_etc/sprite.bin",
	"c:/doa2/dat/sprite/logo/sprite.bin",
} ;

/* a fighter's files by costume */
Uint16 chr_file[COSTUME_MAX][FIGHTER_MAX][CHR_FILE_MAX] = {
	{
		CHR_FILES( ZACK, ZACK, ZAC01 ),	/* ZACK */
		CHR_FILES( TINA, TINA, TIN00 ),	/* TINA */
		CHR_FILES( JANLEE, JANLEE, JAN01 ),	/* JANNLEE */
		CHR_FILES( KARATE, KARATE, KTE01 ),	/* EIN */
		CHR_FILES( RYU, RYU, RYU00 ),	/* HAYABUSA */
		CHR_FILES( KASUMI, KASUMI, KAS00 ),	/* KASUMI */
		CHR_FILES( GENFU, GENFU, GEN01 ),	/* GENFU */
		CHR_FILES( HIKA, HIKA, HIK00 ),	/* HELENA */
		CHR_FILES( BAYMAN, BAYMAN, BAY01 ),	/* LEON */
		CHR_FILES( BASS, BASS, BAS00 ),	/* BASS */
		CHR_FILES( MAMA, M_MAMA, MAM00 ),	/* MAM */
		CHR_FILES( RAIDO, RAIDO, RAI00 ),	/* RAIDOU */
		CHR_FILES( LEIFANG, LEIFAN, LEI01 ),	/* LEIFANG */
		CHR_FILES( AYANE, AYANE, AYA00 ),	/* AYANE */
		CHR_FILES( WAKABS, M_WAKABS, WBA00 ),	/* WAKABASS */
		CHR_FILES( IND, IND, IND00 ),	/* INDIA */
		CHR_FILES( LORAN, M_LORAN, LOR00 ),	/* ROLAND */
		CHR_FILES( TENGU, TENGU, TNG00 ),	/* BANKOTSUBOU */
	},
	{
		CHR_FILES( ZACK, ZACK, ZAC00 ),
		CHR_FILES( TINA, TINA, TIN01 ),
		CHR_FILES( JANLEE, JANLEE, JAN01 ),
		CHR_FILES( KARATE, KARATE, KTE00 ),
		CHR_FILES( RYU, RYU, RYU01 ),
		CHR_FILES( KASUMI, KASUMI, KAS01 ),
		CHR_FILES( GENFU, GENFU, GEN00 ),
		CHR_FILES( HIKA, HIKA, HIK01 ),
		CHR_FILES( BAYMAN, BAYMAN, BAY00 ),
		CHR_FILES( BASS, BASS, BAS01 ),
		CHR_FILES( MAMA, M_MAMA, MAM00 ),
		CHR_FILES( RAIDO, RAIDO, RAI01 ),
		CHR_FILES( LEIFANG, LEIFAN, LEI01 ),
		CHR_FILES( AYANE, AYANE, AYA01 ),
		CHR_FILES( WAKABS, M_WAKABS, WBA00 ),
		CHR_FILES( GENFU, GENFU, IND01 ),
		CHR_FILES( LORAN, M_LORAN, LOR00 ),
		CHR_FILES( TENGU, TENGU, TNG01 ),
	},
	{
		CHR_FILES( ZACK, ZACK, ZAC02 ),
		CHR_FILES( TINA, TINA, TIN02 ),
		CHR_FILES( JANLEE, JANLEE, JAN00 ),
		CHR_FILES( KARATE, KARATE, KTE01 ),
		CHR_FILES( RYU, RYU, RYU02 ),
		CHR_FILES( KASUMI, KASUMI, KAS02 ),
		CHR_FILES( GENFU, GENFU, GEN01 ),
		CHR_FILES( HIKA, HIKA, HIK02 ),
		CHR_FILES( BAYMAN, BAYMAN, BAY02 ),
		CHR_FILES( BASS, BASS, BAS00 ),
		CHR_FILES( MAMA, M_MAMA, MAM00 ),
		CHR_FILES( RAIDO, RAIDO, RAI00 ),
		CHR_FILES( LEIFANG, LEIFAN, LEI00 ),
		CHR_FILES( AYANE, AYANE, AYA02 ),
		CHR_FILES( WAKABS, M_WAKABS, WBA00 ),
		CHR_FILES( IND, IND, IND00 ),
		CHR_FILES( LORAN, M_LORAN, LOR00 ),
		CHR_FILES( TENGU, TENGU, TNG00 ),
	},
	{
		CHR_FILES( ZACK, ZACK, ZAC01 ),
		CHR_FILES( TINA, TINA, TIN00 ),
		CHR_FILES( JANLEE, JANLEE, JAN01 ),
		CHR_FILES( KARATE, KARATE, KTE01 ),
		CHR_FILES( RYU, RYU, RYU00 ),
		CHR_FILES( KASUMI, KASUMI, KAS02 ),
		CHR_FILES( GENFU, GENFU, GEN01 ),
		CHR_FILES( HIKA, HIKA, HIK00 ),
		CHR_FILES( BAYMAN, BAYMAN, BAY01 ),
		CHR_FILES( BASS, BASS, BAS00 ),
		CHR_FILES( MAMA, M_MAMA, MAM00 ),
		CHR_FILES( RAIDO, RAIDO, RAI00 ),
		CHR_FILES( LEIFANG, LEIFAN, LEI02 ),
		CHR_FILES( AYANE, AYANE, AYA00 ),
		CHR_FILES( WAKABS, M_WAKABS, WBA00 ),
		CHR_FILES( IND, IND, IND00 ),
		CHR_FILES( LORAN, M_LORAN, LOR00 ),
		CHR_FILES( TENGU, TENGU, TNG00 ),
	},
	{
		CHR_FILES( ZACK, ZACK, ZAC01 ),
		CHR_FILES( TINA, TINA, TIN00 ),
		CHR_FILES( JANLEE, JANLEE, JAN01 ),
		CHR_FILES( KARATE, KARATE, KTE01 ),
		CHR_FILES( RYU, RYU, RYU00 ),
		CHR_FILES( KASUMI, KASUMI, KAS03 ),
		CHR_FILES( GENFU, GENFU, GEN01 ),
		CHR_FILES( HIKA, HIKA, HIK00 ),
		CHR_FILES( BAYMAN, BAYMAN, BAY01 ),
		CHR_FILES( BASS, BASS, BAS00 ),
		CHR_FILES( MAMA, M_MAMA, MAM00 ),
		CHR_FILES( RAIDO, RAIDO, RAI00 ),
		CHR_FILES( LEIFANG, LEIFAN, LEI01 ),
		CHR_FILES( AYANE, AYANE, AYA00 ),
		CHR_FILES( WAKABS, M_WAKABS, WBA00 ),
		CHR_FILES( IND, IND, IND00 ),
		CHR_FILES( LORAN, M_LORAN, LOR00 ),
		CHR_FILES( TENGU, TENGU, TNG00 ),
	},
	{
		CHR_FILES( ZACK, ZACK, ZAC01 ),
		CHR_FILES( TINA, TINA, TIN00 ),
		CHR_FILES( JANLEE, JANLEE, JAN01 ),
		CHR_FILES( KARATE, KARATE, KTE01 ),
		CHR_FILES( RYU, RYU, RYU00 ),
		CHR_FILES( KASUMI, KASUMI, KAS04 ),
		CHR_FILES( GENFU, GENFU, GEN01 ),
		CHR_FILES( HIKA, HIKA, HIK00 ),
		CHR_FILES( BAYMAN, BAYMAN, BAY01 ),
		CHR_FILES( BASS, BASS, BAS00 ),
		CHR_FILES( MAMA, M_MAMA, MAM00 ),
		CHR_FILES( RAIDO, RAIDO, RAI00 ),
		CHR_FILES( LEIFANG, LEIFAN, LEI01 ),
		CHR_FILES( AYANE, AYANE, AYA00 ),
		CHR_FILES( WAKABS, M_WAKABS, WBA00 ),
		CHR_FILES( IND, IND, IND00 ),
		CHR_FILES( LORAN, M_LORAN, LOR00 ),
		CHR_FILES( TENGU, TENGU, TNG00 ),
	},
} ;

/* a stage's files */
STG_FILE stg_file[STG_MAX] = {
	STG_FILES( 0 ), STG_FILES( 1 ), STG_FILES( 2 ), STG_FILES( 3 ),
	STG_FILES( 4 ), STG_FILES( 5 ), STG_FILES( 6 ), STG_FILES( 7 ),
	STG_FILES( 8 ), STG_FILES( 9 ), STG_FILES( 10 ), STG_FILES( 11 ),
	STG_FILES( 12 ), STG_FILES( 13 ), STG_FILES( 14 ), STG_FILES( 15 ),
	STG_FILES( 16 ), STG_FILES( 17 ), STG_FILES( 18 ), STG_FILES( 19 ),
	STG_FILES( 20 ), STG_FILES( 21 ), STG_FILES( 22 ), STG_FILES( 23 ),
	STG_FILES( 24 ), STG_FILES( 25 ), STG_FILES( 26 ), STG_FILES( 27 ),
	STG_FILES( 28 ), STG_FILES( 29 ), STG_FILES( 30 ), STG_FILES( 31 ),
	STG_FILES( 32 ), STG_FILES( 33 ), STG_FILES( 34 ), STG_FILES( 35 ),
	STG_FILES( 36 ), STG_FILES( 37 ), STG_FILES( 38 ), STG_FILES( 39 ),
	STG_FILES( 40 ),
} ;

/* the same for the story's scenes, with their own motions */
Uint16 chr_file_scene[COSTUME_MAX][FIGHTER_MAX][CHR_FILE_MAX] = {
	{
		CHR_FILES( ZACK, M_ZACK, ZAC01 ),	/* ZACK */
		CHR_FILES( TINA, M_TINA, TIN00 ),	/* TINA */
		CHR_FILES( JANLEE, M_JANLEE, JAN01 ),	/* JANNLEE */
		CHR_FILES( KARATE, M_KARATE, KTE01 ),	/* EIN */
		CHR_FILES( RYU, M_RYU, RYU00 ),	/* HAYABUSA */
		CHR_FILES( KASUMI, M_KASUMI, KAS00 ),	/* KASUMI */
		CHR_FILES( GENFU, M_GENFU, GEN01 ),	/* GENFU */
		CHR_FILES( HIKA, M_HIKA, HIK00 ),	/* HELENA */
		CHR_FILES( BAYMAN, M_BAYMAN, BAY01 ),	/* LEON */
		CHR_FILES( BASS, M_BASS, BAS00 ),	/* BASS */
		CHR_FILES( MAMA, M_MAMA, MAM00 ),	/* MAM */
		CHR_FILES( KASUMI, M_KASUMI, KAS00 ),	/* RAIDOU */
		CHR_FILES( LEIFANG, M_LEIFAN, LEI01 ),	/* LEIFANG */
		CHR_FILES( AYANE, M_AYANE, AYA00 ),	/* AYANE */
		CHR_FILES( WAKABS, M_WAKABS, WBA00 ),	/* WAKABASS */
		CHR_FILES( IND, M_IND, IND00 ),	/* INDIA */
		CHR_FILES( LORAN, M_LORAN, LOR00 ),	/* ROLAND */
		CHR_FILES( TENGU, M_TENGU, TNG00 ),	/* BANKOTSUBOU */
	},
	{
		CHR_FILES( ZACK, M_ZACK, ZAC00 ),
		CHR_FILES( TINA, M_TINA, TIN01 ),
		CHR_FILES( JANLEE, M_JANLEE, JAN01 ),
		CHR_FILES( KARATE, M_KARATE, KTE00 ),
		CHR_FILES( RYU, M_RYU, RYU01 ),
		CHR_FILES( KASUMI, M_KASUMI, KAS01 ),
		CHR_FILES( GENFU, M_GENFU, GEN00 ),
		CHR_FILES( HIKA, M_HIKA, HIK01 ),
		CHR_FILES( BAYMAN, M_BAYMAN, BAY00 ),
		CHR_FILES( BASS, M_BASS, BAS01 ),
		CHR_FILES( MAMA, M_MAMA, MAM00 ),
		CHR_FILES( KASUMI, M_KASUMI, KAS01 ),
		CHR_FILES( LEIFANG, M_LEIFAN, LEI01 ),
		CHR_FILES( AYANE, M_AYANE, AYA01 ),
		CHR_FILES( WAKABS, M_WAKABS, WBA00 ),
		CHR_FILES( GENFU, M_GENFU, IND01 ),
		CHR_FILES( LORAN, M_LORAN, LOR00 ),
		CHR_FILES( TENGU, M_TENGU, TNG01 ),
	},
	{
		CHR_FILES( ZACK, M_ZACK, ZAC02 ),
		CHR_FILES( TINA, M_TINA, TIN02 ),
		CHR_FILES( JANLEE, M_JANLEE, JAN00 ),
		CHR_FILES( KARATE, M_KARATE, KTE01 ),
		CHR_FILES( RYU, M_RYU, RYU02 ),
		CHR_FILES( KASUMI, M_KASUMI, KAS02 ),
		CHR_FILES( GENFU, M_GENFU, GEN01 ),
		CHR_FILES( HIKA, M_HIKA, HIK02 ),
		CHR_FILES( BAYMAN, M_BAYMAN, BAY02 ),
		CHR_FILES( BASS, M_BASS, BAS00 ),
		CHR_FILES( MAMA, M_MAMA, MAM00 ),
		CHR_FILES( KASUMI, M_KASUMI, KAS00 ),
		CHR_FILES( LEIFANG, M_LEIFAN, LEI00 ),
		CHR_FILES( AYANE, M_AYANE, AYA02 ),
		CHR_FILES( WAKABS, M_WAKABS, WBA00 ),
		CHR_FILES( IND, M_IND, IND00 ),
		CHR_FILES( LORAN, M_LORAN, LOR00 ),
		CHR_FILES( TENGU, M_TENGU, TNG00 ),
	},
	{
		CHR_FILES( ZACK, M_ZACK, ZAC01 ),
		CHR_FILES( TINA, M_TINA, TIN00 ),
		CHR_FILES( JANLEE, M_JANLEE, JAN01 ),
		CHR_FILES( KARATE, M_KARATE, KTE01 ),
		CHR_FILES( RYU, M_RYU, RYU00 ),
		CHR_FILES( KASUMI, M_KASUMI, KAS02 ),
		CHR_FILES( GENFU, M_GENFU, GEN01 ),
		CHR_FILES( HIKA, M_HIKA, HIK00 ),
		CHR_FILES( BAYMAN, M_BAYMAN, BAY01 ),
		CHR_FILES( BASS, M_BASS, BAS00 ),
		CHR_FILES( MAMA, M_MAMA, MAM00 ),
		CHR_FILES( KASUMI, M_KASUMI, KAS00 ),
		CHR_FILES( LEIFANG, M_LEIFAN, LEI02 ),
		CHR_FILES( AYANE, M_AYANE, AYA00 ),
		CHR_FILES( WAKABS, M_WAKABS, WBA00 ),
		CHR_FILES( IND, M_IND, IND00 ),
		CHR_FILES( LORAN, M_LORAN, LOR00 ),
		CHR_FILES( TENGU, M_TENGU, TNG00 ),
	},
	{
		CHR_FILES( ZACK, M_ZACK, ZAC01 ),
		CHR_FILES( TINA, M_TINA, TIN00 ),
		CHR_FILES( JANLEE, M_JANLEE, JAN01 ),
		CHR_FILES( KARATE, M_KARATE, KTE01 ),
		CHR_FILES( RYU, M_RYU, RYU00 ),
		CHR_FILES( KASUMI, M_KASUMI, KAS03 ),
		CHR_FILES( GENFU, M_GENFU, GEN01 ),
		CHR_FILES( HIKA, M_HIKA, HIK00 ),
		CHR_FILES( BAYMAN, M_BAYMAN, BAY01 ),
		CHR_FILES( BASS, M_BASS, BAS00 ),
		CHR_FILES( MAMA, M_MAMA, MAM00 ),
		CHR_FILES( KASUMI, M_KASUMI, KAS00 ),
		CHR_FILES( LEIFANG, M_LEIFAN, LEI01 ),
		CHR_FILES( AYANE, M_AYANE, AYA00 ),
		CHR_FILES( WAKABS, M_WAKABS, WBA00 ),
		CHR_FILES( IND, M_IND, IND00 ),
		CHR_FILES( LORAN, M_LORAN, LOR00 ),
		CHR_FILES( TENGU, M_TENGU, TNG00 ),
	},
	{
		CHR_FILES( ZACK, M_ZACK, ZAC01 ),
		CHR_FILES( TINA, M_TINA, TIN00 ),
		CHR_FILES( JANLEE, M_JANLEE, JAN01 ),
		CHR_FILES( KARATE, M_KARATE, KTE01 ),
		CHR_FILES( RYU, M_RYU, RYU00 ),
		CHR_FILES( KASUMI, M_KASUMI, KAS04 ),
		CHR_FILES( GENFU, M_GENFU, GEN01 ),
		CHR_FILES( HIKA, M_HIKA, HIK00 ),
		CHR_FILES( BAYMAN, M_BAYMAN, BAY01 ),
		CHR_FILES( BASS, M_BASS, BAS00 ),
		CHR_FILES( MAMA, M_MAMA, MAM00 ),
		CHR_FILES( KASUMI, M_KASUMI, KAS00 ),
		CHR_FILES( LEIFANG, M_LEIFAN, LEI01 ),
		CHR_FILES( AYANE, M_AYANE, AYA00 ),
		CHR_FILES( WAKABS, M_WAKABS, WBA00 ),
		CHR_FILES( IND, M_IND, IND00 ),
		CHR_FILES( LORAN, M_LORAN, LOR00 ),
		CHR_FILES( TENGU, M_TENGU, TNG00 ),
	},
} ;

/* the entrance motions a fighter loads over its motions, for a match and for the story's scenes */
Uint16 ep_file[2][FIGHTER_MAX][EP_FILE_MAX] = {
	{
		EP_FILES( EP_KL ),	/* ZACK */
		EP_FILES( EP_TN ),	/* TINA */
		EP_FILES( EP_LU ),	/* JANNLEE */
		EP_FILES( EP_KT ),	/* EIN */
		EP_FILES( EP_KM ),	/* HAYABUSA */
		EP_FILES( EP_KS ),	/* KASUMI */
		EP_FILES( EP_FA ),	/* GENFU */
		EP_FILES( EP_HI ),	/* HELENA */
		EP_FILES( EP_GY ),	/* LEON */
		EP_FILES( EP_BA ),	/* BASS */
		EP_FILES( EP_KS ),	/* MAM */
		EP_FILES( EP_KS ),	/* RAIDOU */
		EP_FILES( EP_LE ),	/* LEIFANG */
		EP_FILES( EP_AY ),	/* AYANE */
		EP_FILES( EP_KS ),	/* WAKABASS */
		EP_FILES( EP_KS ),	/* INDIA */
		EP_FILES( EP_KS ),	/* ROLAND */
		EP_FILES( EP_TG ),	/* BANKOTSUBOU */
	},
	{
		EP_FILES( EPM_KL ),
		EP_FILES( EPM_TN ),
		EP_FILES( EPM_LU ),
		EP_FILES( EPM_KT ),
		EP_FILES( EPM_KM ),
		EP_FILES( EPM_KS ),
		EP_FILES( EPM_FA ),
		EP_FILES( EPM_HI ),
		EP_FILES( EPM_GY ),
		EP_FILES( EPM_BA ),
		EP_FILES( EPM_KS ),
		EP_FILES( EPM_KS ),
		EP_FILES( EPM_LE ),
		EP_FILES( EPM_AY ),
		EP_FILES( EPM_KS ),
		EP_FILES( EPM_KS ),
		EP_FILES( EPM_KS ),
		EP_FILES( EPM_TG ),
	},
} ;

/* where a slot's textures start in the common textures: the fighters' slots, then the stages' */
Uint32 chr_tex_ofs[CHR_SLOT_MAX + STG_SLOT_MAX] = {
	0x200, 0x280, 0x300, 0x380,
	0x400, 0x500,
} ;

/* where each slot's files are loaded */
Uint32 chr_adr[CHR_SLOT_MAX][CHR_ADR_MAX] = {
	{ 0x0C5A0000, 0x0D000000, 0x0D800000, 0x0DB80000, 0x0D8D0000 },
	{ 0x0C5E0000, 0x0D200000, 0x0D8E0000, 0x0DC20000, 0x0D9B0000 },
	{ 0x0C620000, 0x0D400000, 0x0D9C0000, 0x0DCC0000, 0x0DA90000 },
	{ 0x0C660000, 0x0D600000, 0x0DAA0000, 0x0DD60000, 0x0DB70000 },
} ;

STG_ADR stg_adr[STG_SLOT_MAX] = {
	{ 0x0C6A0000, 0x0C7A0000 },
	{ 0x0C820000, 0x0C920000 },
} ;

/* where in its motions a fighter's entrance motion goes: for a match, for the story's scenes, and a third row that no
   call asks for */
Uint32 ep_ofs[3][FIGHTER_MAX] = {
	{
		0x14A5CC, 0x1B9450, 0x1362EC, 0x11CFF0, 0x180ECC, 0x1A4C00,
		0x13C164, 0x174B2C, 0x1B8384, 0x1C889C, 0x1A4C00, 0x1A4C00,
		0x1B2CDC, 0x159094, 0x1A4C00, 0x1A4C00, 0x1A4C00, 0x1059E8,
	},
	{
		0x023050, 0x01C60C, 0x014410, 0x03ACEC, 0x02D0D4, 0x075224,
		0x018890, 0x04D660, 0x0287CC, 0x022D64, 0x00FD3C, 0x075224,
		0x02DBE0, 0x034140, 0x00F2E0, 0x075224, 0x011CC4, 0x02C8A8,
	},
	{
		0x007354, 0x004904, 0x005E58, 0x0048E8, 0x002FD4, 0x004A0C,
		0x0052F4, 0x0075AC, 0x005938, 0x004B20, 0x001AAC, 0x004A0C,
		0x00CB34, 0x004268, 0x001F08, 0x004A0C, 0x001AAC, 0x005F54,
	},
} ;

/* the fighters with one, in the same three rows */
Uint8 ep_use[3][FIGHTER_MAX] = {
	{ 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1 },
	{ 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
} ;

/****************************************************************/
/*			Work												*/
/****************************************************************/
MODEL_FILE *chr_model[CHR_SLOT_MAX] ;
MODEL_FILE *stg_model[STG_SLOT_MAX] ;
MODEL_FILE *efc_model ;
MODEL_FILE *fix_model ;
TEX_LOAD chr_tex[CHR_SLOT_MAX] ;
TEX_LOAD stg_tex[STG_SLOT_MAX] ;
LOAD_WORK load ;
Uint8 chr_slot_no[CHR_SLOT_MAX] ;
Sint32 spr_movie ;
Uint8 chr_ready[2][2] ;
Uint8 tex_error[LOAD_MAX][2] ;
Sint32 unk_0C2426BC[2] ;		/* never used */
LOAD_WORK load_save ;			/* what load_retry loads again */
Uint8 load_retry_step ;			/* 1 while it loads, then 2 */
Uint8 unk_0C2426F1 ;			/* set once all is loaded again; never read */


/****************************************************************/
/*			The common data										*/
/****************************************************************/
/* the effects' models and textures */
void efc_load( void )
{
	Sint32 i ;
	MODEL_TEX *tex ;

	file_load( LOAD_ADDR( EFC_ADR ), FILE_NAME( FILE_EFC0_CHR ) ) ;
	file_load( TEX_BUF, FILE_NAME( FILE_EFC0_BIN ) ) ;
	efc_model = ( MODEL_FILE * )EFC_ADR ;
	efc_model->base = efc_model->base + EFC_ADR ;
	efc_model->tex = efc_model->tex + EFC_ADR ;
	efc_model->obj = efc_model->obj + EFC_ADR ;
	for( i = 0 ; i < efc_model->obj_num ; i ++ ) {
		MODEL_OBJ( efc_model )[i] = MODEL_OBJ( efc_model )[i] + efc_model->base - MODEL_OBJ_ORG ;
		efc_obj[i] = ( Sint32 * )MODEL_OBJ( efc_model )[i] ;
	}
	tex = MODEL_TEXS( efc_model ) ;
	for( i = 0 ; i < efc_model->tex_num ; i ++ ) {
		efc_thd[i].width = tex->width ;
		efc_thd[i].height = tex->height ;
		efc_thd[i].type = tex->type ;
		efc_thd[i].address = tex->adr + 0x800000 ;
		efc_thd[i].globl_index = 0 ;
		tex ++ ;
	}
	efc_mono() ;
	stg_env_load( -1 ) ;
	nlSetCommonTextureOffset( EFC_TEX_OFS ) ;
	for( i = 0 ; i < efc_model->obj_num ; i ++ ) nlObjPutLoadTexture( efc_obj[i], &efc_thd[0] ) ;

	file_load( LOAD_ADDR( FIX_ADR ), FILE_NAME( FILE_FIX_CHR ) ) ;
	file_load( TEX_BUF, FILE_NAME( FILE_FIX_BIN ) ) ;
	fix_model = ( MODEL_FILE * )FIX_ADR ;
	fix_model->base = fix_model->base + FIX_ADR ;
	fix_model->tex = fix_model->tex + FIX_ADR ;
	fix_model->obj = fix_model->obj + FIX_ADR ;
	for( i = 0 ; i < fix_model->obj_num ; i ++ ) {
		MODEL_OBJ( fix_model )[i] = MODEL_OBJ( fix_model )[i] + fix_model->base - MODEL_OBJ_ORG ;
		fix_obj[i] = ( Sint32 * )MODEL_OBJ( fix_model )[i] ;
	}
	tex = MODEL_TEXS( fix_model ) ;
	for( i = 0 ; i < fix_model->tex_num ; i ++ ) {
		fix_thd[i].width = tex->width ;
		fix_thd[i].height = tex->height ;
		fix_thd[i].type = tex->type ;
		fix_thd[i].address = tex->adr + 0x800000 ;
		fix_thd[i].globl_index = 0 ;
		tex ++ ;
	}
	nlSetCommonTextureOffset( FIX_TEX_OFS ) ;
	fix_obj_make( 0 ) ;
	for( i = 0 ; i < fix_model->obj_num ; i ++ ) nlObjPutLoadTexture( fix_obj[i], &fix_thd[0] ) ;
	nlSetCommonTextureOffset( 0 ) ;
	efc_blend_init( 0 ) ;
}

/* the font's 512x64 texture, made of eight 64x64 blocks of the test sprites' 512x512 one */
#define FONT_BLOCK		( 64 * 64 )

#define FONT_BLOCK_COPY() { \
	for( i = 0 ; i < FONT_BLOCK ; i ++ ) *dst ++ = *src ++ ; \
}

static void font_tex_make( void )
{
	Uint16 *src, *dst ;
	Uint32 adr ;
	Uint32 i ;

	src = ( Uint16 * )spr_test_tex[0].address ;
	src += 0x30000 ;
	dst = ( Uint16 * )spr_font_tex[0].address ;
	adr = ( Uint32 )dst ;
	src += FONT_BLOCK * 5 ;
	FONT_BLOCK_COPY() ;
	src += FONT_BLOCK ;
	FONT_BLOCK_COPY() ;
	src += FONT_BLOCK * 5 ;
	FONT_BLOCK_COPY() ;
	src += FONT_BLOCK ;
	FONT_BLOCK_COPY() ;
	src += FONT_BLOCK * 21 ;
	FONT_BLOCK_COPY() ;
	src += FONT_BLOCK ;
	FONT_BLOCK_COPY() ;
	src += FONT_BLOCK * 5 ;
	FONT_BLOCK_COPY() ;
	src += FONT_BLOCK ;
	FONT_BLOCK_COPY() ;
	cache_purge( adr, 0x10000 ) ;
}

/* what a game uses: the common motions, the sprites, the font and the effects */
void game_data_load( void )
{
	common_data_load() ;
	common_reloc() ;
	file_load( ( void * )0xADF04000, FILE_NAME( FILE_SPR_SELECT ) ) ;
	file_load( ( void * )0xADE10000, FILE_NAME( FILE_SPR_SEL_ETC ) ) ;
	nlSetCommonTextureOffset( 0 ) ;
	nlSpriteLoadTexture( spr_game_tex, NULL ) ;
	spr_game_init( 0 ) ;
	file_load( TEX_BUF, FILE_NAME( FILE_SPR_GAME_ETC ) ) ;
	nlSetCommonTextureOffset( SPR_ETC_TEX_OFS ) ;
	nlSpriteLoadTexture( spr_game_etc_tex, NULL ) ;
	spr_game_etc_init( 0 ) ;
	file_load( TEX_BUF, FILE_NAME( FILE_SPR_BASE ) ) ;
	file_load( ( void * )0xADE60000, FILE_NAME( FILE_SPR_TEST ) ) ;
	font_tex_make() ;
	nlSetCommonTextureOffset( FONT_TEX_OFS ) ;
	nlSpriteLoadTexture( spr_font_tex, NULL ) ;
	spr_font_init( 0 ) ;
	efc_load() ;
}

/* the common motions, and the game's sprites read */
void common_data_load( void )
{
	file_load( ( void * )0xAC3A0000, FILE_NAME( FILE_COMON_MOT ) ) ;
	file_load( ( void * )0xAC560000, FILE_NAME( FILE_ANIME_CM_BIN ) ) ;
	ep_load( 0, 0, 0 ) ;
	file_load( TEX_BUF, FILE_NAME( FILE_SPR_GAME ) ) ;
	spr_game_make( 0 ) ;
}

/* what the attract mode uses */
void demo_data_load( void )
{
	game_tex_init() ;
	load_init() ;
	file_load( TEX_BUF, FILE_NAME( FILE_SPR_RANKING ) ) ;
	file_load( ( void * )0xADF00000, FILE_NAME( FILE_SPR_PATCH_TEST ) ) ;
	nlSetCommonTextureOffset( SPR_ETC_TEX_OFS ) ;
	nlSpriteLoadTexture( spr_ranking_tex, NULL ) ;
	file_load( TEX_BUF, FILE_NAME( FILE_SPR_DEMO ) ) ;
	nlSetCommonTextureOffset( 0 ) ;
	spr_demo_make( 0 ) ;
	nlSpriteLoadTexture( spr_demo_tex, NULL ) ;
	spr_demo_init( 0 ) ;
	file_load( TEX_BUF, FILE_NAME( FILE_SPR_BASE ) ) ;
	file_load( ( void * )0xADE60000, FILE_NAME( FILE_SPR_TEST ) ) ;
	font_tex_make() ;
	nlSetCommonTextureOffset( FONT_TEX_OFS ) ;
	nlSpriteLoadTexture( spr_font_tex, NULL ) ;
	spr_font_init( 0 ) ;
	efc_load() ;
}


/****************************************************************/
/*			The models											*/
/****************************************************************/
/* a fighter's model file, as loaded: its offsets made addresses, its objects and textures listed */
void chr_model_reloc( Sint32 slot )
{
	Uint32 adr[CHR_SLOT_MAX] = { 0x0D800000, 0x0D8E0000, 0x0D9C0000, 0x0DAA0000 } ;
	Uint32 i ;
	MODEL_TEX *tex ;

	chr_model[slot] = ( MODEL_FILE * )adr[slot] ;
	chr_model[slot]->base = chr_model[slot]->base + adr[slot] ;
	chr_model[slot]->tex = chr_model[slot]->tex + adr[slot] ;
	chr_model[slot]->obj = chr_model[slot]->obj + adr[slot] ;
	for( i = 0 ; i < chr_model[slot]->obj_num ; i ++ ) {
		MODEL_OBJ( chr_model[slot] )[i] = MODEL_OBJ( chr_model[slot] )[i] + chr_model[slot]->base - CHR_OBJ_ORG ;
		chr_obj[slot][i] = ( Sint32 * )MODEL_OBJ( chr_model[slot] )[i] ;
	}
	tex = MODEL_TEXS( chr_model[slot] ) ;
	for( i = 0 ; i < chr_model[slot]->tex_num ; i ++ ) {
		chr_thd[slot][i].width = tex->width ;
		chr_thd[slot][i].height = tex->height ;
		chr_thd[slot][i].type = tex->type ;
		chr_thd[slot][i].address = tex->adr + 0xC00000 ;
		chr_thd[slot][i].globl_index = 0 ;
		tex ++ ;
	}
}

/* a stage's */
void stg_model_reloc( Sint32 slot )
{
	Uint32 adr[STG_SLOT_MAX] = { 0x0C6A0000, 0x0C820000 } ;
	Uint32 i ;
	MODEL_TEX *tex ;

	stg_model[slot] = ( MODEL_FILE * )adr[slot] ;
	stg_model[slot]->base = stg_model[slot]->base + adr[slot] ;
	stg_model[slot]->tex = stg_model[slot]->tex + adr[slot] ;
	stg_model[slot]->obj = stg_model[slot]->obj + adr[slot] ;
	for( i = 0 ; i < stg_model[slot]->obj_num ; i ++ ) {
		MODEL_OBJ( stg_model[slot] )[i] = MODEL_OBJ( stg_model[slot] )[i] + stg_model[slot]->base - MODEL_OBJ_ORG ;
		stg_obj[slot][i] = ( Sint32 * )MODEL_OBJ( stg_model[slot] )[i] ;
	}
	tex = MODEL_TEXS( stg_model[slot] ) ;
	for( i = 0 ; i < stg_model[slot]->tex_num ; i ++ ) {
		stg_thd[slot][i].width = tex->width ;
		stg_thd[slot][i].height = tex->height ;
		stg_thd[slot][i].type = tex->type ;
		stg_thd[slot][i].address = tex->adr + 0x800000 ;
		stg_thd[slot][i].globl_index = 0 ;
		tex ++ ;
	}
}

/* every slot's textures freed, in one go */
void model_tex_free_all( void )
{
	Sint32 slot ;
	Uint32 i ;

	for( slot = 0 ; slot < CHR_SLOT_MAX ; slot ++ ) {
		if( chr_tex[slot].state != TEX_NONE ) {
			chr_env_free( slot ) ;
			nlSetCommonTextureOffset( chr_tex[slot].ofs ) ;
			for( i = 0 ; i < chr_model[slot]->obj_num ; i ++ ) nlObjPutFreeTexture( chr_obj[slot][i] ) ;
			chr_tex[slot].state = TEX_NONE ;
		}
	}
	for( slot = 0 ; slot < STG_SLOT_MAX ; slot ++ ) {
		if( stg_tex[slot].state != TEX_NONE ) {
			nlSetCommonTextureOffset( stg_tex[slot].ofs ) ;
			for( i = 0 ; i < stg_model[slot]->obj_num ; i ++ ) nlObjPutFreeTexture( stg_obj[slot][i] ) ;
			stg_tex[slot].state = TEX_NONE ;
		}
	}
}

/* a fighter's textures freed, over four frames */
void chr_tex_free( Sint32 slot )
{
	Sint32 step ;
	Uint32 i, n, no ;

	if( chr_tex[slot].state != TEX_NONE ) {
		chr_env_free( slot ) ;
		nlSetCommonTextureOffset( chr_tex[slot].ofs ) ;
		no = 0 ;
		for( step = 0 ; step < TEX_STEP ; step ++ ) {
			task_sleep( 1 ) ;
			if( step < TEX_STEP - 1 ) n = ( chr_model[slot]->obj_num / TEX_STEP ) * ( step + 1 ) ;
			else n = chr_model[slot]->obj_num ;
			for( i = no ; i < n ; i ++ ) nlObjPutFreeTexture( chr_obj[slot][i] ) ;
			no = i ;
		}
		chr_tex[slot].state = TEX_NONE ;
	}
}

/* a stage's; its state is left as it was */
void stg_tex_free( Sint32 slot )
{
	Sint32 step ;
	Uint32 i, n, no ;

	if( stg_tex[slot].state != TEX_NONE ) {
		stg_env_free( slot ) ;
		nlSetCommonTextureOffset( stg_tex[slot].ofs ) ;
		no = 0 ;
		for( step = 0 ; step < TEX_STEP ; step ++ ) {
			task_sleep( 1 ) ;
			if( step < TEX_STEP - 1 ) n = ( stg_model[slot]->obj_num / TEX_STEP ) * ( step + 1 ) ;
			else n = stg_model[slot]->obj_num ;
			for( i = no ; i < n ; i ++ ) nlObjPutFreeTexture( stg_obj[slot][i] ) ;
			no = i ;
		}
	}
}


/****************************************************************/
/*			The loader: its requests							*/
/****************************************************************/
/* nothing loaded, nothing asked for */
void load_init( void )
{
	Uint32 i ;

	chr_tex[0].state = TEX_NONE ;
	chr_tex[1].state = TEX_NONE ;
	chr_tex[2].state = TEX_NONE ;
	chr_tex[3].state = TEX_NONE ;
	stg_tex[0].state = TEX_NONE ;
	stg_tex[1].state = TEX_NONE ;
	load.run = 0 ;
	load.no_sleep = 0 ;
	for( i = 0 ; i < LOAD_MAX ; i ++ ) {
		load.req[i][0] = 0 ;
		load.req[i][1] = 0 ;
		load.no[i][0] = LOAD_NONE ;
		load.no[i][1] = LOAD_NONE ;
		load.costume[i][0] = LOAD_NONE ;
		load.costume[i][1] = LOAD_NONE ;
		load.scene[i][0] = 0 ;
		load.scene[i][1] = 0 ;
		load.now_no[i][0] = LOAD_NONE ;
		load.now_no[i][1] = LOAD_NONE ;
		load.now_costume[i][0] = LOAD_NONE ;
		load.now_costume[i][1] = LOAD_NONE ;
		load.now_scene[i][0] = 0 ;
		load.now_scene[i][1] = 0 ;
	}
	spr_movie = 0 ;
	for( i = 0 ; i < PL_MAX ; i ++ ) {
		chr_ready[i][0] = 0 ;
		chr_ready[i][1] = 0 ;
	}
	for( i = 0 ; i < LOAD_MAX ; i ++ ) {
		tex_error[i][0] = 0 ;
		tex_error[i][1] = 0 ;
	}
}

/* asks for a fighter in side pl's slot no, -1 for the one not in use; scene 1 for the story's scenes, with their motions */
void load_chr_req( Sint8 no, Uint8 scene, Uint8 pl, Uint8 chr, Uint8 costume )
{
	Uint8 n ;

	if( no == -1 ) n = PARTNER_NO( pl_info[pl].slot ) ;
	else n = no >> 1 ;
	load.req[pl][n] = 1 ;
	load.no[pl][n] = chr ;
	load.costume[pl][n] = costume ;
	load.scene[pl][n] = scene ;
}

/* asks for a stage in slot no; -1 for the one not in use */
void load_stg_req( Sint8 no, Uint8 stg )
{
	Uint8 n ;

	if( no == -1 ) n = stg_bank ^ 1 ;
	else n = no & 1 ;
	load.req[LOAD_STG][n] = 1 ;
	load.no[LOAD_STG][n] = stg ;
	load.scene[LOAD_STG][n] = 0 ;
}

/* starts the loader on what was asked for, waiting for it to end or not */
void load_start( Sint32 wait )
{
	load.run = 1 ;
	task_create( load_task, TASK_LOAD ) ;
	if( wait ) {
		while( 1 ) {
			task_sleep( 1 ) ;
			if( load.run == 0 ) break ;
		}
	}
}

/* the loader stopped, and the textures of a slot it was at freed. a is not read, nor what no is left at */
void load_cancel( Sint32 a )
{
	Sint32 i, j ;
	Uint32 k, n, no ;

	load.run = 0 ;
	load.no_sleep = 0 ;
	for( i = 0 ; i < LOAD_MAX ; i ++ ) {
		for( j = 0 ; j < 2 ; j ++ ) load.req[i][j] = 0 ;
	}
	for( i = 0 ; i < CHR_SLOT_MAX ; i ++ ) {
		if( chr_tex[i].state == TEX_LOADING ) {
			chr_env_free( i ) ;
			if( chr_tex[i].cnt ) {
				nlSetCommonTextureOffset( chr_tex[i].ofs ) ;
				n = chr_tex[i].cnt ;
				for( k = 0 ; k < n ; k ++ ) nlObjPutFreeTexture( chr_obj[i][k] ) ;
				no = k ;
			}
			chr_tex[i].state = TEX_NONE ;
		}
		else if( chr_tex[i].state == TEX_FREEING ) {
			if( chr_tex[i].cnt ) {
				chr_env_free( i ) ;
				no = chr_tex[i].cnt ;
				nlSetCommonTextureOffset( chr_tex[i].ofs ) ;
				n = chr_model[i]->obj_num ;
				nlSetCommonTextureOffset( chr_tex[i].ofs ) ;
				for( k = no ; k < n ; k ++ ) nlObjPutFreeTexture( chr_obj[i][k] ) ;
				no = k ;
			}
			chr_tex[i].state = TEX_NONE ;
		}
	}
	for( i = 0 ; i < STG_SLOT_MAX ; i ++ ) {
		if( stg_tex[i].state == TEX_LOADING ) {
			stg_env_free( i ) ;
			if( stg_tex[i].cnt ) {
				n = stg_tex[i].cnt ;
				nlSetCommonTextureOffset( stg_tex[i].ofs ) ;
				for( k = 0 ; k < n ; k ++ ) nlObjPutFreeTexture( stg_obj[i][k] ) ;
				no = k ;
			}
			stg_tex[i].state = TEX_NONE ;
		}
		else if( stg_tex[i].state == TEX_FREEING ) {
			if( stg_tex[i].cnt ) {
				no = stg_tex[i].cnt ;
				nlSetCommonTextureOffset( stg_tex[i].ofs ) ;
				n = stg_model[i]->obj_num ;
				nlSetCommonTextureOffset( stg_tex[i].ofs ) ;
				for( k = no ; k < n ; k ++ ) nlObjPutFreeTexture( stg_obj[i][k] ) ;
				no = k ;
			}
			stg_tex[i].state = TEX_NONE ;
		}
	}
}

/* waits for the loader to end, at full speed */
void load_wait( void )
{
	load.no_sleep = 1 ;
	while( 1 ) {
		task_sleep( 1 ) ;
		if( load.run == 0 ) break ;
	}
}


/****************************************************************/
/*			The loader's task									*/
/****************************************************************/
/* loads what is asked for, one step each frame, till no request is left */
void load_task( void )
{
	Uint32 step ;
	Uint32 no ;				/* the first object of the step */
	Uint32 cnt ;			/* four steps of textures */
	Sint32 i, j ;
	Uint32 k ;
	Uint32 n, ofs ;
	Uint8 find ;
	Uint8 kind, slot, chr, costume, scene ;
	Uint8 err ;

	step = LS_REQ ;
	while( load.run == 1 ) {
		switch( step ) {
		case LS_REQ :
			find = 0 ;
			for( i = 0 ; i < LOAD_MAX ; i ++ ) {
				if( find ) break ;
				for( j = 0 ; j < 2 ; j ++ ) {
					if( load.req[i][j] == 1 ) {
						load.req[i][j] = 0 ;
						kind = i ;
						find = 1 ;
						if( i != LOAD_STG ) slot = j * 2 + i ;
						else slot = j ;
						scene = load.scene[i][j] ;
						chr = load.no[i][j] ;
						costume = load.costume[i][j] ;
						load.now_no[i][j] = LOAD_NONE ;
						load.now_costume[i][j] = LOAD_NONE ;
						load.now_scene[i][j] = 0 ;
						if( i != LOAD_STG ) chr_ready[i][j] = 0 ;
						err = 0 ;
						break ;
					}
				}
			}
			if( find ) {
				if( kind != LOAD_STG ) {
					chr_env_free( slot ) ;
					nlSetCommonTextureOffset( chr_tex[slot].ofs ) ;
					no = 0 ;
					cnt = 0 ;
				}
				else {
					stg_env_free( slot ) ;
					nlSetCommonTextureOffset( stg_tex[slot].ofs ) ;
					no = 0 ;
					cnt = 0 ;
				}
				step = LS_FREE ;
			}
			else load.run = 0 ;
			continue ;

		case LS_FREE :
			if( kind != LOAD_STG ) {
				if( chr_tex[slot].state != TEX_NONE ) {
					chr_tex[slot].state = TEX_FREEING ;
					chr_tex[slot].cnt = 0 ;
					if( cnt < TEX_STEP ) {
						if( cnt < TEX_STEP - 1 ) n = ( chr_model[slot]->obj_num / TEX_STEP ) * ( cnt + 1 ) ;
						else n = chr_model[slot]->obj_num ;
						nlSetCommonTextureOffset( chr_tex[slot].ofs ) ;
						for( k = no ; k < n ; k ++ ) nlObjPutFreeTexture( chr_obj[slot][k] ) ;
						no = k ;
						chr_tex[slot].cnt = no ;
						cnt ++ ;
					}
					else {
						chr_tex[slot].state = TEX_NONE ;
						step = LS_FILE1 ;
					}
				}
				else step = LS_FILE1 ;
			}
			else {
				if( stg_tex[slot].state != TEX_NONE ) {
					stg_tex[slot].state = TEX_FREEING ;
					stg_tex[slot].cnt = 0 ;
					if( cnt < TEX_STEP ) {
						if( cnt < TEX_STEP - 1 ) n = ( stg_model[slot]->obj_num / TEX_STEP ) * ( cnt + 1 ) ;
						else n = stg_model[slot]->obj_num ;
						nlSetCommonTextureOffset( stg_tex[slot].ofs ) ;
						for( k = no ; k < n ; k ++ ) nlObjPutFreeTexture( stg_obj[slot][k] ) ;
						no = k ;
						stg_tex[slot].cnt = no ;
						cnt ++ ;
					}
					else {
						stg_tex[slot].state = TEX_NONE ;
						step = LS_FILE1 ;
					}
				}
				else step = LS_FILE1 ;
			}
			break ;

		case LS_FILE1 :
			if( kind != LOAD_STG ) {
				if( scene != 1 ) file_load_start( LOAD_ADDR( chr_adr[slot][CHR_ADR_MOVE] ), FILE_NAME( chr_file[costume][chr][CHR_FILE_MOVE] ) ) ;
				else file_load_start( LOAD_ADDR( chr_adr[slot][CHR_ADR_MOVE] ), FILE_NAME( chr_file_scene[costume][chr][CHR_FILE_MOVE] ) ) ;
			}
			else file_load_start( LOAD_ADDR( stg_adr[slot].model ), FILE_NAME( stg_file[chr].model ) ) ;
			step = LS_FILE2 ;
			break ;

		case LS_FILE2 :
			if( nlaCheckWaitROMDMA() ) {
				if( kind != LOAD_STG ) {
					chr_slot_no[slot] = chr ;
					if( scene != 1 ) file_load_start( LOAD_ADDR( chr_adr[slot][CHR_ADR_MOTION] ), FILE_NAME( chr_file[costume][chr][CHR_FILE_MOTION] ) ) ;
					else file_load_start( LOAD_ADDR( chr_adr[slot][CHR_ADR_MOTION] ), FILE_NAME( chr_file_scene[costume][chr][CHR_FILE_MOTION] ) ) ;
					step = LS_EP ;
				}
				else {
					file_load_start( LOAD_ADDR( stg_adr[slot].dat ), FILE_NAME( stg_file[chr].dat ) ) ;
					step = LS_MODEL ;
				}
			}
			break ;

		case LS_EP :
			if( kind != LOAD_STG ) {
				if( nlaCheckWaitROMDMA() ) {
					ep_load( scene, chr + 1, slot ) ;
					step = LS_MODEL ;
				}
			}
			else step = LS_MODEL ;
			break ;

		case LS_MODEL :
			if( kind != LOAD_STG ) {
				if( scene != 1 ) file_load_start( LOAD_ADDR( chr_adr[slot][CHR_ADR_MODEL] ), FILE_NAME( chr_file[costume][chr][CHR_FILE_MODEL] ) ) ;
				else file_load_start( LOAD_ADDR( chr_adr[slot][CHR_ADR_MODEL] ), FILE_NAME( chr_file_scene[costume][chr][CHR_FILE_MODEL] ) ) ;
				step = LS_APV ;
			}
			else {
				if( nlaCheckWaitROMDMA() ) {
					file_load_start( TEX_BUF, FILE_NAME( stg_file[chr].tex ) ) ;
					step = LS_STG ;
				}
			}
			break ;

		case LS_STG :
			if( nlaCheckWaitROMDMA() ) {
				if( kind != LOAD_STG ) {
					/* a fighter has nothing here */
				}
				else {
					stg_parts_load( chr ) ;
					stg_dat_fix( chr, slot ) ;
				}
				step = LS_RELOC ;
			}
			break ;

		case LS_APV :
			if( nlaCheckWaitROMDMA() ) {
				if( kind != LOAD_STG ) {
					if( scene != 1 ) file_load_start( LOAD_ADDR( chr_adr[slot][CHR_ADR_APV] ), FILE_NAME( chr_file[costume][chr][CHR_FILE_APV] ) ) ;
					else file_load_start( LOAD_ADDR( chr_adr[slot][CHR_ADR_APV] ), FILE_NAME( chr_file_scene[costume][chr][CHR_FILE_APV] ) ) ;
				}
				else {
					/* a stage has no such file */
				}
				step = LS_SUP ;
			}
			break ;

		case LS_SUP :
			if( nlaCheckWaitROMDMA() ) {
				if( kind != LOAD_STG ) {
					if( scene != 1 ) file_load_start( LOAD_ADDR( chr_adr[slot][CHR_ADR_SUP] ), FILE_NAME( chr_file[costume][chr][CHR_FILE_SUP] ) ) ;
					else file_load_start( LOAD_ADDR( chr_adr[slot][CHR_ADR_SUP] ), FILE_NAME( chr_file_scene[costume][chr][CHR_FILE_SUP] ) ) ;
				}
				else {
					/* a stage has no such file */
				}
				step = LS_TEX ;
			}
			break ;

		case LS_TEX :
			if( nlaCheckWaitROMDMA() ) {
				if( kind != LOAD_STG ) {
					if( scene != 1 ) file_load_start( TEX_BUF, FILE_NAME( chr_file[costume][chr][CHR_FILE_TEX] ) ) ;
					else file_load_start( TEX_BUF, FILE_NAME( chr_file_scene[costume][chr][CHR_FILE_TEX] ) ) ;
				}
				else {
					/* a stage has no such file */
				}
				step = LS_RELOC ;
			}
			break ;

		case LS_RELOC :
			if( nlaCheckWaitROMDMA() ) {
				if( kind != LOAD_STG ) {
					chr_reloc( slot ) ;
					chr_model_reloc( slot ) ;
					chr_mono( slot ) ;
					ofs = chr_tex_ofs[slot] ;
					chr_tex[slot].state = TEX_LOADING ;
					chr_tex[slot].ofs = ofs ;
					chr_tex[slot].cnt = 0 ;
					chr_env_load( slot, chr, costume ) ;
					nlSetCommonTextureOffset( ofs ) ;
					no = 0 ;
					cnt = 0 ;
				}
				else {
					stg_model_reloc( slot ) ;
					stg_mono( slot ) ;
					ofs = stg_tex_ofs[slot] ;
					stg_tex[slot].state = TEX_LOADING ;
					stg_tex[slot].ofs = ofs ;
					stg_tex[slot].cnt = 0 ;
					stg_env_load( slot ) ;
					nlSetCommonTextureOffset( ofs ) ;
					no = 0 ;
					cnt = 0 ;
				}
				step = LS_TEX_LOAD ;
			}
			break ;

		case LS_TEX_LOAD :
			if( kind != LOAD_STG ) {
				if( cnt < TEX_STEP ) {
					if( cnt < TEX_STEP - 1 ) n = ( chr_model[slot]->obj_num / TEX_STEP ) * ( cnt + 1 ) ;
					else n = chr_model[slot]->obj_num ;
					nlSetCommonTextureOffset( chr_tex[slot].ofs ) ;
					for( k = no ; k < n ; k ++ ) err |= nlObjPutLoadTexture( chr_obj[slot][k], chr_thd[slot] ) ;
					no = k ;
					chr_tex[slot].cnt = k ;
					cnt ++ ;
				}
				else {
					chr_tex[slot].cnt = chr_model[slot]->obj_num ;
					chr_tex[slot].state = TEX_LOADED ;
					if( err ) tex_error[kind][slot >> 1] = 1 ;
					load.now_no[kind][slot >> 1] = chr ;
					load.now_costume[kind][slot >> 1] = costume ;
					load.now_scene[kind][slot >> 1] = scene ;
					chr_ready[kind][slot >> 1] = 1 ;
					step = LS_REQ ;
				}
			}
			else {
				if( cnt < TEX_STEP ) {
					/* by i, 3 since the search, not cnt: all but the last few at first, and those in the last step */
					if( cnt < TEX_STEP - 1 ) n = ( stg_model[slot]->obj_num / TEX_STEP ) * ( i + 1 ) ;
					else n = stg_model[slot]->obj_num ;
					nlSetCommonTextureOffset( stg_tex[slot].ofs ) ;
					for( k = no ; k < n ; k ++ ) err |= nlObjPutLoadTexture( stg_obj[slot][k], stg_thd[slot] ) ;
					no = k ;
					stg_tex[slot].cnt = k ;
					cnt ++ ;
				}
				else {
					stg_tex[slot].cnt = stg_model[slot]->obj_num ;
					stg_tex[slot].state = TEX_LOADED ;
					if( err ) tex_error[kind][slot] = 1 ;
					load.now_no[kind][slot] = chr ;
					load.now_costume[kind][slot] = costume ;
					load.now_scene[kind][slot] = scene ;
					step = LS_REQ ;
				}
			}
			break ;
		}
		if( load.no_sleep != 1 ) task_sleep( 1 ) ;
	}
	load.no_sleep = 0 ;
	task_exit() ;
}


/****************************************************************/
/*			The movie's sprites and the entrances				*/
/****************************************************************/
/* the sprites of movie file no (FILE_SPR_MOVIE_TG, FILE_SPR_MOVIE_HI) */
void spr_movie_load( Sint32 no )
{
	spr_movie_free() ;
	file_load( TEX_BUF, FILE_NAME( no ) ) ;
	nlSetCommonTextureOffset( SPR_MOVIE_TEX_OFS ) ;
	if( no == FILE_SPR_MOVIE_TG ) {
		nlSpriteLoadTexture( spr_movie_tg_tex, NULL ) ;
		spr_movie = FILE_SPR_MOVIE_TG ;
	}
	else if( no == FILE_SPR_MOVIE_HI ) {
		nlSpriteLoadTexture( spr_movie_hi_tex, NULL ) ;
		spr_movie = FILE_SPR_MOVIE_HI ;
	}
}

void spr_movie_free( void )
{
	if( spr_movie ) {
		nlSetCommonTextureOffset( SPR_MOVIE_TEX_OFS ) ;
		if( spr_movie == FILE_SPR_MOVIE_TG ) nlSpriteFreeTexture( spr_movie_tg_tex, NULL ) ;
		if( spr_movie == FILE_SPR_MOVIE_HI ) nlSpriteFreeTexture( spr_movie_hi_tex, NULL ) ;
		spr_movie = 0 ;
	}
}

/* the entrance motions of character chr - 1, and their table, copied over the slot's motions; chr 0 the common ones,
   into the common motions. mode is the row of ep_file */
void ep_load( Sint32 mode, Sint32 chr, Sint32 slot )
{
	Sint32 size ;
	Uint32 *src, *dst ;
	Uint32 i, n ;
	Uint32 ofs ;

	if( chr == 0 ) {
		file_load( TEX_BUF, FILE_NAME( FILE_EP_CM_ADT ) ) ;
		src = TEX_BUF_MEM ;
		dst = ( Uint32 * )( ( Uint32 )COMMON_MOT + EP_ADT_OFS ) ;
		for( i = 0 ; i < 25 ; i ++ ) *dst ++ = *src ++ ;
		size = file_load( TEX_BUF, FILE_NAME( FILE_EP_CM_MOT ) ) ;
		n = ( Uint32 )( size + 3 ) / 4 ;
		src = TEX_BUF_MEM ;
		dst = ( Uint32 * )( ( Uint32 )COMMON_MOT + EP_CM_MOT_OFS ) ;
		for( i = 0 ; n > i ; i ++ ) *dst ++ = *src ++ ;
	}
	else if( ep_use[mode][chr - 1] ) {
		ofs = ep_ofs[mode][chr - 1] ;
		size = file_load_start( TEX_BUF, FILE_NAME( ep_file[mode][chr - 1][EP_ADT] ) ) ;
		while( nlaCheckWaitROMDMA() == 0 ) {
			if( load.no_sleep != 1 ) task_sleep( 1 ) ;
		}
		n = ( Uint32 )( size + 3 ) / 4 ;
		src = TEX_BUF_MEM ;
		dst = ( Uint32 * )( chr_adr[slot][CHR_ADR_MOTION] + EP_ADT_OFS ) ;
		for( i = 0 ; n > i ; i ++ ) *dst ++ = *src ++ ;
		size = file_load_start( TEX_BUF, FILE_NAME( ep_file[mode][chr - 1][EP_MOT] ) ) ;
		while( nlaCheckWaitROMDMA() == 0 ) {
			if( load.no_sleep != 1 ) task_sleep( 1 ) ;
		}
		n = ( Uint32 )( size + 3 ) / 4 ;
		src = TEX_BUF_MEM ;
		dst = ( Uint32 * )( chr_adr[slot][CHR_ADR_MOTION] + ofs ) ;
		for( i = 0 ; n > i ; i ++ ) *dst ++ = *src ++ ;
	}
}

/* nothing to do to free them: the next motions are loaded over them */
void ep_free( void )
{
}


/****************************************************************/
/*			Loading by hand										*/
/****************************************************************/
/* a test: in a fight the second player's START loads each side's second fighter and the second
   stage, which the next round is played with; START again frees the first */
void chr_change_task( void )
{
	Sint32 step = 0 ;

	team_chr[0][1] = HELENA ;
	team_costume[0][1] = 1 ;
	team_chr[1][1] = BASS ;
	team_costume[1][1] = 1 ;
	stg_no[1] = STG_DEATH_VALLEY ;
	while( 1 ) {
		task_sleep( 1 ) ;
		if( step == 0 && fight_stat == FS_PLAY && key[1].trg & KEY_START ) {
			step = 1 ;
			chr_load( 2 ) ;
			chr_load( 3 ) ;
			stg_load( 1 ) ;
		}
		if( step == 1 && round_over == 1 ) step = 2 ;
		if( step == 2 && fight_stat == FS_START ) {
			step = 3 ;
			pl_new = 0 ;
			PL_NEW( 0 ) ;
			pl_info[0].slot = 2 ;
			pl_info[0].chr = team_chr[0][1] ;
			PL_NEW( 1 ) ;
			pl_info[1].slot = 3 ;
			pl_info[1].chr = team_chr[1][1] ;
		}
		if( step == 3 && fight_stat == FS_PLAY && key[1].trg & KEY_START ) {
			step = 4 ;
			chr_tex_free( 0 ) ;
			chr_tex_free( 1 ) ;
			stg_tex_free( 0 ) ;
		}
	}
}

/* a slot's fighter, as picked: files, model and textures, over several frames */
void chr_load( Sint32 slot )
{
	Uint32 step ;
	Uint32 i, n, no ;
	Sint32 ofs ;

	chr_file_load( slot ) ;
	chr_model_reloc( slot ) ;
	ofs = chr_tex_ofs[slot] ;
	chr_tex[slot].state = TEX_LOADED ;
	chr_tex[slot].ofs = ofs ;
	nlSetCommonTextureOffset( ofs ) ;
	no = 0 ;
	for( step = 0 ; step < TEX_STEP ; step ++ ) {
		task_sleep( 1 ) ;
		if( step < TEX_STEP - 1 ) n = ( chr_model[slot]->obj_num / TEX_STEP ) * ( step + 1 ) ;
		else n = chr_model[slot]->obj_num ;
		for( i = no ; i < n ; i ++ ) nlObjPutLoadTexture( chr_obj[slot][i], chr_thd[slot] ) ;
		no = i ;
	}
}

/* its files */
void chr_file_load( Sint32 no )
{
	Sint32 chr, costume ;
	Sint32 slot ;

	slot = no ;
	if( slot == 0 ) {
		chr = team_chr[0][0] ;
		costume = team_costume[0][0] ;
	}
	else if( slot == 1 ) {
		chr = team_chr[1][0] ;
		costume = team_costume[1][0] ;
	}
	else if( slot == 2 ) {
		chr = team_chr[0][1] ;
		costume = team_costume[0][1] ;
	}
	else {
		chr = team_chr[1][1] ;
		costume = team_costume[1][1] ;
	}
	file_load_start( LOAD_ADDR( chr_adr[slot][CHR_ADR_MOVE] ), FILE_NAME( chr_file[costume][chr][CHR_FILE_MOVE] ) ) ;
	dma_wait() ;
	file_load_start( LOAD_ADDR( chr_adr[slot][CHR_ADR_MOTION] ), FILE_NAME( chr_file[costume][chr][CHR_FILE_MOTION] ) ) ;
	dma_wait() ;
	file_load_start( LOAD_ADDR( chr_adr[slot][CHR_ADR_MODEL] ), FILE_NAME( chr_file[costume][chr][CHR_FILE_MODEL] ) ) ;
	dma_wait() ;
	file_load_start( LOAD_ADDR( chr_adr[slot][CHR_ADR_APV] ), FILE_NAME( chr_file[costume][chr][CHR_FILE_APV] ) ) ;
	dma_wait() ;
	file_load_start( TEX_BUF, FILE_NAME( chr_file[costume][chr][CHR_FILE_TEX] ) ) ;
	dma_wait() ;
	chr_reloc( slot ) ;
}

/* its voices */
void chr_voice_load( Sint32 slot )
{
	if( slot == 0 ) snd_voice_load( team_chr[0][0], slot ) ;
	else if( slot == 1 ) snd_voice_load( team_chr[1][0], slot ) ;
	else if( slot == 2 ) snd_voice_load( team_chr[0][1], slot ) ;
	else snd_voice_load( team_chr[1][1], slot ) ;
}

/* a slot's stage: files, model and textures */
void stg_load( Sint32 slot )
{
	Sint32 step ;
	Uint32 i, n, no ;
	Uint32 ofs ;

	stg_file_load( slot ) ;
	stg_model_reloc( slot ) ;
	ofs = stg_tex_ofs[slot] ;
	stg_tex[slot].state = TEX_LOADED ;
	stg_tex[slot].ofs = ofs ;
	stg_env_load( slot ) ;
	nlSetCommonTextureOffset( ofs ) ;
	no = 0 ;
	for( step = 0 ; step < TEX_STEP ; step ++ ) {
		task_sleep( 1 ) ;
		if( step < TEX_STEP - 1 ) n = ( stg_model[slot]->obj_num / TEX_STEP ) * ( step + 1 ) ;
		else n = stg_model[slot]->obj_num ;
		for( i = no ; i < n ; i ++ ) nlObjPutLoadTexture( stg_obj[slot][i], stg_thd[slot] ) ;
		no = i ;
	}
}

/* its files */
void stg_file_load( Sint32 slot )
{
	file_load_start( LOAD_ADDR( stg_adr[slot].model ), FILE_NAME( stg_file[stg_no[slot]].model ) ) ;
	dma_wait() ;
	file_load_start( LOAD_ADDR( stg_adr[slot].dat ), FILE_NAME( stg_file[stg_no[slot]].dat ) ) ;
	dma_wait() ;
	file_load_start( TEX_BUF, FILE_NAME( stg_file[stg_no[slot]].tex ) ) ;
	dma_wait() ;
}

/* waits for the cart's DMA */
void dma_wait( void )
{
	while( 1 ) {
		task_sleep( 1 ) ;
		if( nlaCheckWaitROMDMA() ) break ;
	}
}

/* when a texture didn't load, everything is freed and loaded again */
void load_retry( void )
{
	Uint8 err ;
	Uint8 req ;
	Sint32 i, j ;

	load_retry_step = 0 ;
	err = 0 ;
	for( i = 0 ; i < LOAD_MAX ; i ++ ) {
		for( j = 0 ; j < 2 ; j ++ ) err |= tex_error[i][j] ;
	}
	if( err ) {
		task_pause( TASK_VIEW ) ;
		task_pause( TASK_JUDGE ) ;
		task_pause( TASK_CMD ) ;
		task_pause( TASK_PL ) ;
		task_pause( TASK_PL_POS ) ;
		task_pause( TASK_PL_BONE ) ;
		task_pause( TASK_PL_HIT ) ;
		task_pause( TASK_CAMERA ) ;
		task_pause( TASK_PL_DRAW ) ;
		task_pause( TASK_STG ) ;
		load_save = load ;
		req = 0 ;
		model_tex_free_all() ;
		load_init() ;
		for( i = 0 ; i < PL_MAX ; i ++ ) {
			for( j = 0 ; j < 2 ; j ++ ) {
				if( load_save.now_no[i][j] != LOAD_NONE && load_save.now_costume[i][j] != LOAD_NONE ) {
					req = 1 ;
					load_chr_req( j * 2 + i, load_save.now_scene[i][j], i, load_save.now_no[i][j], load_save.now_costume[i][j] ) ;
				}
			}
		}
		for( i = 0 ; i < STG_SLOT_MAX ; i ++ ) {
			if( load_save.now_no[LOAD_STG][i] != LOAD_NONE ) {
				req = 1 ;
				load_stg_req( i, load_save.now_no[LOAD_STG][i] ) ;
			}
		}
		if( req == 1 ) {
			load_retry_step = 1 ;
			load_start( 0 ) ;
			load_wait() ;
			load_retry_step = 2 ;
			unk_0C2426F1 = 0xAB ;
		}
		task_restart( TASK_VIEW ) ;
		task_restart( TASK_JUDGE ) ;
		task_restart( TASK_CMD ) ;
		task_restart( TASK_PL ) ;
		task_restart( TASK_PL_POS ) ;
		task_restart( TASK_PL_BONE ) ;
		task_restart( TASK_PL_HIT ) ;
		task_restart( TASK_CAMERA ) ;
		task_restart( TASK_PL_DRAW ) ;
		task_restart( TASK_STG ) ;
		pl_new = 3 ;
		stg_reload = 1 ;
	}
}
