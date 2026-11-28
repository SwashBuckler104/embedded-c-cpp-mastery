#include <stdalign.h>
#include <stdlib.h>

#include "api.h"
#include "emb_test.h"

static unsigned s_rejected;

bool dma_start(const void *buf, size_t len) {
    if ((uintptr_t)buf % DMA_ALIGN != 0u || len % DMA_ALIGN != 0u) {
        s_rejected++;
        return false;
    }
    return true;
}

static spi_ctx_t s_ctx; /* static storage gets the type's alignment */

TEST(buffers_are_dma_aligned) {
    CHECK_EQ(offsetof(spi_ctx_t, rx) % DMA_ALIGN, 0);
    CHECK_EQ(offsetof(spi_ctx_t, tx) % DMA_ALIGN, 0);
    CHECK(alignof(spi_ctx_t) >= DMA_ALIGN);
}

TEST(transfer_static_instance) {
    s_rejected = 0;
    CHECK(spi_transfer(&s_ctx, 16));
    CHECK_EQ(s_rejected, 0);
    CHECK_EQ(s_ctx.state, 2);
}

TEST(transfer_heap_instance) {
    spi_ctx_t *ctx = aligned_alloc(alignof(spi_ctx_t), sizeof(spi_ctx_t));
    REQUIRE(ctx != NULL);
    s_rejected = 0;
    CHECK(spi_transfer(ctx, 64));
    CHECK_EQ(s_rejected, 0);
    free(ctx);
}
