/*
 * evaluation_order.c - what C promises about the order parts of an expression run in
 *
 *   Guaranteed left to right:  && || ?: and the comma operator. There is a
 *                              "sequence point" after the left side: all its
 *                              side effects are finished before the right runs.
 *   Unspecified (any order):   the operands of + * == etc., and function
 *                              arguments. Legal, but don't depend on the order.
 *   Undefined behaviour:       writing one object twice in one expression, or
 *                              writing it and reading it elsewhere, with no
 *                              sequence point in between: i = i++ + 1.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g evaluation_order.c -o evaluation_order && ./evaluation_order
 *
 * Section 3 prints a different order with GCC and Clang. Both are correct.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    bool ready;
    uint16_t value;
} sensor_t;

static int g_calls = 0;
static int g_order[2];

static int record(int id) {
    g_order[g_calls++] = id; /* remember which call ran first */
    return id;
}

static int add(int x, int y) {
    return x + y;
}

int main(void) {
    printf("--- 1. && guards the dereference ---\n");
    const sensor_t *s = NULL;
    /* && only evaluates its right side if the left side is true. So s->ready
     * is never read through a NULL pointer: the classic guard. */
    bool ok = s != NULL && s->ready;
    printf("s is NULL:  ok = %d   (s->ready was never touched)\n", ok);
    sensor_t real = {true, 512};
    s = &real;
    ok = s != NULL && s->ready && s->value > 100;
    printf("s is valid: ok = %d\n", ok);

    printf("\n--- 2. ...and skips side effects on the right ---\n");
    int calls = 0;
    bool first = false;
    if (first && calls++ > 0) {
        printf("not reached\n");
    }
    printf("calls = %d   (calls++ never ran: a bug if you needed it to, see exercise 05)\n",
           calls);

    printf("\n--- 3. The order of function arguments is unspecified ---\n");
    g_calls = 0;
    int r = add(record(1), record(2));
    printf("add(record(1), record(2)) = %d   (always the same value)\n", r);
    printf("but record(%d) ran first      (GCC and Clang may differ: never depend on it)\n",
           g_order[0]);

    printf("\n--- 4. The comma operator runs left to right ---\n");
    int i = 0;
    /* Evaluates the left side, then the right, and gives the right value.
     * (The commas between function arguments are NOT comma operators.) */
    int last = (i++, i++, i);
    printf("(i++, i++, i) = %d\n", last);
    printf("a typical use, two loop variables:");
    for (int lo = 0, hi = 4; lo < hi; lo++, hi--) {
        printf("  lo=%d hi=%d", lo, hi);
    }
    printf("\n");

    printf("\n--- 5. Prefix and postfix ++ ---\n");
    int n = 3;
    int pre = ++n;  /* n becomes 4, the value is 4 */
    int post = n++; /* the value is 4, then n becomes 5 */
    printf("pre = %d, post = %d, n = %d\n", pre, post, n);
    /* Countdown idioms: while (k-- > 0) runs k times; while (--k > 0) runs k - 1 times. */
    int runs = 0;
    for (int k = 3; k-- > 0;) {
        runs++;
    }
    printf("for (k = 3; k-- > 0;) ran %d times\n", runs);

    printf("\n--- 6. One write per object per expression ---\n");
    uint8_t src[4] = {1, 2, 3, 4};
    uint8_t dst[4] = {0};
    const uint8_t *from = src;
    uint8_t *to = dst;
    /* Two different objects (from and to) are each modified once: well defined. */
    while (to != dst + 4) {
        *to++ = *from++;
    }
    printf("copy with *to++ = *from++: %s\n", memcmp(dst, src, 4) == 0 ? "same bytes" : "WRONG");
    /* By contrast, i = i++ + 1 or a[i] = i++ is undefined: see
     * ../../10_undefined_behaviour/examples/demo_ub_unsequenced.c */
    return 0;
}
