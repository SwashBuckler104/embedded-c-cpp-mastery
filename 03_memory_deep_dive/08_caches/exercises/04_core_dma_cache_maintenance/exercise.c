#include "api.h"

bool dma_buf_ok(uint32_t addr, size_t len) {
    /* TODO */
    (void)addr;
    return len > 0u;
}

int dma_send(uint32_t addr, size_t len) {
    /* TODO: cache maintenance */
    dma_hw_tx(addr, len);
    return 0;
}

int dma_recv_start(uint32_t addr, size_t len) {
    /* TODO: cache maintenance */
    dma_hw_rx(addr, len);
    return 0;
}

void dma_recv_done(uint32_t addr, size_t len) {
    /* TODO */
    (void)addr;
    (void)len;
}
