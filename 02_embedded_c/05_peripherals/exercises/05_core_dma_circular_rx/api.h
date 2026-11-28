#ifndef DMA_RX_API_H
#define DMA_RX_API_H
#include <stddef.h>
#include <stdint.h>
typedef struct {
    const uint8_t *buf;
    uint16_t size;
    uint16_t last_pos;
} dma_rx_t;
void dma_rx_init(dma_rx_t *d, const uint8_t *buf, uint16_t size);
size_t dma_rx_read(dma_rx_t *d, uint16_t ndtr, uint8_t *out, size_t cap);
#endif
