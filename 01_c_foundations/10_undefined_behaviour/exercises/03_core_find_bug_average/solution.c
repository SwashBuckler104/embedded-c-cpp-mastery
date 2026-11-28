#include "api.h"

int32_t avg_i32(int32_t a, int32_t b) {
    /* Widen before adding: the 33-bit sum fits easily in 64 bits, and the
     * quotient is back in int32_t range by construction. */
    return (int32_t)(((int64_t)a + (int64_t)b) / 2);
}
