/*
 * Exercise 03 - core (15-20 min) - Find the peak sample
 *
 * A vibration-monitoring task keeps a window of accelerometer samples and
 * needs to know where the peak is.
 *
 * TASK
 *   Write find_max() so it returns a POINTER to the largest element in the
 *   range [begin, end). "Half-open" means begin is included and end is not:
 *   end points one past the last sample.
 *
 * RULES
 *   - If the range is empty (begin == end), return end.
 *   - If several elements share the maximum, return the first one.
 *   - Never read *end.
 *   - Values can be negative, so don't start your running max at 0.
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

const int16_t *find_max(const int16_t *begin, const int16_t *end) {
    /* TODO */
    (void)end;
    return begin;
}

/* ============ CHECKS (no need to edit below) ============ */

static int failures = 0;

/* Checks that find_max returned the element at index `want` (counted from base). */
static void check_index(const int16_t *base, const int16_t *got, ptrdiff_t want,
                        const char *what) {
    const ptrdiff_t idx = got - base;
    const int ok = idx == want;
    printf("%s  %-40s got index %td, expected %td\n", ok ? "PASS" : "FAIL", what, idx, want);
    if (!ok) {
        failures++;
    }
}

int main(void) {
    const int16_t basic[] = {3, 9, 2, 7};
    check_index(basic, find_max(basic, basic + 4), 1, "{3, 9, 2, 7}");

    const int16_t neg[] = {-40, -3, -17, -3};
    check_index(neg, find_max(neg, neg + 4), 1, "all negative, first -3 wins");

    const int16_t one[] = {1};
    check_index(one, find_max(one, one), 0, "empty range returns end");
    check_index(one, find_max(one + 1, one + 1), 1, "empty range at the end returns end");

    const int16_t first[] = {INT16_MAX, 0, 1};
    check_index(first, find_max(first, first + 3), 0, "max is the first element");

    const int16_t last[] = {INT16_MIN, 0, INT16_MAX};
    check_index(last, find_max(last, last + 3), 2, "max is the last element");

    const int16_t sub[] = {100, 1, 5, 2, 100};
    check_index(sub, find_max(sub + 1, sub + 4), 2, "only looks inside [begin, end)");

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. An empty range is begin == end. Handle it before you read *begin.
 *
 * 2. Keep a pointer best = begin, then walk p from begin + 1 up to end.
 *
 * 3. Use > (not >=) when comparing, so the first maximum wins. The caller
 *    can get the index with best - begin.
 */
