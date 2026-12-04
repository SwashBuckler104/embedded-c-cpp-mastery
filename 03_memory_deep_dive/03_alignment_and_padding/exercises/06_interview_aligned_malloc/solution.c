/*
 * Solution 06 - `aligned_malloc` and `aligned_free` on top of `malloc`
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ===================== SOLUTION ===================== */

void *aligned_malloc(size_t size, size_t align) {
    if (size == 0u || align == 0u || (align & (align - 1u)) != 0u) {
        return NULL;
    }
    const size_t overhead = align - 1u + sizeof(void *);
    if (size > SIZE_MAX - overhead) {
        return NULL;
    }
    void *raw = malloc(size + overhead);
    if (raw == NULL) {
        return NULL;
    }
    const uintptr_t start = (uintptr_t)raw + sizeof(void *);
    const uintptr_t aligned = (start + (align - 1u)) & ~(uintptr_t)(align - 1u);
    void *user = (char *)raw + (aligned - (uintptr_t)raw); /* stay in pointer arithmetic */
    memcpy((char *)user - sizeof(void *), &raw, sizeof raw);
    return user;
}

void aligned_free(void *p) {
    if (p == NULL) {
        return;
    }
    void *raw;
    memcpy(&raw, (char *)p - sizeof(void *), sizeof raw);
    free(raw);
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

static void test_alignment_and_full_usability(void) {
    for (size_t align = 1; align <= 4096; align <<= 1) {
        for (size_t size = 1; size <= 300; size += 37) {
            uint8_t *p = aligned_malloc(size, align);
            if (!check(p != NULL, __LINE__)) return;
            check_eq((uintmax_t)((uintptr_t)p % align), 0u, __LINE__);
            memset(p, 0xAB, size); /* ASan: every byte must be inside the allocation */
            check_eq((uintmax_t)p[size - 1], 0xAB, __LINE__);
            aligned_free(p);
        }
    }
}

static void test_many_live_blocks(void) {
    void *blocks[64];
    for (size_t i = 0; i < 64; i++) {
        blocks[i] = aligned_malloc(i + 1, (size_t)64);
        if (!check(blocks[i] != NULL, __LINE__)) return;
        check_eq((uintmax_t)((uintptr_t)blocks[i] % 64u), 0u, __LINE__);
    }
    for (size_t i = 0; i < 64; i++) {
        aligned_free(blocks[i]); /* ASan's leak check verifies the raw pointers were freed */
    }
}

static void test_invalid_requests(void) {
    check(aligned_malloc(16, 0) == NULL, __LINE__);
    check(aligned_malloc(16, 24) == NULL, __LINE__); /* not a power of two */
    check(aligned_malloc(0, 16) == NULL, __LINE__);
    check(aligned_malloc(SIZE_MAX - 4u, 64) == NULL, __LINE__);
    aligned_free(NULL);
}

int main(void) {
    run("alignment and full usability", test_alignment_and_full_usability);
    run("many live blocks", test_many_live_blocks);
    run("invalid requests", test_invalid_requests);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
