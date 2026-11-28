#include "api.h"

const int16_t *find_max(const int16_t *begin, const int16_t *end) {
    if (begin == end) {
        return end;
    }
    const int16_t *best = begin;
    for (const int16_t *p = begin + 1; p != end; p++) {
        if (*p > *best) {
            best = p;
        }
    }
    return best;
}
