/*
 * Solution 03 - Align up, align down
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

uintptr_t align_down(uintptr_t x, uintptr_t align) { return x & ~(align - 1u); }

uintptr_t align_up(uintptr_t x, uintptr_t align) {
    if (x > UINTPTR_MAX - (align - 1u)) {
        return 0; /* x + align - 1 would wrap */
    }
    return (x + (align - 1u)) & ~(align - 1u);
}

bool is_aligned(uintptr_t x, uintptr_t align) { return (x & (align - 1u)) == 0u; }

uintptr_t align_padding(uintptr_t x, uintptr_t align) { return (0u - x) & (align - 1u); }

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

static void test_down_and_up(void) {
    check_eq((uintmax_t)align_down(100, 32), 96, __LINE__);
    check_eq((uintmax_t)align_up(100, 32), 128, __LINE__);
    check_eq((uintmax_t)align_up(128, 32), 128, __LINE__);
    check_eq((uintmax_t)align_down(128, 32), 128, __LINE__);
    check_eq((uintmax_t)align_up(0, 4096), 0, __LINE__);
    check_eq((uintmax_t)align_up(1, 4096), 4096, __LINE__);
    check_eq((uintmax_t)align_up(13, 1), 13, __LINE__);
}

static void test_is_aligned_and_padding(void) {
    check(is_aligned(0x20000000u, 8), __LINE__);
    check(!is_aligned(0x20000004u, 8), __LINE__);
    check(is_aligned(7, 1), __LINE__);
    check_eq((uintmax_t)align_padding(100, 32), 28, __LINE__);
    check_eq((uintmax_t)align_padding(96, 32), 0, __LINE__);
    check_eq((uintmax_t)align_padding(1, 2), 1, __LINE__);
}

static void test_overflow_detected(void) {
    check_eq((uintmax_t)align_up(UINTPTR_MAX - 2u, 16), 0, __LINE__);
    /* already aligned */
    check_eq((uintmax_t)align_up(UINTPTR_MAX - 15u, 16), (uintmax_t)(UINTPTR_MAX - 15u), __LINE__);
    check_eq((uintmax_t)align_down(UINTPTR_MAX, 16), (uintmax_t)(UINTPTR_MAX - 15u), __LINE__);
}

static void test_sweep_against_division(void) {
    for (uintptr_t a = 1; a <= 256; a <<= 1) {
        for (uintptr_t x = 0; x < 1000; x++) {
            const uintptr_t down = (x / a) * a;
            const uintptr_t up = ((x + a - 1) / a) * a;
            if (align_down(x, a) != down || align_up(x, a) != up ||
                align_padding(x, a) != up - x || is_aligned(x, a) != (x % a == 0)) {
                check_eq((uintmax_t)align_down(x, a), (uintmax_t)down, __LINE__);
                check_eq((uintmax_t)align_up(x, a), (uintmax_t)up, __LINE__);
                return;
            }
        }
    }
}

int main(void) {
    run("down and up", test_down_and_up);
    run("is aligned and padding", test_is_aligned_and_padding);
    run("overflow detected", test_overflow_detected);
    run("sweep against division", test_sweep_against_division);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
