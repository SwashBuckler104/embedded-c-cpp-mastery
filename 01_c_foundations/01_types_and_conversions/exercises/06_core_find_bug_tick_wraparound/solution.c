#include "api.h"

bool timed_out(uint32_t now, uint32_t start, uint32_t timeout_ms) {
    /* Bug was: comparing absolute ticks. start + timeout wraps to a small
     * deadline (instant timeout), and a now that wrapped past 0 compares
     * below an unwrapped deadline (never times out). Elapsed time computed
     * modulo 2^32 is correct across the wrap. */
    uint32_t elapsed = now - start;
    return elapsed >= timeout_ms;
}
