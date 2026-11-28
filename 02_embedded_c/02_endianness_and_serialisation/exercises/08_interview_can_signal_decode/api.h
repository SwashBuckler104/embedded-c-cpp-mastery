#ifndef CAN_SIGNAL_API_H
#define CAN_SIGNAL_API_H
#include <stdint.h>
uint64_t can_get_intel(const uint8_t data[8], unsigned start_bit, unsigned length);
uint64_t can_get_motorola(const uint8_t data[8], unsigned start_bit, unsigned length);
int64_t can_to_signed(uint64_t raw, unsigned length);
#endif
