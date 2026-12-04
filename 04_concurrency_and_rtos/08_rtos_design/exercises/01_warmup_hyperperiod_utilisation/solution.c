/*
 * Solution 01 - Hyperperiod, utilisation and the Liu & Layland test
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    uint32_t c, t; /* worst-case execution time and period, same unit */
} periodic_t;

/* ===================== SOLUTION ===================== */

static uint64_t gcd64(uint64_t a, uint64_t b) {
    while (b != 0) {
        const uint64_t r = a % b;
        a = b;
        b = r;
    }
    return a;
}

/* Least common multiple of all periods: the schedule repeats after this long. 0 if n == 0, any
 * period is 0, or the result doesn't fit in 64 bits. */
uint64_t hyperperiod(const periodic_t *tasks, size_t n) {
    if (n == 0) {
        return 0;
    }
    uint64_t l = 1;
    for (size_t i = 0; i < n; i++) {
        const uint64_t t = tasks[i].t;
        if (t == 0) {
            return 0;
        }
        /* lcm(l, t) = l / gcd * t; divide first, and check the multiply for overflow */
        const uint64_t q = l / gcd64(l, t);
        if (q > UINT64_MAX / t) {
            return 0;
        }
        l = q * t;
    }
    return l;
}

/* Total utilisation in parts per million, each task's C/T rounded UP (a safe over-estimate). */
uint32_t utilisation_ppm(const periodic_t *tasks, size_t n) {
    uint64_t sum = 0;
    for (size_t i = 0; i < n; i++) {
        sum += ((uint64_t)tasks[i].c * 1000000u + tasks[i].t - 1u) / tasks[i].t;
    }
    return sum > UINT32_MAX ? UINT32_MAX : (uint32_t)sum;
}

static const uint32_t kBoundPpm[9] = {
    0, 1000000, 828427, 779763, 756828, 743491, 734772, 728626, 724061,
};

/* Liu & Layland test for rate-monotonic priorities: true if utilisation_ppm <= n(2^(1/n) - 1)
 * (in ppm, rounded down). Sufficient, not necessary. The bounds for n = 1..8 are given. */
bool ll_test(const periodic_t *tasks, size_t n) {
    if (n == 0) {
        return true;
    }
    const uint32_t bound = n < 9 ? kBoundPpm[n] : 693147u; /* ln 2: below every finite-n bound */
    return utilisation_ppm(tasks, n) <= bound;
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

static void test_hyperperiod_of_typical_rates(void) {
    /* 1 kHz, 400 Hz, 50 Hz, 20 Hz in microseconds */
    const periodic_t set[] = {{100, 1000}, {300, 2500}, {2000, 20000}, {5000, 50000}};
    check_eq((uintmax_t)hyperperiod(set, 4), 100000u, __LINE__);
    const periodic_t coprime[] = {{1, 7}, {1, 11}, {1, 13}};
    check_eq((uintmax_t)hyperperiod(coprime, 3), 1001u, __LINE__);
    const periodic_t one[] = {{1, 42}};
    check_eq((uintmax_t)hyperperiod(one, 1), 42u, __LINE__);
}

static void test_hyperperiod_edge_cases(void) {
    check_eq((uintmax_t)hyperperiod(NULL, 0), 0u, __LINE__);
    const periodic_t zero[] = {{1, 10}, {1, 0}};
    check_eq((uintmax_t)hyperperiod(zero, 2), 0u, __LINE__);
    /* three primes just below 2^32: their product overflows 64 bits */
    const periodic_t big[] = {{1, 4294967291u}, {1, 4294967279u}, {1, 4294967231u}};
    check_eq((uintmax_t)hyperperiod(big, 3), 0u, __LINE__);
    const periodic_t two_big[] = {{1, 4294967291u}, {1, 4294967279u}};
    check_eq((uintmax_t)hyperperiod(two_big, 2), (uintmax_t)((uint64_t)4294967291u * 4294967279u),
             __LINE__);
}

static void test_utilisation_rounds_up(void) {
    const periodic_t set[] = {{1, 3}, {1, 3}, {1, 3}};
    /* 333334 x 3: never under-estimates */
    check_eq((uintmax_t)utilisation_ppm(set, 3), 1000002u, __LINE__);
    const periodic_t exact[] = {{1, 4}, {2, 8}};
    check_eq((uintmax_t)utilisation_ppm(exact, 2), 500000u, __LINE__);
    check_eq((uintmax_t)utilisation_ppm(NULL, 0), 0u, __LINE__);
}

static void test_liu_layland(void) {
    const periodic_t ok3[] = {{1, 4}, {1, 5}, {2, 10}}; /* 0.65 <= 0.7798 */
    check(ll_test(ok3, 3), __LINE__);
    const periodic_t over3[] = {{1, 4}, {2, 6}, {3, 12}}; /* 0.8333 > 0.7798, yet RTA passes */
    check(!ll_test(over3, 3), __LINE__);
    const periodic_t full1[] = {{10, 10}};
    check(ll_test(full1, 1), __LINE__);
    const periodic_t two[] = {{4, 10}, {6, 14}}; /* 0.4 + 0.428572 = 0.828572 > 0.828427 */
    check(!ll_test(two, 2), __LINE__);
    periodic_t many[10];
    for (int i = 0; i < 10; i++) {
        many[i] = (periodic_t){69, 1000}; /* 0.69 total: under ln 2 */
    }
    check(ll_test(many, 10), __LINE__);
}

int main(void) {
    run("hyperperiod of typical rates", test_hyperperiod_of_typical_rates);
    run("hyperperiod edge cases", test_hyperperiod_edge_cases);
    run("utilisation rounds up", test_utilisation_rounds_up);
    run("liu layland", test_liu_layland);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
