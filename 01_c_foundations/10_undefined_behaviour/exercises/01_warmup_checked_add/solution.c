#include "api.h"

bool add_i32_checked(int32_t a, int32_t b, int32_t *out) {
    if ((b > 0 && a > INT32_MAX - b) || (b < 0 && a < INT32_MIN - b)) {
        return false;
    }
    *out = a + b;
    return true;
}

bool sub_i32_checked(int32_t a, int32_t b, int32_t *out) {
    if ((b < 0 && a > INT32_MAX + b) || (b > 0 && a < INT32_MIN + b)) {
        return false;
    }
    *out = a - b;
    return true;
}
