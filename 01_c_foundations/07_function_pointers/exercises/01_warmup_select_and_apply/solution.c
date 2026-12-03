/*
 * Solution 01 - Pass, return and store function pointers
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef int32_t (*unary_fn)(int32_t);

/* ===================== SOLUTION ===================== */

int32_t negate(int32_t x) { return x == INT32_MIN ? INT32_MAX : -x; }

int32_t twice(int32_t x) {
    if (x > INT32_MAX / 2) {
        return INT32_MAX;
    }
    if (x < INT32_MIN / 2) {
        return INT32_MIN;
    }
    return 2 * x;
}

void apply_in_place(int32_t *v, size_t n, unary_fn f) {
    if (f == NULL) {
        return;
    }
    for (size_t i = 0; i < n; i++) {
        v[i] = f(v[i]);
    }
}

unary_fn op_by_name(const char *name) {
    if (strcmp(name, "neg") == 0) {
        return negate;
    }
    if (strcmp(name, "twice") == 0) {
        return twice;
    }
    return NULL;
}

int32_t compose(unary_fn f, unary_fn g, int32_t x) {
    int32_t y = g != NULL ? g(x) : x;
    return f != NULL ? f(y) : y;
}

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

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

static void test_primitives_saturate(void) {
    check_eq((uintmax_t)negate(5), (uintmax_t)(-5), __LINE__);
    check_eq((uintmax_t)negate(INT32_MIN), (uintmax_t)INT32_MAX, __LINE__);
    check_eq((uintmax_t)twice(21), 42, __LINE__);
    check_eq((uintmax_t)twice(-21), (uintmax_t)(-42), __LINE__);
    check_eq((uintmax_t)twice(INT32_MAX), (uintmax_t)INT32_MAX, __LINE__);
    check_eq((uintmax_t)twice(INT32_MIN), (uintmax_t)INT32_MIN, __LINE__);
    check_eq((uintmax_t)twice(1073741824), (uintmax_t)INT32_MAX, __LINE__);
}

static void test_apply(void) {
    int32_t v[] = {1, -2, 3};
    apply_in_place(v, 3, twice);
    check(v[0] == 2 && v[1] == -4 && v[2] == 6, __LINE__);
    apply_in_place(v, 3, NULL);
    check(v[0] == 2, __LINE__);
    apply_in_place(v, 3, negate);
    check(v[0] == -2 && v[1] == 4 && v[2] == -6, __LINE__);
}

static void test_lookup_by_name(void) {
    check(op_by_name("neg") == negate, __LINE__);
    check(op_by_name("twice") == twice, __LINE__);
    check(op_by_name("halve") == NULL, __LINE__);
    unary_fn f = op_by_name("twice");
    if (!check(f != NULL, __LINE__)) return;
    check_eq((uintmax_t)f(8), 16, __LINE__);
}

static void test_compose_with_identity(void) {
    check_eq((uintmax_t)compose(negate, twice, 5), (uintmax_t)(-10), __LINE__);
    check_eq((uintmax_t)compose(twice, negate, 5), (uintmax_t)(-10), __LINE__);
    check_eq((uintmax_t)compose(NULL, twice, 5), 10, __LINE__);
    check_eq((uintmax_t)compose(negate, NULL, 5), (uintmax_t)(-5), __LINE__);
    check_eq((uintmax_t)compose(NULL, NULL, 5), 5, __LINE__);
}

int main(void) {
    run("primitives saturate", test_primitives_saturate);
    run("apply", test_apply);
    run("lookup by name", test_lookup_by_name);
    run("compose with identity", test_compose_with_identity);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
