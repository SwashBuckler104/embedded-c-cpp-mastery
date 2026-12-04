/*
 * Solution 01 - Pack and unpack block tags
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

uint32_t tag_pack(size_t size, bool alloc) { return (uint32_t)size | (alloc ? 1u : 0u); }

size_t tag_size(uint32_t tag) { return tag & ~(uint32_t)7u; }

bool tag_alloc(uint32_t tag) { return (tag & 1u) != 0u; }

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

static void test_round_trip(void) {
    for (size_t size = 16; size < 100000; size += 8) {
        const uint32_t a = tag_pack(size, true);
        const uint32_t f = tag_pack(size, false);
        if (tag_size(a) != size || !tag_alloc(a) || tag_size(f) != size || tag_alloc(f)) {
            check_eq((uintmax_t)tag_size(a), (uintmax_t)size, __LINE__);
            check(tag_alloc(a), __LINE__);
            check(!tag_alloc(f), __LINE__);
            return;
        }
    }
}

static void test_known_encodings(void) {
    check_eq((uintmax_t)tag_pack(24, true), 25u, __LINE__);
    check_eq((uintmax_t)tag_pack(4096, false), 4096u, __LINE__);
    /* flag bits never leak into the size */
    check_eq((uintmax_t)tag_size(0x7u | 0x40u), 0x40u, __LINE__);
    check_eq((uintmax_t)tag_size(0u), 0u, __LINE__);              /* the epilogue's size */
}

int main(void) {
    run("round trip", test_round_trip);
    run("known encodings", test_known_encodings);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
