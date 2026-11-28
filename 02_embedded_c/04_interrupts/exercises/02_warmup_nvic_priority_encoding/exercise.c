#include "api.h"

uint32_t nvic_encode(uint32_t prigroup, uint32_t preempt, uint32_t sub, uint32_t bits) {
    /* TODO */
    (void)prigroup;
    (void)sub;
    (void)bits;
    return preempt;
}

void nvic_decode(uint32_t priority, uint32_t prigroup, uint32_t bits, uint32_t *preempt,
                 uint32_t *sub) {
    /* TODO */
    (void)prigroup;
    (void)bits;
    *preempt = priority;
    *sub = 0;
}

uint8_t nvic_ipr_byte(uint32_t priority, uint32_t bits) {
    /* TODO */
    (void)bits;
    return (uint8_t)priority;
}
