#include "api.h"

void mb_init(mailbox_t *m) { atomic_init(&m->state, MB_EMPTY); }

bool cpu_submit(mailbox_t *m, const uint32_t arg[4]) {
    /* Acquire: the device's last use of the mailbox (reading arg) happens before we overwrite. */
    if (atomic_load_explicit(&m->state, memory_order_acquire) != MB_EMPTY) {
        return false;
    }
    for (int i = 0; i < 4; i++) {
        m->arg[i] = arg[i];
    }
    atomic_store_explicit(&m->state, MB_SUBMITTED, memory_order_release); /* publish the args */
    return true;
}

bool cpu_collect(mailbox_t *m, uint32_t *result) {
    if (atomic_load_explicit(&m->state, memory_order_acquire) != MB_DONE) {
        return false;
    }
    *result = m->result; /* safe: the acquire saw the device's release */
    atomic_store_explicit(&m->state, MB_EMPTY, memory_order_release);
    return true;
}

bool dev_take(mailbox_t *m, uint32_t arg[4]) {
    if (atomic_load_explicit(&m->state, memory_order_acquire) != MB_SUBMITTED) {
        return false;
    }
    for (int i = 0; i < 4; i++) {
        arg[i] = m->arg[i];
    }
    /* Only the device moves SUBMITTED -> RUNNING, so a plain store is enough (no CAS). */
    atomic_store_explicit(&m->state, MB_RUNNING, memory_order_relaxed);
    return true;
}

void dev_complete(mailbox_t *m, uint32_t result) {
    m->result = result;
    atomic_store_explicit(&m->state, MB_DONE, memory_order_release); /* publish the result */
}
