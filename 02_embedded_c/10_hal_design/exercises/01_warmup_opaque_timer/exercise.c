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
    /* TODO: validate, find a free slot */
    s_pool[0] = (struct swtimer){true, period_ms, 0, cb, ctx};
    return &s_pool[0];
}

int swtimer_destroy(swtimer_t *t) {
    /* TODO: validate the handle */
    if (t == NULL) {
        return -1;
    }
    t->live = false;
    return 0;
}

void swtimer_advance(uint32_t elapsed_ms) {
    /* TODO */
    (void)elapsed_ms;
}

unsigned swtimer_live_count(void) {
    /* TODO */
    return 0;
}
