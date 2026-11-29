#include "api.h"

int64_t can_get(const uint8_t data[8], const can_signal_t *s) {
    /* TODO: this only handles byte-aligned Intel signals of 8 bits */
    return data[s->start / 8u];
}

void can_set(uint8_t data[8], const can_signal_t *s, int64_t value) {
    /* TODO */
    data[s->start / 8u] = (uint8_t)value;
}
