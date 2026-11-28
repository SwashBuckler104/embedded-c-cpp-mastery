#include "api.h"

bool ticks_elapsed(uint32_t now, uint32_t start, uint32_t timeout) {
    return now >= start + timeout; /* TODO: breaks at the 2^32 wrap */
}

bool tick_after(uint32_t a, uint32_t b) {
    return a > b; /* TODO */
}

uint32_t ticks_until(uint32_t now, uint32_t deadline) {
    return (deadline > now) ? deadline - now : 0u; /* TODO */
}
