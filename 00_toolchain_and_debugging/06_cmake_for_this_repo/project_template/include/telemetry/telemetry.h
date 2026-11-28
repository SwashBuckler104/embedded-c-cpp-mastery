#ifndef TELEMETRY_TELEMETRY_H
#define TELEMETRY_TELEMETRY_H
#include <stddef.h>
#include <stdint.h>

/* Encode a frame [id][len][payload...][crc8 if TELEMETRY_WITH_CRC]. Returns the
 * number of bytes written, or 0 if it doesn't fit. */
size_t telemetry_encode(uint8_t id, const uint8_t *payload, uint8_t len, uint8_t *out, size_t cap);

#endif
