#include "api.h"

bool payload_length(uint16_t frame_len, size_t *out) {
    /* Bug was: frame_len promotes to int, so frame_len - 4 is negative for
     * short frames, passes the upper-bound check, and the cast to size_t turns
     * it into ~2^64. Check the lower bound first, then subtract. */
    if (frame_len < FRAME_HEADER) {
        return false;
    }
    size_t payload = (size_t)frame_len - FRAME_HEADER;
    if (payload > MAX_PAYLOAD) {
        return false;
    }
    *out = payload;
    return true;
}
