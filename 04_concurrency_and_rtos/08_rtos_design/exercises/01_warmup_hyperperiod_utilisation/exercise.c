#include "api.h"

uint64_t hyperperiod(const periodic_t *tasks, size_t n) {
    /* TODO */
    (void)tasks;
    (void)n;
    return 0;
}

uint32_t utilisation_ppm(const periodic_t *tasks, size_t n) {
    /* TODO */
    (void)tasks;
    (void)n;
    return 0;
}

/* n(2^(1/n) - 1) in ppm, rounded down, for n = 1..8; index 0 unused. Beyond 8, the bound is
 * close to ln 2 = 0.693147. */
static const uint32_t kBoundPpm[9] = {0, 1000000, 828427, 779763, 756828, 743491, 734772, 728626, 724061};

bool ll_test(const periodic_t *tasks, size_t n) {
    /* TODO */
    (void)tasks;
    (void)n;
    (void)kBoundPpm;
    return false;
}
