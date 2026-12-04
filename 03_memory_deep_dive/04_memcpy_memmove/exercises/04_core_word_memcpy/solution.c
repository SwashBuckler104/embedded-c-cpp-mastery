/*
 * Solution 04 - A word-at-a-time `memcpy`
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

/* may_alias: this type may access objects of any type, like char does.
 * Without it, reading a char buffer through uintptr_t* is a strict-aliasing
 * violation the optimiser is allowed to exploit. */
typedef uintptr_t __attribute__((may_alias)) word_t;
enum { W = sizeof(word_t) };

static size_t s_words;

void *fast_memcpy(void *restrict dst, const void *restrict src, size_t n) {
    unsigned char *d = dst;
    const unsigned char *s = src;
    size_t words = 0;

    if (n >= 2u * W && (((uintptr_t)d ^ (uintptr_t)s) & (W - 1u)) == 0u) {
        while (((uintptr_t)d & (W - 1u)) != 0u) { /* prologue: n >= 2W, so this can't run out */
            *d++ = *s++;
            n--;
        }
        word_t *dw = (word_t *)(void *)d;
        const word_t *sw = (const word_t *)(const void *)s;
        while (n >= W) { /* body: aligned word loads and stores */
            *dw++ = *sw++;
            n -= W;
            words++;
        }
        d = (unsigned char *)dw;
        s = (const unsigned char *)sw;
    }
    while (n-- > 0u) { /* tail (or everything, when misalignments differ) */
        *d++ = *s++;
    }
    s_words = words;
    return dst;
}

size_t fast_memcpy_words_last(void) { return s_words; }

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

static int check_ptr(const void *got, const void *want, int line) {
    if (got != want) {
        printf("      line %d: pointer is %p, expected %p\n", line, got, want);
        failures++;
        return 0;
    }
    return 1;
}

static int check_mem(const void *got, const void *want, size_t n, int line) {
    const unsigned char *g = (const unsigned char *)got;
    const unsigned char *w = (const unsigned char *)want;
    for (size_t i = 0; i < n; i++) {
        if (g[i] != w[i]) {
            printf("      line %d: byte %zu is 0x%02X, expected 0x%02X\n", line, i, (unsigned)g[i],
                   (unsigned)w[i]);
            failures++;
            return 0;
        }
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

enum { WORD = sizeof(uintptr_t) };

static void test_random_sizes_and_offsets_match_libc(void) {
    uint32_t seed = 7u;
    for (int iter = 0; iter < 4000; iter++) {
        seed = seed * 1664525u + 1013904223u;
        const size_t n = (seed >> 8) % 300u;
        const size_t so = (seed >> 20) % 16u;
        const size_t doff = (seed >> 24) % 16u;
        /* exact-size heap buffers: ASan flags any access past the ends */
        unsigned char *src = malloc(so + n + 1);
        unsigned char *dst = malloc(doff + n + 1);
        if (!check(src != NULL && dst != NULL, __LINE__)) return;
        for (size_t i = 0; i < so + n + 1; i++) {
            src[i] = (unsigned char)(i * 31u + (size_t)iter);
        }
        memset(dst, 0xEE, doff + n + 1);
        check_ptr(fast_memcpy(dst + doff, src + so, n), dst + doff, __LINE__);
        const int ok = memcmp(dst + doff, src + so, n) == 0 && dst[doff + n] == 0xEE &&
                       (doff == 0 || dst[doff - 1] == 0xEE);
        free(src);
        free(dst);
        if (!ok) {
            check(ok, __LINE__);
            return;
        }
    }
}

static void test_uses_words_when_mutually_aligned(void) {
    _Alignas(16) unsigned char src[1024];
    _Alignas(16) unsigned char dst[1024];
    for (size_t i = 0; i < sizeof src; i++) {
        src[i] = (unsigned char)i;
    }
    fast_memcpy(dst + 3, src + 3, 1000); /* same misalignment */
    check_mem(dst + 3, src + 3, 1000, __LINE__);
    check(fast_memcpy_words_last() >= (1000u - 2u * WORD) / WORD, __LINE__);
    fast_memcpy(dst, src, 1024);
    check_eq((uintmax_t)fast_memcpy_words_last(), (uintmax_t)(1024u / WORD), __LINE__);
}

static void test_falls_back_when_misalignments_differ(void) {
    _Alignas(16) unsigned char src[256];
    _Alignas(16) unsigned char dst[256];
    for (size_t i = 0; i < sizeof src; i++) {
        src[i] = (unsigned char)(255u - i);
    }
    fast_memcpy(dst + 1, src + 2, 200);
    check_mem(dst + 1, src + 2, 200, __LINE__);
}

int main(void) {
    run("random sizes and offsets match libc", test_random_sizes_and_offsets_match_libc);
    run("uses words when mutually aligned", test_uses_words_when_mutually_aligned);
    run("falls back when misalignments differ", test_falls_back_when_misalignments_differ);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
