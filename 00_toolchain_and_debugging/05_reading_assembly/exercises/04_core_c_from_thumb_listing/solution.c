/*
 * Solution 04 - Write the C for a Cortex-M4 listing
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

/* Saturate to the int16_t range. */
int16_t mystery_c(int32_t x) {
    if (x > INT16_MAX) {
        return INT16_MAX;
    }
    if (x < INT16_MIN) {
        return INT16_MIN;
    }
    return (int16_t)x;
}

/* Unsigned division by 3, which the compiler implements as a multiply by
 * 0xAAAAAAAB (about 2^33 / 3) and a shift. */
uint32_t mystery_d(uint32_t x) { return x / 3u; }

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
