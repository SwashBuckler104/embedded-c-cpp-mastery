#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

/* Read this test's own executable into memory. */
static uint8_t *read_self(size_t *len) {
    FILE *f = fopen("/proc/self/exe", "rb");
    if (f == NULL) {
        return NULL;
    }
    size_t cap = 1u << 20, n = 0;
    uint8_t *buf = malloc(cap);
    while (buf != NULL) {
        n += fread(buf + n, 1, cap - n, f);
        if (n < cap) {
            break;
        }
        uint8_t *bigger = realloc(buf, cap * 2);
        if (bigger == NULL) {
            free(buf);
            buf = NULL;
            break;
        }
        buf = bigger;
        cap *= 2;
    }
    fclose(f);
    *len = n;
    return buf;
}

static void put16(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}

TEST(parses_its_own_executable) {
    size_t len = 0;
    uint8_t *img = read_self(&len);
    REQUIRE(img != NULL);
    elf_info_t e;
    memset(&e, 0, sizeof e);
    REQUIRE(elf_parse_header(img, len, &e) == ELF_OK);
#if defined(__x86_64__)
    CHECK_EQ(e.machine, 62);
#elif defined(__aarch64__)
    CHECK_EQ(e.machine, 183);
#endif
    CHECK(e.type == 2 || e.type == 3); /* EXEC, or DYN for a PIE */
    CHECK(e.entry != 0);
    CHECK_EQ(e.shentsize, 64);
    CHECK_EQ(e.phentsize, 56);
    CHECK(e.shnum > 10); /* .text, .data, .bss, .symtab, ... */
    CHECK(e.shstrndx < e.shnum);
    CHECK(e.shoff + (uint64_t)e.shnum * 64u <= len);
    printf("machine %u, type %u, %u sections, %u program headers\n", e.machine, e.type, e.shnum,
           e.phnum);
    free(img);
}

TEST(identification_errors) {
    size_t len = 0;
    uint8_t *img = read_self(&len);
    REQUIRE(img != NULL);
    elf_info_t e = {.type = 0xABCD};
    CHECK_EQ(elf_parse_header(img, 63, &e), ELF_TOO_SHORT);
    img[1] = 'X';
    CHECK_EQ(elf_parse_header(img, len, &e), ELF_BAD_MAGIC);
    img[1] = 'E';
    img[4] = 1; /* 32-bit class */
    CHECK_EQ(elf_parse_header(img, len, &e), ELF_NOT_64);
    img[4] = 2;
    img[5] = 2; /* big-endian */
    CHECK_EQ(elf_parse_header(img, len, &e), ELF_NOT_LE);
    CHECK_EQ(e.type, 0xABCD); /* untouched */
    free(img);
}

TEST(table_errors) {
    size_t len = 0;
    uint8_t *img = read_self(&len);
    REQUIRE(img != NULL);
    uint8_t hdr[64];
    memcpy(hdr, img, 64);
    elf_info_t e;
    /* section table runs past the end of a truncated file */
    CHECK_EQ(elf_parse_header(img, len / 2, &e), ELF_BAD_TABLE);
    /* wrong entry size */
    put16(img + 58, 40);
    CHECK_EQ(elf_parse_header(img, len, &e), ELF_BAD_TABLE);
    memcpy(img, hdr, 64);
    /* string table index out of range */
    put16(img + 62, 0xFFFF);
    CHECK_EQ(elf_parse_header(img, len, &e), ELF_BAD_TABLE);
    memcpy(img, hdr, 64);
    /* offset near 2^64: offset + size wraps around */
    for (int i = 0; i < 8; i++) {
        img[40 + i] = 0xFF;
    }
    CHECK_EQ(elf_parse_header(img, len, &e), ELF_BAD_TABLE);
    memcpy(img, hdr, 64);
    CHECK_EQ(elf_parse_header(img, len, &e), ELF_OK);
    free(img);
}
