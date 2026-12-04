/*
 * Solution 07 - A word-at-a-time `memmove`
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ===================== SOLUTION ===================== */

typedef uintptr_t __attribute__((may_alias)) word_t;
enum { W = sizeof(word_t) };

static size_t s_words;

void *fast_memmove(void *dst, const void *src, size_t n) {
    unsigned char *d = dst;
    const unsigned char *s = src;
    size_t words = 0;
    const int words_ok = n >= 2u * W && (((uintptr_t)d ^ (uintptr_t)s) & (W - 1u)) == 0u;

    if (d == s || n == 0u) {
        s_words = 0;
        return dst;
    }
    if ((uintptr_t)d < (uintptr_t)s || (uintptr_t)d >= (uintptr_t)s + n) {
        /* forward */
        if (words_ok) {
            while (((uintptr_t)d & (W - 1u)) != 0u) {
                *d++ = *s++;
                n--;
            }
            word_t *dw = (word_t *)(void *)d;
            const word_t *sw = (const word_t *)(const void *)s;
            for (; n >= W; n -= W, words++) {
                *dw++ = *sw++;
            }
            d = (unsigned char *)dw;
            s = (const unsigned char *)sw;
        }
        while (n-- > 0u) {
            *d++ = *s++;
        }
    } else {
        /* backward: start at the ends, align the end pointers */
        d += n;
        s += n;
        if (words_ok) {
            while (((uintptr_t)d & (W - 1u)) != 0u) {
                *--d = *--s;
                n--;
            }
            word_t *dw = (word_t *)(void *)d;
            const word_t *sw = (const word_t *)(const void *)s;
            for (; n >= W; n -= W, words++) {
                *--dw = *--sw; /* load completes before the store */
            }
            d = (unsigned char *)dw;
            s = (const unsigned char *)sw;
        }
        while (n-- > 0u) {
            *--d = *--s;
        }
    }
    s_words = words;
    return dst;
}

size_t fast_memmove_words_last(void) { return s_words; }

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

static void test_every_shift_and_size_matches_libc(void) {
    for (int shift = -20; shift <= 20; shift++) {
        for (size_t n = 0; n <= 100; n += 3) {
            for (size_t base = 40; base < 40 + WORD; base++) {
                _Alignas(16) unsigned char mine[256];
                _Alignas(16) unsigned char ref[256];
                for (size_t i = 0; i < sizeof mine; i++) {
                    mine[i] = ref[i] = (unsigned char)(i * 7u + 3u);
                }
                const size_t dst = (size_t)((int)base + shift);
                fast_memmove(mine + dst, mine + base, n);
                memmove(ref + dst, ref + base, n);
                if (memcmp(mine, ref, sizeof mine) != 0) {
                    check_mem(mine, ref, sizeof mine, __LINE__);
                    return;
                }
            }
        }
    }
}

static void test_word_body_in_both_directions(void) {
    _Alignas(16) unsigned char b[1200];
    for (size_t i = 0; i < sizeof b; i++) {
        b[i] = (unsigned char)i;
    }
    fast_memmove(b + 2 * WORD, b, 1000); /* backward, mutually aligned */
    check(fast_memmove_words_last() >= (1000u - 2u * WORD) / WORD, __LINE__);
    for (size_t i = 0; i < 1000; i++) {
        if (b[2 * WORD + i] != (unsigned char)i) {
            check_eq((uintmax_t)b[2 * WORD + i], (uintmax_t)((unsigned char)i), __LINE__);
            return;
        }
    }
    fast_memmove(b, b + WORD, 1000); /* forward */
    check(fast_memmove_words_last() >= (1000u - 2u * WORD) / WORD, __LINE__);
}

int main(void) {
    run("every shift and size matches libc", test_every_shift_and_size_matches_libc);
    run("word body in both directions", test_word_body_in_both_directions);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
