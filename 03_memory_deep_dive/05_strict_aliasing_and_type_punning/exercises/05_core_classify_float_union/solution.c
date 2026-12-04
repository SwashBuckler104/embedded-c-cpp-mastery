/*
 * Solution 05 - Decompose and classify an IEEE-754 float with a union
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution -lm && ./solution
 */

#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>

/* EMB-EXTRA-FLAGS: -lm */

typedef enum { F32_ZERO, F32_SUBNORMAL, F32_NORMAL, F32_INFINITE, F32_NAN } f32_class_t;
typedef struct {
    unsigned sign;
    int exponent;
    uint32_t mantissa;
} f32_parts_t;

/* ===================== SOLUTION ===================== */

typedef union {
    float f;
    uint32_t u;
} f32_view_t;

static uint32_t raw_bits(float f) {
    f32_view_t v;
    v.f = f;
    return v.u; /* defined in C: reinterprets the object representation */
}

f32_parts_t f32_decompose(float f) {
    const uint32_t u = raw_bits(f);
    const uint32_t e = (u >> 23) & 0xFFu;
    f32_parts_t p;
    p.sign = (unsigned)(u >> 31);
    p.mantissa = u & 0x7FFFFFu;
    if (e == 0u) {
        p.exponent = -126;
    } else if (e == 0xFFu) {
        p.exponent = 128;
    } else {
        p.exponent = (int)e - 127;
    }
    return p;
}

f32_class_t f32_classify(float f) {
    const uint32_t u = raw_bits(f);
    const uint32_t e = (u >> 23) & 0xFFu;
    const uint32_t m = u & 0x7FFFFFu;
    if (e == 0u) {
        return (m == 0u) ? F32_ZERO : F32_SUBNORMAL;
    }
    if (e == 0xFFu) {
        return (m == 0u) ? F32_INFINITE : F32_NAN;
    }
    return F32_NORMAL;
}

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static f32_class_t ref(float f) {
    switch (fpclassify(f)) {
        case FP_ZERO: return F32_ZERO;
        case FP_SUBNORMAL: return F32_SUBNORMAL;
        case FP_INFINITE: return F32_INFINITE;
        case FP_NAN: return F32_NAN;
        default: return F32_NORMAL;
    }
}

static void test_decompose_known_values(void) {
    f32_parts_t p = f32_decompose(-6.0f); /* -1.5 * 2^2 */
    check_eq((uintmax_t)p.sign, 1, __LINE__);
    check_eq((uintmax_t)p.exponent, 2, __LINE__);
    check_eq((uintmax_t)p.mantissa, 0x400000u, __LINE__);
    p = f32_decompose(1.0f);
    check_eq((uintmax_t)p.exponent, 0, __LINE__);
    check_eq((uintmax_t)p.mantissa, 0, __LINE__);
    p = f32_decompose(FLT_TRUE_MIN); /* smallest subnormal */
    check_eq((uintmax_t)p.exponent, (uintmax_t)(-126), __LINE__);
    check_eq((uintmax_t)p.mantissa, 1, __LINE__);
}

static void test_classify_matches_math_h(void) {
    const float vals[] = {0.0f, -0.0f, 1.0f, -FLT_MAX, FLT_MIN, FLT_MIN / 2.0f, FLT_TRUE_MIN,
                          INFINITY, -INFINITY, NAN, 3.14159f};
    for (size_t i = 0; i < sizeof vals / sizeof vals[0]; i++) {
        check_eq((uintmax_t)f32_classify(vals[i]), (uintmax_t)ref(vals[i]), __LINE__);
    }
}

int main(void) {
    run("decompose known values", test_decompose_known_values);
    run("classify matches math h", test_classify_matches_math_h);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
