#include <string.h>

#include "api.h"
#include "emb_test.h"

/* --- simulated RX FIFO ---------------------------------------------------- */
static uint8_t g_fifo[64];
static size_t g_head, g_tail;

static void fifo_load(const char *s) {
    g_head = g_tail = 0;
    size_t n = strlen(s);
    memcpy(g_fifo, s, n);
    g_tail = n;
}
size_t fifo_level(void) { return g_tail - g_head; }
uint8_t fifo_pop(void) { return g_head < g_tail ? g_fifo[g_head++] : 0; }

TEST(reads_whole_message_when_it_fits) {
    fifo_load("HELLO");
    uint8_t buf[16] = {0};
    CHECK_EQ(uart_read(buf, sizeof buf), 5);
    CHECK_MEM(buf, "HELLO", 5);
    CHECK_EQ(fifo_level(), 0);
}

TEST(stops_at_the_limit_and_leaves_the_rest) {
    fifo_load("ABCDEFGH");
    uint8_t buf[4] = {0};
    CHECK_EQ(uart_read(buf, sizeof buf), 4);
    CHECK_MEM(buf, "ABCD", 4);
    CHECK_EQ(fifo_level(), 4); /* exactly 4 bytes consumed */
    CHECK_EQ(uart_read(buf, sizeof buf), 4);
    CHECK_MEM(buf, "EFGH", 4);
}

TEST(clips_high_bytes) {
    fifo_load("A\xF0" "B");
    uint8_t buf[3];
    CHECK_EQ(uart_read(buf, 3), 3);
    CHECK_EQ(buf[0], 'A');
    CHECK_EQ(buf[1], 0x7F);
    CHECK_EQ(buf[2], 'B');
}
