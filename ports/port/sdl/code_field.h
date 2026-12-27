/*
 * code_field.h  A join code or an address put together: typed, or a character at a time on a pad (code_field.c)
 */

#ifndef CODE_FIELD_H
#define CODE_FIELD_H

#include <stdint.h>

enum { FIELD = 40 };      /* the longest text */

typedef struct {
    char text[FIELD + 1];
    int editing, cursor;    /* a pad's: the cursor on one of the code's 18 characters */
} FIELD_TEXT;

void field_add(FIELD_TEXT* f, const char* s);       /* the characters of s that can be in one */
void field_edit(FIELD_TEXT* f);             /* on a pad from here: a code of zeros where there is none yet */
void field_turn(FIELD_TEXT* f, int way);    /* up or down on the cursor's character */
void field_draw(uint32_t* dst, int dst_w, int dst_h, const FIELD_TEXT* f, int x0, int y, uint32_t color, int cursor);

#endif
