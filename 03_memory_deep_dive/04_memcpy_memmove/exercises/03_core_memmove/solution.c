/*
 * Solution 03 - `memmove`: overlap-safe copying
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ===================== SOLUTION ===================== */

void *my_memmove(void *dst, const void *src, size_t n) {
    unsigned char *d = dst;
    const unsigned char *s = src;
    if (d == s || n == 0u) {
        return dst;
    }
    /* uintptr_t comparison: implementation-defined, correct on flat memory. */
    if ((uintptr_t)d < (uintptr_t)s || (uintptr_t)d >= (uintptr_t)s + n) {
        while (n-- > 0u) {   /* forward: dst below src, or disjoint */
            *d++ = *s++;
        }
    } else {
        d += n;              /* backward: dst overlaps the tail of src */
        s += n;
        while (n-- > 0u) {
            *--d = *--s;
        }
    }
    return dst;
}

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

static int check_ptr(const void *got, const void *want, int line) {
    if (got != want) {
        printf("      line %d: pointer is %p, expected %p\n", line, got, want);
        failures++;
        return 0;
    }
    return 1;
}

static int check_str(const char *got, const char *want, int line) {
    if (got == NULL || want == NULL || strcmp(got, want) != 0) {
        printf("      line %d: got \"%s\", expected \"%s\"\n", line, got ? got : "(null)",
               want ? want : "(null)");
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

static void test_every_overlap_shift_matches_libc(void) {
    for (int shift = -40; shift <= 40; shift++) {
        for (size_t n = 0; n <= 64; n += 7) {
            unsigned char mine[200];
            unsigned char ref[200];
            for (size_t i = 0; i < sizeof mine; i++) {
                mine[i] = ref[i] = (unsigned char)(i * 13u + 5u);
            }
            const size_t src = 60;
            const size_t dst = (size_t)((int)src + shift);
            check_ptr(my_memmove(mine + dst, mine + src, n), mine + dst, __LINE__);
            memmove(ref + dst, ref + src, n);
            if (memcmp(mine, ref, sizeof mine) != 0) {
                check_mem(mine, ref, sizeof mine, __LINE__);
                return;
            }
        }
    }
}

static void test_disjoint_buffers(void) {
    const char src[] = "telemetry";
    char dst[16] = {0};
    my_memmove(dst, src, sizeof src);
    check_str(dst, "telemetry", __LINE__);
}

int main(void) {
    run("every overlap shift matches libc", test_every_overlap_shift_matches_libc);
    run("disjoint buffers", test_disjoint_buffers);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
