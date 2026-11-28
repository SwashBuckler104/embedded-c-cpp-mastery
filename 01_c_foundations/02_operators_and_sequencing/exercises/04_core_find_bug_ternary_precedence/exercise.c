#include "api.h"

size_t frame_length(size_t payload_len, uint8_t flags) {
    return FRAME_HEADER + payload_len + (flags & FLAG_HAS_CRC) ? 2u : 0u;
}
