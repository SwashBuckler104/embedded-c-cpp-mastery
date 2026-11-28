#include <stdbool.h>
#include <string.h>

#include "api.h"

static uint16_t le16(const uint8_t *p) { return (uint16_t)(p[0] | (unsigned)p[1] << 8); }
static uint32_t le32(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}
static uint64_t le64(const uint8_t *p) { return (uint64_t)le32(p) | (uint64_t)le32(p + 4) << 32; }

/* The header checks from exercise 04, condensed: on success the section
 * header table [shoff, shoff + shnum * 64) is inside the image. */
static bool section_table(const uint8_t *img, size_t len, uint64_t *shoff, uint16_t *shnum,
                          uint16_t *shstrndx) {
    if (len < 64 || memcmp(img, "\x7F" "ELF", 4) != 0 || img[4] != 2 || img[5] != 1) {
        return false;
    }
    *shoff = le64(img + 40);
    *shnum = le16(img + 60);
    *shstrndx = le16(img + 62);
    return le16(img + 58) == 64 && *shoff <= len && (uint64_t)*shnum * 64u <= len - *shoff &&
           *shstrndx < *shnum;
}

const char *elf_section_name(const uint8_t *img, size_t len, uint16_t index) {
    uint64_t shoff;
    uint16_t shnum, shstrndx;
    if (!section_table(img, len, &shoff, &shnum, &shstrndx) || index >= shnum) {
        return NULL;
    }
    const uint8_t *strtab_hdr = img + shoff + (uint64_t)shstrndx * 64u;
    const uint8_t *sec_hdr = img + shoff + (uint64_t)index * 64u;
    uint64_t strtab_off = le64(strtab_hdr + 24);
    uint32_t name_off = le32(sec_hdr + 0);
    return (const char *)(img + strtab_off + name_off);
}
