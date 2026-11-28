#include "api.h"

#define REGION_SIZE 0x00100000u /* 1 MB bit-band region */
#define ALIAS_SIZE 0x02000000u  /* 32 MB alias region */

static const uint32_t kRegion[2] = {0x20000000u, 0x40000000u};
static const uint32_t kAlias[2] = {0x22000000u, 0x42000000u};

bool bitband_alias(uint32_t word_addr, unsigned bit, uint32_t *alias) {
    if ((word_addr & 3u) != 0u || bit > 31u) {
        return false;
    }
    for (int r = 0; r < 2; r++) {
        if (word_addr - kRegion[r] < REGION_SIZE) {
            uint32_t byte_offset = word_addr - kRegion[r] + bit / 8u;
            *alias = kAlias[r] + byte_offset * 32u + (bit % 8u) * 4u;
            return true;
        }
    }
    return false;
}

bool bitband_target(uint32_t alias, uint32_t *word_addr, unsigned *bit) {
    if ((alias & 3u) != 0u) {
        return false;
    }
    for (int r = 0; r < 2; r++) {
        if (alias - kAlias[r] < ALIAS_SIZE) {
            uint32_t offset = alias - kAlias[r];
            uint32_t byte_offset = offset / 32u;
            unsigned bit_in_byte = (unsigned)((offset % 32u) / 4u);
            *word_addr = kRegion[r] + (byte_offset & ~3u);
            *bit = (unsigned)((byte_offset & 3u) * 8u) + bit_in_byte;
            return true;
        }
    }
    return false;
}
