#include "api.h"

bool parse_header(const uint8_t *p, size_t avail, frame_hdr_t *out) {
    if (avail < FRAME_HDR_SIZE) {
        return false;
    }
    /* Decode from bytes: explicit byte order, any alignment, no aliasing. */
    out->type = (uint16_t)((p[0] << 8) | p[1]);
    out->length = (uint16_t)((p[2] << 8) | p[3]);
    out->seq = ((uint32_t)p[4] << 24) | ((uint32_t)p[5] << 16) | ((uint32_t)p[6] << 8) |
               (uint32_t)p[7];
    return true;
}
