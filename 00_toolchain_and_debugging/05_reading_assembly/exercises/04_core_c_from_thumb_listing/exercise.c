/*
 * Exercise 04 - core (20-30 min) - Write the C for a Cortex-M4 listing
 *
 * Two functions from firmware for which only the .elf survives, disassembled from
 * arm-none-eabi-gcc 10 -O2 -mcpu=cortex-m4 -mthumb output. Arguments arrive in r0 (then r1-r3),
 * the result goes back in r0, and bx lr returns. Write C that behaves identically.
 *
 *     mystery_c:
 *             cmp     r0, #32768
 *             bge     .L3              @ signed >=
 *             cmn     r0, #32768       @ compare negative: flags of r0 + 32768
 *             blt     .L4              @ signed <
 *             sxth    r0, r0           @ sign-extend the low halfword
 *             bx      lr
 *     .L3:    movw    r0, #32767
 *             bx      lr
 *     .L4:    ldr     r0, .L6          @ load from the literal pool below
 *             bx      lr
 *     .L6:    .word   -32768
 *
 *     mystery_d:
 *             ldr     r3, .L9
 *             umull   r3, r0, r3, r0   @ 32 x 32 -> 64-bit unsigned multiply: low in r3, high in r0
 *             lsrs    r0, r0, #1
 *             bx      lr
 *     .L9:    .word   -1431655765      @ = 0xAAAAAAAB
 *
 * Expected complexity: O(1).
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

/* ===================== YOUR CODE ===================== */

int16_t mystery_c(int32_t x) {
    /* TODO: read the listing */
    return (int16_t)(x & 0x7FFF);
}

uint32_t mystery_d(uint32_t x) {
    /* TODO: read the listing */
    return x;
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

static const int32_t kC_in[] = {
    0, 1, -1, 32767, 32768, -32768, -32769, 100000, -100000, 2147483647, INT32_MIN, 12345, -12345,
    -1083986045, 1595245232, -1801389593, -218238462, 212342801, 1646621017, 1371296473,
    1650095621, 1965940573, -1499283267,
};
static const int16_t kC_out[] = {
    0, 1, -1, 32767, 32767, -32768, -32768, 32767, -32768, 32767, -32768, 12345, -12345, -32768,
    32767, -32768, -32768, 32767, 32767, 32767, 32767, 32767, -32768,
};

static const uint32_t kD_in[] = {
    0x00000000u, 0x00000001u, 0x00000002u, 0x00000003u, 0x00000004u, 0x00000005u, 0x00000006u,
    0x0000012Bu, 0x0000012Cu, 0x0000012Du, 0xFFFFFFFFu, 0xFFFFFFFEu, 0x80000000u, 0x2D1C9AF0u,
    0x3BBBE9EAu, 0x96D0CC5Fu, 0x43435CC5u, 0x010C4759u, 0x90FBBD11u, 0xF3FE39C0u, 0x0DD27A65u,
    0x6472F1A3u, 0x66237A04u, 0x1A81682Cu, 0xA260CD0Bu, 0x0FEF7928u, 0x3571810Au, 0x298CB3A5u,
};
static const uint32_t kD_out[] = {
    0x00000000u, 0x00000000u, 0x00000000u, 0x00000001u, 0x00000001u, 0x00000001u, 0x00000002u,
    0x00000063u, 0x00000064u, 0x00000064u, 0x55555555u, 0x55555554u, 0x2AAAAAAAu, 0x0F0988FAu,
    0x13E94DF8u, 0x32459975u, 0x166BC997u, 0x00596D1Du, 0x3053E9B0u, 0x5154BDEAu, 0x049B7E21u,
    0x217BA5E1u, 0x220BD356u, 0x08D5CD64u, 0x36204459u, 0x054FD30Du, 0x11D08058u, 0x0DD99137u,
};

static void test_mystery_c_matches_the_listing(void) {
    for (size_t i = 0; i < sizeof kC_in / sizeof kC_in[0]; i++) {
        check_eq((uintmax_t)mystery_c(kC_in[i]), (uintmax_t)kC_out[i], __LINE__);
    }
}

static void test_mystery_d_matches_the_listing(void) {
    for (size_t i = 0; i < sizeof kD_in / sizeof kD_in[0]; i++) {
        check_eq((uintmax_t)mystery_d(kD_in[i]), (uintmax_t)kD_out[i], __LINE__);
    }
}

int main(void) {
    run("mystery c matches the listing", test_mystery_c_matches_the_listing);
    run("mystery d matches the listing", test_mystery_d_matches_the_listing);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. cmn r0, #32768 sets the flags as if computing r0 - (-32768), so blt means r0 < -32768. Three
 *    paths, three results: this is a clamp.
 *
 * 2. 0xAAAAAAAB is approximately 2^33 / 3. Taking the high 32 bits of x * 0xAAAAAAAB and shifting
 *    right once more computes floor(x * 0xAAAAAAAB / 2^33).
 *
 * 3. Check your C by cross-compiling it (arm-none-eabi-gcc -O2 -mcpu=cortex-m4 -mthumb -S) if you
 *    have the toolchain, or on Compiler Explorer.
 *
 * FOLLOW-UP QUESTIONS
 *   Why did the compiler emit a multiply instead of a udiv (which the M4 has)? What's special
 *   about 0xAAAAAAAB? (Exercise 06 builds this trick by hand.)
 */
