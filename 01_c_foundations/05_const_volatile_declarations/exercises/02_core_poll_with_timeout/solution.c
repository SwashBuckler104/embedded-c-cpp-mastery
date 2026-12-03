/*
 * Solution 02 - Poll a status register with a timeout
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

bool wait_bits_set(const volatile uint32_t *status, uint32_t mask, uint32_t max_polls,
                   void (*wait_tick)(void)) {
    for (uint32_t i = 0; i < max_polls; i++) {
        const uint32_t value = *status; /* exactly one volatile read per poll */
        if ((value & mask) == mask) {
            return true;
        }
        if (i + 1u < max_polls) {
            wait_tick();
        }
    }
    return false;
}

/* ============ CHECKS (same as exercise.c) ============ */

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

/* Fake peripheral: after `s_ticks_until` ticks, the hardware sets s_bits. */
static volatile uint32_t s_status;
static uint32_t s_ticks;
static uint32_t s_ticks_until;
static uint32_t s_bits;

static void fake_tick(void) {
    s_ticks++;
    if (s_ticks == s_ticks_until) {
        s_status |= s_bits;
    }
}

static void arm(uint32_t initial, uint32_t ticks_until, uint32_t bits) {
    s_status = initial;
    s_ticks = 0;
    s_ticks_until = ticks_until;
    s_bits = bits;
}

static void test_already_set_needs_no_tick(void) {
    arm(0x80, 99, 0);
    check(wait_bits_set(&s_status, 0x80, 10, fake_tick), __LINE__);
    check_eq((uintmax_t)s_ticks, 0, __LINE__);
}

static void test_becomes_set_after_ticks(void) {
    arm(0, 4, 0x81);
    check(wait_bits_set(&s_status, 0x81, 10, fake_tick), __LINE__);
    check_eq((uintmax_t)s_ticks, 4, __LINE__); /* read 5 succeeded after 4 ticks */
}

static void test_all_bits_required(void) {
    arm(0x01, 2, 0x00); /* only bit 0 ever set */
    check(!wait_bits_set(&s_status, 0x03, 5, fake_tick), __LINE__);
    check_eq((uintmax_t)s_ticks, 4, __LINE__); /* 5 reads, 4 ticks, none after the last read */
}

static void test_timeout_exact_boundary(void) {
    arm(0, 3, 0x10); /* set after 3 ticks -> visible on read 4 */
    check(!wait_bits_set(&s_status, 0x10, 3, fake_tick), __LINE__);
    arm(0, 3, 0x10);
    check(wait_bits_set(&s_status, 0x10, 4, fake_tick), __LINE__);
}

static void test_zero_polls_and_zero_mask(void) {
    arm(0xFF, 1, 0);
    check(!wait_bits_set(&s_status, 0x01, 0, fake_tick), __LINE__);
    check_eq((uintmax_t)s_ticks, 0, __LINE__);
    arm(0, 1, 0);
    check(wait_bits_set(&s_status, 0, 1, fake_tick), __LINE__);
}

int main(void) {
    run("already set needs no tick", test_already_set_needs_no_tick);
    run("becomes set after ticks", test_becomes_set_after_ticks);
    run("all bits required", test_all_bits_required);
    run("timeout exact boundary", test_timeout_exact_boundary);
    run("zero polls and zero mask", test_zero_polls_and_zero_mask);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
