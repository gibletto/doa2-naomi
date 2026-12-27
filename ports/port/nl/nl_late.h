/*
 * nl_late.h  The library's drawing calls noted by the game's thread, with copies of the settings they were made under, and
 * carried out in their order by a thread on the other processor. What a note points to (a model) is the game's: before it
 * is changed, the drawing has to be past it (nl_late_touch)
 */

#ifndef NL_LATE_H
#define NL_LATE_H

#include <stddef.h>
#include <stdint.h>

/* DOA2_LATE: 0 each call is carried out at once, 1 by the thread, 2 by the game's own thread as late as it may, to find
   what forgets to wait. Not set: by the thread where the core draws (the MiSTer), unless doa2.cfg has second_core = off */
void nl_late_init(void);
void nl_late_end(void);

/* a call noted: put's n bytes filled in, then go. obj: the model it reads, or NULL */
void* nl_late_put(void (*run)(const void* d), size_t n);
void nl_late_go(const void* obj);
void nl_late_go_copy(const void* own, size_t size);     /* it has a copy of the model at own, so many bytes */

void nl_late_wait(void);                /* until all of it is done: a texture changes, the lists are read */
#define nl_late_touch(at, n) nl_late_touch_by(at, n, __builtin_return_address(0))
void nl_late_touch_by(const void* at, size_t n, const void* who);     /* who: the place that writes, for the log */
/* the bytes of a model the game writes to while a note of it waits to be drawn, as a cloth that is moved and drawn several
   times in a frame, or a body's part bent anew in each: its note holds a copy, so that nobody waits (nl_late_go_copy).
   0: the note reads the model itself (nl_late_go) */
size_t nl_late_copied(const void* obj);
/* the frame's last call is noted: until its drawing is done. After a way back only while there is time before the
   refresh, and then for the frames after it too until the drawing has caught up, never more than a frame ahead */
void nl_late_frame(void);
void nl_late_back(void);                /* the game goes back to an older state, and runs frames again before the next it draws */
int nl_late_more(void);                 /* for a call that can stop early: another waits behind it */
/* a front end's, where the sound has a thread of its own: that one put on the game's processor (1), where the game's thread
   waits for the drawing and leaves room, or let go again as it was (0); 0: it can't be moved. NULL: there is none.
   DOA2_LATE_SOUND=0: never asked */
extern int (*nl_late_sound)(int beside_game);
void nl_late_said(void);                /* the waits, by who asked for them, into the log */

#endif
