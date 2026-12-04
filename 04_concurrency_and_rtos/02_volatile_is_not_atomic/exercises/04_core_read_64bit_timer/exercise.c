/*
 * Exercise 04 - core (15-20 min) - Read a 64-bit timer through two 32-bit registers
 *
 * Many MCUs expose a free-running 64-bit counter (a microsecond timestamp, or the DWT cycle
 * counter extended in software) as two 32-bit registers, HI and LO. The counter keeps running
 * while you read it. If LO wraps from 0xFFFFFFFF to 0 between your two reads, a naive HI << 32
 * | LO is off by about 2^32. That's a 71-minute jump in a microsecond timestamp, which corrupts
 * every timeout computed from it.
 *
 *     typedef uint32_t (*reg_read_fn)(void);
 *     // Return a value the 64-bit counter actually held at some instant during the call.
 *     uint64_t timer_read64(reg_read_fn read_hi, reg_read_fn read_lo);
 *
 * The checks' fake hardware advances the counter by one between every register read, and starts
 * just below a wrap, so every naive read order fails.
 *
 * RULES
 *   - No critical section (it's often not allowed, or too expensive, in a hot timing path).
 *   - Bounded retries in practice: the loop repeats only when HI changed, which happens once per
 *     2^32 ticks.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdint.h>
#include <stdio.h>

typedef uint32_t (*reg_read_fn)(void);

/* ===================== YOUR CODE ===================== */

uint64_t timer_read64(reg_read_fn read_hi, reg_read_fn read_lo) {
    const uint32_t hi = read_hi(); /* TODO: LO may wrap between these reads */
    const uint32_t lo = read_lo();
    return ((uint64_t)hi << 32) | lo;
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

/*
 * HINTS (read one at a time)
 *
 * 1. Read HI, then LO, then HI again. If both HI reads agree, no carry happened between them, so
 *    LO belongs to that HI.
 *
 * 2. If they differ, loop and try again.
 *
 * 3. Alternative without a loop: if the second HI differs, re-read LO and use the second HI.
 *    That's valid because after the carry, LO is small and won't wrap again soon.
 *
 * FOLLOW-UP QUESTIONS
 *   - What changes if an ISR, rather than hardware, increments a software uint64_t counter? (Same
 *     tearing hazard on a 32-bit core. Use this retry, a critical section, or a sequence lock.)
 *   - Why is reading a single 32-bit volatile register safe without any of this?
 */
