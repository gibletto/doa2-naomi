/* The ending (ending.c): the last scene of the story's winner, with the staff roll over it. */
#ifndef ENDING_H
#define ENDING_H

#include "types.h"

#define SCENE_NONE	0xFF

/* the work, in its order */
extern Uint8 ending_on ;
extern Sint32 ending_time ;				/* the frames gone by */
extern Uint8 ending_scene ;				/* its storyboard, SCENE_NONE for none */
extern Uint8 unk_0C242F89 ;				/* cleared, and never read */

extern void ending_init( void ) ;
extern void ending_test_init( void ) ;	/* for a storyboard picked by conte_test_task */
extern Sint32 ending_main( void ) ;		/* 1 when it is over */

#endif
