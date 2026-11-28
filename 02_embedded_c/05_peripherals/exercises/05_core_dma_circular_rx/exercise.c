#include "api.h"

void dma_rx_init(dma_rx_t *d, const uint8_t *buf, uint16_t size) {
    d->buf = buf;
    d->size = size;
    d->last_pos = 0;
}

size_t dma_rx_read(dma_rx_t *d, uint16_t ndtr, uint8_t *out, size_t cap) {
    /* TODO: handle the wrap and the cap */
    uint16_t pos = (uint16_t)(d->size - ndtr);
    size_t n = 0;
    for (uint16_t i = d->last_pos; i < pos && n < cap; i++) {
        out[n++] = d->buf[i];
    }
    d->last_pos = pos;
    return n;
}
