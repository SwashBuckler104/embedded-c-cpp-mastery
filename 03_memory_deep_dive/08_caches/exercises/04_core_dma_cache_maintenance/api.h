#ifndef DMA_CACHE_API_H
#define DMA_CACHE_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define DCACHE_LINE 32u

bool dma_buf_ok(uint32_t addr, size_t len);
int dma_send(uint32_t addr, size_t len);
int dma_recv_start(uint32_t addr, size_t len);
void dma_recv_done(uint32_t addr, size_t len);

/* Provided by the platform (the test simulates them). */
void dcache_clean(uint32_t addr, size_t len);
void dcache_invalidate(uint32_t addr, size_t len);
void dma_hw_tx(uint32_t addr, size_t len);
void dma_hw_rx(uint32_t addr, size_t len);
#endif
