/*
 * Solution 04 - Read a 64-bit timer through two 32-bit registers
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread solution.c -o solution && ./solution
 */

#include <stdint.h>
#include <stdio.h>

typedef uint32_t (*reg_read_fn)(void);

/* ===================== SOLUTION ===================== */

uint64_t timer_read64(reg_read_fn read_hi, reg_read_fn read_lo) {
    uint32_t hi;
    uint32_t lo;
    uint32_t hi2;
    do {
        hi = read_hi();
        lo = read_lo();
        hi2 = read_hi();
    } while (hi != hi2); /* a carry happened in between: lo may belong to either hi */
    return ((uint64_t)hi << 32) | lo;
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

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

/* Fake hardware: the counter advances by `s_step` before every register read. */
static uint64_t s_counter;
static uint64_t s_step;

static uint32_t read_hi(void) {
    s_counter += s_step;
    return (uint32_t)(s_counter >> 32);
}
static uint32_t read_lo(void) {
    s_counter += s_step;
    return (uint32_t)(s_counter & 0xFFFFFFFFu);
}

static void check_window(uint64_t start, uint64_t step) {
    s_counter = start;
    s_step = step;
    const uint64_t before = s_counter;
    const uint64_t got = timer_read64(read_hi, read_lo);
    const uint64_t after = s_counter;
    /* a value the counter really held during the call */
    check(got >= before && got <= after, __LINE__);
}

static void test_reads_across_the_low_word_wrap(void) {
    for (uint64_t off = 0; off < 8; off++) {
        check_window(0x00000001FFFFFFFDull + off, 1);
        check_window(0x00000001FFFFFFF0ull + off, 5);
    }
}

static void test_steady_values_far_from_wrap(void) {
    check_window(0x0000000012345678ull, 1);
    check_window(0xFFFFFFFF00000000ull, 1);
}

int main(void) {
    run("reads across the low word wrap", test_reads_across_the_low_word_wrap);
    run("steady values far from wrap", test_steady_values_far_from_wrap);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
