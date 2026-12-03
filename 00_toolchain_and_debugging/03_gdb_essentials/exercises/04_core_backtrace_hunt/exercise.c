/*
 * Exercise 04 - core (15 min) - Backtrace hunt: which sensor crashes the pipeline?
 *
 * The sensor pipeline below aborts with fatal: scaled reading does not fit in 24 bits. The
 * message doesn't say which of the 12 sensors caused it. The crash only happens when you
 * start the program as ./exercise crash, so a normal run just checks your answers.
 *
 * Find:
 *
 * 1. the function that called fatal
 * 2. the sensor's index in g_sensors
 * 3. the sensor's id (decimal)
 * 4. the median value that overflowed
 *
 *     gdb ./exercise
 *     (gdb) run crash
 *     ...
 *
 * You can also capture a core dump (ulimit -c unlimited, run it, then gdb <program> core) and
 * do the same analysis after the fact, which is how field crashes on embedded Linux are
 * diagnosed.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -O0 exercise.c -o exercise && ./exercise
 *
 *   Run it under gdb (gdb ./exercise, then run crash) to find the answers, fill in
 *   the answers[] array below, then build and run again. Each answer prints PASS or FAIL.
 *   solution.c has the answers.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ============ PROGRAM (read it, run it, debug it: don't change it) ============ */

/* --- the subject: a sensor pipeline that aborts on one sensor ----------
 * It only runs when the program is started with the argument "crash", so a
 * normal run doesn't crash. Under GDB:
 *     (gdb) run crash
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

/* ===================== YOUR ANSWERS ===================== */

static const char *const answers[] = {
    "?", /* function */
    "?", /* index */
    "?", /* id */
    "?", /* median */
};

/* ============ CHECKS (no need to edit below) ============ */

static const uint32_t answer_hashes[] = {
    0x9FBE784Eu,
    0x3D0CB547u,
    0xDEFB837Bu,
    0x31687640u,
};

static int failures = 0;

/* Answers are compared by hash (FNV-1a of the lower-cased, trimmed text),
 * so this file does not give them away. */
static uint32_t answer_hash(const char *s) {
    uint32_t h = 2166136261u;
    int pending_space = 0;
    while (*s == ' ' || *s == '\t') {
        s++;
    }
    for (; *s != '\0'; s++) {
        if (*s == ' ' || *s == '\t') {
            pending_space = 1;
            continue;
        }
        if (pending_space) {
            h = (h ^ (uint32_t)' ') * 16777619u;
            pending_space = 0;
        }
        h = (h ^ (uint32_t)(unsigned char)tolower((unsigned char)*s)) * 16777619u;
    }
    return h;
}

static void check_answers(void) {
    const size_t n = sizeof answers / sizeof answers[0];
    for (size_t i = 0; i < n; i++) {
        const int ok = answer_hash(answers[i]) == answer_hashes[i];
        printf("%s  answer %zu: \"%s\"\n", ok ? "PASS" : "FAIL", i + 1, answers[i]);
        if (!ok) {
            failures++;
        }
    }
}

static void test_find_the_crashing_sensor(int crash) {
    setup();
    if (crash) {
        printf("total %lld\n", (long long)process_all());
    }
    check_answers();
}

int main(int argc, char **argv) {
    test_find_the_crashing_sensor(argc > 1 && strcmp(argv[1], "crash") == 0);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. When abort() raises SIGABRT, GDB stops. bt shows a few libc frames on top. Look for the first
 *    frame from this file.
 *
 * 2. frame N selects a frame. info args and info locals show what that function had. In
 *    apply_filters, p *s prints the whole sensor.
 *
 * 3. For the index, go to process_all's frame and p i, or compute it from the pointer: p s -
 *    g_sensors.
 */
