#include "api.h"

int32_t negate(int32_t x) {
    /* TODO */
    return x;
}

int32_t twice(int32_t x) {
    /* TODO */
    return x;
}

void apply_in_place(int32_t *v, size_t n, unary_fn f) {
    /* TODO */
    (void)v;
    (void)n;
    (void)f;
}

unary_fn op_by_name(const char *name) {
    /* TODO */
    (void)name;
    return NULL;
}

int32_t compose(unary_fn f, unary_fn g, int32_t x) {
    /* TODO */
    (void)f;
    (void)g;
    return x;
}
