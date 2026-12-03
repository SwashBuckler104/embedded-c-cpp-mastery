/*
 * Exercise 01 - warm-up (5-10 min) - Reverse an array in place
 *
 * TASK
 *   Write reverse_i32() so it reverses the first n elements of a.
 *   Use two pointers that walk towards each other: no a[i] indexing.
 *
 * RULES
 *   - No extra array: swap elements where they are.
 *   - n == 0 is allowed, and then a may be NULL.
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

void reverse_i32(int32_t *a, size_t n) {
    /* TODO: swap *lo and *hi, then move them towards each other. */
    (void)a;
    (void)n;
}

/* ============ CHECKS (no need to edit below) ============ */

static int failures = 0;

static void check(int ok, const char *what) {
    printf("%s  %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok) {
        failures++;
    }
}

static void print_array(const char *label, const int32_t *a, size_t n) {
    printf("      %-9s {", label);
    for (size_t i = 0; i < n; i++) {
        printf(i ? ", %d" : "%d", (int)a[i]);
    }
    printf("}\n");
}

int main(void) {
    int32_t even[] = {1, 2, 3, 4};
    reverse_i32(even, 4);
    print_array("got:", even, 4);
    print_array("expected:", (const int32_t[]){4, 3, 2, 1}, 4);
    check(even[0] == 4 && even[1] == 3 && even[2] == 2 && even[3] == 1, "even length {1,2,3,4}");

    int32_t odd[] = {-5, 0, 7, 9, 11};
    reverse_i32(odd, 5);
    print_array("got:", odd, 5);
    print_array("expected:", (const int32_t[]){11, 9, 7, 0, -5}, 5);
    check(odd[0] == 11 && odd[1] == 9 && odd[2] == 7 && odd[3] == 0 && odd[4] == -5,
          "odd length {-5,0,7,9,11}");

    reverse_i32(NULL, 0); /* must not touch memory */
    check(1, "n == 0 with NULL does not crash");

    int32_t one[] = {42};
    reverse_i32(one, 1);
    check(one[0] == 42, "single element stays the same");

    int32_t part[] = {1, 2, 3, 99};
    reverse_i32(part, 3);
    check(part[0] == 3 && part[1] == 2 && part[2] == 1 && part[3] == 99,
          "only the first n elements are reversed");

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Start with lo = a and hi = a + n - 1. But handle n == 0 first:
 *    a + n - 1 would then point BEFORE the array, and even creating such a
 *    pointer is undefined behaviour.
 *
 * 2. Loop while lo < hi. Swap *lo and *hi through a temporary variable,
 *    then lo++ and hi--.
 *
 * 3. lo < hi is allowed because both point into the same array. Comparing
 *    pointers into two different arrays with < is undefined.
 */
