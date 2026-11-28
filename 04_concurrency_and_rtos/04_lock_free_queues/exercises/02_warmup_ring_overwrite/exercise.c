#include "api.h"

void hist_init(history_t *h) {
    h->head = 0;
    h->count = 0;
}

void hist_push(history_t *h, int32_t v) {
    (void)h;
    (void)v; /* TODO */
}

size_t hist_count(const history_t *h) {
    (void)h;
    return 0; /* TODO */
}

size_t hist_snapshot(const history_t *h, int32_t *out) {
    (void)h;
    (void)out;
    return 0; /* TODO */
}
