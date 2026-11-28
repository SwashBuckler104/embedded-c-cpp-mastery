#include "api.h"

void hist_init(history_t *h) {
    h->head = 0;
    h->count = 0;
}

void hist_push(history_t *h, int32_t v) {
    h->buf[h->head % HIST_CAP] = v;
    h->head++;
    if (h->count < HIST_CAP) {
        h->count++;
    }
}

size_t hist_count(const history_t *h) { return h->count; }

size_t hist_snapshot(const history_t *h, int32_t *out) {
    const uint32_t oldest = h->head - h->count;
    for (uint32_t i = 0; i < h->count; i++) {
        out[i] = h->buf[(oldest + i) % HIST_CAP];
    }
    return h->count;
}
