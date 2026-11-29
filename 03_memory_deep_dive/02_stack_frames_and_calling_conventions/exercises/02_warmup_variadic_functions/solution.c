#include <stdarg.h>

#include "api.h"

int max_of(int count, ...) {
    va_list ap;
    va_start(ap, count);
    int best = va_arg(ap, int);
    for (int i = 1; i < count; i++) {
        const int v = va_arg(ap, int);
        if (v > best) {
            best = v;
        }
    }
    va_end(ap);
    return best;
}

long sum_until_zero(int first, ...) {
    long sum = 0;
    if (first == 0) {
        return 0;
    }
    sum += first;
    va_list ap;
    va_start(ap, first);
    for (int v = va_arg(ap, int); v != 0; v = va_arg(ap, int)) {
        sum += v;
    }
    va_end(ap);
    return sum;
}

double mean_of(int count, ...) {
    if (count <= 0) {
        return 0.0;
    }
    va_list ap;
    va_start(ap, count);
    double sum = 0.0;
    for (int i = 0; i < count; i++) {
        sum += va_arg(ap, double); /* a float argument was promoted to double by the caller */
    }
    va_end(ap);
    return sum / count;
}

void min_max(int *min, int *max, int count, ...) {
    va_list ap, ap2;
    va_start(ap, count);
    va_copy(ap2, ap);
    int lo = va_arg(ap, int);
    for (int i = 1; i < count; i++) {
        const int v = va_arg(ap, int);
        lo = v < lo ? v : lo;
    }
    va_end(ap);
    int hi = va_arg(ap2, int);
    for (int i = 1; i < count; i++) {
        const int v = va_arg(ap2, int);
        hi = v > hi ? v : hi;
    }
    va_end(ap2);
    *min = lo;
    *max = hi;
}
