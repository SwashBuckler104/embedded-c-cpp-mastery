#include <stdatomic.h>

#include "api.h"

static config_t s_buf[2];
static const config_t *s_current; /* TODO: a plain pointer: racy publication */

void config_init(const config_t *initial) {
    s_buf[0] = *initial;
    s_current = &s_buf[0];
}

void config_publish(const config_t *next) {
    config_t *spare = (s_current == &s_buf[0]) ? &s_buf[1] : &s_buf[0];
    *spare = *next;
    s_current = spare;
}

const config_t *config_current(void) { return s_current; }
