#include "api.h"

bool is_pow2(uint32_t x) {
    (void)x;
    return false; /* TODO */
}

void swap_xor(uint32_t *a, uint32_t *b) {
    *a ^= *b; /* TODO: breaks when a == b */
    *b ^= *a;
    *a ^= *b;
}

int32_t sign_extend(uint32_t v, unsigned bits) {
    (void)v;
    (void)bits;
    return 0; /* TODO */
}

uint32_t round_up8(uint32_t x) {
    return x; /* TODO */
}
