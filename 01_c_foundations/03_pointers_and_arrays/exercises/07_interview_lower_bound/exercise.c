/*
 * Exercise 07 - interview (20-30 min) - Binary search with pointers (lower bound)
 *
 * A typical use: a sensor calibration table sorted by raw reading. Find the
 * first breakpoint at or above the current reading, then interpolate.
 *
 * TASK
 *   [first, last) is sorted from small to large. Return a pointer to the
 *   first element that is NOT LESS than key (that is, >= key).
 *   If every element is less than key, return last.
 *
 *   Example: {10, 20, 20, 30}, key 20 -> pointer to index 1
 *                              key 25 -> pointer to index 3
 *                              key 99 -> last
 *
 * RULES
 *   - O(log n) comparisons, and a loop rather than recursion (an MCU has
 *     very little stack).
 *   - Never read *last. Never create a pointer outside [first, last].
 *   - With duplicates, return the FIRST matching element.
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

const int32_t *lower_bound_i32(const int32_t *first, const int32_t *last, int32_t key) {
    /* TODO */
    (void)last;
    (void)key;
    return first;
}

/* ============ CHECKS (no need to edit below) ============ */

static int failures = 0;

static void check_index(const int32_t *base, const int32_t *got, ptrdiff_t want,
                        const char *what) {
    const ptrdiff_t idx = got - base;
    const int ok = idx == want;
    printf("%s  %-32s got index %td, expected %td\n", ok ? "PASS" : "FAIL", what, idx, want);
    if (!ok) {
        failures++;
    }
}

/* Slow but obviously correct answer, used to test many inputs. */
static const int32_t *linear_lower_bound(const int32_t *f, const int32_t *l, int32_t key) {
    while (f != l && *f < key) {
        f++;
    }
    return f;
}

int main(void) {
    const int32_t t[] = {-50, 0, 25, 25, 25, 100, 400};
    check_index(t, lower_bound_i32(t, t + 7, 25), 2, "key 25: first of three 25s");
    check_index(t, lower_bound_i32(t, t + 7, 26), 5, "key 26: next bigger is 100");
    check_index(t, lower_bound_i32(t, t + 7, -51), 0, "key below all: index 0");
    check_index(t, lower_bound_i32(t, t + 7, 401), 7, "key above all: returns last");

    const int32_t one[] = {10};
    check_index(one, lower_bound_i32(one, one, 5), 0, "empty range returns last");
    check_index(one, lower_bound_i32(one, one + 1, 10), 0, "one element, equal key");
    check_index(one, lower_bound_i32(one, one + 1, 11), 1, "one element, bigger key");

    const int32_t ext[] = {INT32_MIN, INT32_MIN, 0, INT32_MAX};
    check_index(ext, lower_bound_i32(ext, ext + 4, INT32_MIN), 0, "INT32_MIN key");
    check_index(ext, lower_bound_i32(ext, ext + 4, INT32_MAX), 3, "INT32_MAX key");

    /* Compare against the slow version for every length 0..33 and many keys. */
    int32_t arr[33];
    int all_ok = 1;
    for (int32_t len = 0; len <= 33 && all_ok; len++) {
        for (int32_t i = 0; i < len; i++) {
            arr[i] = (i / 3) * 4; /* runs of duplicates with gaps: 0,0,0,4,4,4,8,... */
        }
        for (int32_t key = -2; key < 50 && all_ok; key++) {
            if (lower_bound_i32(arr, arr + len, key) != linear_lower_bound(arr, arr + len, key)) {
                printf("      mismatch: length %d, key %d\n", (int)len, (int)key);
                all_ok = 0;
            }
        }
    }
    printf("%s  matches the slow version on 1768 inputs\n", all_ok ? "PASS" : "FAIL");
    if (!all_ok) {
        failures++;
    }

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Keep this rule true the whole time: "the answer is somewhere in
 *    [lo, hi]". Start with lo = first and hi = last.
 *
 * 2. The middle is lo + (hi - lo) / 2. You can't add two pointers together,
 *    and with int indexes (lo + hi) / 2 can overflow.
 *
 * 3. If *mid < key, the answer is after mid: lo = mid + 1.
 *    Otherwise mid might be the answer: hi = mid. Stop when lo == hi.
 *
 * FOLLOW-UP QUESTIONS
 *   - Write upper_bound (first element GREATER than key). What one character changes?
 *   - How do you use lower bound to test whether key is in the array?
 *   - Why is (lo + hi) / 2 with int indexes a famous bug? Which inputs trigger it?
 */
