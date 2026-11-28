#include "api.h"

bool parse_i32(const char *s, int32_t *out) {
    bool negative = false;
    if (*s == '+' || *s == '-') {
        negative = (*s == '-');
        s++;
    }
    if (*s == '\0') {
        return false; /* empty, or a lone sign */
    }
    /* Accumulate the magnitude in uint32_t; the limit depends on the sign
     * because |INT32_MIN| = INT32_MAX + 1. Unsigned math cannot hit UB. */
    const uint32_t limit = negative ? 2147483648u : 2147483647u;
    uint32_t acc = 0;
    for (; *s != '\0'; s++) {
        if (*s < '0' || *s > '9') {
            return false;
        }
        const uint32_t d = (uint32_t)(*s - '0');
        if (acc > (limit - d) / 10u) {
            return false; /* acc * 10 + d would exceed the limit */
        }
        acc = acc * 10u + d;
    }
    if (negative) {
        /* -(int32_t)acc would overflow for 2147483648; go via the identity
         * -x == -(x - 1) - 1 which stays in range. */
        *out = (acc == 0u) ? 0 : -(int32_t)(acc - 1u) - 1;
    } else {
        *out = (int32_t)acc;
    }
    return true;
}
