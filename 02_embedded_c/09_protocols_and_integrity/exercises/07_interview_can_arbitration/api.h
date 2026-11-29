#ifndef CAN_ARBITRATION_API_H
#define CAN_ARBITRATION_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t id;
    bool extended;
    bool remote;
} can_hdr_t;

int can_arbitration_winner(const can_hdr_t *f, size_t n);
bool can_filter_for(const uint32_t *ids, size_t n, unsigned id_bits, uint32_t *filter, uint32_t *mask);
uint32_t can_filter_count(uint32_t mask, unsigned id_bits);
#endif
