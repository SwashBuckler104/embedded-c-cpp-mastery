/*
 * Exercise 05 - core (25-35 min) - Receive a UART stream with circular DMA
 *
 * At high bit rates, one interrupt per byte is too much. The standard pattern: a DMA channel
 * copies every received byte into a RAM buffer in circular mode, forever, and software
 * periodically (on a timer, the UART idle-line interrupt, or the DMA half/full interrupts)
 * picks up whatever is new. The only hardware state you need is the DMA's NDTR register: the
 * number of transfers left before it wraps, counting down from the buffer size.
 *
 *      buf: [ . . . X X X X . . . . . ]      write position = size - NDTR
 *                   ^       ^
 *              last_pos    pos                new data: [last_pos, pos),
 *                                             possibly wrapping past the end
 *
 *     typedef struct {
 *         const uint8_t *buf;   // DMA target
 *         uint16_t size;        // its length; NDTR reloads to this value
 *         uint16_t last_pos;    // where the previous read stopped
 *     } dma_rx_t;
 *
 *     void   dma_rx_init(dma_rx_t *d, const uint8_t *buf, uint16_t size);
 *     // Copy the bytes received since the last call (at most cap of them) into out. ndtr is the
 *     // value just read from the DMA's NDTR register. Returns the number of bytes copied.
 *     size_t dma_rx_read(dma_rx_t *d, uint16_t ndtr, uint8_t *out, size_t cap);
 *
 * RULES
 *   - pos = size - ndtr, and ndtr == size means position 0 (it has just wrapped or not started).
 *   - If more than cap bytes are new, copy the oldest cap and leave the rest for the next call
 *     (last_pos advances by exactly what was copied).
 *   - You can't detect the DMA lapping the reader (more than size bytes between calls). Note in a
 *     comment what a real system does about that.
 *
 *   Expected complexity: O(bytes copied).
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    const uint8_t *buf;
    uint16_t size;
    uint16_t last_pos;
} dma_rx_t;

/* ===================== YOUR CODE ===================== */

void dma_rx_init(dma_rx_t *d, const uint8_t *buf, uint16_t size) {
    d->buf = buf;
    d->size = size;
    d->last_pos = 0;
}

size_t dma_rx_read(dma_rx_t *d, uint16_t ndtr, uint8_t *out, size_t cap) {
    /* TODO: handle the wrap and the cap */
    uint16_t pos = (uint16_t)(d->size - ndtr);
    size_t n = 0;
    for (uint16_t i = d->last_pos; i < pos && n < cap; i++) {
        out[n++] = d->buf[i];
    }
    d->last_pos = pos;
    return n;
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

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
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

/* --- simulated DMA writing a byte stream into a circular buffer -------- */
#define SIZE 16
static uint8_t g_buf[SIZE];
static uint16_t g_ndtr = SIZE;
static uint8_t g_next = 0;

static void dma_receive(unsigned n) {
    for (unsigned i = 0; i < n; i++) {
        g_buf[SIZE - g_ndtr] = g_next++;
        g_ndtr = (uint16_t)(g_ndtr == 1 ? SIZE : g_ndtr - 1); /* reload at zero */
    }
}

static void reset(void) {
    memset(g_buf, 0, sizeof g_buf);
    g_ndtr = SIZE;
    g_next = 0;
}

static int sequential(const uint8_t *p, size_t n, uint8_t first) {
    for (size_t i = 0; i < n; i++) {
        if (p[i] != (uint8_t)(first + i)) {
            return 0;
        }
    }
    return 1;
}

static void test_simple_reads(void) {
    reset();
    dma_rx_t d;
    dma_rx_init(&d, g_buf, SIZE);
    uint8_t out[64];
    check_eq((uintmax_t)dma_rx_read(&d, g_ndtr, out, sizeof out), 0, __LINE__);
    dma_receive(5);
    check_eq((uintmax_t)dma_rx_read(&d, g_ndtr, out, sizeof out), 5, __LINE__);
    check(sequential(out, 5, 0), __LINE__);
    dma_receive(3);
    check_eq((uintmax_t)dma_rx_read(&d, g_ndtr, out, sizeof out), 3, __LINE__);
    check(sequential(out, 3, 5), __LINE__);
}

static void test_read_across_the_wrap(void) {
    reset();
    dma_rx_t d;
    dma_rx_init(&d, g_buf, SIZE);
    uint8_t out[64];
    dma_receive(12);
    check_eq((uintmax_t)dma_rx_read(&d, g_ndtr, out, sizeof out), 12, __LINE__);
    dma_receive(10); /* positions 12..15 then 0..5 */
    check_eq((uintmax_t)dma_rx_read(&d, g_ndtr, out, sizeof out), 10, __LINE__);
    check(sequential(out, 10, 12), __LINE__);
}

static void test_exactly_at_the_end(void) {
    reset();
    dma_rx_t d;
    dma_rx_init(&d, g_buf, SIZE);
    uint8_t out[64];
    dma_receive(SIZE - 4);
    dma_rx_read(&d, g_ndtr, out, sizeof out);
    dma_receive(4); /* NDTR reloads to SIZE: position 0 */
    check_eq((uintmax_t)g_ndtr, (uintmax_t)SIZE, __LINE__);
    check_eq((uintmax_t)dma_rx_read(&d, g_ndtr, out, sizeof out), 4, __LINE__);
    check(sequential(out, 4, SIZE - 4), __LINE__);
}

static void test_capped_reads_resume_where_they_stopped(void) {
    reset();
    dma_rx_t d;
    dma_rx_init(&d, g_buf, SIZE);
    uint8_t out[64];
    dma_receive(10);
    check_eq((uintmax_t)dma_rx_read(&d, g_ndtr, out, 4), 4, __LINE__);
    check(sequential(out, 4, 0), __LINE__);
    dma_receive(8); /* wraps: 14 bytes pending */
    check_eq((uintmax_t)dma_rx_read(&d, g_ndtr, out, 6), 6, __LINE__);
    check(sequential(out, 6, 4), __LINE__);
    check_eq((uintmax_t)dma_rx_read(&d, g_ndtr, out, sizeof out), 8, __LINE__);
    check(sequential(out, 8, 10), __LINE__);
}

static void test_long_stream(void) {
    reset();
    dma_rx_t d;
    dma_rx_init(&d, g_buf, SIZE);
    uint8_t out[64];
    uint8_t expect = 0;
    for (int round = 0; round < 200; round++) {
        dma_receive((unsigned)(round % 13 + 1)); /* never more than SIZE between reads */
        size_t n = dma_rx_read(&d, g_ndtr, out, sizeof out);
        check(sequential(out, n, expect), __LINE__);
        expect = (uint8_t)(expect + n);
    }
    check_eq((uintmax_t)expect, (uintmax_t)g_next, __LINE__);
}

int main(void) {
    run("simple reads", test_simple_reads);
    run("read across the wrap", test_read_across_the_wrap);
    run("exactly at the end", test_exactly_at_the_end);
    run("capped reads resume where they stopped", test_capped_reads_resume_where_they_stopped);
    run("long stream", test_long_stream);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Available bytes: pos >= last_pos ? pos - last_pos : size - last_pos + pos.
 *
 * 2. Copy in at most two memcpy chunks: from last_pos to the end of the buffer (or to pos), then
 *    from 0.
 *
 * 3. Update last_pos = (last_pos + copied) % size.
 */
