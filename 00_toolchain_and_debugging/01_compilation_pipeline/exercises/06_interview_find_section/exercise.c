/*
 * Exercise 06 - interview (30-40 min) - Find a section by name, then find your variables in it
 *
 * "Where does a global variable live, and how would you prove it?" Answer it with code: find a
 * section by name in the running program's own ELF file, then check that a variable's run-time
 * address falls inside that section.
 *
 *     typedef struct {
 *         uint32_t type;      // sh_type: 1 PROGBITS, 8 NOBITS (.bss), ...
 *         uint64_t flags;     // sh_flags: 0x1 WRITE, 0x2 ALLOC, 0x4 EXECINSTR
 *         uint64_t addr;      // sh_addr: link-time virtual address
 *         uint64_t offset;    // sh_offset: where its bytes are in the file (unused for NOBITS)
 *         uint64_t size;      // sh_size
 *     } elf_section_t;
 *
 *     bool elf_find_section(const uint8_t *img, size_t len, const char *name, elf_section_t *out);
 *
 * Return false if the image is malformed (bad header, a table outside the file, a string table
 * outside the file, an unterminated name) or there's no section with exactly that name.
 * Validate every offset, as in exercise 05.
 *
 * The checks then does what readelf -S plus a debugger would: it computes the load bias of the
 * position-independent executable (the difference between run-time and link-time addresses) and
 * checks that &g_zeroed lies inside .bss, &g_initialised inside .data, and a function inside
 * .text.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint32_t type;
    uint64_t flags;
    uint64_t addr;
    uint64_t offset;
    uint64_t size;
} elf_section_t;

/* ===================== YOUR CODE ===================== */

bool elf_find_section(const uint8_t *img, size_t len, const char *name, elf_section_t *out) {
    /* TODO */
    (void)img;
    (void)len;
    (void)name;
    (void)out;
    return false;
}

/* ============ CHECKS (no need to edit below) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

/* Read this program's own executable into an exact-size heap buffer, so ASan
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

static void test_finds_standard_sections(void) {
    size_t len = 0;
    uint8_t *img = read_self(&len);
    if (!check(img != NULL, __LINE__)) return;
    elf_section_t text, data, bss;
    if (!check(elf_find_section(img, len, ".text", &text), __LINE__)) return;
    if (!check(elf_find_section(img, len, ".data", &data), __LINE__)) return;
    if (!check(elf_find_section(img, len, ".bss", &bss), __LINE__)) return;
    check_eq((uintmax_t)text.type, 1, __LINE__);        /* PROGBITS */
    check(text.flags & 0x4u, __LINE__);      /* EXECINSTR */
    check(!(text.flags & 0x1u), __LINE__);   /* not WRITE */
    check_eq((uintmax_t)bss.type, 8, __LINE__);         /* NOBITS: no bytes in the file */
    check(bss.flags & 0x1u, __LINE__);       /* WRITE */
    check(data.size > 0, __LINE__);
    elf_section_t none = {.size = 42};
    check(!elf_find_section(img, len, ".textx", &none), __LINE__);
    check(!elf_find_section(img, len, ".tex", &none), __LINE__);
    check_eq((uintmax_t)none.size, 42, __LINE__);
    free(img);
}

static void test_variables_live_in_their_sections(void) {
    size_t len = 0;
    uint8_t *img = read_self(&len);
    if (!check(img != NULL, __LINE__)) return;
    elf_section_t text, data, bss;
    if (!check(elf_find_section(img, len, ".text", &text), __LINE__)) return;
    if (!check(elf_find_section(img, len, ".data", &data), __LINE__)) return;
    if (!check(elf_find_section(img, len, ".bss", &bss), __LINE__)) return;
    uintptr_t bias = load_bias(img);
    check(inside((uintptr_t)&g_initialised, bias, &data), __LINE__);
    check(inside((uintptr_t)&g_zeroed, bias, &bss), __LINE__);
    check(inside((uintptr_t)marker, bias, &text), __LINE__);
    check(!inside((uintptr_t)&g_zeroed, bias, &data), __LINE__);
    check_eq((uintmax_t)marker(), 1234, __LINE__);
    free(img);
}

static void test_corrupt_string_table_rejected(void) {
    size_t len = 0;
    uint8_t *img = read_self(&len);
    if (!check(img != NULL, __LINE__)) return;
    uint8_t *strtab = section_header(img, rd16(img + 62));
    wr64(strtab + 32, UINT64_MAX); /* size runs far past the end */
    elf_section_t s;
    check(!elf_find_section(img, len, ".text", &s), __LINE__);
    free(img);
}

int main(void) {
    run("finds standard sections", test_finds_standard_sections);
    run("variables live in their sections", test_variables_live_in_their_sections);
    run("corrupt string table rejected", test_corrupt_string_table_rejected);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Reuse the validated header logic from exercise 04 and the name lookup from exercise 05, then
 *    loop over all section headers comparing names.
 *
 * 2. sh_type is at offset 4 (u32), sh_flags at 8, sh_addr at 16, sh_offset at 24 and sh_size at 32
 *    (all u64) within each 64-byte section header.
 *
 * 3. Compare names with strcmp only after proving the name is terminated inside the string table.
 *
 * FOLLOW-UP QUESTIONS
 *   - Why does .bss have a size but take no space in the file?
 *   - On a Cortex-M, what would sh_addr be for .data, and where are its initial values stored?
 *     (Hint: the program header's p_vaddr vs p_paddr, "VMA vs LMA".)
 *   - Why are section headers optional at run time while program headers are not?
 */
