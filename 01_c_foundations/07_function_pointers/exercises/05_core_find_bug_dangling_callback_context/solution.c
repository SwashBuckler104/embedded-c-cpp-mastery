/*
 * Solution 05 - Find the bug: the callback whose context died
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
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

/* ===================== SOLUTION ===================== */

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
    /* Bug was: the scaling lived in a local variable of this function, and its
     * address was registered as the callback context. The driver kept using
     * it after this frame was gone. Store it in the long-lived sensor object. */
    s->scaling = (scaling_t){.offset = 12, .scale_num = 1000, .scale_den = 4096,
                             .out = &s->last_reading};
    spi_register_done_callback(spi, on_sample, &s->scaling);
}

/* ============ CHECKS (same as exercise.c) ============ */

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
