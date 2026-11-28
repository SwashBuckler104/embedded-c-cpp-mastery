#include "api.h"

#define MIN(a, b) ((a) < (b) ? (a) : (b))

size_t uart_read(uint8_t *dst, size_t max) {
    size_t n = MIN(fifo_level(), max);
    for (size_t i = 0; i < n; i++) {
        dst[i] = (uint8_t)MIN(fifo_pop(), 0x7Fu); /* clip to 7-bit ASCII */
    }
    return n;
}
