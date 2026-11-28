#define _POSIX_C_SOURCE 200809L
#include <sched.h>
#include <stdatomic.h>

#include "api.h"

static sample_t s_slot;
static atomic_bool s_full;

void mailbox_publish(const sample_t *s) {
    /* acquire: the consumer's copy of the previous sample happens-before our overwrite */
    while (atomic_load_explicit(&s_full, memory_order_acquire)) {
        sched_yield();
    }
    s_slot = *s;
    /* release: the sample writes above become visible before the flag */
    atomic_store_explicit(&s_full, true, memory_order_release);
}

bool mailbox_take(sample_t *out) {
    /* acquire: seeing `true` guarantees we also see the producer's sample writes */
    if (!atomic_load_explicit(&s_full, memory_order_acquire)) {
        return false;
    }
    *out = s_slot;
    atomic_store_explicit(&s_full, false, memory_order_release);
    return true;
}
