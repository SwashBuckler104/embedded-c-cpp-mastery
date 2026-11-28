#include "api.h"
#include "emb_test.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Read this test's own executable into an exact-size heap buffer, so ASan
 * flags any read past its end. */
static uint8_t *read_self(size_t *len) {
    FILE *f = fopen("/proc/self/exe", "rb");
    if (f == NULL) {
        return NULL;
    }
    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return NULL;
    }
    long size = ftell(f);
    rewind(f);
    uint8_t *buf = size > 0 ? malloc((size_t)size) : NULL;
    if (buf != NULL && fread(buf, 1, (size_t)size, f) != (size_t)size) {
        free(buf);
        buf = NULL;
    }
    fclose(f);
    *len = (size_t)size;
    return buf;
}

static uint64_t rd64(const uint8_t *p) {
    uint64_t v = 0;
    for (int i = 7; i >= 0; i--) {
        v = v << 8 | p[i];
    }
    return v;
}
static void wr32(uint8_t *p, uint32_t v) {
    for (int i = 0; i < 4; i++) {
        p[i] = (uint8_t)(v >> (8 * i));
    }
}
static void wr64(uint8_t *p, uint64_t v) {
    for (int i = 0; i < 8; i++) {
        p[i] = (uint8_t)(v >> (8 * i));
    }
}
static uint16_t rd16(const uint8_t *p) { return (uint16_t)(p[0] | (unsigned)p[1] << 8); }
static uint8_t *section_header(uint8_t *img, uint16_t index) {
    return img + rd64(img + 40) + (uint64_t)index * 64u;
}

TEST(names_of_a_real_executable) {
    size_t len = 0;
    uint8_t *img = read_self(&len);
    REQUIRE(img != NULL);
    uint16_t shnum = rd16(img + 60);
    int found_text = 0, found_bss = 0;
    for (uint16_t i = 0; i < shnum; i++) {
        const char *n = elf_section_name(img, len, i);
        REQUIRE(n != NULL);
        found_text += strcmp(n, ".text") == 0;
        found_bss += strcmp(n, ".bss") == 0;
    }
    CHECK_EQ(found_text, 1);
    CHECK_EQ(found_bss, 1);
    CHECK_STR(elf_section_name(img, len, 0), ""); /* section 0 is the null section */
    CHECK(elf_section_name(img, len, shnum) == NULL);
    free(img);
}

TEST(string_table_outside_the_file) {
    size_t len = 0;
    uint8_t *img = read_self(&len);
    REQUIRE(img != NULL);
    uint8_t *strtab = section_header(img, rd16(img + 62));
    wr64(strtab + 24, (uint64_t)len + 4096u); /* sh_offset past the end */
    CHECK(elf_section_name(img, len, 1) == NULL);
    wr64(strtab + 24, UINT64_MAX - 8u); /* offset + size wraps around */
    CHECK(elf_section_name(img, len, 1) == NULL);
    free(img);
}

TEST(name_offset_outside_the_string_table) {
    size_t len = 0;
    uint8_t *img = read_self(&len);
    REQUIRE(img != NULL);
    uint8_t *strtab = section_header(img, rd16(img + 62));
    uint64_t size = rd64(strtab + 32);
    wr32(section_header(img, 1), (uint32_t)size); /* first byte past the table */
    CHECK(elf_section_name(img, len, 1) == NULL);
    wr32(section_header(img, 1), 0xFFFFFFF0u);
    CHECK(elf_section_name(img, len, 1) == NULL);
    free(img);
}

TEST(name_not_terminated_inside_the_table) {
    size_t len = 0;
    uint8_t *img = read_self(&len);
    REQUIRE(img != NULL);
    uint16_t shstrndx = rd16(img + 62);
    uint8_t *strtab = section_header(img, shstrndx);
    uint64_t off = rd64(strtab + 24);
    uint32_t name1 = 0;
    for (int i = 3; i >= 0; i--) {
        name1 = name1 << 8 | section_header(img, 1)[i];
    }
    size_t n = strlen((const char *)img + off + name1);
    REQUIRE(n > 1);
    /* Shrink the table so it ends in the middle of section 1's name. */
    wr64(strtab + 32, (uint64_t)name1 + 1u);
    CHECK(elf_section_name(img, len, 1) == NULL);
    free(img);
}
