#ifndef NVIC_PRIO_API_H
#define NVIC_PRIO_API_H
#include <stdint.h>
uint32_t nvic_encode(uint32_t prigroup, uint32_t preempt, uint32_t sub, uint32_t bits);
void nvic_decode(uint32_t priority, uint32_t prigroup, uint32_t bits, uint32_t *preempt,
                 uint32_t *sub);
uint8_t nvic_ipr_byte(uint32_t priority, uint32_t bits);
#endif
