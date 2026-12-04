/*
 * Exercise 04 - core (15 min) - Find the bug: the DMA engine that rejects our buffers
 *
 * TASK
 *   The SPI driver's DMA engine (and the data cache on a Cortex-M7) needs
 *   transfer buffers that start on a 32-byte boundary and whose size is a
 *   multiple of 32, so cache clean and invalidate operations never touch
 *   neighbouring data. The driver context keeps the buffers inline.
 *   dma_start() rejects them, and transfers never run.
 *
 *   Fix the spi_ctx_t definition. The driver code stays as it is.
 *
 * RULES
 *   Change only the struct. Both a static and a heap (aligned_alloc)
 *   instance must work.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   Done when every line says PASS.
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

/* The bug is in this struct. Fix the definition; leave spi_transfer() alone. */
typedef struct {
    uint8_t state;
    uint8_t rx[64];
    uint8_t tx[64];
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

/* ============ CHECKS (no need to edit below) ============ */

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

/*
 * HINTS (read one at a time)
 *
 * 1. Print offsetof(spi_ctx_t, rx). What alignment does the struct as a
 *    whole get?
 *
 * 2. C11 _Alignas(32) on a member raises that member's alignment, and with
 *    it the struct's.
 *
 * 3. With _Alignas(32) on rx and tx (both 64 bytes), state shares no cache
 *    line with either buffer. Instances must also be allocated with that
 *    alignment: static objects get it automatically, heap objects need
 *    aligned_alloc.
 *
 * FOLLOW-UP QUESTIONS
 *
 * - Why can a cache invalidate on a buffer that shares a line with state
 *   corrupt state? (The invalidate throws away a dirty CPU write to state
 *   in that line.)
 * - How do vendor HALs express this? (__ALIGNED(32), ALIGN_32BYTES, linker
 *   sections in non-cacheable RAM.)
 */
