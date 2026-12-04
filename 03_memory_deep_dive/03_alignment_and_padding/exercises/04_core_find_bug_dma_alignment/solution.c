/*
 * Solution 04 - Find the bug: the DMA engine that rejects our buffers
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 *
 * THE BUG
 *   Without an alignment request, the struct has alignment 1: rx sits at
 *   offset 1 and tx at offset 65, so dma_start() rejects both addresses.
 *
 * THE FIX
 *   _Alignas(32) on rx and tx. Each buffer starts on its own 32-byte
 *   boundary (a cache line on Cortex-M7) and is a whole number of lines
 *   long, so cache maintenance on a buffer never touches state. The struct
 *   inherits 32-byte alignment, so static instances and aligned_alloc()
 *   instances are aligned too. The cost is padding: sizeof is now 160.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/* The DMA engine needs 32-byte aligned buffers whose size is a multiple of 32. */
#define DMA_ALIGN 32u

/* Provided in the CHECKS section: the "hardware" DMA engine. */
bool dma_start(const void *buf, size_t len);

/* ===================== YOUR CODE ===================== */

/* Each buffer on its own 32-byte boundary; the struct inherits that alignment. */
typedef struct {
    uint8_t state;
    _Alignas(32) uint8_t rx[64];
    _Alignas(32) uint8_t tx[64];
} spi_ctx_t;

/* The driver: starts both DMA transfers; false if the engine rejected a buffer. */
bool spi_transfer(spi_ctx_t *ctx, size_t len) {
    if (len > sizeof ctx->tx) {
        return false;
    }
    ctx->state = 1;
    const bool ok = dma_start(ctx->rx, sizeof ctx->rx) && dma_start(ctx->tx, sizeof ctx->tx);
    ctx->state = ok ? 2 : 0;
    return ok;
}

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

static int check_eq(size_t got, size_t want, int line) {
    if (got != want) {
        printf("      line %d: got %zu, expected %zu\n", line, got, want);
        failures++;
        return 0;
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

/* The "hardware": the DMA engine rejects a misaligned address or length. */
static unsigned s_rejected;

bool dma_start(const void *buf, size_t len) {
    if ((uintptr_t)buf % DMA_ALIGN != 0u || len % DMA_ALIGN != 0u) {
        s_rejected++;
        return false;
    }
    return true;
}

/* Static storage gets the type's alignment. */
static spi_ctx_t s_ctx;

static void test_buffers_are_dma_aligned(void) {
    check_eq(offsetof(spi_ctx_t, rx) % DMA_ALIGN, 0, __LINE__);
    check_eq(offsetof(spi_ctx_t, tx) % DMA_ALIGN, 0, __LINE__);
    check(_Alignof(spi_ctx_t) >= DMA_ALIGN, __LINE__);
}

static void test_transfer_static_instance(void) {
    s_rejected = 0;
    check(spi_transfer(&s_ctx, 16), __LINE__);
    check_eq(s_rejected, 0, __LINE__);
    check_eq(s_ctx.state, 2, __LINE__);
}

static void test_transfer_heap_instance(void) {
    spi_ctx_t *ctx = aligned_alloc(_Alignof(spi_ctx_t), sizeof(spi_ctx_t));
    if (!check(ctx != NULL, __LINE__)) {
        return;
    }
    s_rejected = 0;
    check(spi_transfer(ctx, 64), __LINE__);
    check_eq(s_rejected, 0, __LINE__);
    free(ctx);
}

int main(void) {
    run("rx and tx start on 32-byte boundaries", test_buffers_are_dma_aligned);
    run("transfer from a static context", test_transfer_static_instance);
    run("transfer from a heap context", test_transfer_heap_instance);
    return failures ? 1 : 0;
}
