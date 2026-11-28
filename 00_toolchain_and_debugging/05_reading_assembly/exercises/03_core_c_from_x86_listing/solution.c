#include "api.h"

/* Round up to the next power of two (0 and values above 2^31 give 0). */
uint32_t mystery_a(uint32_t x) {
    x--;
    x |= x >> 1;
    x |= x >> 2;
    x |= x >> 4;
    x |= x >> 8;
    x |= x >> 16;
    return x + 1;
}

/* Count samples whose magnitude exceeds limit. */
size_t mystery_b(const int16_t *v, size_t n, int16_t limit) {
    size_t count = 0;
    for (size_t i = 0; i < n; i++) {
        int32_t a = v[i] < 0 ? -(int32_t)v[i] : v[i]; /* in int: no INT16_MIN trouble */
        if (a > limit) {
            count++;
        }
    }
    return count;
}
