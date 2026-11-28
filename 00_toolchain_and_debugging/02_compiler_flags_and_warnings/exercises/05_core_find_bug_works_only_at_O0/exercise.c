/* EMB-COMPILE-OPTIONS: -O2 */
#include <stdlib.h>

#include "api.h"

bool add_overflows(int32_t a, int32_t b) {
    return (b > 0 && a + b < a) || (b < 0 && a + b > a); /* "did it wrap?" */
}

bool negate_overflows(int32_t x) {
    return abs(x) < 0; /* "abs(INT32_MIN) is negative" */
}

bool doubling_overflows(int32_t x) {
    return (x * 2) / 2 != x; /* "the round trip changed it" */
}
