#include "telemetry/telemetry.h"

#include <string.h>

#ifdef TELEMETRY_WITH_CRC
/* CRC-8, polynomial 0x07, MSB first. */
static uint8_t crc8(const uint8_t *p, size_t n) {
    unsigned c = 0;
    for (size_t i = 0; i < n; i++) {
        c ^= p[i];
        for (int b = 0; b < 8; b++) {
            if (c & 0x80u) {
                c = ((c << 1) ^ 0x07u) & 0xFFu;
            } else {
                c = (c << 1) & 0xFFu;
            }
        }
    }
    return (uint8_t)c;
}
#endif

size_t telemetry_encode(uint8_t id, const uint8_t *payload, uint8_t len, uint8_t *out, size_t cap) {
#ifdef TELEMETRY_WITH_CRC
    size_t need = (size_t)len + 3u;
#else
    size_t need = (size_t)len + 2u;
#endif
    if (cap < need) {
        return 0;
    }
    out[0] = id;
    out[1] = len;
    memcpy(out + 2, payload, len);
#ifdef TELEMETRY_WITH_CRC
    out[2 + len] = crc8(out, (size_t)len + 2u);
#endif
    return need;
}
