/*
 * update_install.c  Putting a newer release in: not here yet, as this port has no releases and no key to check one with
 */

#include <stddef.h>

#include "update_check.h"

int update_can_install(void) {
    return 0;
}

const char* update_cannot(void) {
    return "this build has no key to check an update with";
}

void update_install(void) {
}

int update_status(int* percent, const char** why) {
    if (percent != NULL) {
        *percent = 0;
    }
    if (why != NULL) {
        *why = "";
    }
    return UPDATE_IDLE;
}

void update_stop(void) {
}
