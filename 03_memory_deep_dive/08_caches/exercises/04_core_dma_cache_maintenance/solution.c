#include "api.h"

bool dma_buf_ok(uint32_t addr, size_t len) {
    return len > 0u && addr % DCACHE_LINE == 0u && len % DCACHE_LINE == 0u;
}

int dma_send(uint32_t addr, size_t len) {
    if (!dma_buf_ok(addr, len)) {
        return -1;
    }
    dcache_clean(addr, len); /* push the CPU's writes out to RAM, where DMA reads */
    dma_hw_tx(addr, len);
    return 0;
}

int dma_recv_start(uint32_t addr, size_t len) {
    if (!dma_buf_ok(addr, len)) {
        return -1;
    }
    dcache_invalidate(addr, len); /* no dirty line may be evicted over the DMA's data later */
    dma_hw_rx(addr, len);
    return 0;
}

void dma_recv_done(uint32_t addr, size_t len) {
    dcache_invalidate(addr, len); /* drop anything fetched while the DMA was writing */
}
