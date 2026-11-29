#include <stdint.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

typedef struct {
    char buf[32];
    size_t len;
} sink_t;

static void collect(void *ctx, uint8_t byte) {
    sink_t *s = ctx;
    if (s->len + 1u < sizeof s->buf) {
        s->buf[s->len++] = (char)byte;
        s->buf[s->len] = '\0';
    }
}

static void feed(uart_t *u, const char *text) {
    for (; *text != '\0'; text++) {
        uart_rx_irq(u, (uint8_t)*text);
    }
}

TEST(one_uart) {
    uart_t u;
    static sink_t s; /* static: the buggy stub keeps the pointer after the test */
    s.len = 0;
    uart_init(&u, 0x40011000u);
    uart_set_rx_callback(&u, collect, &s);
    feed(&u, "$GP");
    CHECK_STR(s.buf, "$GP");
    CHECK_EQ(uart_rx_count(&u), 3u);
}

TEST(two_uarts_keep_their_own_callbacks) {
    uart_t gnss_uart, radio_uart;
    static sink_t gnss, radio;
    gnss.len = radio.len = 0;
    uart_init(&gnss_uart, 0x40011000u);
    uart_init(&radio_uart, 0x40004400u);
    uart_set_rx_callback(&gnss_uart, collect, &gnss);
    uart_set_rx_callback(&radio_uart, collect, &radio);
    feed(&gnss_uart, "$GPGGA");
    feed(&radio_uart, "ACK");
    feed(&gnss_uart, ",1");
    CHECK_STR(gnss.buf, "$GPGGA,1");
    CHECK_STR(radio.buf, "ACK");
    CHECK_EQ(uart_rx_count(&gnss_uart), 8u);
    CHECK_EQ(uart_rx_count(&radio_uart), 3u);
}

TEST(no_callback_still_counts) {
    uart_t u;
    uart_init(&u, 0x40004800u);
    feed(&u, "xy");
    CHECK_EQ(uart_rx_count(&u), 2u);
}
