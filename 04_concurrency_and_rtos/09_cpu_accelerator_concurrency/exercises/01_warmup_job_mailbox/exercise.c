#include "api.h"

void mb_init(mailbox_t *m) { atomic_init(&m->state, MB_EMPTY); }

bool cpu_submit(mailbox_t *m, const uint32_t arg[4]) {
    /* TODO */
    (void)m;
    (void)arg;
    return false;
}

bool cpu_collect(mailbox_t *m, uint32_t *result) {
    /* TODO */
    (void)m;
    (void)result;
    return false;
}

bool dev_take(mailbox_t *m, uint32_t arg[4]) {
    /* TODO */
    (void)m;
    (void)arg;
    return false;
}

void dev_complete(mailbox_t *m, uint32_t result) {
    /* TODO */
    (void)m;
    (void)result;
}
