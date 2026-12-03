/*
 * Solution 07 - Binary search with pointers (lower bound)
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 *
 * The answer always stays in [lo, hi]. Each step halves that range,
 * so it takes about log2(n) comparisons.
 *
 *   {-50, 0, 25, 25, 25, 100, 400}, key 25
 *     lo=0 hi=7  mid=3: 25 < 25? no  -> hi = 3
 *     lo=0 hi=3  mid=1:  0 < 25? yes -> lo = 2
 *     lo=2 hi=3  mid=2: 25 < 25? no  -> hi = 2
 *     lo == hi == 2: done
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

const int32_t *lower_bound_i32(const int32_t *first, const int32_t *last, int32_t key) {
    const int32_t *lo = first;
    const int32_t *hi = last;
    while (lo < hi) {
        const int32_t *mid = lo + (hi - lo) / 2; /* never overflows, never reads last */
        if (*mid < key) {
            lo = mid + 1; /* answer is after mid */
        } else {
            hi = mid; /* mid might be the answer */
        }
    }
    return lo;
}

/* ============ CHECKS (same as exercise.c) ============ */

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
