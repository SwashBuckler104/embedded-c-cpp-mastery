#ifndef SPI_CTX_H
#define SPI_CTX_H
#include <stdint.h>

typedef struct {
    uint8_t state;
    uint8_t rx[64];
    uint8_t tx[64];
} spi_ctx_t;

#endif
