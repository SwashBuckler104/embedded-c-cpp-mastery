/*
 * Solution 01 - Detect the host's byte order at run time
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

bool is_little_endian(void) {
    const uint32_t probe = 0x01020304u;
    const uint8_t *first = (const uint8_t *)&probe; /* character view: allowed */
    return *first == 0x04u;
}

uint8_t byte_in_memory(uint32_t v, unsigned i) {
    const uint8_t *p = (const uint8_t *)&v;
    return p[i];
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

static void test_matches_compiler_knowledge(void) {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    check(is_little_endian(), __LINE__);
#elif defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
    check(!is_little_endian(), __LINE__);
#endif
}

static void test_bytes_in_memory(void) {
    const uint32_t v = 0xA1B2C3D4u;
    for (unsigned i = 0; i < 4; i++) {
        const unsigned shift = is_little_endian() ? 8u * i : 8u * (3u - i);
        check_eq((uintmax_t)byte_in_memory(v, i), (uintmax_t)((v >> shift) & 0xFFu), __LINE__);
    }
    check(byte_in_memory(v, 0) != byte_in_memory(v, 3), __LINE__);
}

int main(void) {
    run("matches compiler knowledge", test_matches_compiler_knowledge);
    run("bytes in memory", test_bytes_in_memory);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
