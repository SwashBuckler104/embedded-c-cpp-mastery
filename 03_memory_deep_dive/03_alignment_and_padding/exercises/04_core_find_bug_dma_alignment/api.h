#ifndef DMA_ALIGN_API_H
#define DMA_ALIGN_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define DMA_ALIGN 32u
#include "spi_ctx.h"
/* Provided by the "hardware" (the test). */
bool dma_start(const void *buf, size_t len);
bool spi_transfer(spi_ctx_t *ctx, size_t len);
#endif
