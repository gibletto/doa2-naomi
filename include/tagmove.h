/* The moves of a tag battle's pairs, by character: how two come in and win together, their throws, and the throw one
   hands to the other. The numbers are each character's own (movedata.h). */
#ifndef TAGMOVE_H
#define TAGMOVE_H

#include "movedata.h"

/* the partner's part in a throw of the two, among the thrower's own moves */
#define MOVE_WITH( m )	( ( m ) + 2 )

/* CHR_TAG_APPEAR_PARTNER: how a character comes in with that partner */
#define ZACK_TAG_APPEAR_LEON				0xDB
#define ZACK_TAG_APPEAR_TINA				0xDC
#define TINA_TAG_APPEAR_BASS2				0xD8		/* as the partner, in BASS_TAG_APPEAR_TINA */
#define TINA_TAG_APPEAR_BASS				0xD9
#define TINA_TAG_APPEAR_ZACK				0xDA
#define JANNLEE_TAG_APPEAR_LEIFANG			0xDC
#define EIN_TAG_APPEAR_AYANE				0xDA
#define HAYABUSA_TAG_APPEAR_KASUMI			0xDD
#define KASUMI_TAG_APPEAR_HAYABUSA			0xDE
#define GENFU_TAG_APPEAR_HELENA2			0xDB		/* as the partner, in HELENA_TAG_APPEAR_GENFU */
#define GENFU_TAG_APPEAR_HELENA				0xDC
#define HELENA_TAG_APPEAR_GENFU				0xDF
#define HELENA_TAG_APPEAR_GENFU2			0xE0		/* as the partner, in GENFU_TAG_APPEAR_HELENA */
#define HELENA_TAG_APPEAR_LEIFANG			0xE1
#define LEON_TAG_APPEAR_ZACK				0xD9
#define LEON_TAG_APPEAR_BASS				0xDA
#define BASS_TAG_APPEAR_TINA				0xE3
#define BASS_TAG_APPEAR_TINA2				0xE4		/* as the partner, in TINA_TAG_APPEAR_BASS */
#define BASS_TAG_APPEAR_LEON				0xE5
#define LEIFANG_TAG_APPEAR_JANNLEE			0xDF
#define LEIFANG_TAG_APPEAR_HELENA			0xE0
#define AYANE_TAG_APPEAR_EIN				0xDE

/* CHR_TAG_WIN_PARTNER: and its pose as they win */
#define ZACK_TAG_WIN_LEON					0xDD
#define ZACK_TAG_WIN_LEON2					0xDE		/* as the partner, in LEON_TAG_WIN_ZACK */
#define ZACK_TAG_WIN_TINA					0xDF
#define TINA_TAG_WIN_BASS					0xDB
#define TINA_TAG_WIN_ZACK					0xDC
#define TINA_TAG_WIN_LEIFANG				0xDD
#define JANNLEE_TAG_WIN_LEIFANG				0xDD
#define JANNLEE_TAG_WIN_EIN					0xDE
#define JANNLEE_TAG_WIN_THROW				0xDF		/* how he ends LEIFANG_TAG_THROW_JANNLEE_WALL when it was the last hit */
#define EIN_TAG_WIN_JANNLEE					0xDB
#define EIN_TAG_WIN_HAYABUSA				0xDC
#define EIN_TAG_WIN_AYANE					0xDD
#define HAYABUSA_TAG_WIN_KASUMI				0xDE
#define HAYABUSA_TAG_WIN_EIN				0xDF
#define KASUMI_TAG_WIN_HAYABUSA				0xDF
#define GENFU_TAG_WIN_HELENA				0xDD
#define HELENA_TAG_WIN_GENFU				0xE2
#define HELENA_TAG_WIN_LEIFANG				0xE3
#define LEON_TAG_WIN_ZACK2					0xDB		/* as the partner, in ZACK_TAG_WIN_LEON */
#define LEON_TAG_WIN_ZACK					0xDC
#define LEON_TAG_WIN_BASS					0xDD
#define BASS_TAG_WIN_TINA					0xE6
#define BASS_TAG_WIN_LEON					0xE7
#define LEIFANG_TAG_WIN_JANNLEE				0xE1
#define LEIFANG_TAG_WIN_TINA				0xE2
#define LEIFANG_TAG_WIN_HELENA				0xE3
#define AYANE_TAG_WIN_EIN					0xDF

/* CHR_TAG_THROW_PARTNER: a throw the two make together; _WALL: what it ends in at a wall */
#define ZACK_TAG_THROW_LEON					0x164
#define TINA_TAG_THROW_BASS					0x190
#define TINA_TAG_THROW2_BASS				0x196		/* by the second command, as BASS_TAG_THROW2_TINA */
#define TINA_TAG_THROW_ZACK					0x199
#define JANNLEE_TAG_THROW_LEIFANG			0x151
#define JANNLEE_TAG_THROW_LEIFANG_WALL		0x154
#define EIN_TAG_THROW_AYANE					0x15A
#define HAYABUSA_TAG_THROW_KASUMI			0x1A1
#define KASUMI_TAG_THROW_HAYABUSA			0x171
#define GENFU_TAG_THROW_KASUMI				0x154
#define GENFU_TAG_THROW_AYANE				0x157
#define GENFU_TAG_THROW_HELENA				0x15A
#define HELENA_TAG_THROW_GENFU				0x185
#define LEON_TAG_THROW_ZACK					0x18E
#define LEON_TAG_THROW_BASS					0x191
#define BASS_TAG_THROW_TINA					0x18F
#define BASS_TAG_THROW_AYANE				0x192
#define BASS_TAG_THROW_ZACK					0x195
#define BASS_TAG_THROW2_TINA				0x198
#define LEIFANG_TAG_THROW_JANNLEE			0x16A
#define LEIFANG_TAG_THROW_JANNLEE_WALL		0x16D
#define AYANE_TAG_THROW_EIN					0x17E

/* CHR_TAG_PASS: the throw a character starts and any partner takes over */
#define ZACK_TAG_PASS						0x16A
#define TINA_TAG_PASS						0x19C
#define JANNLEE_TAG_PASS					0x157
#define EIN_TAG_PASS						0x15D
#define HAYABUSA_TAG_PASS					0x1A7
#define KASUMI_TAG_PASS						0x174
#define GENFU_TAG_PASS						0x15D
#define HELENA_TAG_PASS						0x188
#define LEON_TAG_PASS						0x194
#define BASS_TAG_PASS						0x19B
#define LEIFANG_TAG_PASS					0x170
#define AYANE_TAG_PASS						0x187

/* CHR_TAG_TAKE_IN: how a character comes in to take a throw over; CHR_TAG_TAKE: and the throw it makes */
#define ZACK_TAG_TAKE_IN					0x16C
#define ZACK_TAG_TAKE						0x16D
#define TINA_TAG_TAKE_IN					0x19E
#define TINA_TAG_TAKE						0x19F
#define JANNLEE_TAG_TAKE_IN					0x159
#define JANNLEE_TAG_TAKE					0x15A
#define EIN_TAG_TAKE_IN						0x15F
#define EIN_TAG_TAKE						0x160
#define HAYABUSA_TAG_TAKE_IN				0x1A9
#define HAYABUSA_TAG_TAKE					0x1AA
#define KASUMI_TAG_TAKE_IN					0x176
#define KASUMI_TAG_TAKE						0x177
#define GENFU_TAG_TAKE_IN					0x15F
#define GENFU_TAG_TAKE						0x160
#define HELENA_TAG_TAKE_IN					0x18A
#define HELENA_TAG_TAKE						0x18B
#define LEON_TAG_TAKE_IN					0x196
#define LEON_TAG_TAKE						0x197
#define LEON_TAG_TAKE_WALL					0x199
#define BASS_TAG_TAKE_IN					0x19D
#define BASS_TAG_TAKE						0x19E
#define LEIFANG_TAG_TAKE_IN					0x172
#define LEIFANG_TAG_TAKE					0x173
#define LEIFANG_TAG_TAKE_WALL				0x175
#define AYANE_TAG_TAKE_IN					0x189
#define AYANE_TAG_TAKE						0x18A

#endif
