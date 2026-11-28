/*
 * evaluation_order.c - what C does and does not promise about the order in
 * which parts of an expression run.
 *
 *   guaranteed left to right, with a sequence point:  && || ?: and the comma operator
 *   unspecified (any order, but no UB):                 operands of + * == etc,
 *                                                      function arguments
 *   undefined:                                         two unsequenced writes to one
 *                                                      object, or a write and an
 *                                                      unrelated read
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "emb_test.h"

typedef struct {
    bool ready;
    uint16_t value;
} sensor_t;

static int g_calls = 0;
static int g_order[2];

static int record(int id) {
    g_order[g_calls++] = id;
    return id;
}

static int add(int x, int y) { return x + y; }

TEST(short_circuit_guards_the_dereference) {
    const sensor_t *s = NULL;
    /* && evaluates its right operand only if the left one is true, and there is
     * a sequence point between them: the classic NULL guard. */
    bool ok = s != NULL && s->ready;
    CHECK(!ok);
    sensor_t real = {true, 512};
    s = &real;
    CHECK(s != NULL && s->ready && s->value > 100);
}

TEST(short_circuit_skips_side_effects) {
    int calls = 0;
    bool first = false;
    /* The right operand never runs, so its side effect never happens. Fine for
     * guards, a bug when the right side was supposed to run anyway (exercise 05). */
    if (first && (calls++ > 0)) {
        CHECK(false);
    }
    CHECK_EQ(calls, 0);
}

TEST(argument_order_is_unspecified) {
    g_calls = 0;
    int r = add(record(1), record(2));
    CHECK_EQ(r, 3); /* the value is always the same... */
    /* ...but the order of the two calls is up to the compiler. GCC on x86-64
     * often evaluates right to left; Clang left to right. Never depend on it. */
    printf("argument evaluation order here: %d then %d\n", g_order[0], g_order[1]);
    CHECK((g_order[0] == 1 && g_order[1] == 2) || (g_order[0] == 2 && g_order[1] == 1));
}

TEST(comma_operator_sequences) {
    int i = 0;
    /* The comma operator evaluates left, then right, and yields the right value.
     * (The commas between function arguments are NOT comma operators.) */
    int last = (i++, i++, i);
    CHECK_EQ(last, 2);
    for (int lo = 0, hi = 9; lo < hi; lo++, hi--) { /* typical legitimate use */
        CHECK(lo + hi == 9);
    }
}

TEST(prefix_vs_postfix) {
    int n = 3;
    int pre = ++n;  /* n becomes 4, value 4 */
    int post = n++; /* value 4, n becomes 5 */
    CHECK_EQ(pre, 4);
    CHECK_EQ(post, 4);
    CHECK_EQ(n, 5);
    /* Countdown idioms: while (n-- > 0) runs n times; while (--n > 0) runs n - 1. */
    int runs = 0;
    for (int k = 3; k-- > 0;) {
        runs++;
    }
    CHECK_EQ(runs, 3);
}

TEST(one_write_per_object_per_expression) {
    uint8_t src[4] = {1, 2, 3, 4};
    uint8_t dst[4] = {0};
    const uint8_t *s = src;
    uint8_t *d = dst;
    /* Two different objects (s and d) are each modified once: well defined. */
    while (d != dst + 4) {
        *d++ = *s++;
    }
    CHECK_MEM(dst, src, 4);
    /* By contrast, i = i++ + 1 or a[i] = i++ modify/read i unsequenced: UB.
     * See ../../10_undefined_behaviour/examples/demo_ub_unsequenced.c. */
}
