#include <stdint.h>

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
static void wr64(uint8_t *p, uint64_t v) {
    for (int i = 0; i < 8; i++) {
        p[i] = (uint8_t)(v >> (8 * i));
    }
}
static uint16_t rd16(const uint8_t *p) { return (uint16_t)(p[0] | (unsigned)p[1] << 8); }
static uint8_t *section_header(uint8_t *img, uint16_t index) {
    return img + rd64(img + 40) + (uint64_t)index * 64u;
}

int g_initialised = 1234; /* .data */
int g_zeroed;             /* .bss */
extern char __executable_start;

static int marker(void) { return g_initialised + g_zeroed; }

/* Load bias: run-time address minus link-time address. The ELF header is
 * mapped at the start of the lowest PT_LOAD segment, at run-time address
 * __executable_start. For a PIE the lowest p_vaddr is 0; for a non-PIE it is
 * the fixed link address (0x400000 on x86-64) and the bias is 0. */
static uintptr_t load_bias(const uint8_t *img) {
    uint64_t phoff = rd64(img + 32);
    uint16_t phnum = rd16(img + 56);
    uint64_t lowest = UINT64_MAX;
    for (uint16_t i = 0; i < phnum; i++) {
        const uint8_t *ph = img + phoff + (uint64_t)i * 56u;
        uint32_t type = (uint32_t)rd16(ph) | (uint32_t)rd16(ph + 2) << 16;
        uint64_t vaddr = rd64(ph + 16);
        if (type == 1u && vaddr < lowest) { /* PT_LOAD */
            lowest = vaddr;
        }
    }
    return (uintptr_t)&__executable_start - (uintptr_t)lowest;
}

static int inside(uintptr_t addr, uintptr_t bias, const elf_section_t *s) {
    uintptr_t start = bias + (uintptr_t)s->addr;
    return addr >= start && addr - start < s->size;
}

TEST(finds_standard_sections) {
    size_t len = 0;
    uint8_t *img = read_self(&len);
    REQUIRE(img != NULL);
    elf_section_t text, data, bss;
    REQUIRE(elf_find_section(img, len, ".text", &text));
    REQUIRE(elf_find_section(img, len, ".data", &data));
    REQUIRE(elf_find_section(img, len, ".bss", &bss));
    CHECK_EQ(text.type, 1);        /* PROGBITS */
    CHECK(text.flags & 0x4u);      /* EXECINSTR */
    CHECK(!(text.flags & 0x1u));   /* not WRITE */
    CHECK_EQ(bss.type, 8);         /* NOBITS: no bytes in the file */
    CHECK(bss.flags & 0x1u);       /* WRITE */
    CHECK(data.size > 0);
    elf_section_t none = {.size = 42};
    CHECK(!elf_find_section(img, len, ".textx", &none));
    CHECK(!elf_find_section(img, len, ".tex", &none));
    CHECK_EQ(none.size, 42);
    free(img);
}

TEST(variables_live_in_their_sections) {
    size_t len = 0;
    uint8_t *img = read_self(&len);
    REQUIRE(img != NULL);
    elf_section_t text, data, bss;
    REQUIRE(elf_find_section(img, len, ".text", &text));
    REQUIRE(elf_find_section(img, len, ".data", &data));
    REQUIRE(elf_find_section(img, len, ".bss", &bss));
    uintptr_t bias = load_bias(img);
    CHECK(inside((uintptr_t)&g_initialised, bias, &data));
    CHECK(inside((uintptr_t)&g_zeroed, bias, &bss));
    CHECK(inside((uintptr_t)marker, bias, &text));
    CHECK(!inside((uintptr_t)&g_zeroed, bias, &data));
    CHECK_EQ(marker(), 1234);
    free(img);
}

TEST(corrupt_string_table_rejected) {
    size_t len = 0;
    uint8_t *img = read_self(&len);
    REQUIRE(img != NULL);
    uint8_t *strtab = section_header(img, rd16(img + 62));
    wr64(strtab + 32, UINT64_MAX); /* size runs far past the end */
    elf_section_t s;
    CHECK(!elf_find_section(img, len, ".text", &s));
    free(img);
}
