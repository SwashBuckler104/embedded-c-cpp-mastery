#include "api.h"

/* Bug was: MIN(fifo_pop(), 0x7F) expanded to
 *   ((fifo_pop()) < (0x7F) ? (fifo_pop()) : (0x7F))
 * so every byte below 0x7F was popped twice: the first value was compared and
 * dropped, and the NEXT byte was stored. A function evaluates its arguments once. */
static inline unsigned min_u(unsigned a, unsigned b) { return a < b ? a : b; }
static inline size_t min_size(size_t a, size_t b) { return a < b ? a : b; }

size_t uart_read(uint8_t *dst, size_t max) {
    size_t n = min_size(fifo_level(), max);
    for (size_t i = 0; i < n; i++) {
        dst[i] = (uint8_t)min_u(fifo_pop(), 0x7Fu); /* clip to 7-bit ASCII */
    }
    return n;
}
