/*
 * Solution 05 - Receive a UART stream with circular DMA
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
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

/* ===================== SOLUTION ===================== */

void dma_rx_init(dma_rx_t *d, const uint8_t *buf, uint16_t size) {
    d->buf = buf;
    d->size = size;
    d->last_pos = 0;
}

size_t dma_rx_read(dma_rx_t *d, uint16_t ndtr, uint8_t *out, size_t cap) {
    /* NDTR counts down and reloads to size; ndtr == size means position 0. */
    uint16_t pos = (uint16_t)((d->size - ndtr) % d->size);
    size_t avail = pos >= d->last_pos ? (size_t)(pos - d->last_pos)
                                      : (size_t)(d->size - d->last_pos) + pos;
    size_t n = avail < cap ? avail : cap;
    size_t first = d->size - d->last_pos; /* bytes before the end of the buffer */
    if (first > n) {
        first = n;
    }
    memcpy(out, d->buf + d->last_pos, first);
    memcpy(out + first, d->buf, n - first);
    d->last_pos = (uint16_t)((d->last_pos + n) % d->size);
    /* A lap (more than size bytes between calls) is invisible here. Real systems
     * size the buffer for the worst gap between reads, process on the DMA
     * half-transfer and transfer-complete interrupts (so the gap can never
     * exceed half a buffer), and count UART overrun errors. */
    return n;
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
