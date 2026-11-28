#include "api.h"

void reverse_i32(int32_t *a, size_t n) {
    if (n < 2) {
        return; /* also avoids forming a - 1 when n == 0 */
    }
    int32_t *lo = a;
    int32_t *hi = a + n - 1;
    while (lo < hi) {
        const int32_t tmp = *lo;
        *lo++ = *hi;
        *hi-- = tmp;
    }
}
