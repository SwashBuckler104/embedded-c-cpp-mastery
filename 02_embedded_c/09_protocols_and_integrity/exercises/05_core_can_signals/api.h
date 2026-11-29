#ifndef CAN_SIGNALS_API_H
#define CAN_SIGNALS_API_H
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint8_t start;
    uint8_t length;
    bool big_endian;
    bool is_signed;
} can_signal_t;

int64_t can_get(const uint8_t data[8], const can_signal_t *s);
void can_set(uint8_t data[8], const can_signal_t *s, int64_t value);
#endif
