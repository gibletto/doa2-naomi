/*
 * code_field.c  A join code or an address put together: typed, or a character at a time on a pad (code_field.h)
 */

#include <stdio.h>
#include <string.h>

#include "code_field.h"
#include "menu_font.h"
#include "menu_look.h"

enum { SCALE = 2, CW = 6 * SCALE };

static const char base32[] = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
static const char base36[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";

static int field_char(char c) {
    return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || c == '-' || c == '.' || c == ':';
}

void field_add(FIELD_TEXT* f, const char* s) {
    size_t n = strlen(f->text);
    for (; *s != 0 && n < FIELD; s++) {
        char c = *s >= 'a' && *s <= 'z' ? (char)(*s - 'a' + 'A') : *s;
        if (field_char(c)) {
            f->text[n++] = c;
        }
    }
    f->text[n] = 0;
}

/* the place on the line of the cursor's character: the dashes are places of their own */
static int field_at(const FIELD_TEXT* f) {
    return f->cursor + f->cursor / 6;
}

void field_edit(FIELD_TEXT* f) {
    if (strlen(f->text) != 20 || f->text[6] != '-' || f->text[13] != '-') {
        strcpy(f->text, "000000-000000-000000");
    }
    f->editing = 1, f->cursor = 0;
}

/* a pad's up or down on the cursor's character; the last is the check character, any of 0-9A-Z */
void field_turn(FIELD_TEXT* f, int way) {
    const char* set = f->cursor == 17 ? base36 : base32;
    int n = (int)strlen(set);
    const char* now = strchr(set, f->text[field_at(f)]);
    int k = now != NULL ? (int)(now - set) : 0;
    f->text[field_at(f)] = set[(k + way + n) % n];
}

void field_draw(uint32_t* dst, int dst_w, int dst_h, const FIELD_TEXT* f, int x0, int y, uint32_t color, int cursor) {
    char shown[FIELD + 4];
    snprintf(shown, sizeof shown, "%s%s", f->text, f->editing || !cursor ? "" : "_");
    menu_text(dst, dst_w, dst_h, x0, y, shown, color, SCALE);
    if (f->editing) {
        char c[2] = { f->text[field_at(f)], 0 };
        int x = x0 + field_at(f) * CW, i, j;
        for (j = -1; j < 7 * SCALE + 1; j++) {
            for (i = -1; i < 5 * SCALE + 1; i++) {
                if (x + i >= 0 && x + i < dst_w && y + j >= 0 && y + j < dst_h) {
                    dst[(y + j) * dst_w + x + i] = LOOK_PICK;
                }
            }
        }
        menu_text(dst, dst_w, dst_h, x, y, c, 0xFF04060Cu, SCALE);
    }
}
