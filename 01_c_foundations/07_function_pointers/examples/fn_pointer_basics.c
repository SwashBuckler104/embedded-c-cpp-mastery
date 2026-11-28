/*
 * fn_pointer_basics.c - a function pointer holds the address of code. Its
 * type includes the full signature, and calling through a pointer of the
 * wrong type is undefined behaviour.
 */
#include <stdint.h>
#include <stdlib.h>

#include "emb_test.h"

static int32_t add(int32_t a, int32_t b) { return a + b; }
static int32_t sub(int32_t a, int32_t b) { return a - b; }

/* A typedef for the function type keeps declarations readable. */
typedef int32_t binop_fn(int32_t, int32_t);

/* Without the typedef, "function taking char, returning a pointer to a
 * function taking (int32_t, int32_t) and returning int32_t" reads: */
static int32_t (*select_raw(char op))(int32_t, int32_t) { return op == '+' ? add : sub; }
/* With it: */
static binop_fn *select_op(char op) { return op == '+' ? add : sub; }

TEST(declare_assign_call) {
    int32_t (*fp)(int32_t, int32_t) = add; /* the & is optional: add decays */
    CHECK_EQ(fp(2, 3), 5);
    CHECK_EQ((*fp)(2, 3), 5); /* explicit dereference: same call */
    fp = &sub;
    CHECK_EQ(fp(2, 3), -1);
}

TEST(returning_function_pointers) {
    CHECK_EQ(select_raw('+')(10, 4), 14);
    CHECK_EQ(select_op('-')(10, 4), 6);
    CHECK(select_op('+') == add); /* function pointers compare by address */
}

TEST(arrays_of_function_pointers) {
    binop_fn *const ops[] = {add, sub}; /* const table: can live in flash */
    int32_t acc = 100;
    for (size_t i = 0; i < sizeof ops / sizeof ops[0]; i++) {
        acc = ops[i](acc, 10);
    }
    CHECK_EQ(acc, 100);
}

static int cmp_i16(const void *a, const void *b) {
    int16_t x = *(const int16_t *)a;
    int16_t y = *(const int16_t *)b;
    return (x > y) - (x < y); /* never x - y: it can overflow for wider types */
}

TEST(library_callbacks_qsort_bsearch) {
    int16_t v[] = {40, -3, 1200, 7, -500};
    qsort(v, 5, sizeof v[0], cmp_i16);
    CHECK_EQ(v[0], (int16_t)-500);
    CHECK_EQ(v[4], 1200);
    int16_t key = 7;
    const int16_t *hit = bsearch(&key, v, 5, sizeof v[0], cmp_i16);
    CHECK(hit != NULL && *hit == 7);
}

TEST(null_means_no_handler) {
    void (*hook)(void) = NULL;
    /* Calling a NULL function pointer jumps to address 0: on Linux a SEGV,
     * on a Cortex-M it fetches from the vector table and usually HardFaults. */
    if (hook != NULL) {
        hook();
    }
    CHECK(hook == NULL);
}
