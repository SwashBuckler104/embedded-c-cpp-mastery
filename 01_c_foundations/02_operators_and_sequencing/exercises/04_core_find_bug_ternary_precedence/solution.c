#include "api.h"

size_t frame_length(size_t payload_len, uint8_t flags) {
    /* Bug was: ?: binds looser than +, so the whole sum was the condition and
     * the function returned 2 or 0. Name the optional part instead. */
    size_t crc_len = (flags & FLAG_HAS_CRC) ? 2u : 0u;
    return FRAME_HEADER + payload_len + crc_len;
}
