/* The end of a round and its beginning: the pose the winner takes, by its character, the one it beat
   and the button held, what a beaten one does, and how the players come in. A pair does both with its
   partner beside it. */

#include "types.h"
#include "matrix.h"
#include "sega.h"
#include "chr_id.h"
#include "key.h"
#include "gamenow.h"
#include "stg_id.h"
#include "announce.h"
#include "continue.h"
#include "player.h"
#include "movedata.h"
#include "tagmove.h"
#include "posemove.h"
#include "command.h"
#include "camera.h"
#include "movetbl.h"
#include "partner.h"
#include "plpos.h"
#include "plmain.h"
#include "plmove.h"
#include "winpose.h"
#include "judge.h"
#include "hitmap.h"
#include "fight.h"
#include "plcall.h"
#include "plwork.h"
#include "stgnow.h"
#include "team.h"

#define WIN_STEP	1.0F		/* the winner's step from what is near */

/* a player and its body moved */
#define WIN_POS_ADD( p, pl, add ) { \
	( p )->x += ( add )->x ; \
	( p )->z += ( add )->z ; \
	pos_kept[pl].x += ( add )->x ; \
	pos_kept[pl].y += ( add )->y ; \
	pos_kept[pl].z += ( add )->z ; \
}

/* A character's own poses and entrances are named by their use (posemove.h); what one looks like is in its motion. */

/* the poses of a character with none of its own */
Uint16 pose_common[WP_MAX] = { MOVE_POSE + 2, MOVE_POSE + 3, MOVE_POSE + 4, MOVE_POSE, MOVE_POSE + 1, MOVE_LOSE, MOVE_APPEAR } ;

/* what a character does as it wins, first of all, by whom it beat */
WIN_POSE zack_win[] = {
	{ LEON, ZACK_WIN3 }, { BANKOTSUBOU, ZACK_WIN4 }, { WIN_STAGE( 1 ), ZACK_WIN }, { WIN_STAGE( 2 ), ZACK_WIN },
	{ WIN_STAGE( 6 ), ZACK_WIN2 }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE tina_win[] = {
	{ BASS, TINA_WIN }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE jannlee_win[] = {
	{ ZACK, JANNLEE_WIN4 }, { LEIFANG, JANNLEE_WIN5 }, { WIN_STAGE( 1 ), JANNLEE_WIN }, { WIN_STAGE( 3 ), JANNLEE_WIN },
	{ WIN_STAGE( 5 ), JANNLEE_WIN }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE ein_win[] = {
	{ WIN_STAGE( 1 ), EIN_WIN }, { WIN_STAGE( 2 ), EIN_WIN2 }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE hayabusa_win[] = {
	{ WIN_STAGE( 1 ), HAYABUSA_WIN }, { WIN_STAGE( 2 ), HAYABUSA_WIN }, { WIN_STAGE( 4 ), HAYABUSA_WIN }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE kasumi_win[] = {
	{ HAYABUSA, KASUMI_WIN_VANISH2 }, { WIN_STAGE( 2 ), KASUMI_WIN }, { WIN_STAGE( 4 ), KASUMI_WIN_VANISH }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE genfu_win[] = {
	{ KASUMI, GENFU_WIN2 }, { WIN_STAGE( 4 ), GENFU_WIN }, { WIN_STAGE( 5 ), GENFU_WIN }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE helena_win[] = {
	{ JANNLEE, HELENA_WIN5 }, { WIN_STAGE( 5 ), HELENA_WIN4 }, { LEIFANG, HELENA_WIN6 }, { WIN_STAGE( 1 ), HELENA_WIN },
	{ WIN_STAGE( 2 ), HELENA_WIN2 }, { WIN_STAGE( 3 ), MOVE_POSE + 4 }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE leon_win[] = {
	{ WIN_STAGE( 1 ), LEON_WIN }, { WIN_STAGE( 3 ), LEON_WIN }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE bass_win[] = {
	{ ZACK, BASS_WIN6 }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE leifang_win[] = {
	{ JANNLEE, LEIFANG_WIN3 }, { GENFU, LEIFANG_WIN4 }, { TINA, LEIFANG_WIN5 }, { HELENA, LEIFANG_WIN6 },
	{ WIN_STAGE( 1 ), LEIFANG_WIN }, { WIN_STAGE( 3 ), LEIFANG_WIN }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE ayane_win[] = {
	{ HELENA, AYANE_WIN3 }, { HAYABUSA, AYANE_WIN4 }, { BASS, AYANE_WIN5 }, { ZACK, AYANE_WIN5 },
	{ LEON, AYANE_WIN5 }, { JANNLEE, AYANE_WIN6 }, { WIN_STAGE( 2 ), AYANE_WIN }, { WIN_STAGE( 4 ), AYANE_WIN2 },
	{ WIN_ANY, MOVE_NONE }
} ;
WIN_POSE boss_win[] = { { WIN_ANY, MOVE_NONE } } ;
WIN_POSE other_win[] = { { WIN_ANY, MOVE_NONE } } ;
WIN_POSE *chr_win[CHR_MAX] = {
	zack_win, tina_win, jannlee_win, ein_win,
	hayabusa_win, kasumi_win, genfu_win, helena_win,
	leon_win, bass_win, other_win, other_win,
	leifang_win, ayane_win, other_win, other_win,
	other_win, other_win, other_win, other_win,
	other_win, other_win, boss_win
} ;

/* the poses of those with their own */
Uint16 bass_tina_pose[WP_MAX] = { BASS_WIN3, BASS_WIN4, BASS_WIN5, BASS_WIN, BASS_WIN, MOVE_LOSE, BASS_APPEAR_TINA } ;
Uint16 tina_bass_pose[WP_MAX] = { MOVE_POSE + 2, MOVE_POSE + 3, MOVE_POSE + 4, MOVE_POSE, MOVE_POSE + 1, MOVE_LOSE, TINA_APPEAR_BASS } ;
Uint16 kasumi_com_pose[WP_MAX] = { KASUMI_COM_WIN, KASUMI_COM_WIN, KASUMI_COM_WIN, KASUMI_COM_WIN, KASUMI_COM_WIN, KASUMI_COM_LOSE, MOVE_APPEAR } ;
WIN_CHR win_chr[] = {
	{ BASS, TINA, bass_tina_pose },
	{ TINA, BASS, tina_bass_pose },
	{ KASUMI, WIN_COM, kasumi_com_pose },
	{ CHR_ANY, WIN_ANY, pose_common }
} ;

/* how the one who stays comes in, by its wins in a row */
WIN_POSE zack_streak[] = {
	{ 41, ZACK_APPEAR3 }, { 36, ZACK_APPEAR2 }, { 31, ZACK_APPEAR }, { 26, ZACK_APPEAR3 },
	{ 21, ZACK_APPEAR2 }, { 16, ZACK_APPEAR }, { 11, ZACK_APPEAR3 }, { 6, ZACK_APPEAR2 },
	{ 1, ZACK_APPEAR }, { 0, MOVE_APPEAR }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE tina_streak[] = {
	{ 41, TINA_APPEAR_BASS }, { 36, TINA_APPEAR2 }, { 31, TINA_APPEAR }, { 26, TINA_APPEAR_BASS },
	{ 21, TINA_APPEAR2 }, { 16, TINA_APPEAR }, { 11, TINA_APPEAR_BASS }, { 6, TINA_APPEAR2 },
	{ 1, TINA_APPEAR }, { 0, MOVE_APPEAR }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE jannlee_streak[] = {
	{ 41, JANNLEE_APPEAR3 }, { 36, JANNLEE_APPEAR2 }, { 31, JANNLEE_APPEAR }, { 26, JANNLEE_APPEAR3 },
	{ 21, JANNLEE_APPEAR2 }, { 16, JANNLEE_APPEAR }, { 11, JANNLEE_APPEAR3 }, { 6, JANNLEE_APPEAR2 },
	{ 1, JANNLEE_APPEAR }, { 0, MOVE_APPEAR }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE ein_streak[] = {
	{ 41, EIN_APPEAR3 }, { 36, EIN_APPEAR2 }, { 31, EIN_APPEAR }, { 26, EIN_APPEAR3 },
	{ 21, EIN_APPEAR2 }, { 16, EIN_APPEAR }, { 11, EIN_APPEAR3 }, { 6, EIN_APPEAR2 },
	{ 1, EIN_APPEAR }, { 0, MOVE_APPEAR }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE hayabusa_streak[] = {
	{ 36, HAYABUSA_APPEAR4 }, { 31, HAYABUSA_APPEAR3 }, { 26, HAYABUSA_APPEAR2 }, { 21, HAYABUSA_APPEAR },
	{ 16, HAYABUSA_APPEAR4 }, { 11, HAYABUSA_APPEAR3 }, { 6, HAYABUSA_APPEAR2 }, { 1, HAYABUSA_APPEAR },
	{ 0, MOVE_APPEAR }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE kasumi_streak[] = {
	{ 16, KASUMI_APPEAR4 }, { 11, KASUMI_APPEAR3 }, { 6, KASUMI_APPEAR2 }, { 1, KASUMI_APPEAR },
	{ 0, MOVE_APPEAR }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE genfu_streak[] = {
	{ 46, GENFU_APPEAR2 }, { 41, GENFU_APPEAR }, { 36, GENFU_APPEAR2 }, { 31, GENFU_APPEAR },
	{ 26, GENFU_APPEAR2 }, { 21, GENFU_APPEAR }, { 16, GENFU_APPEAR2 }, { 11, GENFU_APPEAR },
	{ 6, GENFU_APPEAR2 }, { 1, GENFU_APPEAR }, { 0, MOVE_APPEAR }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE helena_streak[] = {
	{ 46, HELENA_APPEAR2 }, { 41, HELENA_APPEAR }, { 36, HELENA_APPEAR2 }, { 31, HELENA_APPEAR },
	{ 26, HELENA_APPEAR2 }, { 21, HELENA_APPEAR }, { 16, HELENA_APPEAR2 }, { 11, HELENA_APPEAR },
	{ 6, HELENA_APPEAR2 }, { 1, HELENA_APPEAR }, { 0, MOVE_APPEAR }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE leon_streak[] = {
	{ 41, LEON_APPEAR3 }, { 36, LEON_APPEAR2 }, { 31, LEON_APPEAR }, { 26, LEON_APPEAR3 },
	{ 21, LEON_APPEAR2 }, { 16, LEON_APPEAR }, { 11, LEON_APPEAR3 }, { 6, LEON_APPEAR2 },
	{ 1, LEON_APPEAR }, { 0, MOVE_APPEAR }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE bass_streak[] = {
	{ 36, BASS_APPEAR4 }, { 31, BASS_APPEAR3 }, { 26, BASS_APPEAR2 }, { 21, BASS_APPEAR },
	{ 16, BASS_APPEAR4 }, { 11, BASS_APPEAR3 }, { 6, BASS_APPEAR2 }, { 1, BASS_APPEAR },
	{ WIN_ANY, MOVE_NONE }
} ;
WIN_POSE leifang_streak[] = {
	{ 46, LEIFANG_APPEAR2 }, { 41, LEIFANG_APPEAR }, { 36, LEIFANG_APPEAR2 }, { 31, LEIFANG_APPEAR },
	{ 26, LEIFANG_APPEAR2 }, { 21, LEIFANG_APPEAR }, { 16, LEIFANG_APPEAR2 }, { 11, LEIFANG_APPEAR },
	{ 6, LEIFANG_APPEAR2 }, { 1, LEIFANG_APPEAR }, { 0, MOVE_APPEAR }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE ayane_streak[] = {
	{ 46, AYANE_APPEAR2 }, { 41, AYANE_APPEAR }, { 36, AYANE_APPEAR2 }, { 31, AYANE_APPEAR },
	{ 26, AYANE_APPEAR2 }, { 21, AYANE_APPEAR }, { 16, AYANE_APPEAR2 }, { 11, AYANE_APPEAR },
	{ 6, AYANE_APPEAR2 }, { 1, AYANE_APPEAR }, { 0, MOVE_APPEAR }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE boss_streak[] = {
	{ 1, BOSS_APPEAR }, { 0, MOVE_APPEAR }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE other_streak[] = { { WIN_ANY, MOVE_NONE } } ;
WIN_POSE *chr_streak[CHR_MAX] = {
	zack_streak, tina_streak, jannlee_streak, ein_streak,
	hayabusa_streak, kasumi_streak, genfu_streak, helena_streak,
	leon_streak, bass_streak, other_streak, other_streak,
	leifang_streak, ayane_streak, other_streak, other_streak,
	other_streak, other_streak, other_streak, other_streak,
	other_streak, other_streak, boss_streak
} ;

/* and in the story mode, by the stage */
WIN_POSE zack_story[] = {
	{ WIN_STAGE( 1 ), MOVE_APPEAR }, { WIN_STAGE( 2 ), ZACK_APPEAR }, { WIN_STAGE( 3 ), ZACK_APPEAR2 }, { WIN_STAGE( 4 ), MOVE_APPEAR },
	{ WIN_STAGE( 5 ), ZACK_APPEAR3 }, { WIN_STAGE( 6 ), ZACK_APPEAR }, { WIN_STAGE( 7 ), ZACK_APPEAR2 }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE tina_story[] = {
	{ WIN_STAGE( 1 ), MOVE_APPEAR }, { WIN_STAGE( 2 ), TINA_APPEAR }, { WIN_STAGE( 3 ), TINA_APPEAR2 }, { WIN_STAGE( 4 ), TINA_APPEAR2 },
	{ WIN_STAGE( 5 ), TINA_APPEAR2 }, { WIN_STAGE( 7 ), TINA_APPEAR_BASS }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE jannlee_story[] = {
	{ WIN_STAGE( 1 ), MOVE_APPEAR }, { WIN_STAGE( 2 ), JANNLEE_APPEAR2 }, { WIN_STAGE( 3 ), JANNLEE_APPEAR3 }, { WIN_STAGE( 4 ), JANNLEE_APPEAR },
	{ WIN_STAGE( 5 ), MOVE_APPEAR }, { WIN_STAGE( 6 ), JANNLEE_APPEAR }, { WIN_STAGE( 7 ), JANNLEE_APPEAR3 }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE ein_story[] = {
	{ WIN_STAGE( 1 ), MOVE_APPEAR }, { WIN_STAGE( 2 ), MOVE_APPEAR }, { WIN_STAGE( 3 ), EIN_APPEAR2 }, { WIN_STAGE( 4 ), MOVE_APPEAR },
	{ WIN_STAGE( 5 ), EIN_APPEAR3 }, { WIN_STAGE( 6 ), EIN_APPEAR }, { WIN_STAGE( 7 ), EIN_APPEAR2 }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE hayabusa_story[] = {
	{ WIN_STAGE( 1 ), MOVE_APPEAR }, { WIN_STAGE( 2 ), HAYABUSA_APPEAR }, { WIN_STAGE( 3 ), HAYABUSA_APPEAR_KASUMI }, { WIN_STAGE( 4 ), HAYABUSA_APPEAR4 },
	{ WIN_STAGE( 5 ), MOVE_APPEAR }, { WIN_STAGE( 6 ), HAYABUSA_APPEAR }, { WIN_STAGE( 7 ), HAYABUSA_APPEAR2 }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE kasumi_story[] = {
	{ WIN_STAGE( 1 ), MOVE_APPEAR }, { WIN_STAGE( 2 ), MOVE_APPEAR }, { WIN_STAGE( 3 ), KASUMI_APPEAR }, { WIN_STAGE( 4 ), MOVE_APPEAR },
	{ WIN_STAGE( 5 ), KASUMI_APPEAR }, { WIN_STAGE( 6 ), KASUMI_APPEAR }, { WIN_STAGE( 7 ), KASUMI_APPEAR5 }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE genfu_story[] = {
	{ WIN_STAGE( 1 ), MOVE_APPEAR }, { WIN_STAGE( 2 ), GENFU_APPEAR3 }, { WIN_STAGE( 3 ), MOVE_APPEAR }, { WIN_STAGE( 4 ), GENFU_APPEAR3 },
	{ WIN_STAGE( 5 ), MOVE_APPEAR }, { WIN_STAGE( 6 ), GENFU_APPEAR3 }, { WIN_STAGE( 7 ), GENFU_APPEAR3 }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE helena_story[] = {
	{ WIN_STAGE( 1 ), MOVE_APPEAR }, { WIN_STAGE( 2 ), HELENA_APPEAR4 }, { WIN_STAGE( 3 ), HELENA_APPEAR3 }, { WIN_STAGE( 4 ), HELENA_APPEAR3 },
	{ WIN_STAGE( 5 ), HELENA_APPEAR3 }, { WIN_STAGE( 6 ), HELENA_APPEAR5 }, { WIN_STAGE( 7 ), HELENA_APPEAR3 }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE leon_story[] = {
	{ WIN_STAGE( 1 ), MOVE_APPEAR }, { WIN_STAGE( 2 ), LEON_APPEAR2 }, { WIN_STAGE( 3 ), LEON_APPEAR }, { WIN_STAGE( 4 ), LEON_APPEAR3 },
	{ WIN_STAGE( 5 ), MOVE_APPEAR }, { WIN_STAGE( 6 ), LEON_APPEAR }, { WIN_STAGE( 7 ), MOVE_APPEAR }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE bass_story[] = {
	{ WIN_STAGE( 1 ), MOVE_APPEAR }, { WIN_STAGE( 2 ), BASS_APPEAR3 }, { WIN_STAGE( 3 ), MOVE_APPEAR }, { WIN_STAGE( 4 ), BASS_APPEAR3 },
	{ WIN_STAGE( 5 ), BASS_APPEAR4 }, { WIN_STAGE( 7 ), BASS_APPEAR }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE leifang_story[] = {
	{ WIN_STAGE( 1 ), MOVE_APPEAR }, { WIN_STAGE( 2 ), LEIFANG_APPEAR }, { WIN_STAGE( 3 ), LEIFANG_APPEAR }, { WIN_STAGE( 4 ), LEIFANG_APPEAR },
	{ WIN_STAGE( 5 ), MOVE_APPEAR }, { WIN_STAGE( 6 ), LEIFANG_APPEAR }, { WIN_STAGE( 7 ), LEIFANG_APPEAR }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE ayane_story[] = {
	{ WIN_STAGE( 1 ), MOVE_APPEAR }, { WIN_STAGE( 2 ), AYANE_APPEAR }, { WIN_STAGE( 3 ), AYANE_APPEAR2 }, { WIN_STAGE( 4 ), MOVE_APPEAR },
	{ WIN_STAGE( 5 ), AYANE_APPEAR }, { WIN_STAGE( 6 ), AYANE_APPEAR3 }, { WIN_STAGE( 7 ), AYANE_APPEAR }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE other_story[] = { { WIN_ANY, MOVE_NONE } } ;
WIN_POSE *chr_story[CHR_MAX] = {
	zack_story, tina_story, jannlee_story, ein_story,
	hayabusa_story, kasumi_story, genfu_story, helena_story,
	leon_story, bass_story, other_story, other_story,
	leifang_story, ayane_story, other_story, other_story,
	other_story, other_story, other_story, other_story,
	other_story, other_story, other_story
} ;

/* the same after a continue */
WIN_POSE zack_retry[] = {
	{ WIN_STAGE( 1 ), ZACK_APPEAR2 }, { WIN_STAGE( 2 ), ZACK_APPEAR2 }, { WIN_STAGE( 3 ), ZACK_APPEAR2 }, { WIN_STAGE( 4 ), ZACK_APPEAR2 },
	{ WIN_STAGE( 5 ), ZACK_APPEAR3 }, { WIN_STAGE( 6 ), ZACK_APPEAR2 }, { WIN_STAGE( 7 ), ZACK_APPEAR2 }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE tina_retry[] = {
	{ WIN_STAGE( 1 ), MOVE_APPEAR }, { WIN_STAGE( 2 ), TINA_APPEAR }, { WIN_STAGE( 3 ), TINA_APPEAR2 }, { WIN_STAGE( 4 ), TINA_APPEAR2 },
	{ WIN_STAGE( 5 ), TINA_APPEAR2 }, { WIN_STAGE( 7 ), TINA_APPEAR_BASS }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE genfu_retry[] = {
	{ WIN_STAGE( 1 ), GENFU_APPEAR2 }, { WIN_STAGE( 2 ), GENFU_APPEAR2 }, { WIN_STAGE( 3 ), GENFU_APPEAR2 }, { WIN_STAGE( 4 ), GENFU_APPEAR2 },
	{ WIN_STAGE( 5 ), GENFU_APPEAR2 }, { WIN_STAGE( 6 ), GENFU_APPEAR3 }, { WIN_STAGE( 7 ), GENFU_APPEAR3 }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE helena_retry[] = {
	{ WIN_STAGE( 1 ), HELENA_APPEAR4 }, { WIN_STAGE( 2 ), HELENA_APPEAR4 }, { WIN_STAGE( 3 ), HELENA_APPEAR3 }, { WIN_STAGE( 4 ), HELENA_APPEAR3 },
	{ WIN_STAGE( 5 ), HELENA_APPEAR3 }, { WIN_STAGE( 6 ), HELENA_APPEAR5 }, { WIN_STAGE( 7 ), HELENA_APPEAR3 }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE leon_retry[] = {
	{ WIN_STAGE( 1 ), LEON_APPEAR }, { WIN_STAGE( 2 ), LEON_APPEAR }, { WIN_STAGE( 3 ), MOVE_APPEAR }, { WIN_STAGE( 4 ), LEON_APPEAR3 },
	{ WIN_STAGE( 5 ), LEON_APPEAR }, { WIN_STAGE( 6 ), MOVE_APPEAR }, { WIN_STAGE( 7 ), MOVE_APPEAR }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE bass_retry[] = {
	{ WIN_STAGE( 1 ), BASS_APPEAR }, { WIN_STAGE( 2 ), BASS_APPEAR }, { WIN_STAGE( 3 ), BASS_APPEAR }, { WIN_STAGE( 4 ), BASS_APPEAR },
	{ WIN_STAGE( 5 ), BASS_APPEAR }, { WIN_STAGE( 7 ), BASS_APPEAR }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE leifang_retry[] = {
	{ WIN_STAGE( 1 ), LEIFANG_APPEAR }, { WIN_STAGE( 2 ), LEIFANG_APPEAR }, { WIN_STAGE( 3 ), LEIFANG_APPEAR }, { WIN_STAGE( 4 ), LEIFANG_APPEAR },
	{ WIN_STAGE( 5 ), LEIFANG_APPEAR }, { WIN_STAGE( 6 ), LEIFANG_APPEAR }, { WIN_STAGE( 7 ), LEIFANG_APPEAR }, { WIN_ANY, MOVE_NONE }
} ;
WIN_POSE *chr_retry[CHR_MAX] = {
	zack_retry, tina_story, jannlee_story, ein_story,
	hayabusa_story, kasumi_story, genfu_retry, helena_retry,
	leon_retry, bass_retry, other_story, other_story,
	leifang_retry, ayane_story, other_story, other_story,
	other_story, other_story, other_story, other_story,
	other_story, other_story, other_story
} ;

/* how a pair comes in: any, and those with one of their own */
TAG_POSE tag_appear_common = { CHR_ANY, MOVE_STAND, MOVE_APPEAR, 0.7F, -0.7F } ;
TAG_POSE zack_tag_appear[] = {
	{ LEON, LEON_TAG_APPEAR_ZACK, ZACK_TAG_APPEAR_LEON, 1.134F, 0.0F },
	{ TINA, TINA_TAG_APPEAR_ZACK, ZACK_TAG_APPEAR_TINA, 0.8F, 0.76F },
	{ CHR_ANY, MOVE_NONE, MOVE_NONE, 0.0F, 0.0F }
} ;
TAG_POSE tina_tag_appear[] = {
	{ BASS, BASS_TAG_APPEAR_TINA2, TINA_TAG_APPEAR_BASS, -0.4987F, 0.0F },
	{ ZACK, ZACK_TAG_APPEAR_TINA, TINA_TAG_APPEAR_ZACK, -0.8F, -0.76F },
	{ CHR_ANY, MOVE_NONE, MOVE_NONE, 0.0F, 0.0F }
} ;
TAG_POSE jannlee_tag_appear[] = {
	{ LEIFANG, LEIFANG_TAG_APPEAR_JANNLEE, JANNLEE_TAG_APPEAR_LEIFANG, 0.1F, -0.3588F },
	{ CHR_ANY, MOVE_NONE, MOVE_NONE, 0.0F, 0.0F }
} ;
TAG_POSE ein_tag_appear[] = {
	{ AYANE, AYANE_TAG_APPEAR_EIN, EIN_TAG_APPEAR_AYANE, -0.5495F, 0.0F },
	{ CHR_ANY, MOVE_NONE, MOVE_NONE, 0.0F, 0.0F }
} ;
TAG_POSE hayabusa_tag_appear[] = {
	{ KASUMI, KASUMI_TAG_APPEAR_HAYABUSA, HAYABUSA_TAG_APPEAR_KASUMI, -0.78F, 0.5F },
	{ CHR_ANY, MOVE_NONE, MOVE_NONE, 0.0F, 0.0F }
} ;
TAG_POSE kasumi_tag_appear[] = {
	{ HAYABUSA, HAYABUSA_TAG_APPEAR_KASUMI, KASUMI_TAG_APPEAR_HAYABUSA, 0.78F, -0.5F },
	{ CHR_ANY, MOVE_NONE, MOVE_NONE, 0.0F, 0.0F }
} ;
TAG_POSE genfu_tag_appear[] = {
	{ HELENA, HELENA_TAG_APPEAR_GENFU2, GENFU_TAG_APPEAR_HELENA, -0.9F, 0.0F },
	{ CHR_ANY, MOVE_NONE, MOVE_NONE, 0.0F, 0.0F }
} ;
TAG_POSE helena_tag_appear[] = {
	{ GENFU, GENFU_TAG_APPEAR_HELENA2, HELENA_TAG_APPEAR_GENFU, -0.95147F, 0.0F },
	{ LEIFANG, LEIFANG_TAG_APPEAR_HELENA, HELENA_TAG_APPEAR_LEIFANG, -1.1F, 0.0F },
	{ CHR_ANY, MOVE_NONE, MOVE_NONE, 0.0F, 0.0F }
} ;
TAG_POSE leon_tag_appear[] = {
	{ ZACK, ZACK_TAG_APPEAR_LEON, LEON_TAG_APPEAR_ZACK, -1.134F, 0.0F },
	{ BASS, BASS_TAG_APPEAR_LEON, LEON_TAG_APPEAR_BASS, 1.43F, 0.0F },
	{ CHR_ANY, MOVE_NONE, MOVE_NONE, 0.0F, 0.0F }
} ;
TAG_POSE bass_tag_appear[] = {
	{ TINA, TINA_TAG_APPEAR_BASS2, BASS_TAG_APPEAR_TINA, -0.89F, 0.0F },
	{ LEON, LEON_TAG_APPEAR_BASS, BASS_TAG_APPEAR_LEON, -1.43F, 0.0F },
	{ CHR_ANY, MOVE_NONE, MOVE_NONE, 0.0F, 0.0F }
} ;
TAG_POSE leifang_tag_appear[] = {
	{ JANNLEE, JANNLEE_TAG_APPEAR_LEIFANG, LEIFANG_TAG_APPEAR_JANNLEE, -0.1F, 0.3588F },
	{ HELENA, HELENA_TAG_APPEAR_LEIFANG, LEIFANG_TAG_APPEAR_HELENA, 1.1F, 0.0F },
	{ CHR_ANY, MOVE_NONE, MOVE_NONE, 0.0F, 0.0F }
} ;
TAG_POSE ayane_tag_appear[] = {
	{ EIN, EIN_TAG_APPEAR_AYANE, AYANE_TAG_APPEAR_EIN, 0.5495F, 0.0F },
	{ CHR_ANY, MOVE_NONE, MOVE_NONE, 0.0F, 0.0F }
} ;
TAG_POSE boss_tag_appear[] = { { CHR_ANY, MOVE_NONE, MOVE_NONE, 0.0F, 0.0F } } ;
TAG_POSE other_tag_appear[] = { { CHR_ANY, MOVE_NONE, MOVE_NONE, 0.0F, 0.0F } } ;
TAG_POSE *chr_tag_appear[CHR_MAX] = {
	zack_tag_appear, tina_tag_appear, jannlee_tag_appear, ein_tag_appear,
	hayabusa_tag_appear, kasumi_tag_appear, genfu_tag_appear, helena_tag_appear,
	leon_tag_appear, bass_tag_appear, other_tag_appear, other_tag_appear,
	leifang_tag_appear, ayane_tag_appear, other_tag_appear, other_tag_appear,
	other_tag_appear, other_tag_appear, other_tag_appear, other_tag_appear,
	other_tag_appear, other_tag_appear, boss_tag_appear
} ;

/* and what it does as it wins */
TAG_POSE tag_win_common = { CHR_ANY, MOVE_POSE, MOVE_POSE, 1.0F, -1.0F } ;
TAG_POSE zack_tag_win[] = {
	{ LEON, LEON_TAG_WIN_ZACK2, ZACK_TAG_WIN_LEON, -1.3816F, 0.0F },
	{ TINA, TINA_TAG_WIN_ZACK, ZACK_TAG_WIN_TINA, -1.01604F, 0.0F },
	{ CHR_ANY, MOVE_NONE, MOVE_NONE, 0.0F, 0.0F }
} ;
TAG_POSE tina_tag_win[] = {
	{ BASS, BASS_TAG_WIN_TINA, TINA_TAG_WIN_BASS, 0.56F, -1.33F },
	{ ZACK, ZACK_TAG_WIN_TINA, TINA_TAG_WIN_ZACK, 1.01604F, 0.0F },
	{ LEIFANG, LEIFANG_TAG_WIN_TINA, TINA_TAG_WIN_LEIFANG, -0.6F, 0.0F },
	{ CHR_ANY, MOVE_NONE, MOVE_NONE, 0.0F, 0.0F }
} ;
TAG_POSE jannlee_tag_win[] = {
	{ LEIFANG, LEIFANG_TAG_WIN_JANNLEE, JANNLEE_TAG_WIN_LEIFANG, -0.938F, 0.0F },
	{ EIN, EIN_TAG_WIN_JANNLEE, JANNLEE_TAG_WIN_EIN, -1.0F, 0.0F },
	{ CHR_ANY, MOVE_NONE, MOVE_NONE, 0.0F, 0.0F }
} ;
TAG_POSE ein_tag_win[] = {
	{ JANNLEE, JANNLEE_TAG_WIN_EIN, EIN_TAG_WIN_JANNLEE, 1.0F, 0.0F },
	{ HAYABUSA, HAYABUSA_TAG_WIN_EIN, EIN_TAG_WIN_HAYABUSA, -1.3F, 0.0F },
	{ AYANE, AYANE_TAG_WIN_EIN, EIN_TAG_WIN_AYANE, -2.9F, 0.25F },
	{ CHR_ANY, MOVE_NONE, MOVE_NONE, 0.0F, 0.0F }
} ;
TAG_POSE hayabusa_tag_win[] = {
	{ KASUMI, KASUMI_TAG_WIN_HAYABUSA, HAYABUSA_TAG_WIN_KASUMI, -0.78F, 0.5F },
	{ EIN, EIN_TAG_WIN_HAYABUSA, HAYABUSA_TAG_WIN_EIN, 1.3F, 0.0F },
	{ CHR_ANY, MOVE_NONE, MOVE_NONE, 0.0F, 0.0F }
} ;
TAG_POSE kasumi_tag_win[] = {
	{ HAYABUSA, HAYABUSA_TAG_WIN_KASUMI, KASUMI_TAG_WIN_HAYABUSA, 0.78F, -0.5F },
	{ CHR_ANY, MOVE_NONE, MOVE_NONE, 0.0F, 0.0F }
} ;
TAG_POSE genfu_tag_win[] = {
	{ HELENA, HELENA_TAG_WIN_GENFU, GENFU_TAG_WIN_HELENA, -0.55F, 0.0F },
	{ CHR_ANY, MOVE_NONE, MOVE_NONE, 0.0F, 0.0F }
} ;
TAG_POSE helena_tag_win[] = {
	{ GENFU, GENFU_TAG_WIN_HELENA, HELENA_TAG_WIN_GENFU, 0.55F, 0.0F },
	{ LEIFANG, LEIFANG_TAG_WIN_HELENA, HELENA_TAG_WIN_LEIFANG, 0.5F, 0.0F },
	{ CHR_ANY, MOVE_NONE, MOVE_NONE, 0.0F, 0.0F }
} ;
TAG_POSE leon_tag_win[] = {
	{ ZACK, ZACK_TAG_WIN_LEON2, LEON_TAG_WIN_ZACK, -0.942F, 0.0F },
	{ BASS, BASS_TAG_WIN_LEON, LEON_TAG_WIN_BASS, 1.05F, 0.0F },
	{ CHR_ANY, MOVE_NONE, MOVE_NONE, 0.0F, 0.0F }
} ;
TAG_POSE bass_tag_win[] = {
	{ TINA, TINA_TAG_WIN_BASS, BASS_TAG_WIN_TINA, -0.56F, 1.33F },
	{ LEON, LEON_TAG_WIN_BASS, BASS_TAG_WIN_LEON, -1.05F, 0.0F },
	{ CHR_ANY, MOVE_NONE, MOVE_NONE, 0.0F, 0.0F }
} ;
TAG_POSE leifang_tag_win[] = {
	{ JANNLEE, JANNLEE_TAG_WIN_LEIFANG, LEIFANG_TAG_WIN_JANNLEE, 0.938F, 0.0F },
	{ TINA, TINA_TAG_WIN_LEIFANG, LEIFANG_TAG_WIN_TINA, 0.6F, 0.0F },
	{ HELENA, HELENA_TAG_WIN_LEIFANG, LEIFANG_TAG_WIN_HELENA, -0.5F, 0.0F },
	{ CHR_ANY, MOVE_NONE, MOVE_NONE, 0.0F, 0.0F }
} ;
TAG_POSE ayane_tag_win[] = {
	{ EIN, EIN_TAG_WIN_AYANE, AYANE_TAG_WIN_EIN, 2.9F, -0.25F },
	{ CHR_ANY, MOVE_NONE, MOVE_NONE, 0.0F, 0.0F }
} ;
TAG_POSE boss_tag_win[] = { { CHR_ANY, MOVE_NONE, MOVE_NONE, 0.0F, 0.0F } } ;
TAG_POSE other_tag_win[] = { { CHR_ANY, MOVE_NONE, MOVE_NONE, 0.0F, 0.0F } } ;
TAG_POSE *chr_tag_win[CHR_MAX] = {
	zack_tag_win, tina_tag_win, jannlee_tag_win, ein_tag_win,
	hayabusa_tag_win, kasumi_tag_win, genfu_tag_win, helena_tag_win,
	leon_tag_win, bass_tag_win, other_tag_win, other_tag_win,
	leifang_tag_win, ayane_tag_win, other_tag_win, other_tag_win,
	other_tag_win, other_tag_win, other_tag_win, other_tag_win,
	other_tag_win, other_tag_win, boss_tag_win
} ;

/* the partner's pose in it, by character */
Uint16 partner_win[CHR_MAX] = {
	MOVE_POSE + 1, MOVE_POSE + 2, JANNLEE_WIN6, MOVE_POSE, MOVE_POSE + 1, MOVE_POSE, MOVE_POSE + 3, MOVE_POSE + 3,
	MOVE_POSE + 4, MOVE_POSE + 4, MOVE_POSE, MOVE_POSE, MOVE_POSE + 1, MOVE_POSE + 3, MOVE_POSE, MOVE_POSE,
	MOVE_POSE, MOVE_POSE, MOVE_POSE, MOVE_POSE, MOVE_POSE, MOVE_POSE, MOVE_POSE
} ;

/* the poses that want the partner on the other side */
CHR_POSE partner_other_side[] = {
	{ AYANE, MOVE_POSE + 2 }, { HAYABUSA, MOVE_POSE + 4 }, { KASUMI, MOVE_POSE + 4 }, { EIN, MOVE_POSE + 1 },
	{ JANNLEE, MOVE_POSE + 1 }, { KASUMI, MOVE_POSE + 2 }, { LEON, MOVE_POSE + 1 }, { BASS, BASS_WIN4 },
	{ CHR_ANY, MOVE_NONE }
} ;

/* getting up from the back and from the face, by PL_INFO.view_side */
Uint16 rise_move[2][4] = {
	{ MOVE_GETUP_PLACE, MOVE_GETUP_PLACE + 1, MOVE_GETUP_PLACE, MOVE_GETUP_PLACE + 1 },
	{ MOVE_GETUP_PLACE + 4, MOVE_GETUP_PLACE + 5, MOVE_GETUP_PLACE + 4, MOVE_GETUP_PLACE + 5 }
} ;

/* a beaten pair (not used) */
TAG_POSE tag_lose_common = { CHR_ANY, MOVE_LOSE, MOVE_LOSE, 1.0F, -1.0F } ;

#pragma inline( chr_pose_get )

void win_init( void )
{
	Sint32 i ;

	for( i = 0 ; i < PL_MAX ; i ++ ) {
		win_posed[i] = 0 ;
		win_move[i] = MOVE_NONE ;
	}
	play_stat_win = PLAY_ONE ;
	play_stat_pl = PLAY_ONE ;
	win_by_key = 0 ;
}

/* does a player's pose go with the other, or the stage? (WIN_) */
Uint8 win_cond_ck( Sint32 pl, Uint8 cond )
{
	Uint8 ret = 0 ;
	Sint32 opl = pl ^ 1 ;
	PL_INFO *p = &pl_info[pl] ;
	PL_INFO *opp = &pl_info[opl] ;

	if( p->chr == KASUMI && ( p->costume == 2 || p->costume == 3 ) && p->entry == 0 ) {
		if( cond == WIN_COM ) ret = 1 ;
	} else if( opp->chr == cond ) {
		ret = 1 ;
	} else if( ( cond & 0xF0 ) == WIN_STAGE( 0 ) ) {
		if( game_mode == MODE_STORY && play_stat == PLAY_ONE && ( cond & 0x0F ) == stage_cnt + 1 ) ret = 1 ;
	} else {
		switch( cond ) {
		case WIN_MAN:
			if( chr_woman[opp->chr] == 0 ) ret = 1 ;
			break ;
		case WIN_WOMAN:
			if( chr_woman[opp->chr] ) ret = 1 ;
			break ;
		case WIN_ANY:
			ret = 1 ;
			break ;
		}
	}
	return ret ;
}

/* the poses a player picks from */
Uint16 *chr_pose_get( Sint32 pl )
{
	Uint16 *pose = pose_common ;
	PL_INFO *p = &pl_info[pl] ;
	WIN_CHR *list ;

	for( list = win_chr ; list->chr != CHR_ANY ; list ++ ) {
		if( p->chr == list->chr && win_cond_ck( pl, list->cond ) == 1 ) {
			pose = list->pose ;
			break ;
		}
	}
	return pose ;
}

/* the winner's pose picked: after the match's last round the one for whom it beat, else by how it won, else
   by the button held, or one of the three at random but not the last one again */
void win_pose_get( void )
{
	Sint32 pl, no ;
	PL_INFO *p ;
	WIN_POSE *list ;
	Uint16 *pose ;
	Uint16 move = MOVE_NONE ;

	pl = win_pl ;
	if( pl != 0 && pl != 1 ) pl = 0 ;
	p = &pl_info[pl] ;
	if( win_need <= p->win ) {
		for( list = chr_win[p->chr] ; list->move != MOVE_NONE ; list ++ ) {
			if( win_cond_ck( pl, list->cond ) == 1 ) {
				move = list->move ;
				break ;
			}
		}
	}
	if( move == MOVE_NONE ) {
		no = -1 ;
		pose = chr_pose_get( pl ) ;
		if( life_max[pl] == p->life ) {
			if( win_need <= p->win && perfect_all[pl] == 1 && ( game_mode != MODE_STORY || play_stat ) ) no = WP_PERFECT_ALL ;
			else no = WP_PERFECT ;
		}
		if( win_special[pl] == 1 ) {
			if( no == -1 && p->chr == GENFU ) no = WP_SPECIAL ;
		} else if( !time_left && !time_frac && p->chr == BASS ) {
			no = WP_SPECIAL ;
		}
		if( no < 0 ) {
			no = nlRand() & 1 ;
			if( no >= win_pose_old[pl] ) no ++ ;
		}
		win_by_key = 0 ;
		if( p->entry == 1 ) {
			switch( key[pl].on & KEY_BUTTON ) {
			case KEY_B1:
			case KEY_B1 | KEY_B2:
				no = 0 ;
				break ;
			case KEY_B2:
			case KEY_B2 | KEY_B3:
				no = 1 ;
				break ;
			case KEY_B3:
			case KEY_B3 | KEY_B1:
				no = 2 ;
				break ;
			}
			if( key[pl].on & KEY_BUTTON ) win_by_key = 1 ;
		}
		/* her third pose isn't for this costume */
		if( p->chr == KASUMI && p->costume == 4 && no == 2 ) {
			if( win_pose_old[pl] ) no = 0 ;
			else no = 1 ;
		}
		if( no >= WP_SPECIAL ) {
			if( p->chr == GENFU ) move = GENFU_PUT_ON ;
			else if( p->chr == BASS ) move = BASS_WIN2 ;
			else move = MOVE_POSE ;
		} else {
			move = pose[no] ;
		}
		if( no >= 0 && no < WP_WIN_MAX ) {
			if( p->chr == BANKOTSUBOU ) {
				no = -1 ;
				if( p->entry == 1 ) {
					switch( key[pl].on & KEY_BUTTON ) {
					case KEY_B1:
						no = 0 ;
						break ;
					case KEY_B2:
						no = 1 ;
						break ;
					case KEY_B3:
						no = 2 ;
						break ;
					case KEY_B1 | KEY_B2:
						no = 3 ;
						break ;
					}
				}
				if( no < 0 ) {
					no = nlRand() % 3 ;
					if( no >= win_pose_old[pl] ) no ++ ;
				}
				switch( no ) {
				case 0:
				case 1:
				case 2:
					move = pose[no] ;
					break ;
				case 3:
					move = BANKOTSUBOU_WIN3 ;
					break ;
				}
			}
			win_pose_old[pl] = no ;
		}
	}
	win_move[pl] = move ;
}

/* a round that is over: the winner turns to the view and takes its pose, and the other is no longer drawn.
   One that lost with life left takes its own pose as the continue is asked for, and whoever lies gets up,
   but for a loser with no life */
void win_main( void )
{
	Uint32 pl ;
	Sint32 opl, i ;
	PL_INFO *p, *opp ;
	Sint32 ok = 1 ;

	if( play_stat_win == PLAY_STAT_NONE ) play_stat_win = play_stat_pl ;
	pl = win_pl ;
	if( pl == 0 || pl == 1 ) {
		opl = pl ^ 1 ;
		p = &pl_info[pl] ;
		opp = &pl_info[opl] ;
	} else {
		ok = 0 ;
	}
	if( ok == 1 ) {
		if( opp->act == ACT_STAND ) {
			if( opp->life ) {
				if( announce_no == ANNOUNCE_CONTINUE ) {
					if( win_posed[opl] == 0 ) {
						win_posed[opl] = 1 ;
						move_set( MOVE_LOSE, opl, MV_PLAY ) ;
					} else if( opp->move != MOVE_LOSE ) {
						win_posed[opl] = 0 ;
					}
				}
			} else {
				pose_next_set( opl ) ;
			}
		}
		if( edge_drop_on == 0 && p->act == ACT_STAND && ( p->move == MOVE_STAND || p->move == MOVE_GUARD ) && win_posed[pl] == 0 ) {
			win_turn( pl ) ;
			win_posed[pl] = 1 ;
			if( game_mode == MODE_TAG ) tag_win_set( pl ) ;
			else move_set( win_move[pl], pl, MV_PLAY ) ;
			opp->disp = 0 ;
		}
	}
	for( i = 0 ; i < PL_MAX ; i ++ ) {
		p = &pl_info[i] ;
		if( edge_drop_on == 1 || ( i != win_pl && p->life == 0 ) ) continue ;
		if( p->act == ACT_DOWN ) {
			if( p->face_down == 0 ) move_set( rise_move[0][p->view_side], i, MV_PLAY ) ;
			else move_set( rise_move[1][p->view_side], i, MV_PLAY ) ;
		} else if( p->act == ACT_HIT && ( p->move == MOVE_HIT_SIDE || p->move == MOVE_HIT_SIDE2 ) ) {
			pl_move_next( i ) ;
		} else if( p->act == ACT_STAND && p->move == MOVE_GUARD_LOW ) {
			move_set( MOVE_RISE, i, MV_PLAY ) ;
		} else if( p->chr == HELENA && p->act == ACT_STAND && p->move == HELENA_STANCE ) {
			move_set( HELENA_STANCE_END, i, MV_PLAY ) ;
		}
		lane_stop( i ) ;
	}
}

/* going round the other stopped */
void lane_stop( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;

	if( p->act == ACT_STAND && p->move >= MOVE_ROUND && p->move <= MOVE_FREE_WAY_END ) {
		if( p->move < MOVE_FREE_WAY ) move_set( p->move - MOVE_ROUND + MOVE_ROUND_STOP, pl, MV_PLAY ) ;
		else move_set( p->move - MOVE_FREE_WAY + MOVE_ROUND_STOP, pl, MV_PLAY ) ;
		free_way[pl] = 0 ;
	}
}

/* a pair's pose: the two characters' own, or the winner's with its partner beside it */
void tag_win_set( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Uint8 chr = team_chr[pl][PARTNER_NO( pl_info[pl].slot )] ;
	TAG_POSE pose ;
	TAG_POSE *rec ;
	CHR_POSE *list ;

	pose.move = MOVE_NONE ;
	for( rec = chr_tag_win[p->chr] ; rec->move != MOVE_NONE ; rec ++ ) {
		if( rec->chr == CHR_ANY || chr == rec->chr ) {
			pose = *rec ;
			break ;
		}
	}
	if( pose.move == MOVE_NONE || win_by_key == 1 ) {
		move_set( win_move[pl], pl, MV_PLAY ) ;
		pose = tag_win_common ;
		pose.with = partner_win[chr] ;
		for( list = partner_other_side ; list->move != MOVE_NONE ; list ++ ) {
			if( p->chr == list->chr && p->move == list->move ) {
				pose.side = -pose.side ;
				break ;
			}
		}
	} else {
		move_set( pose.move, pl, MV_PLAY ) ;
		win_move[pl] = pose.move ;
	}
	partner_pose_set( pl, &pose, TP_WIN ) ;
}

/* a player comes in */
void appear_set( Sint32 pl )
{
	Uint16 move = MOVE_NONE ;
	PL_INFO *p = &pl_info[pl] ;
	PL_INFO *opp = &pl_info[pl ^ 1] ;
	WIN_POSE *list ;
	Uint16 *pose ;

	if( play_stat == PLAY_TWO && pl == main_pl ) {
		if( p->chr == HAYABUSA && opp->chr == KASUMI ) move = HAYABUSA_APPEAR_KASUMI ;
		else if( p->chr == BASS && opp->chr == TINA ) move = BASS_APPEAR_TINA ;
		else if( p->chr == TINA && opp->chr == BASS ) move = TINA_APPEAR_BASS ;
		else {
			for( list = chr_streak[p->chr] ; list->move != MOVE_NONE ; list ++ ) {
				if( list->cond <= win_row ) {
					move = list->move ;
					break ;
				}
			}
		}
	} else if( game_mode == MODE_STORY && play_stat == PLAY_ONE && p->entry == 1 ) {
		if( continue_old == continue_num ) list = chr_story[p->chr] ;
		else list = chr_retry[p->chr] ;
		for( ; list->move != MOVE_NONE ; list ++ ) {
			if( win_cond_ck( pl, list->cond ) == 1 ) {
				move = list->move ;
				break ;
			}
		}
	}
	if( move == MOVE_NONE ) {
		pose = chr_pose_get( pl ) ;
		move = pose[WP_APPEAR] ;
	}
	if( p->chr == BASS && move == MOVE_APPEAR && chr_woman[opp->chr] ) move = BASS_APPEAR_WOMAN ;
	att_row[pl] = 3 ;
	move_set( move, pl, MV_PLAY ) ;
}

/* and a pair */
void tag_appear_set( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Uint8 chr ;
	TAG_POSE pose ;
	TAG_POSE *rec ;

	pose.move = MOVE_NONE ;
	chr = team_chr[pl][PARTNER_NO( pl_info[pl].slot )] ;
	for( rec = chr_tag_appear[p->chr] ; rec->move != MOVE_NONE ; rec ++ ) {
		if( rec->chr == CHR_ANY || chr == rec->chr ) {
			pose = *rec ;
			break ;
		}
	}
	if( pose.move == MOVE_NONE ) {
		pose = tag_appear_common ;
		appear_set( pl ) ;
	} else {
		att_row[pl] = 3 ;
		move_set( pose.move, pl, MV_PLAY ) ;
	}
	partner_pose_set( pl, &pose, TP_APPEAR ) ;
}

/* the partner in a move of its own at pos */
#pragma inline( partner_put )
static void partner_put( Sint32 pl, Sint32 motion, VECTOR *pos, Uint32 kind )
{
	partner_throw_set( pl, motion, pos ) ;
	partner_end_set( kind ) ;
}

/* the partner put beside a player, in its part of the pose */
void partner_pose_set( Sint32 pl, TAG_POSE *rec, Sint32 kind )
{
	PL_INFO *p = &pl_info[pl] ;
	Uint8 slot = p->slot ^ 2 ;
	MD_MOVE_REC *move ;
	VECTOR pos ;
	Uint16 motion ;
	Sint32 ang ;

	move = slot_data( slot, MD_MOVE ) ;
	motion = move[rec->with].motion ;
	ang = p->ang ;
	pos.x = p->x + fsca_cos( ang ) * rec->front ;
	pos.z = p->z - fsca_sin( ang ) * rec->front ;
	if( p->foot == 0 ) ang += 0x4000 ;
	else ang -= 0x4000 ;
	pos.x += fsca_cos( ang ) * rec->side ;
	pos.z += -( fsca_sin( ang ) * rec->side ) ;
	pos.y = ground_y_get( pl ) ;
	switch( kind ) {
	case TP_APPEAR:
		partner_put( pl, motion, &pos, PARTNER_NEXT ) ;
		break ;
	case TP_WIN:
		partner_put( pl, motion, &pos, PARTNER_HOLD ) ;
		break ;
	}
}

/* the winner put where its pose has room: halfway to the middle, or a step off a wall that is near, and
   a step from the other */
void win_pos_set( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Sint32 near, ang, n ;
	Float dist ;
	VECTOR add ;

	if( stg_part_now == 0 && stg_no[stg_bank] != STG_BIO_LAB ) {
		add.x = -( p->x * 0.5F ) ;
		add.y = 0.0F ;
		add.z = -( p->z * 0.5F ) ;
		WIN_POS_ADD( p, pl, &add ) ;
	} else {
		n = wall_near_get( &near, &dist, p->x, p->z ) ;
		if( n >= HIT_WALL ) {
			add.x = fsca_sin( near ) * WIN_STEP ;
			add.y = 0.0F ;
			add.z = fsca_cos( near ) * WIN_STEP ;
			WIN_POS_ADD( p, pl, &add ) ;
		}
	}
	ang = opp_ang_get( pl ) + 0x4000 ;
	add.x = -( fsca_sin( ang ) * WIN_STEP ) ;
	add.y = 0.0F ;
	add.z = -( fsca_cos( ang ) * WIN_STEP ) ;
	WIN_POS_ADD( p, pl, &add ) ;
	p->foot = 0 ;
}

/* and turned to the view its pose is seen from */
Sint32 win_turn( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	VECTOR pos ;
	Sint32 ang ;

	win_pos_set( pl ) ;
	win_view_get( pl, win_move[pl], &pos ) ;
	ang = fatan2( -pos.z + p->z, pos.x - p->x ) ;
	p->dir = ang ;
	p->ang = ang ;
	att_row[pl] = 3 ;
	return 0 ;
}

/* is a player in its pose? */
Uint8 win_pose_ck( Sint32 pl )
{
	PL_INFO *p = &pl_info[pl] ;
	Uint8 ret = 0 ;

	if( p->act == ACT_OTHER && win_posed[pl] == 1 && p->move == win_move[pl] ) ret = 1 ;
	return ret ;
}
