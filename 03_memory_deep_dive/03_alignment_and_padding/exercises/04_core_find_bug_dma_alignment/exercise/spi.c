#include "api.h"

bool spi_transfer(spi_ctx_t *ctx, size_t len) {
    if (len > sizeof ctx->tx) {
        return false;
    }
    ctx->state = 1;
    const bool ok = dma_start(ctx->rx, sizeof ctx->rx) && dma_start(ctx->tx, sizeof ctx->tx);
    ctx->state = ok ? 2 : 0;
    return ok;
}
