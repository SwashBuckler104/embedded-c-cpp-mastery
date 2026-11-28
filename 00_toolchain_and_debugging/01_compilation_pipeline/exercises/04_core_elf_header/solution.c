#include <stdbool.h>

#include "api.h"

static uint16_t le16(const uint8_t *p) { return (uint16_t)(p[0] | (unsigned)p[1] << 8); }
static uint32_t le32(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}
static uint64_t le64(const uint8_t *p) { return (uint64_t)le32(p) | (uint64_t)le32(p + 4) << 32; }

/* [off, off + count * entsize) inside [0, len), without overflow. */
static bool table_fits(uint64_t off, uint16_t count, uint16_t entsize, size_t len) {
    uint64_t bytes = (uint64_t)count * entsize; /* at most 65535^2: no overflow */
    return off <= len && bytes <= (uint64_t)len - off;
}

elf_status_t elf_parse_header(const uint8_t *img, size_t len, elf_info_t *out) {
    if (len < 64) {
        return ELF_TOO_SHORT;
    }
    if (img[0] != 0x7F || img[1] != 'E' || img[2] != 'L' || img[3] != 'F') {
        return ELF_BAD_MAGIC;
    }
    if (img[4] != 2) {
        return ELF_NOT_64;
    }
    if (img[5] != 1) {
        return ELF_NOT_LE;
    }
    elf_info_t e = {
        .type = le16(img + 16),
        .machine = le16(img + 18),
        .entry = le64(img + 24),
        .phoff = le64(img + 32),
        .shoff = le64(img + 40),
        .phentsize = le16(img + 54),
        .phnum = le16(img + 56),
        .shentsize = le16(img + 58),
        .shnum = le16(img + 60),
        .shstrndx = le16(img + 62),
    };
    if ((e.shnum > 0 && e.shentsize != 64) || (e.phnum > 0 && e.phentsize != 56) ||
        !table_fits(e.shoff, e.shnum, e.shentsize, len) ||
        !table_fits(e.phoff, e.phnum, e.phentsize, len) ||
        (e.shnum > 0 && e.shstrndx >= e.shnum)) {
        return ELF_BAD_TABLE;
    }
    *out = e;
    return ELF_OK;
}
