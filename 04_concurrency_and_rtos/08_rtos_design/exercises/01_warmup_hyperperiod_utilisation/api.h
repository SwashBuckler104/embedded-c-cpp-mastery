#ifndef HYPER_API_H
#define HYPER_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t c, t; /* worst-case execution time and period, same unit */
} periodic_t;

/* Least common multiple of all periods: the schedule repeats after this long. 0 if n == 0, any
 * period is 0, or the result doesn't fit in 64 bits. */
uint64_t hyperperiod(const periodic_t *tasks, size_t n);

/* Total utilisation in parts per million, each task's C/T rounded UP (a safe over-estimate). */
uint32_t utilisation_ppm(const periodic_t *tasks, size_t n);

/* Liu & Layland test for rate-monotonic priorities: true if utilisation_ppm <= n(2^(1/n) - 1)
 * (in ppm, rounded down). Sufficient, not necessary. The bounds for n = 1..8 are given. */
bool ll_test(const periodic_t *tasks, size_t n);
#endif
