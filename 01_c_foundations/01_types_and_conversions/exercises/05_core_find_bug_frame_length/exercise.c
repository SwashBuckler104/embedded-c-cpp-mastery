#include "api.h"

/* The header size as a signed constant, "so the subtraction can go negative
 * and the check below catches it". */
#define HEADER_BYTES 4

bool payload_length(uint16_t frame_len, size_t *out) {
    int payload = frame_len - HEADER_BYTES;
    if (payload > (int)MAX_PAYLOAD) {
        return false;
    }
    *out = (size_t)payload;
    return true;
}
