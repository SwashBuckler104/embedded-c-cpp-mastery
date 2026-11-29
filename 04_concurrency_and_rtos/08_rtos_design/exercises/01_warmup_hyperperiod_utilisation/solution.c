#include "api.h"

static uint64_t gcd64(uint64_t a, uint64_t b) {
    while (b != 0) {
        const uint64_t r = a % b;
        a = b;
        b = r;
    }
    return a;
}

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

uint32_t utilisation_ppm(const periodic_t *tasks, size_t n) {
    uint64_t sum = 0;
    for (size_t i = 0; i < n; i++) {
        sum += ((uint64_t)tasks[i].c * 1000000u + tasks[i].t - 1u) / tasks[i].t;
    }
    return sum > UINT32_MAX ? UINT32_MAX : (uint32_t)sum;
}

static const uint32_t kBoundPpm[9] = {0, 1000000, 828427, 779763, 756828, 743491, 734772, 728626, 724061};

bool ll_test(const periodic_t *tasks, size_t n) {
    if (n == 0) {
        return true;
    }
    const uint32_t bound = n < 9 ? kBoundPpm[n] : 693147u; /* ln 2: below every finite-n bound */
    return utilisation_ppm(tasks, n) <= bound;
}
