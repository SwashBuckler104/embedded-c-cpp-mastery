#include "api.h"

bool timed_out(uint32_t now, uint32_t start, uint32_t timeout_ms) {
    uint32_t deadline = start + timeout_ms;
    return now >= deadline;
}
