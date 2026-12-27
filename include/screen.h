/* What is done to the whole picture (screen.c): its colours, fades to and from black and white, the
   negative, the blur of the frames before, and the storyboards' effects of the whole screen. */
#ifndef SCREEN_H
#define SCREEN_H

#include "types.h"
#include "viewcol.h"

/* screen_req: what this frame starts (the game's side of it) */
#define SCREEN_CROSS		1		/* from the picture kept to the new one */
#define SCREEN_BLUR			2		/* the frame before is drawn over this one */
#define SCREEN_TO_BLACK		3
#define SCREEN_TO_WHITE		4
#define SCREEN_FROM_BLACK	5
#define SCREEN_FROM_WHITE	6
#define SCREEN_KEEP			7		/* the picture kept stays, and goes half dark */

/* eff_scene: what the storyboard has over the picture */
#define EFF_NONE			0
#define EFF_NEGA			1		/* the picture in negative, */
#define EFF_BLUR			2		/* the frame before over it, */
#define EFF_NEGA_BLUR		3		/* or both */
#define EFF_NEGA_CROSS		4		/* the negative, which EFF_CROSS can go with */
#define EFF_BLUR_OUT		7		/* the blur, going away by blur_alpha; nothing tests for 5 or 6 */
/* eff_scene2: and what starts as it ends */
#define EFF_KEEP			1		/* the picture is kept, */
#define EFF_CROSS			2		/* or shown over the new ones, for cross_time frames */

/* the two storyboard scenes whose picture is drawn out and broken */
#define SCENE_WARP			45
#define SCENE_WARP2			46

#define VIEW_COLOR_NOW		0x7777	/* a time: the colours change at once */
#define VIEW_COLOR_STD		4		/* the colours a scene starts in */

/* of the shared work (work.c) */
extern VIEW_COLOR view_color;
extern Uint8 finish_blur ;
extern Uint8 mono_on;
extern Uint8 screen_req ;		/* what the screen starts (SCREEN_) */

extern Sint32 unk_0C2438EC ;		/* nothing uses it */
extern Sint32 fade_time_req ;		/* how long a fade it starts takes, 0 for the usual time */

extern void screen_init( void ) ;
extern void screen_draw( void ) ;
extern void screen_blur( Float scale, Float alpha ) ;
extern void screen_nega( void ) ;
extern void view_color_to( VIEW_COLOR *p, Sint16 time ) ;
extern void view_color_no() ;		/* a scene's colours, and the time to them; no prototype: conte.c hands them on as ints */
extern void view_fog_set( void ) ;
extern void screen_reset( void ) ;
extern void screen_clear( void ) ;
extern void screen_clear2( void ) ;

extern void mtx_front_set( Float dist ) ;		/* the matrix at dist before the camera, facing it */
extern void mtx_front_set2( Float dist ) ;		/* the same but for the view's roll */

/* texdraw.c */
#define TEX_TV			0		/* the textures drawn into: the stage slot's own, for a television's picture, */
#define TEX_KEPT		2		/* the picture kept, */
#define TEX_ENV			3		/* and what each character slot reflects, from here on */
extern void tex_draw_init( void ) ;		/* set up, */
extern void tex_draw( void ) ;			/* and each frame */

#endif
