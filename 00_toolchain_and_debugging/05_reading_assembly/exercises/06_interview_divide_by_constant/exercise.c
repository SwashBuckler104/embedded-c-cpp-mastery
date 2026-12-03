/*
 * Exercise 06 - interview (25-35 min) - Divide by a constant without dividing
 *
 * "Why does x / 10 compile to imul with 0xCCCCCCCD and a shift?" Integer division is slow
 * (20-40 cycles on many cores, and Cortex-M0 has no divider at all), so compilers replace
 * division by a constant with a multiply by a scaled reciprocal. Do it by hand, with no / or %
 * operators in your file:
 *
 *     uint32_t div10_u32(uint32_t x);    // exact x / 10 for every 32-bit x
 *     uint32_t mod10_u32(uint32_t x);    // exact x % 10
 *     uint16_t div1000_u16(uint16_t x);  // exact x / 1000 for every 16-bit x,
 *                                        // using only 32-bit arithmetic
 *
 * Then compare with what GCC does:
 *
 *     echo 'unsigned d(unsigned x){return x/10;}' | gcc -O2 -S -x c - -o - | grep -A4 'd:'
 *     #   movl %edi, %eax
 *     #   movl $3435973837, %edx     <- 0xCCCCCCCD
 *     #   imulq %rdx, %rax
 *     #   shrq $35, %rax
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdint.h>
#include <stdio.h>

/* ===================== YOUR CODE ===================== */

/* TODO: no '/' or '%' operators allowed in this file. */
uint32_t div10_u32(uint32_t x) {
    (void)x;
    return 0;
}

uint32_t mod10_u32(uint32_t x) {
    (void)x;
    return 0;
}

uint16_t div1000_u16(uint16_t x) {
    (void)x;
    return 0;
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

static void test_div10_edges(void) {
    check_eq((uintmax_t)div10_u32(0), 0, __LINE__);
    check_eq((uintmax_t)div10_u32(9), 0, __LINE__);
    check_eq((uintmax_t)div10_u32(10), 1, __LINE__);
    check_eq((uintmax_t)div10_u32(99), 9, __LINE__);
    check_eq((uintmax_t)div10_u32(4294967295u), 429496729u, __LINE__);
    check_eq((uintmax_t)div10_u32(4294967290u), 429496729u, __LINE__);
    check_eq((uintmax_t)div10_u32(4294967289u), 429496728u, __LINE__);
}

static void test_div10_and_mod10_sampled_over_the_full_range(void) {
    uint32_t bad = 0;
    /* Every input near multiples of 10 is where an approximation fails first;
     * step through the whole range with a stride that visits all residues. */
    for (uint64_t x = 0; x <= UINT32_MAX; x += 9973) {
        uint32_t v = (uint32_t)x;
        bad += div10_u32(v) != v / 10u;
        bad += mod10_u32(v) != v % 10u;
        bad += div10_u32(v + 9u > v ? v + 9u : v) != (v + 9u > v ? v + 9u : v) / 10u;
    }
    check_eq((uintmax_t)bad, 0, __LINE__);
}

static void test_div1000_exhaustive(void) {
    uint32_t bad = 0;
    for (uint32_t x = 0; x <= UINT16_MAX; x++) {
        bad += div1000_u16((uint16_t)x) != x / 1000u;
    }
    check_eq((uintmax_t)bad, 0, __LINE__);
}

int main(void) {
    run("div10 edges", test_div10_edges);
    run("div10 and mod10 sampled over the range", test_div10_and_mod10_sampled_over_the_full_range);
    run("div1000 exhaustive", test_div1000_exhaustive);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. x / d == floor(x * m / 2^k) when m = ceil(2^k / d) and k is large enough that the rounding
 *    error m * d - 2^k times x stays below 2^k. Use a 64-bit product for 32-bit x.
 *
 * 2. For d = 10, k = 35 works: m = ceil(2^35 / 10) = 3435973837 = 0xCCCCCCCD.
 *
 * 3. mod10 = x - div10(x) * 10. For div1000_u16, a direct m = ceil(2^26 / 1000) = 67109 is exact,
 *    but 65535 * 67109 overflows 32 bits. Divide by 8 first (a shift): x / 1000 == (x >> 3) / 125,
 *    and x >> 3 <= 8191 leaves room for a 20-bit shift.
 *
 * FOLLOW-UP QUESTIONS
 *   - Why does the reciprocal need one more bit of precision than the result?
 *   - How do you verify a magic constant is exact for every input without testing 2^32 values?
 *   - Where does this matter on a Cortex-M? (Printing numbers with no hardware divide on an M0,
 *     converting ADC counts in an ISR.)
 */
