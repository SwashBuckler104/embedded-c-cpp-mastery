/*
 * Exercise 02 - warm-up (10 min, allocator part 0) - From request to block size
 *
 * malloc(n) never uses exactly n bytes. With a 4-byte header, a 4-byte footer, 8-byte payload
 * alignment and a 16-byte minimum block, compute the block an allocator really carves out, and
 * the bytes lost inside it (internal fragmentation).
 *
 *     // payload + 8 bytes of tags, rounded up to a multiple of 8, at least 16.
 *     // 0 for request == 0 or when the computation would overflow.
 *     size_t block_size_for(size_t request);
 *     // block_size_for(request) - request; 0 for request == 0 or overflow.
 *     size_t internal_fragmentation(size_t request);
 *
 *   request  block  lost
 *   1        16     15
 *   8        16     8
 *   9        24     15
 *   100      112    12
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

size_t block_size_for(size_t request) {
    return request; /* TODO */
}

size_t internal_fragmentation(size_t request) {
    (void)request;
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

static void test_table_from_readme(void) {
    check_eq((uintmax_t)block_size_for(1), 16, __LINE__);
    check_eq((uintmax_t)block_size_for(8), 16, __LINE__);
    check_eq((uintmax_t)block_size_for(9), 24, __LINE__);
    check_eq((uintmax_t)block_size_for(100), 112, __LINE__);
    check_eq((uintmax_t)internal_fragmentation(1), 15, __LINE__);
    check_eq((uintmax_t)internal_fragmentation(100), 12, __LINE__);
}

static void test_invariants(void) {
    for (size_t r = 1; r < 5000; r++) {
        const size_t b = block_size_for(r);
        if (b % 8u != 0u || b < r + 8u || b >= r + 8u + 8u + 8u || b < 16u) {
            check_eq((uintmax_t)(b % 8u), 0u, __LINE__);
            check(b >= r + 8u, __LINE__);
            return;
        }
    }
}

static void test_zero_and_overflow(void) {
    check_eq((uintmax_t)block_size_for(0), 0, __LINE__);
    check_eq((uintmax_t)block_size_for(SIZE_MAX), 0, __LINE__);
    /* largest request that fits */
    check_eq((uintmax_t)block_size_for(SIZE_MAX - 15u), (uintmax_t)(SIZE_MAX - 7u), __LINE__);
    /* one more overflows */
    check_eq((uintmax_t)block_size_for(SIZE_MAX - 14u), 0, __LINE__);
    check_eq((uintmax_t)internal_fragmentation(SIZE_MAX), 0, __LINE__);
}

int main(void) {
    run("table from readme", test_table_from_readme);
    run("invariants", test_invariants);
    run("zero and overflow", test_zero_and_overflow);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. (request + 8 + 7) & ~7 rounds up after adding the overhead.
 *
 * 2. Check request > SIZE_MAX - 15 before adding.
 *
 * 3. What's the worst-case percentage lost for small requests? Why do size-class allocators
 *    (07_pools_and_arenas) accept it?
 */
