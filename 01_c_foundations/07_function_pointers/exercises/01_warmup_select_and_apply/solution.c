#include <string.h>

#include "api.h"

int32_t negate(int32_t x) { return x == INT32_MIN ? INT32_MAX : -x; }

int32_t twice(int32_t x) {
    if (x > INT32_MAX / 2) {
        return INT32_MAX;
    }
    if (x < INT32_MIN / 2) {
        return INT32_MIN;
    }
    return 2 * x;
}

void apply_in_place(int32_t *v, size_t n, unary_fn f) {
    if (f == NULL) {
        return;
    }
    for (size_t i = 0; i < n; i++) {
        v[i] = f(v[i]);
    }
}

unary_fn op_by_name(const char *name) {
    if (strcmp(name, "neg") == 0) {
        return negate;
    }
    if (strcmp(name, "twice") == 0) {
        return twice;
    }
    return NULL;
}

int32_t compose(unary_fn f, unary_fn g, int32_t x) {
    int32_t y = g != NULL ? g(x) : x;
    return f != NULL ? f(y) : y;
}
