#include <stdatomic.h>

#include "api.h"

static config_t s_buf[2];
static _Atomic(const config_t *) s_current;

void config_init(const config_t *initial) {
    s_buf[0] = *initial;
    atomic_store_explicit(&s_current, &s_buf[0], memory_order_release);
}

void config_publish(const config_t *next) {
    /* Only this writer changes s_current, so relaxed is enough to read it here. */
    const config_t *cur = atomic_load_explicit(&s_current, memory_order_relaxed);
    config_t *spare = (cur == &s_buf[0]) ? &s_buf[1] : &s_buf[0];
    *spare = *next; /* plain stores into the unpublished buffer */
    atomic_store_explicit(&s_current, spare, memory_order_release); /* publish */
}

const config_t *config_current(void) {
    return atomic_load_explicit(&s_current, memory_order_acquire);
}
