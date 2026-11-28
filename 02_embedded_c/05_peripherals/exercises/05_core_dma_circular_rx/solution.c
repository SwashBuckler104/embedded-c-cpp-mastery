#include <string.h>

#include "api.h"

void dma_rx_init(dma_rx_t *d, const uint8_t *buf, uint16_t size) {
    d->buf = buf;
    d->size = size;
    d->last_pos = 0;
}

size_t dma_rx_read(dma_rx_t *d, uint16_t ndtr, uint8_t *out, size_t cap) {
    /* NDTR counts down and reloads to size; ndtr == size means position 0. */
    uint16_t pos = (uint16_t)((d->size - ndtr) % d->size);
    size_t avail = pos >= d->last_pos ? (size_t)(pos - d->last_pos)
                                      : (size_t)(d->size - d->last_pos) + pos;
    size_t n = avail < cap ? avail : cap;
    size_t first = d->size - d->last_pos; /* bytes before the end of the buffer */
    if (first > n) {
        first = n;
    }
    memcpy(out, d->buf + d->last_pos, first);
    memcpy(out + first, d->buf, n - first);
    d->last_pos = (uint16_t)((d->last_pos + n) % d->size);
    /* A lap (more than size bytes between calls) is invisible here. Real systems
     * size the buffer for the worst gap between reads, process on the DMA
     * half-transfer and transfer-complete interrupts (so the gap can never
     * exceed half a buffer), and count UART overrun errors. */
    return n;
}
