#include "api.h"

int can_arbitration_winner(const can_hdr_t *f, size_t n) {
    /* TODO: lowest ID, ignoring frame types */
    int best = -1;
    for (size_t i = 0; i < n; i++) {
        if (best < 0 || f[i].id < f[best].id) {
            best = (int)i;
        }
    }
    return best;
}

bool can_filter_for(const uint32_t *ids, size_t n, unsigned id_bits, uint32_t *filter, uint32_t *mask) {
    /* TODO */
    (void)id_bits;
    if (n == 0u) {
        return false;
    }
    *filter = ids[0];
    *mask = 0xFFFFFFFFu;
    return true;
}

uint32_t can_filter_count(uint32_t mask, unsigned id_bits) {
    /* TODO */
    (void)mask;
    (void)id_bits;
    return 1;
}
