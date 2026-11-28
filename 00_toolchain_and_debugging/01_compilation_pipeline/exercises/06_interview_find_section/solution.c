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

bool elf_find_section(const uint8_t *img, size_t len, const char *name, elf_section_t *out) {
    uint64_t shoff;
    uint16_t shnum, shstrndx;
    if (!section_table(img, len, &shoff, &shnum, &shstrndx)) {
        return false;
    }
    const uint8_t *strtab_hdr = img + shoff + (uint64_t)shstrndx * 64u;
    uint64_t str_off = le64(strtab_hdr + 24);
    uint64_t str_size = le64(strtab_hdr + 32);
    if (str_off > len || str_size > len - str_off) {
        return false;
    }
    const uint8_t *strtab = img + str_off;
    for (uint16_t i = 0; i < shnum; i++) {
        const uint8_t *sh = img + shoff + (uint64_t)i * 64u;
        uint32_t name_off = le32(sh);
        if (name_off >= str_size ||
            memchr(strtab + name_off, '\0', (size_t)(str_size - name_off)) == NULL) {
            return false; /* a malformed table: refuse rather than guess */
        }
        if (strcmp((const char *)strtab + name_off, name) == 0) {
            *out = (elf_section_t){
                .type = le32(sh + 4),
                .flags = le64(sh + 8),
                .addr = le64(sh + 16),
                .offset = le64(sh + 24),
                .size = le64(sh + 32),
            };
            return true;
        }
    }
    return false;
}
