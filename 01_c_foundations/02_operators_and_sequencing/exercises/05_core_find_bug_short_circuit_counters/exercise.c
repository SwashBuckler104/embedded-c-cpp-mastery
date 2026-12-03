/*
 * Exercise 05 - core (15 min) - Find the bug: the error counters that don't count
 *
 * A CAN receive handler validates each frame with three independent checks and keeps a counter
 * per failure type for the diagnostics service:
 *
 *     typedef struct { uint32_t frames, bad_id, bad_dlc, bad_crc; } rx_stats_t;
 *     typedef struct { uint16_t id; uint8_t dlc; uint8_t data[8]; uint8_t crc; } can_frame_t;
 *
 *     // Count the frame, run all three checks (each check bumps its own counter on
 *     // failure), and return true only if all three passed.
 *     bool rx_validate(const can_frame_t *f, rx_stats_t *s);
 *
 * Field reports show bad_crc stuck at 0 on a link that is known to have CRC errors, and the
 * counters don't add up. The checks themselves are correct. Find the bug in exercise.c and fix
 * it.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    uint32_t frames, bad_id, bad_dlc, bad_crc;
} rx_stats_t;
typedef struct {
    uint16_t id;
    uint8_t dlc;
    uint8_t data[8];
    uint8_t crc;
} can_frame_t;
uint8_t frame_crc(const can_frame_t *f); /* XOR of id bytes, dlc and data[0..dlc) */

/* ===================== YOUR CODE ===================== */

uint8_t frame_crc(const can_frame_t *f) {
    uint8_t c = (uint8_t)(f->id ^ (f->id >> 8) ^ f->dlc);
    for (uint8_t i = 0; i < f->dlc && i < 8u; i++) {
        c ^= f->data[i];
    }
    return c;
}

static bool check_id(const can_frame_t *f, rx_stats_t *s) {
    bool ok = f->id <= 0x7FFu; /* 11-bit standard identifier */
    s->bad_id += ok ? 0u : 1u;
    return ok;
}

static bool check_dlc(const can_frame_t *f, rx_stats_t *s) {
    bool ok = f->dlc <= 8u;
    s->bad_dlc += ok ? 0u : 1u;
    return ok;
}

static bool check_crc(const can_frame_t *f, rx_stats_t *s) {
    bool ok = frame_crc(f) == f->crc;
    s->bad_crc += ok ? 0u : 1u;
    return ok;
}

bool rx_validate(const can_frame_t *f, rx_stats_t *s) {
    s->frames++;
    return check_id(f, s) && check_dlc(f, s) && check_crc(f, s);
}

/* ============ CHECKS (no need to edit below) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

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

static can_frame_t make(uint16_t id, uint8_t dlc) {
    can_frame_t f;
    memset(&f, 0, sizeof f);
    f.id = id;
    f.dlc = dlc;
    for (uint8_t i = 0; i < 8; i++) {
        f.data[i] = (uint8_t)(i * 17u + 3u);
    }
    f.crc = frame_crc(&f);
    return f;
}

static void test_good_frame_passes(void) {
    rx_stats_t s = {0};
    can_frame_t f = make(0x123, 8);
    check(rx_validate(&f, &s), __LINE__);
    check_eq((uintmax_t)s.frames, 1, __LINE__);
    check_eq((uintmax_t)(s.bad_id + s.bad_dlc + s.bad_crc), 0, __LINE__);
}

static void test_each_single_failure_counted(void) {
    rx_stats_t s = {0};
    can_frame_t f = make(0x123, 4);
    f.crc ^= 0xFF;
    check(!rx_validate(&f, &s), __LINE__);
    check_eq((uintmax_t)s.bad_crc, 1, __LINE__);
}

static void test_all_failures_of_one_frame_counted(void) {
    rx_stats_t s = {0};
    can_frame_t f = make(0x123, 4);
    f.id = 0x900;   /* bad id */
    f.dlc = 12;     /* bad dlc */
    f.crc = (uint8_t)(frame_crc(&f) ^ 0x5A); /* bad crc */
    check(!rx_validate(&f, &s), __LINE__);
    check_eq((uintmax_t)s.frames, 1, __LINE__);
    check_eq((uintmax_t)s.bad_id, 1, __LINE__);
    check_eq((uintmax_t)s.bad_dlc, 1, __LINE__);
    check_eq((uintmax_t)s.bad_crc, 1, __LINE__);
}

static void test_bad_id_with_bad_crc(void) {
    rx_stats_t s = {0};
    can_frame_t f = make(0x7FF, 2);
    f.id = 0xFFFF;
    check(!rx_validate(&f, &s), __LINE__); /* crc was computed for the old id */
    check_eq((uintmax_t)s.bad_id, 1, __LINE__);
    check_eq((uintmax_t)s.bad_dlc, 0, __LINE__);
    check_eq((uintmax_t)s.bad_crc, 1, __LINE__);
}

int main(void) {
    run("good frame passes", test_good_frame_passes);
    run("each single failure counted", test_each_single_failure_counted);
    run("all failures of one frame counted", test_all_failures_of_one_frame_counted);
    run("bad id with bad crc", test_bad_id_with_bad_crc);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. When does the right operand of && run?
 *
 * 2. check_id(f, s) && check_dlc(f, s) && check_crc(f, s) stops at the first failure, so later
 *    checks (and their counters) never run for that frame.
 *
 * 3. Call each check in its own statement and combine the results afterwards, or combine them with
 *    &, which evaluates both operands (the operands are bool, so the result is still 0 or 1).
 *    Separate statements are clearer.
 */
