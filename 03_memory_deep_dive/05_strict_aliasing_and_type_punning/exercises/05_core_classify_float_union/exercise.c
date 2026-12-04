/*
 * Exercise 05 - core (20 min) - Decompose and classify an IEEE-754 float with a union
 *
 * Reading another union member than the one last written is defined in C (the bytes are
 * reinterpreted). That makes a union the idiomatic C tool for picking a float apart:
 *
 *      binary32:  [ s | eeeeeeee | mmmmmmmmmmmmmmmmmmmmmmm ]
 *                  31   30..23          22..0
 *      value = (-1)^s * 1.m * 2^(e - 127)   for 0 < e < 255 (normal)
 *              (-1)^s * 0.m * 2^(-126)       for e == 0, m != 0 (subnormal)
 *      e == 0, m == 0: zero    e == 255, m == 0: infinity    e == 255, m != 0: NaN
 *
 *     typedef enum { F32_ZERO, F32_SUBNORMAL, F32_NORMAL, F32_INFINITE, F32_NAN } f32_class_t;
 *     typedef struct { unsigned sign; int exponent; uint32_t mantissa; } f32_parts_t;
 *
 *     // Unbiased exponent (e - 127) for normals, -126 for subnormals and zeros, 128 for inf/NaN.
 *     // mantissa = the raw 23-bit field.
 *     f32_parts_t f32_decompose(float f);
 *     f32_class_t f32_classify(float f);
 *
 * RULES
 *   - Use a union { float f; uint32_t u; }. No pointer casts.
 *   - No <math.h> classification functions (the checks compare against them).
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise -lm && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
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

/* ===================== YOUR CODE ===================== */

f32_parts_t f32_decompose(float f) {
    (void)f;
    f32_parts_t p = {0, 0, 0};
    return p; /* TODO */
}

f32_class_t f32_classify(float f) {
    (void)f;
    return F32_NORMAL; /* TODO */
}

/* ============ CHECKS (no need to edit below) ============ */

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

/*
 * HINTS (read one at a time)
 *
 * 1. sign = u >> 31; e = (u >> 23) & 0xFF; m = u & 0x7FFFFF;
 *
 * 2. Classify on (e, m) exactly as in the diagram.
 *
 * 3. This union trick is undefined in C++. The same code in a .cpp file must use memcpy or
 *    std::bit_cast (exercise 06).
 */
