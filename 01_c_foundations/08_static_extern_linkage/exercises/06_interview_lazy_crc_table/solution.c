#include <stdbool.h>

#include "api.h"

static uint8_t s_table[256];
static bool s_built;
static uint32_t s_builds;

const uint8_t *crc8_table(void) {
    if (!s_built) {
        for (uint32_t i = 0; i < 256u; i++) {
            uint8_t crc = (uint8_t)i;
            for (int bit = 0; bit < 8; bit++) {
                if ((crc & 0x80u) != 0u) {
                    crc = (uint8_t)((unsigned)(crc << 1) ^ 0x07u);
                } else {
                    crc = (uint8_t)(crc << 1);
                }
            }
            s_table[i] = crc;
        }
        s_built = true;
        s_builds++;
    }
    return s_table;
}

uint32_t crc8_table_builds(void) { return s_builds; }

uint8_t crc8(const uint8_t *data, size_t len) {
    const uint8_t *t = crc8_table();
    uint8_t crc = 0;
    for (size_t i = 0; i < len; i++) {
        crc = t[crc ^ data[i]];
    }
    return crc;
}
