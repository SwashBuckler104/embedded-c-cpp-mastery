#include <stdint.h>
#include <string.h>

#include "api.h"

static int hex_value(char c) {
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    return -1;
}

nmea_status_t nmea_check(const char *s, size_t *payload_len) {
    if (s[0] != '$') {
        return NMEA_NO_START;
    }
    uint8_t sum = 0;
    const char *p = s + 1;
    while (*p != '*' && *p != '\0') {
        sum ^= (uint8_t)*p++;
    }
    if (*p == '\0' || p[1] == '\0' || p[2] == '\0') {
        return NMEA_NO_CHECKSUM; /* short-circuit: never reads past '\0' */
    }
    int hi = hex_value(p[1]);
    int lo = hex_value(p[2]);
    const char *rest = p + 3;
    if (hi < 0 || lo < 0 ||
        !(strcmp(rest, "") == 0 || strcmp(rest, "\n") == 0 || strcmp(rest, "\r\n") == 0)) {
        return NMEA_BAD_HEX;
    }
    if (sum != (uint8_t)(hi << 4 | lo)) {
        return NMEA_MISMATCH;
    }
    if (payload_len != NULL) {
        *payload_len = (size_t)(p - (s + 1));
    }
    return NMEA_OK;
}
