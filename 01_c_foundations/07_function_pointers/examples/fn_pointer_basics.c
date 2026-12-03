/*
 * fn_pointer_basics.c - a function pointer holds the address of code
 *
 * Its type includes the whole signature: int32_t (*fp)(int32_t, int32_t) can
 * only point at functions taking two int32_t and returning int32_t. Calling
 * a function through a pointer of the wrong type is undefined behaviour.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g fn_pointer_basics.c -o fn_pointer_basics && ./fn_pointer_basics
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static int32_t add(int32_t a, int32_t b) {
    return a + b;
}

static int32_t sub(int32_t a, int32_t b) {
    return a - b;
}

/* A typedef for the function type keeps declarations readable. */
typedef int32_t binop_fn(int32_t, int32_t);

/* "A function taking char, returning a pointer to a function taking
 * (int32_t, int32_t) and returning int32_t", without the typedef: */
static int32_t (*select_raw(char op))(int32_t, int32_t) {
    return op == '+' ? add : sub;
}

/* The same function with the typedef: */
static binop_fn *select_op(char op) {
    return op == '+' ? add : sub;
}

/* A qsort comparator: negative, zero or positive, like strcmp. */
static int cmp_i16(const void *a, const void *b) {
    int16_t x = *(const int16_t *)a;
    int16_t y = *(const int16_t *)b;
    return (x > y) - (x < y); /* never x - y: that can overflow for wider types */
}

int main(void) {
    printf("--- 1. Declare, assign, call ---\n");
    int32_t (*fp)(int32_t, int32_t) = add; /* the & is optional: add becomes a pointer */
    printf("fp = add:   fp(2, 3) = %d, (*fp)(2, 3) = %d   (two spellings, same call)\n",
           (int)fp(2, 3), (int)(*fp)(2, 3));
    fp = &sub;
    printf("fp = &sub:  fp(2, 3) = %d\n", (int)fp(2, 3));

    printf("\n--- 2. Returning a function pointer ---\n");
    printf("select_raw('+')(10, 4) = %d\n", (int)select_raw('+')(10, 4));
    printf("select_op('-')(10, 4)  = %d\n", (int)select_op('-')(10, 4));
    printf("select_op('+') == add? %s   (function pointers compare by address)\n",
           select_op('+') == add ? "yes" : "no");

    printf("\n--- 3. An array of function pointers ---\n");
    binop_fn *const ops[] = {add, sub}; /* a const table can live in flash */
    int32_t acc = 100;
    for (size_t i = 0; i < sizeof ops / sizeof ops[0]; i++) {
        acc = ops[i](acc, 10);
    }
    printf("100, then add 10, then sub 10: %d\n", (int)acc);

    printf("\n--- 4. Library callbacks: qsort and bsearch ---\n");
    int16_t v[] = {40, -3, 1200, 7, -500};
    qsort(v, 5, sizeof v[0], cmp_i16);
    printf("sorted: %d %d %d %d %d\n", v[0], v[1], v[2], v[3], v[4]);
    int16_t key = 7;
    const int16_t *hit = bsearch(&key, v, 5, sizeof v[0], cmp_i16);
    printf("bsearch for 7: found at index %td\n", hit != NULL ? hit - v : -1);

    printf("\n--- 5. NULL means \"no handler\" ---\n");
    void (*hook)(void) = NULL;
    /* Calling a NULL function pointer jumps to address 0: a crash on Linux,
     * and usually a HardFault on a Cortex-M. Always check first. */
    if (hook != NULL) {
        hook();
    }
    printf("hook is NULL, so it was not called\n");
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Declare, assign, call ---
 *   fp = add:   fp(2, 3) = 5, (*fp)(2, 3) = 5   (two spellings, same call)
 *   fp = &sub:  fp(2, 3) = -1
 *
 *   --- 2. Returning a function pointer ---
 *   select_raw('+')(10, 4) = 14
 *   select_op('-')(10, 4)  = 6
 *   select_op('+') == add? yes   (function pointers compare by address)
 *
 *   --- 3. An array of function pointers ---
 *   100, then add 10, then sub 10: 100
 *
 *   --- 4. Library callbacks: qsort and bsearch ---
 *   sorted: -500 -3 7 40 1200
 *   bsearch for 7: found at index 2
 *
 *   --- 5. NULL means "no handler" ---
 *   hook is NULL, so it was not called
 */
