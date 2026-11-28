#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "emb_test.h"

/* --- the subject: a sensor pipeline that aborts on one sensor ----------
 * It only runs when the environment variable EMB_RUN_SUBJECT is set, so the
 * normal test run doesn't crash. Under GDB:
 *     (gdb) set environment EMB_RUN_SUBJECT=1
 *     (gdb) run
 */
typedef struct {
    uint16_t id;
    int32_t raw[3];
    int32_t gain; /* output = median * gain, must fit in 24 bits */
} sensor_t;

static sensor_t g_sensors[12];

__attribute__((noinline, noreturn)) static void fatal(const char *what) {
    fprintf(stderr, "fatal: %s\n", what);
    abort();
}

__attribute__((noinline)) static int32_t median3(int32_t a, int32_t b, int32_t c) {
    if (a > b) {
        int32_t t = a;
        a = b;
        b = t;
    }
    if (b > c) {
        b = c;
    }
    return a > b ? a : b;
}

__attribute__((noinline)) static int32_t scale_reading(int32_t value, int32_t gain) {
    int64_t out = (int64_t)value * gain;
    if (out > 0x7FFFFF || out < -0x800000) {
        fatal("scaled reading does not fit in 24 bits");
    }
    return (int32_t)out;
}

__attribute__((noinline)) static int32_t apply_filters(const sensor_t *s) {
    int32_t m = median3(s->raw[0], s->raw[1], s->raw[2]);
    return scale_reading(m, s->gain);
}

__attribute__((noinline)) static int64_t process_all(void) {
    int64_t total = 0;
    for (int i = 0; i < 12; i++) {
        total += apply_filters(&g_sensors[i]);
    }
    return total;
}

static void setup(void) {
    uint32_t s = 99;
    for (int i = 0; i < 12; i++) {
        s = s * 1664525u + 1013904223u;
        g_sensors[i].id = (uint16_t)(0x100u + (s >> 20) % 0x700u);
        for (int k = 0; k < 3; k++) {
            s = s * 1664525u + 1013904223u;
            g_sensors[i].raw[k] = (int32_t)((s >> 12) % 20001u) - 10000;
        }
        g_sensors[i].gain = (i == 8) ? 4000 : 3 + i;
    }
}

/* --- the exercise ------------------------------------------------------- */
/* FNV-1a hashes of the normalised expected answer lines (tools/hash_answers.py). */
static const uint32_t kAnswerHashes[] = {
    0x33076FA0u,
    0xD741EDCBu,
    0x2518DA0Au,
    0x1419AC30u,
};

TEST(find_the_crashing_sensor) {
    setup();
    if (getenv("EMB_RUN_SUBJECT") != NULL) {
        printf("total %lld\n", (long long)process_all());
    }
    CHECK_ANSWER_HASHES(kAnswerHashes);
}
