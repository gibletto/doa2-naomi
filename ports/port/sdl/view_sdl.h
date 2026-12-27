/*
 * view_sdl.h  The window and what draws the game's picture in it (view_sdl.c), and the frames' times (pace_sdl.c)
 */

#ifndef VIEW_SDL_H
#define VIEW_SDL_H

#include <stdint.h>

#include "sdl_front.h"

typedef void VIEW_PAINT(uint32_t* frame, int w, int h);

int view_open(const char* title, int hidden);   /* 0, and why in SDL_GetError, when there is no window */
void view_draw(int frame);              /* the frame's lists drawn; frame: its number, for DOA2_STATS */
void view_read(uint32_t* argb);         /* the frame last drawn, at 640 by 480 */
int view_read_large(const char* name);  /* the frame last drawn, as large as it was, into a PNG; 0 where it can't be */
void view_show(void);                   /* the frame last drawn, at its time */
void view_show_over(VIEW_PAINT* paint, uint32_t clear);     /* and a menu painted over it; clear: its black there */
void view_show_page(const uint32_t* argb);      /* a page of the front end's own, 640 by 480 */
void view_shot(const char* name);       /* the window as the next picture shows it, into a PNG */
int view_key(const SDL_Event* e);       /* the window's changes and its keys (F3, F10, F11, Alt+Enter): 1 when it took one */
void view_to_picture(SDL_Event* e);     /* a mouse event's place in the picture's 640 by 480 */
void view_times(uint64_t game_us, uint64_t draw_us);    /* a frame's work, for F3's line */
void view_close(void);
SDL_Window* view_window(void);
SDL_Renderer* view_renderer(void);
SDL_GPUDevice* view_gpu(void);          /* NULL when another renderer draws */
const char* view_api(void);             /* what presents: "vulkan", "direct3d12", "opengl" or "" */

/* pace_sdl.c */
void pace_init(int free_run, int fixed);    /* free_run: no waits; fixed: the board's rate whatever doa2.cfg says */
void pace_wait(void);                   /* till the frame's time, before it is presented */
void pace_net(void (*call)(void), double hz);    /* a netplay's waits call it often; its rate, 0 for doa2.cfg's */
void pace_longer(double part);          /* the next frames this part longer */
double pace_part(void);                 /* what that is now: the sound is made as much longer */
void pace_presented(void);              /* after each present */
/* what a frame's time went to, for the log's line when it comes late; LOAD is within GAME, DRAW too */
enum { TOOK_GAME, TOOK_LOAD, TOOK_DRAW, TOOK_PRESENT, TOOK_SOUND, TOOK_WAKE, TOOK_COUNT };
void frame_took(int part, uint64_t us);
void frame_undrawn(void);               /* the game left this frame's picture out, as the board does */
void pace_idle(void);                   /* a menu, a pause or a start: the gap after it isn't a late frame */
void pace_renderer(void);               /* a renderer just made */
void pace_display(void);                /* another display or mode: vsync judged again */
void pace_judge(void);                  /* full screen or not: what paces the frames */
void pace_report(void);                 /* the run's late frames, to the log */

#endif
