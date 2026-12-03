/*
 * callbacks_with_context.c - a callback gets its state through a void * context
 *
 * Whoever registers a callback also hands over a void *ctx. The driver
 * stores it and passes it back, untouched, on every call. That is how
 * drivers, timer services and event buses stay generic without globals.
 *
 *   uart_driver_t { on_rx = stats_on_rx, ctx = &stats }
 *        on data:  on_rx(ctx, data, len)  -->  stats_on_rx(&stats, data, len)
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g callbacks_with_context.c -o callbacks_with_context && ./callbacks_with_context
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

typedef void (*rx_callback_t)(void *ctx, const uint8_t *data, size_t len);

typedef struct {
    rx_callback_t on_rx; /* who to call */
    void *ctx;           /* what to give them */
} uart_driver_t;

static void uart_register(uart_driver_t *u, rx_callback_t cb, void *ctx) {
    u->on_rx = cb;
    u->ctx = ctx;
}

/* What the driver's ISR/deferred handler would do with a received burst. */
static void uart_deliver(const uart_driver_t *u, const uint8_t *data, size_t len) {
    if (u->on_rx != NULL) {
        u->on_rx(u->ctx, data, len);
    }
}

/* One consumer: counts bytes and frames. Its state is its own struct. */
typedef struct {
    size_t bytes;
    size_t frames;
} rx_stats_t;

static void stats_on_rx(void *ctx, const uint8_t *data, size_t len) {
    rx_stats_t *s = ctx; /* void * converts implicitly in C */
    s->bytes += len;
    for (size_t i = 0; i < len; i++) {
        s->frames += data[i] == '\n';
    }
}

int main(void) {
    printf("--- 1. The context pointer carries the state ---\n");
    uart_driver_t uart = {0};
    rx_stats_t stats = {0};
    uart_register(&uart, stats_on_rx, &stats);
    const uint8_t burst1[] = "OK\nREADY\n";
    const uint8_t burst2[] = "+CSQ: 18\n";
    uart_deliver(&uart, burst1, sizeof burst1 - 1);
    uart_deliver(&uart, burst2, sizeof burst2 - 1);
    printf("after two bursts: %zu bytes, %zu lines\n", stats.bytes, stats.frames);

    printf("\n--- 2. Two drivers share the code, not the state ---\n");
    uart_driver_t gps = {0}, modem = {0};
    rx_stats_t gps_stats = {0}, modem_stats = {0};
    uart_register(&gps, stats_on_rx, &gps_stats);
    uart_register(&modem, stats_on_rx, &modem_stats);
    uart_deliver(&gps, (const uint8_t *)"$GPGGA\n", 7);
    printf("gps: %zu lines, modem: %zu lines   (only the GPS received data)\n",
           gps_stats.frames, modem_stats.frames);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. The context pointer carries the state ---
 *   after two bursts: 18 bytes, 3 lines
 *
 *   --- 2. Two drivers share the code, not the state ---
 *   gps: 1 lines, modem: 0 lines   (only the GPS received data)
 */
