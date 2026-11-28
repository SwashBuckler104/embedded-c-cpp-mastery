#ifndef SPI_CTX_H
#define SPI_CTX_H
#include <stdint.h>

/* Each DMA buffer starts on its own 32-byte boundary (a cache line on
 * Cortex-M7) and is a whole number of lines long, so cache maintenance on a
 * buffer never touches `state`. The struct inherits 32-byte alignment. */
typedef struct {
    uint8_t state;
    _Alignas(32) uint8_t rx[64];
    _Alignas(32) uint8_t tx[64];
} spi_ctx_t;

#endif
