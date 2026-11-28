/* EMB-COMPILE-OPTIONS: -O2 */
#include "api.h"

/* Bug was: each check performed the signed overflow first and inspected the
 * result afterwards. Signed overflow is UB, so the compiler assumes it can't
 * happen and folds every check to false. Compare with the limits first. */

bool add_overflows(int32_t a, int32_t b) {
    return b > 0 ? a > INT32_MAX - b : a < INT32_MIN - b;
}

bool negate_overflows(int32_t x) { return x == INT32_MIN; }

bool doubling_overflows(int32_t x) { return x > INT32_MAX / 2 || x < INT32_MIN / 2; }
