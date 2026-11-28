#define _POSIX_C_SOURCE 200809L
#include <sched.h>

#include "api.h"

static sample_t s_slot;
static volatile bool s_full;

void mailbox_publish(const sample_t *s) {
    while (s_full) {
        sched_yield(); /* wait for the consumer to empty the slot */
    }
    s_slot = *s;
    s_full = true;
}

bool mailbox_take(sample_t *out) {
    if (!s_full) {
        return false;
    }
    *out = s_slot;
    s_full = false;
    return true;
}
