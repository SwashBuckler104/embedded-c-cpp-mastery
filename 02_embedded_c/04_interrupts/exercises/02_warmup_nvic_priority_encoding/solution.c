#include "api.h"

static void split(uint32_t prigroup, uint32_t bits, uint32_t *pre_bits, uint32_t *sub_bits) {
    uint32_t g = prigroup & 7u;
    *pre_bits = (7u - g) > bits ? bits : 7u - g;
    *sub_bits = (g + bits) < 7u ? 0u : g + bits - 7u;
}

uint32_t nvic_encode(uint32_t prigroup, uint32_t preempt, uint32_t sub, uint32_t bits) {
    uint32_t pre_bits, sub_bits;
    split(prigroup, bits, &pre_bits, &sub_bits);
    return ((preempt & ((1u << pre_bits) - 1u)) << sub_bits) | (sub & ((1u << sub_bits) - 1u));
}

void nvic_decode(uint32_t priority, uint32_t prigroup, uint32_t bits, uint32_t *preempt,
                 uint32_t *sub) {
    uint32_t pre_bits, sub_bits;
    split(prigroup, bits, &pre_bits, &sub_bits);
    *preempt = (priority >> sub_bits) & ((1u << pre_bits) - 1u);
    *sub = priority & ((1u << sub_bits) - 1u);
}

uint8_t nvic_ipr_byte(uint32_t priority, uint32_t bits) {
    return (uint8_t)((priority << (8u - bits)) & 0xFFu);
}
