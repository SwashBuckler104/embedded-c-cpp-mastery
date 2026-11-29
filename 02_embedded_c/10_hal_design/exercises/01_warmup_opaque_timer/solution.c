#include <stdbool.h>
#include <stddef.h>

#include "api.h"

struct swtimer {
    bool live;
    uint32_t period_ms;
    uint32_t accumulated_ms;
    swtimer_cb_t cb;
    void *ctx;
};

static struct swtimer s_pool[SWTIMER_POOL];

swtimer_t *swtimer_create(uint32_t period_ms, swtimer_cb_t cb, void *ctx) {
    if (period_ms == 0u || cb == NULL) {
        return NULL;
    }
    for (size_t i = 0; i < SWTIMER_POOL; i++) {
        if (!s_pool[i].live) {
            s_pool[i] = (struct swtimer){true, period_ms, 0, cb, ctx};
            return &s_pool[i];
        }
    }
    return NULL;
}

static bool from_pool(const swtimer_t *t) {
    for (size_t i = 0; i < SWTIMER_POOL; i++) {
        if (t == &s_pool[i]) { /* equality is defined for any two pointers */
            return true;
        }
    }
    return false;
}

int swtimer_destroy(swtimer_t *t) {
    if (t == NULL || !from_pool(t) || !t->live) {
        return -1;
    }
    t->live = false;
    return 0;
}

void swtimer_advance(uint32_t elapsed_ms) {
    for (size_t i = 0; i < SWTIMER_POOL; i++) {
        struct swtimer *t = &s_pool[i];
        if (!t->live) {
            continue;
        }
        t->accumulated_ms += elapsed_ms;
        while (t->live && t->accumulated_ms >= t->period_ms) {
            t->accumulated_ms -= t->period_ms;
            t->cb(t->ctx); /* the callback may destroy its own timer */
        }
    }
}

unsigned swtimer_live_count(void) {
    unsigned n = 0;
    for (size_t i = 0; i < SWTIMER_POOL; i++) {
        n += s_pool[i].live ? 1u : 0u;
    }
    return n;
}
