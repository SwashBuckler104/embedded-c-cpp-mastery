/*
 * An interface in C: a struct of function pointers (the "ops", shared and
 * const, so it can live in flash) plus a context pointer for the instance.
 *
 *   sink_t { ops ──► const sink_ops_t { write, flush }    one table per implementation
 *            self ─► struct uart_sink / struct buf_sink }  one object per instance
 *
 * The telemetry module receives a sink_t (dependency injection): it neither
 * knows nor cares whether bytes go to a UART, a USB endpoint or a test buffer.
 * The test injects a buffer sink and checks the exact bytes.
 */
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "emb_test.h"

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

TEST(telemetry_through_an_injected_sink) {
    struct buf_sink b = {.len = 0};
    const sink_t sink = {&kBufOps, &b};
    CHECK_EQ(telemetry_send(sink, 7, -2), 0);
    const uint8_t want[] = {0xA5, 0x07, 0xFF, 0xFE};
    REQUIRE_EQ(b.len, sizeof want);
    CHECK_MEM(b.data, want, sizeof want);
}

TEST(error_paths_without_hardware) {
    const sink_t sink = {&kBrokenOps, NULL};
    CHECK_EQ(telemetry_send(sink, 1, 1), -1);
    CHECK_EQ(s_flushes, 1u); /* the optional op was called because it was provided */
}
