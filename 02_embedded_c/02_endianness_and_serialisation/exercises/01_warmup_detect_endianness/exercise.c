/*
 * Exercise 01 - warm-up (5-10 min) - Detect the host's byte order at run time
 *
 *     bool is_little_endian(void);
 *     // Return the byte at index i (0 = lowest address) of v's in-memory representation.
 *     uint8_t byte_in_memory(uint32_t v, unsigned i);   // i in 0..3
 *
 * RULES
 *   - No compiler macros (__BYTE_ORDER__) and no #ifdefs: inspect memory.
 *   - No undefined behaviour: casting uint32_t * to uint16_t * and reading through it violates
 *     strict aliasing. A uint8_t * / unsigned char * view, memcpy, or (in C) a union are all
 *     fine.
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

/* ===================== YOUR CODE ===================== */

bool is_little_endian(void) {
    return false; /* TODO */
}

uint8_t byte_in_memory(uint32_t v, unsigned i) {
    (void)v;
    (void)i;
    return 0; /* TODO */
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

/*
 * HINTS (read one at a time)
 *
 * 1. Store a known value like 0x01020304 and look at the byte at the lowest address.
 *
 * 2. const uint8_t *p = (const uint8_t *)&v; is allowed. Character types may inspect any object.
 *
 * 3. byte_in_memory is just p[i]. The checks test it against the value's numeric bytes for the
 *    detected order.
 */
