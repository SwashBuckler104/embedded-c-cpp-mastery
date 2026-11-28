#include "api.h"

uint64_t can_get_intel(const uint8_t data[8], unsigned start_bit, unsigned length) {
    (void)data;
    (void)start_bit;
    (void)length;
    return 0; /* TODO */
}

uint64_t can_get_motorola(const uint8_t data[8], unsigned start_bit, unsigned length) {
    (void)data;
    (void)start_bit;
    (void)length;
    return 0; /* TODO */
}

int64_t can_to_signed(uint64_t raw, unsigned length) {
    (void)raw;
    (void)length;
    return 0; /* TODO */
}
