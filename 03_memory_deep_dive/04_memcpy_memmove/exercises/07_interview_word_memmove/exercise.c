/*
 * Exercise 07 - interview (30-40 min) - A word-at-a-time `memmove`
 *
 * The whiteboard version usually goes: "Write memmove. Now make it fast. Now handle overlap in
 * both directions." Combine exercises 03 and 04: choose the direction, and in both directions
 * use aligned word copies when src and dst are mutually aligned.
 *
 *     void *fast_memmove(void *dst, const void *src, size_t n);
 *     size_t fast_memmove_words_last(void);   // word stores in the last call (for the checks)
 *
 * RULES
 *   - Same rules as exercise 04: aligned may_alias word accesses, no byte outside the ranges, and
 *     a word body whenever mutually aligned and n >= 2 * W.
 *   - Backward copy: the prologue aligns the end pointers, the body walks down, and the tail
 *     finishes at the start.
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
#include <string.h>

/* ===================== YOUR CODE ===================== */

static size_t s_words;

void *fast_memmove(void *dst, const void *src, size_t n) {
    /* TODO: direction choice + word copies in both directions. Bytes only, forward only: */
    unsigned char *d = dst;
    const unsigned char *s = src;
    s_words = 0;
    while (n-- > 0u) {
        *d++ = *s++;
    }
    return dst;
}

size_t fast_memmove_words_last(void) { return s_words; }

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

/*
 * HINTS (read one at a time)
 *
 * 1. Forward is exercise 04 unchanged. Backward: d += n; s += n;, then copy bytes while
 *    (uintptr_t)d & (W - 1) is non-zero.
 *
 * 2. Backward body: while (n >= W) { dw--; sw--; *dw = *sw; n -= W; }.
 *
 * 3. With an overlap shift smaller than W (say dst = src + 3), is a word-wise backward copy still
 *    correct? Each word store happens after the word load that reads the same or higher addresses,
 *    so yes. Convince yourself with a diagram. The checks test every shift from -20 to +20.
 *
 * FOLLOW-UP QUESTIONS
 *   - What does glibc do for huge copies? (Non-temporal stores, rep movsb on CPUs with
 *     fast-string support.) What about on Cortex-M with DMA available?
 *   - When is a call to memmove slower than an inline loop? (Small fixed sizes. Compilers inline
 *     those.)
 */
