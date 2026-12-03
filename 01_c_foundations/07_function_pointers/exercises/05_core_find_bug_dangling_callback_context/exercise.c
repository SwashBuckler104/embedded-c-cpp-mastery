/*
 * Exercise 05 - core (15-20 min) - Find the bug: the callback whose context died
 *
 * A sensor module registers a "data ready" callback with the SPI driver at start-up. The driver
 * stores the callback and its void *ctx, and calls it later, every time a transfer completes:
 *
 *     void spi_register_done_callback(spi_driver_t *spi, spi_done_fn fn, void *ctx);
 *     void spi_transfer_complete(spi_driver_t *spi, const uint8_t *rx, size_t len); // "ISR"
 *
 *     void sensor_start(spi_driver_t *spi, sensor_t *s);   // registers the callback
 *
 * The first transfer after start-up works on the bench. In the full system, the converted
 * readings are garbage, and they change when unrelated code is added. Under ASan the checks fails
 * with stack-use-after-return. Find the bug in exercise.c and fix it.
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

typedef void (*spi_done_fn)(void *ctx, const uint8_t *rx, size_t len);
typedef struct {
    spi_done_fn done;
    void *ctx;
} spi_driver_t;

typedef struct {
    int32_t offset;        /* raw counts */
    int32_t scale_num;     /* value = (raw - offset) * num / den */
    int32_t scale_den;
    int32_t *out;          /* where converted readings go */
} scaling_t;

typedef struct {
    scaling_t scaling;     /* long-lived storage for the callback context */
    int32_t last_reading;  /* milli-g */
} sensor_t;

/* ===================== YOUR CODE ===================== */

void spi_register_done_callback(spi_driver_t *spi, spi_done_fn fn, void *ctx) {
    spi->done = fn;
    spi->ctx = ctx;
}

void spi_transfer_complete(spi_driver_t *spi, const uint8_t *rx, size_t len) {
    if (spi->done != NULL) {
        spi->done(spi->ctx, rx, len);
    }
}

static void on_sample(void *ctx, const uint8_t *rx, size_t len) {
    const scaling_t *sc = ctx;
    if (len < 2) {
        return;
    }
    int32_t raw = (int16_t)((uint16_t)(rx[0] << 8 | rx[1]));
    *sc->out = (raw - sc->offset) * sc->scale_num / sc->scale_den;
}

void sensor_start(spi_driver_t *spi, sensor_t *s) {
    scaling_t sc = {.offset = 12, .scale_num = 1000, .scale_den = 4096, .out = &s->last_reading};
    spi_register_done_callback(spi, on_sample, &sc);
}

/* ============ CHECKS (no need to edit below) ============ */

static int failures = 0;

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

/* Use a fair amount of stack, as the rest of the system would between
 * start-up and the first transfer. */
__attribute__((noinline)) static int32_t busy_elsewhere(int32_t seed) {
    volatile int32_t scratch[64];
    for (int i = 0; i < 64; i++) {
        scratch[i] = seed * i;
    }
    return scratch[63];
}

static void test_converts_samples_after_start(void) {
    spi_driver_t spi = {0};
    sensor_t s;
    memset(&s, 0, sizeof s);
    sensor_start(&spi, &s);
    check_eq((uintmax_t)busy_elsewhere(77), (uintmax_t)(77 * 63), __LINE__);

    const uint8_t one_g[2] = {0x10, 0x0C}; /* 4108 counts: (4108 - 12) * 1000 / 4096 = 1000 */
    spi_transfer_complete(&spi, one_g, 2);
    check_eq((uintmax_t)s.last_reading, 1000, __LINE__);

    const uint8_t minus_half_g[2] = {0xF8, 0x0C}; /* -2036: (-2048) * 1000 / 4096 = -500 */
    spi_transfer_complete(&spi, minus_half_g, 2);
    check_eq((uintmax_t)s.last_reading, (uintmax_t)(-500), __LINE__);
}

int main(void) {
    run("converts samples after start", test_converts_samples_after_start);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. What is the lifetime of the object whose address is passed as ctx?
 *
 * 2. sensor_start builds a scaling_t in a local variable and registers its address. When
 *    sensor_start returns, that stack frame is gone, but the driver still holds the pointer.
 *
 * 3. The context must live at least as long as the registration. Store the scaling inside the
 *    long-lived sensor_t (which the caller owns), and register the address of that. Rule: never
 *    register the address of a local as a callback context.
 */
