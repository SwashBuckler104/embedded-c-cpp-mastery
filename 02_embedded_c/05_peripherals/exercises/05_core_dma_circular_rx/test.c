#include <string.h>

#include "api.h"
#include "emb_test.h"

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

TEST(simple_reads) {
    reset();
    dma_rx_t d;
    dma_rx_init(&d, g_buf, SIZE);
    uint8_t out[64];
    CHECK_EQ(dma_rx_read(&d, g_ndtr, out, sizeof out), 0);
    dma_receive(5);
    CHECK_EQ(dma_rx_read(&d, g_ndtr, out, sizeof out), 5);
    CHECK(sequential(out, 5, 0));
    dma_receive(3);
    CHECK_EQ(dma_rx_read(&d, g_ndtr, out, sizeof out), 3);
    CHECK(sequential(out, 3, 5));
}

TEST(read_across_the_wrap) {
    reset();
    dma_rx_t d;
    dma_rx_init(&d, g_buf, SIZE);
    uint8_t out[64];
    dma_receive(12);
    CHECK_EQ(dma_rx_read(&d, g_ndtr, out, sizeof out), 12);
    dma_receive(10); /* positions 12..15 then 0..5 */
    CHECK_EQ(dma_rx_read(&d, g_ndtr, out, sizeof out), 10);
    CHECK(sequential(out, 10, 12));
}

TEST(exactly_at_the_end) {
    reset();
    dma_rx_t d;
    dma_rx_init(&d, g_buf, SIZE);
    uint8_t out[64];
    dma_receive(SIZE - 4);
    dma_rx_read(&d, g_ndtr, out, sizeof out);
    dma_receive(4); /* NDTR reloads to SIZE: position 0 */
    CHECK_EQ(g_ndtr, SIZE);
    CHECK_EQ(dma_rx_read(&d, g_ndtr, out, sizeof out), 4);
    CHECK(sequential(out, 4, SIZE - 4));
}

TEST(capped_reads_resume_where_they_stopped) {
    reset();
    dma_rx_t d;
    dma_rx_init(&d, g_buf, SIZE);
    uint8_t out[64];
    dma_receive(10);
    CHECK_EQ(dma_rx_read(&d, g_ndtr, out, 4), 4);
    CHECK(sequential(out, 4, 0));
    dma_receive(8); /* wraps: 14 bytes pending */
    CHECK_EQ(dma_rx_read(&d, g_ndtr, out, 6), 6);
    CHECK(sequential(out, 6, 4));
    CHECK_EQ(dma_rx_read(&d, g_ndtr, out, sizeof out), 8);
    CHECK(sequential(out, 8, 10));
}

TEST(long_stream) {
    reset();
    dma_rx_t d;
    dma_rx_init(&d, g_buf, SIZE);
    uint8_t out[64];
    uint8_t expect = 0;
    for (int round = 0; round < 200; round++) {
        dma_receive((unsigned)(round % 13 + 1)); /* never more than SIZE between reads */
        size_t n = dma_rx_read(&d, g_ndtr, out, sizeof out);
        CHECK(sequential(out, n, expect));
        expect = (uint8_t)(expect + n);
    }
    CHECK_EQ(expect, g_next);
}
