#ifndef AB_SLOT_API_H
#define AB_SLOT_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define IMG_MAGIC 0x31474D49u /* "IMG1" in little-endian byte order */
#define IMG_CONFIRMED 1u
#define MAX_TRIES 3u

typedef struct {
    uint32_t magic;
    uint32_t version;
    uint32_t size;
    uint32_t crc32;
    uint32_t flags;
} img_hdr_t;

bool image_valid(const uint8_t *slot, size_t slot_size);
int select_slot(const uint8_t *const slots[2], size_t slot_size, const uint8_t tries[2]);

/* Provided: CRC-32 as used by Ethernet and zlib (reflected, polynomial 0xEDB88320,
 * initial value and final XOR 0xFFFFFFFF). crc32_ieee("123456789", 9) == 0xCBF43926. */
static inline uint32_t crc32_ieee(const uint8_t *p, size_t n) {
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < n; i++) {
        crc ^= p[i];
        for (int b = 0; b < 8; b++) {
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
        }
    }
    return ~crc;
}
#endif
