/*
 * driver_interface.c - an interface in C: a table of function pointers plus a context pointer
 *
 * The "ops" table is shared and const, so it can live in flash; the context
 * pointer says which instance to work on.
 *
 *   sink_t { ops ──► const sink_ops_t { write, flush }    one table per implementation
 *            self ─► struct uart_sink / struct buf_sink }  one object per instance
 *
 * The telemetry module receives a sink_t (dependency injection): it neither
 * knows nor cares whether bytes go to a UART, a USB endpoint or a test buffer.
 * This program injects a buffer sink and prints the exact bytes.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g driver_interface.c -o driver_interface && ./driver_interface
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    int (*write)(void *self, const uint8_t *p, size_t n); /* bytes written, or < 0 on error */
    void (*flush)(void *self);                            /* optional: may be NULL */
} sink_ops_t;

typedef struct {
    const sink_ops_t *ops;
    void *self;
} sink_t;

/* ---- the module under test: knows only sink_t ---- */
static int telemetry_send(sink_t sink, uint8_t id, int16_t value) {
    const uint8_t frame[4] = {0xA5, id, (uint8_t)((uint16_t)value >> 8), (uint8_t)value};
    const int n = sink.ops->write(sink.self, frame, sizeof frame);
    if (sink.ops->flush != NULL) {
        sink.ops->flush(sink.self);
    }
    return n == (int)sizeof frame ? 0 : -1;
}

/* ---- implementation 1: a buffer, for tests ---- */
struct buf_sink {
    uint8_t data[32];
    size_t len;
};
static int buf_write(void *self, const uint8_t *p, size_t n) {
    struct buf_sink *b = self;
    if (n > sizeof b->data - b->len) {
        return -1;
    }
    memcpy(b->data + b->len, p, n);
    b->len += n;
    return (int)n;
}
static const sink_ops_t kBufOps = {.write = buf_write, .flush = NULL};

/* ---- implementation 2: a sink that always fails, for error paths ---- */
static int broken_write(void *self, const uint8_t *p, size_t n) {
    (void)self;
    (void)p;
    (void)n;
    return -1;
}
static unsigned s_flushes;
static void counting_flush(void *self) {
    (void)self;
    s_flushes++;
}
static const sink_ops_t kBrokenOps = {.write = broken_write, .flush = counting_flush};

int main(void) {
    printf("--- 1. Telemetry through an injected sink ---\n");
    struct buf_sink b = {.len = 0};
    const sink_t sink = {&kBufOps, &b};
    int rc = telemetry_send(sink, 7, -2);
    printf("telemetry_send(sink, 7, -2) = %d; the sink captured:", rc);
    for (size_t i = 0; i < b.len; i++) {
        printf(" %02X", b.data[i]);
    }
    printf("   (sync A5, id 7, value -2 big-endian)\n");

    printf("\n--- 2. Error paths, without any hardware ---\n");
    const sink_t broken = {&kBrokenOps, NULL};
    rc = telemetry_send(broken, 1, 1); /* call first: printf's argument order is unspecified */
    printf("telemetry_send on a failing sink = %d; flush was called %u time(s)\n", rc, s_flushes);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Telemetry through an injected sink ---
 *   telemetry_send(sink, 7, -2) = 0; the sink captured: A5 07 FF FE   (sync A5, id 7, value -2 big-endian)
 *
 *   --- 2. Error paths, without any hardware ---
 *   telemetry_send on a failing sink = -1; flush was called 1 time(s)
 */
