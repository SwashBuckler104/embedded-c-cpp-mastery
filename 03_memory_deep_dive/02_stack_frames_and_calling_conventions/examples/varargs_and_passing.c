/*
 * varargs_and_passing.c - how arguments travel, and what that means in C
 *
 *  - A variadic function knows nothing about its arguments' types. The
 *    caller applies the default argument promotions (char and short -> int,
 *    float -> double), so va_arg must name the promoted type.
 *  - A struct passed by value is a copy: the callee changes only its copy,
 *    and a big struct costs a big copy (on the stack, or memcpy'd).
 *  - A struct returned by value comes back in registers if small (two
 *    registers on SysV x86-64 and AAPCS64, one word on AAPCS32), otherwise
 *    through a hidden pointer to memory the caller provides.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g varargs_and_passing.c -o varargs_and_passing && ./varargs_and_passing
 */
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>

static int sum_ints(int count, ...) {
    va_list ap;
    va_start(ap, count);
    int s = 0;
    for (int i = 0; i < count; i++) {
        /* char and short arguments arrive as int */
        s += va_arg(ap, int);
    }
    va_end(ap);
    return s;
}

static double mean(int count, ...) {
    va_list ap;
    va_start(ap, count);
    double s = 0.0;
    for (int i = 0; i < count; i++) {
        /* float arguments arrive as double */
        s += va_arg(ap, double);
    }
    va_end(ap);
    return count > 0 ? s / count : 0.0;
}

typedef struct {
    int32_t gain[16];
} config_t;

static int32_t modify_copy(config_t c) {
    /* changes the callee's copy only */
    c.gain[0] = 999;
    return c.gain[0];
}

static void modify_through_pointer(config_t *c) {
    c->gain[0] = 999;
}

typedef struct {
    int16_t x, y;
} point_t;

/* 4 bytes: returned in a register, no hidden pointer */
static point_t midpoint(point_t a, point_t b) {
    return (point_t){(int16_t)((a.x + b.x) / 2), (int16_t)((a.y + b.y) / 2)};
}

int main(void) {
    printf("--- 1. Variadic arguments are promoted ---\n");
    const char c = 3;
    const short s = 4;
    printf("sum_ints(3, c, s, 5) = %d  (c and s arrive as int)\n", sum_ints(3, c, s, 5));
    const float f = 1.5f;
    printf("mean(2, f, 2.5)      = %g  (f arrives as double)\n", mean(2, f, 2.5));

    printf("\n--- 2. A struct passed by value is a copy ---\n");
    config_t cfg = {{1}};
    printf("sizeof(config_t) = %zu  (copied on every by-value call)\n", sizeof(config_t));
    printf("modify_copy(cfg) returned %d\n", (int)modify_copy(cfg));
    printf("cfg.gain[0] = %d  (the caller's struct is unchanged)\n", (int)cfg.gain[0]);
    modify_through_pointer(&cfg);
    printf("cfg.gain[0] = %d  (after modify_through_pointer: no copy)\n", (int)cfg.gain[0]);

    printf("\n--- 3. A small struct comes back by value ---\n");
    const point_t m = midpoint((point_t){0, 10}, (point_t){4, 20});
    printf("midpoint of (0,10) and (4,20) = (%d,%d)\n", m.x, m.y);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Variadic arguments are promoted ---
 *   sum_ints(3, c, s, 5) = 12  (c and s arrive as int)
 *   mean(2, f, 2.5)      = 2  (f arrives as double)
 *
 *   --- 2. A struct passed by value is a copy ---
 *   sizeof(config_t) = 64  (copied on every by-value call)
 *   modify_copy(cfg) returned 999
 *   cfg.gain[0] = 1  (the caller's struct is unchanged)
 *   cfg.gain[0] = 999  (after modify_through_pointer: no copy)
 *
 *   --- 3. A small struct comes back by value ---
 *   midpoint of (0,10) and (4,20) = (2,15)
 */
