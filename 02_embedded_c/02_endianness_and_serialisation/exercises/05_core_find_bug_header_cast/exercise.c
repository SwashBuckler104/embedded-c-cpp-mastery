#include "api.h"

bool parse_header(const uint8_t *p, size_t avail, frame_hdr_t *out) {
    if (avail < FRAME_HDR_SIZE) {
        return false;
    }
    const frame_hdr_t *h = (const frame_hdr_t *)(const void *)p; /* "zero-copy" */
    out->type = h->type;
    out->length = h->length;
    out->seq = h->seq;
    return true;
}
