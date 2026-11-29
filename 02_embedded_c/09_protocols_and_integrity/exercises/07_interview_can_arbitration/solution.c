#include "api.h"

/* The arbitration bits, left-aligned in 32 bits: a smaller value wins. */
static uint32_t arbitration_bits(const can_hdr_t *h) {
    const uint32_t rtr = h->remote ? 1u : 0u;
    if (!h->extended) {
        const uint32_t bits = (h->id & 0x7FFu) << 2 | rtr << 1 | 0u; /* ID, RTR, IDE=0 */
        return bits << (32 - 13);
    }
    const uint32_t base = (h->id >> 18) & 0x7FFu;
    const uint32_t ext = h->id & 0x3FFFFu;
    return base << 21 | 1u << 20 | 1u << 19 | ext << 1 | rtr; /* ID28..18, SRR, IDE, ID17..0, RTR */
}

int can_arbitration_winner(const can_hdr_t *f, size_t n) {
    int best = -1;
    uint32_t best_bits = 0;
    for (size_t i = 0; i < n; i++) {
        const uint32_t b = arbitration_bits(&f[i]);
        if (best < 0 || b < best_bits) {
            best = (int)i;
            best_bits = b;
        }
    }
    return best;
}

bool can_filter_for(const uint32_t *ids, size_t n, unsigned id_bits, uint32_t *filter, uint32_t *mask) {
    if (n == 0u || id_bits == 0u || id_bits > 31u) {
        return false;
    }
    const uint32_t all = (1u << id_bits) - 1u;
    uint32_t agree = all;
    for (size_t i = 1; i < n; i++) {
        agree &= ~(ids[0] ^ ids[i]);
    }
    *mask = agree;
    *filter = ids[0] & agree;
    return true;
}

uint32_t can_filter_count(uint32_t mask, unsigned id_bits) {
    const uint32_t all = (1u << id_bits) - 1u;
    unsigned free_bits = 0;
    for (unsigned b = 0; b < id_bits; b++) {
        if (((mask & all) >> b & 1u) == 0u) {
            free_bits++;
        }
    }
    return 1u << free_bits;
}
