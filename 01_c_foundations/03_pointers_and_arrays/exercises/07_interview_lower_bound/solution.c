#include "api.h"

const int32_t *lower_bound_i32(const int32_t *first, const int32_t *last, int32_t key) {
    const int32_t *lo = first;
    const int32_t *hi = last;
    while (lo < hi) {
        const int32_t *mid = lo + (hi - lo) / 2;
        if (*mid < key) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    return lo;
}
