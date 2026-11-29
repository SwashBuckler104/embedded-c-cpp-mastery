/*
 * How arguments travel, and what that implies in C.
 *
 *  - A variadic function knows nothing about its arguments' types. The
 *    caller applies the default argument promotions (char and short -> int,
 *    float -> double), so va_arg must name the promoted type.
 *  - A struct passed by value is a copy: the callee changes only its copy,
 *    and a big struct costs a big copy (on the stack, or memcpy'd).
 *  - A struct returned by value comes back in registers if small (two
 *    registers on SysV x86-64 and AAPCS64, one word on AAPCS32), otherwise
 *    through a hidden pointer to caller-provided memory.
 */
#include <stdarg.h>
#include <stdint.h>

#include "emb_test.h"

static int sum_ints(int count, ...) {
    va_list ap;
    va_start(ap, count);
    int s = 0;
    for (int i = 0; i < count; i++) {
        s += va_arg(ap, int); /* char and short arguments arrive as int */
    }
    va_end(ap);
    return s;
}

static double mean(int count, ...) {
    va_list ap;
    va_start(ap, count);
    double s = 0.0;
    for (int i = 0; i < count; i++) {
        s += va_arg(ap, double); /* float arguments arrive as double */
    }
    va_end(ap);
    return count > 0 ? s / count : 0.0;
}

typedef struct {
    int32_t gain[16];
} config_t;

static int32_t modify_copy(config_t c) {
    c.gain[0] = 999; /* changes the callee's copy only */
    return c.gain[0];
}

static void modify_through_pointer(config_t *c) { c->gain[0] = 999; }

typedef struct {
    int16_t x, y;
} point_t;

static point_t midpoint(point_t a, point_t b) {
    return (point_t){(int16_t)((a.x + b.x) / 2), (int16_t)((a.y + b.y) / 2)};
}

TEST(variadic_promotions) {
    const char c = 3;
    const short s = 4;
    CHECK_EQ(sum_ints(3, c, s, 5), 12);
    const float f = 1.5f;
    CHECK_NEAR(mean(2, f, 2.5), 2.0, 1e-12);
}

TEST(structs_by_value_are_copies) {
    config_t cfg = {{1}};
    CHECK_EQ(modify_copy(cfg), 999);
    CHECK_EQ(cfg.gain[0], 1);
    modify_through_pointer(&cfg);
    CHECK_EQ(cfg.gain[0], 999);
    const point_t m = midpoint((point_t){0, 10}, (point_t){4, 20});
    CHECK_EQ(m.x, 2);
    CHECK_EQ(m.y, 15);
}
